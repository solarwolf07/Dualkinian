// Duo build: contents of the bottom screen's Quest Status page: the quest items the player owns
// (medallions, spiritual stones, songs, Stone of Agony, Gerudo Card, Gold Skulltula count, heart pieces),
// drawn over the stretched "Quest Status" panel (DualScreenHUD_DrawBackground) into the background buffer.
//
// Positions and colours follow the game's own pause screen (KaleidoScope_InitVertices in
// z_kaleido_scope_PAL.c and KaleidoScope_DrawQuestStatus in z_kaleido_collect.c), mapped from the pause
// page's coordinates (x -120..120, y 80..-80, y up) onto the 320x240 buffer. Display only: no cursor and no
// song playback. Textures are resource paths, loaded at runtime from the player's own archive.
#include "global.h"
#include "DualScreenHUD.h"
#include "textures/icon_item_static/icon_item_static.h"

extern const char* digitTextures[]; // z_parameter.c: counter digits 0-9, I8 8x16

// Page-space top-left corner of each quest slot (D_8082B138 / D_8082B198 in z_kaleido_scope_PAL.c),
// indexed like the quest vertices: 0-5 medallions, 6-17 songs, 18-20 stones, 21 Stone of Agony,
// 22 Gerudo Card, 23 Gold Skulltula, 24 heart pieces, 41-46 token count digits (shadow, then front).
static const s16 sSlotX[] = {
    74,  74,  46,  18,  18,  46,   -108, -90,  -72, -54, -36, -18, -108, -90, -72, -54,
    -36, -18, 20,  46,  72,  -110, -86,  -110, -54, -98, -86, -74, -62,  -50, -38, -26,
    -14, -98, -86, -74, -62, -50,  -38,  -26,  -14, -88, -81, -72, -90,  -83, -74,
};
static const s16 sSlotY[] = {
    38, 6,   -12, 6,   38,  56,  -20, -20, -20, -20, -20, -20, 2,   2,   2,   2,   2,   2,  -46, -46, -46, 58, 58, 34,
    58, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, -52, 34, 34,  34,  36,  36, 36,
};
static const s16 sSlotSize[] = {
    24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24, 24,
    48, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16, 16,
};

// Song note colours, Minuet .. Song of Storms (D_8082A164 / D_8082A17C / D_8082A194).
static const u8 sSongColors[12][3] = {
    { 150, 255, 100 }, { 255, 80, 40 },   { 100, 150, 255 }, { 255, 160, 0 },
    { 255, 100, 255 }, { 255, 240, 100 }, { 255, 255, 255 }, { 255, 255, 255 },
    { 255, 255, 255 }, { 255, 255, 255 }, { 255, 255, 255 }, { 255, 255, 255 },
};

#define PAGE_TO_SCREEN_X(px) (((f32)(px) + 120.0f) * (SCREEN_WIDTH / 240.0f))
#define PAGE_TO_SCREEN_Y(py) ((80.0f - (f32)(py)) * (SCREEN_HEIGHT / 160.0f))

// Draws the loaded texture (texW x texH texels) into the page-space rectangle with top-left (px, py)
// (y up) and size w x h, stretched like the panel behind it.
static Gfx* DrawPageRect(Gfx* gfx, s32 px, s32 py, s32 w, s32 h, s32 texW, s32 texH) {
    f32 x0 = PAGE_TO_SCREEN_X(px);
    f32 y0 = PAGE_TO_SCREEN_Y(py);
    f32 x1 = PAGE_TO_SCREEN_X(px + w);
    f32 y1 = PAGE_TO_SCREEN_Y(py - h);
    // Texels per pixel in s5.10 fixed point.
    s32 dsdx = (s32)((texW * 1024.0f) / (x1 - x0));
    s32 dtdy = (s32)((texH * 1024.0f) / (y1 - y0));
    gSPTextureRectangle(gfx++, (s32)(x0 * 4.0f), (s32)(y0 * 4.0f), (s32)(x1 * 4.0f), (s32)(y1 * 4.0f),
                        G_TX_RENDERTILE, 0, 0, dsdx, dtdy);
    return gfx;
}

// Slot rectangles as the pause screen builds them: medallions at full size, other slots inset by 2.
static Gfx* DrawSlot(Gfx* gfx, s32 slot, s32 texW, s32 texH) {
    if (slot < 6) {
        return DrawPageRect(gfx, sSlotX[slot], sSlotY[slot], sSlotSize[slot], sSlotSize[slot], texW, texH);
    }
    s32 width = (slot >= 6 && slot <= 17) ? 16 : sSlotSize[slot];
    return DrawPageRect(gfx, sSlotX[slot] + 2, sSlotY[slot] - 2, width - 4, sSlotSize[slot] - 4, texW, texH);
}

static Gfx* LoadIconRGBA32(Gfx* gfx, void* texture, s32 size) {
    gDPLoadTextureBlock(gfx++, texture, G_IM_FMT_RGBA, G_IM_SIZ_32b, size, size, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    return gfx;
}

void DuoQuestPage_Draw(Gfx** gfxp) {
    Gfx* gfx = *gfxp;
    s32 i;

    gDPPipeSync(gfx++);
    gDPSetCycleType(gfx++, G_CYC_1CYCLE);
    gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
    gDPSetRenderMode(gfx++, G_RM_XLU_SURF, G_RM_XLU_SURF2);
    gDPSetTextureFilter(gfx++, G_TF_BILERP);
    gDPSetTexturePersp(gfx++, G_TP_NONE);
    gDPSetCombineMode(gfx++, G_CC_MODULATERGBA_PRIM, G_CC_MODULATERGBA_PRIM);
    gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, 255);

    // Medallions.
    for (i = 0; i < 6; i++) {
        if (CHECK_QUEST_ITEM(QUEST_MEDALLION_FOREST + i)) {
            gfx = LoadIconRGBA32(gfx, gItemIcons[ITEM_MEDALLION_FOREST + i], 24);
            gfx = DrawSlot(gfx, i, 24, 24);
        }
    }
    // Spiritual stones.
    for (i = 0; i < 3; i++) {
        if (CHECK_QUEST_ITEM(QUEST_KOKIRI_EMERALD + i)) {
            gfx = LoadIconRGBA32(gfx, gItemIcons[ITEM_KOKIRI_EMERALD + i], 24);
            gfx = DrawSlot(gfx, 18 + i, 24, 24);
        }
    }
    // Stone of Agony, Gerudo Card, Gold Skulltula icon.
    for (i = 0; i < 3; i++) {
        if (CHECK_QUEST_ITEM(QUEST_STONE_OF_AGONY + i)) {
            gfx = LoadIconRGBA32(gfx, gItemIcons[ITEM_STONE_OF_AGONY + i], 24);
            gfx = DrawSlot(gfx, 21 + i, 24, 24);
        }
    }

    // Songs: one coloured note each. colour = prim * texel intensity, alpha = texel alpha.
    gDPPipeSync(gfx++);
    gDPSetCombineLERP(gfx++, PRIMITIVE, ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0, PRIMITIVE,
                      ENVIRONMENT, TEXEL0, ENVIRONMENT, TEXEL0, 0, PRIMITIVE, 0);
    gDPSetEnvColor(gfx++, 0, 0, 0, 255);
    gDPLoadTextureBlock(gfx++, gSongNoteTex, G_IM_FMT_IA, G_IM_SIZ_8b, 16, 24, 0, G_TX_NOMIRROR | G_TX_CLAMP,
                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
    for (i = 0; i < 12; i++) {
        if (CHECK_QUEST_ITEM(QUEST_SONG_MINUET + i)) {
            gDPPipeSync(gfx++);
            gDPSetPrimColor(gfx++, 0, 0, sSongColors[i][0], sSongColors[i][1], sSongColors[i][2], 255);
            gfx = DrawSlot(gfx, 6 + i, 16, 24);
        }
    }

    // Heart pieces collected towards the next container (0-3), in red like the pause screen.
    {
        s32 pieces = (gSaveContext.inventory.questItems & 0xF0000000) >> 0x1C;
        if (pieces != 0) {
            gDPPipeSync(gfx++);
            gDPSetPrimColor(gfx++, 0, 0, 255, 0, 0, 255);
            gDPSetEnvColor(gfx++, 0, 0, 0, 255);
            gDPLoadTextureBlock(gfx++, gItemIcons[0x79 + pieces], G_IM_FMT_IA, G_IM_SIZ_8b, 48, 48, 0,
                                G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK, G_TX_NOMASK,
                                G_TX_NOLOD, G_TX_NOLOD);
            gfx = DrawSlot(gfx, 24, 48, 48);
        }
    }

    // Gold Skulltula token count: black shadow digits (slots 41-43), then white (44-46); red at 100.
    if (CHECK_QUEST_ITEM(QUEST_SKULL_TOKEN)) {
        s32 digits[3];
        s32 pass;
        s32 tokens = gSaveContext.inventory.gsTokens;
        digits[0] = (tokens / 100) % 10;
        digits[1] = (tokens / 10) % 10;
        digits[2] = tokens % 10;

        gDPPipeSync(gfx++);
        gDPSetEnvColor(gfx++, 0, 0, 0, 0);
        for (pass = 0; pass < 2; pass++) {
            s32 started = 0;
            if (pass == 0) {
                gDPSetPrimColor(gfx++, 0, 0, 0, 0, 0, 255);
            } else if (tokens >= 100) {
                gDPSetPrimColor(gfx++, 0, 0, 200, 50, 50, 255);
            } else {
                gDPSetPrimColor(gfx++, 0, 0, 255, 255, 255, 255);
            }
            for (i = 0; i < 3; i++) {
                s32 slot = 41 + pass * 3 + i;
                if (i == 2 || digits[i] != 0 || started) {
                    gDPLoadTextureBlock(gfx++, digitTextures[digits[i]], G_IM_FMT_I, G_IM_SIZ_8b, 8, 16, 0,
                                        G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMIRROR | G_TX_CLAMP, G_TX_NOMASK,
                                        G_TX_NOMASK, G_TX_NOLOD, G_TX_NOLOD);
                    gfx = DrawPageRect(gfx, sSlotX[slot], sSlotY[slot] - 6, 8, 16, 8, 16);
                    started = 1;
                }
            }
        }
    }

    gDPPipeSync(gfx++);
    *gfxp = gfx;
}
