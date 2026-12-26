# Move sets, skeletons, falls and landings: all the usable data from the three reference ROMs

Collected 12 December 2026 from the three DS ROMs the owner sent. This is the one sheet to read before touching a body,
a move set or a landing in any of our engines. The three long notes it pulls together are:

- `docs/research/sk8land/MOVES_AND_RIG.md` - Tony Hawk's Proving Ground (`YT9E`): 107 tricks, 208 animation clips, the
  ped rig, the measured ollie and landing.
- `docs/research/svr2010/CODE_AND_ANIM.md` - SmackDown vs. Raw 2010 (`CXUE`), pass 2: NitroFS (7,709 files), the
  17 ARM9 overlays, the 2,074 clip headers (giver median 20 frames, taker median 121, ratio 6:1) and `.mpf`/`.apf`
  corrected to 3D model packages. The ICW two-man move timing change comes from this note.
- `docs/research/svr2010/MOVES_AND_RIG.md` - SmackDown vs. Raw 2010 (`CXUE`): 2,074 move clips, the wrestler model and
  bone names, a measured throw and a knocked-down body.
- `docs/research/transformers/OPEN_WORLD_DATA.md` - Transformers: Autobots (`AFZE`): how a DS open world moves.

**Copyright.** The ROMs stay in `/tmp` on this machine. Only offsets, counts, names and numbers are written here. No ROM,
no model and no game table is in the repository.

## 1. The one-page answer

| What you asked for | What the ROMs give | Where |
|---|---|---|
| Skater move set | **107 tricks in 8 types** (grab 29, flip 16, grind 15, manual 2, misc 24, lip 8, flatland 10, special 3), each with a display name the HUD prints | Proving Ground, table at `0x9405c`, 12-byte records |
| Skater animation set | **208 named clips, 214 ids**: 34 flips, 9 grabs, 30 grinds and slides, 5 lip stalls, **4 landing clips**, **5 bail clips**, 10 ride clips | Proving Ground, name pointers at `0xa8000` |
| Wrestler move set | **2,074 animation clips** in groups, **1,822 of them numbered pairs** (a giver clip and a taker clip) | SvR 2010, NitroFS, `*.abca` |
| Skater skeleton | **Three meshes per person** (Body, Head, Legs) over a shared skeleton; **no joint names in the ROM**, so it cannot be copied by name | Proving Ground |
| Wrestler skeleton | NSBMD body model with named bones: `root`, `kosi` (waist), `une` (chest), `_sakotsu`, `ninou`, `l_hiz`, `_momo`, `_ash`; head is a second model | SvR 2010, `Cena_B.nsbmd` |
| Skater body motion in tricks | Measured: an ollie is **34 frames** (16 up, 18 down, 0.78 units of air); a spin does not change the flight | Proving Ground, `obj+0xa4` |
| Gravity and speed, skating | **0.00578 units a frame per frame**, top speed **0.1519**, ollie impulse **0.101**, turn **1.756**, air spin **9.0 flat / 6.0 vert** | Proving Ground, measured |
| Gravity and timing, wrestling | Logic **60 Hz**, picture **30 Hz**; a knocked-down body is still down **134 logic frames (2.2 s)** later | SvR 2010, measured |
| 3D open-world movement | The scene transforms at **30 Hz**; **1,528 scene matrices** in RAM, 310 of them moving; about **1.0-1.3 KB a frame** of world data rewritten | Autobots |
| Falls and landings | Skater: `SOFTBAIL` -> `BAIL2FALL` -> `FALLBACK` -> `GETUP`, plus `SPLAT`; wrestler: lands flat on the back, all contacts on the mat | Both |
| Not sinking | The reference sets the body origin **exactly** on the surface (1.875 -> 1.875) and lets the pose carry the feet; the wrestler mesh sits on the mat plane with a shadow | Both, see section 6 |

## 2. The skater: the move set is data, and it is complete

The game keeps its own move table. Copy its shape; that is what a finished Tony Hawk list looks like.

| Field | Meaning |
|---|---|
| name pointer | points at the string the HUD prints ("Kickflip", "FS 180 JAPAN") |
| move id | 595-700 |
| trick type | 0 grab, 1 flip, 2 grind, 3 manual, 4 misc, 5 lip, 6 flatland, 7 touch special |

Eight of the 115 records are the category headers, so the list is **107 tricks**. The misc group carries the moves a
skater uses to get around: Boneless, No Comply, Acid Drop, **Spine Transfer**, Natas Spin, Revert, Nose Pivot, Pivot,
Wallplant, Wallride, Backflip, Frontflip, Roll, Aggro Kick, Footplant, Bank Drop. Our engine already has most of these;
the reference says which ones belong in the "misc" bucket rather than in a trick family.

Two rules come out of the same string block:

- **The combo queue holds 4 tricks** ("too many tricks (max is 4)").
- Scores are **not** in the table. The game makes the score from the trick plus the spin at touchdown: NOSEGRAB 300,
  FS 180 JAPAN 385, FS 360 50, flat 180 75. So a move needs a base value and a spin multiplier, not a fixed number.

## 3. The skater: the animation list is the body's real move set

The clips that decide how a skater looks, all present by name in Proving Ground:

| Group | Clips | What it tells our engine |
|---|---|---|
| Ride | `IDLE`, `PUSH`, `PUSHIDLE`, `BRAKE`, `PIVOT`, `TURNLEFT`, `TURNRIGHT`, `CROUCH`, `CROUCHTURNLEFT/RIGHT` | 9 ride clips; a push and a brake are separate from a turn |
| Air | `OLLIE`, `NOLLIE`, `AIRIDLE`, `CROUCH2INAIR`, `IDLE2INAIR`, `OLLIE_NORTH`, `OLLIE_AIR_WALK` | 7 air clips; the body has a tuck pose and a way into and out of it |
| **Landing** | **`LAND`, `LANDMANUAL`, `HIGH_LANDING`, `CROUCHEDLAND`** | **four** landing clips, not one: height, a manual, and a crouched landing each read differently |
| Bail | `SOFTBAIL`, `BAIL2FALL`, `FALLBACK`, `FALLBACK_RESUME`, `SPLAT`, `FACESMASH`, `FACESMASH_RESUME`, `SLIP`, `GETUP` | a bail is a **chain**, and it has a way back up |
| Board and feet | `STEPONBOARD`, `STEPOFFBOARD`, `SWITCHFOOT`, `TO_RAIL`, `MANUAL`, `REVERTFS`, `REVERTBS` | getting on and off the board is animated, not snapped |
| Flips | 34 clips | a flip family is a set of clips, not one clip with a speed |
| Grabs | 9 clips (INDY, METHOD, MELONGRAB, NOSEGRAB, STALEFISH, MUTEGRAB ...) | one clip per grab |
| Grinds and slides | 8 grinds, 22 slides | a grind and a slide are different poses |
| Lip | AXLESTALLBALANCE, AXLESTALLBS, NOSESTALL, HANDPLANT, GYMNASTPLANT | the stall has a balance pose |

The walking crowd is separate and cheap: **17 people, three meshes each** (`Ped_NNBody`, `Ped_NNHead`, `Ped_NNLegs`),
with **five variants** of walk, idle, talk, cheer, signal, getup, knockdown and the two transitions between walk and
idle, so a crowd does not move in step.

## 4. The wrestler: clips in pairs, a named rig, a real fall

| Fact | Value |
|---|---|
| Move clips | **2,074**, in groups `FG` 750, `BG` 176, `TA` 140, `CG` 134, `WM` 130, `AH` 122, `CM` 106, `EN` 89, `DD` 60, `MG` 58, `SM` 57, `DS` 56, `AL` 56, `SA` 54, `BL` 26, `BH` 18, `TM` 16, `RA` 16, `DA` 10 |
| Pairs | 1,822 clips are numbered `_0` / `_1`; the `_1` clip is much bigger (`FG001_0` 12,260 B against `FG001_1` 63,756 B) |
| Container | `ABCA` header (size, header size, entry count, entry offsets), then one or more `BCA0` NSBCA sections |
| Wrestler models | 122 body (`_B.nsbmd`) and 117 head (`_H.nsbmd`) for 33 characters; a wrestler is two models and two textures |
| Bones (read in the file) | `root`, `kosi`, `une`, `_sakotsu`, `ninou`, `l_hiz`, `_momo`, `_ash`, with `l_`/`_r` sides and `Arm`, `Hand`, `Shoe`, `Belt_`, `pants` mesh pieces |
| Move names in the ROM | **none**: `SUPLEX`, `CLOTHESLINE`, `CHOKESLAM`, `GRAPPLE`, `SUBMISSION`, `TAUNT` are 0 hits in ASCII and UTF-16 |

Read that last row as a design fact, not a failure. A finished DS wrestling game ships **clips, not names**: the move
name on screen comes from the menu, and the animation is picked by a group code. Our wrestling games already work that
way, and it is the cheap way to fill a roster.

**The measured fall.** Triple H throws Cena from the playable state:

| Fact | Value |
|---|---|
| Picture rate | 30 a second, logic at 60 (every odd logic frame is byte-identical) |
| The throw lands | logic frame **65** |
| Biggest picture change | **34,233 pixels in one update** (idle sway is 600-2,000) |
| The landed pose | on the back, arms out, shoulders, hips, arms and legs all on the mat, a shadow under the body |
| Still down at | logic frame 200, so **at least 2.2 s** |
| Hit-stop | **none**; the picture changes on every screen update across the impact |

So a good-looking landing does not need a freeze frame. It needs the body to reach the mat in one or two pictures and
then stay there with every contact point on the surface.

## 5. Skeletons: what can and cannot be copied

- **The wrestler rig is named and copyable in shape.** A normal two-sided humanoid: root, waist, chest, collarbone,
  upper arm, elbow, thigh, leg, with the hand and the shoe as attached mesh. One body model carries the skeleton; the
  head is a separate model hung on it.
- **The skater rig is not copyable by name.** There is no `Hips`, `Pelvis`, `Thigh` or `Shin` string in the Proving
  Ground image, and no readable rotation basis for the spin either. The skater is animated by baked transforms, so our
  rig can only be built from what the animations show.
- **Our engine's rig is already the same shape.** `Pose` in `ds/engine/skate3d/source/icw.h` is
  `px py pz body torso head sh[2] roll[2] el[2] hip[2] hroll[2] kn[2] twist hipy bank`: two arms (shoulder, roll,
  elbow), two legs (hip, hip roll, knee), a torso, a head and a body pitch. That is one joint less than the reference
  (no separate collarbone, no wrist) and it is enough for every move in the list above.

## 6. Landing without sinking: the rule the reference uses

This is the part the owner feels, so it is written as rules rather than as numbers.

1. **Put the origin on the surface, not the pose.** In Proving Ground the skater's height word reads exactly **1.875**
   before an ollie and exactly **1.875** at frame 34 when he comes back down, then it stays there for 20 frames. The
   game never pushes the body under the floor and never leaves it floating: the origin is the surface, and the pose
   carries the feet. **Do not solve the body by putting its lowest vertex on the ground.**
2. **Take the height from the surface under the body, not from a bone.** On a ramp this means the ramp's height at the
   skater's x/z, on the flat it means the floor, and on an object it means the top of that object. Our `surf()` already
   does this for the board; a landed body has to use the same call.
3. **Pick the landing clip by what happened, not one clip for all.** Four in the reference: `LAND` (normal),
   `LANDMANUAL` (out of a manual), `HIGH_LANDING` (a big drop), `CROUCHEDLAND` (landed in a crouch). A big air landing
   that plays the small landing clip is the thing that looks wrong, not the height.
4. **A bail is a chain with a way back.** `SOFTBAIL` -> `BAIL2FALL` -> `FALLBACK` -> `GETUP`, or `SPLAT` for a worse
   one. Ours is one 75-frame tumble (`bail_t` in `skate3d.c`) that rotates the body to -90 degrees and drops it by a
   fixed 0.9 units; the reference keeps the body's own height and animates each part.
5. **A landed wrestler lies flat with a shadow under him, on the mat plane.** The reference pose has the shoulders,
   hips, arms and legs all in contact at once. That means the lying pose must be authored so its lowest point is the
   surface, and the drop distance has to depend on the surface height, not on a constant.
6. **Landing on an object** needs the object's top as the surface. Both ROMs draw a shadow at the surface under the
   body; the shadow is what sells the contact, and it costs one flat quad.

### What our engine does now, exactly

| Place | Before 12 December | Now |
|---|---|---|
| `skate3d.c` `land()` | set `air = 0` and left `sy` at the ground clamp | unchanged for the board (rule 1 was already right), and it now picks **one of four landing clips** (see section 6a) |
| `skate3d.c` bail draw, `bail_t` | `t.py = -MAT_Y - 0.9f + 0.1f`: a constant | **fixed**: `p.py = pose_ground(skater, &p, 0)` - the lowest point of the pose sits on the surface under the skater, every frame of the tumble, flat or ramp |
| `ds/engine/wrestling/source/match.c` | `P_FALL.py = -0.90`, `P_LYING.py = -0.92`, `P_SIT.py = -0.90`, `P_KNEEL.py = -0.46`, `P_COVER.py = -0.70` | **fixed for a body on the mat** (`S_DOWN`, `S_GETUP`, `S_PINNED`): `p.py = pose_ground(look, &p, MAT_Y + base)`. `P_SIT`, `P_KNEEL` and `P_COVER` keep their authored drops on purpose - those poses are used on top of another body, not on the mat |

**The measurement that replaced the constants.** `pose_low()` in each engine's `wrestler.c` walks the same joint offsets
and rotations `draw_wrestler()` sends to the GPU and returns the lowest point of the posed body as one capsule per bone
(pelvis, thighs, shins and boots, torso, upper arms, forearms and hands, head). `pose_ground()` turns it into the pelvic
offset that puts that point on a given surface. Checked against the two poses that were sunk:

| Pose | Lowest point of the pose | `py` it needed | `py` it had | How far the body was out |
|---|---|---|---|---|
| Standing (`P_STAND`) | **-1.022** | 0.002 | 0.00 | 0.002 above the mat - right, and this is the check that the measurement agrees with the old look |
| `P_LYING` (on the back) | **-0.170** | **-0.850** | -0.920 | **0.070 under the mat** |
| `P_FALL` | **-0.170** | **-0.850** | -0.900 | **0.050 under the mat** |
| `skate3d` bail pose | -0.170 | -2.050 from the draw origin | -2.000 | 0.050 **above** the ground (it floated, it did not sink) |

So the wrestler was 5-7 cm into the canvas, and the skater's bail body hovered 5 cm over it. Both are 0 now, and on a ramp
the same call uses the ramp's height instead of the flat's.

### 6a. Four landing clips, now in the skater engine

`land()` picks one from what happened, and the draw plays it for 10-22 frames while the dip fades out:

| Clip | Chosen when | What it looks like |
|---|---|---|
| `LAND` | a small air | a short dip, 10 frames |
| `HIGH_LANDING` | more than **40 air frames** | the deepest absorb (body at 0.50 of full height), 22 frames |
| `LANDMANUAL` | the air began with a manual ollie | nose stays up (`bpitch -16`), 12 frames |
| `CROUCHEDLAND` | B held at touchdown | stays low (0.60), 18 frames |

The move list has a new page, **LANDINGS & BAILS**, that names all four and the bail.

## 7. Gravity and movement: both worlds, all the numbers

| Quantity | Skating (Proving Ground) | Wrestling (SvR 2010) | Open world (Autobots) |
|---|---|---|---|
| Logic rate | 60 frames a second | **60**, picture 30 | **30** for the scene |
| Gravity | **0.00578** units a frame per frame (379/65536) | not measured | not measured |
| Fall gravity loss | **306/65536** a frame per frame on a bank (a second gravity number) | - | - |
| Top speed | **0.1519** units a frame | not measured | not measured |
| Ollie / launch | **0.101** (ollie), **0.042** (quarter-pipe lip) | - | - |
| Air time | ollie **34 frames**, 0.78 units up | - | - |
| Turn | **1.756** degrees a frame, standing or rolling | - | - |
| Spin | **9.0** flat, **6.0** off a pipe | - | - |
| Down time after a hit | - | **134 logic frames** | - |
| World data rewritten | - | - | **1.0-1.3 KB a frame** while walking; **1,528** scene matrices, 310 moving |

Two numbers a body should respect in our engines: the skating gravity **0.0058** (already in `CF.grav`) and the
wrestling logic rate **60** with a picture every second frame, which is the budget our wrestling engine has for a move.

## 8. What to do with all of this, in order

1. **DONE - the landing is four clips, not one** (`LAND`, `HIGH_LANDING`, `CROUCHEDLAND`, `LANDMANUAL`), chosen by air
   height and by whether the air began with a manual. See section 6a.
2. **DONE for the bodies that lie on the mat.** The contact height is measured from the skeleton every frame and the
   pose is placed with `pose_ground()`, so the same pose works on the flat, a ramp and a table. `P_SIT`, `P_KNEEL` and
   `P_COVER` are still authored by hand because they are used on top of another body.
3. **Make the bail a chain**: tumble, fall, stay down, get up, with the getup length scaled by the air height. The
   reference uses 2.2 s for a wrestler still down; a skater's bail should be shorter, around 1.2 s.
4. **DONE in the move book, open in the game.** `Sk.TRICKS` in `ds/kit/nrarcade.js` now holds **107 tricks in the same
   eight types** (grab 29, flip 16, grind 15, manual 2, misc 24, lip 8, flatland 10, touch special 3), each with a name
   and a base score, and the editor's Trick book shows and edits every one of them. The points are this game's own
   scale, because the ROM's table has no points column. **Not done:** the engine only triggers flip, grab, grind, manual,
   spin and the V specials, so the misc, lip, flatland and touch rows are a filled list the game does not play yet;
   giving them inputs is the next step. The DS ROM's own MOVE LIST screen is a separate, static pad guide; it gained the
   LANDINGS & BAILS page.
5. **Draw a shadow at the contact height** under a body on the ground, a ramp or an object. One flat quad, and it is
   what tells the eye the body is touching something.
6. **Make the new numbers editable in the editor.** The no-code rule says a value the engine uses must have an on-screen
   control. Gravity, landing clips and the lying-pose contact heights should become editor rows and presets, not C.

## 9. Not measured, and the exact next step for each

| Gap | Next step |
|---|---|
| Animation clip length in frames (both games) | SvR 2010: decode the `BCA0` header frame field. Proving Ground: find the clip table (214 records, first field should point into the animation data) |
| Move -> clip mapping | SvR 2010: the `ABCA` loader, and the `Battle/*.mpf` files (20 of them, 16 KB) which look like per-arena move parameter tables |
| Rig hierarchy and joint count | SvR 2010: read the NSBMD node tree parent indices in `Cena_B.nsbmd` |
| Whether the board is its own node | Proving Ground: count geometry per node in the FIFO during a kickflip |
| The bail trigger in Proving Ground | try a trick pressed too late, a second trick at touchdown, or R out of a landing |
| Skater and wrestler world position | still no root found; the three SvR scans and the Autobots world-shift result are in the area notes |
| Camera rig in Autobots | disassemble `0x01ff9a40`-`0x01ff9b88`, or decode the archive index at `0x235c00` |

Nothing in this sheet was checked on the handheld. Every number is from DeSmuME on this machine.
