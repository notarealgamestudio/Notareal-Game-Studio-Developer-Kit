# WWE SmackDown vs. Raw 2010 (DS): how far the move research got

The owner sent the ROM so the wrestling part of our game can copy real numbers from a finished DS wrestling game.
This note records the harness, the measured numbers, the addresses, and plainly what is not measured yet.

**Second pass, 26 December 2026:** the whole NitroFS (7,709 files), the 17 ARM9 overlays and all 2,074 `.abca` clip
headers are decoded in `CODE_AND_ANIM.md`. That note also corrects two points in this one: clip length is now known
(the `J.AC` header, cross-checked against `BCAQ` in every file) and `.mpf` / `.apf` are 3D model and attribute
packages, not move tables.

**The ROM is copyrighted game data. It stays outside the repository** (this machine: `/tmp/wr/b.bin`). No ROM, no
extracted asset and no game table goes into a commit.

Game: `SMACKDOWN 10`, code **CXUE**, NTR-CXUE-USA, THQ, 128 MB. The ARM9 image is 0x5e294 bytes at RAM `0x02000000`;
its first `0x4000` bytes are the encrypted secure area, so `/tmp/wr/arm9.bin` cut straight from the ROM is unreadable
there. A decrypted copy is dumped from the emulator's RAM instead (`findpad.py` writes `/tmp/wr/arm9_dec.bin`).

## Getting into a match, step by step

All of this is pad and touch input on a headless DeSmuME, no savestate needed to start:

| Step | Input | Result |
|---|---|---|
| 1 | boot, let ~500 frames run | WWE and JAKKS Pacific cards |
| 2 | `START` | title screen, "Press START" |
| 3 | `START` | MAIN MENU: Play, Story Mode, Create A Superstar, Multi-Card Play, Cards, Record, Options |
| 4 | `A` on Play | SELECT MATCH TYPE, One-on-One already highlighted |
| 5 | `A` | SELECT SUPERSTAR: 1P Triple H, COM John Cena, READY |
| 6 | `A` | SELECT ARENA, then CHECK |
| 7 | `A` | the match starts loading: card screen, then both entrances |
| 8 | about 3,600 frames later | "READY" loading card; `START` skips it |
| 9 | ~300 more frames | **in the match**: health bars for Triple H and John Cena, the ring, both wrestlers |
| 10 | `X` | clears the card panel. Before this the match looks live but nothing connects; after it, strikes land |

**The card panel is the gate.** The touch screen shows "You cannot use a Card!" with `X Remove` through the whole
entrance and into the ring, and while it is up a strike does nothing: 400 frames of `A` presses left both health bands
unchanged. One `X` press clears it, and within 220 frames of `A` presses John Cena was on the mat with Triple H standing
over him (`cf1.png`). So the match is not playable until `X` is pressed once.

Scripts: `shots.py`, `start.py`, `nav1.py`, `nav2.py`, `nav3.py`, `nav4.py`, `match1.py`, `dismiss.py`, `wait.py`,
`wait2.py`, `wait3.py`, `match2.py`. The savestates they leave (`/tmp/wr/menu.dst`, `s4.dst`, `t4.dst`,
`match_g.dst`, `match_h.dst`, `live.dst`, `live2.dst`, …) are outside the repository; `menu.dst` is the title screen and
saves about two minutes of booting per run, and `live.dst` is the in-ring state with the card panel already cleared, so a
run from it starts with a playable match.

Photographs that prove each step are `/tmp/wr/boot_*.png` (cards), `k_start.png` (main menu), `s3.png`
(superstar select), `t2.png` (arena), `f2.png` (second entrance), `g1.png` (READY card), `i0.png`…`i2.png`
(in the ring, both wrestlers, health bars).

## Measured numbers

| Quantity | Value | How it was read |
|---|---|---|
| Screen refresh | **30 pictures a second** while the logic runs at 60 | two screenshots taken one frame apart are byte-identical, again and again, over the 44-frame film `mv_00`…`mv_43` |
| Frame clock | **0.0625 units a frame** (one unit every 16 frames) | `0x216968c`, a 16.16 word: `109.50 → 102.00` over 120 frames, and `5087232 → 4816896` over 66 frames in a second run, both exactly `-0.0625` a frame |
| Triple H health bar | 249 lit pixels, unchanged over 44 frames | rows 2..6 of the top screen, `mv_*.png`; the strike never touched Cena |
| Cena health bar | flickers 249..273 | same rows; the flicker is the bar's glow, not damage |

## Tried, and negative: where the wrestlers are

Three scans, each with six RAM samples over 120 frames while the player held UP:

- **float** (any finite value, a change between 0.05 and 40 units a frame): 0 steady ramps.
- **1.3.12 fixed point** (steps 200..8192, values under 200 units): 0.
- **16.16 fixed point** (steps 3000..131072): 5, none a position.

The five 16.16 ramps are rates, not places: `0x20a9530`, `0x20a9594`, `0x22f69ec` and `0x20a94cc` all fall
`1.54 → 0.22` (a speed decaying), and `0x216968c` is the frame clock above.

The biggest believable movements over a 70-frame walk, for the next session to start from:
`0x21247dc`, `0x21247e4`, `0x21247ec`, `0x21247f4` all hold the same value and all stepped `28837 → 9241`
(1.3.12, `-4.78` units at once — so it is a shared value copied into four places, not four coordinates), and
`0x230ad54` stepped `22272 → 2816`. None of them is proven to be a wrestler.

## Second pass: the pad is found, the ring is measured, the roots are not

This pass ran the route that worked in Proving Ground. It got further than the first one and it still did not find the two
wrestler roots. Everything below is measured.

### The pad, found and proved

A read breakpoint on the key register `0x04000130` fires from **`0x01ff86a4`**, inside a routine that starts at
`0x01ff8650` in the ARM9 instruction cache. It reads `0x04000130` and a mirror, ORs them, XORs and ANDs with a mask, and
hands the key word to `0x0200deec`. That is the pad reader.

The pad struct itself was found without tracing the library, by dumping RAM three times: nothing held, UP held, nothing
held again. A word that is equal in the first and last dump and different in the middle one is a key state. Twelve words
passed, and the clearest is:

| Address | Nothing held | UP held | Meaning |
|---|---|---|---|
| `0x21691bc` | `e00017ff` | `e04017ff` | held keys; UP is bit `0x00400000` |
| `0x21691c0` | `17ff0000` | `17040000` | the same keys, inverted |
| `0x20b09e0` | `00000000` | `00000040` | a second copy, UP as bit `0x40` |

`0x21691bc` is read twice a frame by `0x020c4e50`, which keeps a four-entry history of six-byte input records. That is an
input-history helper, not the match handler, so the chain stopped there.

**The pad does reach the match:** `START` opens the PAUSE box ("Do you want to quit the match?"), photographed as
`/tmp/wr/pt_1.png`. The "You cannot use a Card!" panel stays on the touch screen through all of this and does **not**
block the pad - the first pass was wrong to call it a gate.

### The ring, measured

Scanning the transform region for 3-word vectors with a height near the mat turned up the ring's own geometry: the ropes
sit at `+-2.81` and `+-4.35` units and the corners at `+-2.0`. So **the ring is 8.7 units square** (ropes at `+-4.35`),
and a wrestler's root must be inside that.

### Why the roots are still missing

- The region `0x22d2xxx`-`0x22d3xxx` is a **matrix stack**, not a list of positions. It holds packed 4x3 matrices in
  1.3.12 fixed point on a 48-byte grid from `0x22d2e30`, written by the packer at `0x02001fbc` called from `0x02025abc`.
  The section below corrects the earlier note that called `0x02001ff0` the writer.
- A promising pair, `0x22d3154` and `0x22d31e4`, sat exactly `2.28` units apart on every one of 20 samples and their
  midpoint is the vector at `0x2169a48`. That looked like two wrestlers with the camera looking between them. It is not:
  a distance that never changes means two rows of one matrix, so the pair was ruled out.
- A pair test over 935 in-ring candidates (two vectors whose distance changes, as two wrestlers' must) returned 407,173
  pairs, all noise: the distances jump to 5.79 or collapse to 0.00 between samples.
- No pointer anywhere in RAM points at the transform region, so it is a static buffer, not heap objects with owners.
- A scan for a health word (a value that only falls while the AI beats the player) found 238 words, all in `0x20a3xxx`,
  and every one of them changes once and then holds - a buffer refill, not health.

### What is not verified

- **The wrestler roots are still not found**, so no move start, impact or end position, no walk speed, and no move
  length.
- The ring size above is measured from geometry vectors; that those vectors are the ropes is an inference from their
  values (`+-2.81`, `+-4.35`, `+-2.0`), not from a named structure.

## The matrix multiply, broken: the convention, and why no root comes out

**`0x02001ff0` is not a function entry.** An exec breakpoint there fires **0 times in 20 frames** while the screen is
visibly changing. The writes it was credited with are real, but the address is the middle of the routine.

**The convention, from the disassembly.** The routine at `0x02001ff0` computes one output element per four multiplies:

```
out[i] = A[0]*B[i] + A[1]*B[0x10+i] + A[2]*B[0x20+i] + A[3]*B[0x30+i]      i = 0..11
```

so `r0` is A, row-major; `r1` is B, **column-major with a 16-byte stride**; `r2` is the output, and when `r2 == r1` the
result goes to a stack buffer at `sp+0xa8`. The `lsr #0xc` after each `smull`/`smlal` pair proves the result is **1.3.12
fixed point**. That is the number to use if the chain is ever rebuilt.

**Why the parent chain does not end at a wrestler.** The call that writes the stack word `0x22d3154` returns to
`0x02025abc`, and the instruction before it is `bl 0x02001fbc` at `0x02025ab8`. That routine is not the multiply - it is a
**packer**:

```
0x02001fbc  ldm r0!, {r2,r3,ip}   ; read 3 of every 4 words
0x02001fc0  add r0, r0, #4
0x02001fc4  stm r1!, {r2,r3,ip}   ; write them packed
... four times, then bx lr
```

It runs **57 times in 2 frames**, each time with `r1` one step up a **48-byte grid from `0x22d2e30`**, converting a
column-major 4x4 (stride 16) into a packed 4x3 (stride 12). Each packed matrix is three rotation rows of norm about 4096
and a translation row, for example at `0x22d2e30`:

```
3974   318   942      -950  2374  3200      -294 -3324  2376      68731  59327 -50342
```

**All of those translations move together, and that is the answer.** Tracking the translation row of the first 15 slots
for 40 frames while holding UP gives, in 1.3.12 units:

| Slot | Address | First | Last |
|---|---|---|---|
| 0 | `0x22d2e30` | 17.30, 13.10, -13.31 | 7.77, 4.82, 9.00 |
| 7 | `0x22d2f80` | 20.04, 16.68, -10.37 | 12.47, 1.38, 5.02 |
| 12 | `0x22d3070` | 12.86, 13.76, -11.15 | 4.41, 2.31, 4.65 |

Every slot swings by 5 to 12 units in 40 frames, while a walking wrestler covers at most 6. So this list is the
**camera-relative scene**, rebuilt each frame around the camera, and no slot in it is a wrestler root. These are not the
objects' own positions - the same trap as Autobots, where the world moves under a fixed player.

**The next step that has not been tried.** The game's own pad reader is `0x020c4e50` (a read breakpoint on the held word
`0x21691bc` fires from it, with `r0 = 0x21691a8` and `r1 = 0x27e3840`), and its caller is at `0x020f0598`. That is the
input handler, and the object it is called with is the match. Break `0x020f0598` and read `r0`.

**Tool note:** exec breakpoints do not fire in this DeSmuME binding on this ROM, but read and write breakpoints do. Use
those.

## The next thing to try

1. Break `0x020f0598`, the caller of the game's pad reader `0x020c4e50`, and read `r0`: that object is the match, and the
   match holds both wrestlers.
2. Or break the **pad reader's caller** in the match: `0x01ff8650` is called once a frame from somewhere that also owns
   the match state; that caller's object is the match, and the match holds both wrestlers.

### Probes added in this pass

| File | What it does |
|---|---|
| `pad1.py` | read breakpoint on `0x04000130`: finds the pad reader `0x01ff86a4` |
| `pad2.py`-`pad5.py` | disassemble the reader, its helpers and the touch layer |
| `pad6.py` | the three-dump trick that found the pad struct `0x21691bc` |
| `pad7.py`-`pad9.py` | readers of the pad words |
| `move1.py`, `move2.py` | proof that the wrestlers move and that `X` does not clear the card panel |
| `mtx1.py` | exec breakpoint on `0x02001ff0`: 0 hits, so it is mid-function |
| `mtx2.py` | registers at the write to `0x22d3154`, and which stack words move while walking |
| `mtx3.py` | read breakpoint on the pad held word: finds the game reader `0x020c4e50` |
| `mtx4.py` | disassembles the caller at `0x02025abc`: the call is `bl 0x02001fbc` |
| `mtx5.py` | breaks `0x02001fbc`: it is the packer, 57 calls in 2 frames on a 48-byte grid |
| `mtx6.py` | tracks the translation rows of that grid: they all move with the camera |
| `padtest.py` | proof that the pad reaches the match: `START` pauses it |
| `panel1.py` | long X hold, repeated X taps and touches: the panel stays |
| `scan5.py`-`scan15.py` | the position hunts, including the ring measurement (`scan11.py`) and the pair tests |
| `owner1.py`-`owner3.py` | who writes the transform vectors, and the pad consumer at `0x020c4e50` |

## What is not verified

- **No wrestler position was found**, so the start, impact and end positions of a move are not measured.
- **No move duration or impact frame was measured.** A strike does connect once `X` has cleared the card panel (Cena
  ends up on the mat), but the health band on the top screen is not a clean number to read: counting its lit pixels gives
  255 to 298 with no step at the hit, because the bar's glow and the name text sit in the same rows. A per-frame
  screen-difference film could not separate the move from the crowd and the camera behind it either.
- **No animation counter was found.** A scan for words that count `+1` on consecutive frames and reset found none, so
  the move state word is still unknown.
- **Walk speed on the mat and ring size are not measured.** Both need the position words above.
- The card overlay ("You cannot use a Card!") stays on the touch screen through the entrances; it is not a blocker, but
  it was never worked out either.
- Two literal-pool references to the key register `0x04000130` exist at `0x02000cd0` and `0x02003be9c`. Neither was
  shown to be a pad reader, and no input handler was traced, so the route that worked in Proving Ground (follow the pad
  reader to the player object) has not been run here yet.

## The next thing to try

1. **Land a hit first.** Walk the player until the two wrestlers are touching (their shadows overlap on screen), then
   press `A`. A connected strike drops the left health bar, and the health word is a much easier anchor than a position:
   find it by watching for a word that drops once, on one frame, and stays down.
2. With the health word found, the two wrestler structs are found by looking for two copies of the same layout, one
   with the other wrestler's health. Their position words sit in the same struct.
3. Only then measure the move: frames from the press to the health drop is the impact, and from the press to the last
   changed frame is the length.
