Test build of Ship of Harkinian 9.3.1 (Android, based on linkzenic's port) for the Retroid Pocket Duo.
Not an official Ship of Harkinian release.

**Changes since duo-0.3.0**

### Fixes
- **Top-screen HUD copy: the black box is gone.** Each frame the HUD buffer was "cleared" with a black
  rectangle that the renderer draws fully opaque. That clear is removed; the buffer is now only cleared to
  transparent after each frame is shown.
- **Touch scrolling in the settings menu works properly.** Before, every finger movement queued two input
  events that the menu could only take one per frame, so scrolling lagged, kept going after you let go,
  and taps and button presses got stuck behind it. Now:
  - Drag to scroll. The list follows your finger 1:1 and stops when you lift it.
  - Tap to select.
  - Touch and hold for a moment, then drag, to move a **slider**. (Sliders can now be dragged by touch.)
- **Controller navigation in the settings menu works across the whole menu.** The D-pad / left stick now
  moves freely between the tab bar, the sidebar and the settings columns (before, you were stuck inside one
  panel), and the list scrolls to follow the selection.
- Taps on the bottom screen while the menu was closed were saved up and replayed when it opened. They no
  longer are.
- Corrects the 0.3.0 notes: L/R did not switch tabs in that build. They do now (see below).

### Changed
- **Menu text scale is now 1.25x** (was 2.0x). This is applied once on update. Change it in
  *Settings → Menu Scale*.

### New
- **Menu controller shortcuts** (bottom-screen menu):
  - A: select
  - B: back; releasing B closes the menu when nothing is being edited
  - L / R: previous / next top tab
  - L2 / R2: previous / next sidebar section
  - If A and B are the wrong way round on your Duo, turn on
    *Enhancements → Graphics → UI → Dual Screen Menu: Swap A/B*.
- **Checklist in the game's own font**, from your game files, with a drop shadow. It shows 11 checks at a
  time instead of 13. To go back to the small debug font, turn off *Dual Screen Checklist: Use Game Font*.
- **Quest Status page on the bottom screen.** Tap the bottom screen (menu closed) to switch between the
  Checklist and the Quest Status page. The Quest Status page shows what you own, in the same places as the
  pause screen:
  - medallions
  - spiritual stones
  - songs, as coloured notes
  - Stone of Agony and Gerudo Card
  - Gold Skulltula count
  - heart pieces
  It is display only: no cursor and no song playback. It needs *Dual Screen HUD: Background Panel* turned on.

### Known limits
- On the Quest Status page, the HUD minimap can cover the spiritual stones.
- Pop-up windows opened from the menu (for example file browsers, the quit confirmation) still appear on
  the top screen.

Install over the previous build; saves and settings are kept (data folder `/SOH-Duo`).
