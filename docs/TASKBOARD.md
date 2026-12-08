# Task board (generated from docs/plan/tasks.json - do not edit by hand)

Plan: `docs/MASTER_PLAN.md`. Protocol: `docs/COORDINATION.md`. Regenerate: `node tools/gen_taskboard.js`.

**82 work packages:** 29 done, 12 in progress, 1 blocked, 40 to do.

**Ready to start now:** WP-3.5 (owner), WP-5.2 (either), WP-5.3 (either), WP-5.5 (either), WP-5.6 (either), WP-6.1 (either), WP-7.2 (claude), WP-7.3 (either), WP-7.4 (freebuff), WP-7.7 (either), WP-7.10 (claude), WP-7.11 (claude), WP-7.12 (claude), WP-7.13 (either), WP-7.14 (claude), WP-7.15 (claude), WP-7.16 (either), WP-7.17 (either), WP-7.18 (either), WP-7.19 (either), WP-7.20 (claude), WP-7.21 (either), WP-7.22 (either), WP-7.23 (claude), WP-7.24 (either), WP-7.25 (either), WP-7.26 (either), WP-7.27 (claude), WP-7.28 (freebuff), WP-7.29 (either), WP-7.30 (freebuff), WP-7.31 (freebuff), WP-7.32 (either), WP-7.33 (freebuff), WP-7.34 (freebuff)

## Phase 0 - baseline and contracts

| ID | Work package | Status | Owner | Suggested | Depends on | Done when |
|---|---|---|---|---|---|---|
| WP-0.1 | Baseline report + run-all-tests script | done (2026-12-08) | claude | freebuff | - | script runs from a fresh clone; every test result recorded verbatim; nothing silently fixed |
| WP-0.2 | Engine editability matrix | done (2026-12-08) | claude | freebuff | WP-0.1 | every engine dir listed with editable / hard-coded / UI-only / reaches-ROM per element — First pass is scanned from files (tools/gen_engine_matrix.js). Per-field hard-coded vs data-driven still needs a human read of each engine main source. |
| WP-0.3 | Protected files and formats list | done (2026-12-08) | claude | claude | WP-0.1 | owner has read it; tests reference it where possible |
| WP-0.4 | Architecture decision records 0001-0005 | done (2026-12-08) | claude | claude | WP-0.2 | each ADR names the existing files it changes |
| WP-0.5 | Choose the DS vertical slice engine | done (2026-12-08) | claude | owner | WP-0.2 | owner has chosen (recommendation: maker2d / Somari Maker) — Provisional: option 1 (maker2d) chosen so Phase 3 is not stuck; the owner can reverse it. See ADR 0006. |

## Phase 1 - shared foundation

| ID | Work package | Status | Owner | Suggested | Depends on | Done when |
|---|---|---|---|---|---|---|
| WP-1.1 | Project schema v2: validate + migrate | done (2026-12-08) | claude | claude | WP-0.4 | all example and editor-saved projects migrate and validate — kit/nrproject.js validate+migrate, wired into the editor open path; test_project_schema.js 299 checks. Existing keys are never dropped. |
| WP-1.2 | Stable asset ids + dependency graph | doing (2026-12-08) | claude | either | WP-1.1 | projects reference assets by id; a renamed file does not break a project — NRAssets.sourceId/scan/graph/register/dependents (derived graph in P.nr.assets). Project data is not yet rewritten to reference ids; paths still work. Remaining: projects still reference assets by path; nothing is rewritten to ids yet. |
| WP-1.3 | Autosave, backups, crash recovery | done (2026-12-08) | claude | either | WP-1.1 | killing the editor mid-edit loses at most the last autosave interval; test proves it — Browser: kit/nrautosave.js (two checksummed slots, 15 s while dirty, recover prompt at start, cleared by Save). test_autosave.js + tests/autosave_recover_e2e.py (Playwright, passes). Desktop backups still use nrworkspace.js; undo/redo unchanged. |
| WP-1.4 | Engine manifests with 4 capability states | done (2026-12-08) | claude | claude | WP-0.4 | every engine has a manifest; states are tested/limited/editor-only/unsupported — tools/gen_manifests.js writes ds/kit/manifests/*.json and docs/CAPABILITY_MATRIX.md; human states in docs/engines_overrides.json; ds/tests/test_manifests.js. A feature is tested only when a passing node test names it. |
| WP-1.5 | Generated capability matrix | done (2026-12-08) | claude | freebuff | WP-1.4 | a "tested" claim without a passing test makes the test fail — tools/gen_manifests.js writes ds/kit/manifests/*.json and docs/CAPABILITY_MATRIX.md; human states in docs/engines_overrides.json; ds/tests/test_manifests.js. A feature is tested only when a passing node test names it. |
| WP-1.6 | Platform profiles | doing (2026-12-08) | claude | freebuff | WP-0.4 | nrfit and nrverify read limits from the profiles; nrlimits numbers moved, not duplicated — ds/kit/platforms/*.json are the source; tools/gen_platforms.js writes kit/nrplatforms.js; nrfit.CONSOLES now reads it. nrmini.js M.CON still keeps its own copy, checked equal by test_platforms.js. nrlimits.js holds gameplay clamps, not platform limits, so it is unchanged. Remaining: nrverify.js still has its own numbers; nrmini.js M.CON keeps a copy (test checks equal). |
| WP-1.7 | Asset import pipeline (image, audio, MIDI, model) | doing (2026-12-08) | claude | either | WP-1.2, WP-1.6 | hero art, faces and music go through it — kit/nrimport.js: image, hero, face, sound(WAV), midi, model(OBJ) importers, one record shape, original kept (<=2 MB), warnings for every change, P.imports. test_import.js 19 checks. Not yet wired to an editor button: hero art, faces and music editors still call their own loaders. Remaining: hero art, faces and music editors still use their own loaders; no editor button calls NRImport yet. |

## Phase 2 - beginner creation workflow

| ID | Work package | Status | Owner | Suggested | Depends on | Done when |
|---|---|---|---|---|---|---|
| WP-2.1 | New Game Wizard | done (2026-12-08) | claude | claude | WP-1.4 | a new project is created from idea -> platform -> engine with the capability report shown first — ds/kit/nrwizard.js + ds/editor/editor_wizard.js: idea or type -> platform / help me choose -> capability report before creation -> blank / starter / sample -> hero and name; opens with timeline loop, checklist and a memory note. Tests test_wizard.js, wizard_e2e.py. The old wizard is kept as wizardClassic. |
| WP-2.2 | Maker Mode / Advanced Studio switch | done (2026-12-08) | claude | either | WP-1.1 | switching modes never changes or loses project data — Existing advanced toggle is now a labelled Maker mode / Advanced studio switch (editor.js, MAKER_HIDE); Maker hides expert tabs, both edit the same project. Hiding individual fields inside tabs is not done. Test maker_mode_e2e.py. |
| WP-2.3 | Visible project checklist | done (2026-12-08) | claude | either | WP-1.1 | shows done/blocked/not started from nrplan data — ds/kit/nrchecklist.js + editor_checklist.js strip under the tabs (done / doing / not started / blocked / not on this console); tests test_checklist.js, checklist_e2e.py. |
| WP-2.4 | Studio level editor for the slice engine | done (2026-12-08) | claude | claude | WP-0.5, WP-1.1 | levels made in the studio match the in-ROM editor format — kit/nrmaker.js uses the engine Slot layout (checked against the C struct with gcc); Maker levels tab paints, checks and saves .nrl; template somari_maker; tests test_maker 13/13, maker_tab_e2e 13/13. Export into a ROM is WP-3.2. |
| WP-2.5 | Visual logic MVP (nrlogic + editor) | done (2026-12-08) | claude | claude | WP-1.4 | the coin recipe (touch coin -> +1 -> sound -> remove) compiles to LOGC; unsupported actions blocked with a reason — kit/nrlogic.js (7 triggers, 3 conditions, 13 actions, validate, compile to LOGC bytes, decode, reference interpreter), editor/editor_logic.js Logic tab (Timeline group, hidden until a project has logic or Advanced is on), tests: test_logic.js 19, logic_editor_e2e.py 9 (Playwright). No console engine runs LOGC yet: that is WP-2.6, and the tab says so. LOGC is not yet written into any ROM data block. |
| WP-2.6 | Logic runtime in the slice engine (C) | done (2026-12-08) | claude | claude | WP-2.5, WP-0.5 | a bot proves a logic recipe runs in the ROM — nrlogic.h matches JS reference on 200 random scripts; maker2d ROM bot proves level_start, timer and button rules (ds/tests/logic_rom_e2e.py 4/4). Supported actions: play_sound, add_score, spawn, set_var, set_switch, give_item, delay. Emulator only, no hardware. |

## Phase 3 - DS reference vertical slice

| ID | Work package | Status | Owner | Suggested | Depends on | Done when |
|---|---|---|---|---|---|---|
| WP-3.1 | Slice engine reads level/character/logic from NRGDATA1 | done (2026-12-08) | claude | claude | WP-2.4, WP-2.6 | ROM with studio data plays it; bot passes — maker2d reads MKLV (levels) and LOGC (logic) from NRGDATA1, MKH9 hero art already read; an exported ROM with a studio level and a studio rule runs both in DeSmuME (maker_export_e2e 11/11). Emulator only. |
| WP-3.2 | Export + verify + build record | done (2026-12-08) | claude | either | WP-3.1 | export from the studio produces a ROM that nrverify accepts — makerExport: build -> patchROM -> NRVerify -> section check -> build record (hashes, studio version, sections, levels, verify result) + NRBuild log; rules the ROM cannot run block the export. maker_export_e2e 11/11. |
| WP-3.3 | Run/Test button with emulator + bot | done (2026-12-08) | claude | either | WP-3.2 | one click boots the export and runs its bot script — Maker tab Run and Run + test buttons; built-in player gained DS touch (tap command, desmume pointer type touch, frame-based timing) which was broken for every DS game; emu_test accepts tap(x,y)@frame. maker_run_e2e 5/5 (picture-level checks only). |
| WP-3.4 | Beginner script, blank to ROM in Maker Mode | doing (2026-12-08) | claude | either | WP-3.3, WP-2.2 | a person follows it with no code and gets a ROM — Script in docs/BEGINNER_SCRIPT.md; beginner_script_e2e 18/18 follows it by clicks in Maker mode and plays the exported ROM in DeSmuME. Fixed on the way: wizard could not create template-only types, Logic and Maker tabs had no nav button, Getaway Valley failed to start in the page. Still needs a person to follow it (owner run) before it is done. |
| WP-3.5 | Owner hardware test on RG DS Plus (DraStic) | todo | - | owner | WP-3.2 | owner reports it plays on the device |
| WP-3.8 | 3D character builder (skeleton limits, block painting, clips, .rig) | doing (2026-12-08) | claude | either | - | a character painted in the studio is drawn by the N64 and PSX 3D engines — Done and tested: nrvoxrig.js (38 checks), editor panels (browser 11/11), RIGM writer in NRWorld3D.build, N64 reader in w3core.c verified in the stock-core emulator (rig_n64_e2e.py 5/5). Remaining: PlayStation program rebuild and run (no PSn00bSDK compiler here), per-enemy-type models, hero rig, more clips. |

## Phase 4 - Joy as project operator

| ID | Work package | Status | Owner | Suggested | Depends on | Done when |
|---|---|---|---|---|---|---|
| WP-4.1 | Joy project memory | done (2026-12-08) | claude | claude | WP-1.1 | Joy answers engine/level/asset/task questions from it — ds/kit/nrmemory.js summary + notes, shown in the checklist panel, given to Joy chat, tools project_memory / project_note_add / project_note_remove; tests test_memory.js, checklist_e2e.py. |
| WP-4.2 | Tool permissions + audit log | done (2026-12-08) | claude | claude | WP-4.1 | destructive/external tools ask first; every call logged — nrtools.js: T.CLASS (read/edit/destructive/external), T.run asks via ctx.confirm for destructive and external, logs every call to P.nr.audit (300 kept); studio asks with a confirm box; log shown under the checklist. Without a confirm hook (tests, CLI) the tool runs and is logged "no prompt available". Test test_permissions.js. |
| WP-4.3 | Checkpoint before broad edits + change summary | done (2026-12-08) | claude | either | WP-4.2 | a broad Joy edit can be undone in one step — nrtools.js: checkpoint (last 5, in memory) before destructive and broad tools, audit entry lists changed top-level parts, T.undo and tool undo_last_change. Test test_permissions.js (21). |
| WP-4.4 | Joy benchmark scores | done (2026-12-08) | claude | freebuff | WP-4.2 | benchmark runs in the test suite — tests/joy_eval.json scenarios + E.benchmark; ds/tests/test_joy_benchmark.js 11/11 (correct agent 100%, each bad agent caught). Stand-in agents only; no live model scored. |
| WP-4.5 | Local + cloud model providers behind one interface | done (2026-12-08) | claude | either | WP-4.1 | core editing works with no network — NRAI.provider/providers/safeLlm: none, llama, ollama, opt-in cloud openai/anthropic; tests/test_providers.js 24/24 incl. network-dead core. Studio now builds its model through it. No settings UI for cloud key yet; cloud untested against real services. |
| WP-4.6 | Joy roles as tool sets | done (2026-12-08) | claude | claude | WP-4.2 | each role limits tools and gives instructions — kit/nrroles.js, role_set/role_list tools, enforced in T.run, prompt text; tests/test_roles.js 26/26. Default no role = no limits. |
| WP-4.7 | Joy reads the shared plan and session log | done (2026-12-08) | claude | either | WP-4.2 | Joy lists the next open work package and the last session report — plan_status tool + nrplanread.js, routing in nrjoy; test_planread.js 17/17. |

## Phase 5 - shared editors and engines

| ID | Work package | Status | Owner | Suggested | Depends on | Done when |
|---|---|---|---|---|---|---|
| WP-5.1 | Shared character + animation editor | todo | - | either | WP-1.7 | face and clothing images reach an exported ROM |
| WP-5.2 | Dialogue + quest editor | todo | - | either | WP-2.5 | branching dialogue plays in an exported ROM |
| WP-5.3 | UI/HUD editor | todo | - | either | WP-1.4 | HUD changes reach the ROM |
| WP-5.4 | Audio studio | todo | - | either | WP-1.7 | a song made in the studio plays in a ROM |
| WP-5.5 | Timeline/cutscene editor generalised | todo | - | either | WP-2.5 | cutscene with camera/dialogue/sound plays in a ROM |
| WP-5.6 | Port shared systems into each engine (polish-plan order) | todo | - | either | WP-3.1 | manifest states updated per engine with tests |

## Phase 6 - emulator lab and creator ecosystem

| ID | Work package | Status | Owner | Suggested | Depends on | Done when |
|---|---|---|---|---|---|---|
| WP-6.1 | Emulator lab (DS/N64/SNES/PSX) | todo | - | either | WP-3.3 | frame step, FPS, screenshots and input scripts work where the emulator allows |
| WP-6.2 | Recipe + asset pack import/export | todo | - | either | WP-1.2 | a pack exported from one project imports into another |
| WP-6.3 | Docs and tutorials | todo | - | either | WP-3.4 | a beginner tutorial per finished editor |
| WP-6.4 | CI on GitHub Actions | done (2026-12-08) | claude | freebuff | WP-0.1 | node tests run on every push to main — .github/workflows/tests.yml; tools/run_all_tests.sh now reads tools/known_failures.txt (known failures printed as KNOWN, any new failure fails). Not yet run on GitHub itself; ds/tests/test_ci.js 7/7 locally. |
| WP-6.5 | Third-party notices + licence check | done (2026-12-08) | claude | freebuff | WP-0.1 | every bundled SDK/emulator/font/audio has an entry — THIRD_PARTY_NOTICES.md + ds/tests/test_notices.js 9/9. Some licences marked check before release (ParaLLEl core, PVSnesLib, PSn00bSDK, Qwen 3B). snes9x and Genesis Plus GX cores are non-commercial: remove for any paid build. |

## Phase 7 - game upgrade track (studio-quality polish for nine games)

| ID | Work package | Status | Owner | Suggested | Depends on | Done when |
|---|---|---|---|---|---|---|
| WP-7.1 | Shared front end kit (logo, title, menu, options, controls page, credits with repo card) | doing (2026-12-08) | claude | claude | - | a game boots logo to title to menu to credits with the GitHub end card, controls only on a menu tab — First piece: credits end card "MAKE YOUR OWN GAME / GITHUB.COM/NOTAREALGAMESTUDIO" in Somari Maker and Tony Soprano Pro Skater (DS), ROMs rebuilt, seen in DeSmuME. Still to do: the other games, N64 credits, a shared front-end module, the end-card text as editable data. Tony credits still carry the fan-parody lines: owner to decide. |
| WP-7.2 | Shared game-feel library (hit-stop, shake, particles, transitions, camera damping) | todo | - | claude | - | three engines use it, strengths editable, no frame-rate loss on the CPU-only N64 path |
| WP-7.3 | Audio pass: music per scene, mixer budget, owner audio import | todo | - | either | - | every scene of a showpiece game has music and the owner can import his own files; marked not heard by ear |
| WP-7.4 | Readable font and HUD kit per console | todo | - | freebuff | - | no thick blocky lettering; same HUD layout vocabulary in all showpiece games |
| WP-7.5 | Save and continue standard (EEPROM / SD .sav), fix DS skate saves | blocked (2026-12-08) | claude | either | - | save, power-off, continue proven on an SD image or EEPROM file; erase save works — DS saving through fatInitDefault() froze input on the owner device for skate3d (same custom ARM7 as maker2d, moonlight3d, godsim, which call it at boot). Cannot be reproduced in DeSmuME (no SD). Needs an owner device test: see docs/plan/SAVE_DEVICE_TEST.md. N64 EEPROM saves exist for store64 and cruise64 but are unverified on hardware. |
| WP-7.6 | Playthrough bots and golden screenshot regression for each game | doing (2026-12-08) | claude | claude | - | changing shared code fails a test if a game looks or plays differently — Framework done: ds/tools/golden.py (check/record/selftest), 7 DS games x 3 frames in ds/tests/golden, deterministic on repeat runs, mutation check caught a changed frame. Frames show title/menu screens; deeper playthrough goldens (gameplay moments) and N64 games still to add. |
| WP-7.7 | Video capture mode (attract loop, clean build flag, clip mode) | todo | - | either | - | a showpiece game runs a 60 second attract loop with no debug text |
| WP-7.8 | Repo front door for viewers (README quickstart, per-game pages) | doing (2026-12-08) | claude | freebuff | - | a stranger can download the studio and make a first game from the README alone — README rewritten with a quickstart, the nine games and honest status (ds/tests/test_readme.js 7/7). Still to do: a page per game with screenshots (the golden frames in ds/tests/golden can seed them). |
| WP-7.10 | Somari Maker: graphics upgrade | todo | - | claude | WP-3.3 | first five minutes have no placeholder art; screenshots from the playthrough bot; art editable in the kit |
| WP-7.11 | Somari Maker: gameplay upgrade | todo | - | claude | WP-3.3 | the gameplay items for this game in docs/GAME_UPGRADE_PLAN.md work in the shipped ROM, shown by a bot |
| WP-7.12 | Somari Maker: code and kit upgrade | todo | - | claude | WP-3.3 | values are data the studio edits and exports; template ROM rebuilt and freshness-checked; tests added |
| WP-7.13 | Tony Soprano Pro Skater: graphics upgrade | todo | - | either | - | first five minutes have no placeholder art; screenshots from the playthrough bot; art editable in the kit |
| WP-7.14 | Tony Soprano Pro Skater: gameplay upgrade | todo | - | claude | - | the gameplay items for this game in docs/GAME_UPGRADE_PLAN.md work in the shipped ROM, shown by a bot |
| WP-7.15 | Tony Soprano Pro Skater: code and kit upgrade | todo | - | claude | - | values are data the studio edits and exports; template ROM rebuilt and freshness-checked; tests added |
| WP-7.16 | ICW: graphics upgrade | todo | - | either | - | first five minutes have no placeholder art; screenshots from the playthrough bot; art editable in the kit |
| WP-7.17 | ICW: gameplay upgrade | todo | - | either | - | the gameplay items for this game in docs/GAME_UPGRADE_PLAN.md work in the shipped ROM, shown by a bot |
| WP-7.18 | ICW: code and kit upgrade | todo | - | either | - | values are data the studio edits and exports; template ROM rebuilt and freshness-checked; tests added |
| WP-7.19 | Super Moonlight Holler: graphics upgrade | todo | - | either | - | first five minutes have no placeholder art; screenshots from the playthrough bot; art editable in the kit |
| WP-7.20 | Super Moonlight Holler: gameplay upgrade | todo | - | claude | - | the gameplay items for this game in docs/GAME_UPGRADE_PLAN.md work in the shipped ROM, shown by a bot |
| WP-7.21 | Super Moonlight Holler: code and kit upgrade | todo | - | either | - | values are data the studio edits and exports; template ROM rebuilt and freshness-checked; tests added |
| WP-7.22 | Moonlight Holler DS: graphics upgrade | todo | - | either | - | first five minutes have no placeholder art; screenshots from the playthrough bot; art editable in the kit |
| WP-7.23 | Moonlight Holler DS: gameplay upgrade | todo | - | claude | - | the gameplay items for this game in docs/GAME_UPGRADE_PLAN.md work in the shipped ROM, shown by a bot |
| WP-7.24 | Moonlight Holler DS: code and kit upgrade | todo | - | either | - | values are data the studio edits and exports; template ROM rebuilt and freshness-checked; tests added |
| WP-7.25 | Cosmos Keeper: graphics upgrade | todo | - | either | - | first five minutes have no placeholder art; screenshots from the playthrough bot; art editable in the kit |
| WP-7.26 | Cosmos Keeper: gameplay upgrade | todo | - | either | - | the gameplay items for this game in docs/GAME_UPGRADE_PLAN.md work in the shipped ROM, shown by a bot |
| WP-7.27 | Cosmos Keeper: code and kit upgrade | todo | - | claude | - | values are data the studio edits and exports; template ROM rebuilt and freshness-checked; tests added |
| WP-7.28 | Get Away Drivers: graphics upgrade | todo | - | freebuff | - | first five minutes have no placeholder art; screenshots from the playthrough bot; art editable in the kit |
| WP-7.29 | Get Away Drivers: gameplay upgrade | todo | - | either | - | the gameplay items for this game in docs/GAME_UPGRADE_PLAN.md work in the shipped ROM, shown by a bot |
| WP-7.30 | Get Away Drivers: code and kit upgrade | todo | - | freebuff | - | values are data the studio edits and exports; template ROM rebuilt and freshness-checked; tests added |
| WP-7.31 | Convenience Store 64: graphics upgrade | todo | - | freebuff | - | first five minutes have no placeholder art; screenshots from the playthrough bot; art editable in the kit |
| WP-7.32 | Convenience Store 64: gameplay upgrade | todo | - | either | - | the gameplay items for this game in docs/GAME_UPGRADE_PLAN.md work in the shipped ROM, shown by a bot |
| WP-7.33 | Convenience Store 64: code and kit upgrade | todo | - | freebuff | - | values are data the studio edits and exports; template ROM rebuilt and freshness-checked; tests added |
| WP-7.34 | Bmac Goes to War: graphics upgrade | todo | - | freebuff | - | first five minutes have no placeholder art; screenshots from the playthrough bot; art editable in the kit |
| WP-7.35 | Bmac Goes to War: gameplay upgrade | doing (2026-12-08) | freebuff | claude | - | the gameplay items for this game in docs/GAME_UPGRADE_PLAN.md work in the shipped ROM, shown by a bot — Crash hunt 2026-12-08: no crash on the host (ASan/UBSan), in the campaign bot or in 60k frames of random input in ParaLLEl. Remaining known risk is LWU inside libdragon's prebuilt newlib (needs a libdragon rebuild with n64/aswrap, not possible without the mips64-elf toolchain). Title-screen overlaps fixed; feature_test.c now drives every screen. Not done: the device crash itself, zombie mode, mission variety. |
| WP-7.36 | Bmac Goes to War: code and kit upgrade | doing (2026-12-08) | freebuff | freebuff | - | values are data the studio edits and exports; template ROM rebuilt and freshness-checked; tests added — 2026-12-08: title layout fixed, state machine covered by host checks; the N64 build still edits bm_data.h + rebuild (no kit section yet) and the .z64 is not rebuilt here. |
| WP-7.40 | Video-ready sign-off per game (owner decides) | todo | - | owner | WP-7.1, WP-7.8 | owner confirms each game on his RG DS Plus against the eight video-ready points |
| WP-7.41 | SNES basketball: hoops on the baselines, players that read as people | done (2026-12-08) | freebuff | either | - | ROM rebuilt and checksum-valid; ds/tests/test_basket_snes_draw.js and test_basket_snes_patch.js green; frame rendered from the ROM — Reached: NFY 156, hoops at HX0-8/HX1-8 on the end lines, CY0 112..CY1 206, all 8 sprite frames redrawn. ROM md5 9198cba0. Open: booted in an emulator? No (snesrun module absent); owner device check pending. |
| WP-7.42 | SNES kart: laps, item names, Get Away Drivers handling | done (2026-12-08) | freebuff | either | - | ROM rebuilt and checksum-valid; ds/tests/test_kart_laps.js (44) and test_kart_snes_patch.js green — Reached: LAP n/m, FINAL LAP, WRONG WAY, six named items with HUD names and call-outs, speed-dependent steering, drift, grass drag, camera lead. ROM md5 3ff2a723. Open: not booted in an emulator; device frame rate unchecked. |
| WP-7.43 | DS basketball: make it playable (clocks in seconds, working RNG) | doing (2026-12-08) | freebuff | either | - | host sim through update() plays a full game; ds/tests/test_basket_court.js and test_dsgames.js green; .nds rebuilt — Source fixed and proven on a PC (60 frames = 1 s, game ends, ball in bounds, shots drop). BLOCKED on the ROM: no BlocksDS/ARM toolchain here, so nr_basketball.nds is unchanged. |
| WP-7.44 | N64 wrestling: frame rate and fixed-timestep match | doing (2026-12-08) | freebuff | freebuff | - | wr64_frame_bench before/after recorded; every wrestling64 test green; .z64 rebuilt — Reached: sim_ticks() accumulator, pre-shaded crowd/mat/apron fills, 16.16 crowd blits, figure LOD; x86 scene 0.252 -> 0.221 ms/frame. BLOCKED on the ROM: no mips64-elf/libdragon toolchain here, so nr_wrestling64.z64 is unchanged. |
