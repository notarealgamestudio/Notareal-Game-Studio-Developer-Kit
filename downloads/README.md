# ROM pack (15 December 2026): `Notareal_ROMs_all_updated_2026-12-15.zip`

7,657,392 B, md5 `8353228e`, same `roms/<console>` layout, fresh `README.txt`. Three ROMs changed in this day's pack:

- **Legend of Stevie (DS)** 265,092 B `b2ca93c6`. New: the walk-in **Greenwild Grove** dungeon on the north-east
  plateau (x 100..140, z 88..132, marked GROVE on the slate map): sword-lit rune stones open two gates, and the
  **Forest Guardian** boss wakes in the boss room, walks at Ash and slams the ground (the shield blocks it). Fifteen
  light hits restore it for +25 maximum HP, a full heal and memory 6; it stays as a calm stone bloom. **Eight memory
  wisps** from the handoff wait on the plateau; walking to one prints its line and the STORY page shows
  `GUARDIANS 0/4  MEMORIES 0/8`. `GUARDIAN HP` and `GUARDIAN DAMAGE` are rows 61-62 of the TUNE page (default 240/16)
  and saved at settings bytes 214/216; slot bytes 17/80/81 hold memories, guardian and runes. Earlier features remain:
  Anbernic Slate tabs (inventory until Old Man Steve gives the slate, then explored map and four shrine locations),
  ridable horse at 25% with HORSE UNLOCK % and HORSE SPEED on TUNE, Notareal title and three save slots. Seen in
  DeSmuME: gates block until their runes are lit, guardian wakes/slams/takes sword damage/is restored, memory picked
  up, story/map/shrine/tune pages, slot 1 saved and reloaded with guardian, memories, runes, max HP 125 and tuned
  numbers intact. Not verified: the RG DS Plus, sound, real-pad play, the other three guardians, chip saves after a
  restart (this emulator returns no save chip).

- **Tony Soprano Pro Skater - Glorified Crew (DS)** 584,068 B `5f99ec11`. Every gabagool slice was placed at a fixed
  1.15 m height, so Bada Bing's middle slice sat inside its 1.6 m funbox ramp and North Caldwell's second slice inside a
  1.22 m ramp; a slice under a ramp could not be collected, which blocked the ending. A slice now floats 1.15 m above
  the surface under it (ramp, quarter pipe, block) and the placement steps clear of obstacles, props and gaps. The area
  fronts and signs were behind the back wall and the quarter pipe; each level now has its full-width front with a large
  sign above the ramp on the end the skater faces at spawn (NORTH CALDWELL, SATRIALE'S, BADA BING, BARONE SANITATION).
  Seen in DeSmuME: the Bada Bing funbox slice collects (gb_count 0 -> 1), all four signs draw clearly, boot is normal.
  Not verified: the RG DS Plus, sound, a full run to the ending, the other pickups in real play. The N64 file is
  unchanged.
- **ICW Indie Promotion** 2,276,740 B `929955f7`. Viper Bros (arcade cabinet) now has Mario-style bricks and powerups
  and Mario Bros 2 enemies: jumping up under a brick or hitting it with a fireball breaks it; `?` blocks give a Super
  Mushroom (big Viper takes a hit instead of losing a life), Fire Flower (X fireballs), Super Star (temporary
  invincibility), Super Leaf (hold A to glide, X tail spin clears enemies and bricks) and 1-Up Mushroom. Enemies: Shy
  Guy walks, Snifit walks and spits pellets, Ninji hops, Bob-omb lights its fuse when stomped then explodes and clears
  neighbours, and Pidgit flies on a bobbing carpet. Each level guarantees at least five `?` blocks and all five enemy
  kinds. Seen in DeSmuME: head-bump and fireball each smashed a brick, all five `?` blocks gave their powerups, big
  Viper shrank on a hit, all five enemies behaved, and levels 1-8 generated blocks and enemies. The earlier 15 December
  fixes are still in it (no freeze while driving; every person's talk opens answers; friendship saves for all 50 slots).
  Not verified: the RG DS Plus, sound, and playing every level by hand.

Every other file is the earlier pack, byte for byte.
