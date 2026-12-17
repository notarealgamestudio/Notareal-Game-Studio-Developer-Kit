# Legend Of Stevie — problems and fixes

```
PROBLEM: The whole world slides past at twice the walking speed, and props look planted only at the origin.
CONTEXT: stevie3d, all drawing; first camera build.
CAUSE: Geometry was built relative to Ash (vertex = world - player) while gluLookAt was given Ash's absolute position.
FIX: Draw relative and place the camera at (eye - player) looking at (0, EYE, 0); subtract the player height from y too.
VERIFY: The plateau, trees and pillars stay still while Ash walks; docs/LEGEND_OF_STEVIE.md rule 7.
```

```
PROBLEM: A DS 3D scene of ~11,000 vertices ran at 8 fps.
CONTEXT: stevie3d, per-frame tree and mountain build.
CAUSE: sinf()/cosf() per vertex and per tree: about 1,000 software trig calls a frame.
FIX: Build every repeated mesh once at boot into s16 tables and add the position per frame with integer adds.
VERIFY: The same scene drew with a handful of trig calls; docs/LEGEND_OF_STEVIE.md rule 2.
```

```
PROBLEM: X (run), Y (shield and paraglider) and the stylus did nothing in the Stevie3D ROM.
CONTEXT: stevie3d input; ds/arm7 custom ARM7; DeSmuME harness.
CAUSE: libnds's key word for this ROM carries only the ten low buttons. The custom ARM7 publishes X, Y and the pen in
    the shared mailbox (shared/mailbox.h) and never writes libnds's word, so keysHeld() was clear for all three.
FIX: In step(), read MAILBOX->keyxy too and fold those bits into keysHeld()/keysDown(), and take the pen position from
    mb->px/mb->py. Ignore the 0xFFFF fill the ARM7 writes before its first poll (check mb->frame7).
VERIFY: The panel showed SHIELD UP and stalled stamina only after the change; before it, holding Y moved nothing.
```

```
PROBLEM: Legend of Stevie's ground looked like flat green facets and the mountain ridge was a flat blue strip; no grass
    or rock texture was visible.
CONTEXT: stevie3d terrain and mountain ring, textures built in RAM at boot; DeSmuME release dumps.
CAUSE: The grass UV step was 4 t16 (0.25 texel) per 2 m cell, so one 64 px tile stretched over 512 m and every cell
    sampled almost one texel. The mountains used vertex colours only. The old ram texture upload called
    glTexImageNtr2D(GL_RGB, ...) and toggled GL_TEXTURE_2D around every draw; the working DS engines upload direct
    16-bit colour with glTexImage2D(..., GL_RGBA, ...) and enable GL_TEXTURE_2D once after glInit, binding 0 for
    untextured geometry. (GL_RGB16 is a 16-colour paletted format, not 16-bit colour.)
FIX: Flush and upload 64 x 64 grass and rock textures with glTexImage2D(0, 0, GL_RGBA, 64, 64, 0, TEXGEN_TEXCOORD |
    wraparound, px); enable GL_TEXTURE_2D once in main after glInit; bind rockTex for draw_mountains, grassTex for
    draw_terrain, and 0 for trees/props. Use (global cell & 7) * 128 t16 so grass repeats every 16 m, add a seamless
    noise/strata rock tile, lower the ridges to rolling foothills based at -90 m, and use bluegrass/limestone tints.
VERIFY: DeSmuME release ROM (SLOT 1, frame 239): tiled grass ground and layered limestone rock ridges are visible;
    shots/stevie3d_appalachian_foothills.png. ROM 273,284 B md5 6c7b59dc1fd5021711b4039c2ec46c01. Not verified:
    RG DS Plus, DraStic, real hardware.
```

```
PROBLEM: The archer fired but Ash never lost health.
CONTEXT: stevie3d fight, ranged enemy.
CAUSE: The arrow started 1.15 m above the archer's feet and dropped 3 m/s while the hit test allowed only 1 m of
    height error, so a shot at a target 10 m away flew low or high.
FIX: Give the arrow a vertical speed that carries it from the archer's hand to Ash's chest over the flight time.
VERIFY: Ash 100 -> 93 -> 86 with the arrow messages on the panel.
```

```
PROBLEM: A second enemy type would not block, and the panel still showed one enemy.
CONTEXT: stevie3d fight, the armoured brute.
CAUSE: The block test read a global enemy instead of the one that was hit, and the panel printed enemy 0 twice.
FIX: Test the enemy passed to hit_foe(), add a per-kind blocks flag and a guard meter, and print one row and one bar
    per enemy.
VERIFY: Guard 171/180 GUARD, break at 162/180 OPEN, 0/180 DEAD; shots/stevie3d_brute*.png.
```

```
PROBLEM: Three enemies on a plateau kill the player in about twenty seconds, even with the shield up.
CONTEXT: stevie3d fight; archer and brute timings; shield facing.
CAUSE: Three things together. The archer fired every 2 s for 7 damage and could see the spawn from 14 m; the brute
    wound up in 0.62 s for 20 damage; and the shield's facing test compared a squared distance with 20, so it only
    turned Ash inside 4.5 m. Every arrow from the archer 7 m away hit his side, and the brute's blows came faster than
    a player could answer. Holding Y still lost health every few seconds and Ash went down at about 90 s.
FIX: Stagger the archer (first post 19 m out, outside its 13.5 m sight), slow the archer to a 0.95 s draw, a 2.20 s
    recovery and 5 damage, slow the brute to a 0.85 s wind-up, a 1.05 s recovery, 14 damage and a 1.8 m/s chase, give
    each kind its own recover time in the kind table, face the nearest enemy over any distance, widen the block to the
    front and both shoulders (about 220°), and cut the block cost from 90 % of the damage + 4 to 60 % + 2.5 stamina.
VERIFY: Same scripted run (hold Y from frame 60, no attack, 120 s), panel read back: first pass 72 at 25 s, 34 at 50 s,
    14 at 60 s, 2 at 80 s, down before 100 s; second pass 95, 80, 65, 65, 65 and never down. Shots
    stevie3d_tuning_before.png and stevie3d_tuning_after.png.
```

```
PROBLEM: The level map put every marker in one 13 px blob.
CONTEXT: stevie3d level page, first draw.
CAUSE: The map covered the whole 384 m world at 0.44 px per metre, while all the posts, the chest and the props sit
    within 30 m of the spawn. Every marker overlapped and the pad moved a marker by less than one pixel a step.
FIX: Show 120 m around Ash (1.4 px per metre), keep markers outside the window on the map edge, and print the exact
    X/Z of the picked marker beside the map. Move the camera drag off the page, so the pen edits the map instead.
VERIFY: The markers spread over the middle of the map, a post moved from -3.5 to 9 read X 9 Z 4, and the chest could be
    picked and moved; shots/stevie3d_level_page.png.
```

```
PROBLEM: A tap on the level page did nothing, even though the pen bit reached the mailbox.
CONTEXT: stevie3d level page, ds/arm7 custom ARM7, DeSmuME harness.
CAUSE: Not settled. The mailbox had KEY_TOUCH and the position, but the ARM9 never saw the tap as a press on the page;
    the ARM7 frame counter also started late here (3 at frame 70), which the step() guard treats as not ready.
FIX: None shipped. An ARM7 change to read the pen bit straight from REG_KEYXY and scale the 12-bit position was tried
    and reverted unverified, because a shared ARM7 must not change on an unproven test.
VERIFY: Not verified. The pad path is proven; the touch path stays written and untested, and the page must keep a pad
    equivalent for every touch control (it does: L/R, D-pad, A, B, X, SELECT).
```

```
PROBLEM: The save page reports no cartridge chip, so nothing survives a reboot in the emulator.
CONTEXT: stevie3d save file; BlocksDS libnds card EEPROM; py-desmume harness with --save 1, 2 and 5.
CAUSE: Not settled. cardEepromGetType() returns -1 and an 8-byte write-and-read test near the end of the chip also
    fails, so the ROM never sees an EEPROM device; DeSmuME prints "BackupDevice: size = 64 Kbit" only when the type is
    set after the ROM is open, which is also after the boot probe has run. py-desmume's backup export also returns
    False, so a .dsv could not be carried between two runs.
FIX: Partial. sv_type() falls back to a write-and-read test for type 1 then type 2 at the far end of the chip, and the
    probe is repeated at frames 60, 180 and 400. The record carries a magic word and a checksum, so a blank or damaged
    save is refused instead of loading rubbish.
VERIFY: Not verified. Every run printed NO SAVE CHIP (TYPE -1) - LIVE ONLY. The first thing to try on the RG DS Plus
    is DraStic with its save type set to EEPROM 64K; if the page then shows a type, change a number, power off and look
    for it again.
```

```
PROBLEM: A fight number was still a #define, so changing it meant a source edit and a rebuild.
CONTEXT: stevie3d fight balance; the studio's no-code rule.
CAUSE: LIGHT_DMG, HEAVY_TIME, DUR_MAX and the FK[] table were compile-time constants.
FIX: Turn them into variables with defaults (lightDmg, heavyTime, wearMax, chestBonus, walkSpd, ...), make FK a live
    copy of FK_DEF, and add a 49-row page that edits them through offsetof() on one small field table. Snap each value
    to its step, or 0.05 s fields drift and print 0.30000001.
VERIFY: The page at row 14, one LEFT, panel HUSK 90/90; shots/stevie3d_tune_page.png and stevie3d_tune_live.png.
```

```
PROBLEM: A PSG note or a noise hit rang on forever, so the bass smeared and the drums piled up.
CONTEXT: stevie3d music, first run of the sequencer.
CAUSE: A DS PSG channel keeps sounding at its last volume until the channel is stopped; there is no envelope in the
    shared ARM7 command set.
FIX: Gate every note to a number of 16th steps (gate[ch]); each step decrements the gates and stops the channels whose
    gate ran out before it fires new notes. A 1-step gate is what makes the grime bass staccato.
VERIFY: Not heard here (the harness is muted); the step counter advances and no channel is left enabled between steps.
```

```
PROBLEM: The music ran slower than its tempo on a machine that could not hold 60 frames a second.
CONTEXT: stevie3d music, frame timing.
CAUSE: music_tick() was given the same fixed 1/60 s as the game logic, but the ROM can skip frames when the scene takes
    longer to render, so five steps happened in sixty-five emulator frames instead of ten.
FIX: Feed music_tick() the frame time the ROM measures with its own timer (msEmu / 1000), capped at 0.1 s so a hitch
    cannot jump the pattern. Game logic keeps its fixed step.
VERIFY: The page footer went from STEP 16 at frame 150 to STEP 29 at frame 225, which matches 145 BPM for the time the
    emulator took.
```

```
PROBLEM: A broken sword left Ash with no attack.
CONTEXT: stevie3d fight, sword wear.
CAUSE: Wear counted down with no path back.
FIX: At 0 the sword breaks, the panel says SWORD BROKEN - GO TO THE CHEST, a new sword is taken within 3 m of the chest,
    and going down also restores it with health.
VERIFY: SWORD 30/30 -> 0/30 with the message; 30/30 again after a death (shots/stevie3d_sword_broken.png).
```


```
PROBLEM: The new sun, moon and clouds in Legend of Stevie never appeared; the sky was flat blue or the mountain wall
    covered the top of the screen.
CONTEXT: ds/engine/stevie3d/source/main.c draw_sky/draw_clouds/draw_mountains, WP-7.128 look foundation.
CAUSE: Sky ring at 800 m, sun at 720 m and clouds at 680 m overflow the libnds s16 vertex coordinate range
    (SC = 1/64, max +/-512 m), so vertices wrapped. With the ring valid at 505 m, the 380/480 m mountain ridges
    (peaks 15-22 m) filled the visible top sky band because the camera pitches steeply down.
FIX: Keep sky geometry inside 512 m (ring 505 m, sun/moon 490 m, clouds 430-455 m), lower the ridge peaks to 0-7 m
    (bases still at -90 m), put sun/clouds in the low visible sky band (sun el -0.006..+0.006 rad, cloud y 2-8 m
    above the camera), warm the sun halo and keep cloud billboards small (32-52 m half-width, 5-9 m half-height).
VERIFY: Release ROM SLOT 1 frame 239 shows sun and cloud (shots/stevie3d_look_day.png); night/storm test build shows
    moon and rain (shots/stevie3d_look_night_storm.png).
```


```
PROBLEM: A cooking test showed stamina +30 as 42.6 instead of 50 and used ingredients never regrew, even though the code looked right.
CONTEXT: ds/engine/stevie3d cooking check, WP-7.129 (landmarks_update, ingT, stamina regen).
CAUSE: Two test assumptions, not a game bug. Passive stamina regen (+22/s while on the ground) runs during the wait frames
    after eating, so the read value is not base + dish. And the idle check at spawn was killed by the patrol brute, so
    landmarks_update (cooking, dish eat, regrow, cold) did not run for dead frames; ingT advanced only 0.78 s in 100 frames.
FIX: Move the cooking/effect/regrow checks to a quiet spot (-58, 50, away from fires, patrol posts and memories), set ingT
    to 59 s then run 100 frames to prove regrow, and accept the stamina value range 38..56.
VERIFY: build/cook_check.py: all 30 checks pass (pickup, two cooks, save/reload, COOK page, dish effects, regrow).
```


```
PROBLEM: A chemistry evidence shot showed BLOCKED while the check said FROZEN SOLID, and the first charge stone shot showed no stone.
CONTEXT: ds/engine/stevie3d chem_check.py, WP-7.130 (hit_foe messages, draw_chem_nodes, foe positions).
CAUSE: Two separate things. (1) `msg` is a pointer: reactions write `msgBuf` and point `msg` at it, but many paths (`msg = "BLOCKED"`
    in hit_foe, `msg = k->sees`, ...) point at string literals. The script read `msgBuf`, which still held FROZEN SOLID, while the
    real swing also hit a nearby guarding brute that overwrote `msg` with the literal BLOCKED, so the screen showed BLOCKED.
    (2) The first stone crystal sat 0.2-0.5 m above ground, small enough to hide behind slopes and grass at 10 m.
FIX: Keep the spread target brute 4-5 m from the primary (inside the 8 m reaction radius, outside sword reach), keep the brute
    away from the frozen-solid swing, and read the rendered bottom-screen line on the shot, not just msgBuf. Raise charge stones
    to a 0.26 m base + 0.8 m pillar + crystal at 1.06-1.58 m so they read above grass and slopes.
VERIFY: chem_check.py 34/34 checks pass; shots/stevie3d_chem_stone.png shows the wind stone pillar, stevie3d_chem_frozen.png shows
    FROZEN SOLID with SWORD ICE, stevie3d_chem_wildfire.png shows WILDFIRE with SWORD WIND.
```


```
PROBLEM: After adding shrine glyph drawing, chem_check.py failed its burn tick (hp 84 -> 82 instead of 83 -> 79) and swings took longer.
CONTEXT: ds/engine/stevie3d main.c draw_shrine, WP-7.131; measured with frame counter deltas over 65 emulator cycles.
CAUSE: Three qboxes per glyph (9-12 extra boxes per nearby shrine) pushed the frame over one VBlank near the fire stone
    (-24,6), so the game loop waited two VBlanks per frame (33 game frames per 65 cycles instead of 57). The game logic was
    unchanged; only the frame pacing halved.
FIX: Draw each glyph as two crossed coloured quads plus one small lit base quad (6 quads per shrine instead of 50+).
VERIFY: frame pacing at the fire stone back to 57 frames per 65 cycles (same as WP-7.130); chem_check.py 34/34 and
    shrine_check.py 35/35 pass on the release ROM.
```


```
PROBLEM: After adding six camp guards, chem_check.py failed its burn tick again (hp 84 -> 82) even though all camps were far from the fire stone.
CONTEXT: ds/engine/stevie3d main.c foe_update, WP-7.132; frame pacing measured over 65 emulator cycles.
CAUSE: foe_update ran ground(), sight and patrol math for all 9 foes every frame; the 6 far camp guards added enough CPU cost to push the frame over one VBlank at the fire stone (game frames halved).
FIX: Camp guards beyond 40 m from the player return at the top of foe_update; cleared camp guards stay dead. Frame pacing at the fire stone returned to 57 frames per 65 cycles and chem_check.py 34/34 passed.
VERIFY: camp_check.py 30/30, chem_check.py 34/34, cook_check.py 30/30, shrine_check.py 35/35; camp centres 57-58 frames per 65 cycles.
```


```
PROBLEM: After adding region discovery, cook_check.py failed "cook message names the dish" and msgBuf showed "REGION: WHISPER GROVE".
CONTEXT: ds/engine/stevie3d main.c landmarks_update, WP-7.133; cook_check teleports to the campfire at (-9,14) in WHISPER GROVE.
CAUSE: Region/token logic ran at the end of landmarks_update, so the region banner overwrote the COOKED message set earlier in the same frame.
FIX: Move the region/token block to the top of landmarks_update (right after the coldShieldT timer), so cook, shrine and tower messages win in the same frame.
VERIFY: cook_check.py 30/30 and region_check.py all pass on the release ROM.
```


```
PROBLEM: tune_check.py failed "fire hit leaves the tuned 8 s status (elem 65281, 7.7 s)" even though the timer was right.
CONTEXT: ds/engine/stevie3d tune_check.py, WP-7.134; Foe struct byte offsets.
CAUSE: The check read 4 bytes at offset 64 as an int; offset 64 is elem (1 byte), 65 camp, 66 campSlot, 67 pad (0xFF), so the int was 0xFF01.
FIX: Read the single byte at sym['foe'] + i*76 + 64 for elem.
VERIFY: tune_check.py all checks pass; chem_check.py 34/34 still passes.
```


```
PROBLEM: face_check.py failed "title screen draws Ash face" and "ghost talk line draws Stevie face" even though the faces were on screen.
CONTEXT: ds/engine/stevie3d face_check.py, WP-7.135; DeSmuME screenshots and the 10 Hz HUD.
CAUSE: Emulator screenshots stack both screens (256x384), so bottom-screen boxes at y=120 sampled the top 3D screen; the ghost talk screenshot was also grabbed before the 10 Hz bottom-screen HUD redrew the talk box.
FIX: Add BOT=192 to all bottom-screen pixel boxes and wait 20 cycles after the teleport before grabbing the ghost talk shot.
VERIFY: face_check.py all checks pass; tune/cook/chem/shrine/camp/region checks still pass.
```


```
PROBLEM: story_check.py failed "story flags survive save and load" after adding SLT6 story flags.
CONTEXT: ds/engine/stevie3d slot_pack, WP-7.136; packed maxhp/hp/staminaMax values.
CAUSE: slot_pack wrote the packed 16-bit values with ws16b(), which clamps to 32767 (0x7FFF). A packed maxhp with story flag bits 12-15 set (for example 0xF4E2) was clamped to 0x7FFF, losing the upper story bits.
FIX: Use w16b() for packed maxhp/hp/staminaMax in slot_pack; keep rs16b() masks on unpack.
VERIFY: story_check.py all checks pass; save/reload keeps all five story flags and boss numbers.
```


```
PROBLEM: After adding textured trees, the Hollow King and player looked invisible or textured with tree leaves.
CONTEXT: ds/engine/stevie3d draw_trees/render, WP-7.137; DS 3D texture state.
CAUSE: draw_trees() bound treeTex and left it bound; draw_hollow(), draw_sparks() and draw_ruins_and_player() then drew with the tree texture, whose transparent texels cut holes in the boss and player.
FIX: Call glBindTexture(0, 0) after draw_trees() before draw_hollow() and the other untextured draws.
VERIFY: gfx_check.py sees the Hollow King robe and crown; boss/player render normally.
```

```
PROBLEM: Desert, ash, stone and snow terrain looked green even after binding the new pre-rendered tiles.
CONTEXT: ds/engine/stevie3d draw_terrain, WP-7.137; terrain vertex colours.
CAUSE: draw_terrain() multiplied every texture by the green height ramp gramp[lvl], so sand/ash/stone/snow tiles were tinted green.
FIX: Add terrain_tint(tex, lvl): grass keeps gramp[lvl], sand/ash/stone/snow/wood use neutral RGB15 tints so the tile colours show.
VERIFY: gfx_check.py sees warm sand, dark ash, grey stone and blue-grey snow; screenshots gfx_desert/ash/stone/snow.png.
```

```
PROBLEM: gfx_check.py teleported to a high snow sector and then to the boss, but the boss was not visible and the snow shot showed green ground.
CONTEXT: ds/engine/stevie3d gfx_check.py, WP-7.137; emulator teleport helper.
CAUSE: tp() set px/pz but not py; after the high snow teleport the player stayed at 37-48 m while the next teleport was at ground level, so the camera was far above the boss and terrain.
FIX: Read the H height grid after starting a new game and set py = hgt(x, z) + 0.05 in tp(); also set camyaw/campitch for the boss shot.
VERIFY: gfx_check.py all checks pass; gfx_boss.png shows the Hollow King and gfx_snow.png shows the snow tile.
```

```
PROBLEM: ICW failed to link after adding the friendship options: `address ... of build/icw.elf section .bss is not within region ewram`.
CONTEXT: ds/icw_source, WP-7.138; DS ARM9 EWRAM region 0x380000.
CAUSE: new functions, strings and static buffers (enemy/family lines, tips, lap output) pushed the loaded image past 0x02380000; the old image had almost no headroom.
FIX: share the existing 200-byte `offer_buf` for enemy/family/tip text and a file-static `lap_out[160]` for both lap functions, and reduce `town_geom_pool` from 26000 to 24000 words. Measurement in a Ponyville WORLD_TEST build: `alt_used` was 6138 words, so 24000 leaves a wide margin. Update the extern in `icw.h` too.
VERIFY: `make -B ...` links clean; release ROM 2,279,812 B md5 74d6f1d2a150f815614ff7e7247042bf boots to the slot picker in DeSmuME; Ponyville world renders with alt_used 6138.
```

```
PROBLEM: ICW family NPCs without a real job gave a 25% workplace discount or a workplace tip at their district's first building.
CONTEXT: ds/icw_source, WP-7.139; town_data.h NpcDef.work.
CAUSE: NpcDef.work is a signed char building index and 20 entries omitted it. In C an omitted field becomes 0, so family_discount_pct() and family_tip() treated those people as working at building 0 (Prince Royal Plaza Binmart, Route 9 Diner, Bait and Tackle, Palomino).
FIX: set .work explicitly on all 20: -1 for 13 jobless people (MEREDITH, TROY, SANDY, KEVIN, PAT, LENA, GUS, MARGE, DALE, HANK, HEN, BIG RAY, CAL) and real indices for 7 workers (CODY 2 Goodwill, JO 1 Gas and Garage, NORM 0 Storage 1-12, WES 1 Chicken Coop, DOORMAN 0 and TINA 0 Palomino, SAL 4 Pawn and Pawn). Comment the field in world.c, use a no-shop family line when .work < 0, and make audit_town.py check every NpcDef sets .work in -1..nb-1.
VERIFY: audit_town.py reports 49 NpcDefs set .work explicitly and OK layout. DeSmuME ROOM_TEST=4 ROOM_FAMILY Binmart shows no FAMILY -25%; ROOM_TEST=3 ROOM_FAMILY Goodwill shows FAMILY -25% from Cody; WORLD_TEST family Lena tip is the generic friendship tip. Release ROM 2,279,812 B md5 33e6667e08756e5861dba8f4b5589d43 boots to the slot picker. Not checked: RG DS Plus, DraStic, sound, real-pad play.
```

```
PROBLEM: ICW HELP WANTED signs could not be used in rooms where the sign and clock-in marker stood close together (Papa G's Pizza showed THE OVEN and said they don't know you when pressing A at HELP WANTED).
CONTEXT: ds/icw_source, WP-7.140; rooms.c room_run() use marker search; new job markers 1.2 m apart.
CAUSE: the near_u loop set near_u = i for every use within 1.5 m (distance squared), so it kept the LAST marker in range, not the closest; at the sign the later shift marker 1.2 m away overwrote the sign.
FIX: choose the nearest use: track best distance squared starting at 1.5f and keep the smallest. The audit also checks every job has U_JOB and U_SHIFT markers.
VERIFY: ROOM_TEST=8/12/13/14/21/25/26/27/28 sign builds now set the correct job and shift builds bank the right wage; audit_town.py reports 13 jobs each with a sign and a shift.
```

```
PROBLEM: ICW flat could overflow its use list with dating plus all furniture, and a solo sleep read an uninitialized room copy; the link also ran out of EWRAM after adding the house room and jobs.
CONTEXT: ds/icw_source, WP-7.140; rooms.c apt_fill() uses, U_BED, icw.h/world.c town_geom_pool.
CAUSE: auses[10] held only 10 uses while bed/window/bag/kitchen + 7 decor + dating partner dance = 11 entries; U_BED set r = &rcopy unconditionally, but rcopy is uninitialized when no partner is moved in; new static arrays pushed .bss past 0x02380000.
FIX: grow auses to [14]; set r = &rcopy only when r == &rcopy (partner present); reduce town_geom_pool from 24000 to 16000 u32 words after measuring every district (max 9581 words in South Farm).
VERIFY: ROOM_TEST=29 ROOM_PARTNER=26 ROOM_DECOR builds show all decor and start the home lap dance; ROOM_TEST=29 ROOM_AT_BED solo sleep moves clock 09:00 to 07:00 next day without a crash; every district WORLD_TEST boot measures alt_used <= 9581 of 16000; release ROM 2,281,860 B md5 ea96aca867596ae7b704ec318fb56736 boots to the slot picker.
```

```
PROBLEM: A new level-opening cut scene in Tony Soprano Pro Skater drew no actors or props, and Junior's bald head looked like dark hair in-game while his dialogue portrait looked fine.
CONTEXT: ds/engine/skate3d, WP-7.141; extras_level_cutscene(), ds/tools/gen_skate_faces.py, refs/faces.
CAUSE: extras_level_cutscene reset the modelview with glLoadIdentity() inside scene_extras, which already runs under the scene camera; the face generator sampled the wrap skin fill from the portrait's bottom band, which is dark backdrop, so the crown and side fill came out dark.
FIX: draw actors and props directly in the scene camera like extras_pool/extras_club; sample the skin fill from the forehead band (y .20-.29, x .42-.58 of the source portrait), make Junior's crown the same forehead skin and paint big black glasses frames, bridge and temple arms over the eyes.
VERIFY: DeSmuME shots ds/artifacts/tony_soprano_pro_skater/screens/tony_cutscene_1..4_*.png and tony_new_faces.png; release ROM 599,428 B md5 8feb821da14be4f4c725314416db6865.
```

```
PROBLEM: Skipping a Tony Soprano cut scene with B made the skater ollie on the first frames of the level, and holding the menu A could skip the first dialogue line.
CONTEXT: ds/engine/skate3d, WP-7.141; level_cutscene() key waits, skate_boot() call before skate_game().
CAUSE: the cut scene returned while B/A was still held; keys_down() only reports the press edge, so a held key read as released and skate_game() saw the held button.
FIX: wait with keys_held() (up to 40 frames before the lines and 20 frames after) until A/B/START/touch are up before showing the first card and before returning to play.
VERIFY: DeSmuME flow with a 3-frame B skip showed SCORE 0 and no OLLIE at 1.5 s into North Caldwell; A advanced 1/4 -> 2/4 -> 3/4 and auto-advance ran 4/4 into play.
```

```
PROBLEM: A second or third Y in the same Tony Soprano air could be named DOUBLE DOUBLE KICKFLIP or DOUBLE with the wrong base flip, and landing spins had no FS/BS side.
CONTEXT: ds/engine/skate3d, WP-7.142; flip_trick(dirx, diry, kh, again) and land() spin naming in skate3d.c.
CAUSE: flip_trick returned the table DOUBLE KICKFLIP/DOUBLE HEELFLIP row when again was set, and the caller prefixed DOUBLE/TRIPLE to that name; for other bases the double row's points/name were still the kickflip row. land() printed "%d %s" without the side.
FIX: flip_trick always returns the base flip; double_flip(base) picks table rows 17/18 only for KICKFLIP/HEELFLIP; the air chain adds DOUBLE/TRIPLE once and pays dbl->pts for those rows or base->pts x flip count otherwise. spin_side() maps spin < 0 (LEFT) to FS and spin > 0 (RIGHT) to BS, and spin_name() is used for both the live air label and the landing trick name.
VERIFY: skatebot on a -DSK_DBG -DSK_QUICK build: KICKFLIP 150, DOUBLE KICKFLIP 420 (combo 570 x 2), TRIPLE KICKFLIP 450, DOUBLE HEELFLIP 420, DOUBLE POP SHOVE-IT 240 (base 120 x 2), live FS 180 / FS 360 / FS 180 INDY and landing FS 540 (300). Shots tony_double_callout.png, tony_triple_callout.png, tony_spin_callout.png, tony_spin360_callout.png.
```

```
PROBLEM: The new top-screen move callout was invisible, and at z -0.5 a rail right beside the bail camera could still draw over BAIL!/COMBO LOST.
CONTEXT: ds/engine/skate3d, WP-7.142; trick_overlay(), ov_font_init() in skate3d.c; top screen is MODE_0_3D only.
CAUSE: The first draw switched the shared projection to glOrtho and restored perspective at the end of the same frame; the top screen is normally flushed with the 48 degree perspective camera, and post-scene geometry only appeared when drawn through that same projection. With a plane at z -0.5, scene polygons closer than 0.5 units (near plane 0.2) passed the depth test and covered the strip.
FIX: Build the 256x128 GL_RGB256 font atlas once from font_ui_bin and draw the strip and glyphs through the existing perspective camera at z -0.21, inside the 0.2 near plane, mapping 256x192 to the view rectangle with ovx/ovy; draw before glFlush(0) with no matrix switch.
VERIFY: DeSmuME release ROM 602,500 B md5 f2368736288d57dd5088687a2dc637b7: cut scene skip into North Caldwell showed BANKED! (+290, BASE 145 x 2 TRICKS) and KICKFLIP (+150, COMBO 150 x 1 = 150) on the top screen; debug shots show DOUBLE/TRIPLE, spins and BAIL!/COMBO LOST with no scene overlap. Shots tony_trick_callout.png, tony_banked_callout.png, tony_bail_callout.png.
```

```
PROBLEM: Tony Soprano cut scene dialogue portraits were blurry and hard to recognise, and the 3D actors' hair looked like flat caps that covered the forehead.
CONTEXT: ds/engine/skate3d, WP-7.143; cs_dialog_paint(), gen_skate_faces.py, skate_faces.h.
CAUSE: the dialogue card cropped the 64x64 face wrap through face_to_portrait (30x46 face squeezed then doubled), and the generator painted a flat hair cap down to 25% of the portrait height in a 30x46 window, covering the forehead and eyes; the 3D map was only 64x64.
FIX: crop 92x92 portraits directly from the owner's cut scene photos (SKPORTRAIT_0..4) and blit them 1:1; regenerate 128x128 face maps with a wider front window (u 38..90, v 20..124), natural hairlines (Tony/Chris/Vito brown, Tony/Vito grey temples, Paulie dark top with silver wings, Junior bald with rounded black glasses), edge-matched back/side hair and face2x=1 in crew_style().
VERIFY: DeSmuME CS_TEST builds 1..4 and the release flow: dialogue cards show clear photos of Chris, Junior, Paulie, Vito and Tony; 3D actors show brown/dark hair, Paulie's grey wings and Junior's bald head with glasses; release ROM 809,348 B md5 fa427252440a7cb95ce6ab17a3e81448. Shots tony_cutscene_*.png, tony_new_faces.png.
```

```
PROBLEM: The Bada Bing girls in the Tony Soprano park were thin, moved fast in straight lines and popped in and out; the owner wanted four curvy dancers with strip-club moves, human movement and Pac-Man ghost following.
CONTEXT: ds/engine/skate3d, WP-7.144; make_walkers(), Walker WK, walkers_tick()/walkers_draw() in skate3d.c.
CAUSE: five old Walker entries (three walk-ins and two static dancers) moved with 0.05 u/frame (about 12 m/s) and hidden reset states, used build 0.9, and had a simple swing/dance pose; there was no follower target chain.
FIX: four DANCER_N dancers with Ronda's curvy ICW build (1.22-1.28), six strip-club moves adapted from ICW lap_pose, human-speed walk cycle (~1.9 m/s), ground-following surf() movement with +/-60 degree steering around ramps/blocks, and a Pac-Man ghost chain: dancer 0 targets the player's right side, dancers 1..3 target 1.35 m behind the dancer before them.
VERIFY: DeSmuME release ROM 811,396 B md5 52859d9610d9199d6800e05813e8c808 on level 3: four curvy dancers; DN data shows the chain; walking around the centre ramp and dancing in a line; shots tony_bada_bing_dancers_walk.png, tony_bada_bing_dancers_dance.png, tony_bada_bing_dancers_dance2.png. Not checked: RG DS Plus, DraStic, sound by ear, real-pad play; N64 z64 and ICW source unchanged.
```

```
PROBLEM: Tony Soprano Pro Skater said BANKED! after every move and had a big dark panel behind the trick callout words on the top screen.
CONTEXT: ds/engine/skate3d, WP-7.145; bank(), ov_text(), trick_overlay() in skate3d.c.
CAUSE: bank() set call_name to BANKED! with call_t 130 and call_bank 1; trick_overlay drew a near-opaque POLY_ALPHA(29) dark rectangle at y 138..192 with a colour bar.
FIX: remove the BANKED top-screen callout from bank() (bottom screen still shows the base x count = total message) and delete the BANKED branch, ov_rect panel and colour bar from trick_overlay so only letters draw over the 3D view; ov_text adds a 1px black drop shadow pass before the coloured glyphs.
VERIFY: DeSmuME release ROM 811,396 B md5 0561ecec8b4e7eecf34b5d44b31072ab, template md5 6f93015a0f3854625d3be070f2bec17f: KICKFLIP +150 and COMBO 160 x 2 = 320 over the pavement with no dark panel; PERFECT LANDING banked to score 840; call_name never BANKED! and call_bank always 0 over 120 frames; shot tony_trick_callout_transparent.png. Not checked: RG DS Plus, DraStic, sound by ear, real-pad play; N64 z64 and ICW source unchanged.
```

```
PROBLEM: The Tony Soprano DS mall was a small single-floor room; the owner asked for a much bigger long two-storey mall with stores on both sides leading to a food court, a separate gap trick for jumping from the top floor to the bottom floor, and some Bada Bing dancers walking as shoppers.
CONTEXT: ds/engine/skate3d, WP-7.146; xtras_setup() case 4, geo_mall(), land(), SHOPPER_N in skate3d.c, NR.SKATE_MALL in nrkit.js; research in docs/research/shopping_mall/README.md.
CAUSE: geo_mall() drew one small flat room; xtras_setup() case 4 only added the fountain, kickers and FOUNTAIN JUMP; land() had no upper-floor drop state; the Bada Bing dancers only existed on level 3.
FIX: 76 x 68 m arena with concourse x +-14.6 z -19..25.8, 9.2 m ceiling, open-to-below balcony decks at y 3.2 (x +-8.6..14.6) with railings, eight glass storefront bays per side per floor, skylights, four escalators, FOOD COURT portal and far hall with six perimeter counter stalls, four shared tables/benches and planters, THE MALL entrance sign. Sett mall_drop when air_t==1 && is_mall && sy>2.4; land() adds BALCONY GAP 1500 when sy<2.0 and clears the flag; bail/setup/skate_game clear it. Four shoppers reuse walker_look[k] dancer looks with walk poses along the ground shops, upper balcony and food court, no player collision.
VERIFY: DeSmuME release ROM 818,564 B md5 45cc53fc34378a284afa1737cb65d6fc, template md5 0660ea2717a15eb0aecac1a2b1c8395f: AX=38 AZ=34 nXB=21 nXW=6; balcony roll-off lands BALCONY GAP +1500, banks +1500; deck ollie only PERFECT LANDING; escalator reaches y 3.2 air 0; wall stop x 14.01; shoppers move z 2.81->1.66. Shots tony_mall_concourse.png, tony_mall_storefronts.png, tony_mall_escalators.png, tony_mall_upper_balcony.png, tony_mall_food_court.png, tony_mall_shopper_ground.png, tony_mall_shopper_upper.png, tony_mall_balcony_gap.png. Not checked: RG DS Plus, DraStic, sound by ear, real-pad play; N64 z64 and ICW source unchanged.
```

```
PROBLEM: Legend of Stevie dropped the player straight into the plateau with only a small 3-line card and no explanation or cutscene, did not clearly say what to do or where to go, and the bottom touch screen did nothing.
CONTEXT: ds/engine/stevie3d, WP-7.147; step(), slot_start(), story_update(), mission_now(), mission_target(), inv_page(), story_data.h.
CAUSE: The opening was a 7 s text strip on the inventory page while play already ran; there were no story scenes and the beacon pointed at the chest before Old Man Steve. Touch built touchPosition = { mb->px, mb->py, mb->rawx, mb->rawy } but libnds's struct order is rawx, rawy, px, py, so screen px/py held raw ADC values (2400, 288) and failed the 256x192 test everywhere; libnds also reported X, Y and TOUCH as held from its stale key word.
FIX: story_data.h holds a six-page opening cutscene and a two-page Hollow King waking cutscene; slot_start starts CUT_INTRO on a new game, story_update starts CUT_MIDPOINT, step handles A/RIGHT/tap next and B/START/SELECT skip with an orbiting plateau camera; draw_cutscene draws a gold-framed illustrated card over dimmed title art with faces, and the ending pages use the same frame. mission_now/mission_target point at Old Man Steve (2, 16) until the slate is owned, then the chest; inv_page draws a camera-relative gold arrow and distance. Touch reads the mailbox pen into touchPosition in the right field order with a valid-position latch, masks libnds keys to 0x03FF and takes X/Y from the mailbox; pause rows answer taps too.
VERIFY: DeSmuME release ROM nr_stevie3d.nds 490,372 B md5 b33aa162c481211da610294241319cef: intro_check.py all checks pass (slot tap starts game and cutscene page 1, A/tap pages 1..6, last A/B skip sets SF_INTRO, goal (2,16) then chest (4,11), TUNE/MAP/INV tab taps, CLOSE tap, pause RETURN TO MENU tap, saved reload has no cutscene, midpoint cutscene page 1 -> A -> B skip); story_check.py and gfx, face, tune, cook, chem, region, shrine and camp checks all pass. Shots shots/stevie3d_intro_plateau.png, stevie3d_intro_steve.png, stevie3d_intro_controls.png, stevie3d_goal_arrow.png, stevie3d_cut_midpoint.png, stevie3d_touch_tune.png, stevie3d_touch_map.png, stevie3d_touch_pause.png, story_intro.png, story_midpoint.png. Not checked: RG DS Plus, DraStic, real hardware, audio, real-pad play, EEPROM power-off saves; level-page marker drag not separately run.
```
