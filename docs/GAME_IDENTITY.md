# Game identity: one map of every lever

Every game in the studio is built from the same data the exporters read, so every game can be edited. What was
missing was a single place that answers **"what can I change on this game, and what values are legal?"** — for a
person, for the offline AI, and for a script. That is `ds/kit/nrcaps.js`.

It does not invent settings. It reads `NRArcade.DEFAULTS[mode]`, `P.race`, `P.meta`, `P.songs` and the level list —
the same objects the packers read — and reports each one with its current value and its real domain.

```bash
node ds/tools/devkit.js caps --template platformer --console ds
node ds/tools/devkit.js caps --template job_sim --console pc --remix 7   # shows the identity a seed produces
node ds/tools/devkit.js caps --template racing --json                    # for a script or an AI
```

## The four groups

| Group | What it covers | Where it comes from |
| --- | --- | --- |
| `identity` | title, author, tagline, genre, console, theme, the title the game screen shows | `P.meta`, `P.arcade.cfg.title` |
| `gameplay` | every setting the engine merges over its defaults: lives, speed, laps, rivals, waves, colours, timers, difficulty, skater body, store shift… | `NRArcade.DEFAULTS[mode]`, `P.race`, `P.meta.lives` |
| `music` | title track, victory track, and the song assigned to each level | `P.meta.titleSong`, `P.meta.clearSong`, `P.levels[i].song` |
| `level` | the level/world editors themselves (not a key-value lever, so not listed here) | the Studio tabs, `set_design`, `get_design` |

Every arcade mode the kit ships is covered automatically, including the 3D ones (`store3d`, `sandbox3d`,
`warfare3d`, `rpg3d`, `life3d`) because they register into the same `DEFAULTS` table. The skate engine keeps its own
`Sk.DEFAULTS`, so its body/physics numbers are edited in the Arcade tab, not through this map yet.

## Domains are honest

A domain is only reported when something really enforces it:

| Domain | Meaning | Example |
| --- | --- | --- |
| `min..max` | the kit clamps to this (`set_race`), or the ROM format holds it (a `u8` lives byte) | `race.laps` 1..9, `meta.lives` 0..255 |
| `enum` | a fixed list | `console`: ds, snes, gba, gbc, gb, nes, psx, n64, pc, xbox |
| `palette` | `#rrggbb` from the studio's 24-colour palette | `arcade.cfg.color` |
| `maxLen` | the length the exporters keep | title 30, tagline 60 |
| `any` | **no declared limit** — the map does not know a good range, so it does not pretend to | most engine numbers |

`caps_set` refuses a value outside its domain and changes nothing (the project is not marked dirty). That is the
difference between "the AI changed my game" and "the AI typed a number into my game".

The ranges live in **one module**, `ds/kit/nrlimits.js`. `set_race` clamps with it, the map reads its domains from it,
and `tests/test_caps.js` asserts both sides agree at the boundaries (the tool clamps 99 laps to 9, the map refuses 10
and accepts 9). Change a number in `nrlimits.js` and the tool, the map and the tests move together — there is no
second copy to drift.

## Remix: an identity from a seed

```js
const r = NRCaps.remix(P, { seed: 42 });
// { ok, seed, changed: [{ key, from, to }, …] }
```

Remix only touches things it can guarantee:

1. **Presentation** — a new title built from the old one plus a suffix (`Deluxe`, `Remix`, `After Hours`,
   `Midnight Cut`, `Pocket Edition`, `Arcade Cut`, `Director's Cut`, `Turbo`), palette colours for `color` / `color2`.
2. **Music** — title track, victory track, and a different existing track per level. No new music is generated.
3. **Gameplay only where the kit already enforces the range** — laps, rivals, speed class and CPU skill for race
   projects, `lives` for arcade projects that have it.

It never edits maps, spawns, sprites or code, so **a remixed level is the same level and still finishes**: the test
asserts `NRKit.checkLevel` on every level after a remix. Same seed + same project = byte-identical result.

## What the AI gets

- `caps_brief` is **injected into every AI planning prompt** by `NRTools.retrieve` (compact form), so the offline
  model starts each request knowing the engine, the console, the ROM limits, the export coverage, the song list and
  every lever with its legal values.
- `caps_list`, `caps_brief`, `caps_set`, `caps_remix` are registered in `nrtools.js`, which means they are in the
  tool list, in the GBNF grammar the local model is constrained to, behind the permission guard (`caps_set` and
  `caps_remix` are `workspace`, so they take a checkpoint and can be undone).
- **No model required.** The keyword router understands "what can I change" and "remix my game", so the same two
  operations work in the offline assistant and in the editor's AI dock when no model is installed.

| Tool | Permission | Does |
| --- | --- | --- |
| `caps_list` | read | every lever, current value, default, domain |
| `caps_brief` | read | the same as text, with hardware limits and export coverage |
| `caps_set` | workspace | change one lever; refusal changes nothing |
| `caps_remix` | workspace | seeded identity variation with the guarantees above |

## Every engine's own levers (v1.53)

`nrcaps.js` now names the engine it is looking at and reads each engine's data block, so the levers are per-game-type:

| Engine | Identity | Gameplay / level | Where the limits come from |
| --- | --- | --- | --- |
| `side2d` platformer | title, author, tagline, theme, **level theme**, level names | lives, level width, movement feel, per-level track | `nrlimits.SIDE2D`, `NRKit.PHYSICS`, `NRSide2D.THEMES`, editor clamps |
| `world` | title, author, tagline | player HP / attack / speed, map width and height | `nrlimits.WORLD`, `NRWorld.compileDS` u8 clamps |
| `puzzle` | title per mode | match-3 columns/rows/colours/moves/score goal; bracelet threads/rows/tries/pattern | `nrlimits.PUZZLE`, `NR.buildDSPuzzle` clamps |
| `fight` | fight title, fighter names | fighter HP / power / speed | `nrlimits.FIGHT`, `NR.buildDSFight` clamps |
| `bracelet` | shop title | starting money (u16 cents), days (u8) | `nrlimits.BRACELET`, `NRBracelet.build` clamps |
| `godsim` | Cosmos title | pace (stage goal divisor, must stay positive) | `nrlimits.GODSIM`, `NRGodSim.stageData` clamp |
| `sigil` music | song name | BPM, swing, master, patterns, song length, kit, octave, bass root, track volume/pitch | `nrlimits.SIGIL`, `NRSigil.sanitize` + `unpack` |
| `race` / `arcade:*` | game title | arcade defaults, race laps/rivals/players/cc/skill | `nrlimits.RACE` / `NRArcade.DEFAULTS` + packer i16 |
| `arcade:skate` | game title | run seconds, goal score, max speed, ollie, gravity, park (Plaza / Bowl / Street) | `nrlimits.SKATE`, `NR.buildDSSkate` clamps |

Values are refused, not silently clamped, by `NRCaps.set`. The packers clamp to the same numbers, so a value copied
from the map always lands in the ROM. `test_caps.js` checks both sides at the boundaries and packs the project.

## Identity panel

`ds/editor/editor_identity.js` adds a **🪪 Identity** tab. It draws every lever from `NRCaps.groups(P)` with the
domain's widget (select for enums, colour picker for palettes, number with min/max, text with maxlength), shows the
legal rule next to it, and refuses invalid values through `NRCaps.set`. It does not hard-code a single range.

The same tab has two seeded buttons:

- **Remix identity** - `NRCaps.remix`, presentation plus kit-enforced gameplay only.
- **Remix level** - `NRCaps.remixLevel`: moves coins/enemies to free standing spots, then runs `NRKit.checkLevel`
  (the exact player simulation). Only an arrangement the checker calls finishable is committed; otherwise the level
  is untouched and the refusal says so.

## Capacity-checked level remix

```js
const r = NRCaps.remixLevel(P, levelIndex, { seed: 7, tries: 12 });
// r.ok, r.changed:[{type,from,to}], r.check (reachable, issues), r.tries
```

Deterministic for a seed, retries other arrangements when the first one fails, never returns a level the checker
rejects. The AI reaches it through the `caps_remix_level` tool (permission `workspace`), and "remix level 2" routes
to that tool in keyword mode.

## Tests

`node ds/tests/test_caps.js` — 41 checks: engine detection for platformer, store, race, bracelet, god sim, sigil,
puzzle, fight and world; every arcade mode reporting exactly its non-title defaults; palette/enum/range refusals
leaving the project untouched; title length, song bounds, race limits; determinism; levels still finishable after a
remix; legal colours after remixing a store game; brief content; tool permissions; the tool-box round trip; the
no-model keyword route; the race limits matching `nrlimits.js`; every per-engine domain checked at both boundaries
and packed (bracelet, god sim, sigil, puzzle, fight, world, skate); map resizes that keep the grid valid; and
`remixLevel` committing only arrangements `NRKit.checkLevel` proves finishable. `node ds/tests/test_identity_editor.js`
adds 6 checks that the Identity tab is syntactically valid, driven by `NRCaps`, registered in the editor and bundler,
and that the bundler no longer needs the author's machine path.
`node ds/tests/test_export_console.js` adds 11 checks that the two templates fixed in v1.49 really export for the
console they record: the SNES platformer is built, patched into the real `snes/side2d/nr_side2d.sfc` engine, and the
result must carry the project's data and a valid LoROM checksum; the PC store page must be self-contained and its
embedded game data must say `store3d` with this project's title and colour. Both run in CI.

## Honest gaps (towards "a ROM maker for every game")

1. **The 3D arcade modes (`store3d`, `sandbox3d`, `warfare3d`, `life3d`, `kartparty`, ...) still report their raw
   default keys without domains.** Only `skate` and `race` have named, clamped ranges; the other 3D configs are
   passed through to their packers, so the map reports them as "any" rather than inventing a range.
2. **The Identity panel is wired and bundled, but was not visually exercised here.** `build_editor.py` is now
   portable (it resolves its own root and tolerates a missing catalog database), and `ds/dist/notareal_studio.html`
   builds from this checkout with the tab in it; no browser was available in this environment to click through it.
3. **Level remix checks finishability, not sprite/ROM budgets.** `NRFit.check` still has to gate a level remix on
   the target console's sprite and data size before it can promise a fitting ROM.
4. **No ROM-space check after a remix.** `NRFit.check` covers sprites, channels and data size for the platformer
   family; the arcade/3D exporters need the same treatment before "change anything" can promise a fitting ROM.
5. **The desktop bundle** embeds `nrcaps.js` only after `editor/build_editor.py` is re-run in the tree that owns
   `/home/claude/notareal-kit/ds` (the module is already on that list).
