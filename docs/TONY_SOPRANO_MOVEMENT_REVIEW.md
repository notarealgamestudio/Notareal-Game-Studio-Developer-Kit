# Tony Soprano Pro Skater: movement and gameplay against THPS and the Tony Hawk DS ROMs

Research note, 19 December 2026. No engine code or ROM was changed by this note.

**Status, 20 December 2026 (WP-7.160):** the owner asked to skip suggestions 1 and 2 (items 2.1 touch specials, 2.2
coach cards) and execute the rest. Items 2.3 to 2.14 are implemented. Items 2.3-2.13 are in the DS engine, kit and
editor and were checked in headless DeSmuME (debug build) and the host tests. Item 2.14 was ported to the N64 source
and passes the PC rule harness (`test_skate_thps.js`), but there is no libdragon toolchain here, so the N64 engine
binary and template ROM were not rebuilt; the N64 ROM in the pack keeps the older engine binary with the new data block.
See `ds/docs/TONY_SOPRANO_SKATER_FIXES.md` (WP-7.160) and `docs/SESSION_LOG.md`.

## Sources

- `docs/THPS_REFERENCE.md`: THPS1 N64 recompilation notes (`mechanics.md`), THPS2 PS1 `CAMERA.cpp`, THPS2 PC
  camera notes, THPS2 DC and THPS1 N64 manuals, the THPS1 speedrun guide, Proving Ground DS measurements.
- `docs/research/DS_BODY_AND_LANDING_DATA.md`, `docs/research/sk8land/README.md`, `MOVES_AND_RIG.md`: Tony Hawk's
  Proving Ground (DS, `YT9E`) measured in headless DeSmuME; American Sk8land (`AH9E`) state names and camera labels.
- Proving Ground DS guide (Cheater_Hater, GameFAQs 52441, 2007): Revert, Spine Transfer, touch specials and Focus.
- THPS2 DC manual and the GBA THPS2 guide (GameFAQs 12035): crouch charge, Switch stat, manual speed.
- Our code read on 19 December 2026: `ds/engine/skate3d/source/skate3d.c` (DS), `ds/kit/nrkit.js` `buildDSSkate`,
  `ds/kit/nrarcade.js` `NRSkate`, `ds/kit/nrarcade.js` `Sk3`, `ds/editor/editor_templates.js` (skate panel),
  `ds/engine/skate64/source/skate64.c` (N64, spot check only).

Facts about the references come from those sources. Statements about our engine were read in the code; line
numbers move, so the function or variable name is the reliable pointer.

## 1. What already matches the reference (do not redo)

| Rule | Reference | Tony Soprano DS now |
|---|---|---|
| Top speed | 0.1519 units a frame (Proving Ground, measured) | `CF.cap = 0.152` |
| Ollie impulse and gravity | 0.101 up, 0.00578 down, 34 frames of air (measured) | `CF.pop 0.087 + spd*0.09 = 0.101`, `CF.grav 0.0058`, about 35 frames |
| Ground turn | 1.756 degrees a frame, standing still or rolling (measured) | `yaw -= dirx * 1.76f` |
| Air spin | 9.0 degrees a frame flat, 6.0 off a quarter pipe (measured) | base `9 + SPIN` flat, `6` vert; builds `+0.5` to 20 on purpose (see section 3) |
| Spin never bails; 132 degrees past a half still pays | THPS1 `Get180s`, `mTallyAngles` | `land()`: `half = (fabsf(spin) + 132) / 180` |
| Spin multiplier and name | 1.5x, 2x, 3x, 5x, 9x; "FS 360 KICKFLIP" | same table, `spin_name()`, FS/BS, live callout |
| Four landing clips | `LAND`, `HIGH_LANDING`, `LANDMANUAL`, `CROUCHEDLAND` | `land()` picks the same four (40 air frames = high) |
| Three balance meters | Sk8land cheat items Manual, Rail and Lip Balance | `mbal`, `gbal`, `lbal` with separate stats |
| Landing tolerance | 66.4 degrees sideways at speed, 26.4 off a flip (THPS1) | `err > 70 + SVST[2]*6` on the board angles (looser, section 3) |
| Revert | R while landing in a quarter pipe or transfer (Proving Ground DS guide) | R within 22 frames of a vert landing (`rev_t`) |
| Combo rules | delayed bank, repeats 100/75/50/25 %, perfect/sloppy landing | `bank_t`, `rep_h`, `PERFECT LANDING` / `SLOPPY LANDING` |
| Special meter | fills from points, drains idle, empties on a bail, full boosts speed | `special`, `sp_drain`, `bail()`, +12 % top speed |
| Time up | run ends after the combo in progress lands | `overtime` loop in `skate_game()` |
| Crouch tuck | crouch goes faster | `+0.004` a frame to 1.15 x cap |
| Move book | Proving Ground: 107 tricks in 8 types | same counts (grab 29, flip 16, grind 15, manual 2, misc 24, lip 8, flatland 10, touch 3) |
| Camera per state | Sk8land ov11 camera labels per state; one row per state | `CAM_DIST/HGT/LAG/AIM[5]` |

## 2. Gaps and improvements, in the order worth doing

### 2.1 Touch specials are free points (gameplay bug, fix first)

- **Reference:** the Proving Ground DS touch screen is "shortcuts to up to 3 specials for manuals, grinds, and tricks"
  plus the Focus button; they are specials and belong to the special meter. The owner's plan step 3 says the tap
  icon appears "when the meter is full".
- **Now:** in `skate_game()`, a touch anywhere outside TRICKS and LEVEL SELECT calls `trick_nth(TT_TOUCH, py > 128
  ? 0 : py >= 64 ? 1 : 2)`, adds the trick and starts a 30-frame `touch_cd`. There is no `special >= 100` test and
  the meter is not spent. A player can tap the lower screen every half second for points without skating.
- **Change:** require `special >= 100`, spend it like the other specials, and draw a touch-special button or icon
  only while the meter is full. That also completes plan step 3 (tap icon). Optional next step: Focus, a short slow
  of the balance drift (e.g. 1.5 s at half drift) on a second icon. Update the move page line `TOUCH` to match.
- **Check:** a test build with `special = 0`: tapping adds no trick and no points. With `special = 100`: one tap adds
  the special and empties the meter.

### 2.2 Seven combo coach cards are loaded and never shown

- **Reference:** Proving Ground opens with lessons; the editor's own text says "The DS bottom screen shows all seven,
  highlights the one that fits what you are doing".
- **Now:** `COACH[7]` and `COACH_GLYPH[7]` exist, `load_coach()` reads SKCH, and nothing else in `skate3d.c` reads
  them. The DS bottom screen draws the map, score, balance and the two touch buttons. The PC engine `Sk3` draws its
  coach panel; the DS ROM does not.
- **Change:** either draw the active card (glyph, name, hint) on the bottom screen (for example one line under the
  touch buttons, or a strip over the map), or add a LESSONS page to the TRICKS screen and show the three new-player
  cards (crouch and ollie, flip, grind). Until then the editor sentence is untrue for the DS ROM.
- **Check:** screenshot of the bottom screen while rolling, in the air and in a manual.

### 2.3 "UP PUSH, ROLL FASTER" is printed, but UP does nothing for speed

- **Reference:** THPS2 manual and the measured Proving Ground run use UP to push and ride; American Sk8land rolls
  forward by itself.
- **Now:** the skater accelerates by itself (`spd += 0.0085f` a frame on a level ground whenever DOWN is not held)
  and DOWN brakes. Holding UP only feeds the manual tap chain and the no-comply. The DS move page prints
  `UP PUSH, ROLL FASTER` and the editor's PC hint says "Up pushes".
- **Change:** choose one. (a) Make holding UP add a push stroke up to the cap (`+0.006` a frame, or a faster
  `push_t` stroke), which also makes the printed line true. Or (b) change the move list and hint to
  `ROLLS FORWARD BY ITSELF. DOWN BRAKES`. Either way keep DOWN as brake.

### 2.4 Crouch time does not change ollie height (missing reference rule)

- **Reference:** THPS2 DC manual: "Hold down (A) to crouch, release it to jump. The longer you crouch, the higher
  you will ollie." THPS1 N64 manual: release at the top of ramps for big air. Sk8land manual: an ollie at the top of
  a ramp adds height and distance.
- **Now:** `crouch` is a bool (`kh & K_OLLIE`) and the release pops with a fixed
  `vy = CF.pop + SVST[1]*0.004 + spd*0.09`. No press duration is stored. The flat flip jump uses
  `CF.pop + spd*0.09` (no OLLIE stat), and the manual ollie uses the same first formula.
- **Change:** add `crouch_t` (frames B is held on the ground, cap about 30 = 0.5 s); on release add a charge term,
  e.g. `vy += 0.020f * crouch_t / 30`. Use it for the ollie, the manual ollie and the flat flip, and keep the vert
  lip release bonus. Update the move page to `B: HOLD TO CROUCH, RELEASE TO OLLIE (LONGER = HIGHER)`.
- **Check:** `-DSK_DBG -DSK_QUICK` build: jump after 2 frames of B and after 30 frames, compare the apex in
  `dbg_v[2]`. Today both are the same.

### 2.5 No air attitude or "level out" control

- **Reference:** THPS1: "Hold up or down in the air to rotate the skater's model and change their collision
  detection. Use this to land flat, maintain better speed, and prevent bouncing." Sk8land: R levels out.
- **Now:** in the air UP and DOWN only work with B (body flip) or with Y/A as trick picks. R does nothing in the
  air (`rev_t` is only tested on the ground). The board angle comes from flips (`bt[]`) and the grab pose; the
  landing bails on the sum of board rotation error above `70 + 6*AIR`. No input can clean up a late flip.
- **Change:** add an attitude value from UP/DOWN held in the air with no trick button held: it pitches the board
  and the shoulders and subtracts a few degrees a frame from the flip error toward round (so UP levels out, DOWN
  steepens). Let R in the air level the board quickly once per air (about 30 degrees a frame, no points), the same
  way the reference uses level out. LEFT and RIGHT stay the spin. Show the tilt on the board (`board_pitch_extra`).
- **Check:** start a flip late enough to be about 60 degrees off at touchdown; holding UP should give a clean
  landing, no input should bail.

### 2.6 Double-tap LEFT/RIGHT quick 180 in the air (Sk8land)

- **Reference:** Sk8land: a double-tap of left or right is a quick 180 (a vert air already forces an unscored 180).
- **Now:** LEFT and RIGHT only spin at 9 (flat) or 6 (vert) degrees a frame, building to 20, and a full 180 takes
  20 frames flat and 30 frames vert. There is no tap detection on LEFT or RIGHT.
- **Change:** remember the frame and direction of the last LEFT/RIGHT press; a second press of the same direction
  inside about 12 frames turns the board 180 over about 6 frames. The forced-180 rule is already in `land()`; decide
  whether this tap 180 pays or not and state it on the move page.
- **Check:** `-DSK_DBG`: two quick LEFT taps change `dbg_v[8]` (yaw) by 180 in about 6 frames.

### 2.7 The lip release only adds height on quarter pipes

- **Reference:** THPS and Sk8land: release crouch or ollie at the top of any ramp for extra height.
- **Now:** the quarter-pipe lip launch adds `(ku & K_OLLIE) ? CF.pop*0.55 : 0`, but the generic ramp launch
  (`lastrise`) and the level wedge launch (`XWedge.lv`) do not.
- **Change:** add the same release term to the generic ramp and wedge launch, keeping the 0.19 cap so the board
  still comes back down on the ramp.

### 2.8 Camera: four rules from WP-7.94 are still open

- **Reference:** THPS2 follows the travel line; slerp about 7.6 % a frame at 30 Hz (about 3.8 % at 60 Hz), about
  3.7 % at 30 Hz (about 1.9 % at 60 Hz) when slow, stopped or in the air; distance grows with a running average of
  speed; a big air lifts, pulls back and tilts down about 17.6 degrees; turning on the spot does not swing the view.
- **Now:** `skate_draw()` has one row per state, `camyaw += d * CAM_LAG[cst]` only when `!air`; the LAG values of
  the vert-air and small-air rows are never used while airborne. On the ground the view turns at 6 % a frame at
  60 Hz (about twice the reference), 10 % on a grind and 3 % in a bail. The view turns while standing still. The
  distance is fixed per state, with no speed term and no big-air lift or pull-back. The aim is 1.0 to 1.3 m above
  the skater and does not tilt down in the air.
- **Change (all inside `skate_draw()`):** (a) do not turn the ground camera when `spd < 0.02`; (b) keep a smoothed
  speed and stretch `cdist` a little with it; (c) in the air use a slow lag (the table already has 0.02 and 0.045)
  instead of holding, and add a downward tilt to the aim that grows with the vert air height; (d) above a vert-air
  height threshold add lift and pull-back. Keep the wall, planter and mall-balcony clamps.
- **Check:** in headless DeSmuME read `camyaw` and the camera distance at rest, at top speed, in a vert air and in
  a big air.

### 2.9 Spine and hip transfer are only names

- **Reference:** Proving Ground DS guide: "Spine Transfer: Press R while in the air on a spine/hip"; Sk8land has
  SPINE TRANSFER and HIP TRANSFER; Proving Ground's trick table lists Spine Transfer in misc.
- **Now:** holding B at a spine ramp launch calls `add_misc(3)` and that is all; the flight is an ordinary air and
  landing on the far transition is a normal flat landing. There is no hip transfer.
- **Change:** when the board launches over a spine ramp (kind 0) and R is pressed in the air (the Proving Ground
  input), set the vert transition state for the opposite quarter and pay SPINE TRANSFER when the board lands on
  the far transition. Add HIP TRANSFER between two adjacent quarter pipes. Put the input in the move page.

### 2.10 Switch / fakie stance and the SWITCH stat are missing

- **Reference:** THPS2 DC manual lists the SWITCH stat ("how well you skate when skating switch"); Proving Ground
  measured that a landing while spun keeps riding; the owner's plan lists Switch as a stat.
- **Now:** `yaw += spin` on landing returns the board to the travel heading, so a landing is never fakie or switch.
  The stats page has 8 stats (SPEED, OLLIE, AIR, HANG TIME, SPIN, RAIL BAL, LIP BAL, MANUAL BAL) and no SWITCH.
- **Change:** mark a switch stance after a landing with an odd number of half turns (or a nollie), give switch tricks
  a small bonus (10 % is the usual convention) and make the SWITCH stat soften the stance penalty. The save record
  stores 3 bits for each of 8 stats (24 bits, full); a ninth stat needs another byte or a field change, so bump
  the save version and keep the old-save converter.

### 2.11 A bail is one fixed 75-frame tumble, not a chain

- **Reference:** Proving Ground clips `SOFTBAIL -> BAIL2FALL -> FALLBACK -> GETUP`, plus `SPLAT`; a skater should
  be down about 1.2 s, shorter for a small fall (see `DS_BODY_AND_LANDING_DATA.md` section 8, item 3).
- **Now:** `bail()` sets `bail_t = 75` every time; one tumble, the same length whatever the air height. Pressing B
  during a bail fires FREAK OUT (keep that).
- **Change:** three stages (tumble about 22 frames, lie about 20, get up 15 to 35 scaled by the fall height),
  keeping the board's own tumble and the FREAK OUT window.

### 2.12 Manual speed, rail lock-on and rail speed (tuning choices)

- **Manual:** in `skate_game()` the ground speed line is `if (kh & KEY_DOWN && !manual) spd -= 0.006f; else if
  (spd < cap && !onramp) spd += 0.0085f;`. Inside a manual the skater still accelerates to the top speed (even while
  holding DOWN to balance, because the brake is skipped). The GBA THPS2 guide and THPS2 DC guide say manuals slow
  you down ("never stay in a manual for more than a second"); Proving Ground DS keeps the balance meter. Decide:
  keep the forgiving rule (say so on the move page) or bleed a little speed in a manual (`spd -= 0.0008f`).
- **Rails:** `try_grind()` snaps from 3.4 m (0.9 m when X is held in the air) and accepts a height window of
  ±1.2/1.9 m; on a rail `gpos += gdir * max(spd, 0.1)`, so rail speed never changes; an ollie out of a grind
  uses `vy = 0.2f`, twice the flat ollie. Options: a tight snap on a fresh press and the wide snap only for held X;
  a small speed change on a rail; a lower grind pop. These are feel choices and should be tried on the handheld.
- **Revert speed:** `rev_t` handling adds `+0.02` speed; the Proving Ground DS guide says a revert slows you a bit.
  Keep ours or match the reference.

### 2.13 The DS ROM only receives 3 of the editor's 10 feel fields (no-code rule)

- **Reference:** the studio must let a non-coder change every movement value (repository rule).
- **Now:** the editor skate panel (`editor_templates.js`) shows top speed, ollie pop, gravity, push power, push
  cadence, spin speed, air control, trick speed, landing window, balance difficulty, and four feel presets. The PC
  engine `Sk3` reads them. `NR.buildDSSkate` (`ds/kit/nrkit.js`) writes only `maxSpeed`, `ollie` and `gravity` into
  SKCF (plus park, seconds, goal score and the look). The DS ROM ignores the other seven. Fixed in C with no
  control: turn rate 1.76, tuck +15 %, crouch pump +0.014, spin base 9/6, spin build +0.5 to 20, landing tolerance
  `70 + 6*AIR`, vert launch `0.80*spd` capped `0.19`, vert gravity `0.0064 - 0.0003*HANG`, the camera table and
  the 75-frame bail.
- **Change:** add a movement section to SKCF (or a new SKMV section) with those numbers, defaults equal to today's
  values, read them in `load_cfg()`, and add the matching editor rows. A ROM with no such section keeps the
  defaults, so old parks and saves still load.

### 2.14 The N64 engine is behind the DS engine

Spot check only (`ds/engine/skate64/source/skate64.c`): the N64 skater has revert, manual, wall ride, wall plant,
lip stalls, handplant, wallie, nollie, a flip and grab set and career save. It does not have the DS 107-trick
names, the eight stats, the four landing clips, the crouch charge, the air attitude/180 controls, spine/hip
transfer or the per-state camera. Port the DS rules after the DS pass is tested on the handheld; a full N64 audit
is a separate note.

## 3. Deliberate differences: do not "fix" these without the owner

- **Ramp momentum.** The owner asked: "I don't want my momentum to stay the same or slow down when I go up the
  ramps." Our transition keeps the run-up, adds the pump and gains on the way down (wall cap 0.44). THPS and
  Proving Ground both lose speed going up (Proving Ground measured 0.1002 to 0.0891 on a 25 degree bank, down to
  0.009 at the top). Copying the reference rule would contradict the owner's instruction.
- **Vert lip launch.** Ours is `spd * 0.80` capped at 0.19; the measured Proving Ground lip is 0.042 (the height
  comes from the pipe, only 0.17 units above the lip). Ours is tuned so a 540, 720 and 900 fit in a one-second air.
- **Spin build.** Ours builds to 20 degrees a frame; THPS2 handles about 14 degrees a frame at 30 Hz. The faster
  build is on purpose for short DS airs.
- **Landing tolerance** is looser than THPS's 66.4 degrees sideways and 26.4 off a flip.
- **Grind lock-on** stays wide on a held X (3.4 m) on purpose: the owner plays on a D-pad and could not line rails up at a tighter radius. A fresh X press now snaps tightly (0.9 m).
- **No multiplayer.** The owner's plan says solo build; THPS's Trick Attack, Graffiti, Horse and Tag are out.
- **No auto-push button needed.** THPS2 GBA manual and Sk8land roll forward by themselves; ours does too.

## 4. Suggested order

1. 2.1 touch specials (bug), 2.3 UP text vs behaviour, 2.2 coach cards: small work that finishes what is already
   promised on screen.
2. 2.4 crouch charge, 2.7 lip release on all ramps, 2.5 air attitude and level out, 2.6 double-tap 180: the four
   movement rules from both references, each a small change in the ground or air branch.
3. 2.8 camera rules: one function, visible change.
4. 2.9 spine/hip transfer, 2.10 switch stance, 2.11 bail chain, 2.12 manual and rail tuning.
5. 2.13 movement values into SKCF and the editor (the no-code rule).
6. 2.14 N64 port, after the DS changes are tested on the handheld.

## 5. How to verify and what this note did not do

- Every item above is a reading of the code and the reference notes. **Nothing was built, booted or played for
  this note.**
- For a DS change: build the engine (`make` in `ds/engine/skate3d`) and `node ds/tools/build_soprano.js`; run the
  host tests `ds/tests/test_skate_pro.js`, `test_skate_levels.js`, `test_skate_thps.js`; then probe in headless
  DeSmuME with a `-DSK_DBG -DSK_QUICK` build and `ds/tools/skatebot.py`. `dbg_v[]` already holds position, speed,
  air, vert, vy, bail_t, yaw, spin, combo and special.
- The handheld (RG DS Plus, DraStic) is still the only test of the feel: none of these numbers has been felt by
  hand yet.
