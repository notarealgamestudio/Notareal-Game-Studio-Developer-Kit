# RICHMOND 64: the game, the editor tab, the data block and every fix

A standalone N64 game that fuses the two engines this kit already had: **Get Away Drivers'** car handling and
**Bmac Goes to War's** gunplay, in a 1 km x 1 km low-poly Richmond, Kentucky.

Six runs, one car, a street grid from Main Street out to the Bybee Pottery works and back, crews who shoot at you
every time you stop, a police force that starts caring the moment you speed or leave a body in the road, and a city
full of the studio's own characters walking the sidewalks. Pick the crew up on a corner, get them across town before
the clock runs out, use the car when the run is long and the gun when it is not, and in a **shakedown** run lose the
heat instead of reaching a corner.

It is built like a small GTA: six named contacts brief you run by run on a mugshot screen, the HUD counts the heat in
five wanted stars, the car has a radio station that names what it is playing, and the street is full of ICW
wrestlers, Bmac, the Moonlight Holler farm and the store — people you can talk to, shoot, or run over, with the
police reacting to every body the same way. You are a named driver (Steve by default), not a camera.

**Everything in it is editable on screen** (editor tab 🚗 Richmond 64): the city's districts, all street names, the
car, every gun, every crew type, every run (and its type and contact), the patrol paint, the whole palette, the
cast (names, colours, who walks the street, their line), your driver, the car radio, forty-eight
handling/health/police/street/scoring numbers and all of the story text. The tab exports a patched `.z64`; no
compiler and no code.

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
- **Runs** — type (getaway or shakedown), pickup and drop corners, how many crews, the clock, the briefing line,
  and the **contact** who briefs it (a dropdown of the cast).
- **Police** — patrol paint and the twelve pursuit numbers: how fast draws heat, heat per second, heat per crew,
  how fast it cools, how many patrol cars, their top speed, acceleration and health, ram damage, bust distance and
  time, and how hot a shakedown starts. Set patrol cars to 0 for a city with no police at all.
- **Look** — sky, fog, asphalt, sidewalk, grass, water, lane paint and fog density.
- **Rules** — the other 35 numbers: car health, smoke threshold, size, traffic count and speed, grip and slide bleed,
  wreck impact, stall time, walk/sprint speed, health and vest, vest refill, auto-aim cone, camera distance/height,
  job bonus, score per kill, drop time, crews at once, marker size, traffic health, ammo per drop.
- **Your driver** — the name shown on the title screen ("AS …") and the four colours of the body you walk
  around in.
- **The people** — up to twelve characters from the studio's games: name, role (Crowd walks the sidewalks / Crew
  only keeps them off the street), shirt/pants/skin/hair, and the one line they say on their briefing screen.
- **Story** — prologue, radio barks, ending, the car-radio station name and up to six tracks (the HUD shows one
  while you drive).
- **Rules** — the crowd: how many people walk, their speed, and the heat a person is worth; plus **Heat per wanted
  star**, which sets how hot the five stars get. The last three street numbers are how the crowd uses the road:
  **Crowd corner turns (%)** (the chance, rolled once per corner arrival, that someone turns onto the other side
  of the block instead of walking on — a pedestrian that has made its decision for a corner cell keeps walking
  until it has left that cell, so the number is a probability per corner, not per tick),
  **Crossing: gap in traffic (m)** (how far down the cross street they look before stepping off the kerb) and
  **Crossing: kerb patience (s)** (how long they will wait before crossing anyway), plus **Traffic brakes for a
  pedestrian (m)**: how far ahead a car spots someone already out in the crosswalk and stops for them, and
  **Traffic queue gap (m)**: how close behind a slower or stopped car a driver will follow before queueing up.
- **⬇ Export Richmond 64 ROM** — patches your game into the studio's copy of the ROM and downloads a `.z64`.

The same numbers can still be edited in `kit/nrrichmond64.js` for a new *default*; after that run
`node tools/gen_richmond64_defaults.js` so the compiled-in game matches, then rebuild.

## 3. The data block (how a game gets into the ROM)

```
NRGDATA1 header (20 bytes)  magic, capacity 65536, used, section count
section table (12 bytes each) id, offset, length
  RG64  the game: title, districts, streets, car, guns, crews, runs, look, rules, patrol paint,
        you and the cast
  RGST  the text: prologue lines, radio barks, ending lines, one briefing per run, the car radio
```

`kit/nrrichmond64.js` `encode()` documents every byte (little-endian; strings are nul-terminated fixed records;
a run's type is one byte in its 20-byte record and its **contact** is the next byte; rules are
`{u8 id, u8 pad, u16 pad, f32 value}`; the three patrol colours are eight bytes after the last rule). After the paint
come your 20-byte driver record (name, four colours) and one 48-byte record per cast member (name, four colours,
role, a 26-character line), with the cast count in header byte 11 — a block that ends before them keeps the default
cast. `RGST` ends with the radio: a 16-byte station name, a count byte and up to six 40-byte track lines. The engine loads `rich_default.h` first and then, if the ROM's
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
  rams when you are moving, and is a shootable target on the same hitscan line as a crew member. The five wanted
  stars are just `heat / star_heat`, so the display and the pursuit can never disagree.
- **The crowd is the same stick of boxes as a crew member.** A pedestrian holds one cast index and walks the
  sidewalk band of a street (the cell one in from the road), flipping direction at a building; gunfire inside 24 m
  or a car over 7 m/s sends them running straight away from it. The car and the hitscan both treat them as targets,
  and a body adds `ped_heat` to the same heat that summons the patrol cars — one number, three systems.
- **The crowd crosses the street like people do.** Walking a block, a pedestrian that reaches a corner cell of its
  block rolls `ped_turn` and, if it hits, turns onto the perpendicular side of the same block (walking in alongside
  the building) instead of carrying on. At a kerb it walks up to the edge, stops, and looks down the cross street:
  `ped_traffic` checks the traffic slot whose lane is the street cell being crossed and asks whether a car is
  coming within `ped_gap` metres of the crosswalk (your own moving car counts within 16 m); if not, it walks
  straight across to the far sidewalk at a touch over walking pace, and hurries at nearly double pace if a car
  shows up mid-crossing. It waits `ped_wait` seconds and then crosses anyway, so a busy street never traps the
  crowd. While it walks a sidewalk it also steps 1.3 m in from the kerb for a car coming along its own street.
  Nothing snaps: the lane line is a target it steers onto at walking pace, so a turn reads as a person rounding a
  corner. Traffic pays attention back: the car whose lane has a pedestrian already out in the crosswalk ahead of
  it (within `traffic_yield` metres, level with or in front of its bumper) brakes to a stop and pulls away again
  once they reach the far kerb, so the road reads as a negotiation instead of a collision test. The cars behind it
  queue rather than sliding through each other: `traffic_ahead` finds the nearest car in the same lane and
  direction, a driver follows it at its own speed within `traffic_queue` metres, stops when it has stopped, and
  never moves closer than a car's length, so a crossing stop backs the traffic up clear of the crosswalk.
- **The briefing screen is a table, not a cutscene.** Each run stores one contact index; the screen draws that
  person's name, line and a mugshot built from their four colours, then the run's own brief. Nothing is scripted,
  so a new run or a new contact works with no code.

![Two patrol cars closing on the getaway car](richmond64_police.png)

*Two patrol cars in a pursuit: white body, navy stripe, red/blue roof lamps, and the heat bar under the street
name. (PC harness frame, 320x240 as the N64 draws it.)*

![The crowd on a Richmond sidewalk](richmond64_crowd.png)

*The street on a hot afternoon: three wanted stars, the radio naming a track, the crowd from the cast on the
sidewalk (one of them already down), and the minimap reading the same city cells the renderer draws.*

![The crowd using a crosswalk](richmond64_crossing.png)

*The crowd using the street: people mid-crossing on their way to the far sidewalk, two waiting at the kerb, the
rest walking — every one of them in the four colours the cast table gives that character. (PC harness frame,
320x240 as the N64 draws it.)*

![The mission briefing screen](richmond64_brief.png)

*The briefing screen: run 1 of 6, MICHELLE's mugshot and line, then the run's brief. Every run picks its contact
from the cast table.*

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
- The crowd walks, turns corners and crosses streets the way the rules above describe, but it does not plan a
  route: no doors, no gathering, no talking in the street and no pathfinding around a blocked sidewalk (it turns
  round). Traffic queues behind a stopped car, but only in its own lane: cars never overtake or change lane, and
  your own car is not part of the queue, so a jam can be driven through. There are no interiors, no day/night
  cycle and no music — the radio is a station name and a track title in the HUD.
- The city follows the shape of a Kentucky town — Main Street grid, EKU campus north, Miller Park, the river west,
  the pottery works east — not a survey of the real Richmond.
- Sound is a square-wave engine, a noise gunshot and blips: no music.
- The traffic paint table, the world grid (`CW`, `CH`, `CELL`, `BLOCK_PERIOD`), the player's body radius and the
  sprint timers are still engine constants, not editor options.
