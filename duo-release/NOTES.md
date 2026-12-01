Test build of Ship of Harkinian 9.3.1 (Android, based on linkzenic's port) for the Retroid Pocket Duo,
called **Dualkinian**. Not an official Ship of Harkinian release.

**Changes since duo-0.5.0**

### New: pause-screen backgrounds
Every bottom-screen page now sits on the matching page of the pause screen, loaded from your own game
files:
- **Map** → the pause Map page (red-brown)
- **Checklist** → the Select Item page (blue)
- **Quest Status** → the Quest Status page (olive/gold)
- **Run Stats** → the Equipment page (green)

The colours come from SoH's own **Cosmetics Editor → Kaleido** options (e.g. *Quest Status Color*,
*Item Select Color*), so changing them there changes the bottom screen too. Lists keep their dark
backing so text stays readable.

### Fixes
- **Game font no longer gets cut off** along a line near the top of the checklist and the area grid.
  The clipping is now done per letter, so rows slide smoothly in and out at the list edges.
- **Smoother scrolling:** the list and the row stripes now move together in whole pixels instead of
  wobbling against each other.
- **Quest Status colours restored.** The page used the wrong page's blue colours in horizontal stripes.
  It now has the real olive/gold colours with the pause screen's smooth left-to-right shading.
- **The compass works on the bottom-screen minimap.** The yellow arrow (you) and red arrow (where you
  came in) now show on the overworld and dungeon minimaps, and the entrance markers are in the right
  place.

### Known limits
- Scrolling still updates at the game's own frame rate, so it isn't buttery smooth.
- The pause panels' name plates ("SELECT ITEM", "EQUIPMENT", ...) are dimmed behind the page's title
  bar, but may still show faintly.
- The minimap is drawn at its normal size; it isn't scaled up. It only shows while the Map page is open.
- The bottom screen keeps a 4:3 layout, so there are dark bars at its top and bottom on the Duo.
- The bottom-screen pages are touch-only; the controller always drives the game.
- Pop-up windows opened from the settings menu (file browsers, the quit confirmation) still appear on the
  top screen.
- Texture packs are not supported by the bottom screen.

Install over the previous build; saves and settings are kept (data folder `/SOH-Duo`).
