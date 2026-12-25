# Mr. Domino 2 (mirror)

The main home of this project is the private repo `notarealgamestudio/No-One-Can-Stop-Mr-Domino-2`.
This folder mirrors it so Joy and Freebuff can see the code. Freebuff cannot open the private repo, so the
2026-12-09 front-end and rules work (character select, SLOW/FAST, pause, results, chain tuning) was made
here and must be copied back there.

## What this build is (25 December 2026)

A remake-style build on the original's own assets: the NOTAREAL splash, then the original-style front end and
six stages from the disc played with the real characters: Stage 1 (Phat Tony's Casino), Stage 2 (the snack
and candy shop), Stage 3 (Grandpa's in the House), Stage 4 (Tripping in the Park), Stage 5 (Fun Park Massive) and
Stage 6 (No One Can Stop Mr. Domino), one after the other.

The full study of the original game (ROM tables and code, online sources, and the sequel scope) is in
[`docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md`](../../docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md). It lists the original's
rank thresholds (`0x800734C4`), save block, ranking tables, disc/overlay map and the gap list to close.
The detailed sequel plan and improvement roadmap is in
[`docs/MR_DOMINO_2_SEQUEL_PLAN.md`](../../docs/MR_DOMINO_2_SEQUEL_PLAN.md): the backlog for the current build
(R1–R11, S1–S8, F1–F5, B1–B3, A1–A6, T1–T7), the seven new stage specs, the data pipeline and milestones M0–M10.

- Splash: NOTAREAL logo (`../../psx/notareal_psx.c`, image `build_assets_local/splash.bin`), about 100 frames,
  skippable with START / CROSS / SELECT.
- Title `PRESS ANY BUTTON!`, then the opening cinema, once a boot (in-engine, skippable with any pad button; the
  original's opening studied from the disc): beige `NO ONE CAN STOP Mr. DOMINO 2!!` / `NOW LOADING!!` card with
  the dashed line, rings of light -> white flash, Mr. Domino rising out of the mist, Mr. Domino on the hills at
  dusk, the four heroes each on their colour band with their name, logo card `GET READY!` (910 frames, `intro_render`).
- Menu, as in the original: START / RESTART X0 (dim, cursor skips it until a retry has happened) / OPTION, with
  diamonds on both sides of the selected row and the original's red (START), white (RESTART) and blue (OPTION) colours.
- OPTION, as in the original: SCORE RANKING (green; `STAGE 1 RANKING` list, the rivals plus YOU = your best total,
  UP/DOWN scrolls 3 rows at a time) / SOUND MIXING (yellow; BGM, SE, VOICE bars 0-10, LEFT/RIGHT, default 8;
  the SE bar is live - it scales the sound effects, RIGHT plays a tick; BGM and VOICE are stored only) /
  BUTTON ASSIGN (orange; page 2 is HOW TO PLAY) / MEMORY CARD (red; no card). X or START picks, TRIANGLE goes back.
- SELECT CHARACTER: the five real 3D characters (their own meshes and DMN animation files), front view on the mat.
- SELECT NUMBER: the character's back with the chosen pips (0-9 per half; CDEF defaults 2/5, 5/2, 6/6, 1/1, 9/9).
- SELECT SPEED (SLOW / FAST), then the PHAT TONY'S CASINO stage card, 3-2-1, and the run.
- Stages play by the original's rules, not Domino Run's: Dom runs round a closed course on his own, LEFT/RIGHT steers
  lanes, UP/DOWN speed, any face button held lays dominoes behind him (88 in Stage 1, 130 in Stage 2, 140 in Stage 3).
  There is no finish line and no timer: after a full lap he must bump the FIRST standing domino (in its lane) and the
  line falls while he stands still. A gap stops the chain (no game over); standing dominoes stay for the next lap.
  4 trick switches a stage: a domino laid on a switch arms it, the falling line fires it (lamp lights, +500 x trick
  number in one chain, 70 dominoes back). Firing a trick opens a little cutscene (`ST_CUT`, 110 frames): the camera
  closes on the switch and its gadget while the gadget hops and spins, `CHIP TOWER!` and `+500` show top left and
  top right, `X OR START SKIP` after 10 frames, then the chain carries on. Dom is drawn with his back to the player
  (back pips, face away along the course) and standing dominoes show their plain backs, pips along the line, as in
  the original's run view. All 4 tricks fired = STAGE CLEAR. Stamina drains while he runs and his
  body darkens; zero = GAME OVER (START retries). 8 floor tiles a stage: white RECOVER refills stamina, yellow
  RESET wipes the line and tricks (score kept), flickering blue ACCEL / red DECEL change his speed for a while.
  Fast running scores points, slow running loses them. HUD: PTS, DOM, STAGE, 4 trick lamps, domino power gauge.
  START pauses. `src/main.c`: `dom_t`, `tile_t`, `STn_GAD`, `STn_TILE`, `place_domino`, `update_chain`, `update_run`.
- STAGE CLEAR -> START goes into Stage 2, SNACK AND CANDY SHOP: the real snack shop floor tiles (STAGE02/C02.TMD),
  its 5 texture pages + the y256 page, its palette (PALET02.BIN) and its own props (STAGE02/O02.TMD); a longer
  course (22112 units) that climbs the shelves (0 -> 300 -> 600 -> 900 -> 1200 and back down to the aisle), 4 trick
  pads (LOLLIPOP SPIN, CANDY DROP, JELLY BEAN, GUMBALL) and 8 domino boxes. Its results screen shows "NEXT
  STAGE 3".
- STAGE CLEAR -> START goes into Stage 3, GRANDPA'S IN THE HOUSE ("THE ROOMS, THE STAIRS AND GRANDPA"): the real
  house floor tiles (STAGE03/C03.TMD), its 5 texture pages + the y256 page, its palette (PALET03.BIN) and its own
  296 props (STAGE03/O03.TMD); a longer course (24416 units) with a two-level floor (the raised room floor at 200,
  reached by the bottom stairs and left by the top stairs), 4 trick pads (CHAIR TUMBLE, TABLE TOPPLE, TOY CAR
  CRASH, SALT SPILL) and 8 domino boxes. Its results screen shows ALL STAGES CLEAR with the total of all three
  stages; START keeps the total for the ranking and returns to the title.
- STAGE CLEAR -> START goes into Stage 4, TRIPPING IN THE PARK ("A SUNNY WALK ROUND THE PARK"): the real park
  floor (STAGE04/C04.TMD, 283 KB) and its 165 props (STAGE04/O04.TMD), 5 texture pages S40..S44 + S4Y and PAL4; a
  16,000-unit rounded-rectangle loop over the park paths (0 -> 15 height steps), 4 trick pads (SKATEBOARD, PICNIC
  FLIP, PARASOL SPIN, TREE TOPPLE) and 8 domino boxes; 150 dominoes; the domino prop is O04 object 6, drawn 205
  units up.
- STAGE CLEAR -> START goes into Stage 5, FUN PARK MASSIVE ("THE RIDES AND THE WALKWAYS"): the real amusement park
  floor (STAGE05/C05.TMD) and its 177 props (STAGE05/O05.TMD), S50..S54 + S5Y and PAL5; a 20,832-unit loop traced
  along the park's middle walkway (heights 450..750), 4 trick pads (CAROUSEL SPIN, ROCKET RIDE, BUMPER CAR, BIG
  TOP) and 8 domino boxes; 160 dominoes; domino prop O05 object 59, pad 40.
- STAGE CLEAR -> START goes into Stage 6, NO ONE CAN STOP MR. DOMINO ("THE ROOFTOPS OF THE TOWN"): the real town
  floor (STAGE06/C06.TMD, 232 KB) and its 159 props (STAGE06/O06.TMD), 4 texture pages S60..S63 + S6Y and PAL6; a
  16,224-unit ring over the rooftops at height 1185, 4 trick pads (TAXI HONK, SCOOTER ROLL, STREET SIGN, BUILDING)
  and 8 domino boxes; 170 dominoes; domino prop O06 object 41, drawn 23 units down. Its results screen shows ALL
  STAGES CLEAR with the total of all six stages.
- Stage 2 and Stage 3 cards: the card names are our own titles for the stages (no official English name is in the
  disc strings); the courses are our own loops traced over the floor tiles. Stages 4-6 use the official stage names
  (GameFAQs FAQ 4684) with our own subtitles, blurbs and trick names.
- VRAM: Stage 1 pages at x 320/448/576 with the y256 page at (320,256) and the character sheet at (832,0) (tpage
  13); Stage 2 pages at x 320..832 with the y256 page at (832,256) (tpages 29/30) and the character sheet moved to
  (320,256) (tpage 21). The character and domino CLUTs stay at (832,480/481) in every stage. Stages 4 and 5 use the same layout as Stages
  2 and 3; Stage 6 has four pages S60..S63 at x 320..704 with the y256 page at (320,256) and the character sheet at
  (832,0) (tpage 13).
- Stage data lives in `STAGES[6]` in `src/main.c`; `load_stage(n)` uploads the textures and loads the floor and
  props; `ground_y(s, lat)` is the height grid for Stage 1 and the course profile `T2_Y` .. `T6_Y` for Stages 2-6
  (`src/tracks.h`, written by `tools/make_track.py`; the Stage 5 waypoints are embedded there too). `dom_dy` in the
  stage table shifts the domino prop up or down (Stage 4 +205, Stage 6 -23).
- Stages 1-3 already fill 23 of the ISO9660 root directory's 30 entries, so the stage 4-6 files live in the disc
  folders `STG4/`, `STG5/`, `STG6/` (`STG4\FLR4.BIN` etc.; `cd_load()` prefixes the root backslash and keeps inner
  ones).
- The stage assets (floor tiles, props, texture pages, palettes: `FLR1..3.BIN`, `PRP1..3.BIN`, `S10..S12`/`S1Y`/
  `PAL1`, `S20..S24`/`S2Y`/`PAL2`, `S30..S34`/`S3Y`/`PAL3`, `STG4..6/FLR4..6` `PRP4..6` `S40..S44`/`S50..S54`/
  `S60..S63` `S4Y..S6Y` `PAL4..6`) are files on the disc, not in the EXE: with all
  stages in the EXE it passed the console's 2 MB of RAM. `floorbuf` is 288 KB: Stage 4's C04.TMD is 283 KB and
  Stage 6's C06.TMD 232 KB (a 192 KB buffer froze the console in `load_stage(3)`). `load_stage(n)` reads them with `CdSearchFile`,
  `CdControl(CdlSetloc)`, `CdRead` and `CdReadSync` into three buffers that every stage reuses (`cd_load()` in
  `src/main.c`, the file list in `iso.xml`). The small assets (characters, animations, height grid, character
  sheet, splash) stay in the EXE.
- Sound effects: the original's own SE. `tools/make_se.py <extract>` reads STAGE04's VAB bank (`STAGE04.VH`/`.VB`;
  programs 3..16 are the common SE instruments in every stage bank) and the SE sequences in `STAGE04.SET` (the
  pQES songs; songs 1..39 match STAGE01's and STAGE13's 1..16) and writes `src/se.h` (27 sequences: events on
  the 60 Hz frame clock, tone envelopes, sample offsets; numbers only, like `src/tracks.h`, committed) and
  gitignored `build_assets_local/se_bank.bin` (86,176 B of VAG sample bodies, incbin'd into the EXE as
  `se_bank_bin`). Map (ours, from each song's shape): MOVE, OK, BACK, LAY, CHAIN0..15 (chromatic run, one note
  every two dominoes of the falling line), TRICK (arpeggio), CLEAR (the stage's ~4 s multi-channel jingle),
  FAIL, COUNT, BUMP, ARM, GO. `src/main.c` uploads the bank to SPU RAM at 0x4000 at boot (`se_init()`) and plays
  the sequences (`se_play`, `se_tick`, 16 voices round robin) scaled by the SOUND MIXING SE bar: moving,
  confirming and backing in every screen, the 3-2-1 ticks and GO, laying (SE_ARM on a trick pad), the bump, the
  falling chain, the trick cutscene, STAGE CLEAR and GAME OVER. Music on the original is on the XA streams of
  STAGE.STR / COMMON.STR. Earlier notes said mkpsxiso cannot put XA in the image; that is wrong:
  mkpsxiso 2.03 supports `<file type="mixed">` for XA/STR files and PSn00bSDK has `cdrom/cdxa` and
  `mdec/strvideo` examples. BGM and VOICE are still unplayed in this build; music is planned (sequel plan §6).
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
                                                      # writes se.h + se_bank.bin (tools/make_se.py) and splash.bin
cmake -S . -B build -G Ninja -DCMAKE_TOOLCHAIN_FILE=<sdk>/lib/libpsn00b/cmake/sdk.cmake \
      -DPSN00BSDK_TC=<sdk> -DCMAKE_BUILD_TYPE=Release
cmake --build build                                   # build/mr_domino_2.bin + .cue
```

The owner's handheld opens the `.cue` from `roms/PSX`. The build has been booted on this machine with
pcsx_rearmed through `ds/tools/emurun.py` (HLE BIOS): splash, every front-end screen, the five characters on the
select screen, the run on Stage 1 laying with a held button, the lap bump and chain with the gauge and points,
a trick armed and fired, OUT OF DOMINOES -> GAME OVER -> START retry were seen there; the full six-stage clear
is covered by the host test only. Stages 4, 5 and 6 were seen in pcsx_rearmed with a temporary stage-start patch
(card, 3-2-1 and the run laying dominoes; on Stage 5 the walkway loop passes through tree props right in front of
the camera). Sound effects were checked only by the emulator's audio counter (0 nonzero samples with no pad
input, 3,116 with one title confirm, 9,348 after the front end, 28,156 after the front end, laying and pause);
they were not listened to, the build has no music yet, and the RG DS Plus was not checked.

## Testing without a console or the disc

`node ds/tests/test_domino2.js` (from `ds/tests`) compiles the whole engine against stand-in PlayStation
headers in `ds/tests/host/psx/` and stand-in asset blobs in `ds/tests/domino2_host_assets.c`, then plays the
game on the PC: title, menu, OPTION rows, ranking, controls pages, the five characters and their meshes and
animation files, SELECT NUMBER pips, SLOW/FAST, the original rules (run alone, steer, speed, lay and stop, lap bump
into the chain, gap stops the chain, stamina drain and GAME OVER with retry, recover / reset / accel / decel tiles,
trick switch armed and fired), pause, and a scripted player (`bot_pad`) that clears Stage 1 -> ... -> Stage 6
by firing every trick, then the final title with the total kept: 188 checks, 0 failed (also the opening cinema, the menu
rows, the OPTION sub-screens, the trick cutscene start/skip/time-out, the RESTART retry row, and the sound
effects: SPU bank upload, cursor/confirm/lay/chain/trick/clear/countdown key-on calls in the SPU stand-in). The CD-ROM stand-in in `ds/tests/host/psx/` feeds
the same stage files through the engine's `cd_load()` path. It checks the
rules and the screen flow, not the console's pictures or timing. `cc` is the only tool it needs.
