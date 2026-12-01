# Project: Dual-Screen Randomizer Tracker for Ship of Harkinian (Android)

Goal: an Android build of Ship of Harkinian (SoH, the Ocarina of Time PC port)
that uses the second screen of the Retroid Pocket Duo as an automatic
randomizer check tracker, with an optional tiered hint system.

The full plan, decisions, and open questions are in `PROJECT_PLAN.md`.
Read it before doing any work. Keep this file short; put detail in the plan.

## Hard rules

- NEVER commit or bundle Nintendo assets or ROMs. Game assets (icons, fonts,
  textures) must be loaded at runtime from the player's own extracted archive.
- The tracker's own UI elements (check mark, lock overlay, badge, panel
  backing) must be original art or drawn procedurally, so the tracker still
  works with no extracted assets.
- Hint text must be written in our own words. Wikis such as the OoT Randomizer
  Wiki and Zelda Wiki are GFDL-licensed: use them as research only and do not
  paste their text. Credit sources in the in-app Credits screen and README.
- Do not copy text from commercial guide sites (e.g. Zelda Dungeon).

## How to make changes

- Keep our changes an isolated patch: prefer new files plus small hooks into
  existing code. Do not reformat or refactor upstream code. Small diffs make
  future rebases easy.
- Work one phase at a time, in the order given in `PROJECT_PLAN.md`.
- Start in plan mode. Propose a plan and wait for approval before editing.
- Commit after each working step with a clear message.
- Follow the "Build-chunk workflow" in `PROJECT_PLAN.md` (short plan → user OK → autonomous build and a
  versioned GitHub release with patch notes).
- Ask before: upgrading the build toolchain, changing submodule pins, or any
  large refactor.
- Do not invent APIs or file paths. Verify against the actual code, and say
  clearly when something is an assumption.

## Scope (current)

- IN: automatic checklist tracker on the bottom screen, area icon row with
  yellow in-logic counts, tiered hint system.
- OUT for now: entrance/grotto/room shuffle support, the big-map view and
  per-check map icons, the map/tracker toggle hotkey. Design notes for these
  are kept in `PROJECT_PLAN.md` under "Deferred".

## Environment

- The user is new to coding agents and terminals. Explain commands briefly
  before running them.
- Claude Code cannot test on the device. Ask the user to run builds on the
  Duo and `adb` commands and to paste the output back.
- Base (decided in Phase 0): linkzenic/Shipwright-Ports (formerly
  Shipwright-Android) tag `v9.3.1-android.2` (SoH 9.3.1), work branch
  `android-duo`. Remotes: `origin` (solarwolf07/Dualkinian, a fork of it, which
  builds the APK), `linkzenic`, `upstream` (HarbourMasters), `chilhaps` (old
  dual-screen fork).
- Toolchain, as read from the base's build files: JDK 17, AGP 8.10.1,
  Gradle 8.11.1, compileSdk 31 / targetSdk 33, NDK 26.0.10792818,
  CMake 3.31.5, Build-Tools 35.0.0. No Android SDK on the dev PC: APKs are
  built by GitHub Actions (`.github/workflows/duo-build.yml`).
