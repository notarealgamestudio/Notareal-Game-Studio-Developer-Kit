# ROM pack (14 December 2026, night build 2): `Notareal_ROMs_all_updated_2026-12-14e.zip`
7,615,463 B, 39 entries, 28 files, md5 `469b642a`, same `roms/<console>` layout, fresh `README.txt`. Only one ROM
changed: **ICW Indie Promotion** 2,262,404 B `b4564d58`. The duplicate buildings are gone (the Lakewood quick mart and
the lofts shared a footprint, and the diner's door was walled in; the south side is now two rows with a walkway), and
`tools/audit_town.py` checks every district for overlaps, blocked doors and people in walls. Every building has its own
128x64 shopfront with its own name (26 new facades, drawn from real business cues; quick marts stay quick marts), and
the shops that were opening on someone else's room have their own interiors: auto shop, storage unit, haul yard, bait
and tackle, pawn shop, laundromat, hay and silo sheds. Every person in the street now has a friendship slot, their own
question and two friend lines, and any eligible townsperson can be asked out and asked to move in, not only the three
dancers. The phone map buffer and the card shop's own display-list pool paid for the new art. Save magic `ICWJ`, so an
older save starts fresh once. Seen in DeSmuME: the QUICK MART shopfront on the rebuilt street, the map with every
building as its own named block, the AUTO SHOP interior, MEREDITH at FRIEND 5 with ASK THEM OUT and HOW IS YOUR WEEK
GOING, and all 47 facades decoded back as one contact sheet. Not verified: the RG DS Plus, the sound, a full date walked
end to end. Every other file is the earlier 14 December pack, byte for byte.

# ROM pack (14 December 2026, late): `Notareal_ROMs_all_updated_2026-12-14d.zip`
7,592,491 B, 39 entries, 29 files, md5 `4b4c52d1`, same `roms/<console>` layout, fresh `README.txt`. New in it:
**ICW Indie Promotion** 2,131,332 B `da0d0d2b` — the intro works again, with new graphics and new wrestling. The
studio mark plays on the top screen, then the two men walk in, tie up, shove, take a clothesline, and one is lifted
and thrown up out of sight; the picture moves to the bottom screen and he falls in and lands flat on the canvas, the
other man follows him down and covers him, the count goes 1, 2, 3 on the top screen over the broken edge and the
title card, and the start menu drops onto the bottom screen. A, START or a tap skips it. Every beat is now a keyed
pose pair with an eased blend, so a body settles instead of snapping, and the picture gains shadows on the canvas,
camera flashes in the crowd, a camera that moves with each beat, and a title card. No belt graphic in the intro. Also
new: **Legend of Stevie** 136,068 B `6d20b574` (`roms/NDS/Legend of Stevie.nds`) — it was in `ds/engine/stevie3d` but
no pack carried it. Every other file is the earlier 14 December pack, byte for byte. Seen in DeSmuME: the mark, the
tie-up, the lift, the throw, the fall onto the bottom screen, the cover, the count, the menu drop, and the skip with a
tap and with START. Not verified: the RG DS Plus, the sound, and Legend of Stevie in play (only its file and its
README were checked).

# ROM pack (14 December 2026, night): `Notareal_ROMs_all_updated_2026-12-14c.zip`
7,505,288 B, 38 entries, 28 files, md5 `928eb119`, same `roms/<console>` layout, fresh `README.txt`. New in it:
**ICW Indie Promotion** 2,082,180 B `428eeb23`. The car knocks people down and hurts them: they lie on the ground and
get up limping, and over 40 mph they lose friendship with you and the phone says so (the car now tops about 90 km/h,
so 40 mph is easy; the speed line shows km/h and mph). THE BENCH in the LAKEWOOD GYM gives one POWER point a day to
ten, and each point lands as extra damage in the ring. Every wrestler has his own entrance line and his own pyro
level (a heel gets boos, no fireworks), and a champion shows the belt off at the stage: the belt graphic over his
name, the belt's name, and the belt raised. The rival's entrance now gets its own name and belt too, and the walk to
the ring is twice as quick. **Save format changed (magic `ICW9`)** for the gym training, so an older save is ignored
once and the game starts from its defaults. Every other file is the earlier 14 December pack, byte for byte.
Not verified: the knocked-down body seen on screen, the limp, the friendship drop in the save, the RG DS Plus, the
sound.

# ROM pack (14 December 2026, evening): `Notareal_ROMs_all_updated_2026-12-14b.zip`
7,503,019 B, 38 entries, 28 files, md5 `933b06eb`, the same `roms/<console>` layout as the pack below, with a fresh
`README.txt` (size and md5 per file). New in it: **ICW Indie Promotion** 2,079,108 B `97d632f3`, the three follow-ups
of the GTA 5 / The Sims 4 / WWF WrestleMania 2000 study. Every wrestler now walks to the ring, not only the ones with
their own music: the stage fires two columns of pyro as he comes through the curtain and his name goes up on the bottom
screen (SELECT still skips it). SELECT in the flat opens ARRANGE THE FLAT: the D-pad slides the chosen piece on a
half-metre grid, L and R pick another piece you own, A keeps the new place and saves it, B puts it back; floor pieces
go anywhere, wall pieces slide along their wall. The town's routines were already in the build (each person walks to
work for the hours in his schedule, goes home at night, the fans leave after eleven); a shop door now says who is
inside on a shift, like the blips in GTA V. Seen in DeSmuME: the entrance with both pyro columns and the STEVE banner
(`ds/artifacts/icw_wrestling/screens/icw_entrance_pyro.png`), and ARRANGE after three RIGHT and one UP press, the
offsets at `+3 -1` and the sofa moved (`screens/icw_arrange_mode.png`). **The save format changed (magic `ICW8`)** to
hold the furniture places, so an older save is ignored once and the game starts from its defaults. Every other file
is the earlier 14 December pack, byte for byte. Not verified: the RG DS Plus, the sound, the door line on a normal
save, and the `ICW7` refusal (no old save was available).

# ROM pack (14 December 2026, latest): `Notareal_ROMs_all_updated_2026-12-14.zip`
7,477,855 B, 38 files, the same `roms/<console>` layout, with a fresh `README.txt` (size and md5 per file). New in it:
**ICW Indie Promotion** 2,066,820 B `7180bb42` (all eight new wrestlers walk the town and sit on the arena card, and
the seven life-sim improvements are in: show night with a booked opponent and a double purse, a sky and a town that
follow the clock, the partner in the flat and at ringside, a power bill, a seven-day food basket, a once-a-day gift,
sell-back at half price, phone messages, dates that start with a place, and a warm line for a close friend). The Lakewood crossing now opens east and west as well as north: THE
BLOCKS and WEST END, two new streets of houses, shops and flats, and Lakewood itself gains LAKEWOOD LOFTS, the gym and
the crossroads diner. The town has a clock, every person with a schedule walks to work in the morning and home at
night, and you can take a job at four shops and rent a flat you furnish from the Walton Market furniture aisle. Every
named person of the opposite sex can be a friend, a date or the person who moves in with you; Steve and Rebecca stay
together in every story. The three ICW belts are real championships, and every story path ends with a new chapter that
brings in the eight new wrestlers. The three belts are the owner's own paintings: a black and gold heavyweight, a white
and pink women's title and a black extreme title with barbed wire and skulls. HEMAVATI'S BELTS shows them on the
display case, one at a time, with the champion's name and LEFT/RIGHT to page. To make room in memory, the studio
logo, the create-a-wrestler background and the match HUD are stored as paletted pictures; they look the same. Every
other file is the 13 December build, byte for byte.

# ROM pack (13 December 2026): `Notareal_ROMs_all_updated_2026-12-13.zip`
7,394,519 B, 38 files, the same `roms/<console>` layout as before, with a fresh `README.txt` (size and md5 per file, and
which core opens which folder). New in it: **Somari Maker** 526,724 B `098b9cce` (the Sonic x Mario art repaint),
**ICW Indie Promotion** 2,012,548 B `c89f4128` (new arena floor and crowd textures, John Pork's money spread, and a
stylus tap on a wrestler now picks him at once, instead of flipping to page 2) and
**Tony Soprano Pro Skater** 585,092 B `493fc478` (the control test screen is out of the pause menu, and LEFT /
RIGHT now spin the skater in the air while the top L and R stay L and R). N64, SNES, GB, GBA, NES and PSX ROMs are unchanged: their toolchains are not installed
on the build machine. The three DS games for `roms/NDS` are also in `Notareal_DS_2026-12-12.zip` below.

# Fresh DS ROMs: Somari Maker ON/OFF switch, ICW handheld, Tony Soprano (13 December 2026)
# ICW storyline document (13 December 2026)
`ICW_STORYLINE.docx` (also `ds/docs/ICW_STORYLINE.md`) has every ICW story: each character's chapters in order, the
matches and opponents, all dialogue, both answers to each choice, and what happens after a win and after a loss. It is
made from the game scripts by `ds/icw_source/tools/dump_story.py`, so a story edit can be dumped again.

`downloads/Notareal_DS_2026-12-12.zip` holds the three DS games for `roms/NDS` and a README with the sizes and md5s.

- **Somari Maker.nds** 526,724 B `e1c94d06`: the stylus answers every tap again (it answered the first tap only, because
  the tap detector read the pen bit from the ARM9 key word, which says X, Y and TOUCH are held all the time). Seen in
  DeSmuME: a tap opens the menu, the next tap opens BUILD LEVELS. Section 15 of `ds/docs/SOMARI_MAKER.md` has the detail.
  The ROM also has the GADGETS tab ON/OFF SWITCH, BLOCK: SOLID ON and BLOCK: SOLID OFF.
  Bump the switch from below and the block types swap between solid and pass-through. Seen in DeSmuME on a test course in
  both directions; the title is on screen at frame 120. The handheld, the stylus placing the new items, and the sound were
  The stylus on the handheld was not checked.
- **ICW Indie Promotion.nds** 2,011,524 B `05acfd94`: the town pad follows the screen. The buttons are turned by the
  camera heading, so UP is the way the camera looks, DOWN is back toward you, and RIGHT and LEFT are your right and
  left, whichever way the town was entered or the car was left. Jabroni Hawk is on the NOTAREAL POCKET handheld list (nine
  games) and the main menu keeps its four buttons. Seen in DeSmuME: the logo at frame 120, then the menu; on a build
  whose camera looked east, holding UP walked him east and away from the camera, which is where the button points on
  screen. New this build: a road now leads to a different place at each end, so north of Route 9 is PONYVILLE, the next
  town over: a main street with five buildings (the Palomino club, Hemavati's belt shop, Janice's house, a motel, a pawn
  shop) and three new interiors. Talking to people now offers three answers, and each one moves a friendship count that is
  saved. As SQUID or AUSTIN, at friendship 2 or more, a fourth answer, ASK HER OUT, starts a relationship with JANICE,
  HEMAVATI or MARIAH. Seen in DeSmuME: Ponyville and its map, the club sign and its inside, Janice's question and answers,
  FRIEND 2, ASK HER OUT at friendship 4, the money go $120 to $180 and JANICE appear in the phone title bar. This build:
  the roster picker's page 2 also opens with the D-pad (RIGHT on the last tile, LEFT on the first) and with SELECT,
  because the owner's L button did not answer; L, R and SELECT all work here.
- **Tony Soprano Pro Skater - Glorified Crew.nds** 586,116 B `5556c598`: the 107-trick build. The overhead map letters are
  gold badges with the letter itself on them, so S K A T E R S reads as letters instead of seven gold coins; the white
  cross is you. The start is quiet now: the 1320 Hz tone that played on every A press is gone, and so is the two-note
  blip on the level card, so a run starts with the level's own song. Frame 120 is the NOTAREAL logo, then the intro
  storyboard and the title; A skips the intro. This is the newest ROM in the set.

The ICW hit freeze and camera shake were already in `match.c` (`thud()`, `hit_stop`, `cam_jolt`, a sound per weight), so
that work needed no new code. Not verified for any of the three: the RG DS Plus and the sound.

# ICW: Jabroni Hawk on the NOTAREAL POCKET handheld (12 December 2026, latest)
`ICW Indie Promotion.nds` is 2,011,524 B (md5 `05acfd94`).

The owner asked for the skater on the NOTAREAL POCKET handheld, and not on the main menu. The handheld list in
`ds/icw_source/source/world.c` had eight arcade cabinets; it now has nine games, and JABRONI HAWK is the last one,
under AIR HOCKEY. Picking it opens the whole skater, and the level menu with THE WAREHOUSE when Joe's story is done.
The not-owned line was too long for the screen and lost letters at both sides; it now reads
`HANDHELD - $60 AT WALTON OR SHAWN'S`. The main menu keeps its four art buttons.

Seen in DeSmuME: the shipped ROM at frame 120 is the four-button menu with `SEASON 1 - WEEK 1 - THROWDOWN` in the
footer and no JABRONI HAWK bar; in the town the START menu shows the short $60 line. A test build with the handheld
already bought shows `PLAY THE HANDHELD`, the nine-game list with JABRONI HAWK gold at the bottom, and
`JABRONI HAWK GO SKATER PRO` running after A (score 906). The four shots are in
`ds/artifacts/icw_wrestling/screens/40` to `43`. Not tested: the RG DS Plus, the sound, and buying the handheld for
$60 on a normal save. The ROMs folder `ROMs_2026-12-12` and `ds/artifacts/icw_wrestling` carry the new file; the
older zips were not repacked.

# Tony Soprano DS: a camera per skater state, and three balance meters (12 December 2026, latest)
`Tony Soprano Pro Skater - Glorified Crew.nds` is 566,652 B (md5 `141d5451`).

The Sk8land handoff the owner sent lists the states of the real DS engine and shows that its camera holds a set of
tuning numbers for each one (Pos and Look accel, Vert delay). Our camera had one setting for everything. It now has a
row per state: Ground 5.5 m back, 3.2 m up, 6 % of the turn a frame, aim 1.00 m; Vert air 6.4 m, 3.6 m, hold, 1.30 m;
Grind 4.6 m, 2.7 m, 10 %, 0.85 m; Bail 6.4 m, 3.6 m, 3 %, 1.00 m; small air 5.6 m, 3.3 m, hold, 1.10 m. In the air the
view still holds its heading, so a spin does not spin the screen.

Measured in DeSmuME on the shipped ROM, heading 90 degrees away from the camera heading, after three frames: ground
15.25 degrees, grind 24.39 degrees, bail 5.32 degrees. The air rows could not be measured in the test driver, because
the skater landed or flipped its heading inside the test.

The handoff is kept in [docs/research/sk8land](../docs/research/sk8land/README.md). It carries no physics numbers: its
own status table says gravity, vert geometry, the ollie impulse and the movement figures are all still not found, so
none of them were copied into this build.

Below is the same build's balance work: three meters and eight stats.

First step of the owner's upgrade plan. The lip tricks and the grinds used one balance meter, so a lip stall and a
50-50 wobbled the same way and no stat could tell them apart. There are three meters now: rail, lip and manual,
each with its own stat and its own tolerance (RAIL BAL 1.8 now, 2.25 at five points; LIP BAL 1.3 now, 1.75; MANUAL
BAL 1.25 now, 1.70). The HUD prints GRIND BAL, LIP BAL or MANUAL BAL and draws the meter that is live.

The stats page has eight rows: SPEED, OLLIE, AIR, HANG TIME, SPIN, RAIL BAL, LIP BAL, MANUAL BAL. AIR sets the launch
off a quarter pipe (0.19 now, 0.23 at five points) and HANG TIME sets the gravity in that air (0.0064 now, 0.0049).
There is no SWITCH stat: this engine has no switch stance, and a stat that changes nothing would be a lie on the
menu.

The career record grew from four stat bytes to eight. An old save carries the same fields up to the fourth stat, so
it is read, converted and written back instead of being thrown away.

Measured in DeSmuME on this build: a coping catch into a nose stall (a lip trick) moves `lbal` from 0 to 0.020 and
leaves `gbal` at 0.000; a manual moves `mbal`; the record reads 41 bytes in memory with eight stat slots.

NOT TESTED: the handheld, and the save conversion, because no old save file was available to try it. The stat-to-
tolerance change was not measured either: the probe could not catch the coping on demand.

# Tony Soprano DS: a vert ramp no longer throws you at the middle (12 December 2026)
`Tony Soprano Pro Skater - Glorified Crew.nds` is 565,628 B (md5 `789d4e61`).

An air off the quarter-pipe lip left the ramp at the lip height (the board popped up a metre when it was still at the
bottom of the transition), it rose 7 m from a 2.2 m ramp, and it came back down with added speed. Every landing then
turned the board 180 degrees in one frame and rolled it at the middle of the park.

The ramp now works the way it does in Jabroni Hawk, which the owner plays: the board leaves from the height it is at,
the launch is `0.050 + 0.50 x speed` capped at 0.19 (about 1.5 m over the coping, 2.8 m when pumped), a vert air falls
at one gravity (0.0064, no float at the apex), and the board swings round over about 8 frames after a landing or after
it runs out of speed on a ramp instead of snapping 180 degrees.

Measured in the ROM in DeSmuME, campaign level 1, at the +z wall: the peak height of the air fell from 7.08 m to 2.62 m
(3.80 m with a crouch-ollie and a grab), the air fell from 120+ frames to 65 to 98, and the swing after the landing takes
8 frames (the heading is 90 degrees from the body after frame 1 and closes on 180 by frame 8).

NOT TESTED: the handheld and the feel in the hands. The ROM was driven in DeSmuME only. The 180-degree turn at the end
of a vert air is still there: this engine uses the heading as the direction of travel, so a board that lands facing the
wall has to turn to ride back down the ramp.

# Tony Soprano DS: a wall keeps you on its line, nothing turns you into the level (12 December 2026)
`Tony Soprano Pro Skater - Glorified Crew.nds` is 565,628 B (md5 `b34304df`).

Riding into a wall already stopped the board and kept the heading. Three other moves still mirrored the heading at the
wall and fired the board at the middle of the level, and one of them fires when you let go of B, so crouching and letting
go at the wall threw you in: an ollie at the wall (WALLIE), X at the wall in the air (WALL RIDE, 30 frames later) and B
in the air at the wall (WALL PLANT). All three now turn the board along the wall and keep its speed.

Measured in the ROM in DeSmuME: an ollie at x -16.9 with heading 270 used to come out at -270 and run 1.4 m into the
level; the board now stays at x -17.000 with heading 180 and runs along the wall.

NOT TESTED: the handheld and the feel in the hands. The ROM was driven in DeSmuME only.

# Every current ROM in one folder and one zip, dated 12 December (12 December 2026)
`Notareal_ROMs_all_2026-12-12.zip` is 7,329,617 B (md5 `81b7cc84`) and holds the same 28 files as the 11 December pack
except Tony Soprano DS: 26 ROMs and 2 `.cue` files in the handheld's `roms/` folders, plus `README.txt` with the full
list, sizes and md5s. The copy `Notareal_ROMs_all_updated_2026-12-12.zip` is identical. The unpacked folder is
`downloads/ROMs_2026-12-12`.

Tony Soprano DS is the only rebuilt file: 566,652 B (`141d5451`). The rest is the 11 December set, byte for byte. The
newest builds inside are Jabroni Hawk `ICW Indie Promotion.nds` 1,944,964 B (md5 `2403ce70`), Tony Soprano DS
566,652 B (`141d5451`) and Bmac 2,101,248 B (`6c9a39c8`).

Checked: every one of the 29 files in the zip is byte for byte the same as the file in the folder, and all 26 ROMs match
the size and md5 in the pack's `README.txt` table.

NOT TESTED: the handheld was not used.

# Jabroni Hawk: the grabs, the 540s and the handplant work, and SELECT lists the moves (11 December 2026)
`ICW Indie Promotion.nds` is 1,944,964 B (md5 `2403ce70`). Three things stopped the tricks from being there.

A grab opened only on a fresh press of A, so a player who held A and ollied got nothing: an A held through a whole vert
air scored no trick. INDY was swapped for METHOD in a vert air, so it did not exist on the ramp. And the shoulders spun
7 degrees a frame, so a full air with R held gave 399 degrees and the game printed `360 SPIN`; a 540 needs 485, so a 540
could never appear. A is held now, INDY is on A alone, and the spin is 10 a frame. The same air gives 580 and the game
prints `540 SPIN`.

A lip stall also needed X **and** a direction, so holding X alone on the way down was a travelling 50-50 and nobody could
find the stall, the handplant or the drop-in. Out of a vert air, X alone is an AXLE STALL now; A in it plants the hand.
From the ramp or the deck X alone still rolls along as a grind.

There was no move list at all. **SELECT** in a run opens seven pages (BASIC, FLIPS, GRABS, GRINDS, LIP, MANUALS/WALL,
SPECIALS) and pauses the clock. The bottom line of the game screen now reads `L/R SPIN  R REVERT  SELECT MOVES`.
Grab keys: A alone or held INDY, LEFT MELON, RIGHT METHOD, UP NOSEGRAB, DOWN TAILGRAB, up-left CROSSBONE, up-right MUTE,
down-left BENIHANA, down-right JAPAN AIR.

Measured in the ROM: A held through the air `INDY + PERFECT LANDING`; LEFT + A `MELON`; RIGHT + A `METHOD`; R held
`540 SPIN`; X at the lip `AXLE STALL`, then A `AXLE STALL + HANDPLANT + DROP IN`. The seven pages were looked at on
screen in DeSmuME.

NOT TESTED: the handheld. The Tony Soprano DS file is unchanged in this pack (md5 `d9e1c948`).

# Jabroni Hawk gives you the air off the vert ramp (11 December 2026, later)
`ICW Indie Promotion.nds` is 1,941,892 B (md5 `d58940c9`). The game thought X was held on every frame: libnds's own key
word reports X, Y and the touch screen as held with nothing pressed (measured `0x5c00`), and Jabroni Hawk read that word
directly, so the "a held X catches a rail as you come down" rule ran all the time and every vert air was grabbed by the
coping. The game now takes only the ten buttons the ARM9 scans itself, and X and Y from the ARM's mailbox, where they
really arrive.

Measured in the ROM, riding up the south quarter pipe with no button pressed. Before: he left the lip, rose 2.83 m, the
coping took the board at vy -0.032 and he stayed on the lip. Now: 62 frames in the air, peak 2.83 m, 0 frames grinding,
he lands back in the ramp and rides away; pumped to speed 0.31 the air reaches 3.67 m. Holding X still grinds the lip on
the way down, now only from just above it.

NOT TESTED: the handheld. The Tony Soprano DS file is unchanged in this pack (md5 `d9e1c948`): its input layer has the
same phantom X, but the change there could not be proven yet, so it was left exactly as it was.

# The skaters stop at a wall now, they do not bounce back to the middle (11 December 2026, evening)
`Notareal_ROMs_all_updated_2026-12-11.zip` (7,323,656 B, md5 `a2c6fc1c`, 28 ROMs in 38 entries, 40 MB unpacked) holds
every current ROM that ships with the kit: DS, N64, GB, GBC, GBA, NES, SFC and PSX, in the same `roms/` layout the
handheld uses, plus `README.txt` with the full list, sizes and md5s. It was built at 20:45 today; the copy
`Notareal_ROMs_all_2026-12-11.zip` is identical. The newest file inside is the Jabroni Hawk build in the section above.

`ICW Indie Promotion.nds` is 1,941,892 B (md5 `4b9e9d37`) and `Tony Soprano Pro Skater - Glorified Crew.nds` is
565,628 B (md5 `d9e1c948`). Riding into the side wall of a level mirrored the heading (`yaw = -yaw`) in the same frame,
so the board turned round 180 degrees and rolled back at the middle of the level at 60% of the speed. A wall now stops
the board and keeps the heading, so you steer away yourself, the way the Tony Hawk games do it. Brushing a block or the
base of a ramp also turned the board by itself; it now turns only when the player steers.

Measured in the Tony Soprano DS file here, riding at the left wall with no button pressed: before, the heading was 270
and became -270 in one frame and he rolled from x -12.5 back to x -6.4; on this build the heading stays at 270 and he
stops at x -17.0. The ICW file does the same (stops at x -17.1, heading 270). Both files boot here; the skater rides and
climbs a quarter pipe in the Tony file, and the ICW file shows its title screen.

NOT TESTED: the handheld. Nothing was played on the RG DS Plus; this is measured in DeSmuME on this computer.

The newest N64 game is still Bmac, md5 `6c9a39c8`; Tony N64 is `861e9bc2`.

# Finishing an ICW story now unlocks something (11 December 2026)
`ICW Indie Promotion.nds` is 1,941,892 B (md5 `b74f3469`). Every story saves a reward when it reaches THE END.

# Air tricks work on both skaters (11 December 2026, latest)
`ICW Indie Promotion.nds` is 1,941,892 B (md5 `2bb722e8`). `Tony Soprano Pro Skater - Glorified Crew.nds` is 565,628 B
(md5 `ad4dda0d`) and its N64 twin is 2,101,248 B (md5 `861e9bc2`).

ICW: a held X snapped onto the coping from two metres away and again at the top of the air, so a vert ramp was a grind
before it was an air and no trick ever fitted. A held X now needs the board on the line and only catches on the way down.
Seen with a RAM probe: the skater leaves the lip, rises 0.8 m over the coping, takes a grab or a kickflip (the combo goes
from 0 to 1 in the air), then catches the coping on the way down and the combo goes to 2.

Tony, both versions: the body stayed plumb and the legs stayed in the riding pose, so an air looked like standing still
and every flip looked the same. The torso now leans back on the way up and forward on the way down, the legs play the
trick (front foot out for a kickflip, the mirror for a heelflip, both knees up for a shove-it), the deck rolls so its
underside shows, and a spin turns the body. The push back to the middle came from the wall rule that turned the heading
round 180 degrees in mid-air; it now only stops the board and keeps the heading.

NOT TESTED: the handheld. The Tony vert-ramp case was reasoned from the code path and not watched in an emulator run.

# The ICW menu has four buttons again (11 December 2026)
`ICW Indie Promotion.nds` is 1,941,892 B (md5 `b74f3469`). The footer strip of the main menu held a fifth entry that
jumped straight into Joe's house. The owner did not ask for that shortcut, so it is gone. The menu is MATCH, STORY,
CREATE and EXPLORE, D-pad moves between those four and wraps, and the strip under them is plain and empty.

Checked in DeSmuME: the menu shows the four buttons and no Joe text, four DOWN presses wrap from EXPLORE back to MATCH,
and A on MATCH opens the match type screen.

# The two N64 games that still crashed on the RG DS Plus (11 December 2026)
`BMac Goes to War.z64` is 2,101,248 B (md5 `033ec1fb`). `Get Away Drivers.z64` is 4,198,400 B (md5 `956322ee`). Both are
rebuilt and both boot here: Get Away Drivers to car select, Bmac to the briefing.

The Nintendo 64 library on this machine was rebuilt at 11:10 today **without** the kit's handheld patch. The two games
built after that time (Get Away at 11:15, Bmac at 11:28) carried library code the RG DS Plus core quits on: the EMUX
probe writes a reserved coprocessor instruction, 64-bit uncached addresses go through a window the older core does not
map, and the pad, save and audio code copy 8 bytes at a time with unaligned instructions. `Convenience Store 64.z64`
was built at 10:16, before that rebuild, with the patched library, which is why it loaded for you and these two did not.

The patch is applied again, the library is rebuilt, and both games are rebuilt from it. `n64/compat_scan.py` now says
PASS for both; before the rebuild it said FAIL with 126 problems each.

NOT TESTED: the handheld. The ARM64 recompiler of the stock core is the only place the fault shows, so the check is yours.

# No beep on a menu pick or a level start (11 December 2026)
Every A press played a short square-wave beep at 1320 Hz, and every stylus tap an 880 Hz one: picking a level, starting
a game, moving a line of dialogue on. Those two sounds are gone, so the screens change in silence. The sounds the game
means to make stay: coins, the bell, tricks, landings and bails.

# Jabroni Hawk: ramp grinds move, and an air trick can end in a grind (11 December 2026)
On a quarter pipe, X alone used to lock an axle stall, which holds one spot, so a ramp grind did not move. X alone is
now a coping grind that runs along the lip. A direction on the lip still gives the stall tricks (UP nose stall, DOWN
disaster, LEFT invert, RIGHT bluntslide).
X held, not only pressed, now locks onto a rail or the coping as the board comes down, so a flip or a grab can end in
a grind and the combo carries on. The landing frame also checks for a rail under the board before it counts as a
landing. A grind that runs off the end of the lip drops into the ramp instead of bouncing in place, and a rail just
left cannot catch again for a moment, so a long hold of X does not fill the combo with the same trick.
Seen in DeSmuME: holding X up a quarter pipe grinds the whole lip (x 4 to 17) as one 50-50, then drops in and banks;
a kickflip in the air then X catches the lip and grinds it (`shots/icw_skate_grind_combo.png`).

# Touch screen: tapping works again (11 December 2026, latest)
Every tap after the first one was ignored. The game copied the pen position to libnds on every frame, even after the
pen lifted, so it kept treating the screen as touched and never armed the next tap. The first tap after a reset worked;
after that, cutscene next buttons, story choices and the "PRESS A" results screen did nothing with the stylus.
The pen state now comes straight from the ARM7 input mailbox, and it is only copied while the pen is down.
Seen in DeSmuME on the shipped ROM: menu tap opens STORY, tap on STEVE starts his story, two taps move the backstage
scene on (`shots/icw_touch_story.png`), and on the run results a tap returns to the menu
(`shots/icw_touch_results_menu.png`).

# Jabroni Hawk: ramps and grinds fixed (11 December 2026, late)
On a quarter pipe the skater used to stall on the coping, drop in, and stall again for the rest of the run: the drop-in
was marked as a wall air, so the landing turned him back into the wall. The drop-in is now a normal fall into the park.
Grinds in THE WAREHOUSE also read Joe's floor rails instead of their own; they now use the ring's apron, ropes and the
warehouse rails. What I saw in DeSmuME: one axle stall, one drop-in, PERFECT LANDING, `740 x 3 = 2220`, score 9130
(`shots/icw_skate_lip_stall.png`, `shots/icw_skate_dropin_landed.png`).

- **Joe:** JABRONI HAWK gets a second, bigger level, THE WAREHOUSE, and a level menu before the run. The warehouse
  floor is about twice Joe's park, and the ICW ring stands in the middle, with its apron and ropes as grind lines.
- **Steve:** THE SOUTH FARM opens south of the Lakewood road crossing, through a wooden gate. Steve and Rebecca live
  there in a brown and white trailer, with a small garden and a hen yard with a coop.
- **Rebecca:** BINMART becomes FRIENDSHIP BRACELETS. The sign, the shop name and the inside change: pink display
  cases, Rebecca behind the till, jewellery instead of bins.
- **Austin:** DR. VANE becomes the HDL OFFICE, inside and out. The shop sign reads HINDU DEFENSE LEAGUE OFFICE, and the
  plaque on the desk in the office gives the full name.
- **Squid:** HOLO HITS sells Somari comics at the help desk, three dollars a book.

The reward is stored in the save file, so it stays after a reset. The save format changed (magic `ICW3`), so an old
`icw_save.bin` is ignored and the game starts from its defaults once.

What I saw in DeSmuME, on test builds that switch the unlocks on: the level menu and THE WAREHOUSE with the ring
(`shots/icw_jabroni_level_menu.png`, `shots/icw_jabroni_warehouse_ring.png`), the South Farm with trailer, coop and
hens (`shots/icw_south_farm.png`), the FRIENDSHIP BRACELETS sign over the old BinMart and the shop inside
(`shots/icw_friendship_bracelets_sign.png`, `shots/icw_friendship_bracelets_shop.png`), and the new HOLO HITS COMICS
and HDL signs in Lakewood (`shots/icw_lakewood_new_signs.png`). I also played Steve's final chapter to the end card in
the emulator and read `unlocks[0] = 1` and `story_prog[0] = 8` from RAM, so the story really sets the flag.

NOT TESTED: the handheld, Tony/Jabroni trick checks with the new level, and the friendships shop by walking to it
from the street (the room was opened directly in a test build).

# Jabroni Hawk is in the ICW menu now (11 December 2026)
`ICW Indie Promotion.nds` is 1,907,076 B (md5 `c77f5d49`). Two things are new.

The main menu has a fifth entry: a **JABRONI HAWK** bar across the bottom of the screen, gold when it is picked.
Touch it, or move the pad to it, and press A. The skater starts at once, on Joe's floor, with no walk through
story mode. Joe's house in story mode still works as before.

Flips, grinds and the revert were dead: X and Y live in the ARM7's keypad register and did not reach the game.
They do now, so Y is a flip, X is a grind or a lip trick, R is the spin and the revert, as the bar at the bottom
says. The air works too: one ollie in the plaza showed `OLLIE + KICKFLIP + INDY` at `196 x 3` while the skater was
in the air, then landed `PERFECT LANDING` and banked `349 x 4 = 1396`.

The source now builds: `ds/icw_source` has a BlocksDS Makefile, the data files and every source file, so
`make` there writes the ROM. See `ds/artifacts/icw_wrestling/SOURCE.md`.
Not on the handheld yet: the ROM was seen in DeSmuME, not on the RG DS Plus.

# Bmac moves like Halo and Call of Duty (11 December 2026)
`BMac Goes to War.z64` is 2,101,248 B, md5 `6c9a39c8`. The first-person camera is turned by the **d-pad** (look: yaw and
tilt, the tilt clamped) and the **stick** walks and strafes in the frame of the picture; walking never turns the picture,
which is the fault the owner felt as "strange movement". Forward is 4.7 units a second (CoD4's `g_speed` is 4.83 m/s),
strafe 0.85 of that and backpedal 0.75, with diagonals clamped so they are not faster. The body faces the view, so the
fists and the gun point at the crosshair. There is a small walk bob, weapon sway on a turn, and a view kick per shot that
settles. The engine checks went from 73 to 77 and all pass; the campaign bot still clears the four missions on Normal.
Frames of the same source show walking with the view held, the look turning the view, the tilt at its stop, and the gun
with its muzzle flash. The ROM booted in the headless ParaLLEl N64 core to the title. **Not tested on the handheld**, and
the emulator here cannot move the analog stick, so walking on the console build was not seen.

# Two N64 games rebuilt (11 December 2026)
`BMac Goes to War.z64` is 2,101,248 B (md5 `6c9a39c8`; `033ec1fb` before the first-person movement below, and `3c6bd8a1` before the 11 December library fix above). Play is one view now: the camera sits at Bmac's eyes and his
own third-person body is not drawn, so his back and the floating hands are no longer on screen together. The fists and
a new gun are drawn at the bottom of the screen.
`Get Away Drivers.z64` is 4,198,400 B (md5 `956322ee`; `8ab65f5a` before the library fix above). Its menu and HUD text no longer go through libdragon's printf.
That code uses the LWU instruction, which the ARM64 ParaLLEl core on the RG DS Plus dies on. The game boots in the
ParaLLEl core here: logo, title, STORY MODE menu, car select and the race.

# Every current ROM in one folder (11 December 2026)
`ROMs_2026-12-11/` holds all 26 current ROMs in the handheld's folders, plus `README.txt` with the size and md5 of each
file. The same set is packed as `Notareal_ROMs_all_2026-12-11.zip` (7.3 MB). Copy each folder to the same folder on the
handheld:
- `roms/NDS` (7) — open with DraStic
- `roms/N64` (6) — open with the N64 core
- `roms/SFC` (4), `roms/GB` (2), `roms/GBC` (2), `roms/GBA` (2), `roms/NES` (1), `roms/PSX` (2, open the `.cue`)
Five files are newer than the 10 December pack: `ICW Indie Promotion.nds` (1,907,076 B `c77f5d49`, every move and hold
drawn as two bodies, Viper Bros ends on level 8), `Somari Maker.nds` (522,620 B `70a93626`, the spin dash), `BMac Goes to
War.z64` (2,101,248 B `6c9a39c8`, first-person movement and look), `Convenience Store 64.z64` (4,198,400 B `e5c13d10`, no
crash before the menu) and `Tony Soprano Pro Skater - Glorified Crew.nds` (565,628 B `ad4dda0d`, the eight-pass play
fixes with all ten songs). The rest are the 10 December builds and did not change. Somari was played in DeSmuME; Bmac
and the store booted in the headless ParaLLEl N64 core. Nothing here was played on the handheld.

# The wrestlers now wrestle, and Viper Bros has an ending (11 December 2026)
The ICW file is 1,907,076 B (md5 `c77f5d49`). Two things changed.

**The wrestling.** Every grapple move and every hold is drawn as two bodies doing that move, not two men standing near
each other. A body slam lifts a man off the mat and drops him. A DDT puts his head under the arm and drives it into the
canvas. A neckbreaker drops him across the shoulder. A belly-to-belly suplex turns him over in the air. A chokeslam takes
him off his feet by the throat, legs kicking, then drives him flat. The sleeper hold is the one you reported: the attacker
now stands behind the man and puts a forearm under his chin, and the man sits in front of him clawing at the arm. An arm
bar has the man on his back with the arm pulled straight, a leg lock has the knee barred over, and a pin is chest on chest,
head to head. The tie-up is a collar and elbow with both men's hands on the other man.

The pad works like WrestleMania 2000: A strikes (tap A again for the next blow in the chain), B grapples, and pointing the
pad during the tie-up chooses the move out of it. B+DOWN is the belly suplex, B+UP the body slam (chokeslam at 50%
momentum), B+LEFT or B+RIGHT the DDT or neckbreaker. L blocks. Hold R and point to run. Y pins a downed man, or taunts.
X picks up a chair or a stick, climbs the cage, or takes the top rope. B+DIR on a downed man locks a hold; mash A or B to
escape one.

**Viper Bros**, in the same arcade: each level now ends with John Pork doing a money spread instead of Ballerina
Cappuccina, the pickups are white rocks and long glass tubes instead of gold coins, and level 8 is the last level. It ends
with Viper between two girls in bikinis, each holding out a money spread.

Copy the file from `roms/NDS` and open it with DraStic. Delete the older copy first; the name is the same.

# One zip with both games (10 December 2026)
`ICW_and_Tony_2026-12-10.zip` (0.9 MB) holds just two files, both in `roms/NDS`:
- `ICW Indie Promotion.nds` 1,907,076 B `c77f5d49` — the new Cruisin' the Planet: easy steering and crashes that tumble;
- `Tony Soprano Pro Skater - Glorified Crew.nds` 564,604 B `45378802` — the DS game with its original ten songs.
`README.txt` inside says what changed and what was checked. Copy both files to `roms/NDS` and open them with DraStic.

# Cruisin' the Planet: easy steering and real crashes (10 December, late)
The ICW file is 1,907,076 B (md5 `c77f5d49`). In the Holo Hits arcade, Cruisin' the Planet now has steering that holds:
the car stays in its lane with your thumb off the D-pad, and a bend is a small correction instead of a fight. Hitting a
car or the guard rail wrecks the car: it spins, rolls, hops and throws sparks and dust, the camera shakes, the message
says WRECKED!, TOTALED! or OFF THE TRACK!, the body shows damage, and after a moment the car is back on the road with the
engine stalled. Hold A and it catches. Older copies only cut your speed, with no crash and no tumble. Put the file in
`roms/NDS` and open it with DraStic.

# Check your skate files first
Both Tony Soprano Pro Skater ROMs changed on 10 December, and the DS file changed again on 11 December to put the original soundtrack back. The DS file must be 564,604 B (md5 `45378802`) and the N64 file 2,101,248 B (md5 `5d95c20b`). Older DS copies have the wrong music or no music, the ramp that pushes you forward, a coping grind you cannot leave, and no manual from the D-pad.

# The Tony Soprano music is back (10 December, night)
The DS game has its original soundtrack back: ten songs are inside the ROM. One plays on the title card, one in the menu, and eight take turns on the levels. The six songs of the 10 December build are gone. Older DS copies were built without songs, so they were silent. The N64 game has no music player and does not play music; its game is otherwise unchanged.

# Check your ICW file first
The ICW Indie Promotion ROM must be 1,907,076 B (md5 `c77f5d49`). If yours is 1,863,044 B, it is the 9 December build: it has no John Pork, no big 6 and no big 7 in Triple T's Carved Quest, the old racing cars, and no crashes in the race. Delete it from the handheld, then copy the file from a zip below. Both 9 December packs now carry the 10 December ICW as well.

# Every ROM changed today (10 December 2026)
`Notareal_ROMs_today_2026-12-10.zip` (1.6 MB) holds all seven ROMs that changed today, in the handheld's folders:
- `roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds` 564,604 B `45378802` — a manual starts on D-pad UP then DOWN (nose manual: DOWN then UP), a vert ramp gives you real air, X on the coping grinds it instead of stopping, Bada Bing's back wall no longer covers a vert ramp and its rope line runs along the side wall, and the dancers walk across the flat; the original ten songs are in the ROM (title, menu and eight level songs); this build also keeps the fixed vert ramps, the new button layout, Tailslide, Invert and Bluntslide
- `roms/NDS/ICW Indie Promotion.nds` 1,907,076 B `c77f5d49` — the wrestler's own face from the photo on a drawn head with hair, neck and shoulders on the picker, the Thief's mask photo, full names, a typed nickname, a taunt per wrestler, Rumble Royale, walking up the steps and between the ropes, a tap out in Last Man Standing, and the chair and kendo stick in the hand; a pin is now a race with the referee, so a singles match lasts minutes; in story mode each chapter's match is harder than the last (chapter 1's rival hits at 85% and only covers a man under 20% health, chapter 8's at 120% and under 55%); Jabroni Hawk has the same layout and the same vert ramp fix
- `roms/NDS/Somari Maker.nds` 522,620 B `70a93626` — hold DOWN and tap A to charge a spin dash (each tap spins the hero faster and fills the bar; release DOWN to launch at up to 1.5x run speed); the wide loop, the Sonic tunnels, Dr. Gatorman
- `roms/NDS/Friendship Bracelets.nds` 248,700 B `42e43279` and `roms/NDS/Hollow Chorus.nds` 330,108 B `1731d1f4` — both had an empty game-data block and booted into nothing; they boot into their own game now
- `roms/N64/Tony Soprano Pro Skater - Glorified Crew.z64` 2,101,248 B `5d95c20b` — rebuilt from the same fixed engine as the DS build, with the ramp launch, the coping grind and the D-pad manual; its second and third flip in one air are open (B again after 4 frames gives DOUBLE and TRIPLE), so the N64 vert ramps and air combos match the DS ones
- `roms/N64/BMac Goes to War.z64` 2,101,248 B `3c6bd8a1` — first person: the camera is at Bmac's eyes, his own body is
  not drawn in that view (no more body plus floating hands), and the fists and a new gun sit at the bottom of the screen;
`README.txt` inside says what changed in each one and what was checked. The Tony vert numbers come from a DS emulator run on a build with the same vert code; Somari, Friendship Bracelets and Hollow Chorus were booted there in their own work today. This round fixes the two things the owner reported on all three skate builds: the skater no longer sticks to a vert
coping (a lip stall now ends on X too, after 40 frames instead of 75/120, and a 20-frame lockout stops the held button
from grabbing the pipe again), and the N64 Tony can flip again in the same air, so doubles, triples and a flip then a grab
work there. Jabroni Hawk also keeps a coping taken from the ramp as a moving grind instead of a stall. The skate air rules
were checked on the PC against the real N64 engine code (32/32); nothing was played on the handheld.

This ICW build also makes a wrestling match last: damage is spread over about 25 moves instead of ten, a pin is a race with
the referee (a fresh man kicks out at 1, a worn man stays down, and A/B presses buy frames), a beaten man gains momentum
faster so a comeback is possible, and the CPU only covers you when you look beaten. MASH A + B when you are pinned.

This ICW build also stops a stage from jumping when you shoot a minion (only a boss ends a stage now), gives the big 6 and
the big 7 arms and legs, and makes every thrown 7 read as a 7 (a diagonal stem, drawn bigger on a dark plate). Checked as a
file only: no DS emulator here, so the bosses and the stage rules were not seen in play.

This ICW build was built with BlocksDS, and its Cruisin' the Planet cabinet was booted in DeSmuME here: the car held its lane at 175 km/h with no steering, a steering tap came back to the middle, and a rail hit and a traffic hit both tumbled the car, showed the crash message and put it back on the road. The rest of ICW was checked as a file only. The Tony N64 file was checked as a file only; Bmac was also booted here, as the note below the list says. Nothing was played on the handheld.

This ICW build also gives every wrestling move its own pose sequence instead of one flail, puts Jabroni Hawk's
floating N and I back within reach and fixes his rail grind and his air tricks, and rebuilds the Cruisin' the Planet
cars at their real size (they were 3.3 times too tall and the player's car sat on the camera).

It also finishes Triple T's Carved Quest as a story. The princess is Ballerina Cappuccina now. On stages 4, 8, 12 and
16 she is locked in a cage behind John Pork; when he is beaten on 4, 8 and 12 he stays alive, pulls the cage off the
screen and the game says he took her to another castle. Stage 6's boss is a big 6 that throws little 7s, stage 7's boss
is a big 7 that throws little 6s, and every other stage keeps Barone Brodo. Stage 16 is a three act John Pork fight: 210
hits in all, a ground punch and three men out of the sky between acts, then he vanishes, leaves a key, and Triple T
unlocks the cage for the happy ending. If John Pork takes your last life, he fans his cash over you first. All of that art is drawn from blocks,
and it follows the owner's John Pork sheets: pig head, blue denim jacket, brown cargo pants, a pistol and a fan of cash.

# The ROMs we worked on (10 December 2026)
`Notareal_ROMs_worked_on_2026-12-10.zip` (0.4 MB) holds the two DS ROMs changed in this work, sorted for the handheld's `roms/NDS` folder:
- `Tony Soprano Pro Skater - Glorified Crew.nds` 563,580 B `4d02bd4a` — the vert ramps now rise by your own speed (0.49 m of air over the coping on a plain run-up, 1.91 m at speed), nothing turns you at the top, and the board turns round on the landing; this build also has the new button layout (B ollie, direction+X grinds, L/R spin, top+X lip tricks, and the TRICKS screen lists every move)
- `Somari Maker.nds` 522,620 B `70a93626` — hold DOWN and tap A to charge a spin dash (release DOWN to launch, faster than a run); the wide loop, the Sonic tunnels, Dr. Gatorman
`README.txt` inside says where each file goes and what was checked. The vert ramp numbers were measured in a DS emulator on the build with this same vert code; the Tony file here (new button layout) was checked as a file only, because the emulator libraries were gone from this machine. Somari was built and checked the same day. Neither was played on the handheld.
For ICW use `New_ROMs_2026-12-10.zip` below; for the rest of the library use `Notareal_ROMs_all_2026-12-10.zip` below.

# New ROMs (10 December 2026) — just the two skaters
`New_ROMs_2026-12-10.zip` (1.1 MB) holds only the builds with the new button layout:
- `roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds` 563,580 B `4d02bd4a` (Tony Soprano is on the owner's layout: B ollie, direction+Y flips with double/triple, direction+A grabs, direction+X grinds, top+X lip tricks, d-pad flat tricks, L/R spin, tap R revert, L+B nollie; the missing Tailslide, Invert and Bluntslide are real tricks now, and the TRICKS screen lists every move)
- `roms/NDS/ICW Indie Promotion.nds` 1,907,076 B `c77f5d49` (the wrestler picker shows each wrestler's own face from the photo, set on a drawn head with hair, neck and shoulders, instead of the flat face wrap, the Thief's head and menu picture come from his white-mask photo, and the picker shows the whole name instead of cutting the end off; a touch keyboard in the creator lets you type a nickname of your own; every wrestler has a taunt of his or her own, each one a different motion; Rumble Royale replaces the two out of three falls, with a new man down the ramp every 60 seconds and an elimination only by throwing a man over the top rope; the wrestlers now walk up the steel steps and step between the ropes into the ring instead of gliding through them; in Last Man Standing a tap out wins as well as the 10 count, and after the bell the winner steps between the ropes and leaves the ring; the same layout and the same new tricks for Jabroni Hawk; in a No DQ match the steel chair and the kendo stick now sit in the hand and swing with the arm instead of sitting inside the body)
- `roms/N64/Tony Soprano Pro Skater - Glorified Crew.z64` (unchanged engine, checked as a file)
`README.txt` inside the zip lists every button and every direction. Both DS ROMs were built with BlocksDS and checked as files: the ROM md5 matches the artifact, the header is valid, and the new move names are in the ROM. No DS emulator runs here, so neither was played.
# All ROMs (10 December 2026) — the whole set
`BMac Goes to War` (N64) was rebuilt today with a new walk and aim: the stick walks Bmac in the direction you point it
(the body turns onto it, with soft starts and stops), the camera swings behind the walk instead of whipping with every
turn, and with a gun out the shot goes where the crosshair is, with a wider pull onto a man in sight. The numbers are
in `ds/engine/bmac64/source/bm_data.h` (`P_ACCEL`, `P_TURN_MAX`, `CAM_FOLLOW`, `CAM_AIM`, `AIM_CONE`, `AIM_SNAP`,
`AUTOAIM`). That build crashed on the RG DS Plus when play started, so it was built again: the pad was copied every
frame through libdragon's packed input struct, and libdragon itself was linked without `-mmemcpy`, so both held unaligned
load and store pairs that the stock handheld core's ARM64 recompiler breaks on. The copy is gone, `-mmemcpy` is on, and
`n64/compat_scan.py` now passes. Checked here: `test_bmac_n64` 4/4, the bot still clears the campaign, and the cartridge
was booted in the headless ParaLLEl N64 core through the title, the briefing and 2,400 frames of Mission 1. Not played
on the handheld.

`Convenience Store 64` (N64) also crashed before the menu screen on the handheld, and it is rebuilt too. Two things
were wrong: the file was built before libdragon was rebuilt with the kit patch (so its pad and save code held unaligned
load and store pairs), and the music loader built each file path with `snprintf`, which runs at start-up and uses an
`lwu` instruction the handheld core crashes on. The path is built by hand now, and the ROM is built with the patched
library. Checked here: compat scan PASS, no printf call from game code, and the cartridge booted in the headless
ParaLLEl N64 core to the logo and the title screen. Not played on the handheld.

The next build stops the crash that happened before the menu screen. The title and every menu line were formatted with
libdragon's `snprintf`, and that code starts with an `lwu` instruction. The stock handheld core (ARM64 recompiler) crashes
on `lwu`, and the menu prints its lines before the first menu frame, so the game died just before the menu. Bmac now uses
its own small formatter (`bm_fmt` in `ds/engine/bmac64/source/bmac.c`), so no game code calls printf. The library copy is
still in the ROM because libdragon's crash dump calls it, but the game never runs it. Checked here: compat scan PASS, no
printf call from game code in the disassembly, `test_bmac` 16/16, `test_bmac_n64` 4/4, and the cartridge booted in the
headless ParaLLEl N64 core to the menu (all six lines), the Cinder Row briefing and the prologue. Not played on the
handheld: the device is the only place the ARM64 recompiler runs.
`Notareal_ROMs_all_2026-12-10.zip` (7.3 MB) holds every ROM, sorted into the handheld's folders, with `README.txt` saying which core opens which file:
- `roms/NDS` (7): ICW Indie Promotion, Tony Soprano Pro Skater - Glorified Crew (both with today's vert ramp fix and the new button layout), Somari Maker, Cosmos Keeper, Friendship Bracelets, Hollow Chorus, Moonlight Holler
- `roms/N64` (6): Tony Soprano Pro Skater - Glorified Crew, Get Away Drivers, Convenience Store 64, Notareal Wrestling 64, Hollow Chorus 64, BMac Goes to War
- `roms/SFC` (4), `roms/GB` (2), `roms/GBC` (2), `roms/GBA` (2), `roms/NES` (1), `roms/PSX` (2, open the `.cue`)
Every DS ROM in the zip was booted in a DS emulator here and showed its own title or menu. The N64, SNES, GBA, GB, GBC, NES and PSX files were copied from `releases/NOTAREAL_ROMS.zip` and checked as files only. Left out: the bare PS-EXE (the handheld cannot start it) and the unverified Berea builds.
Friendship Bracelets and Hollow Chorus are the builds that fix the empty-data boot failure of 2026-12-09; the release pack still had the old copies, and it now has these.

# ROMs (10 December 2026) — everything from today
`Notareal_ROMs_2026-12-10.zip` (3.4 MB) holds every ROM that changed today, sorted for the handheld:
- `roms/NDS/ICW Indie Promotion.nds` 1,907,076 B `c77f5d49` (each wrestler's own face from the photo on a drawn head with hair, neck and shoulders on the picker, the Thief's white-mask face wrap from the owner's photo, the whole name on the wrestler picker, the nickname keyboard in the creator, a taunt of its own for every wrestler, and Rumble Royale in place of the two out of three falls: a new man every 60 seconds, over the top rope to eliminate; No DQ: the steel chair and the kendo stick sit in the hand and swing with the arm, and the carry pose holds them over the shoulder; Jabroni Hawk is on the owner's button layout, with the new Tailslide, Invert and Bluntslide tricks; the giant blue and grey walls are gone — the sky and skyline were past the DS vertex limit and folded into the park, so the park now has a blue sky, a tree line and grass; a real park floor with grout and stains, a powerslide, a revert, a coping grind; the vert ramps now give about 0.6 m of air over the coping on a plain run-up and about 1.6 m when you pump, with no mid-air turn and no snap back to the middle; the women's figure; LAST DAYDREAM is a top-down RPG; Viper, the Viper Bros hero and the photo faces; Triple T's Carved Quest; submissions and the lockup counter; chairs and a kendo stick in No DQ; the race drives like Get Away Drivers)
- `roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds` 563,580 B `4d02bd4a` (Tony Soprano is on the owner's button layout, with the new Tailslide, Invert and Bluntslide tricks; a vert air now comes back down the wall and rolls out without the bounce at the bottom; a drop-in no longer fires the board back up the ramp; the TRICKS screen is seven pages in the classic order — basic, flips, grabs, grinds, lip, flatland/wall, specials — with the RG DS Plus shoulder note. Earlier in the day it gained the Tony-only start with gabagool unlocks, a working career save, the coping grind and a pump that earns about 2.4 m more height)
- `roms/NDS/Somari Maker.nds` (raised whole-word touch buttons, a HELP card, full-word tabs with page arrows, the door and its wall go together, Sonic x Mario art)
- `roms/N64/Get Away Drivers.z64` (OPTIONS has SCENE SIZE: LOW 106x80, MIDDLE 160x120, HIGH 320x240, remembered in the save)
- `roms/N64/Convenience Store 64.z64` (cars crash into people and each other with sparks, glass and smoke; people have personalities)
Put the files in `roms/NDS` and `roms/N64` and open them with DraStic and the N64 core. `README.txt` inside the zip says the same. The ICW ROM was built with BlocksDS and run in a DS emulator here: it boots to the card, Joe's floor opens Jabroni Hawk, and the park shows sky and trees where the slabs were. The two DS skating ROMs were measured in the same emulator; the N64 ROMs were checked as files. None was played on the handheld.
Not in this zip: the N64 Tony Soprano ROM and the SNES Hounds ROM did not change today, so they are not rebuilt.

# ROMs (9 December 2026)
`Notareal_ROMs_updated_2026-12-09.zip` holds the five ROMs changed in the latest work:
- `roms/N64/Get Away Drivers.z64` (scene size is now a choice: LOW 106x80, MIDDLE 160x120 default, HIGH 320x240)
- `roms/NDS/Somari Maker.nds` (whole-word, raised touch buttons; full-word tabs with page arrows; a HELP card and a status bar that names the tool)
- `roms/N64/Convenience Store 64.z64` (car crashes, pedestrian personalities)
- `roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds` (career save; ollie onto the coping and grind it instead of being knocked back off the lip)
- `roms/NDS/ICW Indie Promotion.nds` (the Last Dream cabinet is LAST DAYDREAM now, a top-down forest RPG with the battles in it; in Jabroni Hawk you can ollie onto the coping and grind it instead of being knocked back off it, and a vert air now comes back down the same wall, and it has no blue or grey walls now; the women have a woman's figure: chest, smaller waist, wider hips; Python is Viper; photo face wraps for Viper, Dr. Vane, Squid, Michelle and Rebecca; Cannolino's Quest is Triple T's Carved Quest; Viper Bros has the tracksuit hero; new submissions, lockup counter, and chairs and a kendo stick in No DQ)
`README.txt` inside says which core opens each one. The two DS ROMs were booted in a DS emulator here; the N64 one was not.

`Notareal_ROMs_2026-12-09.zip` (1.2 MB) holds the latest builds, already sorted for the handheld:
- `roms/NDS/Somari Maker.nds` (whole-word, raised touch buttons; full-word tabs with page arrows; a HELP card)
- `roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds` (ollie onto the coping and grind it)
- `roms/NDS/ICW Indie Promotion.nds` (LAST DAYDREAM is a top-down forest RPG with battles; in Jabroni Hawk you can ollie onto the coping and grind it; Jabroni Hawk's blue and grey walls are gone; female bodies have a chest, a smaller waist and wider hips)
- `roms/N64/Tony Soprano Pro Skater - Glorified Crew.z64`
`README.txt` inside the zip says which core opens each one. These were built and checked as files, and the two DS ones also booted in a DS emulator here; neither was run on hardware.

# Windows desktop build (v1.85)
The zip is split into parts because GitHub limits files to 100 MB.
Join them, then unzip:
- Windows (cmd): `copy /b NotarealStudio_Desktop_Windows.zip.part0+NotarealStudio_Desktop_Windows.zip.part1+NotarealStudio_Desktop_Windows.zip.part2 NotarealStudio_Desktop_Windows.zip`
- Mac/Linux: `cat NotarealStudio_Desktop_Windows.zip.part* > NotarealStudio_Desktop_Windows.zip`
