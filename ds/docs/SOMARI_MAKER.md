# SOMARI MAKER (Notareal Game Studio) - DS level maker with spin-ball physics

A Mario-Maker-3DS-style 2D platformer maker for the DS, with a Sonic-style spin ball: roll, spin dash, slopes, boost pads and **loops you build yourself**.
**Top screen** = level preview while building and the live play screen. **Bottom screen** = the editor.
Engine: `engine/maker2d` (C, BlocksDS, software-framebuffer). Build: `cd engine/maker2d && make`; `node tools/build_somari_maker.js` writes `artifacts/somari_maker/somari_maker.nds`.
Run it on the RG DS Plus in **DraStic** (`roms/NDS`).

## Modes
* **Title -> main menu:** BUILD LEVELS (8 slots), CAMPAIGN (40 generated levels, 8 worlds x 5, level 5 of each world is a boss; levels unlock in order; best time per level), 100 LIVES CHALLENGE (endless random levels, 100 lives, run best + clear rate), CREDITS, MUSIC on/off, hero select.
* **Slots:** BUILD / PLAY / ERASE, EXPORT / IMPORT (writes `<rom>_lvN.nrl` on the SD card, so levels can be shared), mini preview per slot. Saving 4 slots unlocks the second hero.
* **Editor (bottom screen):** toolbar = SETTINGS, PLAY, PLAY-HERE (instant play from the camera, also X), UNDO, REDO (32 steps each; also B / Y), ERASER, HAND (drag to scroll with fling), MOVE (pick up and drop things), ZOOM (16 / 12 / 8 px cells).
  Minimap strip (tap/drag to jump), item bag with 7 tabs: LAND, BLOK, ITEM, FOES, BOSS, GIZM, SPIN. Tap an enemy of the same kind again to give it **wings** (hops).
  After a test play your **route trail** stays on the grid so you can see where you fell.
* **Course settings:** theme (6), art style (8-BIT / CLASSIC / SMOOTH / HD), timer (0 = off), autoscroll (off/slow/medium/fast), length 30-240 tiles, name keyboard.

## Spin physics (the Somari difference)
* **Roll:** hold DOWN while moving: the hero becomes a ball, friction drops to almost nothing, steering is weak, speed cap rises to 0x600 (6 px/frame). Rolling kills enemies (and hurts bosses) on contact; jumping makes you a ball in the air too.
* **Spin dash:** stand still, hold DOWN, tap A repeatedly to rev (louder, bigger charge), release DOWN to launch.
* **Slopes** (SPIN tab, 45 degrees both ways): walkable, you gain speed downhill and lose it uphill, more when rolling. Momentum above top speed bleeds off instead of being clamped.
* **Boost pads:** step on one and you are shot along at 5 px/frame, rolling.
* **Loops:** place a LOOP (4x4 tiles) with its bottom-left cell on a floor. Enter it at speed >= 0x240 (roll or boost) and the hero is carried round the ring; too slow and the entrance pushes you back ("NEED MORE SPEED"); lose speed at the top and you fall off. Loops are scripted rails (not per-pixel terrain collision), the editor marks all 16 cells so erasing any part removes the whole loop.

## Worlds (6) and gimmicks
MEADOW (normal), CAVERN (icy floor), SKY (low gravity), FORTRESS (lava pits + lava fireballs), HAUNT (floaty jump), UNDERWATER (swim: tap A in mid-air, slow fall).
Every world has its own pre-drawn parallax background strip, ground/brick/hard/pipe palette, decor props (bushes, trees, crystals, torches, tombs, dead trees, weeds, coral) and music loop (a 32-step melody + bass per world, plus menu and boss tracks).

## Other pieces
Tiles: ground (autotiled: 16 edge variants), brick, hard, ? blocks (coin / grow / bolt / star, secret contents shown only in the editor), hidden block, note block (bounce), ledge (jump through), pipe (solid, auto top/body), conveyors L/R, spikes, spring, coin, checkpoint (respawn), flame burner (timed), fire bar (rotating), start, goal.
Enemies: walker, shellback, swooper, spiker (all but swooper can have wings); 4 bosses (Hopper, Thrower, Charger, Flamer). Power-ups: Grow, Bolt, Star.
Animated tiles: ? blocks shimmer, coins spin, goal flag waves, conveyors move, boost pads flash.

## Art pipeline (editable)
`python3 tools/gen_maker_art.py` redraws every sprite (167 of them), the six backgrounds, the title logo and 24 palettes (6 themes x 4 styles) into `engine/maker2d/data/{art,pal,sky}.bin` and `source/mk_atlas.h`,
and writes PNG sheets to `library/somari_maker/` (sprites_*.png, background_*.png, logo.png) for inspection. Edit the draw functions in that script and re-run; `make -B` rebuilds the ROM.
The kit-wide readable font (`engine/common/gen_font.py`, bold 5x7 with drop shadow) is shared by all DS engines; N64 engines get it through `w3soft/source/font_data.h`.

## Heroes: your own art
The ROM ships with two **original stand-in** characters ("HERO A" / "HERO B", both with spin-ball art). Somari, Sonichu and other existing characters are not drawn by the kit - put your own art in:
`node tools/build_somari_maker.js --heroA a.png --heroB b.png --nameA NAME --nameB NAME --out somari_maker.nds`
Each PNG is a 64x16 sheet of four 16x16 frames (idle, run 1, run 2, jump), transparent background. With your art the spin ball shows your jump frame flipping fast.

## How it was checked (and what was not)
`tools/makerbot.py` drives the real ROM in DeSmuME (touch + pad): menu navigation, item bag tabs, painting, undo/redo, hand-tool fling scroll, zoom, settings (theme, length, name keyboard), saving 4 slots and the hero-2 unlock,
START / instant-play, boost pad -> roll -> loop rail, spin dash, campaign level 1, challenge with 100 lives, and the per-frame cost (about 65k ticks of the 560k budget in play).
**Not verified:** real hardware / DraStic; audio (silent emulator - the music and effects were never heard); that `<rom>.sav` and the `.nrl` export/import work (DeSmuME has no FAT); slopes and every generated campaign level by an honest bot run (only level 1-1 and a challenge level were played);
an honest boss defeat. **Not built (from the 24-point plan):** pipes that warp to a sub-area, lifts/falling platforms, key + door, 9-frame hero art (MKHR is still 4 frames), pixel-hardware layers (all art is blitted by software from pre-drawn sheets).
