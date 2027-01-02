# The original Mr. Domino board: square cells, dominoes and direction

> **Note (44th build, 1 January 2027):** the owner said the game's corner turns were impossible sharp moves that
> did not match the original, and asked to measure how the original turns corners. Measured from the retail disc
> in pcsx_rearmed: the original turns a corner on a 45-degree diagonal run of 100-unit cells (4 diagonal steps /
> 400 x 400 at the centre lane from cell (3,7) to (7,3); 7 diagonal steps / 8 cells / 700 x 700 in the lane shifted LEFT
> 300 units), headings change in 45-degree steps and the diagonal runs at the normal world speed. The "corners
> are square turns" line in section 1 describes only the static floor lattice seen in those captures; through a
> corner the walker and the cell row run on the diagonal (a 400-unit chamfer, or 300 on the short stage 7/8
> leg). This build's routes, board cells, arrow, editor and tests now do that: see the 44th build entry in
> `docs/SESSION_LOG.md`.


> **Note (41st build, 1 January 2027):** every board material now has a strong light/dark checker pair and a
> dark seam, and the track adds concrete slab (Train Station) and glazed tile-floor (Toy Store) materials so
> every walkable cell is a clearly separate square; the stage rule zone keeps the world-grid checker. See the
> 41st build addendum at the top of `docs/MR_DOMINO_2_ORIGINAL_LOOK_PASS.md`.
>
> **Note (40th build, 1 January 2027):** the rimmed tiles and switches, the four-cell dark-underlaid gold
> arrowhead, the old HUD and the bright shop floor described in this file's "this build" paragraphs were
> replaced by the original-look pass: flat printed tiles and switches, a small plain two-tone gold kite two
> cells ahead, the original-style HUD (mini-map moved to an OPTION toggle), per-stage boards, a dark wood
> Quick Mart room floor and objects on the board's outer ring cells. See
> `docs/MR_DOMINO_2_ORIGINAL_LOOK_PASS.md`. The evidence from the original captures in this file is unchanged.


Notes written on 1 January 2027 for the Mr. Domino 2 fix (39th build), after the owner said the earlier
notes could not be trusted and asked to look at the direction of the square tiles under Mr. Domino in the
original game, and at how the dominoes sit on each tile. A later review of the first version of this file
found claims the captures do not prove; sections 1 and 3 are corrected and say plainly what is seen and
what this build chose.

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
`orig_events/stage1_lap_2.png` (3x6 sheet of frames 9224-10224 of the stage 1 run),
`orig_events/orig_trick5_band_12452.png`, `origy_8100_up.png`, `origy_8400_up.png`,
`origy_8700_up.png`, `original_1998_dominoes_behind_player.png`.

- **The floor is a board of square cells, in boards of different materials and widths.** The captures
  show a grey panel board around the lane, a gold wood/parquet strip, a blue-and-white chessboard (8 x 8
  squares in `stage1_chessboard.png`), a red checker mat and a green numbered board
  (`orig_play_band_8300.png`, `orig_play_band_9500.png`, `stage1_lap_2.png`,
  `orig_trick5_band_12452.png`). The dominoes stand one per square on these boards.
- **The stage 1 lane is a strip of square cells.** In `orig_play_band_8300.png` and
  `orig_play_band_9500.png` the lane under Mr. Domino is a wood-gold strip of square cells with dark seams;
  by eye it is about five to seven cells across. The seams run across and along the lane, so single
  square spaces can be counted. In `stage1_lap_2.png` the lane cells are square and line up one per
  domino.
- **Corners are square turns.** In `orig_play_band_8300.png`, `orig_play_band_9500.png`,
  `orig_trick5_band_12452.png` and `stage1_lap_2.png` the lane runs straight and turns at square angles;
  the cell lattice goes around the turn. No curved lane or diagonal ribbon is visible in these captures.
  (Static lattice only; see the 44th build note above: the walker's corner run is a 45-degree diagonal of cells.)
- **Dominoes stand one per square cell**, in a single line behind Mr. Domino. A standing domino is
  smaller than its square, so the tile shows around and between the dominoes; at the start of a run the
  dominoes already on the mats and the chessboard also stand one per square
  (`orig_play_lay_8600.png`, `original_1998_dominoes_behind_player.png`, `stage1_lap_2.png` frames 9840
  and 9872, `orig_play_band_8300.png`).
- **Special tiles cover about one square cell.** The blue double-chevron, the orange zigzag, the red cross
  and the red gear are drawn flat on the lane over about one square cell of the board by eye (not a
  multi-cell strip) (`orig_play_band_8300.png`, `orig_play_band_9500.png`, `stage1_lap_2.png` chessboard
  frames).
- **A small gold kite-shaped marker lies flat on the floor ahead of Mr. Domino** in
  `orig_play_band_8300.png` and `orig_play_band_9500.png`: a yellow-gold triangle/kite with a dark edge,
  about one to two cells ahead of him on the lane. That it is a direction marker, and its exact rule, is
  **inferred**: the captures show it in only these frames, it is small, and it is not clearly visible in
  `stage1_lap_2.png` (frames 9224-10224).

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

- The gold marker's function and rule: this build draws a flat notched gold arrowhead (bright gold fill
  255,230,70 with a dark brown underlay 64,38,8) on the lane cell four cells ahead of the player,
  pointing from that cell to the next grid cell on his route. The captures show a smaller gold kite
  closer to him (about one to two cells ahead) and show nothing about how it behaves at a corner or how
  far ahead it must be, so the shape, colours and four-cell distance are this build's choice.
- The lane width: the captures show boards of different widths (the chessboard is 8 x 8, the stage 1 gold
  strip about five to seven cells by eye), so no single width is proven. This build draws the board from
  the lane width: 7 cells (a centre cell and up to three cells each side) on the standard 300 half-width
  lane, 5 cells where the lane is narrower (stage 8, lane 240).
- The exact footprint of special tiles: this build draws every floor tile (sprite 80 x 80 inside a
  98 x 98 rim) and every trick switch on exactly one 100 x 100 cell, snapped to the world grid. The
  captures only show that they cover about one square cell.
- The checker tones: this build uses light (222,184,98) and dark (168,130,64) tiles, 88 x 88 inside a
  100 x 100 dark seam cell (48,32,16), taken by eye from the captures; the original uses different
  materials per board.
- What the original draws at a fork or branch junction: this build draws the branch rows on the same
  100-unit world grid, so branch and main loop share their fork and join cells.
- The domino foot shadow: the original captures do not show a marked shadow patch; this build draws a
  small soft 50-unit brown patch (58,44,26) under each standing domino as its own choice.

## 4. What this build changed (39th build, 1 January 2027; review fixes included)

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
  of the world cell (sum of grid x and z parity). A branch is an open route: its last row steps onto the
  join cell on the main loop (the review found that this row wrapped to the fork cell instead).
- **Gold direction arrowhead** (`draw_dir_arrow`): two flat triangles (a notched arrowhead) in world
  coordinates on the snapped cell, bright gold with a dark underlay, on the lane cell four cells ahead
  of the player, pointing from that cell to the next cell on his route through corners. On a branch the
  arrow follows the join back onto the main loop instead of wrapping to the fork.
- **Dominoes** (`place_cell`): every domino x/z is snapped to its 100-unit cell centre; all dominoes
  stand one per square cell in the walker's lane column. The foot shadow was a 78 x 78 dark square
  (24,22,36) that hid the cell tile under each standing domino; the review fix makes it a 50 x 50 soft
  brown patch (58,44,26), so the cell tile shows around a standing domino.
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
- **Pad rugs** (`tools/gen_stage_art.py` `build_rugs`): each pad rug is drawn 128 units across (half 64,
  material) on 144 units (half 72, dark border): one cell plus a 14/22-unit border, **not** one cell. It
  is a quad of the stage art floor mesh, which the game draws at `ZB_FLOOR` (60) behind the board cells,
  so the pad seen in play is the one-cell `draw_world` pad; the rug is not the pad.

## 5. Checks made for the 39th build

- `python3 tools/gen_routes.py --check`, `gen_camera.py --check`, `make_track.py --check`,
  `stage_data.py --check`, `make_editor_data.py --check`: all pass.
- Host harness: 712 pass, 0 fail (`cc -std=gnu99 -O1 -w -I ds/tests/host/psx -o /tmp/domtest
  ds/tests/domino2_host_dump.c ds/tests/domino2_host_assets.c`); `node ds/tests/test_domino2.js`: 718
  pass, 0 fail; `node ds/tests/test_domino2_editor.js`: 114 pass, 0 fail; `nrknowledge.js` loads.
  Test expectations updated only for the new geometry: scenery counts (92/86/79/89/80/114/83/54), trick/tile
  `s` positions snapped to the grid, loop lengths and branch counts.
- **New grid checks (host harness section 13e, added by the review):** over every stage, part and route
  (more than 1500 board rows), every 100-unit row snapped to the 100-unit grid steps exactly one 100-unit
  cell along one world axis; the arrowhead's cell-to-cell step is one axis step at every cell on main
  loops and branches; and the board turns right angles on the grid (more than 20 corner rows).
- Emulator (pcsx_rearmed, HLE BIOS, `ds/tools/emurun.py`): NOTAREAL splash, memory-card notice, title,
  Quick Mart run and attract demo. Seen in the final disc: the checkerboard of square cells with dark
  seams, one domino per cell with the cell tile visible around each standing domino, the gold arrowhead
  on the lane ahead pointing up the lane and turning right at the first corner, one-cell recover tile
  (green cross) and one-cell trick pads (red rim required, green rim armed, with their gadget picture
  and small gem), the one-cell blue accel tile, the blue rule-zone cell checker, the trick cutscene
  camera on the board, the next-stage results flow. Bugs found and fixed in this pass: the dark seam
  quad and the tile quad shared one ordering-table bias, so the seam drew in front of the tile and hid
  the far lane (seam at bias 4, tile at -4); the 78-unit foot shadow hid the cell tile under each
  domino; the branch's last board row and the arrowhead at a branch end wrapped to the fork instead of
  the join.

## 6. NOT verified

- The original disc image is not on this machine now, so the original captures were not re-run in this
  pass and no new trace of the original board draw routine was taken. The board facts above rest on the
  stored captures and the earlier overlay decode only.
- The original's gold marker function and exact rule, the lane width, the tile footprint, the checker
  colours and the fork/junction drawing (section 3 are inferred).
- Stages 2-8, branch forks and joins, and the trick cutscenes of those stages were not looked at in the
  emulator for this build (only generator checks, the host harness and the editor test cover them).
- Not run on the RG DS Plus or real hardware; sound was not heard.
