## 2026-12-22 - Freebuff - FB-11: Friendship Bracelets DS visual effects pass (toon shading, ink outlines, shadow volumes, fog, env map, dual-screen 3D panorama, capture motion blur, 2D/3D sandwich, per-scanline warp)

- Owner: "I want this to be the most visually impressive of all the games in the dev kit so I want you to implement these features and make pre-rendered graphics for everything you can."
- Done (new files): `ds/engine/friendship/tools/gen_fx_art.py` generates the pre-rendered data `fx_sky.bin` (512x256 8bpp sky panorama: gradient, clouds, sun, hill/skyline silhouettes), `fx_pal.bin` (256 colours), `fx_shim.bin` (64 glint tiles + 32x32 map), `fx_env.bin` (64x64 15-bit spherical env map) and `fx_spr.bin` (16x16 sparkle and petal sprites). `source/fx.c`/`fx.h`: mode 5 layers (BG2 sky bitmap behind the 3D, BG1 glint overlay in front, OBJ particles on top), sky theme palettes per hour band and district tint, fog colour from the horizon band, toon ramp, 64x64 toon atlas, env texture, fog table, HBlank IRQ handler `fx_hblank` rewriting BG1HOFS per scanline, `fx_particles`, `fx_edge_colors`, `fx_env_sphere`, `fx_shadow_box`, `fx_beacon`, `fx_capture_begin/frame/end` (VRAM-D display + blend DCAP 10:6), `fx_pano_enter/frame/end`, `fx_tick`.
- Done (changed): `main.c` VRAM/layer setup + fx_init + fx_tick after swiWaitForVBlank; `fb.h` Look.matTex; `gfx.c` poly_toon/poly_fog/tbox and town pool 48000 words; `body.c`/`chars.c` per-look 16x16 material atlas (mat_col/BIND/TV, draw_wrestler POLY_TOON_HIGHLIGHT); `world.c` toon buildings/props/ground with fog, sky_now, title_top/creator_top/bench_top effects, NPC/player shadows, prompt beacon, W-buffered flush, world_panorama (SELECT) and pano_draw; `screens.c` fx_tick in the creator and bench loops.
- Hardware facts learned here (all in headless DeSmuME): a repeating HBlank DMA on any channel stalls libnds glCallList (dmaBusy waits for all DMA channels) - the per-scanline warp uses the HBlank IRQ instead; 15-bit direct env textures must be GL_RGBA (GL_RGB16 gave a black sphere); display-capture VRAM display source 3 = bank D (2 = VRAM C = sub UI buffer); shadow hull faces must be deduplicated (coplanar) and cached per shape; sprite palette needs 32-bit writes; panorama halves needed swapping (far half on top).
- Seen in headless DeSmuME (fb_bot, 1173 emulated frames): title (sky, toon buildings, glints, sparkles, petals), creator (toon model on toon stage with shadow, env bead, sparkles), town (toon town with fog, chrome bead over the fountain, NPCs, player + NPC shadow, prompt beacon, sparkles/petals), SELECT panorama runs (fb_dbg_screen 40, both halves, returns to town screen 1, HUD restored), bench top (toon bead ring, capture blur). `tex_fail` 0, `fb_face_slots` 8. Shots `/tmp/fxshots2/*.png`.
- ROM: `ds/artifacts/friendship_bracelets/friendship_bracelets.nds` 510,852 B (rebuilt with BlocksDS from `/tmp/bd`).
- Editor fix found while testing: `ds/editor/editor_games3d.js` commission row (circles checkboxes) was missing one closing `)` so the built page script did not parse (`test_kit` "every inline script parses"); added it and rebuilt `ds/dist/notareal_studio.html`; `test_kit` 50/50, all other listed DS tests pass.
- Screenshots copied to `ds/artifacts/friendship_bracelets/screens/fb11_{title,creator,town,panorama,bench}.png`.
- NOT VERIFIED: real RG DS Plus / DraStic hardware, real-time speed on hardware, sound. No editor controls for these effects yet (they are engine-side).
## 2026-12-22 - Freebuff - MS-6 follow-up: first scripted Hollow story mission chapters (THE EIGHTH PRESSING)

- Owner: "Add the first scripted Hollow story mission chapters: a short violent original storyline arc that uses the four gangs, the relic pickups and the eight tapes, with objectives and messages shown on the phone."
- Done: `street.c`/`street.h` now run a four-chapter arc, THE EIGHTH PRESSING. Story: an unknown number texts you that D-Ray is dead and the four crews took his tapes; you wipe each crew, take back their relic(s) and both of their tapes. The last message flips the legend: "EIGHT TAPES. THE CURSE WAS A LIE." (the arc is original fiction; the final twist keeps the tape legend debunked). Chapters: **CH1 GOIN UNDACOVA** (The Hollow, CASKET CREW, CASKET NAIL, tapes 0+1, $200); **CH2 CRUMP** (Crump Avenue, CRUMP HOUNDS, OBSIDIAN SIGNET + RED-LIGHT BAND, tapes 2+3, $300); **CH3 MOUND** (Orange Mound, MOUND SYNDICATE, 808 COWBELL CHARM, tapes 4+5, $400); **CH4 WOLF RIVER** (Wolf River, WOLF RIVER KINGS, WOLF RIVER TOOTH + GOLD GRILL CHAIN, tapes 6+7, $1000). Each chapter has three ordered objectives: kill 4 members of that crew, recover the chapter relic(s), take both chapter tapes. Together the arc uses all four gangs, all six relic pickups and all eight sigil tapes (masks 0x01/0x12/0x04/0x28 and 0x03/0x0c/0x30/0xc0).
- State and code: globals `ms_chapter`, `ms_step` (0 kill, 1 relic, 2 tapes, 3 done), `ms_gang_kills`, `ms_complete`; `CHAPTERS[4]` table holds turf, gang, messages, district, relic mask, tape mask, reward; `mission_tick()` runs each street update after pickups and advances steps, pays rewards, sends step/chapter messages through `life_say` (MSG strip on the phone) and holds 120/180/300 ticks after a mission message so chained messages do not overwrite each other; `kill_enemy(g, d)` now increments `ms_gang_kills` for kills in the active chapter's district while on the kill step; `street_objective_draw(fb)` draws the current chapter + objective (CH1 KILL CASKET CREW 0/4, CH2 FIND BOTH CRUMP RELICS 1/2, CH1 TAKE HOLLOW TAPES 1/2, STORY COMPLETE: THE BLOCK IS YOURS) in the phone's bottom bar at y=171. All phone footer prompts moved from y=175 to y=181 so the bar holds objective + controls on two lines. Intro message is sent on the first street update ("UNKNOWN: D-RAY DEAD. GET THE TAPES."). Mission text kept short (<=36 chars) because longer strings squeeze/snip in the 208 px MSG strip.
- Seen in headless DeSmuME on the release artifact `ds/artifacts/memphis_sigil/hollow_world.nds` (1,827,204 B, md5 `e973dcf2b9645f3a7cd9cd83c663ebdd`): frame 120 title card; boot at frame 300 shows objective "CH1 KILL CASKET CREW 0/4", footer "A: TALK / ENTER R: RUN START: MENU" below it, MSG "UNKNOWN: D-RAY DEAD. GET THE TAPES."; holding DOWN 30 cycles then 8x Y killed 1 Casket Crew member (shots 8, hits 3, kills 1) and advanced `ms_gang_kills` 0->1; shot `hollow_story_ch1_kill1.png` shows MSG "GANG MEMBER DOWN." and objective "CH1 KILL CASKET CREW 1/4". Test builds in `/tmp/street_test/engine/hollow` (`WORLD_START_DISTRICT/PX/PZ`): (1) Hollow start (-30,4): boot auto-picked tape 0 (tape mask 0x1, money 270), poked `ms_gang_kills=4` -> step 1, objective "CH1 FIND THE CASKET NAIL", MSG "CASKET CREW BROKE. FIND THE NAIL."; walked north to (-30,-4) -> picked CASKET NAIL (relic mask 0x1); message hold expired -> step 2, objective "CH1 TAKE HOLLOW TAPES 1/2", MSG "NAIL TAKEN. TAKE BOTH TAPES."; walked south and east to (0,4) -> picked tape 1 (tape mask 0x3), chapter cleared -> `ms_chapter=1`, `ms_gang_kills=0`, money 620 (270 + $150 tape 1 + $200 chapter reward), MSG "HOLLOW CLEAR. CRUMP HOUNDS NEXT.", objective "CH2 KILL CRUMP HOUNDS 0/4". (2) Crump start (-5,6): boot picked OBSIDIAN SIGNET (relic 0x2); poked `ms_chapter=1, ms_step=0, ms_gang_kills=0`, 10x Y killed 2 Crump Hounds for real (`ms_gang_kills=2`, kills 2, shots 10, hits 5, money 250), objective "CH2 KILL CRUMP HOUNDS 2/4"; poked `ms_gang_kills=4` -> step 1, objective "CH2 FIND BOTH CRUMP RELICS 1/2", MSG "HOUNDS DOWN. FIND BOTH RELICS."; poked relic mask bit 4 (Red-Light Band) -> after hold step 2, objective "CH2 TAKE CRUMP TAPES 0/2", MSG "RELICS TAKEN. TAKE BOTH TAPES."; poked tape bits 0x0c -> `ms_chapter=2`, money 550 (+300), MSG "CRUMP CLEAR. ORANGE MOUND NEXT.", objective "CH3 KILL MOUND SYNDICATE 0/4". (3) poked masks/kills for CH3 and CH4 -> `ms_chapter=3`, `ms_complete=1`, `ms_step=3`, money 1950, MSG "EIGHT TAPES. THE CURSE WAS A LIE.", objective "STORY COMPLETE: THE BLOCK IS YOURS" (green). Screens: `ds/artifacts/memphis_sigil/screens/hollow_story_{ch1_objective,ch1_kill1,ch1_kill_done,ch1_clear,ch2_kill,ch2_relics,ch3_start,complete}.png`.
- Builds / tests: `ds/engine/hollow/nr_hollow.nds` md5 `fd48d32e1b55c58748d16152323009b5`; artifact `hollow_world.nds` 1,827,204 B md5 `e973dcf2b9645f3a7cd9cd83c663ebdd`, copy in `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil - The Hollow.nds` refreshed (zips not repacked). `__end__` 0x0232c68c. Docs: `docs/SIGIL_STUDIO.md` story-missions subsection; MS-6 task notes; knowledge entries `ms-hollow-story-missions`, `ms-phone-footer-objective-layout`.
- NOT VERIFIED: a full un-poked playthrough of all four chapters in one run; kills for chapters 1, 3 and 4 were poked (`ms_gang_kills=4`) and relic/tape masks for chapters 2-4 were partly poked rather than collected by walking; natural district-to-district travel during a mission; the all-8-tapes pickup payoff firing alongside the final mission message; mission progress is session RAM only (not saved); real DS/RG DS Plus/DraStic; sound by ear.

## 2026-12-22 - Freebuff - MS-6: The Hollow street campaign - gangs, guns, occult talismans/rings, the eight Memphis Rap Sigils tapes

- Owner: "here's some information to help you further develop the story the 3D open world part should play like GTA with guns, occult talismans rings and jewelry, violent storyline and lore, street gangs" plus the Memphis Rap Sigils lore (2017 /x/ thread, eight 1990s tapes, reality of cheap 4-tracks/808/horrorcore metaphor) and phonk production notes.
- Done: new `ds/engine/hollow/source/street.h` + `street.c` (hooked from `world.c`'s `world_run`) adds a GTA-style street slice to the 3D Hollow. Four original gangs hold the districts: CASKET CREW (The Hollow), CRUMP HOUNDS (Crump Avenue), MOUND SYNDICATE (Orange Mound), WOLF RIVER KINGS (Wolf River); four members each (leader 95 HP, others 50) chase/strafe and shoot when the player is on foot within 16 m. Player starts with a PISTOL (24 rounds); SHOTGUN (+10) and SMG (+30) pickups and ammo boxes sit in the world; X cycles owned guns, Y fires with auto-aim and occasional headshot crit. Six relics with one equip slot: CASKET NAIL (+50% gun damage), OBSIDIAN SIGNET RING (+25 max HP), 808 COWBELL CHARM (35% faster fire), WOLF RIVER TOOTH (fast regen), RED-LIGHT BAND RING (+50% cash from kills), GOLD GRILL CHAIN JEWELRY (-35% damage taken). All eight real tape releases are floating 3D cassette pickups (pink phone-map blips): each pays $150 and the eighth pays +$1000 and "ALL EIGHT TAPES FOUND. THE SEAL IS BROKEN."; pickup message names the tape. L opens the SIGIL CASE satchel (L/B close, L/R or LEFT/RIGHT tabs, UP/DOWN pick, A equip on RELICS): TAPES list of all eight with a legend/truth detail per found tape, RELICS list with effects/descriptions, LORE page telling the July 2017 /x/ legend and debunking it (cheap 4-tracks, worn cassettes, TR-808; horrorcore imagery as rebellion/metaphor for poverty and violence) plus the four gang turfs. Original gang/cult fiction only; real tape titles are artifact names, not accusations against real artists. Phone header gains a HUD row (HP bar + number, weapon/ammo, TAPES n/8, 5 heat pips, gold relic marker); map shows pickups (pink tape, green relic, blue weapon, grey ammo) and gang members (red, leader gold) on top of the existing NPC/player dots. 3D pickups, gang bodies, muzzle flash and hit spark draw in `street_draw_world` using existing `box()`/`draw_wrestler` and four `npc_look` gang looks.
- Seen in headless DeSmuME on the release artifact `ds/artifacts/memphis_sigil/hollow_world.nds` (1,825,156 B, md5 `306767b2734e8419fafe68d0b754e932`): frame 120 title card; Hollow boot HUD HP 100 / PST 24 / TAPES 0/8; hold DOWN 30 frames to face the nearest Casket Crew member, 6x Y -> shots 6, hits 3, kills 1, heat 1, ammo 24->18, money 120->157, HP 100->93; walk north to (0,4) picks GOIN UNDACOVA (st_tape_mask 0x2, money ->307, MSG strip "SIGIL TAPE 2/8: GOIN UNDACOVA"); satchel TAPES shows [X] row 2 with its legend/truth, RELICS shows 6 rows, LORE shows all three paragraphs; full-screen shots saved as `hollow_street_{hollow,tapes,relics,lore}.png`. Test builds in `/tmp/street_test/engine/hollow` (`WORLD_START_DISTRICT/PX/PZ`): Crump Avenue start (-5,6) picks OBSIDIAN SIGNET (relic mask 0x2), RELICS tab DOWN+A equips it (st_equip=1, HP/maxHP 100->125), 8x Y on the Crump Hound ahead -> hits 5, kills 1, heat 1 (`hollow_street_crump.png`, `hollow_street_relic_equipped.png`); Crump start (-5,34) picks ammo (pistol 24->36), turning right and walking to (4,34) picks the SMG (have mask 1->5, weapon 2, ammo2 30), X cycles 2->0->2, Y fires SMG 30->29 (`hollow_street_smg.png`).
- Bug fixed during the pass: `PKDEF` was sized `N_PICK 25` with only 20 initializers; the five zero entries (district 0, tape, x=0, z=0) overflowed `PK[0].p[8]` into `n`/the next list and left `PK[0].n == 1`, so the pickup loop only tested the first Hollow tape. `N_PICK` is now 20 and the second Hollow tape moved from behind the chained gate at (0,34) to the open north road at (0,4). Satchel rows originally used `draw_text_fit` with a left x (it centres around cx) and clipped; fixed to centered x=128/maxw 240, header HUD moved to y=11 under the title (title/clock/money moved to y=2), MSG strip shifted right so "MSG" no longer overlaps long messages, LORE shortened so all three paragraphs fit above the footer.
- Builds / tests: `ds/engine/hollow/nr_hollow.nds` rebuilt 1,825,156 B; `node ds/tools/build_hollow_world.js` wrote artifact md5 `306767b2734e8419fafe68d0b754e932`; copy in `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil - The Hollow.nds` updated (zips not repacked). `__end__` 0x0232c00c (~344 KB spare under 0x02380000). Docs: `docs/SIGIL_STUDIO.md` street section; tasks MS-6 doing with full notes; knowledge entries `ms-hollow-street-campaign`, `ms-hollow-pickup-table-overrun`, `ms-satchel-textfit-header`.
- NOT VERIFIED: collecting all 8 tapes in one run / the 0xFF +$1000 branch; the wasted/respawn path (standing still under fire only got HP 100->10 in 6000 frames because base regen offset the hits; branch not exercised); district exit and road-travel hooks (`street_enter_district` calls in `world.c` not walked); other five relic effects individually; SHOTGUN pickup directly (shares the SMG path); Orange Mound and Wolf River 3D visuals; saving tapes/relics/ammo/equip (session RAM only; money still goes into the normal save); real DS/RG DS Plus/DraStic; sound by ear. STILL OPEN in MS-6: mission chapters/violent story scenes, save persistence, Crypt Studio phonk production pass (the supplied 130-160/half-time, pitched 808 cowbells, hat rolls, 808 slides, tape DSP, 8/16/32-bar arrangement notes).

## 2026-12-22 - Freebuff - MS-5 (part 1): Memphis Sigil P1 gear features (triplet grid, ROLL, 808 cowbell scale lock, 808 decay, grit, screwed speed, tape DSP, row FX sends)

- Owner: "Continue with MS-5: implement the handoff spec's P1 gear features (triplets, grit, screwed speed, decay, roll, row FX sends) in the Sigil studio and verify in the emulator." P2 Hollow campaign and P3 WAV/editor parity are still open in MS-5.
- Done: new `ds/engine/sigil/source/gear.h` (pure integer helpers: step counts/ticks per step, roll gap, screwed speed pct, minor/phrygian scale check+snap, send nibbles, grit quantise, 808 decay lengths) with host test `ds/tests/test_gear_c.c` (18/0). `main.c`: SEQ gets `16TH`/`12TRP` toggle (persisted `grid_mode`; 12 columns, 12T indicator on top) and `ROLL` arm (3 extra closed-hat hits, gap 12 ticks straight / 16 triplet); MIX gets `GRIT OFF/12B/8B` (persisted `grit_mode`; 6-bit/4-bit quantise + 2-sample hold 11025 Hz on drum, key, bass and vocal buffers; OFF restores from clean sources), `808 DEC -/+` (SHRT 4000 / MID 9000 / LONG full sample, plus shorter bass note lengths; live knob), and per-row Level/Tape Dirt/Slapback bars (persisted `row_fx_send[8]`; Dirt plays an overdriven `wavd` copy on channel 12 at send level, Slapback queues two echoes on channel 11 at 19/37 ticks); TPE gets `SPD 100/85/75` (persisted `screwed_speed`; scales timer frequency and all playback hz so tempo and pitch move together), upgraded tape DSP (soft-clip knee, gentle hiss floor, wow/flutter LUT resampling per CLEAN/WARM/WORN/RADIO/DEAD) and a layout fix so tape messages show above the transport; MEL gets `CBEL OFF/MIN/PHR` (live switch: 808 cowbell sample on channel 9, note rows locked to C natural minor or C phrygian with snap). `apply_grit`, `bass_build` (wavb short/mid envelopes), `dirt_build` (wavd) and `gear_refresh` rebuild the DSP buffers; `after_load` and NEW call `gear_refresh`.
- Seen in headless DeSmuME: grid toggles `P.grid_mode` 0<->1, triplet step runs 0..11 (vs 0..15 straight) and mailbox commands over 180 frames are 38 triplet vs 46 straight; `ROLL` arm gives 106 commands/180 frames; `SPD` cycles speed 0/1/2; WORN/RADIO select and wav hash changes from CLEAN; GRIT cycles 0/1/2 (state and wav/kw hashes change, OFF restores CLEAN); DEC cycles 2/1/0/2; dragging sends gives row0 `0xCD` (D12 E13), row1 `0x0D` (E13) and playback posts 62 vs 46 commands/180 frames; MEL CBEL cycles 0/1/2 and tapping C4 enters note 0 -> rest -> note 0; FIL SAVE slot 0 -> NEW -> LOAD restores grid 1, grit 2, speed 1, sends `0xCD 0x0D`. Screens: `ds/artifacts/memphis_sigil/screens/memphis_sigil_gear_{triplet,roll,speed,tape_worn,mix_sends,cowbell}.png`. `ds/tests/sigil_rom_e2e.py` TAPE coordinates updated (not re-run).
- Builds / tests: `ds/engine/sigil/nr_sigil.nds` 348,784 B md5 `75c70778e3a44498897d866cb72fbf48`; artifact `memphis_sigil.nds` md5 `60d8b5aaa8670878aec1d2edf3dfbb4c`, copy in `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil.nds` updated (zips not repacked). `test_gear_c.c` 18/0, `test_sigil_c.c` 42/0, `test_voc_c.c` 16/0, `test_sigil.js` 61/0, `test_docs.js`, `test_tasks.js`, `test_knowledge.js` pass. Knowledge entries: `ms-gear-triplet-screwed`, `ms-gear-grit-decay-tape`, `ms-row-fx-sends`.
- NOT VERIFIED: sound by ear, RG DS Plus / DraStic, full `sigil_rom_e2e.py` run. 808 decay, ROLL and MEL cowbell are live controls (v4 has no fields for them, so they reset on NEW/LOAD); triplet, grit, screwed speed and row FX sends persist in v4. NOT DONE (still in MS-5): P2 Hollow campaign, P3 WAV/editor parity, mute/solo per row, Crypt Studio gear tabs.

## 2026-12-22 - Freebuff - MS-4: Memphis Sigil .msig v4, ARM7 polled mic capture, IMA-ADPCM vocal takes, VOC tab, cart flash, rebuilt ROMs

- Owner: Gemini developer handoff spec (Memphis Sigil Developer Handoff & Improvement Specification, 22 Dec 2026). This pass covers P0: .msig v4, ARM7 mic capture, IMA-ADPCM encoder, VOC tab record/playback on channel 10, cart Flash takes with RAM fallback, rebuilt `nr_sigil.nds`, `arm7_minimal.elf` and `hollow_world.nds`. P1 gear features, P2 Hollow campaign and P3 WAV/editor parity are queued as MS-5.
- Done (codec): `msig.h` v4 in `ds/engine/sigil/source` and `ds/engine/hollow/source` byte-identical (MS_VER 4, payload 1688, total 1700): adds `vocal_slot, vocal_rate_mode, vocal_trim_start, vocal_trim_end, vocal_pitch, vocal_flags, grid_mode, grit_mode, screwed_speed, row_fx_send[8]`; v1-v3 files unpack with defaults, v4 fields clamp. `ds/kit/nrsigil.js` v4 (VER 4, SIZE 1700). `ds/engine/sigil/source/voc.h`: IMA-ADPCM 516-byte blocks (int16 predictor, u8 index, u8 pad, 512 nibble bytes = 1024 samples), 8-bit scale <<8/>>8, block 0 primed to first sample (`pred = first << 8`, index 16); `VOC_SLOT_MAX 190000`, `VOC_MAXBLOCKS 368`, `VOC_MAXBYTES 189888`, `VOC_MAXSAMP 376832` (60 s 6 kHz = 352 blocks = 181,632 B).
- Done (mic): `ds/shared/mailbox.h` appends `mic_wr, mic_state, mic_hz` after `cmd`. ARM7 (`ds/arm7/source/main.c`) handles `MB_MIC_START`/`MB_MIC_STOP`: TIMER3 reload `0x10000 - (16777216 + hz/2)/hz`, `TIMER3_CR = TIMER_ENABLE | ClockDivider_1 | (1 << 6)` (bit 6 IRQ enable is required for the `REG_IF` flag), polls `REG_IF & IRQ_TIMER3`, clears `REG_IF = IRQ_TIMER3`, reads `micReadData12() >> 4 - 128` into the power-of-two ring and bumps `mic_wr`. ARM9 `snd_mic_start/stop/count/state` in `snd.c`; `voc_pump` invalidates the ring cache and encodes on the fly.
- Done (VOC tab): 10th tab at x=225..249. TAKE 1/2, RATE (6K/4K/8K/3K), source hint (RAM 2 / FLASH), waveform box + length, REC, PLAY, REV, PIT-/PIT+, LOAD, SAVE, IN+/OUT- trim, mode/status line. Playback software-decodes blocks into `voc_pcm`, applies trim (0.1 s units, 4-byte aligned), reverse, pitch (`SY_SEMI_Q8`) and screwed speed (100/85/75%), sends PCM8 on channel 10 (`snd_sample_ch(10, ...)`). Sigil input path now reads pen + keys from `MAILBOX` (`keyxy & KEY_TOUCH`, `px/py`) and `keysHeld()/keysDown() & 0x03FF` like Hollow's `input_scan`; old `snd_input` test `!(k & KEYXY_TOUCH)` tested the wrong bit and always used stale pen data.
- Done (storage): cart flash only for type 3 and size >= 0x40000 (`cardEepromGetType()`, `cardEepromGetSize()`); `VOC4` directory at 0, 16-byte slot records at +16/+32, slot 0 at 0x10000, slot 1 at 0x40000 (needs >= 0x80000), 3x64 KB sector erase, 256-byte chunks, 3-VBlank waits, read-back verify; otherwise `voc_ram[2][VOC_MAXBYTES]`. Boot wait cut from 120 to 30 frames so the menu is up before frame 120. `ds/engine/sigil/Makefile` now depends on `$(ARM7ELF)` so ARM7 changes rebuild the ROM.
- Seen in headless DeSmuME (RAM path): menu -> FREE STUDIO -> VOC; REC sets `mic_state=1, mic_hz=6000`, `mic_wr` reaches 19750 at ~220 frames and 41519 at stop; stop shows `TAKE 6.9 S 20K`; SAVE -> `SAVED TO RAM`; TAKE 2 REC/SAVE -> `1.5 S 5K`; TAKE 1 LOAD -> `TAKE LOADED` 6.9 S 20K; REV and PIT- show `REV`/`P-3`, trim shows `0.0-58.0`; PLAY posts a channel-10 command (mailbox wr/rd advances). Screens: `ds/artifacts/memphis_sigil/screens/memphis_sigil_voc_{tab,rec,saved,loaded}.png`. Frame 120 shows the boot menu for `memphis_sigil.nds` and the title card for `hollow_world.nds`.
- Builds / tests: `nr_sigil.nds` 343,664 B md5 `fcdb30edb93a1fa421c851f59883b7d7`; artifact `memphis_sigil.nds` 343,664 B md5 `90b9c880c55a470ad90b7fcdf4fc493d`; `hollow_world.nds` 1,811,844 B md5 `1ff6682b683d855b7f53f71cedd93727`; both copies in `downloads/ROMs_2026-12-12/roms/NDS/` refreshed (zips not repacked). `test_sigil_c.c` 42/0, `test_voc_c.c` 16/0, `test_sigil.js` 61/0, `test_docs.js` 86/0, `test_tasks.js` 36/0, `test_knowledge.js` 41/0. Knowledge entries added: `ms-msig-v4-adpcm`, `ms-arm7-mic-timer-irq`, `ms-sigil-touch-stale`, `ms-cart-flash-takes`. `ds/tests/sigil_rom_e2e.py` paths and old TAPE/KEY tab x positions fixed (not re-run).
- NOT VERIFIED: cart Flash erase/write/verify on a real chip, real DS microphone audio, sound by ear, RG DS Plus / DraStic, full `sigil_rom_e2e.py` run. NOT DONE: P1 gear features (triplet/grit/screwed/decay/roll + row FX send UI), P2 Hollow campaign, P3 WAV/editor parity; Crypt Studio still has SEQ/808/FILES only (shares v4 format).

## 2026-12-22 - Freebuff - FB-10 build side (still blocked on the owner's RG DS Plus playthrough): spec content, district music, readable commission and event lists

- Owner: "okay build this in the most efficient way that fills all my needs for this game" (after FB-9). FB-10 stays blocked on its done_when (owner's playthrough on the RG DS Plus); this session did the build-side polish and closed the spec gaps listed in `docs/FRIENDSHIP_BRACELETS_PLAN.md` §4.
- Content (`ds/kit/nrlife_data.js`): commission kinds 7 -> 103 (`MORE_COMMISSIONS`, 8 circles x 12 briefs, unique ids and names, valid type ids or null, rep 0-75, budgets <= 1800); events 22 -> 52 (19 weekly + 33 seasonal, 20 new incl. Spring Fashion Show, Grand Opening Party, Designer Awards, Celebrity Visit, Museum Exhibition, Charity Auction, New Year Gala; no same-day seasonal clashes, valid `at` buildings and themes, no per-circle weekly time clash); per-major voice lines `LD.GOAL_VOICE` (12), `LD.SECRET_VOICE` (8), `LD.TRAIT_VOICE` (22), `LD.voice(n)` = [goal, secret, trait] for the 24 majors (24 distinct triples, 30 distinct lines); district music names `mall` and `row` (were `retail` and `fashion`). The 7 original brief names were shortened to fit the list column (e.g. 'Corporate collection', 'Bridal party jewelry'); the old test fixture `ds/tests/data/nrlife_live_ui.json` got the same 7 names and the new music names mall/row so its edit log stays the five original edits.
- Code: `ds/kit/nrlife.js` `line()` and `ds/engine/friendship/source/game.c` `fb_line()` use a major's voice line at stage 1+ with 50% chance before the circle trait line; `ds/kit/nrlifeedit.js` seeds/repairs commission `type` and `circles` (keeps `type` only when defined, so the old fixture `nrlife_live_ui.json` still works); `ds/tools/build_friendship.js` emits `FbNpc.voice[3]` and exports commission `type`/`circles`; `gfx.c` adds two `FbTune` entries (mall tempo 13, row tempo 16) and `tune_for` maps all 8 districts; `ds/editor/editor_games3d.js`: weekly rows edit building/circle/kind, seasonal rows edit theme/kind, commissions gain a pager (8 per page) and controls for brief name, pieces, type, budget, days, quality, rep and circles. `screens.c`: offer rows = brief name + 'first name xN Qnn $pay dDue' (orders prefixed ORDER), event rows = short place + hour range ('Bead Barn 17-19') because the name/sub columns are 122/104 px and `draw_text_fit` was squeezing long strings into overlap.
- Built: `ds/artifacts/friendship_bracelets/friendship_bracelets.nds` 351,108 B md5 `9b248df503f3c4a13577c649ab173e96` (`fs_data.h`: FB_WEEKLY_N 19, FB_SEASONAL_N 33, FB_COMMKIND_N 103); editor bundle rebuilt (`ds/dist/notareal_studio.html`, gitignored).
- Seen in headless DeSmuME (`ds/tools/fb_bot.py` scenarios `scores,business` plus a probe with rep 8000 / chapter 8 / money 9000000 / day pokes): sleeping rolled 3 offers from the new table (kind 24 'Festival wrist stacks', kind 5 'Corporate collection', kind 101 'Museum patron gifts'); BUSINESS > COMMISSIONS & ORDERS listed them in clean text and A accepted the first -> 'ACCEPTED: Festival wrist stacks', ORDER row 'Theo x2 Q39 $54 d8'; EVENTS TODAY listed 'Cafe Hangout', 'Bead Swap Meet' (Bead Barn 17-19), 'Styling Lab', 'Seedling Swap'; tapping Bead Swap Meet at 18:00 -> 'YOU ATTENDED Bead Swap Meet AND MINGLED.', social xp 0 -> 6, the other rows 'IT RUNS ...'; at day 85 12:00 the list showed 'Business Mixer', 'Beach Clean Walk', 'Winter Lights Market'. Shots `ds/artifacts/friendship_bracelets/screens/fb10_commissions.png`, `fb10_commission_accepted.png`, `fb10_events_wednesday.png`, `fb10_events_winter_lights.png`.
- Tests: `test_life_handoff` 31 ok, `test_life` 14 ok, `test_friendship_live` 39/0, `test_friendship` 82/0, `test_bracelet` 7/0, `test_bracelet_edit` 22/0, `test_scope` 1792/0, `test_timeline` 23/0, `test_timeline_types` OK, `test_manifests` 137/0; `test_kit` fails in this environment only (no `ds/tools/node_modules/pngjs`, pre-existing).
- Fixes (entries in `ds/kit/nrknowledge.js` and `ds/kit/nrfixes.js`): `fb-spec-content-tables`, `fb-live-export-commission-type`, `fb-list-column-squeeze`.
- Limits: probe inputs were staged with pokes (rep, chapter, money, day, time); the new editor rows were build-tested only (no browser run this session); `fb_bot.py --scenario start,save` again reported 'SAVED TO RAM ONLY (NO CHIP).' (headless DeSmuME has no backup chip, FB-10 hardware check); sound not checked by ear; ROM not run on hardware; FB-10 stays blocked until the owner's playthrough.


## 2026-12-22 - Freebuff - FB-9: Bracelet tab edits drive the DS ROM (`nrlife_live.json`), engine-only workspace, timeline mode

- Done: `ds/kit/nrlifeedit.js` (the world the Bracelet tab holds) now covers districts, 52 people with looks (skin, hair, hair colour, shirt, trousers, sex), 54 shops/buildings, 305 jewelry parts (6 kinds), 69 dialogue lines, venues/stages, jewelry types, events, commissions, rivals, chapters and rules; an unedited save writes byte-identical `fs_data.c` to the generated world. `ds/tools/build_friendship.js`: `--live <path>`, `--out <dir>`, prints the edits picked up (`person "Maya Flores" -> "Maya Rose"; shop ...; part ...; venue ...; look ...; 1 dialogue line`). `ds/editor/editor_games3d.js` `braceLifePanel`: People rows gain skin/hair/hair colour/shirt/trousers selects, parts rows gain kind/tier/price/styles/letter, new paged "Shops & buildings" and "Dialogue" editors, button `Save for the DS ROM (nrlife_live.json)` (the page cannot write `ds/kit`, so it downloads the file). `ds/kit/nrscope.js`: `NRScope.engine` -> `friendship` for these projects, `SETS.friendship = ['bracelet']` only; `nrtemplates.js` crafting_sim DS sets that engine; `nrtimeline.js`: step type `friendship` (family bracelet, icon town), `forProject` gives title > Chapter 1 cutscene > friendship > credits (endings); timeline inspector names the Bracelet tab. `ds/kit/nrengines.js` + `ds/kit/manifests/ds_friendship.json`.
- Proof (real Chromium via Playwright on the local studio page, shot `fb9_editor_panel.png`): apply crafting_sim DS template (workspace shows only "Arrange (bracelets)") -> Maya Flores to Maya Rose (fair, long, shirt #f082a8), Bead Barn to Rose Bead Barn, Plastic bead (pink) to Cupcake bead (#fa78aa, $0.75), the beadheads line to "Craft night is at my house!", Bedroom Workshop to Cozy Home Studio -> Save button downloads `nrlife_live.json` (144,210 B) that holds all the edits (5/5 checks, no page errors). File put in `ds/kit/nrlife_live.json` and `node ds/tools/build_friendship.js --build`: ROM 340,868 B md5 `e73d6db74081ea44952266a5f8cbf7e3` contains "Maya Rose", "Rose Bead Barn", "Cupcake bead", "Cozy Home Studio", "Craft night is at my house!" and not the old names. Headless DeSmuME (`tools/fb_bot.py --scenario maya`): talk menu shows "Maya Rose - Stranger 0" then "Maya Rose - Acquaintance 16" with her new look (shot `fb9_maya_rose_menu.png`). Live file removed and rebuilt: canonical ROM md5 `8a5520675eac2f4e0dd27cf306a0a1aa`.
- Tests: new `ds/tests/test_friendship_live.js` 39 passed, 0 failed (fixture `ds/tests/data/nrlife_live_ui.json` is the file the browser downloaded); `test_friendship` 82/0, `test_bracelet` 7/0, `test_bracelet_edit` 22/0, `test_life` 14 ok, `test_life_handoff` 28 ok, `test_scope` 1792/0, `test_timeline` 23/0, `test_timeline_types` OK, `test_manifests` 125 passed.
- Fixes (entries in `ds/kit/nrknowledge.js` and `ds/kit/nrfixes.js`): `fb-live-export-parity` (E.fix turned cord/metal parts into beads, cut styles to 2 and commission names to 40, left buildings/lines unrepaired, kept fractions in whole-number fields); `fb-editor-commit-stale-copy` (commit() replaced `P.bracelet.life` with a repaired clone while the inputs kept writing to the old object -> later edits were lost).
- Limits: the editor cannot write `ds/kit`; the user copies `nrlife_live.json` there and runs the build. `fb_bot.py --scenario maya` stops at its last step on the default ROM too (gift taps not applied, gifts 0, worn 0 - pre-existing bot timing, not the edits). Chip save still untested (FB-10, owner's console).

## 2026-12-22 — Freebuff — MS-3: Memphis Sigil - Crypt Studio tracks (save, name and load eight .msig tracks)

- Owner: "continue" after MS-2.
- Done: the Crypt Studio in `ds/engine/hollow/source/studio.c` now has a FILES view (third tab next to SEQ and 808 BASS) with eight track slots. Each row shows the track name or EMPTY with its own SAVE and LOAD buttons; NEW TRACK resets to the default project; NAME opens the on-screen keyboard (title TRACK NAME); the current project name at the bottom right shows what SAVE will write. Files use the music ROM format and path, `fat:/MEMPHIS_SIGIL/PROJECTS/SONG_001..008.msig` (written to .tmp, read back, then renamed with a .bak copy like `ds/engine/sigil/source/main.c`), so a track from the Memphis Sigil ROM loads in the Crypt Studio and the other way round. Without an SD card (no DLDI / headless emulator) the eight slots still save and load for this run in RAM (`ramtrk[8]`), and the header says THIS RUN ONLY instead of SD CARD. A loaded track with data in steps 16-31 (a 32-step music ROM track) reports `LOADED - 16 STEP VIEW` because the SEQ grid here is 16 steps. `default_project` now fills `P.mel` with MS_MEL_REST (it was zero, which read as a melody note on every step in the music ROM format).
  - Header layout changed to make room: SEQ (2,0,32,15), 808 (36,0,40,15), KIT (78,0,32,15) with the kit name beside it, or OCT-/OCT+ (78/114,0,34,15) with the root note, FILES (184,0,34,15), OUT (220,0,34,15). FILES rows y = 36 + i*14, SAVE (154,y,48,13), LOAD (206,y,48,13); NEW TRACK (2,152,84,16), NAME (90,152,80,16).
  - `ui.c` `keyboard()` now takes a title string (`icw.h`; `caw.c` passes ENTER NICKNAME, the Crypt Studio passes TRACK NAME). It is given the bottom screen's own memory (`sub`), because `fb` is the off-screen `ui_back` buffer and the keyboard never flips it.
- Verified in headless DeSmuME on the test build (`/tmp/t_studio`, WORLD_START_PX 32.5 / PZ -8.2): FILES shows eight EMPTY rows and THIS RUN ONLY; added a CLAP cell; SAVE row 1 -> `SAVED - THIS RUN ONLY`, row 1 shows CRYPT SESSION; NAME -> keyboard titled TRACK NAME, typed HOLLOW, OK -> `TRACK RENAMED`; SAVE row 1 -> row 1 shows HOLLOW; NEW TRACK -> name back to CRYPT SESSION; LOAD row 1 -> name HOLLOW, `LOADED`; SEQ shows the saved extra CLAP cell again; OUT returns to the street (shots `hollow_studio_files.png`, `hollow_studio_name.png`, `hollow_studio_saved.png`, `hollow_studio_loaded.png`). Release ROM `ds/artifacts/memphis_sigil/hollow_world.nds` 1,810,820 B md5 `5f02db35bb4b4df67cbbfdd64e8953d4`; frame 120 title card, frame 170 night street; copy in `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil - The Hollow.nds` updated (zips not repacked). BSS ends 0x02328050 (ewram ends 0x02380000, about 360 KB spare).
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real stylus/pad; the SD write/read path was not run (headless DeSmuME has no DLDI, so fatInitDefault failed and the probe used the RAM fallback; the SD code is the same calls the music ROM uses with the same ARM7). NOT DONE: the music ROM's melody/keys/tape tabs, cartridge-chip track storage, interiors for the other buildings, car travel, save slot picker, more story.

## 2026-12-22 - Freebuff - FB-2..FB-8 (FB-9 not started, FB-10 blocked): Friendship Bracelets DS creator, save, bench, people, shops, business, town, story

- Owner: "yes use icw 3d world as base for open world part of the game but the the characters should look cuter and more feminine, impliment all parts of the plan for friendship bracelets".
- Done: `ds/engine/friendship` now has `source/game.c` (rules ported from `ds/kit/nrlife.js`: evaluation, skills, relationships, schedules, shops/stock, inventory, business venues, commissions, contests, rivals, events/gatherings, chapters, eight endings, home upgrades), `source/save.c` (versioned save), `source/screens.c` (creator, phone menu, bench, people, map, events, shops, business, home, story, endings), `source/fs_data.c/.h` generated by `ds/tools/build_friendship.js` from `ds/kit/nrlife_data.js` (and `ds/kit/nrlife_live.json` when present), plus reworked `chars.c` (cuter, more feminine faces/hair/clothes), `world.c` (all 8 districts, doors, NPCs, HUD, travel), `main.c`, `gfx.c`, `body.c`, `fb.h`. New tools/tests: `ds/tools/fb_bot.py` (headless DeSmuME bot: scenarios `start`, `scores`, `bench`, `maya`, `sale`, `save`, `reload`, `events`, `business`, `town`, `--probe district,building,yaw`), `ds/tests/test_friendship.js` + `ds/tests/data/friendship_scores_c.json`. ROM `ds/artifacts/friendship_bracelets/friendship_bracelets.nds` 340,868 B md5 `8a5520675eac2f4e0dd27cf306a0a1aa`; `__bss_end__` 0x020d2ea0. Shots copied to `ds/artifacts/friendship_bracelets/screens/fb2_..fb7_*.png`. `ds/tools/fb_tour.py` (FB-1) removed.
- FB-2: creator (skin, face, eyes, hair, clothes, shoes, accessories, makeup, nails, earrings, glasses, proportions); save record 3072 B, magic FFB1, version 1, len 2990, FNV CRC, 2 slots + backup copy. Bot: SAVE GAME -> "SAVED TO RAM ONLY (NO CHIP).", record dumped; fresh process `--scenario reload`: title shows CONTINUE at frame 123, CONTINUE -> "LOADED FROM RAM.", look bytes, day, money, designs and position (2.43, 5.06) restored.
- FB-3: touch bench with live rotating 3D ring preview and scoring; `node ds/tests/test_friendship.js` 82 passed, 0 failed (20 designs, ROM `fb_eval` vs `nrlife.js`); saved design reloads.
- FB-4: Maya + Beadheads talk/hang/learn/help/gift/sell/invite; chat/hang/help -> 16.4 stage 1; gift -> worn 1, gifts 1, 22.8 stage 2 "Friendly", "Maya Flores: I love it! I am wearing it right now."; worn still 1 after reload.
- FB-5: shops enterable, rotating stock, inventory; first sale: "Maya Flores BOUGHT ... FOR $5.25", money 6000 -> 6525 cents, rep 0 -> 15.
- FB-6: scenario business (test pokes chapter 8, rep 8000, money 9000000 cents): UPGRADE VENUE reached stages 1..5 (Bedroom Workshop .. Luxury Brand) with the real cost/gate rules (rent*300 cents); staff 1; OPEN SHOP TODAY at stage 5 sold 0 pieces with an empty bag.
- FB-7: scenario town: phone MAP travel through all 8 districts; 27 doors prompted in-process (districts 0,1,2,4), 27 doors by `--probe` in fresh processes (districts 3,5,6,7) -> 54/54 prompt=1 with the right building index; Art Workshop attended (social xp 0 -> 6, circles 0x00 -> 0x04); `__bss_end__` 0x020d2ea0; 20.0 game frames per 60 emulated frames (headless interpreter, host ~47 emu frames/s).
- FB-8: chapters 3-8, rivals and home upgrades in ROM; in-ROM self-test `fb_dbg_ending_test()` -> `fb_dbg_end` = [0..7], ok 8.
- Fixes this session (entries in `ds/kit/nrknowledge.js` and `ds/kit/nrfixes.js`): `fb-headless-no-eeprom` (headless DeSmuME gives libnds no backup chip: cardEepromGetType() -1, probe types 1/2/3 fail; save goes to RAM mirror `fb_sv_ram`, chip path untested); `fb-travel-in-menu-freeze` (`screens_map` called `world_travel` inside the phone menu; next world `glCallList` spun in `dmaBusy` -> map now only sets `G.district`, `world_run` calls `world_enter(G.district, 0, 8.2f, 180)` after the phone closes); `fb-headless-door-view-segv` (headless DeSmuME segfaults in its native 3D code at some close-up building views; `--probe` uses a fresh process and sideways yaw); `fb-eval-parity-double` (jitter key uses comp ids + type id; labor/fair in double with JS rounding); `fb-list-sel-sticky` (touch taps via `pick(row)`; phone menu reopens with sel 0); `fb-spawn-inside-solid-margin` (spawn 10.5 was inside the building collision margin -> 0, 8.2).
- Not finished: FB-9 (not started: editor export of `nrlife_live.json`, non-coder change proof, engine-only workspace, timeline mode); FB-10 blocked on the owner's RG DS Plus playthrough.
- Commands and results: `cd ds && node tools/build_friendship.js --build` -> ROM 340,868 B; `node ds/tests/test_friendship.js` -> 82 passed, 0 failed; `fb_bot.py --scenario scores` -> 20 C scores dumped, 250 frames; `--scenario bench,maya,sale` PASS; `--scenario save` + `--scenario reload` PASS; `--scenario events` PASS; `--scenario business` PASS (stages [1,2,3,4,5]); `--scenario town` PASS (8/8 districts, 27/27 doors, 20.0 frames/60); `--probe 3,dept_luxe,90` -> prompt=1 i=22.
- NOT VERIFIED: chip/EEPROM save persistence (headless has no backup chip); the full new-game-to-end-of-chapter-2 run with no debug keys (bot scenarios use real screens/keys plus test pokes for some inputs, e.g. day/time, chapter, rep, money); the eight endings by real playthroughs (self-test only); every one of the 52 people walked to individually; world loop in headless DeSmuME ~20 game frames per 60 emulated frames is not console FPS; sound by ear; RG DS Plus hardware; bracelet visibly on Maya's wrist at camera distance; host-a-gathering message in a screenshot.
- Next task: FB-9 (editor export of the world to `ds/kit/nrlife_live.json` and the timeline mode), then FB-10 on the owner's hardware, then the no-poke chapter 1-2 playthrough.
## 2026-12-22 — Freebuff — MS-2: Memphis Sigil - Crypt Studio inside The Hollow open world

- Owner: "continue" after MS-1 (the Crypt Studio door said it was not wired into the build).
- Done: the `K_STUDIO` door in `ds/engine/hollow/source/world.c` now opens the Crypt Studio. New `ds/engine/hollow/source/studio.c` plus copies of the music ROM's `synth.h`, `msig.h` and `groove_bank.h` in `ds/engine/hollow/source/` (bytes unchanged; only a header comment added). `world.c` stops the street music, frees the town textures, sets night_dim 0, calls `studio_run(sub, player)`, then rebuilds the district and restarts `bgm_start(dd->bgm)` at the same door spot. Door prompt text now reads "The Crypt Studio. Red light under the door. Somebody left the 808 running." and the footer shows "A: ENTER B: BACK".
  - Top screen (3D, DS hardware, no display lists): a dark recording room with the control-room window, a red RECORDING lamp that breathes and brightens on the kick, a mixing desk whose eight strip LEDs follow the eight rows, two monitors, a worn red couch, a mic stand, a dark red rug, a reel-to-reel machine and the `fa_crypt_bin` CRYPT STUDIO sign on the right wall (local `load_pal16`, deleted on the way out).
  - Bottom screen: the Memphis Sigil drum machine. SEQ view: 8 rows x 16 steps with velocity bars, row labels audition the sound, tapping a cell sets or clears it. 808 BASS view: 13-note piano roll (root A1, OCT-/OCT+ root). Header/footer controls: SEQ, 808 BASS, KIT (GRAVEYARD/CASSETTE/HOLLOW/CLUB), OUT, PLAY/STOP, BPM -/+, patterns A-E, GRV-/GRV+ from the 36-groove M01 bank, CLEAR, RANDOM, SWG-/SWG+. X toggles play, B or START leaves.
  - Sound: 12 samples rendered once on first entry into `wav[80000]` and played through the town ARM7 mailbox on channels 0-7 (channel 4 is choked by the closed hat), master `P.master` on entry and 127 on exit. Playback is frame paced (acc += bpm; need = 900 +- swing*900/24 per 16th at 60 Hz = the music ROM timer's bpm*8/5 ticks a second, 24 ticks a 16th). No hardware timer is used, so it cannot clash with the town music.
  - Memory: BSS grows from 0x0230a53c to 0x02322a3c (ewram ends 0x02380000, about 380 KB left).
- Verified in headless DeSmuME on a test build with `WORLD_START_PX 32.5` / `WORLD_START_PZ -8.2` (`/tmp/t_studio`): A at the door opens the room + SEQ screen; PLAY/STOP works with the step highlight and row LEDs moving; KICK/SNR/CHAT cells added; 808 BASS tab shows the bass notes and a new note adds; BPM 92 -> 94; RANDOM replaces the pattern; OUT returns to the street with the world still walking (shots `ds/artifacts/memphis_sigil/screens/hollow_studio_*.png`). Release ROM (`ds/artifacts/memphis_sigil/hollow_world.nds`, 1,803,652 B, md5 `2894b3c80f14695449204f059ccc9e50`): frame 120 is the MEMPHIS SIGIL / THE HOLLOW title card, frame 170 is the night street. `node ds/tools/build_hollow_world.js` wrote the artifact; copy in `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil - The Hollow.nds` updated (zips not repacked).
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear (samples are rendered and sent to the ARM7 but were not heard), real stylus or pad. In one probe the very first A 190 frames after boot did not open the door; pressing B, walking up and then A did, so the door may need the prompt to be up first on hardware too. NOT DONE: saving studio tracks to SD or cartridge, the music ROM's melody/keys/tape/file tabs, interiors for the other buildings, car travel between districts, save slot picker, more story.

## 2026-12-22 — Freebuff — MS-1: Memphis Sigil open world "The Hollow" on the ICW 3D town base

- Owner: "Memphis sigil not friendship bracelets my mistake, icw 3d world still is a good base ... the game should feel urban and eerie, ghetto and horror should be the vibe".
- New engine `ds/engine/hollow`, copied from `ds/icw_source` (ICW untouched; only the `../../shared` include paths became `../../../shared`). Makefile `NAME nr_hollow`, title Memphis Sigil, subtitle The Hollow. Builds with BlocksDS: `nr_hollow.nds` 1,786,244 B. `ds/tools/build_hollow_world.js` patches the banner to `MEMPHIS SIGIL\nTHE HOLLOW` and writes `ds/artifacts/memphis_sigil/hollow_world.nds` (1,786,244 B, md5 `e05709555d48f696dc47252dd467ce2d`); copy in `downloads/ROMs_2026-12-12/roms/NDS/Memphis Sigil - The Hollow.nds` (zips not repacked).
- World (`source/town_data.h` new, `world.c`): 4 districts on the old district table (`NDIST 4`) - THE HOLLOW (ground 0), CRUMP AVENUE (ground 5), ORANGE MOUND (ground 1), WOLF RIVER (ground 5). 9 + 6 + 6 + 4 buildings, all named for an urban-horror street (MT ZION CHURCH, SIGIL RECORDS, CRYPT STUDIO, LIQUOR, HOLLOW FUNERAL, RIVER MISSION...), 15 townspersons with new eerie lines/questions/replies (DEACON, MEL, LUCY, TAPE, THE WATCHER, BIG ROY, NEVA, SISTER CASS, MOOK, SHORTY, GRACE, DEE, JONAH, NIGHT NURSE, OLD REMY). Doors are `K_LOCKED` (nailed shut, B: BACK) or `K_STUDIO` (Crypt Studio: "not wired into this build yet"); ICW matches, arcade, rooms and the handheld menu are not reachable.
- Look: `gen_hollow_signs.py` draws 7 new 4128 B facades (SIGIL RECORDS, CRYPT STUDIO with red RECORDING lamp, LIQUOR, TAPE ROOM, HOLLOW CUTS, SMOKEHOUSE, MT ZION CHURCH). Night: clock starts 22:40, sky {6,5,13} and {8,4,12}, {2,2,8} at night; `night_dim` 142 in `C()` dims every recorded vertex colour cold (55% red, 50% green, 70% blue). Ground props in world.c replaced: dead streetlamps, burnt-out sedan, dumpster, trash bags, cracked payphone, wrecked van, chained gate. Bottom phone map redrawn in dark purple-grey instead of green; "NO JOB" reads "THE STREETS ARE QUIET".
- Boot (`main.c`): no ICW intro/menu; a "MEMPHIS SIGIL / THE HOLLOW / LOADING THE BLOCK..." card draws on the bottom screen at once, then `world_run(sub, C_JOE)` in a loop. Pause menu cut to RESUME, SAVE GAME, QUIT TO TITLE.
- Seen in headless DeSmuME (`/tmp/venv` py-desmume + extracted libglib/libGL): frame 130 title card, frame 170 the night street (dark sky, dim street, player walking), walk with UP/RIGHT, talk to DEACON (lines type out, archetype greeting, reply), Crypt Studio door prompt with title + description + "B: BACK". Probing ROMs: /tmp/t_door and /tmp/t_talk with `WORLD_START_PX/PZ` and `WORLD_START_TALK 0`.
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real pad, more than a few steps walked; districts 1-3 not walked in the emulator; the Crypt Studio is not yet linked to the `ds/engine/sigil` music engine; car travel and the save slot picker are not wired for the new districts. NOT DONE: linking the studio to the music part, interiors, story.

## 2026-12-22 - Freebuff - WP-7.163: Tony Soprano Pro Skater DS - solid building signs and wall rides on building walls

- Owner: "on Tony Soprano pro skater some of the signs on the buildings flash on and off and have like little lines going through them as they disappear and reappear and I also noticed that the walls of buildings dont allow you to wall ride I want to be able to do wall rides".
- Signs: the DS Z-buffer (`glFlush(0)`) is linear between the near and far planes; far 180 GL units at SC 0.16 is 1,125 m, a 3.4 cm depth step, against signs 1-2 cm in front of their boards, so they z-fought on every camera move. `main.c` far plane is now 24 GL units (150 m, still past the 104 m skyline) = 4.6 mm step. Sign layers spread in `skate3d.c`: `landmark_body` sign texts -0.42/-0.43/-0.37; `level_dress` facade boards on z1..z4 (4 cm steps) with text at `tz` 6-10 cm in front, deck railing moved from `AZ - 0.40` to `AZ - 0.62` (posts and bar in `build_park`, deck pool to `AZ - 0.72`), level 3 dumpsters to `x = -31.5 + i*7`; `geo_mall` xb 14.54 / xw 14.50 / accent `xw - 0.05` / sign letters +-14.40 / FOOD COURT at z -18.95; `geo_prison` text `-D2 + 0.52`; `geo_leather` curtains 13.96 and stage text 13.90; `geo_club` wainscot -6.44, text -6.31; `geo_pork` brick 0.06, glass 0.27/0.30, meats 0.32..0.39, text 0.38.
- Wall rides: `wr_face(x, z, y)` picks the nearest face of a solid `XBox` (not a floor) or `Obst` at least 1 m long with `h >= y + 0.7` within `WALL_REACH` 0.85 m (normal, `wr_c`, tangent `wr_tx/tz`, `wr_yaw`, `wr_hit`), skipping faces whose ride direction runs into another solid. Box-face lock before `sx = nx; sz = nz;`: `air && !vert && sy > 0.35 && (spd > 0.04 || hit) && X` snaps to the face at `WALL_GAP` 0.36 m, `wr_t = 30`, `wr_box = 1`, faces the wall, `spin = 0`, pays WALLRIDE 250, clears `natas_done` (X spins NATAS, B kicks WALLIE); the ride ends when the probe behind the skater is no longer `wr_hit`, the next 0.41 m along the face is solid, or the timer ends. The far wall (facade) ride also locks on the deck edge (`AZ - 1.3`) and ground line (`AZ - 2.2`) of the original, cinema and leather levels. Side wall ride unchanged (`wr_box = 0`).
- Verified: BlocksDS build 0 errors; release `glorified_crew.nds` 953,732 B md5 `b6eebbf5c9099393fa3216137973d1f7`, verify ok (SKCF, SKPK, SKLV, SKCH, SKLM, ASET, MUSC 13 songs); N64 `glorified_crew.z64` unchanged 2,101,248 B md5 `42ffb07a1f3ae09b90afdf8803440221`. Headless DeSmuME debug probes (`-DSK_DBG`, `ds/tools/skatebot.py`): level 0 deck facade ollie + hold X -> `wr_t 30, wr_box 0, wr_yaw 90`, +250 pts, rides along the facade at z 32.70; pressed at the mall storefront (spd 0.025, hit 1) -> `wr_t 30, wr_box 1, wr_hit 203, yaw 0`, x 14.34 -> 14.24, rides along z; food court back wall `wr_hit 206`; 1.0 m planter ignored; side wall ride still `wr_t > 0`; concave corner gives no lock. Frame shots: level 0 spawn/mid/deck/corner, Satriale's, Bada Bing, Barone Sanitation, mall storefronts, cinema screen and back wall, Leather and Lace stage: signs single and solid. Release ROM boots through the North Caldwell cutscene into play (spawn, push, ollie). Host tests: `test_fixes`, `test_knowledge`, `test_tasks`, `test_docs`, `test_rom_markers`, `test_build_stamp`, `test_readme`, `test_skate_thps`, `test_skate_pro`, `test_skate64` pass; `test_skate_levels` 77 passed, 1 known failure (N64 template ROM older than its source). NOT VERIFIED: real hardware (RG DS Plus, DraStic), sound by ear, feel by hand; sign flicker in motion on hardware.
- ROM pack `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` updated with the new NDS ROM and README; fix register, knowledge, fixes doc, game page, task board and editor bundle updated.

## 2026-12-22 - Freebuff - Memphis Sigil ROM name fix

- Owner: "it got mistakenly renamed hollow chorus by the AI at some point I never asked for that. it's in the rom files".
- Cause: `ds/tools/build_hollow.js` set the DS banner to `MEMPHIS SIGIL\nHollow Chorus` and wrote the artifact as `ds/artifacts/hollow/hollow_chorus.nds`; the ROM packs shipped it as `Hollow Chorus.nds` / `hollow_chorus.nds`.
- Fix: every Memphis Sigil ROM banner is now `MEMPHIS SIGIL\nNotareal Game Studios` (the in-game title in `ds/engine/sigil/source/main.c` was already `MEMPHIS SIGIL`). Renamed `ds/artifacts/hollow/hollow_chorus.nds` to `ds/artifacts/memphis_sigil/memphis_sigil.nds`, both `downloads/ROMs_2026-12-1x/roms/NDS/Hollow Chorus.nds` to `Memphis Sigil.nds`, and the DS entry inside all 15 download/release zips (`Memphis Sigil.nds`, and `NR_ROMS/Nintendo_DS/memphis_sigil.nds` in the two release zips). README lists, checksums and `ds/audit` notes updated: 333,188 B `2010e882`, 330,108 B `96255bf7`. `ds/tools/build_hollow.js` now writes the new name and banner. `docs/audit/PROTECTED.md` lists Memphis Sigil and Hollow Chorus as two names.
- Left as they were: the separate monster-collection RPG `ds/engine/monrpg` (Hollow Chorus, DS/GBA/N64) and the in-game "The Hollow" layer inside Memphis Sigil.
- Checks: `node ds/tools/build_hollow.js /tmp/test_sigil_build.nds` reproduces the artifact byte for byte (`2010e882`); every loose Sigil ROM and zip entry banner reads `MEMPHIS SIGIL / Notareal Game Studios` with no "Hollow Chorus" string; all 15 zips pass `testzip`; `node ds/tests/test_sigil.js` 56 passed.
- NOT VERIFIED: the ROM was file-checked only; it was not booted on the handheld or in an emulator.

## 2026-12-22 - Freebuff - FB-1: Friendship Bracelets new DS engine base - NOTAREAL logo and title, Friendship Square in 3D, follow camera

- Owner: attached `docs/FRIENDSHIP_BRACELETS_PLAN.md` ("this is the work that needs started on next"). FB-1..FB-10 were added to `docs/plan/tasks.json` (phase 8, freebuff, `tools/gen_taskboard.js` phase-8 heading) and FB-1 claimed in the earlier commit of this session. WP-7.163 (Tony Soprano signs/wall rides) was finished by a parallel commit on main in this session (ad20ce19) and was not touched here.
- Done: new engine `ds/engine/friendship` (BlocksDS, `ds/engine/arm7/arm7_minimal.elf`, 237,444 B ROM md5 `426dab8b54287383b01af251b23d5dcb` = `ds/artifacts/friendship_bracelets/friendship_bracelets.nds`). Built from ICW code: `source/body.c` (ICW `wrestler.c`), `ui.c`, `snd.c`, `face_light.h` copied; `gfx.c` (display-list recorder/pools, texture loaders, sfx), `chars.c` (painted faces, player and Maya looks), `world.c` (Friendship Square, follow camera, HUD, pause), `main.c` (logo, title, loop) and `fb.h` written for FB.
  - Boot: the NOTAREAL studio mark fades up on the bottom screen over the live 3D square for 24 frames (0.4 s on hardware; A/START/touch skips after 2 frames), then the title card (bead row, FRIENDSHIP / BRACELETS, NOTAREAL GAME STUDIO PRESENTS, controls, FB-1 BASE - FRIENDSHIP SQUARE) over the orbiting attract camera; A/START starts the game.
  - Square: 65 x 65 m plot. Names come from `ds/kit/nrlife_data.js` through `ds/tools/build_friendship.js` -> `source/fs_square_data.h` (district "Friendship Square", Maya Flores, Sunny Side Cafe -30..-14 / -30..-20, Town Hall & Stage 6..28 / -32..-20, Your Bedroom Workshop -30..-14 / 18..28). Grass with paved paths cut out, fountain at (0,6), 5 benches, 11 lamps, 22 trees, 4 striped market stalls, event stage, bus shelter and sign, bulletin board, planters, cafe terrace tables, boundary hedges, welcome arch "FRIENDSHIP SQUARE" at z=31.7 with `fs_arch_bin` banner on both faces; storefront maps `fs_cafe/fs_hall/fs_workshop_bin` from `ds/engine/friendship/tools/gen_square_signs.py` (PIL default font). Ground and props are recorded once into four quadrant display lists, 3 building lists and the arch list: 21,532 of 24,000 words in `town_geom_pool`; characters use 6,771 of 60,000 in `char_pool`; BSS ends 0x020ab558.
  - Player: walk 0.05 m/frame, R run 0.095, LEFT/RIGHT turn 2.2 deg per loop, follow camera 7.5 m back, 4.8 m up, looking 4 m ahead, pulled in along the ray from the player at the first solid. Maya at (-10.5,-7) turns toward the player inside 3.2 m. Prompts for the three doors, Maya, the south gate and the east road. Bottom screen: minimap, day/time, zone, prompt box, controls; START opens PAUSED (RESUME / BACK TO TITLE).
  - ROM data entries used: `docs/research/transformers/OPEN_WORLD_DATA.md` items 1-4 (static display lists, only matrices move per frame; 16-bit vertex range) and the ICW town movement/camera values in `ds/icw_source/source/world.c` (walk/run, camera 7.5 m / 4.8 m, 4 m look-ahead, 2.2 deg turn, pull-in rule); the numbers were not measured on hardware.
- Fixes during bring-up: (1) `build_friendship.js` wrote `-30f` for integer floats (invalid suffix) -> now `.0f`, and it passes `WONDERFUL_TOOLCHAIN` to make; (2) `town_geom_pool` 16,000 words overflowed (the fourth quadrant fell back to the 1-word empty list) and headless DeSmuME segfaulted at the first glCallList burst -> pool 24,000 words, 21,532 used; (3) the arch was recorded in world coordinates, its z above 32 m overflowed v16 at SC=0.25 and wrapped to -32 m as brown sheets across the square -> recorded around ARCH_Z 31.7, drawn translated, only when its centre is 4.2 m in front of the camera; (4) the camera now pulls in by sampling the ray back from the player (it used to rest inside a market stall) and stays north of the arch; the gate is solid for the player until FB-7. Entries in `ds/kit/nrknowledge.js` and `ds/kit/nrfixes.js`.
- Verified (headless DeSmuME via `ds/tools/dsrun.py` and new `ds/tools/fb_tour.py`): no keys: frame 20 still in startup (clear colour), logo bright at frames 40 and 80, title card at frame 120 (`screens/fb1_01_title.png`); full tour: 4,861 emulated frames in 110 s wall, no crash, every checkpoint reached: 02 fountain plaza, 03 plaza looking south at the arch, 04 Maya ("MAYA FLORES / TALK OPENS IN FB-4"), 05 park and cafe front, 06 Sunny Side Cafe door ("CAFE OPENS IN FB-5"), 07 Town Hall door ("STAGE EVENTS OPEN IN FB-7"), 08 stage and hall, 09 market aisle ("OUTDOOR MARKET"), 10 bus stop ("BUS STOP"), 11 east road ("BEAD BOULEVARD OPENS IN FB-5"), 12 welcome arch, 13 south gate ("BOARDWALK OPENS IN FB-7"), 15 pause menu, 16 BACK TO TITLE, 17 logo again. Shots `ds/artifacts/friendship_bracelets/screens/fb1_*.png` (18 files). Clean rebuild (`rm -rf build && make`) reproduces md5 `426dab8b54287383b01af251b23d5dcb`; `node ds/tools/build_friendship.js --build` writes the header, builds and copies the ROM to artifacts. Two compiler warnings remain, both in code copied from ICW (`snd.c:20` misleading indentation, `body.c:385` const qualifier).
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real pad or touch, frame rate on hardware. In headless DeSmuME the game loop advances about 0.7 iterations per emulated 60 Hz frame (the software rasteriser stalls glCallList), so game time and emulated frames are not 1:1; the title is up by frame 120 because LOGO_FRAMES is 24. The arch is not drawn within about 4 m of the camera (it pops out as the camera gets close).
- Next task: FB-2 (character creator + versioned save with backup copy): start with the creator fields and a versioned save block with a backup copy on the new engine.

## 2026-12-22 - Freebuff - WP-7.162: ICW boot cutscene, NOTAREAL mark back on the splash screen and title logo before the save-slot menu

- Owner: "you took the not a real game studio completely off the beginning of the first flash screen, and before you get to the save state options you should create a cinematic wrestling cut scene that shows off the wrestling the 3D world and the mini games at the arcade before going back to in ring action where a title logo screen fades in before you see the save state menu".
- Cause: WP-7.149 had removed the `intro_pending` attract loop, so `intro.c`, the studio logo and the belt art were dropped and the ROM booted straight to the save-slot picker. Re-adding `intro.c` with the 49,664 B `studio_logop_bin` needed about 47 KB of EWRAM (the region ends at 0x02380000).
- Fix: `main.c` calls `intro_run(sub)` before `slot_picker()` (test builds still skip it). New `intro.c`: NOTAREAL GAME STUDIO mark fading up on the top screen (`blit_dim`); ACT 1 in the ring (walk in, tie up, shove, clothesline, lift, throw); a 3D Lakewood street shot (`world.c` `town_intro_begin` / `town_intro_draw` / `town_intro_end`: arena, Holo Hits, walking wrestler, town NPCs, bottom card); the VIPER BROS, DIRT ROAD BRAWLER and AIR HOCKEY attract screens from Holo Hits (`arcade.c` `arcade_demo_begin` / `arcade_demo_draw` / `arcade_demo_end`); ACT 2 back in the ring (two-screen fall, cover, count 1-2-3); the ICW belt title logo (`belt_world_bin` + INDIE PROMOTION / INTERNATIONAL CHAMPIONS WRESTLING / NOTAREAL GAME STUDIO) fading in on the bottom screen over the orbiting arena; then the save-slot menu. A, START or touch skips straight to the slots; picking a slot still goes straight to the MATCH / STORY / CREATE / EXPLORE menu. EWRAM room: `menu_0.bin` (98,304 B) converted to paletted `data/menu_0p.bin` (49,664 B) by `tools/gen_ui_pal.py` and drawn with `blit_pal8`; BSS now ends 0x0237f940 (1,728 B spare).
- Verified (headless DeSmuME): frame 120 is the studio mark; ring, Lakewood town, VIPER BROS, DIRT ROAD BRAWLER, AIR HOCKEY, two-screen fall with count 1-2-3, the title logo fade (near black 1660, dim 1676, full 1692), slot picker at 2120. A at 100 -> slot picker by 160; slot 1 opens the menu by 300 with no cutscene replay; START during the town reaches the slots by 900; EXPLORE opens Lakewood and MATCH runs Steve vs Viper after the cutscene. Shots `ds/artifacts/icw_wrestling/screens/icw_boot_*.png`. Release ROM 2,268,548 B md5 `95585abad90d73d062dbd5afab7b0faf`; pack `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 8,694,972 B md5 `b4d8870d23735d2f5bc9a90493bd6354`. NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play, the cutscene at full length on hardware.

## 2026-12-21 - Freebuff - WP-7.161: ICW Palomino private dance - Ronda's face, texture/palette exhaustion and the bikini/topless outfit

- Owner: "when I went to the strip club and got a dance I encountered several problems for one Rhonda's face was jumbled and red ... the top screen went blue half way through the dance ... she had like some weird leotard on".
- Face: `cast.c` C_SLOT9 MANY, C_SLOT10 TAMMI, C_SLOT11 CORY and C_SLOT12 RONDA use 64x64 painted faces (4,608 B) without `.face64 = 1`, so `look_new()` loaded them as 128x128 and read 12 KB past the array; added `.face64 = 1` to all four.
- Blue top screen: DS texture palette RAM (16 KB = 32 palettes) ran out in a normal session; a debug counter showed `palfail 13` and `texfail 12` when every look was loaded, and the emulator broke when the dance started on that state. Fix: `main.c` maps `VRAM_G_TEX_PALETTE_SLOT1` (second palette bank, 32 KB total; palettes 13 -> 0 failed); `caw.c npc_look_p` uploads town faces at 32x32 (1 KB, was 4 KB; 36 KB freed; textures 12 -> 0 failed); `arena.c` pool 190,000 -> 200,000 words (189,897 used with every look loaded). Not reproduced on hardware; the resource failures are now zero.
- Outfit: `Look.club`; `wrestler.c` `build_parts()` draws a bikini (bare legs/feet/shoulders, pelvis in pants colour, bust in accent colour), `build_club_look()` bakes it and swaps only the torso list for topless; `rooms.c club_look()` caches it per dancer; the club dance and the home dance go topless at the third move with a message ("She slips her top off and drops it by the pole." / "tosses it on the bed."), both dancers in a double dance.
- Verified (headless DeSmuME): SCENE_TEST=3 and SCENE_TEST=6 builds plus a build with Lakewood's 7 cast looks and the 12 town looks preloaded: normal face, bikini at 1/6, topless from 3/6, top screen drawn for the whole run, no crash; all-looks stress build 0 failed uploads. Shots `ds/artifacts/icw_wrestling/screens/icw_lap_ronda_bikini.png`, `icw_lap_ronda_topless.png`. Release ROM 2,259,332 B md5 `7562f51d1b9387ccefc279157fee0336` boots to the slot picker at frame 120. ROM pack `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` updated; tasks/board, fixes doc, fix register, knowledge updated. NOT VERIFIED: RG DS Plus, DraStic, the owner's blue-screen hardware, sound, real-pad play.

## 2026-12-20 - Freebuff - WP-7.160: Tony Soprano movement/gameplay improvements 3-14 from the movement review

- Owner: "skip 1,2, and execute the rest of the improvements" and clarified this meant the suggestions in `docs/TONY_SOPRANO_MOVEMENT_REVIEW.md` for Tony Soprano Pro Skater. Suggestions 1 (touch specials) and 2 (coach cards) were skipped; suggestions 3-14 were done.
- DS engine (`skate3d.c`): UP push (+0.006 * push power to cap); crouch charge (hold B up to 30 frames, release adds up to +0.020 pop for ollie/manual ollie/flat flip); air UP/DOWN attitude, UP level toward round, R level-out once per air; double-tap LEFT/RIGHT 6-frame 180 (yaw only, no spin points); B release at generic ramp/wedge launch adds `pop*0.55`; camera no ground turn at rest, smoothed speed distance, slow air lag, big-air lift/pull-back/aim tilt; spine and hip transfers with R and landing payment; switch stance on odd half turns and nollie, +10% switch bonus, SWITCH ninth stat and tighter switch landing softened by the stat; bail chain 22 tumble + 20 lie + 15..35 get-up by air time with staged drawing; manual bleed 0.0008/frame, rail bleed 0.9992/frame, grind pop 0.16, revert 0.96x, tight 0.9 m fresh rail press vs 3.4 m held X; save v3 62 B with nine 3-bit stats, magic 0x53505355, V2/V1/old converters; stats screen nine rows; move pages updated.
- SKCF movement fields U(18), U(19), U(36..51) stored by `buildDSSkate`, read by `load_cfg`, defaults equal old constants; editor rows DS movement and DS air/bail added; `docs/TONY_SOPRANO_MOVEMENT_REVIEW.md` status updated; plan, games page, fixes doc, fix register and knowledge updated.
- N64 (`skate64.c`): same movement rules ported and tested on the PC rule harness (41 checks), including UP push, crouch charge, level-out, double-tap 180, switch bonus, bail chain, transfer payment, manual bleed. The N64 107-name book, eight stats/save layout and four landing clips are NOT ported. No libdragon toolchain here, so the N64 engine binary/template was not rebuilt.
- Verified: BlocksDS `make -C ds/engine/skate3d` 0 errors; release `build_soprano.js` DS 950,660 B md5 `7e064987e45c7aaf37075853a6eb5b93` (verify ok, MUSC 13 songs), N64 2,101,248 B md5 `42ffb07a1f3ae09b90afdf8803440221` (new data block, old engine binary). Headless DeSmuME probe (`-DSK_QUICK -DSK_DBG`): UP push 0.0425 -> 0.0725 in 5 frames; crouch 2 vs 30 frames vy 0.1931 vs 0.2100; manual 0.150 -> 0.126 in 30; double-tap LEFT yaw delta +40, spin -19.5; switch landing sw=1; high-fall bail 77 frames / getup 35; spine transfer 200 pts; camera camyaw 0 at rest. Host tests: `test_skate_thps` 41/41, `test_skate_pro` 24/24, `test_skate64` 6/6, `test_skate_template` 79/79, `test_docs`, `test_fixes`, `test_knowledge`, `test_readme`, `test_rom_markers` pass; `test_skate_levels` 73 passed, 1 expected fail (N64 template older than its edited source).
- Editor bundle `ds/dist/notareal_studio.html` rebuilt from the changed kit/editor sources; `ds/launcher/studio.html` and the inlined page in `ds/launcher/desktop/launcher.cjs` refreshed (`test_build_stamp` 14/0). Release ROM heads through the splash and pool intro at frame 450. ROM pack `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` repacked (8,649,997 B md5 `a2e95ebb`); NOT VERIFIED: real hardware (RG DS Plus, DraStic), sound by ear, feel by hand, save v3 migration on cartridge with a real old save, N64 ROM does not contain the new N64 engine source.

## 2026-12-20 - Freebuff - WP-7.159: remove the bass-only track from the Tony Soprano DS soundtrack

- Owner: "also on Tony Soprano Pro Skater there's this track that's just like drums only or bass only that was supposed to be taken out and it looks like you put it back in the game at some point".
- Found: `ds/tools/tony_soundtrack.musc` (the ten songs restored on 11 December from commit `4fb7ca3`) held song 9 = Primus "My Name Is Mud", a single fretless-bass track: 572 bass events in 149.7 s and no kick, snare, hat, clap, lead or pad events. It was put in on 7 December (`86f50d5f`) in place of the mistaken second Jerry (also bass only), so the 11 December restore of the ten-song MUSC brought a bass-only track back after the 10 December composed songs. All 14 songs in the ROM were checked: only song 9 was one instrument alone.
- Fix: rewrote `ds/tools/tony_soundtrack.musc` without song 9 (nine full songs, 38,532 B, md5 `7859ec8a62a2b479975e7246988f7a30`). `ds/kit/nrmidi.js` gains `songVoices`, `isBare` and `stripBare`: a song with one instrument alone (bass only, drums only...), drums with no melody, or melody with no drums is dropped. `ds/tools/build_soprano.js` runs `stripBare` on the base soundtrack, the four extra MIDIs and a `--music` folder, and logs any dropped song. The four extra songs (06929, 12463, 12976, 31342) stay: each has kick, snare, bass and lead.
- Rebuilt: `node ds/tools/build_soprano.js` DS `glorified_crew.nds` 947,588 B md5 `ad9790c9d04264a5b2ecf104abf2f6de`, data 62,352/65,536, verify ok, MUSC 45,440 B with 13 songs (no bare track); N64 `glorified_crew.z64` unchanged 2,101,248 B md5 `5d95c20bc59aa7a2dc4e06dce28fb2f7`. ROM pack `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 8,679,953 B md5 `30008e6f` (unzip -t clean, ROM inside matches), `downloads/README.md`, the pack's `README.txt`, `ds/docs/TONY_SOPRANO_SKATER_FIXES.md`, the plan, the games page, fix register, knowledge, `docs/plan/tasks.json`, `docs/TASKBOARD.md` (200 WPs) and `ds/tests/test_skate_levels.js` updated.
- Checks: `build_soprano.js` verify ok on both ROMs, MUSC scan 13 songs none bare, `test_skate_levels`, `test_docs`, `test_readme`, `test_fixes`, `test_rom_markers`, `test_build_stamp`. NOT VERIFIED: sound by ear (the emulator has no audio here; checked by decoding the MUSC events); RG DS Plus, DraStic, real hardware.

## 2026-12-19 - Freebuff - WP-7.158: Tony Soprano Pro Skater movement and gameplay gaps against THPS and the Tony Hawk DS ROMs

- Owner: "find ways to improve Tony Soprano pro skater as far as movement and gameplay in comparison to Tony hawk Pro Skater, and the Tony hawk DS ROMs".
- New note `docs/TONY_SOPRANO_MOVEMENT_REVIEW.md`. Sources: `docs/THPS_REFERENCE.md`, `docs/research/DS_BODY_AND_LANDING_DATA.md`, `docs/research/sk8land/README.md` + `MOVES_AND_RIG.md` (Proving Ground measured), the Proving Ground DS guide (GameFAQs 52441), THPS2 DC/GBA manual notes, and the code `skate3d.c`, `nrkit.js` buildDSSkate, `nrarcade.js` Sk3, `editor_templates.js`, `skate64.c` (spot check). No engine code or ROM changed.
- Already matches: top speed 0.152, ollie 0.101 and gravity 0.0058, turn 1.76 deg/frame, spin base 9 flat / 6 vert, spin never bails and 132 deg past a half still pays, spin multipliers and FS/BS names, four landing clips, three balance meters, eight stats, the 107-trick book counts, revert, combo/repeat/perfect rules, special meter, time-up waits for the landing.
- Ranked gaps: (1) touch specials in `skate_game()` have NO `special >= 100` gate and no cost, so tapping the lower screen gives free points (also plan step 3 tap icon not built); (2) `COACH[7]` SKCH cards are loaded and never drawn although the editor says the DS bottom screen shows all seven; (3) the move page prints `UP PUSH, ROLL FASTER` but UP adds no speed (auto-roll, DOWN brakes); (4) crouch time is not stored, so a longer crouch does not ollie higher (THPS2 DC manual, THPS1/Sk8land manuals); (5) no air UP/DOWN attitude or R level out (THPS1 guide, Sk8land); (6) no double-tap LEFT/RIGHT 180 (Sk8land); (7) B release at the lip adds height only on quarter pipes, not the generic ramp or wedge launch; (8) camera open rules: turns at rest, no air slerp (air CAM_LAG rows unused), fixed distance, no big-air lift/pull-back/down tilt; (9) spine/hip transfer only add a trick name (PG DS guide: R in the air on a spine/hip); (10) no switch stance or SWITCH stat; (11) bail is one fixed 75-frame tumble, not a chain; (12) manual still accelerates to top speed (GBA THPS2 guide says manuals slow you), rails freeze speed and lock from 3.4 m; (13) the DS SKCF takes only maxSpeed/ollie/gravity of the editor's 10 feel fields, the rest is hard-coded; (14) N64 engine lacks the DS rules. Deliberate differences listed so they are not "fixed": ramp momentum kept (owner asked), vert lip 0.80*spd, 20 deg/frame spin build, looser landing, wide grind snap, solo only.
- NOT VERIFIED: nothing was built, booted or played for this note; it is a code and reference reading. No ROM or zip rebuilt.

## 2026-12-19 - Freebuff - WP-7.157: ICW Palomino private dance made findable and clear

- Owner: "I still wasn't able to get a dance at the palomino".
- Cause found in code: the $40 dance worked, but its marker at (2.4, 3.6) was an empty patch of floor with no visible door; the picker said only LEFT/RIGHT: WHO with RONDA first; pressing A with under $40 just beeped; Mariah's in-club line promised "Buy me a drink and you get a dance" although the bar only sells beer to the player; her street reply to "I CAME TO SEE YOU DANCE" did not say to go inside.
- Fix (`rooms.c`, `town_data.h`): `P_PAL` builds a red velvet curtain with a dark opening, gold valance, pink sign and runner on the back wall right of the door; `U_LAP` moves to (2.4, 4.2) at the curtain and its prompt names RONDA and MARIAH; the picker draws RONDA and MARIAH as named tabs (lit = chosen) and `LEFT/RIGHT: SWAP`; a wallet under $40 shows `A: PAY (NEED $X MORE)` and A writes `NOT ENOUGH CASH. YOU NEED $X MORE.` in red; the stage tip screen, RONDA, MARIAH in the club and MARIAH in the street all point to the red curtain; the drink line is gone.
- Seen in headless DeSmuME (ROOM_TEST=13 test build): the curtain is on the top screen right of the door; walking right shows THE PRIVATE ROOM; A opens the picker with RONDA lit and MARIAH listed; RIGHT swaps to MARIAH; A pays $40 ($120 -> $80) and starts LAP DANCE MARIAH; a temporary money=10 build showed `A: PAY (NEED $30 MORE)` and `NOT ENOUGH CASH. YOU NEED $30 MORE.`. Release ROM 2,258,308 B md5 `382eb2f5ecc839c9800fd37a665e1483` boots to the slot picker at frame 120. Shots `ds/artifacts/icw_wrestling/screens/icw_palomino_curtain.png`, `icw_palomino_picker.png`, `icw_palomino_need_cash.png`, `icw_lap_mariah.png`. NOT VERIFIED: the owner's RG DS Plus/DraStic, walking into the Palomino from the street in a normal game, sound, real-pad play; which step failed on the owner's handheld is not known for certain.
- Build: release ROM 2,258,308 B md5 `382eb2f5ecc839c9800fd37a665e1483`; zip 8,680,616 B md5 `7e3f1a0443fb7b22fbea2e41acb05b5f` (unzip -t clean, ROM inside matches).

## 2026-12-19 - Freebuff - WP-7.156: ICW Viper story mode, and the Mariah/Palomino talk fixes

- Owner: "viper needs his own storyline" (the plot notes) and "when I drove to the strip club in explore mode I talked to Mariah and my top screen turned to Blue making the game unplayable".
- Viper story mode (`ds/icw_source/source/story_viper.h` new; `story.c`, `main.c`, `caw.c`, `icw.h`): VIPER is the tenth story in the picker and has his own save slot (slot 8, packed into the high byte of the save's `prog[0]`/`align[0]`, so `SaveData` stays 456 B and old saves still load). Eight chapters from the owner's plot plus an epilogue: 1 FIVE FINGER DISCOUNT (Quick Mart tire gauges, singles vs Austin), 2 COPPER AND CLEANERS (the Thief took the copper wire and the cleaners first, No Disqualification vs the Thief), 3 THE BURN RATE (lavish life, dancers and powder, spending faster than he earns, cage vs Danny), 4 THE DOOR (he locks his girlfriend in his flat; a week without snacks and she runs, Last Man Standing vs Joe), 5 DR. VANE WILL SEE YOU NOW (he starts seeing Dr. Vane, No DQ vs Michelle), 6 WANTED IN PONYVILLE (she escaped, the police are looking for him, Last Man Standing vs Monte), 7 THE LAST SCORE (cage vs the Thief), 8 THE LAST DOLLAR (World Title on the line vs Steve, No Disqualification), epilogue THE MORNING AFTER. `OP_MATCH` now carries the stipulation in its `b` field (`K_MATCHT`) and sets `match_type` before `match_run`. The world escape message for Viper's locked partner now reads THE POLICE ARE LOOKING FOR VIPER.
- Mariah blue top screen: **not reproduced** in headless DeSmuME on the release ROM. Ran as VIPER through slot 1 -> EXPLORE -> drive to Ponyville -> THE PALOMINO -> room -> talk to Mariah (also street talk, date, TALK ABOUT US), and the test builds (WORLD_START_TALK=2, SCENE_TEST=3 lap dance with Mariah, ROOM_TEST=13): the top screen rendered every time. Fixed the defects found in that path: `world.c` `talk_buf` was 120 B and the EXT_INTRO reply is 114 + name chars, so a 6+ character name wrote past it into `who_player`; `talk_buf` is now 200 B and every reply uses `snprintf`; the hub row label uses `snprintf`; `caw.c` clamps the town-look eye colour (Mariah's look asks for eyes 5 and `EYES` has 0..4, so her face read past the table and painted a red iris).
- Seen in headless DeSmuME: release ROM picker shows the 10 stories with VIPER; VIPER -> CHAPTER 1 FIVE FINGER DISCOUNT card, Viper/Cliff/Austin scenes, HEEL -1 branch, goal card in Lakewood with the goal text. Test build `-DSTORY_START=1`: CHAPTER 2 COPPER AND CLEANERS and the goal "Tonight is No Disqualification against the Thief". NOT SEEN: finishing any Viper match or chapters 3-8 and the epilogue in the emulator, the slot 8 save round trip on hardware, RG DS Plus, DraStic, sound by ear, real-pad play; the blue top screen on the owner's handheld is still unexplained.
- Build: `ds/artifacts/icw_wrestling/icw_wrestling.nds` 2,258,308 B md5 `4551d4a9e976e6c2052ec8437b54cd89`; all-ROMs zip 8,677,892 B md5 `dd51d1460c6fe4671fc204aeac2b50f8` (unzip -t clean, ROM inside matches).

## 2026-12-19 - Freebuff - WP-7.155: Tony Soprano DS unlocks did not show after five levels with Paulie

- Owner: "also I played through all five levels with Paulie and the game doesn't show me any unlocked levels so I don't know if that's working".
- Cause: `levels_open()` (`ds/engine/skate3d/source/skate3d.c`) was a strict chain: level 6 (Mountain Trail) needed
  `sk_has5(1)` (Junior) before `sk_has5(2)` (Paulie) counted, so five levels with Paulie set his 5 bits in the save
  but nothing opened. The results screen only said NEW LEVEL UNLOCKED! when something opened and gave no progress
  otherwise, and the skater row of the title menu showed no progress.
- Fix: each unlockable skater now opens his own level: level 6 needs Paulie, Chris or Vito; level 7 Chris or Vito;
  level 8 Vito; level 5 any of the four (the level list is a prefix, so Mountain Trail is selectable straight after
  the mall). Adriana and Feech still need all four. `sk_n5()` counts the skater's finished levels and `SK_OPENS[5]`
  names each skater's level. The results line now names the level that just opened (`NEW LEVEL: MOUNTAIN TRAIL!`) and,
  when nothing opens yet, shows `PAULIE 4/5 - 5/5 OPENS MOUNTAIN TRAIL`; the skater row hint shows `PAULIE 5/5 -
  MOUNTAIN TRAIL OPEN!` (or the 4/5 progress). An existing save with Paulie's five levels unlocks Mountain Trail as
  soon as the new ROM runs. Debug boot `-DSK_UNLOCK_TEST=n` added beside `SK_TEST_LVL` for probes.
- Seen in headless DeSmuME (test builds): with Paulie 5/5 and no Junior, the menu listed and started LEVEL 7: MOUNTAIN
  TRAIL (the old chain stopped at level 5) and the skater row showed PAULIE 5/5 - MOUNTAIN TRAIL OPEN!; a Paulie run
  ending the mall level from 4/5 showed NEW LEVEL: MOUNTAIN TRAIL! on the results screen; from 3/5 it showed PAULIE
  4/5 - 5/5 OPENS MOUNTAIN TRAIL; the release ROM boots, opens a new save in SLOT 1 and plays level 1. Shot
  `ds/artifacts/tony_soprano_pro_skater/screens/tony_unlock_paulie.png` (left: the menu, right: the results).
- Build: template 947,588 B md5 `49a7af6d022f9289e4fba47dc143ab2d`; release ROM 947,588 B md5
  `4b0ebfb70258a3bf690d3b0efdcf6b05` (data 64,656/65,536, verify ok); all-ROMs zip 8,675,085 B md5
  `722bc68038d118be11ac52ef7c8edbbf` (unzip -t clean, ROM inside matches). NOT VERIFIED: RG DS Plus, DraStic, sound by
  ear, real-pad play, a full hand-played run of the five levels and after; N64 build unchanged.

## 2026-12-19 - Freebuff - WP-7.154: Tony Soprano DS faces after level 1 (all crew missed faces except Tony and Chris)

- Owner: "so it seems that you forgot to put everyone's faces on except for Tony and Chris".
- Cause: `npc_look_p()` (`ds/engine/skate3d/source/caw.c`) painted and uploaded a new 64x64 paletted NPC face
  texture on every call, and `set_sk_look()` rebuilds every NPC look (4 dancers, 3 guards, 4 patrons, 5 leathermen,
  2 lifters, SUV Chris) at each title/level change and each cut scene. Each rebuild leaked about 19 x 4 KB textures
  and 19 x 512 B palettes; the DS texture banks A/B/D (384 KB) and texture palette bank F (16 KB) filled up during
  the first level, so the cut scene face maps loaded later (Junior on level 2, Paulie on 3, Vito on 4, then Adriana and
  Feech and the new-level owners) failed `glTexImage2D` and those heads had no face. Tony (0) and Chris (3) were
  loaded by the first cut scene, so only they worked. Earlier probes missed it because they booted straight into one
  cut scene instead of playing level 1 first.
- Fix (`ds/engine/skate3d/source/caw.c`): cache painted NPC face textures by their six face options (sex, skin, hair,
  hair colour, eyes, beard) in `npc_face_cache[64]`; a repeated look reuses the texture id, so the texture and
  palette RAM stay flat (16 unique NPC faces = 64 KB + 16 palettes; with all 7 crew face maps at 32 KB each and the
  base textures the total is about 340 KB of 384 KB). Rebuilt engine template `ds/engine/skate3d/nr_skate3d.nds`
  946,564 B md5 `6662dd9f179f86413a84a3beeffd4e6e`; release ROM `glorified_crew.nds` 946,564 B md5
  `9465efad53799324d10d332984d897bf` (data 64,656/65,536, verify ok).
- Seen in headless DeSmuME: a 4x load test (4 level loads before the level 2 cut scene) on the old engine showed
  Junior's head as a blank pale blob, the fixed engine showed his face and glasses; loading every one of the 7 crew
  faces after that still drew Vito's cut scene with faces. On the release ROM a real play flow (level 1, END RUN,
  level 2, END RUN, level 3) showed Junior with a face at Satriale's and Paulie with a face at Bada Bing, where the
  old ROM left Vito's head blank. Shot `ds/artifacts/tony_soprano_pro_skater/screens/tony_cutscene_face_fix.png`
  (left: old blank Junior, right: fixed). `test_skate_levels.js` adds the cache check.
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play, a full hand-played campaign with unlocked
  Adriana/Feech; the N64 build is unchanged.

## 2026-12-18 - Freebuff - WP-7.152: Somari Maker gets the Super Mario Maker for 3DS Course Maker tools it was missing

- Owner: asked if Super Mario Maker for 3DS has level-building tools Somari Maker does not, and to add them. Compared
  the 3DS Course Maker (manual + `docs/SOMARI_MAKER_SMM3DS.md`) with `ds/engine/maker2d`: undo, eraser, Coursebot
  slots, play test, ghost trail, timer/autoscroll, start/goal move and tap-again variants were already there. Missing:
  Soundfrog sound effects, multigrab + copy mode (L/R) and Reset Rocket.
- Sound effects (`mk_art.h`, `main.c`, `mk_game.h`): new 9th SOUND item tab on page 3 with seven FX (BOING!, POP!, DING!,
  ZAP!, HONK!, YAY!, BUMP!) stored as `O_FX + n` (160..166) in the existing object layer and drawn as speech bubbles in
  the editor grid, top preview and bag. FX only go on empty cells; tapping the same FX on its bubble removes it; solid
  cells refuse it. In play `p_update` tracks the first FX cell the hero overlaps and triggers it once per touch (leaving
  all FX cells resets it): `fx_play` plays a short PSG note/noise (`fx_tick` runs beside the music tick), `FX_NAME`
  shows on the top strip and a small burst pops. `is_boss()` and `is_loop_cell()` stop below `O_FX`, so FX are never
  taken for bosses or loops.
- Multigrab + copy (`main.c`): toolbar has 13 buttons now (`TOOLN 13`, pitch 19): the 11 old tools plus BOX (gold
  rectangle, gold when copy mode is on) and RESET (red rocket icon). BOX: drag a rectangle to select parts, drag inside
  to move, tap BOX again to toggle copy mode; loops and tunnels stay fixed, the one-start rule is kept, each drop is one
  undo step, and a ghost preview shows the drop position; the status line explains each state.
- Reset Rocket (`main.c`): first tap arms for 150 frames (`RESET AGAIN: ERASE ALL`), second tap clears `W.t` and `W.o`
  with one undo push; UNDO brings the course back.
- Tabs: 3 tabs per page, 80 px wide, 3 pages (GROUND/BLOCKS/ITEMS, FOES/BOSSES/GIZMOS, SPIN/PIECES/SOUND); HELP overlay
  and bag updated for the new tools.
- Checks: engine builds with BlocksDS (`nr_maker2d.nds` 547,204 B) and `node ds/tools/build_somari_maker.js` builds
  `ds/artifacts/somari_maker/somari_maker.nds` 547,204 B md5 `cb136b3718be278624d568d6a5091420`. Headless DeSmuME probe
  on the shipped ROM passes 31/31: SOUND tab and BOING!/DING! placement (160/162) on empty cells, solid cell refused,
  same-FX tap removes it; play test walking right triggered BOING! at frame 20 and DING! at frame 35 with the top
  message strip showing `BOING!`; BOX selected (10,8)-(11,9), moved to (14,7)-(15,8) clearing the source, copy mode
  copied it to (10,7)-(11,8) keeping the originals; RESET armed (146) with no change, second tap cleared all tiles/FX,
  one undo step, UNDO restored both tiles and FX. Shots `ds/artifacts/somari_maker/screens/somari_sound_tab.png`,
  `somari_fx_trigger.png`, `somari_box_selected.png`, `somari_box_moved.png`, `somari_box_copied.png`,
  `somari_reset.png`, `somari_reset_undo.png`. `node ds/tests/test_somari_maker.js` 45/0; `ds/tests/somari_levels_check.c`
  now stubs `C_WHITE` for the FX draw and prints 340 levels, 0 problems.
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear (PSG tables not listened to), real-pad play, a full hand-played run,
  cartridge saves, BOX on a real loop/tunnel (locks coded, not exercised in the probe).
- Release ROM copied to `ds/artifacts/somari_maker/somari_maker.nds` and the 15 December pack/zip
  (`downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 7,915,397 B md5 `d71824654d46e4871c02e92e93d48f36`, rebuilt
  with Somari Maker, `unzip -t` clean, ROM md5 inside matches); READMEs, nrknowledge/nrfixes, tasks.json and
  TASKBOARD updated.

## 2026-12-18 - Freebuff - WP-7.151: four new Tony Soprano songs and Fallout-style ICW dialogue with personalities

- Owner: added four new songs for Tony Soprano Pro Skater and asked for the ICW NPC dialogue to be much deeper,
  Fallout 4 style (multiple choices that change how the NPC sees you), with every NPC's own personality showing in
  every interaction.
- Tony Soprano songs (`nrmidi.js`, `build_soprano.js`, `tony_extra_music/`): the four MIDI uploads at the repo root
  (06929, 12463, 12976, 31342 `.gm.mid.rtx`) moved to `ds/tools/tony_extra_music/`. `NRMidi.extend` keeps the original
  10-song soundtrack byte for byte and appends the four new songs. The 64 KB data block had ~7.7 KB left, so the
  builder thins the new songs (`fitBudgets`) from a 7600 B budget down until the block fits. Built `glorified_crew.nds`
  946,564 B md5 `d9bec4d2fb4c6a23a923091eaf974f1b`, data 64,656/65,536, verify ok, MUSC 14 songs: old 0-9, new 10-13 at
  43.9 / 43.0 / 41.1 / 38.3 s (events 420/456/455/379). The engine already plays pool `n-2` = 12 level songs on rotation.
- ICW dialogue (`world.c`, `town_data.h`, `audit_town.py`): `NpcDef.pers` on all 49 NPCs = one of 13 archetypes (warm,
  gruff, sharp, nervous, flirty, proud, cheerful, sly, polite, tough, talkative, deadpan, quirk). A `Pers` table gives
  each archetype seven tier greetings (stranger to family) plus an enemy line, like/dislike/neutral reaction text, and
  a second question with three answers, three replies and friendship steps. Conversation stages are now greeting lines,
  a hub, the reply, and two question screens. The hub lists the person's own question, the personality question and
  the life-sim extras (up to 7 rows, tight layout); A asks, B backs out of a question to the hub, B in the hub walks
  away. Every reply appends the reaction and point change, e.g. `[CLIFF beams at you. +2]`; the friendship label
  updates at once. `talk_mask` stops a topic being asked twice in one talk. Test hooks `WORLD_START_ASK` and new
  `WORLD_START_TOPIC`. `audit_town.py` now checks `.pers` on every NpcDef (49/49).
- Checks: ICW builds with BlocksDS (`icw.nds` 2,238,852 B md5 `c05a42f0e4143a798f0b449141001ed9`), audit_town.py passes
  (`49 NpcDefs set .work explicitly`, `49 NpcDefs set .pers explicitly`). Seen in headless DeSmuME on test builds
  (`WORLD_TEST=0`): Cliff (cheerful) greeting, 3-row hub, personality question, reply `[CLIFF beams at you. +2]` with
  FRIEND 2 -> 4; own question `[CLIFF beams at you. +2]`; repeat of a topic gives the already-asked line and 0 change;
  Pat (deadpan, friend 6) 6-row tight hub, neutral `[PAT looks at you for a second.]`, favour $120 -> $170 and -1;
  release ROM boots to the 3-slot picker. Shots `/tmp/icwshots/*.png`.
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear (the new songs were checked in the ROM data, not heard), real-pad
  play, a full hand-played run of every NPC.
- Release ROMs copied to `ds/artifacts/icw_wrestling/icw_wrestling.nds` and the 15 December pack/zip
  (`downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 7,912,914 B md5 `86fd485dafa7947e75943c10946827f1`, rebuilt
  with ICW and Tony DS, `unzip -t` clean, both ROM md5s inside match); READMEs updated;
  nrknowledge/nrfixes, tasks.json and TASKBOARD updated.

## 2026-12-18 - Freebuff - WP-7.150: unlockable skaters and four new levels (DS Tony Soprano Pro Skater)

- Owner: unlockable skaters replace Tony in cut scenes and each one skating the first five levels to the results unlocks
  a new level (Junior -> New Jersey State Penitentiary, Paulie -> Mountain Trail, Chris -> Movie Theater, Vito -> Leather
  and Lace); when all four new levels are open Adriana and Feech unlock as playable skaters.
- Skaters and faces (`skate3d.c`, `wrestler.c`, `icw.h`, `skate_faces.h`, `gen_skate_faces.py`): 7 looks. Adriana (5) in a
  red tennis outfit with long brown curls and blonde highlights; Feech (6) in brown and charcoal with thick white hair.
  The generator now takes the owner's Adriana_La_Cerva cutscene.jpg and feech cut scene.webp from GitHub (refs/faces),
  builds 128 px wraps and 92 px portraits and wrote 7 faces/portraits. `Look` gains hat, chaps, shorts, chest_hair.
- Levels (`nrkit.js`, `build_soprano.js`, `skate3d.c`): `NR.SKATE_UNLOCK_LEVELS` appended after the mall -> SKLV with 9
  levels (State Penitentiary, Mountain Trail, Movie Theater, Leather and Lace). Geometry is built in code: geo_prison
  (drained pool bowl + coping rails, WEIGHT BENCH GAP, weight lifters, guard towers, sniper bail), geo_mountain (sloped
  snow, logs/guardrails, poison ivy patches that scramble the controls, CHRIS seated in the SUV, INTERIOR DECORATOR GAP),
  geo_cinema (CHRIS'S DEBUT screen, audience under MOVIE DEBUT GAP, benches, FILM REELS pickups), geo_leather (leathermen
  NPCs, bar, stage, lit dance floor with DANCE FLOOR bonus).
- Progression and save: save v2 is 61 B in the 64 B block (9 levels, 8 stats packed 3 bits, 9 clean + 9 gabagool bits,
  skater + ending, 20-bit `sk_done`); migrations from V1 41 B and the oldest 37 B. `sk_done` bit `(sk-1)*5 + level` is
  set when skater 1..4 finishes level 0..4; levels_open: neighbourhoods (clean all 4 for the mall) -> 5 Penitentiary ->
  6 Mountain -> 7 Cinema -> 8 Leather; all four open -> Adriana and Feech. Results show NEW LEVEL UNLOCKED! or ADRIANA AND
  FEECH UNLOCKED!.
- Cut scenes: lead is the chosen skater unless he owns the level (then Tony); CS_ALT[7][4] lines for leads 1..6; the
  four new levels get two-line intros from the owner and the lead. `-DSK_TEST_LVL=n` debug boot.
- Checks: engine rebuilds with BlocksDS; `node ds/tools/build_soprano.js`: glorified_crew.nds 946,564 B, md5
  `dffe94dc6e6897665e178c2ddc1ac42c`, data 57,760/65,536, verify ok, SKLV 9 levels; N64 z64 2,101,248 B unchanged data.
  test_skate_levels.js 70 passed (1 pre-existing fail: N64 template ROM older than its source); test_skate_pro.js 24
  passed; test_skate_template.js 79 passed. Headless DeSmuME probes built with -DSK_TEST_LVL=5..8 show each new level
  playing (prison yard/pool, mountain slope with the camera fixed to ride above the slope, cinema screen/audience/FILM
  REELS, leather dance floor with dancers and letters).
- NOT VERIFIED: RG DS Plus, DraStic, sound, real-pad play, a hand-played campaign unlock run; the N64 build still has
  the four neighbourhoods only.

## 2026-12-18 - Freebuff - WP-7.149: ICW title menu does not replay the studio screen and intro after a save slot pick

- Owner: the ICW game showed the Notareal Game Studio screen and the intro cutscene twice; it should not show again
  after picking a save slot.
- Cause: `ds/icw_source/source/main.c` kept an `intro_pending` attract loop. The boot slot picker returned to the
  title menu, and 300 frames (about 5 seconds) later `intro_run()` played the studio mark, the ring cutscene and the
  menu drop. So every save-slot pick led to the studio screen and intro instead of staying on the menu.
- Fix (`ds/icw_source/source/main.c`): removed the `intro_pending` variable and its trigger block. Picking a save slot
  now goes straight to the MATCH / STORY / CREATE / EXPLORE title menu. `intro.c` and the studio logo are no longer
  referenced, so the linker drops them: the ROM shrinks 2,281,860 -> 2,226,564 B.
- Seen in headless DeSmuME on the release ROM: the slot picker draws at frame 120 (no boot film), A picks SLOT 1, and
  the main menu stays on screen with no key presses for 1500 emulator frames (about 10 seconds, over 300 game frames)
  with 0 changed bottom-screen pixels and no studio logo or intro cutscene. Shots `/tmp/icw/n_boot.png`, `n_t5.png`.
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play.
- Release ROM `ds/icw_source/icw.nds` 2,226,564 B md5 `57f88727c4998bf1b319e4650cfeff52`; copied to
  `ds/artifacts/icw_wrestling/icw_wrestling.nds` and the 15 December pack; zip rebuilt
  (`downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 7,832,184 B md5 `92915caff01d0c0dea9456015f71b53c`,
  `unzip -t` clean, ICW md5 inside matches), READMEs updated; nrknowledge/nrfixes, tasks.json and TASKBOARD updated.

## 2026-12-18 - Freebuff - WP-7.148: Tony Soprano DS Bada Bing and mall slow motion fix

- Owner: Bada Bing (level 3) moves much slower than the other levels; the mall (level 5) is a bit slow too.
- Cause: the game loop is fixed-step (one game frame per drawn frame), so a level that misses the 60 fps budget
  plays in slow motion. The DS 3D engine draws 614,400 vertices/s = 10,240 a frame at 60 fps. Per-frame submitted
  vertices before the fix: North Caldwell 7,344; Satriale's 7,696; Bada Bing 10,340 (101% of budget); Waste
  Management 7,992; mall 11,400 (111%). The extra load was the background characters: Bada Bing's 4 dancers
  (walker_look 2,312 vertices) and the mall's 4 shoppers (2,312) + 3 guards (1,344) + mall_dyn (~324). The 3D
  letters (7 layers, 2,184 vertices) and the full skater head (12x8, 384 vertices) were the same in every level.
- Fix (`ds/engine/skate3d/source/wrestler.c`, `skate3d.c`, `icw.h`):
  - new `build_look_npc()`: cheapest body for background NPCs (LOD 2: 3-segment lathes, 4x2 head, 1 row of 5
    curls, 2-ring long/pony/bun/mohawk/mullet hair, no nose/goatee box); walker_look 2,312 -> 1,460
    (452/332/332/344), guard_look 1,344 -> 924 (308 each). Dancers, shoppers and guards use it.
  - `npc_vis(x, z, maxd)`: view-cone (61 deg horizontal, 1.2 m margin) + distance cull (28 m dancers, 26 m mall
    NPCs) using the camera position and forward; `walkers_draw`, `guards_draw`, `shoppers_draw` skip hidden NPCs.
  - `walkers_draw` computes only the pose in use (walk or dance) and blends only during the transition.
  - `letter3d` 7 -> 5 layers (2,184 -> 1,560 vertices, -624 in every level); skater head 12x8 -> 8x6
    (384 -> 192, -192 in every level).
  - `geo_club` trim (bottles zq, candle/spot/pole bases flat quads) and Bada Bing rope posts as flat cards +
    flat caps (park DL 3,960 -> 3,768).
- Resulting per-frame vertices: North Caldwell 6,376 (62%); Satriale's 6,728 (66%); Bada Bing 8,584 (84%, all 4
  dancers visible); Waste Management 7,024 (69%); mall 9,512 (93%) worst case with all 7 NPCs visible, about
  7,700 typical with the cull (walkers section 4,391 -> 1,220 ticks in the emulator).
- Seen in headless DeSmuME on the release ROM: title at frame 120 (no boot film), Bada Bing and mall start and
  play (scene 0), mall shoppers and guards render with the NPC body (shots npc_4.png, npc2_4.png), Bada Bing
  cutscene and park render. Emulator CPU work per frame (timer 3): North Caldwell 16.7 ms, Bada Bing 21.9 ms
  (was 26.1), mall 18.2 ms (was 26.4); emulator game-loop rate 40.5 / 25.5 / 27.8 fps (the emulator is
  CPU-bound; the real frame rate was not measured).
- NOT VERIFIED: real hardware frame rate (RG DS Plus, DraStic), sound by ear, real-pad play. The fix is proven
  by the vertex budget and emulator timing, not by a hardware measurement.
- Release ROM `ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds` 819,588 B md5
  `9722c8371e605c61438e7f63a8fdfd54`; template `ds/engine/skate3d/nr_skate3d.nds` 819,588 B md5
  `26fd9a24475e45f66e1736c8c42f7797`; copied to the 15 December pack, zip rebuilt
  (`downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 7,848,336 B md5 `890ef998be01ead7282231981721b01d`,
  `unzip -t` clean, ROM md5 inside matches), READMEs updated; docs, nrknowledge/nrfixes, tasks.json and
  TASKBOARD updated.

## 2026-12-17 - Freebuff - WP-7.147: Legend of Stevie opening cutscenes, goal guidance and working touch screen

- Owner: Legend of Stevie drops you into the world with little explanation and no cutscene or introduction showing
  what to do or where to go, and the bottom touch screen does not work.
- Touch bug found: `step()` built `touchPosition t = { mb->px, mb->py, mb->rawx, mb->rawy }`, but libnds's struct
  order is `rawx, rawy, px, py`, so `t.px/t.py` held raw ADC values (2400, 288) and every tap failed the 256x192
  test; libnds's key word also carries stale X/Y/TOUCH bits. Fixed: mask libnds buttons to `0x03FFu`, take X/Y and
  the pen from the ARM7 mailbox, fill `touchPosition` field by field with a valid-position latch (tap on the first
  frame with `rawx && rawy && px < 256 && py < 192`), and answer taps on the pause menu rows too.
- `ds/engine/stevie3d/source/story_data.h`: six-page opening cutscene (`STORY_INTRO_HEAD`/`STORY_INTRO`/
  `STORY_INTRO_FACE`: the plateau, the Hollow King, Ash and Stevie, find Old Man Steve, the quest, controls) and a
  two-page Hollow King waking cutscene (`STORY_MID_HEAD`/`STORY_MID`).
- `main.c`: `CUT_NONE`/`CUT_INTRO`/`CUT_MIDPOINT`, `cutMode`/`cutPage`/`cutT`, `cutPages()`, `cut_end()`,
  `draw_cutscene()` (dimmed title art, gold frame, heading, wrapped body, pixel face, page dots,
  `A / TAP: NEXT` / `B / START: SKIP`); `slot_start()` starts the opening cutscene on a new game, `story_update()`
  starts the midpoint cutscene, `step()` turns pages with A/RIGHT/tap and skips with B/START/SELECT while the camera
  orbits the plateau (`render()` dist 8.0 m); the bottom screen redraws every frame during a cutscene; ending pages
  use the same gold-framed art. `mission_now()`/`mission_target()` now return "NEXT: TALK TO OLD MAN STEVE" and
  point the gold beacon/map marker at Old Man Steve (2, 16) until the Anbernic Slate is owned, then at the chest
  (4, 11); `inv_page()` draws a camera-relative gold arrow and distance in metres at the right of the NEXT line.
  `dbgGoalX`/`dbgGoalZ` (volatile) record the last goal for checks.
- Seen in headless DeSmuME on the release ROM: a touch tap on slot 1 starts slot 0 and cutscene page 1; A and a pen
  tap turn pages 1..6; the last A closes the cutscene and sets `SF_INTRO`; the world holds still during the
  cutscene; goal `(2,16)` before the slate and `(4,11)` after; tapping TUNE/MAP/INV tabs, the TUNE CLOSE button and
  pause RETURN TO MENU all work; loading the saved slot skips the cutscene; Ash's four missions start the midpoint
  cutscene page 1 and B skips it. New `intro_check.py` all checks pass; updated `story_check.py` all pass; gfx,
  face, tune, cook, chem, region, shrine and camp checks pass (all skip the opening cutscene with B; `region_check.py`
  A-hold waits 8 cycles for key release). Shots `shots/stevie3d_intro_plateau.png`, `stevie3d_intro_steve.png`,
  `stevie3d_intro_controls.png`, `stevie3d_goal_arrow.png`, `stevie3d_cut_midpoint.png`, `stevie3d_touch_tune.png`,
  `stevie3d_touch_map.png`, `stevie3d_touch_pause.png`, `story_intro.png`, `story_midpoint.png`.
- Release ROM `ds/engine/stevie3d/nr_stevie3d.nds` 490,372 B md5 `b33aa162c481211da610294241319cef`; copied to the
  15 December pack (`downloads/ROMs_2026-12-15/roms/NDS/Legend of Stevie.nds`), zip rebuilt
  (`downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 7,846,902 B md5 `290767a4a82a0a1a6705e35e4c59ea0e`,
  `unzip -t` clean, ROM md5 inside matches), READMEs updated; docs, joy-knowledge, nrknowledge/nrfixes,
  `test_rom_markers.js`, tasks.json and TASKBOARD updated.
- NOT VERIFIED: RG DS Plus, DraStic, real hardware, audio by ear, real-pad play, EEPROM power-off saves; the
  level-page marker drag was not separately run.

## 2026-12-17 - Freebuff - WP-7.146: Tony Soprano two-storey mall, BALCONY GAP and dancer shoppers

- Owner asked for the DS mall to be much bigger and long with stores on both sides leading to a food court,
  researched from real malls; for jumping from the top floor to the bottom floor to be its own gap trick; and for
  some of the Bada Bing dancers to walk in the mall as shoppers.
- `docs/research/shopping_mall/README.md`: notes from ArchitectureAU (Emporium Melbourne), Design Clarity (Robina
  Town Centre food court), Ippolito Fleitz Group (Wuxi MixC) and Tanseisha (LaLaport Sakai): linear concourse,
  inward storefronts on both sides, open-to-below skylit balconies, paired escalators, food court stalls on the
  perimeter with shared seating in the open middle.
- `ds/engine/skate3d/source/skate3d.c`: `xtras_setup()` case 4 rebuilt with two balcony decks at y 3.2
  (x +-8.6..14.6, z -19..25.8), solid shop/boundary blocks, columns, fountain basin, kickers, FOUNTAIN JUMP and
  four escalators (x 9.1..11.3 / 11.7..13.9, z 12.5..20.5); `geo_mall()` rewritten with shell, skylights, floor
  accents, decks, railings, pillars, 8 glass storefront bays per side per floor, signs BOOKS/CAFE/TOYS/PIZZA,
  FOOD COURT portal at z -19 and far hall (x +-25.5, z -31.8..-19) with 6 counter stalls, 4 shared tables and
  benches, 2 planters, fountain and escalators, plus THE MALL entrance sign. `mall_drop` set on air start above
  y 2.4; `land()` awards `BALCONY GAP` (+1500) when landing below y 2.0; cleared in `bail()`, `xtras_setup()` and
  `skate_game()`. `SHOPPER_N 4` shoppers reuse `walker_look[k]` Bada Bing dancer looks with walk poses along the
  ground concourse, upper balcony and food court (no player collision); guards generalised to line patrols (3
  routes). Camera room bounds/under-balcony dip and minimap scale 1.75 updated.
- `ds/kit/nrkit.js`: `NR.SKATE_MALL` arena `{ax:38, az:34}`, spawn `(0, 19.8)` yaw 180, 2 ground rails, 7 letters.
- Seen in headless DeSmuME on the release ROM: `AX=38 AZ=34 nXB=21 nXW=6`; rolling off the balcony lands
  `BALCONY GAP`, `combo_pts 1500`, banks +1500 (top-screen overlay `BALCONY GAP +1500` / `COMBO 1500 x 1 = 1500`);
  a deck ollie only gives `PERFECT LANDING`; escalator climbs to y 3.2 air 0; wall stops at x 14.01; shoppers walk
  (SH0 z 2.81 -> 1.66). Release ROM `glorified_crew.nds` 818,564 B md5 45cc53fc34378a284afa1737cb65d6fc; template
  `nr_skate3d.nds` 818,564 B md5 0660ea2717a15eb0aecac1a2b1c8395f. Shots `tony_mall_concourse.png`,
  `tony_mall_storefronts.png`, `tony_mall_escalators.png`, `tony_mall_upper_balcony.png`,
  `tony_mall_food_court.png`, `tony_mall_shopper_ground.png`, `tony_mall_shopper_upper.png`,
  `tony_mall_balcony_gap.png`.
- Tests: 5 new WP-7.146 checks in `test_skate_levels.js`; `test_rom_markers.js`, `test_fixes.js`,
  `test_knowledge.js`, `test_packfile.js` run; pack zip and READMEs refreshed. NOT VERIFIED: RG DS Plus, DraStic,
  sound by ear, real-pad play. N64 `.z64` unchanged.

## 2026-12-17 - Freebuff - WP-7.145: Tony Soprano trick callout without BANKED and transparent background

- Owner asked why Tony Soprano Pro Skater keeps saying BANKED after every move (did not like it) and asked for the
  big black wall behind the trick words on the top screen to be transparent behind the letters.
- `ds/engine/skate3d/source/skate3d.c`: `bank()` no longer sets a top-screen callout (`call_name`/`call_t`/`call_bank`
  stay on the last trick or bail); the bottom screen still shows the `base x count = total` message. Removed the
  `BANKED!` branch and styling from `trick_overlay()`, deleted `ov_rect()` and the near-opaque `POLY_ALPHA(29)`
  dark panel and colour bar, and removed `bank_base`/`bank_mult`. `ov_text()` now draws each glyph twice: a 1 px
  black drop shadow then the coloured letter, so the text stays readable directly over the 3D view.
- Seen in headless DeSmuME on the release ROM (North Caldwell): `KICKFLIP +150` and `COMBO 160 x 2 = 320` drawn over
  the pavement with no dark panel; `PERFECT LANDING` combo banked to score 840, `call_name` was never `BANKED!`
  and `call_bank` stayed 0; a second trick (INDY) also never showed BANKED! over 120 frames. Release ROM
  `glorified_crew.nds` 811,396 B md5 0561ecec8b4e7eecf34b5d44b31072ab, template `nr_skate3d.nds` 811,396 B md5
  6f93015a0f3854625d3be070f2bec17f. Shot `tony_trick_callout_transparent.png`.
- Tests: `test_skate_levels.js` 53 pass, 1 pre-existing fail (N64 template mtime); `test_rom_markers.js` 48 ok;
  `test_fixes.js` 25 pass; `test_knowledge.js` 41 pass; `test_packfile.js` 14 ok. Pack zip rebuilt
  (`downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 7,839,280 B md5 32b197f0d34114d1704e9a39beb6cbaa, unzip -t
  clean, Tony NDS inside md5 0561ecec...). DS ROM copied to the pack; README.txt and downloads/README.md updated.
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play. N64 `.z64` unchanged.

## 2026-12-17 - Freebuff - WP-7.144: Tony Soprano Bada Bing dancers

- Owner asked for the Bada Bing dancers in Tony Soprano to be curvier like the ICW female wrestlers, with
  strip-club dance moves, human movement instead of flying around the park, four of them, and Pac-Man ghost
  following: one follows the player and three follow other dancers.
- `skate3d.c`: replaced the five old walkers (three walk-ins + two static dancers) with four `DANCER_N` dancers
  using Ronda's curvy ICW build (1.22-1.28), heights 0.92-0.95, four hairstyles and bikinis. `walkers_tick()`
  moves dancer 0 to the player's right side (`sx + fz*2.4`, ...) and dancers 1..3 to 1.35 m behind the dancer
  before them, at about 1.9 m/s with a 5 deg/frame turn limit, `surf()` ground following and +/-60 degree
  steering around ramps/blocks. `dancer_walk_pose()` is a human walk; `dancer_move_pose()` adapts ICW
  `lap_pose()`'s six moves (slow sway, look back, chair dip, close sway, spin, final dip) to standing dancers;
  `walkers_draw()` blends walk and dance by speed. Touching still bails; the ped-prop check uses all four.
- Seen in headless DeSmuME on level 3 (Bada Bing): `DN` shows dancer 0 following the player and dancers 1..3
  trailing the dancer before them; they arc around the centre ramp and stop to dance in a line. Release ROM
  `glorified_crew.nds` 811,396 B md5 52859d9610d9199d6800e05813e8c808, template `nr_skate3d.nds` 811,396 B md5
  d46023762918b64fab3e6c11a8dfd1ad. Shots `tony_bada_bing_dancers_walk.png`,
  `tony_bada_bing_dancers_dance.png`, `tony_bada_bing_dancers_dance2.png`.
- Tests: `test_skate_levels.js` adds two WP-7.144 checks; pack zip rebuilt
  (`downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 7,839,765 B md5 facab7ce9f1eb6cc489eb378c493b41b,
  `unzip -t` clean, Tony NDS inside matches), DS ROM copied.
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play. N64 `.z64` and ICW source unchanged.

## 2026-12-17 - Freebuff - WP-7.143: Tony Soprano cut scene photo portraits and new face-wrap hair

- The owner uploaded six cut scene photos to the repo root (`tony cutscene.jpg`, `Chris cutscene.webp`,
  `Juniorcutscene.webp`, `vito cutscenes.jpg`, `paulie cutscene.jpg`, `paulir cutscene 2.jpg`) and asked for the
  dialogue pictures to use them instead of the face wrap crop, with better hair so the actors are recognisable.
- `ds/tools/gen_skate_faces.py` rewritten: `SKPORTRAIT_0..4` are 92x92 RGB555 portraits cropped from the cut scene
  photos (Tony, Junior, Paulie from `paulir cutscene 2.jpg`, Chris, Vito) with contrast/colour/unsharp and a Bayer
  dither; `SKFACE_0..4` are now 128x128 cylindrical maps with the face window at u 38..90 / v 20..124, natural
  hairlines (Tony/Chris/Vito short brown, Tony/Vito grey temples, Paulie dark swept-back top with silver wings,
  Junior bald with rounded black glasses), edge-matched back/side hair and a nape cap. `SKATE_FACE_PREVIEW=path`
  writes a check sheet.
- `ds/engine/skate3d/source/skate3d.c`: `cs_dialog_paint()` blits the 92x92 `SKPORTRAIT_TAB[face]` 1:1 at (12, 45)
  in the 104x104 frame (x 6..109, y 39..142), text at x 116 width 130, and no longer calls `face_to_portrait`;
  `sk_face_tex()` loads 128x128 and `crew_style()` sets `lk->face2x = 1` so `wrestler.c` uses 2x texture coordinates.
- Seen in headless DeSmuME: CS_TEST builds 1..4 showed the Chris, Junior, Paulie and Vito photo cards and the new
  3D hair; the release flow showed Chris 1/4..2/4 and Tony 3/4..4/4 with clear photo portraits; release ROM
  `glorified_crew.nds` 809,348 B md5 fa427252440a7cb95ce6ab17a3e81448, template `nr_skate3d.nds` 809,348 B md5
  9d10e3016505b9e32c3e089af69718c1. Shots `tony_cutscene_*.png`, `tony_new_faces.png`.
- Tests: `test_skate_levels.js` adds two WP-7.143 source/header checks (50 passed, 1 pre-existing N64 template mtime
  failure); `test_rom_markers.js` 52 ok. Pack zip rebuilt (`downloads/Notareal_ROMs_all_updated_2026-12-15.zip`
  7,837,575 B md5 103494c1f1723b3c4382dc2e5b55a2b7, `unzip -t` clean, Tony NDS inside matches), DS ROM copied.
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play. N64 `.z64` and ICW source unchanged.

## 2026-12-17 - Freebuff - WP-7.142: Tony Soprano DS THPS-style trick recognition, live move callout and spin naming

- Compared `docs/THPS_REFERENCE.md`, `docs/research/sk8land/MOVES_AND_RIG.md` and the DS skater: Tony Soprano DS
  already had the 107-trick move book and scoring, but no live trick name on the 3D top screen, no FS/BS spin name in
  the air, a double/triple flip naming bug and the old 7.0 vert spin rate.
- `ds/engine/skate3d/source/skate3d.c` (DS only; N64 `skate64` and ICW `house.c` unchanged):
  - Live top-screen callout (`trick_overlay`, `ov_font_init`, `ov_text`, `ov_rect`): a 256x128 paletted font atlas
    is built once from `font_ui_bin` (16x16 cells, 95 glyphs, palette index 0 clear / 1 white) and drawn through the
    existing 48-degree perspective camera on a plane at z -0.21, just inside the 0.2 near plane so no nearby rail
    can cover it. The strip covers y 138..192 with an accent line: move name in large text (scale 1 for long names),
    points right-aligned, and a second line with `COMBO base x tricks = total` or `BASE base x tricks TRICKS`.
    `add_trick` sets `call_name/call_pts/call_t`, `bank` shows `BANKED!` with the total and base x tricks for 130
    frames, `bail` shows red `BAIL!` / `COMBO LOST` for 100 frames; the callout resets at level start.
  - Live FS/BS spin name in the air: `spin_side()` maps negative spin (LEFT) to FS and positive (RIGHT) to BS, as
    measured on Proving Ground; `spin_name()` builds both the live label (`FS 360 KICKFLIP`) and the landing trick
    name (`FS 540`, `FS 180 INDY`), so landing spin labels now carry the side.
  - Double/triple flips fixed: `flip_trick()` always returns the base flip and `double_flip()` picks the table's
    DOUBLE KICKFLIP / DOUBLE HEELFLIP rows (420 pts) for kickflip/heelflip; other bases pay base points x count and
    the prefix DOUBLE/TRIPLE is added once. Before, a second Y returned `DOUBLE KICKFLIP` and the caller prefixed it
    again, giving `DOUBLE DOUBLE KICKFLIP` and wrong doubles for non-kickflip bases.
  - Vert spin base changed 7.0 -> 6.0 (measured on Proving Ground off a quarter pipe; flat stays 9.0 + stat).
    `spin_acc` now resets at the start of each air and on bail; bail also clears `spin` and `air_last`.
- Seen in headless DeSmuME:
  - Release ROM `glorified_crew.nds` 602,500 B md5 f2368736288d57dd5088687a2dc637b7: normal flow START (slot) ->
    START (menu) -> A -> North Caldwell cut scene -> B skip -> play; the auto AIR landing showed the callout, then
    `BANKED! +290` / `BASE 145 x 2 TRICKS`, and a Y kickflip showed `KICKFLIP +150` / `COMBO 150 x 1 = 150` on the
    top screen. Shots `tony_trick_callout.png`, `tony_banked_callout.png`.
  - `-DSK_DBG -DSK_QUICK` via `skatebot`: KICKFLIP 150, DOUBLE KICKFLIP 420 (combo 570 x 2), TRIPLE KICKFLIP 450,
    DOUBLE HEELFLIP 420, DOUBLE POP SHOVE-IT 240 (base 120 x 2), INDY 100; mid-flip ground contact produced
    `BAIL!` / `COMBO LOST` and left spin 0, spin_acc 0, air_last empty; the first vert spin frame was -6.5 degrees
    (base 6.0 + 0.5 build); live `FS 180`, `FS 360`, `FS 180 INDY` labels and landing `FS 540` (300 pts) checked.
    Shots `tony_double_callout.png`, `tony_triple_callout.png`, `tony_spin_callout.png`, `tony_spin360_callout.png`,
    `tony_bail_callout.png`.
- Tests: `test_rom_markers.js` now checks the new callout strings; `test_skate_levels.js` checks the overlay,
  FS/BS spin naming, 6.0 vert rate, double-flip helper and spin resets. Pack zip rebuilt (`downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 7,734,376 B md5
  `764ecd31b91644daba6540954cb9694c`, `unzip -t` clean, Tony NDS inside matches), DS ROM copied.
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play. The N64 `.z64` build and ICW source are unchanged.

## 2026-12-17 - Freebuff - WP-7.141: Tony Soprano Pro Skater level-opening cut scenes and the owner's new face wraps

- `ds/engine/skate3d/source/skate3d.c`: four new campaign cut scenes run before each level (`skate_boot` now calls
  `if (CAMP_N && !free_mode) level_cutscene(CAMP_I);` before `skate_game()`; free skate, the mall and the boot
  intro/title flow are untouched). `level_cutscene` reuses the recorded 3D sets (scene 1 pool/lawn, scene 2 club,
  scene 3 pork store street), hides the skater, builds two full-detail `crew_style` looks (Tony and that level's
  friend) and draws them in `extras_level_cutscene` with live props: wind-blown bills and cash rolls (North
  Caldwell), five floating gabagool slices (Satriale's and Waste Management), cash rolls and bills (Bada Bing),
  plus Vito's fan of bills. The bottom screen shows a dialogue card (speaker name, portrait from
  `face_to_portrait`, wrapped line, n/4 counter): A or touch = next line, B or START = skip the whole scene; lines
  auto-advance every 110 frames; key-release waits stop a held menu/skip button from skipping the first line or
  firing an ollie in the first game frames. Dialogue: Chris asks Tony to find his money blown over North
  Caldwell; Junior asks for gabagool from the pork store; Paulie asks for help collecting money for the Bada
  Bing; Vito offers all his money for the last 5 pieces of gabagool. A `-DCS_TEST=1..4` build hook jumps straight
  into one cut scene.
- Faces: `ds/engine/skate3d/refs/faces/` holds the owner's five uploads (tony/junior/paulie/chris/vito PNGs);
  `ds/tools/gen_skate_faces.py` rewritten to squeeze them into the 64x64 head wrap face window (17..47 x 11..57):
  Junior's crown and sides get the forehead skin tone (bald; the old bottom-band sample made a dark cap) with big
  thick black glasses frames, bridge and temple arms over his eyes; Paulie gets a black hair cap with grey side
  streaks; Tony, Chris and Vito get brown hair caps. Regenerated `source/skate_faces.h`. `set_sk_look` now uses
  shared `crew_style()` (same looks as the cut scenes): Junior `HAIR_BALD`, Paulie black `hair` RGB15(3,3,4) with
  grey `hair2` RGB15(18,18,20), Tony/Chris/Vito brown hair.
- Seen in DeSmuME on the release ROM (`glorified_crew.nds` 599,428 B md5 8feb821da14be4f4c725314416db6865): boot
  logo, boot cutscene and title/menu flow unchanged; START slot picker -> menu -> A started North Caldwell with
  the Chris cut scene (1/4..4/4 auto), A advanced to 2/4 and 3/4, B skipped straight into play (SCORE 0 at start,
  no stray ollie), and all four cut scenes were checked on CS_TEST builds with their 3D actors, props, dialogue
  cards and the new faces/portraits. Shots: `ds/artifacts/tony_soprano_pro_skater/screens/tony_cutscene_*.png`,
  `tony_new_faces.png`. Pack zip rebuilt (7,731,153 B md5 158b5b17), Tony DS ROM copied.
- NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play, and the next-level cut scene after finishing a
  level in a full hand-played run. The N64 `.z64` build is unchanged (its renderer has no texture faces).

## 2026-12-16 - Freebuff - WP-7.140: ICW jobs in more districts, houses and apartments to rent, and a feature audit

- `ds/icw_source/source/rooms.c`: 7 new jobs in `JOB_*` and the five job tables: `JOB_AUTO` GARAGE HAND
  $48/7 days (room 21; Blocks/West End/Route 9 garages), `JOB_LAUNDRY` LAUNDRY CREW $32/7 (room 26),
  `JOB_FARM` FARM HAND $34/7 (rooms 12/27/28: Chicken Coop, Hay Shed, Silo Shed), `JOB_PAL` CLUB STAFF $36/7
  (room 13), `JOB_BELTS` BELT SHOP HAND $46/14 (room 14), `JOB_PAWN` PAWN SHOP CLERK $38/7 (room 25),
  `JOB_PIZZA` PIZZA CREW $34/7 (room 8); 13 jobs total. Each hiring room has a HELP WANTED `U_JOB` and a
  clock-in `U_SHIFT`. Fixed `auses[10]` overflow (now `[14]`; dating + 7 decor + 4 base = 11 uses) and the
  `U_BED` solo-sleep `rcopy` bug; `near_u` now picks the nearest use marker instead of the last in range
  (close sign/shift pairs 1.2 m apart used to resolve to the shift). Added room 29 `YOUR HOUSE`, shared
  `apt_fill()`/`is_home_room(16 or 29)` behaviour, and family tips for the new job rooms.
- `ds/icw_source/source/world.c` + `icw.h`: replaced the single rental with `HOMES[6]`: BLOCK 7 APARTMENTS
  (room 16, $300 deposit, $50 rent), LAKEWOOD LOFTS (16, $350, $60), WEST END APTS (16, $250, $40),
  MAPLE ST HOUSES (29, $400, $70), HOUSE 9 (29, $350, $60), CREEK HOUSE (29, $300, $55); power stays $20.
  `apartment` packs rented bit 0 and home id bits 1-3 (SaveData stays 456 B; legacy `apartment == 1` maps to
  Block 7; `caw.c apply_save` clamps unknown ids to 0). Door prompt shows deposit/rent, other rentals say
  `YOU ALREADY RENT A PLACE.`, own door enters the home room, weekly rent charges and a missed payment
  clears the home and partner lock. `town_geom_pool` reduced 24000 -> 16000 words (measured max 9581 South
  Farm; all 11 districts checked).
- `ds/icw_source/tools/audit_town.py`: new checks for `ROOMS[]` size and `K_ROOM` room ids, all job tables
  and marker coverage, and HOMES names/doors/rooms; reports 13 jobs each with a sign and a shift, 3
  apartments and 3 houses.
- Seen in DeSmuME test builds: every new job sign hires (PIZZA 12, LAUNDRY 7, BELTS 10, FARM 8 in all three
  farm rooms, AUTO 6, PAL 9, PAWN 11); shifts bank the right wage and period (AUTO $48/7, LAUNDRY 32/7,
  FARM 34/7, PAL 36/7, BELTS 46/14, PAWN 38/7, PIZZA 34/7), same-day repeat is refused and payday paid
  $96 banked wages on the next day roll; rentals: Maple St house 1000->600 apt 7, Block 7 style legacy/save
  check, Lakewood Lofts 1000->650 apt 3, Creek House 1000->700 apt 11; rent due -$90 and short money evicts;
  own house door opens room 29 `MAPLE ST HOUSES`; house bed solo sleep 09:00 day 1 -> 07:00 day 2; furnished
  house + partner shows decor and room 29 private dance and ARRANGE; release ROM 2,281,860 B md5
  `ea96aca867596ae7b704ec318fb56736` boots to the slot picker. Shots `ds/artifacts/icw_wrestling/screens/icw_rent_prompt.png`,
  `icw_rent_keys.png`, `icw_rent_lofts.png`, `icw_rent_creek.png`, `icw_house_interior.png`,
  `icw_house_furnished.png`, `icw_home_lap_house.png`, `icw_job_laundry.png`; pack zip 7,726,592 B md5
  `49e7eea4888bbbda66f8bcd78b8f7dd6`; node tests and audit pass. Not verified: RG DS Plus, DraStic, real
  hardware, audio, real-pad play, EEPROM save across power-off, all 13 jobs on hardware, a full multi-day
  hand-played run.

## 2026-12-16 - Freebuff - WP-7.139: ICW NPC work defaults audit

- `ds/icw_source/source/town_data.h`: every `NpcDef` now sets `.work` explicitly. 13 jobless people set `-1`
  (MEREDITH, TROY, SANDY, KEVIN, PAT, LENA, GUS, MARGE, DALE, HANK, HEN, BIG RAY, CAL); 7 workers got their
  real district building (CODY 2 Goodwill, JO 1 Gas and Garage, NORM 0 Storage 1-12, WES 1 Chicken Coop,
  DOORMAN 0 and TINA 0 Palomino, SAL 4 Pawn and Pawn). Existing explicit work values kept.
- `ds/icw_source/source/world.c`: `NpcDef` comment warns that an omitted `.work` becomes 0; the family
  workplace line for `.work < 0` now says there is no shop to get you into instead of promising a discount.
- `ds/icw_source/tools/audit_town.py`: checks all 49 NpcDefs set `.work` explicitly in `-1..nb-1`; reports
  49 NpcDefs set `.work` and OK layout.
- Seen in DeSmuME test builds: Binmart with `ROOM_TEST=4 ROOM_FAMILY` shows no `FAMILY -25%` (plaza jobless
  NPCs no longer default to Binmart); Goodwill with `ROOM_TEST=3 ROOM_FAMILY` shows `FAMILY -25%` from Cody;
  family Lena with `WORLD_TEST` shows the generic `TIP: Talk to everyone...` text. Release ROM 2,279,812 B
  md5 `33e6667e08756e5861dba8f4b5589d43` boots to the slot picker. Shots
  `ds/artifacts/icw_wrestling/screens/icw_work_binmart.png`, `icw_work_goodwill.png`, `icw_work_lena_tip.png`;
  pack zip 7,724,992 B md5 `6282b3691eea402aab22772db5a744bf`; docs/knowledge updated. Not verified: RG DS
  Plus, DraStic, real hardware, audio, real-pad play.

## 2026-12-16 - Freebuff - WP-7.138: ICW deeper friendship, enemies, family perks, sleep offers and partner lap dances

- `ds/icw_source/source/world.c`: friendship clamps -9..9; enemy state at -4 or below, cold below 0, family at 9.
  Added INSULT (-3), APOLOGIZE (+2), ASK FOR A TIP, ACCEPT A GIFT and ACCEPT HER OFFER; enemy/family greetings
  and four-line talk text; family tips by workplace; one $120 family gift per day stored in `club_num` bit 7;
  `family_discount_pct(room_id)` 25% when a family member works there.
- Janice (fs 46) and Rhonda (fs 26) have a 50% chance per talk to offer to sleep with any player wrestler at
  friendship 4+ (dating free); `sleep_run()` is the night scene and sets the partner. `rooms.c` applies the
  family discount to shop, meal, drink, tip and club lap prices and shows `FAMILY -25%`; the flat adds
  `U_HOMELAP` when dating and `home_lap_run()` gives the private dance with no bouncer, rules or bill.
- SaveData stays 456 B. EWRAM fix: shared `offer_buf`/`lap_out` and reduced `town_geom_pool` 26000 -> 24000
  words (measured Ponyville `alt_used` 6138).
- Seen in DeSmuME test builds: Janice/Rhonda sleep offers (dating 46/26, points 4->6), enemy -4 label and
  APOLOGIZE/INSULT (apologize -4->-2), family 9 tip text, gift 120->240 once (club_num 128), second gift 0,
  insult 9->6, Palomino `FAMILY -25%`, home lap `PRIVATE DANCE RONDA` with no bouncer; release ROM boots to the
  slot picker. Shots `ds/artifacts/icw_wrestling/screens/icw_friend_enemy_options.png`, `icw_friend_family_options.png`, `icw_friend_rhonda_offer.png`, `icw_friend_tip.png`, `icw_friend_gift.png`, `icw_friend_discount.png`, `icw_home_lap.png`; docs/knowledge updated. Not verified: RG DS Plus,
  DraStic, real hardware, audio, real-pad play, cartridge saves across power-off, 50% distribution over many runs.
- ROM 2,279,812 B md5 `74d6f1d2a150f815614ff7e7247042bf`; pack zip and READMEs updated.

## 2026-12-16 - Freebuff - WP-7.137: DS visual comparison, pre-rendered graphics and gameplay feel in Legend of Stevie

- Added `docs/LEGEND_OF_STEVIE_GRAPHICS_REVIEW.md`: comparison with Phantom Hourglass/Spirit Tracks and the
  graphics/gameplay decisions.
- Added `ds/engine/stevie3d/gen_assets.py` and 14 pre-rendered RGB555 assets in `ds/engine/stevie3d/data/`:
  seven 64x64 terrain tiles (grass, sand, snow, stone, ash, rock, wood), tree/cloud/sun/moon alpha sprites,
  256x192 title art, 256x192 UI background and 16 16x16 item icons.
- `main.c`: `load_tex()` uploads textures; `terrain_tex_for()`/`terrain_tint()` give each biome its own tile and
  neutral tint; textured pine/cloud/sun/moon billboards; `draw_title()` uses `title_bin`; `draw_ui_bg()` and
  `draw_icon()` replace flat UI panels and square icons; hit-stop, screen shake and six-quad hit sparks on sword
  hits against foes, guardians and the Hollow King.
- New `ds/engine/stevie3d/gfx_check.py` passes all checks in DeSmuME; shots `shots/gfx_title.png`,
  `gfx_spawn.png`, `gfx_desert.png`, `gfx_ash.png`, `gfx_stone.png`, `gfx_snow.png`, `gfx_boss.png`,
  `gfx_inventory.png`, `gfx_story_page.png`. Regressions: story, tune, face, cook, chem, shrine, camp and region
  checks all pass.
- ROM 488,324 B md5 `e6e23cafcdd8be2ff17441f30c183113`; docs, knowledge and taskboard updated.
- Not verified: RG DS Plus, DraStic, real hardware, audio, real-pad play, EEPROM power-off saves, a full
  hand-played run.

## 2026-12-16 - Freebuff - WP-7.136: Zelda storyline structure review and eight story improvements in Legend of Stevie

- Added `docs/LEGEND_OF_STEVIE_STORY_REVIEW.md`: comparison of the storyline structure of every main Zelda game
  with Legend of Stevie, the eight gaps found and the eight improvements implemented.
- Added `ds/engine/stevie3d/source/story_data.h` (four acts, opening card, ending pages, `THE HOLLOW KING` at the
  north ring `(0,-60)`) and implemented all eight improvements in `main.c`: Hollow King boss with 3D model and
  bottom-screen HP bar, four-act story page, opening call card (7 s auto-fade, non-blocking), midpoint twist when
  Ash's four missions finish, five-page ending and `ACT 4: PEACE` post-game, deeper Old Man Steve/ghost Stevie
  dialogue, story-tied missions/beacon to tokens/Stevie/Hollow King, and saved story flags under new `SLT6` slot
  magic (old `SLT5` still loads; slot card shows `PEACE`). TUNE rows 81/82 edit Hollow King HP (default 300) and
  damage (default 20) live and save.
- New `ds/engine/stevie3d/story_check.py` passes all checks in DeSmuME; shots `shots/story_intro.png`,
  `story_midpoint.png`, `story_page.png`, `story_boss.png`, `story_ending.png`, `story_slots_peace.png`.
- ROM 304,004 B md5 `7eb645349e486d083ff1db6ab132c10c`; docs, knowledge and taskboard updated.
- Not verified: RG DS Plus, DraStic, real hardware, audio, real-pad play, EEPROM power-off saves, a full
  hand-played run from new game to ending.

## 2026-12-16 - Freebuff - WP-7.135: BoTW Handoff 02 pixel face art for Ash, Stevie and Old Man Steve in Legend of Stevie

- Added `ds/engine/stevie3d/source/face_data.h`: three 16 x 16 pixel faces (ASH, STEVIE, OLD MAN STEVE) as editable
  row strings (`.` clear, `0`..`7` palette index) plus 8-colour RGB15 palettes. `draw_face()` in `main.c` draws each
  run of one colour as one solid rect on the bottom screen.
- Title screen draws Ash and Stevie faces in gold frames; slot cards draw Ash for Ash/empty slots and Stevie for a
  Stevie slot; the talk line draws Old Man Steve's white hair/beard face and Stevie's auburn hair face.
- New `ds/engine/stevie3d/face_check.py` passes all checks (title faces, empty slot faces, Old Man Steve talk face,
  ghost talk face, Stevie slot card face, no Ash face on the Stevie card). Shots `shots/stevie3d_face_title.png`,
  `stevie3d_face_slots_empty.png`, `stevie3d_face_slots_stevie.png`, `stevie3d_face_talk_steve.png`,
  `stevie3d_face_talk_ghost.png` and hand-built pixel reference sheet `shots/stevie3d_face_reference.png`.
  Regressions: `tune_check.py` 38/38, `cook_check.py` 29/29, `chem_check.py` 34/34, `shrine_check.py` 36/36,
  `camp_check.py` 27/27, `region_check.py` 50/50.
- ROM 297,860 B md5 `58ba96687c7d9c9284d259c3e14fcaff`; zip 7,709,963 B md5 `af234111f0f3aa82fa1a41d781b09e9f`
  (`unzip -t` clean, NDS md5 inside matches, `README.txt` updated); docs, knowledge and taskboard updated.
- Not verified: RG DS Plus, DraStic, real hardware, audio, real-pad play, EEPROM power-off saves; faces are 2D
  bottom-screen art, not 3D models.

## 2026-12-16 - Freebuff - WP-7.134: BoTW Handoff 02 live TUNE rows for cook, chemistry, shrine and camp values in Legend of Stevie

- Added TUNE rows 71-80 (`TUNE_N` 81): `COOK TIME SEC` (0.5-4.0, default 2.0), `REGROW TIME SEC` (10-80, default
  60), `DISH CAP PER RECIPE` (1-4, default 3), `FIRE/WATER/ICE/SHOCK/WIND STATUS SEC` (1-8, defaults 4/6/3/3/3),
  `BURN DAMAGE PER SEC` (1-8, default 4) and `CAMP CHEST MAX HP` (5-40, default 20), alongside existing rows 69/70
  `SHRINE STAMINA +` and `SHRINE GLYPHS NEEDED`. `chemT[1..5]` and `chemBurnDps` are now live variables read by
  `chem_apply` and `foe_update`; `cookTime`, `ingRegrow`, `dishCap`, `shrineStamina`, `shrineNeed` and `campReward`
  are written directly by `tune_set`.
- New values pack into 29 spare slot bits plus a flag bit (byte 24, upper bits of look bytes 86/87/89/91, byte 80
  bit 7, byte 84 bit 7, byte 85 bits 6-7, ingPack bits 30-31; `SV_SLOT` stays 96, settings 224; old saves load
  defaults).
- New `ds/engine/stevie3d/tune_check.py` passes all checks: every new row changes its live value next frame, cook
  time 4.0 s sets `brewT` 4.0, fire timer 8 s leaves a 7.7 s burn at 7 dps (hp 82 -> 76), camp chest grants +35 max
  HP, 2 glyphs clear shrine 1 for +30 stamina, and all values round-trip through save/RETURN TO MENU/slot 1 reload.
  Shot `shots/stevie3d_tune_new_rows.png`. Regressions: `cook_check.py` 29/29, `chem_check.py` 34/34,
  `shrine_check.py` 36/36, `camp_check.py` 27/27, `region_check.py` 50/50.
- ROM 295,812 B md5 `829e01dd25ae4d46f8828c16164fadff`; zip 7,708,810 B md5 `af80b2e9270e16c6575d183955f6aa0a`
  (`unzip -t` clean, NDS md5 inside matches, `README.txt` updated); docs, knowledge and taskboard updated.
- Not verified: RG DS Plus, DraStic, real hardware, audio, real-pad play, EEPROM power-off saves; data tables are
  still C files, not editable on screen.

## 2026-12-16 - Freebuff - WP-7.133: BoTW Handoff 02 eight regions, region tokens and spin attack in Legend of Stevie

Owner: "continue implementing all the plans until they've all been put into the game" (Handoff 02 v2 after WP-7.132).
Claim commit `aaa02ef3` pushed to `main` before the work.

1. **Scope.** Sixth slice of Handoff 02 v2: eight named regions, discovery, collectibles and an ability upgrade. The
   build stays a **vertical slice / prototype**, not the complete Handoff 02 game; expanded combat, dungeons/other
   abilities, edit-on-screen data files and face art are still open (listed in `docs/LEGEND_OF_STEVIE_BOTW2.md`).
2. **Data table.** New `ds/engine/stevie3d/source/region_data.h`: `REGION_DEF[8]` with names and one token position
   each. Plateau split 4 x 2: 96 m columns across x -192..192 and two 192 m rows (north z >= 0, south z < 0). North:
   SUNKEN DESERT, WHISPER GROVE, PLATEAU HEART, GREENWILD GROVE. South: ASHEN WILDS, TOWER HILLS, SOUTH FIELDS,
   STARFALL SPIRE.
3. **Engine (`ds/engine/stevie3d/source/main.c`).** `regionMask`, `tokenMask`, `regionCur`, `spinUnlocked`,
   `region_at`, `region_count`, `token_count`; `spinTime` 0.55 s. `landmarks_update` (at the top, so cook/shrine/tower
   messages win in the same frame) shows `REGION: <NAME> - DISCOVERED` on first entry and `REGION: <NAME>` later,
   sets the discovered bit, and collects a token within 1.8 m (`REGION TOKEN n/8: <REGION>`; eighth shows
   `TOKEN 8/8 - SPIN ATTACK UNLOCKED (HOLD A)` and sets `spinUnlocked`). `draw_region_tokens` draws uncollected
   tokens as two crossed gold quads within 26 m. Spin attack: step A hold >= 0.55 s calls `start_swing(2)` when
   unlocked (cost 35 stamina, 2 wear, `swHeavy == 2`); `sw_angle` does a full turn; `combat_update` uses 3.6 m reach
   and `minDot = -1.01f` (all around) for foes, glyphs, runes and guardians, heavy damage 36 to foes. MAP page shows
   current region name, `REGIONS x/8`, `TOKENS y/8`, region boundary lines and gold token markers. Save: regions in
   slot byte 19 (was unused high byte of `dur`), tokens in slot byte 25 (was unused high byte of `dish_total`), both
   written as single bytes; `spinUnlocked` derived from `tokenMask == 0xFF`; `SV_SLOT` stays 96, settings 224.
4. **Build and pack.** Release ROM `ds/engine/stevie3d/nr_stevie3d.nds` **294,788 B md5
   `5a84d4a458ce82d4e20971d63ad0d26a`**, copied to `downloads/ROMs_2026-12-15/roms/NDS/Legend of Stevie.nds`; zip
   `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` rebuilt (**7,706,313 B md5
   `87401e221c24ca697bca5c1bf7f42946`, `unzip -t` clean**, NDS md5 inside matches, `README.txt` has WP-7.133); both
   READMEs updated.
5. **Seen in DeSmuME.** New `ds/engine/stevie3d/region_check.py` (release ROM, all checks pass): spawn discovers
   region 2 PLATEAU HEART (`REGION: PLATEAU HEART - DISCOVERED`), no tokens and spin locked; before unlock a long A
   hold is a heavy swing (swHeavy 1) that misses a foe behind Ash; walking into each of the eight regions shows its
   name and marks it discovered (mask 0xff); eight tokens collected in order (`REGION TOKEN n/8: <REGION>`), eighth
   shows `TOKEN 8/8 - SPIN ATTACK UNLOCKED (HOLD A)`; after unlock a long A hold starts the spin (swHeavy 2) and hits
   the foe behind Ash for 36 (hp 100 -> 64); save/RETURN TO MENU/slot 1 reload restores regions 0xff, tokens 0xff and
   spin unlocked, and the spin still hits after reload; SELECT opens the MAP page with the slate. Shots:
   `shots/stevie3d_region_banner.png`, `stevie3d_region_token.png`, `stevie3d_region_spin.png`,
   `stevie3d_region_map.png`. Regressions on the same ROM: `camp_check.py` 30/30, `chem_check.py` 34/34,
   `cook_check.py` 30/30, `shrine_check.py` 35/35 pass.
6. **Limits and lessons.** The check teleports and sets foe state/hp through ELF symbols for setup; region/token
   logic, A hold, spin hit, HUD, save and reload run through the game; shipped ROM has no test hooks. Region logic
   first ran at the end of `landmarks_update` and overwrote the `COOKED ...` message on the same frame (cook_check
   failed); it now runs at the top so cook/shrine/tower messages win. Spin `minDot` had to be -1.01f because a foe
   directly behind Ash gives dot exactly -1.0 and strict `>` missed it. The emulator advances about half a game step
   per `cycle`, so the spin test holds A for 100 cycles (not 40) to pass 0.55 s, and HUD shots wait 20 cycles for the
   10 Hz bottom-screen refresh. Not verified: RG DS Plus, DraStic, real hardware, audio by ear, real-pad play, EEPROM
   power-off saves, walking all regions by pad, spin on groups/guardians/glyphs, region data editable on screen. Docs
   (BOTW2, LEGEND_OF_STEVIE, BOTW, SESSION_LOG), joy-knowledge files, `ds/kit/nrknowledge.js`, `ds/kit/nrfixes.js`,
   `docs/plan/tasks.json` (WP-7.133 done) and the taskboard updated.

## 2026-12-16 - Freebuff - WP-7.132: BoTW Handoff 02 enemy camps (linked guards, tent/fire, reward chest, saved flags) in Legend of Stevie

Owner: "continue implementing all the plans until they've all been put into the game" (Handoff 02 v2 after WP-7.131).
Claim commit `16e4112e` pushed to `main` before the work.

1. **Scope.** Fifth slice of Handoff 02 v2: enemy camps and expanded combat. The build stays a **vertical slice /
   prototype**, not the complete Handoff 02 game; expanded combat, regions/dungeons/abilities, edit-on-screen data
   files and face art are still open (listed in `docs/LEGEND_OF_STEVIE_BOTW2.md`).
2. **Data table.** New `ds/engine/stevie3d/source/camp_data.h`: `CAMP_DEF[3]` (SOUTH CAMP 60,-20 husk+archer; WEST
   CAMP -70,-10 husk+brute; NORTH CAMP 70,60 archer+brute), `CAMP_POST[2][3][2]` patrol offsets, `CAMP_WAKE` 10 m,
   tent/fire/chest offsets.
3. **Engine (`ds/engine/stevie3d/source/main.c`).** `FOE_ALL = FOE_N + CAMP_N * CAMP_GUARDS` (9); `foe` and `swHit`
   arrays grow to `FOE_ALL`; `Foe` gains `camp`/`campSlot`; `foe_post`/`foe_init_all` helpers; camp guards use the same
   state machine, sword hits, parry and chemistry reactions. `campCleared[3]`, `campChest[3]`, `campReward` (20.0f,
   global), `swHitCamp[3]`. `combat_update`: wakes both guards of an uncleared camp within 10 m (`<CAMP> ALERT - GUARDS
   WAKE`), marks a camp cleared when both guards are dead (`<CAMP> CLEARED - OPEN ITS CHEST`), camp chest swing check
   (locked message `CAMP CHEST IS LOCKED - CLEAR THE CAMP`; cleared chest opens once for `campReward` max HP, message
   `<CAMP> CHEST: MAX HP +20`). `foe_update`: cleared camp guards stay dead; far camp guards skip update (>40 m) to
   keep frame pacing. `start_swing`: aim assist prefers cleared unopened camp chests within 3 m; resets `swHitCamp`.
   `draw_camps`: tent, camp fire and chest (lid opens) within 26 m. Save: cleared flags byte 80 bits 4-6, chest flags
   byte 81 bits 6-7 and byte 84 bit 6; `SV_SLOT` stays 96, settings 224. `reset_game_state` clears camp flags.
4. **Build and pack.** Release ROM `ds/engine/stevie3d/nr_stevie3d.nds` **292,740 B md5
   `98f1b5c647dc10cb8c2aec5a14ab9228`**, copied to `downloads/ROMs_2026-12-15/roms/NDS/Legend of Stevie.nds`; zip
   `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` rebuilt (**7,704,107 B md5
   `66cc1a163905f1a8c303d5ad2272c607`, `unzip -t` clean**, NDS md5 inside matches, `README.txt` has WP-7.132); both
   READMEs updated.
5. **Seen in DeSmuME.** New `ds/engine/stevie3d/camp_check.py` (release ROM, 30 checks, all pass): new game camps
   closed, camp 1 guards husk 100 HP + archer 70 HP on patrol; walking into camp 1 wakes both together (`SOUTH CAMP
   ALERT - GUARDS WAKE`); locked chest stays closed and shows `CAMP CHEST IS LOCKED - CLEAR THE CAMP`; both guards
   fall to real A swings (hp set to 1 for setup), camp marked cleared (`SOUTH CAMP CLEARED - OPEN ITS CHEST`); swing
   at cleared chest opens it for maxhp 120 (`SOUTH CAMP CHEST: MAX HP +20`), second swing grants nothing; save/RETURN
   TO MENU/slot 1 reload keeps camp 1 cleared, chest opened, maxhp 120 and both guards down while camps 2 and 3 stay
   open; camps 2 and 3 wake both guards together (`WEST CAMP ALERT - GUARDS WAKE`, `NORTH CAMP ALERT - GUARDS WAKE`).
   Shots: `shots/stevie3d_camp_alert.png`, `stevie3d_camp_cleared.png`, `stevie3d_camp_chest.png`. Frame pacing at
   the three camp centres 57-58 game frames per 65 cycles. Regressions on the same ROM: `chem_check.py` 34/34,
   `cook_check.py` 30/30, `shrine_check.py` 35/35 pass.
6. **Limits and lessons.** The check teleports and sets guard hp to 1 through ELF symbols for setup; swings, hits,
   camp logic, HUD, save and reload run through the game; shipped ROM has no test hooks. Slot byte 83 is not free: it
   is the high byte of `staminaMax` at bytes 82-83, so camp flags went into spare bits of bytes 80, 81 and 84. Far
   camp guards initially ran `ground()` and patrol math every frame and halved frame pacing at the fire stone (burn
   tick failed); they now skip update beyond 40 m and chem passes again. Not verified: RG DS Plus, DraStic, real
   hardware, audio by ear, real-pad play, EEPROM power-off saves, full-health camp fights, camps 2 and 3 cleared end
   to end, camp data editable on screen. Docs (BOTW2, LEGEND_OF_STEVIE, BOTW, SESSION_LOG), joy-knowledge files,
   `ds/kit/nrknowledge.js`, `ds/kit/nrfixes.js`, `docs/plan/tasks.json` (WP-7.132 done) and the taskboard updated.

## 2026-12-16 - Freebuff - WP-7.131: BoTW Handoff 02 shrine puzzles (glyph locks, element requirements, vessels, TUNE rows) in Legend of Stevie

Owner: "continue implementing all the plans until they've all been put into the game" (Handoff 02 v2 after WP-7.130).
Claim commit `93a449b8` pushed to `main` before the work; it also added WP-7.132 to WP-7.135 to the plan for the
remaining Handoff 02 v2 areas (enemy camps, eight regions/collectibles/abilities, on-screen data controls, face art).

1. **Scope.** Fourth slice of Handoff 02 v2: proper shrine puzzles and rewards. The build stays a **vertical slice /
   prototype**, not the complete Handoff 02 game; camps/expanded combat, full regions/dungeons/abilities, edit-on-screen
   data files and face art are still open (listed in `docs/LEGEND_OF_STEVIE_BOTW2.md`).
2. **Data table.** New `ds/engine/stevie3d/source/shrine_data.h`: `SHRINE_PUZ[4]` with three glyphs per shrine as
   pad offsets and required element (0 any; PLATEAU any/any/any; GROVE FIRE/any/any; RIDGE FIRE/ICE/any; EAST
   FIRE/WATER/ICE).
3. **Engine (`ds/engine/stevie3d/source/main.c`).** `shrineGlyph[4][3]`, `swHitGlyph[4][3]`, `shrineStamina` (25),
   `shrineNeed` (3), `shrine_glyphs_done`, `shrine_puzzle_solved`, `light_glyph` (element check, progress/solved
   messages). `start_swing` aim assist prefers an unlit glyph within 3 m; `combat_update` lights glyphs in the swing
   arc; `landmarks_update` keeps a shrine sealed until enough glyphs are lit and then clears it for `shrineStamina`;
   `draw_shrine` draws glyphs as two crossed coloured quads plus a lit base; SHRN page shows `G<lit>/<needed>`.
   TUNE rows `SHRINE STAMINA +` (5-100 step 5) and `SHRINE GLYPHS NEEDED` (1-3), `TUNE_N` 71. Save uses spare bits
   in slot bytes 12-16 and 81/84/85 (shrine 1 glyphs byte 16 bits 4-6; shrine 2/3/4 glyphs bytes 81/84/85 bits 3-5;
   glyph count code byte 13 bits 6-7; stamina index byte 12 bit 7, byte 14 bit 7, byte 15 bits 6-7, byte 16 bit 7);
   old saves load 3 glyphs and +25 stamina; `SV_SLOT` stays 96, settings 224.
4. **Build and pack.** Release ROM `ds/engine/stevie3d/nr_stevie3d.nds` **290,692 B md5
   `a3773ef4841f36fd08d0c98d073a83cd`**, copied to `downloads/ROMs_2026-12-15/roms/NDS/Legend of Stevie.nds`; zip
   `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` rebuilt (**7,701,910 B md5
   `4f151252e9f40dca8e5e9d44daef7f14`, `unzip -t` clean**, NDS md5 inside matches, `README.txt` has WP-7.131); both
   READMEs updated.
5. **Seen in DeSmuME.** Release ROM boots title (frame 120). New `ds/engine/stevie3d/shrine_check.py` (release ROM,
   35 checks, all pass, real A-button swings): sealed pad message; three swings light shrine 1 glyphs with progress
   and solved messages; stepping on the pad clears shrine 1 (STAM 125); plain sword refused on shrine 2's fire glyph
   (`GLYPH NEEDS FIRE SWORD`); FIRE stone + swing lights it; save/RETURN TO MENU/slot 1 reload keeps shrine 1 cleared,
   glyph progress `[1,1,1]`/`[1,0,0]` and FIRE sword; shrine 2 clears (STAM 150); ICE refused on shrine 4's fire glyph
   and lights its ice glyph; SELECT reaches TUNE, `SHRINE STAMINA +` bumps to 30, `SHRINE GLYPHS NEEDED` drops to 2,
   and both reload. Shots: `shots/stevie3d_shrine_glyphs.png`, `stevie3d_shrine_cleared.png`,
   `stevie3d_shrine_tune.png`. Regressions on the same ROM: `chem_check.py` 34/34 pass, `cook_check.py` 30/30 pass.
6. **Limits and lessons.** The check teleports through ELF symbols for setup; swings, glyph logic, HUD, TUNE input,
   save and reload run through the game; shipped ROM has no test hooks. First glyph draw used three boxes per glyph
   and pushed frames near the fire stone over one VBlank (game frames halved, `chem_check` burn tick failed); glyphs
   are now two crossed quads plus a small lit base and frame pacing matches WP-7.130 at the fire stone (57 frames per
   65 cycles). The solved message first used a string literal while the test read `msgBuf`; it now writes `msgBuf`.
   Not verified: RG DS Plus, DraStic, real hardware, audio by ear, real-pad play, EEPROM power-off saves, walking the
   plateau by pad, shrine 3 RIDGE cleared end to end, glyphs editable on screen. Docs (BOTW2, LEGEND_OF_STEVIE, BOTW,
   SESSION_LOG), joy-knowledge files, `ds/kit/nrknowledge.js`, `ds/kit/nrfixes.js`, `docs/plan/tasks.json` (WP-7.131
   done) and the taskboard updated.

## 2026-12-16 - Freebuff - WP-7.130: BoTW Handoff 02 elemental chemistry (charge stones, reactions, rain combos) in Legend of Stevie

Owner: "continue" (Handoff 02 v2 after WP-7.129). Claim commit `c18bec69` pushed to `main` before the work.

1. **Scope.** Third slice of Handoff 02 v2: elemental chemistry. The build stays a **vertical slice / prototype**,
   not the complete Handoff 02 game; camps/expanded combat, proper shrine puzzles, full regions/dungeons/abilities,
   edit-on-screen data files and face art are still open (listed in `docs/LEGEND_OF_STEVIE_BOTW2.md`).
2. **Data table.** New `ds/engine/stevie3d/source/chem_data.h`: elements `ELEM_NONE/FIRE/WATER/ICE/SHOCK/WIND` with
   `CHEM_NAME`, `CHEM_SHORT`, `CHEM_COL` (RGB15), `CHEM_T` status seconds `{0,4,6,3,3,3}`, `CHEM_BURN_DPS` 4.0,
   `CHEM_NODE_DEF[5]` charge stones (FIRE -24,6; WATER 34,8; ICE -40,22; LIGHTNING 40,30; WIND 4,48) and
   `CHEM_REACT[6][6]` rows carried x incoming `{name, kind, dmg, radius, elem, elemT}`. Kinds: `RX_NONE`, `RX_STEAM`,
   `RX_CHAIN`, `RX_SPREAD`, `RX_FREEZE`, `RX_SHATTER`, `RX_MELT`, `RX_BLOWOUT`. Reactions include STEAM BURST,
   THE ICE MELTS, FLAME SHOCK, WILDFIRE (22 dmg, 8 m, FIRE 5 s), FROZEN SOLID (16 dmg, freeze 4 s), CHAIN SHOCK
   (30 dmg, 8 m, half to other foes in radius), BLOWN DRY, ICE SHATTERS, FROST GALE (14 dmg, 5 m, ICE 4 s),
   STATIC BURST, GALE SHOCK.
3. **Engine (`ds/engine/stevie3d/source/main.c`).** `swordElem` (saved in slot `f3` bits 3-5, >5 loads as 0); `Foe`
   gained `elem`, `elemT`, `burnAcc` (size 76, offsets 64/68/72); `foe_kill_check` shared death path; `chem_status`
   and `chem_apply` (rain/storm wetness via `look_is_wet()` counts as carried WATER; reaction lookup, damage,
   radius spread/chain, status, knockback, message, kill check); `hit_foe` calls `chem_apply` on unblocked hits and
   gives frozen foes +50% sword damage; `foe_update` ticks status, burn damage (with kill check) and returns early
   while frozen; `story_update` charges `swordElem` within 1.6 m of a stone; `draw_chem_nodes` draws five 1.6 m
   stone pillars with bobbing crystals and a charged ring; foes and the sword blade tint by element; INV shows
   `SWORD <SHORT>`. Reset/migration on new game, old saves, slot start, world setup and boot. `SV_SLOT` stays 96,
   settings 224 bytes, slot bytes 92-95 untouched.
4. **Build and pack.** Release ROM `ds/engine/stevie3d/nr_stevie3d.nds` **287,620 B md5
   `76ccc684a877ab24339c3910aa4883f1`**, copied to `downloads/ROMs_2026-12-15/roms/NDS/Legend of Stevie.nds`; zip
   `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` rebuilt (**7,699,250 B md5
   `8605c64de5f1cce228f325a4c22028c9`, `unzip -t` clean**, NDS md5 inside matches, `README.txt` has WP-7.130); both
   READMEs updated.
5. **Seen in DeSmuME.** Release ROM boots title (frame 120). New `ds/engine/stevie3d/chem_check.py` (release ROM,
   34 checks, all pass, using real A-button swings): fire stone -> `SWORD CHARGED: FIRE` -> `SWORD FIRE`, hit gives
   `HUSK IGNITES` and burn ticks 83 -> 79; rain + lightning stone + hit gives `CHAIN SHOCK` (husk 100 -> 54, brute
   within 8 m 180 -> 165); water then ice gives `HUSK IS SOAKED` then `FROZEN SOLID` and the frozen husk does not
   move for 0.5 s; fire then wind gives `WILDFIRE` (brute 180 -> 153 and burning); pause -> RETURN TO MENU -> slot 1
   reload restores `swordElem == 5` (WIND); ice stone switches to ICE. Shots copied to `shots/stevie3d_chem_stone.png`
   (wind stone pillar, `SWORD ICE`), `stevie3d_chem_fire_sword.png`, `stevie3d_chem_chain_shock.png`,
   `stevie3d_chem_frozen.png` (`FROZEN SOLID`), `stevie3d_chem_wildfire.png` (`WILDFIRE`). Also re-ran
   `cook_check.py` on the same ROM (30 checks, all pass).
6. **Limits.** The check writes player position, weather variables and foe structs (position, hp, state, status)
   through ELF symbols for teleports/setup; swings, hits, reactions, ticks, HUD, save and reload run through the
   game's own code. The shipped ROM has no test hooks. First evidence shots showed `BLOCKED` while `msgBuf` held the
   reaction text: `msg` can point at a string literal and a nearby guarding brute's blocked hit overwrote the shown
   message; the test now keeps the brute 4-5 m from the primary (inside the 8 m reaction radius, outside sword
   reach). Charge stones were first too short and hidden by slopes, so they are now 1.6 m pillars. Not verified: RG
   DS Plus, DraStic, real hardware, audio by ear, real-pad play, EEPROM power-off saves, statuses/reactions on
   archers or guardians, walking the map by pad, grass fire / ice blocks / metal lightning (not built). Chemistry is
   a C table not yet editable on screen. Docs (BOTW2, LEGEND_OF_STEVIE, BOTW, SESSION_LOG), joy-knowledge files,
   `ds/kit/nrknowledge.js`, `ds/kit/nrfixes.js`, `docs/plan/tasks.json` (WP-7.130 done) and the taskboard updated.

## 2026-12-16 - Freebuff - WP-7.129: BoTW Handoff 02 cooking (named ingredients, recipes, cookbook, dish effects) in Legend of Stevie

Owner: "continue" (Handoff 02 v2 after WP-7.128). Claim commit `bf7c8c08` pushed to `main` before the work.

1. **Scope.** Second slice of Handoff 02 v2: cooking with named ingredients and recipes. The build stays a
   **vertical slice / prototype**, not the complete Handoff 02 game; elemental chemistry, camps/expanded combat,
   proper shrine puzzles, full regions/dungeons/abilities, edit-on-screen data files and face art are still open
   (listed in `docs/LEGEND_OF_STEVIE_BOTW2.md`).
2. **Data table.** New `ds/engine/stevie3d/source/cook_data.h`: `ING_DEF[6]` (MEADOW HERB, SUN PEPPER, STOUT SHROOM,
   STORM BERRY, FROST MINT, HEART BEET with colour and world x/z) and `REC_DEF[6]` (HEARTY STEW, SPICY SKEWER, STORM
   TONIC, FROST ELIXIR, EMBER BROTH, TRAIL MIX with two ingredient indices, heal, stamina, hearts and cold seconds).
3. **Engine (`ds/engine/stevie3d/source/main.c`).** `ingState` 0 ready / 1 bag / 2 used, `ingT` regrow timer
   (`ingRegrow` 60 s), `dishCount[REC_N]` (`dishCap` 3 per recipe), `recipe_ready()`, `coldShieldT`. `story_update`
   picks ingredients by walking over them (`PICKED <name>`); `landmarks_update` regrows used nodes, cooks the first
   matching recipe at the campfire (`COOKED <name>`, `cookTime` 2 s), auto-eats the first stored dish below 35% HP
   with its heal/stamina/heart/cold effect and message, and cold guard blocks the high-altitude cold damage.
   `draw_ingredients` draws the six plants; INV shows INGREDIENTS, DISHES, `CAMPFIRE: <name>` and `COLD nS`.
4. **Cookbook page.** Tab bar is now 7 tabs (INV, MAP, SHRN, LEVEL, TUNE, STORY, COOK); `PG_COOK` = 6, `page_cycle`
   counts to `PG_COOK + 1`, touch tabs and SELECT reach it. `cook_page()` lists recipes (name, effect, pair, count)
   on the left and ingredients (name, READY IN WILD / IN BAG / REGROW nS) on the right, with the next recipe
   highlighted gold.
5. **Save.** Slot bytes 92-95 pack 6 ingredient states (2 bits each) + 6 dish counts (3 bits each) = 30 bits;
   `SV_SLOT` stays 96 and the settings record stays 224 bytes. Old saves load with all ingredients ready and no
   dishes. Byte 24 keeps the legacy dish total for old readers.
6. **Build and pack.** Release ROM `ds/engine/stevie3d/nr_stevie3d.nds` **284,548 B md5
   `fbd7f84f153ddd4400ac862252b90071`**, copied to `downloads/ROMs_2026-12-15/roms/NDS/Legend of Stevie.nds`; zip
   `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` rebuilt (**7,696,304 B md5
   `cac464a59f3b2537c75c0c78d233dd31`, `unzip -t` clean**, NDS md5 inside matches, README has WP-7.129); both
   READMEs updated.
7. **Seen in DeSmuME.** Release ROM boots title (frame 120). New `ds/engine/stevie3d/cook_check.py` (release
   ROM, 30 checks, all pass): new game has all ingredients ready and no dishes; walking onto MEADOW HERB and HEART
   BEET picks them; campfire cooks HEARTY STEW and consumes both; SUN PEPPER + STOUT SHROOM cooks SPICY SKEWER;
   pause -> RETURN TO MENU -> slot 1 reload restores dishes `[1,1,0,0,0,0]` and states `[2,2,2,0,0,2]`; SELECT
   reaches COOK page 6; low HP eats HEARTY STEW (max HP 100 -> 110, HP 20 -> 100) then SPICY SKEWER (cold guard
   89.8 s, stamina +30 on top of passive regen); used ingredients regrow to ready while bag items stay. Shots:
   `shots/stevie3d_cook_page.png`, `shots/stevie3d_cook_cooked.png`, `shots/stevie3d_cook_cold_guard.png`. The
   script writes positions/state through ELF symbols for teleports and setup; the shipped ROM has no test hooks.
8. **NOT VERIFIED.** RG DS Plus, DraStic, real hardware, audio by ear, real-pad play; cartridge EEPROM power-off
   saves (no save chip reported in DeSmuME here); cooking by walking the whole plateau by pad; cold guard by standing
   in the cold band for its full 90 s; recipes are not editable on screen yet.

## 2026-12-16 - Freebuff - WP-7.128: BoTW Handoff 02 look foundation in Legend of Stevie

Owner: "this is how I want you to expand upon the game" (attached `Legend_of_Stevie_Freebuff_Handoff_02_BOTW_Features_DS_v2.md`).

1. **Scope.** This is the first slice of Handoff 02 v2: the look foundation (time/weather presets, sky, haze,
   particles, wet climbing). The build remains a **vertical slice / prototype**, not the complete Handoff 02 game;
   chemistry, camps/combat, cooking, shrine puzzles, regions/dungeons/abilities and data files are still open and
   listed in `docs/LEGEND_OF_STEVIE_BOTW2.md`.
2. **Presets.** New `ds/engine/stevie3d/source/look_data.h`: 4 times x 5 weathers = 20 explicit rows (sky, horizon,
   sun, cloud, tint, fog amount, cloud amount, rain, lightning).
3. **Engine (`ds/engine/stevie3d/source/main.c`).** `look_eval`, `look_apply_now`, `look_set_wx`,
   `look_mode_changed`, `look_update` (4-minute day, 45 s weather turn, 2 s crossfade, 5.5 s lightning in storms).
   `shade()` now applies the preset ambient tint; `look_fog_mix2` hazes terrain, mountains, trees and every
   `qbox_sc` prop/actor toward the preset horizon. `draw_sky` draws a camera-centred two-band ring, a two-quad sun/moon
   disc and halo; `draw_clouds` draws up to five billboards; `draw_weather_particles` draws 14 rain / 24 storm streaks
   or 9 pollen motes.
4. **Sky geometry fix.** The first sky ring (800 m), sun (720 m) and clouds (680 m) exceeded the libnds s16 vertex
   limit (SC = 1/64, +/-512 m), so the coordinates wrapped and the sun/clouds never appeared. Sky ring is now 505 m,
   sun/moon 490 m, clouds 430-455 m. The 380/480 m mountain ridges were lowered to 0-7 m peaks so the visible sky
   band is not blocked by the mountain wall; their bases still sit at -90 m behind the terrain.
5. **Wet climbing.** Rain/storm makes climbing slower and costlier: climb speed x0.40 (from 0.55), stamina drain
   26/s (from 18/s), with one message `THE WET SLOPE SLIPS - CLIMBING COSTS MORE`.
6. **Controls and save.** TUNE rows 67-69 are `SKY TIME`, `WEATHER`, `FOG AMOUNT`; the inventory panel header shows
   the current time/weather (`NIGHT STORM`, cyan when wet). Look state is stored in slot bytes 86-91; `SV_SLOT`
   stays 96 and the settings record 224 bytes.
7. **Build and pack.** Release ROM **282,500 B md5 `776ffdb772cccdb672c2ca8302b8b196`**; copied to
   `downloads/ROMs_2026-12-15/roms/NDS/Legend of Stevie.nds`; zip `downloads/Notareal_ROMs_all_updated_2026-12-15.zip`
   rebuilt (**7,693,828 B md5 `0a95516cdaf75abbd969e0a2ba6e751a`, `unzip -t` clean**, NDS md5 inside matches); READMEs
   updated.
8. **Seen in DeSmuME.** Release ROM boots title and SLOT 1, frame 239 shows blue sky gradient, sun and cloud
   (`shots/stevie3d_look_day.png`). Temporary test builds (not shipped): TUNE rows 67-69 show `SKY TIME 0 AUTO`,
   `WEATHER 0 AUTO`, `FOG AMOUNT % 100`; night+storm shows dark sky, moon and rain (`shots/stevie3d_look_night_storm.png`);
   NIGHT STORM survives pause -> RETURN TO MENU -> slot 1 reload in one RAM run; storm climb shows the wet message and
   stamina 88 -> 54 (`shots/stevie3d_look_wet_climb.png`). Checks run before commit.
9. **NOT VERIFIED.** RG DS Plus, DraStic, real hardware, audio by ear, real-pad play; DS hardware fog (haze is manual
   vertex colour); cartridge EEPROM power-off saves (no save chip type reported in DeSmuME here); look beyond spawn,
   day/night/storm frames and dungeons.

## 2026-12-16 - Freebuff - WP-7.127: rock-textured Appalachian mountains and grass-textured Kentucky foothills in Legend of Stevie

Owner: "legend of Stevie the mountains should have Rock textures and the ground should have grass textures making it resemble the foothills of the Appalachian mountains in rural Kentucky"

1. **Why the old textures did not show.** `ds/engine/stevie3d/source/main.c`: the 64 x 64 grass tile stepped only 4 t16
   (0.25 texel) per 2 m cell, so one tile stretched over about 512 m and every cell sampled almost one texel; the
   mountain ring used vertex colours only. The old upload used `glTexImageNtr2D(GL_RGB, ...)` with `GL_TEXTURE_2D`
   toggled around each draw. The working DS engines upload direct 16-bit colour with
   `glTexImage2D(0, 0, GL_RGBA, ...)` and enable `GL_TEXTURE_2D` once after `glInit()`, binding 0 for untextured
   geometry. (`GL_RGB16` is a 16-colour paletted format, not direct colour.)
2. **Grass ground.** New `thash`/`tnoise` seamless value noise and a repainted `mk_grass()` 64 x 64 bluegrass pasture
   tile: deep green base, bright blades, clover patches, dry straw flecks and rare pale wildflowers. Terrain UVs now
   repeat the tile every eight 2 m cells (16 m) aligned to the world grid. `gramp[]` uses valley bluegrass, sunlit
   pasture, upland grass/moss and limestone tones (no snow), slope shading is gentler (max 8), and `terrain_col()`
   map colours match.
3. **Rock mountains.** New `mk_rock()` 64 x 64 limestone/sandstone tile with layered horizontal bedding, tan ledges,
   cool shadow seams, moss/lichen patches and dark cracks. `draw_mountains()` maps two rock tiles per segment and
   layers vertically by ridge height, with a wooded green-gray toe and pale limestone crest. Ridge heights were
   lowered to rolling foothill profiles (front 15 m +/- 6.5 m, back 22 m +/- 9.5 m) and bases dropped to -90 m so
   the terrain hides them without a sky gap.
4. **Texture setup.** Both textures upload with `glTexImage2D(0, 0, GL_RGBA, 64, 64, 0, TEXGEN_TEXCOORD | wrap, px)`
   after `DC_FlushRange`. `main()` enables `GL_TEXTURE_2D` once after `glInit()`; `render()` binds `rockTex` for the
   mountain ring, `grassTex` for terrain and `0` for trees and props.
5. **Build and pack.** Release `ds/engine/stevie3d/nr_stevie3d.nds` **273,284 B md5
   `6c7b59dc1fd5021711b4039c2ec46c01`**, copied to `downloads/ROMs_2026-12-15/roms/NDS/Legend of Stevie.nds`; zip
   `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` rebuilt (**7,686,447 B md5
   `2e262f7a870280664c073afe35b06568`, `unzip -t` clean**, Stevie NDS md5 inside matches); both READMEs updated.
6. **Seen in DeSmuME (release ROM).** Boot title, SLOT 1 and frame 239 show tiled green grass ground and layered
   limestone rock ridges; shot `shots/stevie3d_appalachian_foothills.png`. Checks: `test_fixes` 25/0,
   `test_knowledge` 41/0, `test_tasks` 36/0, `test_docs` 86/0, `test_rom_markers` 34/0, `test_packfile` 14/0,
   `gen_taskboard --check` clean, `git diff --check` clean.
7. **NOT VERIFIED.** The RG DS Plus, DraStic and real hardware; the look beyond the spawn and first 250 frames, and
   in dungeons; the DS 3D core's actual texture filtering on the device.

## 2026-12-16 - Freebuff - WP-7.126: three save slots for ICW, Tony Soprano Pro Skater and Moonlight Holler

Owner: "Add three in-game save slots to ICW, Tony Soprano Pro Skater and Moonlight Holler, with a slot picker at the
title screen and saving from the pause menu, the same way Legend of Stevie does."

1. **ICW Indie Promotion (`ds/icw_source`).** `save.c` was rewritten for three slots: `ICW_SAVE_SLOTS 3`. Type 2/3
   cart chips keep raw 512-byte records at 1024 / 1536 / 2048 (type 2/3 alignment; type 3 erases sector 0 and
   rewrites all three). Type 1 (4 Kbit) packs each 456-byte `SaveData` with a small RLE format into 156 bytes at
   0 / 168 / 336; the old raw record at byte 0 is migrated into slot 1 when it fits, otherwise that slot falls back
   to FAT/RAM. FAT fallback uses `/icw_save.bin` (slot 1, old name), `/icw_save_2.bin` and `/icw_save_3.bin`. A
   small RAM mirror cache keeps all three 456-byte records when no chip or FAT answers. `caw.c` gained slot scan,
   load, new, erase, reset-all and "save active slot"; `caw_init` scans slots and resets defaults. `main.c` shows a
   SLOT 1/2/3 picker at boot (UP/DOWN + A, touch, X twice to erase; each row shows wrestler name, day, money and
   story progress) and returns to it from pause. `world.c` pause is now RESUME / SAVE GAME / HANDHELD (if owned) /
   RETURN TO MENU; SAVE GAME writes the active slot and says `SAVED` or `SAVED THIS RUN ONLY`, RETURN TO MENU saves
   and returns to the picker (also from story mode). Temporary save buffers were moved from static data to stack
   so the EWRAM image links with room to spare.
2. **Tony Soprano Pro Skater DS (`ds/engine/skate3d/source/skate3d.c`).** The save block is a `TSS1` settings record
   at 0 plus three slot records: type 1 at 64 / 128 / 192, type 2 at 1024 + 128*i, type 3 at 1024 + 256*i with a
   sector-0 rewrite of all slots; a RAM mirror covers a missing chip. After PRESS START the title screen has a
   SLOT 1/2/3 picker (A load/new, B back, X twice to erase, UP/DOWN or touch). Pause is RESUME / SAVE GAME /
   END RUN / RETURN TO MENU; SAVE GAME writes the active slot and shows `SAVED` or `SAVED THIS RUN ONLY`; RETURN
   TO MENU saves and returns to the picker via `title_skip = 2`. Loading a slot only marks `look_dirty` when the
   skater changed, so the park does not rebuild when it does not need to.
3. **Moonlight Holler DS (`ds/engine/moonlight3d/source/main.c`).** The title screen is now the three-slot picker
   (SLOT 1/2/3, UP/DOWN + A or touch to load/new, X twice to erase) with EXPLORE FULL MAP as a quick new game.
   Slots use `/moonlight.sav` (old save, slot 1), `/moonlight_2.sav` and `/moonlight_3.sav` with a RAM mirror.
   Pause is RESUME / SAVE GAME / RETURN TO MENU; SAVE GAME writes the active slot, RETURN TO MENU saves and returns
   to the picker. START now toggles pause and resume properly (the first pass caught START while paused in the
   open-pause check; fixed and checked).
4. **Build and pack.** ICW `ds/icw_source/icw.nds` **2,273,668 B md5 `eabeb2df3e7378ebb0e4f5ad3fa6c8d0`**; Tony
   `ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds` **592,260 B md5 `166114b213e3d94dd18be803e635015e`**
   (N64 `glorified_crew.z64` unchanged md5 `5d95c20bc59aa7a2dc4e06dce28fb2f7`); Moonlight
   `ds/engine/moonlight3d/nr_moonlight3d.nds` **387,460 B md5 `4bb7cb1e1dd9d8d189ba705b3180890b`**. All three were
   copied into `downloads/ROMs_2026-12-15/roms/NDS/`, the pack zip
   `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` rebuilt (**7,685,589 B md5
   `1064cb1b1e3dced55add5adc0663ed7e`, `unzip -t` clean**), and both READMEs updated.
5. **Seen in DeSmuME (release ROMs, RAM mirror only).** ICW: boot picker drew; A picked SLOT 1; Explore -> STEVE
   entered town; pause SAVE GAME set `save_status 1`, `sv_valid[0] 1`, `sv_len0 456`; pause RETURN TO MENU went
   back to the picker showing `SLOT 1 THE ROOKIE / DAY 1 / $120 / STORY 0/8`. Tony: PRESS START opened the picker;
   A picked SLOT 1 and started play; pause SAVE GAME set `sv_ram_ok` bit 0 and `activeSlot 0`; RETURN TO MENU
   returned to the picker. Moonlight: boot picker showed three empty slots; START paused, START again resumed,
   pause SAVE GAME set `slotOk [1,0,0]`; RETURN TO MENU returned to the title and A reloaded play; the START
   resume path was re-checked after the fix.
6. **Checks.** `test_fixes.js`, `test_knowledge.js`, `test_tasks.js`, `test_docs.js`, `test_skate_pro.js`,
   `test_skate_thps.js`, `test_moonlight.js`, `test_moonlight_core.c`, `test_packfile.js` and
   `test_rom_markers.js` pass. `test_skate_levels.js` has one failure: the N64 template ROM timestamp is older
   than `ds/engine/skate64/source/skate64.c` (pre-existing, file not changed here).
7. **NOT VERIFIED.** DraStic, the RG DS Plus and real hardware. DeSmuME returns chip type -1 and no FAT here, so
   saving across a power-off was not seen for any of the three games: ICW type 1/2/3 chip records, RLE packing,
   old-save migration and FAT slot files; Tony chip slots and type 3 rewrite; Moonlight FAT slot files. Slots 2/3
   and the X-twice erase path were not each walked in the emulator. ICW type 1 packs a save in 156 bytes; a late
   save that packs larger falls back to FAT and then to the RAM mirror.

## 2026-12-16 - Freebuff - WP-7.125: ICW town NPCs stay drawn to 20 m with a lean street body

Owner: "In ICW town the NPCs now disappear 14 m from the player, while the camera can still see them out to 40 m, so
they will pop in and out as I walk. Keep them drawn to the old 20 m distance and cut their cost another way so the
town frame stays under the DS budget."

1. **Range restored.** `ds/icw_source/source/world.c`: NPC cull is 20 m squared (was 14 m) plus the same `in_view()`
   cone, so people draw out to the old 20 m in front of the camera; the camera still sees to 40 m.
2. **Cost cut with a lean street body, not distance.** New third body level (`wr_lod = 2`) in `wrestler.c`;
   `Look.dl` grew 16 -> 24 pointers and the street lists are recorded lazily into `dl[16..22]` only for looks drawn
   as street NPCs (pool used 63,752 of 190,000 words after a full Lakewood scan, no truncation). It keeps the pose
   rig, colours and silhouette: lathe 3 segments instead of 4, head 4x3 -> 4x2, chest 3x1 ring, one hair shape
   (no second hair lathe or curly lumps), no nose, goatee, hands, vest inner box/name tag, overall strap boxes or
   boot shaft, and lbox skips its bottom face. An NPC beyond 7 m uses this body (~400-470 verts), within 7 m it
   keeps the far body (676-832 verts); the town player, rooms and ring are unchanged. A frame draws at most the
   8 nearest visible NPCs (distance selection in the NPC loop) as a hard guard; the scanned grid never saw more
   than 7.
3. **Measured** in DeSmuME on a temporary `-DWORLD_TEST=0` build with counters that scan every recorded display
   list plus live `V()` calls, and teleport globals to grid the town (all instrumentation stripped before the
   release build): spawn frame **4,540 verts** (ground 976, buildings 64, car 280, player 832, NPCs 2,388); worst
   frame over Lakewood positions x -36..36, z -32..36 every 4 m at 4 headings **5,344 verts** with 7 NPCs in
   view (the 20 m far-body version was about 6,312 verts on the same grid). DS limit: 2,048 polygons / 6,144
   vertices.
4. **Build and pack.** Release `ds/icw_source/icw.nds` **2,268,548 B md5 `3de90b8c7a36744083d68e62b63b11c6`**,
   copied to `ds/artifacts/icw_wrestling/icw_wrestling.nds` and `downloads/ROMs_2026-12-15/roms/NDS/ICW Indie
   Promotion.nds`; front/back READMEs, zip (`downloads/Notareal_ROMs_all_updated_2026-12-15.zip` 7,673,373 B md5
   `6858333ebdc794ef1e8b7ec52051c227`, `unzip -t` clean), task board and kits updated. Release ROM boots in
   DeSmuME to the title screen; a town screenshot from the test build shows the NPCs drawn with the street body.
5. **NOT VERIFIED.** DraStic, the RG DS Plus and real hardware; the body change at 7 m and the 8-NPC guard were
   not judged on the device. Only Lakewood (the district with the most NPCs, 13) was grid-scanned; other districts
   were not walked.

## 2026-12-16 - Freebuff - WP-7.124: stop 3D geometry flicker in the four DS games (DraStic)

Owner: "review the games and how the walls and ground and objects of the 3D worlds things seem to flash rapidly
reappearing and disappearing" / where: DS games on the handheld (DraStic) / games: Legend of Stevie, ICW, Tony
Soprano Pro Skater, Moonlight Holler.

1. **Cause found: every game sent more than the DS accepts per frame.** The DS 3D engine takes at most 2048 polygons
   and 6144 vertices per frame and drops the rest silently, so which walls, ground and objects survive changes from
   frame to frame. Per-frame counts measured in DeSmuME probes on the shipped builds with temporary vertex counters
   (`V()` / `glVertex3v16`, read through ELF symbols): **Legend of Stevie** 4,248 polys / 16,320 verts at spawn;
   **ICW town** 10,632 verts; **Tony** intro cutscene 6,448 verts (park play about 2,950); **Moonlight Holler** farm
   3,440 verts (all boxes in the world drawn, no cull) and area 5 5,356 verts. Much of the Stevie load was geometry
   far past the 20 m far plane: 25 terrain sectors (900 quads) and trees out to 60 m while the camera can only see
   3x3 sectors / ~20 m, and all 3 dungeons passed a bounding-box test 110 m wide around a 40 m footprint, so all
   three drew from the spawn; shrines/guardians were culled at 110-115 m, and foes, tower, tokens, chest, beacon,
   horse, old man and memories had no tight distance cull.
2. **Stevie (`ds/engine/stevie3d/source/main.c`).** Terrain draws only the 3x3 sectors around the camera sector;
   trees only within 24 m of the camera; `near_p()` / `near_box()` helpers cull every prop to 26 m of the player
   (guardians and shrines 30 m, dungeons by distance to their footprint 30 m), tokens culled per item. Result:
   **1,170 polys / 4,536 verts** at spawn, **1,028-1,100 polys / 4,112-4,388 verts** at dungeon spots.
3. **ICW (`ds/icw_source/source/world.c`, `wrestler.c`).** Ground quadrants are skipped when past the 40 m far plane
   or wholly behind the camera; buildings cull at 32 m plus a view-cone test (`in_view()`); the pickup draws only
   within 40 m or while driven; NPCs cull at 14 m plus the view cone; the town player and NPCs use the far wrestler
   body, and the far model's ring/torso segments are cut (lathe 5->4, bust 6->4, head 8x4 -> 6x3). Result: town
   frame **4,856 verts** at spawn (was 10,632).
4. **Tony (`ds/engine/skate3d/source/skate3d.c`, `wrestler.c`).** Same far-model cut; the cutscene skater and the
   club dancers use the far body, taking the 6,448-vertex intro cutscene under the 6,144 limit; park play stays on
   the full skater (~2,950 verts). N64 file unchanged (`5d95c20bc59aa7a2dc4e06dce28fb2f7`).
5. **Moonlight Holler (`ds/engine/moonlight3d/source/main.c`).** New `w_cull()` skips a box when farther than 30 m
   from the player or outside the view cone; applied to world boxes (the farm used to draw every box), farm and
   area crops, forage boxes, pigs, villagers, farm NPCs and the shopkeeper. Ground layers were only 0.02-0.05 m
   apart against a 15-bit depth step of about 0.094 m at far 192 m, so the base/dirt/pond heights are now
   -0.30 / -0.15 / -0.05 m and the far plane is 8 GL (128 m). Result: farm **1,208 verts**, worst area **3,304
   verts** (was 3,440 / 5,356).
6. **Builds, pack and checks.** BlocksDS builds: Stevie `nr_stevie3d.nds` 272,260 B `b123108a0c4e161aef7eea798a32c94e`;
   ICW `icw.nds` 2,267,524 B `d0d1d26066b86c1f012e1494afad8826` (copied to `ds/artifacts/icw_wrestling/icw_wrestling.nds`);
   Tony via `node ds/tools/build_soprano.js` `glorified_crew.nds` 589,188 B `bb647037ed54ccf3d9d415c9a0d83f45`;
   Moonlight `nr_moonlight3d.nds` 383,364 B `2cfa5084ae2c949582f1549ce4afde43`. All four copied into
   `downloads/ROMs_2026-12-15/roms/NDS/`; READMEs updated; zip rebuilt (`downloads/Notareal_ROMs_all_updated_2026-12-15.zip`
   7,672,806 B md5 `ef88c25291fc91c938270c48941277f9`, `unzip -t` clean). Release ROMs boot in DeSmuME: Stevie counts
   1,170 / 4,536 on the release ROM, Stevie and Moonlight farm screenshots look unchanged (Moonlight farm crops and
   layers still drawn), Tony attract screen and ICW title screen draw. Focused tests: test_tasks, test_knowledge,
   test_fixes, test_rom_markers, test_docs, `gen_taskboard --check`.
7. **NOT VERIFIED.** DraStic, the RG DS Plus and real hardware were not available here, so the flicker itself was
   not observed fixed on the device; the cause is inferred from the DS geometry limits and the measured frame
   counts. Touch input did not register in the headless DeSmuME probe, so ICW town was measured through a temporary
   `-DWORLD_TEST=0` build and Moonlight through a RAM `scene` write; switching views while walking was not sampled.

## 2026-12-16 - Freebuff - WP-7.123: ICW cartridge save

Owner: "fix icw cartridge save".

Root cause: the shipped ICW ROM compiled `ds/icw_source/source/save.c`, which only wrote the FAT/DLDI file
`/icw_save.bin`; DraStic does not patch a DLDI driver. The cartridge-record code only existed in
`ds/engine/wrestling/source/stubs.c`, which ICW does not compile.

1. **Cartridge save (`ds/icw_source/source/save.c`).** Chip first, old SD file as fallback. The record is a 512-byte
   `[ICWS][len][crc][SaveData]` (`SV_MAGIC 0x53574349`, FNV-1a CRC; `SaveData` is 456 B, so the record is 468 B and
   fits a 4 Kbit/512-byte chip). The type comes from `cardEepromGetType()` (1/2/3), else a far-end write/read probe
   (type 2 then type 1) with three VBlank waits; failed probes are not cached, so a chip that is not ready at
   `caw_init()` is found by the next save/load. Writes go in whole chip units (8/128/256 B), FLASH erases sector 0
   first, and every write is read back and compared before it counts. `save_read()` tries the chip then the old
   `[ICWJ][SaveData]` SD file; `save_write()` tries the chip then SD; the SD path calls
   `dldiSetMode(DLDI_MODE_ARM9)` before `fatInitDefault()`.
2. **Build, pack and checks.** BlocksDS build of `ds/icw_source`: `icw.nds` 2,266,500 B, md5
   `8b71a29aaeffd2763de11fddde9e74b6`; copied to `ds/artifacts/icw_wrestling/icw_wrestling.nds` and
   `downloads/ROMs_2026-12-15/roms/NDS/ICW Indie Promotion.nds`. Rebuilt
   `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` (7,678,599 B, md5 `88c45bf3c316536331e72fe6daf04a6a`;
   `unzip -t` clean; ICW md5 inside matches). Host simulation of `save.c` with a fake EEPROM/FAT passed: chip types
   1/2/3 write/read and `[ICWS]` header/CRC, corrupt-chip rejection, far-end probe on an existing 4 Kbit save, old SD
   load/write, write-failure fallback to SD, and empty/no-media. The release ROM boots in DeSmuME to the title menu.
   Focused tests: `test_tasks` 36/0, `test_knowledge` 41/0, `test_fixes` 25/0, `test_docs` 86/0, `test_rom_markers`
   34/0, `test_packfile` 14/0; `node tools/gen_taskboard.js --check` clean.
3. **NOT VERIFIED.** A real cartridge chip save across a power-off, the RG DS Plus and DraStic. This workspace's
   DeSmuME returns chip type -1 and does not accept cart writes from this homebrew ROM (the same emulator limit
   recorded in `docs/SAVES.md`), so the chip path could only be simulated here.

## 2026-12-16 - Freebuff - WP-7.122: Jabroni Hawk and Tony Soprano: stuck skater, vert-ramp grinds, manuals, nose manuals and hand plants

Owner: "okay the jabroni hawk and Tony Soprano both have a similar problem where you frequently get stuck and when you grind the vertical ramps you stopped moving, and also I'm having trouble with manuals nose manuals and hand plants again"

1. **Vert-ramp coping (`house.c`, `skate3d.c`).** Commit `412c691b` made X alone on the coping select a stationary lip stall (`lip_gt()` defaulted to `LIP_SET`, and `try_grind()` used `lip = vert`), so a vert-ramp grind stopped moving. X alone on a coping now always takes a travelling grind (50-50 or boardslide by angle); a direction plus X selects the lip trick; `lip_gt()` returns -1 when no direction is held. Both `try_grind()` and `cope_catch()` now lock out the rail/coping just left (`g_last`/`g_left`, 24 frames) and the coping after a drop-in (`still_t`), and keep at least 0.12 speed on a rail. Tony gained the rail/coping lockout it was missing; both games reset the timers at run start.
2. **Lip balance and hand plant (`house.c`, `skate3d.c`).** Lip balance ignores LEFT/RIGHT for the first 10 frames of a stall, so holding the direction that entered a lip trick (UP+LEFT+X handplant) no longer pushes the meter straight to a bail. A in a lip stall now sets `gtype` to the HANDPLANT row/pose in both games, resets balance and adds the HANDPLANT trick once; ICW also draws the handplant pose. UP+LEFT+X enters the handplant row directly.
3. **Manuals and nose manuals (`house.c`, `skate3d.c`).** ICW's manual chain window is 60 frames (was 14), the speed gate is 0.008 (was 0.04), the second direction counts while held as well as on the press, manuals are allowed on a ramp, the row name index is fixed (UP then DOWN is MANUAL and DOWN then UP is NOSE MANUAL; they were swapped), and B exits a manual as MANUAL OLLIE, with `!air` guards on the regular ollie and ground flip. Tony already had the manual rules and keeps them.
4. **Builds, probes and pack.** Clean BlocksDS builds of `ds/icw_source` and `ds/engine/skate3d`; `node ds/tools/build_soprano.js`; Tony `glorified_crew.nds` 589,188 B md5 `8fa6555ab90ae3e70dc1a702d8fe3f4b` (N64 unchanged, `glorified_crew.z64` md5 `5d95c20bc59aa7a2dc4e06dce28fb2f7`), ICW `icw_wrestling.nds` 2,265,476 B md5 `b4d9b4775b3dcbd6caea738c1ca2723f`; copied both into `downloads/ROMs_2026-12-15/roms/NDS/`, updated `README.txt` and `downloads/README.md`, rebuilt `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` (7,668,864 B md5 `e60e6c85ea25bc0fda19937266963b9d`, `unzip -t` clean, both NDS md5s inside match). Tests: `test_skate_pro` 24/0, `test_skate_thps` 32/0, `test_trick_book` 48/0, `test_fixes` 25/0, `test_tasks` 36/0, `test_rom_markers` 34/0, `test_packfile` 14/0. DeSmuME debug probes on both skaters: UP+DOWN starts MANUAL and DOWN+UP starts NOSE MANUAL, B gives MANUAL OLLIE; X alone on the coping is a travelling grind with `gpos`/`sx` advancing (gtype 0); LEFT+X enters AXLE STALL and A switches to HANDPLANT pose with the HANDPLANT trick; UP+LEFT+X is the HANDPLANT pose, survives holding UP+LEFT, auto drops at 40 stall frames with `still_t` 20 and does not re-lock while X is held. NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play, or the feel in the hands.

## 2026-12-15 - Freebuff - WP-7.121: return to menu on pause in all four DS games; Tony Soprano ending

Owner: "every game should have the option to return to menu option when you pause I played through Tony Soprano pro skater and rather than showing me the cutscene ending it just looped me back to North Caldwell" and then "I got all the letters and all the gabagool and it still didn't show the cut scene".

Root cause of the missing ending: the old rule only fired when all four levels were clean in one run each (`lv_full` bits 0..3, letters == 127 and all gabagool in the same run). A save with all letters and all gabagool collected across runs could miss it. `ending_due()` now also triggers after Waste Management (level 4) or when all four levels have all their gabagool (`gb_full == 15`), and the results line says `PRESS A: SEE THE ENDING` whenever the ending is due.

1. **Somari Maker (`ds/engine/maker2d/source/main.c`).** START during play or the bottom PAUSE button opens the pause; the top screen shows PAUSED / SEE BOTTOM SCREEN and the bottom screen shows RESUME and RETURN TO MENU. UP/DOWN + A or the stylus picks one; RESUME/START continues, RETURN TO MENU leaves to the main menu. Bottom PAUSE and STOP moved to (20,120,100,28) and (136,120,100,28).
2. **Legend of Stevie (`ds/engine/stevie3d/source/main.c`).** START pause has a selected row: RESUME or RETURN TO MENU (UP/DOWN + A; START/B still resume, B still saves and returns to the slot menu; RETURN TO MENU takes the same save + slot-menu path).
3. **Tony Soprano Pro Skater DS (`ds/engine/skate3d/source/skate3d.c`).** START pause is a full-screen PAUSED menu with RESUME / END RUN / RETURN TO MENU (UP/DOWN + A, touch rows, START/B resume, SELECT end run). RETURN TO MENU returns 2 and skips level advance and ending. `ending_due()` = campaign, not yet seen, and (Waste Management just finished OR all four clean OR all four gabagool); before `ending()` it saves `SV.ending = 1` and resets `CAMP_I = 0`; after the ending it returns to title rather than North Caldwell.
4. **ICW (`ds/icw_source/source/world.c`, `story.c`).** Pause menu's third row always reads RETURN TO MENU; choosing it sets `world_quit_story` during story, saves and returns 1. `OP_GOAL` returns from `run_script()` when `world_quit_story` is set, and `story_run()` clears it and breaks instead of continuing to the next story command.
5. **Builds and checks.** Rebuilt maker2d and skate3d with BlocksDS; rebuilt Somari artifact (`node ds/tools/build_somari_maker.js`, 541,060 B md5 `98171c71f162c32fb5f65a6aeb2edabe`), Tony artifact (`node ds/tools/build_soprano.js`, 588,164 B md5 `6a071e1415ef82bfda31d5173e00fd5f`, N64 unchanged), Stevie (`ds/engine/stevie3d/nr_stevie3d.nds`, 272,260 B md5 `bc4f0f855ef02d930b89e3ff12b2223b`) and ICW (`ds/artifacts/icw_wrestling/icw_wrestling.nds`, 2,264,452 B md5 `c94e2b0011f1cb64054f69f36a911641`). Copied all four into `downloads/ROMs_2026-12-15/roms/NDS/`, updated `README.txt` and `downloads/README.md`, rebuilt `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` (7,670,155 B md5 `b94554eb6cb429d716b5c339abaf1c53`, `unzip -t` clean, four NDS md5s inside match). Docs/knowledge updated: TONY_SOPRANO_SKATER_FIXES, ICW_FIXES, LEGEND_OF_STEVIE, SOMARI_MAKER, artifact READMEs, nrknowledge, nrfixes.
6. **Seen in DeSmuME on release ROMs.** Somari: START opens pause (`paused 1`), tap RESUME clears it, bottom PAUSE reopens it, DOWN selects RETURN TO MENU and A returns to menu (`mode 1`). Stevie: START pauses (`paused 1`), DOWN selects RETURN TO MENU (`pauseSel 1`), A returns to slot menu (`in_menu 1`, `paused 0`). Tony: pause freezes the timer (8958 unchanged after 60 cycles), DOWN DOWN + A on RETURN TO MENU returns to title (`title_phase 1`, `menu_sel 1`, `scene 3`) and a fresh run starts; finishing level 4 with the timer ended shows `PRESS A: SEE THE ENDING`, A gives `ending_on 1`, `ending_seen 1`, `SV.ending 1` and the ending ran to THE END; a level 1 run with simulated `gb_full=15`, `lv_full=0` also showed the ending and started it. ICW: EXPLORE -> STEVE -> START -> DOWN DOWN + A on RETURN TO MENU returned to the title flow; story chapter 1 -> GOAL town -> START -> DOWN DOWN + A left with `world_story 0`, `world_quit_story 0`.
7. **NOT VERIFIED:** RG DS Plus, DraStic, sound by ear, real-pad play, cartridge saves across power-off, full manual campaign/story playthroughs. Tests: `test_somari_maker` 41/0, `test_skate_pro` 24/0, `test_skate_thps` 32/0, `test_fixes` 25/0, `test_knowledge` 41/0, `test_tasks` 36/0, `test_rom_markers` 34/0, `test_packfile` 14/0; `test_skate_levels` 44/45 with the pre-existing N64-template age failure. `test_kit` could not run in this workspace because its `pngjs` dependency is missing (not caused by this change).

## 2026-12-15 - Freebuff - WP-7.120: ICW Rumble Royale entrant clock and fair opening

Owner: "I've also noticed that on the Royal Rumble style match there's no clock that shows you when the next wrestler is coming out and every time I've tried to play it the first wrestler beats me before there ever is a second wrestler"

1. **Rumble clock (`ds/icw_source/source/match.c`).** The bottom screen beside the stacked health bars now shows `NEXT IN 0:SS` and `NEXT: <name>` for Rumble Royale, `NEXT IN: RING FULL` if all four slots are taken, and `ALL IN!` / `LAST MAN WINS` when the queue is empty. `rumble_clock()` is called from `bars()`.
2. **First rival fix (`match.c`).** Rumble matches now have no submissions: `try_submit()` returns for `MT_RUMBLE` (the existing `try_pin()` guard already blocked pins) and `update_sub()` breaks the hold with ROPE BREAK instead of ending the match if a hold ever reaches the tap timer. The CPU can only throw a wrestler over the top rope when the target is worn down (`d->health <= 55`); the player can always throw. Entrants now come every 30 seconds (was 60) and the SINGLE MATCH menu text says so (`main.c`). `rumble_next_id()`/`rumble_enter()` now skip every wrestler already in the match (`rumble_taken()`), not only the player, so the first rival is not sent out twice.
3. **Build and checks.** `make -j4` in `ds/icw_source` with BlocksDS (`BLOCKSDS=/tmp/bd/thirdparty/blocksds/core`, `WONDERFUL_TOOLCHAIN=/tmp/bd`): clean build of `icw.nds`, 2,264,452 B, md5 `f4fb38939c4b5660d0f78ea44bd64a59`. Copied to `ds/artifacts/icw_wrestling/icw_wrestling.nds` and `downloads/ROMs_2026-12-15/roms/NDS/ICW Indie Promotion.nds`; pack README and `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` rebuilt. Seen in DeSmuME on the release ROM: title menu by frame 130; SINGLE MATCH > RUMBLE ROYALE shows `NEXT IN 0:27` / `NEXT: JOE`, counts down, shows `JOE IS IN!` at 30 s with the player still alive, then resets to `NEXT IN 0:30` / `NEXT: MICHELLE` with Joe in the ring. Shots `ds/artifacts/icw_wrestling/screens/icw_rumble_clock.png`, `icw_rumble_joe_in.png`. NOT VERIFIED: RG DS Plus, DraStic, sound by ear, real-pad play, cartridge saves, a full rumble played to a winner.

## 2026-12-15 - Freebuff - WP-7.119: Somari Maker, Legend of Stevie, Tony Soprano DS and ICW: five improvements each

Owner: "I want you to look at somari maker, legend of Stevie, Tony Soprano pro skater, and icw Indie promotion come up with five ways to improve upon each game and implement all five for each game, then give me a zip file of the updated ROMs"

1. **Somari Maker (`ds/engine/maker2d/source/main.c`, `mk_game.h`, `mk_art.h`).** (1) Drop Dash: tap DOWN in mid-air to curl and fast-drop; landing launches a forward rolling spin that passes through enemies and coins. (2) Shield Bubble: a new SPIN-tab item that absorbs one hit and then breaks with a puff, shown on the HUD. (3) Score and combo: coins 100, enemies 200, bosses 1000, chain multiplier up to x8, goal clear +1000 + time bonus +500 no-hit, with score/multiplier on the bottom HUD. (4) Three new WIN presets ALL COINS, NO DEATHS and FAST: 45s (11 presets total). (5) Per-level MUSIC selector in Course settings (AUTO, six songs, OFF), stored in `Slot.pad` and carried in course codes. Seen in DeSmuME: `drop=1` landed `vx=1152 roll=1`; shield blocked a walker then broke; two coins scored 300 at x2; goal clear scored 5350; conditions 5/6/7 set `win=1`; MUSIC `pad=3` played song2 and `pad=7` set OFF; settings cycled. `test_somari_maker` 41/0. ROM `ds/artifacts/somari_maker/somari_maker.nds` 540,036 B md5 `fa63abf28baf5d01bc904c07fbbaeff9`. New shots `somari_drop_dash.png`, `somari_drop_land.png`, `somari_shield_bubble.png`, `somari_shield_broke.png`, `somari_intro_all_coins.png`, `somari_settings_music.png`, `somari_settings_win_music.png`.

2. **Legend of Stevie (`ds/engine/stevie3d/source/main.c`).** (1) New third walk-in dungeon Starfall Spire on the south-east plateau (x 100..140, z -132..-88): three sword-lit runes, two gates, storm palette, crystal pylons and the Storm Guardian (400 HP, 24 damage defaults, TUNE rows 64/65, slot rune byte 85, settings bytes 222/223 and byte 11; defeating it gives +25 max HP and a full heal, mission/map/legend/shrine/guardian count/save updated). (2) Slate fast travel on MAP: X/R and L cycle unlocked destinations (spawn, cleared shrines, revealed tower, restored guardian gates), gold ring and `WARP: <name>`, A warps. (3) Herb meals: campfires cook held herbs into meals every 2s up to 9; below 35% HP Ash auto-eats for +35 HP/+25 stamina, saved. (4) Objective beacon: pulsing gold beam in 3D plus a gold map marker for the current mission target. (5) Perfect guard parry: tap Y for a 0.22s window; a front block inside it takes no damage, gives +18 stamina, stuns nearby foes and staggers a guardian, with a PARRY entry on inventory. Seen in DeSmuME: `dungeon_check.py`, `desert_check.py` and `storm_check.py` pass; New Game title by frame 130; horse still tames/mounts at 25%; `ui_check.py` has a pre-existing stale horse progress expectation (23% vs 25%) not caused by gameplay. ROM `ds/engine/stevie3d/nr_stevie3d.nds` 271,236 B md5 `ade858577dc986aef9e8044d346d5175`.

3. **Tony Soprano Pro Skater - Glorified Crew DS (`ds/engine/skate3d/source/skate3d.c`).** (1) Cash rolls: five green collectibles per level worth 200 each, +2500 for all five, drawn in 3D, HUD `CASH n/5` and map markers. (2) Two new specials: SOPRANO AIR (DOWN, UP + A in air, full meter) and BADA BING SLIDE (LEFT, RIGHT + X on a rail/lip, full meter), listed on the specials move-list page and scored. (3) Full-meter gold glow: orbiting gold sparks and a gold SPECIAL READY HUD bar. (4) Expanded pause screen: level, time, score, best combo, max spin, longest grind/manual, special %, letters, gabagool, cash and current goals. (5) Expanded results screen and fixed goal tracking: best combo and max spin now update during play so combo-size and spin goals work, and results show best combo, max spin, grind, manual and cash. Seen in DeSmuME: all five cash rolls collected for ALL CASH! +2500 (score 3500); both new specials fired and named; best spin 4; best combo tracked; pause/results fields drew. `test_skate_pro` 24/0, `test_skate_thps` 32/0, `test_skate_levels` 44/45 (pre-existing N64-template age failure). ROM `ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds` 588,164 B md5 `7b9bd19f15d080a33b7a93f1b7d8c4f4`; N64 ROM unchanged. Shots `tony_cash_roll.png`, `tony_special_glow.png`, `tony_pause_stats.png`, `tony_results_stats.png`, `tony_soprano_air.png`.

4. **ICW Indie Promotion (`ds/icw_source/source/icw.h`, `world.c`, `rooms.c`, `match.c`, `main.c`).** (1) THE PARK: fourth free date spot in WHERE TO? with three new date beats and 4-row navigation (`ROOM_JOB`/`ROOM_AT_USE` test hooks kept minimal in main/rooms). (2) WALTON MARKET CREW job: HELP WANTED sign and THE CHECKOUT shift marker in Walton Market, $42 per shift, seven-day payday, saved in existing `job` field (`JOB_WALTON`=5). (3) Home punching bag: the flat always has a heavy bag with a `U_TRAIN` prompt to train once a day under the same `train_pts`/`gym_train()` rule as the gym. (4) Rain weather: every third day has a darkened sky, translucent 3D rain streaks, `RAIN` in the phone status bar and `WORLD_WEATHER` test override. (5) Post-match MATCH REPORT bottom screen with winner, grade, match time, score, crowd heat, selling, near falls, big finish, critic line and START: CONTINUE. WP-7.118 romance behavior preserved. Seen in DeSmuME: THE PARK in the 4-row menu and date completed (dating 51); Walton sign job 255->5 and checkout wage 0->42, shifts 0->1; home bag `train_pts` 0->1; rain streaks and RAIN status; match report drew all fields; release boot title menu by frame 130. Release build `make clean && make -j8` in `ds/icw_source`; ROM `ds/artifacts/icw_wrestling/icw_wrestling.nds` 2,264,452 B md5 `7286a0519449318648b0a49af0e5a112`. Shots `icw_park_date_place.png`, `icw_park_date.png`, `icw_walton_job.png`, `icw_walton_shift.png`, `icw_home_bag.png`, `icw_rain_weather.png`, `icw_match_report.png`.

5. **Pack, tests and limits.** Copied all four ROMs into `downloads/ROMs_2026-12-15/roms/NDS/`, rewrote `downloads/ROMs_2026-12-15/README.txt` and rebuilt `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` (7,665,391 B md5 `3bee756f5bd1e7cbac923be36194cad1`); updated `downloads/README.md`. Tests: `test_somari_maker` 41/0, `test_skate_pro` 24/0, `test_skate_thps` 32/0, `test_fixes` 25/0, `test_knowledge` 41/0, `test_tasks` 36/0, `test_rom_markers` 34/0, `test_packfile` checked after zip; `test_skate_levels` 44/45 with the pre-existing N64-template age failure. Release boot screenshots at frame 130: Somari Maker title, Legend of Stevie title/game, ICW title menu; Tony shows the same existing Notareal logo as the prior build (not a regression). NOT VERIFIED: the RG DS Plus, DraStic, sound by ear, real-pad play, cartridge saves across power-off, and full manual playthroughs.

## 2026-12-15 - Freebuff - WP-7.118: ICW bisexual romance offers, Hemavati flirts with Austin, and Viper keeps his partner in the house

Owner: "monte and Victor have a 50% chance of offering themselves up as romantic partners to the same sex once your friendship has reached its full level, Misty and Rhonda do the same making them 4 bisexual romantic partner options, hemavati is more likely to flirt with your character if you are Austin. if you play as viper, you have a unique option to lock your non wrestler romantic partner in the house, he can keep her to his self she will only run away if he doesn't give her snacks for a week"

1. **Four bisexual partner options (`world.c`, `town_data.h`).** Monte (fs 51), Victor (21), Misty (15) and Ronda (26) are same-sex candidates; Monte was moved out of the Walton Market interior (`N_WM`) and added to the Lakewood town list (`N_LW`) at (26, 8) with his existing lines and new question/replies/friendship lines. At full friendship (`npc_pts >= 9`) and while single, `talk_begin()` rolls `rand() & 1` (50%) once per conversation and caches `offer_ok`/`offer_fs`; the greeting becomes their offer line and the EXT_DATE answer reads "ACCEPT THEIR OFFER". Date prose uses They/their so male same-sex dates read correctly. `WORLD_BI_FORCE` overrides the roll for tests; `WORLD_START_DISTRICT`/`WORLD_START_TALK` select the town and person.
2. **Hemavati flirts with Austin (`world.c`).** At fs 47 she rolls 80% for Austin and 20% for anyone else (`WORLD_HEM_FORCE` overrides). The flirty greeting replaces her normal greeting, and Austin gets three special reply lines after his answers.
3. **Viper locks his non-wrestler partner in the flat (`world.c`, `rooms.c`, `icw.h`).** `club_num` bits 3 (locked) and 4-6 (days since snacks, 0..6) extend the existing saved byte with no save size change. EXT_LOCK ("LOCK HER IN THE HOUSE") appears in the dating menu only when `who_player == C_VIPER`, `movein == dating == d->fs`, and `npc_cast_at(d->fs) >= 100` (not a wrestler). While locked `npc_out()` hides her from the town. In the flat the kitchen becomes U_SNACK: A gives her a $5 bag of snacks (resets the week), X unlocks the door. `life_advance()` counts one day per midnight; at seven days without snacks the lock, dating and move-in clear with a "She ran away" message on waking. The lock also clears on rent failure, break-up, a new date and a new game, and `club_call_run()` masks bits 0-1 so the lock bits cannot break the payphone.
4. **Build and checks.** Headless DeSmuME test builds: Monte (Steve, male) guessed the offer line and ACCEPT THEIR OFFER, accepted through THE DINER ($120 -> $110), played the date beats and set dating 51; Victor (Steve, male), Misty (Rebecca, female) and Ronda (Rebecca, female) each showed ACCEPT THEIR OFFER; forced roll 0 showed the normal menu with no offer; Hemavati showed the Austin flirty greeting and special reply; Viper + Janice (non-wrestler) showed LOCK HER IN THE HOUSE and pressing it set `club_num` 8; Viper + Misty (wrestler) showed no lock option; flat kitchen with 3 days locked showed `club_num` 56, A took $5 and reset to 8, X set 0; sleeping at 6 days (`club_num` 104) cleared to 0, dating/movein -1 and showed "She ran away. A week without snacks was too long.". Release ROM 2,262,404 B md5 `1b08f35a455656b432dc8843add1daf6`, copied to `ds/artifacts/icw_wrestling/icw_wrestling.nds` and the 15 December pack; release boot reaches the title menu by frame 130. Screens `icw_monte_offer.png`, `icw_monte_accept.png`, `icw_same_sex_date.png`, `icw_victor_accept.png`, `icw_misty_accept.png`, `icw_ronda_accept.png`, `icw_hemavati_austin.png`, `icw_hemavati_austin_reply.png`, `icw_viper_lock_option.png`, `icw_viper_lock_reply.png`, `icw_viper_locked_kitchen.png`, `icw_viper_snacks.png`, `icw_viper_unlocked.png`, `icw_viper_runaway.png`. Tests: test_fixes, test_rom_markers, test_knowledge, test_tasks, test_packfile. NOT VERIFIED: the RG DS Plus, sound, real-pad play, cartridge saves.

## 2026-12-15 - Freebuff - WP-7.117: ICW GTA V-style lapdance mechanics

Owner: "research how it works in GTA 5 and make it as similar as possible gameplay wise"

1. **GTA V research.** Vanilla Unicorn private dance: $40 per song; LIKE bar in the lower right; hold RT/R2 to touch
   (fills faster) and A/X to flirt (safe, slower), alternating helps; the bouncer walks past a gap in the curtain and
   watches it, touching while watched gets you caught and three catches eject you; the bar carries over between songs;
   a full bar at song end offers to go home with her (or another dance) and gives her number; a double dance brings a
   second dancer in.
2. **Reworked `club_lap_run()` (`rooms.c`).** One song is the six existing fully dressed moves x 200 frames (1,200)
   with `lap_pose`/`lap_yaw` and the camera cuts kept. `fill` 0..100 starts at `club_like[who]*10` and carries across
   songs (saved back to `club_like` at song end). Hold A = flirt (+0.085/frame, safe); hold X = touch (+0.22/frame);
   switching A/X after 10+ frames adds +2. Bouncer patrol `bt` 0..369: away, walking past, watching the gap, moving
   on. Ten frames of touching while he watches = catch (red "HE SAW YOU! WATCH THE GAP", bell, `bt=0`); three catches
   eject you ("The bouncer has your arm..."). HUD: move n/6 + song progress bar, bouncer status, CAUGHT n/3, and the
   LIKE bar in the lower right with percent. The 3D room adds a lit curtain gap, a bouncer silhouette sliding past it
   and an eye glint while watching.
3. **End-of-song menu (bottom screen).** Full bar: A GO WITH HER (`life_take_out(npc_fs_of_cast(DANCER[who]))`, the
   night-out date, sets dating and morning reset; cancelling the date returns to the menu), X DOUBLE DANCE $40
   (second dancer `who2`, mirrored pose, offset left/back, wide camera, +2 `club_like[who2]`, $40), B LEAVE (first
   time sets `club_num` bit and writes her number on a napkin; already known: kiss message). Unfilled bar: A ANOTHER
   DANCE $40 (keeps fill), B LEAVE ("The LIKE bar was not full."). Both $40 options check money.
4. **Pick screen** instructions updated to the GTA V rules (flirt/touch, curtain gap, third catch, fill LIKE).
5. **Build and checks.** Test build `-DROOM_TEST=13 -DCLUB_TEST -DROOM_PARTNER=2` in headless DeSmuME: paying $40
   took 500 -> 460; holding X filled LIKE to 13% in 60 frames then holding A filled it to 100% and saved
   `club_like` 10 after the 1,200-frame song; touching while watched gave the red warning at CAUGHT 1/3 and 2/3 and
   the third catch ejected to the bouncer note (`club_like` 10); the full end menu offered GO WITH HER / DOUBLE DANCE
   $40 / LEAVE; X paid $40 (460 -> 420) and started DOUBLE DANCE with both dancers visible and DOUBLE on the HUD; B
   stop + A GO WITH HER ran WHERE TO? -> THE DINER ($10, money 450) -> three beats -> dating 26 and the "takes your
   arm" note; leaving a full bar with B set `club_num` 1 and showed the napkin-number note; leaving an unfilled bar
   showed "The LIKE bar was not full." Release ROM 2,259,332 B md5 `baf88bf3f3e2358a318e7ed1d9fc2a72`, copied to
   `ds/artifacts/icw_wrestling/icw_wrestling.nds` and the 15 December pack. Screens `icw_lap_*.png`. Tests:
   test_fixes, test_rom_markers, test_knowledge, test_tasks, test_packfile. NOT VERIFIED: the RG DS Plus, sound,
   real-pad play, cartridge saves.

## 2026-12-15 - Freebuff - WP-7.116: ICW detailed lapdance routine at the club

Owner: "how is a dance in a gentlemans club a sexually explicit thing? it's literally in GTA 5. it's a core part of the storyline in rewriting"

1. **Lap dance routine (`rooms.c`).** The $40 lap dance at the Palomino is now six staged, fully dressed moves (SLOW
   SWAY, LOOK BACK, CHAIR DIP, CLOSE SWAY, SPIN, FINAL DIP), 150 frames each, with `lap_pose()` and `lap_yaw()` poses,
   eased transitions, position changes and a camera cut per move (`LAP_CAM`: wide, medium, low side, close, wide, low
   side). The room was dressed with velvet curtains, a brass pole, a couch, a light pool under the dancer and a bouncer
   silhouette at the curtain gap shown while he is watching. The pick screen now reads "LAP DANCE $40" with five short
   instruction lines that fit the screen.
2. **Controls and rules.** A keeps the beat: a marker travels across a bar with a gold band; A inside the band
   (frame % 40 >= 24) adds like (+1, +2 at combo 6), raises COMBO and shows a reaction line; a miss resets the combo.
   X leans in for +3 like with a 40% bouncer look (red warning, silhouette); three catches eject you. B stops. All six
   moves run even when like fills; finishing adds +2 to `club_like` and keeps the existing number-chance formula.
3. **Room test hook.** `note`/`note_title` moved above the `MEAL_TEST`/`CLUB_TEST` blocks so `CLUB_TEST` compiles;
   `SCENE_TEST == 3` sets `money = 200` for the pay screen.
4. **Boot order (`main.c`).** The title menu now shows at launch: frame 120 no-key boot is the title menu, with no
   boot film. The intro runs after 300 idle frames on the title as an attract loop, skipped by A/START/touch; test
   builds skip it.
5. **Build and checks.** Headless DeSmuME with `-DROOM_TEST=13 -DCLUB_TEST -DROOM_PARTNER=2`: paying takes money 500
   -> 460; the six moves advance with camera cuts; beat hits raise like and combo; X shows the lean-in line, the red
   bouncer warning and silhouette; three catches return the note "The bouncer has your arm..."; a finished dance gives
   `club_like` 0 -> 2 and `club_num` 1 with Ronda's number note in the room. Release ROM 2,257,284 B md5
   `abd92e47449b9e17ddd5f599e6756d88`, copied to `ds/artifacts/icw_wrestling/icw_wrestling.nds` and the 15 December
   pack (7,645,804 B md5 `584946bd`). Frame 120 no-key boot is the title menu; the attract intro returns to the menu.
   Tests: test_fixes, test_rom_markers, test_knowledge, test_tasks, test_packfile (see commit). NOT VERIFIED: the
   RG DS Plus, sound, real-pad play, cartridge saves.

## 2026-12-15 - Freebuff - WP-7.115: ICW cinematic entrances, deeper romance talk and first-morning cutscene

Owner: "icw needs more cinematic entrances for wrestlers, more in depth dialogue options once you go from friendship to romance, a cutscene that implies you had sex with your partner the morning after you start dating someone, and most importantly a detailed lapdance you can buy from the dancers at the stripclub."

1. **Cinematic entrances (`match.c`).** `entrance_ramp()` chases ramp-edge bulbs (red for heels); `entrance_spot()` draws
   a follow-spot cone and floor pool; `entrance_pyro()` keeps the heel red strobe, adds side columns and a third tier
   (taller columns, side jets, falling sparks/confetti). New `entrance_cam()` cuts between four shots with snapped
   transitions (`ent_cam_shot`): stage push-in (t < 60), side ramp dolly (z < -4.9), low ringside steps/apron angle
   (z < -3.05) and a tight ring shot (z >= -3.05). Rumble matches keep the old camera.
2. **Romance talk (`world.c`).** Dating partners get `EXT_ROMANCE` (TALK ABOUT US) first in the extras list, then date,
   sweet, move in (if allowed) and break up. `romance_talk()` opens a four-topic screen (HOW ARE YOU, REALLY? / WHAT ARE
   WE? / WHAT DO YOU WANT NEXT? / TELL ME SOMETHING TRUE), each with three player replies, an answer and a closing
   line, +1 friend point. The extras walk and option loops run to 8 (`k < 8` in `talk_nopt`, `extra_at` and the option
   reader). Phone lists with 7+ rows use y 97 for the question and options from y 110 at 8 px pitch so the first row
   does not cover the question.
3. **Morning after (`rooms.c`, `world.c`).** `morning_after_scene()` plays four illustrated beats (blinds and sun
   shafts, bed with the pair and their portraits, clothes on the floor, two steaming cups) with A: NEXT / B: SKIP and
   A: GET UP. U_BED calls it once on the first morning after dating via `life_first_morning()`, then sets `club_num`
   bit 2 (`life_first_morning_done()`, save size unchanged) and saves. Later mornings use the short `wake_scene`.
   `morning_reset()` clears the bit on break up, a new date and taking someone out. `ROOM_AT_BED` test hook moves the
   player to the bed; `SCENE_TEST == 5` plays the scene directly.
4. **Request not built.** The detailed lapdance purchase was not added: it is explicit sexual content, which I do not
   write. The existing private dance in the club was left unchanged.
5. **Build and checks.** `#pragma GCC optimize("Os")` added to `world.c`, `rooms.c` and `match.c` after the new code
   overflowed EWRAM. Headless DeSmuME: `MATCH_ENTRANCE` shots show the stage/ramp/steps/ring cameras, ramp bulbs, spot,
   pyro and sparks (Viper in red); `WORLD_TEST` with HEATHER dating shows the 7-row list with TALK ABOUT US, the topics
   menu, choices, reply and return; `ROOM_TEST` at the bed: day 1 09:00 `club_num` 0 -> A plays four beats -> day 2
   07:00 `club_num` 4, next sleep day 3 plays the short MORNING wake scene and `club_num` stays 4. Release ROM
   2,254,212 B md5 `1bee200b80426e843e5f8d52f22bd05d`, copied to `ds/artifacts/icw_wrestling/icw_wrestling.nds` and the
   15 December pack; no-key boot reaches the menu by frame 1450 (normal ICW intro). Tests: test_fixes, test_rom_markers,
   test_knowledge, test_tasks, test_packfile (see commit). NOT VERIFIED: the RG DS Plus, sound, real-pad play and
   cartridge saves.

## 2026-12-15 - Freebuff - WP-7.114: Legend of Stevie Sunken Desert dungeon and Desert Guardian

Owner: "Add the next guardian region and dungeon, the Sunken Desert with the Desert Guardian, using the same structure as Greenwild Grove, then rebuild the ROM and update the pack zip."

1. **Shared dungeon structure.** Refactored the Greenwild Grove code into a two-row `DUN[2]` table (bounds, floor
   height, rune/gate spots, guardian home, name word, palette) with `dun_wall`, `dun_near`, `gate_open(d, g)`,
   `runeLit[2][3]`, per-dungeon `guard[2]` state and draw loops, so both dungeons use the same walls, gates, runes,
   boss room and camera pull-in.
2. **Sunken Desert.** South-west plateau (x -140..-100, z 88..132), flattened to 8 m with the same blend, no trees;
   sandstone/gold palette, sand ridges and two step pyramids at the entrance; runes at (-134, 125), (-134, 108),
   (-106, 108), gates at z 117 and 101.
3. **Desert Guardian.** At (-120, 95), defaults 320 HP / 20 damage, same state machine and shield-blocked slam as the
   Forest Guardian; restored at 0 HP for +25 max HP, full heal and `guardianDone[1] = 1`, no memory wisp. Guardian
   progress split into 5 + 5 so the total stays 100.
4. **Tune and save.** TUNE page now 64 rows: `FOREST GUARDIAN HP/DAMAGE` (240/16) and `DESERT GUARDIAN HP/DAMAGE`
   (320/20), saved at settings bytes 214/216 and 218/220 (x10). Slot byte 84 holds the desert rune bits; byte 80
   bit 1 holds the desert guardian flag. Map legend adds DESERT, the shrine page lists FOREST and DESERT status, the
   story page counts both flags and the mission line adds `NEXT: RESTORE THE DESERT GUARDIAN`.
5. **Checks.** BlocksDS `make`: `nr_stevie3d.nds` 268,164 B md5 `35562a2af17a88d8d05a9e00dbdf8d30`. Headless
   DeSmuME scripts `build/desert_check.py` and the updated `build/dungeon_check.py` passed every check: desert walk-in
   (y 8), gate 1 stops at z 118.45, west wall at x -137.55, rune 1 lights and opens gate 1 (walked to z 114.33),
   gate 2 stops at z 102.45, runes 2+3 open it, guardian wakes, slam 100 -> 80 HP, light hit 320 -> 304, 19 more hits
   restore it (max HP 125, `guardianDone` [0,1,0,0], no memory), memory wisp sets mask 0x01, tune desert 320 -> 310
   -> 320 -> 330 and damage 20 -> 21 with settings bytes `60 09 A0 00 E4 0C D2 00`, slot 1 summary 11% / 1 memory /
   1 guardian, reload restores desert state, runes 1/1/1, grove runes 0/0/0, max HP 125 and tuned 330/21. No-key boot
   at frame 135 in DeSmuME shows the Notareal title (`shots/stevie3d_boot_desert.png`). Shots copied to
   `shots/stevie3d_desert_*.png`, `stevie3d_story_desert.png`, `stevie3d_map_desert.png`, `stevie3d_shrines_desert.png`,
   `stevie3d_tune_desert.png`, `stevie3d_slots_desert.png`. Docs updated; 15 December ROM pack rebuilt.
   **Not verified:** the RG DS Plus, sound, real-pad play, a manual walk from spawn, the last two guardians/regions,
   and cartridge chip saves across a power-off.

## 2026-12-15 - Freebuff - WP-7.113: Legend of Stevie Greenwild Grove dungeon, Forest Guardian and memories

Owner: "continue working on legend of Stevie" with the Freebuff handoff attached (guardians, guardian dungeons, memories,
regions).

1. **Greenwild Grove dungeon.** The north-east plateau (x 100..140, z 88..132) is flattened to an 8 m courtyard with
   an 18 m blended rim; trees are kept out. A stone arch and south gap lead into room 1, room 2 and the boss room,
   with 5 m walls, rectangle collision (`collide_rect`) and two gates. Three rune stones are lit by the sword: rune 1
   (106, 125) opens the first gate (z 117); runes 2 and 3 at (106, 108) and (134, 108) open the inner gate (z 101).
   The 3D camera is pulled in along the line to Ash while inside a room so it cannot sit inside a wall.
2. **Forest Guardian.** A 6 m mossy stone machine at (120, 95) wakes when Ash enters the boss room, walks at him,
   winds up 0.9 s and slams within 4.6 m (blocked by the shield), and enrages below half health. Sword hits stagger it;
   at 0 HP it is restored: `guardianDone[0]=1`, +25 max HP and full heal, memory 6 wakes, and the 3D model stays as a
   calm stone seed. Going down resets the living guardian; runes and the restored flag stay.
3. **Eight memories.** Glowing wisps from the handoff's Chapter 3 at (-14,20), (16,-12), (-30,-24), (34,30), (-40,44),
   (120,92), (-60,60), (60,-60); walking within 1.9 m collects one and prints its line. Memory 6 is the guardian's
   reward. The STORY page now shows `GUARDIANS 0/4  MEMORIES 0/8` and the latest memory line; the slate map/shrine
   page show the grove status and memory count.
4. **Progress, tune and save.** Journey % rebalanced to 100 (slate 5, chest 8, shrines 4x4, tower 8, foe kinds 3x3,
   Stevie unlock 8, her missions 6x4, all done 4, guardian 10, memories 8x1); horse still 25%. Tune page now has
   62 rows: row 61 `GUARDIAN HP` (default 240) and row 62 `GUARDIAN DAMAGE` (default 16), stored in settings bytes
   214/216 (x10; zero falls back to default). Slot bytes 17 (memory mask), 80 (guardian bits) and 81 (rune bits) are
   added in place with the same 96-byte record, so old `SLT5` slots still load.
5. **Checks.** BlocksDS `make` in `ds/engine/stevie3d`: `nr_stevie3d.nds` 265,092 B md5
   `b2ca93c69f0cad084b75a22ff0d27599`. Headless DeSmuME script `ds/engine/stevie3d/build/dungeon_check.py` (ignored
   build file) passed every check: walk in through the gap (y 8), gate 1 stops at z 118.45, west wall at x 102.45,
   rune 1 lights and opens gate 1 (walked to z 114.3), gate 2 stops at z 102.45, runes 2+3 open it, guardian wakes
   and slams Ash 100 -> 84 HP, light hit 240 -> 224, 15 light hits restore it (max HP 125, mask 0x20, cleansed),
   memory wisp collects (mask 0x21), story/map/shrines/tune/slots screenshots checked, tune 240 -> 230 -> 240 -> 250
   and damage 16 -> 17 with settings bytes `C4 09 AA 00`, slot 1 saved (summary 17%, 2 memories, 1 guardian) and
   reloaded with guardian, mask 0x21, runes, max HP 125 and tuned numbers intact. No-key boot frame 120 in `dsrun.py`
   is the Notareal title (`shots/stevie3d_boot_grove.png`). Shots copied to `shots/stevie3d_grove_*.png`,
   `stevie3d_story_guardian.png`, `stevie3d_map_grove.png`, `stevie3d_shrines_grove.png`, `stevie3d_tune_guardian.png`,
   `stevie3d_slots_grove.png`. Docs updated: `LEGEND_OF_STEVIE.md`, `LEGEND_OF_STEVIE_BOTW.md`,
   `LEGEND_OF_STEVIE_STORY.md`, `SAVES.md`, task + knowledge entries, 15 December ROM pack rebuilt.
   **Not verified:** the RG DS Plus, sound, real-pad play, a manual playthrough of every step from spawn, the other
   three guardians/regions, and cartridge chip saves across a power-off (this emulator has no save chip).

## 2026-12-15 - Freebuff - ICW Viper Bros: brick smashing, Mario powerups and Mario Bros 2 enemies

Owner: in Viper Bros Viper should smash bricks like Mario, get powerups like Mario Bros, Mario Bros 2 and Mario Bros 3,
and fight enemies that look and function like Mario Bros 2's enemies.

1. **Bricks and `?` blocks.** `arcade.c` map now has `B` brick, `?` question block and `u` used block, all solid. Jumping
   up under a brick (head bump) breaks it into debris and knocks a coin/points out; a fire-powered Viper's fireball breaks
   bricks too. A `?` block opens on a head bump and becomes `u`. Bricks and `?` rows sit at map rows 4/5 above the
   platform so big Viper (`ph=1.15`) can walk underneath. Levels guarantee at least five `?` blocks and 8+ bricks, with no
   solid block directly above a `?` block: a brick above a `?` trapped the emerging powerup (it reversed and stuck inside
   the brick), fixed by removing the start-row brick above the `?` and stacking bricks only over bricks.
2. **Powerups.** A `?` block cycles deterministically through Super Mushroom (Viper grows big, takes a hit and shrinks
   instead of losing a life), Fire Flower (red/white Viper, X throws a bouncing fireball), Super Star (temporary
   invincibility and flashing; touching enemies knocks them out), Super Leaf (brown suit, ears and tail; hold A to glide,
   X tail spin clears enemies and breaks bricks) and 1-Up Mushroom (adds a life, up to 9). HUD shows POWER
   SMALL/BIG/FIRE/LEAF/STAR with the star timer. `plat_hurt` shrinks powered Viper instead of taking a life.
3. **Mario Bros 2 enemies.** `En` gained `vt` and `fuse`. Five variants: 0 Shy Guy (walks and turns at edges), 1 Snifit
   (slow walk, spits a pellet at Viper), 2 Ninji (hops along the ground; falls in pits are cleaned up), 3 Bob-omb (walks;
   stomp, fireball or explosion lights its fuse, then it explodes and knocks out nearby enemies), 4 Pidgit (flies on a
   bobbing magic carpet underneath it). Each level guarantees one of each variant (5 enemies), with a fallback spawner.
4. **Build and checks.** `#pragma GCC optimize("Os")` was needed at the top of `arcade.c` because the new code overflowed
   EWRAM by 0x620 bytes; release links clean now. `main.c` skips the intro only under `ARCADE_TEST`. In headless DeSmuME
   with a `-DARCADE_TEST=1` build: enter cabinet; head bump opens `?`; each powerup emerges, collects and applies (big,
   fireball spawns and breaks a brick, star invincibility kills an enemy, leaf glide slow-fall and tail spin kill an
   enemy, 1-up adds a life; all five in order); big Viper hit shrinks without losing a life (php 3 stays 3), small loses
   one (php 3 -> 2); Shy Guy walks, Snifit spits a pellet, Ninji hops, Bob-omb lights fuse on stomp and its explosion
   knocks out its neighbour, Pidgit bobs on its carpet; levels 1-8 each have 5+ `?`, 9-37 bricks and all five enemy kinds,
   and the stage 8 flag wins the game. Release ROM 2,276,740 B md5 `929955f790c68361628d6f22e6a24b12`, copied to
   `ds/artifacts/icw_wrestling/icw_wrestling.nds` and the 15 December pack (7,623,646 B md5 `35fd3472`). Tests:
   test_fixes 25/25, test_rom_markers 34/34, test_arcade has one pre-existing skate-special failure (untouched JS).
   NOT VERIFIED: the RG DS Plus, sound, and playing every level by hand with a real pad.

## 2026-12-15 - Freebuff - Tony Soprano DS: gabagool under ramps and area signs hidden behind the back wall

Owner: the gabagool at Bada Bing is stuck under a ramp, so the level cannot be finished and the ending cannot be reached; check the
other levels for unreachable goals; the signs that show what each area is are covered up by ramps, so the levels look like ordinary
skateparks.

1. **Gabagool under ramps.** `gb_place()` in `ds/engine/skate3d/source/skate3d.c` placed every slice at 1.15 m and moved it
   only away from the two obstacle blocks. Bada Bing's middle slice sat inside the central funbox (top 1.6 m) and North Caldwell's
   second slice sat inside the ramp at (0, -10) (surface 1.22 m). A new `gb_surf()` returns the rideable surface at the slice
   position (quarter pipe, ramps, wedges, blocks, boxes) and the slice is placed 1.15 m above it; the clear-spot loop now steps
   clear of obstacle blocks, non-floor boxes, props and gap pits in one fixed direction. Seen in DeSmuME on the release ROM:
   Bada Bing slices at y 1.15, 1.62, 2.75, 1.15, 1.15; North Caldwell 1.15, 2.37, 1.15, 1.62, 1.15; riding over the Bada Bing
   funbox collected its slice (`gb_count` 0 -> 1, `gb_got` 4). All seven letters on each of the five levels were checked against
   the same surface model and are reachable.
2. **Hidden area signs.** The per-level dressing rows and the landmark buildings stood behind the 6-7 m end wall (and the rows were
   at the -z end, behind the skater on 3 of the 4 levels), so the quarter pipe and wall covered them. `level_dress()` now draws a
   full-width themed facade with its large sign on the end the skater faces at spawn, on top of the quarter pipe deck (`|z| = AZ - 0.30`,
   up to 7.05 m): NORTH CALDWELL (house front, windows, hedge), SATRIALE'S (brick, awning, board), BADA BING (dark brick, neon
   lines, sign), BARONE SANITATION (yard wall, dumpsters, board). Signs sit at 3.4-5.9 m above the 2.2-3.0 m ramp. Flat text on
   a +z wall is mirrored (`txt_mir`) so it reads correctly. The pool moved onto the North Caldwell deck corner; the hydrant, crates
   and rope posts stay; hidden rows and their invisible props are removed. Seen in DeSmuME: all four facades and signs draw clearly
   from the centre of each level.
3. **Build.** BlocksDS `make` in `ds/engine/skate3d`, then `node ds/tools/build_soprano.js`: DS
   `glorified_crew.nds` 584,068 B md5 `5f99ec118c694f601a06f5c18af98dee`, verify ok, sections SKCF,SKPK,SKLV,SKCH,SKLM,ASET,MUSC;
   N64 `glorified_crew.z64` unchanged 2,101,248 B `5d95c20bc59aa7a2dc4e06dce28fb2f7`. Tests: test_skate_pro 24/24, test_skate_thps
   32/32, test_rom_markers 34/34; test_skate_levels 44/45 with one pre-existing failure (N64 template older than its source).
   Pack `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` rebuilt. NOT VERIFIED: RG DS Plus, sound, a full run to the ending,
   every pickup and letter collected in real play.

## 2026-12-15 - Freebuff - ICW: no freeze while driving, and every person's talk opens the answers

Owner: the game froze again while driving in Lakewood at 90 km/h, and many people have no conversation options.

1. **The freeze.** Every look (the 3D bodies of the wrestlers and the townsworld people) records its display lists into
   one shared pool of 190,000 words. The looks are built lazily, the first time the person is near, so the pool kept
   filling while the owner drove. Measured in the DeSmuME harness: 12 town looks cost 47,000 words, up to 14 cast looks at
   full detail cost about 133,000, the player's look 9,500 and the arena 6,300, so the total passed 190,000. The list
   writer (`rec_end`) then put its length word past the end of the pool, on top of `arena_dl`, `town[]` and `rpool`, and
   the ARM9 stopped. Three changes:
   - `arena.c` / `icw.h`: every word goes through a checked writer (`g_room`, `g_trunc`, `RW()`). `rec_end` returns an
     empty list when a list does not fit, so the pool can never be overrun.
   - `wrestler.c` `build_look2`: a look first built for the street (`lodonly`) keeps only the far model, and the far model
     is no longer recorded twice. `cast.c` gains `cast_look_lod`, used for the street and the picker; `cast_look`
     upgrades the same look in place to full detail when the ring needs it.
   - Measured after the change: boot and menu 26,393 words (arena 6,314), the Lakewood street walk 91,800, and the drive
     from Lakewood to Ponyville 87,272 (over 105,000 before).
2. **No conversation options.** Two bugs:
   - the talk advance had lost the check for an empty line, so a person with a blank fourth line showed a blank page
     before the answers. The answers now open right after the last thing the person says.
   - `npc_pts_set` checked the friendship slot against 32 instead of `sizeof friend_pts` (52). The 15 people with slots
     32 to 50 (PAT 32, ROSIE 33, CODY 34, LENA 35, GUS 36, MARGE 37, DALE 38, HANK 39, WES 40, HEN 41, JANICE 46,
     HEMAVATI 47, MARIAH 48, TINA 49, SAL 50) could never gain a friendship point. Fixed.
3. **Seen in DeSmuME:** the boot to the menu; the Lakewood street with people; the drive Lakewood to Ponyville reaching
   the Ponyville map with the pool at 87,272 words; PAT at FRIEND 0, then the answer list (MAYBE LATER / WHAT IS THE
   FARE / NICE BUS / WHO ARE YOU?) right after the third line, and `friend_pts[32] = 1` after picking an answer.
   ROM 2,277,764 B md5 `06111bea`. Pack Notareal_ROMs_all_updated_2026-12-15.zip 7,621,737 B `ae771e1b`. NOT VERIFIED:
   the RG DS Plus, a long session on real hardware, sound, and every person's talk.

## 2026-12-15 - Freebuff - ICW: Ronda, Tammi's face, an easier match, and movement that reads

Owner: Sally is now Ronda; Tammi's face is about half the size it should be; the matches are still really tough to
win; the movement is so awkward and mechanical that it is hard to tell what the wrestlers are doing.

1. **Ronda.** The dancer's name is RONDA in `cast.c` (the roster card, the name bar and the ring), in `town_data.h`
   (the street and the club lines), in `rooms.c` (THE PALOMINO stage use and the dancer), and the two friend lines that
   spoke her old name. The art files stay `fc_sally.bin`/`por_sally.bin` because they are the owner's photo, but the
   name on every screen is RONDA.
2. **Tammi's face.** Her eye points were measured off the outside of the eyes (168, 330) instead of the pupils, so
   `wrap()` cut 1.42 times too wide and her face sat small inside the head. Measured the blue in the photo: pupils at
   (199, 215) and (313, 215). With those the cut is 114 px between the eyes instead of 162, her face is 40% bigger on
   the head and the card matches Cory's and Ronda's on page 2 of the picker.
3. **Winning a match.** Three things, all in `match.c`:
   - a difficulty line on the match screen. X cycles EASY / NORMAL / HARD, the name sits in the top bar and the footer
     says `X: DIFFICULTY`. Difficulty moves the rival's sharpness by two steps and his damage by 12% either way
     (EASY skill 1 and 88%, HARD skill 5 and 112%), and it also scales the player's damage the other way.
   - a one-off match now starts at skill 2 (95% damage) instead of the story's middle at skill 3, so nothing is stacked
     against the player but the story chapters still ramp as before.
   - the cover is easier to finish for both men: `pin_esc` starts at 48 instead of 60. A near fall is still a near fall.
   - strikes now turn the wrestler into the swing when a standing rival is within 1.35 m. The body now faces the way it
     walks, so without this a sideways step made every blow miss on the facing check (`rel > 55`).
4. **Movement.** `move()` was one speed from the first frame to the last, no turn, and the walk cycle ran at a fixed
   rate whatever the ground speed. It now:
   - eases up to 0.036 (walk) or 0.074 (run) over about seven frames, and coasts down instead of stopping dead;
   - turns the body into the step at 9 degrees a frame (15 running), so a man faces where he goes instead of sliding
     sideways;
   - advances the stride by the distance actually covered, so the feet do not skate;
   - turns slowly to the nearest rival when the pad is released, so you always end up square to the man.
   The match camera is also closer and lower (`back` 3.6 + 0.8 per metre of gap, height 3.7), because the wrestlers
   were small on a DS-sized screen.

The ROM is 2,262,404 B, md5 `db5a1d35`. Seen in DeSmuME on the shipped ROM: the match screen with `NORMAL` in the top
bar and `X: DIFFICULTY` in the footer, picker page 2 with RONDA's card and Tammi's face at the size of Cory's, and a
match in play with the FIGHT! banner, both men and the referee in the ring and the closer camera. Not verified: the
RG DS Plus, the sound, whether the eased walk feels right with a real pad in the hand (only stills were looked at),
a match won or lost end to end, and the story chapters at the new numbers. Pack
`downloads/Notareal_ROMs_all_updated_2026-12-15.zip`, 7,614,619 B, md5 `994a8196`, 39 entries, its ICW file
matching the built ROM byte for byte.

## 2026-12-14 (night, second build) - Freebuff - ICW: the town is fixed, every shop has its own front, every person can be a friend

Owner: there were duplicate buildings, wrong signs on buildings, and some buildings you could not move around in. All
NPCs were supposed to get tiered friendship-based dialog, so friendships and romances feel like a game inside the game;
some NPCs could not be talked to, so they could not be befriended or dated. New art and interior decor based on what each
building is for; quick marts can stay quick marts because the story names several of them; every other building needs new
signs and designs outside and inside, with real businesses used as design research.

1. **Duplicate buildings and blocked doors.** The Lakewood quick mart and the Lakewood Lofts shared a footprint (x -24..-16,
   z 12..24), so two buildings stood in one place; the diner's door at z 26.1 was inside the lofts' 0.4 m wall margin, so
   it could not be reached. The south side of Lakewood is now two rows (row A z 12..26, row B z 27..38) with a 3-4 m
   walkway between them, and the gym, diner and lofts each have clear ground. `tools/audit_town.py` now reads
   `source/town_data.h` and fails on an overlap, a door inside another building or a person inside a wall. It reports 47
   buildings across 11 places, no overlaps, every door with standing room.
2. **Town data moved to one file.** All buildings, exits and people now live in `source/town_data.h`; `world.c` keeps the
   engine. This is what the audit reads, and it stops the layout and the art drifting apart again.
3. **Wrong signs, 26 new shopfronts.** Buildings had been borrowing another business's 128x64 facade (`fa_vane` on the
   body shop, `fa_pal` on the gym, `fa_shawns` on the laundromat and the pawn shop, `fa_binmart` on the storage yard, and
   so on). `tools/gen_town_signs_a.py` and `_b.py` draw 26 new facades in the shipped format (32-byte RGB15 palette +
   4096 bytes 4bpp), every one with its own name on the fascia. Real businesses were the reference: Planet Fitness (gym),
   Waffle House/Denny's (diner), a highway truck stop, Maaco/Jiffy Lube (body shop), a coin laundromat, Public Storage
   (orange roll-up units), Cabela's/Bass Pro (bait shop), the pawnbroker's three brass balls, Motel 6 (VACANCY pylon).
   Quick marts keep the quick mart front on purpose. Every one of the 47 facades was decoded back and read as a contact
   sheet; that is how `fa_truckstop` (name clipped at the edge) and `fa_house2` (two lines over each other) were found
   and fixed.
4. **Interiors that match the building.** Six new rooms in `rooms.c`: the auto shop (lift, car on it, tool wall, tyres),
   storage unit (roll-up door, boxes, mattress), haul yard (flatbed, pallets, crates), bait and tackle (rod rack, lure
   board, minnow tank), the pawn shop (cases, guitar, three balls), the laundromat (washers, dryers, folding table,
   change machine), plus the hay shed and the silo shed. `room_run` takes the building's own name, so the three diners
   and the two motels show the sign of the place you entered instead of the first one built.
5. **Friendship and romance for every person.** Every NpcDef has a unique `fs` slot (1-50), a question with three answers
   and two `friend` lines. The greeting already had six levels; the last two spoken lines now become the friend lines from
   FRIEND 2, and at FRIEND 7 the partner line is its own. The cast>=100 block that stopped townsfolk being courted is gone:
   any man or woman who is the other half can be asked out at 2 points, asked to move in, and taken out again. The three
   dancers keep their club path. `friend_pts` grew 32 -> 52 and the save magic is `ICWJ`, so an old save starts fresh once.
6. **Partner storage.** `dating`/`movein` now store the friendship slot, not the cast id, because several townsfolk share
   one id (100-109). `npc_cast_at`, `npc_name_at`, `npc_town_look_at`, `npc_fs_of_cast` and `npc_card_at` turn the slot back
   into a body, a name or a portrait, so the phone, ringside, the flat and the morning scene agree. The twelve town looks
   now have twelve portrait cards, so a date with a townsperson has a face.
7. **Memory.** The 26 facades are 107 KB of ARM9 image and the link went 128 KB past `0x02380000`. The phone map's second
   screen buffer (96 KB) is gone: the map is painted straight onto `ui_back` each redraw. The card shop now shares the
   town's display-list pool (`town_geom_pool`), 48 KB back, because the town is rebuilt on the way out of Holo Hits.

The ROM is 2,262,404 B, md5 `b4564d58`. Seen in DeSmuME: the rebuilt Lakewood street with the QUICK MART shopfront, the
phone map with all nine buildings as separate named blocks, the AUTO SHOP interior with its lift and tool wall, and
MEREDITH at FRIEND 5 with her question and the answers ASK THEM OUT and HOW IS YOUR WEEK GOING. Not verified: the RG DS
Plus, the sound, the intro at full length on hardware, and a townsperson taken on a full date in play (the date scene was
not walked end to end). Pack `downloads/Notareal_ROMs_all_updated_2026-12-14e.zip`.

## 2026-12-14 (late) - Freebuff - ICW: the intro works again, with new graphics and new wrestling

Owner: the intro is broken again after the rework. The touch screen must skip the game, the screens must be on the
correct panels, the two wrestlers must wrestle in the ring, and the body must fall through the gap from the top screen
to the bottom screen. Improve the graphics of the intro, and make the wrestlers' motion new and updated, not the old
mechanical function. No random belt graphic at the start. Then a new zip.

1. **Structure (`intro.c`).** The two-screen shape the owner liked is back, and the five-shot version is gone. Act 1
   on the top screen (`lcdSwap` once for the mark): both men walk in, tie up, Viper shoves him off, Steve returns a
   clothesline, lifts him and throws him up out of sight. Act 2: `lcdSwap` so the 3D runs on the bottom panel and the
   broken canvas edge plus the title card sit on the top. Viper falls in and flattens on the canvas, Steve follows him
   down and covers him, the count goes 1, 2, 3 on the top screen, then `lcdSwap` back and the start menu drops onto the
   bottom screen with the same `DROP[14]` table as the old intro.
2. **Motion.** `walk`, `tieup`, `shoved`, `swing`, `taken`, `lift`, `held`, `flat` and `cover` are keyed pose pairs
   blended with `ease` (smoothstep), so every beat settles instead of snapping. Each beat has its own camera value and
   its own sound. `pose_lerp` blends the shove so Viper does not snap back to the tie-up.
3. **Pictures.** A soft two-box shadow under both men, four blinking camera flashes in the crowd, a camera that
   pushes in for the tie-up and pulls back under the lift and the throw, a camera shake on the clothesline and the
   throw, `shards()` for the broken canvas edge, and a bookable title card (`INTERNATIONAL CHAMPIONS WRESTLING`,
   `INDIE PROMOTION`, a gold rule, `LAKEWOOD, WASHINGTON`). The count is drawn into `ui_back` and flipped with
   `ui_flip(sub)`, because `ui_flip` overwrites the panel with `ui_back` and would wipe a direct draw.
4. **Memory.** EWRAM was at its limit (`0x02380000`), and the new intro is about 6 KB bigger, so `house.c`'s warehouse
   texture pool went from 40,000 to 38,000 bytes. The link then passed.
5. **The pack.** `Legend of Stevie` was only in `ds/engine/stevie3d`; no pack carried it. It is now
   `roms/NDS/Legend of Stevie.nds` in the pack folder.

Seen in DeSmuME on the shipped ROM (2,131,332 B, md5 `da0d0d2b`): the studio mark at frame 60, the tie-up at 200, the
lift at 380, Viper's legs leaving the top of the frame at 395, the picture on the bottom panel at 410 with him falling
in, the cover at 470, `1` at 530, `2` at 560, the menu at 620, and the menu at 340 after a 6-frame tap at frame 300
(`screens/icw_intro_*.png`). START at frame 300 also skips. Not verified: the RG DS Plus, the sound, the intro played
at full length on hardware, and Legend of Stevie in play. Pack
`downloads/Notareal_ROMs_all_updated_2026-12-14d.zip`, 7,592,491 B, md5 `4b4c52d1`, 39 entries; its ICW and Stevie
files match the built ROMs byte for byte.

## 2026-12-14 - Freebuff - ICW: the car hurts people, the gym trains you, every entrance is his own

Owner: a car hit knocks a person down and injures them; over 40 mph they dislike you; the gym improves the
wrestler's stats for the ring; every wrestler gets a unique entrance from his own character; a champion shows the
belt off at the entrance stage.

1. **The car (`world.c`).** `car_hit_people()` runs after every driving step. Anyone within 1.7 m of the car while it
   moves goes down for 300 frames (`Npc.down`), is drawn low on the ground, gets up with `hurt` set and limps at 55%
   speed for the rest of the visit. Over 40 mph the hit also takes 3 friendship points (`npc_pts_set`) and the phone
   says so. The car takes speed off the hit. The top speed went from 65 to about 90 km/h so 40 mph is reachable, and
   the speed line now reads `SPEED n KMH m MPH`.
2. **The gym (`world.c`, `rooms.c`, `match.c`).** THE BENCH in the LAKEWOOD GYM runs `gym_train()`: one hour of game
   time, one `train_pts` a day up to ten, saved. In `hurt()` each point lands as `train_pts / 2` extra damage on the
   rival and takes `train_pts / 4` off what you take. The room prints the level: `POWER 1/10`.
3. **The entrances (`match.c`, `world.c`).** `ent_line()` gives each of the 27 wrestlers a line from his own file
   (THE FARM BOY for Steve, THE SERPENT for Viper, THE CHEF for Bmac, THE DANCER for Sally and so on). The name
   banner goes up, then the line, and the pyro follows the person: none for a heel (boos instead), the bigger show for
   `cast_fame` 3. `ent_belt_of()` finds the belt he holds: the belt graphic comes up over the name, then
   `BELT_NAME`, and he raises it for the rest of the stage pose. Each man's entrance has its own clock now
   (`enter_who`), so the second man gets his name and his belt too - before this the rival's entrance was silent.
   The ramp walk is about twice as fast (0.055 from 0.022), so two entrances take about 8 s, not 20 s.

Seen in DeSmuME: the gym note `POWER 1/10` after A at the bench; the car hit note `YOU HIT SOMEONE AT OVER 40 MPH.
THIS TOWN REMEMBERS`; VIPER's entrance with `ICW WORLD TITLE` and the gold belt graphic over his name.
Not seen: the knocked-down body on screen (the test car was on top of the person), the limp after the hit, and the
friendship drop read off the save. Not verified: the RG DS Plus and the sound.

ROM 2,082,180 B, md5 `428eeb23`. Pack `downloads/Notareal_ROMs_all_updated_2026-12-14c.zip` (7,505,288 B, md5
`928eb119`), ICW inside byte for byte the new file.

## 2026-12-14 - Freebuff - ICW: an entrance for every wrestler, a flat you can rearrange, a town that says who is on shift

Owner: implement the three follow-ups of the GTA 5 / The Sims 4 / WWF WrestleMania 2000 study, then give a new zip
with all the games.

1. **Pre-match entrance, for everyone (WM2000).** The walk in `match.c` (down the ramp, up the steps, between the
   ropes, with the wrestler's own theme) existed, but it ran only for a wrestler who had a theme of his own. Every
   wrestler gets it now. A name banner (`banner_text`) goes up on the bottom screen as he comes out, and
   `entrance_pyro()` draws two columns of pyro on the stage for 90 frames. SELECT still skips the entrance.
2. **ARRANGE THE FLAT (The Sims 4).** In the flat, SELECT opens the move mode. The D-pad slides the chosen piece on a
   half-metre grid and the room is rebuilt for each step, L and R pick another piece you own, A keeps the place and
   saves it, B puts it back. Every bought piece is shifted by a saved offset (`deco_dx`, `deco_dz`, applied by
   `DECO_SHIFT` in `apt_fill`). A wall piece slides along its wall only, so a poster never hangs in the middle of the
   room. The offsets go into the save record, so **the save magic is now `ICW8`** and an older file is refused once.
3. **The town keeps its routines (GTA V).** The routines were already in the build: `NpcDef` carries a work place, a
   home, the shift hours and a schedule flag, `npc_update` walks each person to the door of the place that owns the
   hour, they go home after nine, and the fans leave the street after eleven. What is new is that the routine is
   visible: the door prompt now says who is inside on a shift until a given hour, like the blips in GTA V.

Seen in DeSmuME on test builds: the entrance with both pyro columns and the STEVE banner
(`screens/icw_entrance_pyro.png`), and ARRANGE with the sofa after three RIGHT and one UP press, the offsets at
`+3 -1` and the sofa moved (`screens/icw_arrange_mode.png`). ROM 2,079,108 B, md5 `97d632f3`.

Not verified: the Anbernic RG DS Plus, the sound, the door line on a normal save, and the refusal of an `ICW7` save
(the old format was not available to try).

Pack: `downloads/Notareal_ROMs_all_updated_2026-12-14b.zip` (7,503,019 B, 38 entries, 28 files, md5 `933b06eb`), the
same `roms/<console>` folders as the earlier packs, with a fresh `README.txt` of sizes and md5s. The ICW file inside
is byte for byte the new build; every other file is the earlier 14 December pack.

## 2026-12-14 - Freebuff - ICW: the opening, rebuilt as a five-shot presentation

Owner: look at GTA 5 (3D open world, strip club, NPCs), The Sims 4 (home customisation, life simulation) and WWF
WrestleMania 2000 (the rest of the wrestling game) to decide how to improve ICW, and make the intro cutscene less
mechanical and more professional.

What the three games say, and what was taken:
- **WWF WrestleMania 2000** opens with a montage of its stars and ends it with one of them walking the ramp into the
title screen, and every match begins with a full entrance: theme, pyro, the TitanTron, the name on screen. Taken: the
ramp walk with the pyro behind the wrestler and a television-style name plate.
- **GTA V** never opens on a face. It opens on the place, holds the wide shot and moves slowly, then cuts to the
person; the picture is letterboxed and captioned with the location. Taken: the establishing shot, the eased dolly, the
letterbox, the place and time caption, and a cut on action instead of one long take.
- **The Sims 4** presents its home and its life as calm, readable cards. Taken: the quiet title card at the end, with
the belt, the name and nothing else.

`source/intro.c` is rewritten. The old opening was one 230 frame lock-up with a fixed camera, a second long take, and
the wrestler falling through the gap between the screens. The new one is five shots:
1. The arena from the back of the house, a slow push in, letterboxed, "LAKEWOOD, WASHINGTON" and "DOORS AT SEVEN".
2. The ramp: STEVE walks toward the ring, the camera tracks him from the side, two pyro columns fire on the stage, and
a name plate reads STEVE - THE PEOPLE'S CHAMPION.
3. He steps through the ropes while VIPER waits and taunts, with VIPER's plate.
4. The lock-up, the lift, the slam, a camera shake on the landing and "AND THE CROWD IS ON ITS FEET".
5. The pull back over the whole arena, the ICW belt, INDIE PROMOTION, and A: START.
A, START or the touch screen still skips from the first frame, and the menu still drops in at the end. The studio
mark is a small line in the letterbox, not a full-screen logo card, so the game is on screen immediately.

Seen in DeSmuME, sampled from a normal boot (no keys): `screens/60_intro_arena.png`, `61_intro_ramp.png`,
`62_intro_ring.png`, `63_intro_title.png`; and the menu is reached by frame 1200.

ROM 2,076,036 B, md5 `4b174185237139c189b8a35812587e61`; artifact `ds/artifacts/icw_wrestling/icw_wrestling.nds`.
Tests: `test_wrestle_ds.js` 22/22, `test_tasks.js` 36/36, `test_docs.js` 86/86.

Not checked: the opening watched at full speed end to end (the four screens are single frames), the timing of the pyro
against the music, and hardware.

What the study suggests next, in order: a real pre-match entrance for the wrestler you pick (WM2000's biggest
missing piece here), routine-driven town NPCs with places to be at set hours (GTA V), and free placement of the flat's
furniture with a grid and rotation instead of fixed slots (The Sims 4).

## 2026-12-14 - Freebuff - ICW: a meal at the table, the Palomino's dancers, and the morning after

Owner: a restaurant should have a cutscene where you sit down and the food comes to your table; the strip club
should have lap dances from the topless dancers, tipping, a better chance of a phone number the more you tip, and
dates with the women whose numbers you have, the way GTA V does it; and with a partner the next day should start in
bed with them, in your place if you have one and in theirs if not.

What GTA V does (the model used): at the Vanilla Unicorn you tip the girl on stage to raise how much she likes you;
a private dance costs about $40 and is a small game of flirting (safe) and touching (worth more, but the bouncer
throws you out after three catches); fill her like bar and she offers her number (GTA Online) or to go home with you
(story), and having the number lets you call her at night for another date.

What is in the game now:
1. **The meal**: the diner, the Chinese buffet and Papa G's each have a table to use. Using it charges for the meal
   ($12, $8, $10) and plays a cutscene on the bottom screen: you sit by the window, the waiter walks in with the tray
   and the plate rides out, then the plate lands in front of you, steaming, and you eat it. It gives spirit for the next
   match.
2. **The Palomino**: two dancers, SALLY (who wrestles for ICW and dances here) and MARIAH, stand in the club. The
   stage takes tips of $5, $20 or $50 and each tip raises that dancer's LIKE by one to three points and is remembered.
   The private room charges $40 for a lap dance: fill the like bar with FLIRT (safe, +1) or TOUCH (+3, and 45% of the
   time the bouncer looks through the curtain; three catches and you are thrown out). Fill the bar and she may write
   her number down: 25% + 4% for each point of LIKE + 1% for every $8 tipped, capped at 95%.
3. **The payphone** lists every number you hold. Calling after seven in the evening asks her out; the town's own date
   scene runs, she becomes your partner, and the date money and place are the usual ones.
4. **The morning**: when you sleep with a partner, the next day starts with a cutscene of the two of you in bed with
   both portraits on the pillows. You wake in your own flat if you rent one (where the furniture you bought is), and
   at her place if you do not; the room you are in changes to match.

The club's state (likes, tips, which numbers you hold) is in the save, so the save magic is now `ICW7`; an `ICW6` file
is refused and a new game starts.

Seen in DeSmuME: `screens/56_meal_service.png` (the waiter at the table with the plate on the tray), `57_club_tips.png`
(the stage, a dancer's like bar and the three tips), `58_club_private_dance.png` (SALLY dancing in the private room,
the like bar and CAUGHT 1/3) and `59_morning_after.png` (the morning bed with both faces). The four screens are from
`make DEFINES=-DSCENE_TEST=n` builds, which boot straight into the scene.

ROM 2,122,116 B, md5 `7b4a63cc47de28e77bda4c6e75a02106`; artifact `ds/artifacts/icw_wrestling/icw_wrestling.nds`.
Tests: `test_wrestle_ds.js` 22/22, `test_tasks.js` 36/36, `test_docs.js` 86/86.

Not checked: a meal or a lap dance reached by walking into the building in the normal game (the screens are from test
builds), the payphone date (the like-bar to number roll is random, so a run may end without a number), the room change
when you wake at her place, and hardware. The dancers keep their outfits; the models are the same low-poly wrestlers
the rest of the game uses.

## 2026-12-14 - Freebuff - ICW: four new wrestlers, drink, paydays, a work rate, one of each building, and a flat you fill

Owner: the four other wrestlers' faces are on GitHub (MANY, TAMMI, CORY, SALLY), plus alcohol, no duplicate buildings,
dialogue that changes with friendship, weekly and biweekly pay, a work rate that people notice, and Sim-style
decorating.

**The four face wraps are in the repository** in commit 85949a5 (`Many Masks.png`, `Tammi.png`, `Cory.jpg`,
`Sally.jpg`, uploaded at the root). They are copied to `ds/icw_source/refs/photos/<name>_facewrap.jpg` and cut by
`tools/gen_four_faces.py` with the same rule as the first eleven: the eyes are measured in the picture (MANY 180 and
330 at y 185, TAMMI 168 and 330 at 205, CORY 196 and 347 at 264, SALLY 525 and 1128 at 560), the face centre goes to
u 32 and the eyes to v 31.5 of a 64x64 head, the vignette is flattened to the wrap's own skin tone, and the person's
hair is drawn in their own colour. The tool also writes the 46x46 menu cards and prints the contact sheet at
`ds/docs/icw_four_faces_preview.png`. Two things are drawn, not photographed: the mask on MANY's card halo and the
body, hair and clothes around every face.

What changed in `ds/icw_source`:
1. Slots 9 to 12 are MANY (masked luchador, gold and red, fame 3), TAMMI (blonde, rich: a $2,000 trust fund paid once
   per save), CORY (the son of a legend, fame 2, the crowd is there for the name) and SALLY (red curls, a curvy build
   in skimpy gear, the dancer from the Palomino). Each has a theme, a finisher and a home on the street, and each
   face is the owner's picture.
2. Alcohol: `drinks` on the player, $4 a beer at the Palomino bar and the Quick Mart cooler, one drink wears off each
   game hour. Two drinks make you walk at 82% speed and hit for 125%; past eight the camera banks, the phone picture
   rolls line by line like a bad aerial, and the pickup pulls, loses top speed and takes half the throttle.
3. No duplicate buildings: the motel and the houses on Maple St, West End, The Blocks and the creek each had their own
   door open on Steve and Rebecca's trailer or farmhouse. Rooms 19 (THE MOTEL ROOM) and 20 (A HOUSE) are new, with
   their own furniture and tenant; the trailer and the farmhouse now belong to them alone.
4. Dialogue changes with each level: six levels (stranger, talked once, friend, one of theirs, dating, moved in), each
   with its own greeting; a stranger is offered WHO ARE YOU?, a friend at 5 points is offered HOW IS YOUR WEEK GOING?,
   and the person you are seeing gets SAY SOMETHING SWEET. The extra answers are numbered by the order they are
   offered, so a level that has no extra never leaves a blank row.
5. Pay: a shift banks its wage (`wage_owed`) and the money arrives on payday. Quick Mart, the gym and the diner pay
   every 7 days; Goodwill and the Chinese buffet pay every 14, as the owner asked. The buffet also hires now
   (`JOB_BUFFET`, its own counter and HELP WANTED sign).
6. Work rate (`work_rate()`, 0..10) from shifts worked and the critic's grades in the ring: it adds a little to each
   shift's pay, it changes what a friend says about your week, and a famous wrestler's purse is worth 10% more per fame
   point.
7. The flat: 14 things to buy instead of 8, so there are three posters, a clock and a mirror for the walls and an
   armchair, a coffee table and a sofa for the floor. `SHOP_WALL` says which is which, each wall piece hangs on a wall
   in its own place with a frame, and each floor piece has its own corner. The furniture aisle is two columns of seven
   with the description on the footer.

The save record grew (32 friend slots, drinks, the banked wage, the payday, the work rate and the trust fund), so the
save magic is now `ICW6`; an `ICW5` file is refused and a new game starts. Say so to the owner before they report a
lost save.

Seen in DeSmuME: `screens/50_dialogue_friend6.png` (the friend-level greeting at FRIEND 6), `51_dialogue_week_answer.png`
(the five answers with HOW IS YOUR WEEK GOING?), `52_furniture_aisle.png` (14 items, two columns), `53_flat_decorated.png`
(every decoration bought: framed posters on the wall, sofa, armchair, table, lamp, plant, rug), `54_drunk_wobble.png`
(nine drinks: the banked top screen and the rolling phone) and `55_roster_four_new.png` (page 2 of the picker, with
MANY, TAMMI, CORY and SALLY on real faces; this shot is from the shipped ROM).

ROM 2,112,900 B, md5 `b143d39fa77c4099a66da4e4b5eb077b` (rebuild with the photo faces); artifact
`ds/artifacts/icw_wrestling/icw_wrestling.nds`. `node ds/tests/test_wrestle_ds.js` 22 of 22,
`node ds/tests/test_readme.js` 7 of 7, `test_tasks.js` 36 of 36, `test_docs.js` 86 of 86.

Not checked: the two new rooms walked into from the street (they were built and the IDs are wired, but no door was
opened), a payday actually landing after seven days of play, a beer bought at the counter (the effects were shown on
test builds that set `drinks`), the pickup driven while drunk, a match fought with the strength bonus, the tapped UI,
and hardware.

## 2026-12-14 - Freebuff - Somari Maker: the ten Mario Maker 3DS upgrades

Owner: "fantastic do all of those things and once somari maker is finished give me a zip file with all the updated ROMs".

All ten upgrades from `docs/SOMARI_MAKER_SMM3DS.md` are in `ds/engine/maker2d/source/main.c`:
1. Two medals per course. The clear byte carries bit0 cleared, bit1 medal one, bit2 medal two, so a save from before
   still reads as cleared. Medal one is the clear; medal two is every coin, or no hits when the course has no coins, and
   its condition is shown as `SECOND MEDAL: HIDDEN` until medal one is earned.
2. Lessons: menu row CREDITS / MUSIC / LESSONS, eight pages (one per tab, three lines each), TRY IT opens the editor on
   that tab with a fresh level, and the finished pages persist in a new `u8 lessons` byte.
3. Slot cards keep their thumbnail and now show the theme and state.
4. `part_locked()`: bosses, loop, tunnel, ON/OFF switch and warp pipe need 16 medals; the cell draws a lock and the tap
   and the paint are refused.
5. A typed share code: the level is trimmed to its last used column, packed with the save packer, written in base 32, and
   read back through a 32-key pad (12 characters a pass) or from a `.code` file on the card. A 90-wide test course is
   103 characters; a course too big says so.
6. EXPORT refuses a slot that was never cleared.
7. LUCKY (or X) on the campaign screen picks an uncleared course at random.
8. The editor's top bar counts parts against the 2200 cap and the objects, red past the cap.
9. Start and goal carry a frame on the editor's top-screen view.
10. The play HUD carries the medal row with the live coin count.

The save magic moved to `SOMARIMK3` for the lessons byte; a `SOMARIMK2` file is read field by field through a shorter
`SaveX_OLD`, so old levels survive.

Seen in DeSmuME (shots `shots/somari_maker_menu.png`, `_lessons.png`, `_lesson_page.png`, `_campaign_medals.png`,
`_editor_pins.png`, `_play_medals.png`, `_code.png`): the menu with the LESSONS button and `0/80 MEDALS`, the lesson
list and a page, the campaign grid with the LUCKY button and the hidden-medal line, the editor with the BOSSES tab
locked, the start pin, the `244/2200P 0F` bar, the campaign medal row, and a 103-character code. A test build that
decodes its own code and re-encodes it printed `ROUND TRIP OK` with the tiles, name and theme intact.

ROM 537,988 B, md5 `d7d3bfdbc371618336d41780dc44a9de`; artifact `ds/artifacts/somari_maker/somari_maker.nds`, md5
`643886065036235d15b06d58a5c33a5e`. `node ds/tests/test_somari_maker.js` is 41 of 41.

Not checked: a medal actually handed out (needs a full campaign clear in the harness), the chip and SD save paths (this
emulator gives this ROM no chip and no card), the tapped keypad, and hardware. Zip of the current ROMs:
`releases/NOTAREAL_ROMS_2026-12-14.zip`.

## 2026-12-14 - Freebuff - Somari Maker: a save that works on the handheld, and the 3DS lesson

Owner: "now find a in-game save solution for somari maker after you do a deep dive of how to improve upon somari maker by
making it more like Mario Maker 3DS".

1. Save (`ds/engine/maker2d/source/main.c`). The maker saved only to `<rom>.sav` through FAT, which needs a DLDI driver;
   DraStic does not patch one, so the game had no save on the owner's handheld. It now writes to the cart save chip first
   and the SD file second:
   - probe with a pattern at the far end of the chip, wait three frames, read back, type 2 then type 1;
   - record `["SMR2"][length][crc][packed image]`, written whole and read back before it counts;
   - the 92,532-byte image (progress + 8 slots + 8 sub areas) is run-length packed first: runs of equal bytes and literal
     blocks; a model run over eight typical levels gave 5,396 bytes (5.8%), which fits the 8 KB chip;
   - the medium shows on the menu top-right as `CART`, `SD`, `CART+SD` or `NO SAVE`;
   - the old SD file format is unchanged, so existing saves load.
   Seen in DeSmuME: the ROM builds (528,772 B, md5 `d8b3bd512120b9510f495ba7339e1ecb`), boots to the title and the menu,
   and the corner reads `NO SAVE` (red) because this emulator offers no chip and no SD card. No chip write was ever read
   back here.

2. Deep dive, `docs/SOMARI_MAKER_SMM3DS.md`: what Super Mario Maker for 3DS actually is (all 32 basic parts from the
   first boot, four art styles, 60+ tools, Yamamura's Lessons with Mary O., Super Mario Challenge of 100 courses with two
   medals each and the second condition hidden at first, Coursebot course cards with thumbnails, local wireless and
   StreetPass sharing, no upload or search, no Mystery Mushroom), what Somari Maker already matches, the ten upgrades
   ranked for this engine (medals per course, lessons, course cards, all basic parts at boot, a typed share code on top of
   the new packing, "prove it" before export, a random campaign pick, visible course limits, pins on the top screen,
   medal row on the HUD), what not to copy (online anything, wireless, costumes, more Nintendo courses), and the order to
   build them: medals, lessons, course cards, share code.

## 2026-12-14 - Freebuff - Finish Legend Of Stevie, then saves for three games

Owner: "okay finish up anything that makes the game incomplete, after that I want to look into solutions to havin in game
saves for the wrestling game the skateboarding game and the legend of Stevie".

1. Gaps closed in `ds/engine/stevie3d`:
   - The live unlock is now proven in one run: three of Ash's four true in the world, the shrine cleared as the fourth,
     `STEVE IS BACK. STEVIE CAN WALK HERE NOW` in the same run, `STAMINA 125`. `shots/stevie3d_unlock.png`.
   - Stevie's find proven: start at the lantern, missions page reads `FIND STEVE'S LANTERN  DONE`, `PLAYING: STEVIE`.
     `shots/stevie3d_find.png`.
   - The save path: `sv_probe()` writes a pattern at the far end of the chip, waits three frames for the commit, reads it
     back; `sv_save()` reads the whole record back and only says `SAVED TO THE CARTRIDGE` when it matches, else
     `THE CHIP DID NOT KEEP IT`; the page prints the chip type. Test builds `-DSTORY_TEST=3` (three missions true, the
     shrine not) and `-DSTORY_TEST=4` (Stevie at her first find) made the two runs above possible.
   - Missions page: `PLAYING:` no longer runs off the right edge.
   - Still open and reported as such: sound effects (all seven PSG channels are taken by the music), a dodge roll, items,
     the run/glide rows, and the save proof itself.

2. Saves, the owner's next question. `docs/SAVES.md` writes up the options and the measurements:
   - Cart EEPROM/FLASH is the road that works on the RG DS Plus under DraStic (it emulates the cart chip).
   - DLDI + libfat cannot be the first choice: DraStic does not patch a DLDI driver, and this kit's ARM7 has none, so it
     needs `dldiSetMode(DLDI_MODE_ARM9)` and only helps on real flashcarts.
   - `cardEepromGetType()` returns -1 for this homebrew ROM in DeSmuME even though DeSmuME reports a 64 Kbit device, and
     it still does after the wait and the read-back, so nothing can be proven here. The handheld test steps are in the doc.
   - Wrestling: `save_write`/`save_read` were stubs that always failed, so a created wrestler and the career were lost.
     They are now a real `[magic][len][crc][data]` record over the cart chip with the same wait and read-back.
     `nr_wrestling.nds` built, md5 `3aa85d87e225ece94e67a2849125bead`; never run.
   - Skateboarding already had the chip-with-verify plus a DLDI fallback, so it is unchanged and is the reference pattern.

ROM `nr_stevie3d.nds` 136,068 B, md5 `6d20b574b0f999a6bceadade47b3a8a5`. Checks: docs 86, knowledge 41, tasks 36 pass.

## 2026-12-14 - Freebuff - Legend Of Stevie: Stevie, Ash, old Steve and the word he never says

Owner gave the story: "Stevie is a tan white woman with red hair and Ash is her brother with the same skin tone with dark
brown hair. the old man that tells Ash is an Old Man named Steve that is never stated outright that he is their father
but there are small hints throughout the game. it never mentions their mother. not even once. after all the missions are
complete Steve reappears in the game partially transparent as a ghost, after you complete all the missions you can now
choose to play as Stevie as well. if you play a Stevie there's an additional four missions in her part of the adventure.
if you complete all of Stevie's missions, the only dialogue the ghost of Steve has left to offer is positive
affirmations with parental love."

Built it in `ds/engine/stevie3d/source/main.c`:
- `hero` 0/1. One person model, two colour sets: Ash dark brown hair `RGB15(12,8,5)` and a green tunic, Stevie red hair
  `RGB15(31,10,4)` with a long fall down her back and a deep red tunic. Both use one skin tone, `RGB15(26,20,14)`.
- Ash's four missions, each read from the world's own flag: open the chest, clear the shrine, climb the tower, put down
  one of each foe (`kindKilled[]`). The panel's message row is now `NEXT: ...` whenever nothing else is happening.
- All four done: `STEVE IS BACK. STEVIE CAN WALK HERE NOW`, and the ghost appears, drawn in its own polygon batch at
  `POLY_ALPHA(13)` with a sine bob. The HERO row (last row of the game-numbers page) then allows Stevie.
- Dialogue: within 3.5 m the panel shows the ghost's line and `A` turns the page. Stage 1 is six hints that never name
  him father; stage 2, after Stevie's four, is five lines of plain love.
- Stevie's four: find his lantern, find his coat, find the letter, tell Steve. The three tokens are props in the world.
- A fourth page under `SELECT` lists both mission sets and what Steve has become. Ghost and tokens are level markers
  18-21. The save record is `STV4` with `story[26]`.

Docs: `docs/LEGEND_OF_STEVIE_STORY.md` (the bible: characters, Steve's hints, the order of the story, the mother rule).
ROM `nr_stevie3d.nds` 136,068 B, md5 `cfab15fd3c82af9605049f982c62ae28`.

Seen in DeSmuME: Stevie on the road with red hair and the pale ghost beside her, `STEVIE HP 100/100` on the panel, and
the ghost saying `I AM PROUD OF WHO YOU BECAME` after an `A` press; the same ghost in stage 1 saying `I WAS CLOSER THAN
YOU THOUGHT` to Ash; the missions page with Ash's four `OPEN` and `STEVIE: LOCKED`; and `NEXT: OPEN THE CHEST` on the
panel. Shots: `shots/stevie3d_stevie.png`, `_steve_love.png`, `_steve_hint.png`, `_missions.png`, `_next.png`.

Not checked: the live unlock in one run (the harness runs at about one frame a second, so a test build with
`-DSTORY_TEST` set the flags instead), Stevie's finds by walking, the story after power-off (no save chip), hardware.

## 2026-12-14 - Freebuff - Legend Of Stevie: Breath of the Wild, researched and adapted

Owner: "okay I want you to take a look at some detailed research on breath of the wild and trying to adapt that to our
own version of The legend of Stevie".

Wrote `docs/LEGEND_OF_STEVIE_BOTW.md`: what BoTW's systems are (the stamina wheel that only drains while climbing up,
climb anything, the paraglider, rain that makes hands slip, cold that drains hearts, shrines sized at about ten minutes
for one spirit orb with four orbs per heart or stamina fifth, towers that reveal a region map and become teleport points,
cooking effects of 30 s per ingredient, weapons that break to force improvisation, and the map -> goal -> travel ->
fight -> cook -> shrine -> orb -> tower loop), and a table mapping each one to this game and its DS limits.

Four of the rules are now in the ROM: a **shrine** that clears on its pad for **+25 maximum stamina** (the vessel for a
spirit orb), a **tower** that costs **40 stamina** and **reveals the panel map**, a **campfire** that cooks a **meal
(heal 25, refill stamina) every 20 s**, and a **cold band above 30 m** that costs **4 health every 3 s** unless Ash is
warm at the fire. All three landmarks are level-page markers (15, 16, 17) and are in the STV3 save record.

ROM `nr_stevie3d.nds` 128,900 B, md5 `9b615e5ba7d33b740c832ef3c3cc9a47`. Seen in DeSmuME: the shrine marker reading
`STAMINA TAKEN` after `A` put Ash on the pad; the tower marker reading `MAP REVEALED` beside the 12 m tower; and, after
the shrine, the tower and a meal, the panel reading `STAMINA 125`, `MAP KNOWN - TOWER ACTIVE` and `COOKED MEAL`. A test
build started at (170, -190) showed `Y 39`, `ASH HP 96/100` and `THE COLD BITES`.

Not checked: the landmark flags after a power-off (no save chip here), the BoTW reward choice of heart or stamina, rain,
ingredients, and hardware. Test hooks added (not in the shipped ROM): `PAGE_START`, `SEL_START`, `START_X`, `START_Z`.

## 2026-12-14 - Freebuff - Legend Of Stevie: grime/industrial music, in the style of Wolverine

Owner: "I want the music in legend of Stevie to have grime industrial feel similar to that of the 1994 super Nintendo
game wolverine".

The ROM had no sound at all, so the music is new. Two 32-step tracks are written as note tables and played on the DS PSG
channels and the noise channel through the existing ARM7 mailbox: GRIME at 145 BPM in A minor for the plateau, and BOSS
at 168 BPM in E minor with a chromatic bass, a tritone stab and high blips. The bass is a staccato square answered by a
detuned copy of itself, the stabs are two short notes, the bleeps are thin, and the drums are gated noise, which is the
Wolverine: Adamantium Rage recipe (1994, Dylan Beale: square-wave bass, orchestra stabs, eski bleeps, crunchy drums).
The BOSS track comes in by itself when an enemy is within 9 m. Eight rows on the game-numbers page set the music on or
off, the track, the tempo and four volumes, and they go into the save record.

ROM `nr_stevie3d.nds` 125,828 B, md5 `06597e7235837bd9a38e97b8eb00cbd2`. Seen in DeSmuME: the eight music rows, and
the page footer stepping `GRIME BAR 1 STEP 16` at frame 150 to `STEP 29` at frame 225; frame 120 of a no-key boot is the
plateau. Shot: `shots/stevie3d_tune_music.png`, `shots/stevie3d_boot_music.png`.

Not checked, and important: nobody has heard it. The harness runs DeSmuME muted and captures no audio, so the pitch,
balance and drum sounds are unproven; they need the owner's RG DS Plus with sound on. Also unproven: the automatic BOSS
switch, the music rows surviving a save, and hardware timing. `music_tick()` now uses the frame time the ROM measures,
because on 1/60 s the track ran at half speed when the scene fell below 60 frames a second.

## 2026-12-14 - Freebuff - Legend Of Stevie: the fight numbers are a page, and a save file for it

Owner: "now let's get back to work on legend of Stevie".

SELECT now cycles three bottom screens: the panel, the level map and a new fight-number page. The page lists all 49
numbers the fight reads - 13 for Ash and the sword (light and heavy damage, reach and time, sword wear, chest health,
walk, run, jump, stamina maximum, shield drain) and 12 for each enemy kind (health, damage, sight, patrol, chase,
strike, body, radius, wind-up, wake, recover, stand-off). UP/DOWN picks a row and holds to scroll, LEFT/RIGHT changes
the value and holds to repeat, B puts one row back, SELECT closes and writes the save. The compile-time #defines are
gone: the numbers are variables, the enemy table is a live copy of its default table, and each value snaps to its
step. Closing a page writes a 264-byte record (magic, checksum, spawn, nine posts, four props, chest, 13 player and 36
enemy numbers) to the cartridge EEPROM, and boot reads it back.

ROM `nr_stevie3d.nds` 122,756 B, md5 `fbd14dda13f1e09b59ab31c0718e504d`. Seen in DeSmuME: row 14 `HUSK HP 100` of 49
after thirteen DOWN presses, one LEFT made it 90, and the panel then read `HUSK 90/90 CHASE`, so the page changes the
number the fight uses; the three-screen cycle goes back to the panel; frame 120 of a no-key boot is still the plateau.
Shots: `shots/stevie3d_tune_page.png`, `shots/stevie3d_tune_live.png`, `shots/stevie3d_boot_tune.png`.

Not checked: the save. `cardEepromGetType()` and a fallback eight-byte write-and-read test both return -1 in DeSmuME at
save types 1, 2 and 5, with retries at frames 60, 180 and 400, so the page prints `NO SAVE CHIP (TYPE -1) - LIVE ONLY`;
no frame has shown a number surviving a restart, and py-desmume's backup export returned False so a `.dsv` could not
carry a save between runs. Also not checked: the TUNE touch tab, the stylus, and hardware. `ds/tools/dsrun.py` gained
`--save`, `--savin` and `--savout` for this work.

## 2026-12-14 - Freebuff - Six life-sim paths checked in DeSmuME, six faults fixed

Owner: "Check the date place menu, the warm line, the $50 favour, the gift, the sell key and the partner in the flat
and at ringside in DeSmuME, and fix anything that is broken."

Seen working: the warm line at FRIEND 6, the $50 favour (cash $120 to $170), the date place menu and the diner date,
the jewelry gift, the partner in the flat, the sell key (+$10 for the food basket and "You do not own that." on the
console), and "JANICE IS AT RINGSIDE" on the match screen.

Fixed: six answers ran past the talk box; the question sat on the portrait; B did not end a conversation in a room; a
person in a room could pin the player in place; the sell key changed the cash but said nothing and left the food
count running; and the ringside partner could not be seen by the match camera, so the partner is named on the match
screen instead of drawn as a figure.

ROM `icw_wrestling.nds` 2,066,820 B, md5 `7180bb42`. Not checked: the handheld, other partners, the lake and the
club dates, and the second gift of a day.

## 2026-12-14 - Freebuff - The eight new wrestlers in town, and seven life-sim improvements

Owner: "Put all eight new wrestlers in the town and in the arena opponent list, so I can meet and fight them outside
the story chapters. then I want you to do the other seven improvements".

All eight are now townsfolk: BMAC in Lakewood, COACH in the Blocks, NICK in the West End, VICTOR in Ponyville and YI at
the Holler (DAISY, CARMEN and MISTY were already there), each with lines, a question, a schedule and a warm line. The
arena opponent list is 19 entries over two pages. Show night runs 19:00-23:00 with a booked opponent and a double
purse. The sky follows the clock and townsfolk without a schedule go home 23:00-06:00. The partner stands in the flat
and at ringside. Rent now includes a $20 power bill, the food basket lasts seven days, the jewelry is a once-a-day
present, and X sells back at half price. A message strip on the phone reports the day, the rent, the food, a date and
the title; SELECT clears it. Dates start with a place (diner $10, lake free, club $20) and each place has its own
three beats. A friend at three points says a warm line; at six points a favour pays $50.

ROM `icw_wrestling.nds` 2,066,820 B, md5 `901b4a1b`. Seen in DeSmuME: both pages of the opponent list, the show-night
door text and the booked match (BMAC vs CARMEN), the noon door text, the town at 23:59 with the map dots gone, and the
"A NEW DAY." message at midnight.

Not checked: the handheld, the date place menu, the warm line, the $50 favour, the gift, the sell key, the partner in
the flat and at ringside, and a full week of rent.

## 2026-12-14 - Freebuff - Life-sim sweep: saves, the belt, the favour, the guards

Owner: "go through the game make sure that everything that needs to be fixed is fixed".

Fixed: the romance points were not in the save; the shift day was not saved, so a reload allowed a second shift; a new
game kept every friendship and the partner; the three-show belt set a private flag instead of the real World Title; a
favour paid $25 with no cost; and `cast_fin`, `cast_heel` and `cast_theme` still indexed the cast table with any id.
The save record grew, so the magic is `ICW5` and an older file starts a new town.

ROM `icw_wrestling.nds` 2,059,652 B, md5 `c7382f0b`. Seen in DeSmuME: boot, intro, main menu. Tests: fixes 25, docs 86,
rom markers 34, dsgames 454. `test_kit` needs `ds/tools/node_modules/pngjs`, which is not installed here.

Not checked: the handheld, a shift after a reload, the belt award on screen, a favour's cost. The frame 120 shot is
still the studio logo; the intro is skippable, but it does not meet the project boot rule.

## 2026-12-14 - Freebuff - The Ponyville dates are safe and can happen

Owner: "Check the date cutscene for Janice, Hemavati and Mariah. Their ids are past the cast table, so fix the
out-of-bounds read in cast_name and cast_portrait before those dates are trusted."

`cast_name()` and `cast_portrait()` now return an empty name and no picture for an id outside the cast table, so nothing
reads past `D[]`. `date_run()` takes the `NpcDef` and uses `d->name` plus a new 46x46 `town_portrait()` card for a
townsperson. `npc_portrait()` paints that card on the CPU with the creator's face painter, so no texture is uploaded.

The dates also could not be reached: `npc_extra()` refused every id of 100 or more, and `cast_fem(106)` said Hemavati
was a man. The three lovers now pass, their sex is taken as female, and the other townsfolk stay friends only. The
partner name on the bottom screen comes from `person_name()` for those three ids.

ROM `icw_wrestling.nds` 2,059,652 B, md5 `6573c28e`. Seen in DeSmuME with a `-DDATE_TEST=106` build: the scene with
HEMAVATI's name and portrait card. Not checked: the handheld, the ASK THEM OUT row, the move-in line, and reaching the
date by talking to her.

## 2026-12-14 - Freebuff - Hemavati has Austin's skin tone

Owner: "Hemavati is an indian girl and should be the same skin tone as austin".

Hemavati is a townsperson (`world.c` cast 106), so her body and painted face come from `town_look(6)` in `rooms.c`.
That used skin index 3 of the creator's tone table. The table had no tone equal to Austin's `SKIN_AUSTIN`
(`RGB15(21,12,8)`), so a ninth entry `{168,96,64}` was added to `SKIN[]` in `caw.c`. Its 5-bit value is exactly Austin's,
and it is the last entry, so the creator still offers its eight tones. `town_look(6)` now asks for tone 9.

ROM `icw_wrestling.nds` 2,059,652 B, md5 `f3db53af`. Seen in DeSmuME: Hemavati at the door of HEMAVATI'S BELTS, her
face and arms in Austin's deep brown tone. Not checked: the handheld, and a side-by-side with Austin in the same frame.

A bug noticed on the way, not fixed: the Ponyville women are cast ids 105..107, and `date_run()` passes that id to
`cast_name()` / `cast_portrait()`, which read `D[id]` with no bounds check. Dating Janice, Hemavati or Mariah therefore
reads past the cast table. It needs a guard before those dates can be trusted.

## 2026-12-14 - Freebuff - ICW: the owner's belt paintings in the game, and the last schedules

Owner: "I added artwork to the GitHub for belt designs continue building everything that I asked".

The three pictures (black and gold, white and pink, black with barbed wire and skulls) are now the three ICW belts in
the game: `tools/gen_belt_art.py` cuts each to the belt and scales it to 208x64, and HEMAVATI'S BELTS shows them on the
display case, one at a time, with the name, the champion and LEFT/RIGHT to page. Seen in DeSmuME: the World Title with
Viper as champion and the Women's Title with Michelle as champion.

The three belts are 78 KB and the load region was full, so the link failed by 76,780 B. Three full-screen UI pictures
(studio logo, create-a-wrestler background, match HUD) were stored raw at 96 KB each; they are now 256 colour paletted
at 49,664 B each and `blit_pal8()` expands them, which frees 144 KB with no visible change (checked the logo at boot,
the create-a-wrestler screen and a match HUD). The people of the farm, Ponyville and the far field have schedules now
too, and a late shift beats the night rule.

ROM `icw_wrestling.nds` 2,059,652 B, md5 `f98e9b4b`. Tests: docs 86, fixes 25, rom markers 34, dsgames 454, knowledge
41, kit 50, wrestle_ds pass. Not checked: the Extreme belt on screen, a title changing hands, the handheld.

## 2026-12-14 - Freebuff - ICW: both ends of the crossroads open, and the town becomes a life sim

Owner: "the crossroads needs an area you can drive to from both sides of the area, not just north ... more buildings
and houses businesses and apartments, each npc should have a schedule and move around the map ... get a job and
apartment ... real economy and social environment ... every character and npc can befriend and date the opposite sex,
they can move in together, go on dates, break up ... the only exception is Rebecca and Steve ... friendships and
relationships open new dialog options, dates have cutscenes ... buy things for their apartment from walton market ...
ICW will have 3 wrestling belts ... we will be rewriting everyones storylines to include the new wrestlers".

Two new districts sit either end of the Lakewood crossing: THE BLOCKS to the east and WEST END to the west, each with
houses, flats, a diner and shops, and both reached by the car and by a walking exit. Lakewood itself gains LAKEWOOD
LOFTS, the LAKEWOOD GYM and the CROSSROADS DINER. The town now has a clock (`MON 09:03` on the phone), and every person
with a schedule walks to work in the morning and home at night. A help-wanted notice hires you at four shops, the
counter pays a four-hour shift once a day, and the flats take a $300 deposit and $50 a week. Walton Market has a
furniture aisle: food, a console, jewelry, a rug, a lamp, a poster, a plant and a sofa, and each one appears in your
flat. Every named person of the opposite sex can be asked out, taken on a date (three beats with their portrait), asked
to move in, or dumped; Steve and Rebecca stay together and the option never appears for them. The three belts are real
championships in `match.c` with a title line and a champion line in the HUD. Each story path has one new closing
chapter that brings the eight new wrestlers in, one per path.

Seen in DeSmuME: THE BLOCKS street and phone map, Lakewood's map with the three new buildings, the furniture aisle
menu, and the apartment room. ROM `icw_wrestling.nds` 2,125,188 B, md5 `56339c86`; `ds/docs/ICW_FIXES.md` section 25 has
the detail and the screens are in `ds/artifacts/icw_wrestling/screens`.

Not checked: a full day of schedules at the clock rate, a purchase standing in the flat, a date, a move-in, a
break-up, a belt changing hands, the new story chapters in play, and the handheld. `ds/tests/test_skate_levels.js`
fails one check (the N64 template ROM is older than its source); it failed before this work and no N64 file was touched.

## 2026-12-14 - Freebuff - ICW: the eight new wrestlers and their portraits

Owner: "I just added face wraps for the new wrestlers ... make the new wrestlers and make their portraits like you did
the other wrestlers", with a backstory for BMAC, COACH, DAISY, NICK, CARMEN, MISTY, VICTOR and YI.

The owner's eight wraps (Bmac.jpg and the rest) arrived with the request, so those are the faces: they are copied into
`ds/icw_source/refs/photos` and `tools/gen_new_faces.py` cuts each one with the same eye rule as the first fifteen,
flattens the photo's vignette and draws the person's own hair. The portraits come from the same `portrait()` as the
first fifteen. The clothes follow each backstory.

The eight 128x128 wraps overflowed the EWRAM load region by 51,840 B, so the new faces are 64x64 painted wraps
(4,608 B) read by a new `load_face64()`; the first fifteen keep their photo wraps. Slots 1 to 8 of `cast.c` now carry
the eight, slots 9 to 12 stay open.

Seen in DeSmuME on the shipped ROM: page 2 of the picker with the eight names and portraits
(`ds/artifacts/icw_wrestling/screens/roster_new_wrestlers.png`). Seen on a MATCH_TEST build: DAISY against VICTOR in the
ring with the new faces and both portraits in the HUD (`new_wrestler_match.png`, `new_wrestler_match_action.png`).
ROM `icw_wrestling.nds` 2,083,204 B, md5 `3fcd18f8`; pack `Notareal_ROMs_all_updated_2026-12-14.zip` 7,439,055 B.
Not checked: the handheld, and the other six in a match.

## 2026-12-13 - Freebuff - ICW: a tap on a wrestler no longer flips the roster to page 2

Owner: "the touch screen still doesnt work for the wrestler menu, if you click a wrestler it goes to the 2nd screen for
wrestlers not created yet".

Cause: in `pick_cast()` the page-key test masked the held word but not the down edge, so `pg` was nonzero for any
press, including the pen (`KEY_TOUCH`). A tap flipped the page to 2 (the open slots) and then picked the tile under
the pen there. Both words are masked to L, R and SELECT now.

Seen in DeSmuME on the shipped build: one tap on AUSTIN keeps `1/2` and frames him, the next tap returns him and the
opponent picker opens, and one `R` still shows `2/2` while one `SELECT` comes back. Shots in
`ds/artifacts/icw_wrestling/screens/roster_tap_*.png` and `roster_page2_after_R.png`.

ROM `icw_wrestling.nds` 2,012,548 B, md5 `caf8b4f3`, pack made again (7,394,461 B). Not checked: the handheld, a tap
on page 2, a tap during a match.

## 2026-12-13 - Freebuff - The air spin moves to the direction buttons in Tony Soprano

Owner: "do you understand the difference between the left and right buttons on the directional pad and the l and r
buttons on the top, i gave you instructions you ignored". He had already asked for the direction buttons to turn him in
the air; Jabroni Hawk (icw house.c) did it, and this skater still spun on L and R.

`sdir` in `ds/engine/skate3d/source/skate3d.c` reads `KEY_LEFT` / `KEY_RIGHT` now. L and R keep the nollie, the revert
and the Natas spin. The coach card and the move list were changed to match. Driven in DeSmuME with `skatebot.py`: an
ollie then 16 frames of RIGHT turned yaw 0 to -147.0, LEFT 0 to +217.5, and R or L alone left yaw at 0.0. Y + RIGHT still
flipped (`flip_n` 1) and A + RIGHT still grabbed (`grab` 28) with the pad held.

ROM `glorified_crew.nds` 585,092 B, md5 `493fc478`. The pack `Notareal_ROMs_all_updated_2026-12-13.zip` was made again
(7,394,527 B). Not checked: the handheld, and Jabroni Hawk in a played air.

## 2026-12-13 - Freebuff - The shipped Tony Soprano ROM still had the pad screen

The INPUT TEST screen was taken out of `ui.c` earlier today, but this game's ROM was not built again after that. The
shipped `glorified_crew.nds` (586,116 B) still held the string `INPUT TEST` twice. Built again with
`node ds/tools/build_soprano.js`: 585,092 B, md5 `88188327`, 0 hits, sections SKCF/SKPK/SKLV/SKCH/SKLM/ASET/MUSC,
and the N64 build from the same run also has 0 hits. Seen in DeSmuME: the logo, then the "THE POOL" level card at
frame 300; the pause menu itself was not opened. The ROM pack `Notareal_ROMs_all_updated_2026-12-13.zip` was made
again with it (7,394,460 B, 38 files).

## 2026-12-13 - Freebuff - Art pass on the prerendered graphics, and a ROM pack

Owner: "all prerender graphics should be improved on all the games to the point its possible, then give me the updated rom
files".

What was actually redrawn and rebuilt here:

* **Somari Maker.** Tiles, items, decor and all six backgrounds repainted in the Sonic x Mario blend inside
  `tools/gen_maker_art.py`: checker soil under a Mario grass cap (slopes too), checker brick and blocks, ring, mushroom
  with ring spots, item monitor, star, checker decor, and Mario clouds over checker hills in every theme. Seen on the
  title and menu in DeSmuME. 526,724 B, md5 `098b9cce`.
* **ICW Indie Promotion.** New `ds/tools/gen_ring_tex.py` repaints the arena floor (polished concrete slabs with joints
  and wear, was near-black noise) and the crowd (five rows of people in team colours with signs and raised arms, was
  coloured confetti). Same `PT` format and byte size, no engine change. Seen in a `-DMATCH_TEST` match in DeSmuME.
  2,012,548 B, md5 `de3d9251`.
* **Viper Bros.** John Pork's money spread is two fans of bills in raised hands now, not a green box across his chest.

**Limit:** only the ARM (DS) toolchain is installed here. The N64, SNES, GB, GBA, NES and PSX ROMs cannot be rebuilt in
this workspace (libdragon and PVSnesLib are not installed), so their prerendered art is unchanged and they ship as the
current builds. That is the "to the point it is possible" line for this machine.

**Pack:** `downloads/Notareal_ROMs_all_updated_2026-12-13.zip` (7,391,011 B, 38 files) holds every ROM in the same
`roms/<console>` layout as before, with a fresh `README.txt` listing each file, its size and md5, and which core opens
which folder. The DS folder carries the three ROMs above plus the unchanged Cosmos Keeper, Friendship Bracelets,
Hollow Chorus, Moonlight Holler and Tony Soprano.

## 2026-12-13 - Freebuff - John Pork's money spread reads as cash, and a Somari Maker art repaint

Owner: "you cant tell what john pork is doing in his money spread animations it looks like hes holding a green box on
viper bros".

**Viper Bros money spread.** `arcade.c` drew five green slabs that each ran the full width of his body at chest height,
so they met in the middle as one green box, with his arms down and the pistol still drawn. The pose is its own branch of
`john_pork()` now: arms up and out with a fist at each end, and a fan of four wide bills in each fist (light top edge,
pale printed band, two greens, waving). The gun is not drawn in this pose. Checked in DeSmuME on a `-DJP_POSE_TEST`
build that shows his three poses side by side: `ds/artifacts/icw_wrestling/screens/john_pork_money_spread.png`.
`icw_wrestling.nds` 2,012,548 B, md5 `778f20d9af24e4a53294341b77607f88`. Not checked: the pose at a real level end
(the same call) and the handheld. Detail in section 21 of `ds/docs/ICW_FIXES.md`.

**Somari Maker art (started, not finished).** The tiles, items, decor and all six backgrounds were repainted in the
Sonic x Mario blend inside `tools/gen_maker_art.py` (the blend now lives in the generator; `tools/art_blend.py` just runs
it). Seen on the title and menu in DeSmuME. The ROM is built (526,724 B, md5 `098b9ccefab699045c144b3b39678de0`), but the
request that followed it (an art pass plus a zip of all the updated ROMs) was stopped by the owner, so the zip was not
made and the docs for that pass are not written.

## 2026-12-13 - Freebuff - The Tony Hawk spin, landing and ramp rules, in both DS skaters

Owner: "take some time to understand what i want from the physics of the game and how skateboarding games work, do the
research, and make sure jabroni hawk on icw and tony soprano are both fixed".

Research: the THPS1 N64 and THPS2 PSX decompilations, the THPS1 mechanics page, the Sk8land manual and FAQs, and the
Proving Ground measurements already in `docs/THPS_REFERENCE.md`. The rules are written up in that file's new section 10.
The facts that changed the code: a spin **never bails** (only a flip over 26.4 degrees off round, or a sideways board over
66.4 degrees off the travel line); the spin **builds** to 14 degrees a frame on a 30 Hz step; it pays **1.5x / 2x / 3x /
5x / 9x** for 180 / 360 / 540 / 720 / 900; the scoreboard names it with the trick (`360 KICKFLIP`); and a comma is a queue
with one multiplier per trick.

Files changed: `ds/icw_source/source/house.c`, `ds/engine/skate3d/source/skate3d.c`, `ds/artifacts/icw_wrestling/icw_wrestling.nds`
(2,011,524 B, md5 `5033071db9aeb5622fe89202c6587f68`), `ds/engine/skate3d/nr_skate3d.nds` (587,140 B, md5
`07b2f8da47fa1479c5dc17c18591d3ad`), `docs/THPS_REFERENCE.md`, `ds/docs/ICW_FIXES.md` (section 19),
`ds/docs/TONY_SOPRANO_SKATER_FIXES.md`, `docs/SESSION_LOG.md`, `ds/kit/nrknowledge.js`.

Done:
- **A spin no longer bails** in either skater; a short spin pays fewer half turns, and the landing heading comes from the
  travel line, so a body turn never steers the board.
- **The spin is named with the flip or grab and pays the reference multiplier** (`540 KICKFLIP`, 900 = 9x).
- **Both spin rates build** to 20 degrees a frame while held (7 off the lip, 9 on the flat, +0.5 a frame). In Tony
  Soprano the spin stays on L/R, because its D-pad picks the flip and grab direction; in Jabroni Hawk it is on the D-pad.
- **The ramp keeps the momentum** in both: no loss up the wall, pump +0.014, way down +0.006, top speed 0.44, landing pays
  air time back, halved flat bleed. Tony Soprano's lip also turns the board's speed up the wall now (`spd * 0.85`, capped
  0.19) instead of launching on the surface rise alone, which was a 13-frame air.

Commands and results: both engines build clean with BlocksDS. ICW `-DSKATE_TEST` in DeSmuME: `OLLIE + KICKFLIP + 360
KICKFLIP + SLOPPY LANDING`, clean roll-away. Tony Soprano via `ds/tools/skatebot.py`: `spin` 497 degrees in one air, the
landing scored (4,814 to 6,510), screen `848 x 2 = 1696`, no bail.

Also this turn: the owner shared Claude's handoff (`ds/docs/handoffs/HANDOFF_SOMARI_SKATE_ICW.md` is now in the repo).
Its top skating item asked to prove the phantom X as the cause of dead X/Y tricks in Tony Soprano DS. **It is not.**
The INPUT TEST screen in `ds/engine/skate3d/source/ui.c` was photographed (pause menu, L+R): nothing held reads ARM7
`0000` / libnds `5C00` / game `0000`; X held reads `0400` / `5C00` / `0400`; Y held reads `0800` / `5C00` / `0800`. The
mailbox fix is already in that engine, so the pad delivers X and Y. Shots committed in `shots/tony_input_test_*.png`.
Three Fix register entries added (`ds-skate-phantom-xy`, `ds-skate-spin-never-bails`, `ds-skate-ramp-keeps-speed`), and
plan 01 has the table. The rest of the handoff (Somari Maker, ICW faces, trick table, pose sheets, Jabroni Hawk plan
file) is listed but not started.

Second pass, same day (`main` after this commit): the owner asked for the games to keep improving and for the INPUT TEST
screen to leave the build. Done:
- **The INPUT TEST screen is deleted** from Tony Soprano DS (function, header line and the L+R pause entry). The mailbox
  fix stays; the numbers it produced are in plan 01 and `shots/tony_input_test_*.png`.
- **A spin no longer makes a landing sloppy** in either skater. The grade was the flip error plus the spin distance past a
  half turn, so a clean 540 that stopped 60 degrees out read SLOPPY LANDING. The grade is the flip error now, as the
  reference has it; the spin only nudges it.
- **The half-turn bank is the reference's `(spin + 132) / 180`** in both skaters, so 150 degrees pays 180 and 500 pays 540.
- **The coping catch in Tony Soprano is proved**, not broken: X held through a 63 frame vert air caught the coping at frame
  63 (grind 6, lip trick 20, 220 points, `shots/tony_coping.png`). The old "coping does not work" read came from a test
  window that ended before the board fell back to the coping.
- A 150 degree vert air landed as `180 SPIN + BIG AIR`, 486 points, with no SLOPPY LANDING row in DeSmuME.

Rebuilt ROMs: ICW 2,011,524 B md5 `40a3c461b2c85d76bb86d825d3299322`; Tony Soprano 585,092 B md5
`b9cc6a7547e2ecf2e0b55bb7c598e3bd`.

Not checked: a landed 720/900 by eye, the coping from a slow (low) air, the RG DS Plus, the feel in the hands.

## 2026-12-13 - Freebuff - Jabroni Hawk: a faster spin, Tony Hawk spin combos, and ramps that keep the speed

Owner: "The body spin needs to move faster so that you can do a 360 kickflip, a 360 heelflip, a 180, a 540, a 900, a
720 ... I don't want my momentum to stay the same or slow down when I go up the ramps."

Files changed: `ds/icw_source/source/house.c`; the ROM `ds/icw_source/icw.nds` and
`ds/artifacts/icw_wrestling/icw_wrestling.nds` (2,011,524 B, md5 `3252ac8b838b06d853ee6081147ba13c`);
`ds/docs/ICW_FIXES.md` section 18; `docs/SESSION_LOG.md`; `ds/kit/nrknowledge.js`; two shots.

Done:

- **The spin builds from the measured rate to a top of 20 degrees a frame** (7 off the lip, 9 on the flat, +0.5 a frame).
  A flat ollie turns about 530 degrees, a 60-frame vert air about 1,000, so 540, 720 and 900 are reachable.
- **The spin is named with the flip or grab**: `540 KICKFLIP`, `360 HEELFLIP`, `720 INDY`, 200 points a half turn. The
  move list says to press Y for the flip and keep the direction held to spin.
- **The ramp keeps the momentum**: no speed loss up a wall, pump +0.014, +0.006 coming down, top speed 0.44, a landing
  pays air time back up to 0.44, and the flat bleeds it at half the old rate. The launch lift stays at 0.19 so the air
  still comes down on the ramp.

Commands and results: `make -j8` in `ds/icw_source` links clean. In DeSmuME a `-DSKATE_TEST` build shows
`OLLIE + KICKFLIP + 540 KICKFLIP`, 760 points, from crouch, a flat kickflip and a held RIGHT. A pumped run into the far
quarter pipe went from 223 points to 1,629 in one air.

Not checked: a landed 720 or 900 (a fixed-length spin bails; the release has to be timed), the feel in the hands, the
RG DS Plus, and whether 0.44 is too fast for the small floor.

## 2026-12-13 - Freebuff - ICW: the pad turns the town view, B stops running, the roster stops flipping to its blank page, and Jabroni Hawk spins with the D-pad

Owner: "the right trigger would make you run, but now the B button also makes you run ... I want the left and right buttons
to now turn your point of view ... [the picker] tries to force you to this second menu that's still blank ... when you get
air from the vert ramp, you're not able to turn mid-air ... I want to use the directional buttons. The L and R should work
the way the Tony Hawk games work."

Files changed: `ds/icw_source/source/world.c`, `rooms.c`, `cast.c`, `house.c`; the ROM `ds/icw_source/icw.nds` and
`ds/artifacts/icw_wrestling/icw_wrestling.nds` (2,011,524 B, md5 `d5069318a3cb15f5571093157ef3740d`); `ds/docs/ICW_FIXES.md`
section 17; `docs/SESSION_LOG.md`; `ds/kit/nrknowledge.js` (three new entries); six shots in `shots/`.

Done:

- **Town view on the pad.** LEFT and RIGHT turn `camyaw` by 2.2 degrees a frame and UP/DOWN walk along the new view, so the
  player can look around the town. The view used to be fixed until the car drove or a new place loaded.
- **B is not a run key.** The town and the rooms run on R only, as the HUD already said.
- **Roster picker.** LEFT and RIGHT move the cursor round the page it is on; they no longer flip to page 2 (the open slots)
  at the last tile, which is the blank screen the owner hit. L/R/SELECT are the page keys and the footer says so.
- **Jabroni Hawk air spin on the D-pad at the measured Sk8land rate** (9 degrees a frame flat, 6 in a vert air). L and R
  keep the Tony Hawk jobs: flip and grab modifiers, nollie and revert. A vert landing now comes down the wall it left
  (`yaw = sz > 0 ? 180 : 0`) instead of `180 - yaw + 2 * spin`, which counted the spin twice.

Commands and results: `make -j8` in `ds/icw_source` (BlocksDS) links clean; `python3 ds/tools/dsrun.py` with a
`-DSKATE_TEST` build shows `OLLIE + 360 SPIN` after holding RIGHT through an ollie; a `-DWORLD_TEST=0` build shows the view
swing left and back right from one spot; the shipped build keeps the picker on `PAGE 1/2` through 14 RIGHT presses and
opens `CHOOSE YOUR OPPONENT`. A vert air still scores `BIG AIR` with RIGHT held.

Not checked: the RG DS Plus and the feel in the hands; the old B-run speed was not measured against the new one; the vert
landing heading was only seen as a clean landing.

## 2026-12-13 - Freebuff - Legend Of Stevie: a bottom-screen level page that moves the plateau

Owner: "Add a bottom-screen level page where I can move the spawn point, enemy patrol posts, the chest and props on the
map and see the change live in play."

Files inspected: `ds/engine/stevie3d/source/main.c` (layout constants, the fight state, `hud`, `step`, the touch block),
`ds/tools/dsrun.py`, `ds/tools/readpanel.py`, `docs/LEGEND_OF_STEVIE.md`, `docs/STATUS.md`.

Files changed: `ds/engine/stevie3d/source/main.c`, `ds/engine/stevie3d/nr_stevie3d.nds` (115,588 B, md5
`a3294d23edb0b6ea5541ee6be0bcce4f`), `docs/LEGEND_OF_STEVIE.md`, `docs/STATUS.md`, `docs/joy-knowledge/*.md`,
`docs/plan/tasks.json`, `docs/TASKBOARD.md`, `docs/SESSION_LOG.md`, `ds/kit/nrknowledge.js`, and three shots
(`shots/stevie3d_level_page.png`, `_chest.png`, `_chest_open.png`).

Done:

- **The layout is data now.** `POST` and `PILL` are copies of `POST_DEF` and `PILL_DEF`, `spawnX/spawnZ` replaces the
two `0, 18` literals (both the boot position and the respawn), and `layout_defaults()` puts the defaults in place at
boot. The chest is still `chest.x/z`, now reachable from the page.
- **A level page on the bottom screen.** `SELECT` swaps the panel for a 120 m map around Ash: spawn ring, nine patrol
posts in their enemy colours, chest, four props, live enemy outlines and Ash. `L/R` pick a marker, the pad moves it at
26 m/s, `A` puts Ash 2.2 m from it, `B` restores its default, `X` cycles the draw radius and `SELECT` closes. The
panel gained a `LEVEL` tab; the page has `RADIUS` and `CLOSE` touch buttons.
- **Why 120 m and not the whole world.** The first map covered 384 m; every marker sat in a 13 px blob. The map now
shows 120 m (1.4 px per metre), keeps off-map markers on the edge, and prints the exact `X/Z` and height beside it.
- **Live, not applied on close.** The page writes the same variables the 3D draw, the collision, the enemy patrol and
the respawn read, so a moved chest or post changes the world that frame. The fight keeps running while the page is
open.
- **A shared ARM7 change was tried and reverted.** Reading the pen bit from `REG_KEYXY` and scaling the raw 12-bit
position made the mailbox publish the pen, but no tap reached the page in the harness, so the shared ARM7 is
unchanged and the stylus path stays written and unverified.

Commands and results: `make -j8` in `ds/engine/stevie3d` (BlocksDS) → the ROM above. Runs with `python3 tools/dsrun.py`
and panel rows read with `ds/tools/readpanel.py` (whole-row pixel match, distance 0 = exact):

- `--keys "60-70:SELECT"` → the page at frame 120, title `LEVEL MAP - 120 M - SELECT CLOSES`, `HUSK POST 1 OF 3`,
  `X -4  Z 4`.
- `--keys "60-70:SELECT,100-160:RIGHT"` → `X 9  Z 4` (the post moved 12.5 m; the emulator runs about 30 game steps a
  second, so a 60-frame hold is about half a game second).
- A throwaway build with `sel = 10` (the only change) and `--keys "...UP...A...SELECT...A"` → chest `X 4  Z 2`, then
  `CHEST OPEN: MAX HP +25` and `ASH HP 125/125` after the page closed and the sword swung.
- No-key boot: frame 120 is the plateau, `ASH HP 100/100`, `RUNNING`; no boot film.

Not verified: the stylus on the page or the `LEVEL` tab (`--taps` did not change the page), the spawn and prop markers
individually, the frame rate on hardware, audio, and the layout after a reboot (there is no save).

Next task: WP-9.1 — save the layout (a save file for the four arrays), then move the fight numbers onto a page.

## 2026-12-13 - Freebuff - Legend Of Stevie: the fight tuned so a shield player survives

Owner: "Three enemies on the plateau kill Ash in about twenty seconds. Tune the archer and brute timings so a player
who uses the shield survives, and show the before and after numbers from the panel."

Files inspected: `ds/engine/stevie3d/source/main.c` (the `FoeKind` table, `foe_update`, `hurt_ash`, the shield facing in
`step`, `hud`), `ds/tools/dsrun.py`, `ds/tools/readpanel.py`, `docs/LEGEND_OF_STEVIE.md`, `docs/STATUS.md`.

Files changed: `ds/engine/stevie3d/source/main.c`, `ds/engine/stevie3d/nr_stevie3d.nds` (110,468 B, md5
`fc96d7e0e7a70552b11f80fcc3a3a904`), `docs/LEGEND_OF_STEVIE.md`, `docs/STATUS.md`,
`docs/joy-knowledge/{functions,problems-and-fixes}.md`, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `docs/SESSION_LOG.md`,
`ds/kit/nrknowledge.js`, `shots/stevie3d_tuning_before.png`, `shots/stevie3d_tuning_after.png`.

Done:

- **Each enemy kind now owns its recovery time.** `FoeKind` gained a `rec` field, and `FOE_RECOVER` takes `k->rec` instead
  of the hard-coded `ranged ? 1.30 : 0.6`. Husk 0.60 s, brute 1.05 s, archer 2.20 s.
- **The archer is slower and much less deadly.** 7 → 5 damage, a 0.70 → 0.95 s draw, a 1.30 → 2.20 s recovery (a shot
  about every 3.2 s), sight 15 → 13.5 m, a stand-off of 7 → 8.5 m, and its first post moved to `{-13, 32}`, 19 m from
  the spawn and outside its own sight, so it no longer opens the fight from behind Ash.
- **The brute telegraphs its blow.** 20 → 14 damage, a 0.62 → 0.85 s wind-up, a 1.05 s recovery and a 2.0 → 1.8 m/s
  chase.
- **The shield had a real facing bug, and that was the real killer.** Its facing test compared a *squared* distance with
  20, so it only turned Ash inside 4.5 m; the archer stood 7 m away, so every arrow hit his side whatever the player did.
  It now faces the nearest enemy at any distance, covers about 220° (front and both shoulders, so one raised shield can
  hold against enemies on both sides), and a block costs 60 % of the damage + 2.5 stamina instead of 90 % + 4.
- **The panel shows the stamina number** next to the bar (new, at x = 188, y = 62), so a shield that is running out can
  be seen.

Commands and results: `make -j8` in `ds/engine/stevie3d` → the ROM above. Two scripted runs in `ds/` with
`python3 tools/dsrun.py`, both holding `Y` from frame 60 to the end, no attack, standing at the spawn; every shot read
back with `ds/tools/readpanel.py` (whole-row pixel match, distance 0 = exact):

| Time with the shield up | Old ROM | New ROM |
| --- | --- | --- |
| 25 s | 72/100 | 95/100 |
| 30 s | 53/100 | 90/100 |
| 50 s | 34/100 | 80/100 (45 s) |
| 60 s | 14/100 | 65/100 (65 s) |
| 80 s | 2/100 | 65/100 |
| 100 s | `ASH IS DOWN`, then 100/100 after the respawn | 65/100 |
| 120 s | 100/100 (after the death) | 65/100 |

The old run went down between 90 s and 100 s. The new run loses some health while the three enemies settle around the
shield, then holds 65/100 from 65 s to 120 s and never goes down. Stamina stayed above 84 in every sampled new frame.
The after run also shows the stagger: `ARCHER 70/70 PATROL` at 15 s while the husk and the brute are already in the
fight, so the archer joins last.

Not verified: any of this on the RG DS Plus, the frame rate, audio, the chest repair of a broken sword, and the stylus.
The fight numbers are still constants in `source/main.c`; the editable data file and the on-screen tuning page are the
next step.

## 2026-12-13 - Freebuff - Legend Of Stevie: a third enemy (archer), Ash's shield, and a sword that wears out

Owner: "hopefully this will be a little more detailed of a plan to help you expand upon what you've already done"
(with `LEGEND_OF_STEVIE_FREEBUFF_HANDOFF.md` attached).

Files inspected: `ds/engine/stevie3d/source/main.c`, `ds/shared/mailbox.h`, `ds/arm7/source/main.c`,
`docs/LEGEND_OF_STEVIE.md`, `docs/plan/tasks.json`, `ds/tools/dsrun.py`, `ds/editor/build_editor.py`.

Files changed: `ds/engine/stevie3d/source/main.c`, `ds/engine/stevie3d/nr_stevie3d.nds`, `docs/LEGEND_OF_STEVIE.md`,
new `docs/STATUS.md`, new `docs/joy-knowledge/` (functions, build-steps, problems-and-fixes, how-to-extend), new
`ds/tools/readpanel.py`, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `docs/SESSION_LOG.md`,
`ds/kit/nrknowledge.js`, and four shots (`shots/stevie3d_archer.png`, `shots/stevie3d_shield.png`,
`shots/stevie3d_sword_broken.png`, `shots/stevie3d_three_enemies_boot.png`).

Done, against the handoff's phase 5 combat list:

- **Third enemy, the archer.** One more `FoeKind` row plus a `ranged` flag and a `keep` distance; the same
  patrol/alert/chase/wind-up/recover/stun/dead states. 70 health, sight 15 m, 0.70 s draw, 1.30 s recovery, 7 damage,
  a 7 m stand-off (it backs off when Ash closes) and an arrow at 15 m/s aimed at his chest. It falls and returns 7 s
  later. The panel gained a green `ARCHER` row and the whole bottom screen was re-spaced to fit it.
- **Ash's shield.** `Y` on the ground raises it: 6 stamina a second, 35 % walking speed, a frontal blow costs no health
  (the arms pay stamina), and Ash turns to face the nearest enemy while it is up. `Y` in the air is still the glider.
- **Sword wear.** 30 points, 1 per light swing and 3 per heavy. At 0 it breaks: `SWORD 0/30` in red, no more swings, and
  `SWORD BROKEN - GO TO THE CHEST`. A new sword comes from within 3 m of the chest, and Ash comes back with one after
  going down.
- **Real input bug found and fixed.** `X` (run), `Y` (shield, glider) and the stylus never worked in this ROM: libnds's
  key word here has only the ten low buttons, and the custom ARM7 publishes X, Y and the pen only in the shared mailbox.
  `step()` now reads `MAILBOX->keyxy` and the pen position too. This also corrects an earlier claim in
  `docs/LEGEND_OF_STEVIE.md` that glide was seen working.

Commands and results: `make -j8` in `ds/engine/stevie3d` → `nr_stevie3d.nds`, 110,468 B, md5
`09532badf7a72104e0acc03ea10fc049`. Runs in `ds/` with `python3 tools/dsrun.py` and the panel read back with the new
`ds/tools/readpanel.py` (whole-row pixel match against `data/font.bin`; distance 0 = exact): `ARCHER 70/70` and
`THE ARCHER SAW YOU` from frame 120 with `CHASE -> ATTACK -> RECOVER` and Ash 100 → 81 → 49; `SHIELD UP` at row 102
with `SHIELD BLOCKED THE BLOW` and health holding; `SWORD 30/30 → 27 → 18 → 3 → 0/30`, then the broken message, then
`30/30` after a death; `ASH IS DOWN` and `KILLS 1` in the same fight. Frame 120 of a no-key boot is the plateau.

Not verified: the chest repair of a broken sword (Ash was pushed off the chest or went down at the moment of every
break), the stylus drag (the pen bits now arrive, but no run has put a pen position on screen), any frame rate on
hardware, and audio. The fight numbers are still constants in `source/main.c`; the handoff's editable data file with an
on-screen tuning page is the next engine job. `test_kit.js` still cannot run here (missing `pngjs`).

## 2026-12-13 - Freebuff - Legend Of Stevie: a second enemy type, the armoured brute that blocks

Owner: "Add a second enemy type to the plateau so the fight has variety: a slower armoured brute with more health that
can block, sharing the husk's states, with both shown on the bottom screen."

Files inspected: `ds/engine/stevie3d/source/main.c` (the whole fight block, the panel, the collision loop and the
setup), `docs/LEGEND_OF_STEVIE.md`, `docs/plan/tasks.json` (WP-9.1), `ds/kit/nrknowledge.js`, `ds/tools/dsrun.py`.

Files changed: `ds/engine/stevie3d/source/main.c`, `ds/engine/stevie3d/nr_stevie3d.nds`, `docs/LEGEND_OF_STEVIE.md`,
`docs/plan/tasks.json`, `docs/TASKBOARD.md`, `docs/SESSION_LOG.md`, `ds/kit/nrknowledge.js`, and three new shots
(`shots/stevie3d_brute.png`, `shots/stevie3d_brute_open.png`, `shots/stevie3d_brute_down.png`).

Done: a second enemy shares the husk's state machine. One foe array, one `FoeKind` table, one update function.

- Brute numbers: 180 health, 20 damage, sight 13 m, patrol 1.0 m/s, chase 2.0 m/s, 0.62 s wind-up, 3.1 m strike,
  1.32x body, 0.80 m collision radius, wakes 9 s after death. Its first post is in view of the spawn, and its sight
  cone is wider than the husk's, so it comes for Ash instead of walking away.
- Block: inside 3.6 m and in front of Ash it raises an iron shield. The guard meter is 100. A blocked light swing does
  4 damage and takes 30 guard, a blocked heavy does 9 and takes 56. At 0 guard the guard breaks: 1.3 s stun, the panel
  says `GUARD BROKEN - STRIKE NOW` and shows `OPEN`, and full damage lands. Guard builds back at 55/s after 1.4 s, and
  a hit from behind is never blocked, so circling works.
- Panel: a white `HUSK` row and a gold `BRUTE` row with health and state (`GUARD`, `OPEN`, the usual states). The brute
  also has a steel bar and a thin teal guard bar over its head; the husk keeps its red bar. The controls hint and the
  `SELECT` hint were shortened to make the room.
- Heavy swings now hit both enemies if both are in the arc, and the aim assist picks the nearest live enemy.

Commands and results: `make -j8` in `ds/engine/stevie3d` (the BlocksDS toolchain was still in `/tmp/bd`) →
`nr_stevie3d.nds`, 107,396 B, md5 `590a4aab799e8e1d7875e784f9624b5d`. `python3 tools/dsrun.py` in `ds/` with scripted
keys → launched heavy swings and light taps, then read the panel from the frames: `BRUTE 180/180` on the first frame,
`THE BRUTE SAW YOU`, 180 → 171 on a blocked heavy with `BLOCKED - SWING AGAIN` and state `GUARD`, guard break at
162/180 with `GUARD BROKEN - STRIKE NOW` and `OPEN`, `THE BRUTE HIT YOU` for 20 (Ash 100 → 80), `BLOCKED` on a light
tap at the guard, 0/180 `DEAD` with `THE BRUTE FALLS` and `KILLS 2`, and `180/180 PATROL` at its first post 9 s later.
Frame 120 of a no-key boot is the plateau with both enemies, so there is still no boot film. The message strings were
checked by matching the panel's pixels against the ROM's font, so the quoted text is exact. `node ds/tests/test_docs.js`
and `node ds/tests/test_knowledge.js` were re-run after the doc and knowledge edits, and `ds/tools/gen_taskboard.js`
regenerated the board.

Not finished: no player block or dodge, no weapon durability, no third enemy type, and the chest still gives health
rather than an inventory item. `test_kit.js` still cannot run here (missing `pngjs`).

Verified on: DeSmuME in this workspace only (headless, scripted keys). Not verified: the stylus, any frame rate or the
fight on the RG DS Plus, and audio (the ROM has no sound).

## 2026-12-13 - Freebuff - Legend Of Stevie: one husk, one sword, one chest, so the build has a real fight

Owner: "Add one enemy with patrol, sight and attack, one sword with a light and heavy swing, and one chest, so the
first playable build has a real fight loop instead of only movement."

Files inspected: `ds/engine/stevie3d/source/main.c`, `ds/engine/stevie3d/Makefile`, `docs/LEGEND_OF_STEVIE.md`,
`docs/STEVIE_ASSET_SPEC.md`, `docs/COORDINATION.md`, `docs/plan/tasks.json`, `ds/tools/dsrun.py`,
`docs/EMULATORS.md` (toolchain steps; `/tmp` was reset, so BlocksDS was reinstalled through the Wonderful Toolchain
bootstrap and the `blocksds` pacman repo).

Files changed: `ds/engine/stevie3d/source/main.c`, `ds/engine/stevie3d/nr_stevie3d.nds`, `docs/LEGEND_OF_STEVIE.md`,
`docs/plan/tasks.json`, `docs/TASKBOARD.md`, `docs/SESSION_LOG.md`, `ds/kit/nrknowledge.js`, and three new shots
(`shots/stevie3d_fight.png`, `shots/stevie3d_heavy.png`, `shots/stevie3d_chest.png`).

Done: the fight loop in the same ROM.

- Husk: 3-post patrol at 1.5 m/s, sight 16 m (or 4 m all round), `THE HUSK SAW YOU`, chase 3.6 m/s, 0.45 s wind-up,
  12 damage inside 2.9 m, recover 0.6 s. Sword hits stun it; death sinks it, counts a kill, and a new husk wakes at the
  first post 6 s later. Health bar over its head, turned to the camera.
- Sword: `A` tap = light (0.34 s, 16, 2.6 m, 4 stamina); `A` held 0.3 s and released = heavy (0.62 s, 36, 3.3 m,
  20 stamina, 72 degree arc). The swing turns Ash toward the nearest target inside 4 m. Climb became automatic
  (steep ground, slow, drains stamina) so `A` could be the sword.
- Chest: any swing inside 2.6 m opens the lid and gives +25 maximum health plus a full heal, once.
- Ash: 100 health (125 after the chest), knocked back 0.45 m per husk blow, down for 2 s at 0 and back at the spawn
  with full health. The panel now shows his health bar, the husk's health and state, kills and the chest state.
- Fixed a real bug the new objects exposed: terrain, trees and pillars were drawn relative to Ash while the camera was
  at his absolute position, so the world slid past at twice the walking speed. Everything is relative to Ash now,
  camera included.

Commands and results: `make -j8` in `ds/engine/stevie3d` with the reinstalled BlocksDS → `nr_stevie3d.nds`, 105,348 B,
md5 `ec7eb176ca55b58d22b0316cddc5d2d6`. `python3 tools/dsrun.py engine/stevie3d/nr_stevie3d.nds ...` in `ds/` with the
scripted pad → the panel showed husk 100 → 84 (`HIT`), 84 → 48 (`HEAVY HIT`), 0/100 `DEAD` with `KILLS 1` and `THE HUSK
FALLS`, a husk back at 100/100 about six seconds later, `CHEST OPEN: MAX HP +25` with 125/125 and the lid open, and Ash
at 16/100 then back at the spawn with full health. Frame 120 is the game, no boot film. `node ds/tests/test_docs.js` and
`node ds/tests/test_knowledge.js` re-run after the doc and knowledge edits.

Not finished: the fight has one enemy type, no durability, block, dodge or inventory item. `test_kit.js` still cannot
run here (missing `pngjs`).

Verified on: DeSmuME in this workspace only (headless, scripted keys).

Limits, risks, assumptions: the emulator runs this ROM at about 30 frames a second, so a scripted hold of 27 frames was
under 0.3 s of game time and came out as a light swing; a 60-frame hold gave the heavy hit. Frame rate, the stylus and
the RG DS Plus are still unmeasured. The DS does not have a real camera inside the husk's attack: it tests distance and
the swing's own arc only.

Next task: WP-9.1 — weapon durability, block and dodge, a second enemy type, and an item the chest puts in an inventory;
then Ash from a `.nr3d` file and sectors streamed from NitroFS.

## 2026-12-13 - Freebuff - Legend Of Stevie: three 3D experiments before the engine is locked

Owner: the full *Legend Of Stevie* specification (Nintendo DS 3D open-world, Ash, Stevie, maximum ambition), which
asks for proof first: A large textured terrain with distant mountains, B an animated character with camera and
collision, C several loaded sectors with stable performance. Also asks for the technical asset specification.

Built `ds/engine/stevie3d/` from scratch on **BlocksDS + libnds 3D** and put all three experiments in one ROM:

- 384 x 384 m heightfield, 2 m cells, 193 x 193 heights built at boot from a sine table (a `sinf()` version needed
  2-4 s to boot and broke the two-second rule). Textured with a 64 x 64 grass tile (8 KB VRAM) and hazed into the sky.
  Distant range = a two-ridge camera-centred backdrop at 380 m and 480 m, not walkable geometry.
- Ash as 13 boxes: walk 5 m/s, run 9 (X), jump (B), climb steep ground (A, stamina), glide (Y, stamina), third-person
  camera with ground clamp, heightfield and pillar collision.
- 16 x 16 sectors of 24 m, 2 m cells inside the first ring and 4 m outside, radius 1-4 on SELECT. The panel shows
  polygons, vertices, sectors and the load against the DS limit of 614,400 vertices/s.

Measured in DeSmuME: radius 2 = 25 sectors / 2,154 polygons / 7,860 vertices (76 % of the 60 fps vertex budget,
38 % at 30 fps); radius 3 = 49 sectors / 3,540 polygons / 13,856 vertices (135 % at 60 fps, 67 % at 30 fps).
ROM `nr_stevie3d.nds` **98,180 B** md5 `5f36df0cfcd640ff24889732ca2e2d80`, boots straight into the plateau (frame 60
is the game, no boot film). Screenshots `shots/stevie3d_spawn.png`, `shots/stevie3d_walk.png`, `shots/stevie3d_radius.png`.

Wrote `docs/LEGEND_OF_STEVIE.md` (engine decision, experiment results, six rules learned the hard way, next steps)
and `docs/STEVIE_ASSET_SPEC.md` (triangle, texture, rig, pose, memory and naming budgets for Ash, Stevie, NPCs,
enemies, terrain, trees, mountains, shrines, towers and dungeons).

**Not checked:** the stylus in this ROM - the harness pen stayed `0,0` and the touch bit never set, so the camera-drag
path is written but untested and the benchmark panel is driven by `SELECT`; any frame rate on real hardware; audio,
enemies, quests and saves, none of which exist yet.

Next: load Ash from a `.nr3d` file, stream sectors from NitroFS, then one enemy, one sword and one chest.

## 2026-12-13 - Freebuff - Every ICW story on one page: matches and all dialogue

Owner: "can you make me a document file with all of the icw storyline like for each person's storyline who are their
matches and what is the dialogue in between each match".

Added `ds/docs/ICW_STORYLINE.md` and `downloads/ICW_STORYLINE.docx`: 10 stories (Steve, Rebecca, Austin, Joe, Squid,
Michelle, Dr. Vane, Monte, and the male and the female rookie), 72 chapters and 74 matches. Each chapter lists its title,
the line under the title, every spoken line in play order, every choice with both answers and the face or heel points it
gives, the goal line, the match and its opponent, the win and loss scenes with the purse, and the end card. Face and heel
routes are both listed where a chapter splits.

The text is not typed by hand: `ds/icw_source/tools/dump_story.py` reads `story.c` (chapter 1-2 C macros) and
`story_gen.h` (chapters 3-8), follows the label and goto branches, and writes the Markdown, plus the `.docx` with
`--docx`. Checked: all 682 spoken and narration lines in the scripts appear in the document, chapter count 72 and match
count 74 match the scripts, and the five parts of the `.docx` parse as XML. Not checked: opening the `.docx` in Word or
on the handheld. Run it again after a story edit: `cd ds/icw_source && python3 tools/dump_story.py --docx
../../downloads/ICW_STORYLINE.docx`.


## 2026-12-13 - Freebuff - Somari answers every tap, and the ICW page 2 answers the D-pad

Owner: "the l button didnt seem to work by the way, also you messed up the touch screen on somari as well".

**Somari Maker: the touch stopped after the first tap.** The tap detector read the pen bit from the ARM9's own key word,
and that word reports `X`, `Y` and `TOUCH` as held on every frame (`0x5C00` with no key down), so the detector saw one
endless press: the title took the first tap and nothing after it answered. `snd_input()` now keeps the ARM7 key word in
`snd_keys` and the loop takes the pen bit, and `X` / `Y`, from it; the ten plain buttons stay with libnds. Seen in
DeSmuME: a tap at frame 160 opens the menu and a tap at frame 230 opens `BUILD LEVELS`; before the fix the second tap did
nothing. A tap at `y = 29` opens `BUILD LEVELS` and one at `y = 108` opens `100 LIVES CHALLENGE`, so the pen position
matches the picture. Detail in section 15 of `ds/docs/SOMARI_MAKER.md`.

**ICW: the D-pad turns the roster page.** `L` does switch pages here (an `L` press on page 1 showed `PAGE 2/2`), so the
code path was right and the handheld did not answer the shoulder button. `RIGHT` on the last tile now opens the next
page and `LEFT` on the first tile opens the previous page, `SELECT` also turns the page, and the page keys now answer the
held word as well as the down edge, so a quick tap cannot be lost. The hidden L+R "leave the cabinet" combo in
`interior.c` is gone too, since the owner asked for that test to be out. Seen in DeSmuME: `PAGE 1/2` with STEVE, one
`LEFT` gives `PAGE 2/2` with `SLOT 12` highlighted; on the newer build one `SELECT` gives `PAGE 2/2` and `L` gives
`PAGE 1/2`. Detail in section 10 of `ds/docs/ICW_FIXES.md`.

Not checked: the shoulder button or the stylus on the RG DS Plus.

ROMs: `somari_maker.nds` 526,724 B md5 `e1c94d06` (was `ae72d3d2`); `icw.nds` 2,011,524 B md5 `05acfd94` (was
`3799c5fd`). Copied to the artifacts, `downloads/ROMs_2026-12-12/roms/NDS/` and `downloads/Notareal_DS_2026-12-12.zip`.


## 2026-12-12 - Freebuff - The L+R pad test is off the ICW menu, and twelve wrestler slots are ready

Owner: "I plan on making 12 more wrestlers, so we will need a 2nd screen of wrestlers to choose from I will send you the list
of wrestlers next but prepare the screen and the space in the code for 12 new wrestlers but you left some kind of l r test
on the start menu for some reason remove that".

Removed: the `L+R: INPUT TEST` strip on the start menu, the L+R shortcut and the whole `input_test()` screen in `ui.c`.

Added: `C_SLOT1 .. C_SLOT12` before `C_COUNT`, twelve placeholder `Def`s in `cast.c` (name, look, gold-plus portrait, fin),
a two-page roster picker in `cast.c` (twelve per page, L/R to switch, `PAGE 1/2` in the corner) and `ROSTER[24]` in
`main.c`, which puts the twelve slots on page 2 of `CHOOSE YOUR WRESTLER`, `CHOOSE YOUR OPPONENT` and `EXPLORE AS...`.

Seen in DeSmuME: the menu with no L+R strip or text; `PAGE 1/2` then `PAGE 2/2` with twelve gold-plus `SLOT` tiles; picking
SLOT 01 loads Lakewood with the slot. Detail in section 10 of `ds/docs/ICW_FIXES.md`.

Not checked: a match as or against a slot; L/R on the handheld; tapping on page 2.

Shipping ICW rebuilt: 2,011,524 B, md5 `3799c5fd` (was 2,010,500 B, `c6d49bb5`). Copied to the artifact,
`downloads/ROMs_2026-12-12/roms/NDS/ICW Indie Promotion.nds` and `downloads/Notareal_DS_2026-12-12.zip`.


## 2026-12-12 - Freebuff - Ponyville, four-way roads, choices, friendships and the romance (ICW)

Owner: "every drivable direction should lead to different areas with buildings npcs and new content, npc dialog gives you
multiple choice responses so you can develop friendships with different people, if you play as squid or austin you can
even have romantic relationships with 1 of 3 female npcs in the new areas, Janice, the rich superfan of ICW, Hemavati the
woman that designs the wrestling championship belts, or Mariah, the woman that dances at the strip club in the next town
over".

Built: a road now has a place at every end (`Road.to[4]`), so north and south of the same road are different towns; a new
district, PONYVILLE, the next town over (main street, five buildings, three new interiors, three new storefront signs), with
JANICE, HEMAVATI and MARIAH; a question, three answers and a friendship step for ten more people; and a romance that only
SQUID or AUSTIN can start, at friendship 2 or more, with one partner at a time. Friendships and the romance go into the
save; the save magic is ICW4, so an old save file is refused.

Seen in DeSmuME on test builds: Ponyville renders and its map is drawn; the Palomino sign, door prompt and interior work;
Janice's question and answers work, `FRIEND 2` after one answer, a fourth row ASK HER OUT at friendship 4, her answer, the
money went $120 -> $180 and JANICE shows in the phone title bar; driving Lakewood -> Route 9 -> Ponyville works; the
shipping ROM boots to the logo at frame 120, then the title ring. Detail and the connection table: section 9 of
`ds/docs/ICW_FIXES.md`.

Not checked: the handheld; the Holler, Plaza and farm roads; the Hemavati and Mariah conversations; the romance as AUSTIN;
that an old save is refused.

Shipping ICW rebuilt: 2,010,500 B, md5 `c6d49bb5` (was 1,984,900 B, `b7748d80`). Copied to the artifact,
`downloads/ROMs_2026-12-12/roms/NDS/ICW Indie Promotion.nds` and `downloads/Notareal_DS_2026-12-12.zip`.


## 2026-12-12 - Freebuff - The ICW town pad goes with the wrestler, not the map

Owner: "can you make the direction stay with your character instead of the map so the directional buttons are the
direction you go".

The previous fix held the walking camera still, but the pad still moved him along the world axes (UP = north on the map).
The camera does not always look north: it kept the heading the player walked in when he changed district, and the car's
heading when he stepped out, so the same press could go a different way on screen. That is the inversion he felt.

Now in `icw_source/source/world.c` the pad is turned by the camera heading `camyaw`: UP is the way the camera looks
(away from you, up the screen), DOWN is back toward you, RIGHT and LEFT are your right and left. The wrestler still turns
to face the way he walks. With the camera at 180, the usual heading, the result is the same as before; on any other
heading it is now correct. The camera still keeps its heading while walking (no swing), and the car keeps its chase camera.

Seen in DeSmuME on a throwaway build whose camera looked east (`camyaw = 90`, intro skipped): holding UP for 100 frames
moved him east on the minimap and away from the camera in the 3D view. Shots: `ds/artifacts/icw_wrestling/screens/
cam_east_before.png` (frame 120) and `cam_east_after.png` (frame 260). The shipping ROM (camera at 180) boots to the
NOTAREAL logo at frame 120 and the ICW THROWDOWN menu right after. Not verified: the handheld, a walk on every heading,
DOWN and the diagonals, and the test build was thrown away after the run.

Shipping ICW rebuilt: 1,984,900 B, md5 `b7748d80` (was `3bb5fa74`). Same size, new contents. Copied to the artifact,
`downloads/ROMs_2026-12-12/roms/NDS/ICW Indie Promotion.nds` and `downloads/Notareal_DS_2026-12-12.zip`.


## 2026-12-12 - Freebuff - The town pad in ICW matches the screen

Owner: "the icw game doesn't allow me to hit the right button so I can't go to quick Mart Joe's house or Walton market or go
to the Green Dot", then: "I see what it is the controls are inverted so it's just an awkward controller layout I can go that
direction by hitting the opposite direction buttons".

Cause: the walking camera in `icw_source/source/world.c` lerped its heading toward `pyaw` every frame. Every press turned
his whole body, the camera swung round behind him, and the world rotated until he was going up the screen again, so the
button that matched the screen was never the button pressed. The shops, rooms and interiors use fixed cameras and were fine;
so were the car (chase camera) and the arena.

Now the walking camera keeps the heading it entered the town with (`camyaw` only moves in the car), so UP is up the screen,
RIGHT is right, LEFT is left, and DOWN is toward the camera. On a district change it resets to 180.

Seen in DeSmuME (`-DWORLD_TEST=0` build, four runs, keys held 160 frames): holding RIGHT moved him right, the ICW Arena sign
slid left on screen; holding LEFT moved him left; holding UP walked him onto the arena door and opened its prompt. The camera
no longer rotates in any of the three. Shots: `ds/artifacts/icw_wrestling/screens/walk_before.png`, `walk_right.png`,
`walk_left.png`.

Shipping ICW rebuilt: 1,984,900 B, md5 `3bb5fa74` (was `7694c9a1`). Copied to the artifact, `downloads/ROMs_2026-12-12/roms/NDS`
and `downloads/Notareal_DS_2026-12-12.zip`. Not verified: on the handheld, and the drive from the town to the far places was
not walked to the door (the direction check was made outside the arena).


## 2026-12-12 - Freebuff - The ring at the start of a Tony run is gone

Owner: "when you play Tony Soprano and you click start game it still has an annoying ringing sound that it plays that makes
me not want to ever start".

The ring was a 1320 Hz square tone at volume 50. `input_scan()` in `engine/skate3d/source/ui.c` played SFX_OK on every A or
START press, so the press that starts a run beeped, and so did every jump. A level also played two blips (660 and 990 Hz) on
the storyboard card before the song started.

Found with a temporary `-DSND_LOG` build that copied every sound command into main RAM; a host script read the log and showed
the 1320 Hz / volume 50 commands on each A press and nothing else yet running at the end of the run.

Now: the automatic A/START beep is removed (`ui.c`), SFX_OK and SFX_UI are quiet low ticks (660 Hz vol 20, 520 Hz vol 14), and
the two-note level-card blip is removed, so a run starts with the level's own song. Re-logged: no 1320 Hz / volume 50 command
on any A press. Menu navigation blips stay.

Tony DS rebuilt: 586,116 B, md5 `5556c598` (was `dec01367`). Copied to the artifact, `downloads/ROMs_2026-12-12/roms/NDS` and
`downloads/Notareal_DS_2026-12-12.zip`. Not verified: heard by ear, and on the handheld. The music, the trick blips and the
other three games were not changed.


## 2026-12-12 - Freebuff - The map letters read as letters, not coins

Owner: "the gold squares you can't tell what the letters are it just looks like a gold coin in the game can you fix that".
The overhead map in `engine/skate3d/source/skate3d.c` drew each uncollected S-K-A-T-E-R-S letter as a 3x3 gold dot, which
is the same shape as the gabagool markers and the player heading dot.

Each letter is now a 12x14 gold badge with a dark rim and its own glyph drawn in dark text, and the heading dot is white,
so gold on the map means a letter. Seen in DeSmuME on an `-DSK_QUICK` build: seven badges reading S, S, E, K, T, A, R over
the park map, and a white cross for the player. Shot: `ds/artifacts/tony_soprano_pro_skater/screens/map_letters_readable.png`.

Tony DS rebuilt: 586,116 B, md5 `dec01367` (was `2cf18b6f`). Copied to the artifact, to
`downloads/ROMs_2026-12-12/roms/NDS` and into `downloads/Notareal_DS_2026-12-12.zip`. Not verified: the handheld, and the
badges over every other level (only the first park was looked at).


## 2026-12-12 - Freebuff - Somari Maker gets the ON/OFF switch, and three fresh DS ROMs

Owner: "after you've executed all of the things you planned to do on all three games we go ahead and give me the fresh ROM
files", and chose "Build the two features first".

**Somari Maker: ON/OFF switch and blocks.** Three new parts at the end of the tile list (old saves stay valid):
`T_SWITCH`, `T_BLOCK_ON` (solid only while the switch is on) and `T_BLOCK_OFF` (solid only while it is off). All three sit
in the GADGETS tab, which had room for exactly three more. Bump the switch from below; the strip reads `SWITCH ON` or
`SWITCH OFF`, and the blocks swap solidity. A block that turns solid around the hero lifts him out. `solid_g()` in
`mk_game.h` answers "solid this frame" for movement, conveyors and the scroll crush; `p_bump()` flips `sw_on`.

Seen in DeSmuME on `-DSWITCH_TEST` builds: switch OFF with the OFF block solid and the ON block a green frame, then
`SWITCH ON` with the two swapped, then `SWITCH OFF` again. Screens `ds/artifacts/somari_maker/screens/somari_switch_*.png`.
The shipping build shows the title at frame 120. Not verified: the handheld, the stylus placing the new items, the sound.

**ICW hit freeze and camera shake** was already in `match.c` (`thud()`, `hit_stop`, `cam_jolt`, one sound per weight), so
that part needed no new code. It is in the ROM rebuilt today.

**Fresh ROMs:** `Somari Maker.nds` 526,724 B md5 `ae72d3d2`; `ICW Indie Promotion.nds` 1,984,900 B md5 `7694c9a1`;
`Tony Soprano Pro Skater - Glorified Crew.nds` 586,116 B md5 `2cf18b6f`. They are in `downloads/ROMs_2026-12-12/roms/NDS`
and in `downloads/Notareal_DS_2026-12-12.zip`. Seen at frame 120: the Somari title, the ICW four-button menu, the
NOTAREAL logo on Tony (its intro and title follow). Not verified: the handheld, and the sound.


## 2026-12-12 - Freebuff - Jabroni Hawk rides on the NOTAREAL POCKET handheld

The owner: "don't put jabroni hawk on the main menu but it should be on the not a real pocket handheld list". The fifth
main-menu bar removed on 11 December (commit `d3f1705`) stays out, and the skater is now one of the handheld's games.

`ds/icw_source/source/world.c`:

- The START-menu list `G[9]` ends with `JABRONI HAWK`. To fit nine rows the rows are 16 px instead of 17, so the
  footer line still clears the last row.
- Picking it stops the town music, calls `jabroni_hawk(sub, player)` (the skater, plus the level menu with THE
  WAREHOUSE once Joe's story is done), then restores the town sky and music. `pause_menu` takes `player` for this.
- The line shown before you own the handheld was longer than the screen and lost letters on both sides; it now reads
  `HANDHELD - $60 AT WALTON OR SHAWN'S`.

`ds/icw_source/source/main.c` gains a guarded `HH_TEST` block that sets `has_handheld = 1` at boot, so a test build can
open the list without buying the handheld.

Checks: `make` with BlocksDS gives `icw.nds` 1,984,900 B, md5 `7694c9a1`. In DeSmuME on the shipped ROM, frame 120 is
the four-button main menu (footer `SEASON 1 - WEEK 1 - THROWDOWN`, no JABRONI HAWK bar), and the town START menu shows
the short $60 line. On the `HH_TEST` build: `PLAY THE HANDHELD`, the nine-game NOTAREAL POCKET list with JABRONI HAWK
gold at the bottom, and `JABRONI HAWK GO SKATER PRO` running after A. Screens: `ds/artifacts/icw_wrestling/screens/40` to
`43`. Not verified: the RG DS Plus, the sound, and the $60 purchase on a normal save (the list needs the handheld).


## 2026-12-12 - Freebuff - All 107 tricks are playable in both DS skaters

The owner: "why would i want that visible in the game if you cant do the trick?" and chose "Make the game play all 107
rows". The book page was over-promising: only the 16 flips and 15 grinds were read from `ds/shared/skate_tricks.h`, 27
rows (24 MISC, 3 TOUCH) had no code at all, and the book listed 29 grabs while the engine played 13 with other points.

`ds/tools/gen_trick_table.js` now gives every row a `how` line, the pad input that starts it, and the header carries it
(`const char *name, *how`). The family rules are written in the generated header as the contract for both engines:

- GRAB 29: A held + 9 pad states x (no L/R, L, R), A twice, A twice + DOWN. 29 pose rows; the 16 new looks reuse the
  nearest old pose with their own numbers.
- GRIND 15: the rail direction picks 8 of them (50-50, 5-0, nosegrind, tailslide, smith, feeble, crooked, overcrook),
  X twice steps through all 15, so lipslide, hurricane, salad, suski, noseblunt and blunt are reachable.
- LIP 8: lip gtype 10..17, direction picks 7, X twice cycles all 8.
- MANUAL 2 and FLATLAND 10: the manual pair, then ten key combos inside a manual (POGO, HANDSTAND, CASPER and the rest).
- MISC 24: one trigger each from the `how` text: boneless, no comply, acid drop, spine transfer, natas spin, revert, nose
  pivot, pivot, wallplant, wallride, backflip, front flip and both doubles, roll, double roll, aggro kick, footplant, bank
  drop, freak out, hold, endless, ped props, ped knockdown. The body flips turn the skater over ~24 frames.
- TOUCH 3: a tap on the lower screen by height (low, middle, high) with a 30-frame cooldown.
- FLIP 16 was already reachable and is unchanged.

Both move-book pages keep all 107 rows, add an UP/DOWN cursor, and print the selected row's input and points, so the
page teaches the trick instead of only naming it. The Tony page shows 12 tricks a page (6 rows x 2 columns, 15 px a row);
the ICW page 10 a page and its MOVE LIST pages were rewritten for the new keys, with the long input text clipped so it
no longer runs into the move column.

Checks: `make` in `ds/engine/skate3d` then `tools/build_soprano.js` gives `glorified_crew.nds` 585,092 B md5 `9cb49025`,
verify ok. `make` in `ds/icw_source` gives `icw.nds` 1,963,396 B md5 `d4b04a9c`. `ds/tests/test_trick_book.js` is new:
46 checks pass (107 rows, an input line on every row, dense families for `trick_nth`, both engines read all eight types
and print `how`). Headless DeSmuME, seen on screen: Tony book 1/9 (INDY, "IN THE AIR: HOLD A"), 6/9 (HARDFLIP, Y
DOWN+LEFT), 8/9 (MANUAL, "GROUND: UP, DOWN"), and a run where the combo line read "OLLIE + BACKFLIP", score 310 x 2,
with the skater upside down. ICW test build (`-DSKATE_TEST`, SELECT): book 1/11 (INDY 100), 6/11 (SMITH 170), 7/11
(BONELESS, MISC 220, "GROUND: UP, UP, RELEASE B"), 9/11 (FREAK OUT, 60). A Tony tap on the lower screen scored
"BOTTOM TOUCH SPECIAL" 250.
The owner then asked to see the buttons for every move, with skater movement and board movement. Each row in
`ds/shared/skate_tricks.h` now carries a short `key` as well as the `how` sentence (`A+UP`, `Xx2`, `LIP:X+UP`, `B@WALL`,
`TOUCH HI`). Both books print that key beside every row, so a whole page is a button map, and the detail line prints the
type and the full input of the selected row. The first page of the MOVE LIST in both games is now SKATER AND BOARD
CONTROLS: UP push, LEFT/RIGHT steer, DOWN brake, B hold-crouch and release-ollie, L/R spin, R revert, then Y flips,
A grabs (hold A), X grinds and lips, UP/DOWN manuals, the three touch specials, and TRICKS (or SELECT) for the list of
all 107. The Tony page is drawn as one column of 12 lines, because two 126 px columns read as one mixed list.
Seen on screen: the Tony controls page and the first book page with "100 A", "110 A+L", "120 A+UP" beside the grabs;
the ICW controls page (UP, LEFT/RIGHT, DOWN, B, Y+DIR, A+DIR, X+DIR, UP,DOWN, L/R, R, TOUCH BY HEIGHT, SELECT) and its
book page with "A", "A+L", "A+R", "A+UP" beside each grab. Tony ROM md5 `2cf18b6f` (585,092 B), ICW ROM md5
`16cb6a2e`. `ds/tests/test_trick_book.js` is 48 checks: every row also needs a key of 1 to 10 letters.

Not tested: the Tony pages 2-5, 7 and 9 and the ICW pages 2-5, 8, 10 and 11 were not looked at; the 16 new grab poses
were not watched; only BACKFLIP and the touch special were seen firing, so the other 105 inputs are wired and build but
were not hand-played; PED PROPS and PED KNOCKDOWN need a level with walkers; the ICW skater is still reached with the
`-DSKATE_TEST` build, not from the shipping menu; `node ds/tests/test_kit.js` cannot run here (no `pngjs` installed).


## 2026-12-12 - Freebuff - One move book the DS wrestling match reads

The owner: "Do the wrestling move table now, the same way as the skate trick table: one header generated from the kit's
move list that the DS match reads, with the type, input, timing, damage and pose in the table."

`ds/tools/gen_wrestle_table.js` reads `W.MOVES` out of `ds/kit/nrwrestling.js` and writes `ds/shared/wrestle_moves.h`:
31 rows (strike 5, run 3, grapple 11, back 3, ground 4, aerial 2, finisher 3), each with the name, the type, the pad that
starts it (input), the pose id, the kit's frame count, the contact frame (`frames * hitAt`, rounded), damage, momentum and
range. The header also gives `wm_by_input`, `wm_nth` and `wm_count`.

`ds/icw_source/source/match.c` reads it:

- The four strike blows, the big boot, the three running moves (clothesline, dropkick, spear) and the three ground moves
  (stomp, elbow drop, leg drop) take their length, contact frame and damage from the book. Their pose keys are now a share
  of that length, so a new frame count in the kit needs no C edit.
- B + a direction picks a grapple row (0 slam, 1 DDT, 2 neckbreaker, 3 suplex, 4 chokeslam): the banner shows the row's
  name and the hit takes the row's damage. A DDT at half momentum still becomes the chokeslam, as before.
- `MV_NAME[5]`, `CH_DUR`, `CH_HIT` and `CH_DMG` are gone. The four signature finishers (`FIN_NAME` in cast.c) and the
  three submission holds (`SUB_NAME`) are not in the kit list, so they stay in C.

Checks: clean `make` gives `icw.nds` 1,955,204 B md5 `fce20060` (the shipped build was 1,953,156 B). Headless DeSmuME
(`tools/dsrun.py`): the ROM boots to the intro card and the menu, tap MATCH, SINGLES, Steve vs Viper, and over a 2700-frame
match the banner read "CHOKESLAM", a name it can only get from the header. A `-DMOVE_TEST` build ran its scripted sequence
for 2200 frames with no fault; the banner showed "FIGHT!", "REF DISTRACTED!", "DDT", "CHOKESLAM".
`ds/tests/test_wrestle_table.js` is a new guard: the header matches the kit row for row (name, damage, frames, contact
frame, momentum) and holds every pad the match reads.
Not tested: the handheld; a hand-played strike chain at the new speed (the chain now runs at the kit's 12/16/18/22 frames
instead of 22/24/28/40); the retimed ground and running animations were not watched frame by frame. The 12 December ROM
folder and the zips still hold the old ICW build.

## 2026-12-12 - Freebuff - One trick table both DS skaters read

The owner: "Build the one data-driven trick table both skaters read: 107 tricks in the 8 types, each with input, place,
rotation, points and pose, so Y flips and X grinds have the full Tony Hawk set."

`ds/tools/gen_trick_table.js` reads `Sk.TRICKS` out of `ds/kit/nrarcade.js` and writes `ds/shared/skate_tricks.h`:
107 rows (grab 29, flip 16, grind 15, manual 2, misc 24, lip 8, flatland 10, touch 3), each with name, type, input code,
place, board axis and degrees, points and pose id. The header also gives `trick_by_input`, `trick_nth` and
`trick_count_of`. Both engines include it (`skate3d.c` and `house.c`), so the two skaters cannot drift apart.

- Y flips: the hard-coded 8-way name/points/rotation chain in both engines is gone. `flip_code()` turns the pad and L/R
  into one of 18 input codes, `flip_trick()` looks it up, and the board rotation comes from the row's axis and degrees
  (long = roll, flat = yaw, both = roll + half yaw, wrap = pitch). The row's pose id drives the leg animation.
- X grinds: `gname()`/`gpts()` read the table's 15 grinds for `gtype` 0..14; the three lip types (15..17) keep their
  own names.
- Move list: a new last page, `MOVE BOOK: 107 TRICKS, 8 TYPES`, in both games, drawn from the table (16 rows a page in
  Tony, 12 in ICW), with the type and points on each row.

Measured in headless DeSmuME on the debug build (`-DSK_QUICK -DSK_DBG`, `combo_str` and `combo_pts`):

| Input | Combo name | Points |
|---|---|---|
| Y | KICKFLIP | 150 |
| Y + DOWN | HEELFLIP | 150 |
| Y + LEFT | POP SHOVE-IT | 120 |
| Y + UP | IMPOSSIBLE | 260 |
| Y + UP + LEFT | VARIAL KICKFLIP | 220 |
| Y + L + UP | 360 FLIP | 300 |
| Y + R + UP | NIGHTMARE FLIP | - |

Both ROMs build clean and boot to the title and into a run in the emulator. The MOVE BOOK page was not viewed on screen.

Shipped: Tony 577,924 B md5 `f0daa362`; ICW 1,953,156 B md5 `1d2dfaee`.

## 2026-12-12 - Freebuff - INPUT TEST screen in both DS skaters

The owner: "Add an INPUT TEST screen to Tony Soprano and Jabroni Hawk that shows raw REG_KEYXY, keysHeld() and the
game's own held word, plus a light for every button, so I can check the pad on the handheld in ten seconds."

`input_test(u16 *fb)` in both `ui.c` files (identical code). It draws into `ui_back` and flips, the same path the menus
use; drawing straight into the screen pointer showed only the bottom rows in the harness, so the proven path is used.

- Four words: `ARM7 WORD` (the mailbox `keyxy`), `LIBNDS HELD` (`keysHeld()`), `GAME HELD` (`keys_held()`), `GAME DOWN`
  (`keys_down()`).
- 13 lights: A B X Y L R START SELECT UP DOWN LEFT RIGHT TOUCH, green when held.
- Opens with L+R: in Tony's pause menu (START, then L+R) and on the ICW main menu. B leaves; L+R leaves after one release,
  so the press that opens it does not close it.

Measured in headless DeSmuME on the shipped files (bottom-screen framebuffer read at `0x06200000`):

| Held | ARM7 WORD | LIBNDS HELD | GAME HELD | Light |
|---|---|---|---|---|
| nothing | 0000 | 5C00 | 0000 | none |
| X | 0400 | 5C00 | 0400 | X |
| Y | 0800 | 5C00 | 0800 | Y |
| L+R | 0000 | 5F00 | 0300 | L, R |

So the ARM7 word carries libnds bit positions for X and Y, the game word follows it, and libnds's own word is the phantom
`5C00` the handoff describes (X, Y, TOUCH, DEBUG held with nothing pressed). The screen is the proof the owner asked for.

Screenshots: `docs/shots/input_test_tony.png`, `docs/shots/input_test_icw.png`.

Shipped: Tony Soprano 574,852 md5 `f844d8f9`, ICW 1,950,084 md5 `0158391f`, the README block and rows, both 12-12 zips
(7,361,737 B `1fceda7d`) and the two release entries (42,942,976 B `dc8abb57`). NOT PLAYED on the handheld: the words
above come from the emulator, and the owner still has to press the buttons on the RG DS Plus.

## 2026-12-12 - Freebuff - Grab poses from the side, and METHOD as an extended tweak

The owner: "The grab pose sheet still looks like a squat from behind. Render the 13 grabs from the side and a three-quarter
front, and keep tuning METHOD until it reads as an extended tweak, not sitting."

The old sheet was one view from behind, so every grab showed the same back and the same knees. The camera holds its
heading in the air (`camyaw` does not follow `yaw` while `air`), so a side view is made by turning the skater instead:
yaw 90 with camyaw 0 puts the same camera at the same distance and shows the profile.

`docs/shots/skate_grabs_sheet.png` now has two rows at 8 frames each: the side view and a three-quarter front
(yaw 40). `docs/shots/method_pose_check.png` is INDY and METHOD at 3x.

**METHOD, three builds.** The pose is `{ lift, pitch, byaw, sh, roll, torso, hipB, hipF, body }` in `GRABS`:
| Build | Values | What the side view showed |
|---|---|---|
| start | 0.28, 18, -12, 100, 10, 20, 30, 22, 0.80 | knees in front of the body, a chair sit |
| 2 | 0.34, 26, -14, 100, 12, 30, -26, -16, 0.88 | tall, but the board was kicked so far out the hand did not read as a grab |
| 3 (shipped) | 0.24, 22, -14, 96, 8, -10, -24, -18, 0.86 | tall trunk, thighs behind the pelvis, torso tipped back, board 22 degrees |

**What it does not do yet.** The grabbing hand does not reach the deck: the shoulder and elbow angles point the arm out,
not down. That needs a reach-to-a-board-point solve (the handoff's IK point), not another scalar. The other 12 grabs
still crouch; they are distinct in height now, not in leg pose.

Both skaters carry the same METHOD row. Shipped: Tony Soprano 573,828 md5 `cd63543`, ICW 1,949,060 md5 `dfa351f`, both
12-12 zips, the two release entries. Both boot (frame 300: the Tony title card, an ICW match). NOT PLAYED on the
handheld; the sheets are renderings, not play tests.

## 2026-12-12 - Freebuff - The handoff read against the code, and the grab squat fixed

The owner sent `Skate_Vert_Tricks_Animation_Fix_Handoff.md` (read, not built) and asked to take a closer look. Checked
its claims against this tree:

- **Stale:** section 2, "X and Y never reach the game". `ds/arm7/source/main.c` now translates the keypad word into
  the libnds bits and clears the pen on lift; that landed this morning and every DS game was rebuilt with it. The
  handoff's proposed single shared input layer is still right, but the dead-button cause is gone.
- **Stale:** section 7, items 1-3 (lip speed, ramp gravity fudge, ollie at the lip). The lip now launches from the
  coping at 0.80 of the coping speed and B at the lip adds the ollie pop; measured in the commit before this one.
- **Right, and now fixed:** section 5, the grab squat. `if (grab > 0)` set `ph = 0.52f * h` for all 13 grabs with
  70 to 100 degree hips. All 13 now carry their own body height (`body` in `Grab`, 0.58 to 0.82); METHOD is the tall
  row (0.80, hips 30/22, torso 20), not the seated one. Both skaters.
- **Right, not started:** the INPUT TEST screen (section 2.1), the data-driven trick table (section 6) and the move
  cards for wrestling (section 9). These are the next three pieces of work.

A pose sheet of all 13 grabs, rendered from a debug build at 10 frames each, is in `docs/shots/skate_grabs_sheet.png`.
It shows the taller bodies, but from behind the camera the legs still read close together between INDY and MELON.
The handoff asks for the owner's approval of the sheet before a ROM is called finished, so this is "built, awaiting
owner test", not done.

Shipped: Tony Soprano 573,828 md5 `0e7d0343`, ICW 1,949,060 md5 `1bfb2de2`, the README block and rows, both 12-12
zips, and the two release entries. Both boot (frame 300: the Tony title card, an ICW match). NOT PLAYED on the
handheld; the pose sheet is a rendering, not a play test.

## 2026-12-12 - Freebuff - Vert ramps work like a Tony Hawk pipe in both skaters

The owner: "how are we going to resolve the problem for correct animation movement for skating and wrestling games,
and lack of move variety, how do we resolve making its physics work like those in tony hawk games in regards to vert
ramps, its like the most important feature in the game, please fix it".

**What the probe found.** A debug build of `ds/engine/skate3d` (`-DSK_QUICK -DSK_DBG`), teleported to z -8 facing the
south quarter pipe of THE POOL, no keys, four run-ups:

| Run-up | Speed at the lip | Launch height | Peak | Air |
|---|---|---|---|---|
| 0.06 | 0.092 | 1.82 | 2.25 | 63 |
| 0.10 | 0.098 | 1.55 | 2.04 | 56 |
| 0.13 | 0.101 | 1.55 | 2.07 | 58 |
| 0.16 | 0.099 | 1.55 | 2.05 | 59 |

Two faults, both measured. **One:** the wall ate the run-up down to about 0.10 whatever the entry, because the climb cost
0.0012 + 0.0034 per frame against 0.0085 of flat acceleration, so every vert air was the same height. **Two:** the air
began at 1.55 on a 2.2 m pipe, below the coping, so the whole rise happened inside the wall and the peak (2.05) never
cleared the lip; that is the dead, floaty vert the owner feels.

**The fix, in both skaters.** The climb now costs 40 per cent of what it did; the air leaves at the coping (`sy = qh`,
`sy = 2.2` in ICW); and the launch is 0.80 of the speed at the coping instead of a fixed 0.05 plus half speed. Measured
after: every run-up leaves at sy 2.20 and peaks at 3.04-3.09 (**0.85 m over the coping**) in 56-58 frames, and a crouched
pump reaches 4.93 (**2.7 m over**) in 89 frames. Both skaters also got the pump on the way down the wall.

**Animation.** The push cycle ran at `spd*0.9*6` radians a frame: about **7.7 strokes a second** at full speed, with 6
degrees of hip. It is now about **1.6 strokes a second**, with 18 degrees of hip, an answering front leg, a 4 degree torso
bob and 20 degrees of arm swing, in `skate3d.c` and `house.c`. NOT VIEWED: the animation itself. The headless frames were
not inspected for the push, so this is a change to the numbers the body is driven by, not a checked picture.

**Move variety, not started.** The kit's move book (`Sk.TRICKS` in `ds/kit/nrarcade.js`) has the reference's 107 tricks in
its eight types. The engine plays flips, grabs, grinds, the four lip stalls, manuals, spins and the three specials: about
45. The lip (8), flatland (10) and misc (24) rows have no input yet. That is the next piece of work, one input family at
a time, with a pose for each in `skate_draw`.

Shipped: `downloads/ROMs_2026-12-12/roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds` (573,828, md5 `1db241ab`) and
`ICW Indie Promotion.nds` (1,949,060, `446dab4b`), the README block and full-list rows, both 12-12 zips (7,359,316 B
`b5fa1e7e`) and the two release entries (42,942,976 B `ecc3558b`). Both boot: frame 300 shows the Tony Soprano title card
and an ICW match in the ring. NOT PLAYED on the handheld. The vert numbers come from the debug build, not from the
shipped files.

## 2026-12-12 - Freebuff - The other five DS games rebuilt with the ARM7 input fix

The owner: "The input fix is in the shared ARM7, but only the two skate ROMs were rebuilt, so the other DS games
still have the broken X/Y and touch word. Rebuild every DS game that links ds/arm7 and ship them in the pack."

Right: `ds/arm7` is linked by every DS game in the pack except ICW, which builds `ds/engine/arm7` (already
translated). With the old ARM7 the raw keypad register went into the mailbox word, so on the ARM9 side X read as A
and Y as B, and the touch screen never arrived. The two skaters got the fix; the other five still had the old
word.

Each was rebuilt from its own engine and then its own data builder, so the game data is unchanged:
- Friendship Bracelets: `ds/engine/bracelet` + `ds/tools/build_bracelet.js` -> 252,804 B md5 `cc3f3abd`
- Cosmos Keeper: `ds/engine/godsim` + `ds/tools/build_cosmos_keeper.js` -> 348,548 B `6f587151`
- Somari Maker: `ds/engine/maker2d` + `ds/tools/build_somari_maker.js` -> 523,652 B `0c926e07`
- Moonlight Holler: `ds/engine/moonlight3d` (plain engine build, no data builder) -> 382,340 B `3e556459`
- Hollow Chorus: `ds/engine/sigil` + `ds/tools/build_hollow.js` -> 333,188 B `36115558`

`ds/engine/godsim/source/main.c` did not build before this pass: it calls `snd_stop()` with no prototype, and the
implicit-declaration error stops the build. One declaration added; that and the ARM7 are the only source changes.

Checked headless, 320 frames each: Friendship Bracelets shows its title and OPEN SHOP at frame 120, Cosmos Keeper
its title and two ways in, Somari Maker its title menu, Hollow Chorus the studio logo and LOADING, and Moonlight
Holler the studio logo. The old and new Moonlight Holler screenshots at frames 120 and 300 are byte-identical, so
that rebuild changed only the ARM7. NOT VERIFIED: the handheld, and a button or stylus press in any of the five
(the boot checks pressed nothing).

Shipped: all five in `downloads/ROMs_2026-12-12/roms/NDS/`, the README block and full list, both 12-12 zips
(7,349,595 B md5 `7dbf9ead`) and the five `NR_ROMS/Nintendo_DS/` entries of `releases/NOTAREAL_ROMS.zip` (42,933,787 B
md5 `aebd2177`).

## 2026-12-12 - Freebuff - X and Y arrive, the vert air tricks work, and the ramp lip grinds in both skaters

Owner: "anytime you try to grind the ledge of the vert ramps ... on Tony Soprano when I hit A it will say that it
 did method as a trick and all it does is make it look like my skater is taking a shit midair ... the X and Y
buttons don't do anything at all ... there's almost no tricks available", then "on Tony Soprano and Jabroni Hawk
I still can't do tricks in the air on the vert ramp".

Root cause of X and Y: `ds/arm7/source/main.c` put `REG_KEYXY | KEYXY_TOUCH` into `mb->keyxy`. That is the ARM7
bit order (X bit 0, Y bit 1, active low); every ARM9 side reads libnds bits (KEY_X bit 10, KEY_Y bit 11). So X and
Y never arrived in any ROM built on that ARM7, and Tony Soprano is one. ICW uses `ds/engine/arm7`, which already
translated the word - that is why Jabroni Hawk had X and Y. `ds/arm7` translates it the same way now and clears the
stored pen spot on lift. `ds/engine/skate3d/source/ui.c` has `keys_held()` reading X/Y from the mailbox, and
`skate3d.c` / `caw.c` use it instead of libnds `keysHeld()`.

Tony Soprano air input: a held Y counts for the first flip (the old 4-frame gate ate a press at the lip); a held A
grabs (the old code needed a fresh press) and A alone is INDY (the vert swap to METHOD is gone); X held in the air
calls `try_grind(held)` and `cope_catch`, which only take a line while the board comes down, and a rail under the
landing frame takes it before `land()`. The vert-air descent sits 0.05 m from the coping, so a held X takes it.

Jabroni Hawk: the held-X reach is 0.6 -> 1.0 m in `cope_catch` and 0.25 -> 1.0 in `try_grind`, and the vert air
pulls in to `cop_z - 0.35` instead of `-0.8`, so the lip the board comes down on is inside the catch. THE WAREHOUSE
(`RAILS_BIG`) had no kind-2 rails at all, so its coping could not be ground: two coping lines added, `NRB` 12 -> 14.
A held Y counts for the first flip; the flat pop spends it, so a held Y does not flip twice.

METHOD: the row used `ph` 0.52 with hips 100/95 and torso -26, a folded squat the owner read as sitting down. It is
an INDY body now (hand 0, lift 0.28, pitch 18, byaw -12, torso 30, hips 70/80).

Measured in headless DeSmuME on debug builds, one vert air each:
- Tony (`-DSK_QUICK -DSK_DBG`, south wall, hands off): Y+LEFT -> KICKFLIP (`flip_n` 1), A+RIGHT -> METHOD (grab 6),
  X on the descent -> grind 5, `gtype` 0 (50-50) at z -13.95, sy 2.5. Combo "KICKFLIP + METHOD + 50-50".
- ICW (`-DSKATE_TEST`): Y+LEFT -> KICKFLIP, A+RIGHT -> METHOD, X -> grind 5, `gtype` 0 at sy 2.93. Combo
  "KICKFLIP + METHOD + 50-50".

The owner then sent `Physics_Data_Locate_and_Use_Handoff.md`. It is a Proving Ground physics handoff, not a trick
input handoff: it names the measured numbers (`docs/THPS_REFERENCE.md` section 8), states that every number here is
PG and not Sk8land, and that vert half-pipe geometry is still unmeasured. One value in it did not match Jabroni
Hawk: PG's own trick text gives 9.0 deg a frame of air spin on the flat and 6.0 off a quarter pipe, while
`house.c` used 10 for both, so a 78-frame vert air spun 780 degrees where the reference prints about 470. The rate
is now `vert ? 6 : 9`. Measured with the state probe: 6.0 deg a frame in a vert air and 9.0 on a flat air. The
handoff's two doc fixes are in: the `0x0238618` typo in `docs/THPS_REFERENCE.md` is `0x02338618`, and
`docs/research/sk8land/Sk8land_Physics_Handoff.md` now says its numbers are superseded by the PG table.

Built and shipped: Tony 572,804 B md5 `c706cfb5`; ICW 1,949,060 B md5 `cf8aaac8`. Both booted: frame 120 the
NOTAREAL logo, frame 300 the Tony title card / an ICW match in the ring.

NOT VERIFIED: the handheld; the METHOD pose at full size (the shots are a 20 px skater, and the deck blocks the
legs in the vert shot); the WAREHOUSE coping grind in play (that level sits behind Joe's story unlock and the
`SKATE_TEST` build starts on Joe's floor).

## 2026-12-12 - Freebuff - The full ICW game rebuilt, so the knocked-down wrestler fix reaches the handheld

The engine build in `ds/engine/wrestling` is not the game: the shipped **ICW Indie Promotion** is built from
`ds/icw_source` (its own `match.c`, `icw.h`, `wrestler.c`, plus story, world, house and arcade code), and the shipped
1,944,964 B file was byte-identical to `ds/icw_source/icw.nds` (md5 `2403ce70`) - so that tree is the game, and the
5-7 cm sinking was still in it.

The same ground-contact rule from the earlier pass is now in that tree: `pose_low()` / `pose_ground()` added to
`ds/icw_source/source/wrestler.c` and declared in its `icw.h`, and `match.c`'s `draw_people()` places `S_DOWN`,
`S_GETUP` and `S_PINNED` with `pose_ground(q->look, &p, MAT_Y + q->base)`. `S_TOSSED` is left alone (that body is
still in the air) and `S_COVER` keeps its pose (that body lies across another one).

Built: `icw.nds` **1,949,060 B** md5 **`2d36baad`**, 4,096 B larger than the old game (one ROM block). Booted headless:
frame 120 the NOTAREAL logo, frame 300 a match in the ring, and the menu (MATCH / STORY / CREATE / EXPLORE) after it.
900 frames ran clean, and the same run on the old shipped ROM gives byte-identical screenshots at frames 700 and 900, so
the new build behaves the same as the old one outside a knockdown.

Shipped: `downloads/ROMs_2026-12-12/roms/NDS/ICW Indie Promotion.nds` at 1,949,060 / `2d36baad`, its README block, both
12-12 zips (7,333,716 B md5 `4ded3d77`) and the `NR_ROMS/Nintendo_DS/icw_wrestling.nds` entry of
`releases/NOTAREAL_ROMS.zip`.

NOT VERIFIED: no knockdown was seen. The attract frames 150-420 are pixel-identical between the old and new builds
(no body was down in them), and a playable match needs a savestate there is not one of, so the lying pose on the mat is
still unlooked at. Check a pin or a slam on the RG DS Plus.

## 2026-12-12 - Freebuff - Bodies lie on the surface, four landings, and 107 moves in the book

Owner: "fix sinking bodies add four landings fill move list and then brainstorm follow-ups", after the data pass that
named the six fixes. Three of them are in the engines now, and the ROM is shipped.

**1. Sinking bodies - fixed by measuring the pose, not by a constant.** `pose_low()` and `pose_ground()` are new in
`ds/engine/skate3d/source/wrestler.c` and `ds/engine/wrestling/source/wrestler.c` (declared in both `icw.h`). They walk
the same joint offsets and rotations `draw_wrestler()` sends to the GPU, one capsule per bone, and return the lowest
point of the posed body and the pelvic offset that puts it on a surface. Measured against the poses that were wrong:
standing -1.022 (py 0.002, so the measurement agrees with the old look), `P_LYING` -0.170 (py needed -0.850, it had
-0.920, so the body was **0.070 under the mat**), `P_FALL` -0.170 (**0.050 under**), and the skater's bail body 0.050
**above** the ground. All four are 0 now. Wrestling: `match.c` `draw_people()` places `S_DOWN`, `S_GETUP` and `S_PINNED`
with `pose_ground(look, &p, MAT_Y + base)`, so the same pose works on the mat, the apron or the floor; `P_SIT`, `P_KNEEL`
and `P_COVER` keep their authored drops because they are used on top of another body. Skater: the bail draw's fixed
`t.py = -MAT_Y - 0.9f + 0.1f` and its second tumble line are gone, replaced by `p.py = pose_ground(skater, &p, 0)` after
`motion_step`, so the falling body pivots on the surface under it, flat or ramp.

**2. Four landings, as the DS game has.** `land()` now picks `LAND` (small air, 10 frames), `HIGH_LANDING` (more than
40 air frames, body down to 0.50 of full height, 22 frames), `LANDMANUAL` (the air began with a manual ollie, nose up
with `bpitch -16`, 12 frames) or `CROUCHEDLAND` (B held at touchdown, 0.60, 18 frames). The draw plays the clip with
the dip fading out. The DS move list has a new page, **LANDINGS & BAILS**, that names all four and the bail.

**3. The move list is filled to the reference's shape.** `Sk.TRICKS` in `ds/kit/nrarcade.js` is **107 tricks in the
reference's eight types** - grab 29, flip 16, grind 15, manual 2, misc 24, lip 8, flatland 10, touch special 3 - with a
name and a base score on every row. The editor's Trick book (`editor_templates.js`) shows and edits all eight groups, and
the saved project keeps them (`S3` override list). Points are this game's scale: the ROM's move table has no points
column. NOT done: the engine only triggers flip, grab, grind, manual, spin and the V specials, so the misc, lip,
flatland and touch rows are a filled list the game does not play yet - giving them inputs is the follow-up.

**Build and ship.** `nr_skate3d.nds` 571,772 B md5 `deb7b75f` and `nr_wrestling.nds` 1,482,620 B md5 `4463c5ad` both
built with BlocksDS. The skate ROM booted headless: frame 120 the NOTAREAL logo, frame 300 the title card "TONY SOPRANO
PRO SKATER / GLORIFIED CREW / THE POOL" with the skater. The wrestling build is the plain engine build (1,482,620 B
against the shipped 1,944,964 B game), so it was **not** shipped. Shipped: `downloads/ROMs_2026-12-12/roms/NDS/Tony
Soprano Pro Skater - Glorified Crew.nds` at 571,772 / `deb7b75f`, its README block, both 12-12 zips (7,331,874 B md5
`7061207b`) and the NDS entry of `releases/NOTAREAL_ROMS.zip`.

NOT VERIFIED: nothing was played. The four landings and the lying bodies were not seen on the handheld - only that the
ROM builds and boots. A landing in play, a bail on a ramp and a knocked-down wrestler still need a look on the RG DS Plus.

## 2026-12-12 - Freebuff - Every move, rig, fall and landing number the three ROMs carry, in one sheet

Owner: collect every piece of usable data from these ROMs for move sets, skater and wrestler bodies, open-world
movement, gravity and physics, and the way bodies fall, get thrown and land without sinking into the ground or a ramp.
Files: `docs/research/DS_BODY_AND_LANDING_DATA.md` (new, the sheet), `docs/research/sk8land/MOVES_AND_RIG.md` (new),
`docs/research/svr2010/MOVES_AND_RIG.md` (new), `docs/research/transformers/OPEN_WORLD_DATA.md` (new),
`docs/research/DS_REFERENCES.md` (links), `docs/plan/tasks.json` (WP-7.99), `docs/TASKBOARD.md`, this log. No engine
change and no ROM data in the repository.

Three extraction passes ran at once, one per ROM. Every number below has its offset or its command in the area note.

**1. The skater's move set is a real table.** Proving Ground keeps **115 records of 12 bytes** at file `0x9405c`: a name
pointer, a move id (595-700) and a type. Eight are category headers, so there are **107 tricks in 8 types** - grab 29,
flip 16, grind 15, manual 2, misc 24, lip 8, flatland 10, touch special 3 - and the misc bucket is where Spine
Transfer, Revert, Wallride, Wallplant, Boneless and Natas Spin belong. Scores are not in the table: the game makes them
from the trick and the spin at touchdown (NOSEGRAB 300, FS 180 JAPAN 385). The combo queue is 4 tricks, printed in the
ROM as "too many tricks (max is 4)".

**2. The clips are the body's real move set.** **208 named `ANIM_*` clips and 214 ids**: 34 flips, 9 grabs, 8 grinds,
22 slides, 5 lip stalls, 10 ride clips, 7 air clips, and the ones that matter for how a landing looks - **four landing
clips** (`LAND`, `LANDMANUAL`, `HIGH_LANDING`, `CROUCHEDLAND`) and **five bail clips** (`SOFTBAIL`, `BAIL2FALL`,
`FALLBACK`, `FALLBACK_RESUME`, `SPLAT`) plus `GETUP`. The walking crowd is 17 people made of three meshes each
(Body, Head, Legs) with five variants of every clip, so a crowd does not move in step.

**3. The wrestler is two models with a named rig.** SvR 2010 has a normal NitroFS: **6,548 files**, **2,074 move clips**
(`FG` 750, `BG` 176, `TA` 140 ...), and **1,822 of them are numbered `_0`/`_1` pairs** where the second is much bigger,
so a move is a giver clip and a taker clip. The container is `ABCA` then one or more `BCA0` NSBCA sections. A wrestler
is a body model and a head model (`Cena_B.nsbmd` 16,454 B, `Cena_H.nsbmd` 7,571 B) for 33 characters, and the bones
read in the clear: `root`, `kosi` (waist), `une` (chest), `_sakotsu`, `ninou`, `l_hiz`, `_momo`, `_ash`. **There is no
move name anywhere in the ROM** - six name searches return 0 hits - so the game picks moves by group code and takes the
name from the menu.

**4. A measured fall.** Triple H throws Cena in the playable state: the throw lands at **logic frame 65**, the biggest
picture change is **34,233 pixels in one update** (idle sway is 600-2,000), the body is flat on its back with every
contact on the mat and a shadow under it, and it is **still down 134 logic frames (2.2 s)** later. **No hit-stop**: the
picture changes on every screen update. Picture 30, logic 60.

**5. The landing rule that stops the sinking.** Proving Ground's height word reads exactly **1.875** standing and
exactly **1.875** on the frame the ollie lands (frame 34), then holds for 20 frames: the game puts the **origin on the
surface** and lets the pose carry the feet, so it never pushes a body under the floor and never floats it. Our engine
gets this right for the board (`sy = gy` before `land()`) and wrong for a body: the skater's bail uses a fixed
`t.py = -MAT_Y - 0.9`, and the wrestling poses use fixed drops (`P_FALL` -0.90, `P_LYING` -0.92, `P_SIT` -0.90,
`P_KNEEL` -0.46, `P_COVER` -0.70). One authored floor height is why a body reads as sunk on anything else.

**6. The open world.** Autobots: the scene transforms at **30 Hz** while the game reads the pad at 60, main RAM holds
**1,528** scene matrices with **310 moving** during a walk, the world data rewritten is **9,930-13,172 words over 40
frames** (about 1.0-1.3 KB a frame), the render list region is byte-identical over 40 frames of walking (0 of 6,144
words), and all world data is in one 57.9 MB Alchemy container at `0x235c00`.

The sheet ends with the six things to do next, in order: four landing clips instead of one, lying poses placed by a
measured contact height instead of a constant, the bail as a chain with a getup, the move list filled to the reference
shape, a shadow at the contact height, and every one of those numbers editable in the editor.

NOT VERIFIED: anything on the handheld; clip length in frames (both games), the move-to-clip map, the rig hierarchy,
whether the board is its own node, the bail trigger, and any world position for a skater or a wrestler.

## 2026-12-12 - Freebuff - The ground turn is one rate (1.75) and the flat air spin is now the measured 9.0

Owner: "the other data is critical to us being able to get this done because the game needs to function properly", after
the pass that measured 9.0 on the flat and 6.0 on the pipe.
Files: `ds/engine/skate3d/source/skate3d.c`, its ROM, `docs/research/sk8land/README.md` (new ground-turn section),
`docs/THPS_REFERENCE.md` section 8 (new subsection and the engine line), probe `turn3.py`,
`downloads/ROMs_2026-12-12/README.txt`, both 12 December zips, `releases/NOTAREAL_ROMS.zip`, `docs/plan/tasks.json`
(WP-7.99), `docs/TASKBOARD.md`, this log.

**1. The ground turn, measured from a stop and on the roll: 1.75 degrees a frame, one rate.** The turn is read off the
two 16.16 position words, so only the skater can move it. Rolling at top speed the travel heading steps `-1.756` a frame
over 20 frames in a row, and RIGHT mirrors it. From a standstill the turn has to be frozen first: hold LEFT at rest for N
frames, release it, press the run key and read the heading of the straight run.

| LEFT held at rest | Heading | Rate from the run before |
|---|---|---|
| 30 frames | -59.15 degrees | - |
| 40 frames | -76.33 | -1.72 a frame |
| 50 frames | -93.85 | -1.75 a frame |
| 60 frames | -113.09 | not a turn: on the ramp, height 1.997 |
| 70 frames | -140.26 | not a turn: on the pipe, height 2.285 |

Rows 30 to 50 fit `heading = -6.3 - 1.752 * N`, so the still turn is 1.75 a frame, the same as the rolling turn. **The
turn does not scale with speed**, which is what the engine already does (`yaw -= dirx * 1.76f`), so that line was left
alone. Two scratch probes (`turn1.py`, `turn2.py`) had to find the pipe in the way first: a run that faces the pipe moves
0.079 units and its heading means nothing.

**2. The flat air spin is now 9.0 in the engine.** `ds/engine/skate3d/source/skate3d.c` spun at `vert ? 6 : 7 + SV.st[4]`;
the measured flat rate is 9.0 (180 degrees in 20 air frames of the game's own trick text) and the vert rate 6 is right, so
the line is now `vert ? 6 : 9.0f + SV.st[4]`, with a comment naming the measurement. This is the one skater number the
game did not match.

**3. Built and shipped.** `make` with the BlocksDS toolchain already in `/tmp/bd` builds `nr_skate3d.nds`, 566,652 B,
md5 `46f0d4dc`. It was booted headless in DeSmuME: frame 120 is the studio logo, frame 300 is the title card with the
skater. **Not played.** Copied to `downloads/ROMs_2026-12-12/roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds`; both
12 December zips rebuilt (7,329,851 B, md5 `dfcfabcb`, 38 entries) and the release zip's NDS entry replaced.

**Still not measured:** whether a hip or spine transfer uses the air spin rate again, and a wedge kicker with an angled
lip (only quarter pipes and one 25 degree stair bank are measured, so `XWedge.lv` keeps its authored value).

NOT VERIFIED: anything on the handheld, and the spin rate as our own ROM prints it - the number came from Proving Ground,
not from a trick text read out of our build.

## 2026-12-12 - Freebuff - The quarter-pipe spin is 6.0 degrees a frame, against 9.0 on the flat

Owner: measure whether a spin off the quarter pipe turns at the same 9.0 degrees a frame as a flat ollie, with the trick
name and score, because the engine uses a different value on vert.
Files: `docs/research/sk8land/README.md`, probes `spin_vert18.py` and `spin_vert19.py`,
`docs/THPS_REFERENCE.md` section 8, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, this log. No engine change.

**1. Reaching a scoring air on the pipe.** The SPINE TRANSFER lesson still uses the skater object `0x2338618`, but the pad
is ignored until the text cards are cleared: four taps of A (8 frames held, 30 apart). Riding UP into a pipe and coming
back down scores nothing at all - six input timings gave no trick text. The air must be made with B at the lip: pressed
on frame 112 from the state and held 10 frames. That gives a peak of 6.09 units, against 3.39 for the ride up, and the
skater spins.

**2. The game names the spin, and the timing gives the rate.**

| LEFT held from takeoff | What the game shows | Score |
|---|---|---|
| 29 frames | 180 degrees, at air frame 76 (the landing) | 0 |
| 30 frames | **180 degrees in the air, air frame 32** | 0 |
| 52 frames | **360 degrees, "FS 360"** | **50** |
| the whole air | 180 at air frame 32, then 360 at air frame 60 | 0, then 50 |

LEFT and RIGHT give the same frames. The label appears about 2 frames after the model passes the step, so the model turns
180 degrees in **30 frames of air** and 360 in **60**: `180 / 30 =` **6.0 degrees a frame**, and `360 / 60` agrees. The
smallest hold that earns the 180 - 30 frames, not 29 - gives the same. The lesson keeps its total score at 0; the 50 is
the trick's own points line, the same place the flat ollie's 75 sits.

**3. The answer: no, the pipe spin is slower.** The flat ollie turns 180 in 20 air frames (**9.0**); the pipe turns 180 in
30 (**6.0**), two thirds of the flat rate. That is the direction our engine already has (`vert ? 6 : 7`): the vert value 6
is right and the flat value 7 is still 22 per cent slow. Not changed in this pass, as asked.

**What is not exact:** the trick text steps in 180 degrees and holds each label (the 180 label stayed 28 frames), so the
rate reads to about plus or minus 0.5 degrees a frame.

NOT VERIFIED: anything on the handheld.

## 2026-12-12 - Freebuff - Bone chain read (not in memory), and the spin pinned at 9.0 degrees a frame

Owner: read the bone chain, and read the spin by trick name.
Files: `docs/THPS_REFERENCE.md` section 8, `docs/research/sk8land/README.md`, probes `bones1.py`, `bones2.py`,
`spin2.py`, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, this log. No engine change yet.

**1. The spin is 9.0 degrees a frame, from the trick name.** The award turns on between 21 and 22 frames of LEFT in a
35-frame ollie, and takeoff is 2 frames after the B release, so 180 degrees takes **20 frames of air**: `180 / 20 = 9.0`,
with 8.6 and 9.5 one frame either side. Both sides of the boundary were run twice and agreed. This corrects last pass's
"5.1 to 9.0" band: holding LEFT for the whole air still names the trick 180, so the game stops counting after the spin it
awards, and dividing 180 by the whole air was wrong.

| LEFT held | Air frames with LEFT | Award |
|---|---|---|
| 15, 17, 19 | 13, 15, 17 | nothing |
| 21 (twice) | 19 | nothing |
| 22 (three times) | 20 | **180 degrees, score 75** |

**2. The bone chain is not in memory.** A bone is a 3x3 with orthonormal rows, so every such window was found and then
watched through a spin. Main RAM: **1,463** bases, and none turns faster than **2.90 degrees a frame**. The two fastest are
`0x2338690` and `0x23386cc`, which are `obj+0x78` and `obj+0xb4` - the pose bases already known - and 2.90 is the lean.
The high region `0x027c0000`-`0x02800000`: **0** bases, even with a scale-free test that would catch a 1.19 or 4.12
matrix.

So the bone chain never exists as a readable basis: the 9 degree spin is built straight into the display list that DMA3
sends to the geometry engine. That is the end of the read-a-number-out-of-memory route for the spin, and it explains all
four earlier empty scans.

**For the engine:** our air spin is 7 degrees a frame and the real game is 9.0, so the engine is 22 per cent slow.
`SV.st[4]` is the value to raise. Not changed in this pass.

NOT VERIFIED: anything on the handheld.

## 2026-12-12 - Freebuff - The spin, read off the game's own scoreboard

Owner: stop breaking internals, land a spin in Proving Ground, read the trick name and score, and divide by the air time.
Files: `docs/THPS_REFERENCE.md` section 8, `docs/research/sk8land/README.md`, probes `spin1.py`-`spin3.py`,
`docs/plan/tasks.json`, `docs/TASKBOARD.md`, this log. No engine change, because the measurement brackets the value we use.

**The game names it: 180 degrees, score 75.** The trick line is at the bottom of the top screen, about `y 168`-`190`. Ollie
on the flat, hold LEFT through the air, land. Three trials, three times the same answer: **180 degrees, 75**, with an air
of 35 frames each time (peak `61191` = `0.934` units, the measured ollie).

**The bounds.** `180 / 35 =` **5.1 degrees a frame** for the whole air - a floor. A hold of 15 frames (about 13 in the air)
awards nothing; a hold of 22 frames (about 20 in the air) awards the 180. So if the game needs only those 20 frames the
rate is `180 / 20 =` **9.0 degrees a frame**. The truth lies between 5.1 and 9.0.

**Why not tighter.** The award shows up at landing, not when the model passes 180: with the full hold the text appears at
frame 32 with 4 frames of air left, and with the 22-frame hold it appears at frame 38, two frames after landing. So the
text times the commit, not the crossing.

**What it settles.** The engine's air spin is 7 degrees a frame and 7 sits inside 5.1 to 9.0, so nothing changed. It also
closes the long hunt for a spin angle in memory: neither the actor's pose basis nor the render node carries a yaw, yet the
game still names and scores the spin - so the rotation is applied below both, not stored in either.

NOT VERIFIED: the exact rate inside the 5.1 to 9.0 band. A tighter number needs a longer air than the 35-frame ollie,
and none of the reachable lessons gives one.

## 2026-12-12 - Freebuff - The Proving Ground FIFO break: the model matrix has no yaw either

Owner: catch the model matrix in the geometry FIFO at `0x04000400` and read the yaw of the matrix whose translation
matches `obj+0x9c`/`+0xa0`, for a real spin rate.
Files: `docs/research/sk8land/README.md`, new probes `fifo1.py`-`fifo3.py`, `docs/plan/tasks.json`, `docs/TASKBOARD.md`,
this log. No engine change.

**The break fires but cannot read the commands.** A write breakpoint on `0x04000400` hits 206,617 times in 4 frames, but
the matrix commands never pass through the CPU: `0x01ff94a0`-`0x01ff94d4` programs **DMA3** from a display list
(`[r0+0x4c]` source, `[r0+0x50]` length). The bytes caught are the flush writes, and the command values are not in the
registers there.

**Found on the way: the skater's render node.** Each flush carries the node pointer in `r4`, and the two skater nodes are
**`0x232d01c`** and **`0x232d054`**, 0x38 apart, written twice a frame. Layout: 9 words of 3x3 basis in 1.3.12 (each row
of norm 4096) at `+0x00`-`+0x20`, then 3 words of position in 16.16 at `+0x24`-`+0x2c`. The position there matches
`obj+0x9c`, `obj+0xa0`, `obj+0xa4` exactly. A second copy of the same node sits at `0x232a680`.

**Measured: the basis tilts, it does not yaw.** Sample every frame with LEFT held in the air: row 0 goes from
`(-4096, 0, 0)` to `(-3497, 891, -354)` over 13 frames, so its x falls 1.000 to 0.854 while y and z move too - a roll and
pitch of about 2.4 degrees a frame. Row 2, the axis that would carry a heading, moves only 6.7 degrees in 13 frames
(about 0.5 a frame). A yaw would move both rows in the x-z plane with y unchanged. Neither does.

**So the spin rate stays unmeasured, and now the reason is structural:** the actor's pose basis has no yaw, and the render
node's basis has no yaw. The visible spin has to come from the skeleton animation, which is a separate stream.

NOT VERIFIED: that the spin is animation-driven. That is the remaining question, and reading the bone chain under
`[r0+0x4c]` is the work it needs.

## 2026-12-12 - Freebuff - The SVR matrix multiply: convention read, and the list is camera-relative

Owner: break the SVR matrix multiply at `0x02001ff0` and read its three arguments, so the parent chain ends at the
wrestler roots.
Files: `docs/research/svr2010/README.md`, new probes `mtx1.py`-`mtx6.py`, `docs/plan/tasks.json`, `docs/TASKBOARD.md`,
this log. No engine change.

**The break gave the convention, not a root.** `0x02001ff0` is **not** a function entry: an exec breakpoint there fires
**0 times in 20 frames** while the screen is changing. The disassembly still gives the calling convention, which is the
useful part: `out[i] = A[0]*B[i] + A[1]*B[0x10+i] + A[2]*B[0x20+i] + A[3]*B[0x30+i]`, so `r0` = A row-major, `r1` = B
**column-major at a 16-byte stride**, `r2` = out (or a stack buffer at `sp+0xa8` when `r2 == r1`), and the `lsr #0xc`
proves **1.3.12** fixed point.

**The writer the previous note named is a packer.** The call that writes `0x22d3154` returns to `0x02025abc`, and the
instruction is `bl 0x02001fbc`. That routine copies 3 of every 4 words four times - it converts a column-major 4x4 into a
packed 4x3. It runs 57 times in 2 frames, walking a **48-byte grid from `0x22d2e30`**. Each slot is three rotation rows
of norm 4096 and a translation row.

**The chain does not end at a wrestler.** Tracking those translation rows for 40 frames while holding UP, every slot
swings 5 to 12 units: slot 0 from 17.30,13.10,-13.31 to 7.77,4.82,9.00; slot 7 from 20.04,16.68,-10.37 to 12.47,1.38,5.02.
A walking wrestler covers at most 6 units, so the list is the **camera-relative scene**, rebuilt around the camera each
frame. These are not the objects' own positions - the same trap as Autobots.

**Found on the way, and it is the next step:** the game's own pad reader is **`0x020c4e50`** (a read breakpoint on the held
word `0x21691bc` fires from it, `r0 = 0x21691a8`, `r1 = 0x27e3840`), and its caller is **`0x020f0598`**. That is the input
handler, and the object it is called with is the match.

**Tool note for later passes:** exec breakpoints do not fire in this DeSmuME binding on this ROM. Read and write
breakpoints do.

NOT VERIFIED: the wrestler positions. Still no root, so no walk speed and no move timing.

## 2026-12-12 - Freebuff - Stair bank measured; Autobots and SVR both give a real fact and no number

Owner: find the Autobots camera, find the wrestlers' position, measure a kicker, and get any data that helps Tony Soprano
or ICW.
Files: `docs/THPS_REFERENCE.md` section 8, `docs/research/sk8land/README.md`, `docs/research/transformers/README.md`,
`docs/research/svr2010/README.md`, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, this log. No engine change.

**1. The kicker: measured a stair bank, not a kicker.** The GRIND lesson has a wide stepped bank. A sweep of eight
headings, 400 frames each, found one launch at 45 degrees. `obj+0xa4` rises `2768/65536 = 0.0422` a frame while the travel
step is `0.0891`, so the slope is `0.474`, about 25 degrees - the same rise the quarter pipe lip gives. Climbing costs
speed: `0.1002` on the flat, `0.0891` on the slope, `0.0092` at the top. The peak is `167595 = 2.557` units, 36 frames
after the bank starts lifting him. The fall loses `306/65536` a frame per frame, against `379` for the flat ollie and the
quarter pipe, so the game has two gravity numbers and `CF.grav = 0.0058` stays. Screenshots `kick283`-`kick310` show the
surface is stepped art over a smooth collision. **No small kicker was found** in the three lessons reachable, so a wedge
with an angled lip is still unmeasured.

**2. Autobots camera: not found, but the reason is worth more.** The pad route dead-ends: the held word is read only from
inside the pad wrapper. A walk-only filter over every object the pad readers carry found no field that changes only while
walking, and five samples ten frames apart across the whole 4 MB found **no monotone 32-bit ramp** (615 monotone 16-bit
ramps are clocks; the high region has none). So the player does not move through a stored coordinate: **the world is
re-transformed under a player that stays put.** That is how a DS game avoids 16-bit vertex wrap on a large map, and it
means the camera is a fixed rig. The renderer is mapped: the geometry port is fed by DMA started from `0x01ff9b88`, the
context is `0x022909fc`, and its display list is `0x02290bac`, 2,247 words, not a plain command stream.

**3. Wrestler position: not found, but the ring is measured.** The pad reader is `0x01ff8650` (read breakpoint on
`0x04000130` fires from `0x01ff86a4`), and the pad struct is **`0x21691bc`** (held keys; UP is bit `0x00400000`). The
"You cannot use a Card!" panel does **not** block the pad - the earlier note was wrong. The ropes sit at plus and minus
2.81 and 4.35 units, so **the ring is 8.7 units square**. The region `0x22d2xxx`-`0x22d3xxx` is a matrix stack of 4x3
matrices in 1.3.12 written by `0x02001ff0`, and no pointer in RAM points at it, so there is no owner to follow.

**4. Data for Tony Soprano and ICW.** The Autobots world-transform trick is the big one: an open world on the DS can keep
the player at the origin and move the world, which removes the 16-bit wrap problem and makes the camera a fixed rig. The
ring size (8.7 units square) and the two gravity numbers are the other two.

NOT VERIFIED: the Autobots camera, the wrestler positions, a small kicker, and the spin rate. Nothing was played on the
handheld.

## 2026-12-12 - Freebuff - The pose writer carries no yaw, so the spin is still unmeasured

Owner: break the pose writer `0x0210ef54` and read the angle it is given while the skater spins, to get a real
degrees-per-frame number.
Files: `docs/research/sk8land/README.md`, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, this log. No engine change.

**The break worked, and the answer is that there is no angle there.** `0x0210ef54` is not a function entry; the routine
starts at `0x0210eecc` and its real builder is `0x01ffc26c` in the instruction cache. It takes a destination, a source
vector and a second vector, and writes two 3-word basis vectors. It fires 208 times in 8 frames for the whole scene and
twice a frame for the skater: from `0x0210b5b4` into `obj+0x78` from `obj+0x84`, and from `0x020ff468` into `obj+0xb4`.
The source vectors read `(0, 59, 4096)` on the flat and `(0, 2766, 3021)` in the air - **the x part is always zero**, so
the basis can only pitch and roll. It cannot yaw. The caller stores the position at `obj+0x9c/+0xa0/+0xa4` just before.

**So the skater's heading is not in the actor at all**; the yaw on screen is applied by the renderer or the camera. That
explains the three earlier failures. Tried after this and also negative: a read breakpoint on `obj+0x78` (two readers,
both inside the same actor code); a sin/cos pair scan of the 4 MB (249 pairs, none turning at the spin rate); the same
over the high region (0 pairs, 0 constant-step words); whole-frame and sprite rotation matching on the screenshots (both
about 0 degrees a frame, because a 3D model turning changes shape, not 2D orientation).

**One visual fact, not used:** in `L0`-`L3`, 4 frames apart with LEFT held in the air, the board turns from pointing away
to pointing sideways - about 90 degrees in 8 frames, roughly 11 degrees a frame. Eyeball estimate, not a measurement.

**Next step:** catch the model matrix in the geometry FIFO (`0x04000400`), filter for the matrix-load command, and take
the matrix whose translation matches `obj+0x9c`/`+0xa0`.

NOT VERIFIED: the spin rate. Still no number.

## 2026-12-12 - Freebuff - Landing measured, spin still not, and both reference ROMs dissected to a playable state

Owner: get all the measurements (cap, wedge kickers, landings, spin), then dissect the Transformers and wrestling ROMs to
rebuild the open world and the wrestling part.
Files: `docs/research/sk8land/README.md`, `docs/THPS_REFERENCE.md`, `docs/research/transformers/**` (new),
`docs/research/svr2010/**` (new), `docs/plan/tasks.json`, `docs/TASKBOARD.md`, this log. No engine change this time.

**Landing: measured.** Ride at the top speed, ollie, land: **0.1519 units a frame before the jump and 0.1519 after the
landing**. A plain landing on the flat costs no speed. Our `land()` already keeps `spd` for a plain landing, so nothing
was changed.

**Spin: still not measured, after three attempts.** (1) Holding R turns the pose matrix at `obj+0x88/+0x8c` from `-1.30`
to `-7.10` degrees a frame over 13 frames - a smoothed pose, not a rate. (2) Holding LEFT and then RIGHT turns that same
matrix the same way both times, so it is not the board's heading. (3) A scan of all 4 MB for a word that steps by the
same amount every frame while LEFT is held, and does not move when idle, found **three copies of one word: the vertical
speed at `-379` a frame**. There is no angle counter in main RAM. Next: break the pose writer `0x0210ef54`, or catch the
matrix command in the geometry FIFO.

**Wedge kickers: still not measured.** Only the quarter pipe has been measured; level wedges keep their authored
`XWedge.lv`.

**The two ROMs.** Both were booted headless and driven into play, and both dissections are written up with what was
measured and what blocked them:

- `docs/research/transformers/README.md` - Transformers: Autobots, code `AFZE`, 64 MB, ARM9 at `0x4000`, entry
  `0x02000800`, 671,192 bytes. Reached the first open-world plaza (savestate `/tmp/tf/play.dst`). Pad library mapped:
  reader `0x020268c0`, wrapper `0x0202696c`, store `0x02026920`, two pad structs at `0x02174460` and `0x020ab6b4`.
  Streaming measured: **1,929-3,998 bytes rewritten a frame while walking, 3,157 standing still, longest run 269 bytes**,
  so the world is re-transformed continuously and never in one big block. **No camera number**: five scans failed, and
  the per-frame input word is not in main RAM at all (it lives at `0x027e2xxx`).
- `docs/research/svr2010/README.md` - SmackDown vs. Raw 2010, code `CXUE`, 128 MB. Reached a live match (Triple H vs
  Cena) after finding the gate: the "You cannot use a Card!" panel swallows all input until one `X` press. Measured:
  **screen 30 pictures a second with logic at 60**, and a frame clock at `0x216968c` falling exactly `0.0625` units a
  frame. **No wrestler position and no move timing**: three scans found no position, and the health band is not a clean
  read.

**No rebuild yet, on purpose.** The wrestling part (`ds/engine/wrestling/source/`) and the open world (`icw_source/`,
`ds/engine/skate3d/source/icw.h`) both exist, but neither ROM gave a camera number or a move timing, and a rebuild on
unmeasured numbers is what the handoff forbids. The next step for each is written at the end of its README.

NOT VERIFIED: spin rate, wedge kicker launch, the Autobots camera, the SVR move timing.

## 2026-12-12 - Freebuff - The quarter pipe is measured: a lip gives back the ramp's rise, not a pop

Owner: find a kicker or quarter pipe in Proving Ground, measure the real lip launch and air height, and set our ramp
launch from that number.
Files: `ds/engine/skate3d/source/skate3d.c`, `docs/THPS_REFERENCE.md`, `docs/research/sk8land/README.md`,
`docs/plan/tasks.json`, `docs/TASKBOARD.md`, this log.

**Found the ramps.** The tutorial room has none. The pause menu's VIEW LESSONS lists CROUCH AND OLLIE, FLIP TRICKS, GRAB
TRICKS, GRIND, MANUAL and SPINE TRANSFER; **SPINE TRANSFER** loads two real quarter pipes, and its cards say "some ramps
will send you straight up into the air ... and then come down right on the same ramp" and "these ramps are called quarter
pipes". One A press per card; there are several.

**Measured, frame by frame on `obj+0xa4`:** last frame on the surface 217308 (+5548, the ramp carrying him), first frame
in the air 220033 (**+2725 = 0.042 units a frame**), then every step 379 smaller until the peak at 228496 (**3.487 units**).
A slower arrival on the same pipe left at 0.007. So a quarter pipe on the DS adds **no pop at the lip** - 0.042 against a
flat ollie's 0.101 - and the height of the air is the ramp's own height: peak 3.62 units above the floor of a pipe about
3.4 units tall, but only 0.17 above the lip.

**Engine change.** The lip now launches at `vy = lastrise`, capped at the measured `0.042`, instead of `pop + 2.6*rise`
capped at 0.3. A level's own wedge kicker still uses its authored `XWedge.lv`, which is not a measured number.

**Checks.** `make -j8` builds the ROM (566,652 bytes); it boots and frame 300 is the title card. Frame 120 is still the
studio logo, unchanged from before.

NOT VERIFIED: the new ramp feel on the handheld. The ROM was built and booted, not played. No kicker (angled lip) has
been measured.

## 2026-12-12 - Freebuff - He rides, the numbers are measured, and the skater speed, gravity, ollie and turn are in

Owner: get him riding, then diff real riding to find his own position. No new addresses until he moves.
Files: `ds/engine/skate3d/source/skate3d.c` (the numbers), `docs/THPS_REFERENCE.md` (section 8, the measured table),
`docs/research/sk8land/README.md`, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, this log.

**Riding.** The `OLLIE 1/3` counter still does not move for three real ollies, and SKATE LOUNGE's VIEW LOUNGE is a still
room, so neither was the way in. **Holding UP on the flat makes him ride** - screenshots `t3`/`t4` place him under the
bridge well away from the brick wall.

**His position, found.** `obj+0x9c` and `obj+0xa0` are world x and z in 16.16 and `obj+0xa4` is his height. Last turn's
note called the first two "probably the camera"; that was wrong. The test: UP makes `+0xa0` climb steadily, DOWN makes
the climb slow, LEFT starts `+0x9c` moving. A camera or a clock cannot do all three.

**Measured**, 60 frames a second, from the frame-by-frame table:

| Quantity | Value |
|---|---|
| Top speed | 0.1519 units a frame (9.1 a second), constant to four places over 24 frames |
| Speed build | 0.103 to 0.152 in five frames |
| Ollie impulse | 0.101 units a frame |
| Gravity | 0.00578 units a frame per frame (the rise lost 379/65536 on every frame for 21) |
| Ollie height | 0.934 units, peak 17.5 frames after the pop |
| Turn | 1.756 degrees a frame at top speed |

**Engine change.** `CF.cap` 0.17 to 0.152, `CF.pop` 0.171 to 0.087 (0.101 at full speed once the engine's own
`spd * 0.09` is added), `CF.grav` 0.011 to 0.0058, ground turn 3.2 to 1.76 degrees a frame, the flat flip no longer uses
the old hard-coded 0.171, and a ramp lip now launches at `pop + the surface's own rise` capped at `pop + 0.07` instead
of the made-up `0.06 + 2.6*rise + 0.55*spd` capped at 0.3. At the old gravity that 0.3 threw the board about 7.7 m;
the new roof is about 2.1 m against an ollie of 0.9 m.

**Checks.** `make -j8` in `ds/engine/skate3d` builds `nr_skate3d.nds` (566,652 bytes). The ROM boots in DeSmuME here and
frame 300 shows the title card with the skater behind it. Frame 120 shows the studio logo, so the boot film still runs
past the two-second rule; that predates this change and was not touched.

NOT VERIFIED: that the new numbers feel right on the handheld. The ROM was built and booted, not played. The spin rate
was not measured. The ramp figure is the ollie pop carried up the surface rise, not a measured kicker.

## 2026-12-12 - Freebuff - 0x02126884 is a reset, not an interpreter; the object holds a pose matrix

Owner: break `0x02126884` during an ollie and a fall, log the routine offset each frame, find gravity, ollie impulse and
turn, then fix the ramps in `skate3d.c`.
Files: `docs/research/sk8land/README.md`, `docs/plan/tasks.json`, this log. `ds/engine/skate3d/source/skate3d.c` untouched.

**Correction first.** The note in the previous entry called `0x02126884` a bytecode interpreter. It is not. The live code
reads `[r0+0x2f0]`, returns at once when that is 7, then loops `r2 = 0..0xf` clearing `r8 + r2*16 + 0x14c` and `+0x158`:
a ring clear and state reset. A breakpoint on it fires **0 times in 3 idle frames and 0 times across a crouch and a jump**,
so it is not a per-frame routine at all. There is no routine offset to log, and no script.

**What the object holds.** A write breakpoint over 4 KB of `0x02338618` lists the per-frame writers. `obj+0x84..0x98` are a
**1.3.12 fixed-point pose matrix** (4096 = 1.0): `(0, -4095, 59)` and `(0, 59, 4096)` idle, `(0, -3020, 2766)` and
`(0, 2766, 3021)` in the air. `obj+0x104` is a countdown (26, 25, 24, 23), `obj+0x108` a timestamp (6566 idle, 7716 in the
air), `obj+0x144` goes to `0x10000` (1.0 in 16.16) in the air. `obj+0x9c` and `+0xa0` read `-132.4` and `212.8` in 16.16
and drift 0.119 units a frame with no key held - the tutorial camera orbits on its own, so these are probably the camera.
Not proven.

**No numbers, so no ramps change.** With LEFT held the pose yaw moves about 1.45 degrees a frame, but the camera turns in
the same screenshots, and nothing yet tells the skater's matrix from the camera's. Gravity, ollie impulse and turn are
still unmeasured, and `skate3d.c` is untouched because a guess is exactly what the handoff forbids.

**Riding state: tried, not reached.** The pause menu was opened with START and mapped: CONTINUE, SAVE PROGRESS, VIEW
LESSONS, RESTART LAST LESSON, PROGRESS, SOUND, SKATE LOUNGE, QUIT. SKATE LOUNGE opens a confirm box whose cursor starts on
NO, so it needs UP then A; inside, VIEW LOUNGE is a still room with no skater in it (screenshot `v0`), so it cannot give
body motion. Three crouch-and-release ollies were then done in the lesson with screenshots after each (`c0`..`c3`): he
clearly leaves the ground in all three, but the HUD stays at `OLLIE 1/3` in every shot. So the counter is not counting
those ollies and the lesson did not finish. No riding state yet, no speed, no turn, no gravity.

Next, in order of cost: get a riding state (find what the `OLLIE 1/3` counter wants, or reach a story level), so a 4 MB
diff finds the skater's transform without doubt; or break the pose writer `0x0210ef54` and trace its input angle.

NOT VERIFIED: gravity, ollie impulse, turn rate, spin rate. Also not verified: that `obj+0x9c/+0xa0` is the camera.

## 2026-12-12 - Freebuff - The trick input ring's owner is found, but the skater's numbers are not in RAM

Owner: break at `0x02052530`, read `r0`, follow to the skater, and pull speed, turn, ollie and spin while he jumps.
Files: `docs/research/sk8land/README.md`, `docs/plan/tasks.json` (WP-7.99), this log. No game code changed.

**Found.** `0x02052530` fires once per frame with `r0 = 0x02338764`, a static object. The ring is a member of a bigger
object: the caller at `0x0211283c` does `add r0, r4, #0x14c` then calls, with `r4 = 0x02338618`. So the owner is
`0x02338618`, it is over `0x146c` bytes, its ring index is at `+0x100`, its pad at `+0x110`, and it is **script driven**:
it calls the bytecode interpreter at `0x02126884` with a routine picked from `[[obj+0x44]] + signed halfword`. The
skater is an actor in a byte stream, not a struct of named floats.

**No numbers, and the reason.** The ollie is real - photographed at crouch, release and in the air. The whole 4 MB was
dumped every frame for 26 frames across that jump and searched for a rise-and-fall. Floats: 181 moved, 0 rose and fell.
8.8 int16, 16.16 int32, 8.8 int32: 0. Relaxed "higher in the air than before and after": 0. The DS ARM9 has no float
unit and this engine is script driven, so the motion is made per frame by the interpreter and passed to the geometry
engine. Nothing was shipped: the ramps in `skate3d.c` are still untouched.

Next: read the interpreter (the `obj+0x44` script, routine targets from the signed halfword) or break `0x02126884` for
the ollie and gravity routines.

NOT VERIFIED: speed, turn rate, ollie impulse, spin rate. None of them were measured.

## 2026-12-12 - Freebuff - Old-save conversion tested, two new reference ROMs identified, pad chain followed

Owner: "now go back and work on the previous tasks I interrupted" - the two interrupted jobs were the movement numbers
and the save conversion test, plus the two ROM links.
Files: `ds/tests/save_convert.c` (new), `docs/research/DS_REFERENCES.md` (new), `docs/research/sk8land/README.md`,
`docs/plan/tasks.json` (WP-7.99), `docs/TASKBOARD.md`, this log. No game code changed.

**Save conversion: PASS.** The game cannot be driven to an old save in the emulator (a crafted 37-byte record
imported into the emulated chip never reached the game's memory, twice, with and without a reset), so the conversion
was tested where it lives: `ds/tests/save_convert.c` copies `sv_from_old()` and the two checksums out of
`skate3d.c` and runs them on a real four-stat record. 17 checks pass with gcc: every old field survives (best scores,
goal flags, four stats, clean levels, ending, skater), the four new stats start at zero, the new checksum is right, a
damaged record is refused, and a new-format record is not taken for an old one. NOT VERIFIED: the same conversion
through the cartridge chip on the handheld.

**The two new ROMs:** the Transformers link is a `.7z` holding **Transformers: Autobots (U)** (XenoPhobia release,
64 MB). The wrestling link is **WWE SmackDown vs. Raw 2010** (title `SMACKDOWN 10`, code `CXUE`, 128 MB). Both
identified, neither booted yet. Recorded in `docs/research/DS_REFERENCES.md` with what each is for.

**Pad chain, one step further.** A read breakpoint on the held word of the four pad objects gave 31 readers. Pad
`0x02338624` is read by `0x02052530`, the input-event converter: it compares the current d-pad direction with the last
one at `this+0x104` and pushes an event into a 16-slot ring at `this+0x100` (stride `0x10`, index wrapped with
`and r1,r1,#0xf`). The pad pointer is at `this+0x110`. That ring is the trick sequence buffer, so `this` is next to the
skater. Also seen: one reader runs from `0x01fff8e4`, in the ARM9 instruction cache, which is why breakpoints on RAM
copies of hot functions never fired.

NOT VERIFIED: any skater speed, turn rate, ollie or spin number. Those still need the `this` pointer that owns that
input ring.

## 2026-12-12 - Freebuff - Proving Ground: the address mapping was wrong, and the pad code is at 0x0202c0dc

Owner passed on a review that said `0x0202c0ec` is a bytecode interpreter and the real pad poller is `0x0203cb18`.
Files: `docs/research/sk8land/README.md`, `docs/plan/tasks.json` (WP-7.99 notes), `docs/TASKBOARD.md`, this log.
No game code changed. No physics number measured yet.

Found the mistake behind all the bad static answers: `arm9.bin` is the decrypted ARM9 image and starts at RAM
`0x02000000`, so file offset is address minus `0x02000000`, with no extra `0x4000`. The 32 bytes at RAM `0x0202c0ec`
sit at file offset `0x2c0ec` exactly. Every earlier disassembly added `0x4000` and read the wrong bytes.

With the right mapping: `0x0202c0dc` is the pad reader. It reads the shared keys and the hardware key register
`0x04000130`, ORs them, and masks with `0x2fff`. `0x0202c130` is the held/pressed/released edge detector. `0x0202c154`
decodes the d-pad direction. `0x0202c18c` clears up+down and left+right when both are pressed. Exec breakpoints hit
`0x0202c0e4`, `0x0202c0ec` and `0x0202c0fc` 90 times in 30 frames with `r0 = 0x2fff` and `lr = 0x0202c240`.

`0x0203cb18` is a small struct setter (`push {r4,r5,r6,lr}`, stores three arguments at `+0x14`, `+0x1c`, `+0x24`, byte
swaps at `+0x18`, `+0x44`, `+0x51`). It never reads the key register and its exec breakpoint did not fire once in 30
frames of riding. So the correction did not hold, and the original address was right after all.

New lead: the pad library fills **four** pad objects, one per system - `0x020c3f74`, `0x021bc558`, `0x021bc588`,
`0x02338624` - each once a frame. A read breakpoint on one of their pressed words is the next step to the skater.

NOT VERIFIED: the skater's height, speed, turn rate, ollie and spin. The save-conversion test is written
(`ds/tools/test_save_convert.py`) but was not finished: its last run found the career magic three times in RAM and the
checksum check did not match, so nothing is claimed about it.

## 2026-12-12 - Freebuff - Proving Ground hunt, second pass: savestate harness, code facts, still no numbers

Owner: "Keep going on the Proving Ground number hunt from a savestate in the tutorial level: get the real lip
height, the air height off a quarter pipe, and what the game does when the skater comes back down. Use them to fix
our ramps."
Files: `docs/research/sk8land/README.md`, `docs/research/sk8land/pg.py` (new), `docs/research/sk8land/hunt.py` (new),
`docs/plan/tasks.json` (WP-7.98), `docs/TASKBOARD.md`, this log. **No game code changed**, because no number was
measured.

Built a savestate harness: the tutorial level is saved as `game1.dst` (11.5 MB, in `/tmp/sk8land`, not in the repo)
and now loads in half a second, so a probe costs seconds, not two minutes of menus. Found that the tutorial locks the
pad until six ollies are done; after that the skater rides, and a trick scores on screen (NO COMPLY 120).

Found in the code: the pad poller is ARM code at `0x0202c0ec`, it copies key register `0x04000130` to `0x027fffa8`;
the decoded pad sits at `0x027e3f18`; `0x02028154` is the key-map lookup. The emulator binding has read, write and
exec breakpoints plus ARM9 registers, so the hunt can now follow the code instead of guessing addresses.

NOT FOUND: the skater's height. Five filters over the 4 MB of main RAM found only sound and streaming buffers in
32-bit float, 20.12/16.16/8.8 fixed point, 16-bit and double. So the lip height, the air height off a quarter pipe and
the landing behaviour were not measured, and the ramps in `skate3d.c` are untouched. NOT VERIFIED: anything about
the look or feel of a ramp in the game.

## 2026-12-12 - Freebuff - Proving Ground ROM: it runs, the menu path to a level, and the number hunt starts

Owner: "where can I put it for you to have" then "what about a Google drive Link" and a Drive link.
Files: `docs/research/sk8land/README.md`, `docs/research/sk8land/reach_game.py` (new), `docs/plan/tasks.json`
(WP-7.97), `docs/TASKBOARD.md`, this log. No game code and no ROM changed in the repository.

The link downloaded a 64 MB DS ROM, title `TONY HAWK PG`, code **YT9E**: *Tony Hawk's Proving Ground*, not
*American Sk8land* (`AH9E`). It is the better reference of the two, because the owner's own plan names Proving
Ground as the target; every number must be labelled Proving Ground.

It boots and plays in headless DeSmuME here. A scripted path reaches the tutorial level, seen in the
screenshots: intro, SLOT SELECT, NEW SLOT, name entry, CHOOSE CHARACTER, VIEW LESSONS, SKIP LESSONS, skate park
map, then the level with the camera behind the skater and a 0:50 timer. The character screen is touch only; a
touch needs a 14-frame hold or the game ignores it. The path is `reach_game.py` so any session can repeat it.

The ARM9 carries the same skater state names as the Sk8land handoff (`Air off Vert`, `Vert to Ground`,
`Vert Transition`, `Bail After Plant`), so the two games share the engine.

The number hunt started and produced **no numbers yet**. A scan of the 4 MB of main RAM while the skater rode
found a cluster of floats that change, but a second run showed different data at the same addresses: the heap
moves between runs. The next pass has to work from a DeSmuRE savestate (same layout every time) or follow a
pointer to the game's own skater struct.

The ROM stays in `/tmp/sk8land` on the machine, is not in the repository and is not committed.

NOT VERIFIED: any physics value. Nothing was measured, so nothing was added to the game.

## 2026-12-12 - Freebuff - Tony Soprano DS: a camera per skater state (from the Sk8land handoff)

Owner: "maybe this will help with improving physics and skaters and movement and tricks making it feel more like a real
game", with `Sk8land_Physics_Handoff.md` and `extract_sk8land.py` attached.
Files: `docs/research/sk8land/` (both files kept plus a README), `ds/engine/skate3d/source/skate3d.c`, the ROM and its
artifact, `downloads/ROMs_2026-12-12` and both zips, `releases/NOTAREAL_ROMS.zip`, `downloads/README.md`, the pack
`README.txt`, `docs/plan/tasks.json` (WP-7.96), `docs/TASKBOARD.md`, this log.

First: the handoff holds **no physics numbers**. Its own status table says gravity, vert ramp geometry, the ollie
impulse, spin rates, balance rates, top speed and acceleration are all still not found. So nothing was copied as
"Sk8land physics", and the ROM itself stays out of the repository.

What it does give, and what was used: the ov11 overlay names the skater states (Vert, Bail, Flip, Grind, Z Air, Plant,
Spine, Natas, Ground, Talkin, Cheerin', Standing, Wallplant, Air off Vert, Vert to Ground, Vert Transition, Bail Frozen,
Bail After Plant) and shows that the camera keeps its own Pos/Look accel numbers for the Vert, Ground, Grind and Bail
states. Our camera had one setting for everything.

Changed: the camera now picks a row per state: Ground 5.5 m / 3.2 m / 6 % a frame / aim 1.00 m, Vert air 6.4 / 3.6 /
hold / 1.30, Grind 4.6 / 2.7 / 10 % / 0.85, Bail 6.4 / 3.6 / 3 % / 1.00, small air 5.6 / 3.3 / hold / 1.10. The values
are ours, from `docs/THPS_REFERENCE.md`; the per-state idea and the state list are the handoff's. In the air the view
still holds its heading, so a spin does not spin the screen. The big-level scale (0.88 distance, 0.85 height) is kept.

Measured in DeSmuME on the new build, heading 90 degrees away from the camera heading, after three frames: ground
15.25 degrees, grind 24.39, bail 5.32, which match the 6 %, 10 % and 3 % rows. The air rows did not measure: the
test skater landed or flipped its heading inside the test.

Shipped: `Tony Soprano Pro Skater - Glorified Crew.nds` 566,652 B md5 `141d5451`. Both 12 December zips rebuilt with
that file and the new `README.txt` (7,329,617 B md5 `81b7cc84`), the release zip and the pack folder too.

NOT TESTED: the handheld, and the camera in motion (only the turn rate per state was measured, not the look of the
new distance and height).

## 2026-12-12 - Freebuff - Tony Soprano DS: three balance meters and eight stats (plan step 2)

Owner: "ok here's a plan for improvements", with `TONY_SOPRANO_PRO_SKATER_HANDOFF.md` attached. The plan is kept in the
repo as `docs/TONY_SOPRANO_UPGRADE_PLAN.md` with a status line per step, so the next session works from his list.
Files: `docs/TONY_SOPRANO_UPGRADE_PLAN.md` (new), `ds/engine/skate3d/source/skate3d.c`, the ROM and its artifact,
`downloads/ROMs_2026-12-12` and both zips, `releases/NOTAREAL_ROMS.zip`, `downloads/README.md`, the pack `README.txt`,
`ds/tools/probe_balance.py` (new probe), `docs/plan/tasks.json` (WP-7.95), `docs/TASKBOARD.md`, this log.

Plan step 1 first: the engine is the shared ICW 3D engine (`skate3d.c`, `icw.h`, `motion.c`, `caw.c`), Tony DS built with
`PICK_STYLE 0`, so it is not a placeholder.

Plan step 2, the mechanical foundation: the lip tricks and the grinds shared one balance meter (`gbal`), so a lip stall
and a 50-50 wobbled the same way and no stat could tell them apart. There are now three meters (`gbal`/`gvel` for a
rail, `lbal`/`lvel` for a lip, `mbal`/`mvel` for a manual) and eight stats instead of four: SPEED, OLLIE, AIR, HANG
TIME, SPIN, RAIL BAL, LIP BAL, MANUAL BAL. Each meter has its own bail tolerance (rail 1.8 + 0.09 a point, lip 1.3 +
0.09, manual 1.25 + 0.09), AIR lifts the quarter-pipe launch (0.19 + 0.008 a point) and HANG TIME lowers the vert
gravity (0.0064 - 0.0003 a point, floor 0.0042). The HUD prints GRIND BAL, LIP BAL or MANUAL BAL and draws the live
meter. No SWITCH stat: the engine has no switch stance, and a stat that changes nothing would be a lie on the menu.

The career record grew from 37 bytes to 41 (st[4] to st[8]). An old record is read at the same offsets up to the fourth
stat, so `sv_from_old()` converts it and writes it back instead of resetting the career.

Measured in DeSmuME on the new build: a coping catch into a nose stall moved `lbal` 0.000 -> 0.020 with `gbal` at
0.000, a manual moved `mbal`, and the record reads 41 bytes with eight stat slots. The ROM builds with BlocksDS and
boots into a run (the probes drive the menu and start level 1).

Shipped: `Tony Soprano Pro Skater - Glorified Crew.nds` 565,628 B md5 `60deee18`. Both 12 December zips rebuilt with
that file and the new `README.txt` (7,329,264 B md5 `e753a297`), the release zip and the pack folder too.

NOT TESTED: the handheld; the save conversion (no old save file to try); and the stat-to-tolerance change, because the
probe could not catch the coping on demand.

## 2026-12-12 - Freebuff - research: how Tony Hawk's Pro Skater does the camera and the ramps

Owner: "I want you to do research on how Tony Hawk Pro Skater works how the camera moves with the player and how
the physics work in regards to the skate ramps".
Files: `docs/THPS_REFERENCE.md` (new), `docs/plan/tasks.json` (WP-7.94), `docs/TASKBOARD.md`, this log. No game code
and no ROM changed.

Three web research passes, then a spot check of the two strongest sources by reading them here: the THPS1 N64
recompilation notes (`mechanics.md`) and the THPS2 PS1 camera source (`CAMERA.cpp`).

What the sources say, in short:

- The console transition is 5-6 flat faces at about 31, 34, 54, 77 and 85 degrees with a `VERT` flag, not a curve.
- Speed up and down a ramp is gravity projected on the face at 6500, against 13000 in the air, at a fixed 30 Hz.
- The rule that keeps a vert air on its ramp: at 49 degrees or more the outward run-up speed becomes vertical speed,
  so the board cannot be carried out over the coping.
- A vert air forces a 180 turn, and that half turn is not scored.
- The camera follows the travel line, never the board's facing, with a slow slerp that is slower when the skater is
  slow or in the air, holds its heading while the skater turns on the spot, sits about 3.9 m back at board height,
  pulls back with speed, and lifts and pulls back further in a big air.
- Crouch is speed and jump in one button; letting go at the top of a ramp is the big-air input; UP/DOWN in the air
  changes the landing; the DS game has R to level out and a double-tap quick 180.

The note ends with a table of the 14 rules against what `skate3d.c` does now, and the four worth copying next (turn the
lip speed straight up, drive the ramp with projected gravity instead of the `spd += 0.0012 + 0.0034 * slope` fudge, use
an ollie at the lip for height, and give the camera the air branch).

NOT VERIFIED: none of the DS numbers are public, so the console numbers are a design reference only. No THPS source
publishes a turn rate, a spin rate or a pump gain.

## 2026-12-12 - Freebuff - Tony Soprano DS: a vert air comes back down the ramp, not at the middle

Owner: "I would crouch down to jump onto the vert ramp and I would try to get some air to do a move and I would just get
bounced back towards the middle of the map".
Files: `ds/engine/skate3d/source/skate3d.c`, the ROM and its artifact, `downloads/ROMs_2026-12-12` and both zips,
`releases/NOTAREAL_ROMS.zip`, `downloads/README.md`, the pack `README.txt`, `ds/tools/probe_vert*.py` (new probes),
`docs/plan/tasks.json` (WP-7.93), `docs/TASKBOARD.md`, this log.

Measured on the shipped build `b34304df` with a py-desmume probe (campaign level 1, +z quarter pipe, AZ 16.2):

1. The lip launch set `sy = PK->qh`, so a board that ollied onto the bottom of the transition was lifted 1.4 m to the
   lip in one frame and launched from there.
2. The launch was `0.085 + 0.80 * spd` capped at 0.26 with a 0.0042 gravity float near the apex, so a 2.2 m ramp threw
   the board 7.08 m up and held it there for 120+ frames.
3. `land()` added `spd += ah * 0.0014` (0.153 to 0.261 on a plain run-up, 0.214 to 0.320 on a crouch-ollie) and snapped
   `yawvis` 180 degrees in one frame.
4. Running out of speed on a ramp snapped `yawvis` 180 degrees in one frame the same way.

A board that lands facing the wall has to turn to ride back down the ramp, because this engine uses the heading as the
direction of travel. The bounce is the *way* it turns and the speed it carries, so the vert air now uses the Jabroni
Hawk numbers, which the owner plays: no `sy` lift, `vy = 0.050 + 0.50 * spd` capped at 0.19, a flat 0.0064 vert gravity,
and `yawvis` left alone so the board swings round over about 8 frames.

Measured after on the new ROM: peak height 2.62 m on a plain run-up and 3.80 m with a crouch-ollie and a grab (was
7.08 m), air 65 to 98 frames (was 120+), the landing swing takes 8 frames and the roll-back swing 10 frames.

Shipped: `Tony Soprano Pro Skater - Glorified Crew.nds` 565,628 B md5 `789d4e61`. Both 12 December zips rebuilt with that
one file and the new `README.txt` (7,328,146 B md5 `cba85fda`), the release zip and the pack folder too, and the size and
md5 in both read mes updated.

NOT TESTED: the handheld and the feel in the hands. The ROM was driven in DeSmuME only; nothing was played on the RG DS
Plus.

## 2026-12-12 - Freebuff - Tony Soprano DS: a wall keeps the board on its line

Owner: "so i just tested tony soprano and it shoots you toward the middle even more now".
Files: `ds/engine/skate3d/source/skate3d.c`, the ROM and its artifact, `downloads/ROMs_2026-12-12` and both zips,
`releases/NOTAREAL_ROMS.zip`, `downloads/README.md`, the pack `README.txt`, `docs/plan/tasks.json` (WP-7.92),
`docs/TASKBOARD.md`, this log.

The 11 December wall fix is in his build. Measured again with a py-desmume probe: a ride into the side wall stops the
board at x -17.0 and keeps the heading 270. Three other moves still mirrored the heading at the wall and fired the board
at the middle of the level, and one of them fires on the release of B, so a player who crouches and lets go at the wall
was thrown in:

1. WALLIE: an ollie within 2 m of the side wall ran `yaw = -yaw`. Measured at x -16.9 heading 270: the board came out at
   -270 and ran 1.4 m into the level.
2. WALL RIDE: 30 frames after the board clung to the wall, the heading was set to +-90 degrees, straight at the middle.
3. WALL PLANT: B in the air at the wall mirrored the heading the same way.

All three now turn the board along the wall and keep its speed. Measured after: the same ollie leaves the board at x
-17.000 with heading 180 and runs along the wall to z -2.25; the wall ride holds x -16.917 and runs to z -3.8; no probe
step moves the board more than 0.16 m in x.

Shipped: `Tony Soprano Pro Skater - Glorified Crew.nds` 565,628 B md5 `b34304df`. Both 12 December zips rebuilt with that
one file (7,328,469 B md5 `c5ba0713`), the release zip and the pack folder too, and the size and md5 in both read mes
updated.

NOT TESTED: the handheld and the feel in the hands. The ROM was driven in DeSmuME only; nothing was played on the RG DS
Plus.

## 2026-12-12 - Freebuff - every current ROM in one folder and one zip again, dated 12 December

Owner: "okay preparing updated zip folder with all the new ROMs".
Files: `downloads/ROMs_2026-12-12`, `downloads/Notareal_ROMs_all_2026-12-12.zip`, its copy
`downloads/Notareal_ROMs_all_updated_2026-12-12.zip`, `downloads/README.md`, `docs/plan/tasks.json` (WP-7.91),
`docs/TASKBOARD.md`, this log.

No ROM was rebuilt after the 11 December pack (checked: no `.nds`, `.z64`, `.sfc`, `.gb`, `.gbc`, `.gba`, `.nes` or
`.bin` in the repo is newer than 23:00 on 11 December). So the new folder is the 11 December set, byte for byte:
26 ROMs and 2 `.cue` files - `roms/NDS` 7, `roms/N64` 6, `roms/SFC` 4, `roms/GB` 2, `roms/GBC` 2, `roms/GBA` 2,
`roms/NES` 1, `roms/PSX` 2 `.bin` with their 2 `.cue`. The newest files are ICW `2403ce70` (1,944,964 B), Tony DS
`d9e1c948` (565,628 B) and Bmac `6c9a39c8` (2,101,248 B).

Built: `Notareal_ROMs_all_2026-12-12.zip` 7,328,531 B md5 `fad24c4d`, 38 entries holding 29 files; the `_updated_` copy
has the same size and md5. Its `README.txt` has a new top section that says plainly that no file changed, names the three
newest builds and is dated 12 December.

Checked: all 29 files inside the zip were compared with the folder on disk - 0 differences; all 26 ROMs were compared
with the size and md5 in the pack's table - 0 differences (the two long Tony names wrap in the table, so they were
checked by hand: N64 2,101,248 `861e9bc2`, DS 565,628 `d9e1c948`).

NOT TESTED: nothing was played. The handheld was not used.

## 2026-12-11 - Freebuff - Jabroni Hawk: the grabs, the 540s and the handplant are real now, and SELECT lists them

Owner: "hand plants indy, melon, 540s don't seem to exist in the game and I basically want it to work like" the Tony
Hawk's Pro Skater recompilation project. That project is only a wrapper round the retail game, so the answer had to be
our own engine: `ds/icw_source/source/house.c`.
Files: `ds/icw_source/source/house.c`, the ROM and its artifact, `downloads/ROMs_2026-12-11`, both download zips,
`releases/NOTAREAL_ROMS.zip`, the two download READMEs, `docs/plan/tasks.json` (WP-7.90), `docs/TASKBOARD.md`, this log.

Three faults, all measured on the ROM with a frame probe of `combo_str`, `spin`, `grab`, `grind` and `gtype`:
1. **A held A never started a grab.** The grab opened on a fresh press only (`kd & KEY_A`), so a player who held A and
   ollied - the way THPS plays - got nothing: an A held through a whole 78 frame vert air scored no trick at all.
2. **INDY did not exist in a vert air.** The map swapped it (`if (vert && gi == 1) gi = 6;`), so RIGHT + A and A alone
   gave METHOD on the ramp.
3. **A 540 could not be reached.** The shoulders spun 7 degrees a frame; a full air with R held gave 399 degrees and the
   game printed "360 SPIN". A 540 needs 485, so no air could ever show one. It is 10 a frame now (600 a second, the
   rate the Tony Hawk games spin at): the same air gives 580 and the label reads "540 SPIN".

Two more gaps of the same kind. A lip stall needed X **and** a direction, so holding X alone on the way down was a
travelling 50-50 and no player could find the stall, the handplant or the drop-in; out of a vert air X alone is an AXLE
STALL now (from the ramp or the deck it still rolls along as a grind), and A in it plants the hand. And the game had no
move list at all: SELECT in a run now opens a seven page list (BASIC, FLIPS, GRABS, GRINDS, LIP, MANUALS/WALL, SPECIALS)
and pauses the clock. Every row was checked against the code. The HUD line now says `L/R SPIN  R REVERT  SELECT MOVES`.
Grab keys after this: A alone or held INDY, LEFT MELON, RIGHT METHOD, UP NOSEGRAB, DOWN TAILGRAB, UP+LEFT CROSSBONE,
UP+RIGHT MUTE, DOWN+LEFT BENIHANA, DOWN+RIGHT JAPAN AIR.

Measured after the fix, same probe: A held from the ground through the air "INDY + PERFECT LANDING"; LEFT+A "MELON";
RIGHT+A "METHOD"; the eight direction keys all distinct; R held "540 SPIN"; X held at the lip "AXLE STALL", then A
"AXLE STALL + HANDPLANT + DROP IN + PERFECT LANDING". The list was opened with SELECT and each of the seven pages was
looked at on screen in DeSmuME; two pages had text running into the second column and were shortened.

Shipped: `ICW Indie Promotion.nds` 1,944,964 B md5 `2403ce70`. Pack rebuilt. Frame 120 of the shipped ROM is still the
studio logo (unchanged from before this turn), then the game.

NOT TESTED: the handheld and the feel in the hands. The ROM was driven and looked at in DeSmuME only. Tony Soprano DS
is unchanged (`d9e1c948`): it has the same held-A grab rule and its own spin rate, but its input layer still has the
phantom X from the entry below, so a control change there cannot be proven yet.

## 2026-12-11 - Freebuff - Jabroni Hawk air: X was stuck on, so every vert air became a coping grind

Owner: "another thing on jabroni hawk it doesn't allow you to go into the air at all it forces you into grinding the top of
the vert ramp instead of letting me go up into the air".
Files: `ds/icw_source/source/ui.c`, `ds/icw_source/source/house.c`, the ROM and its artifact, `downloads/ROMs_2026-12-11`,
both download zips, `releases/NOTAREAL_ROMS.zip`, the two download READMEs, `docs/plan/tasks.json` (WP-7.89),
`docs/TASKBOARD.md`, `shots/icw_vert_fix_title.png`, this log.

Cause, measured. Probe on the ROM: ride at the south quarter pipe with no key pressed. The air did start (f26, peak
2.83 m) but at f63 the coping took the board (`grind 5`, vy -0.032) and he stayed on the lip for the rest of the run. That
is the held-X rail catch, so the game thought X was held. It was: with no key pressed at all, libnds's `keysHeld()`
returned `0x5c00` - X (`0x400`), Y (`0x800`), TOUCH (`0x1000`) and DEBUG (`0x4000`) all reported held - because the kit's
ARM7 sends those buttons over the mailbox and does not fill the ARM9's own key word. `keys_held()` OR'd the mailbox in but
never masked the phantom bits, so `kh & KEY_X` was true on every frame and `try_grind(kh, dirx, 1)` ran on every frame.
The mailbox itself was right: `pad_xy_now` was 0 with no key and `0x400` while X passed through it.

Fix. `keys_held()` / `keys_down()` now take only the ten buttons the ARM9 scans itself (`0x03FF`) and X / Y from the
mailbox. The held catch for a coping (`kind 2`) also needs the board within 0.45 m of the lip height now, in `try_grind`
and in `cope_catch`, so a held X can no longer take the lip from two metres up.

Result. ICW 1,941,892 B md5 `d58940c9`. Same probe after the fix: 62 frames in the air, peak 2.83 m, **0 frames
grinding**, lands back in the ramp at f88 and rides away to z -2.6; pumped to speed 0.31 the peak is 3.67 m with 0
grinding. Holding X on purpose still grinds the lip, from sy 2.70 (0.45 m over the coping).

Not shipped: the same phantom X is in `skate3d` (Tony Soprano DS), which reads `keysHeld()` straight. The same change was
written for it and then **reverted**: the probe could not show the mailbox X reaching Tony's input layer (`pad_xy_now`
stayed 0 through a held X), so shipping it risked losing the X button there. Tony is unchanged at `d9e1c948`.

Pack rebuilt at 20:45: 7,323,656 B, md5 `a2c6fc1c`, 28 ROMs in 38 entries.

NOT TESTED: the handheld. Nothing was played on the RG DS Plus.

## 2026-12-11 - Freebuff - a wall stops the skaters; it no longer bounces them back to the middle

Owner: "since you can't run it yourself and test it yourself I recorded a video so you can see the problem of how it still
bounces you back towards the center of the level and how it doesn't function the way I ask you to make it function", with
two YouTube shorts (one of the game, one of Tony Hawk for reference), and then "you'll see that you tell me the same
s*** every single time".
Files: `ds/engine/skate3d/source/skate3d.c`, `ds/icw_source/source/house.c`, `ds/tools/skatebot.py` (nm fallback), both
ROMs, their artifacts, `downloads/ROMs_2026-12-11`, both download zips, `releases/NOTAREAL_ROMS.zip`, the two download
READMEs, `docs/plan/tasks.json` (WP-7.88), `docs/TASKBOARD.md`, three `shots/` pictures, this log.

The clips could not be watched: YouTube answers "Sign in to confirm you're not a bot" to yt-dlp from this machine on every
player client tried (tv_simply, android_vr, web_embedded, mweb, ios). The still thumbnails did download from
i.ytimg.com and they name the game: the first clip is the **Tony Soprano DS** skater (header `NORTH CALDWELL`,
`GABAGOOL 2/5`, TRICKS / LEVEL SELECT), the second is the real Tony Hawk DS. What follows is measured from the shipped
ROM, not from the clips.

Cause, measured. py-desmume was reinstalled (with libglib and libGL unpacked from `.deb` into `~/libs`, no root) and a
probe was run on the shipped ROM, reading `sx sz sy yaw spd air vert grind` out of the running game through the ELF
symbols. Two faults:

- **The side wall mirrors the heading.** At x +-16.9, with no key pressed and again with UP held, `yaw` went 270 -> -270
  in one frame (a 180 degree turnaround; the log shows a -540 step through the wrap) and the board rolled back at the
  middle of the level: x -12.5 -> -6.4 at 0.6 speed. The rule was `yaw = -yaw; spin = -spin; nx = sx; spd *= 0.6f;`, and
  the z wall for levels without quarter pipes had the same mirror. That is the owner's bounce to the centre.
- **A bonk turns the board by itself.** `yaw += (dirx < 0 ? -7 : 7)` and `yaw += (dirx < 0 ? -6 : 6)` added 6-7 degrees a
  frame while the board was pressed against a block, with no steering input at all.

The fix. The wall now clamps the position and keeps the heading (`nx = nx < 0 ? -(AX - 1.15f) : AX - 1.15f; spd *= 0.84f`)
so the board slides along the wall and the player steers away himself, the way the Tony Hawk games do it; the z wall does
the same instead of `yaw = 180 - yaw`; and the bonk turns only run when a direction is held. ICW's `house.c` carried the
identical mirror in its level-wall rule and got the same change.

Result. Tony DS `nr_skate3d.nds` 565,628 B md5 `d9e1c948`; ICW `icw.nds` 1,941,892 B md5 `4b9e9d37`. The same probe after
the fix: left wall, no keys -> heading stays 270 and he stops at x -17.0, speed 0.05; right wall -> 90 at x +17.0; with UP
held the same. ICW, `-DSKATE_TEST` build with the probe writing sx/sz/yaw/spd: heading 270 at the left wall and 90 at the
right, x +-17.1, no flip. The only 180 degree turn left in the probe is the quarter-pipe landing (yaw 180 -> 360 at
z -13), which is the vert return by design. Screenshots of the rebuilt Tony file riding and on the transition:
`shots/tony_ride_wall_fix.png`, `shots/tony_qpipe_wall_fix.png`; the rebuilt ICW title: `shots/icw_title_wall_fix.png`.

The pack was rebuilt at 20:32 (7,323,462 B, md5 `b621a9f8`, 28 ROMs in 38 entries) and `releases/NOTAREAL_ROMS.zip` had
the two ROMs and the two changed sources replaced in place; both were re-read out of the archives to confirm the md5s.
`ds/tools/skatebot.py` now finds `nm` on PATH, because the toolchain path it hard-coded did not exist on this machine.

NOT TESTED: the handheld, still. Nothing was played on the RG DS Plus. The clips were not watched in motion - only their
still thumbnails - so whether this is the whole of what the video shows is not proven; the wall mirror and the auto-turn
are proven, with before and after numbers, in the emulator.

## 2026-12-11 - Freebuff - all ROMs packed again into one zip

Owner: "okay give me an updated zip with all the ROMs in their current form".
Files: `downloads/Notareal_ROMs_all_updated_2026-12-11.zip` (built again), its copy `downloads/Notareal_ROMs_all_2026-12-11.zip`,
`downloads/ROMs_2026-12-11/README.txt`, `downloads/README.md`, this log.

Before packing, every ROM in `downloads/ROMs_2026-12-11` was compared with the build that made it: ICW `2bb722e8`,
Tony DS `ad4dda0d`, Tony N64 `861e9bc2`, Bmac `6c9a39c8`, Get Away `956322ee`, Convenience Store `e5c13d10`,
plus the 14 DS files whose sources did not change in this log. No file differed and none was older than its build, so the
set was already current; the zip is the same set packed again at 19:28. `releases/NOTAREAL_ROMS.zip` was also checked:
its eight N64 and DS game files match the same md5s, so it was left alone.

The pack holds 28 ROMs in 38 entries (folder entries included) and `README.txt`. The old README counted 26 ROM files;
it now says 28. Pack md5 `521d6e0b`.

Checks: every file inside the zip was compared with the file on disk - 29 files, 0 mismatches. Nothing was played.

NOT TESTED: the handheld.



Owner: "the movement is still very strange I want you to do some research on what Halo looks like and what call of duty
looks like how the games function how the character's move and make it more like that because right now it's looking
pretty rough".
Files: `ds/engine/bmac64/source/bmac.c`, `bm_data.h`, `feature_test.c`, `host.c`, `n64/hal_n64.c`, the rebuilt
`nr_bmac64.z64`, `downloads/ROMs_2026-12-11`, both download zips, `releases/NOTAREAL_ROMS.zip`, `docs/plan/tasks.json`
(WP-7.86), `docs/TASKBOARD.md`, `shots/bmac_fp_*.png`, this log.

What was wrong. The game had been switched to a first-person camera, but the movement under it was still the old
third-person one: `cam_ys` eased itself behind the direction of the walk every tick, the body chased the walk too, there
was no look input at all (the picture could only be turned by walking), and strafing sat on the kick buttons. Pushing
the stick right therefore swung the camera right, and the view circled with the walk. That is the "strange movement".

Research (sources in the guide): Halo CE/Halo 2 and CoD4/MW keep **look and move on separate controls**; the view yaw is
built from the look input only. Halo CE at sensitivity 3 runs 114 -> 234 degrees a second with a ~1 s ramp; CoD ramps its
look rate up over about 0.2 s; CoD4 `g_speed` is 190 units/s = 4.83 m/s, strafe 0.8 of it and backpedal 0.7, with the wish
speed clamped so a diagonal is never faster; CoD camera bob is 0.007 standing and 0.02 sprinting; CoD viewkick lifts the
view per shot and pulls it back.

What changed.
- Look on the d-pad (the right-hand control on this pad): yaw rate ramps 0.030 -> 0.062 rad a tick while held, pitch
  0.020 -> 0.042, tilt clamped to +-1.15 rad. The camera no longer follows the walk in first person (the third-person
  follow is kept only for the staged execution).
- Walk on the stick, in the frame of the view: `P_SPEED` 0.062 -> 0.078 (4.7 units/s), strafe 0.85, back 0.75, and the
  forward+lateral wish is clamped to one walk speed, so a diagonal is not faster.
- The body faces the view (`p_yaw = cam_ys`), so the fists, the sword and the gun all point at the crosshair; the old
  body-turn and aim-snap body rotation are gone from the walk.
- Feel: a small camera bob at a walk (0.03 up, 0.02 across), weapon sway as the gun lags a turn, and a view kick per
  shot (0.011 rad, capped at 0.055, settling at 0.004 a tick).
- `hal_n64.c`: d-pad = look, stick = walk (the d-pad used to be a second walk). Controls screen updated.

Evidence. `feature_test.c` 77 checks, 0 failed, with four new ones: the view does not turn when he walks or strafes,
the look turns the view and the tilt stops at both limits, a diagonal is not faster than straight ahead plus backpedal is
slower, and a shot lifts the view and it settles. `ds/tests/test_bmac_n64.js` 4 pass: the harness compiles, the checks
pass, the bot still clears the whole campaign on Normal, the cartridge carries the current engine. Host frames looked at:
`shots/bmac_fp_walk.png` (walking, compass still N), `shots/bmac_fp_look_left.png` (view turned), `shots/bmac_fp_look_up.png`
(tilt at the clamp, sky), `shots/bmac_fp_gun.png` (MA5B view model and muzzle flash). ROM `nr_bmac64.z64` 2,101,248 B md5
`6c9a39c8`, booted in the headless ParaLLEl N64 core to the title screen.

Not verified: nothing was played on the RG DS Plus, so the d-pad-as-look feel, the new walk speed and the look speed are
unconfirmed on the handheld. The emulator harness cannot drive the N64 analog stick, so walking in the console build was
not seen; walking, looking and the recoil were seen in the PC host frames of the same source.

## 2026-12-11 - Freebuff - air on the vert ramps, and legs that move in a trick

Owner: "on jabroni hawk on icw ... it still wants to bounce you towards the center of the level and it doesn't let you do
a trick in the air it doesn't even let you go on the air you immediately start grinding on the rail", "on Tony Soprano
... it wants to make you upright like you were on the ground the skaters legs don't move at all when you do the tricks",
and "it's still occasionally wants to push you towards the center of the level on Tony Soprano if you try and do a trick
while crouching going towards the Burt ramp".
Files: `ds/icw_source/source/house.c`; `ds/engine/skate3d/source/skate3d.c`; `ds/engine/skate64/source/skate64.c`; the
three ROMs, their artifacts, `downloads/ROMs_2026-12-11`, both download zips, `releases/NOTAREAL_ROMS.zip`, the download
READMEs, `docs/plan/tasks.json` (WP-7.85), this log.

ICW, the air. `try_grind()` snapped to a coping from 2.1 m away while X was held, and `cope_catch()` accepted a held X at
any height inside 0.6 m including on the way up, and the lip launch called `cope_catch()` on its own frame. So a run up a
vert ramp was a nose stall before it was an air. `try_grind` now takes a `held` flag: a held X needs the board on the
line (0.5 m) and, in the air, `vy < -0.03` (on the way down); the launch no longer catches. A press of X is unchanged, so
the stalls and the flip-into-grind link still work.

ICW, evidence. Test build (`-DSKATE_TEST`), RAM probe: hold UP to the wall, then a grab at air_t 12 and a kickflip at
air_t 24. Air 148-182, apex y 3.03 over a 2.25 coping, `combo_n` 0 -> 1 in the air, coping catch on the way down at
vy -0.032, `combo_n` 1 -> 2. Before the fix the same run was `air 0` with `grind 5` at the lip.

Tony DS (`skate3d.c`). Air pose was plumb with one tuck for every trick. Added `flip_kind`, a folded and leaned air
pose, legs that play the trick over 18 frames (kickflip front foot out, heelflip mirror, shove-it knees up, impossible
legs back), and an `air_roll` with the flip. The push to the middle was two wall rules that reversed `yaw` and `spin` in
mid-air; they now clamp the position only while `air`. Seen in `/tmp/ska_sheet.png` (kickflip) and `/tmp/skb_sheet.png`
(heelflip), and the ride after landing in `/tmp/skd_sheet.png`.

Tony N64 (`skate64.c`). `obox()` could only draw a yaw-axis box, so nothing could lean. Added `wbx8()`/`obox_t()`; the
torso, head and arms lean back on the rise and forward on the fall and bank with a spin; the legs are a calf plus a thigh
with a knee and tuck in the air; the deck roll (`bs`) was counted and then thrown away by `bs *= 0.9f` and now draws, with
a bright underside; `yawvis` now follows `yaw` in the air so spins show. The vert-ramp push was `nz = sg*(AZ-2.25f);
yaw = 180 - yaw; spin = -spin` on a board that flew into the ramp under the lip; it now keeps the heading.
Results: ICW 1,941,892 B md5 `2bb722e8`; Tony DS 565,628 B md5 `ad4dda0d`; Tony N64 2,101,248 B md5 `861e9bc2`,
`n64/compat_scan.py` PASS. ICW boots to the four-button menu here. Zips rebuilt; every entry checked against disk.

NOT TESTED: the handheld. The Tony vert-ramp case was reasoned from the code and not seen in a run. The ICW "bounce to
the middle" was not reproduced as a separate fault after the air fix; the only heading change left is the vert landing,
which turns the board to ride back down the wall.

## 2026-12-11 - Freebuff - the ICW menu lost the Joe's house shortcut

Owner: "you left a shortcut to Joe's house on the title screen I didn't ask for that".
Files changed: `ds/icw_source/source/main.c`, the ROM in `ds/icw_source`, `ds/artifacts/icw_wrestling`, `downloads/ROMs_2026-12-11`,
the download READMEs, the two download zips, `releases/NOTAREAL_ROMS.zip`, `docs/plan/tasks.json` (WP-7.84), this log, and
the screenshot `shots/icw_menu_four_buttons.png`.

The main menu had a fifth entry in the footer strip, drawn by `show_menu()` and opened from both the touch loop and the A
path: "JABRONI HAWK GO SKATER PRO / JOE'S FLOOR  TAP OR A", which called `jabroni_hawk(sub, C_STEVE)` and skipped the park
story. `buttons[]` is now the four art buttons, the strip is a plain dark bar with no text, and the touch loop, the D-pad
wrap (`(hot + 3) % 4`), the A path and the `i == 4` cases are gone. Joe's house is still reached through EXPLORE and the
world, so nothing else changed.

Checks: `make -j4` gives `icw.nds` 1,941,892 B md5 `b74f3469`. In DeSmuME the menu shows MATCH, STORY, CREATE and EXPLORE
with the plain strip under them and no Joe text; four DOWN presses wrap from EXPLORE back to MATCH; A on MATCH opens the
match type screen. Zip check: 28 ROMs in `Notareal_ROMs_all_updated_2026-12-11.zip`, every one matches the file on disk,
ICW is `b74f3469` inside both archives.

NOT TESTED: the handheld.

## 2026-12-11 - Freebuff - Get Away Drivers and Bmac recovered the handheld patch

Owner: "the getaway driver and b mock goes to war still crashes when I try to play them, but convenience store 64 does
load now".
Files changed: `ds/engine/cruise64/nr_cruise64.z64`, `ds/engine/bmac64/n64/nr_bmac64.z64`, both RAMs in
`downloads/ROMs_2026-12-11/roms/N64`, `ds/artifacts/get_away_drivers`, the two download zips, `releases/NOTAREAL_ROMS.zip`,
the download READMEs, `ds/docs/BMAC64_ENGINE_GUIDE.md`, `ds/docs/GETAWAY.md`, `docs/plan/tasks.json` (WP-7.83), this log.

Cause. `n64/libdragon_compat.patch` holds the kit's handheld fixes (no EMUX coprocessor probe, 32-bit KSEG1 uncached
addresses, the COP0 branch after MTC0, rspq/rdpq and audio fixes). The libdragon installed in this machine was rebuilt at
11:10:33 today from an unpatched clone - no NOTAREAL marker in the installed headers. Convenience Store 64 was built at
10:16, before that install, so it kept the patched library and works. Get Away (11:15) and Bmac (11:28) were built after
it and took the unpatched one. `n64/compat_scan.py` on those two said FAIL with 126 problems each (EMUX coprocessor opcode,
unaligned 8-byte loads and stores in joypad/eeprom code). The same scan on the working store ROM also said FAIL, so the
scan alone did not tell the two cases apart; the install time did.

Fix. Normalised the patch paths (`/tmp/*.orig` -> `a/...`, `b/...`) so `patch -p1` applies to this clone, applied all 18
files, rebuilt and installed libdragon (`./build.sh --no-examples`), then rebuilt both games with `make clean; make -j4`.

Result. `nr_cruise64.z64` 4,198,400 B md5 `956322ee`, `nr_bmac64.z64` 2,101,248 B md5 `033ec1fb`. `compat_scan.py` PASS
for both. Booted in the headless ParaLLEl N64 core: Get Away - logo, title, then car select (`gad3_01490.png`); Bmac -
menu, then the prologue briefing (`bmac3_00890.png`).

NOT TESTED: the handheld, which is the only place the ARM64 recompiler runs. No ROM was played on the device.

## 2026-12-11 - Freebuff - no beep when a screen changes

Owner: "anytime you select a level or start a new game it makes this annoying beeping sound as it transitions from one
screen to another".
Files changed: `ds/icw_source/source/ui.c`, the ROM in `ds/artifacts/icw_wrestling`, `downloads/ROMs_2026-12-11`, the
downloads READMEs, `docs/plan/tasks.json` (WP-7.82), `docs/TASKBOARD.md`, this log.

`input_scan()` played `SFX_OK` (a 1320 Hz square) on every A or START press and `SFX_UI` (880 Hz) on every stylus tap, so
every menu pick, every level start and every line of dialogue chirped. Both calls are gone; the sounds the game means to
make stay (coin, bell, trick, landing, bail).

Checks: clean `make` gives `icw.nds` 1,941,892 B md5 `0a340d9e`. In headless DeSmuME, counting the mailbox commands that
reach a sound-effect channel, four A presses on the main menu queued 8 commands on the beeping ROM (PSG then kill, twice
per press) and 0 on this one, with 0 in a quiet window on both. The ROM boots to the menu.

NOT TESTED: the handheld; and the ear, because the emulator here runs with audio off. The command count is what proves the
beep is gone, not a listen.

## 2026-12-11 - Freebuff - ramp grinds travel, and an air trick can end in a grind

Owner: "when I try and grind the vert ramps it often will grind but then not move across the rail at the top of the vert
ramp ... I should be able to do flips in the air and catch the rail as I land and grind the rail after an air trick
combo the same mechanics that are in Tony hawk".
Files changed: `ds/icw_source/source/house.c`, the ROM in `ds/artifacts/icw_wrestling`, `downloads/ROMs_2026-12-11`, the
downloads READMEs, `docs/plan/tasks.json` (WP-7.81), `docs/TASKBOARD.md`, this log, `shots/icw_skate_grind_combo.png`.

- **A coping grind now moves.** Catching the coping from a vert air always chose a lip trick, and a lip trick holds one
  spot on purpose, so a ramp grind froze. X alone is now a coping grind that runs along the lip; the four directions
  keep the lip stalls (UP nose stall, DOWN disaster, LEFT invert, RIGHT bluntslide).
- **A held X locks on.** The air branch only reacted to the frame X was pressed, so holding X through a landing did
  nothing. A held X now catches a rail or the coping as the board comes past, and the landing frame checks a rail under
  the board before it counts as a landing, so a flip or a grab can end in a grind with the combo intact.
- **End of the lip.** A coping grind that reaches the wall now drops into the ramp and rides away. Before it, the skater
  sat on the deck at the wall, launched and landed in place, and the combo kept climbing (about one trick a second).
- **No re-lock in place.** A rail just left is off-limits for 24 frames, and a snap needs a point inside the rail, not
  its end, so a long hold of X cannot re-lock the same rail over and over.

Checks: clean `make` gives `icw.nds` 1,941,892 B md5 `afb718e1`. In headless DeSmuME with a RAM state probe: holding X
up a quarter pipe grinds the whole lip, x 4.0 to 16.9 at y 2.25, as one 50-50, then drops in, lands at 17.08 and banks
(no second stall, no trick spam); a Y flip in the air followed by a held X gives two tricks (flip, then 50-50) and the
grind travels to x 9.4. The shipped ROM boots to the menu and opens the skater. Screenshot of a grind combo:
`shots/icw_skate_grind_combo.png`.

NOT TESTED: the handheld; a hand-played flip into a rail (the scripted one hits the coping); a rail that is not at the
ramp; and the feel of the travel speed with a real pad.

## 2026-12-11 - Freebuff - the stylus answers every tap again

Owner: "in the story mode in the cutscenes between each match the buttons don't work on the touch screen ... now I see that
none of the touch screen buttons work on the icw game".
Files changed: `ds/icw_source/source/snd.c`, `ds/icw_source/source/ui.c`, `ds/engine/arm7/source/main.c`, the ROM in
`ds/artifacts/icw_wrestling`, `downloads/ROMs_2026-12-11`, the downloads READMEs, `docs/plan/tasks.json` (WP-7.80),
`docs/TASKBOARD.md`, this log, two new `shots/icw_touch_*` pictures.

Cause: `snd_input()` copied the pen position into libnds's transfer region on every frame. Its guard tested
`KEYXY_TOUCH` (the ARM7 register's bit 6) against a word that carries `KEY_TOUCH` (bit 12), so the test was always
true and the last position stayed in the transfer region after the pen lifted. libnds then reported the screen as
touched for the rest of the session, so the tap machine in `input_scan()` never saw a lift: `tap_fired` stayed set
and no later tap fired. The first tap after boot worked, and every tap after it did nothing. On a draw, where the
only way on is the "PRESS A" line or a stylus tap, that reads as a broken touch screen.

Fixes: `snd.c` copies the pen position only while `KEY_TOUCH` is set; `ui.c` reads the pen straight from the mailbox
(magic `ICW7`, `KEY_TOUCH`, a valid position) instead of `keysHeld()`/`touchRead()` when it decides a tap, so one bad
copy can no longer swallow taps; the ARM7 clears its stored raw and screen position when the pen lifts. The ARM7 ELF
is only rebuilt when it is missing (the make rule has no prerequisites), so `make -C ds/engine/arm7 minimal` was run
by hand as well as the ROM build.

Checks: clean `make` gives `icw.nds` 1,941,892 B md5 `03482904`. In headless DeSmuME, with a scripted stylus on the
shipped ROM: a tap on STORY opens WHOSE STORY?, a tap on the STEVE tile starts his story, two taps move the backstage
dialogue from Rebecca's line to Steve's (`shots/icw_touch_story.png`), and on JABRONI HAWK's results screen a tap
returns to the main menu (`shots/icw_touch_results_menu.png`). Before the fix, the tap on the character tile after the
menu tap was ignored, which is the reported fault.

NOT TESTED: the handheld (DraStic and RetroArch); a drag with the stylus (the arcade mallet and the character editor
keyboard); and whether a real pen at low battery still reads a valid first frame.

## 2026-12-11 - Freebuff - a lip stall now drops in once, and warehouse grinds use their own rails

Owner: "clearly grinding on the ramps still don't work right", with a handheld photo of the run HUD at `33588 x 109`
reading `DROP IN + AXLE STALL` over and over, the skater stuck at the lip of a quarter pipe.
Files changed: `ds/icw_source/source/house.c`, the ROM in `ds/artifacts/icw_wrestling`, `downloads/ROMs_2026-12-11`,
the downloads READMEs, `docs/plan/tasks.json` (WP-7.79), `docs/TASKBOARD.md`, this log, two new `shots/icw_skate_*`
pictures.

Two bugs, both in `house.c`:

- **The drop-in loop.** A lip trick drops in with `grind = -1; air = 1`. That air was flagged `vert = 1`, and `land()`
  turns a vert landing round to ride back down the wall: so he stalled, dropped in, the landing sent him back up the same
  wall, and he stalled again, for the rest of the run. The drop-in is now ordinary air (`vert = 0`, `spd = 0.13`), so he
  lands in the park and rides away. The pop-out of a coping grind had the same flag and the same endless return; it is
  fixed the same way. Normal vert airs still turn round on landing, which is what they should do.
- **The wrong rail table.** The grind branch read `RAILS[grind]`, the seven rails of Joe's floor, instead of
  `rails[grind]`, the table of the level in play. Every grind in THE WAREHOUSE used park geometry, and its rail indexes
  7 to 11 (the two ring ropes and the two warehouse rails at z 8) read past the end of the array. It now reads
  `rails[grind]`.

Checks: clean `make` gives `icw.nds` 1,941,892 B md5 `83446603` (the previous build was the same size, `33d8ff5f`).
In headless DeSmuME, on a `-DSKATE_TEST` build with a RAM state probe: the axle stall locks on at frame 150, `stall_t`
reaches 39, the drop-in fires at 204 (`air 1`, `vert 0`, `spd 0.13`), he falls from y 2.27 at z -13.8 to y 0 at z -11.2,
lands clean at 234 and the combo banks at 258 (PERFECT LANDING), then rides on to z -0.9 with no second stall. In the
`-DSKATE_TEST_BIG` build, X on a ring rope gives `grind 4` at z -3.40, y 1.05, travelling from x 0 to x 4.57 before it
ends; with the old table that snap was the park coping at z -14, y 2.25. In the shipped ROM through the menu: one axle
stall at the lip, the drop-in, PERFECT LANDING, `740 x 3 = 2220`, then score 9130 while he rides the park
(`shots/icw_skate_lip_stall.png`, `shots/icw_skate_dropin_landed.png`).

NOT TESTED: the handheld; a deck-to-coping grind played by hand; and whether the 2.2 m drop-in onto the flat feels right
with a real pad, because the emulator cannot judge feel.

## 2026-12-11 - Freebuff - five ICW story endings now unlock something

Owner: "if you beat the game with joe it should unlock a bigger level of jabroni hawk and have a menu ... if you beat the
game as austin Dr.Vanes office becomes the HDL office ... if you beat the storymode as steve you unlock a new area south
of the main roads crossing ... a farm where Steve and Rebecca live together in a brown and white trailer a small garden and
a chicken farm ... if you beat the story mode as Rebecca, you purchase the BinMart and start your own business selling
jewelry, the sign on binmart then changes to 'Friendship Bracelets' and if you beat the game as Squid, squid purchases
Holo Hits and starts selling Somari comic books at the help desk."
Files changed: `ds/icw_source/source/{icw.h,story.c,caw.c,save.c,main.c,world.c,rooms.c,interior.c,house.c}`,
new art `ds/icw_source/data/fa_binmart_jewel.bin`, `fa_vane_hdl.bin`, `fa_cardshop_som.bin`, `fa_trailer.bin`,
new `ds/icw_source/tools/gen_unlock_signs.py`, `ds/tools/jabronibot.py` (JAB_BARE / JAB_WORLD / JAB_QUIET, `mash`),
`ds/artifacts/icw_wrestling/SOURCE.md`, this log, `docs/plan/tasks.json` (WP-7.78), `docs/TASKBOARD.md`, the ROM in
`ds/artifacts/icw_wrestling`, `downloads/ROMs_2026-12-11` and the downloads READMEs, six new `shots/icw_*` pictures.

How it works: `unlocks[5]` (one per story path) is set by `OP_FIN` in `story.c` and saved by `caw.c` in `SaveData`.
The save magic moved to `ICW3`, so an old `icw_save.bin` is refused and the game starts from its defaults once.

- JOE: `jabroni_hawk()` shows a level menu. THE WAREHOUSE is a new 52 x 40 m level against Joe's 34 x 28 m. The ICW ring
  stands in the middle: a 0.6 m mat with a 1 m ramp on each side, four apron rails and four rope rails. The warehouse
  has its own display-list pool (`whpool`) and the park keeps its own.
- STEVE: a fourth district, THE SOUTH FARM, south of Lakewood's road crossing, behind a wooden gate that stays locked
  until this flag. Brown and white trailer, three garden beds, a sunflower, a white hen fence with seven hens and a
  coop you can enter. Steve and Rebecca live in the trailer; both trailer and coop are new interiors (rooms 11 and 12).
- REBECCA: BINMART's sign becomes FRIENDSHIP BRACELETS (`fa_binmart_jewel.bin`), the phone map reads JEWELRY, and the
  shop inside becomes a pink jewellery store with Rebecca behind the till.
- AUSTIN: DR. VANE's sign becomes HINDU DEFENSE / LEAGUE OFFICE (`fa_vane_hdl.bin`), the room is titled HDL OFFICE
  and the desk plaque spells the name out. HDL is HINDU DEFENSE LEAGUE, the joke the owner asked for.
- SQUID: HOLO HITS gets the COMICS sign, the help desk sells a Somari comic for $3 with a comic rack in the shop, and
  Dex's lines are Squid's.

Checks: clean `make` gives `icw.nds` 1,941,892 B md5 `33d8ff5f` (the previous build was 1,907,076 B `c77f5d49`).
Seen in headless DeSmuME: the shipped ROM still boots to the menu and JABRONI HAWK still opens Joe's park on a fresh
save; on test builds, the level menu, the warehouse with the ring, the South Farm with its trailer, coop and hens, the
FRIENDSHIP BRACELETS sign and shop, and the HOLO HITS COMICS and HINDU DEFENSE / LEAGUE OFFICE signs in Lakewood. Steve's chapter 8 was played to
THE END and `unlocks[0]=1`, `story_prog[0]=8` were read from RAM, so the ending really sets the flag. In the warehouse a
state probe read `sy = 0.60` on the ring mat and `2.78 m` above the 20 m quarter pipe, so the ring lifts the skater and
the vert wall works at the new size.

NOT TESTED: the handheld, the endings of Joe, Rebecca, Austin and Squid played to the end (only Steve's was played),
entering the bracelet shop by walking to its door from the street, and the trailer and coop interiors beyond the shop.

## 2026-12-11 - Freebuff - a standing rule: no boot film before the game

Owner: "make a note for future roms to avoid the boot at start".
Files changed: `AGENTS.md` (one new rule under Repository practice), this log.
The rule: a new ROM shows its title, or goes straight into play, within about two seconds of launch. No logo, publisher
card or cut-scene in front of the player. An intro goes after the title, A or START skips it, and it never blocks the pad.
The check is written into the rule: boot the ROM in the harness with no keys and look at the frame 120 shot; that frame
must be the title or the game. Reason: the owner starts games from a list on the handheld, so a long boot reads as a
crash (Get Away Drivers sits on its logo for about eleven seconds before the title).
No game code changed. Nothing was rebuilt or run for this entry.

## 2026-12-11 - Freebuff - mid-air trick combos tested on Tony (DS); Jabroni cannot be reached

Owner: "test the mid air trick combos on tony soprano and jabroni hawk, Im trying to make sure it isnt still broken".
Files changed: `shots/tony_air_combo_in_air.png`, `shots/tony_air_combo_banked.png`, this log, `docs/plan/tasks.json`
(WP-7.76), `docs/TASKBOARD.md`. No game code changed.

Method: the Tony DS ROM was run in headless DeSmuME (py-desmume, `scripts in /tmp/t2.py`, screenshots + the combo
string read from RAM and then checked on the screen). The script boots, starts North Caldwell, holds UP to the quarter
pipe and presses keys inside the vert air. The game has no debug probe in the shipped ROM (dbg_v needs `-DSK_DBG`), so the
air state was judged from the combo text and the frames, not from a counter.

Seen: one vert air with four different tricks, on screen as `HEELFLIP + IMPOSSIBLE + NOSEGRAB + DOUBLE IMPOSSIBLE` with the
combo line `793 x 4` (shot `shots/tony_air_combo_in_air.png`). A second run with three of them landed `PERFECT LANDING`
and banked `513 x 4 = 2052`, score 7006 (shot `shots/tony_air_combo_banked.png`). So the counter, the names and the double
upgrade all work in one air. One run with a fourth trick pressed right before the wheels landed ended in a bail: the rule
is that a flip still turning at the landing bails, as in the real games, and this air is about 1.3 s, so four tricks is
tight. Three is comfortable.

NOT TESTED: Jabroni Hawk. In the shipped ICW ROM its skater is only reached by `house_run()`, which `ds/icw_source/main.c`
calls only under `HOUSE_TEST`, and the skate game itself only under `SKATE_TEST` (`skate_test()`); `grep -rn "house_run"`
over `ds/icw_source/*.c` finds no other caller. The repo has no ICW Makefile and no generated `menu_0_bin.h`/font/texture
includes, so a test build cannot be made here either. Jabroni is therefore unverified, not proven working.

## 2026-12-11 - Freebuff - Bmac gets one view, and Get Away Drivers boots

Owner: "getaway drivers crashes at boot, bmac goes to war shows me a 3rd person character and 1st person arms", and "any
fixes done to tony soprano should be done to jabroni hawk".
Files changed: `ds/engine/bmac64/source/bmac.c`, `ds/engine/bmac64/source/bm_data.h`, new
`ds/engine/cruise64/source/crfmt.h`, `ds/engine/cruise64/source/main.c`, both rebuilt ROMs in
`ds/artifacts/get_away_drivers/`, `ds/engine/bmac64/n64/`, `downloads/ROMs_2026-12-11/roms/N64/` (2 files),
`downloads/ROMs_2026-12-11/README.txt`, `downloads/Notareal_ROMs_all_2026-12-11.zip`, `downloads/README.md`, this log,
`docs/plan/tasks.json` (WP-7.75), `docs/TASKBOARD.md`, `shots/bmac_view_before.png`, `shots/bmac_view_after_fists.png`,
`shots/bmac_view_after_gun.png`.

**Bmac.** Play drew two views at once: `draw_chars()` drew Bmac's own third-person body while `draw_hands()` painted 2D
first-person fists over it, from a camera 5.2 m behind him at 3.3 m. A new `fp_view` flag puts the lens at his eyes
(`EYE_H 1.62`) and `draw_chars()` skips his own body while he is alive in first person. Death and the execution
cinematics keep the third-person camera and the body. `draw_hands()` now runs for every weapon and has a new 2D gun view
model with recoil and a reload dip.

**Get Away Drivers.** The ROM is built from `ds/engine/cruise64`, not `richmond64`. Its menus and HUD formatted text with
newlib `snprintf`; libdragon's printf argument fetch uses LWU, and the ARM64 ParaLLEl recompiler on the RG DS Plus dies
with SIGILL on it, which is the same crash `ds/engine/bmac64/source/bmac.c` fixed. New `engine/cruise64/source/crfmt.h`
holds its own `cr_fmt` (`%s %c %d %u %x %X %f %%`, `-`, `0`, width, precision) and `#define snprintf cr_fmt`.

Checked: `mips64-elf-nm -u build/source/main.o` in `engine/cruise64/n64` lists no `printf`/`sprintf` symbol. Both ROMs were
rebuilt with the libdragon install at `/tmp/n64/tc/opt/libdragon` and booted in the headless ParaLLEl N64 core
(`ds/tools/emurun.py`): Get Away Drivers ran logo, title, STORY MODE menu, car select "VORTEX RS, CAR 3 OF 18" and a race
HUD ("ELAPSED 0:18", 8th of 8) with the zero-padded text right; Bmac ran eye level with no body and the fists on screen,
and the armed build showed the new gun. `node ds/tests/test_bmac_n64.js` 4 pass 0 fail (includes the campaign bot clearing
Normal), `node ds/tests/test_bmac.js` 16 checks 0 failed. ROMs: Bmac 2,101,248 B `3c6bd8a1`, Get Away Drivers 4,198,400 B
`8ab65f5a`; the folder copy and `Notareal_ROMs_all_2026-12-11.zip` carry the same bytes and the read me lists the new
size and md5 (28 files hashed against it, no mismatch).

NOT VERIFIED: the ARM64 SIGILL cannot be reproduced on this x86_64 machine, so only the handheld can prove the Get Away
fix; no person played either game, and no execution cinematic or death was triggered in the emulator.

**Jabroni Hawk is not done.** Its skater is a separate copy of the Tony code in `ds/icw_source/house.c`, and it is
stricter than Tony: it bails at `err > 42` degrees where Tony allows `70 + stats*6`, and its revert window is 12 frames
against Tony's 22. There is no build file for the ICW ROM in this repo (no `Makefile`, no `rom/` folder, no builder
script), so a ported change could not be built, run or shipped. It is written down in WP-7.75 instead of shipped blind.
Also noted: the owner's earlier question "what moves did you do" was right - a combo count of 6 does not prove the moves
feel right, only that they were counted.

## 2026-12-11 - Freebuff - every current ROM in one folder

Owner: "give me all the updated ROMs in one folder".
Files changed: new `downloads/ROMs_2026-12-11/` (`roms/NDS` 7, `roms/N64` 6, `roms/SFC` 4, `roms/GB` 2, `roms/GBC` 2,
`roms/GBA` 2, `roms/NES` 1, `roms/PSX` 2 `.bin` + 2 `.cue`, and `README.txt`), new
`downloads/Notareal_ROMs_all_2026-12-11.zip` (7,285,469 B, same 38 entries), this log, `docs/plan/tasks.json` (WP-7.74),
`docs/TASKBOARD.md`, `downloads/README.md`.
Build: the folder starts from `Notareal_ROMs_all_2026-12-10.zip`, then the five files that changed since it are copied
over from their build output (ICW included - it is the 11 December move-animation build): Tony DS `ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds`, Tony N64
`.../glorified_crew.z64`, ICW `ds/artifacts/icw_wrestling/icw_wrestling.nds`, Somari
`ds/artifacts/somari_maker/somari_maker.nds`, Bmac `ds/engine/bmac64/n64/nr_bmac64.z64`, store
`ds/engine/store64/n64/nr_store64.z64`.
Checked: a script hashed all 28 files in the folder against the size and md5 written in `README.txt` - no mismatch. The
zip was read back and the five newest md5s are right: Somari `70a93626`, Bmac `50508a0d`, store `e5c13d10`, Tony DS
`45378802`, Tony N64 `5d95c20b`.
Follow-up: the owner asked "why is icw not included after improving move animations?". ICW was in the folder all along
(md5 `5964a74a`, artifact `ds/artifacts/icw_wrestling/icw_wrestling.nds`, commit `84301e8`), but `README.txt` and
`downloads/README.md` said only "four files are new", so it read as missing. Both now say five files and name ICW first,
with its move-pose and Viper Bros ending notes.
NOT PLAYED: no ROM in the folder was run again for this task; the play results quoted in the read me come from the
earlier sessions. Nothing was played on the handheld.

## 2026-12-11 - Freebuff - Somari Maker: hold DOWN, tap A for a spin dash

Owner: "somari bros needs a function if the heroes press down and repeatedly press a that will charge their character up
to spin and go faster than normal like Sonic".
Cause: the charge code existed but only started below `0x50` speed and was skipped while rolling, so in play (run, hold
DOWN, tap A) the hero rolled and A jumped. The bot had only tested it from a standstill.
Files changed: `ds/engine/maker2d/source/mk_game.h` (charge at any speed, A cancels a roll, cap 60, launch
`0x3c0 + charge * 0x10` capped at `0x600`), `ds/engine/maker2d/source/main.c` (faster spin with the charge, a charge bar
above the hero, the course card now says `HOLD DOWN, TAP A: SPIN DASH`), `ds/engine/maker2d/nr_maker2d.nds`,
`ds/artifacts/somari_maker/somari_maker.nds` and its `source/` copies, `releases/NOTAREAL_ROMS.zip` (ROM and source),
all seven download zips that carry it, `ds/docs/SOMARI_MAKER.md` section 11, this log, `docs/plan/tasks.json`
(WP-7.73), `docs/TASKBOARD.md`, `downloads/README.md`.
Checked: `make` exit 0; ROM 522,620 B, md5 `70a93626`; run in DeSmuME with the pad driven and the engine's `dbg_` values
read: standstill six taps then release launched rolling at `0x5fc`, still `0x558` after 40 frames; running at `0x1fc`,
DOWN rolled, one A tap cancelled the roll and charged, three taps then release gave `0x524` after 30 frames against the
`0x400` normal top speed. Charge bar, spinning ball and the new card hint were seen in screenshots.
NOT PLAYED ON THE RG DS PLUS. `makerbot.py` was not used: its earlier steps (undo, hand pan, zoom, theme) already fail
for reasons this change does not touch, so its spin-dash step is not reached cleanly.

## 2026-12-11 - Freebuff - Convenience Store 64: the crash before the menu screen

Owner: "I just checked so does convenience store 64" (it also crashes before the menu screen).
Cause, two parts: (1) the shipped ROM was built 2026-12-10 03:40, before libdragon was rebuilt with
`n64/libdragon_compat.patch` (`-mmemcpy`), so its libdragon joypad and EEPROM code held LDL/LDR/SDL/SDR pairs and
`joypad_poll()` runs before the first menu frame; (2) `m_load()` in `n64/hal_n64.c` built each music path with
`snprintf` at start-up, and libdragon's printf comes from the toolchain's prebuilt newlib, whose argument fetch is
`lwu` - the instruction the stock RG DS Plus ParaLLEl N64 core (ARM64 recompiler) crashes on.
Files changed: `ds/engine/store64/n64/hal_n64.c` (the path is built with `memcpy`, no snprintf),
`ds/engine/store64/n64/nr_store64.z64`, `releases/NOTAREAL_ROMS.zip` (ROM and `Source/convenience_store_64/hal_n64.c`),
`downloads/Notareal_ROMs_2026-12-10.zip`, `Notareal_ROMs_all_2026-12-10.zip`, `Notareal_ROMs_updated_2026-12-09.zip`,
`ds/docs/CONVENIENCE_STORE_64.md`, this log, `docs/plan/tasks.json` (WP-7.72), `docs/TASKBOARD.md`,
`downloads/README.md`.
Checked: `make -B` in `ds/engine/store64/n64` exit 0; `nr_store64.z64` 4,198,400 B, md5 `e5c13d10`; disassembly shows
`snprintf`/`_svfprintf_r` only in libdragon's exception dump, RSP crash handler, assert and disassembler (after a crash),
no game call; `n64/compat_scan.py` PASS; the cartridge booted in the headless ParaLLEl N64 core: NOTAREAL logo, then the
title screen (CONVENIENCE STORE 64, THE SHOP NEVER ENDS, LAKEWOOD, CA).
NOT PLAYED ON THE RG DS PLUS. The device is the only place the ARM64 recompiler runs.
Next task: open the store on the handheld and say if it reaches the shop floor.

## 2026-12-11 - Freebuff - Bmac Goes to War: the crash before the menu screen

Owner: "also another thing bMac goes to war still crashes before the menu screen".
Cause: the game formats its title and menu lines with `snprintf`, and libdragon's printf is built into the toolchain's
newlib without the kit's assembler wrapper. Its argument fetch starts with `lwu`, and the stock ParaLLEl N64 core on the
RG DS Plus (ARM64 recompiler) crashes on that instruction (SIGILL). The menu prints "CAMPAIGN 0 / 4 CLEARED", "BEST
WAVE 0" and every menu line before the first menu frame, so the game died right before the menu showed. The kit's own
note (`bmac-n64-lwu-in-libc` in `ds/kit/nrknowledge.js`) named this as the remaining Bmac crash; an x86 core plays the
same file, which is why no emulator run here reproduced it. printf.o cannot be dropped from the ROM (libdragon's exception
dump and RSP crash handler call it), so the game no longer calls it.
Files changed: `ds/engine/bmac64/source/bmac.c` (a `bm_fmt` function and `#define snprintf bm_fmt`; %s %c %d %u %x %%,
with the -, 0 and width flags the game uses), `ds/engine/bmac64/n64/nr_bmac64.z64`, `releases/NOTAREAL_ROMS.zip` (ROM
and `Source/bmac_goes_to_war/bmac.c`), the four 2026-12-10 download zips and the one README.txt that names the md5,
`ds/docs/BMAC64_ENGINE_GUIDE.md` section 14, this log, `docs/plan/tasks.json` (WP-7.58), `docs/TASKBOARD.md`,
`downloads/README.md`.
Checked: `make -B` in `ds/engine/bmac64/n64` exit 0; `nr_bmac64.z64` 2,101,248 B, md5 `50508a0d`; disassembly shows no
call to `snprintf`/`_svfprintf_r` from game code (only the exception dump and the RSP crash handler, which only run after
a crash); `n64/compat_scan.py` PASS; `test_bmac` 16/16 and `test_bmac_n64` 4/4; the cartridge was booted in the headless
ParaLLEl N64 core: logo, title, menu (CAMPAIGN 0 / 4 CLEARED, BEST WAVE 0, all six lines), the Cinder Row briefing and the
prologue card, with the text formed by the new function.
NOT PLAYED ON THE RG DS PLUS. The device is the only place the ARM64 recompiler runs, so the crash itself was not seen
fixed; the instruction it is known to crash on is no longer run by the game.
Next task: start a mission on the handheld and say if it reaches Area 1.

## 2026-12-11 - Freebuff - Tony Soprano DS: manuals, vert air, the coping grind, the Bada Bing wall, the dancers

Owner: "I still don't seem to be able to do a manual or a nose manual, and when you grind on the vert ramps it's still
sometimes comes to a full stop, you still don't really catch any air and the bottle being has a wall covering up part of
the vert ramp making it impossible to use and if you recall the dancers are supposed to be walking through as an
obstacle".
Files changed: `ds/engine/skate3d/source/skate3d.c`, `ds/engine/skate3d/nr_skate3d.nds` (engine template),
`ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds`, the nine download zips and `releases/NOTAREAL_ROMS.zip`,
`ds/docs/TONY_SOPRANO_SKATER_FIXES.md`, this log, `docs/plan/tasks.json` (WP-7.71), `docs/TASKBOARD.md`,
`downloads/README.md`.
Done:
1. **Manual.** Window 36 -> 60 frames, the second direction counts while held, speed gate 0.02 -> 0.008, allowed at the
   bottom of a ramp.
2. **Vert air.** The generic ramp launch fired on the deck before the vert launch and gave about 1.4 m; it now skips the
   quarter pipe lip. The lip launch is `0.085 + 0.8 x speed`, 0.16..0.26 (about 4 m at the cap), up from 0.05 + 0.5 x
   speed, capped at 0.19.
3. **Coping grind.** X alone snapped to a lip trick, which stops the board for 40 frames. X alone now grinds the coping
   (50-50); the pad picks the lip tricks.
4. **Bada Bing wall.** The level's back scenery was scaled from the old street coordinates and Bada Bing's 6 m wall sat
   across the far quarter pipe; the rope line crossed the near one. Back rows now stand outside the arena wall, the rope
   runs along the side wall.
5. **Dancers.** The three walkers now cross the flat between the ramps at floor level instead of the deck behind the
   coping; touching one still bails.
ROM `glorified_crew.nds` 564,604 B, md5 `4537880218c237b4019576d563acbc9e`, data 56,416/65,536, sections
SKCF,SKPK,SKLV,SKCH,SKLM,ASET,MUSC (the original ten songs). All ten zips repacked and every copy checked by md5.
Seen in DeSmuME on a test build that starts on the Bada Bing level: the manual starts and holds, the skater launches
off the far quarter pipe (4.7 m up), the ramp is clear of the brick wall, and a walker is drawn on the flat.
Not seen: a coping grind in this build, a dancer collision, the handheld.

## 2026-12-11 - Freebuff - Tony Soprano DS: the original music is back

Owner: "the music you put on Tony Soprano is really bad can you put the original music back".
Files changed: `ds/tools/build_soprano.js`, new `ds/tools/tony_soundtrack.musc`,
`ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds`, the nine download zips that carry the DS game and
`releases/NOTAREAL_ROMS.zip`, `ds/docs/TONY_SOPRANO_SKATER_FIXES.md`, this log, `docs/plan/tasks.json` (WP-7.70),
`docs/TASKBOARD.md`, `downloads/README.md`.
Cause: the 10 December build replaced the game's soundtrack with six songs from the studio's composer. They are not the
songs the game played before.
Done:
1. **Original song data.** The MUSC payload of the last build that had the soundtrack (commit `4fb7ca3`, 40,836 B, ten
   songs) is stored as `ds/tools/tony_soundtrack.musc`.
2. **Builder.** `build_soprano.js` attaches that section after the textures and no longer composes songs. A `--music`
   folder of MIDI files still wins when it is present; the editor's Music tab still reaches the ROM through
   `NR.buildDSSkate`.
ROM `glorified_crew.nds` 564,604 B, md5 `3868ea9c5a0db3116c14d047fcf964fc`, data 56,416/65,536, sections
SKCF,SKPK,SKLV,SKCH,SKLM,ASET,MUSC, ten songs read back by a host script. The ROM booted in DeSmuME: the studio logo, the
title scene and the Bada Bing scene draw. All ten zips were repacked and every copy of the ROM checked by md5
(`3868ea9c`); the N64 file is unchanged (2,101,248 B, md5 `5d95c20b`, no music player).
Checks: `node ds/tests/test_skate_pro.js` 24/24, `test_docs`, `test_readme`, `test_fixes`, `test_rom_markers` all pass.
NOT HEARD: the headless emulator has no sound output, so the music was checked as data in the ROM, not by ear. The
handheld is the test.

## 2026-12-11 - Freebuff - ICW: every move is two bodies, and Viper Bros gets its own ending

Owner: "one small thing ... viper bros on icw ... instead of ballerina cappuccina at the end of each level it should be
John Pork doing a money spread and instead of gold coins ... white rocks and long glass cylinder tubes and the eighth
level should be the final level ... the much larger thing ... what the wrestler you play as and your opponent does when
you do each move ... I lost a match playing as Steve to Austin who did a chokehold but on my screen I was on the ground
and Austin was standing with his arms out ... it should look like the actual move ... the controls should work in a way
like I'm playing wrestlemania 2000 for the n64".
Files changed: `ds/icw_source/match.c`, `ds/icw_source/arcade.c`, `ds/artifacts/icw_wrestling/icw_wrestling.nds`, the
nine download zips that carry ICW and `releases/NOTAREAL_ROMS.zip` (ROM plus the source tree), `ds/docs/ICW_FIXES.md`,
this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md`.
Cause of the chokehold: `S_SUB_A` knelt the attacker in front of the rival while `S_SUB_D` laid the rival flat. Every
grapple also animated its two halves on separate timers in each man's own frame, so the victim was never where the move
put him.
Done:
1. **Paired moves.** `pair_frame()` builds the attacker's pose, the victim's pose and the victim's world position from
   one frame anchored on the attacker, for the body slam, DDT, neckbreaker, belly-to-belly suplex and chokeslam. The
   move id is stored on both men when the grapple is decided, so both halves draw the same move and the timings (and so
   the balance) are the old ones.
2. **Submissions.** `hold_frame()` does the same for the arm bar, the leg lock and the sleeper. The sleeper is now a
   forearm under the chin from behind, with the victim on his knees in front of the attacker clawing at the arm.
3. **Cover and tie-up.** A pin is chest on chest, head to head. The tie-up is a collar and elbow for both men, and
   pointing the pad during the lock re-chooses the move out of it.
4. **Pad.** A strikes and chains; B grapples with the direction picking the move; L blocks; R+dir runs; Y pins or
   taunts; X uses the weapon, the cage or the top rope. The on-screen hints list it.
5. **Viper Bros.** Each level ends with John Pork's money spread instead of Ballerina Cappuccina; the pickups are white
   rocks and long glass tubes instead of coins; level 8 is the last level and ends with Viper between two girls in
   bikinis, each doing a money spread, then the cabinet ends the run. Triple T's Carved Quest is untouched.
ROM `icw_wrestling.nds` 1,907,076 B, md5 `5964a74a`, header intact (ARM9 at 16,384, entry `0x02000800`); the artifact and
every ICW copy in every zip were rewritten and checked by md5 (all `5964a74a`), and the release zip also carries the
whole `ds/icw_source` tree. `make` in the ICW tree exits 0 with no `match.c` or `arcade.c` warning.
Checked in DeSmuME here on a `-DMATCH_TEST -DMOVE_TEST` build: the tie-up reads as a tie-up, the body slam lifts a body
horizontally off the mat and lays it out, and the sleeper shows the attacker standing behind with the victim on his knees
under `SLEEPER HOLD LOCKED IN!`. Viper Bros was checked on a `-DARCADE_TEST=1` build that starts on level 8 and lands
near the end: John Pork holds out the money spread at the level end, and the win scene shows Viper between the two
girls under `STAGE 8/8`. That check caught the scene being drawn off screen (world x = pcam instead of the screen
centre); it is fixed. NOT CHECKED: the arm bar, leg lock, DDT, neckbreaker, chokeslam and pin on screen; the handheld;
the feel in the hands.

## 2026-12-10 (late) — Freebuff — Cruisin' the Planet: steering you can hold, and crashes you can see

Owner: "the cruisin the planet game in icw, the steering is very difficult, no crash animations when colliding with cars
or going off track make it more like getaway driver and driving on convenience store 64".
Files changed: `ds/icw_source/arcade.c`, `ds/artifacts/icw_wrestling/icw_wrestling.nds`, the seven download zips that
carry ICW and `releases/NOTAREAL_ROMS.zip` (the ROM and the copy of `arcade.c` inside it), `ds/docs/ICW_FIXES.md`,
this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md`.
Cause of the steering: the old code moved the car 0.09 m a frame at top speed (about 5.5 m/s), while the road's own
centre swings at up to 0.15 m a frame (about 9.4 m/s), so a fast bend asked for more sideways speed than the car had.
The nose also pointed away from the turn. A traffic hit only cut the speed to 35% with "BUMP!", the roadside only
halved the top speed, and nothing rolled, spun or recovered.
Done:
1. **Handling.** Steering is a sideways speed now: 5 m/s at a crawl, 9 m/s at 165 km/h, eased over about four frames. The
   road's own sideways rate is added to the command, so a bend is a small correction. With the D-pad released the car
   returns to its lane by itself. The road's wander is halved and the nose points into the turn.
2. **Crashes.** A sideways rail hit, or ramming a slower car, wrecks the car: spin, roll, hop, slide, sparks and dust,
   camera shake, body damage and a `WRECKED!` / `TOTALED!` / `OFF THE TRACK!` message. After 1.1 to 2.2 s the car is set
   back on the road with the engine stalled (`HOLD A TO GO`; holding A catches it sooner). A shallow rail touch scrapes
   and throws sparks; a light traffic touch is still a bump.
3. **A readout for tuning.** `-DCRUISE_PROBE` prints the offset from the road centre, the sideways speed, the wreck timer
   and the damage under the HUD. It is off in the shipped build.
ROM `icw_wrestling.nds` 1,899,908 B, md5 `2931958a`, NDS header intact (ARM9 at 16,384, entry `0x02000800`); the artifact
and every ICW copy in every zip were rewritten and checked by md5 (all `2931958a`), and the release zip also carries this
`arcade.c` (md5 `4c4fa88c`).
Checked in DeSmuME here, with a build made `-DARCADE_TEST=4 -DCRUISE_PROBE` that boots straight into the cabinet: hands
off the pad at 175 km/h the car holds its lane (offset 0.02 m); a 35-frame left tap at about 100 km/h moves it 3.3 m and
it is back to 0.8 m 40 frames later with no wreck; holding right at speed reaches the guard rail, shows `OFF THE TRACK!`
and the car tumbles onto its side before rejoining the road with `HOLD A TO GO`; ramming traffic shows `TOTALED!` with
the same tumble; three crashes raise `DMG` to 2. `make` in the ICW tree exits 0 with no `arcade.c` warning.
Not checked: the handheld, the feel in the hands, and the HUD text at that screen size.

## 2026-12-10 (night) — Freebuff — Tony Soprano Pro Skater DS: the soundtrack is back

Owner: "it seems like the music got taken off of Tony Soprano so can you add music to the game".
Files changed: `ds/kit/nrmidi.js`, `ds/kit/nrkit.js`, `ds/tools/build_soprano.js`,
`ds/engine/skate3d/source/theme.c`, `ds/engine/skate3d/source/skate3d.c`, the DS and N64 ROMs and their artifacts,
the eight download zips and `releases/NOTAREAL_ROMS.zip`, the packaged studio page and desktop program,
`ds/docs/TONY_SOPRANO_SKATER_FIXES.md`, this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md`.
Cause: the songs were never in the engine. `ds/tools/build_soprano.js` reads MIDI files from `ds/examples/tony_music/`
(a git-ignored folder) and attaches them as the ROM's MUSC section. With no folder the builder printed `music: skipped`
and wrote a ROM with no MUSC, so the game had nothing to play. The skate rebuild of earlier today took that path.
Done:
1. **Songs without MIDI files.** `ds/kit/nrmidi.js` gains `M.fromSong` (a song from the studio's composer,
   `kit/nrmusic.js`: a style preset plus a seed) and `M.muscFromSongs` (a list of them to a MUSC section). Kit tracks
   become kick/snare/hat/clap, the bass track the bass voice, the top melodic track the lead and the rest the pad
   voices, at the composer's own tempo. No note data is copied from any record.
2. **A soundtrack in the builder.** With no MIDI folder, `build_soprano.js` now composes six original songs: `metal_doom`
   on the title, `vapor_sunset` in the menu, and `metal_gallop`, `cloud_purple`, `world_latin`, `world_reggae` as the
   level soundtrack, in that order.
3. **The editor's Music tab now reaches the DS skate ROM.** `NR.buildDSSkate` attaches the project's songs as MUSC. If
   they do not fit the 64 KB data block it drops songs from the end and warns instead of failing the build.
4. **A short soundtrack cannot fall silent.** `theme.c` `mus_play` wraps a song number past the end, and `skate3d.c`
   plays from song 0 when a game has fewer than three songs (title and menu used to take songs 0 and 1).
One more thing found on the way: the shipped N64 file was a plain copy of the engine template (same md5 as
`ds/engine/skate64/nr_skate64_n64.z64`, no patched title, no game-data block). It is now a real patched build of the same
project: 2,101,248 B, md5 `5d95c20b`, sections SKCF,SKPK,SKLV,SKCH,SKLM. Its game code is unchanged; the engine reads
the same campaign data the DS build uses.
Sizes: DS `glorified_crew.nds` 564,604 B md5 `810c02d1`, data 21,568/65,536, sections SKCF,SKPK,SKLV,SKCH,SKLM,MUSC,ASET,
MUSC holds six songs (5,996 B; 11 to 29 s each, drums, bass, lead and pad). N64 `glorified_crew.z64` 2,101,248 B md5
`5d95c20b`: its engine has no music player, so the builder no longer puts songs in its data block. Every zip that carries
both files was repacked, and every copy inside every zip was checked by md5.
Checked: `node ds/tools/build_soprano.js` verify ok for both ROMs; a host read of the DS ROM's NRGDATA1 block finds the
MUSC section and decodes all six songs (event counts, frames, first events); `make` in `ds/engine/skate3d` exit 0;
`test_skate_pro` 24/24, `test_skate_levels` 45/45, `test_skate_thps` 32/32, `test_docs` 86/0, `test_kit` 50/50,
`test_readme` 7/7, `test_fixes` 25/25, `test_rom_markers` 34/34, `test_build_stamp` 14/14 (the studio page and the
desktop program were rebuilt for it).
Not checked: played, and the music heard. No DS emulator runs here, so the songs were checked as data in the ROM, not by
ear. The N64 game has no music player and was not given one. On the handheld: the title, the menu and every level should
play music, and a level song should follow the next one when it ends.

## 2026-12-10 (later still) — Freebuff — Skate: ramp launch, the coping grind and manuals

Owner, after playing the new build: "the boat ramp still pushes you forward towards the center of the map instead of
going up in the air to do a trick", "it's still easy to get stuck on the vert ramp grinding", and "I'm still unable to do
a manual or nose manual ... it should be forward and backward to do one and backward and forward to do the other or up
and down on the directional pad".
Files changed: `ds/engine/skate3d/source/skate3d.c`, `ds/engine/skate64/source/skate64.c`,
`ds/engine/skate64/n64/hal_n64.c`, both ROMs and their artifacts, the eight download zips and `releases/NOTAREAL_ROMS.zip`,
`ds/docs/TONY_SOPRANO_SKATER_FIXES.md`, this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md`.
Done:
1. **A ramp lifts you up.** The DS launch kept the full run-up on the flat and added a small `vy`, so a ramp carried the
   board low across the park towards the middle. `vy` now takes more of the slope and speed, a kicker wedge uses its own
   `XWedge.lv` launch value, every lip rises at least 0.14 (about 0.9 m of air at the default gravity 0.011), and the
   launch trims `spd` to 0.88 so the push becomes height. The drop-off pop is 0.06 + 0.3 x speed instead of 0.04 + 0.2.
   The N64 ramp launch has the same floor and cap, and trims `spd` to 0.9. The quarter-pipe launch is unchanged: it was
   tuned earlier and the owner has not reported it since.
2. **A held X no longer sticks you on the vert coping.** `cope_catch` took the held keys, so holding X re-grabbed the
   coping after every drop-in and every 40-frame lip stall: the board stalled again and again. It now takes a separate
   key set and the air call passes `kd` (a fresh press); the lip launch still passes the held set, because rolling up to
   the lip and holding X to grind is a deliberate move. The N64 lip launch also tests `kd` instead of `kh` for the same
   reason.
3. **The manual chain is wider.** DS: the window goes from 14 to 36 frames, the speed gate from 0.04 to 0.02, and the
   second direction counts while it is still held, not only on its press edge, so a slow D-pad can make the move. N64:
   the D-pad now also starts a manual (UP then DOWN, nose DOWN then UP) through two new key bits that only the D-pad sets
   (`h.d_up`/`h.d_down`; the stick shares KEY_UP/KEY_DOWN and must not start one). C-down + up/down still works, and the
   pause page names both.
Sizes: DS `glorified_crew.nds` 564,604 B md5 `fe655808`; N64 `glorified_crew.z64` 2,101,248 B md5 `bd6ea941`. Both zips
that carry each file were repacked, and every copy inside every zip was checked by md5.
Checked: `make` exit 0 for both engines, no new warnings; `test_skate_thps` 32/32 against the real N64 `step()`,
`test_skate_pro` 24/24, `test_skate_levels` 44/44 (its "template ROM is not older than its source" check passes after
this rebuild), `test_skate_levels` also confirms the DS source still keeps the ramp and lip rules it guards.
Not checked: played. No DS emulator and no N64 emulator here, so the feel of the ramp, the coping and the manual is
unseen. To check on the handheld: a ramp should give a real air, X on the coping should travel and drop in, D-pad up then
down should start a manual (down then up a nose manual) in both games.

## 2026-12-10 (later) — Freebuff — The owner played the 9 December ICW

Owner: "we've gone back a step, john pork is missing from the triple t game cruisin the planet still isnt fixed".
Checked first, because both reports are about code that is in the shipped ROM:
1. **John Pork.** The compiled boss table in `icw_wrestling.nds` (1,895,812 B, md5 `22384228`) gives John Pork on
   stages 4, 8, 12 and 16. Read from the ELF at `/tmp/icw/rom/build/icw.elf`: `gen_level` tests `1 << n` against
   `0x8888` (bits 3, 7, 11 and 15) and stores kind 2 with the cage; stage 6 stores kind 3 and stage 7 kind 4. A PC copy
   of the same `gen_level` prints stage 4 kind 2 hp 22 cage 1, stage 6 kind 3, stage 7 kind 4, stage 16 kind 2 hp 70.
2. **The racing cars.** `cbox()` scales x, y and z by `CS` and `box()` scales by `SC`, so a car is 4.5 m long and the
   camera sits 1.9 car lengths behind the player's car. The 3.3x tall cars are not in this build.
Cause: the two 9 December packs in `downloads/` still carried ICW 1,863,044 B, md5 `8613e64e`. That file has no
`JOHN PORK`, `BOSS 6` or `BOSS 7` string and the old cars, so it is the build the owner played. The owner then
said the 6 and the 7 were missing too, which matches the same file.
Done: both 9 December packs now carry the 10 December ICW, with a note at the top of their `README.txt`; the downloads
page now says how to tell the two files apart by size.
Not checked: played. No DS emulator here, so the stage table and the car scale come from the binary and a PC copy of the
code, not from a screen.

## 2026-12-10 (latest) — Freebuff — Story mode: each chapter's match is harder than the last

Owner: "in the story mode for each character matches should start easy and gradually get harder toward the end of the
storyline".
Files changed: `ds/icw_source/match.c`, `ds/icw_source/main.c`, `ds/icw_source/icw.h`, `ds/icw_source/story.c` (now
   tracked here), `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `ds/docs/ICW_FIXES.md` section 29, this log,
   `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md` and the zips.
Done:
1. **A rating for each story match.** `match.c` now has `int match_level` (0..7). The story engine sets it to the chapter
   index before each story match and back to -1 after it, so a second match in the same chapter is one step higher. -1 is
   the SINGLE MATCH button, and it keeps the old balance: level 3, the middle of the curve, so free play does not change.
2. **What the rating changes, all on the rival.** Damage dealt 85% in chapter 1 to 120% in chapter 8. The cover gate goes
   from 20% of the player's health to 55%, and the chance to take that cover from 12% to 54%. The rival blocks one attack
   in 12 early and one in 5 late, swings 1 time in 100 idle frames early and 4 late, and waits 85 frames between moves
   early and 50 late. He starts a chapter match with 10 momentum (chapter 1) to 59 (chapter 8), against a flat 30 before.
   When the player covers him, his own kick-out clock gets the rating x 3 extra frames.
3. **The story side.** In `story.c` the OP_MATCH case sets `match_level = story_chapter + story_match_no` and clears it
   after the bell; `story_run()` resets it on entry. `main.c` clears it in `start_match()` for a one-off match.
Checked: `make` exit 0 in `/tmp/icw/rom`, no new warnings (`match.c` and `story.c` compiled clean; the old warnings in
   `motion.c` and `arcade.c` are unchanged). ROM 1,895,812 B, md5 `22384228`; the artifact, `releases/NOTAREAL_ROMS.zip`
   and the five download zips that carry ICW hold the same file; `match.c` and `story.c` inside the release zip match the
   repo copies. `test_fixes`, `test_rom_markers`, `test_build_stamp`, `test_docs` and `test_readme` pass.
Not checked: played. There is still no DS emulator here, so no chapter match was wrestled. The difficulty table in
   section 29 comes from the formula in the source, not from a match on a screen. Next task: play chapter 1 and
   chapter 8 of one story and compare them.

## 2026-12-10 — Freebuff — Wrestling: matches last minutes, and a pin is a fight

Owner: "the wrestler cpu will hit you with one or 2 moves and pin you with ease, a wrestling match is supposed to take
longer, research how 3d wrestling games function and make this more like a real wrestling game".
Files changed: `ds/icw_source/match.c`, `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `ds/docs/ICW_FIXES.md`
section 28, this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md` and the zips.
Research: the AKI engine (WWF No Mercy, WrestleMania 2000, WCW/nWo Revenge), which the decomp files and the manuals
document [pins_and_holds.md, damage_and_spirit.md, ai.md in and0p/aki_n64_decomp]. Copied the parts a small engine can
use: damage is spread over about 25 moves; health below full makes the pin escape clock longer; momentum decides the rest;
a pin is a race between that clock and the referee's 3 count; a man at full momentum can always kick out at 2.9; and the
CPU only covers a man who looks beaten.
Done, in `match.c`:
1. **Pin escape clock.** `try_pin()` now sets `pin_esc` frames from `60 + pinner.spirit/3 + 25 (finisher ready) +
   4 x pins already taken + (100 - health) x 1.4 - defender.spirit x 0.6 - recent damage x 1.5`, minimum 25; capped to 145
   when the defender has spirit 90+. `update_pin()` runs the clock down one frame per frame, and every A/B press by the
   player takes 8 frames off it (12 during the last count). The referee counts as before (50 frames per count, 3 counts at
   frame 138). The old rule (kick out if health > 60 / > 35 / 12) is gone.
   The table: health 100 kicks out at frame 37 (no count), 80 at 65 (1 count), 60 at 93 and 40 at 121 (2 count), 30 at 135
   (2.9, a near fall), 20 at 149 and 10 at 163 (pinned). A pinner with a full meter and a finisher wins at health 30; a
   defender at full momentum cannot be pinned unless his health is very low.
2. **Damage pace.** `hurt()` now lands 60% of the listed damage, so a match is about 25 moves, not ten. A hit also lowers
   the health the man can win back by a quarter of the damage (never below 64), and a man who is losing gains momentum
   faster (2 a hit below half health, 1 above). Standing wrestlers win 1 health back every 3 s, up to that cap.
3. **Momentum drift.** Every 2 s spirit drifts toward 50 (+3 below 31, +2 below 50, -1 above), so a beaten player still
   gets a comeback, as in the AKI games.
4. **A CPU that covers like a wrestler.** It only pins when the rival's health is under 35, or under 60 with a 30%
   chance, and only goes for a submission under 40 (was 70), so it builds the match instead of hunting the first pin.
5. **Teaching.** The message box now says "MASH A + B TO KICK OUT!" when the player is pinned, and the down-rival hint
   says "Y: PIN WHEN HE IS WORN" and "Y: PIN HIM NOW" below 35 health.
Checked: `make` exit 0 with no new warnings. ROM 1,894,788 B, md5 `dd79d363`, artifact and the six zips match, `match.c`
inside `releases/NOTAREAL_ROMS.zip` matches the repo copy. A node copy of the exact formula prints the count table above.
`test_fixes` 25, `test_rom_markers` 34, `test_build_stamp` 14, `test_docs` 86, `test_readme` 7, all 0 failed.
Not checked: played. No DS emulator here, so no match was wrestled; the numbers are from the formula and the build, not
from a match on a screen.
Next task: play a singles match and time it; the target is 4-6 minutes with 2 counts in the middle.

## 2026-12-10 (latest) — Freebuff — Triple T's Quest: a shot minion no longer ends the stage, the 6 and 7 get bodies, the 7 reads as a 7

Owner: "a problem with triple t's quest is it now launches the next level anytime you shoot an enemy down, also the 6 and 7 should have arms and legs, also the six is throwing 1s instead of 7s make it clearer".
Files changed: `ds/icw_source/arcade.c`, `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `ds/docs/ICW_FIXES.md` section 27,
this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md` and the zips.
Done:
1. **The stage jump.** The kill branch ended with `if (shooter || e->kind) { plevel++; gen_level(plevel); return 1; }`. In
   shooter mode that is true for every enemy, so one shot ladle minion skipped the whole stage, and stage 16 could be lost
   on the first minion. It is now `if (e->kind)`: only a boss ends a stage. A shot minion is 100 points and nothing else.
   The other two ways on (the Ballerina flag on the walker stages, and John Pork's run-away beat on 4/8/12 after his scene)
   are unchanged.
2. **Arms and legs.** `number_boss()` drew only the digit on a dark slab. It now draws two legs with boots under the
   digit and two arms out from its sides with white gloves, and it bobs as one body. Scale 1.2 instead of 1.45 so the
   whole figure stays about 3 m tall like the other bosses.
3. **The 7 read as a 1.** In a seven-segment digit a 7 is a top bar over a right-hand column, which is a 1 with a roof.
   `seg_digit()` now adds a four-block diagonal stem to every 7, so the shape is the usual 7. The thrown numbers were also
   tiny (0.22 scale, about 2 pixels on the DS); they are now 0.5 scale on a dark plate, wide enough to read, and the 6 still
   throws 7s and the 7 still throws 6s.
Checked: `make` exit 0 in `/tmp/icw/rom` (two warnings that were already there: a memcpy bounds note at line 735 and a
   misleading indentation at line 1360, both away from this change). ROM 1,894,788 B, md5 `38e25b6f`, artifact and the six
   zips match, `arcade.c` inside `releases/NOTAREAL_ROMS.zip` matches the repo copy. `test_fixes` 25, `test_rom_markers` 34,
   `test_build_stamp` 14, `test_docs` 86, `test_readme` 7, all 0 failed.
Not checked: played. No DS emulator here, so no boss was shot, no stage was finished and no number was seen on a screen. The
   stage rule and the new art were read in the source and compiled only.
Next task: play stage 6 and 7 and shoot the boss; shoot a minion and see that the stage stays.

## 2026-12-10 (latest) — Freebuff — Skate: the vert grind sticks, and the air has no combos

Owner: "you still get stuck grinding vert ramps and still cant do airborne combos on jabroni hawk or tony soprano fix it".
Files changed: `ds/icw_source/house.c` (Jabroni Hawk), `ds/engine/skate3d/source/skate3d.c` (Tony on DS),
`ds/engine/skate64/source/skate64.c` (Tony on N64), `ds/tests/skate64_rules.c` (two new checks),
`ds/artifacts/icw_wrestling/icw_wrestling.nds`, `ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds` and `.z64`,
`ds/docs/ICW_FIXES.md` section 26, `ds/docs/TONY_SOPRANO_SKATER_FIXES.md`, this log, `docs/plan/tasks.json`,
`docs/TASKBOARD.md`, `downloads/README.md` and the zips.
Done: three causes, one for each site.
1. Jabroni Hawk turned **every** coping catch into a lip trick (axle stall and the rest), and a lip trick is a stall:
   `gpos` stops, `spd` goes to 0 and the only way off is B or 75 frames. On the ramp that is a dead stop on the coping.
   It now copies Tony DS: the coping is a lip stall only when it is caught out of a vert air (`int lip = vert;`), and a
   coping taken from the ramp or the deck is an ordinary grind that travels along it (50-50, nosegrind, 5-0, ...).
2. Holding X after a lip drop-in grabbed the coping again on the very next frame (cope_catch only needs X held and is
   within 10 cm), so the skater dropped in and stuck again, over and over. A 20-frame `still_t` lockout now follows every
   drop-in on DS and in Jabroni, and a lip also drops in on X, not only on B/75 frames (40 frames now).
3. On N64 Tony the air flip would not fire again until the board had almost stopped turning (`fabsf(bs) < 1`, about 55
   frames), so one flip per air was the hard limit and a double or a flip + grab chain was impossible. B now flips again
   after 4 frames and adds its 360 to the board, so DOUBLE and TRIPLE flips and flip-then-grab combos work; the landing
   still bails a board that is not round (|bs| > 80). The N64 lip stall also drops in on Z or after 40 frames, not 120.
Checked: `test_skate_thps` 32/32 with two new checks ("a second flip in the same air is a DOUBLE", "Z drops back in from
   the lip") run on the PC against the real `skate64.c`; `test_skate_pro` 24, `test_skate_levels` 45, `test_fixes` 25,
   `test_rom_markers` 34, `test_build_stamp` 14, `test_docs` 86, `test_readme` 7, all 0 failed. Three ROMs rebuilt:
   ICW 1,893,764 B md5 `b9df6599`; Tony DS 563,580 B md5 `4d02bd4a`; Tony N64 2,101,248 B md5 `368b1969`, N64 compat scan
   PASS. All six zips carry the new files.
Not checked: played. No DS emulator here and the N64 core cannot run here, so no grind and no air combo was seen on a
screen; the air rules were checked in the host test only.
Next task: play Jabroni Hawk and Tony on the handheld, grind the coping both directions and land a double flip.

## 2026-12-10 (latest) — Freebuff — ICW: Triple T's Carved Quest gets its story

Owner: "the princess we will rename ballerina cappuccina she will be locked in a cage on levels 4,8,12,16, when you beat
the boss on those levels he grabs her cage and pulls it away, then the screen says he took her to another castle but on
those levels the boss will instead be john pork ... on level 16 he will be 3 times harder to kill and his fight will be
divided in 3 acts ... on level six the boss will be a big number 6 that throws little number 7s, on level 7 the boss will
be a big number 7 that throws little number 6s ... if he kills you he does money spread animation".
Files changed: `ds/icw_source/arcade.c` (the Carved Quest platformer: bosses, the cage, the beats, the ending),
`ds/icw_source/rooms.c` (the toy table's princess has the new name), `ds/artifacts/icw_wrestling/icw_wrestling.nds`,
`ds/docs/ICW_FIXES.md` section 25, this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md` and the
zips.
Done: the princess is Ballerina Cappuccina. Stages 4, 8 and 12 put John Pork in the flat arena with her cage behind him;
when his health runs out he stays alive, pulls the cage off screen and two lines say JOHN PORK TOOK HER / TO ANOTHER
CASTLE, then the next stage starts. Stage 6's boss is a big 6 that throws little 7s, stage 7's is a big 7 that throws
little 6s, and every other stage keeps Barone Brodo. Stage 16 is John Pork three times over: 70 HP an act (210 in all),
ACT n/3 on the HUD, and between the acts he punches the ground and three regular men fall out of the sky - the next act
takes no damage until you shoot or stomp all three. After act 3 he vanishes, leaves a key, Triple T walks to the key and
then to the cage, the bars open and TRIPLE T AND BALLERINA CAPPUCCINA / LIVED HAPPILY EVER AFTER ends the run. He shoots
like the other bosses, and if his shot takes your last life he fans a fistful of cash over you before the game over.
Art: the owner's three John Pork sheets (running and gunning, ground punch, money spread) landed on `main` in commit
`1c17ef5`. All of the platformer art is still built from coloured quads, so the drawn John Pork follows the sheets: pink
pig head with the big round snout, blue denim jacket open over a white shirt, brown cargo pants and boots, a pistol in
his hand, a fist to the ground for the punch and a fan of green notes in both hands for the money spread.
Not finished: not played. No DS emulator here (no libGL, no py-desmume), so no stage was seen on a screen.
Commands and results: `make` in `/tmp/icw/rom` exits 0; `icw_wrestling.nds` 1,893,764 B, md5 `22f83076`; the ROM holds
BALLERINA CAPPUCCINA, JOHN PORK, TO ANOTHER CASTLE and LIVED HAPPILY EVER AFTER, and no PIROUETTA string; the artifact
and the five zips carry that md5; `test_fixes`, `test_rom_markers`, `test_build_stamp`, `test_docs` and `test_readme`
pass. NOT PLAYED.
Next task: play stage 4 and stage 16 on the handheld, then send the John Pork images.

## 2026-12-10 (latest) — Freebuff — ICW: moves, Jabroni Hawk, the mini games, Viper's hair

Owner, playing on the RG DS Plus: "each wrestling move should have an animation relevant to what the move is, currently
the wrestlers just flail around in mechanical way that makes the game unplayable"; "on jabroni hawk, the floating N and i
seem to be missing, grinding the rail still doesnt work right, and airborne flips and tricks, it needs fixed"; "the mini
games need some work"; "vipers hair got cut off on top and is a little sideways".
Files changed: `ds/icw_source/motion.c`, `motion.h`, `match.c`, `house.c`, `arcade.c`, `tools/gen_faces_photo.py`,
`ds/docs/icw_portraits_preview.png`, `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `ds/docs/ICW_FIXES.md` section 24,
this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md`, `releases/NOTAREAL_ROMS.zip` (ROM, the five
changed sources, `por_python.bin`, the face tool) and the four 2026-12-10 download zips.
Done: the flail came from the motion layer, not the pose lists - attack poses were chased by soft springs and every blow
added a large random kick to all twelve limb joints. Attack classes now track their keypose 2.6x stiffer with no
overshoot, the random kick is about 40% of what it was, each move has its own wind-up/contact/follow-through list, and
the victim sells where the blow landed. Jabroni Hawk: the N and I hung at 4.5 m, above any pumped vert air, and now hang
at 3.1 m with a 2.4 m pickup radius; the grind snap window is wider, a standstill lock-on sets a minimum rail speed and
the ride has a speed floor; the air flip turns faster, the trick window opens sooner and the landing tolerance is 42/70
degrees. Mini games: the Cruisin' the Planet cars were 3.3x too tall (y was left in metres) and the player's car sat on
the camera - both fixed, and air hockey resets both mallets each round. Viper: his style was `bald`, so his photo hair
ended in a straight line; he is `short` now, in his own hair colour, with the crown lifted and the photo's hair repainted
in the drawn texture.
Not finished: not played. No DS emulator here, so the moves, the letters, the grind, the air, the cars and the hair were
not seen on a screen.
Commands and results: `make` in `/tmp/icw/arm7` and `/tmp/icw/rom` exit 0; `icw_wrestling.nds` 1,886,596 B, md5
`7a66eefc`, header entry `0x02000800`, `por_python.bin` found inside the ROM; the artifact and all five zips carry that
md5; `test_fixes` 25/25, `test_rom_markers` 34/34, `test_build_stamp` 14/14. NOT PLAYED.
Next task: play a match on the handheld and look at a punch, a kick, a suplex and a chair swing; then Jabroni Hawk's N
and I, a rail grind and a flip.

## 2026-12-10 (latest) — Freebuff — Bmac Goes to War: the crash when a game starts

Owner, after the new walk build: "bmac goes to war crashes when i go to play it".
Cause: the 13:48 build was made with a libdragon installed on this machine without the kit's patch. Two things followed.
GCC inlined 12-byte struct copies as LDL/LDR/SDL/SDR in game code (h_keys copied libdragon's packed `joypad_inputs_t`
once a frame; game_tick copied its two V3s), and libdragon's own joypad and EEPROM code was built without `-mmemcpy`.
The ARM64 recompiler in the stock RG DS Plus ParaLLEl N64 core breaks on those unaligned instructions, so the game dies
as play starts; the same file plays in an x86 core.
Files changed: `ds/engine/bmac64/n64/hal_n64.c` (the stick is kept as two ints instead of a copy of the packed struct),
`n64/notareal.mk` (`-mmemcpy` for game code), `nr_bmac64.z64`, `releases/NOTAREAL_ROMS.zip`, the four 2026-12-10
download zips, `ds/docs/BMAC64_ENGINE_GUIDE.md` section 13, this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`.
Done: libdragon rebuilt from source with `n64/libdragon_compat.patch` (it sets `-mmemcpy` and turns the EMUX probe off)
and installed into the toolchain; `n64/compat_scan.py` went from FAIL (148 problems) to PASS. What is left of the
unaligned instructions is only in the exception dump, printf's float code and the decompressors this ROM never runs.
Checked: compat scan PASS; `test_bmac_n64` 4/4; the cartridge booted here in the headless ParaLLEl N64 core
(`ds/tools/emurun.py`, `n64/armrig_fe.c`): title, menu, briefing and 2,400 frames of Mission 1 (Cinder Row) with the
stick, the trigger and a strafe. Before the fix the same file also ran 30,000 frames of random pad input in that core,
so no bug is visible on x86 — the device is the only place the ARM64 recompiler runs.
Commands and results: `make` in `ds/engine/bmac64/n64` exit 0; `nr_bmac64.z64` 2,101,248 B, md5 `787a8888`; the
release zip and all four download zips carry that md5.
NOT PLAYED ON THE RG DS PLUS.
Next task: start a mission on the handheld and say if it plays to the end of Area 1.

## 2026-12-10 (latest) — Freebuff — ICW: the faces on drawn heads

Owner, on the drawn cards: "take these faces put them on a real human head or ... a cartoon ... it just needs to look
like a portrait with these faces on them not something you redraw"
Files changed: `tools/gen_faces_photo.py` and its mirror `ds/icw_source/tools/gen_faces_photo.py` (a new `portrait()`),
`ds/docs/icw_portraits_preview.png`, `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `ds/docs/ICW_FIXES.md` section 23,
this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md`, `releases/NOTAREAL_ROMS.zip` and the four
2026-12-10 download zips.
Done: the tile is now a portrait. The face is the person's own face taken from the wrap photo (wrap units u 20..46,
v 11..52 - the eye line the wrap is built around) and pasted onto a drawn head: jaw and chin, ears, neck in the chin's
shadow, shoulders in the wrestler's shirt, a dark studio backdrop, and hair drawn behind and over the top in the
wrestler's own colour (long, pony, mullet, bun, short, curly, bald) with a sheen. The face is feathered into the head and
lit the same way, so it is not a patch, and nothing on the face is redrawn. One LANCZOS shrink from 368x368 to 46x46.
Only `data/por_*.bin` changed; each `data/fc_*.bin` head is byte for byte the same.
Not finished: not played. No DS emulator here, so the picker was not seen on a screen. Cliff, the ref, Heather and Dex
have no photo of their own and use a made-up face from the others.
Commands and results: `make` in `/tmp/icw/arm7` and `/tmp/icw/rom` exit 0; `icw_wrestling.nds` 1,882,500 B, md5
`e0a73ec3`, header entry 0x02000800; the new `por_*.bin` bytes are in the ROM; the five zips and the artifact all carry
`e0a73ec3`. All fifteen tiles decoded from `por_*.bin` and looked at as one sheet and again at 3x on a dark card.
NOT PLAYED.
Next task: open CHOOSE YOUR WRESTLER on the RG DS Plus and look at the picker.

## 2026-12-10 — Freebuff — ICW: portrait cards on the picker

Owner, after the last try: "that's not a real portrait of a person's face, doesn't extend beyond their cheeks - do you
know what a portrait looks like"
Files changed: `tools/gen_faces_photo.py` and its mirror `ds/icw_source/tools/gen_faces_photo.py` (a `portrait()` that
draws a head-and-shoulders card), `ds/docs/icw_portraits_preview.png`, `ds/artifacts/icw_wrestling/icw_wrestling.nds`,
`ds/docs/ICW_FIXES.md` section 22, this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md`,
`releases/NOTAREAL_ROMS.zip` and the three 2026-12-10 download zips.
Cause: the pictures in `refs/photos` are face wraps - a flat face printed on flat skin - with no hair, ears, neck,
shoulders or background, so any crop cut from them runs skin off every edge (and Michelle and Rebecca have a visible
paste seam). A photographic portrait cannot come from them.
Done: the tile is now a drawn portrait card - soft dark backdrop, shoulders and neck in the wrestler's skin tone, and
the head cut from the 128x128 wrap with a blurred ellipse so it is a head and not a slab. All fifteen use it. The head
textures did not change again; only `data/por_*.bin`.
Not finished: not played, and not photographic. A real photo on the tile needs one normal head-and-shoulders photo per
person, like `austin_portrait.jpg` or `rebecca_apron.jpg`.
Commands and results: `make` in `/tmp/icw/rom` exit 0, no warnings; `icw_wrestling.nds` 1,882,500 B, md5 `3e5cce4a`.
All fifteen cards decoded and looked at as one sheet. NOT PLAYED.
Next task: open CHOOSE YOUR WRESTLER and look at the cards, then send normal portrait photos if they should be real.

## 2026-12-10 — Freebuff — ICW: real photo portraits on the picker

Owner: "on the menu screen where you choose a wrestler can you make portraits of the wrestlers with the faces instead of
the 3D face skin being the image"
Files changed: `tools/gen_faces_photo.py` (a `portrait()` maker that cuts the photo itself), the mirrored
`ds/icw_source/tools/gen_faces_photo.py`, `ds/docs/icw_portraits_preview.png` (new picture),
`ds/artifacts/icw_wrestling/icw_wrestling.nds`, `ds/docs/ICW_FIXES.md` section 21, this log, `docs/plan/tasks.json`,
`docs/TASKBOARD.md`, `downloads/README.md`, `releases/NOTAREAL_ROMS.zip` and the three 2026-12-10 download zips.
Done: the 46x46 menu picture used to be a squashed crop of the curved head texture. It is now a square head shot cut
from the wrestler's own photo, sized by the same eye centres that place the head wrap. Only `data/por_*.bin` changed; all
`data/fc_*.bin` heads are identical. The four faces with no photo keep the old crop.
Not finished: not played. No DS emulator here, so the new portraits were not seen on the picker or in the HUD.
Commands and results: `make` in `/tmp/icw/rom` exit 0, no warnings; `icw_wrestling.nds` 1,882,500 B, md5 `4618f76e`.
The fifteen 46x46 pictures were decoded and looked at as one sheet. NOT PLAYED.
Next task: open CHOOSE YOUR WRESTLER on the RG DS Plus and look at the portraits.

## 2026-12-10 — Freebuff — ICW: the Thief's mask photo, and full names on the picker

Owner: "I added an image for the face wrap of the thief to make it more realistic and in the menu I wanted to show the
whole name so you may have to make the letters smaller when picking a wrestler it cuts off the ends of the names"
Files changed: `tools/gen_faces_photo.py` (a `thief` entry with his measured eye centres, and the `SKIN_VIPER` rename
kept), `ds/icw_source/cast.c` (`fc_thief_bin` + `por_thief_bin` for the Thief, a blank head for anyone without a
picture, the full name in `pick_cast()`), `ds/icw_source/ui.c` (`draw_text_fit()`), `ds/icw_source/icw.h`,
`ds/icw_source/tools/gen_faces_photo.py` (new mirror), `ds/docs/icw_thief_face_preview.png` and
`ds/docs/icw_thief_portrait_preview.png` (new pictures), `ds/artifacts/icw_wrestling/icw_wrestling.nds`,
`ds/docs/ICW_FIXES.md` section 20, this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md`,
`releases/NOTAREAL_ROMS.zip` and the three 2026-12-10 download zips.
Done: the Thief's head and menu picture come from the white-mask photo, cut with the same eye-based wrap as the other
photos; the fourteen other wraps did not change. The wrestler picker now shows the whole name, squeezed sideways when it
is wider than the tile, instead of cutting the end off.
Not finished: not played. No DS emulator here, so the face on the model and the names on the picker were not seen on a
screen.
Commands and results: `make` in `/tmp/icw/rom` exit 0 with no warnings in the changed files; `icw_wrestling.nds`
1,882,500 B, md5 `e0016704`. NOT PLAYED.
Next task: play a match as the Thief and look at his face, then open CHOOSE YOUR WRESTLER and read every name.

## 2026-12-10 — Freebuff — ICW: your own nickname, a taunt each, Rumble Royale

Owner: "in the Creator character allow users to create their own nickname, with a keyboard on the touch screen
allowing them to type it. and every playable wrestler should have their own unique taunt with different movements for
each. replace the best two out of three falls with Rumble Royale match where every 60 seconds a new wrestler comes to
the ring and to eliminate a wrestler you have to throw them out of the ring"
Files changed: `ds/icw_source/caw.c` (the NICKNAME row, a tap on any row opens its editor, guards on the empty rows),
`ds/icw_source/ui.c` (the touch keyboard: four key rows, SPACE, DEL, OK), `ds/icw_source/match.c` (`taunt_pose()`, the
four-man ring, `rope_near()`, `toss_out()`, `walk_in()`, the rumble entrants and the HUD bars), `ds/icw_source/icw.h`
(`MT_FALLS` is now `MT_RUMBLE`), `ds/icw_source/main.c` (the match menu text),
`ds/artifacts/icw_wrestling/icw_wrestling.nds`, `ds/docs/ICW_FIXES.md` section 19, this log, `docs/plan/tasks.json`,
`docs/TASKBOARD.md`, `downloads/README.md`, `releases/NOTAREAL_ROMS.zip` and the three 2026-12-10 download zips.
Done: the creator types a nickname on a touch keyboard; each wrestler has his or her own taunt motion, used in the
taunt, the win and the entrance; the two out of three falls is now Rumble Royale - four men in the ring, a new man
every 60 seconds, no pinfalls, and a grapple near the ropes throws the rival over the top rope to the floor.
Not finished: not played. No DS emulator here, so the keyboard, the taunts and the rumble were not seen on a screen.
Commands and results: `make` in `/tmp/icw/arm7` exit 0, then `/tmp/icw/rom` exit 0 with no warnings in the changed
files; `icw_wrestling.nds` 1,874,308 B, md5 `5736b41c`. NOT PLAYED.
Next task: play Rumble Royale, throw a man over the top rope and wait for the next entrant at 60 seconds.

## 2026-12-10 — Freebuff — ICW Last Man Standing: tap out and the ring exit

Owner: "on the last man standing ... it should be down for a 10 count but also you should have the option to make them
submit with one of the submission moves, then you step out of the ring after the Bell."
Files changed: `ds/icw_source/match.c` (the computer's escape rate in `update_sub()`, `ring_exit()`, the post-match
loop, the Last Man Standing hint), `ds/icw_source/main.c` (match menu text), `ds/artifacts/icw_wrestling/icw_wrestling.nds`,
`ds/docs/ICW_FIXES.md` section 18, this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md`,
`releases/NOTAREAL_ROMS.zip` and the three 2026-12-10 download zips.
Done: the computer defender escaped every hold in about 80 frames against a 150 frame tap count, so nobody could ever
submit anybody. The fight now falls with health, so a worn-down rival taps out and the hold is a real second win in
Last Man Standing; the ten count stops while a hold is locked. After the bell the winner raises his hand, walks to the
nearest rope, steps between the middle and top rope and stands on the floor.
Not finished: not played. No DS emulator here, so neither change was seen on a screen.
Commands and results: `make` in `/tmp/icw/arm7` exit 0, then `/tmp/icw/rom` exit 0 with no warnings; `icw_wrestling.nds`
1,870,212 B, md5 `f78424e9`. NOT PLAYED.
Next task: play Last Man Standing, put a tired rival in a hold and win, then watch the winner leave the ring.

## 2026-12-10 — Freebuff — ICW: the wrestlers step between the ropes

Owner, playing ICW on the RG DS Plus: "the wrestlers need to step between the ropes not walk through them. Research how
wrestlers get into a wrestling ring." Researched and wrote up in `ds/docs/ICW_FIXES.md` section 17: steps, apron, one
hand on the top rope, lead leg over the middle rope, head and shoulders under the top rope.
Files changed: `ds/icw_source/match.c` (the entrance, `P_APRON`, `P_STEP`, `P_ROPEA`, `P_ROPEB`), new mirror copy
`ds/icw_source/arena.c` (apron deck and entrance steps), `ds/artifacts/icw_wrestling/icw_wrestling.nds`,
`ds/docs/ICW_FIXES.md`, this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `downloads/README.md`,
`releases/NOTAREAL_ROMS.zip` and the three 2026-12-10 download zips.
Done: the entrance used to rise and slide the body straight through the rope plane. It now walks up steel steps to a
new apron deck, stands on it with one hand on the top rope, and passes between the middle and top rope in a ducking
pose with the lead leg lifted over the middle rope and the trailing leg following.
Not finished: not played. No DS emulator is installed here (the desmume module and libGL.so.1 are both missing), so the
new entrance was not seen on a screen.
Commands and results: `make` in `/tmp/icw/arm7` exit 0, then `make` in `/tmp/icw/rom` exit 0 (CC match.c, CC arena.c,
LD icw.elf, NDSTOOL icw.nds); `icw_wrestling.nds` 1,869,188 B, md5 `edfb96ef`. NOT PLAYED.
Next task: play a singles match on the handheld and watch the entrance walk up the steps and step between the ropes.

## 2026-12-10 — Freebuff — Bmac Goes to War: the walk and the aim
Owner, playing the cartridge on the RG DS Plus: "bmac goes to war has really weird handling ... hard to control the
character and where you're shooting ... make movement more fluid like convenience store 64 or the wrestling and skating
games".
Files changed: `ds/engine/bmac64/source/bmac.c`, `bm_data.h`, `host.c`, `feature_test.c`,
`ds/engine/bmac64/n64/nr_bmac64.z64`, `ds/docs/BMAC64_ENGINE_GUIDE.md` (section 12), this log, `docs/plan/tasks.json`,
`docs/TASKBOARD.md`, `releases/NOTAREAL_ROMS.zip` (cartridge and the four source files) and the 2026-12-10 download zips.
Done: the stick now means "walk this way" measured from the camera, instead of tank forward/turn; the body turns onto
the walk (P_TURN_MAX) and the velocity eases in and out (P_ACCEL), so starts and stops are smooth. The camera eases
behind the walk (CAM_FOLLOW) instead of copying the body every tick, so turning no longer whips the picture. With a gun
held the body turns the way the camera looks and aim_enemy() picks the nearest man in sight inside AIM_CONE, swings the
body onto him (AIM_SNAP) and the shot leaves along the camera, so the crosshair is the line of fire; AUTOAIM 0.16 to
0.20 and the crosshair is drawn on the camera line.
Not finished: booted or played. No N64 emulator is installed here today, so the camera, the soft walk and the aim were
measured in the PC harness only.
Commands and results: libdragon installed in `/tmp/n64` as `docs/EMULATORS.md` says; `make` in `ds/engine/bmac64/n64`
exit 0, `nr_bmac64.z64` 2,101,248 B, md5 `e4b6b68a`; `test_bmac_n64` 4/4 (feature harness compiles and every check
passes; the bot clears all four missions to the ending on Normal with the new pad, after its steering was moved to
camera space).
Next task: play the cartridge (roms/N64, mupen64plus) and say if the walk, the camera swing and the shot direction feel
right, and whether the camera should follow faster or slower.

## 2026-12-10 — Freebuff — ICW No DQ: the chair sits in the hand
Owner: "I was just playing through ... in a no DQ match ... when you pick up a chair ... the chair just gets stuck inside
of your body" — a real play report from the RG DS Plus, the first one for the ICW game.
Files changed: `ds/icw_source/match.c`, `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `ds/docs/ICW_FIXES.md`, this
log, `releases/NOTAREAL_ROMS.zip`, the three 2026-12-10 download zips and `downloads/README.md`.
Done: `draw_wear()` drew the chair and the stick at fixed chest offsets, inside the body, and did not follow the arm.
It now walks the chest (`twist`, `torso`), the right shoulder, the elbow and the forearm, and grips the object at the
hand, so the chair goes over the shoulder in the wind-up and comes down across the rival in the swing. The idle carry
pose holds the right arm up while a weapon is in the hand, so the chair never hangs through the leg or the floor.
Not finished: not played. No DS emulator here, so the new grip was not seen on a screen.
Commands and results: `make` in `rom` exit 0 (ARM7 first), `icw_wrestling.nds` 1,868,164 B, md5 `7530c3ba`, header
intact (ARM9 at 16,384, entry `0x02000400`), `strings` shows `A: SWING THE WEAPON`; `test_rom_markers` 34, `test_fixes`
25, `test_kit` 50, `test_build_stamp` 14, all 0 failed.
Next task: play No DQ on the handheld, pick the chair up with X and swing it with A, and say if the grip looks right.

## 2026-12-10 — Freebuff — Jabroni Hawk: the owner's button layout
Owner: "do the same thing with jabroni hawk" — the ICW skater on Joe's floor got the same pad and the same new moves as
the Tony Soprano DS skater.
Files changed: `ds/icw_source/house.c`, `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `ds/docs/ICW_FIXES.md`, this
log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, `releases/NOTAREAL_ROMS.zip` (ROM and `house.c`) and both
2026-12-10 download zips.
Done: B ollie, direction + Y flip (Y again doubles and triples), direction + A grab, direction + X grind and lip trick,
manuals and flatland on d-pad taps, NO COMPLY on UP and BONELESS on UP, UP, specials on two directions then a button.
The grinds take the owner's names and order (tailslide RIGHT, overcrook UP+RIGHT, feeble DOWN+LEFT, smith DOWN+RIGHT),
TAILSLIDE, INVERT and BLUNTSLIDE are new trick types, and lip tricks now exist in this game at all (axle, nose stall,
disaster, invert, bluntslide, rock to fakie by X or A twice). X or A twice cycles the rail family, so lipslide, hurricane
and darkslide are reachable. L/R keep the air spin and the R revert.
Not finished: not played. No DS emulator here, so the pad and the new tricks were not seen on screen.
Commands and results: ICW tree unpacked from `releases/NOTAREAL_ROMS.zip`, ARM7 built, `make` in `rom` exit 0,
`icw.nds` 1,867,140 B with a valid header (ARM9 16,384 + 1,831,996); `strings` shows the new moves and hints;
`test_rom_markers` 34, `test_fixes` 25, `test_kit` 50, `test_build_stamp` 14, all 0 failed.
Next task: play `icw_wrestling.nds` on the RG DS Plus (roms/NDS, DraStic), talk to Joe, and try one flip, grab, grind and
lip trick.

## 2026-12-10 — Freebuff — Tony Soprano (DS): the rest of the owner's move list
Owner: "are you not capable of putting the other moves in and making them function?" — the moves the first pass printed
only in the list or folded onto a neighbour. Yes, they are in as real moves now.
Files changed: `ds/engine/skate3d/source/skate3d.c`, `ds/engine/skate3d/nr_skate3d.nds`,
`ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds` and `.z64`, `ds/kit/nrknowledge.js`,
`ds/launcher/studio.html`, `ds/launcher/desktop/launcher.cjs`, `ds/docs/TONY_SOPRANO_SKATER_FIXES.md`, this log,
`docs/plan/tasks.json`, `docs/TASKBOARD.md`, the three zips.
Done: three new trick types in the engine. TAILSLIDE is grind id 15 on RIGHT + X (the boardslide keeps the plain X
across the rail), INVERT is lip id 16 on LEFT + X and BLUNTSLIDE is lip id 17 on RIGHT + X, each with its own pose
(invert: one hand down, board over the lip; bluntslide: tail on the coping). NOSE STALL is the printed name of the UP lip
trick (id 13) and OVERCROOK is the printed name of the right-diagonal crooked grind. FEEBLE and SMITH swapped to match the
owner's order (Down-Left feeble, Down-Right smith). X or A twice on a rail or a lip steps to the next trick in that family
(`RAIL_CYCLE` and `LIP_CYCLE`), which is how LIPSLIDE, HURRICANE, DARKSLIDE and ROCK TO FAKIE stay reachable; Y is still
the flip out of a rail.
Not finished: not played. No DS emulator in this workspace, so the ids, poses and the cycle are compiled and present in
the ROM strings, not seen on a pad.
Commands and results: `make` exit 0 (`nr_skate3d.nds`); `build_soprano.js` → `glorified_crew.nds` 563,580 B,
`verify: ok`; `strings` shows TAILSLIDE, INVERT, BLUNTSLIDE, OVERCROOK, NOSE STALL and the two cycle rows; page and
`launcher.cjs` rebuilt; tests skate_levels 45, skate_pro 24, skate_thps 30, rom_markers 34, fixes 25, kit 50, build_stamp
14, all 0 failed.
Next task: play `glorified_crew.nds` (roms/NDS, DraStic) and try RIGHT+X on a rail, LEFT/RIGHT+X at the lip, and X,X.

## 2026-12-10 — Freebuff — Tony Soprano (DS): the owner's button layout
Owner: "the shoulder functions can be different but the other buttons that don't require l2 or r2 should be changed to what
I said" (Ollie B, Flip Y, Grab A, Grind/Lip X, manual and flatland on the d-pad, specials on direction sequences).
Files inspected: `ds/engine/skate3d/source/skate3d.c` (`try_grind`, `cope_catch`, the manual block, the ollie release, the
air flip and grab blocks, the coach cards, `MOVE_PAGES`), `ds/kit/nrkit.js` (`SKATE_COACH`), `ds/tests/*`.
Files changed: `ds/engine/skate3d/source/skate3d.c`, `ds/engine/skate3d/nr_skate3d.nds`,
`ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds`, `ds/kit/nrkit.js`, `ds/kit/nrknowledge.js`,
`ds/launcher/studio.html`, `ds/launcher/desktop/launcher.cjs`, `ds/docs/TONY_SOPRANO_SKATER_FIXES.md`, this log,
`docs/plan/tasks.json`, `docs/TASKBOARD.md`, the three download/release zips.
Done: the pad now matches the owner's list. Flips on a direction + Y (LEFT kickflip, RIGHT heelflip, UP impossible, DOWN
pop shove-it, UP+LEFT hardflip, UP+RIGHT inward heelflip, DOWN+LEFT varial kickflip, DOWN+RIGHT varial heelflip), and Y
again within 24 frames of the same flip makes it DOUBLE then TRIPLE. Grabs on a direction + A (LEFT melon, RIGHT indy /
method in vert, UP nosegrab, DOWN tailgrab, UP+LEFT crossbone, UP+RIGHT mute, DOWN+LEFT benihana, DOWN+RIGHT japan).
Grinds on a direction + X with the owner's names (50-50, boardslide, nosegrind, 5-0, noseslide, crooked, smith, feeble)
and X twice on the rail switches grind. Lip tricks on a direction + X (axle, nosepick, disaster, rock to fakie).
Manuals and flatland moved off the shoulders: UP,DOWN manual, DOWN,UP nose manual, X,X pogo, A,A handstand, Y,Y casper,
Y+X truck stand, X+A switch foot pogo, R revert, NO COMPLY is UP then release B and BONELESS is UP, UP then release B.
Specials are direction sequences with a full gold bar: RIGHT,DOWN+A THE 900, UP,DOWN+Y DOUBLE KICKFLIP INDY, DOWN,RIGHT+X
5-0 OVERTURN, UP,DOWN+X 1-2-3-4 MANUAL. The two DS shoulders keep the air spin and the ground nollie (L+B) and the
revert (R); the owner allowed the shoulders to differ. The move list, the bottom-screen coach cards and `SKATE_COACH` in
the kit carry the new keys.
Not finished: none of this was played. There is still no DS emulator here, so the mapping is compiled and verified as data
only: `strings` on the ROM shows the new list, not a hand on the pad.
Commands and results: `make` in `ds/engine/skate3d` → exit 0, `nr_skate3d.nds` 562,556 B; `node tools/build_soprano.js` →
`glorified_crew.nds` 562,556 B, `verify: ok`, sections SKCF,SKPK,SKLV,SKCH,SKLM,ASET; the page rebuilt
(`editor/build_editor.py`), copied to `launcher/studio.html`, `launcher.cjs` rebuilt with esbuild;
`test_skate_levels` 45/0, `test_skate_pro` 24/0, `test_skate_thps` 30/0, `test_rom_markers` 34/0, `test_fixes` 25/0,
`test_kit` 50/0, `test_build_stamp` 14/0.
Verified on: not run. The handheld is the first test of the feel.
Next task: play `glorified_crew.nds` on the RG DS Plus and try one flip, one grab and one grind per direction, then a
manual chain and each of the four specials.

## 2026-12-10 — Freebuff — Tony Soprano (DS): the landing bounce, and a paged move list
Owner: "when you come down from the air on the vert ramp the bottom part of the ramp now wants to bounce you out", and "I
want the move list to go more like this" (the classic THPS list with RG DS Plus button names).
Files inspected: `ds/engine/skate3d/source/skate3d.c` (vert air, `land()`, the ground/drop-off tests, `tricks_screen`),
`ds/icw_source/house.c` (the reference vert air), `ds/tools/skatebot.py`, `ds/editor/build_editor.py`, the skate plans.
Files changed: `ds/engine/skate3d/source/skate3d.c`, `ds/engine/skate3d/nr_skate3d.nds`,
`ds/artifacts/tony_soprano_pro_skater/glorified_crew.nds`, `ds/dist/notareal_studio.html` (git-ignored),
`ds/launcher/studio.html`, `ds/launcher/desktop/launcher.cjs`, `ds/docs/TONY_SOPRANO_SKATER_FIXES.md`,
`ds/kit/nrknowledge.js`, this log, `docs/plan/tasks.json`, `docs/TASKBOARD.md`, the three download/release zips.
Done: three landing faults fixed in the vert air: a falling board is held on the wall face (it could land on the flat or
the deck), `land()` only turns the board through 180 when it still heads at the wall (a drop-in used to be fired back up
the ramp), and the generic drop-off pop no longer runs on the deck behind a quarter pipe (it pre-empted the drop-in and
threw the board out over the park). The move list is now seven pages in the owner's order (basic, flips, grabs, grinds,
lip, manuals/flatland/wall, specials), key on top with the move under it, LEFT/RIGHT or L/R or touch arrows to page.
Every row is a move the engine does; the BASIC page says the DS pad has two shoulders, so L1/L2 are both L and R1/R2 both
R, and the moves from the owner's list that this engine does not have are not printed.
Not finished: none of this was played or looked at. No DS emulator runs here (no `libGL.so.1`, no DeSmuME Python
bindings on PyPI), so the landing, the drop-in and the page layout are compiled into the ROM and verified as data only.
Commands and results: BlocksDS via the Wonderful bootstrap → installed; `make` in `ds/engine/skate3d` → exit 0,
`nr_skate3d.nds` 562,556 B; `node tools/build_soprano.js` → `glorified_crew.nds` 562,556 B, `verify: ok` (SKCF,SKPK,
SKLV,SKCH,SKLM,ASET; data 15,552/65,536); `strings` on the ROM → `MOVE LIST`, `RG DS PLUS: L1 / L2 = L,  R1 / R2 = R`,
`VARIAL KICKFLIP`, `FEEBLE GRIND`; `test_skate_levels` 45/45; `test_skate_pro` 24/24; `test_skate_thps` 30/30;
`test_rom_markers` 34/34; `test_fixes` 25/25; `test_kit` 50/50 (after `npm ci` in `ds/tools` for pngjs);
`test_build_stamp` 14/14 (after rebuilding `editor/build_editor.py`, copying the page to `launcher/studio.html` and
rebuilding `launcher.cjs` with esbuild).
Verified on: not run. The ROM builds and verifies; the handheld and DraStic are the only test of the feel.
Limits, risks, assumptions: the landing rules are reasoned from the code and follow the ICW vert air, not measured. The
landing speed payback (`spd += ah * 0.0014`, cap 0.32) was left alone: it is deliberate momentum, not part of the three
faults. The N64 skate engine and the studio page's Sk3 engine were not changed.
Next task: play the new `glorified_crew.nds` on the RG DS Plus (roms/NDS, DraStic): ride each quarter pipe, come down the
wall, and open TRICKS from the bottom screen to page through the list.

## 2026-12-10 — Freebuff — Tony Soprano (DS): the vert ramp air, fixed the way Jabroni Hawk was
Owner: "fix the Tony Soprano vert ramps the same way". Tony's DS port is `ds/engine/skate3d/source/skate3d.c` (not the zip's
copy, which is a snapshot), and it still had the three faults the ICW fix removed:
- the lip launch was `vy = 0.07 + spd * 1.35`, capped 0.30 (a 6.6 m rise over a 2.5 m coping); now `0.050 + spd * 0.50`,
  capped 0.19;
- the apex turned the skater round in mid-air (`yaw = 180 - h0 - spin`) and `vz_air` started at `0.012 + spd * 0.1` and was
  pulled back from the first air frame: that is the bounce towards the middle. No turn at the apex now, `vz_air = sg * 0.0015`
  and only a falling air is drawn back in (0.0010 a frame);
- `land()` now turns a vert landing through 180 degrees and resets `vturn_done`, so the board rides back down the wall and
  `yawvis` swings it round. The flip-trick spin still adds up before the turn.
Measured in DeSmuME with `ds/tools/skatebot.py` on a `-DSK_QUICK -DSK_DBG` build (place the skater, hold UP, read `dbg_v`
every frame), Quarry Plaza +z quarter pipe, coping 2.52 m: fast run-up launch vy 0.105, apex 3.01 m (0.49 m over the coping),
92 air frames, lands z 13.53 on the transition, speed 0.195, heading 30 -> 210; short run at the lip launch vy 0.175, apex
4.43 m (1.91 m over), 89 frames, lands z 13.13, speed 0.320, heading 0 -> 180. The heading is constant through each air and
only reverses on the landing (the old apex flip changed it at the top).
Shipped: `glorified_crew.nds` 559,484 B, md5 `ccb3cf1d` (`ds/artifacts/tony_soprano_pro_skater/`, `releases/
NOTAREAL_ROMS.zip` with the new `skate3d.c`, `downloads/Notareal_ROMs_2026-12-10.zip`). The shipped ROM boots to its title
card (screenshot: the pool, the crew behind the skater).
Not verified: the handheld and DraStic, the feel in the hands, a long wall-to-wall line, and the N64 build (`skate64.c` has its
own vert code and was not changed).

Small pack: `downloads/Notareal_ROMs_worked_on_2026-12-10.zip` (0.4 MB) holds the two DS ROMs changed in this work,
Tony Soprano (`563,580 B`, `db6abb79`, the merged build: vert fix plus the new button layout) and Somari Maker
(`521,596 B`, `e9612a70`). Merged the ICW/button-layout work from `main` first (`079f110` and before); the vert fix
survived the merge (`skate3d.c` line 1991: `vy = 0.050f + spd * 0.50f`, cap 0.19). The DS emulator libraries were gone
from this fresh machine (`libglib-2.0`, `libGL`, no root to install them), so the merged Tony ROM was file-checked only:
valid DS header, sections SKCF/SKPK/SKLV/SKCH/SKLM/ASET, the new trick names in it. The vert numbers quoted here were
measured earlier on the build with the same vert code.

Whole-set pack: `downloads/Notareal_ROMs_all_2026-12-10.zip` (7.3 MB, 28 ROMs in `roms/NDS`, `N64`, `SFC`, `GB`, `GBC`,
`GBA`, `NES`, `PSX`, plus `README.txt` with the folder and core for each). Every DS ROM in it booted here to its own title or
menu (Cosmos Keeper, Friendship Bracelets, Hollow Chorus/Memphis Sigil, Moonlight Holler, plus the three checked earlier);
the other consoles are file-checked copies. The pack and `releases/NOTAREAL_ROMS.zip` now carry the fixed Friendship
Bracelets and Hollow Chorus DS builds (the release pack still had the 2026-12-08 copies with empty game data). The bare
PS-EXE and the unverified Berea builds stay out.

## 2026-12-10 — Freebuff — Somari Maker: a loop you can leave, Sonic tunnels, and Dr. Gatorman on level 40
Owner: "the loop goes into itself creating a perpetual loop that you can't get out of ... the loop should probably be bigger",
"tunnels that can go higher up on the screen or lower ... that shoots you out of the end of it ... like Sonic", "a fifth boss
enemy that looks like a big snapping turtle ... name will be Dr. Gatorman the main boss on the 40th level he flies around in a
helicopter that looks like a metal cup with a propeller on the bottom throwing smaller enemies at you".
- **Loop trap:** the footprint was 4x4 (64 px) under 64 px of ring art, and `loop_step()` put the hero back down at the loop's
  own entry point (`P.b.x = cx - w/2`, feet on the floor with speed), so the entry check caught him again on the next frame and
  the loop ran for ever. The footprint is now 5x5 (80 px) and the full turn now ends past the far side of the ring
  (`cx + ldir * (LOOP_R + 10)`), 43 px away from the entry point, so the entry check can no longer see him. Radius 26 -> 33,
  the entry test and `loop_step()` both use the new centre (`cell*16 + 40`) and floor (`(row + 5) * 16`), the ring art is drawn
  at 5 x cell, and the editor marks 25 cells instead of 16.
- **Tunnels:** new tile `T_TUNNEL` (SPIN tab, 6th item) and 10 new 16x16 art cells making a 32 x 80 metal tube, hollow in the
  middle. Run into the bottom mouth at >= 0x1a0 and `tube_step()` carries the hero up the inside and fires him out of the top
  (vy -0x5c0); fall into the top mouth and it carries him down and kicks him out of the bottom rolling at 0x400. The tube is
  not solid. The editor grows it up from the first floor below the tapped cell, erases the whole tube from any cell and blocks
  the move tool on it. The generator places a tunnel with a boost pad in front of it on difficulty 2 and up.
- **Dr. Gatorman:** new enemy `E_BGAT` / object `O_BGAT` (bosses tab, 5th item) with 32x32 art in two frames: snapping turtle
  head, white shirt, red suspenders, zig-zag red mustache, brown shell shoulders, a metal cup with a propeller underneath and a
  small enemy in the raised hand. He hovers 46 px over the cell he is placed on, bobs, drifts at the hero, dips low every 300
  frames so a jump reaches him, and throws a small walker every 130 frames. `camp_level()` puts him in campaign level 40 in
  place of the world boss. All `<= E_BFLM` ranges became `<= E_BGAT` (kills, bolts, spark, contact, boss HUD).
Checked in DeSmuME on the built ROM through a scripted RAM probe (no screenshots needed to read the state): loop ridden 42
frames, exactly one entry and one exit, out at px 1898 and never re-entered; tunnel 16 frames of ride, fired out to py 28 and
landed back on the floor at 146; Gatorman spawns as type 9, hovers at py 79-126 and throws a small enemy. `make` links clean
(the only warnings are the old `sprintf` size notes). The editor and play screenshots were looked at for the ring, the tube
and the boss.
Shipped: `somari_maker.nds` 521,596 B, md5 `e9612a70` (`ds/artifacts/somari_maker/` with its source, `releases/
NOTAREAL_ROMS.zip`, `downloads/Notareal_ROMs_2026-12-10.zip`). `tools/makerbot.py` still carries stale tab/lift coordinates
from an older UI layout and fails those checks; the loop/tunnel/boss checks above were run separately, and the bot's
"all 40 campaign levels start and run" check still passes.
Not verified: the handheld and DraStic, the feel of the tube launch and the loop at top speed in the hands, and a full
level-40 fight to the kill (only the spawn, hover and throw were observed).

## 2026-12-10 — Freebuff — Jabroni Hawk: a vert air that behaves like a skate game
Owner: "when you go up vert ramp it either tosses you way up in the air unnaturally or bounces you back towards the center
of the level that's not how it works in Tony hawk".
Three separate faults, all in the lip code of `ds/icw_source/house.c`:
- **Too much height.** The launch was `vy = 0.06 + spd * 1.3`, capped at 0.31, with vert gravity 0.0075 a frame. That is a
  6.4 m rise on a 2.2 m ramp, and the pumped cap put the apex at 8.45 m. A flat ollie in the same file rises 1.9 m.
- **The chop.** The coping rule `if (air) { if (|nz| > |sz| && sy <= 2.28) { nz = sz; vy *= 0.5; } }` ran on the first air
  frame of every vert launch, so half the rise was deleted and the board was pushed back inside the wall.
- **The bounce.** At the apex the code turned the skater round in mid-air (`yaw = 180 - yaw + 2 * spin`) and invented an
  inward `vz_air` aimed at z 13.4, then a hard catch snapped `nz` to 13.0. That is the lurch back towards the middle.
Fix: the board's own speed becomes the rise (`vy = 0.05 + spd * 0.50`, capped at 0.19), the launch no longer lifts the
skater to the deck, the coping rule ignores vert airs, there is no mid-air turn and no aimed snap. While falling, the
curve of the wall pulls the board back in by 0.001 a frame, and the board only turns round when it lands on the wall
(`land()` reverses the heading for a vert landing and leaves `yawvis` to swing round over a few frames). The kicker got
the same treatment (0.22 + spd * 0.5, which reached 6.6 m, is now 0.15 + spd * 0.40, capped at 0.26).
Measured in DeSmuME with a state probe on a `-DSKATE_TEST` build of the full tree, straight run-up into the far wall:
| run | launch vy | apex | air | lands at z | speed after |
| --- | --- | --- | --- | --- | --- |
| plain roll-up | 0.128 | 2.84 m | 38 frames | -13.75 | 0.222 |
| crouch and pump the wall | 0.190 | 3.83 m | 53 frames | -13.60 | 0.310 |
The coping is at 2.2 m, so the air over it is 0.64 m plain and 1.63 m pumped (before: 4.4 m and 6.2 m). The board comes
down on the transition both times, never on the flat, and the run flows wall to wall.
Shipped: `icw_wrestling.nds` 1,864,068 B, md5 `e4befb43` (`ds/artifacts/icw_wrestling/`, `releases/NOTAREAL_ROMS.zip`
with the new `house.c`, `downloads/Notareal_ROMs_2026-12-10.zip`). The shipped layout boots to the ICW title card.
Not verified: the handheld, the feel in the hands, and a wall-to-wall line longer than one ramp pass. Tony Soprano (DS) has
its own vert code in `ds/engine/skate3d/source/skate3d.c` and is unchanged.

## 2026-12-10 — Freebuff — Jabroni Hawk: the giant blue and grey walls are the sky, folded into the park
Owner: "jabroni hawk still has these giant gray and blue walls everywhere" (with a photo of the top screen: a flat blue
field with a pale grey column and white beams).
Cause: the park backdrop was built outside the DS vertex range. `V()` packs a vertex with `floattov16(x * SC)` (SC 1/4),
so anything past 32 m saturates at 32 m. The sky walls stood at 60 m and the far skyline at 58 m, so all of them clamped
onto the same two planes just inside the park: the grey buildings and the blue sky fought on one surface, which is the
shifting grey-and-blue slab over the plaza. Sizes confirm it: a `-DSKATE_TEST` build with the sky painted magenta and the
skyline green showed both colours standing a few metres from the skater.
Fix (`ds/icw_source/house.c`, `build_park`): everything stays inside +/-30 m. The sky is four walls at 30 m in ten bands
(pale horizon to deep blue), the horizon is a tree line at 29.2 m in three green tones on all four sides, and the grass
extends to 30 m. No grey buildings and no big flat blue wall is left.
Checked in DeSmuME with the *full* ICW tree (from `releases/NOTAREAL_ROMS.zip`, which carries it) rebuilt with BlocksDS:
- Same scripted ride, old and new build: `shots/icw_jabroni_walls_2026-12-10.png` (top: the wrapped slabs; middle: sky,
tree line and grass; bottom: Joe's floor -> JABRONI HAWK in the shipped build).
- The shipped layout boots to the card (MATCH / STORY / CREATE / EXPLORE), and a `-DHOUSE_TEST` build of the same tree
walks to the console, opens the game and shows the new park.
Shipped: `icw_wrestling.nds` 1,864,068 B, md5 `2fadd298` (`ds/artifacts/icw_wrestling/`, `releases/NOTAREAL_ROMS.zip`
with the new `house.c` in its `icw_wrestling_ds/rom/source/`, and `downloads/Notareal_ROMs_2026-12-10.zip`).
Not verified: the handheld; the STORY walk through Lakewood to Joe's house (house_run was entered with a test build).

## 2026-12-10 — Freebuff — a fresh ROMs download with everything from today
Owner: give me a new updated roms file; then: that is not all we worked on today.
No game code changed. Packed every ROM that changed in this session's work into `downloads/Notareal_ROMs_2026-12-10.zip`
(3.4 MB), sorted for the handheld, with a `README.txt` that names each ROM folder and core and lists what is new in each
game: `roms/NDS/ICW Indie Promotion.nds`, `roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds`,
`roms/NDS/Somari Maker.nds`, `roms/N64/Get Away Drivers.z64`, `roms/N64/Convenience Store 64.z64`.
Checksums of all five files inside the zip match the shipped builds: ICW `8613e64e` 1,863,044 B, Tony `ebb90186`
559,484 B, Somari Maker `0e1d6aea` 514,428 B, Get Away Drivers `eedd6a42` 4,198,400 B, Convenience Store 64
`349611d6` 4,198,400 B.
Left out on purpose: the N64 Tony Soprano `glorified_crew.z64` is byte-identical to the 2026-12-09 build (the vert fixes
are in the DS engine), and the SNES Hounds source changed but no ROM was rebuilt.
`downloads/README.md` has the new section.
Not verified: the ROMs were not played on the handheld here.

## 2026-12-10 (later) — Freebuff — Jabroni Hawk: the ramp catches a big vert air
Owner: a big vert air in Jabroni Hawk still lands on the flat bottom past the ramp; make the ramp catch the board.
Reproduced in DeSmuME with the state probe (`-DSKATE_TEST` build, real start line, A held up the wall): the air itself
returned, but the landing sat low on the transition (z 12.7..13.1) and the drift kept pulling toward the middle on every
frame (`vz_air -= 0.0009`). A slightly faster air crossed the bottom edge of the ramp (z ±12) a frame or two before it
touched the wall, and then nothing caught it: it rolled on and landed on the flat.
Fix in `ds/icw_source/house.c`, two numbers and one rule: the apex now aims at z 13.4 and measures the fall from the wall
height (1.6 m), so the drop is centred a little further up the wall; and while a vert air descends, `nz` is held at ±13.0
with the drift zeroed. The board comes down the ramp face and cannot cross the bottom of the ramp.
Measured: the ordinary pumped air (apex 8.45 m) lands on the ramp at z -13.00. An oversized test air (launch `vy` raised
to 0.45 in a test copy only, apex 14.44 m, about twice the shipped maximum) also lands on the ramp at z -13.00.
ICW rebuilt (1,863,044 B) and shipped in `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `releases/NOTAREAL_ROMS.zip`
with its source, and both 2026-12-09 download zips. Tony Soprano was not touched this time.
Not verified: the handheld, and the look of the landing (only the numbers were read).

## 2026-12-10 — Freebuff — pumping on the vert ramps pays real height in both skates
Owner: pumping on the vert ramps still feels weak in both skating games; make crouching on the way up earn real height so
he can build bigger airs.
Cause in both games: the pump was smaller than the slope it fought, and the lip capped the speed below what the pump could
reach. ICW (`ds/icw_source/house.c`) gained 0.0008 a frame with crouch whichever way the wall ran, and capped `vy` at
0.26, a cap a plain run already reached. Tony Soprano (`ds/engine/skate3d/source/skate3d.c`) gained 0.0035 against slope
gravity of about 0.0053, so a crouched climb still lost speed, capped at 0.22 with `vy` capped at 0.28.
Fix, the same shape in both: each wall reads which way the skater rolls; up the wall sheds speed, back in gains it, and
the crouch on the way up pumps (ICW +0.0130 a frame, Tony +0.0125). The transition speed cap is 0.32 and the flat bleeds
the extra back to 0.20. The lip turns that speed into height (ICW `vy` cap 0.26 -> 0.31, Tony 0.28 -> 0.30), and a vert
landing pays the air time back as speed, capped at 0.32. ICW also had to fix its apex: one fixed 0.045 pull threw a tall
air over the pipe and onto the flat, so the apex now aims the drop at the transition (fall time from the height, drift
back just enough to land on the wall at about z 13.6), and a tall air comes back down the same wall.
Measured in DeSmuME (ICW state probe, Tony `ds/tools/skatebot.py`), each from the same run-up:
- ICW no crouch: launch 0.146, apex 6.58 m, lands on the wall z 12.80. Crouch: launch 0.253, apex 8.45 m, lands z 13.07
  with spd 0.320. About 1.9 m more height.
- Tony no crouch: launch 0.124, apex 6.29 m, lands z -12.70. Crouch (B): launch 0.279, apex 8.72 m, lands z -13.29 with
  spd 0.320. About 2.4 m more height.
Rebuilt and shipped: ICW 1,863,044 B, Tony Soprano 559,484 B (verify ok), in `releases/NOTAREAL_ROMS.zip` and both
2026-12-09 download zips, with the changed sources inside the pack.
Not verified: the handheld and the feel in the hands; only single wall passes were measured, not a long wall-to-wall line.

## 2026-12-09 (late, 13) — Freebuff — vert ramps in both skates: the ICW vert air comes back down the wall
Owner asked what else feels off on the vert ramps (drop-ins, pumping, coming back in) and to fix the worst one.
Looked at both games with the state probe (ICW, `-DSKATE_TEST` build) and `ds/tools/skatebot.py` (Tony Soprano,
`-DSK_QUICK -DSK_DBG`):
- drop-ins: both games already drop in off the deck down the wall, checked last session. Fine.
- coming back in: Tony Soprano is right (its `vz_air` pulls the air back; it landed on the wall at z -13.56). ICW was
  badly wrong: off the lip the skater flew across the park and landed on the flat 4.5 m inside the ramp
  (launch z 13.94, land z 9.44), so a vert air was a one-way trip.
- pumping: weak in both (ICW gains 0.0008 a frame on the transition with crouch, loses 0.0035 without, run speed capped
  at 0.20; Tony's 0.22 run up the wall made a 1.7 m air). Not the worst fault, left alone.
Fixed the ICW vert air in `ds/icw_source/house.c` by porting the Tony Soprano model: `vz_air` carries the air out over
 the coping and back, the skater turns at the apex (`yaw = 180 - yaw + 2 * spin`) with `yawvis` eased, `vz_air` gets a
firm 0.045 pull back over the pipe, the launch no longer flips `yaw`, an inward air is never blocked at the coping, the
deck drop-in uses normal gravity, and a vert landing pays the air time back as speed.
Measured after the fix: slow approach (0.087) - out to z 14.16, apex 4.26 m, lands at z 13.67 on the transition with
spd 0.160; fast approach (0.173) - out to 14.42, apex 6.57 m, pulled back through the pipe, lands on the flat bottom at
z 11.2 (a 6.5 m air is taller than the 2.2 m pipe); X at the lip still grinds the coping (grind 6). Shot of the air:
`shots/icw_vert_air.png`.
ICW rebuilt (1,863,044 B) and shipped in `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `releases/NOTAREAL_ROMS.zip`
and both 2026-12-09 download zips. Tony Soprano rebuilt clean and unchanged (559,484 B, verify ok).
Not verified: the handheld, and feel in the hands (the numbers say the air returns; how it feels is untested).

## 2026-12-09 (late, 12) — Freebuff — Jabroni Hawk and Tony Soprano: ollie onto the coping and grind it
Owner: in Jabroni Hawk and Tony Soprano he wants to ollie onto a vert ramp's ledge and grind it, not be knocked back
away from it.
Both games already had coping grinds, lip tricks and vert airs, but the frame the board reached the lip in the air was
where it went wrong: ICW's `house.c` set `nz = sz` and reversed `yaw` and `spin` (a knock back down the ramp, so the
board never touched the pipe), and neither game caught the pipe from an ollie.
- `ds/icw_source/house.c` and `ds/engine/skate3d/source/skate3d.c`: new `cope_catch()` beside `try_grind()`. In the air
  near a coping line and near its height the board locks on: X catches the pipe from 0.6 m off and 0.9 m above or below
  it; with no X only the board touching it within 0.2 m, coming down and not in a vert air. X is a 50-50, X + DOWN a
  5-0 (X + UP an axle stall in Tony Soprano).
- ICW: above the pipe an ollie now crosses the lip and lands on the deck; under it the plywood just stops you, with no
  yaw flip. Rolling off the deck into the ramp is a drop-in now, not a flip-round launch. Tony Soprano: the deck is a
  drop-in too; the below-lip wall bounce stays.
Checked in DeSmuME, reading the game state each frame from a probe added to test copies only:
- ICW (`-DSKATE_TEST`): ride up + X -> grind on the coping (z -14.00, sy 2.25, points climbing), shot shows the HUD
  50-50 and the balance meter (`shots/icw_coping_grind.png`); no X -> a normal vert air; deck in -> a drop-in down the
  wall with no bounce.
- Tony Soprano (`-DSK_QUICK -DSK_DBG`, `ds/tools/skatebot.py`): ride up + X -> grind coping 5; ollie off the transition
  + X -> grind 5 (`shots/tony_coping_grind.png`, HUD 110 x 2 OLLIE + 50-50); deck in + X -> grind coping 6; no X -> a
  normal air.
Rebuilt and shipped: ICW 1,862,020 B, Tony Soprano 559,484 B (verify ok, boots to its title); both in
`releases/NOTAREAL_ROMS.zip` and the 2026-12-09 download zips.
Not verified: the handheld, and the N64 Tony Soprano (its own `skate64.c`, untouched).

## 2026-12-09 (late, 11) — Freebuff — ICW: Last Dream becomes LAST DAYDREAM, a top-down RPG
Owner: Last Dream was supposed to be Last Daydream, and it got cut down to a simple RPG battle mode; it was supposed to
be a 2D top-down RPG with battles in the game.
`ds/icw_source/arcade.c`: the Holo Hits cabinet is renamed LAST DAYDREAM and is now a game, not one fight:
- a 33 x 33 forest map (trees, grass, walking lanes cut every four tiles, a start clearing and a shrine clearing at the
  far corner) drawn from above with flat quads on the top screen, the camera over the hero in both directions;
- D-pad walks the hero (arrows, sliding along trees), and a fight starts by itself after a while on grass; the lanes are
  safe, so a player can pick the route;
- the old turn battle is kept whole (FIGHT / STARFIRE 5MP / HEAL 4MP / DEFEND, slime, bats, golem, mirror knight, wyrm,
  dream eater) but is now drawn on the same field instead of the crystal-diorama;
- three wins open the shrine, walking into it ends the run with a wake-up screen and a score of 1500 + HP x 20; a loss
  ends the run as before; the bottom screen shows HP/MP, nightmares beaten, the shrine state and the message line.
Checked in DeSmuME with a debug build that boots straight into cabinet 3 (`arcade_free(sub, 3, 1)` in a copy of the ICW
tree; the repo's `main.c` is untouched): the map draws with the hero and the shrine (shots/icw_last_daydream_map.png),
an encounter starts a battle and a win returns to the map with the score (shots/icw_last_daydream_battle.png), and the
wake-up screen was seen with a build forced to that state. First look showed a stretched map at the far corner: the
tiles were drawn at absolute world coordinates, and past about four metres the DS vertex format lost precision. The
map is now drawn around the hero, which fixed it.
The shipped ICW ROM is rebuilt (1,860,996 B, links clean) and boots to its menu in DeSmuME. Shipped in
`ds/artifacts/icw_wrestling/icw_wrestling.nds`, `releases/NOTAREAL_ROMS.zip` (ROM and `arcade.c`), both 2026-12-09
download zips.
Not verified: the handheld, Joe's floor and the arcade room reached through the shipped ROM's own menus (the cabinet was
entered by the test build), and a full three-win run into the shrine was not played end to end.

## 2026-12-09 (late, 10) — Freebuff — ICW: the blue and grey walls come out of Jabroni Hawk
Owner: you never took the blue and grey walls out of Jabroni Hawk like I asked.
Checked first: no earlier commit ever removed them (`git log -S` on those colour values finds only the first import), so
the job was still open.
`ds/icw_source/house.c` (JABRONI HAWK GO SKATER PRO, the game on Joe's floor): the two grey side slabs (colour
150,150,160) and their nine painted murals, plus the blue wall behind the far deck (70,110,190) and its white top strip.
The JH billboard that hung on the blue wall stays, now on two steel posts over the deck. The park looks out at the
skyline and the grass; the play area still ends at `PARK_X`, which is a rule and never was a visible wall. The tan wall
at the near end (190,150,110) is not blue or grey, so it stays.
Checked in DeSmuME with a test build that boots straight into the skate game (`make DEFINES=-DSKATE_TEST` on a copy of
the ICW tree, main.c left alone in the repo): the same riding line with the walls in and out,
shots/icw_jabroni_walls_before_after.png (top: murals and grey wall; bottom: open sky). Both the test build and the
shipped ICW ROM build with BlocksDS (1,857,924 B, links clean) and boot in DeSmuME.
Shipped: `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `releases/NOTAREAL_ROMS.zip` (ROM and `house.c`), both
2026-12-09 download zips.
Not verified: the handheld, and the park inside the shipped ROM itself (a menu path to Joe's floor was not driven).

## 2026-12-09 (late, 9) — Freebuff — ICW: the women get a woman's figure
Owner: the women in ICW look like male bodies too much; they need bigger feminine curves, bigger chests, smaller waists
and wider hips.
What it was: every wrestler body came from the same lathe rings. The female rings were a slightly smaller copy of the
male ones (hip half-width 0.176 m against a 0.164 m male), so a woman read as a narrower man: straight waist, no bust,
nearly the same hips.
`ds/engine/wrestling/source/wrestler.c` (and the ICW game's copy in `ds/icw_source/wrestler.c`):
- pelvis: waist ring 0.112 m wide, hips 0.200 m, seat pushed back 0.022 m (male: 0.150 / 0.164);
- torso: waist ring 0.100 m (was 0.108 with a 0.124 m chest base), chest line 0.146 m, upper chest 0.138 m;
- a new `bust()` helper draws one forward half-ellipsoid per breast (0.152 m across, 0.092 m forward) in the top's
own colour, so the chest shows in a T-shirt, a singlet and from the side; it is skipped under overalls, whose bib
would cover it;
- thighs are wider (0.104 m top ring) and the legs sit further apart (0.108 m), so the hip flare runs into the thighs.
Cost: about 100 extra triangles per near-distance character and 24 per far one. Only the female body changes; the male
rings, arms and heads are untouched.
Checked: the wrestling engine ROM and the ICW game ROM both build with BlocksDS (engine 1,478,524 B; ICW 1,858,948 B).
`test_wrestle_ds.js` and `test_wrestling.js` pass (545 checks). In DeSmuME (headless, tools/dsrun.py) the create-a-
wrestler preview shows the female chest, the pinched waist and the wider hips next to the old body
(shots/icw_female_figure_before_after.png, left old, right new), and the ICW game itself boots to CREATE and shows the
same female body (shots/icw_female_icw_game.png).
Shipped: `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `releases/NOTAREAL_ROMS.zip` (ROM and `wrestler.c` source),
and both 2026-12-09 download zips.
Not verified: the handheld (RG DS Plus / DraStic) and how the body looks in the middle of a match at normal camera
distance; and no frame-rate measurement was possible on this machine.

## 2026-12-09 (late, 8) — Freebuff — Get Away Drivers: a middle ground between sharp and fast
Owner: last time we traded graphics for fps on Getaway Driver, and now it does not look the best visually; find a middle
ground between the start and now.
Where it stood: commit 95db80c drew the 3D scene at 106x80 and stretched it 3x (CR_DIV 3), with DRAWSEG 48 and QLOD 1.
The rest of the fps work (fast 32-bit present, 150 m car cut, fps-independent dt, adaptive LOD) stays.
`ds/engine/cruise64/source/render.h`: the scene divisor is now `RDIV` at run time (3 = 106x80, 2 = 160x120, 1 =
320x240) instead of a compile-time CR_DIV; `fb_half` is sized for the largest of the three, the upscale reads the live
divisor, and at RDIV 1 the scene draws straight into the screen buffer (no copy). The HUD and menus still draw at
320x240 in every mode.
`ds/engine/cruise64/source/main.c`: `DETAIL` 0/1/2 picks the size, draw distance (48 / 56 / 62 segments) and starting
QLOD (1 / 0 / 0); the adaptive draw-distance loop still scales back when frames run long. OPTIONS has a fifth row,
SCENE SIZE (LOW 106X80 / MIDDLE 160X120 / HIGH 320X240), left and right change it live, and the pick goes in the save
(`SV.pad2[0]`), so a copy of the ROM remembers it. A save from before the option gets MIDDLE.
Checked: host renderer frames at all three sizes for stage 0 (shots/getaway_scene_size_compare.png - the middle size
is clearly sharper: finer kerbs, dashed lines, car edges); `test_cruise64.js`, `test_getaway.js` (84/84) and the
cruise64 host sim all pass; ROM built with libdragon (4,198,400 B). Booted in ParaLLEl N64 here: the OPTIONS screen
shows SCENE SIZE / MIDDLE 160X120 and a race was driven at the middle size.
NOT verified: the console frame rate at each size. This machine reports emulator throughput, not N64 fps (the same ROM
measured 655-681 "frames/s" before and 631-676 after, which is emulator noise, not a game speed). The owner has to
watch the handheld and pick LOW / MIDDLE / HIGH on the options screen.

## 2026-12-09 (late, 6) — Freebuff — Convenience Store 64: people have personalities
Owner: NPCs should have personalities, some cower and some fight back when attacked, with funny, strange, vulgar or
wholesome lines for the unimportant ones. It should feel like real life.
`source/store_game.h`: six personalities in `PERS[]` (NERVE-RACKED GUY, HOTHEAD, STRANGE MAN, SMARTASS, KIND STRANGER,
LOUDMOUTH), each with five talk lines, three lines for being hit, three for fighting and two for cowering. `spawn_ped()`
gives every unnamed pedestrian one at random; named story characters keep their own lines. Talking (A) uses the
personality's line; a pedestrian near the player also speaks on their own now and then; a pedestrian hit by a car shouts.
Punching now goes through `ped_attacked()`: a hothead always swings back (2-3 hit points, walks you down, hits for 3-5),
a loudmouth usually does, the strange man and smartass sometimes; the nerve-racked guy and the kind stranger cower,
tremble for two seconds, say a line, then run. Fighters give up after a few seconds or past 14 m.
`source/st_scene.h`: a cowering body trembles.
Checked on the PC host: `tests/store64_npc_host.py` 10/10 (hothead fights and takes health, coward cowers and does not,
both speak under their own name, a kind stranger talks back with their line) and `tests/store64_crash_host.py` 11/11 still.
Looked at the frames: the HUD shows `HOTHEAD / I'LL FOLD YOU, BUDDY.` with a punch spark.
N64 ROM rebuilt (`nr_store64.z64`, 4,198,400 B) but NOT booted: no N64 emulator or handheld here.
## 2026-12-09 (late, 5) — Freebuff — Convenience Store 64: cars crash into people and each other
Owner: the cars have no collision and need crashing sprites and motion; today they drive through you.
What was found: traffic cars only pushed the player a little and never touched pedestrians; an NPC car never checked
other bodies at all, so it drove through the player's car; a hit had no picture and no reaction.
`source/st_fx.h` (new): five 16x16 indexed sprites built at boot (spark, glass, smoke, dust, bodywork chunk), drawn through
the normal sprite path with fog and lighting; own 48-entry lit palette per type and fog level, cached.
`source/store_game.h`: a car uses two bumper discs, so it cannot pass nose-first through another; contacts push the bodies
apart, bounce the player's car, stop the traffic car, add damage, make both hop and throw a crash burst. Any car reaching a
pedestrian knocks it down, throws it along the road with a slide and particles, and the body gets up later. A moving car
that reaches the player hurts them by its speed, throws them along the road and knocks them down (lying sprite, about a
second); a slow nudge steps them out of the bumper. Crashes shake the camera; damaged cars (over 20) trail smoke.
`source/st_scene.h`: particles are scene items (depth-sorted), car sprites use the new hop, the player sprite uses the lying
frame when down, the camera adds the shake.
Checked: host build clean; `tests/store64_crash_host.py` 11/11 (knockdown, damage, particles, car stopped, player slide,
pedestrian down and thrown, an NPC car that cannot pass through the player's car), between them 18 particles in a crash.
Also looked at the frames: frame 446 shows the red car at the bumper with sparks, smoke and the player on the road.
N64 ROM rebuilt from the new source (`nr_store64.z64`, 4,198,400 B, libdragon preview installed here) but NOT booted: no
N64 emulator or handheld in this session. Frame rate with 30 particles on screen is unmeasured.
## 2026-12-09 (late, 4) — Freebuff — Glorified Crew: the career save is on
Owner: the crew lock loses every unlock at power off, so make the DS save work before the lock stands.
Cause of the old freeze, found: BlocksDS's DLDI driver autodetects ARM7 or ARM9, and a driver that advertises ARM7 support is
handed to the ARM7. This ROM runs the kit's own ARM7 (`ds/arm7`: sound and pad mailbox only), so the ARM9 waited for a driver
that never started and every button died. DraStic also does not patch DLDI into homebrew (its readme), so FAT is now the
fallback, not the main path.
`skate3d.c`: `skate_save_open()` looks for the cart's save chip first (`cardEepromGetType`), the career record sits at offset 0
as one 64-byte block with magic and CRC, FLASH sectors are erased before the write and every write is read back; only with no
chip does it try `<rom>.sav` (`/glorified_crew.sav` when the loader passes no ROM path) and it sets `dldiSetMode(DLDI_MODE_ARM9)`
first. Stats page prints `(SAVED)` or `(NOT SAVED)`.
Also fixed: the shipped artifact had an empty game-data block (engine template copied straight out), so the ROM had no SKLV
campaign, mall or ASET. Rebuilt through `node ds/tools/build_soprano.js`: sections SKCF,SKPK,SKLV,SKCH,SKLM,ASET, 15,552 B;
no MUSC because the MIDI folder is not on this machine. `glorified_crew.nds` 558,460 B; N64 artifacts unchanged.
Checked: built with BlocksDS, ran headless in DeSmuME (py-desmume, installed here this session) for 1400 frames: boots, START
opens the menu, `LEVEL 1: NORTH CALDWELL`, `SKATER: TONY  (LOCKED)`, and the save attempts leave `sv_media` 0 without a hang.
Not checked: a real save - no DS emulator here writes a save chip or an SD card.
## 2026-12-09 (late, 3) — Freebuff — Glorified Crew: Tony-only start, gabagool unlocks, save test ROM
Owner asked whether the DS game still had the unlock system, the ending scene and a save; then asked for the save and the
lock to be turned on.
`ds/engine/skate3d/source/skate3d.c`: the crew now starts with Tony alone. A new `gb_full` bitmask marks the levels whose
gabagool is all collected; `sk_unlocked()` gives one more skater per such level (cap 5) and `levels_open()` keeps the mall
shut until all four are done. Title menu, level cycling, auto-advance after a run and the results screen all use them.
`gb_full` is stored in the top half of `SV.full`, so older saves still load. Tony-only menu shows `SKATER: TONY (LOCKED)`.
Save: the record and `<rom>.sav` code existed but writing was off, because `fatInitDefault()` at boot froze input on the
owner's handheld with the kit's ARM7 (WP-7.5). This session does not flip it blind: a second ROM built with
`-DSK_SAVE_TEST` calls `fatInitDefault()` in the new `skate_save_open()` and uses `/glorified_crew.sav` when the loader
passes no ROM path. Testing whether that hangs is the owner's call.
ROMs: glorified_crew.nds 553,340 B and glorified_crew_save_test.nds 556,412 B, both link clean. Shipped in ds/artifacts,
the release pack and the quick download. Neither ROM was run: no DS emulator here.
## 2026-12-09 (late, 2) — Freebuff — Cruisin' the Planet rewritten toward the Getaway game
Owner: the ICW racing minigame should work more like his Getaway driver game, with better scenery and cars, and feel like
a real racing game.
arcade.c: the cruise section was rewritten. Handling from the Getaway car table (ds/kit/nrphys.js, sedan): 5 gears,
165 km/h, accel 24, brake 10, grip 0.91, 30 deg steering, plus slip and a handbrake on L. Added a 3-2-1-GO countdown,
seven rivals with a live place, checkpoints worth +20 s (every third clears the stage), gears on the HUD, off-road grip
and top-speed loss, a bump that scrubs speed, new car models (wedge nose, cabin, glass, lights, spoiler, wheels, shadow),
a road with lane lines, kerbs, rumble strips and guard rails, and three scenery sets (trees and green skyline, cacti and
dunes with a low sun, lit buildings and street lamps with a moon).
Built: icw.nds 1,846,660 B, links clean. Shipped in the release pack, the quick download and ds/artifacts.
Not verified: no DS emulator here, and this ROM still comes from the older tree in the pack, not the owner's own ICW tree.
## 2026-12-09 (late) — Freebuff — Jabroni Hawk look and moves, Hounds enemies
Owner: improving Jabroni Hawk should have been more realistic tiles, new moves and gameplay closer to Tony Soprano Pro
Skater, and the Hounds minigame should have zombie and alien enemies that look like the 2D Hounds characters in 3D.
house.c: the park floor now has a tone per slab from a hash, grout joints, six oil stains and four tyre streaks; added a
powerslide (DOWN + B, links tricks, 40 pts) and a revert (L within 12 frames of landing, 60 pts, keeps the combo open);
a landing now holds the combo open for 18 frames instead of banking it at once; push 0.20 / 0.010 and a higher ollie.
hounds.c: two new enemy kinds - infected from wave 2 (shamble, arms out, 3 hits, 200 pts) and aliens from wave 3 (keep
their distance and spit orbs, 2 hits, 250 pts). Both are real 3D wrestler bodies from npc_look/build_look in the 2D
game's INFECTED_PAL / ALIEN_PAL colours. arcade.c: the card says drones, infected and aliens.
Built with BlocksDS: icw.nds 1,841,540 B (was 1,837,444), links clean, header unchanged. Shipped in the release pack, the
quick download and ds/artifacts/icw_wrestling/, with house.c, hounds.c and arcade.c updated in the pack.
Not verified: no DS emulator here - none of this was seen running.
## 2026-12-09 (night, later) — Freebuff — Jabroni Hawk: stuck in the mural wall
Owner: the player gets stuck in the wall with the paintings, breaking the game.
Cause found: the two coping grinds in RAILS ran x -18..18 while the mural walls stand at x +/-18, so a grind could end
inside the wall; the boundary rule only refused the move and never pushed the skater out, so the run was dead and the
camera sat inside the mural (this is also what "walls everywhere" was).
Fix in ds/icw_source/house.c: coping rails stop at x +/-17.1, new park_bounds() runs every frame in ground/air/grind/bail
and pulls the skater back inside, and a wall hit now slides along the wall instead of freezing.
Built the ICW ROM again from the pack tree (arm7 + rom, icw.nds 1,837,444 B, links clean). Shipped in the release pack,
the quick download and ds/artifacts/icw_wrestling/, with the three source files in the pack updated to match.
Not verified: no DS emulator here, so the fix is compiled in but unwatched; and this tree is not the one the 2026-12-08
ROM came from (47 KB smaller), so if the park still draws wrong the real ICW source tree is still needed.
## 2026-12-09 (night) — Freebuff — the rebuilt ICW ROM is withdrawn
Owner: walls everywhere on Jabroni Hawk, impossible to play. That is the ICW ROM rebuilt here earlier today from
NR_ROMS/Source/icw_wrestling_ds plus the newer house.c/theme.c/icw.h. It linked clean, but it was never run, and the
park draws wrong.
The source tree in the pack is not the tree the working ROM came from (37,444 bytes smaller than the shipped 1,884,540 B
build, and the whole park drew differently), so the rebuild is not a safe drop-in. Withdrawn: the 2026-12-08
icw_wrestling.nds is back in releases/NOTAREAL_ROMS.zip, the quick download and ds/artifacts/icw_wrestling/, the three
source files in the pack are restored, and NR_ROMS/STATUS.md, downloads/README.md and docs/ICW_FIXES.md now say so.
The Jabroni Hawk changes stay in ds/icw_source/house.c and are not shipped.
Next: get the real ICW build tree from the owner, re-apply the changes there, build and test before shipping.
## 2026-12-09 (later) — Freebuff — Somari Maker: the door clears its wall, and a Sonic x Mario art pass
Owner: on the levels I fixed, using the key makes the door go but the wall comes back, so the level cannot be finished;
the blocks must go with the door. And: items, power-ups, ground, background and world objects should look both Sonic and
Mario.
Cause: the key+door chunk lands next to the boss arena arch, so only the two door cells cleared. Fixed twice over:
mk_levels.h draws no arch at all when the door is at the arena mouth, and mk_game.h's new clear_gate() clears the door
run, any door beside it, and up to six hard/brick/used blocks stacked above it.
Checks: tools/maker_level_audit.py -> 0 sealed columns before and after every gate opens; tests/somari_levels_check.c
(340 levels) carries a new after-the-door check and reports problems 0; test_somari_maker 41/0; test_kit 50/0;
test_build_stamp 14/0. Engine rebuilt with BlocksDS, ROM 512,380 B, new art bytes confirmed inside the .nds.
Art: new tools/art_blend.py repaints art.bin in place (same 251,712 B, so mk_atlas.h offsets hold): Green Hill checker
ground with a Mario grass cap, brick/hard/? with checker shading, the coin is a gold RING, mushroom / item monitor / star
redrawn, bush, tree, dead tree, weeds, coral, tomb and the door restyled, and every background gets Mario clouds over a
Sonic checker hill. Preview sheets: artifacts/somari_maker/art_preview.png and _bg.png.
Not verified: no DS emulator here, so neither the door fix nor the new art has been seen running.
## 2026-12-09 (late) — Freebuff — ICW: Python is now Viper
Owner: change Python's name to Viper everywhere he is mentioned in the ICW game.
The name lives in three places: the cast table (cast.c, the `Def.name` field the select screen, the in-match
name plate and the HUD draw from), the story text lines that say "Python", and code identifiers plus comments.
Changed: `ds/icw_source/cast.c` and `engine/wrestling/source/cast.c` now say "VIPER"; `C_PYTHON` -> `C_VIPER` and
`SKIN_PYTHON` -> `SKIN_VIPER` in both trees; comments in match.c/intro.c; and in the pack source
(`NR_ROMS/Source/icw_wrestling_ds`) the same files plus `story/*.txt` and the generated `story_gen.h`.
The ROM was NOT rebuilt (the pack tree is still not the tree the working ROM came from). Instead the shipped
`icw_wrestling.nds` was patched in place, so no game code moved: the 8-byte name field "PYTHON\0\0" became
"VIPER\0\0\0", and each of the 12 story strings was rewritten as "Viper" with its tail shifted one byte left and
NUL-padded (the following literal is untouched). Same 1,846,660-byte file, same ARM9 code.
Checked: the patched ROM has 0 bytes of "Python"/"PYTHON" and 12 "Viper" plus the "VIPER" name field; every literal
still ends in a NUL and the next literal is intact; the shipped HUD image (hud_gen.bin) has blank name plates and
draws names at run time, so no bitmap art carries the name. The template ROM `engine/wrestling/nr_wrestling.nds`
got the same name-field patch. Release pack, quick download and the updated ROM zip carry the new ROM.
Not verified: no DS emulator here, so the ROM was not booted and the select screen, HUD and story text were not seen.
## 2026-12-09 (late, 2) — Freebuff — ICW: Cannolino's Quest is now Triple T's Carved Quest
Owner: rename Cannolino's Quest to Triple T's Carved Quest and give the hero a wooden-log look (he sent a
"wooden log hero" sheet as the reference; the link needs a login, so the art follows its title).
The title lived in four places and the hero is drawn in code, not from a sprite sheet, so this was a source change
and a real rebuild - not a byte patch. First proved the pack tree is the tree the working ROM came from: the pristine
`NR_ROMS/Source/icw_wrestling_ds` built byte for byte to the shipped 1,846,660-byte ROM (sha256 52cdb8dd…). So the
earlier broken build was the mixed tree, not the pack.
Changed: `rom/source/arcade.c` title, tagline hint (B CHISEL) and the shooter hero block - a bark trunk with a
cut-wood face, grain rings, two carved eyes, a mouth, log-stump feet, a chisel in the hand and a leaf sprig, plus
wood-chip shots; `interior.c`, `rooms.c`, `world.c` title strings and the toy table/$5 bin texts (no "Cannolino" is
left in the ROM); `tools/gen_world.py` draws the cabinet marquee "TRIPLE T" and a carved-log attract sprite.
`rom/data/cab_6.bin` regenerated with the pack's own pal_convert.py (8bpp, 4,612 B, same size as before).
Built with BlocksDS: icw.nds 1,847,684 B, links clean, only the two pre-existing warnings in interior.c.
Checked: the new ROM has no "CANNOLINO"/"Cannolino"/"Cannolino's" bytes, three "TRIPLE T" strings, and the cabinet art
preview shows the new marquee and log sprite. Source also updated in `ds/icw_source/arcade.c`. Release pack, quick
download and the updated ROM zip carry the new ROM and the changed pack sources.
Not verified: no DS emulator here, so the game was not booted and the hero, the arcade menu and the attract screens
were not seen running; the hero image I checked is a mock drawn from the same quad coordinates, not a frame of the ROM.
## 2026-12-09 (late, 3) — Freebuff — ICW: the princess is a cappuccino ballerina, the log hero gets the sheet's look
Owner put the two reference sheets on main ("Wooden Log Hero Animation Sheet.png" and
"5e8191b7-b8f4-4c24-955f-b1423ed0dc44.png", a cappuccino-cup ballerina) and said the result may be close, not exact.
Arcade hero (`plat_draw`, shooter branch): redrawn from the sheet - a tall upright log with a slightly narrowed
rounded top, two grain strips, big white eyes with dark pupils and brows, a wide smile, twig arms and legs with feet,
and a wooden rifle (stock, barrel, muzzle) held forward with B firing wood chips.
Princess (`'F'` goal tile): the flag pole is gone. Pirouetta now stands at the level end as a cappuccino-cup ballerina:
cream cup head with a shaded side and a handle, coffee and foam rim with a latte swirl, big eyes, blush and a smile,
pink leotard, three tutu frills, pink tights with a pointed toe out to the side, two pale arms and a small gold tiara.
Only the y == 2 tile draws her, so she stands on the ground instead of stacking up the pole.
Built with BlocksDS from the pack tree: icw.nds 1,848,708 B, links clean. Checked: no "CANNOLINO" text remains, three
"TRIPLE T" strings, and the ROM carries the new title. Both mock-ups (hero, princess) were drawn from the same quad
coordinates as the C and looked right. Source mirrored in `ds/icw_source/arcade.c`, pack source and ROM updated, plus
the release pack, quick download and the updated ROM zip.
Not verified: no DS emulator here, so the sprites were not seen in the game, and the game was not booted.
## 2026-12-09 (late, 4) — Freebuff — ICW: Viper Bros hero from the sheet, and five photo face wraps
Owner put the new pictures on main: "viper bros.png" (a man in a dark navy tracksuit with white side stripes, white
sneakers and a big head) plus five face pictures - "viper (2).jpg", "drvane.jfif", "squid.jpg", "michelle.jpg",
"rebecca.jpg". He said the result may be close to the sheet, not exact.
Viper Bros hero (`plat_draw`, the non-shooter branch): the green coil is gone. The hero is now a running man in a dark
navy tracksuit with a zip, a collar, white stripes down both sleeves and both legs, white sneakers, and a big brown
head with short hair, sideburns, brows, eyes, a nose, a mouth and a goatee. B still runs and A still jumps (the
controls and the crawdad enemies did not change).
Face wraps (`tools/gen_faces_photo.py`): the five pictures are now real photo sources in `refs/photos`, with their
eye positions measured from each picture. Viper, Dr. Vane, Squid, Michelle and Rebecca are cut from those photos,
kept with their old hair (Viper short and dark, Vane long grey, Squid short blond, Michelle and Rebecca dark) and
their body skin tone is sampled from the new face. The other nine faces are still built from the earlier wraps.
Also found and fixed a lost rename: this build tree still said PYTHON in `cast.c`, `icw.h`, `main.c`, `match.c`,
`intro.c`, `world.c`, `story_gen.h` and the three story scripts, so the Triple T build had the old name on the name
plate. The rename is applied in the tree and the story text is regenerated by `tools/gen_story.py`.
Built with BlocksDS: icw.nds 1,850,756 B, links clean. Checked in the ROM: 0 "PYTHON", 2 "VIPER" (name plate and the
cabinet title), 12 "Viper" story strings, 0 "CANNOLINO", 3 "TRIPLE T". Mock-up of the hero drawn from the C quad
coordinates looked right; the five face wraps were looked at as a picture sheet. Source mirrored in `ds/icw_source`,
pack source, ROM, release pack, quick download and the updated ROM zip.
Not verified: no DS emulator here, so the hero and the faces were not seen in the game, and the game was not booted.
The Convenience Store (GB) copy of Viper Bros was not changed; only the ICW DS cabinet was.
## 2026-12-09 (late, 5) — Freebuff — ICW match: submissions, tap-outs and a lockup counter
Owner said the wrestling felt basic and asked for more moves.
Submissions (`ds/icw_source/match.c`, mirrored in the pack source): press B next to a downed rival and lock a hold.
UP+B is an ARM BAR, LEFT or RIGHT+B a LEG LOCK, DOWN+B a SLEEPER HOLD. The holder kneels and keeps the pressure on
(1 damage every 30 frames); the defender mashes A or B to fill a 60 point escape meter, worth 6 per press. After 150
frames without an escape the rival taps out and the holder wins ("ARM BAR - TAPPED OUT" and the like). Near the ropes
the hold breaks after 40 frames unless the match is NO DQ or STEEL CAGE, and the holder can press B or X to let go.
Lockup counter: press A in the first 8 frames of a lockup and you take it over, flash "COUNTERED THE LOCKUP", deal 4
damage and gain 10 spirit. The CPU tries the same reversal at random, and goes for a submission of its own when the
player is under 70 health. The bottom-screen hints now list B+DIR: SUBMISSION HOLD, ARM BAR / LEG LOCK, and the
let-go control.
Also fixed the motion class table in `draw_people`: it had 24 entries for 27 states, so the boot, spear and top-rope
states read past the end of the array. It is now a designated initializer sized to the state list, and the two new
submission states are in it. A tap-out win also lets go of the hold and stands the winner up, so the win pose plays.
Built with BlocksDS: icw.nds 1,852,804 B, no errors or warnings. Checked in the ROM: the new strings are present
("SUBMISSION HOLD", "ARM BAR / LEG LOCK", "TAPPED OUT", "COUNTERED THE LOCKUP", "ESCAPED THE HOLD", "ROPE BREAK"), and
0 "PYTHON". Packs, release zip, quick download and updated zip refreshed and tested with unzip -t.
Not verified: no DS emulator here, so none of the new moves were seen on screen and no match was played. The escape and
tap timings (150 frames, 60 points) are a first guess and need a play test.
## 2026-12-09 (late, 6) — Freebuff — ICW No DQ: chairs and a kendo stick
Owner asked for pick-up weapons in the No DQ match: chairs and sticks to hit with, the object gone after three
strikes, and the wrestler who takes the blows starts bleeding.
`ds/icw_source/match.c` (mirrored into the pack source): four props lie near the ropes in a No DQ match - two steel
chairs at (1.55, 1.65) and (-1.55, -1.65), two kendo sticks at (1.85, -1.55) and (-1.85, 1.55). Each prop has three
states: on the mat, in hand, broken. Stand within 0.9 m of a free prop and press X to pick it up (the X action checks
for a prop before it blocks or taunts), then A swings instead of striking. A swing is a 34 frame animation (wind up,
down) that lands 13 damage plus a knockdown. Each landed blow raises the holder's hit count; the third blow shows
"THE CHAIR BROKE!" or "THE STICK SNAPPED!", removes the prop for the rest of the match and adds 4 damage. Any blow
sets the victim's bleed flag, so the wrestler stays bloody until the bell. A wrestler who is knocked down or put on
the mat drops what he holds, and the prop drops where he stood.
The CPU goes for the props too: in a No DQ match it walks to the nearest free one, picks it up and swings when close.
New poses P_SWINGW/P_SWING, new state S_SWING (in the standing, attacking and motion-class tables). Bottom-screen
hints now say "X: PICK IT UP / STEEL CHAIR", "A: SWING THE WEAPON / THREE HITS AND IT BREAKS". Drawn with
draw_props() (mat objects) and draw_wear() (chair or stick in the hand, blood marks on the face and chest), both
built on the same transform chain as draw_wrestler so they sit on the body.
Built with BlocksDS: icw.nds 1,856,900 B, no errors or warnings. Checked in the ROM: "STEEL CHAIR", "KENDO STICK",
"PICKED UP THE", "THE CHAIR BROKE!", "THE STICK SNAPPED!", "X: PICK IT UP", "A: SWING THE WEAPON" are present, and
0 "PYTHON". Release pack, quick download and updated ROM zip refreshed and tested with unzip -t.
Not verified: no DS emulator here. The props, the swing animation, the blood marks on the head and the pickup range
were not seen on screen. The drawn size and placement of the chair and stick are a guess from the code's own scale
(the money-in-the-bank cart uses the same coordinate pattern) and may need nudging after a play test.
## 2026-12-09 (late, 7) — Freebuff — Somari Maker: whole-word, stylised touch buttons
Owner asked for touchscreen buttons that show whole words and look like buttons instead of plain boxes with text, to
make building levels as easy as possible.
`ds/engine/maker2d/source/main.c`: new button painter `bevelled()` (drop shadow, black outline, top shine, bottom
shade, gold accent line) and `ctext()` (hard-outlined centred letters). `btn()`, `btn2()` and the new `btni()` (icon
plus word) all use it, and a tap sets `flash_x`/`flash_y`/`flash_t` so the button under the stylus sinks for a few
frames. Every screen that already used `btn()` (menu, slots, settings, campaign, keyboard, challenge, credits, result)
got the look for free.
Whole words: tabs are now GROUND, BLOCKS, ITEMS, ENEMIES, BOSSES, GADGETS, SPIN, PIECES (`TAB_NAMES` in `mk_art.h`),
shown four at a time with `<` / `>` arrows and `static int tabpage`; both tab hit tests were updated. The keyboard says
DELETE / CLEAR / DONE, and the slot confirm says ERASE?. The tool row keeps its 23 px icons (no room for words), so the
status bar now names the tool: "PEN: GROUND", "ERASE: TAP A TILE", "FILL: PAINT THE ROW", "STAMP: TAP TO COPY / PASTE",
"MOVE: DRAG THINGS", "HAND: DRAG TO SCROLL". A HELP button at (210,178) opens a help card listing every tool in plain
words; any tap closes it. The editor top bar's clipped "X=FROM HERE" became "X: PLAY".
Built with BlocksDS: nr_maker2d.nds 514,428 B, no errors, and `ds/tools/build_somari_maker.js` patched the banner into
`ds/artifacts/somari_maker/somari_maker.nds`. `node ds/tests/test_somari_maker.js` 41 passed, 0 failed.
Seen in the DeSmuME harness (this machine does have one: `LD_LIBRARY_PATH=/tmp/nremu-libs/usr/lib/x86_64-linux-gnu
/tmp/nremu-venv/bin/python ds/tools/dsrun.py ...`, taps need about a 6 frame hold): title, menu, slot list, the editor
with the new tabs, page two (BOSSES/GADGETS/SPIN/PIECES), the item bar, "PEN: BOSS: HOPPER" and "PEN: BRICK" in the
status bar, the help card, the course settings rows and the name keyboard with DELETE / CLEAR / DONE. Painting a brick
tile worked and the guide lines drew. First version had the help-card lines too long (cut at the card edge) and the
`btn2()` sub-line sitting on the accent line; both were fixed and re-checked. ROM built and booted in an emulator, not
on the handheld; no save was made.
## 2026-12-11 — Freebuff — Jabroni Hawk: a build path, a way in, and its air combo tested
Owner: "Jabroni Hawk still can't be tested because there is no way to build it or reach it in the ICW ROM. Give it a
build path and a way in, then run the same mid-air combo test on it that you ran on Tony and tell me what you saw."
Build path. The full tree was only in the release pack (`NR_ROMS/Source/icw_wrestling_ds` inside
`releases/NOTAREAL_ROMS.zip`); `ds/icw_source` had the game code but no Makefile, no `data/` and none of `world.c`,
`interior.c`, `snd.c`, `save.c`, `story_gen.h` or `skin_gen.h`. All of them are now in `ds/icw_source` (`source/`, `data/`),
plus a new BlocksDS `Makefile` (NAME icw, BINDIRS data, `ARM7ELF ../engine/arm7/arm7_minimal.elf` with a rule that builds
it on demand). One data file was missing even from the pack, `fc_thief.bin`; `tools/gen_faces_photo.py` rebuilds it from
the owner's `thief.jpg` and the other 14 faces come out byte-identical. `make` writes `icw.nds`, 1,907,076 B, the same size
as the shipped ROM. `snd.c`'s include path was fixed for the new layout (`../../shared/mailbox.h`).
Way in. `main.c` has a fifth menu entry: a JABRONI HAWK bar drawn in the footer strip (gold when picked, touch hit box
4,166 248x24, D-pad reaches it, A opens it). `house.c` gains `jabroni_hawk(u16*, int)`, which sets the bottom screen and
calls `skate_run()` at once; Joe's house in story mode is untouched.
Input bug found on the way. X, Y and the revert did nothing in the ROM: `scanKeys()` on the ARM9 cannot see X/Y (they are
in the ARM7 keypad register), and libnds's `setTransferInputData()` hook did not put them in the ARM9 key state. `ui.c`
now takes X/Y from the shared mailbox every frame (`pad_xy_now/down`) and merges them in `keys_held()`/`keys_down()`; the
seven game files that called `keysHeld()` call `keys_held()`.
Test. New `ds/tools/jabronibot.py` boots the ROM in py-desmume, skips the intro, picks JABRONI HAWK from the menu and
plays a sequence. Seen in DeSmuME: the menu with the bar (shots/icw_menu_jabroni.png), the park with the run HUD
(shots/icw_jabroni_park.png), one air holding `196 x 3` `OLLIE + KICKFLIP + INDY` with the skater off the ground and his
shadow below him (shots/icw_jabroni_air_combo.png), then `PERFECT LANDING`, `349 x 4 = 1396` and SCORE 1396
(shots/icw_jabroni_air_banked.png). A vert-ramp air was attempted and bailed when the flip went in late, which is the
game's own rule; that shot was not used.
Shipped: `ds/artifacts/icw_wrestling/icw_wrestling.nds`, `downloads/ROMs_2026-12-11/roms/NDS/ICW Indie Promotion.nds`,
`downloads/Notareal_ROMs_all_2026-12-11.zip` and `releases/NOTAREAL_ROMS.zip` all carry md5 `c77f5d49`, checked after
packing. NOT VERIFIED: the handheld; X (grind, lip trick) and the revert; the vert-ramp air; Joe's room walk on the
shipped menus.

## ICW: camera, car, road places, vert ramps, Dirt Road Brawler
- `world.c`: camera follows the facing (7.5 back / 4.8 high on foot, 9.5 / 5.8 driving) and pulls in near walls, so building doors and signs stay in view. A driveable pickup (A to enter and leave) with gas, brake, reverse, steer and building collision. Eight places joined in four pairs; driving to a road end loads the partner place and puts the car at that end. Seen on the emulator: the wheel, 25-64 km/h, and Lakewood -> Route 9 Truck Stop.
- `house.c`: vert camera rises and pulls back over the wall, vert air scores VERT AIR / BIG AIR, a release in the top of the wall gives a vert pop. Seen: BIG AIR + PERFECT LANDING, ACID DROP.
- `arcade.c`: Dirt Road Brawler has a title screen, a fighter select and an eight-fight gauntlet with two health bars, a clock, round pips and FIGHT n OF 8. Seen: coin panel, title, select, fight HUD.
- Known gaps: the select screen draws no fighter portraits and LEFT/RIGHT did not change the pick in the test; the console text rows still show leftovers at the top of the select screen.

## Legend of Stevie: Anbernic Slate tabs, ridable horse, Notareal start and save slots (15 December 2026)
- `ds/engine/stevie3d/source/main.c`: bottom screen starts as inventory only. Living Old Man Steve stands 3 m from spawn;
  talking with A gives the Anbernic Slate. With the slate, SELECT and the touch tabs cycle `INV MAP SHRN LEVEL TUNE
  STORY`; before it, MAP and SHRN are locked and skipped. Four shrines (Plateau, Grove, Ridge, East, +25 stamina each),
  explored 5x5-sector map, four-shrine list with distance/direction. Wild horse at (10,24) unlocks at 25% journey
  progress: A tames/mounts, X gallops, A dismounts, B jumps; camera pulls back. Tune page gained HORSE UNLOCK % and
  HORSE SPEED rows (60 rows). Boot shows the shared Notareal logo bitmap with the game title, auto-moves to a three-slot
  save menu; slots have summaries, load/new, X-X erase, touch. Save schema is now 224 B settings + 3 x 96 B slots =
  512 B with checksums, type 2/3 page addresses and RAM mirror when no chip; old STV4 migrates to slot 1.
- Seen in DeSmuME: boot logo -> slot menu; new-game inventory with no slate; SELECT skipping map/shrines pre-slate;
  Steve dialogue + slate; all six pages; map and four shrine rows; horse locked below 25% and tamed/ridden at 28%;
  gallop movement; pause-B saving slot 1; slot 2 new then saved; slot 1 reload restoring slate/horse/chest/shrine;
  slot 3 save and X-X erase; tune horse rows editing and settings bytes. Shots: `shots/stevie3d_*.png` (start logo,
  slots, inventory before/after slate, map, shrines, riding, tune horse, saved slots, shrines loaded).
- Shipped: `ds/engine/stevie3d/nr_stevie3d.nds` 252,804 B md5 `68b6e2a3e2146b6ad5c97148fad43ded`, copied to
  `downloads/ROMs_2026-12-15/roms/NDS/Legend of Stevie.nds` and the 15 December zip. Not verified: RG DS Plus, sound,
  real-pad play, chip types 1/2/3 across a restart, old STV4 migration on real chip bytes.

## Convenience Store DS: full Game Boy story with the 64 look, borrowed DS extras (18 December 2026)
- New engine `ds/engine/storeds` (BlocksDS, mode-5 256x192 both screens): reused store64 core/headers (`store_data.h`,
  `store_story.h`, `store_art.h`, `st_scene.h`, `st_fx.h`, `store_songs.h`) and ported world renderer (`st_gfx.h`),
  bitmap interiors (`st_bm.h`), DS HUD/title/card/ending/pause + SaveRec (`store_game.h`), PSG music (`music_ds.h`),
  platform panel/touch/save (`main.c`) with the kit ARM7 mailbox. Borrowed extras: Moonlight Holler produce in Quick Mart
  (X, +$3 once per game day) and three Holo Hits cabinets (Viper Bros, Pillman, Last Daydream, B in room 11) with saved
  high scores; save pattern + snd.c + panel/touch pieces from maker2d/ICW.
- Fixed two real DS bugs found with headless DeSmuME: mode-5 pixels need palette bit 15 set (bit clear = black screen),
  and libnds `keysHeld()` phantom X/Y/TOUCH bits under the emulator made X/Y look held forever (now only face/shoulder
  buttons from keysHeld, X/Y/pen from ARM7 `snd_keys`). Performance: `-marm` compile (after the BlocksDS include), fixed-point
  wall fill with reciprocal tables, 128x96 world buffer, 64-bit fb stores, frustum culling, glow cache/incremental disc,
  u32 rect fill, fast radar, panel/DMA skip when panel signature unchanged: title frame went ~161 ms busy -> ~60 ms
  (~4 vblanks, ~15 fps in the emulator).
- Seen on the shipped ROM in headless DeSmuME (`ds/tests/store_ds_probe.py`, 38/38 PASS, screenshots reviewed in
  `ds/artifacts/convenience_store_ds/screens/`): title within 2 s with both screens drawn and music, touch START ->
  card -> intro dialog -> beat 1, physical/touch walking, Quick Mart entry + MH produce once per day, Holo Hits + arcade
  menu + all three cabinets, arcade save (RAM mirror), pause, touch pause/A, CONTINUE title + restore (SaveRec re-seeded
  after reset because headless DeSmuME reports no cartridge chip to libnds). Host bot with `ST_BOT=1 ST_PICK=0..2` logs
  all 31 beats and reaches GS_END for all three picks. Bottom-panel truncations/overlaps fixed after viewing shots.
- Shipped: `ds/artifacts/convenience_store_ds/Convenience Store DS.nds` (1,993,092 B, md5
  `677464ccd3c88df8184293896ca6d3c2`), copied into `downloads/ROMs_2026-12-15/roms/NDS/` and rebuilt the zip
  `downloads/Notareal_ROMs_all_updated_2026-12-15.zip` (8,673,524 B, md5 `2b3119b0f1f8476f5045457f53c793d4`, `unzip -t`
  clean, ROM inside md5 matches). NOT verified: RG DS Plus, DraStic, sound by ear, real-pad play, full hand-played run,
  hardware frame rate, cartridge EEPROM/SD persistence across a real power cycle.
