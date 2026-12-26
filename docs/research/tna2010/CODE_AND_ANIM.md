# TNA Impact: Cross the Line (DS): the ROM layout, the move database and all 1,024 animation clips

Research note, 26 December 2026. Deep dive on the reference ROM the owner sent
(`drive.google.com/file/d/18oWhg0DYSMwdYtYxlnv_xgTz41V95_wQ`): the whole NitroFS was parsed with `ndspy`, every
`.dsan` clip header was read, and the compiled move database in `world/structor3/` was opened.

**The ROM is copyrighted game data.** It stays outside the repository (`/tmp/icwres2/rom.bin` on this machine).
No ROM, no extracted model, no animation and no game table is committed here. Only offsets, sizes, counts, names and
numbers are written down.

Game: `TNAIMPACTCRL` (TNA Impact: Cross the Line), code **BTXE** (`BTXES5`), Rev.00, 67,108,864 B (64 MiB),
md5 `13a49d0ddc0fddb511a1a249542b20a6`.

## 1. NitroFS: 2,892 files in 46 folders

| Top folder | Files | What it holds |
|---|---|---|
| `characters/Ch_Male/` | 1,076 | 1,024 `.dsan` animation clips, 55 `.dskn`, 2 `.dsklm` |
| `cutscenes/` | 574 | Mobiclip video packages (`.pak`) |
| `world/tex/` | 348 | textures (`.z`) |
| `world/mesh/`, `world/` | 63 + 63 | mesh files, scene files (`.iof` / `.xof`) |
| `world/structor3/` | 30 | **the game-data tables** (`.dat` / `.tbl`) |
| `data-nocomp/` | 17 | 15 wrestler `.mod` models, `sound_data.sdat`, `TNA_Intro2.mod` |
| `stories/` | 18 | one `.pak` per wrestler |
| `text/` | 7 | English, French, German, Italian, Spanish, Japanese, debug |
| `images/` | ~430 | HUD, front end, menu backgrounds in five languages, tutorial cards |

By extension: `.z` 1,081, `.dsan` 1,024, `.pak` 593 (574 cutscenes + 18 stories + 1 credits), `.dskn` 55, `.iof` 32,
`.xof` 31, `.dat` 24, `.mod` 16, `.tbl` 15, `.flz` 8, `.fz` 8, `.dsklm` 2, `.txt` 1, `.sdat` 1.

## 2. Code and the data tables

The ARM9 image (RAM `0x02000000`, entry `0x02000800`) is **634,520 B**; the ARM7 is 160,048 B. There is a single
32-byte ARM9 overlay at `0x01ff9620` (no code). So the game code is one ARM9 image, not an overlay chain.

The ARM9 holds 1,090 printable strings. The loaders name the file formats:
`%s/%s.dsan`, `%s/%s.dskn`, `%s/%s.dsklm`, `%s/%s.dstex`, `%s/%s.z`, `/world/mesh`, `/world/tex`. The move system names
its categories **`standing`, `ground`, `grappling`, `running`, `turnbuckle`, `corner`, `xropes`, `assailant`, `victim`,
`reverseRope`**, and its actions `MoveToRopeAction`, `MoveToTurnbuckleAction`, `TargetedMoveStateAction`,
`FinisherAction`. Animation names used by the code include `IdleStance_04`, `WalkFwd_01`, `WalkBack_01`, `WalkLeft_01`,
`WalkRight_01`, `RingJumpOverRopes_01`, `CageClimbToTop`, `TeamTagPartnerRight_A_01`, `ReactHitFrntMid_05`,
`ReactKnockdownFrnt_05`, `IdleGrndFaceup_01`, `TBYankDown`, `X_RopeIdle_Shared_01`. Stub tables are called `animStubs`
and `toolStubs`.

`world/structor3/` (the compiled move database):

| File | Bytes | Role |
|---|---|---|
| `move.dat` / `move.tbl` | 97,960 / 4,252 | **move and animation stub database** (section 3) |
| `character.dat` / `character.tbl` | 23,400 / 140 | action / moveset names (section 3) |
| `animStubs.dat` / `animStubs.tbl` | 40,400 / 16,642 | animation stubs |
| `toolStubs.dat` / `toolStubs.tbl` | 28,252 / 16,642 | tool stubs |
| `ai.dat` / `ai.tbl` | 19,008 / 292 | AI data |
| `adf.dat` / `adf.tbl` | 137,752 / 8,288 | arena/world definition data |
| `dsmat.dat` / `dsmat.tbl` | 23,296 / 4,180 | material table |
| `sounds.dat` / `sounds.tbl` | 2,688 / 158 | sound events |
| `tnaPhysic.dat` / `tnaPhysic.tbl` | 400 / 28 | physics constants |
| `weapon.dat` / `weapon.tbl` | 216 / 82 | weapon table |
| `playerstart.dat`, `corner.dat`, `dsls.dat`, `dsps.dat`, `wpnSpwnPnt.dat` | 48, 4, 96, 1,840, 8 | spawn / rope / prop points |

Other data: `data-nocomp/*.mod` start with `MODSN3\n\0` (15 wrestler models, from 572,556 B for `abys.mod` to
1,868,080 B for `jayl.mod`); `sound_data.sdat` is 12,811,040 B; `text/English.dat` (320,340 B), French (325,532),
German (354,652), Italian (328,760), Spanish (350,296), Japanese (60,756), debug (63,676) begin with a u32 offset
table (`1e 07 00 00 7c 1c 00 00 …`), so the text is not plain ASCII; `world/*.iof` / `.xof` are the scene object
lists for the venues (`01Arena`, `02Japan`, `03Mexico`, `04Armory`, `05England`, `06Free`, `07_Vegas`, `08UltimateX`,
`09Cage`, `Prototype`) and the weapons (`bat`, `chair`, `guitar`, `kendostick`, `lighttube`, `stopsign`, `bottle`).

## 3. The move database (`move.dat`, `character.dat`)

`move.dat` is a stream of named records and numeric blocks, with a 4-byte header word (`0x111c`):

- **Name record** (32 bytes): a 28-byte buffer and a 4-byte id. The id is `-2` (`fe ff ff ff`) or `-1` (`ff ff ff ff`).
  Bytes after the NUL are left over from the string that was written before it, so a record can look like
  `"IdleStance_04\0_V_01\0"`; only the part before the first NUL is the name. **Names longer than 27 characters
  overwrite the id word**: a 28-character name leaves `0xffffff00` and a 30-character name such as
  `ApronRingAttackHurricanrana_A` leaves `0xffff0041` (`A\0` + `ff ff`), so the id can be used to find names only up
  to 27 characters and a long name runs up to 31 characters into the id.
- **Numeric block** (24 bytes), placed after a group of name records. Example block: `66 02 00 00 00 0a 05 08 06 07 00 12
  05 00 0d 39 39 00 00 00 08 1b 00 00`. A clean walk of the file (2,765 names, 394 groups) finds **394 complete blocks
  and one 20-byte partial block at the end** (the file is 97,960 B; 4-byte header `0x111c`). Measured layout:

| Offset | Size | What it holds |
|---|---|---|
| +0 | u16 | 27 distinct values: `0x266` 142, `0x333` 93, `0x1eb` 33, `0x4cc` 23, `0xc00` 23, `0x400` 19, `0x666` 15, `0x999` 9, `0x800` 9, `0x2b8` 9, `0x599` 2, `0x451` 2, and 15 values seen once (`0x30a`, `0x385`, `0x3ae`, `0x47a`, `0x51e`, `0x547`, `0x63d`, `0x733`, `0x75c`, `0x785`, `0x7ae`, `0x7d7`, `0x8cc`, `0xb0a`, `0xb33`). Read as bytes it is `0x66` + `0x02` and so on; as 2-bit fields the common values look like masks (`0x266` = 2,1,2,1,2,0; `0x333` = 3,0,3,0,3,0; `0x999` = 1,2,1,2,1,2; `0x4cc` = 0,3,0,3,0,3). Not confirmed |
| +2 | 2 bytes | always `00 00` |
| +4 | 2 bytes | `0` (387), `5` (6), `2` (1) |
| +5, +6, +7 | 3 bytes | small numbers 0..30: +5 is 10 (216), 0 (118), 5 (57); +6 is 0 (93), 5 (76), 7 (45), 4 (32), 8 (29); +7 is 10 (143), 8 (67), 15 (57), 0 (55), 7 (25) |
| +8, +9 | 2 bytes | pairs: (6,7) 150 times, (3,4) 130 times, (29,0) 61 times, then (17,13), (11,53) ... |
| +11 | 1 byte | 18 (180), 0 (144), 19 (36), 13 (11), 32 (9) ... |
| +12, +13 | 2 bytes | +12 is 0 (312) or 5 (62); +13 is 0 (390) or 40 (4) |
| +14, +15, +16 | 3 bytes | +14 is 1..28 (17 ×109, 19 ×100, 27 ×29, 18 ×27, 16 ×24); +15 and +16 are 0 (about 178 each), 100 (14 and 17), or small (15..33) |
| +17..+19 | 3 bytes | always `00 00 00` |
| +20, +21 | 2 bytes | look random: 0..255, no value repeats much (u16 range 0x0405..0xe5f3); maybe an id, hash or seed |
| +22, +23 | 2 bytes | always `00 00` |

The meaning of the fields is **still not decoded** (the values above are counts of bytes, not a mapping to hit frame, damage or stun).
  The code that walks `move.dat` was not found: the move table is loaded through the generic `/world/structor3/` `.dat` + `.tbl`
  loader (`%s%s.tbl` / `%s%s.dat` strings at `0x02090818`, loader at `0x0201b6e4`), and the table-list constant
  `0x0207c9c0` holds `animStubs`, `toolStubs`, `move`, `sounds`, `adf`. The TNA ROM now **boots in headless DeSmuME
  (0.9.12, py-desmume)** to the TITLE / Cross the Line screen, so the runtime `move.dat` structures can be read from RAM
  at a later time; the tables are not loaded at the title screen (the `0x266 …` block signature is not in main RAM in the
  first 1,500 frames).

A name-record group is one **move stub**: the attacker clip, the victim clip, the victim's knockdown, the lying
poses, the entry clip, the miss clip and the move **class**. All **394 groups have exactly 7 names**; 215 end in a
`C...` class tag and 179 end in the literal `None`. Example group (first records of the file):

```
AerialBackToss_A_01   AerialBackToss_V_01   IdleStance_04   IdleGrndFaceup_01
GrappleIn_A_01        AerialBackToss_A_01   CGrabAerial      <24-byte block>
```

`move.dat` references **567 unique animation names** and these move class tags (count in brackets):
`CGStandCounter` (35), `CGrabAerial` (30), `CGrabStand01` (19), `CPunchRightHigh` (18), `CGSuplex` (16),
`CGrndMidRight` (14), `CGrndMid` (11), `CKick1` (10), `CGrabStndRvsSplx` (10) *(reverse suplex)*,
`CGrabAerialRt` (8), `CGrabAerialLft` (7), `CGrabStand06` (7), `CGrabStndRvrsP` (6), `CGrndLwLegFlpOvr` (5),
`CGrabStand05` (4), `CGrndHigh` (3), `CGrabPEyeRake` (2), `CGrndMidNutPLft` (2), `CGrabKAtmDrp` (2),
`CGrndMidChkSlamL` (1), `CGrndLow` (1), `CGrndDblFtKickdn` (1), `CXGrab` (1). Two more examples found in the
same file: `AerialJawbreaker_A_01/V_01`, `PowerGrabHurricanrana_A_01/V_01`, `sig_styles_vsneckbreaker_A/V`,
`RopeSlingShotSpear_01`, `ApronRingAttackHurricanrana_A/V`.

`character.dat` is the action / moveset name table: **378 unique tokens** in the same NUL-terminated style, e.g.
`ClimbRopesFast`, `wBigBoot`, `wKick1`, `wPunchChopStrong`, `PunchBigRight`, `ScoopSlam`, `StandTRack`,
`MPressToss`, `LockUp`, `HipToss`, `ShoulderBreak`, `LHeadbutt`, `LChokeSlam`, `LIrishWhip`, `FBlackHoleSlam`,
`RDropkick1Leg`, `RClothesline`, `RSwingDDT`, `AerialCrossBody`, `TiltAWhirl`, `LegDrop`, `GroundStomp`,
`ElbowDrop`, `GroundPunch`, `GKickBack`, `GSubChinLock`, `GAchilles`, `GPickUpFaceUp`, `TBFlyingFArm`, `TBClubSmash`,
`TBLegDrop`, `TBElbowDrop`, `CrnMonkeyFlip`, `CrnButtBump`, `AprnKickIn`, `AprnPunchIn`, `AprnFlyShould`,
`XKick2Feet`, `XRope2RopeGrab`, `XGrabOpponent`, `ClimbRopesSlow`, `wVerticalSuplex`, `wStandSleeper`, `Pin`,
`Invalid`. The letter prefixes are move-set slots (`w` basic, `L`/`R` left/right hand, `G` ground, `TB` turnbuckle,
`Crn` corner, `Aprn` apron, `X` cross-rope).

The `.tbl` files look like hash/bucket tables for the same string keys: `character.tbl` starts
`10 05 00 00 14 05 00 00 …`, `move.tbl` starts `f1 00 00 00 f8 00 00 00 4a 03 ff 07 …`. Their lookup function was
not decoded.

## 4. The `.dsan` animation clip

All 1,024 animations live in `characters/Ch_Male/`. Each `.dsan` starts:

```
+0  u32  0x1d            magic (same word opens the .dsklm skeleton files)
+4  u32  frame count     clip length; 1,024 files range 1..1,530 frames, median 90
+8  …                    key/track payload (not decoded)
```

Shortest clips are single-pose one-frame entries; the longest is `SubGrndKickBalls_A` at **1,530 frames** (25.5 s at
60 fps). Examples: `AJST_Idle` 41, `IdleStance_04` 76, `IdleGrndFaceup_01` 75, `IdleGrndFacedownGetup_01` 55,
`Punch_A` 43, `Punch_V` 25, `ReactHitFrntMid_05` 35, `ReactKnockdownFrntHigh_02` 111, `AerialCrossBody_01` 60,
`AerialCrossBody_02` 50, `AerialCrossBodyMiss_01` 95, `TBClimb_01` 87, `TBClimb_02` 183, `TBIdle_01` 69.

## 5. The clip library: 1,024 clips, 217 two-man move pairs

Naming: `<Move>_A[_nn]` is the **attacker (giver)** clip, `<Move>_V[_nn]` the **victim (taker)** clip. Numbered
phases (`_A1`, `_A2`, `_A3`, `_V1` … `_V4`) split a long move, and clips without a suffix are singles.

| Set | Files | Clips | Frame median (min–max) |
|---|---|---|---|
| Attacker `_A` | 259 | 249 in paired bases | 120 (25–600) |
| Victim `_V` | 260 | 251 in paired bases | 125 (10–661) |
| Single clips | 505 | 499 single bases | 60 (1–399) |
| **Total** | **1,024** | 217 paired bases (bases with both an `_A` and a `_V` clip) | 90 (1–1,530) |

**The big difference from SmackDown vs. Raw 2010: TNA authors both clips in lockstep.** In **130 of the 217 paired
bases** the attacker and victim clips are the same length to within 2 frames, and the median victim/attacker ratio is
**1.00**. SvR gives the giver a short clip (median 20 frames) and the taker a long one (median 121, about 6:1). Here
both wrestlers play the same timeline: the attacker's lift/slam and the victim's sell are cut to the same frame count,
e.g. `GrabBackSlam_A_01` / `_V_01` 140/140, `GrabChokeSlam` 105/105, `GrabTiltAWhirl` 140/140,
`PowerGrabHurricanrana` 125/125, `Snapmare` 199/199, `TopRopeHurricanrana` 220/220, `TopRopeVerticalSuplex` 219/219.
Where they differ they are usually still within 1.5:1; the exceptions are short sells of strikes (`Punch` 43/25,
`AttackStrongClothesline` 74/68) and long victim bumps (`GrabScoopSlam` 100/153, `GrabTossSlam` 133/187,
`GrabHipToss` 275/311, `PowerGrabPowerBomb` 170/92, `PowerGrabSuplex` 160/128).

| Category | Pairs | A median | V median | A range | V range |
|---|---|---|---|---|---|
| Submission (`Sub*`: In/Cyc/Wrench/Out/Win phases) | 56 | 99 | 100 | 28–305 | 10–276 |
| Signature (`sig_*`, `BKRT_*`, `JMSS_*`, `STNG_*`) | 28 | 95 | 94 | 30–240 | 30–195 |
| Grab (`Grab*`, `PowerGrab*` separate) | 27 | 132 | 136 | 40–275 | 40–311 |
| Finisher (`Fin_*`) | 24 | 200 | 184 | 46–600 | 27–661 |
| Corner (`Corner*`) | 15 | 107 | 116 | 45–240 | 23–240 |
| Ground (`Grnd*`) | 13 | 92 | 98 | 25–252 | 51–311 |
| Power grab (`PowerGrab*`) | 11 | 125 | 125 | 87–267 | 70–221 |
| Aerial (`Aerial*`) | 5 | 89 | 146 | 33–112 | 110–149 |
| Top rope (`TopRope*`) | 4 | 208 | 208 | 115–220 | 115–220 |
| Apron | 3 | 176 | 75 | 68–190 | 68–144 |
| Cross-rope (`X_*`) | 3 | 125 | 90 | 47–168 | 90–150 |
| Attack (`Attack*`) | 2 | 74 | 149 | 44–300 | 68–230 |
| Rope (`Rope*`) | 2 | 172 | 140 | 103–240 | 80–200 |

Further paired single moves: `GrappleIn` 30/47, `GrappleCyc` 128/128, `GrappleOut` 48/48, `GrabLockUpCyc` 115/115,
`GrabLockUpOut` 40/40, `GrabIrishWhip` 99/74, `GrabScoopPileDriver` 180/223, `GrabStandReverseSuplex` 170/170,
`GrabPunchCounterEyeRake` 120/120, `GrndPickupFaceup`, `GrndPickupFacedown`, `GrndCounterHigh`, `GrndCounterLow`,
`PunchCounterShoulderFlip` 183/183, `KikitaClutch` 190/190, `StingerSplash` 38/38, `Snapmare` 199/199,
`TeamTagPartnerLeft` / `Right` 50/50, `TBYankDown` 127/114, `TBYankDownFaceout` 83/165,
`TBAttackHurricanrana` 128/140, `TBAttackCrossBody` 81–156/142.

**Phased finishers** (the `_A1..` / `_V1..` clips are the numbered pieces of one move):

| Move | Attacker clips (frames) | Victim clips (frames) |
|---|---|---|
| `Fin_Gore_Rhino` | A 409, A1 200, A2 130, Out_A, Pin_A 32, Taunt_A | V 661, V1 200, V2 208, V3 95, V4 155 |
| `Fin_StylesClash_AJ` | A 600, A1 135, A2 135, A3 199 | V 600, V1 135, V2 95, V3 199 |
| `Fin_BlackHoleSlam_Abyss` | A, A1, A2, V1, V2 (same schema) | |
| `Fin_CradleShock_Sabin` | A 574; plus `Fin_CradleShockKickout_Sabin_A/V` 133/133 | |
| `Fin_Unprettier_Cage` | A 475, `Fin_UnprettierCyc_Cage_A` 470; `Fin_UnprettierKickout_Cage_A/V` 106/106 | |
| `Fin_Payoff_Roode` | `Fin_PayoffWin_Roode_A` 275 / `_V` 136 | |
| `Fin_TheStroke_Jarrett` | `Fin_TheStroke_Jarrett_Pin` 45 | |
| `Fin_GringoKiller_Homicide` | `Fin_GringoKiller_Pin_V` 110 | |

So a finisher in TNA is not one clip: it is a grab, a lift, a slam, a **pin** piece and a **win / kick-out** piece,
each a separate pair of clips. The signed finisher names are `Gore_Rhino`, `StylesClash_AJ`, `BlackHoleSlam_Abyss`,
`AngleSlam_Angle`, `AtomicLegDrop`, `Bookend_BookerT`, `BorderToss_Hernandez`, `CradleShock_Sabin`,
`DeathDrop_Sting`, `DragonSuplex_Lethal`, `GringoKiller_Homicide`, `HangmansNeckbreaker`, `MuscleBuster_Joe`,
`Payoff_Roode`, `ReverseDDT_BrotherDevon`, `TheStroke_Jarrett`, `Unprettier_Cage`, `WA4_Shelley`, `8SecondRide_Storm`
(24 `Fin_*` paired bases).

**Submissions** are five-phase pairs: `In` (lock it in), `Cyc` (loop), `Wrench` (tighten), `Out` (release) and
`Win` (tap-out ending). Measured examples:

| Hold | In A/V | Cyc A/V | Wrench A/V | Out A/V | Win A/V |
|---|---|---|---|---|---|
| Ankle Lock | 190/182 | 199/199 | 128/128 | 134/134 | 305/276 |
| Cross Arm Breaker | 98/98 | 64/64 | 135/135 | 100–113/100 | 249/199–203 |
| Arm Breaker | 85–99/84–99 | 65/65 | 136/136 | 100–101/100–101 | 250/199–204 |
| Chin Lock | 83/83 | 86/86 | – | 95/95 | 57/157 |
| Standing Sleeper | 65/65 | 62/62 | 50/50 | 67/67 | 140/139 |
| Torture Rack | 107/107 | 53/54 | 28/28 | 88/100 | 205/165 |
| Knee Bar | 70/70 | 71/71 | – | 60/60 | 130/130 (`WinOut`) |

**Pin family:** `GrndPinInLeft/Right` 55/56, `GrndPinCycLeft/Right` 110/110, `GrndPinBreakOutLeft/Right` 137–138,
`GrndPinWinOutLeft/Right` 156/157, `GrndPinJumpIn` 78.

## 6. What ICW took from this pass

The DS ICW match already gives a two-man move a short giver recovery from SmackDown vs. Raw 2010 (`PAIR_TAIL 14`).
TNA's clips say the same thing about the **victim's time on the mat** and the **top-rope dive**, and those two were
still on the SvR numbers:

- **Taker's floor time.** TNA's lying idle is `IdleGrndFaceup_01` = **75 frames** and the get-up is
  `IdleGrndFacedownGetup_01` = **55 frames**: **130 frames** from lying to standing. ICW used
  `S_DOWN 240 + (100 - health)` (240–340 frames) after a two-man move. `match.c` now has
  `#define DOWN_BASE 130` and the taker goes into `S_DOWN(DOWN_BASE + (100 - health))` (130–230 frames).
- **Top-rope dive.** TNA's aerial crossbody is `AerialCrossBody_01` = **60 frames** (and `_02` = 50;
  `TBClimb_01` = 87, `TBIdle_01` = 69). ICW's `S_TOPR` was 170 frames with the landing at frame 98, and its length
  was the reason the taker's down time had been left long. `match.c` now has `TOPR_DUR 130` and `TOPR_HIT 60`:
  climb 28 + pose 12 + fly 20, land at frame 60, then 70 frames down and the get-up. A rival downed by any two-man
  move is still on the mat (130 frames minimum) when the dive lands.

Verified in a headless DeSmuME test build (`-DMATCH_TEST -DMOVE_TEST`, states read from RAM at `0x02355710`, 580 B
per wrestler, state/t/dur/health at +32, `frame` at `0x023104c4`):

| Move | Giver | Taker |
|---|---|---|
| DDT (dur 100) | `FIN_A` to t=60, then `GETUP 70` | `FIN_D` to 100, then `DOWN 147` (health 83) |
| Chokeslam (dur 130) | `IDLE` at t=102 | `FIN_D` to 130, then `DOWN 162` (health 68) |
| Belly suplex (dur 130) | `IDLE` at t=60 | `SUP_D` to 130, then `DOWN 173` (health 57) |
| Neckbreaker (dur 100) | `GETUP 70` at t=60 | `FIN_D` to 100, then `DOWN 183` (health 47) |
| Top rope (`TOPR_DUR 130`) | lands at t=60, `GETUP` at t=130, then `COVER` | `DOWN` kept, becomes `PINNED` |

The top rope was measured with a temporary early trigger in the `MOVE_TEST` script (reverted before the release
build; the dive code is the permanent one). Shots: `ds/artifacts/icw_wrestling/screens/icw_tna_pair_down.png`,
`icw_tna_topr_land.png`. The constants are compile-time, not exposed in the editor.

**Not changed:** the giver's `PAIR_TAIL 14` (SvR) stays, because TNA's giver/victim lockstep is a different editing
style and the SvR early release was itself a measured improvement. The submission phases (In/Cyc/Wrench/Out/Win)
and the finisher pin/win phases were not added to ICW this pass; they are the clearest next feature.

**The same numbers in the studio's exported game (WP-7.170).** The Fight tab's *Export 3D wrestling DS ROM* does not
export the full-game `ds/icw_source` ROM: it patches the studio roster block into the smaller prebuilt engine
`ds/engine/wrestling/nr_wrestling.nds` (source `ds/engine/wrestling/source`, 1,320-line `match.c`), which still had
`S_DOWN 240 + (100 - health)` / `260 + (100 - health)` and a 170-frame top-rope dive with the landing at 98. That engine
now has `wr_floor = 130`, `wr_topr = 130`, `wr_topr_hit = 60` (climb 28, pose 12, fly 20, land at 60, 70 frames down),
and reads a new **`WTMG`** section of the data block: three little-endian u16 - floor time, dive length, landing frame -
written by `NR.buildDSWrestling` (`ds/kit/nrkit.js`) when the project sets `floorFrames` / `topRopeFrames` /
`topRopeLand` (defaults `NR.WRESTLE_TIMING()` 130 / 130 / 60), clamped to 60..255, 100..250 and 20..(dive - 70).
The Wrestling tab (`ds/editor/editor_fight.js`) shows the three fields under *Match timing (frames)*, so a non-coder
can change them without a rebuild. Without the section the engine defaults stand (the same TNA numbers), so older
projects behave the same. Seen in headless DeSmuME (engine MOVE_TEST build, states from RAM at `w` 0x022979b8, stride
500 B, state/t/dur/health at +24): default engine - chokeslam taker `DOWN 145` (health 85), neckbreaker `DOWN 162`,
`DOWN 182`, suplex `DOWN 221`, last pair `DOWN 154`; top rope dur 130, lands at t=60, `GETUP` at t=130, then
`COVER`/`PINNED`. With a `WTMG` block `[200, 160, 90]` patched into the test ROM - taker `DOWN 213` (health 87),
`228` (72), `246` (54), `221` (37); top rope dur 160 and `GETUP` at t=159 of 160. Rebuilt engine ROM 1,486,960 B, md5
`95699adb9baf6d80d4dd7b7290fcb5cf`. Not seen: the RG DS Plus, DraStic, sound by ear, real-pad play, the feel in the
hands, CPU play. The full-game `ds/icw_source` constants `DOWN_BASE` / `TOPR_DUR` / `TOPR_HIT` stay compile-time.

## 7. Still not decoded, and the next steps

- **The 24-byte numeric blocks in `move.dat`**: layout measured (section 3); the field meanings (hit frame, damage,
  stun, reversal) are still unknown. Next: read the parsed structures from RAM after the TNA ROM reaches a match (the ROM
  boots to the title in headless DeSmuME), or disassemble the function that walks the loaded `move` table.
- **`.tbl` hash/bucket tables** in `world/structor3/` (lookup function not found). The u16 stream after an 8-byte header
  (two u32: e.g. `move.tbl` 241 / 248, `character.tbl` 1296 / 1300, `tnaPhysic.tbl` 96 / 100; always +4) contains many
  `0xffff` words and values with the high bit set (`0x8003` ...), so a plain list split on `0xffff` does not fit; treat
  as undecoded.
- **`.dsan` track payload** after the frame count (keys, bones, curve format); `.dskn`/`.dsklm` skeleton and `.mod`
  model formats; the text `.dat` encoding (offset table at the head).
- **`ai.dat`** AI scripts (19,008 B) and `tnaPhysic.dat` (400 B).
- **In-clip impact frame** (which frame inside `_A`/`_V` the hit lands on) is still a table question, not a clip
  question.
- Not booted: everything above is static decode (ndspy on the ROM file). The TNA ROM was not run in an emulator.

## 8. Commands used (not in the repository)

```
PYTHONPATH=/tmp/pylibs python3 - < ndspy 4.2: NitroFS walk (2,892 files, 46 folders), extension census,
                                   folder census, ARM9/ARM7 sizes, overlay table, ARM9 string dump
PYTHONPATH=/tmp/pylibs python3 - < .dsan header scan: u32 0x1d, u32 frame count at +4; dsan_frames.json
python3 - < move.dat / character.dat record dump, token census, 24-byte block histogram
python3 - < per-base A/V pairing, lockstep count, category medians and ranges
```
