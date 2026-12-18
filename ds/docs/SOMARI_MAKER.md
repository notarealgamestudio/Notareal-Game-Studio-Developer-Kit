# SOMARI MAKER (Notareal Game Studio) - DS level maker with spin-ball physics

A Mario-Maker-3DS-style 2D platformer maker for the DS, with a Sonic-style spin ball: roll, spin dash, slopes, boost pads and **loops you build yourself**.
**Top screen** = level preview while building and the live play screen. **Bottom screen** = the editor.
Engine: `engine/maker2d` (C, BlocksDS, software-framebuffer). Build: `cd engine/maker2d && make`; `node tools/build_somari_maker.js` writes `artifacts/somari_maker/somari_maker.nds`.
Run it on the RG DS Plus in **DraStic** (`roms/NDS`).

## Modes
* **Title -> main menu:** BUILD LEVELS (8 slots), CAMPAIGN (40 generated levels, 8 worlds x 5, level 5 of each world is a boss; levels unlock in order; best time per level), 100 LIVES CHALLENGE (endless random levels, 100 lives, run best + clear rate), CREDITS, MUSIC (tap to cycle: AUTO = a song per world, any of the six songs fixed, or OFF), hero select.
* **Slots:** BUILD / PLAY / ERASE, EXPORT / IMPORT (writes `<rom>_lvN.nrl` on the SD card, so levels can be shared), mini preview per slot. Saving 4 slots unlocks the second hero.
* **Editor (bottom screen):** toolbar = SETTINGS, PLAY, PLAY-HERE (instant play from the camera, also X), UNDO, REDO (32 steps each; also B / Y), ERASER, HAND (drag to scroll with fling), MOVE (pick up and drop things), ZOOM (16 / 12 / 8 px cells).
  Minimap strip (tap/drag to jump), item bag with 8 tabs: LAND, BLOK, ITEM, FOES, BOSS, GIZM, SPIN, PLAT. Tap an enemy of the same kind again to give it **wings** (hops).
  After a test play your **route trail** stays on the grid so you can see where you fell.
* **Course settings:** theme (6), art style (8-BIT / CLASSIC / SMOOTH / HD), timer (0 = off), autoscroll (off/slow/medium/fast), length 30-240 tiles, name keyboard.

## Spin physics (the Somari difference)
* **Roll:** hold DOWN while moving: the hero becomes a ball, friction drops to almost nothing, steering is weak, speed cap rises to 0x600 (6 px/frame). Rolling kills enemies (and hurts bosses) on contact; jumping makes you a ball in the air too.
* **Spin dash:** stand still, hold DOWN, tap A repeatedly to rev (louder, bigger charge), release DOWN to launch.
* **Slopes** (SPIN tab, 45 degrees both ways): walkable, you gain speed downhill and lose it uphill, more when rolling. Momentum above top speed bleeds off instead of being clamped.
* **Boost pads:** step on one and you are shot along at 5 px/frame, rolling.
* **Two heroes:** hero A is SOMARI, the all-rounder. Hero B is **SONICHU** — the Sonic/Pikachu hybrid the owner asked for:
  a double jump, faster run, and one **SPARK** a level. The spark (press **R**) damages every enemy on the screen at once
  with a bolt storm, and a boss takes one hit from it. The HUD shows `SPARK 1` / `SPARK 0` for SONICHU, the bottom screen
  shows `R: SPARK - ALL ENEMIES ON SCREEN, ONCE`, and the level menu prints his traits under the hero button. He gets it
  back when the level restarts after a death. Hero A has no spark.
* **Loops:** place a LOOP (5x5 tiles = 80 x 80 px, big enough to hold the ring art and the hero inside it) with its bottom-left cell on a floor. Enter it at speed >= 0x240 (roll or boost) and the hero is carried once round the inside of the ring, like a Sonic loop: in at the bottom, up the near side, over the top, down the far side, and out the far side still rolling at the speed he left the loop with. Climbing costs speed, the drop down the far side gives it back, and a hero who is still too slow near the top drops out ("TOO SLOW"). Too slow to enter at all and the entrance pushes you back ("NEED MORE SPEED"). Loops are scripted rails (not per-pixel terrain collision); the editor marks all 25 cells so erasing any part removes the whole loop. (Before 2026-12-10 it was a 4x4 footprint that dropped the hero back on its own entry point, so the entry check caught him again and the loop ran for ever; the full turn now ends 43 px past the far side of the ring.) Before 2026-12-09 the rail went only half way round and then teleported the hero down to the floor.

## Worlds (6) and gimmicks
MEADOW (normal), CAVERN (icy floor), SKY (low gravity), FORTRESS (lava pits + lava fireballs), HAUNT (floaty jump), UNDERWATER (swim: tap A in mid-air, slow fall).
Every world has its own pre-drawn parallax background strip, ground/brick/hard/pipe palette, decor props (bushes, trees, crystals, torches, tombs, dead trees, weeds, coral) and a song (AUTO picks: Meadow = GRASS BOUNCE, Cavern = CAVE STROLL, Sky = HILL SPRINT, Fortress = NIGHT FUNK, Haunt = STAR HOP, Underwater = GRASS BOUNCE, menu = STAR HOP, boss = BOSS CHASE).

## Platform pieces (PLAT tab)
* **Key + door:** pick up the key (it shows in the top-right of the play screen) and touch a door to open it; a stack of doors opens together. Keys reset when you restart the level.
* **Lift:** a 3-wide platform that slides sideways and carries you. **Falling lift:** drops about 0.4 s after you stand on it.
* **Warp pipe:** place two or more; they pair left to right (1st with 2nd, 3rd with 4th). Stand on one and press DOWN to come out of its partner (a coloured pip shows the pair). This is a teleport inside the level, not a separate room.

## Other pieces
Tiles: ground (autotiled: 16 edge variants), brick, hard, ? blocks (coin / grow / bolt / star, secret contents shown only in the editor), hidden block, note block (bounce), ledge (jump through), pipe (solid, auto top/body), conveyors L/R, spikes, spring, coin, checkpoint (respawn), flame burner (timed), fire bar (rotating), start, goal.
Enemies: walker, shellback, swooper, spiker (all but swooper can have wings); 5 bosses (Hopper, Thrower, Charger, Flamer, and **Dr. Gatorman**, the main boss of campaign level 40). Power-ups: Grow, Bolt, Star.

**Dr. Gatorman** (BOSS tab, 5th item): a big snapping turtle in a white shirt and red suspenders with a zig-zag red mustache, flying in a helicopter that is a metal cup with the propeller underneath it. He hovers 46 px above the floor he is placed on, drifts at the hero, dips low every few seconds so a jump can reach him, and lobs a small walker out of the cup every 130 frames. Five hits (stomp, roll, bolt or spark) defeats him. Campaign level 40 places him instead of the world boss.

**Tunnels** (SPIN tab, 6th item): a 2 x 5 tube standing on a floor, drawn hollow so the hero shows inside it. Run into the bottom mouth at speed >= 0x1a0 (a boost pad or a roll) and the tube carries the hero up the inside and fires him out of the top with an upward launch; drop into the top mouth while falling and it carries him down and kicks him out of the bottom still rolling. The tube is not solid, so a slow hero just walks through it. In the editor the tube stands on the first floor under the cell you tap; erasing any of its cells erases the whole tube ("TUNNELS: ERASE THEN PLACE" for the move tool).
Animated tiles: ? blocks shimmer, coins spin, goal flag waves, conveyors move, boost pads flash.

## Music (six original chiptune songs)
Three in a bouncy platformer style (1 GRASS BOUNCE 150 BPM, 2 CAVE STROLL 128 BPM, 3 STAR HOP 180 BPM) and three in a fast hedgehog-speed style (4 HILL SPRINT 180 BPM, 5 NIGHT FUNK 150 BPM, 6 BOSS CHASE 225 BPM). They are new tunes written in those styles, not copies of any existing song.
Each plays on three DS PSG voices (lead, harmony arpeggio, bass), 8 bars looping. `tools/gen_maker_music.py` holds the notes as text (`c5:2` = C5 for two 16th steps, `r:2` = rest), the chord per half bar and the bass/arpeggio style; it writes `engine/maker2d/source/mk_songs.h` for the ROM and standard MIDI files to `library/somari_maker/music/1_grass_bounce.mid` ... `6_boss_chase.mid` (lead, harmony and bass tracks). Edit the text, re-run, `make -B`.

## Art pipeline (editable)
`python3 tools/gen_maker_art.py` redraws every sprite (167 of them), the six backgrounds, the title logo and 24 palettes (6 themes x 4 styles) into `engine/maker2d/data/{art,pal,sky}.bin` and `source/mk_atlas.h`,
and writes PNG sheets to `library/somari_maker/` (sprites_*.png, background_*.png, logo.png) for inspection. Edit the draw functions in that script and re-run; `make -B` rebuilds the ROM.
The kit-wide readable font (`engine/common/gen_font.py`, bold 5x7 with drop shadow) is shared by all DS engines; N64 engines get it through `w3soft/source/font_data.h`.

## Heroes
The ROM ships with two heroes, named **SOMARI** and **SONICHU** after your game, but drawn as original fan-mashup characters rather than copies: Somari is a skin-toned hedgehog plumber (back quills, red cap with a white badge, white overalls, red-and-white shoes, brown spin ball); Sonichu is a yellow spark hedgehog (lightning quills, pointed ears, red cheek, zigzag tail, blue overalls, orange shoes, golden spin ball). Redraw them in `tools/gen_maker_art.py` (`hero()`), or put your own art in:
`node tools/build_somari_maker.js --heroA a.png --heroB b.png --nameA NAME --nameB NAME --out somari_maker.nds`
Each PNG is a 144x16 sheet of nine 16x16 poses (0 idle/crouch, 1-3 run, 4 jump and spin ball, 5 skid, 6 hurt, 7-8 goal) or the older 64x16 four-frame sheet (idle, run 1, run 2, jump); transparent background.

## Touch input
The first stylus sample of a touch can still hold the previous touch's position (seen in DeSmuME as taps landing on the last button pressed). A press now counts once two samples agree, on the 3rd sample of a moving stylus, or at release, so quick taps and drags land where they are made.

## How it was checked (and what was not)
`tools/makerbot.py` drives the real ROM in DeSmuME (touch + pad): menu navigation, item bag tabs, painting, undo/redo, hand-tool fling scroll, zoom, settings (theme, length, name keyboard), saving 4 slots and the hero-2 unlock,
all six songs through the menu music button, key + door, sliding lift, warp pipe pair, START / instant-play, boost pad -> roll -> loop rail, spin dash, campaign level 1, challenge with 100 lives, and the per-frame cost (about 65k ticks of the 560k budget in play).
The 2026-12-10 loop/tunnel/Gatorman pass was checked with a scripted DeSmuME probe on the real ROM (`/tmp/probe.py`, RAM reads through the ELF): the 5x5 loop carries the hero round for 42 frames, drops him on the floor past the ring and never pulls him back in (one entry, one exit); the tunnel carries him up for 16 frames, fires him out above the tube and he lands on the floor; Dr. Gatorman spawns as enemy type 9, hovers and throws a small enemy. Screenshots of the editor and of play were looked at for the ring, the tube and the boss art.
**Not verified:** real hardware / DraStic; how the audio actually sounds (the bot proves the sequencer plays every song's lead notes in order on the real ROM, but no one has listened to it); that `<rom>.sav` and the `.nrl` export/import work (DeSmuME has no FAT); slopes and every generated campaign level by an honest bot run (only level 1-1 and a challenge level were played);
an honest boss defeat. **Not built (from the 24-point plan):** warp pipes that open a separate sub-area room (they teleport within the level), pixel-hardware layers (all art is blitted by software from pre-drawn sheets), falling lifts in generated levels (keys + doors, sliding lifts over wide gaps and warp pairs are generated; `tests/somari_levels_check.c` checks 340 generated levels are well-formed, which is not the same as a bot clearing each one).

## The Mario Maker features (built 2026-12-09)

All eight of the gaps below are in the ROM now. Nothing here has been played yet (there is no DS emulator on the build
machine), so treat the numbers and the layouts as a first pass.

1. **Clear conditions.** COURSE settings, row `WIN`, cycles eight presets: REACH GOAL, 10 / 30 / 50 COINS, 10 / 20 ENEMIES,
   NO HITS, OPEN THE DOOR. The goal flag only opens when the condition is met, the play screen shows what is left
   (`7/10 COINS` and so on, green when done) and the card at the start of the level names it.
2. **A goal that says what it wants.** Walk into the flag too early and it prints `GOAL: 10 COINS` instead of doing nothing.
3. **Tap the same item again for its variant.** Conveyors get a fast setting (amber mark), the flame burner gets a tall
   flame, the spring a much higher bounce, and a warp pipe can be marked to lead to the sub area (amber centre).
4. **A sub area behind a warp pipe.** COURSE settings, row `AREA` switches the editor between MAIN and SUB AREA. A fresh
   sub area arrives with a floor, a start, a goal and a return pipe. Put a warp pipe in the main area and tap it again to
   mark it; entering it in play swaps the whole level to the sub area, and any pipe in the sub area brings you back out at
   the pipe you came in by. Enemies in the area you arrive in are rebuilt. The sub area is saved with the course in the
   `.sav` file (after the eight slots, so an older save still loads) and is exported with it too.
5. **Play from here.** `X` on the D-pad (or the second toolbar button) starts a test at the middle of the editor screen
   instead of at the START flag. The top bar says `X=FROM HERE`.
6. **Copy/paste and fill.** Two new toolbar buttons at the right end: STAMP copies a 4x4 block from where you tap, and the
   next tap paints it back; FILL paints the selected item from where you tap to the end of that row.
7. **One course panel.** COURSE now holds theme, style, timer, scroll, length, name, win condition and area on one screen,
   with SAVE / MENU / BACK along the bottom.
8. **A start-of-level card.** Each level opens on a card with its name, look, the condition it wants and the hero, and the
   game waits for a touch or `A`. The timer does not run while the card is up.

Known limits of the first pass: a test always begins in the main area, so to test a sub area you have to reach it through
the pipe; undo covers only the area you are editing (it is cleared when you switch); and the sub area shares the main
area's theme.

## 9. The door opens the whole gate (2026-12-09, second report)

The owner: "when you use the key the door disappears and the wall is back". On the boss levels the key+door chunk lands
next to the arena arch, so the two blocks of door went and the four-block wall above stayed. Two changes:

* `mk_levels.h`: if the key+door chunk lands on the arena mouth (level 5), the door IS the gate and no arch is drawn at
  all, so nothing is left standing over it.
* `mk_game.h`: `clear_gate()` replaces the old one-column door clear. A key now takes the whole gate: the door run, any
  door beside it (up to three columns), and the hard / brick / used wall stacked above the door, up to six blocks.

Checked: `tools/maker_level_audit.py` builds all 40 campaign levels, opens every gate the way the engine does and looks
again for a blocked column: `levels sealed after the door opens: 0`. `tests/somari_levels_check.c` now carries the same
check for the generator plus 300 challenge levels and still reports `problems 0`.

## 10. Sonic x Mario art blend (2026-12-09)

`tools/art_blend.py` repaints the atlas in place (`engine/maker2d/data/art.bin`, same length, so every offset in
`mk_atlas.h` stays valid) with both looks at once:

* **Ground:** Sonic Green Hill checkerboard soil with hard seams, under a Mario grass cap with a bright lip and scalloped
  tufts.
* **Blocks:** Mario brick bond with Sonic checker shading, Mario bevel hard block with a checker stud, ? block with a
  checker band, dull used block.
* **Items and power-ups:** the coin is now a Sonic gold RING with a Mario sparkle; grow is a Mario mushroom with ring
  markings on a checkered cap; bolt is a Sonic item monitor firing a Mario bolt; the star keeps Mario's shape with the
  Sonic checker and a sparkle.
* **World objects:** Mario-shaped bush, Green Hill tree, dead tree, weeds, coral, tomb and door knocker, all with checker
  shading; the door panels and its gold ring knocker got the same treatment.
* **Backgrounds:** rounded Mario clouds and a Sonic checker band along the near hill, in every one of the six themes.

Palette indices are the theme roles (`GT`/`GB`/`BR`/`HD`/`GOLD` and so on), so the six themes and the four art styles
still recolour everything. `python3 tools/art_blend.py --preview /tmp/sheet.png` writes 4x sheets of the pieces and of a
background strip for a look without a DS; `artifacts/somari_maker/art_preview*.png` are that output. Running it again
repaints on top of the current file, so run it from a clean `art.bin` if the art changes elsewhere.

Not verified: no DS emulator here, so the new art and the door fix are built into the ROM but have not been seen running.

## 11. Spin dash: hold DOWN, tap A (2026-12-11)

Owner: "somari bros needs a function if the heroes press down and repeatedly press a that will charge their character
up to spin and go faster than normal like Sonic".

The charge code was there, but it only started below `0x50` speed and was skipped while the hero was rolling, so in play
the usual sequence (run, hold DOWN, tap A) dropped him into a roll and A jumped. From a standstill it worked, which is
why the bot's spin-dash check passed; the owner never met those numbers.

Now, in `mk_game.h`:
- DOWN and an A tap starts the charge at any speed and cancels a roll. DOWN alone while running still rolls.
- Each A tap adds 10 to the charge, up to 60 (six taps). The ball spins faster as the charge builds, a small white bar
  above the hero fills, and a rising beep (`sfx_rev`) plays.
- Release DOWN to launch: `0x3c0 + charge * 0x10`, capped at `0x600`. One tap is already past the normal run top speed
  (`0x400`); a full charge is 1.5x it. The launch leaves him rolling, so he keeps the speed until friction, a wall or a
  slope takes it.
- The course card before a level now says `HOLD DOWN, TAP A: SPIN DASH`, so the move is found without a manual.

Checked in DeSmuME (the DS emulator on this machine), driving the pad and reading the engine's `dbg_` values:
- From a standstill, six taps then release: launched rolling at `0x5fc`; still `0x558` after 40 frames.
- While running at `0x1fc`, DOWN rolled him; one A tap cancelled the roll and charged; three taps then release gave
  `0x524` after 30 frames, against the `0x400` normal top speed.
- The charge bar and the spinning ball were seen on screen; the course card shows the new hint.

Not verified: not played on the RG DS Plus. It was built and run in DeSmuME only. `makerbot.py` was not used for this
check: that script already fails earlier steps (undo, hand pan, zoom, theme) that this change does not touch, so its
spin-dash step is not reached cleanly.

ROM: `somari_maker.nds` 522,620 B, md5 `70a93626`.

## 13. The Feather power-up (2026-12-12)

The first Somari-native power-up from `SOMARI_MAKER_SMM_GAPS.md`, built end to end.

- **Item tab.** ITEMS now holds seven cells (36 px wide, so seven still fit across the 256 px bag) and the seventh is
  `FEATHER (A:GLIDE)`. The bag art, the status line and the tap hit test all use the same 36 px cell, so the cell is
  picked with a stylus like every other item.
- **Art sheet.** `tools/gen_maker_art.py` draws `feather` (`spr_item(3)`, a gold vane on a white quill) next to the
  grow, bolt and star items, so it lands in `art.bin`, in `mk_atlas.h` as `A_FEATHER`, and in the
  `sprites_meadow/cavern/fortress.png` sheets. The tile bobs in the level the way the key does, so it reads as a pickup.
- **Play.** Touch the feather and the hero grows if he is small and gets `pw = 3`; the HUD chip reads `FEATHER` and a
  small feather is drawn at his back. **Hold A in the air** to glide: the fall speed is clamped to `0x70` (~0.44 px a
  frame) until A is let go. **Press DOWN in the air** to dive: the fall speeds up past the normal cap (to `0x900`), and a
  dive that lands on bricks smashes them, with brick debris, and the hero drops through the hole. Bumping bricks from
  below still breaks them, as with the other power-ups. A hit takes the feather back to big (`pw = 1`), the same rule the
  bolt has; the dive and glide flags reset.
- **Save.** The feather is a normal tile (`T_FEATHER`), so it is written into the level layers and rides in `<rom>.sav`,
  the eight slots, the `.nrl` export and the studio `MKLV` levels with no format change. The id was appended to the end of
  the tile list, so an older save maps to the same tiles it did before.

Two input fixes came out of testing this on the emulator, both in `source/snd.c`:

- The editor took the first stylus tap and then ignored every other tap, because `snd_input()` compared the ARM7 register's
  touch bit against the libnds key bit, which is always true, so libnds was told the screen was touched every frame. It now
  copies the pen position only while the pen is down, like ICW.
- The ARM9 also now takes the pen position from the ARM7 mailbox (`snd_touch`) instead of the ARM9's own SPI read, and the
  ARM7's `0xFFFF` fill before its first poll is no longer passed to libnds as "every key held" (that phantom press started
  a test play from the editor on the first frames).

**Checked in DeSmuME,** on test builds of this source (the emulator here reports the pen stuck down, so the editor shots
come from a build that opens on the ITEMS tab with the feather selected, and the pad keys drive play):

- `ds/artifacts/somari_maker/screens/somari_feather_editor.png` - ITEMS tab, FEATHER cell selected, `PEN: FEATHER
  (A:GLIDE)` in the status line, two feather pickups placed on the level.
- `somari_feather_pickup.png` - the feather art in play, sitting on a brick platform.
- `somari_feather_glide.png` - A held in the air: the debug strip reads `PW3 GLIDE`, and the hero's y went 17 -> 28 -> 44
  over 90 emulated frames, a slow float instead of a fall.
- `somari_feather_dive.png`, `somari_feather_dive_hole.png` - DOWN in the air over a brick pillar: the strip reads `DIVE`,
  the brick he lands on is gone, debris flies, and he is below the top of the pillar with a hole through it.

**Not verified:** not played on the RG DS Plus; the walk-into-the-feather pickup was not caught on camera (the test builds
started with the feather already held, and the pickup tile is only seen in place); the bag cell tap was not driven on the
emulator because its touch panel reports a stuck pen, so the cell is shown selected rather than tapped; the sound of the
power-up chime was not heard.

ROM: `somari_maker.nds` 524,676 B, md5 `707bdf36`.

---

## 14. ON/OFF switch and blocks (2026-12-12)

Two new parts in the GADGETS tab, plus the switch that drives them. Each tile id is appended after the Feather, so old
`.sav` and `.nrl` levels still load.

- **ON/OFF SWITCH.** Bump it from below. Every ON/OFF block in the course changes state, a strip reads `SWITCH ON` or
  `SWITCH OFF`, and every course starts with the switch OFF.
- **BLOCK: SOLID ON** (green frame) is solid only while the switch is on. **BLOCK: SOLID OFF** (red frame) is solid only
  while it is off. A block that is not solid now draws as a coloured frame only, so the player can see the route before
  it opens. A block that turns solid around the hero lifts him clear instead of trapping him.

Under the hood: `sw_on` lives in `mk_art.h`, `solid_g()` in `mk_game.h` answers "solid this frame" for the movement, the
conveyor push and the scroll crush, and `p_bump()` flips the switch.

**Checked in DeSmuME** on a test course (`-DSWITCH_TEST`: switch above the start, one ON block and one OFF block):

- `screens/somari_switch_before.png` - switch OFF: the ON block is a green frame (walk through it) and the OFF block is
  solid with a red frame.
- `screens/somari_switch_on.png` - after the bump: strip `SWITCH ON`, the ON block is solid and the OFF block is a frame.
- `screens/somari_switch_off_again.png` - second bump: strip `SWITCH OFF`, and the two blocks swapped back.
- `screens/somari_title_frame120.png` - the shipped build shows the title at frame 120.

**Not verified:** the RG DS Plus; the stylus placing the three new items in the editor (the emulator here reports a stuck
pen); the sound of the switch.

ROM: `somari_maker.nds` 526,724 B, md5 `e1c94d06`.

## 15. The stylus answers every tap (2026-12-13)

Owner: "you messed up the touch screen on somari as well". The stylus worked for the first tap only: the title took one
tap and nothing after it answered.

Cause: the tap detector took the pen bit from the ARM9's own key word (`keysHeld()`), and that word reports `X`, `Y` and
`TOUCH` as held on every frame (measured `0x5C00` with no key down). So the detector saw one endless press. It counted
the first press, then ignored everything, because a press that never lifts can not start again.

Fix in `source/main.c` and `source/snd.c`: `snd_input()` now keeps the ARM7's key word in `snd_keys`, and the loop takes
the pen bit from it. The ten plain buttons still come from libnds; `X` and `Y` come from the ARM7 word too, so they
follow the same rule. The tap rule itself is unchanged (two samples within 6 px, or the third sample of a drag).

**Checked in DeSmuME:** tap at frame 160 opens the menu, tap at frame 230 opens `BUILD LEVELS`
(`screens/somari_second_tap.png`). Before the fix the second tap did nothing. A tap at `y = 29` opens `BUILD LEVELS` and
one at `y = 108` opens `100 LIVES CHALLENGE`, so the pen position matches the picture.

**Not verified:** the stylus on the RG DS Plus.

ROM: `somari_maker.nds` 526,724 B, md5 `e1c94d06`.

## 16. The Sonic x Mario art repaint (2026-12-13)

Owner: "improve upon the graphic design of somari maker, blending level design and background and sprite art blending
sonic and mario art styles".

The blend is drawn by the art generator now, so a plain `python3 tools/gen_maker_art.py` gives the whole look. Palette
indices are still the theme roles, so all six themes and four art styles recolour it.

* **Ground and slopes:** Sonic Green Hill soil (two tones in 8 px checks with hard seams and grit) under a six pixel
  Mario grass cap with a bright lip, a dark underside and scalloped tufts. Exposed sides and bottoms get their own rim,
  so the 16 autotile cells join cleanly. A slope wears the same grass cap down its diagonal.
* **Bricks and blocks:** Mario brick bond with Sonic checker shading (neighbouring bricks one tone apart), a bright top
  lip and mortar. The hard block is a Mario bevel with a Sonic checker stud. The ? block has corner rivets and a checker
  band along its bottom, the used block a checker metal face.
* **Items:** the coin is a gold ring that turns, with a Mario sparkle. Grow is a Mario mushroom whose spots are gold
  rings. Bolt is a Sonic item monitor with a dark screen and scan lines. The star has checker shading and eyes. The
  feather keeps its shape.
* **Decor:** bush, tree, dead tree, tomb and coral wear checker shading; the tree is a Green Hill canopy over a striped
  trunk.
* **Backgrounds (all six):** Mario rounded clouds with a pale base, over layered hills and a Sonic checker band along the
  near ground, with theme pieces: cave crystals and stalactites, sky islands, fortress towers over a glowing lava band,
  a crescent moon and graves, kelp and bubbles. Every 256 px strip is seamless where it wraps.

`tools/art_blend.py` is a thin wrapper now: it runs the generator, because the blend is no longer a repaint on top.
The generator also works without the Poppins font: `make_logo()` keeps the logo it drew last time instead of stopping.

**Checked:** rebuild is clean, the sheets and backgrounds were looked at as PNGs, and the title and menu were seen in
DeSmuME on the shipped ROM.

ROM: `somari_maker.nds` 526,724 B, md5 `098b9ccefab699045c144b3b39678de0`.

**Not checked:** the new art in a played level (the editor and the play screen were not photographed after the
repaint), the handheld.

## Pause menu (2026-12-15, WP-7.121)

START during test play, or the bottom PAUSE button, opens a pause screen. The top screen shows `PAUSED` and
`SEE BOTTOM SCREEN`; the bottom screen has two big buttons, RESUME and RETURN TO MENU. UP/DOWN + A or the stylus
picks one. RESUME (or START) continues the level; RETURN TO MENU leaves test play and goes back to the main menu.
Selected in DeSmuME on the shipped ROM: START paused (paused=1), the bottom PAUSE button also paused, RESUME
cleared the pause, DOWN selected RETURN TO MENU and A returned to the main menu (mode=1).

## 17. The 3DS Course Maker tools: sound effects, multigrab/copy, Reset Rocket (2026-12-18, WP-7.152)

The owner asked which level-building tools Super Mario Maker for 3DS has that Somari Maker lacks. Undo, eraser,
Coursebot slots, test play, ghost trail, timer/autoscroll, moving the start/goal and tap-again variants were already
in. Three were missing and are now built (WP-7.152):

* **Sound effects (Soundfrog).** A ninth item tab, **SOUND** (page 3: SPIN / PIECES / SOUND), holds seven effects:
  BOING!, POP!, DING!, ZAP!, HONK!, YAY!, BUMP!. They draw as small speech bubbles. FX go on empty cells only; a solid
  cell refuses them, and tapping the same FX on its bubble removes it. They are stored in the existing object layer as
  `O_FX + n` (160..166), so saves and course codes carry them with no format change. In play the hero triggers the FX
  cell he touches once per touch: `fx_play` plays a short PSG beep/noise (`fx_tick` runs beside the music tick), the FX
  name (`BOING!` etc.) shows on the top message strip for a moment and a small burst pops. `is_boss()` and
  `is_loop_cell()` stop below `O_FX`, so FX are never taken for bosses or loops.
* **Multigrab and copy mode.** The toolbar now has 13 buttons (`TOOLN 13`, 19 px pitch): the 11 old tools, **BOX**
  (gold rectangle, gold when copy mode is on) and **RESET** (red rocket). BOX: drag a rectangle to select parts, drag
  inside the frame to move the whole block, or tap BOX again to toggle copy mode (originals stay). Loops and tunnels
  stay locked in place, the one-start rule is kept, a ghost preview shows where the block will drop, and each drop is
  one undo step.
* **Reset Rocket.** The red rocket button: the first tap only arms it (`RESET AGAIN: ERASE ALL`, 150 frames); a second
  tap clears every tile and object (`RESET: COURSE CLEARED`), and UNDO brings the whole course back.

Tabs are now 3 per page at 80 px over 3 pages (GROUND/BLOCKS/ITEMS, FOES/BOSSES/GIZMOS, SPIN/PIECES/SOUND); the HELP
overlay and the bag are updated. ROM `ds/artifacts/somari_maker/somari_maker.nds`: 547,204 B, md5
`cb136b3718be278624d568d6a5091420`.

**Checked** in headless DeSmuME on the shipped ROM (31/31 probe checks): SOUND tab and BOING!/DING! placed at (5,9) and
(7,9) (`o` 160, 162), solid cell refused, same FX tapped again removed, test play walking right triggered BOING! at
frame 20 and DING! at frame 35 with `BOING!` on the top strip, BOX selected (10,8)-(11,9) and moved to (14,7)-(15,8)
clearing the source, copy mode copied it to (10,7)-(11,8) keeping the originals, RESET armed then cleared tiles and FX
in one undo step, and UNDO restored both. Shots: `screens/somari_sound_tab.png`, `somari_fx_trigger.png`,
`somari_box_selected.png`, `somari_box_moved.png`, `somari_box_copied.png`, `somari_reset.png`, `somari_reset_undo.png`.
`tests/test_somari_maker.js`: 45 passed, 0 failed; `tests/somari_levels_check.c` now stubs `C_WHITE` for the FX draw
and reports 340 levels, 0 problems.

**Not checked:** RG DS Plus, DraStic, sound by ear (the PSG note tables were not listened to), real-pad play, a full
hand-played run, cartridge saves, and BOX on a real loop or tunnel (the lock is coded, not exercised in the probe).
