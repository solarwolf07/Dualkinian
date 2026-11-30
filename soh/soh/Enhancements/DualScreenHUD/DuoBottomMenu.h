#pragma once

// Duo build: shows the SoH settings menu on the secondary (bottom) screen instead of over the game.
// The menu is drawn in its own ImGui context sized to the bottom screen, rendered into a GL texture, and
// presented by DualScreenHUD_PresentFrame. Touch on the bottom screen and controller buttons drive it.

#include <functional>

// Draws the menu on the bottom screen by calling `drawMenu` inside the bottom-screen ImGui context.
// Returns false (and draws nothing) when no secondary display is attached or the feature is turned off,
// in which case the caller should draw the menu normally.
bool DuoBottomMenu_Draw(const std::function<void()>& drawMenu);

// Blocks controller/touch input from reaching the game while the menu is visible. Call every frame.
void DuoBottomMenu_UpdateGameInputBlock(bool menuVisible);
