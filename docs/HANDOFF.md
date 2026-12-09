# Handoff — read this before you touch the kit

Date: 1 December 2026. Repo: `notarealgamestudio/Notareal-Game-Studio-Developer-Kit`, branch `main`.
Written from commit `21d8a6d8` ("Add handoff: Cruise 64 RDP work, ROM libraries and repo map").
Updated 1 December 2026 from `d5d713c`: `main` is now level with the tree (§1a), and §4b records the
Bmac Goes to War depth work and the four next steps for it. A later pass set the version to **1.85** in every
place that states it, gave the About tab a version line read from `ds/VERSION`, and rebuilt the page, launcher
and package on top of the Bmac and wrestling engine work (§2.3, §1d).

This page supersedes `ds/HANDOFF.md` and the state sections of
`ds/docs/HANDOFF_CRUISE64_AND_LIBRARIES.md`. Those two are still useful for history and for the Cruise 64
build notes, but their "where things stand" parts are older than this page.

---

## 0. TL;DR to paste into a fresh session

> You are working on the Notareal Game Studio Developer Kit. First read `AGENTS.md` and `docs/HANDOFF.md`.
> Then prove you are on the right tree: `git log --oneline -1` must show `d5d713c` or a descendant of it,
> and `ds/kit/nrcruise64.js` must exist. GitHub `main` now carries all of this (§1a), so a fresh clone is a
> complete kit; if `nrcruise64.js` is missing you are on an old tree and must stop and sync.
> Do not hand-write project JSON, do not set `version: 1`; the version is **1.85** and `ds/VERSION`, the About
> tab and `downloads/README.md` all say so (§2.3), and
> do not hand-edit `launcher/studio.html` or `launcher/desktop/launcher.cjs` — refresh both from a fresh bundle
> with the recipe in §4b, and check they carry the same `NR_BUILD` as `ds/dist/notareal_studio.html`.
> Commit only when asked, and say plainly what you did not verify.

---

## 1. The old-format problem (why this file exists)

The last session's complaints came from three separate things that all look like "working on an older dev kit".
Every one of them is still a live trap, so check for them explicitly.

### 1a. GitHub `main` is behind the work that exists (was the big one — resolved 1 December 2026)

> **Resolved.** `main` now holds this tree plus the later handoff and v1.85 commits (still 1516 files), including
> `ds/kit/nrcruise64.js`, `ds/kit/nrmidi.js` and the ROM library zips. A fresh clone is a complete kit.
> Prove it with `git ls-tree -r --name-only origin/main | wc -l` → `1516` and
> `git rev-list --count origin/main..HEAD` → `0`. The table and commit list below are kept as history of why
> the first sessions kept seeing an older kit.

At the time of writing:

| | Commit | Date | What it is |
|---|---|---|---|
| GitHub `origin/main` | `6fc07dc5` | 30 Nov 2026 | "Codebuff Point the skate engine at the committed ARM7 binary…" |
| This workspace (`HEAD`) | `21d8a6d8` | 1 Dec 2026 | 23 commits ahead of `origin/main`, which is a strict ancestor of it |

The 23 commits that exist here but **not** on GitHub:

- `c34fa07c` N64 wrestling AKI music, cartridge identity, readable select screen
- `f5fa248e` per-console art pass, characters drawn from their own data, Play opens a window again
- `398b4f4c` library PNG decoder fix (engine prerenders were colour noise)
- `85eb7471`, `619b6c86`, `f294be20`, `5433f155` Tony Soprano DS: headless builder, sky/ground/wall textures,
  storyboard intro, MIDI player (`kit/nrmidi.js`, `MUSC` section), written-up fixes
- `6983a62c`, `8e0eddc8` DS skater: music mix, gabagool pickups, overhead map, touch buttons
- `4b200519`, `bd4e8f70`, `31abd30d` ICW body physics; Skate3D one-shots and extruded letters; Tony skate gaps,
  mall level, skater select, ending cutscene
- `944ddcdd`, `240f57e9` N64 wrestling: jointed keyframed wrestlers, TLC, Exploding Barbed Wire, 5M+5F roster,
  story, create-a-wrestler
- `6740df00` engine audit fixes (tiled default floor, monster RPG `dfs_init` boot crash, side2d unpatched-ROM
  guard, boot-check script, knowledge entries)
- `bba80d83`, `7d8b3fc5`, `ece243a4`, `0148f3dc` Cruise 64: the engine, the RDP rewrite via libdragon `rdpq`,
  ending-screen fix, rebuilt ROM plus the engine guide and knowledge entries
- `99d1e6e7`, `606a1b1e`, `6d0fa294` ROM library zips v0.9 / v0.14 / v0.17 in `ds/library/rom_libraries/`
- `21d8a6d8` the Cruise 64 handoff

So: **pulling `main` does not give you this work; it is not on the remote.** If you are starting from a GitHub
clone, the newest files listed above are simply absent, and every answer you give about "what the kit does" will
describe the 30 November kit. That is the "older format" the owner kept hitting.

Proof before you write anything:

```bash
git fetch origin main
git log --oneline -1                    # 21d8a6d8 (or a descendant of it)
git merge-base --is-ancestor 21d8a6d8 HEAD && echo "on the right tree"
ls ds/kit/nrcruise64.js ds/kit/nrmidi.js # both must exist
git rev-list --count origin/main..HEAD  # 23 until the work is pushed
```

If `origin/main..HEAD` is 0 you are on the old tree. Do not "fix" the kit from there, do not re-create the
Cruise 64 files, and do not re-derive the project format from the example file (see §2.1).
The correct action is to get the tree that contains `bba80d83` (Cruise 64) before editing.

The earlier session hit this same class of failure and worked around it by pushing with git plumbing from a
stale checkout. Do not do that: those pushes are part of how the remote ended up behind. Fetch, confirm, then
commit normally from a checkout that actually contains the work.

### 1b. The studio project format moved to version 2

- The current generator is `newProject()` in `ds/editor/editor_plus.js` (~line 64) and it writes
  `format: 'notareal-project', version: 2`.
- **Fixed 3 December 2026.** `ds/examples/lakewood_run.json` and `ds/tools/make_example.js` used to write
  **`version: 1`** — the old shape, with no `genre`, `style`, `tileset.names` or `songs`/`sfx`/`touch` block. Both
  are version 2 now, and the example was regenerated in that shape.
- `openFile()` used to only check `p.format !== 'notareal-project'`: it never looked at `version` and there was no
  migration step, so an old file opened silently and saving wrote the old shape straight back. **There is a
  migration now** — `NRTemplates.migrate(P, lib)` in `ds/kit/nrtemplates.js` fills only what is missing (genre
  from the engine the file was made on, art style, tile names from the library sheet, the DS bottom-screen layout,
  movement numbers, songs, sounds), keeps every value already set, and returns what it filled so the studio can
  say so. It runs from `setProject()` (open, import, template) and again before export, so an old file opens as a
  current game and Save keeps the upgrade. `NRTemplates.repair()` still only fixes the old small-console skate
  fallback. Test: `ds/tests/test_project_migration.js`.

Rules that follow from this:

1. Never hand-write a project JSON and never copy `lakewood_run.json` as a starting point. Start from a project
   the current studio created (New game / Make me a game) or from `newProject()`.
2. If you must touch a project file, keep `format: 'notareal-project'` and `version: 2`, and keep the v2 blocks
   (`genre`, `style`, `tileset.names`, `songs`, `sfx`, `touch`) intact.
3. If you find a `version: 1` file in the repo, say so instead of quietly editing it. `make_example.js` and the
   example it builds are known-old and are not the format reference.

### 1c. Two different "project" files exist — they are not interchangeable

| File | Written by | Marker | Read by |
|---|---|---|---|
| `<Title>.nrproj.json` | studio **Save** (`saveFile()` in `editor.js`) | `format: 'notareal-project'`, `version: 2` | studio **Open project** |
| `Notareal_Data/projects/<name>/project.json` | desktop developer tools (`kit/nrdevtools.js`) and `project_create` | `format: 'notareal.project/1'` | `nrtools`/`nrdevtools` (`inventory_*`, `world3d_set_rules`, …) |

The studio's Open refuses `project.json` with "not a Notareal project", and the developer tools do not
understand a `.nrproj.json`. If a task touches "the project file", decide which of the two it means before
editing, and never convert one into the other by hand.

### 1d. Do not hand-edit generated copies

These are tracked in git but are build output. Editing them either does nothing (they get overwritten) or
ships an old app:

| Generated file | Built from | How |
|---|---|---|
| `ds/dist/notareal_studio.html` (gitignored) | `ds/kit/*.js` + `ds/editor/*.js` + `editor.html` | `cd ds && python3 editor/build_editor.py` |
| `launcher/studio.html` (tracked, 15.4 MB) | a copy of `ds/dist/notareal_studio.html` | `launcher/build_desktop.sh` / `build_exe.sh` copy it in |
| `launcher/desktop/launcher.cjs` (tracked, 19.3 MB) | `launcher/server.js` + its requires, with `studio.html` inlined as text | esbuild in `build_desktop.sh` |
| `downloads/NotarealStudio_Desktop_Windows.zip.part0-2` (163.9 MB in total) | the packaged Electron app | `launcher/build_desktop.sh`, then `split` |

All three were rebuilt from the current sources at the end of 1 December 2026: `launcher/studio.html` and the
copy inside `launcher/desktop/launcher.cjs` carry `NR_BUILD="2026-12-01 17:17 UTC"` and `NR_VERSION="1.85"`, and
the zip in `downloads/` is 164,137,359 bytes split into 73,400,320 / 73,400,320 / 17,336,719 (sha256
`b9657ef1…f8de2`). They were rebuilt *after* the Bmac and wrestling engine commits landed, so the shipped app
contains them. They go stale again the moment you change
`ds/kit/*.js`, `ds/editor/*.js` or `launcher/server.js`, and they are never the place to make a change. To
refresh them:

```sh
cd ds && python3 editor/build_editor.py
cd launcher && TOOLS=/tmp/ntools ELEC=/tmp/elec EVER=45.4.1 bash build_desktop.sh
cd .. && split -b 73400320 -d -a 1 dist/NotarealStudio_Desktop_Windows.zip \
    ../downloads/NotarealStudio_Desktop_Windows.zip.part
```

**3 December 2026:** the page and the desktop program were refreshed from a 21:58 build with the recipe above
(18,148,906-byte page, 22,400,017-byte program, `test_build_stamp` 11/0 — it had been 9/2). The page had been
17,584,643 bytes and had shipped without Joy's opt-in web research and the Research Lab card. The Windows zip was
not rebuilt in that session (no Electron on the machine), so `downloads/*.part*` still holds the older page.
Naming the esbuild step on its own is enough to refresh the program: it inlines `studio.html` through the
`--loader:.html=text` flag, so copying the page without it leaves the shipped program behind.

`build_desktop.sh` needs esbuild, `resedit` and `pe-library` in `$TOOLS`, and the Electron 45.4.1 win32-x64 zip
in `$ELEC`. Commit the rebuilt copies with the source change that made them necessary, not separately.

**3 December 2026 (later, Joy's capability/needs checklist):** refreshed again with the same recipe: page
18,154,841 bytes, `launcher.cjs` 22,424,021 bytes, `test_build_stamp` 11/0. The Windows zip still holds the
older page.

### 1e. Joy's capability / needs checklist

Joy can only do work whose requirements are met: the desktop program, the opt-in web switch, the local AI for
written plans, and a permission level that may ask the user first. `NRCapabilities.JOY` in
`ds/kit/nrcapabilities.js` is the single list: one row per kind of work, naming the real tools it uses. The
permission level is **read from the tool registry** (`nrtools.js`), so it is never typed twice.
`NRCapabilities.joyNeeds(env)` turns it into ready / missing rows with a plain-words reason and a fix for
`{desktop, model, web}`; `joyNeedsText(env)` is what Joy reads out; the `joy_needs` tool and the "🧭 What Joy
needs" card in the Research Lab show the same rows. A refused tool does not just fail: `NRTools.GUIDE` tells Joy
to call `joy_needs` with that tool's id, which returns `joyMissingText` for exactly that work (the missing
program, switch, AI or permission, and how to get it), and the dock logs the same line after a failed step.
`joyMissingText` also says when the work is ready, so a bad argument is not blamed on a missing need.

Joy's research reads an HTML page in the desktop program's own browser, not just with an HTTP fetch: `launcher/desktop/webbrowser.js` loads it in a hidden Electron window and returns the rendered HTML, so a site whose text JavaScript builds still reads. Only the same host may be followed and private/loopback addresses are refused there; `launcher/web.js` still checks the address first and keeps its plain fetcher as the fallback (and as the whole path for a command-line run). `/api/web/status` carries `browser: true/false`. The Electron window could not be run in this session, so the package (`main.js` + `webbrowser.js`, both added to `build_desktop.sh`) is source-checked only and the Windows zip was not rebuilt. In `env`, `true` means there, `false` means known to be
missing, and `null` means not checked here — never turn an unknown into a guess.

When a new tool needs the desktop, the web switch or a permission level, add it to the row it belongs to (or
add a row). `ds/tests/test_joy_needs.js` fails when a row names a tool that does not exist, and when any
`network`, `release` or `destructive` tool is not on the checklist. A new kind of need goes in
`NRCapabilities.JOY_NEEDS` first, with its label, why and fix.

---

## 2. Formats you must match

### 2.1 Studio project (`notareal-project` v2)

Top-level keys the current studio writes and expects: `format`, `version` (2), `console`, `preset`, `genre`,
`style`, `meta` (title/author/tagline/lives/physics/songs), `tileset` (`image`, `cols`, `names`),
`background`, `sprites`, `levels`, `songs`, `sfx`, `touch`. Engine-specific blocks are added by templates:
`arcade`, `world`, `fight`, `puzzle`, `race`, `sigil`, `bracelet`, `godsim`, `coloring`, `level3d`, `berea`,
`coloring.notebook`, etc.

There is no schema file. The authoritative writer is `newProject()` plus `NRTemplates.apply()`, and the
authoritative reader is `setProject()` → `renderAll()`.

### 2.2 Engine data block (`NRGDATA1`)

Built by `ds/kit/nrkit.js` and patched into a prebuilt engine ROM:

```text
offset 0   "NRGDATA1"            8-byte magic
offset 8   capacity (uint32 LE)   the engine's data window in a ROM slot, 65536 for Cruise 64
offset 12  used length (uint32 LE)  `nrkit` writes the size it built
offset 16  section count (uint32 LE)
offset 20  section table, 12 bytes per entry:
             4-char id, payload offset (uint32 LE), payload length (uint32 LE)
```

Payloads live at their offsets, 16-byte aligned. Section ids are 4 characters and each payload carries its own
version byte where relevant: `CR64`/`CRST` (Cruise 64, `C.VERSION = 1` in `kit/nrcruise64.js`), `WR64` (N64
wrestling), `MUSC` (DS MIDI songs), `ASET`, `W3DW`, `PZCF`, `ARCF`, `SKPK`, etc. Other markers: SNES builds use
`NRGSNES1` (`NRSnes.build`/`patch`) and the monster RPG uses `NRMNDATA`.

**The ROM patch trap:** the string `NRGDATA1` also appears once in engine code with capacity 0. Patch the copy
whose capacity field is 65536, never the literal in the code. Overwriting that one crashes the game. Full
detail: `ds/docs/CRUISE64_ENGINE_GUIDE.md` and `ds/docs/N64_CRUISE64.md`.

### 2.3 Version numbering

The current label is **1.85**, and these all carry it. Bump them together, in the same change:

- `ds/VERSION` — `1.85`. `build_editor.py` reads this file and emits `NR_VERSION`, and the studio's About tab
  shows it beside the build stamp, so the app states its own version and cannot drift from `ds/VERSION`.
- `downloads/README.md` — the v1.85 Windows package, and `downloads/*.part0-2` are that package.
- `ds/docs/STATUS_AND_REMAINING.md` — a `## v1.85` entry at the top of the file.
- `ds/STATUS_AND_REMAINING.md` — the short parallel copy needs the same entry; it was left at v1.84 once already.
- `ds/launcher/HOW_TO_USE_DESKTOP.txt` — ships inside the package as `HOW_TO_USE.txt`; its header said v1.0 until
  v1.85.

It is easy to read this wrong, so know the traps:

- **The file is newest-first at the top, not the bottom.** Recent entries run v1.85 down to v1.58 from line 1,
  but below them sits an older append-ordered run (v1.33, v1.21-v1.30, v1.34-v1.40) that is not sorted. The last
  heading in the file is *not* the newest. Earlier handoffs — including the previous revision of this one — read
  the bottom and claimed v1.59, which was simply wrong. Read the top.
- **`ds/VERSION` is not maintained per build.** It sat at `1.30`, the "first public version" entry from 24 Nov,
  until v1.85 finally set it. A long stretch of entries above 1.30 shipped while it still said 1.30.
- **Commit titles carry stale labels too.** The last release commit (`acf17a17`) is titled v1.32, so a version
  in a commit subject is not evidence either. Trust the top of `STATUS_AND_REMAINING.md` plus `git log`.
- **A new feature batch needs its own entry.** The Cruise 64, TLC wrestling, skate MIDI, ROM-library and engine
  audit work all landed with no STATUS entry at all before v1.85, which is how the numbers and the tree drifted
  apart. If the work is in the tree, it belongs in an entry.
- **Numbers are duplicated in the long status file.** Two different entries are both headed v1.59 (the assistant
  and tools work, and 3D platformers), and the bottom block jumps around (v1.35, then v1.76-v1.84). Do not
  renumber history; a heading is a label someone chose. Trust `ds/VERSION`, the About tab and `git log` for state.

---

## 3. Standing rules (from `AGENTS.md` — they stay in force)

- **No-code is the completion test.** Could someone who does not know code turn this game into a different
  game using only what is on screen? Every element needs a control, a live preview and persistence. A feature
  that still needs a `.js`/`.json`/`.c`/`.h` edit is not finished.
- **Keep going on customisation.** Tools, presets and content per engine, engine by engine, without waiting to
  be asked for each piece. Research Lab data becomes presets the engines can consume (`ds/kit/nrrecipes.js`).
- **Be honest about verification.** The owner has been burned by false "tested" claims. Say what ran and what
  did not. Emulator numbers are labelled emulator numbers; no hardware speed claims without measurement.
- **Console engines are C and their ROMs are prebuilt.** This machine has no BlocksDS / ARM toolchain, so
  engine-code changes cannot be rebuilt into working `.nds`/`.gb` here. Data-only changes (sections the engine
  already reads) can ship. Always say which kind a change is.
- **Keep the editor bundle complete.** Every browser-safe module in `ds/kit/` must be listed in
  `ds/editor/build_editor.py`; `ds/tests/test_kit.js` guards this. Node-only modules stay out: `nremu.js`,
  `nrscan.js`, `nrselflearn.js`, `nrworkspace.js`.
- **Commit only when asked.** Report checks that were run, and just as plainly anything that was not.
- Every ROM starts with the NOTAREAL logo, ships with source, and is dissected into editable options with a
  complete story. Record every fix in `ds/kit/nrknowledge.js` (`F(...)`) and in docs.

---

## 4. What is in this tree now

- **Cruise 64** (`ds/engine/cruise64/`): true-3D N64 arcade racer, 8 stages, 12 cars, 8 racers, traffic,
  story, EEPROM save. Renderer now draws through libdragon `rdpq` (`source/rdp_backend.h`); the old software
  path stays behind the `CR_RDP` flag for host tests. Engine guide: `ds/docs/CRUISE64_ENGINE_GUIDE.md`;
  data format: `ds/docs/N64_CRUISE64.md`; data model: `ds/kit/nrcruise64.js`.
- **N64 wrestling** (`ds/engine/wrestling64/`): jointed keyframed wrestlers, TLC, Exploding Barbed Wire,
  5M+5F roster, men's/women's story, unlocks, create-a-wrestler, AKI music and cartridge identity.
- **Tony Soprano DS skate** (`ds/engine/skate3d/`): storyboard intro, per-level dressing, MIDI player
  (`kit/nrmidi.js`, `MUSC`), overhead map, touch buttons, audio mix fixes.
- **ICW DS wrestling** (`ds/engine/wrestling/` + `ds/icw_source/`): body physics, action intro.
- **ROM libraries** `ds/library/rom_libraries/`: v0.9 (19 Nov), v0.14 (newest full, 767 ROM-source files),
  v0.17 (incremental, dev kit v1.5, needs v0.14 for ROM sources). Unzipped by nobody; nothing in the app reads
  them yet. `README.md` inside that folder explains the contents.
- Last release on disk (`downloads/`): `v1.85` Windows package, checked in as `downloads/*.part*`. It was rebuilt
  at 17:17 UTC on 1 December 2026 **after** §4b, the wrestling engine commits and the AI work below, so its
  inlined page carries `NR_BUILD="2026-12-01 17:17 UTC"`, `NR_VERSION="1.85"` and that work; the parts are
  164,137,359 bytes (73,400,320 / 73,400,320 / 17,336,719, sha256 `b9657ef1…f8de2`). The tree's
  `ds/launcher/studio.html` and the copy inside `ds/launcher/desktop/launcher.cjs` are the same 17:02 build.
  `launcher/build_desktop.sh` regenerates all three; it needs esbuild, `resedit` and `pe-library` in `$TOOLS` and
  the Electron 45.4.1 win32-x64 zip in `$ELEC` under `/tmp`.
- **Cruise 64 is a real game type now.** `editor/editor_cruise.js` adds the Racing tab (🏎 Cruise 64): title and
  difficulty, cars (style, speed, handling, weight, nitro, unlock, four 5-bit paints), stages (theme, time of day,
  weather, traffic, rival, start/checkpoint times, width, intro and outro) and every road piece, with an Export
  button that patches `engine/cruise64/nr_cruise64.z64` and runs `NRVerify`. `build_editor.py` embeds that ROM as
  `ROMS.n64_cruise64`, `editor.js` registers the tab and routes N64 projects that hold `P.race.n64` to
  `exportCruise64Rom`, and `kit/nrcapabilities.js` has a `cruise` row. The AI reaches the same data through
  `cruise_content`, `cruise_set` and `cruise_build`, then `export_rom`. There is still **no Cruise template**, so a
  project starts from the engine defaults. Nothing here was booted in an emulator.

---

### 4b. The Bmac Goes to War depth work (1 December 2026, commit `d5d713c`)

The military shooter preset (`bmac_goes_to_war` in `ds/kit/nrtemplates.js`) gained three layers of depth, all
authored from the studio rather than from code:

- **Armour abilities** — eight (`none, sprint, camo, jet, lock, bubble, decoy, evade`) in `A.ABILITIES`
  (`ds/kit/nrarcade.js`), bound to `Q`. `cfg.abilityPower` sets the duration and `A.ability(id)` returns `null`
  for an unknown id, so bad project data is inert instead of crashing. Armour lock and drop shield use their own
  hit pools (`s.bubble`, `s.bubbleT`) rather than one shared frame counter.
- **Killstreaks** — a Black Ops ladder (`uav, care, sentry, napalm, chopper, dogs`) in `A.STREAKS`, bound to
  `R` once `cfg.killstreaks` is 1 and the streak's cost is met. `cfg.streakEase` scales the ladder, and the
  strike table in the panel is editable row by row.
- **Perks** — six passives (`lightweight, scavenger, hardline, flak, second, marathon`) in `A.PERKS`, three
  slots max, stored in `cfg.perks`, validated by `A.perk(id)`. Lightweight is x1.25 speed; Scavenger refills the
  magazine per kill; Hardline takes one off the streak cost; Flak cuts blast damage; Second Chance revives at
  40 hp; Marathon cuts the ability cooldown by 40%. Camo also lowers enemy `spot` and `acc`.
- **Weapons and melee** — nine guns (four new: `ak, dmr, lmg, magnum`) and four melee moves: throw (`Z+X`),
  knee launcher (`Up+X`), low kick (`Down+Z`) and the original. A juggle bonus (x1.6) pays while the enemy is
  airborne; `cfg.melee` is merged per move, so a partial override keeps reach and frames.

Where it lives:

| Thing | Where |
|---|---|
| Engine rules, tables, HUD | `ds/kit/nrarcade.js` — `A.ABILITIES`, `A.STREAKS`, `A.PERKS`, `A.MELEE`, `A.WEAPONS`, `milHud()`, `activate()`, `useStreak()`, `award()`, `hurt()` |
| On-screen panel | `ds/editor/editor_templates.js` — `militaryTools(A)`, rendered for any preset whose `A.mode === 'military'` |
| Preset data | `ds/kit/nrtemplates.js` — bmac `cfg` (ability, abilityPower, killstreaks, streakEase, perks, streakList) and its mission/zombie step cfgs |
| Tests | `ds/tests/test_bmac.js` — abilities, streaks, melee/juggle, perks, weapon count |

**What this did not reach: the DS cartridge.** These are engine rules in JS, and the DS arcade ROM is prebuilt C
with no notion of abilities, streaks or perks (§3). The layers ship in the studio page, the browser preview and
the desktop package only. Do not tell the owner the `.nds` gained them.

**How to verify:**

```bash
cd ds/tools && node ../tests/test_bmac.js     # 19 pass, 0 fail
```

**How to refresh the packaged page** (both must carry the same stamp as `ds/dist/notareal_studio.html`):

```bash
cp ds/dist/notareal_studio.html ds/launcher/studio.html
cd ds/launcher && esbuild server.js --bundle --platform=node --target=node22 \
  --loader:.html=text --external:../kit/vendor/facefinder --outfile=desktop/launcher.cjs
```

`server.js` inlines the page at build time (`require('./studio.html')` with `--loader:.html=text`), so copying
the page alone does **not** reach the desktop package — `desktop/launcher.cjs` is what ships. On 1 December 2026
the packaged page had been 86 minutes stale and shipped without the panel at all, which is exactly this trap.

**Not verified anywhere:** the editor panel itself was never opened in a browser. The checks above prove the
engine, the tests and that the rebuilt bundle serves the current page over HTTP; they do not prove the panel's
layout on screen.

**The four next steps for this game, in value order** (direction agreed with the owner, none started):

1. **~~A mission/encounter editor.~~ Done 9 December 2026 (`cfg.missions`, the Arcade tab's Campaign missions
   panel, `A.missionList`; `test_arcade` 17/0).** The N64 C engine still keeps its four compiled missions, so the
   cartridge does not take the edits yet.
2. **A "test my game" button** that runs `A.militaryBot` across seeds with the current loadout and reports win
   rate and where fights stall, so a non-coder can prove their edits are still finishable.
3. **An export-coverage badge** per console: which cfg keys the DS C engine actually reads, so nobody ships a
   cartridge that silently ignores the loadout.
4. **A build-stamp guard**: fail when `ds/launcher/studio.html` or `launcher.cjs` disagrees with
   `ds/dist/notareal_studio.html`.

---

## 4c. Bmac Goes to War: operators, Halo arsenal, Tekken melee (5 December 2026)

The owner's complaint, verbatim: *"all the characters look like Minecraft people ... visually it's supposed to look like
Call of Duty, it's supposed to have the weapons similar to Halo, and it's supposed to have the fighting moves of Tekken
in hand-to-hand combat when you don't have a weapon equipped."* It was fixed on both sides of the project.

**The studio game** (what the page and desktop window actually run) — `ds/kit/nrarcade.js`:

- Soldiers are no longer flat rectangles. `drawFigure()` builds a jointed, tapered operator in the 3D path: hips and
  belt, V-shaped chest under a plate carrier with pouches and sling, rounded pauldrons, upper arm/elbow/forearm/glove,
  thigh/knee-pad/shin/boot, neck, shaped jaw and cheekbones, helmet with brim, rails, ear pads and a goggle strip, a
  pack, contact shadow, walk/aim/crouch/down poses and a per-weapon model in the hands. Rifleman, heavy, hooded
  marksman, guard, boss (beret + long coat) and zombie all have distinct silhouettes; distance LOD past 15 m.
- The look is modern-warfare: hazy sky, warm dust fog, dry olive ground, low sun, muzzle flash with a light pool,
  tracers, brass, impact dust and blood, and a CoD HUD (compass with objective marker and UAV blips, objective/area
  top-left, score and kill feed top-right, segmented health/shield bottom-left, ammo block with reload or heat bar
  bottom-right, hit marker, scope overlay, vignette, red damage edges).
- Arsenal is Halo-style with real behaviour, not labels: MA5B (60-round mag), BR55 (3-round burst), M6D, M90
  (8 pellets), SRS99 (scope), M41 SPNKR (flying rocket + splash), M7 SMG, Needler (homing needles, supercombine),
  Plasma Rifle (blue bolts, splash, overheat lockout), Energy Sword (melee only, lunge). Each has its own first-person
  view model and third-person model.
- Melee is a Tekken-style book: fourteen moves, a ten-hit string, two launchers, air juggles with damage scaling,
  suplex, leg sweep, low kick, parry, a live "N HIT COMBO" + move name and a move list overlay (hold **H**).
- All of it is editable on screen in `ds/editor/editor_templates.js` → `militaryTools()`: the arsenal table (damage,
  rate, mag, reserve, spread, pellets, burst, splash, homing, overheat, supercombine, cost + reset), the move table
  (arc, stun, launch), combo rules, scoring and resets. The bmac preset in `ds/kit/nrtemplates.js` carries the new cfgs
  and now ships its cast in olive/coyote/black operator kit instead of colour-coded greens, purples and blue jeans.

**The N64 game** — `ds/engine/bmac64/source/`: same three fixes in C (`tbox()` and `tprism()` tapered primitives in
`bm_gfx.h`, `draw_person()` operator, `draw_gun()` per-weapon models, projectile/burst/heat/scope code in `bmac.c`, the
Halo arsenal and Tekken move table in `bm_data.h`, CoD HUD and palettes). Verified on the PC host: compiles with no new
warnings and the bot clears all four missions (frame 1446 / 3022 / 1958 / 7758, 2810 / 2990 / 3340 / 5000 points).
**The committed `nr_bmac64.z64` was not rebuilt** — there is no libdragon or ARM toolchain here — so none of that is in
a playable ROM yet. Rebuild it on a machine with libdragon before judging it in the emulator.

**How to verify now:**

```bash
cd ds/tools && node ../tests/test_bmac.js    # 29 pass, 0 fail (9 new: burst, splash, homing/supercombine, overheat,
                                             # sword lunge, ten-hit string, launcher -> juggle, parry/sweep, panel data)
cd ds/tools && node ../tests/test_kit.js     # 49 passed
gcc -O1 -Wall -Wno-unused-function -Wno-unused-variable -Wno-misleading-indentation -o /tmp/bmhost \
  ds/engine/bmac64/source/host.c -lm && for m in 0 1 2 3; do BM_START=$m BM_GOD=1 BM_BOT=1 BM_STOPCLEAR=1 /tmp/bmhost 9000 | tail -1; done
```

The packaged page and desktop bundle were refreshed the §4b way and both carry the same `NR_BUILD` as
`ds/dist/notareal_studio.html`; `esbuild` was installed to `~/ntools` for that build (it is not a repo dependency).

---

## 5. Red or unverified right now — do not assume green

Checks run on this tree on 1 Dec 2026, from `ds/tools` after `npm ci`:

| Command | Result |
|---|---|
| `node ../tests/test_bmac.js` | 19 pass, 0 fail — abilities, streaks, melee/juggle, perks (§4b) |
| packaged launcher serves the page | started `node desktop/launcher.cjs`, HTTP 200, served the 16:35 page. The page and package were rebuilt again at 16:49 (version line + §4b); that later build was checked by reading `NR_BUILD`/`NR_VERSION` out of it, **not** by serving it again |
| `node ../tests/test_kit.js` | 49 pass, 0 fail (was 48/1: `nrcruise64.js` and `nrmidi.js` were missing from the bundle list; fixed and rebuilt) |
| `node ../tests/test_capabilities.js` | 27 pass, 0 fail |
| `node ../tests/test_fixes.js` | 25 pass, 0 fail |
| `node ../tests/test_enginekit.js` | 355 pass, 0 fail |
| `node ../tests/test_tools.js` | 46 pass, 0 fail |
| `node ../tests/test_project_bridge.js` | 44 pass, 0 fail |

The `test_kit.js` failure was the §3 bundling rule catching two new modules: `nrcruise64.js` and `nrmidi.js`
are browser-safe (no `require('fs')`, no node-only imports) but had never been added to the module tuple in
`ds/editor/build_editor.py`. Both are now listed (`nrmidi.js` after `nrmusic.js`, `nrcruise64.js` after
`nrwrestling64.js`), the bundle is rebuilt, and the page carries `NRCruise64` and `NRMidi` once each. If you
add another browser-safe `ds/kit/` module, add it there in the same change or this check goes red again.

Other things that are not verified, in the owner's own terms:

- No real hardware: RG DS Plus speed and behaviour, power-cycle save persistence, the "erase save" option, and
  sound by ear are all unmeasured. Cruise 64 is roughly 12 fps **in the emulator** after the RDP rewrite
  (about 4 fps before); no hardware number exists.
- ~~Convenience Store 64 red band at the bottom of the screen~~ — fixed 2 Dec 2026 by switching to the
  32-bit display: `engine/fbtest` mode 6 (32BPP) displayed correctly while the 16-bit modes did not, so each
  game converts its own 16-bit colour buffer to a 32-bit surface (`n64/nr_present32.h`; the store build can
  blit it with the RDP). Joy: `n64-16bit-display-misdecode`, `n64-cpu-framebuffer-flush`. Not re-observed in
  the emulator: the WebAssembly cores decode 16-bit correctly.
- DS games reported with no floor tiles (separate from the audit fix in `6740df00`).
- Cruise 64 has no editor tab in the kit yet, the car models are boxy, and the adaptive-quality thresholds are
  untuned on hardware.
- The owner is testing the Cruise 64 ROM on the device. Wait for his report before changing performance
  settings; if it is slow, the first levers are the `DRAWSEG` start in `start_race` (`main.c`) and traffic
  count.

---

## 6. Build and test

Host tests need `pngjs`; run them from `ds/tools` so it resolves:

```bash
cd ds/tools && npm ci
node ../tests/test_kit.js
node ../tests/test_capabilities.js
node ../tests/test_fixes.js
node ../tests/test_tools.js
node ../tests/test_enginekit.js
```

Editor bundle:

```bash
cd ds && python3 editor/build_editor.py    # -> ds/dist/notareal_studio.html
```

Cruise 64 (needs libdragon at `/opt/libdragon`; not installed on every machine):

```bash
export N64_INST=/opt/libdragon PATH=/opt/libdragon/bin:$PATH
cd ds/engine/cruise64 && touch source/main.c && make   # the Makefile has no header dependencies
gcc -O1 -Ids/engine/cruise64/source -o t ds/tests/test_cruise64.c -lm && ./t
node ds/tests/test_cruise64.js
```

Emulator runner: `ds/tools/n64run.py` (parallel-n64 core, angrylion RDP). Read game state from the ELF as
documented in the Cruise 64 guide (mode at offset 0, stage at 16, frame at 28). Button taps are flaky: loop
until the mode variable matches instead of trusting a fixed number of presses.

CI (`.github/workflows/devkit.yml`) runs the kit suites plus the DS build, DeSmuME and Windows package jobs.

---

## 7. What to work on next

1. **Keep the bundle complete:** `nrcruise64.js` and `nrmidi.js` are listed and the page is rebuilt, so
   `test_kit.js` is 49/0. Add any new browser-safe `ds/kit/` module to `build_editor.py` in the same change.
2. **~~Get the tree onto GitHub~~ — done 1 December 2026:** `main` descends from `d5d713c` and now also carries
   the handoff and v1.85 commits (§1a). Push your own work to `main` when the owner asks, so the next agent starts
   level — and if someone else pushed first, rebase and rebuild the bundles rather than force anything. The four next steps
   for the Bmac shooter are in §4b — treat them as part of the always-on customisation workstream.
3. **Customisation, engine by engine** (the always-on workstream): the Cruise 64 tab edits cars, stages (with
   per-stage rules) and **named track pieces** — length/curve/hill, the seven flags as boxes, left/right scenery
   pickers and a plain-language piece line — plus weather, rivals picked by car name, and story. The Wrestling 64
   tab now does the same for its wrestlers: shirt, trunk style, face, build and weight class picked by the name of
   the cartridge's own art, both colour bands snapping to its 32-colour tables, every one of the fifteen roster
   slots editable in the tab (add / take out), and the match type, arena, clock and four rule bits packed into the
   ROM header beside them. The story and Create-a-Match editors stay studio / Windows-only: the .z64's story text
   and stipulation names are compiled into its C source, which this machine cannot rebuild. Still to do here: the
   skate engines.
4. **DS floor tiles bug** (the Convenience Store 64 red band is done — see §5).
5. **Then** the bigger plan already recorded in `docs/FOUR_GAME_HANDOFFS.md` (Berea maps, Overwatch campaign,
   DS 3D town for Bracelets).

Do not start a second pass over finished work. If something looks like polish and was not asked for, offer it
in a list; do not build it.

---

## 8. Where things are

- `AGENTS.md`, `README.md` — rules and the public description. Read both.
- `ds/` — the whole dev kit.
- `ds/kit/` — JS data models, validators, ROM writers; `nrknowledge.js` is the fix/knowledge database the
  assistant reads.
- `ds/engine/<name>/` — one folder per engine with `Makefile`, `source/`, usually `data/` and the built ROM.
- `ds/editor/` — studio source modules; `build_editor.py` is the bundle list.
- `ds/tests/` — host tests (`test_*.js`), emulator end-to-end tests (`*_e2e.py`), C harnesses.
- `ds/docs/` — engine docs: `ENGINES.md`, `ENGINE_INVENTORY.md`, `CRUISE64_ENGINE_GUIDE.md`,
  `N64_CRUISE64.md`, `N64_WRESTLING.md`, `AI_KNOWLEDGE.md`, `TONY_SOPRANO_SKATER_FIXES.md`, `EMULATORS.md`.
- `ds/library/` — scanned data, sprites, songs, `rom_libraries/`.
- `docs/` — project-wide docs (`AI_DEVELOPER.md`, `ENGINE_RULES.md`, `GAME_IDENTITY.md`, `EMULATORS.md`,
  `FOUR_GAME_HANDOFFS.md`).
- `mini/`, `n64/`, `psx/`, `snes/`, `tools/` — shared toolchains, boot logo, per-console engines and scanners.
  See `ds/docs/HANDOFF_CRUISE64_AND_LIBRARIES.md` §5 for the detailed map; it is accurate for these folders.

---

## 9. Checklist before you save or push anything

- [ ] `git fetch origin main` and confirm `HEAD` contains `d5d713c` (§1a). If not, stop.
- [ ] `git status` — you are not carrying someone else's uncommitted files.
- [ ] You did not hand-edit `launcher/studio.html`, `launcher/desktop/launcher.cjs`, `downloads/*.part*` or
      `ds/dist/*` (§1d). You should still *refresh* the first two from a fresh build (§4b) — never by hand — and
      both must report the same `NR_BUILD` as `ds/dist/notareal_studio.html`.
- [ ] Any project JSON you touched is `notareal-project` **version 2** (§1b), or it is a deliberate
      `project.json` dev-tool edit (§1c).
- [ ] Any `NRGDATA1` patch used the 65536-capacity copy (§2.2).
- [ ] New browser-safe `ds/kit/` modules are in `build_editor.py` (§3) and `test_kit.js` passes.
- [ ] You can name every check you ran, and every check you did not. Do not upgrade "it compiled" to "it works".

### 4d. Bmac Goes to War — hands, weapon feel and battlefield detail (6 Dec 2026)

Follow-up to §4c, after the owner asked for a true Call of Duty / Halo / Tekken fusion. In `ds/kit/nrarcade.js`
(and mirrored in `ds/engine/bmac64/source`):

- first-person **gloved fists** for the unarmed game, one pose per strike in `A.MELEE` (jab, straight, hook, elbow,
  uppercut, suplex, low kick, roundhouse/sweep boot, juggle, finisher), plus a guard stance;
- **impact stop**, sparks, rising damage numbers and combo damage on a landed blow; launched bodies now rise on a
  real arc and flail instead of standing on the ground;
- **weapon feel**: view-model recoil, reload dip with a falling magazine, muzzle smoke, on-gun MA5B ammo counter,
  distinct BR55 / needler / plasma / sword silhouettes; enemies' rifles kick and smoke too;
- **battlefield dressing**: craters, sandbags, drums, crates, rubble, a blinking antenna, horizon smoke and a
  patrolling transport;
- new editable knobs `animSpeed`, `viewRecoil`, `hitStop` in Arcade → military → *Game feel* (presets too).

Checks: `test_bmac` 31 pass / 0 fail, `test_kit` 49/0, `test_skate_pro` 24/0; studio page and desktop bundle
rebuilt from the same sources; frames rendered in the cloud browser and inspected (unarmed guard, jab, airborne
uppercut, MA5B firing, sword). The N64 `.z64` was **not** rebuilt here (no libdragon/ARM toolchain); the C host
build clears all four missions with the bot.

### 4e. Bmac Goes to War — no HUD button legend, a start menu, and a real fighting-game move book (6 Dec 2026)

The owner asked for two things: no list of what the buttons do on the play screen unless it is a tab on the start
menu, and hand-to-hand laid out like Tekken. In `ds/kit/nrarcade.js`:

- the unarmed legend (`Z JAB  X KICK  C BLOCK  Z+X SUPLEX`) and the hold-H overlay are **gone** from the HUD;
- **start menu** with tabs — MISSION / CONTROLS / MOVE LIST — shown on the mission card before the fight and
  reopened with Enter (or Esc) during it; arrows switch tabs, Z (or Enter) starts, Enter resumes;
- **four limbs, Tekken style**: `1` left punch (Z), `2` right punch (X), `3` left kick (C), `4` right kick (V),
  with `f` (forward, Up), `d` (crouch, Ctrl) and `b` (back/guard, Down) prefixes; guard by holding back;
  `1+2` suplex, `b+1+3` parry; air combo on any plain button against a launched man;
- every row of `A.MELEE` carries the `cmd` the engine reads and the `limb` the string expects, so the move list
  the player reads is the input map itself (edit a row's Command in the Arcade tab and the strike moves);
- the move list tab prints CMD / MOVE / DMG / LV in two panels, the ten-hit string as `1,2,1,2,3,4,3,4,2,1+2`, and
  a hit-level key (h/m/l/t);
- the campaign bot walks the string with the limb its next blow asks for, so the unarmed opening still plays itself
  to a win in the tests.

Checks: `test_bmac` 32 pass / 0 fail (the string test presses limbs, a new test proves the command book is unique
and the start menu opens and switches tabs), `test_kit` 49/0, `test_skate_pro` 24/0; studio page and desktop bundle
rebuilt; frames rendered in the cloud browser and inspected (HUD without the legend, all three menu tabs). The N64 C
engine was **not** changed: its pad has two attack buttons, so it keeps its own two-button book and pause-screen
controls, and its `.z64` still cannot be rebuilt here.

**Pad prompts (same day).** The owner pointed out that a PlayStation pad has no Z, X or Ctrl keys, so the controls tab
was showing labels that do not exist on the device. `A.padMap(pad, keys)` in `ds/kit/nrarcade.js` turns a standard pad
into the *same keys object* a keyboard fills — Square 1, Triangle 2, Cross 3, Circle 4 (the Tekken default), L1 strafe,
R1 crouch (the d modifier), L2 aim, R2 fire, L3 jump, R3 armour ability, Create killstreak, Options the start menu,
D-pad/left stick the directions — so the studio preview, `A.play`, the exported PC page (`nrpc.js`) and the desktop
build all get the controller from one place (`A.pollPad` is called at the top of the military `step`). `A.device`
remembers the last device used and the start menu, its footer and the ammo/pickup prompts print SQUARE / TRIANGLE /
CROSS / CIRCLE / OPTIONS / D-PAD when a pad was the last thing touched (keyboard labels come back on a key press).

### 4f. Bmac Goes to War — both versions on the same move book, and the security-company story (6 Dec 2026)

The owner asked that **both versions** play like the Call of Duty / Halo / Tekken mixture with the original
security-company storyline. The studio engine (`ds/kit/nrarcade.js`, the browser and desktop build) already played
that way, so this pass brought the N64 C engine (`ds/engine/bmac64/source/`) onto the same book and put the story in
both.

**N64 engine (`bm_data.h`, `bmac.c`, `host.c`).**

- `MELEE[]` is now the studio's move book row for row: `cmd`, `limb` and hit level on every row, with the jab /
  straight / hook / uppercut / elbow / left kick / knee / knee launcher / low kick / roundhouse / leg sweep / suplex /
  parry / 10-hit finisher list. The strike is chosen by the command string the table carries (`cmd_move()`), so a
  data edit moves the input, the same way editing the row in the Arcade tab does in the studio.
- **Four limbs on the pad:** Z = 1, A = 2, C-left = 3, C-right = 4; C-up = f, C-down = d while unarmed; holding back
  (stick down) guards (the Tekken guard); Z+A is the suplex, back + Z + C-left the parry; any limb on an airborne
  enemy juggles. Armed, the pad is the shooter it was (Z fire, A butt, C-left/right strafe, C-down guard/scope,
  C-up swap, B reload, R grenade, L sprint).
- **Start menu with tabs:** Start opens MISSION / CONTROLS / MOVE LIST over the frozen fight (D-pad or stick
  left/right switches tabs, Start resumes, A quits). The title screen gained a MOVE LIST entry, and the pause screen's
  old duplicate key list is gone — the controls live in the start-menu tab, never on the HUD.
- **Story:** the prologue opens on Bmac's job — convoy for a private security company — and Kane sells **the
  company's** routes. The studio start menu's MISSION tab prints the same three lines from `A.STORY`, so both versions
  tell one story.

**Studio engine (`nrarcade.js`, `tests/test_bmac.js`).** `A.STORY` added and drawn on the enter-menu MISSION tab under
the mission brief; the test file gained a parity test that parses `bm_data.h` and checks every command/limb pair, the
ten-hit string order through the C table's own `next` fields, and both story strings. A coordinate capture of the
menu frame put every line inside 320x240 (story at y 150-169, footer hint 184); the frame was not viewed.

Checks: `test_bmac` 34/0, `test_kit` 49/0, `test_skate_pro` 24/0, `test_playmenu` 10/0; `gcc -O1 -Wall` on the host
build with no new warnings; a scripted C harness presses `1,2,1,2,3,4,3,4,2,1+2` and gets JAB, STRAIGHT, HOOK, ELBOW,
KNEE, ROUNDHOUSE, LOW KICK, LEG SWEEP, UPPERCUT, 10-HIT FINISHER (and f+2/d+4/b+1+3 give UPPERCUT/LEG SWEEP/PARRY);
the host bot clears all four missions (frames 1446 / 3022 / 1958 / 7766). Studio page and desktop bundle rebuilt from
the same sources.

**Not done:** the N64 `.z64` was **not** rebuilt (no libdragon/ARM toolchain here), so the checked-in ROM still runs the
old two-button game; the new pad map and start menu exist in source only until `make -B N64_INST=/opt/libdragon` runs
on a machine with libdragon. The N64 screens were not seen on an emulator.

---

## Career for Bmac Goes to War (7 December 2026)

Both builds now have a career: saved progress, a mission select with unlocks, and a medal per mission.

- **Studio (`ds/kit/nrarcade.js`).** `A.careerBlank/Fix/Load/Store/Medal/Unlocked/Record/Start` keep cleared missions,
  two-bit medals (bronze/silver/gold) and best scores in `localStorage` under `nrarcade.career.<careerKey or title>`
  (memory when there is no storage, which keeps the headless tests and the PC build working). `careerMode` opens a
  campaign run on a full-screen mission select before the briefing, with the cursor on the first uncleared mission;
  a `single` mission goes straight in. The start menu gains a CAREER tab (up/down chooses, fire starts an unlocked
  mission), and the clear overlay prints the medal and best. `medalSilver` / `medalGold` are the score bars.
- **Editor (`ds/editor/editor_templates.js`).** The Arcade tab's Career panel lists each mission's medal, best and
  open/locked state, exposes the silver/gold boxes, and has "Unlock every mission (gold)" and "Reset this career".
- **Template (`ds/kit/nrtemplates.js`).** The Bmac preset turns career mode on with
  `careerKey: 'bmac-goes-to-war'`; each timeline mission records to the same key without showing the select.
- **N64 (`ds/engine/bmac64/source/`).** `bm_data.h` holds the medal ladder; `bmac.c` has the 16-byte EEPROM career
  (magic `BMCS`, checksum, cleared bits, medals, best scores), locks GS_SELECT rows, records on the clear and shows
  MEDAL/BEST/next-unlock. `n64/Makefile` declares `eeprom4k`, so the header's version byte is `0x10` and the ELF links
  the libdragon EEPROM routines.
- **Rebuild.** `ds/engine/bmac64/n64/nr_bmac64.z64`, 2,101,248 bytes, sha256
  `739ede669c43f0aeb4798440d82bb0b6b8c040d1db41892682b024ea6b99399e`. Copy it to `roms/N64` on the RG DS Plus and open
  it with the ParaLLEl N64 core.

Checks: `test_bmac` 41/0, `test_console` 17/0, `test_story_view` 6/0, `test_build` 10/0, `test_build_stamp` 14/0,
`test_kit` 49/0, `test_enginekit` 390/0, `test_disc` 10/0. `test_arcade` has one failure ("military zombies: a simple
bot clears the rounds") that the untouched HEAD tree reproduces exactly. The host bot clears the whole campaign,
including Fort Kane and the ending, after the sight fix below.

**Fort Kane stall fixed (same pass).** The bot used to wedge at 77.5,45.4 in mission 4 with 15 hostiles left. The level
was sound: every one of the 19 spawns is on reachable floor (Kane's `dmap` is 62), the fort gate is a three-cell
opening and the objective is kill-all. The defect was `los()`: it counted only the four wall types, so solid rubble,
crates, sandbags and racks did not block sight. The nearest hostile stood behind a debris field, the bot saw it and
walked into the debris forever. `los()` now treats every solid tile as cover, so the bot goes round. Full campaign:
`END state 7, frame 11805, 19 kills, score 14440`; direct mission 4: `END state 5, frame 5308, 19 kills`.
Not verified: the rebuilt ROM was still not run in an emulator or on the RG DS Plus.

Not verified: the ROM was not run in an emulator or on hardware, so EEPROM persistence, the locked mission rows and the
medal card have not been seen; the studio career UI was not viewed in a browser either.
