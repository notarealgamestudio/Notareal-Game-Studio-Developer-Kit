# AI developer foundation

Three modules, all plain kit modules (browser global + node `require`, no dependencies):

- **`ds/kit/nrtasks.js`** — the development manager: task states, journal, permissions, approval gates, checkpoints.
- **`ds/kit/nrcaps.js`** — the capability map: every editable lever of the open game with its legal values, the
  seeded `remix`, and the brief that is injected into every planning prompt (`caps_list` / `caps_brief` / `caps_set` /
  `caps_remix` / `caps_remix_level`, all permission-checked). See `docs/GAME_IDENTITY.md`.
- **`ds/kit/nrdevtools.js`** — 35 standardized developer tools (project, files, source, ROM, assets, build,
  emulator, gameplay test, engine library, backups, logs, diagnostics), registered into the existing tool
  registry `ds/kit/nrtools.js` so the AI dock sees them next to the studio tools. The desktop editor reaches them
  through `POST /api/dev` (projects folder only); the dock's `dev_tools` / `dev_tool` tools keep the model prompt
  short while every developer tool stays callable.

```
                 ┌──────────── nrtasks.js (manager) ────────────┐
 request ──────▶ │ task state machine · journal · permissions   │
                 │ checkpoints · approve / reject · report      │
                 └───────────────┬──────────────────────────────┘
                                 │ every call goes through
                 ┌───────────────▼──────────────────────────────┐
                 │ nrtools.js registry (tools + GBNF grammar)   │
                 └──┬──────────┬───────────┬───────────┬────────┘
                    │          │           │           │
              studio tools  nrdevtools  nrplatform   nremu
              (28, existing) (30, new)   (DS build)  (adapter)
```

## Operating modes

| Mode | Behaviour |
| --- | --- |
| `autonomous` | Runs `read` / `workspace` / `command` steps immediately. `destructive` and `release` steps become proposals. |
| `guided` | Every step becomes a proposal: tool, arguments and reason are recorded, and nothing runs until `approve`. `reject` keeps the reason and changes nothing. |

```js
const t = NRTasks.create({ task: 'Add a pause menu', platform: 'nds', mode: 'guided',
                           engine: 'devkitarm', operations: ['edit_source', 'build_project'] });
NRTasks.start(t);
NRTasks.step(t, 'file_patch', { path: 'source/main.c', find: 'KEY_START', replace: 'KEY_SELECT' }, { ws });
// -> { ok:false, awaiting:true, proposal:{ id:'p1-…', tool:'file_patch', … } }
NRTasks.approve(t, 'p1-…', { ws });   // runs it, checkpoints first
NRTasks.reject(t, 'p2-…', 'wrong file');
NRTasks.undo(t, { ws, hooks:{ setProject } });  // project-level rollback
```

## Task states

`pending → planning → executing → building ⇄ testing ⇄ repairing → completed | failed`,
plus `awaiting_approval` from any working state. Illegal transitions are refused, so a stale step cannot
declare itself complete. Every transition and every tool call is written to a numbered journal.

## Permissions

| Level | Meaning | Example tools |
| --- | --- | --- |
| `read` | changes nothing | `project_info`, `file_read`, `rom_inspect`, `rom_validate`, `engine_list`, `emulator_list`, `dev_journal` |
| `workspace` | edits files inside the project folder only | `project_create`, `file_write`, `file_patch`, `source_create`, `asset_convert`, `engine_fork`, `workspace_backup` |
| `command` | runs a program (needs a real toolchain) | `build_project`, `emulator_run`, `gameplay_test` |
| `destructive` | cannot be rebuilt from the project itself | `file_delete`, `workspace_restore` |
| `release` | leaves the computer | `export_rom` (studio tool) |

Unknown tools default to `workspace`, never `read`. Destructive and release steps always require approval,
in both modes. `NRTasks.guard(task)` gives the same rules to any code that calls `NRTools.run` directly
(the keyword router, scripts, tests); with no guard installed, behaviour is unchanged.

## Workspace and recovery

- `ds/kit/nrworkspace.js` opens **one folder per project** and refuses any path that escapes it
  (`../` and absolute paths outside the root throw before touching disk).
- Every non-read tool takes a **checkpoint** (in memory for `nrtasks`, JSON on disk via `workspace_backup`)
  and `undo` / `workspace_restore` put it back.
- `.devkit/journal.jsonl` records project creation, file writes, patches, deletes, asset conversions,
  builds, ROM validation and every `gameplay_test` stage — that file is the development log.
- Errors are returned, never swallowed: `build_project` returns the compiler log plus parsed `errors[]`,
  `gameplay_test` returns per-stage results, and blocked operations return a code (`no-toolchain`,
  `unavailable`, `unsupported`) **with install steps**.

## Trying it

```bash
node ds/tools/devkit.js tools          # every tool: inputs, output, permission
node ds/tools/devkit.js doctor         # what is installed; says exactly what is missing
node ds/tools/devkit.js new ../Game --title "My Game" --gamecode MYGM
node ds/tools/devkit.js test ../Game   # build → validate → play → screenshots → report
```

## What is not done yet

- The **AI dock does not use the new manager yet**: `editor/editor_aidock.js` still calls `NRTools.agent`
  directly, so there is no approve/reject button in the app. The manager is exercised by the CLI, the
  library API and the tests.
- The developer tools are **desktop-only** (they need a file system). `launcher/server.js` now exposes them at
  `/api/dev` behind the same local-only + `X-Notareal` checks, confined to `Notareal_Data/projects` (override with
  `NR_DEV_ROOT`). A browser tab still cannot use them and says so; `dev_tools` lists them and `dev_tool` runs one.
- The dock calls `NRTools.agent` directly, so destructive developer tools are gated only by the `confirm:"yes"`
  argument, not by the manager's approve/reject UI. Use the CLI/manager for supervised work.
- The shipped `engine/world3d/nr_world3d.nds` was built before the inventory existed. The C source is the
  implementation; the ROM has to be rebuilt with BlocksDS (`ds/engine/world3d`, CI job `ds-engine-build`)
  before a downloaded ROM contains the bag. Nothing here was run in an emulator or on hardware: the bag
  test exists and its checks are verified against synthetic frames, but the DeSmuME run itself has not
  happened yet. The first real run is CI's `emulator` job, after the engine build succeeds.

## Inventory (Nintendo DS)

The DS `rpg3d` game type now has an inventory end to end, not just in the PC kit:

| Layer | Where | What |
| --- | --- | --- |
| Data | `kit/nrworld3d.js` → `INVT` section | 8-item table (name, kind, amount) + up to 8 starting slots, packed into the game block next to `W3DW` |
| Engine | `engine/world3d/source/inv.c` + `inv.h` | slots, cursor, use/remove and a 22-byte versioned save record. No libnds, so it is compiled and tested with the host compiler |
| Screen | `engine/world3d/source/main.c` | START opens the bag; Up/Down move, A use/equip, B close; bottom-screen list with counts |
| Save | `main.c` | `<rom>.sav` next to the ROM through `fatInitDefault()` (the BlocksDS `save_data` pattern): written after each use and on close, restored in `new_game` |

Tools (registered in `nrtools.js`, so the AI dock and the CLI see them):

| Tool | Permission | Use |
| --- | --- | --- |
| `inventory_list` | read | the eight items a DS rpg3d game can start with |
| `inventory_validate` | read | check a proposed slot list before touching a project |
| `inventory_inspect` | read | the inventory a project currently packs (`project.json` → `arcade.cfg.inventory`) |
| `inventory_edit` | workspace | set the starting inventory; an invalid list is refused and the file left untouched, a backup is taken first |

```js
NRTools.run('inventory_edit', { dir: '../Game', slots: [{ item: 'stim', count: 3 }, { item: 'bullets', count: 60 }] });
```

The DS engine has no radiation model, so RadAway and Rad-X show in the bag but answer `CANNOT USE` there (they still work in the PC kit). A use that would change nothing returns `INV_ERR_NOEFFECT` and keeps the item, on both platforms: no Stimpak is spent at full health. The save is 24 bytes, version 2, and carries a signature of the item table, so a save from a different project is refused rather than loading the wrong ids. The ROM also carries an `NRCAPS1` capability stamp, which is how the bag test knows a build predates the feature. Item ids, counts, duplicate items and the 8-slot limit are validated by one function (`W3.validateInventory`) used by both the packer and the tools.

Tests: `tests/test_inv_c.c` (host compiler, 35 checks: the eight behaviours plus refusal paths), `tests/test_inventory_ds.js` (37 checks: block layout, overrides, dropped slots, tool permissions and refusals, engine source contract), `tests/test_inventory.js` (39 checks, the PC kit).

**Playing it in an emulator:** `tests/test_bag_emu.js` drives a real ROM through the DeSmuME harness and checks the screenshots: START opens the bag (cursor on slot 1), A uses slot 1 so its count changes and the next row does not, DOWN moves the cursor to slot 2 without using anything, B closes it, and START reopens it with the cursor still on slot 2. The reading is in `tests/lib/bagcheck.js` (finds the gold border, the cursor row and each count cell by the geometry `main.c` draws), so it needs no OCR and no font. It prints `SKIP` and exits 0 when the ROM or the emulator is missing (exit 1 with `--require`), and `--replay <dir>` runs the same checks against saved screenshots. CI's `emulator` job plays the ROM built by `ds-engine-build` and uploads the six screenshots plus `bag-report.md`.
The emulator path itself was verified by hand on 2026-11-28 (py-desmume + Pillow in a venv, SDL dummy drivers):
it ran the ROM that exists and correctly failed at "START opens the bag" because that ROM predates the bag.
Install it with `python3 -m venv .venv && .venv/bin/pip install py-desmume pillow`; there is no `desmume`
package on PyPI.

- `caps_remix_level` (workspace): rearrange one platformer level from a seed and keep it only if the exact player simulation still reaches the goal (`NRCaps.remixLevel`).
