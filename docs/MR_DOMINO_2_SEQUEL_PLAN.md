# No One Can Stop Mr. Domino 2 — Detailed Sequel Plan and Improvement Roadmap

Date: 2026-12-25. Author: Freebuff. Companion to `docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md` (the evidence
base). This is the working plan: what the sequel is, what is wrong or missing in the current build,
how to fix it, and the order to build the rest.

### 0.0 Seven-stage sequel campaign in the engine (26 December 2026)

`games_source/mr_domino_2_psx` now plays the seven new stages of section 5 in place of the original six: The
Giant Library, Toy Store, Diner Kitchen, Video Arcade, Beach Boardwalk, Train Station and the three-part Domino
Factory. The rules engine stays the decoded original (run/lay/lap bump, chain, stamina, hint and floor tiles,
trick switches with refunds and cutscenes, optional switches, branches, intruder stumble, continues, pause,
ranks, save/card UI, multi-part stages). Each new stage reuses a matching original disc asset set and its scaled
scenery because new themed art, music and movies are not built yet. Save format version 2 stores seven stages.
`node ds/tests/test_domino2.js` passes 324 checks.

### 0.0.1 Stage editor (26 December 2026)

`games_source/mr_domino_2_psx/editor/index.html` is a standalone no-code stage editor for the real
`stages/stage*.json` schema (open it through any static HTTP server, for example
`python3 -m http.server` from the repo root, then browse to the page). It bundles the seven current stages and
has a palette for required/optional trick switches, all eleven floor tile kinds, the intruder patrol, branch
routes with fork/join and waypoints, and scenery props, plus full inspectors for loop shapes, heights, stage
card numbers/ranks/rivals/assets and multi-part stages. It has top-down drag/click placement with the same
track geometry as `tools/make_track.py`, undo/redo, live validation matching `tools/stage_data.py` and
`tools/make_track.py`, and JSON export/import/copy. `tools/make_editor_data.py` regenerates its bundled stage
data (`--check` passes) and `ds/tests/test_domino2_editor.js` passes 78 checks. Export still feeds the
generators and PSX rebuild by hand; in-studio one-click stage build remains open.

### 0.0.2 Own stage art, visible road and domino-place lights (26 December 2026)

After the owner tested the ROM and reported that Dom still left the track, that the domino-place spots were not
clear (in the original they are like flashing lights), that the seven stages only showed slightly recoloured
original art, and that stage 1 still opened at Fat Tony's Casino, `tools/gen_stage_art.py` now builds a complete
own art set for each of the seven stages: a 4 x 16-colour palette bank, 4-bit texture pages, floor tiles and
kerbs, a continuous floor slab under the whole course with low kerb walls (plus floor ribbons on raised branch
routes), 7-9 scenery props and one gadget model per trick switch. Stage 1 is the QUICK MART with its own words
(tricks SODA TOWER, REGISTER JACKPOT, CART RUN, SLUSHIE GEYSER, FIREWORKS, ICE CREAM FREEZE, BARCODE SCAN;
branch STOCKROOM DETOUR; rivals SODA, CHIPS, MILK, CEREAL, CART, TILL, SLUSH, DONUT, PIZZA, COFFEE); stage 7
has its own files in `STG6/` (FLR7, PRP7, S70-73, S7Y, PAL7). The engine draws a flat road strip with coloured
rails along every route (main loop and branches) and flashes every domino-place spot: a pulsing floor square
and a bouncing camera-facing diamond (gold = required, cyan = optional, green = armed). The disc was rebuilt on
26 December 2026 (7,039,536 B, md5 `55cee548737c0fe862b1415ace368652`) and shipped as ROM pack 26d; the host
harness passes 324 checks and the stage editor data was regenerated. Still open: music, movies, and seeing the
new art on screen.

### 0.0.3 Trick cutscene chain reaction and combos (26 December 2026)

Owner: the original's cutscene after a domino on a flashing tile is knocked down makes the next row fall at the
next flashing tile, so a level's tricks chain in one go for combo points. Built: a marked chain spot is a domino
on a trick switch pad or on a hint tile; when a trick fires, the cutscene (160 frames, camera cut at frame 112)
first shows the gadget's own reaction beside its pad (new stage JSON `fx`: hop, topple, spin, slide, burst, rise,
swing - one per trick, `Cutscene reaction` in the editor), with a flash ring, spark fan and a reaction trail along
the course; from frame 112 it cuts to the next standing marked domino and leans its row over (up to 12 dominoes),
and at the end (or START skip) the row drops, the dominoes in between are toppled, the chain jumps there and the
next trick fires in the same chain. A gap links to the next standing marked domino while one is left and stops
only when none is. HUD: trick name, COMBO Xn, bonus, CHAIN REACTION TO <next trick>! / THE HINT TILE!, next
trick's value. Every stage part has the planned switch count (7/5, 8/6, 9/7, 9/7, 9/7, 10/8; factory 5/5, 5/5,
4/4), so one domino per main flashing pad and one bump clears a part in one go (host test 13c proves it for all
9 parts; the Toy Store's optional branch SPINNING TOP is still chained by the bot run). Disc 7,044,240 B md5
`590e8035f4d2729e2a68992002e1e9f9`, pack 26e. Not seen on screen: no PSX emulator here.

### 0. Status (second build, 25 December 2026)

Done and host-tested (281 checks in `ds/tests/test_domino2.js`): R1 per-stage trick counts and required counts
(5 / 7 / 5 / 5+2 / 8+2 / 4), R2 hint tiles, R4 per-switch refunds, R5 the ROM rank ladder (6 x 8 thresholds,
TOWN..UNIVERSE), R6 results (PLACE from the rival scores, NUMBERS LEFT, `YOU ARE THE BEST IN/ON THE ...`,
`RANK IN THE ...` on a new best; name entry still open), R7 one patrolling intruder per stage (stumble for a
second, no death; unselected-character intruders still open), R8 continues (3 a new game, spent on GAME OVER,
none -> title) and the pause menu RESUME/RESTART/RETIRE, R9 character speed/breath traits and the original
unlocks (Bruce/Pierre/D-M-?0, lock skip on the select screen), R10 pause flow (HURRY UP text still open),
S2 official titles and counts (Stage 2 = SHOP TILL YOU DROP, real switch counts, positions still ours),
F2 ranking for all six stages with their 10 ROM rival scores + YOU and LEFT/RIGHT stage switch (rival names for
stages 2-6 are placeholders), F3 lay-button remap (ANY FACE / CROSS / CIRCLE / SQUARE / TRIANGLE; full
five-button map still open), F4 memory card FORMAT / SAVE / LOAD / OVER WRITE with confirmation and the
original's messages, F5 how-to text, B1 the save block (`src/save.h`, `BASLUS-DOMINO2`, one 8 KB block, sum
checksum), B2 the card I/O through the card's own 128-byte sectors (BIOS card calls on the console; in-memory
card in the host harness) and T5 the harness growth. Seen in pcsx_rearmed (HLE BIOS): the new menu, per-stage
ranking, the memory-card screen with FORMAT confirmation, SAVE -> DATA EXISTS ON MEMORY CARD, LOAD and the CONTINUE
row on the menu. NOT verified: a real card on the RG DS Plus, save persistence across emulator runs (HLE card is
in memory), the new rules in the emulator (host test only), sound by ear.

Still open: R3 scoring/gauge tuning, R7 character intruders, R11 timer hook, S1 stage JSON + generator, S3 real
switch/tile placements, S4 alternate routes, S5 stage mechanics and the three-part Stage 6, S6 camera, S7 runtime
palettes, S8 jump tiles, F1 attract/OPENING row, ranking name entry, A1-A6 music and movies (XA/STR pipeline,
track production, engine players), T1-T4/T6/T7 (manifest build, art/model writers, overlay disassembler, no-code
editor, emulator scripts, performance), M8 the seven new stages, M9 endings/staff/balance, M10 the RG DS Plus
playthrough.

### 0.1 Second update (25 December 2026, same day): M1 data foundation

- Stage data moved out of `main.c` into `stages/stage01.json`..`stage06.json`: card text, loop (rect or waypoints,
  rotate_to, height knots/list/const), CD asset names, VRAM/character-sheet placement, prop indices, supply, trick
  switches (name, s, lat, prop, refund, required), 10 floor tiles (kind recover/reset/accel/decel/hint), intruder,
  8 rank thresholds and the 10 rivals (name + score per stage).
- `tools/make_track.py` now reads the JSON loops (and checks that tricks, tiles and the intruder patrol fit on the
  loop) and writes `src/tracks.h`; the regenerated tracks.h is identical to the old one apart from its header line.
- New `tools/stage_data.py` validates every field (text the 5x7 block font can draw, 8.3 asset names, counts,
  required flag, rising ranks, descending rivals) and writes `src/stages.h`: NSTAGE/MAXGAD/NTILE, RANKWORD,
  RANK_THR, RIVAL_NAME[NSTAGE][10] (one row a stage), RIVAL_SCORE, OBS, STn_GAD, STn_TILE and STAGES. Both tools
  have `--check`; `ds/tests/test_domino2.js` runs both, and the harness checks rival names and switch flags.
- `main.c` keeps only the types (`gad_t`, `tile_t`, `stage_t`) and `#include "stages.h"`; the ranking screen uses
  `RIVAL_NAME[rank_stage][i]`. Host test 291 pass, 0 fail.
- M4 slice: OPTION gained the `OPENING` row (fifth row, purple): X replays the in-engine opening cinema and returns
  to OPTION on skip or at its end. Seen in pcsx_rearmed (OPTION with five rows, OPENING selected, the opening
  replaying). The title attract loop is still open.
- ROM rebuilt: ISO 7,970,928 B, md5 e645002e29edbdcc5f5746d2e2b283bf, EXE 505,856 B; private copy updated.
- Next: S3 (decode real switch/tile positions, RE-1 overlay tool), S5 stage mechanics, S6 camera, R7 character
  intruders, F2 name entry, then audio (M5) and movies (M6) spikes.

### 0.2 Third update (25 December 2026, same day): M3 overlay decoder, stage 1 start and tiles

- New `games_source/mr_domino_2_psx/tools/overlay_dis.py` (pure Python, no capstone, no disc files in the repo):
  reads a stage overlay `STAGEnn.BIN` loaded at 0x800C2000 (file offset = VA - base). It reads the header
  (u32 gadget count, error strings, the count handler stubs `j tail; addiu s1, zero, K` and each K score),
  finds the init calls to the six EXE helpers (0x80017424 switches, 0x80016714 floor boards, 0x80018e64 props,
  0x80019080 actors, 0x80014ec8 start, 0x8002cc50 settings), takes their arguments from the instructions
  before each call and its delay slot, and decodes the tables: switch cells, board (w, h) + 32-bit cells,
  props, actors, start, and the 119-node lane grid with the 8 anchor records that follow it. Options: `--check`,
  `--maps`, `--switches`, `--props`, `--anchors`, `--json`, `--selftest` (synthetic overlay, run by the host test).
- `STAGE01.BIN` decodes to: 5 switches as floor board cells (map, col, row) = (2,1,7), (4,19,3), (7,2,1),
  (9,13,2), (10,3,2) with icon tiles 9/20/24/32/36 and scores 100/120/150/200/250; 11 floor boards with 835
  cells; start (-1250, 0, -1750) at map 0 cell (2, 9); 24 props, 4 actors; 119 lane nodes; 8 anchors (track
  points with a vector, `k1` and scale 512). `STAGE03/04` decode the same way (scores included); stages 2, 5
  and 6 use other init layouts and only partly decode.
- `stages/stage01.json`: `loop.rotate_to = [-1250, -1750]` moves the course start to the decoded start (the
  track arrays change; length stays 15776). The first 8 floor tiles are the 8 decoded anchor points converted
  to (s, lat) on the loop: (2880,150), (3936,171), (5984,-17), (7136,266), (10656,50), (11648,222), (13664,75),
  (14752,352). Tile kinds are our assignment (the overlay does not say which anchor is which kind) and 2 extra
  tiles fill the engine's NTILE=10. The 5 switches and the intruder keep their old track layout, re-based for
  the rotated start; the switch board cells cannot be converted to world yet because the board cell -> world
  placement table is still open (RE-1).
- Tests: host test 292 checks (a new check runs `overlay_dis.py --selftest`), 0 failed. The intruder position
  and the stage 1 switch name checks follow the new data.

### 0.3 Fourth update (25 December 2026, same day): board cell -> world, real stage 1 switches

- Board cell -> world, read from the original in pcsx_rearmed (per-frame world position + cell + pad trace):
  `world_x = X0[map] + 100*col`, `world_z = Z0[map] - 100*row`, 100 units a cell. Origins: map0 (-1450,-850),
  1 (-1650,-50), 2 (-1450,1450), 3 (-1450,2250), 4 (-650,2350), 5 (1350,2150), 6 (1950,1250), 7 (1850,550),
  8 (1350,-2150), 9 (-550,-2550), 10 (-1450,-2050). A plain lap walks maps 0-6; D-pad LEFT at the junction
  cells (cell bit 31 + pad 0x8000) takes maps 7, 8, 9 and LEFT then RIGHT (cell bit 30 + pad 0x2000) adds map
  10. `overlay_dis.py` carries the table (`BOARD_ORIGINS`, `cell_world()`, `--world`).
- `stages/stage01.json` switches are now the real ones on the loop: HIGH ROLLER 2496/100, ROULETTE SPIN
  6272/50, DICE ROLL 8480/50, CHIP TOWER 12800/75, LUCKY DICE 15200/281 (world points from the switch cells).
  The invented extra tile at (15000,-150) moved to (9600,-180) so it no longer disturbs the approach to LUCKY
  DICE. Tile kinds, the 2 extra tiles and the intruder position are still ours.
- Tests: host test 292 pass, 0 fail; `overlay_dis.py --selftest` and `--check` OK.

### 0.4 Fifth update (25 December 2026, same day): the real stage 1 tile kinds

- The 8 anchors are the camera rail, not tiles (EXE global `0x800909cc`; read only by the camera code at
  `0x8002d1c8` and its helpers). The real floor tiles are bits 19..22 of the board cells; the per-cell handler
  `0x800197d0` reads `(cell >> 19) & 0xf` and calls `0x80019b24` on it. STAGE01 has 30 special cells: 1 (9),
  2 (11), 3 (2), 14 (6), 15 (2).
- Kinds from the original's frame trace: 1 = accel (speed 7.5 -> 16.5 units a frame for about 40 frames),
  2 = decel (3.5 units a frame for about 120 frames), 15 = lap end (stop about 160 frames, then restart at the
  start cell). Not verified: 14 (slow 4.5, screen fade, timer freeze flag `0x2ecf`, SE 0xe) and 3 (sets
  `0x2cc0`, SE 0xd, child proc 1).
- `stages/stage01.json` tiles are 10 real cells converted to T1 (s, lat): the 9 accel cells and the decel cell
  4646/150 (map 4 (3,4)). NTILE is 10, so the other real cells, the goal cells and the kinds 3/14 are not in the
  JSON yet. `overlay_dis.py` has `tile_cells()`, `TILE_KINDS` and `--tiles`. Tests 9, 10 and 19 (recover,
  reset, hint) run on stage 2's list through `stage_data(n)`; host test 292 pass, 0 fail.

### 0.5 Sixth update (25 December 2026, same day): stages 2-6 overlays, the jama decode, stage 1 scenery

- `overlay_dis.py` decodes all six overlays (`--check` OK for STAGE01..06.BIN): header pointer runs of any
  length, no header-count vs switch-count rule, `world` only for maps in `BOARD_ORIGINS`, anchor bounds +-8000.
- Decoded per stage (switches / boards / props / actors / lane nodes / anchors / tile cells): 2: 7 (no scores)
  / 9 / 31 / 5 / 49 / 4 / 40; 3: 5 (300/100/150/200/250) / 11 / 38 / 4 / 22 / 10 / 6; 4: 9 (100..300) / 18 /
  51 / 8 / 81 / 24 / 74; 5: 10 (no scores) / 20 / 33 / 9 / 104 / 55 / 0; 6: 11 (no scores) / 24 / 34 / 11 /
  15 / 6 / 11 (values 6,7,8, not decoded). Details in `docs/MR_DOMINO_2_PLAN.md` §28. No board origins for maps 2-6, so
  the JSONs keep our switch and tile positions.
- Intruder / obstacle: the `0x80019080` actors are animated prop ids, not the obstacle. The jama is an overlay
  task (STAGE01 init `0x800c79d8`, state machine `0x800c7a6c`): 4 slot records at `0x800d3938 + (0x80..0x83)*0x50`,
  speed 370 (23.1 units a frame), position field 2150, active slot 0x82 (0x83 when `0x800b36b6` is 2); live it
  moved 2150 -> 2093 -> 2050 -> 1950 in 100-unit cell steps. Coordinate meaning and patrol: not decoded.
- Stage 1 props: `scenery` in `stages/stage01.json` = the 24 overlay props (x, y, z, model, angle, variant);
  `stage_data.py` emits `scen_t ST1_SCEN[]`; `main.c` `draw_world()` draws them. Host test 297 pass, 0 fail.

### 0.6 Seventh update (25 December 2026, same day): all 30 real stage 1 tile cells, kinds 3 and 14 decoded

- Kinds 3 and 14 decoded (`docs/MR_DOMINO_2_PLAN.md` §29): 3 = `stall` (walker stops about 50 frames, then runs
  on; `0x80015d80` zeroes the pending/banked chain points `0x3ff4`/`0x3ffc` and `0x2e92`, SE 0xd, event 1);
  14 = `drag` (speed about 30% for about 45 frames: 16.75 -> 4.5 u/f after fast entry, 7.2 -> 2.25 u/f after
  normal entry; `0x2e98` 1/2, `0x2e9a` 2/3, `0x2cc0` 4/5). The fade `0x2e94`, timer freeze `0x2ecf` and SE 0xe
  of the sixth update belong to 15 (lap end), not 14.
- `stages/stage01.json` tiles = all 30 real cells (9 accel, 11 decel, 2 stall, 6 drag, 2 goal). New engine kinds
  `stall`, `drag` and `goal` (marker only); `stage_t.ntile`, `NTILE` 32 cap. Host test 308 pass, 0 fail.

### 0.7 Eighth update (25 December 2026, same day): stages 2-6 scenery, rotation verified, the jama patrol measured, follow-up brainstorm

- Stages 2-6 scenery added (`stages/stage02.json`..`stage06.json`: 31, 38, 51, 33, 34 props from the overlays).
  Scenery rotation checked against the original's live RAM records: unchanged and equal. PSX build played into
  stages 2-6: their props show on screen. Host test 324 pass, 0 fail. Details: `docs/MR_DOMINO_2_PLAN.md` §30.
- JAMA patrol measured from the original's RAM: shown position 0x800d61a8 walks 1950..2150 in 100-unit legs of
  7 steps of 14.3 units (one step every 2 frames, 100 units in 14 frames, 7.1 units a frame), holding about 16
  frames at each end (2050, 1950); state 0x800d2ca8 1 = rising, 2 = falling; target 0x800d2cf0 1950/2050/2150;
  aim coordinate 0x800d2ce4 = walker's board cell coordinate, a move needs |cell - 0x2ce4| < 101.

**Follow-up brainstorm — how the sequel becomes recognisably *No One Can Stop Mr. Domino 2***

1. **Opening cutscene, pre-rendered, original style (the key item).** One `OPENING.STR` at 320×240, 15 fps,
   MDEC with XA stereo, about 45 s, like the official ROM's opening: offline-rendered CGI at high resolution,
   downscaled with the original's 15-bit dither look, warm wood / red / blue palette, low tabletop camera with
   strong perspective (ordinary places at giant scale), every domino hit on a "click" sound cue, music in the
   original's style, no speech. Storyboard: NOTAREAL splash → domino chain running through the Domino Factory
   → the giant press stamps a huge domino → tiles rain over the seven new places → the five characters drop in
   one by one → the camera lands on the giant library with the chunky logo card "NO ONE CAN STOP MR. DOMINO 2".
   The intro plays once on boot before the title, as in the original. Pipeline: `tools/mkstr.py` (frames and WAV
   to STR/XA; test playback with the strvideo spike first, M4/A2).
2. **Same cover-to-cover grammar.** Splash, opening, title (PRESS START), menu (START / RESTART / OPTION),
   OPTION, SCORE RANKING, character card, stage card (number, title, two-line tagline), result / rank screens,
   staff roll: same layout, fonts and colours as now, so the disc reads as the same series at first glance.
3. **Same functions, same numbers.** The original six stages faithfully remade (M3) *before* the new ones, then
   seven new stages in the same format (5-8 required tricks + extras, 8 tiles, one intruder, supply, 3-5 texture
   pages + one Y256 page, palette, card, music, trick cutscene). Keep the original's rules and values: lay modes,
   chain scoring, breath/stamina, continue count, the eight ranks TOWN..UNIVERSE and their thresholds, the five
   characters and their unlock rules. No new mechanics that the original does not have.
4. **Sequel identity anchors.** The logo in the original's style with a big "2"; the same five characters and
   their rivalry; the intruder (jama) in every stage; each stage an ordinary place at giant scale; the domino
   chain as the one verb. A short "The story so far" line on the menu background ties 1 and 2 together.
5. **Pre-rendered art set (one style guide).** Opening (45 s), one trick vignette per new stage (about 5 s
   each, shown when that stage's last trick fires), ending (30 s) and five character tags (5 s each), staff roll
   (60-90 s). One render setup, one palette and dither pass, one resolution/fps, all encoded by the same tool.
6. **Cutscene per trick in the original's manner.** The original marks every trick; keep the in-engine cue as
   fallback and upgrade the new stages' trick moments to the pre-rendered vignettes.
7. **Audio parity.** Extract the six original XA themes from the owner's disc for stages 1-6; compose seven new
   XA tracks in the same style for the new stages; keep the SE bank (chain clicks, COUNT/GO/CLEAR/FAIL); the
   SOUND MIXING screen with BGM / SE / VOICE bars, VOICE used for announcer lines only if recorded.
8. **Presentation parity.** 15-bit colour with dithering, HUD in the original's layout (PTS left, STAGE and DOM
   top, trick lamps, domino gauge), the original stage 6 as three parts (6-1, 6-2, 6-3), the same result and
   ranking tables; memory-card save and icon frames like the original.
9. **Before the cutscene work:** finish the open RE items (stage 2-6 board origins, gadget prop indices, jama
   patrol link at 370 versus 7.1 units a frame), the prop texture look (some stage 1 props draw as flat white),
   and the XA/STR playback spike. Then the opening cutscene first, as it sets the style for the rest.

---

## 1. Where the build is now (25 December 2026)

`games_source/mr_domino_2_psx` (PSn00bSDK 0.24, real owner-disc assets):

- **Working:** NOTAREAL splash; title; in-engine opening (910 frames); menu (START / RESTART Xn /
  OPTION); OPTION (SCORE RANKING, SOUND MIXING, BUTTON ASSIGN, MEMORY CARD — partly stubs);
  SELECT CHARACTER (5 real meshes), SELECT NUMBER (0–9 top/bottom, CDEF defaults), SELECT SPEED;
  six stages using the real floor tiles, props, texture pages, palettes and character sheet;
  run-and-lay closed loop, lap bump, falling chain, gap stops the chain, stamina, GAME OVER, 8 floor
  tiles per stage, 4 trick switches per stage with a 110-frame cutscene, results screen, pause;
  the original's SE bank on SPU (27 sequences, 29 samples); six-stage flow.
- **Size:** `main.c` 1,340 lines; `tracks.h` generated by `tools/make_track.py`; host test
  `ds/tests/domino2_host_dump.c` 591 lines, 188 checks pass.
- **Known gaps** (detail in §3):
  - Engine rules: 4 tricks every stage; no hint tiles; no obstacle intruders; no continue pool;
    pause has only RESUME/TITLE; scoring/rank/placing are placeholders; character speed traits and
    unlock gating missing; Stage 6 is one rooftop ring, not the original's three parts.
  - Stage data: courses are our own traced loops; switch/tile positions are our choices; props
    drawn from the original placement; runtime palette changes (`STAGEnn.DAT`) undone; Stage 2 title
    is ours ("SNACK AND CANDY SHOP"), not the original's "Shop Till You Drop".
  - Front end: ranking shows six hard-coded Stage 1 rivals; BUTTON ASSIGN is a HOW TO PLAY page;
    MEMORY CARD says "NO CARD"; no CONTINUE row; no attract/demo; countdown wording is plain 3-2-1.
  - Save: none.
  - Audio: no music (SE only); BGM/VOICE bars stored only. **Correction (this session):** earlier
    notes said mkpsxiso cannot put XA in the image. That is wrong: mkpsxiso 2.03 supports
    `<file type="mixed">` for CD-XA/STR files and `<track type="audio">` tracks; PSn00bSDK ships
    working `cdrom/cdxa` (XA audio) and `mdec/strvideo` (STR video + XA audio, using
    `psxpress.h`) examples. Music and movies are feasible; see §5 and §6.
  - Movies: no STR playback; opening is in-engine; no per-character endings; no staff roll.
  - Tooling: no stage-data source (constants live in `main.c`); no `png2th4` / `obj2tmd` /
    `mid2seq` / XA encoder; no no-code stage editor; `export_assets.py` / `CMakeLists.txt` /
    `iso.xml` list every asset by hand.
- **Not yet verified on hardware:** full six-stage playthrough in pcsx_rearmed (host bot only),
  Stage 4–6 cutscenes in the emulator, SE by ear, RG DS Plus.

---

## 2. What "done" means

The sequel is done when all of this is true:

1. **Rules match the original** (deep dive §4): run/lay/lap bump, hint-tile chain linking, per-stage
   required trick counts, trick refunds, stamina/tiles, obstacle intruders, continues, pause
   RESTART/RETIRE/EXIT, speed scoring, power gauge, trick multipliers, results with `NUMBERS LEFT`
   and `RANK IN`, the 8-rank ladder with real thresholds, per-stage best ranks.
2. **Characters:** five originals with their speed/breath traits; Mr./Miss at start; Bruce = beat
   the game; Pierre = County on all six/seven stages + beat; D△M•?0 = U.S. on all + beat; five
   distinct endings; unselected characters appear as intruders.
3. **Front end and save:** original flow with a CONTINUE row; working OPTION (SCORE RANKING for
   every stage with 10 rivals + YOU, SOUND MIXING live for BGM/SE/VOICE, BUTTON ASSIGN remap,
   MEMORY CARD save/load/overwrite/format, OPENING); 1-block memory card save that survives a
   reboot in pcsx_rearmed and on the RG DS Plus.
4. **Audio:** stage music, title/select/results/ending/staff music, SE (done), opening/ending audio;
   SOUND MIXING controls real levels.
5. **Cinematics:** opening, five character endings, staff roll, final ending (STR or good in-engine).
6. **Content:** the seven new stages of §7, each with 5–8 required tricks, extra switches, unique
   mechanics, music, card text, cutscenes, and tested clear paths; plus the original six stages at
   full fidelity (§4, M3) as the faithful base — or the owner's chosen alternative.
7. **Customisation (studio rule):** stage definitions live in editable JSON, generated into the
   ROM; a no-code stage editor page can change loop, tricks, tiles, numbers, text, music and
   characters and see the host preview; presets and undo/redo; tests guard the pipeline.
8. **Verified:** host harness green, scripted emulator runs per stage, and the owner plays the
   whole game start to finish on the RG DS Plus.

---

## 3. Improvements to what we already have (priority backlog)

Priority: **P0** = needed for a faithful original; **P1** = needed for the sequel's identity;
**P2** = polish. Size: S (one sitting), M (one session), L (several sessions). Every item lands
with the host harness extended in the same change.

### 0.8 Ninth update (26 December 2026): stage 1 real course, grounded props, chase camera

Owner report on stage 1: Mr. Domino outside the walk line and unable to reach switches; floating objects; off colours; camera too slow and only showing the direction of travel. Fixed: the stage 1 loop is the real ring of the 11 STAGE01.BIN board boards (46 waypoints, fillet 240, lane 205), with the 5 tricks on the real switch cells and the 30 tiles on the real tile cells; overlay scenery Y is negated (it is Y-down); gadget/intruder props rest on the floor; 3D frames no longer keep the tan front-end background; dominoes are spaced in world distance; and the camera is now a chase camera right behind Dom along his own heading, so he stays centred and the view turns when his course turns. Seen in pcsx_rearmed (`shots/domino2_run_fix_roulette.png`, `shots/domino2_run_fix_board.png`). Still open here: runtime CLUT swaps (S7) and the exact board brightness, a full trick fired in the emulator.

### 3.1 Engine and rules

| ID | Pri | Improvement | Where / how | Size | Acceptance |
|---|---|---|---|---|---|
| R1 | P0 | Per-stage trick data: variable count and "required to clear" | `main.c`: `#define NGAD 4` → `MAXGAD 12`; `stage_t` gains `ngad`, `need`, `gad_t *gad`; `GNAME[6][NGAD]` → generated per-stage names; loops over `ngad` (HUD, cutscene guard `cut_g`, `chain_end`, `reset_level`); `tricks >= need` | M | Stage 1 needs 5, 2 needs 7, 3 needs 5, 4 needs 5 (+optional), 5 needs 8 (+optional), 6 needs per-part counts |
| R2 | P0 | Hint tiles and linked combos | `tile_t` gains `TK_HINT`; `place_domino` records the hint tile index on the domino; after a trick cutscene, if the fired trick has a hint tile laid on its next hint position, restart the chain there even across a gap; `chain_tricks` already multiplies | L | A test chain: switch → cutscene → hint → next switch pays double; a chain broken by a gap does not link |
| R3 | P0 | Real scoring shapes | `main.c` `update_run` / `update_chain` / `chain_end`: speed score rates (+ per fast frames, − per slow), domino power gauge value 0–60 shown as a thermometer with colour bands, per-domino points from the gauge, trick bonus `base × chain_tricks`, clear bonus, standing-domino penalty, `NUMBERS LEFT` = supply left | M | Host test checks each component's value on a scripted run; HUD gauge reflects chain length |
| R4 | P0 | Trick refunds | `gad_t` gains `refund` (dominoes returned); replace fixed `TRICK_BONUS 70` | S | Each stage's supply economy allows the bot to clear without running dry |
| R5 | P0 | Rank ladder with real thresholds | New `rankword[8]` and threshold table (deep dive §2.1 for the six originals; §7.5 for the seven new); `rank_for(stage, score)`; results line `YOU ARE THE BEST IN/ON THE …`; `RANK IN` when beating the stored best rank; save per-stage best rank | S–M | Score-boundary checks at every threshold for all stages |
| R6 | P0 | Results screen completion | Add `NUMBERS LEFT`; rank line; `PLACE` from the stage's rival table (10 entries) instead of generic `placing()`; new-high-score name entry (3–6 characters, simple symbol set) | M | Results text matches the original's categories; name entry writes the ranking |
| R7 | P0 | Obstacle intruders ("jama") | New `obs_t` per stage: type (unselected player character or stage hazard), path (s/t/lat line or loop), speed, hit box; collision with Dom = reel for ~60 frames, lane shove, stop laying, break the chain being laid, no death; SE; drawn with the character/ prop mesh | L | A scripted run collides once and keeps playing; an unselected character appears on the course |
| R8 | P0 | Continues and pause menu | `continues` pool (default from the save/new game); menu row `CONTINUE` when a save is loaded; `RESTART Xn` shows remaining continues; GAME OVER spends one and retries, zero → title; `ST_PAUSE` cursor with RESTART / RETIRE / EXIT | M | Host test spends all continues and lands on the title; pause menu has three rows |
| R9 | P0 | Character traits and unlock gating | Tables `spd_mul[5]` (1.0, 1.0, 1.08, 0.85, 1.2), `stam_mul[5]`, optional skip clip for Miss; `unlocked[5]`; SELECT CHARACTER skips locked slots; unlock checks after the final clear (Bruce), and when per-stage best ranks reach County (Pierre) / U.S. (D△M•?0) on all stages | M | Locked characters cannot be selected; test unlocks each one at the documented condition |
| R10 | P1 | Pause/flow polish | Pause from cutscene allowed; skip cutscene after 10 frames; results → next stage; retry from fail skips re-selecting; `HURRY UP` countdown label at the end of the 3-2-1 | S | Host test covers each transition |
| R11 | P2 | Stage timer/`HURRY UP` hook | The ROM has a halfword at `0x800B2D54` (cheat "Infinite Time" = 2640); add a timer only if emulator play shows it on the original HUD | S | Decide after observation |

### 3.2 Stage data and the original six stages

| ID | Pri | Improvement | Where / how | Size | Acceptance |
|---|---|---|---|---|---|
| S1 | P0 | One source of truth for stage data | New `games_source/mr_domino_2_psx/stages/*.json` (one per stage) + `tools/stage_data.py` generating `src/stages.h` (stage table, gadget names, tile lists, supply, need, card text) and feeding `make_track.py`; remove the hand-written `STAGES[]`, `GNAME`, `STn_GAD`, `STn_TILE` | L | Generated header builds the same six stages; host test green; JSON validated |
| S2 | P0 | Official titles and trick counts | Stage 2 title → `SHOP TILL YOU DROP`; card text; required counts 5 / 7 / 5 / 5(+extras) / 8(+extras) / 3-part; add the missing switches (e.g. stage 1's 5th trick, stage 2's 7, stage 5's 8) | M | Stage cards, HUD lamps and clear conditions match the deep dive table |
| S3 | P0 | Real switch/tile placement | Decode `STAGEnn.BIN` gadget/switch tables (next RE step, see §8) or observe in pcsx_rearmed; put the real positions in the JSON; match gadget prop indices | L | Emulator side-by-side of each trick firing at the original's spot |
| S4 | P1 | Alternate routes | Stage 4 side area, stage 3 route choices, stage 5 branches; data: optional path splines and extra switches; `track_pos` supports a second segment | L | Optional route reachable; extra switches fire and score |
| S5 | P1 | Stage-specific mechanics | Stage 2 rising/falling panels + freezer; stage 3 family reaction chain; stage 4 fire/ladder; stage 6 three sub-stages (sewer, street, rooftop) with tanks and the ending trigger | XL | Host bot clears each sub-stage; emulator run of each |
| S6 | P1 | Camera and view | Tune follow distance/height/look-ahead to the original; smooth corner turns; camera collision with props (stage 5 trees currently cross the camera); gadget cutscene camera with multi-phase animation | M | Side-by-side frames; no prop blocks the view |
| S7 | P1 | Runtime palettes | Decode `STAGEnn.DAT` (CLUT bank at the start, 42,048 B) and the overlay "Clut Change" code; add palette-change events on tricks/time | L | At least stage 1's blue table felt and stage 3's palette shifts correct in emulator |
| S8 | P2 | Jump tiles | The EXE has `gModifyJumpFromTile JumpNo` and `InitFallRun` strings; check the original for jump/fall tiles and add if present | M | Only if seen in the original |

### 3.3 Front end, menu, save

| ID | Pri | Improvement | Where / how | Size | Acceptance |
|---|---|---|---|---|---|
| F1 | P0 | Title / menu / OPTION structure | Menu adds `CONTINUE`; OPTION gains `OPENING`; keep colours/diamonds; title attract scene plays the demo loop after idle | M | Host test walks title → menu → every option |
| F2 | P1 | Ranking screen complete | 6 (later 7) stages × 10 rival entries from the decoded default tables (scores at `0x80072598`, colour/pattern sets) + `YOU`; stage switch with LEFT/RIGHT; scroll; chain colour strip; name entry on a new best | L | Scores for stage 1 equal 5000/4200/3600/3000/2600/2200 and the list scrolls |
| F3 | P1 | BUTTON ASSIGN works | Remap accelerate/decelerate/left/right/drop (and confirm/cancel if wanted) with SELECT; `SETTING` / `DEFAULT` pages; store in save config fields; all game code reads the bindings | M | Host test rebinds drop to TRIANGLE and plays with it |
| F4 | P0 | Memory card menu | CARD 1 / CARD 2, SAVE / LOAD / OVERWRITE / FORMAT, confirmation, all error messages from the deep dive §5.1; uses the save module (B1) | L | Save survives a reboot in pcsx_rearmed; load restores stage/char/options/ranks |
| F5 | P2 | HOW TO PLAY text | Tile names and controls per the manual (Hint, Reset, Recover, Acceleration, Deceleration) | S | Text matches the deep dive §4.3 |

### 3.4 Save (data model first, card second)

| ID | Pri | Improvement | Where / how | Size | Acceptance |
|---|---|---|---|---|---|
| B1 | P0 | Save module and host stub | New `src/save.c/h`: struct with magic/version, stage, character, speed, volumes, config, continues, per-stage best rank (7), unlock flags (5/6), ranking 7×10; checksum at end; 1 block (8 KB); host stand-in memory-card API in `ds/tests/host/psx/` | M | Host test saves, clears RAM state, loads, and checks every field |
| B2 | P0 | PSX memory-card I/O | Use PSn00bSDK's BIOS card functions (`InitCARD`, `StartCARD`, `_card_read`, `_card_write`, `_card_info`, `_card_status` in `psxapi.h`); product name `BASLUS-DOMINO2` (new name so it does not clash with the original's `BASLUS-00804DOM`); format/overwrite errors | L | pcsx_rearmed save file `BASLUS-DOMINO2` appears; load after reset works |
| B3 | P1 | Save on real layouts | Decide original-compatible layout vs new (§9.3 of deep dive). Recommended: new layout with the original's structure | S | — |

### 3.5 Audio and movies

| ID | Pri | Improvement | Where / how | Size | Acceptance |
|---|---|---|---|---|---|
| A1 | P1 | XA music pipeline spike | Build a small test: put a `type="mixed"` `.XA` file in `iso.xml`, play with the SDK recipe (`cdrom/cdxa`: `CdlSetmode` with `CdlModeRT|CdlModeSF|CdlModeSpeed`, `CdlSetfilter`, `CdlReadS`); test a `type="mixed"` `.STR` with the `mdec/strvideo` pipeline | M | In pcsx_rearmed: XA track plays; a 3 s STR plays with sound |
| A2 | P1 | BGM manager | `src/bgm.c/h`: state → track map (title, select, seven stages, results, ending, staff); start/stop/loop; volume from SOUND MIXING BGM bar (SPU CD volume); pause ducking; falls back to silence when no track is found | L | Host stub counts track changes; SOUND MIXING BGM bar changes audible level |
| A3 | P1 | Track production | Original six: author XA from the original music streams (owner disc, local only) or keep original XA; seven new: compose/SEQ cues, expand to 60–90 s stereo XA. Need an XA encoder (`psxavenc`, build from source) or record WAV → XA | L | Every stage has looping BGM; no gaps on loop |
| A4 | P2 | Voice / jingles | Original jingles already in SE bank (CLEAR/FAIL/COUNT); optional VOICE bar only if voice lines are added | M | — |
| A5 | P1 | STR movie playback | `src/movie.c/h` adapts the SDK `mdec/strvideo` pipeline: `movie_play("OPENING")`, skippable, returns to flow; in-engine intro stays as fallback if STR fails | L | Opening STR plays from disc with XA audio and skips with a button |
| A6 | P1 | Movie production | Encoding pipeline (Blender → 320×240 → psxavenc STR); new opening (~45 s), final ending with per-character tags (5 × ~25 s or one 30 s + 5 tags), staff roll | XL | Each movie plays in emulator; RG DS Plus by ear/eye |

### 3.6 Tooling, tests, performance

| ID | Pri | Improvement | Where / how | Size | Acceptance |
|---|---|---|---|---|---|
| T1 | P1 | Asset pipeline automation | `export_assets.py`: per-stage loops over a manifest; decode `STAGEnn.DAT`, extract XA/music streams from `STAGE.STR`/`COMMON.STR`, count SET songs; `CMakeLists.txt` / `iso.xml` generated from the same manifest | M | Re-running export on a clean tree reproduces every file; no hand-edited lists |
| T2 | P1 | Art and model writers | `ds/tools/psx_rip/png2th4.py` (indexed PNG → TH4 + palette, 16-colour block check), `obj2tmd.py` (OBJ+UV → TMD), round-trip tests on original files; `mid2seq.py` / XA encode wrapper | L | One new prop and one new texture page made entirely with the tools and shown in game |
| T3 | P1 | Overlay disassembler | `tools/overlay_dis.py`: loads `STAGEnn.BIN` at `0x800C0000`, string/pointer header, capstone listing, finds references to gadget tables/prop indices | M | Produces a readable listing of stage 1's gadget initialisers |
| T4 | P1 | No-code stage editor | **Built as a standalone page** `games_source/mr_domino_2_psx/editor/index.html` (bundle, palette for all switches/tiles/intruder/branches/scenery, full inspector, undo/redo, validation, export/import JSON; tests 78 pass). **Still open:** in-studio mount, one-click generator + ROM build and host preview | XL | A non-coder makes a new stage in the editor, builds the ROM, and clears it on the host |
| T5 | P0 | Host harness growth | Add card/audio/STR stand-ins; new checks for every R/S/F item (target 260+ checks); keep `node ds/tests/test_domino2.js` the gate | L | Green after each milestone |
| T6 | P1 | Emulator check scripts | `ds/tools/emurun.py` scripts: per-stage clear routes impossible without AI; use temporary stage-start patches (as done for 4–6) for screenshots; audio counter; save persistence; frame-rate sample | M | Documented screenshots and outputs per stage |
| T7 | P2 | Performance and memory | Keep EXE < 1 MB; pack data (`PKT_LEN` is 120 KB); prop near-culling; LOD; measure pcsx_rearmed frames | M | 30 fps target measured; no stalls in stage loads |

---

## 4. The original six stages: fidelity pass (M3)

Goal: each original stage plays like the original (positions, counts, mechanics), not just looks
like it. The table is the acceptance list; positions come from the ROM work in §8.

*Function pass, 29 December 2026:* the original's speed score (UP +1 / 2 frames, DOWN -1 / 2 frames,
flat at normal speed, clamp 0..999,999), the FAST day (about 65% of SLOW), `HURRY UP` at 1000 frames,
the OK/EXIT button groups (OK = Cross/Square/Triangle/START, EXIT = Circle), the pause `ARE YOU SURE?`
dialog and GAME OVER's Circle exit were measured and matched in the engine; see
`MR_DOMINO_FUNCTION_DEEP_DIVE.md`. Open: the accel/decel tile point bursts and the score clear at
label `0x80027980`.

| Stage (official title) | Required tricks | Extras | Stage mechanics to add | Specific fixes |
|---|---|---|---|---|
| 1 Phat Tony's Casino | 5 | — | Runtime palette changes | 5th trick; true casino course; **real switches done (s, lat from the board cells)**; **all 30 real tiles placed (9 accel, 11 decel, 2 stall, 6 drag, 2 goal; NTILE cap 32)**; **24 real scenery props placed**; **stages 2-6 scenery props placed (31/38/51/33/34)**; gadget props; table felt colours (`STAGEnn.DAT`) |
| 2 Shop Till You Drop | 7 | — | Rising/falling floor panels, freezer (cold/slow zone) | Official title; 7 tricks; shelf route matching the original |
| 3 Grandpa's in the House | 5 | — | Family reaction chain (full combo changes the last reaction) | 5 tricks; face switches; route/stairs |
| 4 Tripping in the Park | 5 | side area with extra switches | Optional side area, fire/ladder | Add 5 required + optional; side route |
| 5 Fun Park Massive | 8 | 2+ extra | Ride gadgets (Carousel, Rocket, Bumper Car, Big Top, Ferris wheel…), night palette | 8 required + extras; fix tree props crossing the camera |
| 6 No One Can Stop Mr. Domino | 3 parts: 6-1 sewer, 6-2 street, 6-3 rooftop (4 required in 6-3) | — | Three connected sub-stages, tanks, rooftop ending trigger | Split the single rooftop ring into the original three parts (the host bot clears each) |

---

## 5. The sequel: seven new stages

Each new stage is one ordinary place at giant scale, in the original's format: a closed loop of
about 14,000–22,000 units, 5–8 required tricks plus extra switches, 8 floor tiles, one intruder
type, a stage supply, about 30–90 floor TMD objects and 90–240 prop objects, 3–5 texture pages
plus one 224-row page, one palette area, a stage card, music and a cutscene per trick. All of it is
editable data in the stage JSON (§7).

**Story hook (recommended):** the Domino Factory — the place that makes every domino in the world —
has started stamping giant dominoes over seven new places. Mr. Domino runs through them to tip the
"mother domino" back into place. (Owner may replace this with the rival-gang or world-tour hook.)

### 5.1 Stage 1 — owner's slot: recommended **THE GIANT LIBRARY**

The plan's slot 1 has no theme because the earlier "high roller room" idea was the first game's
casino. Three fresh candidates that do not repeat the original six or the six other sequel stages:

- **A. The Giant Library** (recommended): warm wood, green lampshades, cream paper, navy blue;
  rolling ladders, reading tables, globes, giant books.
- B. The Movie Theater: red velvet seats, projector beam, popcorn, screen.
- C. The Big Bathroom: tiles, bathtub, rubber duck, mirror, washing machine.

Spec for **A**:

| Field | Value |
|---|---|
| Title / tagline | THE GIANT LIBRARY — "SILENCE IS NOT AN OPTION" |
| Loop | Rounded rectangle round the reading hall, 16,200 units, plus a central stack detour |
| Required tricks (5) | BOOK DROP (giant book slams shut, a bookmark slides to the hint tile) · GLOBE ROLL (desk globe rolls down the aisle, topples the atlas stack) · LADDER SLIDE (rolling ladder runs along the shelves into a hint tile) · READING LAMP (lamp tilts, cone of light reveals the next switch) · CARD CATALOGUE (drawers pop open like steps) |
| Optional (2) | QUIET PLEASE (librarian shush) · PAPER AIRPLANE (glides across the hall) |
| Intruder | An owl that swoops across the aisle on a fixed loop |
| Supply / tiles | 90 dominoes · 3 recover, 2 reset, 1 accel, 1 decel, 1 hint in the centre stack detour |
| Card text | "THE BOOKS ARE HUGE. THE DOMINOES ARE SMALL. RUN." |
| Music | Quiet waltz / piano with page-turn ticks; 70 s loop |
| Budget | C 40, O 130, 5 texture pages + y256 (book spines, paper, wood, lamp, carpet) |

### 5.2 Stage 2 — **TOY STORE** ("TOY BOX TUMBLE")

| Field | Value |
|---|---|
| Loop | U-shape round the central toy island, 16,500 units; shelf climb (0 → 300 → 600) optional high road |
| Required tricks (6) | JACK-IN-THE-BOX (lid flies, spring pops) · WIND-UP ROBOTS (a battalion marches across the aisle and knocks a block stack) · TRAIN SET (model train runs round its track into a station signal) · BLOCK TOWER (a string pull topples the tower into the hint tile) · ROCKING HORSE (rocks over the aisle) · TEDDY TOSS (a catapult flings a teddy onto the next switch) |
| Optional (2) | YO-YO (walks the dog across the gap) · SPINNING TOP (spins round a pole) |
| Intruder | A wind-up robot marching a fixed line |
| Supply / tiles | 100 dominoes · 3 recover, 2 reset, 1 accel, 1 decel, 1 hint |
| Music | Bouncy toy piano / music box, 70 s loop |
| Budget | C 45, O 150, primary red/yellow/blue shelves and toy box textures |

### 5.3 Stage 3 — **DINER KITCHEN** ("ORDER UP!")

| Field | Value |
|---|---|
| Loop | L-shaped kitchen-island loop with a counter-top climb, 18,800 units |
| Required tricks (7) | TOASTER POP (toast launches into a plate stack) · KETTLE WHISTLE (steam jet pushes a tray) · PANCAKE FLIP (a pancake flips over the stove onto the next switch) · PLATE STACK (plates cascade like dominoes) · KETCHUP SQUIRT (bottle bursts across the counter) · FRIDGE DOOR (door swings, cold air/rime marks a hint) · BLENDER SPIN (blender throws its lid) |
| Optional (2) | MOP BUCKET (sliding bucket) · EGG CRACK (egg drops on the griddle) |
| Intruder | A rolling soup can (or a kitchen cat) |
| Supply / tiles | 120 dominoes · 3 recover, 2 reset, 1 accel, 1 decel, 1 hint |
| Music | 1950s diner rock-and-roll with a chugging bass, 75 s loop |
| Budget | C 55, O 170, chrome/checker/red vinyl/cream textures |

### 5.4 Stage 4 — **VIDEO ARCADE** ("INSERT COIN")

| Field | Value |
|---|---|
| Loop | Zig-zag loop winding round rows of arcade cabinets, 19,000 units, neon floor arrows |
| Required tricks (7) | PINBALL FLIPPERS (balls ricochet) · CLAW MACHINE (claw drops and grabs a plush) · DANCE PAD (arrows light up in sequence) · AIR HOCKEY (puck rockets across) · BOWLING ALLEY (mini lane, strike) · WHACK-A-MOLE (moles pop in waves) · HIGH-SCORE BOARD (letters spin and spell the hint) |
| Optional (2) | CHANGE MACHINE (coins spill) · JOYSTICK (giant joystick wobbles) |
| Intruder | A bouncing pixel sprite (space invader) |
| Supply / tiles | 130 dominoes · 3 recover, 2 reset, 1 accel, 1 decel, 1 hint |
| Music | Chiptune/synth arcade beat, 80 s loop |
| Budget | C 70, O 200, dark carpet purple + neon cyan/magenta/yellow |

### 5.5 Stage 5 — **BEACH BOARDWALK** ("HIGH TIDE")

| Field | Value |
|---|---|
| Loop | Long oval along the pier and boardwalk, 20,000 units; plank gaps and a sand ramp |
| Required tricks (7) | SANDCASTLE WAVE (a wave washes the castle away) · BEACH BALL BOUNCE (giant ball bounces down the boards) · ICE CREAM CART (cart rolls and rings its bell) · SURFBOARD SLIDE (board shoots across the deck) · DECK CHAIR FOLD (chair snaps shut) · PIER CRANE (arm swings a crate onto the hint) · GULL SWARM (seagulls scatter off a sign) |
| Optional (2) | HOT DOG STAND (umbrella spins) · LIFEGUARD CHAIR (whistle) |
| Intruder | A crab scuttling sideways across the lane |
| Supply / tiles | 140 dominoes · 3 recover, 2 reset, 1 accel, 1 decel, 1 hint |
| Music | Surf guitar / calypso with seagull fills, 80 s loop |
| Budget | C 65, O 190, sky/sand/teal/coral/sun-bleached wood |

### 5.6 Stage 6 — **TRAIN STATION** ("ALL ABOARD!")

| Field | Value |
|---|---|
| Loop | Two platform loops joined by a footbridge (figure-eight), 21,500 units total; optional upper bridge shortcut |
| Required tricks (8) | TURNSTILE SPIN (three-arm gate spins) · DEPARTURE BOARD FLIP (split-flap letters roll) · TICKET PUNCH (giant punch clamps) · LUGGAGE CART (trolley rolls down the platform) · SIGNAL ARM (semaphore drops) · PLATFORM CLOCK (hands spin to the hint time) · MODEL LOCOMOTIVE (train shoots out of a tunnel) · BUFFER STOP (bumper absorbs and releases) |
| Optional (2) | PORTER BELL · STEAM VENT |
| Intruder | A porter's trolley (and the periodic passing train as a stage hazard) |
| Supply / tiles | 150 dominoes · 4 recover, 2 reset, 1 accel, 1 decel, 1 hint |
| Music | Chugging brass rhythm, station announcement chime, 85 s loop |
| Budget | C 75, O 220, brick/cream/green enamel/brass |

### 5.7 Stage 7 (final) — **DOMINO FACTORY** ("WHERE EVERY DOMINO IS BORN")

Three parts, like the original's stage 6: conveyor hall → press/kiln hall → mother-domino chamber.

| Part | Required tricks | Gadgets |
|---|---|---|
| 7-1 Conveyor hall (loop ~7,000) | 5 | CONVEYOR BELT (belt carries a domino into the stack) · SORTING ARM · PAINT SPRAY (colours a line) · PACKING CRATE (lid drops) · STACKER (lifts a column that topples) |
| 7-2 Press/kiln hall (loop ~7,000) | 5 | KILN DOOR (blinding glow) · STEAM VENT · STAMPING PRESS (giant press thumps) · QUALITY-CONTROL ARM · PALLET LIFT |
| 7-3 Mother-domino chamber (loop ~7,000) | 4 (1 + 3, like original 6-3) | GIANT STAMP · GANTRY CRANE · MASTER SWITCH · MOTHER DOMINO (the ceiling-sized domino tips, starts the final chain) |

- Intruder/hazard: runaway cargo carts (the original's tanks equivalent).
- Supply 170; tiles 4 recover, 3 reset, 1 accel, 1 decel, 1 hint per part or shared.
- Music: industrial rhythm building to a fanfare, 90 s loop; the ending cue leads into the ending
  tags and staff roll.
- Finale: the mother domino falls, the chain runs back through all seven stages (ending movie),
  then the character tag and staff roll.
- Budget: C 90, O 240, 5 texture pages + y256; steel grey/hazard yellow/red paint/domino white.

### 5.8 Supply, loop and object budget summary

| # | Stage | Required / optional | Supply | Loop units | C / O budget |
|---|---|---|---|---|---|
| 1 | The Giant Library | 5 / 2 | 90 | 16,200 | 40 / 130 |
| 2 | Toy Store | 6 / 2 | 100 | 16,500 | 45 / 150 |
| 3 | Diner Kitchen | 7 / 2 | 120 | 18,800 | 55 / 170 |
| 4 | Video Arcade | 7 / 2 | 130 | 19,000 | 70 / 200 |
| 5 | Beach Boardwalk | 7 / 2 | 140 | 20,000 | 65 / 190 |
| 6 | Train Station | 8 / 2 | 150 | 21,500 | 75 / 220 |
| 7 | Domino Factory (3 parts) | 5 + 5 + 4 | 170 | ~21,000 | 90 / 240 |

### 5.9 Proposed rank thresholds for the seven new stages (tunable, edit in JSON)

| Stage | TOWN | CITY | COUNTY | COUNTRY | U.S. | WORLD | EARTH | UNIVERSE |
|---|---|---|---|---|---|---|---|---|
| 1 The Giant Library | 1000 | 2000 | 3500 | 5500 | 9000 | 14000 | 20000 | 30000 |
| 2 Toy Store | 1500 | 3000 | 5000 | 8000 | 12000 | 18000 | 26000 | 38000 |
| 3 Diner Kitchen | 2000 | 4000 | 6000 | 9000 | 13000 | 20000 | 30000 | 42000 |
| 4 Video Arcade | 2000 | 4500 | 7000 | 10000 | 15000 | 24000 | 36000 | 48000 |
| 5 Beach Boardwalk | 2500 | 5000 | 8000 | 12000 | 18000 | 28000 | 40000 | 56000 |
| 6 Train Station | 3000 | 6000 | 9000 | 15000 | 24000 | 36000 | 50000 | 70000 |
| 7 Domino Factory | 2000 | 5000 | 8000 | 12000 | 20000 | 32000 | 46000 | 64000 |

These follow the original's shape (roughly ×2 from U.S. to UNIVERSE on the later stages) and its
supplies/trick counts. Tune with the host bot after the scoring work (R3–R5).

### 5.10 Characters, unlocks and endings in the sequel

- Keep the five originals exactly (deep dive §3). No sixth character unless the owner asks.
- Unlocks after the **seven-stage** campaign: Bruce = beat the game; Pierre = County on all
  seven + beat; D△M•?0 = U.S. on all seven + beat.
- Per-character ending tag after the final stage (5 tags), then staff roll.
- Unselected characters join the original's intruder system on the new stages (e.g. Miss Domino
  blocks a lane; Bruce rolls a bowling ball; Pierre blocks with a book cart; D△M•?0 teleports
  a lane ahead) alongside the stage's own hazard.

### 5.11 Sequel front-end flow

```
NOTAREAL splash (short, skippable)
  -> title (PRESS ANY BUTTON!, attract demo after idle, "2" logo)
  -> menu: START / CONTINUE / RESTART Xn / OPTION
  -> OPENING movie (once a boot, skippable)
  -> SELECT CHARACTER (locks until unlocked) -> SELECT NUMBER -> SELECT SPEED
  -> stage card (1-7) -> READY / GO / HURRY UP -> run
  -> results: PLACE / TRICKS n/m / DOMINOES LEFT BEHIND / NUMBERS LEFT / SCORE / RANK IN -> YOU ARE THE BEST ...
  -> next stage ... -> 7-3 -> ending movie + character tag -> STAFF -> title
OPTION: SCORE RANKING (7 stages x 10 rivals + YOU) / SOUND MIXING (BGM, SE, VOICE) /
        BUTTON ASSIGN / MEMORY CARD (save/load/overwrite/format) / OPENING / EXIT
```

---

## 6. Audio and movie plan

**Audio**
- Use `type="mixed"` files for XA music (one `.XA` per track, or a single bank with channels) and
  the `cdrom/cdxa` playback recipe; volume through SOUND MIXING's BGM bar (SPU CD volume).
- The original's six stage themes: extract the XA channels from the owner's `STAGE.STR` /
  `COMMON.STR` (local only) and play them back for the original stages; the seven new stages get
  new XA tracks authored for the sequel (composed in the original's style, e.g. via SEQ/VAB then
  rendered to WAV and encoded to XA with psxavenc).
- Fallback if XA playback fails on hardware: sequence the music with the original VAB instruments
  and play on SPU (like the SE player); keep the SE bank at 0x4000 (86 KB of SPU RAM used).
- Jingles (CLEAR/FAIL/COUNT/GO) stay as SE; SOUND MIXING: BGM, SE live; VOICE only if voice lines
  are recorded. The JP ending theme is not required for the US-based fan sequel.

**Movies**
- Use the SDK's `mdec/strvideo` pipeline (`psxpress.h`: `DecDCTvlc`, MDEC DMA, XA audio, sector
  demux) for `type="mixed"` STR files: opening (~45 s), ending (~30 s) + five character tags
  (~5 s each), staff roll (~60–90 s). `ADLOGO`-style studio sting is already the NOTAREAL splash.
- Encode new videos at 320×240 with psxavenc (build from source). Keep each file ~8–12 MB.
- Keep the current in-engine opening as fallback and for fast preview; the existing 910-frame
  intro can be extended to the deep dive storyboard until STR is ready.
- `iso.xml` gets the movie files under a `MOV/` folder (`OPENING.STR`, `END1..5.STR`, `STAFF.STR`).

**Disc layout for the sequel (fits mkpsxiso limits, 30 root entries)**
- Root: `SYSTEM.CNF`, EXE, `README.TXT`, dirs `STG1`..`STG7` (stage assets, 8.3 names, reuse
  `FLRn/PRPn/Sn0..`, `PALn`, `Y256`), `MOV/` (movies), `XA/` (music), plus `STG0` for any extra
  shared art. Keep the root ≤ 30 entries.

---

## 7. Data and pipeline (foundation for everything)

### 7.1 Stage JSON (v1) — single source of truth

One file per stage: `games_source/mr_domino_2_psx/stages/stageNN.json`.

```
{
  "id": 1, "title": "THE GIANT LIBRARY", "tagline": "SILENCE IS NOT AN OPTION",
  "blurb": ["THE BOOKS ARE HUGE.", "THE DOMINOES ARE SMALL. RUN."],
  "theme": "library",
  "assets": { "floor": "FLR1.BIN", "props": "PRP1.BIN", "tex": ["S10.BIN", ...],
              "y256": "S1Y.BIN", "y256_x": 320, "pal": "PAL1.BIN",
              "char_x": 832, "char_y": 0, "char_tp": 13 },
  "loop": { "kind": "rounded_rect", "rect": [-1450,-2825,2100,2100], "r": 700,
            "start": [0, 2100], "step": 32, "heights": "auto" },
  "supply": 88, "need": 5, "dom_dy": 0, "pdom": 11, "ppad": 5, "gside": 220,
  "tricks": [
    { "name": "DICE ROLL", "prop": 6, "s": 1600, "lat": 200, "refund": 70,
      "required": true, "hint": { "s": 2200, "lat": 0 }, "kind": "dice" }, ...
  ],
  "tiles": [ { "s": 1200, "lat": 0, "kind": "recover" }, ... ],
  "obstacles": [ { "kind": "owl", "s": 4000, "lat": 0, "speed": 2 } ],
  "ranks": { "town": 1000, "city": 1800, ..., "universe": 25000 },
  "rivals": [ { "score": 5000, "name": "DOMINO", "colours": [...], "pattern": [...] }, ... ],
  "music": { "bgm": "XA/S1.XA", "name": "The Giant Library" },
  "card": { "sub": "THE READING HALL", "blurb": "..." },
  "extra": { "palette_events": [], "alt_paths": [] }
}
```

`tools/stage_data.py` validates the JSON and writes:
- `src/stages.h` — `stage_t` table, gadget names, tile lists, ranks, rivals, card text, asset names;
- `src/tracks.h` — sampled loop arrays (replaces the hard-coded shapes in `make_track.py`);
- `src/ranks.h` — thresholds and rival defaults;
- (later) a manifest for `CMakeLists.txt` and `iso.xml`.

The host harness compiles the generated header; the ROM build uses the same. This is also what the
no-code editor edits.

### 7.2 Asset pipeline (extend `tools/`)

- `export_assets.py`: manifest-driven loops per stage; adds `STAGEnn.DAT` → runtime palette
  tables (once decoded), XA channel extraction, SET song listing, `stages/*.json` seeding.
- New writers in `ds/tools/psx_rip/`: `png2th4.py`, `obj2tmd.py`, `mid2seq.py` (or VAB sequence
  writer), `build_str.py` wrapper around ffmpeg + psxavenc, `thumbnails` for the editor preview.
- `tools/make_se.py` stays as is (SE works).
- Build scripts: `CMakeLists.txt` and `iso.xml` read a generated manifest (no hand lists), so new
  stages/assets do not need CMake edits.

---

## 8. Reverse-engineering tasks still open (from the deep dive)

| RE | Question | How | Blocks |
|---|---|---|---|
| RE-1 | Real switch/tile positions, gadget prop index lists, obstacle definitions per original stage | Done for stage 1 switches: `overlay_dis.py` decodes STAGE01.BIN and the board cell -> world rule and all 11 map origins come from a pcsx_rearmed trace (§0.3). Done for stage 1: switches, tile number field (cell bits 19..22; 1 = accel, 2 = decel, 15 = lap end), scenery props of all six stages in `stage01.json`..`stage06.json` (24, 31, 38, 51, 33, 34; the stage 1 angles equal the original's live RAM records, plan §30). All 30 stage 1 cells are in `stage01.json` (1 = accel, 2 = decel, 3 = stall, 14 = drag, 15 = goal marker); kinds 3 and 14 are decoded (plan §29). Left: the original's 3/14/15 versus the manual's Reset/Recover/Hint names, the jama patrol measured (plan §30: 100-unit legs of 7 steps at 7.1 units a frame, 16-frame holds at 1950/2050; task slots at `0x800d3938`, plan §28), stage 2-6 board origins (their switches/tiles stay ours), gadget prop indices | M3 (stage fidelity) |
| RE-2 | `STAGEnn.DAT` layout (runtime palette bank + tables) and "Clut Change" code | Parse the 42,048-byte file (starts with 16-bit colours: white then grey ramps) against the stage overlay's palette calls | S7 (palettes) |
| RE-3 | Rival names for stages 2–6 in the ranking screen | Emulator screenshots of the original's ranking screen per stage, or locate the encoded name table | F2 (ranking) |
| RE-4 | Jump/fall tiles (`gModifyJumpFromTile`, `InitFallRun`) | Observe the original in the emulator | S8 |
| RE-5 | Exact speed/score rates, stamina length, continue default count | Emulator measurement of HUD/score over frames | R3/R8 tuning |
| RE-6 | DMN clip types 3/4/6 and auxiliary chunks 8–15 | Continue format analysis (chunk header, vertex counts) | Extra move sets (skip unless needed) |

---

## 9. Milestones

Order is dependency-driven; M5/M6 spikes can run as early as possible because they de-risk the
biggest unknowns. Every milestone ends with: host test green, docs updated, commit + push.

| Milestone | Scope | Tasks | Exit check | Size |
|---|---|---|---|---|
| **M0 Decisions** | Owner answers §10; plan agreed | — | This document signed off | 0.5 session |
| **M1 Data foundation** | Stage JSON + generator + per-stage trick counts/titles; refactor `STAGES[]`/`NGAD`/`NTILE`; harness updated | S1, S2, R1, T1 | Host test builds all 6 stages from JSON; 188+ checks green | L |
| **M2 Original rules** | Hint tiles, refunds, scoring/gauge, ranks/results, obstacles, continues, pause, character traits/unlocks, countdown wording | R2–R10 | New host checks for each rule; bot clears stage 1 with hint link | L |
| **M3 Original stage fidelity** | Real placements & gadgets (RE-1), alt routes, stage mechanics (2 panels/freezer, 3 reaction, 4 side area, 5 rides, 6 three parts + tanks), camera; palettes if decoded (RE-2) | S3–S7, RE-1, RE-2, RE-5 | Side-by-side emulator frames per stage; bot clears stage 6 in three parts | XL |
| **M4 Front end & save** | CONTINUE row, full OPTION (ranking 6→7 stages × 10 rivals, name entry, button assign, memory card UI, OPENING), attract; save module + host stub + PSX card I/O | F1–F5, B1–B3 | Save survives reboot in pcsx_rearmed; unlock rules fire; ranking matches original stage 1 | L |
| **M5 Audio** | XA spike, BGM manager, six original themes + seven new tracks, SOUND MIXING | A1–A4 | Music loops per stage in pcsx_rearmed; BGM bar audible | L |
| **M6 Movies** | STR playback, encoder pipeline, opening, endings + tags, staff | A5, A6 | Opening STR plays with sound and skips; endings play | L |
| **M7 Tools & editor** | png2th4, obj2tmd, mid2seq, overlay_dis (RE-1), manifest build, no-code editor page + presets + undo/redo | T2–T4, RE-1 | One prop/texture made with tools; a non-coder makes a stage in the editor and clears it on the host | L |
| **M8 New stages** | Stage 1 Library (owner pick), Toy Store, Diner Kitchen, Video Arcade, Beach Boardwalk, Train Station, Domino Factory — each with data, art, music, cutscenes | §5 specs | Each stage clears on host bot and is shown in emulator | XL |
| **M9 Balance & endings** | Rank thresholds tuned, supplies tuned, unlock flow, five endings, staff, credits, polish | R3–R6, §5.10 | Full 7-stage run in host test (grand total, unlocks) and owner playtest | M |
| **M10 Handheld** | RG DS Plus playthrough, save on real handheld, audio by ear, document | T6 | Owner approves final build | S |

**First five concrete steps (next sessions):**

1. Drop in the ROM rank thresholds and `YOU ARE THE BEST …` results line for the current six
   stages (small, visible improvement to the current build; R5/R6 slice).
2. Add the stage JSON + generator (M1) and move the six stages onto it.
3. Extend the host harness with rank, results and save round-trip checks (T5, B1).
4. Implement the memory-card save module and host stand-in (B1/B2) — the project's stated next
   step ("saved ranking").
5. Run the XA/STR spike (A1) with the SDK examples and `type="mixed"` to prove music and movies on
   the emulator before building content on them.

---

## 10. Decisions the owner needs to make (with recommended defaults)

| # | Question | Recommended default |
|---|---|---|
| 1 | Stage 1 theme of the sequel | **The Giant Library** (alternatives: Movie Theater, The Big Bathroom) |
| 2 | Story hook | Domino Factory stamping giant dominoes across seven new places; mother domino finale |
| 3 | Characters | Keep the five originals only |
| 4 | Original six stages | Keep as the faithful base / bonus (they are built and playable); new campaign = seven new stages, after the fidelity pass |
| 5 | Music route | XA files on disc (`type="mixed"`) using the SDK cdxa recipe; VAB-sequenced fallback; original six themes from the owner's disc where possible, new XA for the seven new stages |
| 6 | Quality-of-life departures | Allow: stage select after first clear, save from results, continue-free retry option, clearer switch art; keep the original's quirks optional |
| 7 | Save layout | New 1-block format (`BASLUS-DOMINO2`) with the original's structure (checksum at end) |
| 8 | Movies | STR via the SDK strvideo pipeline; keep the in-engine version as fallback |
| 9 | Voice bar | Keep the three-bar mixer for layout; VOICE stays at stored level unless voice lines are added |
| 10 | Stage 1 acceptance | Owner signs off each new stage theme and card text before art production |

---

## 11. Risks and mitigations

| Risk | Mitigation |
|---|---|
| XA/STR playback fails on the RG DS Plus or pcsx_rearmed | Spike first (A1/M5/M6); VAB-sequenced BGM and in-engine cinematics as fallbacks |
| Stage overlay RE (real placements) takes too long | Timebox RE-1; fallback: observe tricks in the original emulator and rebuild placements by eye; the rules/features do not depend on exact positions |
| ROM/RAM limits with more stages and rankings | Stage assets on CD (already), EXE < 1 MB, rankings live in the save block; test after each stage |
| ISO root directory limit (30 entries) | New stage files in `STG1..STG7/`, movies in `MOV/`, music in `XA/` |
| Art volume (7 new stages) | Reuse original props/characters where allowed; build small tile/prop kits per theme with the new tools; editor previews before committing to a stage |
| Scope creep in the editor | Keep the JSON schema small and generator-first; the editor edits JSON only |
| Host harness drifting from the console build | Same generated headers for both; run the host test every change; emulator check per stage |

---

## 12. Files this plan touches

- Engine: `games_source/mr_domino_2_psx/src/main.c` (refactor), new `src/stages.h` (generated),
  `src/save.c/h`, `src/bgm.c/h`, `src/movie.c/h`, `src/ranks.h` (generated), `src/tracks.h`
  (generated).
- Data: new `games_source/mr_domino_2_psx/stages/*.json`.
- Tools: new `tools/stage_data.py`, `tools/make_bgm.py`; extended `tools/export_assets.py`,
  `tools/make_track.py`; new `ds/tools/psx_rip/png2th4.py`, `obj2tmd.py`, `mid2seq.py`,
  `tools/overlay_dis.py`; editor page in `ds/editor/`.
- Build: `CMakeLists.txt`, `iso.xml` from a generated manifest.
- Tests: `ds/tests/domino2_host_dump.c`, `ds/tests/domino2_host_assets.c`, `ds/tests/host/psx/*`,
  `ds/tests/test_domino2.js`; new emulator scripts.
- Docs: this file, `docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md`, `docs/MR_DOMINO_2_PLAN.md`,
  `docs/SESSION_LOG.md`, `games_source/mr_domino_2_psx/README.md`, `ds/kit/nrknowledge.js`,
  `docs/plan/tasks.json`.
