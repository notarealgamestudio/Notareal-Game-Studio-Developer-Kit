# Legend Of Stevie — status table

Owner's specification: `docs/handoff/MASTER_IMPLEMENTATION_HANDOFF.md`. Working notes: `docs/LEGEND_OF_STEVIE.md`.
Engine: `ds/engine/stevie3d/`. ROM: `nr_stevie3d.nds`, 490,372 bytes, md5 `b33aa162c481211da610294241319cef`.
Save research for all three games: `docs/SAVES.md`.
Breath of the Wild research and mapping: `docs/LEGEND_OF_STEVIE_BOTW.md`; current Stevie build status and gaps: `docs/LEGEND_OF_STEVIE_BOTW2.md`. Story bible: `docs/LEGEND_OF_STEVIE_STORY.md`.

Allowed states only: `not started`, `in progress`, `implemented (untested)`, `emulator-tested (evidence)`,
`RG DS Plus-tested (evidence)`, `hardware-tested (evidence)`. No other wording.

| Feature | State | Evidence |
| --- | --- | --- |
| 3D terrain, grass texture, distance haze | emulator-tested | `shots/stevie3d_three_enemies_boot.png` (frame 120) |
| Distant mountain backdrop | emulator-tested | `docs/LEGEND_OF_STEVIE.md` §2 |
| Sector streaming with draw radius on SELECT | emulator-tested | `docs/LEGEND_OF_STEVIE.md` §2 (25 / 49 sectors) |
| Ash: walk, jump, climb, collision | emulator-tested | `docs/LEGEND_OF_STEVIE.md` §7 |
| Ash: run (X) and paraglider (Y) | in progress | Code runs through the mailbox key word; no run has shown the speed or the glide yet |
| Third-person camera, L / R | emulator-tested | `docs/LEGEND_OF_STEVIE.md` §7 |
| Camera by stylus drag | implemented (untested) | Pen position now reaches libnds's `touchPosition` (WP-7.147); taps verified, drag not run |
| Sword: light and heavy swing | emulator-tested | `docs/LEGEND_OF_STEVIE.md` §7 |
| Sword wear and break | emulator-tested | `shots/stevie3d_sword_broken.png` |
| Sword replaced at the chest | implemented (untested) | Written; no frame has shown it |
| Sword replaced after Ash goes down | emulator-tested | `docs/LEGEND_OF_STEVIE.md` §7 (`SWORD 30/30` after a death) |
| Shield (Y) against a blow from the front or a shoulder | emulator-tested | `shots/stevie3d_shield.png`, `docs/LEGEND_OF_STEVIE.md` §2 (220° arc) |
| Fight balance: a player who holds Y survives the three enemies | emulator-tested | `shots/stevie3d_tuning_before.png` (2/100 at 80 s), `shots/stevie3d_tuning_after.png` (65/100 at 120 s) |
| Level page: move the spawn, 9 patrol posts, the chest, 4 props and the 3 landmarks | emulator-tested | `shots/stevie3d_level_page.png`; post moved to `X 9  Z 4`; chest moved and opened (`shots/stevie3d_level_page_chest_open.png`) |
| Level page by stylus (LEVEL tab, tap a marker, drag it) | implemented (untested) | Pen now reaches the page after the WP-7.147 field-order fix; tab taps verified in `intro_check.py`, marker drag not run |
| Shrine: clears on the pad, +25 maximum stamina, once | emulator-tested | `shots/stevie3d_botw_shrine.png` (marker reads `STAMINA TAKEN`), panel `STAMINA 125` |
| Tower: 40 stamina for the map reveal | emulator-tested | `shots/stevie3d_botw_tower.png` (`MAP REVEALED`), panel `MAP KNOWN - TOWER ACTIVE` |
| Campfire: cooked meal heals 25 and refills stamina, every 20 s | emulator-tested | `shots/stevie3d_botw_panel.png` (`COOKED MEAL`) |
| Cold above 30 m: 4 health every 3 s unless at the fire | emulator-tested | `shots/stevie3d_botw_cold.png` (`Y 39`, `ASH HP 96/100`, `THE COLD BITES`) |
| Landmarks movable on the level page (fire, shrine, tower) | emulator-tested | Markers 15, 16 and 17 picked and moved with the pad |
| Shrine and tower flags kept after power-off | implemented (untested) | `land[3][3]` in the record; the chip still does not answer |
| Stevie as a second playable character (red hair, same skin as Ash) | emulator-tested | `shots/stevie3d_stevie.png`; HERO row on the game page |
| Ash has dark brown hair, Stevie red, one skin tone for both | emulator-tested | `shots/stevie3d_stevie.png`, `shots/stevie3d_next.png` |
| Ash's four missions with a next-objective line on the panel | emulator-tested | `shots/stevie3d_next.png` (`NEXT: OPEN THE CHEST`); `shots/stevie3d_goal_arrow.png` |
| Opening cutscene (6 illustrated pages: plateau, Hollow King, Ash and Stevie, find Old Man Steve, quest, controls) | emulator-tested | `shots/stevie3d_intro_plateau.png`, `stevie3d_intro_steve.png`, `stevie3d_intro_controls.png`; `intro_check.py` all pass |
| Midpoint cutscene and gold-framed ending cards | emulator-tested | `shots/stevie3d_cut_midpoint.png`, `shots/story_midpoint.png`, `shots/story_ending.png`; `intro_check.py`, `story_check.py` |
| First-goal guidance: NEXT line, beacon and arrow point at Old Man Steve `(2, 16)`, then the chest `(4, 11)` | emulator-tested | `shots/stevie3d_goal_arrow.png`; `intro_check.py` (`dbgGoalX/Z`) |
| Bottom touch screen taps (new game/slot, tabs, CLOSE, pause menu, cutscene pages) | emulator-tested | `shots/stevie3d_touch_tune.png`, `stevie3d_touch_map.png`, `stevie3d_touch_pause.png`; `intro_check.py` |
| Stevie's four missions (lantern, coat, letter, tell Steve) | emulator-tested | `shots/stevie3d_find.png` (`FIND STEVE'S LANTERN` reads `DONE`, `PLAYING: STEVIE`) |
| Missions page (fourth page under SELECT) | emulator-tested | `shots/stevie3d_missions.png` |
| Steve's ghost, partly transparent, after Ash's four | emulator-tested | `shots/stevie3d_steve_hint.png` |
| The live unlock: the fourth mission clears and Steve comes back in the same run | emulator-tested | `shots/stevie3d_unlock.png` (`STEVE IS BACK. STEVIE CAN WALK HERE NOW`, STAMINA 125) |
| Steve's hints never name him father; the mother is never mentioned | in the text | `source/main.c` STEVE_HINT; rules in `docs/LEGEND_OF_STEVIE_STORY.md` |
| Steve's affirmations after Stevie's four | emulator-tested | `shots/stevie3d_steve_love.png` (`I AM PROUD OF WHO YOU BECAME`) |
| Story in the save (`story[26]`, STV4) | implemented (untested) | The chip still does not answer |
| Layout kept after power-off | implemented (untested) | `sv_save()` writes the record on a page close; the emulator reports no save chip |
| Dodge roll | not started | — |
| Enemy: husk (patrol, chase, attack, stun, death, respawn) | emulator-tested | `docs/LEGEND_OF_STEVIE.md` §7 |
| Enemy: armoured brute (guard, guard break, respawn) | emulator-tested | `shots/stevie3d_brute.png`, `_open.png`, `_down.png` |
| Enemy: archer (stand-off, arrow) | emulator-tested | `shots/stevie3d_archer.png` |
| Chest: +25 maximum health | emulator-tested | `docs/LEGEND_OF_STEVIE.md` §7 |
| Items and inventory | not started | — |
| Fight numbers in an editable data file | emulator-tested | Live `FK` and variables; the page shown in `shots/stevie3d_tune_page.png` |
| Fight-number page: 49 rows, pick, change, default | emulator-tested | `shots/stevie3d_tune_page.png` (`ROW 14 OF 49`), `shots/stevie3d_tune_live.png` (`HUSK 90/90`) |
| Fight numbers kept after power-off | implemented (untested) | Same save record; the chip probe returns `-1` in DeSmuME, so no frame has shown a reload |
| Ash mesh and rig from a file | not started | `docs/STEVIE_ASSET_SPEC.md` |
| Sectors streamed from NitroFS | not started | Heights are generated at boot |
| Weather, wildlife, cooking, shrines, towers, NPCs, quests, Stevie, horses | not started | — |
| Music: 2 tracks (GRIME 145 BPM, BOSS 168 BPM), 32 steps, 7 channels | emulator-tested | Sequencer steps read on the page: `STEP 16` at frame 150, `STEP 29` at frame 225 (`shots/stevie3d_tune_music.png`) |
| Music rows on the game-numbers page (on/off, track, tempo, 4 volumes) | emulator-tested | `shots/stevie3d_tune_music.png` |
| Music in the save record | implemented (untested) | Saved with the layout; the chip does not answer in DeSmuME |
| Music heard (pitch, mix, drums) | implemented (untested) | The harness runs muted and captures no audio |
| BOSS track switches itself near an enemy | implemented (untested) | Written at 9 m; no run read the footer after a switch |
| Sound effects | not started | The music is the only sound |
| Save file | implemented (untested) | `sv_save`/`sv_load` over card EEPROM; no chip answered in the emulator (see `docs/SAVES.md`) |
| Save probe waits for the chip and verifies the read-back | emulator-tested (refusal path) | Tune page reads `NO SAVE CHIP (TYPE -1) - THIS RUN ONLY`; the wait and the compare are in `sv_probe`/`sv_save` |
| Boot inside 2 s | emulator-tested | `shots/stevie3d_three_enemies_boot.png` (frame 120 is the plateau) |
| NOTAREAL logo at start | not started | Owner rule 2026-12-23: every game opens on the NOTAREAL logo (WP-7.165); this ROM goes straight to the title |
| Frame rate on real hardware | not started | Emulator timing is not a DS measurement |
