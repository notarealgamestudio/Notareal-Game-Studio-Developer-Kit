# The basketball courts: hoops on the baseline, lines on the floor

A player's report: *"the basketball games have the court lines in the air so you're only able to use half the court
and you left the goal in the corner still rather than in the middle of the Court like a real basketball Court. all
that needs fixed and they need to look like humans not blocks"*.

All three basketball games are seen from above, so each one now draws a real court: **both hoops stand on the
baselines in the middle of each end line**, every line is painted on the floor the players stand on, and the whole
painted area is playable.

## What was wrong

| game | what the player saw |
| --- | --- |
| studio arcade, `ds/kit/nrarcade.js` → `A.basketball` | The hoops sat at `HY = COURT.y0 + 14` — the top-left and top-right corners of a court that ran from `y0 = 74` to `y1 = 226`. The key, the free-throw box and the three-point arc were all drawn up against that top edge too, so the bottom three quarters of the court had no markings and the two ends were corners, not end lines. |
| DS engine, `ds/engine/basketball/source/main.c` | The court was a wood rectangle with six horizontal stripes across it, a centre stripe, and each hoop drawn as a 99-pixel pole through the middle of the court with a backboard beside the rim. The players were two rectangles (an 8×12 body and a 6×6 head). |
| SNES engine, `snes/basket/src/main.c` | Both hoops were sprites at `y = 70`, i.e. **26 pixels above the top of the painted court** (which starts at y = 96): goals floating in the air in the top corners. The play bounds (`CY0 116 .. CY1 204`) also stopped short of the painted floor (`101 .. 210`). |

## What it is now

**Studio (`ds/kit/nrarcade.js`)**
- `HY = (COURT.y0 + COURT.y1) / 2` (150 on the 320×240 canvas), so each rim is on its end line, mid court.
- The court is drawn as: outer rectangle (sidelines + baselines), half-court line, centre circle at `(W/2, HY)`,
  a 52×54 key from each baseline with its free-throw circle, a three-point arc of radius 78 around each rim
  (right half at the left end, left half at the right end), a backboard bar on the baseline and the rim ring.
- Shooting, dunk range, steals, shot arcs and the AI drive all measure to `(hoop, HY)` now instead of `HY + 30`
  or the old `140` line, and the tip-off spots after a basket are centred on `HY`.

**DS (`ds/engine/basketball/source/main.c`)**
- `TOP 40`, `FLOOR_H 140`, `HOOP_Y = TOP + FLOOR_H/2` = 110: the sidelines, baselines, half-court line, centre
  circle, keys, free-throw circles and three-point arcs are all drawn on that floor, and the horizontal stripes
  and the centre "charge paint" bar are gone.
- Each hoop is a backboard bar on its baseline plus a rim ring centred on `HOOP_Y`; the pole through the court
  is gone.
- Players are people: shadow, shorts, shoes, jersey, arms, head and hair, and the figure is pushed down so a
  player on the near sideline never draws above the floor.

**SNES (`snes/basket/src/main.c`)**
- `HFY 152` (the middle of the painted key) and the hoops drawn at `HFY - 11`, so the rim sits on the end line.
- Play bounds `CY0 104 .. CY1 208` — the whole painted floor instead of its middle band.

## Tests

- `node ds/tests/test_basketball.js` — 20 checks, including "hoops stand on the end lines, half-way down the
  court", "no court line is drawn above the floor" and "both keys are centred on the end lines" (the court draw
  calls are recorded and checked).
- `node ds/tests/test_basket_court.js` — builds the **real** DS drawing code on a PC (`ds/tests/host/nds.h`
  stands in for libnds), renders a frame and checks 22 things about it: both sidelines, both baselines, the
  half-court line, the centre circle, no line above the floor, both rims centred on their end line, backboards on
  the baselines, floor with no gaps, the play box inside the paint, and that a player is hair + head + jersey +
  shorts + shoes rather than a block.
- `snes/tests/test_basket_snes.py` still needs the built ROM; the court change there was checked by rendering
  the generated BG tiles and the hoop sprites at their new coordinates.

## ROMs

The DS `.nds` and SNES `.sfc` binaries in the repo were **not** rebuilt: this machine has no BlocksDS/ARM or
65816 (wla-dx) toolchain. The source is fixed and the DS engine's court is verified by rendering that source,
but the committed ROMs keep the old court until they are built on a machine with the toolchain.
