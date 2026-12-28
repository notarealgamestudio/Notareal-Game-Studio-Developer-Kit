# Battle for Rhodesia: C Squadron (Nintendo DS)

Copy `battle_for_rhodesia.nds` to `roms/NDS` on an R4 / RG DS Plus and open it in DraStic or melonDS. Open it in Notareal Game Studio (Templates → Battle for Rhodesia: C Squadron) to edit every mission, map, entity, weapon, enemy, script beat and loading-art choice in the 🎖 C Squadron tab and export your own ROM.

Fifteen missions: reconnaissance at Chimoio (OP NEUTRON), bridge demolition at Tete (OP SHOVEL), the Chimoio camp raid (OP DINGO), Mkushi in Zambia (OP GATLING), the road to Lusaka (OP DICE), then OP AZTEC, BUMPER, CAULDRON, ELAND, GRIFFIN, HEAVY, QUARTZ, SNOOP, URIC and WINTER across ten fictionalised camps. The title screen shows all 15 on a 3 x 5 operations grid with a mini-map dossier for the selected mission; missions unlock in order.

Rhodesia was an unrecognised white-minority state; this game is a fictionalised historical treatment and does not endorse it. Zimbabwe became independent in 1980. Casualty claims are disputed.

## Pre-rendered art pack

`ds/kit/nrrhodesia_art.js` holds an original pre-rendered art pack in DS `PT` texture format, built by `ds/tools/build_rhodesia_art.py` from the source pictures in `source_art/`:

- **16 full-screen 256x192 8bpp pictures (256 colours):** the title screen and one loading/briefing card per mission (`m1.jpg` .. `m15.jpg`). Each missions card matches its place and task: the Chimoio overlook at dusk, the Tete railway bridge, the Chimoio parachute raid, the Mkushi mortar pit, the Lusaka road bridge at night, the Zambezi pontoon, the Inyanga depot, the Manica village, the Tete convoy, the Ruya bridgehead, the Chimoio belt stores, the Mutare mine track, the Gorongosa campfire, the Lupane trail and the last bridge outside Lusaka in 1980. The top screen shows the card while the mission loads; the bottom screen shows the mission map and brief.
- **4 enemy billboard sprites (64x128, 4bpp, 15 colours + transparent):** ZANLA/ZIPRA-style militia (olive shirt and bush hat with AK-47), gunner (dark olive uniform and cap with a drum-fed light machine gun), marksman (khaki shirt and bush hat with a scoped rifle) and commander (brown khaki jacket and officer cap).
- **4 first-person weapon viewmodels (128x128, 4bpp):** the Rhodesian R1 (FN FAL-pattern) 7.62 mm rifle, FN MAG general-purpose machine gun, captured AK-47 and AM-180 with pan drum. The engine draws the viewmodel that matches the selected weapon (`rSprT[4 + wsel]`).
- **7 tileable 128x128 8bpp textures (256 colours):** granite wall, thatch roof, wood planks, earth ground, dry grass ground, river water and painted olive metal plate with rivets.

The pictures are stylised pre-rendered 3D-style illustrations made for this game, not photographs or reenactments. Rhodesian troops in the title and mission pictures are shown as white soldiers (C Squadron SAS was a white unit); the enemy billboard sprites are separate art. Kit follows the period where it can: olive "jungle green" fatigues and floppy bush hats for SAS patrols, brush-stroke camouflage and parachute canopies for the RLI/SAS raid card, R1/FN FAL-family rifles, FN MAG, Bedford RL and Land Rover trucks, a Dakota and an Alouette-style gunship. Some generated details are approximate (weapons held by figures, aircraft type on the Ruya card, small shoulder patches) and should not be read as a uniform or equipment reference. All artwork is original; no graphics from C.O.R.E. or Call of Duty were copied.

**In 3D play** the soldiers use five period palettes and two face wraps in `ds/engine/world3d/source/main.c`: C Squadron SAS sentries are white soldiers with fair faces, olive-green jungle fatigues, khaki/olive floppy bush hats, webbing and boots; ZANLA (Mozambique) fighters are dark-skinned with olive-green cotton and bush hats, or brown-khaki cotton and soft caps; ZIPRA (Zambia) fighters are dark-skinned with light khaki and bush hats, or brown-khaki and soft caps. The 3D models are a shared low-poly mesh: only palette, headgear and face wrap differ, there are no shoulder patches on the 3D figures, and every fighter carries the same box rifle. This is a stylised game, not a uniform reference. The historical framing note above stands.

**Scenery props** are triangle meshes built once at boot in `ds/engine/world3d/source/main.c`: acacia trees, round thatch huts, A-frame tents, watchtowers, trucks, bushes and rock mounds, textured with the 128x128 tiles. Missions place them through the kit helpers (`hut`, `tent`, `tree`, `bush`, `rock`, `watchtower`, `truck`) in `ds/kit/nrrhodesia.js`; the engine packs the placement into an `RPRP` section and keeps a separate collision box for each prop.

**Top screen:** the 3D view is overlaid with crisp cards drawn from the 5x7 font at double size: a FIELD NOTE card for the mission-1 tutorial with a two-step pip row (it clears when the player walks, aims or fires, or after 30 s), then a smoked-glass OBJECTIVE card with the full objective line and one progress pip per objective. The mission-intro letterbox captions and the title plate use the same font.

**Bottom screen:** the campaign UI uses a 5x7 pixel font with panel tiles, bars and icons instead of raw 3x5 text. The mission briefing screen shows the mission header, a live tactical map, the command radio call typed out over a signal meter, targets/hostiles/difficulty stat tiles, a blinking DEPLOY button with a fill bar and a footer strip. The play HUD keeps the touch buttons, HP and ammo pipes, compass, radar, air-strike bar and scores in the same framed panels.

The data window in the world3d DS engine is now 1 MB (`NRG_CAPACITY`), which holds the 16 screens (49,668 bytes each), the 8 sprites/viewmodels, the 7 textures and the 15-mission campaign in about 929 KB. The studio's Mission settings has a **Loading art** picker for each mission with a live DS-palette preview of the chosen screen.

## Historical symbols

Original art drawn by `ds/tools/build_rhodesia_symbols.py` from period descriptions: the Rhodesian flag of 1968-1979 (green-white-green vertical triband, coat of arms at 3/5 height) and the C Squadron SAS winged dagger badge (scroll WHO DARES WINS). The flag and badge sit on the title art, a flag ribbon sits on each mission briefing art, the title art carries a strip of RLI, RAR and Selous Scouts badges, and the HUD shows a small flag. The mission pictures are composited from the unmarked base pictures in `source_art/base/`. Sources and the full reference dive are in `REFERENCE_DIVE.md`. The framing note stands: Rhodesia was an unrecognised white-minority state and this game does not endorse it.

## Cinematic mission flow, medals and combat feedback

- **Mission insert:** after the loading card, the game plays a cinematic intro before handing over control. The top screen shows the real mission map in two shots with black letterbox bars and a caption (operation code/name and place/date): a wide orbiting establishing shot (2.5 s), then a low push toward the landing zone (2.5 s). The last 3 s is a title card: the original title art with the Rhodesian flag, and "BATTLE FOR RHODESIA / C SQUADRON" on the top screen. The bottom screen shows the operation code, name, place and date, "COMMAND // RADIO" with the opening radio line typed out, then on the title card a large flag, game title, mission number and "TOUCH TO DEPLOY". A, B, START or a touch skips it; the insert is about 8 s.
- **Debrief and medals:** the debrief rates each win BRONZE, SILVER or GOLD (GOLD = on par time and at least 50% accuracy; SILVER = one of the two; BRONZE = otherwise), draws a medal disc, and shows NEW BEST! or your best score. A profile file (`<rom>.prof` next to the ROM, saved with the flashcard) keeps difficulty, unlocked missions, best score and medal for each mission, so the title grid marks cleared missions in gold and shows "BEST <score> <medal>" for the selected one.
- **Difficulty:** RECRUIT / REGULAR / VETERAN. SELECT on the title (or tapping "DIFF ..." in the title header) cycles it; it scales damage taken, enemy accuracy and the score (x0.8 / x1.0 / x1.25).
- **Combat feedback:** alerted enemies lob grenades (blinking red/yellow charge that slides toward you; running away or shooting the thrower's friends is the counter); the bottom HUD flashes "GRENADE!" and the ground blast hurts by distance. Screen shake on firing, damage and blasts; a weapon-switch raise delay; hit marker and target-down feedback as before.
- **Next steps from the dive (not built):** QTE touch moments in the insert, comic-panel briefing art beyond one picture per mission, drivable vehicles, unlockable archive.

## Cutscene and radio script

Each mission has up to 12 script beats, edited in the C Squadron studio tab under 'Cutscene & radio script'. A beat has a trigger (mission start, objective complete, reach area, first contact, extraction start, timer in seconds, kills reach X, all objectives done), a speaker (squad, C Squadron, command, exfil), a camera (player view, sweep, extraction pull-up, close camera at point), an action (radio line, explosion at the point, end mission after the beat, alert all enemies, air strike at point, resupply ammo and health), a point and radius, a duration in frames and a 39-character radio line. Every default mission ships with an opening command radio call, a squad line, a reach-area line, a first-contact call and a dustoff extraction sequence.

## Enemy patrol, cover and squads

Each enemy has a patrol line (spawn to P1 to P2 and back), a cover point, a role (rifleman, squad leader, marksman) and a squad id. Unalerted enemies walk their patrol; when alerted, riflemen and marksmen run to cover, leaders flank, and squad mates within 26 m wake together. First contact plays the script beat and wakes enemies within 28 m so the beat starts a fight. Edit these on any enemy in the C Squadron studio entity panel, or use 'Auto cover & patrol' / 'Auto AI for all enemies'.

## Controls and remap

Default RHOD controls: **L or R shoulder, or the left FIRE touch button = fire**; **D-pad = move and strafe (it never changes the view)**; **stylus drag or right stick = look up/down/left/right**; right AIM touch button = aim down sights; A or right RELOAD touch = reload; B or hold USE strip = interact (plant/designate); X = weapon switch; Y or left KNIFE touch = knife; START = pause. Walking speeds up and slows down smoothly, aiming slows the walk, and the body is a round column that slides along walls and corners. Touch look eases each drag and caps one-frame jumps. In CONTROLS, the **D-PAD SIDES** row switches the D-pad left/right between **STRAFE** and **TURN** (TURN rotates the view with a slow ease, so the game is playable without the stylus). On the RG DS Plus, map the right analog stick to the DS stylus/touch screen. Pause menu: RESUME, CONTROLS, RESTART MISSION, MISSION SELECT. In CONTROLS pick an action with UP/DOWN, change its button with LEFT/RIGHT/A (a button already in use swaps with the other action), X resets defaults (and sets D-pad sides back to STRAFE), B leaves. L and R always fire; bindings and the D-pad sides choice are saved to a `.remap` file beside the ROM and the button bindings can also be set per mission in the studio's 'Controls (DS buttons)' selects. Enemies only open fire after they are alerted.

## Enemy AI and squads (updated)

Riflemen search the player's last known position after losing sight, hurt enemies wake nearby squad mates, a dead squad leader promotes a mate, marksmen fall back when the player closes in, leaders flank on alternating sides, and patrolling enemies scan around at pauses.

## Build

- Art: `/tmp/venv/bin/python ds/tools/build_rhodesia_symbols.py` (flag, badge and unit badge overlays on the title and mission pictures) then `ds/tools/build_rhodesia_art.py` (writes `ds/kit/nrrhodesia_art.js`).
- Engine: BlocksDS `make` in `ds/engine/world3d` (rebuilds `nr_world3d.nds`, 1 MB data window, RART up to 16 screens, RSPR up to 8 sprites, per-weapon viewmodel).
- Campaign: the RHOD + W3DW + RART + RSPR + RTEX block is packed by `ds/kit/nrrhodesia.js` and patched into the engine ROM (928,704-byte block, 1,342,064-byte ROM, NRVerify ok).
