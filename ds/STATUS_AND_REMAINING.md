Short parallel copy of `docs/STATUS_AND_REMAINING.md` (which carries the full release-by-release detail).
`ds/tests/test_fixes.js` reads this file, so keep the version entries here.

## v1.97 - the DS bottom screen follows the engine, and two stale tests tell the truth
- **A starter no longer ships a TPAD layout its engine ignores.** `nrtemplates.js` applied a template on top of the Lakewood base project, which carries `touch: { layout: 'stats' }`, so a puzzle or trick-sports starter inherited a touch block even though those prebuilt ROMs draw their own second screen. `T.apply` now settles the bottom screen against the engine that will run the project: a TPAD engine (2D side-scroller) gets the layout `NRTouch.recommend` picks for that game type, and any other engine keeps no dead TPAD section. Opening an old project file does the same, because `T.migrate` was filling a missing layout from the genre catalog instead of the recommendation.
- **`test_ds_tpad` is green (16/0, was 13/3).** The three checks that failed on every recent build are now satisfied by the code rather than the other way round: the DS side2d starter plans the recommended `mapscreen` layout (it had `stats`), and `ds_puzzle` / `ds_skate3d` no longer carry a touch layout their ROM ignores. `test_ds_screens` stays 7/0.
- **Two `test_world3d` checks were asserting a promise the code had already dropped.** They required the DS fit check to refuse the convenience store, but the DS packer now carries `jobsim` and `nrfit` reads DS support from the packer's own kind (that landed earlier), so the check returns `ok`. The two checks now assert what the code does: the DS export exists for a store project, and the store starter lists the DS among its consoles. `test_world3d` is 71/0.
- **Not verified:** the DS build jobs (`devkitARM`, `BlocksDS`) cannot run on this machine, so the starter build and engine rebuild steps were not executed here; every node suite the workflow runs was.

## v1.96 - create a character from a picture, and the 3D warfare game is editable
- **The Characters tab is a create-a-character screen.** `editor_cast.js` now builds a character on screen: body type presets (slim, average, heavy, tall, short), height and build sliders with a live body preview, sex, skin, hair style and colour, eyes, beard, top, pants and boots. Every number here is saved with the project and read by the engines that draw people.
- **A `.png` becomes the face the wrestling ROM paints on the head.** New `kit/nrfacepng.js` packs any picture into the engine's 64x64 RGB555 face wrap (8192 bytes, transparent pixels filled with the skin tone); the Face from a .png button reads the picture, packs it and stores it as `P.cast[i].faceWrap`, which `NR.buildDSWrestling` already writes into the FACE section next to WRCF. Photo face wraps still work.
- **The shared cast now reaches the 3D warfare game, and that game is editable.** `Anim.lookFor` turns a cast member's numbers into a drawable look, and `A.warfare3d` accepts `cfg.cast`/`cfg.player`/`cfg.enemyLooks`, `cfg.weapons`, `cfg.enemies`, `cfg.squads`, `cfg.loadout`, `cfg.rack` and `cfg.color`/`color2`. The Arcade tab grew the player picker, an enemy-look picker per enemy type, the four-row weapon table, the three-row enemy table, the squad switches and the two-weapon rack (Left/Right slot, Up/Down weapon, fire to deploy). The built-in tables are copied before edits, so changing one project never changes the next game.
- **Not carried over:** the same commit also put a rack and an unlock ladder into the 2D military shooter, but that game has since been rewritten on main (career, medals, executions, perks, a larger arsenal). Replacing its tables with the older set would have regressed it, so the rack landed on the 3D warfare game only.
- **Tests:** new `test_char` (17), `test_war_edit` (28) and `test_war_loadout` (20); `test_war_open` (14) now deploys the rack the mission opens on. `test_build_stamp` is 14/0 against the rebuilt page and desktop bundle, both carrying 1.96.
- **Not verified:** no browser in this session, so the Characters and Arcade tabs were not clicked and the new panels were not looked at on screen; the behaviour is proven by the node tests and the rebuilt bundles. No ROM was rebuilt (no ARM toolchain here): the FACE packing is data the existing engine section already reads.

## v1.95 - the start menu looks like a handheld game
- **The start menu is a cream window with a ▶ cursor, the way the monster games draw theirs.** `kit/nrplaymenu.js` used to frame the menu in the studio's dark gold panel with a blue-grey row list. The start menu and the pause (START) menu now draw one rounded cream box with a dark frame, a bevelled inner line and a white top highlight, dark ink rows, a soft band behind the chosen row and a black ▶ pointing at it (`pocket()` and `arrow()`), so the buttons read like a handheld start menu rather than a studio list.
- **It is a saved project choice, not a hard-coded look.** `P.menu.look` is `'pokemon'` (the default) or `'studio'`; an unknown value falls back to the cream window. Story → Start menu → **Window style** picks it, marks the project dirty (so Save project keeps it) and the preview redraws. The pause menu follows the same setting, because that is the START menu a player opens mid-game.
- **Tests:** `ds/tests/test_playmenu.js` grew from 9 to 10 checks: the default window, a project that keeps the studio window, an unknown look falling back, and both windows drawing the menu and the pause menu. `test_shell`, `test_story_view`, `test_kit`, `test_fixes` and `test_build_stamp` still pass, and the page/desktop bundles were rebuilt from the merged sources.
- **Not verified:** no browser in this session, so the tab was not clicked and the menu was not looked at on screen; the look is proven by the node tests and the rebuilt, syntax-checked bundle. This is canvas drawing only, not a packed cartridge section, so no ROM was rebuilt and no `.nds`/`.gba`/`.z64` changed.

## v1.94 - the bestiary is saved with the project
- **The Dex's seen/caught marks moved from the run into the project.** They used to live in `run.dex`, so a **New run** or a page reload emptied the bestiary. `P.mon.dex` is now the one notebook: `NRMon.dexDefaults()`/`NRMon.dexStore(P, run)` create and normalise it (including the old array-shaped `{seen:[…],caught:[…]}` shape), and `NRMonCare.newRun` hands the run that same object, so `NRMonBattle.begin`/`throwBall`, `NRMonCare.encounter`/`spark`/`combine`/evolution and `NRMonDex.mark`/`sync` all write into what the project saves. A live run that still holds marks of its own (started before this change) has them folded into the project the first time the dex is read, instead of losing them. `NRMonDex.verify` gained two checks: that the marks are saved in the project, and that every saved mark points at a species that still exists.
- **The screens read the one notebook.** `NRMonDex.status/progress/list` take `P` and use `NRMon.dexStore`; the Ranch bench's caught/seen counts and the Dex tab both call `NRMonDex.progress`, and the Dex tab marks the project dirty when ownership adds a new mark, so saving is prompted. `editor_mon.js` sets the dirty flag after a battle, a ball, a drill, an encounter, a spark, a combine and a tournament, because those can change the notebook.
- **Tests:** `ds/tests/test_mondex.js` grew from 15 to 17 checks (the run shares `P.mon.dex`, a sighting and a catch survive a JSON save round-trip and a New run, the dex reads with no run, old array-shaped project/run marks are folded in, and the studio screen names the saved notebook). `test_moncare`, `test_monbattle` and the rest still pass.
- **Not verified:** no browser here, so the tab was not clicked; the persistence is proven by the tests and by the rebuilt bundle carrying `dexStore`. No ROM was rebuilt and no cartridge changed: this is project data, not a packed section (the packer tests still report the same size).

## After v1.85 (not yet packaged): old project files upgrade on open, and the packaged page is current again
- **Project-format migration.** A file written before format version 2 carries no `genre`, `style`, `tileset.names`, `touch`, `songs` or `sfx` block, and `openFile()` never looked at `version`, so an old file opened as a game missing everything added since and saving wrote the old shape straight back (`docs/HANDOFF.md` §1b, `docs/JOY_AND_GAP_AUDIT.md` gap 5, now closed). `NRTemplates.migrate(P, lib)` fills only what is missing and returns what it filled; it runs on open (`setProject`) and on export, is idempotent, and leaves anything that is not a `notareal-project` alone. `tools/make_example.js` writes version 2 and `examples/lakewood_run.json` was regenerated in it. Test: `tests/test_project_migration.js` (23).
- **The packaged page and desktop program were rebuilt** from the current sources: `launcher/studio.html` and `launcher/desktop/launcher.cjs` now carry the same build stamp as `ds/dist/notareal_studio.html` and `test_build_stamp` is 11/0 (it was red, the shipped copies being from 16:46 against a 21:58 build). The 17,584,643-byte page had shipped without Joy's web research and the Research Lab card; it carries them now. `downloads/*.part*` was NOT rebuilt (no Electron here) and still holds the older page.
- Not verified: the Studio was not opened in a browser, so the upgrade message is proven by tests and by the bundle, not on screen; the desktop program was not launched.
- Blocked here, not by choice: the rest of the handoff's DS items (the `monrpg` `HAL_BOTTOM` BG3 switch and its `ARM7ELF` Makefile path, a real touch UI with pause/restart/stats instead of controls text, and Moonlight Holler's editors and camera fix) are engine C, and this machine has no BlocksDS/ARM toolchain or DS emulator to compile or boot them. The blank bottom screens themselves were fixed on `main` in `3c82e94` (`ds/shared/nr_panel.h`, ROMs rebuilt) before this landed.

## After v1.85 (not yet packaged): Joy says what is missing instead of just failing
- **Joy's capability/needs checklist.** `NRCapabilities.JOY` in `kit/nrcapabilities.js` lists every kind of assistant work (edit the open game, plan and write, look up a fix, web research, project files, engine rebuilds, ROM checks, the studio player, real emulators, ROM source libraries, ROM scans, export, deleting files) with the real tools it uses; the permission level is read from the tool registry, not typed twice. `joyNeeds({desktop, model, web})` returns ready / missing rows with a plain-words reason and fix, `joyNeedsText` is what Joy reads out, and the `joy_needs` tool plus a "🧭 What Joy needs" card in the Research Lab show the same list. Unchecked stays "not checked here", never a guess. A refused tool now says what it needs: `NRTools.GUIDE` tells Joy to call `joy_needs` with the failed tool's id and report the missing program, switch, AI or permission, and the dock logs that same line after a failed step. `export_rom` now declares the `release` permission its description implies. Test: `tests/test_joy_needs.js` (59). Joy's note: `joy-needs-checklist`.
- **Joy's research now reads pages in the app's own browser.** A plain HTTP fetch returned nothing on a site whose text JavaScript builds, so the desktop window hands `launcher/web.js` its own browser (`launcher/desktop/webbrowser.js`: hidden Electron window, HTML only, the same site only, private/loopback addresses refused, 15 s timeout, window destroyed after reading). The plain fetcher stays as the fallback, and `/api/web/status` reports whether a browser is in use; the checklist's web row says it reads pages there. Test: `tests/test_web.js` (49, including the browser choice, the fallback and the same-site rule). The Electron window itself was not run here (no Electron in this session) and the Windows zip was not rebuilt, so `main.js` + `webbrowser.js` are source-checked only.
- The packaged page and desktop program were rebuilt again (page 18,154,841 bytes, `launcher.cjs` 22,424,021 bytes, same stamp as `dist`, `test_build_stamp` 11/0). `downloads/*.part*` still holds the older page (no Electron here).
- Not verified: the card was not seen in a browser and the desktop program was not launched; Joy calling `joy_needs` through a local model was not run (no model here).

## After v1.85 (not yet packaged): the last DS engines are written and built
- Every engine that had no buildable entry point now has one. Written and compiled here with the local BlocksDS toolchain (0 warnings each), all with a valid DS header and the NRGDATA1 block the studio patches: `engine/kart/nr_kart.nds` (Wreck Road: armed lap race on `shared/kartcombat.h`), `engine/baseball/nr_baseball.nds` (Sandlot Sluggers), `engine/jobsim/nr_jobsim.nds` (Odd Jobs), `engine/railshooter/nr_rail.nds` (Corridor Patrol), `engine/side3d/nr_side3d.nds` (Block Avenue), `engine/life3d/nr_life3d.nds` (Tiny Town). `engine/godsim/nr_godsim.nds` was rebuilt so `cell.c` is really linked in (241 KB -> 300 KB).
- Each new engine reads its own optional data section (KRTC/BLLG/JOBS/RAIL/SDE3/L3DT) and plays complete defaults without it, so a bare ROM is a finished game.
- Not verified: this machine has no DS emulator, so none of these ROMs was booted; the evidence is compile, link and header validation. None has an Engine-kits starter or a studio exporter yet, so templates still cannot reach them.
- Still blocked here, not by choice: the N64 engines (no libdragon installed), the PSX engines (no PSn00bSDK/mipsel toolchain) and the GB/GBC engine sources (no GBDK). Their existing ROMs are untouched.

## After v1.85 (not yet packaged): Joy and opt-in web research
- The assistant is named **Joy**. New opt-in web research: `kit/nrweb.js`, `launcher/web.js`, `/api/web/*`, six tools (`web_status`, `web_search`, `web_read`, `research_save`, `research_list`, `research_delete`), new permission level `network`, a Research Lab card and a 🌐 dock switch; notes are kept in `P.research`. Off by default; only search words and page addresses leave the computer. Tests: `test_web.js` (39), `web_editor_e2e.py` (17). `test_fit.js` and `test_aidata.js` expectations corrected. **The Windows package and `launcher/studio.html` / `launcher.cjs` were not rebuilt and still say v1.85 without this.** Full audit and gap list: `docs/JOY_AND_GAP_AUDIT.md`.

## v1.85 - Cruise 64, TLC wrestling, the skate MIDI player, and a page that carries them
Done: new N64 Cruise 64 engine drawn through the RDP (libdragon rdpq), with `kit/nrcruise64.js` writing `CR64`/`CRST` into the `NRGDATA1` block; Wrestling 64 TLC and Exploding Barbed Wire, 5M+5F roster, men's/women's story, unlocks and create-a-wrestler; Tony Soprano DS skate storyboard intro, overhead map and touch buttons, and a real MIDI reader (`kit/nrmidi.js`, `MUSC`); ICW body physics; engine audit fixes (tiled default floor, monster RPG N64 boot crash and NO GAME DATA guard, side2d unpatched-ROM guard, boot-check script); ROM libraries v0.9/v0.14/v0.17. `nrcruise64.js` and `nrmidi.js` were missing from `build_editor.py`, so the page lacked them: both are listed now, the page is rebuilt at 15,711,344 bytes, `test_kit` is 49/0, and `launcher/studio.html`, `launcher/desktop/launcher.cjs` and the Windows package (164,137,359 bytes) were rebuilt from it, carrying the wrestling era-parity and Bmac war commits that landed on main meanwhile. Cruise 64 became a real studio game type: the Racing tab (🏎 Cruise 64) edits cars, stages and road pieces by hand and exports a patched `.z64`, and the AI gained `cruise_content`, `cruise_set` and `cruise_build` for the same data, plus the `n64-nrgdata1-capacity` fix and worklog entry 13. The AI tools failed `test_capabilities` and `test_console` as orphans until that tab existed; both are green now. There is still no Cruise template. The About tab now shows `NR_VERSION` from `ds/VERSION` (1.85) beside the build stamp, and `HOW_TO_USE_DESKTOP.txt` says v1.85. `ds/VERSION` and `downloads/README.md` now read 1.85.
Not verified: no N64 or DS emulator was booted and no browser was used this session; the console ROMs in the tree are the prebuilt ones, not rebuilt here. The new About line shows `NR_VERSION` from `ds/VERSION`, but the panel was not clicked.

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
  The campaign plays the project's cast: Bmac is the soldier you play (his cast colours on his arms and the HUD), Sgt. Ruiz and Doyle are squad mates that follow, shoot, take hits, go down and get back up, and Colonel Kane commands the enemy in mission 4.
- Cutscene builder (all engines): the 🎬 Cutscene builder tab builds a scene from a world of any engine, up to three cast characters, one line or a full dialogue, a music track, a sound cue, a shot and a transition, drawn live by `kit/nrcutscene.js`; "Put them in the game timeline" adds them in intro / before-world / ending order, and the Timeline plays them. Each level and map has its own song and cue on the same tab.
  Each mission is four named areas (modern military shooter style) with guards at the insertion point; Bmac starts unarmed and fights hand to hand (a 3D fighter style: jab, cross, uppercut, kick, sweep, throw, combos, block) until he walks over a weapon lying in the mission - the first crate sits 1.6 tiles from the start, so the opening fist fight is short. `A.militaryBot` plays the whole campaign headlessly (pathfinding, line of sight, weapon pickups, objective, exit) and wins all four missions in the tests; mission 4 is tuned to 15 enemies and 2 guards so it can. Movement and shields are shielded style: strafe (Shift), jump (Space), crouch (Ctrl), regenerating shield, and a rifle-butt melee on V.
- Bracelet shop (nrarcade 'craft'): Friendship Bracelets life sim - customers, orders, 6 patterns, thread stock and shop, weaving with a knot-timing bar, reputation, rent, day summary, goal cash.
- Berea: After the Fall (NRWorld.berea): wasteland-style survival RPG world (settlement, road, college ruins with boss, cave, bunker; trader, doctor, quests with flags). Template 'survival_rpg' (title names are no longer game types).
- RPG / open-world templates now route to the RPG ROM on all small consoles when the wizard console is a small console.
- Fit matrix: GBA/GBC/GB/NES 20 types, N64/PlayStation 23, DS 38, PC/Xbox 38.
Honest limits: small-console RPG ignores quest conditions (warned at export); skate trick system, military shooter and bracelet shop are PC / Xbox / desktop (the DS ports of skate and craft are not built);
fighting / wrestling and the arcade types (shmup, breakout, falling blocks...) are still DS + PC only; SNES has platformer only; N64 / PlayStation RPG world is flat top-down (3D view planned); PC / Xbox "3D" is pseudo-3D / raycast, not polygons.

## v1.13.0 (3D games, physics library, art tools, any-game scanner)
Built (PC / Xbox / desktop window only):
- kit/nr3d.js software 3D renderer (z-buffer, lighting, fog, shadows, collision, A* nav); kit/nranim.js humanoid rig with ~70 authored clips, idle manager
  (foot tap, check watch, look around...), work/combat clips, 9 character styles. Ease timing uses the measured motion classes; the poses are authored, not scanned.
- kit/nr3d_sandbox.js: classic 3D platformer style movement (jump chain, long/back/side flips, wall kick, ground pound, ledge grab, Lakitu camera), open world, boss, stars.
- kit/nr3d_war.js: shielded large-map shooter (regenerating shield, grenades, melee, motion tracker, cover/flank/ambush AI, zones, checkpoints).
- kit/nr3d_store.js: Convenience-store job sim with open-city controls and HUD: register + change counting, stocking, mopping, shoplifters, late robbery,
  customer moods from city-crime pedestrian stats, reputation, day/night. tests/bots3d.js plays full shifts.
- Genre job_sim added (40 templates). Platformer_3d / open_world_3d / military_shooter / shooter_tps give the 3D versions when the console is PC or Xbox.
- kit/nr3dpresets.js (presets per mode, city-crime tables, wasteland RPG stats/skills/perks names + the standard derived-stat formulas), kit/nrphys.js (57 city-driving vehicle handling
  rows, 6 movement packs, 13 surfaces, small car model), kit/nrtex.js (20 seamless textures, 16-tile ground sets, 11 parallax backgrounds, console palette reduction, PNG export),
  AI.art(text, llm) routes prompts to those tools with or without a local model.
- kit/nrscan.js: scanAny() reads split zips (.001), zip64, raw BIN/CUE, ISO, DAT2 archives, folders; streams a zipped disc without unpacking it and keeps only numeric
  tables (handling, weapons, ped stats, light cycles, object physics) -> physics_library.json in the data folder. Research Lab has the panels.
- presets/gta_tables.json, presets/gta3_reference, presets/fallout2_reference.json (names only).
Tests: tests/test_3d.js 42 checks; all other unit tests and the e2e suites that were run pass.
NOT built / honest limits:
- N64, PSX, DS (and all small-console) ports of sandbox3d / warfare3d / store3d: they need C ports in mini/src/game.c. The fit matrix lists them PC / Xbox only.
- Vehicles: Convenience Store 64 (N64 w3soft) has driveable Cruise-style cars (enter, drive, exit; emulator-tested 2026-12-01; crash/traffic collisions and the PSX build are not done). No other 3D game drives vehicles yet. No wasteland-style turn-based RPG engine yet (data is in presets).
- War campaign: the test bot clears zones but did not finish the whole campaign in the time limit; difficulty not tuned by a human yet.
- Store game: first visual pass, shelf goods are flat bars; no sound or music yet. wasteland RPG's art, maps and text were not copied. city-crime map layouts not used (only tables).
- The scanner classifies tables by file name and column shape: check the labels on a new game. Physics pulled from a game is only as good as that game's text config files;
  games that keep physics in code (most console games) need the Research Lab code scan instead.
- Not verified on real hardware (RG DS Plus). Xbox build is still the controller-ready PC package, not a store-ready GDK build.

## v1.14 - Friendship Bracelets life sim + grouped editor
Done: kit/nrlife_data.js, nrlife.js, nrlife_ui.js (crafting_sim on PC/Xbox now builds the real life sim; small consoles keep the old craft minigame), tests/test_life.js (14), grouped editor nav, AUDIT_CHECKLIST.md, presets/design_refs.json.
Not built yet (see AUDIT_CHECKLIST.md): wasteland-style open-world RPG engine, warfare open world + third-person, DS skating rebuild, DS port of the bracelet game, per-type full studios, device-profile test panel.

## v1.14b - Convenience Store 64 remake
Done: store3d now starts on a open-city street (traffic, pedestrians, lamps, day/night, shop fronts, barrel fire). Ol' Gus (hobo, 22 funny lines, $1 tips unlock radar intel / lucky cap / fewer thieves) and Mack (crewcut, sunglasses, trenchcoat) who sells bat, pepper spray, taser, shotgun and 9 gear upgrades. Wallet, shift pay, V swap weapon, X use; save() carries wallet/weapons to the next shift. New styles hobo/dealer, sunglasses/coat/beanie/beard/crewcut in nranim. Presets: Convenience Store 64 (city-crime street), Armed shift, Inside only. tests/test_store64.js (31).
Limits: shift length unchanged; one block of street, not a full city; no audio; weapon visuals are simple shapes.

## v1.15 - Open-world wasteland RPG (rpg3d)
Done: kit/nr3d_rpg.js (first/third person, attribute with 5 archetypes, 10 perks, level-ups, real-time shooting + aim-mode targeting with body parts and AP, a character menu, dialogue trees with stat checks, barter, 3 quests, companion dog, radiation zones, crates and loot, day/night, 160x160 map with town, raider camp, vault, ruins, crater), 6 presets, survival_rpg on PC/Xbox now builds it, tests/test_rpg.js (34).
Limits: no audio; one map; enemies have no line-of-sight checks (walls do not block shots); no save/load yet; no vehicles; not on DS/small consoles.
Still not built: warfare open world + third person + vehicles, DS skating rebuild, DS/N64/PSX ports of 3D games.

## v1.16 - warfare open world, DS 3D skating, ICW body physics
- Warfare (nr3d_war.js): map 128 -> 200 m with a fuel depot and a radio station; V / Select = first/third person; E = get in/out of the jeep (Up/Down drive, Left/Right steer, Z fire from it, run enemies over, crash damage). tests/test_war_open.js (14).
- DS skating rebuilt as a real 3D engine (engine/skate3d, ported from the studio's DS skateboarding build): third-person park, 3D skater with solved feet + motion layer, face from the CAW generator, 3 parks (Plaza, Bowl, Street), 3 goals per park, grinds/manuals/grabs/flips/spins/special, tuning + skater look from the SKCF block (NR.buildDSSkate). The earlier 2D side-view DS skate mode was removed. Tested in DeSmuME (screenshots of all 3 parks).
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
- Done: Somari Maker (DS level maker: 4 worlds, 4 bosses, 8 slots, 4-slot unlock; engine/maker2d, docs/SOMARI_MAKER.md; emulator-tested by tools/makerbot.py, not on hardware; hero art is original stand-ins until the user supplies Somari / Sonichu sheets).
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
  starter written into a ROM and there is no ROM to write into; Moonlight Holler's farm map, item names/values and art are editable, while its other area maps are still fixed.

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

## v1.29 - Cuddle & Color gets the rest of the handoff: tools, 60 colours, stickers, backdrops, frames, notebook
- Problem: the Cuddle & Color handoff asked for 8 tools, 60 colours, 80 stickers, 12 backgrounds, 10 frames and a
  notebook/gallery. The engine had 5 tools, 24 colours, 4 stamps and nothing else, so most of the toy was not there.
- Done (`kit/nrcolor.js`): ten tools. FILL, BRUSH, ERASE, STAMP and GLOW keep their old numbers (saved strokes and
  the old tests still read them); PENCIL (thin hard line), CRAYON (wide, grainy), MARKER (broad and see-through),
  PEN (one pixel) and EYE DROP (pick the colour under the pointer, then go back to the tool you had) are new. Each
  freehand tool stores its own width, opacity and cap on the stroke, so a crayon line stays a crayon line.
- Done: 60 colours. The first 24 are the original palette in its original order because the DS ROM ships exactly
  that table; the new export maps any page hint or page colour above 23 to the closest of those 24 (nearest RGB),
  so a DS page never carries an index its engine cannot read.
- Done: 80 stickers - 20 hand-drawn shapes (star, heart, flower, sparkle, rainbow, crown, cloud, sun, moon, leaf,
  cherry, gem, cat, fish, butterfly, snowflake, bow, balloon, cupcake, rocket) in 4 colours each. STAMP places the
  chosen one; pointing at a sticker and dragging moves it, `[` / `]` resize it, `D` removes it, `K` / `J` walk the
  catalogue. The old star/heart/flower/sparkle stamps still draw for older saves.
- Done: 12 backdrops (paper, sky, sunset, night, ocean, meadow, bubbles, starry, hearts, graph paper, polka dots,
  rainbow) and 10 frames (thin, double, dashed, dots, hearts, stars, scallop, corners, wood), picked per page in
  the Coloring tab and drawn under and around the picture by the player.
- Done: notebook. `G` saves the coloured picture into `s.gallery` (page, fills, strokes, stickers, date) and `L`
  loads the saved one back; the Coloring tab shows them as thumbnails, can remove or clear them, and exports the
  notebook as JSON. The project keeps them in `P.coloring.notebook`, and passing `notebook` to the engine carries
  them into a game.
- Done (tab): the 60-colour hint swatch row, backdrop and frame dropdowns, and the notebook panel; the in-game
  toolbar is redrawn as 10 tool buttons, a 30-swatch palette page (2 pages, `P` or the button flips) and style /
  size buttons in the top bar.
- Verified: tests/test_color.js 39 (page shapes, palette count / uniqueness / the original 24 order, tool list,
  sticker catalogue, backdrop + frame count, clamping, every one of the 12x10 backdrop/frame combinations draws,
  each freehand tool's width/opacity/texture, eye dropper, sticker place / drag / resize / remove, notebook save /
  load / carry-in, palette paging, eraser, three-page win, snapshot). test_dsrouter 14, test_capabilities 27,
  test_caps 41; the DS COLR export was decoded by hand and a hint of 55 came out as 9 (nearest of the 24).
- Not verified: no hands-on play of the new tools or stickers (the tests drive them, nobody has drawn with them);
  the 80 stickers were not looked at one by one; tests/color_editor_e2e.py and color_rom_e2e.py were not run here
  (no browser / DeSmuME in this environment); the DS ROM is still fill-only, so brush, stickers, backdrops, frames
  and the notebook do not exist there.

## v1.30 - the four-stage campaign campaign is reachable in the studio (and it exports)
- Problem: the campaign already existed in kit/nrgradius.js (four stages, carrier power-ups, the CMP4 packer, tests), but the
  file was in no bundle list in editor/build_editor.py. The shipped page therefore had no four-stage campaign mode and no
  gradiusCampaign(): the game could not be found or chosen anywhere, and a DS export of that mode threw "Unknown arcade
  game: the campaign mode".
- Done: the module is bundled in both places the editor concatenates kit code. The Arcade tab's shoot-em-up has a Campaign
  selector (Endless waves / four-stage campaign: 4 stages, carrier power-ups) that writes cfg.campaign, and NR.buildDSArcade maps
  the campaign mode to the shoot-em-up plus its stage table, so the exporter writes the CMP4 stage table whichever way the project names
  it. The Arcade tab intro no longer claims "nine game engines"; it lists the games the registry actually holds.
- Verified: tests/test_kit.js 45 (4 new: the registered mode and its four stages, the module in both bundle lists, CMP4 in the
  DS block both by mode and by campaign setting, the packed section's stage count), test_fixes, test_color, test_dsrouter,
  test_capabilities; the editor bundle and the Windows package were rebuilt.
- Not verified here: no hands-on play of the campaign (no emulator or GUI in this environment). The PC page plays it through
  the engine and the DS ROM through CMP4, but neither was run.

## v1.31 - every engine is in the page, and the platformer gets its platformer World / block-theme editor style controls
- Audited all 78 kit modules against editor/build_editor.py. Seven were referenced nowhere: four of them must stay out
  (nremu.js, nrscan.js, nrselflearn.js, nrworkspace.js read files and start processes, so they are desktop/CLI only), but
  three browser-safe engines were simply missing from the page: nrcell.js (the evolution-style cell stage and its part
  workshop), nrside2d.js (the 16-bit platformer movement / block-theme editor theme presets) and nrengines.js (the engine
  manifest library). All three are bundled now, and tests/test_kit.js fails if a browser-safe kit module is ever left out
  (or a listed one no longer exists).
- Fixed a name collision found by that audit: the Engines tab already owns the global NREngines for its engine packs, so
  the manifest library took that object away from it in the page and the developer tools read the wrong one. The library is
  now NREngineIndex in the page (node still gets the module), and nrdevtools.js uses it.
- Fixed the Nova bundle work from v1.30 properly: the kit entry had been added twice to one list and the exported arcade
  page (KITSRC) still lacked nrgradius, so a PC-exported campaign would have thrown. One entry in the kit list, one in the
  KITSRC arcade tuple, both checked by tests.
- The Level tab now has "Look & feel": the four block-theme editor themes (overworld, underground, castle, ghost house) and every
  platformer World movement preset, plus lives. It applies NRSide2D, which only touches project.meta/project.style - the packer
  writes those into META, so the DS and SNES roms get the new backdrop, lives and physics numbers with no engine rebuild.
- Verified: tests/test_kit.js 47 (three new bundle checks), test_side2d_style 29, test_cell 74, test_fixes 25,
  test_capabilities 27, test_enginekit 282, test_plan 294; node --check on the changed sources; the page built (11585 KB)
  with NRSide2D, NRCell and NREngineIndex in it; the Windows package and its split parts were rebuilt.
- Not verified here: the Look & feel box was not clicked through in a browser (no GUI); the presets themselves are covered
  by test_side2d_style, which packs the example project and reads the META section back.
- Next: the cell stage (Evolution-like) surfaced in the God sim tab, then level/gameplay work engine by engine.

## v1.32 - Stage I: Cell is playable in the Cosmos tab, with its part workshop
- The evolution-style cell engine (kit/nrcell.js) was complete and tested but had no screen. The Cosmos tab now has
  "Stage I - Cell": a live tide pool on the DS's 256x192 top screen, drawn in canvas (algae, prey with eyes, spiked
  predators, the creature with its colour, pattern and one visible mark per part), growth/health/energy bars, the diet and
  complexity readout, and the clear/lose overlays.
- Play: steer with the mouse or stylus (the cell follows the pointer while held), right-click or the Bite button to hunt and
  sting. Plants feed anything; prey needs a jaw; predators need armour, spikes or a weapon.
- The workshop edits the creature that is actually simulated: one part per slot (move, mouth, armour, sense, weapon, decor),
  eight colours, four patterns, a name, live complexity/stat readout, a share code (toCode/fromCode), a "Surprise me"
  button that rolls a valid creature inside the complexity budget, "Apply to the pool" (closeWorkshop -> new stats mid-run),
  and "Save to project" (P.cell, which kit/nrcell.js C.build writes as the CELL section).
- Verified: tests/test_cell.js 74 (the engine, workshop, codes and the CELL section layout), test_kit 47, test_side2d_style
  29, test_capabilities 27, test_godsim 9; node --check on the changed file; the page built (11599 KB) with the workshop and
  pool strings in it; the Windows package and its split parts were rebuilt.
- Not verified here: the pool was not played or looked at in a browser (no GUI in this environment), so the drawing and the
  pointer controls are unproven on screen; the DS ROM still runs the 12-stage tap game until the god sim engine is rebuilt
  (the CELL section and engine/godsim/source/cell.c exist, the toolchain does not).

## v1.33 - Research Lab presets reach the cell stage, Sigil and Bracelets
- Recipes could only touch hero physics and minigame settings, so a god sim, a rhythm project or a bracelet shop had nothing
  to receive. kit/nrrecipes.js now has three more targets: `cell` (P.cell), `sigil` (P.sigil) and `bracelet` (P.bracelet.cfg), and
  every existing recipe path (fits / apply / undo / recipe log / advanced JSON) works with them unchanged.
- New ingredients: four cell pools (gentle, classic, gauntlet, marathon - goal, evolve point, plants, prey, predators, energy
  drain), four bracelet seasons (cozy, classic, tight, summer - starting money and days), four Sigil grooves (boom-bap, drum and
  bass, lo-fi, house - bpm and swing) and one ingredient per tempo measured in the scanned Korg DS-10 demo songs, each labelled
  with the demo it came from. Six built-in recipes bundle them (r_cell_gentle, r_cell_gauntlet, r_cell_marathon, r_sigil_dnb,
  r_sigil_lofi, r_brace_cozy, r_brace_tight).
- The cell workshop in the Cosmos tab shows the cell presets as one-click buttons, so the pool can be retuned without hunting
  through the Recipes tab; the button says where the numbers came from.
- Added AGENTS.md with the owner's standing rule: keep expanding customisation for every game, keep working through the queue
  without waiting for a reply, and only stop for major decisions.
- Verified: tests/test_recipes.js 29 (six new: the three targets, a cell preset + undo, a scanned Sigil tempo with its origin,
  a bracelet preset, the new recipes listed), test_cell 74, test_kit 47, test_capabilities 27, test_plan 294; node --check; page
  built (11604 KB); Windows package and split parts rebuilt.
- Not verified here: the preset buttons and the Recipes tab were not clicked in a browser (no GUI), and no ROM was exported.
- Next: starter character/sprite/tileset packs per engine, presets in the Sigil and Bracelet tabs, then more level and enemy
  generation per engine.

## v1.34 - Sigil and Bracelets show their Research Lab presets in their own tabs
- The Sigil Studio now has a Presets row beside "Start from": the four grooves (boom-bap, drum and bass, lo-fi, house - BPM and
  swing) and one button per tempo measured in the scanned Korg DS-10 demo songs ("tempo 130 BPM (DEMO01)"). Each button's
  tooltip, the notification and the hint under the row say where the number came from.
- The Bracelets tab has the same row beside its money/days fields: cozy, classic, tight and summer seasons, applied to
  P.bracelet.cfg (starting money and days) with the life-sim / life-sim pacing noted.
- Both rows read NRRecipes.ingredients() filtered by target, so they can never drift from the Recipes tab: a new ingredient
  added there appears in the tab automatically.
- New permanent guard: tests/test_kit.js now parses every inline script of the built dist/notareal_studio.html and fails if any
  of them has a syntax error. (It caught a real one during this work: an apostrophe in a hint string broke editor_sigil.js, and
  build_editor.py happily bundled it.)
- Verified: test_recipes 31 (two new: each tab offers its presets with the origin), test_kit 48 (bundle parse guard), test_cell 74,
  test_capabilities 27; node --check on both tabs; page built (11605 KB) and all 3 inline scripts parse; Windows package and
  split parts rebuilt.
- Not verified here: neither preset row was clicked in a browser (no GUI in this environment).

## v1.35 - starter art packs: every sprite engine starts looking like a game
- New kit/nrpacks.js: ten packs across five engines (platformer: Mossy Ruins, Ember City; arcade: Neon Fleet, Candy Comet;
  fighting: Pit Champions, Dojo Dusk; puzzle: Gem Garden, Glyph Vault; cell: Tide Pool, Vent Field). A pack is a palette, a body
  shape (blob, robot, critter, knight, imp), a tile style (grass, brick, metal, candy, circuit, sand) and a backdrop - all drawn
  from code, so there are no binary assets to keep in step with the engines.
- Each pack draws a 16x24 hero with a four-frame walk sheet, three 12x12 enemies (walker, hopper, flyer), a tile sheet in the
  pack's style and a backdrop colour. NRPacks.apply writes them into project.sprites / project.tileset / project.meta, which are
  exactly the fields the Sprites and Level editors already edit, so a pack is fully editable the moment it is applied.
- It keeps the project's tile count (a 6-tile project gets 6 repainted tiles, so existing level maps stay valid) and merges
  into project.sprites instead of replacing it, so coins, goals, springs, hearts and checkpoints survive.
- A pack picker sits in the platformer Level tab, the Arcade tab, the Fighting tab and the Puzzle tab; each button's tooltip says
  what the pack looks like.
- Verified: tests/test_packs.js 23 (per-engine pack counts, real pixels, distinct art between packs, sheet sizes, apply
  semantics including the no-mutation and tile-count rules, and the four pickers present), test_kit 48, test_recipes 31,
  test_capabilities 27; node --check; page built (11619 KB) with all inline scripts parsing; Windows package and split parts
  rebuilt.
- Not covered by packs yet: the god sim, Sigil and Bracelets draw their own art in the engine (no sprite/tile fields to fill),
  and the 3D engines are texture-based - those need texture packs, which is the next piece.
- Not verified here: no pack was applied in a browser, and no ROM was exported with data-URL sprites (the packer loads every
  sprite reference through the same image loader as library files, but that path was not run here).

## v1.76 - built-in console bench for every console + assistant tool parity
Done: kit/nrconsole.js (ten consoles, boot check, input, frame step, save states, screenshots, scripted runs, auto-playtest, honest hand-off), editor/emu.js Console bench tab, kit/nrcreativetools.js (console_*, cutscene_*, character_*, audio_*, project_search/replace), nrcapabilities rows for scenes + emu, tests/test_console.js 11 checks; test_capabilities 27.
Timeline-only projects run headless through NRTimeline.run on every console. Honest limits: engine-level bench, not CPU emulation; hand-off refusal path only (no emulator installed here); auto-playtest bot is a simple right-and-jump runner and does not drive arcade engines; tab layout never seen (no browser).

## v1.77 - console bench covers fight / puzzle / world engines and reports the rest precisely
Done: nrconsole now plays NRFight, NRPuzzle (match3 + bracelet) and NRWorld with manual stepping through a forwarding canvas; bench.report() with {present, plays, why, fix}; boot() names the project's engine; tab intro built from the report; rewindable() exposed (no fake save states); tests/test_console.js 15 checks.
Honest limits: sigil / Cosmos Keeper / Berea / bracelet shop still have no bench player (reported, not promised); new players never watched (no browser); world player draws without sprite images headlessly.

## v1.78 - devkit is for editing: kids preset, music game panel and bracelet match removed
Done: kids_first preset removed (genres 42, builder/AI/templates/engine-kit), Sixth Seal game panel + Play-to-music-app route removed from the music tab (song editor kept), bracelet match removed from npuzzle/editor_puzzle/templates/preview/bench (bracelet shop editor kept, label clarified), bench match-3 state reports board/moves/goal; test_console 15, test_puzzle 6, test_builder 160.
Honest limits: no browser; python ROM/editor e2e suites not run; DS puzzle template still contains the bracelet mode in the prebuilt engine but the devkit no longer exposes it.

## v1.79 - music and bracelet games are 3D world DS games
Done: The Hollow content (8 areas, 6 rivals, sigils, rack) in kit/nrhollow.js + P.level3d world builder + Sigil-tab editor + DS/N64/PSX export; Friendship Town content (8 districts, 52 people, 28 types, 305 parts, 150 patterns, rent, events, commissions, rivals, chapters/endings) in kit/nrlifeedit.js + 3D town builder + Bracelet-tab editor + export; templates create both as 3D worlds; life3d cfg.life reads the edits; assistant tools hollow_*/town_*. test_world_games 29, plus test_kit 48, test_capabilities 27, test_console 15, test_builder 160, test_bracelet_edit 22, test_life 14, test_life_handoff 28, test_sigil 56 all pass.
Honest limits: prebuilt world3d engine only (no dialogue/shop triggers; studio and bench are venue buildings), ROMs not booted, panels not clicked in a browser, engine C unchanged.

## v1.80 - Hollow and Friendship Town are gated campaigns with win-path proof
Done: Hollow areas carry six tracks + Sixth Seal, respect/sigil gates, Warden final boss; campaign/simulate + level objectives/gates/boss/weapon/etypes/goal; town districts carry eight designs, 25/60 reputation gates, final contest rival; campaign/simulate; entity cap 60->64; editor shows campaign summary, objective/final editing and Test win path; test_world_games 48 checks (both full routes, gate boundaries, unreachable gates, W3DW goal/etypes/weapons). All other suites pass.
Honest limits: prebuilt engine has no lock/key triggers (gates enforced by campaign and editor, ROM win = all objectives), boss is fightable but not required by the engine, ROMs not booted, panels not clicked.

## v1.81 - no silent level wipe when building the campaign
Done: Build/export buttons ask before replacing P.level3d (cancel keeps it, notification says so); panel note states when building replaces the level; button relabels to Rebuild (replaces level) when objects exist. Editor-only; bundle rebuilt; not browser-tested.

## v1.82 - 3D review: dead content removed, town/bench/ROM wiring fixed
Done: removed Hollow rack/presets/challenge scoring (unread by games/ROM), removed duplicate area.rival, shared finalArea/finalDistrict/bestRival, boss names follow edited rivals, E.resolve + lazy fix (one repair per sim), bench seed reads town life with sync button, bracelet Build exports the 3D town when platformer_3d, shared build/export row, editable sigil gate; test_world_games 56 and all suites pass.
Honest limits: panels/dialogs not clicked, ROMs not booted; gates are campaign data, engine win = objective count, boss optional to win.

## v1.83 - Play / Test shows the Hollow and town
Done: testPlay routes projects with P.level3d to playWorld3D (browser NR3DSandbox), named stars/NPCs, project ground and no placeholder island/king, 320x240 dialog with movement keys; test_world_games 61 checks (goal/stars/names/king/40-cap/step).
Honest limits: shows the walk-and-collect world only, not the music maker/bench, gates are open, boss/etypes/weapons are not represented, town preview shows 40 of 52 people, sandbox lets you punch where the DS cannot; dialog not clicked in a browser here.

## v1.84 - Hollow/town personalization parity
Done: world look presets/colours/title/health, building skin/poster/roof per area/district, rival and resident look/sex/role/body/outfit, town second style/age/about/music, shared hero body/outfit/pictures; sky/ground packed in W3DW; test_world_games 70.
Not visually clicked in a browser; console ROMs flat-colour building/character looks and use shared people; hero pictures are browser/PC only.

## 2026-12-01 (session 3): item 1 and 3 work

- **SNES kart circuit designer (data + engine change, ROM rebuilt):** the Mode 7 charset is now the full 256 tiles and the ROM has a self-describing layout table (`NRGLYT1` at 0x8040). `kit/nrkarttrack.js` builds a circuit from 6-20 corner points (picture, collision map, 64 rival waypoints, start angle, colours) and refuses crossing/hairpin/too-long loops. `S.patchKart(rom, {circuit})` writes it. Editor: drag/add/remove points, width, colours, boost pads, random; Joy tool `snes_circuit`. Checked: node tests, editor click-through, default and random circuits boot in snes9x and render. Not checked: a full lap on a custom circuit, hardware.
- **SNES basketball (engine change, ROM rebuilt):** palette pointers live in the ROM (0x8030) so the patcher no longer hard-codes addresses; extended block at 0x8040 carries points, shot clock, overtime, three-point distance, dunk range, per-player speed / shooting / defence, team and player names and call-outs. Editor "Game rules" panel. The title-screen control hints were removed. Checked: node tests, editor click-through, emulator boot showing the team names. Not checked: play balance with extreme ratings. Player looks (sprites) and the PC game's hidden characters stay compiled art.
- **DS skate:** the park designer and four-level campaign (own park, goals, clock per level) already exist and are data-only; no engine change was needed. Fixed count is four levels (the format holds five).
- **ROM libraries wired in (item 3):** `launcher/romlib.js` reads the library zips in place (nested zips too), `kit/nrromlib.js` gives Joy `romlib_status/search/list/read`, and the Research Lab tab has a search panel. v0.14 + v0.17 index to 2228 files; searches run in under 100 ms. Zips go in `Notareal_Data/library` or `library/rom_libraries` beside the program; the Windows package does not bundle them yet (not rebuilt).
- **Still open:** DS world3d store/dialogue/music (needs a DS C engine change), item 2 (engines without a player/ROM), and the per-engine graphics tools / click-and-edit shell described in `docs/EDITING_MODEL_STUDY.md`.
- **Paint studio (graphics tools, first version):** `kit/nrpaint.js` + `editor/editor_paint.js` + Joy tools `paint_*`. One painter with a rules profile per console (GB, GBC, NES, SNES, SNES Mode 7, GBA, DS 2D, DS 3D textures, N64, PSX, Genesis, PC): pencil, eraser, line, rectangle, ellipse, bucket (area / every pixel of a colour), colour picker, brush sizes, mirror drawing, flip/rotate/wrapping shift, palette editing with shades and swap/replace, undo/redo, 3x3 seamless-tile preview, PNG import cut to the console palette, PNG export and the console's own tile bytes + RGB555 palette. Checks size, colour count, power of two, N64 texture memory and the Mode 7 tile budget in plain words. "Use as sky / land / building / prop" puts a picture into the asset library that the 3D engines write into the ROM and the 2D engines use as backdrop. Checked: 29 node tests and a browser click-through (drawing with the mouse, bucket, undo, rule warnings, use-as-prop). Not done yet: feeding painted pictures into each 2D engine's own character/tile slots (only the asset library routes exist), an animation/frame strip, per-engine click-on-the-preview editing (see docs/EDITING_MODEL_STUDY.md).

## Graphics pass 1 and Frontier player (2026-12-01)
- Frontier plays in the studio (kit/nr3d_frontier_play.js, tests/test_frontier_play.js, tests/frontier_play_e2e.py). Previews the data and rules; not console timing or graphics.
- ROM tile browser in the Paint studio (kit/nrtilebrowse.js; tests/test_tilebrowse.js, tests/tilebrowse_e2e.py); Joy tools tiles_formats and tiles_scan.
- DS skate: prerendered plywood ramp texture, 16-slice true-curve transitions, textured kickers/funboxes (checked in DeSmuME screenshots).
- N64 skate: curved transitions from slices and curved end walls (host render only; N64 speed not measured).
- Cruise 64: smoothed body loft, eight-sided tyres with rims and arches, painter-ordered wheels (host renders; N64 speed not measured).
- SNES kart: richer voxel kart sprite (wing, stripe, side pods, driver arms); snes9x screenshot checked.
- Still to do: graphics pass for the remaining engines, click-and-edit preview shell, DS world3d store/dialogue, Windows package rebuild. About 25 older *_e2e.py scripts fail identically on a clean HEAD build (stale paths/selectors/missing /tmp ROMs) - not regressions, not repaired.

## Built-in emulator and engine_build (2026-12-01)
Done: EmulatorJS 4.2.3 + 7 WebAssembly cores in `launcher/emu/`, served at `/emu/` by the launcher; `editor/editor_emu.js` (player window, Lab panel, Play-here button); Joy tools `emu_play/press/hold/wait/screenshot/control/test` (`kit/nrplayertools.js`); dev tool `engine_build` (BlocksDS / libdragon / PVSnesLib).
Verified: boots and draws SNES, DS, GBA, GB/GBC, NES exports, PlayStation and CPU-rendered N64 (Wrestling 64). Rebuilt skate3d (DS) and nr_kart (SNES) are byte-identical to the committed ROMs.
Not verified / limits: Cruise 64 (libdragon rdpq) stays blank because the bundled N64 core has no LLE RSP; no speed measurements; emu_test is not wired into gameplay_test (gameplay_test now points to it when no emulator is installed); Windows package not rebuilt.

## ROM status audit (2026-12-01)
Every shipped ROM and every DS template export was booted and read. Result and work order: `docs/ROM_STATUS.md`. Bare engines (data length 0) show NO GAME DATA/blank; Sigil ships as the old workstation, not the 3D Hollow; many templates are starters or boot the wrong engine; Evolution stages II-V have data/editor but no ROM. New: `tests/template_rom_build.py`, `tests/template_rom_boot.py`; knowledge entries bare-engine-no-game-data, rom-audit-method, template-routing-starters, repo-collab-pitfalls, evolution-game-status, n64-cpu-framebuffer-flush, n64-title-start-freeze, cruise64-cpu-mode. NOT done: any of the work-order items.

## v1.86 - monster RPG care layer (Monster Rancher + Robopon systems, Pokémon maths)

Done: new `kit/nrmon_care.js` with the raising half of the collection RPG, from the three series' own rules.
Monster Rancher: a week per action, eight drills (four light, four heavy that cost a second stat), the seven
training styles, fatigue/stress with a Lifespan Index (`fatigue + stress x 2`, safe line 70, extra weeks lost
past it), loyalty-driven slacking, condition words, combining two monsters into a recipe child that inherits
level and trained stats, and a four-rank tournament ladder with entry fees and prizes. Robopon: one part per
monster carrying flat stats and software slots, software installed into those slots as extra moves, ten
batteries, sixteen spark recipes and a dud species for incompatible pairs. Pokémon: battles, catching,
experience and evolution reuse the cartridge engine's own arithmetic (same damage formula, type wheel, catch
odds and per-level cost). All of it is `P.mon.care` project data with defaults in `kit/nrmon_data.js`; the
Monsters tab gained Care & training (rules, drills, parts, sparking, combining, tournaments, a preflight) and
Ranch bench (a live run: train, rest, feed, equip, install, fight route encounters with balls, spark, combine,
heal, enter tournaments, ledger). `docs/MONSTER_RPG_REFERENCE.md` records the mechanics, the numbers and the
sources. `tests/test_moncare.js` is 17 checks; `test_monrpg` still passes; care data is deliberately not packed,
so cartridge builds are the same size (a test asserts it).

Honest limits: the care layer is studio-only - the console engines have no training, parts, sparking, combining
or tournament screens, so none of it can be exported to a ROM yet; that needs C work and an ARM/BlocksDS/
libnds toolchain this machine does not have. Only the first species type is used in damage (as in mon.c), status
is poison only, and `lifeStart` is 150 weeks rather than the real games' 250+. The new tabs and the bench have
not been clicked in a browser here (no browser session); the bundle was rebuilt and its syntax checked.

## v1.91 - a partner, after two gyms, with nobody announcing it

Done: the romance layer. New `kit/nrmon_romance.js`, a Romance tab, and a gender and three lines for every
NPC.

**It opens on its own.** The battle screen records every gym win; the second one quietly flips the switch and
puts one understated line in the log. No leader mentions it, which is exactly the request.

**Every opposite-gender NPC gets a meter.** Talking (+6), a gift (+15 for 200 gold) and won battles (+8) fill
it, and it stops at 100. At the top the player can ask them to be their girlfriend or boyfriend; only one
partner at a time. The player's gender is a control in the Monsters header, each NPC's gender is a control in
the Romance tab, and turning off "only the opposite gender" opens every NPC to every player.

**A partner adds depth and help.** All 32 NPCs have a line about their own life, a tip tied to their gym or
trade, and a line of encouragement. The tip shows on the Ranch bench, the encouragement goes into the battle
log after a win, and the Romance tab shows all three under "You and ...".

`tests/test_monromance.js` (8) covers the unlock, both gender directions, the meter cap, gift cost, asking
once, the partner lines, the fresh run and the studio controls. `test_moncare` (17), `test_monbattle` (21),
`test_montm` (9), `test_monlore` (9), `test_monrpg` (8), `test_fixes` (25) and `test_kit` (49) still pass.

Honest limits: studio layer again. The relationship lives in the live bench run (`run.love`), not in the
project file, and `P.mon.romance`, the genders and the lines are not packed into `NRGDATA1`, so no cartridge
carries a romance and no ROM was rebuilt. The new tab and its buttons were not clicked in a browser here (no
browser session); the behaviour is proven by the node tests and a rebuilt, syntax-checked bundle.

## v1.90 - a dense type chart, TMs, parts that change a monster, and the world after the war

Done: the four things that make Hollow Chorus feel like a Pokemon game and not a lookalike.

**The type chart is a real matrix.** `P.mon.battle.chart` is now 13 x 13 - twelve types plus the typeless
slot - and every cell is 0, 1/2, 1 or 2. It was generated and checked for Pokemon-style density: every
attacking type is strong against at least two defenders and resisted by at least two, every defending type
has a weakness, and five matchups are total immunities (Stone into Gale, Spark into Stone, Gleam and Beast
into Gloom, Toxic into Stone). Dual-typed defenders multiply both columns. The Battle rules tab draws the
whole matrix as selects, so a fan can rebuild it entirely.

**TMs, obtained the way Pokemon hands them out.** New `kit/nrmon_tm.js` and a data table `P.mon.tms` of 14
machines: each gym leader and the Champion gives the TM of their own type when beaten, four lie on roads and
are picked up by walking them, and two are sold in town shops. A machine teaches its move; when all four
slots are full it forgets the weakest one. `reusable` decides whether it is consumed. The Battle rules tab
edits the table (name, move, source, leader/road/town, price, reusable) and the Ranch bench has the bag,
"walk the roads for TMs", "buy what the shops have" and a teach button per machine. Beating a leader in the
battle screen awards the TM on the spot.

**Parts change how a monster looks and lend it an ability.** `P.mon.care.parts` gained seven columns: an
ability id and six look overrides (eyes, horns, wings, aura, pattern, palette) plus an accessory mark
(plate, ring, visor, crown). `NRMonArt.look(P, mon)` merges the part into the species art, every portrait
draws through it (party strip, PC boxes, battle screen), the accessory is drawn by the art module, and
`B.abilityOf` returns the part's ability while it is worn and the species' one when it comes off. All of it
is edited per part in the Care tab and fitted on the Ranch bench.

**Gym leader backstories and a post-war world.** All 32 trainers now have a written background (`bio`),
editable in the Trainers tab and shown beside each town in the Towns tab. The setting is data as well:
`P.mon.lore` has six history blocks (the golden era, the decade-long resource wars, who is left, Link Co.,
Team Warhead, the Hush), the twelve story beats were rewritten around them, and the blurb and villain were
updated. The war took every man of fighting age, twice, so every male character in the game is a grandfather
or a boy - Flint at ninety-one, Gaffer Gus at eighty-two, Nils at twelve - while the gyms, the shops, the
council and the roads are run by women; Team Warhead's Link Co. factory and its robots took the work the
war left. `tests/test_monlore.js` enforces that demographic rule on the shipped cast.

Tests: new `test_montm` (9) and `test_monlore` (9). `test_monbattle` (21, two of its checks now read the new
chart), `test_moncare` (17), `test_monart` (15), `test_monpc` (14), `test_monweather` (11), `test_monworld`
(10), `test_monrpg` (8), `test_fixes` (25) and `test_kit` still pass.

Honest limits: this is a studio layer again. `P.mon.tms` and `P.mon.lore` are not packed into `NRGDATA1`, the
parts' look and ability columns are not read by the console engines, and the C in `mon.c` still reads its
one-beat/one-fade wheel rather than the new matrix. Carrying any of it into a ROM needs C work and an
ARM/BlocksDS toolchain this machine does not have, so no ROM was rebuilt. The new controls (TM table, part
look selects, trainer stories, history editor, the bench's TM row) were not clicked in a browser here - there
is no browser session in this environment - so they are proven by the node tests and a syntax-checked bundle,
not by hand. Only the first species type is used in the cartridge's damage.

## v1.89 - the PC box screen, weather, and a world measured against Pokemon's own

Done: three new studio layers on the collection RPG. **PC boxes** (`kit/nrmon_pc.js`, Monsters tab -> PC
boxes): 14 boxes of 30 by default with named boxes, a grid of drawn thumbnails, deposit, withdraw, swap,
release, four sort orders, a search, editable box rules and a preflight; a catch goes to the first free box
when the party is full, and an old `run.box` is moved in. **Weather** (`kit/nrmon_weather.js`, Battle rules
tab plus a picker on every road): nine data-driven kinds with boosted and weakened types, per-turn chip with
safe types, accuracy, catch and encounter multipliers, a spell length, and the battle screen showing the
current weather and its turns; it is applied to damage, accuracy, catching and end-of-turn chip. **World**
(`kit/nrmon_world.js`, new World tab): the project is measured the way a Pokemon region is - areas, tiles,
screens - compared with the published size of each generation's region (Crystal about 75,000 tiles over 54
routes and 23 towns; FireRed about 111,000; DS 32 x 32 tile maps with four loaded at once), sized per console
with one button, grown with another up to the engine's 24 roads and 8 hidden areas, previewed on a map at the
console's scale, and checked for unreachable areas. Tests: `test_monpc` (14), `test_monweather` (11),
`test_monworld` (10); `test_monbattle` (21, its ball test now reads the PC), `test_moncare` (17), `test_monrpg`
(8), `test_monart` (15) and `test_ai_games` (125) still pass.

Honest limits: all three are studio layers. `P.mon.pc` and `P.mon.weather` are not packed into `NRGDATA1`, and
the map sizes are project data the engine's C does not read yet - `mon.c` builds a 26 x 20 tile buffer, 24 x 18
towns and 26 x 18 roads - so a bigger world or a bigger map shows in the studio and the project file, not in a
ROM. Making the cartridges hold them needs C work and an ARM/BlocksDS toolchain this machine does not have,
and no ROM was rebuilt. The new tabs, the box grid and the battle weather buttons were not clicked in a
browser here (no browser session): the bundle is rebuilt and syntax checked, and the behaviour is proven by
the node tests.

## v1.88 - every monster gets its own look, and each console draws it as well as it can

Done: new `kit/nrmon_art.js`, the look pass over the whole collection. Every one of the 151 species now
carries ten art features (`sp.art`: eyes, horns, wings, tail, limbs, pattern, mouth, aura, size, build),
derived per species by `NRMon.artDefaults` from its body plan, rarity and catch rate - the early dex is
round-eyed and soft, the late dex grows fangs, single glowing eyes and auras - and editable afterwards in
Monsters tab -> species, with Cuter, Scarier and Surprise me buttons. The renderer draws the same creature at
six console levels (`gbc` 40 px/4 colours, `gba` 56, `nds` 64, `n64` 80, `psx` 88, `pc` 128 and 16), each
adding what that machine could carry: patterns and limbs at GBA, belly light at DS, sparkles and two-tone
horns at N64, texture stipple and a drop shadow at PSX, gloss and rim light at PC. All 151 are distinct at
every tier and each tier draws strictly more parts than the one below it while the body keeps its geometry.
The Monsters tab shows the PC drawing, a strip of the same monster at all six levels, the ten feature
controls and an Art sheet export of all 151 at GBA colour; the battle screen draws foe and party portraits at
DS level. For the ROMs, the project now assigns each species its own body-plan/palette pair for
`sf_creature()` - 132 distinct pairs, the most 10 plans x 16 palettes can hold here, up from 65 - by moving
the clashing monsters to the nearest free palette. `tests/test_monart.js` is 15 checks; `test_monbattle`
(21), `test_moncare` (17), `test_monrpg` (8) and `test_ai_games` (125) still pass.

Honest limits: the art is studio-only. `P.mon.art` adds nothing to `NRGDATA1`, so cartridge builds keep their
size (a test asserts it), and the ROMs' own drawing is unchanged beyond the new palette assignments -
improving it means extending `sf_creature()` in `engine/monrpg/source/softfb.h` and rebuilding, which needs
an ARM/BlocksDS/libnds and PSn00bSDK toolchain this machine does not have. No ROM was rebuilt. The preview,
the console strip, the feature controls and the art sheet were not clicked in a browser here (none in this
session): the bundle was rebuilt and its syntax checked, and the drawing itself is proven by the parts tests.

## v1.87 - Pokemon battle core (party, four moves, real type matrix, status, natures, abilities)

Done: new `kit/nrmon_battle.js`, the Pokemon half of the collection RPG, played in Monsters tab -> Ranch bench
-> Battle and edited in the new Monsters tab -> Battle rules. It adds a party of six with switching, fainting and
blackout; four move slots with PP, per-species learnsets that hand out moves at levels, and Struggle when empty;
a 13x13 type matrix read against BOTH of a defender's types (three immunities shipped) with a 1.5x same-type
bonus; physical/special/status categories (so Sp.Atk and Sp.Def matter); poison, burn, paralysis, sleep and freeze
with every number editable; stat stages -6..+6 including accuracy and evasion; turn order from priority then
speed; 12 natures, 8 ability kinds and 5 held items; trainer battles that send out the whole team and pay prize
money; experience, level moves and evolution by level, item or friendship; balls that fill the party and then the
box, with the dex recording seen and caught. The Battle rules tab edits the 19 damage/status numbers, the matrix,
every move (name, type, category, power, accuracy, PP, effect, amount, priority), natures, abilities and held
items, with a preflight; the Monsters tab gained ability, special stats, evolution method, evolution item,
friendship threshold, four move slots and a learnset editor per species. `tests/test_monbattle.js` is 21 checks
(21 pass), `test_monrpg` 8/8 and `test_moncare` 17/17 still pass, and a test asserts the battle data does not grow
the packed cartridge block.

Honest limits: the battle core is studio-only - `P.mon.battle` is not packed, so no ROM gained a screen; porting it
means extending `mon.c` and rebuilding with an ARM/BlocksDS/libnds toolchain this machine does not have. Still
missing against a modern Pokemon game: TMs and move tutors, day/night and weather, double battles, trading and
link play, EV/IV training, the overworld's field moves and NPC scripting, and a PC box screen inside the studio
(the box exists in the run data but is not browsable). The new tab and the battle screen have not been clicked in a
browser here (no browser session); the bundle was rebuilt and every edited file syntax-checked.

## v1.92 - a cryptid bestiary in the genre's clothes

Done: the roster. All 151 species are now built on creatures people already report seeing, with a dex entry
written for each one.

**Every monster has a cryptid.** Each species row ends with the creature it comes from - Mothman, the Hodag,
the Jackalope, the Jersey Devil, the Chupacabra, the Mongolian Death Worm, the Fresno Nightcrawler,
Sasquatch, Ogopogo, the Thunderbird, Black Shuck, the Skunk Ape, the Tatzelwurm - 88 different creatures
across the 151 species, drawn from North American, British, Japanese, Himalayan, African and Australian
folklore. Names were rewritten to fit the genre's conventions (short, readable, one syllable of the cryptid in
it): Spriggle/Thornlet/Verdantir became Budhare/Jackalop/Thornlope, Cindlet/Emberpup/Pyrohound became the fire
salamander line Emberit/Salamox/Pyrander, Dripling/Riptide/Maelstrom became the lake-serpent line
Nesslet/Ogopogo/Leviath, and 151 new field notes replace the twelve old ones.

**Nothing else moved.** Stats, types, body plans, palettes, catch rates and every evolution link are exactly as
they were, so the dex balance and the starting teams are unchanged. The sparks and combines still point at the
same species, and the story's opening beat now hands over a Budhare.

**It is all editable.** `cryptid` is a new column on the species row (`P.mon.monsters[i].cryptid`), shown in
the Monsters tab as "Inspired by", listed as its own column in the species table, and backfilled for projects
made before this version. The dex lore textarea beside it edits the entry. Both are ordinary text fields, so a
user can point the whole roster at their own bestiary.

`tests/test_mondex.js` (9) checks the 151 entries and inspirations, that no name repeats or overflows the
console's ten-byte field, that the famous cryptids are present, that no stat, type or evolution changed, that
the DS/N64 block and the 16 KB Game Boy Color block both still fit, that studio edits and old-project upgrades
stick, that sparks and combines resolve, and that the story names the shipped starter. `test_moncare` (17),
`test_monbattle` (21), `test_montm` (9), `test_monlore` (9), `test_monromance` (8), `test_monrpg` (8),
`test_fixes` (25), `test_kit` (49), `test_ai_games` (125) and `test_build_stamp` (14) still pass.

Honest limits: content and studio data only, no engine change. The cryptid label is not packed into `NRGDATA1`
(the `MONS` record has no room without breaking the prebuilt ROMs' layout); the dex entries are, as before,
packed for the builds that have text room, while the Game Boy Color build drops them. No ROM was rebuilt (no
ARM/BlocksDS toolchain here), and the new field was not clicked in a browser, only exercised through the node
tests and the rebuilt, syntax-checked bundle.

## v1.93 - the bestiary is playable

Done: the in-game dex. The cryptid bestiary used to exist only inside the Monsters editor tab; a player can now
open it while playing.

**A Dex tab in the game.** Monsters -> Dex shows every species as a card: its number and name, its types, the
cryptid it is drawn from ("Inspired by the Jackalope"), its dex entry, its evolution, a drawing of the monster,
and a mark saying Caught, Seen or Not met yet. A progress line counts caught / seen / not met and draws a caught
percentage bar, and four filters (Every species, Caught, Seen or caught, Never seen) plus a search over names,
cryptids, entry text and types narrow the list. The empty-room search is not a dead end: it says so plainly.

**The marks come from playing.** `run.dex` is the same object the battle already writes into. A wild battle
marks the foe seen (`NRMonBattle.begin`), a ball marks it caught, and the Ranch bench's own encounters do the
same. `NRMonDex.sync` treats anything you own - the starter, a catch, a spark, a combine, a withdrawal from the
PC - as seen and caught, so the dex never claims you have not met your own party. The Dex tab is one button away
from the Ranch bench, and every foe in the battle screen has an "Its dex entry" button that opens the dex on
that monster.

**It is the project's own bestiary.** `kit/nrmon_dex.js` reads `P.mon.monsters` (name, cryptid, lore, types,
evolution), so renaming a species or rewriting its entry on the Monsters tab changes the Dex tab immediately. A
missing inspiration or a blank entry is flagged by `NRMonDex.verify` and shown as such on the card. The marks
are run state, like the party and the PC: a new run starts with only the monster you are handed, while the
roster, the cryptids and the entries stay saved in the project.

`tests/test_mondex.js` grew from 9 to 15 checks: the 151 cards carry a cryptid and an entry, the starter is
caught by ownership, a wild battle marks seen and a ball marks caught, an array-shaped old `run.dex` still
reads, a missing species or mark is refused, search covers names/cryptids/entries/types, the three filters
partition the roster exactly once, the preflight flags a bare entry, and the studio bundle still carries the
screen and its battle link. `test_moncare` (17), `test_monbattle` (21), `test_montm` (9), `test_monlore` (9),
`test_monromance` (8), `test_monrpg` (8), `test_fixes` (25), `test_kit` (49), `test_ai_games` (125) and
`test_build_stamp` (14) still pass.

Honest limits: the dex screen is studio-only, like the rest of the playable ranch game. No cartridge screen
changed and no ROM was rebuilt (no ARM/BlocksDS toolchain here). The screen was exercised through the node
tests and the rebuilt, syntax-checked bundle; it was not clicked in a browser in this session.

