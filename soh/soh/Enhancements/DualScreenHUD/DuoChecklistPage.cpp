// Duo build: the bottom screen's randomizer checklist page. See DuoChecklistPage.h.
//
// Layout (native 320x240; the page uses x 36..284):
//   top bar  : [<]  [areas grid]   Area title   [here]  [>]
//   counts   : collected/total and how many are in logic
//   list     : the viewed area's checks (drag to scroll), or the grid of all areas
//   hints    : tapping a check opens its hint page (EXPERIMENTAL): nudge, approach and solution, revealed one
//              at a time with a button. Text is in DuoHints.cpp.
//   buttons  : the touch item buttons (drawn by DuoBottomScreen.cpp) below the list, if enabled
//
// Check states use markers drawn from rectangles (our own art, so they work with no game assets and any
// texture pack); area icons are game item icons loaded from the player's own archive.
#include "DuoChecklistPage.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "DualScreenHUD.h"
#include "DuoFontText.h"
#include "DuoHints.h"
#include "soh/OTRGlobals.h"
#include "soh/cvar_prefixes.h"
#include "soh/ShipInit.hpp"
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/Enhancements/game-interactor/GameInteractor.h"
#include "soh/Enhancements/randomizer/randomizer_check_tracker.h"
#include "soh/Enhancements/randomizer/randomizer_check_objects.h"
#include "soh/Enhancements/randomizer/static_data.h"
#include "soh/Enhancements/randomizer/SeedContext.h"
#include "soh/Enhancements/randomizer/entrance.h"
#include "soh/Enhancements/randomizer/location_access.h"
#include "soh/Enhancements/randomizer/3drando/fill.hpp"

extern "C" {
#include <z64.h>
#include "variables.h"
#include "macros.h"
#include "textures/parameter_static/parameter_static.h"
#include "textures/icon_item_static/icon_item_static.h"
void GfxPrint_Init(GfxPrint* printer);
void GfxPrint_Destroy(GfxPrint* printer);
void GfxPrint_Open(GfxPrint* printer, Gfx* dList);
Gfx* GfxPrint_Close(GfxPrint* printer);
void GfxPrint_SetColor(GfxPrint* printer, u32 r, u32 g, u32 b, u32 a);
void GfxPrint_SetPosPx(GfxPrint* printer, s32 x, s32 y);
s32 GfxPrint_Printf(GfxPrint* printer, const char* fmt, ...);
extern PlayState* gPlayState;
}

// ---------------------------------------------------------------------------------------------------------
// Text drawing shared by the bottom-screen pages.

namespace {
bool UseGameFont() {
    return CVarGetInteger(CVAR_ENHANCEMENT("DuoChecklistGameFont"), 1) != 0;
}
} // namespace

float DuoText_Width(const std::string& text, float scale) {
    return UseGameFont() ? DuoFont_Width(text.c_str(), scale) : 8.0f * (float)text.size();
}

float DuoText_LineHeight(float scale) {
    return UseGameFont() ? 16.0f * scale : 8.0f;
}

void DuoText_Flush(Gfx** gfxp, const std::vector<DuoText>& texts, float clipTop, float clipBottom) {
    if (texts.empty()) {
        return;
    }
    if (UseGameFont()) {
        // Clipped per glyph in software; see DuoFont_Draw.
        DuoFont_Begin(gfxp);
        for (const DuoText& t : texts) {
            if (t.y + 16.0f * t.scale + 1.0f < clipTop || t.y > clipBottom) {
                continue;
            }
            DuoFont_Draw(gfxp, t.x, t.y, t.scale, t.text.c_str(), t.r, t.g, t.b, t.maxX, clipTop, clipBottom);
        }
        return;
    }
    // Plain 8x8 debug font: fixed size; rows that don't fit the clip range are skipped.
    GfxPrint printer;
    GfxPrint_Init(&printer);
    GfxPrint_Open(&printer, *gfxp);
    for (const DuoText& t : texts) {
        if (t.y < clipTop || t.y + 8.0f > clipBottom) {
            continue;
        }
        size_t room = t.maxX > t.x ? (size_t)((t.maxX - t.x) / 8.0f) : 0;
        std::string text = t.text.substr(0, room);
        GfxPrint_SetColor(&printer, t.r, t.g, t.b, 255);
        GfxPrint_SetPosPx(&printer, (s32)t.x, (s32)t.y);
        GfxPrint_Printf(&printer, "%s", text.c_str()); // format with %s only (GfxPrint's printf is minimal)
    }
    *gfxp = GfxPrint_Close(&printer);
    GfxPrint_Destroy(&printer);
}

// ---------------------------------------------------------------------------------------------------------
// Checklist state.

namespace {

constexpr float kLeft = 38.0f;
constexpr float kRight = 282.0f;
constexpr float kBarTop = 4.0f;
constexpr float kBarBottom = 22.0f;
constexpr float kListTop = 36.0f;
constexpr float kTapSlop = 6.0f; // native pixels

// Top-bar buttons.
constexpr float kPrevX0 = 38.0f, kPrevX1 = 56.0f;
constexpr float kGridX0 = 58.0f, kGridX1 = 78.0f;
constexpr float kHereX0 = 242.0f, kHereX1 = 262.0f;
constexpr float kNextX0 = 264.0f, kNextX1 = 282.0f;

// Areas grid.
constexpr int kGridColumns = 3;
constexpr float kTileW = 80.0f;
constexpr float kTileH = 30.0f;
constexpr float kTileGap = 2.0f;

// Bottom of the list/grid: above the touch item buttons. Matches the layouts in DuoBottomScreen.cpp
// (0 = Full diamond, 1 = Compact row, 2 = none).
float ListBottom() {
    switch (CVarGetInteger(CVAR_ENHANCEMENT("DuoChecklistButtons"), 1)) {
        case 0:
            return 176.0f;
        case 1:
            return 206.0f;
        default:
            return 236.0f;
    }
}

// Row text scale from "Checklist Text Size" (game font only; the plain font is a fixed 8 px).
float RowScale() {
    switch (CVarGetInteger(CVAR_ENHANCEMENT("DuoChecklistTextSize"), 1)) {
        case 0:
            return 0.6f;
        case 2:
            return 0.85f;
        default:
            return 0.7f;
    }
}

// `text` cut to fit `width` at `scale`, ending in "..." when cut.
std::string FitText(const std::string& text, float scale, float width) {
    if (DuoText_Width(text, scale) <= width) {
        return text;
    }
    std::string cut = text;
    while (!cut.empty() && DuoText_Width(cut + "...", scale) > width) {
        cut.pop_back();
    }
    while (!cut.empty() && cut.back() == ' ') {
        cut.pop_back();
    }
    return cut + "...";
}

// ---- Check-state markers: 8x8 pixel shapes, each state a different shape (not just a colour).
using Glyph = const char* [8];
constexpr Glyph kCheckGlyph = {
    "       #", "      ##", "     ## ", "#   ##  ", "## ##   ", " ###    ", "  #     ", "        ",
};
constexpr Glyph kDiamondGlyph = {
    "   ##   ", "  ####  ", " ###### ", "########", "########", " ###### ", "  ####  ", "   ##   ",
};
constexpr Glyph kLockGlyph = {
    "  ####  ", " #    # ", " #    # ", "########", "########", "###  ###", "########", "########",
};
constexpr Glyph kSlashGlyph = {
    "      ##", "     ## ", "    ##  ", "   ##   ", "  ##    ", " ##     ", "##      ", "        ",
};

void DrawGlyphPass(Gfx** gfxp, const Glyph& glyph, s32 x, s32 y, u8 r, u8 g, u8 b, u8 a) {
    for (s32 row = 0; row < 8; row++) {
        const char* line = glyph[row];
        for (s32 col = 0; col < 8;) {
            if (line[col] != '#') {
                col++;
                continue;
            }
            s32 end = col;
            while (end < 8 && line[end] == '#') {
                end++;
            }
            DualScreenHUD_DrawRect(gfxp, x + col, y + row, x + end, y + row + 1, r, g, b, a);
            col = end;
        }
    }
}

// The glyph with a dark drop shadow, so it reads on any background.
void DrawGlyph(Gfx** gfxp, const Glyph& glyph, s32 x, s32 y, u8 r, u8 g, u8 b) {
    DrawGlyphPass(gfxp, glyph, x + 1, y + 1, 0, 0, 0, 200);
    DrawGlyphPass(gfxp, glyph, x, y, r, g, b, 255);
}

// ---- Area icons: a representative game item per area (gItemIcons, loaded from the player's archive).
u8 AreaIcon(RandomizerCheckArea area) {
    switch (area) {
        case RCAREA_KOKIRI_FOREST: return ITEM_SWORD_KOKIRI;
        case RCAREA_LOST_WOODS: return ITEM_OCARINA_FAIRY;
        case RCAREA_SACRED_FOREST_MEADOW: return ITEM_MASK_SKULL;
        case RCAREA_HYRULE_FIELD: return ITEM_OCARINA_TIME;
        case RCAREA_LAKE_HYLIA: return ITEM_FISHING_POLE;
        case RCAREA_GERUDO_VALLEY: return ITEM_POCKET_CUCCO;
        case RCAREA_GERUDO_FORTRESS: return ITEM_GERUDO_CARD;
        case RCAREA_WASTELAND: return ITEM_BOOTS_HOVER;
        case RCAREA_DESERT_COLOSSUS: return ITEM_GAUNTLETS_SILVER;
        case RCAREA_MARKET: return ITEM_BOMBCHU;
        case RCAREA_HYRULE_CASTLE: return ITEM_LETTER_ZELDA;
        case RCAREA_KAKARIKO_VILLAGE: return ITEM_MASK_KEATON;
        case RCAREA_GRAVEYARD: return ITEM_HOOKSHOT;
        case RCAREA_DEATH_MOUNTAIN_TRAIL: return ITEM_SWORD_BGS;
        case RCAREA_GORON_CITY: return ITEM_TUNIC_GORON;
        case RCAREA_DEATH_MOUNTAIN_CRATER: return ITEM_HAMMER;
        case RCAREA_ZORAS_RIVER: return ITEM_BEAN;
        case RCAREA_ZORAS_DOMAIN: return ITEM_SCALE_SILVER;
        case RCAREA_ZORAS_FOUNTAIN: return ITEM_FARORES_WIND;
        case RCAREA_LON_LON_RANCH: return ITEM_MILK_BOTTLE;
        case RCAREA_DEKU_TREE: return ITEM_KOKIRI_EMERALD;
        case RCAREA_DODONGOS_CAVERN: return ITEM_GORON_RUBY;
        case RCAREA_JABU_JABUS_BELLY: return ITEM_ZORA_SAPPHIRE;
        case RCAREA_FOREST_TEMPLE: return ITEM_MEDALLION_FOREST;
        case RCAREA_FIRE_TEMPLE: return ITEM_MEDALLION_FIRE;
        case RCAREA_WATER_TEMPLE: return ITEM_MEDALLION_WATER;
        case RCAREA_SPIRIT_TEMPLE: return ITEM_MEDALLION_SPIRIT;
        case RCAREA_SHADOW_TEMPLE: return ITEM_MEDALLION_SHADOW;
        case RCAREA_BOTTOM_OF_THE_WELL: return ITEM_LENS;
        case RCAREA_ICE_CAVERN: return ITEM_BOOTS_IRON;
        case RCAREA_GERUDO_TRAINING_GROUND: return ITEM_ARROW_ICE;
        case RCAREA_GANONS_CASTLE: return ITEM_ARROW_LIGHT;
        default: return ITEM_NONE;
    }
}

// Draws the area's icon into the square [x, x+size) x [y, y+size). Quest items (medallions, stones, Gerudo
// Card, ...) are 24x24 RGBA32 icons, the rest 32x32 (as the pause screen and DuoQuestPage.c load them).
void DrawAreaIcon(Gfx** gfxp, RandomizerCheckArea area, float x, float y, float size, u8 alpha = 255) {
    const u8 item = AreaIcon(area);
    if (item == ITEM_NONE) {
        return;
    }
    const s32 texSize = (item >= ITEM_MEDALLION_FOREST && item <= ITEM_KEY_SMALL) ? 24 : 32;
    DualScreenHUD_DrawTexture(gfxp, gItemIcons[item], G_IM_FMT_RGBA, G_IM_SIZ_32b, texSize, texSize, x, y, x + size,
                              y + size, 255, 255, 255, alpha);
}

bool sListDirty = true;  // rebuild the per-area check lists
bool sLogicDirty = true; // recompute which checks are in logic
std::map<RandomizerCheckArea, std::vector<RandomizerCheck>> sAreaChecks;
std::vector<RandomizerCheckArea> sAreas; // areas with at least one tracked check, in enum order
std::set<RandomizerCheck> sInLogic;

RandomizerCheckArea sCurrentArea = RCAREA_INVALID; // where the player is
RandomizerCheckArea sViewArea = RCAREA_INVALID;    // what the list shows
bool sGridOpen = false;
float sListScroll = 0.0f;
float sGridScroll = 0.0f;

// Hint page (EXPERIMENTAL). Tiers revealed per check are kept until the next save is loaded.
bool sHintOpen = false;
RandomizerCheck sHintCheck = RC_UNKNOWN_CHECK;
float sHintScroll = 0.0f;
std::map<RandomizerCheck, int> sRevealed; // tiers shown (0..3)
struct HitBox {
    float x0, y0, x1, y1;
};
HitBox sRevealButton = { 0, 0, 0, 0 }; // last drawn "Show ..." button (empty when none)
struct RowHit {
    float y0, y1;
    RandomizerCheck rc;
};
std::vector<RowHit> sRowHits; // list rows as last drawn, for tapping a check

bool HintsEnabled() {
    return CVarGetInteger(CVAR_ENHANCEMENT("DuoHintsEnabled"), 1) != 0;
}

// Touch.
bool sFingerDown = false;
bool sDragging = false;
float sDownX = 0.0f, sDownY = 0.0f, sLastY = 0.0f;

void RebuildCheckLists() {
    sAreaChecks.clear();
    sAreas.clear();
    for (auto& location : Rando::StaticData::GetLocationTable()) {
        RandomizerCheck rc = location.GetRandomizerCheck();
        RandomizerCheckArea area = location.GetArea();
        if (rc == RC_UNKNOWN_CHECK || rc == RC_MAX || area == RCAREA_INVALID) {
            continue;
        }
        if (CheckTracker::IsVisibleInCheckTracker(rc)) {
            sAreaChecks[area].push_back(rc);
        }
    }
    for (auto& [area, checks] : sAreaChecks) {
        sAreas.push_back(area);
    }
}

// Same start region / age-time choice as InternalRecalculateAvailableChecks in randomizer_check_tracker.cpp.
// One search covers every tracked check, so all areas' in-logic counts come from it.
void RecalculateInLogic() {
    const auto& ctx = Rando::Context::GetInstance();
    logic = ctx->GetLogic();

    RandomizerRegion startingRegion = RR_ROOT;
    int16_t entranceIndex = gSaveContext.entranceIndex;
    if (entranceIndex >= 0 && entranceIndex < ENTR_MAX) {
        const int8_t scene = gEntranceTable[entranceIndex].scene;
        for (; entranceIndex >= 0 && gEntranceTable[entranceIndex].scene == scene; entranceIndex--) {
            const auto entrance = Rando::EntranceShuffler::GetEntranceByIndex(entranceIndex);
            if (entrance != nullptr) {
                startingRegion = entrance->GetOriginalConnectedRegionKey();
                break;
            }
        }
    }

    RandoAgeTime ageTime = RAT_NONE;
    if (LINK_IS_CHILD && IS_DAY) {
        ageTime = RAT_CHILD_DAY;
    } else if (LINK_IS_CHILD && IS_NIGHT) {
        ageTime = RAT_CHILD_NIGHT;
    } else if (LINK_IS_ADULT && IS_DAY) {
        ageTime = RAT_ADULT_DAY;
    } else if (LINK_IS_ADULT && IS_NIGHT) {
        ageTime = RAT_ADULT_NIGHT;
    }

    std::vector<RandomizerCheck> targets;
    for (auto& [area, checks] : sAreaChecks) {
        for (RandomizerCheck rc : checks) {
            if (!ctx->GetItemLocation(rc)->HasObtained()) {
                targets.push_back(rc);
            }
        }
    }
    if (targets.empty()) {
        sInLogic.clear();
        return;
    }
    std::vector<RandomizerCheck> reachable = ReachabilitySearch(targets, RG_NONE, true, startingRegion, ageTime);
    sInLogic = std::set<RandomizerCheck>(reachable.begin(), reachable.end());
}

bool IsCollected(Rando::ItemLocation* loc) {
    RandomizerCheckStatus status = loc->GetCheckStatus();
    return loc->HasObtained() || status == RCSHOW_COLLECTED || status == RCSHOW_SAVED;
}

// Display order: in logic first, then not yet in logic, then skipped, then collected.
int DisplayRank(RandomizerCheck rc, Rando::ItemLocation* loc) {
    if (IsCollected(loc)) {
        return 3;
    }
    if (loc->GetIsSkipped()) {
        return 2;
    }
    return sInLogic.count(rc) ? 0 : 1;
}

struct AreaCounts {
    int collected = 0;
    int total = 0;
    int inLogic = 0;
};

AreaCounts CountArea(RandomizerCheckArea area) {
    AreaCounts counts;
    auto it = sAreaChecks.find(area);
    if (it == sAreaChecks.end()) {
        return counts;
    }
    const auto& ctx = Rando::Context::GetInstance();
    for (RandomizerCheck rc : it->second) {
        Rando::ItemLocation* loc = ctx->GetItemLocation(rc);
        counts.total++;
        if (IsCollected(loc) || loc->GetIsSkipped()) {
            counts.collected++;
        } else if (sInLogic.count(rc)) {
            counts.inLogic++;
        }
    }
    return counts;
}

std::string AreaName(RandomizerCheckArea area) {
    return area == RCAREA_INVALID ? std::string("Unknown area") : RandomizerCheckObjects::GetRCAreaName(area);
}

void UpdateState() {
    if (sListDirty) {
        sListDirty = false;
        RebuildCheckLists();
        sLogicDirty = true;
    }
    if (gPlayState != nullptr) {
        RandomizerCheckArea area = CheckTracker::GetCheckArea();
        if (area != RCAREA_INVALID && area != sCurrentArea) {
            // Follow the player into each new area automatically.
            sCurrentArea = area;
            sViewArea = area;
            sListScroll = 0.0f;
            sLogicDirty = true;
        }
    }
    if (sViewArea == RCAREA_INVALID && !sAreas.empty()) {
        sViewArea = sAreas.front();
    }
    if (sLogicDirty) {
        sLogicDirty = false;
        RecalculateInLogic();
    }
}

void StepArea(int step) {
    if (sAreas.empty()) {
        return;
    }
    auto it = std::find(sAreas.begin(), sAreas.end(), sViewArea);
    int index = it == sAreas.end() ? 0 : (int)(it - sAreas.begin());
    const int count = (int)sAreas.size();
    index = ((index + step) % count + count) % count;
    sViewArea = sAreas[index];
    sListScroll = 0.0f;
}

void DrawButtonBox(Gfx** gfxp, float x0, float x1, bool active) {
    DualScreenHUD_DrawRect(gfxp, (s32)x0, (s32)kBarTop, (s32)x1, (s32)kBarBottom, active ? 90 : 40, active ? 110 : 50,
                           active ? 170 : 80, 230);
}

void DrawTopBar(Gfx** gfxp, std::vector<DuoText>& texts, const std::string& title) {
    // Background strip.
    DualScreenHUD_DrawRect(gfxp, (s32)kLeft - 2, 0, (s32)kRight + 2, (s32)kBarBottom + 2, 0, 0, 0, 120);

    if (!sGridOpen) {
        // Previous / next area: the game's C-button arrow shapes, turned into page arrows.
        DrawButtonBox(gfxp, kPrevX0, kPrevX1, false);
        DualScreenHUD_DrawTexture(gfxp, gEmptyCLeftArrowTex, G_IM_FMT_IA, G_IM_SIZ_8b, 32, 32, kPrevX0 - 1,
                                  kBarTop - 1, kPrevX1 + 1, kBarBottom + 1, 255, 255, 255, 255);
        DrawButtonBox(gfxp, kNextX0, kNextX1, false);
        DualScreenHUD_DrawTexture(gfxp, gEmptyCRightArrowTex, G_IM_FMT_IA, G_IM_SIZ_8b, 32, 32, kNextX0 - 1,
                                  kBarTop - 1, kNextX1 + 1, kBarBottom + 1, 255, 255, 255, 255);
    }

    // Areas grid button: a procedural 3x3 grid of squares.
    DrawButtonBox(gfxp, kGridX0, kGridX1, sGridOpen);
    for (int row = 0; row < 3; row++) {
        for (int col = 0; col < 3; col++) {
            s32 x = (s32)kGridX0 + 4 + col * 4;
            s32 y = (s32)kBarTop + 3 + row * 4;
            DualScreenHUD_DrawRect(gfxp, x, y, x + 2, y + 2, 230, 230, 230, 255);
        }
    }

    // "Here" button: a procedural position marker (ring with a dot).
    bool atHere = !sGridOpen && sViewArea == sCurrentArea;
    DrawButtonBox(gfxp, kHereX0, kHereX1, atHere);
    {
        s32 cx = (s32)((kHereX0 + kHereX1) / 2);
        s32 cy = (s32)((kBarTop + kBarBottom) / 2);
        DualScreenHUD_DrawRect(gfxp, cx - 5, cy - 1, cx + 5, cy + 1, 230, 230, 230, 255);
        DualScreenHUD_DrawRect(gfxp, cx - 1, cy - 5, cx + 1, cy + 5, 230, 230, 230, 255);
        DualScreenHUD_DrawRect(gfxp, cx - 3, cy - 3, cx + 3, cy + 3, 230, 60, 60, 255);
    }

    // Title (with the area's icon in the list view), centred between the buttons.
    const float titleScale = 0.75f;
    const float iconSize = 16.0f;
    const bool withIcon = !sGridOpen && AreaIcon(sViewArea) != ITEM_NONE;
    const float iconRoom = withIcon ? iconSize + 3.0f : 0.0f;
    const float left = kGridX1 + 4.0f;
    const float right = kHereX0 - 4.0f;
    std::string shown = FitText(title, titleScale, right - left - iconRoom);
    float width = DuoText_Width(shown, titleScale) + iconRoom;
    float x = left + (right - left - width) / 2.0f;
    if (withIcon) {
        DrawAreaIcon(gfxp, sViewArea, x, kBarTop + 1.0f, iconSize);
    }
    texts.push_back({ x + iconRoom, kBarTop + 1.0f, titleScale, shown, 255, 255, 255, right });
}

void DrawList(Gfx** gfxp) {
    std::vector<DuoText> texts;
    std::string title = AreaName(sViewArea);
    DrawTopBar(gfxp, texts, title);

    AreaCounts counts = CountArea(sViewArea);
    char buf[64];
    snprintf(buf, sizeof(buf), "%d/%d collected", counts.collected, counts.total);
    std::string left = buf;
    snprintf(buf, sizeof(buf), "%d in logic", counts.inLogic);
    std::string right = buf;
    const float countScale = 0.6f;
    texts.push_back({ kLeft + 4.0f, 24.0f, countScale, left, 200, 200, 200, kRight });
    texts.push_back({ kRight - 4.0f - DuoText_Width(right, countScale), 24.0f, countScale, right, 255, 230, 0,
                      kRight });
    DuoText_Flush(gfxp, texts);
    texts.clear();

    // List backing.
    const float listBottom = ListBottom();
    DualScreenHUD_DrawRect(gfxp, (s32)kLeft - 2, (s32)kListTop - 2, (s32)kRight + 2, (s32)listBottom + 2, 0, 0, 0,
                           150);

    const auto& ctx = Rando::Context::GetInstance();
    std::vector<RandomizerCheck> ordered;
    auto it = sAreaChecks.find(sViewArea);
    if (it != sAreaChecks.end()) {
        ordered = it->second;
    }
    std::stable_sort(ordered.begin(), ordered.end(), [&ctx](RandomizerCheck a, RandomizerCheck b) {
        return DisplayRank(a, ctx->GetItemLocation(a)) < DisplayRank(b, ctx->GetItemLocation(b));
    });
    const bool logicOnly = CVarGetInteger(CVAR_ENHANCEMENT("DuoChecklistLogicOnly"), 0) != 0;

    const float rowScale = RowScale();
    const float scroll = std::round(sListScroll); // whole pixels, so text and stripes move together
    const float rowHeight = std::max(DuoText_LineHeight(rowScale), 9.0f) + 2.0f;
    const float markColumn = kLeft + 3.0f;
    const float nameColumn = markColumn + 12.0f;
    const bool hints = HintsEnabled();
    const float hintMarkW = hints ? 10.0f : 0.0f; // room for the "?" on rows that have a written hint
    sRowHits.clear();
    int rows = 0;
    for (RandomizerCheck rc : ordered) {
        Rando::ItemLocation* loc = ctx->GetItemLocation(rc);
        const Glyph* glyph;
        u8 mr, mg, mb; // marker colour
        u8 r, g, b;    // text colour
        bool inLogic = false;
        if (IsCollected(loc)) {
            glyph = &kCheckGlyph;
            mr = 90, mg = 230, mb = 90;
            r = 130, g = 170, b = 130;
        } else if (loc->GetIsSkipped()) {
            glyph = &kSlashGlyph;
            mr = mg = mb = 140;
            r = g = b = 130;
        } else if (sInLogic.count(rc)) {
            glyph = &kDiamondGlyph;
            mr = 255, mg = 220, mb = 0;
            r = 255, g = 245, b = 200;
            inLogic = true;
        } else {
            glyph = &kLockGlyph;
            mr = mg = mb = 150;
            r = g = b = 165;
        }
        if (logicOnly && !inLogic) {
            continue;
        }
        float y = std::round(kListTop + rows * rowHeight - scroll);
        if (y + rowHeight > kListTop && y < listBottom) {
            if (rows % 2 == 1) {
                s32 y0 = (s32)std::max(y - 1.0f, kListTop);
                s32 y1 = (s32)std::min(y + rowHeight - 1.0f, listBottom);
                if (y1 > y0) {
                    DualScreenHUD_DrawRect(gfxp, (s32)kLeft, y0, (s32)kRight, y1, 40, 50, 80, 120);
                }
            }
            s32 gy = (s32)(y + (rowHeight - 2.0f - 8.0f) / 2.0f);
            if (gy >= (s32)kListTop && gy + 9 <= (s32)listBottom) {
                DrawGlyph(gfxp, *glyph, (s32)markColumn, gy, mr, mg, mb);
            }
            std::string name = FitText(Rando::StaticData::GetLocation(rc)->GetShortName(), rowScale,
                                       kRight - 2.0f - nameColumn - hintMarkW);
            float ty = y + (rowHeight - 2.0f - DuoText_LineHeight(rowScale)) / 2.0f;
            texts.push_back({ nameColumn, ty, rowScale, name, r, g, b, kRight - hintMarkW });
            if (hints && DuoHints_Find(rc) != nullptr) {
                texts.push_back({ kRight - 2.0f - DuoText_Width("?", rowScale), ty, rowScale, "?", 120, 200, 255,
                                  kRight });
            }
            sRowHits.push_back({ std::max(y, kListTop), std::min(y + rowHeight, listBottom), rc });
        }
        rows++;
    }
    if (rows == 0) {
        texts.push_back({ markColumn, kListTop + 2.0f, rowScale,
                          logicOnly ? "Nothing in logic here" : "No checks in this area", 150, 150, 150, kRight });
    }
    // Keep the scroll inside the list.
    float maxScroll = std::max(0.0f, rows * rowHeight - (listBottom - kListTop));
    sListScroll = std::clamp(sListScroll, 0.0f, maxScroll);
    DuoText_Flush(gfxp, texts, kListTop, listBottom);
}

// Splits a tile label into up to two lines that fit `width`.
std::vector<std::string> WrapTwoLines(const std::string& text, float scale, float width) {
    if (DuoText_Width(text, scale) <= width) {
        return { text };
    }
    size_t best = std::string::npos;
    for (size_t i = 0; i < text.size(); i++) {
        if (text[i] == ' ' && DuoText_Width(text.substr(0, i), scale) <= width) {
            best = i;
        }
    }
    if (best == std::string::npos) {
        return { text };
    }
    return { text.substr(0, best), text.substr(best + 1) };
}

void DrawGrid(Gfx** gfxp) {
    std::vector<DuoText> texts;
    DrawTopBar(gfxp, texts, "All areas");
    DuoText_Flush(gfxp, texts);
    texts.clear();

    const float gridTop = 26.0f;
    const float gridBottom = ListBottom();
    const int count = (int)sAreas.size();
    const int gridRows = (count + kGridColumns - 1) / kGridColumns;
    float maxScroll = std::max(0.0f, gridRows * (kTileH + kTileGap) - (gridBottom - gridTop));
    sGridScroll = std::clamp(sGridScroll, 0.0f, maxScroll);

    const float nameScale = 0.5f;
    for (int i = 0; i < count; i++) {
        RandomizerCheckArea area = sAreas[i];
        float x0 = kLeft + (i % kGridColumns) * (kTileW + kTileGap);
        float y0 = gridTop + (i / kGridColumns) * (kTileH + kTileGap) - std::round(sGridScroll);
        if (y0 + kTileH < gridTop || y0 > gridBottom) {
            continue;
        }
        AreaCounts counts = CountArea(area);
        bool done = counts.total > 0 && counts.collected == counts.total;
        u8 bgR = 30, bgG = 40, bgB = 70;
        if (area == sCurrentArea) {
            bgR = 60, bgG = 80, bgB = 140;
        } else if (done) {
            bgR = 25, bgG = 60, bgB = 35;
        }
        // Tiles are clipped to the grid area by not drawing ones outside it; partial tiles at the edges are fine.
        s32 ty0 = (s32)std::max(y0, gridTop);
        s32 ty1 = (s32)std::min(y0 + kTileH, gridBottom);
        if (ty1 > ty0) {
            DualScreenHUD_DrawRect(gfxp, (s32)x0, ty0, (s32)(x0 + kTileW), ty1, bgR, bgG, bgB, 230);
        }
        // Icon on the left (only when the whole icon is inside the grid area), text to its right.
        const float iconSize = 18.0f;
        const float iconY = y0 + (kTileH - iconSize) / 2.0f;
        if (iconY >= gridTop && iconY + iconSize <= gridBottom) {
            DrawAreaIcon(gfxp, area, x0 + 2.0f, iconY, iconSize, done ? 150 : 255);
        }
        const float textX = x0 + iconSize + 4.0f;
        const float textW = x0 + kTileW - 2.0f - textX;

        std::vector<std::string> lines = WrapTwoLines(AreaName(area), nameScale, textW);
        float ty = y0 + 1.0f;
        for (const std::string& line : lines) {
            texts.push_back({ textX, ty, nameScale, FitText(line, nameScale, textW), 255, 255, 255,
                              x0 + kTileW - 2.0f });
            ty += DuoText_LineHeight(nameScale);
        }
        char buf[32];
        snprintf(buf, sizeof(buf), "%d/%d", counts.collected, counts.total);
        std::string countText = buf;
        float cy = y0 + kTileH - DuoText_LineHeight(nameScale) - 1.0f;
        texts.push_back({ textX, cy, nameScale, countText, done ? (u8)120 : (u8)200, done ? (u8)255 : (u8)200,
                          done ? (u8)120 : (u8)200, x0 + kTileW - 2.0f });
        if (counts.inLogic > 0) {
            snprintf(buf, sizeof(buf), "%d", counts.inLogic);
            std::string logicText = buf;
            texts.push_back({ x0 + kTileW - 3.0f - DuoText_Width(logicText, nameScale), cy, nameScale, logicText,
                              255, 230, 0, x0 + kTileW });
        }
    }
    DuoText_Flush(gfxp, texts, gridTop, gridBottom);
}

// Splits `text` into lines that fit `width` at `scale`, breaking at spaces.
std::vector<std::string> WrapText(const std::string& text, float scale, float width) {
    std::vector<std::string> lines;
    std::string line;
    size_t i = 0;
    while (i < text.size()) {
        size_t end = text.find(' ', i);
        if (end == std::string::npos) {
            end = text.size();
        }
        std::string word = text.substr(i, end - i);
        std::string candidate = line.empty() ? word : line + " " + word;
        if (!line.empty() && DuoText_Width(candidate, scale) > width) {
            lines.push_back(line);
            line = word;
        } else {
            line = candidate;
        }
        i = end + 1;
    }
    if (!line.empty()) {
        lines.push_back(line);
    }
    return lines;
}

constexpr float kHintTop = 26.0f;
const char* const kTierNames[3] = { "Nudge", "Approach", "Solution" };

void OpenHint(RandomizerCheck rc) {
    sHintOpen = true;
    sHintCheck = rc;
    sHintScroll = 0.0f;
}

void DrawHint(Gfx** gfxp) {
    std::vector<DuoText> texts;
    const float bottom = ListBottom();

    // Top bar: back arrow and title.
    DualScreenHUD_DrawRect(gfxp, (s32)kLeft - 2, 0, (s32)kRight + 2, (s32)kBarBottom + 2, 0, 0, 0, 120);
    DrawButtonBox(gfxp, kPrevX0, kPrevX1, false);
    DualScreenHUD_DrawTexture(gfxp, gEmptyCLeftArrowTex, G_IM_FMT_IA, G_IM_SIZ_8b, 32, 32, kPrevX0 - 1, kBarTop - 1,
                              kPrevX1 + 1, kBarBottom + 1, 255, 255, 255, 255);
    const std::string title = "Hint";
    const std::string tag = "EXPERIMENTAL";
    texts.push_back({ 160.0f - DuoText_Width(title, 0.75f) / 2.0f, kBarTop + 1.0f, 0.75f, title, 255, 255, 255,
                      kRight });
    texts.push_back({ kRight - 2.0f - DuoText_Width(tag, 0.45f), kBarTop + 4.0f, 0.45f, tag, 255, 150, 60,
                      kRight });
    DuoText_Flush(gfxp, texts);
    texts.clear();

    DualScreenHUD_DrawRect(gfxp, (s32)kLeft - 2, (s32)kHintTop - 2, (s32)kRight + 2, (s32)bottom + 2, 0, 0, 0, 170);

    const Rando::Location* location = Rando::StaticData::GetLocation(sHintCheck);
    const DuoHint* hint = DuoHints_Find(sHintCheck);
    const auto& ctx = Rando::Context::GetInstance();
    Rando::ItemLocation* loc = ctx->GetItemLocation(sHintCheck);

    const float x0 = kLeft + 4.0f;
    const float width = kRight - 4.0f - x0;
    const float bodyScale = 0.6f;
    const float headScale = 0.65f;
    const float lineH = DuoText_LineHeight(bodyScale) + 1.0f;
    const float scroll = std::round(sHintScroll);
    float y = kHintTop + 2.0f - scroll;

    // Check name, area and state.
    for (const std::string& line : WrapText(location->GetShortName(), 0.7f, width)) {
        texts.push_back({ x0, y, 0.7f, line, 255, 245, 200, kRight });
        y += DuoText_LineHeight(0.7f) + 1.0f;
    }
    std::string state = "Not in logic yet";
    u8 sr = 170, sg = 170, sb = 170;
    if (IsCollected(loc)) {
        state = "Collected";
        sr = 120, sg = 230, sb = 120;
    } else if (loc->GetIsSkipped()) {
        state = "Skipped";
    } else if (sInLogic.count(sHintCheck)) {
        state = "In logic";
        sr = 255, sg = 220, sb = 0;
    }
    texts.push_back({ x0, y, 0.5f, AreaName(location->GetArea()) + "  -  " + state, sr, sg, sb, kRight });
    y += DuoText_LineHeight(0.5f) + 5.0f;

    sRevealButton = { 0, 0, 0, 0 };
    if (hint != nullptr) {
        const char* tiers[3] = { hint->nudge, hint->approach, hint->solution };
        static const u8 kTierColor[3][3] = { { 140, 200, 255 }, { 255, 210, 120 }, { 255, 140, 140 } };
        int& revealed = sRevealed[sHintCheck];
        for (int t = 0; t < revealed && t < 3; t++) {
            texts.push_back({ x0, y, headScale, kTierNames[t], kTierColor[t][0], kTierColor[t][1], kTierColor[t][2],
                              kRight });
            y += DuoText_LineHeight(headScale) + 1.0f;
            for (const std::string& line : WrapText(tiers[t], bodyScale, width)) {
                texts.push_back({ x0, y, bodyScale, line, 235, 235, 235, kRight });
                y += lineH;
            }
            y += 5.0f;
        }
        if (revealed < 3) {
            // "Show <tier>" button.
            std::string label = std::string("Show ") + kTierNames[revealed];
            if (revealed == 2) {
                label += " (spells it out)";
            }
            const float bh = 18.0f;
            const float bw = std::min(width, DuoText_Width(label, headScale) + 20.0f);
            const float bx = 160.0f - bw / 2.0f;
            if (y >= kHintTop && y + bh <= bottom) {
                DualScreenHUD_DrawRect(gfxp, (s32)bx, (s32)y, (s32)(bx + bw), (s32)(y + bh), 60, 80, 150, 230);
            }
            texts.push_back({ bx + 10.0f, y + (bh - DuoText_LineHeight(headScale)) / 2.0f, headScale, label, 255,
                              255, 255, bx + bw });
            sRevealButton = { bx, std::max(y, kHintTop), bx + bw, std::min(y + bh, bottom) };
            y += bh + 6.0f;
        }
    } else {
        for (const std::string& line :
             WrapText("No written hint for this check yet.", bodyScale, width)) {
            texts.push_back({ x0, y, bodyScale, line, 200, 200, 200, kRight });
            y += lineH;
        }
        y += 4.0f;
    }

    // A general tip for this kind of check, once the first tier is out (or when there's no written hint).
    const char* tip = DuoHints_GeneralTip(location->GetRCType());
    if (tip != nullptr && (hint == nullptr || sRevealed[sHintCheck] > 0)) {
        texts.push_back({ x0, y, headScale, "General tip", 170, 170, 255, kRight });
        y += DuoText_LineHeight(headScale) + 1.0f;
        for (const std::string& line : WrapText(tip, bodyScale, width)) {
            texts.push_back({ x0, y, bodyScale, line, 210, 210, 230, kRight });
            y += lineH;
        }
    }

    const float contentH = y + scroll - kHintTop + 4.0f;
    sHintScroll = std::clamp(sHintScroll, 0.0f, std::max(0.0f, contentH - (bottom - kHintTop)));
    DuoText_Flush(gfxp, texts, kHintTop, bottom);
}

void HandleTap(float x, float y) {
    if (sHintOpen) {
        if (y >= kBarTop - 2.0f && y <= kBarBottom + 2.0f && x >= kPrevX0 - 4.0f && x <= kPrevX1 + 4.0f) {
            sHintOpen = false;
        } else if (sRevealButton.x1 > sRevealButton.x0 && x >= sRevealButton.x0 && x <= sRevealButton.x1 &&
                   y >= sRevealButton.y0 && y <= sRevealButton.y1) {
            int& revealed = sRevealed[sHintCheck];
            revealed = std::min(revealed + 1, 3);
        }
        return;
    }
    if (y >= kBarTop - 2.0f && y <= kBarBottom + 2.0f) {
        if (x >= kGridX0 && x <= kGridX1) {
            sGridOpen = !sGridOpen;
        } else if (x >= kHereX0 && x <= kHereX1) {
            if (sCurrentArea != RCAREA_INVALID) {
                sViewArea = sCurrentArea;
            }
            sGridOpen = false;
            sListScroll = 0.0f;
        } else if (!sGridOpen && x >= kPrevX0 && x <= kPrevX1) {
            StepArea(-1);
        } else if (!sGridOpen && x >= kNextX0 && x <= kNextX1) {
            StepArea(1);
        }
        return;
    }
    if (!sGridOpen && HintsEnabled() && y >= kListTop && y < ListBottom()) {
        for (const RowHit& row : sRowHits) {
            if (y >= row.y0 && y < row.y1) {
                OpenHint(row.rc);
                return;
            }
        }
    }
    if (sGridOpen && y >= 26.0f && y < ListBottom()) {
        float localY = y - 26.0f + sGridScroll;
        int col = (int)((x - kLeft) / (kTileW + kTileGap));
        int row = (int)(localY / (kTileH + kTileGap));
        if (x >= kLeft && col >= 0 && col < kGridColumns && row >= 0) {
            int index = row * kGridColumns + col;
            if (index < (int)sAreas.size()) {
                sViewArea = sAreas[index];
                sGridOpen = false;
                sListScroll = 0.0f;
            }
        }
    }
}

void RegisterDuoChecklist() {
    COND_HOOK(OnLoadGame, true, [](int32_t) {
        sListDirty = true;
        sCurrentArea = RCAREA_INVALID;
        sViewArea = RCAREA_INVALID;
        sGridOpen = false;
        sHintOpen = false;
        sRevealed.clear();
    });
    COND_HOOK(OnTransitionEnd, true, [](int16_t) { sLogicDirty = true; });
    COND_HOOK(OnItemReceive, true, [](GetItemEntry) { sLogicDirty = true; });
}

} // namespace

static RegisterShipInitFunc initFunc(RegisterDuoChecklist, { "IS_RANDO" });

void DuoChecklistPage_Draw(Gfx** gfxp) {
    if (!IS_RANDO) {
        std::vector<DuoText> texts;
        std::string text = "Not a randomizer save";
        float scale = 0.8f;
        texts.push_back({ 160.0f - DuoText_Width(text, scale) / 2.0f, 110.0f, scale, text, 200, 200, 200, kRight });
        DuoText_Flush(gfxp, texts);
        return;
    }
    UpdateState();
    if (sHintOpen && sHintCheck != RC_UNKNOWN_CHECK && HintsEnabled()) {
        DrawHint(gfxp);
    } else if (sGridOpen) {
        DrawGrid(gfxp);
    } else {
        DrawList(gfxp);
    }
}

void DuoChecklistPage_Touch(int action, float x, float y) {
    switch (action) {
        case 0: // down
            sFingerDown = true;
            sDragging = false;
            sDownX = x;
            sDownY = y;
            sLastY = y;
            break;
        case 2: // move: drag scrolls the list or the grid
            if (!sFingerDown) {
                break;
            }
            if (!sDragging && (std::abs(x - sDownX) > kTapSlop || std::abs(y - sDownY) > kTapSlop)) {
                sDragging = sDownY > kBarBottom + 2.0f; // the top bar doesn't scroll
            }
            if (sDragging) {
                float dy = y - sLastY;
                if (sHintOpen) {
                    sHintScroll -= dy;
                } else if (sGridOpen) {
                    sGridScroll -= dy;
                } else {
                    sListScroll -= dy;
                }
            }
            sLastY = y;
            break;
        case 1: // up: a tap if the finger didn't travel
            if (sFingerDown && !sDragging && std::abs(x - sDownX) <= kTapSlop && std::abs(y - sDownY) <= kTapSlop) {
                HandleTap(x, y);
            }
            sFingerDown = false;
            sDragging = false;
            break;
        default:
            sFingerDown = false;
            sDragging = false;
            break;
    }
}

std::string DuoChecklist_CurrentAreaName() {
    if (gPlayState == nullptr) {
        return "";
    }
    RandomizerCheckArea area = IS_RANDO ? CheckTracker::GetCheckArea()
                                        : RandomizerCheckObjects::GetRCAreaBySceneID(
                                              static_cast<SceneID>(gPlayState->sceneNum));
    return area == RCAREA_INVALID ? std::string() : RandomizerCheckObjects::GetRCAreaName(area);
}

bool DuoChecklist_GetTotals(int* collected, int* total) {
    if (!IS_RANDO) {
        return false;
    }
    if (sListDirty) {
        sListDirty = false;
        RebuildCheckLists();
        sLogicDirty = true;
    }
    *collected = 0;
    *total = 0;
    for (RandomizerCheckArea area : sAreas) {
        AreaCounts counts = CountArea(area);
        *collected += counts.collected;
        *total += counts.total;
    }
    return true;
}
