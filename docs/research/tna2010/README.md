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
  finishers, five-phase submissions, pin clips, and what ICW changed. **26 December 2026, second pass (WP-7.171):**
  the ROM was taken into a match in headless DeSmuME and the loaded `move.dat` records were read from RAM: 395 records
  of 248 bytes `[u32 id][7 name slots × 32 B][20 field bytes]`; the hit window is fields[15..16] (frames, e.g. jab
  13..17, snap kick 16..21, chop 25..31; median width 8), fields[14] is the contact pose frame and fields[11] is the
  hit reaction id (18 = knockdown in 72 of 130 strike records). No damage or stun-length byte was found in the record.
  ICW's strikes now stay live for the 8-frame window instead of one frame.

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
| `move.dat` record | 248 B: `[u32 id][7 × (28-byte name + u32)][20 field bytes]`, 395 records |
| Strike hit window (fields[15..16]) | frames, median width 8 (jab 13..17, snap kick 16..21, chop 25..31, submissions 100==100) |
| Hit reaction id (fields[11]) | 18 knockdown (72 of 130 strikes), 0 light flinch (28), 19 ×17, 32 ×9, 10 ×2, 40 ×2 |
| Submission hold phases (clip pairs) | In → Cyc → Wrench → Out → Win: Arm Breaker 90/65/136/100/250, Knee Bar 70/71/–/60/130, Standing Sleeper 65/62/50/67/140 |
| Submission records in `move.dat` | In handler (11,13), Out (6,7), Win (17,53); no Cyc or Wrench record |

## Tried and not decoded

- Damage and stun length in `move.dat`: not in the 20 field bytes; no main-RAM value drops when a hit lands, so the
  health/damage system was not found. The hit window, contact frame, reaction id and action handler are proven.
- The `.tbl` hash tables, `.dsan` track payload, `.dskn` / `.dsklm` / `.mod` formats, the text `.dat` encoding,
  `ai.dat` and `tnaPhysic.dat`.
- Run in an emulator: the TNA ROM boots, reaches a match and its `move.dat` records were read from RAM in headless
  DeSmuME (0.9.12, py-desmume). Everything about the files themselves is still static decode with ndspy.

## Where the numbers are used outside the full game

The studio's Wrestling tab exports `ds/engine/wrestling/nr_wrestling.nds` (not the full-game ICW ROM). That engine now
has the same TNA timings (`wr_floor 130`, `wr_topr 130`, `wr_topr_hit 60`) and reads a `WTMG` section (three u16: floor
frames, dive length, landing frame) written from the tab's *Match timing (frames)* fields (WP-7.170). Since WP-7.171
both this engine and the full game test a strike's hit on every frame of an 8-frame window (`HIT_WIN 8`) from its hit
frame and land it once, as TNA does; since WP-7.172 the same window covers the ground attacks (two stomps, elbow drop,
leg drop) and the dropkick, and the full-game ICW plays its three submission holds in TNA's five phases (In, Cyc,
Wrench, Out, Win) with the measured TNA frame counts.
