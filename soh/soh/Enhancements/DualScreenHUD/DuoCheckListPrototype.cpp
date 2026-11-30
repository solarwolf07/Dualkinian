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
constexpr int kMaxNameChars = 33;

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

extern "C" void DuoCheckList_Draw(Gfx** gfxp) {
    GfxPrint printer;
    GfxPrint_Init(&printer);
    GfxPrint_Open(&printer, *gfxp);

    if (!IS_RANDO) {
        GfxPrint_SetColor(&printer, 200, 200, 200, 255);
        GfxPrint_SetPos(&printer, kLeftCol, kFirstRow);
        GfxPrint_Printf(&printer, "Not a randomizer save");
    } else {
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

        int row = kFirstRow;
        GfxPrint_SetColor(&printer, 255, 255, 255, 255);
        GfxPrint_SetPos(&printer, kLeftCol, row);
        char header[48];
        snprintf(header, sizeof(header), "%.22s %d/%d  logic:", sAreaName.c_str(), got, (int)sChecks.size());
        GfxPrint_Printf(&printer, "%s", header);
        GfxPrint_SetColor(&printer, 255, 230, 0, 255);
        GfxPrint_Printf(&printer, " %d", inLogic);
        row++;

        std::vector<RandomizerCheck> ordered = sChecks;
        std::stable_sort(ordered.begin(), ordered.end(), [&ctx](RandomizerCheck a, RandomizerCheck b) {
            return DisplayRank(a, ctx->GetItemLocation(a)) < DisplayRank(b, ctx->GetItemLocation(b));
        });

        int shown = 0;
        for (RandomizerCheck rc : ordered) {
            if (shown == kMaxCheckRows) {
                break;
            }
            Rando::ItemLocation* loc = ctx->GetItemLocation(rc);
            const char* mark;
            if (IsCollected(loc)) {
                mark = "[X]";
                GfxPrint_SetColor(&printer, 120, 255, 120, 255);
            } else if (loc->GetIsSkipped()) {
                mark = "[S]";
                GfxPrint_SetColor(&printer, 150, 150, 150, 255);
            } else if (sInLogic.count(rc)) {
                mark = "[ ]";
                GfxPrint_SetColor(&printer, 255, 230, 0, 255);
            } else {
                mark = " - ";
                GfxPrint_SetColor(&printer, 150, 150, 150, 255);
            }
            // Format with the C library; GfxPrint's own printf only needs to handle plain %s.
            char line[48];
            snprintf(line, sizeof(line), "%s %.*s", mark, kMaxNameChars,
                     Rando::StaticData::GetLocation(rc)->GetShortName().c_str());
            GfxPrint_SetPos(&printer, kLeftCol, row);
            GfxPrint_Printf(&printer, "%s", line);
            row++;
            shown++;
        }

        char footer[48];
        int hidden = (int)sChecks.size() - shown;
        if (hidden > 0) {
            snprintf(footer, sizeof(footer), "+%d more  logic search %d ms", hidden, (int)sLogicSearchMs);
        } else {
            snprintf(footer, sizeof(footer), "logic search %d ms", (int)sLogicSearchMs);
        }
        GfxPrint_SetColor(&printer, 150, 150, 150, 255);
        GfxPrint_SetPos(&printer, kLeftCol, row);
        GfxPrint_Printf(&printer, "%s", footer);
    }

    *gfxp = GfxPrint_Close(&printer);
    GfxPrint_Destroy(&printer);
}
