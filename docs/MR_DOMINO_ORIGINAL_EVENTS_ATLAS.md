# No One Can Stop Mr. Domino (US PSX, SLUS_008.04): tile events, trick triggers and screenshot atlas

30 December 2026. Study of the **original retail disc** in `pcsx_rearmed` (libretro core, HLE BIOS) with
the frame-script frontend `/tmp/orgbot/fe2`. Disc: track 1 `430321edbfffcd5afe023776789bed0a` (the
same md5 as DominoRecomp's `disc_probe.json`), extracted files in `/tmp/origx/root`. All screenshots
are 320x240 originals from the emulator and are stored in [`shots/orig_events/`](../shots/orig_events).
Frame numbers are the frontend's frame counter for that run; attract-mode timings drift by 50-200
frames between runs because of CD load timing, so always read the frame label on each picture.

This document answers: **when the chain reaches a tile that has an event attached, what happens,
what fires it, and what does it look like on screen.** Everything in §2 was executed on the original
and checked in RAM and on screen.

## 1. How the captures were made

- **Player mode, stage 1.** Menu script `START 6550-6570, START 6700-6720, B 6850-6870, B 7000-7020,
  B 7150-7170` -> READY ~8200, GO ~8250, walker on the chessboard from 8300. With no further keys the
  walker runs lap after lap (the game never idles him).
- **Attract mode.** No keys: legal screen, title, front-end attract reel. In the dense run
  (`attract_reel_1/2/3.png`) the "NOW LOADING" card clears at 8584, the live demo plays
  8584-10344, then the reel loops.
- **Save states.** `retro_serialize` / `retro_unserialize` work (4,456,448 bytes). A save at frame
  9000 in attract mode replays frame-exact for the next steps and was used for the frame-by-frame
  trigger trace.
- **Code hooks.** `pcsx_rearmed_drc=disabled` is required for RAM code patches (the dynarec/lightrec
  caches blocks); data pokes work in either mode. With the interpreter a 8800-frame run takes ~12 s.

## 2. The trick trigger, decoded and verified

### 2.1 Data

| Address | What it is |
|---|---|
| `0x800a57b8` | chain position -> cell id (byte per chain position, `0xFF` empty). The chain update reads `+cur` (1-based) for normal cells and `0x800a57b7+cnt` for the last one. In the attract demo with 3 cells the bytes are `FF 00 01 02 ...` (positions 1,2,3 -> cells 0,1,2). |
| `0x800a4be0` | `cnt` (s16) number of cells in the current chain |
| `0x800a4be4` | `cur` (s16) chain position currently rising (1..cnt) |
| `0x800a4be8` | `p` (s32) gadget id (1-based) while the chain is on a gadget tile, else 0 |
| `0x800b2edc` | cell table, **8 bytes per cell**: low word = `level<<10 | row<<3 | col`, high word = chain/domino link data (e.g. `0x18206c`, `0x307d`, `0x302074` in the demo) |
| `0x8006ec38` | **threshold table 8 rows x 5 cols** (bytes): `[90,68,68,125,120] [75,68,68,90,90] [55,45,50,60,60] [75,50,60,60,60] [90,45,45,100,100] [85,45,45,100,95] [50,20,20,90,90] [75,68,68,90,90]` |
| `0x8006ec78` | FINISH handshake flag (set to 1 by FINISH; the next update consumes it and returns -2) |
| `0x800b4acc` / `0x800b4ace` | count of FINISH calls / `cnt` at the last FINISH |
| `0x800b7e90` | work table pointer (stage 1: `0x800d2d10`), 16-byte entries `[state, prop ptr, actor ptr, 0]` |
| `0x800b7e94` | work flag bytes (0x10 armed; START sets 0x0F) |
| `0x800b7e88` | gadget count (5 for STAGE01, 8 for STAGE14) |
| `0x800b83cc` | START's per-gadget counter (16-byte stride), `(threshold-level)<<8` |

### 2.2 The per-frame update (0x8001d764, called while the chain reacts)

1. If `0x8006ec78 > 0`: clear it, store 5 in `0x800b2d40`, return -2 (FINISH acknowledge, no work).
2. Increment `cur`; if `cur` is not the last cell, `0x8001de10(cur, 0)` compares the neighbour cell
   levels against the threshold and colour tables and steps `cur` when the falling domino reaches it.
3. At the **last cell** (`cur == cnt-1`): looks up `byte[0x800a57b7+cnt]` -> cell index; reads the
   cell word: `level = word>>10`, `row = (word>>3)&7`, `col = word&7`; `threshold =
   table[row][col]`.
   - If `level >= threshold` **and** `p > 0`: calls **START(0x8001dbc8) with `a0 = p-1`, `a1 =
     threshold-level`**. The first time only it also sets `0x8009cc18 = 1`, plays SE `0x21` and calls
     `0x8001ff6c(3)`.
   - If `level >= threshold`: calls **FINISH(0x8001dc98) with `a0 = p-1`**.
4. With the chain idle the same function still returns cleanly; it changes nothing unless `cur`,
   `cnt` and `p` say a chain is running.

So **the event is fired by the chain's cell level reaching the tile's threshold while `p` holds the
gadget number** - not by the bump and not by the walker touching the pad.

### 2.3 START (0x8001dbc8) and FINISH (0x8001dc98)

- **START(idx, n)**: if the busy word `0x800b7e8c` is 0, sets flag `0x800b7e94[idx] = 0x0F`, requests
  task `0x800501d4` on the task block `0x800b7ea4+idx*0x78` / `0x800b7eb8+idx*0x78` (palette/glow
  task; the block holds the gadget's 3x16-colour palettes), and sets busy = 1. Writes `n<<8` to
  `0x800b83cc+idx*16`. If `n <= 0` it clears busy and returns 0. `n` is the player-level in
  `FAST`/`SLOW` terms: 0 on the firing frame.
- **FINISH(idx)**: reads work entry `idx` -> prop pointer -> x,y,z from `+0x18/+0x1c/+0x20`; zeroes
  `0x800b83cc+idx*16`; calls task cancel `0x8005029c`; rebuilds the pad model (`0x80015b1c`,
  `0x80015b54` with the switch coords); sets `0x8006ec78 = 1`; `b4acc++`, `b4ace = cnt`.
- **Camera**: `0x80021108` reads `p`, takes work entry `p-1` -> prop pointer and stores the prop's
  x,y,z as the camera target (0x8009ce40 area). While `p != 0` the camera is locked to that gadget.
- **Score handler**: the overlay's 5-entry pointer table (stage 1: `0x800c2034`) points to stubs
  `j common; addiu s1, zero, K` with **K = 100, 120, 150, 200, 250**; `common` computes `K * a0`
  (a0 = multiplier from the engine), doubles it when `0x800a5248` (speed mode) is non-zero, calls
  `0x8002272c` and `0x800341a0`.

### 2.4 Trace from the attract demo (save state at 9000, dumps every 2 frames)

| Frame | cnt | cur | p | cells (level@row,col) | event |
|---|---|---|---|---|---|
| 9270 | 3 | 0 | 3 | c0 9@1,0 | cell 0 starts rising |
| 9278 | 3 | 1 | 3 | c0 39, c1 9@1,0 | |
| 9286 | 3 | 2 | 3 | c0 75, c1 39, **c2 9@0,0** | gadget tile = cell 2, threshold 90 |
| 9294 | 3 | 2 | 3 | c2 42 | |
| 9302 | 3 | 2 | 3 | c2 81 | |
| **9304** | 3 | 2 | 3 | c2 **90** | **START(2, 0) + FINISH(2)**: flag `[2]=0x0F`, `0x800b83cc[2]=0`, `0x8006ec78=1`, `b4acc=1` |

The level rises **+9 every 2 frames** (0x2400 in the word) on all three cells until it clamps at
threshold (75 at row1col0 for cells 0 and 1, 90 at row0col0 for the gadget cell).

### 2.5 Verified trigger in player mode (the key experiment)

In player mode the update is not called while the walker is merely laying dominoes, so the stage-1
overlay main-loop call `jal 0x80031c94` at **`0x800c2234`** was replaced with `jal 0x801E4000` to a
stub (scratch `0x801E4000`) that calls `0x8001d764` every frame when the flag at `0x801E4F80` is 1,
then replays the original `jal 0x80031c94`. At frame 8400 the chain was primed by RAM pokes:

```
cnt=3, cur=0, p=1..5; chain map 0x800a57b8.. = 00 01 02; cells 0x8, 0x8, 0x0 (row1col0 x2, row0col0)
b4acc=0, b4ace=0, 0x8006ec74=0, 0x8006ec78=0
```

Result (p=1 run, dumps every 2 frames): `cur` 0->1 at 8412, ->2 at 8420; cell 2 reaches level 90 at
**8436** -> START(0, 0) + FINISH(0): `0x800b7e94[0]=0x0F`, `0x800b83cc[0]=0`, `0x8006ec78=1`,
`b4acc=1`. On screen the camera cuts at 8472, the gadget plays, the view returns at 8530 with the
popup **100** and the score 100 -> 200. This reproduces the real event for all 5 stage-1 gadgets
(§3). Two caveats of the forced method: (1) while the stub keeps calling the update with the chain
still on the last cell, FINISH repeats every other frame and `b4acc` climbs by 1 each call (so
`b4acc` is a call counter, not a distinct-trick counter); (2) poking `p=2..4` gives the popup, the
score and the camera cut, but the cutscene frames are black (the show prop of those tricks is not
at the pad; §3).

## 3. Stage 1 (Phat Tony's Casino): the five pads and their cutscenes

Overlay `STAGE01.BIN` (85,840 B at `0x800c2000`): count 5; coord table `0x800cba50` (8-byte
entries `map,row,col`), tile-id table `0x800cba78` = `9,20,24,32,36`; score stubs `0x800c2034`
(K 100/120/150/200/250); work table `0x800d2d10`, prop positions = pad coords.

| pad (p) | coords (x,z) | tile id | K (SLOW) | cutscene seen in the forced run (`stage1_trickN_cutscene.png`) |
|---|---|---|---|---|
| 1 | (-1350, 750) | 9 | 100 | camera swings from the chessboard to the red rug corner; a white "4" die tumbles along the rug edge with a golden piece; returns with popup **100**, score 100 -> 200 (8472-8530) |
| 2 | (1250, 2050) | 20 | 120 | camera pan shows a white die top-left at 8472, then black until 8600; popup **120** at 8580-8600, score 100 -> 220 |
| 3 | (2050, 450) | 24 | 150 | camera pan, black, popup **150**, score 100 -> 250 |
| 4 | (750, -2750) | 32 | 200 | camera pans across the chessboard (yellow/blue pieces), black, popup **200**, score 100 -> 300 |
| 5 | (-1150, -2250) | 36 | 250 | camera swings to a **pink-and-white mousetrap** by the chessboard; its white spring cage spirals up into a tall column with a steel ball bearing rolling inside (8472-8660+) |

Two complete full-colour trick animations exist in the attract reel (§4): the **pool-table trick**
(**popup 300**, score 365 -> 666) and the **card-house trick** (**popup 400** then **400x2**, score
706 -> 1506). They belong to the demo overlay STAGE14 (its pads idx 2 and idx 3, K=150 and K=200);
they are not proven to be the STAGE01 pads at the same indices.

What the forced STAGE01 cutscenes show in full colour: the die trick at the rug (pad 1) and the
ball-bearing mousetrap spring (pad 5). Pads 2-4 play a camera pan, then black frames, then the
popup and the score; the show object of those tricks does not sit at the pad coordinate, so the
camera cut (aimed at the pad) sees nothing in this probe. Their props are not identified yet
(the stage guide's list for stage 1 is dice switch, 5-domino switch, billiard ball switch, spade
switch, final blinking tile).

**Note on popups and score.** The popup at the end of the cutscene is the pad's own K, times 2 when
`0x800a5248` (FAST) is non-zero, times the chain multiplier (second trick in a chain shows `400x2`
and pays 800). Observed: 100/120/150/200 (SLOW player run, p=1..4) and 300 / 400 -> 400x2 (FAST
attract run, pads 3 and 4). The attract reel's earlier pop-100 at 8960 and pop-166 at 9096 are the
walk-over pad scores (`K x multiplier` at fire time), before the cutscene's end popup.

## 4. Attract-mode reel (overlay STAGE14.BIN)

STAGE14.BIN (71,717 B, "PRESS ANY BUTTON", count 8, score stubs at `0x800c2044`, 5 valid stubs
100..250) is a complete casino tour with an AI walker and a 30-domino chain. Dense capture every 16
frames: `attract_reel_1/2/3.png` (8584-10344 in that run), `attract_pool_trick.png`
(9232-9520), `attract_cards_trick.png` (9576-9824). What happens, in order (attfull run):

- **8584-8616** the "NOW LOADING" card gives way to the live demo (chessboard); "PRESS ANY BUTTON!!"
  stays on the lower third; score 14 -> 38.
- **8616-8736** chessboard: the walker lays white dominoes in a line; gold and blue chess pieces; pop
  22; score 58. **Red rug**: 5-6 white dice, a stack of red dice, blue chevron, score 63 -> 52.
- **8816-8900** over the rug edge, a white "23" die and a red "4" die tumble on the wood; decel
  tiles; score 72 -> 88 -> 67.
- **8960-8992** pop **100** (walk-over pad). **9000-9128** green numbered board ("Snakes and
  Ladders"-style 1-25 board) with blue, red and gift-box pieces; pop 166; score climbs to 212.
- **9128-9192** the row of white dominoes (thick slabs) topples over the numbered board; pop 210/300.
- **9224-9256** a **Newton's cradle** (steel frame, 5 balls) and falling slabs; score 339.
- **9256-9536 the pool-table trick**: first the green-felt table corner (9272-9288) with white
  domino slabs and yellow/red balls; the camera settles on the green felt: cue stick, purple ball,
  white ball, yellow "1" ball, blue ball, red/white striped ball, 8-ball, orange ball (9352-9416);
  the gold ball strikes the row of 4 white domino slabs + yellow slab and they topple like pins
  (9448); **popup 300**, **score 365 -> 666**; the slabs knock a green domino train which rides a
  yellow/green track and a wooden bridge (9480-9568); pop 300 stays up.
- **9576-9640** wooden rail and golden plank with white slabs; the green "ALL BETS 1-2-3..." mat
  with four lamps.
- **9640-9808 the card-house trick**: card houses built from red/blue plaid-backed cards on the
  green mat with a **red die on top**; white domino slabs hit the base; the houses collapse, cards
  scatter (9744-9760); **popup 400** at 9760, score **706 -> 1506**; then **400x2** floats up
  (9776-9824) - the card trick is the second trick of the chain (x2).
- **9808-10240** pull back to the green table: pool balls (yellow 3, blue 2, red 1, black 8, blue),
  red/white striped ball, checkered green felt, wooden plank; score 1519-1541.
- **10256-10344** past the roulette table and wheel, "DOMINO" board, "B.P. JACK 93" small board;
  score 1631 -> 1727; the reel restarts.

Trick ids in the reel's own overlay: the trace in §2.4 is gadget p=3 (idx 2 -> the pool table, K=150)
followed by p=4 (idx 3 -> the card houses, K=200). In the player stage overlay (STAGE01) idx 2/3 are
pads at different coords (K=150 at (2050,450), K=200 at (750,-2750)); the demo overlay reuses the
same 5 score values but not the same pad positions.

## 5. Player-mode stage-1 tour and the RESET tile

`stage1_lap_1..5.png` (one frame every 32 frames, 8208-12448), single frames
`stage1_chessboard.png`, `stage1_rug_dice.png`, `stage1_ladders.png`, `stage1_reset_ring.png`,
`stage1_reset_flash.png`. With no keys the walker lays nothing and runs the default lane; the
capture covers, in order: chessboard (blue/white board, gold/blue pieces, blue chevron accel tile,
orange zigzag decel tile) -> red rug with the dice and the red dice stack -> wooden strip -> green
numbered board with gift boxes -> pool/roulette room (pool-ball rack, cue, roulette wheel, metal
rack) -> wooden ramp -> **the RESET tile**.

**RESET tile (the event seen in full):** at 11788-11928 the walker steps on a pink reset tile;
letters spelling **RESET** light up around him in a spinning pink ring (11824), the ring closes on
him, then a white flash fills the screen (11904) and he is put back at the chessboard start:
score reset to 0, stock 88 -> 89, no dominoes. So the reset tile is an on-floor teleport + score
reset + line wipe, shown with a pink "RESET" ring and a white flash.

Tile visuals seen on the floor of stage 1: blue double-chevron (acceleration), orange zigzag
(deceleration), green ring + round button with a red/white striped ball (switch pad), red/pink "X"
and "3" round pads, pink "RESET" ring (reset tiles), recover tiles (red cross), hint tiles (glowing
red cross-hair). Larger props: 5 white dice + red dice stack on the rug, chess pieces, pool rack +
cue + billiard balls, playing cards, roulette wheel, gift boxes, lamps, Newton's cradle, golden
bridge/track pieces, mousetrap with spring, the numbered "Snakes and Ladders" board, the "DOMINO"
and "B.P. JACK 93" boards.

## 6. What this means for Mr. Domino 2

Applied to Mr. Domino 2 (thirty-second build, 30 December 2026) from this study:

1. **Per-trick value, chain link, FAST double** (`src/main.c`, `update_chain()` at the fire): the stage
   JSON already gave every trick its own value from the original's K list (100/120/150/200/250) since
   the audit build, but the code added `val * chain_tricks` while the popup printed `val * chain_tricks`
   with the multiplier again (e.g. `300X2` for 300 points) and paid no FAST double. Now the trick books
   `base = val * (speed_sel ? 2 : 1)` and `cut_pay = base * chain_tricks`, with `pop_bonus = base`,
   `pop_mul = chain_tricks`: the popup shows the base value (`150`) and the chain link (`200X2`), and
   the score adds base x link, matching 0x800c2034 (`lh 0x800a5248`) and the attract reel (pool 150 ->
   `300`, score 365 -> 666; cards 200 -> `400` then `400X2` = 800, score 706 -> 1506).
2. **Payout and popup at the cutscene end** (`cut_finish()`): the score and `pop_t = 48` now come when
   the 160-frame cutscene ends (natural end or START skip), as in the original where the score stays
   100 during the cutscene and becomes 200 with the `100` popup when the view returns (player run,
   frame 8520). Before, the 48-frame popup ran behind the cutscene and was never seen.
3. **Popup over the pad inside a chain**: `cut_finish()` sets `chain_hold = 40` when the cutscene links
   to the next marked domino; `update_chain()` waits on it, the chase camera holds on the pad that
   fired, the popup floats over the course, then the knocked row fires the next trick. `chain_link()`
   takes any marked domino not yet hit (`!dom[j].hit`) so a row the hold flattened still counts. This
   is the sequel's version of the original's "camera stays near the pad while the value pops" rhythm.

Left as they are (deliberate differences):

- **Trigger semantics**: the original arms the trick when the *chain cell level* at the pad reaches the
  tile's threshold (`level<<10 | row<<3 | col` word, 8x5 threshold table); pads are placed by tile id.
  The sequel's "domino within reach of the pad -> trick set" stays as a simplification; the per-pad
  coords/K/tile ids from the overlays are in `tools/overlay_dis.py` for later exact pad placement.
- Trick refunds / supply (sequel A1 economy) are the sequel's own.

## 7. Open items

- **Black cutscene frames for stage-1 pads 2-4** in the forced player-mode run: the camera cut and
  score are right but the show prop is not at the pad. Needs the overlay's cutscene camera path or
  the real chain; the attract reel shows the pooled/card versions in full colour instead.
- **STAGE CLEAR not reached** by firing all 5 pads with the forced update: the game stayed on the
  chessboard (no clear screen). The clear check is not in FINISH (`b4acc` is only a call counter);
  likely the overlay's own per-trick state or a stage manager check keyed on distinct gadgets.
- **Stages 2-6 not captured yet.** Next attempt: pause -> RESTART after poking `0x800b2d98 = N-1`
  (the pause RESTART re-enters the stage loader which reads the counter), or find the clear-trigger
  routine. Once a stage loads, the §2.5 hook + pokes fire that stage's pads the same way; the
  overlay decoder `games_source/mr_domino_2_psx/tools/overlay_dis.py` already reads the coord and
  tile tables for every `STAGE0n.BIN`.
