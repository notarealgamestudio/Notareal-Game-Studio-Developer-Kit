# Source

Built from `games_source/domino_run_psx` (the Domino Run engine, now the base for No One Can Stop Mr. Domino 2).
Built 2026-12-25 with PSn00bSDK 0.24 (the Linux release zip, its bundled mipsel toolchain, CMake and Ninja):

    cd games_source/domino_run_psx
    python3 tools/make_assets.py build_assets
    cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=<sdk>/lib/libpsn00b/cmake/sdk.cmake -DPSN00BSDK_TC=<sdk> -DCMAKE_BUILD_TYPE=Release -B build .
    cmake --build build        # build/mr_domino_2.bin + .cue

Open the `.cue` from `roms/PSX` with the RetroArch PlayStation core on the RG DS Plus (never a bare PS-EXE).
`mr_domino_2.bin`: 2,723,616 B, md5 cd0383abd72aebd60f5794a704a2a93c.
This build has the original-style rules: hold any face button to lay a line behind Dom, D-pad speed, a full lap
bumps the first domino (Dom stands still while the chain falls), gaps stop the chain, five trick switches must
be armed and hit to clear the stage, stamina drains (recover tile refills, zero = GAME OVER), reset tile and
domino boxes.

Not run in an emulator or on hardware here: this machine has no PSX BIOS and no PlayStation emulator, so the host
harness (`node ds/tests/test_mrdom2_run.js`, 63 checks) is the only test that ran.
