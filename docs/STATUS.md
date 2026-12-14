# Legend Of Stevie — status table

Owner's specification: `docs/handoff/MASTER_IMPLEMENTATION_HANDOFF.md`. Working notes: `docs/LEGEND_OF_STEVIE.md`.
Engine: `ds/engine/stevie3d/`. ROM: `nr_stevie3d.nds`, 125,828 bytes, md5 `06597e7235837bd9a38e97b8eb00cbd2`.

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
| Camera by stylus drag | implemented (untested) | Pen bits now reach the ROM; no run with a pen position |
| Sword: light and heavy swing | emulator-tested | `docs/LEGEND_OF_STEVIE.md` §7 |
| Sword wear and break | emulator-tested | `shots/stevie3d_sword_broken.png` |
| Sword replaced at the chest | implemented (untested) | Written; no frame has shown it |
| Sword replaced after Ash goes down | emulator-tested | `docs/LEGEND_OF_STEVIE.md` §7 (`SWORD 30/30` after a death) |
| Shield (Y) against a blow from the front or a shoulder | emulator-tested | `shots/stevie3d_shield.png`, `docs/LEGEND_OF_STEVIE.md` §2 (220° arc) |
| Fight balance: a player who holds Y survives the three enemies | emulator-tested | `shots/stevie3d_tuning_before.png` (2/100 at 80 s), `shots/stevie3d_tuning_after.png` (65/100 at 120 s) |
| Level page: move the spawn, 9 patrol posts, the chest and 4 props on the map | emulator-tested | `shots/stevie3d_level_page.png`; post moved to `X 9  Z 4`; chest moved and opened (`shots/stevie3d_level_page_chest_open.png`) |
| Level page by stylus (LEVEL tab, tap a marker, drag it) | implemented (untested) | Taps in `dsrun.py --taps` did not reach the page |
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
| Save file | implemented (untested) | `sv_save`/`sv_load` over card EEPROM; no chip answered in the emulator |
| Boot inside 2 s, no boot film | emulator-tested | `shots/stevie3d_three_enemies_boot.png` (frame 120 is the plateau) |
| Frame rate on real hardware | not started | Emulator timing is not a DS measurement |
