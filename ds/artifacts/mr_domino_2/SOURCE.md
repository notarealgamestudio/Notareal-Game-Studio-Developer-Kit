# Source

Built from `games_source/domino_run_psx` (the Domino Run engine, now the base for No One Can Stop Mr. Domino 2).
Built 2026-12-25 with PSn00bSDK 0.24 (the Linux release zip, its bundled mipsel toolchain, CMake and Ninja):

    cd games_source/domino_run_psx
    python3 tools/make_assets.py build_assets
    cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=<sdk>/lib/libpsn00b/cmake/sdk.cmake -DPSN00BSDK_TC=<sdk> -DCMAKE_BUILD_TYPE=Release -B build .
    cmake --build build        # build/mr_domino_2.bin + .cue

Open the `.cue` from `roms/PSX` with the RetroArch PlayStation core on the RG DS Plus (never a bare PS-EXE).
`mr_domino_2.bin`: 2,744,784 B, md5 496ff9d0070e79a0f538e3165f6c223f.

This build has the front end of the original game: the NOTAREAL splash (skippable), then the title
`PRESS ANY BUTTON!` with the drawn NO ONE CAN STOP MR. DOMINO logo and badge, the menu `START / RESTART X0 /
OPTION` (RESTART X0 is dim and not selectable), the intro that plays once (START/X/SELECT skips it; OPENING
SKIP turns it off), `SELECT CHARACTER` (5 characters), `SELECT NUMBER` (the dots on the top and bottom halves
of the back, 0-9, per character defaults), `SELECT SPEED` (SLOW / FAST), the stage card with the chosen number,
then the stage. OPTION: MEMORY CARD, SCORE RANKING, SOUND MIXING, OPENING, CONTROLS, EXIT. Mr. Domino is now a
white domino with dark dots and a face like the original. Rules: original-style lap bump, trick switches,
stamina, recover/reset tiles.

Fixes in this build: text rows no longer cascade off screen (every `text_xy` line is placed from a per-frame
row tracker), 2D tiles are queued and added in reverse so the logo, mat and panels draw in the right order,
the splash image is generated with Pillow (not blank), the front screens use a high camera to centre the
domino under the 25-degree game camera, and the face and back dots have correct winding and depth bias so
they show on the character.

Checks: `node ds/tests/test_mrdom2_run.js` 101 pass (98 harness checks), `node ds/tests/test_domino2.js`
48 pass. Booted here in the pcsx_rearmed core (HLE BIOS) through `ds/tools/emurun.py`: the splash, title,
menu, option screen, score ranking, controls, intro, SELECT CHARACTER (Mr. Domino, Miss Domino, Pierre, DAM?),
SELECT NUMBER (dots counted and wrapped, half selection, arrows), SELECT SPEED, stage card, run and pause were
seen. NOT verified: the RG DS Plus, sound by ear, and the full campaign run through the console flow.
