// Duo test build: prototype checklist of the current area's randomizer checks on the bottom screen.
// See DuoCheckListPrototype.h. Reads SoH's own randomizer state; writes nothing back to it.
#include "DuoCheckListPrototype.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <set>
#include <string>
#include <vector>

#include "soh/OTRGlobals.h"
#include "soh/cvar_prefixes.h"
#include "DuoFontText.h"
#include <libultraship/bridge/consolevariablebridge.h>
#include "soh/ShipInit.hpp"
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
void GfxPrint_Init(GfxPrint* printer);
void GfxPrint_Destroy(GfxPrint* printer);
void GfxPrint_Open(GfxPrint* printer, Gfx* dList);
Gfx* GfxPrint_Close(GfxPrint* printer);
void GfxPrint_SetColor(GfxPrint* printer, u32 r, u32 g, u32 b, u32 a);
void GfxPrint_SetPos(GfxPrint* printer, s32 x, s32 y);
s32 GfxPrint_Printf(GfxPrint* printer, const char* fmt, ...);
extern PlayState* gPlayState;
}

namespace {

// Layout in 8x8 text cells on the 320x240 bottom-screen buffer (40 x 30). Rows 9-24 sit between the
// hearts/buttons at the top and the rupees/minimap at the bottom.
constexpr int kFirstRow = 9;
constexpr int kMaxCheckRows = 13;
constexpr int kLeftCol = 1;

bool sDirty = true;
// Area currently listed. Follows CheckTracker::GetCheckArea() (the scene's area); keeps the last known area
// while the current scene has none.
RandomizerCheckArea sArea = RCAREA_INVALID;
std::string sAreaName;
std::vector<RandomizerCheck> sChecks;
std::set<RandomizerCheck> sInLogic;
long long sLogicSearchMs = -1;

// Same start region / age-time choice as InternalRecalculateAvailableChecks in randomizer_check_tracker.cpp.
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
    for (RandomizerCheck rc : sChecks) {
        if (!ctx->GetItemLocation(rc)->HasObtained()) {
            targets.push_back(rc);
        }
    }

    if (targets.empty()) {
        sInLogic.clear();
        sLogicSearchMs = 0;
        return;
    }

    auto start = std::chrono::steady_clock::now();
    std::vector<RandomizerCheck> reachable = ReachabilitySearch(targets, RG_NONE, true, startingRegion, ageTime);
    sLogicSearchMs =
        std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - start).count();
    sInLogic = std::set<RandomizerCheck>(reachable.begin(), reachable.end());
}

void RebuildCheckList() {
    sChecks.clear();
    sAreaName = sArea == RCAREA_INVALID ? "Unknown area" : RandomizerCheckObjects::GetRCAreaName(sArea);
    for (auto& location : Rando::StaticData::GetLocationTable()) {
        RandomizerCheck rc = location.GetRandomizerCheck();
        if (rc == RC_UNKNOWN_CHECK || rc == RC_MAX || sArea == RCAREA_INVALID || location.GetArea() != sArea) {
            continue;
        }
        if (CheckTracker::IsVisibleInCheckTracker(rc)) {
            sChecks.push_back(rc);
        }
    }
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

void RegisterDuoCheckList() {
    COND_HOOK(OnLoadGame, true, [](int32_t) { sDirty = true; });
    COND_HOOK(OnTransitionEnd, true, [](int16_t) { sDirty = true; });
    COND_HOOK(OnItemReceive, true, [](GetItemEntry) { sDirty = true; });
}

} // namespace

static RegisterShipInitFunc initFunc(RegisterDuoCheckList, { "IS_RANDO" });

namespace {

struct Segment {
    std::string text;
    u8 r, g, b;
};
using Line = std::vector<Segment>;

// Builds the header, up to `maxRows` check rows and the footer.
std::vector<Line> BuildLines(int maxRows) {
    std::vector<Line> lines;
    if (!IS_RANDO) {
        lines.push_back({ { "Not a randomizer save", 200, 200, 200 } });
        return lines;
    }
    if (gPlayState != nullptr) {
        RandomizerCheckArea area = CheckTracker::GetCheckArea();
        if (area != RCAREA_INVALID && area != sArea) {
            sArea = area;
            sDirty = true;
        }
    }
    if (sDirty) {
        sDirty = false;
        RebuildCheckList();
        RecalculateInLogic();
    }

    const auto& ctx = Rando::Context::GetInstance();
    int got = 0;
    int inLogic = 0;
    for (RandomizerCheck rc : sChecks) {
        Rando::ItemLocation* loc = ctx->GetItemLocation(rc);
        if (IsCollected(loc) || loc->GetIsSkipped()) {
            got++;
        } else if (sInLogic.count(rc)) {
            inLogic++;
        }
    }

    char buf[64];
    snprintf(buf, sizeof(buf), "%.22s %d/%d  logic:", sAreaName.c_str(), got, (int)sChecks.size());
    Line header = { { buf, 255, 255, 255 } };
    snprintf(buf, sizeof(buf), " %d", inLogic);
    header.push_back({ buf, 255, 230, 0 });
    lines.push_back(header);

    std::vector<RandomizerCheck> ordered = sChecks;
    std::stable_sort(ordered.begin(), ordered.end(), [&ctx](RandomizerCheck a, RandomizerCheck b) {
        return DisplayRank(a, ctx->GetItemLocation(a)) < DisplayRank(b, ctx->GetItemLocation(b));
    });

    int shown = 0;
    for (RandomizerCheck rc : ordered) {
        if (shown == maxRows) {
            break;
        }
        Rando::ItemLocation* loc = ctx->GetItemLocation(rc);
        const std::string& name = Rando::StaticData::GetLocation(rc)->GetShortName();
        if (IsCollected(loc)) {
            lines.push_back({ { "[X]", 120, 255, 120 }, { name, 120, 255, 120 } });
        } else if (loc->GetIsSkipped()) {
            lines.push_back({ { "[S]", 150, 150, 150 }, { name, 150, 150, 150 } });
        } else if (sInLogic.count(rc)) {
            lines.push_back({ { "[ ]", 255, 230, 0 }, { name, 255, 230, 0 } });
        } else {
            lines.push_back({ { " - ", 150, 150, 150 }, { name, 150, 150, 150 } });
        }
        shown++;
    }

    int hidden = (int)sChecks.size() - shown;
    if (hidden > 0) {
        snprintf(buf, sizeof(buf), "+%d more  logic search %d ms", hidden, (int)sLogicSearchMs);
    } else {
        snprintf(buf, sizeof(buf), "logic search %d ms", (int)sLogicSearchMs);
    }
    lines.push_back({ { buf, 150, 150, 150 } });
    return lines;
}

// Game font: rows 10 px apart between the HUD's top and bottom elements (y 71..201).
constexpr float kFontScale = 0.65f;
constexpr float kFontLineHeight = 10.0f;
constexpr float kFontTop = 71.0f;
constexpr float kFontLeft = 8.0f;
constexpr float kFontRight = 312.0f;
constexpr int kFontMaxCheckRows = 11;

void DrawWithGameFont(Gfx** gfxp) {
    std::vector<Line> lines = BuildLines(kFontMaxCheckRows);
    // Check rows: the mark in its own column so the names line up.
    const float nameColumn = kFontLeft + DuoFont_Width("[X] ", kFontScale);
    DuoFont_Begin(gfxp);
    float y = kFontTop;
    for (size_t i = 0; i < lines.size(); i++) {
        const Line& line = lines[i];
        bool checkRow = line.size() == 2 && line[0].text.size() == 3 && i != 0;
        float x = kFontLeft;
        for (size_t s = 0; s < line.size(); s++) {
            if (checkRow && s == 1) {
                x = nameColumn;
            }
            x = DuoFont_Draw(gfxp, x, y, kFontScale, line[s].text.c_str(), line[s].r, line[s].g, line[s].b,
                             kFontRight);
        }
        y += kFontLineHeight;
    }
}

void DrawWithDebugFont(Gfx** gfxp) {
    std::vector<Line> lines = BuildLines(kMaxCheckRows);
    GfxPrint printer;
    GfxPrint_Init(&printer);
    GfxPrint_Open(&printer, *gfxp);
    int row = kFirstRow;
    for (const Line& line : lines) {
        GfxPrint_SetPos(&printer, kLeftCol, row);
        std::string used;
        for (size_t s = 0; s < line.size(); s++) {
            // Format with the C library; GfxPrint's own printf only needs to handle plain %s.
            std::string text = (s > 0 && line.size() == 2 && line[0].text.size() == 3 ? " " : "") + line[s].text;
            const size_t room = 38 - std::min<size_t>(38, used.size());
            text = text.substr(0, room);
            used += text;
            GfxPrint_SetColor(&printer, line[s].r, line[s].g, line[s].b, 255);
            GfxPrint_Printf(&printer, "%s", text.c_str());
        }
        row++;
    }
    *gfxp = GfxPrint_Close(&printer);
    GfxPrint_Destroy(&printer);
}

} // namespace

extern "C" void DuoCheckList_Draw(Gfx** gfxp) {
    if (CVarGetInteger(CVAR_ENHANCEMENT("DuoChecklistGameFont"), 1) != 0) {
        DrawWithGameFont(gfxp);
    } else {
        DrawWithDebugFont(gfxp);
    }
}
