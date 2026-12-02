#pragma once

// Duo build: the hint system's text. C++ only.
//
// Every hint explains how to reach a check, never what item is in it. Two tiers:
//   approach - who (child/adult), when (day/night), where to look and which item or song is needed
//   solution - step by step
// All text is written for this project in our own words. Wikis (OoT Randomizer Wiki, Zelda Wiki) are research
// only; nothing is copied from them or from commercial guide sites. See CLAUDE.md.

#include "soh/Enhancements/randomizer/randomizerTypes.h"

struct DuoHint {
    const char* approach;
    const char* solution;
};

// The written hint for `rc`, or nullptr if there isn't one yet (vanilla dungeon layouts only; Master Quest
// checks have none).
const DuoHint* DuoHints_Find(RandomizerCheck rc);

// A short general tip for a kind of check (cows, scrubs, Gold Skulltulas, ...), or nullptr.
const char* DuoHints_GeneralTip(RandomizerCheckType type);

// Number of checks with a written hint (shown on the hint screen).
int DuoHints_Count();
