// Duo test build: draws a copy of the Dual Screen HUD framebuffer onto the main screen, so the HUD shows on
// both screens while Interface_Draw still runs only once per frame (it also updates game timers).
// Modelled on FB_DrawFromFramebuffer in soh/framebuffer_effects.c, but alpha comes from the texture so the
// cleared (transparent) parts of the HUD buffer don't cover the game.
#include "global.h"
#include "soh/OTRGlobals.h"
#include "DualScreenHUD.h"
#include "DuoCheckListPrototype.h"
// Resource paths only: the textures are loaded at runtime from the player's own extracted archive.
#include "textures/icon_item_static/icon_item_static.h"
#include "textures/icon_item_nes_static/icon_item_nes_static.h"

// The pause menu's "Select Item" page: 15 IA8 80x32 tiles, 3 columns x 5 rows, listed column by column
// (same order as sSelectItemENGTexs in z_kaleido_scope_PAL.c). Row 0 holds the page title.
static void* sDuoBackgroundTiles[15] = {
    gPauseSelectItem00ENGTex, gPauseSelectItem01Tex,    gPauseSelectItem02Tex, gPauseSelectItem03Tex,
    gPauseSelectItem04Tex,    gPauseSelectItem10ENGTex, gPauseSelectItem11Tex, gPauseSelectItem12Tex,
    gPauseSelectItem13Tex,    gPauseSelectItem14Tex,    gPauseSelectItem20ENGTex, gPauseSelectItem21Tex,
    gPauseSelectItem22Tex,    gPauseSelectItem23Tex,    gPauseSelectItem24Tex,
};

// The "Quest Status" page, same layout (sQuestStatusENGTexs in z_kaleido_scope_PAL.c).
static void* sDuoQuestTiles[15] = {
    gPauseQuestStatus00ENGTex, gPauseQuestStatus01Tex,    gPauseQuestStatus02Tex,    gPauseQuestStatus03Tex,
    gPauseQuestStatus04Tex,    gPauseQuestStatus10ENGTex, gPauseQuestStatus11Tex,    gPauseQuestStatus12Tex,
    gPauseQuestStatus13Tex,    gPauseQuestStatus14Tex,    gPauseQuestStatus20ENGTex, gPauseQuestStatus21Tex,
    gPauseQuestStatus22Tex,    gPauseQuestStatus23Tex,    gPauseQuestStatus24Tex,
};

void DualScreenHUD_DrawDarkPanel(Gfx** gfxp, s32 x0, s32 y0, s32 x1, s32 y1, u8 alpha) {
    Gfx* gfx = *gfxp;
    gDPPipeSync(gfx++);
    gDPSetCycleType(gfx++, G_CYC_1CYCLE);
    gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    gDPSetRenderMode(gfx++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineMode(gfx++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(gfx++, 0, 0, 0, 0, 0, alpha);
    gDPFillRectangle(gfx++, x0, y0, x1, y1);
    gDPPipeSync(gfx++);
    *gfxp = gfx;
}

void DualScreenHUD_DrawBackground(Gfx** gfxp) {
    // Page tint, like the pause screen's vertex colours (pageColors[0] in z_kaleido_scope_PAL.c): darker at
    // the top and bottom rows, lighter in the middle.
    static const u8 kRowTint[5][3] = {
        { 10, 50, 80 }, { 40, 75, 105 }, { 70, 100, 130 }, { 40, 75, 105 }, { 10, 50, 80 },
    };
    const u8 questPage = DualScreenHUD_GetBottomPage() == DUO_PAGE_QUEST;
    void** tiles = questPage ? sDuoQuestTiles : sDuoBackgroundTiles;
    Gfx* gfx = *gfxp;
    s32 col;
    s32 row;

    gDPPipeSync(gfx++);
    gDPSetCycleType(gfx++, G_CYC_1CYCLE);
    gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    gDPSetRenderMode(gfx++, G_RM_OPA_SURF, G_RM_OPA_SURF2);
    gDPSetTextureFilter(gfx++, G_TF_BILERP);
    gDPSetTexturePersp(gfx++, G_TP_NONE);
    gDPSetCombineMode(gfx++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);

    // Stretch the 240x160 page over the 320x240 buffer: each 80x32 tile becomes ~106.7x48.
    // Coordinates are 10.2 fixed point; dsdx/dtdy are texels per pixel in 5.10 (80/106.7 and 32/48).
    for (col = 0; col < 3; col++) {
        for (row = 0; row < 5; row++) {
            s32 xl = (col * SCREEN_WIDTH * 4) / 3;
            s32 xh = ((col + 1) * SCREEN_WIDTH * 4) / 3;
            s32 yl = (row * SCREEN_HEIGHT * 4) / 5;
            s32 yh = ((row + 1) * SCREEN_HEIGHT * 4) / 5;

            gDPPipeSync(gfx++);
            gDPSetPrimColor(gfx++, 0, 0, kRowTint[row][0], kRowTint[row][1], kRowTint[row][2], 255);
            gDPLoadTextureBlock(gfx++, tiles[col * 5 + row], G_IM_FMT_IA, G_IM_SIZ_8b, 80, 32, 0,
                                G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle(gfx++, xl, yl, xh, yh, G_TX_RENDERTILE, 0, 0, 768, 683);
        }
    }

    *gfxp = gfx;

    if (questPage) {
        DuoQuestPage_Draw(gfxp);
    } else {
        // Hide the page title ("SELECT ITEM") while keeping the frame visible.
        DualScreenHUD_DrawDarkPanel(gfxp, 0, 0, SCREEN_WIDTH - 1, SCREEN_HEIGHT / 5 - 1, 200);
    }
}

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

void DualScreenHUD_DrawBottomScreenExtras(Gfx** gfxp) {
    if (DualScreenHUD_GetBottomPage() != DUO_PAGE_CHECKLIST) {
        return;
    }
    // Dark backing behind the checklist rows (text rows 9-24 of the 8x8 grid) so it stays readable over the
    // background panel.
    DualScreenHUD_DrawDarkPanel(gfxp, 4, 9 * 8 - 2, SCREEN_WIDTH - 5, 25 * 8 + 1, 190);
    DuoCheckList_Draw(gfxp);
}
