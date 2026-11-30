Test build of Ship of Harkinian 9.3.1 (Android, based on linkzenic's port) for the Retroid Pocket Duo.
Not an official Ship of Harkinian release.

**Changes since the previous build** (the first `latest-duo` build: dual-screen HUD + Kokiri Forest checklist)

### Fixes
- **Top-screen HUD copy is no longer a black box.** The HUD's off-screen buffer had no transparency
  channel. It now has one and is cleared to transparent every frame.
- **Controller no longer controls the game while the settings menu is open.** Game input is blocked
  whenever the menu is visible.
- Closing or hiding the bottom screen (for example pressing Home) no longer detaches the game's own
  graphics context.

### New
- **Checklist follows your current area.** The bottom-screen checklist now shows the checks for the area
  you are in (overworld areas and dungeons), with the area name, collected/total, and how many are in
  logic. It updates when you change area or get an item.
- **Settings menu on the bottom screen.** The Ship of Harkinian menu (Back/Select to open) now appears
  on the bottom screen instead of over the game:
  - Tap to select. Drag up or down to scroll.
  - Controller: D-pad or left stick to move, A to select, B to go back, L/R to switch tabs.
  - Turn off with *Enhancements → Graphics → UI → Dual Screen: Settings Menu on Bottom Screen*.
- **Bigger menu text by default** (Menu Scale 2.0x). Change it in *Settings → Menu Scale*.
- **Bottom-screen background.** The pause menu's item panel, loaded from your own game files, now sits
  behind the bottom-screen HUD, with a dark band over its title and a dark backing behind the checklist.
  Toggle: *Dual Screen HUD: Background Panel*.

### Known limits
- Sliders can't be dragged by touch on the bottom screen yet. Use a controller, or the slider's +/- buttons.
- The top-screen HUD copy sits in the middle 4:3 area. Semi-transparent HUD parts may look a little faint there.
- Pop-up windows opened from the menu (for example file browsers) still appear on the top screen.

Install over the previous build; saves and settings are kept (data folder `/SOH-Duo`).
