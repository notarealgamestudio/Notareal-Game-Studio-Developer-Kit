# Engine library and registry

`ds/kit/nrengines.js` builds a **manifest per engine from the real files on disk** — Makefile, sources, ROM
artefacts, licence files and tests. Nothing is hand-written except the capability notes, which are marked as
such.

```bash
node ds/tools/devkit.js engines                   # table of all 18 engines
node ds/tools/devkit.js engines --id ds/arcade
node ds/tools/devkit.js engines --search music
node ds/tools/devkit.js fork ds/arcade ../ArcadeFork
```

## Manifest shape

```json
{
  "engine_id": "ds/arcade",
  "name": "nr_arcade (arcade/minigames)",
  "version": "1.0.0",
  "platform": "nds",
  "engine_type": "arcade/minigames",
  "language": ["C"],
  "build_system": "BlocksDS",
  "build_env": "BLOCKSDS=/opt/blocksds/core",
  "rom": "ds/engine/arcade/nr_arcade.nds",
  "source_files": 4,
  "source_dir": "ds/engine/arcade",
  "arm7": "../../arm7/arm7_minimal.elf",
  "capabilities": ["minigames", "scene router (SCNS)", "music sequencer", "coloring", "maze"],
  "capability_source": "docs/ENGINES.md (declared, not machine-verified)",
  "ai_support": { "documentation": true, "editable_code": true, "editable_assets": true,
                  "automated_tests": true, "tests": ["ds/tests/arcade_rom_e2e.py"] },
  "license": { "file": "ds/engine/arm7/COPYING", "note": "see the file …" },
  "note": "ROM engines are DATA-DRIVEN: the studio patches a data block into this prebuilt ROM. Rebuilding it needs BlocksDS."
}
```

Fields come from real data:

| Field | Source |
| --- | --- |
| `build_system`, `build_env`, `arm7` | parsed from the engine `Makefile` |
| `language`, `source_files`, `rom` | filesystem walk (`.c/.cpp/.h/.s`, `.nds/.sfc/.gb/…`) |
| `ai_support.tests` | matching test filenames in `ds/tests`, `snes/tests`, `mini/tools` |
| `license` | `COPYING`/`LICENSE` in the engine directory, else reported as missing |

`NREngines.verify()` compares the registry with the disk and lists problems, including toolchains that are
not installed (e.g. `needs BlocksDS at /opt/blocksds/core to rebuild (not installed on this computer)`).

## The 18 engines registered

DS: `side2d`, `arcade`, `puzzle`, `fight`, `wrestling`, `skate3d`, `world3d`, `bracelet`, `godsim`, `sigil`,
`basketball`, `w3soft` (also N64/PSX), `gb_moonlight` (GBC).
N64: `wrestling64` (AKI-inspired match engine).
SNES: `side2d`, `kart`, `basket`.
Portable: `mini` (GB/GBC/NES/GBA/N64/PSX).

## Forking

`engine_fork` copies sources, headers, data, Makefile and licence into an empty destination, writes
`ENGINE.json` (the manifest plus `forked_from` / `forked_at`), and **skips build output and ROMs**
(`build/`, `*.o`, `*.elf`, `*.map`, `*.nds`, `*.sfc`, …). That makes a fork a clean starting point for the AI
instead of a copy of compiled binaries.

## Licensing

The kit ships engine code as part of the Developer Kit, but most engine directories carry **no licence file**
(only `ds/engine/arm7/COPYING` and `kit/vendor/PICO_LICENSE.txt` exist in the repository). The registry
records `license.file: null` with a note instead of guessing. Before redistributing a fork, decide and add a
licence to that engine directory.

Open-source engines you may want to adapt (devkitPro examples, open-source DS projects) each keep their own
licence and dependencies; record them in the fork's `ENGINE.json` when you bring one in.

## Next steps

1. Add `data_section` (e.g. `NRGDATA1`, `ARCF`, `SCNS`) and the studio tab to each manifest, parsed from
   `kit/nrkit.js` and `kit/nrtemplates.js`.
2. Generate manifests into the studio bundle so the app can offer engine choice from the registry.
3. Move the capability notes from `docs/ENGINES.md` into per-engine `manifest.json` files with a
   `verified: true/false` flag once each engine has a test.
