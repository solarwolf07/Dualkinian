// Duo build: small drawing helpers for the bottom screen (native 320x240 coordinates of the buffer currently
// bound), and the pause screen's Quest Status panel. Game textures are resource paths, loaded at runtime from
// the player's own extracted archive.
#include "global.h"
#include "soh/OTRGlobals.h"
#include "DualScreenHUD.h"
#include "textures/icon_item_static/icon_item_static.h"
#include "textures/icon_item_nes_static/icon_item_nes_static.h"
#include "soh/cvar_prefixes.h"
#include <libultraship/bridge/consolevariablebridge.h>

// Pause-screen pages: 15 IA8 80x32 tiles each, 3 columns x 5 rows, listed column by column (the *ENGTexs lists
// in z_kaleido_scope_PAL.c). Indexed by DuoPausePanel.
static void* sDuoPanelTiles[DUO_PANEL_COUNT][15] = {
    {
        gPauseSelectItem00ENGTex, gPauseSelectItem01Tex,    gPauseSelectItem02Tex,    gPauseSelectItem03Tex,
        gPauseSelectItem04Tex,    gPauseSelectItem10ENGTex, gPauseSelectItem11Tex,    gPauseSelectItem12Tex,
        gPauseSelectItem13Tex,    gPauseSelectItem14Tex,    gPauseSelectItem20ENGTex, gPauseSelectItem21Tex,
        gPauseSelectItem22Tex,    gPauseSelectItem23Tex,    gPauseSelectItem24Tex,
    },
    {
        gPauseEquipment00Tex, gPauseEquipment01Tex, gPauseEquipment02Tex, gPauseEquipment03Tex,
        gPauseEquipment04Tex, gPauseEquipment10ENGTex, gPauseEquipment11Tex, gPauseEquipment12Tex,
        gPauseEquipment13Tex, gPauseEquipment14Tex, gPauseEquipment20Tex, gPauseEquipment21Tex,
        gPauseEquipment22Tex, gPauseEquipment23Tex, gPauseEquipment24Tex,
    },
    {
        gPauseMap00Tex, gPauseMap01Tex, gPauseMap02Tex, gPauseMap03Tex, gPauseMap04Tex,
        gPauseMap10ENGTex, gPauseMap11Tex, gPauseMap12Tex, gPauseMap13Tex, gPauseMap14Tex,
        gPauseMap20Tex, gPauseMap21Tex, gPauseMap22Tex, gPauseMap23Tex, gPauseMap24Tex,
    },
    {
        gPauseQuestStatus00ENGTex, gPauseQuestStatus01Tex,    gPauseQuestStatus02Tex,    gPauseQuestStatus03Tex,
        gPauseQuestStatus04Tex,    gPauseQuestStatus10ENGTex, gPauseQuestStatus11Tex,    gPauseQuestStatus12Tex,
        gPauseQuestStatus13Tex,    gPauseQuestStatus14Tex,    gPauseQuestStatus20ENGTex, gPauseQuestStatus21Tex,
        gPauseQuestStatus22Tex,    gPauseQuestStatus23Tex,    gPauseQuestStatus24Tex,
    },
};

// Each page's 4 colours, faded left to right across the 3 columns (A->B, B->C, C->D), as func_80823A0C in
// z_kaleido_scope_PAL.c does with vertex colours. Read from SoH's own Cosmetics Editor options (Kaleido group),
// with the same defaults, so changing them there changes the bottom screen too.
static const char* sDuoPanelColorCvars[DUO_PANEL_COUNT][4] = {
    { CVAR_COSMETIC("Kaleido.ItemSelA.Value"), CVAR_COSMETIC("Kaleido.ItemSelB.Value"),
      CVAR_COSMETIC("Kaleido.ItemSelC.Value"), CVAR_COSMETIC("Kaleido.ItemSelD.Value") },
    { CVAR_COSMETIC("Kaleido.EquipSelA.Value"), CVAR_COSMETIC("Kaleido.EquipSelB.Value"),
      CVAR_COSMETIC("Kaleido.EquipSelC.Value"), CVAR_COSMETIC("Kaleido.EquipSelD.Value") },
    { CVAR_COSMETIC("Kaleido.MapSelDunA.Value"), CVAR_COSMETIC("Kaleido.MapSelDunB.Value"),
      CVAR_COSMETIC("Kaleido.MapSelDunC.Value"), CVAR_COSMETIC("Kaleido.MapSelDunD.Value") },
    { CVAR_COSMETIC("Kaleido.QuestStatusA.Value"), CVAR_COSMETIC("Kaleido.QuestStatusB.Value"),
      CVAR_COSMETIC("Kaleido.QuestStatusC.Value"), CVAR_COSMETIC("Kaleido.QuestStatusD.Value") },
};
static const Color_RGBA8 sDuoPanelColorDefaults[DUO_PANEL_COUNT][4] = {
    { { 10, 50, 80, 255 }, { 70, 100, 130, 255 }, { 70, 100, 130, 255 }, { 10, 50, 80, 255 } },
    { { 10, 50, 40, 255 }, { 90, 100, 60, 255 }, { 90, 100, 60, 255 }, { 10, 50, 40, 255 } },
    { { 80, 40, 30, 255 }, { 140, 60, 60, 255 }, { 140, 60, 60, 255 }, { 80, 40, 30, 255 } },
    { { 80, 80, 50, 255 }, { 120, 120, 70, 255 }, { 120, 120, 70, 255 }, { 80, 80, 50, 255 } },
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

void DualScreenHUD_DrawPausePanel(Gfx** gfxp, int32_t panel, uint8_t plainTitle) {
    // Each tile is drawn as vertical slices so the tint can fade across it (texture rectangles take one colour).
    enum { SLICES = 10, TEXELS_PER_SLICE = 80 / SLICES };
    // plainTitle: the name plate's lettering (e.g. "MAP") lies in slices 2..7 of the top-middle tile, above the
    // stone bar's bottom edge (texel row 20 = 30px down). Those slices are drawn from row 20 down from their own
    // tile, and above it from the same spot of the top-left tile, which there is plain stone with the same bar
    // edges (the frame's shape is the same along the whole top bar).
    enum { TITLE_FIRST_SLICE = 2, TITLE_LAST_SLICE = SLICES - 3, TITLE_TEXEL_ROWS = 20 };
    Gfx* gfx = *gfxp;
    Color_RGBA8 colors[4];
    s32 i;
    s32 col;
    s32 row;
    s32 k;

    if (panel < 0 || panel >= DUO_PANEL_COUNT) {
        return;
    }
    for (i = 0; i < 4; i++) {
        colors[i] = CVarGetColor(sDuoPanelColorCvars[panel][i], sDuoPanelColorDefaults[panel][i]);
    }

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
        const Color_RGBA8 left = colors[col];
        const Color_RGBA8 right = colors[col + 1];
        for (row = 0; row < 5; row++) {
            s32 xl = (col * SCREEN_WIDTH * 4) / 3;
            s32 xh = ((col + 1) * SCREEN_WIDTH * 4) / 3;
            s32 yl = (row * SCREEN_HEIGHT * 4) / 5;
            s32 yh = ((row + 1) * SCREEN_HEIGHT * 4) / 5;

            gDPPipeSync(gfx++);
            gDPLoadTextureBlock(gfx++, sDuoPanelTiles[panel][col * 5 + row], G_IM_FMT_IA, G_IM_SIZ_8b, 80, 32, 0,
                                G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            const s32 titleTile = plainTitle && col == 1 && row == 0;
            const s32 splitY = yl + TITLE_TEXEL_ROWS * 6; // 1.5px per texel row, in 10.2 fixed point
            s32 pass;
            for (pass = 0; pass < (titleTile ? 2 : 1); pass++) {
                if (pass == 1) {
                    gDPPipeSync(gfx++);
                    gDPLoadTextureBlock(gfx++, sDuoPanelTiles[panel][0], G_IM_FMT_IA, G_IM_SIZ_8b, 80, 32, 0,
                                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK,
                                        G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
                }
                for (k = 0; k < SLICES; k++) {
                    const s32 inTitle = titleTile && k >= TITLE_FIRST_SLICE && k <= TITLE_LAST_SLICE;
                    s32 sxl = xl + ((xh - xl) * k) / SLICES;
                    s32 sxh = xl + ((xh - xl) * (k + 1)) / SLICES;
                    s32 syl = yl;
                    s32 syh = yh;
                    s32 t = 0;
                    if (pass == 1 && !inTitle) {
                        continue;
                    }
                    if (inTitle && pass == 0) {
                        syl = splitY;
                        t = TITLE_TEXEL_ROWS << 5;
                    } else if (inTitle) {
                        syh = splitY;
                    }
                    // Tint at the slice's centre, interpolated across the column.
                    s32 u = (2 * k + 1) * 256 / (2 * SLICES); // 0..256
                    u8 r = (u8)(left.r + ((right.r - left.r) * u) / 256);
                    u8 g = (u8)(left.g + ((right.g - left.g) * u) / 256);
                    u8 b = (u8)(left.b + ((right.b - left.b) * u) / 256);
                    gDPSetPrimColor(gfx++, 0, 0, r, g, b, 255);
                    gSPTextureRectangle(gfx++, sxl, syl, sxh, syh, G_TX_RENDERTILE, (k * TEXELS_PER_SLICE) << 5, t,
                                        768, 683);
                }
            }
        }
    }
    gDPPipeSync(gfx++);
    *gfxp = gfx;
}
