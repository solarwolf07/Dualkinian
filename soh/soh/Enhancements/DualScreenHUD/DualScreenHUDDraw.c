// Duo test build: draws a copy of the Dual Screen HUD framebuffer onto the main screen, so the HUD shows on
// both screens while Interface_Draw still runs only once per frame (it also updates game timers).
// Modelled on FB_DrawFromFramebuffer in soh/framebuffer_effects.c, but alpha comes from the texture so the
// cleared (transparent) parts of the HUD buffer don't cover the game.
#include "global.h"
#include "soh/OTRGlobals.h"
#include "DualScreenHUD.h"

void DualScreenHUD_DrawHudOnMainScreen(Gfx** gfxp, s32 hudFrameBuffer) {
    Gfx* gfx = *gfxp;

    if (hudFrameBuffer < 0) {
        return;
    }

    gDPPipeSync(gfx++);
    gSPMatrix(gfx++, &gMtxClear, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_MODELVIEW);
    gDPSetEnvColor(gfx++, 255, 255, 255, 255);

    gDPSetOtherMode(gfx++,
                    G_AD_NOISE | G_CD_NOISE | G_CK_NONE | G_TC_FILT | G_TF_BILERP | G_TT_NONE | G_TL_TILE |
                        G_TD_CLAMP | G_TP_NONE | G_CYC_1CYCLE | G_PM_NPRIMITIVE,
                    G_AC_NONE | G_ZS_PRIM | G_RM_XLU_SURF | G_RM_XLU_SURF2);

    gSPClearGeometryMode(gfx++, G_CULL_BOTH | G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_ZBUFFER);
    gSPSetGeometryMode(gfx++, G_SHADE | G_SHADING_SMOOTH);

    // colour = texel * env, alpha = texel alpha * env alpha
    gDPSetCombineLERP(gfx++, TEXEL0, 0, ENVIRONMENT, 0, TEXEL0, 0, ENVIRONMENT, 0, TEXEL0, 0, ENVIRONMENT, 0, TEXEL0,
                      0, ENVIRONMENT, 0);

    gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);

    // The HUD buffer is render-sized and holds the 320x240 native space stretched across its full width, so
    // sampling all of it into the native 0..SCREEN_WIDTH rectangle (centred 4:3 on a widescreen display)
    // restores the original proportions.
    gDPSetTextureImageFB(gfx++, 0, 0, 0, hudFrameBuffer);
    gDPImageRectangle(gfx++, 0 << 2, 0 << 2, 0, 0, SCREEN_WIDTH << 2, SCREEN_HEIGHT << 2, OTRGetGameRenderWidth(),
                      OTRGetGameRenderHeight(), G_TX_RENDERTILE, OTRGetGameRenderWidth(), OTRGetGameRenderHeight());

    gDPPipeSync(gfx++);
    *gfxp = gfx;
}
