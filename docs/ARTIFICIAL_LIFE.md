# Artificial Life engine

`ds/kit/nralife.js` is the household life-simulation engine behind the life-sim games. It is a deterministic,
fixed-tick simulation with **no rendering inside it**, plus a playable 3D build in `ds/kit/nralife_ui.js`
(registering `NRArcade` mode `alife`). It is original work built to the attached design notes; no Sims assets,
names, logos or plumbob are used.

## What the simulation does

- **Six needs** (hunger, energy, hygiene, social, comfort, fun) on 0–100, decaying at documented hourly rates
  and restored by object actions. Every value is assembled in one place in `nralife.js`.
- **Nine emotions** derived from needs and career performance, with a short event override (an argument makes
  someone angry, a compliment makes them happy).
- **Personality** (neat, outgoing, active, playful, nice, ambitious) affecting decay and interaction outcomes;
  **six skills** (cooking, charisma, creativity, mechanical, fitness, logic) trained by actions.
- **Five careers** (business, entertainment, medicine, law enforcement, culinary) with shifts, level,
  performance, promotion and household pay. A Monday 9 AM medicine shift is pay day, not a stub.
- **Separate friendship and romance**, trust, labels, compatibility from personalities, and bounded memory
  records. Romance gates flirting, kissing and family formation.
- **Autonomous planner** with the documented `IDLE → PLANNING → RESERVED → EXECUTING → COMPLETE` states,
  object reservations (two people cannot use the fridge at once), blocked-object fallback and routine memories.
- **Household** with shared funds, member switching that does not reset another member's action, careers,
  object buying, moving in, pregnancies, births, inherited traits, parent links, a family tree and life stages
  (baby, child, teen, adult, elder).
- **Fixed one-minute ticks** with a seeded RNG, so the same seed produces byte-identical saves after the same
  number of ticks.

## Playable build (PC / Xbox)

```js
const g = NRArcade.create('alife', { seed: 11 }, { seed: 11 });
g.step(keys);      // 1/60 s; keys = { up, down, left, right, z, x, c }
g.draw(ctx);       // 320×240 canvas
g.G                // simulation (for tests and tooling)
```

The build is one furnished starter home (fridge, stove, shower, bed, sofa, TV, table, bookshelf, phone,
toilet), third-person movement and collision, live needs/emotion HUD, autonomous household members walking to
the objects they reserved, object interactions, conversations, relationship/career/memory menus and member
switching. `nralife_ui.js` reuses the kit's software 3D renderer (`nr3d.js`) and animated actors (`nranim.js`).

Controls: arrows / WASD move, left/right turn the camera, **Z** interact or confirm, **X** menu or back,
**C** fast-forward. Near a person, **Z** opens the social list. In the menu, left/right changes tab.

The single-file PC export is produced by the existing `NRPc.arcadeHTML` path; `nrpc.js` now bundles both modules.

## Saves and the console data contract

- `AL.save(G)` writes JSON with magic `NRAL`, version `1`, and an FNV checksum over the state. `AL.load`
  refuses foreign files and checksum mismatches. A save round-trips every field, including family and memories.
- `AL.pack(G)` writes the compact **ALCF** little-endian block (fixed 36-byte character records, 7-byte object
  records, 4-byte relationship records) for console engines. `AL.unpack` reads it. This is the data contract
  those ports will share with the simulation, not a substitute for a renderer.

## Platform status (honest)

| System | Status | What exists / what is missing |
| --- | --- | --- |
| PC / Xbox | **Playable** | `nralife.js` + `nralife_ui.js`, PC export, headless render/step test. |
| Nintendo DS | **Not built** | Simulation and ALCF packer exist. No DS native mode: the DS uses the separate `world3d` libnds engine, and this machine has no BlocksDS/devkitARM toolchain. |
| Nintendo 64 | **Not built** | Same core/packer. The N64 uses `ds/engine/w3soft`; a native life mode is not written. No N64 emulator here, so nothing could be boot-verified. |
| PlayStation | **Not built** | Same core/packer. The PSX build shares `w3soft` sources, but the PSn00bSDK toolchain is absent, so it was not built. |

`nralife.js` exports `AL.PLATFORMS` with the same status, and `NRFit` no longer reports a DS exporter for
`arcade:alife` (it is in the 3D list but `arcade3d` exports to PC only). Do not present these consoles as ported
until a native mode has been built and booted.

## Files

- `ds/kit/nralife.js` — simulation, save/load, ALCF packer, content tables, platform status.
- `ds/kit/nralife_ui.js` — `NRArcade` mode `alife`: 3D home, controls, HUD, menus.
- `ds/kit/nrpc.js` — bundles both modules into the single-file PC export.
- `ds/kit/nrtimeline.js` — engine appears in the editor engine list.
- `ds/editor/build_editor.py` — bundles both modules into `ds/dist/notareal_studio.html`.
- `ds/tests/test_alife.js` — 16 checks (see below).

## Verification actually run

```bash
node ds/tests/test_alife.js          # 16 pass, 0 fail
node ds/tests/test_caps.js           # 41 pass
node ds/tests/test_identity_editor.js# 6 pass
node ds/tests/test_kit.js            # 41 pass (from ds/tools)
node ds/tests/test_ai_games.js       # 136 pass
node ds/tests/test_tools.js          # 38 pass
node ds/tests/test_emu_matrix.js     # 10 pass
```

The PC build was stepped and drawn against a headless canvas stub; the page was produced by the real PC
exporter. The game was **not** clicked through in a browser and no console ROM was booted.
