#!/bin/sh
# Hounds: Reloaded build: generate assets, assemble SPC driver and the 65816 ROM.
set -e
cd "$(dirname "$0")"
if [ "$1" = "all" ] || [ ! -f build/audio_data.bin ]; then python3 tools/make_audio.py; fi
if [ "$1" = "all" ] || [ ! -f build/sprites.inc ]; then python3 tools/make_sprites.py; fi
if [ "$1" = "all" ] || [ ! -f build/bg.inc ]; then python3 tools/make_bg.py; fi
if [ "$1" = "all" ] || [ ! -f build/art3d.s ]; then python3 tools/make_art3d.py; fi
if [ "$1" = "all" ] || [ ! -f build/world3d.s ]; then python3 tools/make_world3d.py; fi
if [ "$1" = "all" ] || [ ! -f build/cutscene.s ]; then python3 tools/make_cutscene.py; fi
if [ "$1" = "all" ] || [ ! -f build/heli.s ]; then python3 tools/make_extra.py; fi
if [ "$1" = "all" ] || [ ! -f build/room_files.txt ]; then python3 tools/make_rooms.py; fi
python3 tools/make_splash.py
python3 tools/make_tables.py
python3 tools/make_text.py
python3 tools/asm.py src/spc_driver.s build/spc_driver.bin --cpu spc --base 0x200 --sym build/spc.sym
python3 tools/make_pack.py
python3 tools/make_korean.py
python3 tools/asm.py src/main.s build/hounds_reloaded.sfc --size 0x400000 --sym build/hounds.sym
# second pass: the Korean lookup table sorted by the English strings' final addresses
python3 tools/make_korean.py --sym build/hounds.sym
python3 tools/asm.py src/main.s build/hounds_reloaded.sfc --size 0x400000 --sym build/hounds.sym
