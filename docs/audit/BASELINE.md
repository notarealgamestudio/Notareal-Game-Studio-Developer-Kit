# Baseline report (WP-0.1)

Written 2026-12-08. Nothing below was silently fixed except item 2 (rebuilding a stale generated page, which is what the test itself asks for).

## Environment
- Repo: github.com/notarealgamestudio/Notareal-Game-Studio-Developer-Kit, branch `main`, commit `8d54694` at the start of the run
- OS: Linux 6.18 (cloud sandbox), no display (`SDL_VIDEODRIVER=dummy`, `SDL_AUDIODRIVER=dummy`)
- Node v22.23.4, Python 3.13, CMake 3.28.3
- cc65 2.18 (NES), GBDK (GB/GBC, `GBDK=/tmp/gbdk`), arm-none-eabi-gcc 13.2.1 (GBA), libdragon (`N64_INST=/opt/libdragon`), BlocksDS under `/opt/blocksds`, PVSnesLib under `/home/claude/tc/snes/pvsneslib`
- Emulators used by tests: PyBoy (GB/GBC), nes_py (NES), mGBA via `mini/tools/gbarun` (GBA), snes9x libretro (SNES), ParaLLEl core runner (N64), DeSmuME python (DS). **None is the owner's RG DS Plus; every result is emulator-only. No audio was heard.**

## How to run
`tools/run_all_tests.sh [outdir]` runs every `ds/tests/test_*.js` (176 files, about 3 minutes) and prints a summary; logs per test go to the outdir (default `/tmp/nr_tests`). Exit code is non-zero if any test fails.
Python end-to-end suites are separate: `ds/tests/mini_e2e.py` (mini engines, 16 checks, passing), `snes/tests/test_basket_snes.py`, `snes/tests/test_kart_snes.py`.

## Result: node tests 171 pass, 5 fail

| Test | Failure (verbatim) | Reading |
|---|---|---|
| `test_arcade.js` | `FAIL military zombies: a simple bot clears the rounds` (new engines 7 pass 1 fail) | Real gameplay-balance failure in the arcade engine bot; not looked at yet. |
| `test_build_stamp.js` | `dist/notareal_studio.html was built from these sources: NR_SRC_HASH cf802223a71371b5 vs b03fa3400778cbd7. Rebuild with python3 editor/build_editor.py ...` | Generated page was stale after this session's kit edits. Rebuilt with `build_editor.py` and copied to `ds/launcher/studio.html`; the test then reports 8 passed, 0 failed (it skips the `launcher.cjs` check because `ds/launcher/desktop/` is excluded from this sparse checkout, so the desktop launcher bundle was **not** rebuilt here). |
| `test_builder.js` | `FAIL 46 templates` (166 passed, 1 failed) | Template count assertion; the number of templates changed. Not yet investigated. |
| `test_monpc.js` | `FAIL search finds a monster by name or level: by name expected 1, got 0` | Monster search by name returns nothing; not yet investigated. |
| `test_web.js` | `Error: Cannot find module '../launcher/desktop/webbrowser.js'` | The module lives in `ds/launcher/desktop/`, which this sparse checkout excludes. A checkout problem, not a code bug; passes only in a full checkout. |

## Build commands used (mini engines)
- GB/GBC: `GBDK=/tmp/gbdk NRMODE=0 OUT=nr_mini_gb.gb bash mini/gb/build.sh`
- NES: `NRMODE=0 OUT=nr_mini_nes.nes bash mini/nes/build.sh`
- GBA: `rm -f gba/game.o; NRMODE=0 bash mini/gba/build.sh` (**note**: this overwrites the tracked `mini/gba/nr_mini_gba.gba`, `.elf` and `game.o`; restore with git after building other modes)
- N64: `N64_INST=/opt/libdragon`, `cd mini/n64 && NRMODE=0 make`
- PSX: `cd mini/psx && NRMODE=0 cmake --build build`
- Studio page: `python3 ds/editor/build_editor.py` then copy `ds/dist/notareal_studio.html` to `ds/launcher/studio.html`
- Mini ROM from a project: `node ds/tools/mini-cli.js project.json gb|gbc|nes|gba|n64|psx out [template]`

## Open items from this baseline
1. Investigate and fix `test_arcade` (military zombies bot), `test_builder` (46 templates), `test_monpc` (monster search). Each fix needs a Joy `F()` entry.
2. Rebuild `ds/launcher/desktop/launcher.cjs` in a full checkout (the stamp test shows it as skipped here).
3. Decide whether the sparse checkout should include `ds/launcher/desktop/` for CI so `test_web` can run.

## Follow-up (same day): the three real failures fixed
- `test_monpc`: the test searched for a monster name from before the cryptid rename; it now searches for the first monster's current name.
- `test_builder`: template count is 47 (a template was added); assertion updated.
- `test_arcade`: a real engine bug. Zombies that wobble against a wall never counted as stuck, so a round could never end. `kit/nrarcade.js` now respawns a zombie that moved under 0.6 tiles in 120 frames while the player is over 1.5 tiles away. Joy note `zombie-wall-wobble-stuck`.
- After these, `test_arcade`, `test_builder`, `test_monpc` pass. `test_web` still needs `ds/launcher/desktop/` (checkout problem).

## Known portability problem
About 20 Python end-to-end tests in `ds/tests/` hard-code `/home/claude/notareal-kit/...` (an old separate checkout) instead of finding the repo from `__file__`. `e2e.py` is fixed (editor smoke test). The others still read the stale copy when run, so their results do not describe this repo until they are repointed the same way (`ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..'))`).

## Editor smoke test (`ds/tests/e2e.py`, Playwright, after repointing the path)
Two checks fail with and without the WP-1.1 change (verified by rebuilding the previous `editor.js`): `level painter places a thing` and `right-click removes a thing`. Not yet investigated; likely the canvas click coordinates in a headless browser or a changed object palette.
