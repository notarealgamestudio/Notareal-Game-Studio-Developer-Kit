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

## Solid world, wreck + recovery, real music (this update)
- Mountains/cliffs/water edge/solid roadside objects are now solid (source/scen.h is the single scenery generator used by render AND physics; race.h boundary + solid-scenery blocks). Hitting something hard wrecks the car: tumble, ~1-2.4 s crash, then a stall you must recover from (hold A) with a HUD hint. Water edge = fall + respawn. Traffic hits on the human also wreck.
- Audio replaced: CPU software mixer (n64/nr_softmix.h) + generated songs/instruments (tools/gen_cruise_music.py -> source/cruise_songs.h, assets/mus_*.wav copied into the ROM filesystem by the Makefile). One song per theme, lounge for menus, jingle on results. Engine pitch follows rpm, skid/dirt loops follow the tyres, crash/thud/scrape/nitro/bell/blip sfx; no RSP/rdpq/mixer init (checked with nm).
- Tests: host `tests/test_cruise64.c` (cliff runs, water edge, solid-object wreck+recovery, 8 stages); emulator: logo, menu, race, wreck shown, 3491/3500 frames with picture, audio 991k samples (991k nonzero). The music has NOT been heard by ear and real hardware is unverified.
