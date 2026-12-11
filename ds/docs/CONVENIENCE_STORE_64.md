# CONVENIENCE STORE 64

> **Current build (engine/store64, N64):** the finished game is `engine/store64`, not the older w3soft store mode described
> further down. It is a complete 13-chapter campaign (31 story beats, three endings) in the explorable Lakewood, WA map:
> 80x64 cells, day/night clock, Mount Rainier and clouds, radar, pedestrians with ambient lines about the other games,
> driveable traffic, a wanted-star police chase with busted/wasted respawns, shop interiors (Quick Mart register, change-making
> and shoplifter tackling; Sharma Spice, mandir, clinic, PD, hospital, Dr. Vane, Towne Center, Fuel Stop, Holo Hits, Mom's and
> the estate), plus virtual interiors for Rhett's loft, the Atlanta hotel and the Set. Atlanta is abstracted into Lakewood
> stand-ins (the bus stop is SeaTac). Sources: `source/store_core.h` (world, sky, drawing), `source/store_game.h` (dialogue,
> people, cars, police, interiors, story engine, HUD), `source/store_story.h` (generated from `tools/gen_story.py`),
> `source/store_data.h` (world data), `n64/` (libdragon HAL). It uses the CPU software rasteriser because the old libdragon
> GL build drew garbled on the stock handheld core (Joy entry `cs64-gl-garbled-stock-core`).
> Controls: stick walk/steer, C-left/right camera, L run, A talk/enter/gas, B punch/tackle/brake, Z handbrake,
> R enter or leave a car, START pause (shows controls).
> Test: `gcc -O1 host.c -o sthost -lm` in `source/`, then `ST_BOT=1 ST_PICK=0 ./sthost 6000` completes every beat;
> build the ROM with `N64_INST=/opt/libdragon make -B` in `n64/`. Not verified on real hardware.


**Console: Nintendo 64** (plus a PlayStation build from the same C core). It is not a DS game — the `ds/` folder is
the program's root directory, named from the studio's DS-first days, not the console a game targets; the DS 3D engine
has no store mode (`kit/nrworld3d.js`).

The official name of the game is **CONVENIENCE STORE 64**. It runs on the same software-rendered 3D engine as the
other console worlds (`engine/w3soft`), in **store mode** (`source/w3store.h`, `source/w3storehud.h`), exported by the
kit as a normal `store3d` project for **Nintendo 64** or **PlayStation**, and built on a PC host for testing.

What exists today is **Mission 1: The Night Shift** as a real, playable, tested sequence on top of the shift
simulation, and the shift simulation itself as free play. The 12-mission campaign, the five city districts, combat,
stealth, police and radio in the master handoff are **not built yet**. The street's driveable cars are in
(`w3car.h`); crash damage, traffic collisions and crash effects landed on 2026-12-09 (see "Crashes" below), a PSX rebuild
is still missing. This page is the honest status so nobody mistakes the plan for the game.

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
- Vehicles: DONE in the street block: cars you can enter, drive and exit (w3car.h). Crash damage, car-against-car collisions, pedestrians knocked down by cars and the crash particles are DONE (2026-12-09, `source/st_fx.h`). Still missing: timed driving missions, a repair shop, PSX rebuild (old exe).
- Combat beyond the store's melee/spray/taser, enemy AI, police and wanted levels.
- Stealth: crouching, line-of-sight states, patrols, restricted areas.
- Pedestrians outside the store, radio stations, minimap districts, dialogue system.
- Missions 2-12, the two endings, mission progression saving, Controller Pak save.
- Character models: Austin and everyone else are the engine's block people, not imported models.

## Suggested next milestones

1. Rebuild the N64 ROM with this source so Mission 1 exists on hardware/emulator (needs libdragon).
2. Midtown street block: pedestrians and timed drives on the existing street data (crashes are in).
3. Mission 2 "Your Next Appointment": drive to Dr. Vane's office, a dialogue scene, a tail to shake.
4. Combat and police, then the stealth missions.

## Personalities (2026-12-09)

Every unnamed pedestrian now gets one of six personalities when they spawn. The personality picks their small talk and how
they take a punch. Named story characters are unchanged.

| Personality | Small talk | If you hit them |
|---|---|---|
| NERVE-RACKED GUY | apologetic, nervous | cowers and calls for their mother, never swings |
| HOTHEAD | short and confrontational | always fights back, walks you down and swings |
| STRANGE MAN | odd, dreamlike | fights half the time, otherwise mutters and cowers |
| SMARTASS | jokes and insults | usually cowers with a comeback, sometimes fights |
| KIND STRANGER | wholesome, warm | cowers and apologises, never swings |
| LOUDMOUTH | foul-mouthed, rude | fights most of the time |

- Lines live in `PERS[]` in `source/store_game.h` (5 talk lines, 3 hit lines, 3 fight lines, 2 cower lines each). Talk with
  A, or wait: a pedestrian close to you sometimes says a line on their own.
- A person who fights has 2 or 3 hits in them (hotheads and loudmouths take 3). Each punch removes one; after that they go
  down and get up angry. A fighter who is left alone for a few seconds, or who cannot get within 14 m, gives up.
- A cowering body trembles on the spot for about two seconds, says a line, then runs. Fighters swing about once a second
  for 3 to 5 damage and throw sparks; a crowd of them can waste you, as a crowd should.
- A pedestrian hit by a car also shouts a line from their personality's hit pool.

Test: `python3 tests/store64_npc_host.py` (10 checks: a hothead fights and hurts the player, a coward cowers and does not,
both use their own name and lines, and a kind stranger answers with their own voice when talked to).
The N64 ROM was rebuilt with this code (4,198,400 B) but not booted here.

## Crashes (2026-12-09)

The cars no longer pass through people or through each other.

- **Sprites**: `source/st_fx.h` builds five 16x16 indexed sprites at boot (spark, glass, smoke, dust, bodywork chunk) and
  draws them through the same sprite path as the people and cars, so they fog, tint and scale with the world. Each type
  has its own lit palette cache (3 colours x 16 shades), 48 entries instead of the 240 of `build_lut()`.
- **Pedestrians**: any car (yours or traffic) that reaches a body knocks it down. The body is thrown along the road,
  slides, throws sparks, glass, dust and smoke, then gets up. Hitting someone with your car still raises the wanted level.
- **Cars**: each car is two discs (front and rear bumper), so a long car cannot pass nose-first through another. A contact
  pushes both bodies apart, bounces the player's car, stops the traffic car, adds damage to both, makes both hop and throws
  a crash burst. A damaged car (over 20) trails smoke. Traffic cars also brake for the player's car instead of driving
  through it.
- **The player on foot**: a car that reaches you hurts you by its speed, throws you along the road and knocks you down for
  about a second (the sprite uses the lying frame); a slow nudge steps you out of the bumper instead. Crashes also shake
  the camera (`shake_t`, used by the camera in `st_scene.h`).

Test: `python3 tests/store64_crash_host.py` (PC host, 11 checks: knockdown, damage, particles, the car stopped by the body,
player slide, pedestrian down and thrown, particles, and an NPC car that cannot pass through the player's car).
Not verified: the N64 ROM was rebuilt (4,198,400 B) but not booted here; nobody has seen the particles on the handheld.

## Graphics engine v2 (painted textures, prerendered sprites, RDP present)

The flat-colour 160x120 box renderer was replaced by a textured, prerendered engine. Everything below is editable and regenerated from source.

**Files**
- `source/st_gfx.h` - renderer core: floor caster, textured wall columns, textured polygons (roofs), sprite drawing, sky ring cache, glow, lit-palette cache, present.
- `source/st_scene.h` - scene assembly: item list sorted far to near, buildings, houses, trees, props, people, cars, lamps, shadows, glow pass, beacon.
- `source/store_art.h` - generated art (about 4.7 MB of tables). Never edit by hand.
- `tools/gen_store_art.py` (about 50 s) - exporter. Art modules: `art_ground.py` (22 ground tiles: grass, sidewalk, roads with kerbs and lane paint, parking, water, sand, rail, dirt), `art_facade.py` (12 storefront designs with doors, windows, awnings, signs and night window masks), `art_houses.py`, `art_props.py` (fir/oak/maple, bush, lamp, bench, market stand, barrier, dumpster, fence), `art_people.py` + `art_cars.py` (SDF sphere-traced prerenders: 8-direction people with a walk cycle, 9-view cars with recolour regions), `art_sky.py` (clouds, tree lines, Mount Rainier), `sdfr.py` (the SDF renderer), `artlib.py` (helpers).
- Colour format everywhere is the N64 native RGBA5551 (`r<<11 | g<<6 | b<<1 | 1`). Use `HC/CR/CG/CB` (and `PM/PSPREAD/PGATHER` for packed maths) - never raw shifts.

**Pipeline per frame** (all numbers are the stock ParaLLEl core, `BM_SHOWFPS` overlay)
1. sky: copied from a 512-column ring, only new columns painted (1-3 ms)
2. floor: mode-7 caster, half resolution both ways, mip-mapped, bilinear near the feet with a packed lerp (about 31 ms, biggest cost)
3. items far to near: building walls, signs, houses, trees, props, people, cars (about 30 ms)
4. glow (lamps, headlights, sun) and the vignette on the CPU
5. present: `h_world_blit` - CPU: a 32K-entry lookup table expands RGBA5551 to the 32-bit display and the 256x192 world is stretched 4:5 (nearest); the HUD is drawn afterwards

**Tuning**: `VW`/`VH` in `st_gfx.h` (world resolution; 256x192 is the speed/sharpness compromise, 288x216 and 320x240 are sharper but slower), `FOG_START/END`, `FACE_MUL`, `CS` (cell size). Add or change a building design in `art_facade.py` DESIGNS and re-run `tools/gen_store_art.py`.

**Measured on the stock N64 core**: first build of this renderer ran at about 2 fps in play; now about 12 fps standing in front of the store (host PC: about 2000 fps). **Real hardware (RG DS Plus) is not measured.** Interiors still use the old blocky room renderer. Walking-with-traffic scenes were not re-timed.

**Problems hit and fixed (for Joy)**
- 3 fps because converting the world to the 32-bit display cost 57 ms on the CPU -> first an RDP blit (froze on the handheld, see `n64-no-rsp-on-handheld`), now a lookup-table expand with 4:5 stretch.
- The display buffer pointer is the uncached alias (0xA0...) -> see `n64-display-buffer-uncached`.
- Sky redrawn every frame (24 ms) -> ring cache, `n64-sky-ring-cache`; art stored column-major.
- Per-pixel lighting lookups -> lit-palette cache, `n64-lit-palette-cache`.
- My own `WW/WH` names collided with the old renderer's `WW/WH` (160x120) and silently rendered at 160x120; renamed to `VW/VH`.
- Profile samples taken during the chapter card were mistaken for gameplay; start sampling after about frame 700.
- RAM: whole-texture 16-bit tables were 3.2 MB; textures are 8-bit palettised (ELF now about 2.4 MB of 4 MB).
- Make did not rebuild after editing a header: `touch n64/hal_n64.c` first.


## Music (5 original songs, 24 instruments)
Everything is generated, nothing sampled: `tools/music_inst.py` synthesises 24 instruments with numpy (sitar, tanpura, six tabla bols, bansuri flute, rhodes, clean guitar, pad, sub bass, lofi and hard drums, hats, rim, chip square/triangle, palm-muted metal guitar, crash). `tools/gen_store_music.py` holds the songs as Python note lists (16th-note steps), allocates 12 voices, writes `n64/assets/mus_*.wav` (the Makefile converts them to wav64 with `audioconv64 --wav-mono --wav-compress 0`, looped ones with `--wav-loop true`) and `source/store_songs.h`, and renders previews to `/tmp/store_music/*.wav` with level readout.

| id | song | when | style |
|---|---|---|---|
| 0 | QUICK MART OVERTURE | title, ending | tanpura + sitar (Bhairavi-flavoured), soft lofi drums, chip arp |
| 1 | COUCH STATIC | outdoors by day, ordinary interiors | bedroom pop, 88 bpm, Am9 Fmaj7 Cmaj7 G6, rhodes, sub bass, flute lead |
| 2 | SHARMA SPICE | Sharma Spice and the mandir | raga Yaman, teental 16 beats with tabla theka, sitar, tihai |
| 3 | NIGHT SHIFT | night | 72 bpm lofi + sitar over Dm9 Bbmaj7 Gm9 A7sus4, faint tanpura |
| 4 | CHROME HOUNDS | any wanted level | 172 bpm lofi-chiptune heavy metal, palm-muted guitar, double kick, chip lead |

`mus_pick()` in `store_game.h` chooses the song every frame; the HAL switches at the next step boundary. To add a song: write a `song_xxx()` function in `gen_store_music.py`, add it to `SONG_DEFS`, add its id to the `enum` line in the generator, call `h_mus_song(id)` from `mus_pick`.

**Engine**: a software mixer on the CPU (12 voices, 22.05 kHz, 6 AI buffers topped up once per video frame, sequencer counts samples so tempo is frame-rate independent, about 4 ms per frame). Instruments are plain WAVs copied into the ROM filesystem. Verified in the emulator by sample count (emu_fe `audio N samples (M nonzero)`), and by logging song switches on the PC host (`ST_MUSLOG=1`, all five songs trigger). **Not verified by ear and not on real hardware.**

**No RSP/RDP (important)**: the first music build used libdragon's rdpq present and the RSP mixer. It ran in the kit emulator but froze on the user's RG DS Plus before the NOTAREAL logo. The ROM is now CPU-only (`nm` shows no rspq_init / rdpq_init / mixer_init). Measured in the emulator: about 9 fps with music. Entries: `n64-no-rsp-on-handheld`, `n64-cpu-software-mixer`.

## The crash before the menu (2026-12-11)

Owner: "I just checked so does convenience store 64" (it also crashes before the menu screen on the RG DS Plus).

Two causes, both from the same handheld-core fault (the ARM64 recompiler in the stock ParaLLEl N64 core crashes on
unaligned 64-bit loads and stores, and on `lwu`):

1. The shipped ROM was built on 2026-12-10 03:40, before libdragon was rebuilt with `n64/libdragon_compat.patch`
   (that patch adds `-mmemcpy`). Its libdragon joypad and EEPROM code therefore held LDL/LDR/SDL/SDR pairs, and
   `joypad_poll()` runs before the first menu frame.
2. `m_load()` in `n64/hal_n64.c` built each music path with `snprintf`, which runs at start-up. libdragon's printf
   comes from the toolchain's prebuilt newlib, which the kit's assembler wrapper never rewrites, and its argument
   fetch is `lwu`.

Fix: the path is built by hand (`memcpy` of `rom:/` and the file name, then `.wav`), and the ROM was rebuilt with the
patched libdragon. No game code calls printf now; the disassembly shows `snprintf` only in libdragon's exception dump,
RSP crash handler, assert and disassembler, which run only after a crash.

Result: `nr_store64.z64` 4,198,400 B, md5 `e5c13d10`. `n64/compat_scan.py` PASS. Booted here in the headless ParaLLEl
N64 core: NOTAREAL logo, then the title screen (CONVENIENCE STORE 64, THE SHOP NEVER ENDS, LAKEWOOD, CA).
NOT PLAYED ON THE HANDHELD.

Do not put `snprintf` back in the N64 front end. If a string needs formatting, write it by hand or use the kit's
`nr_fmt` (see `ds/engine/bmac64/source/bmac.c` `bm_fmt`).
