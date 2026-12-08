# NOTAREAL Game Studio Developer Kit

**Make a real game for a handheld, with no code, offline, on your own computer.** Pick a game type, change the world, the
characters, the rules and the music on screen, press Export, and you get a ROM that runs on a Nintendo DS (and N64, SNES,
GBA, GB, NES and PlayStation for the engines that support them). Joy, the built-in assistant, can do anything you can do in
the studio, so you can also just tell it what you want.

Made by Steve at NOTAREAL Game Studio. The games in the videos were all made with this kit, and you can open every one of
them in it and change it.

## Make your first game in 10 minutes

1. **Get the studio.** Windows: unzip `NotarealStudio_Desktop_Windows.zip` and start `NotarealStudio.exe` (it opens in its own
   window; no browser, no account, no internet). Any computer: open `ds/launcher/studio.html` in Chrome or Edge, or build it
   yourself (`cd ds && python3 editor/build_editor.py`).
2. Press **New**, type what you want (for example `a level maker like mario maker`) and pick a game type.
3. Pick the console (**Nintendo DS** is the best-supported) and press **Create my game**.
4. Change something you can see: place tiles, rename the hero, add a rule in **Logic** (blocks, no code).
5. Press **Check level**, then **Export**. The studio checks the ROM and saves it with a build record.
6. Press **Run + test it** to play it inside the studio, or copy the file to your handheld
   (`roms/NDS` for a DS game; use DraStic or melonDS).

The full click-by-click version, written for someone who has never opened the studio, is
[docs/BEGINNER_SCRIPT.md](docs/BEGINNER_SCRIPT.md). It is also run automatically by a test that clicks through the real page and boots the exported ROM.

## The games in the videos

Each is a working game with its own engine, and each engine opens in the studio with its own tools. What is and is not
finished is written down, not hidden: nothing here has been tested on a real handheld by anyone but the owner, and sound
has not been checked by ear by the automated tests. Plans for making them better are in
[docs/GAME_UPGRADE_PLAN.md](docs/GAME_UPGRADE_PLAN.md).

| Game | Console | What it is | Plan |
|---|---|---|---|
| Somari Maker | Nintendo DS | build your own platformer levels on the touch screen and play them on the top | [plan](ds/docs/plans/11_SOMARI_MAKER.md) |
| Tony Soprano Pro Skater - Glorified Crew | DS and N64 | a Tony Hawk style 3D skater with a story | [plan](ds/docs/plans/01_TONY_SOPRANO_PRO_SKATER.md) |
| Moonlight Holler DS | Nintendo DS | a 3D farm game with a touch-screen map and menus | [plan](ds/docs/plans/05_MOONLIGHT_HOLLER_DS.md) |
| Cosmos Keeper | Nintendo DS | an evolution game that starts as a single cell | [plan](ds/docs/plans/09_COSMOS_KEEPER.md) |
| Get Away Drivers | N64 | an arcade racer in the style of Cruis'n World | [plan](ds/docs/plans/02_GET_AWAY_DRIVERS.md) |
| Convenience Store 64 | N64 | a night-shift story in an open 3D town | [plan](ds/docs/plans/06_CONVENIENCE_STORE_64.md) |
| Bmac Goes to War | N64 | a first-person war game with its own story | [plan](ds/docs/plans/07_BMAC_GOES_TO_WAR.md) |
| Super Moonlight Holler | Game Boy | a farm game with guinea pigs and a windmill | [plan](ds/docs/MOONLIGHT_HOLLER_DS_PARITY.md) |
| ICW | Nintendo DS | an indie wrestling promotion that ties the games together (kept in its own repository) | [plan](ds/docs/plans/04_ICW_DS.md) |

## Want to help or build on it?

- You do not need to code. If you do, start with [AGENTS.md](AGENTS.md) and [docs/MASTER_PLAN.md](docs/MASTER_PLAN.md);
  open work is on [docs/TASKBOARD.md](docs/TASKBOARD.md); each game has a page with screenshots in [docs/games](docs/games/README.md).
- Found a problem? Every problem the kit has had is recorded with its fix (the **Fixes** tab); Joy reads the same list.
- Licences of everything bundled: [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).

---

# Reference (for people already using the studio)

Offline desktop program (Windows, Electron) for making ROM / PC / Xbox games from templates, scanned-game data and built-in testing. No internet needed, no account, nothing leaves your computer.

## What it does

- **Every game type on every console.** 43 game types x 10 consoles (DS, SNES, GBA, GB, GBC, NES, N64, PlayStation, PC, Xbox) = **430 game type + console pairs**, each opening as a real, editable game: text, sprites, textures, backgrounds and a title-to-credits timeline. Measured by `kit/nrmatrix.js`, checked by `tests/test_cover.js`.
- **24 engine starters** (`Engine kits` tab): each one opens as an editable game for its engine - platformer, RPG, kart, skate park, shoot-em-up, fighter, wrestling, puzzle, rhythm, shop sims, 3D worlds - with its own art, music, cutscenes, levels and design data. **They are not all equally finished.** The kit badge and the engine inventory say which are built ROMs, which are PC/HTML only, which are source only, and which still have gaps. See [ds/docs/ENGINE_INVENTORY.md](ds/docs/ENGINE_INVENTORY.md).
- **Everything is editable**: the sprite pixel editor, tile sheets, textures, backgrounds, the text/dialogue editor, per-engine designers (levels, skate park, kart track, shmup waves, fighting moves, puzzles), the timeline, the shared cast, and the touch pad for the DS bottom screen.
- **The assistant can do what you can do.** `kit/nrcapabilities.js` indexes 85 capabilities, and for each one it checks that the studio has a screen for it *and* the built-in assistant has a tool for it: 0 missing screens, 0 missing tools, 0 tools no person can reach (`tests/test_capabilities.js`).
- **A fix register** (`kit/nrfixes.js`, `Fixes` tab): every problem this program has had, with the symptom, the cause, the fix, the files and the test that proves it. The assistant reads the same register (`fix_list`, `fix_about`, `fix_record`) before inventing an explanation.
- **Console capability checks** (`nrverify`, `NRPlatform.ds.validate`) are the single source of truth for what each console can do; the plan refuses to claim a feature an engine does not read.

## Playing what you make

The studio has a built-in player (EmulatorJS cores, offline) so **Run + test it** plays the exported ROM in the studio window.
You can also open the file in an emulator installed on your PC (melonDS, DeSmuME, mGBA, Mesen, Mupen64Plus, RetroArch), or copy it
to a handheld. Details and the per-console list: [ds/docs/EMULATORS.md](ds/docs/EMULATORS.md). Run on the real device is what counts, and that is the owner's test, not an automated one.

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
