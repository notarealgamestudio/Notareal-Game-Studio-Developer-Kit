# Transformers: Autobots (DS): the open-world camera and world streaming

Research note, 12 December 2026. The owner sent this ROM as the reference for the open world in Tony Soprano DS: how a
free-roaming DS game places the camera behind the player and how it streams the world. This note says what was measured
in a running copy, what the cartridge contains, and — plainly — what could not be measured yet.

**The ROM is copyrighted game data.** It stays outside the repository, at `/tmp/tf/out/1161 - Transformers - Autobots
(U)(XenoPhobia).nds`, and so does the ARM9 pulled out of it (`/tmp/tf/arm9.bin`). No game data is committed here. Only
the scripts and the numbers are.

## What the file is

| Fact | Value | How it was read |
|---|---|---|
| Internal name | `TRANSFORMERS` | cartridge header at `0x00` |
| Game code | **AFZE** | header `0x0c` |
| Serial | `NTR-AFZE-USA` | DeSmuME boot log |
| Size | 67,108,864 bytes (64 MB) | file length |
| ARM9 ROM offset | `0x4000` | header `0x20` |
| ARM9 entry | `0x02000800` | header `0x24` |
| ARM9 RAM address | `0x02000000` | header `0x28` |
| ARM9 size | `0xa3dd8` = 671,192 bytes | header `0x2c` |
| Save device | 4 Kbit | DeSmuME boot log (`BackupDevice: size = 4 Kbit`) |
| Emulator CPU mode | Interpreter | DeSmuME boot log; this is why every run here is slow |

The ARM9 image is not compressed: it is plain ARM code and starts `ffdeffe7 ffdeffe7`. The mapping rule is the same as
in `docs/research/sk8land/README.md`: **file offset = RAM address − 0x02000000**.

## Getting into the game, and the proof

The boot is long: legal screen, Activision, Hasbro, Vicarious Visions, Vicarious Visions Alchemy, then the title menu
(**START GAME / ALLSPARK WARS / MULTIPLAYER / OPTIONS**) at about frame 700. `START GAME` goes through a name entry
(the default name `AAAAAA` is accepted with A) and then loads the first open-world area, with Ironhide standing in a
city plaza under the caption "THE LOCALS CALL IT EARTH, KID."

Screenshots taken here, outside the repository: `/tmp/tf/n2.png` (title menu), `/tmp/tf/g1.png` (in the plaza),
`/tmp/tf/walk1.png` and `/tmp/tf/fp1.png` (after walking; the camera has moved up the plaza and the buildings have
shifted, so the character really does travel). A savestate of the plaza is `/tmp/tf/play.dst`; a rerun costs about two
seconds.

Driving it: `A` advances every screen. Holding the d-pad **UP** walks the character forward, and the camera follows.

## The pad library, found and mapped

This was needed because every later step goes through the input. All addresses are RAM addresses in the ARM9 image.

| Address | What it does |
|---|---|
| `0x020268c0` | **the pad reader.** `ldr r1,[pc,#0x48]` loads the literal `0x04000130`; it reads that and a shared mirror (`0x020268c8`), ORs them, then `eor`/`and` with the mask from the literal at `0x02026914`, and returns the key word in `r0`. Called once a frame. |
| `0x0202696c` | **pad update wrapper.** Loads the device vtable from `[r0]`, calls `[vtable]` (which lands in `0x020268c0`), then dead-zones up+down (`0x30`) and left+right (`0xc0`) at `0x02026984`–`0x02026998`, then stores the result. |
| `0x02026920` | **pad store.** `[r0+8]` = held, `[r0+0x14]` = pressed, `[r0+0x18]` = released, `[r0+0x10]` = the other edge; the byte at `[r0+0xc]` picks which of the two held buffers at `[r0+4]`/`[r0+8]` is inverted. |
| `0x0202d5c8` | **input copy helper.** `ldr r1,[r1]` then copies 12 bytes from `[r1]+0x14` to the pointer in `r0`. |
| `0x0200ba84` area | a second hardware reader (touch/other registers at `+0x94`…`+0xac` of some device struct), not the button pad. |

Two pad structs are refreshed every frame, which is how the game keeps menu input and game input apart:

| Pad struct | Updated from |
|---|---|
| `0x02174460` | `0x020b8d24` |
| `0x020ab6b4` | `0x02000c8c` |

The input copy helper is called from `0x020d1a38` and `0x020d1a98` with destinations `0x027e2dbc` and `0x027e2da4`. Those
destinations are **not in main RAM** (`0x02000000`–`0x023fffff`), so the game keeps its per-frame input in the high
region at `0x027e2xxx`, next to the shared key mirror. That matters for anyone reading input state later: a scan of the
4 MB of main RAM will not find it.

**The high region is readable and it is not empty.** `0x027c0000`–`0x027fffff` holds 77,449 non-zero bytes. The two words
at `0x027e2dbc` read `36331096` (`0x022a6b58`) and `36330860` (`0x022a6b2c`) both idle and with UP held, so the copy
destination does not hold the key word. The two objects those numbers point at were then read directly:
`0x022a6b2c` = `(1, 67048445, 27278, ...)` and `0x022a6b58` = `(117979666, 5117, 117979344, ...)`, **identical idle and
with UP held**, and a read breakpoint on their first four words fired **0 times in 6 frames**. So they are not the input
state either; that idea is dead. The real per-frame input word is still not located.

**A DTCM caution.** No steadily moving word was found in the high region while walking either (0 hits over six
samples). Reads there work but are slow, so a scan of it costs far more per frame than a main-RAM scan.

## World streaming: what one frame rewrites

Measured by dumping main RAM twice, one frame apart, and taking the changed bytes (`stream_probe.py`):

| Situation | Bytes rewritten in one frame | Longest contiguous run |
|---|---|---|
| Standing still | 3,157 | 269 bytes at `0x0215713d`, 180 bytes at `0x02157060` |
| Walking | 1,929 – 3,998 | 69 bytes at `0x022c84b8`; 63 bytes at `0x022c843c` |

So in the plaza the game rewrites **about 2 to 4 KB a frame**, and never in one big block: the largest single run seen
was **269 bytes**. Most of the churn sits in `0x0215xxxx` (render buffers) and `0x022cxxxx`/`0x022exxxx` (per-object
records). Standing still is not quiet: about 10,000 words differ across 20 frames, so the world animates and is
re-transformed continuously.

**Not measured:** the size of one streamed block of the world, and the draw distance. No single large block load (a
burst of tens of KB in one frame) appeared during the walking done here, so either this plaza is already fully resident
or the loader spreads a block over many frames. Catching a block load needs a longer walk into a new area, watching for
a spike, which was outside the time available for this pass.

## Second pass: the pad route, and the finding that the world moves

This pass copied the route that found the skater in Proving Ground: put a read breakpoint on the pad struct and follow
the reader to the object that owns the player. It did not reach the player, but it did settle how this engine stores
position, which matters more for the open-world rebuild.

**The held word is only read by the library.** A read breakpoint on `+8` of both pad structs fires only at `0x02026930`
(inside the wrapper, `lr 0x020269a4`). So the gameplay code reads another word or a copy.

**The other words, and their readers** (`cam2.py`):

| Pad | Word | Reader | Registers |
|---|---|---|---|
| `0x020ab6b4` (gameplay) | `+0x18` | `0x02036144` | `r4 0x0228cc80`, `r5 0x0228cacc` |
| `0x020ab6b4` (gameplay) | `+0x18` | `0x020d95c0` | `r4 0x0216fcf8`, `r5 0x022445ec` |
| `0x02174460` (menu) | `+0x10` | `0x020e2f48`, `0x020e3038`, `0x020e31a0`, `0x020e3ae0`, `0x020e3b1c` | `r0 0x0217445c` |
| `0x02174460` (menu) | `+0x10` | `0x0202d5dc` (the copy helper) | `r3 0x027e2dbc` / `0x027e2da4` |

**None of those objects holds the player.** `cam5.py` and `cam6.py` applied a walk-only filter to every object those
readers carry (`0x02209ae4`, `0x022cfa90`, `0x021714d4`, `0x0228cc80`, `0x0228cacc`, `0x022445ec`, `0x0216fcf8`,
`0x020ab3e4`, `0x021740a4`) and found **no field that changes only while walking**. The walk is real: two screenshots
`/tmp/tf/cam_a.png` and `/tmp/tf/cam_b.png` differ by 18,932 pixels and the camera has visibly moved up the plaza.

**There is no position ramp anywhere.** `cam10.py` sampled the whole 4 MB five times, ten frames apart, while walking:

- monotone 32-bit ramps with a step between 40 and 200,000: **0**;
- monotone 16-bit ramps: **615**, and every one tested (`0x22cfe90`, `0x2156244`, `0x22e34d4`, `0x226bbd8`, `0x22eb92c`)
  **keeps ramping when the character stops**, so they are clocks, not places;
- the same scan over the high region `0x027c0000`-`0x027fffff`, float and fixed: **0**.

So the player does not move through a stored coordinate. **The world is re-transformed under a player that stays put**,
which is exactly what the first pass saw from the other side (about 10,000 words rewritten per 20 frames standing still).
That is the single most useful fact here for the ICW open world: it is how a DS game avoids 16-bit vertex wrap on a
large map, and it means a camera in this engine is a **fixed rig**, not a moving object.

## The renderer: where the camera would have to be

`cam7.py`-`cam16.py` went after the 3D engine instead of the player.

- The geometry port `0x04000400` is written by **DMA**, not by a store, so the command words never sit in a register.
- The transfer is started from code in the instruction cache at `0x01ff9b88`. That code reads a context pointer from
  `r7`, takes the display list from `[ctx+0x4c]` and its length from `[ctx+0x50]`, and programs DMA3.
- The context is **`0x022909fc`**. Its display list is embedded at `ctx+0x1b0` = **`0x02290bac`**, 2,247 words.
- The list is **not a plain GX command stream**: a byte-by-byte parse with the standard command lengths stops at byte 5
  on an unknown opcode `0x00`, and a word-by-word parse does not line up either. The instruction-cache code expands it
  into FIFO words, so decoding it needs that expander, not the GX table.
- The four structs the context points at (`0x02097498`, `0x020afbc0`, `0x02290b38`, `0x02251b40`) are a resource table,
  packed data and the list header. **None of them is a camera.**

## The follow camera: what was tried, and why there is no number yet

The camera is visible on screen — it sits behind and above Ironhide, and it moves with him — but **no camera number was
measured**, so none is claimed. The attempts, written down so the next pass does not repeat them:

1. **Steady-value scan while walking.** Eight frames of walking, both as float (step 0.002–0.5) and as 16.16 fixed
   point (step 1–0x4000), requiring the same sign on every frame. **0 float hits, 2 fixed hits**, and both were frame
   counters (`0x020ab6fc`, `0x023ffc3c`, +1 a frame).
2. **Walk-only scan.** Take three snapshots standing still to learn what animates on its own, then keep only words that
   change while walking. That leaves 1,046 words over 8 frames and 3,379 over 40 frames — but **none of them ramps**:
   every one jumps to a new value and holds it, which is what a buffer refill looks like, not a position.
3. **Turn in place.** Holding LEFT for 20 frames changed 2,248 words but left **no** steadily climbing number, so the
   heading is not stored as a plain angle, or the d-pad does not steer the character in place (a strafe). Which of the
   two it is has not been established.
4. **Page histogram of the walk-only words.** The busiest pages (`0x02158000` and up) hold vertex data: the values
   freeze after one frame and repeat, so they are a render buffer, not a camera.
5. **Reading the GX directly.** The bindings expose no GPU or matrix state (`dir(emu)` has no matrix entry), so the
   view matrix cannot be read from the emulator; it would have to be caught in the FIFO writes to `0x04000400`.

**Why this failed where Proving Ground succeeded.** In Proving Ground the way in was the trick-input ring: the pad
object led to one object that owned it, and that object held the skater's position at `+0x9c`/`+0xa0`. Here the input
copy destinations are in the high region `0x027e2xxx`, and the two pad structs are read by code that has not been
followed to a player object yet.

**The next step, in order of cost** (updated after the second pass - the first two of the old list are now known to be
dead ends, because there is no player position to find):

1. **Break the display-list builder, not the player.** The list at `0x02290bac` is filled by the code that calls
   `0x01ff9b88`; walk one frame up from there to the function that writes `ctx+0x1b0`. That function is the scene
   submit, and the camera is one of its arguments.
2. **Find the view matrix as a constant.** Because the world moves under a fixed player, the camera rig is fixed: its
   distance, height and pitch are constants in the code or in a static struct. Search the ARM9 for the code that builds
   a 4x4 from a look-at (a cross product and a normalise) and read its literals.
3. **Decode the list with the expander.** Disassemble the instruction-cache routine at `0x01ff9a40`-`0x01ff9b88` to
   learn the list format, then read the matrices out of it directly. That gives the view matrix, and the camera position
   is its translation.

## Scripts here

| File | What it does |
|---|---|
| `tf.py` | the harness: boot, `cycle`, `tap`, `touch`, `shot`, `save`, `raw`, `w`/`i` |
| `extract.py` | pulls the ARM9 out of the cartridge to `/tmp/tf/arm9.bin` and finds the `0x04000130` literals |
| `find_player.py` | steady-value scan, float and 16.16, while walking |
| `probe2.py` | biggest float and fixed-point changes over a long walk, with neighbours |
| `probe3.py` | adjacent pairs that move together (an x/z guess) |
| `probe4.py` | walk-only words, 8-frame walk |
| `probe5.py` | walk-only words, 40-frame walk, with a pixel-difference check that the player moved |
| `probe6.py` | 4 KB page histogram of the walk-only words |
| `turn_probe.py` | turn in place and look for a heading |
| `stream_probe.py` | bytes rewritten per frame, and the longest contiguous run |
| `cam1.py` | read breakpoint on the pad held word (`+8`) of both structs |
| `cam2.py` | read breakpoints on every other pad word, to find the gameplay readers |
| `cam3.py` | who calls those readers, and the objects in their registers |
| `cam4.py`-`cam6.py` | steady-ramp and walk-only filters over those objects |
| `cam7.py` | first writes to the geometry port, to learn how it is fed |
| `cam8.py`, `cam9.py` | read the DMA registers, then catch the display list at the moment the transfer starts |
| `cam10.py` | monotone 32-bit and 16-bit ramp scan of the 4 MB while walking |
| `cam11.py` | the same scan over the high region `0x027c0000`-`0x027fffff` |
| `cam12.py` | walk, then stop, to tell a position from a clock |
| `cam13.py` | attempt to parse the display list as a GX command stream (fails, see above) |
| `cam14.py` | disassembly of the DMA submit path in the instruction cache |
| `cam15.py` | the render context `0x022909fc` and its embedded display list |
| `cam16.py` | the four structs the render context points at |

## What is not verified

- **No camera number at all**: no distance, height, pitch, lag, turn rate, or lift in a fast move or a jump. The camera
  is visible and behaves like a normal trailing camera on screen; that is all that can be said. Two passes and sixteen
  probes have not produced one number.
- **No world streaming block size and no draw distance.**
- **No player position**, and after the second pass that is now explained rather than a gap: the world is re-transformed
  under a player that does not move, so there is no player coordinate to find. What is still missing is the *world*
  transform, which is rebuilt every frame and therefore is not a ramp either.
- **The display list format is unknown.** It is not the standard GX command stream, so the matrices inside it cannot be
  read yet.
- The claim that `0x020268c0` is the only button reader rests on the two `0x04000130` literals in the image and one
  exec breakpoint from `0x0202696c`; the ARM7 side of the input path was not examined.
- The game ran on the emulator's interpreter here, so long runs were slow; a run of hundreds of frames for streaming was
  not done.
