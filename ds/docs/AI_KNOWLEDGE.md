# Internal AI knowledge

The studio AI (the offline keyword assistant, the optional local llama.cpp model, and the planner) reads three
layers of project knowledge:

1. **Hardware and fixes** — `ds/kit/nrknowledge.js`: console limits and the symptom → cause → fix database.
2. **Game-design library** — `ds/presets/game_knowledge.json`: basics, glossary, common themes, progression
   models, modes, and a complete blueprint for every game type in `ds/presets/genres.json`.
3. **Work record** — `ds/presets/studio_worklog.json`: what substantial jobs were asked for, how they were
   investigated, what changed, what was actually checked, and what remains limited.

Both JSON files are embedded in the single-file studio by `ds/editor/build_editor.py` as `GAME_KNOWLEDGE` and
`STUDIO_WORKLOG`, so the browser copy, Node tests and desktop model read the same text.

## What a game-type blueprint contains

Every id in `presets/genres.json` has:

- name, family, about, engine, status, consoles, default controls, touch layout, default music and art
- `core_loop`, `goal`, `fail`
- `progression`, `session`, `curve`, `units`
- `options` — common design choices for that type
- `themes` — theme ids from the library
- `signature_moments`, `onboarding`, `ending`, `avoid`

The **options are design guidance, not legal editor paths**. Before changing a project the AI must read the real
paths with `caps_list`, `get_design` or `project_get`. This prevents the library from inventing settings an engine
does not expose.

## How it reaches the model

- `NRTools.retrieve()` adds a compact block: design basics, the best-matching genre blueprint, a matching theme,
  a matching progression model when the request is about progression, and the relevant work record.
- `NRTools.step_prompt()` caps that retrieval block at 5,600 characters so a small local model is not crowded out.
- `NRAI.PLAN_PROMPT()` adds up to 1,200 characters of the same design context when planning a brand-new game.
- `game_knowledge` is a read-only tool for full detail on demand:
  - `{topic:"basics"}`
  - `{topic:"genres"}` or `{topic:"genre", id:"farm_sim"}`
  - `{topic:"themes"}` or `{topic:"theme", id:"haunted"}`
  - `{topic:"progression"}` or `{topic:"progression", id:"seasons_days"}`
  - `{topic:"modes"}`
  - `{topic:"glossary"}`
  - `{topic:"worklog"}` or `{topic:"worklog", id:"moonlight"}`

## Authoring a Cruise 64 game

`ds/engine/cruise64/` is a real N64 racing engine, its ROM is in the tree, and the Racing tab ("🏎 Cruise 64")
edits the same data by hand and exports the `.z64`. Three tools are the assistant's surface for the same thing:

- `cruise_content` — reads `P.race.n64`, creating it from `kit/nrcruise64.js` defaults if the project has none.
  A fresh one also makes the project an N64 racing game, so Build & export routes to the Cruise exporter.
- `cruise_set` — edits one dotted path: title, difficulty, a car's name/style/top/accel/grip/weight/nitro/unlock/
  colours, a stage's theme/tod/weather/traffic/rival/times/width/story text, or one road piece. It refuses a
  value the packer cannot carry (bad enum index, name over 24 characters, a piece that is not five numbers).
- `cruise_build` — packs CR64 + CRST exactly as the ROM reads them and reports the size against the 65,536-byte
  `NRGDATA1` window. It does not write a ROM; `export_rom` (or the tab's Export button) does.

A piece is `[length in 8 m units, curve -127..127 (+ right), hill -127..127 (+ up), flags, scenery left | right<<4]`.
Flags are RAMP, GAP, TUNNEL, BRIDGE, WALLS, CHECK and NARROW. A stage shorter than 2,500 m is reported as short.
Car `top` is in half-mph (96 = 192 mph). There is still no Cruise template in the template list: create the project
with `cruise_content` and it is ready to export.

## Art: one pass per console, characters drawn from their data

Art is not one pipeline in nine palettes. `ds/kit/nrartstyle.js` runs a separate pass for each console, and the same
source picture becomes a different picture on each machine:

| console | what its bake does |
|---|---|
| GB | four DMG greens, a hard outline on the silhouette, a thin 2x2 half-tone seam on gradients |
| GBC | a four-colour palette chosen per 8x8 tile, so neighbouring tiles shift palette |
| NES | four colours stepped per 16x16 attribute block, sparse half-tone inside gradients |
| SNES | the picture as a height field lit from the upper left (rim, contact shadow), five-step ramps, ordered dither, banded HDMA skies (`A.skyBands`, `A.background(kind,'snes')`) |
| GBA | a clean 16-colour base plus a second translucent layer (rim light, haze band, sheen) with real alpha |
| DS | a five-band toon ramp, no dither, saturated |
| N64 | the RDP 3-tap filter twice, no dither, a 16-colour CLUT, coloured distance fog blended after the ramp |
| PSX | half-resolution texels upscaled nearest, the 4x4 ordered dither, an affine row shear, 15-bit colour |
| PC | smooth full colour with ambient occlusion from the relief |

`A.bake(im, console)` is the entry point; `NRTex.forConsole` and `NRAssets.pt(img, w, h, bpp, console)` call it, so
textures, tilesets, pre-renders, prop/skyline art and character wraps carry the console automatically.
`A.spec(con).technique` is the one-line summary, `A.techniques()` the whole table.

Characters are drawn from their data, not from one mask. `A.characterLook(con, character)` hashes the name and palette
and picks a look; `A.faceWrap(con, look)` draws it (hair styles 0-7, beard 0-3, eye shape 0-3, paint 0-2, scar, heel,
skin/hair/cloth/accent). `A.bodyWrap(con, look)` draws the costume (0 singlet, 1 trunks, 2 shirt, 3 suit) with waistband,
side stripes, chest emblem, wristbands, shorts cuffs and boots with soles and laces. `A.ensureChars(P, console)` gives
every 3D model both wraps: a generated wrap is remade for the console it is exported to, and a wrap the user uploaded
(`manual: true`) is never replaced. The wrestling UV contract holds: eyes at 31.5/64 height, 11/64 apart, plain skin
at the seam.

In the editor, the 3D sprite builder's face-and-body section has the look controls and a console technique picker, all
saved with the model. The AI's tools are `art_knowledge` (adds `technique` and the character option lists),
`art_bake` (per-console passes), `art_prompt` and `char_wrap` (takes hair, beard, eyes, paint, outfit, accent, scar,
heel, skin and draws one character when there is no project).

## Extending the library

The source tables live in `ds/tools/make_ai_knowledge.py`. Edit the `GENRES`, `THEMES`, `PROGRESSION` or `MODES`
tables, then run:

```bash
python3 ds/tools/make_ai_knowledge.py
node ds/tests/test_knowledge.js
node ds/tests/test_ai_knowledge.js
```

The generator stops if `presets/genres.json` contains an id with no blueprint, so a new template cannot silently
ship without design data. The tests also check that every theme a blueprint names actually exists.

## Work-record rules

Add an entry after a job that changes engine data, export behaviour, the editor, or the AI's own tool surface.
Each entry should say:

- the request, in the user's words
- how the answer was found (searches, offsets, emulator checks, failed attempts worth remembering)
- exactly what changed
- what was actually verified, with counts
- what was not verified, and why
- the files to open next

Keep it factual. Do not claim a ROM was rebuilt when only data was patched, and do not claim hardware or model
testing that did not happen.

## Current limits

- No GBC toolchain is installed here; Moonlight edits are data patches into the prebuilt ROM.
- Only the Moonlight farm map table was located and verified; other area maps remain fixed.
- No local llama.cpp model is installed in this environment, so model answer quality is untested end to end. The
  retrieval block, planner prompt, tool surface and data integrity are tested.
- The work record covers substantial jobs, not every small edit in the repository's history.
- Cruise 64 can be authored through the tab or the three tools and exported as a `.z64`, but there is no Cruise
  template in the template list and the ROM itself was not booted in an emulator or on hardware here.
- The studio's About tab reads its version from `ds/VERSION` through `NR_VERSION`, which `build_editor.py`
  emits. If a copy of the studio reports an old version, it was built from an old `ds/VERSION`, not patched.
