# Squared Circle Icons (N64 wrestling): polish plan

**Current owner of the engine work: Freebuff** (`docs/HANDOFF_WRESTLING64.md`). Claude does not touch
`engine/wrestling64` or `n64/nr_present32.h` until handed back. This plan is for whoever holds it.
Sources distilled: owner's wishes (30 Nov, 1 Dec 2026), `docs/N64_WRESTLING.md`, `docs/WRESTLING_IMPROVEMENT_NOTES.md`,
`docs/WRESTLING_GAME_ANALYSIS.md`, `docs/HANDOFF_WRESTLING64.md`, `engine/wrestling64/source/main.c`.

## 1. What the owner asked for
- Name: **Squared Circle Icons**. Look/play like **WrestleMania 2000**, also **WCW vs nWo World Tour** and **WWF No Mercy**;
  feel "WrestleMania 2000 meets Rumble Roses". Smooth bulky textured wrestlers, full arena.
- Roster split 50/50 male/female, **made of his own game characters**, separate story mode per gender, create-a-character
  (WM2000-style: editable face images, images on clothing), TLC, exploding barbed wire, escape-the-cage matches, 2
  unlockables (clearing the female story unlocks a new male and vice versa).
- No control hints on the game screen. Readable font. WWE/TNA as the reference for body movement, size and look.
  Must look right on the RG DS Plus (he is unhappy with the CPU-drawn N64 visuals vs real N64 games he showed).

## 2. What exists now
- ROM `engine/wrestling64/nr_wrestling64.z64` (4 MiB) / artifact `artifacts/notareal_wrestling_64/notareal_wrestling_64.z64`;
  in-game title SQUARED CIRCLE ICONS (`main.c`), kit default title `Squared Circle Icons`. Studio engine `kit/nraki.js`;
  writer `kit/nrwrestling64.js` (WR64 section: 64-byte header + 52 B per wrestler).
- Default roster in C (14): men IRON MAXWELL, STEVE, JOE, SQUID, DR VANE, AUSTIN, PYTHON; women REBECCA, LADY ONYX,
  MICHELLE, ROXY BLAZE, KAI STORM, HEATHER, STARDUST. (Docs elsewhere say 10 + custom; editor sends up to 15.)
- Match: spirit meter (finisher at 100, unreversible), weak/strong strikes, front grapple by stick, back grapple, timed
  reversals (Z), limb damage (head/body/arm/leg), pins with mash per count, rope breaks, running/ground/top-rope slots,
  stamina, Irish whip/rebound/corner, submissions with struggle meter, weapons (TLC chairs/tables/ladder), wake-up taunt,
  signature at half spirit, blood, limping. Match types (10): Singles, No DQ, 2 out of 3 Falls, Triple Threat, Fatal 4-Way,
  Last Man Standing, Iron Man, Cage Escape, TLC, Exploding Barbed Wire (edge arms and explodes every 12-17 s).
- Stories: men's *Road to the Iron Belt* (Singles, Falls, Triple Threat, TLC, Barbed Wire, Cage), women's *The Velvet Riot*
  (Singles, No DQ, Falls, Barbed Wire, TLC, Cage); 6 chapters each; loss retries; cross-unlocks. Create-a-wrestler: name, sex,
  skin, hair, hair colour, build, outfit, trunks/boots/accent colours, 4 stats from 280 points, finisher, turntable preview;
  EEPROM 60 bytes (`eeprom4k`), RAM fallback message.
- Graphics: jointed keyframed figures (`fig.c`), wear (sweat, bruises, torn hems), tiered crowd with signs and flashes,
  entrance stage, tron, lighting rig, ramp, barricades, monitors, pads, sagging ropes, steps, mat logo, shadows, blood.
- Move data: cartridge table fixed at 24 moves / 12 slots; studio has 85 moves / 16 slots, folded to cartridge twins on
  export (`W.romSlot`, `W.ROM_TWIN`, `W.romFinisher`).
- Speed: CPU software rasteriser `soft.h`; ~10 harness frames per game frame in the emulator; per-frame split cache ~10,
  wrestlers ~95, HUD ~3, present ~25 (emulator ms). Done: integer loops, perspective per 8 px, 1/z depth buffer, dirty-row
  zclear, obox culling, per-vertex light, static layer caches (cacheA/cacheR/cacheF, crowd every 4th frame, camera quantised
  1/8 m), ifloor/iceil, `nr_present32_bgr555_lut`. Not playable speed yet.
- Tests: `test_wrestling64` (39), `test_aki.js`. Emulator recipe in the handoff (expected frame 3100: IRON MAXWELL vs STEVE).

## 3. Defects and gaps
1. Speed (not playable). Recommended: move world drawing to rdpq — **blocked on the RG DS Plus rdpq question** (index).
2. Roster has five invented names (Iron Maxwell, Lady Onyx, Roxy Blaze, Kai Storm, Stardust) where the owner wants his own
   characters. Candidates from his cast: Cliff, Cody, the store thief, Ol' Gus... **Owner decides who fills them.**
   Story names *Road to the Iron Belt* / *The Velvet Riot* were AI-written; confirm with the owner.
3. Looks: painter-sorted prism limbs; needs lofted skinned limbs, real head geometry (ears/nose/brow), hair caps
   (mohawk for Steve, bun for Austin...), hands, boots, kneepads, tape; realistic faces from the face wrap maker.
4. Missing vs references: No Mercy match setup tabs (MATCH/PLAYER/ARENA/RULES/BELT) + rules page, Quick Start, select
   screen page 2/stats/Random, Revenge-style costume screen with colour strips + name-entry grid, top-HUD option with
   segmented special + STUN bar, ring-out count and outside brawling (barricade, steps, announce table), entrances, stun
   state, referee model, more arenas, camera options (WM2000 high / Attitude close), finisher replay angle.
5. Cartridge plays 24 moves; studio's 85 only fold down. Unverified: later story chapters, win/loss progression, audio,
   EEPROM, hardware.

## 4. Polish plan
- **A. Speed** (Freebuff): rdpq path once the device question is answered; else deeper CPU cuts (half-res far wrestlers,
  fewer boxes, skip crowd refresh when still). Target: a measured steady rate on the RG DS Plus.
- **B. Bodies and faces**: lofted bodies, head geometry, hair per character, face textures from the face wrap maker,
  clothing images; WWE/TNA proportions (`library/body_proportions.json`, `measured_motion.json`).
- **C. Presentation**: entrances down the ramp, menus like No Mercy, readable font, both HUD styles, camera options,
  finisher replay, referee.
- **D. Content**: roster fixed to the owner's cast, stories proofread with him, more moves in the cartridge table (raise
  `WR_MOVE_COUNT` toward the studio 85), outside-ring brawling and count-out, more arenas.
- **E. Kit**: Wrestling tab already edits roster/moves/rules; add CAW face/clothing images, arena editor, story editor.
- **Acceptance**: both stories played to the end headless, unlock shown, CAW saved and reloaded, owner device check.

## Status 2026-12-07 (execution)
Owner answered: the roster uses his own characters. Default roster in `engine/wrestling64/source/main.c` is now 13: men STEVE, JOE, SQUID, AUSTIN, MONTE, DANNY, THE THIEF, ROOKIE, PYTHON (opens when the women's story is cleared); women REBECCA, DR VANE (she was wrongly in the men's list), MICHELLE, HEATHER (opens when the men's story is cleared). IRON MAXWELL, LADY ONYX, ROXY BLAZE, KAI STORM, STARDUST are gone. Owner chose a smaller roster over inventing women, so the 50/50 split is on hold until he names more women. Look values (skin, hair, build) for Monte, Danny, The Thief, Rookie were set by guess from neighbouring rows and need checking against the art reference. Emulator: boots, STEVE vs JOE at frame 3200. Story names ROAD TO THE IRON BELT and THE VELVET RIOT are still AI-written and unconfirmed. Not done: face wraps from his art reference on the N64 heads, rest of section 4. Freebuff holds this engine per the handoff: this was a roster-data change only.


## Status 2026-12-07 (AKI engine pass)
Owner asked for the N64 wrestling game ("Monday Night Wars"; it is this engine, `engine/wrestling64`) to function like a real AKI title. Changed in `source/match.c` (+ `wr64.h`, `fig.c`, `main.c`):
- AKI tie-up: A tap = weak grapple, A held = strong grapple; locked up, A/B + stick picks the move (weak set every wrestler has: 8 engine-only moves 24-31, which roster data cannot name; strong = his own front grapples; behind = back grapple); Z in a weak tie-up is an Irish whip with a return-off-the-ropes counter (B running move, A slam); a tie-up left alone breaks; one early R in a tie-up reverses it.
- B tap/hold weak/strong strikes; the pad is now A grapple, B strike, R block/reverse, Z run (was A strike, B grapple, Z block, R run). Pause screen lists the controls; nothing printed during play.
- Spirit now falls when hit (it used to rise), SPECIAL lasts ten seconds (finisher = strong tie-up + B, better reversals, -15% damage taken), then back to 70.
- Reversals are timed (R in the last 12 frames before contact) and use the move's reversal rating, technique and spirit.
- Weak moves leave the victim standing (stagger) or groggy (FS_DAZED, a free strong grapple) instead of always flooring him.
- Downed opponent: A at the head pulls him up into a tie-up, A at the feet is a leg lock (ground submissions now work), B stomps.
- HUD: no health bar (AKI); spirit meter flashing SPECIAL and a 4-part damage readout.
- Pacing and finishes: damage scaled to 55% so CPU matches run 1-1.5 minutes; CPU kick-out speed now falls with damage and low spirit (before, a CPU wrestler kicked out of every pin at any health, so CPU-vs-CPU singles always went to a time-limit draw); worn limbs make a submission tap; a tie-up on the ropes steps to the middle, and the CPU drags a man off the ropes instead of pinning there.
Tests: `tests/test_wrestling64.c` +11 AKI checks (tie-up weak/strong, the strong move by direction, break, tie-up reversal, spirit up/down, SPECIAL on, finisher, SPECIAL off, whip and counter, pull-up and leg lock, CPU-vs-CPU singles 6/6 finished by pinfall). Pose sheet 97 in `tests/fig_sheet.c` (tie-up, waist lock, groggy, whip) checked by eye. Emulator: ROM boots, match HUD and pause controls page render; a tie-up was not caught on the emulator screen (the emulator runs this ROM slowly and the CPU walked out of the ring).
Not done: AKI's per-wrestler weak grapple sets (needs roster data the studio cannot write yet), corner grapples, apron/outside moves, rope-bounce running, taunt-to-steal finishers, the PSX port (`psx/` has its own match.c, unchanged), the studio's match preview, real hardware, sound by ear. Button layout (Z run, C-down pin) is my best match to the AKI pad and is unconfirmed.
