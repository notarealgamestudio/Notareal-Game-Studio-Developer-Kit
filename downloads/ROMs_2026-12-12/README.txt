NOTAREAL GAME STUDIO - ALL ROMS, 12 DECEMBER 2026
=================================================

This folder holds every current ROM, sorted into the folders of the
Anbernic RG DS Plus. Copy each folder into the matching folder on the
handheld, or copy the single file you want.

  roms/NDS  -> roms/NDS  open with DraStic
  roms/N64  -> roms/N64  open with the N64 core
  roms/SFC  -> roms/SFC  open with the SNES core
  roms/GB   -> roms/GB   open with Gambatte or the GB core
  roms/GBC  -> roms/GBC  open with Gambatte or the GB core
  roms/GBA  -> roms/GBA  open with the GBA core (mGBA)
  roms/NES  -> roms/NES  open with the NES core
  roms/PSX  -> roms/PSX  open the .cue file, not the .bin file

Delete the older copy of a file before you copy the new one. The names
are the same.


LATEST UPDATE (31 DECEMBER 2026)
--------------------------------

These five NDS files in roms/NDS were replaced with the current builds:

  roms/NDS/Battle for Rhodesia - C Squadron.nds         1,615,472 B  md5 cc4b69f3
  roms/NDS/ICW Indie Promotion.nds                       2,269,572 B  md5 327bd984
  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds    953,732 B  md5 b6eebbf5
  roms/NDS/Somari Maker.nds                                547,204 B  md5 cb136b37
  roms/NDS/Moonlight Holler.nds                            387,460 B  md5 4bb7cb1e

  Battle for Rhodesia is the upgraded build (RBC RADIO footer, pamphlet briefing
  card, K-car air support bar). The old file had NO AIR SUPPORT on the bar and
  no RBC RADIO text.


WHAT CHANGED IN THIS SET
------------------------

Latest DS set (13 December 2026): the Somari stylus answers every tap again, and the ICW roster page 2 opens with the
D-pad as well as L and R.

  roms/NDS/Somari Maker.nds                          526,724 B  md5 e1c94d06
  roms/NDS/ICW Indie Promotion.nds                 2,011,524 B  md5 05acfd94
  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds 586,116 B  md5 5556c598

  Somari Maker: the stylus answers every tap again (it answered the first tap
  only). Seen in DeSmuME: one tap opens the menu, the next opens BUILD LEVELS.
  The GADGETS tab also has ON/OFF SWITCH, BLOCK: SOLID ON and BLOCK: SOLID OFF.

  ICW: the roster page 2 opens with RIGHT on the last tile, LEFT on the first
  or SELECT, as well as L and R. JABRONI HAWK is the last of the nine games on the
  NOTAREAL POCKET handheld. Tony Soprano: the 107-trick build; the letters on the overhead map
  are gold badges with the letter on them now, so they no longer look like coins.
  Frame 120 is the logo, then the   intro and the title. No more beep when a run starts: the tone on every A press
  and the two-note blip on the level card are gone.

  The same three files are in downloads/Notareal_DS_2026-12-12.zip. Nothing was
  played on the RG DS Plus.


Latest ICW build: Jabroni Hawk is on the NOTAREAL POCKET handheld.

  roms/NDS/ICW Indie Promotion.nds 2,011,524 B md5 05acfd94

  The town controls follow you, not the map: the pad is turned by the camera
  heading, so UP is the way you look on screen, DOWN is back toward you, and
  RIGHT and LEFT are your right and left, whatever way the town was entered.
  New: each end of a road leads to a different place, and north of Route 9 is
  PONYVILLE, the next town over (the Palomino club, Hemavati's belt shop,
  Janice's house, a motel, a pawn shop, three new interiors). People now put a
  question and three answers to you, and your answer moves a friendship count
  that is saved. As SQUID or AUSTIN, at friendship 2 or more, a fourth answer,
  ASK HER OUT, starts a relationship with JANICE, HEMAVATI or MARIAH.

  The $60 handheld sold at Walton Market and Shawn's now lists nine games.
  JABRONI HAWK is the last one, under AIR HOCKEY. Once you own the
  handheld, press START in the town and pick PLAY THE HANDHELD. The old
  handheld line did not fit on the screen when you did not own one; it now
  reads HANDHELD - $60 AT WALTON OR SHAWN'S. The main menu keeps its four
  buttons and has no JABRONI HAWK bar. The game is still on the console on
  Joe's floor too.

  Seen in a DS emulator: menu at frame 120, the handheld list with nine
  games, and the skater running after A. The handheld screens came from a
  test build that starts with the handheld bought. Nothing was played on
  the RG DS Plus.

Newest (12 December, latest): both DS skaters read one trick table, so the
same 107 tricks in the eight types are in both games.

  The table is ds/shared/skate_tricks.h. ds/tools/gen_trick_table.js writes it
  from the kit's move book (ds/kit/nrarcade.js), so the two stay in step. Each
  row has a name, type, input, place, board rotation, points and pose.
    grab 29, flip 16, grind 15, manual 2, misc 24, lip 8, flatland 10, touch 3

  Y flips come from the table now: 16 flips, each with its own board rotation
  and leg pose. X grinds take their names and points from the table's 15
  grinds. The move list has a new last page, MOVE BOOK: 107 TRICKS, 8 TYPES,
  that shows every row with its type and points (LEFT/RIGHT to page).

  Measured in headless DeSmuME on the debug build (combo name and points):
    Y                 KICKFLIP 150
    Y + DOWN          HEELFLIP 150
    Y + LEFT          POP SHOVE-IT 120
    Y + UP            IMPOSSIBLE 260
    Y + UP + LEFT     VARIAL KICKFLIP 220
    Y + L + UP        360 FLIP 300
    Y + R + UP        NIGHTMARE FLIP
  Both ROMs boot to the title and into a run in the emulator.

  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds 577,924 f0daa362
  roms/NDS/ICW Indie Promotion.nds 1,953,156 1d2dfaee

Before that (12 December): both DS skaters have an INPUT TEST screen, so
you can check the pad on the handheld in ten seconds.

  How to open it:
    Tony Soprano: press START to pause, then hold L+R.
    Jabroni Hawk: on the main menu, hold L+R.
  B leaves the screen. L+R leaves it too, after you let go once.

  The screen shows four words and a light for every button:
    ARM7 WORD   the shared ARM7's key word from the mailbox (X, Y, touch)
    LIBNDS HELD what libnds reports on the ARM9
    GAME HELD   the word the game uses
    GAME DOWN   the buttons that went down this frame

  Measured in headless DeSmuME on these files:
    nothing held:  ARM7 0000, LIBNDS 5C00, GAME 0000
    X held:        ARM7 0400, LIBNDS 5C00, GAME 0400, X light on
    Y held:        ARM7 0800, LIBNDS 5C00, GAME 0800, Y light on
    L+R held:      ARM7 0000, LIBNDS 5F00, GAME 0300, L and R lights on
  LIBNDS 5C00 with nothing pressed is the fault the handoff describes: X, Y,
  touch and debug read as held on the ARM9. The game word masks those out and
  takes X and Y from the ARM7, so it is clean.

  Screenshots: docs/shots/input_test_tony.png and docs/shots/input_test_icw.png.

  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds 577,924 f0daa362
  roms/NDS/ICW Indie Promotion.nds 1,953,156 1d2dfaee

Before that (12 December): the vert ramp works like a Tony Hawk pipe in
both DS skaters, and the push animation is a stroke again.

  Measured on a debug build of the skate engine, riding the south quarter pipe
  with no keys held, 0.06, 0.10, 0.13 and 0.16 run-ups:
    before: every run-up reached the lip at 0.092-0.101, the air began 0.65 m
            BELOW the 2.2 m coping (sy 1.55) and the peak was 2.05, so the
            skater never cleared the lip, however fast he rode in.
    now:    the air leaves at the coping (sy 2.20) and peaks at 3.04-3.09,
            about 0.85 m over it, in 56-58 frames; a crouched pump (B held on
            the wall) reaches 0.26 at the coping and peaks at 4.93, 2.7 m over.
  The wall now costs 40 per cent of the speed it used to eat, so the launch
  speed tracks the ride, and the launch itself is 0.80 of the speed at the
  coping instead of a fixed pop plus half speed.

  Grab poses: every grab used one pelvis height, 0.52 of the skater's height, with 70 to 100 degree
  hips. That is a squat, and METHOD read as sitting on a toilet. Each of the 13 grabs now carries its
  own body height (0.58 to 0.82). METHOD is 0.86 with the thighs behind the pelvis (hip angles -24
  and -18) instead of in front of it, the torso tipped back, and the board tipped 22 degrees. From the
  side it now reads as a tall tweak; the other grabs still crouch, and the grabbing hand does not reach
  the deck yet.

  Pose sheets, rendered from a debug build at 8 frames each: docs/shots/skate_grabs_sheet.png is all
  13 grabs from the side and from a three-quarter front; docs/shots/method_pose_check.png is INDY and
  METHOD at 3x.

  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds 573,828 cd63543
  roms/NDS/ICW Indie Promotion.nds 1,949,060 dfa351f

  Both skaters got the same three rules: the wall keeps more of the speed,
  the air leaves at the coping, and its height comes from the speed on the
  board. The push cycle was about 7.7 strokes a second (a buzz); it is about
  1.6 now, with 18 degrees of hip instead of 6.

  Nothing is played on the handheld. Both ROMs boot: frame 120 the NOTAREAL
  logo, frame 300 the Tony Soprano title card and an ICW match in the ring.
  The vert numbers above are from the debug build, not from these files.

Before that (12 December): every DS game that uses the kit's own ARM7 has
been rebuilt with the input fix, so X, Y and the touch screen now arrive.

  The shared ARM7 wrote its raw keypad register (ARM7 bit order) into the
  mailbox word, and every ARM9 side read the libnds bit order. In these games
  X read as A and Y as B, and the touch screen never worked. The ARM7 now
  translates the word. The two skaters were rebuilt first; these five are the
  rest of the pack:

  roms/NDS/Friendship Bracelets.nds             252,804 cc3f3abd
  roms/NDS/Cosmos Keeper.nds                    348,548 6f587151
  roms/NDS/Somari Maker.nds                     523,652 0c926e07
  roms/NDS/Moonlight Holler.nds                 382,340 3e556459
  roms/NDS/Memphis Sigil.nds                    333,188 2010e882

  Each game was rebuilt from its engine and then its own data builder, so the
  game data is the same as before. The only change in each file is the ARM7.
  Booted headless: Friendship Bracelets shows its title and OPEN SHOP, Cosmos
  Keeper its title and two ways in, Somari Maker its title, Moonlight Holler
  its logo (the same frame as the old file), Memphis Sigil its logo and
  LOADING. Not played on the handheld.

Before that (12 December): the air tricks and the ramp ledge grind work in
both DS skaters. No other file changed.

  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds 572,804 c706cfb5
  X and Y did nothing at all: the shared ARM7 wrote its raw key register (ARM7
  bit order) into the mailbox, and every ARM9 side read the libnds bit order,
  so X and Y never arrived. The ARM7 translates the word now. In a vert air a
  held Y flips, a held A grabs (A alone is INDY, not METHOD), and a held X takes
  the coping on the way down. Y pressed at the lip is no longer lost to a
  timing gate. METHOD no longer folds the skater into a squat: it is an INDY
  tweak, and the move list names it on RIGHT + A. Measured in headless DeSmuME
  on a debug build of this tree, hands off up the south wall: KICKFLIP, then
  METHOD, then 50-50 on the coping in one air.

  roms/NDS/ICW Indie Promotion.nds 1,949,060 cf8aaac8
  Jabroni Hawk: a vert air comes down 0.35 m inside the lip instead of 0.8 m,
  and a held X reaches 1 m for the coping, so the lip can be ground. THE
  WAREHOUSE had no coping lines at all; it has two now. A held Y flips, and
  METHOD got the same pose fix. Measured in headless DeSmuME on a -DSKATE_TEST
  build: KICKFLIP, METHOD, then 50-50 on the coping at sy 2.93. The air spin
  now uses the measured Proving Ground rate: 9 degrees a frame on the flat,
  6 off a quarter pipe (ship 10 for both, so a vert air gave 780 degrees where
  the reference gives about 470). Measured in the ROM: 6.0 and 9.0 a frame.

  Not played on the handheld. The two ROMs boot: frame 120 the NOTAREAL logo,
  frame 300 the Tony Soprano title card / an ICW match in the ring.

Before that (12 December): both DS games that show a fallen body were
rebuilt. No other file changed.

  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds 571,772 deb7b75f
  A landing now picks one of four clips, as the DS Tony Hawk game does: LAND
  for a small air, HIGH LANDING for a big one (deeper, and it stays down
  longer), CROUCHED LANDING while B is held, and LANDMANUAL out of a manual,
  which keeps the nose up. The move list has a new page, LANDINGS & BAILS,
  that names all four. A body that falls now lies ON the surface it fell on:
  the lowest point of the pose is measured from the skeleton on every frame,
  so the body no longer floats above the ground or sinks into it, on the flat
  or on a ramp. The wrestling engine got the same rule for a knocked-down
  wrestler. This build was booted to its title card in DeSmuME. Not played.

  roms/NDS/ICW Indie Promotion.nds 1,949,060 2d36baad
  The FULL ICW game (not the plain engine test build), rebuilt with the same
  rule: a knocked-down wrestler now lies ON the mat instead of 5 to 7 cm
  inside it, because the height of the lowest part of the pose is measured
  from the skeleton every frame. The lying pose works on the mat, the apron
  or the floor, and the man doing the pinning is left as he was. This build
  was booted to its menu in DeSmuME. Not played.

Before that (12 December): Tony Soprano DS was rebuilt with the measured
air spin. No other file changed.

  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds 566,652 46f0d4dc
  The air spin on the flat was 7 degrees a frame against the 9 that Tony
  Hawk's Proving Ground shows in its own trick text: it awards a 180 when
  LEFT is held for 20 frames of air, so 180 / 20 = 9.0. Off a quarter pipe
  it stays at 6, which the same trick text gave (180 in 30 air frames). The
  turn on the ground was measured again and is 1.75 degrees a frame from a
  stop as well as at top speed, so its number did not change. This build
  was booted to its title card in DeSmuME. Not played.

Before that (12 December): Tony Soprano DS with the camera per skater state.

  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds 566,652 141d5451
  The camera now has one set of numbers per skater state, as the DS Sk8land
  camera does: ground, vert air, grind, bail and a small air each get their
  own distance, height, turn rate and aim. Grinding the camera is closer and
  lower and follows the turn faster; in the air it holds its heading, so a
  spin does not spin the screen. Measured in the ROM in DeSmuME.

  Three balance meters: a rail, a lip and a manual each keep their own
  balance and their own stat, so a lip trick no longer wobbles the grind
  meter. The stats page has eight rows (SPEED, OLLIE, AIR, HANG TIME, SPIN,
  RAIL BAL, LIP BAL, MANUAL BAL) and a career from the four-stat build is
  kept, not thrown away. Measured in the ROM in DeSmuME, not on the
  handheld: a lip trick moves the lip meter and leaves the grind meter at
  zero.

  In the same file: a vert ramp no longer throws you at the middle of the
  level. The air off the lip was 7 m high on a 2.2 m ramp; it is 2.6 m
  now. The board no longer pops a metre up to the lip when it leaves the
  ramp, and it no longer gains speed on the landing. When it lands, or
  runs out of speed on a ramp, the board swings round over about 8 frames
  instead of turning 180 degrees in one frame.

  The wall fix of the morning build is still in it: a wall stops the board
  and keeps its heading, and an ollie at the wall (hold B, let go), X at
  the wall in the air and B in the air at the wall all turn the board
  along the wall instead of into the level.

  The other 25 ROMs and the 2 cue files are the 11 December files, byte
  for byte. The newest of those are:

  roms/NDS/ICW Indie Promotion.nds                  1,944,964  2403ce70
  roms/N64/BMac Goes to War.z64                     2,101,248  6c9a39c8

  Not tested: the handheld.

11 December: Jabroni Hawk has the grabs, the 540s and the handplant.

  roms/NDS/ICW Indie Promotion.nds 1,944,964 B  2403ce70
  A grab opened only on a fresh press of A, so holding A and ollieing scored
  no trick at all. INDY was swapped for METHOD in a vert air, so it did not
  exist on the ramp. The shoulders spun 7 degrees a frame, so a full air with
  R held gave 399 degrees and printed 360 SPIN; a 540 needs 485. Now A is held
  to grab, INDY is on A alone, and the spin is 10 a frame, so the same air is
  580 degrees and prints 540 SPIN.

  X alone on the way down was a 50-50, so the lip stall and the handplant
  could not be found. Out of a vert air X alone is an AXLE STALL now, and A
  in it is the HANDPLANT. From the ramp it is still a grind.

  SELECT in a run opens the move list: seven pages, and the clock pauses.

  Not tested: the handheld.

Before that (11 December): Jabroni Hawk lets you fly off the vert ramp.

  roms/NDS/ICW Indie Promotion.nds 1,941,892 B  d58940c9
  The game thought the X button was held on every frame. libnds's own key
  word reported X, Y and the touch screen as held even with nothing pressed
  (measured 0x5c00), and Jabroni Hawk read that word straight. So the rule
  "a held X catches a rail as you come down" ran on every frame, and every
  vert air was taken by the coping instead of being an air. The game now
  takes only the ten buttons the ARM9 scans itself, and X and Y from the
  ARM's mailbox, where they really arrive.

  Measured in the ROM, riding up the south quarter pipe with no button
  pressed. Before: he left the lip, rose 2.83 m, the coping took the board
  at vy -0.032 and he stayed on the lip. Now: 62 frames in the air, peak
  2.83 m, 0 frames grinding, then he lands back in the ramp at z -13.45 and
  rides away. Pumped to speed 0.31 the air reaches 3.67 m with no grind.
  Holding X still grinds the lip on the way down, but only from just above
  it: before, a held X took the coping from two metres up.

  Not tested: the handheld.

Before that (11 December): the skaters no longer get bounced back
towards the middle of the level.

  roms/NDS/ICW Indie Promotion.nds 1,941,892 B  4b9e9d37
  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds 565,628 B  d9e1c948

  Touching the side wall of the level turned the board round 180
  degrees in one frame and rolled it back at the middle of the level
  at 60% of the speed. A wall now stops the board and keeps the
  heading, so you steer away yourself, the way the Tony Hawk games
  do it. Brushing a block or the base of a ramp also turned the board
  by itself; it now turns only when you steer.

  Measured in the Tony Soprano DS file on this computer, riding at
  the left wall with no button pressed: before, the heading was 270
  and became -270 in one frame and he rolled from x -12.5 back to
  x -6.4; now the heading stays at 270 and he stops at x -17.0. The
  ICW file does the same (stops at x -17.1, heading 270).

  Not tested: the handheld. Nothing was played on the RG DS Plus.

Before that (11 December): Bmac walks and looks like Halo and
Call of Duty.

  roms/N64/BMac Goes to War.z64 2,101,248 B  6c9a39c8
  The view is first person and the movement under it now works the
  way Halo and Call of Duty work. The D-PAD LOOKS: left and right
  turn, up and down tilt, and the tilt stops before the picture
  rolls over. The STICK WALKS and strafes in the frame of the view,
  and walking never turns the picture. Forward is a little faster
  than before, strafe is 0.85 of it and backpedal 0.75, and a
  diagonal walk is not faster than walking straight ahead. The
  camera bobs a little at a walk, the gun lags a turn, and a shot
  lifts the view and it settles back.

  The pad:
    stick         walk / strafe (not the view)
    d-pad         look: turn and tilt
    Z             1 left punch / fire
    A             2 right punch / rifle butt
    C-left        3 left kick
    C-right       4 right kick
    C-up/C-down   step in / crouch, guard or scope
    B reload      R grenade      L sprint

Before that (11 December): air tricks on both skaters.

  roms/NDS/ICW Indie Promotion.nds 1,941,892 B  2bb722e8 (now 4b9e9d37
  with the wall fix above)
  A vert ramp now gives a real air: a held X only catches the
  coping on the way down, not at the top and not from two metres
  away, so a flip or a grab fits in the air and then links into
  the grind.

  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds 565,628 B  ad4dda0d
  roms/N64/Tony Soprano Pro Skater - Glorified Crew.z64 2,101,248 B  861e9bc2
  The skater keeps a leaned, folded air pose instead of snapping
  upright, the legs play each flip (kick, tuck, spread) so the
  move reads on screen, and an air trick no longer turns the
  heading round and pushes him back to the middle of the level.

Before that (11 December): the ICW menu has four buttons.

  roms/NDS/ICW Indie Promotion.nds 1,941,892 B  b74f3469
  The main menu had a fifth entry in the footer strip that jumped
  straight into Joe's house. The owner did not ask for it, so it is
  gone. The strip is plain, D-pad moves between MATCH, STORY, CREATE
  and EXPLORE, and four presses wrap around.

Before that (11 December): the two N64 games that still crashed.

  roms/N64/BMac Goes to War.z64     2,101,248 B  033ec1fb
  roms/N64/Get Away Drivers.z64     4,198,400 B  956322ee
  Both files are rebuilt with the correct Nintendo 64 library.
  The library on this machine was rebuilt at 11:10 today without the
  kit's handheld patch, and the two games built after that carried
  code the RG DS Plus core quits on. Convenience Store 64 was built
  before it, so it worked. The library is patched again and both
  games are rebuilt from it.

Before that (11 December): no beep on menu picks.

  roms/NDS/ICW Indie Promotion.nds 1,941,892 B  b74f3469
  Picking a level, starting a game and moving a line of dialogue
  no longer beep. Coins, the bell, tricks and landings still sound.

Before that (11 December): ICW ramp grind and air trick fix.

  roms/NDS/ICW Indie Promotion.nds 1,941,892 B  afb718e1
  On a quarter pipe, X alone now grinds along the lip instead
  of stalling in one spot. Holding X as you come down locks onto
  a rail or the coping, so a flip can end in a grind and the
  combo carries on.

Before that (11 December): ICW touch screen fix.

  roms/NDS/ICW Indie Promotion.nds 1,941,892 B  03482904
  Every tap after the first one was ignored. Cutscene next buttons,
  story choices and the PRESS A results screen now answer the stylus.

Before that (11 December, late): ICW quarter pipe and warehouse grind fixes.

  roms/NDS/ICW Indie Promotion.nds 1,941,892 B  83446603
  A lip trick used to drop in and stall again for the rest of the
  run; it now drops in once and lands in the park. Grinds in THE
  WAREHOUSE use the ring's own apron, ropes and rails.

Before that (11 December, evening): the ICW story unlocks.

  roms/NDS/ICW Indie Promotion.nds 1,941,892 B  33d8ff5f
  Finish a character's story and the reward is saved. JOE adds a
  second, bigger JABRONI HAWK level (THE WAREHOUSE, with the ICW ring
  in the middle) and a level menu. STEVE adds THE SOUTH FARM south of
  the Lakewood crossing: a brown and white trailer, a garden and hens.
  REBECCA turns BINMART into FRIENDSHIP BRACELETS. AUSTIN turns DR.
  VANE into the HDL OFFICE (HINDU DEFENSE LEAGUE). SQUID sells Somari
  comics at HOLO HITS.

Five files are new since the 10 December pack:

  roms/NDS/ICW Indie Promotion.nds 1,907,076 B  c77f5d49
  Every grapple move and every hold is drawn as two bodies doing
  that move. A body slam lifts a man and drops him. A DDT drives his
  head into the canvas. The sleeper hold stands behind the man. The
  pin is chest on chest. Viper Bros ends on level 8 with John Pork's
  money spread.

  roms/NDS/Somari Maker.nds 522,620 B  70a93626
  Hold DOWN and tap A to charge a spin dash. Each tap spins the hero
  faster. Release DOWN to launch. The top speed is 1.5 times a run.

  roms/N64/BMac Goes to War.z64 2,101,248 B  3c6bd8a1 (then 033ec1fb, now
  6c9a39c8 with the first-person movement above)
  The game no longer crashes just before the menu on the RG DS Plus.
  The menu text no longer goes through libdragon's printf code.

  roms/N64/Convenience Store 64.z64 4,198,400 B  e5c13d10
  The game no longer crashes before the menu. The music path is built
  by hand, and the file is built with the patched library.

  roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds 565,628 B  ad4dda0d
  A manual starts on D-pad UP then DOWN. A vert ramp gives real air.
  X on the coping grinds it. Bada Bing's back scenery is outside the
  wall, and the dancers walk across the flat. Ten songs are in the file.

The other files did not change. They are the 10 December builds.
The ICW file sits in the 10 December pack, but the copy here is the
11 December evening build with the story unlocks above.


WHAT WAS CHECKED
----------------

Somari Maker was played in DeSmuME here: the spin dash charged and
launched, and the charge bar was on the screen.

Bmac and Convenience Store 64 were booted in a headless ParaLLEl N64
core: each showed its logo and then its menu or title screen. The new
Bmac movement was checked in 77 engine checks and in frames of the same
source run on this computer: walking with the view held still, the look
turning the view, the tilt at its stop, and the gun with its flash. The
emulator here cannot move the N64 analog stick, so walking on the console
build was not seen; nothing was played on the handheld.

Nothing in this folder was played on the handheld. The handheld is the
only place the stock core's ARM64 recompiler runs, so that test is yours.


FULL LIST
---------

roms/NDS
  Cosmos Keeper.nds                          348,548  6f587151
  Friendship Bracelets.nds                   252,804  cc3f3abd
  Memphis Sigil.nds                          333,188  2010e882
  ICW Indie Promotion.nds                  1,950,084  0158391f
  Moonlight Holler.nds                       382,340  3e556459
  Somari Maker.nds                           523,652  0c926e07
  Tony Soprano Pro Skater - Glorified Crew.nds 574,852 f844d8f9

roms/N64
  BMac Goes to War.z64                     2,101,248  6c9a39c8
  Convenience Store 64.z64                 4,198,400  e5c13d10
  Get Away Drivers.z64                     4,198,400  956322ee
  Hollow Chorus 64.z64                     4,198,400  f2841827
  Notareal Wrestling 64.z64                4,198,400  cf85e48a
  Tony Soprano Pro Skater - Glorified Crew.z64 2,101,248 861e9bc2

roms/SFC
  Goodwill.sfc                             2,097,152  5ff4983a
  Hounds Reloaded.sfc                      4,194,304  1f138e0b
  Lakewood Run.sfc                         2,097,152  ae433416
  Super Moonlight Holler.sfc               2,097,152  2ea6020a

roms/GB
  Lakewood Run.gb                             32,768  5ab9be0e
  Moonlight Holler.gb                        524,288  90e331f3

roms/GBC
  Convenience Store.gbc                      524,288  4ec96d13
  Lakewood Run.gbc                            32,768  3e9a1a88

roms/GBA
  Hollow Chorus.gba                          119,544  9e4b1d30
  Lakewood Run.gba                            70,008  de41f2ec

roms/NES
  Lakewood Run.nes                            40,976  3181c785

roms/PSX
  domino_run.bin                           2,711,856  6e07a1fe
  domino_run.cue                                  73  6d0bd894
  notareal_wrestling_psx.bin                 199,920  6518b899
  notareal_wrestling_psx.cue                      85  d2de1030

28 ROM files. The md5 value is the first 8 digits of the full md5.
The list was made on 11 December 2026, evening, and copied on
12 December 2026 with no change. Every file in this folder was
checked against the build that made it, and no file in the folder
is older than its build.
