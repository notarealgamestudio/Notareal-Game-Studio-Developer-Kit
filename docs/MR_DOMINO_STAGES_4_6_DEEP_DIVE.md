# No One Can Stop Mr. Domino — deep dive: Stage 4 (Tripping in the Park) and Stage 6 (No One Can Stop Mr. Domino)

Date: 26 December 2026. Author: Freebuff. Companion to `docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md`
(the original game) and `docs/MR_DOMINO_2_SEQUEL_PLAN.md` (the sequel plan). This study looks at
how the two "advanced" stages are built and why they differ from stages 1–3 and from each other.

Owner's question: how are Tripping in the Park and the final stage different from all the others,
how does the park have different directions to go with prop cues that are not required to finish
the level, and what does that teach us about how the later stages were built?

Sources are marked in each section:

- **Decoded** = read from the owner's US disc (overlays `STAGEnn.BIN`, floor models `C0n.TMD`,
  prop models `O0n.TMD`). Counts and cells come from the decode recorded in
  `docs/MR_DOMINO_2_PLAN.md` §28; floor geometry was re-measured for this study from the local
  exported floor bins (`build_assets_local/floor*.bin`) with the new `tools/stage_map.py`.
- **Guide** = game manual, GameFAQs FAQ 4684, speedrun.com guide, RetroAchievements list, Japanese
  Wikipedia, reviews.
- **Ours** = what the current sequel build (`games_source/mr_domino_2_psx`) has today.
- **Open** = not decoded yet / not measured.

Update, same day: the owner sent the original US disc (`No One Can Stop Mr. Domino (USA) Track 1`,
220 MB). `STAGE04.BIN` and `STAGE06.BIN` are **re-decoded** for this study with
`tools/overlay_dis.py` (now decodes all start calls and all lane grids, and derives board origins
from start cells for stages other than 1). The lane node values, branch targets, stage 6 starts,
part order and tile-cell kinds below are measured from that decode. The raw overlay dumps stay in
`build_assets_local/` (owner-disc assets, not in git); only derived numbers and drawings are here.

One coordinate rule matters: **overlay Y is Y-down** (props, lane nodes, anchors and starts). A lane
node at overlay y -400 is at world height +400, and stage 6 part 1 at overlay y +1000 is the sewer
at world y -1000. World x and z need no flip.

Update, 29 December 2026: a second pass on the original US disc and in pcsx_rearmed measured
**all 18 stage 4 board origins** and put every switch and tile cell on the world grid. See
`docs/MR_DOMINO_TRIPPING_IN_THE_PARK_DEEP_DIVE.md` and the combined map
`shots/mr_domino_stage4_park_map.png`. Main findings: the park has 1,078 different walkable
cells on 18 boards; the start is on the edge between lane nodes 0 and 1 at (4,1,30) = (-3150,
850); the outer lap is 37 nodes; switch world positions put switches 1–5 (100–150) beside the
outer circuit, switch 6 (170) also beside it, and switches 7–9 (200, 250, 300) on the centre
or west-bypass routes; stage 4 shows 155 dominoes at the start and a SLOW day clock of 2,790;
kind 15 cells act as reset gates back to the start (freeze about 166 frames), not as the normal
lap end; kind 3 stops the runner about 45 frames and refills the day clock; accel, decel and
the gate score rule were measured on the outer lap. Still open: whether the clear counts any 5
fired switches or a fixed 5, and why a gate hit after a laid lap lowered the score 620 -> 20.

---

## 0. Short answer

**Stage 4, Tripping in the Park**, is the game's first **open, branching** stage.

- It has the **biggest floor of all six stages**: 84.3 million square units (2.8x stage 1), about
  9,300 x 10,700 units. It is a wide park cut by a low channel strip, with raised banks and decks
  up to world y 450 and a central block, not a tight ring corridor.
- The overlay has **9 switches**, but only **5 are needed to clear**. The other **4 are optional**.
- It has the **most special tile cells of any stage (74)** and **18 floor board maps** (stage 1 has
  11). Its lane rail has **81 nodes with `next` and `branch` links and 24 camera anchors** (3x
  stage 1's anchors).
- The optional switches sit on **side routes**. The game never writes "optional" on screen. The
  **cue is the scenery**: a giant park prop (trees, benches, a kite, a hydrant, a parasol, a picnic
  set, a skateboard …) and its matching trick switch tile stand beside the side path. The switch
  shape matches the gadget, as the manual says: "in the billiard trick, a billiard ball is a
  switch." If the player follows the prop, they find the switch. If they stay on the main circuit,
  they still clear the stage with the 5 required tricks.

**Stage 6, No One Can Stop Mr. Domino**, goes the other way.

- It has **no optional switches**: 11 switches, in three groups of 3 + 4 + 4, all part of the
  clear (6-1, 6-2, 6-3).
- Its floor model is **one tall town block with three sub-stages stacked in it**: sewer (floor
  y ≈ -1125) → street (y ≈ -15) → terrace (y = 1185) → rooftop ring (y ≈ 2800–4600). The overlay
  has **3 start calls, 3 settings blocks and 3 lane grids**, one set per part, in play order:
  **6-1 sewer, 6-2 street, 6-3 rooftop**.
- It has the **most board maps (24)**, the **most actors (11)**, the **largest domino supply (170)**,
  and **11 special tile cells** (kind 8 x2 in the sewer, kind 14 x1 on the street, kind 6 x7 and
  kind 7 x1 on the rooftop); kinds 6, 7 and 8 appear in no other stage (stage 5 has no special tile
  cells at all).
- Its three lane grids hold **15, 4 and 16 nodes (35 total) with 6, 4 and 7 anchors (17 total)**.
  The street part is a plain 4-corner square; the sewer and rooftop parts have small forks.

So the later stages were built on three different axes:

| Axis | Stages 1–3 | Stage 4 | Stage 5 | Stage 6 |
|---|---|---|---|---|
| Floor | one compact ring | wide open park, forks | traced walkway, loops and ramps | vertical stack of three parts |
| Switches | all required | 5 required + 4 optional | 8 required + 2 optional | all 11 required (3 + 4 + 4) |
| Challenge comes from | learning the chain | route choice and score detours | complex rail and rides | staging, new tiles, more actors |

---

## 1. All six stages side by side

### 1.1 Overlay counts (decoded, plan §28)

| Stage | Title | Switches | Scores on switches | Boards | Props (overlay) | Actors | Lane nodes / anchors | Special tile cells (kinds) |
|---|---|---|---|---|---|---|---|---|
| 1 | Phat Tony's Casino | 5 | 100/120/150/200/250 | 11 | 24 | 4 | 119 / 8 | 30 (1,2,3,14,15) |
| 2 | Shop Till You Drop | 7 | none (functions) | 9 | 31 | 5 | 49 / 4 | 40 (1,2,3,14,15) |
| 3 | Grandpa's in the House | 5 | 300/100/150/200/250 | 11 | 38 | 4 | 22 / 10 | 6 (1,2) |
| 4 | **Tripping in the Park** | **9** | 100,110,120,130,150,170,200,250,300 | **18** | 51 | 8 | **81 / 24** | **74** (1,2,3,14,15) |
| 5 | Fun Park Massive | 10 | none | 20 | 33 | 9 | 104 / 55 | **0** |
| 6 | **No One Can Stop Mr. Domino** | **11** | none (pointer tables) | **24** | 34 | **11** | **35 (15+4+16) / 17** | **11 (6,7,8,14)** |

"Special tile cells" are floor board cells whose kind field is not 0: 1 accel, 2 decel, 3 stall,
14 drag, 15 goal/lap end (kinds 3, 14 and 15 measured in stage 1; 6/7/8 in stage 6 decoded 26 Dec:
jump, drop and drain).
Stage 6's single kind 14 cell is on the street part; its other 10 cells use its own kinds 6/7/8.

### 1.2 Floor models (decoded: `C0n.TMD` exported to `build_assets_local/floor*.bin`, measured by `tools/stage_map.py`)

| Stage | Floor objects | Prims | X range | Y range | Z range | Floor area (sq units) |
|---|---|---|---|---|---|---|
| 1 | 40 | 2,233 | -2325..3100 | -100..389 | -3800..3206 | 30.2 M |
| 2 | 57 | 4,890 | -3200..3200 | -200..3400 | -4000..4200 | 36.3 M |
| 3 | 30 | 4,127 | -3000..3200 | 0..900 | -4900..5500 | 50.5 M |
| 4 | **54** | **7,601** | **-4400..4900** | -50..695 | **-5700..5000** | **84.3 M** |
| 5 | 60 | 2,069 | -3300..3100 | 0..1250 | -5200..3300 | 16.2 M |
| 6 | **86** | 6,023 | -3300..3300 | **-1125..4600** | -3300..4000 | 67.0 M (stacked) |

Area is the sum of upward-facing floor prim areas (walls and sides ignored). Stage 5's small
figure is correct: its floor is mostly tall ride geometry, not walking surface.

### 1.3 Clear numbers (guide + decoded)

- Required tricks: 5 / 7 / 5 / **5** / 8 / **all 11, part by part** (6-1: 3, 6-2: 4, 6-3: 1 then 3 —
  speedrun guide; deep dive §2). Our stage 6 JSON has only 4 tricks.
- Starting domino supply: 88, 130, 140, **155**, 160, **170**. Stage 4 was measured as 155
  at READY on the original US disc on 29 December 2026 (the earlier table value 150 came from a
guide).
- Top rank (UNIVERSE) thresholds: 25000, 40000, 28000, **40000**, **70000**, 40000.
- The "Best in the U.S." minimum from the speedrun guide: 8000, 12000, 8500, **10000**,
  **28000**, **10000** (ROM table: 8000, 12000, 8000, 9000, 28000, 10000).

---

## 2. Stage 4 — Tripping in the Park (晴れた日は、ドドドドド。)

### 2.1 The park floor (decoded, new measurement)

![Stage 4 floor map](../shots/domino_stage4_floor_map.png)

`floor4.bin` (packed `C04.TMD`, 54 objects, 7,601 prims; red dots = the 51 overlay scenery props;
green dot = the decoded start point (-3150, 850) on board 4).

- Extent **x -4400..4900, z -5700..5000** = 9,300 x 10,700 world units.
- **About 49 %** of the floor is flat path level (world y -30..16): wide tan open ground.
- **About 13 %** is the low channel strip (world y -50..-40, the blue-grey band on the map); the
  next deepest floor is only 30 units below path level, so the channel is a shallow water strip,
  not a deep pit. It crosses the park and splits the park into sides.
- **About 15 %** is raised terrace (world y 131..340) and **about 13 %** is the upper deck (world
  y 400..450) — banks, plinths and the elevated walk where the long rail detour runs. The east
  half has the biggest raised mass; a tall flag pole cap sits at y = 20000 (object 24).
- The park is **not a corridor**: paths wrap the raised masses and the channel, so the walkable
  floor reaches all four corners: west (-4400..-2800), north/centre (z 1400..5000), east
  (1900..4300) and south (z -5700..-2300).

For scale, stage 1's map (same tool):

![Stage 1 floor map](../shots/domino_stage1_floor_map.png)

Stage 1: 40 floor objects, 30.2 M area, compact ring inside x -2325..3100, z -3800..3206.

### 2.2 Nine switches, five required, four optional (decoded + guides; world positions added 29 December)

Decoded switch cells on stage 4 (re-decoded 26 Dec): switch 1..9 in overlay table order, with its
handler score and gadget tile number:

| # | Board | Cell (col,row) | Tile no. | Score |
|---|---|---|---|---|
| 1 | 5 | (1,0) | 9 | 100 |
| 2 | 5 | (11,1) | 10 | 110 |
| 3 | 8 | (2,2) | 18 | 120 |
| 4 | 10 | (12,16) | 25 | 130 |
| 5 | 2 | (1,2) | 0 | 150 |
| 6 | 11 | (21,2) | 26 | 170 |
| 7 | 12 | (2,1) | 36 | 200 |
| 8 | 3 | (7,1) | 35 | 250 |
| 9 | 14 | (20,0) | 40 | 300 |

- **9 switches** on **8 of the 18 board maps** (board 5 has two). The 9 handler stubs hold the
  values **100, 110, 120, 130, 150, 170, 200, 250, 300** (sum 1530) and the switch table order
  matches the stub order: the scores rise with the switch index. The handlers are score stubs,
  like stages 1 and 3; stages 2, 5 and 6 use real code instead.
- The **required count is 5** (speedrun guide: "Tripping in the Park – 10000 Required – Full Combo
  of 5 required switches plus one extra is 11500 / Alt Method is 4 switches and then the 5
  switches required for 11500"). Japanese Wikipedia: "公園。全ての仕掛けを作動させる必要はない"
  ("Park. Not all the gimmicks need to be activated.").
- That leaves **4 optional switches** on routes that are not needed for the clear. Which 4 of the 9
  are the optional ones is still **open**: the overlay stores no "required" flag (the clear count 5
  is in stage data/EXE logic, not in the switch table). The scores give a hint only: the five
  lowest (100..150) could be the main-line set and the four highest (170..300) the detour set,
  but no decoded value confirms it. **29 December:** the decoded world positions put switches
  1–6 beside the outer circuit and 7–9 on the centre/west routes, so the five-lowest/four-highest
  split is also the outer/detour split; see
  `docs/MR_DOMINO_TRIPPING_IN_THE_PARK_DEEP_DIVE.md` §4.

Three independent sources confirm that the park has real **alternative routes with their own
tricks**:

1. GameFAQs FAQ 4684, "Special Stuff": "Try and find alternate routes around a level. For
   example, in level 4 you can go to an extra area with alot trick tiles. After I am sure of how
   to get there I will update it."
2. RetroAchievements lists **"Off the Beaten Path in Tripping in the Park: Take an alternate
   route in Tripping in the Park and activate a trick tile"** (5 points, unlocked by about 10 % of
   players, against about 23 % for simply beating the stage). Only stages 4 and 5 have such an
   achievement.
3. Speedrun guide: the full-combo route uses "5 required switches plus one extra".

### 2.3 The fork mechanism: lane nodes with `next` and `branch` (decoded structure, values open)

The overlay's settings block (`0x8002cc50`) holds the stage's **lane grid** (24-byte nodes) and
the camera anchor table. `tools/overlay_dis.py` decodes each node as:

    x, y, z, w, dx, dy, dz, w2, next, branch, anchor, pad   (GRID_FIELDS)

`next` and `branch` are two outgoing links. That is the fork: a node can lead to the normal next
node and to a branch node. Stage 4 has **81 nodes and 24 anchors**:

| Stage | Lane nodes | Anchors |
|---|---|---|
| 1 | 119 | 8 |
| 2 | 49 | 4 |
| 3 | 22 | 10 |
| **4** | **81** | **24** |
| 5 | 104 | 55 |
| **6** | **15** | **6** |

Stage 1 needs many nodes for one long ring but only 8 anchors. Stage 4 needs **3x the anchors** —
the camera and rail have more corners and branches to cover. Stage 5 pushes this to 55 anchors.
Stage 6 splits into three separate grids (15, 4 and 16 nodes; 6, 4 and 7 anchors) because it is
three short loops, one per part.

**Decoded (26 Dec).** All 81 node records are dumped. With `next` as the main line, the stage
runs one main cycle of **38 nodes** (0,1,2,3,4,8..18,19,41,42,43,45..52,56..63,66,67) and has
**7 fork nodes** (a node with a `branch` target):

![Stage 4 real lane grid over the floor map](../shots/domino_stage4_lane_map.png)

White = lane node, orange = fork node, cyan = `next` link, magenta = `branch` link, green = start.
Overlay y is Y-down; world heights are 0 on the main line, -300..-450 on the low deck (world
+300..+450).

| Fork | At (x, y, z) overlay | `next` goes to | `branch` goes to | Branch route | Rejoins |
|---|---|---|---|---|---|
| 1 | -3100, 0, 1900 | 2 | 5 | 5-6-7 | 8 (3 nodes, corner cut) |
| 18 | 2950, 0, 1450 | 19 | 20 | 20-21-22 (drops to y -450) | via 22 below |
| 22 | 2950, -450, 0 | 23 | 24 | 24..29-30..40 | 0 (the whole south-west outer loop) |
| 42 | 1650, 0, 800 | 43 | 44 | 44-76-77-78-79-80 | 51 (6 nodes, west bypass) |
| 51 | -1250, 0, -1400 | 52 | 53 | 53-54-55-40 | 0 (short link to the outer loop) |
| 62 | -950, 0, 2050 | 63 | 64 | 64-65-68 | 12 (3 nodes, corner cut) |
| 69 | 2250, -300, -1550 | 70 | 71 | 71-72-73-74-30..40 | 0 (another link to the outer loop) |

Reading the graph:

- **Main line:** nodes 0..18 then 19, 41, 42, 43, 45..52, 56..63, 66, 67 back to 12; all at
  overlay y 0 (path level). It is a 38-node loop around the inner park.
- **Big south detour:** 18 -> 20 -> 21 -> 22 drops to overlay y -450 (world +450, the raised
  deck) and reaches node 69 (y -300). From 22, `next` goes 23 -> 69 -> 70 -> 75 -> 48 and rejoins
  the main line at 48; `branch` goes 24..29 -> 30..40 -> 0, the **whole south-west outer loop of
  the park**. Node 69 splits again: `next` 70 -> 75 -> 48, `branch` 71..74 -> 30..40 -> 0.
- **West bypass:** 42 -> 44 -> 76..80 -> 51 (six nodes at path level) skips the inner south
  corner; from 51, `branch` 53-54-55-40 runs out to the outer loop.
- Two fork pairs (1/5-7 and 62/64-68) are equal-length corner variants around the same rejoin.

So the park's "different directions" are real: one main loop, one long low outer loop, two links
between them, two short corner variants and one west bypass. A player who follows `next` stays on
the main circuit; a branch takes the outer loop or the raised deck.

### 2.4 Tile density: the park is covered in tiles (decoded)

Stage 4 has **74 special tile cells** — the most of all six stages (stage 1: 30, stage 2: 40,
stage 3: 6, stage 5: 0, stage 6: 11). Kinds present: 1 accel, 2 decel, 3 stall/recover, 14 drag,
15 reset gate (same kinds as stage 1 and 2; on stage 4 kind 3 refills the day clock and kind 15
sends the runner back to the start — see the 29 December deep dive). A bigger floor needs more speed, slow-down, recover and reset tiles to
keep the lap alive and to feed the score game. The guide mentions the stage 4 route recommends a
health (recover) tile but does not need one.

### 2.5 The prop cues (decoded + guide + manual)

- The manual says the trick switch has a mark that differs per switch: "if it is something you can
  easily imagine. (For example, in the billiard trick, a billiard ball is a switch.)"
- The park has **165 prop model objects (`O04.TMD`)** and **51 scenery records** in its overlay,
  spread across the whole 9,300 x 10,700 park; **8 actors** (animated prop ids) — more than stages
  1–3 (4, 5, 4). The scenery list is the only in-world signpost for a side area: a large park
  prop and its matching switch tile at the entrance of the detour. The HUD shows only the required
  trick count.
- So the design works like this: the **giant prop is the cue**, the **matching switch is the
  reward**, and the **required 5 switches on the main circuit are the safe clear**. A player who
  never leaves the main line never sees the optional 4. The game does not block, mark or mention
  them.

### 2.6 What the current sequel build has for stage 4 (ours)

`games_source/mr_domino_2_psx/stages/stage04.json` today:

- Loop: rounded rectangle (-2800, 600)–(2800, 3600), r 700, heights from the real park floor
  (0..15), length 16000. That is our own loop in the north half of the park, not the real circuit.
- Tricks: 7 in our JSON — 5 required (SKATEBOARD, PICNIC FLIP, PARASOL SPIN, TREE TOPPLE, BENCH
  SLIDE) + 2 optional (KITE FLY, FIRE HYDRANT) — with our own names, props and positions. The real
  stage has 9 switches and 4 optional; our build misses 2 of the real optional switches, the real
  fork and the real positions.
- Tiles: 10 of our own (real stage: 74 cells).
- Fixed: 51 real scenery props, real floor/props/textures, scenery Y now grounded (26 Dec fix).

To make stage 4 faithful we now have the real lane graph (81 nodes, 7 forks) and the 9 switch
cells with scores. Still needed: world positions for the 17 maps whose origin is not the start
board 4 (only board 4's origin (-3250, 3850) is known from the start cell), which 4 switches are
optional, and a loop format with a fork in ours.

---

## 3. Stage 6 — No One Can Stop Mr. Domino (ドミノ君をとめないで。)

### 3.1 One town model, three parts, four floors (decoded, new measurement)

![Stage 6 sewer layer](../shots/domino_stage6_map_sewer.png)
![Stage 6 street layer](../shots/domino_stage6_map_street.png)
![Stage 6 terrace layer](../shots/domino_stage6_map_terrace.png)
![Stage 6 rooftop layer](../shots/domino_stage6_map_rooftop.png)

Real lane grids of the three parts (white node, orange fork, cyan `next`, magenta `branch`, green
start):

![Stage 6 sewer lane grid](../shots/domino_stage6_lane_sewer.png)
![Stage 6 street lane grid](../shots/domino_stage6_lane_street.png)
![Stage 6 rooftop lane grid](../shots/domino_stage6_lane_rooftop.png)

`floor6.bin` (packed `C06.TMD`, 86 objects, 6,023 prims, y -1125..4600). The same model holds
four walkable levels:

| Layer | Objects | Y range | Footprint | Floor area |
|---|---|---|---|---|
| Sewer | 0–12 | -1125..-350 | ring x -1300..1400, z -1400..1400 **plus a long tail to z ≈ 4000** | 6.6 M (9.9 %) |
| Street | 13–56 | -15..900 | big ring / sidewalk around the central building block (x ±1700) out to ±2500..3100; stairs on the block | 25.3 M flat + walls |
| Terrace | 69–84 | 1185..2800 | wide platform around the tower, out to ±3300 | — |
| Rooftop | 57–68, 85 | 2800..4600 | ring around the tower top, x ±1200, z ±1200 | — |

The floor map colours: blue = sewer floor, sand = street level, purple = terrace/rooftop walls.
Red dots are the overlay scenery props of that height layer.

Overlay facts that match the stack (re-decoded 26 Dec; overlay y is Y-down, so overlay y +1000 is
world y -1000 and overlay y -2800 is world y +2800):

- **3 start calls, 3 settings blocks and 3 lane grids** in the overlay init, in play order:

| Part | Start cell (overlay) | Start world (x, y, z) | Lane grid | Anchors | Board maps | Switches |
|---|---|---|---|---|---|---|
| 6-1 sewer | board 0, (2,11) | 950, -1000, -450 | 15 nodes, fork at 2 | 6 | 0-7 | 3 (maps 1,2,3) |
| 6-2 street | board 10, (8,2) | -850, 0, -1350 | 4 nodes, square x/z ±1400 | 4 | 8-15 | 4 (maps 10,11,12,13) |
| 6-3 rooftop | board 20, (12,2) | -50, 2800, -950 | 16 nodes, forks at 3 and 10 | 7 | 16-23 | 4 (maps 21,22,23) |

- The lane footprints match the floor layers exactly: part 1 is the sewer ring (x -900..1050,
  z -950..1000) plus its long tail to z 4000; part 2 is the street square around the central
  block (the lane runs at ±1400, the sidewalk floor reaches ±3100); part 3 is the rooftop ring
  (x -1100..1000, z -1000..1100) at world y 2800..3300. Part 1's fork at node 2 is the tail
  entrance (next 3 stays on the ring, branch 9 runs 9..14 down the tail and rejoins at node 5);
  part 3's forks are two inner/outer variants of the rooftop ring.
- Japanese Wikipedia: "最終ステージ。3面構成になっており、下水道からビルの屋上までを目指す"
  ("Final stage. It has a three-part structure, from the sewer to the rooftop of the building").
- A GameFAQs review: "the final level divided into three parts: sewer, sidewalk and rooftop".
- Reviews: tanks appear in this stage; after the rooftop the character's ending plays (Mr.
  Domino jumps and turns into a normal domino; a woman picks him up).

### 3.2 Eleven switches in three groups (decoded cells, grouping inferred)

Decoded switch cells (board, col, row; tile numbers 0):

| Group (by map number) | Cells |
|---|---|
| maps 1, 2, 3 (3 switches) | (1,11,1) (2,2,10) (3,7,1) |
| maps 10, 11, 12, 13 (4 switches) | (10,16,3) (11,3,12) (12,18,4) (13,2,9) |
| maps 21, 22, 23 (4 switches) | (21,3,10) (22,14,4) (22,3,2) (23,3,13) |

- 24 board maps, numbered 0..23: three groups of 8 maps (0–7, 8–15, 16–23) fit the three parts.
  The switches fall in the three groups **3 + 4 + 4 = 11**.
- The speedrun guide's stage 6 route matches: "Full Combo on all parts is 12000 / Full Combo on
  6-1 and 6-2, and then 6-3 is 1 switch then 3 switches for 11000 or 10000 depending on number of
  boosters." That gives 6-1 = 3 switches, 6-2 = 4, 6-3 = 4 (1 + 3).
- **No switch is optional** in stage 6: every one is part of a part's clear. That is the opposite
  of stage 4.
- The stage 6 handler table points to **code** (pointer tables), not score stubs, and the header
  count is 12 with 11 switches. Its switch points are not stored as simple constants.

### 3.3 The only stage with tile kinds 6, 7 and 8 (decoded: jump, drop, drain)

- **11 special tile cells** on the board maps, split by part (re-decoded 26 Dec):

| Part | Kind 8 | Kind 6 | Kind 7 | Kind 14 (drag) |
|---|---|---|---|---|
| 6-1 sewer | 2: board 4, (1,1) and (2,1) | - | - | - |
| 6-2 street | - | - | - | 1: board 12, (20,2) |
| 6-3 rooftop | - | 7: board 20 (3,4), (9,4), (17,4); 21 (4,14); 22 (2,1), (16,1); 23 (1,7) | 1: board 23, (4,9) | - |

- Every other stage uses kinds 1, 2, 3, 14, 15 (accel, decel, stall, drag, goal). Stage 5 uses
  **none** at all. Stage 6 has only **one** common cell (a drag on the street); the other 10 are
  kinds 6, 7, 8, which appear in no other stage. Earlier notes said "12 cells (6,7,8)"; the
  current decode is 11 cells and includes the one kind-14 cell.
- The manual says "There are also tiles unique to each stage." Kinds 6/7/8 are stage 6's own,
  and all three are now decoded from `STAGE06.BIN` (overlay dispatcher `0x800cb298` reads the
  current cell kind and jumps through the table at overlay VA `0x800c2260`; the continuations at
  `0x800c2280` finish the move, fire event 6 and unfreeze the controls):
  - **Kind 6 = rooftop jump (7 cells).** Handler `0x800ccd48` / continuation `0x800cce68`: stalls
    the walker, finds its world x/z in the 7-entry table at `0x800e5cb0` (stride `0x1c`: s16 x0,
    z0, x1, z1; u16 destination map, col, row; s16 f3; s16 axis), moves it linearly along the
    axis at `100*f3` units over `100*f3/30` frames, arcs upward by `f3*32*sin(t*2048/dur)/4096`
    (engine Y-up; the original subtracts from its Y-down value), then places it on the
    destination cell and resets the camera. The 7 cells are all on the outer/left lane and jump
    forward along the rooftop ring: map20 (3,4) `(-950,-1150)->(-450,-1150)` f3 5 +x; map20 (9,4)
    `(-350,-1150)->(350,-1150)` f3 7 +x; map20 (17,4) `(450,-1150)->(950,-1150)` f3 5 +x; map21
    (4,14) `(1150,-750)->(1150,750)` f3 15 +z; map22 (16,1) `(950,1150)->(450,1150)` f3 5 -x;
    map22 (2,1) `(-450,1150)->(-950,1150)` f3 5 -x; map23 (1,7) `(-1150,550)->(-1150,-550)` f3 11 -z.
    Flights are 16, 23, 36 or 50 frames with a 160..480 unit arc.
  - **Kind 7 = rooftop drop (1 cell, map 23 (4,9), world (-850,350)).** Handler `0x800cd170` /
    continuation `0x800cd1b4`: stalls, event 6; phase 0 slides z 350 -> 250 over 6 frames (to cell
    (4,10)); phase 1 waits 8 frames; phase 2 lowers world y 3300 -> 2800 over 16 frames with
    `y = 2800 + 500*cos(k*64)/4096`; then places the walker at map23 (4,10) world `(-850,2800,250)`.
    This is the step down at the end of the elevated inner branch (lane node 8 -> 9, same x/z,
    height 3300 -> 2800); all frames are stalls, about 30 frames total.
  - **Kind 8 = sewer drain / exit (2 cells, map 4 (1,1),(2,1), x 950/1050, row 1 z 3900).**
    Handler `0x800cda20` / continuation `0x800cda94`: stalls, freezes; phase 0 moves x 950 or 1050
    -> 1000 (the seam of the two cells) over 20 frames, event 6; phase 2 rises 400 units (overlay
    y 950 -> 550, world -950 -> -550) and fades `255*frame/60` over 60 frames; at 60 frames it
    unfreezes, sets the current kind to 0 and sets the part index (`-0xfb8`) to 1 (street). Map 4
    X0 850 / Z0 4000 is inferred from the floor tail end; the board is 24 rows at z 4000..1700.
- Stage 4, by contrast, has 74 cells of the common kinds: the park is about many ordinary tiles;
  stage 6 is about a few special ones.

### 3.4 The other stage 6 numbers

- **Actors: 11** — the most of all six stages (4, 5, 4, 8, 9, 11). These are animated prop ids
  (the render code draws an id when its 20-byte table entry is active); in stage 6 they are the
  moving hazards of the finale (tanks/traffic on the street, etc. — guide).
- Scenery props: 34 (stage 4 has 51), spread x -1550..1450, z -1350..3650, y -2800..1000 (Y-down;
  the tallest are on the tower).
- Lane rail: **35 nodes / 17 anchors** in three grids: 6-1 15/6, 6-2 4/4, 6-3 16/7. The camera
  rail is three separate small loops, one per part, so each part is short even though the stage
  has the most boards.
- Supply: **170** dominoes, the largest. Rank thresholds: 1000 / 3000 / 5000 / 7000 / 10000 /
  20000 / 30000 / 40000.
- After the rooftop, the chosen character's ending plays. This is the only stage with an ending
  attached.

### 3.5 What the current sequel build has for stage 6 (ours)

`stages/stage06.json` today:

- Three parts: sewer ring 7264 units with branch SEWER TAIL 8000 (3 tricks, world y -1000..-950);
  street square 10688 units (4 tricks, world y 0); rooftop ring 7776 units with branch ROOFTOP
  INNER 4288 (4 tricks, world y 2800..3300). All 11 switches are required.
- Tiles: the decoded cells replace the old placeholders. Sewer tail branch: 2 kind 8 drains at
  s 2928, lat -100 and 0 (to_lat -50). Street: 1 kind 14 drag at s 5024, lat 0. Rooftop main:
  7 kind 6 jumps at s 512 lat 150 -> 928/215, 1184/168 -> 2688/164, 2944/202 -> 3360/122,
  4256/77 -> 4768/55, 5376/72 -> 6496/127, 6976/202 -> 7392/150, 7488/150 -> 416/150.
  Rooftop inner branch: 1 kind 7 drop at s 3008, lat 0 -> s 3104, lat 0; the branch height knots
  stay at 3300 until s 3008 then drop to 2800 at s 3104.
- Fixed: 34 real scenery props and real floor/props/textures; scenery grounded (26 Dec fix).

Still open: the 11 switch handler functions and their scores, and the per-part switch/board
origins for maps without a start cell (only boards 0, 10 and 20 have an origin from their start
cell). The three new tile kinds are not yet played in a PSX emulator, and no disc was rebuilt
here.

---

## 4. How the later stages were built — design rules to reuse

1. **Main line clears alone; detours pay score.** Stages 4 and 5 keep the required tricks on the
   normal circuit and put optional switches on side routes. Stage 4: 5 required + 4 optional.
   Stage 5: 8 required + 2 optional. The clear never needs a detour.
2. **The prop is the signpost.** A side route is announced by a big scenery prop and its matching
   switch tile (the manual's "you can easily imagine" rule). No text, no icon, no arrow. If a
   switch has a distinctive shape, its gadget is nearby; if a gadget stands off the main path, a
   switch is nearby.
3. **Score, not the clear, is the reason to explore.** Optional switches carry distinct, higher
   values (stage 4 values rise to 300); the rank ladder tops out at 40000/70000; the reset tile
   banks points without clearing the score; the speedrun guide's routes for stages 4 and 5 use
   the extra switches and reset-tile runs to reach the U.S. rank. The "Off the Beaten Path"
   achievements on stages 4 and 5 reward taking the side route and firing its trick.
4. **Open floor needs tile density.** Stage 4 has 74 tile cells (most of all stages) and the
   biggest floor; stage 1 has 30 cells on a ring; stage 6 has 11 special cells and no standard
   ones. Tiles follow the floor design.
5. **A fork is a graph, not a polyline.** The original lays routes as 24-byte lane nodes with
   `next` and `branch` links plus camera anchors. Stage 4 has 81 nodes / 24 anchors / 7 forks;
   stage 5 has 104 / 55; stage 6 has 35 / 17 across 3 grids (4 forks total). Stage 4's forks are
   real route choices: a main inner loop, a long low outer loop, links to it and two corner cuts.
6. **The finale changes the axis.** Instead of a bigger flat park, stage 6 is a vertical stack:
   three sub-stages in one model (y -1125..4600), three starts and three lane grids (sewer 15
   nodes, street 4, rooftop 16), 24 boards (most), 11 actors (most), three new stage tile kinds,
   biggest supply (170). Its last two parts still have small forks, but it has no optional
   switches; the variety comes from staging and mechanics, not from route choice.
7. **Boards scale with the floor, not with the tricks.** Stage 6 has 24 board maps but only 11
   switches; stage 5 has 20 boards and 0 tile cells. Board maps describe floor pieces, not the
   objective list.

### 4.1 What this means for the sequel's stage format (`stages/*.json`, tools)

What exists now:

- `tricks[]` already has `required: true/false` (stages 4 and 5 use optional tricks).
- `loop` supports `rounded_rect` and `waypoints` (with `fillet`).
- `tiles[]` supports recover, reset, accel, decel, hint (and the engine has stall, drag, goal).
- `scenery[]` and `intruder` exist.

What is missing for faithful advanced stages:

- **A fork / branch in the loop.** Today a stage has one closed polyline. Stage 4 needs a branch
  (e.g. a `branch` node on the loop with its own waypoint list that rejoins), or two loops.
- **Per-part stages** (stage 6): a stage made of 2–3 parts, each with its own loop, start, tricks,
  tiles and clear count, shown one after the other.
- **New tile kinds 6/7/8** (now decoded as jump/drop/drain, and in the stage 6 JSON/engine).
- **Real board origins** for stages 2–6 (measured the same way as stage 1's `BOARD_ORIGINS`).
- `tools/stage_map.py` (new) draws the real floor and props from the local floor bins, so the
  layout of any stage can be checked against the JSON without the disc.

---

## 5. Open items / next steps

Done in the 26 Dec re-decode (owner disc `Track 1.bin`): stage 4 all 81 lane nodes with
`next`/`branch`, its 7 fork nodes and their routes, all 74 tile cells and the switch-to-score
order; stage 6 all 3 starts in play order, the 3 lane grids, the 11 switches split by part, the
11 tile cells split by part, and the stage 6 tile handlers for kinds 6 (jump), 7 (drop) and
8 (drain).

Still open:

1. **Disassemble the 11 stage 6 switch handler functions** to learn what each switch scores.
2. **Measure board origins** for the maps that hold no start cell (17 of stage 4's 18, 3 of
   stage 6's 8 per part map groups). **Stage 4 done 29 December:** all 18 origins are in
   `docs/MR_DOMINO_TRIPPING_IN_THE_PARK_DEEP_DIVE.md` §2 (boards 0–11 runtime-verified, boards
   12–17 inferred from props/lanes). Stage 6 part-map origins remain open.
3. **Watch/record the original stage 4 side route** to mark which 4 of the 9 switches are the
   optional ones (the score hint puts the 4 highest scores on the detours). **29 December:**
   world positions put switches 1–6 beside the outer circuit and 7–9 on the centre/west routes;
   a controlled firing run is still needed to prove the clear's five-switch rule.
4. **Build**: stage 4 real 81-node loop with branches + 9 switches (5 required); stage 5 real
   8 + 2; stage 6 three parts (sewer/street/rooftop) with the real tile kinds (done for tiles;
   switch scores still open).

## 6. Sources

- Decoded counts, switch cells, starts, lane grids and tile cells: re-decode of the owner's US
  disc (`No One Can Stop Mr. Domino (USA) (Track 1).bin`, 220 MB) with `tools/overlay_dis.py
  STAGE04.BIN --json`, `STAGE06.BIN --json` (all starts and grids, stage-aware origins), recorded
  in `docs/MR_DOMINO_2_PLAN.md` §28 and the tool docstring.
- Floor geometry, layer split, extents, area and height shares: measurement with
  `games_source/mr_domino_2_psx/tools/stage_map.py` on `build_assets_local/floor{2..6}.bin`
  (exported from `C02..C06.TMD`), maps in `shots/domino_stage*.png`; lane maps with
  `stage_map.py --lanes build_assets_local/stage0n_overlay.json` in
  `shots/domino_stage4_lane_map.png` and `shots/domino_stage6_lane_{sewer,street,rooftop}.png`.
- Manual (US): https://romtail.net/wp-content/uploads/2026/07/playstation-manual-No-One-Can-Stop-Mr.-Domino.pdf
- FAQ 4684 (Tseng): https://gamefaqs.gamespot.com/ps/198207-no-one-can-stop-mr-domino/faqs/4684
- Speedrun guide (GBsaysHi): https://www.speedrun.com/nocsmd/guides/1lt0h
- RetroAchievements set (game 8813), incl. "Off the Beaten Path in Tripping in the Park" and
  "Off the Beaten Path in Fun Park Massive": https://retroachievements.org/game/8813
- Japanese Wikipedia (stage list, stage 4 "not all gimmicks needed", stage 6 three parts):
  https://ja.wikipedia.org/wiki/ドミノ君をとめないで。
- GameFAQs review (stage 6 sewer, sidewalk, rooftop):
  https://gamefaqs.gamespot.com/ps/198207-no-one-can-stop-mr-domino/reviews/40592
- `docs/MR_DOMINO_2_PLAN.md` §19, §23, §28, §30; `docs/MR_DOMINO_2_SEQUEL_PLAN.md` §0.


Correction (engine build 2026-12-26): following `next` from node 0 is an 11-node lead-in into the 29-node inner cycle 12..67->12; the closed outer lap used in `stage04.json` is 0..11-12..18-20-21-22-24..40->0 (37 nodes), fillet 380, lane 225, heights 0..448.
