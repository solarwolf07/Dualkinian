> [!WARNING]
> **EXPERIMENTAL: work-in-progress development test build.** This is a first draft of the hint system,
> released for testing and feedback. Hints may be wrong, incomplete or badly placed on screen. Expect bugs.
> Keep a backup of your saves. For normal play, stay on **duo-0.6.1**.

Test build of Ship of Harkinian 9.3.1 (Android, based on linkzenic's port) for the Retroid Pocket Duo,
called **Dualkinian**. Not an official Ship of Harkinian release.

**Changes since duo-0.6.1**

### New (experimental): tiered hint system
- **Tap any check in the Checklist** to open its hint page. It shows the check's name, its area and
  whether it is collected, in logic or not yet in logic.
- Hints come in three steps, each behind its own button, so you only see as much as you want:
  1. **Nudge**: what kind of obstacle it is (age, time of day, a song, an item), without saying how.
  2. **Approach**: where to look or which item to use.
  3. **Solution**: step by step.
- Hints explain **how to reach** a check, **never what item is in it**.
- **216 checks have a written hint** in this build: grottos, hard-to-spot Gold Skulltulas, heart pieces,
  minigames, songs, trade quest steps, the Temple of Time, and a first batch of dungeon checks (mostly Deku
  Tree, Dodongo's Cavern, Bottom of the Well, Forest Temple and Ice Cavern, plus a few key chests in the
  later temples). These rows have a small **blue ?** at the right end.
- Checks without a written hint still open a page, with a **general tip** for that kind of check (cows,
  scrubs, Gold Skulltulas, shops, pots, crates, beehives, ...).
- Drag the hint page to scroll. The back arrow (top left) returns to the list. Revealed steps stay
  revealed until you load a save.
- New option: **Settings → Dual Screen → Hints (Experimental) → Enable Hints** (on by default). Turning it
  off hides the ? marks and stops taps from opening hints.
- All hint text is original and written for this project. Requirements were checked against SoH's own
  randomizer logic. Wikis were used for research only (credits in the README).

### Known limits of this experimental build
- **Hints have not been tested in game yet.** Some directions may be off. Hyrule Field grotto hints in
  particular describe the area only loosely; use the Stone of Agony to find hidden grottos.
- Written hints cover the normal (non-Master-Quest) layouts only; Master Quest dungeons get general tips.
- Most checks in the later dungeons don't have a written hint yet (Fire, Water, Shadow, Spirit, Jabu-Jabu,
  Gerudo Training Ground and Ganon's Castle only have a few).
- Hints don't adapt to your randomizer settings or tricks; they describe the normal way to get a check.
- Revealed steps are not saved between sessions.
- Everything from 0.6.1's known limits still applies.

Install over the previous build; saves and settings are kept (data folder `/SOH-Duo`).
