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
