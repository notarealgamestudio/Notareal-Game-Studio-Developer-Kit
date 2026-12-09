# Save test on the RG DS Plus (needed for WP-7.5)

Why: the DS skate game froze all input when it called `fatInitDefault()` (the SD card setup) with the kit's own ARM7. Somari Maker,
Moonlight Holler DS and Cosmos Keeper call the same function at boot, so they may have the same freeze. DeSmuME has no SD card here,
so only the real device can show it. **No one has confirmed any DS save on the handheld.**

Please test on the handheld (DraStic), and tell Claude or Freebuff the result for each line:
1. Somari Maker: boots to the menu? Do the buttons and touch work? Build one level, quit, start again: is the level still there?
2. Moonlight Holler DS: boots? Buttons work? Save, quit, start again: does Continue exist?
3. Cosmos Keeper Stage 1: same.
4. Tony Soprano Pro Skater - SAVE TEST (grab it from `roms/NDS`): does the title screen take buttons? Press START, finish
   a run, then start the game again: does the career come back? A `.sav` on the card means it works. If the title
   screen ignores every button, the save path is still broken: play the normal ROM instead, nothing is lost.
Write down which DraStic setting you used for save files, and whether a `.sav` file appeared next to the ROM.

What the agents do with the answer: if any of 1-3 freeze, the fix is a save path through the ARM7 mailbox or a cartridge-style
backup instead of FAT; if they work, the skate freeze was specific to that engine and its save can be turned on and tested the same way.
