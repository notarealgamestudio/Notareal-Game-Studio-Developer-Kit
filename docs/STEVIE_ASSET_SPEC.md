# Legend Of Stevie — technical asset specification

Added 2026-12-13, for `ds/engine/stevie3d`. This is the file the modelling work follows: exact sizes, budgets,
formats, rigs and animation counts for the Nintendo DS 3D game. It has to be read with `docs/LEGEND_OF_STEVIE.md`,
which records the measured prototype this budget comes from.

## 1. The three numbers that decide every asset

| Limit | Value | What it means here |
| --- | --- | --- |
| Geometry engine | about **614,400 vertices/s** | at 30 fps a frame may carry about 20,000 vertices; at 60 fps about 10,000 |
| 3D polygons | about **204,800 polygons/s** | quads count double to the rasteriser; a 30 fps frame holds about 3,400 quads |
| Texture VRAM | **128 KB per bank** (up to 512 KB across banks) | one 64 × 64 direct-colour texture is 8 KB; 256 × 256 is 128 KB |
| Main RAM | **4 MB** | terrain tables, streamed sectors, object lists and the ARM9 code share it |

The prototype at draw radius 2 uses 7,860 vertices and 2,154 polygons. Everything below assumes that scale.

## 2. Units and conventions

- One world unit = **one metre**. Y is up. The engine draws with `SC = 1/64` (64 v16 units per metre), so vertices
  may sit up to **±512 m** from the camera origin. Anything further is drawn relative to the camera.
- Model space: origin at the feet, Y up, the model faces **-Z** (the same direction as the camera's forward axis).
- Textures: 15-bit colour (`RGB15`, bit 15 set for opaque). No alpha channel unless the asset is a cut-out; use
  alpha testing, not blending, for foliage.
- File names: lowercase, underscores, no spaces, `region_object_variant`, for example `plains_tree_pine_01`.

## 3. Playable and story characters

### Ash (player, about 1.6 m tall)

| Part | Budget | Notes |
| --- | --- | --- |
| Mesh | **600 triangles maximum**, 2 textures (body sheet 64 × 64, face sheet 64 × 64) | textured, flat-shaded, no per-pixel lighting |
| Parts | 13 rigid pieces: head, hair, torso, hips, 2 upper arms, 2 forearms, 2 hands, 2 thighs, 2 shins | the DS has no skinning; rigid parts keep the vertex cost where it is |
| Poses | 12 animation sets × 8–16 key poses: idle, walk, run, jump, fall, land, climb, glide, sword light, sword heavy, shield, hurt, death, talk | each pose replaces the 13 part transforms (about 400 bytes a pose) |
| Attachments | sword, shield, bow, paraglider (each 80–120 triangles), bow and quiver | separate meshes, parented to the hand/back joints |

### Stevie (story character, red hair)

Same rig and budget as Ash, with her own body sheet, hair piece and dress pieces. She is never animated below
12 poses in the story scenes.

### NPCs

- 400 triangles, one 64 × 64 sheet shared by four NPCs of a region (palette swap or atlas).
- 6 poses minimum: idle, talk, walk, work, sit, wave.
- Maximum **8 animated NPCs** in view; the rest are static or hidden.

### Enemies

| Family | Triangles | Poses | Notes |
| --- | --- | --- | --- |
| Bokoblin-style scout | 350 | idle, walk, alert, attack, hurt, die | one weapon mesh |
| Armoured brute | 500 | as above plus block | slower, heavier |
| Flying sentry | 250 | hover, dive, hurt, die | no ground collision |
| Boss | 1,200 | 10 poses | one per major dungeon |

## 4. Terrain and world

- **Sector = 24 × 24 m.** A sector stores: heights (13 × 13 per 2 m cell, or a 4 m LOD grid), ground type ids,
  object placements, spawn points and ambient settings.
- **World regions**: Awakening Plateau, Emerald Fields, Whispering Woods, Frostpeak Mountains, Scorchlands, Sunken
  Kingdom, Ancient Highlands, Ashen Citadel. Each region owns one texture set and one palette.
- **Ground textures**: 64 × 64 direct colour, tileable, repeating every **8 m**; 4 per region (grass, rock, sand/snow
  mix, path). 32 KB of VRAM for the whole game if all regions load on demand.
- **Detail props** (rocks, stumps, bushes): 20–40 triangles, no animation, instanced from the sector list.
- **Cliffs**: the heightfield handles slopes up to 45°; steeper faces are separate wall strips of 2 triangles per
  metre of edge, using the rock texture.
- **Water**: one animated 64 × 64 texture scrolled by the 3D core, plus a flat quad per lake; no reflections.

## 5. Trees, mountains and sky

| Asset | Triangles | LOD | Notes |
| --- | --- | --- | --- |
| Pine | 40 | full mesh inside 60 m, cross-quad billboard beyond | the prototype already draws 2 cones of 6 triangles plus a trunk |
| Broadleaf | 60 | same | |
| Dead tree | 30 | same | Scorchlands |
| Mountain ring (backdrop) | 2 ridges × 64 segments = 512 triangles | none | drawn around the camera at 380 m and 480 m; never walkable |
| Sky | 1 quad | none | vertex-coloured gradient now; a 128 × 64 sky texture (8 KB in 4bpp) later |

## 6. Ruins, shrines, towers and dungeons

- **Shrine**: one 12 × 12 m room kit, built from 6 modules (floor, wall, door, pillar, dais, stair). About 1,500
  triangles visible at once, one 64 × 64 stone texture and one 64 × 64 carved texture.
- **Tower**: 40 m tall, 8-sided, 900 triangles, a climbable lattice of 60 hand-hold quads.
- **Dungeon**: modular rooms, each room a sector-sized cell; 2,500 triangles maximum in view.
- **Treasure chest**: 120 triangles, 2 poses (closed, open).

## 7. Rig and animation format

- 13 rigid parts, a simple hierarchy:
  `hips → torso → head`, `torso → upper_arm → forearm → hand`, `hips → thigh → shin → foot`.
- A pose stores **13 × (position xyz, rotation xyz, scale)** in fixed point plus part visibility. About 400 bytes.
- Animation = a list of poses with a frame count, played at 12 fps for characters, 8 fps for distant enemies.
- Conversion tool: `ds/tools/nr3dconv.py` (to be written) reads `.obj` + `.json` for the part mapping and writes
  `.nr3d` (little-endian: header, vertices as s16, indices, part table, pose table, texture pages).
- Textures are converted by the same tool from PNG to 15-bit little-endian, with the option of 4bpp palettes for
  background art.

## 8. Memory plan for a full region

| Item | Budget |
| --- | --- |
| Ash + 8 poses + weapons | 60 KB |
| Stevie | 40 KB |
| 8 NPC variants | 100 KB |
| 6 enemy variants | 120 KB |
| Region terrain (8 × 8 sectors, heights + object lists) | 200 KB |
| Region textures (4 × 8 KB) | 32 KB VRAM |
| Shrine/dungeon kit | 120 KB |
| Audio (music + effects) | 400 KB |
| Code, tables, panel | 300 KB |
| **Total** | about 1.4 MB of the 4 MB |

The rest is the streaming cache and the save buffer; it is deliberately left free.

## 9. What every asset must pass before it is used

1. Triangle count at or under the budget in this file, printed by the converter.
2. One texture page, 64 × 64, 15-bit, power-of-two.
3. Feet at the origin, facing -Z, 1.6 m tall for a human.
4. Poses exported for the full list in §3, named exactly.
5. Drawn in the ROM at the lowest and highest LOD and photographed from the emulator; the triangle count on the
   panel must match the converter's number.
