# Get Away Drivers: polish plan

Sources distilled: owner's wishes (1 Dec 2026), `docs/N64_CRUISE64.md`, `docs/CRUISE64_ENGINE_GUIDE.md`,
`docs/CRUISE64_IMPROVEMENT_NOTES.md`, `docs/GET_AWAY_DRIVERS_HANDLING.md`, `docs/HANDOFF_CRUISE64_AND_LIBRARIES.md`,
Joy entries listed below, headless runs 2026-12-04/07.

## 1. What the owner asked for
- The N64 racing engine's game is named **Get Away Drivers**; look and play like **Cruis'n World** (references given:
  Cruis'n USA / Exotica / World). Original engine request: arcade racer Cruis'n / Gran Turismo style.
- Must display correctly on the RG DS Plus (ParaLLEl stock). 2026-12-04 report: "still driving through the mountains and
  ocean ... no crash or respawning onto the track when you get off track".

## 2. What exists now (`engine/cruise64/source/`: `main.c`, `render.h`, `race.h`, `art.h`, `glow.h`, `crz.h`, `scen.h`,
`rdp_backend.h`, `soft.h` shared with wrestling64; data `kit/nrcruise64.js` CR64/CRST; ROM `artifacts/get_away_drivers/get_away_drivers.z64`)
- Story **Coast to Coast**, 8 stages; advance by finishing 4th (Easy) / 3rd (Normal) / 2nd (Hard). Rival Dante Reyes,
  friend Kasumi Ito, billionaire Calloway, prize the Black Comet. Intro/outro cards per stage. Arcade (any stage/car), Garage
  (cars, 4 paints each). Unlocks: Black Comet (clear story), Solar Flare (win every stage). Cash = prize + stunt score; best
  place per stage in EEPROM 4k. Checkpoints add time; time-out ends the race. Jumps (ramps, crests, gaps), air roll/flip,
  land flat for trick bonus (+time, +nitro), bad landing wrecks.
- Controls: stick/D-pad steer (air: roll; D up/down pitch), A gas, B brake, Z nitro, R handbrake/drift, L roll left in air,
  C-up camera (chase/close/bumper), Start pause.
- Data: up to 12 cars (name, body style muscle/coupe/supercar/off-road/hypercar/wagon, top speed, accel, grip, weight, nitro,
  unlock, 4 BGR555 paints), up to 12 stages (name, tagline, theme coast/desert/mountain/heartland/big city/alps/neon city/sahara,
  time of day, weather clear/rain/snow/fog/storm, traffic, rival car+speed, start time, time per checkpoint, road width, art
  seed, intro/outro), 64 track pieces per stage `[len 8 m, curve, hill, flags ramp/gap/tunnel/bridge/walls/checkpoint/narrow,
  scenery L|R<<4: 0 none,1 sparse,2 dense,3 buildings,4 cliff,5 water,6 billboards,7 lamps]`. CR64 32-byte header, 32 B/car,
  96 B stage head + 5 B/piece; CRST 320 B/stage. Fallback `crz_default.h` (`tools/gen_cruise64_defaults.js`). Patch only the
  NRGDATA1 whose capacity is 65536 (the copy in code has 0; overwriting it crashes).
- Renderer: rdpq (`-DCR_RDP`) textured Gouraud fogged triangles, 64x32/32x32 RGBA16 textures (4 KB TMEM), banded sprites;
  LOD runs of 4/2 segments far, simple cars beyond 38 m, adaptive `QLOD` 0-3 / `DRAWSEG` 32-64 from frame time.
  Emulator ~12 fps (software build ~4). **Hardware fps not measured.**
- Handling: nose `yaw` separate from travel `th`; tyres pull travel to nose with `kg*(yaw-th)*v` clamped to `amax`; slip
  costs speed; drift/off-road/wet change kg/amax; AI heading controller; d-pad steer ramps; WRONG WAY warning.
- Neon Dusk art (`glow.h`, `art.h`): big slit sun with halo, additive blooms, tail/headlights, under-car paint light pool,
  sun reflection column, lens ghosts, vignette (`GL_*` defines), finer asphalt, painted rock strata.
- World: solid cliffs (scenery 4 hard at 1.1 m past tarmac on every stage), water edge (5) always drops the car
  ("SPLASH!"/"OFF THE EDGE!") and respawns on a lane, every other roadside = 2 m shoulder then a bank that wrecks when hit hard
  ("OFF THE TRACK!") or scrapes gently; editor option now **Solid roadside props** (only props). Wreck: tumble, ~1-2.4 s, stall,
  hold A to recover. Verified headless 2026-12-07 on the merged artifact (fall into sea → OFF THE EDGE! → respawn).
- Audio: CPU soft mixer (`n64/nr_softmix.h`), generated songs (`tools/gen_cruise_music.py`, `source/cruise_songs.h`,
  `assets/mus_*.wav`), song per theme, lounge in menus, results jingle, engine pitch from rpm, skid/dirt loops,
  crash/thud/scrape/nitro/bell/blip. No RSP/rdpq mixer init. Not heard by ear.
- HUD now: ELAPSED plate, TIME countdown, position "6TH OF 8", MPH, RPM arc + gear AUTO, vertical minimap strip.
- Tests: `tests/test_cruise64.c` (8/8 stages, jumps, checkpoints, crashes, cliff/water/roadside edges, junk data),
  `tests/test_cruise64.js` (17 data cases), `tests/cruise64_shot.c`, `tools/n64run.py` (reads `S` struct: mode@0,
  stage@16, frame@28; modes TITLE0 MENU1 CARSEL2 STAGESEL3 CARD4 RACE5 PAUSE6 RESULT7 OPTIONS8 ENDING9).
- Joy: `n64-soft-raster-libm-slow`, `n64-soft-raster-lod-adaptive`, `n64-present-two-pixels`, `n64-make-header-deps`,
  `n64-nrgdata-literal-in-code`, `n64-emulator-input-timing`, `race-substep-events`, `soft-poly-offscreen-span`,
  `rdpq-fog-alpha-inverted`, `rdpq-tmem-texture-limits`, `rdpq-tex-blit-alignment`, `rdpq-smoke-alpha-slabs`,
  `racer-track-space-physics`, `racer-rival-ai-rubberband`, `racer-track-from-pieces`.

## 3. Defects and gaps
1. After a sea fall the respawn looks close to the water edge; tune to the lane centre with a short invulnerable fade.
2. Car models are boxy wedges (Cruis'n has detailed textured cars with spoilers, tyres, tail lights, roll/yaw on steer).
3. Roadside sprites few/low detail; sky is gradient + flat cliff band (no cloud layers, no parallax mountains).
4. Missing vs Cruis'n: four-light start gantry + SET/GO, checkpoint "+TIME" flash, speed-based FOV, hood view, replay,
   skid marks, dust, sea spray, nitro motion lines, crash cut-away, profile screen (name, rank by miles, EEPROM), world map,
   showroom turntable improvement, shortcuts/branches, more traffic types (trucks, buses, police), hidden cars, announcer.
5. No editor tab for Cruise 64 in the kit (data is in `kit/nrcruise64.js`).
6. Unverified: hardware fps, RG DS Plus / GammaOS, win path to the ending screen, EEPROM save, options menu, audio by ear,
   "erase save". Crash hunt found none in 4000 driven + 4800 idle frames, ASAN/UBSAN all 8 races, fuzz — need stage/moment if
   the owner sees one.
7. The rdpq/RG DS Plus question (see index): get the owner's device result.
8. `render.h` depends on `wrestling64/source/soft.h` (Freebuff must not break it).

## 4. Polish plan
- **A. Device truth**: owner run on stock + GammaOS; record fps and whether it boots. Then tune `DRAWSEG` start / traffic.
- **B. Cars**: per-body-style meshes (muscle, coupe, supercar, off-road, hypercar, wagon) with wheels, windows, lights,
  spoiler, paint masks, baked gradient; body roll/yaw from steering; showroom turntable. Generated by a Python asset tool.
- **C. World art**: prerendered asphalt/lane/kerb/grass tiles with mips, guard rails on cliff/sea, cloud layers and 2-3
  parallax mountain strips, roadside sprite set per theme (palm, oak, pine, cactus, lamp, billboard, building) with sway.
- **D. Race presentation**: start gantry + SET/GO, stage name card, checkpoint +TIME, finish replay, crash cut-away,
  effects (skid marks, dust, spray, sparks, nitro lines), announcer-style samples generated (no copyrighted audio).
- **E. Game content**: profile screen + rank by miles, world map for story, shortcuts/branching pieces (new flag), traffic
  types, hidden cars, difficulty-tuned rubber band, 12 stages of story.
- **F. Kit tab** (no-code): Cruise tab with track-piece editor + live preview, car editor, stage editor, story text,
  export `.z64`.
- **Acceptance**: headless runs of each stage start→finish→result on the artifact; off-road on every scenery kind; ending
  reached; owner device check.

## Status 2026-12-07 (execution)
Done: checkpoint flash now reads `CHECKPOINT +N SEC` (engine/cruise64/source/race.h; engine ROM rebuilt, host sim test passes, boots and races in the emulator; the separate artifacts/get_away_drivers copy was NOT rebuilt because its Makefile needs headers outside that folder). Start gantry with READY/SET/GO and the respawn onto the nearest clear lane already existed. Play recipe corrected (race starts ~frame 2850). Not done: car meshes, roadside art, kit editor tab, device check.
Correction: gap 5 (no Cruise tab in the kit) is out of date: `editor/editor_cruise.js` and `editor/editor_getaway.js` exist and the studio page embeds the engine ROM `engine/cruise64/nr_cruise64.z64` (rebuilt today with the checkpoint seconds change). Whether those tabs cover every item of plan F (track-piece editor with live preview, story text) was not re-checked.

### Status 2026-12-07 (audit, later)
Plan sections B and C were written before the code caught up. Checked in code and in a real emulator frame (coast stage, frame 3650 of the play recipe): per-style lofted car bodies with arches, wheels, glass, stripe, lights and wing (`draw_car_model`, `CARDIM[style]`), a semi-truck, and a roadside prop set (`scen.h`: palm, cactus, pine, snow pine, oak, bush, rock, lamp, billboard, silo, chalet, neon, towers, corn) placed per theme rule. The frame shows body, tail lights, traffic, cliff, sea and a gradient sky. `draw_sky` also already has stars, sun, scrolling cloud layer and two parallax skyline layers (`ART_CLOUD`, `ART_SKY_FAR`, `ART_SKY_NEAR`). Still missing from B/C: a showroom turntable and prop sway (not confirmed absent in code beyond a search). No code changed in this audit. Device check on RG DS Plus is still the owner's.
