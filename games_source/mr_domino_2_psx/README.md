# No One Can Stop Mr. Domino 2: Back from the Boneyard (mirror)

The main home of this project is the private repo `notarealgamestudio/No-One-Can-Stop-Mr-Domino-2`.
This folder mirrors it so Joy and Freebuff can see the code. Freebuff cannot open the private repo, so the
2026-12-09 front-end and rules work (character select, SLOW/FAST, pause, results, chain tuning) was made
here and must be copied back there.

## What this build is (26 December 2026, sixth build)

`NO ONE CAN STOP / MR. DOMINO 2 / BACK FROM THE BONEYARD` on the title screen. The NOTAREAL splash, then the
original-style front end and six stages played with the real characters and the original's own models, one after
the other: Stage 1 Quick Mart (the shop aisles), Stage 2 ICW Arena (the ring), Stage 3 the Galleria Mall (the
skate concourse), Stage 4 Moonlight Holler Farm (the barnyard), Stage 5 the Military Base (runway and bunkers)
and Stage 6 the White House (the halls and the Oval Office). Clearing Stage 6 ends the game in the Oval Office:
`MR. DOMINO IS PRESIDENT`.

Each stage now names one of the original disc's stage bundles: the level order is new, the bundles are swapped
between the six slots, and the switch names, switch positions, floor-tile layout, intruder patrol, rival names
and card text are new for every level. The 3D floors, props and textures are still the original disc's, so the
course shapes follow the bundle's own floor.

A remake-style build on the original's own assets: the NOTAREAL splash, then the original-style front end and
six stages from the disc played with the real characters, one after the other.

The full study of the original game (ROM tables and code, online sources, and the sequel scope) is in
[`docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md`](../../docs/MR_DOMINO_ORIGINAL_DEEP_DIVE.md). The detailed sequel plan and
improvement roadmap is in [`docs/MR_DOMINO_2_SEQUEL_PLAN.md`](../../docs/MR_DOMINO_2_SEQUEL_PLAN.md) (its §0 lists
what is built and what is still open).

- Splash: NOTAREAL logo, about 100 frames, skippable with START / CROSS / SELECT.
- Title `PRESS ANY BUTTON!`, then the opening cinema once a boot (in-engine, skippable with any pad button),
  the original's beige `NO ONE CAN STOP Mr. DOMINO 2!!` / `NOW LOADING!!` card, rings of light, white flash,
  Mr. Domino rising out of the mist, Mr. Domino on the hills at dusk, the four heroes on their colour bands,
  logo card `GET READY!` (910 frames, `intro_render`).
- Menu: START / CONTINUE (only when a card save has been loaded) / RESTART Xn (dim, cursor skips it while X0) /
  OPTION, with diamonds on both sides and the original's red / white / blue colours (CONTINUE is green).
- OPTION: SCORE RANKING (all six stages with LEFT/RIGHT; each stage shows its 10 default rivals from the ROM's
  tables at `0x80072598` plus YOU, 3 rows at a time, UP/DOWN scroll; rival names for stages 2-6 are placeholders) /
  SOUND MIXING (BGM, SE, VOICE bars; the SE bar is live, BGM and VOICE are stored only) / BUTTON ASSIGN (page 1:
  LEFT/RIGHT picks the lay button ANY FACE / CROSS / CIRCLE / SQUARE / TRIANGLE; page 2: HOW TO PLAY) / OPENING
  (replays the opening cinema; returns to OPTION) / MEMORY CARD
  (CARD 1: SAVE, LOAD, OVER WRITE, FORMAT with an ARE YOU SURE prompt, and the original's messages; "NO MEMORY CARD
  EXISTS IN MEMORY CARD SLOT 1" without a card). X or START picks, TRIANGLE goes back.
- SELECT CHARACTER: the five real 3D characters (own meshes and DMN animation files), front view on the mat.
  Only Mr. and Miss Domino start unlocked; LEFT/RIGHT skip the locked three.
- SELECT NUMBER (0-9 per half; CDEF defaults 2/5, 5/2, 6/6, 1/1, 9/9), SELECT SPEED (SLOW / FAST), stage card,
  3-2-1, run.
- Rules, as in the original: Dom runs round a closed course on his own; LEFT/RIGHT steers, UP/DOWN speed; a face
  button held lays dominoes behind him (88 / 130 / 140 / 150 / 160 / 170 a stage). After a full lap he must bump
  the FIRST standing domino (in its lane); the line falls while he stands still. A gap stops the chain (no game
  over); standing dominoes stay for the next lap. A **hint tile** (cyan) links the chain across a gap to a standing
  domino on it. Each stage has one **intruder** (jama) patrolling a stretch of lane: running into it makes Dom
  stumble for a second, no death.
- Trick switches per stage follow the original's counts: 5 (Stage 1), 7 (Stage 2), 5 (Stage 3), 5 required + 2
  optional (Stage 4), 8 required + 2 optional (Stage 5), 4 (Stage 6). A domino laid on a switch arms it; the
  falling line fires it (lamp lights - gold for required, pale blue for optional; +500 x trick number in one chain;
  the switch's own refund of 70 dominoes) and opens a 110-frame cutscene with the gadget hop. All required tricks
  fired = STAGE CLEAR.
- Scoring and ranks from the ROM: speed points, chain gauge points, trick bonus, clear bonus 2000 less 10 a
  standing domino. Results screen: PLACE (from the stage's ten rival scores), TRICKS n/need, DOMINOES LEFT BEHIND,
  NUMBERS LEFT, `YOU ARE THE BEST IN/ON THE <rank>` from the ROM's 6 x 8 thresholds (`0x800734C4`; TOWN, CITY,
  COUNTY, COUNTRY, U.S., WORLD, EARTH, UNIVERSE), `RANK IN THE <rank>` on a new best, FINAL, NEXT/TOTAL.
  Per-stage best score and best rank are kept.
- Stamina drains while Dom runs and his body darkens; zero = GAME OVER. START spends one of the three continues
  and retries from the stage card; with none left it returns to the title. Up to 32 (NTILE) floor tiles a stage:
  white RECOVER, yellow RESET (wipes line and tricks, keeps score), flickering blue ACCEL / red DECEL, cyan HINT,
  grey STALL (stands still 50 frames), gold DRAG (30% speed for 45 frames), white GOAL (marker; the lap rule is
  the domino bump). Stage 1's 30 are its decoded original cells: 9 accel, 11 decel, 2 stall, 6 drag, 2 goal.
- START pauses with RESUME / RESTART / RETIRE (UP/DOWN picks, X confirms; START resumes, SELECT still goes to the
  title). HUD: PTS, DOM, STAGE, trick lamps, domino power gauge.
- Characters: Mr. Domino and Miss Domino 100% speed; Bruce +8% speed; Pierre -15% speed and faster breath drain;
  D-M-?0 +20% speed and slower breath drain. Unlocks as in the original: Bruce for beating the game, Pierre for
  County on all six stages + beating it, D-M-?0 for U.S. on all six + beating it.
- Save: one 8 KB block file `BASLUS-DOMINO2` on the memory card in slot 1 (`src/save.h`: magic DMN2, version,
  stage, character, speed, lay mode, volumes, continues, unlock flags, per-stage best rank and best score, sum
  checksum) written through the card's own 128-byte sectors (directory frame state 0x51, name at +10, XOR
  checksums; 64 data sectors at block*64). On the console it uses the BIOS card calls (`InitCARD`, `StartCARD`,
  `_bu_init`, `_card_read`, `_card_write`, `_card_info`); the host harness uses an in-memory card.
- The six stages: the real floor tiles, props, texture pages, palettes and character sheet from the owner's disc
  (Stage 2 22112 units with the shelf climb; Stage 3 24416 units with the raised room floor; Stage 4 16000;
  Stage 5 20832; Stage 6 16224). Courses, switch positions and intruder positions are still ours, apart from
  stage 1: `tools/overlay_dis.py` decodes the stage overlay `STAGEnn.BIN` (header, switch cells, floor boards,
  tile cells, props, actors, start, lane grid, camera-rail anchors; `--check`, `--json`, `--world`, `--tiles`,
  `--selftest`), and stage 1 now starts at the original's start (-1250, 0, -1750), puts its 5 switches at the
  decoded cells, all 30 of its tile cells (T1 s/lat) and its 24 scenery props at the overlay's world points
  (`scenery`: x, y, z, model, angle, variant; stages 2-6 hold their own lists too: 31, 38, 51, 33, 34 props;
  `draw_world()` draws them with the stage's prop file; the angle is `angle * 4096 / 360` as in the original,
  checked against the original's live prop records). The tile number is cell bits 19..22: 1 = accel, 2 = decel, 3 = stall (walker stops about 50 frames;
  the handler zeroes the pending/banked chain points 0x3ff4/0x3ffc), 14 = drag (about 30% speed for about 45
  frames), 15 = goal (the original's lap end: stop, fade, restart at the start cell; a marker in our rules),
  all measured from the original's frame trace; the 8 overlay anchors are the camera rail, not tiles.
  `overlay_dis.py` also decodes
  STAGE02..06.BIN (`--check` OK for all six: switches, floor boards, tile cells, props, actors, start, lane
  grid); their headers differ (scores only for stages 1, 3, 4; STAGE05 has no header stubs; STAGE06 tile values
  6/7/8 are not decoded), the board origins are measured for stage 1 only, and the actors are animated prop ids,
  not the obstacle. The obstacle (jama) code in STAGE01 is a task of 4 slots (speed 370, shown position 0x800d61a8);
  measured in the original: it walks 1950..2150 in 100-unit legs of 7 steps (one step every 2 frames, 100 units
  in 14 frames), holds 16 frames at 2050 and at 1950, and moves only while the walker's board cell is within
  100 units. The stage intruder positions still stay ours. A board
  cell is 100 units wide, `world_x = X0[map] + 100*col`, `world_z = Z0[map] - 100*row`, with the 11 map origins
  in `BOARD_ORIGINS` (measured from the original in pcsx_rearmed; a lap with D-pad LEFT / RIGHT steering visits
  every map). The switches are (s, lat) 2496/100, 6272/50, 8480/50, 12800/75, 15200/281 on the course; the
  intruder position is still ours. The stage data lives in `stages/stage01.json`..
  `stage06.json` (card text, loop, assets, props, tricks, tiles, intruder, ranks, rivals); `tools/make_track.py`
  builds `src/tracks.h` from the JSON loops and `tools/stage_data.py` builds `src/stages.h` (STAGES, STn_GAD,
  STn_TILE, STn_SCEN, OBS, RANK_THR, RIVAL_NAME, RIVAL_SCORE, RANKWORD). Both validate the JSON and both have
  `--check`, which the host test runs (together with `overlay_dis.py --selftest`).
- Stage data, asset loading (textures, palette, floor `FLRn.BIN`, props `PRPn.BIN`, height grid / `T2_Y`..`T6_Y`
  from `src/tracks.h`), VRAM layout and the disc folders `STG4/`..`STG6/` are as before.
- Sound effects: the original's SE bank on SPU (27 sequences, 29 samples, 86,176 B at 0x4000), scaled by the SE
  bar: menu, countdown, lay, arm, bump, chain scale, trick, STAGE CLEAR, GAME OVER. Music (the original's XA
  streams) is not in the build yet; mkpsxiso 2.03 CAN carry XA/STR (`<file type="mixed">`) and PSn00bSDK has the
  `cdrom/cdxa` and `mdec/strvideo` examples, so music and movies are planned (sequel plan §6).
- All text is the original-style 5x7 block font with outline (`GFONT`, `big_text`, `mat_bg`, `front_logo`).

The real-asset disc is the owner's private copy (it carries the original's models, textures, animation and
splash): `downloads/private_real_build/mr_domino_2.bin` + `.cue` in the workspace, gitignored, never in the repo
or a ROM pack. Without the disc assets only the host test (`ds/tests/test_domino2.js`) builds.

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

The owner's handheld opens the `.cue` from `roms/PSX` with the PlayStation core (pcsx_rearmed).

What was checked in pcsx_rearmed (HLE BIOS) on 25 December 2026, second build: boot, splash, title, the opening
cinema, menu (START / RESTART X0 / OPTION), OPTION, SCORE RANKING on Stage 1 and Stage 2 with LEFT/RIGHT, BUTTON
ASSIGN, MEMORY CARD on the emulator's card (CARD 1, FORMAT confirmation, SAVE -> DATA EXISTS ON MEMORY CARD with
LOAD / OVER WRITE / FORMAT, LOAD, and the menu then showing CONTINUE). Earlier builds showed the five characters,
the run on Stage 1, a trick cutscene, GAME OVER retry and Stages 4-6 from temporary patches. Not checked: the
new rules in the emulator beyond what the host test covers (ranks on the results screen, hint link, intruder,
continues, unlocks), sound by ear, a real memory card on the RG DS Plus, save persistence across emulator runs
(HLE card is in memory), and the full six-stage clear (host test only).

## Testing without a console or the disc

`node ds/tests/test_domino2.js` (from anywhere) compiles the whole engine against stand-in PlayStation headers
in `ds/tests/host/psx/` and stand-in asset blobs in `ds/tests/domino2_host_assets.c`, then plays the game on the
PC: title, opening, menu (with and without CONTINUE), OPTION rows, per-stage ranking, the lay-button assignment,
the five characters and their meshes and animation files, locks and unlocks, character traits, SELECT NUMBER pips,
SLOW/FAST, the original rules (run alone, steer, speed, lay and stop, lap bump into the chain, gap stops the chain,
hint link, stamina drain, GAME OVER and continues, recover / reset / accel / decel tiles, trick switches armed and
fired, per-stage trick counts, optional switches, intruder stumble), the ROM rank ladder and placing, results
values, the pause menu rows, and a scripted player (`bot_pad`) that clears Stage 1 -> ... -> Stage 6 by firing
every trick, then the final title with the total kept. It also tests the save block (pack, checksum, unpack), the
memory-card format/directory/checksums, the card menu (FORMAT -> SAVE -> LOAD), the CONTINUE flow, the OPTION
OPENING replay, that `src/tracks.h` and `src/stages.h` match the stage JSON files (two generator `--check`
  runs) and that the overlay decoder passes its selftest: 297 checks, 0 failed. The CD-ROM stand-in in `ds/tests/host/psx/` feeds the same stage files through the engine's `cd_load()`
path. It checks the rules and the screen flow, not the console's pictures or timing. `cc` is the only tool it
needs.
