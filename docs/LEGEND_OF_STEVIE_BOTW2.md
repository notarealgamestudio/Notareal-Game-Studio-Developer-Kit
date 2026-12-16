# Breath of the Wild Handoff 02 (v2) — build status, look foundation and cooking

Added 2026-12-16. This file tracks the owner's `Legend_of_Stevie_Freebuff_Handoff_02_BOTW_Features_DS_v2.md`
against what is really in the ROM. **Honest status: vertical slice / prototype, not a complete game.** Two slices
are in this build: the look foundation (WP-7.128) and cooking with named ingredients and recipes (WP-7.129). The
elemental chemistry, camps/expanded combat, proper shrine puzzles, full regions/dungeons/abilities roster,
edit-on-screen data files and face art of Handoff 02 are still open.

## What is in this build (WP-7.129 cooking)

- **Data table** `ds/engine/stevie3d/source/cook_data.h`: six named wild ingredient nodes (`ING_DEF[6]`: MEADOW
  HERB, SUN PEPPER, STOUT SHROOM, STORM BERRY, FROST MINT, HEART BEET, each with colour and world position) and six
  two-ingredient recipes (`REC_DEF[6]`: HEARTY STEW, SPICY SKEWER, STORM TONIC, FROST ELIXIR, EMBER BROTH, TRAIL MIX)
  with heal HP, stamina, bonus hearts (+10 max HP each) and cold guard seconds.
- **Ingredients in the world:** each node is drawn as a coloured plant and picked by walking over it (`PICKED <name>`).
  State is 0 ready in the wild, 1 in the bag, 2 used and regrowing. Used nodes regrow after 60 s.
- **Campfire cooking:** standing within 3.2 m of the campfire cooks the first recipe whose two ingredients are in the
  bag (and whose dish count is under the per-recipe cap of 3). It consumes both ingredients, adds the dish, names it
  (`COOKED HEARTY STEW`), and the inventory page shows the next recipe the fire will cook (`CAMPFIRE: <name>`).
- **Dish effects:** below 35% HP the first stored dish is auto-eaten. HEARTY STEW heals 70 and gives +1 bonus heart
  (max HP +10); SPICY SKEWER heals 35, restores 30 stamina and gives 90 s cold guard; STORM TONIC restores 80 stamina;
  FROST ELIXIR heals 25, restores 40 stamina and gives 60 s cold guard; EMBER BROTH heals 45 and gives 45 s cold
  guard; TRAIL MIX heals 40 and restores 25 stamina. Cold guard blocks the high-altitude cold damage and shows as
  `COLD nS` on the inventory panel.
- **COOK tab:** the bottom-screen tab bar now has seven tabs (INV, MAP, SHRN, LEVEL, TUNE, STORY, COOK). The COOK
  page lists every recipe (name, effect, ingredient pair, dishes held) on the left and the six ingredients with
  their state (READY IN WILD, IN BAG, REGROW nS) on the right. The recipe the campfire will cook next is highlighted
  gold.
- **Save:** ingredient states and dish counts use slot bytes 92-95 (30 bits: 2 bits per ingredient state, 3 bits per
  dish count, max 7 per recipe); `SV_SLOT` stays 96 and the settings record stays 224 bytes. Old saves load with all
  ingredients ready and no dishes.
- **Not yet editable on screen:** recipe names, pairs and effects live in `cook_data.h`; there are no TUNE rows or
  data file for them yet.

## What is in this build (WP-7.128 look foundation)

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

- Release ROM `ds/engine/stevie3d/nr_stevie3d.nds` **284,548 B md5
  `fbd7f84f153ddd4400ac862252b90071`**: boots title (frame 120), SLOT 1, frame 239 shows blue sky gradient, warm sun
  square, pale cloud and lit terrain (`shots/stevie3d_look_day.png`).
- Cooking check `ds/engine/stevie3d/cook_check.py` (release ROM, 30 checks, all pass): new game starts with all
  six ingredients ready and no dishes; walking onto MEADOW HERB and HEART BEET picks them (`PICKED ...`); the
  campfire cooks HEARTY STEW and consumes both; a second pair cooks SPICY SKEWER; pause -> RETURN TO MENU -> slot 1
  reload restores dishes `[1,1,0,0,0,0]` and ingredient states `[2,2,2,0,0,2]`; SELECT reaches the COOK page
  (`shots/stevie3d_cook_page.png`, STORM TONIC highlighted); low HP auto-eats HEARTY STEW (max HP 100 -> 110, HP
  20 -> 100, message `ATE HEARTY STEW: HP +70 HEART +1`) and SPICY SKEWER (cold guard 89.8 s, message
  `ATE SPICY SKEWER: COLD GUARD 90S`, `shots/stevie3d_cook_cold_guard.png`); used ingredients regrow to ready while
  bag ingredients stay in the bag. The script writes positions/state through ELF symbols for teleports and setup;
  pickups, cooking, eating, saving and regrow run through the game's own code. The shipped ROM has no test hooks.
- Look checks from WP-7.128 (release day look `shots/stevie3d_look_day.png`; temporary hook builds, not shipped:
  night/storm `shots/stevie3d_look_night_storm.png`, TUNE rows 67-69, NIGHT STORM save/reload in one RAM run, wet
  climb `shots/stevie3d_look_wet_climb.png`).

## Still open from Handoff 02 v2

| Handoff area | State |
| --- | --- |
| Look foundation: time/weather presets, sky, fog/haze, particles, wet climbing | **Done (WP-7.128)** as a first pass; hardware fog, bloom/heat shimmer and richer sky art are not done |
| Cooking with named ingredients and recipes | **Done (WP-7.129)** as a first pass; recipes are a C table, not yet editable on screen or in a data file |
| Elemental chemistry table and reactions (fire/water/ice/lightning/wind) | Not started |
| Camps, enemy camps and expanded combat | Not started (existing husk/brute/archer/guardians remain) |
| Proper shrine puzzles and rewards | Not started (existing four shrine triggers remain) |
| Full regions, dungeons, abilities, collectibles, enemies, 8-region target | Not started |
| Data files / editor exposure for all new content | Not started; look presets (`look_data.h`) and cooking (`cook_data.h`) are C tables |
| Face art, new models and reference screenshots | Not started |

Open owner questions still unanswered: the 8 region count/names, own names for currency, dungeons, abilities,
collectibles and enemies, the contextual prompt set, reference screenshots, and face art.

## Not verified

The RG DS Plus, DraStic, real hardware, audio by ear and real-pad play. Cartridge EEPROM save types still report no
chip in DeSmuME here, so save/reload was proven across RAM slots in one run, not across a power-off. The look was
seen only at spawn/day/night/storm in the frames above, not across the full map or in dungeons. Cooking was checked
with symbol-assisted teleports and state setup, not by walking the whole plateau by pad; cold guard was checked by
its timer value, not by standing in the cold band for 90 s.
