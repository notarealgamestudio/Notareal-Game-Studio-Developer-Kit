# CONVENIENCE STORE 64

**Console: Nintendo 64** (plus a PlayStation build from the same C core). It is not a DS game — the `ds/` folder is
the program's root directory, named from the studio's DS-first days, not the console a game targets; the DS 3D engine
has no store mode (`kit/nrworld3d.js`).

The official name of the game is **CONVENIENCE STORE 64**. It runs on the same software-rendered 3D engine as the
other console worlds (`engine/w3soft`), in **store mode** (`source/w3store.h`, `source/w3storehud.h`), exported by the
kit as a normal `store3d` project for **Nintendo 64** or **PlayStation**, and built on a PC host for testing.

What exists today is **Mission 1: The Night Shift** as a real, playable, tested sequence on top of the shift
simulation, and the shift simulation itself as free play. The 12-mission campaign, the five city districts, combat,
stealth, police and radio in the master handoff are **not built yet**. The street's driveable cars are in
(`w3car.h`), but they still lack crash damage, traffic collisions and a PSX rebuild; this page is the honest status so
nobody mistakes the plan for the game.

## What is implemented

| Handoff item | State |
|---|---|
| Title screen reading CONVENIENCE STORE 64 | **Done** (story data only): awning, street, "MISSION 1: THE NIGHT SHIFT", PRESS START |
| Playable Austin: walk, run, third-person camera, collision, interaction prompts | **Done** (engine): up/down walk, left/right turn, hold R to run, Y toggles first/third person, A interacts with what you face, boxes and walls collide |
| Convenience store interior, shelves, products, counter, back room | **Done**: six products, six shelves, six crate piles, register counter, queue lanes, door and street |
| Stocking | **Done**: grab a box at a pile, carry it to the matching shelf, A to stock |
| Checkout: total, cash, correct change, queue | **Done**: A rings the head of the queue, up/down $1, left/right 5c (hold R for 25c), exact change raises reputation, over/short costs money or reputation |
| Cleaning | **Done**: spills appear, customers slip on them, hold A to mop |
| Thief detection and catching | **Done**: shoplifters pocket an item and run; B tackles (fists, bat, pepper spray, taser); a masked robber takes the till late in a shift |
| Mission 1 script: clock in, stock, mop, ring up, catch three thieves, the fourth thief, the street, the accident, Dr. Vane | **Done**: a 13-step story chain with objective HUD, a scripted fourth thief who cannot be stopped inside, a car that hits him in the road, two cutscene sequences and a completion state |
| Cinematic cutscenes | **Simplified**: letterboxed text scenes with page turns over the live 3D scene, not animated cameras |
| Save | **Not done** |

## Mission 1 flow

1. **Title** -> brief (three pages) -> walk into the store to clock in.
2. **Stock a shelf** (grab a box in the back room, stock the matching shelf).
3. **Mop the spill** in the aisle.
4. **Ring up a customer** at the counter (a customer is sent in when this objective starts).
5. **Catch three thieves** (the mission spawns them one at a time; the HUD counts them).
6. **The fourth thief** shops, then bolts. He shoves past a tackle: you have to follow him outside.
7. **The street**: a car comes down the road and hits him. The screen cuts to the accident scene.
8. **Dr. Vane's office**: she asks about the store, writes something down, and picks up the phone as Austin leaves.
9. **Mission complete**: $15 reward and reputation; the shift continues as free play.

## Controls (N64 / PlayStation pad, and the host build)

| Input | On foot | At the register |
|---|---|---|
| Up / Down | walk forward / back | add / subtract $1 |
| Left / Right | turn | add / subtract 5c |
| Hold R (N64) | run | 25c steps |
| A | interact: clock in, grab, stock, mop, ring up, talk, cutscene page | give the change |
| B | tackle / use the equipped weapon | back out |
| Select | swap weapon | |
| Y | first / third person | |

## Data

Exports carry the story flag in `pad2[2]` bit 3 (value `8`): set `mission: true` on the store cfg. Without the flag
the same world is exactly the old open shift sandbox, so existing exports and saves keep their behaviour.

- Kit: `kit/nr3d_store.js` (`mission: 0` default), `kit/nrworld3d.js` (`store()` sets the flag), preset
  **"CONVENIENCE STORE 64 - Mission 1: The Night Shift"** in `kit/nr3dpresets.js`.
- Engine: mission state enum, objective table, brief/cutscene pages and the accident all live in
  `source/w3store.h`; the title, brief, cutscene and objective drawing live in `source/w3storehud.h`.

## Build and test

**Host (what is tested here):** `gcc -O1 -o /tmp/w3host engine/w3soft/source/host.c -lm`, then
`python3 tests/w3soft_store_host.py` (13 checks, the open shift) and `python3 tests/w3soft_mission1_host.py`
(9 checks, the story chain and the sandbox regression).

**Nintendo 64 ROM (rebuilt, Mission 1 included).** The ROM at `engine/w3soft/nr_w3soft_n64.z64` (and the copy the
n64 build writes in `engine/w3soft/n64/`) now contains the story code; `strings` finds the mission text that the
old build did not have, and the header is the standard `80 37 12 40` N64 magic.

Toolchain used (Debian/Ubuntu x86_64, no root needed):

    mkdir -p build/n64 && cd build/n64
    curl -fL -o tc.deb https://github.com/DragonMinded/libdragon/releases/download/toolchain-continuous-prerelease/gcc-toolchain-mips64-x86_64.deb
    dpkg-deb -x tc.deb inst                       # MIPS GCC 16.2 mips64-elf in inst/opt/libdragon
    git clone --depth 1 --branch preview https://github.com/DragonMinded/libdragon.git
    export N64_INST=$PWD/inst/opt/libdragon
    export PATH=$N64_INST/bin:$PATH
    cd libdragon && ./build.sh                    # libdragon preview + n64tool/mksprite/mkdfs, ~4 min on 2 cores

Then, from the repo:

    export N64_INST=/path/to/inst/opt/libdragon
    cd ds/engine/w3soft/n64
    make                                          # finds the IPL3 kit in the repo's n64/ folder
    cp nr_w3soft_n64.z64 ../nr_w3soft_n64.z64     # the file the editor/export path embeds

The build is deterministic: a clean rebuild is byte-identical to the committed ROM. `NOTAREAL_KIT` still falls back
to the older external kit path if `n64/notareal.mk` is not present next to the repo.

**Not verified here:** there is no N64 emulator on this machine, so the ROM was checked by a clean build, a byte
comparison against a second rebuild, and the strings/header inspection, **not** by booting it. `tests/w3soft_rom_e2e.py`
(boots the store ROM in ParaLLEl N64 and PCSX) still has to be run where those cores exist. The editor bundle
(`dist/notareal_studio.html`) is generated by `editor/build_editor.py` from an external tree and embeds this ROM file
at build time, so it has to be regenerated there for the desktop app to carry the new ROM.

## Not built (from the master handoff)

- The five districts (Midtown, University Heights, Downtown, Industrial Row, Westside) and district streaming.
- Vehicles: DONE in the street block: Cruise-style cars you can enter, drive and exit (w3car.h; N64 emulator-tested for enter/accelerate/steer/brake/exit). Still missing: crash damage, traffic collision test, timed driving missions, PSX rebuild (old exe).
- Combat beyond the store's melee/spray/taser, enemy AI, police and wanted levels.
- Stealth: crouching, line-of-sight states, patrols, restricted areas.
- Pedestrians outside the store, radio stations, minimap districts, dialogue system.
- Missions 2-12, the two endings, mission progression saving, Controller Pak save.
- Character models: Austin and everyone else are the engine's block people, not imported models.

## Suggested next milestones

1. Rebuild the N64 ROM with this source so Mission 1 exists on hardware/emulator (needs libdragon).
2. Midtown street block: traffic crash testing and pedestrians (driveable cars exist) on the existing street data.
3. Mission 2 "Your Next Appointment": drive to Dr. Vane's office, a dialogue scene, a tail to shake.
4. Combat and police, then the stealth missions.
