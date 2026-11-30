# Game Boy Color port of the monster-RPG engine

The engine core in `../source/mon.c` already compiles in its compact layout with `-DNR_SMALL`: the packed
game uses the `NRMDATA1` header (u16 capacity/used/count) and fits in 16 KB, which is what a 32 KB
cartridge can spare. `NRMon.build(P, {small:true})` produces exactly that block and the packer keeps all
151 species, eight towns, sixteen routes, four hidden areas, every trainer and item (only lore and
long battle lines are trimmed).

What is still missing for a `.gbc` file in this checkout is the platform half:

- a tile-and-palette renderer for the GBC's 8 KB of work RAM (a 160x144 8-bit framebuffer does not fit;
  the GBA, DS, N64 and PlayStation ports use the shared `softfb.h` framebuffer, the GBC needs the same
  drawing calls written straight into 2bpp tiles and hardware sprites);
- GBDK-2020 (`lcc`/`sdcc`) and a banked build, because the engine code plus the data block is larger than
  one 16 KB ROM bank.

The sprite-based layout the core expects (8x8 tiles, three text rows of 38 characters, four-shade theme
palettes) is deliberately inside those limits, so this port is a renderer and a build script, not a
rewrite of the game. Until it exists the studio says so instead of exporting an empty ROM.
