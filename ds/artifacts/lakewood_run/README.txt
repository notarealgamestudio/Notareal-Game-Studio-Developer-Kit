LAKEWOOD RUN - one game, five consoles (NOTAREAL Game Studio)
Get to the Quick Mart before close. Three levels (Steilacoom Blvd, Gravelly Lake, South Tacoma Way), story screens, music, extra life per 25 coins.

roms/lakewood_run.gb    Game Boy            -> roms/GB
roms/lakewood_run.gbc   Game Boy Color      -> roms/GBC (colour; also runs on a GB)
roms/lakewood_run.nes   NES                 -> roms/NES
roms/lakewood_run.gba   Game Boy Advance    -> roms/GBA
roms/lakewood_run.sfc   Super Nintendo      -> roms/SFC

source/lakewood_run.json  the game: levels, story, physics, art references (open in the Dev Kit editor and export to any of the five)
source/mini/              engine for GB/GBC/NES/GBA (game.c + one small hardware layer per console)
source/snes/              SNES engine (PVSnesLib C)
Tested in emulators (boot, play, scroll integrity). Not tested on hardware; audio not heard.
