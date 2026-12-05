# RICHMOND 64: build, engine, tunables and every fix

A new N64 game that fuses the two engines this kit already had: **Get Away Drivers'** car handling with
**Bmac Goes to War's** gunplay, set in a 1 km x 1 km low-poly Richmond, Kentucky.

You are the driver. Five runs, one car, a street grid from Main Street out to the Bybee Pottery works and back,
and crews who shoot at you every time you stop. Pick the crew up on a corner, get them across town before the
clock runs out, and use the car when the run is long and the gun when it is not.

Status in one line: builds with libdragon, boots and plays in the N64 emulator (title, story, walking, shooting,
driving, wrecks, HUD), host tests cover the city, the car, the guns and all five jobs. **Not measured on real
hardware. Not yet in the studio's visual editor: the numbers are edited in `source/rich_data.h` and rebuilt.**

## 1. What is in the repo

| Path | Purpose |
| --- | --- |
| `engine/richmond64/n64/nr_richmond64.z64` | Built ROM (2 MB, libdragon, Notareal IPL3 + splash). |
| `engine/richmond64/source/richmond.c` | The whole game: player, car, crews, traffic, jobs, rendering, HUD, screens. Platform-neutral. |
| `engine/richmond64/source/rich_data.h` | **Every tunable and all text**: districts, car, guns, crews, jobs, story. |
| `engine/richmond64/source/city.h` | The city as one generator: cell kinds, block heights/colours, collision, line of sight, street names. Shared by physics and renderer, so what you see is what you hit. |
| `engine/richmond64/source/rgfx.h` | The software 3D renderer from Bmac Goes to War (integer rasteriser, 160x120 world doubled to 320x240, no libm). |
| `engine/richmond64/source/host.c` | PC harness: same game code, scripted keys or a bot, PPM screenshots. |
| `engine/richmond64/n64/hal_n64.c` | N64 platform layer: display, joypad, engine/shot audio, 60 Hz step count. |
| `engine/richmond64/n64/Makefile` | libdragon build; ROM title `RICHMOND 64`. |
| `tests/test_richmond64.c` | Host regression test (city, car, guns, jobs, wreck, soak). |

The HAL is small: `h_frame`, `h_present`, `h_steps`, `h_keys`, `h_stick`, `h_blip`, `h_shot`, `h_engine`.
`richmond.c` never touches the console, so the host test runs the shipped game, not a copy of it.

## 2. Build and test

```
# N64 ROM
cd ds/engine/richmond64/n64
export N64_INST=/opt/libdragon PATH=/opt/libdragon/bin:$PATH
make                                   # nr_richmond64.z64

# PC host test (no emulator)
cd ds
cc -std=gnu99 -O1 -w -I engine/richmond64/source tests/test_richmond64.c -o /tmp/t_richmond && /tmp/t_richmond

# PC host screenshots
cc -std=gnu99 -O1 -w -I engine/richmond64/source engine/richmond64/source/host.c -o /tmp/richmond
RICH_BOT=1 RICH_START=0 /tmp/richmond 600 60        # bot plays, a PPM every 60 frames in /tmp
```

Emulator (the kit harness, needs the ParaLLEl core and `emu_fe`):

```
python3 ds/tools/emusetup.py --platform n64
cd ds/tools && python3 n64run.py ../engine/richmond64/n64/nr_richmond64.z64 /tmp/r 400 \
  --shots 210,330,399 --keys "200-215:START,250-265:START,300-399:UP"
```

The splash holds the first 150 frames and ends on START, so the first **game** START is the one after it.
A slow frame runs two or three 60 Hz logic ticks, which is why the menu edge is latched outside the tick loop
(see fix 3 below).

## 3. Design (what to copy if you build another one)

- **Fixed 60 Hz logic**, rendering at whatever the machine manages; a frame runs 1-3 ticks and the game speed
  does not depend on fps.
- **World at 160x120**, doubled into 320x240; HUD and text draw at full size. Same trick as Bmac: it quarters
  the pixel cost of everything 3D.
- **The city is a generator, not a mesh**: `CW x CH` cells of 10 m (`100 x 100` = 1 km each way),
  `BLOCK_PERIOD 6` gives 60 m blocks; street, sidewalk, block interior; districts decide height and colour and
  can turn a rectangle into grass, water or a park. One box per block is drawn; collision is per cell, so the
  box you see is the box you hit.
- **The car is the Get Away Drivers model in world space**: the nose (`hdg`) and the direction of travel (`tr`)
  are separate angles. Steering sets a yaw rate capped by lateral grip; the tyres pull the travel line toward
  the nose with force `kg*(hdg-tr)*v`, clamped to `amax`; a slide costs speed; the handbrake drops `kg` and lets
  the back step out; a head-on hit above `WRECK_IMPACT` tumbles the car, kills the engine for a moment and you
  drive it out (reverse if you are nose-first into a wall).
- **The guns are the Bmac model**: hitscan with spread/pellets, an auto-aim cone that only bends to a target you
  can actually see, magazine/reserve/reload, tracers, muzzle flash, sparks, and crews that idle, spot you, chase,
  strafe and shoot. A car at speed also runs them over.
- **Five jobs** with a clock: reach the pickup corner, then the drop. Each run starts you with a better gun.

## 4. What to edit (all of it in `source/rich_data.h`)

- World: `CW`, `CH`, `CELL`, `BLOCK_PERIOD` (city size and block size).
- `DISTRICTS[]`: the shape of Richmond. Name, cell rectangle, block kind (0 city, 1 grass, 2 water, 3 low),
  building height range, wall/roof/trim colours. First match wins, the last row is the fallback.
- `STREET_EW[]` / `STREET_NS[]`: the names the HUD shows.
- `CARS[0]`: top speed, acceleration, brake, grip, lateral limit, steering rate, colours.
- `TRAFFIC_*`, `CAR_HP`, `CAR_RADIUS`, `WRECK_IMPACT`, `STALL_TIME`, `SLIDE_BLEED`, `DRIFT_GRIP`.
- `WEAPONS[]`: damage, fire rate, magazine, reserve, spread, pellets, range, auto, reload.
- `ETYPES[]`: crew kinds (health, speed, range, rate, damage, accuracy, colours).
- `JOBS[]`: pickup corner, drop corner, how many crew, seconds on the clock.
- `LOOK`: sky, fog, asphalt, sidewalk, grass, water, lane colours and fog density.
- `STORY_PROLOGUE`, `STORY_RADIO`, `STORY_ENDING`: every line (keep to 38 characters).

## 5. Problems hit and how they were fixed

1. **The N64 build never read the pad.** `G_keys` was only ever set by the host harness; `main` had no place
   that called `h_keys()`. Fixed in `frame_one`: `G_keys = h_keys()` every frame. The host tests passed because
   the harness sets the state itself, which is exactly why a ROM boot check matters.
2. **No depth clear.** The ground is drawn with the depth test off (`g_noz`) so it never writes `zb`, and nothing
   cleared `zb`: after the first frame the stale depths hid every building and every car. The ROM showed a road
   and a sky and nothing else. Fixed by `memset(zb, 0, sizeof zb)` at the top of `draw_world` (and the title
   backdrop).
3. **Menus never saw a button press on a slow frame.** `G_pressed` is the "just pressed" edge; the tick loop
   cleared it after the first tick and the menus ran after the loop, so at 19 fps (2-3 ticks per frame) every
   menu press vanished. The host runs one tick per frame, so it never showed up there. Fixed by keeping the
   frame's edge in a local and restoring it before `mode_keys()`.
4. **`h_stick` was called with `float*`** in the car (`float sx, sy`) while the HAL takes `int*`, so the steering
   read garbage (`-nan`). The compiler only warns (the build uses `-w`), the emulator showed a car that turned
   into NaN and vanished. Fixed by using `int` for the stick in `car_update`.
5. **Stale splash sprite.** The `nr_logo.sprite` copied from the older engine was written by an older `mksprite`
   and `notareal_splash_cpu()` asserted on it. Regenerate with the current `mksprite -f RGBA16 -c 0`.
6. **Missing `mkdfs`.** A prebuilt libdragon toolchain ships the compiler but not the DFS tool; `make -C tools
   install` in the libdragon checkout builds and installs `mkdfs`, `mksprite`, `n64tool` and friends.
7. **Too many polygons** (about 12 fps): every building was three boxes and every traffic car three, and each
   particle a box. One box per block, one or two per car, and particles as single pixels took it to about 19 fps
   in the emulator (11 shots of a spark cloud cost nothing now). Real hardware is still unmeasured.

## 6. Honest gaps

- Not run on real hardware; the emulator's timing is not calibrated. The in-game frame rate in ParaLLEl is
  roughly 19 fps at street level.
- The game is **not wired into the studio editor**. Every number is in `rich_data.h` and needs a rebuild, which
  is the same place Bmac Goes to War started; the kit's visual editor needs a `kit/nrrichmond64.js` data block,
  an editor tab and an exporter before a non-coder can change the city, the car or the jobs.
- No save data (no EEPROM progress).
- One car, five jobs, three crew kinds. The city is generated from districts, not from a real map of Richmond:
  it is the shape of a Kentucky town (Main Street grid, EKU campus in the north, Miller Park, the river west,
  the pottery works east), not a survey.
- Traffic drives the grid and will bump you; it does not stop for lights (there are none).
- Sound is a square-wave engine, a noise gunshot and blips: no music.
- The ROM is 2 MB and the game data lives in the binary; there is no patched-in data block yet.
