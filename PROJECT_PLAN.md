# Project Plan: Dual-Screen Randomizer Tracker for Ship of Harkinian (Android)

Status key used below:
- **DECIDED**: the project owner stated or chose this.
- **RECOMMENDED**: a suggestion from planning, not yet confirmed.
- **UNVERIFIED**: a belief from research or memory that must be checked in the
  code or on the device before relying on it.

---

## 1. Goal

Modify the open-source Ship of Harkinian (SoH) Ocarina of Time port to use the
second screen of the **Retroid Pocket Duo** as an **automatic randomizer
progress tracker**: a checklist of checks showing what has been collected and
what is currently obtainable in logic. Later: a tiered hint system for hard
checks. The project is intended to be **distributed eventually**.

Owner context: new to coding agents. Plays the randomizer without entrance/room
shuffle.

---

## 2. Target device: Retroid Pocket Duo

From web research (several articles; spec details vary by source):

- Top screen: 5.5" 1920x1080, 120 Hz OLED, 16:9.
- Bottom screen: 4.5" 120 Hz OLED, 4:3. One review lists it as 1280x960.
- Reported chipset: Qualcomm Dragonwing Q-7790, from a single aggregator site.
  **UNVERIFIED.**
- One reviewer calls it a mid-tier dual-screen Android handheld, so test
  performance early.
- **UNVERIFIED:** that the Duo exposes its second screen through the standard
  Android secondary-display mechanism the existing dual-screen fork relies on.
  It very likely does, but confirm with `adb shell dumpsys display` on the
  device.

Layout note: the fork was tested on the AYN Thor, whose bottom screen is
3.92" 1240x1080. The Duo's bottom screen is a different shape (4:3), so the
second-screen layout and scaling must be adapted.

---

## 3. Candidate bases (decide in Phase 0)

### A. chilhaps/Shipwright-Android-Dual-Screen
- Fork of Waterdish/Shipwright-Android. Shows the core HUD on the secondary
  display, with a "Dual Screen HUD" toggle under Settings > Enhancements >
  Graphics > UI. Tested on Android 13 on the AYN Thor.
- Small project (about 18 stars), created with GitHub Copilot assistance.
- Submodules (libultraship, ZAPDTR, OTRExporter) point to Waterdish's forks,
  not upstream HarbourMasters.
- Build tools as documented: Linux/WSL (Ubuntu 24.04), JDK 17, Android Studio
  Koala, SDK 31, Build-Tools 30.0.2, NDK 26.0.10792818, AGP 7.0.3, CMake
  3.31.5.
- Upstream base version: **not stated in the README. UNVERIFIED.** The README
  still refers to generating `.otr` files, which may mean the base predates
  upstream's later archive format changes. This is a hint, not proof.

### B. linkzenic/Shipwright-Android
- Appeared to be a more actively maintained Android port with releases tagged
  in the 9.2.x range. **UNVERIFIED:** how current it is and how closely it
  tracks upstream HarbourMasters/Shipwright.
- No dual-screen support.

### Phase 0 recommendation (RECOMMENDED)
Do not merge upstream forward into fork A. The dual-screen change is small and
isolated (HUD to secondary display, one settings toggle) while the Android
port's changes are broad. Prefer to **start from the newest, best-maintained
Android port and reapply the dual-screen change as a clean patch.**

Why this is first: the randomizer and its check tracker change often upstream.
The tracker is the heart of this project, so the base must be chosen before
tracker work begins, or every later merge will collide with our code.

Phase 0 tasks (plan mode, read-only):
1. Add the relevant upstream and Android-port repos as git remotes.
2. For fork A, B, and upstream HarbourMasters/Shipwright: report how far each
   is behind, with commit counts and the upstream version each is based on.
3. List the files the Android port modifies versus upstream.
4. List the files the dual-screen change touches.
5. Report whether a toolchain upgrade is needed for a newer base.
6. Recommend a base with reasons. The owner decides.

---

## 4. Phase plan

### Phase 1: Groundwork
- Get the chosen base building and running on the Duo.
- Confirm the Duo's second display is exposed (see section 2).
- Show something simple on the bottom screen.

### Phase 2: Data check (before designing in detail)
- **UNVERIFIED belief:** SoH's randomizer has a built-in check tracker that
  knows each check's collected state and which checks are available in logic.
  Verify in the chosen base.
- Determine what it exposes: the list of checks by area, per-check collected
  state, in-logic availability, and how it respects randomizer settings.
- Prefer reusing the existing tracker data and logic over writing our own. It
  runs in the same process, so read state live from the running game.
- Check whether the randomizer's check data links checks to scene/actor
  details (useful later for map icons).

### Phase 3: MVP tracker UI (bottom screen)
**DECIDED design:**
- Fully **automatic**. No manual check marking required.
- Top: a row of icons, one per game area (each dungeon and overworld region).
  Each icon has a **yellow number** showing how many checks in that area are
  **in logic and not yet collected**.
- Below the row: an **auto-populated checklist** for the area the player is
  currently in, driven by the current scene. Example: in the Great Deku Tree
  it lists the slingshot chest, lobby recovery heart chest, and so on.
  Collected checks are visibly marked.

**RECOMMENDED additions:**
- Touch is still useful for browsing: tapping an area icon peeks at that
  area's list. By default the list follows the player. Add a "pin" option or
  snap back on scene change.
- Respect randomizer settings: do not list or count checks for categories that
  are not shuffled (for example shops, scrubs, cows).
- "Available" means in logic with the current items. Optionally show a dimmer
  count for reachable-but-out-of-logic checks.
- Scene-to-area mapping is simple for vanilla layouts. **Entrance, grotto,
  and room shuffle are DEFERRED** (see section 7). Design hazard to remember:
  a grotto is its own scene, but its check belongs to a region such as Hyrule
  Field.

**STATUS (duo-0.4.0): done.** Deviation from the design above, accepted by the
user: the always-visible icon row became an "all areas" grid opened from a
button in the checklist's top bar (screen space is tight at 320x240). The list
follows the player and snaps back on area change; a "here" button returns to it.

### Phase 4: Assets and styling
See section 5.

**STATUS (duo-0.5.0): done for the checklist** (the planned 0.5 and 0.6 were
merged into one build at the user's request).
- Check states are procedural 8x8 markers with distinct shapes: check mark
  (collected), diamond (in logic), padlock (not in logic), slash (skipped).
- Area icons: one representative item icon per area from `gItemIcons`
  (table `AreaIcon()` in `DuoChecklistPage.cpp`): dungeons use their
  medallion / spiritual stone or key item, overworld areas a well-known item
  from there. The area name stays on the tile as the fallback.
- Font: "Bottom Screen Font" (Game / Plain) and "Checklist Text Size"
  (Small / Normal / Large) options.
- Also added: touch item buttons on the Checklist page; Full / Compact / None
  layout per page. App renamed to "Dualkinian" (display name only; the
  application ID is unchanged so it installs over earlier builds).
- Texture packs: OUT of scope (user decision, 2026-12-01). Not tested or designed for.

**duo-0.6.0:** every bottom-screen page now has the matching pause-screen panel
as its background (user's choice): Map → pause Map page, Checklist → Select
Item, Quest Status → Quest Status, Run Stats → Equipment. The panels are tinted
with SoH's own Cosmetics Editor colours (Kaleido group) and fade left to right
like the real pause screen.

### Phase 5: Hint system
See section 6.

**STATUS (duo-0.7.1): working; user feedback on 0.7.0 was "works great".** History: 0.7.0-experimental was a
first draft built without input ("go wild"). The user's critique (2026-12-01): drop the Nudge tier (unhelpful)
and the sentence fragments; show the hint straight away and one tap for the solution. Now:
- Tap a check row in the Checklist to open its hint page (`DrawHint` in `DuoChecklistPage.cpp`): name, area,
  logic state, the **Hint** (approach tier, shown at once), a "Show solution" button that reveals the
  **Solution**, then a "General tip" by check type (`DuoHints_GeneralTip`). Checks with no written hint show
  the general tip only. Rows with a written hint show a blue "?".
- Hint text: `DuoHints.cpp`, one entry per `RandomizerCheck` (`approach`, `solution`), vanilla layouts only,
  full sentences, each approach stating age and time of day where they matter. Overworld broadly covered;
  dungeons only partly (Deku Tree, Dodongo's Cavern, Bottom of the Well, Forest Temple, Ice Cavern).
  Age/time/item requirements checked against `randomizer/location_access/overworld/*.cpp`.
- Option: Settings > Dual Screen > Hints > Enable Hints (`DuoHintsEnabled`, default on).
- Revealed solutions are kept in memory until a save is loaded (not saved).
- The workflow still supports `duo-release/EXPERIMENTAL` (publishes a pre-release); 0.7.1 removed the file.
- Open: Hyrule Field grotto positions are vague; remaining dungeons; whether hints should react to
  tricks/settings; persisting revealed solutions; an in-app Credits screen.

**duo-0.7.1 backgrounds (user request):** Map, Checklist and Run Stats all use the Map page's frame with the
middle blacked out (`DualScreenHUD_DrawFramePanel`), tinted red / blue (Select Item colours) / green (Equipment
colours). The Map page's off-centre slab is rebuilt centred by 9-slicing (`DualScreenHUD_DrawStoneBox`), and the
minimap is fitted into its recessed window. Quest Status keeps its own pause page.

### Phase 6: Polish and maintenance
- Performance on the Duo.
- Settings-menu toggles for tracker options.
- Keep all changes an isolated patch for easy rebasing.

### Build-chunk workflow (DECIDED with the user, 2026-11-30)
Work goes in small chunks. Each chunk ends in an APK the user installs on the Duo. Every chunk follows these steps:
1. **Plan.** Read the user's request and investigate. Post a short plan (plan mode) and wait for the user's OK.
2. **Build autonomously.** After the OK, make the recommended decisions without asking. Implement, commit,
   and push to `android-duo` without asking again before each push. GitHub Actions
   (`.github/workflows/duo-build.yml`) builds and signs the APK.
3. **Release.** Every build is its own GitHub release with patch notes compared to the previous build:
   - Bump `duo-release/VERSION` and rewrite `duo-release/NOTES.md` before pushing. The workflow creates the
     release from them, and also refreshes the rolling `latest-duo` pre-release.
   - Versioning: bug-fix/polish rounds bump the patch number (0.3.1, 0.3.2). A round that adds a new plan
     feature bumps the minor number (0.4.0). The user may name the version instead.
4. **CI failures.** Read the log, fix the problem, and push again until the build is green. Only a green
   build gets a release. Tell the user what went wrong.
5. **Report.** Give the release link, a summary of the patch notes, the decisions made on the user's behalf,
   and a test checklist for the Duo. Then wait for the user's device feedback before the next chunk.

---

## 5. Rendering and asset strategy

### Rendering approach (RECOMMENDED: prototype before committing)
- **Option 1: draw with the game's own renderer.** Loads ROM-derived assets
  directly and looks like the game. More manual work for layout and touch.
- **Option 2: native Android UI.** Easier scrolling, touch, and layout, but
  needs a pipeline to get extracted assets into it.
- Leaning toward option 1 for stylistic fidelity.

### Where assets come from (DECIDED goal: stay stylistically close to the original)
- Pull as many assets as possible from the original game data. SoH already
  reads assets from an archive the player generates from their own ROM; the
  tracker should load from that archive at runtime. **UNVERIFIED:** how SoH's
  resource system resolves texture packs for custom UI draws; confirm early.
- Candidate assets to audit: item and equipment icons, dungeon medallion and
  spiritual stone icons, dungeon and map graphics, the message font, the
  location-name banners shown on scene entry (possible text labels), and
  pause-screen backgrounds and frames.
- Overworld regions have no obvious standard icon. Decide between map
  markers, item icons, or something else after the audit.

### Readability with ROM assets and texture packs
**OUT OF SCOPE (2026-12-01): texture packs are not supported or tested. Kept
for reference only.**
Texture packs may replace art with different resolution or contrast.
- **Separate identity from information.** Game assets provide atmosphere
  (icons, frames, backgrounds, heading font). Critical state (collected,
  available, unavailable, counts) uses cues the tracker controls: check mark,
  lock/dim overlay, number badge. Do not rely on color alone.
- Put icons and text on a consistent semi-opaque dark panel so any art sits on
  a known background. Add a subtle text outline or shadow.
- Draw every icon into a fixed-size cell with a consistent scaling rule.
  Integer scaling with nearest-neighbor suits the vanilla low-res icons.
  Smoother filtering may suit HD packs (possible setting).
- Offer an "authentic font / readable font" toggle. The game's font for
  headings and short labels; a cleaner font for long check names. Test on the
  real device.
- Fallback chain: pack asset, then vanilla ROM asset, then a built-in glyph.
- Setting: "Tracker assets: match my texture pack / use vanilla." **MVP
  default: vanilla** for predictability. Pack-matching is a later opt-in,
  tested against a few popular packs.

### Distribution rule
Two asset classes stay separate:
1. ROM or texture-pack assets: loaded at runtime from the player's own files,
   never bundled.
2. The tracker's own UI elements: original art or procedural drawing,
   redistributable.

---

## 6. Hint system

**DECIDED:** add a hint system for hard checks (for example finding a specific
grotto, or using a cucco to glide across Gerudo Valley) that gives a hint and
then reveals the solution, aimed at newer players.

**RECOMMENDED tiers:**
1. Nudge: what kind of obstacle it is (needs a trick, a time of day, a
   specific item) without saying how.
2. Approach: where to look or which item to use.
3. Full solution: step by step.

Hints explain how to reach a check, never what item is in it.

**Sources and licensing (not legal advice; verify before distributing):**
- OoT Randomizer Wiki (wiki.ootrandomizer.com), including its glitchless
  Logic page: content under the GNU Free Documentation License 1.3 unless
  noted. The Logic page was last edited around March 2024 and covers the
  original OoT Randomizer, and it warns it may not apply to other projects.
- Zelda Wiki (zeldawiki.wiki): text under the GFDL. Its policy says reuse
  requires naming source and author and linking the license, and that
  different copyleft licenses are not freely mixable.
- GFDL is strong copyleft. Pasting wiki text into the app would likely pull
  those terms onto that text and may conflict with the project's license.
- **Approach: use wikis as research and write all hints in our own words.**
  Facts are not owned by a wiki; their wording is.
- Credit sources anyway: an in-app Credits screen, a README section, and an
  optional `source` field on each hint entry.
- Zelda Dungeon is a commercial site; assume its text cannot be reused.
- OoTMM wiki has strategy pages crediting trick discoverers. License not
  checked. StrategyWiki terms not checked.
- SoH's own randomizer menu may have logic-trick descriptions (UNVERIFIED).
  If so, they fall under the project's own license, which is an easier
  situation. Check the license.

**Accuracy:** SoH's randomizer is a separate implementation from the original
OoT Randomizer. Test every hint against the SoH version being built on, since
logic and behavior can differ.

---

## 7. Deferred (kept for later; do not build now)

### Entrance / grotto / room shuffle
Owner does not play with it. Revisit after the MVP, since it affects the
scene-to-area mapping and logic display.

### Big map view with per-check icons, and the map/tracker toggle
The owner scrapped the toggle for now. Design notes retained:
- A bind plus on-screen touch toggle would swap the bottom screen between map
  and tracker. Back/Select is already used for the Enhancements menu, so a
  spare button or chord would be needed.
- Reuse the game's own map-drawing logic scaled up, so vanilla map and
  compass behavior stays correct. Dungeons first (defined floors and rooms).
  Overworld map art is low resolution, so a big version may look soft.
- Per-check icons need a dataset: scene, room, floor, and position for every
  check. Derive positions from scene actor data where possible (chests,
  skulltulas, collectibles), convert world to map coordinates, and curate the
  rest by hand. This is likely the largest single piece of work.
- Avoid leaking information. Setting: show all checks, only checks in visited
  rooms, or follow vanilla map/compass rules. Default to vanilla rules.
- Staging: dungeon map, then icons for derivable checks, then overworld, then
  a curated table for the rest.

---

## 8. Credits and licensing checklist

- Credits screen in the app and a README section for all sources used.
- Do not bundle ROMs or extracted assets.
- Verify the licenses of the chosen Android port, its submodules, and upstream
  Shipwright before distributing, and comply with them.
- Hint text is original; wikis are credited as sources.

---

## 9. Verification checklist (UNVERIFIED items to resolve)

- [ ] Duo exposes its second display as a standard Android secondary display
- [ ] Duo chipset and real-world performance with SoH
- [ ] Upstream base version of the dual-screen fork
- [ ] How current linkzenic/Shipwright-Android is
- [ ] Existing randomizer tracker exposes per-check state and in-logic data
- [-] Texture pack resolution for custom UI draws (OUT of scope)
- [ ] Whether SoH's logic-trick text can be reused under its own license
- [ ] Toolchain upgrade needs for a newer base

---

## 10. Suggested first prompts for Claude Code

1. (Plan mode) "Read CLAUDE.md and PROJECT_PLAN.md. Then do the Phase 0 tasks
   in section 3 and report back. Do not change any files."
2. After choosing a base: "Get this building and running. Walk me through each
   command first, and tell me what to run on my device."
3. For Phase 2: "Find the randomizer's check tracker code. Tell me what data it
   exposes per check, and where in the code the current scene is available."
