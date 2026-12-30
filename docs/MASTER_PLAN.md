# Master implementation plan: turning the owner's handoff into work on this repo

Added 2026-12-08 from the owner's document `docs/handoff/Notareal_Game_Studio_Master_Implementation_Handoff.docx`
(text copy: `docs/handoff/MASTER_IMPLEMENTATION_HANDOFF.md`). That document is the **product specification**. This file
is the **plan**: it maps each section of the handoff onto files that already exist in this repo, breaks the work into
numbered work packages (WP), and says how to prove each one is done.

The live status of every work package is in `docs/plan/tasks.json` (rendered as `docs/TASKBOARD.md`). How Claude,
Freebuff and Joy share the work is in `docs/COORDINATION.md`. Read all three, plus `AGENTS.md`, before starting.

## 0. Rules that come before anything in this plan

These are the owner's standing rules. Where the handoff and these rules differ, these win, and the difference is written
down in §9 for the owner to decide.

- **Do not rename** the product, the games, the engines or the characters (Tony Soprano Pro Skater - Glorified Crew,
  Get Away Drivers, Squared Circle Icons, ICW, Moonlight Holler, Convenience Store 64, Bmac Goes to War, Richmond 64,
  Cosmos Keeper, Somari Maker...).
- **Do not delete or rewrite working code** to make the architecture look cleaner. Grow the new layers around it.
- **Finish, test, commit and push to `main`** in the same session (`AGENTS.md`). Fetch and merge first.
- **The owner tests on an Anbernic RG DS Plus**: DS in DraStic, N64 in RetroArch ParaLLEl N64, SNES in Snes9x.
  Emulator-only checks must be reported as emulator-only.
- **No-code is the completion test** (`AGENTS.md` north star): every element a user may want to change needs an
  on-screen control, a live preview and persistence.
- **Every fix gets a Joy knowledge entry** (`ds/kit/nrknowledge.js`, `F(...)`), so the offline assistant learns it.
- **ICW stays out of this repo** (notes for Joy are fine).
- **Honest reporting**: never say "works" for something not run; say which device/emulator it ran on.

## 1. What the repo already has, against each handoff section

This is the starting point, written from the tree at commit `644f573`. Phase 0 (WP-0.1) re-checks it properly; treat
it as leads, as the handoff says.

| Handoff section | What exists now | Main gap |
|---|---|---|
| §2 audit | `docs/AUDIT.md`, `ds/AUDIT_CHECKLIST.md`, `ds/docs/ENGINE_AUDIT.md`, `ds/docs/ENGINE_INVENTORY.md`, `ds/docs/ROM_STATUS.md` (booted-ROM ledger), `ds/docs/SPEC_AUDIT.md`, 176 test files in `ds/tests/` | No single dated baseline (commit + test results + per-engine editability) |
| §3 architecture | Studio = `ds/editor/` (one bundle built by `ds/editor/build_editor.py` into `ds/dist/notareal_studio.html`, desktop launcher in `ds/launcher/`); shared services = `ds/kit/nr*.js`; engines = `ds/engine/*` (C, BlocksDS / libdragon), `snes/`, `psx/`, `mini/`; exporters = `ds/kit/nrbuild.js`, `ds/kit/nrdsgames.js` | Layers exist but have no written contracts between them |
| §4 project format | Project JSON written by the editor (version field = studio version 1.85), example `ds/examples/lakewood_run.json`; ROM data travels in the `NRGDATA1` block that every engine reads; workspace + backups `ds/kit/nrworkspace.js` | No versioned schema file, no validator, no migrations, no stable asset IDs |
| §4 assets | `ds/kit/nrassets.js`, `ds/library/` (ROM data library, physics DB), generators such as `ds/tools/gen_maker_art.py`, `ds/engine/common/gen_font.py` | Source vs generated output not tracked; no conversion-warning record |
| §5 beginner flow | `ds/kit/nrtemplates.js` (a starter for every game type), `ds/editor/editor_templates.js`, `ds/kit/nrplan.js` (per-engine game plan as data), `ds/kit/nrfit.js` (console fit report) | No New Game Wizard, no Maker/Advanced mode switch, no visible checklist |
| §6 editors | Many: paint, sprite3d, faces, cast, scenes, story, timeline, level3d, skatepark, world, recipes, presets, puzzle, moonlight, getaway, cruise, richmond, store... (`ds/editor/editor_*.js`) | Engine-specific editors repeat each other; no shared scene/object model |
| §7 visual logic | Rules/presets per engine (`ds/kit/nrcaps.js`, `nrrecipes.js`, `nrgame.js`), cutscenes `nrcutscene.js`, timeline `nrtimeline.js` | **No trigger/condition/action system at all** — the biggest missing piece |
| §8 engine contract | `ds/kit/nrengines.js`, `nrenginekit.js`, `nrcaps.js` (every lever and its allowed values), `nrcapabilities.js` (what the program can do, with proof), `docs/ENGINE_REGISTRY.md`, `docs/ENGINE_RULES.md` | No per-engine manifest with the four capability states; the matrix is partly hand-written |
| §9 Joy | `ds/kit/nrjoy.js` (personality), `nrtools.js` (typed tool box), `nrtasks.js` (task manager), `nrkitai.js`, `nrai.js`, `nrknowledge.js` (fix library), `nrjoyeval.js` + `ds/tests/joy_eval.json` (benchmark), `ds/docs/plans/10_JOY.md` | Permissions, audit log, checkpoints-before-edit, roles, local+cloud provider switch |
| §10 emulator lab | `ds/kit/nremu.js` (adapter layer with honest capability reports), `ds/editor/editor_emu.js`, bots (`ds/tools/makerbot.py`, `cellbot.py`), DeSmuME python, ParaLLEl N64 and Snes9x runners, `ds/tests/engine_boot_check.py` | Not one Run/Test workflow; bots are per game |
| §11 export | `ds/kit/nrbuild.js`, `nrverify.js` (check a build from its bytes), `nrlimits.js`, `ds/editor/editor_build.js` | No platform profile files; no build record (tool versions, hashes) |
| §12 recipes | `ds/kit/nrrecipes.js` (Research Lab recipes), `ds/kit/playrecipes.json`, `ds/kit/nrpacks.js`, `ds/editor/editor_recipes.js` | Recipes are numbers, not logic + data + assets bundles |
| §16 quality | node tests, python e2e/bots | No CI, no third-party notices file |

## 2. Phase 0 — baseline and contracts (do first; nothing else should start before WP-0.1)

- **WP-0.1 Baseline report.** Write `docs/audit/BASELINE.md`: branch, commit, OS, Node/Python/BlocksDS/libdragon
  versions, every build command, and the result of running every `ds/tests/test_*.js` (pass/fail counts, failures
  copied verbatim, nothing silently fixed). Add `tools/run_all_tests.sh` that runs them all and prints a summary.
  *Done when* the script exists, runs from a fresh clone, and its output is pasted in the report.
- **WP-0.2 Engine editability matrix.** For each engine in `ds/engine/*`, `snes/*`, `psx/*`: what is editable in the
  studio, what is hard-coded in C, what exists only in the UI, what reaches the exported ROM. Sources: `nrcaps.js`,
  `nrcapabilities.js`, `nrfit.js`, `nrtemplates.js`, `ds/docs/ROM_STATUS.md`, plus reading each engine's `main.c`
  for `NRGDATA1` section reads. Output `docs/audit/ENGINE_MATRIX.md`.
- **WP-0.3 Do-not-touch list.** `docs/audit/PROTECTED.md`: files and formats that must not be renamed or broken
  without owner approval — `NRGDATA1` block format, `ds/editor/build_editor.py` module list, `w3soft/source/soft.h`
  (shared by wrestling64 and cruise64), every owner game title, Freebuff-owned areas (wrestling64 renderer), ROM header
  and logo rules.
- **WP-0.4 Architecture decision records** in `docs/adr/`: `0001-project-format.md`, `0002-engine-manifest.md`,
  `0003-visual-logic.md`, `0004-platform-profiles.md`, `0005-agent-coordination.md`. Each: context, decision,
  consequences, what it changes in existing files. Short.
- **WP-0.5 Vertical slice decision (owner).** Proposal in `docs/adr/0006-vertical-slice.md`. Recommendation: the
  **2D side-scroller on DS using the `maker2d` engine** (Somari Maker), because it already has a level format
  (`Slot`), an in-ROM editor, user hero art in `NRGDATA1` (`MKH9`), and a regression bot (`ds/tools/makerbot.py`), so
  the slice only adds the studio side. Alternative: `moonlight3d` (3D, closer to the "DS games are 3D" rule, but no
  bot yet). **The owner chooses**; nothing in Phase 3 starts before that.

## 3. Phase 1 — shared foundation

- **WP-1.1 Project schema v2.** New `ds/kit/nrproject.js`: JSON schema for a project (identity, target platforms,
  engine id/version, content, gameplay, build metadata, asset references), `validate(project)`, and
  `migrate(project)` that upgrades every current project (start from `ds/examples/lakewood_run.json` and what the
  editor saves today). The editor keeps saving the same data; it is just wrapped and checked.
  *Done when* every example project and a saved project from each editor tab migrate and validate, with
  `ds/tests/test_project_schema.js`.
- **WP-1.2 Stable asset IDs and dependency graph.** Extend `ds/kit/nrassets.js`: every asset gets an id, its source
  file, its generated outputs, import settings and conversion warnings; references use ids, not paths.
- **WP-1.3 Autosave, backups, recovery.** Desktop: reuse `nrworkspace.js` backups. Browser: autosave to storage with a
  "recover last session" prompt. Undo/redo stays per editor for now.
- **WP-1.4 Engine manifests.** One `manifest.json` per engine (id, version, genres, platforms, editors, asset types,
  supported logic actions, toolchain, limits, known limitations, and each feature's state: *tested*, *limited*,
  *editor-only*, *unsupported*). Generate the first version from `nrengines.js` / `nrenginekit.js` / `nrcaps.js`.
- **WP-1.5 Generated capability matrix.** `tools/gen_capability_matrix.js` writes `docs/CAPABILITY_MATRIX.md` from
  the manifests and test results; extend `ds/tests/test_capabilities.js` so a claim without a passing test fails.
- **WP-1.6 Platform profiles.** `ds/kit/platforms/*.json` (DS, N64, PSX, SNES, GB, GBC, GBA, NES): screen, palette,
  sprite and texture sizes, polygon budget, audio, memory, save type. Move the numbers in `nrlimits.js` there;
  `nrfit.js` and `nrverify.js` read them.
- **WP-1.7 Asset import pipeline.** One importer interface (image, audio, MIDI, model) that keeps the original next to
  the converted file and records warnings; first users: hero art (`build_somari_maker.js`), faces, music (`nrmidi.js`).

## 4. Phase 2 — beginner creation workflow

- **WP-2.1 New Game Wizard** (`ds/editor/editor_wizard.js`): genre or plain-language idea → platform (or "help me
  choose") → recommended engine from manifests → capability report shown *before* creation → blank / template / sample
  (`nrtemplates.js`) → first character, level and loop.
- **WP-2.2 Maker Mode / Advanced Studio.** A switch that hides or shows tabs and fields; both edit the same project.
- **WP-2.3 Project checklist** fed by `nrplan.js`: done / blocked / not started, always visible.
- **WP-2.4 Level editor for the slice engine** in the studio (for maker2d: the same tiles, tabs and objects as the
  in-ROM editor, writing `Slot` data).
- **WP-2.5 Visual logic MVP.** New `ds/kit/nrlogic.js`: a small vocabulary — triggers (enter area, touch object,
  button, timer, level start, enemy defeated, dialogue choice), conditions (variable compare, has item, switch on),
  actions (show/hide/move object, play sound, change variable, give item, start dialogue, load level, spawn, score,
  checkpoint), flow (sequence, branch, delay). Compiles to a compact byte list in a new `NRGDATA1` section (`LOGC`).
  Each engine manifest lists the actions it runs; unsupported ones are blocked with a plain explanation.
  Editor: `ds/editor/editor_logic.js` with block-style rows.
- **WP-2.6 Logic runtime in the slice engine.** C interpreter for `LOGC` in the chosen engine, tested by a bot.

## 5. Phase 3 — DS reference vertical slice (after WP-0.5)

- **WP-3.1** Engine reads level, character and logic sections from `NRGDATA1` (for maker2d: levels + `MKH9` + `LOGC`).
- **WP-3.2** Studio export through `nrbuild.js` → ROM, checked by `nrverify.js`; a build record (tool versions, hash).
- **WP-3.3** Run/Test button: boot the export in the emulator panel (`nremu.js`, `editor_emu.js`) and run a bot script.
- **WP-3.4 Beginner script**: from blank to exported ROM using only Maker Mode, written as steps and run by a person.
- **WP-3.5 Owner hardware test** on the RG DS Plus in DraStic (owner task; result written in the session log).
- **WP-3.8 3D character builder**: skeleton joint limits, block-by-block body painting, own animations, per-console budgets and `.rig` export (`nrvoxrig.js`, `editor_rig.js`, `docs/RIG_FORMAT.md`); N64 and PSX C readers still to do.

## 6. Phase 4 — Joy as a project operator

- **WP-4.1 Project memory**: a structured, inspectable summary (engine, platform, assets, levels, tasks, known issues)
  built from the project file, readable by Joy (`nrkitai.js`).
- **WP-4.2 Tool permissions + audit log**: each tool in `nrtools.js` gets a permission class (read, edit, destructive,
  external); destructive and external ask first; every call is logged to the project.
- **WP-4.3 Checkpoint before broad edits** (workspace backup), and a change summary after each task (`nrtasks.js`).
- **WP-4.4 Benchmark**: extend `ds/tests/joy_eval.json` / `nrjoyeval.js` with wrong-tool, destructive-error,
  unsupported-claim and recovery scores.
- **WP-4.5 Model providers**: local (offline) and optional cloud behind one interface in `nrai.js`; core editing never
  needs the cloud.
- **WP-4.6 Roles** (Director, Designer, Art, Story, Builder, Sound, QA) as tool sets + instructions, not separate code.
- **WP-4.7 Joy reads the shared plan**: a tool that lists open work packages from `docs/plan/tasks.json` and the last
  session report, so Joy can say what is next (see `docs/COORDINATION.md` §5).

## 7. Phase 5 and 6 — editors, engines, emulator lab, creator ecosystem

- **WP-5.1 Character + animation editor** shared across engines (start from `editor_cast.js`, `editor_faces.js`,
  `nranim.js`): face images, clothing images, animation mapping (owner wish: WrestleMania-2000-style create-a-character
  and realistic faces).
- **WP-5.2 Dialogue + quest editor** (start from `editor_story.js`, `nrcutscene.js`).
- **WP-5.3 UI/HUD editor.** **WP-5.4 Audio studio** (`nrmusic.js`, `nrmidi.js`, the text-to-song pattern of
  `ds/tools/gen_maker_music.py`). **WP-5.5 Timeline/cutscene** (`nrtimeline.js`, already in every engine workspace).
- **WP-5.6 Port shared systems to each engine** through adapters, priority order = the polish plans
  `ds/docs/plans/00_INDEX_AND_POLISH_STANDARD.md`; remove demo-only hard-coding; update manifest states.
- **WP-6.1 Emulator lab**: one Run/Test flow for DS/N64/SNES/PSX, frame step, FPS, screenshots, input scripts,
  editor-vs-export comparison (licences checked before bundling any emulator).
- **WP-6.2 Recipe and asset pack import/export** with licence and attribution metadata (`nrpacks.js`, `nrrecipes.js`).
- **WP-6.3 Docs and tutorials**; **WP-6.4 CI** (GitHub Actions running the node tests); **WP-6.5**
  `THIRD_PARTY_NOTICES.md` and a licence check for SDKs, emulators, fonts, audio.

## 8. Game polish track (runs alongside, unchanged)

The per-game plans in `ds/docs/plans/01..11` stay in force: they are how each shipped game reaches the polish standard
in `00_INDEX_AND_POLISH_STANDARD.md`. Work on them continues between foundation work packages; when a game is touched,
use the new layers if they exist (schema, manifest, profiles) rather than adding more one-off code.

## 9. Differences between the handoff and the owner's standing rules (owner to decide)

1. **Branches vs `main`.** The handoff suggests branches; the owner's rule is commit and push to `main` every chunk.
   This plan keeps `main` and uses small commits plus task claims (`docs/COORDINATION.md`) to avoid collisions.
2. **Build toolchain.** `AGENTS.md` says this machine has no BlocksDS; Claude sessions in the cloud do have BlocksDS
   and libdragon and do rebuild ROMs. Each session must say which kind of change it made (data-only or rebuilt ROM).
3. **"DS games are 3D unless stated"** vs the recommended 2D slice: Somari Maker is a stated 2D game, so it fits, but
   the owner may prefer a 3D slice (WP-0.5).

## 10. Acceptance gates (from handoff §15), and where each is checked

| Gate | Checked by |
|---|---|
| Beginner | WP-3.4 script, run by a person with no code |
| Customisation | the slice project turned into a clearly different game (new level set, hero, rules) |
| Creative independence | WP-5.x editors each export into a ROM |
| Export | `nrverify.js` + emulator boot + owner's RG DS Plus |
| AI | WP-4.4 benchmark: Joy makes a change, runs the game, detects a planted failure, verifies a fix |
| Data safety | WP-1.3 tests: kill during save/build, recover |
| Capability honesty | WP-1.5 matrix generated from manifests + tests |
| Regression | `tools/run_all_tests.sh` + per-game bots stay green |

## 11. Phase 7 - game upgrade track (added 2026-12-08)

Detailed plan: `docs/GAME_UPGRADE_PLAN.md`. Goal: nine games (Somari Maker, Tony Soprano Pro Skater, ICW, Super Moonlight
Holler, Moonlight Holler DS, Cosmos Keeper, Get Away Drivers, Convenience Store 64, Bmac Goes to War) reach a studio-release
feel for the owner's YouTube videos that point viewers to this repo. Shared work first (WP-7.1 front end, 7.2 game feel, 7.3
audio, 7.4 font and HUD, 7.5 saves, 7.6 bots and golden screenshots, 7.7 capture mode, 7.8 repo front door), then three
packages per game (graphics, gameplay, code and kit):

| Game | Graphics | Gameplay | Code and kit |
|---|---|---|---|
| Somari Maker | WP-7.10 | WP-7.11 | WP-7.12 |
| Tony Soprano Pro Skater | WP-7.13 | WP-7.14 | WP-7.15 |
| ICW | WP-7.16 | WP-7.17 | WP-7.18 |
| Super Moonlight Holler | WP-7.19 | WP-7.20 | WP-7.21 |
| Moonlight Holler DS | WP-7.22 | WP-7.23 | WP-7.24 |
| Cosmos Keeper | WP-7.25 | WP-7.26 | WP-7.27 |
| Get Away Drivers | WP-7.28 | WP-7.29 | WP-7.30 |
| Convenience Store 64 | WP-7.31 | WP-7.32 | WP-7.33 |
| Bmac Goes to War | WP-7.34 | WP-7.35 | WP-7.36 |

Shared packages: WP-7.1, WP-7.2, WP-7.3, WP-7.4, WP-7.5, WP-7.6, WP-7.7, WP-7.8, WP-7.41, WP-7.42, WP-7.43, WP-7.44, WP-7.45, WP-7.46, WP-7.47, WP-7.48, WP-8.1.

WP-7.40 is the owner's video-ready sign-off. The per-game plans in `ds/docs/plans/` stay in force (section 8).

- **MS-20..MS-26 Memphis Sigil replan** (2026-12-30): the game is rebuilt from the Memphis Rap Sigils lore - the sigil recipe as the core loop (kill, record, press, sell, fear charges), lo-fi tape sound as a mechanic, real Memphis places (Four Corners, Riverside, the Pyramid), eight producers guarding the eight masters, truth ending; MS-6 and the MS-15b/15c lore text pages are superseded. Plan: `docs/plan/NORTH_MEMPHIS_REPLAN.md`.
- **MS-1 Memphis Sigil: The Hollow open world** (done 2026-12-22): `ds/engine/hollow` from the ICW town code, 4 night districts, `ds/artifacts/memphis_sigil/hollow_world.nds`. (Renamed on 25 Dec 2026 at the owner's request: the invented name "The Hollow" is gone; it is `ds/engine/northmemphis`, `ds/artifacts/memphis_sigil/north_memphis.nds`, set in real North Memphis - see `docs/SIGIL_STUDIO.md`.)
- **MS-2 Memphis Sigil: Crypt Studio in the open world** (done 2026-12-22): `ds/engine/hollow/source/studio.c`; the `K_STUDIO` door opens a 3D studio room and the Memphis Sigil drum machine (8x16, four kits, five patterns, 808 bass), `hollow_world.nds` rebuilt.
- **MS-3 Memphis Sigil: Crypt Studio tracks** (done 2026-12-22): FILES tab in the studio, eight `.msig` slots shared with the music ROM (`fat:/MEMPHIS_SIGIL/PROJECTS`), SAVE/LOAD, NAME keyboard, NEW TRACK, RAM fallback without SD; `hollow_world.nds` rebuilt.

- **WP-7.164 Legend of Stevie: DS look hardware and device counter overlay** (done 2026-12-23): toon table + hardware lights from the look presets, tinted edge marking, hardware fog, low-poly face-textured 3D models for Ash/Stevie/Old Man Steve (`draw_person`, `tex_face_*.bin`, `tex_actor.bin`), and a hold-L+R top-screen `P#### V#### F##` overlay; ROM `ds/engine/stevie3d/nr_stevie3d.nds` rebuilt, `gfx_check.py` passes in headless DeSmuME.
- **WP-7.165 NOTAREAL logo at start of every game** (todo, owner rule 2026-12-23): every game opens on the NOTAREAL logo (short, about one to two seconds, skippable with A/START/touch), then the title or play. Replaces the 2026-12-11 no-boot-film rule in `AGENTS.md`. Legend of Stevie and any other game without the logo need it added.
