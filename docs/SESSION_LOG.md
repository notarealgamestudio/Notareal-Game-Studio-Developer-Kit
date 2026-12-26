## 2026-12-26 — Freebuff — Mr. Domino 2: review of the lane clamp and LEVEL CREATOR (eighth private build)

- Request: review the lane clamp and level creator change with fresh eyes; simplify the creator and map
  code, cut unneeded parts, and check the lane bounds and tile repositions for edge cases.
- Lane edge cases found and fixed: (1) `tools/make_lane.py` verified the lane only at each sample and
  halfway between samples, but the engine draws the lane as a straight line between samples. The floor
  bounds taken at every course unit showed the lane hanging over the floor between samples by up to 250
  units (Quick Mart near spot 17290, where the floor is only 0..50 wide; smaller overhangs on the Arena,
  Mall, Farm and White House). The tool now measures the floor bounds once per course unit, pulls in any
  sample end whose interpolated lane sticks out, and verifies every unit: 60 samples tightened (Quick
  Mart 31, Arena 13, Mall 2, Farm 8, Base 0, White House 6), `checks bad 0` for all six.
  (2) `lane_at()` widened any lane narrower than 40 to [-20, 20]; at the narrow walkways (lanes that
  correctly pinch to [0, 0]) that pushed Dom off the floor. The fallback and the unused `LAT_MAX` are
  gone. (3) After the tighter lanes the Quick Mart goal tile (lat 5, lane [0, 0]) and the White House
  decel tile at spot 21364 (lat -150, lane [0, 200] there) sat off the walkable lane; moved to lat 0 and
  lat 100. All 38 switches and 72 tiles are reachable from the lane (new host check).
- Creator/map simplification: `st_pos()` is now the one track position helper (`track_pos` and the
  creator's map and map dots use it; the duplicate `cr_track_pos` and `track_at` are gone); `st_sdist`
  replaces `cr_sdist`; the map fit (`cr_map_setup`) runs once when the editor opens instead of every
  frame; `cr_map_line` drops the duplicate-pixel skip; `creator_back()` replaces three copies of the
  return-to-editor code; `reset_level()` loads the switches from the stage row (`gad[g] = CS->gad[g]`),
  so `creator_start` no longer copies them; `cr_lane_lat` drops a lane-range guard its callers never
  need; the creator refund uses TRICK_BONUS. Fix: TRIANGLE on the YOUR LEVEL card went to SELECT SPEED,
  from where a player could reach the campaign menu with `creator_play` still set; it now returns to the
  editor, and `load_stage` clears `creator_play`.
- Checks: `node ds/tests/test_domino2.js` 362 pass, 0 fail (new: lane holds the centre line and stays in
  the 380 cap at every course position, every floor tile and trick switch reachable from the lane,
  TRIANGLE on the creator card returns to the editor). `make_track.py --check` and `stage_data.py --check`
  pass; `make_lane.py` reports `checks bad 0` for all six.
- Rebuilt the real-asset ROM with PSn00bSDK 0.24 reinstalled in /tmp: 8,003,856 B, md5
  46bff6875c11a7d28aa0fe7fd6c435a3. Booted in pcsx_rearmed: NOTAREAL logo and title at frame 420. A
  temporary start copy (outside the repo source) opened the editor on the Mall with two obstacles, then
  the YOUR LEVEL card and the Mall run with those two switches (shots copied to shot_creator_*.png).
- Private build folder updated (new .bin/.cue, README eighth-build block, pack zip rebuilt: 11,859,198 B,
  md5 98ad4b5a837a8959afb5fbc35d14189a, `unzip -tq` clean, ROM inside matches md5).
- NOT VERIFIED: the six lane edge runs on screen were not repeated after the tightening (the new lane is
  a subset of the old one and was checked against the floor mesh at every course unit); the full creator
  play-through and result screen were not repeated on screen after this pass (host test covers them);
  RG DS Plus hardware, real-pad play, sound.

## 2026-12-26 — Freebuff — Mr. Domino 2: track-floor lane clamp on all six levels + LEVEL CREATOR (seventh private build)

- Request: (1) check all six levels and make sure the player cannot walk outside the area the track is on;
  (2) after all six levels are cleared, add a LEVEL CREATOR to the start menu: four pre-made tracks with
  objects from each level that already animate when their switch is hit, placed as obstacles to make a level.
- Lane clamp: `tools/make_lane.py` (new) measures each stage's walkable lane from its floor mesh
  (`build_assets_local/floor*.bin`, stage 2 feet from `heights.bin`): it walks sideways from every course
  sample in 10-unit steps, stopping when the floor drops or steps more than 35; lanes are the intersection
  of each sample and its neighbours' measured bounds, then pulled in until every sample and halfway point
  sits on the floor. Result per stage (left..right, units from the centre line): Quick Mart -380..-20 /
  20..380 (narrow at the floor steps), ICW Arena -380..-50 / 60..380, Mall -380..-120 / 40..110,
  Farm -380..0 / 10..380, Military Base -380..380, White House -380..0 / 0..380 (narrow at its steps/doors).
  Written to `stages/stage01..06.json` `"lane"`; `tools/make_track.py` emits `Tn_L`/`Tn_R` in
  `src/tracks.h`, `tools/stage_data.py` passes `lane_l`/`lane_r` in the STAGES table. `src/main.c`: new
  `lane_at()` interpolates the lane; `update_run` clamps `plat` to it, so LEFT/RIGHT stop Dom at the floor
  edge in every level. Floor tiles and switches whose old spots fell outside the lane were moved (Quick
  Mart stall/recover/accel/decel tiles, Mall right-side tiles, Farm BARN DOOR 200 -> 100, White House
  recover/decel tiles); stage 1 intruder stays at -230 (test pins it), stage 4 intruder already moved to 100.
- LEVEL CREATOR: `src/save.h` gains `creator` (byte 49). `cr_open` opens when the last level clears in
  `chain_end`; the menu (`menu_count`/`menu_kind`) gains row kind 4 `LEVEL CREATOR` (orange) while open.
  New states `ST_CREATE` (pick 1 of 4 pre-made tracks = stages 0..3, showing that level's switch objects and
  count) and `ST_CEDIT` (2D map panel of the track polyline, start dot, placed obstacles, blinking cursor;
  UP/DOWN move the cursor 32 units a frame, LEFT/RIGHT picks the object, SQUARE cycles LEFT/CENTRE/RIGHT
  lane via `cr_lane_lat`, X places/removes an obstacle at the nearest spot within 32, max 8, START plays,
  TRIANGLE back). `creator_start()` copies the track row into `work`, builds `cr_gad` from the placed
  obstacles (each `required`, refund 70), sets name `YOUR LEVEL`, sub = track name, own card text, and runs
  through the normal flow with `creator_play = 1`: no best score, rank or campaign changes, free retry on
  GAME OVER, result screen `YOUR LEVEL CLEAR!` / `BACK TO THE LEVEL CREATOR` returns to the editor, pause
  RETIRE returns to the editor.
- Host test `ds/tests/domino2_host_dump.c`: new checks for the lane range on all six levels, the LEFT/RIGHT
  clamp, the locked/unlocked menu row, the saved unlock, track pick, editor cursor/object/lane/place/remove,
  the created level's switches, the bot clearing it with no rank, return to editor, TRIANGLE back. Tile and
  bump/stall/decel tests now steer into the tile/domino lane (the clamp can push a hard-set lat off). 359
  checks pass, 0 fail; `make_track.py --check` and `stage_data.py --check` pass.
- Booted the rebuilt real-asset ROM (8,006,208 B, md5 96275fe598c29e899954d2246b6702dc) in pcsx_rearmed:
  title (frame 420), opening (700), menu (880/1050) shows START / RESTART X0 / OPTION with no LEVEL
  CREATOR row while locked. Temporary start builds with the new clamp holding LEFT or RIGHT on each level
  (sheets `downloads/private_real_build/shot_lane_*.png`) show Dom staying on the floor edge on all six.
  Temporary builds drove the creator on screen with the pad: menu row (shot_creator_menu.png), locked menu
  (shot_menu_locked.png), track pick (shot_creator_tracks*.png), editor with three obstacles in different
  objects and lanes and a removed/placed obstacle (shot_creator_edit.png), YOUR LEVEL card
  (shot_creator_card.png), creator level running with a placed obstacle prop and TRICK SET
  (shot_creator_play.png), and the YOUR LEVEL CLEAR! result screen (shot_creator_clear.png).
- Private build folder `downloads/private_real_build/` (gitignored): new `mr_domino_2.bin`/`.cue`, new
  screenshots, README seventh-build note, pack zip rebuilt with the new ROM and README (11,850,482 B, md5
  51edce98bc8725be6161a123d22c82a2; unzip -tq clean; ROM inside matches md5 96275fe...).
- NOT VERIFIED: RG DS Plus hardware, real-pad play, sound; the creator result/retry paths were seen only via
  temporary start builds and the host test (the menu-to-creator path was driven on screen up to track pick
  and editor). The lane clamp keeps Dom on the floor mesh, so wide floor areas that belong to the level's
  own ground (Arena ring, Farm yard, Base tarmac, White House rooms) are still walkable.

## 2026-12-26 — Freebuff — Mr. Domino 2: Back from the Boneyard — six new themed levels and the Oval Office ending (sixth private build)

- Request: the game is now "No One Can Stop Mr. Domino 2: Back from the Boneyard", with six new levels in this
  order: Quick Mart, ICW Arena, the Galleria Mall, Moonlight Holler Farm, the Military Base and the White House,
  ending with Mr. Domino as president in the Oval Office.
- `stages/stage01..06.json`: new title, sub-title and card text. Each slot takes one of the original disc's stage
  bundles (1 = the shop, 2 = the casino, 3 = the fun park, 4 = the park, 5 = the rooftops, 6 = the house), so its
  floor model, props and textures match its own course. New switch names and positions (5/7/5/7/10/4 switches,
  5/7/5/5/8/4 required), 12 floor tiles a stage with one hint and one goal, a new intruder patrol (stage 1:
  8800..10000) and new rival names. Supply, rank ladder and rival scores stay per slot.
- `src/main.c`: the logo now reads `MR. DOMINO 2` with `BACK FROM THE BONEYARD` under it; the opening card reads
  `MR. DOMINO 2!` and shows the same line. New `ST_END` screen after the last stage: cream walls, gold curtains,
  the seal and the desk, Mr. Domino standing in the Oval Office, `MR. DOMINO IS PRESIDENT` / `PRESIDENT DOMINO`;
  START returns to the title.
- Rebuilt the real-asset PSX image (7,980,336 B, md5 6925188d2e53d6e111a66d4f5af68ac3) and booted it in
  pcsx_rearmed: frame 700 shows the new title, and the shop level runs with its own floor, shelves, `STAGE 1` and
  `DOM 88`. A temporary `ST_RUN` start build showed the White House halls (`STAGE 6`) and the Oval Office ending.
- `ds/tests/domino2_host_dump.c`: stage names, lengths, prop counts, height checks, scenery lists, the intruder
  stretch, tile counts and the final-stage flow updated to the new data; 321 checks pass, 0 fail.
- All six levels were then checked on screen with temporary start builds in pcsx_rearmed: stage 2 (casino
  floor, `STAGE 2`, `DOM 130`), stage 3 (fun park walkway, `STAGE 3`, `DOM 140`), stage 4 (park cobbles and
  wall, `STAGE 4`, `DOM 150`) and stage 5 (rooftop deck, `STAGE 5`, `DOM 160`) draw with their own floors,
  scenery and HUD; a stage card build shows the farm card text fits the panel.
- Not verified: the six levels played start to finish on the RG DS Plus, and the sound by ear.

## 2026-12-26 — Freebuff — Mr. Domino: original played in the harness; title screen made to look retail (fifth private build)

- Request: play through the original No One Can Stop Mr. Domino ROM to learn how it looks and works, and remove
  the fan-made remake/sequel wording from the title screen so it reads like a real game.
- Original booted in pcsx_rearmed from `/tmp/orig_disc/mrdomino.cue` and taken to play (shots in /tmp/origshots).
  Title: `NO ONE CAN STOP / Mr. DOMINO`, `PRESS ANY BUTTON!!`, 1998 Artdink copyright, no number. Menu:
  START / RESTART x0 / OPTION. SELECT CHARACTER (rotating model, green checker), then SELECT NUMBER (pips on
  his back, left/right arrows), then play. Casino HUD: 5 trick lamps, green stamina gauge, points top right,
  domino supply 88 bottom right. Real props seen: chess set, cheese wheel, peppermint candy, dice, tally tiles.
- `src/main.c`: removed the logo `2`, removed `A FAN SEQUEL TO THE 1998 CLASSIC`, moved `PRESS ANY BUTTON!` down
  and `NOTAREAL GAME STUDIO` to the bottom line; the opening loading card now reads `MR. DOMINO!`; header
  comment no longer says fan sequel.
- Rebuilt the real-asset PSX image (7,975,632 B, md5 66e02dbf8e3e53ac1df247ee692a5ce3) and booted it: frame 340
  shows the clean title, frame 760 the `MR. DOMINO!` card. Copied into `downloads/private_real_build/` (gitignored)
  and rebuilt `Notareal_ROMs_all_updated_2026-12-26.zip`; `unzip -tq` OK and the packed bin md5 matches.
- Not verified: the new title on the RG DS Plus, and gameplay after this text-only change.

## 2026-12-25 — Freebuff — Mr. Domino 2: prop light fitted to named faces of a chess pawn (thirteenth build)

- Request: verify the new light on one clear face with a known normal instead of the left/right half comparison.
- Picked the white pawn's plinth on the red/white board (`shot_11450.raw`): top ring n=(0,1,0) reads (189,155,153),
  west chamfer n=(-0.894,0.447,0) reads (144,118,116), south chamfer n=(0,0.894,-0.447) reads (164,139,139).
  The pieces carry a pink material tint (the white board squares next to them are neutral (240,240,240)).
- `export_assets.py`: shade = 46 + 59*|N.L| with L = (-0.115, 0.927, 0.357), per-channel rgb = tint * shade,
  tint (0.975, 0.80, 0.79) for stage 1 floor.bin only (pieces and clock), neutral elsewhere; capped at 127.
  `main.c` `draw_obj`: textured prims use rgb[0..2]. Assets re-exported, PSX rebuilt.
- Check: stage 1 shot 2300 -> pieces read (188,152,148) and (148,120,120) against the measured (189,155,153) and
  (144,118,116). Host test 324 pass 0 fail; stage_data.py --check and make_track.py --check OK.
- Not re-run: stages 2-6 on screen after this change.

## 2026-12-25 — Freebuff — Mr. Domino 2: prop shade light measured from the original; stages 2-6 checked on screen (twelfth build)

- Request: measure the original's light (GTE setup or screenshots) and use it in the prop shade, then check
  stages 2-6 on screen.
- The GTE light setup was not decoded (the EXE writes control regs 0x08..0x0E through libgte helpers; the light
  data is built at run time). Measured from the original raw screenshots instead (shot_11410.raw, shot_11380.raw):
  the white-CLUT props draw as neutral greys (top about 240, sides 176..208, dark about 136; the clock slightly
  blue (198,193,217)); the right half of a piece is brighter ((210,204,207) vs (184,165,165)) so the light is
  white, from above and tilted to the right-front.
- `export_assets.py`: light (0.30, 0.80, 0.45), shade `68 + 52*|N.L|` (range 68..120 = the measured 240 and 136
  in rgb units where 128 is full texture), was (0.25,0.80,0.45) and 54 + 74 (54..127). Assets re-exported; PSX
  build rebuilt; stage 1 shot 2300 shows the shaded pieces and clock.
- Stages 2-6 on screen (PSX in pcsx_rearmed, temporary `load_stage(n)` at the card confirm, reverted, rebuilt;
  shots at 2300): stage 2 snack boxes show a light top and darker side (shade works), stages 3-6 start and draw
  their scenes and props; no crash. Shots in /tmp/s26_1..6/m.png.
- Host test 324 pass 0 fail; `stage_data.py --check` OK.
- Not verified: per-vertex gouraud, prop yaw in the shade, the exact original light matrix.

## 2026-12-25 — Freebuff — Mr. Domino 2: lit textured props get a face shade (eleventh build)

- Request: fix untextured props (continued), then continue until the game is complete.
- The white chess pieces, the clock and the slabs are objects of the stage FLOOR file (C01.TMD models 3-11, 22,
  24-27, 32-35), not only of O01.TMD; the first attempt (props only) changed nothing visible for that reason.
- `tools/export_assets.py`: `pack_objs(objs, shade=True)` sets rgb of each lit textured prim to one flat shade from
  its face normal, `54 + 74 * |N.L|` (world L = (0.25, 0.80, 0.45), two-sided); floor*.bin and props*.bin use it.
  `src/main.c` `draw_obj` textured prims now use `pr->rgb[0]` (was 128) unless the character override is on.
- PSX build rebuilt with re-exported assets and run in pcsx_rearmed (stage 1, inputs of the earlier run): shot 2300
  shows the chess pieces and the clock with grey shaded faces, the wood floor a bit darker; no crash. A first try
  with shade 112..176 showed no change (shade >= 128 clips to white).
- Host test 324 pass 0 fail; `stage_data.py --check` OK; `make_track.py --check` OK.
- Not verified: stage 2-6 look on screen, gouraud shading, the original's light tint (ours is neutral grey).

## 2026-12-25 — Freebuff — Mr. Domino 2: the real jama patrol in the engine (tenth build)

- Request: fix untextured props, play the stage 2-6 switches, use the real jama patrol, start the opening STR;
  then continue until the game is complete. This build does the jama patrol only.
- Patrol (measured earlier from the original RAM; this turn the /tmp/jam dumps f10850..f11400 show the whole cycle:
  idle at 2150 while the aim coordinate 0x800d2ce4 is 0, then 2150 -> 2050 -> 1950 -> 2050 -> 2150 ...; it holds
  at each waypoint 16 frames AND while the aim coordinate (Dom's 200-unit cell coordinate) does not change; e.g.
  f11100..f11220 it stands at 2050 for 130 frames while aim stays -550 and walks on when aim becomes -350).
- `stages/stage01.json` intruder = `{"lo": 1950, "hi": 2150, "lat": -320}`; stages 2-6 = old s +- 700 (ours) as
  lo/hi; `stage_data.py` checks lo < hi, (hi - lo) % 100 == 0 and emits `obs_def_t { lo, hi, lat }`.
- `src/main.c`: the intruder state machine (idle at hi, wakes when ps >= 200, 100-unit legs in 7 steps of 100/7
  every 2 frames = 14 frames a leg, position in 1/14 units, 16-frame hold plus a new 200-unit Dom cell before the
  next leg, turn around at lo/hi). Same hit rule (55) and 60-frame stumble.
- Host tests: block 24 rewritten for lo/hi/lat, the idle start, the patrol after Dom runs on, the hit and the
  stumble; `node ds/tests/test_domino2.js` 324 pass 0 fail; `stage_data.py --check` OK; `make_track.py --check` OK.
- PSX build rebuilt and run in pcsx_rearmed (stage 1, inputs `150-160:START,...`, shots 2150/2300/2450/2600): the
  stage 1 run starts and plays (shot 2450: STAGE 1, DRAGGED! message, Dom on the lane). No stumble seen in those
  shots; the intruder's hop/stumble on screen is not verified.
- Not verified: wake threshold, exact cell gate, stage 1 lane lat, jama prop model.
- Not done yet: the white-prop lighting fix, the stage 2-6 switch play, the opening STR.

## 2026-12-25 — Freebuff — Mr. Domino 2: white props root cause checked (no build, no game change)

- Request: fix untextured props, play the stage 2-6 switches, use the real jama patrol, start the opening STR.
  This turn checked the white props only; the other three items are not started.
- VRAM check of the original disc (pcsx_rearmed, `retro_serialize` savestates at f10900, f11400, f12000, f12600 of
  the stage 1 run; VRAM found in the state by the `PALET01.BIN` rows, stride 2048 B, base = 2726213 in the state):
  - The VRAM palette rect (64..768, 480..512) equals `PALET01.BIN`; the only runtime CLUT fills are the animation
    CLUTs at (64..432, 503/505/506/509) (e.g. (240..336, 506) and (240..336, 509) at f10900).
  - The CLUTs at x=512..768, e.g. (576,480) used by prop models 16/18/23 and (752,480), stay `0xFFFF` white in the
    original too. So a runtime palette bank is not the cause of the flat white props. (The "Clut Change" code at
    0x800c76c4.. only updates 16-colour slots at x=336..704 on rows 480..482.)
  - The white props are lit textured prims (TMD `lit` true, `gour` true or false, `rgb` empty): the original shades
    them per vertex from the normals and the light; `draw_obj` in `src/main.c` draws every textured prim with
    rgb 128 flat and no lighting. Fix = lighting for lit prims (needs normals exported in `prim.bin`), not a palette.
- Plan open item "Runtime palettes" updated with this result. No source change, no rebuild. `tools/__pycache__` removed.

## 2026-12-25 — Freebuff — Mr. Domino 2: stages 2-6 scenery props, scenery rotation checked, the jama patrol measured (ninth build)

- Owner: fix scenery rotation, play the stage 2-6 props, measure the jama patrol, then brainstorm follow-ups.
- Stages 2-6 scenery: `scenery` lists in `stages/stage02.json`..`stage06.json` from `overlay_dis.py` props():
  31, 38, 51, 33, 34 props (angles 0/90/180/270 degrees; variants 1..8; models up to 54 of the stage prop file).
  `stage_data.py` emits ST2_SCEN..ST6_SCEN; `stage_data.py --check` OK (6 stages, 38 switches, 4 optional).
- Scenery rotation: checked against the original, no code change. All 24 stage 1 angles and positions in
  `stage01.json` equal the original's live 32-byte prop records (RAM dumps f10600..f24000, record table pointer
  0x800b45b4): 0 degrees = identity, 90 = [[0,0,4096],[0,4096,0],[-4096,0,0]], 180 = diag(-4096,4096,-4096),
  270 = [[0,0,-4096],[0,4096,0],[4096,0,0]]. The yaw at `0x80018e64` is (angle << 12) * 0xb60b60b7 magic /
  4096 = angle * 4096 / 360 (truncated), passed to RotMatrix({0, yaw, 0}) = [[cy,0,sy],[0,1,0],[-sy,0,cy]]
  (psxgte.h; the GTE applies the rows to the vertex), which is the matrix `set_object(tilt 0)` builds. The
  earlier "angle sign not verified" item is now verified.
- PSX build played in pcsx_rearmed (temp `load_stage(n)` at the card confirm, reverted): stages 2, 3, 4, 5 and 6
  start and show their props (stage 2 snack boxes and candy jars, stage 3 room props, stage 4 park props,
  stage 5 ride props, stage 6 banners). The host harness draws stand-in shapes, so only the PSX run shows them.
- JAMA patrol (original disc, pcsx_rearmed RAM, inputs `5700-5720:A,6300-6320:A,6500-6520:B,6900-6920:X,
  8600-8620:B,9000-9020:A,9400-9420:X,9800-9820:Y`):
  - 10-frame dumps f10850..f11400: the shown position 0x800d61a8 stays in 1950..2150 and walks 1950, 2050,
    2150 (0x800d61a0 = 370, 0x800d61a4 = 0, slot 0x800d36f0 = 0x82, 0x800d3748 = -900 the whole run).
  - 1-frame dumps f10920..f10970: one leg is 100 units in 7 steps of 100/7 (14.3) units, one step every 2
    frames: 2050, 2036, 2021, 2007, 1993, 1979, 1964, 1950 (f10938..f10952) = 100 units in 14 frames (7.1 units
    a frame). It holds 16 frames at 2050 (f10923..f10938) and 16 frames at 1950 (f10951..f10966).
  - State 0x800d2ca8 = 1 while the position rises, 2 while it falls; target 0x800d2cf0 = 1950/2050/2150.
  - The aim coordinate 0x800d2ce4 is the walker's board cell coordinate (200-unit steps -1750, -1550 .. 850;
    map/col/row at 0x800b2d4c..4e); a move needs |cell - 0x2ce4| < 101 (0x800c80c4).
  - Our stage 1 intruder stays ours; no JSON change.
- Host test: block 23b checks all six scenery lists (counts, first and last entry, model index < nprop, yaw < 4096,
  a run start in every stage). `node ds/tests/test_domino2.js` 324 pass 0 fail.
- Follow-up brainstorm (sequel identity, the opening cutscene with pre-rendered art, game functions):
  `docs/MR_DOMINO_2_SEQUEL_PLAN.md` §0.7.
- Not verified: stage 2-6 board origins (their switches and tiles stay ours), the variant number meaning, the
  link between the 370 speed word and the measured 7.1 units a frame.

## 2026-12-25 — Freebuff — Mr. Domino 2: M3 all 30 real stage 1 tile cells, kinds 3 and 14 decoded (eighth build)

- Owner: fit all 30 real stage 1 tile cells into `stage01.json` and decode tile kinds 3 and 14.
- Kinds 3 and 14 decoded (from the EXE dispatch `0x80019b24` and the pcsx_rearmed frame traces `tl.txt` / `te2.txt` / `te.txt`):
  - 3 = stall: at (9,2,0) @(-350,-2550) the walker stops about 50 frames, then runs on at normal speed
    (`te2.txt` f12176..12236). Handler: calls `0x80015d80` (walk mode `0x2e88`=1, state `0x2cc0`=1, timer
    `0x2e98`=0, zeroes the pending chain points `0x3ff4`, the banked chain bonus `0x3ffc` and `0x2e92`), SE 0xd,
    event 1. Cells: (6,1,3) @(2050,950), (9,2,0) @(-350,-2550).
  - 14 = drag: at (6,2,1) @(2150,1150) entered fast (16.75 u/f) the speed drops to 4.5 u/f, at (0,0,5)
    @(-1450,-1350) entered normal (7.2 u/f) to 2.25 u/f, for about 45 frames (about 30% of the entry speed),
    then normal speed resumes. Handler: `0x2e98`=1 (mode < 2) or 2, `0x2e9a`=2 or 3 (the trace logs `0x2e9a`
    counting 3,2,1,0 after fast entry and 2,1,0 after normal entry), `0x2cc0`=4 or 5, `0x80014bb0(4)`.
    Cells: (0,0,5), (3,4,4), (6,2,1), (6,1,6), (7,1,8), (7,3,8).
  - Correction to the sixth build entry: the screen fade (`0x2e94`), the timer freeze (`0x2ecf`=1), SE 0xe and
    event 4 belong to kind 15 (the lap end), not to 14; 14 has no fade and no timer freeze.
- `stages/stage01.json`: all 30 real tile cells with their kinds: 9 accel, 11 decel, 2 stall, 6 drag, 2 goal
  (each converted to T1 s/lat with the make_track loop + nearest sample, `lat = dx*tz - dz*tx`; the 10 old
  entries keep their values; lat 400 at s 1397 is past LAT_MAX 380 and still reaches the centre lane at the clamp).
- Engine: new kinds `stall` (`TK_STALL`: Dom stands still 50 frames, cooldown 40), `drag` (`TK_DRAG`: speed x 30/100
  for 45 frames, triggered on entering the tile), `goal` (`TK_GOAL`: marker only - our lap rule is the domino
  bump, so it has no rule). `stage_t` gains `ntile`; the tile loops use `STAGES[stage].ntile`; `NTILE` is now the
  32 cap and the JSON accepts 1..32 tiles. `stage_data.py` emits `STn_TILE[<count>]` and the ntile field;
  `overlay_dis.py` `TILE_KINDS` text updated, selftest checks the names of 3, 14, 15.
- Host tests: the stage 1 rule checks (6, 7, 11) run on the clear lane `plat = -300` (the real drag cell (0,0,5)
  maps to T1 397/0, right at the start lane, so `begin()` ends inside it); new block 11b checks the 30 cells
  and their kinds, the drag speed (30%), the stall (stands still 50 frames, then runs on) and the goal marker
  (runs across, score and tricks kept). `node ds/tests/test_domino2.js` 308 pass 0 fail; `overlay_dis.py
  --selftest` OK; `--check` OK for all six; `stage_data.py --check` OK.
- Not verified: stage 1's real tiles on screen (no PSX build run), the meaning of the counters 0x3ff4/0x3ffc
  (read as pending and banked chain points from the code at 0x80013b5c), whether the original kinds 3/14/15
  are the manual's Reset / Recover / Hint tiles (not established), STAGE06 tile values 6/7/8.

## 2026-12-25 — Freebuff — Mr. Domino 2: M3 stages 2-6 overlays, the jama decode, stage 1 scenery props (seventh build)

- Owner: decode stages 2 through 6 overlays, decode intruders / obstacle, place stage 1 props.
- `tools/overlay_dis.py` now decodes all six overlays (`--check` OK for STAGE01..06.BIN): `header()` finds a pointer run of any length (not only a run of the header count), `check()` no longer demands header count == switch count, `tile_cells()` leaves `world` out where `BOARD_ORIGINS` has no map, the anchor bounds are +-8000 (stage 3 reaches 4500).
- Decoded (owner's release, not in the repo):

  | stage | header count | handler pointers | switches (scores) | boards | props | actors | lane nodes / anchors | tile cells |
  |---|---|---|---|---|---|---|---|---|
  | 1 | 5 | 5 score stubs | 5 (100/120/150/200/250) | 11 | 24 | 4 | 119 / 8 | 30 (1,2,3,14,15) |
  | 2 | 9 | 7 pointers to functions | 7 (no score constants) | 9 | 31 | 5 | 49 / 4 | 40 (1,2,3,14,15) |
  | 3 | 6 | 6 score stubs | 5 (300/100/150/200/250) | 11 | 38 | 4 | 22 / 10 | 6 (1,2) |
  | 4 | 7 | 9 score stubs | 9 (100/110/120/130/150/170/200/250/300) | 18 | 51 | 8 | 81 / 24 | 74 (1,2,3,14,15) |
  | 5 | 11 | binary start, no stubs | 10 (no scores) | 20 | 33 | 9 | 104 / 55 | 0 |
  | 6 | 12 | pointer tables | 11 (no scores) | 24 | 34 | 11 | 15 / 6 | 11 (values 6,7,8, not decoded) |
- Switch cells: stage 2 (0,2,35,t3) (0,3,6,t10) (2,16,0,t20) (4,1,2,t31) (4,2,15,t34) (7,35,2,t45) (7,24,2,t49); stage 3 (9,2,21,t27) (2,2,19,t6) (4,1,15,t12) (8,3,29,t23) (8,3,13,t21); stage 4 (5,1,0,t9) (5,11,1,t10) (8,2,2,t18) (10,12,16,t25) (2,1,2,t0) (11,21,2,t26) (12,2,1,t36) (3,7,1,t35) (14,20,0,t40); stage 5 (9,6,11,t26) (10,6,1,t12) (12,1,4,t30) (12,6,19,t43) (14,4,8,t39) (16,4,5,t9) (0,7,17,t13) (1,21,2,t10) (4,2,7,t46) (6,21,2,t45); stage 6 (1,11,1) (2,2,10) (3,7,1) (10,16,3) (11,3,12) (12,18,4) (13,2,9) (21,3,10) (22,14,4) (22,3,2) (23,3,13), tile numbers 0. Starts: stage 2 (-2450,0,-1750) map 0 (2,45); stage 3 (-1350,0,-3650) map 10 (4,3); stage 4 (-3150,0,850) map 4 (1,30); stage 5 (-250,-450,-950) map 8 (2,6); stage 6 first start (950,1000,-450) map 0 (2,11) (the overlay calls start 3 times, the 3 sub-stages).
- Intruder / obstacle (jama): the `0x80019080` actor table is NOT the obstacle. It lists animated prop ids: the render code at `0x8001f568` draws an id when byte 0 of its 20-byte entry in the `0x800b06c0` table is 1, and in the stage 1 RAM dumps actor ids 22 and 24 flip active during the run. Stage 1's 4 actors are at (-1450,0,1250), (1950,0,1550), (2050,100,-650), (150,0,-2850) with ids 11, 22, 24, 34.
- The jama is a task inside the overlay: STAGE01's init at `0x800c79d8` sets 4 slot records at `0x800d3938 + (0x80..0x83) * 0x50` to speed 370 (23.1 units a frame; our JSON intruder speed is 24) and position 2150, sets `0x800d3748 = -900` and picks the active slot `0x800d36f0` = 0x82, or 0x83 when the halfword `0x800b36b6` is 2. The state machine at `0x800c7a6c..0x800c82d0` reads the walker's direction (`0x800b2ec1` via `0x800153c4`), the walker's position (`0x800b2e80/82/84` via `0x80015354`) and the pointer `0x800b2cf8` (`0x80015394`), jumps on the direction through the 8-entry table at `0x800c2108`, and moves the position field by |cell - walker coordinate| clamped to 100 units (0x65) a step. Live in the stage 1 run (RAM dumps f10600..f14600) the slot speed stayed 370 and the position moved 2150 -> 2093 -> 2050 -> 1950 ... in 100-unit cell steps. Not decoded: what the coordinates mean and the patrol. `stage01.json` intruder is unchanged (ours).
- Stage 1 props: the 24 overlay props (world x, y, z, model index, variant, angle in degrees 0/90/180/270) are now `scenery` in `stages/stage01.json` (first (-1550,-50,-450) model 5 variant 5 angle 0; last (1950,100,-1050) model 27 variant 7 angle 180; models 0..34 of O01.TMD's 91 objects). `tools/stage_data.py` validates `scenery` (optional list, at most 128) and emits `scen_t ST1_SCEN[]`; `stage_t` gains `scen`/`nscen`; `draw_world()` draws them (`model < nprop` guard, range 220, yaw = angle * 4096 / 360).
- Host test: new block 23b checks the 24 scenery props (count, first and last entry, model index inside the prop file, yaw range). `node ds/tests/test_domino2.js` 297 pass 0 fail; `overlay_dis.py --selftest` OK; `stage_data.py --check` OK.
- Not verified: the on-screen scenery (the PSX build was not rebuilt or run; the host harness draws through stand-in assets), the angle sign and the variant meaning, the stage 2-6 switch and tile positions in the stage JSONs (no board origins for those maps), the jama meaning, the STAGE06 tile values 6/7/8.

## 2026-12-25 — Freebuff — Mr. Domino 2: M3 real stage 1 tile kinds from the board cells (sixth build)

- Owner: continue M3: decode the real stage 1 tile kinds from the original (which of the 8 anchor points are recover, reset, accel, decel or hint tiles) and update stage01.json, docs and tests; keep the host tests green and push.
- The 8 anchors are NOT floor tiles. They are the camera rail: the EXE global 0x800909cc points to the anchor table, and only the camera code reads it (0x8002d1c8 sets GTE registers and calls 0x8002d940, 0x8002dc90, 0x8002de94, 0x8002e858, 0x8002e94c). No floor or tile code touches them.
- The real floor tiles are bits 19..22 of the board cells (a 4-bit tile/event number). The per-cell handler 0x800197d0 reads `(cell >> 19) & 0xf` and calls 0x80019b24 on it; 0x80015b54 writes it back. STAGE01 has 30 special cells: 1 (9 cells), 2 (11), 3 (2), 14 (6), 15 (2).
- Kinds from the original running in pcsx_rearmed (frame trace of world position and pad, no input, and with D-pad LEFT held):
  - 1 = accel: crossing (2,3,5) @(-1150,950) at f12606 and (2,0,5) @(-1450,950) at f12952..13076 doubles the walker speed (7.5 -> 16.5 units a frame) for about 40 frames.
  - 2 = decel: (4,3,4) @(-350,1950) at f12700..12840 and (8,3,5) @(1650,-2650) halve the speed to 3.5 units a frame for about 120 frames.
  - 15 = lap end (goal): the 2 cells (6,0,3) @(1950,950) and (9,2,3) @(-350,-2850); the walker stops for about 160 frames, then restarts at the start cell (0,2,9). Not one of the engine's 5 tile kinds.
  - 14 = not verified: slows to 4.5 units a frame for about 45 frames, screen fade (0x2e94), freezes the stage timer (0x2ecf=1, checked at 0x8001ca64), SE 0xe, pushes child proc 4.
  - 3 = not verified: the 2 cells (6,1,3) @(2050,950) and (9,2,0) @(-350,-2550) next to the lap ends; sets 0x2cc0=1, zeroes struct 0, SE 0xd, pushes child proc 1.
- `stages/stage01.json` tiles are now 10 real cells, each converted to T1 (s, lat) (nearest track sample, signed lat = dx*tz - dz*tx): the 9 accel cells 1297/-100, 2697/0, 2697/300, 5074/-50, 7574/-50, 9674/150, 10474/-150, 12036/371, 15573/0 and the decel cell 4646/150 (map 4 (3,4)). NTILE is 10, so the other 10 decel cells, the goal cells and the kinds 3/14 are not in the JSON yet. The invented tiles on the anchors and the 2 extra tiles are gone. `tracks.h` and `stages.h` regenerated.
- `tools/overlay_dis.py`: `TILE_KINDS`, `tile_cells()` (kind, map, col, row, world), `--tiles`; `--check` rejects an unknown tile number; the selftest asserts the tile cell decode; the docstring says the anchors are the camera rail, not tiles.
- Host test: stage 1's list has no recover/reset/hint tile now, so tests 9 (recover), 10 (reset) and 19 (hint) read stage 2's list through a new helper `stage_data(n)`; the reset tile check uses `STAGES[stage].supply0`.
- Checks: `node ds/tests/test_domino2.js` 292 pass 0 fail; `overlay_dis.py --selftest` OK; `--check` OK; `--tiles` prints 30 tile cells (1 x 9, 2 x 11, 3 x 2, 14 x 6, 15 x 2).
- Not verified: the kinds 3 and 14 (not mapped to recover/reset/hint), the real cells left out by NTILE=10, the intruder position, stages 2-6 overlays, ROM rebuild.

## 2026-12-25 — Freebuff — Mr. Domino 2: M3 board cell -> world, real stage 1 switch positions (fifth build)

- Owner: continue M3: decode the real switch world positions from STAGE01.BIN, move them into stage01.json, keep the host tests green and push.
- Board cell -> world, measured from the original running in pcsx_rearmed (a headless frontend logged world x/y/z, cell map/col/row and the pad each frame): `world_x = X0[map] + 100*col`, `world_z = Z0[map] - 100*row`; 100 units a cell, y from the floor heights. Board origins (X0, Z0): map0 (-1450,-850), 1 (-1650,-50), 2 (-1450,1450), 3 (-1450,2250), 4 (-650,2350), 5 (1350,2150), 6 (1950,1250), 7 (1850,550), 8 (1350,-2150), 9 (-550,-2550), 10 (-1450,-2050). A no-input lap walks maps 0-6 only; holding D-pad LEFT leaves the lane at the junction cells (cell bit 31 with pad bit 0x8000) through maps 7, 8, 9, and RIGHT (cell bit 30 with pad bit 0x2000) at map 9 col 14 then leads through map 10 into map 0 col 3. `0x8001b9e0` does the 45-degree junction turn on the pad word `0x800b76fc` (LEFT 0x8000, RIGHT 0x2000, UP 0x1000, DOWN 0x4000; A/B/X/Y 0x20/0x40/0x10/0x80); the cell's direction bits 13..15 are the 8-step heading. No origin table was found as plain literals in the overlay or the EXE.
- Switch world points: (2,1,7) -> (-1350, 750); (4,19,3) -> (1250, 2050); (7,2,1) -> (2050, 450); (9,13,2) -> (750, -2750); (10,3,2) -> (-1150, -2250). Converted to the T1 loop (nearest sample + signed lat, `lat = (dz*dx - dx*dz)/L`): s/lat (2496,100) (6272,50) (8480,50) (12800,75) (15200,281). `stages/stage01.json` tricks are now HIGH ROLLER 2496/100, ROULETTE SPIN 6272/50, DICE ROLL 8480/50, CHIP TOWER 12800/75, LUCKY DICE 15200/281 (same order, score order 100/120/150/200/250); `tracks.h` and `stages.h` regenerated.
- Our invented extra tile at (15000,-150) sat on the approach to the real LUCKY DICE switch and its recover kind pulled the host bot away (FAST failed to arm the switch on lap 1); moved to (9600,-180). The 8 anchor tiles keep their (s, lat); kinds and the 2 extra tiles are still ours.
- `tools/overlay_dis.py`: `BOARD_ORIGINS` + `cell_world(map, col, row)`, switch records carry `world`, new `--world` option (and `--switches` prints the world point), docstring updated, selftest checks the world values.
- Checks: `node ds/tests/test_domino2.js` 292 pass 0 fail; `overlay_dis.py --selftest` OK; `--check` OK; `--world` prints 11 boards and the 5 switch world points.
- Not verified: tile kinds, the 2 extra tiles and the intruder position (still ours), the other stages' overlays (their init layouts differ), ROM rebuild.

## 2026-12-25 — Freebuff — Mr. Domino 2: M3 overlay decoder, stage 1 start and tiles (fourth build)

- Owner: start M3, write the overlay_dis tool for STAGEnn.BIN, decode the real switch and tile positions for stage 1, move them into the stage JSON, keep the host tests green and push.
- New `games_source/mr_domino_2_psx/tools/overlay_dis.py` (pure Python, no capstone, no disc files in the repo): decodes a STAGEnn.BIN overlay at 0x800C2000. It reads the header (u32 gadget count, strings, handler pointer table; each stub `j tail; addiu s1, zero, K` gives the switch score), finds the init calls to the six EXE helpers (0x80017424 switches, 0x80016714 floor boards, 0x80018e64 props, 0x80019080 actors, 0x80014ec8 start, 0x8002cc50 settings), reads their arguments from the instructions before each call and its delay slot, and decodes switches (map, col, row, tile, score), floor boards (w, h, cells), props, actors, start, the 119-node lane grid and the 8 anchors. Options `--switches --maps --props --anchors --json --check --selftest`.
- STAGE01.BIN: 5 switches at board cells (2,1,7), (4,19,3), (7,2,1), (9,13,2), (10,3,2), icon tiles 9/20/24/32/36, scores 100/120/150/200/250; 11 boards with 835 cells; start (-1250,0,-1750) at map 0 cell (2,9); 24 props, 4 actors; 119 lane nodes; 8 anchors. STAGE03 and STAGE04 decode the same way; stages 2, 5, 6 use other init layouts and only partly decode.
- `stages/stage01.json`: `loop.rotate_to = [-1250, -1750]` (decoded start; T1 length stays 15776, T1 arrays change); tiles 0..7 are the 8 decoded anchors as (s, lat) on the loop, tile kinds assigned by us, 2 extra tiles fill NTILE=10. Switches and intruder keep our layout, re-based to the rotated start (tricks 2048..14024, intruder s 11824). NOT moved: the switch world positions — the switches are floor board cells and the board cell -> world placement table is still open (RE-1).
- Checks: `node ds/tests/test_domino2.js` 292 pass, 0 fail (new check: `overlay_dis.py --selftest`); `overlay_dis.py --check` on STAGE01.BIN OK; harness recover-tile, switch-name and intruder-position checks follow the new data. Docs: sequel plan §0.2, plan §25, README, nrknowledge `domino2-overlay-dis`, WP-9.1 notes, taskboard.
- Not verified: stage 1 in the emulator (no ROM rebuild here); that the 8 anchors are the original's floor tiles; the real switch positions on the track.

## 2026-12-25 — Freebuff — Mr. Domino 2: M1 stage JSON + generators, OPTION OPENING row (third build)

- Owner: continue the sequel plan, add the stage JSON and generator, then the next milestones; keep host tests green and push.
- M1 data foundation: `games_source/mr_domino_2_psx/stages/stage01.json`..`stage06.json` now hold all stage data (card text, loop, assets, props, supply, switches, tiles, intruder, ranks, rivals). `tools/make_track.py` reads the JSON loops (and checks positions fit the loop) to write `src/tracks.h` (same output as before); new `tools/stage_data.py` validates the JSON and writes `src/stages.h` (RANKWORD, RANK_THR, RIVAL_NAME per stage, RIVAL_SCORE, OBS, STn_GAD, STn_TILE, STAGES). Both have `--check`; `main.c` no longer holds any stage table.
- Tests: `ds/tests/test_domino2.js` runs both `--check`s; harness adds two table checks (rival names per stage, generated switch names/flags): 291 pass, 0 fail.
- M4 slice: OPTION fifth row `OPENING` replays the opening cinema and returns to OPTION on skip or end (`intro_ret`); 6 new host checks. Seen in pcsx_rearmed: OPTION with five rows, OPENING selected, opening replaying.
- ROM rebuilt: ISO 7,970,928 B, md5 e645002e29edbdcc5f5746d2e2b283bf, EXE 505,856 B; private copy and its README updated. Docs: sequel plan §0.1, plan §24, README, nrknowledge `domino2-stage-json`, WP-9.1 notes + taskboard.
- Not done: attract loop on the title, name entry, real switch/tile placements (RE-1), stage mechanics, camera, character intruders, music (XA), movies (STR), seven new stages, editor.

## 2026-12-25 — Freebuff — Mr. Domino 2: sequel plan started in the engine (rules, ranks, unlocks, save, memory card)

- Owner: "okay implements all your plans". First slice of the sequel plan in code: every item that needs no new art, music, movie or editor work. The rest is listed in the plan's new §0 status.
- Engine (`games_source/mr_domino_2_psx/src/main.c`, `src/save.h`): `MAXGAD 12`, `NTILE 10`, per-stage `ngad`/`need` and named switches (5 / 7 / 5 / 5+2 optional / 8+2 optional / 4; Stage 2 title `SHOP TILL YOU DROP`), per-switch refunds and required flags; cyan hint tiles that link the chain across a gap; one patrolling intruder per stage (`OBS[6]`, 60-frame stumble, no death); continues (3 a new game, spent on GAME OVER, none -> title, menu `RESTART Xn`); pause menu RESUME / RESTART / RETIRE; character traits (speed/breath) and the original unlocks (start with Mr./Miss; Bruce for beating the game; Pierre County all six + beat; D-M-?0 U.S. all six + beat; select screen skips locked); ROM rank ladder (6x8 thresholds at 0x800734C4, TOWN..UNIVERSE), rival-score placing, results with PLACE / TRICKS n/need / DOMINOES LEFT BEHIND / NUMBERS LEFT / YOU ARE THE BEST IN-ON THE ... / RANK IN THE ... / FINAL / NEXT-TOTAL, per-stage best score and rank; ranking screen for all six stages with 10 ROM rivals + YOU and LEFT/RIGHT; BUTTON ASSIGN page 1 real lay-button remap (ANY FACE / CROSS / CIRCLE / SQUARE / TRIANGLE) used by `lay_held()`.
- Save: `src/save.h` (DMN2 block, checksum, 64-byte blob in one 8 KB block); memory card in `main.c`: `BASLUS-DOMINO2` one-block file over 128-byte sectors (directory 0x51/0x2000/name at +10/XOR checksums, format, save/load/overwrite), BIOS card calls on PSX and an in-memory card on the host; MEMORY CARD screen FORMAT (ARE YOU SURE) / SAVE / LOAD / OVER WRITE with the original's messages; LOAD adds the menu CONTINUE row that reopens the saved stage card.
- Tests: host harness `ds/tests/domino2_host_dump.c` from 188 to 281 checks, all pass; `ds/tests/host/psx/psx_host.h` gets `#define NR_HOST 1`; `README.md` rewritten for this build; sequel plan §0 status; plan §23; nrknowledge entries.
- Build and emulator: real-asset ROM rebuilt (ISO 7,970,928 B, md5 550e291793deedd669570391f5e05737, EXE 505,856 B) and copied to `downloads/private_real_build/`. pcsx_rearmed (HLE BIOS) shots: new menu, OPTION, STAGE 1 and STAGE 2 rankings, BUTTON ASSIGN page, MEMORY CARD (CARD 1, FORMAT confirm, SAVE -> DATA EXISTS ON MEMORY CARD with LOAD / OVER WRITE / FORMAT, LOAD), menu with CONTINUE. NOT verified: a real card on the RG DS Plus, save persistence across emulator runs (HLE card is in memory), the new rules in the emulator (host test only), sound by ear.
- Still open from the plan: stage JSON + generator, real switch/tile placements, stage mechanics and the three-part Stage 6, palettes, camera, scoring tuning, character intruders, music (XA) and movies (STR), the seven new stages, endings/staff, editor and tools, RG DS Plus playthrough.

## 2026-12-25 — Freebuff — Mr. Domino 2: detailed sequel plan and improvement roadmap

- Owner: "once you have a better understanding of the original game I want you to make a detailed plan for the sequel and how improvements can be made to what we've already got." Documentation task; no game code changed.
- New `docs/MR_DOMINO_2_SEQUEL_PLAN.md`: current-build snapshot; definition of done; improvement backlog with priority/size/acceptance (R1–R11 engine rules: per-stage trick count + required count, hint tiles, real scoring shapes, trick refunds, ROM rank thresholds + `YOU ARE THE BEST …`, results `NUMBERS LEFT`, obstacle intruders, continues + pause RESTART/RETIRE/EXIT, character traits/unlocks, camera; S1–S8 original-stage fidelity: stage JSON source of truth, official titles and counts, real switch/tile placement, alternate routes, stage mechanics incl. three-part Stage 6, palettes from `STAGEnn.DAT`; F1–F5 front end; B1–B3 save; A1–A6 audio/movies; T1–T7 tools/tests); seven new stage specs (owner slot with recommended The Giant Library plus Movie Theater/Big Bathroom alternatives, Toy Store, Diner Kitchen, Video Arcade, Beach Boardwalk, Train Station, Domino Factory in three parts) with tricks, intruder, supply, tiles, music, palette, budgets and proposed rank thresholds; stage JSON schema v1 + `tools/stage_data.py` generator; disc layout (`STG1..STG7`, `MOV/`, `XA/` keeps root under 30 entries); RE tasks still open; milestones M0–M10 with exit checks; first five steps; ten owner decisions with recommended defaults; risks; file touch list.
- Correction found while checking the SDK: earlier notes said mkpsxiso cannot embed XA/STR. mkpsxiso 2.03 supports `<file type="mixed">` and `<track type="audio">`; PSn00bSDK 0.24 ships `cdrom/cdxa` (XA audio) and `mdec/strvideo` (STR + XA via `psxpress.h`) examples; `psxapi.h` exposes the BIOS memory-card calls (`InitCARD`/`StartCARD`/`_card_read`/`_card_write`/`_card_info`/`_card_status`) — no `psxcard.h` exists. Music and movies are feasible; deep-dive §9.4 and the README sound bullet updated.
- Doc updates: `docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md` §9.4 + open question 5; `docs/MR_DOMINO_2_PLAN.md` §22; `games_source/mr_domino_2_psx/README.md` pointer and sound note; `ds/kit/nrknowledge.js` entries `domino2-xa-str-feasible`, `domino2-sequel-plan`; WP-9.1 notes and TASKBOARD.
- Checks: docs only; `node --check ds/kit/nrknowledge.js`, entries load in `K.FIXES`, `node tools/gen_taskboard.js`; no ROM rebuild, no emulator run, host result (188 pass) untouched.

## 2026-12-25 — Freebuff — Mr. Domino 2: original-game deep dive (ROM + sources) and sequel scope

- Owner: "do a deep dive investigation on the original ROM in both the code and information online about the game so that you can get the full scope of what I want the sequel to look like." Documentation/research task; no game code changed.
- New `docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md`: release facts, six-stage table with official/Japanese names, required trick counts (5, 7, 5, 5+extras, 8+extras, 3-part), starting supplies and C/O object counts from the TMD headers, the five characters with speed/unlock/ending/DMN vertex count, full rules/controls/tiles/scoring, front end and OPTION list, save format, disc inventory and formats, decoded ROM tables, design intent and pitfalls, and the sequel scope (feature gap table, S0–S7 build order, open decisions).
- ROM findings (US SLUS_008.04, load 0x80010000, overlays at 0x800C0000): rank names table 0x80073440 (TOWN..UNIVERSE) and 6 stages x 8 score thresholds at 0x800734C4 (e.g. stage 5 U.S.=28000 matches the speedrun guide; stages 1, 2, 5, 6 match exactly); rank compare code 0x80036F10, results draw 0x80038FB8; strings 'YOU ARE THE BEST' 0x80010DD4, 'IN THE'/'ON THE'; unlock rules and per-stage best-rank bytes. Save: product `BASLUS-00804DOM`, 8 KB buffer 0x800B0CC0 with u32 sum of 0x1FFC bytes at 0x800B2CBC, builder 0x800307EC, load 0x80030D4C, 0x898-byte payload at 0x800B3748 (stage, character, speed, BGM/SE volumes, five config halfwords, six per-stage best-rank bytes, five unlock bytes with 0x800B3764 = Bruce, then 6x10 ranking entries); default rival scores 0x80072598 (10 per stage), colour/pattern tables 0x80072688 / 0x8007291C / 0x80072B74; stage 1 names DOMINO, CHESS, DICE, PAGE1, POKER, B. JACK (from the earlier emulator run) have no plain ASCII on the disc. Stage advance 0x800130DC; cheat addresses mapped (score 0x8008CEE0, stamina 0x8008CC04, continues 0x800B6BAC, stage 0x800B2D98, debug 0x800B76FC).
- Disc map: STR list (ADLOGO, OPENING, END1-5, STAFF, STAGE.STR 37.7 MB, COMMON.STR 38.7 MB), STAGEnn.BIN gadget/obstacle code (Jama), STAGE13.BIN front-end strings, STAGE14.BIN title, STAGEnn.DAT 42,048 B runtime palette bank (undecoded), TH4/PALET/TMD sizes, SET/VAB sizes, DMN header details (vertex counts 90/120/98/88/120; frames u32 count + 8-byte deltas at 732 B per 90-vertex frame; types 3/4/6 and chunks 8–15 still unmapped). Online: manual, FAQ 4684, speedrun guide, TCRF, Wikipedia, HG101, GameSpot/IGN, psx-spx, DominoRecomp notes (their 0x800BCC0 is a typo for 0x800B0CC0).
- Doc updates: `docs/MR_DOMINO_2_PLAN.md` §21; `games_source/mr_domino_2_psx/README.md` pointer; `ds/kit/nrknowledge.js` entries `domino2-original-rank-table`, `domino2-original-save-block`, `domino2-original-disc-map`; WP-9.1 notes and TASKBOARD.
- Checks: docs only; `node -e "require('./ds/kit/nrknowledge.js')"` + `node tools/gen_taskboard.js`; no ROM rebuild, no emulator run, existing 188-check host result untouched.

## 2026-12-25 — Freebuff — Mr. Domino 2: the original's sound effects on the SPU (SE)

- Continued the project's stated next step ("sound, saved ranking, RG DS Plus check"): sound. The original's music lives in the XA audio streams of STAGE.STR / COMMON.STR (mkpsxiso cannot put XA in the image) and its SET "songs" 0/75 are only 2-5 s jingles; its sound effects, though, are the tiny SET sequences (songs 0..39) played on the stage's VAB instrument bank, and those fit (STAGE04's programs 3..16 are the common SE instruments of every stage bank; STAGE04 SET songs 1..39 match STAGE01's and STAGE13's 1..16).
- New tool `games_source/mr_domino_2_psx/tools/make_se.py <extract>`: parses STAGE04.VH/.VB (VabHdr, ProgAtr, VagAtr, size table, VAG bodies) and STAGE04.SET (pQES: var-length deltas, running status, meta tempo/end, 9n/8n notes, Cn program, Bn ctrl 7 channel volume), picks the tone for each note (first with min<=note<=max else nearest centre; pitch 4096*2^((note-centre+shift/128)/12)), turns ticks into game frames (tempo/res -> 60 Hz, note-off at least 3 frames after note-on), and writes `src/se.h` (numbers only: SE_SMP[29], SE_EV[150], SE_SONG[27], SE_BANK_LEN 86176, 27 SE ids; `SE_LEN_ONLY` omits the tables) plus gitignored `build_assets_local/se_bank.bin` (86,176 B of VAG bodies). Called from `export_assets.py`. Song -> sound map (ours, from each song's shape): MOVE=1 (menu blip), OK=4, BACK=3 (2-note chord), LAY=15, CHAIN0..15 = songs 16..31 (chromatic run on program 17), TRICK=36 (arpeggio), CLEAR=0 (the stage's own ~4 s multi-channel jingle), FAIL=12, COUNT=35, BUMP=11 (chord), ARM=37, GO=9.
- `src/main.c`: `#include <psxspu.h>` and `"se.h"`, `extern const uint8_t se_bank_bin[]`; SE player (`SE_BASE 0x4000`, `SE_VOICES 16` round robin): `se_init()` (SpuInit, DMA mode, `SpuWrite(se_bank_bin, SE_BANK_LEN)`, wait, master volume 0x3FFF), `se_play(id)` (key-off voices of other sequences, restart), `se_tick()` (events on the frame clock; key on writes ADSR1/2, ADDR, FREQ, VOL L/R = event volume * `sound_se` / 10, then SpuSetKey; key off matches the sequence's voice by channel and pitch; sequence ends when its list is done). `se_tick()` at the top of `game_frame()`, `se_init()` in `game_init()` after `load_vram()`.
- Triggers: title confirm; UP/DOWN/LEFT/RIGHT in menu, OPTION, ranking, sound mixer (RIGHT also plays SE_LAY as a level tick), select/number/speed/select screens -> SE_MOVE; confirms -> SE_OK; backs and cancels -> SE_BACK; pause/resume; results/fail START; countdown ticks (timer 1/61/121) -> SE_COUNT and GO; `place_domino` -> SE_ARM on a trick pad else SE_LAY; bump -> SE_BUMP; each second domino of a falling chain -> SE_CHAIN0..15 climbing the scale; trick cutscene start -> SE_TRICK; STAGE CLEAR -> SE_CLEAR; GAME OVER -> SE_FAIL.
- `CMakeLists.txt`: `se_bank` in EXE_ASSETS (incbin -> `se_bank_bin`), EXE 401,408 -> 771,936 B. Host: `ds/tests/domino2_host_assets.c` stand-in `se_bank_bin[SE_BANK_LEN]`, `ds/tests/host/psx/psx_host.h` counts SpuWrite bytes and SpuSetKey on/off, stub `SpuSetCommonMasterVolume`; `ds/tests/domino2_host_dump.c` section 16: bank uploaded at boot, 27 sequences, title confirm keys 1 voice, 2 menu moves key 2, sequence releases its voice and ends, laying keys voices, bot clears Stage 1 with sound on and keys > 20 voices (bump, chain notes, tricks, clear), SE_CLEAR playing on results, countdown ticks. `node ds/tests/test_domino2.js`: 188 pass, 0 fail.
- ROM rebuilt: `downloads/private_real_build/mr_domino_2.bin` 7,954,464 B md5 a9d07669cd065e2f05fe9d6f93a71577 (private, gitignored) + `.cue`, EXE 771,936 B, `_end` 0x80159d88. README.txt updated.
- Heard in pcsx_rearmed (emu_fe audio counter, output nondeterminism from the link timestamps aside): 0 nonzero audio samples with no pad input; START on the title -> 3,116 nonzero; front end (title, menu, select, number, speed, card) -> 9,348; front end + laying (CIRCLE 400 emulator frames) + pause -> 28,156. Shots at the run (DOM 88, looking normal) and the PAUSED panel. SOUND MIXING SE bar scales the effects; BGM and VOICE bars are still stored only.
- NOT VERIFIED: by ear on the RG DS Plus, XA music streams, saved ranking, BGM/VOICE channels.

## 2026-12-25 — Freebuff — Mr. Domino 2: stages 4-6 from the disc (Tripping in the Park, Fun Park Massive, No One Can Stop Mr. Domino)

- Continued the project's stated next step: the owner's disc has six stages and the build stopped at three. Added Stages 4-6 from the disc the same way as 2-3, so the flow is Stage 1 -> ... -> Stage 6 -> ALL STAGES CLEAR (total of all six). Official names from GameFAQs FAQ 4684; subtitles, blurbs and trick names are ours.
- Stage 4 TRIPPING IN THE PARK ("A SUNNY WALK ROUND THE PARK"): STAGE04/C04.TMD floor (283,488 B) + O04.TMD (165 props), S40..S44 + S4Y + PAL4; loop rounded rectangle (-2800,600)-(2800,3600) r700, T4_NS 500, T4_LEN 16000, heights 0..15 from the real floor; domino prop 6 (`dom_dy` +205), pad 123; gadgets SKATEBOARD 67 / PICNIC FLIP 74 / PARASOL SPIN 119 / TREE TOPPLE 0; 8 domino boxes; supply 150.
- Stage 5 FUN PARK MASSIVE ("THE RIDES AND THE WALKWAYS"): C05.TMD + O05.TMD (177 props), S50..S54 + S5Y + PAL5; loop = the park's middle walkway, 78 traced waypoints resampled to T5_NS 651, T5_LEN 20832, heights 450..750; domino prop 59, pad 40; gadgets CAROUSEL SPIN 14 / ROCKET RIDE 25 / BUMPER CAR 30 / BIG TOP 90; supply 160.
- Stage 6 NO ONE CAN STOP MR. DOMINO ("THE ROOFTOPS OF THE TOWN"): C06.TMD (231,944 B) + O06.TMD (159 props), S60..S63 (4 pages) + S6Y + PAL6; loop rounded rectangle (-2100,-2100)-(2100,2100) r350 on the rooftop level, flat T6_Y 1185, T6_NS 507, T6_LEN 16224; domino prop 41 (`dom_dy` -23), pad 11; gadgets TAXI HONK 49 / SCOOTER ROLL 29 / STREET SIGN 26 / BUILDING 112; supply 170; VRAM pages x 320..704, y256 at (320,256), character sheet at (832,0) tpage 13.
- `src/main.c`: `NSTAGE 6`, `GNAME[6][NGAD]`, `ST4/5/6_GAD/_TILE`, `stage_t.dom_dy` (domino drawn at `d->y + dom_dy`), three new `STAGES[]` entries with CD names `STG4\\FLR4.BIN` ... (the ISO9660 root holds 30 entries, stages 1-3 already use 23, so the files sit in disc folders STG4/ STG5/ STG6/ via `iso.xml` + `CMakeLists.txt` `CD_ASSETS`). `src/tracks.h` regenerated by `tools/make_track.py` (waypoints + height lists embedded); `tools/export_assets.py` exports floor4..6/props4..6/s4_*/s5_*/s6_*/pal4..6 and now clamps a culling radius above 32767 (C04 object 24, the flag pole cap at y=20000, r 40001).
- Bug found only on the console: `floorbuf[192*1024]` was too small for Stage 4's C04.TMD (283 KB) and Stage 6's C06.TMD (232 KB); in pcsx_rearmed `load_stage(3)` from the menu froze the menu and then died (PC 0x00c30101, "Unable to recompile block"). Raised to 288 KB (`_end` 0x801439a4, still ~700 KB for the stack). The host test missed it because its floor stand-ins are empty. Host stand-in blobs props4/5/6 also resized to 100 B per object (16640/17920/16000 B; 16384/17408 overflowed into the next blob at -O1, which was the earlier mystery segfault).
- Tests: `ds/tests/domino2_host_assets.c` + `ds/tests/domino2_host_dump.c` extended (CD table STG4/5/6, section 13 bot clears all six stages, checks props 165/177/159, supply 150/160/170, Stage 5 heights 440..760, Stage 6 py > 1000, cards, ALL STAGES CLEAR, grand == total). `node ds/tests/test_domino2.js`: 178 pass, 0 fail.
- ROM rebuilt: `downloads/private_real_build/mr_domino_2.bin` 7,850,976 B md5 20ef0df88e3b7191f93b3613f319636b (private, gitignored) + `.cue`; EXE 401,408 B. README.txt updated.
- Seen in pcsx_rearmed (temporary stage-start patch, reverted, final ROM rebuilt): Stage 4 card "TRIPPING IN THE PARK / STAGE 4 - A SUNNY WALK ROUND THE PARK", 3-2-1, run on the park paths laying dominoes (DOM 150 -> 137); Stage 5 card "FUN PARK MASSIVE", run on the walkway loop laying dominoes (DOM 160 -> 105; trees pass in front of the camera); Stage 6 card "NO ONE CAN STOP MR. DOMINO / STAGE 6 - THE ROOFTOPS OF THE TOWN", run on the rooftop ring (DOM 170 -> 159); final ROM boot -> title -> menu -> Stage 1 run (countdown 1, laying, OUT OF DOMINOES!).
- NOT VERIFIED: a full six-stage playthrough on the console / emulator (host bot only), Stage 4-6 trick cutscenes in the emulator, RG DS Plus, sound.

## 2026-12-25 — Freebuff — Mr. Domino 2: original's opening cinema, original menu/OPTION, back view, trick cutscenes

- Owner: "using the no one can stop Mr Domino ROM as an example of how the cutscene should look when I say cinematic how the menu you should function and what the options should be, how the Domino's face shouldn't be facing the player, how each square that causes a reaction from the Domino's fallen creates a little cutscene within the game caused by the Domino's".
- Studied the original disc in pcsx_rearmed first (`/tmp/orig_psx/mrdomino.chd`): boot is Acclaim/ARTDINK logos, memory-card notice, beige `NO ONE CAN STOP Mr. DOMINO!!!!!!/NOW LOADING!!` pop card with a wavy line, then the opening (rings of light, white flash, Dom rising in blue sky/mist, Dom on green hills at dusk, other heroes), then the title/menu. Menu: logo top, `START` (red) / `RESTART X0` (dim, cursor skips it while 0) / `OPTION` (blue), diamonds on both sides of the selected row. OPTION: `SCORE RANKING` (green) / `SOUND MIXING` (yellow) / `BUTTON ASSIGN` (orange) / `MEMORY CARD` (red), "O OK X EXIT". SCORE RANKING = `STAGE1 RANKING` list 1st DOMINO 5000, 2nd CHESS 4200, 3rd DICE 3600, 4th PAGE1 3000, 5th POKER 2600, 6th B. JACK 2200 pts, arrow, "SCROLL X EXIT". In play: the camera behind Dom shows his back (pips, no face), standing dominoes are plain backs to the player (pips along travel), and each trick switch firing cuts to a short camera shot of the stage's gadget with points.
- `games_source/mr_domino_2_psx/src/main.c`: new states `ST_INTRO`, `ST_SOUND`, `ST_MEMCARD`, `ST_CUT`; globals `restarts`, `intro_done`, `rank_top`, `sound_i/bgm/se/voice`, `cut_g/cut_t`; `CUT_LEN 110`.
  `intro_render()` 910 frames, in-engine, after the title once a boot, skippable: 0-149 beige card (`big_text_c(68,4,"MR. DOMINO 2!")`; 14 chars at scale 4 overflowed 320 px), 150-329 rings (`intro_ring`) + white flash, 330-499 Dom rising from the mist (`set_camera(0,247,-330,1024)`, `draw_hero(0,0,-170+u*180/n,0,640+u*240/n,0,0)`), 500-669 hills at dusk, 670-789 the four heroes with `CNAME` captions, 790-909 logo card + `GET READY!`.
  Menu rewritten (`menu_next`): START red / RESTART Xn dim while 0 (incremented on GAME OVER retry) / OPTION blue, diamonds both sides. OPTION: SCORE RANKING (`ST_RANKING`, `rank_t` rivals `{DOMINO 5000, CHESS 4200, DICE 3600, PAGE1 3000, POKER 2600, B. JACK 2200}` + `YOU` = best total, sorted, 3 rows, `rank_top` 0..4, UP/DOWN, any other key back), SOUND MIXING (`ST_SOUND`, BGM/SE/VOICE 0-10 LEFT/RIGHT, default 8, stored only - no sound code yet), BUTTON ASSIGN (`ST_HOWTO`, page 1 assign, page 2 HOW TO PLAY), MEMORY CARD (`ST_MEMCARD`, no card). `to_menu()` in the host bot skips `ST_INTRO`.
  Trick switches: `update_chain` sets `cut_g, cut_t=0, state=ST_CUT` instead of a text message; `ST_CUT` freezes the chain, counts `cut_t` and `gad[g].t`, ends at `CUT_LEN` or on X/START/CIRCLE after 10 frames -> `ST_CHAIN`. Camera: at the switch's gadget lane, `cs = gad[g].s + 40 - 480 + cut_t*2`, height ground+500, slight lateral drift. `draw_world` gadget hops (`SIN(ht*40)*230>>12`, ht = t<60?t:120-t) and spins (`t*130`) while `t < CUT_LEN`. Banner: trick name top left, `+500*tricks` top right, "THE FALLING DOMINOES SET OFF THE TRICK!" + "X OR START SKIP" bottom. HUD (lamps, gauge) stays on in `ST_CUT`.
  Facing: standing dominoes in `draw_world` now `set_object(d->x, d->y, d->z, (1024 - d->a) & 4095, d->tilt)` (pips forward along the line, plain back to the player). Dom's run yaw was tried flipped to `3072-a` and made him face the camera, so it is back to `want = (1024 - a) & 4095`; the original `rt_06100`/`mf_01350` shots and the new zoom both show his back (single oval on the head, back pips).
- Tests: `ds/tests/domino2_host_dump.c` extended: section 1 intro frames (card, rings, rise, hills, heroes, logo, skip -> menu), section 2 menu rows + every OPTION sub-screen (ranking scroll, sound left/right, BUTTON ASSIGN <-> HOW TO PLAY, memory card, back), section 9 GAME OVER -> START -> `restarts == 1` -> RESTART row selectable -> `ST_SELECT` and count reset, section 12 trick cutscene (starts on fire, X/START skip, time-out back to `ST_CHAIN`). `node ds/tests/test_domino2.js`: 144 pass, 0 fail.
- ROM rebuilt: `downloads/private_real_build/mr_domino_2.bin` 5,174,400 B md5 830f114b5d4a223e885c68f170b22c86 (private, gitignored) + `.cue`.
- Seen in pcsx_rearmed (HLE BIOS): card pop (`NO ONE CAN STOP / MR. DOMINO 2! / NOW LOADING!!`), rings, flash, Dom rising from the mist (full figure in frame), dusk hills, BRUCE/DAM?0 hero bands, logo card, menu (START red, RESTART X0 dim skipped by cursor, OPTION blue with diamonds), OPTION with the four coloured rows, SOUND MIXING bars, BUTTON ASSIGN/HOW TO PLAY pages, MEMORY CARD panel, STAGE 1 RANKING with rivals scrolling, run view with Dom's back to the camera, trick (`CHIP TOWER! 500`) cutscene close-up of the gadget hopping/spinning and skip, chain resume.
- NOT VERIFIED: SOUND MIXING values do nothing yet (no sound in this build), ranking has no saved scores yet (YOU = best of this session), RG DS Plus, the full trick clear in the emulator, the intro length against the original's 44 s opening (ours is about 30 s), frame pacing.

## 2026-12-25 — Freebuff — Mr. Domino 2: reworked to the original's rules (closed loop, lap bump, trick switches, floor tiles, stamina)

- Owner: "you need to take a look at the way no one can stop Mr Domino behaves differently the gameplay works differently than the game we made with the Domino run I want this game to be more like no one can stop Mr Domino than Domino run make sure that you fully understand how the game works."
- Studied the original first: manual PDF (romtail.net), GameFAQs FAQ 4684, the Japanese atwiki page, HG101, the speedrun.com guide, and the original disc booted in pcsx_rearmed and played into Stage 1 (HUD: trick-lamp circles, points, domino counter; coloured floor tiles; falling chains). Rules taken from it: Dom runs round a closed loop by himself; LEFT/RIGHT steers lanes, UP/DOWN speed; a held face button lays dominoes behind him from a limited stock (88 in Stage 1); no finish line and no timer; after a full lap he bumps the first standing domino (must be in its lane) and the line falls while he stands still; a gap stops the chain (no game over); standing dominoes stay for the next lap; a domino laid on a trick switch arms it and the falling line fires it (lamp lights, score bonus, dominoes back); all required tricks fired = stage clear; stamina drains while he runs and zero = GAME OVER; recover / reset / accel / decel floor tiles.
- `games_source/mr_domino_2_psx/src/main.c`: the Domino Run rules are gone (ST_FINALE, finish line, getting caught, gap fail, stopping fail, domino boxes with pickups). New: `dom_t` with absolute distance `us` (state 0 stand / 1 falling / 2 down), `tile_t` + `TK_RECOVER/RESET/ACCEL/DECEL` + `STn_TILE` (8 tiles per stage at the old box positions), `gad_t` trick switches with `armed/dom_i/fired/t`, `ST_CHAIN` state, `place_domino` (arms a switch when laid within 70 along / 130 to the side), `update_chain` (head advances every ~8 frames, points `10 + min(chain_len,60)` a domino, trick `+500 * chain_tricks`, `+TRICK_BONUS 70` dominoes back, gap at > 150 units stops the chain, fallen dominoes removed, standing ones stay, stage clear when `tricks == NGAD`, clear bonus `2000 - 10 * standing`), `update_run` (speed SLOW 12.5 / FAST 17.5 units a frame, +1 point per 4 fast frames / -1 per 16 slow frames, laying via `PS - last >= 60`, tiles, stamina `STAM_MAX 4800` draining 1 a frame with GAME OVER at 0, OUT OF DOMINOES dead end, lap bump `PS >= dom[0].us + L` with `|plat - dom[0].lat| <= 90`). Stage table: `supply0` 88 / 130 / 140.
- HUD: 4 trick lamps (dark open, amber armed, gold fired) and the domino power gauge under the score; PTS / DOM / STAGE as before. `draw_character` darkens the body (`rgb_ov`) as stamina drains. `draw_floor_tile()` draws the tiles as flat quads (recover white, reset yellow, accel flashing blue, decel flashing red). New CONTROLS pages and GAME OVER screen ("OUT OF STAMINA!" / "OUT OF DOMINOES!", START retry -> stage card, SELECT title).
- Tests: `ds/tests/domino2_host_dump.c` sections 5-15 rewritten: a `bot_pad()` player (lays the last 950 units before each open switch in its lane, takes a recover tile when stamina < 4000, keeps off reset tiles, steers into the first domino's lane to bump). Checks: run alone, steer, UP/DOWN, lay with SQUARE and stop on release, lap bump -> ST_CHAIN (frozen) -> ST_RUN with the line gone and points scored, gap stops the chain and the far line stays, stamina drain, recover tile, stamina zero -> GAME OVER -> START -> stage card retry, reset tile, accel/decel tiles, trick armed and fired (+500, dominoes back), full bot clear of stages 1, 2 and 3 (88 / 130 / 140 dominoes, tricks 4/4, ndom 0, ALL STAGES CLEAR, total kept, title), FAST clears in fewer frames than SLOW and scores more, pause. `node ds/tests/test_domino2.js`: 117 pass, 0 fail.
- ROM: 5,162,640 B md5 d06893c4ac4162544aa9d28dfdec2c85 in `downloads/private_real_build/`; EXE 374,784 B, `_end` 0x801258d4 (well under 0x80200000).
- Seen in pcsx_rearmed (HLE BIOS): splash, title, menu, select, number, speed, stage card, 3-2-1, Stage 1 run on the real casino floor laying with CIRCLE (DOM 88 down to 0), lap bump and the chain falling (gauge filling, PTS 473 -> 4935), trick switch armed (amber lamp) -> fired (gold lamp, DOM 0 -> 70, +500), chain end and the next line laying, OUT OF DOMINOES -> GAME OVER screen, START -> PHAT TONY'S CASINO card -> 3-2-1 -> fresh run with DOM 88.
- Not checked: the full trick clear on the emulator (no steering bot there; covered by the host test), stages 2/3 cards and clears in the emulator, the RG DS Plus, sound, balance of the chosen constants for a human player.
- Next: RG DS Plus play test and tuning of the stamina / spacing / trick bonus constants, hint-tile chain continuation from the original (not modelled: a gap stops the chain), original HUD art and rank titles, stages 4-6, sound.

## 2026-12-25 — Freebuff — Mr. Domino 2: Stage 3 from the disc, Stage 2 -> Stage 3, stage assets on the CD

- Owner: "Add Stage 3 from the disc to the real-asset Mr. Domino 2 build the same way as Stage 2, and make the game go from Stage 2 into Stage 3."
- Stage 3 = disc `STAGE03/`, "Grandpa's in the House" (official name from the original game's stage list). Card: "GRANDPA'S IN THE HOUSE / STAGE 3 - THE ROOMS, THE STAIRS AND GRANDPA", own blurb "RUN THROUGH THE ROOMS OF GRANDPA'S HOUSE, / REACH THE FINISH, THEN LET THE CHAIN GO.".
- `tools/export_assets.py` also exports `floor3.bin` (C03.TMD, 30 tiles), `props3.bin` (O03.TMD, 296 props), `s3_0..s3_4.bin` (B0300..B0304), `s3_y256.bin` (B0309), `pal3.bin` (PALET03.BIN).
- `tools/make_track.py` also writes `T3_*` + `T3_Y[764]`: rounded rect (-2450,-4300)..(1800,4250) r 700, start (-2450,-2991), length 24416 (763 samples); feet profile T3_Y (0 flat, 11550..12060 up the bottom stairs to the raised 200 room floor, 17060..17470 down the top stairs). Every sample lands on real floor.
- Stage 3 in `src/main.c`: STAGES[3] (VRAM as Stage 2: 5 pages at x 320..832, y256 page at (832,256), character sheet at (320,256) tpage 21, palette at (64,480)); O03 prop indices: domino 148, trick pad 252, gadgets 176 (chair), 177 (table), 249 (toy car), 79 (salt shaker) with names CHAIR TUMBLE, TABLE TOPPLE, TOY CAR CRASH, SALT SPILL; pads ST3_GAD, 8 boxes ST3_BOX; MAXOBJ 100 -> 320 (O03 has 296 objects); ground profile T3_Y.
- Flow: START on the Stage 2 STAGE CLEAR screen loads Stage 3 and opens its card; the Stage 3 results screen shows ALL STAGES CLEAR with FINAL and the TOTAL of three stages; START keeps the total for the ranking and returns to the title. The Stage 2 results screen now shows "NEXT  STAGE 3".
- RAM fix: with three stages incbin'd the EXE was 2,332,672 B and `_end` 0x8028FDB8, past the console's 2 MB, so the ROM hung right after boot on the HLE BIOS. The stage assets (floor tiles, props, texture pages, palettes: 25 files FLR1..3.BIN, PRP1..3.BIN, S10..S12/S1Y/PAL1, S20..S24/S2Y/PAL2, S30..S34/S3Y/PAL3) now live on the disc (`iso.xml`) and `load_stage(n)` reads them with `CdSearchFile`, `CdControl(CdlSetloc)`, `CdRead` and `CdReadSync` into three reused buffers (floorbuf 192 K, propsbuf 200 K, texbuf 64 K). EXE is 372,736 B, `_end` 0x80123d58. `CdSearchFile` does not set the drive location: without `CdlSetloc` the reads returned data from the wrong sectors and the emulator crashed when the run drew.
- Host stand-ins: `ds/tests/host/psx/psxcd.h` plus CD-ROM stand-ins in `psx_host.h`; `ds/tests/domino2_host_dump.c` maps the disc names to the stand-in blobs, so the host test loads every stage through the same code path.
- Tests: `ds/tests/domino2_host_assets.c` adds `floor3_bin`, `props3_bin` (296 objects), `s3_0..4_bin`, `s3_y256_bin`, `pal3_bin`; section 13 of `ds/tests/domino2_host_dump.c` now also plays Stage 2 -> START -> Stage 3 card (name, own blurb, longer course, 296 props), countdown, run, full lap (raised floor reached, 380+ dominoes, all flat, tricks >= 1), ALL STAGES CLEAR, START -> title (`grand == t2`, `total == 0`). `node ds/tests/test_domino2.js` 97 pass, 0 fail.
- Rebuilt the private disc: `downloads/private_real_build/mr_domino_2.bin` 5,160,288 B md5 05a85dbc0bb012d591c55114801e7a14 + `.cue` (README.txt updated).
- Seen in pcsx_rearmed through emurun (320x240 shots): title, Stage 1 run -> STAGE CLEAR (NEXT STAGE 2) -> START -> SNACK AND CANDY SHOP card -> run -> STAGE CLEAR (PLACE 1ST, TRICKS 4/4, FINAL 10460, NEXT STAGE 3) -> START -> GRANDPA'S IN THE HOUSE card (own text, green mat) -> 3-2-1 -> Stage 3 run on the real house floor (purple carpet, checker rooms, real props), +40 DOMINOES, tricks CHAIR TUMBLE, TABLE TOPPLE, TOY CAR CRASH +500, SALT SPILL +500 -> ALL STAGES CLEAR (PLACE 1ST, TRICKS 4/4, FINAL 10830, TOTAL 25600) -> START -> title (BEST 10830).
- NOT VERIFIED: the RG DS Plus, sound, real CD drive speed and load time, the Stage 3 route and trick placement against the original game.

## 2026-12-25 — Freebuff — Mr. Domino 2: Stage 2 from the disc, Stage 1 -> Stage 2

- Owner: "Add the next stage from the disc to the real-asset Mr. Domino 2 build, using its models, floor and textures like Stage 1, and make the game go from the end of Stage 1 into Stage 2."
- Stage 2 of the original disc (`STAGE02/`) is the snack and candy shop (no official English name found in the disc strings; the card title "SNACK AND CANDY SHOP" is our own choice).
- `tools/make_track.py` now writes two courses into `src/tracks.h`: `T1_*` (Stage 1, unchanged) and `T2_*` for Stage 2: a rounded-rectangle loop `(-2380,-3260)..(2480,3380)`, r 520, start on the left aisle at (-2380,-2586) heading +z, length 22112 (691 samples of 32). The Stage 2 course climbs: `T2_Y[i]` is a feet-height profile from the real floor tiles (0 flat aisle, ramps 0->300, 300->600, 600->900, 900->1200, top shelf at 1200/1050, drop back to 0 at the top-left corner). The raw 50-unit height grid could not be used: it picks up the tall shelf boxes (1400-1600) and the Stage 2 floor has no flat grid.
- `tools/export_assets.py` also exports `floor2.bin` (STAGE02/C02.TMD, 57 tiles), `props2.bin` (STAGE02/O02.TMD, 96 props), `s2_0..s2_4.bin` (B0200..B0204), `s2_y256.bin` (B0209), `pal2.bin` (PALET02.BIN, 704x32 at (64,480)) into the gitignored `build_assets_local/`. `CMakeLists.txt` adds those incbins.
- `src/main.c`: new stage table `STAGES[2]` (card text, course arrays, floor/props blobs, texture pages, palette, character-sheet VRAM place and tpage, trick pads, boxes, prop indices, trick names) + `load_stage(n)`; `track_at/track_pos/FINISH_S` use the current stage; new `ground_y(s, lat)` and `track_y(s)` (Stage 1 keeps the height grid `floor_y(x,z)`, Stage 2 reads `T2_Y`); `reset_level`, `place_domino`, `update_run`, `draw_world`, the camera and the HUD all use them. VRAM: Stage 1 as before (3 pages at 320/448/576, y256 page at 320, character sheet at (832,0), tpage 13); Stage 2 loads 5 pages at 320..832, the y256 page at (832,256) (tpages 29/30), palette at (64,480), and moves the character sheet to (320,256) (tpage 21). The character and domino CLUTs stay at (832,480/481) in both stages.
- Stage 2 entities use Stage 2's own prop file O02.TMD: domino = prop 13, trick pad = prop 87, gadgets = props 39, 31, 59, 81 with their own names (LOLLIPOP SPIN, CANDY DROP, JELLY BEAN, GUMBALL); gadget props stand 120 to the side (Stage 1: 220). Stage 1 gets an 8th domino box `{14800,0}` (NBOX 8 for both stages).
- Flow: START on the Stage 1 STAGE CLEAR screen adds the score to `total`, loads Stage 2 and opens the Stage 2 card ("SNACK AND CANDY SHOP / STAGE 2 - GIANT SNACK BOXES AND CANDY JARS"); the card, 3-2-1, run and results are the same as Stage 1. The Stage 2 results screen shows "ALL STAGES CLEAR!", FINAL and TOTAL, and START stores the total for the ranking and returns to the title. The Stage 1 results screen now shows "NEXT  STAGE 2". Menu START resets the total and reloads Stage 1.
- Tests: `ds/tests/domino2_host_assets.c` adds stand-in blobs for `floor2_bin`, `props2_bin` (96 objects), `s2_0..4_bin`, `s2_y256_bin`, `pal2_bin`; `ds/tests/domino2_host_dump.c` adds section 13 (Stage 1 results -> START -> Stage 2 card, running total, countdown, run, full lap with `py` reaching the top shelf, every domino down, ALL STAGES CLEAR total, START -> title with `grand` kept). `node ds/tests/test_domino2.js` 83 pass, 0 fail. The old "START on the results returns to the title" check is now "opens the stage 2 card".
- Rebuilt the private disc: `downloads/private_real_build/mr_domino_2.bin` 4,238,304 B md5 bd19934207c0f65065483df75069775a + `.cue` (README.txt updated).
- Seen in pcsx_rearmed through emurun (320x240 shots): Stage 1 card, Stage 1 run, STAGE CLEAR with NEXT STAGE 2, START -> SNACK AND CANDY SHOP card (green mat, own text), countdown, Stage 2 run on the real snack shop floor with its textures (checker aisle, shelves, snack boxes, "HOT JALAPENOS" box, white domino trail and domino runner with face), trick messages (CANDY DROP, JELLY BEAN, GUMBALL), ALL STAGES CLEAR (FINAL 10460, TOTAL 14870), PRESS START. Stage 1 re-shot: card and run unchanged.
- NOT VERIFIED: RG DS Plus, sound (no audio in this build), hardware speed; how closely the Stage 2 course matches the original's route (the course is our own rounded-rect loop traced over the floor tiles; the original's own path was not played side by side); the visuals of Stage 2 near walls (the camera passes close to the shop shelves, so some prims near it are not drawn and backgrounds show through, as in Stage 1); stages 3-6 are still to do.

## 2026-12-25 — Freebuff — Mr. Domino 2: real-asset remake build (real characters, original-style front end)

- Owner: "I want the real characters and stylistically it needs to be like the actual No One Can Stop Mr. Domino game, the purpose is to make it feel like a remake or a continuation, a sequel".
- Extracted the owner's original disc with chdman (data track + audio) to `/tmp/orig_disc`, exported its assets with `games_source/mr_domino_2_psx/tools/export_assets.py` into the gitignored `build_assets_local/` (floor, props, 5 characters, 5 DMN animation files, Stage 1 textures, heights, palette, character page). Disc and exported assets stay out of git.
- `games_source/mr_domino_2_psx/src/main.c` (the real-asset engine) rebuilt into a remake-style game: NOTAREAL splash first (studio rule), then title -> menu (START / RESTART X0 (dim) / OPTION) -> OPTION (MEMORY CARD: NO CARD, SCORE RANKING, CONTROLS in 2 pages, EXIT) -> SELECT CHARACTER (the real 3D character mesh, front view on the mat, five characters with their own meshes and DMN animation files) -> SELECT NUMBER (real mesh back view with a white patch, divider and a 0-9 pip overlay; CDEF defaults 2/5, 5/2, 6/6, 1/1, 9/9) -> SELECT SPEED (SLOW/FAST) -> PHAT TONY'S CASINO stage card -> 3-2-1 -> run on the real Stage 1 casino floor with real dominoes, 4 trick pads + gadget props and 7 domino boxes -> STAGE CLEAR / fail cards. All text now uses the original-style block font, zigzag mat and title logo from the Domino Run front end (ported `GFONT`, `big_text`, `mat_bg`, `front_logo`, arrow/diamond, `ui_tile/ui_flush`, `bg_tile/bg_flush`).
- Controls in the run: any face button lays dominoes behind him (as in the original), LEFT/RIGHT steer, UP/DOWN speed, no dash; START pauses (START resume, SELECT title).
- Engine fixes found on the way: `glyph_index()` must return -1 for a space (`strchr` matched the table's NUL and drew garbage glyphs); `MAXUI` 1600 cut off text lines mid-screen (title needs 1718 tiles, so 3600); the `'` glyph was added to `GFONT` for "PHAT TONY'S CASINO"; `draw_character()` is shared by the world and select scenes and keeps the rest pose when a character's animation file has no clips (DAM?0's `anim_4.bin` is empty); `room()` helper added for the tile queue; select camera distance 440 / height 295 so the real character fits between the heading and the name (feet at y~176). Results' "DOMINOES LEFT BEHIND" is now the number of laid dominoes still standing, not the unused supply.
- `games_source/mr_domino_2_psx/CMakeLists.txt`: builds `../../psx/notareal_psx.c`, adds the `splash` incbin. `tools/export_assets.py` now also writes `splash.bin` (runs the Domino Run `make_assets.py`; needs Pillow).
- Tests: rewrote `ds/tests/domino2_host_dump.c` for the new flow; `node ds/tests/test_domino2.js` 69 pass, 0 fail (boot, title, menu, OPTION rows, ranking, how-to pages, 5 characters/meshes/anims, number pips with defaults and wrap, speed, stage card, slow lap laying with SQUARE, fast lap with CIRCLE, pause/resume/quit, each fail reason, trick pad, results).
- Built the private real-asset disc with PSn00bSDK 0.24: `downloads/private_real_build/mr_domino_2.bin` 3,419,808 B md5 e0f4f99080c24e5a01994a62a1a99fe4 + `.cue` (gitignored: it carries the original's models, textures and animation, so it cannot be in the repo or the public pack).
- Seen in pcsx_rearmed (boot through emurun, 320x240 shots): NOTAREAL splash, title (logo, badge, PRESS ANY BUTTON!), menu, OPTION, SCORE RANKING, CONTROLS page 1 and 2, SELECT CHARACTER for all five characters (real models), SELECT NUMBER 2/5 then 3/7 with the pip overlay, SELECT SPEED SLOW/FAST, stage card, 3-2-1, run on the casino floor with real dominoes and messages, STAGE CLEAR (PLACE 5TH, TRICKS 0/4, DOMINOES LEFT BEHIND 0, FINAL 4410). Fail card not re-shot in this build (same code path as before).
- NOT VERIFIED: RG DS Plus, sound (this build has no audio yet), a multi-stage campaign (only Stage 1 exists), game speed on real hardware (the emulator run advances the run slower than 60 Hz logic would).
- Rule breakdown: the run still uses the 9 December slice rules (finish line then the chain topples; a gap fails the run). The Domino Run original-style rules (D-pad speed, any-face lay) are only partly ported here (any-face lay, UP/DOWN speed in-run). Other stages, real gadgets, sound and intro/cutscenes are still to do.

## 2026-12-25 — Freebuff — Mr. Domino 2: front end rebuilt to match the original game

- Owner, after playing the 24 December ROM on the RG DS Plus: no intro, no menu like the original, no options for different dominoes.
- Looked at the owner's link: the Drive `.cue` points at two `.bin` tracks that are not in the link (only a 227-byte `.cue` downloaded). The original disc was taken from archive.org (`psx_mrdomino`, CHD md5 0f72e221918ffb1e71e7adeb8e313d19, `/tmp/orig_psx/`, not in the repo) for viewing only. This machine now runs PSX discs: `python3 ds/tools/emusetup.py --platform psx` (pcsx_rearmed, HLE BIOS), `ds/tools/emurun.py`.
- Booted the 24 December ROM here and found real bugs: `text_xy` sent leading `\n` into the shared FntPrint buffer so menu rows cascaded off screen (only the title was visible); every 2D TILE went into one LIFO bucket so the logo border and panels covered earlier tiles; `splash.raw` was all zeros because the asset tool ran without Pillow; in front of the 25-degree camera the domino sat off the top of the screen; face quads were culled and lower back dots were hidden behind the body quad.
- Studied the original in pcsx_rearmed (`/tmp/domshots/`): title `PRESS ANY BUTTON!` -> any button -> menu `START / RESTART X0 / OPTION` -> START -> intro FMV (plays once) -> `SELECT CHARACTER` (OK/Circle/X/Square, triangle exit) -> `SELECT NUMBER` (UP/DOWN half, LEFT/RIGHT 0-9, wraps, Mr. Domino 2/5) -> `SELECT SPEED` (SLOW/FAST) -> load.
- Rewrote the front end in `games_source/domino_run_psx/src/main.c`: block-letter 5x7 font with outline, `mat_bg` zigzag mat, `front_logo` with badge, title/menu/OPTION/RANKING/CONTROLS/SELECT CHARACTER/SELECT NUMBER/SELECT SPEED screens, `ui_tile`/`ui_flush` and `bg_tile`/`bg_flush` queues, per-frame `txt_row` in `text_xy`, white Mr. Domino with face and chosen back dots (`CDEF`, `dot_top`, `dot_bot`, `dot_sel`, `intro_seen`), intro plays once and OPENING PLAY/SKIP. `psx/notareal_psx.c`: splash 100 frames, START/X/SELECT skips after frame 10. Rebuilt `build_assets` with Pillow (splash no longer blank).
- Rebuilt the disc with PSn00bSDK 0.24: `ds/artifacts/mr_domino_2/mr_domino_2.bin` 2,744,784 B, md5 496ff9d0070e79a0f538e3165f6c223f, `.cue` updated. Rebuilt `downloads/Notareal_ROMs_all_updated_2026-12-24.zip` (9,717,090 B, md5 ff772c03595fe899c914c2a7d0852b33): new PSX bin/cue, README.txt updated, every other entry the same as before.
- Seen in pcsx_rearmed (320x240 shots in `/tmp/domshots/q3_*`, `opt_*`, `o2_*`, `o3_*`, `o4_*`, `o56_*`): NOTAREAL splash, title, menu (DOWN/UP toggle START and OPTION), OPTION with every row, SCORE RANKING, CONTROLS, toggles (sound, OPENING), intro shots and START skip, second START skipping the intro, SELECT CHARACTER (Mr. Domino, Miss Domino, Pierre, DAM?), SELECT NUMBER (top 6 bottom 2 -> 4, wrap past 0, half select, arrows move, Miss defaults 5/2), SELECT SPEED, stage card `CHARACTER - MISS DOMINO / NUMBER - 6 AND 4 / SPEED - FAST`, countdown, run with the white dotted Dom, pause (START resume), TRIANGLE back (X in emurun), pause SELECT to title.
- Tests: `node ds/tests/test_mrdom2_run.js` 101 pass, 0 fail (98 harness checks; bot clears all 7 stages, 0 fails, 24,809 frames, grand 188,930); `node ds/tests/test_domino2.js` 48 pass.
- Emulator button names in pcsx_rearmed via emurun: A = CIRCLE, B = CROSS, X = TRIANGLE (Y assumed SQUARE).
- NOT VERIFIED: the RG DS Plus, sound by ear, a complete stage to the ending on the console core, OPTION's MEMORY CARD (shows NO CARD: no save yet). RESTART X0 is dim and not selectable (no saved game yet).

## 2026-12-25 — Freebuff — 24 December ROM pack updated with Mr. Domino 2 (PSX)

- Owner: "update the december 24 zip with these". Checked every ROM in the repo for a newer file: only `ds/artifacts/mr_domino_2/mr_domino_2.bin` + `.cue` (2,751,840 B, md5 3bda91cce33a70d2d4e1d700c8d5d578) changed after the pack was built on 24 December. All DS/N64/SFC/GB/GBC/GBA/NES ROMs in the pack still match their sources.
- Rebuilt `downloads/Notareal_ROMs_all_updated_2026-12-24.zip` (9,690,326 B, md5 d9f78aec29b9d8817fa66d432d891960, 42 entries, 31 ROM files): `roms/PSX/domino_run.bin` + `domino_run.cue` are replaced by `roms/PSX/mr_domino_2.bin` + `mr_domino_2.cue` (No One Can Stop Mr. Domino 2 with the original-style rules, title, menu and intro). Every other entry is the old zip entry byte for byte with the same timestamps. `README.txt` in the pack and `downloads/README.md` now list the PSX game and say it was built but not booted.
- Checks: `unzip -tq` clean; zip extracted and compared with the old zip (`diff -rq`: only README.txt and the two PSX files differ); `mr_domino_2.bin`/`.cue` in the zip match `ds/artifacts/mr_domino_2/` byte for byte (md5 3bda91cce33a70d2d4e1d700c8d5d578).
- NOT VERIFIED: the PSX ROM was not booted (no PSX BIOS or emulator here); screens, intro timing and sound were not seen or heard. No ROM was played.

## 2026-12-25 — Freebuff — Mr. Domino 2: title, menu, cinematic intro

- Owner: needs a cinematic intro, a title screen and a menu like the real game, the fan sequel based on the original in every way but with our new levels.
- `games_source/domino_run_psx/src/main.c`: added states ST_MENU, ST_INTRO, ST_OPTIONS, ST_HOWTO. Boot keeps the NOTAREAL splash then the title screen: drawn domino logo (`logo_tile`), attract scene of 18 standing dominoes (`title_setup`), `PRESS START`, 7 stages / 5 characters. START opens the main menu (NEW GAME, OPENING, OPTIONS, HOW TO PLAY). OPTIONS: default speed, SOUND ON/OFF (`sound_on` gates `voice`), OPENING PLAY/SKIP. HOW TO PLAY: controls, lap bump, gaps, trick switches, tiles, stamina. Cinematic intro (26 s, 1560 frames, six shots): table domino, line race through Quick Mart, seven new stage cards, five character hero shots with tags, giant 34-domino chain, logo sting; letterbox bars, captions, START/X/SELECT skips; starts only after the title, from NEW GAME (then character select) or OPENING (then title), and can be skipped by setting OPENING to SKIP in OPTIONS. Restyled character select (facing camera, tag, SQUARE back), speed select cards, stage card, pause, and the ending card with per-character ending tags and credits. Added `rect`, `text_xy`, `text_c` 2D helpers; `draw_dom` faces the camera on select.
- Tests: extended `ds/tests/mrdom2_host_dump.c` (title, blink, menu, options toggles, how-to-play, every intro shot, skip, OPENING, SKIP, select/speed back buttons, new ending text); `node ds/tests/test_mrdom2_run.js` → 90 pass, 0 fail (87 harness checks; bot clears 7 stages, 0 fails, 24747 frames, grand 188930); `node ds/tests/test_domino2.js` → 48 pass. Rebuilt PSX disc with PSn00bSDK 0.24: `ds/artifacts/mr_domino_2/mr_domino_2.bin` 2,751,840 B, md5 3bda91cce33a70d2d4e1d700c8d5d578. README, SOURCE.md and plan updated.
- NOT VERIFIED: ROM not booted (no PSX BIOS or emulator here); layout, timing and sound of the intro and new screens were not seen or heard on hardware or emulator. The intro is in-engine flat-shaded drawing, not STR video, and uses no owner-disc assets. Not done: memory card save, owner-disc characters/art/music, per-theme gadget models, different track shapes. The 24 December ROM zip is unchanged; the new ROM is in `ds/artifacts/mr_domino_2/`.

## 2026-12-25 — Freebuff — Mr. Domino 2: original-style rules

- Owner: make the new ROM function more like the original game, and linked the original disc `.cue` (a two-track PSX disc image cue; only the small cue file is shared, not the track bins).
- Reworked `games_source/domino_run_psx/src/main.c` to the original's loop (from the plan section 2 and the game manual): D-pad UP/DOWN changes speed during a run (the SLOW/FAST screen sets the starting speed); all four face buttons lay dominoes while held; jump and dash are removed. Dom runs laps on unwrapped track distance; returning to the first standing domino bumps it and starts the chain while he stands still (new `ST_CHAIN` state). A gap stops the chain without a game over; fallen dominoes are cleared and standing ones past the gap stay. Five trick switches per stage: a domino on the pad arms it, the chain fires the gadget, and the stage clears only after all five fire. Stamina (3600 frames) drains while running and darkens Dom's colours in `draw_dom`; two recover tiles refill it; zero stamina is GAME OVER (OUT OF STAMINA!) with START retry. A reset tile wipes standing dominoes and re-arms unfired tricks. 88 dominoes per stage with four boxes of +60. HUD gained stamina bar, trick icons (`#` fired, `*` armed, `.` open), lap and chain count; results/fail screens match the new rules.
- Tests: rewrote `ds/tests/mrdom2_host_dump.c`; `node ds/tests/test_mrdom2_run.js` → 63 pass, 0 fail (bot clears all 7 stages with 0 fails in 24,686 frames, grand 188,930; 61 harness checks). `node ds/tests/test_domino2.js` still 48 pass. Rebuilt the PSX disc with PSn00bSDK 0.24: `ds/artifacts/mr_domino_2/mr_domino_2.bin` 2,723,616 B, md5 cd0383abd72aebd60f5794a704a2a93c. README and plan updated.
- NOT VERIFIED: ROM not booted (no PSX BIOS or emulator here), not seen or heard on the RG DS Plus. Not done: original assets/look, per-theme gadget visuals, different loop shapes per stage, acceleration/deceleration tiles, hint tiles, original obstacle characters, save, movies. The 24 December ROM zip is unchanged; the new ROM is in `ds/artifacts/mr_domino_2/`.

## 2026-12-24 — Freebuff — No One Can Stop Mr. Domino 2 on the Domino Run base

- Owner: implement the Mr. Domino 2 plans in Domino Run, use Domino Run as the base for the new ROM, help recreate No One Can Stop Mr. Domino 2.
- `games_source/domino_run_psx` (the Domino Run engine, no owner-disc assets) now builds **No One Can Stop Mr. Domino 2**: title, five characters (MR. DOMINO, MISS DOMINO, BRUCE, PIERRE, DAM?), SLOW/FAST speed, seven stages with stage cards and themes (QUICK MART plus plan proposals TOY STORE, DINER KITCHEN, VIDEO ARCADE, BEACH BOARDWALK, TRAIN STATION, DOMINO FACTORY), 88 dominoes at the start with four crates of +60, pause/resume/quit, fail and retry, results with PLACE / TRICKS / DOMINOES LEFT BEHIND / NUMBERS LEFT / SCORE / RANK, and an ending screen with the final score. Stage palettes, fixtures, gadget names and music transpose are per-stage data in `src/main.c`; `main` is split into `game_init`/`game_frame`; the test bot runs the whole campaign under `-DNR_AUTOTEST`. `CMakeLists.txt`/`iso.xml`/`system.cnf` now build `mrdom2.exe` into `mr_domino_2.bin` + `.cue`; the CMake KIT path was fixed to the top-level `psx/` folder that holds `notareal_psx.c`.
- Built the disc here with PSn00bSDK 0.24 (Linux release zip + its toolchain, CMake and Ninja installed under `/tmp/psx`): `ds/artifacts/mr_domino_2/mr_domino_2.bin` 2,718,912 B, md5 e96133de9f3df6e68f51639b29247717, `.cue` beside it. `games_source/domino_run_psx/README.md`, `games_source/INDEX.md`, `docs/MR_DOMINO_2_PLAN.md` and `docs/OLD_ROM_UPGRADES.md` updated.
- Tests: new `node ds/tests/test_mrdom2_run.js` (39 checks, 0 failed; `ds/tests/mrdom2_host_dump.c` plays title, characters, speed, stage card, 88 supply, pause, stopped chain/retry, stage palette, and the bot clears all seven stages to the ending in 16,142 frames, grand 88,340); existing `node ds/tests/test_domino2.js` still 48 pass / 0 fail after the shared host header changes. Host headers gained psxspu/hwregs_c/notareal_psx stand-ins and TILE/POLY_G4/SPU stubs.
- NOT VERIFIED: the PSX ROM was not booted (no PSX BIOS or emulator here) and nothing was seen or heard on the RG DS Plus. Not done this pass: original 1998 look/assets, per-theme gadget models, different track shapes per stage, memory-card save, STR movies, art/map tools. The 24 December ROM zip was not changed; the new ROM is in `ds/artifacts/mr_domino_2/`.

## 2026-12-24 — Freebuff — updated ROM pack: `downloads/Notareal_ROMs_all_updated_2026-12-24.zip`

- Owner asked for an updated zip file of all the ROMs we have been working on. Built `downloads/Notareal_ROMs_all_updated_2026-12-24.zip` (9,701,934 B, md5 a20af258386497fbc18e1ee97b00ed37) from the 15 December pack contents with the four DS ROMs that changed since: `Legend of Stevie.nds` from `ds/engine/stevie3d/nr_stevie3d.nds` (WP-7.164, 516,208 B, md5 12ccae4b5ba409906a68fddb052a337b), `Friendship Bracelets.nds` from `ds/artifacts/friendship_bracelets/friendship_bracelets.nds` (FB-1..FB-11, 510,852 B, md5 2d01c67dbf01cc32b07bc8db01158fc5), `Memphis Sigil.nds` from `ds/artifacts/memphis_sigil/memphis_sigil.nds` (MS-3..MS-5, 348,784 B, md5 60d8b5aaa8670878aec1d2edf3dfbb4c) and the new `Memphis Sigil - The Hollow.nds` from `ds/artifacts/memphis_sigil/hollow_world.nds` (MS-1..MS-6, 1,827,204 B, md5 e973dcf2b9645f3a7cd9cd83c663ebdd). Pack layout `ROMs_2026-12-24/roms/<console>` plus `README.txt` (31 ROMs: NDS 10, N64 6, SFC 4, GBA 2, GBC 2, GB 2, PSX 4, NES 1). Follow-up the same day: the owner asked about the ICW and Tony Soprano updates. Checked that the 15 December pack file had been refreshed on 22 December, so the 24 December pack already carries ICW WP-7.161/WP-7.162 (md5 95585abad90d73d062dbd5afab7b0faf), Tony Soprano DS WP-7.159/WP-7.160/WP-7.163 (md5 b6eebbf5c9099393fa3216137973d1f7) and Tony Soprano N64 WP-7.160 (md5 42ffb07a1f3ae09b90afdf8803440221), all identical to the current source ROMs; git log shows no ICW or Tony commit after 2026-12-22. Reworded the pack README.txt and downloads/README.md so it no longer reads as if those ROMs were the 15 December builds; zip rebuilt (9,700,053 B, md5 83c708d1d6f75ac779626f4eaae5424f, 31 ROMs + README unchanged). unzip -tq clean; extracted files compared with the previous zip (only README.txt differs).
- Checks: `unzip -t` clean; extracted pack compared with the source ROMs (4/4 identical) and with the 15 December pack (`diff -rq`: only those 4 files differ); `downloads/README.md` updated. Nothing was played; the handheld and emulators were not used.
- NOT VERIFIED: RG DS Plus, DraStic, sound, real-pad play; the 23 December NOTAREAL-logo rule is still open (WP-7.165).
- Follow-up: the owner will test the pack on the RG DS Plus and asked for a list of ROMs in the pack not worked on in the past few weeks, to start making them feel like real games. Listed the 15 games / 17 files last changed on or before 8 December (before 10 December cutoff), the four changed 11-12 December, and the ten changed in the last ten days in `docs/OLD_ROM_UPGRADES.md`. Dates come from `git log -1` on each ROM or its source path; files with no tracked ROM were dated by the `games_source` import commit. Doc only; no ROM changed.

## 2026-12-23 — Freebuff — rule change: every game opens on the NOTAREAL logo

- Owner: "for future reference every game made is to have the Notareal logo at start." This replaces the 2026-12-11 no-boot-film rule.
- Changed `AGENTS.md`: the boot rule is now **Every game opens on the NOTAREAL logo** — the logo shows at the start (short, about one to two seconds), A/START/touch can skip it, other intros stay after the title and skippable, and the frame 120 check shot is still the title or the game.
- Docs: `docs/LEGEND_OF_STEVIE_BOTW2.md`, `docs/LEGEND_OF_STEVIE.md` and `docs/STATUS.md` state the new rule and that the current Legend of Stevie ROM has no logo screen yet (it goes straight to the painted title; WP-7.137 replaced the old logo splash with the painted title). WP-7.165 added to `docs/plan/tasks.json` (todo) and `docs/MASTER_PLAN.md` to add the logo to games that lack it; `node tools/gen_taskboard.js` refreshed `docs/TASKBOARD.md`. No game code changed, no ROM rebuilt or run.
- NOT VERIFIED: nothing to run; rule and docs only.

## 2026-12-23 — Freebuff — WP-7.164: Legend of Stevie DS look hardware, low-poly hero model and L+R polygon/vertex counter overlay

- Owner: pasted Claude's five suggestions for Legend of Stevie (repo size, DS look hardware, ROM data blocks, device testing counter, code/docs cleanup) and corrected the handoff: the ROM does **not** open on a NOTAREAL logo (the no-boot-film rule was in force that day; the owner changed the rule the same day, see the entry above).
- Done (WP-7.164): `ds/engine/stevie3d/source/main.c` — `look_set_toon()` builds a 32-entry `toon_tab` (bands 17/25/31 scaled by the preset ambient) and uploads it with `glSetToonTable`, sets two hardware lights `glLight(0..1)`, eight outline colours (dark ink 0-7, warm player ink 1 for `POLY_ID 9`, violet boss ink 2 for `POLY_ID 20`) and the hardware fog colour plus reversed density table (`glFogShift(4); glFogOffset(50);`); `shade()` is now a plain face factor (ambient lives in the toon table). New low-poly character models (`m_vert/m_tri/m_prism/m_seg`, `draw_person`): head, torso, limbs, boots, hair/ponytail, shield, paraglider and Old Man Steve's robe/staff (~300 tris for Ash), with 32x32 face cards `tex_face_ash/stevie/steve.bin` and a 64x64 colour swatch atlas `tex_actor.bin` (DS toon multiplies band x texel colour). OAM overlay (`overlay_init/overlay_draw`, 96 font tiles in `SPRITE_GFX`) shows `P#### V#### F##` at top-left, toggled by a rising-edge L+R chord in `step()`; `videoSetMode(MODE_0_3D | DISPLAY_SPR_ACTIVE)`, `vramSetBankE(VRAM_E_MAIN_SPRITE)`, `GL_OUTLINE | GL_FOG` enabled. `gen_assets.py` adds `tex_face()` and `tex_actor()`.
- Docs: `docs/LEGEND_OF_STEVIE_BOTW2.md` is now the single source of truth for Handoff 02 status (new WP-7.164 section, updated open table, boot-rule note); `docs/LEGEND_OF_STEVIE_BOTW.md` carries a status note that it is the Handoff 01 research archive; `docs/STATUS.md` points at both; `docs/LEGEND_OF_STEVIE.md` has a WP-7.164 section. Old session-log entries moved to `docs/SESSION_LOG_ARCHIVE.md`; `docs/plan/tasks.json` + `docs/MASTER_PLAN.md` + `docs/TASKBOARD.md` record WP-7.164 (done).
- Build: BlocksDS in `/tmp/bd/wonderful`; `ds/engine/stevie3d/nr_stevie3d.nds` 516,208 B (was 491,632 B at HEAD).
- Seen in headless DeSmuME (py-desmume 0.0.9 + libs in `/tmp/deblibs`): title shows top 3D plateau + painted title (no logo film); in play the hero has a green tunic, brown hair, skin face with eyes, boots and warm outline; terrain banding, tree outlines and fog haze on the far ridge; holding L+R shows `P1493 V5452 F15` at the top-left of the top screen (poly/vert under 2048/6144). Shots `shots/stevie3d_wp164_overlay.png`, `shots/stevie3d_wp164_hero.png` and refreshed `shots/gfx_*.png`.
- Checks: `ds/engine/stevie3d/gfx_check.py` — all graphics checks pass (23/23) on the rebuilt ROM. The first run failed "spawn terrain uses the pre-rendered grass tile" and "Hollow King model draws its gold crown" because toon bands replaced those batches' baked colours; removed `POLY_TOON_HIGHLIGHT` from terrain (id 1), trees (id 2), Hollow (id 20) and ghost (id 6) and kept it on the lit hero models and props. Baseline HEAD `main.c` rebuilt and `gfx_check.py` passed, so the failures came from the toon change, not old code. `test_master_plan.js` passes.
- Fixes recorded in `ds/kit/nrknowledge.js`: `stevie3d-toon-colour`, `stevie3d-hw-fog`, `stevie3d-overlay-chord`.
- Not done from Claude's suggestions (need owner decisions or are large refactors): item 1 repo size (moving release zips to GitHub Releases, CI-built bundles, moving 42 root images, deleting tracked binaries, history rewrite/force-push — destructive, not done); item 3 ROM data blocks for story/chemistry/camps/regions; item 5 splitting `main.c`; 2D sky/mountain layers; full enemy/boss models; anti-aliasing (libnds: `GL_ANTIALIAS` conflicts with edge marking and costs fill rate).
- NOT VERIFIED: RG DS Plus, DraStic, real hardware, sound, real-pad play, FPS on hardware (the overlay F## is emulator speed), overlay on the title/menu screens.

## 2026-12-22 - Freebuff - FB-11: Friendship Bracelets DS visual effects pass (toon shading, ink outlines, shadow volumes, fog, env map, dual-screen 3D panorama, capture motion blur, 2D/3D sandwich, per-scanline warp)

- Owner: "I want this to be the most visually impressive of all the games in the dev kit so I want you to implement these features and make pre-rendered graphics for everything you can."
- Done (new files): `ds/engine/friendship/tools/gen_fx_art.py` generates the pre-rendered data `fx_sky.bin` (512x256 8bpp sky panorama: gradient, clouds, sun, hill/skyline silhouettes), `fx_pal.bin` (256 colours), `fx_shim.bin` (64 glint tiles + 32x32 map), `fx_env.bin` (64x64 15-bit spherical env map) and `fx_spr.bin` (16x16 sparkle and petal sprites). `source/fx.c`/`fx.h`: mode 5 layers (BG2 sky bitmap behind the 3D, BG1 glint overlay in front, OBJ particles on top), sky theme palettes per hour band and district tint, fog colour from the horizon band, toon ramp, 64x64 toon atlas, env texture, fog table, HBlank IRQ handler `fx_hblank` rewriting BG1HOFS per scanline, `fx_particles`, `fx_edge_colors`, `fx_env_sphere`, `fx_shadow_box`, `fx_beacon`, `fx_capture_begin/frame/end` (VRAM-D display + blend DCAP 10:6), `fx_pano_enter/frame/end`, `fx_tick`.
- Done (changed): `main.c` VRAM/layer setup + fx_init + fx_tick after swiWaitForVBlank; `fb.h` Look.matTex; `gfx.c` poly_toon/poly_fog/tbox and town pool 48000 words; `body.c`/`chars.c` per-look 16x16 material atlas (mat_col/BIND/TV, draw_wrestler POLY_TOON_HIGHLIGHT); `world.c` toon buildings/props/ground with fog, sky_now, title_top/creator_top/bench_top effects, NPC/player shadows, prompt beacon, W-buffered flush, world_panorama (SELECT) and pano_draw; `screens.c` fx_tick in the creator and bench loops.
- Hardware facts learned here (all in headless DeSmuME): a repeating HBlank DMA on any channel stalls libnds glCallList (dmaBusy waits for all DMA channels) - the per-scanline warp uses the HBlank IRQ instead; 15-bit direct env textures must be GL_RGBA (GL_RGB16 gave a black sphere); display-capture VRAM display source 3 = bank D (2 = VRAM C = sub UI buffer); shadow hull faces must be deduplicated (coplanar) and cached per shape; sprite palette needs 32-bit writes; panorama halves needed swapping (far half on top).
- Seen in headless DeSmuME (fb_bot, 1173 emulated frames): title (sky, toon buildings, glints, sparkles, petals), creator (toon model on toon stage with shadow, env bead, sparkles), town (toon town with fog, chrome bead over the fountain, NPCs, player + NPC shadow, prompt beacon, sparkles/petals), SELECT panorama runs (fb_dbg_screen 40, both halves, returns to town screen 1, HUD restored), bench top (toon bead ring, capture blur). `tex_fail` 0, `fb_face_slots` 8. Shots `/tmp/fxshots2/*.png`.
- ROM: `ds/artifacts/friendship_bracelets/friendship_bracelets.nds` 510,852 B (rebuilt with BlocksDS from `/tmp/bd`).
- Editor fix found while testing: `ds/editor/editor_games3d.js` commission row (circles checkboxes) was missing one closing `)` so the built page script did not parse (`test_kit` "every inline script parses"); added it and rebuilt `ds/dist/notareal_studio.html`; `test_kit` 50/50, all other listed DS tests pass.
- Screenshots copied to `ds/artifacts/friendship_bracelets/screens/fb11_{title,creator,town,panorama,bench}.png`.
- NOT VERIFIED: real RG DS Plus / DraStic hardware, real-time speed on hardware, sound. No editor controls for these effects yet (they are engine-side).
