Test build of Ship of Harkinian 9.3.1 (Android, based on linkzenic's port) for the Retroid Pocket Duo.
Not an official Ship of Harkinian release.

**Changes since duo-0.3.1**

### Fixes
- **The HUD is back on the top screen.** The game now draws its HUD normally on the main screen, at the
  real widescreen edges, instead of copying it over from the second screen (that copy never worked). The
  Z-target reticle and enemy health bars stay on the top screen as before.
- **Controller navigation in the settings menu starts on the options.** The first D-pad press now lands
  on the first option of the open section instead of the sidebar. This also happens when the menu opens
  and when you switch tabs with L/R.
- **No more scroll bars** in the bottom-screen settings menu. Drag to scroll.

### Changed
- **All dual-screen options are in one tab: Settings → Dual Screen.** They were spread across the
  Enhancements tabs. The "Also Show on Top Screen" and "Background Panel" options are gone, since they no
  longer apply.
- The bottom screen no longer shows the HUD (it's on the top screen) and no longer has the panel
  background. The backdrop is plain for now.

### New: bottom screen pages
Tap the pause screen's side buttons on the left and right edges to swap pages. It plays the pause menu's
page-turn sound and cuts straight to the next page (no rotation). The pages:
- **Map:**
  - The area name, in the game's font.
  - The **minimap**, centred, with its compass and entrance markers. It moves off the top screen; turn
    off *Minimap on Bottom Screen* to keep it on top. L still toggles it.
  - **Touch C-buttons** with your equipped items and ammo counts. Holding one is exactly like holding the
    real C button, so you can aim the slingshot or bow while holding it.
  - **Ocarina button:** takes out your ocarina, like a C-button would. It follows the same rules as the
    C-buttons for when items can be used.
  - **Boots button:** appears once you own Iron or Hover Boots. Each tap switches to the next boots you
    own, like equipping them from the pause screen. It doesn't work in cutscenes or conversations.
- **Checklist:** the randomizer checklist, now interactive. The top bar is:
  `◄  [areas grid]  Area name  [here]  ►`
  - ◄ / ► step through the areas.
  - The grid button opens every area at once, with collected/total and the in-logic count in yellow.
    Tap an area to open it.
  - The "here" button jumps back to where you are. This also happens automatically when you change area.
  - Drag the list to scroll.
  - *Only Show In-Logic Checks* (in the Dual Screen tab) hides everything else.
- **Quest Status:** the pause screen's quest page with what you own (medallions, stones, songs, Gold
  Skulltulas, heart pieces).
- **Run Stats:** play time, checks found, deaths, damage taken, enemies defeated, chests, rupees, sword
  swings, rolls, backflips, sidehops, bonks, steps, pots, bushes, Bombchus, ice traps and pauses. These
  come from SoH's own gameplay stats. Drag to scroll.

### Known limits
- The minimap is drawn at its normal size; it isn't scaled up. It only shows while the Map page is open.
- The bottom screen keeps a 4:3 layout, so there are dark bars at its top and bottom on the Duo.
- The bottom-screen pages are touch-only; the controller always drives the game.
- Pop-up windows opened from the settings menu (file browsers, the quit confirmation) still appear on the
  top screen.

Install over the previous build; saves and settings are kept (data folder `/SOH-Duo`).
