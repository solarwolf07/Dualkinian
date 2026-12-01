Test build of Ship of Harkinian 9.3.1 (Android, based on linkzenic's port) for the Retroid Pocket Duo,
now called **Dualkinian**. Not an official Ship of Harkinian release.

**Changes since duo-0.4.0**

### New: touch item buttons on the Checklist page
- The C-buttons, Ocarina and Boots buttons now also appear under the randomizer checklist, so you can
  use items without leaving the tracker. They work exactly like the ones on the Map page.
- Each page has its own layout option in **Settings → Dual Screen**:
  - *Map Page Item Buttons*: Full (default, the C-button diamond as before) / Compact / None
  - *Checklist Page Item Buttons*: Full / Compact (default, one row along the bottom) / None
- The list gets shorter to make room for the buttons; choose *None* for the full-height list.

### Checklist look
- **Check markers** instead of `[X]` / `[ ]` text. Each state has its own shape, so you don't have to
  rely on colour:
  - green **check mark**: collected
  - yellow **diamond**: in logic, go get it
  - grey **padlock**: not in logic yet
  - grey **slash**: skipped
- Alternating row stripes, and long check names now end in "..." instead of being cut off.
- **Area icons** on the "all areas" grid and next to the area name in the top bar (e.g. Kokiri Sword for
  Kokiri Forest, the medallions and spiritual stones for dungeons). They come from your own game files.

### Text options
- *Bottom Screen Font*: Game (default) or Plain. Plain is a small fixed-width font that can be easier to
  read for long check names. Affects all bottom-screen pages.
- *Checklist Text Size*: Small / Normal (default) / Large.

### Other
- **The app is now called Dualkinian** on your home screen and in its setup dialogs. It installs over the
  previous build as the same app; saves and settings are kept.
- **Disable Touch Controls** is now also in **Settings → Dual Screen**. It's SoH's existing option, the
  same one as in Settings → Touch Controls, and hides the on-screen controls and the grey eye button on
  the top screen.

### Known limits
- The minimap is drawn at its normal size; it isn't scaled up. It only shows while the Map page is open.
- The bottom screen keeps a 4:3 layout, so there are dark bars at its top and bottom on the Duo.
- The bottom-screen pages are touch-only; the controller always drives the game.
- Pop-up windows opened from the settings menu (file browsers, the quit confirmation) still appear on the
  top screen.
- Not yet tested with texture packs: whether the area icons follow your pack is still unknown.

Install over the previous build; saves and settings are kept (data folder `/SOH-Duo`).
