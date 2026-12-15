# ROM pack (15 December 2026): `Notareal_ROMs_all_updated_2026-12-15.zip`

7,642,719 B, md5 `0196bb80`, same `roms/<console>` layout, fresh `README.txt`. Three ROMs changed in this day's pack:

- **Legend of Stevie (DS)** 268,164 B `35562a2a`. New: the second walk-in guardian dungeon, the **Sunken Desert** on
  the south-west plateau (x -140..-100, z 88..132, entrance about (-120, 134), marked DESERT on the slate map),
  built on the same structure as Greenwild Grove: sandstone walls and floor, sand ridges, flanking step pyramids,
  three sword-lit rune stones and two gates, then the **Desert Guardian** boss (320 HP, 20 damage defaults, tunable
  on tune rows 63-64). Restoring it gives +25 maximum HP, a full heal and guardian flag 2; it wakes no memory. The
  Forest rows are now labelled FOREST GUARDIAN HP and FOREST GUARDIAN DAMAGE (rows 61-62); each guardian is worth 5%
  of the journey so the total stays 100. Settings bytes 218/220 keep the desert values; slot byte 84 keeps its three
  rune bits. Also in the ROM: Greenwild Grove, the Forest Guardian and eight memory wisps (`GUARDIANS x/4  MEMORIES
  x/8`), the Anbernic Slate tabs (inventory until Old Man Steve gives the slate, then explored map and four shrine
  locations), the ridable horse at 25% with HORSE UNLOCK % and HORSE SPEED on TUNE, the Notareal title and three save
  slots. Seen in DeSmuME: desert gates block until their runes are lit, the Desert Guardian wakes/slams/takes sword
  damage/is restored, a memory is picked up, the story/map/shrine/tune pages draw, and slot 1 saves and reloads with
  desert calm, forest dormant, desert runes 1/1/1, grove runes 0/0/0, max HP 125 and tuned 330/21 intact (the grove
  checks still pass too). Not verified: the RG DS Plus, sound, real-pad play, the last two guardians, chip saves after
  a restart (this emulator returns no save chip).

- **Tony Soprano Pro Skater - Glorified Crew (DS)** 584,068 B `5f99ec11`. Every gabagool slice was placed at a fixed
  1.15 m height, so Bada Bing's middle slice sat inside its 1.6 m funbox ramp and North Caldwell's second slice inside a
  1.22 m ramp; a slice under a ramp could not be collected, which blocked the ending. A slice now floats 1.15 m above
  the surface under it (ramp, quarter pipe, block) and the placement steps clear of obstacles, props and gaps. The area
  fronts and signs were behind the back wall and the quarter pipe; each level now has its full-width front with a large
  sign above the ramp on the end the skater faces at spawn (NORTH CALDWELL, SATRIALE'S, BADA BING, BARONE SANITATION).
  Seen in DeSmuME: the Bada Bing funbox slice collects (gb_count 0 -> 1), all four signs draw clearly, boot is normal.
  Not verified: the RG DS Plus, sound, a full run to the ending, the other pickups in real play. The N64 file is
  unchanged.
- **ICW Indie Promotion** 2,254,212 B `1bee200b`. New: every wrestler's entrance cuts through four camera shots (stage
  push-in, side ramp dolly, low ringside steps/apron, tight ring shot) with chasing ramp bulbs (red for heels), a
  follow-spot cone and pool, and richer pyro (red strobe, side columns, third-tier taller columns, side jets and falling
  sparks/confetti). Dating adds TALK ABOUT US: four topics (HOW ARE YOU, REALLY? / WHAT ARE WE? / WHAT DO YOU WANT NEXT?
  / TELL ME SOMETHING TRUE), each with three replies, an answer and a closing line. The first morning after dating plays
  a four-beat cutscene (sun through the blinds, the pair in bed, clothes on the floor, two steaming cups); it is stored
  in `club_num` bit 2 so the save keeps its size, and later mornings use the short MORNING wake scene. Not added: the
  requested detailed lapdance at the club (explicit sexual content); the existing private dance is unchanged. Seen in
  DeSmuME on test builds: the entrance shots, lights, pyro and sparks; the 7-row dating list, topics and reply; four
  morning beats, flag 0 -> 4, and the short wake scene on day 3. The earlier 15 December changes are still in it
  (Viper Bros, no road freeze, every person's friendship answers saving). Not verified: the RG DS Plus, sound,
  playing by hand.

Every other file is the earlier pack, byte for byte.
