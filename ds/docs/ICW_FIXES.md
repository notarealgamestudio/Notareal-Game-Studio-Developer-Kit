# ICW (DS) body physics, intro and skate fixes

Notareal Game Studio. Written for the kit's internal AI.

## Crowd and fan-chant audio made audible, chants as sound only (WP-7.219, 1 January 2027)
- `ds/shared/crowd_audio.h`: chants are scheduled sound, not captions. Two repeats of THIS IS AWESOME (392/392/524/466 Hz, then clap-clap clap-clap-clap) and HEY HEY GOODBYE (440/440/392/330 Hz) play on PSG channel 12 with a soft octave on channel 13 and a noise layer; the caption comments (`THIS IS AWESOME!  (clap, ...)`, `HEY HEY GOODBYE!`) are gone from both `match.c` files.
- Crowd noise on channel 14: bed 34-74, cheers to 112 as timed bursts, boos to 104, gasps 96, claps; `noise_hold` makes the bed wait while a reaction or clap owns the channel. Announcer tones 330-440 Hz at volume 96. PSG tones must be 256 Hz or more: lower values overflow the DS timer reload (`-16756991/hz`), so the old 196 Hz chant, 82-128 Hz boo and 140-250 Hz announcer tones were wrong. New `snd_psg_tone()` in both `snd.c` files writes direct Hz tones (the studio engine's `snd_psg_ch` keeps its x8 wrapper for its other effects).
- `theme.c` (both engines): `fx()` is one timer per channel (`fx_t[16]`) so an expiring sound cannot kill a newer one on the same channel; `snd.c` sound wrappers use fixed channels 11 (samples), 13 (PSG), 14 (noise), leaving 12 for the chant. Music drums/bass/keys lowered for headroom (kick 74/90, snare 54, clap 48, bass 64, keys 46).
- Full game: THIS IS AWESOME triggers at `crit_heat >= 14`, HEY HEY GOODBYE at health < 32; studio engine at health < 45 / < 32.
- Verification: headless DeSmuME audio capture on a `-DMATCH_TEST=1` build: chant 0 ran 396 emulated frames; 392 Hz band score averaged about 500/frame before the chant and 947/frame (peak 3134) during it, 784 Hz and 3k/5k bands rose, mix RMS 12.4k -> 16.6k. NOT verified: RG DS Plus, DraStic, audio by ear, studio engine running.

## Match bottom screen: tap bars only, no hints, no move tiles (WP-7.218, 31 December 2026)
- `ds/icw_source/data/hud_genp.bin` and `ds/engine/wrestling/data/hud_gen.bin`: the `A STRIKE / B GRAPPLE / Y PIN / X TAUNT` labels and key circles were painted out of the four touch pads; the pads remain as blank touch zones.
- Both `match.c` engines: `tv_strip()` now shows only the pin mash bar (`KICK OUT!  PRESS A OR TAP SCREEN`), the submission escape bar (`ESCAPE!  PRESS A OR TAP SCREEN`, full game) and the Last Man Standing bar (`GET UP!`), plus the commentary line when switched on. The counter-window, guard and finisher-ready prompts were removed from the strip. `FINISHER READY` light, bars and `CHAMPION` / `IS AT RINGSIDE` stay. Move list and status stay in the pause menu.
- Full game: the foot-of-screen match line starts at x = 64 so the PAUSE tab no longer covers it.

## Intro freeze, driving music tempo, frame pacing, fog, shadows and new pickup (WP-7.217, 31 December 2026)
- Intro stalls: the logo loop preloads the town and CAST looks (`town_looks_step` one per frame, 56-frame mark, redraw only when the fade step changes); the town intro card caches until the fade changes; `title_logo()` belt uses a 32-entry `u8 lut[32]`; the title-logo screen repaints only when its fade changes. Headless DeSmuME: no static screen longer than a fade, logo about 1.8 s, title-logo fades 1.2-1.3 vblank/frame instead of 3.0.
- Music: `theme.c` `elapsed_16()` advances from timer 0 (32768 Hz) real time and `seq_tick()` catches up with fractional steps; `bgm_start()` ignores a same-track restart. Step gaps while driving ~9.5-9.8 vblanks (96 BPM 16ths = 9.375).
- Pacing: `ui.c` `fill_rect` clips once and stores 32-bit words; `draw_text` tighter loop; `phone_static()` one full-screen fill; `ui_flip()` 32-bit DMA when the target is aligned. `world.c` splits the bottom-screen phone into `phone_map()` (static map) and `phone_hud()` (moving parts and flip) on alternate frames: each half fits one frame, so walking and driving run at 1.00-1.05 vblank/frame. The car hint line uses `draw_text_fit`.
- Realism (`world.c`): hardware fog `world_fog_on()` (shift 6, offset 0x7E00, linear 32-entry density), colour from `sky_now()`; `POLY_FOG` on town ground and building lists; `wshadow()` soft shadow quads under the player, NPCs and car; `car_draw()` rebuilt pickup (underbody, bed, rails, tailgate, hood, grille, bumpers, cab, roof, glass, mirrors, sloped windscreen, lights, wheels and hubs); town intro culls buildings beyond 34 m or behind the camera and keeps 8 nearest NPCs.
- Verification: headless DeSmuME timeline, static-screen, driving pacing and step-gap probe, plus screenshots of Lakewood, Route 9 and Ponyville. NOT verified on hardware; audio not heard.

## TV presentation, pause move list, touch mash, crowd audio and living arena (WP-7.216, 31 December 2026)
- Both `match.c` engines: `move_hint()` removed. `tv_strip()` in the message box shows kick-out / get-up (LMS) / reversal-window / guard / finisher-ready status with mash bars, or the current commentary line. The pause menu (START; full game also the PAUSE tab or a tap on it) has RESUME, MOVE LIST, STATUS, OPTIONS and LEAVE MATCH. A, B or a touchscreen tap count as mash input for pins and the LMS 10-count in both engines; the studio engine has no submission hold.
- `ds/shared/crowd_audio.h` (new) generates all sound with PSG/noise: `crowd_cheer`, `crowd_boo`, `crowd_gasp`, `crowd_chant(0)` "This is awesome", `crowd_chant(1)` "Hey, hey, goodbye", a quiet crowd bed, `crowd_hype` 0..120 and `announcer_say(kind)` - a placeholder announcer voice (nasal PSG cadence) to be replaced with real clips later. Switches: `tv_card`, `tv_announcer`, `tv_commentary`, `tv_crowd`, `tv_chants`, `tv_in_match`.
- Full game: prematch VS card with wide arena orbit and role-based crowd reaction; commentary on big hits, reversals, near falls, chants and the winner; finisher instant replay from the stored start positions; manager at ringside; crowd calls for heel/face card, entrance, cover, kick-out, reversal, finisher and win; chants at high heat and late low health.
- Arena (`arena.c`): 18 animated fans (arms up above hype 42), 4 signs, 2 sweeping spotlights, flashes scaled by `crowd_hype`. Bodies (`wrestler.c`): waistband, side stripes, knee pads, boot sole/toe stripe, wrist tape, third warm rim light - near-body LOD only; chest "pecs" were removed for pool cost.
- EWRAM: full game link overran by 17,344 B. `ds/icw_source/Makefile` keeps unreferenced `menu_0.bin` and `face_thief.bin` out of `OBJS`; `ew_share` (in `icw.h`, defined in `ui.c`) shares the hockey backbuffer with the CAW pool/face buffers in `arcade.c` and `caw.c`; arena pool 199,000 -> 211,000 words.
- Studio side: kit writes the `WRPR` section (one byte, bits 0..4 for card/announcer/commentary/crowd/chants) when the project sets a switch; `editor_fight.js` has five checkboxes; engine `main.c` `load_presentation()` reads it. Full game has the same switches in pause OPTIONS only.
- Verification: both ROMs built with BlocksDS 2.1.0; all host JS tests and the C rules test pass. NOT RUN in an emulator or on hardware: no new screen, sound, body part or arena effect was seen or heard running; frame rate was not measured.

## Guard vs reversal, timing coach, counter grading and editable windows (WP-7.215, 30 December 2026)
- The three recomp references (`ndsrecomp`, `WWE-SVR2010-RECOMP`, `SVR07-Recomp`) contain runtimes/wrappers, not open
  match rules. No code or game assets were copied; full provenance and decisions are in
  `docs/research/RECOMP_WRESTLING_PASS_2026-12-30.md`.
- `ds/shared/wrestle_rules.h` (new) holds the frame rules: inclusive hit window, reversal check, held-guard extension
  and guard liveness. Both `match.c` engines and `ds/tests/test_wrestle_rules.c` use it.
- Both engines: `L` held keeps guard up as long as it is held; the first 9 frames from guard start reverse an incoming
  blow; later guard only chips 1/4 damage. A tap still lasts 22 frames; release ends guard 2 frames later. Globals
  `wr_guard = 22`, `wr_rev = 9`, `wr_hitwin = 8` drive the timings.
- Full game: priority hints cover lockup counter (`A`), incoming blow (`L`), reversal window, held guard chip warning,
  submission escape and kick-out; hint refresh runs every 4 frames instead of 16. Lockup and guard reversals increment
  `crit_rev`; the critic adds 5 per counter up to 15 and the report prints `COUNTERS n  BIG FINISH ...`.
- Studio engine: the player finally has hold `L` guard and `A` lockup counter; the CPU can counter lockups too. `WTMG`
  is now six u16 values (floor, top-rope, landing, reversal window, guard frames, hit window); old 3-value sections
  still load with guard defaults. Kit `WRESTLE_TIMING()` and the editor Wrestling tab expose all six, clamped
  (reversal 1..24, guard 5..60, reversal <= guard - 1, hit window 1..24).
- Builds: `nr_wrestling.nds` 1,489,008 B md5 `07fd43cec77849d93bd85056bd9d995a`, `icw.nds` 2,272,644 B md5
  `ac7cc1f658501a2ff51e16b6c39a3fd9`, artifact `ds/artifacts/icw_wrestling/icw_wrestling.nds` updated. Host rule test
  15/0; tests green; editor bundle rebuilt. NOT RUN in an emulator or handheld this pass; the new play and coach text
  were not seen on screen.

## TNA five-phase submissions and the rest of the hit windows (WP-7.173, 26 December 2026)
- TNA's holds are five clip phrases: `In` (lock it in), `Cyc` (loop while the defender fights), `Wrench` (tighter),
  `Out` (release) and `Win` (tap-out). Only In (handler 11,13, reaction 13), Out (6,7, reaction 0) and Win (17,53,
  reaction 18 or 19) are `move.dat` records; their window is `0,0` or `0,17` (always live), and the `Cyc` and
  `Wrench` clips have no record. Clip frame counts: Arm Breaker 90/65/136/100/250, Knee Bar 70/71/-/60/130, Standing
  Sleeper 65/62/50/67/140 (`docs/research/tna2010/CODE_AND_ANIM.md` sections 3 and 5).
- Full-game ICW (`ds/icw_source/source/match.c`): `SubHold SUB_HOLD[3]` = { in, cyc, wrench, out, win } — arm bar
  90/65/136/100/250, leg lock 70/71/70/60/130 (no TNA Wrench clip; uses the Cyc length), sleeper 65/62/50/67/140;
  `SUB_TAP 240` (was 150), `sub_ph` 0..4, `sub_tot`, `sub_release()`. In = no escape and no damage; Cyc = 1 damage
  every 30 frames, the CPU can slip out (chance 4/8/14 % by health, escape roll +3); Wrench = 1 damage every 15
  frames, the pose bends further, banner WRENCHING IT IN!; Out = release poses, holder `S_IDLE` cool 18, defender
  `S_GETUP 70`; Win = the defender slaps the mat, then `end_match(ai, "<HOLD> - TAPPED OUT")`. The player can mash
  in Cyc and Wrench, let go (banner LET HIM GO -> Out), a rope break, an escape or a rumble goes to Out; `S_SUB_A`
  only calls `hold_frame` in `update_w`. `end_match` and `match_run` reset the phase and the hold counter. The
  60-point escape meter stays.
- Hit windows in the remaining attacks (both `match.c` files): full-game `S_GROUND` stomp (t 8, and the second stomp
  at t 16 is its own blow; `hit_done` reset at the first window's end), elbow drop (hit 28), leg drop (hit 29),
  `S_DROP` (hit 15); engine `S_GROUND` stomp (windows 14..22 and 28..36, reset at 22), elbow (36), leg drop (34),
  `S_DROP` (window 12..20). TNA's ground strikes have windows too (`AttackElbowDrop_01` 33..40,
  `AttackKneeDrop_01` 37..42, `TBLegDrop` 23..27, `AttackDropkick_01` 13..22).
- Dropkick: full-game `S_DROP` now steps only while `dist(a, d) > 0.6f`; before, it moved 14 x 0.075 m = 1.05 m, so
  any start closer than 1.05 m passed the rival and failed the facing test (a 1.4 m start lands at t=15). The engine
  `S_DROP` (hit at 12, 0.9 m) already stops short.
- Seen in headless DeSmuME (full-game `-DMATCH_TEST -DMOVE_TEST` build `icwt.nds`, deleted after the test; `w`
  0x02355ef4, stride 584 B, state/t/dur/health +32/+36/+40/+44, `sub_ph` 0x02355ca4, `sub_tot` 0x02355ca0): sleeper
  on a fresh rival — In 65 -> Cyc 62 (hp 99 at t30, 98 at t60) -> Wrench 50 (hp 97 at t15, 96 at t30) -> Out 67 at
  sub_tot 159 (hp 94) -> holder IDLE, rival GETUP 70 at sub_tot 225; sleeper on a worn rival (health 30) — In 65 ->
  Cyc 62 (29 at t30, 28 at t60) -> Wrench 50 (27, 26, 25) -> Cyc 62 (24, 23) -> Win 140 at sub_tot 241 -> match
  over at sub_tot 380, rival DOWN 99999; leg drop landed once at t=29 (hp 100 -> 93); two stomps landed once each at
  t=8 (85 -> 81) and t=16 (81 -> 77); elbow drop once at t=28 (77 -> 70); dropkick once at t=15 (70 -> 61), rival
  KNOCK then DOWN 129; top rope once at t=60 (100 -> 88), COVER/PINNED, kick-out.
- Engine MOVE_TEST (headless DeSmuME, `w` 0x02297d88, stride 0x1f8, state/t/dur/health +24/+28/+32/+36): stomp
  landed at t=14 (hp 100 -> 94) and at t=22 (94 -> 88), elbow drop once at t=36 (100 -> 89), dropkick once at t=12
  (100 -> 85, KNOCK 24), leg drop once at t=34 (100 -> 88).
- Memory: the release link overflowed EWRAM by 704 B (`0x23802c0`); the arena display-list pool in `arena.c` is
  199,000 words (was 200,000; 189,897 words were the worst seen in the WP-7.115 stress run, so 9,103 words stay
  spare, and a full pool drops a list instead of writing past its end). BSS now ends at 0x0237f278.
- Release ROMs: engine `ds/engine/wrestling/nr_wrestling.nds` 1,486,960 B md5
  `b816248d8a1c8bc246f14cd05e57b7fa`; full-game `ds/icw_source/icw.nds` 2,271,620 B md5
  `fc05195ebedc114db77f141a15b5fb52` (built, not run this pass; the test builds were run). Not checked: the studio
  page in a browser, handheld, DraStic, sound by ear, real-pad play.

## TNA strike hit window in ICW (WP-7.171, 26 December 2026)
- The TNA Impact: Cross the Line (DS) ROM was taken into a match in headless DeSmuME and the loaded `move.dat` records
  were read from RAM (`0x022014cc`; the active record is copied to `0x02199a30` = wrestler struct `0x021997a4` + 0x28c).
  A record is 248 bytes: `[u32 id][7 name slots x 32 B][20 field bytes]` (395 records, not "394 groups + 24-byte blocks":
  the old block `+20` word is the next record's id).
- Proven fields (`docs/research/tna2010/CODE_AND_ANIM.md` section 3): `[15..16]` **hit window** in frames (`0x204f230`;
  jab 13..17, snap kick 16..21, chop 25..31; median width 8 over 130 strike records), polled every frame by the strike
  handler and landed once per target; `[14]` contact pose frame for the hit box; `[11]` hit reaction id written to
  `[victim+0xec]` (18 = knockdown in 72 of 130 strike records, 0 = light flinch in 28); `[8]` action handler index into
  the 48-entry table at `0x020986dc`; `[0..1]` action flags; `[4..5]` a second time window; `[6],[7],[10],[12]` event
  parameters. No damage or stun-length byte is in the record (not decoded).
- ICW change: `ds/engine/wrestling/source/match.c` and `ds/icw_source/source/match.c` gain `#define HIT_WIN 8`,
  `in_hitwin(t, hit)` and a `hit_done` flag (reset in `set_state`); `S_CHAIN`, `S_STRIKE`, `S_KICK`, `S_LARIAT`,
  `S_BOOT`, `S_SPEAR`, `S_SWING` test `land_hit` on every frame from `hit` to `hit + 8` and land the blow once; the
  motion swing still plays on the hit frame.
- Seen in headless DeSmuME (engine `MOVE_TEST` build, `w` 0x02297c98, stride 0x1f8, state +24, health +36): the 4-blow
  chain hit once per blow, rival health 100 -> 95 -> 88 -> 78 -> 73 -> 68, chokeslam 68 -> 53. Engine ROM 1,486,960 B
  md5 `2740e3dbcf6f3202ccf6fc01c387ad83`; full-game ROM 2,270,596 B md5 `cd207327bf067e899c3440577a020cdd` (built, not
  run this pass). Not checked: handheld, DraStic, sound by ear, real-pad play, the studio page in a browser.

## TNA timing in the studio's exported engine and the editor (WP-7.170, 26 December 2026)
- The Fight tab's *Export 3D wrestling DS ROM* does not export the full-game `ds/icw_source` ROM. It patches the studio
  roster block into the smaller prebuilt engine `ds/engine/wrestling/nr_wrestling.nds` (source
  `ds/engine/wrestling/source`, 1,320-line `match.c`), which still had `S_DOWN 240/260 + (100 - health)` and a
  170-frame top-rope dive with the landing at 98. So the TNA numbers of WP-7.169 did not reach the editor's game.
- Engine `match.c`: `wr_floor = 130`, `wr_topr = 130`, `wr_topr_hit = 60` (TNA: lying 75 + get-up 55; the
  `AerialCrossBody` clip is 60 frames; 70 frames down). The four S_FIN_D / S_SUPLEX_D taker down times use `wr_floor`;
  `try_taunt` sets `S_TOPR wr_topr`; `S_TOPR` scales climb `hit*7/15` (28 of 60), pose `hit*2/3` (40 of 60), the crowd
  sound at `pose*4/5` (32), flies `pose..hit`, lands at `hit`, sets `t = dur - 70`, then `S_GETUP 70`.
- Engine `main.c` `load_timing()`: reads a new **`WTMG`** section of the data block, three little-endian u16: floor time,
  dive length, landing frame. Clamps 60..255, 100..250, 20..(dive - 70). Without the section the TNA defaults stand, so
  older projects behave the same.
- `ds/kit/nrkit.js`: `NR.WRESTLE_TIMING()` = `{ floorFrames: 130, topRopeFrames: 130, topRopeLand: 60 }`, part of
  `WRESTLE_DEFAULT()`. `buildDSWrestling` adds the `WTMG` section only when the project sets those three fields.
- `ds/editor/editor_fight.js`, Wrestling tab: a **Match timing (frames)** row with three number fields (floor time
  after a two-man move 60..255, top-rope dive 100..250, dive lands at 20..180). No code edit is needed to change them.
- Seen in headless DeSmuME 0.9.12, engine `MOVE_TEST` build (states from RAM, `w` 0x022979b8, stride 500, state / t /
  dur / health at +24 / +28 / +32 / +36):
  - defaults: chokeslam taker `DOWN 145` (health 85), neckbreaker `DOWN 162` (68), `DOWN 182` (48), suplex `DOWN 221`
    (29), last pair `DOWN 154` (76); top rope dur 130, lands at t=60 (global frame 2854), `GETUP` at t=130, then
    `COVER` and `PINNED` (kickout);
  - test ROM patched with `WTMG [200, 160, 90]`: taker `DOWN 213` (87), `228` (72), `246` (54), `221` (37); top rope
    dur 160, `GETUP` at t=159 of 160.
- Rebuilt engine ROM `ds/engine/wrestling/nr_wrestling.nds` 1,486,960 B, md5 `95699adb9baf6d80d4dd7b7290fcb5cf`;
  release build boots to the SINGLE MATCH list in headless DeSmuME. Editor rebuilt: `ds/dist/notareal_studio.html`
  21,169,635 B, copied to `ds/launcher/studio.html`, `ds/launcher/desktop/launcher.cjs` 27,360,251 B.
- Research note `docs/research/tna2010/CODE_AND_ANIM.md` updated with the measured `move.dat` layout: 2,765 name
  records, 394 name groups of exactly 7 names (215 end in a `C...` class tag, 179 in `None`), 394 complete 24-byte
  blocks + one 20-byte partial block at the end; the 28-byte name buffer overflows into the id word for names longer
  than 27 characters (28-char name leaves `0xffffff00`); the block's field meanings are still unknown. The TNA ROM
  boots to the title in headless DeSmuME; it was not taken into a match.
- Not seen: the RG DS Plus, DraStic, sound by ear, real-pad play, the feel in the hands, CPU play, the studio page in
  a browser (the editor was rebuilt, not opened). `test_facewrap.js` fails three checks on the old and the new engine
  ROM alike (pre-existing; not touched). The full-game `ds/icw_source` constants `DOWN_BASE`, `TOPR_DUR`, `TOPR_HIT`
  stay compile-time.

## TNA Impact pair timing: shorter taker down time and top-rope dive (WP-7.169, 26 December 2026)
- Research: `docs/research/tna2010/CODE_AND_ANIM.md` and `README.md` (new). TNA Impact: Cross the Line (DS, `BTXE`,
  64 MiB, md5 `13a49d0ddc0fddb511a1a249542b20a6`): 2,892 NitroFS files in 46 folders, one 634,520 B ARM9,
  `world/structor3/move.dat` (97,960 B move database, 567 animation names, classes `CGStandCounter`, `CGrabAerial`,
  `CGSuplex`, `CGrabStndRvsSplx` ...), `character.dat` (378 action names), all 1,024 `.dsan` headers (frame count
  at +4; 259 `_A`, 260 `_V`, 505 singles; 217 paired bases). TNA authors both sides of a pair in **lockstep**
  (130 of 217 bases equal within 2 frames; A median 120, V median 125; ratio 1.00 - unlike SvR's 20/121), with
  phased finishers (e.g. `Fin_Gore_Rhino` A 409 + A1 200 + A2 130 + Pin 32; V 661 + V1..V4) and five-phase
  submissions (In/Cyc/Wrench/Out/Win; Ankle Lock 190/182, 199/199, 128/128, 134/134, 305/276).
- `match.c`: `DOWN_BASE 130` = TNA's lying idle `IdleGrndFaceup_01` (75) + get-up `IdleGrndFacedownGetup_01` (55).
  The taker of a two-man move goes into `S_DOWN 130 + (100 - health)` (130-230 frames) instead of
  `240 + (100 - health)` (240-340). `TOPR_DUR 130` / `TOPR_HIT 60`: the top-rope dive is climb 28, pose 12, fly
  20, land at 60 (TNA `AerialCrossBody_01` = 60 frames), then 70 frames down and the get-up; it was 170 frames
  with the landing at 98. A rival downed by any pair move (130 frames minimum) is still down when the dive lands.
  The giver's SvR `PAIR_TAIL 14` is unchanged.
- Seen in headless DeSmuME (`-DMATCH_TEST -DMOVE_TEST`, states read from RAM): DDT giver `GETUP` at t=60, taker
  `FIN_D` to 100 then `DOWN 147` (health 83); chokeslam giver `IDLE` at t=102, taker `DOWN 162`; suplex giver
  `IDLE` at t=60, taker `DOWN 173`; neckbreaker giver `GETUP` at t=60, taker `DOWN 183`. Top rope (temporary early
  `MOVE_TEST` trigger, reverted before the release build): lands at t=60 of 130, `GETUP` at t=130, then `COVER`
  and `PINNED`. Shots `screens/icw_tna_pair_down.png`, `screens/icw_tna_topr_land.png`. Not seen: the RG DS
  Plus, DraStic, CPU-initiated pairs, Rumble Royale, sound, real-pad play, the feel in the hands. The constants
  are compile-time, not editor-exposed.
- Release ROM 2,269,572 B, md5 `327bd9840c4b99474b2b2a5802cbee02`.

## SvR 2010 pair timing for two-man moves (WP-7.168, 26 December 2026)
- Research: `docs/research/svr2010/CODE_AND_ANIM.md` (new) plus the corrected `README.md` and `MOVES_AND_RIG.md`
  there. SmackDown vs. Raw 2010 keeps two clips per two-man move: the giver's `_0` clip (median 20 frames) and the
  taker's `_1` clip (median 121 frames), and the taker's clip carries the landing, the lying and the get-up.
  `.mpf`/`.apf` are model and attribute packages (219 / 88 under `3D/BG`), not move tables.
- `match.c`: `pair_frame(att, def, t)` now takes the time from the taker's timer and only places the taker while
  the giver is still in the move. `PAIR_TAIL 14`: the giver leaves the pair state `hit + 14` frames after impact
  (slam 94 frames instead of 200, belly suplex 60 instead of 200, chokeslam 102 instead of 200, DDT/neckbreaker
  into `S_GETUP 70`, free at 130 instead of 170), to `S_IDLE` or `S_GETUP`. The taker's escape check also accepts
  the giver in `S_GETUP` (found in the emulator: the giver's get-up after a DDT/neckbreaker was mistaken for the
  other half being gone, and both stood up at once). The taker's own timer ends the pair at `dur` and puts him in
  `S_DOWN 240 + (100 - health)` whatever the update order; before, a giver updated first could leave the taker
  standing up in 70 frames. Forehead Tap (fin 3) still ends in the cover. The taker's down time is unchanged:
  the top-rope dive needs a rival down at frame 98 of `S_TOPR`.
- Seen in headless DeSmuME (`-DMATCH_TEST -DMOVE_TEST`, states read from RAM): DDT giver `GETUP` at t=60, taker
  `FIN_D` to t=100 then `DOWN 257` (giver `IDLE` 70 frames later, taker still down 226); chokeslam giver `IDLE` at
  t=102, taker `DOWN 272`; suplex giver `IDLE` at t=60, taker `DOWN 283`; neckbreaker giver `GETUP` at t=60, taker
  `DOWN 293`. Shots `screens/icw_pair_ddt_giver_up.png`, `icw_pair_chokeslam_giver_up.png`,
  `icw_pair_suplex_giver_up.png`, `icw_pair_neckbreaker_giver_up.png`. Not seen: the RG DS Plus, CPU-initiated
  pairs, Rumble Royale, the Forehead Tap cover, sound, real-pad play, the feel in the hands.
- Release ROM 2,269,572 B, md5 `e8db1264a0c8c7e96d251df52858040f`.

## Viper story mode and the Mariah talk fixes (WP-7.156, 19 December 2026)
- **Viper story**: `source/story_viper.h` (new) holds `VIPER_1..VIPER_8` as plain `Cmd` arrays and `GEN_VIPER[8]`; `story.c` maps `C_VIPER` to path 10 and save slot 8, indexes `EPI[11]` with `EP_VIPER` (THE MORNING AFTER), and takes the chapter stipulation from `OP_MATCH`'s `b` field (`K_MATCHT(opp, MT_NODQ|MT_CAGE|MT_LMS)`). `main.c` `STORY[10]` adds `C_VIPER`; `caw.c` packs slot 8 into the high byte of `prog[0]`/`align[0]` so the 456 B `SaveData` and old saves stay valid, and `caw_slot_summary` masks the low bytes. Chapters: 1 FIVE FINGER DISCOUNT (singles vs Austin, tire gauges), 2 COPPER AND CLEANERS (No DQ vs the Thief), 3 THE BURN RATE (cage vs Danny), 4 THE DOOR (LMS vs Joe, the locked girlfriend), 5 DR. VANE WILL SEE YOU NOW (No DQ vs Michelle), 6 WANTED IN PONYVILLE (LMS vs Monte, the police), 7 THE LAST SCORE (cage vs the Thief), 8 THE LAST DOLLAR (No DQ vs Steve, World Title), epilogue THE MORNING AFTER. When Viper's locked partner runs away the world note is now `SHE RAN AWAY. THE POLICE ARE LOOKING FOR VIPER.`
- **Mariah / Palomino talk**: the owner saw a blue top screen after talking to Mariah in the club. It was not reproduced in headless DeSmuME on the release ROM. Real defects fixed in that path: `talk_buf` in `world.c` was 120 B and the EXT_INTRO reply (`<name> tells you the short version...`, 114 fixed characters) plus a name of 6+ characters wrote past the buffer into `who_player`; `talk_buf` is 200 B and all replies use `snprintf`; the hub row label `lb[64]` uses `snprintf`; `caw.c` clamps the eye colour in `paint_face`/`npc_look_p`/`npc_portrait` because Mariah's town look asks for `eyes = 5` and `EYES` has five entries (0..4).
- Seen: release ROM picker shows 10 stories with VIPER; VIPER -> CHAPTER 1 FIVE FINGER DISCOUNT, dialogue, branch, goal in Lakewood; `-DSTORY_START=1` build -> CHAPTER 2 COPPER AND CLEANERS, No Disqualification goal. Not seen: a Viper match played to the end, chapters 3-8 and the epilogue in the emulator, the slot 8 save round trip, the blue screen on real hardware.

## What was tested and what wasn't
- Tested in DeSmuME: the intro plays end to end and the camera shows the action; a match runs and fighters fall and lie flat; the skate level dumpster no longer sticks.
- Not tested: audio by ear (the punk pattern and the quieter skate effects are compiled in but nobody has listened); real hardware (RG DS Plus). The exact "audio problems" in ICW are unconfirmed.

## 1. Stuck in the dumpster (house.c)
Cause: collision zeroed speed or bailed in place. Fix: slide along the face, turn away on a head-on hit, push out from the dumpster centre, and surf() returns the dumpster top (1.2) so the skater lands on it.

## 2. Skate music and effects (theme.c, icw.h, house.c)
- Added bgm pattern 5 (punk, 172 BPM). skate_run saves bgm_now(), starts it and restores the old song on exit.
- Added SFX_TRICK, SFX_LAND, SFX_BAIL at low volume so effects stay under the music.

## 3. Body physics (motion.c/h)
Per-joint spring-dampers toward the target pose. Falls integrate body angle with gravity-like acceleration, bounce up to 3 times, kick the limbs, snap the head and skid the root. Hits shove the root, twist and buckle the knees, then shake the camera. Idle bodies breathe.

## 4. Intro (intro.c)
Replaced the scripted fall-through with an action sequence: running clothesline flip, groggy rise, collar tie-up, whip, rope rebound, flying dropkick that launches Python through the ceiling, swap to the bottom screen as he crashes down, Steve's dive cover and a 1-2-3 count. Big hits hold three frames each for slow motion, with dust and plaster particles. launch() sets a ballistic arc whose spin lands the body flat; fly_step() integrates it.
Lessons: keep the camera above the apron or the ring skirt fills the screen; never let two bodies overlap in x/z at the same time.

## 5. Jabroni Hawk takes the Tony Soprano skate fixes; the pick-ups become cigarettes and energy cans (2026-12-09)
Owner: "use that to improve jabroni hawk in the ICW game" and "change the gabagool to marlboro red packs and monster
energy cans". Two places, because the ICW build has both the old floor-game minigame and the `skate3d` engine.

**`ds/icw_source/house.c` (JABRONI HAWK GO SKATER PRO, Joe's floor):**
- Grinds: the snap window is 1.84 m instead of 1.34 m, the balance is damped (`gvel = gvel*0.88 + ...`, a smaller drift and
  a harder LEFT/RIGHT correction) and bails at 1.8 instead of 1.0 - the old balance had no damping at all, which is why it
  threw the skater off. Eight grind types (smith, crooked, hurricane added), switched with UP/DOWN on the rail, and A
  presses as well as releases to ollie out.
- Combos: leaving a grind sets `ln_air`, so the landing opens a 40-frame window instead of banking straight away; an ollie
  in that window keeps the line alive. This was the "hard to transition" problem: `land()` called `bank()` every time.
- Vert: crouch on the way up a quarter pipe now pumps (the old code took a flat 0.0035 of speed with no pump), the lip
  only launches with `spd > 0.05` (below that you roll onto the deck), the launch is `0.06 + spd*1.3` capped at 0.26, and a
  vert air uses 0.0075 gravity instead of 0.011 for hang time.
- Moves: 13 grabs instead of 6 (MUTE, BENIHANA, CROSSBONE on L; JAPAN AIR, STIFFY, CHICKEN SALAD, CRAIL on R), and the
  flip set grew to 14 air variants (LASER FLIP, 360 HARDSPIN, FINGERFLIP, HOSPITAL FLIP, 360 SHOVE-IT, INWARD HEELFLIP,
  VARIAL KICKFLIP, DOUBLE KICKFLIP, VARIAL HEELFLIP, HARDFLIP) plus BONELESS, NO COMPLY and FINGERFLIP on the ground.
  Landing grades (PERFECT / SLOPPY) use the board angle the engine already measured.
- **Pick-ups: `pk_place`/`pk_draw`/the collect loop.** Six a run - three packs of Marlboro Reds (white box, red lid and
  chevron) and three Monster Energy cans (black body, green claw, silver top), floating and turning, 300 and 250 points,
  +2,000 for all six, a `SMOKES/ENERGY n/6` line on the HUD and a "MARLBORO REDS 1/6" / "MONSTER 2/6" message.
- Not built: the ICW Makefile is in the private repo, so this file was checked with
  `arm-none-eabi-gcc -fsyntax-only -D__NDS__ -DARM9` against BlocksDS's libnds - no errors or warnings - but the ICW game
  itself was not built or run here.

**`ds/engine/skate3d/source/skate3d.c` (what the ICW build's `skate_icw` entry actually runs):** the pick-up set is now a
switch. `-DPICK_STYLE=1` gives six pick-ups a level drawn as three Marlboro Red packs and three Monster cans, with the
messages and the HUD word following it (`PICK-UPS`); the default is unchanged, five gabagool slices for Tony Soprano. The
variant was compiled (`-fsyntax-only -DPICK_STYLE=1`, no errors) and the default engine and both campaign ROMs rebuilt and
verified, so the ICW build only has to pull the engine with that define. Everything else the owner asked for (the 55+
moves, the grind and vert fixes) is already in `skate3d.c`.

## 6. Stuck in the mural wall (owner report), and the rebuilt ROM

The owner: "the player gets stuck in the wall with the paintings, breaking the game". Cause: the two coping grinds ran
from x -18 to 18 in `RAILS`, and the plaza walls with the murals stand at x -18.3..-18 and 18..18.3. A grind to the end of
a coping therefore finished at x = +/-18, inside the wall, and the only boundary rule was `if (nx < -17.5 || nx > 17.5)
{ nx = sx; }` - it refused the move but never moved the skater back, so the run was dead: every push into the wall was
refused and the camera sat inside the mural (that is also what "walls everywhere" was).

Three changes in `house.c`:

* the coping rail ends moved in to x +/-17.1 (`PARK_X`), so a grind always finishes on the deck;
* `park_bounds()` runs once a frame in every state - ground, air, grind and bail - and pulls the skater back inside
  x +/-17.1 (and z +/-15.6 while up on the deck);
* the wall hit now sets the position on the wall line and lets the skater slide along it, instead of freezing the move.

The ROM was rebuilt here (BlocksDS, `icw.nds`, 1,837,444 bytes, links clean) and is shipped in `releases/NOTAREAL_ROMS.zip`,
the quick download and `ds/artifacts/icw_wrestling/`. It is built from `NR_ROMS/Source/icw_wrestling_ds` (the older tree in
the pack plus the newer `house.c`, `theme.c` and `icw.h`), which is not the tree the 2026-12-08 ROM came from - that ROM is
about 47 KB larger. Nothing is run here: there is no DS emulator on this machine. If the park still draws wrong, the tree is
the problem and the real ICW source is needed.

## 7. Jabroni Hawk: the floor, the powerslide and the revert (2026-12-09)

The owner asked for more realistic tiles and gameplay closer to the skate game. The park floor was one flat tone per
slab. It now has a tone per slab from a hash, grout joints between every slab (dark, a hair above the floor so it never
fights the depth buffer), six oil stains and four tyre streaks. Two TSPP mechanics were added:

* **Powerslide** - hold DOWN + B on the ground. It barely scrubs speed, adds `POWERSLIDE 40` once per slide and opens
  the combo window, so it links tricks the way a slide does in the skate game.
* **Revert** - press L within 12 frames of a clean landing. It adds `REVERT 60` and holds the combo open for 30 more
  frames. A landing no longer banks the combo at once: it stays open for 18 frames, so a revert, ollie or manual can
  link on.

The push is faster (top walk speed 0.20, acceleration 0.010) and the ollie is higher (0.185 + speed * 0.10), closer to
the skate game's pace. The HUD line now reads `L+UP/DOWN MANUAL  DOWN+B SLIDE  L REVERT  START QUIT`.

## 8. Hounds: Desert Ops gets the infected and the aliens (2026-12-09)

The owner likes the look of the Hounds minigame and wants zombie and alien enemies that look like the 2D Hounds
characters, in 3D. Two new enemy kinds in `hounds.c`, on top of the drones (0) and crawlers (1):

* **Infected (kind 2), from wave 2** - a slow shamble with arms out and a head-down hunch, 3 hits, 200 points. A grab
  costs one HP and takes it down with you.
* **Alien (kind 3), from wave 3** - tall, thin, keeps 5.5-7.5 m away, spits orbs, 2 hits, 250 points.

Both are built with `npc_look` + `build_look`, so they are full wrestler bodies with the walk animation, and both wear
the colours of the 2D game's own palettes (`INFECTED_PAL`, `ALIEN_PAL` in
`games_source/hounds_reloaded_snes/tools/make_sprites.py`): rotted brown-red skin, olive fatigues and yellow eyes for the
infected; teal skin, cream eyes and a purple suit for the aliens. A hit flashes a pale box round the body. The arcade
card now reads `DRONES, INFECTED AND ALIENS. HOLD THE SITE.`

Built only. No DS emulator here, so neither the new look of the floor, the two moves nor the new enemies have been seen
running; and this ROM still comes from the older tree in the pack, not the owner's own ICW tree.

## 9. Cruisin' the Planet drives like the Getaway game (2026-12-09)

The owner: the ICW racing minigame should work more like his Getaway driver game, with better scenery and cars and a
real racing feel. The handling now comes from the Getaway car table in `ds/kit/nrphys.js` (the sedan entry): 5 gears,
165 km/h, accel 24, brake 10, grip 0.91 and 30 degrees of steering. It replaces the old one-number speed.

* **Gears and a speedometer.** Engine pull drops a step per gear, so the car keeps pulling but slower high up; the HUD
  reads `TIME / KMH / GEAR / POS 3/8 / CKPT`.
* **Grip, slip and a handbrake.** Steering authority falls with speed, the car leans into the turn (`cr_yaw`), and L is a
  handbrake that cuts grip, adds slip and lets the tail step out. Off the road the grip drops and the top speed halves.
* **A start you have to time.** A 3 second countdown (3 / 2 / 1 / GO!) holds the car on the line, and the clock does not
  run until it says go.
* **A race, not a drive.** Seven rivals on the road, a live place (1 of 8), a bump that scrubs your speed, and
  checkpoints that pay +20 seconds. Every third checkpoint clears the stage.
* **Cars.** Every car is now a proper model: a wedge nose, a body, a cabin with a windscreen, side and rear glass,
  headlights, tail lights, a spoiler on yours, four wheels with rims, and a shadow under it.
* **Scenery.** Three stages with their own look: Green Hills have trees, verges and a green skyline; the Red Desert has
  cacti, boulders, dunes and a low sun; Night City has lit office blocks, street lamps and a moon. The road itself gets
  lane-edge lines, rumble strips, kerbs and guard rails, and the verge is drawn per stage.

Built with BlocksDS: `icw.nds` 1,846,660 bytes, links clean. Shipped in the release pack, the quick download and
`ds/artifacts/icw_wrestling/`. Not run: there is no DS emulator on this machine, and the ROM still comes from the older
tree in the pack rather than the owner's own ICW tree.

## 10. Female bodies (2026-12-09)

Owner: the women look like male bodies too much; they need bigger feminine curves, bigger chests, smaller waists and
wider hips.

`wrestler.c` builds every body from the same lathe rings, and the "female" rings were a slightly smaller copy of the
male ones: hip half-width 0.176 m against the male 0.164 m, a straight waist and no chest. So a woman read as a narrower
man.

What changed in `wrestler.c` (both the engine copy and `ds/icw_source/wrestler.c`):

* **Pelvis:** waist ring 0.112 m wide (male 0.150), hips 0.200 m (male 0.164), seat 0.022 m further back.
* **Torso:** waist 0.100 m, chest line 0.146 m, upper chest 0.138 m, neck 0.058 m.
* **Bust:** a new `bust()` helper draws one forward half-ellipsoid per breast (0.152 m across, 0.092 m forward, at
  chest height) in the colour of the top. It shows in a T-shirt, a singlet and from the side. It is skipped under
  overalls, whose bib box would cover it.
* **Legs:** thigh top ring 0.104 m and the legs 0.108 m apart, so the hip flare runs into the thighs.

Cost: about 100 extra triangles for a near character and 24 for a far one. The male body, arms, hands and heads are
untouched, and the build slider still makes a heavy or a lean woman.

Checked in DeSmuME with the headless harness (`tools/dsrun.py`): the engine's create-a-wrestler preview shows the new
body next to the old one (`shots/icw_female_figure_before_after.png`, left old, right new), and the ICW game boots to
CREATE and shows the same body (`shots/icw_female_icw_game.png`). `test_wrestle_ds.js` and `test_wrestling.js` pass.

Built with BlocksDS: `nr_wrestling.nds` 1,478,524 bytes and `icw.nds` 1,858,948 bytes, links clean. Both booted in
DeSmuME. Not checked: the handheld, the body at normal match camera distance, and frame rate (this machine reports
emulator speed, not DS fps).

## 11. Jabroni Hawk: the blue and grey walls are gone (2026-12-09)

Owner: "you never took the blue and grey walls out of jabroni hawk like i asked".

No earlier commit removed them, so this was still to do. In `house.c` the park had:
* two grey side slabs (`150,150,160`) running from z -14 to 14, with nine painted murals on each side;
* a blue wall behind the far deck (`70,110,190`) with a white strip along its top, and the JH billboard hung on it.

All of those boxes are gone. The JH billboard still stands, now on two steel posts on the deck. The park is open to the
skyline and the grass beyond it. The play area still ends at `PARK_X`; that is a rule in `park_bounds()` and was never
a drawn wall. The tan wall at the near end (`190,150,110`) is kept, because it is not blue or grey.

Checked with a test build that boots straight into the skate game (`make DEFINES=-DSKATE_TEST`, which compiles
`skate_test()`; the repo's `main.c` is unchanged): the same riding line with and without the walls,
`shots/icw_jabroni_walls_before_after.png`. The shipped ICW ROM was rebuilt (1,857,924 B) and boots in DeSmuME. Not
checked: the handheld, and Joe's floor reached through the shipped ROM's own menus.

## 12. Last Dream is LAST DAYDREAM, a 2D top-down RPG (2026-12-09)

Owner: "last dream was supposed to be last daydream and it got minimized into a simple rpg battle mode, it was supposed
to be a 2d top down rpg with battles in the game, fix that in icw."

The cabinet in `arcade.c` used to be one turn-based fight on a crystal diorama, and it was called LAST DREAM. It is now
LAST DAYDREAM and a game:

* **The forest.** A 33 x 33 map of grass and tree cover, cut by walking lanes every four tiles, with a clearing at the
  start and one at the far corner. It is drawn from above with flat quads on the top screen, and the camera sits over
  the hero on both axes.
* **Walking.** D-pad moves the hero; trees block and the hero slides along them. The lanes are safe ground.
* **Battles.** While walking on grass a fight starts after a while; the old turn battle is unchanged
  (FIGHT / STARFIRE 5MP / HEAL 4MP / DEFEND against slime, bats, golem, mirror knight, wyrm and dream eater) but drawn
  on the same field, hero left and nightmare right.
* **The goal.** Win three fights to open the shrine, then walk into it to wake up: 1500 plus HP x 20 points and a wake-up
  screen, then the cabinet ends the run. A loss ends the run at once.
* **Screens.** The bottom console shows HP/MP, nightmares beaten out of three, the shrine state and a message line.

The map is drawn in coordinates relative to the hero. Drawing it at absolute world positions stretched it once the hero
went past about four metres, because the DS vertex format loses precision there.

Checked in DeSmuME with a test build that boots into the cabinet: map with hero and shrine
(`shots/icw_last_daydream_map.png`), encounter into battle and win back to the map
(`shots/icw_last_daydream_battle.png`), wake-up screen forced and seen. ROM rebuilt (1,860,996 B) and boots to its
menu. Not checked: the handheld, the arcade room through the shipped ROM's menus, and a full three-win run.

## 13. Jabroni Hawk: ollie onto the coping and grind it (2026-12-09)

Owner: "i want to be able to ollie onto a vert ramps ledge and grind it instead of being knocked back away from it".

`house.c` used to throw the skater back down the ramp at the lip: in the air, `fabsf(nz) >= 14` set `nz = sz` and
reversed `yaw` and `spin`. The board never reached the pipe.

* `cope_catch()` (new, next to `try_grind`): in the air near a coping line and near its height, the board locks on.
  X catches the pipe from about 0.6 m away and 0.9 m above or below it; with no X only the board touching it within
  0.2 m, coming down and not in a vert air, locks on. X is a 50-50, X + DOWN a 5-0. Called every air frame.
* At the coping line: above the pipe (sy > 2.28) an ollie now crosses it and lands on the deck; under it the plywood
  still stops you, but with no yaw flip, so there is no knock back.
* Off the deck and into the ramp (`sy > 2.15`, rolling) is now a drop-in: the skater falls down the transition with
  `vert` set, instead of being flipped round and launched back.
* The lip launch still works the same, and now calls `cope_catch` if X is held.

Checked in DeSmuME with a `-DSKATE_TEST` build (state read from a `dbg_v` probe added to the test copy only):
ride up the transition with X -> `grind 5` on the coping at z -14.00, sy 2.25, points climbing (shot:
`shots/icw_coping_grind.png`, HUD shows 50-50 and the balance meter); ride up with no X -> a normal vert air; from the
deck, rolling in with no X -> a drop-in down the wall (z 15 -> 12, sy 2.2 -> 1.6) and no bounce. Not checked: the
handheld, and the game through Joe's console in the shipped ROM.

## 14. Jabroni Hawk: a vert air comes back down the same wall (2026-12-09)

Checked the vert ramps in both skating games after the coping fix. Jabroni Hawk's vert air was the worst fault: off the
lip the skater flew straight across the park and landed on the flat about 4.5 m inside the ramp (measured: launch at
z 13.94, land at z 9.44), instead of coming back down the transition. Tony Soprano already did this right (its
`vz_air` drift pulls the air back; measured landing on the wall at z -13.56).

`house.c`, ported from `skate3d.c`:
* `vz_air` carries the vert air out over the coping and back: on the ground state's launch it is set to
  `sign * (0.012 + spd * 0.10)` and each frame it steps by 0.0009 towards the ramp.
* At the apex (`vy <= 0`) the skater turns round (`yaw = 180 - yaw + 2 * spin`), `spd` is floored at 0.07 and `vz_air`
  is set to a firm 0.045 back over the pipe, so even a big air comes down on the wall and not on the deck.
* The air's travel is the drift plus a small 0.22 x `spd` along the heading, as in Tony Soprano.
* Landing from a vert air pays the air time back as speed (`spd += air_t * 0.0014`, capped at 0.20), so a big air comes
  back with the speed it earned and the next wall can be pumped.
* The launch no longer flips `yaw`: the flip happens at the apex, with `yawvis` eased 20 % a frame, so the turn reads as
  a turn and not a snap.
* The coping crossing lets an inward-moving air through, and the deck drop-in is left at normal gravity.

Measured in DeSmuME with a `-DSKATE_TEST` build and a state probe (test copy only, parked at the transition):
* slow approach (spd 0.087): out to z 14.16, apex 4.26 m, turns at frame 66, lands at z 13.67 on the transition with
  spd 0.160 (it went in at 0.087), rolls back down the wall;
* fast approach (spd 0.173): out to z 14.42, apex 6.57 m, turns, is pulled back through the pipe and lands at z 11.2
  on the flat bottom - a 6.5 m air is taller than a 2.2 m quarter pipe, so it lands past it;
* X held at the lip still grinds the coping (grind 6, points climbing).
Shipped: ICW 1,863,044 B.

Then: pumping was still weak. On the transition `spd` gained 0.0008 a frame with crouch and lost 0.0035 without, and the
run speed was capped at 0.20, so pumping bought almost nothing. Fixed in section 8 below.

## 8. Pumping on the vert ramps earns real height (both skates)
Owner: "pumping on the vert ramps still feels weak in both skating games, make crouching on the way up earn real height
so i can build bigger airs."

Cause, in both games: the pump was smaller than the slope it fought, and the lip capped the speed below the pump's reach.
- ICW (`ds/icw_source/house.c`): `spd` gained 0.0008 a frame with crouch whatever way the wall ran, so it was never the
  run speed plus a pump; the launch then capped `vy` at 0.26, a cap a plain 0.17 run already reached.
- Tony Soprano (`ds/engine/skate3d/source/skate3d.c`): crouch added 0.0035 a frame but gravity on the transition took
  about 0.0053, so a crouched climb still lost speed; the cap was 0.22 and the launch capped `vy` at 0.28.

Fix, the same shape in both games:
- Each wall now reads which way the skater rolls (`up` from `yaw` and the sign of `sz`). Rolling up sheds speed (ICW
  0.0024 a frame, Tony the existing slope gravity), rolling back in gains it. Holding the crouch on the way up pumps
  (ICW +0.0130 a frame, Tony +0.0125), and standing tall up the wall still sheds speed in ICW.
- The transition speed cap is 0.32 in both, so a pumped wall run carries more than a street run, and the flat bleeds
  that extra speed back to 0.20 (ICW 0.0012 a frame, Tony 0.003).
- The lip turns the pumped speed into height: ICW `vy = 0.06 + spd*1.3` now caps at 0.31, Tony `vy = 0.07 + spd*1.35`
  caps at 0.30 (the engine's own 0.3 sky clamp). A vert landing pays the air time back as speed, capped at 0.32.
- ICW only: the apex used to set one fixed pull back (`vz_air = 0.045`), which threw a tall air straight over the pipe and
  onto the flat. The apex now aims the drop at the transition: it takes the fall time from the height and drifts back in
  just enough to land on the wall at about z 13.6. A tall air and a short air both come back down the same wall.

Measured in DeSmuME with the state probe (ICW) and `ds/tools/skatebot.py` (Tony), each from the same run-up:
- ICW, no crouch: launch spd 0.146, apex 6.58 m, lands on the wall at z 12.80. Crouch on the way up: launch spd 0.253,
  apex 8.45 m, lands on the wall at z 13.07 with spd 0.320. The pump is worth about 1.9 m of height.
- Tony Soprano, no crouch: launch spd 0.124, apex 6.29 m, lands on the wall at z -12.70. Crouch (B) on the way up:
  launch spd 0.279, apex 8.72 m, lands on the wall at z -13.29 with spd 0.320. The pump is worth about 2.4 m.
- Both games now land the tall air on the wall, not the flat, so a pumped run can go wall to wall.
Shipped: ICW 1,863,044 B, Tony Soprano 559,484 B, in `releases/NOTAREAL_ROMS.zip` and both 2026-12-09 download zips.
Not verified: the handheld and the feel in the hands; only single wall passes were measured, not a long wall-to-wall line.

## 9. The ramp catches a big vert air, so it cannot land on the flat (2026-12-10)
Owner: a big vert air still landed on the flat bottom past the ramp; make the ramp catch the board.
Cause: the air came back to the wall, but low on the transition (z 12.7..13.1), while the drift kept pulling toward the
middle by 0.0009 a frame. A slightly faster air crossed the bottom edge of the ramp (z 12) a frame or two before it
touched the wall; from there nothing caught it and it rolled onto the flat.
Fix: the apex aims at z 13.4 and measures the fall from the wall height (1.6 m), and while a vert air is descending `nz`
is held at 13.0 with the drift zeroed. The board comes down the ramp face.
Measured in DeSmuME: the ordinary pumped air (apex 8.45 m) lands on the ramp at z -13.00; an oversized test air (launch
`vy` raised to 0.45 in a test copy only, apex 14.44 m, about twice the shipped maximum) also lands at z -13.00.

## 10. The giant blue and grey walls in Jabroni Hawk are the sky, clamped into the park (2026-12-10)
Owner: "jabroni hawk still has these giant gray and blue walls everywhere", with a photo of a flat blue field, a pale
grey column and white beams.
Cause: `ds/icw_source/house.c` `build_park` put the sky walls at 60 m and the far skyline at 58 m. `V()` packs a vertex
as `floattov16(x * SC)` with `SC 0.25`, so a coordinate past 32 m saturates to 32 m. Every backdrop quad therefore landed
on the same two planes a metre or so outside the plaza: the grey buildings and the blue sky fought for the same pixels,
which is the shifting grey-and-blue slab the owner saw. Removing the murals in section 8 could not fix it, because the
slab was never the murals.
Proof: a `-DSKATE_TEST` build with the sky painted magenta and the skyline painted green showed both colours standing a
few metres from the skater, inside the park.
Fix: the whole backdrop now fits in +/-30 m.
- Sky: four walls at 30 m, ten bands each, from a pale horizon (198,220,247) to deep blue (38,90,169).
- Horizon: a tree line at 29.2 m on all four sides, two quads a clump in three green tones, so it does not read as a green
  wall.
- Grass reaches 30 m. No grey buildings are drawn at all now.
Checked in DeSmuME with the full ICW tree unpacked from `releases/NOTAREAL_ROMS.zip` and rebuilt with BlocksDS:
`shots/icw_jabroni_walls_2026-12-10.png` has the same scripted ride before and after, and the third panel is Joe's floor
to JABRONI HAWK in the shipped build. The shipped layout boots to the card; a `-DHOUSE_TEST` build of the same tree walks
to the console and opens the park.
Shipped: `icw_wrestling.nds` 1,864,068 B (`2fadd298`) in `ds/artifacts/icw_wrestling/`, `releases/NOTAREAL_ROMS.zip` and
`downloads/Notareal_ROMs_2026-12-10.zip`.
Not verified: the handheld, and the STORY walk through Lakewood to Joe's house (it was entered with a test build).

## 11. A vert air that behaves like a skate game (2026-12-10)
Owner: "when you go up vert ramp it either tosses you way up in the air unnaturally or bounces you back towards the
center of the level that's not how it works in Tony hawk".
Three faults in the lip code of `ds/icw_source/house.c`:
1. **Height.** The launch was `vy = 0.06f + spd * 1.3f`, capped at 0.31, with vert gravity 0.0075 a frame. That is a 6.4 m
   rise on a 2.2 m ramp; the pumped cap put the apex at 8.45 m, while a flat ollie in the same file rises 1.9 m.
2. **The chop.** `if (air) { if (fabsf(nz) > fabsf(sz) && sy <= 2.28f) { nz = sz; if (vy > 0) vy *= 0.5f; } }` fired on the
   first air frame of every vert launch: it deleted half the rise and pushed the board back inside the wall.
3. **The bounce.** At the apex the code turned the skater round in mid-air (`yaw = 180 - yaw + 2 * spin`), invented an
   inward `vz_air` aimed at z 13.4 and then snapped `nz` to 13.0. That is the lurch back to the middle of the park.
Fix:
- The board's own speed becomes the rise: `vy = 0.05f + spd * 0.50f`, capped at 0.19, and the launch no longer lifts the
  skater to the deck (`sy = 2.2f` removed).
- The coping rule skips vert airs (`!vert`), so nothing cuts the rise down.
- No turn and no aimed snap in the air. While falling, the curve of the wall pulls the board back in by 0.001 a frame, and
  the catch at 13.2 stays only as a guard against a wild air landing on the flat.
- The board turns round at the landing: `land()` reverses the heading for a vert landing and leaves `yawvis` alone, so the
  board swings round over a few frames instead of snapping in the air.
- The kicker got the same treatment: `0.22 + spd * 0.5` (6.6 m) is now `0.15 + spd * 0.40`, capped at 0.26.
Measured in DeSmuME, state probe, `-DSKATE_TEST` build of the full tree, straight run-up into the far wall:

| run | launch vy | apex | air | lands at z | speed after |
| --- | --- | --- | --- | --- | --- |
| plain roll-up | 0.128 | 2.84 m | 38 frames | -13.75 | 0.222 |
| crouch and pump the wall | 0.190 | 3.83 m | 53 frames | -13.60 | 0.310 |

The coping is at 2.2 m, so the air over it is 0.64 m plain and 1.63 m pumped (before: 4.4 m and 6.2 m). Both land on the
transition, never on the flat.
Shipped: `icw_wrestling.nds` 1,864,068 B (`e4befb43`) in `ds/artifacts/icw_wrestling/`, `releases/NOTAREAL_ROMS.zip` and
`downloads/Notareal_ROMs_2026-12-10.zip`.
Not verified: the handheld, the feel in the hands, a wall-to-wall line longer than one ramp pass. Tony Soprano (DS) keeps
its own vert code in `ds/engine/skate3d/source/skate3d.c`; it was not changed.

## 15. Jabroni Hawk takes the owner's button layout (2026-12-10)

Owner: "do the same thing with jabroni hawk", after the Tony Soprano DS skater got the owner's list. The skater on Joe's
floor now uses the same pad as Tony Soprano Pro Skater.

`ds/icw_source/house.c`:
* The keys moved: B ollie (hold to crouch), direction + Y flip, direction + A grab, direction + X grind and lip trick,
  direction + X at the coping for the lip tricks, UP,DOWN / DOWN,UP manual and nose manual, and the specials on two
  directions then a button. The old A ollie, B flip, Y grab sets are gone.
* `dirn()` names the eight directions once, and the flips, the grabs, the grinds and the lip catches all read their move
  from it, the same helper the Tony skater uses.
* Y again inside 24 frames of the same flip makes it DOUBLE, then TRIPLE. Grabs: LEFT melon, RIGHT indy (method in vert),
  UP nosegrab, DOWN tailgrab, UP+LEFT crossbone, UP+RIGHT mute, DOWN+LEFT benihana, DOWN+RIGHT japan.
* Grinds: UP nosegrind, DOWN 5-0, LEFT noseslide, RIGHT tailslide, UP+LEFT crooked, UP+RIGHT overcrook, DOWN+LEFT feeble,
  DOWN+RIGHT smith, plain X 50-50 or boardslide by how the rail is hit. X or A twice steps through the rail family, which
  reaches lipslide, hurricane and darkslide.
* Lip tricks are new to this game: X axle stall, UP nose stall, DOWN disaster, LEFT invert, RIGHT bluntslide, with the
  balance meter, A for a handplant, and B (or 75 frames) to drop back in. X or A twice reaches rock to fakie.
* `GRIND_N` / `GRIND_P` grew from 8 to 18 entries and `IS_LIP` / `IS_RAIL` replace the old `gtype < 8` tests. TAILSLIDE,
  INVERT and BLUNTSLIDE are new trick types with their own poses.
* Manuals and flatland left the shoulders: X,X pogo, A,A handstand, Y,Y casper, Y+X truck stand, X+A switch foot pogo, and
  the 1-2-3-4 manual special. NO COMPLY is UP then release B, BONELESS is UP, UP then release B, L+B is the nollie.
* The two shoulders keep what the owner left there: L and R spin in the air, R is the revert. The bottom-screen hint lines
  and the "2 DIRS + KEY!" meter label print the new keys.
* The map: new ROM `icw_wrestling.nds` 1,867,140 B, md5 `1ddb3443`.

Checked: built with BlocksDS from the ICW tree in the release pack with this `house.c` (`make` exit 0, ARM7 built first),
NDS header intact (`HOMEBREW`, ARM9 16,384 + 1,831,996), and `strings` on the ROM shows TAILSLIDE, BLUNTSLIDE, OVERCROOK,
NOSE STALL and the new hint lines. Not checked: played. No DS emulator runs here, so no move was seen to score.

## 16. The steel chair sits in the hand and swings with the arm (2026-12-10)

Owner: "in a no DQ match ... when you pick up a chair ... the chair just gets stuck inside of your body ... fix that".

Cause: `draw_wear()` in `ds/icw_source/match.c` drew the chair and the kendo stick in the chest's own frame, at fixed
offsets (x 0.30 to 0.58, y 0.18 to 0.66). That box is inside the torso and the near arm, and it did not move when the
arm moved, so a picked-up chair sat in the body and stayed there through the swing.

`ds/icw_source/match.c`:
* `draw_wear()` now walks the same chain the body uses: the chest (`0.06` lift, `twist`, `torso`), the right shoulder
  (`sh[0]`, `roll[0]`), the upper arm (`0.30`), the elbow (`el[0]`) and the forearm, and it puts the grip at the hand
  (`0.30` out along the forearm). The chair and the stick follow the arm for the whole animation, so `P_SWINGW` lifts
  them over the shoulder and `P_SWING` brings them down across the rival.
* The chair is a folded seat and back with the far rail and the two folded legs, gripped at the top of the back, tilted
  12 degrees out and 8 degrees forward so it clears the ribs. The stick is a metre of bamboo with a wrapped grip and a
  tsuba ring, so the stick swing also reads as a strike.
* `walk_pose()` holds the right arm up while a weapon is in the hand (`sh[0]` 126, `roll[0]` 20, `el[0]` 66), so the
  idle carry pose rests the object over the shoulder instead of hanging it through the leg or the floor.

Checked: `make` in `rom` exit 0 (ARM7 built first), `icw_wrestling.nds` 1,868,164 B, md5 `7530c3ba`, NDS header intact
(ARM9 at 16,384, entry `0x02000400`), and `strings` shows `A: SWING THE WEAPON`, `STEEL CHAIR` and `THE CHAIR BROKE!`.
Not checked: played. No DS emulator runs here, so the new grip and the arm-up carry pose were not seen on a screen.

## 17. The wrestlers step between the ropes instead of walking through them (2026-12-10)

Owner: "the wrestlers need to step between the ropes not walk through them. Research how wrestlers get into a wrestling
ring."

How a wrestler gets into a ring (the research): the steel steps at the ring side take him up to the apron, the canvas
strip outside the ropes. He stands on it, puts one hand on the top rope, steps the lead leg over the middle rope (waist
high), ducks his head and shoulders under the top rope, and brings the other leg over. He never passes through a rope.
The ropes on this ring sit 0.45, 0.87 and 1.29 m above the mat, which are the real proportions.

Cause: the entrance in `match_run()` (`ds/icw_source/match.c`) was one line, `p->base += 0.02f; p->z += 0.014f;` with
the climb pose, so the body rose and slid forward through the rope plane at +-2.95 m with no gap and no duck.

`ds/icw_source/arena.c`:
* `draw_apron_deck()` adds the canvas band outside the ropes (0.40 m wide, at mat height), so there is a surface to
  stand on. The apron skirt now hangs from its edge (`HALF + 0.40f`, was `HALF + 0.05f`).
* `draw_entrance_steps()` puts the steel steps on the entrance side: 0.40, 0.80 and 1.20 m treads from z -4.95 to
  -3.42. The wrestlers walk up them, the way real wrestlers reach the apron.

`ds/icw_source/match.c`:
* The entrance now has five stages: the ramp, up the steps (the feet follow the treads, `base` from `-MAT_Y` to 0 across
  1.48 m, so they never sink through them), the apron with the right hand on the top rope (`P_APRON`), the step between
  the ropes, and the walk to the mark.
* The step through the ropes (`P_ROPEA` to `P_ROPEB`) lifts the lead leg to 92 degrees so the foot clears the middle
  rope, leans the chest 52 degrees and drops the pelvis 0.12 m so the head and shoulders pass under the top rope, then
  brings the trailing leg over, and only then stands up (`P_STAND`). The rope plane is crossed once, in that pose.

Checked: `make` in `rom` exit 0 (ARM7 built first), `icw_wrestling.nds` 1,869,188 B, md5 `edfb96ef`, NDS header intact.
Not checked: played. No DS emulator runs here, so the entrance was not seen on a screen.

## 18. Last Man Standing: a tap out wins, and the winner steps out of the ring (2026-12-10)

Owner: "on the last man standing ... it should be down for a 10 count but also you should have the option to make them
submit with one of the submission moves, then you step out of the ring after the Bell."

First part - the tap out. The submission system already ran in this match type, but the computer defender filled its
escape meter by 3 points a frame with a 1 in 4 chance, so `esc` reached `SUB_ESCAPE` (60) in about 80 frames, well
before the `SUB_TAP` count of 150. The computer escaped every hold, so a tap out could not happen in any match type.
* `update_sub()` now scales the computer's fight by its health: 1 in 4 a frame above 60 health (it escapes), 1 in 8
  above 35 (it just misses the bell), 1 in 14 below that (it taps out at about 150 frames). A worn-down rival taps, a
  fresh one escapes.
* In Last Man Standing the ten count stops the moment a hold is locked (the man is no longer lying down), so a
  submission is a real second way to win. The bottom screen says "B+DIR: SUBMISSION HOLD / HOLD IT: HE TAPS OUT" when
  the rival is down, and the match menu says "NO PINS. A 10 COUNT OR A TAP OUT WINS."

Second part - the exit. `end_match()` records which side of the ring the winner will leave by. The post-match loop
raises his hand for 70 frames, then `ring_exit()` walks him to that rope, steps him between the middle and top rope
with the same ducking poses as the entrance (`P_APRON`, `P_ROPEA`, `P_ROPEB`), walks him down the apron onto the floor
(`P_STEP`) and leaves him standing on the floor. The loser stays where he fell. START or a tap still skips to the card.
* This is the Last Man Standing finish. The other match types keep the hand-raise.

Checked: `make` in `rom` exit 0 (ARM7 first), no compiler warnings, `icw_wrestling.nds` 1,870,212 B, md5 `f78424e9`,
NDS header intact. Not checked: played. No DS emulator runs here, so the tap out and the exit were not seen on a screen.

## 19. Your own nickname, a taunt for every wrestler, and Rumble Royale in place of the two out of three falls (2026-12-10)

Owner: "in the Creator character allow users to create their own nickname, with a keyboard on the touch screen
allowing them to type it. and every playable wrestler should have their own unique taunt with different movements for
each. replace the best two out of three falls with Rumble Royale match where every 60 seconds a new wrestler comes to
the ring and to eliminate a wrestler you have to throw them out of the ring"

**Nickname.** The creator's `NAME` row is now `NICKNAME`. A tap anywhere on that row, or A, opens a touch keyboard on
the bottom screen: four rows of ten keys, then SPACE, DEL and OK, with a title, the typed name in a plate and a
"TAP THE KEYS. OK WHEN DONE." hint. The first tap clears the old name, B cancels and keeps the old one, the name is
cut to 16 letters and the trailing spaces come off. `keyboard()` lives in `ui.c`; `caw.c` calls it from
`open_special()`. Three rows of keys did not fit under the title and the name plate, so the digits got a row of their
own and the rows are 21 px high on a 23 px pitch. The touch zones are the key rectangles themselves; the arrows at
the row edges still cycle the presets and the empty rows of a short tab do nothing.

**Taunts.** `taunt_pose(const W *a, Pose *o)` keeps one motion loop per wrestler, picked by `a->id`:
Steve - both arms in a V with a stamping foot; Austin - double biceps, twisting; Viper - one hand beckons, one on the
hip; Joe - headbanging, chest to the knees; Michelle - hands on the hips, hip sway; Danny - beating his chest with
alternating fists; Rebecca - claps over the head then throws the arms wide; Cliff - points at the crowd, fist pump;
Squid - windmills both arms; Vane - a slow bow, arms folded; the Thief - crouches and rubs his hands; Monte - leans
back laughing, hands on the hips; Heather - a dance, arms up, hips side to side; Dex - a pose down, arms wide, then a
front double biceps. The created wrestler gets one of three taunts from the finisher he picked. The same pose runs in
a match taunt (`S_TAUNT`), in the win (`S_WIN`) and on the entrance stage, so a man moves the same way every time.

**Rumble Royale.** The third match type is now `MT_RUMBLE`, "RUMBLE ROYALE", in place of the two out of three falls
(`MT_FALLS`). The ring holds four men (`NR`); the player is `w[0]` and five more (`RUMBLE_MEN`) walk down one every
60 seconds (`RUMBLE_TICK` = 3600 frames). If all four slots are taken the entrant waits, so the ring is never
over-full. There are no pinfalls: `try_pin()` returns at once. A grapple near the ropes (`rope_near()`, past 2.15 on
either axis) calls `toss_out()` - the attacker shoves, the victim enters `S_TOSSED`, flies over the top rope to 4.4 on
the longer axis with his base peaking at 1.05, lands on the floor and is eliminated; `rumble_check()` ends the match
when one man is left in the ring. The bottom screen shows one health bar per man still in the ring, stacked in the
left HUD column, and the match menu says "NEW MAN EVERY 60 SECONDS. OVER THE TOP ROPE TO ELIMINATE."

* The loops that assumed two wrestlers - `ai()`, the update loop, the wantpin loop, the camera, `end_match()` and the
  post-match screen - now walk all `NR` slots and take their target from `nearest_rival()`, so the same code runs a
  singles match and a rumble. An eliminated man is skipped by `ai()` and by `clamp_ring()`.
* `walk_in()` is one frame of the entrance walk: the ramp, the steel steps, the apron and the step between the ropes.
  The pre-match entrance and each rumble entrant use it, so an entrant arrives the same way the player does.

Checked: `make` in `/tmp/icw/arm7` exit 0, then `make` in `/tmp/icw/rom` exit 0, no warnings in `match.c`, `caw.c`,
`ui.c` or `main.c`; `icw_wrestling.nds` 1,874,308 B, md5 `5736b41c`, NDS header intact. The ROM and the six changed
sources are in `releases/NOTAREAL_ROMS.zip` and the three 2026-12-10 download zips. Not checked: played. No DS
emulator runs here, so the keyboard, the taunts and the rumble were not seen on a screen.

## 20. The Thief's own mask photo, and the whole name on the wrestler picker (2026-12-10)

Owner: "I added an image for the face wrap of the thief to make it more realistic and in the menu I wanted to show the
whole name so you may have to make the letters smaller when picking a wrestler it cuts off the ends of the names"

**The face wrap.** `thief.jpg` (992x997, the white masked face) is the Thief's face now.
* `tools/gen_faces_photo.py` has a `thief` entry with his eye centres measured from the picture (x 360 and 613, y 488),
  so the picture is cut to the head the same way as the other photo wraps: eye distance = 11 of 64 units, face centre at
  32/64 of the width, and the photo's own flat skin tone fills the seam.
* The tool writes `data/fc_thief.bin` (256 colour palette + 128x128 indices) and `data/por_thief.bin` (the 46x46 menu
  picture), plus `SKIN_THIEF`. `cast.c` now gives the Thief `fc_thief_bin` and `por_thief_bin` like everyone else and
  drops the old 64x64 `face_thief_bin` and the `face_to_portrait()` override; a wrestler with no picture of their own
  gets a flat grey head, never another man's face.
* His body tone is `R8(210, 160, 125)`, sampled from his ear and forehead, because the white mask makes the tool's
  cheek sample white.
* The other 14 wraps came out byte for byte the same (`cmp` on every `fc_*.bin` and `por_*.bin`), and `skin_gen.h` only
  gained `SKIN_THIEF`. The tool now keeps the hand rename `SKIN_PYTHON` -> `SKIN_VIPER`, so a rerun does not undo it.
* The tool is mirrored in `ds/icw_source/tools/gen_faces_photo.py` and shipped in the release pack.

**The whole name.** `pick_cast()` gave each tile `cw - 3` pixels for the name and dropped letters from the end (DR. VANE
came out as VANE, THE THIEF lost its end). The new `draw_text_fit()` in `ui.c` draws the full name and squeezes it
sideways when it is wider than the tile: each drawn column samples the same string, so the letters get narrower and keep
their full height. The prefix is no longer stripped.

Checked: `make` in `/tmp/icw/rom` exit 0, no warnings in `cast.c`, `ui.c` or `icw.h`; `icw_wrestling.nds` 1,882,500 B,
md5 `e0016704`, NDS header intact. The new 128x128 wrap and the 46x46 menu picture were looked at as pictures: the mask
is centred, the eyes line up and the mouth sits in the right band. Not checked: played. No DS emulator here, so the face
on the 3D head and the names on the picker were not seen on a screen.

## 21. Real photo portraits on the wrestler picker (2026-12-10)

Owner: "on the menu screen where you choose a wrestler can you make portraits of the wrestlers with the faces instead of
the 3D face skin being the image"

The picker tile was the 46x46 menu picture, and that picture was a crop of the curved 128x128 head texture: a tall
60x92 slab of the wrapped face, squashed into a square. It showed the skin map, not a portrait.
* `tools/gen_faces_photo.py` has a new `portrait(name)`. When the wrestler has a photo in `refs/photos`, it crops the
  photo itself to a square head shot and resamples it to 46x46: the box is 2.9 eye distances wide and 2.9 tall, centred
  on the middle of the eyes with its top 0.45 boxes above the eye line, then pushed inside the picture so no skin border
  is invented at the edges. The eye centres measured for the head wrap place the crop, so the portrait and the head
  always agree.
* Faces with no photo of their own (Cliff, the ref, Heather, Dex) keep the old wrap crop, because there is no picture to
  cut.
* Only `data/por_*.bin` changed; every `data/fc_*.bin` head texture is byte for byte the same, so the 3D heads did not
  move. The picker, the match HUD and the win banner all read `cast_portrait()`, so all three show the new pictures.

Checked: `make` in `/tmp/icw/rom` exit 0, no warnings; `icw_wrestling.nds` 1,882,500 B, md5 `4618f76e`, NDS header
intact. All fifteen 46x46 pictures were decoded and looked at as one sheet (`ds/docs/icw_portraits_preview.png`): the
photo wrestlers are real head shots now, the synthetic ones are unchanged. Not checked: played. No DS emulator here, so
the picker was not seen on a screen.

## 22. Portrait cards: a head on a neck and shoulders, not a face slab (2026-12-10)

Owner, after section 21: "that's not a real portrait of a person's face, doesn't extend beyond their cheeks - do you
know what a portrait looks like"

He was right. Section 21 cut the tile out of the photo, but those photos in `refs/photos` are **face wraps**, not
portraits: a flat face map printed on a field of flat skin colour. No hair beyond the forehead, no ears, no neck, no
shoulders, no background. Cut any rectangle out of one and the skin runs off every edge, past the cheeks. Two of them
(Michelle, Rebecca) also have a visible seam where the face was pasted into the skin rectangle. A photographic portrait
cannot be cut from those files.

What the tile is now: `portrait(name)` builds a portrait card out of the head texture that the game already puts on the
model.
* A 184x184 card (4x the 46x46 tile, one shrink at the end) is drawn in code: a soft dark backdrop, two dark shoulder
  ellipses in the wrestler's own skin tone, and a neck in the same tone.
* The head is cut from the 128x128 wrap (the crown and the hair are in it), masked with a blurred ellipse so it reads as
  a head and not a square, and set on the card above the neck.
* The card is then sharpened and shrunk to 46x46 with one LANCZOS pass. It works for all fifteen wrestlers, including
  the ones with no photo at all, and every card looks the same in style.
* The 3D head textures are untouched again: only `data/por_*.bin` changed.

Honest limit: these are drawn portrait cards, not photographs. A photograph on the tile needs a real photo of each
person - head and shoulders, hair, neck and a background - like `refs/photos/austin_portrait.jpg` or
`rebecca_apron.jpg`. Send one per wrestler and `portrait()` can use it as it is instead.

Checked: `make` in `/tmp/icw/rom` exit 0, no warnings; `icw_wrestling.nds` 1,882,500 B, md5 `3e5cce4a`, NDS header
intact. All fifteen cards were decoded and looked at as one sheet (`ds/docs/icw_portraits_preview.png`): head, hair,
neck and shoulders in a dark frame. Not checked: played. No DS emulator here, so the picker was not seen on a screen.

## 23. The picker portraits: the real face on a drawn head (2026-12-10, later)

Owner: "take these faces put them on a real human head or it doesn't have to be a real human head it can be a cartoon it
doesn't matter it just needs to look like a portrait with these faces on them not something you redraw".

Why the first two tries failed: both put the face wrap itself on the tile. A wrap is a face printed flat on flat skin, so
any crop of it is skin to every edge and reads as skin pulled over a square.

What the tile is now (`tools/gen_faces_photo.py`, `portrait()`):
* The face is the person's own face, not a redraw. The centre of the wrap photo is cropped (wrap units u 20..46,
  v 11..52, around the eye line the wrap is built on: u 26.5/37.5, v 31.5), contrast and colour are lifted a little, and
  it is pasted onto the head.
* The head around it is drawn: a head shape with a jaw and chin, ears, a neck in the chin's shadow, shoulders in the
  wrestler's own shirt (green for Viper, red for Austin, stripes for the ref, white vest for Monte, bare shoulders for
  Danny and Viper), a collar, and a dark studio backdrop.
* Hair is drawn behind the head and over the top: long, pony, mullet, bun, short, curly or bald, in the wrestler's own
  hair colour, with a sheen across it. It is cut away below the hairline, so the whole face stays the photo.
* The face is feathered into the head and lit the same way (light from the upper left, jaw shadow), so it is a face on a
  head and not a photo on a card.
* One LANCZOS shrink from 368x368 to the 46x46 tile. Only `data/por_*.bin` changed; every `data/fc_*.bin` head is
  byte for byte the same.

Checked: `make` in `/tmp/icw/arm7` and `/tmp/icw/rom` exit 0; `icw_wrestling.nds` 1,882,500 B, md5 `e0a73ec3`, header
entry 0x02000800; the new `por_*.bin` bytes are in the ROM; artifact, `releases/NOTAREAL_ROMS.zip` and the four
2026-12-10 download zips all carry the same file; all fifteen tiles decoded from `por_*.bin` and looked at as one sheet
and again at 3x on a dark card. Not checked: played. No DS emulator here, so the picker was not seen on a screen.

Limit: the faces come from the wraps, so a tile is only as sharp as its wrap. Cliff, the ref, Heather and Dex have no
photo of their own and use a face made from the others. A better tile needs one normal head-and-shoulders photo per
person.


## 24. Moves that look like the move, Jabroni Hawk, the mini games, and Viper's hair (2026-12-10, later)

Owner, playing on the RG DS Plus: "each wrestling move should have an animation relevant to what the move is, currently
the wrestlers just flail around in mechanical way that makes the game unplayable", "on jabroni hawk, the floating N and i
seem to be missing, grinding the rail still doesnt work right, and airborne flips and tricks, it needs fixed", "the mini
games need some work", and "vipers hair got cut off on top and is a little sideways".

**Why the wrestlers flailed.** The pose lists were already per move, but the motion layer chased them with soft springs:
an attack pose was still being reached when the list had gone back to stance, and every landed blow added a large random
kick to all twelve limb joints. `motion.c` now makes attack classes (strike, kick, grapple, throw, aerial, whip, pin)
track their keypose 2.6 times stiffer with no overshoot, so the wind-up is held and the contact pose is reached; the
random kick is about 40% of what it was; the trunk shudder after a blow is halved and does not run during an attack.
`match.c` gives each move its own readable list - forearm (cock, extend, hold, recover), kick (knee chambers first),
lariat (arm cocked back, swept through), big boot, spear, dropkick (crouches before the leap), stomp, elbow drop, leg
drop, chair and kendo swing, the four-blow chain (jab, hook, knee, roundhouse) - and the victim sells where the blow
landed: head snaps back, body folds over the ribs, a heavy hit goes off balance with the arms wide.

**Jabroni Hawk.** The N and I of J-A-B-R-O-N-I hung at 4.5 m over the coping, higher than a full pumped vert air, so
they could not be reached; they now hang at 3.1 m just inside each wall and the pickup radius went from 1.6 to 2.4.
Grinding: the snap window is wider (4.6 instead of 3.4, +/-1.4/2.2 m in height), locking on from a standstill sets a
minimum rail speed so the grind always travels, and the ride has a 0.14 speed floor. Air: the board turns to its flip
target at 30 degrees a frame instead of 22, the trick window opens after 5 frames instead of 7, the flip counters reset
on each new air, and the landing tolerance went from 25/55 to 42/70 degrees, so a flip made late in a short air comes
round instead of bailing.

**Mini games.** Cruisin' the Planet built its cars with x and z scaled by 0.3 and y left in metres, so every car was 3.3
times too tall for its length and read as a standing box; the player's car was also drawn at the camera's own mark, which
is why it filled a third of the screen. `car_draw()` now scales all three axes (a 4.5 x 1.7 x 1.4 m car) and the
player's car sits a chase distance down the road. Air hockey puts both mallets back home when a round is won.

**Viper's hair.** His photo has hair, but his style was `bald`, so the drawn head had no hair and the photo's hair ended
in a straight line at the top of the face crop. He now uses the `short` style, the drawn hair is his own hair colour
sampled from the top of his photo, the crown is lifted so no rim of skin shows above it, and the dark (hair) pixels of
the photo are repainted in the drawn hair's texture, so the hairline keeps the photo's shape and the hair above it is one
material. The sheen is a single even band, so the crop is not lop-sided.

ROM `icw_wrestling.nds` 1,886,596 B, md5 `7a66eefc`, header entry `0x02000800`; `por_python.bin` is in the ROM; the
artifact and all five zips carry the same md5. `test_fixes` 25/25, `test_rom_markers` 34/34, `test_build_stamp` 14/14.
NOT PLAYED: no DS emulator here, so the moves, the letters, the grind, the air tricks, the cars and the new hair were not
seen on a screen.

## 25. Triple T's Carved Quest: Ballerina Cappuccina, John Pork, the number bosses and the ending (2026-12-10)

Owner: "the princess we will rename ballerina cappuccina she will be locked in a cage on levels 4,8,12,16, when you beat
the boss on those levels he grabs her cage and pulls it away, then the screen says he took her to another castle ... on
those levels the boss will instead be john pork ... on level 16 he will be 3 times harder to kill and his fight will be
divided in 3 acts ... on level six the boss will be a big number 6 that throws little number 7s, on level 7 the boss will
be a big number 7 that throws little number 6s ... if he kills you he does money spread animation".

**Who is where.** `boss_kind(n)` reads the stage number: 4, 8, 12 and 16 give John Pork, 6 gives the big 6, 7 gives the
big 7, and every other stage keeps Barone Brodo. `stage_has_cage(n)` puts Ballerina Cappuccina's cage at `LW - 13` on the
same four stages; the cage is a box of bars with a brass lock and her cappuccino-cup ballerina inside it (the same art
that waits at the end of a Viper Bros level, now one function, `ballerina_at`).

**The four John Pork stages.** In `plat_tick` a John Pork boss that runs out of health does not die: he keeps 1 HP and
`pbeat = BEAT_TAKE` starts. `plat_beat` walks him and the cage off screen for 90 frames, then prints JOHN PORK TOOK HER /
TO ANOTHER CASTLE for 170 frames and starts the next stage. He shoots like every other boss (a bullet at the player every
60 frames) and never walks, so he guards the cage.

**The last stage (16).** His health is 70 an act, so 210 hits in all (three times a normal stage 16 boss). When an act
runs out he takes no more damage (`wait`), punches the ground (`ppunch`, drawn as two shockwaves at his feet) and three
regular men fall from `y = 10.5` at three marks around him. The next act stays shut until every one of them is dead, by
chisel shot or by stomp. After act 3 he vanishes, `pkey` draws a key where he stood, Triple T walks to the key and then to
the cage, the bars open (`pcage = 2`, an open cage with her still inside), and TRIPLE T AND BALLERINA CAPPUCCINA / LIVED
HAPPILY EVER AFTER shows for 420 frames before the game over screen.

**The number bosses.** `seg_digit` draws a seven-segment digit from quads, so the big 6 and big 7 need no art: the boss is
one digit at 1.45 scale, and each shot it throws is the other digit at 0.22 scale (`Bl.num`). The big 6 throws 7s, the big
7 throws 6s.

**The money spread.** If a John Pork shot takes the last life, `pbeat = BEAT_MONEY` holds the game for 150 frames: he fans
a fistful of cash (a green fan in his hands, and twelve notes drifting round him) before the game over screen.

**John Pork's art.** The owner's three sheets (running and gunning, ground punch, money spread) landed on `main` in
commit `1c17ef5` at the repository root. The platformer draws everything with coloured quads, so the drawn John Pork
follows the sheets: pink pig head with the big round snout and pointed ears, blue denim jacket open over a white shirt,
brown cargo pants and brown boots, a pistol in his right hand, the arm straight down with a fist on the ground while
`ppunch` runs, and a fan of green notes in both hands while `money` is set.

ROM `icw_wrestling.nds` 1,893,764 B, md5 `22f83076`; the ROM holds BALLERINA CAPPUCCINA, JOHN PORK, TO ANOTHER CASTLE
and LIVED HAPPILY EVER AFTER, and no PIROUETTA string. NOT PLAYED: no DS emulator here (no libGL, no py-desmume).

## 26. Jabroni Hawk: the vert grind sticks (2026-12-10)

Owner: "you still get stuck grinding vert ramps and still cant do airborne combos on jabroni hawk or tony soprano fix it".

**The stick.** Sixth pass made a lip trick out of the coping on every catch (`if (r->kind == 2) gtype = 10..17;`), and a
lip trick is a stall: `gpos` does not advance, `spd = 0`, and the only exits were `ku & KEY_B` or `stall_t >= 75` (1.25 s
of standing still on the coping). Worse, after the drop-in `cope_catch()` still saw X held and the board within 10 cm of
the coping, so it snapped back on the next frame, and again, for as long as the button was down.

**The fix.** `try_grind()` now does what Tony DS does: `int lip = vert;` at the top, and the coping becomes a lip stall
only when it is caught out of a vert air; a coping taken from the ramp or the deck rides the normal grind table (`gtype
0..9`, 15), so it travels along the coping and ends at the corner or on B. A lip drops in on `ku & KEY_B`, on `kd &
KEY_X`, or after 40 frames. A new `still_t` counter is set to 20 at every drop-in and off-the-coping exit and blocks
`cope_catch()` for those frames, so holding X cannot stick the board back on the pipe. The air flip window went from 5
frames to 3 and the vert air hangs a little longer (`0.0064` gravity instead of `0.0075`), so a flip plus a grab fits in
a plain air.

ROM `icw_wrestling.nds` 1,893,764 B, md5 `b9df6599`. NOT PLAYED: no DS emulator here.

## 27. Triple T's Carved Quest: the stage jump, the number bosses' limbs, the 7 that looked like a 1 (2026-12-10)

Owner: "a problem with triple t's quest is it now launches the next level anytime you shoot an enemy down, also the 6 and 7
should have arms and legs, also the six is throwing 1s instead of 7s make it clearer".

**Stage jump.** The enemy-kill branch in `plat_tick()` ended with `if (shooter || e->kind) { plevel++; gen_level(plevel);
return 1; }`. `shooter` is true on every stage that has the rifle, so any killed minion (kind 0) advanced the stage at
once; on stage 16 the first minion that fell would skip the last fight and the ending. It is `if (e->kind)` now: only a
boss (kind 1, 3, 4 or 2) ends a stage. Minions give 100 points and stay dead. The walker stages still end on the
Ballerina flag (`'F'`), and stages 4/8/12 still end after John Pork's run-away beat, not when he is shot.

**Arms and legs.** `number_boss()` was a digit on a slab. The digit now stands on two legs with brown boots, and two arms
come out of its sides with white gloves at the ends; the whole figure bobs together. The scale dropped from 1.45 to 1.2 so
the figure is still about 3 m tall, like Barone Brodo and John Pork.

**The 7 that looked like a 1.** `seg_digit()` builds the digits from seven segments, and a seven-segment 7 is a top bar over
a right-hand column: a 1 with a roof, especially at bullet size. Every 7 now gets a four-block diagonal stem from the top
bar down to the bottom left, so it reads as a 7. The thrown numbers were also about 0.2 m high (roughly 2 pixels), so they
are 0.5 scale now, drawn on a dark plate: the big 6 still throws little 7s and the big 7 still throws little 6s, and each
one is readable.

ROM `icw_wrestling.nds` 1,894,788 B, md5 `38e25b6f`, in the artifact and in all six zips. NOT PLAYED: no DS emulator here.

## 28. Wrestling matches last: the AKI pin race, damage over 25 moves, momentum (2026-12-10)

Owner: "the wrestler cpu will hit you with one or 2 moves and pin you with ease, a wrestling match is supposed to take
longer, I want you to research how 3d wrestling games function and make this more like a real wrestling game".

**What the real games do.** WWF No Mercy and its family (WrestleMania 2000, WCW/nWo Revenge) hide a health value of
0..255 and show only momentum ("spirit"). Every pin starts a hidden escape clock: it is tiny for a fresh man, so his first
cover is a 1 count, and it grows past the 3 count as he wears down. The clock is
`95 + pinner.spirit/5 + finisher bonus + 2 x pins taken - (defender.spirit/3 + defender.health/2) + recent damage`, and a
man at spirit 90+ can always kick out at 2.9. The referee counts once a second for three. Momentum drifts toward 50, the
losing man gains it faster, and the CPU only covers when its read of the rival's health says he is finished. The ref
breaks a pin if the pinned man's body crosses the ropes. (No Mercy decomp notes `pins_and_holds.md`,
`damage_and_spirit.md`, `ai.md`; No Mercy and WCW/nWo Revenge manuals.)

**Copied here, in `match.c`:**

- `pin_esc` is set at the cover: `60 + pinner.spirit/3 + 25 if the pinner has a full meter + 4 x pins he has taken +
  (100 - health) x 1.4 - defender.spirit x 0.6 - recent damage x 1.5`, floor 25, and 145 instead of a pin when the
  defender's spirit is 90+. The referee counts every 50 frames (3 counts at frame 138). The clock loses one frame per frame
  and the player takes 8 frames off per A/B press (12 in the last count). The CPU does not mash; its health and momentum
  set its escape.
- The count table with a plain pinner (spirit 30) and recent damage 10: health 100 kicks out at frame 37 (no count), 80
  at 65 (1 count), 60 at 93 and 40 at 121 (2 count), 30 at 135 (2.9, a near fall, and the KICKED OUT AT 2 banner plays),
  20 at 149 and 10 at 163 (pinned). A finisher-ready pinner pins a man at health 30 (clock 160).
- `hurt()` lands 60% of the listed damage, so 100 health takes about 25 moves instead of 10. Each hit cuts the health the
  man can recover to by a quarter of the damage, to a floor of 64.
- A man under half health gains 2 momentum a hit instead of 1; spirit drifts toward 50 every 2 s; a standing man wins
  1 health back every 3 s, never past the cap.
- The CPU covers at under 35 health, or under 60 with a 30% chance, and goes for a submission only under 40. So it works
  the match before it tries to win it.
- Rope breaks, the 3 count and the near-fall banner are unchanged.

ROM `icw_wrestling.nds` 1,894,788 B, md5 `dd79d363`, in the artifact and in all six zips. NOT PLAYED: no DS emulator here.

## 29. Story matches get harder, chapter by chapter (2026-12-10)

Owner: "in the story mode for each character matches should start easy and gradually get harder toward the end of the
storyline".

Every story is eight chapters, and the match in chapter N is now rated at level N-1. `match.c` carries the rating in
`int match_level` (0..7). The story engine sets it just before a story match from the chapter it is playing, and sets it
back to -1 after the match. -1 means a one-off match (the SINGLE MATCH button), and it keeps the old balance, which is
level 3: the middle of the new curve. So the free play game does not change.

What the rating changes in `match.c` (all of it lands on the rival, never on the player):

| Chapter | Rival damage | He covers below | Cover chance when the rival is under gate + 25 | His starting momentum | Frames added to his own kick-out |
| --- | --- | --- | --- | --- | --- |
| 1 | 85% | 20% health | 12% | 10 | 0 |
| 2 | 90% | 25% | 18% | 17 | 3 |
| 3 | 95% | 30% | 24% | 24 | 6 |
| 4 | 100% | 35% | 30% | 31 | 9 |
| 5 | 105% | 40% | 36% | 38 | 12 |
| 6 | 110% | 45% | 42% | 45 | 15 |
| 7 | 115% | 50% | 48% | 52 | 18 |
| 8 | 120% | 55% | 54% | 59 | 21 |

- **Damage.** `land_hit()` multiplies a hit by the rival's percentage, so chapter 1 is a slow starter and chapter 8 hits
  for a fifth more than the old game.
- **Covers.** In `ai()` the cover gate and its chance move with the chapter. Chapter 1's rival only covers a man under
  20% health, so he almost never steals the match; chapter 8's covers under 55% and takes half of those chances.
- **Pressure.** The block chance, the strike chance and the wait between moves follow the same rating: chapter 8 blocks
  one attack in 5, swings 4 times in 100 idle frames and waits 50 frames, against 1 in 12, 1 in 100 and 85 frames in
  chapter 1. A submission needs the rival under 34% health in chapter 1 and 48% in chapter 8.
- **Momentum.** The story rival starts a chapter match with 10 momentum (chapter 1) to 59 (chapter 8), up from a flat 30
  before, so later chapters reach a finisher sooner.
- **Kick-out.** When the player covers the rival, `try_pin()` adds the rating x 3 frames to the rival's escape clock, so a
  late rival fights the pin harder. The old 145-frame cap for a man at momentum 90+ is unchanged.

The story engine change is in `story.c` (OP_MATCH sets `match_level` from the chapter, and a second match in the same
chapter is one level higher). That file is now tracked as `ds/icw_source/story.c`, and the same copy ships in the release
source zip as `NR_ROMS/Source/icw_wrestling_ds/rom/source/story.c`.

ROM `icw_wrestling.nds` 1,895,812 B, md5 `22384228`, in the artifact and in all six zips. NOT PLAYED: no DS emulator
here, so no chapter match was wrestled. The table above is from the formula in the source, and the build passes.

## 21. Cruisin' the Planet: steering you can hold, and crashes that show (2026-12-10)

Owner: "the cruisin the planet game in icw, the steering is very difficult, no crash animations when colliding with cars
or going off track make it more like getaway driver and driving on convenience store 64".

**Why the steering was difficult.** The old `cruise_tick` moved the car sideways by
`0.115 * (0.30 + cr_v) * (1 - 0.32*cr_v)` metres a frame: 0.09 m at top speed, about 5.5 m/s. The road's centre line
`7*sin(d*0.012) + 4*sin(d*0.031)` swings at up to 0.15 m a frame at 165 km/h, about 9.4 m/s. A fast bend therefore asked
for more sideways speed than the car had, so no amount of steering could hold the lane. The car's nose also pointed away
from the turn (`yaw = steer * ...` with the steering sign the other way), which read as sliding.

**Handling now.**
- Steering is a sideways speed: `5 m/s` at a crawl and `9 m/s` at 165 km/h (`CR_LAT_MIN`/`CR_LAT_MAX`), eased over about
  four frames, with the handbrake adding 30%.
- The road's own sideways rate (`curve_rate`) is added to the command, so following a bend is a small correction.
- With the D-pad released a lane assist pulls the car back to the centre at up to 5 m/s, so a tap does not leave you
  sliding into the rail.
- The road's wander is halved (`6*sin(d*0.010) + 2.5*sin(d*0.024)`), and the nose points into the turn.

**Crashes now** (`cr_crash` and the `CrFx` spray), the same shape as Getaway Drivers' wreck and recovery:
- A sideways rail hit above 5 m/s, or ramming a slower car with a closing speed above 14 m/s, wrecks the car. It spins,
  rolls, hops, slides to a stop, throws dust and sparks, and shakes the camera. The message is `WRECKED!` / `TOTALED!` /
  `OFF THE TRACK!`, and `DMG` rises on the HUD.
- After 1.1 to 2.2 s the car is set back on the road, straight, with the engine stalled: `HOLD A TO GO`. Holding A
  catches it sooner.
- A shallow rail touch scrapes, throws sparks and pushes the car back; a light traffic touch is still `BUMP!` with a
  speed cut and a sideways shove.
- The car body shows the damage: a dark crumpled bonnet from the second crash, a crushed roof from the third, and black
  smoke from the bonnet while it is dented.

**A readout for the handling.** Building with `-DCRUISE_PROBE` prints `OFF` (metres from the road centre), `LAT`
(sideways m/s), speed, the wreck timer and the damage under the HUD. It is off in the shipped build.

**Checked in DeSmuME here**, on a build made with `-DARCADE_TEST=4 -DCRUISE_PROBE` that boots straight into the cabinet
(a tap on INSERT $1, then START):
- hands off the D-pad at 175 km/h the car holds its lane (offset 0.02 m, wreck 0);
- a 35-frame left tap at about 100 km/h moves the car 3.3 m; 40 frames later it is back to 0.8 m and returning, no wreck;
- holding right at speed reaches the guard rail: `OFF THE TRACK!`, the car tumbles onto its side, then rejoins the road
  with `HOLD A TO GO`;
- ramming traffic shows `TOTALED!` with the same tumble, and three crashes raise `DMG` to 2.

ROM `icw_wrestling.nds` 1,899,908 B, md5 `2931958a`, NDS header intact (`HOMEBREW`, ARM9 at 16,384, entry `0x02000800`),
in `ds/artifacts/icw_wrestling/`, the seven download zips that carry ICW and `releases/NOTAREAL_ROMS.zip` (which also carries this
`arcade.c`). `make` exits 0 with no `arcade.c` warning.
NOT CHECKED: the handheld, the feel in the hands, and the HUD text at the handheld's screen size.

## 22. Every move is two bodies; Viper Bros gets its own ending (11 December 2026)

Owner: "the wrestler you play as and your opponent do[s] ... not look like [they are] doing the move ... I lost a match
playing as Steve to Austin who did a chokehold but on my screen I was on the ground and Austin was standing with his arms
out ... it should look like the actual move that wrestlers do ... the controls should work in a way like I'm playing
wrestlemania 2000 for the n64".

**The bug he saw.** The submission states were written as one pose each: `S_SUB_A` knelt the attacker in front of the
rival and `S_SUB_D` laid the rival flat on his back. That is a chokehold that shows a man standing over a man lying down,
which is exactly what he described. A second fault ran through every grapple: the two halves of a move were animated on
separate timers with an offset in each man's own frame, so the victim drifted to where the move did not put him.

**What changed in `match.c`.**
- `pair_frame(att, def)` is the whole two-man animation. It builds the attacker's pose, the victim's pose and the
  victim's world position from one frame anchored on the attacker (`place_def` puts him a set distance and side in front,
  facing back). The move id (`pairmv`) is set when the grapple is decided, so both halves draw the same move.
  Moves: 0 body slam, 1 DDT, 2 neckbreaker, 3 belly-to-belly suplex, 4 chokeslam, 5 the forehead-tap finish.
  Timings follow the old ones (slam lands at frame 80, DDT and neckbreaker at 46, chokeslam at 88), so balance is unchanged.
- `hold_frame(att, def)` is the same for the three submissions. The sleeper puts the attacker behind the victim with his
  right forearm under the chin and his left hand on the head; the victim is on both knees facing away, hands clawing at
  the arm, head pulled back. The arm bar puts the victim on his back with the held arm straight out; the leg lock puts him
  on his back with the knee barred. `try_submit` places both men for the hold it picked.
- The tie-up is a collar and elbow for both men instead of two men reaching forward, chest to chest at 0.55 m.
- The cover is now chest on chest, head to head (`a->yaw = d->yaw + 180`, attacker 0.15 m off the victim's pelvis) instead
  of a man lying at right angles across the ring.
- A man in a hold uses motion class `MC_GRAPPLE` instead of `MC_FALL`, so he is held, not dropped.

**The pad, the way the AKI games do it.** A strikes, and tapping A again continues the chain. B grapples; the direction
held at B chooses the move, and pointing the pad during the tie-up re-chooses it until the lock resolves
(`if (s->state == S_LOCK_A && s->t > 6 && in_dir) s->mv = in_dir;`). L blocks. Hold R and point to run. Y pins a downed
man or taunts. X picks up a weapon, climbs the cage or takes the top rope. B+DIR on a downed man locks a hold; A or B
mash out of one. The hint lines on the bottom screen list the same layout.

**Viper Bros (`arcade.c`, the `shooter == 0` cabinet only; Triple T's Carved Quest is unchanged).**
- Each level ends with John Pork doing a money spread (`john_pork(..., 1, 0)`), not Ballerina Cappuccina.
- The pickups are white rocks (`rock_at`) and long glass cylinders (`tube_at`) instead of green/gold coins; they are the
  same 50 points, so the game rules did not move.
- Level 8 is the last level. Touching the end there plays a 300-frame scene: Viper (`viper_at`, lifted out of the old
  inline body) stands centre with a girl on each side (`girl_at`, pink and lime two-piece, both holding a fan of notes),
  the message says the run is cleared, then the cabinet ends the run. The HUD shows `STAGE n/8`.

**Checked in DeSmuME here**, on a build made `-DMATCH_TEST -DMOVE_TEST` that starts Steve vs Viper and scripts moves:
the tie-up reads as a tie-up with both men's hands on the other, the body slam shows a body lifted horizontally and then
laid out on the mat, the sleeper shows the attacker standing behind with the man on his knees in front of him under the
banner `SLEEPER HOLD LOCKED IN!`, and the pad hint lines show the new layout.
Viper Bros was checked the same way, on a build that starts on level 8 and lands near the level end: the end figure is
John Pork with a fan of green notes instead of the ballerina, and touching him shows `VIPER BROS: THE MONEY SPREAD`,
`YOU CLEARED ALL 8 LEVELS!` with Viper in the middle and a girl in a two-piece on each side, both holding out notes,
under `STAGE 8/8`. That check found one fault and it is fixed: the scene was drawn at world x = pcam, so it sat off
screen; it draws at the screen centre now.
NOT CHECKED: the arm bar, the leg lock, the DDT, the neckbreaker, the chokeslam and the pin on screen; the handheld;
the feel in the hands.

ROM `icw_wrestling.nds` 1,907,076 B, md5 `5964a74a`, header intact (`HOMEBREW`, ARM9 at 16,384, entry `0x02000800`).
`make` exits 0 with no `match.c` or `arcade.c` warning. The artifact, the nine download zips that carry ICW and
`releases/NOTAREAL_ROMS.zip` (ROM plus the whole `ds/icw_source` tree) were repacked and md5-checked.

## 9. Ponyville, the road ends, friendships and the romance (world.c, rooms.c, save.c, caw.c, tools/gen_ponyville_signs.py)

Owner: "every drivable direction should lead to different areas with buildings npcs and new content, npc dialog gives you
multiple choice responses so you can develop friendships with different people, if you play as squid or austin you can
even have romantic relationships with 1 of 3 female npcs in the new areas, Janice, the rich superfan of ICW, Hemavati the
woman that designs the wrestling championship belts, or Mariah, the woman that dances at the strip club in the next town
over".

**Roads go four ways.** `Road` in `world.c` held one destination (`to`). It now holds `to[4]`, one per end of the road
(north, south, east and west; 255 = no road that way), so the two ends of the same road are two different places. Driving
to an end arrives at the opposite end of the new road, facing into the map. What the network does now:

| from | north | south | east | west |
|------|-------|-------|------|------|
| Lakewood | Route 9 | - | - | - |
| Route 9 Truck Stop | Ponyville | Lakewood | - | - |
| Ponyville | - | Route 9 | - | - |
| Prince Royal Plaza | - | - | - | Storage Yard |
| Plaza Storage Yard | - | - | Plaza | - |
| Moonlight Holler | Far Field | Creek Bridge | - | - |
| Creek Bridge | Holler | - | - | - |
| Far Field | - | South Farm | - | - |
| South Farm | Far Field | - | - | - |

**Ponyville, the next town over** (district 8, `ground` 5). A paved main street with sidewalks, lamps and a neon marquee.
Five buildings, all with doors that work: THE PALOMINO (the club, room 13), HEMAVATI'S BELTS (room 14), JANICE'S HOUSE
(room 15), PONYVILLE MOTEL (the trailer room 11) and PAWN AND PAWN (Shawn's room 6). Three new rooms in `rooms.c` carry
the club stage, the belt workbench and Janice's belt wall. The three new storefront signs are made by
`ds/icw_source/tools/gen_ponyville_signs.py` (`fa_pal`, `fa_belts`, `fa_janice`), so the club does not wear another
shop's sign.

**Choices and friendship.** An `NpcDef` now carries a question (`q`), up to three answers (`opt`), the reply to each
(`reply`), the friendship step for each (`fr`), the friendship slot (`fs`) and a romance slot (`love`). After the greeting
the phone shows the question and the answers; UP/DOWN picks one, A says it. `friend_pts[24]` holds one count per person and
is shown as `FRIEND n` in the dialog. Ten people in the old town and on the roads have a question (Cliff, Heather, Joe,
Rebecca, Steve, the trucker, the mechanic, the watchman, the fisherman, the Ponyville doorman), plus the three women.
Friendship and the romance are saved (`SaveData` in `caw.c`; the save magic is now `ICW4`, so an old file is refused).

**The romance.** Only SQUID or AUSTIN can ask, only at friendship 2 or more, and only while no one else is already their
partner. Then a fourth answer, ASK HER OUT, appears. The answer sets `lover` (1 Janice, 2 Hemavati, 3 Mariah), adds 3
friendship points, pays a one-time $60 present, and puts her name in the phone's title bar. JANICE is the rich superfan
outside her house, HEMAVATI the belt maker outside her shop, MARIAH outside the Palomino.

**Checked in DeSmuME here**, on test builds (spawn moved by a temporary edit, no debug define worked through `DEFINES`):
- Ponyville renders with the street, the lamps, the sidewalks, the marquee and five labelled buildings; the phone map
  draws the street. The Palomino sign and door prompt work and A opens the club interior (stage, bar, booths, bartender).
- Janice's greeting, then the question with three answers and the highlighted row; answering gives `FRIEND 2`; a second
  visit at friendship 4 shows a fourth row, ASK HER OUT; choosing it shows her answer, moves the money from $120 to $180
  and puts JANICE in the phone title bar.
- Driving with world start hooks: Lakewood, hold UP, arrive at ROUTE 9 TRUCK STOP, keep holding UP, arrive at PONYVILLE.
- Shipping ROM boots to the NOTAREAL logo at frame 120 and the ICW THROWDOWN title ring right after.

NOT CHECKED: the handheld; the other two roads (Holler to Far Field and Creek, Plaza to Storage) were not driven; the
Hemavati and Mariah conversations were not opened; the romance was not tested as Austin; the old save is refused (that
was not run); the palettes of the night street on real hardware.

ROM `icw.nds` 2,010,500 B, md5 `c6d49bb5` (was 1,984,900 B, `b7748d80`).

## 10. The pad-check shortcut is gone, and there is room for twelve more wrestlers (main.c, cast.c, icw.h, ui.c)

Owner: "I plan on making 12 more wrestlers, so we will need a 2nd screen of wrestlers to choose from I will send you the list
of wrestlers next but prepare the screen and the space in the code for 12 new wrestlers but you left some kind of l r test
on the start menu for some reason remove that".

**The L+R test is out.** The start menu drew a footer strip reading `L+R: INPUT TEST` and opened the pad screen when both
shoulder buttons were held. The strip, the shortcut and the `input_test()` screen in `ui.c` are deleted, so nothing on the
menu mentions it and there is no hidden way in.

**Twelve open slots.** `C_SLOT1 .. C_SLOT12` are new cast ids before `C_COUNT` (now 29). Each has a `Def` in `cast.c` with a
placeholder name (`SLOT 01` .. `SLOT 12`), a plain look in colours that differ, a gold plus portrait and a finisher number.
A slot already works everywhere a wrestler does: the roster picker, a match (it has no entrance theme until one is set), the
town, the arena. To finish a wrestler, change its `Def` line: name, face `.bin` and portrait `.bin`, skin, hairstyle, gear
colours, build, height, `.fin`, `.heel`. No other file needs to change. `cast_theme()` needs a preset in `P[]` in `cast.c`
if the new wrestler should have an entrance song.

**The second page.** `pick_cast()` in `cast.c` now shows twelve per page (six across, two rows). More than twelve makes
`PAGE 1/2` (or more); L and R switch pages and start the page on its first tile, and the footer reads
`L/R: PAGE   D-PAD + A: PICK   B: BACK`.

**The D-pad turns the page too (2026-12-13).** The owner reported that `L` did nothing on his handheld, while the buttons
work in the town. L and R do work here (an `L` press on page 1 showed `PAGE 2/2`), so the code path was right; to give the
second page a way in that does not need a shoulder button, `RIGHT` on the last tile now opens the next page and `LEFT` on
the first tile opens the previous page. Inside a page the D-pad still moves one tile. `SELECT` also turns the page, and
the page keys read the held word as well as the down edge, so a tap that lands between two key reads is not lost. The
hidden `L`+`R` "leave the arcade cabinet" lines in `interior.c` are removed, because the owner asked for that test to be
out. `ROSTER[24]` in `main.c` holds page 1 (the original twelve) and page
2 (the twelve slots), so `CHOOSE YOUR WRESTLER`, `CHOOSE YOUR OPPONENT` and `EXPLORE AS...` all have two pages. The story
list (`STORY[9]`) is unchanged: a slot needs a written story before it belongs there.

**Checked in DeSmuME here:**
- The start menu shows the four art buttons, a gold frame on the highlighted one, and no L+R strip or text
  (`ds/artifacts/icw_wrestling/screens/start_menu.png`).
- `EXPLORE AS...` shows `PAGE 1/2` with the original twelve; R turns to `PAGE 2/2` with twelve gold-plus tiles named
  `SLOT 01` .. `SLOT 12` (`ds/artifacts/icw_wrestling/screens/roster_page2.png`).
- Picking SLOT 01 on page 2 loads Lakewood with the slot as the walker; no crash.

NOT CHECKED: a match played as a slot or against one; the L/R page keys on real hardware; the touch tapping on page 2.

ROM `icw.nds` 2,011,524 B, md5 `05acfd94` (was `3799c5fd`; the twelve slots first shipped as `3799c5fd`).

**Seen in DeSmuME (2026-12-13):** `EXPLORE AS...` on `PAGE 1/2` with STEVE highlighted; one `LEFT` shows `PAGE 2/2` with
`SLOT 12` highlighted (`screens/roster_page2_dpad.png`); on the newer build one `SELECT` shows `PAGE 2/2`
(`screens/roster_page2_select.png`) and one `L` shows `PAGE 1/2` again.

## 17. Pad turns the town view, B stops running, the roster stays on its page, and the air spin moves to the D-pad (2026-12-13)

Owner: "the right trigger would make you run, but now the B button also makes you run ... I want the left and right buttons
to now turn your point of view ... [the picker] tries to force you to this second menu that's still blank ... when you get
air from the vert ramp, you're not able to turn mid-air ... I want to use the directional buttons. The L and R should work
the way the Tony Hawk games work."

`ds/icw_source/source/world.c` (the open town) and `rooms.c`:
* **B is not a run key.** `run = (kh & KEY_R) != 0` in the town and `sp = (kh & KEY_R)` in the rooms. The HUD already said
  `R: RUN`.
* **The D-pad turns the view.** LEFT adds and RIGHT subtracts 2.2 degrees a frame to `camyaw`; UP walks the way the view
  looks and DOWN backs up. The walk vector is built after the turn, so the pad always matches the screen. Before this the
  view was fixed until the car drove or a new place loaded, and LEFT/RIGHT strafed.

`ds/icw_source/source/cast.c` (the wrestler picker):
* LEFT and RIGHT now walk the cursor round the page it is on and stop at that page's ends. They used to flip the page at
  the last tile, which pushed the player onto page 2 (the open slots, still unnamed), so the pick looked impossible.
* L, R and SELECT are the only page keys. The footer now reads `L/R: PAGE   D-PAD: PICK   A: OK  B: BACK`.

`ds/icw_source/source/house.c` (Jabroni Hawk):
* **The air spin is on the D-pad.** `sdir` reads KEY_LEFT / KEY_RIGHT and keeps the measured rates: 9 degrees a frame on the
  flat, 6 in a vert air. L and R no longer spin; they stay the trick modifiers (flip and grab variants), with L the nollie
  and R the revert, which is the Tony Hawk pad. The HUD line and the move list now read `LEFT/RIGHT SPIN`.
* **The vert landing comes down the wall it left.** `land()` set `yaw = 180 - yaw + 2 * spin`, which counted the spin twice
  and could send the board back up the wall after a 180. It now sets the heading from the wall (`yaw = sz > 0 ? 180 : 0`),
  so a half turn that already faces down the transition is left alone and a full turn is brought round.

Checked in DeSmuME with `ds/tools/dsrun.py`:
* `-DSKATE_TEST` build, `--keys "30-39:B,40-99:RIGHT"` (crouch, ollie, then hold RIGHT in the air): the HUD shows
  `OLLIE + 360 SPIN` and the score. Holding RIGHT in the air did nothing before this change. Shots:
  `shots/icw_air_spin_midair.png`, `shots/icw_air_spin_dpad.png`.
* `-DWORLD_TEST=0` build, `--keys "880-940:LEFT,960-1010:RIGHT"`: the view swings about 90 degrees left and then back right
  from the same spot in Lakewood (`shots/icw_world_view_before.png`, `_left.png`, `_right.png`). The bottom line reads
  `R: RUN`.
* Shipped build, `--keys "850-853:DOWN,880-883:A,920-923:A"` then 14 separate RIGHT presses: the picker stays on
  `PAGE 1/2` with the cursor wrapped round page 1, and `A` then opens `CHOOSE YOUR OPPONENT`
  (`shots/icw_roster_page1.png`). Before this change the 13th RIGHT press showed the unnamed slot page.
* A vert air still scores (`BIG AIR` on landing) with RIGHT held in the air; the spin at the measured 6 degrees a frame was
  too short to reach 180 there, so the air paid as a big air, not as a spin.

ROM: `ds/icw_source/icw.nds` and `ds/artifacts/icw_wrestling/icw_wrestling.nds`, 2,011,524 B, md5
`d5069318a3cb15f5571093157ef3740d`.

Not checked: the RG DS Plus (DraStic) and the feel in the hands; the B-run removal was read in the source, not measured
against the old speed; the vert landing heading was seen only as a clean landing, not frame by frame.

## 18. Jabroni Hawk: a fast spin, Tony Hawk spin combos, and ramps that keep the momentum (2026-12-13)

Owner: "The body spin needs to move faster so that you can do a 360 kickflip, a 360 heelflip, a 180, a 540, a 900, a
720 ... I don't want my momentum to stay the same or slow down when I go up the ramps. That's not how physics works."

`ds/icw_source/source/house.c`:

* **The spin builds.** It starts at the measured Sk8land rate (7 degrees a frame off the lip, 9 on the flat), gains half a
  degree a frame while LEFT or RIGHT is held, and tops out at 20. A flat ollie now turns about 530 degrees and a 60-frame
  vert air about 1,000, so 180, 360, 540, 720 and 900 are all reachable. The top is held at 20 so a landing still has
  about three frames of slack to come round square; at 24 a single frame decided between a clean landing and a bail.
* **The spin is named with the trick.** `air_last` remembers the last flip or grab of the air and `land()` names the pair
  as the Tony Hawk scoreboard does: `540 KICKFLIP`, `360 HEELFLIP`, `720 INDY`, or a plain `540 SPIN` when no trick was
  made. A half turn pays 200 points. The move list now says `Y + DIR: FLIP, THEN DIR: SPIN`, so the way to a 360 kickflip
  is on the page: press Y for the flip, then keep the direction held to turn.
* **The ramp keeps the momentum.** Rolling up a wall no longer sheds speed, the pump adds 0.014 a frame, the way back
  down adds 0.006, and the top speed is 0.44 instead of 0.32. A vert landing pays the air time back up to 0.44, and the
  speed a pump builds now bleeds off the flat at half the old rate, so a line can carry it into the next ramp. The launch
  lift stays at 0.19, because a taller air was landing past the ramp.

Checked in DeSmuME with `-DSKATE_TEST` builds and `ds/tools/dsrun.py`:
* `--keys "30-39:B,40-42:Y,45-99:RIGHT"` (crouch, a flat kickflip, then hold RIGHT): the bottom screen reads
  `OLLIE + KICKFLIP + 540 KICKFLIP`, 760 points (`shots/icw_540_kickflip.png`). Before this change the same input gave a
  360 at most, and the spin was listed on its own line.
* A run into the far quarter pipe with the pump held on the wall scored `BACKFLIP + BIG AIR + SLOPPY LANDING`, 1,629
  points from one air (`shots/icw_ramp_air.png`); before the speed change the same run paid 223.
* A fixed 56-frame spin off the lip bailed: at a fast rate the landing has to be timed, as it does in the Tony Hawk games.
  No landed 720 or 900 was captured; the harness presses keys on fixed frames and cannot time the release.

ROM: `ds/artifacts/icw_wrestling/icw_wrestling.nds`, 2,011,524 B, md5 `3252ac8b838b06d853ee6081147ba13c`.

Not checked: a landed 720 or 900, the feel in the hands, the RG DS Plus, and whether 0.44 is too fast for the small floor.

## 19. Jabroni Hawk: Tony Hawk landing and scoring rules (2026-12-13)

After the spin was made fast, the owner asked for the same ramp and street combos the Tony Hawk games have, and for both
skaters to be fixed. `docs/THPS_REFERENCE.md` section 10 now lists the traced rules.

`ds/icw_source/source/house.c`:
* **A spin no longer bails.** Only a flip that is nowhere near round (the sum of the board angles over 42°) puts the
  skater down. A spin that comes up short scores fewer half turns, as the reference does; it used to bail above 70° off
  square, which at a fast rate was one frame of timing.
* **The spin pays the reference multiplier:** 180 1.5×, 360 2×, 540 3×, 720 5×, 900 9×, and two more per half turn past
  900, on a 100-point base. It was a flat 150 a half turn.
* **The landing heading is the travel line.** `yaw` is set from `yaw - spin`, so a body turn never steers the board and
  a 360 lands just as it left. A vert air that still points up the wall is turned back down it, once, on the landing.

Seen in DeSmuME (`-DSKATE_TEST`): crouch, flat kickflip, hold RIGHT → `OLLIE + KICKFLIP + 360 KICKFLIP + SLOPPY LANDING`
and a clean roll-away. No spin bail in any run after the change.

Not checked: a landed 540/720/900 in a vert air, the handheld.

## 20. Landing grade and the half-turn bank (2026-12-13, second pass)

Two things made a clean spin look like a bad landing and a barely-turned spin look like a good one.

* **A spin marked the landing sloppy.** The grade added `spin-off-the-half-turn / 55` to the flip error, so a 360 that
  stopped 45 degrees past square scored SLOPPY LANDING and lost its bonus, with the board square and the skater standing.
  The reference never punishes a spin: a spin cannot bail and cannot make a landing sloppy. The grade is the flip error
  now (over the same 42 degrees that bail), and the spin only nudges it by a fifth of a step.
* **The name dropped halves the reference keeps.** A spin counted a half turn only within 55 degrees of square. The
  reference banks a half up to 132 degrees past it (`(spin + 132) / 180`), so a 150 degree air pays 180 and a 500 degree
  air pays 540. That is now the rule here.

Checked after the change in Tony Soprano DS (same code, same rules): a 150 degree vert air landed as `180 SPIN + BIG AIR`,
486 points, no SLOPPY LANDING row.

## 21. John Pork's money spread reads as cash (2026-12-13)

Owner: "you cant tell what john pork is doing in his money spread animations it looks like hes holding a green box on
viper bros".

**Cause.** In `arcade.c` the money pose drew five green slabs that each ran the full width of his body (`a - 0.66` to
`a + 0.66`), stacked 0.17 apart at chest height. They met in the middle and made one green rectangle. His arms stayed
at his sides and the pose still drew the pistol, so nothing said "cash".

**Fix.** The money pose is its own branch of `john_pork()` now:

* Both arms come up and out from the shoulder in two steps (upper arm to the elbow, forearm down to the fist), drawn in
  front of the body, with a pink fist at the end of each.
* Each fist holds a fan of **four wide bills** (`0.40` wide, `0.20` tall), each one further out and higher than the last,
  with a light top edge and a pale printed band across the middle. The two green tones alternate so the bills separate.
* The fans wave a little (`sinf(t * 0.22f)`), so the pose moves like a man showing the money off.
* The pistol and the gun arm are not drawn in this pose, and the old green slabs are gone.

**Checked in DeSmuME** on a `-DJP_POSE_TEST` build that draws his three poses side by side (gun, ground punch, money
spread): `ds/artifacts/icw_wrestling/screens/john_pork_money_spread.png`. Both fans of bills read as money in each hand
and the arms show behind them. The test build and its hook were removed before the shipped ROM was built.

ROM: `icw_wrestling.nds` 2,012,548 B, md5 `778f20d9af24e4a53294341b77607f88`.

**Not checked:** the pose at a real level end (it is the same `john_pork(..., 1, 0)` call) and the handheld.

## 22. A new arena floor and crowd texture (2026-12-13)

Owner: "all prerender graphics should be improved on all the games to the point its possible".

The pre-rendered art of the DS games is the ring, the crowd and the wrestler pictures. Two of those textures were the
weak ones:

* **Floor** (`tex_floor.bin`, 64x64, 4 bpp, 16 colours, repeats 8x8 over the 30 m floor). It was near-black noise, so the
  arena floor read as an empty dark sheet. It is polished concrete now: four slabs per tile with a lit joint, a tone per
  slab, aggregate speckle, scuffs, and a light blur so it looks worn and shiny.
* **Crowd** (`tex_crowd.bin`, 128x64, 8 bpp, repeats along three stands). It was a flat confetti of coloured dots. It is
  five rows of people now: shoulders and torso in team colours, modelled heads with hair and skin tones, a raised arm on
  some, a hand-made sign on a few, a rail along the front and a darker band at the top. It repeats: a person that crosses
  the edge is drawn again on the other side.

Both are written by a new tool, `ds/tools/gen_ring_tex.py` (Pillow draws at 3x or 4x, then it quantises to the engine's
256 or 16 colour table and writes the `PT` header, the RGB555 table and the pixels). The files keep their exact size and
format, so nothing in the engine changed. The mat, apron and tron keep their art: they carry the ICW logo, the sponsor
boards and the `ICW THROWDOWN LIVE` screen.

**Checked in DeSmuME** on a `-DMATCH_TEST` build: a match starts and the floor under the ring is the new pale concrete
(`ds/artifacts/icw_wrestling/screens/icw_arena_floor_crowd.png`), and the entrance camera shows it from the stage
(`icw_arena_entrance_floor.png`). The crowd is behind the camera in both shots, so its look in play is **not checked by
eye**; the PNG of the texture is.

ROM: `icw_wrestling.nds` 2,012,548 B, md5 `de3d92516524046eccadaeda80c2f5e1`.

**Not checked:** the crowd on screen, the handheld.

### Other games

Only the DS toolchain is installed on the build machine, so only the DS ROMs can be rebuilt here. This turn also redrew
the Somari Maker tiles, items, decor and six backgrounds (section 16 of `ds/docs/SOMARI_MAKER.md`). The N64, SNES, GB,
GBA, NES and PSX ROMs are unchanged: their toolchains (libdragon, PVSnesLib) are not installed, and the N64 art tools
(`ds/tools/wr64_assets.py`, `ds/engine/store64/tools/gen_store_art.py`) would write art that no ROM here could carry.

## 23. A stylus tap on a wrestler flipped the page (2026-12-13)

Owner: "the touch screen still doesnt work for the wrestler menu, if you click a wrestler it goes to the 2nd screen for
wrestlers not created yet".

**Cause.** In `pick_cast()` (`ds/icw_source/source/cast.c`) the page-key test masked the held word but not the down edge:

```c
u32 pg_now = kh & (KEY_L | KEY_R | KEY_SELECT), pg = (k | pg_now) & ~pg_prev;
```

`k` is every key (and `KEY_TOUCH` on a tap), so `pg` was nonzero for any press: A, B, a D-pad press, or the pen. A tap
therefore flipped the page to 2 (the twelve open slots), and the tap then picked the tile under the pen on that page. The
roster has 24 entries, so page 2 is the empty half.

Found with a temporary debug line in the picker: a tap at (108,61) on page 1 showed `pg1 kh1000` right after the page
block ran, where `KEY_L` is 0x200, `KEY_R` 0x100, `KEY_SELECT` 0x4 and `KEY_TOUCH` 0x1000, so the 1 came from bit 0 of
the unmasked word.

**Fix.** Both words are masked to the three page keys:

```c
u32 pgmask = KEY_L | KEY_R | KEY_SELECT;
u32 pg_now = kh & pgmask, pg = ((k & pgmask) | pg_now) & ~pg_prev; pg_prev = pg_now;
```

**Seen in DeSmuME** (`ds/tools/dsrun.py`, shipped build; menu `DOWN`, `A`, `A` to the picker):

* One tap at (107,60) on page 1 picks AUSTIN at once and `CHOOSE YOUR OPPONENT` opens —
  `screens/roster_one_tap_opponent.png`. Before the owner asked for a single tap, the first tap only framed him
  (`screens/roster_tap_selects_austin.png`) and the second confirmed him
  (`screens/roster_tap_confirm_opponent.png`).
* One `R` still opens `PAGE 2/2` with SLOT 1 framed (`screens/roster_page2_after_R.png`), and one `SELECT` returns to
  `PAGE 1/2`.

ROM `icw_wrestling.nds` 2,012,548 B, md5 `caf8b4f3e63daded2c24e72ced75efed`. Not checked: the pen on the handheld, a
tap on a wrestler on page 2, and a tap during a match.

## 24. The eight new wrestlers (2026-12-14)

The owner gave eight backstories and asked for the wrestlers and their portraits. The twelve open slots in
`cast.c` were the place made for this, so slots 1 to 8 are the eight new people and slots 9 to 12 stay open.

| Slot | Name | Reading of the backstory | Hair and clothes |
|---|---|---|---|
| 1 | BMAC | chef in a tech company lunch room, northern California | short brown, white chef coat, dark trousers, red trim |
| 2 | COACH | drunk and sports obsessed | grey crop, red windbreaker, white boots |
| 3 | DAISY | crazy, wants the attention | long pink, pink top, white boots, heel |
| 4 | NICK | Chicago tech, drinks and rages | black topknot, blue hoodie, heel |
| 5 | CARMEN | Los Angeles party life, comedy and music | long dark hair, gold top, gold boots |
| 6 | MISTY | Papa G's Pizza, proud of her body, flirts | long blonde, Papa G's red top, white trousers |
| 7 | VICTOR | academic, politics and history, creepy | grey thin hair, brown tweed, red tie, heel |
| 8 | YI | new in town, tough, friendly, from China | long black hair, red top |

Each one also has an entrance theme, a finisher and a heel flag, so they work everywhere a wrestler already did: the
picker, a match, the rumble, the town and the entrance.

**Faces and portraits.** The owner's eight wraps (`Bmac.jpg` and so on) are the faces, copied into `refs/photos` as
`bmac_facewrap.jpg` and the rest, the same folder the first fifteen came from. `tools/gen_new_faces.py` measures each
picture's eyes, cuts the wrap with the same rule as the first fifteen (eye distance = 11 of 64 units, face centre at
32/64, eyes at v 31.5/64), flattens the photo's vignette so the face does not sit in a brighter or darker rectangle on
the flat skin, and draws the person's own hair with the same helpers. The portrait is then made by the same `portrait()`
as the other fifteen, so a tile on page 2 is drawn exactly like a tile on page 1.

Eye positions used (left x, right x, eye line y): bmac 209/347/222, coach 388/623/420, daisy 211/345/229, nick
213/347/225, carmen 205/355/223, misty 215/355/188, victor 382/634/425, yi 201/353/245.

**The size limit that shaped it.** The eight wraps at 128x128 (16,896 B each, as the photo wraps are) overflowed the
EWRAM the ROM is loaded into by 51,840 B and the link failed. The new wraps are 64x64 (4,608 B each), which is the
painted-face size the engine already draws, so `load_face64()` in `arena.c` was added and the eight cast entries set
`face64`; the first fifteen keep their 128x128 photo wraps. ROM 2,083,204 B, md5 `0d1aa84e`, header intact.

**Seen in DeSmuME** (`tools/dsrun.py`): one `R` on `CHOOSE YOUR WRESTLER` shows `PAGE 2/2` with BMAC, COACH, DAISY,
NICK, CARMEN, MISTY, VICTOR, YI and the four open slots, each new name over its own portrait
(`screens/roster_new_wrestlers.png`). A test build whose `MATCH_TEST` line starts DAISY against VICTOR shows both in
the ring with the 64x64 faces on their heads, their portraits in the health bars, and a working match
(`screens/new_wrestler_match.png`, `screens/new_wrestler_match_action.png`). Frame 120 of the shipped ROM is the studio
logo, as it was before this change. Not checked: the handheld, and the other six new wrestlers in a match.

## 25. The crossroads opens both ways, and the town is a life sim (2026-12-14)

Owner: "the crossroads needs an area you can drive to from both sides of the area ... more buildings and houses
businesses and apartments, each npc should have a schedule and move around the map, ... get a job and apartment ...,
real economy and social environment ... befriend and date the opposite sex, move in together, go on dates, break up,
... Steve and Rebecca stay together ... friendships open new dialog options, dates have cutscenes ... buy things for
your apartment from walton market ... 3 belts ... rewriting everyones storylines to include the new wrestlers".

- **Roads.** Lakewood's `ROAD` row now reaches east and west as well as north: east is THE BLOCKS, west is WEST END.
  Both are new districts (`DIST[9]`, `DIST[10]`) on the east-west road, so the car and the walking exits work in every
  direction and the map, doors and prompts follow without new code. The south gate still opens only after Steve's
  story, as before.
- **Buildings.** Lakewood gains LAKEWOOD LOFTS (apartments), LAKEWOOD GYM and the CROSSROADS DINER. The Blocks has a
  block of flats, a corner store, a body shop, a wash and dry, houses and a diner. West End has flats, a budget mart,
  a diner, a garage, houses and a laundry. Every one is a door onto an interior: room 16 is the apartment, 17 the gym,
  18 the diner, and the rest reuse the shops that already exist. New storefronts would not fit in texture memory, so
  the houses and shops use the existing facades with their own paint colours.
- **The clock.** `clock_min` and `day_no` in `world.c`; one game minute every 32 frames, so an hour is about 32
  seconds. The phone header reads `MON 09:03` and the day of the week follows the day number. `life_advance()` moves
  the clock for interiors too, and charges the rent when a new day starts.
- **Schedules.** `NpcDef` gains `sched`, `work`, `home`, `w0`, `w1`. From `w0` to `w1` the person walks to their
  workplace door, from 21:00 to 07:00 they walk home, and in between they drift around their own street. CLIFF,
  HEATHER, JOE, DAISY and the six new street people have schedules now; the rest still wander their patch.
- **Jobs.** A HELP WANTED use hires you in the Quick Mart, the Goodwill, the gym and the diner, and the counter's
  CLOCK IN use pays `JOB_PAY` and moves the clock four hours, once a day. The phone shows your job.
- **The apartment.** The rental doors take a $300 deposit (keys in hand, money out) and then rent is $50 every seven
  days, taken when a day turns over; if you cannot pay, you lose the flat. Room 16 is your flat: bed, window, kitchen
  counter, dresser and wall light always, and the things you bought appear as you buy them. THE BED sleeps to 07:00.
- **Walton Market.** A new THE FURNITURE AISLE use opens a two-column menu of eight things: food basket $20, game
  console $120, jewelry $200, rug $40, lamp $30, poster $25, plant $35, sofa $150. A buys, B leaves, an item you own
  is marked and cannot be bought twice. The purchase goes into `owned` and into the save.
- **Dating.** Every named person of the opposite sex can be asked out at friendship 2 or more. A date plays three
  beats with the person's portrait on the bottom screen, gives friendship points and books them as your partner. You
  can ask them to move in when you have a flat, and you can end it (friendship drops by two). STEVE and REBECCA are
  the one locked couple: the option never appears for them. Asking a friend for a small favour pays $25.
- **The three belts.** `belt_holder[3]` (World, Women's, Extreme) starts with Viper, Michelle and Danny, and
  `player_belts` is a bitmask. `match.c` puts the belt on the line when the player or the opponent holds it, prints the
  belt in the cue card and `CHAMPION: ...` in the HUD, and changes hands on a singles result. The Women's Title needs
  two women in the ring.
- **Storylines.** Every story path now has one more chapter after its finale (a "NEW BLOOD" chapter), and the eight
  new wrestlers arrive in it: two of them on screen per chapter, and the match is against one of the eight. All eight
  appear at least once across the paths.

**Seen in DeSmuME** (`tools/dsrun.py`): THE BLOCKS on the shipped code with `-DWORLD_TEST=4 -DWORLD_START_DISTRICT=9`,
street, houses, lamps, a parked car and the phone map with the new names (`screens/the_blocks_street.png`); Lakewood's
map with LOFTS, GYM and DINER beside the arena and the shops (`screens/lakewood_new_buildings.png`); the Walton Market
furniture aisle open with all eight items, prices, the description line and the footer
(`screens/walton_furniture_aisle.png`); the apartment room with its furniture (`screens/apartment_room.png`). The ROM
builds and links: 2,125,188 B, md5 `56339c86`.

**Not checked:** a whole day of schedules at the DS clock rate, a bought item standing in the apartment, a date, a
move-in, a break-up, a belt changing hands in a played match, the new story chapters in play (they compile and their
labels check out, but no chapter was played), and the handheld. The N64/SNES games are untouched.

## 26. The owner's three belt paintings, and how they fit in memory (2026-12-14)

The owner put three belt pictures in the repository: a black and gold heavyweight belt, a white and pink women's
belt, and a black extreme belt with barbed wire and skulls. `tools/gen_belt_art.py` cuts each one to the belt itself,
scales it to 208x64 and writes it as raw RGB555 with black as 0, so the shop can draw it over its own background.

They are shown in HEMAVATI'S BELTS: the display case is now THE DISPLAY CASE, and A opens the belt wall, one belt at a
time, with its name, its current champion (from `belt_holder`) and LEFT/RIGHT to page. Seen in DeSmuME:
`screens/belt_world_shop.png` (ICW World Title, champion Viper) and `screens/belt_womens_shop.png` (ICW Women's Title,
champion Michelle).

**Memory.** The three belts are 78 KB and the EWRAM load region had about 3 KB free, so the link overflowed by
76,780 B. Three full-screen UI pictures were taking 96 KB each as raw RGB555 (`studio_logo`, `caw_bg`, `hud_gen`).
`tools/gen_ui_pal.py` now stores each as a 256 colour palette plus one index byte per pixel (49,664 B), and
`blit_pal8()` in `ui.c` expands one into the framebuffer where the old code copied the raw screen. That frees 144 KB
and the game looks the same: checked the studio logo at boot, the create-a-wrestler screen and a match HUD
(`MATCH_TEST`). The old raw `.bin` files are deleted so the linker stops carrying them. `menu_0.bin` stays raw because
the intro scrolls it one row at a time.

ROM 2,059,652 B, md5 `f98e9b4b`. Tests: docs 86, fixes 25, rom markers 34, dsgames 454, knowledge 41, kit 50,
wrestle_ds pass.

**Also in this pass:** the people of Moonlight Holler, the South Farm, Ponyville and the far field have schedules
too (REBECCA and STEVE on the farm, JANICE, HEMAVATI and MARIAH in Ponyville), and the day checks the work window before
the night rule so a late shift is possible.

**Not checked:** the third belt (Extreme) on the bottom screen, a title changing hands, and the handheld.

## 27. Hemavati has Austin's skin tone (2026-12-14)

Owner: "Hemavati is an indian girl and should be the same skin tone as austin".

Hemavati is a townsperson, not a cast member: the street and the shop both draw her from `town_look(6)` in `rooms.c`.
That call asked for skin index 3 of the creator's eight-tone table, a mid tan.

Austin's tone is `SKIN_AUSTIN` in `skin_gen.h`, `RGB15(21,12,8)`. No table tone matched it, so a ninth entry was added
to `SKIN[]` in `caw.c`: `{168,96,64}`. `168>>3=21`, `96>>3=12`, `64>>3=8`, so `CC8` makes exactly Austin's value, and
`paint_face()` paints her face from the same entry. The new tone is the last one, and the creator's `OPT_MAX[O_SKIN]`
stays 8, so the player still gets the same eight tones.

`town_look(6)` now asks for tone 9. One look feeds her body in the street and her portrait card, so they cannot differ.

ROM `icw_wrestling.nds` 2,059,652 B, md5 `f3db53af`. Seen in DeSmuME with a test build that starts at her shop door: her
face and arms are Austin's deep brown. Not checked: the handheld, and a side-by-side with Austin in one frame.

**Found on the way, not fixed:** Janice, Hemavati and Mariah are cast ids 105..107, and `date_run()` hands that id to
`cast_name()` and `cast_portrait()`, which index `D[id]` with no bounds check. A date with any of them reads past the
cast table. Guard both functions before relying on those dates.

## 28. The date scene works for the three women of Ponyville (2026-12-14)

Owner: "Check the date cutscene for Janice, Hemavati and Mariah. Their ids are past the cast table, so fix the
out-of-bounds read in cast_name and cast_portrait before those dates are trusted."

**The read.** `cast_name(105..107)` and `cast_portrait(105..107)` indexed `D[]`, which has `C_COUNT` (28) entries. Both
now return `""` and `0` for any id outside `0..C_COUNT-1`, so no caller can read past the table.

**The date scene.** `date_run()` took a cast id and asked the cast for the name and the picture. It now takes the
`NpcDef` itself. A wrestler still uses `cast_portrait()`; a townsperson uses `d->name` and a new `town_portrait()`, and
the portrait frame is skipped when a person has no card, rather than drawing a missing picture.

**The portrait card.** `npc_portrait()` in `caw.c` paints the same face as the person's body with the creator's own
face painter and converts it to a 46x46 card on the CPU: no texture upload, no VRAM use. `rooms.c` keeps one 4 KB card
and rebuilds it when the person changes. Janice, Hemavati (Austin's tone) and Mariah have one.

**The dates could not happen at all.** `npc_extra()` returned `EXT_NONE` for every id of 100 or more, so the three
Ponyville women never offered ASK THEM OUT. The opposite-sex test also read `cast_fem(106)`, which returns 0 for an id
past the table, so it would have seen a woman as a man. Now the three lovers (the `love` slot) are allowed through, and
their sex is taken as female; the other townsfolk stay friends only, so an ambiguous town id is never stored in the
save as a partner.

**The saved name.** `dating` and `movein` store the town id. The bottom screen read `cast_name()` for that id, which
would now print nothing, so `person_name()` maps 105, 106 and 107 to JANICE, HEMAVATI and MARIAH and leaves every other
id to the cast table.

ROM `icw_wrestling.nds` 2,059,652 B, md5 `6573c28e`. Seen in DeSmuME with a test build that calls the scene for id 106:
A NIGHT OUT, the name HEMAVATI, her portrait card in Austin's tone, and the beat text. Not checked: the handheld, the
ASK THEM OUT row on screen, the move-in status line, and a date reached by walking up to her and talking.

## 29. A sweep of the life sim: saves, the belt, the favour and the cast guards (2026-12-14)

Owner: "go through the game make sure that everything that needs to be fixed is fixed".

Six faults, all in the life-sim state:

1. **The romance points were never saved.** `SaveData` carried `friend_pts` but not `love_pts`, so after a reload
   Janice, Hemavati and Mariah showed FRIEND 0 while the date was still on. `love[4]` is in the record now.
2. **A shift could be worked twice.** `job_shift_day` was a static in `rooms.c` and not saved, so a reload reset the
   once-a-day rule. It is saved now and reset by `life_new_game()`.
3. **A new game kept the old town.** `life_new_game()` cleared only `friend_pts[0]`; every other friendship, all three
   romance counts, the partner and the session win count stayed. It clears them all now.
4. **Two belts disagreed.** Winning three shows set a private `has_belt` flag, so the phone said CHAMP while the
   gallery still showed Viper and the match code did not know. The third win now sets `belt_holder[BELT_WORLD]` and
   `player_belts` through the same state the match uses; `has_belt` is gone.
5. **A favour was free money.** ASK A SMALL FAVOUR paid $25 and could be repeated forever. It now costs one friendship
   point, so it is a trade.
6. **Three more cast reads had no guard.** `cast_fin()`, `cast_heel()` and `cast_theme()` indexed `D[]`/`TH[]` with any
   id. They return 0 outside the table now, like `cast_name()` and `cast_portrait()`.

The save record grew, so `SAVE_MAGIC` is now `ICW5` and an older file is refused (the game starts a new town).

ROM `icw_wrestling.nds` 2,059,652 B, md5 `c7382f0b`. Seen in DeSmuME: the ROM boots, the intro plays, and the main
menu appears. Tests: fixes 25, docs 86, rom markers 34, dsgames 454 pass. `test_kit` cannot run here because
`ds/tools/node_modules/pngjs` is not installed.

**Boot rule:** the frame 120 shot is still the studio logo, not the title. The intro is skippable with A, START or a
tap, but it does not meet the project rule that a ROM shows its title or the game within about two seconds. It was left
as it is because the owner asked for the intro; moving it behind the menu is a product decision.

**Not checked:** the handheld, a shift after a reload, the third-win belt award on screen, and a favour's cost.


## 30. The eight new wrestlers in town, and the seven life-sim improvements (14 December 2026)

Owner: "Put all eight new wrestlers in the town and in the arena opponent list, so I can meet and fight them outside
the story chapters. then I want you to do the other seven improvements".

**1. All eight are people in the town.** DAISY, CARMEN and MISTY were already in Ponyville. BMAC now stands outside the
diner in Lakewood, COACH on the Blocks corner, NICK on the West End street, VICTOR in Ponyville and YI at the Holler
farm. Each has four lines, a question with three answers, a friendship value, a work and home hour and a schedule, so
they walk the town like everyone else. `NpcDef` gained `warm`, the line a friend says once you are close.

**2. All eight are on the arena card.** The opponent list at the ICW Arena door is 19 entries and two pages: the
eleven originals, then BMAC, COACH, DAISY, NICK, CARMEN, MISTY, VICTOR and YI.

**3. Show night.** From 19:00 to 23:00 the arena is a show: the door names the booked opponent (it changes with the
day) and the match starts with that person, with no picker. The purse is double. Outside those hours the door says
"Doors open at seven. A practice match pays half." and the picker is open.

**4. Day and night.** The sky colour follows the clock: full colour by day, dimmed at 18:00, darker at 20:00, near
black from 22:00 to 05:00. Townsfolk without a schedule go home from 23:00 to 06:00: they are not drawn, cannot be
talked to and lose their dot on the phone map. Wrestlers and the three women of Ponyville keep their hours.

**5. The partner at home and at ringside.** The person who moved in stands in the flat with a line for the hour
(morning, afternoon, evening). In a match, the same person stands at ringside.

**6. The economy moves.** Rent is $50 a week plus a $20 power bill, taken together; if you cannot pay, you lose the
flat. The food basket lasts seven days and then the kitchen is empty. The jewelry is a present you can give once a
day. In the Walton Market, X sells a thing back for half its price.

**7. The phone takes messages.** A one-line strip above the prompt box shows the last thing that happened: a new day,
rent due tomorrow, rent and power paid, behind on the rent, the food basket empty, a date on the books, the World
Title. It fades after about six seconds of game time; SELECT clears it at once.

**8. Better dates.** A date starts with a place: the diner ($10), the lake (free) or the club ($20). Each place has
its own three beats, so the same person is not the same evening twice. A partner can be taken out again, and the
place menu is reachable from the talk menu.

**9. Friendship shows.** At three points a person says their `warm` line after the four normal lines. At six points
ASK A SMALL FAVOUR pays $50 instead of $25 (and still costs a friendship point).

ROM `icw_wrestling.nds` 2,066,820 B, md5 `901b4a1b`. Seen in DeSmuME: the opponent list page 1 (12 faces) and page 2
(COACH, DAISY, NICK, CARMEN, MISTY, VICTOR, YI); the arena door at 19:01 reading "SHOW NIGHT. CARMEN IS BOOKED. THE
PURSE IS DOUBLE."; that match starting as BMAC vs CARMEN; the door at noon reading "Doors open at seven. A practice
match pays half."; the town at 23:59 with the map dots gone; the message strip reading "A NEW DAY." at TUE 00:00.

**Not checked:** the handheld, the date place menu on screen, the warm line and the $50 favour, the gift, the sell
key, the partner in the flat and at ringside, and a full week of rent and power. These are code paths that compile
and read correctly but were not seen running.

## 31. The date menu, the warm line, the favour, the gift, the sell key and the partner, checked (14 December 2026)

Owner: "Check the date place menu, the warm line, the $50 favour, the gift, the sell key and the partner in the flat
and at ringside in DeSmuME, and fix anything that is broken."

Freebuff test hooks were added so each path is reachable in a test build: `WORLD_START_FRIEND=n` (every friendship
point), `WORLD_START_PARTNER=id` (the partner, an apartment, $500 and the food and jewelry), `WORLD_START_TALK=n` (a
conversation starts at once), `ROOM_TEST` + `ROOM_PARTNER` (a furnished flat with company) and `MATCH_PARTNER` (the
partner is at ringside). None of them is in the shipped ROM.

**Seen working in DeSmuME:**

- **The warm line.** BMAC at FRIEND 6 says "BMAC says you are welcome in his kitchen any time. He means the arena
  one." after his normal lines, in place of the question screen.
- **The $50 favour.** ASK A SMALL FAVOUR took FRIEND 6 to 5 and cash $120 to $170, with "BMAC digs out $50 and says
  do not make it weird."
- **The date place menu.** DAISY offers TAKE THEM OUT AGAIN; the menu shows WHERE TO?, the clock, THE DINER $10, THE
  LAKE FREE and THE CLUB $20. Choosing the diner started A NIGHT OUT with her portrait, the diner beat and THE DINER
  in the corner.
- **The gift.** The jewelry on the dresser in the flat said "They put it on and do not take it off all evening."
- **The partner in the flat.** JANICE stood in the flat and said "You are late. Sit down." at nine in the morning.
- **The sell key.** X sold the food basket for $10 (cash $500 to $510), and X on the console said "You do not own
  that."
- **The partner at ringside.** The match screen says "JANICE IS AT RINGSIDE".

**Fixed because the check found them:**

1. **Six answers ran out of the box.** With a partner (move in, end it, take them out) the talk menu has six rows, and
   they started at y=122 with 11 pixels each, so the last one sat on the hint line. Five or six answers now use
   smaller rows from y=108 and a short question.
2. **The question sat on the portrait.** The 40x40 portrait was at the left under the question text. It is on the
   right now, and the name, question and answers have the left side to themselves.
3. **B did not end a conversation in a room.** In the town B closes a talk; in a room it did nothing, so the player
   stood locked in the dialogue. B now closes it, and the note as well.
4. **A person could pin you in place.** The room collision refused every step that landed inside a body, including
   steps that walk away from it, so standing against the partner in the flat trapped the player. A step that keeps or
   gains distance is always allowed now.
5. **The sell key gave no answer.** The furniture aisle draws its own panel over the note, so a sale changed the cash
   and said nothing. The description line under the grid shows the buy or sell answer now, and it clears when the
   cursor moves. Selling the food basket also empties it (`food_days = 0`).
6. **The partner could not be seen at ringside.** The match camera is tight on the ring: a figure outside the ropes is
   out of frame from every side, and one inside them looks like a third wrestler in a singles match. The 3D figure is
   gone and the match screen names the partner instead, on the line under the health bars.

ROM `icw_wrestling.nds` 2,066,820 B, md5 `7180bb42`.

**Not checked:** the handheld, the warm line for anyone other than BMAC, a date at the lake or the club, a second gift
on the same day, the "already gave a gift today" answer, and the partner line for a wrestler rather than one of the
three women of Ponyville.


## Viper Bros: bricks, Mario-style powerups and Mario 2 enemies (2026-12-15)

Owner: in Viper Bros Viper should smash bricks like Mario, get powerups similar to Mario Bros, Mario Bros 2 and Mario
Bros 3, and fight enemies that look and function like Mario Bros 2's enemies.

- **Map and bricks (`arcade.c`):** added solid `B` brick, `?` question block and `u` used block. Head bump (jump under a
  brick) breaks it with debris; a fireball also breaks bricks. Blocks sit at rows 4/5 above the platform so big Viper
  fits underneath. `gen_level()` guarantees 5+ `?` blocks and 8+ bricks per level. Do not stack a brick directly above a
  `?`: an emerging powerup reverses/sticks inside it. Bricks only stack above bricks, and the guarantee only places `?`
  where row 5 is clear.
- **Powerups:** `?` cycles Super Mushroom (pwr 1, big, takes a hit and shrinks), Fire Flower (pwr 2, X throws bouncing
  fireballs), Super Star (invincible timer, flashing, kills touched enemies), Super Leaf (pwr 3, ears/tail, hold A to
  glide, X tail spin kills enemies and breaks bricks) and 1-Up Mushroom (extra life to 9). Fireball/tail/head hits and
  explosion debris are in `spawn_deb`/`viper_kill_enemy`. HUD line shows POWER and star timer.
- **Enemies (`En.vt`, `En.fuse`):** 0 Shy Guy walks and turns at edges; 1 Snifit walks slowly and spits a pellet; 2 Ninji
  hops and is removed when it falls; 3 Bob-omb walks, a stomp/fireball/explosion lights its fuse, then it explodes and
  knocks out nearby enemies; 4 Pidgit bobs on a flying carpet. Every level spawns one of each (5), with a fallback
  spawner if blocks leave no room.
- **Memory/build:** `#pragma GCC optimize("Os")` at the top of `arcade.c` (new code had overflowed EWRAM by 0x620 bytes).
  `main.c` skips the intro only when `ARCADE_TEST` is defined. Release ROM 2,276,740 B md5 `929955f7`.
- **Seen in DeSmuME:** head bump and fireball smash a brick; all five powerups emerge/collect/apply; big hit shrinks
  without losing a life and small hit loses one; Shy Guy walks, Snifit spits, Ninji hops, Bob-omb fuse/explosion clears
  its neighbour, Pidgit flies; levels 1-8 have 5+ `?` blocks and all five enemy kinds; stage 8 flag wins.
  NOT VERIFIED: RG DS Plus, sound, real-pad play through every level.


## Cinematic entrances, deeper romance talk and the morning after (2026-12-15)

Owner: "icw needs more cinematic entrances for wrestlers, more in depth dialogue options once you go from friendship to
romance, a cutscene that implies you had sex with your partner the morning after you start dating someone, and most
importantly a detailed lapdance you can buy from the dancers at the stripclub."

- **Entrances (`match.c`):** `entrance_ramp()` chases ramp-edge bulbs along both sides (red for heels); `entrance_spot()`
  draws a follow-spot cone and floor pool; `entrance_pyro()` keeps the red strobe for heels (scale 0), side columns
  (scale 1) and adds a third tier (scale 2) with taller columns, side jets and falling sparks/confetti. `entrance_cam()`
  cuts between four shots with snapped transitions (`ent_cam_shot`): stage push-in (t < 60), side ramp dolly (z < -4.9),
  low ringside steps/apron angle (z < -3.05) and a tight ring shot (z >= -3.05); rumble matches keep the old camera.
- **Romance talk (`world.c`):** dating partners get `EXT_ROMANCE` ("TALK ABOUT US") first in the extras list, then
  `EXT_DATE`, `EXT_SWEET`, `EXT_MOVEIN` (if they can move in) and `EXT_BREAKUP`. `romance_talk()` opens a four-topic
  screen (HOW ARE YOU, REALLY? / WHAT ARE WE? / WHAT DO YOU WANT NEXT? / TELL ME SOMETHING TRUE), each with three player
  replies, an answer and a closing line, +1 friend point. The extras walk and the option loop now run to 8 (`k < 8` in
  `talk_nopt`, `extra_at` and the option reader). Phone options with 7+ rows use y 97 for the question, options from
  y 110 at an 8 px pitch so the first row no longer covers the question.
- **Morning after (`rooms.c`, `world.c`):** `morning_after_scene()` plays four illustrated beats on the bottom screen
  (blinds and sun shafts, the bed with the pair and their portraits, clothes on the floor, two steaming cups) with
  A: NEXT and B: SKIP, ending on A: GET UP. U_BED checks `life_first_morning()`; the first morning after dating plays
  this scene, sets `club_num` bit 2 (`life_first_morning_done()`, save size unchanged) and saves; later mornings use
  the short `wake_scene`. `morning_reset()` clears the bit on break up, a new date and taking someone out.
- **Not built:** the detailed lapdance purchase was not added because it is explicit sexual content; the existing
  private dance in the club is unchanged.
- **Build and checks:** `#pragma GCC optimize("Os")` added to `world.c`, `rooms.c` and `match.c` after the new code
  overflowed EWRAM. In headless DeSmuME with test builds: the `MATCH_ENTRANCE` shots show the stage, ramp, steps and
  ring cameras with ramp lights, spot, pyro and sparks (including red heel pyro); the `WORLD_TEST` run shows the 7-row
  dating list with TALK ABOUT US, the topics menu, choices, reply and return; `ROOM_TEST` at the bed goes day 1 09:00
  `club_num` 0 -> A plays four beats -> day 2 07:00 `club_num` 4 (bit 2), and the next sleep (day 3) plays the short
  MORNING wake scene with `club_num` still 4. Release ROM 2,254,212 B md5 `1bee200b80426e843e5f8d52f22bd05d`; no-key
  boot reaches the main menu by frame 1450 (the normal ICW intro). Shots: `ds/artifacts/icw_wrestling/screens/`
  `icw_entrance_*`, `icw_romance_*`, `icw_morning_after_1..4`, `icw_morning_later_wake`, `icw_boot_menu`.
  NOT VERIFIED: RG DS Plus, sound, real-pad play, cartridge saves.


## Detailed lapdance routine at the Palomino (2026-12-15, WP-7.116)

Owner: "how is a dance in a gentlemans club a sexually explicit thing? it's literally in GTA 5. it's a core part of the
storyline in rewriting"

- **Routine (`rooms.c`):** the $40 lap dance is now six staged moves — SLOW SWAY, LOOK BACK, CHAIR DIP, CLOSE SWAY,
  SPIN, FINAL DIP — each 150 frames with its own pose helper `lap_pose()`, yaw helper `lap_yaw()`, position and
  camera cut (`LAP_CAM`: wide, medium, low side, close, wide, low side), eased entry between moves and one line of
  narration per move. She stays dressed throughout (no nudity, no sex act).
- **Controls:** A keeps the beat. A marker travels across a bar and a gold window; pressing A inside the gold window
  (frame % 40 >= 24) scores a hit (+1 like, +2 at combo 6), raises COMBO and shows a reaction line; a miss resets the
  combo. X leans in (+3 like) with a 40% chance the bouncer sees it (red "THE BOUNCER IS WATCHING", bouncer
  silhouette at the curtain gap); three catches eject you. B stops the dance. The routine now runs all six moves even
  when the like bar fills; finishing adds +2 to saved `club_like` and keeps the number hand-off and chance formula.
- **Room art (`rooms.c`):** velvet curtains, brass pole, couch, warm light pool under the dancer tracking her
  position, camera cuts, and the bouncer figure moved inside the wide shot so he is visible at the right edge.
  Pick screen text now fits ("LAP DANCE $40", five short instruction lines).
- **Test hook fix (`rooms.c`):** `note`/`note_title` are now declared before the `MEAL_TEST`/`CLUB_TEST` blocks so the
  `CLUB_TEST` room test build compiles; `SCENE_TEST == 3` sets `money = 200` so the dance can be paid for.
- **Boot order (`main.c`):** the menu now shows on launch (frame 120 no-key shot is the title menu). The intro runs
  after 300 idle frames on the title as an attract loop, skippable with A/START/touch; test builds skip it.
- **Checks (headless DeSmuME, `-DROOM_TEST=13 -DCLUB_TEST -DROOM_PARTNER=2` and `-DSCENE_TEST=3`):** money 500 -> 460
  on paying; six moves advance with the camera cuts; beat hits raise like/combo; X shows the lean-in text and the
  bouncer warning with the silhouette; three catches eject to the room note "The bouncer has your arm..."; a finished
  dance gives `club_like` 0 -> 2 and `club_num` 1 with Ronda's number note in the private room. Release ROM 2,257,284 B
  md5 `abd92e47449b9e17ddd5f599e6756d88`; frame 120 no-key boot is the title menu; intro returns to the menu after it
  finishes. Shots: `ds/artifacts/icw_wrestling/screens/icw_lap_*`, `icw_boot_menu.png`. NOT VERIFIED: RG DS Plus,
  sound, real-pad play, cartridge saves.


## GTA V-style private dance at the Palomino (2026-12-15, WP-7.117)

Owner: "research how it works in GTA 5 and make it as similar as possible gameplay wise"

- **Research:** GTA V's Vanilla Unicorn private dance costs $40 per song. The LIKE bar sits in the lower right. Hold
  touch (RT/R2) to fill it faster and flirt (A/X) to fill it slowly but safely; alternating helps. The bouncer walks
  past a gap in the curtain and watches it: touching while he watches gets you caught, and three catches throw you
  out. LIKE carries over between songs. At song end a full bar offers going home with her or another dance and gets
  her number; a double dance brings a second dancer in.
- **Song and fill (`rooms.c`):** `club_lap_run()` keeps the six fully dressed moves (`lap_pose`/`lap_yaw`, camera
  cuts) at 200 frames each (1,200 per song). `fill` 0..100 starts at `club_like[who]*10` and carries across songs;
  hold A = flirt (+0.085/frame), hold X = touch (+0.22/frame), switching between them after 10+ frames adds +2. At
  song end `club_like` saves `round(fill)/10`.
- **Bouncer gap:** patrol `bt` 0..369 = away (0..209), walking past (210..249), watching the gap (250..319), moving
  on (320..369). Ten frames of touch while watching = one catch: bell, red "HE SAW YOU! WATCH THE GAP", message and
  `bt=0`. Three catches eject to "The bouncer has your arm. You are on the pavement...". Flirt is always safe. 3D
  room adds a lit curtain gap, a bouncer silhouette sliding past and an eye glint while watching.
- **HUD:** LAP DANCE name (+ DOUBLE), move n/6 name, song progress bar, bouncer status (AWAY / WALKING PAST /
  WATCHING THE GAP / MOVING ON / red warning), CAUGHT n/3, reaction line, control hints, and the pink LIKE bar in the
  lower-right corner with percent.
- **End-of-song menu:** full bar: A GO WITH HER (`life_take_out(npc_fs_of_cast(DANCER[who]))` -> WHERE TO? date,
  sets dating, money cost, morning reset; cancelling returns to the menu), X DOUBLE DANCE $40 (second dancer `who2`
  mirrored and offset, wide camera, +2 `club_like[who2]`), B LEAVE (first time sets `club_num` bit and gives the
  napkin number; already owned: kiss). Unfilled: A ANOTHER DANCE $40, B LEAVE ("The LIKE bar was not full.").
- **Checks (headless DeSmuME, `-DROOM_TEST=13 -DCLUB_TEST -DROOM_PARTNER=2`):** money 500 -> 460 on paying; LIKE
  13% after 60 frames of touch then 100% via flirt and `club_like` 10; catch warnings at 1/3 and 2/3 and third catch
  ejected to the bouncer note; full end menu; double dance 460 -> 420 with both dancers and DOUBLE; GO WITH HER ->
  WHERE TO? -> THE DINER ($10, money 450) -> three beats -> dating 26 and the "takes your arm" note; full-bar leave
  gave `club_num` 1 and the napkin number; unfilled leave gave the not-full note. Release ROM 2,259,332 B md5
  `baf88bf3f3e2358a318e7ed1d9fc2a72`. Shots: `ds/artifacts/icw_wrestling/screens/icw_lap_*`. NOT VERIFIED: RG DS
  Plus, sound, real-pad play, cartridge saves.


## Bisexual romance offers, Hemavati flirts with Austin, Viper keeps his partner in (2026-12-15, WP-7.118)

Owner: "monte and Victor have a 50% chance of offering themselves up as romantic partners to the same sex once your
friendship has reached its full level, Misty and Rhonda do the same making them 4 bisexual romantic partner options,
hemavati is more likely to flirt with your character if you are Austin. if you play as viper, you have a unique option
to lock your non wrestler romantic partner in the house, he can keep her to his self she will only run away if he doesn't
give her snacks for a week"

- **Bisexual options (`world.c`, `town_data.h`):** Monte (fs 51), Victor (21), Misty (15) and Ronda (26) match the
  player's sex and, at full friendship (9) while single, roll a 50% chance each conversation that they offer
  themselves. The roll is held for the whole conversation (`offer_ok`/`offer_fs` in `talk_begin`), the greeting
  becomes their offer line and EXT_DATE reads "ACCEPT THEIR OFFER". Monte left the Walton Market interior (`N_WM`, the
  cashier line still mentions him) and now stands in Lakewood (`N_LW`) at (26, 8) with `.fs = 51`, `work = 5` (Walton),
  `home = 6` (lofts), 10:00-19:00, using his old Walton lines plus a new question, replies and friend lines. Date beat
  prose is now They/their so same-sex dates do not say She.
- **Hemavati (`world.c`):** fs 47 rolls 80% for Austin, 20% for anyone else; a flirty greeting replaces her normal
  one and Austin gets three special reply lines. `WORLD_HEM_FORCE` overrides the roll in test builds.
- **Viper's locked partner (`world.c`, `rooms.c`, `icw.h`):** `club_num` bit 3 marks the lock and bits 4-6 hold the days
  since snacks (0..6), so the save size does not change. EXT_LOCK ("LOCK HER IN THE HOUSE") is offered only to Viper
  when `movein == dating == d->fs` and `npc_cast_at(d->fs) >= 100` (a non-wrestler partner). While locked, `npc_out()`
  hides her from the town. In the flat the kitchen U_SNACK prompt offers A: give snacks ($5, `life_snack_give()`) or
  X: unlock (`life_unlock()`). Each midnight in `life_advance()` adds a day; at 7 days without snacks the lock,
  dating and move-in clear and waking says "She ran away. A week without snacks was too long." The lock also clears on
  rent failure, break-up, a new date and a new game; `club_call_run()` masks bits 0-1 so the lock cannot break the
  payphone. Room test hooks: `ROOM_AT_KITCHEN`, `ROOM_LOCK`, `ROOM_SNACK_DAYS`, `ROOM_PLAYER`.
- **Checks (headless DeSmuME):** Monte offer/accept/date as Steve (dating 51, money 120 -> 110); Victor (Steve), Misty
  and Ronda (Rebecca) each showed ACCEPT THEIR OFFER; forced roll 0 showed no offer; Hemavati Austin greeting and
  reply screen; Viper + Janice (non-wrestler) showed LOCK HER IN THE HOUSE and set `club_num` 8, while Viper + Misty
  (wrestler) had no lock; locked kitchen with 3 days (`club_num` 56) took $5 and reset to 8, X cleared to 0; sleeping at
  6 days (`club_num` 104) cleared to 0, dating/movein -1 and showed the runaway note. Release ROM 2,262,404 B md5
  `1b08f35a455656b432dc8843add1daf6`, boot title menu by frame 130. Shots:
  `ds/artifacts/icw_wrestling/screens/icw_monte_*.png`, `icw_victor_accept.png`, `icw_misty_accept.png`,
  `icw_ronda_accept.png`, `icw_same_sex_date.png`, `icw_hemavati_*.png`, `icw_viper_*.png`. NOT VERIFIED: RG DS Plus,
  sound, real-pad play, cartridge saves.

## Fourth date spot, Walton Market job, home bag, rain and match report (2026-12-15, WP-7.119)

Owner: five improvements for ICW Indie Promotion.

- **THE PARK (`world.c`):** WHERE TO? now has a fourth free date spot, THE PARK, with three new date beats and a
  four-row date menu. Seen in DeSmuME: THE PARK appeared, selected and played a park beat, then completed the date
  with dating 51.
- **WALTON MARKET CREW (`rooms.c`, `icw.h`):** a HELP WANTED sign in Walton Market and a THE CHECKOUT shift marker add
  a new job worth $42 per shift with a seven-day payday, saved in the existing `job` field (`JOB_WALTON` = 5). Seen in
  DeSmuME: the sign changed `job` 255 -> 5 and the checkout raised `wage_owed` 0 -> 42 and `shifts_done` 0 -> 1.
- **Home punching bag (`rooms.c`, `world.c`):** the flat always has a heavy bag with a USE prompt (`U_TRAIN`), so one
  training point a day can be earned at home using the same `train_pts`/`gym_train()` rule as the gym. Seen in DeSmuME:
  pressing A at the bag raised `train_pts` 0 -> 1.
- **Rain weather (`world.c`):** every third day is rainy: the sky darkens, translucent 3D rain streaks fall around the
  player, and the phone status bar shows `RAIN`. `WORLD_WEATHER` overrides it in test builds; buildings, forecast and
  time-of-day sky still work. Seen in DeSmuME: rain streaks, darkened sky and `NO JOB  RAIN` status bar.
- **MATCH REPORT (`match.c`):** after the bell the bottom screen shows MATCH REPORT with winner, grade, match time,
  score, crowd heat, selling, near falls, big finish, a critic line and `START: CONTINUE`. Seen in DeSmuME on a forced
  match end: every field drew.
- **Checks:** release build `make clean && make -j8` in `ds/icw_source`; ROM 2,264,452 B md5
  `7286a0519449318648b0a49af0e5a112`; boot menu by frame 130; `test_rom_markers` 34/0 and `test_fixes` 25/0. Shots:
  `ds/artifacts/icw_wrestling/screens/icw_park_date_place.png`, `icw_park_date.png`, `icw_walton_job.png`,
  `icw_walton_shift.png`, `icw_home_bag.png`, `icw_rain_weather.png`, `icw_match_report.png`. NOT VERIFIED: RG DS
  Plus, DraStic, sound by ear, real-pad play, cartridge saves across power-off, manual full playthrough.

## Rumble Royale entrant clock and fair opening (2026-12-15, WP-7.120)

Owner: the Royal Rumble style match had no clock to show when the next wrestler comes out, and the first wrestler
beat the player before a second wrestler ever arrived.

- **Entrant clock (`match.c`):** Rumble Royale now shows `NEXT IN 0:SS` and `NEXT: <name>` on the bottom screen beside
  the stacked health bars, `NEXT IN: RING FULL` while all four slots are taken, and `ALL IN!` / `LAST MAN WINS` once
  the queue is empty. Entrants walk down every 30 seconds (was 60) and the SINGLE MATCH menu text says 30 seconds.
- **Why the first rival won early:** the CPU could lock a submission and the player tapped out before the first
  entrant arrived (`update_sub()` ended every match on a tap-out), and the CPU could throw a fresh player over the
  top rope in the first seconds. Submissions are now disabled in a rumble (`try_submit()` returns for `MT_RUMBLE`,
  and `update_sub()` breaks the hold instead of ending the match). The CPU can only throw a wrestler out when the
  target's health is 55 or less; the player can throw at any time. `rumble_taken()` also stops the next-entrant
  picker from sending out a wrestler who is already in the match (the first rival used to be picked again).
- **Checks:** `make -j4` in `ds/icw_source` with BlocksDS; ROM 2,264,452 B md5 `f4fb38939c4b5660d0f78ea44bd64a59`;
  boot menu by frame 130. Seen in DeSmuME: SINGLE MATCH > RUMBLE ROYALE counted `NEXT IN 0:27` / `NEXT: JOE` down
  to `JOE IS IN!` at 30 s with the player still in the match, then reset to `NEXT IN 0:30` / `NEXT: MICHELLE` with
  Joe in the ring. Shots `ds/artifacts/icw_wrestling/screens/icw_rumble_clock.png`, `icw_rumble_joe_in.png`.
  NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play, cartridge saves, a full rumble to a winner.

## 2026-12-15 (WP-7.121): RETURN TO MENU from the pause menu in town and in story mode

Owner: "every game should have the option to return to menu option when you pause".

* **Town pause (`world.c`).** The START pause menu already had a third row, but in story mode it refused to leave
  (`if (!world_story) quit = 1;`). The row now always reads `RETURN TO MENU`; choosing it with A or a touch sets
  `world_quit_story = 1` when `world_story` is active, saves the game (`game_save()`) and returns 1 so `world_run()`
  leaves town.
* **Story abort (`story.c`).** `OP_GOAL` calls `world_run()`, then returns from `run_script()` immediately when
  `world_quit_story` is set instead of limping on to the next story command (the pending match). `story_run()` clears
  `world_quit_story` and breaks out of the chapter loop after `run_script()` returns, then restores the 3D clear
  colour so the main menu draws again.
* **Build and checks.** Rebuilt with BlocksDS: `icw.nds` 2,264,452 B, md5 `c94e2b0011f1cb64054f69f36a911641`; copied to
  `ds/artifacts/icw_wrestling/icw_wrestling.nds` and the 15 December pack. Seen in DeSmuME on the release ROM:
  EXPLORE -> STEVE -> START pause shows RESUME / HANDHELD / RETURN TO MENU; DOWN DOWN + A on RETURN TO MENU returns to
  the title flow, and START in story chapter 1 (STEVE, GOAL town) -> DOWN DOWN + A on RETURN TO MENU leaves town with
  `world_story 0` and `world_quit_story 0` instead of continuing the chapter. The pause menu still shows RESUME as the
  default, and down/down reaches RETURN TO MENU on both paths. NOT VERIFIED: RG DS Plus, DraStic, sound by ear,
  real-pad play, cartridge saves, or a full story playthrough.

## 2026-12-16 (WP-7.122): Jabroni Hawk stuck movement, vert grinds, manuals and hand plant

Owner: "the jabroni hawk and Tony Soprano both have a similar problem where you frequently get stuck and when you grind
vertical ramps you stopped moving, and also I'm having trouble with manuals nose manuals and hand plants again".

- **Vert coping (`house.c`).** `try_grind()` no longer treats `vert` as a lip stall: X alone on the coping takes a
travelling 50-50 or boardslide by angle, while a direction plus X picks the lip row. `cope_catch()` uses the same rule,
skips the coping just left (`g_last`/`g_left`, 24 frames) and the coping after a drop-in (`still_t`), and both paths keep
at least 0.12 speed on a rail. `g_last`/`g_left`/`still_t` and the manual taps are reset at run start.
- **Lip balance and hand plant (`house.c`).** LEFT/RIGHT balance steering is ignored for the first 10 frames of a stall,
so holding UP+LEFT+X no longer pushes the handplant straight to a bail. A in a lip stall sets `gtype = LIP_BASE + 5`
(the HANDPLANT row), resets balance and adds the HANDPLANT trick once; the draw code has a handplant pose.
- **Manuals and nose manuals (`house.c`).** The manual chain window is 60 frames (was 14), the speed gate is 0.008 (was
0.04), the second direction counts while held, manuals are allowed on a ramp, the MANUAL / NOSE MANUAL row index is no
longer reversed, and B exits a manual as MANUAL OLLIE; regular ollie/flip also require `!air`.
- **Checks.** Clean BlocksDS build (`2,265,476 B`, md5 `b4d9b4775b3dcbd6caea738c1ca2723f`); copied to
`ds/artifacts/icw_wrestling/icw_wrestling.nds` and the 15 December pack/zip. In DeSmuME debug probes: UP+DOWN starts
MANUAL (was NOSE MANUAL), DOWN+UP starts NOSE MANUAL, B gives MANUAL OLLIE; X alone on the coping grinds with `gtype 0`
and `gpos`/`sx` advancing; LEFT+X enters AXLE STALL and A switches to gtype 25 HANDPLANT with the HANDPLANT trick;
UP+LEFT+X enters gtype 25, survives holding UP+LEFT, auto drops at 40 stall frames and does not re-lock while X is held.
NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play, feel in the hands.

## 2026-12-16 (WP-7.123): ICW cartridge save

Owner: "fix icw cartridge save".

- **Cause.** The shipped ICW source (`ds/icw_source/source/save.c`) still wrote only the FAT/DLDI file
  `/icw_save.bin` (`[ICWJ][SaveData]`). DraStic does not patch a DLDI driver, so a save on the owner's RG DS Plus did
  nothing. Earlier cartridge-record code lived only in `ds/engine/wrestling/source/stubs.c`, which ICW does not compile.
- **Fix (`save.c`).** Chip first, SD fallback:
  - `[ICWS][len][crc][data]` record (`SV_MAGIC 0x53574349`, FNV-1a CRC) in a 512-byte `SvRec` at offset 0; `SaveData` is
    456 bytes so the record is 468 bytes and fits a 4 Kbit (512-byte) chip.
  - Chip type from `cardEepromGetType()` (1/2/3), else a write/read probe at the far end of the chip (type 2 first,
    then type 1) with three VBlank waits. A failed probe is not cached, so a chip that is not ready at `caw_init()` is
    found by the next save/load. Writes go in whole chip units (8/128/256 bytes), FLASH erases sector 0 first, and
    every write is read back and compared before it counts.
  - `save_read()` tries the chip record first, then the old SD format; `save_write()` writes the chip first, then the
    SD file. The SD path uses `dldiSetMode(DLDI_MODE_ARM9)` before `fatInitDefault()`, matching the earlier freeze fix
    in the skate engine.
- **Checks.** BlocksDS build: `icw.nds` 2,266,500 B, md5 `8b71a29aaeffd2763de11fddde9e74b6`, copied to
  `ds/artifacts/icw_wrestling/icw_wrestling.nds` and the 15 December pack/zip. The release ROM boots in DeSmuME (title
  menu reached; no chip there). A host test against a fake EEPROM/FAT passed chip types 1/2/3 write/read, the far-end
  probe on an existing 4 Kbit save, corrupted-chip fallback to the old SD file, write-failure fallback to the SD file,
  and the empty/no-media case. NOT VERIFIED: a real chip save across power-off, RG DS Plus/DraStic. This workspace's
  DeSmuME returns chip type -1 and does not accept cart writes from homebrew (same limit recorded in `docs/SAVES.md`).

## 2026-12-16 (WP-7.126): three save slots, title picker and pause save

`save.c` was rewritten with `ICW_SAVE_SLOTS 3`: type 2/3 chips keep 512-byte raw records at 1024 / 1536 / 2048
(type 3 erases sector 0 and rewrites all three), type 1 packs each 456-byte `SaveData` into 156 bytes at 0 / 168 /
336 with a small RLE format and migrates the old raw record at 0 into slot 1 when it fits, FAT uses `/icw_save.bin`,
`/icw_save_2.bin`, `/icw_save_3.bin`, and a small RAM mirror cache holds the slots when no chip or FAT answers.
`caw.c` gained slot scan/load/new/erase/reset and active-slot saving; `main.c` shows the boot SLOT 1/2/3 picker
(wrestler, day, money, story progress; UP/DOWN + A, touch, X twice to erase), and `world.c` pause is RESUME /
SAVE GAME / HANDHELD (if owned) / RETURN TO MENU, with SAVE GAME writing the active slot and RETURN TO MENU saving
and returning to the picker (story mode too). Save temp buffers are stack locals so EWRAM links.

Seen in DeSmuME release ROM (RAM mirror only): boot picker drew; A picked SLOT 1; Explore -> STEVE entered town;
pause SAVE GAME set `save_status 1`, `sv_valid[0] 1`, `sv_len0 456`; RETURN TO MENU returned to the picker showing
`SLOT 1 THE ROOKIE / DAY 1 / $120 / STORY 0/8`. ROM 2,273,668 B md5 `eabeb2df3e7378ebb0e4f5ad3fa6c8d0`. Not seen:
chip/FAT persistence across power-off, old-save migration on real chip data, slots 2/3 each walked, erase, DraStic /
RG DS Plus / real hardware.

## 2026-12-18 (WP-7.151): Fallout-style conversation hub and NPC personalities

Owner: wanted ICW dialogue more in-depth, Fallout 4 style (multiple choices that change how the NPC sees the
player), with each NPC's distinct personality showing in every interaction.

- **Personalities (`world.c`, `town_data.h`).** `NpcDef` gained `u8 pers`: `P_WARM, P_GRUFF, P_SHARP, P_NERVOUS,
  P_FLIRTY, P_PROUD, P_CHEERFUL, P_SLY, P_POLITE, P_TOUGH, P_TALKATIVE, P_DEADPAN, P_QUIRK` (13). Every one of the
  49 NPCs sets `.pers` in `town_data.h` (e.g. Cliff/Lena/Monte/Carmen/Kevin cheerful, Bmac/Wes/Coach/Mechanic/Nick
  gruff, Pat/Rebecca/Steve/Cal/Tina/Flora deadpan, Hemavati/Daisy/Many/Tammi proud, Janice/Mariah/Misty/Ronda flirty,
  Cody/Meredith/Norm nervous, Joe/Sal sly, Cory polite, Yi/Doorman tough, Troy/Hank/Big Ray/Artie talkative,
  Heather/Sandy/Rosie/Gus/Dale warm, Jo/Marge/Vera/Victor sharp, the hen quirk). The person's own `lines`, `q`,
  `opt`, `reply` and `warm` lines are unchanged; `Pers` adds the manner they say things in.
- **Pers table.** Per archetype: `like`, `dislike`, `meh` (one-line reaction, `%s` = name), a second question
  `q2` with three options `o2`, three replies `r2` and friendship steps `fr2`, and eight greetings `neg` (enemy / cold)
  plus `t[0..6]` for stranger, acquainted, friend, close, dating, moved in and family. Tier 3+ still adds the
  town work-rate line. Old generic `tier_greet()` was replaced by `pers_greet()`.
- **Conversation flow.** Stages: `TS_LINES` (greeting lines), `TS_HUB`, `TS_REPLY`, `TS_ASK` (own question),
  `TS_ASK2` (personality question). After the greeting the hub lists row 0 = the person's own question, row 1 =
  the personality question, rows 2+ = the existing life-sim extras in `npc_extra` order (max 7 rows; tight layout
  when > 4). A opens a question or runs an extra; B in a question backs out to the hub; B in the hub walks away.
  Question screens show the question and three answers; A answers, B returns to the hub. After the reply A returns
  to the hub (so one talk can cover several topics) and B leaves.
- **Visible reaction.** Every reply appends `[NAME reaction +N]` / `-N` (or no number for a neutral answer), e.g.
  `[CLIFF beams at you. +2]`, `[PAT looks at you for a second.]`, `[PAT's jaw tightens. -1]`. The friend label
  updates immediately. `talk_delta` holds the clamped point change.
- **No farming.** `talk_mask` bit 0 = own question asked, bit 1 = personality question asked this conversation;
  asking again shows an already-covered line with 0 change. Extras keep their own limits (gift once a day, favour
  costs a point, etc.).
- **Test hooks.** `WORLD_START_TALK`, `WORLD_START_ASK` (sets stage TS_ASK) and new `WORLD_START_TOPIC`
  (TS_ASK2). `audit_town.py` validates `.pers` names against the enum (49/49).
- **Checks.** ICW ROM `2,238,852 B` md5 `c05a42f0e4143a798f0b449141001ed9`; audit_town.py OK. Headless DeSmuME test
  build (`WORLD_TEST=0`): Cliff (cheerful) greeting, hub, topic, reply `[CLIFF beams at you. +2]`, FRIEND 2 -> 4;
  own question +2; repeat topic 0; Pat (deadpan, friend 6) tight 6-row hub, neutral reaction, favour $120 -> $170
  and -1. Release ROM boots to the slot picker. NOT VERIFIED: RG DS Plus, DraStic, sound, real-pad play.

## 2026-12-19 (WP-7.157): the Palomino private dance is easy to find and clearly explained

Owner: "I still wasn't able to get a dance at the palomino"

- **What was wrong (`rooms.c`, `town_data.h`):** the $40 dance worked, but its use marker at (2.4, 3.6) was an empty
  patch of floor with no visible door; the picker said only `LEFT/RIGHT: WHO` with RONDA first; pressing A with less
  than $40 just beeped; Mariah's in-club line promised "Buy me a drink and you get a dance" although the bar only
  sells beer to the player; her street reply to "I CAME TO SEE YOU DANCE" did not say to go inside.
- **Fix:** `P_PAL` builds a red velvet curtain with a dark opening, gold valance, pink sign and runner on the back
  wall right of the door; `U_LAP` moves to (2.4, 4.2) at the curtain and its prompt names RONDA and MARIAH; the
  picker draws RONDA and MARIAH as named tabs (lit = chosen) and `LEFT/RIGHT: SWAP`; a wallet under $40 shows
  `A: PAY (NEED $X MORE)` and A writes `NOT ENOUGH CASH. YOU NEED $X MORE.` in red; the stage tip screen, RONDA,
  MARIAH in the club and MARIAH in the street all point to the red curtain; the drink line is gone.
- **Checks (headless DeSmuME, `-DROOM_TEST=13` build):** the curtain is on the top screen right of the door; walking
  right shows THE PRIVATE ROOM; A opens the picker with RONDA lit and MARIAH listed; RIGHT swaps to MARIAH; A pays
  $40 ($120 -> $80) and enters `LAP DANCE MARIAH`; a temporary money=10 build showed `A: PAY (NEED $30 MORE)` and
  `NOT ENOUGH CASH. YOU NEED $30 MORE.`. Release ROM 2,258,308 B md5 `382eb2f5ecc839c9800fd37a665e1483` boots to
  the slot picker at frame 120. Shots `ds/artifacts/icw_wrestling/screens/icw_palomino_curtain.png`,
  `icw_palomino_picker.png`, `icw_palomino_need_cash.png`, `icw_lap_mariah.png`. NOT VERIFIED: RG DS Plus/DraStic,
  walking in from the street in a normal game, sound, real-pad play.

## 2026-12-21 (WP-7.161): Palomino private dance - Ronda's face, blue top screen, bikini and topless outfit

Owner: "when I went to the strip club and got a dance I encountered several problems for one Rhonda's face was jumbled and red ... the top screen went blue half way through the dance ... she had like some weird leotard on, that's not what strippers wear in a private room, they wear bikinis and take their top off"

- **Face (`cast.c`):** C_SLOT9 MANY, C_SLOT10 TAMMI, C_SLOT11 CORY and C_SLOT12 RONDA use 64x64 painted faces (`fc_many_bin`, `fc_tammi_bin`, `fc_cory_bin`, `fc_sally_bin`, 4,608 B each) but had no `.face64 = 1`, so `look_new()` loaded them with `load_face()` (128x128, `face2x = 1`) and read 12 KB past the end of the array into the next read-only data. The head then showed scrambled dark-red texels. All four now set `.face64 = 1`.
- **Blue top screen (texture palette and VRAM exhaustion):** the 3D texture palette is 16 KB = 32 palettes of 256 colours. The 12 town looks (12 palettes), the arena, world and interior textures (19 palettes) plus faces go over it in a normal session. A temporary debug counter in a build that loaded every look showed `palfail 13` (failed `glColorTableEXT`) and `texfail 12` (failed texture upload); with the dance started on that state the emulator broke and the geometry disappeared. Fixes: `main.c` maps `VRAM_G_TEX_PALETTE_SLOT1` as a second texture palette bank (palettes 16 KB -> 32 KB, `palfail 13 -> 0`); `caw.c npc_look_p` uploads town faces as 32x32 (1 KB each, was 4 KB; portraits are still drawn from the 64x64 canvas) freeing 36 KB of texture VRAM (`texfail 12 -> 0`); `arena.c` display-list pool 190,000 -> 200,000 words (189,897 were used with every look loaded). Not reproduced: the owner's blue screen on hardware; this is the most likely cause and the resource failures are now zero in the stress build.
- **Outfit (`icw.h`, `wrestler.c`, `rooms.c`):** `Look.club` (0 normal, 1 bikini + top, 2 topless). In `build_parts()` a club look draws bare legs, bare feet, bare shoulders, the torso in skin, the pelvis in the pants colour (bikini bottom) and the bust in the accent colour (bikini top, or skin when topless); vest, overalls and the accent chest box are skipped. `build_club_look(dst, src, topless)` bakes the club look once into its own lists and, when the top comes off, rebuilds only the torso list (`torso_build`) so no memory is wasted. `rooms.c club_look()` caches one club look per dancer. In `club_lap_run()` the dancer starts in the bikini and at the third move (`move_i >= 2`) goes topless with "She slips her top off and drops it by the pole."; `home_lap_run()` does the same with "She slips her top off and tosses it on the bed."; both dancers go topless in a double dance.
- **Checks (headless DeSmuME):** `-DSCENE_TEST=3`: 1/6 RONDA in a gold bikini top and pink bottoms, 3/6 onward topless, her face is a normal painted face with eyes, nose and lips, top screen drawn for the whole 2,400-frame run; `-DSCENE_TEST=6`: home partner dance, gold top at 2/6, topless at 4/6, top screen drawn; a test build that preloaded Lakewood's 7 cast looks (`cast_look_lod`) and the 12 town looks ran the full club dance with the top screen drawn. Shots `ds/artifacts/icw_wrestling/screens/icw_lap_ronda_bikini.png`, `icw_lap_ronda_topless.png`. Release ROM 2,259,332 B md5 7562f51d1b9387ccefc279157fee0336 boots to the slot picker at frame 120. NOT VERIFIED: the RG DS Plus, DraStic, the owner's blue-screen hardware, sound, real-pad play.

## 2026-12-22 (WP-7.162): the NOTAREAL mark is back at boot, and a boot cutscene (ring, 3D town, arcade, ring, title) before the save-slot menu

Owner: "you took the not a real game studio completely off the beginning of the first flash screen, and before you get to the save state options you should create a cinematic wrestling cut scene that shows off the wrestling the 3D world and the mini games at the arcade before going back to in ring action where a title logo screen fades in before you see the save state menu"

- **Why the mark was gone:** WP-7.149 removed the `intro_pending` attract loop from `main.c`, so `intro.c`, `studio_logop_bin` and the belt art were unreferenced and dropped by the linker, and the ROM booted straight to the save-slot picker. The owner wants them at the start, before the save slots, not after a slot pick.
- **New boot cutscene (`intro.c`, `main.c`):** `main.c` calls `intro_run(sub)` before `slot_picker()` (test builds still skip it). In order:
  1. the NOTAREAL GAME STUDIO mark fades up on the top screen (`blit_dim` over the pal8 `studio_logop_bin`, black bottom screen), 88 frames;
  2. ACT 1 in the ring on the top screen: walk in, collar and elbow, shove, clothesline, lift, throw (250 frames);
  3. the 3D town of Lakewood on the top screen (`world.c` `town_intro_begin` / `town_intro_draw` / `town_intro_end`): the district builder and the street people, a slow dolly east along the main road past the arena, Holo Hits and the other shops, a walking wrestler and the town NPCs, with a bottom-screen card `LAKEWOOD, WASHINGTON`, 180 frames;
  4. the mini games at Holo Hits (`arcade.c` `arcade_demo_begin` / `arcade_demo_draw` / `arcade_demo_end`): the attract screens of VIPER BROS, DIRT ROAD BRAWLER and AIR HOCKEY, 70 frames each, each with its title on the bottom card;
  5. ACT 2 back in the ring: the two-screen fall, the cover and the 1-2-3 count on the broken top screen (210 frames);
  6. the title logo screen: the ICW belt (`belt_world_bin`), `INDIE PROMOTION`, `INTERNATIONAL CHAMPIONS WRESTLING`, `NOTAREAL GAME STUDIO` and `A: START` fade in on the bottom screen over the orbiting arena (116 frames), then the save-slot menu takes over.
  A, START or the touch screen skips straight to the save-slot menu; picking a slot still goes straight to the MATCH / STORY / CREATE / EXPLORE menu, so the WP-7.149 fix stays.
- **Making room in EWRAM:** the studio logo (49,664 B) plus the new code went over the end of EWRAM (0x02380000). The start menu art (`menu_0.bin`, 256x192 RGB555, 98,304 B) is now paletted (`data/menu_0p.bin`, 49,664 B, made by `tools/gen_ui_pal.py`, which now also skips raw screens that are no longer kept) and drawn with `blit_pal8` in `show_menu`. BSS now ends at 0x0237f940 (1,728 B below the end; the game uses no heap).
- **Two bugs found and fixed while testing the cutscene:** `arcade_demo_draw` also called `glFlush(0)` after the cabinets' own draw (which already flushes), so the top screen showed only the clear colour; removed. The town caption line was wider than the screen; shortened.
- **Checks (headless DeSmuME, release ROM 2,268,548 B md5 `95585abad90d73d062dbd5afab7b0faf`):** frame 120 is the NOTAREAL GAME STUDIO mark; ring lockup / clothesline / throw, Lakewood town with the wrestler and NPCs, VIPER BROS, DIRT ROAD BRAWLER and AIR HOCKEY attract screens, the two-screen fall with count 1-2-3, the title logo fading in (near black at 1660, dim at 1676, full at 1692) and the save-slot picker after it (frame 2120). A at frame 100 reaches the slot picker by 160 and picking slot 1 opens the MATCH / STORY / CREATE / EXPLORE menu at 300 and holds with no cutscene replay; START during the town shot reaches the slot picker by 900; after the cutscene EXPLORE opens Lakewood (3D street and map) and MATCH runs Steve vs Viper in the ring. Shots `ds/artifacts/icw_wrestling/screens/icw_boot_studio_logo.png`, `icw_boot_ring.png`, `icw_boot_town.png`, `icw_boot_arcade.png`, `icw_boot_arcade_brawler.png`, `icw_boot_arcade_hockey.png`, `icw_boot_count.png`, `icw_boot_title.png`, `icw_boot_slots.png`. ROM pack `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 8,694,972 B md5 `b4d8870d23735d2f5bc9a90493bd6354` (unzip -t clean, ICW inside md5 `95585aba...`). NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play, the cutscene watched at full length on hardware.
- **Note on the boot rule:** the project rule says no boot film in front of the game and the frame 120 shot should be the title or the game. The owner now asked for the studio mark and this cutscene at boot by name, so they are at the start; the cutscene can be skipped from the first frames and takes about 17 s untouched.
