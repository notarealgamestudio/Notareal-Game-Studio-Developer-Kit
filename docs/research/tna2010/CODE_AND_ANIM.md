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

`move.dat` is **395 records of 248 bytes** (395 × 248 = 97,960 B, the whole file, no partial record).

- **Record** (248 bytes): `[u32 id][7 name slots × 32 B][20 field bytes]`.
  - `+0` u32 **id**: 395 unique values `0x00df..0xfff7` (record 0 = `0x111c`, record 394 = `0x1017`). This is the "random-looking"
    word the earlier pass read at block `+20`: it is the **next record's id**, not part of the field block.
  - `+4..+227` **7 name slots** of 32 bytes: 28-byte NUL-padded name + 4-byte animation value (`0xfffffffe` = −2 =
    not loaded). A name longer than 27 characters runs into the value word (e.g. `ApronRingAttackHurricanrana_A`). 2,765
    slots, 514 distinct animation names plus 24 class tags (25 with `None`): `None` 180, `CGStandCounter` 35,
    `CGrabAerial` 30, `CGrabStand01` 19, `CPunchRightHigh` 18, `CGSuplex` 16, `CGrndMidRight` 14, `CGrndMid` 11,
    `CKick1` 10, `CGrabStndRvsSplx` 10, `CGrabAerialRt` 8, `CGrabAerialLft` 7, `CGrabStand06` 7, `CGrabStndRvrsP` 6,
    `CGrndLwLegFlpOvr` 5, `CGrabStand05` 4, `CGrndHigh` 3, `CGrabPEyeRake` 2, `Counter_Kick` 2, `CGrndMidNutPLft` 2,
    `CGrabKAtmDrp` 2, `CGrndMidChkSlamL` 1, `CGrndLow` 1, `CGrndDblFtKickdn` 1, `CXGrab` 1. All 395 records have
    exactly 7 slots and 20 field bytes.
  - `+228..+247` **20 field bytes** (indices 0..19 below).
- Example record (record 0, fields `66 02 00 00 00 0a 05 08 06 07 00 12 05 00 0d 39 39 00 00 00`):
  `AerialBackToss_A_01` (attacker clip), `AerialBackToss_V_01` (victim clip), `IdleStance_04` (stance),
  `IdleGrndFaceup_01` (lying), `GrappleIn_A_01` (entry), `AerialBackToss_A_01` (miss), `CGrabAerial` (class).

**Runtime (headless DeSmuME 0.9.12, py-desmume, match reached through START / A presses).** The file is copied
verbatim to main RAM `0x022014cc` (97,960 B). The wrestler structs are at `0x021997a4` and `0x021a003c` (stride
0x898). When a move runs, its 248-byte record is copied to `0x02199a30` (= struct + 0x28c), with the first value word
zeroed; the fields are read as `[struct + 0x370 + i]`. The move timer is `[struct + 0x140]` in 20.12 fixed point and
advances by `0x1333` (1.2 × 4096) per frame. Example: A at frame 160 loads record 176 `AttackSideSnapKick_01`
(`33 03 00 00 00 0a 02 05 03 04 00 00 00 00 1b 10 15 00 00 00`); the timer reaches the window at frames ~190..199.

**What the 20 field bytes do** (indices are record `+228+i`, runtime `struct + 0x370+i`; readers found by register-read
callbacks and a static scan of `[rX, #0x370..#0x383]`):

| i | Size | What it holds |
|---|---|---|
| 0,1 | u16 | **Action flags** (byte 0): 27 distinct words `0x0266`, `0x0333`, `0x0666`, `0x0999`, `0x01eb`, `0x0547` ... (low byte 0x66/0x33/0xeb/0x00/0x1e...; high byte 1..12). The word is copied to a local struct at `0x204f014` and passed to the hit box query `0x2050a60` → `0x200c538`. The bit meaning is not decoded |
| 2,3 | 2 B | always `00 00` |
| 4,5 | 2 B | **Second time window** `[4]..[5]` in the same timer units: `0x204e810` returns true when `[4]<<12 <= t <= [5]<<12` (via `0x204e7f0`). `[4]` is 0 (388), 5 (6), 2 (1); `[5]` is 10 (216), 0 (118), 5 (57). Gated by flags of `struct+0xc4` (bit 4 or 0x20). Its purpose is not confirmed |
| 6 | 1 B | 0..20. Read at `0x204f344` (pushed on the stack in the strike handler) and `0x204f60c` → `0x204ecdc(obj, 2, [6])`; an event/stream parameter (sound or effect), not confirmed |
| 7 | 1 B | 0..20. Event parameter sent with the struct at `obj+0x6c` (`0x2037a9c`, `0x204f11c`, `0x204f59c`, `0x204f734`, `0x204f9a0`) |
| 8 | 1 B | **Action handler index** 0..47 into the 48-entry table at `0x020986dc` (stride 0x1c: `fn`, ., ., name ptr, u16 flags, u16, u16 group, u16, u32). 130 strike records use 3 (fn `0x204f2d4`), 151 grapple records use 6 (fn `0x204f568`), 61 use 29 (fn `0x204f980`, non-combat). Table flags are tested at `0x2049ff0` (`ldrh [entry+0x10] & mask`) |
| 9 | 1 B | **Handler sub-parameter** paired with [8]: (3,4) 130 strikes, (6,7) 151 grapples, (29,0) 61 non-combat. The handler passes it on (e.g. event value, bit test `== 3` at `0x204d978`) |
| 10 | 1 B | 0..40. Event/message word; `== 9` is a special flag at `0x204f5b0` |
| 11 | 1 B | **Hit reaction id (stun type)**: applied to the victim by `0x204e5e8(victim, [11], attacker+0x2f0)` at `0x204e5ec`: `[victim+0xec] = [11]` and a 32-byte hit struct is copied to `victim+0xf0`. The victim's reaction state (`0x204f4ec`, table entry 4) then sends the event with `[victim+0xec]`. In the 130 strike records: 0 ×28 (light flinch, no knockdown), **18 ×72 (knockdown)**, 19 ×17, 32 ×9, 10 ×2, 40 ×2. Seen in RAM: a chop with reaction 18 hit AJ at frame 473 → `[AJ+0xec]=18`, AJ on the mat for ~330 frames |
| 12 | 1 B | 0 (312) or 5 (62). Event value (`0x204d934`, `0x204f114`) |
| 13 | 1 B | 0 (390) or 40 (4). No reader found |
| 14 | 1 B | **Contact pose frame** 1..28 (17 ×109, 19 ×100, 27 ×29, 18 ×27, 16 ×24 ...): the hit box is taken from the attacker's body sampled at this frame (`0x204f024`/`0x204f1d4` → `0x2050a60(struct, [14], out)` → `0x200c538(struct, out, [14], [14])`), then tested against the target (`0x204f00c` / `0x204f3b8`) |
| 15,16 | 2 B | **Hit window start/end in frames**: `0x204f230` is true when `[15]<<12 <= t <= [16]<<12` or `[15] == [16]` (always true; submissions have 100, 100). The strike handler `0x204f2d4` polls it every frame and lands the hit once per target (`[struct+0x11c]` bit per target). Examples: `AttackJabLeftHigh_03` 13..17, `AttackSideSnapKick_01` 16..21, `AttackChop_01` 25..31, `AttackPunchHigh_04` 17..25, `AttackElbowDrop_01` 33..40, `PeleKick` 56..58. Widths over the 130 strike records: median **8** frames, range 2..35 |
| 17..19 | 3 B | always `00 00 00` |

**Not in the record: damage and stun length.** No field matched a damage or stun value: the 20 bytes are the action
flags, two timing windows, the contact frame, the handler index and parameters, and the reaction id [11]. No main-RAM
value goes down when a hit lands (a full 4 MiB diff at frames 470/474/500/600/900 after a reaction-18 hit found no
decreasing word), so the health/damage system is elsewhere and was not found. What is proven is the **hit window**
([15],[16]) and the **reaction id** ([11]).

**Submission records.** Hold moves are kept as three handler kinds, not as one strike: `In` (lock it in) uses handler
`(11,13)` with reaction 13, `Out` (release) uses `(6,7)` with reaction 0, and `Win` (tap-out ending) uses `(17,53)`
with reaction 18 or 19, e.g. `SubGrndArmBreakerInLeft_A`, `SubGrndArmBreakerOutLeft_V`,
`SubGrndArmBreakerWinLeft_A`, `SubStandSleeperIn_A`, `SubStandSleeperOut_V`, `SubStandSleeperWIN_A`. Their
`[15],[16]` window is `0,0` or `0,17` (always live). The `Cyc` (loop) and `Wrench` (tighten) phases have clips in
`characters/Ch_Male/` but no record of their own; the ground submission strikes (`SubGrndElbowDrop_A`,
`SubGrndHeadTwist_A`, `SubGrndKickBack_A`, ...) do have records with windows like 21..31, 95,95, 68,68.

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
style and the SvR early release was itself a measured improvement. The finisher pin/win phases (TNA's `Fin_Gore` is
grab + lift + slam + pin + win/kick-out clips) are still not in ICW; the submission phases are (WP-7.173 below).

**Five-phase submissions and the rest of the strike windows (WP-7.173).** TNA keeps each hold as an `In` record (lock
it in), a `Cyc` clip (the loop while the defender fights), a `Wrench` clip (the tighter phase), an `Out` record
(release) and a `Win` record (the tap-out); the clip pairs give the frame counts (section 5). The full-game ICW
(`ds/icw_source/source/match.c`) now plays those five phases on its three holds with `SUB_HOLD[3]` = { in, cyc,
wrench, out, win }: arm bar 90/65/136/100/250 (from TNA `ArmBreaker`), leg lock 70/71/70/60/130 (from TNA `KneeBar`;
TNA has no Wrench clip for it, so its Wrench phase uses the Cyc length), sleeper 65/62/50/67/140 (from TNA
`Sleeper`). In = lock it in, no escape yet; Cyc = the defender fights, 1 damage every 30 frames, the CPU can slip out
(escape chance 4/8/14 % by health, roll counter +3); Wrench = tighter (the pose bends a little further, 1 damage
every 15 frames, banner WRENCHING IT IN!); Out = release (holder `S_IDLE` after 18 frames cool, defender
`S_GETUP 70`); Win = the tap-out ending (the defender slaps the mat, then `end_match` with ... TAPPED OUT). A rope
break, an escape, a rumble or let-go goes to Out; the player's let-go ends it at once (banner LET HIM GO). The ref
calls the bell at `SUB_TAP 240` frames of holding (was 150); the 60-point escape meter stays. `S_SUB_A` only calls
`hold_frame` in `update_w`; `end_match` and `match_run` reset the phase and the hold counter.

The hit window now also covers the ground attacks and the dropkick, which TNA stores as strikes too
(`AttackElbowDrop_01` 33..40, `AttackKneeDrop_01` 37..42, `TBLegDrop` 23..27, `AttackDropkick_01` 13..22): full-game
`S_GROUND` (both stomps, the second is its own blow; the elbow drop; the leg drop) and `S_DROP`; engine `S_GROUND`
(two stomps, elbow drop, leg drop) and `S_DROP`. The full-game dropkick also stops in front of the rival (it steps
only while `dist > 0.6`): before it moved 14 x 0.075 m = 1.05 m, so a start closer than about 1.05 m passed him and
failed the facing test. Seen in headless DeSmuME (full game `-DMATCH_TEST -DMOVE_TEST` build, `w` 0x02355ef4, stride
584 B, state/t/dur/health +32/+36/+40/+44, `sub_ph` 0x02355ca4, `sub_tot` 0x02355ca0): sleeper on a fresh rival (hp
100) - In 65 -> Cyc 62 (hp 99 at t30, 98 at t60) -> Wrench 50 (hp 97 at t15, 96 at t30) -> Out 67 at sub_tot 159 (hp
94) -> holder IDLE, rival GETUP 70 at sub_tot 225; sleeper on a worn rival (hp 30) - In 65 -> Cyc 62 (29 at t30, 28
at t60) -> Wrench 50 (27, 26, 25) -> Cyc 62 (24, 23) -> Win 140 at sub_tot 241 -> match over at sub_tot 380, rival
DOWN 99999; leg drop landed once at t=29 (hp 100 -> 93); two stomps landed once each at t=8 (85 -> 81) and t=16 (81
-> 77); elbow drop once at t=28 (77 -> 70); dropkick once at t=15 (70 -> 61), rival KNOCK then DOWN 129; top rope
once at t=60 (100 -> 88), COVER/PINNED, kick-out. Engine MOVE_TEST build: stomp landed at t=14 (hp 100 -> 94) and
at t=22 (94 -> 88), elbow drop once at t=36 (100 -> 89), dropkick once at t=12 (100 -> 85, KNOCK 24), leg drop once at
t=34 (100 -> 88). The arena display-list pool `arena.c pool` went from 200,000 to
199,000 words to make 704 B in EWRAM for the new code (worst seen 189,897 words, WP-7.115).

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

**Hit window in ICW (WP-7.171).** TNA polls a strike's hit test every frame of the `[15]..[16]` window and lands it
once; the median window of the 130 strike records is 8 frames (jab 13..17, snap kick 16..21, chop 25..31). ICW landed
every strike on one fixed frame (`t == hit` in `S_CHAIN`, `S_STRIKE`, `S_KICK`, `S_LARIAT`, `S_BOOT`, `S_SPEAR`,
`S_SWING`). Both the studio engine (`ds/engine/wrestling/source/match.c`) and the full game
(`ds/icw_source/source/match.c`) now have `#define HIT_WIN 8` and `in_hitwin(t, hit)`: a blow is tested on each frame
from `hit` to `hit + 8` and lands once (`hit_done`, reset in `set_state`); the attacker's motion swing still plays on
the hit frame. Seen in headless DeSmuME (engine `MOVE_TEST` build, `nr_wt.nds`, `w` 0x02297c98, stride 0x1f8, state at
+24, health at +36): the 4-blow chain hit once per blow (rival health 100 → 95 → 88 → 78 → 73 → 68) and the chokeslam
took it 68 → 53; the engine ROM is 1,486,960 B, md5 `2740e3dbcf6f3202ccf6fc01c387ad83`, the full-game ROM 2,270,596 B,
md5 `cd207327bf067e899c3440577a020cdd`. Not seen: the handheld, DraStic, the studio page in a browser, the feel.

## 7. Still not decoded, and the next steps

- **Damage and stun length in `move.dat`**: not in the 20 field bytes (section 3). Next: find the code that reads
  `[victim+0xec]` / the health HUD and the listener of the event sent by `0x204f4ec`.
- **`.tbl` hash/bucket tables** in `world/structor3/` (lookup function not found). The u16 stream after an 8-byte header
  (two u32: e.g. `move.tbl` 241 / 248, `character.tbl` 1296 / 1300, `tnaPhysic.tbl` 96 / 100; always +4) contains many
  `0xffff` words and values with the high bit set (`0x8003` ...), so a plain list split on `0xffff` does not fit; treat
  as undecoded.
- **`.dsan` track payload** after the frame count (keys, bones, curve format); `.dskn`/`.dsklm` skeleton and `.mod`
  model formats; the text `.dat` encoding (offset table at the head).
- **`ai.dat`** AI scripts (19,008 B) and `tnaPhysic.dat` (400 B).
- **`move.dat` field blocks**: 20 bytes, not 24 (section 3); the hit window, contact frame and reaction id are proven,
  the remaining bytes are event/handler parameters.
- Run in an emulator: the TNA ROM boots to the title and reaches a match in headless DeSmuME (0.9.12, py-desmume);
  the move table, the runtime record copy and the field readers were read there. The clip library and `.tbl` files are
  still static decode only.

## 8. Commands used (not in the repository)

```
PYTHONPATH=/tmp/pylibs python3 - < ndspy 4.2: NitroFS walk (2,892 files, 46 folders), extension census,
                                   folder census, ARM9/ARM7 sizes, overlay table, ARM9 string dump
PYTHONPATH=/tmp/pylibs python3 - < .dsan header scan: u32 0x1d, u32 frame count at +4; dsan_frames.json
python3 - < move.dat / character.dat record dump, token census, 20-byte field histogram
python3 - < per-base A/V pairing, lockstep count, category medians and ranges
PYTHONPATH=... LD_LIBRARY_PATH=... python3 - < desmume.emulator: boot rom.bin, START/A keys to a match, savestate,
                                   memory.register_read/register_write to log field readers, record copies and hits
python3 - < capstone ARM disassembly of the readers and handlers at 0x204e5e8, 0x204f230, 0x204f2d4, 0x204f4ec
```
