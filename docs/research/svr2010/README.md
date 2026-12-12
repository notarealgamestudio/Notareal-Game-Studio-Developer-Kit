# WWE SmackDown vs. Raw 2010 (DS): how far the move research got

The owner sent the ROM so the wrestling part of our game can copy real numbers from a finished DS wrestling game.
This note records the harness, the measured numbers, the addresses, and plainly what is not measured yet.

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
