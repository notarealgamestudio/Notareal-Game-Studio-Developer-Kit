# Tony Soprano Pro Skater (DS) - what was wrong, what fixed it

## The bass-only track is out of the soundtrack (2026-12-20, eighth pass)
Owner: "there's this track that's just like drums only or bass only that was supposed to be taken out and it looks like you put it back in the game at some point".

**What it was.** `tools/tony_soundtrack.musc` (the ten songs restored on 11 December from commit `4fb7ca3`) had a tenth level
song, song 9, with 572 bass notes and no kick, snare, hat, clap, lead or pad events: the single fretless-bass "My Name Is
Mud" MIDI ("Rainbow bass : Les Claypool"), in the game since the 7 December soundtrack build. The 7 December build put it
in place of the mistaken second Jerry (also a bass line only), and the 11 December restore of the ten-song MUSC brought a
bass-only track back after the 10 December composed soundtrack. Every song in the 14-song ROM was checked: only song 9 was
one instrument alone.

**Fix.** `tools/tony_soundtrack.musc` now holds the nine full songs (intro, menu and seven level songs; 38,532 B, md5
`7859ec8a62a2b479975e7246988f7a30`). `kit/nrmidi.js` gains `songVoices`, `isBare` and `stripBare`: a song with one
instrument alone (bass only, drums only...), drums with no melody, or melody with no drums is a bare stem and is dropped.
`build_soprano.js` runs `stripBare` on the base soundtrack, the four extra songs and a `--music` folder, and prints any
dropped song. The four extra songs (06929, 12463, 12976, 31342) stay: they each have kick, snare, bass and lead.

**Built.** `node ds/tools/build_soprano.js`: DS `glorified_crew.nds` 947,588 B md5 `ad9790c9d04264a5b2ecf104abf2f6de`,
data 62,352/65,536, verify ok, MUSC 45,440 B with 13 songs (no bare track); N64 `glorified_crew.z64` unchanged 2,101,248 B
md5 `5d95c20bc59aa7a2dc4e06dce28fb2f7`. The ROM pack `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` and its README
carry the new ROM.

**Not checked: the music heard.** Nothing here plays sound, so the result was checked by decoding the MUSC events in the
ROM. On the handheld the level rotation should no longer play a bass-only track.

## Three save slots, title picker and pause save (2026-12-16, WP-7.126)
Owner: "Add three in-game save slots to ICW, Tony Soprano Pro Skater and Moonlight Holler, with a slot picker at the
title screen and saving from the pause menu, the same way Legend of Stevie does."

1. **Store.** `skate3d.c` now keeps a `TSS1` settings block at byte 0 and three slot records: type 1 chips at
   64 / 128 / 192, type 2 at 1024 + 128*i, type 3 at 1024 + 256*i (type 3 erases sector 0 and writes all three).
   A RAM mirror holds the records when no chip answers.
2. **Title picker.** After PRESS START the title screen has a phase 2 SLOT 1/2/3 picker: UP/DOWN or touch picks,
   A loads a valid slot or starts a new game in an empty slot, X twice erases a slot, B returns to PRESS START.
3. **Pause.** START opens RESUME / SAVE GAME / END RUN / RETURN TO MENU. SAVE GAME writes the active slot and shows
   `SAVED` or `SAVED THIS RUN ONLY`; RETURN TO MENU saves and returns to the picker (`title_skip = 2`). Loading a
   slot marks `look_dirty` only when the skater changed, so the park is not rebuilt needlessly.
4. **Seen in DeSmuME (release ROM, RAM mirror):** picker opened after PRESS START; A picked SLOT 1 and started play;
   pause SAVE GAME set `sv_ram_ok` bit 0 and `activeSlot 0`; RETURN TO MENU returned to the picker. ROM
   `glorified_crew.nds` 592,260 B md5 `166114b213e3d94dd18be803e635015e`; N64 z64 unchanged. **Not seen:** chip
   persistence across power-off, slots 2/3 each walked, erase, DraStic / RG DS Plus / real hardware.

## Gabagool under ramps and the area signs behind the walls (2026-12-15)
Owner: "at the bada bing the gabagool is stuck under a ramp"; earlier: a goal that cannot be reached stops the ending, and the signs
that show what each level is are covered up by ramps, so every level looks like a plain skatepark.

1. **Gabagool inside ramps.** `gb_place()` in `skate3d.c` put every slice at a fixed 1.15 m height and only moved it away from the
   level's two obstacle blocks. On Bada Bing the middle slice at (0.57, 0) landed inside the central funbox ramp (top 1.6 m), and on
   North Caldwell the second slice at (2.36, -9) landed inside the ramp at (0, -10) (surface 1.22 m); a slice under a ramp surface
   cannot be collected on the way over it. Now `gb_surf()` reads the rideable surface at the slice's spot (quarter pipe, ramps,
   wedges, blocks, boxes) and the slice floats 1.15 m above it. Placement also steps clear of obstacle blocks, non-floor boxes, props
   and gap pits with one fixed step direction (the old loop could bounce back and forth near zero). Checked the actual placements in
   the ROM: Bada Bing slices now at y 1.15, 1.62, 2.75, 1.15, 1.15, and North Caldwell 1.15, 2.37, 1.15, 1.62, 1.15; every one is
   above its surface. In DeSmuME, riding the Bada Bing funbox top over the middle slice collected it (`gb_count` 0 -> 1, `gb_got` 4).
   All letters on all five levels were also checked against the same surface model: all are above their ground and in reach.
2. **Area signs hidden by ramps and the back wall.** The dressing rows (brick row, PORK STORE sign, OPEN sign, BARONE truck) were
   drawn on the ground behind the 6-7 m end wall at the -z end, which is also the end behind the player on three of the four levels,
   and the landmark buildings stood beyond the wall so only their roof showed. The new `level_dress()` draws a full-width facade on the
   end the skater faces at spawn, on top of the quarter pipe deck (`|z| = AZ - 0.30`, from the deck up to 7.05 m): North Caldwell
   house front with windows and NORTH CALDWELL, Satriale's brick front with striped awning and SATRIALE'S, Bada Bing dark brick with
   neon lines and BADA BING, Barone yard wall with dumpsters and BARONE SANITATION. The signs sit at 3.4-5.9 m, clear of the
   2.2-3.0 m quarter pipe. Flat lettering on a +z wall is mirrored with `txt_mir` so it reads the right way from the park; the
   pool moved onto the deck corner in North Caldwell; the Satriale's hydrant and crates and the Bada Bing rope posts stay in the park
   and the hidden rows (and their invisible solid props) are gone. Seen in DeSmuME: all four facades and signs render clearly from the
   centre of each level; the game boots normally and the Bada Bing pickup collects.
3. **Build.** `make` in `ds/engine/skate3d` (BlocksDS), then `node ds/tools/build_soprano.js`:
   `ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds` 584,068 B, md5 `5f99ec118c694f601a06f5c18af98dee`, sections
   SKCF,SKPK,SKLV,SKCH,SKLM,ASET,MUSC; N64 `glorified_crew.z64` unchanged (2,101,248 B, md5 `5d95c20bc59aa7a2dc4e06dce28fb2f7`).
   Tests: test_skate_pro 24/24, test_skate_thps 32/32, test_rom_markers 34/34; test_skate_levels 44/45 with one pre-existing
   timing failure (the N64 template `ds/engine/skate64/nr_skate64_n64.z64` is dated before its source; not touched here).
   Not verified: the RG DS Plus, sound, a full run through to the ending, and every pickup collected in real play.

## Manuals, vert air, the coping grind, the Bada Bing wall and the dancers (2026-12-11, eighth pass)
Owner: "I still don't seem to be able to do a manual or a nose manual, and when you grind on the vert ramps it's still
sometimes comes to a full stop, you still don't really catch any air and the bottle being has a wall covering up part of
the vert ramp making it impossible to use and if you recall the dancers are supposed to be walking through as an
obstacle".

1. **Manual.** The chain window is now 60 frames (a full second, was 36), the second direction counts while it is held
   as well as on its press, the speed gate is 0.008 (was 0.02) and the bottom of a ramp no longer refuses it. The
   direction: UP then DOWN is a manual, DOWN then UP a nose manual.
2. **Vert air.** Two rules fought at the lip. The generic ramp launch fired on the flat deck first and gave at most 0.14
   (about 1.4 m), and the vert launch itself was 0.05 + 0.5 x speed, capped at 0.19. The generic launch now leaves the
   quarter pipe alone (from `AZ - 2.4` inward it does not fire) and the vert launch is `0.085 + 0.8 x speed`, kept
   between 0.16 and 0.26: about 4 m at the speed cap.
3. **Coping grind.** X alone on the coping snapped to a lip trick (an axle stall), and a lip trick sets the speed to
   zero for up to 40 frames - the full stop. X alone now grinds along the coping as a 50-50; the pad still picks the
   lip tricks (UP nose stall, DOWN disaster, LEFT invert, RIGHT bluntslide).
4. **The Bada Bing wall.** The back row of scenery was placed with the old 36 x 32 m street coordinates scaled by KZ,
   which on the 68 m arena put Bada Bing's 6 m brick wall on the deck across the far quarter pipe; the velvet rope line
   crossed the near one. The back rows now stand just outside the arena wall, where they rise over it, and the rope runs
   along the side wall.
5. **The dancers.** The three walkers crossed the deck behind the coping, where nobody could reach them. They now walk
   through the flat between the ramps at floor level, in the skater's way; touching one still bails.

Built: `make` in `ds/engine/skate3d` (BlocksDS) and `node ds/tools/build_soprano.js` wrote DS `glorified_crew.nds`
**564,604 B**, md5 `4537880218c237b4019576d563acbc9e`, data 56,416/65,536, sections SKCF,SKPK,SKLV,SKCH,SKLM,ASET,MUSC
(the original ten songs).

**Seen in DeSmuME**, on a test build that starts on the Bada Bing campaign level: the manual starts on UP then DOWN and
holds; the skater rides the far quarter pipe and launches off the lip (height 4.7 m, falling at 0.074 a frame at the top
of the arc); the far ramp is clear, with the brick wall behind the outer wall; one of the walkers is drawn out on the
flat. **Not seen:** a coping grind in this build, a dancer collision, and the handheld.

## The original soundtrack is back (2026-12-11, seventh pass)

## The original soundtrack is back (2026-12-11, seventh pass)
Owner: "the music you put on Tony Soprano is really bad can you put the original music back".

**What was wrong.** The sixth pass gave the ROM six songs from the studio's composer. They are not the songs the game
played before, and the owner does not want them.

**What the game has now.** The ten songs the game shipped with are back: song 0 on the title, song 1 in the menu, and
songs 2 to 9 take turns on the levels (the engine's existing playlist). The song data is the same 40,836 B MUSC payload
the last build that had music carried (commit `4fb7ca3`, ten songs: 2601, 1489, 1881, 9020, 9020, 9020, 5917, 9020, 9012,
8982 frames). It is stored as `ds/tools/tony_soundtrack.musc`, and `ds/tools/build_soprano.js` attaches it instead of
composing songs. A `--music` folder of MIDI files still wins when it is present, and the editor's Music tab still
reaches the ROM through `NR.buildDSSkate`.

Built: `node ds/tools/build_soprano.js` wrote DS `glorified_crew.nds` **564,604 B**, md5
`3868ea9c5a0db3116c14d047fcf964fc`, data 56,416/65,536, sections SKCF,SKPK,SKLV,SKCH,SKLM,ASET,MUSC; the MUSC section is
40,836 B and a host read of the ROM decodes all ten song headers. The ROM booted in DeSmuME: the studio logo, the title
scene and the Bada Bing scene draw. The N64 file is unchanged (2,101,248 B, md5 `5d95c20b`) because its engine has no
music player.

**Not checked: the music heard.** DeSmuME here runs with no sound output, so the songs were checked as data in the ROM
and as the same bytes the earlier build played. The handheld is the test.

## The music is back: six original songs inside the ROM (2026-12-10, sixth pass)
Owner: "it seems like the music got taken off of Tony Soprano so can you add music to the game".

**Why it went quiet.** The engine has a music player and a MUSC data section, but the songs were never in the engine.
`ds/tools/build_soprano.js` read MIDI files from `ds/examples/tony_music/` (git-ignored, not ours to ship) and attached
them as MUSC. When that folder is missing the builder says `music: skipped` and writes a ROM with no MUSC, so the game has
no songs. The skate rebuild of earlier today did exactly that.

**What the game has now.** The builder makes its own music from the studio's composer (`ds/kit/nrmusic.js`: a style preset
plus a seed), so the ROM carries songs without any external file and without copying anyone's recording:

| song | where it plays | style preset | length |
| --- | --- | --- | --- |
| 0 | title card | `metal_doom` | 26.9 s |
| 1 | menu | `vapor_sunset` | 22.6 s |
| 2 | level 1 (North Caldwell) | `metal_gallop` | 11.7 s |
| 3 | level 2 (Satriale's) | `cloud_purple` | 29.1 s |
| 4 | level 3 (Bada Bing) | `world_latin` | 10.8 s |
| 5 | level 4 (Waste Management) | `world_reggae` | 25.4 s |

The level songs follow one another when one ends (the engine's existing playlist), so a long session hears all four.

**How it is built.** `ds/kit/nrmidi.js` gains `M.fromSong` (one composed song to MUSC events) and `M.muscFromSongs` (a
list of them to a MUSC section). Kit tracks become the kick/snare/hat/clap samples, the bass track the bass voice, the top
melodic track the lead (with its echo) and the rest the pad voices, at the composer's tempo. `ds/kit/nrkit.js`
`NR.buildDSSkate` attaches the project's songs as MUSC, so the editor's Music tab (step grid, presets, MIDI and MP3
import) now reaches the DS skate ROM; a project with more songs than the 64 KB block holds loses the last ones with a
warning. `theme.c` `mus_play` wraps a song number past the end and `skate3d.c` starts the level playlist at song 0 when a
game has fewer than three songs, so a short soundtrack plays instead of going silent.

Built: `make` in `ds/engine/skate3d` (BlocksDS) exit 0, then `node ds/tools/build_soprano.js`. DS `glorified_crew.nds`
**564,604 B**, md5 `810c02d1a605be2219fc95fac5062343`, data 21,568/65,536, sections
SKCF,SKPK,SKLV,SKCH,SKLM,MUSC,ASET. The MUSC section is 5,996 B; a host read of the data block decodes all six song
headers and their first events. The N64 build is 2,101,248 B, md5 `5d95c20bc59aa7a2dc4e06dce28fb2f7`; its engine has no
music player, so its data block carries no songs and its game is unchanged.

**Not checked: the music heard.** No DS emulator runs here, so the songs were checked as data in the ROM, not by ear. The
handheld is the test: the title, the menu and each level should play music.

## Ramps, the vert coping grind and manuals (2026-12-10, fifth pass)
Owner, after playing: "the boat ramp still pushes you forward towards the center of the map instead of going up in the air
to do a trick", "it's still easy to get stuck on the vert ramp grinding", "I'm still unable to do a manual or nose manual
... it should be forward and backward to do one and backward and forward to do the other or up and down on the directional
pad". The same three changes are in the N64 engine (`ds/engine/skate64/source/skate64.c`).

1. **A ramp lifts you up.** The launch added only `0.05 + lastrise * 2 + spd * 0.25` to `vy` while the full run-up kept
   carrying the board forward, which reads as a push towards the middle of the park. It is now
   `0.06 + lastrise * 2.6 + spd * 0.55`, a kicker wedge's own `XWedge.lv` is used when it is larger, the result is clamped
   to 0.14..0.30, and the launch trims `spd` to 0.88 so the ramp's push becomes height. The generic drop-off pop rises
   from `0.04 + 0.2 * spd` to `0.06 + 0.3 * spd`. The quarter-pipe lip launch is untouched: it was tuned in the second
   pass and the owner has not reported it since.
2. **A held X no longer sticks the board on the coping.** `cope_catch` decided the wide catch from `keysHeld()`, so a
   held X re-grabbed the coping after every drop-in and after every 40-frame lip stall; that is the "stuck grinding". It
   now takes a second key set and the air branch passes `kd`, so only a fresh X press catches. The lip launch keeps the
   held set: rolling up to the lip with X down to grind it is a deliberate move. The N64 lip launch now tests `kd` too.
3. **The manual chain is wider.** The window is 36 frames (was 14), the speed gate is 0.02 (was 0.04), and the second
   direction counts while it is held as well as on its press edge. UP then DOWN is a manual, DOWN then UP a nose manual.
   The N64 gains the same D-pad chain through `KEY_DUP`/`KEY_DDOWN`, which only the D-pad sets in `hal_n64.c`, so pumping
   the stick never starts one; C-down + up/down still works and the pause page names both.

Built: `make` in `ds/engine/skate3d` (BlocksDS) gives `nr_skate3d.nds` **564,604 B**, md5 `fe655808`; `make` in
`ds/engine/skate64/n64` (libdragon) gives `nr_skate64_n64.z64` **2,101,248 B**, md5 `bd6ea941`. Host tests:
`test_skate_thps` 32/32 against the real N64 `step()`, `test_skate_pro` 24/24, `test_skate_levels` 44/44. **Not played:**
no DS emulator and no N64 emulator here, so the feel of the ramp, the coping and the manual is unseen.

## The landing bounce and the paged move list (2026-12-10, second pass)
Owner: "when you come down from the air on the vert ramp the bottom part of the ramp now wants to bounce you out", and "I
want the move list to go more like this" (the classic THPS list with RG DS Plus button names).

**The bounce: three faults in `ds/engine/skate3d/source/skate3d.c`, all on the way back down.**
1. **A falling vert air could leave the transition.** Only the drift pulled it back, so a tall air, or one the player spun
   round, could come down past the base onto the flat or out over the coping onto the deck; either landing runs `land()`
   in the wrong place. The falling board is now held on the wall face (the "ramp catches the board" rule the ICW air
   already had): past `AZ - 4.0` or above `AZ - 2.25` in z it is snapped back onto the transition and the drift is zeroed.
2. **`land()` turned every vert landing through 180 degrees.** That is right for an air that comes down still facing up
   the wall, but a drop-in (the deck, a lip stall, or an air spun the other way) already travels downhill, so the turn
   fired it back up the ramp. The turn now happens only while the board still heads at the wall
   (`cos(yaw) * sign(sz) > 0`).
3. **The generic drop-off launch ran on the deck behind a quarter pipe.** The `gy - ng > 0.14` test that pops the board
   over a ledge fired before the dedicated drop-in branch, so a board rolling back over the lip got a flat ollie's pop
   and was thrown out over the park instead of dropping in down the wall. That test now skips a deck behind a ramp, and
   the drop-in branch is the one that runs.

Built with BlocksDS (installed again through the Wonderful bootstrap: unpack, `wf-pacman -Syu wf-tools`, add
`[blocksds] Server = https://blocksds.skylyrac.net/packages/rolling/linux/$arch/`, `wf-pacman -S blocksds-toolchain`),
`make` in `ds/engine/skate3d` links `nr_skate3d.nds` **562,556 B** (was 559,484; the move-list strings are the growth).
`node tools/build_soprano.js`: `glorified_crew.nds` **562,556 B**, `verify: ok`, sections SKCF,SKPK,SKLV,SKCH,SKLM,ASET,
data 15,552/65,536. The new strings are in the ROM (`MOVE LIST`, `RG DS PLUS: L1 / L2 = L,  R1 / R2 = R`,
`VARIAL KICKFLIP`, `FEEBLE GRIND`). Tests: `test_skate_levels` 45/45, `test_skate_pro` 24/24, `test_skate_thps` 30/30,
`test_rom_markers` 34/34, `test_fixes` 25/25, `test_kit` 50/50, `test_build_stamp` 14/14 (the studio page and
`launcher.cjs` were rebuilt because they embed this ROM).

**The move list.** `TRICK_LINES` (21 rows, two columns) is now `MOVE_PAGES`, seven pages in the owner's order: BASIC
CONTROLS, FLIP TRICKS, GRAB TRICKS, GRIND TRICKS, LIP TRICKS, MANUALS / FLATLAND / WALL, SPECIALS. Key on top and the
move under it; LEFT/RIGHT, L/R or the touch arrows change page; B or BACK closes it. Every row is a move the engine
really does on this pad. Two limits are printed on the BASIC page and must stay printed: a DS ROM reads only two
shoulders, so on the RG DS Plus L1 and L2 are both L (R1/R2 both R), and the list therefore cannot use four separate
shoulders; and the 900, Double Kickflip Indy, 5-0 Overturn, 1-2-3-4 Manual, pogo, handstand, truck stand, invert and
bluntslide from the owner's list are not in this engine, so they are not printed. The real specials are JABRONI DRIVER,
SATELLITE AIR, DARKSLIDE and CASPER.

Not verified: **nobody has played this ROM.** No DS emulator runs here (the DeSmuME Python bindings are not on PyPI and
the libretro core needs `libGL.so.1`), so the landing, the drop-in and the paged list are built and present in the binary,
not seen. The handheld is the test.

## The vert ramp air: same fix as Jabroni Hawk (2026-12-10)
Owner: "fix the Tony Soprano vert ramps the same way" (after the ICW vert air fix of the same day: a launch that throws the
skater far too high, and a bounce back towards the middle of the park instead of coming back down the wall).

Tony's DS port had the same three faults in `ds/engine/skate3d/source/skate3d.c`:
- **Too much height.** The lip launch was `vy = 0.07 + spd * 1.35`, capped at 0.30, with vert gravity 0.0068. At the cap that
  is a 6.6 m rise over a 2.5 m coping. It is now `vy = 0.050 + spd * 0.50`, capped at 0.19 (about 2.6 m at the cap).
- **The bounce.** The apex turned the skater round in mid-air (`yaw = 180 - h0 - spin`), and `vz_air` was started at
  `0.012 + spd * 0.1` and pulled back from the first air frame (`nz = sz + vz_air`, `vz_air -= 0.0009`). That is the lurch
  towards the middle. The apex no longer turns anything; the air leaves the lip almost straight up (`vz_air = sg * 0.0015`,
  `spd *= 0.95`), and only a falling vert air is drawn back in (`0.0010` a frame), so it lands on the transition.
- **No turn until the landing.** `land()` now turns a vert landing through 180 degrees (`yaw += 180`, wrapped) and resets
  `vturn_done`, so the board rides back down the wall and `yawvis` swings it round over the next frames. The flip-trick spin
  still lands as before (`yaw += spin` first, then the half turn for a vert air).

Measured in DeSmuME on a `-DSK_QUICK -DSK_DBG` build with `ds/tools/skatebot.py` (`place()` the skater, hold UP, read
`dbg_v` every frame), Quarry Plaza, +z quarter pipe (coping 2.52 m, transition z 12.0..14.0):
| run | launch | apex | over the coping | air | lands at z | speed after | heading |
| --- | --- | --- | --- | --- | --- | --- | --- |
| fast run-up from the flat | z 13.98, vy 0.105 | 3.01 m | 0.49 m | 92 frames | 13.53 (transition) | 0.195 | 30 -> 210 (reversed) |
| short run at the lip | z 13.98, vy 0.175 | 4.43 m | 1.91 m | 89 frames | 13.13 (transition) | 0.320 | 0 -> 180 (reversed) |
The heading is constant for the whole air (the old apex flip changed it at the top) and only reverses on the landing. Before
the fix the same launch used vy 0.30, which is a 6.6 m rise, and turned round at the apex.

Shipped: `glorified_crew.nds` 559,484 B, md5 `ccb3cf1d` (`ds/artifacts/tony_soprano_pro_skater/`, `releases/
NOTAREAL_ROMS.zip`, `downloads/Notareal_ROMs_2026-12-10.zip`). The shipped ROM boots to its title card in DeSmuME.
Not checked: the handheld, the feel in the hands, a long wall-to-wall line, the N64 build (its own `skate64.c` is unchanged,
and the regenerated `.z64` is the same patched template as before).

## Career save turned on, and why FAT alone froze the pad (2026-12-09)
The crew lock (Tony alone at the start, one skater per level's gabagool, the mall when all four levels' gabagool is done) was pointless while the career lived in RAM: every unlock died at power off.

Cause of the old freeze, found at last: BlocksDS's DLDI driver autodetects its runtime mode, and a driver that advertises ARM7 support is run on the ARM7. This ROM runs the kit's own ARM7 (`ds/arm7`: sound and pad mailbox only), so the ARM9 waited for a driver that never started, and every button died. DraStic also does not patch a DLDI driver into homebrew (its own readme: "no automatic DLDI patching is performed"), so FAT is not a path to lean on either.

Changes in `ds/engine/skate3d/source/skate3d.c`:
- `skate_save_open()` looks for the cart's backup chip first (`cardEepromGetType()`: EEPROM type 1/2 or FLASH type 3, at least 64 bytes). The record sits at offset 0 as one 64-byte block: magic `0x53505354`, the career fields and a CRC. FLASH sectors are erased before the write, and every write is read back; a chip that does not read back is dropped instead of trusted.
- Only when there is no chip does it try the SD card file (`<rom>.sav`, or `/glorified_crew.sav` when the loader passes no ROM path), and it calls `dldiSetMode(DLDI_MODE_ARM9)` first so the driver can never wait on our ARM7.
- The stats page says `(SAVED)` when a medium was found and `(NOT SAVED)` when not. With neither, the game still plays and keeps the career in RAM.

Also fixed on the way: the shipped artifact had an empty game-data block (the engine template copied straight into `ds/artifacts`), so it had no SKLV campaign, no mall and no ASET. Rebuilt through `node ds/tools/build_soprano.js`: sections SKCF,SKPK,SKLV,SKCH,SKLM,ASET, data 15,552/65,536, ROM 558,460 B. The MIDI folder is absent from this machine, so this ROM has no MUSC section.

Checked: rebuilt with BlocksDS, then run headless in DeSmuME for 1400 frames: the ROM boots, START opens the menu, the menu shows `LEVEL 1: NORTH CALDWELL` and `SKATER: TONY  (LOCKED)`. Both save media fail in DeSmuME (a homebrew ROM gets no save chip and no DLDI card there), `sv_media` stayed 0 and the game stayed RAM-only: no hang, no freeze.
Not checked: a real save. Nothing on this machine writes a DS save chip or an SD card, so neither medium could be written. The owner's handheld is the only test.

Written for the studio AI's memory. Machine-readable versions: `FIXES` in `ds/kit/nrknowledge.js` (ids `ds-3d-*`, `ds-midi-music`, `ds-harness-keys-held`) and entry 11 in `ds/presets/studio_worklog.json`. Date: 2026-11-30.

## The request
Intro: Tony grinds the rim of the Soprano pool while ducks fly off, cut to him crashing through the Bada Bing doors and kickflipping onto the stage with two women dancing, then a title screen of Tony eating a sandwich in front of Satriale's pork store with his board against the building. Four levels that look like the show. Music: Sopranos theme on the intro and press-start screen, Goldfinger on the menu, two more songs on the levels.

## Root causes found (in the order they bit)
1. **Backdrop quads wrapped.** DS vertices are 16-bit fixed point with 12 fractional bits (+/-8 units). Engines scale metres by `SC = 0.25`, so the limit is +/-32 m. The park's sky walls and grass used +/-60 m, which wraps to -1/+1 unit: the skyline was an 8 m box around the origin, and in the new pool scene a lawn quad covered the water. Fix: all backdrop geometry inside +/-29 m (sky 28 m out, 24 m high). Applied to the park, too.
2. **No way to stage a shot.** `skate_draw()` always used the follow camera and the park list. Fix: `scene` id, `cam_on/cam_p/cam_t`, `hide_rider`, and a `scene_extras()` hook. Each scene is its own recorded display list (`scenes_build`, 30000-word pool each) so `build_park`/`rec_reset` can't wipe it. `surf()` returns 0 while a scene is active.
3. **Polygon budget.** 2048 polys / 6144 vertices per frame, each `box()` is 6 quads. Floors and walls are single flat quads (`flat`, `zq`, `xq`), lettering is a 5x7 block font merged into runs (`sign_text`).
4. **Wrong texture/level sameness.** All four levels shared one plaza. Added `level_dress()` (far-wall dressing per level: Soprano hedge/trees/pool, Satriale's brick row, Bada Bing dark brick and neon, Barone yard and truck), per-level ground tint, and facade signs on each landmark (`txt_lm=1` maps `sign_text` onto the building's axes; reading direction is -u).
5. **Cutscene design.** Shots are per-frame scripts (position, pose flags, camera). Pool: grind pose on the coping (`grind=0`, `sy=0.12`), ducks take off by distance to Tony. Club: doors are two rotating leaves plus splinters, kickflip arc `sy = 0.5*f + 1.35*sin(pi*f)` so he clears the 0.5 m stage lip and lands on it. Title: Tony drawn in `scene_extras` with a custom pose, sandwich boxes follow the raised arm, board stands on its nose rotated 75 degrees.
6. **Title flow.** Added a PRESS START phase over the sandwich scene; START there switches music and shows the menu.

## Music
- `ds/kit/nrmidi.js`: MIDI -> `MUSC` section. Drums (GM numbers) -> kick/snare/hat/clap; melodic tracks -> bass (name or avg pitch < 48), pad (chordy, >30% overlapping notes), lead. 60 Hz clock, 3-4 bytes/event, thinned (hats, pads, minor leads, then length) until under a per-song byte budget (13,000 B, max 180 s).
- `theme.c`: `mus_play(n)`, `mus_stop()`, `mus_tick()` (called once per drawn frame from `skate_draw`), `mus_count()`. Uses the existing wavetable voices and drum samples; channels 0-10 and 15 are music, 11-14 sound effects.
- Song order in the data: 0 intro + press-start, 1 menu, 2 even levels, 3 odd levels. `tools/build_soprano.js` picks files named `intro*`, `menu*`, `level1*`, `level2*` from `--music` (default `ds/examples/tony_music`); no folder = no music.
- The MIDI files are copyrighted songs and are NOT committed.

## How it was checked, and what was not
Checked: `make -C engine/skate3d`, `build_soprano.js` verify (sections incl. MUSC, 34,864/65,536 B), DeSmuME screenshots of the pool shot, club shot, press-start, menu and level 1, and the ARM7 mailbox (wr advances, rd catches up, backlog 0 over 600 frames).
Not checked: audio by ear (headless emulator), levels 2-4 far-wall dressing and tints in-game, real hardware. Moveset still lacks revert, wallride and lip tricks. The N64 skate build has none of this; its bottom red band was the same 16-bit framebuffer mis-decode on the stock core and is fixed by the shared 32-bit display (`n64/nr_present32.h`, 2 Dec 2026) — not re-checked on the device.

## Reusable lessons
- If a DS 3D object appears tiny, mirrored or in the wrong place, look for coordinates over 32 m (x0.25).
- Test harness: tap keys ~8 frames with ~14 between, wait ~260 frames for splash+intro, one emulator per process.
- Never claim sound works from a headless run; check the mailbox and say audio was not heard.

## Follow-up: music drowned by sound effects (2026-11-30)
The user heard the MIDI songs only on the menu; in the intro and levels there were only annoying effects that followed the buttons and speed. Mailbox logging showed the music commands were being sent in every scene, so the cause was mixing and timing, not missing data: music was quiet (volume 14-45) against effects at up to 127, and the song clock ran once per drawn frame, so levels under 60 fps played slow (the same 300 frames sent about 1.6x more notes once the clock followed real time). Changes: louder music, effects at 40%, quiet rolling rumble, no looping effects in the intro, timer-based 60 Hz song clock. Still not heard by ear by me; the Dre and Goldfinger MIDIs are also sparse (few bass/pad notes), so they will sound thin whatever the volume. Entry id `ds-music-drowned-by-sfx`.

## Follow-up 2 (2026-11-30): intro silence, sticking, collectibles, bottom screen
- Intro music was inaudible: see `ds-midi-bass-inaudible` (nrmidi.js folds notes up, routes chords to pads, minimum note length).
- Sticking on buildings and stairs: see `ds-stuck-on-solids`. The landmark building sits inside the plaza (4 m ahead and 7 m left of the spawn) and had no collision; it is now solid. Tested in DeSmuME by placing the skater against it: head-on hits turn away and slide off.
- Gabagool: up to 18 floating slices per level (ring of 8, one above each rail, one above each ramp), +150 each, +3000 for all; drawn in `gb_draw`, collected in `gb_collect`.
- Bottom screen: overhead map drawn once into `mapbuf` (`map_build`) with letters (yellow), gabagool (pink) and a red cross for the skater plus a yellow heading dot; TRICKS button opens a pausing trick list; LEVEL SELECT needs two taps and returns to the menu on the level line (`title_skip`).
- Not checked: stair blocks specifically (no stair block in the first level's data), real hardware, audio by ear.

## Career layer, free skate, stats and the 7-song soundtrack (2026-12-02)
Menu is now START GAME / LEVEL / SKATER / FREE SKATE / STATS + RECORDS / CREDITS. Best score per level, goals ever finished and clean levels are tracked; one stat point per first-time goal and per clean level buys SPEED, AIR, BALANCE or SPIN (0-5, applied in cap/ollie/landing/spin code). Free skate has no timer and keeps nothing. Music: intro, menu and five level songs (level n plays its own song, wrapping); MIDIs live in the git-ignored `ds/examples/tony_music/`.
Finding (Joy entry `ds-fatinit-freezes-input`): calling `fatInitDefault()` at boot froze all button input with the kit's own FIFO-less ARM7 (menu stuck, game then started itself). Bisected by building the previous commit (menu moved fine), then removing that one call. Progress therefore lives in RAM only until the ARM7 gets a save path; the save code (`sv_load`/`sv_save`, file `<rom>.sav`) is in place but off.
Harness note: in DeSmuME the menu loop runs well below one pass per emulated frame, so key taps shorter than ~7 frames are missed and a stray A can start the game; hold keys 7+ frames and wait 10+ between presses.

## Studio 3D skate engine (kit/nrarcade.js Sk3): vert ramps, gaps and the run length (2026-12-04)
The studio's playable 3D skategame is Sk3, not the DS ROM, and it had three faults that made an "expanded" park unplayable:
1. **No vert ramp.** The ramps under the quarter-pipe pieces only raised the skater; at the lip the ground dropped 2.2 m and the old code snapped him back to 0 in one frame, so there was no air off a ramp and no trick in it. Now the step follows a transition, remembers the speed carried into it, and leaves the lip with `vy = .032 + speed * .017` (0.05-0.13 m/frame), shows VERT AIR and resets the trick chain - a kickflip in that air scores and lands. A transition face higher than a step is a wall from the side, so you cannot ride through it sideways.
2. **The run was a flat 220 m for every park.** The pieces of the four campaign levels end at 74-120 m, so the letters, the gabagool, the finish and the expanded ground past the last piece could never be reached. `course()` now returns the length it actually built (`z + 6`), and the letters/city/lamps/finish all sit on it.
3. **Gaps were the whole piece minus 4 m** (10 m for a 'gap 90') against an ollie that covers under 3 m, so every gap blocked the rest of the course. A gap is now a 2 m pit inside a full-speed ollie, with run-out either side, and a test proves every gap on every park is clearable.
Also: the park honours `courseWidth` (9-21 m, new "Park width" control in the Arcade tab), the transition pieces sit inside that width, the lip rail is a short coping at the top edge instead of 10 m of rail in mid-air, and the skater is clamped to the real width.
Tests: `ds/tests/test_skate_pro.js` 18/18 (new: vert launch + trick, gap clearance on every park, width/transitions inside the park).

## ICW cabinets (2026-12-02)
- Viper Bros: 8 hand-scripted levels whose layout rules come from parsing Super Mario World (long ground with terraces, enemy groups on high ground, block rows with coin arcs, ~20 screens); the hero is a man, not a block. Only SMW was actually parsed; the Joe & Mac 2 and Kirby's Dream Land 3 ROMs were not analysed.
- Racer: Get Away Drivers handling ported (track-space physics, drift, nitro, rival rubber-banding, traffic).
- Hounds: Desert Ops now plays like the SNES Hounds (30-round magazine + reserve, Y reload, X rifle/pistol, auto-reload with the every-third "COVER ME, I'M RELOADING!", sandbag cover that stops enemy fire, waves, a Warden boss every 5th wave, ammo/med crates, AI squadmate Mercer) on the DS 3D warfare look (tracers, muzzle flash, shadows, camera lean/shake).
- ICW skate (house.c) now uses the Tony Soprano feel: travel heading, vert hang time and apex turn, BIG AIR, revert, delayed combo bank.
Not tested end to end: racer drift/crash/respawn, full playthrough of every Viper level, boss fight and crate pickup in Hounds.

## Vert ramps only popped you up and bounced you back (fixed)
Symptom: riding a quarter pipe gave a fixed pop at the lip (vy 0.14 + spd*0.95, up to 5 m) and no real ramp skating.
Fix in `engine/skate3d/source/skate3d.c`: (1) gravity on the curved transition: climbing sheds speed by slope, rolling down gains it, crouch pumps; (2) launch off the lip with vy = 0.075 + spd*0.9 (cap 0.2); (3) vert gravity 0.0075 so there is time for tricks; (4) `vz_air` drift sends the air out over the coping and back down onto the steep wall (not the flat floor); (5) the deck behind the lip is flat and rollable (`onramp` is only 12..14 m); (6) hold X at the lip to grind the coping; (7) VERT AIR / BIG AIR bonus. Verified by logging sx/sz/sy/spd to RAM (-DSK_QUICK -DSK_DBG): ride up, launch to about 2.3 m above the lip, kickflip + grab + 180 spin, clean landing on the wall (combo banked), roll out. A spin that ends off a half turn correctly bails.

## Pumping up a transition now builds real height (both skates, 2026-12-10)
Owner: pumping on the vert ramps still felt weak in both skating games, and crouching on the way up should earn real
height so he can build bigger airs.
Cause: in `engine/skate3d/source/skate3d.c` the crouch added 0.0035 a frame but slope gravity on the transition took about
0.0053, so a crouched climb still lost speed. The transition speed was capped at 0.22 and the lip capped `vy` at 0.28, so
the pump could not show.
Fix: the transition cap is 0.32, the flat bleeds the extra speed back to 0.20 at 0.003 a frame, the lip turns the pumped
speed into height (`vy = 0.07 + spd*1.35`, cap 0.28 -> 0.30, the engine's own sky clamp), and a vert landing pays the air
time back as speed capped at 0.32. The ICW skate in `house.c` got the same shape, with its own apex fix: the drop is now
aimed at the transition, so a tall air lands on the wall instead of flying over the park.
Measured with `ds/tools/skatebot.py` on a `-DSK_QUICK -DSK_DBG` build, crouch is B (in ICW it is A): no crouch, launch spd
0.124, apex 6.29 m, lands on the wall at z -12.70; B held up the wall, launch spd 0.279, apex 8.72 m, lands at z -13.29
with spd 0.320. About 2.4 m more height.
Shipped 559,484 B. Not verified: the handheld and the feel in the hands.

## Shared moveset: Tony Soprano (DS) and ICW skate now match (added later)
Both `engine/skate3d/source/skate3d.c` and the ICW skate in `house.c` got the same additions, tested in DeSmuME with a RAM trace of the trick string (`combo_str`):
- Flips: VARIAL HEELFLIP (B + up + side) and HARDFLIP (B + down + side) on the ground and in the air; in the air 360 SHOVE-IT (L + B + side) and DOUBLE KICKFLIP (L + B).
- NOLLIE: release the ollie while holding up. MANUAL OLLIE: pop out of a manual with A while L is still held.
- WALLIE: ollie within 2 m of the side wall while heading at it (bounces you off, +120).
- WALL RIDE: in the air at the side wall hold X: you cling and slide along it about half a second, then kick off (+250). WALL PLANT: in the air at the side wall hold A: you push off with extra pop (+150).
- Lip tricks (ICW got these from Tony): AXLE STALL, ROCK TO FAKIE, DISASTER on the coping, plus HANDPLANT (Y during a stall, +300) and DROP IN.
Bugs hit: (1) the manual-ollie line left manual=0 and fell through into the normal ollie line, so one press scored both - the ollie line now also requires !air. (2) Tony clamps sx to AX-1.2 before the wall test, so a wall test at AX-0.7 never fired and the skater just stuck to the wall; the wall is now tested at AX-1.15. (3) ICW has no AX variable (its wall is 17.5), so house.c defines AX 18.2.
Not done: spine transfer, fakie/switch stance. The N64 skate build (engine/skate64) still has the older moveset (no vert, revert, lip tricks or any of the above). Handplant and lip stalls were traced in ICW's park only; Tony's SK_QUICK test park has no quarter pipe, so in Tony they rely on the pre-existing lip code.
Test recipe: build with `make DEFINES="-DSK_QUICK"` (Tony) or HOUSE_TEST plus a skate_run(me) loop (ICW), run a DeSmuME script that presses the keys and reads `combo_str`/`wr_t` from RAM with `nm` addresses; a moving skater turns about 1.4-2 degrees per frame, so lead wall approaches by ~65 frames of turn.

## Why the vert ramp and the end of the course still looked broken (2026-12-04, later the same day)

The owner played the studio after the entry above and reported both faults again. The source was fixed and its tests passed, because the tests load `kit/nrarcade.js`; the program does not. `ds/launcher/studio.html` is build output copied from `ds/dist/notareal_studio.html`, which is gitignored, so the only staleness guard (`tests/test_build_stamp.js` comparing the page to a fresh build) has always been skipped in CI. The page the owner opened was the 2026-12-03 23:35 build: no `onRamp`, no `rampSpeed`, no `VERT AIR`, i.e. the pre-fix Sk3.

Reproduced in the running page (Cloud browser, `ds/launcher/studio.html` served over HTTP): `String(NRArcade.NRSkate.create)` had no `VERT AIR`/`onRamp`/`rampSpeed`/`courseWidth`, and a skater driven at the quarter pipe on the Skate Park spot reported 0 air frames, 0 m peak, 0 tricks - the old engine did not even lift him onto the face. After the rebuild the same drive reaches the lip in 285 frames, shows VERT AIR, peaks at 4.0 m over a 2.2 m lip, scores a FS Pop Shove-it in the air, lands with PERFECT LANDING and banks +150.

Reachable courses in the rebuilt page: an autopilot (hold Up, ollie the gaps) rides all three stock parks and all four Glorified Crew levels from the start line to `z > P.len` - 247/243 m, 272/268 m, 323/319 m, 119/115 m, 116/112 m, 116/112 m, 130/126 m - with no bails and no fall-through, so the expanded end of every park is skateable.

What changed:
- `editor/build_editor.py` writes `const NR_SRC_HASH` (sha256 prefix over every `kit/**.js` except the four node-only modules, plus every `editor/*.js`) next to `NR_BUILD`.
- `tests/test_build_stamp.js` recomputes that hash from the checkout (14 checks, was 11) and fails when a shipped page was built from other sources. This is the check that would have caught both stale-page incidents.
- `launcher/studio.html` and `launcher/desktop/launcher.cjs` rebuilt from these sources at 2026-12-04 21:52 UTC. The esbuild line is the one in `launcher/build_desktop.sh` with `--external:'*/vendor/facefinder'` (the plain `--external:../kit/vendor/facefinder` no longer matches the dynamic require, and esbuild then tries to bundle the binary cascade and fails).
- `tests/test_skate_pro.js` gains "a player can ride every park from the start line to the finish" (19 checks, was 18).

Not verified: the Windows package (`downloads/*.part*`) was not rebuilt (no Electron here); the desktop program itself could not be launched in this headless VM (it exits trying to open a browser with xdg-open), so the rebuilt `launcher.cjs` was checked with `node --check` and its `NR_BUILD`/`NR_SRC_HASH` only.

## Follow-up 3 (2026-12-05): mid-air tricks on vert ramps (the studio page's Sk3 engine)

Reported: "you still can't do tricks midair on vert ramps, it's supposed to have the same controls and moves as the Tony Hawk games."

What was actually wrong, in the engine the studio page plays (`kit/nrarcade.js`, `NRArcade.NRSkate`):

1. **There was no vert ramp to ride.** A `qp`/`bowl` piece was two narrow strips at the sides of the lane that rose *along* the run, not across it. Riding down the middle (holding Up, the way anyone plays) you never entered one, and there was no transition behind the lip, so the only air was a fly-off the end of a strip onto the flat.
2. **The vert air had no behaviour of its own.** The launch set `s.vertT = 1` and nothing ever read it. The skater flew across the course at full speed and landed on whatever was next, which left room for about one trick. `land()` had no vert case either.

The fix:

- A `qp`/`bowl` piece is now a **full-width vert ramp**: an up transition across the lane to the lip, then the matching down transition behind it. You hit it by holding Up.
- The launch fires **by position at the lip** (the last 0.45 m of a rising transition), not by waiting for the surface to stop rising - that check missed the apex frame and the skater rolled over the spine instead.
- A **vert air** hangs longer (gravity x0.92, starting from the speed carried up the transition) and keeps its drift over the transition instead of sailing across the flat, so you come down on the far transition.
- In it, the THPS moves all work and chain: **X flips** (a second flip unlocks at 55% of the previous one instead of 90%), **Z+X advanced flips**, **V specials**, **C grabs** (which now score while held), and **arrow spins** at 1.2x rate. Landing still needs the board down and the spin within the landing window.
- **North Caldwell and Satriale's had no vert ramp at all**; each gained a `qp 140` piece, so all four Glorified Crew levels have one.

Checked headlessly (`ds/tests/test_skate_pro.js`, 21/21): riding each level's vert ramp launches a vert air of about 89 frames, peaks about 2 m over a 2.2 m lip, takes two flips + a held grab + a 180 in one air, banks ~2,000 and lands back on the transition without a bail. The older "vert ramp launches the skater" test, the gap tests and "a player can ride every park from the start line to the finish" still pass.

Not checked: no browser or emulator here, so the ramp was not looked at on screen and no sound was heard; this is the PC/HTML Sk3 engine, not the DS ROM (`engine/skate3d` had its own vert air, hang time and air tricks before this and this machine cannot rebuild a ROM). The studio page and the desktop program were rebuilt from source so the packaged copies carry the new engine (`test_build_stamp` 14/14).

## Follow-up 4 (2026-12-05): revert, wall ride and lip tricks

The gaps left on the moveset list were the ones the DS engine had and the studio page's Sk3 engine did not: revert, wallride and lip tricks. R was an unused key in the browser engine, so all three are on it - it is the transition button, and what it does depends on where the skater is:

- **Revert (R on the ground, within 24 frames of a vert landing).** `land()` now remembers the air was a vert air and opens a revert window. Pressing R in it scores `REVERT` (120), resets the combo timer to 150 frames so the combo survives the landing, and gives back a little speed - the THPS way of chaining a vert air into a manual or another trick.
- **Wall ride (R in the air at the side of the park).** Sticks the skater to the wall at x = +/- (width/2 - 0.45), holds height, slides along it at the carried speed and scores while it lasts (34 frames, or until Z/R). It drops off with a small pop.
- **Lip stall (hold R on the way up a vert ramp).** Instead of launching, the skater stalls on the coping with a balance meter (arrows correct it, the HUD shows `LIP STALL`). Z drops back into a vert air, scoring `DROP IN` (100), so a stall starts a full vert line; drifting past the balance point bails with "lost the lip".

Checked headlessly in `tests/test_skate_pro.js` (24/24): a vert air opens the revert window and R scores REVERT with the combo still alive; R at the wall sticks, holds x and y, slides, then drops off; R on the ramp reaches the lip, stalls, and Z drops into a vert air with LIP STALL + DROP IN in the combo. The whole earlier skate suite still passes.

Not checked: no browser here, so the lip balance bar and the wall pose were not looked at, and nothing was heard. The DS ROM is unchanged and cannot be rebuilt on this machine (no BlocksDS/ARM toolchain); its `engine/skate3d` already had revert, wallride and lip stalls in C.

## Follow-up 5 (2026-12-05): quarter pipes in the DS/N64 campaign

The neighbourhoods had air off the kickers but no wall at the ends to launch from, so a vert line was not possible. Each level record carries a `qh` (quarter-pipe height in metres, byte 1 of its 224-byte park record) and both ROM engines build the transition and the deck from it, so this is data only:

| level | before | after |
| --- | --- | --- |
| North Caldwell | `qh: 0` | `qh: 2.2` |
| Satriale's | `qh: 0` | `qh: 2.2` |
| Waste Management | `qh: 0` | `qh: 2.2` |
| Bada Bing | `qh: 3.0` | unchanged |
| The Mall | `qh: 0` | unchanged (it is a building, not a bowl) |

Riding up the `±z` walls now launches, the coping can be ground, grabs/flips/spins work in the air, and the deck behind the lip can be rolled on. Nothing else in a level sits in the ramp band (`|z|` 29.8-31.8 m): the furthest rail is at 26 m and the furthest letter at 28.5 m, so no rail or letter is buried under the new deck.

**The DS clamp that had to change with it.** The DS engine held the skater inside `sz ∈ ±15 m` with a literal, left over from the old 32 m slab, while a campaign level is 68 m deep (`arena.az 34` → `AZ = 34`). On a level with `qh` that put the whole ramp out of reach - Bada Bing's existing quarter pipe and two of its letters were unreachable, and every campaign spawn was being snapped back to `z = ±15` on the first frame. `skate3d.c` now clamps `sz` to `AZ - 1.2 m` like it already did for `sx`; the old default park is unchanged because its `AZ` is 16.2. The N64 engine never had that clamp, so it needed no change.

Checked: `test_skate_levels` (the three levels carry `qh: 2.2`, the value reaches the park record as 22, and the DS clamp follows `AZ`), plus `test_skate64`, `test_skate_pro`, `test_fixes`, `test_kit`, `test_capabilities`, `test_build_stamp` and `test_tools`. Both campaign ROMs were rebuilt with `tools/build_soprano.js` and verified by `NRVerify`.

Not checked: no DS emulator or N64 emulator here, so nobody has actually skated the new quarter pipes - the build is verified as a ROM, not as played gameplay. The rebuilt `.nds` is patched from the **prebuilt** engine, which still contains the old ±15 m clamp: the quarter pipes are drawn in it but only reachable once `engine/skate3d` is rebuilt with the one-line fix above (needs the BlocksDS/ARM toolchain). The `.z64` picks up the new data and its engine has no clamp, so the N64 campaign is the one to try.

## Follow-up 6 (2026-12-05): a launch ramp the shipping DS ROM can actually reach

Follow-up 5 was honest about its limit and the limit bit: the `.nds` is patched into the **prebuilt** DS engine
(`engine/skate3d/nr_skate3d.nds`, built at `34c3256c`), and that binary still has the literal `sz ∈ ±15 m` clamp. The
`AZ - 1.2 m` clamp is only in the C source, which cannot be assembled here, so on the shipping DS ROM the quarter
pipes were drawn at `±31.8 m` and unreachable - a player saw a transition at the far end and hit an invisible wall
15 m from the middle.

The fix is data only, and works on both ROMs because it does not touch the quarter pipes or the arena:

| level | ramp added (replacing its out-of-reach kicker) | where |
| --- | --- | --- |
| North Caldwell | `h 2.8`, `hd 3.6`, `hw 6`, kind 0 (spine) | `z 12` |
| Satriale's | `h 2.8`, `hd 3.6`, `hw 5.5` | `z 12` |
| Bada Bing | `h 2.8`, `hd 3.6`, `hw 6` | `z -12` |
| Waste Management | `h 2.8`, `hd 3.6`, `hw 5.5` | `z 12` |

Each neighbourhood already had four ramps and the park record holds four, so the tall one replaces the kicker that sat
furthest out (North Caldwell `z 16`, Satriale's `z 22`, Bada Bing `z -20`) or was raised in place (Waste Management
`z 12`, `h 1.4` → `2.8`). A kind 0 ramp is `h * (1 - |dz| / hd)` - a spine you ride up from either side - and the
engine's ramp launch fires when the ground stops rising at the top: `vy = 0.05 + lastrise * 2 + spd * 0.25`. At the
top speed (0.17 m/frame) the 0.78 slope gives `lastrise 0.13` and `vy 0.36`, about 65 frames of air peaking 5.8 m
above the 2.8 m top; at half speed it is still 48 frames and 3.2 m up. `|z| + the run-up` stays inside the 15 m band,
so nothing about it depends on the C clamp fix.

The quarter pipes stay exactly as they were (`qh 2.2 / 2.2 / 3.0 / 2.2`, arena `az 34`), so the N64 keeps its wall
ramps and gains the launch ramp; the DS gains a vert-height launch it can reach today. On the DS the spine is a
kicker, not a wall: it does not set the engine's `vert` flag, so there are no vert-air bonuses or lip stalls on it -
those still need the rebuilt engine.

Checked: `test_skate_levels` (42/42; four new tests: every level has a ramp at least 2.5 m tall inside the 15 m band,
its slope is at least 0.6, it is kind 0, and its bytes reach the campaign record), the built `.nds` and `.z64` read
back with the ramp at `[0,12 hw6 hd3.6 h2.8 k0]` and the same `qh` values as before, plus `test_skate64`,
`test_skate_pro`, `test_bmac`, `test_fixes`, `test_kit`, `test_capabilities`, `test_tools` and `test_build_stamp`
after rebuilding the studio page.

Not checked: no DS or N64 emulator here, so nobody has ridden the new ramp; the launch figures above are the engine's
own arithmetic applied to the shipped numbers, not gameplay. The DS ROM still cannot show a true quarter pipe until
`engine/skate3d` is rebuilt with the clamp fix (BlocksDS/ARM, absent here).

## Follow-up 7 (2026-12-06): the DS engine itself rebuilt - real quarter pipes and the vert flag

Follow-ups 5 and 6 were data-only: the walls were in the park records, but the shipping `.nds` was a template compiled
before the quarter-pipe code, so on the DS the player only ever saw a kicker. This one is an **engine-C change**. The
BlocksDS/ARM toolchain is installed in this container and `ds/engine/skate3d` is rebuilt from source, so the shipped ROM
now carries the real thing.

Toolchain (Wonderful Toolchain + BlocksDS):
- Bootstrap + `blocksds-toolchain` 2.0.1 from `wonderful.asie.pl` / `blocksds.skylyrac.net`: ~169 MB downloaded, **732 MB on
  disk**. It lives at `/tmp/wonderful`, not `/opt/wonderful`: this container has no working `sudo` ("no new privileges"),
  so `BLOCKSDS` / `BLOCKSDSEXT` are pointed at `/tmp/wonderful/thirdparty/blocksds/{core,external}` explicitly.
- Compiler: `arm-none-eabi-gcc (Wonderful toolchain) 16.2.0`, picolibc, libnds, ndstool 2.0.1.
- `/tmp` is outside the checkpointed workspace, so after a restore the toolchain has to be installed again
  (`wf-installer.sh` into `/tmp/wonderful`, then `wf-config repo enable blocksds` and `wf-pacman -S blocksds-toolchain`).

No C source changed - it did not need to. `source/skate3d.c` already held the whole feature and had only ever been
compiled for the studio page; the DS template predated it. What the rebuilt ROM now does:

| element | in the engine now |
| --- | --- |
| transition | true quarter circle, 16 slices, `y = qh * (1 - cos(t * pi/2))`, both walls, deck behind the lip |
| coping | a `kind 2` rail along each lip at `qh + 0.05`, so grinds and lip stalls read as vert, not as a wall |
| reach | the movement clamp follows the park: `|z| <= AZ - 1.2` (was a fixed 15 m that stopped short of `AZ - 2.2`) |
| vert flag | crossing `AZ - 2.2` at the lip sets `air`, `vert` and `sy = qh`; drop-in at `AZ - 1.3` |
| tricks | `X` lip stall on the coping, `REVERT` after a vert landing, `VERT AIR` over 22 units and `BIG AIR` over 44 |
| skyline | coping boxes, the deck plane and the vert-height gaps in the far wall |

Build and data, all from this turn:

- `make` in `ds/engine/skate3d`: exit 0. `build/nr_skate3d.elf` 1,566,804 bytes, `nr_skate3d.nds` **545,148 bytes**.
  The template that shipped until now was 542,076 bytes (built at `34c3256c`), i.e. this is a different engine binary.
- `node tools/build_soprano.js`: `glorified_crew.nds` 545,148 bytes and `glorified_crew.z64` 2,101,248 bytes, both
  `verify: ok` with sections `SKCF SKPK SKLV SKCH SKLM ASET` / `SKCF SKPK SKLV SKCH SKLM`.
- Read back out of the finished `.nds` (5 SKLV records, record = title[24], seconds, goal, 224-byte park blob):

| level | quarter pipe | arena `az` | ramps |
| --- | --- | --- | --- |
| North Caldwell | `qh 2.2` | 34 m | `(0,-10) h1.6 spine`, `(-18,0) h1.3 kicker`, `(20,2) h2.0 spine`, `(0,12) h2.8 spine` |
| Satriale's | `qh 2.2` | 34 m | `(0,-6) h1.5`, `(-16,6) h1.2 kicker`, `(18,0) h2.0`, `(8,12) h2.8` |
| Bada Bing | `qh 3.0` | 34 m | `(0,0) h1.6 kicker`, `(-20,4) h1.6`, `(22,-4) h1.8`, `(0,-12) h2.8` |
| Waste Management | `qh 2.2` | 34 m | `(0,-5) h1.7`, `(-22,-2) h1.4 kicker`, `(24,-4) h2.2`, `(-6,12) h2.8` |
| The Mall | `qh 0` | 0 m | `(12.5,-1) h0.7` (flat, as designed) |

The `qh 2.8` launch spines from Follow-up 6 stay, so a level has both a wall it can now reach and a kicker in the middle.

Checked: `make` exit 0; `test_skate_levels` 42/42, `test_skate64` 6, `test_skate_pro` 24, `test_bmac` 29, `test_fixes` 25,
`test_build_stamp` 14, `test_kit` 49, `test_capabilities` 27, `test_tools` 54, `test_verify` 39, `test_assets` 9,
`test_romid` 14, and the ten `test_mon*` suites, all exit 0.

Not checked: there is no DS or N64 emulator in this container, so nobody has ridden the rebuilt ROM - the quarter pipes,
the vert flag, the lip stalls and the drop-ins are built and present in the binary, not observed. `test_monpc` still
fails upstream (unchanged since `4c32f970`). The rebuilt engine has not been tried on hardware.

## Follow-up 8 (2026-12-09): a bigger moveset, a real grind line, and five slices of gabagool

The owner played the DS build on the RG DS Plus and said the move set was too small, there was too much gabagool
(5 a level, spread everywhere), grinding felt mechanical and did not lead into other tricks, and it should feel like a
skating game. All four are `ds/engine/skate3d/source/skate3d.c` changes; the N64 engine and the studio page's Sk3 were
not touched.

**The trick list was wrong, which is a large part of why the moveset felt small.** `TRICK_LINES` had the pad one key
off: it said B = kickflip, Y = grab, when the code and the American Sk8land layout are B crouch / ollie, Y flip, A grab,
X grind, L manual, R revert. A player reading the list pressed the wrong buttons. It is rewritten with the real pad and
now lists 18 moves in two columns, key on top and the move under it, in place of the 12 rows.

**More tricks, all on keys that were free:**
- Air flips on R + Y: **LASER FLIP** (R+Y+UP), **360 HARDSPIN** (R+Y+DOWN), **FINGERFLIP** (R+Y).
- Ground flips on R + Y: **BONELESS** (R+Y, or R+Y+UP), **NO COMPLY** (R+Y+DOWN), **FINGERFLIP** (R+Y+SIDE).
- Grabs are 9, not 6: **MUTE** (A+L), **BENIHANA** (A+L+UP), **CROSSBONE** (A+L+DOWN).
- Grinds are 8, not 4: **SMITH GRIND** (X+L), **HURRICANE** (X+L+SIDE), **CROOKED GRIND** (X+DOWN+SIDE) join
  50-50, nosegrind, 5-0, boardslide and noseslide. The lip tricks moved to 8..10 and DARKSLIDE to 11.

**Grinding.** Three things made it read as mechanical:
1. **The snap window.** It was 1.34 m sideways and -0.9 .. +1.6 m high; it is now 1.84 m and -1.2 .. +1.9 m, so lining a
   rail up is not a pixel task.
2. **The balance.** The rail had the same random walk as a lip pose, a weak LEFT/RIGHT correction and a bail at 1.3;
   it now drifts less, LEFT/RIGHT corrects more than twice as hard, and the bail point is 1.8.
3. **Getting out of it.** UP/DOWN on a rail now **steps to the next grind** instead of waiting for the end of the rail.
   B presses as well as releases to ollie out (a fresh press used to do nothing if B was already up), and leaving a grind
   sets `ln_air`.

**`ln_air`: the combo now survives a grind.** A landing after a grind, manual or revert opens a 30-frame window instead
of 14, and an ollie in that window does **not** bank the combo (it used to bank on every plain landing). So grind ->
ollie -> flip/grab/manual is one line, the way THPS plays. `ln_air` clears when the combo banks or the skater bails.

**Gabagool.** `GBN` 18 -> 5 (`gb_place`). It was a ring of 8 round the area plus one above every rail and every ramp, so
slices sat in every direction. It is now one trail of five down the middle of the run, in order, on a gentle slalom, with
the same nudge out of blocks. The 150 a slice, the +3000 for all five, `GABAGOOL n/5` on the HUD, the map dots and the
"all gabagool" ending condition all follow from `gb_n`, so they needed no change.

Checked: the ARM toolchain was installed here again (BlocksDS through the Wonderful bootstrap: `wf-pacman -Syu wf-tools`,
`wf-config repo enable blocksds`, `wf-pacman -S blocksds-toolchain`) and `make` in `ds/engine/skate3d` links
`nr_skate3d.nds`; `node tools/build_soprano.js` writes `glorified_crew.nds` **552,316 bytes** (was 545,148) and
`glorified_crew.z64` 2,101,248 bytes, both `verify: ok` with sections `SKCF,SKPK,SKLV,SKCH,SKLM,ASET`. The new move names
are in the ROM (`SMITH GRIND`, `HURRICANE`, `LASER FLIP`, `BENIHANA`, `CROSSBONE`, `SWITCH GRIND`).
`test_skate_levels`, `test_rom_markers`, `test_skate_pro` (24/24), `test_skate_thps`, `test_kit` and `test_build_stamp`
all exit 0.

Not checked: **nobody has skated this ROM.** There is still no DS emulator here, so the grind feel, the balance, the
UP/DOWN grind switch, `ln_air`, the new tricks and the five-slice trail are built into the binary, not seen. The N64
campaign got the same data but not the new moveset, and the studio page's Sk3 engine is unchanged.

## Follow-up 9 (2026-12-09, later): more moves, and the vert ramp

Owner: "the moves are still lacking and the vert ramps still function kinda wonky". Same file, `skate3d.c`.

**Vert, five faults, all found by reading the ramp code:**
1. **The pump was inverted.** `if (crouch && up < 0) spd += 0.0025f` paid the pump out on the way *down* the transition.
   `up > 0` is the climb, so holding B up the wall did nothing and the game gave you speed for rolling back out. It is
   `up > 0` now, at 0.0035.
2. **Every touch of the lip launched you,** even at walking pace, because the launch had no speed check. It needs
   `spd > 0.05` now; below that you roll over the lip onto the deck.
3. **The deck edge halved your speed** (`spd *= 0.5`) and so did the launch clamp region, which killed the flow. It is
   0.9 now.
4. **The air was short and flat.** Vert gravity 0.0075 / 0.0045 is now 0.0068 / 0.0042, the launch gain went from
   `0.06 + spd*1.1` (cap 0.26) to `0.07 + spd*1.35` (cap 0.28), and the landing gives back `air_t * 0.0014` instead of
   `* 0.0009`, so an air out of a pumped ramp is higher and comes back with the speed to go again.
5. **The air drifted sideways** at `fx * spd * 0.4`, which pushed the skater across the face off an angled run-up. It is
   `0.22` now.

**Moves: 5 more.** Rails go to ten grinds: **LIPSLIDE** (X+L+UP) and **FEEBLE GRIND** (X+L+DOWN) join the eight. Lip
stalls go to four: **NOSEPICK** (X+DOWN at the coping). Flips go to two more: **INWARD HEELFLIP** (Y+L+UP) and
**VARIAL KICKFLIP** (Y+L+DOWN). The type indices moved (rails 0..9, lip 10..13, DARKSLIDE 14), so every `gtype` test in
the grind loop was renumbered with them, and the trick list is 21 rows now.

Checked: `make` exit 0, `node tools/build_soprano.js` -> `glorified_crew.nds` 552,316 bytes, `verify: ok`; `LIPSLIDE`,
`NOSEPICK`, `INWARD HEELFLIP`, `FEEBLE GRIND` and `VARIAL KICKFLIP` are in the built ROM; `test_skate_levels`,
`test_rom_markers`, `test_skate_pro`, `test_skate_thps`, `test_fixes`, `test_kit` and `test_build_stamp` pass.

Not checked: still **not played** - no DS emulator here, so the pump, the launch threshold, the longer air and the new
tricks are arithmetic in the binary, not a feel anyone has had. The N64 engine has neither fix.

**Owner's judgement needed on vert:** if it still reads wrong, the four numbers to change are the pump rate, the launch
gain (`spd*1.35`), the vert gravity and the ramp's own geometry (`qh` per level, 2.2 m or 3.0 m, 4.2 m of transition
run). Without a way to see the screen here, those are guesses at the feel.

## Follow-up 10 (2026-12-09, last): as many moves as fit, and textures on the walls and the ground

Owner: "it needs as many moves as we can do on there, it needs to feel like a real skating game and can we improve upon
the textures and graphics giving it a realer look?"

**Moves now (55+ named, all reachable with the pad):**
- **Flips, 14 in the air:** kickflip, heelflip, impossible, treflip, varial heelflip, hardflip, 360 shove-it, double
  kickflip, inward heelflip, varial kickflip, laser flip, 360 hardspin, fingerflip, **hospital flip** (Y+R+side, new).
  On the ground: kickflip, heelflip, impossible, pop shove-it, varial heelflip, hardflip, boneless, no comply,
  fingerflip.
- **Grabs, 13:** indy, nosegrab, tailgrab, melon, stalefish, method, mute, benihana, crossbone, and a second set on the
  R button - **japan air** (A+R), **stiffy** (+up), **chicken salad** (+down), **crail** (+side).
- **Grinds, 10 on rails and ledges:** 50-50, nosegrind, 5-0, boardslide, noseslide, smith, crooked, hurricane, lipslide,
  feeble, switched with UP/DOWN while on the rail.
- **Lip tricks, 4 on the coping:** axle stall, rock to fakie, disaster, nosepick, plus the handplant (A during a stall).
- **Specials:** JABRONI DRIVER (air), **SATELLITE AIR** (vert air, new), DARKSLIDE (grind), CASPER (manual).
- Manuals, nose manual, revert, wall ride, wall plant, wallie, ollie, nollie, drop in, 180/360/540/720/900 spins,
  perfect/sloppy landings.

**Landing grade (new, for the hand-feel):** the engine already measured how far round the board came and how crooked the
landing was. A clean one now scores **PERFECT LANDING** (+120) and a very rough but survived one scores SLOPPY (+15),
so a clean line pays more than a scrappy one that scrapes through.

**Graphics - two changes, both cheap:**
1. **The plaza walls are textured.** The asset library already carried a WALL texture (64x64, 4bpp) that this engine never
   used, so the side and south walls were flat colour. They are now one quad each in the brick/panel texture, tiled about
   every 1.6 m: 3 quads, 12 vertices, and it falls back to the old colour when the game has no WALL texture (`tWallL`).
2. **The ground reads as used.** Seventeen flat quads just above the floor: seven oil stains (two tones) and ten cracks,
   spread down the run. 68 vertices. The floor itself was already the LAND tile texture with a per-level tint; the stains
   and cracks sit on top of it.
That is on top of what was already textured: the skyline (SKY), the land tiles (LAND) and the ramp plywood (generated in
code by `make_ramp_tex`). The polygon budget is untouched in any real sense: level 1 was 3256 of 6144 vertices and this
adds about 80.

Checked: `make` exit 0; `node tools/build_soprano.js` -> `glorified_crew.nds` **553,340 bytes**, `verify: ok`; the new
strings (`SATELLITE AIR`, `JAPAN AIR`, `HOSPITAL FLIP`, `PERFECT LANDING`) are in the ROM; `test_skate_levels`,
`test_rom_markers`, `test_skate_pro`, `test_skate_thps`, `test_fixes`, `test_kit` and `test_build_stamp` pass; the studio
page and the desktop bundle were rebuilt because they embed the engine ROM.

Not checked: **still not played** (no DS emulator here) and **the new textures were not looked at**, so nobody knows how
the brick scale and the oil stains read on the actual screen. If a level has no WALL texture in the asset library the
walls stay flat; if the texture is too small or too large the number to change is the `1.6f` in the two `uw`/`vh` lines
of `build_park`. This is DS only: the N64 and the studio page's Sk3 engine have neither the new moves nor the textures.

# Follow-up 11 (2026-12-09): the North Caldwell ramp on top of another ramp

Owner: "on tony soprano on the north caldwell level the ramp before the S seems to be in overtop of another ramp making
it hard to use".

Cause: two things were laid on the same ground. North Caldwell carries one tall spine at (0, 12), 2.8 m high, half width
6 m, half depth 3.6 m, so it covers x -6..6 and z 8.4..15.6 - the last "S" letter floats over it at z 20. The extra
section that dresses the level (`xtras_setup`, `case 0`) added the DRIVEWAY GAP pit at x 1.6..5.0, z 8.2..13.5 with a
0.7 m kicker on each side. The left kicker runs x -1.4..1.6 at z 8.2..13.5, so it sat inside the big spine: two ramps in
one place, and a 0.7 m bump halfway up the 2.8 m one. That is what made it hard to ride.

Fix: the DRIVEWAY GAP moved to the clear lane at x 9.4..12.8, z 8.2..13.5. Same gap, same points, no ramp under it.

The same check found the same fault on two other levels, so those were moved too, in `xtras_setup`:
- Satriale's: DELI ALLEY GAP x 5.2..8.6 -> x 10.5..13.9 (its left kicker clipped the ramp at (0,-6)).
- Bada Bing: VERT GAP x -3..3, z -11.5..-7 -> x 10..14, z -12.6..-8.6 (it sat on the spine at (0,-12)).
- Waste Management: TRUCK YARD GAP x -2.2..1.6 -> x 4..7.4, and z 9..13 -> z 8.4..11.6 so its right kicker clears
  the crate stack at x 8..12, z 12..16 (it sat on the spine at (-6,12)).

Checked: a box test over every gap, its two 3 m kickers, all four ramps and both solid blocks of all four levels reports
no overlap (it reported one for Satriale's and one for Waste Management before the last two moves). `make` in
`ds/engine/skate3d` exit 0, both campaign ROMs rebuilt and `verify: ok`, and `test_skate_levels`, `test_skate_pro`,
`test_rom_markers`, `test_kit` and `test_build_stamp` all pass.

Not checked: **not played and not looked at** - there is no DS emulator here. The numbers say the ramps no longer share
ground; only a run on the Anbernic can say the driveway gap now rides well in its new lane. This is the DS build only:
the N64 and the studio page do not place these extra gaps.

## The crew lock and the save test (2026-12-09)

The owner's rule: you start as Tony only. All the gabagool in a level unlocks the next skater, and all four levels'
gabagool opens the mall. That is now in the game.

* `gb_full` keeps one bit per level, set when every slice of that level's gabagool is picked up (letters are not needed
  for this). It rides in the top half of `SV.full`, so an older save still loads and the record keeps its size.
* `sk_unlocked()` returns 1 + the number of levels whose gabagool is complete, capped at 5. The title menu will not
  cycle past that: with only Tony the pad buzzes and the line reads `SKATER: TONY  (LOCKED)`. The hint under it reads
  `ALL GABAGOOL IN A LEVEL UNLOCKS ONE`.
* `levels_open()` hides the mall (level 5) until all four levels' gabagool is in. Level cycling, the auto-advance after
  a run and the "next level" line all use it.
* The results screen shows `GABAGOOL n/4`, and the level line on the title shows the count too.
* A saved skater above the unlocked count is dropped back to Tony at boot.

### The save (superseded by the 2026-12-09 section at the top of this file)
The career record was already written for `<rom>.sav` through FAT, but the write was off because `fatInitDefault()` at
boot froze every button on the owner's handheld with the kit's own ARM7 (see `docs/plan/SAVE_DEVICE_TEST.md`). Nothing
about that cause is fixed yet, so the change here does not flip the save on in the normal ROM.

Instead the save is compiled into a second ROM: `-DSK_SAVE_TEST` builds `glorified_crew_save_test.nds`, which calls
`fatInitDefault()` in `skate_save_open()` at boot and writes `/glorified_crew.sav` when the loader hands over no ROM
path (DraStic and melonDS hand over none). The test is: does the title screen still take buttons, and does a `.sav`
appear. If it works, delete the `#ifdef SK_SAVE_TEST` guard and the normal ROM saves too. If it freezes, the fix has to
be a save path the kit's ARM7 can serve, as `docs/plan/SAVE_DEVICE_TEST.md` says.

Built: `glorified_crew.nds` 553,340 B (no `.sav` name compiled in, so the save is really off) and
`glorified_crew_save_test.nds` 556,412 B (the `.sav` name is in it). Both link clean with BlocksDS. Neither was run:
there is no DS emulator here.

**Update:** the separate SAVE TEST ROM is gone. The cause of the freeze was found (the DLDI driver was handed to the kit's
ARM7) and the normal ROM now saves on its own, on the cart's save chip first and through FAT in ARM9 mode only as a
fallback: see the 2026-12-09 section at the top.

## Ollie onto the coping and grind it (2026-12-09)

Owner: "i want to be able to ollie onto a vert ramps ledge and grind it instead of being knocked back away from it".
The vert ramp threw the skater off the coping instead of letting the board catch the pipe.

`skate3d.c`:
* `cope_catch()` (new, next to `try_grind`): in the air near a coping line and near its height, the board locks on and
  grinds. X catches the pipe from about 0.6 m away and 0.9 m above or below it; with no X only the board touching the
  pipe within 0.2 m, coming down and not in a vert air, locks on. X alone is a 50-50, X + UP an axle stall, X + DOWN a
  5-0.
* It is called in the air each frame, and at the lip launch in place of the old `try_grind`, so holding X as you come
  off the wall grinds the coping.
* Off the deck and into the ramp is now a drop-in, not a launch: rolling in over the lip sets the skater falling down
  the wall with `vturn_done` set, instead of `vz_air` carrying the board out over the deck and back.

Checked with `ds/tools/skatebot.py` on a `-DSK_QUICK -DSK_DBG` build (state read from `dbg_v`), Quarry Plaza:
* ride up the -z transition at speed with X held: `grind 5` on the coping, `sz -14.00`, `sy 2.25`, combo 384;
* without X the same run launches and comes back (`grind -1`) - the ramp still works as a ramp;
* ollie off the transition with X: `grind 5`, combo 130;
* off the deck (+z, rolling in) with X: `grind 6`, combo 268.
The shipped ROM is rebuilt clean (no debug defines): `glorified_crew.nds` 559,484 B, verify ok, boots to its title.
Not checked: the handheld, and the N64 build (its own `skate64.c` still has the older moveset).

# The owner's button layout (2026-12-10)

Owner: "the shoulder functions can be different but the other buttons that don't require l2 or r2 should be changed to
what I said". Every face button and d-pad move now follows that list. The two shoulders a DS ROM really has keep the
moves the owner did not pin to a face button: L and R spin in the air, L+B is the nollie on the ground, R is the revert
in the landing window.

`skate3d.c`:
* `dirn(dx, dy)` turns the pad into one of nine directions (0 none, 1 up, 2 down, 3 left, 4 right, 5 up-left, 6 up-right,
  7 down-left, 8 down-right). The flips, the grabs, the grinds and the lip catches all pick their move from it, so one
  table describes each family, as in the owner's list.
* Flips (air + Y): LEFT kickflip, RIGHT heelflip, UP impossible, DOWN pop shove-it, UP+LEFT hardflip, UP+RIGHT inward
  heelflip, DOWN+LEFT varial kickflip, DOWN+RIGHT varial heelflip, Y alone kickflip. Y again within 24 frames of the same
  flip replaces it with DOUBLE, and a third tap with TRIPLE, scored at 2x and 3x. `air_t > flip_t + 7` is the debounce.
* Grabs (air + A): LEFT melon, RIGHT indy (method in vert), UP nosegrab, DOWN tailgrab, UP+LEFT crossbone, UP+RIGHT mute,
  DOWN+LEFT benihana, DOWN+RIGHT japan.
* Grinds (rail + X): the direction picks 50-50, boardslide, nosegrind, 5-0, noseslide, crooked, smith or feeble; X twice
  within 16 frames switches to the next grind (`gtap_t`).
* Lip tricks (coping + X): X axle, UP nosepick, DOWN disaster, LEFT/RIGHT rock to fakie.
* Manuals: UP,DOWN manual, DOWN,UP nose manual, X,X pogo, A,A handstand, Y,Y casper, Y+X truck stand, X+A switch foot
  pogo. `man_btn` / `man_btn_t` hold the first key of the pair and reset when a manual starts. The shoulder manual is gone.
* Flat: NO COMPLY is UP then release B (`up2_t`), BONELESS is UP, UP then release B, plain release B is the ollie. The old
  ground R+Y boneless, R+DOWN+Y no comply and air R fingerflip/laser flip sets are removed, so an R press is only a spin
  or a revert.
* Specials (gold bar full, `seq_t` / `seq_a` / `seq_b` keep the last two directions for 40 frames): RIGHT,DOWN+A THE 900
  (a 900 rotation), UP,DOWN+Y DOUBLE KICKFLIP INDY, DOWN,RIGHT+X 5-0 OVERTURN in a 5-0, UP,DOWN+X 1-2-3-4 MANUAL. A+full
  in the air is still SATELLITE AIR in vert and JABRONI DRIVER elsewhere.
* `MOVE_PAGES` now prints those keys and only moves the engine does, and the seven `COACH` cards and `NR.SKATE_COACH` in
  `kit/nrkit.js` were changed with it.

Checked: `make` builds clean (562,556 B), `build_soprano.js` verifies the sections, the ROM strings carry the new list and
coach hints, and the host tests pass (skate_levels 45, skate_pro 24, skate_thps 30, rom_markers 34, fixes 25, kit 50,
build_stamp 14). Not checked: played on hardware or an emulator. There is no DS emulator in this workspace (no
`libGL.so.1`), so no key press was seen to make a move.

## The rest of the owner's list: the moves that were still missing

Owner: "are you not capable of putting the other moves in and making them function?" They are real moves now, not list
rows.

* `TAILSLIDE` is grind id 15, on RIGHT + X. Plain X across the rail is still the boardslide, so both are reachable.
* `INVERT` is lip id 16, on LEFT + X: one hand down on the coping, the board out over the lip (`bpitch 58`, torso back).
* `BLUNTSLIDE` is lip id 17, on RIGHT + X: board across the coping with the tail locked on it and the nose out.
* `NOSE STALL` is the printed name of lip id 13 (UP + X). `OVERCROOK` is the printed name of the right-diagonal crooked
  grind, which shares id 6 with the plain crooked grind (UP + LEFT).
* FEEBLE and SMITH follow the owner's order: Down + Left is the feeble (id 9), Down + Right the smith (id 5).
* `GRIND_N` / `GRIND_P` grew from 15 to 18. `IS_LIP()` and `IS_RAIL()` replace the old `gtype < 10` and
  `gtype >= 10 && gtype <= 13` tests, so the new ids move and balance like their family.
* X or A twice on a rail steps through `RAIL_CYCLE` (50-50, nosegrind, 5-0, boardslide, noseslide, smith, crooked, feeble,
  lipslide, hurricane, tailslide, darkslide). X or A twice at the lip steps through `LIP_CYCLE` (axle, rock to fakie,
  disaster, nose stall, invert, bluntslide). Y on a rail is still the flip out.
* The move list prints the new names and the two cycle rows, so every move above is written on the TRICKS screen.

Checked: `make` exit 0, `build_soprano.js` verify ok, `glorified_crew.nds` 563,580 B, the ROM strings carry TAILSLIDE,
INVERT, BLUNTSLIDE, OVERCROOK, NOSE STALL, HURRICANE, LIPSLIDE and both cycle rows. Host tests: skate_levels 45, skate_pro
24, skate_thps 30, rom_markers 34, fixes 25, kit 50, build_stamp 14, all 0 failed. Not checked: played. There is no DS
emulator here, so no move was seen to score.

---

## The vert grind sticks, and the air has no combos (2026-12-10)

Owner: "you still get stuck grinding vert ramps and still cant do airborne combos on jabroni hawk or tony soprano fix it".

**The stick, both consoles.** A lip stall (a stall on the coping) moves nothing: `gpos` stays put, `spd` is 0, and the only
exits were the ollie button or `stall_t` running out. Two paths led into it and would not let go:

1. After a lip drop-in the board is still on the coping with X still held, and `cope_catch()` only needs X held and a small
   distance, so the very next frame grabbed the coping again and stalled. Holding X meant never leaving the pipe.
2. On the N64 the lip stall waited `stall_t >= 120` (2 s) and only the ollie button could end it.

**Fixed:** a 20-frame `still_t` lockout starts at every drop-in and every ramp-to-ground exit, and `cope_catch()` is not
called while it counts (`if (grind < 0 && !still_t) cope_catch(kh);`), on DS and in Jabroni. A lip now also ends on X (Z on
the N64) or after 40 frames (was 75 on DS/Jabroni, 120 on N64), so the button that drops you in cannot hold you on the
pipe. Jabroni also gets the DS rule that a coping caught out of a vert air is a lip and a coping caught from the ramp is a
travelling grind (`int lip = vert;` in `try_grind()`), instead of making every coping catch a stall.

**The air combos, N64.** The flip fired only when `fabsf(bs) < 1`: the board spins at about 20 degrees a frame, so a second
flip was locked out for roughly 55 frames of a 60-frame air. That is one flip per air, and a flip plus a grab chain in the
same air could not be timed. Now B flips again after `air_t > flip_t + 4`, its 360 is added to `bs`, a flip landed within
26 frames of the last one upgrades the name (DOUBLE, TRIPLE), and `flip_t`/`flip_n` clear in `bail()`, `land()` and
`reset_run()`. The landing still bails on a board that is not round (|bs| > 80), so the spin must be finished, and the
special (full meter, Y) is still checked before the flip window so it never turns into a flip. DS and Jabroni already
allowed a second flip inside 24 frames; their window moved from 5 frames to 4 (DS) and 3 (Jabroni) so a flip and a grab
fit in a vert air.

**Checked:** `node ds/tests/test_skate_thps.js` 32/32, including two new checks: "a second flip in the same air is a
DOUBLE" (B, five frames, B gives `combo_n == 2` and the DOUBLE name) and "Z drops back in from the lip"; the test compiles
`tests/skate64_rules.c`, which `#include`s the real `skate64.c`, so the rule is the shipped code. `make -B` in
`engine/skate64/n64` (the Makefile does not track `../source`; the template `engine/skate64/nr_skate64_n64.z64` is copied
from `n64/` first) and `make` in `engine/skate3d`, then `node tools/build_soprano.js`: `glorified_crew.nds` 563,580 B md5
`4d02bd4a`, `glorified_crew.z64` 2,101,248 B md5 `368b1969`, both verify ok with SKCF,SKPK,SKLV,SKCH,SKLM(,ASET) and the
N64 compat scan PASS. Not checked: played. No DS emulator and no N64 core run here, so no grind and no combo was seen.

## The Tony Hawk spin, landing and ramp rules, in this skater too (2026-12-13)

The owner: "make sure jabroni hawk on icw and tony soprano are both fixed" - the fast spin, the spin plus trick combos
and the ramps. `docs/THPS_REFERENCE.md` section 10 lists the rules and the decompiled sources.

`ds/engine/skate3d/source/skate3d.c`:
* **The spin builds.** It starts at the measured rate (7 off the lip, 9 + the spin stat on the flat) and adds 0.5 a frame
  while R or L is held, to a top of 20. The spin key is still L/R here, because this game's pad uses the D-pad for the
  flip and grab direction and its coach card says L/R. Measured in DeSmuME: `spin` reached 497 degrees in one air.
* **A spin no longer bails.** Only a flip that is nowhere near round (over `70 + 6 x the landing stat`) puts the skater
  down. A short spin scores fewer half turns.
* **The spin is named with the trick and pays the multiplier:** 180 1.5x, 360 2x, 540 3x, 720 5x, 900 9x, two more per
  half past that, on a 100-point base. `air_last` keeps the last flip or grab of the air, so a landing reads
  `540 KICKFLIP`. Measured: a 500-odd degree air banked 1,696 points as part of a two-trick combo.
* **The ramp keeps the momentum.** The climb no longer takes speed (`up > 0` costs 0), the pump adds 0.014, and the top
  speed is 0.44 instead of 0.32; the landing pays air time back up to 0.44 and the flat bleeds that at half the old rate.
* **The quarter pipe lip makes the air.** It launched with the surface rise alone (`lastrise`, about 0.042), which gave a
  13-frame air - too short for a 540, let alone a 900. The board's speed now turns up the wall (`spd * 0.85`), capped at
  the same 0.19 as the ICW skater, so a fast line gets the time to spin. The wedge kickers keep their own authored value.

Seen in DeSmuME with `ds/tools/skatebot.py`: a synthetic vert air held on R reached 497 degrees in one air, the landing
scored (score 4,814 to 6,510) and the screen read `848 x 2 = 1696` - no bail. The game boots and plays.

Not checked: a real ride up a quarter pipe to the new lip speed (the harness teleported the skater rather than riding the
wall), a landed 720/900 by eye, the handheld.

## Second pass the same day: the pad screen out, the landing grade fixed, the coping proved

* **The INPUT TEST screen is gone from the game.** It was a support screen behind L+R in the pause menu, made to prove
  the pad, and the owner does not want it in a shipped build. The pause menu is START to resume and SELECT to end the run
  again. The mailbox fix in `keys_held()` stays, and the numbers it produced are kept in
  `ds/docs/plans/01_TONY_SOPRANO_PRO_SKATER.md` and `shots/tony_input_test_*.png`.
* **A spin no longer marks the landing sloppy.** The grade was the flip error plus the spin's distance past a half turn
  over 72 degrees, so a clean 540 that stopped 60 degrees past square read SLOPPY LANDING. The grade is the flip error
  alone now (the spin nudges it by a fifth of a step), which is what the reference does - a spin never bails.
* **The half-turn bank matches the reference:** `(spin + 132) / 180` instead of `+ 55`, so a 150 degree air pays 180 and a
  500 degree air pays 540.
* **The coping catch works, and it is now proved.** A 0.285 run-up into the far quarter pipe threw a 63 frame vert air;
  X held on the way down caught the coping at frame 63 - `grind` 6, lip trick 20, 220 points, and the skater stands on the
  deck (`shots/tony_coping.png`). The earlier "coping does not work" read was a test window that ended before the board
  came back down to the coping, not a code fault.
* `air_last` is 64 bytes now, so a long trick name cannot be cut short on the scoreboard.

Not checked: the coping on a short (low speed) air, the feel in the hands, the handheld.

## The shipped ROM still had the pad screen (2026-12-13, third pass)

The code change that took the INPUT TEST screen out of `ui.c` did not rebuild this game's ROM. The build in
`ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds` was made before that change and still held the screen: the string
`INPUT TEST` appeared twice in its bytes, and the file was 586,116 B.

`node ds/tools/build_soprano.js` built it again from the current engine: 585,092 B, md5 `881883279d0f84cd02ccf1bed7a00f9d`,
0 hits for `INPUT TEST`, and the verify step reads the sections SKCF, SKPK, SKLV, SKCH, SKLM, ASET and MUSC. The N64 build
(`glorified_crew.z64`, 2,101,248 B) was built in the same run and also has 0 hits. Seen in DeSmuME: the logo, then the
"THE POOL" level card at frame 300; the pause menu was not opened, so the START/SELECT menu was not looked at.

The pack `downloads/Notareal_ROMs_all_updated_2026-12-13.zip` was made again with this ROM (7,394,460 B).

## The air spin is on the direction buttons (2026-12-13, fourth pass)

The owner asked for the direction buttons to turn him in the air and said the two top buttons are L and R, not left and
right. Jabroni Hawk already turned on the D-pad; this skater still read `KEY_L` and `KEY_R` for the spin and gave the pad
only the flip and grab direction.

`sdir` now reads `KEY_LEFT` and `KEY_RIGHT`, so LEFT and RIGHT turn the board in the air, and they still pick the flip
(after Y) and the grab row (after A, with L or R as the row modifier). L and R keep the nollie (L + B), the revert and the
Natas spin. The coach card reads `LEFT / RIGHT IN AIR`, the move list says `LEFT/RIGHT  STEER. IN AIR: SPIN`, and its
L / R row is now the Natas spin.

Driven in DeSmuME with `ds/tools/skatebot.py` on `nr_skate3d.nds`, an ollie then 16 frames held:

* RIGHT: yaw 0 to -147.0 degrees.
* LEFT: yaw 0 to +217.5 degrees.
* R alone: yaw stayed 0.0.
* L alone: yaw stayed 0.0.

With the pad held, the trick rows still fire: Y + RIGHT after an ollie gave `flip_n` 1, and A + RIGHT gave `grab` 28, both
with yaw at -90 degrees, so the spin and the trick run together. The same run checked `statics ok: True`.

ROM `glorified_crew.nds` 585,092 B, md5 `493fc4782ef210d6d92b2e1fb6053e4c`, sections SKCF/SKPK/SKLV/SKCH/SKLM/ASET/MUSC.
Not checked: the feel on the handheld, and Jabroni Hawk in a played air (its code already read the D-pad and is unchanged).

## Return to menu on pause and the ending after the campaign (2026-12-15, WP-7.121)

Owner: "every game should have the option to return to menu option when you pause I played through Tony Soprano pro
skater and rather than showing me the cutscene ending it just looped me back to North Caldwell" and then "I got all
the letters and all the gabagool and it still didn't show the cut scene".

* **Pause menu (`skate3d.c`).** START opens a full-screen PAUSED menu with three choices: RESUME, END RUN and RETURN TO
  MENU. UP/DOWN picks and A chooses; the same rows can be tapped on the touch screen; START or B resumes and SELECT
  ends the run. The timer and the park freeze while paused. RETURN TO MENU stops the loop and returns straight to the
  title menu without advancing the level and without triggering the ending.
* **Ending trigger (`skate3d.c`, `ending_due()`).** The old rule only fired when all four levels had been completed
  clean in one run each (`lv_full` bits 0..3), which a save that collected all letters and all gabagool across runs
  could miss. The ending now plays after a run when any of these is true: Waste Management (level 4) was just finished;
  all four levels are clean; or all four levels have all their gabagool (`gb_full == 15`). The results screen says
  `PRESS A: SEE THE ENDING` whenever the ending is due. Before the cutscene starts the game sets `ending_seen`, saves
  `SV.ending = 1` and resets `CAMP_I = 0`; after the ending it returns to the title menu instead of looping to North
  Caldwell. Returning to menu from pause (`quit == 2`) is checked first and never triggers the ending.
* **Build and checks.** Rebuilt the engine with BlocksDS, then `node ds/tools/build_soprano.js` rebuilt
  `glorified_crew.nds` (588,164 B, md5 `6a071e1415ef82bfda31d5173e00fd5f`, sections SKCF/SKPK/SKLV/SKCH/SKLM/ASET/MUSC;
  N64 file unchanged). Seen in DeSmuME on the release ROM: START paused and froze the timer (8958 after 60 cycles);
  DOWN DOWN highlighted RETURN TO MENU and A returned to the title screen (`title_phase 1`, `menu_sel 1`, `scene 3`),
  and the menu could start a fresh run; finishing level 4 (timer set to 1) showed `PRESS A: SEE THE ENDING`, pressing A
  gave `ending_on 1`, `ending_seen 1`, `SV.ending 1`, and the ending ran to the THE END card; a level 1 run with a
  simulated save of `gb_full = 15` and `lv_full = 0` also showed the ending prompt and started the ending. Not checked:
  the RG DS Plus, DraStic, sound by ear, real-pad play, cartridge saves, or a full manual campaign playthrough.

## 2026-12-16 (WP-7.122): stuck movement, vert-ramp grinds, manuals and hand plant

Owner: "the jabroni hawk and Tony Soprano both have a similar problem where you frequently get stuck and when you grind
vertical ramps you stopped moving, and also I'm having trouble with manuals nose manuals and hand plants again".

- **Vert coping and lockout (`skate3d.c`).** `lip_gt()` now returns -1 when no direction is held; X alone on the coping
is a travelling 50-50/boardslide by angle, while direction+X picks the lip row. `try_grind()` and `cope_catch()` now
skip the rail/coping just left (`g_last`/`g_left`, 24 frames) and the coping while `still_t` is active, and set a
minimum 0.12 rail speed. Tony did not have the ICW rail lockout before, so a held X could re-lock at the coping after a
drop-in; the timers are reset at the start of each run.
- **Lip balance and hand plant (`skate3d.c`).** Lip balance ignores LEFT/RIGHT for the first 10 frames of a stall, so
the UP+LEFT+X entry no longer pushes the handplant toward a bail. A in a lip stall changes `gtype` to `LIP_SET + 5`
(the HANDPLANT pose), resets lip balance and adds the HANDPLANT trick once.
- **Manuals (`skate3d.c`).** Already had the 60-frame window, 0.008 speed gate, held second direction, ramp allowance
and MANUAL OLLIE exit; the existing rows report MANUAL for UP then DOWN and NOSE MANUAL for DOWN then UP.
- **Checks.** Rebuilt engine with BlocksDS and `node ds/tools/build_soprano.js`: `glorified_crew.nds` 589,188 B, md5
`8fa6555ab90ae3e70dc1a702d8fe3f4b`, sections SKCF,SKPK,SKLV,SKCH,SKLM,ASET,MUSC; N64 `glorified_crew.z64` unchanged
(md5 `5d95c20bc59aa7a2dc4e06dce28fb2f7`). In DeSmuME debug probes: UP+DOWN = MANUAL, DOWN+UP = NOSE MANUAL,
B gives MANUAL OLLIE; X alone on the coping grinds with `gtype 0` and `gpos`/`sx` advancing; LEFT+X gives AXLE STALL
and A switches to gtype 25 HANDPLANT with the HANDPLANT trick; UP+LEFT+X gives gtype 25, stays safe while UP+LEFT are
held, auto drops at 40 stall frames and does not re-lock while X is held. NOT VERIFIED: RG DS Plus, DraStic, sound by
ear, real-pad play, feel in the hands.

## 2026-12-18 (WP-7.150): unlockable skaters and four new levels

Owner: unlockable skaters replace Tony in cut scenes; each one skating the first five levels to the results unlocks a
new level; when all four new levels are open Adriana and Feech unlock as playable skaters.

- **Skaters and photos.** Seven looks (`crew_style` 0..6, `SKN[7]`, `SKFACE_TAB[7]`, `SKPORTRAIT_TAB[7]`): Adriana (5)
  in a red tennis outfit with long brown curls and blonde highlights; Feech (6) in brown and charcoal with thick white
  hair. `gen_skate_faces.py` reads the owner's `Adriana_La_Cerva cutscene.jpg` and `feech cut scene.webp` from GitHub
  (`ds/engine/skate3d/refs/faces/`) and wrote 7 wraps (128 px) and 7 portraits (92 px). `Look` gains `hat, chaps, shorts,
  chest_hair` for the leathermen.
- **New levels.** `NR.SKATE_UNLOCK_LEVELS` in `ds/kit/nrkit.js` (STATE PENITENTIARY, MOUNTAIN TRAIL, MOVIE THEATER,
  LEATHER AND LACE) is appended after the mall by `build_soprano.js`, so SKLV carries 9 levels. Geometry is built in code:
  `geo_prison` (drained bowl 0.8*q with coping rails, WEIGHT BENCH GAP, weight lifters, guard towers, sniper bail when
  hugging the walls), `geo_mountain` (slope `(AZ-z)*0.11`, logs and guardrails, poison ivy patches that slow the board
  and press random buttons for 30 frames, CHRIS in the SUV, INTERIOR DECORATOR GAP), `geo_cinema` (CHRIS'S DEBUT screen,
  audience in the MOVIE DEBUT GAP, benches, FILM REELS pickups), `geo_leather` (5 leathermen NPCs, bar, stage, lit dance
  floor with the DANCE FLOOR bonus).
- **Progression and save.** `sk_done` u32 (20 bits at `(sk-1)*5 + level`) is set when skater 1..4 takes level 0..4 to the
  results. Save v2 is 61 B in the 64 B block (9 levels, 8 stats packed 3 bits, 9 clean + 9 gabagool bits, skater and
  ending, `skdone[3]`) and migrates the 41 B V1 and 37 B oldest saves. `sk_has5`, `sk_unlocked` and `levels_open` unlock
  in order: all four neighbourhoods clean -> mall -> Junior/Paulie/Chris/Vito each finish levels 0..4 -> levels 5..8 ->
  Adriana and Feech. The results screen shows NEW LEVEL UNLOCKED! or ADRIANA AND FEECH UNLOCKED!.
- **Cut scenes.** The lead is the chosen skater unless he owns the level (then Tony). `CS_ALT[7][4]` gives lines for
  leads 1..6 in the four original levels; levels 5..8 get two-line intros from the owner and the lead. `-DSK_TEST_LVL=n`
  boots straight into a level for probes.
- **Checks.** DS ROM 946,564 B md5 `dffe94dc6e6897665e178c2ddc1ac42c`, data 57,760/65,536, verify ok, SKLV 9 levels;
  N64 build still four neighbourhoods. test_skate_levels.js 70 passed (1 pre-existing fail: N64 template older than its
  source), test_skate_pro.js 24 passed, test_skate_template.js 79 passed. DeSmuME debug probes: State Penitentiary pool
  and guard towers, Mountain Trail slope/trees/SUV (after fixing the follow camera to ride above the tilted ground),
  Movie Theater CHRIS'S DEBUT screen with audience and FILM REELS, Leather and Lace dance floor with dancers and
  letters. NOT VERIFIED: RG DS Plus, DraStic, sound, real-pad play, full hand-played unlock run.

## 2026-12-19 (WP-7.154): missing faces for every crew member except Tony and Chris after level 1

Owner: "so it seems that you forgot to put everyone's faces on except for Tony and Chris".

- **Cause.** `npc_look_p()` in `ds/engine/skate3d/source/caw.c` painted the face and called `load_tex_pal()` on
  every call, and `set_sk_look()` in `skate3d.c` rebuilds every NPC look (4 dancers, 3 guards, 4 patrons, 5
  leathermen, 2 lifters, SUV Chris) at each title screen park build, level start and cut scene. None of those
  textures were freed: each rebuild leaked 19 x 4 KB textures and 19 x 512 B palettes. The game gives the 3D engine
  banks A, B and D (384 KB) and palette bank F (16 KB); the first level (title park, cut scene, play) used up most
  of it, so the face maps loaded later - Junior on level 2, Paulie on 3, Vito on 4, then Adriana, Feech and the
  owners of the four new levels - failed `glTexImage2D` and their heads were drawn without a face. Tony (0) and
  Chris (3) were loaded by the very first cut scene, so only those two kept faces. The earlier verification missed
  it because every probe booted straight into one cut scene instead of playing a level first.
- **Fix.** `caw.c` caches painted NPC face textures by their six face options (sex, skin, hair, hair colour, eyes,
  beard) in `npc_face_cache[64]`; a repeated NPC look reuses the cached texture id (the portrait is still painted on
  request). Texture use is now flat: 16 unique NPC faces = 64 KB + 16 palettes, base sky/land/wall/ramp/overlay
  textures, and 7 crew face maps x 32 KB = 224 KB, about 340 KB of the 384 KB texture RAM and 21 of 32 palettes.
- **Seen in DeSmuME.** Leak test (4 level loads before the level 2 cut scene): old engine drew Junior's head as a
  blank pale blob, fixed engine drew his face and glasses; loading all 7 crew face maps after that still drew
  Vito's cut scene with faces. Release ROM real play flow (level 1, pause END RUN, level 2, level 3) shows Junior
  with a face at Satriale's and Paulie with a face at Bada Bing; the old ROM left Vito's head blank at the same
  point. Shot `screens/tony_cutscene_face_fix.png` (left old, right fixed). Release ROM 946,564 B md5
  `9465efad53799324d10d332984d897bf`; template `nr_skate3d.nds` 946,564 B md5 `6662dd9f179f86413a84a3beeffd4e6e`.
  NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play, a hand-played campaign as Adriana/Feech; N64
  build unchanged.

## 2026-12-19 (WP-7.155): each skater opens his own level after five levels, with visible progress

Owner: "also I played through all five levels with Paulie and the game doesn't show me any unlocked levels so I don't
know if that's working".

- **Cause.** `levels_open()` in `ds/engine/skate3d/source/skate3d.c` was a strict chain (`if (n > 6 && !sk_has5(2)) n
  = 6;`), and `sk_has5(1)` (Junior) was required before level 6, so five levels with Paulie set his bits in the save
  but no level opened. The results screen said only NEW LEVEL UNLOCKED! when something opened and nothing about
  progress, and the SKATER row of the title menu had no hint about unlocks.
- **Fix.** Level 6 opens with Paulie, Chris or Vito; level 7 with Chris or Vito; level 8 with Vito; level 5 with any of
  the four (the level list is a prefix: after the mall the menu lists level 6 and 7 when Paulie is done). Adriana and
  Feech still need all four. `sk_n5()` counts a skater's finished levels and `SK_OPENS[5]` holds each skater's level
  name. Results line: `NEW LEVEL: MOUNTAIN TRAIL!` when a level opens; otherwise `PAULIE 4/5 - 5/5 OPENS MOUNTAIN
  TRAIL`. Skater menu hint: `PAULIE 5/5 - MOUNTAIN TRAIL OPEN!` or the progress line. Existing saves with Paulie's
  five levels unlock Mountain Trail at once. `-DSK_UNLOCK_TEST=n` debug boot (n=1 menu with Paulie 5/5, n=2 results
  after 5th, n=3 results after 4th) for probes.
- **Seen in DeSmuME.** Test builds: menu showed LEVEL 7: MOUNTAIN TRAIL and started it with Paulie 5/5 and no Junior;
  skater row hint `PAULIE 5/5 - MOUNTAIN TRAIL OPEN!`; results after the fifth level `NEW LEVEL: MOUNTAIN TRAIL!`;
  results after the fourth `PAULIE 4/5 - 5/5 OPENS MOUNTAIN TRAIL`. Release ROM boots and starts level 1. Shot
  `screens/tony_unlock_paulie.png`. Release ROM 947,588 B md5 `4b0ebfb70258a3bf690d3b0efdcf6b05`; template
  947,588 B md5 `49a7af6d022f9289e4fba47dc143ab2d`. NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play, a
  hand-played five-level run; N64 build unchanged.

# WP-7.160 (20 December 2026): movement/gameplay improvements 3-14 from the movement review

Owner asked to skip suggestion 1 (touch specials) and 2 (coach cards) and do the rest of
`docs/TONY_SOPRANO_MOVEMENT_REVIEW.md`.

**DS engine (`engine/skate3d/source/skate3d.c`).**
- UP now pushes: `spd += 0.006f * CF.push_pow` on flat ground up to the cap, so `UP PUSH, ROLL FASTER` is true.
- Crouch charge: holding B stores `crouch_t` (cap 30 frames); release adds up to `+0.020` to the ollie, manual ollie
  and flat flip pop.
- Air attitude and level out: UP/DOWN with no trick button pitch the body/board (`air_att`, drawn on the board and
  torso); UP also walks the board rotation to round at `8 * CF.air_ctl` a frame; R levels the board once per air
  (`lv_t = 24`, `30 * CF.air_ctl` a frame). Double-tap LEFT/RIGHT starts a 6-frame quick 180 (`q180_t`, yaw only, no
  spin points; stated on the move page).
- Generic ramp and wedge launches now add `CF.pop * 0.55` when B is released (same as the quarter-pipe lip).
- Camera: no ground turn when `spd < 0.02`; smoothed `cam_spd` stretches distance; slow air lag in the air; big-air
  lift, pull-back and downward aim tilt.
- Spine/hip transfer: launching over a kind-0 spine sets `xfer_spine`; R in the air over it turns 180 and sets
  `xfer_done`, and landing pays SPINE TRANSFER (misc 3); R in a vert air sets `xfer_hip` and landing pays HIP TRANSFER
  (+350). The old launch-time `add_misc(3)` is gone.
- Switch stance: an odd number of half turns on landing toggles `sw`; a nollie sets `sw`; switch tricks score +10 %;
  landing tolerance is 10 degrees tighter in switch, softened by the ninth stat SWITCH (`SVST[8]`, 2 degrees a point);
  HUD shows SWITCH; move pages mention switch and level-out.
- Bail chain: `bail_tot = 22 + 20 + bail_getup`, `bail_getup = 15..35` from air time; board tumble uses `bail_tot`;
  drawing shows tumble, lie and get-up stages; FREAK OUT window kept.
- Manuals bleed `0.0008` speed a frame; rails bleed `0.9992` a frame; grind ollie-out pop lowered to `0.16`; revert
  slows (`0.96x`); a fresh rail press snaps at 0.9 m and held X keeps the wide 3.4 m.
- Save v3: 62-byte record with nine 3-bit stats (`SVST[9]`, `stb[4]`, SWITCH at index 8), magic `0x53505355`;
  V2 (61 B, eight stats), V1 (41 B) and the old 37-byte record convert; stats screen has nine rows and SWITCH LANDINGS.
- SKCF movement fields: U(18) push power, U(19) push cadence, U(36..51) spin speed, air control, trick speed, landing
  window, balance, turn rate, tuck, pump, vert spin, spin build, max spin, landing base, landing air, lip launch, hang
  time, bail frames. Defaults equal the previous constants; absent/short SKCF keeps defaults.
- `buildDSSkate` writes the fields; `editor_templates.js` adds the DS movement and DS air/bail rows.
- N64 (`engine/skate64/source/skate64.c`): same movement rules ported (UP push, crouch charge, manual/rail tuning,
  attitude/level-out, double-tap 180, transfers, switch and 10 % bonus, bail chain, tight/wide rail snap, SKCF field
  reads). The 107-name book, eight stats/save layout and four landing clips are not ported. No libdragon toolchain is
  installed here, so the N64 source is compiled and tested only by the PC harness (`ds/tests/test_skate_thps.js`,
  41 checks); the N64 engine binary/template was not rebuilt.

**Checked.** DS engine builds with BlocksDS (`make -C ds/engine/skate3d`, 0 errors). Release ROM
`glorified_crew.nds` 950,660 B md5 `7e064987e45c7aaf37075853a6eb5b93`, verify ok (SKCF, SKPK, SKLV, SKCH, SKLM, ASET,
MUSC 13 songs); N64 `glorified_crew.z64` 2,101,248 B md5 `42ffb07a1f3ae09b90afdf8803440221` (new data block, old
engine binary). Headless DeSmuME debug build (`-DSK_QUICK -DSK_DBG`, `ds/tools/skatebot.py`): UP push 0.0425 ->
0.0725 in 5 frames; crouch 2 vs 30 frames ollie vy 0.1931 vs 0.2100; manual 0.150 -> 0.126 in 30 frames; double-tap
LEFT yaw delta +40 over the second press, spin -19.5, q180_t 5; 180 landing sw=1 no bail; high-fall bail bail_tot 77,
getup 35; spine transfer paid 200 pts; camera camyaw 0 at rest. Host tests: `test_skate_thps` 41/41, `test_skate_pro`
24/24, `test_skate64` 6/6, `test_skate_template` 79/79, `test_docs`, `test_fixes`, `test_knowledge`, `test_readme`,
`test_rom_markers` pass; `test_skate_levels` has one expected failure: the N64 template ROM is older than the edited
N64 source (cannot rebuild without libdragon). NOT VERIFIED: real hardware, sound by ear, feel by hand; N64 ROM does
not include the new N64 engine source; full N64 107-name book/eight stats/landing clips not ported; new save v3
migration was checked by code review and source checks, not on-cartridge or with a real old save on hardware.
The editor bundle and packaged page/desktop program were refreshed from the changed kit/editor sources
(`test_build_stamp` 14/0).

## 2026-12-22 (WP-7.163): building signs stay solid, and the skater wall rides building walls

Owner: "on Tony Soprano pro skater some of the signs on the buildings flash on and off and have like little lines going
through them as they disappear and reappear and I also noticed that the walls of buildings dont allow you to wall ride
I want to be able to do wall rides".

**Flashing signs.** The engine draws with the DS Z-buffer (`glFlush(0)`), which is linear between the near and the far
plane. The far plane was 180 GL units at world scale 0.16 (1,125 m), so one depth step was about 3.4 cm, while signs
sat 1-2 cm in front of their boards and walls: every camera move let the letters and their backing cut through each
other. `main.c` now sets the far plane to 24 GL units (150 m, still past the 104 m skyline), a 4.6 mm depth step. The
sign layers are also spread by hand (`skate3d.c`):
- `landmark_body` sign texts sit 10-14 cm in front of their boards (`-0.42/-0.43/-0.37`).
- `level_dress` facade signs use four board layers z1..z4 with 4 cm steps and the text 6-10 cm in front (`tz`); the deck
  railing moved in from `AZ - 0.40` to `AZ - 0.62` (posts and bar in `build_park`) and the deck pool to `AZ - 0.72` to
  make room; the level 3 dumpsters moved to `x = -31.5 + i*7`.
- `geo_mall`: boards/windows/accent bands spread (`xw 14.50`, `xb 14.54`, accent `xw - 0.05`, mall sign letters at
  +-14.40, FOOD COURT lettering at z -18.95). `geo_prison` STATE PEN text at `-D2 + 0.52`; `geo_leather` curtains at
  z 13.96 and stage text at 13.90 (in front of the stage face at 14.0); `geo_club` wainscot -6.44 and sign text -6.31;
  `geo_pork` brick 0.06, display glass 0.27/0.30, meats 0.32..0.39, door glass 0.27/0.30 and text 0.38.

**Wall rides.** Wall riding existed only on the arena side walls and the far wall clamp. Added `wr_face(x, z, y)` after
`solid_centre`: it finds the nearest face of a solid `XBox` (not a floor) or `Obst` that is at least 1 m long and
`h >= y + 0.7` within `WALL_REACH` 0.85 m, and sets `wr_nx/nz` (face normal), `wr_c`, `wr_tx/tz` (ride direction),
`wr_yaw` and `wr_hit` (`200 + i` for an `XBox`, `i + 1` for an `Obst`). A face whose ride direction runs straight into
another solid (a concave corner) is skipped.
- Box-face lock, just before `sx = nx; sz = nz;`: when `air && !vert && sy > 0.35` and X is held with `spd > 0.04` or a
  wall touch this frame (`hit`), the skater snaps to the face at `WALL_GAP` 0.36 m, `wr_t = 30`, `wr_box = 1`,
  `yaw = yawvis = wr_yaw`, `spin = 0`, pays `add_misc(9)` (WALLRIDE, 250) and clears `natas_done` so X still spins
  (NATAS) and B kicks off with WALLIE. While `wr_t > 0 && wr_box` the ride holds the face, and it ends when the face
  behind the skater is no longer `wr_hit` (a corner), when the next 0.41 m along the face is solid, or when the timer
  runs out.
- The far wall (facade) ride now also locks on the deck edge (`qh > 0`, `AZ - 1.3` line) and on the ground line
  (`AZ - 2.2`) of the original, cinema and leather levels: `air && !vert && sy > 0.35 && spd > 0.04 && wr_t == 0 && X`
  starts the ride with `wr_yaw = 90/-90` from `sin(yaw)` and pays WALLRIDE. The arena side wall ride is unchanged
  (`wr_box = 0`); deck clamp, gap and camera constants did not move.

**Checked.** DS engine builds with BlocksDS (0 errors); release ROM `glorified_crew.nds` 953,732 B md5
`b6eebbf5c9099393fa3216137973d1f7`, verify ok (SKCF, SKPK, SKLV, SKCH, SKLM, ASET, MUSC); N64 `glorified_crew.z64`
2,101,248 B md5 `42ffb07a1f3ae09b90afdf8803440221` (old engine binary, new data block). Debug build (`-DSK_DBG`, headless
DeSmuME, `ds/tools/skatebot.py`): level 0 deck facade ollie + hold X gives `wr_t 30, wr_box 0, wr_yaw 90`, +250
WALLRIDE, slides along the facade at z 32.70, +5 a frame; a wall touch with the ollie (spd 0.025, hit 1) gives `wr_t 30,
wr_box 1, wr_hit 203, yaw 0`, x snapped 14.34 -> 14.24 and rides along z; food court back wall gives `wr_box 1,
wr_hit 206` and x advances at z -31.44; a 1.0 m planter (Obst) is ignored; the arena side wall ride still gives
`wr_t > 0` with y rising; the concave corner of the mall shop face (z 25.8) gives no lock. Shots (headless DeSmuME):
level 0 spawn/mid/deck/corner, Satriale's, Bada Bing, Barone Sanitation, mall storefronts, cinema screen and back
wall, Leather and Lace stage; signs and letters single and solid. Release ROM boots through the North Caldwell cut
scene into play (spawn, push, ollie shots). Host tests: `test_fixes`, `test_knowledge`, `test_tasks`, `test_docs`,
`test_rom_markers`, `test_build_stamp`, `test_readme`, `test_skate_thps`, `test_skate_pro`, `test_skate64` pass;
`test_skate_levels` is 77 passed with its one known failure (the N64 template ROM is older than the N64 source and
no libdragon toolchain is installed here). NOT VERIFIED: real hardware (RG DS Plus, DraStic), sound by ear, feel by hand; the flicker was
not captured in motion, so the fix rests on the depth-step calculation and the wider layer gaps, checked in still
frames at several distances and levels. ROM pack `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` repacked;
fix register, knowledge, game page, task board and session log updated.
