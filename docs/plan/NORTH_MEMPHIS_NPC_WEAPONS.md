# North Memphis: NPCs, weapons and death sounds (MS-28)

Owner request: "were you able to get data that you could use to sort out the way nPCs work and weapons because
it's going to be a very violent game, also there will need to be sound effects for when people die at least
eight different sound effects that way you can record the sound effects in game and use it as a sample in
your songs".

Short answer: yes. GTA's own code and data are not open, so the data below is from public fan wikis and
reverse-engineering notes (GTA: Chinatown Wars, GTA III, San Andreas, GTA V). It is used only as a shape for
North Memphis's own numbers on the DS. The earlier GitHub topic link (`gta-6-gta6-pc-port`) had no usable
design material (MS-27), and nothing from it is here.

## 1. What the GTA data says

### Wanted / police pressure (GTA: Chinatown Wars)
- 1-6 stars: 1 star = chase and attempt to arrest; 2 stars = police shoot to kill; 3 stars = NOOSE and
  roadblocks; up to 6 stars = army. (thegta.wiki/wiki/wanted-level-in-gta-chinatown-wars)
- North Memphis already has HEAT 0-5 with arrest at 2+ (`NORTH_MEMPHIS_GTA_RULES.md` section 4). MS-28 uses
  HEAT only inside the crew and pedestrian logic: crew gun cooldown shrinks with HEAT (2 frames per star, min
  12) and the recorded sample value still gets +1 at 2+ stars.

### Weapon tiers and stats
- GTA: China Town Wars Ammu-Nation tiers: Pistol 1, Twin Pistol 2, Revolver 3, Micro SMG 2, SMG 3, Shotgun 2,
  Stubby Shotgun 3, Assault Rifle 3, Carbine 4, Flamethrower 3, Minigun 5.
  (gta.wiki/w/AmmuNation.net, gta.wiki/w/Weapons_in_GTA_Chinatown_Wars)
- San Andreas `weapon.dat` (reverse-engineered): Pistol 25 dmg, 30-35 m; Shotgun 10 damage x pellets, ~40 m,
  clip 1; MP5 25 dmg, 40-45 m, clip 30; AK 30 dmg, 70 m, clip 30; RPG 75 dmg, 55 m, clip 1.
  (codewizardry.org San Andreas guns/hitscan notes)
- GTA V (gta5-under-the-hood): Pistol 26 dmg, 0.37 s between shots, clip 12; Pump Shotgun 29 x 8 pellets, 0.8 s;
  SMG 22 dmg, 0.118 s, clip 30; Assault Rifle 30 dmg, 0.158 s, clip 30.
- Shape kept for North Memphis: three crew guns by character (pistol = steady mid range, SMG = fast and weak,
  shotgun = slow, heavy, short range), damage rising with frame time, accuracy falling with distance, and a
  leader bonus. Exact DS numbers are in section 2.

### Pedestrian / NPC state machines
- GTA III ped state IDs (codewizardry.org): idle 1, flee 8/9 (6000 ms), fist 17, cower 30, dying/dead 48/49.
- San Andreas `pedstats.dat`: `Fear` and `Temper` 0-100 per ped type (Tourist 100/20, Psycho 0/100; 100 fear =
  runs, 0 = never flinches). (gtamods.com/wiki/Pedstats.dat)
- GTA V gta5-under-the-hood (combat-and-perception, weapons): gang accuracy baseline 0.18, health baselines
  50/75/100, sight range 60 m; NPCs flee or cower under fire.
- Shape kept: a small state machine with clearly named states, a guard that runs when his boss falls and then
  cowers, a flee timer, and pedestrians that run from gunfire but otherwise keep their schedule.

### In-game sampling
No GTA game has a documented mechanic to record a death sound in the street and use it as a song sample. GTA's
screams are pre-authored audio files. The sampling side of this request is therefore North Memphis's own
design (the studio already has a PRESS desk and a sample deck), and the death sounds are original.

## 2. What MS-28 built

### Crew states (`ds/engine/northmemphis/source/street.c`)
- State array `u8 gang_state[N_DIST][N_ENEMY]` with `ST_GUARD` 0, `ST_CHASE` 1, `ST_ATTACK` 2, `ST_FLEE` 3,
  `ST_COWER` 4 (`ST_N` 5). Also `u8 gang_alert` (frames), `u8 gang_shot` (muzzle flash frames), `u8 gang_wep`
  (crew gun id), `u8 gang_die` (master id, 0..7).
- GUARD: walk back to the home spot (`hx,hz`, 0.022 m/frame), face the player. -> CHASE if dist < 15 m or
  `gang_alert > 0`.
- CHASE -> ATTACK if dist < 11 m. ATTACK -> CHASE if dist > 15 m and no alert. CHASE -> GUARD if dist > 15 m
  and no alert: once a gunshot alert runs out and the player is away, the crew gives up and walks back to its
  corner. (An early build had no CHASE -> GUARD rule; a gunshot at one producer pulled the other producer across
  the block and broke the waypoint check, which is why the rule exists.)
  CHASE/ATTACK movement is unchanged from MS-20: close to 4.6 m, hold 2.4-4.6 m, strafe, back off inside 2.4 m.
- A guard whose producer (`en[d][2]` for indices 2-3, `en[d][0]` for 0-1) is dead enters FLEE with `gang_alert =
  300`: runs straight away from the player at 0.05 m/frame, clamped to +-34 m, blocked() respected, fast walk
  cycle. When the alert runs out he enters COWER and stays there until his producer is alive again. COWER uses
  `enemy_pose(..., 2)`: crouched 0.34 m lower, torso 26, head -18, arms up over the head (sh 150, roll 28,
  el 128), knees 62, hips 40.
- Gunfire event `street_gun_event(x,z)`: crew within 22 m that are in GUARD/CHASE/ATTACK get `gang_alert = 420`;
  `st_gun_t = 14` makes `street_gunshot(&x,&z)` true for the world (`world.c` reads it).
- Attack: inside 1.8 m a melee blow (leader 9, crew 7, cooldown 42 + srnd(22), `SFX_HIT`). Otherwise, if dist is
  inside the gun's range: cooldown = rate + srnd(22) - 2 x HEAT (min 12), accuracy = acc - dist x fall (+8 for a
  leader), clamped 6..92 %; always fires (`gang_shot = 5`, `st_crew_shots++`, `street_gun_event`, `SFX_GUN` for
  pistol/SMG, `SFX_SLAM` for shotgun); on a hit, damage = dmg (+2 leader, +srnd(2)). If the target is out of the
  gun's range, `cd = 12`.
- Muzzle flash: a small 254/220/120 box at 0.55 m along the crew's yaw, 1.2 m up, poly id 30, drawn while
  `gang_shot > 0`.
- `st_crew_shots` and `last_death_id` are global ints so the probe can read them.

### Crew weapons (`CWPN`, `CWR`, `MWEP`)
| id | gun | range | dmg | rate (frames) | acc % | fall/m | master -> gun (masters.h order) |
|----|-----|-------|-----|---------------|-------|--------|-----------------------------------|
| 1 | PISTOL | 10.0 m | 5 | 66 | 42 | 3 | MANIAC, TEN, TINI |
| 2 | SMG | 8.5 m | 3 | 22 | 32 | 3 | RAMSEY, GRIMM |
| 3 | SHOTGUN | 5.5 m | 9 | 100 | 60 | 5 | PSYCHO, HOH, N.O.D. |

`MWEP[8] = { PISTOL, SMG, SHOTGUN, PISTOL, SMG, SHOTGUN, PISTOL, SHOTGUN }`; crew master = `2*d + (i >= 2)`.
Stats were picked from the GTA shapes in section 1 and then cut for DS pacing (roughly 1.1 s pistol, 0.37 s SMG,
1.7 s shotgun at 60 fps; max damage per hit 11 for a leader with a shotgun).

### Pedestrians (`ds/engine/northmemphis/source/world.c`)
- `Npc` gets a third tail byte `u8 fear` (after `down, hurt`); `sizeof(Npc)` stays 44 bytes, so the save/load
  and the probe's `w_npc0 + 40` offsets are unchanged.
- In `npc_update`, before the schedule/talk/act logic: a `street_gunshot` within 14 m sets `fear = 150` and a
  panic point 8 m away from the shot (clamped +-34 m). While `fear > 0` the NPC drops his schedule, runs at
  0.062 m/frame toward that point with the fast walk cycle, and when the timer runs out resets `timer` so the
  normal schedule resumes on the next frame.

### Eight death sounds (`ds/engine/northmemphis/source/death_sfx.h`)
| id | name | short | master | 8 kHz length | sound |
|----|------|-------|--------|--------------|-------|
| 0 | GRUNT | GRUNT | MANIAC | 3400 samples (0.43 s) | low chest grunt, 125 -> 78 Hz, saw + noise |
| 1 | SCREAM | SCREM | RAMSEY | 6600 (0.83 s) | high cry 520 -> 780 -> 430 Hz, vibrato, sine + saw + noise |
| 2 | GURGLE | GRGL | PSYCHO | 6000 (0.75 s) | 68 Hz throat through a noise gate + 172 Hz |
| 3 | COUGH | COUGH | TEN | 2200 (0.28 s) | three wet coughs (0-420, 760-1180, 1580-2200) |
| 4 | WAIL | WAIL | GRIMM | 8000 (1.00 s) | long falling cry 440 -> 170 Hz, slow vibrato |
| 5 | YELP | YELP | HOH | 1300 (0.16 s) | short high yelp 980 -> 600 Hz |
| 6 | THUD | THUD | TINI | 4200 (0.53 s) | short cry 300 -> 140 Hz then body thud 52 Hz + noise |
| 7 | GASP | GASP | N.O.D. | 7400 (0.93 s) | dry inhale (noise), pause, fading exhale 138 Hz |

- Pure integer maths in a header (no hardware calls), so the same file runs on the DS and in
  `ds/tests/test_death.c` (`gcc -O2 -o /tmp/test_death ds/tests/test_death.c -lm`).
- `death_play(int id)` (`street.c`) renders the sound, converts to 8-bit, flushes the cache and plays it with
  `soundPlaySample(..., SoundFormat_8Bit, 8000, 8000, 112, 64, false, 0)`; it sets `last_death_id = id`.
- `kill_enemy()` plays `gang_die[d][idx]`; the body keeps that id until it respawns (after 1200 frames).

### Recording and using a death sound as a sample
- `econ.h/.c`: sample kinds are now 16: 0 field none + 7 field kinds (1..7) + `EC_SAMPLE_GRUNT` 8 ... GASP 15
  (`EC_SAMPLE_DEATH = 8`, `EC_SAMPLE_NDEATH = 8`, `EC_SAMPLE_N = 16`). Names and 5-letter row shorts are in
  `econ_sample_name()`/`econ_sample_short()`; `int ec_recorded` holds one bit per kind, set by `econ_record()`
  and cleared by `econ_new_game()`.
- `finish_record()` (hold R on a fresh body): a producer body still records `EC_SAMPLE_VERSE` (the master); a
  guard body records `EC_SAMPLE_GRUNT + gang_die % 8`, so each master's guard gives a different death sample.
  The narration line reads `SAMPLE: SCREAM xN`.
- Street save bytes 0..1 (previously unused, `STREET_EXT_AT` version 2) carry `ec_recorded`; loading restores
  the mask.
- Studio (`studio.c`): `P.snd[row] = 0x80 | kind` (kind 1..15) marks a sample row (`INS_SMP = 0x80`). `SND-` /
  `SND+` on the PAD cycle 0..11 synth sounds plus every kind whose `ec_recorded` bit is set, so a death sound
  recorded in the street becomes a selectable row instrument in the same save. `fire()` checks the high bit
  first and calls `sample_fire()`: it renders the sample (`make_sample()` -> `dsfx_render()` for kinds 8..15),
  runs the district tape pass (`tape_dsp_run`) with a fixed seed per kind, caches the 8-bit result in
  `samp_one` (symbol `samp_one_kind` records which kind was rendered), and plays it on the row channel at
  `sy_rate(pitch + semis) x 8000 / 22050 x speed`, min 500 Hz. Sample rows skip the dirt/echo sends. The row
  and PAD labels use `ins_short()`/`ins_name()`; `after_load()` clamps sample kinds to 1..15 and synth rows to
  0..11. Because the street radio runs the same `seq_frame()`/`fire()`, a sample row also plays on the car
  radio.
- Kit and editor (`ds/kit/nrsigil.js`, `ds/editor/editor_sigil.js`): `NRSigil.SAMPLE_NAMES`/`SAMPLE_SHORT`,
  `S.INS_SMP`, `S.SAMPLE_DEATH = 8`, `S.death(id)` (integer mirror of `death_sfx.h`, 8-bit, 8000 samples),
  `S.insName`/`S.insShort`, `sanitize` keeps `0x80 | kind` for kinds 8..15 (drops 0..7), `renderWav` renders
  sample rows with `S.death()` (pitch and screwed speed applied, no tape/echo) and skips echo on them; the row
  sound menu offers the 8 death samples; the row label uses `insShort`.
- Limit: `ds/engine/sigil` (the older standalone studio ROM, `msig.h`) does not know `0x80` rows and clamps
  them to the kick. The North Memphis ROM owns the recorder, the 8 death sounds and the sample rows.

## 3. Checks
- `ds/tests/test_death.c`: ALL OK (8 sounds render, deterministic, audible, distinct; YELP shortest, WAIL full
  length; closest pair COUGH/YELP differ in zero-crossing rate).
- `ds/tests/test_econ.c`: ALL OK (includes the 8 death names, row shorts, nothing recorded on a new game,
  recording a death sound sets its bit and kind, new game clears it).
- `ds/tests/test_sigil.js`: 110 passed, 0 failed (includes 8 JS death buffers audible/deterministic/distinct,
  sample row `0x89` .msig round-trip, sanitize keeps kinds 8..15 and drops 0..7, WAV render differs from the
  same row with the kick, labels `SCREM`/`SCREAM`, sample rows ignore row FX sends).
- `ds/engine/northmemphis` build: ROM 508,528 B (was 498,288 B), ELF text 471,716 / data 828 / bss 1,728,616
  (RAM still inside the DS 4 MB).
- `ds/tests/north_replan_probe.py` on the rebuilt ROM (508,528 B md5 `e64ab20b616f910d1bde1d4dd09c9d01`):
  `MS-28 OK`, 58 PASS, 0 FAIL. All 51 earlier checks still pass (waypoint at (13.4, 8.0) after selling skips
  captured MANIAC). New checks: crew leader at 6 m went to ST_ATTACK with SMG (`gang_wep` 2), muzzle flash seen,
  `st_crew_shots` 48 -> 49; after his producer fell the guard entered ST_FLEE and moved 4.97 -> 5.47 m away;
  shooting the guard set `last_death_id` 1 (SCREAM); holding R on the guard body gave `ec_sample_kind` 9,
  `ec_sample_val` 2, `ec_recorded` 0x202 (VERSE bit 1 + SCREAM bit 9), note `SAMPLE: SCREAM x2`; back in the TAPE
  LAB, PAD `SND-` on row 0 set `P.snd[0]` = 0x89 and rendered sample voice kind 9 (`samp_one_kind` 9), `SND+`
  returned it to 0x00.
- Not verified: the sounds by ear (no audio in the headless emulator), the cower pose and muzzle flash by eye
  on real hardware, the full song playback from a sample row in the emulator beyond the PAD tap test, the
  editor page in a browser, and hardware.
