# SNES builds on this machine

The SNES games here are 65816 assembler plus C (PVSnesLib) and SPC700 sound. They were built on the
owner's old sandbox, and this document records how to build them again on a fresh machine. Verified on
2026-12-09 by building Super Moonlight Holler v3.1 and booting it.

## 1. Toolchain: PVSnesLib

The games include `$(PVSNESLIB_HOME)/devkitsnes/snes_rules` and the Makefiles default `PVSNESLIB_HOME`
to `~/tc/snes/pvsneslib`. PVSnesLib ships prebuilt Linux binaries of WLA-DX (`wla-65816`,
`wla-spc700`, `wlalink`) and 816-tcc in `devkitsnes/bin`, so nothing has to be compiled.

```sh
mkdir -p /tmp/snes && cd /tmp/snes
curl -sL -o pv.zip https://github.com/alekmaul/pvsneslib/releases/download/4.8.0/pvsneslib_480_64b_linux_release.zip
unzip -q pv.zip                      # makes /tmp/snes/pvsneslib
/tmp/snes/pvsneslib/devkitsnes/bin/wla-65816   # prints its banner; the binaries are 64-bit Linux
```

`export PVSNESLIB_HOME=/tmp/snes/pvsneslib` for every build. `snes/tools/build_rom.sh` does this for you.

## 2. Asset and audio tools (the game sources need them first)

```sh
python3 -m venv /tmp/pyv && /tmp/pyv/bin/pip install numpy pillow scikit-learn
/tmp/pyv/bin/pip install imageio-ffmpeg
mkdir -p /tmp/ffbin && ln -sf "$(/tmp/pyv/bin/python -c 'import imageio_ffmpeg;print(imageio_ffmpeg.get_ffmpeg_exe())')" /tmp/ffbin/ffmpeg
export PATH=/tmp/ffbin:$PATH
```

- `numpy` and `scikit-learn` are used by `tools/intro_gfx.py` (mode 7 tiles and tile clustering).
- `ffmpeg` is used by `tools/make_audio.py` to cut and resample the samples and songs. The
  `imageio-ffmpeg` wheel carries a static binary, which avoids a root install.
- `Pillow` is used by the art and screenshot tools.
- The WLA binaries live in the toolchain, not on `PATH`: `snes_rules` calls them by full path.

## 3. Build

```sh
snes/tools/build_rom.sh                 # Super Moonlight Holler v3.1, the default
snes/tools/build_rom.sh ../goodwill_snes/working_source
```

The script runs `tools/make_all.py` (writes `build/*.bin`, `data.asm`, `src/gen.h`) and then `make`.
On 2026-12-09 this gave `supermoonlight.sfc`, 2,097,152 bytes, "No warnings or errors found".
`build/` and `*.sfc` are git-ignored on purpose: they are rebuilt, not stored.

## 4. Check it boots

The libretro harness in `ds/tools` runs the snes9x core and writes screenshots:

```sh
python3 ds/tools/emusetup.py --platform snes          # once, downloads snes9x_libretro.so
python3 ds/tools/emurun.py <rom.sfc> /tmp/shot 900 --shots 120,500,850 --keys "100-112:START"
```

It needs Pillow, so run it with a virtualenv python if the system one has none (`/tmp/pyv/bin/python`).

## 5. What the harness shows, and what it does not

- The splash, the title ("SUPER Moonlight Holler", PRESS START) and the farm scene with the dialogue
  box all draw. The picture has heavy colour grain and a 32-pixel black strip at the right edge; the
  ROM in `releases/NOTAREAL_ROMS.zip` draws exactly the same way in the same core, so that is how this
  core renders the game here, not a fault of a rebuild.
- The harness cannot read the game's state (no symbol-based test is wired for this title), so "it boots
  and draws" is all it proves. Do not claim the game is complete from a harness run.
- `snes/tests/tests_snes.py` needs the owner's own SNES test emulator (`snesrun` in `~/tc/snes`), which
  is not in this repo. The three engine ROMs (`snes/side2d`, `snes/basket`, `snes/kart`) are templates
  that print "NO GAME DATA" until a project is patched in.
