// Duo build: SoH settings menu on the bottom screen. See DuoBottomMenu.h.
//
// libultraship draws all ImGui (including the game picture itself, as the "Main Game" window) in one
// context onto the main window. To move only the settings menu, Menu::Draw calls DuoBottomMenu_Draw, which
// switches to a second ImGui context that shares the main font atlas, runs the menu's normal drawing code
// there with the bottom screen's size, renders the result into our own GL texture with ImGui's OpenGL3
// backend (the same one libultraship uses), and hands the texture to DualScreenHUD_PresentFrame.
#include "DuoBottomMenu.h"

#include "DualScreenHUD.h"

#include <imgui.h>
#include <ship/Context.h>
#include <ship/controller/controldeck/ControlDeck.h>
#include <libultraship/bridge/consolevariablebridge.h>

#include "soh/cvar_prefixes.h"
#include "soh/OTRGlobals.h"
#include "soh/ShipInit.hpp"

#if defined(__ANDROID__)

#include <imgui_impl_opengl3.h>
#include <GLES3/gl3.h>
#include <SDL2/SDL.h>
#include <jni.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <mutex>
#include <vector>

namespace {

constexpr int32_t kGameInputBlockId = 0xD0A1; // arbitrary id, unique to this feature
constexpr float kTapSlopPixels = 24.0f;       // finger movement beyond this turns a tap into a scroll

// Touch events from the bottom screen's SurfaceView (Android UI thread), consumed on the game thread.
struct TouchEvent {
    int action; // MotionEvent.ACTION_DOWN = 0, UP = 1, MOVE = 2, CANCEL = 3
    float x;
    float y;
};
std::mutex sTouchMutex;
std::vector<TouchEvent> sTouchQueue;

ImGuiContext* sContext = nullptr;
GLuint sFbo = 0;
GLuint sTexture = 0;
int32_t sTexWidth = 0;
int32_t sTexHeight = 0;

// Tap-vs-scroll tracking for touch.
bool sFingerDown = false;
bool sScrolling = false;
float sStartX = 0.0f, sStartY = 0.0f, sLastY = 0.0f;
bool sHideCursorNextFrame = false;

bool EnsureRenderTarget(int32_t width, int32_t height) {
    if (sFbo != 0 && width == sTexWidth && height == sTexHeight) {
        return true;
    }
    GLint prevTexture = 0;
    GLint prevFbo = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTexture);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);

    if (sTexture == 0) {
        glGenTextures(1, &sTexture);
    }
    glBindTexture(GL_TEXTURE_2D, sTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    if (sFbo == 0) {
        glGenFramebuffers(1, &sFbo);
    }
    glBindFramebuffer(GL_FRAMEBUFFER, sFbo);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sTexture, 0);
    bool complete = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;

    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prevFbo);
    glBindTexture(GL_TEXTURE_2D, (GLuint)prevTexture);

    sTexWidth = width;
    sTexHeight = height;
    return complete;
}

void FeedTouch(ImGuiIO& io) {
    std::vector<TouchEvent> events;
    {
        std::lock_guard<std::mutex> lock(sTouchMutex);
        events.swap(sTouchQueue);
    }
    if (sHideCursorNextFrame) {
        io.AddMousePosEvent(-FLT_MAX, -FLT_MAX);
        sHideCursorNextFrame = false;
    }
    // Wheel units: ImGui scrolls about 5 lines per unit.
    const float pixelsPerWheelUnit = std::max(1.0f, 5.0f * 13.0f * io.FontGlobalScale);

    for (const TouchEvent& ev : events) {
        io.AddMouseSourceEvent(ImGuiMouseSource_TouchScreen);
        switch (ev.action) {
            case 0: // DOWN: wait to see whether this is a tap or a scroll
                sFingerDown = true;
                sScrolling = false;
                sStartX = ev.x;
                sStartY = ev.y;
                sLastY = ev.y;
                io.AddMousePosEvent(ev.x, ev.y);
                break;
            case 2: // MOVE
                if (!sFingerDown) {
                    break;
                }
                if (!sScrolling && (std::fabs(ev.x - sStartX) > kTapSlopPixels ||
                                    std::fabs(ev.y - sStartY) > kTapSlopPixels)) {
                    sScrolling = true;
                }
                if (sScrolling) {
                    io.AddMousePosEvent(ev.x, ev.y);
                    io.AddMouseWheelEvent(0.0f, (ev.y - sLastY) / pixelsPerWheelUnit);
                    sLastY = ev.y;
                }
                break;
            case 1: // UP: a tap becomes a click where the finger went down
                if (sFingerDown && !sScrolling) {
                    io.AddMousePosEvent(sStartX, sStartY);
                    io.AddMouseButtonEvent(ImGuiMouseButton_Left, true);
                    io.AddMouseButtonEvent(ImGuiMouseButton_Left, false);
                }
                sFingerDown = false;
                sScrolling = false;
                sHideCursorNextFrame = true;
                break;
            default: // CANCEL
                sFingerDown = false;
                sScrolling = false;
                sHideCursorNextFrame = true;
                break;
        }
    }
}

// Physical controller buttons (SDL game controllers, the same devices the game reads) become ImGui
// gamepad navigation keys for the bottom-screen context. Game input is blocked while the menu is open.
void FeedGamepad(ImGuiIO& io) {
    struct ButtonMap {
        SDL_GameControllerButton button;
        ImGuiKey key;
    };
    static const ButtonMap kButtons[] = {
        { SDL_CONTROLLER_BUTTON_DPAD_UP, ImGuiKey_GamepadDpadUp },
        { SDL_CONTROLLER_BUTTON_DPAD_DOWN, ImGuiKey_GamepadDpadDown },
        { SDL_CONTROLLER_BUTTON_DPAD_LEFT, ImGuiKey_GamepadDpadLeft },
        { SDL_CONTROLLER_BUTTON_DPAD_RIGHT, ImGuiKey_GamepadDpadRight },
        { SDL_CONTROLLER_BUTTON_A, ImGuiKey_GamepadFaceDown },
        { SDL_CONTROLLER_BUTTON_B, ImGuiKey_GamepadFaceRight },
        { SDL_CONTROLLER_BUTTON_X, ImGuiKey_GamepadFaceLeft },
        { SDL_CONTROLLER_BUTTON_Y, ImGuiKey_GamepadFaceUp },
        { SDL_CONTROLLER_BUTTON_LEFTSHOULDER, ImGuiKey_GamepadL1 },
        { SDL_CONTROLLER_BUTTON_RIGHTSHOULDER, ImGuiKey_GamepadR1 },
        { SDL_CONTROLLER_BUTTON_START, ImGuiKey_GamepadStart },
    };
    bool pressed[sizeof(kButtons) / sizeof(kButtons[0])] = {};
    float leftX = 0.0f;
    float leftY = 0.0f;

    for (int i = 0; i < SDL_NumJoysticks(); i++) {
        if (!SDL_IsGameController(i)) {
            continue;
        }
        SDL_GameController* gc = SDL_GameControllerFromInstanceID(SDL_JoystickGetDeviceInstanceID(i));
        if (gc == nullptr) {
            gc = SDL_GameControllerOpen(i); // kept open; SDL reference-counts controllers
        }
        if (gc == nullptr) {
            continue;
        }
        for (size_t b = 0; b < sizeof(kButtons) / sizeof(kButtons[0]); b++) {
            pressed[b] = pressed[b] || SDL_GameControllerGetButton(gc, kButtons[b].button) != 0;
        }
        float x = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
        float y = SDL_GameControllerGetAxis(gc, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
        if (std::fabs(x) > std::fabs(leftX)) {
            leftX = x;
        }
        if (std::fabs(y) > std::fabs(leftY)) {
            leftY = y;
        }
    }

    for (size_t b = 0; b < sizeof(kButtons) / sizeof(kButtons[0]); b++) {
        io.AddKeyEvent(kButtons[b].key, pressed[b]); // ImGui ignores repeats of the same state
    }
    auto stick = [](float v) {
        const float deadZone = 0.35f;
        return v > deadZone ? std::min(1.0f, (v - deadZone) / (1.0f - deadZone)) : 0.0f;
    };
    io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickLeft, stick(-leftX) > 0.0f, stick(-leftX));
    io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickRight, stick(leftX) > 0.0f, stick(leftX));
    io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickUp, stick(-leftY) > 0.0f, stick(-leftY));
    io.AddKeyAnalogEvent(ImGuiKey_GamepadLStickDown, stick(leftY) > 0.0f, stick(leftY));
}

// Bigger menu text by default on the Duo: SoH's own "Menu Scale" setting otherwise defaults to 1.0x on
// Android. Applied once; afterwards the setting is the user's to change.
void ApplyDefaultMenuScale() {
    if (CVarGetInteger(CVAR_ENHANCEMENT("DuoMenuScaleDefaultApplied"), 0)) {
        return;
    }
    CVarSetFloat(CVAR_SETTING("ImGuiScale.Value"), 2.0f);
    CVarSetInteger(CVAR_ENHANCEMENT("DuoMenuScaleDefaultApplied"), 1);
    CVarSave();
    if (ImGui::GetCurrentContext() != nullptr && OTRGlobals::Instance != nullptr) {
        OTRGlobals::Instance->ScaleImGui();
    }
}

} // namespace

static RegisterShipInitFunc initFunc(ApplyDefaultMenuScale);

bool DuoBottomMenu_Draw(const std::function<void()>& drawMenu) {
    if (CVarGetInteger(CVAR_ENHANCEMENT("DualScreenMenuOnBottom"), 1) == 0) {
        return false;
    }
    int32_t width = 0;
    int32_t height = 0;
    if (!DualScreenHUD_GetSecondarySize(&width, &height)) {
        return false;
    }

    ImGuiContext* mainContext = ImGui::GetCurrentContext();
    if (mainContext == nullptr) {
        return false;
    }
    ImGuiIO& mainIo = ImGui::GetIO();
    const ImGuiStyle mainStyle = ImGui::GetStyle();
    const float fontScale = mainIo.FontGlobalScale;
    const float deltaTime = mainIo.DeltaTime > 0.0f ? mainIo.DeltaTime : (1.0f / 60.0f);

    if (sContext == nullptr) {
        sContext = ImGui::CreateContext(mainIo.Fonts); // share fonts with the main context
        ImGui::SetCurrentContext(sContext);
        ImGuiIO& io = ImGui::GetIO();
        io.IniFilename = nullptr;
        io.LogFilename = nullptr;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad | ImGuiConfigFlags_NavEnableKeyboard;
        io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
        ImGui_ImplOpenGL3_Init("#version 300 es");
        ImGui::SetCurrentContext(mainContext);
    }

    if (!EnsureRenderTarget(width, height)) {
        return false;
    }

    ImGui::SetCurrentContext(sContext);
    ImGuiIO& io = ImGui::GetIO();
    io.DisplaySize = ImVec2((float)width, (float)height);
    io.DisplayFramebufferScale = ImVec2(1.0f, 1.0f);
    io.DeltaTime = deltaTime;
    io.FontGlobalScale = fontScale;
    ImGui::GetStyle() = mainStyle;
    FeedTouch(io);
    FeedGamepad(io);

    ImGui_ImplOpenGL3_NewFrame();
    ImGui::NewFrame();
    drawMenu();
    ImGui::Render();

    // Render into our texture, preserving the main renderer's GL state.
    GLint prevFbo = 0;
    GLint prevViewport[4];
    GLfloat prevClear[4];
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
    glGetIntegerv(GL_VIEWPORT, prevViewport);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, prevClear);
    GLboolean scissorOn = glIsEnabled(GL_SCISSOR_TEST);

    glBindFramebuffer(GL_FRAMEBUFFER, sFbo);
    glViewport(0, 0, width, height);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

    glBindFramebuffer(GL_FRAMEBUFFER, (GLuint)prevFbo);
    glViewport(prevViewport[0], prevViewport[1], prevViewport[2], prevViewport[3]);
    glClearColor(prevClear[0], prevClear[1], prevClear[2], prevClear[3]);
    if (scissorOn) {
        glEnable(GL_SCISSOR_TEST);
    } else {
        glDisable(GL_SCISSOR_TEST);
    }

    ImGui::SetCurrentContext(mainContext);
    DualScreenHUD_ShowMenuTextureThisFrame(sTexture);
    return true;
}

void DuoBottomMenu_UpdateGameInputBlock(bool menuVisible) {
    static bool sBlocked = false;
    if (menuVisible == sBlocked) {
        return;
    }
    auto controlDeck = Ship::Context::GetRawInstance()->GetControlDeck();
    if (controlDeck == nullptr) {
        return;
    }
    if (menuVisible) {
        controlDeck->BlockGameInput(kGameInputBlockId);
    } else {
        controlDeck->UnblockGameInput(kGameInputBlockId);
    }
    sBlocked = menuVisible;
}

extern "C" JNIEXPORT void JNICALL Java_com_dishii_soh_MainActivity_nativeSecondaryDisplayTouch(JNIEnv* env,
                                                                                               jobject thiz,
                                                                                               jint action, jfloat x,
                                                                                               jfloat y) {
    std::lock_guard<std::mutex> lock(sTouchMutex);
    if (sTouchQueue.size() < 256) {
        sTouchQueue.push_back({ (int)action, (float)x, (float)y });
    }
}

#else // !defined(__ANDROID__)

bool DuoBottomMenu_Draw(const std::function<void()>& drawMenu) {
    return false;
}

void DuoBottomMenu_UpdateGameInputBlock(bool menuVisible) {
}

#endif
