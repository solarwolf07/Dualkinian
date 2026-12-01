// Duo build: game-font text for the bottom screen. See DuoFontText.h.
// Drawing follows Message_DrawTextChar (z_message_PAL.c): an I4 16x16 glyph, colour from the primitive
// colour, alpha from the glyph, with a black drop shadow.
#include "global.h"
#include "soh/ShipUtils.h"
#include "DuoFontText.h"

#define DUO_FONT_CELL 16

void DuoFont_Begin(Gfx** gfxp) {
    Gfx* gfx = *gfxp;
    gDPPipeSync(gfx++);
    gDPSetCycleType(gfx++, G_CYC_1CYCLE);
    gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    gDPSetRenderMode(gfx++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetTextureFilter(gfx++, G_TF_BILERP);
    gDPSetTexturePersp(gfx++, G_TP_NONE);
    gDPSetCombineLERP(gfx++, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE, 0, 0, 0, 0, PRIMITIVE, TEXEL0, 0, PRIMITIVE,
                      0);
    *gfxp = gfx;
}

f32 DuoFont_Width(const char* text, f32 scale) {
    f32 width = 0.0f;
    for (; *text != '\0'; text++) {
        width += Ship_GetCharFontWidth((u8)*text) * scale;
    }
    return width;
}

// One glyph cell at (x, y), cut to rows [clipTop, clipBottom): the top cut moves the first texture row (t, s10.5).
static Gfx* DrawGlyphQuad(Gfx* gfx, f32 x, f32 y, f32 size, f32 scale, s32 texStep, f32 clipTop, f32 clipBottom) {
    f32 y0 = y;
    f32 y1 = y + size;
    s32 t = 0;
    if (y0 < clipTop) {
        y0 = clipTop;
    }
    if (y1 > clipBottom) {
        y1 = clipBottom;
    }
    if (y1 <= y0) {
        return gfx;
    }
    // Rectangle corners are in quarter pixels; start the texture at the texel under the (rounded) top edge.
    s32 top4 = (s32)(y0 * 4.0f);
    t = (s32)(((top4 / 4.0f) - y) / scale * 32.0f);
    if (t < 0) {
        t = 0;
    }
    gSPTextureRectangle(gfx++, (s32)(x * 4.0f), top4, (s32)((x + size) * 4.0f), (s32)(y1 * 4.0f), G_TX_RENDERTILE, 0,
                        t, texStep, texStep);
    return gfx;
}

f32 DuoFont_Draw(Gfx** gfxp, f32 x, f32 y, f32 scale, const char* text, u8 r, u8 g, u8 b, f32 maxX, f32 clipTop,
                 f32 clipBottom) {
    Gfx* gfx = *gfxp;
    const f32 size = DUO_FONT_CELL * scale;
    const s32 texStep = (s32)(1024.0f / scale); // texels per pixel, s5.10
    const f32 shadow = 1.0f;

    for (; *text != '\0'; text++) {
        u8 c = (u8)*text;
        f32 advance = Ship_GetCharFontWidth(c) * scale;
        if (x + advance > maxX) {
            break;
        }
        if (c != ' ') {
            gDPPipeSync(gfx++);
            gDPLoadTextureBlock_4b(gfx++, Ship_GetCharFontTexture(c), G_IM_FMT_I, DUO_FONT_CELL, DUO_FONT_CELL, 0,
                                   G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                   G_TX_NOLOD, G_TX_NOLOD);
            gDPSetPrimColor(gfx++, 0, 0, 0, 0, 0, 255);
            gfx = DrawGlyphQuad(gfx, x + shadow, y + shadow, size, scale, texStep, clipTop, clipBottom);
            gDPPipeSync(gfx++);
            gDPSetPrimColor(gfx++, 0, 0, r, g, b, 255);
            gfx = DrawGlyphQuad(gfx, x, y, size, scale, texStep, clipTop, clipBottom);
        }
        x += advance;
    }

    *gfxp = gfx;
    return x;
}
