# TNA Impact: Cross the Line (DS): the research note

The owner sent this ROM so the wrestling part of ICW can copy real numbers from a second finished DS wrestling game.
The ROM is copyrighted game data and stays outside the repository (`/tmp/icwres2/rom.bin` on this machine). No ROM,
no extracted asset and no game table is committed here.

Game: `TNAIMPACTCRL` (TNA Impact: Cross the Line), code **BTXE** (`BTXES5`), Rev.00, 64 MiB (67,108,864 B),
md5 `13a49d0ddc0fddb511a1a249542b20a6`.

## Where the numbers are

- **`CODE_AND_ANIM.md`** - the full pass (26 December 2026): NitroFS (2,892 files in 46 folders), the single 634,520 B
  ARM9 and its file/state strings, the `world/structor3/` move database (`move.dat` 97,960 B, move class tags,
  567 animation names, `character.dat` action names), the `.dsan` header (`u32 0x1d`, `u32` frame count at +4) and
  the clip library: 1,024 clips (259 `_A`, 260 `_V`, 505 singles), 217 paired move bases, **lockstep clips**
  (130 of 217 bases equal to within 2 frames; median A 120, V 125, ratio 1.00 - unlike SvR's 20/121), phased
  finishers, five-phase submissions, pin clips, and what ICW changed.

## Quick numbers for ICW

| Quantity | Value |
|---|---|
| Attacker vs victim clip median (paired bases) | 120 vs 125 frames (SvR: 20 vs 121) |
| Paired bases in lockstep (\|A - V\| <= 2 frames) | 130 of 217 |
| Lying idle `IdleGrndFaceup_01` | 75 frames |
| Get-up `IdleGrndFacedownGetup_01` | 55 frames |
| Aerial crossbody `AerialCrossBody_01` / `_02` | 60 / 50 frames |
| Turnbuckle climb `TBClimb_01` / `TBClimb_02` | 87 / 183 frames |
| Longest clip (`SubGrndKickBalls_A`) | 1,530 frames |
| Finisher phases (`Fin_Gore_Rhino`) | A 409 + A1 200 + A2 130 + Pin 32; V 661 + V1 200 + V2 208 + V3 95 + V4 155 |

## Tried and not decoded

- The 24-byte numeric blocks in `move.dat`: layout measured (27 distinct `u16` values at +0, small numbers at +5..+16, a
  random-looking pair at +20); the field meanings are unknown. 394 complete blocks + one 20-byte partial; 394 name groups
  of 7 names each.
- The `.tbl` hash tables, `.dsan` track payload, `.dskn` / `.dsklm` / `.mod` formats, the text `.dat` encoding,
  `ai.dat` and `tnaPhysic.dat`.
- The TNA ROM boots to the title screen in headless DeSmuME (0.9.12, py-desmume); it was not taken into a match, so the
  runtime tables were not read from RAM. Everything in the note is static decode with ndspy.

## Where the numbers are used outside the full game

The studio's Wrestling tab exports `ds/engine/wrestling/nr_wrestling.nds` (not the full-game ICW ROM). That engine now
has the same TNA timings (`wr_floor 130`, `wr_topr 130`, `wr_topr_hit 60`) and reads a `WTMG` section (three u16: floor
frames, dive length, landing frame) written from the tab's *Match timing (frames)* fields (WP-7.170).
