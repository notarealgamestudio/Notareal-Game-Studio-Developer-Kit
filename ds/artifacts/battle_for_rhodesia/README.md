# Battle for Rhodesia: C Squadron (Nintendo DS)

Copy `battle_for_rhodesia.nds` to `roms/NDS` on an R4 / RG DS Plus and open it in DraStic or melonDS. Open it in Notareal Game Studio (Templates → Battle for Rhodesia: C Squadron) to edit every mission, map, entity, weapon, enemy and note in the 🎖 C Squadron tab and export your own ROM.

Fifteen missions: reconnaissance at Chimoio (OP NEUTRON), bridge demolition at Tete (OP SHOVEL), the Chimoio camp raid (OP DINGO), Mkushi in Zambia (OP GATLING), the road to Lusaka (OP DICE), then OP AZTEC, BUMPER, CAULDRON, ELAND, GRIFFIN, HEAVY, QUARTZ, SNOOP, URIC and WINTER across ten fictionalised camps. The title screen lists all 15 in two columns; missions unlock in order.

Rhodesia was an unrecognised white-minority state; this game is a fictionalised historical treatment and does not endorse it. Zimbabwe became independent in 1980. Casualty claims are disputed.

## Historical symbols

Original art drawn by `ds/tools/build_rhodesia_symbols.py` from period descriptions: the Rhodesian flag of 1968-1979 (green-white-green vertical triband, coat of arms at 3/5 height) and the C Squadron SAS winged dagger badge (scroll WHO DARES WINS). The flag and badge sit on the title art, a flag ribbon sits on each mission briefing art, the title art carries a strip of RLI, RAR and Selous Scouts badges, and the HUD shows a small flag. Sources and the full reference dive are in `REFERENCE_DIVE.md`. The framing note stands: Rhodesia was an unrecognised white-minority state and this game does not endorse it.

## Cutscene and radio script

Each mission has up to 12 script beats, edited in the C Squadron studio tab under 'Cutscene & radio script'. A beat has a trigger (mission start, objective complete, reach area, first contact, extraction start, timer in seconds, kills reach X, all objectives done), a speaker (squad, C Squadron, command, exfil), a camera (player view, sweep, extraction pull-up, close camera at point), an action (radio line, explosion at the point, end mission after the beat, alert all enemies, air strike at point, resupply ammo and health), a point and radius, a duration in frames and a 39-character radio line. Every default mission ships with an opening command radio call, a squad line, a reach-area line, a first-contact call and a dustoff extraction sequence.

## Enemy patrol, cover and squads

Each enemy has a patrol line (spawn to P1 to P2 and back), a cover point, a role (rifleman, squad leader, marksman) and a squad id. Unalerted enemies walk their patrol; when alerted, riflemen and marksmen run to cover, leaders flank, and squad mates within 26 m wake together. First contact plays the script beat and wakes enemies within 28 m so the beat starts a fight. Edit these on any enemy in the C Squadron studio entity panel, or use 'Auto cover & patrol' / 'Auto AI for all enemies'.


## Controls and remap

Default RHOD controls: R or left FIRE touch = fire, L or right AIM touch = aim, A or right RELOAD touch = reload, B or hold USE strip = interact (plant/designate), X = weapon switch, Y or left KNIFE touch = knife, START = pause. Pause menu: RESUME, CONTROLS, RESTART MISSION, MISSION SELECT. In CONTROLS pick an action with UP/DOWN, change its button with LEFT/RIGHT/A (a button already in use swaps with the other action), X resets defaults, B leaves. Bindings are saved to a `.remap` file beside the ROM and can also be set per mission in the studio's 'Controls (DS buttons)' selects.

## Enemy AI and squads (updated)

Riflemen search the player's last known position after losing sight, hurt enemies wake nearby squad mates, a dead squad leader promotes a mate, marksmen fall back when the player closes in, leaders flank on alternating sides, and patrolling enemies scan around at pauses.
