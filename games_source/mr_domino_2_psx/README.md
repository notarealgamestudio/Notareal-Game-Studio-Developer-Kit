# Mr. Domino 2 (mirror)

The main home of this project is the private repo `notarealgamestudio/No-One-Can-Stop-Mr-Domino-2`.
This folder mirrors it so Joy and Freebuff can see the code. Freebuff cannot open the private repo, so the
2026-12-09 front-end and rules work (character select, SLOW/FAST, pause, results, chain tuning) was made
here and must be copied back there.

## Building

`tools/export_assets.py <extracted disc dir>` writes `build_assets_local/` from the owner's own disc (never
committed), then CMake + PSn00bSDK as `docs/MR_DOMINO_2_PLAN.md` §13 says. The owner's handheld opens the
`.cue` from `roms/PSX`.

## Testing without a console or the disc

`node ds/tests/test_domino2.js` (from `ds/tests`) compiles the whole engine against stand-in PlayStation
headers in `ds/tests/host/psx/` and stand-in asset blobs in `ds/tests/domino2_host_assets.c`, then plays the
game on the PC: title, character select, SLOW/FAST, a full lap at both speeds, pause, each fail reason, a
trick-pad gadget and the results screen. It checks the rules and the screen flow, not the console's pictures
or timing. `cc` is the only tool it needs.
