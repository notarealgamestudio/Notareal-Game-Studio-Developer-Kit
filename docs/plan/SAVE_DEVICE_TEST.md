# Save test on the RG DS Plus (needed for WP-7.5)

Why: the DS skate game froze all input when it called `fatInitDefault()` (the SD card setup) with the kit's own ARM7. Somari Maker,
Moonlight Holler DS and Cosmos Keeper call the same function at boot, so they may have the same freeze. DeSmuME has no SD card here,
so only the real device can show it. **No one has confirmed any DS save on the handheld.**

Please test on the handheld (DraStic), and tell Claude or Freebuff the result for each line:
1. Somari Maker: boots to the menu? Do the buttons and touch work? Build one level, quit, start again: is the level still there?
2. Moonlight Holler DS: boots? Buttons work? Save, quit, start again: does Continue exist?
3. Cosmos Keeper Stage 1: same.
4. Tony Soprano Pro Skater (the normal ROM in `roms/NDS`): it now saves on its own. Finish a run, then start the game
   again: does the career come back (best score on STATS + RECORDS, progress at the title)? The save goes to the cart's
   save chip first and to `<rom>.sav` / `/glorified_crew.sav` only if there is no chip. If the STATS page says
   `(NOT SAVED)`, neither medium answered: say so, and name the core you used.
Write down which DraStic setting you used for save files, and whether a `.sav` file appeared next to the ROM.

What the agents do with the answer: the skate freeze was the DLDI driver being handed to the kit's own ARM7; the skate game now
keeps its career on the cart's save chip and only falls back to FAT in ARM9 mode. If 1-3 freeze, give those engines the same two-medium
save path (`ds/engine/skate3d/source/skate3d.c`, `skate_save_open` and `sv_save`).
