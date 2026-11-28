# Nintendo DS development foundation

The DS is the first platform with a **real toolchain build path**. It sits beside the existing engine-ROM
path, which is unchanged.

| Path | What it does | Needs |
| --- | --- | --- |
| Engine + data block (existing) | Patches project data into a prebuilt engine ROM (`NRGDATA1`) | Nothing — works in the browser |
| Toolchain build (new) | Creates a C project, compiles ARM9/ARM7, links, packs a `.nds` | devkitARM + libnds + ndstool |

## Install the toolchain

```bash
# Windows/macOS/Linux: devkitPro pacman installer, then the DS group
#   https://devkitpro.org/wiki/Getting_Started
sudo dkp-pacman -S nds-dev
export DEVKITPRO=/opt/devkitpro
export DEVKITARM=/opt/devkitpro/devkitARM
make --version && ndstool --help
```

The kit's **existing engines** are built with BlocksDS instead:

```bash
BLOCKSDS=/opt/blocksds/core make -C ds/engine/side2d
```

`node ds/tools/devkit.js doctor` detects all of this (and says what is missing).

## Create, build, validate

```bash
node ds/tools/devkit.js new ../My_DS_Game --title "My DS Game" --gamecode MDSG
cd ../My_DS_Game && make            # or: node ds/tools/devkit.js build .
node ds/tools/devkit.js validate My_DS_Game.nds
```

A new project is written from `ds/platform/nds/template/`:

```
My_DS_Game/
├── Makefile            devkitARM/libnds ARM9 build (GAME_TITLE baked in)
├── project.json        platform, title, game code, toolchain
├── source/main.c       the starter game (libnds: title, A counter, touch readout, START quits)
├── include/            headers (-iquote include)
├── data/               .bin files linked with bin2o
├── assets/             source art; converted binaries land in assets/converted/
├── README.md
└── .gitignore          build/, *.elf, *.nds, .devkit/backups/
```

`source/` is compiled wholesale, so the AI can add `source/player.c` and it is picked up with no build-file
edit — which is what makes `source_create` safe for an autonomous agent.

## ROM inspection and validation (verified)

`kit/nrplatform.js` parses the NDS header and checks both CRCs. The layout was **verified against the 11
engine ROMs in this repository**:

| Field | Offset | Result |
| --- | --- | --- |
| Nintendo logo CRC16 | `0x15C` over `0xC0..0x15B` | 11/11 match |
| Header CRC16 | `0x15E` over `0x000..0x15D` | 11/11 match |
| ARM9 offset/entry/load/size | `0x20/0x24/0x28/0x2C` | in bounds 11/11 |
| ARM7 offset/entry/load/size | `0x30/0x34/0x38/0x3C` | in bounds 11/11 |
| Banner offset | `0x68` | plausible 11/11 |

Notes learned from the real ROMs:

- ndstool stores the logo **encrypted** (`24 FF AE 51 …`), so the plaintext logo is *not* expected; the
  logo CRC over the stored bytes is what must hold.
- BlocksDS writes `####` as the game code and `HOMEBREW` as the title. Validation reports these as
  **warnings**, not errors, because such a ROM still boots.

## Asset conversion

`asset_convert` (and `NRPlatform.ds.convertImage`) turns RGBA pixels into DS graphics:

- 15-bit BGR555 palette (index 0 transparent), 16 colours by default or 256;
- 4bpp tiles (32 bytes per 8×8) or 8bpp (64 bytes);
- a 16-bit tilemap;
- hardware checks reported, not hidden: sides must be multiples of 8, more than 16 colours is reduced to
  the nearest match, more than 1024 tiles is flagged.

```bash
node ds/tools/devkit.js convert ../My_DS_Game --png art/hero.png --out hero
# assets/converted/hero.pal.bin, hero.4bpp.bin, hero.map.bin, hero.json
```

## What is verified, and what is not

| Claim | Status |
| --- | --- |
| Header/CRC parsing against real ROMs | **Verified here** (11/11) |
| Project generation, file editing, workspace sandboxing | **Verified here** (`test_devtools.js`, 46 checks) |
| PNG → palette/tiles/tilemap | **Verified here** (synthetic PNGs in the test) |
| Compiling with devkitARM | **Not run here** — no devkitARM on this machine. `build_project` returns `no-toolchain` plus install steps. The CI job `.github/workflows/devkit.yml` compiles the template on a devkitPro image. |
| Booting the ROM on hardware | **Not run.** |

The Makefile is the documented devkitPro ARM9 build interface (two-pass build into `build/`, `ds_rules`,
`ds_arm9.specs`, `ndstool` for `.nds`). It has not been compiled in this environment; treat the CI build as
the first real compile.

## Next DS steps

1. Add `GRAPHICS`/`AUDIO`/`NITRO` blocks (grit/maxmod/NitroFS) to the template once a project needs them.
2. Set `GAME_CODE` from `project.json` so generated ROMs stop warning about `####`.
3. Route the studio's DS exporters through `nrplatform` so a project folder becomes the source of truth.
4. Add a real two-screen preview in the studio for the same project data.
