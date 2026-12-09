# Testing the real ROM

1. Build binjgb (https://github.com/binji/binjgb), then compile the driver against its sources:

       gcc -O2 -I binjgb/src -I binjgb/out tools/rom_test/gbrun.c binjgb/src/memory.c binjgb/src/common.c \
           binjgb/src/joypad.c -o gbrun

2. Run a script: `./gbrun build/game.gb script.txt outdir [save.sav]`. Each script line is one of:
   - `N btns`: hold buttons for N frames (`U D L R A B S` for Start, `E` for Select, `-` for none)
   - `tap X`: press X for 4 frames
   - `shot name`: write `outdir/name.ppm`
   Set GBRUN_WAV=out.wav to record the audio, and use `peek ADDR` (hex) to print a byte of RAM.
3. Jump to a chapter by editing a real save from slot 0:

       python3 tools/rom_test/savedit.py in.sav out.sav chapter=13 card=13 map=14 x=3 y=3 reality=60 flags=4:128

   Then choose Continue on the title screen.
