# Emulators: what is built in, and what is not

**There is no emulator inside Notareal Game Studio.** Nothing in the program runs a console CPU. What exists is a bridge:
the studio builds a ROM, the desktop launcher writes it to `Notareal_Data/play/`, and it starts an emulator that is
installed on your computer. If none is installed, the studio says so and prints the install steps for that console.

This file exists because the program used to point at it and because "every console has an emulator built in" was not true.

## How to play a game

1. **Export** the game. Every build window now has a **▶ Play in an emulator** button.
2. On a game type with no canvas player (everything except the 2D platformer and the Sigil sequencer), the **Test play**
   button builds the ROM and offers the same button.
3. The launcher picks an emulator for that console from the ones installed, starts it with the ROM, and tells you which
   one it used. With none installed it shows the list below.

**On the owner's Anbernic RG DS Plus** (RK3568, Linux, RetroArch + DraStic) there is nothing to install: copy the build to
the matching folder on the games card — `roms/N64` (`.z64`), `roms/PSX` (`.bin` + `.cue`, open the `.cue`), `roms/SFC`,
`roms/NDS` (open in DraStic), `roms/GB`, `roms/GBA` — and open it in RetroArch. The handheld has no DuckStation, ePSXe or
Windows, so a bare PlayStation `.exe` opens neither there nor on a PC.

The assistant has the same path: the developer tool `emulator_play` takes a ROM path, works out the console from the
extension and opens it. `emulator_list` reports what is installed; `emulator_run` (DS only) plays scripted frames and
saves screenshots.

## What each console can open, and what to install

| Console | Emulators the bridge can use | Install (one of them) |
|---|---|---|
| nds | DeSmuME (headless harness), melonDS (not integrated), RetroArch (libretro cores) | Install RetroArch and the core for the console (snes9x, mgba, gambatte, mesen, mupen64plus_next, swanstation, melonds). |
| snes | Snes9x, Mednafen, RetroArch (libretro cores) | Install Snes9x (Ubuntu/Debian: sudo apt install snes9x-gtk, or the official Snes9x build). |
| gba | mGBA, Mednafen, RetroArch (libretro cores) | Install mGBA (Ubuntu/Debian: sudo apt install mgba-sdl, or the official mGBA build). |
| gbc | mGBA, SameBoy, Mednafen, RetroArch (libretro cores) | Install mGBA (Ubuntu/Debian: sudo apt install mgba-sdl, or the official mGBA build). |
| gb | mGBA, SameBoy, Mednafen, RetroArch (libretro cores) | Install mGBA (Ubuntu/Debian: sudo apt install mgba-sdl, or the official mGBA build). |
| nes | Mesen, FCEUX, Mednafen, RetroArch (libretro cores) | Install Mesen (or FCEUX). |
| n64 | Mupen64Plus, RetroArch (libretro cores) | Install Mupen64Plus (Ubuntu/Debian: sudo apt install mupen64plus-ui-console). |
| psx | RetroArch (PCSX ReARMed, Beetle PSX), DuckStation, Mednafen | Install Mednafen (Ubuntu/Debian: sudo apt install mednafen) or DuckStation. A PlayStation game is a `.bin` + `.cue` pair: open the `.cue`. |
| pc | PC export (browser, not an emulator) | No emulator needed: the PC target is one HTML file. A browser is the player. |

## What the bridge does not do

- It does not ship, download or embed an emulator, a core, a BIOS or a ROM. You install the emulator.
- It cannot screenshot or script input except the DS path (`desmume` through the Python harness). Other adapters launch
  and nothing more.
- It starts a GUI emulator, so it only works in the desktop program (NotarealStudio.exe). A browser copy of the studio
  cannot start a program on your computer.
- Xbox: the PC/Xbox target is an HTML game page, not a ROM; a browser is its player, so there is nothing to launch.
