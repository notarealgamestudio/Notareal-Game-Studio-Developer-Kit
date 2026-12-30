# NORTH MEMPHIS - the GTA frame on DS (MS-27, 2026-12-30)

The owner asked for the gameplay to work like GTA, as close as the Nintendo DS allows, and linked
`https://github.com/topics/gta-6-gta6-pc-port` as possible design help. That page is only a GitHub topic list of
unofficial "GTA 6 PC port" repos (several look like fake port or fix downloads). It has no rules, design or code
worth using, and nothing from it goes into the game. The frame below comes from how GTA plays (on DS that is
GTA: Chinatown Wars: a compact city, wanted stars, car theft, missions, radio) fitted to this engine and to the
sigil recipe in `NORTH_MEMPHIS_REPLAN.md`. The recipe stays the mission chain: the GTA layer is how the city,
the cars, the police and the waypoints around it work.

## 1. What GTA is, cut down to what a DS builds

| GTA pillar | North Memphis on DS |
|------------|---------------------|
| Open city you can roam | Four 80 x 80 m blocks (Smokey City, Frayser, Raleigh, Hyde Park) with real streets, sidewalks and enterable buildings. Drive to a road end to load the next block. |
| Cars everywhere | 1 car rolling down the road + 1 parked car on the block + the player's Regal. A takes any of them. The paint comes with the car (5 paints). |
| Wanted stars | HEAT 0..5, shown as five stars on the HUD. Crimes add stars; the MPD car chases you at 2+; BUSTED at close range. |
| Missions and blips | The recipe is the mission: one gold waypoint ring in the world and one blinking blip on the radar. Leader -> press at the TAPE LAB -> sell on the corner -> next leader. |
| Radio | L in the car flips K-BLK 97.1 (block track) -> SIGIL TAPE 108.9 (your studio track) -> radio off, with the ON AIR popup. |
| Money and shops | Cash from sales and bosses; corner store (dubs, $8 hot plate = full HP) and record shop (studio gear, $80..$300); enterable interiors. |
| WASTED / BUSTED | WASTED: lose $50, wake at the corner with full HP. BUSTED: $25 per star, HEAT cleared, you step out of the car. |
| Save | Autosave on kills, sales, gear, road travel and after a respawn; 3 slots on the pause screen. |

## 2. Controls (DS buttons only)

On foot: D-pad UP/DOWN walk, LEFT/RIGHT turn the view, B run, A enter door / shop / sell / get in a car,
R fire at the nearest crew member (hold R on a fresh body records the sample), L change gun, START pause.
In a car: UP gas, DOWN brake/reverse, LEFT/RIGHT steer, A get out, L radio, R drive-by, START pause.
Touch is used inside the studio desk and shop menus.

## 3. Cars and car theft

- Every block has a parked car on the kerb and one car in the road lane. A within 2.65 m of any car you do not
  own **steals it** (the prompt reads `A: JACK THE CAR` / `A: TAKE THE PARKED CAR`).
- The car you leave stays parked where it was. The stolen car becomes the car you drive, with its paint.
- **Car theft = +1 HEAT star** (`CARJACKED. THE DRIVER BAILED...`).
- Driving: 0.42 top speed (0.56 with the CAR gear), walls stop the car, the car knocks people down.
- **Running a pedestrian down = +1 HEAT star** (a witness calls the MPD).
- **Running a crew member down:** a car at 0.06+ m/frame hurts the crew (`street_car_hit()`, damage = speed x 150
  + 30 against the same hp they have on foot: a 0.42 hit kills a guard and hurts a leader; top speed 0.56 with
  the CAR gear kills a leader in one hit). A crew kill by car goes through `kill_enemy()`: same +1 HEAT, same
  cash reward, fresh body to record.
- Drive to an open road end to travel to the next block; the road layout decides where you arrive.

## 4. Wanted (HEAT) rules

| Crime | Stars |
|-------|-------|
| Kill a crew member or producer (on foot or with a car) | +1 |
| Sell a cursed dub (corner or counter) | +1 |
| Steal a car (parked or traffic) | +1 |
| Run a pedestrian down with a car | +1 |
| Cap | 5 |

MPD response (one white squad car with the blue and gold stripe):

| Stars | MPD |
|-------|-----|
| 0 | Ambient patrol only. Nothing happens. |
| 1 | The patrol slows beside you and warns you once (`KEEP CLEAN`). No fine. |
| 2-3 | A squad car is sent within about 4 s (`cop_t` is capped to 240 frames while you are at 2+). In sight means within 28 m at 2+ stars: it steers at you at 0.30 m/frame (2 stars) or 0.32 (3 stars), 7 deg/frame, and a wall turns it. Out of sight it drives to the last place it saw you and searches there; it does not steer at you. |
| 4-5 | Same chase, faster (up to 0.38 m/frame). |
| BUSTED | Squad car within 2.7 m on foot, or within 3.4 m in a car slower than 0.10 (a parked or crawling car; 2.2 m at speed). Fine $25 per star, HEAT cleared, WASTED/BUSTED banner, you are pulled out of the car. On foot you cannot outrun a squad car; use a car to break line of sight. |
| Evade | While the squad car has you in sight (within 28 m) your stars do not cool off. Out of sight it goes to your last seen spot and stops there; stay out of sight for 6 s (360 frames): one star off and the squad leaves (`YOU LOST THE MPD. ONE STAR OFF.`). The 60 s quiet timer also takes one star at a time. |

DS limit: one squad car, no police on foot, no helicopters or road blocks, no cop gunfight. BUSTED is the
police failure state; WASTED comes from the crews.

## 5. Waypoint and mission trail (GTA blips)

One place matters at a time. `objective_update()` picks it every frame and `street_hud`/`world` show it:

| State | Waypoint | Colour |
|-------|----------|--------|
| Sample on the deck (`ec_sample_val > 0`) | The studio door in this block (`TAPE LAB` in Smokey City). In a block with no studio: the road exit that leads toward Smokey City (Raleigh -> Frayser -> Smokey City). | Amber (Gold when it is the road out) |
| Dubs in stock (plain or cursed) | The nearest corner buyer. | Green |
| Empty hands | The nearest live producer leader whose master is not captured yet (`ec_masters` bit clear); if no leader is alive, the nearest live crew member of an uncaptured master; if all 8 masters are taken or no crew is left, the studio door, then the road out. | Gold |

The waypoint is drawn twice: a pulsing ring with a thin light column on the ground in the 3D world, and a
blinking blip on the bottom-screen radar. It is the only on-screen objective marker; no arrow clutter.

## 6. What stays cut or unsupported (DS limits)

- No multiple 3D car models with different handling: all cars are the same Regal body in five paints.
- No traffic AI with collision avoidance or car-to-car crashes: 2 cars per block, one lane loop, one parked.
- No streaming city: 4 blocks of 80 m, loaded at the road ends; no interiors outside the studio, shops and the
  old houses that are still in the code.
- No voiced or rendered cutscenes beyond the existing opening film; story text stayed cut (MS-20).
- No multiplayer, no second island, no boats, no aircraft, no wardrobe.
- No police on foot, no cop cars shooting, no 5-star tactical response beyond a faster squad car.

## 7. Where it lives in code

- `world.c`: `Car`/`TCar` (2-car pool, 5 paints), `near_car`/`near_tcar`, `jack_car()`, `car_draw()` paint,
  `traffic_init()` (per-block parked spot), `car_hit_people()` (witness HEAT, calls `street_car_hit()`),
  `leave_car()` (step out shared by the A exit and the BUSTED pull-out), `cop_*` (patrol, chase, last seen
  spot `cop_lsx/cop_lsz`, evade, BUSTED), `objective_update()`/`objective_draw()` (enum `OBJ_NONE`,
  `OBJ_LEADER`, `OBJ_PRESS`, `OBJ_SELL`, `OBJ_ROUTE`), radar blips and the bottom prompt.
- `street.c/.h`: `street_heat_add()`, `street_heat_keep()`, `street_gang_target()` (skips captured masters:
  1 leader, 5 crew, 0 none), `street_car_hit()` (moving car hurts/kills crew), `st_buy_x/z`; MS-28 adds the crew
  state machine (`gang_state`/`gang_alert`/`gang_shot`/`gang_wep`/`gang_die`), the crew gun table `CWPN`/`CWR`/`MWEP`,
  `death_play()`, `street_gun_event()`/`street_gunshot()`. `world.c`: `Npc.fear` panic on gunshots.
- `econ.c/.h`: `econ_heat_add()` (host-testable star cap), existing price/FEAR/GEAR numbers.
- `ds/tests/test_econ.c`: HEAT add/cap check (38 checks ALL OK).
- `ds/tests/north_replan_probe.py`: 51 checks: recipe checks plus waypoint states (including the skip of a
  captured master), parked-car theft, driving the stolen car, witness HEAT, BUSTED in the car (pulled out)
  and on foot, the MPD steering at the player at 2 stars, and evade (last seen spot search, 6 s = one star
  off and the squad leaves).

## 8. Not yet done (next GTA-frame tasks)

- Crew cars that ram or shoot; drive-by aimed at a crew in a car. Car hits on the crew work (`street_car_hit()`)
  but are not in the probe yet. Crew guns on foot are done in MS-28 (section 9).
- GTA-style side jobs on the radar (a dealer's delivery, a rampage), mission-passed cash banner.
- FEAR mix on the car radio and diegetic corner boomboxes (MS-22 remainder).
- Real Memphis map with Four Corners, Riverside, the Pyramid (MS-23), all 8 masters (MS-24), endings (MS-25).
- Several squad cars at 4-5 stars and cop cars taking crash damage.

## 9. Crew weapons, NPC states and death samples (MS-28)

Research and sources: `docs/plan/NORTH_MEMPHIS_NPC_WEAPONS.md`. GTA: CW and GTA V numbers are used only as shape
(weapon tiers, ranges, fire rates, accuracy, and pedestrian flee/cower states); no GTA code or files are used.

- **Crew states (`street.c`, `gang_state[N_DIST][N_ENEMY]`):** `ST_GUARD` (walk home at 0.022 m/frame, face the
  player) -> `ST_CHASE` (dist < 15 m or heard a shot within 22 m, `gang_alert` 420 frames) -> `ST_ATTACK` (dist <
  11 m; back to CHASE at > 15 m with no alert; CHASE drops back to GUARD when the alert has run out and the
  player is > 15 m away). A guard whose producer is dead enters `ST_FLEE` for 300 frames (runs straight away at
  0.05 m/frame, clamped to +-34 m, uses the home spot as the flee target), then `ST_COWER` (crouched, arms over the
  head, `enemy_pose` mode 2) until his producer is alive again. Muzzle flash box while `gang_shot > 0`.
- **Crew guns (`MWEP[8]`, `CWPN`):** master 0..7 -> PISTOL, SMG, SHOTGUN, PISTOL, SMG, SHOTGUN, PISTOL, SHOTGUN
  (the masters' characters in `masters.h`). PISTOL dmg 5 rate 66 acc 42 fall 3/m range 10 m; SMG dmg 3 rate 22 acc 32
  fall 3/m range 8.5 m; SHOTGUN dmg 9 rate 100 acc 60 fall 5/m range 5.5 m. Leaders +2 dmg, +8 acc. Melee inside
  1.8 m (9 leader / 7 crew, cooldown 42 + srnd(22)). Gun cooldown = rate + srnd(22) - 2 x HEAT, min 12; hit chance
  clamped 6..92 %. A crew shot calls `street_gun_event()`: crew within 22 m get `gang_alert = 420`, pedestrians
  within 14 m panic. `SFX_GUN` is the pistol/SMG report, `SFX_SLAM` the shotgun blast.
- **Pedestrian panic (`world.c`, `Npc.fear`):** a shot within 14 m sets `fear = 150`; the NPC drops his schedule,
  runs 8 m away from the shot at 0.062 m/frame with the fast walk cycle, then returns to his schedule. `Npc` is
  still 44 bytes (`fear` is the third u8 in the `down, hurt, fear` tail), so the probe offset `w_npc0 + 40` holds.
- **Eight death sounds (`death_sfx.h`):** GRUNT, SCREAM, GURGLE, COUGH, WAIL, YELP, THUD, GASP; pure integer
  synthesis at 8 kHz, 1 s (8000 samples, 16-bit +-30000), one for each master in `masters.h` order. Crew master
  `2*d + (i >= 2)` picks `gang_die[d][i]`, so a district's two producers have different crew death sounds. The
  street converts the sound to 8-bit (`death_play()`, `soundPlaySample` at 8 kHz, volume 112) and sets
  `last_death_id`; the body keeps its id. `ds/tests/test_death.c` checks all 8 render, are deterministic, are
  audible and are distinct (mean difference or zero-crossing ratio).
- **Recording death sounds:** holding R on a body (as before) now records what the body is: a producer body
  records his last verse (`EC_SAMPLE_VERSE`); a guard body records the death sound he made: `EC_SAMPLE_GRUNT +
  gang_die % 8` (death kinds are 8..15 after the 7 field kinds). `econ_record()` sets bit `kind` in `ec_recorded`
  (int, saved in street save bytes 0..1, cleared on new game) and the press/narration line reads `SAMPLE: SCREAM x2`.
- **Samples as song rows (`studio.c`, `nrsigil.js`, `editor_sigil.js`):** `P.snd[row] = 0x80 | kind` (kind 1..15) makes
  a row play a recorded sample instead of a synth sound. The PAD `SND-`/`SND+` cycle through the 12 synth sounds
  plus every kind recorded in this save (`ec_recorded`; the VERSE sample always at minimum, death sounds once
  recorded). `sample_fire()` renders the sample (for death kinds via `dsfx_render`), runs the district tape pass,
  pitches it like a synth row (pitch + semis, `SY_HZ` = 22050 base, screwed speed, min 500 Hz) and plays it on the
  row channel; sample rows are not sent to the dirt/echo sends. `after_load()` clamps sample kinds to 1..15.
  The kit mirrors the 8 death sounds (`NRSigil.death(id)`, `insName/insShort`, `SAMPLE_NAMES`), keeps `0x80|kind`
  through `sanitize`/`pack`/`unpack`, renders sample rows in `renderWav`, and the editor offers the 8 samples in
  the row sound menu. Limit: the separate `ds/engine/sigil` ROM (old studio) does not know `0x80` rows and clamps
  them to the kick; the North Memphis ROM is the one with the studio, recorder and death sounds.
