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

static void DuoPanelColors(int32_t panel, Color_RGBA8 colors[4]) {
    s32 i;
    for (i = 0; i < 4; i++) {
        colors[i] = CVarGetColor(sDuoPanelColorCvars[panel][i], sDuoPanelColorDefaults[panel][i]);
    }
}

// The page's tint at screen column x: the 4 colours fade left to right across the 3 tile columns.
static Color_RGBA8 DuoPanelTintAt(const Color_RGBA8 colors[4], float x) {
    float f = x * 3.0f / SCREEN_WIDTH;
    s32 col = (s32)f;
    Color_RGBA8 c;
    float u;
    if (col < 0) {
        col = 0;
    } else if (col > 2) {
        col = 2;
    }
    u = f - (float)col;
    u = u < 0.0f ? 0.0f : (u > 1.0f ? 1.0f : u);
    c.r = (u8)(colors[col].r + (colors[col + 1].r - colors[col].r) * u);
    c.g = (u8)(colors[col].g + (colors[col + 1].g - colors[col].g) * u);
    c.b = (u8)(colors[col].b + (colors[col + 1].b - colors[col].b) * u);
    c.a = 255;
    return c;
}

// Draws the part [sx0,sx1)x[sy0,sy1) of pause page `tilesPanel` (in the page's own 240x160 texels: 3x5 tiles of
// 80x32) stretched into the screen rectangle [dx0,dx1)x[dy0,dy1), tinted with `colors` by screen column. Pieces
// are cut at tile edges, and into ~10.7px wide slices so the tint can fade (texture rectangles take one colour).
static void DuoDrawPageRegion(Gfx** gfxp, int32_t tilesPanel, const Color_RGBA8 colors[4], float sx0, float sy0,
                              float sx1, float sy1, float dx0, float dy0, float dx1, float dy1) {
    const float sliceW = SCREEN_WIDTH / 30.0f;
    Gfx* gfx = *gfxp;
    float kx;
    float ky;
    s32 dsdx;
    s32 dtdy;
    s32 col;
    s32 row;

    if (sx1 <= sx0 || sy1 <= sy0 || dx1 <= dx0 || dy1 <= dy0) {
        return;
    }
    kx = (dx1 - dx0) / (sx1 - sx0); // screen pixels per texel
    ky = (dy1 - dy0) / (sy1 - sy0);
    dsdx = (s32)(1024.0f / kx + 0.5f);
    dtdy = (s32)(1024.0f / ky + 0.5f);

    gDPPipeSync(gfx++);
    gDPSetCycleType(gfx++, G_CYC_1CYCLE);
    gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    gDPSetRenderMode(gfx++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetTextureFilter(gfx++, G_TF_BILERP);
    gDPSetTexturePersp(gfx++, G_TP_NONE);
    gDPSetCombineMode(gfx++, G_CC_MODULATEIA_PRIM, G_CC_MODULATEIA_PRIM);

    for (col = 0; col < 3; col++) {
        for (row = 0; row < 5; row++) {
            const float tx0 = (float)(col * 80);
            const float ty0 = (float)(row * 32);
            const float ix0 = sx0 > tx0 ? sx0 : tx0;
            const float ix1 = sx1 < tx0 + 80.0f ? sx1 : tx0 + 80.0f;
            const float iy0 = sy0 > ty0 ? sy0 : ty0;
            const float iy1 = sy1 < ty0 + 32.0f ? sy1 : ty0 + 32.0f;
            float px0;
            float px1;
            s32 yl;
            s32 yh;
            s32 t;
            float x;
            if (ix1 <= ix0 || iy1 <= iy0) {
                continue;
            }
            px0 = dx0 + (ix0 - sx0) * kx;
            px1 = dx0 + (ix1 - sx0) * kx;
            yl = (s32)(4.0f * (dy0 + (iy0 - sy0) * ky) + 0.5f);
            yh = (s32)(4.0f * (dy0 + (iy1 - sy0) * ky) + 0.5f);
            t = (s32)((iy0 - ty0) * 32.0f + 0.5f);

            gDPPipeSync(gfx++);
            gDPLoadTextureBlock(gfx++, sDuoPanelTiles[tilesPanel][col * 5 + row], G_IM_FMT_IA, G_IM_SIZ_8b, 80, 32,
                                0, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            x = px0;
            while (x < px1 - 0.01f) {
                float next = ((float)(s32)(x / sliceW + 0.001f) + 1.0f) * sliceW;
                s32 xl;
                s32 xh;
                float s;
                Color_RGBA8 tint;
                if (next > px1) {
                    next = px1;
                }
                xl = (s32)(4.0f * x + 0.5f);
                xh = (s32)(4.0f * next + 0.5f);
                // Texel column at the rounded left edge, so neighbouring pieces line up.
                s = ix0 + ((float)xl / 4.0f - px0) / kx - tx0;
                if (s < 0.0f) {
                    s = 0.0f;
                }
                tint = DuoPanelTintAt(colors, (x + next) / 2.0f);
                if (xh > xl && yh > yl) {
                    gDPSetPrimColor(gfx++, 0, 0, tint.r, tint.g, tint.b, 255);
                    gSPTextureRectangle(gfx++, xl, yl, xh, yh, G_TX_RENDERTILE, (s32)(s * 32.0f + 0.5f), t, dsdx,
                                        dtdy);
                }
                x = next;
            }
        }
    }
    gDPPipeSync(gfx++);
    *gfxp = gfx;
}

void DualScreenHUD_DrawPausePanel(Gfx** gfxp, int32_t panel, uint8_t plainTitle) {
    Color_RGBA8 colors[4];
    if (panel < 0 || panel >= DUO_PANEL_COUNT) {
        return;
    }
    DuoPanelColors(panel, colors);
    // Stretch the 240x160 page over the 320x240 buffer.
    DuoDrawPageRegion(gfxp, panel, colors, 0.0f, 0.0f, 240.0f, 160.0f, 0.0f, 0.0f, SCREEN_WIDTH, SCREEN_HEIGHT);
    if (plainTitle) {
        // The name plate's lettering (e.g. "MAP") lies in texels x 96..144, above the stone bar's bottom edge
        // (texel row 20). Cover it with the same spot of the top-left tile, which there is plain stone with the
        // same bar edges.
        DuoDrawPageRegion(gfxp, panel, colors, 16.0f, 0.0f, 64.0f, 20.0f, 128.0f, 0.0f, 192.0f, 30.0f);
    }
}

// The Map page's stone slab (with its recessed window) sits at page texels x 76..222, y 30..142, off to the right
// of the page's black window. Measured from the texture: bevel highlight at x 76-77 / y 30-31, dark edge at
// x 220-221 / y 140-141; the recess's shadow lines at x 84-85 / y 52-53 and highlight lines at x 182-183 /
// y 134-135. DualScreenHUD_DrawStoneBox rebuilds it at any size from these strips: fixed strips keep their size
// (edges, borders and the recess's lines), stretch strips share what's left (plain recess stone). The small boxes
// on the slab's right (texels 186..214) and most of its thick top border (33..48) are left out.
typedef struct {
    float s0, s1;
    uint8_t stretch;
} DuoSlabStrip;
static const DuoSlabStrip sDuoSlabXs[] = { { 76, 87, 0 }, { 100, 170, 1 }, { 176, 186, 0 }, { 214, 222, 0 } };
static const DuoSlabStrip sDuoSlabYs[] = { { 30, 33, 0 }, { 48, 58, 0 }, { 62, 124, 1 }, { 124, 142, 0 } };
#define DUO_SLAB_STRIPS 4
// The recess's inside (between its shadow and highlight lines), in page texels.
#define DUO_SLAB_RECESS_X0 86.0f
#define DUO_SLAB_RECESS_X1 182.0f
#define DUO_SLAB_RECESS_Y0 54.0f
#define DUO_SLAB_RECESS_Y1 134.0f

// Lays strips out along [d0,d1): fixed strips at `scale` pixels per texel, stretch strips sharing the rest.
// Writes each strip's start to pos[0..DUO_SLAB_STRIPS] (pos[DUO_SLAB_STRIPS] = d1).
static void DuoLayoutStrips(const DuoSlabStrip* strips, float scale, float d0, float d1, float* pos) {
    float fixedW = 0.0f;
    float stretchSrc = 0.0f;
    float stretchK;
    s32 i;
    for (i = 0; i < DUO_SLAB_STRIPS; i++) {
        if (strips[i].stretch) {
            stretchSrc += strips[i].s1 - strips[i].s0;
        } else {
            fixedW += (strips[i].s1 - strips[i].s0) * scale;
        }
    }
    stretchK = (d1 - d0 - fixedW) / stretchSrc;
    if (stretchK < 0.0f) {
        stretchK = 0.0f;
    }
    pos[0] = d0;
    for (i = 0; i < DUO_SLAB_STRIPS; i++) {
        pos[i + 1] = pos[i] + (strips[i].s1 - strips[i].s0) * (strips[i].stretch ? stretchK : scale);
    }
    pos[DUO_SLAB_STRIPS] = d1;
}

// Where page texel coordinate `v` (inside strip set `strips`, laid out at `pos`) lands on screen.
static float DuoStripMap(const DuoSlabStrip* strips, const float* pos, float v) {
    s32 i;
    for (i = 0; i < DUO_SLAB_STRIPS; i++) {
        if (v >= strips[i].s0 && v <= strips[i].s1) {
            return pos[i] + (v - strips[i].s0) / (strips[i].s1 - strips[i].s0) * (pos[i + 1] - pos[i]);
        }
    }
    return pos[0];
}

void DualScreenHUD_DrawStoneBox(Gfx** gfxp, int32_t colorPanel, float x0, float y0, float x1, float y1,
                                float* recess) {
    // The page is drawn 320/240 = 4/3 px per texel across and 240/160 = 1.5 down; fixed strips keep that.
    float xs[DUO_SLAB_STRIPS + 1];
    float ys[DUO_SLAB_STRIPS + 1];
    Color_RGBA8 colors[4];
    s32 i;
    s32 j;
    if (colorPanel < 0 || colorPanel >= DUO_PANEL_COUNT) {
        return;
    }
    DuoPanelColors(colorPanel, colors);
    DuoLayoutStrips(sDuoSlabXs, 4.0f / 3.0f, x0, x1, xs);
    DuoLayoutStrips(sDuoSlabYs, 1.5f, y0, y1, ys);
    for (j = 0; j < DUO_SLAB_STRIPS; j++) {
        for (i = 0; i < DUO_SLAB_STRIPS; i++) {
            DuoDrawPageRegion(gfxp, DUO_PANEL_MAP, colors, sDuoSlabXs[i].s0, sDuoSlabYs[j].s0, sDuoSlabXs[i].s1,
                              sDuoSlabYs[j].s1, xs[i], ys[j], xs[i + 1], ys[j + 1]);
        }
    }
    if (recess != NULL) {
        recess[0] = DuoStripMap(sDuoSlabXs, xs, DUO_SLAB_RECESS_X0);
        recess[1] = DuoStripMap(sDuoSlabYs, ys, DUO_SLAB_RECESS_Y0);
        recess[2] = DuoStripMap(sDuoSlabXs, xs, DUO_SLAB_RECESS_X1);
        recess[3] = DuoStripMap(sDuoSlabYs, ys, DUO_SLAB_RECESS_Y1);
    }
}

void DualScreenHUD_DrawFramePanel(Gfx** gfxp, int32_t colorPanel) {
    Color_RGBA8 colors[4];
    if (colorPanel < 0 || colorPanel >= DUO_PANEL_COUNT) {
        return;
    }
    DuoPanelColors(colorPanel, colors);
    DuoDrawPageRegion(gfxp, DUO_PANEL_MAP, colors, 0.0f, 0.0f, 240.0f, 160.0f, 0.0f, 0.0f, SCREEN_WIDTH,
                      SCREEN_HEIGHT);
    DuoDrawPageRegion(gfxp, DUO_PANEL_MAP, colors, 16.0f, 0.0f, 64.0f, 20.0f, 128.0f, 0.0f, 192.0f, 30.0f);
    // Black out the slab (page texels 74..224 x 28..144, all inside the page's black window: x 10..230, y 20..150).
    DualScreenHUD_DrawRect(gfxp, 98, 42, 299, 216, 0, 0, 0, 255);
}
