# Source

> **Note (1 January 2027):** the complete disc is now the **41st build** (1 January 2027): clear checkerboard
> track tiles on every stage. Stronger light/dark checker pairs on all board materials, new concrete slab
> (Train Station) and glazed tile-floor (Toy Store) materials, wood planks on the Beach boardwalk, and the
> stage rule zone on the board's world-grid checker. `mr_domino_2.bin` 400,089,312 B (170,106 sectors), md5
> `23cc58b537886aae6ed5ce16394d2b1f`; `mr_domino_2.cue` 347 B, md5 `f730d238f7f4fa3ec762d6cfd135a94f`;
> `mrdom2.exe` 978,944 B, md5 `cd784f417fe690f5ab0a69d820c346dc`. Delivered as `mr_domino_2.zip`
> (322,883,164 B, md5 `f7a75b73ac81dfcd32223839e7fd6ba3`) on GoFile (https://gofile.io/d/qF7iL0si); see
> `downloads/README.md`, `games_source/mr_domino_2_psx/README.md` ("Forty-first build") and
> `docs/MR_DOMINO_2_ORIGINAL_LOOK_PASS.md` (41st build addendum). The previous 40th build (1 January 2027,
> 400,089,312 B, md5 `f6c7c9caae40cdfd9f5fdc34038c2b3f`, GoFile https://gofile.io/d/rHH7cKme) was the
> original-look pass.

> **Note (1 January 2027):** the complete disc is now the **40th build** (1 January 2027), the original-look
> pass: high angled diagonal room camera, per-stage board materials (Quick Mart turns through wood planks,
> chessboard, red rug, green numbered board), dark wood room floor, objects on the board's outer
> ring cells, flat printed tiles and switches, a small two-tone gold kite marker, the original-style HUD with
> the mini-map as an OPTION toggle, green pre-placed dominoes and a gold spark ring in the trick cutscene.
> `mr_domino_2.bin` 400,089,312 B (170,106 sectors), md5 `f6c7c9caae40cdfd9f5fdc34038c2b3f`;
> `mr_domino_2.cue` 347 B, md5 `f730d238f7f4fa3ec762d6cfd135a94f`; `mrdom2.exe` 978,944 B, md5
> `480e1e22440a2787d497f60fe3906901`. Delivered as `mr_domino_2.zip` (322,876,396 B, md5
> `70f6fb9d88d052f7779e91002d036a73`) on GoFile (https://gofile.io/d/rHH7cKme); see
> `downloads/README.md`, `games_source/mr_domino_2_psx/README.md` ("Fortieth build") and
> `docs/MR_DOMINO_2_ORIGINAL_LOOK_PASS.md`. The previous 39th build (1 January 2027, 400,025,808 B, md5
> `b6afb5b6e175219d09bee98009a2b69f`, GoFile https://gofile.io/d/Sj9VO4uy) rebuilt the course on the
> original's square-cell board.

> **Note (1 January 2027):** the complete disc is now the **39th build** (1 January 2027), rebuilt on the
> original's square-cell board: 100 x 100 unit checkerboard lane cells on the 100-unit world grid, one domino
> per cell, one-cell floor tiles and trick switches, rectilinear loops and branches, and a gold direction
> arrowhead on the lane ahead of Mr. Domino. `mr_domino_2.bin` 400,025,808 B (170,079 sectors), md5
> `b6afb5b6e175219d09bee98009a2b69f`; `mr_domino_2.cue` 347 B, md5 `9c9bce5cb304dc0e4917b294d7c10542`;
> `mrdom2.exe` 974,848 B, md5 `fb29fc6301769ce37bd1300927c491cd` (review fixes: small soft domino foot shadow,
> branch join rows and arrowhead, corrected notes). It is too large for GitHub and is delivered
> as `mr_domino_2.zip` (322,851,574 B, md5 `34b484bf7a18a6d2dc0fc45c5004c5a7`) on GoFile
> (https://gofile.io/d/Sj9VO4uy); see `downloads/README.md`, `games_source/mr_domino_2_psx/README.md`
> ("Thirty-ninth build") and `docs/MR_DOMINO_ORIGINAL_BOARD_AND_TILES.md` for the evidence from the original
> game. The previous 38th build (31 December 2026, 400,011,696 B, md5 `9d532da008cab6dc240d1e2f5983ce28`,
> GoFile https://gofile.io/d/t9J9hvaF) fixed the owner's four faults (notice/title Mr. Domino, title screen,
> straight-behind camera and big tiles) but still drew a smooth gold track band with curves; it is replaced by
> this build. The old 27 December 2026 build that lived in this folder as `mr_domino_2.bin` / `.cue` was
> removed on 31 December 2026 (it is only in git history, before commit 2d1e1bd0). The text below describes
> that old 27 December 2026 build.

Built from `games_source/mr_domino_2_psx` (the real-asset engine: original models, animation clips, character
sheet, sound bank and splash, loaded from the owner's own disc export). Built 2026-12-27 with PSn00bSDK 0.24
(the Linux release zip, its bundled mipsel toolchain, CMake and Ninja) and Python 3 with Pillow:

    cd games_source/mr_domino_2_psx
    python3 tools/export_assets.py <extracted disc dir>   # real assets + se bank + splash (never committed)
    python3 tools/gen_stage_art.py                        # own art for all 7 stages + stage JSON (also run by export_assets.py)
    python3 tools/make_track.py && python3 tools/stage_data.py && python3 tools/make_editor_data.py
    cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=<sdk>/lib/libpsn00b/cmake/sdk.cmake -DPSN00BSDK_TC=<sdk> -DCMAKE_BUILD_TYPE=Release -B build .
    cmake --build build        # build/mr_domino_2.bin + .cue

Open the `.cue` from `roms/PSX` with the RetroArch PlayStation core on the RG DS Plus (never a bare PS-EXE).
`mr_domino_2.bin`: 7,044,240 B, md5 61d7399198edcd40473dc3331e14db55.

This build replaces the 25 December Domino Run build (2,744,784 B, md5 496ff9d0070e79a0f538e3165f6c223f) that the
26b and 26c packs still shipped. It opens on the NOTAREAL logo and has the original-style front end: title
`PRESS ANY BUTTON!`, menu `START / RESTART X0 / OPTION`, the intro, `SELECT CHARACTER` (5 real characters),
`SELECT NUMBER`, `SELECT SPEED`, stage card, run, pause, results; OPTION has MEMORY CARD, SCORE RANKING, SOUND
MIXING, BUTTON ASSIGN, OPENING.

Changes in the 27 December 2026 rebuild (pack 26f), after the original disc was played in pcsx_rearmed:

- **PAUSE screen matches the original:** `PAUSE!` with rows `RESTART X5` / `RETIRE` / `EXIT` (START or EXIT resumes the run, RETIRE returns to the title, RESTART opens the stage card again).
- **Five restarts per new game** (`CONTINUES_NEW 5`), as the original's `RESTART X5`.
- **100-second day** (`STAM_MAX 6000`, was 4800), as on the original's stage 1, and a flashing blue `HURRY UP` warning in the last 25 seconds (`HURRY_UP 1500`).
- **GAME OVER!! with `CONTINUE? YES / NO`**: LEFT / RIGHT picks, X or START confirms; YES spends one restart and opens the stage card, NO returns to the title.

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

Second pass (26 December 2026) - trick cutscene chain rule and combos:

- **Cutscene reaction knocks the next row down.** A domino standing on a flashing switch pad or on a hint tile is
  a marked chain spot. When a trick fires, its cutscene (160 frames, camera cut at frame 112) first shows the
  gadget's own reaction beside its pad (`fx` in the stage JSON: hop, topple, spin, slide along the course, burst,
  rise, swing - one per trick), then cuts to the next standing marked domino and leans that whole row over (up to
  12 dominoes). At the end (or START skip) the row drops, the skipped dominoes topple, the chain jumps there and
  the next trick fires in the same chain. A gap links to the next standing marked domino while one is left and
  stops only when none is left.
- **Combo HUD and look.** Flash ring and fan of 10 sparks on the gadget, a 12-square reaction trail along the
  course with a travelling diamond, a bright ring on the marked spot in the second shot; HUD shows the trick name,
  COMBO Xn, BONUS n, CHAIN REACTION TO <next trick>! / THE HINT TILE!, THE NEXT ROW FALLS! and the next trick's
  value. Combo pays 500, 1000, 1500... START skips a cutscene (not a face button, so holding a lay button cannot
  skip one).
- **One bump clears a part.** The planned switch counts already match (7/5, 8/6, 9/7, 9/7, 9/7, 10/8; factory
  5/5, 5/5, 4/4). One domino on each main flashing pad and one bump chains every main trick in one go (host test
  13c covers all 9 parts and the stage 1 two-pad cutscene link). Stage editor: new `Cutscene reaction` dropdown.

Checks run here: PSX build (0 errors; ISO generated, 7,044,240 B); `dumpsxiso` shows MRDOM2.EXE 538,624 B with
"START  SKIP" inside the ISO; `node ds/tests/test_domino2.js` 388 pass 0 fail (host harness plays the engine, 383
harness checks + generator checks); `node ds/tests/test_domino2_editor.js` 80 pass 0 fail.

NOT VERIFIED: the disc was not run. This machine has no PlayStation emulator core, BIOS or libGL, so the
cutscenes (gadget reactions, spark fan, trail, second shot, cutscene row fall), the combo HUD, the floor, road
strip, flashing markers, scenery and gadget props were not seen on screen or on the RG DS Plus. No ROM-level
decode of the original cutscene routine was done; the rule follows the deep dive. Sound was not heard.
