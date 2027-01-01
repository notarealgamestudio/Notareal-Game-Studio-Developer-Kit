# Mr. Domino 2: the original-look pass (40th build, 1 January 2027)

The owner asked to make the game look more like the original 1998 game and not "a generic copy", after the
comparison in the previous session. All eight steps of that plan were built in this pass. This file records
what changed, why, and what was checked. The evidence for the original's look is the stored captures in
`shots/orig_events/` and the overlay decode in `games_source/mr_domino_2_psx/tools/overlay_dis.py`; see
`docs/MR_DOMINO_ORIGINAL_BOARD_AND_TILES.md` for that evidence. Every choice below that goes beyond the
captures is marked **inferred**.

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
  every bend in the stored frames; ours eases 30 units closer and 40 units lower on bends.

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
  tricks are a row of six-pixel silver beads; the score and "points" are orange; the counter is yellow. The
  three dark panels and the POWER bar and label are removed. The course mini-map is off by default and
  becomes a choice: OPTION has a new row "MINI-MAP OFF/ON" (fifth row, before OPENING).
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
  floor is a dark wood parquet in flat planks (new `pwood` painter with no dither, so the 16-colour palette
  shows clean boards, not speckle) at `floor_dim` (0.68, 0.54) with a `floor_flat` flag. The other seven
  stages' room floors are darkened (dim values lowered by about 0.08-0.12). The perimeter kerb walls are
  raised from 140 to 240 units so each room has walls.
- **Inferred:** the exact tones; the original's rooms differ per stage and only stage 1 captures exist.

## 6. Objects on and beside the cells

- **Original:** chess pieces, dice, gift boxes and machines sit on and beside the board cells.
- **Change (`tools/gen_stage_art.py`):** `SCEN_CFG` gained two "board edge" rows per stage (lat 400, both
  sides of the lane). `place_scenery` recognises them (`edge`) and snaps each object to the centre of an
  outer ring cell: milk/cereal/soda on the Quick Mart board, blocks and ball on the Toy Store board,
  ketchup and chef boxes on the Diner board, tokens, beach balls and gulls, tickets, barrels, blocks,
  marbles and soldiers. Scenery counts became 128/128/128/127/128/128/107/69 (stages 1-6 reach the
  128-prop limit in `stage_data.py`, so their outermost edge row is cut there).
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
- Host harness: 718 pass, 0 fail (3 new checks: the Quick Mart four-board turn and the other stages'
  materials; the OPTION MINI-MAP row and its toggle; the new camera rail values; the updated scenery counts
  and arrow rule). `node ds/tests/test_domino2.js`: 724 pass, 0 fail; `test_domino2_editor.js`: 114 pass,
  0 fail.
- Emulator (pcsx_rearmed, HLE BIOS, `ds/tools/emurun.py`), final disc: NOTAREAL boot notice, title, attract
  run; Quick Mart run: the high angled view with the lane running up-right and Mr. Domino in the lower
  centre, dark wood parquet room, wood board turning to the blue/white chessboard, red rug, green numbered
  board and back to wood on lap 2, objects standing on the board's outer ring cells, flat recover/accel
  tiles and flat switches, the small two-tone gold kite ahead and turning with the lane, the original-style
  HUD (green gem, chain links, silver beads, orange score and "points", yellow counter), green pre-placed
  dominoes at the start, a long row of white dominoes from the held lay button, the Quick Mart rule cue.
  The front end (boot notice, title, attract run) still plays.

## NOT verified

- The RG DS Plus and real hardware, and sound by ear.
- Stages 2-8, their board materials, room floors, edge objects and cutscenes were not viewed in the
  emulator (only generator, host and editor checks cover them).
- The OPTION mini-map row was checked by the host harness, not viewed on screen.
- The trick cutscene gold spark ring was not seen in an emulator frame (host runs pass through the cutscene
  code without a fault).
- The original disc was not re-run; the original's real camera angles, materials and objects for stages
  2-8 are not known, so those are this build's choices.
