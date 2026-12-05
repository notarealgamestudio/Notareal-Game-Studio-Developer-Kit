# RICHMOND 64: the game, the editor tab, the data block and every fix

A standalone N64 game that fuses the two engines this kit already had: **Get Away Drivers'** car handling and
**Bmac Goes to War's** gunplay, in a 1 km x 1 km low-poly Richmond, Kentucky.

Six runs, one car, a street grid from Main Street out to the Bybee Pottery works and back, crews who shoot at you
every time you stop, and a police force that starts caring the moment you speed or leave a body in the road. Pick the
crew up on a corner, get them across town before the clock runs out, use the car when the run is long and the gun
when it is not, and in a **shakedown** run lose the heat instead of reaching a corner.

**Everything in it is editable on screen** (editor tab 🚗 Richmond 64): the city's districts, all street names, the
car, every gun, every crew type, every run (and its type), the patrol paint, the whole palette, forty-four
handling/health/police/scoring numbers and all of the story text. The tab exports a patched `.z64`; no compiler and
no code.

## 1. What is in the repo

| Path | Purpose |
| --- | --- |
| `engine/richmond64/n64/nr_richmond64.z64` | Built ROM (2 MB, libdragon, Notareal IPL3 + splash, 64 KB data slot). |
| `engine/richmond64/source/richmond.c` | The whole game plus the data-block loader: player, car, crews, traffic, police, jobs, rendering, HUD, minimap, screens. |
| `engine/richmond64/source/rich_data.h` | The record types, the `MAX_*` limits, the live tables and the `RUL[]` rules the loader fills in. |
| `engine/richmond64/source/rich_default.h` | Generated: the default game as RG64/RGST bytes (never edit). |
| `engine/richmond64/source/city.h` | The city as one generator: cell kinds, block heights/colours, collision, line of sight, street names. |
| `engine/richmond64/source/rgfx.h` | The software 3D renderer from Bmac Goes to War (integer rasteriser, 160x120 doubled to 320x240). |
| `engine/richmond64/source/host.c` | PC harness: the same game code, scripted keys or a bot, PPM screenshots. |
| `engine/richmond64/n64/hal_n64.c` | N64 platform layer: display, joypad, engine/shot audio, 60 Hz step count. |
| `kit/nrrichmond64.js` | **The source of truth for the default game** and the RG64/RGST encoder, parser and NRGDATA1 wrapper. |
| `tools/gen_richmond64_defaults.js` | Writes `rich_default.h` from the kit module. |
| `editor/editor_richmond.js` | The studio tab: map preview, every table, the rules, the story, the ROM export. |
| `tests/test_richmond64.js` | Node test of the data writer (34 checks: round trip, editing, run types, patrol paint, rules, story, junk). |
| `tests/test_editor_richmond.js` | Headless smoke test that drives every input in the tab. |
| `tests/test_richmond64.c` | Host test of the shipped game code, including the data-block loader. |

## 2. Editing the game (no code)

Open the studio, tab **🚗 Richmond 64**:

- **City map** — live preview of the 100 x 100 cell map (10 m cells), painted in district order with the street
  grid and every run's pickup (green) and drop (gold) corners.
- **Districts** — name, kind (city blocks / open grass / water / low houses), cell rectangle, building height
  range, wall/roof/trim colours. First match wins; the last row covers the rest of the map.
- **Street names** — the east-west and north-south names the HUD shows.
- **Car** — top speed, acceleration, braking, tyre grip, lateral grip, steering rate, weight, three colours.
- **Guns** — damage, fire rate, magazine, reserve, spread, pellets, range, automatic, reload time.
- **Crews** — health, speed, shoot range, fire rate, damage, pellets, accuracy, size, which gun they carry, colours.
- **Runs** — type (getaway or shakedown), pickup and drop corners, how many crews, the clock, the briefing line.
- **Police** — patrol paint and the twelve pursuit numbers: how fast draws heat, heat per second, heat per crew,
  how fast it cools, how many patrol cars, their top speed, acceleration and health, ram damage, bust distance and
  time, and how hot a shakedown starts. Set patrol cars to 0 for a city with no police at all.
- **Look** — sky, fog, asphalt, sidewalk, grass, water, lane paint and fog density.
- **Rules** — the other 32 numbers: car health, smoke threshold, size, traffic count and speed, grip and slide bleed,
  wreck impact, stall time, walk/sprint speed, health and vest, vest refill, auto-aim cone, camera distance/height,
  job bonus, score per kill, drop time, crews at once, marker size, traffic health, ammo per drop.
- **Story** — prologue, radio barks, ending.
- **⬇ Export Richmond 64 ROM** — patches your game into the studio's copy of the ROM and downloads a `.z64`.

The same numbers can still be edited in `kit/nrrichmond64.js` for a new *default*; after that run
`node tools/gen_richmond64_defaults.js` so the compiled-in game matches, then rebuild.

## 3. The data block (how a game gets into the ROM)

```
NRGDATA1 header (20 bytes)  magic, capacity 65536, used, section count
section table (12 bytes each) id, offset, length
  RG64  the game: title, districts, streets, car, guns, crews, runs, look, rules, patrol paint
  RGST  the text: prologue lines, radio barks, ending lines, one briefing per run
```

`kit/nrrichmond64.js` `encode()` documents every byte (little-endian; strings are nul-terminated fixed records;
a run's type is one byte in its 20-byte record; rules are `{u8 id, u8 pad, u16 pad, f32 value}`; the three patrol
colours are eight bytes after the last rule, and a block that ends before them keeps the default paint). The engine loads `rich_default.h` first and then, if the ROM's
64 KB slot starts with `NRGDATA1` and its section table is sane, loads that over the top — the same parser for both,
so a built-in game and an exported game cannot drift. A junk, truncated or oversized block falls back to the
defaults; nothing in the loader trusts a count or an offset.

`kit/nrkit.js patchROM` finds the slot by magic *and* capacity (65536) and writes the block in place, so the editor
needs no compiler and the console needs no file system.

## 4. Build and test

```
# N64 ROM
cd ds/engine/richmond64/n64
export N64_INST=/opt/libdragon PATH=/opt/libdragon/bin:$PATH
make                                   # nr_richmond64.z64

# data writer + editor tab + the whole kit
cd ds && node tests/test_richmond64.js && node tests/test_editor_richmond.js && node tests/test_kit.js

# the shipped game code on the PC
cd ds && cc -std=gnu99 -O1 -w -I engine/richmond64/source tests/test_richmond64.c -o /tmp/t_richmond && /tmp/t_richmond

# the ROM in the emulator (needs tools/emusetup.py --platform n64 once)
cd ds/tools && python3 n64run.py ../engine/richmond64/n64/nr_richmond64.z64 /tmp/r 340 \
  --shots 330 --keys "200-215:START,250-265:START,300-339:UP"
```

The splash holds the first 150 frames and ends on START, so the first **game** START is the one after it. A slow
frame runs two or three 60 Hz logic ticks, which is why the menu edge is latched outside the tick loop (fix 3).

## 5. Controls

| Pad | On foot | In the car |
| --- | --- | --- |
| Stick / D-pad | walk | steer |
| **Z** | fire | throttle |
| **A** | punch | brake, then reverse |
| **B** | reload | — |
| **R** | get in the car | handbrake (drift), tap again to get out |
| **L** | sprint | — |
| **C-up** | next gun | — |
| **C-left / C-right** | camera | camera |
| **START** | pause | pause |

The police are not on a button: heat rises while you hold the throttle above the heat speed (about 45 mph) and every
time a crew member drops, and it falls away when you are off the throttle, fastest when no patrol car can see you.
The heat bar is under the street name; patrol cars show blue on the minimap. Stopped inside a patrol car's bust
distance for the bust time ends the run ("BUSTED").

## 6. Design notes (what to copy for another game)

- **Fixed 60 Hz logic**, rendering at whatever the machine manages; speed does not depend on fps.
- **World at 160x120 doubled to 320x240**; HUD, text and the minimap draw at full size. Quarters the pixel cost.
- **The city is a generator, not a mesh**: 100 x 100 cells of 10 m, 60 m blocks (street, sidewalk, block core);
  districts decide height, colour and whether a block is city, grass, water or houses. One box per block; collision
  is per cell, so what you see is what you hit.
- **The car is the Get Away Drivers model in world space**: nose heading and travel line are separate angles;
  steering sets a yaw rate; the tyres pull travel toward the nose with force capped by lateral grip; a slide costs
  speed; the handbrake drops grip and lets the back step out; a hard hit tumbles the car, stalls it and you drive
  (or reverse) out.
- **The guns are the Bmac model**: hitscan with spread and pellets, an auto-aim cone that only bends to a target you
  can see, magazine/reserve/reload, tracers, muzzle flash, sparks, crews that idle, spot, chase, strafe and shoot,
  and a car at speed that runs them over.
- **The minimap** is a 72 px north-up window 200 m across, one sample per 2x2 pixels, reading `city_cell` directly:
  the same data that builds the streets draws them, so it can never disagree with the world.
- **The pursuit is heat plus a greedy street driver.** Heat (0..100) is raised by speed and bodies and cooled by
  keeping off the throttle out of sight; the heat decides how many patrol cars exist. Each car picks, of the four
  clear ways round the grid, the one pointing most at you, eases off when your car has stopped so it can box you in,
  rams when you are moving, and is a shootable target on the same hitscan line as a crew member. No roadblocks, no
  wanted stars, no scripting: the pursuit comes out of those numbers.

![Two patrol cars closing on the getaway car](richmond64_police.png)

*Two patrol cars in a pursuit: white body, navy stripe, red/blue roof lamps, and the heat bar under the street
name. (PC harness frame, 320x240 as the N64 draws it.)*

## 7. Problems hit and how they were fixed

1. **The N64 build never read the pad.** `G_keys` was only set by the host harness. Fixed in `frame_one`
   (`G_keys = h_keys()`), which is why a ROM boot check matters even when the host tests are green.
2. **No depth clear.** The ground draws with the depth test off, so it never writes `zb`, and nothing cleared `zb`:
   after the first frame the stale depths hid every building and car (a road and a sky, nothing else). Fixed with
   `memset(zb, 0, ...)` at the top of `draw_world` and the title backdrop.
3. **Menus never saw a press on a slow frame.** The tick loop cleared the "just pressed" edge after the first tick
   and the menus ran after the loop, so at 19 fps every menu press vanished (the host runs one tick per frame, so it
   never showed there). Fixed by keeping the frame's edge and restoring it before `mode_keys()`.
4. **`h_stick` called with `float*`** while the HAL takes `int*`: the car's steering read garbage (`-nan`) and the
   car vanished. Fixed by using `int` for the stick in `car_update`.
5. **Stale splash sprite** written by an older `mksprite`: regenerate with the current tool (`-f RGBA16 -c 0`).
6. **Missing `mkdfs`** in a prebuilt libdragon toolchain: `make -C tools install` in the libdragon checkout.
7. **Too many polygons** (about 12 fps): one box per block, one or two per traffic car, particles as single pixels
   took it to about 19 fps in the emulator. Real hardware is still unmeasured.
8. **HUD collisions**: the clock used to sit on top of the street name; the layout is now one line per corner.

## 8. Honest gaps

- Not run on real hardware; emulator timing is not calibrated (about 19 fps at street level in ParaLLEl).
- The minimap is north-up only (no rotating map, no zoom).
- Traffic drives the grid and can be knocked out of its lane, but there are no lights, no roadblocks and no
  helicopter; the patrol cars steer a greedy four-way street seek (they can scrape a corner) and they do not obey
  traffic or each other.
- One car, six runs by default across two run types (the editor can add more of either), three crew kinds, no save
  data (no EEPROM progress).
- The city follows the shape of a Kentucky town — Main Street grid, EKU campus north, Miller Park, the river west,
  the pottery works east — not a survey of the real Richmond.
- Sound is a square-wave engine, a noise gunshot and blips: no music.
- The traffic paint table, the world grid (`CW`, `CH`, `CELL`, `BLOCK_PERIOD`), the player's body radius and the
  sprint timers are still engine constants, not editor options.
