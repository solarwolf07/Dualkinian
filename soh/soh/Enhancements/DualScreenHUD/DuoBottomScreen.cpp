// Duo build: the bottom screen. Draws the current page into the bottom-screen framebuffer (bound by
// Play_DrawOverlayElements in z_play.c) and handles touch on it. Runs on the game thread, during Play_Draw.
//
// Pages, swapped with the pause screen's own side buttons and page-turn sounds (no rotation animation):
//   Map          area name, the minimap, touch C-buttons, Ocarina and Boots buttons
//   Checklist    randomizer checks (DuoChecklistPage.cpp), and the same touch item buttons
//   Quest Status the pause screen's quest page (DuoQuestPage.c)
//   Run Stats    SoH's gameplay stats
// All game graphics are resource paths loaded at runtime from the player's own archive; the tracker's own
// shapes (boxes, markers) are drawn procedurally.
#include "DualScreenHUD.h"
#include "DuoBottomMenu.h"
#include "DuoChecklistPage.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

#include "soh/OTRGlobals.h"
#include "soh/ShipUtils.h"
#include "soh/ShipInit.hpp"
#include "soh/cvar_prefixes.h"
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/gameplaystats.h"
#include "soh/Enhancements/cosmetics/cosmeticsTypes.h"

extern "C" {
#include <z64.h>
#include "functions.h"
#include "variables.h"
#include "macros.h"
#include "textures/parameter_static/parameter_static.h"
#include "textures/icon_item_static/icon_item_static.h"
extern PlayState* gPlayState;
}

namespace {

enum DuoPage { PAGE_MAP, PAGE_CHECKLIST, PAGE_QUEST, PAGE_STATS, PAGE_COUNT };

// Page-swap buttons (gLButtonTex / gRButtonTex, IA8 24x32) at the left and right edges.
constexpr float kSideW = 30.0f, kSideH = 40.0f;
constexpr float kSideY0 = 100.0f;
constexpr float kLeftSideX0 = 3.0f;
constexpr float kRightSideX0 = 320.0f - 3.0f - kSideW;
constexpr float kSideHitPad = 10.0f;

// Map page. The area name is centred in the Map panel's top stone bar (y 0..30, where the panel's own "MAP"
// lettering was). Below it, in the panel's black window (about x 15..304, y 31..224), a stone box (the Map page's
// own slab, rebuilt centred: DualScreenHUD_DrawStoneBox) fills the space between the side page buttons and above
// the touch item buttons. The minimap is zoomed to fit, and centred in, the box's recessed window.
constexpr float kTitleBarH = 30.0f;
constexpr float kMapBoxX0 = 36.0f, kMapBoxX1 = 284.0f;
constexpr float kMapBoxY0 = 33.0f;
constexpr float kMapBoxY1Full = 178.0f;    // above the Full layout's buttons (top of the C-down circle: 181)
constexpr float kMapBoxY1Compact = 208.0f; // above the Compact layout's row (circle tops: 211)
constexpr float kMapBoxY1None = 220.0f;
constexpr float kMapMaxZoom = 2.0f;
constexpr float kMapRecessPad = 2.0f;    // space between the recess's edges and the map
constexpr uint8_t kMapRecessShade = 140; // alpha of the black over the recess, so the map stands out from the stone

// Touch item buttons (C-buttons, Ocarina, Boots), shown on the Map and Checklist pages in one of two layouts
// chosen per page in Settings > Dual Screen. DuoChecklistPage.cpp ends its list above them (ListBottom()).
struct RoundButton {
    float x, y;
};
struct ButtonLayout {
    RoundButton cLeft, cDown, cRight, ocarina, boots;
    float radius;
};
// Full: the C-buttons as a diamond on the right, Ocarina and Boots on the left (as in 0.4.0).
constexpr ButtonLayout kFullLayout = {
    { 214.0f, 194.0f }, { 240.0f, 214.0f }, { 266.0f, 194.0f }, { 64.0f, 204.0f }, { 98.0f, 204.0f }, 13.0f
};
// Compact: one row along the bottom edge.
constexpr ButtonLayout kCompactLayout = {
    { 214.0f, 222.0f }, { 240.0f, 222.0f }, { 266.0f, 222.0f }, { 54.0f, 222.0f }, { 80.0f, 222.0f }, 11.0f
};
enum ButtonStyle { BUTTONS_FULL, BUTTONS_COMPACT, BUTTONS_NONE };

constexpr float kTapSlop = 6.0f;
constexpr int kDpadUpButtonIndex = 4; // index of BTN_DUP in sItemButtons (z_player.c)

enum Target { T_NONE, T_SIDE_LEFT, T_SIDE_RIGHT, T_PAGE, T_C_LEFT, T_C_DOWN, T_C_RIGHT, T_OCARINA, T_BOOTS };

// Touch state, in native coordinates.
bool sFingerDown = false;
Target sTarget = T_NONE;
float sDownX = 0.0f, sDownY = 0.0f, sCurX = 0.0f, sCurY = 0.0f;
float sStatsScroll = 0.0f;
float sStatsLastY = 0.0f;
bool sStatsDragging = false;

int sOcarinaPendingFrames = 0; // while > 0, a D-pad Up item press uses the ocarina (see RegisterDuoBottomScreen)

int CurrentPage() {
    int page = CVarGetInteger(CVAR_ENHANCEMENT("DuoBottomPage"), PAGE_MAP);
    return (page >= 0 && page < PAGE_COUNT) ? page : PAGE_MAP;
}

// The item-button layout on `page`, or nullptr when that page shows none.
const ButtonLayout* PageLayout(int page) {
    int style = BUTTONS_NONE;
    if (page == PAGE_MAP) {
        style = CVarGetInteger(CVAR_ENHANCEMENT("DuoMapButtons"), BUTTONS_FULL);
    } else if (page == PAGE_CHECKLIST) {
        style = CVarGetInteger(CVAR_ENHANCEMENT("DuoChecklistButtons"), BUTTONS_COMPACT);
    }
    switch (style) {
        case BUTTONS_FULL:
            return &kFullLayout;
        case BUTTONS_COMPACT:
            return &kCompactLayout;
        default:
            return nullptr;
    }
}

void PlaySfx(u16 sfx) {
    Audio_PlaySfxGeneral(sfx, &gSfxDefaultPos, 4, &gSfxDefaultFreqAndVolScale, &gSfxDefaultFreqAndVolScale,
                         &gSfxDefaultReverb);
}

void SwapPage(int step) {
    int page = ((CurrentPage() + step) % PAGE_COUNT + PAGE_COUNT) % PAGE_COUNT;
    CVarSetInteger(CVAR_ENHANCEMENT("DuoBottomPage"), page);
    CVarSave();
    PlaySfx(step < 0 ? NA_SE_SY_WIN_SCROLL_LEFT : NA_SE_SY_WIN_SCROLL_RIGHT);
}

// Maps a bottom-screen surface pixel to the 320x240 layout (the buffer is shown letterboxed at 4:3).
bool SurfaceToNative(float sx, float sy, float* nx, float* ny) {
    int32_t width = 0;
    int32_t height = 0;
    if (!DualScreenHUD_GetSecondarySize(&width, &height) || width <= 0 || height <= 0) {
        return false;
    }
    float vpX = 0.0f, vpY = 0.0f, vpW = (float)width, vpH = (float)height;
    const float aspect = 320.0f / 240.0f;
    if ((float)width / (float)height > aspect) {
        vpW = height * aspect;
        vpX = (width - vpW) / 2.0f;
    } else {
        vpH = width / aspect;
        vpY = (height - vpH) / 2.0f;
    }
    *nx = (sx - vpX) * 320.0f / vpW;
    *ny = (sy - vpY) * 240.0f / vpH;
    return true;
}

bool InCircle(const RoundButton& b, float radius, float x, float y) {
    float dx = x - b.x;
    float dy = y - b.y;
    return dx * dx + dy * dy <= (radius + 4.0f) * (radius + 4.0f);
}

u8 OcarinaItem() {
    u8 item = gSaveContext.inventory.items[SLOT_OCARINA];
    return (item == ITEM_OCARINA_FAIRY || item == ITEM_OCARINA_TIME) ? item : (u8)ITEM_NONE;
}

bool OwnsBoots(int inv) {
    return CHECK_OWNED_EQUIP(EQUIP_TYPE_BOOTS, inv) != 0;
}

bool ShowBootsButton() {
    return OwnsBoots(EQUIP_INV_BOOTS_IRON) || OwnsBoots(EQUIP_INV_BOOTS_HOVER);
}

// The same conditions under which Player_UpdateItems lets the C-buttons change items (z_player.c).
bool CanChangeEquipmentNow(PlayState* play) {
    Player* player = GET_PLAYER(play);
    if (player == nullptr || play->pauseCtx.state != 0) {
        return false;
    }
    return gSaveContext.health != 0 && play->csCtx.state == CS_STATE_IDLE && player->csAction == 0 &&
           play->transitionTrigger != TRANS_TRIGGER_START && play->activeCamera == CAM_ID_MAIN &&
           !(player->stateFlags1 & (PLAYER_STATE1_CARRYING_ACTOR | PLAYER_STATE1_IN_CUTSCENE | PLAYER_STATE1_TALKING));
}

// Next owned boots, in Kokiri -> Iron -> Hover order, equipped the way the pause screen does it.
void CycleBoots(PlayState* play) {
    if (!CanChangeEquipmentNow(play)) {
        PlaySfx(NA_SE_SY_ERROR);
        return;
    }
    s32 current = CUR_EQUIP_VALUE(EQUIP_TYPE_BOOTS); // 1 = Kokiri, 2 = Iron, 3 = Hover
    for (s32 step = 1; step <= 3; step++) {
        s32 value = ((current - 1 + step) % 3) + 1;
        if (OwnsBoots(value - 1)) {
            if (value != current) {
                Inventory_ChangeEquipment(EQUIP_TYPE_BOOTS, (u16)value);
                Player_SetEquipmentData(play, GET_PLAYER(play));
                PlaySfx(NA_SE_SY_DECIDE);
            }
            return;
        }
    }
}

Color_RGB8 CButtonColor() {
    Color_RGB8 color = { 255, 240, 0 };
    if (CVarGetInteger(CVAR_COSMETIC("HUD.CButtons.Changed"), 0)) {
        color = CVarGetColor24(CVAR_COSMETIC("HUD.CButtons.Value"), color);
    }
    return color;
}

void DrawRoundButton(Gfx** gfxp, const RoundButton& b, float radius, Color_RGB8 color, u8 alpha, bool pressed) {
    float r = pressed ? radius - 1.5f : radius;
    DualScreenHUD_DrawTexture(gfxp, gButtonBackgroundTex, G_IM_FMT_IA, G_IM_SIZ_8b, 32, 32, b.x - r, b.y - r, b.x + r,
                              b.y + r, color.r, color.g, color.b, alpha);
}

void DrawItemIcon(Gfx** gfxp, const RoundButton& b, float radius, u8 item, u8 alpha, bool pressed) {
    float r = (pressed ? radius - 1.5f : radius) - 2.0f;
    DualScreenHUD_DrawTexture(gfxp, gItemIcons[item], G_IM_FMT_RGBA, G_IM_SIZ_32b, 32, 32, b.x - r, b.y - r, b.x + r,
                              b.y + r, 255, 255, 255, alpha);
}

// Ammo shown under an item, like the HUD's counters.
int AmmoFor(u8 item) {
    switch (item) {
        case ITEM_STICK:
        case ITEM_NUT:
        case ITEM_BOMB:
        case ITEM_SLINGSHOT:
        case ITEM_BOMBCHU:
        case ITEM_BEAN:
            return AMMO(item);
        case ITEM_BOW:
        case ITEM_BOW_ARROW_FIRE:
        case ITEM_BOW_ARROW_ICE:
        case ITEM_BOW_ARROW_LIGHT:
            return AMMO(ITEM_BOW);
        default:
            return -1;
    }
}

void DrawCButton(Gfx** gfxp, std::vector<DuoText>& texts, const RoundButton& b, float radius, int cIndex,
                 bool pressed) {
    static const char* const kEmptyArrows[3] = { gEmptyCLeftArrowTex, gEmptyCDownArrowTex, gEmptyCRightArrowTex };
    const u8 item = gSaveContext.equips.buttonItems[cIndex + 1];
    const bool disabled = gSaveContext.buttonStatus[cIndex + 1] == BTN_DISABLED;
    const u8 alpha = disabled ? 90 : 255;
    Color_RGB8 color = CButtonColor();
    DrawRoundButton(gfxp, b, radius, color, (u8)(alpha * 0.85f), pressed);
    if (item < ITEM_NONE_FE) {
        DrawItemIcon(gfxp, b, radius, item, alpha, pressed);
        int ammo = AmmoFor(item);
        if (ammo >= 0) {
            std::string text = std::to_string(ammo);
            texts.push_back({ b.x - DuoText_Width(text, 0.5f) / 2.0f, b.y + radius - 8.0f, 0.5f, text, 255, 255, 255,
                              b.x + 20.0f });
        }
    } else {
        float r = radius;
        DualScreenHUD_DrawTexture(gfxp, kEmptyArrows[cIndex], G_IM_FMT_IA, G_IM_SIZ_8b, 32, 32, b.x - r, b.y - r,
                                  b.x + r, b.y + r, color.r, color.g, color.b, alpha);
    }
}

// The C-buttons, Ocarina and Boots buttons in `layout` (nothing if null).
void DrawItemButtons(Gfx** gfxp, const ButtonLayout* layout) {
    if (layout == nullptr) {
        return;
    }
    const float r = layout->radius;
    std::vector<DuoText> texts;
    DrawCButton(gfxp, texts, layout->cLeft, r, 0, sFingerDown && sTarget == T_C_LEFT);
    DrawCButton(gfxp, texts, layout->cDown, r, 1, sFingerDown && sTarget == T_C_DOWN);
    DrawCButton(gfxp, texts, layout->cRight, r, 2, sFingerDown && sTarget == T_C_RIGHT);

    const u8 ocarina = OcarinaItem();
    if (ocarina != ITEM_NONE) {
        bool pressed = sFingerDown && sTarget == T_OCARINA;
        DrawRoundButton(gfxp, layout->ocarina, r, Color_RGB8{ 110, 160, 255 }, 220, pressed);
        DrawItemIcon(gfxp, layout->ocarina, r, ocarina, 255, pressed);
    }
    if (ShowBootsButton()) {
        bool pressed = sFingerDown && sTarget == T_BOOTS;
        DrawRoundButton(gfxp, layout->boots, r, Color_RGB8{ 120, 200, 120 }, 220, pressed);
        s32 boots = CUR_EQUIP_VALUE(EQUIP_TYPE_BOOTS);
        if (boots >= 1 && boots <= 3) {
            DrawItemIcon(gfxp, layout->boots, r, (u8)(ITEM_BOOTS_KOKIRI + boots - 1), 255, pressed);
        }
    }
    DuoText_Flush(gfxp, texts);
}

// Draws the minimap zoomed and centred in `box` (x0, y0, x1, y1). SoH's own minimap position options are pointed at
// the spot for this one call (restored right after); gDuoMinimapZoom scales the map, entrance icons and chest marks
// (DUO_MINIMAP_TEXRECT in z_map_exp.c / z_map_mark.c) about the screen centre, and a zoomed projection matrix
// scales the compass arrows (3D models drawn in the interface's centre-origin ortho view) the same way.
void DrawCenteredMinimap(PlayState* play, Gfx** gfxp, const float box[4]) {
    const int posType = CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosType"), ORIGINAL_LOCATION);
    if (posType == HIDDEN || !DualScreenHUD_MinimapOnBottom()) {
        return;
    }
    int width = 0;
    int height = 0;
    int baseX = 0;
    int baseY = 0;
    switch (play->sceneNum) {
        case SCENE_DEKU_TREE:
        case SCENE_DODONGOS_CAVERN:
        case SCENE_JABU_JABU:
        case SCENE_FOREST_TEMPLE:
        case SCENE_FIRE_TEMPLE:
        case SCENE_WATER_TEMPLE:
        case SCENE_SPIRIT_TEMPLE:
        case SCENE_SHADOW_TEMPLE:
        case SCENE_BOTTOM_OF_THE_WELL:
        case SCENE_ICE_CAVERN:
            width = 96;
            height = 85;
            baseX = R_DGN_MINIMAP_X;
            baseY = R_DGN_MINIMAP_Y;
            break;
        case SCENE_HYRULE_FIELD:
        case SCENE_KAKARIKO_VILLAGE:
        case SCENE_GRAVEYARD:
        case SCENE_ZORAS_RIVER:
        case SCENE_KOKIRI_FOREST:
        case SCENE_SACRED_FOREST_MEADOW:
        case SCENE_LAKE_HYLIA:
        case SCENE_ZORAS_DOMAIN:
        case SCENE_ZORAS_FOUNTAIN:
        case SCENE_GERUDO_VALLEY:
        case SCENE_LOST_WOODS:
        case SCENE_DESERT_COLOSSUS:
        case SCENE_GERUDOS_FORTRESS:
        case SCENE_HAUNTED_WASTELAND:
        case SCENE_HYRULE_CASTLE:
        case SCENE_DEATH_MOUNTAIN_TRAIL:
        case SCENE_DEATH_MOUNTAIN_CRATER:
        case SCENE_GORON_CITY:
        case SCENE_LON_LON_RANCH:
        case SCENE_OUTSIDE_GANONS_CASTLE:
            if (gMapData != nullptr) {
                width = gMapData->owMinimapWidth[gSaveContext.mapIndex];
                height = gMapData->owMinimapHeight[gSaveContext.mapIndex];
            }
            baseX = R_OW_MINIMAP_X;
            baseY = R_OW_MINIMAP_Y;
            break;
        default:
            break; // no minimap here; Minimap_Draw still runs for its L-button toggle
    }

    // Zoom to fit the box, then find where the unzoomed map must sit so that zooming about the screen centre
    // (160,120) puts its centre at the box centre: zoomed = 160 + zoom * (unzoomed - 160).
    float zoom = 1.0f;
    if (width > 0 && height > 0) {
        zoom = std::min({ (box[2] - box[0]) / width, (box[3] - box[1]) / height, kMapMaxZoom });
        zoom = std::max(zoom, 1.0f);
    }
    const float boxCenterX = (box[0] + box[2]) / 2.0f;
    const float boxCenterY = (box[1] + box[3]) / 2.0f;
    const int mapX = (int)std::lround(160.0f + (boxCenterX - 160.0f) / zoom - width / 2.0f);
    const int mapY = (int)std::lround(120.0f + (boxCenterY - 120.0f) / zoom - height / 2.0f);

    // Zoomed copy of the interface's ortho projection (func_800AB2C4 in z_view.c), for the compass arrows.
    View* view = &play->interfaceCtx.view;
    Mtx* zoomedProjection = (Mtx*)Graph_Alloc(play->state.gfxCtx, sizeof(Mtx));
    guOrtho(zoomedProjection, -160.0f / zoom, 160.0f / zoom, -120.0f / zoom, 120.0f / zoom, -30, view->zFar,
            view->scale);
    gSPMatrix((*gfxp)++, zoomedProjection, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);

    // ANCHOR_LEFT, not ANCHOR_NONE: with ANCHOR_LEFT, Minimap_Draw and Minimap_DrawCompassIcons (z_map_exp.c) all
    // treat PosX/PosY as an offset from the map's original position, so the map, entrance markers and compass
    // arrows move together. (ANCHOR_NONE uses PosX as an absolute X for the map only, which leaves the arrows
    // off screen.) In the bottom screen's fixed 4:3 pass the left-edge conversion changes nothing.
    const int savedX = CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosX"), 0);
    const int savedY = CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.PosY"), 0);
    const int savedMargins = CVarGetInteger(CVAR_COSMETIC("HUD.Minimap.UseMargins"), 0);
    CVarSetInteger(CVAR_COSMETIC("HUD.Minimap.PosType"), ANCHOR_LEFT);
    CVarSetInteger(CVAR_COSMETIC("HUD.Minimap.UseMargins"), 0);
    CVarSetInteger(CVAR_COSMETIC("HUD.Minimap.PosX"), mapX - baseX);
    CVarSetInteger(CVAR_COSMETIC("HUD.Minimap.PosY"), mapY - baseY);
    gDuoMinimapZoom = zoom;
    Minimap_Draw(play);
    gDuoMinimapZoom = 1.0f;
    if (view->projectionPtr != nullptr) { // set by Interface_Draw this frame (func_8008A994)
        gSPMatrix((*gfxp)++, view->projectionPtr, G_MTX_NOPUSH | G_MTX_LOAD | G_MTX_PROJECTION);
    }
    CVarSetInteger(CVAR_COSMETIC("HUD.Minimap.PosType"), posType);
    CVarSetInteger(CVAR_COSMETIC("HUD.Minimap.UseMargins"), savedMargins);
    CVarSetInteger(CVAR_COSMETIC("HUD.Minimap.PosX"), savedX);
    CVarSetInteger(CVAR_COSMETIC("HUD.Minimap.PosY"), savedY);
}

void DrawMapPage(PlayState* play, Gfx** gfxp) {
    std::vector<DuoText> texts;

    std::string area = DuoChecklist_CurrentAreaName();
    if (!area.empty()) {
        const float scale = 0.85f;
        // 16px glyph cells; the letters sit slightly high in the cell, hence the +1.
        float width = std::min(DuoText_Width(area, scale), 270.0f);
        const float y = (kTitleBarH - 16.0f * scale) / 2.0f + 1.0f;
        texts.push_back({ 160.0f - width / 2.0f, y, scale, area, 255, 255, 255, 160.0f + width / 2.0f + 1.0f });
    }
    DuoText_Flush(gfxp, texts);
    texts.clear();

    float boxY1 = kMapBoxY1None;
    if (const ButtonLayout* layout = PageLayout(PAGE_MAP)) {
        boxY1 = (layout == &kFullLayout) ? kMapBoxY1Full : kMapBoxY1Compact;
    }
    float recess[4];
    DualScreenHUD_DrawStoneBox(gfxp, DUO_PANEL_MAP, kMapBoxX0, kMapBoxY0, kMapBoxX1, boxY1, recess);
    DualScreenHUD_DrawRect(gfxp, (s32)std::lround(recess[0]), (s32)std::lround(recess[1]),
                           (s32)std::lround(recess[2]), (s32)std::lround(recess[3]), 0, 0, 0, kMapRecessShade);
    const float mapBox[4] = { recess[0] + kMapRecessPad, recess[1] + kMapRecessPad, recess[2] - kMapRecessPad,
                              recess[3] - kMapRecessPad };
    DrawCenteredMinimap(play, gfxp, mapBox); // Minimap_Draw writes to OVERLAY_DISP, which is *gfxp

    DrawItemButtons(gfxp, PageLayout(PAGE_MAP));
}

struct StatRow {
    std::string label;
    std::string value;
    int icon; // item icon (32x32 RGBA32) or -1
};

std::string Number(u32 value) {
    return std::to_string(value);
}

void DrawStatsPage(Gfx** gfxp) {
    const auto& stats = gSaveContext.ship.stats;
    std::vector<StatRow> rows;
    rows.push_back({ "Play time", Ship_FormatTimeDisplay(static_cast<u32>(GAMEPLAYSTAT_TOTAL_TIME)), -1 });
    int collected = 0;
    int total = 0;
    if (DuoChecklist_GetTotals(&collected, &total)) {
        rows.push_back({ "Checks found", std::to_string(collected) + " / " + std::to_string(total), -1 });
    }
    rows.push_back({ "Deaths", Number(gSaveContext.deaths), ITEM_FAIRY });
    char buf[32];
    snprintf(buf, sizeof(buf), "%.2f hearts", stats.count[COUNT_DAMAGE_TAKEN] / 16.0f);
    rows.push_back({ "Damage taken", buf, -1 });
    u32 enemies = 0;
    for (int i = COUNT_ENEMIES_DEFEATED_ANUBIS; i < COUNT_AMMO_USED_STICK; i++) {
        enemies += stats.count[i];
    }
    rows.push_back({ "Enemies defeated", Number(enemies), -1 });
    rows.push_back({ "Chests opened", Number(stats.count[COUNT_CHESTS_OPENED]), -1 });
    rows.push_back({ "Rupees collected", Number(stats.count[COUNT_RUPEES_COLLECTED]), -1 });
    rows.push_back({ "Rupees spent", Number(stats.count[COUNT_RUPEES_SPENT]), -1 });
    rows.push_back({ "Sword swings", Number(stats.count[COUNT_SWORD_SWINGS]), ITEM_SWORD_KOKIRI });
    rows.push_back({ "Rolls", Number(stats.count[COUNT_ROLLS]), -1 });
    rows.push_back({ "Backflips", Number(stats.count[COUNT_BACKFLIPS]), -1 });
    rows.push_back({ "Sidehops", Number(stats.count[COUNT_SIDEHOPS]), -1 });
    rows.push_back({ "Bonks", Number(stats.count[COUNT_BONKS]), -1 });
    rows.push_back({ "Steps", Number(stats.count[COUNT_STEPS]), ITEM_BOOTS_KOKIRI });
    rows.push_back({ "Pots broken", Number(stats.count[COUNT_POTS_BROKEN]), -1 });
    rows.push_back({ "Bushes cut", Number(stats.count[COUNT_BUSHES_CUT]), -1 });
    rows.push_back({ "Bombchus used", Number(stats.count[COUNT_AMMO_USED_BOMBCHU]), ITEM_BOMBCHU });
    rows.push_back({ "Ice traps", Number(stats.count[COUNT_ICE_TRAPS]), -1 });
    rows.push_back({ "Pauses", Number(stats.count[COUNT_PAUSES]), -1 });

    std::vector<DuoText> texts;
    const std::string title = "Run Stats";
    texts.push_back({ 160.0f - DuoText_Width(title, 0.85f) / 2.0f, 6.0f, 0.85f, title, 255, 255, 255, 284.0f });
    DuoText_Flush(gfxp, texts);
    texts.clear();

    const float top = 36.0f;    // inside the frame's black window (y 31..224)
    const float bottom = 220.0f;
    const float scale = 0.7f;
    const float rowH = std::max(DuoText_LineHeight(scale), 8.0f) + 2.0f;
    DualScreenHUD_DrawRect(gfxp, 36, (s32)top - 2, 284, (s32)bottom + 2, 0, 0, 0, 150);
    float maxScroll = std::max(0.0f, rows.size() * rowH - (bottom - top));
    sStatsScroll = std::clamp(sStatsScroll, 0.0f, maxScroll);

    for (size_t i = 0; i < rows.size(); i++) {
        float y = top + i * rowH - sStatsScroll;
        if (y < top - 1.0f || y + rowH > bottom + 1.0f) {
            continue;
        }
        if (i % 2 == 1) {
            DualScreenHUD_DrawRect(gfxp, 38, (s32)y - 1, 282, (s32)(y + rowH - 1), 40, 50, 80, 120);
        }
        if (rows[i].icon >= 0) {
            DualScreenHUD_DrawTexture(gfxp, gItemIcons[rows[i].icon], G_IM_FMT_RGBA, G_IM_SIZ_32b, 32, 32, 40.0f, y,
                                      40.0f + rowH - 2.0f, y + rowH - 2.0f, 255, 255, 255, 255);
        }
        texts.push_back({ 54.0f, y, scale, rows[i].label, 220, 220, 220, 200.0f });
        float valueWidth = DuoText_Width(rows[i].value, scale);
        texts.push_back({ 278.0f - valueWidth, y, scale, rows[i].value, 255, 230, 120, 282.0f });
    }
    DuoText_Flush(gfxp, texts, top - 1.0f, bottom + 1.0f);
}

void DrawSideButtons(Gfx** gfxp) {
    const bool leftPressed = sFingerDown && sTarget == T_SIDE_LEFT;
    const bool rightPressed = sFingerDown && sTarget == T_SIDE_RIGHT;
    // Colours from the pause screen's side buttons (KaleidoScope_DrawInfoPanel with "Fix L&R").
    DualScreenHUD_DrawTexture(gfxp, gLButtonTex, G_IM_FMT_IA, G_IM_SIZ_8b, 24, 32, kLeftSideX0, kSideY0,
                              kLeftSideX0 + kSideW, kSideY0 + kSideH, leftPressed ? 255 : 180,
                              leftPressed ? 255 : 210, 255, 255);
    DualScreenHUD_DrawTexture(gfxp, gRButtonTex, G_IM_FMT_IA, G_IM_SIZ_8b, 24, 32, kRightSideX0, kSideY0,
                              kRightSideX0 + kSideW, kSideY0 + kSideH, rightPressed ? 255 : 180,
                              rightPressed ? 255 : 210, 255, 255);
}

Target HitTest(int page, float x, float y) {
    if (y >= kSideY0 - kSideHitPad && y <= kSideY0 + kSideH + kSideHitPad) {
        if (x <= kLeftSideX0 + kSideW + kSideHitPad / 2.0f) {
            return T_SIDE_LEFT;
        }
        if (x >= kRightSideX0 - kSideHitPad / 2.0f) {
            return T_SIDE_RIGHT;
        }
    }
    if (const ButtonLayout* layout = PageLayout(page)) {
        const float r = layout->radius;
        if (InCircle(layout->cLeft, r, x, y)) {
            return T_C_LEFT;
        }
        if (InCircle(layout->cDown, r, x, y)) {
            return T_C_DOWN;
        }
        if (InCircle(layout->cRight, r, x, y)) {
            return T_C_RIGHT;
        }
        if (OcarinaItem() != ITEM_NONE && InCircle(layout->ocarina, r, x, y)) {
            return T_OCARINA;
        }
        if (ShowBootsButton() && InCircle(layout->boots, r, x, y)) {
            return T_BOOTS;
        }
    }
    return page == PAGE_MAP ? T_NONE : T_PAGE;
}

bool StillOnTarget(Target target) {
    return HitTest(CurrentPage(), sCurX, sCurY) == target;
}

void HandleTouch(PlayState* play) {
    for (const DuoTouchEvent& ev : DuoTouch_TakeEventsForPages()) {
        float x = 0.0f;
        float y = 0.0f;
        if (!SurfaceToNative(ev.x, ev.y, &x, &y)) {
            continue;
        }
        const int page = CurrentPage();
        switch (ev.action) {
            case 0: // down
                sFingerDown = true;
                sDownX = sCurX = x;
                sDownY = sCurY = y;
                sTarget = HitTest(page, x, y);
                sStatsLastY = y;
                sStatsDragging = false;
                if (sTarget == T_PAGE && page == PAGE_CHECKLIST) {
                    DuoChecklistPage_Touch(0, x, y);
                }
                break;
            case 2: // move
                if (!sFingerDown) {
                    break;
                }
                sCurX = x;
                sCurY = y;
                if (sTarget == T_PAGE && page == PAGE_CHECKLIST) {
                    DuoChecklistPage_Touch(2, x, y);
                } else if (sTarget == T_PAGE && page == PAGE_STATS) {
                    if (!sStatsDragging && std::fabs(y - sDownY) > kTapSlop) {
                        sStatsDragging = true;
                    }
                    if (sStatsDragging) {
                        sStatsScroll -= y - sStatsLastY;
                    }
                    sStatsLastY = y;
                }
                break;
            case 1: // up
                sCurX = x;
                sCurY = y;
                if (sTarget == T_PAGE && page == PAGE_CHECKLIST) {
                    DuoChecklistPage_Touch(1, x, y);
                } else if (sTarget == T_SIDE_LEFT && StillOnTarget(T_SIDE_LEFT)) {
                    SwapPage(-1);
                } else if (sTarget == T_SIDE_RIGHT && StillOnTarget(T_SIDE_RIGHT)) {
                    SwapPage(1);
                } else if (sTarget == T_OCARINA && StillOnTarget(T_OCARINA)) {
                    // One D-pad Up press goes through the game's normal item-button checks; our
                    // VB_OVERRIDE_BUTTON_ITEM_USED handler makes that press use the ocarina.
                    sOcarinaPendingFrames = 3;
                    GameInteractor_SetEmulatedButtons(GameInteractor_GetEmulatedButtons() | BTN_DUP);
                } else if (sTarget == T_BOOTS && StillOnTarget(T_BOOTS)) {
                    CycleBoots(play);
                }
                sFingerDown = false;
                sTarget = T_NONE;
                break;
            default: // cancel
                if (sTarget == T_PAGE && page == PAGE_CHECKLIST) {
                    DuoChecklistPage_Touch(3, x, y);
                }
                sFingerDown = false;
                sTarget = T_NONE;
                break;
        }
    }

    // Touch C-buttons act as the real buttons for as long as the finger stays on them (the emulated
    // buttons are read, and cleared, by the next controller poll).
    if (DuoBottomMenu_IsOnBottom()) {
        sFingerDown = false;
        sTarget = T_NONE;
    }
    if (sFingerDown) {
        u16 button = 0;
        if (sTarget == T_C_LEFT && StillOnTarget(T_C_LEFT)) {
            button = BTN_CLEFT;
        } else if (sTarget == T_C_DOWN && StillOnTarget(T_C_DOWN)) {
            button = BTN_CDOWN;
        } else if (sTarget == T_C_RIGHT && StillOnTarget(T_C_RIGHT)) {
            button = BTN_CRIGHT;
        }
        if (button != 0) {
            GameInteractor_SetEmulatedButtons(GameInteractor_GetEmulatedButtons() | button);
        }
    }
}

void RegisterDuoBottomScreen() {
    // Ocarina touch button: the emulated D-pad Up press goes through Player_ProcessItemButtons like any item
    // button (same "can an item be used now" checks); here that press is told to use the ocarina.
    COND_VB_SHOULD(VB_OVERRIDE_BUTTON_ITEM_USED, true, {
        s32* buttonIndex = va_arg(args, s32*);
        Player* player = va_arg(args, Player*);
        s32* item = va_arg(args, s32*);
        (void)player;
        if (sOcarinaPendingFrames > 0 && *buttonIndex == kDpadUpButtonIndex && OcarinaItem() != ITEM_NONE) {
            *item = OcarinaItem();
            sOcarinaPendingFrames = 0;
        }
    });
}

} // namespace

float gDuoMinimapZoom = 1.0f;

static RegisterShipInitFunc initFunc(RegisterDuoBottomScreen);

extern "C" void DuoBottomScreen_Draw(PlayState* play, Gfx** gfxp) {
    if (sOcarinaPendingFrames > 0) {
        sOcarinaPendingFrames--;
    }
    HandleTouch(play);

    // Backdrop (dark base first, as the panel art is translucent). The Map, Checklist and Stats pages share the
    // Map page's frame with its middle blacked out and a plain title bar, in the Map (red), Select Item (blue) and
    // Equipment (green) colours from the Cosmetics Editor; the Map page then adds its centred stone box. Quest
    // Status keeps its own pause page, whose layout its contents are placed on.
    static const int32_t kPagePanel[PAGE_COUNT] = { DUO_PANEL_MAP, DUO_PANEL_SELECT_ITEM, DUO_PANEL_QUEST,
                                                    DUO_PANEL_EQUIPMENT };
    const int page = CurrentPage();
    DualScreenHUD_DrawRect(gfxp, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT, 0, 0, 0, 255);
    if (page == PAGE_QUEST) {
        DualScreenHUD_DrawPausePanel(gfxp, kPagePanel[page], 0);
    } else {
        DualScreenHUD_DrawFramePanel(gfxp, kPagePanel[page]);
    }

    switch (page) {
        case PAGE_MAP:
            DrawMapPage(play, gfxp);
            break;
        case PAGE_CHECKLIST:
            DuoChecklistPage_Draw(gfxp);
            DrawItemButtons(gfxp, PageLayout(PAGE_CHECKLIST));
            break;
        case PAGE_QUEST:
            DuoQuestPage_Draw(gfxp);
            break;
        case PAGE_STATS:
            DrawStatsPage(gfxp);
            break;
    }
    DrawSideButtons(gfxp);
}
