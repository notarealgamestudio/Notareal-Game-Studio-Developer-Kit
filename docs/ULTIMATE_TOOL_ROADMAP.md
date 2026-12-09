# The ultimate retro game-making tool: what is left and how to get there

Written by Claude on 2026-12-08, after going back over the whole project: the first Game Boy games, every owner request recorded since, the master handoff (`docs/handoff/MASTER_IMPLEMENTATION_HANDOFF.md`), the capability matrix, the task board, and tonight's measurements. It complements `docs/MASTER_PLAN.md` (work packages) and `docs/FREEBUFF_NEXT_PLAN.md` (what to do next, in order). This file answers a different question: **what must be true for the program to be what the owner intended, and how do we build each part?**

Statements about what exists come from the repo, tests and the capability matrix. Where something is unproven, it says so.

---

## 1. What the owner intended

Stated over many sessions (see memory notes and the handoff), in his words reduced to one sentence:

> A Godot / RPG Maker-style, **all-in-one, fully offline desktop program** that lets a non-coder build almost any retro game for DS first (also SNES, PSX, N64, GB/GBC/GBA, NES, PC), by editing real premade games and engines through on-screen tools, with a built-in AI (Joy) that can use every tool, a ROM scanner that turns other games' code, physics and graphics into reusable recipes, built-in emulators to test, and an installer a layman can run. Every ROM starts on the NOTAREAL logo and must run on his RG DS Plus.

The tests he applies, taken from `AGENTS.md` and the history:
1. **No-code test:** could someone who can't code turn this game into a different game using only what is on screen?
2. **Real games, not mock-ups:** every editor control must reach the runtime and survive export.
3. **Real 3D where 3D is right,** real tools (editable levels, characters, rules, moves), not title and colour pickers.
4. **Honest reporting:** no "done" without a test that ran.
5. **One shared repo** that Claude and Freebuff both work from, always current.

## 2. Why it is not complete yet (the pattern, not the symptoms)

Looking across the history, the same five failures keep recurring. Fixing these matters more than any single feature.

| Failure pattern | Examples seen | Remedy (sections below) |
|---|---|---|
| **Claimed done, not done** | Sigil was not the 3D world; many ROMs showed "no data"; bracelets became a minigame; "checked everything" claims | §9 definition of done, per-feature acceptance bots |
| **Engines hand-built by Claude, not by the kit** | Owner repeatedly said the AI should build engines from data and tools | §5 recipes, §6 Joy |
| **Editors that don't reach the ROM** | 3D platformer template opened the 2D editor; presets that only change colours | §3.2 data-driven engines, §9 round-trip tests |
| **Tested only on a desktop emulator** | GAD looked slow in the harness but ran fine on the handheld; RDP builds crash on real cores | §7 handheld-first QA |
| **Files and work lost between sessions** | Early games sat only in one chat's workspace; ICW kept off the repo; drift between Claude's and Freebuff's copies | §10 repo hygiene (done tonight: `games_source/`, `releases/`) |

## 3. The program itself (studio, workflow, export)

### 3.1 One project, two modes (handoff §4–5; WP-1.x, 2.x, 3.4)
- **Maker Mode:** wizard, templates, big buttons, children-friendly. **Advanced Studio:** every field, plus the hidden "advanced" section to edit generated code.
- Status: wizard and beginner script exist (beginner e2e 18/18 clicks to a ROM). Gaps: the project format is not yet referencing stable asset ids (WP-1.2), and the same project does not yet open identically in both modes for every engine.
- **How:** finish the asset id graph; rewrite project data to reference ids; add a round-trip test per engine: create in Maker Mode → open in Advanced → export → emulate → same result.

### 3.2 Every engine workspace shows only what works for it
- Owner rule: no generic presets or editors for things an engine doesn't use. Fix any template that opens the wrong editor.
- **How:** engine manifests (`ds/kit/manifests/*.json`) already declare capabilities and generate `docs/CAPABILITY_MATRIX.md`. Make the studio **build its tool panels from the manifest**, so a panel can only appear if the engine declares the capability and a test names it. Today, many features are "limited" (declared, unproven). Turn each "limited" into "tested" with a bot or hide the panel.

### 3.3 Timeline / cutscene editor on every engine (WP-5.5)
- The planned **Timeline** moves sections of a game around so different engines on one console can be chained: switch genre mid-game, arcade rooms full of mini games, chosen music per section.
- **How:** define a section contract (entry state, exit state, shared save record, music id); each engine exposes `section_run()`; the timeline compiles to a small scene router (the SCNS section already exists in arcade). Prove it with one build: a DS game that runs a platformer section, then a wrestling section, then returns, in one ROM.
- **Game type splitter** (two genres in one game) is the same mechanism.

### 3.4 Desktop app, installer, offline (WP-3.x, handoff §11)
- Target: a real Windows `.exe` installer that runs in its own window with no browser and no internet; same app portable to Linux; controller-friendly UI that could port to Xbox.
- Status: `ds/launcher` has a desktop build (`build_exe.sh`, `build_desktop.sh`) and `studio.html`; the owner has run it. Unproven here: a clean-machine install test.
- **How:** CI-style script that builds the installer, installs it into a clean Windows VM or Wine prefix, and runs the beginner script. Bundle emulators and toolchains inside (see §7). Add a first-run check that lists what is missing instead of failing.

### 3.5 Identity and shared front end (WP-7.1)
- NOTAREAL logo first on every ROM, the program icon, an opening-screen uploader after the logo, credits end card with the repo link, title/menu/options/controls pages in one style.
- **How:** make `nrfront.h` (title, menu, options, controls, credits) one shared header; every engine template includes it; the studio lets the user replace logo, title art, footer and menu music. A test fails the build if a ROM lacks the logo frame.

### 3.6 Cleaner, more professional UI
- The owner asked repeatedly for a cleaner, organised program. **How:** one design system (spacing, type, colours), grouped tool tabs per engine, search across tools, undo/redo everywhere, drag and drop palettes, live preview beside every editor, keyboard and controller navigation, accessibility (font size, contrast).

## 4. The engines (what each needs to be a game-making base)

General rules for every engine:
- **Values are data, not code.** Any number a designer would tune (gravity, speed, damage, spawn rates, prices, schedules, dialogue, music, difficulty) lives in a project section the studio edits and exports. Pattern already in use: NRGDATA1 blocks with sections (CELL, SPOR, MUSC, ...).
- **One template ROM per engine, rebuilt and freshness-checked** after every engine change. Tests fail if the embedded ROM is older than the source.
- **A bot per engine** that plays the exported ROM in an emulator and proves the edit took effect (the pattern: `sporebot.py`, `makerbot.py`, `moonlight_lovebot.py`).
- **Character creator, editable faces and clothing images** in every engine with characters (WrestleMania 2000 create-a-character is the bar).
- **Readable fonts** and no on-screen button hints in fighting/wrestling games.

Per engine, the specific work (status from the matrix and notes; check `docs/plan/tasks.json` for the latest):

### DS engines
| Engine | State | What it needs |
|---|---|---|
| **maker2d / Somari Maker** | 40 levels, 100-lives, hero unlock, spin dash, bot starts all 40 levels | Route-replay bot to prove every level beatable; sub-area pipes; more triggers; editor parity with the in-game builder (drag-and-drop on the bottom screen, test on the top); art import for the owner's Somari/Sonichu art; menu layout and animation (WP-7.10–7.12) |
| **moonlight3d** | Farming, 20 villagers, interiors, cooking, hearts/gifts/marriage, SNES map | Full 1:1 of the SNES game (spots between areas, NPC routines from SNES code, shop, story); proper villager and building art; seasons; touch inventory with chest drag and trash; on-device save (WP-7.5) |
| **godsim / Cosmos Keeper** | Stage I solid; II–V are travel-talk-recruit | One active mini-game per stage; creatures that carry the evolved cell's parts; stage data editable; save across stages (untested on device) |
| **wrestling (ICW)** | 3D ring, ropes, finishers, match types, face painter | Face quality; reversals and finisher timing; hit-stop; crowd; create-a-wrestler on DS; story mode data editor |
| **skate3d** | Career, tricks, grinds, vert; Tony Hawk DS data | Park editor reaching the ROM; trick editor; sound cleaned up (beeps); the same rules shared with the ICW skate mode |
| **world3d / w3soft** | Open-world base used by several games | Real world-building tools: terrain, buildings, roads, NPC routes, day/night, car and walking controls (GTA/SM64-style presets); LOD and streaming budget |
| **bracelet** | Currently a smaller game | The DS 3D life sim in the owner's handoff doc (jewelry making, shops, relationships); coloring-book pages fully editable |
| **sigil / Memphis** | Not the spec | Rebuild to the "Sixth Seal: Memphis Underground" spec: six-track mixtape studio then a tile RPG city |
| **basketball, baseball, kart, puzzle, fight, arcade, side3d, rail shooter, life3d, jobsim, monrpg** | Templates | Decide which become full games; give each a template with editor and bot; arcade stays a shared minigame category, not a standalone engine |

### N64 / PSX engines (software-rendered because the handheld needs it)
- **Hard facts:** the handheld's ParaLLEl core mis-decodes 16-bit framebuffers (present 32-bit); rdpq/RSP builds crash on this handheld and in browser emulators; the desktop harness does not model the data cache. See `nrknowledge.js` entries `n64-*`.
- **cruise64 / Get Away Drivers:** plays fine on the handheld at 106x80 upscaled. Next: quality, not speed. Better road textures, more stages and cars, 3 CPU rivals with preset skill, a track editor in the studio (the data model exists), stage music from the MUSC section.
- **store64 / Convenience Store 64:** playable on the handheld ("maybe a little slow"). Next: GTA-style world and car, day/night clock, NPC references across the owner's games, the mini-game cabinets, the Last Daydream rebuild (top-down forest maze with Pokemon-style turn battles).
- **wrestling64:** WrestleMania 2000 / No Mercy look and feel, 13-wrestler roster of the owner's own characters, create-a-character, TLC and cage matches, per-gender story modes, frame rate (WP-7.44).
- **skate64, bmac64, richmond64, monrpg n64:** same pattern.
- **PSX:** the owner's priority after DS and SNES. PSX needs `.bin/.cue` output only (never a bare exe).
- **Mr. Domino 2 is a FAN PROJECT built ON the original *No One Can Stop Mr. Domino*, not a redesign.** (Owner correction, 2026-12-08: earlier work changed too much instead of building on what was already there.) Rule: keep the original's look, characters, controls, level style, music feel and structure; add to it (new levels, new opening, new playable domino) in the same style. The existing `games_source/domino_run_psx` (PSn00bSDK, Nov 17) is Claude's own rewrite, **not** a Mr. Domino 2; treat it as a separate game, do not extend it as the sequel. To do it properly: study the original (the owner uploaded the original's `.cue`/disc image) with the scanner and the PSX tools, document its level format, physics, art and engine, then build the sequel content as additions that load in the same style, ideally as a patch against the owner's own copy so no original data is redistributed. Ask the owner what to keep before changing anything.
- **How to speed up software renderers further, if needed:** fewer filled pixels (render at low resolution and upscale: proven), cheaper mixer (cap voices; mix SFX at a lower rate), avoid per-pixel float, precomputed span tables, dirty-rectangle HUD. Always judge by handheld feel.

### SNES / GB / GBC / GBA / NES
- SNES games exist (Super Moonlight Holler v3.1, Goodwill, Hounds: Reloaded). The studio's SNES mode is "partial". Needs: a SNES template engine editable from the studio, a working SNES toolchain bundled (PVSnesLib or WLA-DX) with reproducible builds, and the bots from the Hounds work (own emulator) wired in.
- Game Boy: Moonlight Holler and Convenience Store are real; the GB port of Super Moonlight Holler is not built; the mini engines are no longer a priority (do not spend time there).

## 5. Reusing the engines in new ways (the ROM scanner, Research Lab, recipes)

This is the owner's "top priority" per several sessions: **turn scanned and existing code into usable presets.**

1. **ROM / game scanner (`nrscan.js`, Node only):** runs on the user's own computer, streams files, never loads a whole game. Extend it to collect: game physics (jump arcs, acceleration, friction, camera damping), graphics data (palettes, tile styles, sprite sheet layouts), audio data (instrument maps, sequence structure), level formats, and AI behaviour tables. Output goes to a **technique library**.
2. **Technique library → Recipes (`nrrecipes.js`):** every entry has: game, console, address or file, category, plain description, constants in normal units, pseudocode, a clean implementation for our engines, and a "feel" note. Recipes are **applied by the studio to a project** (e.g. "SM64 jump", "WrestleMania grapple timing", "Tony Hawk DS grind balance") by writing values into the engine's data sections. A test applies each recipe and asserts the data changed and the ROM still runs.
3. **Presets by game type and console:** each engine ships presets drawn from the library (2D/3D side scroller, 2D open world/RPG, 3D open world/sim, shooter, 3D open adventure, 3D linear RPG, sports, racing, puzzle). Presets are *real* settings bundles with a preview, not skins.
4. **Graphics scraper and research:** dedicated graphic-design sections in the library to fix the blocky art (wrestling, PSX/N64 games, Bracelets): polygon counts, texture sizes, shading tricks, palette discipline, per-console. Plus the pixelizer, recolorer, resizers and reformatters.
5. **Asset pipeline (`nrimport.js`):** image, hero, face, WAV, MIDI, OBJ importers exist. Add MP3→MIDI, face wrap maker (photo → wrestling face texture), clothing image maps, rig import, clip recorder, and a "make this look like X but unique" helper for characters (borrow structure and proportions from an inspiration, keep a distinct design).
6. **Packs (`nrpackfile.js`):** `.nrpack` export/import with licence metadata; finish after stable ids so packs never break references.
7. **Legal guardrail:** catalogue *what the code does*, not the code; rewrite for our engines. Keep references in the library as notes, not as copied assets.

## 6. Joy, the internal AI (the crux, per the owner)

Requirements from the owner: a local model bundled **inside** the program, no separate download; access to every tool, all scanner data, all game sources, and every fix ever recorded; internet access for research when allowed; must not be hampered by ask-first prompts (optional switch, off by default); must **build engines itself from the data and tools**, not rely on Claude hand-building.

Status: Joy has 248 knowledge entries (`nrknowledge.js`), a keyword router (`T.route`), project tools (`project_set` with multipliers, etc.), and now a source-location entry. It is not yet a model that plans and executes multi-step builds.

How to get there:
1. **Tool surface:** expose every studio operation as a typed tool Joy can call (project get/set, add object, edit level, import asset, apply recipe, build ROM, run emulator, read screenshot, read log). Tests assert that each tool works headless.
2. **Knowledge access:** index `games_source/`, `ds/engine/*`, the technique library and `nrknowledge.js` for retrieval (embedding or keyword index built at app build time and shipped in the app). Joy cites the entry it used.
3. **Planner loop:** goal → plan → run tools → build → emulate with a bot → read result → fix using knowledge entries → repeat, with a budget and a visible log. Start with templated plans for common asks ("make the jump higher", "add a level", "new enemy"), then widen.
4. **Local model:** choose a small quantised model that runs on a typical PC offline; ship it in the installer; fall back to the keyword router when it isn't present. Measure speed on a laptop, report honestly.
5. **Learning from failures (WP-8.1, last):** when a build or bot fails, Joy proposes a new `F()` entry; a human or agent approves into the repo; a scoreboard tracks which fixes worked. Recursive self-improvement tools come only after everything else is done (owner's order), with no forced approval prompts.
6. **Research mode:** optional internet tool that fetches and summarises references into the technique library, clearly labelled as web-sourced.

## 7. Testing, emulators and quality gates

- **Internal emulators inside the program** (owner asked since the start): DS (melonDS or DeSmuME core), N64 (ParaLLEl core), SNES, GB/GBC/GBA, NES, PSX. Status: libretro cores via a headless frontend (`ds/tools/emurun.py`, `dsrun.py`) work here for testing; studio-embedded playback is "in place for several" (WP-6.1). Make the in-studio Play button open the right core for the target console and show a **plain honest report** of what each core can and cannot prove.
- **Per-game acceptance bots and golden screenshots** (WP-7.6): extend from 7 DS games to every shipped game; golden images are re-recorded only after owner review.
- **Handheld-first acceptance:** the owner's RG DS Plus (stock OS and GammaOS) is the final judge. Keep `docs/plan/SAVE_DEVICE_TEST.md` style checklists, and record results as `F()` entries. Desktop harness numbers are diagnostics only.
- **Hardware-class checks in the kit:** budget checks per console before building (polys, sprites, VRAM, audio channels, ROM size) with plain warnings. Known blockers recorded: DS `fatInitDefault()` froze input (saves), PSG audio pitch rule, N64 32-bit surface, no rdpq on this handheld.
- **Readable-audio verification without ears:** spectral checks for ringing and harsh squares (done for DS and N64 beeps; the owner still listens).

## 8. Content quality (the part that makes it feel like a studio release)

- **Art:** blocky art is the owner's most repeated complaint. Plan: a style guide per console (`docs/ART_STYLES.md`), textured and lit 3D characters with proper proportions, faces from the face wrap maker, per-engine tileset and texture libraries (offline) plus optional AI generation, readable fonts.
- **Audio:** per-scene music (MIDI → engine sequences), a mixer budget per console, a simple audio studio in the program (WP-5.4), owner audio import, volume and voice limits.
- **Animation:** shared rigs (`nrvoxrig.js`, `.rig` format) with clip libraries (walk, run, jump, strike, grapple, skate tricks); a clip editor with onion skin.
- **Story and dialogue:** dialogue and quest editor (`nrdialog.js`, WP-5.2) shared across engines; per-game story cards.
- **Polish library:** `nrfeel.h` (hit-stop, shake, spring camera, particles, wipes), `nrhud.h`, `nrcapture.h` wired into **every** shipped game, not just one or two.

## 9. Definition of done (applies to every feature and every game)

A feature or game is "done" only when all are true, and the session report says which were actually run:
1. Engine runs the data; the studio edits it; an export reaches a ROM.
2. A bot plays the ROM in an emulator and proves the edit took effect; the result is stored.
3. The template ROM is rebuilt and the freshness test passes.
4. A node/host test covers the logic and passes.
5. An `F()` knowledge entry exists for every problem hit.
6. The README/tutorial for it was followed by clicking through the real studio.
7. For handheld-facing builds: the owner has been asked to run it, with exact steps; until he answers, it is "built, not device-tested".
8. `tasks.json` and `SESSION_LOG.md` say what was **not** verified.

## 10. Repo, process and handover (partly done tonight)

- **Done tonight:** `releases/NOTAREAL_ROMS.zip` (by console, with source and honest `STATUS.md`), `games_source/` with `INDEX.md` and `/home/claude` paths removed, `docs/FREEBUFF_NEXT_PLAN.md`, Joy entry `final-sources-locations`.
- **Next:** one CI-like script (`tools/release.sh`) that rebuilds the ROM pack from the repo so it can never drift; a manifest listing every game, version, console, source path and test status (generate `STATUS.md` from it); keep ICW in the repo (owner approved); keep Claude and Freebuff on one `main` with the claim protocol in `docs/COORDINATION.md`.
- **Toolchains inside the app:** pin versions (BlocksDS, libdragon, PSn00bSDK, GBDK-2020, PVSnesLib/WLA-DX, 65816 assembler) and document how each is bundled or fetched. `AGENTS.md` still says there is no ARM toolchain here; that is out of date for Claude's cloud sandbox, so correct it after confirming per machine.

## 11. Prioritised path (what to do, in order)

**Phase A: make what exists trustworthy (weeks 1–2)**
1. Turn "limited" capabilities into "tested" or hide them (§3.2). Regenerate the matrix.
2. Round-trip tests for every engine: edit → export → emulate → verify (§3.1, §9).
3. Finish stable asset ids (WP-1.2), then packs (WP-6.2).
4. Wire `nrfeel/nrhud/nrcapture` and the shared front end into every shipped game (§3.5, §8).
5. Somari route bot; Cosmos Stage II–V mini-games; Moonlight DS art and SNES parity; ICW faces.

**Phase B: the reuse machine (weeks 3–5)**
6. Scanner → technique library → recipes with a "apply recipe" button and test (§5).
7. Presets per game type backed by recipes; the graphics scraper for art quality.
8. Timeline mode across engines, with one multi-engine demo ROM (§3.3).
9. Character creator + face wrap maker + clothing maps for every engine with characters.

**Phase C: Joy becomes the builder (weeks 6–8)**
10. Tool surface for all studio operations, headless tests (§6.1).
11. Knowledge retrieval over sources, library and fixes (§6.2); planner loop with templated plans (§6.3).
12. Bundle a local model and measure it (§6.4).

**Phase D: ship (weeks 9–10)**
13. Clean-machine installer test, offline mode check, first-run diagnostics (§3.4).
14. Handheld test sweep of every shipped ROM on the RG DS Plus; record results.
15. Video-ready sign-off per game (owner decides, WP-7.40); public README and per-game pages.

**Last: WP-8.1** Joy's recursive self-improvement toolkit, once everything above is done (owner's explicit order).

## 12. Open questions only the owner can answer
- Which Game Boy port of Super Moonlight Holler timing: before or after the DS parity work?
- Roster: names for additional women in the wrestling games (the 50/50 split waits on these).
- Where should Monday Night Wars (separate repo) plug in, if at all?
- Mr. Domino 2 (fan sequel built on the original): when to start, which 6 levels, and what must stay exactly as the original?
- Berea: are the Nov 23 exports a starting point or throwaways?
- RG DS Plus run of the early SNES/GBC games: they have never been run on the handheld.
