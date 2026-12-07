# Cosmos Keeper, Milestone 1: Stage I "CELL"

Cosmos Keeper now has a **five-stage campaign beside the twelve eras**, not instead of them. Stage I is the
first one built, and this milestone is what "built" means here: a headless pool you can play on the PC, a
Cell Workshop you can save and load, tests for the normal and the broken paths, and the DS half written but
**not compiled** (there is no BlocksDS toolchain on this machine).

The twelve-era game (`GSDT`) is untouched. A ROM built from the campaign block (`CELL` and no `GSDT`) boots
into the pool; a ROM with the eras still boots into them. Nothing is shared or replaced.

## What you do in the pool

You are a cell in a 256x192 tide pool (exactly one DS top screen). The stylus steers: hold where you want to
go and the cell swims there, it does not teleport.

- **Algae** (green dots) feed a plant eater and grow the cell.
- **Prey** (pale, four pixels) flee when you are close. A **jaw** lets you bite them: B kills at touch range.
- **Predators** (dark red, ringed) chase you. Every bite costs health, reduced by **armour**.
- **Spikes** hurt whatever bites you, so armour can be a weapon.
- **Toxin** and **electric organs** give B a sting with a cooldown (90 and 150 frames); the toxin reaches
  further than the shock but hits less hard.
- Energy drains every frame and faster when you swim. At zero energy you starve, one health point every
  three frames.
- **Mutation points** are the stage's score: 1 per plant, 6 per prey, 4 per predator (3 for a spiked
  predator). Reaching `goal` clears the stage; losing all health ends the run.

That is the whole of Stage I by design - the blueprint says to start at Milestone 1 and *not* with a giant
content database. Evolution, the other four stages, and the between-stage workshop are later milestones.

## The Cell Workshop

A cell is a small data model, and the same one on both platforms:

```
{ name: "FIRST SPARK", color: 0, pattern: 0, parts: [{ id: "flagellum" }, { id: "filter" }] }
```

- **Eleven parts** in six slots: move (`flagellum`, `cilia`), mouth (`filter`, `jaw`), armour (`shell`,
  `spikes`), sense (`eyespot`, `antenna`), weapon (`toxin`, `shock`), decor (`frill`).
- **Eight parts maximum**, a name of at most 15 characters, a colour from the eight-colour palette, one of
  four patterns.
- **Stats are derived, never stored**: `speed`, `turn`, `sense`, `armor`, `thorns`, `toxin`, `shock`,
  `plant`, `meat`, `bite`, `reach`, `complexity`, plus a `diet` of `plant` / `meat` / `mixed`. Every part has
  a cost, nothing is free: a shell buys armour with speed, a weapon spends complexity you could have spent on
  sensors.
- **Refusals are explicit**: no name, a name too long, no parts, nine parts, an unknown part (named in the
  message), an unknown colour, an unknown pattern, a non-object. `validate` returns `{ ok, problems, clean }`
  and never throws.
- **Opening the workshop pauses the pool**; `closeWorkshop(build)` refuses an invalid creation and leaves the
  old one running, and applies new stats immediately when it accepts.
- **Saving** is a versioned record (`v: 1`, `kind: 'cell'`) with an FNV-1a checksum over the canonical
  creation. A tampered record, another game's record, an old version, or a damaged build inside it is
  refused with a reason. **Sharing** is a four-field code (`NAME~colour~pattern~part+part`).

## On the DS

`ds/engine/godsim/source/cell.c` + `cell.h` are the same rules with no DS headers, so the host compiler
proves them:

```
cc -std=c99 -Wall -Wextra -Werror -I ds/engine/godsim/source \
   ds/engine/godsim/source/cell.c ds/tests/test_cell_c.c -o /tmp/t_cell && /tmp/t_cell
```

Fixed point instead of floats (`speed`, `turn`, `armour`, `plant`, `meat` are x100), the same part ids in the
same order as the kit, the same caps (armour 90, speed 260, diet threshold 1.25x), the same mutation values.
`cell_pack`/`cell_unpack` read the 48-byte `CELL` section and `cell_save_record`/`cell_load_record` read a
48-byte save record with the checksum.

`main.c` adds: the pool on the top screen, stylus steering with B (or the STING button) for the sting, a
bottom-screen panel with food/health/mutation bars, the workshop as an eleven-button grid plus COLOUR /
PATTERN / RESET / DONE, a result panel, and `<rom>.sav` through `fatInitDefault()`.

**Not compiled.** `main.c` needs BlocksDS; this machine does not have it, so that file is source only, like
the world3d `RULS` reader and the arcade campaign. What is checked here is the rules module (host C, 52
checks) and the bytes the engine will read (74 JS checks, including the exact 48-byte section that the C test
also holds, so the two layouts cannot drift apart silently). The first real ROM build is what proves the
drawing, the touch and the save file.

## Data layout

`CELL`, 48 bytes, packed by `NRCell.build(project)` into an `NRGDATA1` block:

| offset | size | meaning |
|---|---|---|
| 0 | 1 | version (1) |
| 1 | 1 | part count (1-8) |
| 2 | 1 | palette colour (0-7) |
| 3 | 1 | pattern (0-3) |
| 4 | 2 | mutation goal, little endian |
| 6 | 2 | `canEvolveAt` (kept for the evolution milestone) |
| 8 | 1 | algae count |
| 9 | 1 | prey count |
| 10 | 1 | predator count |
| 11 | 1 | energy drain x100 per frame |
| 12 | 8 | part ids, `cell.h` order |
| 20 | 15 | name, zero padded |
| 35 | 13 | reserved (zero) |

`cell_unpack` fills in playable defaults for a section with zero counts or no goal, so a hand-edited block
cannot produce an empty, unwinnable stage.

The `.sav` record is 48 bytes: version, kind, part count, colour, pattern, mutations, 8 part ids, the name,
and an FNV-1a checksum at 44-47. A record whose checksum does not match the build it carries is refused.

## Tests

- `ds/tests/test_cell.js` - **73 checks**: the workshop (stats, caps, diet, complexity, every refusal), save /
  load / share codes (round trip, tampered checksum, wrong kind, old version, damaged build, junk), the pool
  (determinism, eating, hunting with and without a jaw, armour, thorns, toxin cooldown and range, starvation,
  losing, clearing, the workshop pausing and applying), snapshots, config edges, and the `CELL` section bytes.
- `ds/tests/test_cell_c.c` - **52 checks**: the part table, validation and normalisation, add/remove limits,
  stats and caps, diet, damage with armour, cooldowns, mutation gains, growth radius, pack/unpack, defaults,
  the save record and its refusals, and byte-for-byte agreement with the kit's `CELL` section.

Run them from `ds/tools` (`node ../tests/test_cell.js`) and from the repository root (the `cc` line above);
both are in CI.

## What is deliberately not here yet

- A ROM build of the other four stages (II-V). Their engine source is now written (`engine/godsim/source/spore.c` and `sporegame.h`, fed by the `SPOR` section from `kit/nrspore.js`), and the rules and the data are host-tested, but `engine/godsim/nr_godsim.nds` predates that code, so no DS build of them exists yet.
- An on-DS cell editor beyond the part grid: no renaming, no dragging parts to attach points (the data model
  carries `x`/`y` already), no palette editing beyond cycling the eight colours.
- An editor tab for the workshop; today the stage is data (`NRCell.build`) and the PC sim, not a studio panel.
- Anything that needs a ROM build: the DS drawing, touch and `.sav` path are unverified until BlocksDS runs.
