# Tony Hawk's American Sk8land (NDS) - Physics Extraction Handoff

> SUPERSEDED for physics numbers: every measured number in this project is Proving Ground (`YT9E`), not
> Sk8land (`AH9E`), and the addresses here do not transfer between the two binaries. Use `docs/THPS_REFERENCE.md`
> section 8 for the values the engine reads. The "NOT FOUND YET" table below is stale.

Kept verbatim from the owner's upload of 12 December 2026. See README.md in this folder for what it does and
does not contain, and for the changes it led to. The ROM is not in this repository.

For: Freebuff / Joy training data / ROM data library
Source ROM: `Tony Hawk's American Sk8land (USA).nds` (64 MB, game code `AH9E`, title `TH SK8LAND`, ROM rev 0)
Reference tool: `extract_sk8land.py` (same folder). Tested: runs clean and reproduces the numbers below.

## STATUS - READ THIS FIRST

| Item | State |
|---|---|
| ROM unpacked (ARM9, 12 overlays, game archive) | DONE, verified |
| Archive format (GFC/GOB) reverse engineered | DONE, verified |
| Engine identified, state machine names recovered | DONE |
| Gravity constant | **NOT FOUND YET** |
| Vert ramp measurements (height, radius, transition, coping) | **NOT FOUND YET** |
| Trick physics (ollie impulse, air spin rates, manual/grind balance) | **NOT FOUND YET** |
| Movement data (top speed, accel, friction) | **NOT FOUND YET** |

No physics numbers have been extracted. Nothing below is a guessed value. The numbers are not in plain text; they are compiled into ARM code or stored in hash-named binary data. What exists below is everything needed to find them fast, and a concrete plan.

Do not ship any "Sk8land physics" preset into the kit until real values are pulled, otherwise it is a placeholder.

## ROM layout

NitroFS has only 4 files:

| Path | Size | What |
|---|---|---|
| `dwc/utility.bin` | 1,069,000 | Nintendo WFC (online) library |
| `vvobj/generated/gob/main.gfc` | 546,088 | index for the game archive |
| `vvobj/generated/gob/main.gob` | 21,411,156 | all game data (chunked, deflate) |
| `vvobj/generated/sound/sound_stream.sdat` | 39,991,936 | audio |

Code: ARM9 static binary 1,204,056 bytes (load addr `0x02000000`), ARM7 172,352 bytes, 12 ARM9 overlays.

Developer: Vicarious Visions engine ("vvobj" folder). The physics engine is named **Phobos** (cheat menu entry "Phobos Gravity").

## Overlays (RAM addresses)

```
ov00-ov07  ram 0x0213acc0  sizes 8320 5312 5184 4992 6336 7968 7136 2592   (small, share one slot = per-level/mode)
ov08, ov09 ram 0x0213cda0  sizes 200864, 169024  (ov09 holds WFC strings: connectionspeed, cpuspeed)
ov10, ov11 ram 0x02167420  sizes 46528, 79392
```

ov11 (79 KB) is the skater/camera/trick-naming overlay. Strings at overlay file offsets (RAM = 0x02167420 + offset):

- Camera tuning labels: Pos X/Y/Z, Look X/Y/Z, Pos Max, Look Max, Pos Accel, Look Accel, Pos vOff, Look vOff, Pos vertOffset, Look vertOffset, Up interp, Vert delay, Level Out, Cash Money Pan, Cash Money Snap, First Person, Isometric
- Camera/skater state labels: Vert, Bail, Flip, Grind, Z Air, Plant, Spine, Natas, Ground, Talkin, Cheerin', Standing, Wallplant, Air off Vert, Vert to Ground, Vert Transition, Bail Frozen, Bail After Plant
- Trick names: Acid drop, HIP TRANSFER, SPINE TRANSFER, FAKIE OLLIE, NOLLIE, Boneless, No Comply, WalliePlant, WALLIE, [MAD COW], [PED PROPS]

Interpretation: the camera has a per-state tuning block (Vert / Ground / Grind / Bail / ...) with position and look accel values. Those tables are real numbers that sit near the label strings; they are the easiest numeric data to pull first, and they sit beside the skater state machine.

## ARM9 static binary findings

Debug/tuning labels (file offset in `arm9.bin`, RAM = 0x02000000 + offset):

- `0xf968c..0xf985c` block: Flipsie, Flip Tg, Bail Tg, Vert Tg, Plant Tg, Ground Tg, Wallplant Tg, Vert Int, Ground Int, Air Interpolation, Ground Interpolation, Bail State, Ground State, Wallplant state, Plant/stall state, **Vert (invisible) state**, Toon table, Tommy Toon, Camera tweex, Camera Shizzle. These are the Phobos skater states ("Tg" = likely target/tuning group, "Int" = interpolation).
- `0xfa8ec`: "Phobos Gravity" (cheat/options menu item). The cheat toggles a gravity value, so the real gravity constant is referenced next to the code that reads that flag.
- Other cheat/option labels: Manual Balance, Rail Balance, Lip Balance, Matrix Mode, Always Special, Double Taps, Legacy Camera, First Person Camera, Ninja Skater.
- Collision file names (strings): `Level_Vans_Collision`, `Level_EastLA_Collision`, `Level_Downtown_Collision`, `Level_Alcatraz_Collision`, `Level_Warehouse_Collision`, `Level_Hollywood_Collision`, `Level_BeverlyHills_Collision`, `Frontend_Collision`, each as `.prp` and `.lwc`. Levels: Vans, East LA, Downtown, Alcatraz, Warehouse, Hollywood, Beverly Hills.
- Surface sound tags (hint at surface types): tile, dirt, wood, wheelspin (`tile_ollie`, `dirt_grind`, `wood_revert`, ...).
- Menu tables at `0xe0a44..0xe1260` are UI layout lists (label ptr + next ptr). They do NOT contain physics values. Do not waste time there.
- Pointers into data: ARM9 file offset `o` = RAM `0x02000000 + o`. Pointer scan works well for locating tables.

Likely number format: 20.12 fixed point (0x1000 = 1.0) as is standard on DS. Not confirmed, because no gravity value is located yet.

## Game archive format (GFC/GOB) - verified

`main.gfc` is big-endian:

```
0x00 u32 0x8008
0x04 u32 size of main.gob (0x146b554)
0x08 u32 chunk record count (0x486c = 18,540)
0x0c u32 file count (0x390e = 14,606)
0x10 chunk records x 18,540, 16 bytes each:
     u32 stored_size, u32 gob_offset, u32 0x7fff, u32 (type<<24)   type 0x7a = deflate, 0x30 = raw
then a hash table (~249 KB). No readable filenames; files are addressed by hash.
```

Rules:
- `z` chunks begin `78 9c` but the zlib Adler32 is invalid. Use raw deflate: `zlib.decompressobj(-15).decompress(chunk[2:])`. Plain `zlib.decompress` throws "incorrect data check".
- Every chunk decompresses to at most 8192 bytes.
- A file is consecutive chunk records until a chunk under 8192 bytes.
- Chunks are de-duplicated: 18,540 records point to only 6,907 unique (offset,size) pairs.
- Result: 14,593 files rebuilt (header says 14,606; 13 short, probably zero-length or empty entries) = 81.1 MB total.

File types seen (by first bytes):
- `SWAV` x335 (sound effects)
- `PFPF` x8 (`14062`, `14085`, `14090`, `14095`, `14100`, `14105`, `14110`, `14115`): header `PFPF`, 0xffffffff, record count, offset table. These are LOCALIZED MISSION/DIALOG TEXT tables (English, FR, IT, DE, ES), not physics. Ignore for physics.
- Many files begin with a small u32 length (e.g. `04000000`, `30000000`) = length-prefixed blobs; not yet decoded. These include the `.prp` (property/collision) and `.lwc` candidates.
- Names are hashed, so identify files by content/size. Expected: 7 level collision pairs plus Frontend. Look for large files with float-or-fixed vertex triples and index lists.

## Plan to get the real numbers (ordered)

1. **Runtime route (fastest)**: load the ROM in DeSmuME or melonDS with a memory viewer/cheat search. In the level with a vert ramp (Warehouse/Downtown have half-pipe style spots), find the skater Y position and Y velocity by repeated value search (changed / unchanged / increased / decreased while airborne). Log velocity per frame in free-fall: delta-v per frame at 60 fps = gravity. Do the same for ollie (velocity on frame of takeoff), top speed (hold forward on flat), and spin rate (position/rotation delta during a held air spin). Record in 20.12 and in real units.
2. **Static route**: Ghidra with ARMv5TE (little-endian), base `0x02000000` for `arm9.bin`, overlays at the RAM addresses above. Cross-reference the "Phobos Gravity" label string and the state labels to find the Phobos tuning block and the code that adds the gravity term to Y velocity. Literal pools beside those functions hold the constants.
3. **Vert ramp geometry**: decode the level collision files (7 levels). Pick the quarter pipe / half pipe volumes; measure height, flat-bottom length, transition radius, coping/lip. Convert using the same fixed-point scale found in step 1/2. Cross-check with the skater's apex height in a vert air to verify scale.
4. **Camera tuning** (can be done today): read the numeric tables beside the ov11 label strings (Pos Accel, Look Accel, Vert delay, Up interp...) for the Vert, Ground, Grind, Bail camera states. Useful for the kit's skate camera presets.

## Output format wanted for the ROM data library

Record every value with: name, raw value, format (e.g. 20.12), real-unit value, RAM address or file+offset, how it was found, and how it was verified. Joy needs the "how found" more than the number.

## Lessons / issues hit (for Joy's fix library)

| Problem | Cause | Fix |
|---|---|---|
| Container disk filled during unpack (~9.9 GB written) | The index has 18.5k records but only 6.9k unique chunks; first attempt wrote one file per record | Dedupe by (offset,size) before writing; measure sizes in memory before extracting |
| `zlib.error: incorrect data check` on every chunk | Archive stores deflate streams with a bad/stripped Adler32 | Raw deflate: `decompressobj(-15)` on `chunk[2:]` |
| Reassembled "blobs" capped at 8192 bytes | They are chunks, not files | Join chunks until a chunk < 8192 bytes |
| Bash `$(head -c4 file)` flooded output with null-byte warnings | Binary in command substitution | Read magics in Python |
| Strings like "Phobos Gravity" look like tuning data but are only menu labels | The pointer table beside them is UI layout (label ptr + next ptr) | Find values via code xrefs or runtime memory search, not the menu table |
| Level/mission "PFPF" files looked like data tables | They are localized text | Check file contents for dialog before treating as config |

## Files in this handoff

- `Sk8land_Physics_Handoff.md` (this file)
- `extract_sk8land.py` - unpacker; run it on the user's own ROM. Produces arm9.bin, overlays, and the 14.5k game files.

The ROM and extracted game data are not included (copyrighted, ~108 MB); regenerate locally with the script.
