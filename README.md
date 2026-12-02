# Notareal Game Studio Developer Kit

Offline desktop program (Windows, Electron) for making ROM / PC / Xbox games from templates, scanned-game data and built-in testing. No internet needed, no account, nothing leaves your computer.

## What it does

- **Every game type on every console.** 43 game types x 10 consoles (DS, SNES, GBA, GB, GBC, NES, N64, PlayStation, PC, Xbox) = **430 game type + console pairs**, each opening as a real, editable game: text, sprites, textures, backgrounds and a title-to-credits timeline. Measured by `kit/nrmatrix.js`, checked by `tests/test_cover.js`.
- **24 engine starters** (`Engine kits` tab): each one opens as an editable game for its engine - platformer, RPG, kart, skate park, shoot-em-up, fighter, wrestling, puzzle, rhythm, shop sims, 3D worlds - with its own art, music, cutscenes, levels and design data. **They are not all equally finished.** The kit badge and the engine inventory say which are built ROMs, which are PC/HTML only, which are source only, and which still have gaps. See [ds/docs/ENGINE_INVENTORY.md](ds/docs/ENGINE_INVENTORY.md).
- **Everything is editable**: the sprite pixel editor, tile sheets, textures, backgrounds, the text/dialogue editor, per-engine designers (levels, skate park, kart track, shmup waves, fighting moves, puzzles), the timeline, the shared cast, and the touch pad for the DS bottom screen.
- **The assistant can do what you can do.** `kit/nrcapabilities.js` indexes 85 capabilities, and for each one it checks that the studio has a screen for it *and* the built-in assistant has a tool for it: 0 missing screens, 0 missing tools, 0 tools no person can reach (`tests/test_capabilities.js`).
- **A fix register** (`kit/nrfixes.js`, `Fixes` tab): every problem this program has had, with the symptom, the cause, the fix, the files and the test that proves it. The assistant reads the same register (`fix_list`, `fix_about`, `fix_record`) before inventing an explanation.
- **Console capability checks** (`nrverify`, `NRPlatform.ds.validate`) are the single source of truth for what each console can do; the plan refuses to claim a feature an engine does not read.

## Playing what you make

The studio does not contain an emulator. **Export** builds the ROM, and the build window has **▶ Play in an emulator**: the
desktop program writes the file and starts an emulator installed on your PC (Snes9x, mGBA, DeSmuME/melonDS, Mesen,
Mupen64Plus, DuckStation, RetroArch), telling you exactly what to install when there is none. The 2D platformer and the
Sigil sequencer also play on the studio canvas. Details and the per-console list: [ds/docs/EMULATORS.md](ds/docs/EMULATORS.md).

## The game shell: title, menu, story, ending

Every game type on every console starts with a shell: a title and tagline, a start menu (Start / Story / How to play /
Credits), a short story (who you are, what you are doing), an ending and credits. It is written for all 430 pairs and is
edited in **Story → Game shell**, or by the assistant with `game_shell` / `game_shell_set`. The story's character is the one
from the Characters tab, so renaming them changes the dialogue. On the DS arcade engine the title, story and credits are
drawn by the ROM's scene router; on the 2D engines the story plays as cutscenes before the first level and after the last.

## Where each engine's art is edited

Open the engine starter in the **Engine kits** tab: its panel has the engine's own text, sprites (with a pixel editor), textures, backgrounds, timeline and prerendered screenshots, for all 24 starters. The Characters, Story, Timeline and Graphics tabs are shared by every game type. The **Engines** tab lists only the ROMs actually embedded in the program, with the same status labels.

## Run

Unzip `NotarealStudio_Desktop_Windows.zip` (release, split into `.part0/.part1/.part2` - concatenate or use 7-Zip) and start `NotarealStudio.exe`.

Developers: `cd ds && python3 editor/build_editor.py` builds `dist/notareal_studio.html`; `ds/launcher/build_desktop.sh` builds the Windows package.

## Start here

1. **Game > Templates**, or **Game > Make me a game** (type what you want).
2. **Engines** tab: open an engine starter, edit its plan, text, sprites and art.
3. **Research Lab**: scan your own ROMs to teach the studio (numbers only stay on your computer).
4. **Export** from the top bar: DS ROM, SNES / GBA / GB / NES ROM, N64, PlayStation, PC / Xbox package.

## Test it

Run from `ds/tools` so `pngjs` resolves:

```
node ../tests/test_cover.js        # 43 x 10 pairs are editable games
node ../tests/test_capabilities.js # every capability has a screen and an assistant tool
node ../tests/test_plan.js         # shared plan items; engine-specific gaps are listed separately
node ../tests/test_ds_tpad.js      # the DS bottom screen is in the ROM data
node ../tests/test_fixes.js        # the fix register reaches the assistant and the UI
node ../tests/test_enginekit.js    # engine kit text / sprites / textures / backgrounds / prerender
node ../tests/test_kit.js          # project data -> data block -> patched ROM
node ../tests/test_tools.js        # the assistant tool registry
```

CI runs the same suites plus the DS build, DeSmuME and Windows package jobs (`.github/workflows/devkit.yml`).

See `ds/docs/STATUS_AND_REMAINING.md` for release-by-release notes and the honest list of what is not verified. Please report bugs as GitHub issues.
