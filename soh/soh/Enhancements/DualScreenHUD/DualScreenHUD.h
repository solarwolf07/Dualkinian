#ifndef DUAL_SCREEN_HUD_H
#define DUAL_SCREEN_HUD_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// Returns true when a secondary (physically separate) display is attached and the user has the
// "Dual Screen HUD" enhancement enabled. When false, callers must not redirect any drawing and
// behavior must be identical to a single-screen device.
uint8_t DualScreenHUD_IsActive(void);

// Lazily creates (on first use) and returns the id of the offscreen framebuffer that the core HUD
// (hearts, magic, rupees, minimap, action buttons) should be redirected into via gsSPSetFB/gsSPResetFB
// while DualScreenHUD_IsActive() is true. Returns -1 if the framebuffer could not be created.
int32_t DualScreenHUD_GetFrameBufferId(void);

// Presents the current contents of the HUD framebuffer onto the secondary display, if one is attached.
// Must be called once per rendered frame, after the main frame has finished drawing (so the HUD
// framebuffer's texture is up to date) and while the main render context is current. No-op on
// non-Android platforms and when no secondary display is attached.
void DualScreenHUD_PresentFrame(void);

// Must be called immediately before/after redirecting OVERLAY_DISP into the HUD framebuffer (i.e.
// around the Interface_Draw call). HUD element positions are computed from the renderer's current
// aspect ratio so they stay anchored to the true edges of whatever they're drawn into; without this,
// they'd be positioned for the main (often widescreen) display while actually being drawn into the
// HUD framebuffer's fixed 4:3 space, spreading them out far wider than that buffer actually is.
void DualScreenHUD_BeginHudPass(void);
void DualScreenHUD_EndHudPass(void);

// Duo test build: whether to also draw a copy of the HUD on the main screen ("Also Show on Top Screen").
uint8_t DualScreenHUD_ShouldMirrorOnMainScreen(void);

// Duo build: framebuffer holding the bottom-screen background (pause-menu panel). It is drawn under the
// HUD only on the secondary screen, so it never appears in the top-screen HUD copy.
int32_t DualScreenHUD_GetBackgroundFrameBufferId(void);
uint8_t DualScreenHUD_ShouldDrawBackground(void);

// Duo build: which page the bottom screen shows. Tapping the bottom screen (menu closed) switches it.
#define DUO_PAGE_CHECKLIST 0
#define DUO_PAGE_QUEST 1
uint8_t DualScreenHUD_GetBottomPage(void);

// Duo build: size in pixels of the secondary display's surface. Returns 0 if none is attached.
uint8_t DualScreenHUD_GetSecondarySize(int32_t* width, int32_t* height);

// Duo build: present this GL texture (the settings menu, see DuoBottomMenu.cpp) full screen on the
// secondary display for the current frame instead of the HUD. Call on the render thread.
void DualScreenHUD_ShowMenuTextureThisFrame(uint32_t glTexture);

#ifndef __cplusplus
// Draws the HUD framebuffer's contents onto the current (main) framebuffer, in the centred 4:3 area,
// keeping its transparency. Call after gsSPResetFB. Defined in DualScreenHUDDraw.c.
void DualScreenHUD_DrawHudOnMainScreen(Gfx** gfxp, s32 hudFrameBuffer);

// Draws the bottom-screen background for the current page (game textures from the player's own archive)
// stretched over the whole 320x240 buffer currently bound: the "Select Item" panel behind the checklist, or
// the "Quest Status" panel with the quest items the player owns. Defined in DualScreenHUDDraw.c.
void DualScreenHUD_DrawBackground(Gfx** gfxp);

// Quest Status page contents (medallions, stones, songs, ...), drawn over the quest panel. DuoQuestPage.c.
void DuoQuestPage_Draw(Gfx** gfxp);

// Draws a translucent dark rectangle (native 320x240 coordinates) for text readability.
void DualScreenHUD_DrawDarkPanel(Gfx** gfxp, s32 x0, s32 y0, s32 x1, s32 y1, u8 alpha);

// Bottom-screen-only extras drawn into the HUD buffer after the top-screen copy: the checklist and its backing.
void DualScreenHUD_DrawBottomScreenExtras(Gfx** gfxp);
#endif

#ifdef __cplusplus
}
#endif

#endif // DUAL_SCREEN_HUD_H
