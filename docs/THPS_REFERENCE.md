# How Tony Hawk's Pro Skater works: camera and ramp physics

Research note, 12 December 2026. Sources are other people's decompilations, developer interviews and the
game manuals. Every claim below is marked **fact** (a source says it) or **guess** (my reading of the
source). Nothing here is from a Neversoft design document: none is public.

Why this note exists: the owner still has ramp problems in Tony Soprano DS. The sections at the end put the
THPS rules next to what our engine does, so the next fix can copy a rule instead of inventing one.

## 1. Sources

| Source | What it is |
|---|---|
| [THPS1 N64 recompilation, `docs/internals/mechanics.md`](https://github.com/THPS64Recomp/THPS1-64Recomp/blob/main/docs/internals/mechanics.md) | Addresses and values read out of the retail N64 code: gravity, gravity on ramps, the 30 Hz step, spin scoring. The strongest source for physics. |
| [THPS2 PS1 demo decompilation, `src/CAMERA.cpp`](https://github.com/emoluvjd2/thps2-demo-decomp/blob/main/src/CAMERA.cpp) | The camera module in source form: follow target, slerp rates, distance, big-air branch, camera presets. |
| [THPSource2 `re/evidence/functions/camera-rigs.md`](https://github.com/afcurtis/THPSource2/blob/main/re/evidence/functions/camera-rigs.md) | THPS2 PC decompilation notes for the follow camera. |
| [THPS1 Warehouse mesh study](https://github.com/pythoninthegrass/megabonk_mods/blob/main/docs/thps-warehouse-pieces.md) | The real ramp geometry of level 1, measured face by face. |
| [thpSkate3 notes](https://github.com/andrewnakas/thpSkate3) | Author of a THPS ⇄ Skate 3 converter, writing down the rules he had to reproduce. |
| THPS1 PS1 FAQ (GameFAQs) | Player-side behaviour of vert airs, controls, camera. |
| [Sk8land DS manual](https://ia800802.us.archive.org/3/items/NintendoDSManuals/TonyHawksAmericanSk8landusa.pdf) | The DS game's own controls: crouch, ollie at the top of a ramp, double-tap 180, R to level out. |

The DS game (*Tony Hawk's American Sk8land*, Vicarious Visions 2005) is **not** a port of the console games:
the 3D engine and all skater physics were written from scratch in about 7 months
([Nintendo World Report interview](https://www.nintendoworldreport.com/interview/2270/tony-hawks-american-sk8land)).
No numbers from it are published, and nobody has decompiled it. So the console numbers below are a design
reference, not the DS game's own numbers.

## 2. The camera

**Fact.** The camera trails the skater and steers to the skater's **travel direction**, not to the way the
board is facing. THPS2 PC: "the direction it looks along is the target's **travel** when that is fast and the
target is on the ground … else the old direction; the direction is smoothed"
([camera-rigs.md](https://github.com/afcurtis/THPSource2/blob/main/re/evidence/functions/camera-rigs.md)).

**Fact.** The turn of the view is a slow smooth, not a snap: a per-frame slerp of `0x137` of 4096 (about
7.6 % a frame at 30 Hz), slowed to `0x97` (about 3.7 % a frame) "when the skater hasn't moved, is under
~4 mph, or is in the air beyond frame 0x12", and `0xde` in the big-air branch
([CAMERA.cpp](https://github.com/emoluvjd2/thps2-demo-decomp/blob/main/src/CAMERA.cpp)).
IGN's 1999 review of THPS1 says the same thing in plain words: "Occasionally, when pulling off full 180
turns, the camera is slow" ([IGN](https://www.ign.com/articles/1999/10/20/tony-hawks-pro-skater-10)).

**Fact.** A skater who turns on the spot does not spin the view. When the position has not changed, or the
speed is under 4 mph, the code holds a stored "stopped" orientation with a slow slerp, and there is a
`turn_delay_timer` and a direction check before the camera takes a new heading (same `CAMERA.cpp`).

**Fact.** The camera is low and behind the board. Default preset `{YOffset -140, Pitch 118/4096, Dist 386}`;
that is about 3.9 m behind, pitched about 10° down, mounted about 1.4 m below the skater's root
(`CAMERA.cpp`, plus the THPS1 "Select: Camera" setting). Guess: 1 unit = 1 cm.

**Fact.** The distance grows with speed: `speed_lag_dist = (CamDist + mph*4 + prev) >> 1`, i.e. a running
average, and the distance is rebuilt from it every frame (`CAMERA.cpp`). THPS2 PC does the same: the camera
"keeps a running average of the target's speed" and "derives the distance" from it (`camera-rigs.md`).

**Fact.** A big air has its own branch: it **lifts** the camera by an amount that grows with the speed you
left the ramp with and with the square of the air time, and **pulls it back**, and the view then slerps
faster (`0xde`) (`CAMERA.cpp`). A skater in the air also gets a fixed extra downward tilt of 200/4096 ≈ 17.6°
so the board stays in frame (`CAMERA.cpp`).

**Fact.** The GBA port has no follow camera at all: it is a fixed isometric view
([Eurogamer](https://www.eurogamer.net/r-thps2-gba)). Sk8land on the DS is behind the back, not adjustable,
and can only be rotated while stopped ([Wikipedia](https://en.wikipedia.org/wiki/Tony_Hawk%27s_American_Sk8land)).

**What this means for us:** a 180 on a ramp should swing the view slowly, and the view should follow where the
skater *goes*, never the way the board happens to point during a spin. A skater who stands still must not
spin the view.

## 3. Ramps and the vert air

**Fact.** The console transition is **not** a math curve. It is a strip of flat faces (5 to 6 per transition,
at about 31°, 34°, 54°, 77° and 85° to the flat) with a collision flag on each face, and the quarter pipes are
flagged `VERT`
([Warehouse mesh study](https://github.com/pythoninthegrass/megabonk_mods/blob/main/docs/thps-warehouse-pieces.md),
[thpsgoat collision docs](https://www.thpsgoat.com/mods/docs/nxt-collision.php)). Our engine uses a true
quarter circle instead (`surf()` in `skate3d.c`), which is the same shape with no facets. That difference is
not a problem.

**Fact.** Speed up and down a ramp is gravity **projected onto the ramp face**, and it is a *different,
smaller* gravity than the one in the air: ground in-plane gravity **6500**, air gravity **13000**, at a fixed
30 Hz step ([mechanics.md](https://github.com/THPS64Recomp/THPS1-64Recomp/blob/main/docs/internals/mechanics.md)).
So the engine does not push an abstract "speed" number on ramps: it accelerates a velocity along the slope you
are standing on, and the height you climb costs exactly the speed you had.

**Fact.** The rule that keeps a vert air on its ramp: "off any ramp of 49 degrees or more the speed that would
carry you out over the coping goes **straight up** instead, so you come back down into the ramp (THPS's
quarter pipes top out at 50-56 degrees)" ([thpSkate3](https://github.com/andrewnakas/thpSkate3)). Leaving a
`VERT` face also puts the skater into a separate vert-air state
([thpsgoat](https://www.thpsgoat.com/mods/docs/nxt-collision.php)).

**Fact.** A vert air forces a 180: "When you go off of a vertical surface … the game will **force you to turn
at least 180**. So when you're going off vert, the first 180 doesn't count — only the second"
([THPS1 FAQ](https://gamefaqs.gamespot.com/ps/199060-tony-hawks-pro-skater/faqs/5073)). The code agrees: "A
lone half spin from state 2 does not count" as a scored spin
([mechanics.md](https://github.com/THPS64Recomp/THPS1-64Recomp/blob/main/docs/internals/mechanics.md)).
In THPS2, "when you normally get air on a HP, your character **turns around 180 before landing**. This sets you
up to continue on skating as you were before getting air"
([planettonyhawk FAQ](https://planettonyhawk.gamespy.com/View71ad.html?id=25&view=thps_faqs_guides.Detail)).

**Fact.** The air itself is a stat, not a constant: the *Air* stat "is the height you can achieve when you
launch off a 90° ramp or half pipe … does not affect normal ollies", and *Hangtime* "only affects jumps off a
90° ramp or half pipe" ([Game Rant](https://gamerant.com/tony-hawks-pro-skater-3-4-thps-34-all-stats-explained-best-stat-to-level-first)).
THPS1 sets the air gravity from a script every frame (`mAirGravity`), so the air is tuned per skater
([mechanics.md](https://github.com/THPS64Recomp/THPS1-64Recomp/blob/main/docs/internals/mechanics.md)).

**Fact.** A vert air is 2.6° short of a full turn from where you launched, so the game counts whole half turns
from an accumulated rotation of 1501/4096 of a turn (about 132°) up
([mechanics.md](https://github.com/THPS64Recomp/THPS1-64Recomp/blob/main/docs/internals/mechanics.md)).

## 4. Controls and the way the skater moves

**Fact.** The skater moves forward by itself. THPS2 has an "AUTO Kick — On for automatic acceleration … Select
Off for manual acceleration" option
([THPS2 manual](https://archive.org/stream/tony-hawk-s-pro-skater-2-2000-activision/Tony_Hawk-s_Pro_Skater_2_-_2000_-_Activision_djvu.txt)).
Sk8land: "You always move forward without having to press any button" is how the GBA manual puts the same
family of games ([GBA manual](http://www.world-of-nintendo.com/manuals/game_boy_advance/tony_hawks_pro_skater_2.shtml)).

**Fact.** Crouch is speed and jump in one button, and letting go at the top of the ramp is the big-air input:
"Hold the C Down Button to crouch and **go faster**. **Release the C Down Button at the top of ramps for big
air**" ([THPS1 N64 manual](https://dn790007.ca.archive.org/0/items/Nintendo64Manuals_201812/Tony%20Hawk%27s%20Pro%20Skater%20%28USA%29%20%28Rev%20A%29.pdf)).
"The longer you crouch, the higher you will ollie." Sk8land: "An ollie can also be performed **at the top of a
ramp to increase height and/or distance**"
([Sk8land manual](https://ia800802.us.archive.org/3/items/NintendoDSManuals/TonyHawksAmericanSk8landusa.pdf)).

**Fact.** The skater travels the way the skater faces, and steering rotates the facing: "You will automatically
move **in the direction you're facing** … To **rotate the direction you face** while on the ground, hold Left or
Right" ([GBA manual](http://www.world-of-nintendo.com/manuals/game_boy_advance/tony_hawks_pro_skater_2.shtml)).
The pad is skater-relative, not screen-relative: "your skater will turn to his or her left or right, **not
yours**". Guess: because of that, a turn is an arc and there is no sideways slide.

**Fact.** Up and down in the air change the skater's attitude, and that has a real effect: "Hold **up or down in
the air to rotate the skater's model and change their collision detection**. Use this to land flat, maintain
better speed, and prevent bouncing." "Hold up before launching off a quarter pipe to transition over it."
([THPS1 speedrun mechanics guide](https://www.speedrun.com/thps1/guides/1wg8v)).

**Fact.** Sk8land's own air controls: the D-pad spins, **R levels out**, and a **double-tap of left or right is a
quick 180** ([GameFAQs Sk8land FAQ](https://gamefaqs.gamespot.com/ds/928406-tony-hawks-american-sk8land/faqs/40716),
[manual](https://ia800802.us.archive.org/3/items/NintendoDSManuals/TonyHawksAmericanSk8landusa.pdf)).

**Fact.** Landing is judged on the board against the travel line: a sideways bail above 30 units a frame when
more than 66.4° off the line, ±26.4° in mid-flip
([mechanics.md](https://github.com/THPS64Recomp/THPS1-64Recomp/blob/main/docs/internals/mechanics.md)).
THPS1 has no perfect or sloppy landing; the combo multiplier is what pays
([mechanics.md](https://github.com/THPS64Recomp/THPS1-64Recomp/blob/main/docs/internals/mechanics.md)).

## 5. Numbers from THPS1 (N64), from `mechanics.md`

| Quantity | Value | Note |
|---|---|---|
| Step | 1/30 s fixed | 60 Hz ticks counted as +2 |
| Air gravity | 13000 | reset every frame, script-set |
| Ramp (in-plane) gravity | 6500 | projected on the face |
| Rail gravity | 13000 | |
| Ollie impulse | 2500 (confidence L) | |
| Push target / "too fast" / hard cap | `(s+27-10)*45/28` / `(s+49-10)*45/28` / `(s+50)*45/28` | s = speed stat |
| Spin rate | not published | the *Spin* stat sets it |
| Bail | >66.4° off the travel line at >30 units/frame | ±26.4° mid-flip |

## 6. What our engine does now, and the gap

Read in `ds/engine/skate3d/source/skate3d.c` after the build of 12 December (`789d4e61`).

| Rule | THPS | Tony Soprano DS now | Gap |
|---|---|---|---|
| Ramp surface | 5 faceted faces with a `VERT` flag | true quarter circle in `surf()` | none, ours is smoother |
| Speed on a ramp | gravity *projected on the face*, 6500 vs 13000 in the air | hand-tuned `spd += (0.0012 + 0.0034 * slope)` on the transition | **ours is a fudge**: it does not use the slope direction of travel, and the 1:2 ratio with the air gravity is not kept |
| Air off the lip | outward speed is turned **straight up** at 49° or more | `vy = 0.050 + 0.50 * spd` and `vz_air` keeps a little outward drift, then a clamp pulls the board back | **missing the rule**: the board should lose its outward speed at the lip, not keep a fraction of it |
| Height of the air | from the speed you arrive with, plus the Air stat | fixed formula, same for every skater | no Air/hang-time stat on the ramp |
| Turn on a vert air | forced 180, not scored | forced 180 (`land()`), not scored (the turn is added after the spin count) | same |
| Crouch at the top of the ramp | extra height ("release at the top of ramps for big air") | crouch on the ramp only adds speed (`+0.0125` a frame going up) | **missing**: letting go of B at the lip should add height |
| Go over the coping on purpose | hold UP as you launch | not possible, every launch comes back | missing, but minor |
| Camera follows | travel direction, slow slerp, holds when slow or in the air | `camyaw += (yaw - camyaw) * 0.06` on the ground only | close; ours follows the *board heading*, THPS follows the *travel line* |
| Camera distance | base + 4 units per mph, smoothed | fixed 4.8 or 5.5 m by level size | missing |
| Camera in a big air | lifts and pulls back, extra 17.6° down tilt | `cy = sy*0.6 + height`, look at `sy*0.7 + 1 m` | partly there; no pull-back with height |
| Air attitude control | UP/DOWN changes the model and the landing | no attitude control; R is the revert | missing: this is the "land flat" control |
| Air 180 | double-tap left or right (Sk8land) | shoulders spin only | missing |
| Landing tolerance | 66.4° off the line, ±26.4° mid-flip | `err > 70 + 6*stat` and `sp > 72 + 3*stat` on the board angles and the spin | close enough, ours is looser |

## 7. The four rules worth copying next

1. **Turn the outward speed straight up at the lip.** At 49° or more the run-up speed becomes vertical speed,
   and the board keeps no outward speed. That single rule is why a THPS quarter pipe can never throw you across
   the level, and it replaces our `vz_air` drift plus clamp.
2. **Drive the ramp with projected gravity, not a speed fudge.** Take the slope under the board, project the
   gravity onto it, and integrate. Then a slow roll up a ramp loses speed on its own and comes back down the
   same line, which is what the "too slow on the ramp" case should look like.
3. **Let go of B at the lip for extra height.** THPS and Sk8land both make the ollie-at-the-top the big-air
   input. We have the button; we do not use it at the lip.
4. **Give the camera the air branch.** Follow the travel line, hold when slow, lift and pull back in a big air,
   and add a downward tilt so the board stays in frame. Our current `camyaw` already holds in the air, which is
   right; the distance and the tilt are the missing parts.

## 8. Measured on the DS itself (Proving Ground), 12 December 2026

Everything above is console THPS or a manual. This section is different: these numbers were **read out of a real DSM
Tony Hawk game that was actually played** in the headless emulator. The game is *Tony Hawk's Proving Ground* (DS,
2007, code `YT9E`), the same Vicarious Visions engine as *American Sk8land*. The skater object was found through the pad
library and its trick-input ring. See `docs/research/sk8land/README.md` for the whole trace.

The skater object is at `0x02338618` and its state is plain 16.16 fixed point. A frame is about 1/60 s.

| Field | Meaning | Measured |
|---|---|---|
| `obj+0x09c` | world x, 16.16 | moved only when turning, constant while riding straight |
| `obj+0x0a0` | world z, 16.16 | steady 9953 (0.1519) a frame while riding |
| `obj+0x0a4` | height above the ground, 16.16 | 0 on the ground, 61191 (0.934) at the top of an ollie |

| Quantity | Value | How it was read |
|---|---|---|
| Top speed | **0.1519 units a frame** (9.1 units a second) | 24 frames of `obj+0x0a0` while holding the run key: 0.1519, 0.1519, ... |
| Acceleration to top speed | 0.103 to 0.152 in 5 frames, about 0.0018 a frame per frame | the same table, first six frames |
| Ollie impulse | **0.101 units a frame** (6.1 units a second) | first frame of the jump: `obj+0x0a4` rose by 6621/65536 |
| Gravity | **0.00578 units a frame per frame** (20.8 units a second squared) | the rise lost exactly 379/65536 every frame, for 21 frames |
| Ollie height | **0.934 units**, peak at 17.5 frames (0.29 s up) | `obj+0x0a4` reached 61191/65536 |
| Turn rate | **1.756 degrees a frame** (105 degrees a second), at a standstill as well as at speed | heading of travel while holding left at top speed: -0.88, -2.63, -4.38 ... a steady -1.756; from a stop, the same rate |
| Landing on the flat | **keeps all the speed**: 0.1519 before the jump, 0.1519 after the landing | travel step over ten frames either side of an ollie |
| Spin rate in the air, flat | **9.0 degrees a frame** | the game names the trick: it awards **180 degrees, score 75**, when LEFT is held for 22 frames of a 35-frame ollie but not at 21. That is 20 frames of air, so `180 / 20 = 9.0`. See the subsection below |
| Spin rate in the air, off a quarter pipe | **6.0 degrees a frame** | the game's own text reads 180 at air frame 30 and 360 at air frame 60 (`180 / 30` and `360 / 60`), and a 29-frame hold earns nothing while a 30-frame hold earns 180 |

Note the ratio that matters for the ramps: the ollie impulse is about two thirds of the top speed, and the gravity is
small, so an ollie hangs for about 0.6 s and rises about 0.9 m. Any launch much above 0.16 units a frame therefore
looks like a rocket next to a real ollie.

Our engine now uses these three: `CF.cap = 0.152`, `CF.pop = 0.087` (so a full-speed ollie leaves at the measured
0.101 once the engine's own `spd * 0.09` is added), `CF.grav = 0.0058`, and the ground turn is 1.76 degrees a frame
instead of 3.2.

### The ground turn: one rate, standing or rolling

The turn is read off the two 16.16 position words, so nothing but the skater can move the number. Rolling at top speed the
travel heading steps **-1.756** degrees a frame, steady over 20 frames, and RIGHT mirrors it. From a standstill the turn has
to be frozen first: hold LEFT at rest for N frames, release it, then press the run key and read the heading of the straight
run.

| LEFT held at rest | Heading reached | Rate from the run before |
|---|---|---|
| 30 frames | -59.15 degrees | - |
| 40 frames | -76.33 | -1.72 a frame |
| 50 frames | -93.85 | -1.75 a frame |
| 60 frames | -113.09 | not a turn: he is on the ramp, height 1.997 |
| 70 frames | -140.26 | not a turn: on the pipe, height 2.285 |

The rows 30 to 50 fit `heading = -6.3 - 1.752 * N`, so the still turn is **1.75 degrees a frame**, the same as the
rolling turn. The turn does not scale with speed, which is what our engine already does (`yaw -= dirx * 1.76f`).

### The quarter pipe, measured the same way

The SPINE TRANSFER lesson in Proving Ground puts the skater in front of two real quarter pipes, and Tony's own text
card for it reads "some ramps will send you straight up into the air ... and then come down right on the same ramp".
Holding the run key into one and sampling `obj+0xa4` every frame gave this:

| Frame of the flight | `obj+0xa4` | Change |
|---|---|---|
| 113 (last frame on the surface) | 217308 | +5548 (the ramp is still carrying him) |
| 114 (first frame in the air) | 220033 | **+2725 = 0.042 units a frame** |
| 115 | 222379 | +2346 |
| 116 to 121 | 224346 ... 228496 | each step 379 smaller |
| 121 (peak) | 228496 = **3.487 units** | - |
| 122 | 228189 | -307, then -686, -1065 ... |

Two facts fall out of that table.

1. **The lip adds no pop.** The board leaves at `0.042` units a frame, which is just the speed the surface was already
giving it on the frame before. A slower arrival on the same pipe left at `0.007`. A flat ollie leaves at `0.101` -
more than twice the faster lip. So a quarter pipe in the DS game is not a spring: the wall does the work.
2. **The height comes from the ramp, not the launch.** The peak was `3.62` units above the floor of a pipe about `3.4`
units tall, yet the air above the lip itself was only `0.17`. Gravity in the air was the same `379/65536` a frame per
frame as the ollie (an earlier flight over the deck decayed by `307`, probably while still on the curve).

### The spin, read off the scoreboard

The trick line is at the bottom of the top screen, about `y 168`-`190`. Left is the degrees, the middle is the score.
Ollie on the flat, hold LEFT for the whole air, land, and read it:

| Trial | LEFT held | Air frames | Award | Score |
|---|---|---|---|---|
| 1 to 3, tutorial flat | the whole air | 35, 35, 35 | **180 degrees** | **75** |
| tut 15, 17, 19 | 13 to 17 air frames | 34 | nothing | - |
| tut 21, twice | 19 air frames | 35, 35 | nothing | - |
| tut 22, three times | 20 air frames | 34 to 35 | **180 degrees** | **75** |

The award turns on between 21 and 22 frames of LEFT, and takeoff is 2 frames after the B release, so the model reaches
180 degrees in **20 frames of air**: `180 / 20 =` **9.0 degrees a frame**, with 8.6 and 9.5 one frame either side. Holding
LEFT for the whole 35-frame air still names it 180, so the game does not keep counting past the spin it awards.

Our engine's air spin was 7 degrees a frame, 22 per cent slow against this. The flat air is now
`9.0f + SV.st[4]` and the vert air uses `6.0f` (WP-7.142), so both match the measurements.

### The spin off the quarter pipe, same method: 6.0 degrees a frame

The trick line is in the same place in the SPINE TRANSFER lesson, so the pipe can be measured the same way. Two things
come first: the lesson cards must be cleared (four taps of A) or the pad is ignored, and riding up a pipe and back down
scores nothing - the air has to be made with B at the lip (pressed on frame 112 from the state, held 10 frames; peak 6.09
units against 3.39 for the ride up).

| LEFT held from takeoff | What the game shows | Score |
|---|---|---|
| 29 frames | 180 degrees at air frame 76 (the landing) | 0 |
| 30 frames | **180 degrees in the air, air frame 32** | 0 |
| 52 frames | **360 degrees ("FS 360")** | **50** |
| the whole air | 180 at air frame 32, then 360 at air frame 60 | 0 then 50 |

LEFT and RIGHT give the same frames. The label appears about 2 frames after the model passes the step, so the model turns
180 degrees in **30 frames of air** and 360 in **60**: `180 / 30 =` **6.0 degrees a frame**, and `360 / 60` gives the same.
The smallest hold that earns the 180 (30 frames, not 29) confirms it.

So the pipe spin is **two thirds of the flat rate**: 6.0 against 9.0 degrees a frame. Our engine already splits the two
(`vert ? 6 : 7`), and this says the vert value 6 is right while the flat value 7 is slow.

**What is not exact:** the text steps in 180 degrees and holds each label (the 180 label stayed 28 frames), so the rate
reads to about plus or minus 0.5 degrees a frame. The lesson keeps its total score at 0; the 50 is the trick's own points
line, the same place the flat ollie's 75 sits.

**Every rotation basis in memory was also read, to find the bone chain.** Main RAM holds 1,463 orthonormal 3x3 windows and
none of them turns faster than 2.90 degrees a frame - the two fastest are `obj+0x78` and `obj+0xb4`, the pose bases already
known, and 2.90 is the lean. The high region `0x027c0000`-`0x02800000` holds none at all, even with a scale-free test. So
the bone chain is not in memory as matrices: the 9 degree spin is built straight into the display list that DMA3 sends to
the geometry engine.

### The stair bank, measured the same way

The GRIND lesson in Proving Ground has a wide stepped bank. Riding into it at 45 degrees and sampling `obj+0xa4` and the
travel step every frame gave this:

| Frame | `obj+0xa4` | Change | Travel step |
|---|---|---|---|
| 276 to 283 (on the flat) | 0 | 0 | 0.1002 |
| 284 (first frame on the bank) | 1899 | +1899 | 0.1002 |
| 285 to 294 (climbing) | 4667 ... 29581 | **+2768 every frame = 0.0422** | 0.0891 |
| 295 to 305 (top of the bank) | 34028 ... 81554 | +4447, then 4973 falling by 49 a frame | 0.0769 down to 0.0556 |
| 306 to 315 | 86374 ... 131249 | +4820, then 5386 falling by 100 a frame | 0.0486 down to 0.0224 |
| 316 to 331 (top, then over) | 136158 ... **167595 = 2.557** | +4909, then 4223 falling by 306 a frame | 0.0092 |
| 332 to 339 (falling) | 167512 ... 158356 | -83, -390, -696, -1002 ... | 0.0092 |

Four facts fall out of that table.

1. **The bank is a straight 25 degree slope.** It lifts the skater `0.0422` units a frame while he travels `0.0891`, so
the slope is `0.474`, about 25 degrees. That is the same rise the quarter pipe lip gives (`0.0416`), so the game uses one
number for a ramp surface, not a curve.
2. **Climbing costs speed.** The travel step falls from `0.1002` on the flat to `0.0891` on the slope and to `0.0092` at
the top. Our engine keeps the speed on a ramp; the real game does not.
3. **The fall is `306/65536` a frame per frame, not 379.** The last eight frames of the drop lose `306` every frame,
while the flat ollie and the quarter pipe both lost `379`. Two different numbers for gravity in one game, so the engine
should keep `0.0058` and not treat either as exact.
4. **The peak is 2.557 units**, reached 36 frames after the bank starts lifting him, and the bank itself is about that
tall. The air above the top is small, the same shape as the quarter pipe: the ramp does the work, not the launch.

Our engine's ramp launch is now `vy = lastrise`, capped at the measured `0.042`, instead of a pop plus `2.6x` the rise
capped at `0.3`. At our gravity that is about `0.17` units of air above a lip against the ollie's `0.9`, and the rest of
a ramp's height is the ramp itself, exactly as in the reference. A level's own wedge kicker still uses its authored
`XWedge.lv` value, which was not measured.

## 9. What this note does not know

- No THPS numbers for the DS game (American Sk8land). It is a separate engine.
- No published turn rate, spin rate, crouch-time-to-height curve, or pump gain for any version. The DS turn rate and
  ollie above are measured from a running game, not published; the spin rate is still unknown.
- No measured **kicker** (a wedge with a lip at an angle) from the DS game: the quarter pipe was measured, and the wedge
  kickers in our levels still use their authored launch values.
- The THPS1 decomp authors mark the unit scale (1 unit ≈ 1 cm) and the ollie impulse as guesses.
- Nothing official from Neversoft: no design document, no GDC talk with the camera or ramp maths.

## 10. Spin, landing and scoring, copied into both DS skaters (13 December 2026)

The owner: "the same kind of ramp skating and street skating combos with these spins that are possible on the Tony Hawk
game." These are the rules that were traced in the decompilations and are now in `ds/icw_source/house.c` (Jabroni Hawk)
and `ds/engine/skate3d/source/skate3d.c` (Tony Soprano DS).

| Rule | Reference | Where it came from |
|---|---|---|
| The spin builds while the stick or shoulder is held | terminal **160 angle units a frame = 14.06°/frame at 30 Hz**, reached in about 16 frames on the stick and 2 on the shoulder "spin faster" keys | THPS2 PSX `CBruce::HandleSpin` (lean cap `0xA0000`, `TurnAngle = mLeanAngle >> 12`); THPS1 `thps1-tricks.md` |
| A spin never bails | only a **flip** more than **26.4°** off round puts you down, and a sideways board over **66.4°** off the travel line above **30 units/frame** | `HandleBailOnLanding` (`0xED4` of 4096), `HandleBailPerpendicular`; THPS1 mechanics page |
| A short spin is paid, not punished | half turns are banked from 180° up; **132° past the last half still pays as a half** | `Get180s`, `mTallyAngles` |
| Spin points are a multiplier | **1×, 1.5×, 2×, 3×, 5×, 9×** for 0, 180, 360, 540, 720, 900; 1080 = 11×, 1260 = 13× | `Spin_Mult_Values[6] = {0,1,2,4,8,16}`, `(mult+2)/2` |
| The scoreboard names the pair | `sprintf("%d %s", spins * 180, trick)` → **FS 360 KICKFLIP**, **FS 540 INDY** (LEFT = FS, RIGHT = BS as read in Proving Ground; the engine now prints FS/BS too, WP-7.142), chained with ` + ` | `CPanelData` / `PANEL.cpp` |
| A combo is a queue, one multiplier per trick | up to 19 tricks, each +1×, repeats worth 100/75/50/25 %; perfect landing 1.5×, sloppy 0.75× | `PANEL.cpp`, `TotalTrickScore` |
| Up a ramp costs speed, down gives it back | in-plane gravity **6500** (against 13000 in the air), projected on the face: uphill decelerates, downhill accelerates; the vert lip turns the outward speed **straight up** at 49° or more | `DoOnGroundPhysics`, `CVectorRotateToPlane`; thpSkate3 49° note |

**What the owner asked for that is not the reference:** "I don't want my momentum to stay the same or slow down when I go
up the ramps." The reference does shed speed on the climb. Both DS skaters now keep the run-up on the way up, add speed
coming down, and let the pump build it, so a wall-to-wall line keeps earning bigger airs. The launch height stays bounded
(0.19) so the air still comes back down on the ramp.

**Why the spin is faster here than the reference:** the reference's 14°/frame runs at 30 Hz and a vert air lasts about
2 s, which is enough for a 900. Our airs are about one second, so the spin starts at the measured rate and builds to
**20°/frame** while held. That is what puts 540, 720 and 900 inside an air the DS park can give.
