# Breath of the Wild Handoff 02 (v2) — build status and WP-7.128 look foundation

Added 2026-12-16. This file tracks the owner's `Legend_of_Stevie_Freebuff_Handoff_02_BOTW_Features_DS_v2.md`
against what is really in the ROM. **Honest status: vertical slice / prototype, not a complete game.** Only the
look foundation (WP-7.128) is in this build; the chemistry, camp/combat, cooking, shrine and region/dungeon/ability
milestones of Handoff 02 are still open.

## What is in this build (WP-7.128)

- **Preset table** `ds/engine/stevie3d/source/look_data.h`: 4 times of day (dawn, day, sunset, night) x 5 weathers
  (clear, cloudy, rain, storm, haze) = 20 explicit presets with sky, horizon, sun/moon, cloud, ambient tint, fog
  amount, cloud amount, rain and lightning flags.
- **Sky layers** in `ds/engine/stevie3d/source/main.c`: a camera-centred two-band sky ring with a gradient from
  horizon to sky, a low sun by day and moon at night (two-quad disc with a warm halo), and up to five drifting cloud
  billboards. Geometry stays inside the s16 vertex range (+/-512 m at `SC = 1/64`): sky ring 505 m, sun/moon 490 m,
  clouds 430-455 m. The two mountain ridges were lowered to rolling 0-7 m peaks so the visible sky band is not
  blocked by the 380/480 m wall; the ground still hides their bases.
- **Distance haze and ambient tint:** terrain, mountains, trees and every `qbox_sc` prop/actor mix toward the
  current horizon/fog colour with distance (`look_fog_mix2`); `shade()` applies the preset ambient tint so the whole
  scene follows time and weather. This is manual vertex-colour haze (DS hardware fog is not used).
- **Weather particles:** 14 rain or 24 storm streaks around the camera, 9 pollen motes in clear weather, and a
  lightning flash every 5.5 s in a storm.
- **Wet climbing:** rain and storm make climbs slower and cost more stamina (speed x0.40, 26 stamina/s instead of
  18/s) and show one message: `THE WET SLOPE SLIPS - CLIMBING COSTS MORE`.
- **Live controls on the TUNE page:** row 67 `SKY TIME` (AUTO/DAWN/DAY/SUNSET/NIGHT), row 68 `WEATHER`
  (AUTO/CLEAR/CLOUDY/RAIN/STORM/HAZE), row 69 `FOG AMOUNT` (10-150%). In AUTO, a full day takes 4 minutes and
  weather turns every 45 s with a 2 s crossfade. The right panel header shows the current state (for example
  `NIGHT STORM`), in cyan when wet.
- **Save:** look mode/fog/weather/day phase use slot bytes 86-91; `SV_SLOT` stays 96 and the settings record stays
  224 bytes.

## Verified in DeSmuME (2026-12-16)

- Release ROM `ds/engine/stevie3d/nr_stevie3d.nds` **282,500 B md5
  `776ffdb772cccdb672c2ca8302b8b196`**: boots title, SLOT 1, frame 239 shows blue sky gradient, warm sun square,
  pale cloud and lit terrain (`shots/stevie3d_look_day.png`).
- Temporary test build (night + storm, same code with only the start look changed, not shipped): dark blue sky,
  moon and rain streaks (`shots/stevie3d_look_night_storm.png`).
- Temporary test build (tune reset to row 67, TUNE page): rows 67-69 read `SKY TIME 0 AUTO`,
  `WEATHER 0 AUTO`, `FOG AMOUNT % 100`.
- Temporary test build (night/storm save + pause RETURN TO MENU + slot 1 reload, one RAM run): `NIGHT STORM` before
  and after reload.
- Temporary test build in storm at the cold slope: `DAY STORM`, the wet-climb message, stamina 88 -> 54 while
  climbing in rain (`shots/stevie3d_look_wet_climb.png`).
- Note: `shots/stevie3d_look_night_storm.png` and `shots/stevie3d_look_wet_climb.png` come from those temporary
  hook builds; the shipped ROM contains no test hooks (start position 0/18, tune row 0, auto look).

## Still open from Handoff 02 v2

| Handoff area | State |
| --- | --- |
| Look foundation: time/weather presets, sky, fog/haze, particles, wet climbing | **Done (WP-7.128)** as a first pass; hardware fog, bloom/heat shimmer and richer sky art are not done |
| Elemental chemistry table and reactions (fire/water/ice/lightning/wind) | Not started |
| Camps, enemy camps and expanded combat | Not started (existing husk/brute/archer/guardians remain) |
| Cooking with named ingredients and recipes | Not started (existing herb meals remain) |
| Proper shrine puzzles and rewards | Not started (existing four shrine triggers remain) |
| Full regions, dungeons, abilities, collectibles, enemies, 8-region target | Not started |
| Data files / editor exposure for all new content | Not started; look presets are one C table (`look_data.h`) |
| Face art, new models and reference screenshots | Not started |

Open owner questions still unanswered: the 8 region count/names, own names for currency, dungeons, abilities,
collectibles and enemies, the contextual prompt set, reference screenshots, and face art.

## Not verified

The RG DS Plus, DraStic, real hardware, audio by ear and real-pad play. Cartridge EEPROM save types still report no
chip in DeSmuME here, so save/reload was proven across RAM slots in one run, not across a power-off. The look was
seen only at spawn/day/night/storm in the frames above, not across the full map or in dungeons.
