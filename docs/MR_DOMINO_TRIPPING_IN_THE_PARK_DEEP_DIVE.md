# No One Can Stop Mr. Domino — Stage 4 "Tripping in the Park": full park map and rules

Date: 29 December 2026. Author: Freebuff. Companion to `docs/MR_DOMINO_STAGES_4_6_DEEP_DIVE.md`
(stage 4 and stage 6 design study), `docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md` (original rules) and
`docs/MR_DOMINO_FUNCTION_DEEP_DIVE.md` (measured score, clock, buttons and pause).

Question from the owner: "I want you to take a deep dive on the way that tripping in the park
functions in the original to have a better understanding".

This pass measured the park on the original US disc and in pcsx_rearmed (HLE BIOS): all 18 board
world origins, the lane graph, the 9 switches, the 74 tile cells, the start state, lane steering,
the outer lap and the tile effects seen on it. Sources are marked:

- **Decoded** = read from the owner's US disc (`STAGE04.BIN`) with `tools/overlay_dis.py`.
- **Run** = seen in pcsx_rearmed on the original disc with a scripted pad and RAM trace.
- **Guide** = game manual, GameFAQs FAQ 4684, speedrun.com guide, RetroAchievements.
- **Open** = not measured yet.

![Stage 4 park map: board cells, tiles, switches and lane graph](../shots/mr_domino_stage4_park_map.png)

The map above is drawn from the decoded `STAGE04.BIN`: board cells, tile cells, 9 switch cells,
81 lane nodes and links, and the start point. Coordinates are world units; north is +Z.

---

## 1. Short answer

**Tripping in the Park is one connected park on 18 floor boards, not a ring with a few side
alleys.** It has 1,078 different walkable cells, 81 lane nodes, 7 forks, 9 switches, 74 special
tile cells, 5 trick lamps on the HUD, 155 dominoes at the start and a SLOW day clock that starts
at 2,790.

- **Two main circuits share the same park.** The **outer circuit** (37 nodes) runs round the
  outside: north side, north-east corner, east side, south side, west side and back to the start
  line. The **centre network** cuts through the middle: boards 12, 13, 14, 15, 16 and 17. Four
  links connect the two, and each fork rejoins the network. The lane graph has no dead end.
- **The start line is on the edge between node 0 and node 1**, at board 4 cell (1,30), world
  (-3150, 850). Node 0 is just behind the start line; node 1 is the first fork, 1,050 units
  north. A lap that returns along node 0 to the start edge can hit the first domino again.
- **The clear needs 5 fired switches.** There are 9. The five lowest scores — switches 1 to 5,
  100 to 150 — all sit beside the outer circuit. Switch 6 (170) is also beside the outer circuit.
  Switches 7, 8 and 9 (200, 250, 300) are on the centre network or its west bypass. The speedrun
  guide's "5 required switches plus one extra" fits switches 1 to 5 plus switch 6. The overlay
  stores no required flag, so the exact clear rule is **Open** (see §4).
- **Kind 15 tiles are reset gates, not the normal lap end.** On stage 4 they freeze the runner
  for about 166 frames and send him back to the start cell; the normal lap end is the first-domino
  bump. There are 4 gates: board 4 (6,14), board 4 (13,13), board 7 (5,6) and board 9 (3,11).
- **Special tiles change speed, score and the day clock.** Measured on the outer lap: accel gives
  about 100 units in 6 frames and +3 points every 2 frames; decel gives about 100 units in 28
  frames and -1 point every 2 frames; the recover/stall tile (kind 3) stops the runner about 45
  frames and refills the day clock (1,408 -> 2,490 in the measured run).

---

## 2. Coordinates and the 18 boards (decoded + run)

World coordinates use a 100-unit cell grid:

    world_x = X0 + 100 * col
    world_z = Z0 - 100 * row

`X0` and `Z0` are the centre of column 0, row 0 of that board. The cell size is 100 x 100 units.
The shared world state read in the run was:

| Item | RAM address | Notes |
|---|---|---|
| Board map (u16 low), column (u16 high) | `0x800B2D90` | map 0..17 |
| Row (u16) | `0x800B2D94` | |
| World X, Z (s16) | `0x800B2E80`, `0x800B2E84` | Y at `0x800B2E82` |
| Score (u32) | `0x8008CEE0` | starts 0 |
| Day clock (u16) | `0x800B2D54` | stage 4 SLOW starts 2,790 |
| Stage (u8) | `0x800B2D98` | 4 on this stage |

### 2.1 Board origin table

| Board | Size (col x row) | Origin (X0, Z0) | Walkable cells | Tile cells by kind |
|---|---|---|---|---|
| 0 | 18 x 3 | (-2350, -3750) | 54 | 1, 2, 14 |
| 1 | 9 x 9 | (-3250, -3150) | 24 | 1, 3, 14 |
| 2 | 3 x 27 | (-3250, -450) | 59 | 1, 2, 14 x4 |
| 3 | 9 x 12 | (-3250, 750) | 50 | 1 x3, 2, 14 |
| 4 | 21 x 31 | (-3250, 3850) | 145 | 1 x3, 2 x4, 3, 14 x3, 15 x2 |
| 5 | 24 x 19 | (-1150, 3850) | 145 | 1 x3, 2 x2, 14 |
| 6 | 10 x 3 | (1250, 3450) | 30 | 2, 14 |
| 7 | 9 x 9 | (2250, 3450) | 24 | 1, 2, 15 |
| 8 | 4 x 19 | (2750, 2550) | 58 | 1 x2, 2, 14 x3 |
| 9 | 8 x 19 | (2650, 650) | 66 | 3, 14, 15 |
| 10 | 14 x 19 | (1750, -1250) | 116 | 1 x3, 2 x4, 14 |
| 11 | 37 x 9 | (-550, -3150) | 113 | 1 x2, 14 x2 |
| 12 | 32 x 2 | (-450, 850) | 41 | 1, 2, 3, 14 |
| 13 | 1 x 20 | (950, 650) | 20 | none |
| 14 | 30 x 2 | (-1250, -1350) | 53 | 1 x2, 2 |
| 15 | 2 x 14 | (-1250, -50) | 17 | 14 |
| 16 | 8 x 8 | (-1250, 750) | 15 | none |
| 17 | 17 x 12 | (-2950, -450) | 49 | 2, 3, 14 x2 |

Total: **1,079 walkable cell entries, 1,078 different world cells**. One seam cell is shared:
board 14 row 0 column 0 and board 15 row 13 column 0 are both world (-1250, -1350).

The start is board 4 cell (1,30): `world_x = -3250 + 100 = -3150`,
`world_z = 3850 - 3000 = 850`.

**How each origin was checked (Run):**

- Boards 0 to 11 were crossed in a runtime trace, and each cell matched its world position and
  the board next to it. Boards 2 and 3 were checked on the returning outer lap: board 2 entry
  cell (0,26) = (-3250, -3050), board 3 entry cell (0,11) = (-3250, -350), board 4 return cell
  (0,30) = (-3250, 850).
- Boards 12 to 17 have no start and were not crossed by that lap. Their origins come from
  unmatched scenery props and from the lane/prop chain: board 12 (-450, 850), board 14
  (-1250, -1350), board 17 (-2950, -450), then boards 13, 15 and 16 from the cells that connect
  them. Board 14/15 share the seam cell above. These six origins are **decoded/inferred**, not
  run-verified.

The lane graph links agree with the board cells on all 18 boards: every node sits on a walkable
cell (or next to one) and every consecutive link runs along board cells.

---

## 3. The route graph: 81 nodes, 7 forks, no dead ends

The overlay holds 24-byte lane nodes. Each node has a `next` target and a `branch` target (-1
when there is no branch). On stage 4, **7 nodes are forks**: 1, 18, 22, 42, 51, 62 and 69. Every
fork offers two ways round a piece of the park and both ways come back to the same network.

| Fork node and world (x, z) | `next` arm | `branch` arm | Where it rejoins |
|---|---|---|---|
| 1 (-3100, 1900) | 2-3-4 | 5-6-7 | 8 (-1950, 3150), corner cut on board 4 |
| 18 (2950, 1450) | 19 -> 41 -> 42 | 20-21-22 | 42 goes west to the centre; 22 goes south to the east side |
| 22 (2950, 0) | 23 -> 69 | 24-25-26-27-28-29 -> 30..40 -> 0 | `next` cuts to node 69; `branch` is the outer south-west lap |
| 42 (1650, 800) | 43 -> 45..50 | 44 -> 76-77-78-79-80 | 51 (-1250, -1400), the west bypass |
| 51 (-1250, -1400) | 52 -> 56..61 | 53-54-55 -> 40 | 40 on the outer west side |
| 62 (-950, 2050) | 63 -> 66-67 | 64-65-68 | 12 (1150, 3350), corner cut round board 5 south side |
| 69 (2250, -1550) | 70 -> 75 -> 48 | 71-72-73-74 -> 30 | 48 on the centre line; 30 on the outer south side |

How the pieces fit:

- **Start and first fork.** The start cell (-3150, 850) is on edge 0 -> 1. Node 0 (-3100, 500)
  is behind the start line. Node 1 (-3100, 1900) is the first fork. Both arms 2-3-4 and 5-6-7
  run north-east across board 4 and meet at node 8 (-1950, 3150).
- **Outer circuit (37 nodes).** From start: 0 -> 1 -> 2-3-4 (or 5-6-7) -> 8 -> 9 -> 10 -> 11
  -> 12 -> 13 -> 14 -> 15 -> 16 -> 17 -> 18 -> **branch 20-21** -> 22 -> **branch 24** ->
  25..29 -> 30..40 -> 0. It uses boards 4, 5, 6, 7, 8, 9, 10, 11, 0, 1, 2, 3 and back to 4. This
  is the lap the TAS-shifted run followed: board sequence 14 -> 5 -> 6 -> 7 -> 8 -> 9 -> 10 ->
  11 -> 0 -> 1 -> 2 -> 3 -> 4.
- **Centre network.** If the runner follows `next` at node 18 (19 -> 41 -> 42), then `next` at
  42 gives 43 -> 45 -> 46 -> 47 -> 48 -> 49 -> 50 -> 51 -> 52 -> 56..61 -> 62 -> 63-66-67 ->
  12. It crosses the centre boards 12, 13, 14, 15, 16 and 17. The west bypass (branch at 42:
  44 -> 76..80 -> 51) skips board 13 and the centre corner. From 51, branch 53-54-55 runs west
  along board 14 to the outer west side at node 40.
- **Links between outer and centre.** At 22 `next` -> 23 -> 69 -> 70 -> 75 -> 48 enters the
  centre from the east. At 69 `next` -> 70 -> 75 -> 48 enters it from the south, while `branch`
  71..74 goes back out to the outer lap at 30. At 51 branch 53-55 -> 40 goes out to the west
  outer side. At 42 branch 44..80 connects to the centre at 51. So a player can cross between
  the two networks at four places; no choice blocks the lap.
- **Two local corner cuts.** Forks 1 and 62 only choose one side of a corner (same entry, same
  exit).

The lane graph is the guided line (the hint-tile route). The white cells on the map are wider
than the cyan line: steering moves the runner sideways across board cells, so tiles and switches
that sit one cell beside the cyan line can be reached from it.

---

## 4. Switches and the clear (decoded + guide + run)

The switch table has 9 records of 8 bytes `(map, col, row, 0)`. Each switch has a small handler
that adds its score and no other effect. Switch table order, tile number, cell, world position
and score:

| # | Board | Cell (col,row) | World (x, z) | Tile no. | Score | Where it sits |
|---|---|---|---|---|---|---|
| 1 | 5 | (1,0) | (-1050, 3850) | 9 | 100 | North side, one cell north of the outer lane |
| 2 | 5 | (11,1) | (-50, 3750) | 10 | 110 | North side, one cell from the outer lane |
| 3 | 8 | (2,2) | (2950, 2350) | 18 | 120 | North-east side, one cell west of the outer lane |
| 4 | 10 | (12,16) | (2950, -2850) | 25 | 130 | South-east side, one cell west of the outer lane |
| 5 | 2 | (1,2) | (-3150, -650) | 0 | 150 | West side, one cell east of the outer lane |
| 6 | 11 | (21,2) | (1550, -3350) | 26 | 170 | South side, one cell north of the outer lane |
| 7 | 12 | (2,1) | (-250, 750) | 36 | 200 | West bypass/centre link |
| 8 | 3 | (7,1) | (-2550, 650) | 35 | 250 | Side lane east of the start road on board 3 |
| 9 | 14 | (20,0) | (750, -1350) | 40 | 300 | Centre network, board 14 |

The 9 scores are **100, 110, 120, 130, 150, 170, 200, 250, 300** (sum 1,530) and rise with
the switch number.

- **The HUD has 5 trick diamonds** at the top left, all grey at the start (run screenshot at
  frame 8,250). The five lowest switches (1 to 5) are in table order and all sit beside the
  outer circuit. This is the strongest reading for the "5 required" set: switches 1 to 5 are
  the safe outer-lap clear, switch 6 is the "extra" on the same circuit, and switches 7 to 9
  are the score detours on the centre/west routes.
- **The guide says:** "Tripping in the Park - 10000 Required - Full Combo of 5 required switches
  plus one extra is 11500 / Alt Method is 4 switches and then the 5 switches required for 11500
  (Health tile not needed but recommended)"; Japanese Wikipedia says the park does not need all
  gimmicks. RetroAchievements has "Off the Beaten Path in Tripping in the Park: Take an alternate
  route ... and activate a trick tile".
- **Open:** the overlay has no "required" flag for a switch, and the 9 handlers only add score.
  The clear count 5 is in stage data or EXE logic. Whether the game counts **any five fired
  switches** or a fixed five, and whether switches 6 to 9 are the optional four, was not proved
  by firing switches in this pass. The table order, scores and positions above give the
  five-lowest / four-highest split; that split is consistent with the guide but not confirmed.

---

## 5. Tiles: counts, positions and measured effects

There are **74 special tile cells** in stage 4, more than any other stage:

| Kind | Decoded name in stage 1 | Cells in stage 4 | Measured on stage 4 (run) |
|---|---|---|---|
| 1 | accel | 23 | About 100 units in 6 frames and +3 points every 2 frames while active |
| 2 | decel | 19 | About 100 units in 28 frames and -1 point every 2 frames for about 140 frames |
| 3 | stall / recover | 5 | Stops about 45 frames, refills the day clock 1,408 -> 2,490, keeps score |
| 14 | drag | 23 | Not isolated here; stage 1 decode: speed about 30 % for about 45 frames |
| 15 | goal / lap end (stage 1) | 4 | On stage 4: reset gate — freeze, then warp back to the start cell |

The 74 cells split by board as shown in §2.1. World coordinates of any tile cell use the same
`X0 + 100*col`, `Z0 - 100*row` rule.

### 5.1 Measured tile effects on the outer lap (run)

Pads were checked in the trace and the speed is read from successive world positions. No pad
button was held during these stretches unless stated.

- **Accel (kind 1).** On board 3, cell (0,6), world (-3250, 150), the runner went from row 6 to
  row 0 on board 3 at about 100 units in 6 frames (normal is about 100 units in 10–14 frames).
  Points rose by +3 every 2 frames from frame 11,749 to 11,819 (score 461 -> 524, 70 frames).
  A later accel cell on board 4 (1,22), world (-3150, 1650), gave +3 every 2 frames from frame
  12,081 to 12,113 (score 569 -> 620, 32 frames). In an earlier run with UP held, the same
  tile still gave 6-frame cells and +9 points per 6 frames. So accel both speeds the runner and
  scores at a higher fixed rate; two nearby cells on board 3 extended the effect.
- **Decel (kind 2).** On board 2, cell (0,21), world (-3250, -2550), cells took 28 frames per
  100 units (about 3.6 units per frame). Score fell by -1 every 2 frames from frame 11,275 to
  11,409 (531 -> 461, 134 frames); it then stayed at 461 with no button held. The effect lasts
  through several cells (about 140 frames), not one cell.
- **Stall / recover (kind 3).** On board 1, cell (3,3), world (-2950, -3450), the runner stopped
  at world (-2939, -3461) from frame 11,065 to about 11,110 (about 45 frames). At frame 11,089
  the day clock jumped from 1,408 to 2,490 (score stayed 531). Stage 1's decode of the same kind
  shows a 50-frame stop and zeroed pending chain points; on stage 4 it clearly refills the day
  clock. This is the "health tile" the guide recommends.
- **Drag (kind 14).** 23 cells; not crossed in isolation in this pass. Stage 1 decode says speed
  drops to about 30 % for about 45 frames. Treat the stage 4 values as Open.
- **Reset gate (kind 15).** Four cells: board 4 (6,14) = (-2650, 2450), board 4 (13,13) =
  (-1950, 2550), board 7 (5,6) = (2750, 2850), board 9 (3,11) = (2950, -450).
  - No-input hit at board 4 (6,14): the runner froze about 166 frames (about 8,479 to 8,645),
    then returned to the start cell (4,1,30) = (-3150, 850), with score kept.
  - On the returning outer lap, hit at board 4 (6,14) at frame 12,339: frozen for 166 frames
    with the day clock frozen too; at the end of the freeze the score went 620 -> 20, and on
    the next frame the runner was at the start cell (4,1,30) with clock 1,957. The 600-point
    drop after a laid lap is **Open** (it may wipe pending row/placement points or reset the
    row); empty-handed hits do not drop the score.
  - In stage 4 this tile is a reset gate back to the start, not the normal lap end. The lap end
    is the first-domino bump.

---

## 6. Start state, steering and the outer lap (run)

The run used the original US disc in pcsx_rearmed with an instrumented frontend reading the RAM
addresses above.

- **Start state at frame 8,305:** stage 4, cell (4,1,30), world (-3150, 850), score 0, day
  clock 2,790, stock **155** dominoes (HUD zoom shows `155`), 5 grey trick diamonds. The stage
  card is gone and Mr. Domino is in READY/running state. (The old stage table's 150 was a guide
  value; the original shows 155 with the default Mr. Domino on SLOW.)
- **No input:** the runner follows the board path and hits reset gate (6,14) on board 4 after
  about 170 frames, freezes 166 frames and returns to the start.
- **Lane steering:** holding RIGHT for 8 frames did not move a lane; 12 to 16 frames shifted one
  lane (column 1 -> column 2) and led onto the safe path board 4 -> 5 row 2 -> 5 column 12;
  40 frames shifted two lanes. Shift amount depends on when the pad is pressed and on the cell.
- **Day clock:** starts at 2,790 on stage 4 SLOW, falls by 1 every 2 frames while running and
  pauses during the reset-gate freeze. It is higher than the 2,640 measured on stage 1, so the
  day length is per stage. The recover/stall tile refills it to 2,490 in the measured run.
- **Outer lap (TAS-shifted replay):** menu shortcut, stage patch, then TAS pad replay offset by
  -11,707 frames, with a 20-frame earlier LEFT at frame 9,240 to clear the reset gate. The run
  started at frame 8,305 and completed the outer circuit boards 4 -> 5 -> 6 -> 7 -> 8 -> 9 -> 10
  -> 11 -> 0 -> 1 -> 2 -> 3 -> 4, then hit reset gate (6,14) at frame 12,339 and warped to the
  start at 12,341. Along this lap the runner crossed the recover tile on board 1 (clock refill),
  the decel tile on board 2 (score drain), the accel tile on board 3 (score gain) and a second
  accel on board 4. No switch handler was seen to fire in this pass: the run stayed on the outer
  lane and the switch pads sit one cell beside it, and no domino chain reached a switch pad
  before the reset gate.
- **Score at the start and on the throttle:** score starts at 0. UP adds +1 point every 2 frames
  and DOWN takes -1 every 2 frames (from the function deep dive, re-seen here); the accel and
  decel tiles override this rate while active.

---

## 7. What is still open

1. **The clear rule.** Does the game count any 5 fired switches, or a fixed set? The 100..150
   switches (1 to 5) match the guide's five required and sit on the outer lap; switch 6 is the
   likely "extra"; 7 to 9 are the detours. Disassemble the stage clear / HUD lamp code or fire
   switches in a controlled run to confirm.
2. **Reset gate score drop.** Why the gate dropped score 620 -> 20 after a laid lap, and whether
   it also wipes the laid dominoes and fired switches. Empty-handed hits keep the score.
3. **Origins 12 to 17 in runtime.** All 18 origins and all 74 tile world positions now have a
   derived value; boards 12 to 17 were not crossed in the verified lap.
4. **Switch firing and a full chain.** No switch was fired or chain bump completed in this pass.
   The guide's 5 + 1 full combo, the prop pairings and the side-route switch sequence are still
   guide evidence, not a measured clear.
5. **Exact durations** for accel, drag and stacked tiles; the accel and decel runs were measured
   on long straight cells only. The 155 starting stock is measured for default Mr. Domino on
   SLOW; other characters were not checked.

---

## 8. Evidence and scratch files

- Decode: `/tmp/STAGE04.BIN` re-decoded with
  `games_source/mr_domino_2_psx/tools/overlay_dis.py` (boards, switch table, tile cells, lane
  grid, props, origins table above). Original disc data stays out of git.
- Runtime: `/tmp/fe_trace` with `pcsx_rearmed_libretro.so`, original US disc track 1 at
  `/tmp/orig4.cue`; traces `/tmp/t4_9000.ram`, `/tmp/tas3_trace.csv`, `/tmp/tas4_trace.csv`,
  `/tmp/tr_r8.csv`, `/tmp/tr_r12.csv`, `/tmp/tr_r16.csv`, `/tmp/tr_r20.csv`, `/tmp/s2_trace.csv`;
  screenshots `/tmp/t4tas/*.png`, `/tmp/s2shots/*.png`. Scratch files are not in git.
- Map drawing: `shots/mr_domino_stage4_park_map.png` (new; board cells, tile cells, switches,
  lane nodes and links from the decode above).
- Other repo notes: `docs/MR_DOMINO_STAGES_4_6_DEEP_DIVE.md` §2, `docs/MR_DOMINO_2_PLAN.md`
  §28–29, `docs/MR_DOMINO_ORIGINAL_GAMEPLAY_NOTES.md`, `docs/MR_DOMINO_FUNCTION_DEEP_DIVE.md`.
- Guides: GameFAQs FAQ 4684; speedrun.com guide
  https://www.speedrun.com/nocsmd/guides/1lt0h ; RetroAchievements game 8813.
