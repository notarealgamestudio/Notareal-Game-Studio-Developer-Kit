# Handoff: Cruise 64 RDP rewrite, engine guide, ROM libraries, repo map
Date: 1 Dec 2026. Repo: https://github.com/notarealgamestudio/notareal-game-studio-developer-kit (branch main). Written for another AI taking over, so it explains the project rules first, then what was done, then where everything is.

## 1. Who and what
Steve (Traplord Skybaby) is building the **Notareal Game Studio Developer Kit**: an offline desktop game-making program (DS first, also SNES, PSX, N64, GB/GBC/GBA, NES) whose built-in AI learns from every ROM Claude built. Every game made is an engine for the kit.

## 2. Standing rules (follow them)
- **Report honestly.** He has been burned by false "tested" claims. Test targets: RG DS Plus on the stock OS and GammaOS (N64 through ParaLLEl). Never claim hardware speed that was not measured. Emulator numbers are labelled as emulator numbers.
- **Save credits:** work in big batches, send files once at the end, no unrequested extras, no test ROMs unless asked.
- ROMs must include source, be dissected into editable options (world, characters, cars, weapons...), have a complete storyline (no demos); DS/N64/PSX ROMs are 3D engines; every ROM starts with the NOTAREAL logo.
- Record every fix and step for the kit's AI (`ds/kit/nrknowledge.js` `F(...)` entries plus docs). No on-screen control hints; controls go in docs.
- The kit must let users do everything themselves, offline; Claude should not hand-build things users cannot edit.

## 3. What was done in this stretch (in order)
1. **Cruise 64 (N64 arcade racer, Cruis'n / Gran Turismo style)** was delivered earlier (commit bba80d8). 8 stages, 12-car data model, 8 racers, traffic, story, EEPROM save, procedural art and music.
2. User asked why it ran slowly. Cause: a CPU software rasteriser with slow libm and many polygons (about 4 fps in the emulator).
3. **RDP rewrite (approved by the user):** the renderer now draws through libdragon `rdpq` (N64 hardware rasteriser). New file `ds/engine/cruise64/source/rdp_backend.h`; shared logic stays in `render.h`; the old software path stays for host tests (`CR_RDP` flag in the Makefile selects the backend). About 12 fps in the same emulator. **Real hardware speed is not measured.**
   - Problems solved and recorded in `kit/nrknowledge.js`: inverted fog alpha (standard fog: shade alpha 1 = no fog), 4 KB TMEM limits (64x32 / 32x32 RGBA16 textures, sprites in row bands), `rdpq_tex_blit` limits (coords under 1024, width at most 1024, 8-byte aligned sources), pale smoke slabs (alpha 0.30, small puffs, drawn before the car), Makefile has no header dependencies (`touch source/main.c`), the `NRGDATA1` ROM patch trap (patch the copy with capacity 65536, not the code literal).
4. **Testing (emulator, parallel-n64 driven from Python, reading game state from the ELF):** boot, title, menus, car select, story card, countdown, race on stages 0, 2, 3, 5, 7 with fog/rain/snow/sprites/sky, HUD, pause, result, options changes, ending screen, patched data. Host: 8-stage bot races (`tests/test_cruise64.c`), 17 data checks (`tests/test_cruise64.js`), host screenshot build (`tests/cruise64_shot.c`).
   - **Bug found and fixed:** the ending screen text was wider than the 320 px screen. Fixed in commit ece243a.
5. **Docs for the AI:** `ds/docs/CRUISE64_ENGINE_GUIDE.md` (build steps, track-space design, all car physics numbers, race rules, rival AI, renderer, save, controls, reuse recipes) plus `ds/docs/N64_CRUISE64.md` (data format, testing status). Knowledge entries: `racer-track-space-physics`, `racer-rival-ai-rubberband`, `racer-track-from-pieces` and the RDP ones. `ds/docs/ENGINES.md` updated. Rebuilt ROM at `ds/engine/cruise64/nr_cruise64.z64` (commit 0148f3d).
6. **ROM library zips added** to `ds/library/rom_libraries/` (commits 99d1e6e, 606a1b1, 6d0fa29): v0.9 (early, 19 Nov), v0.14 (newest full, 23 Nov, 767 ROM-source files), v0.17 (latest incremental, dev kit v1.5; needs v0.14 for ROM sources). Not unzipped; nothing in the app reads them yet.

## 4. Not tested / open
- Real hardware (RG DS Plus) speed and behaviour; power-cycle save persistence; the "erase save" option; sound by ear.
- Convenience Store 64: the red band at the bottom was fixed on 2 Dec 2026 by switching to the 32-bit display (`engine/fbtest` mode 6; `n64/nr_present32.h`; the store build can blit with the RDP; Joy: `n64-16bit-display-misdecode`; not re-observed in the emulator). DS games reported with no floor tiles (not worked on in this stretch).
- Cruise 64: no editor tab in the kit yet, car models are boxy, adaptive quality thresholds are untuned on hardware.
- The user is testing the Cruise 64 ROM on the device now; wait for his report before changing performance settings. If slow: lower the `DRAWSEG` start in `start_race` (`main.c`) or traffic count.
- Next planned: make each working engine into a full designed game (the user names a style/reference per engine); PSX Mr. Domino level; improve skate engines (DS and N64 Tony Soprano games).

## 5. Repo map
**Top level**
- `AGENTS.md`, `README.md` - read first.
- `ds/` - the main Dev Kit (everything below).
- `docs/` - project-wide docs: AI_DEVELOPER, ARTIFICIAL_LIFE, ART_STYLES, AUDIT, DS_DEVELOPMENT, EMULATORS, ENGINE_REGISTRY, ENGINE_RULES, FOUR_GAME_HANDOFFS, GAME_IDENTITY, SELF_LEARNING, SIGIL_STUDIO.
- `downloads/` - the Windows desktop app zip, split into `.part0-2` (see its README to reassemble).
- `mini/` - mini engines per console: `gb/ gba/ nes/ n64/ psx/`, `src/`, `tools/`, `build_modes.sh`.
- `n64/` - N64 shared build bits: NOTAREAL IPL3 boot logo (`ipl3_notareal.*`, `notareal_splash.*`, `nr_logo.png`), `libdragon_compat.patch`, `notareal.mk`, `mkpatch.sh`, `finalize.py`, `compat_scan.py`, `crashmsg.py`, `fbshot.py`.
- `psx/` - shared PSX bits (`notareal_psx.*`, `elf2exe.py`, `make_assets.py`).
- `snes/` - SNES games and engines: `games/`, `kart/`, `basket/`, `side2d/`, `tests/`.
- `tools/` - top-level scanners: `romscan.py`, `motionscan.py`, `motionbuild.py`, `raw2png.py`, `unecm.py`.

**`ds/` (Dev Kit)**
- `README.md`, `HANDOFF.md`, `STATUS_AND_REMAINING.md`, `AUDIT_CHECKLIST.md`, `VERSION` - status files (an older handoff already exists in `ds/HANDOFF.md`; this file is the newer addendum).
- `engine/` - one folder per game engine / ROM source:
  `cruise64` (N64 racer, this session), `wrestling64` (N64 wrestling, with `psx/` port), `wrestling` (DS ICW), `skate3d` (DS skate), `skate64` (N64 skate), `world3d`, `w3soft`, `godsim`, `kart`, `monrpg`, `fight`, `puzzle`, `side2d`, `basketball`, `bracelet`, `sigil`, `gb_moonlight`, `arcade`, `arm7`, `_autotest`. Each has `Makefile`, `source/`, usually `data/` and the built ROM.
- `kit/` - the JavaScript data models, validators and ROM writers (`nrcruise64.js`, `nrwrestling64.js`, `nr3d*.js`, `nrfight.js`, `nrai.js`, `nrknowledge.js` = the AI's fix/knowledge database, and many more).
- `docs/` - engine docs: `AI_KNOWLEDGE.md`, `ENGINES.md`, `ENGINE_INVENTORY.md`, `N64_CRUISE64.md`, `CRUISE64_ENGINE_GUIDE.md`, `N64_WRESTLING.md`, `CONVENIENCE_STORE_64.md`, `TONY_SOPRANO_SKATER_FIXES.md`, `SKATE_UPDATE.md`, `ICW_FIXES.md`, `EMULATORS.md`, `BRACELETS.md`, `SIGIL.md`, `W3SOFT.md`, `KORG_DATA.md`, audits.
- `tools/` - build and generator scripts: `gen_cruise64_defaults.js`, `make_ai_knowledge.py`, `make_code_db.js`, `make_library.py`, `make_source_library.py`, `scan_new.js`, `n64run.py` (headless N64 test runner), `dsrun.py`, `emurun.py`, `devkit.js`, CLI tools.
- `tests/` - host and emulator tests (`test_cruise64.*`, `cruise64_shot.c`, `test_wrestling64.*`, many `*_e2e.py`).
- `library/` - data the AI reads: `code_db.json` (scanned ROM code database), `library.json`, `measured_motion.json`, `body_proportions.json`, `korg_ds10_m01.json`, `assetpack/`, `backgrounds/`, `sprites/`, `tiles/`, `styles/`, `sfx/`, `songs/`, and **`rom_libraries/`** (the three source-library zips + README).
- `editor/`, `launcher/`, `platform/`, `presets/`, `shared/`, `examples/`, `artifacts/`, `icw_source/`, `arm7/` - the desktop editor/launcher, platform glue, genre presets, shared code, examples, built artifacts and the ICW DS source. (Not modified this stretch; check their own READMEs.)

## 6. How to build and test Cruise 64
```
export N64_INST=/opt/libdragon PATH=/opt/libdragon/bin:$PATH
cd ds/engine/cruise64 && make          # touch source/main.c after editing any header
gcc -O1 -Ids/engine/cruise64/source -o t ds/tests/test_cruise64.c -lm && ./t
node ds/tests/test_cruise64.js
```
Emulator runner: `ds/tools/n64run.py` (parallel-n64 core, angrylion RDP); read game variables from the ELF (`S` struct: mode at 0, stage at 16, frame counter at 28; modes TITLE 0, MENU 1, CARSEL 2, STAGESEL 3, CARD 4, RACE 5, PAUSE 6, RESULT 7, OPTIONS 8, ENDING 9). Button taps are flaky: loop until the mode variable matches.

## 7. Git workflow note
The local checkout used by Claude was stale; pushes were done with git plumbing against a fresh `git fetch origin main` (read-tree, hash-object, update-index, write-tree, commit-tree, push `C:refs/heads/main`). Always start from the fetched upstream copy of any file you edit. Commits end with the Co-Authored-By and Claude-Session lines.
