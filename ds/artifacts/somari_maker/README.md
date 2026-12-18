# SOMARI MAKER - Notareal Game Studios (DS)
Current 18 December build (WP-7.152): 547,204 B, md5 `cb136b3718be278624d568d6a5091420`. New: the newly added Super
Mario Maker for 3DS Course Maker tools. **SOUND tab** (page 3): seven Soundfrog-style sound effects (BOING!, POP!,
DING!, ZAP!, HONK!, YAY!, BUMP!) placed as bubbles on empty cells; touching one in play plays its PSG sound and shows
its name on the top screen. **BOX** (toolbar, gold when copy mode is on): drag a rectangle to select parts, then drag
inside it to move them, or tap BOX again to copy them; loops and tunnels stay put. **RESET** (red rocket button):
first tap asks `RESET AGAIN: ERASE ALL`, second tap clears the whole course and UNDO brings it back. Seen in headless
DeSmuME on the shipped ROM (31/31 probe checks): SOUND tab and FX placement/removal, solid cells refuse FX, walking
through BOING! and DING! triggered both sounds (160, 162) with the top strip message, BOX selected (10,8)-(11,9),
moved to (14,7)-(15,8), copy mode copied it to (10,7)-(11,8) keeping the originals, RESET armed then cleared tiles and
FX, and UNDO restored them. Shots: `screens/somari_sound_tab.png`, `somari_fx_trigger.png`, `somari_box_selected.png`,
`somari_box_moved.png`, `somari_box_copied.png`, `somari_reset.png`, `somari_reset_undo.png`. Not verified: the RG DS
Plus, DraStic, sound by ear, real-pad play, cartridge saves.

The build also has WP-7.121: **pause menu** - START during test play (or the bottom PAUSE button) opens PAUSED on the
top screen and RESUME / RETURN TO MENU buttons on the bottom screen; UP/DOWN + A or the stylus picks one,
RESUME/START continues, and RETURN TO MENU goes back to the main menu. Seen in DeSmuME on the shipped ROM: START
paused, the bottom PAUSE button paused, RESUME cleared it, DOWN selected RETURN TO MENU and A returned to the menu
(mode 1). Not verified: the RG DS Plus, DraStic, sound by ear, real-pad play, cartridge saves.

The build also has the WP-7.119 features: Drop Dash (tap DOWN mid-air to curl and fast-drop; landing rolls forward
through enemies and coins), Shield Bubble (new SPIN item that absorbs one hit then breaks), score and combo (coins 100,
enemies 200, bosses 1000, chain multiplier up to x8, goal clear bonus, bottom HUD score/multiplier), three new WIN
presets (ALL COINS, NO DEATHS, FAST: 45s; 11 presets total) and a per-level MUSIC selector in Course settings (AUTO,
six songs, OFF; saved in the course and carried in course codes). Seen in DeSmuME: drop dash rolled on landing,
shield blocked a walker and broke, two coins scored 300 at x2, goal clear 5350, all three new conditions won, MUSIC set
song2 and OFF, settings row cycled. Screenshots: `screens/somari_drop_dash.png`, `somari_drop_land.png`,
`somari_shield_bubble.png`, `somari_shield_broke.png`, `somari_intro_all_coins.png`, `somari_settings_music.png`,
`somari_settings_win_music.png`.

Put `somari_maker.nds` in `roms/NDS` on the RG DS Plus and open it in DraStic. Touch screen = editor, top screen = preview / test play.
See docs/SOMARI_MAKER.md in the dev kit for everything in it, how to add your own Somari / Sonichu art (`node tools/build_somari_maker.js --heroA ... --heroB ...`), and what was not verified.
`source/` is the complete engine (C, BlocksDS) plus the emulator bot `makerbot.py` that tested it.
