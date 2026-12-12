# American Sk8land: the physics extraction handoff, and what we can use from it

The owner sent `Sk8land_Physics_Handoff.md` and `extract_sk8land.py` on 12 December 2026
("maybe this will help with improving physics and skaters and movement and tricks"). Both files are kept here
verbatim: [Sk8land_Physics_Handoff.md](Sk8land_Physics_Handoff.md), [extract_sk8land.py](extract_sk8land.py).

## Status, 12 December 2026: the ROM the owner sent is Proving Ground, not Sk8land

The owner gave a Google Drive link. The file is 64 MB, title `TONY HAWK PG`, game code **YT9E**: that is
*Tony Hawk's Proving Ground* (DS, 2007), not *American Sk8land* (`AH9E`). It is still a Vicarious Visions DS
Tony Hawk game, and the plan itself names Proving Ground as the one to match, so it is the better reference of
the two. Every number pulled from it must be labelled Proving Ground.

**It runs here.** Headless DeSmuME boots it, and a scripted menu path reaches the tutorial level
(`reach_game.py` in this folder, screenshots `reach_00_intro` to `reach_10_in_game`): intro, SLOT SELECT, NEW
SLOT, name entry, CHOOSE CHARACTER (touch only), VIEW LESSONS, SKIP LESSONS, the skate park map, then the
level with the camera behind the skater and a 0:50 timer. The touch screen needs a held tap of about 14
frames; a single-frame tap is ignored.

## Address mapping, and the pad code (third pass, same day)

**The mapping mistake that made every static answer wrong.** `arm9.bin` is the decrypted ARM9 image and it starts at
RAM `0x02000000`, so **file offset = RAM address − 0x02000000**. Do not add the ROM's `0x4000` header offset on top.
Evidence: the 32 bytes at RAM `0x0202c0ec` are at file offset `0x2c0ec`, and the 32 bytes at RAM `0x02000000` are at
file offset `0`. With the wrong offset the bytes look like data, which is why disassembly "found" garbage.

**The pad code, at the right addresses:**

| Address | What it does |
|---|---|
| `0x0202c0dc` | reads the pad: `ldrh` from the shared keys, `ldrh` from the hardware key register `0x04000130`, `orr` the two, `eor`/`and` with the mask in the literal pool = **`0x2fff`**, then returns the keys in `r0` |
| `0x0202c130` | edge detect: stores held, pressed and released words at `+8`, `+0xc`, `+0x10` of the pad struct |
| `0x0202c154` | decodes the d-pad to a direction index 0..8 from the held word |
| `0x0202c18c` | dead zone: clears up+down (`0x30`) and left+right (`0xc0`) when both are pressed |
| `0x0202c240` | the wrapper that calls `0x0202c0dc` once a frame (its return address is what `lr` shows) |

**Runtime proof (exec breakpoints now work):** breaking on `0x0202c0e4`, `0x0202c0ec` and `0x0202c0fc` gave 90 hits in
30 frames, three per frame, with `r0 = 0x2fff` at `0x0202c0fc`, `r0 = 0x027fffa8` and `r1 = 0x04000130` at
`0x0202c0ec`, and `lr = 0x0202c240`. So this is the pad reader and it runs once a frame.

**`0x0203cb18` is not the pad reader.** With the right mapping it disassembles as
`push {r4,r5,r6,lr}; mov r6,r0; mov r0,#0; sub lr,r0,#1; str r1,[r6,#0x14]; ... swpb r2,r0,[ip]` — a small function
that stores three arguments into a struct at `+0x14`, `+0x1c`, `+0x24` and swaps bytes at `+0x18`, `+0x44`, `+0x51`.
It never touches `0x04000130`, and an exec breakpoint on it did not fire once in 30 frames of riding.

**Four pad structs, one per system.** An exec breakpoint on `0x0202c130` showed the pad library filling four objects,
20 times in 20 frames each: `0x020c3f74`, `0x021bc558`, `0x021bc588` and `0x02338624`. Each holds held/pressed/released
at `+8`, `+0xc`, `+0x10`. So the game does not have one global pad: each system (skater, menus, camera) owns one.

**Next:** a write breakpoint on one of those `+0xc` words fires from `0x0202c144` with `lr = 0x0202c1dc`, which is the
library itself. The useful breakpoint is a *read* on `+0xc` once per frame: the first non-library reader is that
system's input handler, and its registers point at the skater object.

**The readers, and one that matters (same day).** A read breakpoint on the held word (`+8`) of all four pad objects
gave 31 readers. One object, `0x02338624`, is read by `0x0202c15c` (the d-pad decode) and by a family of reads inside
`0x02052530`. That function is the input-event converter: it takes the d-pad direction, compares it with the last one
at `this+0x104`, and on a change pushes an event into a 16-slot ring at `this+0x100`: index at `+0x100`, slot stride
`0x10`, direction at slot `+0`, and it advances the index with `and r1,r1,#0xf`. The pad pointer lives at `this+0x110`.
That ring is the trick sequence buffer, so `this` sits right next to the skater.

**Next:** exec breakpoint on `0x02052530`, read `r0` (which is `this`) and follow `this` to the skater object, then
watch the fields it writes each frame during a jump.

**The ring owner, found.** Exec breakpoint on `0x02052530` fires once per frame with `r0 = 0x02338764`. That address is a
static object, not heap: nothing in the 4 MB holds a pointer to it. Its fields:

| Offset | Meaning |
|---|---|
| `+0x000..+0x0ff` | the 16-slot input ring itself, 16 bytes a slot |
| `+0x100` | ring write index (was `0xc`) |
| `+0x104` | last d-pad direction, bit per direction |
| `+0x110` | pad object `0x02338624` |
| `+0x114` | pointer to `0x02338638`, a global that held `0xa18`, then `0xa1e` |

The ring is a **member of a bigger object**, not a stand-alone struct. The caller shows it: at `0x0211283c` the code does
`add r0, r4, #0x14c` then `bl 0x02052530`, so the ring is `obj+0x14c` and the object base is `0x02338618`. At the call,
`r4 = 0x02338618`, so the base is known exactly. The object is more than `0x146c` bytes (the code uses
`add r0, r4, #0x1000` then `+0x67c` and `+0x44c`), and `obj+0x28 == 1`, `obj+0x48` is a byte the code tests.

**Correction: `0x02126884` is not a bytecode interpreter.** The live code says otherwise. It pushes six registers, reads
`[r0+0x2f0]` and returns at once when that equals 7, then loops `r2 = 0..0xf` doing `str r1, [r8 + r2*16 + 0x14c]` and
`str r1, [r8 + r2*16 + 0x158]` with `r1 = 0`. That is a **ring clear plus state reset**, once per call, not a
per-frame dispatcher. A breakpoint on it hits **0 times in 3 idle frames and 0 times across a crouch and a jump**, so it
runs only on a state change such as a respawn or a level start. The caller at `0x0211283c` passes `r0 = obj` and
`r1 = [[obj+0x44]] + signed halfword`, which is a routine table lookup, but the callee is a reset, not an interpreter.
Nothing in the object is a scripted motion stream.

## What the object really holds: a 1.3.12 fixed-point pose matrix

A write breakpoint over 4 KB of the object (`register_write(obj, cb, 0x1000)`) shows which code writes which field each
frame. Inside `obj+0x000..0x0ff` the steady writers are:

| Field | Writer |
|---|---|
| `obj+0x084, +0x088, +0x08c` | `0x0210ef54, 0x0210ef60, 0x0210ef6c` |
| `obj+0x090, +0x094, +0x098` | `0x0210ef74, 0x0210ef7c, 0x0210ef84` |
| `obj+0x0c0..+0x0d4` | `0x02004ebc, 0x02004ecc, 0x02004ed4`, `0x020ff478` and friends |
| `obj+0x110` | `0x0210b92c`, `0x021030e0` |
| `obj+0x104` | `0x02108500` (a countdown: 26, 25, 24, 23 while idle) |
| `obj+0x108` | `0x021084e4` (a running timestamp: 6566 while idle, 7716 in the air) |
| `obj+0x144` | `0x02104968` (writes exactly `0x10000`, 1.0 in 16.16, while in the air) |

The values at `+0x084..+0x098` are **1.3.12 fixed point** (4096 = 1.0): idle they read `(0, -4095, 59)` and
`(0, 59, 4096)`, which is a basis vector rotated a tiny bit. In the air they read `(0, -3020, 2766)` and
`(0, 2766, 3021)`. Those are pose angles, not height.

**The two words at `obj+0x09c` and `obj+0x0a0` are the skater's own world position, x and z, in 16.16.** They read
`-132.4` and `212.8`. This was called "probably the camera" for one turn and that was wrong. The test that settled it:
hold the run key and `+0x0a0` climbs steadily; hold back and the climb slows; hold left and `+0x09c` starts moving. A
camera or a clock cannot do all three. `obj+0x0a4` is his height above the ground in 16.16: `0` on the flat, `61191`
(`0.934`) at the top of an ollie.

### The measured numbers (one run, 60 frames a second)

| Quantity | Value | Source in the trace |
|---|---|---|
| Top speed | `0.1519` units a frame (9.1 a second) | `+0x0a0` over 24 frames of the run key, constant to four places |
| Speed build | `0.103` to `0.152` in five frames | the first six frames of the same table |
| Ollie impulse | `0.101` units a frame | first jump frame, `+0x0a4` rose by `6621/65536` |
| Gravity | `0.00578` units a frame per frame | the rise lost exactly `379/65536` on every frame for 21 frames |
| Ollie height | `0.934` units, peak 17.5 frames after the pop | `+0x0a4` reached `61191/65536` |
| Turn rate | `1.756` degrees a frame, at a standstill as well as at speed | heading of travel with left held: a steady `-1.756` at top speed, and the same from a stop (see below) |
| Spin rate in the air | **9.0 degrees a frame** (flat ollie), **6.0 off the quarter pipe** | the game's own trick text: 180 in 20 air frames flat, 180 in 30 off the pipe |

These set `CF.cap`, `CF.pop`, `CF.grav` and the ground turn in `ds/engine/skate3d/source/skate3d.c`, and the ramp lip
launch. See `docs/THPS_REFERENCE.md` section 8.

## Negative result: the skater's motion is not a plain number in main RAM

This was checked, not assumed. The ollie works: a real jump was taken from the tutorial state and photographed at
crouch, release and in the air, so the flight is real. Then the whole 4 MB was dumped every frame for 26 frames across
that jump and searched for a value that rises and falls — the shape of a jump:

- **float:** 181 values moved at all in a useful range; 0 rose and fell smoothly.
- **8.8 fixed (int16), 16.16 fixed and 8.8 fixed (int32):** 0.
- **relaxed air-only test** (higher in the air than before and after, step under 4 units): 0.
- The int16 hits that do exist sit at `0x02657xxx` and are pointer noise that flips between two values.

The DS ARM9 has no float unit, and this engine is script driven, so the skater's height and speed are produced per
frame by the interpreter and handed to the 3D geometry engine. Reading them needs the interpreter, not a memory scan.

**Do not repeat:** scanning main RAM for the skater's position or speed as float, 8.8 or 16.16. It was tried across a
real jump and there is nothing there.

**Do not repeat either:** breaking `0x02126884` for the physics. It is a reset, not a per-frame routine (see above).

## How he was made to ride

The tutorial's `OLLIE 1/3` counter never moved, and the pause menu's SKATE LOUNGE turned out to be a still room with no
skater in it, so the riding state came from neither. **Holding UP on the d-pad while on the flat makes him ride.** The
screenshots `t3` and `t4` show him a long way from where the earlier shots put him, under the bridge and past the brick
wall. Hold UP and he accelerates to the top speed in about six frames and stays there.

## The quarter pipe, measured

The pause menu's VIEW LESSONS lists six lessons: CROUCH AND OLLIE, FLIP TRICKS, GRAB TRICKS, GRIND, MANUAL, SPINE
TRANSFER. **SPINE TRANSFER** loads the skater in front of two real quarter pipes, and its text cards say "some ramps will
send you straight up into the air ... and then come down right on the same ramp" and "these ramps are called quarter
pipes". Each A press advances one card; there are at least two, so tap three or four times. The state after that is
`/tmp/sk8land/spine.dst` (outside the repository).

Holding the run key into a pipe and sampling `obj+0xa4` every frame:

| Frame | `obj+0xa4` | Change |
|---|---|---|
| 113, last frame on the surface | 217308 | +5548 (the ramp still carries him) |
| 114, first frame in the air | 220033 | **+2725 = 0.042 units a frame** |
| 115 | 222379 | +2346 |
| 116 to 121 | 224346 ... 228496 | every step 379 smaller |
| 121, peak | 228496 = **3.487 units** | - |

So: the lip gives back only the speed the surface was already giving (`0.042`, against a flat ollie's `0.101`), and the
height of the air is the ramp's own height (peak `3.62` above the floor of a pipe about `3.4` tall, but only `0.17`
above the lip). A slower arrival on the same pipe left at `0.007`. The air gravity is the same `379/65536` as the ollie.

`ds/engine/skate3d/source/skate3d.c` now launches from a lip at `vy = lastrise`, capped at the measured `0.042`.

## Landing: measured, and it keeps the speed

Ride at the top speed (`0.1519` units a frame), ollie, land, and measure the travel step again: **0.1519 before the jump
and 0.1519 after the landing**. A plain landing on the flat costs nothing. Our engine's `land()` already keeps `spd` for
a plain landing (only a vert landing adds), so nothing was changed for this.

## The spin: three attempts, still not measured

This is the one number that has resisted. What was tried, so nobody repeats it:

1. **Hold R in the air** and watch the pose matrix at `obj+0x88`/`+0x8c` (the sine and cosine pair, 1.3.12): the angle
   turns at `-1.30` degrees a frame and speeds up to `-7.10` over 13 frames. That is a smoothed pose catching up, not a
   rate.
2. **Hold LEFT, then RIGHT, in the air.** Both turn the same matrix the same way (`-1.09` and `-2.57` degrees a frame on
   average), which a spin cannot do. So that matrix is not the board's heading; it is probably the camera settling.
3. **Scan all 4 MB for a counter.** Six idle samples to learn what moves on its own, then eleven samples while holding
   LEFT in the air, keeping only words that step by the same amount every frame and do not move when idle. **Three hits,
   all the same word copied around: the vertical speed, stepping `-379` a frame.** No angle counter exists in main RAM.

So the spin is applied straight into the pose or the geometry each frame and never stored as a number.

### The pose writer, broken: it carries no yaw

`0x0210ef54` is **not a function entry**. It is the middle of a routine that starts at `0x0210eecc`, and the real builder
is `0x01ffc26c`, which lives in the ARM9 instruction cache. The routine takes a destination in `r0`, a source vector in
`r1` and a second vector in `r2`, and writes two 3-word basis vectors into the destination.

A breakpoint on `0x0210ef54` fires **208 times in 8 frames** for the whole scene, and only twice a frame for the skater.
Those two calls are:

| Caller | Destination | Source vector |
|---|---|---|
| `0x0210b5b4` | `obj+0x78` | `obj+0x84` |
| `0x020ff468` | `obj+0xb4` | `obj+0xc0` and `obj+0xcc` |

The caller at `0x0210b580` stores the position first (`obj+0x9c`, `+0xa0`, `+0xa4`) and then builds the basis. The source
vectors read `(0, 59, 4096)` on the flat and `(0, 2766, 3021)`, `(0, 734, 4030)`, `(0, 1033, 3963)` in the air: **the x
part is always zero**. A basis built from a vector with no x part can only pitch and roll. It cannot yaw.

So the skater's pose in the actor object has no heading in it at all, and the yaw seen on screen is applied further down,
by the renderer or the camera. That is why every scan for an angle fails: the number is not in the actor.

**What was tried after that, and failed:** a read breakpoint on `obj+0x78` (only two readers, both inside the same actor
code, so no renderer reads it from main RAM); a sin/cos pair scan over the 4 MB (`249` pairs, none turning at the spin
rate); the same scan over the high region `0x027c0000`-`0x027fffff` (`0` pairs, `0` constant-step words); and two
screen-based methods (whole-frame rotation matching, and sprite rotation matching), which both read about `0` degrees a
frame because a 3D model turning changes shape, not 2D orientation.

**The one visual fact:** in the four screenshots `L0`-`L3`, taken 4 frames apart with LEFT held in the air, the board goes
from pointing away to pointing sideways - roughly 90 degrees in 8 frames, about 11 degrees a frame. That is an eyeball
estimate from the pictures, not a measurement, and it is not used anywhere in the engine.

**The next step, tried: the geometry FIFO.** Result below.

### The FIFO break, and the render node it found

A write breakpoint on the geometry FIFO port `0x04000400` **does fire** - 206,617 times in 4 frames. But it does not
catch the matrix commands. The code at `0x01ff9450` programs **DMA3** and the FIFO is fed by that DMA:

```
0x01ff94a0  ldr r0, [r6, #8]      ; a scene struct
0x01ff94a4  ldr r1, [r0, #0x4c]   ; display list offset
0x01ff94a8  ldr r3, [r0, #0x50]   ; display list length
0x01ff94bc  mov r0, #0x3c00000
0x01ff94c0  rsb r0, r0, #0        ; DMA control word
0x01ff94c4  str r1, [r2]          ; source
0x01ff94cc  str r1, [r2, #4]      ; destination
0x01ff94d0  orr r0, r0, r3, lsr #2
0x01ff94d4  str r0, [r2, #8]      ; count
```

So the bytes we caught are the flush writes, not the command stream, and the command values are not in the registers at
that point. The matrix payload cannot be read this way.

**What the break did find: the skater's render node, and its layout.** Every FIFO flush carries the node pointer in `r4`,
and the two skater nodes are **`0x232d01c`** and **`0x232d054`**, 0x38 bytes apart, written twice a frame. Their layout
is:

| Words | Meaning |
|---|---|
| `+0x00` to `+0x20` | 3x3 basis, 9 words, 1.3.12, each row of norm 4096 |
| `+0x24` to `+0x2c` | position, 16.16: x, z, height |

These are the words that carry the skater's position, and they match `obj+0x9c`, `obj+0xa0`, `obj+0xa4` exactly. The
window at `0x232a680` is a second copy of the same node, so the scene holds the skater twice.

**The basis tilts but does not yaw, and that is the answer to the spin.** Sampling the node every frame with LEFT held in
the air:

| Word | First frame | Frame 13 | Change |
|---|---|---|---|
| row0 x | -4096 | -3497 | cos goes 1.000 to 0.854 |
| row0 y | 0 | 891 | 0.000 to 0.218 |
| row0 z | 0 | -354 | 0.000 to -0.086 |
| row2 x | 0 | -465 | -0.114 |
| row2 z | 4096 | 3981 | 0.972 |

Row 0 swings 31 degrees in 13 frames (about 2.4 a frame) but its **y** component moves too, so this is a roll and pitch,
not a heading change. Row 2, the axis that would carry a heading, moves only 6.7 degrees in 13 frames (about 0.5 a
frame). A spin of the whole model would move both rows in the x-z plane with y unchanged. Neither does.

So the model matrix carries **no yaw**, exactly like the actor's pose basis. The visible spin is not a rotation of the
root transform - it has to come from the skeleton animation, which is a separate data stream. That is why no angle exists
in RAM, why no sin/cos pair turns at the spin rate, and why the screen does not rotate.

**What this does not prove:** that the spin is animation-driven. It proves the root transform and the render node both
lack a yaw. To settle it, the skeleton pose (the bone chain under this node, reached from `[r0,#0x4c]` in the DMA setup)
has to be read, and that is a bigger job than one break.

### The game's own spin number: it names the trick

No internals needed. Ollie on the flat, hold LEFT for the air, land, and the game names the trick and scores it. The
trick line sits at the **bottom of the top screen**, about `y 168`-`190`: the degrees at `x 8`-`45`, the score at
`x 120`-`140`.

| Trial | LEFT held | Air frames | Award | Score |
|---|---|---|---|---|
| 1 to 3, tutorial flat | the whole air | 35, 35, 35 | **180 degrees** | **75** |
| `spin2.py 15` | 15 frames (13 in the air) | 34 | nothing | - |
| `spin2.py 17` | 17 frames (15 in the air) | 34 | nothing | - |
| `spin2.py 19` | 19 frames (17 in the air) | 34 | nothing | - |
| `spin2.py 21`, twice | 21 frames (19 in the air) | 35, 35 | nothing | - |
| `spin2.py 22`, three times | 22 frames (20 in the air) | 34 to 35 | **180 degrees** | **75** |

The ollie is the measured one: peak `61191` = `0.934` units, 35 frames off the ground, and the takeoff is 2 frames after
the B release, so 22 frames of LEFT is 20 frames of air.

**The rate: 9.0 degrees a frame.** The award turns on between 21 and 22 frames of LEFT, so the model reaches 180 degrees
in exactly **20 frames of air**: `180 / 20 =` **9.0 degrees a frame**. One frame either side gives 9.5 and 8.6, so the
number is 9.0 to one decimal place. Both sides of the boundary were run twice and gave the same answer both times.

**Holding LEFT for the whole 35-frame air still names it 180.** So the game does not keep counting past the spin it
awards, which is why the earlier `180 / 35 = 5.1` reading was too low.

**What this settles for the engine.** Our air spin is 7 degrees a frame (`yaw -= sdir * (vert ? 6 : 7 + SV.st[4])`). The
real game is 9.0, so the engine is 22 per cent slow; the holding value `SV.st[4]` is what to raise.

### The bone chain: every rotation basis in memory, read

The spin has to live below the pose basis and the render node, so the whole machine was searched for a rotating basis. A
bone matrix is a 3x3 whose rows are orthonormal; the test finds every 9-word window in main RAM with each row's norm near
4096 and near-zero dot products between rows.

| Where | Bases found | Fastest basis during a spin |
|---|---|---|
| Main RAM, 4 MB | **1,463** | 2.90 degrees a frame |
| High region `0x027c0000`-`0x02800000` | **0** | - |

The high-region test was scale free (equal row lengths, small dots) so a 1.19 or 4.12 matrix would also have been caught.
Nothing was found there at all.

Of the 1,463 in main RAM, the two fastest are **`0x2338690`** and **`0x23386cc`** - which are `obj+0x78` and `obj+0xb4`,
the two pose bases already known. The rest are static geometry. The best of them turns 2.90 degrees a frame, which is the
lean measured earlier, not a 9 degree spin.

**So the bone chain is not in memory as rotation matrices.** Whatever carries the 9 degree spin is built straight into
the display list that DMA3 sends to the geometry engine, and it never exists as a readable basis. That is why four
separate scans for a spin angle came up empty.

### The stair bank in the GRIND lesson, measured

The GRIND lesson (`/tmp/sk8land/grind.dst`, then `/tmp/sk8land/k.dst`) has a wide stepped bank. A sweep of eight headings
from `k.dst`, 400 frames each, found one launch: turn LEFT for 26 frames (45 degrees at the measured 1.756 a frame), then
hold UP. He leaves the flat at frame 284. Sampling `obj+0xa4`, `obj+0x9c` and `obj+0xa0` every frame gave:

| Frame | `obj+0xa4` | Change | Travel step |
|---|---|---|---|
| 276 to 283 | 0 | 0 | 0.1002 |
| 284 | 1899 | +1899 | 0.1002 |
| 285 to 294 | 4667 ... 29581 | **+2768 every frame = 0.0422** | 0.0891 |
| 295 to 305 | 34028 ... 81554 | +4447, then 4973 falling by 49 | 0.0769 down to 0.0556 |
| 306 to 315 | 86374 ... 131249 | +4820, then 5386 falling by 100 | 0.0486 down to 0.0224 |
| 316 to 331 | 136158 ... **167595 = 2.557** | +4909, then 4223 falling by 306 | 0.0092 |
| 332 to 339 | 167512 ... 158356 | -83, -390, -696, -1002 ... | 0.0092 |

The screenshots `kick283`, `kick290`, `kick300` and `kick310` show the surface: a wide stepped bank with horizontal slats,
not a small kicker with a lip. The collision is smooth even though the art is stepped.

- **Slope 25 degrees.** It lifts him `0.0422` a frame while he travels `0.0891`, so `0.474`. That is the same rise the
  quarter pipe lip gives (`0.0416`), so one number covers a ramp surface.
- **Climbing costs speed.** `0.1002` on the flat, `0.0891` on the slope, `0.0092` at the top. Our engine keeps the speed.
- **The fall is `306/65536` a frame per frame**, against `379` for the flat ollie and the quarter pipe. Two numbers for
  gravity in one game, so `CF.grav = 0.0058` stays and neither is exact.
- **Peak 2.557 units**, 36 frames after the bank starts lifting him.

**No small kicker was found.** The two lessons reachable from the pause menu (OLLIE, SPINE TRANSFER) and the GRIND lesson
were swept; the only launch surfaces are the quarter pipes and this bank. A wedge with an angled lip is still unmeasured,
so `XWedge.lv` keeps its authored value.

### The spin off the quarter pipe: 6.0 degrees a frame, not 9.0

The same trick-name method works on the pipe, and it gives a different answer. Two facts had to be found first.

- **The skater object is still `0x2338618` in the lesson**, but only after the text cards are cleared: four taps of A
  (8 frames held, 30 apart). Before that the pad is ignored and the object does not move.
- **Riding up a pipe and coming back down scores nothing.** The air has to be made with B at the lip: pressed on frame
  112 from the state, held 10 frames. That gives a peak of 6.09 units against 3.39 for the ride up, and the skater spins.

Then the game names the spin (bottom-left of the top screen, `y` about 166-192):

| LEFT held from takeoff | What the game shows | Score |
|---|---|---|
| 16 frames | **180 degrees**, at air frame 76 | 0 (the lesson keeps the total at 0) |
| 29 frames | 180 degrees, at air frame 76 | 0 |
| 30 frames and longer | **180 degrees in the air**, at air frame 32 | 0 |
| 52 frames and longer | **360 degrees** ("FS 360") | **50** |

The timing decides it:

- With LEFT (or RIGHT - both give the same frames) held for the whole 85-frame air, the text reads **180 at air frame
  32** and **360 at air frame 60**. That is 28 frames between the two labels.
- The label appears about 2 frames after the model passes the step, so 180 is passed at air frame 30 and 360 at 60.
  `180 / 30 =` **6.0**, and `360 / 60 =` 6.0. The two agree.
- The smallest hold that earns the label confirms it: 29 frames of LEFT is not enough, 30 is. `180 / 30 = 6.0`.

**On the flat the same method gives 9.0** (180 degrees in 20 air frames, hold 22 but not 21). So the spin off a
quarter pipe turns at **two thirds of the flat rate**: 6.0 against 9.0 degrees a frame. That is the same split our
engine carried (`vert ? 6 : 7`): the vert value 6 is right, and the flat value 7 was 22 per cent slow. The engine now uses
`vert ? 6 : 9.0f + SV.st[4]`.

**What is not exact.** The trick text steps in 180 degrees and holds each label for a while (the 180 label stayed 28
frames), so the rate can be read only to about plus or minus 0.5 degrees a frame. The lesson also keeps the total score
display at 0; the 50 is the trick's own points line, the same place the flat ollie's 75 sits.

Probes: `spin_vert18.py` (the label timing, LEFT or RIGHT), `spin_vert19.py` (the hold sweep at air frame 76).

### The ground turn: 1.755 degrees a frame, standing still as well as rolling

The turn is read off the two 16.16 position words, so the only thing that can move is the skater himself. Rolling first:
hold the run key 60 frames, then keep it and hold LEFT; each frame's travel heading steps by

| Frames of the roll | Heading step a frame |
|---|---|
| 20 frames in a row, at speed | `-1.751`, `-1.755`, `-1.745`, `-1.764`, `-1.761` ... mean **-1.756** |

The same leaves the board turning at one rate whatever its speed, and RIGHT mirrors it.

From a standstill, the turn has to be frozen before it can be measured: hold LEFT for N frames at rest, release it,
then press the run key and read the heading of the straight run that follows.

| LEFT held at rest | Heading reached | Step from the run before |
|---|---|---|
| 30 frames | -59.15 degrees | - |
| 40 frames | -76.33 | **-1.72 a frame** |
| 50 frames | -93.85 | **-1.75 a frame** |
| 60 frames | -113.09 | -1.92 (he has reached the ramp: height 1.997) |
| 70 frames | -140.26 | -2.72 (on the pipe: height 2.285) |

The three frames 30 to 50 fit one line: heading = `-6.3 - 1.752 * N`, so **the still turn is 1.75 degrees a frame**, the
same as the rolling turn. The last two rows climb the quarter pipe, so they are not a turn rate. The 20-frame run is left
out because the pipe blocks the ride from that heading (he moved 0.079 units).

**So the ground turn needs no speed curve**: one rate, 1.75-1.76 a frame, from a stop to top speed. Our engine's
`yaw -= dirx * 1.76f` is right as it stands. Probes: `turn3.py` does both halves; `turn1.py` and `turn2.py` were the
scratch runs that found the pipe in the way.

## Still open

- Whether a hip or spine transfer uses the same rate again as the air spin (not measured).
- A measured **kicker** (a wedge with an angled lip): only the quarter pipe has been measured, and the wedge kickers in
  our levels still use their authored `XWedge.lv`.
- Nothing has been measured about brushing a wall, the pump on a transition, or the ollie stat's effect.

## The hunt as it stands (second pass, same day)

**The harness works and is cheap.** `reach_game.py` reaches the level, `pg.py` saves and loads a DeSmuME savestate
(`game1.dst`, 11.5 MB, kept in `/tmp/sk8land`), and a run now costs half a second instead of two minutes. `hunt.py`
and the scan snippets drive the pad and dump the 4 MB of main RAM.

**The tutorial gates the skater.** On arrival the pad does almost nothing: holding UP moves him nowhere while the
lesson is open. Six ollies (hold B, release, wait) close the lesson, and only then does he ride. A real trick was
seen scoring on screen: **NO COMPLY 120**. So the ollie and the trick scoring both work in the emulator.

**Code facts found (these are solid and reusable):**

- The pad poller is ARM code at `0x0202c0ec`. It reads the key register `0x04000130` and copies it to `0x027fffa8`.
- The board then decodes the pad into a struct at `0x027e3f18` (ARM code near `0x020281c8`).
- `0x02028154` is the key-map lookup: it tests bits `0x10/0x20/0x80/0x40` and returns a pointer from a table.
- The emulator binding can set read, write and exec breakpoints and read the ARM9 registers, so from here the hunt
  can follow the code to the skater struct instead of guessing at addresses.

**Negative results, so nobody repeats them:** the skater's height did not turn up as a 32-bit float, as a 20.12 or
16.16 or 8.8 fixed point, as a 16-bit value, or as a double, using five filters: constant then rising then falling,
strictly rising for six samples then strictly falling, return to the start value, linear motion while riding, and
amplitude inside a jump-sized range. Every match was a audio or streaming buffer (the `0x232xxxx` and `0x20ba3xx`
blocks change every frame and hold speech sound data).

**So there are still no numbers from this game.** No lip height, no air height, no landing behaviour. The ramps in
`skate3d.c` are unchanged, because a number that was not measured is the placeholder the handoff warns about.

**The numbers hunt has started but has produced nothing yet.** A first scan of the 4 MB of main RAM found a
cluster of floats that change while the skater rides, but a second run showed the same addresses holding
different data, because the game's heap moves between runs. So the next pass has to work from a DeSmuME
savestate, which keeps the memory layout identical, or from a copy of the game's own struct found by pointer,
not by address.

The ROM stays in `/tmp/sk8land` on the machine that ran the extraction. It is **not** in this repository, no
extracted game data is in it, and none of it is committed.

## Read this first: there are no numbers in it

The handoff says so itself, in its status table: the ROM is unpacked and the archive format is solved, but
**no physics values have been extracted**. Gravity, vert ramp geometry, the ollie impulse, spin rates, balance
rates, top speed and acceleration are all still "NOT FOUND YET". The only numbers in the file are addresses,
file sizes and overlay sizes.

So this document is **not** a source of Sk8land physics, and nothing that claims to be "Sk8land physics" may be
shipped into the kit on the back of it. That is its own warning: "Do not ship any Sk8land physics preset into
the kit until real values are pulled, otherwise it is a placeholder."

The ROM is not in this repository and must not be added (copyright). `extract_sk8land.py` needs the owner's own
`Tony Hawk's American Sk8land (USA).nds` to produce anything.

## What it does give us, and what we did with it

1. **The skater state list.** The ov11 overlay names the engine's states: Vert, Bail, Flip, Grind, Z Air, Plant,
   Spine, Natas, Ground, Talkin, Cheerin', Standing, Wallplant, Air off Vert, Vert to Ground, Vert Transition,
   Bail Frozen, Bail After Plant. That is a real state machine, and it separates "Air off Vert" from "Vert to
   Ground" and "Vert Transition" — the three moves our own code only has as flags (`air`, `vert`,
   `vturn_done`).
2. **A camera that is tuned per state.** The camera labels sit in the same overlay: Pos X/Y/Z, Look X/Y/Z,
   Pos Max, Look Max, Pos Accel, Look Accel, Pos vOff, Look vOff, Pos vertOffset, Look vertOffset, Up interp,
   Vert delay, Level Out, plus a `Vert`/`Ground`/`Grind`/`Bail` state axis. So the game does not run one follow
   camera: it runs one set of numbers per state.
3. **Confirmation of three balance meters.** The cheat menu carries Manual Balance, Rail Balance and Lip
   Balance, which is the same split we put into `skate3d.c` on 12 December.
4. **The trick names to aim at.** Acid drop, HIP TRANSFER, SPINE TRANSFER, FAKIE OLLIE, NOLLIE, Boneless,
   No Comply, WalliePlant, WALLIE. We have the ollie, nollie, boneless, no comply, wallie and wallie plant.
   Acid drop, hip transfer and spine transfer are missing.
5. **Fixed point note.** Likely 20.12 (0x1000 = 1.0), unconfirmed. Useful only once a value is found.

## What we changed because of it

`skate3d.c` had one camera: 5.5 m back, 3.2 m up, 6 % of the turn a frame, no matter what the skater was doing.
It now has a state table, one row per state, the way the Sk8land camera does:

| State | Distance | Height | Turn a frame | Look-at above the skater |
|---|---|---|---|---|
| Ground | 5.5 m | 3.2 m | 6.0 % | 1.00 m |
| Vert air | 6.4 m | 3.6 m | hold | 1.30 m |
| Grind | 4.6 m | 2.7 m | 10.0 % | 0.85 m |
| Bail | 6.4 m | 3.6 m | 3.0 % | 1.00 m |
| Small air | 5.6 m | 3.3 m | hold | 1.10 m |

The values are ours, taken from [docs/THPS_REFERENCE.md](../../THPS_REFERENCE.md); the per-state idea and the
state list come from this handoff. In the air the view still holds its heading, so a spin does not spin the
screen.

Measured in DeSmuME on the build `141d5451`, with the heading 90 degrees away from the camera heading:

| State | Camera heading after 3 frames |
|---|---|
| Ground | 15.25 degrees (6 % a frame) |
| Grind | 24.39 degrees (10 % a frame) |
| Bail | 5.32 degrees (3 % a frame) |
| Air | not measurable: the probe's skater landed or flipped its heading inside the test |

## How to get the real numbers (the handoff's own route)

The fast route is a memory search in an emulator with the owner's ROM: find the skater's Y position and Y
velocity, log the change per frame in free fall for gravity, catch the velocity on the take-off frame for the
ollie, hold forward on the flat for top speed, hold a spin for the spin rate. The slow route is Ghidra on
`arm9.bin` at base `0x02000000`, cross-referencing the "Phobos Gravity" label and the state labels.

Both need the ROM on the machine that does the work. Nothing in this repository may hold it.
