**WP-7.219 (1 January): crowd and fan-chant audio made audible; chants are sound only.** The file here is now 2,297,220 B, md5 `6251e82c99b866ff6a3c2b22b8091653` (BlocksDS 2.1.0; studio engine `ds/engine/wrestling/nr_wrestling.nds` 1,515,632 B, md5 `b1130c52b25faca0fe51144ab728420e`). The fan chants are no longer printed as caption text: they play as crowd audio (two repeats of "This is awesome" with hand claps, and "Hey, hey, goodbye") on their own PSG channel over the music. The crowd bed, cheers, boos, gasps, claps and the announcer cadence are louder, the low boo/announcer tones that were below the DS PSG timer range were moved up, the per-channel sound cut-off bug was fixed, and the music was lowered a little for headroom. Headless DeSmuME audio capture on a test build: the 392 Hz chant band score rose from about 500/frame to 947/frame (peak 3134) during the chant. Not heard: RG DS Plus, DraStic, audio by ear.

**WP-7.218 (31 December): match bottom screen cleared for the tap bars only.** The file here is now 2,295,172 B, md5 `2ba37e4d4162bb19ef64824f6536bb3f` (BlocksDS 2.1.0; studio engine `ds/engine/wrestling/nr_wrestling.nds` 1,514,608 B, md5 `8f7ef6758f3ae350c8ad24c381228664`). The labels on the touch pads (`A STRIKE / B GRAPPLE / Y PIN / X TAUNT`) and the counter / guard / finisher button prompts are gone from the live match screen. The bottom box now shows only the mash bar for a pin, a submission hold or the Last Man Standing count, and the commentary line between those moments. The move list and live status are in the START pause menu.

**WP-7.217 (31 December): intro freeze fix, real-time music while driving, steady frame rate, fog, shadows and a new pickup.** The file here is now 2,295,172 B, md5 `8d80bf239377febe04dbac29774f3273` (BlocksDS 2.1.0; the studio engine ROM was not changed this pass). The wrestling-match part of the boot cutscene no longer stalls (looks preload one per frame, cached cards, table-blended belt); music timing comes from the timer instead of the frame counter, so tempo does not change while driving; the bottom-screen phone is painted in two halves so walking and driving hold 60 fps (headless DeSmuME: 1.00-1.05 vblank/frame, was 2.0-3.0); the town has distance fog, ground shadows under the player, NPCs and the car, and a more detailed pickup. Main fixes are in `ds/icw_source/source/{intro.c,world.c,ui.c,theme.c,caw.c}` and `ds/docs/ICW_FIXES.md`.

**WP-7.216 (31 December): TV-style presentation, crowd audio, living arena and better bodies.** The file here is now 2,292,100 B, md5 `8a899b0ad28bcef71124fa630891ed7e` (BlocksDS 2.1.0; the standalone studio engine `ds/engine/wrestling/nr_wrestling.nds` is 1,514,608 B, md5 `9029af4394f60342733f3796048b13af`). The permanent move-hint box is gone: the message box now shows only live status (kick-out / get-up / reversal window / guard / finisher ready, with mash bars) and commentary, and the pause menu (START, the PAUSE tab, or a tap on it) holds RESUME / MOVE LIST / STATUS / OPTIONS / LEAVE MATCH. A, B or a touchscreen tap mash out of pins and the Last Man Standing count. Before the bell there is a VS match card over a wide arena orbit, a ring-announcer placeholder voice (`announcer_say`, PSG cadence in `ds/shared/crowd_audio.h` - real clips can replace it), role-based crowd reaction, commentary lines, and a finisher instant replay. Crowd audio adds cheers for faces, boos for heels, gasps, a quiet crowd bed and the chants "This is awesome" and "Hey, hey, goodbye"; `crowd_hype` drives the living crowd (18 animated fans, signs, sweeping spotlights, hype-scaled camera flashes). Wrestlers get a waistband, leg stripes, knee pads, boot sole/toe stripe, wrist tape and a warm rim light (near body only, to keep the frame cost and pool in budget); the manager moves to ringside in the full game. Five switches (`tv_card`, `tv_announcer`, `tv_commentary`, `tv_crowd`, `tv_chants`, default on) sit in pause OPTIONS and as editor checkboxes that write the `WRPR` section for the studio engine. To fit EWRAM: unreferenced `menu_0.bin` and `face_thief.bin` are kept out of the link, the hockey backbuffer now shares EWRAM with the CAW buffers, and the arena pool grew to 211,000 words. Built but NOT run in an emulator or on hardware: none of the new screens, sounds, body detail or arena life were seen or heard running, and the frame rate was not measured.

# ICW wrestling on DS — the current build

**WP-7.215 (30 December): recomp reference pass — guard/reversal split, contextual timing coach, counter grading and editable guard/reversal/hit windows.** The file here is now 2,272,644 B, md5 `ac7cc1f658501a2ff51e16b6c39a3fd9` (built with BlocksDS 2.1.0; the standalone studio engine `ds/engine/wrestling/nr_wrestling.nds` is 1,489,008 B, md5 `07fd43cec77849d93bd85056bd9d995a`). New research `docs/research/RECOMP_WRESTLING_PASS_2026-12-30.md` records what was taken and rejected from `ndsrecomp` (fixed 60 Hz guest logic; frame interpolation rejected), `WWE-SVR2010-RECOMP` (input-aware coaching; PC ringside camera/mods/remaps rejected) and `SVR07-Recomp` (fixed simulation clock; wrapper features rejected); no reference code or game assets were copied. `ds/shared/wrestle_rules.h` holds the frame rules. Both match engines: holding `L` keeps guard up (chip damage only), starting guard inside the first 9 frames reverses an incoming blow, and a tap still lasts 22 frames. Full game: priority hints for lockup counter (`A`), incoming blow (`L`), reversal window, held guard, submission escape and kick-out; hints refresh every 4 frames; reversals count in the match critic (+5 each, up to 15) and the report shows `COUNTERS n  BIG FINISH ...`. Studio engine: the player can hold `L` to guard and press `A` to counter a lockup, the CPU can counter lockups too, and `WTMG` now carries six u16 values (floor, top-rope, landing, reversal window, guard frames, hit window) read from the project. Editor Wrestling tab: three new fields for guard duration, reversal window and hit window; kit writes and clamps them. Seen: host rule test 15/0, wrestling tests green, both ROMs built. NOT RUN: no DS emulator was available this pass, so the new guard/reversal play, coach text, critic report and custom WTMG windows were not observed in a running game; RG DS Plus, DraStic, sound and real-pad feel not checked; editor bundle rebuilt but not opened.

**WP-7.169 (26 December): TNA Impact: Cross the Line research and TNA-based taker down time and top-rope dive timing.** The file here is now 2,269,572 B, md5 `327bd9840c4b99474b2b2a5802cbee02`. New research `docs/research/tna2010/CODE_AND_ANIM.md` + `README.md`: TNA Impact: Cross the Line (DS, `BTXE`, 64 MiB) has 2,892 NitroFS files in 46 folders, one 634,520 B ARM9, a `world/structor3/move.dat` move database (97,960 B, 567 animation names, classes `CGStandCounter`, `CGrabAerial`, `CGSuplex` ...), `character.dat` (378 action names) and 1,024 `.dsan` clips (259 `_A`, 260 `_V`, 505 singles; 217 paired bases) whose frame count is the u32 at +4. TNA authors both sides of a pair in lockstep (130 of 217 bases equal within 2 frames; A median 120, V median 125; ratio 1.00 - unlike SvR's 20/121), with phased finishers (`Fin_Gore_Rhino` A 409 + A1 200 + A2 130 + Pin 32; V 661 + V1..V4) and five-phase submissions (In/Cyc/Wrench/Out/Win). `ds/icw_source/source/match.c`: `DOWN_BASE 130` (TNA lying idle 75 + get-up 55) makes the taker of a two-man move go into `S_DOWN 130 + (100 - health)` (was 240 +), and `TOPR_DUR 130` / `TOPR_HIT 60` makes the top-rope dive climb 28, pose 12, fly 20, land at 60 (TNA `AerialCrossBody_01` = 60 frames) and lie 70 (was 170 frames, landing at 98); a rival downed by any pair move is still down for the dive. Seen in headless DeSmuME (`-DMATCH_TEST -DMOVE_TEST`, states read from RAM): DDT giver `GETUP` t=60, taker `DOWN 147` (health 83); chokeslam giver `IDLE` t=102, taker `DOWN 162`; suplex giver `IDLE` t=60, taker `DOWN 173`; neckbreaker giver `GETUP` t=60, taker `DOWN 183`; top rope (temporary early trigger, reverted) lands t=60, `GETUP` t=130, then `COVER`/`PINNED`; shots `screens/icw_tna_pair_down.png`, `screens/icw_tna_topr_land.png`. NOT VERIFIED: the RG DS Plus, DraStic, sound, real-pad play, CPU-initiated pairs, Rumble Royale, the feel in the hands. Not decoded: the 24-byte numeric blocks in `move.dat`, the `.tbl` hash tables, the `.dsan` track payload, `.dskn`/`.dsklm`/`.mod`, the text `.dat` encoding, `ai.dat`; the TNA ROM was not booted.

**WP-7.168 (26 December): two-man moves take SmackDown vs. Raw 2010's pair timing.** The file here is now 2,269,572 B, md5 `e8db1264a0c8c7e96d251df52858040f`. New research `docs/research/svr2010/CODE_AND_ANIM.md`: SvR 2010 gives every two-man move two clips, a short giver clip (median 20 frames) and a long taker clip (median 121) that carries the landing, the lying and the get-up. `ds/icw_source/source/match.c`: `pair_frame(att, def, t)` follows the taker's own timer and places the taker only while the giver is still in the move; `PAIR_TAIL 14` frees the giver 14 frames after the blow lands (slam 94 frames instead of 200, belly suplex 60, chokeslam 102, DDT/neckbreaker get up at 130), and the taker finishes the sell and goes down on the 240 + (100 - health) down time whatever order the two are updated in (before, a giver updated first could leave the taker standing up in 70 frames). Forehead Tap still plays out to the cover; the taker's down time is unchanged because the top-rope dive needs a downed rival at frame 98. Seen in headless DeSmuME (`-DMATCH_TEST -DMOVE_TEST`, states read from RAM): DDT giver `GETUP` at t=60, taker `FIN_D` to t=100 then `DOWN 257`; chokeslam giver `IDLE` at t=102, taker `DOWN 272`; suplex giver `IDLE` at t=60, taker `DOWN 283`; neckbreaker giver `GETUP` at t=60, taker `DOWN 293`; shots `screens/icw_pair_ddt_giver_up.png`, `screens/icw_pair_chokeslam_giver_up.png`, `screens/icw_pair_suplex_giver_up.png`, `screens/icw_pair_neckbreaker_giver_up.png`. NOT VERIFIED: the RG DS Plus, DraStic, sound, real-pad play, CPU-initiated pairs, Rumble Royale, the feel in the hands. (The earlier build, WP-7.162, was 2,268,548 B, md5 `95585abad90d73d062dbd5afab7b0faf`.)

**WP-7.161 (21 December): the Palomino private dance fixed.** The file here is now 2,259,332 B, md5 `7562f51d1b9387ccefc279157fee0336`. Owner: Ronda's face was jumbled and red, the top screen went blue halfway through the dance, and she wore a pink leotard instead of a bikini. (1) The 64x64 painted faces of MANY, TAMMI, CORY and RONDA were loaded as 128x128 because `.face64 = 1` was missing, reading past the face data (`.face64 = 1` added). (2) The DS texture palette RAM (16 KB = 32 palettes) ran out in a normal session; VRAM bank G is now a second texture palette bank (32 KB), town faces upload at 32x32 (1 KB each), and the display-list pool is 200,000 words. (3) The dancer wears a bikini (pink bottoms, gold top) and slips her top off from the third move, in the club and in the home partner dance. Seen in headless DeSmuME (test builds): normal face, bikini at 1/6, topless from 3/6, top screen drawn for the whole run. Not verified: the RG DS Plus, DraStic, the owner's blue-screen hardware, sound, real-pad play.

**WP-7.157 (19 December): the Palomino private dance is easy to find and clear.** The file here is now 2,258,308 B, md5 `382eb2f5ecc839c9800fd37a665e1483`. Owner: "I still wasn't able to get a dance at the palomino". The $40 dance worked, but its marker at (2.4, 3.6) was an empty patch of floor, the picker said only LEFT/RIGHT: WHO, a short wallet just beeped, and Mariah's in-club line promised a drink-for-dance that does not exist. `rooms.c`/`town_data.h`: a red velvet curtain with a gold valance and pink sign now stands on the back wall right of the door; THE PRIVATE ROOM marker sits at the curtain and names RONDA and MARIAH; the picker lists RONDA and MARIAH as lit tabs with LEFT/RIGHT: SWAP; a short wallet shows `A: PAY (NEED $X MORE)` and `NOT ENOUGH CASH. YOU NEED $X MORE.`; the stage tip screen, RONDA, MARIAH in the club and MARIAH in the street all point to the red curtain. Seen in headless DeSmuME (ROOM_TEST=13): the curtain by the door, the prompt, the picker, swapping to MARIAH, $40 paid ($120 -> $80) into LAP DANCE MARIAH; a money=10 build showed the need-cash lines. Release ROM boots to the slot picker at frame 120. NOT VERIFIED: RG DS Plus, DraStic, walking in from the street, sound, real-pad play. Screenshots: `screens/icw_palomino_curtain.png`, `screens/icw_palomino_picker.png`, `screens/icw_palomino_need_cash.png`, `screens/icw_lap_mariah.png`.

**WP-7.156 (19 December): Viper's story mode.** The file here is now 2,258,308 B, md5 `4551d4a9e976e6c2052ec8437b54cd89`. VIPER is the tenth story in the story picker and has his own save slot (slot 8, packed into the high byte of the save's `prog[0]`/`align[0]`; `SaveData` stays 456 B and old saves load). Eight chapters from the owner's plot plus an epilogue, in `ds/icw_source/source/story_viper.h`: 1 FIVE FINGER DISCOUNT (Viper keeps stealing tire gauges from the Quick Mart: singles vs Austin), 2 COPPER AND CLEANERS (the Thief was stealing the copper wire and the cleaners before Viper could: No Disqualification vs the Thief), 3 THE BURN RATE (the former movie star and richest man in Ponyville spends faster than he earns, on the dancers and the powder: cage vs Danny), 4 THE DOOR (he locks his girlfriend in his flat; a week without snacks and she runs and calls the police: Last Man Standing vs Joe), 5 DR. VANE WILL SEE YOU NOW (he starts seeing Dr. Vane to understand himself: No DQ vs Michelle), 6 WANTED IN PONYVILLE (she escaped, the police are looking for him: Last Man Standing vs Monte), 7 THE LAST SCORE (cage vs the Thief), 8 THE LAST DOLLAR (the World Title on the line vs Steve, No Disqualification), and THE MORNING AFTER. Story matches now take the chapter's stipulation (`K_MATCHT`, `OP_MATCH`'s `b` field sets `match_type`). The world note when Viper's locked partner runs now reads THE POLICE ARE LOOKING FOR VIPER. **Mariah talk fixes (same build):** the blue top screen the owner saw after talking to Mariah in the Palomino was NOT reproduced in headless DeSmuME on the release ROM (street talk, date, TALK ABOUT US, room talk, the lap dance with Mariah); fixed the defects in that path: `talk_buf` 120 -> 200 B with `snprintf` on every reply (the intro reply ran past the old buffer into `who_player`), `snprintf` for the hub row label, and the town-look eye colour is clamped in `caw.c` (Mariah's look asks for eyes 5; `EYES` has 0..4). Seen in DeSmuME: 10-story picker with VIPER; VIPER -> CHAPTER 1 FIVE FINGER DISCOUNT card, dialogue, branch and goal; `-DSTORY_START=1` test build -> CHAPTER 2 COPPER AND CLEANERS with the No Disqualification goal. Not verified: a full Viper match or chapters 3-8 and the epilogue in the emulator, the slot 8 save round trip, RG DS Plus, DraStic, sound, real-pad play; the blue screen on the handheld is still unexplained.

The previous build was 18 December (WP-7.151): 2,238,852 B, md5 `c05a42f0e4143a798f0b449141001ed9`. **Deeper dialogue**: every conversation now opens a Fallout-style hub after the greeting. Pick the person's own question, a second question that comes from their personality, or the life-sim extras; B backs out of a question to the hub and B in the hub walks away. Every answer shows how they took it and the friendship change (for example `[CLIFF beams at you. +2]`), and the same topic cannot be farmed twice in one talk. All 49 NPCs have one of 13 personalities (warm, gruff, sharp, nervous, flirty, proud, cheerful, sly, polite, tough, talkative, deadpan, quirk) with their own greetings from stranger to family, reactions, second question and replies. New in this build: world.c Pers table and hub stages, town_data.h .pers on every NpcDef, audit_town.py checks .pers. Seen in headless DeSmuME test builds: Cliff (cheerful) hub, question, reply with `[CLIFF beams at you. +2]` and FRIEND 2 -> 4; own question +2; Pat (deadpan) 6-row tight hub, neutral reaction `[PAT looks at you for a second.]`, favour $120 -> $170 and -1; release ROM boots to the slot picker. Not verified: RG DS Plus, DraStic, sound, real-pad play. The 16 December cartridge-save build (WP-7.123) was: 2,266,500 B, md5 `8b71a29a`. **ICW cartridge save** fixes: the
shipped ICW source now saves to the DS cartridge backup chip first (EEPROM/FLASH 512-byte record `[ICWS][length][crc][SaveData]`
written from byte 0 in 8/128/256-byte units and verified by read-back after three VBlanks). `cardEepromGetType()` picks
the type when it answers; otherwise a far-end write/read probe tries type 2 then type 1 and retries on later calls if
the chip was not ready at boot. The old SD file `/icw_save.bin` (`ICWJ`) stays as a fallback and still loads; its
DLDI driver now runs on the ARM9. Seen: the ROM builds and boots in DeSmuME (whose emulated chip does not answer this
homebrew ROM), and chip types 1/2/3, the far-end probe, corrupted-chip fallback and old SD-file fallback passed a host
simulation with a fake EEPROM and FAT file. Not verified: the RG DS Plus, DraStic, or a save surviving a power-off.
**Jabroni Hawk** fixes: X alone
on a vertical ramp coping is a travelling grind again (a direction plus X picks the lip rows), a rail/coping just left
and the coping after a drop-in are locked out so held X cannot re-stick, lip balance has a 10-frame entry grace, A in a
stall switches to the **HANDPLANT** pose and trick, and manuals/nose manuals have a 60-frame window, an 0.008 speed gate,
held second direction, ramps allowed, the correct MANUAL / NOSE MANUAL names and a B **MANUAL OLLIE** exit. Seen in
DeSmuME debug probes: UP+DOWN = MANUAL, DOWN+UP = NOSE MANUAL, B = MANUAL OLLIE; X alone on the coping grinds with
`gtype 0` and `gpos`/`sx` advancing; LEFT+X AXLE STALL then A = HANDPLANT pose and trick; UP+LEFT+X = HANDPLANT pose,
survives holding UP+LEFT, auto drops at 40 frames and does not re-lock while X is held. Not verified: the RG DS Plus,
DraStic, sound by ear, real-pad play, cartridge saves, feel in the hands. The build also carries the pause menu's
**RETURN TO MENU** row in the town and story from WP-7.121: START opens PAUSED, DOWN DOWN + A (or a tap) on RETURN TO
MENU saves, sets the story abort flag and leaves town back to the main menu. The build also carries the **Rumble
Royale** entrant clock and fair opening from WP-7.120: it now has a
`NEXT IN 0:SS` entrant clock with the next wrestler's name on the bottom screen, a new wrestler every 30 seconds (was
60), no tap-outs (only the top rope eliminates, and the CPU throws only a worn-down rival at 55 health or less), and
no repeated wrestler picks. `rumble_clock()` draws the clock; `rumble_taken()` skips wrestlers already in the match.
Screenshots: `screens/icw_rumble_clock.png` and `screens/icw_rumble_joe_in.png` (seen in DeSmuME on the release ROM:
`NEXT IN 0:27` / `NEXT: JOE`, `JOE IS IN!` at 30 s with the player alive, then `NEXT IN 0:30` / `NEXT: MICHELLE`).

Five features from WP-7.119: **THE PARK**
is a fourth free date spot in WHERE TO? with three new date beats and a four-row menu; **WALTON MARKET CREW** is a new
job with a HELP WANTED sign and THE CHECKOUT shift marker ($42 a shift, seven-day payday); the flat has a **home
punching bag** with a USE prompt to train once a day; every third day has **rain weather** (darkened sky, 3D rain
streaks and RAIN in the phone status bar); and after a match a **MATCH REPORT** bottom screen shows winner, grade,
time, score, heat, selling, near falls, big finish and a critic line. Seen in DeSmuME: THE PARK menu and completed
date, Walton sign job 255 -> 5 and $42 shift, home bag train_pts 0 -> 1, rain streaks and RAIN status, match report
fields, and the title menu by frame 130. Not verified: the RG DS Plus, sound, real-pad play, cartridge saves.
Screenshots: `screens/icw_park_date_place.png`, `screens/icw_park_date.png`, `screens/icw_walton_job.png`,
`screens/icw_walton_shift.png`, `screens/icw_home_bag.png`, `screens/icw_rain_weather.png`,
`screens/icw_match_report.png`.

The build before it was: 2,262,404 B, md5 `1b08f35a`. Monte, Victor, Misty and Ronda are now
four bisexual partner options: at full friendship (9) a same-sex player gets a 50% chance each conversation that they
offer themselves, with an ACCEPT THEIR OFFER answer and gender-neutral date prose; Monte also now stands in Lakewood
outside Walton Market instead of only inside the shop. Hemavati flirts far more with Austin (80% vs 20%) with her own
Austin greeting and reply lines. Viper can lock a non-wrestler partner in the flat once she has moved in: she is
hidden from the town, the kitchen lets him give her $5 snacks or unlock the door, and after seven days with no snacks
she runs away. Seen in DeSmuME on test builds: offers and ACCEPT for all four, no offer when the roll is 0, Hemavati's
Austin greeting and reply, the Viper lock option only for a non-wrestler partner, the lock bit and hidden town
partner, kitchen snacks and unlock, and the runaway after a week. Not verified: the RG DS Plus, sound, real-pad
play, cartridge saves. Screenshots: `screens/icw_monte_offer.png`, `screens/icw_monte_accept.png`,
`screens/icw_same_sex_date.png`, `screens/icw_victor_accept.png`, `screens/icw_misty_accept.png`,
`screens/icw_ronda_accept.png`, `screens/icw_hemavati_austin.png`, `screens/icw_hemavati_austin_reply.png`,
`screens/icw_viper_lock_option.png`, `screens/icw_viper_lock_reply.png`, `screens/icw_viper_locked_kitchen.png`,
`screens/icw_viper_snacks.png`, `screens/icw_viper_unlocked.png`, `screens/icw_viper_runaway.png`.

The build before that was: 2,259,332 B, md5 `baf88bf3`. The $40 lap dance in the Palomino's
private room now follows GTA V's private dance: one song of six fully dressed moves (SLOW SWAY, LOOK BACK, CHAIR DIP,
CLOSE SWAY, SPIN, FINAL DIP) with camera cuts; hold A to flirt (safe, slow) or hold X to touch (fast), switching
A/X for a small bonus; the LIKE bar in the lower-right carries over between songs; the bouncer walks past the gap
in the curtain and watches it, and ten frames of touching while he watches is a catch, with three catches throwing
you out. At song end a full bar offers GO WITH HER (the night-out date) or DOUBLE DANCE $40 (both dancers on stage
with a second track), and leaving full gets her number; an unfilled bar offers ANOTHER DANCE $40. Seen in DeSmuME
on test builds: LIKE fill by touch and flirt, the red catch warning at 1/3 and 2/3, ejection, the full and unfilled
end menus, DOUBLE DANCE with both dancers, GO WITH HER through WHERE TO? and the date beats to dating, and the
napkin-number note. Not verified: the RG DS Plus, sound, real-pad play, cartridge saves. Screenshots:
`screens/icw_lap_pick.png`, `screens/icw_lap_sway.png`, `screens/icw_lap_watch.png`, `screens/icw_lap_caught.png`,
`screens/icw_lap_ejected.png`, `screens/icw_lap_end_full.png`, `screens/icw_lap_end_notfull.png`,
`screens/icw_lap_double.png`, `screens/icw_lap_go_with_her.png`, `screens/icw_lap_number.png`,
`screens/icw_boot_menu.png`.

The build before it was: 2,257,284 B, md5 `abd92e47`. The $40 lap dance in the Palomino's The $40 lap dance in the Palomino's
private room is now a full six-move routine from Ronda or Mariah (SLOW SWAY, LOOK BACK, CHAIR DIP, CLOSE SWAY, SPIN,
FINAL DIP), fully dressed, each move with its own camera shot and line. Press A as the marker crosses the gold band to
keep her tempo and build a combo and like bar; X leans in close for more like but the bouncer may look through the
gap, and three catches put you on the pavement. Finishing keeps the same like bonus and number hand-off. The title menu
now shows on launch (no boot film); the intro plays after the title as a skippable attract loop. Seen in DeSmuME on
test builds: the six moves and camera cuts, beat hits and misses, lean-in, the red bouncer warning and silhouette,
ejection, the number note in the room, and the frame 120 title menu. Not verified: the RG DS Plus, sound, real-pad
play, cartridge saves. Screenshots: `screens/icw_lap_pick.png`, `screens/icw_lap_sway.png`,
`screens/icw_lap_lookback.png`, `screens/icw_lap_chaidip.png`, `screens/icw_lap_close.png`, `screens/icw_lap_spin.png`,
`screens/icw_lap_finaldip.png`, `screens/icw_lap_leanin.png`, `screens/icw_lap_bouncer.png`,
`screens/icw_lap_number.png`, `screens/icw_lap_ejected.png`, `screens/icw_boot_menu.png`.

The build before it was: 2,254,212 B, md5 `1bee200b`. Every wrestler's entrance now cuts through
four camera shots (stage push-in under the tron, side ramp dolly, low ringside steps/apron angle and tight ring shot)
with chasing ramp-edge bulbs (red for heels), a follow-spot cone and pool, and richer pyro (red strobe, side columns,
third-tier taller columns, side jets and falling sparks). A dating partner now offers TALK ABOUT US, a four-topic
romance menu (HOW ARE YOU, REALLY? / WHAT ARE WE? / WHAT DO YOU WANT NEXT? / TELL ME SOMETHING TRUE) with three
replies each and a closing line. The first morning after dating plays a four-beat cutscene (blinds and sun shafts, bed
with the pair, clothes on the floor, two steaming cups); the flag is `club_num` bit 2 so the save stays the same size,
and later mornings use the short MORNING wake scene. Not added: the detailed lapdance at the club (explicit sexual
content); the existing private dance is unchanged. Seen in DeSmuME on test builds: the entrance camera shots, lights,
pyro and sparks; the 7-row dating list, topics, choices and reply; four morning beats, flag 0 -> 4, and the short wake
scene on day 3. Not verified: the RG DS Plus, sound, real-pad play, cartridge saves. Screenshots: `screens/icw_entrance_stage_cam.png`,
`screens/icw_entrance_ramp_cam.png`, `screens/icw_entrance_steps_cam.png`, `screens/icw_entrance_ring_cam.png`,
`screens/icw_entrance_heel_ramp.png`, `screens/icw_romance_menu.png`, `screens/icw_romance_topics.png`,
`screens/icw_romance_choices.png`, `screens/icw_romance_reply.png`, `screens/icw_morning_after_1.png`..`_4.png`,
`screens/icw_morning_later_wake.png`, `screens/icw_boot_menu.png`.

The build before it was: 2,276,740 B, md5 `929955f7`. Viper Bros (the arcade cabinet, SELECT menu)
now plays like a Mario platformer: jumping up under a brick breaks it, a fireball breaks bricks, and `?` blocks give a
Super Mushroom (big Viper takes a hit instead of losing a life), Fire Flower (X throws fireballs), Super Star (temporary
invincibility), Super Leaf (hold A to glide, X spins the tail to clear enemies and bricks) or 1-Up Mushroom. The enemies
are Mario Bros 2's Shy Guy (walks), Snifit (walks and spits pellets), Ninji (hops), Bob-omb (lights a fuse when stomped,
then explodes and clears neighbours) and Pidgit (flies on a bobbing carpet). Each level has at least five `?` blocks and
all five enemy kinds. Seen in DeSmuME on this ROM/test build: head-bump and fireball each smashed a brick, all five
powerups emerged and worked, big Viper shrank on a hit, all five enemies did their moves, and levels 1-8 generated their
blocks and enemies. Not verified: the RG DS Plus, sound, and playing every level by hand.

The build before it was: 2,277,764 B, md5 `06111bea`. Driving around the towns no longer freezes the console (the shared
3D-body memory pool could be overrun; the writer now checks the room before every word and a person first met on the
street gets the far body only), and talking to any person opens the answer list: an empty fourth line no longer makes a
blank page, and the friendship counts of PAT, ROSIE, CODY, LENA, GUS, MARGE, DALE, HANK, WES, HEN, JANICE, HEMAVATI,
MARIAH, TINA and SAL now save (the bound was 32 instead of 52). Seen in DeSmuME: the boot to the menu, the street with
people, the drive to Ponyville, PAT's answers after his third line and his friendship point saved. Not verified: the
RG DS Plus, sound, every person's talk.
The file here is the latest 15 December build: 2,277,764 B, md5 `06111bea`. Driving around the towns no longer
freezes the console (the shared 3D-body memory pool could be overrun; the writer now checks the room before every word
and a person first met on the street gets the far body only), and talking to any person opens the answer list: an empty
fourth line no longer makes a blank page, and the friendship counts of PAT, ROSIE, CODY, LENA, GUS, MARGE, DALE, HANK,
WES, HEN, JANICE, HEMAVATI, MARIAH, TINA and SAL now save (the bound was 32 instead of 52). Seen in DeSmuME: the
boot to the menu, the street with people, the drive to Ponyville, PAT's answers after his third line and his
friendship point saved. Not verified: the RG DS Plus, sound, every person's talk.

The build before it was: 2,262,404 B, md5 `db5a1d35`. The club dancer is RONDA, Tammi's face is cut from her pupils
so it is not half size, the match screen has a difficulty choice (EASY / NORMAL / HARD on X) with a fairer default, a
wrestler turns into his swing, and the walk eases up, coasts to a stop and turns the body into the step, with a closer
camera.

Screenshots: `screens/icw_difficulty.png`, `screens/icw_roster_page2.png` (RONDA and Tammi's face),
`screens/icw_match_cam.png`.

The second 14 December (night) build was: 2,262,404 B, md5 `b4564d58`. Every building has its own
shopfront and its own interior, Lakewood's south side no longer has two buildings in one spot, and every person in the
town has a friendship count, their own question and tiered lines, so every man and woman can be befriended and, if they
are the other half, asked out and asked to move in. The save magic is now `ICWJ`. Screenshots: `screens/icw_shopfronts.png`
(all 47 facades), `screens/icw_town_quickmart.png`, `screens/icw_town_map.png`, `screens/icw_auto_shop.png`,
`screens/icw_friend_ask.png`.

The night build before it was: 2,082,180 B, md5 `428eeb23`. The car knocks people down and hurts them (over 40 mph
they also lose friendship with you), THE BENCH in the gym adds a POWER point a day that lands as extra damage in the
ring, every wrestler has his own entrance line and pyro level, and a champion shows the belt off at the stage.
Screenshots: `screens/icw_car_hit.png`, `screens/icw_gym_train.png`, `screens/icw_belt_entrance.png`.

The evening build before it was: 2,079,108 B, md5 `97d632f3`. It gives every wrestler the walk to
the ring (pyro and a name banner, SELECT skips it), the Sims 4 style ARRANGE THE FLAT in the flat (SELECT, D-pad on a
half-metre grid, L/R for another piece, A keeps, B undoes, the places are saved), and a door line that says who is
inside on a shift. The save magic is now `ICW8`, so an older save is refused once. The two screenshots from that
check are `screens/icw_entrance_pyro.png` and `screens/icw_arrange_mode.png`.

`engine/wrestling/nr_wrestling.nds` is the ICW match engine: a real 3D ring, referee, pins, ropes, finishers,
five match types and body-part damage. The Fight tab (Wrestling) edits the roster and match, then patches the
edited block into this ROM, so the same build is what the studio exports.

The screenshots in `screens/` were taken from the ROM as committed (Nov 2026 build), running headless in
DeSmuME through `tools/dsrun.py`'s harness (py-desmume + Pillow), scripted input: SINGLES match, wrestler
STEVE, opponent AUSTIN.

| Shot | What it shows |
| --- | --- |
| `01_match_type.png` | Title into the match-type list (Singles, No DQ, 2 out of 3 falls, Steel cage, Last man standing) |
| `02_choose_wrestler.png` | The 6 x 2 select screen: twelve roster slots, generated faces, Rookie left blank until the art pack fills it |
| `03_choose_opponent.png` | The same grid for the rival |
| `04_in_ring.png` | Ring, crowd, apron, referee and both wrestlers; HEALTH and SPIRIT bars plus the four body-part bars |
| `05_move_hints.png` | Contextual move hints (R+DIR+A clothesline, R+DIR+B dropkick) |

Playing it: copy the `.nds` to `roms/NDS` on the RG DS Plus and open it in DraStic. Tap or D-pad + A to
confirm, B to go back; in the match A strikes, B grapples, Y pins, X taunts.

No ARM toolchain is installed in this workspace, so the engine binary here is the prebuilt one: data-only
changes (roster, looks, faces, match type, rules byte) ship by re-exporting the ROM from the studio's Fight tab.

## Current build (14 December 2026, third build)

`icw_wrestling.nds` is 2,076,036 B (md5 `4b174185`). The opening is rebuilt as a five-shot presentation: the arena
from the back of the house with a location caption, the ramp walk with pyro and a name plate, the two wrestlers in the
ring, the slam with a camera shake, and a final card with the ICW belt and INDIE PROMOTION. The studio mark is a
line in the letterbox now, not a full-screen logo, and A, START or the touch screen skips from the first frame.
Screens 60 to 63 show the four main shots. NOT PLAYED on hardware.

## Build of 14 December 2026 (meals and the club)

`icw_wrestling.nds` is 2,122,116 B (md5 `7b4a63cc`). New in this build: a meal at the diner, the Chinese buffet or
Papa G's plays a cutscene where you sit down and the waiter brings the plate to your table; the Palomino has two
dancers (SALLY and MARIAH), tips on the stage that she remembers, a $40 private dance where flirting and touching fill
her like bar while the bouncer watches, and her phone number as the prize; the payphone calls a number you hold and
asks her out after seven; and sleeping with a partner starts the next day in bed with them, in your flat if you rent
one and at their place if not. The club's numbers live in the save, so the save magic is `ICW7` and an older file is
refused. Screens 56 to 59 were taken from `make DEFINES=-DSCENE_TEST=n` builds: `56_meal_service`, `57_club_tips`,
`58_club_private_dance`, `59_morning_after`. NOT PLAYED on hardware.

## Build of 14 December 2026 (four wrestlers)

`icw_wrestling.nds` is 2,112,900 B (md5 `b143d39f`), rebuilt in this workspace with BlocksDS. What is new in it:
MANY, TAMMI, CORY and SALLY in the last four roster slots, with the faces cut from the four pictures the owner
uploaded (`Many Masks.png`, `Tammi.png`, `Cory.jpg`, `Sally.jpg`, commit 85949a5; copied to `ds/icw_source/refs/photos`
and cut by `tools/gen_four_faces.py`); alcohol (two drinks slower and stronger, past eight the camera banks, the phone picture rolls and the pickup
fights you); weekly pay, with Goodwill and the Chinese buffet paying every two weeks; a work rate built from shifts and
match grades; six levels of friendship with their own greetings and answers; a separate motel room and house room, so
Steve and Rebecca's trailer is in one place only; and 14 decorations for the flat, with the wall pieces on the walls.

Screens 50 to 55 were taken from test builds that start in a town, in the flat or with the drinks already counted:
`50_dialogue_friend6`, `51_dialogue_week_answer`, `52_furniture_aisle`, `53_flat_decorated`, `54_drunk_wobble` and
`55_roster_four_new` (the roster shot is the shipped ROM, page 2 of the picker with the four real faces). NOT PLAYED
on hardware.

## Current build (12 December 2026)

`icw_wrestling.nds` is 1,984,900 B (md5 `7694c9a1`). The NOTAREAL POCKET handheld you buy for $60 at Walton Market or
Shawn's now lists JABRONI HAWK as its ninth and last game, so the skater rides on the handheld. The main menu keeps its
four art buttons and no fifth bar.

Screens `40` to `43` show the four-button main menu, the `PLAY THE HANDHELD` menu line, the nine-game NOTAREAL POCKET
list with JABRONI HAWK selected, and the skater running after A. The menu shot is the shipped ROM. The three handheld
shots come from an `HH_TEST` build that starts with the handheld already bought, because the list only opens when you
own it.

## Importing an art pack (tools/wrestle_art_pack.js)

One command puts a character art pack into the ROM and photographs the result. It is the command-line twin of
the studio's **Face tools → 📦 Use an art pack folder…**, and it uses the same kit code for the pictures
(`kit/nrfaces.js` `menuPicture` / `rgb555B64`) and the same writer for the data block (`kit/nrkit.js`
`patchROM`), so the bytes are what the studio export would write.

What to drop in — one picture per wrestler, named after them:

```
ICW/pack/
  portraits/Steve.png      128x160 menu picture  (roster grid, select screen, match HUD)   -> PORT, 46x46
  portraits/Austin.png
  ...
  face_skins/Steve.png     64x64 picture painted on the model's head                      -> FACE, 64x64
  face_skins/Austin.png
  ...
```

Names are matched loosely, the way the studio matches them: `Steve ring gear.png` reaches STEVE, `michelle.png`
reaches MICHELLE. The twelve slots and their names come from the ROM itself — the engine stock cast
(`main.c SLOT[12]` / `cast.c`) or, when the ROM carries one, its WRCF roster. A picture that matches no wrestler
is reported and never assigned; a wrestler with no picture keeps what the engine already has. A folder called
`portraits` / `menus` / `select` / `promo` / `shot` holds menu pictures, `faces` / `heads` / `skins` / `wrap`
holds head skins, and a flat folder of pictures is read as head skins.

```
node tools/wrestle_art_pack.js <pack-dir> --out <rom.nds> --shots <dir>
```

| Option | |
| --- | --- |
| `--rom` | template to read (default `engine/wrestling/nr_wrestling.nds`) |
| `--out` | patched ROM to write (default `artifacts/icw_wrestling/icw_wrestling.nds`) |
| `--shots <dir>` | boot the patched ROM headless in DeSmuME and save the five screenshots there |
| `--json <file>` | also save the packed pictures (base64) so the build can be repeated without the originals |
| `--dry-run` | print which picture goes to which wrestler, write nothing |
| `--python` / `--libdir` | interpreter with py-desmume / extra shared libraries (defaults: `ds/.emu-libs/venv/bin/python`, `ds/.emu-libs/lib`) |
| `--standin <dir>` | write twelve labelled stand-in pictures (one pair per slot) and stop — the self-test below |

The ROM's other sections are copied across byte for byte; only FACE and PORT are written. The tool refuses to
write a ROM whose roster bytes changed, whose block is over the engine's 256 KB data capacity, or whose length
moved, and it prints the section sizes and the block use it achieved.

### One caveat this build cannot dodge

This engine applies a FACE wrap only through a WRCF record: `main.c load_roster()` calls
`cast_define(SLOT[k], record, face_has[k] ? face_ov[k] : 0)`, and the stock cast path never calls it. So:

- on a ROM **with** a WRCF (every ROM exported from the studio's Wrestling tab) the head skins show, and the
  menu pictures show;
- on the empty template ROM (`used = 0`, no WRCF) the menu pictures show and the head skins are written but
  stay inert. The tool says so on that ROM instead of claiming success.

Fixing that needs one line in `engine/wrestling/source/main.c` (apply `face_ov[]` to the stock cast after the
`nroster < 2` fallback), which is an engine-code change: it cannot be rebuilt into a `.nds` here — this machine
has no BlocksDS / ARM toolchain. Until then, export the ROM from the studio (which always writes the roster) and
run the tool against that export.

### Boot intro (14 December 2026, late)

`icw_wrestling.nds` 2,131,332 B, md5 `da0d0d2b3f65911954a49123a3355ba5`.

The intro is the two-screen one the owner asked for. The studio mark is on the top screen. The two men walk in, tie up,
shove, take a clothesline, and one is lifted and thrown up out of sight; the picture then moves to the bottom screen
(`lcdSwap`), he falls in and lands flat on the canvas, the other man covers him, and the count 1-2-3 goes up on the top
screen over the broken edge and the title card. The start menu drops onto the bottom screen. A, START or a tap skips.
Each beat is a keyed pose pair blended with smoothstep, so the motion settles instead of snapping; the picture adds
shadows, crowd camera flashes, a camera move per beat, and the broken-edge shards. Source: `ds/icw_source/source/intro.c`.

Seen in DeSmuME (headless harness, `ds/tools/dsrun.py`), shots in `screens/`:

| Shot | Frame | What it shows |
| --- | --- | --- |
| `icw_intro_logo.png` | 60 | the NOTAREAL mark on the top screen, black bottom screen |
| `icw_intro_tieup.png` | 200 | collar and elbow in the ring, on the top screen |
| `icw_intro_lift.png` | 380 | the lift, the other man horizontal |
| `icw_intro_throw.png` | 395 | his legs leaving the top of the top screen |
| `icw_intro_fall.png` | 410 | 3D now on the bottom screen, him falling in, title card on top |
| `icw_intro_land.png` | 470 | he is flat, the other man covers him |
| `icw_intro_count.png` | 560 | count `2` on the top screen |
| `icw_intro_menu.png` | 340, after a tap at 300 | the start menu, so the tap skipped the intro |

Not verified: the RG DS Plus, the sound, and the intro watched at full length on hardware.

### Self-test (stand-in art, run here with no real art present)

```
node tools/wrestle_art_pack.js --standin /tmp/icw_pack
node tools/wrestle_art_pack.js /tmp/icw_pack --out /tmp/icw_art.nds --shots /tmp/icw_art_shots
node tools/wrestle_art_pack.js /tmp/icw_pack --rom <a WRCF ROM> --out /tmp/icw_art_wrcf.nds --shots /tmp/shots2
```

`pipeline_test/` holds what those runs produced (stand-in pictures: a numbered coloured card per wrestler, so a
mis-slotted picture would show the wrong number):

| Shot | |
| --- | --- |
| `template_portraits.png` | template ROM: slots 1-12 wear stand-in 1-12 on the select screen, HUD included |
| `studio_rom_portraits.png` | WRCF ROM: the same select screen, matched to the roster's own names |
| `studio_rom_heads.png` | WRCF ROM, in the match: both wrestlers' heads are painted with the stand-in head skins |

Checks made on those runs: twelve of twelve matched by name, `WRCF 484B` unchanged byte for byte, `FACE 98356B`
and `PORT 50836B` written into a 1,475,452-byte ROM (block 149,776 of 262,144 B), five screenshots each run, a
pack with an unmatched name reported and refused when nothing matches, and a flat folder read as head skins.

### Boot cutscene (22 December 2026, WP-7.162)

`icw_wrestling.nds` 2,268,548 B, md5 `95585abad90d73d062dbd5afab7b0faf`.

The boot now plays a cutscene before the save-slot menu, as the owner asked: (a) the NOTAREAL GAME STUDIO mark fades up on the top screen; (b) ACT 1 in the ring (walk in, tie up, shove, clothesline, lift, throw); (c) a 3D shot of Lakewood's main street with the arena, Holo Hits, a walking wrestler and the town NPCs (`world.c` `town_intro_begin` / `town_intro_draw` / `town_intro_end`); (d) the attract screens of VIPER BROS, DIRT ROAD BRAWLER and AIR HOCKEY in Holo Hits (`arcade.c` `arcade_demo_begin` / `arcade_demo_draw` / `arcade_demo_end`); (e) ACT 2 back in the ring, the two-screen fall and the 1-2-3 count; (f) the ICW belt title logo fades in on the bottom screen over the orbiting arena, then the save-slot menu appears. A, START or a tap skips straight to the save slots; picking a slot still opens the MATCH / STORY / CREATE / EXPLORE menu. Source: `ds/icw_source/source/intro.c` (the "Boot intro" section above describes the 14 December version that ended with the start menu dropping in; that ending is gone).

| Shot | Frame | What it shows |
| --- | --- | --- |
| `icw_boot_studio_logo.png` | 60 | the NOTAREAL GAME STUDIO mark on the top screen |
| `icw_boot_ring.png` | 380 | the clothesline and lift in the ring |
| `icw_boot_town.png` | 760 | Lakewood main street, the ICW Arena and the town card |
| `icw_boot_arcade.png` | 1120 | VIPER BROS attract screen and card |
| `icw_boot_arcade_brawler.png` | 1250 | DIRT ROAD BRAWLER attract screen and card |
| `icw_boot_arcade_hockey.png` | 1350 | AIR HOCKEY attract screen and card |
| `icw_boot_count.png` | 1550 | the two-screen fall and count 1 on the broken top screen |
| `icw_boot_title.png` | 1860 | the ICW belt title logo on the bottom screen, arena on top |
| `icw_boot_slots.png` | 2120 | the save-slot menu after the title |

Seen in headless DeSmuME: each shot in order, the title fade (near black at 1660, dim at 1676, full at 1692), A at frame 100 skips to the slot picker (by 160) and picking slot 1 opens the title menu by 300 with no cutscene replay, START during the town shot reaches the slot picker by 900, EXPLORE opens Lakewood and MATCH runs Steve vs Viper afterwards. Not verified: the RG DS Plus, DraStic, sound, real-pad play.
