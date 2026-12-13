# Legend Of Stevie — build and test steps

The DS toolchain is BlocksDS, installed without root. `docs/EMULATORS.md` ("Toolchains for rebuilding console ROMs")
has the full install. In this workspace it lives in `/tmp/bd`.

## Build the ROM

```sh
cd ds/engine/stevie3d
WONDERFUL_TOOLCHAIN=/tmp/bd \
BLOCKSDS=/tmp/bd/thirdparty/blocksds/core \
BLOCKSDSEXT=/tmp/bd/thirdparty/blocksds/external \
PATH=/tmp/bd/toolchain/gcc-arm-none-eabi/bin:/tmp/bd/bin:$PATH \
make -j8
md5sum nr_stevie3d.nds
```

The ROM is `ds/engine/stevie3d/nr_stevie3d.nds`. The ARM7 image is `ds/arm7/arm7_minimal.elf`; the Makefile names it in
`ARM7ELF`, so a change there needs a rebuild of the ARM7 first (`make` in `ds/arm7`).

## Run it in DeSmuME (headless)

```sh
cd ds
export LD_LIBRARY_PATH=/workspace/homes/<user>/libs/usr/lib/x86_64-linux-gnu
export SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy
python3 tools/dsrun.py engine/stevie3d/nr_stevie3d.nds /tmp/run 900 --shots 60,120,400 --keys "300-660:Y"
```

`--keys "f0-f1:KEY+KEY"` presses buttons for a frame range. `--shots` saves 256 × 384 PNGs (top screen then panel).

## Read the panel without an eye

```sh
cd ds
python3 tools/readpanel.py /tmp/run_00400.png 157 "KILLS 0   SWORD 30/30"
```

Distance 0 means that exact string is on screen. Import `Panel` from another script to probe many candidates.

## Panel rows in this build

| Bottom-screen y | Text |
| --- | --- |
| 102 | `RUNNING` / `PAUSED` / `SHIELD UP` |
| 112 | `ASH HP n/max` |
| 130 | `HUSK   hp/max  state` |
| 139 | `BRUTE  hp/max  state` |
| 148 | `ARCHER hp/max  state` |
| 157 | `KILLS n   SWORD n/30` |
| 166 | the current message, or a standing hint |
| 174, 184 | the controls |
