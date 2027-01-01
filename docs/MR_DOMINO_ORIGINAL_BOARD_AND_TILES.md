# The original Mr. Domino board: square cells, dominoes and direction

Notes written on 1 January 2027 for the Mr. Domino 2 fix (39th build), after the owner said the earlier
notes could not be trusted and asked to look at the direction of the square tiles under Mr. Domino in the
original game, and at how the dominoes sit on each tile.

**What this file is.** Only two kinds of evidence are used here: (1) screenshots of the original 1998 disc
run in pcsx_rearmed that are stored in this repo, and (2) facts decoded from the original disc's own
overlay code by `games_source/mr_domino_2_psx/tools/overlay_dis.py`. Every claim below says which kind it
rests on. Anything that is a guess is marked **inferred**. The old prose notes
(`docs/MR_DOMINO_ORIGINAL_GAMEPLAY_NOTES.md`, `docs/MR_DOMINO_2_LOOK_AND_FEEL_OVERVIEW.md`,
`docs/MR_DOMINO_STAGES_4_6_DEEP_DIVE.md`, `docs/MR_DOMINO_2_PLAN.md`) were written from manuals, FAQs and
long plays. They describe rules (laps, switches, hints, tiles) but **do not describe the board, the cell
grid, the domino-on-cell spacing or the direction marker**. They are not geometry evidence and were the
source of the wrong "golden track band" reading in the 38th build.

## 1. What the original captures show (observed)

Files (all in `shots/`): `orig_events/orig_play_band_8300.png`, `orig_events/orig_play_lay_8600.png`,
`orig_events/orig_play_band_9500.png`, `orig_events/stage1_chessboard.png`,
`orig_events/stage1_lap_2.png` (3x sheet of the stage 1 run), `orig_events/orig_trick5_band_12452.png`,
`orig_events/orig_trick2_row_topple_11356.png`, `origy_8100_up.png`, `origy_8400_up.png`,
`origy_8700_up.png`, `original_1998_dominoes_behind_player.png`.

- **The lane is a checkerboard of square tiles.** The course floor is a strip of square tiles in two
  tones (light gold and a darker gold-brown) with thin dark seams; the two tones alternate along a row
  and from row to row, so single square spaces can be counted. The strip is about seven cells wide
  (`orig_play_band_8300.png`, `stage1_lap_2.png` frames 9224 and 9256, `origy_8100_up.png`).
- **The course is straight runs joined at right angles.** Corners are square turns on the same tile
  grid; there are no curves, fillets or diagonal ribbons (`stage1_lap_2.png` around the turns,
  `orig_trick5_band_12452.png`).
- **Dominoes stand one per square cell**, in the walker's own lane column, in a single line behind him.
  A standing domino is smaller than its square, so the tile shows around and between the dominoes; at
  the start of a run, dominoes already placed on the mats/chessboard stand one per square as well
  (`orig_play_lay_8600.png`, `original_1998_dominoes_behind_player.png`, `stage1_lap_2.png` frames 9840
  and 9872).
- **Special tiles cover squares, not strips.** The red-cross RECOVER tile, the pink R RESET tile, the blue
  double-chevron ACCEL tile, the orange zigzag DECEL tile and the red target HINT tile are drawn flat on
  the lane over square cells (one cell for the red cross; the blue double-chevron and the orange zigzag
  look about one to two cells wide in the captures) (`orig_play_band_9500.png`,
  `orig_play_band_8300.png`, `orig_trick2_row_topple_11356.png`).
- **A small gold arrowhead lies flat on the lane ahead of Mr. Domino.** It is a yellow-gold triangle with
  a dark edge, on the tile ahead of him, and it points the way the lane goes from there (which is the
  way the dominoes will fall / the way the run continues). In `orig_play_band_8300.png` it sits ahead of
  him on the board; in `stage1_lap_2.png` (frames 9224 and 9256) it lies on the tile ahead of him and
  points along the next leg of the course.

## 2. What the disc decode says (decoded from the original overlay)

From the header and notes of `games_source/mr_domino_2_psx/tools/overlay_dis.py` (no disc image was needed
to read the notes; the decode was made from the owner's disc earlier):

- `CELL = 100`: one floor-board cell is 100 x 100 world units on both axes (line 94).
- Board cell to world: `world_x = X0 + 100*col`, `world_z = Z0 - 100*row`, using the measured
  `BOARD_ORIGINS` table of STAGE01's 11 boards (lines 59-61, 72-76). Every board cell therefore lands on a
  world grid of 100-unit squares.
- The walker's position is kept in 100-unit cell steps on the overlay (line 68), and the walker's start
  is a board cell (`0x80014ec8(startPos, map, col, row)`).
- **Floor tiles are fields of the floor-board cells**: the 4-bit tile/event number sits in bits 19..22 of
  the cell; the per-cell handler at `0x800197d0` reads `(cell >> 19) & 0xf` and dispatches to
  `0x80019b24`. STAGE01 has 30 special cells: kind 1 (9 cells, acceleration), kind 2 (11 cells,
  deceleration), kind 3 (2 cells, not verified), kind 14 (6 cells), kind 15 (2 cells, lap ends). Measured
  in a run: kind 1 doubles the speed for about 40 frames, kind 2 halves it for about 120 frames. Switches
  are also listed per board cell (`(map, col, row, pad)` in the switch table).
  So in the original, a floor tile and a switch belong to **one square board cell**.

## 3. What is inferred, not decoded

These points follow the captures by eye and are choices of this build, not decoded rules:

- The gold arrowhead's exact rule: which cell it sits on, how far ahead of Mr. Domino it is drawn, and
  its exact size and colours. This build draws a flat gold arrowhead (bright gold fill 255,230,70 with a
  dark brown outline 64,38,8) on the lane cell four cells ahead of the player, pointing from that cell to
  the next grid cell along his route. The captures show it closer (about one to two cells ahead) and it
  is hard to read there because it hides behind Mr. Domino at our camera angle, so this build keeps it
  further ahead.
- The number of cells a special tile covers: this build draws every floor tile (sprite 80 x 80 inside a
  98 x 98 rim) and every trick switch on exactly one 100 x 100 cell, snapped to the world grid. The
  original's blue double-chevron and orange zigzag look one to two cells wide in the captures.
- The checker tones: this build uses light (222,184,98) and dark (168,130,64) tiles, 88 x 88 inside a
  100 x 100 dark seam cell (48,32,16), taken by eye from the captures.
- What the original draws at a fork or branch junction: this build draws the branch rows on the same
  100-unit world grid, so branch and main loop share their fork and join cells.

## 4. What this build changed (39th build, 1 January 2027)

- **Routes** (`tools/gen_routes.py`): every campaign part is a rectilinear loop on the 100-unit grid
  (rectangles, and the Diner's L shape), corners at 90 degrees, no fillets, flat floor. Loops: stage 1
  [-2400,-1900,2400,1900] start -1000 (L 17216); stage 2 [-2500,-1800,2500,1800] start -1100 (L 17216);
  stage 3 Diner L [[-1000,2200],[2700,2200],[2700,300],[500,300],[500,-2600],[-2700,-2600],[-2700,2200]]
  (L 20416); stage 4 [-2500,-2200,2500,2200] (L 18816); stage 5 [-4300,-1000,4300,1000] start -2200
  (L 21216); stage 6 [-3400,-2300,3400,2300] start -1600 (L 22816); stage 7 parts [-1100,-800,1100,800] /
  [-1200,-900,1200,900] / [-1100,-800,1100,800] (L 7616 / 8416 / 7616); stage 8 [-1200,-900,1200,900]
  lane 240 (L 8416). Branches are rectilinear too: STOCKROOM DETOUR (stage 1, 4800), SHELF CLIMB
  (stage 2, 4000), SAND RAMP (stage 5, 4992), FOOTBRIDGE (stage 6, 4800). Every corner and the start sit
  on multiples of 100; the lap length is a multiple of 100 plus the 16-unit seam, so the snapped cells
  step one cell at a time. `gen_routes.py --check` enforces this. Tricks, tiles, intruder and branches
  keep their stage positions; pads and tiles are snapped to the 100-unit grid by `snap_part`.
  Scenery regenerated (`gen_stage_art.py`, scenery counts 92/86/79/89/80/114/83/54, no prop within
  lane+30 of the lane).
- **Board** (`src/main.c`, `draw_board_cell` / `draw_board`): one row of cells every 100 units along the
  main loop and every branch, a centre cell and the lane columns across it (perpendicular of the way in
  and the way out, so a corner is a cross of cells), every cell snapped to the world 100 grid and
  world-axis aligned. Each cell is a 100 x 100 dark seam quad behind an 88 x 88 tile in the checker tone
  of the world cell (sum of grid x and z parity).
- **Gold direction arrowhead** (`draw_dir_arrow`): two flat triangles (a notched arrowhead) in world
  coordinates on the snapped cell, bright gold with a dark underlay, on the lane cell four cells ahead
  of the player, pointing from that cell to the next cell on his route through corners.
- **Dominoes** (`place_cell`): every domino x/z is snapped to its 100-unit cell centre; all dominoes
  stand one per square cell in the walker's lane column.
- **Trick pads** (`draw_world` pad loop): one cell (dark rim 49, state-colour band 46, dark ring 39,
  stage material 37, gadget picture 35 half-extents), snapped, yaw 0; state colours red required / cyan
  optional / green armed / dim grey fired; a small state-coloured gem (radius 14) floats 140 units above
  an open pad.
- **Floor tiles** (`draw_world` tile loop): one cell (dark rim 49, pulsing colour 46, dark ring 43,
  original sprite 40 half-extents = 80 x 80), snapped, yaw 0. The big floating tile gem is gone: the
  one-cell tile with its rim and original sprite reads on the checker and no longer hides rows ahead.
- **Rule zone**: the freezer/lift/spill/conveyor zone is tinted as a two-tone checker of 100-unit cells
  on the board grid (bias -6, in front of the tiles).
- **Removed** from the 38th build: the smooth golden track band, kerbs and repeating chevrons; the
  cyan heading kite over the player; the gold gem over the first domino (it sat beside the player and
  read as a diamond, not as a gem). The straight-behind camera, the bottom-left course mini-map and the
  HUD stay.
- **Pad rugs** (`tools/gen_stage_art.py` `build_rugs`): the stage art rugs under the pads are snapped to
  the cell and shrunk to one cell (half 64/72) so the stage floor art matches the one-cell pads.

## 5. Checks made for the 39th build

- `python3 tools/gen_routes.py --check`, `gen_camera.py --check`, `make_track.py --check`,
  `stage_data.py --check`, `make_editor_data.py --check`: all pass.
- Host harness: 709 pass, 0 fail (`cc -std=gnu99 -O1 -w -I ds/tests/host/psx -o /tmp/domtest
  ds/tests/domino2_host_dump.c ds/tests/domino2_host_assets.c`); `node ds/tests/test_domino2.js`: 715
  pass, 0 fail; `node ds/tests/test_domino2_editor.js`: 114 pass, 0 fail; `nrknowledge.js` loads.
  Test expectations updated only for the new geometry: scenery counts (92/86/79/89/80/114/83/54), trick/tile
  `s` positions snapped to the grid, loop lengths and branch counts.
- Emulator (pcsx_rearmed, HLE BIOS, `ds/tools/emurun.py`): NOTAREAL splash, memory-card notice, title,
  Quick Mart run and attract demo. Seen in the final disc: the checkerboard of square cells with dark
  seams, one domino per cell, the gold arrowhead above Mr. Domino pointing up the lane and turning right
  at the first corner, one-cell recover tile (green cross) and one-cell trick pads (red rim required,
  green rim armed, with their gadget picture and small gem), the one-cell blue accel tile, the blue
  rule-zone cell checker, the trick cutscene camera on the board, the next-stage results flow. A bug
  found in this pass was fixed: the dark seam quad and the tile quad shared one ordering-table bias, so
  the seam drew in front of the tile and hid the far lane; the seam now sits at bias 4 behind the tile
  at -4.

## 6. NOT verified

- The original disc image is not on this machine now, so the original captures were not re-run in this
  pass and no new trace of the original board draw routine was taken. The board rules above rest on the
  stored captures and the earlier overlay decode only.
- The exact gold arrowhead rule, tile width and colours of the original (section 3 are inferred).
- Stages 2-8, branch forks and joins, and the trick cutscenes of those stages were not looked at in the
  emulator for this build (only generator checks, the host harness and the editor test cover them).
- Not run on the RG DS Plus or real hardware; sound was not heard.
