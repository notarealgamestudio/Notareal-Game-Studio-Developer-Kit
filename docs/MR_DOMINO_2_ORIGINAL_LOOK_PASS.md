# Mr. Domino 2: the original-look pass (40th build, 1 January 2027)

## 41st build addendum (1 January 2027): every track reads as one checkerboard

The owner said the original's track has a checkerboard kind of look on every level (some like concrete,
some like floor tiles), and that each walkable cell must be clearly separate so the player knows where a
domino can be placed. `src/main.c` now gives every board material a strong light/dark pair (a host check
keeps the RGB sum gap at 120 or more), adds material 9 concrete slabs (grey checker with aggregate specks)
and material 10 glazed tile floor (pale aqua/teal checker with a highlight edge), and sets the stage
boards to: Quick Mart wood / chessboard / red rug / green numbered per quarter (unchanged), Toy Store glazed
tile floor, Diner chessboard, Arcade neon, Beach wood planks, Train concrete slabs, Factory iron,
Battlefield field (`BM={0,10,1,4,0,9,7,8}`). The stage rule zone now uses the same world-grid parity as the
board checker and two strong tones of its colour, so the checker continues through the zone.
**Seen in pcsx_rearmed (HLE BIOS), all 8 stage boards:** the final disc shows the Quick Mart boards; temporary
one-stage boot builds (not committed, source restored) showed Toy Store tile checker, Diner chessboard, Arcade
neon, Beach wood planks, Train concrete slab checker, Factory iron and Battlefield field; every cell is a
separate square with dark seams. **Tests:** host 719 pass 0 fail; engine 725 pass 0 fail; editor 114 pass 0
fail; all five generator `--check` tools pass. **Not verified:** the RG DS Plus and real hardware, sound by
ear, the original disc (not on this machine); stages 2-8 material choices are this build's reading of the
owner's description, not captured proof.

The owner asked to make the game look more like the original 1998 game and not "a generic copy", after the
comparison in the previous session. All eight steps of that plan were built in this pass. This file records
what changed, why, and what was checked. The evidence for the original's look is the stored captures in
`shots/orig_events/` and the overlay decode in `games_source/mr_domino_2_psx/tools/overlay_dis.py`; see
`docs/MR_DOMINO_ORIGINAL_BOARD_AND_TILES.md` for that evidence (its sections 3 and 4 describe the pre-40th
look: rimmed tiles and the four-cell underlaid arrow were replaced in this pass). Every choice below that goes
beyond the captures is marked **inferred**.

## 1. High angled room camera

- **Original:** the play view looks down at the room from high and to the side; the lane runs diagonally on
  screen and the room floor, walls and objects stay in frame (`orig_play_band_8300.png`,
  `orig_play_lay_8600.png`, `stage1_lap_2.png`).
- **Change:** `tools/gen_camera.py` rail anchors are now back ~380, height ~1010, pitch ~54 degrees, yaw
  offset +34 degrees (the old rail was straight behind: back ~760, height ~720, pitch ~39, yaw 0). In
  `src/main.c` the chase camera aims 40 units ahead of Mr. Domino along the lane, so he sits in the lower
  part of the screen like the original; `chase_back_to` pulls in to 200 (was 420) and the fallback rail is
  the new view.
- **Inferred:** the exact numbers and the 34-degree side swing. The original's camera does not swing with
  every bend in the stored frames; the rail blends its anchors around the loop.

## 2. Flat printed tiles and a small gold kite

- **Original:** floor tiles are flat printed pictures on one cell (blue chevrons, orange zigzag, red cross,
  red gear) with no frame, ring, glow or floating gem; the gold marker is a small plain gold kite with a
  darker folded half and no outline, close ahead of Mr. Domino.
- **Change (`src/main.c`):** floor tiles are now the original sprites alone on the cell (40 half-extents,
  bias -11) with a white flash behind the sprite when hit; the rim, pulsing colour pad, inner ring and
  floating gem are removed. Trick switches are a flat state-colour square (44 half) with the gadget picture
  (36 half) on it; the rim, ring, material band and bobbing gem are removed. `draw_dir_arrow` is now a small
  two-tone gold kite (tip 34, back -26, side 28, notch -7; bright gold 252,214,64 and darker 206,158,36)
  with no dark underlay, on the lane cell two cells ahead (was four).
- **Inferred:** the kite's two-cell distance, size and the darker half; the state colours of switches.

## 3. Original-style status display (HUD) and the mini-map as an option

- **Original:** top left: a green gem over a vertical string of grey chain links, and a row of round silver
  beads; top right: the orange score with the small italic word "points"; bottom right: the domino tile, a
  yellow triangle and the piece count in yellow. No panels, no text bar, no map.
- **Change (`src/main.c`, `hud_play`):** redrawn to that layout and colour set. The stamina gauge is now
  seven chain links with holes under the green gem (silver, turning orange then red when low); the required
  tricks are a row of silver beads (gold = fired, orange = armed, grey ring = open); the score and "points"
  are orange; the counter is yellow. The three dark panels and the POWER bar and label are removed. The
  course mini-map is off by default and becomes a choice: OPTION has a new row "MINI-MAP OFF/ON" (fifth row,
  before OPENING).
- **Kept as this build's own additions (not in the original):** the stage rule cue line, the ACCEL popup,
  the TIME ATTACK clock and the optional mini-map.

## 4. Per-stage boards instead of one tan checker

- **Original:** the floor of each room is made of boards: a gold-brown wood strip, a raised blue-and-white
  chessboard in a wooden frame, a red rug with gold trim, a green numbered board; the cells show grain,
  cloth and number detail.
- **Change (`src/main.c`, `BMAT` / `board_mat` / `draw_board_cell`):** nine board materials with two tones,
  a seam colour and printed cell detail (wood grain lines, gold rug trim, numbered corner pips, sand ripples,
  steel rivets, iron hazard edges, field tufts). The Quick Mart (stage 1) turns through the original stage
  1's four boards round its main loop (wood planks, chessboard, red rug, green numbered board, a quarter of
  the loop each); its branch is wood planks. The other stages each use one material that fits the theme:
  Toy Store red rug, Diner chessboard, Arcade neon, Beach sand, Train steel, Factory iron, Battlefield
  field. The board is drawn one cell wider each side (lane columns plus an outer ring cell).
- **Inferred:** the colour values, the quarter split on stage 1, and which material each other stage takes.
  Boards are not raised as 3D steps (the original's chessboard sits on a raised wooden frame).

## 5. Rooms: dark wood floor and walls

- **Original:** dark wood parquet around the boards, room edges; colours are dark and muted.
- **Change (`tools/gen_stage_art.py`):** the Quick Mart is no longer a bright white shop floor: its room
  floor is a dark wood parquet made of flat planks in the palette's one wood tone C(132,92,52) with black
  seams (four plain plank room boards: 4 horizontal, 4 vertical, 3 horizontal with grain, 3 vertical with
  grain; road and edge strips in the same tone), no dither and no accent dots, `floor_dim` (0.90, 0.86),
  new `floor_flat` path in `make_floor_slots`. A two-tone wood painter was tried first and came out as
  orange/black speckle: the floor slots share palette 0/1, which hold only one brown, and a palette-cache bug
  in `Atlas.save` (the nearest-colour cache was keyed by colour only, so slots on palette 1 could take
  palette 0's index) made it worse; both are fixed (cache keyed by palette and colour), so the room floor
  renders as clean brown planks. Six of the other seven stages' room floors are darkened by 0.06 to 0.20
  (Train unchanged at 0.74, 0.62). The perimeter kerb walls are raised from 140 to 240 units in the stage
  art.
- **Inferred:** the exact tones; the original's rooms differ per stage and only stage 1 captures exist.
- **Not seen:** the 240-high walls were not in frame in the reviewed emulator shots.

## 6. Objects on and beside the cells

- **Original:** chess pieces, dice, gift boxes and machines sit on and beside the board cells.
- **Change (`tools/gen_stage_art.py`):** `SCEN_CFG` gained two "board edge" rows per stage at lat 300, the
  board's outer ring column for the 220 and 240 lanes (both sides of the lane). `place_scenery` recognises
  them (`edge`) and snaps each object to the centre of an outer ring cell: milk/cereal/soda on the Quick
  Mart board, blocks and ball on the Toy Store board, ketchup and chef boxes on the Diner board, tokens,
  beach balls and gulls, tickets, barrels, blocks, marbles and soldiers. Scenery counts became
  128/128/128/128/128/128/121/90 (stages 1-6 reach the 128-prop limit in `stage_data.py`, so their
  outermost edge row is cut there).
- **Inferred:** which object stands where; the originals are real modelled chess pieces and dice.

## 7. Colours and tone

- Boards use darker, richer tones with clear seams; rooms are darker (section 5); the gold kite, tiles and
  HUD use the original's orange/yellow/silver set. Cell seams stay visible so the spaces can be counted.

## 8. Small details

- **Green pre-placed dominoes:** `src/main.c` uploads a green domino palette at VRAM (768, 481) (same
  16-colour layout as the white domino palette, body bright green) and draws four green dominoes standing on
  the board's outer ring at the start of every part, like the original's pre-placed green rows. They are
  decorative and never fall.
- **Domino size:** checked against one cell in the emulator shots; unchanged (the domino is about two thirds
  of a cell wide and stands on the cell centre).
- **Trick cutscene:** `draw_cut_fx` adds a rotating ring of ten gold sparks around the firing pad (like the
  original's ring of light around a firing trick). The cutscene camera and popup text are unchanged.

## Checks made for the 40th build

- Generators: `python3 tools/gen_camera.py`, `gen_stage_art.py` (regenerated all eight stages' art and JSON),
  `stage_data.py`, `make_editor_data.py`; all five `--check` tools pass (`gen_routes.py`, `gen_camera.py`,
  `make_track.py`, `stage_data.py`, `make_editor_data.py`).
- Host harness: 718 pass, 0 fail. Six checks are new (4 for the OPTION MINI-MAP row and toggle, 2 for
  `board_mat`); the camera-rail B10, scenery-count and arrow-offset checks were existing checks edited.
  `node ds/tests/test_domino2.js`: 724 pass, 0 fail; `test_domino2_editor.js`: 114 pass, 0 fail.
- Emulator (pcsx_rearmed, HLE BIOS, `ds/tools/emurun.py`), final disc after the audit fixes: boot notice,
  title, attract run; Quick Mart run: the high angled view with the lane running up-right and Mr. Domino in
  the lower centre, dark wood parquet room (brown planks, black seams), wood board turning to the blue/white
  chessboard, red rug (with the blue freezer-zone checker) and green numbered board, objects standing on the
  board's outer ring cells (shelves, milk, produce, cartons), flat recover/accel tiles and flat switches, the
  small two-tone gold kite ahead and turning with the lane, the original-style HUD (green gem, chain links,
  silver beads, orange score and "points", yellow counter; "60 points" at the end), green pre-placed dominoes
  at the start, a long row of white dominoes from the held lay button, the Quick Mart rule cue. An earlier
  run of the same day also showed the lap returning to the wood board. The front end (boot notice, title,
  attract run) still plays.

## NOT verified

- The RG DS Plus and real hardware, and sound by ear.
- Stages 2-8, their board materials, room floors, edge objects, regenerated textures and cutscenes were not
  viewed in the emulator (only generator, host and editor checks cover them).
- The room walls (240 high) were not in frame in the reviewed shots.
- The OPTION mini-map row was checked by the host harness, not viewed on screen.
- The trick cutscene gold spark ring was not seen in an emulator frame (host runs pass through the cutscene
  code without a fault).
- The original disc was not re-run; the original's real camera angles, materials and objects for stages
  2-8 are not known, so those are this build's choices.
