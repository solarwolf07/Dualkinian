// Duo build: small drawing helpers for the bottom screen (native 320x240 coordinates of the buffer currently
// bound), and the pause screen's Quest Status panel. Game textures are resource paths, loaded at runtime from
// the player's own extracted archive.
#include "global.h"
#include "soh/OTRGlobals.h"
#include "DualScreenHUD.h"
#include "textures/icon_item_static/icon_item_static.h"
#include "textures/icon_item_nes_static/icon_item_nes_static.h"

// The "Quest Status" page: 15 IA8 80x32 tiles, 3 columns x 5 rows, listed column by column
// (sQuestStatusENGTexs in z_kaleido_scope_PAL.c).
static void* sDuoQuestTiles[15] = {
    gPauseQuestStatus00ENGTex, gPauseQuestStatus01Tex,    gPauseQuestStatus02Tex,    gPauseQuestStatus03Tex,
    gPauseQuestStatus04Tex,    gPauseQuestStatus10ENGTex, gPauseQuestStatus11Tex,    gPauseQuestStatus12Tex,
    gPauseQuestStatus13Tex,    gPauseQuestStatus14Tex,    gPauseQuestStatus20ENGTex, gPauseQuestStatus21Tex,
    gPauseQuestStatus22Tex,    gPauseQuestStatus23Tex,    gPauseQuestStatus24Tex,
};

void DualScreenHUD_DrawRect(Gfx** gfxp, int32_t x0, int32_t y0, int32_t x1, int32_t y1, uint8_t r, uint8_t g,
                            uint8_t b, uint8_t a) {
    Gfx* gfx = *gfxp;
    gDPPipeSync(gfx++);
    gDPSetCycleType(gfx++, G_CYC_1CYCLE);
    gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    gDPSetRenderMode(gfx++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetCombineMode(gfx++, G_CC_PRIMITIVE, G_CC_PRIMITIVE);
    gDPSetPrimColor(gfx++, 0, 0, r, g, b, a);
    gDPFillRectangle(gfx++, x0, y0, x1, y1);
    gDPPipeSync(gfx++);
    *gfxp = gfx;
}

void DualScreenHUD_DrawTexture(Gfx** gfxp, const void* tex, int32_t fmt, int32_t siz, int32_t texW, int32_t texH,
                               float x0, float y0, float x1, float y1, uint8_t r, uint8_t g, uint8_t b, uint8_t a) {
    Gfx* gfx = *gfxp;
    s32 dsdx;
    s32 dtdy;
    if (x1 <= x0 || y1 <= y0) {
        return;
    }
    dsdx = (s32)((texW * 1024.0f) / (x1 - x0));
    dtdy = (s32)((texH * 1024.0f) / (y1 - y0));

    gDPPipeSync(gfx++);
    gDPSetCycleType(gfx++, G_CYC_1CYCLE);
    gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    gDPSetRenderMode(gfx++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetTextureFilter(gfx++, G_TF_BILERP);
    gDPSetTexturePersp(gfx++, G_TP_NONE);
    gDPSetCombineMode(gfx++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);
    gDPSetPrimColor(gfx++, 0, 0, r, g, b, a);
    if (siz == G_IM_SIZ_32b) {
        gDPLoadTextureBlock(gfx++, tex, G_IM_FMT_RGBA, G_IM_SIZ_32b, texW, texH, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                            G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    } else if (siz == G_IM_SIZ_16b) {
        gDPLoadTextureBlock(gfx++, tex, fmt, G_IM_SIZ_16b, texW, texH, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                            G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    } else if (siz == G_IM_SIZ_4b) {
        gDPLoadTextureBlock_4b(gfx++, tex, fmt, texW, texH, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                               G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    } else {
        gDPLoadTextureBlock(gfx++, tex, fmt, G_IM_SIZ_8b, texW, texH, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                            G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    }
    gSPTextureRectangle(gfx++, (s32)(x0 * 4.0f), (s32)(y0 * 4.0f), (s32)(x1 * 4.0f), (s32)(y1 * 4.0f),
                        G_TX_RENDERTILE, 0, 0, dsdx, dtdy);
    gDPPipeSync(gfx++);
    *gfxp = gfx;
}

void DualScreenHUD_DrawQuestPanel(Gfx** gfxp) {
    // Page tint, like the pause screen's vertex colours (pageColors in z_kaleido_scope_PAL.c): darker at
    // the top and bottom rows, lighter in the middle.
    static const u8 kRowTint[5][3] = {
        { 10, 50, 80 }, { 40, 75, 105 }, { 70, 100, 130 }, { 40, 75, 105 }, { 10, 50, 80 },
    };
    Gfx* gfx = *gfxp;
    s32 col;
    s32 row;

    gDPPipeSync(gfx++);
    gDPSetCycleType(gfx++, G_CYC_1CYCLE);
    gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    gDPSetRenderMode(gfx++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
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
            gDPLoadTextureBlock(gfx++, sDuoQuestTiles[col * 5 + row], G_IM_FMT_IA, G_IM_SIZ_8b, 80, 32, 0,
                                G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            gSPTextureRectangle(gfx++, xl, yl, xh, yh, G_TX_RENDERTILE, 0, 0, 768, 683);
        }
    }
    gDPPipeSync(gfx++);
    *gfxp = gfx;
}
