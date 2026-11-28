
## v1.5 - DS for everything
Done: DS Arcade engine (engine/arcade, 10 modes + music maker, ARCF section, NR.buildDSArcade, tools/arcade-cli.js, tests/arcade_rom_e2e.py 11/11 in DeSmuME);
Fit matrix DS coverage 39 of 39; Moonlight Holler world preset + bottom-screen panel (world.panel flag in WRLD header byte 2; MAP/WORLD/ITEMS/CHESTS tabs, touch + L/R).
Honest limits: DS FPS is a raycaster (flat-shaded walls, billboard enemies, no textures); DS arcade games have no music yet (beeps/noise only);
Auto-Balance bots still cover only shmup/race/falling; arcade DS games are not auto-tested beyond boot/draw/input.
Still not built: GB/NES/GBA sound drivers, SNES/DS scene router test, timeline/banner/melody editor tools, PSX/N64 exporters, other engines on GB/NES/GBA, scanning Windows/Xbox games.

## v1.5 batch 2
Done: kit/nrknowledge.js (9 consoles, 30 fixes, lookup/context/record), AI.help, Fix tab panel, tests/test_knowledge.js (19) + knowledge_e2e.py; DS arcade music (SONG section, chip voices, song_step verified advancing in DeSmuME).
Beeps in the arcade engine now use PSG channels 12-13 / noise 15 (they were on PCM channels 0-3 before, which cannot play PSG).
Note: audio output itself is not auditioned (no audio capture in the test emulator); verified by the sequencer advancing and by sound commands being sent.
Next: cutscene tests (DS/SNES), timeline editor, banner designer, GB/NES/GBA sound, scanning, PSX/N64.

## v1.5 batch 3
Found: cutscenes were data only (no ROM could play them). Built: CUTS section + play_scenes() in the DS platformer engine (intro / before level / ending), NR.patchBanner (icon + titles + CRCs, verified vs independent CRC), Story & Banner tab, tests cutscene_rom_e2e.py, story_e2e.py.
Not verified: the ending scene path (code mirrors the others), and the banner on a real RG DS Plus.
Not built: cutscene playback on SNES / GB / NES / GBA / PC and in the DS world engine (worlds use map intro text instead); a visual timeline with images/portraits.
Still to do: GB/NES/GBA sound, scanning, PSX/N64.

## v1.6 (motion data + Moonlight Holler item audit)
- tools/motionscan.py + motionbuild.py (in kit tools/): read NSBCA joint animations from a DS ROM you own and keep ONLY measurements
  (timing, angular speed, ease profile, root drop). Run on SvR 2008/09/10: ~9,800 clips -> 15 move classes (kit/nrmotion.js).
- kit/nrmotion.js: ease/spring/speed-limit/fall-bounce/hit-impulse helpers + 3 knowledge-DB fixes (mechanical motion, falls, limb speed).
- ICW (icw/rom/source/motion.c, motion_lib.h): render-side motion layer - springs per joint with overshoot, limb speed limits, falls with bounce, hit whips.
- Super Moonlight Holler: item audit found clay, scarecrow, chest unobtainable -> clay in hardware shop, scarecrow/chest craft recipes. Gems come from geodes.
- STILL TO DO: Stardew-parity checklist + own Stardew-style character for Moonlight Holler; Item Audit tool in the studio; skating/racing motion data (needs 3D skate/racing ROMs - only SvR has BCA0 here);
  apply motion layer to arcade/skate minigames; GB/NES/GBA sound; PSX/N64 exporters; Windows/Xbox scans.
- Moonlight Holler v2.x: 3 new original characters inspired by Stardew's Krobus / Junimo / Wizard but with a new story:
  Hush (shadow merchant: shop 8 of gems/rare finds, weekly shadow shard at 6 hearts), Glim (lantern wisp: at 4 hearts wisps water the whole farm every night),
  Old Thistle (hermit mystic: at 4 hearts trades a spirit essence for max luck for the day). New saves needed (villager count 20 -> 23 changed the save layout).
  Built clean + 1500-input random crash test clean. NOT yet verified in person: that Hush/Glim/Thistle appear at the scheduled spots and the shop/blessing dialogs run (needs a manual play check).

## v1.7
- kit/nritemaudit.js + Fix-tab "Item Audit": proves every item has a source (shop/drop/gift/recipe with obtainable ingredients). tests/test_itemaudit.js.
- Moonlight Holler: jar makes mayonnaise (eggs) and cheese (milk); skill perks at levels 5/10 (sell price); 8 achievements (+500g). Build clean, 1500-input crash test clean.
- ICW: motion layer now also drives the arcade brawler and the Jabroni Hawk skate game (bail = real fall + bounce). Random-input crash test clean.
- STILL OPEN: Moonlight Holler greenhouse + pets, in-person check of Hush/Glim/Thistle; GB/NES/GBA sound; PSX/N64 exporters; Windows/Xbox scans; cutscenes on SNES/GB/NES/GBA/PC; banner on real hardware.
- Moonlight Holler: greenhouse key (hardware shop, passive): crops grow/survive in any season; all seeds sold year-round. Pets still not built.

## v1.8 - sound for GB/GBC/NES/GBA exports
- mini engine: snd_tick player (first song, two best melodic tracks on 2 pulse voices) + 5 effects (jump, coin, hurt, stomp, level clear). HALs: GB/GBC NR registers, NES APU pulse 1/2, GBA PSG ch1/ch2. Data at extra header +10/+12.
- Verified: GB audio non-silent (PyBoy), GBA sound channels report active (mGBA), all engines still play to the win screen (mini_e2e 14 pass). NES: builds and plays; audio not measured (no APU readback in the test emulator).
- Limits: no noise/drum channel or triangle; one song; effects steal the bass voice for ~0.2 s.

## v1.9 - Nintendo 64 and PlayStation exporters (2D engine)
- mini engine now exports to N64 (.z64, libdragon, software PPU, 2 square voices) and PlayStation (PS-EXE, PSn00bSDK, software PPU -> VRAM, SPU square voices). Both open on the NOTAREAL logo.
- Shared src/softppu.h renders the same GBA-layout data blob (BG ring, 8x16 sprites, 16 palettes) into a 240x160 box centred in 320x240.
- Studio: PlayStation and N64 are now selectable (ready) and export through the same Export ROM button. mini_e2e checks both reach gameplay (16 pass); test_mini 48 pass.
- Bug found on the way: a `const` data blob defined in the same file as the PPU was constant-folded by the compiler (all zeros) -> black screen. Blob now lives in its own file (nrd_n64.c / nrd_psx.c).
- PSX is delivered as PS-EXE (disc image would need EDC/ECC); N64 audio and PSX audio are built but not measured (no audio readback in the test harnesses).
- 3D engines for PSX/N64 already exist as separate game engines (Domino Run, CS64); they are not template-driven in the studio yet.
- STILL OPEN: cutscene playback on SNES/GB/NES/GBA/PC; Windows/Xbox scans (run the scanner on your PC); Moonlight Holler pets + in-person check of Hush/Glim/Thistle; banner on a real RG DS Plus; real-hardware checks for N64/PSX.

## v1.9b - cutscenes on GB/GBC/NES/GBA/N64/PSX exports
- Project "cutscenes" (intro / before level N / ending; speaker + text) now play as text screens in the mini engine (START advances). Extra header +14 = table. Up to 8 scenes. NES data room trimmed 20480 -> 20000 bytes to fit.
- Verified on GB (PyBoy) and PSX (PCSX). Not built: SNES and PC cutscene playback (separate engines); Moonlight Holler pets; real-hardware checks.

## v1.10 - cutscenes on SNES and PC
- SNES engine (snes/side2d/src/main.c): play_cs() + CUTS data section (intro / before level N / ending text screens, START or A advances). Exporter writes up to 8 scenes. Verified in Snes9x (intro, level-0, regression test 7/7 pass).
- PC / Xbox player (nrpc.js): 'cs' scene, intro + before-level (detected on map change for platformer projects) + ending on win. Verified in Chromium.
- Cutscenes now play on every export target: DS, SNES, GB, GBC, NES, GBA, N64, PSX, PC.
- Studio (editor) rebuilt; desktop program zip rebuilt as 1.10.0.
- STILL OPEN (need your hardware / PC): Windows + Xbox game scans; real-hardware checks (RG DS Plus banner, N64, PSX); Moonlight Holler pets + in-person Hush/Glim/Thistle check.

## v1.11
- New-game wizard now follows the real engines: PC console is available; every game type shows a tick per selected console (DS 39, PC 38, others the 7 platformer types). Types a console lacks are made for DS/PC instead. Every type builds a starter game from its template.
- psx/n64 added to the fit matrix (platformer). Kid mode toggle and the Lakewood Run example button removed.
- Honest limit: GB/NES/SNES/GBA/PSX/N64 still only have the 2D platformer engine.

## v1.12 - more game types on every console, skateboarding, first-person 3D, reference games
Done (all tested):
- Skateboarding (nrarcade 'skate', PC / Xbox / desktop): 9 flip tricks, 9 grabs, 9 grinds, manuals, spins to 900, balance meters on rails and manuals, special meter (double points), combo multiplier,
  bails, S-K-A-T-E letters, gaps, 3 parks with goals; ease curves from the measured motion library (nrmotion). Small consoles get a "skate run" (side-scrolling skate course on the platformer engine, skate physics preset).
- First-person shooter ROM (NRMODE 4) on Nintendo 64 and PlayStation: real raycast 3D (textured walls, shaded sides, billboard enemies, pickups, exit, hearts, lives), maze levels from the Level tab, tests/fps_e2e.py (both consoles).
  Not built: first-person ROMs for GB / NES / GBA (no frame buffer there).
- Military shooter (nrarcade 'military'): 4 campaign missions (clear / kill all / recover intel / extract) with briefing, 5 weapons with reload and spread, grenades, ammo drops, enemy fire; zombie mode with rounds, buy pad, points.
- Bracelet shop (nrarcade 'craft'): Friendship Bracelets life sim - customers, orders, 6 patterns, thread stock and shop, weaving with a knot-timing bar, reputation, rent, day summary, goal cash.
- Berea: After the Fall (NRWorld.berea): Fallout-style survival RPG world (settlement, road, college ruins with boss, cave, bunker; trader, doctor, quests with flags). Template 'survival_rpg' (title names are no longer game types).
- RPG / open-world templates now route to the RPG ROM on all small consoles when the wizard console is a small console.
- Fit matrix: GBA/GBC/GB/NES 20 types, N64/PlayStation 23, DS 38, PC/Xbox 38.
Honest limits: small-console RPG ignores quest conditions (warned at export); skate trick system, military shooter and bracelet shop are PC / Xbox / desktop (the DS ports of skate and craft are not built);
fighting / wrestling and the arcade types (shmup, breakout, falling blocks...) are still DS + PC only; SNES has platformer only; N64 / PlayStation RPG world is flat top-down (3D view planned); PC / Xbox "3D" is pseudo-3D / raycast, not polygons.

## v1.13.0 (3D games, physics library, art tools, any-game scanner)
Built (PC / Xbox / desktop window only):
- kit/nr3d.js software 3D renderer (z-buffer, lighting, fog, shadows, collision, A* nav); kit/nranim.js humanoid rig with ~70 authored clips, idle manager
  (foot tap, check watch, look around...), work/combat clips, 9 character styles. Ease timing uses the measured motion classes; the poses are authored, not scanned.
- kit/nr3d_sandbox.js: Mario-64-style movement (jump chain, long/back/side flips, wall kick, ground pound, ledge grab, Lakitu camera), open world, boss, stars.
- kit/nr3d_war.js: Halo-style large-map shooter (regenerating shield, grenades, melee, motion tracker, cover/flank/ambush AI, zones, checkpoints).
- kit/nr3d_store.js: Convenience-store job sim with GTA-style controls and HUD: register + change counting, stocking, mopping, shoplifters, late robbery,
  customer moods from GTA pedestrian stats, reputation, day/night. tests/bots3d.js plays full shifts.
- Genre job_sim added (40 templates). Platformer_3d / open_world_3d / military_shooter / shooter_tps give the 3D versions when the console is PC or Xbox.
- kit/nr3dpresets.js (presets per mode, GTA tables, Fallout 2 stats/skills/perks names + the standard derived-stat formulas), kit/nrphys.js (57 GTA III vehicle handling
  rows, 6 movement packs, 13 surfaces, small car model), kit/nrtex.js (20 seamless textures, 16-tile ground sets, 11 parallax backgrounds, console palette reduction, PNG export),
  AI.art(text, llm) routes prompts to those tools with or without a local model.
- kit/nrscan.js: scanAny() reads split zips (.001), zip64, raw BIN/CUE, ISO, DAT2 archives, folders; streams a zipped disc without unpacking it and keeps only numeric
  tables (handling, weapons, ped stats, light cycles, object physics) -> physics_library.json in the data folder. Research Lab has the panels.
- presets/gta_tables.json, presets/gta3_reference, presets/fallout2_reference.json (names only).
Tests: tests/test_3d.js 42 checks; all other unit tests and the e2e suites that were run pass.
NOT built / honest limits:
- N64, PSX, DS (and all small-console) ports of sandbox3d / warfare3d / store3d: they need C ports in mini/src/game.c. The fit matrix lists them PC / Xbox only.
- No vehicles inside the 3D games yet (the car model exists in NRPhys but is not driven in a world). No Fallout-style turn-based RPG engine yet (data is in presets).
- War campaign: the test bot clears zones but did not finish the whole campaign in the time limit; difficulty not tuned by a human yet.
- Store game: first visual pass, shelf goods are flat bars; no sound or music yet. Fallout 2's art, maps and text were not copied. GTA map layouts not used (only tables).
- The scanner classifies tables by file name and column shape: check the labels on a new game. Physics pulled from a game is only as good as that game's text config files;
  games that keep physics in code (most console games) need the Research Lab code scan instead.
- Not verified on real hardware (RG DS Plus). Xbox build is still the controller-ready PC package, not a store-ready GDK build.

## v1.14 - Friendship Bracelets life sim + grouped editor
Done: kit/nrlife_data.js, nrlife.js, nrlife_ui.js (crafting_sim on PC/Xbox now builds the real life sim; small consoles keep the old craft minigame), tests/test_life.js (14), grouped editor nav, AUDIT_CHECKLIST.md, presets/design_refs.json.
Not built yet (see AUDIT_CHECKLIST.md): Fallout-style open-world RPG engine, warfare open world + third-person, DS skating rebuild, DS port of the bracelet game, per-type full studios, device-profile test panel.

## v1.14b - Convenience Store 64 remake
Done: store3d now starts on a GTA-style street (traffic, pedestrians, lamps, day/night, shop fronts, barrel fire). Ol' Gus (hobo, 22 funny lines, $1 tips unlock radar intel / lucky cap / fewer thieves) and Mack (crewcut, sunglasses, trenchcoat) who sells bat, pepper spray, taser, shotgun and 9 gear upgrades. Wallet, shift pay, V swap weapon, X use; save() carries wallet/weapons to the next shift. New styles hobo/dealer, sunglasses/coat/beanie/beard/crewcut in nranim. Presets: Convenience Store 64 (GTA street), Armed shift, Inside only. tests/test_store64.js (31).
Limits: shift length unchanged; one block of street, not a full city; no audio; weapon visuals are simple shapes.

## v1.15 - Open-world wasteland RPG (rpg3d)
Done: kit/nr3d_rpg.js (first/third person, SPECIAL with 5 archetypes, 10 perks, level-ups, real-time shooting + VATS-style targeting with body parts and AP, Pip-Boy menu, dialogue trees with stat checks, barter, 3 quests, companion dog, radiation zones, crates and loot, day/night, 160x160 map with town, raider camp, vault, ruins, crater), 6 presets, survival_rpg on PC/Xbox now builds it, tests/test_rpg.js (34).
Limits: no audio; one map; enemies have no line-of-sight checks (walls do not block shots); no save/load yet; no vehicles; not on DS/small consoles.
Still not built: warfare open world + third person + vehicles, DS skating rebuild, DS/N64/PSX ports of 3D games.

## v1.16 - warfare open world, DS 3D skating, ICW body physics
- Warfare (nr3d_war.js): map 128 -> 200 m with a fuel depot and a radio station; V / Select = first/third person; E = get in/out of the jeep (Up/Down drive, Left/Right steer, Z fire from it, run enemies over, crash damage). tests/test_war_open.js (14).
- DS skating rebuilt as a real 3D engine (engine/skate3d, ported from ICW's Jabroni Hawk): third-person park, 3D skater with solved feet + motion layer, face from the CAW generator, 3 parks (Plaza, Bowl, Street), 3 goals per park, grinds/manuals/grabs/flips/spins/special, tuning + skater look from the SKCF block (NR.buildDSSkate). The earlier 2D side-view DS skate mode was removed. Tested in DeSmuME (screenshots of all 3 parks).
- ICW motion layer (icw/rom/source/motion.c): body physics - mass scales spring stiffness and hit whip, momentum lean/bank from velocity, directed hit reactions (head/torso/arms follow the blow), limp ragdoll after knockdowns, landing squat, fatigue slouch. 6000-frame random-input run clean. Lives in the ICW project, not the kit zip.
- Honest limits: native DS/PSX/N64 ports of sandbox3d/warfare3d/store3d/rpg3d are NOT done (PC / Xbox only); skate3d is DS only (PSX/N64 skating not built); skate3d has no audio yet; jeep has no ramps/terrain height; per-type studio panels not started.


## v1.17 - Memphis Sigil, Korg data, DS 3D worlds
- Memphis Sigil: DS drum/bass workstation (engine/sigil), Sigil Studio tab, music_maker template exports it. See docs/SIGIL.md.
- Korg DS-10/M01 data extracted and applied (docs/KORG_DATA.md).
- DS 3D world engine (engine/world3d): sandbox, warfare and wasteland modes on DS from the same kit worlds (kit/nrworld3d.js).
  Box geometry only, no textures, no jeep/dialogue/store/music on DS.
- Arcade tab: ROM-data presets panel.
- N64 and PlayStation 3D ports of the same worlds (engine/w3soft, docs/W3SOFT.md): software-rendered, tested in the N64 and PCSX emulators; not run on real hardware (PlayStation will be slow).
- DS skating audio (engine/skate3d): roll and grind loops, ollie, tricks, landing, bail, combo bank and goal sounds through the ARM7 mailbox; checked by command counters in the emulator (tests/skate_audio_e2e.py), not by ear.
- Not done: Sigil FAT save unverified on hardware.

## v1.18 - Bracelets ROM, store on N64/PSX, engine updates
- Friendship Bracelets DS ROM (engine/bracelet, kit/nrbracelet.js, docs/BRACELETS.md): bead shop -> design strands -> stall with 24 customers -> 28 days / 8 chapters / 8 endings; its data (beads, prices, patterns, customers, chapters, endings) is now in the program. Crafting-sim template on DS opens the Bracelets tab.
- Convenience Store job sim on N64 and PlayStation (engine/w3soft store mode, docs/W3SOFT.md): street + shop, customers, register change, stocking, mopping, shoplifters, robber, Gus, Mack, wallet, day/night, shift pay. Reduced scope (no traffic/cutscenes/gear upgrades); tested on a host build and in the N64 + PCSX emulators.
- Engines tab (docs/ENGINES.md): list/export the embedded engines, replace one with a newer build, add engines for future games, engine packs (.nrengines), desktop program update (.html) with safe mode.
- Not done: Bracelets has no save file and no 3D town; store port not tried on hardware; new game types still need a program update (engine pack alone is not enough).

## v1.19 - god sim, frontier shooter, progression, extreme sports, rail shooter, baseball
- Done: Cosmos Keeper (DS ROM + PC), frontier shooter (N64 / PSX), progression data from SMW, skate / snow / BMX engine, rail shooter, baseball (PC only).
- Not verified: no hardware run (RG DS Plus) of the god sim or frontier ROMs; audio not heard by ear; DK levels not parsed (SMW only); sport visuals reuse the skateboard drawing.
- Remaining stand-ins: vehicle_combat weapons, 3D platformers, shooter_tps on PC / DS.

## v1.19b - engines
- Vehicle combat (weapons), 3D side-scroller (2.5D), 3D platformer restricted to 3D-capable consoles. All three new kinds are PC / Xbox / desktop only except the platformer.
- Not verified: no hands-on feel testing (bots only), no audio for the new engines, the 2.5D course is generated (not hand-authored), enemy density does not scale along the course, no port of combat / side3d to DS / N64 / PSX.
- Remaining stand-in: shooter_tps on PC / DS.

## v1.20 - jewelry 3D graphics, coloring book engine, over-the-shoulder camera
- Done: nrgems.js (3D gems / beads / charms), nrcolor.js (coloring book), third-person camera for shooter_tps on PC / Xbox.
- Not verified: no hands-on feel; gem sparkle and charm looks were judged from rendered contact sheets only; the DS Bracelets ROM does not use the 3D graphics; coloring pages cannot be added from the Studio UI yet (they are plain data in nrcolor.js).

## v1.21 - engine kits: every engine as a finished game, with its own art editors
- Done: kit/nrenginekit.js - one playable starter for every engine ROM the studio ships (24 kits: DS side-scroller, SNES side-scroller,
  SNES kart, SNES basketball, DS puzzle, DS fighter, DS wrestling, Wrestling 64, DS arcade, DS skate, DS Sigil, DS god sim, DS bead shop,
  DS 3D world, N64 3D world, PSX 3D world, Moonlight Holler GBC, mini engine on GB/GBC/NES/GBA/N64/PSX, PC package). Each starter comes
  from the same builders the exporters patch into the ROMs, so opening a kit gives a game that plays, not a mock-up.
- Each kit lists what you can change: every string the player reads (title, levels, cutscenes, dialogue, Moonlight Holler's sign and
  neighbour lines), its sprites (with a per-sprite pixel editor and a library swap), its textures (tile sheet, sky/land/wall), its
  backgrounds (backdrop and skyline), its timeline (NRTimeline.forProject for that engine) and prerendered screens.
- Prerendering: NREngineKit.prerender drives the opening screen at the engine's own resolution and writes a real PNG with no browser
  (its own PNG reader with zlib inflate and a stored-deflate writer); sheet() lays every sprite on one sheet, card() makes a title card.
- New Studio tab 🧰 Engine kits, tests/test_enginekit.js (282 checks: every kit starts, has text/sprites/textures/backgrounds/timeline,
  text round-trips, engine-specific data is present, PNGs decode at the engine resolution with real colour, Moonlight Holler dialogue edits).
- Fixed: a DS skate project exported through the platformer exporter instead of the skate engine (exportRom routed only the NRWorld3D
  modes); the 3D world / warfare / sandbox modes and skate now all go to the DS arcade exporter that carries them.
- Not verified: no hands-on play of the starters here and no emulator run of the rebuilt DS skate ROM; the browser prerender preview uses
  canvas, so it is not the same code path as the tested node renderer (same layout, different implementation).
- Honest gaps: engine source folders with no engine ROM in the program (ds/basketball on PC, ds/w3soft) have no kit, because a kit is a
  starter written into a ROM and there is no ROM to write into; Moonlight Holler's maps, items and art are still not editable (dialogue is).

## v1.22 - the full game plan, per engine, checked and filled
- Done: kit/nrplan.js turns what the audits promise for a finished game into 13 checkable items (playable content, title screen,
  the game as timeline steps, ending/credits, music, sound effects, DS banner, DS bottom screen with buttons, shared cast, library
  art, the four editors, a timeline that validates for that console, and a screen that prerenders) plus each engine's own capability
  list from docs/ENGINE_AUDIT.md (painted levels, cutscenes, track designer, teams, puzzle board, fighters, move set, roster, ring,
  N64 match rules, minigame design, skate park, patterns, stages, shop, 3D world + shared art, Moonlight dialogue and maps, levels,
  PC page). Statuses are done / partial / na, and a partial always carries the reason.
- Done: every starter now satisfies the plan - NREngineKit.start runs NRPlan.complete, so each of the 24 engines opens with a title
  screen, its own gameplay steps, credits, music, sounds, DS banner and bottom-screen buttons (DS), the shared cast and library art.
- Done: the engine's own content is written, not just referenced: intro + ending cutscenes for the 2D engines (CUTS), a custom skate
  park with all 7 letters (SKPK), a shoot-em-up design with 3 enemy types, 3 waves and a boss (SHMP), a designed kart track (RACE),
  the fighting ring, and the fighter's move set.
- Done: 🧰 Engine kits shows the plan checklist for the open engine and a "Complete the plan" button; tests/test_plan.js (284 checks:
  every engine has no missing item, the timeline opens on title and ends on credits and validates per console, DS kits have banner
  and working buttons, the plan is idempotent, the engine content is really in the project, and partially-planned engines say so).
- Not verified: no emulator run of a starter carrying the new SHMP/SKPK/RACE/CUTS content (the builders are the existing tested ones,
  the data shapes come from their own docs); the installed Windows app; the browser checklist is not click-tested.
- Still partial by design (and reported as partial, never as done): Moonlight Holler's maps/items/art, SNES basketball's teams and court,
  and the built-in content of engines whose designer you have not used yet.

## v1.23 - every function reachable by the person and by the assistant
- Done: kit/nrcapabilities.js indexes the program: 83 capabilities, each with the tab/function the user reaches it through and
  the assistant tool that does the same thing. tests/test_capabilities.js audits both sides for real (the editor source must
  contain that function, the page must contain that tab, nrtools must hold that tool), and reports 0 with no surface, 0 with no
  tool and 0 assistant tools missing from the index.
- Done: kit/nrkitai.js adds the 11 assistant tools the engine kits were missing - list_engine_kits, open_engine_kit, kit_texts,
  kit_set_text, kit_sprites, kit_set_sprite, kit_textures, kit_set_texture, kit_backgrounds, kit_set_background, kit_plan_check,
  kit_plan_complete, kit_timeline_rebuild, kit_prerender - all writing the open project, never a copy.
- Done: Engines tab > Developer tools lists all 36 developer tools with their permission level and a Run button that goes through
  the launcher's existing /api/dev bridge (same tools the assistant calls, same arguments); Engines tab > "Every function, and where
  to find it" shows the whole index with its assistant tool names.
- Fixed (found by the audit): the Asset library, 3D level / content builder, Berea and Moonlight Holler tabs had no nav button, so
  they were unreachable from the interface even though the code was there. All four now have one.
- Verified: the packaged desktop program serves /api/dev/tools (36), the page carries all five tabs, and dev_doctor runs through the
  UI endpoint; test_capabilities 27, test_enginekit 282, test_plan 284, test_tools 38, test_devtools 46, test_kit 41, test_aiagent 14.
- Not verified: clicking the new Developer tools Run buttons in a real desktop window (the endpoint behind them was exercised);
  a real AI model choosing these tools (no model here).

## v1.24 - the DS screens, the fix register, and every game type on every console
- Fixed (DS screens): the plan said "bottom screen done" while the exported ROM had no second screen. The exporter and
  engine/side2d use P.touch -> a TPAD section (256x192 pad picture, buttons with engine actions, live widgets); the plan
  was writing buttons into P.ds.bottomScreen, which nothing reads. DS starters now get P.touch (command layout, restart /
  pause / map / music), so the shipped ROM has a working touch pad, and the plan splits into "bottom screen (the ROM draws
  it)" = done and "buttons that jump to timeline scenes" = partial, with the reason (the ROM reads actions, not scene jumps).
  tests/test_ds_tpad.js checks the TPAD section in the real data block (13 checks), including other DS kits.
- Fixed (every game type + console): NRTemplates.apply never attached a timeline - the studio's template screen added one
  afterwards, so games made by the assistant, by tests or by the matrix had no timeline at all. apply now attaches it for
  every engine. kit/nrmatrix.js measures the result: 430/430 (43 game types x 10 consoles) open as editable games - text,
  sprites, backgrounds and a title-to-credits timeline - with 0 gaps. tests/test_cover.js checks every pair, and renames
  text and swaps sprites on one project per console to prove the surfaces are live.
- New (fix register, for the assistant and the person): kit/nrfixes.js records 12 fixes with symptom, cause, fix, files and
  test (DS TPAD dead data, launcher port 0, GCC 15 string, bin2o README, pngjs, sh vs bash, python3 in BlocksDS, tab without
  button, skate export routing, plan claiming done, kit without AI tool, Moonlight line edit). The assistant reads them with
  fix_list / fix_about / fix_record (auto-seeded into nrknowledge FIXES so existing prompt lookups find them) and the Fixes
  tab shows the same register; cover_report answers "can I make X on console Y".
- Capability index grew to 85 rows, still 0 missing screens, 0 missing tools, 0 orphan tools.
- Verified: test_cover 57, test_fixes 25, test_ds_tpad 13, test_capabilities 27, test_plan 284, test_enginekit 282,
  test_kit 41, test_tools 38, test_devtools 46, test_aiagent 14, test_timeline_types, test_emu_matrix 10,
  test_export_console 11; the packaged Windows build serves the new page and 36 dev tools.
- Not verified: a DS ROM running on hardware/emulator after the TPAD wiring (CI's DeSmuME job runs the bag test only);
  the touch pad's on-screen look, which needs an emulator screenshot.

## v1.25 - the plan has nothing left unfinished, and the repo front page matches the program
- Done (shared cast): the plan's last two open items are closed. The cast is now shown by the engines that have a character
  surface - cutscene speakers, fighters' names, wrestling roster, the skate look - and engines with no dialogue, roster,
  fighter or skater report "not applicable" with the reason instead of a vague "partial". The intro/ending cutscenes now
  speak as the character from the Characters tab, and fighters are named after it, so editing the cast changes the game text.
- Done (DS scene buttons): every bottom-screen button now carries both the scene the editor and PC preview jump to and the
  engine action the DS ROM performs (restart / map / select), so a tap does something on hardware as well.
- Result: across 24 engine starters the plan is 283 done, 0 partial, 0 missing, 53 not-applicable (engine has no such
  feature). tests/test_cover.js fails if any starter is ever left with a partial or missing item again.
- Done (GitHub front page): README.md rewritten to describe the program as it is - 430 editable game type + console pairs,
  24 engine starters, the capability index (85, both surfaces), the fix register, the console capability checks, the test
  commands and the CI jobs.
- Verified: test_cover 59, test_ds_tpad 16, test_plan 294, test_capabilities 27, test_fixes 25, test_enginekit 282,
  test_kit 41, test_tools 38, test_devtools 46, test_aiagent 14, test_timeline_types, test_export_console 11,
  test_emu_matrix 10; the packaged Windows build serves the page with the new tabs and the fix register.
- Not verified: DS ROM behaviour on a real emulator screen after the extra button actions (the actions are the engine's
  existing ones; CI's DeSmuME job boots the bag test only).

## v1.26 - playing a built game, and the truth about emulators
- Corrected claim: the studio has **no emulator inside it** and never did. `kit/nremu.js` is a bridge that starts emulators
  installed on the computer; no screen called it. docs/EMULATORS.md now exists (editor_fit.js pointed at a missing file) and
  says exactly what is and is not built in, with the console table and install steps.
- Done: `▶ Play in an emulator` in every build window (the launcher's new `POST /api/play` writes the ROM to
  `Notareal_Data/play/` and starts the console's emulator; with none installed it lists what to install). Test play on a game
  type that has no canvas player now builds the ROM and offers the same button instead of failing on a missing level.
- Done: assistant parity - `emulator_play_file` (console from the extension) next to the existing adapter-id `emulator_play`;
  shared `NREmu.platformFor()`/`EXT` used by the launcher, the tool and the tests.
- Verified: tests/test_play.js 7 (mapping for every exported console, an adapter for each, missing-emulator steps, and the
  real launcher endpoint with a stub emulator: ROM written, correct size, emulator started with that exact file, bad requests
  refused); test_devtools 46, test_capabilities 27, test_plan 294, test_cover 59, test_tools 38, test_ds_tpad 16.
- Not done, and now stated plainly in the README: the Characters creator reaches wrestling, the skater and the fighters only;
  every engine's own art lives in its Kit panel (text, sprites with a pixel editor, textures, backgrounds) and engine-internal
  art such as generated faces is not exposed as pixels. Sigil is a music maker by design, so its "play" is the sequencer.
- Not verified: launching a real emulator on a machine that has one installed (the test uses a stub binary); no GUI window.

## v1.27 - the game shell: every pair opens with a title, menu, story, ending and credits
- Done: `kit/nrshell.js` writes a shell into every (game type x console) project - title, tagline, story (intro / goal /
  ending), credits, a start menu (Start first, then Story / How to play / Credits) and the timeline steps title -> story ->
  game -> credits. `NRTemplates.apply` applies it, so all 430 pairs have it; `audit()` says what is missing.
- Done: the shell reaches the ROM. The story becomes CUTS on the DS/SNES/PC/2D engines, and on the DS arcade engine the title,
  story and credits are SCNS scene cards (buildDSScenes now accepts title/credits as cards). The story speaker is the
  character from the Characters tab, and editing `story.intro` updates the shell-owned cutscene text.
- Done: one editor for it - **Story -> Game shell** (title, tagline, story, ending, credits, menu items) - and the assistant
  gets `game_shell` (read + checklist) and `game_shell_set` (edit by path); both are in the capability index, so the audit
  reports no orphan tools.
- Verified: tests/test_shell.js 13 (430/430 pairs shelled, Start is first, audit can fail, dotted-path edits, the intro text in
  the real DS data block, and a four-scene SCNS block carrying the story and credits card text); test_cover 59; test_plan 294
  (285 done, 0 partial, 0 missing, 51 not-applicable); test_capabilities 27.
- Not done: engines other than the DS arcade router draw their own boot screens; the shell menu is data for them, not a
  rendered menu. Per-engine gameplay rules are still not editable, only their data.

## v1.28 - Friendship Bracelets is editable, not generated
- Problem: the Bracelets tab was 17 lines (title, seed, money, days, export). The beads, prices, patterns, customers,
  chapters and endings were regenerated from the life sim on every build, so none of the jewelry design could be changed.
- Done: `kit/nrbracelet.js` now holds the whole game as data in `P.bracelet.data` - beads / letters / charms / stones with
  name, RGB colour, kind, price and style tags; up to 30 patterns of 12 bead slots; up to 24 customers with two favourite
  styles, a favourite colour and a budget; up to 8 chapters with earning goals; and the endings. `B.seed(P)` makes the
  generated starter, `B.build(P)` writes exactly that data into BRDT, and the engine (which reads counts from the header)
  needs no change.
- Done: a real editor in the Bracelets tab - colour pickers, price fields, kind and style tags, twelve bead dropdowns per
  pattern, customer style/colour/budget, chapter goals, endings, add/remove rows, JSON import/export. The assistant gets
  `bracelet_data` and `bracelet_set`, both in the capability index.
- Fixed: chapter goals are cents in 16 bits, and the old writer wrapped 1000 and 1600 dollars through `& 0xffff`. Goals are
  now clamped to $655.35 with a warning. Beads are capped at the engine's 64-stock limit with a warning, and an empty shop
  is refused instead of writing a broken section.
- Verified: tests/test_bracelet_edit.js 22 - header counts, edited bead name/colour/price in the bytes, the twelve pattern
  slots, customer name, chapter goal in cents, the 64-bead cap, the goal clamp, and the refusal. test_bracelet 7,
  test_capabilities 27, test_shell 13, test_cover 59, test_plan 294, test_tools 38, test_devtools 46.
- Not verified: the new data set booted in DeSmuME (the existing e2e needs the emulator harness) or on hardware.
