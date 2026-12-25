# Source

Built from `games_source/domino_run_psx` (the Domino Run engine, now the base for No One Can Stop Mr. Domino 2).
Built 2026-12-25 with PSn00bSDK 0.24 (the Linux release zip, its bundled mipsel toolchain, CMake and Ninja):

    cd games_source/domino_run_psx
    python3 tools/make_assets.py build_assets
    cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=<sdk>/lib/libpsn00b/cmake/sdk.cmake -DPSN00BSDK_TC=<sdk> -DCMAKE_BUILD_TYPE=Release -B build .
    cmake --build build        # build/mr_domino_2.bin + .cue

Open the `.cue` from `roms/PSX` with the RetroArch PlayStation core on the RG DS Plus (never a bare PS-EXE).
`mr_domino_2.bin`: 2,751,840 B, md5 3bda91cce33a70d2d4e1d700c8d5d578.

This build adds the front end and the cinematic intro: the NOTAREAL splash, a new title screen with a drawn
domino logo, a main menu (NEW GAME, OPENING, OPTIONS, HOW TO PLAY), an options screen (default speed, sound,
opening play/skip), a how-to-play screen, and an in-engine cinematic intro (table domino, line race, seven stage
cards, five character hero shots, giant chain, logo sting; START skips it; it plays after the title from NEW GAME
and OPENING). Character select, speed select and stage cards are restyled, the ending has per-character tags and
credits. Rules: original-style lap bump, trick switches, stamina, recover/reset tiles.

Not run in an emulator or on hardware here: this machine has no PSX BIOS and no PlayStation emulator, so the host
harness (`node ds/tests/test_mrdom2_run.js`, 87 harness checks + 2 build checks) is the only test that ran.
