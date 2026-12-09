# Mr. Domino 2 (mirror)

The main home of this project is the private repo `notarealgamestudio/No-One-Can-Stop-Mr-Domino-2`.
This folder mirrors it so Joy and Freebuff can see the code. Freebuff cannot open the private repo, so the
2026-12-09 front-end and rules work (character select, SLOW/FAST, pause, results, chain tuning) was made
here and must be copied back there.

## Building

Needs PSn00bSDK 0.24 (the prebuilt Linux zip, which carries the mips toolchain and mkpsxiso) plus `cmake` and
`ninja`; `docs/EMULATORS.md` has the steps.

```
python3 tools/export_assets.py <extracted disc dir>   # real assets, from the owner's disc (never committed)
# or, for a smoke build with stand-in shapes:
python3 tools/stub_assets.py
cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=<sdk>/lib/libpsn00b/cmake/sdk.cmake -DPSN00BSDK_TC=<sdk> \
      -DCMAKE_BUILD_TYPE=Release -B build .
cmake --build build                                   # build/mr_domino_2.bin + .cue
```

The owner's handheld opens the `.cue` from `roms/PSX`. A PSX disc needs the console BIOS to run in an
emulator; this build machine has no BIOS file, so nothing here has seen the game on screen.

## Testing without a console or the disc

`node ds/tests/test_domino2.js` (from `ds/tests`) compiles the whole engine against stand-in PlayStation
headers in `ds/tests/host/psx/` and stand-in asset blobs in `ds/tests/domino2_host_assets.c`, then plays the
game on the PC: title, character select, SLOW/FAST, a full lap at both speeds, pause, each fail reason, a
trick-pad gadget and the results screen. It checks the rules and the screen flow, not the console's pictures
or timing. `cc` is the only tool it needs.
