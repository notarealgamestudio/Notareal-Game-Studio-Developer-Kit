# Battle for Rhodesia: C Squadron (Nintendo DS)

Copy `battle_for_rhodesia.nds` to `roms/NDS` on an R4 / RG DS Plus and open it in DraStic or melonDS. Open it in Notareal Game Studio (Templates → Battle for Rhodesia: C Squadron) to edit every mission, map, entity, weapon, enemy and note in the 🎖 C Squadron tab and export your own ROM.

Five missions: reconnaissance at Chimoio (OP NEUTRON), bridge demolition at Tete (OP SHOVEL), the Chimoio camp raid (OP DINGO), Mkushi in Zambia (OP GATLING) and the road to Lusaka (OP DICE).

Rhodesia was an unrecognised white-minority state; this game is a fictionalised historical treatment and does not endorse it. Zimbabwe became independent in 1980. Casualty claims are disputed.

## Historical symbols

Original art drawn by `ds/tools/build_rhodesia_symbols.py` from period descriptions: the Rhodesian flag of 1968-1979 (green-white-green vertical triband, coat of arms at 3/5 height) and the C Squadron SAS winged dagger badge (scroll WHO DARES WINS). The flag and badge sit on the title art, a flag ribbon sits on each mission briefing art, the title art carries a strip of RLI, RAR and Selous Scouts badges, and the HUD shows a small flag. Sources and the full reference dive are in `REFERENCE_DIVE.md`. The framing note stands: Rhodesia was an unrecognised white-minority state and this game does not endorse it.

## Cutscene and radio script

Each mission has up to 12 script beats, edited in the C Squadron studio tab under 'Cutscene & radio script'. A beat has a trigger (mission start, objective complete, reach area, first contact, extraction start), a speaker (squad, C Squadron, command, exfil), a camera (player view, sweep, extraction pull-up), an action (radio line, explosion at the point, end mission after the beat), a point and radius, a duration in frames and a 39-character radio line. The five default missions each ship with an opening command radio call, a squad line, a reach-area line, a first-contact call and a dustoff extraction sequence.

## Enemy patrol, cover and squads

Each enemy has a patrol line (spawn to P1 to P2 and back), a cover point, a role (rifleman, squad leader, marksman) and a squad id. Unalerted enemies walk their patrol; when alerted, riflemen and marksmen run to cover, leaders flank, and squad mates within 26 m wake together. First contact plays the script beat and wakes enemies within 28 m so the beat starts a fight. Edit these on any enemy in the C Squadron studio entity panel, or use 'Auto cover & patrol' / 'Auto AI for all enemies'.
