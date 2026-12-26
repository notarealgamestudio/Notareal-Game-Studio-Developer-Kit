# SmackDown vs. Raw 2010 (DS): the ROM layout, the code overlays and all 2,074 animation clips

Research note, 26 December 2026. Second pass on the same reference ROM the owner sent again
(`drive.google.com/file/d/1N9RbUUIb9bDnUU6sUKSze1pDnMDjzaxQ`): this time the whole NitroFS was parsed with
`ndspy` 4.2 and every `.abca` clip header, every ARM9 overlay and the class-name tables were read.

**The ROM is copyrighted game data.** It stays outside the repository (`/tmp/icwres/svr2010.nds` on this machine).
No ROM, no extracted model, no animation and no game table is committed here. Only offsets, sizes, counts, names and
numbers are written down.

Game: `SMACKDOWN 10`, code **CXUE**, NTR-CXUE-USA, 134,217,728 B (128 MiB), md5 `6b5c66f0702a28492171cca3790bbbed`.

## 1. NitroFS: 7,709 files in 241 folders

| Top folder | Files | What it holds |
|---|---|---|
| `3D/` | 5,088 | characters (`3D/Character/ica` clips, `3D/Character/imd` models), arenas, props, textures |
| `2D/` | 1,676 | menus, HUD, logos |
| `script/` | 804 | Squirrel bytecode (`.cnut`), game modes and menus |
| `msg/` | 68 | text |
| `sound/` | 32 | sound banks |
| `wireless/` | 19 | multi-card data |
| `xml/` | 14 | more Squirrel (`.cnut`) |
| `debug/` | 6 | debug data |
| root | 2 | `linkdate.txt`, `SvnRevision.txt` |

By extension: `.abca` 2,074 (animation files), `.nnstga` 1,798 (compressed TGA textures), `.cnut` 818 (Squirrel),
`.nsbtx` 509, `.bin` 417, `.ncer` 366, `.ncgr` 366, `.nanr` 365, `.nsbmd` 290 (models; 78 of them in
`3D/Character/imd`), `.mpf` 219, `.nclr` 175, `.apf` 88, `.tga` 70, `.msg` 66.

## 2. ARM9 and the 17 overlays: where the match code lives

The ARM9 image as handed out by ndspy is 385,684 B and starts `ff de ff e7 …` (the first `0x4000` bytes are the
encrypted secure area; a decrypted image needs the emulator's RAM, as the previous note did). It holds only 484
printable strings of 6+ characters, and of the model/animation magics it contains **only `ABCA`** (the file-type
string). `BMD0`, `MDL0`, `JNT0`, `BCA0` and `BCAQ` do not appear in the ARM9 image or in any overlay: the loader
opens the containers by structure, not by magic compare.

All 17 overlays (`rom.loadArm9Overlays()`, ids 0..16) are compressed in the ROM; ndspy returns them decompressed.
Ids 0..10 load at RAM `0x20b3420`, ids 11..16 at `0x20f69a0` (they replace each other, so only one of each group is
resident at a time).

| Overlay | Bytes | C++ class names found (RTTI, namespace `WWE::MATCH`) | Role |
|---|---|---|---|
| 0 | 275,808 | `cAutoInput`, `cColleague`, `cInputWork`, `cSuperStar`, `cTouchWork`, `cMatchSound` | **core match** (`cMatch`, `cMatchMediator`, the superstar state classes `cSuperStarStateDefault/Run/...` are here) |
| 1 | 192,160 | – | not decoded |
| 2 | 24,480 | – | not decoded |
| 3 | 71,136 | – | not decoded |
| 4 | 14,176 | – | not decoded |
| 5 | 163,328 | – | not decoded |
| 6 | 151,904 | – | not decoded |
| 7 | 22,976 | – | not decoded |
| 8 | 62,528 | – | not decoded |
| 9 | 6,048 | – | not decoded |
| 10 | 8,672 | – | not decoded |
| 11 | 78,496 | **`SQVM`, `cSqValue`** | **Squirrel virtual machine** (runs `script/*.cnut`) |
| 12 | 33,024 | `cAmbulance`, `cAmbulanceApf`, `cIMatchScreen`, `cAutoInputCore`, `cMatchMediator` | Ambulance Match |
| 13 | 121,984 | `cGimmickBase`, `cGimmickBase::…`, `cGimmickManager` | gimmick objects |
| 14 | 22,816 | `cCageMatch`, `cCageAICore` | Steel Cage Match |
| 15 | 174,560 | – (no RTTI names, no long strings) | not decoded (largest unnamed overlay) |
| 16 | 47,200 | `cTLCAICore`, `cTableMatch`, `cLadderMatch`, `cSingleMatch`, `cTableAICore` | Ladder / Table / TLC / Hardcore / Last Man Standing / singles rules |

So the game is split the way a finished DS wrestling game usually is: **C++ for the match simulation** (overlay 0
plus one rules overlay selected by the match type) and **Squirrel for the menus, story and modes** (818 `.cnut`
files run on the VM in overlay 11). The match-type overlays are only 14–47 KB each; the core is overlay 0.

### 2.1 Correction: `.mpf` and `.apf` are not move tables

The first pass guessed that `Battle/*.mpf` (16 KB) and `*.apf` (0.6–1.5 KB) were move parameters. They are **3D
model and attribute packages that sit next to the stage models**, nothing to do with moves:

| File | Count | Where | Header | Contains |
|---|---|---|---|---|
| `.mpf` | 219 | `3D/BG/Arena`, `Object/Gimmick` (111), `BackStage/Field` (39), `Object/Belt` (31), `BackStage/Battle` (28), `Object/Item` (25), `EntranceStage/Ambulance` (15) | `10 .. 00 05 'MPF' 00 06 00 00 00 'MP' …` | `MPF` wrapper, `BMD0` / `MDL0` model and `BTX0` textures |
| `.apf` | 88 | same folders (e.g. `3D/BG/Arena/Ambulance/Ambulance01.apf`, 247 B) | `10 24 02 00 01 'APF' …` | tiny attribute/property record beside each model |

Example: `3D/BG/Arena/Ambulance/Ambulance01.mpf` is 13,168 B and holds `MPF`, `BMD0`, `MDL0`;
`Ambulance01.apf` is 247 B and holds only `APF`. The move data is code and tables inside overlays 0–16, not in
NitroFS files.

## 3. The animation container (`ABCA` → `BCA0` → `JNT0` → `J.AC` + `BCAQ`)

Every character animation file is a 4-byte-aligned container. Decoded field by field:

```
ABCA  u32 file size, u16 header size (0x24 or 0x2c), u16 entry count (2, 4, or 3/5/6), u32 offsets[entry]
 └ BCA0  u32 size, u32 0x0010, u32 1 (chunks), u32 chunk offset 0x14
    ├ JNT0  (joint/animation chunk)
    │  └ J.AC  'J\0AC', u16 num_frames, u16 num_tracks, u32 unknown, u32 pivot_off, u32 basis_off,
    │          u16 track_offs[] (all offsets relative to the J.AC start)
    │     track: flags (root 0x3b7b, no channel), constant translation, rotation curve as u16 sample indices
    │            into the pivot (bit15=0, 6-byte axis rotation) or basis (bit15=1, 10-byte arbitrary rotation) table;
    │            pivot forms 0, 4, 8 = X, Y, Z; flags bit4 NegI, bit5 NegC, bit6 NegD;
    │            A/B are u16 signed 1.3.12 cos/sin with |A|^2 + |B|^2 ~ 1
    └ BCAQ  u32 …, payload word at BCAQ+0xc = frames
```

**The clip length is decoded**: it is the u16 `num_frames` at the start of each `J.AC`. The `BCAQ` word at
`BCAQ+0xc` equals the first `J.AC` frame count in **2,074 of 2,074 files**, which is the cross-check that the header
is read at the right offset. (`BCA0` itself carries no frame count; the first pass looked there and found none.)

Example: `FG001_0.abca` (body clip `FG001a_B_0`) has 20 frames; `FG001_1` has 121 (take a) and 115 (take b).
Body tracks: 22; head tracks: 5; some files carry extra short clips of 16 tracks, and two carry a 1-track clip.
Track 0 is the root (constant), track 1 is the waist (`kosi`) and so on; translations are constant and only
rotations are keyed.

## 4. The clip library: 2,074 files, 7,097 animations, 19 groups

Folders: `3D/Character/ica/<n>_<GROUP>/`, numbers 1..19. Naming: `<GROUP><number><take>_<B|H>[_<0|1>]`:

- `_B` = body (22 tracks), `_H` = head (5 tracks) — every animation exists as a body clip and a head clip.
- `_0` = **giver** (the wrestler performing the move), `_1` = **taker** (the wrestler receiving it).
- `a` / `b` = two takes of each half. Giver takes have the same length; taker takes often differ
  (`FG001_1`: a = 121, b = 115; `FG002_1`: a = 183, b = 188; `BL001_1`: a = 76, b = 135).
- Files without `_0/_1` (names like `TA004a_B`, `EN011a_B`) are single clips: body + head, no partner.

File counts: 1,396 paired files (4 animations each: `a_B_0`, `a_H_0`, `a_B_1`, `a_H_1`), 613 single files
(2 animations), and 65 files that carry 3, 5 or 6 animations (their pair plus extra 16-track clips; e.g. some
`CM`, `MG`, `TA`, `TM` files). Total 7,097 animations.

Frame counts below are body clips (`_B`) of the 22-track kind. "p10/p25/p75/p90" are percentiles, "max" the longest.

| Group | Folder | Paired files | Single files | Giver `_0` frames: median (p10–p90, max) | Taker `_1` frames: median (p25–p75, max) | Single clips: median (min–max) |
|---|---|---|---|---|---|---|
| FG | `5_FG` | 744 | 0 | 20 (12–36, 64) | 117 (83–155, 405) | – |
| BG | `6_BG` | 176 | 0 | 20 (12–36, 52) | 112 (82–152, 324) | – |
| CG | `11_CG` | 128 | 0 | 28 (20–44, 56) | 175 (134–219, 354) | – |
| AH | `7_DG_AH` | 102 | 0 | 24 (12–36, 72) | 143 (105–194, 446) | – |
| AL | `8_DG_AL` | 56 | 0 | 32 (20–44, 64) | 182 (150–239, 392) | – |
| BH | `9_DG_BH` | 16 | 0 | 26 (20–72, 72) | 163 (138–178, 439) | – |
| BL | `10_DG_BL` | 26 | 0 | 24 (16–52, 56) | 148 (133–214, 344) | – |
| CM | `1_CM` | 47 | 59 | 12 (8–24, 24) | 85 (53–137, 159) | 31 (3–176) |
| DD | `13_DD` | 30 | 30 | 12 (12–36, 40) | 89 (76–187, 256) | 26 (8–89) |
| DS | `12_DS` | 28 | 28 | 16 (12–20, 20) | 91 (74–100, 136) | 32 (8–89) |
| MG | `19_MG` | 25 | 33 | 12 (4–16, 28) | 60 (40–73, 181) | 26 (4–163) |
| EN | `15_EN` | 10 | 48 | – | – | 446 (101–1059) |
| SM | `18_SM` | 1 | 56 | – | – | 60 (20–487) |
| SA | `2_SA` | 0 | 54 | – | – | 20 (4–105) |
| TM | `17_TM` | 7 | 9 | – | – | 59 (14–100) |
| TA | `14_TA` | 0 | 140 | – | – | 39 (4–251) |
| WM | `16_WM` | 0 | 130 | – | – | 34 (4–120) |
| RA | `3_RA` | 0 | 16 | – | – | 21 (4–74) |
| DA | `4_DA` | 0 | 10 | – | – | 30 (8–86) |

Totals over all 19 groups: **giver body clips n = 1,368, median 20 frames** (p10 12, p90 36, max 64);
**taker body clips n = 1,368, median 121 frames** (p25 83, p75 157, max 405+); single body clips n = 613,
median 40 frames. The taker/giver median ratio is **about 6 to 1**.

The group letters are the only names the game ships (the folders are numbered 1..19, not named). What can be said
from the shapes and from the earlier emulator film:

- **Every two-man move is two separate clips, one per body.** The giver's clip is short (median 20 frames: the
  wind-up, the lift and the drop) and the taker's clip is long (median 121 frames): **the taker's clip also carries
  the landing, lying on the mat and the get-up.** This matches the measured throw in the first pass: the throw
  lands at logic frame 65 and the man is still down 134 frames (2.2 s) later; at 60 logic frames a second the FG
  taker median 117 frames is 1.95 s and the p75 155 frames is 2.6 s, so the film's 2.2 s sits right inside the
  FG taker band (p25 83 = 1.4 s, p75 155 = 2.6 s).
- The `DG_AH/Al/BH/BL` folders are the four down-ground attack sets (attacker on a downed rival, high and low);
  their taker clips (143–182 frames median) are the longest of all, as a grounded sell should be.
- `RA`, `SA`, `DA` exist only as single animations (no paired taker), so they are self-only actions (taunt,
  reversal, dodge or recovery style clips, 16 and 10 files).
- `EN` single clips (median 446 frames, up to 1,059) are the entrance walks; `SM` singles up to 487 frames are
  longer holds.

## 5. The wrestler model

78 `.nsbmd` models in `3D/Character/imd`. `Cena_B.nsbmd` is 16,454 B; its bone-name dictionary includes `root`,
`kosi`, `une`, `_sakotsu`, `ninou`, `l_hiz`, `_momo`, `_ash`, `Arm`, `Hand`, `Shoe`, `Belt_`, `leg` — the same
Japanese bone names the animation tracks address (track 1 `kosi` = waist). The hierarchy, joint count and rest
pose are still not decoded (needed for any in-clip impact measurement).

## 6. What is still not decoded, and the next steps

- **Move → clip mapping.** The clip rows are numbered (`FG001`, `BG012`, `CM003`); which number is a suplex and
  which a bodyslam is in tables inside overlay 0/15 or in the Squirrel scripts. Next: disassemble overlay 0/15
  (Ghidra, ARM9 base `0x02000000`, overlay RAM bases above) and follow xrefs to the `ABCA` string.
- **Impact frame inside a clip.** Needs the model rest pose and per-bone evaluation (pivot/basis tables + `J.AC`
  curves); not done, so no measured in-clip hit frame yet.
- **Damage, momentum, reversal and hit-reaction tables.** The classes (`cMatch`, `cSuperStarState*`,
  `cAutoInputCore`, `cGimmickManager`) are named but not read. The pad reader was found in the first pass
  (`0x01ff86a4`, routine at `0x01ff8650` in ITCM, key word handed to `0x0200deec`).
- **Running speed and world positions.** The first-pass RAM scans (float, 1.3.12, 16.16) did not find the two
  wrestler roots; not retried this pass.
- **Overlays 1–10 and 15** (about 700 KB of code) have no RTTI strings; their roles need disassembly.
- Not booted this pass: everything above is static decode (ndspy on the ROM file). The emulator film quoted for
  the 2.2 s down time is from the first pass.

## 7. What ICW took from this pass

The DS ICW match (`ds/icw_source/source/match.c`) played every two-man move (body slam, DDT, neckbreaker, belly
suplex, chokeslam, signature and finisher variants) with **both** wrestlers locked in the same duration, and the
giver stayed in it until the full 100–130 frames plus a 70-frame get-up; release also depended on update order,
so a giver updated first could leave the taker standing up instead of going down. Measured against SvR's clip
pairs (giver median 20 frames, taker 121, about 6:1):

- The giver of a two-man move is now free `hit + 14` frames after it lands (`PAIR_TAIL 14`): slam at 94 frames
  (was 200), DDT/neckbreaker 60 + get-up 70 = 130 (was 170), belly suplex 60 (was 200), chokeslam 102 (was 200).
  Forehead Tap still plays out to the cover at full length (fin 3).
- The taker's own timer now drives the pair pose (`pair_frame(att, def, t)`), so the taker finishes the sell and
  goes down on the 240 + (100 − health) down time **whatever order the two are updated in**; the victim is no
  longer placed by the giver's position once the giver has left.
- The taker's down time itself was left as it was: the top-rope dive lands at frame 98 of `S_TOPR` and needs a
  downed rival that long, so cutting the 240–340 frame down to SvR's 117-frame clip median would break dives; a
  later pass can shorten `S_TOPR` and `S_DOWN` together.
- Not exposed in the editor: `PAIR_TAIL` is a compile-time constant, like the other match timing constants.
- Already verified in the emulator (headless DeSmuME, `-DMATCH_TEST -DMOVE_TEST` build) — see the session log for
  the exact states and frames.

## 8. Commands used (not in the repository)

```
PYTHONPATH=/tmp/pylibs python3 - < ndspy 4.2: NitroFS walk (7,709 files, 241 folders), extension census,
                                   loadArm9Overlays() sizes + RTTI regex N3WWE..., magic search
PYTHONPATH=/tmp/pylibs python3 - < MPC/APF header dump of 3D/BG/Arena/Ambulance/Ambulance01.{mpf,apf}
python3 - < abca.json: per-file J.AC frame counts, track counts, BCAQ check, per-group percentiles
```
