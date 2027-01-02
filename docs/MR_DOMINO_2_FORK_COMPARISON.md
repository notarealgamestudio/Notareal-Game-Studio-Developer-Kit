# Mr. Domino 2: fork and route comparison with the original six stages

Date: 2 January 2027 (46th build). Scope: compare every original level's fork structure with its
sequel counterpart and make forks work the same way, keeping the sequel's deliberate new features.

The original stage overlays (`STAGE01.BIN`..`STAGE06.BIN`) were extracted from the US disc and decoded
with `games_source/mr_domino_2_psx/tools/overlay_dis.py --json`. Every fork node in the original carries a
`next` link and a `branch` link; usually both targets share the same world coordinate and then leave in
different directions. The player picks the branch by steering to that lane side at the fork; staying in
the centre lane follows `next`.

## 1. Original forks, stage by stage

| Original stage | Nodes | Forks | What the forks do |
|---|---:|---:|---|
| 1. Phat Tony's Casino | 119 | 73 | No separate route. A seven-column lane grid (nodes 37..118, x = -1550, -1450, -1350, -1300, -1250, -1150, -1050 over z -1100..-50) sits on the west straight; ring nodes 22..30 fork into it and the lanes rejoin before node 36. |
| 2. Shop Till You Drop | 49 | 2 | Nodes 23 and 24 split and merge parallel lanes around one corner (same-point splits, no alternate route and no own trick switches). |
| 3. Grandpa's In The House | 22 | 0 | One clean ring. |
| 4. Tripping in the Park | 81 | 7 | Real network (nodes 1, 18, 22, 42, 51, 62, 69): corner cuts, a west bypass and a raised deck/outer loop (world y up to +450). 9 switches: 5 required + 4 optional, with the optional switches on side routes. |
| 5. Fun Park Massive | 104 | 1 | Node 28 (world y +750) splits to a 42-node alternate outer route (node 102..) that rejoins at node 36. 10 switches: 8 required + 2 optional; 0 special tile cells. |
| 6. No One Can Stop Mr. Domino | 35 (3 parts) | 3 | Sewer 15 nodes, 1 fork (tail route); street 4 nodes, 0 forks; rooftop 16 nodes, 2 forks (inner/outer lanes). 11 switches, all required; tile kinds 6/7/8. |

## 2. Sequel levels and fork parity

| Sequel stage | Forks now | Parity with the original and kept new features |
|---|---|---|
| 1. Quick Mart | 1: STOCKROOM DETOUR | The original stage 1 has lane-mesh links on its seven-column west lane grid, not a route fork. The single stockroom detour (with its hint tile) is a deliberate new feature; the rounded loop does not copy the lane mesh. |
| 2. Toy Store | 1: SHELF CLIMB | The original stage 2 has two same-point corner lane splits and no route. The shelf climb (optional SPINNING TOP + hint tile) is the new feature. |
| 3. Diner Kitchen | 0 | Same as the original stage 3: one clean ring. |
| 4. Video Arcade | 2: PRIZE CORNER CUT, HIGH SCORE LOOP | The original stage 4 is the branching stage. The corner cut (optional CHANGE MACHINE) and the raised high-score loop (optional JOYSTICK, deck at y 420) apply the original's two ideas: a short corner detour and a raised outer loop, with optional switches on side routes. All 7 required switches stay on the main ring. The original's 7-node nested network, west bypass and extra corner cut are compressed into these two sequel detours. |
| 5. Beach Boardwalk | 1: SAND RAMP | Same fork shape as the original stage 5: one fork into one long alternate route that rejoins later. The sand ramp (raised 300) now carries both optional switches HOT DOG STAND and LIFEGUARD CHAIR; the 7 required switches stay on the main ring. |
| 6. Train Station | 1: FOOTBRIDGE | The original final stage has 3 forks across 3 parts. The sequel's Train Station is one loop with the new footbridge detour carrying optional PORTER BELL and STEAM VENT; the 3-part split moved to the new sequel Factory stage (7), which is a new layout. |
| 7. Domino Factory | 0 (3 parts) | New sequel stage; three clean rings, 5+5+4 required switches. |
| 8. BATTLEFIELD | 0 | New hidden sequel stage; one clean ring. |

## 3. What now works the same way

- **Fork choice:** unchanged engine rule (`src/main.c`): on the main route, crossing a fork while on the
  branch side (`plat * side > FORK_SIDE`, 50) enters that branch; the centre lane and the other side stay on
  `next`. A branch follows its own track and rejoins the main loop at `join_s`, carrying any overrun.
  This is the same lane-side choice the original's `next`/`branch` nodes use.
- **Branch side matches geometry:** STOCKROOM DETOUR +1, SHELF CLIMB +1, PRIZE CORNER CUT +1,
  HIGH SCORE LOOP -1 (outside), SAND RAMP -1 (outside; it was wrongly +1 before), FOOTBRIDGE +1.
  The host harness measures each branch's midpoint against the nearest main-loop sample and checks that
  the steering side matches the side the branch actually lies on.
- **Camera continuity at forks and joins:** the chase camera rail is authored on the main loop. On a branch,
  `cam_s_r` in `src/main.c` maps branch course position linearly from `fork_s` to `join_s`, so the rail view
  at the fork and at the join is identical to the main loop and moves gently along the branch (no camera pop
  when the route changes). The host harness checks exact endpoint phases, equal camera parameters at both
  ends and bounded rail steps along every branch.
- **Smooth forks and joins (`tools/make_track.py`, `editor/model.js`, `tools/gen_routes.py`):**
  every branch starts and ends on the exact main-loop sample and uses cubic ramps:
  the first leg leaves with the main loop's tangent and the last leg meets the join with the main
  tangent again. Interior branch corners are rounded with fillet 500. Measured on `src/tracks.h`, the
  fork and join headings differ from the main heading by at most 41/4096 turn (3.6 degrees), a 32-unit
  branch sample turns at most 116/4096 turn (10.2 degrees) and a 100-unit board cell at most 340/4096
  turn (29.9 degrees, below a 45-degree snap). Heights are smooth ramps that start and end at y 0.
- **Branch content follows the original's optional-route pattern:** stages 4, 5 and 6 now keep every
  required switch on the main ring and put their optional switches on the side routes (stage 2 already did).
  Stage 1 and 2 keep their planned main-ring optional switches.
- **Branch geometry and scaling (`tools/gen_routes.py`):** branch waypoints come from `BRANCH_WAYS`;
  height knots, trick positions and tile positions scale with the new branch length so a branch always
  starts and ends on the floor. Stage 4 now has two branches (3776 and 11232 units); stage 5's ramp is
  4064 units; stage 6's footbridge is 3872 units; stage 2's shelf climb is 2976 units; stage 1's
  stockroom branch is 5216 units. The editor mirrors the same cubic ramps in `branchTrack`.

## 4. Checks and limits

- Host harness section 13b now checks the fork shape, the optional switches on branch routes, the
  420-high arcade deck, exact fork/join endpoints, fork/join tangents, smooth branch samples and ramps and
  each branch's steering side against its geometry; test 29 checks camera phase mapping and rail continuity
  through every branch fork and join. Host harness 755 pass 0 fail ALL OK; `test_domino2.js` 761 pass 0 fail;
  `test_domino2_editor.js` 148 pass 0 fail (including branch tangent checks); `gen_routes.py`, `make_track.py`,
  `gen_camera.py`, `stage_data.py` and `make_editor_data.py --check` pass; cmake build exit 0.
- Not verified: the new branches in pcsx_rearmed or on real PSX / RG DS Plus hardware (host, editor and
  generator checks only), and audio by ear. The original stage overlays were decoded, not played again.
