# Source

Built from `games_source/mr_domino_2_psx` (the real-asset engine: original models, animation clips, character
sheet, sound bank and splash, loaded from the owner's own disc export). Built 2026-12-26 with PSn00bSDK 0.24
(the Linux release zip, its bundled mipsel toolchain, CMake and Ninja) and Python 3 with Pillow:

    cd games_source/mr_domino_2_psx
    python3 tools/export_assets.py <extracted disc dir>   # real assets + se bank + splash (never committed)
    python3 tools/gen_stage_art.py                        # own art for all 7 stages + stage JSON (also run by export_assets.py)
    python3 tools/make_track.py && python3 tools/stage_data.py && python3 tools/make_editor_data.py
    cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=<sdk>/lib/libpsn00b/cmake/sdk.cmake -DPSN00BSDK_TC=<sdk> -DCMAKE_BUILD_TYPE=Release -B build .
    cmake --build build        # build/mr_domino_2.bin + .cue

Open the `.cue` from `roms/PSX` with the RetroArch PlayStation core on the RG DS Plus (never a bare PS-EXE).
`mr_domino_2.bin`: 7,039,536 B, md5 55cee548737c0fe862b1415ace368652.

This build replaces the 25 December Domino Run build (2,744,784 B, md5 496ff9d0070e79a0f538e3165f6c223f) that the
26b and 26c packs still shipped. It opens on the NOTAREAL logo and has the original-style front end: title
`PRESS ANY BUTTON!`, menu `START / RESTART X0 / OPTION`, the intro, `SELECT CHARACTER` (5 real characters),
`SELECT NUMBER`, `SELECT SPEED`, stage card, run, pause, results; OPTION has MEMORY CARD, SCORE RANKING, SOUND
MIXING, BUTTON ASSIGN, OPENING.

Fixes in this build (26 December 2026):

- **Track is visible and always under Dom.** Each stage floor file now holds a continuous 200-unit floor slab
  under the whole course with 140-high kerb walls round its edge (plus floor strips along raised branch routes),
  and the engine draws a flat road strip with two coloured rails along every route of the loaded part (main loop
  and branches, following the route height), in the stage's own colours.
- **Domino-place spots flash like the original's lights.** Every place-a-domino pad has a pulsing square on the
  floor (brightness 3/16..16/16, 4 frames a step) inside a dim base square, and a bouncing camera-facing diamond
  above it: gold = required switch, cyan = optional switch, green = armed, dim grey = fired.
- **Seven own art sets, not recoloured originals.** `tools/gen_stage_art.py` makes, per stage: 4 x 16-colour
  palette bank, 4-bit texture pages, floor tiles, kerb, 7-9 scenery props and one gadget model per trick switch
  (17-24 props a stage). Stage 1 is now the **QUICK MART** (`QUICK MART / OPEN ALL NIGHT`; tricks SODA TOWER,
  REGISTER JACKPOT, CART RUN, SLUSHIE GEYSER, FIREWORKS, ICE CREAM FREEZE, BARCODE SCAN; branch STOCKROOM DETOUR;
  rivals SODA, CHIPS, MILK, CEREAL, CART, TILL, SLUSH, DONUT, PIZZA, COFFEE). Toy Store, Diner Kitchen, Video
  Arcade, Beach Boardwalk, Train Station and Domino Factory each get their own set too; the factory now has its
  own files in `STG6/`: FLR7.BIN, PRP7.BIN, S70..S73.BIN, S7Y.BIN, PAL7.BIN.

Checks run here: PSX build (0 errors; ISO generated, 7,039,536 B); `dumpsxiso` of the ISO lists the new
FLR1/PRP1/S10-12/FLR7/PRP7/S70-73/PAL7 files with the generated sizes; `node ds/tests/test_domino2.js`
324 pass 0 fail (host harness plays the engine, 319 harness checks + generator checks); `node
ds/tests/test_domino2_editor.js` 78 pass 0 fail; top-down map and texture-sheet previews for all 7 stages were
rendered by the generator (`--preview`).

NOT VERIFIED: the disc was not run. This machine has no PlayStation emulator core, BIOS or libGL, so the
floor, road strip, flashing markers, scenery and gadget props were not seen on screen or on the RG DS Plus.
Sound was not heard.
