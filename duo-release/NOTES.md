Test build of Ship of Harkinian 9.3.1 (Android, based on linkzenic's port) for the Retroid Pocket Duo,
called **Dualkinian**. Not an official Ship of Harkinian release.

**Changes since duo-0.6.0**

### Map page layout
- **Bigger minimap.** The minimap is now zoomed to fill the Map page's black window, about 1.7× on
  dungeon maps (up to 2× when the touch item buttons are set to Compact or Off). The compass arrows,
  dungeon entrance markers and chest/boss marks scale with it and stay in the right place.
- **Centred map.** The map is centred in the panel's black window, clear of the page-swap buttons and
  the touch item buttons.
- **Title in the name plate.** The area name now sits centred in the Map panel's top stone bar, where
  the pause screen's "MAP" lettering was. The lettering is covered with plain stone, so the dark band
  across the top is gone on this page.

### Known limits
- The zoomed minimap uses the game's own low-resolution map art, so it looks blocky up close.
- The other pages' name plates ("SELECT ITEM", "EQUIPMENT", ...) are still dimmed behind a dark band and
  may show faintly.
- Scrolling still updates at the game's own frame rate, so it isn't buttery smooth.
- The bottom screen keeps a 4:3 layout, so there are dark bars at its top and bottom on the Duo.
- The bottom-screen pages are touch-only; the controller always drives the game.
- Pop-up windows opened from the settings menu (file browsers, the quit confirmation) still appear on the
  top screen.
- Texture packs are not supported by the bottom screen.

Install over the previous build; saves and settings are kept (data folder `/SOH-Duo`).
