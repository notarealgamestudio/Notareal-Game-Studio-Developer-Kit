# Breath of the Wild Handoff 02 (v2) — build status, regions/tokens/spin, enemy camps, shrine puzzles, elemental chemistry, cooking and look

Added 2026-12-16. This file tracks the owner's `Legend_of_Stevie_Freebuff_Handoff_02_BOTW_Features_DS_v2.md`
against what is really in the ROM. **Honest status: vertical slice / prototype, not a complete game.** Eight slices
are in this build: the look foundation (WP-7.128), cooking with named ingredients and recipes (WP-7.129),
elemental chemistry with charge stones and reactions (WP-7.130), shrine glyph-lock puzzles (WP-7.131), enemy
camps with linked guards and reward chests (WP-7.132), eight named regions with tokens and the spin attack
(WP-7.133), live TUNE rows for the new content (WP-7.134) and pixel face art for Ash, Stevie and Old Man Steve
(WP-7.135). WP-7.136 adds the Zelda-style story structure: the Hollow King villain, four acts, an opening call
card, a midpoint twist, a final boss and ending, deeper Steve/Stevie dialogue, story-tied missions and saved story
flags. WP-7.137 adds the DS visual comparison and pre-rendered graphics pass: painted title art, a pre-rendered
UI background and 16 item icons, seven terrain tiles with biome tints, textured tree/cloud/sun/moon sprites, and
hit sparks, screen shake and hit-stop for sword hits. WP-7.164 adds the DS look hardware (toon table and hardware
lights, tinted edge marking, hardware fog, low-poly face-textured hero models) and an L+R polygon/vertex/FPS
counter overlay for device testing. Expanded combat, dungeons/other abilities, full edit-on-screen data files,
ROM data blocks and a 2D sky/mountain layer are still open.

**NOTAREAL logo at start:** every game made opens on the NOTAREAL logo (owner rule, 2026-12-23; it replaces the
earlier no-boot-film rule). This build has no logo screen yet: it goes straight to the painted title (the old logo
splash was replaced by the painted title art in WP-7.137). Task WP-7.165 tracks adding the logo.

## What is in this build (WP-7.164 DS look hardware and device counter overlay)

- **Toon table and hardware lights:** `look_set_toon()` fills a 32-entry `toon_tab` (3 bands: shadow 17/31, mid 25/31,
  light = the preset ambient tint) and uploads it with `glSetToonTable`; two hardware lights `glLight(0..1)` are set
  there too. The time/weather presets now drive the toon ramps (day bright, night/storm tinted), so `shade()` is a
  plain face factor and no longer carries the ambient tint.
- **Characters:** the hero boxes are replaced by `draw_person()`: a 6-12 sided head, torso, limbs, boots, hair (or
  Stevie's red ponytail), shield, paraglider wing and Old Man Steve's robe and staff; about 300 triangles for Ash.
  Each character has a 32x32 face texture (`tex_face_ash/stevie/steve.bin`) drawn as a card on the front of the
  head. Because DS toon shading multiplies the toon band by the texel colour, the body binds a 64x64 colour swatch
  atlas (`tex_actor.bin`) and uses a white/dark material so the hardware lights pick the band.
- **Edge marking:** `GL_OUTLINE` is on; outline colours 0-7 are dark preset-tinted ink, colour 1 is a warm ink for the
  player (`POLY_ID 9`) and colour 2 a violet ink for the Hollow King (`POLY_ID 20`). Terrain/props id 1/3, trees 2,
  ghost 6.
- **Hardware fog:** `glFogShift(4); glFogOffset(50);` and a reversed density table (0 at index 31, rising toward
  index 0 with the preset fog amount) make the near terrain clear and the far ridge fade to the horizon colour.
  The old manual vertex haze stays as a second layer.
- **AA not enabled:** libnds notes `GL_ANTIALIAS` conflicts with edge marking and costs fill rate; the code keeps it
  off (the old frame-trig fix also warns against it).
- **Device counter overlay:** hold **L + R** during play to toggle `P#### V#### F##` (polygons, vertices, FPS x10) at
  the top-left of the top screen. Drawn with 8x8 OAM sprites (96 font tiles in `SPRITE_GFX`, white with black
  shadow) over `MODE_0_3D | DISPLAY_SPR_ACTIVE`; a rising-edge chord test avoids the emulator frame jitter.
- **Frame budget:** at spawn the counter reads `P1493 V5452` (budget 2048 / 6144), so the model fits the DS budget.
- **Check:** `ds/engine/stevie3d/gfx_check.py` passes (all 23 checks) on the rebuilt ROM; shots
  `shots/stevie3d_wp164_overlay.png` (counter over play), `shots/stevie3d_wp164_hero.png` (zoomed hero) and the
  refreshed `shots/gfx_*.png`.
- **Not verified:** RG DS Plus, DraStic, real hardware frame pacing/sound; the overlay FPS number is the headless
  DeSmuME measurement, not a handheld measurement.

## What is in this build (WP-7.136 story structure and eight improvements)

- **Review:** `docs/LEGEND_OF_STEVIE_STORY_REVIEW.md` compares the storyline structure of every main Zelda game
  with Legend of Stevie and lists the eight improvements.
- **Data table** `ds/engine/stevie3d/source/story_data.h`: four act names, three opening card lines, five ending
  lines, the villain name `THE HOLLOW KING` and the north ring position `(0, -60)`.
- **Villain and boss:** the Hollow King wakes at the midpoint, darkens the sky, waits in the north ring, chases
  Ash, slams the ground and answers the sword. He has a 3D model, a bottom-screen health bar and live TUNE rows 81
  (`HOLLOW KING HP`, default 300) and 82 (`HOLLOW KING DAMAGE`, default 20).
- **Opening card:** a three-line call-to-adventure card shows at the start of a new game, auto-fades after seven
  seconds, sets the intro flag and does not block movement or the talk box.
- **Midpoint twist:** finishing Ash's four missions unlocks Stevie, wakes the Hollow King and shows
  `THE HOLLOW KING WAKES - THE SKY DARKENS`.
- **Ending and post-game:** defeating the Hollow King starts five ending pages (A or tap to advance), then returns
  to play in `ACT 4: PEACE`; the slot card shows `PEACE`.
- **Story-tied missions:** after the guardians the mission list asks for the eight region tokens, Stevie's
  memories and the Hollow King; the gold beacon and map marker follow the same order.
- **Deeper dialogue:** Old Man Steve has eight lines and ghost Stevie has eight hints plus five love lines.
- **Save:** new `SLT6` slot magic stores story flags in the upper bits of `maxhp`/`hp` and the two boss numbers in
  the upper bits of `staminaMax`/`hp`; old `SLT5` saves still load.
- **Check:** `ds/engine/stevie3d/story_check.py` passes in DeSmuME; shots `shots/story_intro.png`,
  `story_midpoint.png`, `story_page.png`, `story_boss.png`, `story_ending.png`, `story_slots_peace.png`.

## What is in this build (WP-7.137 pre-rendered graphics and gameplay feel)

- **Review:** `docs/LEGEND_OF_STEVIE_GRAPHICS_REVIEW.md` compares our screenshots with the DS Zelda titles
  (Phantom Hourglass, Spirit Tracks) and lists the graphics and gameplay decisions.
- **Generator:** `ds/engine/stevie3d/gen_assets.py` writes 16-bit RGB555 assets to `ds/engine/stevie3d/data/`:
  `tex_grass/sand/snow/stone/ash/rock/wood.bin` (64x64), `tex_tree/cloud.bin` (64x64 alpha),
  `tex_sun/moon.bin` (32x32 alpha), `title.bin` (256x192), `ui_bg.bin` (256x192) and `icons.bin` (16 icons,
  16x16 alpha).
- **Terrain:** `terrain_tex_for()` binds a tile per 24 m sector (dungeon/Starfall stone, high snow above 30 m,
  desert sand, ashen wilds ash, default grass); `terrain_tint()` keeps sand, ash, stone and snow neutral so the
  pre-rendered colours show.
- **Sprites:** `draw_trees()` draws textured pine billboards, `draw_clouds()` draws textured cloud billboards,
  `draw_sky()` draws the textured sun and moon.
- **UI:** `draw_title()` uses `title_bin`; `draw_ui_bg()` uses `ui_bg_bin` on every page; `draw_icon()` draws
  the pre-rendered icons in the inventory rows.
- **Feel:** `hit_foe()`, `hit_guardian()` and `hit_hollow()` start hit-stop, screen shake and hit sparks;
  `draw_sparks()` draws six bright quads and `render()` applies the camera shake.
- **Check:** `ds/engine/stevie3d/gfx_check.py` passes in DeSmuME; shots `shots/gfx_title.png`,
  `gfx_spawn.png`, `gfx_desert.png`, `gfx_ash.png`, `gfx_stone.png`, `gfx_snow.png`, `gfx_boss.png`,
  `gfx_inventory.png`, `gfx_story_page.png`.

## What is in this build (WP-7.135 pixel face art)

- **Data table** `ds/engine/stevie3d/source/face_data.h`: `FACE_DEF[3]` holds three 16 x 16 pixel faces (ASH, STEVIE,
  OLD MAN STEVE). Each face is 16 row strings (`.` = clear, `0`..`7` = palette index) plus an 8-colour RGB15 palette,
  so the art is editable by changing rows or colours. `draw_face()` in `main.c` draws each run of one colour as one
  solid rect on the bottom screen.
- **Title screen:** Ash's face (left) and Stevie's face (right) are drawn in gold frames beside the title text.
- **Slot cards:** every save slot card shows the matching face: Ash for an Ash slot or an empty slot, Stevie for a
  Stevie slot. Text moves right to make room for the 16 x 16 face.
- **Talk line:** the talk box shows Old Man Steve's white hair and beard face when talking to him, and Stevie's
  auburn hair face when talking to the ghost. The line wraps in the remaining width.
- **Reference shots:** `shots/stevie3d_face_title.png`, `stevie3d_face_slots_empty.png`,
  `stevie3d_face_slots_stevie.png`, `stevie3d_face_talk_steve.png`, `stevie3d_face_talk_ghost.png` and the
  hand-built pixel reference sheet `stevie3d_face_reference.png` (rendered from `face_data.h`, not a photo).
- **Not 3D models:** the faces are 2D bottom-screen art; the 3D characters keep their existing block models.

## What is in this build (WP-7.134 TUNE rows for new content)

- **New TUNE rows:** the TUNE page now has live rows for the new content. `COOK TIME SEC` (0.5-4.0 s, step 0.5,
  default 2.0), `REGROW TIME SEC` (10-80 s, step 10, default 60), `DISH CAP PER RECIPE` (1-4, default 3),
  `FIRE STATUS SEC` (1-8, default 4), `WATER STATUS SEC` (1-8, default 6), `ICE STATUS SEC` (1-8, default 3),
  `SHOCK STATUS SEC` (1-8, default 3), `WIND STATUS SEC` (1-8, default 3), `BURN DAMAGE PER SEC` (1-8, default 4),
  `SHRINE STAMINA +` (5-100, step 5, default 25), `SHRINE GLYPHS NEEDED` (1-3, default 3) and `CAMP CHEST MAX HP`
  (5-40, step 5, default 20). Row numbers 69-80 (`TUNE_N` is now 81).
- **Live values:** each row writes the variable the game reads on the next frame: `cookTime`, `ingRegrow`, `dishCap`,
  `chemT[1..5]` (replaces the old `CHEM_T` reads in `chem_apply`), `chemBurnDps` (replaces `CHEM_BURN_DPS` in
  `foe_update`), `shrineStamina`, `shrineNeed` and `campReward`. B resets a row to its default.
- **Save:** the new values pack into 29 spare slot bits plus a flag bit: slot byte 24 (8 bits), upper bits of look
  bytes 86/87/89 (15 bits), byte 80 bit 7, byte 84 bit 7, byte 85 bits 6-7, `ingPack` bits 30-31 and byte 91 bits
  5-7. The flag (byte 91 bit 7) tells new saves from old saves; old saves load all defaults. `SV_SLOT` stays 96 and
  the settings record stays 224 bytes.
- **Still C tables:** the data tables themselves (`look_data.h`, `cook_data.h`, `chem_data.h`, `shrine_data.h`,
  `camp_data.h`, `region_data.h`) are not yet editable on screen; only these live numbers are.

## What is in this build (WP-7.133 regions, tokens and spin attack)

- **Data table** `ds/engine/stevie3d/source/region_data.h`: `REGION_DEF[8]` names the eight regions and places one
  token in each. The plateau is a 4 x 2 grid: 96 m columns across x -192..192 and two 192 m rows (north z >= 0,
  south z < 0). North row: SUNKEN DESERT, WHISPER GROVE, PLATEAU HEART, GREENWILD GROVE. South row: ASHEN WILDS,
  TOWER HILLS, SOUTH FIELDS, STARFALL SPIRE.
- **Discovery banner:** entering a region shows `REGION: <NAME> - DISCOVERED` on first entry (and `REGION: <NAME>`
  on later entries) and sets its bit in `regionMask`. Spawn (0,18) is in PLATEAU HEART.
- **Tokens:** each region has one floating gold token (two crossed quads, drawn within 26 m). Walking within 1.8 m
  collects it (`REGION TOKEN n/8: <REGION>`). The eighth token shows `TOKEN 8/8 - SPIN ATTACK UNLOCKED (HOLD A)`
  and sets `spinUnlocked`.
- **Spin attack:** with the spin unlocked, holding A for 0.55 s starts a 360-degree spin (`swHeavy == 2`, 0.55 s,
  35 stamina, 2 sword wear). It hits every foe within 3.6 m for heavy damage (36), lights shrine glyphs and runes
  within reach and hits guardians around Ash, ignoring facing. Before unlock the same hold is the normal heavy swing.
- **Map readout:** the MAP page shows the current region name, `REGIONS x/8`, `TOKENS y/8`, region boundary lines
  and gold markers for uncollected tokens.
- **Save:** discovered regions use slot byte 19 and collected tokens use slot byte 25 (both were unused high bytes of
  `dur` and `dish_total`; old saves load 0). `spinUnlocked` is derived from all 8 token bits. `SV_SLOT` stays 96,
  settings stay 224 bytes.
- **Not yet editable on screen:** region names, token positions and the spin time live in `region_data.h` /
  `spinTime`; the TUNE page does not edit them yet.

## What is in this build (WP-7.132 enemy camps)

- **Data table** `ds/engine/stevie3d/source/camp_data.h`: `CAMP_DEF[3]` gives each camp a name, centre and two guard
  kinds from the existing enemy kinds (SOUTH CAMP 60,-20 husk+archer; WEST CAMP -70,-10 husk+brute; NORTH CAMP 70,60
  archer+brute), `CAMP_POST[2][3][2]` patrol offsets, `CAMP_WAKE` 10 m and the tent, fire and chest offsets.
- **Linked camp aggro:** walking within 10 m of an uncleared camp wakes both guards together (`<CAMP> ALERT - GUARDS
  WAKE`). Camp guards are extra entries in the `foe` array (`FOE_ALL = FOE_N + CAMP_N * CAMP_GUARDS` = 9) and use the
  same state machine, sword hits, shield parry and chemistry reactions as the three plateau foes. Far camp guards skip
  their update so they cost no frame time.
- **Camp clear and chest:** a camp is cleared when both of its guards are down (`<CAMP> CLEARED - OPEN ITS CHEST`).
  Cleared camps stay cleared and their guards do not respawn. The camp chest refuses a swing before the clear (`CAMP
  CHEST IS LOCKED - CLEAR THE CAMP`); after the clear a sword swing opens it once for `campReward` max HP (default
  +20, `<CAMP> CHEST: MAX HP +20`).
- **Props:** each camp draws a tent, a camp fire and a reward chest (lid stands up when opened) within 26 m.
- **Save:** camp cleared flags use slot byte 80 bits 4-6; camp chest opened flags use byte 81 bits 6-7 (camps 1-2) and
  byte 84 bit 6 (camp 3). `SV_SLOT` stays 96 and settings stay 224 bytes. Old saves load all camps uncleared.
- **Not yet editable on screen:** camp positions, guard kinds and reward live in `camp_data.h` / `campReward`; the
  TUNE row for the camp reward comes with WP-7.134.

## What is in this build (WP-7.131 shrine puzzles)

- **Data table** `ds/engine/stevie3d/source/shrine_data.h`: `SHRINE_PUZ[4]` gives each shrine three glyphs as an
  offset from the pad and a required element (`0` = any sword hit, otherwise `ELEM_FIRE`, `ELEM_WATER`, `ELEM_ICE`,
  `ELEM_SHOCK`, `ELEM_WIND` from `chem_data.h`). Shrine 1 PLATEAU: any/any/any. Shrine 2 GROVE: FIRE/any/any.
  Shrine 3 RIDGE: FIRE/ICE/any. Shrine 4 EAST: FIRE/WATER/ICE.
- **Glyph lock:** each glyph is drawn as two crossed coloured quads (colour = required element, orange = any; teal
  when lit) with a small lit base. A sword swing near an unlit glyph turns toward it (aim assist) and lights it if
  the sword element matches the requirement; otherwise it shows `GLYPH NEEDS <ELEMENT> SWORD`. Progress shows
  `SHRINE n GLYPH x/3 LIT`, and all needed glyphs show `SHRINE PUZZLE SOLVED - STEP ON THE PAD`.
- **Sealed pad and vessel:** standing on a shrine pad with too few glyphs lit shows
  `SHRINE n SEALED - LIGHT ITS GLYPHS` and does not clear it. With enough glyphs lit, stepping on the pad clears the
  shrine and adds `shrineStamina` (default +25) to maximum stamina and refills it. The SHRN page shows
  `OPEN <dist>M <dir> G<lit>/<needed>` for open shrines.
- **TUNE rows:** `SHRINE STAMINA +` (5-100, step 5, default 25) and `SHRINE GLYPHS NEEDED` (1-3, default 3). They
  change the live values at once and save in the slot.
- **Save:** glyph progress, `shrineStamina` and `shrineNeed` use spare bits in slot bytes 12-16 and 81/84/85
  (shrine 1 glyphs in byte 16 bits 4-6; shrine 2/3/4 glyphs in bytes 81/84/85 bits 3-5; glyph count code in byte 13
  bits 6-7; stamina index in byte 12 bit 7, byte 14 bit 7, byte 15 bits 6-7 and byte 16 bit 7). Old saves load 3
  glyphs needed and +25 stamina. `SV_SLOT` stays 96 and the settings record stays 224 bytes.
- **Not yet editable on screen:** glyph offsets and required elements live in `shrine_data.h`; the two TUNE rows
  cover the reward size and glyph count only.

## What is in this build (WP-7.130 elemental chemistry)

- **Data table** `ds/engine/stevie3d/source/chem_data.h`: five elements (`ELEM_NONE`, `ELEM_FIRE`, `ELEM_WATER`,
  `ELEM_ICE`, `ELEM_SHOCK`, `ELEM_WIND`) with display names, short names, RGB15 colours, status durations
  (`CHEM_T`: fire 4 s, water 6 s, ice 3 s, shock 3 s, wind 3 s), burn damage `CHEM_BURN_DPS` 4/s, five charge stone
  positions (`CHEM_NODE_DEF`: FIRE -24,6; WATER 34,8; ICE -40,22; LIGHTNING 40,30; WIND 4,48) and a 6x6 reaction
  table `CHEM_REACT[carried][incoming]` of `ChemReact { name, kind, dmg, radius, elem, elemT }`.
- **Charge stones:** each is a 1.6 m tall stone pillar (dark base, grey pillar, bobbing coloured crystal and bright
  tip, plus a coloured ring while charged). Walking within 1.6 m of a stone sets `swordElem` to its element and shows
  `SWORD CHARGED: <NAME>`. The inventory panel lists `SWORD <SHORT>` (`-`, FIRE, WATER, ICE, SHOCK, WIND) and the
  sword blade is tinted by the element.
- **Elemental hits:** a sword hit on a foe that carries no element (or no reaction) sticks the incoming element for its
  `CHEM_T` seconds: FIRE burns 4 damage/s for 4 s (`HUSK IGNITES`), WATER soaks for 6 s (`HUSK IS SOAKED`), ICE freezes
  the foe solid for 3 s (`FROZEN SOLID`: it cannot move or attack and takes +50% sword damage), LIGHTNING and WIND
  attach for 3 s. Foes tint toward their attached element colour.
- **Reactions:** a hit on a foe that already carries an element looks up `CHEM_REACT[carried][incoming]`. Kinds are
  `RX_NONE` (replace status), `RX_STEAM` (damage primary and half to foes within radius), `RX_CHAIN` (same shape for
  CHAIN SHOCK), `RX_SPREAD` (damage and apply element to every foe within radius), `RX_FREEZE` (damage and freeze),
  `RX_SHATTER` (extra damage to primary), `RX_MELT` (damage and clear old element), `RX_BLOWOUT` (small damage,
  knock back, clear old element). Named reactions in the table: STEAM BURST (fire+water), THE ICE MELTS (fire+ice),
  FLAME SHOCK (fire+lightning), WILDFIRE (fire+wind, 22 dmg, 8 m, sets FIRE 5 s), FROZEN SOLID (water+ice),
  CHAIN SHOCK (water+lightning, 30 dmg, 8 m, half damage to others in 8 m), BLOWN DRY (water+wind), ICE SHATTERS
  (ice+lightning), FROST GALE (ice+wind, 14 dmg, 5 m, sets ICE 4 s), STATIC BURST (lightning+fire), GALE SHOCK
  (lightning+wind).
- **Weather combo:** `look_is_wet()` (rain or storm) makes a foe with no carried element count as carrying WATER,
  so a LIGHTNING sword hit fires CHAIN SHOCK on every wet foe (rain links nearby foes) and a FIRE sword hit fires
  STEAM BURST.
- **Status ticks:** `foe_update` runs the burn damage over time (with `foe_kill_check` for kills), counts status time
  down and returns early while a foe is frozen so it stays still; frozen foes take x1.5 sword damage in `hit_foe`.
- **Save:** `swordElem` is saved in slot byte 15 (`f3`) bits 3-5; values above 5 load as 0. `SV_SLOT` stays 96 and
  the settings record stays 224 bytes. Slot bytes 92-95 stay the WP-7.129 ingredient/dish packing.
- **Not yet editable on screen:** stone positions, reaction rows and durations live in `chem_data.h`; there are no
  TUNE rows or data file for them yet. Fire spreading on grass, melting ice blocks and metal-weapon lightning are not
  built; only the sword element, foe statuses and rain wetness are in this slice.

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

- Release ROM `ds/engine/stevie3d/nr_stevie3d.nds` **294,788 B md5
  `5a84d4a458ce82d4e20971d63ad0d26a`**: boots title (frame 120), SLOT 1, day look frame 239 (blue sky gradient, warm
  sun square, pale cloud and lit terrain, `shots/stevie3d_look_day.png`).
- Face check `ds/engine/stevie3d/face_check.py` (release ROM, all checks pass): boot title shows Ash and Stevie faces
  (brown and auburn hair pixels in their gold frames); the slot picker draws Ash faces on empty cards; starting a new
  game puts Ash beside Old Man Steve (`talkKind` 2) and the talk box draws his white hair/beard and blue robe face;
  moving near the ghost (`ghostStage` 1) opens Stevie talk (`talkKind` 1) and the talk box draws her auburn hair face;
  saving the run as Stevie and returning to the slot picker draws the Stevie face on slot 1 and the Ash face on empty
  slot 2, with no Ash hair on the Stevie card (`shots/stevie3d_face_title.png`, `stevie3d_face_slots_empty.png`,
  `stevie3d_face_slots_stevie.png`, `stevie3d_face_talk_steve.png`, `stevie3d_face_talk_ghost.png`,
  `stevie3d_face_reference.png`). The script reads bottom-screen pixels from emulator screenshots and sets ghost/hero
  state through ELF symbols for setup; title, slot cards, talk box and save run through the game. The shipped ROM has
  no test hooks. Regressions on the same ROM: `tune_check.py` 38/38, `cook_check.py` 29/29, `chem_check.py` 34/34,
  `shrine_check.py` 36/36, `camp_check.py` 27/27 and `region_check.py` 50/50 pass.
- TUNE check `ds/engine/stevie3d/tune_check.py` (release ROM, all checks pass): new game defaults (cook 2.0 s,
  regrow 60 s, dish cap 3, burn 4 dps, camp reward +20); SELECT reaches TUNE; every new row changes its live value
  on the next frame (cook 2.5, regrow 50, dish cap 2, fire 5, water 5, ice 4, shock 2, wind 4, burn 5, camp 25,
  shrine stamina 30, glyphs needed 2); tuned values set to cook 4.0 s, regrow 80 s, dish cap 4, timers 8/7/6/5/4,
  burn 7 dps, camp +35, shrine +30 and 2 glyphs; the campfire sets `brewT` 4.0 s and cooks HEARTY STEW; a fire hit
  leaves a 7.7 s burn and 7 dps ticks hp 82 -> 76; a cleared camp chest grants +35 max HP; 2 lit glyphs clear shrine
  1 for +30 stamina; save/RETURN TO MENU/slot 1 reload restores every tuned value and the applied rewards
  (`shots/stevie3d_tune_new_rows.png`). The script teleports and sets foe/camp/glyph state through ELF symbols for
  setup; TUNE input, cooking, chemistry, camp chest, shrine clear, HUD, save and reload run through the game. The
  shipped ROM has no test hooks. Regressions on the same ROM: `cook_check.py` 29/29, `chem_check.py` 34/34,
  `shrine_check.py` 36/36, `camp_check.py` 27/27 and `region_check.py` 50/50 pass.
- Region check `ds/engine/stevie3d/region_check.py` (release ROM, all checks pass): new game discovers spawn region 2
  PLATEAU HEART (`REGION: PLATEAU HEART - DISCOVERED`), no tokens and spin locked; before unlock a long A hold is a
  heavy swing (swHeavy 1) that misses a foe behind Ash; walking into each of the eight regions shows its name and
  marks it discovered (mask 0xff); collecting the eight tokens in order shows `REGION TOKEN n/8` and the eighth shows
  `TOKEN 8/8 - SPIN ATTACK UNLOCKED (HOLD A)`; after unlock a long A hold starts the spin (swHeavy 2) and hits the
  foe behind Ash for 36 (hp 100 -> 64); save/RETURN TO MENU/slot 1 reload restores regions 0xff, tokens 0xff and
  spin unlocked, and the spin still hits after reload; SELECT opens the MAP page with the slate
  (`shots/stevie3d_region_banner.png`, `stevie3d_region_token.png`, `stevie3d_region_spin.png`,
  `stevie3d_region_map.png`). The script teleports and sets foe state/hp through ELF symbols for setup; region/token
  logic, A hold, spin hit, HUD, save and reload run through the game. The shipped ROM has no test hooks. Regressions
  on the same ROM: `camp_check.py` 30/30, `chem_check.py` 34/34, `cook_check.py` 30/30 and `shrine_check.py` 35/35
  pass.
- Camp check `ds/engine/stevie3d/camp_check.py` (release ROM, 30 checks, all pass): new game has three camps uncleared,
  chests closed and reward +20; camp 1 guards are husk (100 HP) and archer (70 HP) on patrol; walking into camp 1
  wakes both guards together (`SOUTH CAMP ALERT - GUARDS WAKE`); the locked camp chest stays closed and shows `CAMP
  CHEST IS LOCKED - CLEAR THE CAMP`; both guards fall to real A swings (hp set to 1 for setup), the camp is marked
  cleared (`SOUTH CAMP CLEARED - OPEN ITS CHEST`); a swing at the cleared chest opens it for maxhp 120 (`SOUTH CAMP
  CHEST: MAX HP +20`) and a second swing grants nothing; save/RETURN TO MENU/slot 1 reload keeps camp 1 cleared, chest
  opened, maxhp 120 and both guards down while camps 2 and 3 stay open; camps 2 and 3 wake both guards together too
  (`shots/stevie3d_camp_alert.png`, `stevie3d_camp_cleared.png`, `stevie3d_camp_chest.png`). The script teleports and
  sets guard hp through ELF symbols for setup; swings, hits, camp logic, HUD, save and reload run through the game. The
  shipped ROM has no test hooks. Frame pacing at the three camps is 57-58 game frames per 65 cycles (same as the open
  plateau); `chem_check.py` 34/34, `cook_check.py` 30/30 and `shrine_check.py` 35/35 still pass.
- Shrine check `ds/engine/stevie3d/shrine_check.py` (release ROM, 35 checks, all pass): new game has 3 glyphs needed
  and +25 stamina; standing on shrine 1's sealed pad does not clear it and shows `SEALED`; three real A-button sword
  swings light its three glyphs with progress messages and `SHRINE PUZZLE SOLVED`; stepping on the pad clears it
  (STAM 125, `SHRINE 1 CLEARED: STAMINA +25`); a plain sword is refused on shrine 2's fire glyph (`GLYPH NEEDS FIRE
  SWORD`), the FIRE stone charges the sword and lights it; save/RETURN TO MENU/slot 1 reload keeps shrine 1 cleared,
  glyph progress `[1,1,1]` and `[1,0,0]`, and the FIRE sword; shrine 2 clears (STAM 150); the ICE sword is refused on
  shrine 4's fire glyph and lights its ice glyph; SELECT reaches TUNE, `SHRINE STAMINA +` bumps to 30, `SHRINE GLYPHS
  NEEDED` drops to 2, and both reload from the slot (`shots/stevie3d_shrine_glyphs.png`,
  `stevie3d_shrine_cleared.png`, `stevie3d_shrine_tune.png`). The script teleports through ELF symbols for setup;
  swings, hits, glyph logic, HUD, TUNE input, save and reload run through the game. The shipped ROM has no test hooks.
- Chemistry check `ds/engine/stevie3d/chem_check.py` (release ROM, 34 checks, all pass): new game hp values; each
  charge stone switches the sword (FIRE/WATER/ICE/SHOCK/WIND) and shows `SWORD CHARGED: <NAME>` and `SWORD <NAME>`;
  fire stone + hit gives `HUSK IGNITES` with 4 s burn and the burn ticks hp down; rain + LIGHTNING sword hit gives
  `CHAIN SHOCK` (husk 100 -> 54, brute inside 8 m 180 -> 165); WATER then ICE gives `HUSK IS SOAKED` then
  `FROZEN SOLID` and the frozen husk stays still for the freeze window; FIRE then WIND gives `WILDFIRE` (brute
  180 -> 153 and burning); pause -> RETURN TO MENU -> slot 1 reload restores `swordElem` 5 (`SWORD WIND`); ice stone
  switches to ICE (`shots/stevie3d_chem_stone.png`, `stevie3d_chem_fire_sword.png`, `stevie3d_chem_chain_shock.png`,
  `stevie3d_chem_frozen.png`, `stevie3d_chem_wildfire.png`). The script writes player position, weather and foe
  structs (position, hp, state, status) through ELF symbols for setup; swings (real A button), hits, reactions,
  status ticks, HUD, save and reload run through the game's own code. The shipped ROM has no test hooks.
- Cooking check `ds/engine/stevie3d/cook_check.py` re-run on the same ROM (30 checks, all pass).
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
| Look foundation: time/weather presets, sky, fog/haze, particles, wet climbing | **Done (WP-7.128)** as a first pass; **WP-7.164** adds hardware fog, toon table/lights, edge marking and face-textured hero models; 2D sky/mountain layers, bloom/heat shimmer and richer sky art are not done |
| Cooking with named ingredients and recipes | **Done (WP-7.129)** as a first pass; recipes are a C table, not yet editable on screen or in a data file |
| Elemental chemistry table and reactions (fire/water/ice/lightning/wind) | **Done (WP-7.130)** as a first pass; stones and reactions are a C table, not yet editable on screen; no grass fire, ice blocks or metal lightning |
| Camps, enemy camps and expanded combat | **Camps done (WP-7.132)** as a first pass (three camps, linked guards, tent/fire/chest, saved flags); expanded combat moves/weapons and camp editing on screen are still open |
| Proper shrine puzzles and rewards | **Done (WP-7.131)** as a first pass; glyph offsets and element locks are a C table, not yet editable on screen; no interior shrine rooms |
| Full regions, dungeons, abilities, collectibles, enemies, 8-region target | **Regions, collectibles and spin attack done (WP-7.133)** as a first pass (eight named regions, discovery banner, one token per region, map readout, spin attack); other abilities, more collectible kinds and the full dungeon/enemy roster are still open |
| Data files / editor exposure for all new content | **Partly done (WP-7.134)**: TUNE rows now edit cook time, regrow time, dish cap, five chemistry status timers, burn rate, shrine reward/glyph count and camp reward live and save in the slot; look presets, recipe tables, reaction rows, glyph offsets, camp positions and region names/tokens are still C tables |
| Face art, new models and reference screenshots | **Face art done (WP-7.135)**, **3D models started (WP-7.164)**: 2D pixel faces plus low-poly face-textured 3D models for Ash, Stevie and Old Man Steve; full enemy/boss models and more art are still open |
| Story structure, villain, ending and saved story flags | **Done (WP-7.136)**: Zelda structure review, Hollow King boss, four acts, opening card, midpoint twist, ending pages, deeper dialogue, story-tied missions and `SLT6` story flags; full voice/cutscene direction and more side-story arcs are still open |
| Graphics and gameplay feel | **Done (WP-7.137)**: DS Zelda screenshot comparison, pre-rendered title art, UI background, 16 icons, 7 terrain tiles with biome tints, tree/cloud/sun/moon sprites, hit sparks, screen shake and hit-stop; 3D character models, cel shading, touch controls and more art are still open |

Open owner questions still unanswered: the 8 region count/names, own names for currency, dungeons, abilities,
collectibles and enemies, the contextual prompt set, reference screenshots, and face art.

## Not verified

The RG DS Plus, DraStic, real hardware, audio by ear and real-pad play (WP-7.164 look and counter overlay were seen only in headless DeSmuME; the FPS readout is emulator speed). Cartridge EEPROM save types still report no
chip in DeSmuME here, so save/reload was proven across RAM slots in one run, not across a power-off. The look was
seen only at spawn/day/night/storm in the frames above, not across the full map or in dungeons. Cooking was checked
with symbol-assisted teleports and state setup, not by walking the whole plateau by pad; cold guard was checked by
its timer value, not by standing in the cold band for 90 s. Chemistry was checked with symbol-assisted teleports,
foe repositioning and hp resets, not by walking the map and charging stones by pad; statuses and reactions were
checked on the husk and brute, not on archers or guardians; messages were checked in `msgBuf` and in the evidence
shots, not by listening to audio. Shrine puzzles were checked with symbol-assisted teleports and real A swings, not
by walking the plateau by pad; shrine 3 RIDGE was not cleared in the check (its fire and ice locks use the same code
as shrine 2 and shrine 4); glyph drawing was checked for frame pacing at the fire stone and near shrine 1 only.
Enemy camps were checked with symbol-assisted teleports and guard hp set to 1, not by walking in and fighting the
full-health guards; only camp 1 was cleared and looted end to end (camps 2 and 3 were checked for linked wake only);
camp frame pacing was measured at the three camp centres, not in every camera angle. Regions and tokens were
checked with symbol-assisted teleports, not by walking the plateau by pad; the spin attack was checked on one foe
behind Ash (not on groups, guardians or glyphs), and the map readout was checked in a screenshot, not by reading
pixels in code.
