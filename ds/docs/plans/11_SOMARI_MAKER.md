# Somari Maker: 24-point plan (graphics + Mario Maker 3DS feel)

Owner feedback (2026-12-08): the lettering is nearly unreadable, and it is the same in every game. The pre-drawn graphics need to look much better. It should look and work like Mario Maker 3DS.
Rule: the game should work like the 3DS maker, but all characters, logos and art are original. Somari and Sonichu art comes from the owner through the MKHR hero slot.
Status of each point: TODO until it has been built, checked in DeSmuME with screenshots, and noted for Joy.

## A. Lettering (fix once, for every game)
1. **One kit-wide readable font.** Replace the shared 8x8 `font.bin` with a clean, heavy pixel font: 2-pixel strokes, open counters, distinct 0/O, 1/I, 5/S and 8/B, and a real lowercase. It goes in `ds/engine/common/` and every engine's Makefile points at it, so no game ships the old font again.
2. **Text with an outline or shadow everywhere.** `text()` draws a 1px dark outline (or drop shadow) under each glyph, so lettering stays readable over skies, lava and busy tiles.
3. **Two sizes plus a rounded title face.** An 8x8 face for UI and a 12x12 or 16x16 face for headings, banners and button labels. The SOMARI MAKER logo becomes a hand-made pixel logo, not scaled-up font blocks.
4. **Kit guard test.** `test_kit` fails if any DS engine still uses the old font or calls a text function without the outline. Add a Joy entry: "readable text on DS = font + outline + minimum size."

## B. Graphics quality (pre-drawn, not procedural blobs)
5. **Real tile sheets per world.** Replace the rect/disc tiles with 16x16 sprites in 4-6 shade palettes: highlights, shading and edges. Ground uses autotiling (top, sides, corners, inner corners) so platforms look built, not stacked.
6. **Hardware layers.** Move the top screen from a software framebuffer to 2D tile backgrounds plus OAM sprites: BG0 for the HUD, BG1 for the level, BG2 and BG3 for two parallax layers. That gives smooth scrolling at 60 fps, as on the 3DS.
7. **Animated tiles.** ? blocks shimmer, coins spin (4 frames), lava and water flow, springs squash, and torches flicker in the Fortress.
8. **Character animation sets.** Each enemy gets walk (2-4 frames), turn, squash and death frames. Each boss gets idle, attack, hurt and defeat frames. Heroes get idle, walk, run, skid, jump, fall, hurt, grow, shrink and goal-pose frames, and the MKHR sheet grows to match.
9. **Effects.** Stomp puffs, brick shards, coin sparkle, dust when skidding or landing, a star rainbow cycle, boss-hit flash and screen shake, and an iris-out on clear and death.
10. **Polished world backgrounds.** Two parallax layers per world: Meadow hills and clouds, Cavern crystals and drips, Sky cloud banks and sun, Fortress chains, bricks and a lava glow. All are pre-drawn art, not formulas.
11. **Built-in art pipeline.** Ship tile sheets as PNG in the kit library. A build tool turns them into DS tiles and palettes, and the dev kit editor can repaint them, so tiles can be changed without code (AGENTS north star).

## C. Editor that works like Mario Maker 3DS
12. **3DS-style editor layout.** A full-height course view on the touch screen with a row of item icons along the top (about 8 slots you choose), the eraser and undo tools on the side, a play button in the corner, and a menu. No tiny 12px grid: tiles are drawn at 16px with a zoom-out toggle.
13. **Drag to scroll.** Drag on empty space to pan (stylus fling with momentum), and long-press to pick up and move an item. Painting by drag stays for blocks.
14. **Full item picker (the "item bag").** A sheet of every item by category (terrain, blocks, items, enemies, gizmos, bosses). Drag one into the top bar to equip it.
15. **Item combos.** Shake an item to change its variant (walker to winged walker, shell colour, boss form). Drop wings or a grow item on an enemy to make it fly or grow. Stack enemies on each other.
16. **Gizmos and terrain.** Pipes (with sub-area warp), moving and falling platforms, conveyors, note blocks, vines, hidden blocks, slopes, semisolid mushroom ledges, a checkpoint flag, a key and locked door, and burner and fire-bar hazards.
17. **Instant play toggle.** Tap play and the level starts from where the camera is, with the editor view sliding up to the top screen. Stop returns to the same spot, with the hero's route traced as a dotted path like the 3DS ghost trail.
18. **Undo and eraser tools with character.** Multi-step undo (32 steps), a whole-level reset by a held button, and sound and animation on every placement: pop, place and drag sounds, plus items bouncing when they land.

## D. Game styles and course settings
19. **Four game styles, separate from themes.** Four original art styles (8-bit, 16-bit chunky, 16-bit smooth and "HD" high-colour) that change the hero's moveset slightly (wall-jump and spin in the later styles). Each can be combined with 6 themes: overworld, underground, castle, airship, ghost house and underwater. This is the 3DS style x theme grid, with original art.
20. **Course settings.** Timer, autoscroll speed, level length (up to 240 columns), course name typed on a touch keyboard, and a sub-area for each level reached by pipe.

## E. Play modes and progression
21. **Built-in campaign.** About 40 premade original levels (the "10 Somari Challenge" / "Super Somari Challenge" equivalent) that unlock new items and the bosses as you clear them, so a new player learns the tools.
22. **Random challenge mode.** Play your saved levels in a row with 100 lives and a shuffle (the 100-Mario-Challenge idea), plus clear rates and a best time per slot.
23. **Sharing between consoles.** Export a level as a code or a small file on the SD card, and import levels from the dev kit editor. The kit's PC editor can open and edit `.sav` slots.

## F. Sound and finish
24. **Sound and music that react.** A theme song per style x theme, played on the kit's PSG and sample music engine, with the bounce and dance edit-mode variant, item sounds, a jingle for clear and boss music. Finish with a title screen, a credits screen and a hardware test pass on the RG DS Plus in DraStic.

## Order of work
Points 1-4 come first because they fix every game. Then 5-6 and 12-13, which carry most of the look and feel. Then 7-11, 14-18, 19-20, 21-24. Each step is checked with screenshots and `tools/makerbot.py`, gets a Joy entry, and is pushed.


## Inspiration besides Mario Maker (owner, 2026-12-08)
Owner pointed to the Internet Archive item `somari_202508` as the other inspiration. The page itself needs JavaScript and could not be read here, so this is from public write-ups of Somari
(Hummer Team, 1994 unlicensed NES port of Sonic the Hedgehog with Mario as the hero): Sonic-style speed and momentum, slopes and loops, springs, rings, Green Hill style zones, with Mario's look.
So "Somari Maker" is Mario Maker's make-and-play editor plus Somari's speed-platforming feel. Maker2d today has Mario-style physics only; a momentum/slope/spring/ring mode is not built yet
(candidate follow-up work package, needs the owner's list of what in the archive build he wants).

Second hero (owner, 2026-12-08): the owner named the fan character Sonichu (archive item `tapas-io-303865-sonichu-aplus`, sonichu.com) as the inspiration for the other hero. I did not open those pages.
Rule for the build: the second hero is an ORIGINAL character in that spirit (a fast, electric, mashup-style hero with their own name, look and moves). The existing character's art, name and design are not copied into the ROM.
Open question for the owner: what the new hero's name and look are (he decides; Joy must not invent or rename). Until then the slot stays unbuilt.

Owner clarification (2026-12-08): borrow as much as possible from the inspirations while keeping a unique look. Tool added: `inspiration_check` (`kit/nrinspire.js`): ideas (premise, personality, moveset, mood, speed feel, story beats) are borrowed freely; the look (name, palette, face, emblem, tail, ears, outfit) must be the owner's own and measurably different from the reference. Joy reports what is too close or missing and never invents the name or look.
