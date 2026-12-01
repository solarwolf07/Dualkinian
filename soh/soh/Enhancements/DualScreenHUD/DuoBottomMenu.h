#pragma once

// Duo build: shows the SoH settings menu on the secondary (bottom) screen instead of over the game.
// The menu is drawn in its own ImGui context sized to the bottom screen, rendered into a GL texture, and
// presented by DualScreenHUD_PresentFrame. Touch on the bottom screen and controller buttons drive it.

#include <functional>

struct DuoBottomMenuHooks {
    std::function<void()> draw;                // draws the menu (inside the bottom-screen ImGui context)
    std::function<void()> close;               // hides the menu
    std::function<void(int, int)> step;        // (top tab step, sidebar section step), each -1/0/+1
};

// Draws the menu on the bottom screen using `hooks`. Returns false (and draws nothing) when no secondary
// display is attached or the feature is turned off, in which case the caller should draw the menu normally.
bool DuoBottomMenu_Draw(const DuoBottomMenuHooks& hooks);

// Call every frame. Blocks controller input from reaching the game while the menu is visible, and handles
// bottom-screen taps while the menu is not shown there (they switch the bottom-screen page).
void DuoBottomMenu_UpdateGameInputBlock(bool menuVisible);
