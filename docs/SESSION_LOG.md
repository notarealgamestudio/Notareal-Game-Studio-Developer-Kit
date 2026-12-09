## 2026-12-09 (night, after the ROM pack question) — Freebuff — ICW ROM rebuilt and the pack updated
Owner: "it should be in the nr rom folder within the GitHub". Right: `releases/NOTAREAL_ROMS.zip` -> `NR_ROMS/` already held
`Nintendo_DS/icw_wrestling.nds` (2026-12-08) and the full ICW source under `NR_ROMS/Source/icw_wrestling_ds`, including the
`rom/Makefile` the mirror lacks.
Built ICW here: unpacked that tree to /tmp/icwbuild, copied the newer `house.c`, `theme.c` and `icw.h` from
`ds/icw_source`, built `arm7` (BlocksDS) and then `rom`, which linked to `icw.nds` (1,837,444 bytes, header HOMEBREW,
arm9 entry 0x2000800 as before) with no errors. No emulator, so it is unplayed.
Updated `releases/NOTAREAL_ROMS.zip` in place: new `icw_wrestling.nds`, `tony_soprano_pro_skater.nds`,
`somari_maker.nds` and `tony_soprano_pro_skater.z64`, the three newer ICW source files, and a rewritten `NR_ROMS/STATUS.md`
that says what changed and that nothing was run. 866 entries, archive tests clean, 41,260,432 bytes.
Also added the ICW ROM to the quick download (`downloads/Notareal_ROMs_2026-12-09.zip`, now 1,211,794 bytes, four ROMs)
and to `ds/artifacts/icw_wrestling/icw_wrestling.nds`.
Not checked: the rebuilt ICW ROM was never booted, so the Jabroni Hawk changes and the new pick-ups are unverified.
## 2026-12-09 (late night) — Freebuff — Somari Maker: all eight Mario Maker features
Owner: "do all 8 then let me know what we can do after that to improve the look of the game".
Built in engine/maker2d (mk_art.h, mk_game.h, main.c):
1-2. Clear conditions. Slot.pad was already two spare bytes in the 24-byte header, so `win` (SPECIALSlot byte 6) holds a
preset index into CONDS[8] with no save-format change. `cond_met()`/`cond_text()` in mk_game.h gate the goal and print
what it still wants; counters are `P.coins`, `p_kills` (en_die + boss_hit), `p_hits` (p_hurt), `p_doors` (open_doors).
3. Tap-again variants on the O_ALT (32) bit of the o layer: fast conveyor, tall burner, high spring, warp-to-sub-area.
has_alt() lists the items, paint() flips the bit on a second tap.
4. Sub area: SUB/PSUB Slots + `area_toggle()` swaps W with SUB so every tool keeps working; do_save stores the main in
S[sel] and the sub in a new XS[NSLOT] block written after the eight slots (old .sav files still load). Play keeps the
other area in p2t/p2o; do_warp calls pg_area() which swaps the layers, rescans (area_scan, split out of spawn_level) and
puts the hero on the pipe at the other side.
5. Play from here was already there (X + toolbar); it now starts at the middle of the screen and the top bar says so.
6. STAMP (4x4 copy then paste) and FILL (row to the end) as two new toolbar buttons, toolbar shrunk to 11 x 23 px.
7. COURSE panel now has eight rows (theme, style, timer, scroll, length, name, WIN, AREA).
8. intro_t: a 160-frame card with course name, theme, condition and hero; play is paused and A/touch starts.
Checked: `make` in ds/engine/maker2d exit 0; ROM rebuilt 512,380 bytes; `test_somari_maker` 41/0 with seven new checks;
`test_kit` 50/0; `test_build_stamp` 14/0 after rebuilding the studio page and launcher bundles.
Not checked: **nothing was run**. No DS emulator here, so conditions, the sub-area warp, variants, stamp/fill and the
card have never been seen. The riskiest piece is the sub-area swap, because it re-scans the level while the hero is alive.
## 2026-12-09 (night 4) — Freebuff — Somari Maker: SONICHU's spark, and the Mario Maker plan
Owner: the spark move must damage every enemy on screen and be usable once a level; hero B is SONICHU, a Sonic/Pikachu
hybrid; and what would make the maker feel more like Mario Maker?
Built: `do_spark()` in `engine/maker2d/source/mk_game.h` + `P.spark` (set to `phero == 1` in `spawn_level`, so SOMARI has
none) + the R-key trigger in `p_update`. It clears every enemy whose centre is inside the camera window (bosses take one
hit, items and off-screen enemies are left alone), throws 56 bolt particles across the view, flashes the top screen white
for six frames, plays the boss sting and says SPARK! SCREEN CLEAR. HUD `SPARK 1`/`SPARK 0`, bottom screen `R: SPARK - ALL
ENEMIES ON SCREEN, ONCE`, and the level menu now prints each hero's traits under the hero button. The name SONICHU was
already in `hname[2]`, so nothing was renamed.
Docs: `ds/docs/SOMARI_MAKER.md` gets the hero/spark bullet and a ranked `Next: the Mario Maker feel` section (clear
conditions, goal that says what it wants, tap-again variants, sub-area warps, play-from-here, copy/paste and fill, one
course panel, intro card). None of those are built.
Checked: `make` in ds/engine/maker2d exit 0, ROM rebuilt 508,284 bytes, `test_somari_maker` 34/0 (new spark check),
`test_kit` 50/0, `test_build_stamp` 14/0 after rebuilding launcher/studio.html and launcher/desktop/launcher.cjs.
Not checked: **the ROM was not run**, so the spark has not been seen, and the flash length, the particle count and the
boss damage (one hit) are judgement calls for the handheld.
## 2026-12-09 (night 3) — Freebuff — Somari Maker: the loops are real Sonic loops now
Owner: "make sure the loops in somari maker work like sonic games".
Cause: `loop_step` in `engine/maker2d/source/mk_game.h` only went HALF way round (`P.lang >= 32768` = pi), riding up one
side of a 34 px circle, and then it set the hero down on the floor with a jump. The entry also snapped him 7 px up, the
circle was not centred on the 64 px ring art, and speed only ever decayed.
Fix: one full turn (`LOOP_FULL 65536`), circle centre `floorY - LOOP_R` and radius 26 so the feet trace the inside of the
ring and the entry is continuous at the floor; angle per frame `lspd*41/LOOP_R` so the arc matches the speed he came in
with; speed is lost up the near side (`lspd -= lspd>>7`) and gained down the far side (`+= 20`); the exit puts him on the
floor on the far side, still rolling, at the speed he left the loop with; stalling near the top now says TOO SLOW and
drops him out. sinLerp/cosLerp get a folded half-turn angle so nothing reads past the end of the table. The hero is
drawn as the spin ball through the loop, as before.
Files: ds/engine/maker2d/source/mk_game.h, ds/tests/test_somari_maker.js (new loop check; the ice check still wanted the
old friction 0x04 the engine no longer uses - set to 0x03), ds/docs/SOMARI_MAKER.md.
Checked: `make` in ds/engine/maker2d exit 0 (only long-standing indentation warnings), ROM rebuilt 506,236 bytes,
`test_somari_maker` 33/0, `test_kit` 50/0, `test_build_stamp` 14/0 after rebuilding launcher/studio.html and
launcher/desktop/launcher.cjs from editor/build_editor.py.
Not checked: **the ROM was not run** - no DS emulator here - so nobody has seen the loop. The maths says one full turn
at 52 px across; what to look at on the handheld is whether the ball stays inside the ring art and whether a loop in a
built level is still easy to enter at running speed.
## 2026-12-09 (night 2) — Freebuff — Tony Soprano Pro Skater (DS): the ramp on top of a ramp on North Caldwell
Owner: on North Caldwell the ramp before the S is on top of another ramp and is hard to use.
Cause: the tall spine at (0,12) (x -6..6, z 8.4..15.6) and the DRIVEWAY GAP kicker (x -1.4..1.6) shared the same ground.
Fix: the gap moved to x 9.4..12.8; the box test also caught the deli alley gap clipping a Satriale's ramp and the vert and
truck yard gaps on spines at Bada Bing and Waste Management, so all four were moved clear.
Checked: no overlap in the box test, `make` exit 0, both ROMs rebuilt with `verify: ok`, five DS tests pass. Not played.
Files: ds/engine/skate3d/source/skate3d.c, ds/docs/TONY_SOPRANO_SKATER_FIXES.md (Follow-up 11).
# Session log (newest first)

Every Claude or Freebuff session adds one entry at the top, in the format in `docs/COORDINATION.md` §4.

## 2026-12-09 (end of day) — Freebuff — Jabroni Hawk gets the skate fixes, and cigarettes and energy cans as pick-ups
Owner: use the Tony Soprano work to improve Jabroni Hawk in the ICW game, and change its gabagool to Marlboro Red packs
and Monster Energy cans. Note from the log: the ICW build's skate part runs `skate3d.c` (entry `skate_icw`), and the old
floor-game minigame is `ds/icw_source/house.c`; both were changed.
Done in `house.c`: damped grind balance (it had none), a wider snap, 8 grinds with UP/DOWN switching, `ln_air` so a grind
lines into the next trick instead of `land()` banking every time, a real quarter-pipe pump, a launch that needs speed, vert
hang gravity, 13 grabs (second set on R), 14 air flips with R and L variants, ground BONELESS / NO COMPLY / FINGERFLIP, and
PERFECT / SLOPPY landing grades. **Pick-ups:** six a run, three Marlboro Red packs (white box, red lid, chevron) and three
Monster cans (black, green claw, silver top), 300/250 points, +2,000 for all six, HUD `SMOKES/ENERGY n/6` and a message per
pick-up.
Done in `skate3d.c`: the pick-up set is a build switch. `-DPICK_STYLE=1` gives the ICW build six pick-ups drawn as three
cigarette packs and three cans (word `PICK-UPS`); default stays five gabagool slices for Tony Soprano.
Files changed: `ds/icw_source/house.c`, `ds/engine/skate3d/source/skate3d.c`, `ds/docs/ICW_FIXES.md` (§5), rebuilt
`nr_skate3d.nds` and the two campaign ROMs.
Commands and results: `arm-none-eabi-gcc -fsyntax-only -D__NDS__ -DARM9` on `house.c` and on `skate3d.c -DPICK_STYLE=1` -
no errors or warnings; `make` in `ds/engine/skate3d` exit 0; `node tools/build_soprano.js` -> 553,340 bytes, `verify: ok`;
`test_skate_pro` 24/24, `test_skate_levels` 45/45, `test_kit` 50/50, `test_build_stamp` 14/14.
Not checked: the **ICW game itself was not built or run** - its Makefile and the private repo are not here - so the house
minigame, the new items and the balance are unplayed. Nothing was seen on a screen. The ICW build must pull `skate3d.c`
with `-DPICK_STYLE=1` to get the cigarettes and cans in its skate mode.
## 2026-12-09 (late) — Freebuff — Tony Soprano Pro Skater (DS): 55+ moves, textured walls, ground detail
Owner: as many moves as the console can do, make it feel like a real skating game, and give it a realer look. Same
engine, `ds/engine/skate3d/source/skate3d.c`.
Done: **moves** up to 55+ named - 14 air flips (new HOSPITAL FLIP), **13 grabs** (a second set on R: JAPAN AIR, STIFFY,
CHICKEN SALAD, CRAIL), 10 rail grinds, 4 lip tricks, 4 specials (new SATELLITE AIR in a vert air), manuals, revert,
wall ride/plant, wallie, ollie/nollie, spins to 900. **Landing grade:** PERFECT LANDING (+120) or SLOPPY (+15) from the
board angle and spin error the engine already measured, so a clean line out-pays a lucky one. **Graphics:** the asset
library's WALL texture (never used by this engine) is now on the plaza walls - 3 quads, tiled every 1.6 m - and the
floor gains 17 detail quads (7 oil stains, 10 cracks) on top of the existing LAND tiles, skyline and ramp plywood.
Vertex cost about 80 of 6144.
Files changed: `skate3d.c`, `ds/docs/TONY_SOPRANO_SKATER_FIXES.md` (Follow-up 10), rebuilt `nr_skate3d.nds`,
`artifacts/tony_soprano_pro_skater/glorified_crew.{nds,z64}`, `launcher/studio.html`, `launcher/desktop/launcher.cjs`.
Commands and results: `make` exit 0; `node tools/build_soprano.js` -> 553,340 bytes, `verify: ok`; new move names are in
the ROM; the seven skate/kit/stamp suites pass; `editor/build_editor.py` + esbuild rebuilt the shipped page.
Not checked: **not played, and the new textures were not seen.** No DS emulator here, so the brick scale and the stains
are unviewed; if the asset library has no WALL texture the walls stay flat colour. DS only - N64 and Sk3 unchanged.
## 2026-12-09 (night) — Freebuff — Tony Soprano Pro Skater (DS): five more moves, the vert pump
Owner, straight after the previous commit: the moves are still lacking and the vert ramps still work wonky. Same
engine, `ds/engine/skate3d/source/skate3d.c`.
Done: **the vert pump was inverted** (`crouch && up < 0` paid speed for rolling back out instead of for the climb, now
`up > 0`), **the lip launched at any speed** (now needs `spd > 0.05`, below that you roll onto the deck), **the deck edge
halved your speed** (0.5 -> 0.9), **the air was short** (vert gravity 0.0075/0.0045 -> 0.0068/0.0042, launch gain
`spd*1.1` cap 0.26 -> `spd*1.35` cap 0.28, landing gives back 0.0014 per air frame), and **the air drifted sideways**
(`fx*spd*0.4` -> 0.22). Moves: LIPSLIDE, FEEBLE GRIND, NOSEPICK, INWARD HEELFLIP, VARIAL KICKFLIP; rail/lip/special
indices renumbered to 0..9 / 10..13 / 14 and the trick list is 21 rows.
Files changed: `skate3d.c`, `ds/docs/TONY_SOPRANO_SKATER_FIXES.md` (Follow-up 9), rebuilt `nr_skate3d.nds` and
`artifacts/tony_soprano_pro_skater/glorified_crew.{nds,z64}` (the data did not change; the N64 engine has neither fix).
Commands and results: `make` exit 0, `node tools/build_soprano.js` -> 552,316 bytes, `verify: ok`; the five new move
names are in the ROM; `test_skate_levels`, `test_rom_markers`, `test_skate_pro`, `test_skate_thps`, `test_fixes`,
`test_kit` and `test_build_stamp` all pass.
Not checked: **not played.** No DS emulator here, so the pump, the launch threshold, the longer air and the new tricks are
in the binary, not felt. If vert still reads wrong the numbers to hand-tune are the pump rate, the launch gain, vert
gravity and the per-level `qh` (2.2 / 3.0 m over a 4.2 m transition).
## 2026-12-09 (evening) — Freebuff — Tony Soprano Pro Skater (DS): moveset, grinds, gabagool
Commit: this commit on main
Owner report (from the RG DS Plus): the move set is too small, gabagool is everywhere (5 a level), grinding feels
mechanical and does not lead into other tricks, and it should play like a skating game. Build: **DS**.
**Why the moves felt small: the trick list was wrong.** `TRICK_LINES` said B = kickflip and Y = grab; the engine and
the American Sk8land layout are B crouch/ollie, Y flip, A grab, X grind, L manual, R revert. The bottom-screen list
(and the seven coach cards in `ds/kit/nrkit.js` and the engine defaults) now use the real pad, and the list has 18
moves in two columns instead of 12 rows.
Done, all in `ds/engine/skate3d/source/skate3d.c`:
- **More tricks.** Air flips on R+Y: LASER FLIP, 360 HARDSPIN, FINGERFLIP. Ground flips on R+Y: BONELESS, NO COMPLY,
  FINGERFLIP. Grabs 6 -> 9 (MUTE, BENIHANA, CROSSBONE). Grinds 4 -> 8 (SMITH, HURRICANE, CROOKED).
- **Grinding.** The snap window is wider (1.84 m, -1.2..+1.9 m high), the balance drifts less and LEFT/RIGHT corrects
  harder (bail at 1.8, not 1.3), UP/DOWN on a rail steps to the next grind, and B presses as well as releases to ollie
  out.
- **Transitions.** New `ln_air`: leaving a grind, manual or revert opens a 30-frame landing window instead of 14 and an
  ollie in it does not bank the combo (every plain landing used to bank). Grind -> ollie -> flip/grab/manual is one line.
- **Gabagool 18 -> 5**, as one trail down the middle of the run with a nudge out of blocks, instead of a ring round the
  park plus one over every rail and ramp.
Files inspected: `ds/engine/skate3d/source/skate3d.c`, `ds/engine/skate3d/Makefile`, `ds/tools/build_soprano.js`,
`ds/kit/nrkit.js`, `ds/docs/TONY_SOPRANO_SKATER_FIXES.md`, `ds/tests/test_skate_{pro,levels,thps}.js`, `docs/EMULATORS.md`.
Files changed: `skate3d.c`, `ds/kit/nrkit.js` (coach pad labels), `ds/docs/TONY_SOPRANO_SKATER_FIXES.md` (Follow-up 8),
rebuilt `ds/engine/skate3d/nr_skate3d.nds`, `ds/artifacts/tony_soprano_pro_skater/glorified_crew.{nds,z64}`,
`ds/launcher/studio.html`, `ds/launcher/desktop/launcher.cjs` and `ds/dist/notareal_studio.html`.
Commands and results: BlocksDS installed again through the Wonderful bootstrap into `/tmp/bd/x` (`wf-pacman -Syu
wf-tools`, `wf-config repo enable blocksds`, `wf-pacman -S blocksds-toolchain`; ~732 MB, `/tmp` again so it is lost on a
reset) - `make` in `ds/engine/skate3d` exit 0; `node tools/build_soprano.js` -> `glorified_crew.nds` 552,316 bytes
(was 545,148) and `glorified_crew.z64` 2,101,248 bytes, both `verify: ok`; `test_skate_levels`, `test_rom_markers`,
`test_skate_pro` (24/24), `test_skate_thps`, `test_fixes`, `test_kit` (50) and `test_build_stamp` (14) all pass.
Not checked: **the ROM was not played.** There is still no DS emulator here (the DeSmuME core needs `libGL.so.1`), so the
grind feel, the balance, the UP/DOWN switch, `ln_air`, the new tricks and the five-slice trail are in the binary, not
seen. The N64 ROM got the same data but not the new moveset; the studio page's Sk3 engine is unchanged.
Next task: the owner plays `glorified_crew.nds` on the RG DS Plus (`roms/NDS`) and reports the grind feel.
## 2026-12-09 (later still) — Freebuff — WP-9.1 Mr. Domino 2: the PlayStation tools, and the console build
Commit: this commit on main
**Why the disc data is missing here:** the 2026-12-08 entries above say the ripped assets stay LOCAL in
`/tmp/dom/disc`, never committed - and `/tmp` does not survive between sessions. This machine now has the
rippers (`ds/tools/psx_rip/{tmd,dmn,th4,vram,texview,stage_top,export_art}.py`) and the notes on every file,
but no disc and no extracted folder: a search of the repo finds no `.TMD`, `.DMN` or `.TH4` file, and `/tmp/dom`
is gone. So the data gap is not a missing hand-off from Claude to Freebuff; it is the price of keeping the rip
out of Git. Any future session should start by asking the owner to attach `CHARA/`, `STAGE01/` and `STAGE13/`
or his own disc image, then run `python3 tools/export_assets.py <dir>`.
**Owner correction, same day:** "Phat Tony's Casino" is the first game's Stage 1, not a sequel stage. The title
screen printed it because plan §6's stage table listed it as stage 1; that table was really describing the first
game's six places. The line is gone from the title screen (frame: `shots/domino2/psx_title.png`, title only), the
plan now says plainly that none of the first game's six places is a sequel stage, and stage 1's theme is left for
the owner to pick rather than invented here.

Files inspected: `games_source/mr_domino_2_psx/{CMakeLists.txt,iso.xml,system.cnf,src/main.c}`, `ds/tools/emurun.py`, `ds/tools/emusetup.py`, `docs/EMULATORS.md`, PSn00bSDK 0.24's `lib/libpsn00b/cmake/*.cmake` and `share/psn00bsdk/examples/beginner/hello`.
Files changed: new `games_source/mr_domino_2_psx/tools/stub_assets.py`, `CMakeLists.txt` (incbin anim_1..anim_5), `src/main.c` (HUD through FntSort, buffer/layout matching PSn00bSDK's own example), `README.md`, `docs/EMULATORS.md`, `ds/kit/nrknowledge.js` (2 entries), plan files.
Done: **installed PSn00bSDK 0.24** (the 79 MB prebuilt Linux zip: mips toolchain, libraries and mkpsxiso) into `/tmp/psx`, and `cmake` + `ninja` from pip, so a PlayStation build is possible here now. The engine **compiles for the real console** (`mipsel-none-elf-gcc ... -ffreestanding`, only indentation warnings). The **disc image builds**: `python3 tools/stub_assets.py` writes stand-in assets in the exporter's formats, `cmake --build build` links `mrdom2.elf`/`mrdom2.exe` and mkpsxiso writes `build/mr_domino_2.bin` + `.cue` (2,991,744 bytes).
Two real bugs found by doing it: the CMake file only incbin'd `anim_1`, so the link failed once the character select loaded all five animation files — all five are listed now; and the HUD was drawn outside the frame (FntFlush with FntPrint), which PSn00bSDK's own example replaces with `FntSort` into the frame's ordering table. The HUD is rebuilt that way, and the draw/display areas now match per buffer as the example does.
Then the disc was **seen running**: Beetle PSX wants the console BIOS (`Firmware is missing: scph5501.bin`),
so `tools/emusetup.py` now maps PlayStation to **pcsx_rearmed**, which has an HLE BIOS.
`shots/domino2/psx_title.png`, `psx_select.png` and `psx_race.png` are real frames of this build: title,
character select, SPEED SLOW/FAST and the race, in that order.
Two faults the console frames showed: the debug font is far wider than 8 pixels a character (12 characters
of the SDK's own `hello` cover 180 pixels), so every long line ran off both edges - the strings are shorter
now and centring uses 16 pixels a character, which puts the title, `MR. DOMINO 2` and `PHAT TONY'S CASINO`
on screen; and the 3D view is still wrong: the frame is a dark surface with no runner and no dominoes in
sight, which with stand-in (not-art) assets could be the camera or the missing art.
Not finished / not verified: the world view above; the real game still needs the owner's disc files.
Commands and results: `mipsel-none-elf-gcc -ffreestanding -fno-builtin -nostdlib -msoft-float -march=r3000 -G0 -O2 -c src/main.c` → object built, no errors; `cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=.../sdk.cmake -DPSN00BSDK_TC=...` then `cmake --build build` → `Total image size: 2991744 bytes`; `emu_fe mednafen_psx_libretro.so mr_domino_2.cue 300` → `core[1]: Firmware is missing: scph5501.bin`; `cd ds/tests && node test_domino2.js` → 48 pass, 0 fail.
Limits, risks, assumptions: the stub assets are shapes and stripes, never the game's art; they only prove the pipeline. The owner's disc must supply `STAGE01/{C01,O01}.TMD`, `STAGE01/{B0100,B0101,B0102,B0109}.TH4`, `STAGE01/PALET01.BIN`, `STAGE13/{C13.TMD,B1305.TH4}` and `CHARA/DOMINO01-05.DMN`.
Next task: the owner's disc files, build the real `.cue`, then play it on the RG DS Plus; or a `scph5501.bin` dump so the test can boot here.
## 2026-12-09 (night) — Freebuff — WP-9.1 Mr. Domino 2: Phase A front end, chain rules, and a way to test a PSX game here
Commit: this commit on main
Files inspected: `games_source/mr_domino_2_psx/{src/main.c,src/tracks.h,tools/export_assets.py,README.md}`, `docs/MR_DOMINO_2_PLAN.md`, `docs/SESSION_LOG.md`, `ds/tests/{kart_lap_dump.c,test_kart_laps.js}`, `ds/tests/host/{libdragon.h,nds.h,snes.h}`.
Files changed: `games_source/mr_domino_2_psx/src/main.c` (game_init/game_frame split, character and speed select, pause, results, chain and pickup tuning), new `ds/tests/host/psx/{psx_host.h,psxgpu.h,psxgte.h,psxapi.h,psxpad.h,inline_c.h}`, new `ds/tests/domino2_host_dump.c`, new `ds/tests/domino2_host_assets.c`, new `ds/tests/test_domino2.js`, `games_source/mr_domino_2_psx/README.md`, `ds/kit/nrknowledge.js` (3 entries), `docs/MR_DOMINO_2_PLAN.md`, plan files, rebuilt `ds/launcher/studio.html` and `ds/launcher/desktop/launcher.cjs`.
Done: **Mr. Domino 2 phase A is finished in the code.** The title screen now goes to the original's **five-character select** (each character uses its own mesh and its own `CHARA/DOMINO0n.DMN` animation; the exporter already wrote all five), then the **SLOW/FAST** screen, then the 3-2-1. START pauses during a run and the results screen now carries the original's wording (place, tricks, DOMINOES LEFT, final points). A trick pad and a domino box can be reached from the racing line (`PICK_SIDE` 150), so a straight lap collects all seven boxes (88 + 7x40 = 368 dominoes for a 254-domino lap) instead of running dry.
Rules fixed: the chain now takes about 8-10 frames a domino (FALL_NEXT 460, CHAIN_GROW 46) against 4.8 for a SLOW runner, so a player who keeps laying stays ahead; a gap over MAXGAP 150 is a real gap; reaching the end of the line is now reported correctly as caught / out of dominoes / chain stopped (four fail reasons) instead of calling a stall a broken gap; and **every falling domino now animates to flat** — the old loop only animated four of them, so the line froze half-tipped behind the chain. The finale uses CHAIN_FINALE_GROW 320 so the last stretch of line topples in seconds rather than half a minute.
New test harness (the point of the session): `ds/tests/host/psx/` is a stand-in for PSn00bSDK's `<psxgpu.h>`, `<psxgte.h>`, `<psxapi.h>`, `<psxpad.h>` and `<inline_c.h>`, so the whole PSX engine compiles and runs on this PC with no toolchain and no emulator. `ds/tests/domino2_host_dump.c` boots it, writes the pad the way the console does, and drives real frames through `game_frame()`; `ds/tests/domino2_host_assets.c` supplies stand-in asset blobs in `tools/export_assets.py`'s formats (the owner's disc is not in the repo).
Commands and results: `cd ds/tests && node test_domino2.js` → **48 pass, 0 fail** (boot and title text, select wrap, each character's mesh and animation, SLOW/FAST, a full lap at SLOW and at FAST with FAST quicker, pause freezes the runner, gap/caught/out/stopped fail reasons, a trick pad arming and firing, results text, every domino flat, return to title). Same harness under `-fsanitize=address,undefined` → no errors. `node tools/gen_taskboard.js` OK.
Not verified: **the PlayStation build.** There is no PSn00bSDK on this machine and the owner's disc assets are not here, so `main.c` was never built for the console or opened in pcsx_rearmed, and nothing was seen on the RG DS Plus. The harness checks rules and screen flow with stand-in art, not the game's look, sound or frame rate. The work is in this repo's mirror `games_source/mr_domino_2_psx` because Freebuff cannot open the private repo; it has to be copied back to `notarealgamestudio/No-One-Can-Stop-Mr-Domino-2`.
Limits, risks, assumptions: the chain speed and the placing table are our numbers, not decoded from the original — the plan still asks the owner to say whether it feels like the original. Phases B-G (sound, front-end art, stage tools, six new stages, movies, polish) are untouched.
Next task: copy this into the private repo, build the ISO with PSn00bSDK and the owner's disc, and play a lap on the RG DS Plus; then phase B (original music and SFX through the ripped VAB/SEQ banks).

## 2026-12-09 (evening) — Freebuff — WP-7.10/7.11 Somari Maker: the level 5 boss wall, and the hero the owner asked for
Files inspected: `ds/engine/maker2d/source/{mk_levels.h,mk_game.h,mk_art.h,mk_atlas.h,mk_draw.h,main.c,nrg.h}`, `ds/tools/{gen_maker_art.py,build_somari_maker.js,makerbot.py,dsrun.py}`, `ds/kit/nrmaker.js`, `ds/library/somari_maker/sprites_*.png`.
Files changed: `ds/tools/gen_maker_art.py` (hero A redrawn, palette, font lookup), regenerated `ds/engine/maker2d/data/art.bin` + `source/mk_atlas.h`, `ds/artifacts/somari_maker/somari_maker.nds` (hero art patched in), `ds/engine/maker2d/source/mk_levels.h` (boss arch), `mk_game.h` (speed/grip), new `ds/tools/maker_level_audit.py`, `ds/kit/nrknowledge.js` (2 entries), plan files.
Done: **level 5 bug found and fixed in the generator.** `gen_level()` put the boss-arena marker at column `len-33` from row 4 to row 9; rows 10-11 are the floor, so it sealed the corridor — the hero (jump 64 px) could neither pass nor jump over it, on **every boss level (5, 10, …, 40)**. The arch now stops at row 7 and rows 8-9 are open as a doorway. New `ds/tools/maker_level_audit.py` rebuilds all 40 campaign levels from the generator's rules and reports sealed columns: with the old wall it names levels 5,10,15,20,25,30,35,40; after the fix it reports none (exit 0). A host compile of `mk_levels.h` with stubs showed rows 8 and 9 open at `len-33` on levels 5, 10 and 40.
Also done: **the owner's hero look.** Hero A is now a plumber with blue overalls (bib, white buttons), a red shirt and sleeves, a red cap with a white badge, brown hair, white gloves and red shoes with a white cuff, plus a blue spin ball. The art was regenerated, a 144x16 nine-pose sheet was cut from the atlas, and the prebuilt ROM was patched with it through the existing MKH9 route (`node ds/tools/build_somari_maker.js --heroA …`): `artifacts/somari_maker/somari_maker.nds` (504,188 bytes) now holds section MKH9, name SOMARI, with 1,804 opaque hero pixels and **0 mismatches** against the atlas frames; hero B is untouched.
**Then the owner said yes to the DS toolchain, and the game was rebuilt.** BlocksDS 2.0.2 was installed without root: the Wonderful Toolchain bootstrap (`wf-bootstrap-x86_64.tar.gz`) unpacked into `/tmp/bd/wonderful`, `wf-config repo enable blocksds`, then `wf-pacman -S blocksds-toolchain` (ARM gcc 16.2.0). A source build was tried first and abandoned (xPack gcc has no `uchar.h` and its newlib lacks `FDEV_SETUP_STREAM`, so libnds cannot build with it). Build: `cd ds/engine/maker2d && BLOCKSDS=/tmp/bd/wonderful/thirdparty/blocksds/core` + the ARM bin on PATH + `make` → **`nr_maker2d.nds`, 506,236 bytes** (old ROM 504,188), only the two pre-existing `sprintf` overflow warnings. `artifacts/somari_maker/somari_maker.nds` was replaced with the new engine ROM, so the new hero art, the boss doorway and the new movement are all in it, and the grown hero now uses the atlas' own 16x28 frames instead of a stretched 16x16. `NRVerify.rom` on it: `ok true`, no errors; `tests/test_verify.js` passes.
Not run: **no DS emulator works on this machine.** The DeSmuME libretro core needs `libGL.so.1`, which is not installed and cannot be installed without root, and the python DeSmuME bindings are not on PyPI. So the rebuilt ROM is unplayed: the level 5 walk-through, the top speed against every gap and the new hero on screen are all unverified.
Details that stay true after the rebuild: `mk_game.h` uses Sonic-style numbers (top speed 1.5 px/frame walking and 4.0 holding B/Y, lower ground friction so momentum carries, a fast skid when turning at speed). No DS toolchain exists on this machine (no BlocksDS, no `arm-none-eabi-gcc`), and the DeSmuME python module is not installable here, so the engine ROM cannot be rebuilt or run: **the movement change is unbuilt and unseen**, and so is the boss-arch fix inside a ROM.
Commands and results: `gen_maker_art.py` needed Poppins-Bold.ttf (not on this machine) — it now looks up `NR_ART_FONT`, the old path, `/tmp/fonts` and `tools/fonts`; downloaded from Google Fonts to `/tmp/fonts`. Rebuild changed art.bin only in the hero A frames plus the logo's antialiasing. `maker_level_audit.py --old` → 40 levels, 0 sealed now, 8 sealed with the old wall. `gcc` stub build of `mk_levels.h` → `len 98 wall8 0 wall9 0` for level 5.
Not verified: no DS emulator and no ARM compiler here, so nothing was played. The owner's look is only checked as a picture (I viewed the generated sheet) and as ROM bytes, not on the handheld.
Next task: install BlocksDS (needs the owner's yes — a large toolchain), rebuild `nr_maker2d.nds`, then prove with `makerbot.py` that level 5 can be finished and that the new speed still clears every gap; then refresh `releases/NOTAREAL_ROMS.zip`.

## 2026-12-09 (later still) — Freebuff — WP-7.21 SNES toolchain: Super Moonlight Holler builds and boots
Files inspected: `games_source/super_moonlight_holler_snes/**` (Makefile, `src/`, `tools/`), `games_source/INDEX.md`, `docs/EMULATORS.md`, `docs/FREEBUFF_NEXT_PLAN.md` §2.2, `snes/tests/tests_snes.py`.
Files changed: new `snes/README.md` (how to install the SNES toolchain and build), new `snes/tools/build_rom.sh` (assets + make in one command), `docs/EMULATORS.md` (the SNES row said nothing could be booted; it can), plan files.
Done: installed **PVSnesLib 4.8.0** prebuilt Linux release at `/tmp/snes/pvsneslib` (it carries WLA-DX and 816-tcc, so no compile from source), added `numpy`, `scikit-learn`, `Pillow` and a static `ffmpeg` (from `imageio-ffmpeg`, no root needed) to a virtualenv at `/tmp/pyv`. Then built the owner's source **unchanged**: `tools/make_all.py` wrote `build/` (193 files), `data.asm` and `src/gen.h`, and `make` linked `supermoonlight.sfc`, 2,097,152 bytes, "No warnings or errors found". Booted it in the snes9x libretro core through `ds/tools/emurun.py`: splash, title with "SUPER Moonlight Holler / PRESS START", and after START the farm scene with the dialogue box, 1,300 frames, every frame a new picture. The same frames from the ROM in `releases/NOTAREAL_ROMS.zip` look the same, so the heavy colour grain and the 32-pixel black strip at the right edge are the core's rendering of this title, not a defect of the rebuild.
Not finished: §2.2 also asks for the **Game Boy version** (a port on `ds/engine/gb_moonlight` with the map data exported by `tools/export_areas.py`) and the WP-7.47 DS parity items. Neither was started; both are large and come next.
Commands and results: `curl` the 4.8.0 release → `unzip` → `wla-65816` prints its banner; `/tmp/pyv/bin/python tools/make_all.py` → 193 build files, audio 28,498 bytes, 12 songs, 34 sfx; `PVSNESLIB_HOME=/tmp/snes/pvsneslib make` → `supermoonlight.sfc`; a clean rebuild through `snes/tools/build_rom.sh` after `make clean` and `rm -rf build` gave the same 2,097,152-byte ROM; `python3 ds/tools/emusetup.py --platform snes` → `snes9x_libretro.so` (2,883 KB); `emurun.py … 1300 --shots 120,1050,1280` → 1,300 frames, 1,483 frames/s host (24.7x real time), shots looked at.
Verified on: the snes9x libretro core on this machine (boot, title, START, farm scene). Not run on the owner's handheld and no gameplay depth proven.
Limits, risks, assumptions: the harness cannot read game state for this title (no symbol-based test wired, and `snes/tests/tests_snes.py` needs the owner's own `snesrun` emulator, which is not in the repo), so a harness run proves a boot, not a complete game. The toolchain lives in `/tmp` and will not survive a machine reset; `snes/README.md` records the steps to reinstall.
Next task: §2.2 continued — the GB version of Super Moonlight Holler, or §2.3 (Somari Maker beatable levels).

## 2026-12-09 (later) — Freebuff — WP-7.28/7.29/7.31 Convenience Store 64 speed
Files inspected: `ds/engine/store64/source/{st_gfx.h,st_scene.h,store_game.h,host.c}`, `ds/engine/store64/n64/{hal_n64.c,Makefile}`, `ds/tools/{emurun.py,emusetup.py}`, `docs/FREEBUFF_NEXT_PLAN.md` §2.1.
Files changed: `ds/engine/store64/n64/hal_n64.c` (HUD and world both write the display surface through its cached alias, one flush in `h_present`), `ds/engine/store64/source/store_game.h` (the minimap is built once and copied, not 1024 tiny rects a frame), rebuilt `ds/engine/store64/n64/nr_store64.z64` (4,198,400 bytes), `ds/kit/nrknowledge.js` (2 entries), plan files.
Done: installed the N64 build tools here (`/tmp/n64/tc/opt/libdragon`, libdragon `preview`, prebuilt mips64-elf gcc + `./build.sh`), so N64 ROMs can be rebuilt on this machine now; the install is outside the repo and not kept. Then: the HUD was writing every pixel of every text line, box, radar square and title letter through libdragon's UNCACHED display pointer, about 60 cycles a store. `h_frame()` now returns the cached alias and `h_present()` flushes the 320x240x4 frame once before `display_show`, so the HUD costs cache-store price. The radar (32x32 squares redrawn every frame) is built once per map cell and copied. The rebuilt ROM boots, plays and draws correctly in the headless emulator (1400 frames, shop front, HUD, radar, chapter card).
Not finished: **lowered resolution was tried and reverted** — 200x150 measured SLOWER (1.172 s vs 0.994 s for 3000 frames in the PC build) because a smaller buffer shrinks `EYE_FOC`, so every floor pixel samples more texels. No frame-per-second number was obtained on the console or in the emulator, so the speed gain of the cached-HUD change is **not measured**; the owner has to try the ROM on the RG DS Plus.
Commands and results: `make` with `N64_INST=/tmp/n64/tc/opt/libdragon` → `nr_store64.z64`, no new warnings; `node ds/tests/test_store64.js` → 31 ok, 0 fail; `test_store64_save.js` → 16 ok, 0 fail; `test_n64_compat.js` → 11 ok, 0 fail; PC host A/B, 3000 frames, five runs each, fastest taken: old 0.994 s, 256x192 + cached HUD 0.988 s, 200x150 1.172 s; `python3 tools/emusetup.py --platform n64` then `python3 tools/emurun.py engine/store64/n64/nr_store64.z64 … 1400` → 1400 frames, every frame a new picture, shots at 200/700/1300 look right.
Verified on: the headless N64 emulator (boot, chapter card, street, HUD, radar). Not run on the RG DS Plus and no device frame rate exists.
Limits, risks, assumptions: the host build has no cache model, so its numbers give direction only; the emulator mis-drew the BM_SHOWFPS build, so no on-screen fps could be read. If the game is still choppy, the next step is a profiler build the owner reads the numbers off, or the fixed-point conversion of the floor caster.
Next task: `docs/FREEBUFF_NEXT_PLAN.md` §2.2 (Super Moonlight Holler, now buildable here with a SNES toolchain) or the studio editor line (§2.11).

## 2026-12-09 — Freebuff — WP-7.36 Bmac Goes to War: the campaign is editable data
Files inspected: `docs/FREEBUFF_NEXT_PLAN.md`, `docs/COORDINATION.md`, `docs/HANDOFF.md` (§4b next step 1), `ds/kit/nrarcade.js`, `ds/editor/editor_templates.js`, `ds/tests/test_arcade.js`, `ds/tests/test_build_stamp.js`, `docs/plan/tasks.json`.
Files changed: `ds/kit/nrarcade.js` (`A.missionFix`, `A.missionList`, `A.MISSIONS_MAX`, `A.MISSION_GOALS`, `A.MISSION_LANDS`; the military engine, the bot and the career read the project's list), `ds/editor/editor_templates.js` (Campaign missions panel; the career panel follows the project's missions), `ds/tests/test_arcade.js` (7 new checks), rebuilt `ds/launcher/studio.html` and `ds/launcher/desktop/launcher.cjs`, `ds/kit/nrknowledge.js` (1 entry), `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `ds/docs/STATUS_AND_REMAINING.md`.
Done: the last place Bmac Goes to War broke the no-code rule is closed. Every mission is data in the project (`cfg.missions`): name, brief, goal, map size, enemy and guard counts, intel, the guns found in the opening area, up to eight named areas and the landscape. The Arcade tab's **🗺 Campaign missions** panel edits, reorders, adds and removes rows, and “Reset the campaign” goes back to the four built-in missions. A mission added in the panel plays: the start menu read `MISSION 5: ASH YARD`, `OBJECTIVE: ELIMINATE THE GARRISON`, and the running HUD read `M5  ASH YARD` / `GATE`, seen in the studio page in the cloud browser. The career keeps one medal/best row per mission the project carries, so a fifth mission gets its own unlock.
Not finished: the N64 C engine still has its own four compiled missions (`bm_data.h`), so mission edits reach the studio page, the PC export and the desktop package only; the N64 `.z64` was not rebuilt (no libdragon on this machine).
Commands and results: `cd ds/tests && node test_arcade.js` → arcade tests 17 passed, 0 failed (16 before, 7 new checks inside the military block); `node test_kit.js` → 50 passed, 0 failed; `node test_bmac.js` → 16 checks, 0 failed; `node test_timeline.js` → 23 pass, 0 fail; `node test_console.js` → 17 pass, 0 fail; `cd ds && python3 editor/build_editor.py` → page 20,461,101 bytes; `cp dist/notareal_studio.html launcher/studio.html` and `npx esbuild server.js --bundle --platform=node --target=node22 --loader:.html=text --external:../kit/vendor/facefinder --outfile=desktop/launcher.cjs` → program 25,721,536 bytes; `node test_build_stamp.js` → 14 passed, 0 failed (the packaged page and the desktop program were rebuilt again after the last source edit).
Verified on: the studio page in the cloud browser (Playwright-driven): the panel is present with 4 rows, “＋ Add a mission” made row 5, renaming it, setting goal/intel/enemies/areas wrote `P.arcade.cfg.missions`, and Play ran that fifth mission with the edited name on the card and in the HUD. Not run in an emulator and not on the RG DS Plus.
Limits, risks, assumptions: no ARM or MIPS toolchain and no emulator on this machine, so no ROM was rebuilt or booted. The missions panel was clicked in the built page, not in the desktop package (the package carries the same page).
Next task: `docs/FREEBUFF_NEXT_PLAN.md` §2.3 (Somari Maker level beatability) or §2.4 (Cosmos Keeper Stages II–V), both of which need an emulator this machine does not have; the studio-editor route (§2.11) is the one that can be verified here.

## 2026-12-08 (night) — Claude — Plan for Freebuff; ROM pack; Cosmos backdrops; GAD speed work
Files changed: `docs/FREEBUFF_NEXT_PLAN.md` (new), `ds/engine/godsim/source/sporegame.h`, `ds/artifacts/cosmos_keeper_stage1/*`, `ds/engine/cruise64/source/render.h` (CR_DIV 3), `ds/artifacts/get_away_drivers/*`, `ds/kit/nrknowledge.js`.
Done: **Read `docs/FREEBUFF_NEXT_PLAN.md` first.** It is a full-project review with the next steps in priority order. A ROM pack by console went to the owner, with an honest STATUS.md. Cosmos Keeper Stages II–V got backdrop layers (sporebot still 8 PASS). Get Away Drivers draws its scene at 106x80 and upscales it: 253 vs 211 loops in the harness.
Not finished: the GAD and Store 64 79% speed goal; the RDP build crashes without an RSP; Somari beatability; Super Moonlight Holler; the Moonlight DS art pass.
Next task: §2.1 of the plan (ask the owner for the RetroArch ParaLLEl RSP setting, triple buffering, mixer voice cap).

## 2026-12-08 (afternoon, 17) — Claude — WP-7.47 SNES source arrives: first real port step; Mario Maker 3DS dump inspected
Files changed: `snes/games/super_moonlight_holler/` (the owner's SNES source, plus `tools/export_areas.py`), `ds/tools/build_mh_areas.py`, `ds/engine/moonlight3d/source/{snes_areas.c,snes_areas.h,main.c}`, rebuilt `nr_moonlight3d.nds`, `ds/kit/nrknowledge.js`, `docs/plan/tasks.json`.
Done: the owner's uploaded SNES Super Moonlight Holler source is in the repo (unblocks WP-7.47). Its 29 areas are exported and merged into DS data; the DS game has an EXPLORE FULL MAP button and walks them through the SNES warps. DeSmuME: 25 of 29 areas entered by warp and drawn.
Mario Maker 3DS dump (uploaded): it is a decrypted .cci, so its RomFS can be read. Found 41 enemy model-parameter files per style, four styles (M1, M3, MW, WU), six lighting themes, 384 challenge courses. The courses and the game code are compressed/binary and were not decoded; physics numbers were NOT extracted. No Nintendo code or art was copied into the repo.
Not finished: farming, NPCs, shop and story on the SNES map; tile art; four areas reached by spots; camera clips trees; Somari research from the 3DS game is shallow.
Next task: spots that change area, NPCs and the farm from the SNES code; then Somari improvements.

## 2026-12-08 (afternoon, 16) — Claude — WP-7.4 HUD kit, WP-7.7 capture mode, WP-7.3 audio standard (first pieces)
Files changed: `ds/engine/common/{nrhud.h,nrcapture.h}`, `ds/tests/{nrhud_test.c,nrcapture_test.c,test_nrhud.js,test_nrcapture.js}`, `ds/docs/{HUD_AND_CAPTURE.md,AUDIO_STANDARD.md}`, `ds/kit/nrknowledge.js`, `docs/plan/tasks.json`.
Done: header-only HUD vocabulary and capture/attract-loop mode, both host-tested (10/10 and 8/8); audio standard written from the PSG findings.
Not finished: none of it is wired into a game; no attract scripts recorded; no owner audio import; nothing seen on a device.
Next task: wire HUD and capture into the showpiece engines, WP-7.1 shared front end.

## 2026-12-08 (afternoon, 15) — Claude — WP-7.2 wired into DS wrestling
Files changed: `ds/engine/wrestling/source/match.c`, rebuilt `nr_wrestling.nds`, `docs/plan/tasks.json`.
Done: landed strikes shake the camera in proportion to damage through nrfeel.h; the match runs in DeSmuME.
Not finished: shake not eyeballed; hit-stop not used yet; ICW's private repo must rebuild from the engine to get it.
Next task: WP-7.4 font and HUD kit.

## 2026-12-08 (afternoon, 14) — Claude — WP-7.2 game-feel library (first piece)
Files changed: `ds/engine/common/nrfeel.h`, `ds/tests/nrfeel_test.c`, `ds/tests/test_nrfeel.js`, `ds/kit/nrknowledge.js`, `docs/plan/tasks.json`.
Done: header-only hit-stop, screen shake, critically damped camera spring (swept offline), bounded particles and screen wipe; host test passes 10/10.
Not finished: not wired into any engine yet, so no game feels different yet.
Next task: wire it into skate3d and wrestling, then WP-7.4 fonts.

## 2026-12-08 (afternoon, 13) — Claude — WP-7.46 N64 Tony skater forgiveness
Files changed: `ds/engine/skate64/source/skate64.c`, rebuilt `nr_skate64_n64.z64`, `docs/plan/tasks.json`.
Done: landing thresholds loosened, grind and manual balance damped (bail at 1.3), ramp launch clamped. ROM boots in ParaLLEl and a heelflip scores.
Not finished: not played for feel; no RG DS Plus run.
Next task: golden re-record after your review, WP-7.1/7.4.

## 2026-12-08 (afternoon, 12) — Claude — WP-7.47 store and bank interiors (Moonlight Holler DS)
Files changed: `ds/engine/moonlight3d/source/main.c`, rebuilt `nr_moonlight3d.nds`, `ds/kit/nrknowledge.js`, `docs/plan/tasks.json`.
Done: the general store and the bank are now rooms (LOC_STORE, LOC_BANK) with a shopkeeper and teller; the shop and bank open at the counter; both walked in and out in DeSmuME (px/pz written through the ELF symbols).
Not finished: the rest of the SNES map and story still need the SNES source (owner task); no device test.
Next task: WP-7.47 remainder, WP-7.46 N64, golden re-record.

## 2026-12-08 (afternoon, 11) — Claude — WP-7.48 rebuild the five-engine ROMs
Files changed: `ds/engine/basketball/nr_basketball.nds`, `ds/engine/bmac64/n64/nr_bmac64.z64`, `ds/engine/wrestling64/nr_wrestling64.z64`, `docs/plan/tasks.json`, `docs/MASTER_PLAN.md`, `docs/GAME_UPGRADE_PLAN.md`.
Done: renumbered my WP-7.41..43 to WP-7.45..47 (Freebuff used the same ids); master plan test 13/13. Rebuilt the three ROMs Freebuff could not (BlocksDS, libdragon). DeSmuME: basketball plays, clock counts, hoops on both sides. ParaLLEl: Bmac ran 2400 frames of Cinder Row with no crash; wrestling reached and ran a match.
Not finished: no RG DS Plus run, so the device frame rate and the Bmac device crash are unconfirmed; emulator speed is not device speed.
Next task: WP-7.47 rest, WP-7.46 N64, golden re-record.

## 2026-12-08 (afternoon, 10) — Claude — owner's fix-first list (audio, Tony Soprano, ICW camera, Moonlight interiors, Cosmos whole game)
Files changed: every `ds/engine/*/source/snd.c` (PSG timer), `ds/engine/skate3d/source/{skate3d.c,icw.h,main.c}`, `ds/engine/wrestling/source/match.c`, `ds/engine/moonlight3d/source/main.c`, `ds/engine/godsim/source/{main.c,snd.c}`, `ds/engine/maker2d/source/main.c`, `ds/tools/{build_cosmos_keeper.js,build_soprano.js,skatebot.py}`, rebuilt engine and artifact ROMs, `ds/kit/nrknowledge.js` (7 Joy entries), plan files.
Done: ROOT CAUSE of every "terrible, unlistenable" DS soundtrack: PSG notes were programmed at the sample rate, so they came out 3 octaves low (FFT of recorded emulator audio: peaks at 28-67 Hz); snd_psg_ch now uses hz*8 in all 18 engines (Somari now peaks at 134-696 Hz). Moonlight Holler DS: its effects were on channel 0 which the ARM7 ignores, so it was silent; added an original pastoral 3-voice loop and gentle effects. Cosmos Keeper: gentle ocean ambience (surf noise swell, quiet pad, bubbles) and softer chimes; the ROM now carries the 12 Ages + Stage I + Stages II-V behind a hub title (THE LIFE CAMPAIGN / THE AGES) with a MENU button. Somari Maker: drifting parallax clouds and sun. Tony Soprano (DS): forgiving landings (board 36 deg/frame, bail past 70 deg), damped grind balance, Y during a grind flips out along the rail, vert height follows entry speed and big airs return with speed, launch clamp (a ramp sent the skater up 115-200 m), SC 0.2 -> 0.16 (the 38 m arena plus landmark went past the +-8 vertex range, which turned the top screen one colour at Bada Bing), Bada Bing dancers moved onto the deck in view, mall security guards added (they bail you), face textures now direct 16-bit. Measured with the new ds/tools/skatebot.py: 12 grind+flip trials 0 bails. ICW: match camera follows behind the player. Moonlight Holler DS: farmhouse and barn interiors you can walk into and out of.
Not verified / still open: audio was measured by FFT, not heard; Chris/Vito faces and the Satriale's coping-through-wall were not confirmed by eye (the skater picker in the bot did not reach Chris/Vito); levels 2-3 of the launch sweep were still running; the N64 Tony (skate64) is untouched; Moonlight Holler DS is still a farm-sized world (store, bank, SNES map and story need the SNES data); golden frames for icw_engine/tony/somari need a human-reviewed re-record.
Next task: WP-7.47 rest, WP-7.46 N64, golden re-record, then the remaining Phase 7 packages.
## 2026-12-08 (afternoon, 10) — Freebuff — WP-7.41..7.44 (owner bug report: five engines)
Commit: 9c2de3f on main (the code of this session; this log line is the follow-up commit)
Files inspected: `snes/basket/src/main.c`, `snes/kart/src/main.c`, `ds/engine/basketball/source/main.c`, `ds/engine/bmac64/source/bmac.c` + `feature_test.c`, `ds/engine/wrestling64/source/{main.c,fig.c,fig.h,soft.h}`, `ds/kit/nrsnes.js`, `docs/GET_AWAY_DRIVERS_HANDLING.md`, `ds/docs/BASKETBALL_COURT.md`, `ds/docs/plans/07_BMAC_GOES_TO_WAR.md`.
Files changed: `snes/basket/{src/main.c,tools/make_basket_assets.py,tools/render_preview.py,build/obj_tiles.bin,build/obj_pal.bin,nr_basket.sfc}`; `snes/kart/{src/main.c,src/tables.h,tools/make_kart_assets2.py,build/spr.bin,data.asm,nr_kart.sfc,nr_kart.sym,nr_kart.symfull}`; `ds/engine/basketball/source/main.c`; `ds/engine/bmac64/source/{bmac.c,feature_test.c}`; `ds/engine/wrestling64/source/{main.c,fig.c,fig.h,soft.h}`; `ds/kit/nrsnes.js`; `ds/kit/nrknowledge.js`; `ds/tests/{basket_court_dump.c,basket_snes_draw_dump.c,test_basket_snes_draw.js,kart_lap_dump.c,test_kart_laps.js,test_kart_snes_patch.js,wr64_frame_bench.c,wr64_shot.c,host/snes.h,host/libdragon.h}`; `ds/docs/{BASKETBALL_COURT.md,N64_WRESTLING.md,ROM_STATUS.md,plans/07_BMAC_GOES_TO_WAR.md}`; `docs/plan/tasks.json`, `docs/TASKBOARD.md`; rebuilt `ds/launcher/studio.html` and `ds/launcher/desktop/launcher.cjs`.
Done: **SNES basketball** — hoops are boards standing on both baselines with the rim's middle on the shooting spot (`HFY 156`), play box `CY0 112..CY1 206`, all eight sprite frames redrawn as people (outline, hair, jersey trim, shorts, legs, shoes) with the kit-readable palette indexes unchanged. `nr_basket.sfc` **rebuilt** (PVSnesLib 4.8.0, checksum valid, md5 `9198cba0`). **SNES kart** — laps now need the 63 checkpoints in order plus a forward crossing of the start line (no lap on the grid, no lap for a cut or a reverse), `LAP n/m` + FINAL LAP + WRONG WAY; six items each have their own tile, a HUD name and a call-out; handling borrowed from Get Away Drivers (speed-dependent steering, drift angle, power/brake curves, grass drag, camera lead); item tuning bytes `$28..$2B` in `patchKart`. `nr_kart.sfc` **rebuilt** (md5 `3ff2a723`). **DS basketball** — the game ran 1.5 s and looped OVERTIME! forever because both clocks counted frames: now 60 frames = 1 s, real overtime, real shot clock, plus a fixed integer RNG (no shot could ever go in before), a shot arc to the rim, correct possession, and players drawn as people. **Bmac** — no crash found on the host under ASan/UBSan, in the campaign bot or in 60k frames of random input in ParaLLEl; the remaining known device crash class is `lwu` inside libdragon's prebuilt newlib, which needs a libdragon rebuild; title-screen overlaps fixed and the whole state machine is now covered. **N64 wrestling** — the match was stepped once per drawn frame, so low fps also slowed the match and broke reversal timing: fixed 60 Hz accumulator, plus measured render wins (pre-shaded crowd/mat/apron fills, 16.16 crowd blits, figure LOD), x86 scene 0.252 → 0.221 ms/frame.
Not finished: **three ROMs could not be rebuilt here** — `ds/engine/basketball/nr_basketball.nds` (no BlocksDS/ARM toolchain; the SDK index does not resolve and `/opt/blocksds` is absent), `ds/engine/wrestling64/nr_wrestling64.z64` and `ds/engine/bmac64/n64/nr_bmac64.z64` (no mips64-elf/libdragon). Those engines carry source fixes and host-test proof only. The Bmac device crash itself is still unexplained.
Commands and results: `cd snes/kart && make` → no warnings, 524,288 B, checksum valid; `node ds/tests/test_basket_snes_draw.js` → 18/18; `test_basket_snes_patch.js` → 15/15; `test_kart_laps.js` → 44/44; `test_kart_snes_patch.js` → 19/19; `test_basket_court.js` → 35/35; `test_dsgames.js` → 454 checks 0 failed; `test_basketball.js` → 20/20; `test_bmac_n64.js` → 4/4 + 68 host checks; `test_bmac.js` → 41/41; `test_wrestling64.js` → 53 checks OK; `test_aki.js` → 196 OK; `test_n64_compat.js`, `test_rom_markers.js`, `test_build.js`, `test_enginekit.js` (run from `ds/tests`) → all pass; `test_build_stamp.js` → 14/14 after rebuilding the page and launcher. PVSnesLib 4.8.0 installed to `~/tc/pvsneslib` (outside the repo).
Verified on: not run — no emulator boot of any rebuilt ROM and no RG DS Plus test; the SNES courts/sprites were checked by rendering the ROM's own tiles to PNG, and every other claim is a host (PC) compile of the engine source.

## 2026-12-08 (midday, 9) — Claude — WP-7.1 credits end card (first piece)
Files changed: `ds/engine/maker2d/source/main.c`, `ds/engine/skate3d/source/skate3d.c`, rebuilt `nr_maker2d.nds` and `nr_skate3d.nds` (BlocksDS), rebuilt artifact ROMs `somari_maker.nds` and `glorified_crew.nds`, `ds/kit/nrknowledge.js`.
Done: the credits of Somari Maker and Tony Soprano Pro Skater (DS) end with MAKE YOUR OWN GAME / GITHUB.COM/NOTAREALGAMESTUDIO; both credit screens were opened in DeSmuME and the line fits. Golden title frames still match. The N64 skate credits are not changed; the Tony credits still say "an unofficial fan parody" (owner to decide, per plan 01).
Next task: more of WP-7.1 (other games, shared module), WP-7.4.

## 2026-12-08 (midday, 8) — Claude — WP-7.8 README, WP-7.5 blocked
Files changed: `README.md` (quickstart, nine games, honest status), `ds/tests/test_readme.js`, `docs/plan/SAVE_DEVICE_TEST.md`, `docs/plan/tasks.json`, `ds/kit/nrknowledge.js`.
Done: README now starts with a 10-minute path and the games list (7/7 checks, links all resolve); stale claim that the studio has no emulator removed. WP-7.5 is blocked: the DS save freeze needs a test on the RG DS Plus, and the other engines that call the same function at boot may be affected. The test steps for the owner are in `docs/plan/SAVE_DEVICE_TEST.md`.
Next task: WP-7.1 front end kit or WP-7.4 font/HUD kit; per-game pages with screenshots for WP-7.8.

## 2026-12-08 (midday, 7) — Claude — WP-7.6 golden frames (started)
Files changed: `ds/tools/golden.py`, `ds/tests/golden/` (manifest + 21 pictures), `ds/tests/test_golden.js`, `ds/kit/nrknowledge.js`, `docs/plan/tasks.json`.
Done: seven DS games (Somari Maker, Tony Soprano Pro Skater, Cosmos Keeper Stage 1, Moonlight Holler DS, ICW engine, Job Sim, Skate 3D engine) are played by fixed input and compared with approved pictures: 21/21 pass, a deliberately changed frame failed at 26% changed, and repeat runs gave identical frames. WP-7.6 stays `doing`: the frames are title and menu screens, not gameplay moments, and N64 games are not covered.
Next task: add gameplay-moment goldens per game, then WP-7.5 saves.

## 2026-12-08 (midday, 6) — Claude — WP-6.4 CI, WP-6.5 notices
Files changed: `.github/workflows/tests.yml`, `tools/run_all_tests.sh`, `tools/known_failures.txt`, `THIRD_PARTY_NOTICES.md`, `ds/tests/test_ci.js`, `ds/tests/test_notices.js`, `ds/kit/nrknowledge.js`.
Done: every node test runs on each push and pull request; the one old failure (`test_web.js`) is listed as KNOWN, any new failure turns the run red (7/7). Notices file covers emulator cores, SDKs, programs, fonts, audio and art; test fails if a core or dependency has no entry (9/9). The workflow has not run on GitHub yet; check the Actions tab after this push.
Open for the owner: four licences are marked check before release; snes9x and Genesis Plus GX cores must be removed from any paid build.
Next task: WP-7.5 / 7.6 / 7.1 / 7.4.

## 2026-12-08 (midday, 5) — Claude — game upgrade plan (Phase 7)
Files changed: `docs/GAME_UPGRADE_PLAN.md` (new), `docs/plan/tasks.json` (+35 work packages, WP-7.1 to 7.40), `docs/MASTER_PLAN.md` (section 11), `tools/gen_taskboard.js` (phase 7), `docs/TASKBOARD.md`, `ds/kit/nrknowledge.js`.
Done: a detailed plan for Somari Maker, Tony Soprano Pro Skater, ICW, Super Moonlight Holler, Moonlight Holler DS, Cosmos Keeper, Get Away Drivers, Convenience Store 64 and Bmac Goes to War: shared work first, then graphics, gameplay and code packages per game, and a video-ready checklist. Plan only; no game was changed.
Open for the owner: the SNES Super Moonlight Holler source; creating the ICW private repo and giving both agents access; whether Get Away Drivers boots on the RG DS Plus (decides the N64 drawing path).
Next task: any ready WP-7.x (WP-7.1, 7.4, 7.5, 7.6 first), or WP-6.4/6.5 CI and notices.

## 2026-12-08 (midday, 4) — Claude — inspiration tool for characters
Files changed: `ds/kit/nrinspire.js` (new), `ds/kit/nrkitai.js` (inspiration_check), `ds/tests/test_inspire.js`, `ds/docs/plans/11_SOMARI_MAKER.md`, `ds/kit/nrknowledge.js`, `ds/editor/build_editor.py`.
Done: borrow any idea from an inspiration while holding the look to the owner's own; checks name, colours, tail, ears and emblem against a reference and lists what is too close or missing (9/9). Full node suite: 192 of 193 pass (test_web fails, as before).
Next task: WP-6.4 CI, then 6.5.

## 2026-12-08 (midday, 3) — Claude — WP-4.5 model providers, Somari inspiration note
Files changed: `ds/kit/nrai.js` (providers, provider, safeLlm), `ds/editor/editor_templates.js` (uses provider), `ds/tests/test_providers.js`, `ds/kit/nrknowledge.js`, `ds/docs/plans/11_SOMARI_MAKER.md`.
Done: one interface for no model, local llama/Ollama and opt-in cloud; plan/make/art work with no model and a dead network (24/24). Cloud was tested with a fake fetch only, and there is no settings screen for a cloud key yet.
Owner's Somari reference (archive item) could not be read here (needs JavaScript); recorded the Sonic-speed side from public write-ups in plan 11. Not built.
Next task: WP-5.2.

## 2026-12-08 (midday, 2) — Claude — WP-4.6 Joy roles
Files changed: `ds/kit/nrroles.js` (new), `ds/kit/nrtools.js` (role check in T.run, role text in T.PROMPT), `ds/kit/nrkitai.js` (role_set, role_list), `ds/tests/test_roles.js`, `ds/docs/plans/10_JOY.md`, `ds/kit/nrknowledge.js`, `ds/editor/build_editor.py`.
Done: seven roles limit edit tools and carry instructions; reading is never blocked; default is no role so Joy is not hampered (26/26).
Next task: WP-4.5 providers.

## 2026-12-08 (midday, 1) — Claude — WP-4.7 plan_status, WP-4.4 Joy benchmark
Files changed: `ds/kit/nrplanread.js` (new), `ds/kit/nrkitai.js` (plan_status), `ds/kit/nrjoy.js` (routing), `ds/kit/nrjoyeval.js` (harness, scoring, benchmark), `ds/tests/joy_eval.json` (13 scenarios), `ds/tests/test_joy_benchmark.js`, `ds/tests/test_planread.js`, `ds/editor/build_editor.py`, `ds/kit/nrknowledge.js`.
Done: Joy lists the next open work package and the last session report (17/17). Benchmark scores wrong-tool, destructive, unsupported-claim and recovery; a correct stand-in agent scores 100% and each bad agent fails its own score (11/11). Scored with stand-in agents only, not a live model.
Next task: WP-4.6 roles, then WP-4.5 providers.

## 2026-12-08 (morning, 4) — Claude — WP-3.4 beginner script (automated walk)
Files changed: `docs/BEGINNER_SCRIPT.md`, `ds/tests/beginner_script_e2e.py`, `ds/editor/editor.html` (Logic and Maker nav buttons), `ds/editor/editor_plus.js` (newProject falls back to the platformer row), `ds/kit/nrtemplates.js` (maker project starts with an empty logic list), `ds/kit/nrscope.js` (richmond tab scoped to its own engine), `ds/kit/nr3d_getaway.js` (NRPhys looked up lazily), `ds/tests/wizard_e2e.py` (every game type is created through the wizard path).
Done: the walk follows the script by clicks only in Maker mode and plays the exported ROM: 18/18; wizard e2e 12/12. WP-3.4 stays `doing`: it is done when a person follows the script (owner run).
Found by walking the path: the wizard crashed for Somari Maker, the Logic tab had no button anywhere, Getaway Valley could not start in the studio page.
Next task: WP-3.5 owner hardware test (yours); then WP-4.4 Joy benchmark.

## 2026-12-08 (morning, 3) — Claude — WP-3.2 export + record, WP-3.3 Run/Test, WP-3.1 closed
Files changed: `ds/kit/nrmaker.js` (block, build, record, SUPPORTED), `ds/editor/editor_maker.js` (export, Run, Run + test it), `ds/editor/build_editor.py` (maker2d ROM embedded as `ds_maker2d`), `ds/launcher/emu/player.js` (tap command, desmume touch pointer, frame-based waits), `ds/kit/nrplayertools.js` (emu_test tap), tests `maker_export_e2e.py`, `maker_run_e2e.py`.
Done: WP-3.1, WP-3.2, WP-3.3. Found and fixed: the built-in player never delivered DS touch (core pointer was relative), so every DS game that needs the touch screen was stuck on its menu in the studio.
Tests: maker_export_e2e 11/11 (exported ROM plays the studio level and runs the studio rule in DeSmuME), maker_run_e2e 5/5 (needs `NR_PORT=8791 node ds/launcher/server.js`), maker_tab_e2e 13/13, test_maker 13/13. Emulator only, no hardware; picture-level checks in the Run + test bot.
Next task: WP-3.4 beginner script; WP-3.5 is yours (hardware run on the RG DS Plus in DraStic).

## 2026-12-08 (morning, 2) — Claude — WP-2.4 Maker levels tab, WP-3.1 level reader
Files changed: new `ds/kit/nrmaker.js`, `ds/editor/editor_maker.js`, `ds/tests/{test_maker.js,maker_layout_check.c,maker_tab_e2e.py,maker_levels_e2e.py}`; `nrtemplates.js` (template `somari_maker`), `nrscope.js`, `nrfit.js`, `editor.js`, `build_editor.py`; `engine/maker2d/source/main.c` (`load_levels`) and rebuilt `nr_maker2d.nds`; test counts 47 to 48 in test_fit and test_builder.
Done: WP-2.4 (studio levels are the engine's own Slot; byte layout verified against the C struct). WP-3.1 in progress: the ROM loads MKLV and plays a studio level in DeSmuME (emulator only). 
Next task: WP-3.2 export through nrbuild + nrverify with a build record; the Maker tab has no ROM export button yet because the maker2d ROM is not embedded in the studio.

## 2026-12-08 (morning) — Claude — WP-2.6 logic runtime, WP-0.5, Joy ask switch
Files changed: new `ds/engine/common/nrlogic.h`, `ds/tests/{logic_host.c,logic_c_diff.js,logic_rom_e2e.py}`; `ds/engine/maker2d/source/main.c` and rebuilt `nr_maker2d.nds`; `editor_aidock.js`/`editor_checklist.js` (Joy's ask-before-destructive prompt is an optional switch, off by default; checkpoints stay as a silent safety copy); ADR 0006 accepted provisionally.
Done: WP-2.6 (C interpreter equals reference 200/200; ROM bot 4/4 in DeSmuME, emulator only). WP-0.5 provisional.
Next task: WP-2.4 studio level editor for the slice engine, then WP-3.1.

## 2026-12-08 (night) — Claude — WP-2.2 Maker mode / Advanced studio
Files changed: `ds/editor/editor.js` (labelled switch, `MAKER_HIDE`), `ds/tests/e2e.py` (uses `wizardClassic()`), new `ds/tests/maker_mode_e2e.py`.
Done: WP-2.2 (tabs only; fields inside tabs are not hidden). Tests: maker_mode_e2e 8/8, scope 1752/0, e2e.py same two old failures (level painter place / right-click remove).
Next task: PlayStation rebuild of the rig reader; WP-0.5 owner choice.

## 2026-12-08 (evening) — Claude — 3D character builder, WP-2.3, WP-4.1, WP-2.1
Commits: see `git log` on main after `b196ea5`
Files added: `ds/kit/{nrvoxrig,nrchecklist,nrmemory,nrwizard}.js`, `ds/editor/{editor_rig,editor_checklist,editor_wizard}.js`, `docs/RIG_FORMAT.md`, tests `test_{voxrig,checklist,memory,wizard}.js`, `{rig_editor,checklist,wizard}_e2e.py`. Changed: `nrsprite3d.js` (S.pose honours limits and clips), `nrscope.js` (cruise and getaway show the 3D character tab), `nrjoy.js`, `nrkitai.js`, `editor.js`, `editor_plus.js` (old wizard kept as `wizardClassic`).
Done: WP-2.1, WP-2.3, WP-4.1. New WP-3.8 (3D character builder) marked `doing`.
Also done: RIGM writer (`NRWorld3D.build`) and the N64 reader (`rig_draw` in `ds/engine/w3soft/source/w3core.c`, prebuilt `nr_w3soft_n64.z64` rebuilt); `tests/rig_n64_e2e.py` 5/5 in the stock-core emulator.
Not finished: the PlayStation program was not rebuilt or run (no PSn00bSDK compiler in this workspace); the same C file is shared. One model for all enemies only; no hero rig; walk clip only. See `docs/RIG_FORMAT.md` Status.
Commands and results: voxrig 38/38, checklist 9/9, memory 16/16, wizard 11/11, knowledge 41/41, master plan 13/13, build stamp 8/8; Playwright rig editor 11/11, checklist 7/7, wizard 11/11.
Verified on: Node, Playwright Chromium and the stock-core N64 emulator (rig). No hardware, no audio, no PlayStation run.
Next task: rebuild and run the PlayStation program where PSn00bSDK is available; WP-0.5 owner choice; WP-2.2 Maker/Advanced switch.

## 2026-12-08 (later) — Claude — WP-1.1 to WP-1.7 and WP-2.5
Commits: `22228b9` to `6777e98` on main
Files added: `ds/kit/{nrproject,nrautosave,nrimport,nrlogic,nrplatforms}.js`, `ds/kit/platforms/*.json`, `ds/kit/manifests/*.json`, `ds/editor/editor_logic.js`, `tools/{gen_manifests,gen_platforms}.js`, `docs/CAPABILITY_MATRIX.md`, `docs/engines_overrides.json`, tests `test_{project_schema,asset_graph,manifests,platforms,autosave,import,logic}.js`, `autosave_recover_e2e.py`, `logic_editor_e2e.py`. Changed: `nrassets.js` (graph), `nrfit.js` (reads profiles), `editor.js` (open path, autosave, Logic tab), `build_editor.py`, `e2e.py` (repo-relative path).
Done: WP-1.1, 1.3, 1.4, 1.5, 2.5. Marked `doing`: WP-1.2 (projects still use paths), 1.6 (nrverify and the mini exporter keep copies), 1.7 (no editor button calls the importer yet).
Not finished: WP-2.6 (C interpreter) needs the owner's slice choice (WP-0.5). No ROM carries LOGC yet, so logic does not change an exported game. Two editor e2e checks (`level painter places a thing`, `right-click removes a thing`) fail before and after this work.
Verified on: Node tests, Playwright (Chromium, headless) for autosave recovery and the Logic tab. Emulators only for ROMs; no hardware.
Next task: WP-0.5 owner choice, then WP-2.6; WP-2.3 project checklist; WP-4.1 project memory.

## 2026-12-08 — Claude — WP-0.1 to WP-0.4, mini-engine polish, SNES basketball look
Commit: see `git log` on main from `f301b6a` onward
Files changed: `docs/audit/{BASELINE,PROTECTED,ENGINE_MATRIX}.md`, `docs/adr/0001-0006`, `tools/run_all_tests.sh`, `tools/gen_engine_matrix.js`, `ds/kit/nrarcade.js` (zombie stuck fix), `ds/kit/nrmini.js` + `mini/` (story screens, GBC/NES palettes, DMG dither, GB/NES vblank fixes), `snes/basket/tools/make_basket_assets.py` (plank floor, crowd, HUD band), tests, 10+ Joy `F()` entries in `ds/kit/nrknowledge.js`.
Done: baseline of all 176 node tests (171 pass, 5 fail at start; 3 real failures fixed, 1 stale generated page rebuilt, 1 checkout problem noted); protected list; ADRs; first engine matrix; mini engines tested 16/16 in emulators.
Not finished: WP-0.5 needs the owner's choice (ADR 0006 recommends maker2d). `ds/launcher/desktop/launcher.cjs` not rebuilt (excluded from this sparse checkout), so `test_web.js` cannot run here. Engine matrix per-field detail still needs a human read.
Commands and results: `tools/run_all_tests.sh`; `python3 ds/tests/mini_e2e.py` -> 16 pass 0 fail; `snes/tests/test_basket_snes.py` ALL OK.
Verified on: emulators only (PyBoy, nes_py, mGBA, snes9x, ParaLLEl runner). No hardware, no audio heard.
Next task: WP-1.1 project schema (`nrproject.js`), or the owner's slice choice for WP-0.5.

## 2026-12-08 — Claude — master plan set-up (no work package claimed yet)
Commit: see `git log -- docs/MASTER_PLAN.md` on main
Files inspected: the owner's handoff .docx, `AGENTS.md`, `docs/HANDOFF.md`, `ds/docs/plans/00_INDEX_AND_POLISH_STANDARD.md`, `ds/docs/ROM_STATUS.md`, the `ds/kit/` and `ds/editor/` module lists, `ds/tests/`.
Files changed: added `docs/handoff/` (original .docx + text copy), `docs/MASTER_PLAN.md`, `docs/COORDINATION.md`, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `docs/SESSION_LOG.md`, `tools/gen_taskboard.js`, `ds/tests/test_master_plan.js`; pointer in `AGENTS.md`; Joy entry in `ds/kit/nrknowledge.js`.
Done: handoff mapped to 41 work packages across phases 0-6, each naming the existing files it starts from (the test checks they exist), how it is proven done, a suggested agent and its dependencies.
Not finished: no work package started. The repo audit in `MASTER_PLAN.md` §1 is a first map, not the WP-0.1 baseline.
Commands and results: `node tools/gen_taskboard.js` → 41 work packages, 1 ready; `node ds/tests/test_master_plan.js` → passes.
Also this session: boot-checked 16 game ROMs (DS in DeSmuME, N64 in ParaLLEl N64, SNES in Snes9x) for the owner's ROM pack. All reach a title/game screen. Seen: Bmac Goes to War title draws "BEST WAVE 0" over the HOLDOUT line; Street Hoops DS prints controls on the bottom screen during play; `engine/godsim/nr_godsim.nds` is a bare engine ("NO GAME DATA").
Verified on: emulators only.
Limits, risks, assumptions: plan keeps the owner's push-to-main rule instead of the handoff's branches (MASTER_PLAN §9).
Next task: WP-0.1 baseline report (suggested Freebuff, either agent can take it), then WP-0.5 needs the owner's choice of slice engine.

## 2026-12-08 (afternoon, 18) — Claude — WP-7.47 area travel
Moonlight Holler DS: spots (cart, bus, mine, arcade) now move between SNES areas so all 29 are reachable; arcade exit returns to lounge. Verified in DeSmuME (lounge→arcadestage→lounge, mountain→mine, busstop bus→desert→back, cart→town). Limits: flat-color blocks for art; NPCs/farming/shop/story on the SNES map not ported yet; not run on hardware.
Next: export villagers (schedules, lines, homes) and spawn them in area mode.

## 2026-12-08 (afternoon, 19) — Claude — WP-7.47 villagers on the SNES map
Moonlight Holler DS: 20 villagers from the owner's villagers.py (ds/tools/build_mh_npcs.py → snes_npcs.c/.h) follow their 7x5 weekly routines in area mode and talk (4 lines each, 3-line speech box, @ = player name). Verified in DeSmuME: Pearl and Lena at the trailer at 6am, talk box shows lines, positions change by 9am. Also: wildflower foraging (6 daily spots per outdoor area; found 3 by a grid sweep in DeSmuME) and farming on the SNES FARM area (hoe, water, seed, grow overnight, harvest; verified state flow in DeSmuME, field is RAM-only, not saved). Limits: villagers walk straight (no pathing), no gifts/hearts/quests on SNES map yet, farming/shop/story still to port; not run on hardware.
Also: owner asked for WP-8.1 Joy recursive self-improvement toolkit, added to the plan to run after all other packages.

## 2026-12-08 (afternoon, 20) — Claude — more of the SNES world in Moonlight Holler DS
Added signs, TV, mailbox, well, hutch, mill, board and stand text; nrcapture attract loop wired (WP-7.7); per-game pages (WP-7.8). Verified in DeSmuME (sign, mailbox text, attract loop starts and walks; normal build stays at title). Limits: the DS item list is 11 items, so wood/stone/ore/fish and mining/fishing/cooking/marriage from the SNES game are not ported; area progress is not saved; art is flat blocks.

## 2026-12-08 (afternoon, 21) — Claude — WP-5.2 branching dialogue
New: kit/nrdialog.js (text script → binary), engine/common/nrdialog.h (runtime), tools/build_dialog.js, editor panel, tests/test_nrdialog.js (16 checks, C and JS agree), store keeper talk in Moonlight Holler DS with tap-to-choose (checked in DeSmuME). Also WP-6.1: harness runs print host speed. Limits: flags are RAM-only in the DS game; quests/rewards editor not built; only Moonlight uses it so far; not run on hardware.

## 2026-12-08 (afternoon, 22) — Claude — WP-5.3 HUD layout editor
kit/nrhudlayout.js + nrhud.h hud_draw_layout + tools/build_hud.js + studio HUD panel; Moonlight Holler DS top bar now driven by hud/hud.json. tests/test_nrhudlayout.js 7 checks (C and editor preview agree). Limits: player name dropped from the Moonlight bar; only Moonlight uses it; not run on hardware.

## ICW rom rebuild (Dec 8, 16:30)
- ICW source used: /tmp/icwx/EARLY_GAMES/ICW_Indie_Promotion_DS/source (owner's Nov 23 zip; ds/icw_source is an old partial snapshot, do not build from it).
- Build: cd rom && make -> icw.nds (arm7_minimal.elf must be copied into source/arm7).
- Ported from the Dev Kit: wrestling follow camera + nrfeel shake (match.c); forgiving skate landing, damped grind, ramp vy clamp (house.c).
- Owner's private repo may be newer than the zip; port into that if provided.
- ICW skate part now runs the Dev Kit skate3d engine (Tony Soprano Pro Skater physics/controls): /tmp/icw2 copy of the Early Games source with skate3d.c added, entry skate_icw(fb, Look*) called from house.c; park display list moved into arena.c shared pool (rec_spare_pool) to fit 3.5 MB EWRAM; scene_pool shrunk; gabagool labels -> BELTS. Tested in DeSmuME: boots, skate session renders. Not tested on hardware.

## 2026-12-08 18:50 - ICW bedroom freeze after Jabroni Hawk (fixed)
Owner report: playing Jabroni Hawk at Joe's and exiting back to the bedroom froze/crashed. Cause: skate3d's set_sk_look() calls rec_reset(), wiping the shared display-list pool, so cast body lists and the room list were garbage on return. Fix (in the ICW source, not in this repo): cast_rebuild_all() + arena_forget() + re-record dl_room after skate_icw returns. Reproduced in DeSmuME with a HOUSE_TEST build (old: top screen stuck on the skate park; fixed: bedroom redrawn). Delivered as /tmp/ICW Indie Promotion.zip (ROM + source). Knowledge entry: ds-pool-reset-wipes-lists.

## GAD frame rate (cruise64)
- Profiled in ParaLLEl: per game frame road ~100 ms, cars ~48, fx 18, present ~90 + audio ~50. Loop was ~3.0 fps.
- Changes: lower draw distance and car LOD, far cars skipped, far ground strips skipped, new nr_present32_bgr555_fast (n64/nr_present32.h), dt clamp 0.1 -> 0.28 so speed no longer depends on fps.
- Result: ~3.6 fps in this emulator (about 20% faster); game speed now correct. NOT solved: still low. Next: 160x120 scene render + 2x upscale. WP-7.28/7.29 stay open.

## Faster present on three more N64 engines
- CORRECTION: _fast measured slower than _lut in the emulator (instruction count rules). All four engines now use the improved _lut (paired reads, 64-bit stores): GAD 3.0 -> 4.0 loops per second. Title screens pixel-identical. Tony Soprano N64 ROM rebuilt. WP-7.44 still open (no in-ROM frame rate number taken).

## Bmac studio tab (WP-7.36)
- New Bmac tab (editor_bmac.js), N64 template, scope/capabilities/roles entries, assistant tools bmac_content/bmac_set/bmac_build, ROM embedded in the studio. Playwright click-through exported a ROM with the edited numbers; booted in ParaLLEl. Entry studio-engine-tab-wiring for Joy.

## Moonlight DS cooking (WP-7.23)
- mh_cook + three dishes, kitchen wired, bot-verified in DeSmuME (tools/moonlight_cookbot.py). Marriage/art still open.

## GAD render pass 2
- Half-horizontal-resolution texturing and paired stores on heavy frames (QLOD>=2), flat fogged polys skip per-span float work. No measurable gain: with DRAWSEG at its floor and QLOD 3 the road is still ~66k TEXTURED pixels in ~2700 spans per frame (fog does not reach within the draw distance); cost is per span (float setup), not per pixel. Real fix = fixed-point rasteriser or 160x120 scene. WP-7.28/7.29 stay open at ~4 loops/s in ParaLLEl.

## Tutorials walked (WP-6.3)
- Clicked through tutorials 2, 6, 7, 8 in the real studio; fixed the stale Logic status text and the tutorials. Joy keyword mode gap noted (not fixed).

## 2026-12-08 (Claude) Tony intro freeze/beeps, GAD half-res
- Tony DS: intro froze ~2.7 s because title_attract rebuilt the park the cutscene had just built (boot_park flag); verified by frame-counter stall scan in DeSmuME (gap gone). Beeps: SFX squares clamped <=700 Hz, quieter with fade, short MIDI notes dropped, softer attacks, quieter grind/roll; N64 h_blip same. Sound by ear NOT checked (emulator only).
- GAD/Cruise 64: scene at 160x120 doubled to 320x240, TQ_DEPTH 1, mixer 16 kHz: loops/3600 frames 133 -> 198 in ParaLLEl. Still not full speed; real handheld speed unmeasured.
- Joy: 'make the jump higher/lower' routes to project_set with a x1.25 / x0.8 multiplier.
- 2026-12-08 (Claude) GAD: vehicle LOD/cull distances tightened for half-res: 198 -> 212 loops per 3600 frames. Convenience Store 64: software mixer 22050 -> 16000 Hz (samples are 16 kHz): the pre-scene slice of the frame fell 50 -> 23 ms in the profile; total fps comparison was NOT clean (scene differed between runs), real handheld speed unmeasured. Store ROM boots into the world (screenshot).
- 2026-12-08 (Claude) Moonlight Holler DS: hearts, gifts and marriage (WP-7.23). mh_core.h MhLove + 12 new host checks (93 pass); main.c talk/gift/proposal, egg from spouse, heart markers over villagers, MhLove saved in a trailing block; tools/moonlight_lovebot.py 6 PASS in DeSmuME, cookbot still 6 PASS. Not tested: real saves/loading on a device. Art pass (WP-7.22) only started.
- 2026-12-08 (Claude) GAD: lens ghosts, sun streak and vignette rescaled for half-res; player car keeps full detail (lod 0 under 9 m): 211 loops per 3600 frames (was 133 at the start of the day).
- 2026-12-08 (Claude) GAD RDP build revived (glow stubs, half-res off for CR_RDP): 463 loops/3600 frames in ParaLLEl vs 211 CPU. NOT tested on the RG DS Plus; stored as artifacts/get_away_drivers/get_away_drivers_RDP_test.z64.
- 2026-12-08 20:46 (Claude) Owner ran the GAD RDP test ROM in a browser N64 emulator: RSP CRASH (rspq_syncpoint_wait). The RDP route is not viable on RSP-less cores; CPU build stays the shipped one.
- 2026-12-08 21:20 (Claude) GAD profile (harness): render 72ms, mixer 40ms, present 57ms (vsync wait), hud 10ms. Edge-setup rewrite gave no gain (207 vs 211 loops), reverted. 79% target not reached.
- 2026-12-08 21:40 (Claude) GAD scene now 106x80 upscaled (CR_DIV 3): 253 vs 211 loops in harness. Handheld speed unmeasured.
- 2026-12-08 21:50 (Claude) GAD mixer 16k->11k gave 253->261 loops only; reverted (keeps 16k sample quality).
- 2026-12-08 21:28 (Claude) Owner ran GAD RDP test ROM on the RG DS Plus: crashed. RDP route dead; CPU renderer only.
- 2026-12-08 21:31 (Claude) Owner: GAD (CPU, 106x80 upscaled) runs fine on the RG DS Plus. Harness numbers overstated the problem.
- 2026-12-08 21:31 (Claude) Owner on the RG DS Plus: totally playable, maybe a little slow but much better (taken as Convenience Store 64 after the GAD report). Speed accepted for now.
- 2026-12-08 21:45 (Claude) ROM pack zip (with Bmac and Bracelets added) committed at releases/NOTAREAL_ROMS.zip. Convenience Store GBC, Hounds Reloaded SNES, Domino, Berea live only in older chats; not in repo.
- 2026-12-08 21:50 (Claude) ROM pack now includes Convenience Store GBC, Goodwill, Hounds Reloaded, Super Moonlight Holler v3.1 (SNES), Domino Run (PSX), real ICW build, Bmac, Bracelets (found in /home/claude of the build machine; earlier I wrongly said they were missing).
- 2026-12-08 21:55 (Claude) games_source/ added with the final source of the early-chat games + INDEX.md; Joy knowledge entry final-sources-locations; studio rebuilt.
- 2026-12-08 22:05 (Claude) Removed hard-coded /home/claude paths from games_source (env vars / repo-relative); not rebuilt with the real toolchains here.
- 2026-12-08 22:20 (Claude) Wrote docs/ULTIMATE_TOOL_ROADMAP.md: the whole-program review and phased path to the intended tool.
- 2026-12-08 22:30 (Claude) Owner: Mr. Domino 2 is a fan project to build ON the original, not redesign it. Roadmap and games_source index corrected; the Domino Run rewrite is not the sequel.
- 2026-12-08 22:40 (Claude) Owner clarified: Mr. Domino 2 = a fan-made sequel for his own enjoyment that looks similar to the original (not a patch). Roadmap corrected again.

## Mr. Domino 2 fan sequel (owner's personal project) - step 1
- Ran owner's original disc in pcsx_rearmed (emurun psx). Game = 3D tabletop domino-toppling puzzle (chess board, casino, roulette).
- Disc files are plain ISO files; STAGEnn/{C,O}nn.TMD are standard Sony TMD. ds/tools/psx_rip/tmd.py parses them (C01 2233 prims, O01 2686, 0 index errors); view.py renders a contact sheet. O01 decodes to dice, dominoes, pawns, chips, roulette wheel.
- Ripped assets stay LOCAL (/tmp/dom/disc), never committed; only the tools are.
- Next: TH4 textures + PALET CLUTs, DMN (character anim data, not a TMD), then one playable tabletop stage.
- Mr. Domino step 2: TH4 = 4bpp 256px wide, two stacked pages/file; PALET = VRAM rect of 16-colour CLUTs (704x32 hw). ds/tools/psx_rip/th4.py decodes the roulette-table texture correctly (first CLUT). Per-prim CLUT mapping (prim clut x,y -> offset in PALET) still to confirm.
- Mr. Domino step 3: stage file roles found. C0n.TMD = ~40 floor tiles in world coords (stage 1 = a looping ring track round a rectangular hole); O0n.TMD = props (dice, dominoes, pawns, chips, roulette wheel); STAGEnn.SET = Sony SEQ music bank (pQES), .VB/.VH = sound banks, .DAT = TIM image, .BIN = MIPS overlay (per-stage game logic, prop placement is likely hard-coded here = the hard reverse-engineering part). ds/tools/psx_rip/stage_top.py plots the floor.
- Mr. Domino step 4: STAGE13/C13.TMD is a container (25 entries, u32 count + offsets). Entries 0-4 are plain TMDs = the 5 playable characters (90/120/98/88/120 verts, one rigid-looking mesh each). DOMINO0n.DMN chunk headers carry count 90 = vertex count of character 0, so DMN is almost certainly per-frame vertex animation for those meshes. Entries 5-24 not TMD (likely the animation/other data).
- Mr. Domino step 5: DMN animation decode attempt. 16 chunks/file, 24-bit offset + type byte (type = frame count: 7,7,4,3,7,8,4,1 repeating); chunk = 12 byte header + u32 90 + frames. The 1-frame chunk (offset 0x8608) applied as per-vertex int16 deltas to the C13 mesh gives a tidy domino shape, but multi-frame chunks come out garbled as plain deltas, cumulative deltas, vertex-major or absolute - so frames are compressed/keyed some other way. NOT solved. Next idea: read the SLUS_008.04 anim playback routine (MIPS) or compare against emulator frames.
- Mr. Domino step 6: tried 724-byte frames (u32 count + 90x8) - still garbled, frame counts read as junk. DMN multi-frame layout unsolved; needs MIPS disassembly of SLUS_008.04 (capstone + r2 installed in sandbox) or emulator comparison. Texture mapping idea: TH4 = 256px 4bpp, 2 pages stacked (y0,y256); prim tsb gives page x (320..640 step 64), CLUT (x,y) -> PALET offset ((y-480)*44+(x-64)/16)*32 if the PALET rect starts at x=64 (unverified).
- Mr. Domino step 7: DMN animation SOLVED for the 90-vertex chunks. Frames are [u32 90][90 x (dx,dy,dz,pad int16)] spaced 732 bytes; pose = C13.TMD base mesh + deltas. Rendered chunks show coherent limb/body motion. ds/tools/psx_rip/dmn.py reads them. Chunks 3 and 6 use other vertex counts (not mapped yet).
- Mr. Domino step 8: character textures solved. All 5 character prims use page x=320,y=256 which is STAGE13/B1301.TH4 (4bpp, 256 wide); a grey-ramp palette gives the right white body / black face+dots. ds/tools/psx_rip/texview.py renders textured chars (5 distinct characters, incl. mouse-eared and antenna one). C13.TMD entries 5-24 are also DMN-style animation chunks (anim + event pairs per character). Per-prim colour CLUTs for stage props still unmapped.
- Mr. Domino step 9: TH4 layout corrected: 128 halfwords (512 px 4bpp) wide x 256 rows (65536 B); B??00/01/02 -> VRAM hw x 320/448/576 (y0), B??09 (57344 B = 224 rows) -> x320,y256. Earlier "256 wide, streaky" reading was wrong (interleaved halves). Whole casino texture sheet now reads clean. ds/tools/psx_rip/vram.py emulates the stage VRAM + CLUT lookup (PALET rect 704x32 hw at (64,480), origin unverified; ramps look plausible, some props still white/orange = CLUT mapping not fully right).
- Mr. Domino step 10: PALET01.BIN is a sparse VRAM-rect dump (704 hw wide x 32 rows, origin (64,480) fits all used CLUT y rows 480-482/503/505). Populated for CLUT x<~512 (dice etc. now ramp-correct); CLUTs at x>=512 (hundreds of prims, incl. the biggest prop groups) read as blank 0xffff, so those palettes are written at runtime ("Clut Change" strings in STAGEnn.BIN overlay) from somewhere not yet found. STAGE01.DAT is just an 80x128 8bpp TIM (not the source). Next: find the runtime CLUT source in the overlay or capture RAM/VRAM from the emulator.
- Mr. Domino 2 FIRST PLAYABLE SLICE built + run in pcsx_rearmed: games_source/mr_domino_2_psx (PSn00bSDK). Exporter tools/export_assets.py turns the owner's disc (extracted dir) into build_assets_local/ (gitignored, never pushed). Game: stage 1 floor with real textures (roulette/wood), Mr. Domino with his REAL mesh + DMN animation + face texture, D-pad walk, O run, L1/R1 camera, L2 cycles the 7 animation clips, X near the first domino topples a 14-domino chain (points 40 each, STAGE CLEAR). Camera matrix is the mirrored domino_run one: keep export Y-flip only (X flip made the roulette text mirror). Known gaps: blank CLUT palettes (felt shows blue), prop placement of the real stage not decoded, other 4 characters, stages 2-6, no sound.
- Owner feedback: "do you not see how weird the dominoes look?" - correct. First slice dominoes were orange cones: wrong palette (original swaps a white body palette in at run time), plain slab model (obj 10), seen edge-on. Now: obj 11 with a custom white palette and a 45deg camera; they are white slabs but still without pips on the visible face, wrong scale vs real stage spacing, and placed by me not decoded from the stage. Not finished - fix pip face + real placement next.
- Mr. Domino 2 domino fix: prop obj 11 = domino with pips on its +z face (obj 10 plain back). Chain now faces its pip side to the player (yaw +2048 from fall direction, negative tilt), spacing 60, trigger at tilt 250, camera yaw 3800 / 650 back / 520 up so the row fans out. Verified in pcsx_rip: chain topples 14/14, points 40 each, STAGE CLEAR. Still approximate: real stage prop placement, true colours (blank CLUT palettes).
- Mr. Domino 2 character texture FIXED (owner: "you've got the face on the belly"): the in-game character page (VRAM 320,256) is STAGE13/B1305.TH4 (512x224 4bpp: smile head, 5-pip belly, other faces/pips), NOT B1301 (a menu sheet). Also every TH4 is 512px wide (128 hw), never 256. Verified in pcsx_rip: smile on the head, five pips on the belly, walking animation.
- Mr. Domino art dump: ds/tools/psx_rip/export_art.py (+ ffmpeg psxstr for FMV) produced a 27 MB pack for the owner (textures 512px wide grey+colour, TIM menus/backdrops, 1316 OBJ models with UVs, character renders + Domino animation GIFs, stage floor maps, 8 FMV mp4s + 2 music-only streams). Kept local/sent to owner, not committed. STR must be read as raw 2352-byte sectors for ffmpeg.
- Mr. Domino sound dump: ds/tools/psx_rip/export_sound.py. VH header = 32 B + 2048 B program table + 512 B per program of tone attrs, then 256 u16 VAG sizes (/8; entry 0 unused; VAG i = size[i]*8) -> standard PSX ADPCM decode (shift>12 clamp). SET = table of 'pQES' SEQ songs: MIDI = SEQ events after a 15-byte header (res BE16, tempo 3 B, timesig 2 B) wrapped in MThd/MTrk. Verified: 514 WAVs sane, 1079 MIDIs parse with mido (8298 notes). CD Track 2 -> mp3 via ffmpeg s16le 44.1k stereo.
- Wrote docs/MR_DOMINO_2_PLAN.md (true-to-original sequel: findings, what's wrong with the slice, engine systems, intro storyboard, 7 proposed stage themes for owner to pick, art pipeline tools, final ending video, RE still needed, phases A-G, risks). Claimed WP-9.1. F entry psx-mr-domino-formats added.
- Mr. Domino 2: created PRIVATE repo notarealgamestudio/No-One-Can-Stop-Mr-Domino-2 (game/, tools/psx_rip, reference/domino_run_psx, docs/PLAN.md, docs/STATUS.md; no disc assets). Phase A started: original gameplay (run the Stage 1 loop laying dominoes, chain topples behind, gap/caught fails, finish + finale), course traced over original floor (tools/make_track.py), floor height grid from C01 (export heights.bin, clamp 100 so chess pieces aren't floor), 88 dominoes + 7 boxes, 4 trick pads/gadgets. Verified a full lap in pcsx_rearmed. Character facing: yaw = 1024 - track angle shows his back (1-pip head) to the camera. games_source/mr_domino_2_psx mirrors it; new work goes in the private repo.
