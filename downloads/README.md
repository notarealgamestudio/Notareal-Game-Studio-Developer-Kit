# ROM pack (15 December 2026): `Notareal_ROMs_all_updated_2026-12-15.zip`

7,623,523 B, md5 `9b8e3c94`, same `roms/<console>` layout, fresh `README.txt`. Two ROMs changed in this day's pack:

- **Tony Soprano Pro Skater - Glorified Crew (DS)** 584,068 B `5f99ec11`. Every gabagool slice was placed at a fixed
  1.15 m height, so Bada Bing's middle slice sat inside its 1.6 m funbox ramp and North Caldwell's second slice inside a
  1.22 m ramp; a slice under a ramp could not be collected, which blocked the ending. A slice now floats 1.15 m above
  the surface under it (ramp, quarter pipe, block) and the placement steps clear of obstacles, props and gaps. The area
  fronts and signs were behind the back wall and the quarter pipe; each level now has its full-width front with a large
  sign above the ramp on the end the skater faces at spawn (NORTH CALDWELL, SATRIALE'S, BADA BING, BARONE SANITATION).
  Seen in DeSmuME: the Bada Bing funbox slice collects (gb_count 0 -> 1), all four signs draw clearly, boot is normal.
  Not verified: the RG DS Plus, sound, a full run to the ending, the other pickups in real play. The N64 file is
  unchanged.
- **ICW Indie Promotion** 2,277,764 B `06111bea` (from the earlier 15 December build). Driving around the towns froze
  the DS because the shared display-list pool (190,000 words) overflowed; the writer now checks the room before every
  word and drops a list that does not fit, and a wrestler first met on the street gets the far body only (the ring
  upgrades the same look to full detail). The drive from Lakewood to Ponyville used 87,272 words after the change
  (over 105,000 before). Many people showed no conversation options: an empty fourth line made a blank page before the
  answers (fixed), and the friendship count of the 15 people with slots 32-50 was never saved because the bound was 32
  instead of 52 (fixed). Seen in DeSmuME: the boot to the menu, the street, the drive to Ponyville, PAT's answers right
  after the third line, and his friendship point saved. Not verified: the RG DS Plus, sound, and every person's talk.

Every other file is the earlier pack, byte for byte.
