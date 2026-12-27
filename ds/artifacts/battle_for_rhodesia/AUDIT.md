# Request audit, 2026-12-27

Every request about Battle for Rhodesia: C Squadron in this chat, checked against the code, the art pack, the built ROM and the tests.

## Requests from the start

| # | What was asked | Status | Where |
|---|---|---|---|
| 1 | Call of Duty-style 3D DS game on the Notareal engine, based on real events: Rhodesian C Squadron SAS in the Bush War, with deep-penetration reconnaissance, sabotage and cross-border raids into Zambia and Mozambique | Built | `ds/engine/world3d/source/main.c` (`M_RHOD`, mode 6), `ds/kit/nrrhodesia.js` (15 missions, no fictional factions) |
| 2 | Real flag of Rhodesia, unit seals and symbols used as historically accurate as possible | Built | `ds/tools/build_rhodesia_symbols.py` (1968-79 flag, C Squadron badge, unit strip, title flag/badge/strip/ribbon placed inside the visible 4:3 frame) |
| 3 | Complete DS development specification (the handoff document) | Partly built; see the next table | |
| 4 | Cutscene and radio script system: opening radio lines per mission, squad dialogue, scripted events with trigger, camera and action, scripted extraction, editable in the studio | Built | script beats in `nrrhodesia.js`, script runner in `main.c` (frozen camera, banner, radio, triggers, airstrike, extraction), C Squadron studio tab |
| 5 | Pre-rendered art comparable to the inspiration ROMs (C.O.R.E., CoD MW3: Defiance DS), historically accurate, impressive for the DS era | Built | `ds/kit/nrrhodesia_art.js`: 16 screens of 256x192, 4 enemy sprites, 4 weapon viewmodels, 7 textures, all inside the 1 MB window; loading cards for every mission |
| 6 | Build the ROM and show screenshots | Built | `ds/artifacts/battle_for_rhodesia/battle_for_rhodesia.nds` (1,350,256 B, md5 a389e8f2a302807e6294993138517397), 14 screenshots in `screens/` |
| 7 | Rhodesian troops must be white soldiers (SAS was white) | Built | Title and all 15 mission cards. 15 cards were edited with the image service; the OP SNOOP card (m13) was repainted locally on 2026-12-27 because the service was busy (`screens/14_card_op_snoop.png`) |
| 8 | Title screen more than plain text at the bottom | Built | Bottom panel: flag banner, C shield, 3x5 operation plates with padlocks, selected plate gold, mini-map dossier, DEPLOY/LOCKED button, difficulty label, best line |
| 9 | More features from the inspiration ROMs: CoD-style cinematic cutscenes for an immersive story, C.O.R.E.-style intense realistic gameplay, the most replayable DS military ops game | Built in WP-7.182 (see table 2); a few items from the dive list are still open | |

## Items from the specification (game side)

| Item | Status | Notes |
|---|---|---|
| First-person 3D on the DS engine, consistent frame rate first | Built | world3d engine, mode 6 |
| C Squadron operator 1976-1979, no rotating playable cast | Built | 15 missions in order |
| Varied objectives: recon, raids, bridge, mortar, convoy, river crossing, airstrike marking, exfiltration | Built | objective kinds in `nrrhodesia.js`, validated by `test_rhodesia` |
| Enemy AI: patrol, sight, alert, squad, cover, grenades | Built | enemy loop in `main.c`; grenades added WP-7.182 |
| Touch and button controls, configurable remap | Built | pause menu CONTROLS screen; title D-pad, A and touch |
| HUD, touch fire/aim/knife/reload, touch airstrike, bottom tactical map | Built | |
| Briefings (loading card with picture and brief) and debrief with rating | Built | debrief medal BRONZE/SILVER/GOLD since WP-7.182 |
| Saved progress, unlocks, best score and medal per mission, difficulty | Built | `<rom>.prof` (RPF1, 53 B) |
| Reusable event/cutscene system: trigger, camera, dialogue, gameplay action, completion | Built, except character animation | beats carry camera, banner/radio text, sfx and actions; there is no per-character animation track |
| Mission-ending extraction sequence | Built | exfil camera and debrief |
| Cinematic mission opener (scripted camera, letterbox, radio) | Built | ST_INTRO, WP-7.182 |
| Drivable vehicles (Alouette III, Land Rover, boats) and vehicle sections | NOT built | |
| Crouch, climb and swim | NOT built | |
| Unlockable historical archive | NOT built | history notes are shown in the briefing dossier and debrief only |
| Audio manager, music | NOT built | blips and simple sound only |
| Baked lighting pass | NOT built | |

## Still open from the dive list (REFERENCE_DIVE.md section 7)

- Quick-time touch moments inside scripted sequences.
- Comic-panel story briefing screen.
- Extra cutscene pictures per mission (one art screen per mission today; the insert uses the live 3D map).
- Drivable vehicles and an unlockable historical archive.

## Checked and not checked

- Tests: test_rhodesia 43, test_build_stamp 14, test_kit 50, test_world3d 71, test_scope 1832, test_tasks 36, test_knowledge 41 all pass.
- Emulator (headless DeSmuME, shipping ROM): title panel with white soldiers and all 15 plates, loading card, cinematic insert start and end, play, pause menu, controls screen, GRENADE! warning with blast damage (HP 100 to 76, test ROM), debrief medal (test ROM).
- Not checked: touch taps in the headless harness had no effect (the harness stylus input does not reach the game; the title touch code reads the same registers as the in-game touch buttons); profile save/load on a real flashcard; difficulty change on screen; handheld, sound.
