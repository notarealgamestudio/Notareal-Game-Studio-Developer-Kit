# Bmac Goes to War: polish plan

Sources distilled: `docs/BMAC64_ENGINE_GUIDE.md` (full log, §1-§10), owner's wishes (memory: Call of Duty/Halo-style combat game
with story mode, unlockable missions and a zombie mode; Halo-style large-map warfare; Tekken melee as reported in the guide).

## 1. What the owner asked for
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

## 4. Polish plan
- **A.** Emulator pass of the rebuilt ROM now (four START pulses reach play): menus, every mission, finishes; fix what breaks.
- **B.** Difficulty tiers; enemy accuracy/aggression; cover use by enemies.
- **C.** Audio: CPU mixer music + gun samples (store/cruise mixer), per-weapon sounds.
- **D.** Zombie mode (waves, barricades, wallbuys) — owner's earlier request.
- **E.** Kit: N64 data section (like RG64) so the Arcade tab edits the cartridge without a rebuild.
- **F.** Performance: adaptive quality like cruise64.
- **Acceptance**: emulator run start → ending; medal saved and shown after reset; owner device check.
