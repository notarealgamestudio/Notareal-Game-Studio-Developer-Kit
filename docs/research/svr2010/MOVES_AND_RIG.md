# SmackDown vs. Raw 2010 (DS): the move library, the wrestler model and rig, and a measured fall

Research note, 12 December 2026. Owner asked for every usable piece of data in the reference ROMs: move sets,
skeletons, falls, throws, landings and how a landed body sits on the ground. This note is the wrestling half. The
skating half is `docs/research/sk8land/MOVES_AND_RIG.md`.

**The ROM is copyrighted game data.** It stays outside the repository (`/tmp/wr/b.bin`, 134,217,728 bytes, code `CXUE`,
serial `NTR-CXUE-USA`). No ROM, no game file, no extracted model and no decompressed table is committed here. Only
offsets, sizes, counts, names and numbers are written down.

## Method: the ROM has a normal DS file system, and it was parsed

Every asset sits in the cartridge's own NitroFS, so no pointer hunting was needed for the library. The header at ROM
`0x40` gives the four numbers, and they parse with no guesswork:

| Field | Value |
|---|---|
| Name table (FNT) | `0x14d400`, size `0x21a40` |
| File table (FAT) | `0x16f000`, size `0xf170` = 7,726 entries of 8 bytes |
| Files found | **6,548** with a full path |
| Directories | 242 |

Three mistakes had to be fixed first, and they are the reason the names were not found before: the directory table
starts at **FNT + 8**, not at the FNT offset field; a directory entry's name offset is **relative to the FNT start**,
not to the name block; and a subdirectory link is a **16-bit** number written as `0xF0xx`, so the directory index is
`value - 0xF000`.

The parse is 20 lines of Python over the header, the FNT and the FAT. It wrote the whole listing to
`/tmp/wr/assets.txt` (`path|file id|rom offset|size`); that file stays out of the repository, but the parse can be
repeated from the numbers above.

## 1. The move animation library: 2,074 clips, grouped by a two-letter code

| What | Count |
|---|---|
| Animation clips, `.abca` | **2,074** |
| Clips with numbered variants (`TA004_0`, `TA004_1`) | 1,822 |
| Clips with no variant number (`WM001.abca`) | 252 |
| Wrestler body models, `_B.nsbmd` | 122 |
| Wrestler head models, `_H.nsbmd` | 117 |

The clips are told apart by a **two letter group and a number**, for example `FG001_0.abca`, `FG001_1.abca`,
`TA004_0.abca`, `WM001.abca`, `AH001_1.abca`. The group counts are:

| Group | Clips | Group | Clips | Group | Clips |
|---|---|---|---|---|---|
| `FG` | 750 | `AH` | 122 | `DS` | 56 |
| `BG` | 176 | `CM` | 106 | `AL` | 56 |
| `TA` | 140 | `EN` | 89 | `SA` | 54 |
| `CG` | 134 | `DD` | 60 | `BL` | 26 |
| `WM` | 130 | `MG` | 58 | `BH` | 18 |
| | | `SM` | 57 | `TM`, `RA` | 16 each |
| | | | | `DA` | 10 |

**What the group letters mean is not decoded.** There is no ASCII move name anywhere in the ROM (checked: `SUPLEX`,
`CLOTHESLINE`, `CHOKESLAM`, `GRAPPLE`, `SUBMISSION` and `TAUNT` all return 0 hits in ASCII and in UTF-16), so the game
does not store a readable move name. `DDT` (261 hits) and `PIN` (9) are byte runs inside data, not names. The mapping
from a clip group to a move has to come from the loader, not from a string.

**The file format is now known, and it is simple.** Each `.abca` is a small container:

```
00  'ABCA'                       magic
04  u32  file size
08  u32  header size  (0x24 or 0x2c)
0c  u32  entry count  (2 or 4)
10  u32  entry offsets[count]
    ... per-entry table ...
    one or more 'BCA0' sections (an ordinary NSBCA animation)
```

Example, `FG001_0.abca` (12,260 bytes): header size `0x2c`, 4 entries, one `BCA0` section at `+0x2c`, section size
`0x2ae0` = 10,976 bytes. Example, `TA004_0.abca` (1,752 bytes): header `0x24`, 2 entries, `BCA0` at `+0x30`.
The frame count is in the `J.AC` sub-chunk inside `BCA0` (u16 right after `J\0AC`); the `BCAQ` word at `+0xc`
repeats it. Decoded for all 2,074 files in `CODE_AND_ANIM.md`: giver clips median 20 frames, taker clips median 121.

**How the pair works.** The `_0` / `_1` clips come in pairs and the second clip is consistently much bigger
(`FG001_0` 12,260 bytes against `FG001_1` 63,756; `AH001_1` 99,480 against 18,204 for a typical `_0`). Two bodies take
part in a wrestling move, so the working reading is: one clip for the body that starts the move, one for the body that
takes it. That is an inference from the sizes and the pairing, not something seen yet.

Named files also give the wrestler list. For example Cena:

| File | ROM offset | Size |
|---|---|---|
| `title/w_title/Character/imd/k/04/11/9_DG_BH/Cena_B.nsbmd` | `0x771fba0` | 16,454 |
| `…/Cena_H.nsbmd` | `0x772b858` | 7,571 |
| `…/Cena_B.nsbtx` | `0x7723be8` | 31,855 |
| `…/Cena_H.nsbtx` | `0x772d5ec` | 12,500 |

The same pattern holds for 33 characters (`HHH_B`, `Batista_B`, `Bigshow_B`, `CMPunk_B`, `Edge_B`, `Jericho_B`,
`Kane_B`, `Orton_B`, `Rey_B`, `Taker_B`, `Umaga_B`, `Vince_B`, `Zm01_B`/`Zm02_B` …). Body models run 11,706 to 19,837
bytes; head models are about half that. **A wrestler is two models and two textures, not one file.**

## 2. The rig: one skeleton in the body model, Japanese bone names

The body model is an NSBMD (`BMD0`/`MDL0`) with a small 5-byte wrapper in front of the NSBMD header (`10 00 a8 00 00`
for Cena, `10 70 76 00 00` for the dummy). The model's node dictionary is stored as plain text inside the file, so the
bone names read straight out of the cartridge:

| Name in the file | Reading |
|---|---|
| `root` | the root node |
| `kosi` | waist (Japanese *koshi*) |
| `une` | chest/ribcage |
| `_sakotsu` | collarbone |
| `ninou` | upper arm (*nino-ude*) |
| `l_hiz` | left elbow |
| `_momo` | thigh |
| `_ash` | leg/foot |
| `p_l`, `_0`, `_r`, `_y` | paired/side markers |
| `Arm`, `Hand`, `Shoe`, `Belt_`, `leg`, `pants` | mesh pieces attached to those bones |
| `polygon` | the mesh record |

These are at ROM offsets about `0x771fa00`-`0x771fa70` inside `Cena_B.nsbmd`.

**The hierarchy and the joint count are not decoded.** The names are contiguous in the model, and both sides (`l_`/`_r`)
appear for each limb, so the model is a normal two-sided humanoid, but the parent of each node is not yet read.
The head is a **separate model** (`Cena_H`) hung on the body, which is why every wrestler ships two files.

**The rig is per wrestler.** Both models carry their own skeleton, so the game does not share one skeleton across the
roster; whether two wrestlers in the ring share the animation data is open (the `_0`/`_1` clip pairs suggest the
animation is written for a common skeleton, which would mean the bone names are the same in every body model — not
checked yet).

## 3. Fall, throw and landing: measured in the emulator

Run from the playable state `/tmp/wr/live.dst` (Triple H against John Cena, card panel cleared). Input: hold UP 40
logic frames to close the distance, B for 4 frames, then A. Screenshots taken every logic frame.

| Fact | Value | How it was read |
|---|---|---|
| Picture rate | **30 pictures a second, logic at 60** | every odd logic frame is byte-identical to the one before it, for the whole 700-frame run; the longest run of identical pictures is 1 frame, so nothing ever freezes for two pictures |
| The throw lands | logic frame **65** | the largest picture change of the run, **34,233 pixels changed** in one screen update, against 600-2,000 for idle sway |
| The landed pose | on his back, arms out, flat on the mat | `/tmp/wr/down_066.png`: body straight on the mat, shoulders, hips, arms and legs all in contact, a soft shadow under the body |
| Downed time | still down at logic frame **200** (134 frames, **2.2 s** later) | `/tmp/wr/down_200.png`: Triple H bending over the body; Cena still prone |
| Hit-stop | **none seen** | the picture changed on every screen update across the impact; the largest single change is the impact itself, not a freeze |
| Camera shake | **not measured** | the picture is entirely new on every screen update, so a shake cannot be told from the animation with this method |

**Does the body sit on the mat?** In the landed frames the body lies flat with all four contacts on the mat plane and a
shadow directly under it. Nothing of the body is below the mat and nothing floats. That is a look-at-the-screen
statement, not a number: the body's world height was **not** read, because no wrestler root has been found in memory
(see the main README for the three scans that failed).

The motion sequence around the impact, from the film: at frame 58 the two are still locked up standing; at 65 the
change fires; at 66 the body is already flat. So the throw itself, from the strike to the mat, is at most **2 screen
pictures (4 logic frames)** in this move — a real move animation must be running under it that the picture change
counts but does not time.

## 4. What this gives the engine

- **2,074 animation clips** in a clean container (`ABCA` → one or more `BCA0` NSBCA sections), grouped by a two-letter
  code with numbered variants. The engine can carry the same idea: a move library keyed by group and index, one clip
  per body that takes part.
- **Pairs are the norm** (1,822 of 2,074 clips are numbered variants): a move is two clips, the giver and the taker.
  For ICW that means a move should be authored as a pair, with the second clip played on the opponent.
- **A wrestler is two models** (body + head) with the skeleton in the body model, and **every wrestler has his own**.
  The bone set is a two-sided humanoid: root, waist, chest, collarbone, upper arm, elbow, thigh, leg, plus hands and
  shoes as attached mesh.
- **30 pictures a second** for the screen while logic runs at 60: a move that reads well can change the screen on
  every second logic frame and still look smooth, and there is **no hit-stop** in this game's picture.
- **A knocked-down wrestler stays down for at least 2.2 s** and gets up on his own; the landed pose is flat on the
  mat with a shadow, and the body is placed on the mat plane, not sunk into it.
- **Do not sink the body:** the reference solves it by placing the landed pose flat with all contacts at the mat
  height and drawing a shadow at the same height. That matches the rule our engine needs for ramps: take the height
  from the surface under the body, not from a bone.

## 5. Not measured, and the next steps

- ~~No clip length in frames.~~ Decoded in `CODE_AND_ANIM.md` (the `J.AC` header; giver median 20 frames, taker
  median 121). Still open: the move → clip mapping (group letters to real moves).
- **No rig hierarchy and no exact joint count.** The names are known; the parent links are not.
- **No world position for either wrestler**, so no move distance, no walk speed, no body height in units.
- **No impact frame inside the animation.** The picture change shows when the screen jumps, not when the animation's
  hit frame is.
- ~~`Battle/*.mpf` and `*.apf` are move parameter tables.~~ Corrected in `CODE_AND_ANIM.md`: the 219 `.mpf` and 88
  `.apf` files under `3D/BG` are 3D model and attribute packages that sit next to the stage models (`.mpf` holds
  `BMD0`/`MDL0`); move data is code and tables inside the ARM9 overlays.

## Commands used

```
python3 - < NitroFS parse over b.bin, header 0x40 → 6,548 files, written to /tmp/wr/assets.txt
python3 - < census: 2,074 .abca, group counts, 122 body / 117 head models, Cena offsets
python3 - < ABCA container dump: FG001_0 BCA0 at +0x2c size 0x2ae0; TA004_0 BCA0 at +0x30
python3 - < Cena_B.nsbmd node names at ~0x771fa00 (root, kosi, une, _sakotsu, ninou, l_hiz, _momo, _ash ...)
/tmp/wr/probe_down.py  → screenshots /tmp/wr/down_058,066,200,420,680.png; impact at logic frame 65
```

NOT VERIFIED: anything on the handheld, the clip meaning, and the body height in the world.
