# Emulator integration

One interface, one honest capability report per emulator (`ds/kit/nremu.js`).

```js
NREmu.adapters()                    // what could drive an emulator on this machine, and why not
NREmu.capabilities('desmume')       // exactly which operations work
const emu = NREmu.open('desmume')   // launch / runTest / screenshot / saveState / ...
```

Interface: `launch`, `reset`, `pause`, `resume`, `stop`, `sendInput`, `captureScreenshot`, `saveState`,
`loadState`, `getStatus`, `runTest`.

## Capability matrix (as implemented)

| Operation | DeSmuME (harness) | melonDS |
| --- | --- | --- |
| launch | yes — prepares a batch run | no |
| `runTest` (scripted frames, screenshots) | **yes** | no |
| sendInput (live) | no | no |
| captureScreenshot (live) | no — screenshots come from `runTest` | no |
| saveState / loadState | no | no |
| pause / resume / reset | no | no |
| getStatus | yes (process-level) | no |

Unsupported calls return `{ ok:false, code:'unsupported', msg:'… cannot … through this adapter. Read
capabilities() first …' }`. They never pretend to work and never silently no-op.

## Why batch-only

The repo's existing harness `ds/tools/dsrun.py` drives DeSmuME headless: it feeds a fixed input script
(`frames`, held buttons, stylus taps), cycles N frames and saves PNGs at chosen frames. That covers a real
gameplay test — boot, press START, walk right, screenshot the result — without needing a live control
channel. DeSmuME's Python bindings expose no pause/step/save-state API through this harness, so those
operations are reported as unavailable.

## Running a gameplay test

```bash
node ds/tools/devkit.js test ../My_DS_Game --frames 900 --keys "120-125:START" --shots 60,300
```

`gameplay_test` runs build → ROM validation → emulator → screenshots, records each stage in
`.devkit/journal.jsonl`, and prints:

```
Stage            Result  Detail
---------------- ------- ---------------------------------------------
build            PASS    Built My_DS_Game.nds (…)
validate         PASS    Valid DS ROM (2 warning(s)).
play             PASS    Played 900 frames; 2 screenshot(s).
```

It stops at the first unavailable stage and names it. On this machine it stops at `build`
(no devkitARM), which is reported, not hidden.

## Install requirements

- Python 3, the **py-desmume** bindings (import name `desmume`, i.e. `from desmume.emulator import DeSmuME`) and **Pillow**.
- DeSmuME is **GPL-2.0**; it is a user-installed dependency, not vendored in this repository.
- Ubuntu/Debian (verified 2026-11): `python3 -m venv .venv && .venv/bin/pip install py-desmume pillow`, then put `.venv/bin` on PATH. There is no `pip install desmume` package on PyPI — that name does not exist, `py-desmume` is the one.
- The bindings bundle the DeSmuME core and want `libglib-2.0.so.0` and `libGL.so.1`; on a bare server `apt install libglib2.0-0t64 libgl1`. `dsrun.py` starts it headless with SDL's dummy drivers, so no display is needed.

## The harness: every console

`ds/tools/emusetup.py` provisions one headless harness for **every console the studio exports to**, without root and
without touching the system: it downloads a libretro core per console and `libretro.h` into `ds/.emu-libs`, then
compiles the repo's own frontend (`n64/armrig_fe.c`) to `ds/.emu-libs/bin/emu_fe`. Delete the folder and re-run to
reproduce it (~35 MB); `emusetup.py --force` rebuilds `emu_fe` after a frontend change. `emurun.py --audio out.wav`
(or `AUDIOOUT=out.wav` with `emu_fe` directly) writes the core's sound to a 16-bit stereo WAV at the core's
sample rate, for music and sound checks (the summary line also counts the audio samples the core produced).

| Console | Core | ROM in this repo it was booted with (frame size) |
| --- | --- | --- |
| SNES | Snes9x | `snes/side2d/nr_side2d.sfc` (256x224, template that prints NO GAME DATA) and a Super Moonlight Holler build from `games_source/super_moonlight_holler_snes` (256x224, title and farm scene) |
| GBA | mGBA | `mini/gba/nr_mini_gba.gba` (240x160) |
| GB / GBC | Gambatte | `engine/gb_moonlight/moonlight-holler.gb` (160x144) |
| NES | FCEUmm | `mini/nes/nr_mini_nes.nes` (256x240) |
| N64 | ParaLLEl N64, angrylion RDP + cxd4 RSP | `artifacts/tony_soprano_pro_skater/glorified_crew.z64` (640x240) |
| PlayStation | pcsx_rearmed (HLE BIOS, no BIOS file) | `mini/psx/nr_mini_psx.exe` (700x480) and `games_source/mr_domino_2_psx/build/mr_domino_2.cue` (320x240, title to race) |
| DS | DeSmuME (`tools/dsrun.py`, see "Install requirements") | `engine/arcade/nr_arcade.nds` (256x384) |

**A PlayStation disc runs here with pcsx_rearmed**, which has an HLE BIOS, so no BIOS file is needed:
`emurun.py game.cue shots/psx 600 --shots 200,470 --keys "400-410:START"` boots
`games_source/mr_domino_2_psx` through the title, character select, speed and the race. Beetle PSX also runs
a disc and does need the console BIOS: without `scph5501.bin` in `/tmp` it reports `Firmware is missing`
and only draws its own fallback picture.
reports `Firmware is missing: scph5501.bin` and keeps drawing its own fallback picture, so a `.cue`/`.bin` from
`games_source/mr_domino_2_psx` boots nowhere on this machine. Do not read a frame count from `emurun.py --platform psx`
as a boot. To run a PSX build, put a BIOS dump named `scph5501.bin` in the frontend's system folder, or use the owner's
handheld (`roms/PSX`, open the `.cue` with the RetroArch PlayStation core).

```bash
python3 ds/tools/emusetup.py                  # every console
python3 ds/tools/emusetup.py --check           # what is ready here
python3 ds/tools/emusetup.py --platform gba    # one console
python3 ds/tools/emurun.py game.gba build/shots/gba 600 --shots 120,300 --keys "20-30:START"
python3 ds/tools/n64run.py ds/artifacts/tony_soprano_pro_skater/glorified_crew.z64 \
    build/shots/n64/play 800 --shots 460,700 --keys "380-390:A,500-800:UP"
```

`emurun.py` takes the same arguments as `dsrun.py`: ROM, output prefix, frame count, `--shots` frames and a `--keys`
script (`"f0-f1:BTN+BTN,…"`, buttons `A B X Y START SELECT UP DOWN LEFT RIGHT L R Z CUP CDOWN CLEFT CRIGHT`). It
writes `<prefix>_<frame>.png` and `<prefix>_last.png` at the console's real resolution, needs no GPU, X server or
display, takes the console from the file extension (`--platform` overrides) and translates N64 button names to the
retrofit pad (N64 **A** is libretro **B**) so `--keys` always takes the console's own names. `n64run.py` and
`n64setup.py` are the N64-only forms of the same two programs.

**One harness, three fronts** — a person and the assistant look at the same frame with the same command:

| Front | How |
| --- | --- |
| command line | `python3 ds/tools/emurun.py …` (above) |
| the program | Console bench → **Real emulator: the console's own pixels**: ROM path, frames, keys, shots, the frames on screen, and a button that provisions the harness |
| the assistant | tools `emulator_run` (ROM, console, frames, keys, shots → PNG paths **and up to 4 frames inline as images**), `emulator_check` (which console is ready, what is missing) and `emulator_setup` (provision) |

Why not mupen64plus for the N64: its GL video plugins (Rice, Glide64) and its HLE RSP never finish libdragon's own RSP
tasks, so the emulated console sits idle and not one frame is produced; current mupen64plus cores also fail to boot
libdragon IPL3 r5+ ROMs (mupen64plus-core issue #1185). ParaLLEl N64 with the `angrylion` RDP and `cxd4` RSP runs the
RSP and RDP in software, which boots the ROM and draws real frames.

Verified 2026-11-30, each booted through `emurun.py`/`nremu.js` with screenshots opened and looked at: GB title screen,
GBA and NES mini demos (they paint one background colour by design — see `mini/*/hal_*.c`), the PSX spinning cube,
N64 level select + gameplay at 640x240, and the DS arcade ROM through DeSmuME. `ds/tests/test_emu_harness.js` repeats
the console boots and checks each PNG's size and that it is drawn; the SNES is reported as provisioned but unverified
because the repo has no SNES image.

## Adding an adapter

Implement the same eleven methods and declare `capabilities`. Report a capability as `true` only when you
have executed it. `kit/nremu.js` keeps the interface and the probe together; add melonDS by giving it a
control channel (its Lua scripting or a headless frontend), then extend `test_emu.js` with a scripted run.

## The bag test

`tests/test_bag_emu.js` plays `engine/world3d/nr_world3d.nds` (or `--rom`) for 620 frames with
`START / A / DOWN / B / START`, saves six screenshots, reads them with `tests/lib/bagcheck.js` and exits 1
with the step that failed. It runs for real whenever py-desmume is on PATH; otherwise it prints `SKIP`, says
why, and exits 0 (1 with `--require`). `--replay <dir>` applies the same checks to screenshots from an earlier run.

## Verification status

- `ds/tests/test_emu.js` (23 checks) verifies capability honesty, every unsupported operation, and the
  `runTest` argument/result path using a **scripted spawn** — no emulator involved.
- **Actually run, 2026-11-28:** py-desmume 0.0.9 + Pillow in a venv on Ubuntu 24.04, with `libglib2.0-0t64`
  and `libgl1` unpacked and `SDL_VIDEODRIVER=dummy`. `tools/dsrun.py` played
  `engine/world3d/nr_world3d.nds` for 620 frames in ~6 s and saved 256x384 two-screen screenshots, and
  `tests/test_bag_emu.js` drove it end to end. That ROM was built before the bag existed, so the test
  reported `4/6 steps FAILED: the bag did not open` — the failure it is supposed to report — while the two
  closed-bag steps passed, which is the evidence that a live 3D world is not mistaken for the overlay.
  The passing path needs a ROM built from the current source; that is CI job `ds-engine-build`.
- **Two real emulators were installed and run here** (DeSmuME for DS with frames + screenshots, Mednafen for
  Game Boy and SNES with a boot smoke test). See "Verified on this machine". The CI workflow has a best-effort
  emulator job marked `continue-on-error`.

## Every console: the adapter matrix

`NREmu.matrix()` answers "can this machine open a ROM for each console, and with what?". `devkit.js emu` prints it,
and the AI has the same data through the `emulator_matrix` tool.

| Console | Adapters (first one installed wins) | What the adapter can do |
| --- | --- | --- |
| DS | `desmume` (DeSmuME harness) — **READY here** — `melonds`, `retroarch` (melonds core) | `desmume`: scripted frames + screenshots. Others: launch only. |
| SNES | `lr_snes` (libretro harness) — **READY here**, booted — `snes9x`, `mednafen`, `retroarch` | `lr_snes`: scripted frames + screenshots. Others: launch + boot smoke. |
| GBA | `lr_gba` (libretro harness) — **READY here**, booted — `mgba`, `mednafen`, `retroarch` | `lr_gba`: scripted frames + screenshots. Others: launch only. |
| GB / GBC | `lr_gb`, `lr_gbc` (libretro harness) — **READY here**, booted — `mgba`, `sameboy`, `mednafen`, `retroarch` | harness: scripted frames + screenshots. Others: launch only. |
| NES | `lr_nes` (libretro harness) — **READY here**, booted — `mesen`, `fceux`, `mednafen`, `retroarch` | harness: scripted frames + screenshots. Others: launch only. |
| N64 | `lr_n64` (libretro harness, ParaLLEl N64) — **READY here**, booted — `mupen64plus`, `retroarch` | harness: scripted frames + screenshots. Others: launch only. |
| PlayStation | `lr_psx` (libretro harness, pcsx_rearmed) — **READY here**, booted — `mednafen`, `duckstation`, `retroarch` | harness: scripted frames + screenshots. Others: launch only. |
| PC | `browser` | **not emulation**: opens the exported HTML page |

`launch` is real: `NREmu.play(id, rom)` spawns the emulator with the ROM. `NREmu.smoke(id, rom, {ms})` goes one
step further: it starts the emulator, waits a short window and reports success only if the process stayed alive with
the ROM loaded - it does **not** claim a rendered frame. Scripted input, screenshots, save states and pause are
**not** claimed for the command adapters, and are claimed by the harness adapters only (DS + one libretro core for
every other console); the test suite fails any adapter that claims a capability it does not have, and any console
without a harness.

RetroArch needs a core file. The adapter looks for `<core>_libretro.so/.dll/.dylib` in the usual libretro folders and
in `~/.config/retroarch/cores`, and when the binary exists but the core does not it says exactly which core is missing
rather than reporting itself ready.

### Installing them (Linux examples)

```bash
sudo apt install mednafen fceux mgba-sdl snes9x-gtk mupen64plus-ui-console
# or one player for everything:
sudo apt install retroarch libretro-snes9x libretro-mgba libretro-gambatte libretro-mesen libretro-mupen64plus libretro-swanstation libretro-melonds
python3 -m venv .venv && .venv/bin/pip install py-desmume pillow   # DS scripted tests
```

Nothing here ships an emulator binary: adapters detect one that you installed, and `devkit.js emu` prints the exact
install step when a console has nothing ready. That is deliberate - bundling emulators would mean redistributing
other projects under their own licences.

## Verified on this machine (2026-11-28)

**What actually ran**, not just detected:

- `py-desmume 0.0.9` (cp312 manylinux wheel) + Pillow in `~/nremu-venv`, outside the repository.
- `libglib-2.0.so.0`, `libGL.so.1` and their X11/glib dependencies are **not** in this image and `apt` has no
  package lists and no root, so the runtime `.deb`s were fetched straight from the Ubuntu 24.04 archive and
  extracted into `~/nremu-libs` (nothing system-wide changed):

  ```
  libglib2.0-0t64 libgl1 libglx0 libglvnd0 libx11-6 libxcb1 libxau6 libxdmcp6
  libbsd0 libmd0 libpcre2-8-0 libffi8 libselinux1 libmount1 libblkid1
  ```

  ```bash
  python3 -m venv ~/nremu-venv && ~/nremu-venv/bin/pip install py-desmume pillow
  export NR_DESMUME_PYTHON="$HOME/nremu-venv/bin/python"
  export LD_LIBRARY_PATH="$HOME/nremu-libs/usr/lib/x86_64-linux-gnu"
  ```

- `NREmu.probe('desmume')` → `{available:true, why:'ok'}` and `NREmu.matrix()` lists `ds: ['desmume']`.
- `NREmu.open('desmume').runTest('ds/engine/arcade/nr_arcade.nds', {frames: 900, shots:[300,900],
  keys:'250-262:START,550-562:START'})` → `{ok:true, 'Played 900 frames; 2 screenshot(s).'}`. Both PNGs are
  256x384 with 24 colours; the last one is the arcade game's own paused screen (`ARCADE`, `SCORE 0`, `LIVES 0`,
  `WAVE 1`, `D-PAD MOVE, A FIRE`, `RESUME`). Saved as `docs/emulator_live_ds_arcade.png`.
- `node ds/tests/test_emu_live.js` **9/9**: probe ready, boot, two screenshots, real DS dimensions, not blank,
  frames differ, matrix ready. It prints SKIP and exits 0 when DeSmuME is absent; `--require` makes that a failure,
  which is what CI's emulator job now runs.

### Mednafen: SNES and Game Boy booted

`mednafen 1.29.0` came from Ubuntu noble/universe as a `.deb`, extracted into `~/emu-mednafen`, with its 39 runtime
libraries extracted into the same `~/nremu-libs` as DeSmuME's (SDL2, ALSA/JACK, FLAC/Ogg/Vorbis, mpg123, X11/drm/
wayland, ...). No root, nothing system-wide.

```bash
export NR_MEDNAFEN="$HOME/emu-mednafen/usr/games/mednafen"
export MEDNAFEN_HOME=/tmp/medhome
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
export LD_LIBRARY_PATH="$HOME/nremu-libs/usr/lib/x86_64-linux-gnu:$HOME/nremu-libs/lib/x86_64-linux-gnu:$HOME/nremu-libs/usr/lib/x86_64-linux-gnu/pulseaudio"
```

- `NREmu.probe('mednafen')` → `{available:true}`; `NREmu.smoke('mednafen', 'ds/engine/gb_moonlight/moonlight-holler.gb',
  {ms:1500, extraArgs:['-video.driver','softfb']})` → `code:'ran'`, and the log contains
  `Using module: gb(GameBoy (Color))` and the ROM path.
- The same call on `snes/side2d/nr_side2d.sfc` → `code:'ran'`, log contains
  `Using module: snes(Super Nintendo Entertainment System/Super Famicom)`.
- `node ds/tests/test_emu_mednafen.js` **6/6** (GB boot, GB module, SNES boot, SNES module, matrix, and that the
  adapter still reports `screenshot:false`). SKIPs without Mednafen; `--require` fails instead.
- Mednafen's own `-soundrecord` produced only an empty WAV under SDL's dummy/disk audio drivers, and the adapter has
  no screenshot path, so **no frame or audio was captured for these two consoles** - the claim is "the emulator
  loaded the ROM and kept running", not "the game rendered correctly".

**Superseded 2026-11-30:** the all-console harness ("The harness: every console") now boots every console frame by
frame and saves screenshots, so N64 is no longer "detected only" and GBA/NES/PSX no longer "no frames": the
Mednafen notes above stay as the record of the earlier boot-only check.

### Other consoles

Mednafen covered six platforms with one binary, launch-only. The libretro harness is the path that produces frames for
every console; the repo's mini GBA, NES and PSX images boot in it (see the table above), and only the SNES has no image
here to boot.

## Playing a ROM

```js
NREmu.smoke('mednafen', 'game.gb', { ms: 1500 });  // boot check: ran / exited, with the log
NREmu.play('snes9x', 'game.sfc');                  // launches the window
NREmu.play('retroarch', 'game.sfc', { platform: 'snes' });
NREmu.open('mgba', {}).launch('game.gba');
```

The AI tool is `emulator_play` (permission `command`). A missing binary returns `{ok:false, code:'unavailable'}` with
the install steps, never a silent no-op.

## Checking a build without an emulator

An emulator answers "does the game run and look right". The studio answers "is this file a well-formed ROM for its
console" itself, in `ds/kit/nrverify.js`, with no binary, no toolchain and no network:

```js
NRVerify.rom(bytes)        // { ok, platform, size, info, sections, errors, warnings }
NRVerify.brief(result)     // one line for a notification
NRVerify.summary(result)   // the full report
```

It does not carry a second copy of rules the kit already owns: `NRVerify.detect` is `NRLab.detect` (the research
scanner's detector, with a PlayStation PS-X EXE reported as `psx`), a DS build's header findings come from
`NRPlatform.ds.validate` (the same validator behind `build_project`, `rom_validate` and `gameplay_test`), the Game
Boy logo table is `NRPlatform.LOGO`, and `NRVerify.crc16` re-exports the DS validator's header CRC16. Only the rest
of the console rules and the `NRGDATA1` walk live in `nrverify.js`.

It checks the console signature and byte order (DS, N64 including v64/n64 byte orders, SNES LoROM/HiROM, GBA, GB/GBC,
NES, PS-X EXE), the header checksums the hardware itself checks (DS header and logo CRC16, GBA and GB header
checksums, SNES checksum/complement), that the program/entry regions fit inside the file, and the `NRGDATA1` game-data
block: capacity, used size, section table, empty/overlapping/out-of-bounds sections, and a game that claims more data
than the engine holds. An unpacked engine template is reported as a template, not as a broken game.

Where it runs: the **Fit & Balance** tab ("Built-in build check" - pick any ROM the studio ships and press Check this
ROM), every ROM/desktop export (the result line is added to the "Done!" message), and the developer tool
`rom_verify` (permission `read`) so the AI dock, the CLI and the desktop program can check a file on disk.

It is not an emulator and does not pretend to be one: it cannot tell you that the game boots, draws or plays. That
still needs the adapters above, or the studio's own browser playtest for the engines that have one.

## Toolchains for rebuilding console ROMs on a fresh machine

The engines ship with source, and two consoles can be rebuilt here without root. Both installs live in `/tmp` and
must be repeated after a machine reset; the steps are written down so nobody has to guess them again.

- **N64 (libdragon).** Prebuilt `mips64-elf` gcc from the libdragon release (a `.deb`, unpacked with `dpkg -x`), then
  `git clone -b preview https://github.com/DragonMinded/libdragon` and `./build.sh` with `N64_INST` pointing at the
  unpacked folder (`/tmp/n64/tc/opt/libdragon`). Builds run as
  `cd ds/engine/store64/n64 && N64_INST=/tmp/n64/tc/opt/libdragon PATH=/tmp/n64/tc/opt/libdragon/bin:$PATH make`.
  Verified 2026-12-09 by rebuilding `ds/engine/store64/n64/nr_store64.z64` (4,198,400 bytes) and booting it in the
  ParaLLEl N64 core.
- **SNES (PVSnesLib).** Prebuilt 4.8.0 Linux release with WLA-DX inside; the game sources also need `numpy`,
  `scikit-learn`, `Pillow` and a static `ffmpeg` (`imageio-ffmpeg` needs no root). Full steps and a one-command
  builder: `snes/README.md` and `snes/tools/build_rom.sh`. Verified 2026-12-09 by rebuilding Super Moonlight Holler
  v3.1 (`supermoonlight.sfc`, 2,097,152 bytes) and booting it in the snes9x core.
- **DS (BlocksDS).** Installed without root on 2026-12-09 through the Wonderful Toolchain, which carries the ARM gcc
  (16.2.0) and libnds: download `https://wonderful.asie.pl/bootstrap/wf-bootstrap-x86_64.tar.gz`, unpack it anywhere
  (`/tmp/bd/wonderful`), put `$WONDERFUL_TOOLCHAIN/bin` on `PATH`, run `wf-config repo enable blocksds`,
  `wf-pacman -S blocksds-toolchain`, then build with
  `BLOCKSDS=$WONDERFUL_TOOLCHAIN/thirdparty/blocksds/core BLOCKSDSEXT=$WONDERFUL_TOOLCHAIN/thirdparty/blocksds/external`
  and the ARM bin on `PATH` (`cd ds/engine/maker2d && make`). Verified 2026-12-09: `nr_maker2d.nds`, 506,236 bytes.
  A raw xPack ARM toolchain does **not** work (no `uchar.h`, no `FDEV_SETUP_STREAM`).
  **The DS can be emulated here.** The libretro core still needs `libGL.so.1`, but py-desmume (not on PyPI) runs
  headless from `/tmp/venv` with `LD_LIBRARY_PATH=/tmp/deblibs/usr/lib/x86_64-linux-gnu`: open the ROM, cycle frames,
  press keys and save PNG screenshots. `ds/tools/jabronibot.py` is the ICW example. A rebuilt `.nds` can also be
  checked with `NRVerify.rom`.
- **ICW (the wrestling game and Jabroni Hawk).** `ds/icw_source` is the whole tree and builds with BlocksDS:
  `cd ds/icw_source && WONDERFUL_TOOLCHAIN=/tmp/bd/wonderful BLOCKSDS=$WONDERFUL_TOOLCHAIN/thirdparty/blocksds/core \
  BLOCKSDSEXT=$WONDERFUL_TOOLCHAIN/thirdparty/blocksds/external PATH=$WONDERFUL_TOOLCHAIN/toolchain/gcc-arm-none-eabi/bin:$PATH make`.
  It writes `ds/icw_source/icw.nds` (1,907,076 B) and builds the shared ARM7 (`ds/engine/arm7`) on demand. `BINDIRS
  data` turns each `.bin` into a `_bin.h`; `story_gen.h` and `skin_gen.h` are generated files and are committed.
- **Game Boy / GBC / GBA (GBDK-2020, devkitARM).** Not installed here.
