// DualScreenHUD: redirects the core in-game HUD (hearts, magic, rupees, minimap, action buttons -
// i.e. everything drawn via Interface_Draw) onto the secondary physical screen of dual-screen Android
// devices (e.g. Surface Duo, LG dual-screen cases), while leaving single-screen devices and 3D world
// rendering completely untouched.
//
// How it works:
//   1. The Android Java layer (MainActivity + DualScreenManager/DualScreenHudPresentation) detects a
//      secondary Display with FLAG_PRESENTATION, hosts a Presentation/SurfaceView on it, and forwards
//      Surface lifecycle events to native code via the JNI functions at the bottom of this file.
//   2. Interface_Draw's OVERLAY_DISP output is redirected (see Play_DrawOverlayElements in z_play.c)
//      into an offscreen framebuffer (see framebuffer_effects.c for the established pattern) instead of
//      the main framebuffer.
//   3. Once per frame, after the main frame has been rendered (see RunCommands in OTRGlobals.cpp),
//      DualScreenHUD_PresentFrame() blits that offscreen framebuffer's texture onto the secondary
//      display's Surface using a small shared-context EGL surface.
//
// Duo build additions: a background framebuffer drawn under the HUD on the secondary screen, an alpha
// channel for the HUD framebuffer (libultraship creates GL_RGB8 buffers) so the HUD can be composited,
// and presenting the settings menu texture (DuoBottomMenu.cpp) instead of the HUD while it is open.
#include "DualScreenHUD.h"

// Ported to SoH 9.3.1 / current libultraship from chilhaps/Shipwright-Android-Dual-Screen: the Fast3D
// globals (gfx_current_dimensions, gfx_get_current_rendering_api) became members of Fast::Interpreter.
#include <libultraship/libultraship.h>
#include <fast/Fast3dWindow.h>
#include <fast/interpreter.h>
#include <fast/backends/gfx_rendering_api.h>
#include <ship/Context.h>
#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/cvar_prefixes.h"

#define DUAL_SCREEN_HUD_WIDTH 320
#define DUAL_SCREEN_HUD_HEIGHT 240

// Same lookup SoH uses in ResolutionEditor.cpp. Returns null if the window is not a Fast3D window.
static std::shared_ptr<Fast::Interpreter> DualScreenHUD_GetInterpreter() {
    auto fastWnd = std::dynamic_pointer_cast<Fast::Fast3dWindow>(Ship::Context::GetRawInstance()->GetWindow());
    if (fastWnd == nullptr) {
        return nullptr;
    }
    return fastWnd->GetInterpreterWeak().lock();
}

static int32_t sHudFrameBufferId = -1;
static int32_t sBackgroundFrameBufferId = -1;

// forceFixedAspect: map the 320x240 native space onto the whole buffer with no widescreen adjustment
// (current libultraship's option for HUD-style off-screen buffers), so the 4:3 letterboxed present
// below shows the HUD with correct proportions.
static int32_t CreateHudSizedFrameBuffer() {
    return gfx_create_framebuffer(DUAL_SCREEN_HUD_WIDTH, DUAL_SCREEN_HUD_HEIGHT, DUAL_SCREEN_HUD_WIDTH,
                                  DUAL_SCREEN_HUD_HEIGHT, true, true);
}

int32_t DualScreenHUD_GetFrameBufferId(void) {
    if (sHudFrameBufferId == -1) {
        sHudFrameBufferId = CreateHudSizedFrameBuffer();
    }
    return sHudFrameBufferId;
}

int32_t DualScreenHUD_GetBackgroundFrameBufferId(void) {
    if (sBackgroundFrameBufferId == -1) {
        sBackgroundFrameBufferId = CreateHudSizedFrameBuffer();
    }
    return sBackgroundFrameBufferId;
}

uint8_t DualScreenHUD_ShouldMirrorOnMainScreen(void) {
    return CVarGetInteger(CVAR_ENHANCEMENT("DualScreenHUDMirrorTop"), 1) != 0;
}

uint8_t DualScreenHUD_ShouldDrawBackground(void) {
    return CVarGetInteger(CVAR_ENHANCEMENT("DualScreenHUDBackground"), 1) != 0;
}

uint8_t DualScreenHUD_GetBottomPage(void) {
    // The Quest Status page is drawn in the background buffer, so it needs the background turned on.
    if (!DualScreenHUD_ShouldDrawBackground()) {
        return DUO_PAGE_CHECKLIST;
    }
    return CVarGetInteger(CVAR_ENHANCEMENT("DuoBottomPage"), DUO_PAGE_CHECKLIST) == DUO_PAGE_QUEST
               ? DUO_PAGE_QUEST
               : DUO_PAGE_CHECKLIST;
}

static float sSavedGfxAspectRatio = 0.0f;
static bool sAspectRatioOverridden = false;

void DualScreenHUD_BeginHudPass(void) {
    auto intp = DualScreenHUD_GetInterpreter();
    if (intp == nullptr) {
        return;
    }
    sSavedGfxAspectRatio = intp->mCurDimensions.aspect_ratio;
    intp->mCurDimensions.aspect_ratio = (float)DUAL_SCREEN_HUD_WIDTH / (float)DUAL_SCREEN_HUD_HEIGHT;
    sAspectRatioOverridden = true;
}

void DualScreenHUD_EndHudPass(void) {
    if (!sAspectRatioOverridden) {
        return;
    }
    auto intp = DualScreenHUD_GetInterpreter();
    if (intp != nullptr) {
        intp->mCurDimensions.aspect_ratio = sSavedGfxAspectRatio;
    }
    sAspectRatioOverridden = false;
}

#if defined(__ANDROID__)

#include <jni.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <mutex>

namespace {

struct DualScreenHudState {
    std::mutex mutex;

    // Set by the JNI callbacks (Android UI/Presentation thread), consumed on the render thread the next
    // time DualScreenHUD_PresentFrame() runs.
    ANativeWindow* pendingWindow = nullptr;
    bool pendingDestroy = false;
    int32_t surfaceWidth = 0;
    int32_t surfaceHeight = 0;

    // Only ever touched on the render thread.
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLContext context = EGL_NO_CONTEXT;
    EGLSurface surface = EGL_NO_SURFACE;
    ANativeWindow* window = nullptr;

    GLuint shaderProgram = 0;
    GLuint vbo = 0;        // texture rows stored top-down (libultraship framebuffers)
    GLuint vboFlipped = 0; // texture rows stored bottom-up (plain GL render targets, e.g. the menu)
    bool glResourcesReady = false;
};

DualScreenHudState sState;

// Set on the game/render thread by DuoBottomMenu during the frame; consumed by the next present.
GLuint sMenuTextureThisFrame = 0;

const char* kVertexShaderSrc = "attribute vec2 aPosition;\n"
                               "attribute vec2 aTexCoord;\n"
                               "varying vec2 vTexCoord;\n"
                               "void main() {\n"
                               "    vTexCoord = aTexCoord;\n"
                               "    gl_Position = vec4(aPosition, 0.0, 1.0);\n"
                               "}\n";

const char* kFragmentShaderSrc = "precision mediump float;\n"
                                 "varying vec2 vTexCoord;\n"
                                 "uniform sampler2D uTexture;\n"
                                 "void main() {\n"
                                 "    gl_FragColor = texture2D(uTexture, vTexCoord);\n"
                                 "}\n";

GLuint CompileShader(GLenum type, const char* src) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, nullptr);
    glCompileShader(shader);
    return shader;
}

// Must only be called while sState.surface is current.
void EnsureGlResources() {
    if (sState.glResourcesReady) {
        return;
    }

    GLuint vertexShader = CompileShader(GL_VERTEX_SHADER, kVertexShaderSrc);
    GLuint fragmentShader = CompileShader(GL_FRAGMENT_SHADER, kFragmentShaderSrc);

    GLuint program = glCreateProgram();
    glAttachShader(program, vertexShader);
    glAttachShader(program, fragmentShader);
    glBindAttribLocation(program, 0, "aPosition");
    glBindAttribLocation(program, 1, "aTexCoord");
    glLinkProgram(program);
    glDeleteShader(vertexShader);
    glDeleteShader(fragmentShader);

    // Fullscreen quad (as a triangle strip). The HUD framebuffer's texture is sampled with (0,0) at the
    // top-left, matching how it is written to by the main renderer.
    static const float verts[] = {
        // x,     y,     u,    v
        -1.0f, -1.0f, 0.0f, 1.0f, //
        1.0f,  -1.0f, 1.0f, 1.0f, //
        -1.0f, 1.0f,  0.0f, 0.0f, //
        1.0f,  1.0f,  1.0f, 0.0f, //
    };
    static const float vertsFlipped[] = {
        -1.0f, -1.0f, 0.0f, 0.0f, //
        1.0f,  -1.0f, 1.0f, 0.0f, //
        -1.0f, 1.0f,  0.0f, 1.0f, //
        1.0f,  1.0f,  1.0f, 1.0f, //
    };
    glGenBuffers(1, &sState.vbo);
    glBindBuffer(GL_ARRAY_BUFFER, sState.vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(verts), verts, GL_STATIC_DRAW);
    glGenBuffers(1, &sState.vboFlipped);
    glBindBuffer(GL_ARRAY_BUFFER, sState.vboFlipped);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertsFlipped), vertsFlipped, GL_STATIC_DRAW);

    sState.shaderProgram = program;
    sState.glResourcesReady = true;
}

// Draws `texture` over the current viewport. Must be called while sState.surface is current.
void DrawTexturedQuad(GLuint texture, bool flipped) {
    glUseProgram(sState.shaderProgram);
    glBindBuffer(GL_ARRAY_BUFFER, flipped ? sState.vboFlipped : sState.vbo);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture);
    glUniform1i(glGetUniformLocation(sState.shaderProgram, "uTexture"), 0);

    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

    glDisableVertexAttribArray(0);
    glDisableVertexAttribArray(1);
}

// libultraship allocates framebuffer textures as GL_RGB8, which has no alpha, so the cleared parts of the
// HUD buffer would be opaque black when composited. Re-allocate our HUD texture as GL_RGBA8 at the size
// libultraship uses (the current render size) whenever that size changes. Main context must be current.
void EnsureHudTextureHasAlpha(GLuint texture, GLsizei width, GLsizei height) {
    static GLuint sTexture = 0;
    static GLsizei sWidth = 0;
    static GLsizei sHeight = 0;
    if (texture == 0 || width <= 0 || height <= 0 ||
        (texture == sTexture && width == sWidth && height == sHeight)) {
        return;
    }
    GLint prevTexture = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTexture);
    glBindTexture(GL_TEXTURE_2D, texture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glBindTexture(GL_TEXTURE_2D, (GLuint)prevTexture);
    sTexture = texture;
    sWidth = width;
    sHeight = height;
}

// Clears our HUD texture to transparent so next frame's HUD starts from nothing. Main context must be
// current; all GL state touched here is restored.
void ClearHudTexture(GLuint texture) {
    static GLuint sClearFbo = 0;
    if (texture == 0) {
        return;
    }
    if (sClearFbo == 0) {
        glGenFramebuffers(1, &sClearFbo);
    }
    GLint prevFbo = 0;
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
    GLfloat prevClear[4];
    glGetFloatv(GL_COLOR_CLEAR_VALUE, prevClear);
    GLboolean prevMask[4];
    glGetBooleanv(GL_COLOR_WRITEMASK, prevMask);
    GLboolean scissorOn = glIsEnabled(GL_SCISSOR_TEST);

    glBindFramebuffer(GL_FRAMEBUFFER, sClearFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    if (scissorOn) {
        glDisable(GL_SCISSOR_TEST);
    }
    glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glClearColor(prevClear[0], prevClear[1], prevClear[2], prevClear[3]);
    glColorMask(prevMask[0], prevMask[1], prevMask[2], prevMask[3]);
    if (scissorOn) {
        glEnable(GL_SCISSOR_TEST);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prevFbo);
}

// Must be called with sState.mutex held, on the render thread.
void DestroySecondarySurfaceLocked() {
    if (sState.display != EGL_NO_DISPLAY) {
        // Only unbind if our context is the current one; otherwise this would also unbind the game's
        // main context on this thread.
        if (eglGetCurrentContext() == sState.context) {
            eglMakeCurrent(sState.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        }
        if (sState.surface != EGL_NO_SURFACE) {
            eglDestroySurface(sState.display, sState.surface);
        }
        if (sState.context != EGL_NO_CONTEXT) {
            eglDestroyContext(sState.display, sState.context);
        }
    }
    if (sState.window != nullptr) {
        ANativeWindow_release(sState.window);
    }
    sState.display = EGL_NO_DISPLAY;
    sState.context = EGL_NO_CONTEXT;
    sState.surface = EGL_NO_SURFACE;
    sState.window = nullptr;
    sState.glResourcesReady = false;
}

// Must be called with sState.mutex held, on the render thread, while the main render context is current.
// Takes ownership of `window` on success; caller must release it on failure.
bool CreateSecondarySurfaceLocked(ANativeWindow* window) {
    EGLDisplay mainDisplay = eglGetCurrentDisplay();
    EGLContext mainContext = eglGetCurrentContext();
    if (mainDisplay == EGL_NO_DISPLAY || mainContext == EGL_NO_CONTEXT) {
        return false;
    }

    const EGLint configAttribs[] = { EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
                                     EGL_SURFACE_TYPE,    EGL_WINDOW_BIT,
                                     EGL_RED_SIZE,        8,
                                     EGL_GREEN_SIZE,      8,
                                     EGL_BLUE_SIZE,       8,
                                     EGL_ALPHA_SIZE,      8,
                                     EGL_NONE };
    EGLConfig config;
    EGLint numConfigs = 0;
    if (eglChooseConfig(mainDisplay, configAttribs, &config, 1, &numConfigs) != EGL_TRUE || numConfigs == 0) {
        return false;
    }

    const EGLint ctxAttribs[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    // Shares texture/buffer objects with the main context so the HUD framebuffer's texture id is valid here.
    EGLContext context = eglCreateContext(mainDisplay, config, mainContext, ctxAttribs);
    if (context == EGL_NO_CONTEXT) {
        return false;
    }

    EGLSurface surface = eglCreateWindowSurface(mainDisplay, config, window, nullptr);
    if (surface == EGL_NO_SURFACE) {
        eglDestroyContext(mainDisplay, context);
        return false;
    }

    sState.display = mainDisplay;
    sState.context = context;
    sState.surface = surface;
    sState.window = window;
    return true;
}

GLuint GetFrameBufferTexture(Fast::GfxRenderingAPI* rapi, int32_t fbId) {
    if (fbId == -1) {
        return 0;
    }
    return (GLuint)(uintptr_t)rapi->GetFramebufferTextureId(fbId);
}

} // namespace

uint8_t DualScreenHUD_IsActive(void) {
    std::lock_guard<std::mutex> lock(sState.mutex);
    bool hasSecondaryDisplay = sState.window != nullptr || sState.pendingWindow != nullptr;
    return hasSecondaryDisplay && CVarGetInteger(CVAR_ENHANCEMENT("DualScreenHUD"), 1) != 0;
}

uint8_t DualScreenHUD_GetSecondarySize(int32_t* width, int32_t* height) {
    std::lock_guard<std::mutex> lock(sState.mutex);
    bool hasSecondaryDisplay = sState.window != nullptr || sState.pendingWindow != nullptr;
    if (!hasSecondaryDisplay || sState.surfaceWidth <= 0 || sState.surfaceHeight <= 0) {
        return 0;
    }
    *width = sState.surfaceWidth;
    *height = sState.surfaceHeight;
    return 1;
}

void DualScreenHUD_ShowMenuTextureThisFrame(uint32_t glTexture) {
    sMenuTextureThisFrame = glTexture;
}

void DualScreenHUD_PresentFrame(void) {
    std::lock_guard<std::mutex> lock(sState.mutex);

    if (sState.pendingDestroy) {
        DestroySecondarySurfaceLocked();
        sState.pendingDestroy = false;
    }

    if (sState.pendingWindow != nullptr) {
        ANativeWindow* newWindow = sState.pendingWindow;
        sState.pendingWindow = nullptr;
        DestroySecondarySurfaceLocked();
        if (!CreateSecondarySurfaceLocked(newWindow)) {
            ANativeWindow_release(newWindow);
        }
    }

    GLuint menuTexture = sMenuTextureThisFrame;
    sMenuTextureThisFrame = 0;

    // The HUD buffers only exist once gameplay has redirected the HUD; the menu can be open before that
    // (title screen, file select), so it is presented either way.
    GLuint hudTexture = 0;
    GLuint backgroundTexture = 0;
    auto intp = DualScreenHUD_GetInterpreter();
    Fast::GfxRenderingAPI* rapi = intp != nullptr ? intp->GetCurrentRenderingAPI() : nullptr;
    if (rapi != nullptr && sHudFrameBufferId != -1) {
        hudTexture = GetFrameBufferTexture(rapi, sHudFrameBufferId);
        backgroundTexture = GetFrameBufferTexture(rapi, sBackgroundFrameBufferId);
        EnsureHudTextureHasAlpha(hudTexture, (GLsizei)intp->mCurDimensions.width,
                                 (GLsizei)intp->mCurDimensions.height);
    }
    if (sState.surface != EGL_NO_SURFACE &&
        (menuTexture != 0 || CVarGetInteger(CVAR_ENHANCEMENT("DualScreenHUD"), 1) != 0)) {
        // Save the primary window's current EGL bindings so we can restore them afterwards - this call
        // must not disturb the main render loop.
        EGLDisplay prevDisplay = eglGetCurrentDisplay();
        EGLSurface prevDraw = eglGetCurrentSurface(EGL_DRAW);
        EGLSurface prevRead = eglGetCurrentSurface(EGL_READ);
        EGLContext prevContext = eglGetCurrentContext();

        if (eglMakeCurrent(sState.display, sState.surface, sState.surface, sState.context) == EGL_TRUE) {
            EnsureGlResources();

            EGLint width = 0;
            EGLint height = 0;
            eglQuerySurface(sState.display, sState.surface, EGL_WIDTH, &width);
            eglQuerySurface(sState.display, sState.surface, EGL_HEIGHT, &height);

            glViewport(0, 0, width, height);
            glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT);

            if (menuTexture != 0) {
                // The settings menu is rendered at the surface's own size: draw it 1:1, full screen.
                glDisable(GL_BLEND);
                DrawTexturedQuad(menuTexture, true);
            } else if (hudTexture != 0) {
                // Letterbox the fixed 4:3 HUD framebuffer into the (usually differently-shaped) secondary
                // display surface instead of stretching it, so HUD elements keep their correct proportions.
                int viewportX = 0, viewportY = 0, viewportWidth = width, viewportHeight = height;
                if (width > 0 && height > 0) {
                    const float hudAspect = (float)DUAL_SCREEN_HUD_WIDTH / (float)DUAL_SCREEN_HUD_HEIGHT;
                    const float surfaceAspect = (float)width / (float)height;
                    if (surfaceAspect > hudAspect) {
                        viewportWidth = (int)(height * hudAspect);
                        viewportX = (width - viewportWidth) / 2;
                    } else {
                        viewportHeight = (int)(width / hudAspect);
                        viewportY = (height - viewportHeight) / 2;
                    }
                }
                glViewport(viewportX, viewportY, viewportWidth, viewportHeight);

                glDisable(GL_BLEND);
                if (backgroundTexture != 0 && DualScreenHUD_ShouldDrawBackground()) {
                    DrawTexturedQuad(backgroundTexture, false);
                }
                // The HUD buffer was drawn over transparent black, so its colours are already weighted by
                // their alpha: composite with premultiplied-alpha blending.
                glEnable(GL_BLEND);
                glBlendFunc(GL_ONE, GL_ONE_MINUS_SRC_ALPHA);
                DrawTexturedQuad(hudTexture, false);
                glDisable(GL_BLEND);
            }

            eglSwapBuffers(sState.display, sState.surface);

            // Restore the primary window's context/surfaces so subsequent game rendering is unaffected.
            eglMakeCurrent(prevDisplay, prevDraw, prevRead, prevContext);
        }
    }

    ClearHudTexture(hudTexture);
}

extern "C" JNIEXPORT void JNICALL Java_com_dishii_soh_MainActivity_nativeSecondaryDisplaySurfaceChanged(
    JNIEnv* env, jobject thiz, jobject surface, jint width, jint height) {
    ANativeWindow* window = ANativeWindow_fromSurface(env, surface);
    if (window == nullptr) {
        return;
    }

    std::lock_guard<std::mutex> lock(sState.mutex);
    if (sState.pendingWindow != nullptr) {
        ANativeWindow_release(sState.pendingWindow);
    }
    sState.pendingWindow = window;
    sState.pendingDestroy = false;
    sState.surfaceWidth = width;
    sState.surfaceHeight = height;
}

extern "C" JNIEXPORT void JNICALL
Java_com_dishii_soh_MainActivity_nativeSecondaryDisplaySurfaceDestroyed(JNIEnv* env, jobject thiz) {
    std::lock_guard<std::mutex> lock(sState.mutex);
    if (sState.pendingWindow != nullptr) {
        ANativeWindow_release(sState.pendingWindow);
        sState.pendingWindow = nullptr;
    }
    sState.pendingDestroy = true;
    sState.surfaceWidth = 0;
    sState.surfaceHeight = 0;
}

#else // !defined(__ANDROID__)

uint8_t DualScreenHUD_IsActive(void) {
    return 0;
}

uint8_t DualScreenHUD_GetSecondarySize(int32_t* width, int32_t* height) {
    return 0;
}

void DualScreenHUD_ShowMenuTextureThisFrame(uint32_t glTexture) {
}

void DualScreenHUD_PresentFrame(void) {
}

#endif
