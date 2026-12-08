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
| SNES engine, `snes/basket/src/main.c` | First pass: both hoops were sprites at `y = 70`, i.e. **26 pixels above the top of the painted court** (which starts at y = 96) — goals floating in the air in the top corners — and the play bounds (`CY0 116 .. CY1 204`) stopped short of the painted floor (`101 .. 210`). Second pass (2026-12-08, the owner still saw corners): `HFY 152` put the rim 4 px above the middle of the key, the hoop sprite was a **front view** of the board with the rim under it, and its board column sat 12 px off the end line, so it read as a small block hanging in the top of the key. The player sprites were 4×4 and 6×6 slabs with 1 px limbs and no outline, which is the “players look like blocks” report. |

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
- `HFY 156`, the middle of the painted key/end line, and both hoops drawn at `piece(HX0 - 8, HFY - 7, 7, 0, 0)` (and the mirror at `HX1`): the hoop sprite's left-hand column is its board, so `-8` puts the board on the baseline and the middle of the rim on the shooting spot. The sprite itself is now a board standing on the line with the rim reaching into the court and a net under it.
- Play bounds `CY0 112 .. CY1 206`, so a whole 16 px figure stays on the painted floor.
- The player frames are redrawn: 1 px dark outline, hair and eyes, jersey with a trim hem and shoulder shading, white shorts, separated legs and shoes, front/back facings, two run frames, shoot and jump; the ball is a seamed basketball, the floor shadow is a separate frame and your marker is a solid arrow just above your player's head. Frame numbers, tile slots and palette indexes 1-4 (skin, jersey, trim, shorts — the three the kit's `patchBasket` rewrites) are unchanged, so the team-colour design panel still works.

## Tests

- `node ds/tests/test_basketball.js` — 20 checks, including "hoops stand on the end lines, half-way down the
  court", "no court line is drawn above the floor" and "both keys are centred on the end lines" (the court draw
  calls are recorded and checked).
- `node ds/tests/test_basket_court.js` — builds the **real** DS drawing code on a PC (`ds/tests/host/nds.h`
  stands in for libnds), renders a frame and checks 22 things about it: both sidelines, both baselines, the
  half-court line, the centre circle, no line above the floor, both rims centred on their end line, backboards on
  the baselines, floor with no gaps, the play box inside the paint, and that a player is hair + head + jersey +
  shorts + shoes rather than a block.
- `node ds/tests/test_basket_snes_draw.js` — compiles the **SNES engine's own** `draw()` on a PC (`ds/tests/host/snes.h`
  stands in for libsnes) and checks the OAM writes it emits: a hoop at each end, both on the end lines, the middle of
  each rim on the shooting spot, nothing drawn off the painted floor, every player on its own spot, keys level and
  centred (18 checks).
- `snes/basket/tools/render_preview.py` — renders one frame straight out of the ROM's own tiles, map and palette to a
  PNG (`_sheet.png` for the sprite frames), so the court, hoops and players can be looked at without a console.
- `snes/tests/test_basket_snes.py` still needs the emulator module (`snesrun`) that is not in this repo, so the ROM
  has not been booted here.

## ROMs

The **SNES `nr_basket.sfc` is rebuilt** (2026-12-08, PVSnesLib 4.8.0, `make` with no warnings, 524,288 B, header
checksum valid, `NRGBSKT1` patch block intact, md5 `9198cba0013729d51b47972123d4d2a1`).

The **DS `.nds` is not rebuilt**: this machine has no BlocksDS/ARM toolchain (the SDK index `pypi.wonderful.software`
does not resolve here and `/opt/blocksds` is absent), so `ds/engine/basketball/nr_basketball.nds` still contains the
old 1.5-second game until someone runs `make` in `ds/engine/basketball`. Its source is fixed and the fix is proven on
a PC by `ds/tests/test_basket_court.js`.
