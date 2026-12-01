// Duo build: the bottom screen's randomizer checklist page. See DuoChecklistPage.h.
//
// Layout (native 320x240; the page uses x 36..284):
//   top bar  : [<]  [areas grid]   Area title   [here]  [>]
//   counts   : collected/total and how many are in logic
//   list     : the viewed area's checks (drag to scroll), or the grid of all areas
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
        DuoFont_Begin(gfxp);
        Gfx* gfx = *gfxp;
        gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, (s32)clipTop, SCREEN_WIDTH, (s32)clipBottom);
        *gfxp = gfx;
        for (const DuoText& t : texts) {
            if (t.y + 16.0f * t.scale < clipTop || t.y > clipBottom) {
                continue;
            }
            DuoFont_Draw(gfxp, t.x, t.y, t.scale, t.text.c_str(), t.r, t.g, t.b, t.maxX);
        }
        gfx = *gfxp;
        gDPSetScissor(gfx++, G_SC_NON_INTERLACE, 0, 0, SCREEN_WIDTH, SCREEN_HEIGHT);
        *gfxp = gfx;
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
constexpr float kListBottom = 236.0f;
constexpr float kRowScale = 0.7f;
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

    // Title, centred between the buttons (text only).
    const float titleScale = 0.75f;
    const float left = kGridX1 + 4.0f;
    const float right = kHereX0 - 4.0f;
    float width = std::min(DuoText_Width(title, titleScale), right - left);
    float x = left + (right - left - width) / 2.0f;
    texts.push_back({ x, kBarTop + 1.0f, titleScale, title, 255, 255, 255, right });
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
    DualScreenHUD_DrawRect(gfxp, (s32)kLeft - 2, (s32)kListTop - 2, (s32)kRight + 2, (s32)kListBottom + 2, 0, 0, 0,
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

    const float rowHeight = std::max(DuoText_LineHeight(kRowScale), 8.0f) + 1.0f;
    const float markColumn = kLeft + 2.0f;
    const float nameColumn = markColumn + DuoText_Width("[X] ", kRowScale);
    int rows = 0;
    for (RandomizerCheck rc : ordered) {
        Rando::ItemLocation* loc = ctx->GetItemLocation(rc);
        const char* mark;
        u8 r, g, b;
        if (IsCollected(loc)) {
            mark = "[X]";
            r = 120, g = 255, b = 120;
        } else if (loc->GetIsSkipped()) {
            mark = "[S]";
            r = g = b = 150;
        } else if (sInLogic.count(rc)) {
            mark = "[ ]";
            r = 255, g = 230, b = 0;
        } else {
            mark = " - ";
            r = g = b = 150;
        }
        if (logicOnly && !(mark[1] == ' ' && mark[0] == '[')) {
            continue;
        }
        float y = kListTop + rows * rowHeight - sListScroll;
        texts.push_back({ markColumn, y, kRowScale, mark, r, g, b, kRight });
        texts.push_back({ nameColumn, y, kRowScale, Rando::StaticData::GetLocation(rc)->GetShortName(), r, g, b,
                          kRight });
        rows++;
    }
    if (rows == 0) {
        texts.push_back({ markColumn, kListTop, kRowScale,
                          logicOnly ? "Nothing in logic here" : "No checks in this area", 150, 150, 150, kRight });
    }
    // Keep the scroll inside the list.
    float maxScroll = std::max(0.0f, rows * rowHeight - (kListBottom - kListTop));
    sListScroll = std::clamp(sListScroll, 0.0f, maxScroll);
    DuoText_Flush(gfxp, texts, kListTop, kListBottom);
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
    const int count = (int)sAreas.size();
    const int gridRows = (count + kGridColumns - 1) / kGridColumns;
    float maxScroll = std::max(0.0f, gridRows * (kTileH + kTileGap) - (kListBottom - gridTop));
    sGridScroll = std::clamp(sGridScroll, 0.0f, maxScroll);

    const float nameScale = 0.5f;
    for (int i = 0; i < count; i++) {
        RandomizerCheckArea area = sAreas[i];
        float x0 = kLeft + (i % kGridColumns) * (kTileW + kTileGap);
        float y0 = gridTop + (i / kGridColumns) * (kTileH + kTileGap) - sGridScroll;
        if (y0 + kTileH < gridTop || y0 > kListBottom) {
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
        s32 ty1 = (s32)std::min(y0 + kTileH, kListBottom);
        if (ty1 > ty0) {
            DualScreenHUD_DrawRect(gfxp, (s32)x0, ty0, (s32)(x0 + kTileW), ty1, bgR, bgG, bgB, 230);
        }

        std::vector<std::string> lines = WrapTwoLines(AreaName(area), nameScale, kTileW - 4.0f);
        float ty = y0 + 1.0f;
        for (const std::string& line : lines) {
            texts.push_back({ x0 + 2.0f, ty, nameScale, line, 255, 255, 255, x0 + kTileW - 2.0f });
            ty += DuoText_LineHeight(nameScale);
        }
        char buf[32];
        snprintf(buf, sizeof(buf), "%d/%d", counts.collected, counts.total);
        std::string countText = buf;
        float cy = y0 + kTileH - DuoText_LineHeight(nameScale) - 1.0f;
        texts.push_back({ x0 + 2.0f, cy, nameScale, countText, done ? (u8)120 : (u8)200, done ? (u8)255 : (u8)200,
                          done ? (u8)120 : (u8)200, x0 + kTileW - 2.0f });
        if (counts.inLogic > 0) {
            snprintf(buf, sizeof(buf), "%d", counts.inLogic);
            std::string logicText = buf;
            texts.push_back({ x0 + kTileW - 3.0f - DuoText_Width(logicText, nameScale), cy, nameScale, logicText,
                              255, 230, 0, x0 + kTileW });
        }
    }
    DuoText_Flush(gfxp, texts, gridTop, kListBottom);
}

void HandleTap(float x, float y) {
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
    if (sGridOpen && y >= 26.0f) {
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
    if (sGridOpen) {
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
                if (sGridOpen) {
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
