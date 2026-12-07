# Engine inventory — what is built, what is source, what is only an editor

Checked 2026-12-07 against the engine files, the packers (`kit/nrdsgames.js`, `kit/nrtemplates.js`), the embedded ROMs,
the exporters and the test suite. `tests/test_docs.js` fails when a row here contradicts the code: the DS-engine table
below is generated from the packers, every status must be the one `kit/nrenginekit.js` reports, and no game type whose
DS ROM exists may be described as refused or without an exporter.
This is the list the **Engine kits** and **Engines** tabs now show. A starter is not the same thing as a
finished engine: the status below is the honest boundary.

Statuses used by the UI:

| Status | Meaning |
|---|---|
| **Built ROM** | A real `.nds` / `.sfc` / `.gb` / `.nes` / `.gba` / `.z64` / `.exe` is embedded and an exporter writes game data into it. |
| **PC / HTML** | A browser/desktop game page. No console ROM. |
| **ROM, no starter** | The ROM is embedded, but there is no Engine-kits starter for it. |
| **Source only** | C/data sources exist, but this checkout has no built ROM. |
| **Host test only** | The logic exists as a C host test/harness. There is no ROM, starter or studio player. |
| **Studio / PC only** | A canvas engine that runs in the studio / PC page, with no console port. |
| **Editor + ROM** | An editor tab and a console ROM exist, but there is no in-studio player. |
| **Partial ROM** | The ROM implements only part of what the editor exposes. |

“Checked” means the evidence available in the repository, not a claim that every path was re-run in this
session. Hardware checks are called out separately.

## The 24 Engine-kits starters

### Built ROM starters

| Starter | Console | Studio player | Export | Checked | Still missing |
|---|---|---|---|---|---|
| `ds_side2d` — Side-scroller | DS | 2D canvas | `.nds` | node + DeSmuME | Nothing known in this engine. |
| `snes_side2d` — Side-scroller | SNES | 2D canvas | `.sfc` | Snes9x + ROM checksum tests | Nothing known in this engine. |
| `snes_kart` — Kart racer | SNES | 2D preview | `.sfc` | Snes9x + patch tests | Prebuilt circuit layout is fixed; only grass colour, laps, class, rivals and title export. |
| `snes_basket` — Street basketball | SNES | 2D preview | `.sfc` | Snes9x + patch tests | Player names/ratings are compiled in; only team colours, court and title export. |
| `ds_puzzle` — Puzzle | DS | Puzzle tab | `.nds` | node + DeSmuME | No known engine gap. |
| `ds_fight` — Fighter | DS | Fight tab | `.nds` | node + DeSmuME | 1 player vs CPU; no 2-player DS mode. |
| `ds_wrestling` — Wrestling | DS | Wrestling tab | `.nds` | node + DeSmuME | Move set is fixed; roster and looks are editable. |
| `n64_wrestling64` — Wrestling 64 | N64 | Wrestling tab | `.z64` | host tests + N64 emulator | No real-hardware run in this checkout. |
| `ds_arcade` — Arcade | DS | Arcade / Minigames | `.nds` | node + DeSmuME | DS supports 13 router modes plus combat's single-game section; the 32-mode PC list is not all on DS. Per-mode editors differ. |
| `ds_skate3d` — Trick sports | DS | Skate park builder | `.nds` | node + DeSmuME | Three base parks; a custom park exports, but goals still come from the base park. |
| `ds_sigil` — Music workstation | DS | Sigil tab | `.nds` | node + emulator counters | FAT save path not verified on hardware. |
| `ds_godsim` — God sim | DS | Cosmos tab | `.nds` | node (no hardware run) | DS ROM is the 12-stage tap game; `cell.c` exists but the ROM was not rebuilt here. |
| `ds_bracelet` — Bead-shop sim | DS | Bracelets tab | `.nds` | node + data checks | No save file and no 3D town on DS. |
| `ds_world3d` — 3D world | DS | 3D world preview | `.nds` | earlier DeSmuME runs | Box geometry only; no store, dialogue or music; store/frontier are N64/PSX. |
| `n64_world3d` — 3D world | N64 | 3D world preview | `.z64` | host + N64 emulator | Flat-shaded software renderer; reduced store/frontier scope; no hardware run here. |
| `psx_world3d` — 3D world | PSX | 3D world preview | `.bin` + `.cue` | host + PCSX | Software-rendered PS-EXE, saved by the studio as a `.bin` + `.cue` disc image (open the `.cue` in an emulator); reduced store/frontier scope; slow on hardware. |
| `gb_moonlight` — Moonlight Holler | GBC | Moonlight Holler tab | `.gbc` | PyBoy + host data checks | Farm map tiles/collision, dialogue, signs, tiles, palettes and item names/values are editable; other area maps are fixed. |
| `mini_gb` — Mini engine | GB | 2D canvas | `.gb` | PyBoy | Base ROM is the platformer; race/RPG are separate GB builds. |
| `mini_gbc` — Mini engine | GBC | 2D canvas | `.gbc` | mGBA | Uses the same GB engine with the GBC flag/palette; no separate GBC-only build. |
| `mini_nes` — Mini engine | NES | 2D canvas | `.nes` | Mesen (audio not measured) | Base ROM is the platformer; race/RPG are separate NES builds. |
| `mini_gba` — Mini engine | GBA | 2D canvas | `.gba` | mGBA (audio channels only) | Only the platformer ROM is built; no GBA race/RPG builds. |
| `mini_n64` — Mini engine | N64 | 2D canvas | `.z64` | N64 emulator (audio not measured) | Only the platformer ROM; no race/RPG; no hardware run. |
| `mini_psx` — Mini engine | PSX | 2D canvas | `.bin` + `.cue` | PCSX (audio not measured) | Only the platformer ROM; no race/RPG; the studio wraps the PS-EXE in a `.bin` + `.cue` disc image. |

### PC / HTML starter

| Starter | Console | Studio player | Export | Checked | Still missing |
|---|---|---|---|---|---|
| `pc` — PC / Xbox package | PC | browser / desktop | `.html` | Chromium + host tests | It is an HTML game page, not a native Xbox GDK build. |

## Engines and games outside the 24 starters

These are the rows the kit list used to hide. They are now shown under **Engine kits → Engines not in the kit list** and in the **Engines** tab.

| Engine / game | Status | What exists | What is missing |
|---|---|---|---|
| `psx_wrestling64` | **ROM, no starter** | PlayStation wrestling `.exe` is embedded and its exporter exists. | No PlayStation wrestling starter in Engine kits. |
| `ds_basketball` | **Built ROM, no starter** | `engine/basketball/nr_basketball.nds` is built from the engine's own `source/main.c` (2-on-2 street game: charge shots, dunks, steals, blocks, shot clock, overtime, first to 11) and its header validates. The DS game settings tab packs its `BKST` section, and the basketball template opens that tab on DS. | No Engine-kits starter. The court, positions, move set and 2-on-2 format are fixed. Headless DeSmuME run recorded 2026-12-03 (the game draws), not repeated in this checkout. |
| `ds_kart` — Kart combat | **Built ROM, no starter** | `engine/kart/nr_kart.nds` is built from `engine/kart/source/main.c` (Wreck Road: a lap circuit where everyone is armed — guns, homing missiles, mines, pickups; the rules are `shared/kartcombat.h`, the same ones `host_test.c` drives). The DS game settings tab packs its `KRTC` section, and the vehicle_combat template opens that tab on DS. | No Engine-kits starter. The road layout, the weapon types and the rival AI are fixed. Headless DeSmuME run recorded 2026-12-03 (it also fixed a black screen), not repeated in this checkout. |
| `ds_baseball` — Baseball | **Built ROM, no starter** | `engine/baseball/nr_baseball.nds` is built from `engine/baseball/source/main.c` (Sandlot Sluggers: pitch meter, timing swing, base runners, 3 innings). The DS game settings tab packs its `BLLG` section, and the baseball template opens that tab on DS. | No Engine-kits starter. The field, the positions and the three-pitch rules are fixed. Headless DeSmuME run recorded 2026-12-03, not repeated in this checkout. |
| `ds_jobsim` — Job sim | **Built ROM, no starter** | `engine/jobsim/nr_jobsim.nds` is built from `engine/jobsim/source/main.c` (Odd Jobs: four jobs, rent every three days, energy, ten days). The DS game settings tab packs its `JOBS` section, and the job_sim template opens that tab on DS. | No Engine-kits starter. The four job mini-games and the town are fixed. Headless DeSmuME run recorded 2026-12-03, not repeated in this checkout. |
| `ds_rail` — Rail shooter | **Built ROM, no starter** | `engine/railshooter/nr_rail.nds` is built from `engine/railshooter/source/main.c` (Corridor Patrol: three waves and a boss, stylus aim, reload). The DS game settings tab packs its `RAIL` section, and the rail_shooter template opens that tab on DS. | No Engine-kits starter. The corridor layout and the enemy types are fixed. Headless DeSmuME run recorded 2026-12-03, not repeated in this checkout. |
| `ds_side3d` — Side-scroller 3D | **Built ROM, no starter** | `engine/side3d/nr_side3d.nds` is built from `engine/side3d/source/main.c` (Block Avenue: a perspective lane of platforms, three levels, key gates, stomps). The DS game settings tab packs its `SDE3` section, and the sidescroller_3d template opens that tab on DS. | No Engine-kits starter. The level layouts and obstacles are fixed. Headless DeSmuME run recorded 2026-12-03, not repeated in this checkout. |
| Frontier shooter (`frontier3d`) | **Editor + ROM** | Frontier tab edits the world; N64/PSX `w3soft` can export it. | No `A.MODES.frontier3d`, so no studio or PC player. |
| Cosmos Stage I — Cell (`cell`) | **Built ROM inside the god sim** | Cell pool and workshop in the Cosmos tab; `engine/godsim/source/cell.c` is linked into the rebuilt `engine/godsim/nr_godsim.nds`. | No separate Cell starter or exporter; the studio still has no Cell template. Not booted in an emulator here. |
| Cuddle & Color (`coloring`) | **Partial ROM** | PC canvas player has tools, stickers, backdrops, frames and notebook; DS `COLR` exists. | DS ROM is fill-only. The DS does not get brush, stamps, backdrops, frames or the notebook. |
| Friendship Bracelets 3D town (`life3d`) | **Built DS ROM, no starter** | `engine/life3d/nr_life3d.nds` is a standalone DS 3D town (Tiny Town: five buildings, walk/touch movement, shop, bakery job, room decoration, 7 days); the PC canvas town still runs through the Bracelets workflow. The DS game settings tab packs its `L3DT` section (town name, days, pay, rent, item prices, colours), but no studio game type opens that tab yet. | No Engine-kits starter and no N64/PSX 3D-town port. The buildings, the walkable layout and the jobs are fixed. Not booted in this checkout. |
| Arcade room / air hockey / claw (`arcade_room`) | **Studio / PC only** | Canvas modes in `nrroom.js`. | No console port. |

## The DS engines the DS game settings tab exports

`node ds/tools/gen_ds_engines.js` prints this table from `kit/nrdsgames.js` (the section, its size and the studio game
`kind` each engine reads) and the ROM map in `editor/build_editor.py`; `--write` rewrites it here, and
`tests/test_docs.js` fails when the two disagree. The same `kind` is what `kit/nrfit.js` reads for the DS column of the
fit matrix, so an engine cannot be packed here while the studio calls its game type unexportable.

<!-- BEGIN ds-engines (generated: node ds/tools/gen_ds_engines.js) -->
| DS game | ROM the studio patches | Studio game (`kind`) | Template that opens it on DS | Section | Editable fields | Section bytes |
|---|---|---|---|---|---|---|
| Wreck Road (kart combat) | `engine/kart/nr_kart.nds` (163 KB) | `combat` | `vehicle_combat` | `KRTC` | 16 | 41 |
| Sandlot Sluggers (baseball) | `engine/baseball/nr_baseball.nds` (132 KB) | `baseball` | `baseball` | `BLLG` | 10 | 48 |
| Street Hoops (basketball) | `engine/basketball/nr_basketball.nds` (133 KB) | `basketball` | `basketball` | `BKST` | 10 | 60 |
| Odd Jobs (job sim) | `engine/jobsim/nr_jobsim.nds` (167 KB) | `store3d` | `job_sim` | `JOBS` | 18 | 72 |
| Corridor Patrol (rail shooter) | `engine/railshooter/nr_rail.nds` (133 KB) | `rail` | `rail_shooter` | `RAIL` | 13 | 40 |
| Block Avenue (3D side-scroller) | `engine/side3d/nr_side3d.nds` (133 KB) | `side3d` | `sidescroller_3d` | `SDE3` | 10 | 37 |
| Tiny Town (3D life sim) | `engine/life3d/nr_life3d.nds` (133 KB) | `life3d` | — | `L3DT` | 16 | 44 |
<!-- END ds-engines -->

## The shared PC canvas mode list (32 modes)

These all run through `NRArcade` in the studio/PC page. Their console support is not uniform:

`shmup`, `breakout`, `race`, `fps`, `brawler`, `falling`, `money`, `maze`, `memory`, `sim`, `paint`, `military`,
`craft`, `hoops`, `combat`, `rail`, `godsim`, `baseball`, `basketball`, `skate`, `coloring`, `room`, `airhockey`,
`claw`, `life3d`, `alife`, `gradius`, `sandbox3d`, `side3d`, `warfare3d`, `store3d`, `rpg3d`.

What is actually on a console:

- **DS standalone engines (built, exported by the DS game settings tab):** basketball, kart combat, baseball, job sim, rail shooter, side-scroller 3D and the 3D town — one ROM each, one section each, and the template that opens it on DS (see the table above).
- **DS arcade ROM:** 13 router modes (`shmup`, `breakout`, `race`, `fps`, `brawler`, `falling`, `memory`, `maze`, `sim`, `paint`, `hoops`, `music`, `coloring`) plus `combat`'s own single-game section. It does not carry every PC mode; god sim and bracelets are separate DS engines.
- **DS 3D world:** `sandbox3d`, `warfare3d`, `rpg3d` (reduced, box geometry). No store or frontier.
- **DS skate:** `skate` only.
- **N64 / PSX `w3soft`:** `sandbox3d`, `warfare3d`, `rpg3d`, `store3d`, `frontier3d`, `combat` — software-rendered, reduced store/frontier scope.
- **SNES:** side-scroller, kart, basketball only.
- **GB / GBC / NES / GBA / N64 / PSX mini:** 2D platformer (separate race/RPG builds only where the ROM exists: GB and NES).
- **PC / Xbox:** all 32 canvas modes plus the editor-only Frontier world. Xbox means the same HTML page.

Excluded from the table: `engine/arm7` (shared ARM7 support code) and `engine/_autotest` (a `nr_side2d.nds` test harness, not a game engine).

## “Host test only” and other limits

- `engine/w3soft` (N64 / PSX) has ROMs, but the store/frontier paths are host-tested and emulator-tested; this checkout has no real-hardware run.
- `engine/wrestling64` has N64 and PSX ROMs; the N64 path is host-tested and emulator-tested, not hardware-tested here.
- `nrcell` is the clearest **editor/PC-only** engine: its DS C source is present but no Cell ROM was rebuilt.
- `frontier3d` is the clearest **editor + ROM only** game: the Frontier tab edits it, but the studio has no player for it.
- `engine/basketball` now has the **built ROM**: it was the clearest source-only engine until its missing entry point was written and the toolchain built it (`nr_basketball.nds`).
- `engine/kart` has a **built ROM** (`nr_kart.nds`, Wreck Road) on the shared `kartcombat.h` rules; `host_test.c` still drives those same rules on the host. It has no Engine-kits starter; the vehicle_combat template exports it on DS from the DS game settings tab.
- The DS engines written for this kit (basketball, kart combat, baseball, job sim, rail shooter, side-scroller 3D and the 3D town) were built with the local BlocksDS toolchain. `kit/nrenginekit.js` records a headless DeSmuME run on 2026-12-03 for each of them (the game draws); this checkout has no emulator installed, so that run was not repeated here, and none of them has been on hardware.

## Changes made with this audit

- The studio bundle now reads the mini-console ROMs from their real build folders (`mini/gb`, `mini/nes`, `mini/gba`, `mini/n64`, `mini/psx`). The old `mini/dist` path did not exist, so exports could embed an empty engine.
- Engine kits and Engines now show the status and gap text above instead of “every engine is covered”.
- The README and the kit header no longer claim every starter is a complete game.
