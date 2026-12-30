# Mr. Domino: function-level deep dive (second pass, 29 December 2026)

Follow-up to `MR_DOMINO_ORIGINAL_DEEP_DIVE.md`. The owner asked for a deep dive of the original
game (US disc `SLUS_008.04`) and for the functions of Mr. Domino 2 to be made more like it.
This pass ran the original in pcsx_rearmed with scripted pad input and RAM dumps, read the
scoring and clock routines in the disassembly, wrote down every mismatch it found, and changed
the sequel where the original could be measured. Scratch images and RAM dumps stayed in `/tmp`
(`/tmp/origcal`, `/tmp/origbtn`, `/tmp/origfe`, `/tmp/origrun1`, `/tmp/origsc*`, `/tmp/origup`,
`/tmp/origgo*`, `/tmp/origpz`); no disc data is in the repo.

Harness: cue `/tmp/origcue/orig.cue` -> `/tmp/nodisc/No One Can Stop Mr. Domino (Track 1).bin`,
`ds/.emu-libs/bin/emu_fe` + `pcsx_rearmed_libretro.so` (HLE BIOS). Pad names of the harness:
B = Cross, A = Circle, Y = Square, X = Triangle. A script that enters a run on the original:
`"6550-6570:START,6700-6720:START,6850-6870:B,7000-7020:B,7150-7170:B"` (READY ~8200, GO ~8250);
SLOW/FAST is picked with RIGHT at ~7060-7080 on SELECT SPEED.

## 1. What was measured on the original

### 1.1 Score (RAM `0x8008CEE0`, 32-bit, shown top right as `N point`)

- Holding **UP**: +1 point every 2 frames.
- Holding **DOWN**: −1 point every 2 frames from 67: 67 -> 52 in the first 100 frames, 52 -> 2
  in the next 100.
- No throttle at normal speed: flat (67 held for 300+ frames with no key).
- The SLOW/FAST start choice alone gives no points (FAST with no key held = flat). It is not
  the mode that pays; it is the UP button.
- Crossing an accel or decel tile showed bursts of ±50 to 75 points (now modelled after the
  recompiled original: the accel tile pays 20 ticks of 3 = 60 points, see §4).
- The character speed trait does not drive the score.

### 1.2 Score routine `score_add` at runtime `0x8002272c` (file label `0x80022f2c`)

Adds the delta, clamps a negative result to 0 and clamps the top at `0x000F423F` = 999,999. A
score clear (`sw zero`) sits at file label `0x80027980`; which event calls it (reset tile, stage
start or restart) was not confirmed, so the sequel's RESET tile still keeps the score.

### 1.3 Day clock (RAM `0x800B2D54`) and the gauge (RAM `0x8008CC04`)

- SLOW: the clock starts at 2640 units and ticks about 1 per 2 frames, but stops during
  transitions; READY to GAME OVER is ~5900 frames on stage 1.
- FAST: the clock starts at ~1735 units -> ~3900 frames (about 65% of SLOW).
- The gauge is the clock divided by a constant (21 at the start of the day on stage 1).
- `HURRY UP` flashes about 1000 frames before GAME OVER.

### 1.4 Front-end buttons

- **OK** = Cross, Square, Triangle, START.
- **EXIT** = Circle. The hint line on the select screens renders the glyphs
  "△ ✕ ▢ OK ◯ EXIT".
- OPTION has four rows in the original: SCORE RANKING, SOUND MIXING, BUTTON ASSIGN, MEMORY
  CARD (the sequel also has an OPENING row; kept).

### 1.5 Pause

- `PAUSE!` / `RESTART ×5` / `RETIRE` / `EXIT`.
- Circle (or START) resumes the run.
- RESTART and RETIRE ask `ARE YOU SURE?  YES / NO` with **NO** picked first; LEFT/RIGHT picks,
  OK answers, Circle cancels the question and returns to the pause rows.
- YES on RESTART spends one continue (5 -> 4) and restarts through the stage card.
- OK on EXIT resumes the run at once, without a question.
- NO returns to the pause rows.

### 1.6 GAME OVER

- `GAME OVER!!` / `CONTINUE?  YES / NO`, YES picked first, hint "△ ✕ ▢ OK ◯ EXIT".
- Circle = exit to the title.

### 1.7 Other facts recorded in this pass

- First-run continues = 5.
- HUD: vertical day gauge with a green gem top left, row of five gadget diamonds beside it,
  `N point` top right, dice icon and stock bottom right.

## 2. Mismatches found in Mr. Domino 2, and what changed

| # | Original (measured) | Sequel before | Sequel now |
|---|---|---|---|
| 1 | OK = Cross/Square/Triangle/START; EXIT = Circle | Circle was OK, Triangle was back | `confirm` = Cross, Square, Triangle, START; `uiexit` = Circle, SELECT. Hints say `X SQ TRI OK   O EXIT` |
| 2 | UP = +1 point / 2 frames, DOWN = −1 / 2 frames, no throttle = flat, independent of character and of SLOW/FAST | `spd >= SPD_FAST` paid points and `spd <= SPD_SLOW` drained them: Pierre (slow trait) lost points with UP held, D-M-?0 earned without UP, everyone lost points in SLOW | `update_run`: `HELD(UP) || fast_t > 0` -> +1 per 2 frames; `!fastq && (HELD(DOWN) || slow_t > 0)` -> −1 per 2 frames; else no change |
| 3 | Score clamped to 0..999,999 by `score_add` | No top clamp | `score_add()` clamps at 0 and at `SCORE_MAX` 999,999; used by clear bonus, chain points, knock points and trick bonus |
| 4 | FAST day = ~65% of SLOW (1735 vs 2640 units) | `STAM_MAX` 6000 for both | `day_max()`: 6000 (SLOW) and 3900 (FAST); `reset_level()` and the RECOVER tile use it |
| 5 | `HURRY UP` ~1000 frames before GAME OVER | 1500 | `HURRY_UP` 1000 |
| 6 | Pause rows RESTART / RETIRE ask `ARE YOU SURE? YES/NO` (NO first, Circle cancels); YES on RESTART spends a continue and opens the stage card | RESTART / RETIRE acted at once; RESTART did not spend a continue; Circle was OK | ST_PAUSE: Circle/START resume; Cross/Square/Triangle on RESTART or RETIRE open ARE YOU SURE? (NO first, LEFT/RIGHT toggles, Circle cancels); YES on RESTART spends one continue and opens the stage card, YES on RETIRE goes to the title; OK on EXIT resumes at once; no dialog at start of pause |
| 7 | GAME OVER: OK = Cross/Square/Triangle/START, Circle = exit to title | Circle was also OK, SELECT was exit | OK group answers YES/NO; Circle (or SELECT) exits to the title |
| 8 | Hint lines: "△ ✕ ▢ OK ◯ EXIT" | Mixed X/O/TRIANGLE hints | All front-end, option, pause, fail and select hints use `X/SQ/TRI OK   O EXIT` |

Host test `ds/tests/domino2_host_dump.c` was updated for the new buttons and the pause dialog,
and got new checks: Triangle is OK, Circle is exit, UP +1 / 2 frames, DOWN −1 / 2 frames,
flat score at normal speed, no score floor below 0, the 999,999 cap, FAST day ~65%, UP scoring
in FAST, Pierre scoring the same with UP, ARE YOU SURE? (NO first, LEFT picks YES, Circle
cancels, YES on RESTART spends a continue and opens the stage card, YES on RETIRE returns to the
title, EXIT row OK resumes at once).

## 3. Seen in pcsx_rearmed on the rebuilt disc

Menu hint `UP DOWN PICK   X SQ TRI OK   O EXIT`; Cross on the menu opens SELECT CHARACTER;
Triangle on SELECT SPEED opens the stage card; the run starts; holding UP for about 50 playable
frames took the score from 0 to 26 points and it stayed at 26 with UP released; Circle in the
run laid dominoes (stock 88 -> 86) and did not pause; START opened `PAUSE!` with
`RESTART X5` / `RETIRE` / `EXIT`; Cross on RESTART showed `ARE YOU SURE?  YES  NO` with NO
highlighted; RIGHT moved the diamond to YES; Circle cancelled back to the pause rows; Cross
again and RIGHT + Cross (YES) opened the QUICK MART stage card, and Cross on the card started
the run again with 88 dominoes and 0 points. Not seen on the new disc: GAME OVER / CONTINUE?
after the day runs out, the ARE YOU SURE? dialog on RETIRE in the emulator (host test only),
a stage other than stage 1, sound by ear.

## 4. Open items

- **Done (30 Dec 2026, recompiled original, `docs/DOMINORECOMP_DEEP_DIVE.md`):** the acceleration
  tile (cell tile id 1) sets 20 ticks of the fast score state (`0x800B2E98 = 20` at `0x80019B24`
  kind 1, timer counted down at `0x8001B68C`): fast speed for about 40 frames and +3 a tick =
  +60 points, no lump bonus. Mr. Domino 2 now uses `ACCEL_TIME 40`, the +3 a tick only and no
  `+100`. Still open: the deceleration tile (kind 2) sets 5 ticks of the slow score state while
  the measured half-speed lasts about 120 frames; the sequel keeps `TILE_TIME 150` for now.
- **Done (30 Dec 2026):** the score clear at file label `0x80027980` is `0x8002717C`
  (`score = 0`). The EXE never calls it; every stage overlay calls it in its stage entry/retry
  code: `STAGE01.BIN` `0x800C214C` and `0x800C2154` (handler `0x800C2128`, reached from the stage
  table `0x80010018`), `STAGE02.BIN` `0x800CD67C`, `STAGE04.BIN` `0x800C21FC`, `STAGE05.BIN`
  `0x800C9334`, `STAGE06.BIN` `0x800C25EC`, `STAGE14.BIN` `0x800C2144`/`0x800C2154`. No caller
  sits in reset-tile code, so the RESET tile does not clear the score and the sequel already had
  it right.
- **Open:** the clear bonus at `0x80021808` is `score_add((stock - 88) x 10)` (`0x800A5E3C`,
  `0x800B7E74`); the longplay results screen shows `+ 9500`, which this does not yet explain.
- The OPTION list in the original has 4 rows; the sequel keeps its extra OPENING row.
- Hints use ASCII letters (`X SQ TRI OK   O EXIT`); the original draws the glyphs
  △ ✕ ▢ ◯.
- The original's HURRY UP flash length on stages 2-6 was not measured (stage 1: ~1000 frames).
- START on the OPTION rows acts as exit in the sequel; the original's OPTION hint does not
  list START.
