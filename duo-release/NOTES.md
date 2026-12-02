Test build of Ship of Harkinian 9.3.1 (Android, based on linkzenic's port) for the Retroid Pocket Duo,
called **Dualkinian**. Not an official Ship of Harkinian release.

**Changes since duo-0.7.0-experimental**

The hint system is no longer experimental, and this is a normal release again.

### Hints: simpler and clearer
- **The Nudge step is gone.** Tapping a check now shows its **hint** right away: where to look and what
  you need. Tap **Show solution** to see the full step-by-step answer.
- **Rewritten in full sentences.** There are no more one-word fragments like "Hookshot." or "Child only.";
  each hint now says plainly who can get the check (child or adult), when (day or night) and what you need.
- The **general tip** for the kind of check (cows, scrubs, Gold Skulltulas, ...) now sits under the hint.
- The "EXPERIMENTAL" tag on the hint page and in Settings is gone. The option is now **Settings → Dual
  Screen → Hints → Enable Hints**.

### Cleaner bottom-screen backgrounds
- **Map page:** the red stone box that sat off to the right in the vanilla pause screen is now **centred**,
  rebuilt to fill the space, and the **minimap is fitted into its window**. The window is slightly darkened
  so the map stands out against the stone.
- **Checklist and Run Stats** now use the same clean frame as the Map page (stone border, plain title bar
  and an empty black middle). The Checklist is **blue** and Run Stats is **green**. The colours come from
  the Cosmetics Editor's Select Item and Equipment pause colours, so changing those there changes these too.
- The Checklist's counts, list and hint page, and the Run Stats list, now sit inside the frame's black
  window instead of overlapping its stone edges.
- Quest Status is unchanged.

### Known limits
- With the Full button layout on the Map page, the minimap is a bit smaller than in 0.7.0, because the
  stone box's border takes some of the space. Compact or no buttons give it more room.
- Hints have still only been lightly tested in game. Hyrule Field grotto hints describe the area loosely;
  use the Stone of Agony. Most later dungeons only have a few written hints. Master Quest gets general tips.
- Revealed solutions are not saved between sessions.

Install over the previous build; saves and settings are kept (data folder `/SOH-Duo`).
