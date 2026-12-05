# Get Away Drivers (engine/cruise64): handling and graphics update

Problem: sideways speed settled at ~3 m/s at any speed, the nose barely turned, d-pad steering snapped to full lock. Result: skating feel, no turn cue at speed.

Fix (engine/cruise64/source/race.h): separate nose angle `yaw` from travel angle `th` (both relative to the road). Steering sets a yaw rate, tyres pull the travel angle toward the nose with force kg*(yaw-th)*v clamped to grip limit amax; slip costs speed; drifting/off-road/wet change kg and amax. AI drives with a heading controller in the same model.

Visuals (render.h): car shows real yaw, camera swings 0.30*yaw toward the nose, wall sparks, smoke on slides. main.c: d-pad steering ramps.

Tests: tests/test_cruise64.c (bot finishes 8/8 stages, 7 crashes total), fixed-input probe, N64 stock ParaLLEl run via tools/n64run.py (screenshots checked). Real hardware not verified.
Not done from CRUISE64_IMPROVEMENT_NOTES.md: new car meshes/art tiles, shortcuts, profile screen, extra traffic types.
Also: WRONG WAY warning flashes when the nose or travel points back along the road.

## Art pass: "Neon Dusk" (engine/cruise64/source/glow.h, art.h)
Signature look: warm sun, cool shadows, additive light everywhere.
- Sunset sun is large with retro slits and a wide soft halo, set higher in the sky (art.h env_setup sunh); day/dawn suns larger.
- glow.h: glow_disc/glow_world additive blooms; tail lights bloom red (hotter braking), headlights white at night; coloured under-car light pool in the car's paint colour (brighter with nitro); sun reflection column on the road at sunset/night/rain; lens ghosts when the sun is near screen centre; corner vignette. All constants are GL_* defines at the top of glow.h (set GL_VIGNETTE/GL_SUN_STREAK to 0 to turn off).
- art.h: finer low-contrast asphalt with cool bluish tint, calmer ground grain, painted rock strata (warm ochre against cool shadow bands).
Tested: host renders of all 8 stages, host race test (8/8), stock ParaLLEl run. Cost is a few thousand pixel writes a frame; real-hardware frame rate unverified.
Not yet: new car meshes, new roadside sprite art, textured sky clouds, bilinear texture filtering.

## Black screen until START (all N64 ROMs), fixed
The splash (n64/notareal_splash.c) drew the logo with graphics_draw_sprite into the new 32-bit display and left it black; it only ended early on START. Now a hand blit (nr_blit_logo) paints both buffers once and the loop only flips. Verified: logo visible by frame 60 with no input on cruise64, wrestling64, monrpg, skate64, w3soft, store64, bmac64, Tony Soprano and Get Away Drivers.
Crash hunt (Get Away Drivers): no crash reproduced in 4000 driven frames, 4800 idle attract frames (all 8 stages), ASAN/UBSAN renders of all 8 full races in 3 camera modes, and a random-input physics fuzz over all stages/cars. Memory/physics look clean; need the stage and moment on the device if it still crashes.

## Off the tarmac: every roadside is an edge now (2026-12-04, engine code)
Symptom: on the coast, mountain and billboard stretches the car could leave the road and keep driving through the hills and the sea, with no crash and nothing to put it back.
Cause: only two roadside kinds had a boundary in `race.h` - rock face (`scenery == 4`, clamped 1.1 m past the tarmac) and water (`5`, fall + respawn on the road). Sparse trees, billboards, buildings and lamps (`0,1,2,3,6,7`) used a 15 m verge, so the scenery there was decoration the car could pass straight through.
Fix (`ds/engine/cruise64/source/race.h`): every roadside is an edge - a 2 m grass shoulder, then a bank that wrecks the car when hit hard or fast (`OFF THE TRACK!`) and scrapes/bounces it when hit gently. The 15 m verge is gone: there is no roadside width left in the engine that a car can drive down, with the scenery rule on or off.
Follow-up (same day): a rock face is geometry, not a prop, and the water edge is a hole in the world, so both now bite on every stage whatever the stage rule says - `scenery == 4` is hard at 1.1 m and `5` always drops the car into the water (`SPLASH!`) and puts it back on a lane. The editor option is relabelled **Solid roadside props**: it now only decides whether the roadside props (trees, lamps, signs, buildings) collide, not whether the car can leave the road. Turning it off used to be the documented way to drive 15 m out into the hills and over the sea.
Test: `ds/tests/test_cruise64.c` gains an 8-stretch roadside pass (car never gets past half + 2.1 m, never reaches a roadside prop, still finite), the same pass with the scenery rule off, a water-edge check that the car splashes, crashes and ends up back on a lane, and the roadside-object case now checks the car is held on the road. The rules test asserts the rock face stops the car with the scenery rule off (it used to assert the opposite). Host run: 8/8 stages finish, 15 jumps, 29 checkpoints, 14 crashes, cliff runs, water edges and 8 roadside edges - all pass.
**This is engine code: the `.z64` in the repository predates it and this machine has no MIPS/libdragon toolchain, so the ROM in the game is unchanged until it is rebuilt.** Data-only changes (cars, stages, rules, story) still ship through the Cruise tab's export.
The download copy `ds/artifacts/get_away_drivers/` was a snapshot from b3695d2 - before the solid-world/wreck build - so the version handed out had no cliff, water or object collision at all. It now carries the current prebuilt engine ROM (its default stage data was already identical) and the current engine source, so the wreck + recovery and solid cliffs/water are in that download; only the all-roadside edge above waits for a rebuild.

## Solid world, wreck + recovery, real music (this update)
- Mountains/cliffs/water edge/solid roadside objects are now solid (source/scen.h is the single scenery generator used by render AND physics; race.h boundary + solid-scenery blocks). Hitting something hard wrecks the car: tumble, ~1-2.4 s crash, then a stall you must recover from (hold A) with a HUD hint. Water edge = fall + respawn. Traffic hits on the human also wreck.
- Audio replaced: CPU software mixer (n64/nr_softmix.h) + generated songs/instruments (tools/gen_cruise_music.py -> source/cruise_songs.h, assets/mus_*.wav copied into the ROM filesystem by the Makefile). One song per theme, lounge for menus, jingle on results. Engine pitch follows rpm, skid/dirt loops follow the tyres, crash/thud/scrape/nitro/bell/blip sfx; no RSP/rdpq/mixer init (checked with nm).
- Tests: host `tests/test_cruise64.c` (cliff runs, water edge, solid-object wreck+recovery, 8 stages); emulator: logo, menu, race, wreck shown, 3491/3500 frames with picture, audio 991k samples (991k nonzero). The music has NOT been heard by ear and real hardware is unverified.
