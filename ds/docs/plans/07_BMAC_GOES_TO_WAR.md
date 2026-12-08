# Bmac Goes to War: polish plan

Sources distilled: `docs/BMAC64_ENGINE_GUIDE.md` (full log, §1-§10), owner's wishes (memory: Call of Duty/Halo-style combat game
with story mode, unlockable missions and a zombie mode; Halo-style large-map warfare; Tekken melee as reported in the guide).

## 1. What the owner asked for
- **2026-12-07 (exact): "Bmac Goes to War is supposed to feel like a mashup of Halo 2, Call of Duty Advanced Warfare, and
  Tekken 6 ... make it feel like a real game rather than something cobbled together."** These three are the references from
  now on; earlier docs said "Call of Duty, Halo and Tekken" without versions, and the studio build borrowed Halo: Reach
  armour abilities and Black Ops perks/killstreaks — those are the wrong games and are re-themed below.
- Graphics and movement as true to **Call of Duty, Halo and Tekken** as the engine can manage; both versions (studio and N64)
  playing the same mix, with the original security-company story. Earlier idea (memory): a CoD/Halo-style **DS** combat game with
  story mode, unlockable missions and a **zombie mode**. Story set in post-apocalyptic Northern California.

## 2. What exists now (`engine/bmac64`: `source/bmac.c`, `bm_data.h`, `bm_gfx.h`, `host.c`, `n64/hal_n64.c`; studio `kit/nrarcade.js`)
- Complete flow: title, prologue (convoy for a private security company, transport goes down, Kane sells the company's
  routes), four briefed missions, boss Colonel Kane, ending, pause/start menu (MISSION / CONTROLS / MOVE LIST tabs), game over/retry,
  mission select with medals, career (EEPROM 16 bytes `BMCS`, bronze/silver/gold: `MEDAL_SILVER_BASE 900`, `MEDAL_GOLD_BASE
  1500`, `MEDAL_STEP 250`; studio `localStorage nrarcade.career.<key>`).
- Levels generated: burnt suburb, gutted data centre, fortified market (forts per faction), Fort Kane (burnt overpass, gated
  freeway yard); tiles T_BURNT, T_FORT_A/B, T_RACK, T_COOL, T_DEBRIS; BFS connectivity; flow-field pathing; `los()` now treats
  every solid tile as cover (fixed the Fort Kane stall: bot clears whole campaign, END state 7, frame 11805, score 14440).
- Enemies grunt/heavy/sniper (laser telegraph)/Kane (grenades, faster below 50%); squad Sgt. Ruiz and Doyle (follow, shoot, revive,
  "COVER ME, I'M RELOADING!").
- Arsenal (Halo-style): MA5B, BR55 (3-round burst), M6D, M90, SRS99 (scope), M41 SPNKR (rocket + splash), M7 SMG, Needler
  (homing, supercombine), Plasma Rifle (heat/vent), Energy Sword (lunge). Tekken book: 1/2/3/4 limbs, f/d/b, 1+2 suplex, b+1+3
  parry, strings, two launchers, juggles, ten-hit finisher (1,2,1,2,3,4,3,4,2,1+2); parity with studio checked by `test_bmac`.
- Situational finishes: AIR CATCH 700 / GROUND FINISH 500 / WALL SLAM 550 / EXECUTION 400 (N64; studio 400/300/350/250), slow-motion
  beat (`EXEC_SLOW 18`), per-setup cameras, impact sounds; ash, embers, warm/cold grades, battlefield dressing; operator models
  (helmet, goggles, plate carrier...), modern HUD (compass, segmented health, ammo/heat, kill feed, hit markers, combo counter,
  vignette, scope); first-person fists overlay; hit-stop, damage numbers, recoil, mag drop, brass.
- Renderer: integer rasteriser, world 160x120 doubled; ~21 fps emulator at spawn before the detail pass (~363 polys with 3 close
  characters after; not re-measured). ROM rebuilt 2026-12-07 (2,101,248 B, sha256 `739ede66...99399e`).

## 3. Defects and gaps
1. The rebuilt ROM has **not been run in an emulator or on hardware** (menus, medal card, career tab, sight fix unseen).
2. Difficulty too easy (bot clears mission 1 undamaged). Sound: two square voices + noise.
3. Not in the kit's visual editor for the N64 build (edit `bm_data.h` + rebuild); studio Arcade tab edits the studio build.
4. No PSX build; no zombie mode on N64; no DS version.
5. Save survival on a ParaLLEl core restart unverified (needs `.srm/.eep`).

## 4. Where it is versus the three named games (gap analysis)
| Reference | What defines it | What Bmac has | Gap to close |
|---|---|---|---|
| **Halo 2** | Recharging shield with a delay, pop and flare; health under it; dual wielding (SMG + plasma rifle/needler); melee lunge and the sword lunge; frag + plasma (sticky) grenades; vehicles (Warthog, Ghost) and boarding; enemy factions with personalities (Grunts panic and flee when their Elite dies, Jackals with shields, Elites dodge and roar, Brutes go berserk); plasma pistol overcharge; checkpoints; difficulty Easy → Legendary; skulls; the Arbiter's active camo; big set pieces | Halo arsenal names (MA5B, BR55, M6D, M90, SRS99, SPNKR, M7, Needler, Plasma Rifle, Energy Sword), shield regen, sword lunge, needler supercombine, plasma heat | dual wielding, sticky plasma grenade, overcharge, shield pop/flare/recharge sound, enemy factions with Halo 2-style behaviour (current enemies are grunt/heavy/sniper soldiers only), vehicles, difficulty tiers + skulls, mid-mission checkpoints, set-piece moments |
| **CoD: Advanced Warfare** | Exo suit movement: boost jump (double jump), boost dodge, slide, exo slam, wall/edge climb; exo abilities (cloak, overdrive, shield, hover, sonic/stim); aim-down-sights, recoil patterns, hit markers, kill feed; threat grenade, smart grenade, drone; Pick-13 loadouts and scorestreaks; cinematic campaign briefings, mission variety (stealth, chase, defend); weapon attachments; futuristic HUD | modern HUD (compass, segmented health, ammo/heat, kill feed, hit markers, combo counter, scope), operator models, sprint (L), mission briefings, career medals; studio build: Reach abilities, Black Ops streaks/perks | exo movement set (boost jump, dodge, slide, slam), exo abilities in place of the Reach list, AW-style scorestreaks (drone, orbital strike) and Pick-13 loadout screen, mission variety beyond kill-all/extract, threat-grenade style intel, attachment/ADS feel on N64 |
| **Tekken 6** | 1/2/3/4 limbs, strings, launchers, juggles; **bound** (screw) to extend juggles; **rage** at low health (damage up, aura); wall splats and wall combos; throw breaks (1 or 2); sidestep; low parry; counter-hit; ground game (tech roll, get-up attacks); Scenario Campaign (beat-em-up mode); character-specific move lists; customisation | four-limb book on both builds, f/d/b, 1+2 suplex, b+1+3 parry, two launchers, juggles with `JUGGLE_SCALE`, ten-hit string, WALL SLAM finisher, AIR CATCH/GROUND finishes, hit-stop, damage numbers | bound move, rage, wall splat (not only the finisher), throw break window, sidestep (C-up+direction), low parry, counter-hit bonus, tech roll/get-up, enemies that block/counter (melee enemies), a training mode / move list practice |

**"Cobbled together" causes, from reading both builds:** two different control layouts glued by a weapon-in-hand switch;
borrowed systems from other games (Reach abilities, Black Ops streaks) named for those games; enemies that do not react to
melee as fighters; level layouts generated (feel samey); sound minimal (two squares + noise); no cinematic links between
missions beyond text cards. A real game has one identity: name the exo suit, factions and abilities inside Bmac's own story.

## 5. Polish plan
- **A. Verify** the rebuilt ROM in the emulator (four START pulses reach play): menus, every mission, finishes; fix breaks.
- **B. One identity**: a security-company **exo rig** for Bmac (AW-style) is the reason he can boost, slide and slam; the
  enemy is two factions (Kane's mercs = CoD-style soldiers; the "Covenant-tech" crews using the plasma weapons = Halo 2-style
  behaviour classes: small panicking grunts, shield carriers, agile elites, berserk brutes). Rename borrowed lists inside the
  story (abilities become exo modules, streaks become company support calls) — names chosen with the owner.
- **C. Movement (AW)**: boost jump, boost dodge (replaces Reach "Evade"), slide into melee, exo slam from the air; N64 pad
  mapping in the start-menu controls tab only (no HUD hints).
- **D. Gunplay (Halo 2 + AW)**: dual wield one-handers (M6D, M7, plasma rifle, needler); sticky plasma grenade; overcharge;
  shield flare/pop/recharge delay with sound; ADS/scope feel; recoil per weapon.
- **E. Melee (Tekken 6)**: rage under 20% health, bound move to extend juggles, wall splat for any heavy hit near a wall,
  throw break (press 1 or 2 inside a window), sidestep, low parry, counter-hit bonus; melee enemies that block and punish.
- **F. Missions**: difficulty Easy/Normal/Heroic/Legendary (+ skulls as cheats); checkpoints; set pieces (convoy defence,
  vehicle chase if a Warthog-like vehicle fits the poly budget, stealth infiltration of Dark Site, boss phases for Kane);
  zombie/survival mode (owner's earlier request).
- **G. Presentation**: mission intro crane shots on N64 too, briefings with portraits, music (CPU mixer, original tracks),
  weapon sounds per gun, announcer-free medals ("DOUBLE KILL" style text is fine).
- **H. Kit (no-code)**: N64 data section so the Arcade tab edits the cartridge (weapons, moves, enemies, missions, story)
  without a rebuild; studio and N64 tables stay row-for-row (`test_bmac`).
- **Acceptance**: emulator run start → ending at each difficulty; every new move traced in `combo_str`/RAM; owner device check.

## 6. Earlier polish list (kept)
- **A.** Emulator pass of the rebuilt ROM now (four START pulses reach play): menus, every mission, finishes; fix what breaks.
- **B.** Difficulty tiers; enemy accuracy/aggression; cover use by enemies.
- **C.** Audio: CPU mixer music + gun samples (store/cruise mixer), per-weapon sounds.
- **D.** Zombie mode (waves, barricades, wallbuys) — owner's earlier request.
- **E.** Kit: N64 data section (like RG64) so the Arcade tab edits the cartridge without a rebuild.
- **F.** Performance: adaptive quality like cruise64.
- **Acceptance**: emulator run start → ending; medal saved and shown after reset; owner device check.


## 7. STATUS - executed 2026-12-07 (N64 build, `engine/bmac64`)
Done, tested by `tests/test_bmac_n64.js` (compiles `engine/bmac64/source/feature_test.c`: 40 checks against the real `game_tick()`;
also plays the whole campaign with the bot on Normal) and by an emulator pass of the rebuilt ROM (title, prologue, briefing, play, sprint,
boost jump, pause menu tabs):
- **A. Verified**: rebuilt ROM boots and plays in the emulator.
- **C. Exo movement (AW)**: boost jump (sprint then L; lands ON crates/sandbags/rubble or clears them), boost dodge (hold C-left/C-right,
  tap L; 16 ticks invulnerable; also beats a Berserker's grab), slide (sprint then C-down; knocks men down), exo slam (C-down in the
  air; blast where he lands). Exo charge bar on the HUD. All numbers are `EXO_*` in `bm_data.h`.
- **D. Gunplay (Halo 2)**: shield pop with flare + "SHIELD DOWN", recharge start/finish tones, low-health beep; dual wield (a second
  one-handed gun is wielded in the other hand: A fires it, C-up swaps; now drawn in the left hand (2026-12-07, `g_offgun` in bmac.c; compiled, the ROM boots, but a dual-wield frame was not seen in the emulator)); sticky plasma grenade (R + C-up);
  enemy classes below. NOT done: plasma overcharge, vehicles, per-weapon recoil tuning.
- **E. Melee (Tekken 6)**: rage under 25% health, bound (2-limb blow deep in a juggle), wall splat, counter hit, throw break (1 or 2
  inside a window), blocking enemies (Berserker 40%, Vanguard 30%; a low kick goes under a guard). NOT done: low parry, tech roll,
  training mode. The boost dodge stands in for Tekken's sidestep.
- **B. Factions**: the "salvage crews" fight beside Kane's soldiers: SCAVENGER (small, panics when a leader dies or at half health),
  VANGUARD (energy shield, dodges), BERSERKER (charges, blocks, grabs). The three names are placeholders in `ETYPES` for the owner to rename.
  The borrowed Reach/Black Ops lists are in the STUDIO build only and are not renamed yet.
- **F. Missions**: difficulty Easy/Normal/Heroic/Legendary (title screen, saved with the career; scales enemy damage, accuracy, health,
  score, shield delay); area checkpoints (retry resumes the fight); HOLDOUT survival mode (waves on the market map, resupply, best wave
  saved). Bot result: Normal clears the campaign, Legendary fails mission 4, Holdout reaches 150+ kills. NOT done: skulls, vehicles,
  stealth/chase/defend missions, boss phases.
- **G. Presentation**: pop-up call-outs (BOUND, WALL SPLAT, COUNTER HIT, THROW BREAK, GRAB, SLIDE TACKLE, EXO SLAM, DUAL WIELD,
  CHECKPOINT, WAVE n), EXO controls page, pause-menu EXO tab. NOT done: music/per-gun audio (still two square voices + noise),
  mission intro crane shots, briefing portraits.
- **H. Kit**: not done: the N64 build still edits through `bm_data.h` + rebuild. The STUDIO (browser/desktop) build has none of the
  new moves yet, so the two builds no longer play identically (`test_bmac` still checks the shared move book and story only).
- **Hardware**: not run on the RG DS Plus. Audio not heard. Emulator frame rate is not hardware frame rate.

## 8. Crash hunt and title-screen fix (2026-12-08, Freebuff)

Owner's report: "bmac goes to war still crashes and is unplayable".

- **Not reproducible on the host or in an x86 emulator.** `feature_test.c` (68 checks, includes every screen the state
  machine has) is clean under `-fsanitize=address,undefined`; the campaign bot clears all four missions on all four
  difficulties; 60,000 frames (~16 min) of random pad input in ParaLLEl reached gameplay and survived. The checked-in
  `.z64` is byte-identical to the `aswrap` fix commit `8308a42`, so the ROM is not stale.
- **One known crash class is still inside the ROM and cannot be fixed here.** A capstone audit shows no LDL/SDL/SDR in
  code, but `lwu/lwl/lwr` survive inside libdragon's **prebuilt newlib** (printf/dtoa family, nine `lwu` sites).
  `n64/aswrap/as` only rewrites what it assembles, and `n64/compat_scan.py` treats library symbols as tolerated, so the
  RG DS Plus ARM64 dynarec can still meet an unaligned LWU. The fix is a libdragon rebuild with the wrapper on a machine
  with the mips64-elf toolchain, then a device run. It cannot be built here.
- **Fixed:** the title screen had two real overlaps, visible in ROM screenshots — `BEST WAVE n` printed at y=144 straight
  over the HOLDOUT row, and `PRESS START` at y=226 running into the footer at 233. Best wave and the difficulty hint now
  share the line under the menu (panel 124 -> 120 px), start prompt at 222, footer at 231.
- **New checks:** `feature_test.c` gained 31 checks that drive `bm_update()` through title -> prologue -> briefing ->
  each of the four missions -> clear card -> next briefing -> ending -> title, asserting score, career cleared bits,
  medals and hand-over. Nothing before this played the screens; only `game_tick()` was covered.
- **Still open for a device:** the 17-byte `Career` EEPROM write never executes without a save chip; a fault there would
  look exactly like "crashes when you play".
