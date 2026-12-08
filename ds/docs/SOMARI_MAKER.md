# SOMARI MAKER (Notareal Game Studios) - DS level maker

A Mario-Maker-style 2D platformer maker for the DS. **Top screen** = level preview while building and the live test-play screen.
**Bottom screen** = the editor: tap or drag to paint, drag objects with the hand tool, scroll with the minimap bar or the pad.

Engine: `engine/maker2d` (C, BlocksDS, software-framebuffer, no sprites/tiles hardware). Build: `cd engine/maker2d && make`, then
`node tools/build_somari_maker.js` writes `artifacts/somari_maker/somari_maker.nds`. Run it on the RG DS Plus in **DraStic** (`roms/NDS`).

## What is in it
* 4 world types, each with its own look and one gimmick: **MEADOW** (normal), **CAVERN** (slippery crystal floors), **SKY** (low gravity), **FORTRESS** (lava pits and leaping lava fireballs).
* Tiles: ground, brick (big hero breaks it), hard block, one-way ledge, ? blocks (coin / grow / bolt / star - the editor shows which one, play does not), spikes, spring, coin, goal flag, start.
* Enemies: walker, shellback (stomp -> kickable shell), swooper (flies a sine path), spiker (cannot be stomped).
* 4 bosses, each a different fight: **Hopper** (jumps at you), **Thrower** (lobs rocks), **Charger** (charges, stuns itself on a wall - stomp it then for double damage), **Flamer** (breathes a line of flames). 5 HP each; the goal stays shut until the boss is down.
* Power-ups: Grow (big), Bolt (throw bolts with B/Y), Star (invincible, damages bosses). Hurt chain: bolt -> big -> small -> out.
* 8 save slots (`<rom>.sav` next to the ROM, the same convention as the other kit engines). A slot needs a START and a GOAL to save. Clearing a level from the menu or after a test marks it CLEARED.
* **Unlock:** save levels in 4 slots and the second hero unlocks (banner + jingle), permanently. Hero B runs faster and has a double jump.
* Bottom bar: PLAY, WORLD (cycle the world type), UNDO (tap again for redo), SAVE, MENU. Palette: 23 items incl. ERASER and HAND (move things).

## Heroes: your own art
The ROM ships with two **original stand-in** characters ("HERO A" / "HERO B"). Somari and Sonichu are not drawn by the kit - put your own art in:
`node tools/build_somari_maker.js --heroA somari.png --heroB sonichu.png --nameA SOMARI --nameB SONICHU --out somari_maker.nds`
Each PNG is a 64x16 sheet with four 16x16 frames side by side (idle, run 1, run 2, jump), transparent background. Names show in the menu.

## How it was checked (and what was not)
`tools/makerbot.py` drives the real ROM in DeSmuME: it builds a level by touch (paint, drag, scroll, erase, place enemies and a boss), saves it,
plays it with a pad bot (grow block, pit jump, boss) , builds three more levels in three other worlds, checks the 4-slot unlock, plays them with
hero B, and runs a stomp arena. The game loop is 60 fps in the emulator. **Not verified:** real hardware / DraStic, audio (silent emulator),
that `<rom>.sav` persists (DeSmuME has no FAT, so the file path is untested here; the menu prints NO SD in that case and plays from RAM),
and an honest (no cheat) boss defeat by the bot - it died to the Hopper twice, then was given a star by a RAM poke to exercise boss death and the goal gate.
Level data sizes: 160x12 tiles per level, 3,856 bytes per slot.
