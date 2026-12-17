# Legend Of Stevie — how to extend

## Add an enemy type

1. Add a row to `FK[]` in `ds/engine/stevie3d/source/main.c`: name and the four message strings, then health, damage,
   `blocks`, `ranged`, sight, patrol speed, chase speed, strike reach, body scale, radius, wind-up seconds, wake
   seconds, and the ranged stand-off in metres (0 for a melee enemy).
2. Set `FOE_N` to the new count, add a row of patrol posts to `POST`, and add the name to the `FOE_` enum.
3. Nothing else: `foe_update`, `hit_foe`, `draw_foe`, the collision loop and the spawn loop all read the table.
4. Add a panel row if the new enemy needs one, and keep the rows inside y = 130..157, 9 px apart.
5. Build, run, and read the row back with `ds/tools/readpanel.py` — do not trust your eye on the small font.

## Change a fight number

1. In the ROM, press `SELECT` twice: the bottom screen becomes the fight-number page (49 rows).
2. `UP`/`DOWN` picks a row (hold to scroll), `LEFT`/`RIGHT` changes the value (hold to repeat), `B` puts the row back.
3. The game reads the same variable, so the next swing uses the new number. `SELECT` closes the page and writes the save.
4. The defaults are the initialisers of `lightDmg`, `heavyDmg`, the rest of the `PL_` block, and the `FK_DEF[]` table in
   `source/main.c`; `tune_defaults()` copies `FK_DEF` into the live `FK` at boot and records `plDef[]`.
5. The save is unproven on a chip (see `docs/STATUS.md`): if the page prints `NO SAVE CHIP`, a reboot restores the
   defaults and only the in-run change is real.

## Add a number to the fight-number page

1. Ash or sword: add a variable, its pointer to `pl_ptr()`, then a row in `PLF[]` (name, low, high, step) and its default
   to the initialiser list. `PL_N` is the row count, so update it.
2. Enemy: add the field to `FoeKind`, a row to `FKF[]` with `offsetof()`, `isInt` and the limits, a name to `FKF_NAME[]`,
   and a value to every `FK_DEF[]` row. `TUNE_N` grows by itself.
3. Keep the page at 11 visible rows (`TUNE_ROWS`); the scroll bar and the `ROW n OF m` line follow the table.
4. Read the value back with `ds/tools/readpanel.py` or a screenshot, not your eye on the small font.

## Add a shrine-style challenge

1. Add a `Landmark`, a trigger distance in `landmarks_update()` and a reward (stamina, maximum health, a meal).
2. Give it a shape in a `draw_*()` function, and a dot on the level page next to the fire, shrine and tower.
3. Raise the marker count: one more entry in the `SEL_N` sum, and one more case in `marker_get`, `marker_set`,
   `marker_reset`, `marker_label`, `marker_sub` and `marker_col`.
4. Add its position and flag to `StevSave` and to `sv_fill`/`sv_load`, then raise `SV_MAGIC`.
5. A reward that changes a tuned number (for example `staminaMax`) is already saved through the `pl[]` array.

## Change the music

1. In the ROM, open the game-numbers page (`SELECT` twice) and scroll to the last eight rows: `MUSIC ON`, `MUSIC TRACK`
   (0 = auto, 1 = GRIME, 2 = BOSS), `TEMPO`, and the master, bass, stab, bleep and drum volumes. The footer prints the
   live position, e.g. `GRIME BAR 1 STEP 29  MUSIC ON`.
2. The notes are 32-step tables in `source/music.c`: `G_BASS`, `G_STAB`, `G_BLEEP`, `G_KICK`, `G_SNARE`, `G_HAT` for
   GRIME and the `B_` set for BOSS. A value is a MIDI note (69 = A4); 0 is a rest. The kick is MIDI 24 on the PSG.
3. Add a track by writing six tables, a row in `TR[]`, and raising the track limit in `music_set()` (`MUS_TRACK`).
4. The channels are fixed: 8 bass, 9 detuned bass, 10/11 stab, 12 bleep, 13 kick, 14 noise. The noise channel carries
   both snare and hats, so a snare on a step replaces that step's hat.
5. The tempo uses the frame time the ROM measures, not 1/60 s; keep that, or the music slows with the frame rate.
6. Sound cannot be heard in this workspace. Every DS harness run is muted, so a claim about how it sounds needs the
   owner's hardware.

## Add a blow that the shield can block

Call `hurt_ash(dmg, kx, kz, message)` with `kx, kz` pointing **away** from the blow (Ash's knockback direction). The
shield test turns that into the direction of the blow and blocks it when it comes at Ash's front.

## Move the level layout

1. In the ROM, press `SELECT`: the bottom screen becomes the level page.
2. `L` / `R` pick a marker (spawn, nine posts, chest, four props), the pad moves it, `A` puts Ash beside it, `B` puts
   it back, `X` changes the draw radius, `SELECT` closes the page.
3. The values live in `POST[]`, `PILL[]`, `chest.x/z` and `spawnX/Z`. Their defaults are `POST_DEF`, `PILL_DEF`,
   `CHEST_X/Z` and `(0, 18)`, copied by `layout_defaults()` at boot. Closing the page writes the save; whether the chip
   answers is printed on the fight-number page (`NO SAVE CHIP` when it does not).

## Add a character, a mission or a line

1. **A character** is `hero` 0/1 in `person()`. Add a third by turning `hero` into an index and adding a third colour
   set: hair, tunic, and any extra shape (Stevie's long hair is one more `qbox_sc`). Both siblings keep the one skin tone.
2. **A mission** is a row of `M_ASH[]` or `M_STE[]` plus its flag. Ash's flags are read from the world (`chest.open`,
   `shrine.done`, `tower.done`, `kindKilled[]`); Stevie's are set in `story_update()` when she walks into a token. Add the
   row, the flag and the check in `story_update()`, then raise `ASH_N` or `STE_N`.
3. **The next objective** is `mission_now()`. It is one `if` per mission, in order, and the panel shows it whenever no
   message is running.
4. **A line** is an entry in `STEVE_HINT[]` or `STEVE_LOVE[]`. Keep a line to 41 characters, because the panel draws 6 px
   per character. Keep the word "father" out of the hints and never name the mother.
5. **A new stage** is a new value of `ghostStage` and a new array; the ghost only draws when `ghostStage > 0`.
6. **Saving it**: `story[26]` in `StevSave`, plus a new index and the two lines in `sv_fill`/`sv_load`. Raise `SV_MAGIC`
   (`STV4`) so an old record starts clean.
7. Test builds set the flags without playing: `-DSTORY_TEST=1` (Stevie, ghost at his last stage) or `-DSTORY_TEST=2`
   (Ash, ghost with his hints), with `-DSTART_X`/`-DSTART_Z` to stand next to the ghost. Never ship those defines.

## Move a Breath of the Wild landmark

1. `SELECT` opens the level page; `L` / `R` reach markers 15 (campfire), 16 (shrine) and 17 (tower). The pad moves
   them, `A` puts Ash beside one to test it, `B` puts it back.
2. A landmark is `Landmark { float x, z; int done; }` in `source/main.c`. Its trigger is in `landmarks_update()`:
   campfire 3.2 m (meal every 20 s), shrine 2.2 m (+25 maximum stamina, once), tower 2.6 m (40 stamina, map once).
3. The cold band is `py > 30` in the same function; change that number or the 4 damage / 3 s to retune it.
4. Its flags go into the save record as `land[3][3]` (x, z, done). Bumping `SV_MAGIC` (now `STV3`) makes an old record
   start from the defaults instead of half-loading.
5. Test hooks: `-DPAGE_START=1 -DSEL_START=16` opens the page on the shrine, and `-DSTART_X=170 -DSTART_Z=-190`
   starts Ash in the cold band. Both are compile-time only and never in the shipped ROM.
6. The panel map colours change with the tower (`MAP KNOWN - TOWER ACTIVE`); the 3D shapes are `draw_fire()`,
   `draw_shrine()` and `draw_tower()`.

## Add a marker to the level page

1. Extend `SEL_N` and the index mapping in `marker_get`, `marker_set`, `marker_reset`, `marker_label` and `marker_sub`.
2. Draw it in `level_page()` with `map_sx`/`map_sy` and give it a colour in `marker_col`.
3. Keep the label at most 12 characters; it starts at x = 180 and the screen ends at 255.
4. Test it with a throwaway build whose `sel` starts at the new index: the harness drops some short `L` presses, so
   cycling nine markers is not a reliable test route.

## Test a fight change

1. `python3 ds/tools/dsrun.py engine/stevie3d/nr_stevie3d.nds /tmp/x 700 --keys "300-660:Y" --shots 400,690`
   The harness runs this ROM at about one frame a second, so keep a run under about 250 frames or the 5-minute command
   limit cuts it. `--save 2` (or 5) forces a save type, `--savin`/`--savout` carry a `.dsv` between runs.
2. `python3 ds/tools/readpanel.py /tmp/x_00690.png 157 "KILLS 0   SWORD 30/30"`
3. Quote only numbers that a frame showed, and say plainly what no frame showed.


## Tune time, weather and fog presets

1. Edit `ds/engine/stevie3d/source/look_data.h`: `LOOK[time][weather]` rows use RGB15 raw colours plus `fogAmt`
   (manual haze strength), `cloudAmt` (0-31, drives cloud count), `rain` (0/1/2) and `flash` (0/1).
2. To add a new weather, add a column to `LOOK`, extend `LOOK_WX_NAME` and the `look_set_wx` messages, then bump the
   mode clamp in `set_val` / `slot_unpack` (currently 0..5) and `TUNE_WEATHER` range.
3. To add an object to the haze, call `look_fog_mix2(colour, d2, ...)` with the squared distance from the camera; for
   shaded geometry call `shade(colour, light)` so the ambient time/weather tint applies.
4. Sky ring, sun/moon and clouds must stay within +/-512 m of the camera; change the radii in `draw_sky`/`draw_clouds`
   only inside that limit, or vertices wrap (see `problems-and-fixes.md`).


## Add or change a recipe

1. Edit `ds/engine/stevie3d/source/cook_data.h`: `ING_DEF[ING_N]` places the six wild ingredients (name, colour, x, z);
   `REC_DEF[REC_N]` pairs two ingredient indices with `heal` HP, `stam` stamina, `hearts` bonus hearts (+10 max HP
   each) and `cold` guard seconds. Keep `ING_N` at 6 and `REC_N` at 6 unless you widen the 30-bit save pack in
   `slot_pack`/`slot_unpack` (bytes 92-95: 2 bits per ingredient state, 3 bits per dish count, max 7).
2. `cookTime` (2 s), `ingRegrow` (60 s) and `dishCap` (3 per recipe) sit with the ingredient globals in `main.c`.
   Campfire cooking, dish auto-eat (below 35% HP), cold guard and regrow all run in `landmarks_update`.
3. The cookbook is `cook_page()`; tab order is `TAB_NAME`/`TAB_X`/`TAB_W` (7 tabs) and `page_cycle` counts to
   `PG_COOK + 1`. Recipes are not yet editable on screen: add TUNE rows or a data file in a follow-up.


## Add or change an elemental reaction

1. Edit `ds/engine/stevie3d/source/chem_data.h`: `CHEM_NODE_DEF[CHEM_N]` places the five charge stones (x, z, element);
   `CHEM_REACT[carried][incoming]` is a 6x6 table of `{ name, kind, dmg, radius, elem, elemT }`. Rows and columns use
   `ELEM_NONE` (0), `ELEM_FIRE` (1), `ELEM_WATER` (2), `ELEM_ICE` (3), `ELEM_SHOCK` (4), `ELEM_WIND` (5). An `RX_NONE` cell
   applies the incoming element with `CHEM_T[incoming]` seconds; other kinds are `RX_STEAM`, `RX_CHAIN`, `RX_SPREAD`,
   `RX_FREEZE`, `RX_SHATTER`, `RX_MELT` and `RX_BLOWOUT`.
2. `chem_apply()` in `main.c` runs the kind, writes the reaction name to `msgBuf`, sets the status and calls
   `foe_kill_check()` on every damaged foe. Add a new `RX_*` kind there if the table needs a new shape of effect.
3. Weather is a source too: `look_is_wet()` (rain or storm) makes a foe with no status count as carrying WATER, so a
   LIGHTNING sword chains between close foes. `CHEM_BURN_DPS` and the freeze lock live in `foe_update`.
4. Chemistry is not editable on screen yet: add TUNE rows or a data file in a follow-up.


## Change a shrine puzzle

1. Edit `ds/engine/stevie3d/source/shrine_data.h`: `SHRINE_PUZ[i].g[k]` has `ox, oz` (metres from the shrine pad) and
   `req` (`0` any sword hit, or `ELEM_FIRE`/`ELEM_WATER`/`ELEM_ICE`/`ELEM_SHOCK`/`ELEM_WIND`). Glyph colour on screen
   follows `req` (orange for any, element colour otherwise, teal when lit).
2. `shrineNeed` (TUNE row `SHRINE GLYPHS NEEDED`, 1-3) is how many glyphs open the pad; `shrineStamina` (TUNE row
   `SHRINE STAMINA +`, 5-100 step 5) is the vessel reward. Both save in spare slot bits.
3. Glyph progress saves in spare bits of slot bytes 16 (shrine 1), 81 (shrine 2), 84 (shrine 3) and 85 (shrine 4);
   keep those bits clear of the dungeon rune bits 0-2.


## Change an enemy camp

1. Edit `ds/engine/stevie3d/source/camp_data.h`: `CAMP_DEF[c]` has `name`, `x`, `z` and two guard kinds (`0` HUSK,
   `1` BRUTE, `2` ARCHER). `CAMP_POST[g][p]` are patrol offsets from the camp centre; `CAMP_WAKE` is the linked wake
   radius (10 m); `CAMP_TENT_*`, `CAMP_FIRE_*`, `CAMP_CHEST_*` are prop offsets.
2. `campReward` in `main.c` is the max HP per camp chest (default 20; WP-7.134 adds a TUNE row for it). Camp cleared
   and chest opened flags save in slot byte 80 bits 4-6, byte 81 bits 6-7 and byte 84 bit 6; do not use byte 83
   (it is the high byte of `staminaMax`).
3. Camp guards are `foe[FOE_N + c * CAMP_GUARDS + g]`; use `FOE_ALL` for combat/draw/collision loops and keep `FOE_N`
   for save/settings/level-page loops. Far camp guards skip `foe_update` beyond 40 m to protect frame pacing.


## Change a region, token or the spin attack

1. Edit `ds/engine/stevie3d/source/region_data.h`: `REGION_DEF[i]` has `name` and token position `tx, tz`. The
   region index comes from `region_at(x,z)`: 96 m columns across x -192..192, north row (z >= 0) indices 0..3 and
   south row (z < 0) indices 4..7.
2. Discovered regions save in slot byte 19 and collected tokens in slot byte 25 (both were unused high bytes of
   `dur` and `dish_total`; old saves load 0). `spinUnlocked` is derived from `tokenMask == 0xFF`, so there is no
   extra save bit.
3. The spin attack is `start_swing(2)` (step A hold >= 0.55 s when unlocked): cost 35 stamina, 2 wear, `spinTime`
   0.55 s, 3.6 m reach and `minDot = -1.01f` for all-around hits. Keep the region/token block at the top of
   `landmarks_update` so cook/shrine/tower messages are not overwritten.

## Add a live TUNE row for new content (WP-7.134)

1. Add a `#define TUNE_<NAME> (TUNE_HERO + n)` before `TUNE_N` and raise `TUNE_N` by one. Add cases in
   `tune_get`, `tune_def`, `tune_lo`, `tune_hi`, `tune_step`, `tune_set` and `tune_label` in `main.c`.
2. Make the gameplay variable live (not a `const` table entry) and reset it in `reset_game_state`.
3. If it must save, pack it into spare slot bits in `tune_pack_slot()` and unpack it in `slot_unpack`; keep the flag
   bit (bit 31) set so old saves load defaults. Free bits used by WP-7.134: byte 24, upper bits of look bytes
   86/87/89/91, byte 80 bit 7, byte 84 bit 7, byte 85 bits 6-7 and ingPack bits 30-31.
4. Add a row check in `tune_check.py` and a save/reload check.

## Edit or add a pixel face (WP-7.135)

1. Edit `ds/engine/stevie3d/source/face_data.h`: each face has 16 row strings of 16 characters (`.` clear, `0`..`7`
   palette index) and an 8-colour `pal[8]` of `RGB15(r,g,b) | BIT(15)`.
2. To add a face, raise `FACE_N`, add a `#define FACE_<NAME>` index and a `FaceDef` entry; call
   `draw_face(FACE_<NAME>, x, y, scale)` from `draw_title`, `draw_slots` or the talk box in `ui_overlays`.
3. Keep `draw_face` run-length based (one rect per colour run) so the bottom-screen redraw stays cheap.
4. Update `face_check.py` colour boxes and re-render `shots/stevie3d_face_reference.png` from the table.

## Edit or extend the story (WP-7.136)

1. Edit `ds/engine/stevie3d/source/story_data.h` for act names, opening card lines, ending lines, the villain name
   and the north ring position. Keep each line short enough for the 256 px bottom screen (about 40 characters).
2. Add or change story flags in `main.c` (`SF_*` bits). If you need a new saved bit, use a free bit in the upper
   bits of `maxhp`/`hp`/`staminaMax` in `slot_pack`/`slot_unpack` and bump `SV_SLOT_MAGIC` if the layout changes.
3. Boss numbers are TUNE rows 81/82; add a row check in `story_check.py` or `tune_check.py` and keep the save
   codes in sync (HP 100..600 step 50, damage 5..40 step 5).
4. Run `story_check.py` and the existing tune/cook/chem/shrine/camp/region checks.

## Edit or add pre-rendered graphics (WP-7.137)

1. Edit `ds/engine/stevie3d/gen_assets.py` and run `python3 ds/engine/stevie3d/gen_assets.py` from
   `ds/engine/stevie3d/`. It writes the `.bin` files in `data/`; the build turns each into a `*_bin.h` symbol.
2. Keep terrain tiles 64x64 opaque; keep sprites/icons with bit 15 set only on visible pixels. Icons are 16x16
   and drawn at 12x12 or 16x16 by `draw_icon()`.
3. To add a biome, add a tile in `gen_assets.py`, load it in `setup()` with `load_tex()`, return it from
   `terrain_tex_for()`, and add a tint in `terrain_tint()`.
4. To add an icon, add it to `icons.bin` (index 0..15), then pass its index to `draw_item_row()`.
5. Run `gfx_check.py` and the existing story/tune/face/cook/chem/shrine/camp/region checks.

## Edit ICW friendship, family perks and partner dance (WP-7.138)

1. Friendship thresholds and effects are in `ds/icw_source/source/world.c` (`npc_pts_set`, `npc_tier`,
   `npc_extra`, `talk_apply`). Enemy starts at -4, cold below 0, friend at 4, close at 7, family at 9; keep
   the clamp -9..9 so `friend_pts[52]` and `love_pts[4]` (signed char) still fit the 456-byte SaveData.
2. The extra answer order is defined by `npc_extra()` and labelled in `talk_opt_text()`. There are at most
   five extras (8 total rows); do not add another extra without checking the phone row layout.
3. Family gifts use bit 7 of `club_num` (`CLUB_FAMILY_GIFT`); reset it in `life_advance()`. Change the $120
   amount or the `EXT_GIFT` text in `talk_apply()`. Family tips are in `family_tip()`; add cases by room id.
4. Family discount is `family_discount_pct(room_id)`: 25 when a family member's `work` building is a K_ROOM
   with that id. Apply any new price through `room_disc` in `rooms.c` and keep the header label.
5. Janice/Rhonda sleep offers are `sleep_candidate()` and `sleep_offer()`; change the friendly threshold or
   the 50% roll in `talk_begin()` (test override `WORLD_SLEEP_FORCE`). `sleep_run()` is the night scene.
6. The home lap dance marker is added in `apt_fill()`; `home_lap_run()` draws the flat room and uses the
   partner's `partner_look(fs)`. Change the marker label/message there, and `SCENE_TEST == 6` for a test boot.

## Edit ICW town NPC jobs (WP-7.139)

1. In `ds/icw_source/source/town_data.h`, set `.work` on every `NpcDef` entry. Use `.work = -1` for someone
   with no real job, or the building index in that district's `B_*` array for someone who works there (the
   index is the position in the array, not a room id). Never omit `.work`: C fills it with 0 and the person
   looks as if they work at the first building in the district.
2. Use `.work = <index>` only for real workplaces. A no-job person keeps `-1` so they give no workplace
   family discount or workplace tip; their family line also uses the honest no-shop text in
   `talk_line_text()`.
3. Run `python3 ds/icw_source/tools/audit_town.py` from `ds/icw_source`; it checks every `NpcDef` has an
   explicit `.work` in `-1..nb-1` and keeps the layout checks green.

## Edit ICW jobs, rentals and homes (WP-7.140)

1. Add a job by adding a `JOB_*` enum value before `JOB_COUNT` in `icw.h`, then one entry in each of
   `JOB_NAME`, `JOB_PAY`, `JOB_ROOM`, `JOB_BLDG`, `JOB_PERIOD` in `rooms.c`. Put a `U_JOB` HELP WANTED
   marker and a `U_SHIFT` marker with that job in each room where it can be worked; keep the two markers
   at least 1.3 m apart (nearest marker wins, but separate them for clear labels). Run
   `python3 tools/audit_town.py` from `ds/icw_source` to catch table or marker mistakes.
2. Add a rental home by adding a `HomeDef { "BUILDING NAME", room, deposit, rent }` to `HOMES` in `world.c`
   (update `HOME_COUNT` in `icw.h` and keep the home id in 0..7 for the 3-bit save field). `room` is 16 for
   an apartment or 29 for a house; the building name must match a `K_ROOM, 16` or `K_ROOM, 20` building in
   `town_data.h` (the audit checks this). Use room 29 for a second house interior; door entry and the title
   use the building name from the town data.
3. Never add fields to `SaveData` (currently exactly 456 B). `apartment` holds rented bit 0 plus home id
   bits 1-3; old `apartment == 1` means home 0. New per-home state must fit existing bytes.
4. Keep `town_geom_pool` in `icw.h` and `world.c` in sync. Measure `alt_used` in every district after town
   changes; current max is 9581 words (South Farm) and the pool is 16000.
5. Use `ROOM_TEST=<room> ROOM_AT_USE=<index>` + A to test a sign/shift, and
   `WORLD_TEST=0 WORLD_START_DISTRICT=<d> WORLD_START_PX=<x> WORLD_START_PZ=<z> WORLD_START_MONEY=1000`
   to test renting a door.

## Change the Tony Soprano cut scene lines, faces or camera (WP-7.141)

1. Dialogue: edit `CS_TALK[4][4]` in `ds/engine/skate3d/source/skate3d.c` (who 0 = Tony, 1 = the level's friend;
   `CS_FRIEND` names, `CS_LVL` level tags). Keep lines under about 70 characters for the 4-line card.
2. Staging: `extras_level_cutscene()` holds actor positions/yaws and the per-level props; the cameras are in
   `level_cutscene()` (`cam_p/cam_t` per `scene` 1 pool/lawn, 2 club, 3 pork street). `cs_t`/`scene_t` is the
   animation frame.
3. Faces: replace the portraits in `ds/engine/skate3d/refs/faces/` (names `tony_soprano_face.png`,
   `junior_soprano_face.png`, `paulie_walnuts_face.png`, `christopher_moltisanti_face.png`,
   `vito_spatafore_face.png`), adjust `spec` hair colours/hairlines and Junior's glasses in
   `ds/tools/gen_skate_faces.py`, run `python3 ds/tools/gen_skate_faces.py` from the repo root, rebuild
   `ds/engine/skate3d` and run `node tools/build_soprano.js` from `ds/`.
4. Test one cut scene without playing to it: add `#define CS_TEST <1..4>` at the top of `skate3d.c`, rebuild,
   run `ds/tools/dsrun.py` with shots around frames 380 (1/4), 850 (2/4) and 1100 (3/4); remove the define and
   rebuild for release.

## Change the Tony Soprano move callout or spin naming (WP-7.142)

1. Callout text and colours: `trick_overlay()` in `ds/engine/skate3d/source/skate3d.c` holds the strip box
   (y 138..192, accent line at 138..140), text rows and colours: normal move white, points green, combo line light
   blue, `BANKED!` gold, `BAIL!` / `COMBO LOST` red. Keep the strip inside y 138..192 and row 1 scale 2 only when
   `text_width * 2 <= 188` leaves room for the points.
2. Spin side and size: `spin_side()` maps LEFT (negative `spin`) to `FS` and RIGHT to `BS`; `spin_name()` builds
   the live air label and the landing trick name. The 180-degree steps and 132-degree grace are in `land()` and
   `trick_overlay()`; the vert spin base is `vert ? 6.0f` in the air branch.
3. Flips: `flip_trick()` returns the base row only; `double_flip()` maps table double rows (inputs 17/18). To add a
   double row for another base, add the row in `ds/shared/skate_tricks.h` and a matching case in `double_flip()`.
4. Test: build the release ROM, run the normal flow with `ds/tools/dsrun.py` and check `ds/tests/test_skate_levels.js`
   (source checks) and `ds/tests/test_rom_markers.js` (callout strings in the ROM).

## Change the Tony Soprano cut scene photos or 3D hair (WP-7.143)

1. Dialogue photos: replace the cut scene photos in the repo root (`tony cutscene.jpg`, `Chris cutscene.webp`,
   `Juniorcutscene.webp`, `vito cutscenes.jpg`, `paulir cutscene 2.jpg`) and adjust the square crop boxes in `cups`
   in `ds/tools/gen_skate_faces.py`; run `python3 ds/tools/gen_skate_faces.py` from the repo root.
2. 3D hair and glasses: edit `spec` (hair colour, hairline `hl/mid/side`, `peak/recede`, `grey`, Paulie `wing`) and
   `glasses_junior()` in the same script; it writes the 128x128 wraps and 92x92 portraits to
   `ds/engine/skate3d/source/skate_faces.h`. Rebuild `ds/engine/skate3d` and run `node tools/build_soprano.js`
   from `ds/`.
3. Preview without a ROM: `SKATE_FACE_PREVIEW=/tmp/faces.png python3 ds/tools/gen_skate_faces.py` writes the five
   maps, approximate 3D heads and the five dialogue portraits side by side.
4. Check a cut scene: build with `-DCS_TEST=1..4` (see WP-7.141), run `ds/tools/dsrun.py` with shots around frames
   500 (1/4), 750 (2/4) and 1100 (3/4, Tony); remove the define and rebuild for release.

## Change the Tony Soprano Bada Bing dancers (WP-7.144)

1. Looks: edit `bik`, `skn`, `hr`, `bld`, `hgt` and `hs` in `make_walkers()` in
   `ds/engine/skate3d/source/skate3d.c`. Builds 1.22..1.28 match Ronda's curvy ICW female-wrestler build.
2. Following: in `walkers_tick()`, dancer 0's target is the player's right side (`sx + fz * 2.4`, ...); dancers
   1..3 target `DN[k - 1]` minus 1.35 m along its heading plus a side offset. Change `DANCER_N` only with the
   `DN`, `walker_look` and `make_walkers` arrays.
3. Dance moves: edit `dancer_move_pose()` (six cases, `case 0..5`); `dancer_move()` sets the 110-frame slot.
   Use `solve_legs()` for legs so the feet stay on the ground.
4. Check level 3 (Bada Bing) in DeSmuME with `ds/tools/skatebot.py` (`start_game(level=2)`, tap B to skip the cut
   scene, wait for `cs_play == 0`, then `place()`); read `DN` (6 floats + int per dancer) to confirm the follower
   chain, and run `node ds/tests/test_skate_levels.js`.

## Change the Tony Soprano trick callout (WP-7.145)

1. Callout timing and bank text: `bank()` in `ds/engine/skate3d/source/skate3d.c` no longer creates a top-screen
   callout; the score still goes to the bottom screen via `say()`. `add_trick()` sets `call_name`/`call_pts`/`call_t`
   for the live move name.
2. Background: `trick_overlay()` has no backing rectangle; add or remove colours only in `ov_text()` calls. The
   drop shadow is the first pass in `ov_text()` (1 px offset, black); the second pass is the letter colour.
3. Check in DeSmuME: start North Caldwell, `place(0, 14, 0, 0.18)`, `B` then `Y` for an air trick; the top screen
   must show the move name and `COMBO ...` over the scene with no dark panel, and `call_name` must never read
   `BANKED!`; run `node ds/tests/test_skate_levels.js` and `node ds/tests/test_rom_markers.js`.

## 2026-12-17: change the mall level (WP-7.146)

1. Kit data: `ds/kit/nrkit.js` `NR.SKATE_MALL` (`arena`, `spawn`, `rails`, `ramps`, `obs`, `letters`). The DS mall
   ignores park ramps/obs and builds its own boxes/wedges in `xtras_setup()` case 4; edit deck spans, boundary
   blocks, escalators and gaps there.
2. Looks: `geo_mall()` in `ds/engine/skate3d/source/skate3d.c` draws the shell, skylights, balconies, storefront
   bays (`for (int s = -1; s <= 1; s += 2) ... for (int i = 0; i < 8; i++)`), signs with `mall_sign_x()` and
   `sign_text()`, food stalls (`i < 6`), tables/benches (`i < 4`) and planters. Keep geometry inside +-39.5 m.
3. Gap trick: keep the `air_t == 1 && is_mall && sy > 2.4f` flag set and the `sy < 2.0f` `add_trick("BALCONY GAP",
   1500)` in `land()`; clear `mall_drop` wherever the run resets.
4. Shoppers: `SHOPPER_N`, `SH[]`, `shoppers_reset/tick/draw` reuse `walker_look[k]`; add routes in
   `shoppers_reset()` and keep the calls inside `if (is_mall)`.
5. Check: rebuild engine ROM and `node ds/tools/build_soprano.js`, then run `node ds/tests/test_skate_levels.js`
   and the headless probe (see build-steps). Take shots with `b.step(18, ['DOWN'])` and `camyaw` set.

## 2026-12-17: edit Legend of Stevie's cutscenes and opening guidance (WP-7.147)

1. Cutscene words and faces: edit `STORY_INTRO_HEAD`, `STORY_INTRO`, `STORY_INTRO_FACE` and `STORY_MID_HEAD`,
   `STORY_MID` in `ds/engine/stevie3d/source/story_data.h`. Face ids are 0 Ash, 1 Stevie, 2 Old Man Steve, -1 none.
   Page count comes from `STORY_INTRO_N` / `STORY_MID_N`; keep headings short and body lines under ~34 words.
2. Cutscene order and camera: `cutPages()`, `cut_end()` and the `if (cutMode)` block at the top of `step()` in
   `main.c`; `draw_cutscene()` draws the card. `render()` pulls the camera back to 8.0 m while a cutscene plays.
3. First-goal guidance: `mission_now()` and `mission_target()` in `main.c`; `inv_page()` draws the arrow/distance.
4. Touch: read mailbox fields into `touchPosition` in the libnds order (`rawx, rawy, px, py`) - never brace-init
   from px/py first. Add new tappable rectangles in `step()` with `penNew`, `t.px`, `t.py`.
5. Check: build the engine, then run `python3 ds/engine/stevie3d/intro_check.py` and `story_check.py`; both
   use `build/nr_stevie3d.elf` symbols and write shots to `shots/`.
