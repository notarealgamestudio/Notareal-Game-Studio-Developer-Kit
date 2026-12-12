# Transformers: Autobots (DS): the usable data for a 3D open world, second extraction pass

Research note, 12 December 2026. Third pass on this ROM. The two earlier passes are in
[README.md](README.md); this note does not repeat them except where a number here replaces one there. Every number has
the address and the command that produced it. **The ROM and every byte pulled out of it stay in `/tmp`; nothing from the
cartridge is committed.**

The question this pass answers: what does a finished DS open world tell our engine about splitting a world, moving a
character through it, driving a camera, and paying for the streamed data?

## 1. Where the world data lives: the cartridge has 19 files and one 60.7 MB archive

Parsed the NDS file table (FNT at `0x1cf600`, FAT at `0x1cf800`, 19 files). Header facts: FNT `0x1cf600`, FAT
`0x1cf800`, ARM9 overlay table at `0xa7e00` (13 overlays of 32 bytes), ARM7 overlay size 0.

| File | Offset | Size |
|---|---|---|
| **file 18: the big data file** | **`0x235c00`** | **60,691,032 bytes (57.9 MB)** |
| file 9 | `0xc2c00` | 104,896 |
| `Intro.bik` | `0x3cf2a00` | 2,785,120 |

The names in the file table are `utility.bin`, `mainABUS.gfc`, `mainABUS.gob`, `Intro.bik`, two banner files and some
directory entries (`Art`, `bink`, `dwc`, `gob`, `ipl`); which name belongs to which file ID was not fully resolved, so
the table gives the two sizes that matter by file ID. The extension pair (`.gob`, `.gfc`) is Vicarious Visions' Alchemy
container.

So the whole world, every model, every texture and every animation sit in **one 57.9 MB file**, not in a set of level
files. The extension pair (`.gob` and `.gfc`) is Vicarious Visions' Alchemy container. The archive has no readable index
at its head (its first 64 bytes are zero), and level-ish strings do occur inside it ("LEVEL" at `0x1289f2d` etc.), but no
file table was decoded, so the grid cannot be read from it yet.

**The repository rule that follows from this:** a DS open world does not need a per-level file. One archive plus a table
of where each scene starts is enough.

## 2. The world is a scene graph rebuilt every other frame, not a block grid

Method: `world.py` and `world3.py` (kept in `/tmp/tf`). Load `play.dst`, hold UP for 40 frames, and take a strict census
of every 3x3 rotation matrix in main RAM (each row of norm 4096 in 1.3.12 fixed point, plus rows mutually orthogonal,
tolerance 1%). The walk is real: **46,938 pixels changed** over those 40 frames.

| Result | Number |
|---|---|
| Strict 1.3.12 rotations in main RAM `0x02000000`-`0x023fffff` | **1,528** |
| of those, byte-identical before and after the walk | **1,218** |
| of those, changed at least once during the walk | **310** |
| Strict rotations in the high region `0x027c0000`-`0x027fffff` | **1** (and it moves) |

**The 310 are the moving part of the scene.** In this plaza about 1,200 matrices are parked and about 300 are
re-transformed while the character walks. That is the scene graph doing the work, and it is why no single large block
load ever appears (the earlier pass found the largest contiguous rewrite was 269 bytes).

**The scene updates at 30 Hz, not 60.** Watching one moving matrix frame by frame, its three trailing words step on every
**second** frame and are unchanged on the frames between:

```
f01 tr [1, -3771, 90]   step [0, 0, 0]
f02 tr [1, -3791, -133] step [0, -20, -223]
f03 tr [1, -3791, -133] step [0, 0, 0]
f04 tr [1, -3805, 170]  step [0, -14, 303]
```

The pad and the game logic run at 60 Hz; the 3D scene is transformed and submitted at 30. That matches the 30 fps look
of the DS game and is worth copying: it halves the matrix work and the vertex work.

**Not found: the block grid.** No table of chunk records, no cell size, no load radius. The plaza is fully resident, so
a block boundary never showed itself. The honest statement is: this engine streams *into* a resident scene, and the
"blocks" are not visible from RAM.

## 3. Moving the character: the screen moves, the camera does not

- Walking is **pad UP** (key mask `0x0040`), and it works from `play.dst`: 40 frames changed 46,938 pixels.
- No player coordinate exists to read. This pass adds one measurement that makes the earlier finding concrete: a matrix
  the walk moves sits at `0x02202b68` and its trailing words step on alternate frames (above), i.e. **the world is
  re-placed under the player**, exactly as the README says.
- **No walk speed in world units** can be given, because the trailing words of these matrices are not a position in a
  known scale (they stay under 1.0 when read as 1.3.12 and under 0.06 as 16.16). Reporting a speed from them would be a
  guess.

## 4. The camera: one new route, and it is a negative with a number

New route this pass: if the camera were an object, it would be a 1.3.12 matrix with a **fixed** rotation and a fixed
translation. So the strict census above was split by address, and the render structures were sampled too.

- **`0x02290000`-`0x02296000` (the render context `0x022909fc` and its display list `0x02290bac`) is byte-for-byte
  static**: **0 of 6,144 words** changed over 40 frames of walking. It holds 6 identity rotations (e.g. `0x02290a24`).
  So the list is a **blueprint**, not a per-frame buffer: the game writes the frame's commands somewhere else.
- **No fixed matrix in main RAM carries a non-zero translation**: sorting the 1,218 fixed rotations by the size of their
  three trailing words puts the ones at `0x021f7524`, `0x021f7588`, `0x021f78e8`, `0x021f794c`, `0x021f8c44`,
  `0x021f8d78` at **`(0, 0, 0)`**. They are rotation-only nodes.
- The high region holds **1** strict rotation, and it is one of the moving ones.

So the camera is still not a matrix in RAM, and this pass narrows why: the scene's matrices are camera-relative and
rotation-only where they are parked, and the list that reaches the geometry engine is a static blueprint that a builder
fills per frame. The next step remains the one the README names: disassemble the builder at `0x01ff9a40`-`0x01ff9b88`.

## 5. The streaming budget, in words

Same run, comparing the 4 MB before and after the 40-frame walk:

| Measure | Value |
|---|---|
| Words changed in main RAM over 40 frames of walking | **9,930** (one run) and **13,172** (another) |
| That is per frame | **248 to 329 words**, about **1.0 to 1.3 KB** |
| Bytes changed a frame in the earlier pass | 1,929 to 3,998 walking, 3,157 standing still |
| Longest contiguous run | 269 bytes (earlier pass) |
| Moving scene matrices | 310 |

The two counts differ because a word can change in one run and not the other: the character walks a different line and
the scene animates on its own. Both agree on the size of the job: **a few KB a frame, spread over the scene, never in one
big block.**

## What this gives the engine

1. **Keep the player at the origin and move the world.** A finished DS open world does this, and it removes 16-bit vertex
   wrap on a large map. The camera then never moves in world space.
2. **Transform the scene at 30 Hz, run the logic at 60.** The measured matrix steps land on every second frame.
3. **Budget about 1 to 4 KB of world rewrite a frame**, and never expect one big block load.
4. **Expect about 300 moving scene matrices in a plaza and about 1,200 parked ones.** That is the size of a scene node
   list to design for, and it is the number to test our own world against.
5. **One big data archive is normal**: 57.9 MB in a single file, with the level loader separate from the renderer.
6. **A static display list is a real design**: the command list here is a blueprint that a builder fills, and it costs
   0 bytes a frame to keep.

## Not measured

- The block or chunk grid: no cell size, no load radius, no draw distance, no table layout.
- The walk speed in world units, the ground-follow height and the building collision (no player coordinate to read).
- The whole camera rig: distance, height, pitch, lag, turn rate and lift. Three passes and nineteen probes have not
  produced one camera number; this pass adds the fact that the render context and the display list are static, and that
  parked matrices are rotation-only.
- The archive format: 19 files and one 57.9 MB container are known, its index is not.
- Nothing here was played on the owner's handheld; all of it is the emulator, which runs this ROM on its interpreter.

## Commands

```
python3 /tmp/tf/fs.py      # NDS file table: 19 files, the 60,691,032-byte archive at 0x235c00
python3 /tmp/tf/mtx.py     # 0x02290000-0x02296000 is static: 0 of 6,144 words change over 40 frames
python3 /tmp/tf/world.py   # 46,938 pixels changed by the walk; 2,017 loose rotations, 1,682 fixed / 335 moved
python3 /tmp/tf/world3.py  # strict census: 1,528 rotations, 1,218 fixed / 310 moved; 13,172 words changed
```

All four are scratch scripts in `/tmp/tf` and are not committed; they need the ROM and `play.dst`, which are not either.
Each run loads `play.dst` and needs about 15 seconds.
