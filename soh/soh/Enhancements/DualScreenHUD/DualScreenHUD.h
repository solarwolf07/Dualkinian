#ifndef DUAL_SCREEN_HUD_H
#define DUAL_SCREEN_HUD_H

#include <stdint.h>
#include <libultraship/libultra.h>

#ifdef __cplusplus
extern "C" {
#endif

// Returns true when a secondary (physically separate) display is attached and the user has the
// "Dual Screen: Bottom Screen" option enabled. When false, callers must not redirect any drawing and
// behavior must be identical to a single-screen device.
uint8_t DualScreenHUD_IsActive(void);

// Lazily creates (on first use) and returns the id of the offscreen framebuffer the bottom-screen pages are
// drawn into via gsSPSetFB/gsSPResetFB while DualScreenHUD_IsActive() is true. Returns -1 on failure.
int32_t DualScreenHUD_GetFrameBufferId(void);

// Presents the current contents of the bottom-screen framebuffer onto the secondary display, if one is attached.
// Must be called once per rendered frame, after the main frame has finished drawing (so the HUD
// framebuffer's texture is up to date) and while the main render context is current. No-op on
// non-Android platforms and when no secondary display is attached.
void DualScreenHUD_PresentFrame(void);

// Must be called immediately before/after drawing into the bottom-screen framebuffer. Element positions
// are computed from the renderer's current aspect ratio; this switches it to the buffer's fixed 4:3 for the
// duration, so positions computed with OTRGetRectDimensionFrom*Edge stay inside that buffer.
void DualScreenHUD_BeginHudPass(void);
void DualScreenHUD_EndHudPass(void);

// Duo build: size in pixels of the secondary display's surface. Returns 0 if none is attached.
uint8_t DualScreenHUD_GetSecondarySize(int32_t* width, int32_t* height);

// Duo build: present this GL texture (the settings menu, see DuoBottomMenu.cpp) full screen on the
// secondary display for the current frame instead of the bottom-screen pages. Call on the render thread.
void DualScreenHUD_ShowMenuTextureThisFrame(uint32_t glTexture);

// Duo build: true when the minimap is shown on the bottom screen (and so skipped in Interface_Draw).
uint8_t DualScreenHUD_MinimapOnBottom(void);

// Duo build: minimap zoom. DuoBottomScreen.cpp sets this above 1 only while it draws the bottom-screen minimap,
// and restores 1 right after. z_map_exp.c and z_map_mark.c draw the minimap's rectangles (map, entrance icons,
// chest/boss marks) with DUO_MINIMAP_TEXRECT, which scales each one about the screen centre (160,120) by this
// zoom; the compass arrows are scaled the same way by a zoomed projection matrix. At zoom 1 the macro is
// exactly gSPWideTextureRectangle.
extern float gDuoMinimapZoom;

static inline int32_t DuoMinimap_ZoomCoord(int32_t v, int32_t centre) {
    const float r = (float)centre + (float)(v - centre) * gDuoMinimapZoom;
    return (int32_t)(r >= 0.0f ? r + 0.5f : r - 0.5f);
}

// Coordinates are 10.2 fixed point (screen centre = 640,480); dsdx/dtdy shrink so the texture stretches.
#define DUO_MINIMAP_TEXRECT(pkt, xl, yl, xh, yh, tile, s, t, dsdx, dtdy)                                           \
    do {                                                                                                         \
        if (gDuoMinimapZoom == 1.0f) {                                                                           \
            gSPWideTextureRectangle(pkt, xl, yl, xh, yh, tile, s, t, dsdx, dtdy);                               \
        } else {                                                                                                 \
            gSPWideTextureRectangle(pkt, DuoMinimap_ZoomCoord((xl), 640), DuoMinimap_ZoomCoord((yl), 480),       \
                                    DuoMinimap_ZoomCoord((xh), 640), DuoMinimap_ZoomCoord((yh), 480), tile, s, t, \
                                    (int32_t)((float)(dsdx) / gDuoMinimapZoom + 0.5f),                          \
                                    (int32_t)((float)(dtdy) / gDuoMinimapZoom + 0.5f));                         \
        }                                                                                                        \
    } while (0)

struct PlayState;

// Duo build: draws the bottom screen (current page, page-swap buttons) into the bottom-screen framebuffer
// currently bound, and handles bottom-screen touch. Defined in DuoBottomScreen.cpp.
void DuoBottomScreen_Draw(struct PlayState* play, Gfx** gfxp);

// Drawing helpers in DualScreenHUDDraw.c (native 320x240 coordinates of the buffer currently bound).
// Translucent (or, with alpha 255, solid) rectangle in the given colour.
void DualScreenHUD_DrawRect(Gfx** gfxp, int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t r, uint8_t g,
                            uint8_t b, uint8_t a);
// A pause-screen page's panel (game textures, tinted with that page's colours from the Cosmetics Editor),
// stretched over the whole buffer. With plainTitle, the middle of the top bar (the name plate's lettering) is
// drawn with plain stone instead; this covers short names like "MAP" only.
enum DuoPausePanel { DUO_PANEL_SELECT_ITEM, DUO_PANEL_EQUIPMENT, DUO_PANEL_MAP, DUO_PANEL_QUEST, DUO_PANEL_COUNT };
void DualScreenHUD_DrawPausePanel(Gfx** gfxp, int32_t panel, uint8_t plainTitle);
// The Map page's frame (outer stone border and plain title bar) with its whole middle black: the off-centre slab
// is blacked out. Tinted with page `colorPanel`'s colours, so it can stand in for any page (Select Item blue,
// Equipment green, ...).
void DualScreenHUD_DrawFramePanel(Gfx** gfxp, int32_t colorPanel);
// The Map page's stone slab (bevelled edges and a recessed window), rebuilt at any size in [x0,x1)x[y0,y1):
// edges and borders keep their size, the middle stretches. Tinted with page `colorPanel`'s colours. If `recess`
// isn't NULL, writes the recessed window's inside to it as x0, y0, x1, y1.
void DualScreenHUD_DrawStoneBox(Gfx** gfxp, int32_t colorPanel, float x0, float y0, float x1, float y1,
                                float* recess);
// Quest Status page contents (medallions, stones, songs, ...), drawn over the quest panel. DuoQuestPage.c.
void DuoQuestPage_Draw(Gfx** gfxp);
// Draws the loaded-by-path texture `tex` (format/size given) stretched into [x0,x1)x[y0,y1), tinted by
// `r,g,b,a` (colour = texel * tint, alpha = texel alpha * a). fmt/siz are G_IM_FMT_* / G_IM_SIZ_*.
void DualScreenHUD_DrawTexture(Gfx** gfxp, const void* tex, int32_t fmt, int32_t siz, int32_t texW, int32_t texH,
                               float x0, float y0, float x1, float y1, uint8_t r, uint8_t g, uint8_t b, uint8_t a);

#ifdef __cplusplus
}
#endif

#endif // DUAL_SCREEN_HUD_H
