# Proving Ground: the move set, the animation clips and the landing

Research note, 12 December 2026. What the Tony Hawk's Proving Ground DS cartridge carries about tricks, animations,
bodies and landings, and what was measured in the running game.

**The ROM is copyrighted game data.** It stays outside the repository (`/tmp/sk8land/rom.bin`, 64 MB, code `YT9E`).
Only offsets, counts, names and numbers are written here. No extracted asset and no game table is committed.

The dumped image `/tmp/sk8land/arm9.bin` is 32 MB and starts at RAM `0x02000000`, so **file offset = RAM address −
0x02000000**. That mapping is proven for the ARM9 code (a 32-byte check at RAM `0x0202c0ec` is at file `0x2c0ec`). The
strings above file `0x180000` sit in overlay data, and their mapping is not proven; every address below is given as a
file offset and as RAM, and the ones above `0x180000` are marked as overlay.

## 1. The move set is a table of 115 records

The game keeps its own list of moves with a name, an id and a type. It sits at file `0x9405c`-`0x945c0`
(RAM `0x0209405c`-`0x020945c0`), and each record is **12 bytes**:

| Offset in the record | Field | Value seen |
|---|---|---|
| `+0` | pointer to the display name, in RAM `0x020b3680`-`0x020b3da0` | `0x020b38b4` = "Kickflip" |
| `+4` | move id | 595 to 700 |
| `+8` | trick type 0 to 7 | 1 = flip |

The first eight records are not tricks: they are the category headers, and they name the eight types. So the table is
**115 records: 8 headers and 107 tricks**.

| Type | Header record | Tricks of that type |
|---|---|---|
| 0 | Grab Trick (id 696) | **29** - Melon, Indy, Nosegrab, Tailgrab, Airwalk, Christ Air, Benihana, Sacktap, Method, Stiffy, Cannonball, Rocket Air, Japan, Madonna, Judo, Wrap Around, Ollie North, Fingerflip, 360 Sal Flip ... |
| 1 | Flip Trick (id 695) | **16** - Kickflip, Heelflip, Impossible, 360 Shove-It, 720 Shove-It, Varial Kickflip, Varial Heelflip, 360 FS Shove It, 360 Hardflip, 360 Inward Heelflip, Heelflip Varial Lien, Front Foot Impossible, Kickflip to Indy, Double Kickflip, Double Heelflip, Inward Heelflip |
| 2 | Grind Trick (id 697) | **15** - Nosegrind, 5-0, Nosebluntslide, Bluntslide, Boardslide, Lipslide, 50-50, Fakie Nosegrind, Fakie 5-0, Tailslide, Noseslide, Overcrook, Crooked, Smith, Feeble |
| 3 | Manual Trick (id 698) | **2** - Manual, Nose Manual |
| 4 | Misc Trick (id 595) | **24** - Boneless, No Comply, Acid Drop, Spine Transfer, Natas Spin, Revert, Nose Pivot, Pivot, Wallplant, Wallride, Backflip, Frontflip, Double Backflip, Double Frontflip, Roll, Double Roll, Aggro Kick, Footplant, Bank Drop, Freak Out, Hold, Endless, Ped Props, Ped Knockdown |
| 5 | Lip Trick (id 699) | **8** - Nosestall, Gymnast Plant, Eggplant, Axle Stall, Mute Invert, Handplant, 180 BS Rock N Roll, Disaster |
| 6 | Flatland Trick (id 700) | **10** - Half Cab Impossible, Pogo, Handstand, Casper, Truckstand, Switchfoot Pogo, Anticasper, To Rail, Finger Flip 180, Handflip |
| 7 | Touch Special Trick (id 595) | **3** |

Five misc records share the id 595 with the Misc Trick header (Freak Out, Hold, Endless, Ped Props, Ped Knockdown), so 595
is a shared or placeholder id rather than a move. The three type 7 records are also id 595 with lower-case names
(`bottomtouchspecial`, `middletouchspecial`, `toptouchspecial`): they are touch-screen specials, not real moves.

The display names are **135 strings** from file `0xb3680` to `0xb3d9c`, laid out with no padding between them. They are
the exact words the HUD prints, including the odd ones: "One Foot Japan", "Fingerflip Cannonball", "Ollie Airwalk Late
Shove It", "180 BS Rock N Roll".

Two facts from the same string block are worth keeping:

- **The combo queue holds 4 tricks**: the string at file `0xb3d5c` reads "too many tricks (max is 4)".
- The category words used by the special-trick system are separate, shorter strings at file `0xb3680`-`0xb3740`
  ("none", "jump", "grind", "airflip", "no comply", "acid drop", "wallplant", "fast plant", "flip trick", "special air",
  "mega special", "special grind", "special manual", "spine transfer", "grab trick a-j", "grab trick m-w",
  "queue multiple tricks").

**Scores are not in this table.** They were read off the game instead, in play: a 180 degree spin on the flat earns
**75**, a "FS 360" off the quarter pipe earns **50**, a **NOSEGRAB 300** and an **FS 180 JAPAN 385**. So the score is made
from the trick plus its spin at the time of landing, not read from a fixed number next to the name.

## 2. The animation registry: 208 named clips, 214 ids

The game names every clip. The names are the strings `ANIM_*`, **260 distinct** strings in the image (the ped set and the
skater set together), and the table that uses them is:

| Table | File offset | RAM | Contents |
|---|---|---|---|
| name pointers | `0xa8000`-`0xa833c` | `0x020a8000` | **208** pointers, alphabetical by name, each to an `ANIM_` string |
| id lookup | `0xa8340`-`0xa869c` | `0x020a8340` | **216** words, values 0-213, 214 unique |

So the animation system has **214 clip ids** and **208 clips carry a name**. The six without a name are probably shared
or unused slots.

**The clips that matter for a skater**, all present by name:

| Group | Clips |
|---|---|
| Ride | `ANIM_IDLE`, `ANIM_PUSH`, `ANIM_PUSHIDLE`, `ANIM_BRAKE`, `ANIM_PIVOT`, `ANIM_TURNLEFT`, `ANIM_TURNRIGHT`, `ANIM_CROUCH`, `ANIM_CROUCHTURNLEFT`, `ANIM_CROUCHTURNRIGHT` |
| Ollie and air | `ANIM_OLLIE`, `ANIM_NOLLIE`, `ANIM_AIRIDLE`, `ANIM_CROUCH2INAIR`, `ANIM_IDLE2INAIR`, `ANIM_OLLIE_NORTH`, `ANIM_OLLIE_AIR_WALK` |
| Land | `ANIM_LAND`, `ANIM_LANDMANUAL`, `ANIM_HIGH_LANDING`, `ANIM_CROUCHEDLAND` |
| Bail and get up | `ANIM_SOFTBAIL`, `ANIM_BAIL2FALL`, `ANIM_FALLBACK`, `ANIM_FALLBACK_RESUME`, `ANIM_SPLAT`, `ANIM_FACESMASH`, `ANIM_FACESMASH_RESUME`, `ANIM_SLIP`, `ANIM_GETUP` |
| Board and feet | `ANIM_STEPONBOARD`, `ANIM_STEPOFFBOARD`, `ANIM_SWITCHFOOT`, `ANIM_TO_RAIL`, `ANIM_MANUAL`, `ANIM_REVERTFS`, `ANIM_REVERTBS`, `ANIM_GRIND_TONY` |
| Flips | 34 names, from `ANIM_KICKFLIP` through `ANIM_DOUBLE_KICKFLIP`, `ANIM_NOLLIEVARIALKICKFLIP`, `ANIM_360_INWARD_HEELFLIP`, `ANIM_HALFCAB_UNDERFLIP`, `ANIM_KICKFLIP_BACKFLIP` |
| Grabs | 9 names, including `ANIM_INDY`, `ANIM_METHOD`, `ANIM_MELONGRAB`, `ANIM_NOSEGRAB`, `ANIM_STALEFISH`, `ANIM_MUTEGRAB` |
| Grinds and slides | 8 grinds and 22 slides, `ANIM_INITTAILGRIND`, `ANIM_FIFTYFIFTYGRIND`, `ANIM_SMITHGRIND`, `ANIM_BSRAILGRIND`, `ANIM_TAILSLIDE`, `ANIM_NOSESLIDE`, `ANIM_BLUNTSLIDE` ... |
| Lip (stalls) | `ANIM_AXLESTALLBALANCE`, `ANIM_AXLESTALLBS`, `ANIM_NOSESTALL`, `ANIM_HANDPLANT`, `ANIM_GYMNASTPLANT` |

**The clip names are the move set of the body.** Two separate families exist for falling over (`SOFTBAIL` -> `BAIL2FALL`
-> `FALLBACK`, and `SPLAT`), and **four** clips for landing (`LAND`, `LANDMANUAL`, `HIGH_LANDING`, `CROUCHEDLAND`). That
is the important one for our engine: the game does not use one landing clip for every landing.

**The ped (walking person) set** is complete and separate: `ANIM_WALK_1`-`5`, `ANIM_IDLE_1`-`5`, `ANIM_TALK_1`-`5`,
`ANIM_CHEER_1`-`5`, `ANIM_SIGNAL_1`-`5`, `ANIM_GETUP_1`-`5`, `ANIM_KNOCKDOWN_1`-`5`, `ANIM_WALK2IDLE_1`-`5`,
`ANIM_IDLE2WALK_1`-`5`. Five variants of each, so a crowd does not move in step.

**What is not found here:** the clip table that pairs an id with a frame count and a data pointer was not located. Its
shape is the next thing to find: 214 records, and the first field should point into the animation data area of the
cartridge. Without it there is no frames-per-clip number.

## 3. The skater state machine, by name

A block of state names sits at file `0x192f60` (overlay, RAM `0x02192f60` if the mapping holds): `Physics`, `Air`, `Vert`,
`Flip`, `Bail`, `Natas`, `Plant`, `Grind`, `Spine`, `Z Air`, `Ground`, `Talkin`, `Standing`, `Cheerin'`, `Boosting`,
`Level Out`, `Isometric`, `MiniBoost`, `Wallplant`. That is the list of states the skater code runs, and it matches the
state names in the Sk8land handoff, so the two DS games share the engine.

## 4. The ped rig: three meshes and a prop

The walking people are built from named parts and the names are in the clear, at file `0xa7880`-`0xa7b1c`:

- **17 people**, `Ped_01` to `Ped_17`.
- Each has **three meshes and one prop slot**: `Ped_NNBody`, `Ped_NNHead`, `Ped_NNLegs`, and `Ped_NNAccessory` for some.
- The display lists around them are called `Root` (file `0xa7004`) and `Top_Screen` / `Bottom_Screen` (`0xa700c`).

So a DS person in this engine is **three rigid-ish meshes with a shared skeleton**, not one skin. That is the cheapest
rig that still bends: legs and body and head take separate transforms and the head can turn without the body.

**The skater's joint names are not in the image as strings.** No `Bip`, `Hips`, `Pelvis`, `Thigh` or `Shin` string exists.
Every `Hand`, `Foot` and `Spine` hit in the strings is part of a trick name ("Handflip", "Footplant", "Spine Transfer") or a
sponsor name ("Bones Wheels"). So the skater skeleton is **not name-addressable**: it has no string table, which is
consistent with the earlier finding that the whole spin is baked into the display list rather than stored as a readable
matrix. A rig for our engine cannot be copied from this ROM by name; it can only be measured from the animation output.

## 5. The board: not resolved

No string in the image names a board, deck, truck pair or wheel as a separate drawn object; every hit for `Board`,
`Wheel` and `Truck` is a trick name ("Boardslide", "Truckstand") or a sponsor ("Bones Wheels", "Independent Truck Co.").
The skater's render node was found earlier at `0x232d01c` with a **second node 0x38 bytes later at `0x232d054`**, written
twice a frame. That second node is the best candidate for the board, but it is not proven, and nothing in it says
"board".

**So: whether the board is a separate model, a child node or part of the skater model is still open.** The way to settle it
is to count the geometry submitted for each node in the geometry FIFO while the skater does a kickflip: a board that
turns about its long axis under a still body needs its own transform, and a body that turns with it does not.

## 6. Landing, measured in the running game

Probe: `/tmp/bail1.py` and `/tmp/bail2.py` (kept outside the repository; they use `docs/research/sk8land/pg.py` and the
SPINE TRANSFER savestate `/tmp/sk8land/spine.dst`, cards cleared with four taps of A). Height is `obj+0xa4`
(`0x2338618`), 16.16 units.

**A clean ollie.** Run 60 frames, press B for 6 frames, then let go and do nothing.

| Frame | Height | Step |
|---|---|---|
| 0 | 1.875 | the skater standing on the flat: the flat height is **1.875** here |
| 2 | 2.053 | +0.178 |
| 16 | **2.655** (peak) | the rise slows by about 0.010 a frame |
| 32 | 1.954 | -0.169 |
| 34 | **1.875** | back on the flat, exactly |
| 36 to 54 | 1.875 | stays exactly, no sinking and no float |

So the whole ollie is **34 frames**: 16 up, 18 down, 0.78 units of air over a 1.875 base. The landing puts the feet back
on the **exact** surface height and holds it: the height word never goes below the surface, so the game does not sink the
body, it places the origin on the surface and lets the animation do the rest.

Then, with the same keys still held, the same run rises again from frame 56 and peaks at **3.40** around frame 82 while the
travel step drops from 0.100 to 0.013. That is the quarter pipe carrying him up, not an ollie: no B was pressed.

**A landing while spun.** The same ollie with LEFT held from takeoff (about 300 degrees of spin by the landing) lands at
frame 34 at 1.875 and **keeps riding**. No bail. It also slows the ride: the travel step falls from 0.071 to 0.009 while
the spin is held, against 0.100 in the clean run.

**A landing mid-grab, and mid-grab with spin** (`/tmp/bail2.png`, frames 34, 38 and 42 of each):

- Grab: the body lands upright, the board under the feet, and the game awards **NOSEGRAB 300**.
- Grab with spin: body upright, the board swings round under him, and the game awards **FS 180 JAPAN 385** with the
  **180** showing bottom-left.

**No bail was produced in four tries.** So the trigger is not "land with a spin" and not "land holding a grab". The bail
clips exist (`SOFTBAIL`, `BAIL2FALL`, `FALLBACK`, `FALLBACK_RESUME`, `SPLAT`, `GETUP`), so the system is in the game, and
the next thing to try is the inputs its name suggests: a trick pressed too late in the air, a second trick at the moment
of touchdown, or a revert out of a landing (R). The lesson level may also refuse to bail.

## What this gives the engine

- **A move set with a type per trick**: 107 tricks, ids 595-700, eight types (grab 29, flip 16, grind 15, manual 2,
  misc 24, lip 8, flatland 10, special 3). Our engine can use the same eight types and the same split of counts: that is
  the shape of a full Tony Hawk move list.
- **The score model**: trick points plus a spin, multiplied, awarded at landing (NOSEGRAB 300, FS 180 JAPAN 385, FS 360 50).
- **Four landing clips and five bail clips**, not one: `LAND`, `LANDMANUAL`, `HIGH_LANDING`, `CROUCHEDLAND`, then
  `SOFTBAIL` -> `BAIL2FALL` -> `FALLBACK` -> `GETUP`, plus `SPLAT`.
- **The landing rule that stops sinking**: the object's height is set to the surface height exactly (1.875 -> 1.875) and
  the feet are placed by the animation, so the body is never pushed under the floor and never floats. Whatever pose the
  engine shows at the moment of touchdown, the origin must sit on the surface, not the model's lowest vertex.
- **17 ped bodies of three meshes each** (Body, Head, Legs) is enough for a crowd on the DS.
- **The skater rig is not name-addressable**; a rig has to be built from what the animations show, not copied from here.

## Not measured

- The animation clip table (id -> frames -> data). Not found, so no frames-per-clip number.
- The bail trigger, and the length and shape of a real bail in this game.
- Whether the board is a separate model, and its offset or rotation during a trick.
- The skater's joint count, hierarchy and rest pose.
- Any point value that is not printed on the HUD (the table itself has no points column).
- Nothing was checked on the handheld; everything here is DeSmuME on this machine.
