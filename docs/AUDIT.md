# Repository audit — Notareal Game Studio Developer Kit

Audited at `main`, 1,235 tracked files. Everything below was read from the repository or run on this
machine; nothing is inferred from commit messages.

---

## 1. Application architecture

The kit is **one offline studio page plus prebuilt engine ROMs**, not a compiler-driven IDE.

| Layer | Where | What it is |
| --- | --- | --- |
| Studio UI | `ds/editor/editor.html` + `editor.js` + 28 `editor_*.js` tab modules (3,005 lines) | Single-page app: tabs for World, Levels, Characters, Art, Music, Puzzle, Fighting, Graphics, Bottom screen, Timeline, Research Lab, Engines, Fix it, … |
| Kit core | `ds/kit/*.js` (10,570 lines, 56 modules) | Dual-target (browser global + node `require`) engine/data code: `nrkit` (DS data blocks + ROM patching), `nrworld`, `nrarcade`, `nrfight`, `nrpuzzle`, `nrsnes`, `nrgfx`, `nrlab`, `nrmusic`, `nr3d*`, `nrlife*`, `nrtools`, `nrai`, `nrknowledge`, … |
| Bundle step | `ds/editor/build_editor.py` | Concatenates kit + editor + library + base64 engine ROMs into `ds/dist/notareal_studio.html` (~2.3 MB, single file, no network) |
| Desktop shell | `ds/launcher/server.js`, `desktop/launcher.cjs`, `desktop/main.js`, `build_desktop.sh`, `build_exe.sh` | Serves the page on 127.0.0.1, adds folder scanning/saving and the AI endpoints; wraps it as `NotarealStudio.exe` (node single-executable) |
| Bundled AI | `ds/launcher/localai.js`, `.github/workflows/build-with-ai.yml` | Downloads/launches `llama-server` (llama.cpp, Windows CPU build) + a Qwen 2.5 GGUF on 127.0.0.1:18080; the workflow publishes a Windows zip with the model inside |
| Engines | `ds/engine/*`, `snes/*`, `mini/` | 17 engine directories with real Makefiles, sources, data and committed ROMs |
| Tests | `ds/tests/` (45 node suites, 40 Playwright/py e2e), `snes/tests/` | Unit + emulator + browser tests |
| CI | `.github/workflows/build-with-ai.yml` | Packages the Windows+AI release only; **no test workflow existed** |

### Export model (the single most important fact)

Every game = **prebuilt engine ROM + a data block patched into it**. `engine/side2d/nr_side2d.nds` carries
the `NRGDATA1` marker; the exporter writes the project's data at that marker and fixes the header CRCs
(`kit/nrkit.js`). Users therefore never need a compiler, and the AI has never had a build step to drive.
The audit confirmed the ROMs are genuine, header-valid NDS images (see `docs/DS_DEVELOPMENT.md`).

---

## 2. Existing feature inventory

| Area | Status | Evidence |
| --- | --- | --- |
| Studio tabs / editors | Working | 28 `editor_*.js` modules bundled by `build_editor.py` |
| DS ROM export (data-block patch) | Working | 11 committed `.nds` ROMs, `kit/nrkit.js`, `docs/ENGINES.md` |
| SNES export | Working | `snes/side2d`, `snes/kart`, `snes/basket` + `.sfc` artefacts |
| GB/GBC/NES/GBA/N64/PSX export | Working (prebuilt ROMs) | `mini/dist`, `ds/engine/w3soft` (`.z64`, `.exe`) |
| PC / Xbox package | Working | `kit/nrpc.js`, `timeline.html` generation |
| ROM research lab (scan your own ROMs) | Working | `kit/nrlab.js`, `nrdecomp.js`, `nrscan.js`, `library/` (120 games) |
| AI assistant (plan → tool → repair) | Working, optional | `kit/nrai.js`, `kit/nrtools.js` (28 studio tools), `editor/editor_aidock.js` |
| AI task state / permissions / checkpoints | **Added (this assignment)** | `kit/nrtasks.js` |
| On-disk project build | **Added (this assignment)** | `kit/nrplatform.js`, `platform/nds/template/`, `tools/devkit.js` |
| Emulator automation | Partial — batch only | `tools/dsrun.py` (DeSmuME), now behind `kit/nremu.js` |
| Engine manifests | **Added (this assignment)** | `kit/nrengines.js` (17 manifests, generated from disk) |
| Automated gameplay test + report | **Added (this assignment)** | `gameplay_test` tool in `kit/nrdevtools.js` |

---

## 3. Build and deployment instructions (as found)

| Target | Command | State |
| --- | --- | --- |
| Studio page | `python3 ds/editor/build_editor.py` | **Broken outside the author's machine**: hardcodes `/home/claude/notareal-kit` and `/home/claude/out/rom_catalog.sqlite` (the sqlite database is not in the repository) |
| Desktop program | `ds/launcher/build_desktop.sh` (and `build_exe.sh`) | Same hardcoded home paths |
| DS engines | `BLOCKSDS=/opt/blocksds/core make -C ds/engine/<engine>` | BlocksDS not installed here; ROMs are committed |
| SNES engines | PVSnesLib `make` in `snes/<engine>` | PVSnesLib not installed here |
| Mini engines (GB/NES/GBA/N64/PSX) | `mini/build_modes.sh` | Toolchains not installed here |
| Unit tests | `cd ds/tools && npm ci && node ../tests/test_<name>.js` | Works except 3 suites with absolute paths (below) |
| Emulator tests | `xvfb-run python3 ds/tests/*_rom_e2e.py` (needs DeSmuME + python bindings) | Not installed here |
| Windows+AI release | GitHub Actions → "Build the Windows program with the AI inside" | Existing workflow |

Three unit suites cannot run from a clean clone because they hardcode the author's paths:
`test_aidata.js` (`/home/claude/out/rom_catalog.sqlite`), `test_basket_snes_patch.js` and
`test_kart_snes_patch.js` (`/home/claude/notareal-kit/...`).

---

## 4. Dependency inventory

| Dependency | Needed for | Licence / note |
| --- | --- | --- |
| Node.js ≥ 16 (tested on 24.22) | studio bundle, kit modules, CLI, launcher | MIT |
| `pngjs` 7 (npm, lockfile in `ds/tools`) | PNG decode in tests and `asset_convert` | MIT |
| Python 3.8+ | launcher helpers, scans, test harnesses | PSF |
| `desmume` Python bindings + DeSmuME | headless emulator runs (`tools/dsrun.py`) | GPL-2.0 (DeSmuME); not installed here |
| Playwright + Chromium | browser e2e suites | Apache-2.0 |
| BlocksDS (`/opt/blocksds/core`) | rebuilding the 11 DS engine ROMs | zlib-style; not installed here |
| devkitARM + libnds + ndstool | **new** per-project DS build path | devkitPro packages (GPL/zlib mix); not installed here |
| PVSnesLib | SNES engines | MIT/zlib; not installed here |
| libdragon / PSn00bSDK | N64 / PSX engines (prebuilt here) | MIT / MIT-like |
| llama.cpp + Qwen 2.5 GGUF (1.5B/3B) | optional offline AI | MIT / Apache-2.0; downloaded by the user |
| GitHub Actions | Windows+AI release, new test workflow | GitHub |

Licence gaps found: `snes/*` and most `ds/engine/*` directories have **no licence file** (only
`ds/engine/arm7/COPYING` and `kit/vendor/PICO_LICENSE.txt` exist). The engine registry records this per
engine (`license.file: null` + note) rather than guessing.

---

## 5. Missing functionality

1. **Per-project compilation** — engines are prebuilt; no path from a project to a compiler (now added for DS).
2. **Portable build scripts** — `build_editor.py` / `build_desktop.sh` / 3 tests hardcode one machine's paths.
3. **Live emulator control** — no pause/resume/save-state/step; only a batch scripted run.
4. **Machine-readable engine metadata** — capabilities lived in prose (now added as manifests).
5. **Permission/safety layer for the AI** — no approval gates or checkpoints (now added).
6. **On-disk project format** — projects were browser JSON only (now a real folder for DS).
7. **CI for tests** — only the Windows release workflow existed.
8. **PSX/N64 studio exporters**, Windows/Xbox scanning, per-game-type studios — open items from
   `ds/STATUS_AND_REMAINING.md` (unchanged by this assignment).

---

## 6. Proposed migration plan (incremental, no rewrite)

| Step | Change | Risk | Verified by |
| --- | --- | --- | --- |
| 1 | Make `build_editor.py` / `build_desktop.sh` / the 3 suites use repo-relative paths; add the missing catalogue DB or generate it | Low | `python3 ds/editor/build_editor.py` in CI |
| 2 | Wire the new task manager into the AI dock (mode toggle, approve/reject, undo) | Medium — touches a working UI | new Playwright suite |
| 3 | Move file/emulator tools behind the desktop server (`/api/dev/*`) so the **app** can use them, not just the CLI | Medium | server tests |
| 4 | Add `melonds` (or DeSmuME lib) adapter for live control | Medium | adapter tests + real run |
| 5 | Route studio exports through `nrplatform` so a project folder is the source of truth, engine ROMs stay as fallback | Higher | ROM diff + e2e |
| 6 | Add richer engine manifests (`data_section`, `editor_tab`) and generate them into the bundle | Low | registry tests |

Nothing was deleted or moved in this stage: all new code is additive (`ds/kit/nr*.js`,
`ds/platform/nds/template/`, `ds/tools/devkit.js`, `ds/tests/test_*.js`, `docs/`, one CI workflow),
plus three small, backwards-compatible edits to `kit/nrtools.js`, `kit/nrtasks.js` and `build_editor.py`.
