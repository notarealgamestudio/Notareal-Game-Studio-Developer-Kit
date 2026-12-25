# Mr. Domino 2 (mirror)

The main home of this project is the private repo `notarealgamestudio/No-One-Can-Stop-Mr-Domino-2`.
This folder mirrors it so Joy and Freebuff can see the code. Freebuff cannot open the private repo, so the
2026-12-09 front-end and rules work (character select, SLOW/FAST, pause, results, chain tuning) was made
here and must be copied back there.

## What this build is (25 December 2026)

A remake-style build on the original's own assets: the NOTAREAL splash, then the original-style front end and
two stages from the disc played with the real characters: Stage 1 (Phat Tony's Casino) and Stage 2 (the snack
and candy shop), one after the other.

- Splash: NOTAREAL logo (`../../psx/notareal_psx.c`, image `build_assets_local/splash.bin`), about 100 frames,
  skippable with START / CROSS / SELECT.
- Title `PRESS ANY BUTTON!`, then the menu: START / RESTART X0 (dim) / OPTION.
- OPTION: MEMORY CARD (NO CARD), SCORE RANKING, CONTROLS (2 pages), EXIT.
- SELECT CHARACTER: the five real 3D characters (their own meshes and DMN animation files), front view on the mat.
- SELECT NUMBER: the character's back with the chosen pips (0-9 per half; CDEF defaults 2/5, 5/2, 6/6, 1/1, 9/9).
- SELECT SPEED (SLOW / FAST), then the PHAT TONY'S CASINO stage card, 3-2-1, and the run.
- Stage 1 run: any face button lays dominoes, LEFT/RIGHT steers, UP/DOWN speed, no dash; real casino floor, real
  dominoes, 4 trick pads with gadget props, 8 domino boxes (+40 each), 88 dominoes to start; reach the finish and
  the chain topples for STAGE CLEAR; a gap, stopping, running out or getting caught fails the run. START pauses.
- STAGE CLEAR -> START goes into Stage 2, SNACK AND CANDY SHOP: the real snack shop floor tiles (STAGE02/C02.TMD),
  its 5 texture pages + the y256 page, its palette (PALET02.BIN) and its own props (STAGE02/O02.TMD); a longer
  course (22112 units) that climbs the shelves (0 -> 300 -> 600 -> 900 -> 1200 and back down to the aisle), 4 trick
  pads (LOLLIPOP SPIN, CANDY DROP, JELLY BEAN, GUMBALL) and 8 domino boxes. Its results screen shows ALL STAGES
  CLEAR with the total of both stages; START keeps the total for the ranking and returns to the title.
- Stage 2 card: "SNACK AND CANDY SHOP" is our own title for the stage (no official English name is in the disc
  strings); the course is our own rounded-rectangle loop traced over the floor tiles.
- VRAM: Stage 1 pages at x 320/448/576 with the y256 page at (320,256) and the character sheet at (832,0) (tpage
  13); Stage 2 pages at x 320..832 with the y256 page at (832,256) (tpages 29/30) and the character sheet moved to
  (320,256) (tpage 21). The character and domino CLUTs stay at (832,480/481) in both stages.
- Stage data lives in `STAGES[2]` in `src/main.c`; `load_stage(n)` uploads the textures and loads the floor and
  props; `ground_y(s, lat)` is the height grid for Stage 1 and the course profile `T2_Y` for Stage 2
  (`src/tracks.h`, written by `tools/make_track.py`).
- All text is the original-style 5x7 block font with outline (`GFONT`, `big_text`, `mat_bg`, `front_logo`), ported
  from `games_source/domino_run_psx`.

The real-asset disc is the owner's private copy (it carries the original's models, textures, animation and
splash of the original's art): `downloads/private_real_build/mr_domino_2.bin` + `.cue` in the workspace, gitignored,
never in the repo or a ROM pack. Without the disc assets only the host test (`ds/tests/test_domino2.js`) builds.

## Building

Needs PSn00bSDK 0.24 (the prebuilt Linux zip, which carries the mips toolchain and mkpsxiso) plus `cmake`,
`ninja`, Python 3 with Pillow (for the splash) and the original disc extracted to a folder.

```
python3 tools/export_assets.py <extracted disc dir>   # real assets from the owner's disc (never committed); also
                                                      # writes splash.bin via ../../domino_run_psx/tools/make_assets.py
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=<sdk>/lib/libpsn00b/cmake/sdk.cmake \
      -DPSN00BSDK_TC=<sdk> -DCMAKE_BUILD_TYPE=Release
cmake --build build                                   # build/mr_domino_2.bin + .cue
```

The owner's handheld opens the `.cue` from `roms/PSX`. The build has been booted on this machine with
pcsx_rearmed through `ds/tools/emurun.py` (HLE BIOS): splash, every front-end screen, the five characters on the
select screen, the run and STAGE CLEAR were seen there. The RG DS Plus and sound were not checked.

## Testing without a console or the disc

`node ds/tests/test_domino2.js` (from `ds/tests`) compiles the whole engine against stand-in PlayStation
headers in `ds/tests/host/psx/` and stand-in asset blobs in `ds/tests/domino2_host_assets.c`, then plays the
game on the PC: title, menu, OPTION rows, ranking, controls pages, the five characters and their meshes and
animation files, SELECT NUMBER pips, SLOW/FAST, a full lap at both speeds (laying with SQUARE and with
CIRCLE), pause, each fail reason, a trick-pad gadget, the results screen, and the Stage 1 -> Stage 2 flow
with a full Stage 2 lap: 83 checks, 0 failed. It checks the
rules and the screen flow, not the console's pictures or timing. `cc` is the only tool it needs.
