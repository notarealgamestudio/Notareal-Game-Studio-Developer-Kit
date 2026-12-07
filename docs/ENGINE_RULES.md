# Engine rules — making a different game out of the same engine

`ds/world3d` (the `sandbox3d`, `warfare3d` and `rpg3d` game types) reads a **`RULS`** section from the game
block. Everything here is data: no C, no engine rebuild. The AI tools write it, the packer packs it, the ROM
applies it.

The design borrows from three games at once:

- **wasteland RPG** for the systems: a world that can be made tougher or richer, loot that matters.
- **open-frontier western** for the open-world feel: long days, and honor that moves when you kill someone.
- **sandbox** for the sandbox: flood the map with extra enemies and see what happens.

## Presets

| preset | borrows from | enemy scale | loot | day | honor start / per kill | extra enemies |
| --- | --- | --- | --- | --- | --- | --- |
| `wasteland` | wasteland RPG | 100% | 55% | 600 s | 0 / −2 | 2 |
| `frontier` | open-frontier western | 90% | 35% | 900 s | +25 / +3 | 0 |
| `mayhem` | sandbox | 150% | 80% | 300 s | 0 / −1 | 8 |

Explicit fields win over the preset, so `{ preset: 'mayhem', enemyScale: 120 }` is a mayhem world with
normal enemies.

## What each field does

| field | range | engine behaviour |
| --- | --- | --- |
| `enemyScale` | 50–300 (%) | multiplies enemy HP at spawn (never below 1). Damage is untouched, so a 300% world is a slog, not a one-shot. |
| `lootChance` | 0–100 (%) | chance a killed enemy drops a pickup (health or ammo) |
| `dayLen` | 0–3600 s | 0 = the classic static sky; otherwise the sky clear colour follows a cosine day/night curve |
| `honorStart` | −100–100 | starting honor, shown in the top-right of the bottom screen |
| `honorStep` | −10–10 | honor gained (or lost) per kill; clamped to ±100 |
| `extraSpawns` | 0–16 | extra enemies of this game's own types spawned near the player at the start. They are pressure, not objectives: the mission goal still counts only the placed enemies. |

Every one of these is validated in one place (`W3.validateRules` in `ds/kit/nrworld3d.js`), used by the
packer and by the tools, so the AI and the game can never disagree about what a number means. Out-of-range
values are clamped and reported; an unknown preset is refused.

## Setting them

```bash
node ds/tools/devkit.js tools                     # the two tools below, with inputs and permissions
```

```js
// read: presets, what the project uses now, and the values the engine will actually get
NRTools.run('world3d_rules', { dir: '../Wasteland' });

// write: a preset plus overrides; a backup is taken first and an invalid call changes nothing
NRTools.run('world3d_set_rules', { dir: '../Wasteland', preset: 'frontier', rules: { enemyScale: 110 } });
```

In `project.json` it lands as `arcade.cfg.rules`. Rebuild the ROM to pack it.

## Already data-driven, no rules section needed

The engine was already customizable well beyond these knobs — this table is the rest of the customization
surface, and everything in it is packed from the project rather than compiled:

| what | where it comes from | tool |
| --- | --- | --- |
| boxes, ramps, props, pickups, spawn point | the shared 3D level builder (`project.level3d`) | the editor's 3D level tab |
| weapons: damage, rate, magazine, pellets, reserve, spread, auto, reload (4 max) | the game type's table, overridable per project | `project.arcade.cfg` |
| enemy types: HP, shield, speed, damage, cadence, burst, accuracy, score, scale, range, colour (4 max) | the game type's table | `project.arcade.cfg` |
| items and the starting bag (8 slots) | `DS_ITEMS` + `arcade.cfg.inventory` | `inventory_list`, `inventory_validate`, `inventory_edit` |
| movement feel: run, jump, gravity; camera mode | the game config | `project.arcade.cfg` |
| sky, ground and object colours, title, health, shield, goal, timer | the game config | `project.arcade.cfg` |

## Where it lives in the block

```
NRGDATA1  header 20 bytes + n sections x 12
  W3DW   mode, counts, spawn, sky, physics, title            (header 80)
         boxes 24 / entities 8 / weapons 24 / enemy types 16
  INVT   item table + starting slots                          (rpg3d)
  RULS   'RULS' version flags enemyScale lootChance
         dayLen honorStart honorStep extraSpawns pad           (16 bytes)
  FRNT   frontier world data
```

A block without `RULS` is the classic game: 100% / 40% / static sky / no honor. Nothing breaks.

## Not built yet

These are the wasteland RPG / open-frontier western systems that need engine code, not data — listed so nobody
mistakes the current knobs for them: mounts and horse stables, settlement building and its budget, weapon
and armour modding, factions and reputation, weather beyond the sky colour, radiant quests, and hunting
with pelts. Each becomes a rule field only once the engine actually implements it.

## Verification

- `ds/tests/test_world3d_rules.js` (30 checks): presets, override precedence, clamping and refusals, the
  packed bytes, the section being optional, all three presets producing a valid world, and the two tools
  round-tripping a project.
- The engine side (`rules_read_section`, honor, day cycle, extra spawns in
  `ds/engine/world3d/source/main.c`) is source only until a ROM is rebuilt with BlocksDS; the C inventory
  core is host-tested, this part is not yet.

## ds/side2d: themes and feel (16-bit platformer + block-theme platformer)

Second engine of the customization pass, shaped by the answer "16-bit platformer + block-theme platformer".
Themes and feels are **data**: `kit/nrside2d.js` writes `project.meta` and `project.style`, and the packer
(`kit/nrkit.js`) already puts that record into the `META` section of the game block. The engine reads `META`
today, so a theme works on the current ROM - no engine change and no toolchain. Power-ups also pack as data,
but the DS engine was rebuilt to read their new object types (see below).

### Themes (block-theme editor's level themes)

| id | name | backdrop | feel | lives |
| --- | --- | --- | --- | --- |
| `grass` | Overworld (grass) | rgb(100, 170, 240) | classic | 3 |
| `cave` | Underground (cave) | rgb(14, 14, 24) | snappy | 3 |
| `castle` | Castle | rgb(44, 16, 14) | classic | 3 |
| `ghost` | Ghost house | rgb(30, 22, 46) | floaty | 5 |

A theme sets the backdrop colour (`meta.backdrop`, the sky behind the level), the starting lives, and the
default movement feel. Say `feel` explicitly to override the theme's choice, or `lives` to override its count.

### Feels (16-bit platformer movement)

The feels are the measured movement presets already in `NR.PHYSICS` (`kit/nrkit.js`), not new numbers:

| id | name | gravity | jump | jumpRun | run | runFast | accel | maxFall |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| `classic` | Classic platformer (16-bit platformer) | 0.1875 | 5.0 | 6.06 | 1.25 | 2.25 | 0.094 | 4 |
| `floaty` | Floaty adventurer | 0.125 | 3.6 | 0 | 1.0 | 1.5 | 0.0625 | 3 |
| `skate` | Skate run | 0.2 | 4.8 | 6.2 | 1.9 | 2.8 | 0.035 | 5 |
| `snappy` | Snappy arcade | 0.25 | 4.6 | 5.2 | 1.5 | 2.25 | 0.12 | 5 |

`jumpRun` is the run-jump speed (SMW's speed-dependent jump: `main.c` adds `(jumpRun - jump) * speed / runFast`),
and `maxFall` caps the fall speed. Gravity is doubled while the jump button is released, which is SMW's
hold-to-jump-higher rule. All of it is already consumed by `ds/engine/side2d/source/main.c`.

### Tools

- `side2d_style` (read): the four themes, the feels with their sources, and what the project uses now.
- `side2d_set_style` (workspace): `theme`, `feel`, `lives` (1-9). One call must set at least one of them.
  Unknown ids and out-of-range lives are refused **before** anything is written; valid calls back up
  `project.json` first. Rebuild to pack the change.

### Power-ups on DS

The eight 2D power-ups are level objects `{ type: 'power', power: '<id>', x, y }`. `kit/nrkit.js` packs one as
object type `9 + NR2DPowers.IDS.indexOf(power)`, so the four-byte object record keeps its existing layout and
old nine-type levels pack unchanged. The rebuilt `engine/side2d` reads types 9-16 and implements the same
effects as Test play: speed 1.6x, high jump 1.3x, a 15-second shield, coin magnet, one double jump, double
coins, an 8-second enemy freeze and an instant extra life. A HUD label and a generated diamond icon show the
active pickup. Platformer projects exported as World maps use the same powers in World mode: `NRWorld.compileDS`
writes entity type 13 with the power index in the record, and `source/world.inc` applies the same effects. World
extra lives are retries (`LIFE +N` in the HUD): the next fatal hit reloads the current map at its entry instead of
ending the game. The SNES side2d ROM is prebuilt and has no source in this repository, so it still ignores powers.

### Not built (needs engine code, listed so the knobs are not mistaken for it)

A level **time limit** and hurry-up music, **autoscroll**, **dragon coins** (the five red coins), a
**secret exit** and a second goal per level, per-level themes (one theme per project), an on-DS level
editor (block-theme editor's actual idea), and water/swimming levels. Each becomes a rule field only once
`main.c` implements it.

### Verification

- `ds/tests/test_side2d_style.js` (29 checks): the four themes and their sources, refusals for unknown
  theme/feel/lives/empty calls, a non-mutating apply, the packed `META` bytes read back for lives, backdrop
  and every physics number, the example project still packing with its own assets, and both tools
  round-tripping `project.json` (including a refused write leaving the file byte-identical).
- The engine half needs nothing new: `main.c` has read these `META` fields since the platformer shipped.

## ds/arcade: a Nova campaign you can finish (`kit/nrgradius.js`)

Third engine of the customization pass, from the answer "Nova, but Nova III was too hard to beat -
four levels, and power-ups from coloured enemies". It runs on the headless arcade runtime, so the whole
campaign is playable and testable without a DS: the campaign mode's create call, step it with keys,
draw it to a canvas.

### The four stages

| # | stage | theme | backdrop | boss hp | exclusive power-up | carrier (only source) |
| --- | --- | --- | --- | --- | --- | --- |
| 1 | First Approach | open space convoy | `#070d24` | 24 | Option | Red Hostile `#ff4a4a` |
| 2 | Meteor Belt | rock storm | `#190f08` | 32 | Homing Missile | Green Hostile `#4aff8a` |
| 3 | Ice Field | frozen debris | `#08131c` | 40 | Spread Shot | Blue Hostile `#4a9bff` |
| 4 | Core Assault | enemy stronghold | `#1a0714` | 48 | Nova Bomb | Gold Hostile `#ffd24a` |

Every stage also has the magenta **Power Capsule** (`#ff4ad2`), the common carrier. Destroying a carrier
drops a pickup that falls to you: the capsule cycles **Speed Up -> Rapid Fire -> Shield** (shield = a bubble
worth two hits), and the stage's own coloured carrier drops that stage's exclusive, which is available from
nothing else in the game. Power-ups carry over between stages (the Nova rule), and dying restarts the
current stage, not the run: you keep your rack and your score.

### Why this one is beatable (the Nova III problem)

These are deliberate, measured choices, not hope:

- **Bosses can be tracked.** No boss moves faster than the ship. The sweeping boss used to cross 120 px in a
  25-frame sine (up to 4.8 px/frame against a 3 px/frame ship); it now uses a 90 px / 55-frame sweep (max
  ~1.6 px/frame), so you can always stay under it and shoot it.
- **Boss fans have gaps.** A boss fires a 3-shot fan with 46 px spacing instead of a 5-shot wall. At the
  player's row the gaps are wider than the ship.
- **Enemy fire has a floor.** The fastest enemy fire interval in the whole campaign is 60 frames (stage 4);
  stage 1 enemies fire every 210. Fire intervals only ever get faster, never below that floor.
- **Boss hp stays under 60** (24 / 32 / 40 / 48) and every boss hp step is a stage step, so the curve is
  visible: enemy hp 1->4, waves 19->34 enemies, boss 24->48.
- **Lives and shields are generous.** Five lives, +1 per stage clear, a 60-frame grace at the start of each
  stage, and a shield pickup absorbs two hits. A hit clears the bullets around you (the runtime's mercy rule).
- **The first stage is a tutorial**: three scouts, an early capsule, and only then the Red Hostile.

### The weapon rack

`Speed Up` (3 steps) speeds the ship, `Rapid Fire` (2) shortens the cooldown, `Shield` (3 charges, +2 per
pickup), `Option` (2 wing guns that fire with you), `Homing Missile` (auto, while you hold fire), `Spread
Shot` (two angled shots with every shot), `Nova Bomb` (press C: clears bullets, 3 damage to everything, 10
to a boss). Everything is capped, and the rack is lost only by starting a new run.

### Tools

- `arcade_campaign` (read): the four stages, their look, boss, carrier colour, exclusive power-up, and the
  difficulty ladder.

### Verification

- `ds/tests/test_gradius.js` (44 checks): the four stages and their unique looks, one common carrier and one
  special carrier per stage, exclusivity of the four special power-ups, the difficulty ladder and its caps,
  the rack, the drop rules, and **four full playthroughs by a scripted autopilot that clears all four stages**
  (0-2 hits, roughly 80-110 seconds each). The autopilot is deliberately simple - emergency bullet dodging,
  lowest-enemy tracking, a pickup run when the air is clear - so its clears are a lower bound: on ten seeds
  it finishes eight, which is the evidence that the campaign is finishable, and the two losses are early
  deaths the bot cannot dodge rather than a wall a player would meet.
- The two fairness changes live in the shared runtime (`kit/nrarcade.js`): the boss sweep speed and the
  3-shot fan. They also make the plain `shmup` mode fairer; `tests/test_arcade.js` still passes.
### The DS port (source only)

The campaign is no longer PC-only. The DS `ds/arcade` engine now reads a **`CMP4`** section and does the same
thing as the PC runtime:

- **Format** (`kit/nrkit.js` -> `NR.shmupCampaign`): `[0]=1` version, `[1]` stages (1-4), `[2]` flags
  (bit 0 = power-ups on), `[3]=0`, then `u32` stage offsets at `4 + 4k`. Each stage is a **160-byte record
  laid out exactly like `SHMP`** (so every existing reader of a stage still works), except:
  - `[6]` is the stage's **exclusive power id** (`0` speed, `1` rapid, `2` shield, `3` option, `4` missile,
    `5` spread, `6` nova; `255` = none), and
  - enemy type **byte 7** is the **carrier code** (`0` plain, `1` the common capsule, `2` the stage's
    exclusive). Byte 7 was padding in `SHMP`, so a plain `SHMP` record reads as "no carriers".
- **Colours** (`main.c`'s `shm_col`): the table now has nine entries - 1 gold, 2 green, 3 purple, 4 white
  (the old set) plus 5 red, 6 bright green, 7 blue, 8 magenta (the capsule) and 9 amber. That is how a
  carrier is recognisable on the DS: it is the only enemy drawn in that colour, with two white corner pips.
- **Runtime** (`engine/arcade/source/main.c`): `CMP4` wins over `SHMP`; each stage loads its own record, keeps
  the rack, score and lives, and a cleared stage advances (+1 life, +1000 per stage) while a death reloads
  only the current stage. Carriers drop on death, drops fall and are collected, and the rack changes ship
  speed, fire interval, shield hits, Option wing shots, an aimed missile, Spread shots and the B-button Nova
  Bomb (clears enemy fire and damages everything).
- **Rules** live in their own module, `engine/arcade/source/{pwr.c,pwr.h}`: caps (speed 3, rapid 2, shield 3,
  option 2, missile/spread/nova 1), the capsule cycle, the shield's two hits, the fire-interval floor of 4,
  the speed cap of base + 3, spawn/step/collect and the "rack already full" result. This file has no DS
  headers, so it is compiled and tested on the host: `ds/tests/test_arcade_c.c`, 44 checks.
- **Bytes**: `ds/tests/test_campaign_ds.js` (41 checks) packs the real campaign and checks the header, the
  four stage records, boss hp 24/32/40/48, the magenta capsule in all four stages, four distinct special
  carrier colours (red, green, blue, gold), the exclusives `option/missile/spread/nova`, refusals for bad
  campaigns, that `buildDSArcade` emits `CMP4` (and `SHMP` only when there is no campaign), and that
  `main.c` really wires the section, the carrier byte, the colours, the drops and every rack effect.
- **Turning it on** for a DS project: `arcade.cfg.campaign` set to the campaign object (or its id) makes
  `NR.buildDSArcade` pack `CMP4` for the four-stage campaign; without it the project keeps the ordinary
  single-stage `SHMP` shmup.
- **Still not compiled**: `main.c` needs the BlocksDS toolchain, which is not available on this machine, so
  the engine half is source only - exactly like the world3d `RULS` reader. The first real ROM build is what
  proves it. What *is* proven here is the rule module (host C) and the data the engine will read (JS).

## Cosmos Keeper, Stage I: CELL (`ds/engine/godsim`, `kit/nrcell.js`)

The five-stage campaign is **added beside** the twelve-era game. Stage I is the tide pool: a stylus swim, four
part slots that matter, and a workshop that saves.

### The pool
256x192, one DS top screen. Hold the stylus to swim. Algae feeds a plant eater; prey flee and can only be
bitten with a jaw; predators chase and bite through armour; spikes hurt them back; toxin (range 36, 2 damage,
90-frame cooldown) and shock (range 54, 3 damage, 150 frames) are the two weapons. Energy drains every frame
plus one unit per frame while moving; at zero you lose a health point every third frame. Mutation points are
1 / 6 / 4 for algae / prey / predator (3 for a spiked predator) and `goal` (default 24) clears the stage.

### The workshop
A creation is `{ name, color, pattern, parts: [{ id, x, y }] }`, at most 8 parts, a 15-character name, 8
colours, 4 patterns. Eleven parts in six slots, each with a cost:

| part | slot | cost | what it does |
|---|---|---|---|
| flagellum | move | 1 | +0.55 speed |
| cilia | move | 1 | +0.25 speed, +0.30 turn |
| filter | mouth | 1 | +0.50 plant feeding, +2 reach |
| jaw | mouth | 2 | +0.50 meat feeding, bite 1, +2 reach |
| shell | armour | 2 | +0.60 armour, -0.20 speed |
| spikes | armour | 2 | thorns: whatever bites you takes 1 |
| eyespot | sense | 1 | +34 sense |
| antenna | sense | 1 | +50 sense, +0.15 turn |
| toxin | weapon | 2 | the toxin sting |
| shock | weapon | 3 | the electric sting, harder and shorter range |
| frill | decor | 0 | nothing (looks good) |

`speed` is capped 0.4-2.6, `turn` 0.04-0.9, `sense` 12-120, `armour` 0-0.9, `plant`/`meat` 0.05-1.2. Diet is
`plant` when plant feeding beats meat by 1.25x, `meat` the other way, `mixed` otherwise. `validate` is the
single source of truth for the packer, the sim, the tools and the DS: it returns `{ ok, problems, clean }`
and never throws. `save` writes `{ v: 1, kind: 'cell', build, sum }` with an FNV-1a checksum; `load` refuses
a foreign kind, an old version, a damaged build and a checksum mismatch, each with its own message.

### Where the bytes go
`NRCell.build(project)` writes a `CELL` section (48 bytes: version, part count, colour, pattern, goal,
canEvolveAt, algae/prey/predator counts, drain x100, 8 part ids, 15-byte name, mode in byte 35) into an
`NRGDATA1` block.
`NRCell.pack` alone returns just the section. The C side is `engine/godsim/source/cell.c` (no DS headers,
host-tested): the same table, caps, diet threshold, damage, cooldowns, mutation values, pack/unpack and the
48-byte save record. `main.c` reads `CELL`, and only when the block has no `GSDT` - so the twelve-era ROM is
never interpreted as a campaign.

### Three life modes (`cell.c` modes, `cellmodes.h`)
Stage I is not one game: the mode is chosen in the editor and packed in the CELL section's byte 35, and the DS
engine now plays all three.

- **CELL** (0): the tide pool above, six levels from the tide pool to the Leviathan.
- **NUDIBRANCH** (2): same six levels, but every meal is a body plan. Algae grant photosynthesis (energy
  regenerates), and devouring a fish, crab, starfish, urchin, jelly or giant keeps its ability for the rest of
  the run: fast fin (+0.24 speed), crab shell (+0.18 armour), starfish regeneration (1 health every 14 frames),
  urchin spines, jelly shock and giant size. Abilities persist across the six levels and through the workshop,
  and the body can grow to 26 px, past the cell's cap. They are not in the 48-byte save, so a reboot restarts
  the body collection; the campaign position is kept.
- **HUMANOID** (1): one life instead of six levels. Sperm race (eight rivals swim to the egg; touch rivals to
  absorb their ability), womb (five nutrients), then a 384x288 creature world where food is eaten to grow up.
  Clearing it shows the ending card and goes straight to the Stage I ending, so the hand-off carries the
  humanoid's body as a **biped** rather than reading its parts.

The mode's numbers are portable C (`cell_mode_name`, `cell_body_ability`, `cell_abilities_apply`,
`cell_radius_mode_x10`, `cell_photosynthesis`, `cell_regeneration`, `cell_humanoid_next`), so `test_cell_c.c`
holds them without a DS. `cell_pack`/`cell_unpack` round-trip the mode, and an old section with a zero byte
still loads as CELL. The humanoid screens and nudibranch drawing live in `cellmodes.h`/`cellgame.h`.

### Stages II-V: the evolution campaign (`engine/godsim/source/spore.c`, `kit/nrspore.js`)
Stages II-V are one `SPOR` section carrying all four stages, read by the same god-sim ROM that plays Stage I.
A stage is a map of up to 16 places joined by two-way roads, up to 16 contacts (at most one per place) and up
to 8 replies each. Reply labels are capped at 28 characters and replies and greetings at 96, because that is
what the 256 px DS screens fit. Every string is a fixed NUL-padded ASCII field, so the DS points into the
section and never allocates.

The rules are the kit's rules: travel follows a road and refuses a locked place until a reply unlocks it; a
reply moves trust by its amount, clamped to -50..100; an ally reply recruits only at or above the contact's
`allyAt`; enough allies clear the stage, and `ADVANCE` moves to the next one (the fourth reports the campaign
complete). The 256-byte save record keeps the current stage, and every stage's place, visited/unlocked bits,
trust and allies, with an FNV-1a checksum; a save from another build is refused.

Caps and record sizes live in `spore.h` and are asserted from both sides: `test_spore_rom.js` compiles
`spore_dump.c` against `spore.c`, packs the default and an edited project with `kit/nrspore.js`, and compares
every field (42 checks); `test_spore_c.c` proves the rules, the refusals and the save record (64 checks). The
section is 16 bytes plus four stage blobs; the default project is about 18 KB, well inside the 64 KB block.

### Stage I -> Stage II: the cleared cell becomes the creature (`engine/godsim/source/evolve.c`)
The creature you start with is the cell you cleared, not a stock sprite. `evolve_from_cell()` in `evolve.c`
reads a `CellBuild` and fills a `SporeLook`: the cell's name (up to 15 characters), its palette colour from
`CELL_COLORS` (the same eight RGB values as `kit/nrcell.js` `PALETTE`), and a body plan from its parts - jaw,
toxin, electric organ, shell or spikes make a **brute**; antenna or eyespot without a weapon make a **bird**;
everything else stays a **quadruped**. The same mapping exists once in `kit/nrspore.js`
(`NRSpore.fromCell`), so the editor preview and the DS cannot disagree.

The five-byte stage header carries the starting creature: a 16-byte player name at offset 36 and the carried
colour and body at 52..55 (the header is 56 bytes; places start at 56). `spore_reset` derives the look from
stage data, `spore_carry_look` replaces it, and the 256-byte save keeps it at 232..251, so a handed-off run
survives a reboot. In a block with both `CELL` and `SPOR`, the Stage I ending offers **CONTINUE: STAGE II**:
`spore_begin_from_cell()` derives the look from `ccfg.build`, resets CREATURE, saves to the separate `.sp2`
slot and switches screens; the title also offers Stage II again after a reboot. Stage II saves live in `.sp2`
so Stage I's 48-byte `.sav` record is never overwritten.

`test_evolution_handoff.js` (58 checks) compiles `evolve.c` with `evolve_dump.c` and compares it with
`NRSpore.fromCell` on real `CELL` bytes for eight builds, proves the carry is idempotent and only re-applies
when the cell's build changes, and unpacks a carried `SPOR` section with the C reader to check the name,
colour and body reached the engine. `test_evolve_c.c` adds 22 host checks of the mapping alone.

### Not built
No mutation between Stages II-V beyond the `ADVANCE` hand-off, no attach-point dragging on the DS, no renaming
on the DS, no per-stage handicaps, no editor tab for the 3D creature models, and no rebuilt ROM:
`engine/godsim/nr_godsim.nds` predates `spore.c`/`evolve.c`, so the DS drawing, touch, hand-off screen and
save path are source only until a BlocksDS build and an emulator run. See `docs/COSMOS_KEEPER_M1.md`.

## Memphis Sigil: the music studio (`ds/engine/sigil`, `kit/nrsigil.js`)

A DS beat-making ROM with a small RPG layer. The studio is the game: eight drum rows x sixteen steps, a bass
piano roll, a melody layer, a song chain, a mixer, a tape deck and six mixtape slots.

### The three voices
- **Drums** (rows 0-6) are the twelve original synthesised sounds in `synth.h`, tunable per row (`pitch -12..12`)
  and levelled per row. Four kits (`KIT_SND` in `main.c`, `KIT_LIST` in the kit) rewrite the eight row sounds.
- **Bass** (row 7) is the 808 BASS sample or one of eight bass voices, with a root note and 13 semitones in the
  808 tab. The bass voice is `P.bassv` (255 = the sample).
- **Melody** is `P.mel[pattern][step]` (0-24, 255 = rest), one of the twelve Crypt Keys voices (`P.melv`) at
  octave `P.meloct` (2-5), played on hardware channel 9. It is entered in the MEL tab or recorded live from the
  KEYS tab, and it never overwrites the bass.

### Timing
One hardware timer at 96 PPQ (24 ticks per sixteenth), the same clock for every row and the melody. Swing
delays odd steps by `P.swing` ticks. Cart chains up to sixteen patterns.

### Saving
`.msig` v3 (see `docs/SIGIL_STUDIO.md` for the layout): 1681 bytes, CRC-32, versioned payload, and v1/v2 files
still load with defaults for the fields they never had. Slots live on the SD card with a RAM copy, a
verify-before-replace write and a `.bak` fallback; the six mixtape slots are the first six project slots, and
each can be renamed.

### Not built
No melody polyphony, no sample chop/trim, no per-track effects, and the PC WAV preview renders drums and bass
only (the DS plays the melody). The ROM in the repo predates the v3 pass, so the new screens are source only.

## Timeline coverage: every game type has sections (`kit/nrtimeline.js`)

The Timeline is the build order of a game, and it is not limited to platformers. `NRTimeline.forProject(P, engine)`
returns a ready timeline for whichever engine the project uses, and `tplTimeline` in the editor wraps it in a title
screen and credits:

| Game type | Sections it puts on the track |
| --- | --- |
| Platformer | one `level` per level, with that level's cutscene before it |
| Racing | one `race` per track (on DS / SNES the arcade race engine instead) |
| RPG / open world | the first world map as a `world` section (small consoles use the same section for their RPG ROM) |
| First-person (N64 / PSX) | one `fps` section per maze |
| Fighting / wrestling | one `fight` section |
| Puzzle | one `puzzle` section (match-3 or bracelet arrange) |
| Rhythm / music maker | one `sigil` section |
| Bracelet shop | one `bracelet` section |
| God sim | one `godsim` section |
| Any arcade engine | one `arcade` section carrying that mode and its settings |

Intro cutscenes go before the first game section, per-level cutscenes before their level, and ending cutscenes
after the last one. The palette offers the same list, and `T.CAN` states which families each console can build in
one ROM (DS adds the sigil / bracelet / god sim ROMs; N64 adds its 3D arcade engines and the wrestling engine;
SNES adds its Mode 7 kart race). A console that builds one engine per ROM still refuses a mixed timeline — that
check is unchanged, and the PC / Xbox package remains the way to mix genres.

## DS wrestling: body-part damage (`ds/engine/wrestling`, `kit/nrkit.js`)

The DS engine keeps the AKI idea that damage is local, not just a health bar. Four parts accumulate
separately (`source/limb.h`):

| Part | Effect at 100 damage |
| --- | --- |
| Head | +50 frames of knockdown before the wrestler can get up |
| Body | no extra effect; it is where generic damage lands |
| Arm | damage dealt drops to 75% |
| Leg | movement drops to 67%, kick-out mash needs up to 8 more presses; the CPU misses kick-outs sooner |

Strikes and the strike chain work the head, stomps / elbow drop / leg drop work the legs, the DDT and
neckbreaker work the head, slams and the top-rope move work the body. Part damage equals the health damage
of the hit and stops at 100. A part that crosses 60 is announced once, and the HUD draws four bars under
each spirit bar.

The switch is the WRCF rules byte (header byte 2, bit 0), written by `NRKit.buildDSWrestling` from
`P.wrestle.limbs` and exposed as a checkbox in the Fight tab. Data that stores 0 keeps the old behaviour.

## NOTAREAL WRESTLING 64: the AKI-inspired N64 match engine (`ds/engine/wrestling64`, `kit/nrwrestling64.js`)

A separate Nintendo 64 engine, not a port of the DS wrestling ROM. It is deliberately split: `match.c` owns
the rules and move table, `main.c` owns the software renderer, menus and input. The host test links only
`match.c`, so the mechanics are tested without an N64 emulator. The editor writes a `WR64` section into the
engine's `NRGDATA1` slot; it never rebuilds the ROM.

### Match rules
- **Spirit / finisher:** attacks and taunts add spirit. At 100, a close B grapple uses the wrestler's
  finisher and spends the bar. Finishers cannot be reversed. The finisher move is also slot 9, so an
  incorrect finisher index cannot silently pick a normal move.
- **Strikes and grapples:** A is the weak strike; B at range is the strong strike; B close starts a front
  grapple, with the stick choosing up/down/left/right. Behind the opponent, B uses the back-grapple slot.
  Running, downed-opponent and corner states choose the run, ground and top-rope slots.
- **Reversal:** Z blocks. A Z press as the opponent starts a move opens a short window; reversal chance is
  the move's reversal rating plus the defender's technique, against the RNG. The AI has a reaction check
  based on difficulty.
- **Damage:** each move has a body part. Damage is scaled by strength/endurance and raises that limb's
  damage. Limb damage (when the rule is on) increases damage taken, slows movement through leg damage and
  makes kick-outs harder through head/leg damage. Health never goes below zero.
- **Pin:** only on a downed opponent in range. The defender mashes A/B; the threshold rises as health and
  spirit fall. The count is three seconds. Rope proximity breaks it when rope breaks are enabled; another
  standing wrestler can break it. Pins are refused in Cage Escape and Last Man Standing.
- **Match types:** Singles and No DQ end on a pin/submission. 2 out of 3 Falls resets health after the first
  fall. Triple Threat and Fatal 4-Way use three/four selected wrestlers. Last Man Standing uses a ten count
  after a knockdown. Iron Man compares falls when time expires (a tie is a draw). Cage Escape ends when a
  wrestler climbs out at a corner; the AI walks to a corner and climbs too.
- **Determinism:** `wr_seed` is set from the header/roster/pick count, so the same match setup and inputs
  replay the same way; the host test uses this.

### The data and the limits
24 moves, 12 slots: weak, strong, four front grapples, back, ground, top rope, finisher, run and spare.
Frame data is fixed in C; the editor chooses slots and the finisher. 64-byte header and 52-byte wrestler
records are asserted by the C test and mirrored by `kit/nrwrestling64.js`. Four wrestlers can be selected in
the menu; the arena is software-rendered, so there are no RSP effects. See `ds/docs/N64_WRESTLING.md`.

### Create-a-Match (studio engine)
The studio match (`kit/nraki.js`) builds a stipulation out of the same rule pieces the cartridge uses, so a
project can ship matches the retail games never had. Entries are saved in the project as `wrestle.custom`,
normalised by `A.customList` (win conditions, time limit, rules, an "I quit" call) and listed in the game's
match menu with ids from 100 up, after the nine built-in stipulations. `A.begin` resolves such an id into the
base stipulation plus `m.custom`, and only that match is affected — the defaults are unchanged.

- **Win conditions:** pinfall, submission and knockout can each be switched off. A knockout is a wrestler
  held at zero health on the mat for four seconds; the referee stops it. A match with every condition off
  keeps pinfall so it cannot run forever.
- **Time limit:** 5, 10, 15 minutes or no limit (`m.noLimit`), shown as NO TIME LIMIT in the HUD.
- **Rules:** DQ for chair shots (the attacker loses), rope breaks, count-out, weapons, blood, stamina and
  reversals. Weapons, blood, stamina and reversals ride on the per-match `feel` copy, so a hardcore match
  does not change the next one.
- **Bases:** any of the built-ins — singles, 2 out of 3 falls, triple threat, fatal 4-way, Last Man Standing,
  Iron Man, Cage Escape, TLC. Cage and ladder always end by escaping.
- **Presets:** I Quit, Submission Only, Knockout Only, Hardcore Rules, Iron Man 15.
- **Editor:** Fight tab → Create-a-Match, with add/delete, name, base, time and the rule checkboxes.
- **Count-out:** the studio match now mirrors `match.c`'s ten count. In the standard singles types a
  wrestler can walk past the ropes (bounds widen from ±5.1 to ±7.6/±7.9), the referee counts each second, the
  HUD shows the number, the AI climbs back in after four seconds out, and ten seconds outside loses the
  match (in multi-man matches the referee drags them back in for a ten-point toll instead). Cage, ladder,
  Last Man Standing and No DQ have no count. The rule is rules bit 1 in the WR64 header, so the cartridge and
  the studio read the same switch; it defaults on, matching the ROM's own setup screen.
- **Not the cartridge:** the prebuilt .z64 reads a fixed C rule table, so custom matches play in the studio,
  the Windows page/ZIP and the PSX page only.

### Not verified
The ROM was built with libdragon and has a valid N64 header, but no N64 emulator is installed on this
machine, so booting and rendering are unverified. There is no pose-by-pose move editor and no in-editor match
preview.
