# ROM status ledger (2026-12-01, measured by booting each ROM and reading the screen)

> Updated 2026-12-07: sections A and B are checked against the code again — the packers (`kit/nrdsgames.js`), the
> template routing (`kit/nrtemplates.js`) and the fit matrix (`kit/nrfit.js`). The seven dedicated DS games now export
> from the DS game settings tab, so no DS template refuses for lack of an exporter. `tests/test_docs.js` recomputes the
> counts in section B and fails when this file disagrees with the templates.

> Updated 2026-12-08 (Freebuff, owner bug report): the two SNES ROMs were **rebuilt here** with PVSnesLib 4.8.0 —
> `snes/basket/nr_basket.sfc` (hoops on both baselines, players redrawn, md5 `9198cba0013729d51b47972123d4d2a1`) and
> `snes/kart/nr_kart.sfc` (ordered-checkpoint laps, named items, Get Away Drivers style handling, md5
> `3ff2a723afa487e7ee2b69c94dd32620`). The DS basketball `.nds` and both N64 wrestling/Bmac `.z64` files are **not**
> rebuilt: this machine has no BlocksDS/ARM or mips64-elf toolchain, so those engines carry source fixes and host-test
> proof only, and their committed binaries still behave as before.

This is the honest list of what is a finished game and what is a placeholder. It exists because "built" was reported
for ROMs that were bare engines or generic shells. Method: `tests/template_rom_build.py` (exports through the real editor)
and `tests/template_rom_boot.py` (boots in the built-in player), screens read with tesseract and by eye.
Re-run both before changing any status here.

## A. Shipped ROMs in the studio bundle (28)
| State | ROMs |
|---|---|
| Playable game | ds_skate3d (Tony Soprano Pro Skater), n64_skate3d, ds_wrestling, n64_wrestling64, psx_wrestling64, n64_cruise64 (CPU mode), n64_richmond64 (Richmond 64: getaway driving + guns in a 1 km town, editor tab 🚗), snes_basket, ds_basketball (2-on-2 street hoops), snes_kart, gb_moonlight, mon_gba, ds_puzzle (match-3 grid) |
| Built here, header-valid, **not booted** (no DS emulator on this machine) | ds_kart (Wreck Road), ds_baseball (Sandlot Sluggers), ds_jobsim (Odd Jobs), ds_rail (Corridor Patrol), ds_side3d (Block Avenue), ds_life3d (Tiny Town), ds_godsim rebuilt with the Cell stage |
| Generic demo, not a designed game | ds_world3d / n64_world3d / psx_world3d (3D sandbox: stars, score, lives), ds_arcade (shell), ds_fight (two health bars and a platform) |
| **Bare engine: NO GAME DATA, text or blank** | ds_bracelet, ds_godsim, ds_side2d (instructions text), snes_side2d, mon_nds (blank), mon_n64, mini_gb (cyan), mini_gba (white), mini_nes (grey), mini_n64 / mini_psx (black), mini_race_*, mini_rpg_* |
| **Not the requested game** | ds_sigil is the old Memphis Sigil drum/bass workstation, not the 3D world |

Why: every engine kept in `ds/engine/*` and in the bundle has an empty NRGDATA1 block (length 0). It becomes a game only when
a project is exported over it. A bare engine must never be handed over as the game.

## B. DS template exports (43 studio game types; 43 export a Nintendo DS ROM, 0 refuse)
* **Wrong game or generic shell (placeholder):** bmx, snowboarding, trick_sports all export the Tony Soprano skater unchanged;
  action_adventure, adventure_explore, farm_sim, jrpg, monster_rpg, open_world_2d, rpg_linear all export one generic
  top-down field with a house (monster_rpg does NOT reach the monster RPG engine); beat_em_up, breakout, city_builder, coloring_book, kart_racing, maze_chase, memory_puzzle, puzzle_falling, racing, shmup, shooter_fps export the
  DS arcade shell (title + instruction text); fighting is two bars. vehicle_combat and basketball no longer belong here:
  on DS they open Wreck Road and Street Hoops in the DS game settings tab.
* **Generic 3D sandbox with a different title:** crafting_sim, military_shooter, shooter_tps, open_world_3d, platformer_3d,
  survival_rpg, music_maker (The Hollow: 8 venues and enemies exist, but no sigils, rivals or music gameplay).
* **Real engine with content:** platformer, runner, collectathon2d, puzzle_platformer, kids_first (platformer engine),
  god_sim (Cosmos), wrestling, minigames (match-3).
* **Dedicated DS game (own ROM packed by the DS game settings tab):** vehicle_combat -> Wreck Road (`KRTC`),
  baseball -> Sandlot Sluggers (`BLLG`), basketball -> Street Hoops (`BKST`), job_sim -> Odd Jobs (`JOBS`),
  rail_shooter -> Corridor Patrol (`RAIL`), sidescroller_3d -> Block Avenue (`SDE3`). `kit/nrtemplates.js` sends each of
  them to `P.dsgame` when the console is DS, so no template falls back to the arcade shell or drops the export. Tiny Town
  (`L3DT`) has a settings form too, but no studio game type opens it yet. What these engines still lack is editable level,
  course, court and corridor data inside the engine itself.

## C. Evolution game (Cosmos Cell then Creature / Tribe / Civilization / Space)
Cosmos Keeper **Stage I (CELL) is a finished 6-level campaign ROM** (`artifacts/cosmos_keeper_stage1/`, 2026-12-02; see `docs/COSMOS_KEEPER_STAGE1.md`): story cards, hazards, Leviathan boss, ending, saves (SD only). Emulator-tested to the ending; not tested on hardware. Stages II-V now have their DS engine source written (2026-12-07): `engine/godsim/source/spore.c` (roads, conversations, trust/allies, stage advance, 256-byte save; 64 host checks) with `sporegame.h` for the two screens, and a `SPOR` section packed from all four stages by `kit/nrspore.js` (42 checks compile the C reader and compare every field). A cleared Stage I cell now becomes the Stage II creature: `engine/godsim/source/evolve.c` maps the cell's name, palette colour and parts to a `SporeLook` (brute / bird / quadruped), the same mapping runs in `NRSpore.fromCell` for the editor preview, the stage header carries the look (player name at 36, colour and body at 52..55) and the save keeps it at 232..251; `test_evolution_handoff.js` (67 checks) and `test_evolve_c.c` (24) prove it, including a humanoid Stage I handing on as a biped. Stage I itself now plays all three life modes in the engine source, not just the editor: the CELL section's mode byte selects CELL, NUDIBRANCH (every body eaten keeps an ability) or HUMANOID (sperm -> womb -> creature), with 80 host checks in `test_cell_c.c` and 31 kit checks in `test_cell_modes.js`. The shipped `nr_godsim.nds` predates this code and was not rebuilt here (no BlocksDS toolchain), so no DS build of Stages II-V exists yet: source and data only.

## D. Work order (each item ends with: patched ROM, data length > 0, booted, screen read, knowledge entry)
1. Route templates to the right engine (monster_rpg -> monrpg, bmx/snowboarding/trick_sports -> skate engine variants, rpg/farm -> a real world engine) and stop the generic shell standing in for a named genre.
2. The Hollow as the Sigil game: sigils as collectables, rivals as gated bosses, one track per area, venues you can enter.
3. Friendship Town (bracelet) as the 3D life sim from its handoff doc.
4. Evolution stages II-V engine on the 3D world base plus touch conversation screen. **Engine source, data section, the Stage I -> Stage II cell hand-off and host tests are written (2026-12-07); the ROM rebuild, boot and screen read are outstanding.**
5. DS fighting, basketball, baseball, job sim, rail shooter, sidescroller 3D engines. **All of these are now built**: basketball (`engine/basketball`), kart combat (`engine/kart`), baseball (`engine/baseball`), job sim (`engine/jobsim`), rail shooter (`engine/railshooter`), side-scroller 3D (`engine/side3d`) and the 3D town (`engine/life3d`), each from its own `source/main.c`, each with a valid header. What is still missing is an Engine-kits starter per engine, editable level/course/court data inside each engine, and a hardware run: the DS game settings tab already packs each engine's section and the matching template opens it on DS.
6. ~~Mini engines (GB/GBA/NES/N64/PSX)~~ - dropped by the owner on 2026-12-01: they only matter if they work on their own, and as bare bases they do not. Do not spend time on them; they stay as export targets only.
