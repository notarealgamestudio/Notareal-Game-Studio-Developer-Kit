# Legend Of Stevie — the functions in `ds/engine/stevie3d/source/main.c`

One file holds the whole prototype: world, Ash, camera, the fight and the touch panel. Read the sections in this order.

## World

| Function | Purpose | Inputs → output | Gotchas |
| --- | --- | --- | --- |
| `hcalc(wx, wz)` | height of the plateau at a world point | metres → v16 height | Uses the 512-entry `SIN` table, never `sinf()`, or boot takes seconds |
| `ground(x, z)` | bilinear height sample for Ash, foes, camera | metres → metres | Clamps to the heightfield edge |
| `gslope(x, z)` | local slope | metres → rise per metre | Used for climb, tree placement, slow ground |
| `thash`, `tnoise`, `mk_grass()`, `mk_rock()` | build the seamless 64 × 64 grass and rock textures in RAM and upload them | — → texture ids | Upload with `glTexImage2D(… GL_RGBA …)` after `DC_FlushRange`; `GL_RGB16` is paletted, not direct colour. Reports failure in `texFail` |
| `build_tree_meshes()`, `tree_cones()` | pines built once, drawn by integer adds | — | Per-frame `sinf()` per tree was 50 ms of a 66 ms frame |
| `mk_mountains()`, `draw_mountains()` | two-ridge rock-textured foothill backdrop that follows the camera | — | Backdrop only; it cannot be walked to. Bind `rockTex` before drawing and keep ridge bases behind terrain (−90 m) |
| `draw_terrain()` | emits the sectors inside the draw radius | — | Fills `polyCount`, `vertCount`, `secCount`; grass UV repeats every 8 cells (step 128 t16, 16 m) |
| `draw_trees()` | draws nearby pines | — | Culls by squared distance, no square root |

## Ash and the camera

| Function | Purpose | Gotchas |
| --- | --- | --- |
| `person(x, y, z, yaw, sc, anim, glide)` | Ash from boxes, with the shield when `blocking` | Called with `(0,0,0)` because the world is drawn relative to him |
| `qbox_sc(cx, y0, cz, hx, h, hz, s, c, col)` | one shaded box | `s`/`c` are the sine and cosine of the yaw, not radians |
| `step(dt)` | all input and movement for one frame | Reads the mailbox key word (see below), not only `keysHeld()`; with the level page open it hands input to `level_input()` and returns |
| `render()` | camera, projection, draw order | `gluLookAt` is given the camera offset, not Ash's position |

## Fight

| Function | Purpose | Gotchas |
| --- | --- | --- |
| `FK[]` table | one row per enemy kind: health, damage, sight, speeds, reach, body, radius, wind-up, wake, recovery, stand-off | A new enemy is a row, not a new state machine |
| `foe_update(i, dt)` | the shared state machine | `sees` uses a wider cone for the brute; the archer takes the `ranged` branch inside `FOE_CHASE` |
| `spawn_arrow(i)`, `arrow_update(dt)` | the archer's shot | Aimed at Ash's chest, so a still target is hit |
| `start_swing(heavy)` | begins a swing and spends stamina and sword wear | Refuses when blocking, broken or mid-swing |
| `hit_foe(i, heavy)` | damage, guard, guard break, stun, death | Tests `guarding` on the enemy that was hit |
| `hurt_ash(dmg, kx, kz, who)` | damage to Ash | `kx, kz` point away from the blow; the shield tests the front |
| `open_chest()`, `take_sword()` | the chest reward and the repair | `take_sword` needs a broken sword and Ash within 3 m |
| `combat_update(dt)` | swing timing, arrows, enemies, chest | Called even while Ash is down |
| `draw_foe(i)` | enemy body, weapon, bar, guard bar | The bar turns to face `camyaw` |
| `barquad(...)` | one billboard bar segment | Coordinates are relative to Ash |

## Panel

| Function | Purpose | Gotchas |
| --- | --- | --- |
| `hud()` | the whole bottom screen | Drawn at 10 Hz, not 60 |
| `text(x, y, s, col)` | 6 px advance, 8 × 8 glyphs from `font.bin` | Glyphs overlap by 2 px, so read the panel by matching a whole row |
| `rect`, `px2` | fill helpers on `botb` | Copied to VRAM by `dmaCopy` |

## Level page

| Function | Purpose | Gotchas |
| --- | --- | --- |
| `level_page()` | draws the 120 m map, the markers, the legend and the buttons | Runs instead of `hud()` while `levelPage` is set |
| `level_input(dt, kh, kd, t, pen)` | picks and moves a marker, A/B, radius, page buttons | Called after the death test, so Ash still respawns while the page is open |
| `marker_get(s, &x, &z)` / `marker_set(s, x, z)` | read or write one marker | `s` 0 spawn, 1..9 posts, 10 chest, 11..14 props |
| `marker_reset(s)` | put one marker back to its default | Uses `POST_DEF`, `PILL_DEF`, `CHEST_X/Z`, `(0, 18)` |
| `marker_label(s)` / `marker_sub(s, buf)` / `marker_col(s)` | the name, the `n OF m` line and the colour | The label starts at x = 180; keep it to 12 characters |
| `map_sx/map_sy(wx, wz)` | world → map pixel | Clamps to the map edge; uses `MAP_SPAN` 120 m around Ash |
| `map_wx/map_wz(sx, sy)` | map pixel → world | Inverse of the unclamped map; used by a pen drag |
| `layout_defaults()` | copies the defaults into the live arrays | Called first in `setup_world()`, before enemies spawn |

## The story (`main.c`)

| Function | Purpose | Gotchas |
| --- | --- | --- |
| `hero` | 0 Ash, 1 Stevie | Read by `person()` for hair and tunic; one skin tone for both |
| `M_ASH[]`, `M_STE[]` | the two mission lists | `ASH_N` and `STE_N` size them |
| `story_update(dt)` | reads the world, sets the flags, unlocks Stevie, starts the ghost | Runs from `step()` and the level page |
| `mission_now()` | the next objective line on the panel | One `if` per mission, in order |
| `draw_steve()` | the ghost, own polygon batch at `POLY_ALPHA(13)` | Restores `POLY_ALPHA(31)` after it or the world goes faint |
| `STEVE_HINT[]`, `STEVE_LOVE[]` | the two dialogue stages | 41 characters per line at most |
| `mission_page()` | fourth page under SELECT | Reached by `page_cycle()`, which counts to 4 |
| `TUNE_HERO` | the HERO row on the game page | Refuses Stevie until `stevieUnlocked` |

## Breath of the Wild landmarks (`main.c`)

| Function | Purpose | Gotchas |
| --- | --- | --- |
| `Landmark { x, z, done }` | one campfire, shrine or tower | `done` is progress, so only the position resets |
| `landmarks_update(dt)` | every field rule: meal, shrine, tower, cold | Runs from `step()` and from the level page, so `A` can test a landmark |
| `draw_fire/draw_shrine/draw_tower` | the 3D props | Relative to Ash, like everything else (rule 7) |
| markers 15, 16, 17 | fire, shrine, tower on the level page | `SEL_N` counts them; add one case to each `marker_*` function per marker |
| `land[3][3]` in `StevSave` | x, z and the flag in the save | Raise `SV_MAGIC` when the record changes shape |

## Music (`source/music.c`, `source/snd.c`)

| Function | Purpose | Gotchas |
| --- | --- | --- |
| `snd_psg_ch(ch, duty, hz, vol, pan)` | one square-wave note on 8..13 | Posts to the mailbox ring and drops when it is full |
| `snd_noise_ch(ch, hz, vol, pan)` | noise on 14 for the snare and hats | One noise channel, so a snare replaces that step's hat |
| `snd_stop(ch)` | silence one channel | Every note is gated, so this runs nearly every step |
| `music_tick(dt)` | steps the pattern on the measured frame time | Never pass 1/60 s, or the tempo follows the frame rate |
| `do_step()` | one 16th: gates, drums, stab, bass and bleep | 0.103 s at 145 BPM |
| `music_fight(near)` | 1 while an enemy is inside 9 m | Track 0 (auto) restarts the track when it changes |
| `music_set/music_get` | the eight rows the page edits | Clamps inside, so a bad value cannot break the mix |
| `music_row(i)` / `music_track_name()` / `music_bar()` / `music_step()` | labels and the live readout | The page footer prints them |


## BoTW look foundation in Legend of Stevie (WP-7.128)

1. Presets live in `ds/engine/stevie3d/source/look_data.h` as `LookPreset LOOK[4][5]`: times dawn/day/sunset/night and
   weather clear/cloudy/rain/storm/haze. Change sky, horizon, sun, cloud, tint, fogAmt, cloudAmt, rain or flash there.
2. `look_update(dt)` advances a 4-minute day and a 45 s weather cycle when the modes are AUTO, crossfades weather in
   2 s and flashes lightning every 5.5 s in storms. `look_apply_now()` writes `lookSky/lookHorizon/lookSun/lookCloud/
   lookFog/lookAmbR/G/B/lookFogEff/lookCloudAmt/lookRainAmt`.
3. Sky geometry in `draw_sky`/`draw_clouds` must stay within 512 m of the camera (s16 vertex range at SC = 1/64).
   Current radii: sky ring 505 m, sun/moon 490 m, clouds 430-455 m. `mpeak` in `mk_mountains` is 0-7 m so the sky
   band is visible above the ridge.
4. TUNE rows 67-69 edit `lookTimeMode`, `lookWxMode` and `lookFogPct`; look state saves in slot bytes 86-91 and the
   panel header prints the current time/weather from `look_time_now`/`look_wx_now`.
5. Test hooks `START_X`, `START_Z`, `PAGE_START`, `SEL_START`, `TUNE_START` stay compile-time only; release defaults
   are 0, 18, 0, 0, 0. To test a fixed look without a hook build, use the TUNE page.


## BoTW cooking in Legend of Stevie (WP-7.129)

| Name | Purpose | Gotchas |
| --- | --- | --- |
| `ING_DEF[ING_N]`, `REC_DEF[REC_N]` in `source/cook_data.h` | six ingredient nodes (name, colour, x, z) and six recipes (two ingredient indices, heal, stam, hearts, cold, colour) | `a != b`; one item per node; edit names/effects here |
| `ingState[ING_N]` | 0 ready in wild, 1 in bag, 2 used and regrowing | drawn only when 0; picked in `story_update`, consumed in `landmarks_update` |
| `ingT[ING_N]`, `ingRegrow` (60 s) | regrow timer for used nodes | ticks inside `landmarks_update`, which does not run while Ash is dead |
| `recipe_ready()` | first recipe whose pair is in the bag and whose count is under `dishCap` | table order decides which pair cooks first |
| `dishCount[REC_N]`, `dish_total()`, `dishCap` (3) | dishes held per recipe | slot bytes 92-95 hold 6 ingredient states (2 bits) + 6 dish counts (3 bits) |
| `coldShieldT` | cold guard seconds from a warm dish | blocks the high-altitude cold damage; shown as `COLD nS` on INV |
| `cook_page()` | COOK tab (page 6): recipes left, ingredients right | 7 tabs now; `page_cycle` counts to `PG_COOK + 1` |


## BoTW elemental chemistry in Legend of Stevie (WP-7.130)

| Name | Purpose | Gotchas |
| --- | --- | --- |
| `CHEM_NODE_DEF[CHEM_N]` in `source/chem_data.h` | five charge stone positions and elements | walking within 1.6 m sets `swordElem` in `story_update` |
| `CHEM_REACT[6][6]` | `[carried element][incoming element]` reaction rows | row 0 / column 0 = no reaction; an `RX_NONE` cell just sticks the incoming element |
| `CHEM_T[6]`, `CHEM_BURN_DPS` | status durations and burn damage per second | fire is damage over time, ice freezes and adds 50% sword damage |
| `swordElem` | 0 none, 1 fire, 2 water, 3 ice, 4 lightning, 5 wind | saved in slot `f3` bits 3-5; clamp > 5 to 0 on load |
| `Foe.elem`, `Foe.elemT`, `Foe.burnAcc` | attached element status on one foe | new fields at Foe offsets 64, 68, 72 (size 76); reset on spawn/wake/death |
| `chem_apply(i, elem)` | reaction lookup, damage, radius spread, status and message | only called on unblocked hits; sets `msgBuf` for reactions and status lines |
| `foe_kill_check(i)` | shared death path (kills, kindKilled, message, clears status) | call after any chemical or burn damage, not only after a swing |
| `look_is_wet()` in `chem_apply` | rain/storm counts as carried WATER | gives CHAIN SHOCK with lightning and STEAM BURST with fire |
| `draw_chem_nodes()` | tall stone pillars with bobbing crystals | keep tall enough (1.6 m) or slopes hide them; call inside `draw_ruins_and_player` |


## BoTW shrine puzzles in Legend of Stevie (WP-7.131)

| Name | Purpose | Gotchas |
| --- | --- | --- |
| `SHRINE_PUZ[4]` in `source/shrine_data.h` | three glyph offsets and required element per shrine | `req` 0 = any sword hit; otherwise `ELEM_*` from `chem_data.h` |
| `shrineGlyph[4][3]`, `swHitGlyph[4][3]` | lit glyph bits and per-swing hit guard | reset `swHitGlyph` in `start_swing` |
| `shrineStamina`, `shrineNeed` | vessel size (+25) and glyphs needed (3) | TUNE rows 70/71; saved in spare slot bits |
| `shrine_glyphs_done(i)`, `shrine_puzzle_solved(i)` | count lit glyphs and compare with `shrineNeed` | clamp `shrineNeed` to 1..3 |
| `light_glyph(s, g)` | element check, set bit, progress/solved message | write messages to `msgBuf` so checks can read them |
| `draw_shrine()` glyph quads | two crossed coloured quads + lit base per glyph | do not use three qboxes per glyph: it pushed frames over one VBlank |


## BoTW enemy camps in Legend of Stevie (WP-7.132)

| Name | Purpose | Gotchas |
| --- | --- | --- |
| `CAMP_DEF[3]`, `CAMP_POST`, `CAMP_WAKE` in `source/camp_data.h` | camp centres, guard kinds, patrol offsets, wake radius | guard kinds use the main.c enum 0 HUSK, 1 BRUTE, 2 ARCHER |
| `FOE_ALL`, `foe[FOE_ALL]`, `swHit[FOE_ALL]` | three plateau foes plus six camp guards | keep `FOE_N` loops for save/settings/level page; use `FOE_ALL` for combat/draw/collision |
| `Foe.camp`, `Foe.campSlot` | which camp a guard belongs to (255 = normal foe) | `foe_post(i, p, &x, &z)` handles both normal posts and camp posts |
| `foe_init_all()` | resets all 9 foes; cleared camp guards start dead | call after `slot_unpack` in `slot_start` |
| `campCleared[3]`, `campChest[3]`, `campReward` | camp clear flags, chest opened flags, max HP reward (20) | saved in bytes 80 bits 4-6, 81 bits 6-7, 84 bit 6; byte 83 is staminaMax high byte |
| `draw_camps()` | tent, camp fire and reward chest within 26 m | keep prop boxes lean; far camp guards skip `foe_update` beyond 40 m |


## BoTW regions, tokens and spin attack in Legend of Stevie (WP-7.133)

| Name | Purpose | Gotchas |
| --- | --- | --- |
| `REGION_DEF[8]` in `source/region_data.h` | eight region names and one token position each | 4 x 2 grid: 96 m columns, north row z >= 0, south row z < 0 |
| `region_at(x,z)`, `regionMask`, `regionCur` | current region and discovered bits | north row 0..3, south row 4..7; saved in slot byte 19 |
| `tokenMask`, `token_count()` | collected token bits and count | saved in slot byte 25; all 8 bits unlock the spin |
| `spinUnlocked`, `spinTime` | spin attack unlock flag and 0.55 s duration | derived from `tokenMask == 0xFF`; no extra save bit |
| `start_swing(2)` / `swHeavy == 2` | 360-degree spin: 35 stamina, 2 wear, 3.6 m reach | use `minDot = -1.01f` so a foe directly behind (dot -1.0) is hit |
| `draw_region_tokens()` | uncollected tokens as two crossed gold quads within 26 m | keep it to two quads per token for frame pacing |

## BoTW TUNE rows for new content in Legend of Stevie (WP-7.134)

- `ds/engine/stevie3d/source/main.c`: `TUNE_COOK_TIME` (71), `TUNE_REGROW` (72), `TUNE_DISH_CAP` (73),
  `TUNE_CHEM_FIRE` (74), `TUNE_CHEM_WATER` (75), `TUNE_CHEM_ICE` (76), `TUNE_CHEM_SHOCK` (77), `TUNE_CHEM_WIND` (78),
  `TUNE_BURN_RATE` (79), `TUNE_CAMP_REWARD` (80); `TUNE_N` is 81. `tune_get/def/lo/hi/step/set/label` handle the
  new rows; `chemT[6]` and `chemBurnDps` are live variables replacing `CHEM_T`/`CHEM_BURN_DPS` reads in `chem_apply`
  and `foe_update`.
- `tune_pack_slot()` packs 29 bits (cook 3, regrow 3, dish 2, five timers 15, burn 3, camp 3) plus flag bit 31 into
  slot byte 24, upper bits of look bytes 86/87/89/91, byte 80 bit 7, byte 84 bit 7, byte 85 bits 6-7 and ingPack
  bits 30-31. `slot_unpack` reads the flag; old saves load defaults.
- Ranges: cook 0.5-4.0 step 0.5; regrow 10-80 step 10; dish cap 1-4; timers 1-8; burn 1-8; camp reward 5-40 step 5.

## BoTW pixel face art in Legend of Stevie (WP-7.135)

- `ds/engine/stevie3d/source/face_data.h`: `FACE_DEF[3]` (FACE_ASH 0, FACE_STEVIE 1, FACE_STEVE 2), each with 16 row
  strings of 16 chars (`.` clear, `0`..`7` palette) and `pal[8]` RGB15 colours. Edit rows or palette to change art.
- `ds/engine/stevie3d/source/main.c`: `draw_face(who, x, y, sc)` fills a dark panel and draws each run of one colour
  as one rect. Called from `draw_title` (Ash at 18,120 and Stevie at 206,120, scale 2), `draw_slots` (face at 22,y+4
  scale 1; text at x=44) and `ui_overlays` talk box (face at 10,123 scale 2; text wraps at x=48, maxc 32).
- `ds/engine/stevie3d/face_check.py` samples bottom-screen pixels from screenshots (bottom screen starts at y=192 in
  the 256x384 stacked screenshot) and checks hair/beard/robe colours in the face boxes.

## Story structure in Legend of Stevie (WP-7.136)

- `ds/engine/stevie3d/source/story_data.h`: `STORY_ACT[4]`, `STORY_INTRO[3]`, `STORY_ENDING[5]`, `HOLLOW_NAME`,
  `HOLLOW_X`, `HOLLOW_Z`, `HOLLOW_HP_DEF`, `HOLLOW_DMG_DEF`.
- `ds/engine/stevie3d/source/main.c`: `storyFlags` bits `SF_INTRO` 1, `SF_MIDPOINT` 2, `SF_HOLLOW_AWAKE` 4,
  `SF_HOLLOW_DEAD` 8, `SF_ENDING` 16; `story_act()` returns 0..3; `story_update(dt)` handles the intro timer,
  midpoint twist, mission flags and `hollow_update(dt)`; `hit_hollow(heavy)` applies sword damage and starts the
  ending; `draw_hollow()` draws the boss; `ui_overlays()` draws the intro card, boss bar and ending pages.
- `mission_now()` / `mission_target()` continue past the guardians to the eight tokens, Stevie's memories and the
  Hollow King. `mission_page()` shows the act, villain, state, both mission lists, counts and the next step.
- `SLT6` (`0x36544C53`) saves story flags in the upper 4 bits of `maxhp` (bits 0-3) and bit 12 of `hp` (bit 4);
  `staminaMax` bits 11-14 hold the boss HP code (100 + 50*code) and `hp` bits 13-15 hold the boss damage code
  (5 + 5*code). `slot_ok()` also accepts old `SLT5` (`0x35544C53`); old saves load flags 0, or midpoint+awake if
  Stevie was already unlocked. `slot_summary()` sets `SlotInfo.ending`; `draw_slots()` shows `PEACE`.
- TUNE rows 81/82 (`TUNE_HOLLOW_HP`, `TUNE_HOLLOW_DMG`) edit `hollowHpMax` and `hollowDmg` live and save.

## Pre-rendered graphics (WP-7.137)

- `ds/engine/stevie3d/gen_assets.py`: generates `data/tex_*.bin`, `title.bin`, `ui_bg.bin`, `icons.bin` as
  little-endian RGB555 with bit 15 opaque (1) / transparent (0).
- `main.c`: `load_tex()` copies ROM data to aligned RAM and uploads with `glTexImage2D`; `terrain_tex_for()`
  picks a tile per 24 m sector; `terrain_tint()` keeps sand/ash/stone/snow neutral; `draw_terrain()` binds the
  tile per sector; `draw_trees()`, `draw_clouds()` and `draw_sky()` draw textured billboards; `draw_title()` uses
  `title_bin`; `draw_ui_bg()` uses `ui_bg_bin`; `draw_icon(idx, x, y, size)` draws a 16x16 icon at 12 or 16 px
  with transparent texels skipped and run-length rects.
- `draw_sparks()` draws six bright quads at `sparkX/sparkZ` while `sparkT > 0`; `hit_foe()`, `hit_guardian()` and
  `hit_hollow()` set `hitStop`, `shakeT`, `sparkX/Z` and `sparkT`; `render()` applies the camera shake.
- `ds/engine/stevie3d/gfx_check.py` checks the assets and screenshots in DeSmuME.

## ICW friendship, enemies, family perks and partner dance (WP-7.138)

- `ds/icw_source/source/world.c`: `npc_pts_set()` clamps -9..9. `npc_tier()` returns 5 move-in, 4 dating,
  6 family (p>=9), 3 close (p>=7), 2 friend (p>=4), 1 acquaintance (p>=1), 0 stranger/cold, -1 enemy (p<=-4).
  `friend_label()` draws `ENEMY n`, `COLD n`, `STRANGER`, `FRIEND n` or `FAMILY` on the phone talk box.
- `tier_greet()` and `talk_line_text()` add cold/enemy lines and four family lines (family, tip hint, workplace
  discount hint, protection). Enemy lines are used for any negative points; the `ENEMY n` label starts at -4.
- `npc_extra()`: EXT_INSULT (-3) for non-partners with p > -9; EXT_APOLOGIZE (+2) when p < 0; EXT_TIP and
  EXT_GIFT at family; sleeping offer at k0/k1; date/favour as before. Every interaction changes points except
  tip/gift at the capped family tier; car hit -3, breakup -2, favour -1.
- Janice (fs 46, love slot 1, work 0) and Rhonda/Ronda (fs 26, work 0) use `sleep_candidate()` /
  `sleep_offer()`: 50% chance each talk when p>=4 and dating<0, any player sex; `WORLD_SLEEP_FORCE` overrides.
  `EXT_SLEEP` runs `sleep_run()` (3 beats), sets `dating=fs`, +2 points and `lover` when applicable.
- Family gift: `CLUB_FAMILY_GIFT` is bit 7 of `club_num` (saved, same 456-byte SaveData). `EXT_GIFT` gives
  $120 once per day; `life_advance()` clears the bit at each new day. `family_discount_pct(room_id)` returns
  25 when any family member's `work` building is a K_ROOM with that room id; rooms.c `room_disc` applies it
  to buy/shop/meal/drink/tip/lap prices and draws `FAMILY -25%` in the room header.
- Home lap dance: `apt_fill()` adds `U_HOMELAP` at (-1.6, 0.4) when `dating>=0`; `home_lap_run()` reuses
  `lap_pose()`, `lap_yaw()`, `LAP_*` with `partner_look(fs)`, no bouncer, no catch, no money and no bill.
- EWRAM: `town_geom_pool` is 24000 u32 words (was 26000); `alt_used` measured 6138 words in Ponyville.

## ICW NPC work values and family workplace checks (WP-7.139)

- Every `NpcDef` in `ds/icw_source/source/town_data.h` sets `.work` explicitly: `-1` for people with no
  job (no workplace discount or tip) or the building index in that district's `B_*` array where they work.
  `family_discount_pct(room_id)` skips `work < 0` or out of range and returns 25 only when that building is
  a `K_ROOM` with the matching room id. `family_tip()` uses the room id for a workplace tip and falls back to
  the generic friendship tip when there is no room; `talk_line_text()` uses the no-shop family line when
  `work < 0`.
- Working town NPCs given explicit indices in WP-7.139: CODY 2 (Goodwill), JO 1 (Gas and Garage), NORM 0
  (Storage 1-12), WES 1 (Chicken Coop), DOORMAN 0 and TINA 0 (The Palomino), SAL 4 (Pawn and Pawn).
- `ds/icw_source/tools/audit_town.py` checks all `NpcDef` entries set `.work` and stay in `-1..nb-1`,
  alongside the existing building overlap, door and NPC-inside-wall checks.

## ICW jobs across districts and rentable homes (WP-7.140)

- `rooms.c` job tables now hold 13 jobs (`JOB_COUNT`): existing MART 0, GOODWILL 1, GYM 2, DINER 3, BUFFET 4,
  WALTON 5, plus AUTO 6 GARAGE HAND $48/7 days (room 21, Blocks/West End/Route 9 gas stations and body shop),
  LAUNDRY 7 LAUNDRY CREW $32/7 (room 26, Blocks/West End), FARM 8 FARM HAND $34/7 (rooms 12, 27, 28),
  PAL 9 CLUB STAFF $36/7 (room 13), BELTS 10 BELT SHOP HAND $46/14 (room 14), PAWN 11 PAWN SHOP CLERK $38/7
  (room 25) and PIZZA 12 PIZZA CREW $34/7 (room 8, Plaza). Each hiring room has U_JOB HELP WANTED and
  U_SHIFT clock-in markers; shifts bank `JOB_PAY[job] + work_rate()/2`, once per day, paid on payday.
- `rooms.c` room 29 `YOUR HOUSE` joins room 16 `YOUR APARTMENT`; `is_home_room(id)` is 16 or 29 and both
  use the shared `apt_fill()` furniture/uses and home routines (bed, adjust/arrange, snack, partner dance).
  `auses[14]` holds bed/window/bag/kitchen plus all purchased decor and the dating marker without overflow.
- `world.c` `HOMES[HOME_COUNT]` (6 entries: name, room, deposit, weekly rent): BLOCK 7 APARTMENTS (16, 300, 50),
  LAKEWOOD LOFTS (16, 350, 60), WEST END APTS (16, 250, 40), MAPLE ST HOUSES (29, 400, 70), HOUSE 9
  (29, 350, 60), CREEK HOUSE (29, 300, 55). `POWER_WEEK` stays 20. `rent_home_of(b)` matches a door by
  building name; `life_home_id()` = `(apartment >> 1) & 7`; `life_home_room()` = `HOMES[hid].room`.
- `apartment` (saved u8) packs bit 0 rented and bits 1-3 home id, so SaveData stays 456 B. Old saves with
  `apartment == 1` map to home 0; `caw.c apply_save` clamps unknown home ids to 0. Renting checks deposit,
  subtracts it, sets `apartment = 1 | (home_id << 1)` and `life_rent_day = day_no + 6`; another rental while
  housed says `YOU ALREADY RENT A PLACE.`; the prompt shows `For rent. Deposit $N, rent $N a week plus power.`
- Rent in `life_advance()` charges `HOMES[hid].rent + POWER_WEEK` when `day_no > life_rent_day`; if short,
  `apartment = 0`, `movein = -1`, lock clears and the note says `YOU ARE BEHIND ON THE RENT.`
- Marker selection in `rooms.c` `room_run()` picks the nearest use inside 1.5 m, so closely spaced signs and
  shifts (1.2 m apart) resolve correctly; previously the last marker in range won.
- `town_geom_pool` is 16000 u32 words (was 24000). Measured `alt_used`: South Farm 9581 max, Blocks/West End 8341,
  Lakewood 6138, Plaza 5762, Storage 5960, Ponyville 5199, Holler 4942, Route 9 4931, Far Field 4895, Creek 4540.

## Tony Soprano level cut scenes and crew faces (WP-7.141)

- `crew_style(Look *lk, int who)` in `skate3d.c`: 0 Tony, 1 Junior, 2 Paulie, 3 Chris, 4 Vito; body build, top,
  pants, boots, accent, skin, hair colours, `hairstyle` (`HAIR_BALD` for Junior) and `faceTex = sk_face_tex(who)`
  (cached 64x64 RGB555 wraps from `SKFACE_TAB[5]`). `set_sk_look()` uses it for campaign play; `level_cutscene()`
  builds `cs_look[0]` (Tony) and `cs_look[1]` (the level's friend: `CS_FACE[lvl]` = 0->3 Chris, 1->1 Junior,
  2->2 Paulie, 3->4 Vito).
- `CS_TALK[4][4]` (who 0 Tony / 1 friend, line text), `CS_FRIEND[4]`, `CS_LVL[4]` and `level_cutscene(int lvl)`:
  builds the two looks, calls `scenes_build()`, sets `scene = lvl==0 ? 1 : lvl==2 ? 2 : 3`, `hide_rider=1`,
  `cam_on=1` and the per-scene camera, then runs 4 lines of up to 110 frames each (A or touch next line, B or
  START skip; waits for released buttons before line 1 and before returning to play). `skate_boot` calls it
  when `CAMP_N && !free_mode` (also `-DCS_TEST=1..4` for direct testing).
- `extras_level_cutscene()` (called from `scene_extras()` while `cs_play`): draws the two actors (`cs_actor`,
  `draw_wrestler` at LOD 0) and live props (`cs_bill`, `cs_roll`, `cs_slice`) animated by `cs_t`, in the scene
  camera matrix like `extras_pool`/`extras_club`. `cs_dialog_paint()` draws the bottom card: title strip, level
  tag, portrait via `face_to_portrait(SKFACE_TAB[face], port)` doubled to 92x92, speaker name, `n/4`, wrapped
  line (`cs_draw_wrapped`, 136 px), and `A: NEXT LINE    B: SKIP SCENE`.
- `ds/tools/gen_skate_faces.py` reads `ds/engine/skate3d/refs/faces/*_face.png` and writes `source/skate_faces.h`:
  face squeezed into the head UV window u 17..47 / v 11..57; rows 0..10 and side columns use the hair colour
  (forehead skin for bald Junior); Junior's glasses are black rounded boxes at cx 0.373/0.620, y 0.408 (outline
  34 px at 1024) plus bridge and temple arms; Paulie gets a black hair cap (hairline 0.25 + 0.22*((fx-0.5)/0.30)^2)
  with grey side streaks and striped side fill; Tony/Chris/Vito get brown hair caps (colours in `spec`).

## Tony Soprano trick recognition and live move callout (WP-7.142)

- `call_name[64]`, `call_pts`, `call_t`, `call_bank` (0 move, 1 banked, 2 bail), `bank_base`, `bank_mult` in
  `skate3d.c`: `add_trick` sets the move name and points for 100 frames, `bank` sets `BANKED!` plus the total and
  base x tricks for 130 frames, `bail` sets `BAIL!` for 100 frames; reset in `skate_game()`, `call_t` ticks down each
  frame.
- `spin_side(float s)` returns `FS` for negative spin (LEFT) and `BS` otherwise; `spin_name(b, n, half, base, sp)`
  builds `FS 180`, `FS 360 INDY` and similar for the live air label and the landing trick name. Half turns step in
  180 degrees with the reference 132-degree grace.
- `flip_trick(dirx, diry, kh)` returns the base flip; `double_flip(base)` returns the table DOUBLE KICKFLIP (input
  17) or DOUBLE HEELFLIP (input 18) row. A chained Y in the air adds `DOUBLE ` or `TRIPLE ` once to the base name
  and pays the double row's points for kick/heels or base points x flip count otherwise.
- `ov_font_init()` builds the 256x128 `GL_RGB256` atlas from `font_ui_bin` (16x16 cells, 95 glyphs): texels are
  index 0 (clear, `GL_TEXTURE_COLOR0_TRANSPARENT`) or 1 (white); palette 0 is transparent and 1..255 are `0x7FFF`, so
  the vertex colour tints the glyphs; `ovx/ovy` map 256x192 onto the 48-degree perspective view at
  z -0.21 (inside the 0.2 near plane); `ov_rect` and `ov_text` emit the strip and glyph quads; `trick_overlay()` is
  called at the end of `skate_draw()` before `glFlush(0)`. The strip is y 138..192: row 1 move name + points, row 2
  combo tally or base x tricks.

## Tony Soprano cut scene photo portraits and face-wrap hair (WP-7.143)

- `SKPORTRAIT_TAB[5]` in `skate3d.c` (from `skate_faces.h`, 92x92 RGB555 `SKPORTRAIT_0..4`, `SKPORTRAIT_W` 92):
  Tony, Junior, Paulie, Chris and Vito dialogue photos cropped from the owner's cut scene photos in the repo root
  (`tony cutscene.jpg`, `Juniorcutscene.webp`, `paulir cutscene 2.jpg`, `Chris cutscene.webp`, `vito cutscenes.jpg`).
  `cs_dialog_paint()` blits the 92x92 portrait 1:1 at (12, 45) inside the 104x104 frame (x 6..109, y 39..142);
  text starts at x 116 with width 130. It no longer calls `face_to_portrait(SKFACE_TAB[face])`.
- `SKFACE_0..4` are 128x128 (`SKFACE_W` 128) cylindrical maps: `sk_face_tex()` loads 128x128 and `crew_style()`
  sets `lk->face2x = 1`, so `wrestler.c` uses 2x texture coordinates and skips the old nose/goatee boxes. The face
  window is u 38..90, v 20..124; hair is painted only above a natural hairline (Tony/Chris/Vito short brown, Tony
  and Vito grey temples; Paulie dark swept-back top with silver wings; Junior bald with rounded black glasses);
  the back and sides use the window edge colours plus a hair cap down to the nape.
- `ds/tools/gen_skate_faces.py` writes both sets: `hairify()` paints hair/glasses on the 1024 wrap, `build_wrap()`
  makes the 128 map, `build_portrait()` crops the cut scene photos to 92x92 with contrast/colour/unsharp, and
  `quant555()` uses a 4x4 Bayer dither. `SKATE_FACE_PREVIEW=path` writes a check sheet (maps, approximate 3D heads,
  portraits).

## Tony Soprano Bada Bing dancers (WP-7.144)

- `make_walkers()` builds `walker_look[DANCER_N]` (`DANCER_N` 4): four `fem=1`, `bikini=1`, `sleeveless=1`
  dancers with builds 1.22..1.28 (Ronda's ICW female-wrestler build), heights 0.92..0.95 and four hairstyles
  (`HAIR_CURLY`, `HAIR_LONG`, `HAIR_PONY`, `HAIR_BUN`). `walker_look` is still built in `set_sk_look()`.
- `Dancer DN[4]` holds x, z, yaw, speed, ph, avoid and avoid_dir. `walkers_reset()` starts them at
  (-12.6, 0.6), (-9.8, 2.2), (12.6, 0.6) and (9.8, -1.2) on the Bada Bing park level (`CAMP_I == 2`).
- `walkers_tick()` implements the Pac-Man ghost target chain: dancer 0 (Blinky) targets the player's right
  side (`sx + fz * 2.4`, `sz - fx * 2.4`, where `fx/fz` is the player's heading); dancers 1..3 target a point
  1.35 m behind the dancer before them with a small alternating side offset. Speed is capped at 0.032 m/frame
  for the leader and 0.030 m/frame for followers (about 1.8-1.9 m/s), with acceleration and a 5 degree/frame turn
  limit. `dancer_ground()` uses `surf()` so they follow ramps and stay on the ground; a blocked step tries +/-60
  degrees and sets `avoid`/`avoid_dir` for 28 frames to arc around ramps and blocks. Bounds are `AX - 4` and
  `AZ - 6`. Touching a dancer still bails with `WATCH THE LADIES!`; the ped-prop check in the input loop uses
  all four.
- Movement and dance poses: `dancer_walk_pose()` is a human walk cycle (hip sway, arm swing, `solve_legs`);
  `dancer_move_pose()` adapts ICW `lap_pose()`'s six moves (slow sway, look back, chair dip, close sway, spin,
  final dip) to standing dancers with `solve_legs` keeping the feet on the ground; `dancer_move()` gives each
  dancer a 110-frame move slot and `dancer_dance_pose()` blends the previous move for the first 15%.
  `walkers_draw()` blends walk and dance poses by speed, adds the spin yaw for move 4, and draws at
  `dancer_ground()` height.

## Tony Soprano clean trick callout (WP-7.145)

- `bank()` keeps the score and the bottom-screen `base x count = total` message, but no longer sets `call_name`
  to `BANKED!`, `call_t = 130` or `call_bank = 1`; only the bottom-screen message shows the banked score.
- `trick_overlay()` draws only the move name, points, combo line and `BAIL! / COMBO LOST` over the 3D top screen.
  There is no `ov_rect` backing panel and no `POLY_ALPHA(29)` dark rectangle or colour bar behind the text.
- `ov_text()` draws each glyph twice: first a 1 pixel black drop shadow offset by (1, 1), then the coloured
  letter, so the transparent overlay stays readable over the scene.

## WP-7.146: two-storey mall, BALCONY GAP and dancer shoppers

- `xtras_setup()` case 4 builds the mall collision: two balcony decks at y = 3.2 m (`XB` floor boxes x -14.6..-8.6
  and 8.6..14.6, z -19..25.8), solid boundary blocks behind the shops and food court, columns, fountain basin,
  two kickers, the `FOUNTAIN JUMP` gap and four escalator wedges (`xw_add(-13.9,-11.7,12.5,20.5,D,...,-1)` etc.).
  `is_mall` is `CAMP_N && CAMP_I == 4`; `nXB = 21`, `nXW = 6`.
- `geo_mall()` draws the room: shell and ceiling (H 9.2), skylight strips, floor accent paths, balcony slabs and
  fascia, railings (posts + top rail + glass), four columns, eight storefront bays per side per floor, side signs
  via `mall_sign_x()` (`BOOKS`, `CAFE`, `TOYS`, `PIZZA`), food court portal and `FOOD COURT` sign, `THE MALL`
  entrance sign at z 25.8, six food counter stalls, four tables with benches, planters, fountain, escalators.
- `mall_drop` is set when `air_t == 1 && is_mall && sy > 2.4f`; `land()` awards `add_trick("BALCONY GAP", 1500)`
  when `is_mall && mall_drop && sy < 2.0f`, then clears the flag. `bail()`, `xtras_setup()` and `skate_game()`
  clear it too, so only a real drop from the upper floor scores.
- `SHOPPER_N 4` shoppers (`SH[]`) reuse the Bada Bing dancer looks (`walker_look[k]`): `shoppers_reset()`,
  `shoppers_tick()` and `shoppers_draw()` run only when `is_mall`; they walk along the ground concourse, 
  upper balcony (y 3.2) and the food court, drawn with `draw_wrestler(&walker_look[k], ...)` in a walk pose and
  no player collision. Guards were generalised to line-segment patrols (`Guard` x0,z0,x1,z1) with three routes.
- `cam_hit()` uses the mall room bounds and dips under the balcony; `map_build()` uses `map_sc = is_mall ? 1.75f :
  3.5f` so the 76 m mall fits the minimap. `NR.SKATE_MALL` has `arena {ax:38, az:34}`, spawn `(0, 19.8)`, yaw 180,
  two ground rails and seven letters; ramps/obs are empty in the kit (mall geometry comes from `xtras_setup`).

## WP-7.147: Legend of Stevie opening/midpoint cutscenes, goal guidance and touch input

- Cutscene state in `main.c`: `CUT_NONE 0`, `CUT_INTRO 1`, `CUT_MIDPOINT 2`, `cutMode`, `cutPage`, `cutT`;
  `cutPages(mode)` returns `STORY_INTRO_N` (6) or `STORY_MID_N` (2); `cut_end()` clears the mode, restores the
  camera, sets `SF_INTRO` and restarts the intro hint message.
- `story_data.h` holds `STORY_INTRO_HEAD`, `STORY_INTRO`, `STORY_INTRO_FACE` (0 Ash, 1 Stevie, 2 Old Man Steve,
  -1 none) for the six opening cards and `STORY_MID_HEAD`, `STORY_MID` for the two Hollow King waking cards.
- `slot_start()` starts `CUT_INTRO` only for a new game (`!valid && !(storyFlags & SF_INTRO)`); `story_update()`
  starts `CUT_MIDPOINT` the first time `SF_MIDPOINT` is set; loading a save sets `cutMode = CUT_NONE`.
- `step()` handles cutscenes before gameplay: A, RIGHT or a tap turns the page; B, START or SELECT skips (SELECT
  falls through so it still cycles the page); the camera orbits (`camyaw = 0.35f + cutT * 0.09f`, `campitch 0.30f`,
  `render()` dist 8.0 m); gameplay does not run while a cutscene is showing.
- `draw_cutscene()` draws the bottom-screen card: dimmed `title_bin` art, gold-framed dark panel, heading, wrapped
  body, optional `draw_face(face, 16, 58, 3)` portrait, page dots and "A / TAP: NEXT / B / START: SKIP". `hud()` calls
  it after `ui_overlays()` and the main loop redraws every frame while `cutMode != 0`. The ending pages use the same
  dimmed art and gold frame.
- Guidance: `mission_now()` returns "NEXT: TALK TO OLD MAN STEVE" while `!slate && ghostStage == 0`; the matching
  branch of `mission_target()` returns Steve (2, 15.8) before the chest, so the gold beacon and map marker point at
  him first. `inv_page()` draws a gold arrow (camera-relative) and distance in metres to the current goal at the
  right of the NEXT line. `dbgGoalX`/`dbgGoalZ` (volatile) record the last goal for checks.
- Touch: `step()` takes the ten plain buttons from libnds (`keysHeld()/keysDown() & 0x03FFu`) and X/Y from the ARM7
  mailbox; the pen is read from `mb->keyxy & KEY_TOUCH` and `mb->rawx/rawy/px/py`, and `touchPosition` is filled in
  its real order (`rawx, rawy, px, py`). A tap fires on the first frame with a valid spot (`rawx && rawy &&
  px < 256 && py < 192`) or on release if seen. The pause menu rows also answer taps.
