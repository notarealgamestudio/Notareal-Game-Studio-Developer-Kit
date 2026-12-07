/* nrmon_data.js - the written content of the monster-collection RPG ("Hollow Chorus").
 *
 * This is plain data, deliberately kept apart from the builder in nrmon.js so the editor, the node tests and
 * the console engines can all read one source of truth. A user can change every row from the studio's
 * Monsters, Towns, Trainers and Story screens; nothing here is hidden inside engine code.
 *
 * Species row: [name, type1, type2, hp, atk, def, spd, catch, evolveTo, evolveLv, shape, tint, cryptid]
 *   shape 0..9 picks the body plan the engines draw (0 blob, 1 quadruped, 2 bird, 3 insect, 4 serpent,
 *   5 humanoid, 6 floating, 7 hulking, 8 crystalline, 9 masked); tint 0..15 picks a 4-colour palette.
 *   Seven of the ten shapes read as cute; 6..9 read as strange to creepy, so the collection runs from
 *   soft round starters to the pale, many-eyed things under the Hush.
 *   cryptid is the creature from folklore the species is built on (Mothman, the Hodag, the Fresno
 *   Nightcrawler, the Mongolian Death Worm...), so the roster is inspired by the cryptid bestiary the way
 *   the genre's own monsters are inspired by animals. It is shown in the dex and editable per species.
 * Type ids index NRMonData.TYPES. A type2 of 0 means single-typed.
 */
(function (root) {
    'use strict';
    const D = {};
    /* twelve types, each with the type it beats (x1.6) and the one it fades against (x0.65) */
    D.TYPES = [
        { id: 0, key: 'none', name: 'None', beats: 0, weak: 0, color: '#9aa0a6' },
        { id: 1, key: 'bloom', name: 'Bloom', beats: 3, weak: 5, color: '#5fbf5f' },
        { id: 2, key: 'ember', name: 'Ember', beats: 1, weak: 4, color: '#e2622f' },
        { id: 3, key: 'tide', name: 'Tide', beats: 2, weak: 6, color: '#3f8fe0' },
        { id: 4, key: 'frost', name: 'Frost', beats: 6, weak: 2, color: '#8fd6e8' },
        { id: 5, key: 'stone', name: 'Stone', beats: 4, weak: 3, color: '#a98252' },
        { id: 6, key: 'spark', name: 'Spark', beats: 3, weak: 5, color: '#f2cf4a' },
        { id: 7, key: 'gale', name: 'Gale', beats: 1, weak: 6, color: '#b9e0c9' },
        { id: 8, key: 'gloom', name: 'Gloom', beats: 10, weak: 9, color: '#6a5a86' },
        { id: 9, key: 'gleam', name: 'Gleam', beats: 8, weak: 10, color: '#f0e3a0' },
        { id: 10, key: 'beast', name: 'Beast', beats: 11, weak: 8, color: '#c98a5b' },
        { id: 11, key: 'toxic', name: 'Toxic', beats: 1, weak: 5, color: '#9b6abf' },
        { id: 12, key: 'spirit', name: 'Spirit', beats: 9, weak: 8, color: '#c9c4e8' }
    ];
    /* [name, t1, t2, hp, atk, def, spd, catch, evo, evoLv, shape, tint, cryptid] */
    D.SPECIES = [
        ['Budhare',1, 0, 45, 49, 49, 45, 190, 2, 16, 0, 4, 'Jackalope'],
        ['Jackalop',1, 10, 60, 62, 63, 55, 90, 3, 32, 1, 4, 'Jackalope'],
        ['Thornlope',1, 10, 80, 82, 85, 70, 45, 0, 0, 7, 4, 'Jackalope'],
        ['Emberit',2, 0, 44, 52, 43, 48, 190, 5, 16, 0, 1, 'Fire Salamander'],
        ['Salamox',2, 10, 58, 66, 52, 62, 90, 6, 32, 1, 1, 'Fire Salamander'],
        ['Pyrander',2, 10, 78, 88, 70, 82, 45, 0, 0, 7, 1, 'Fire Salamander'],
        ['Nesslet',3, 0, 47, 48, 50, 47, 190, 8, 16, 0, 3, 'Loch Ness Monster'],
        ['Ogopogo',3, 4, 61, 60, 64, 58, 90, 9, 32, 4, 3, 'Ogopogo'],
        ['Leviath',3, 4, 82, 80, 86, 72, 45, 0, 0, 4, 3, 'Lake Serpent'],
        ['Batpuff',7, 0, 40, 35, 30, 60, 255, 0, 0, 6, 6, 'Batsquatch'],
        ['Chupit',10, 0, 38, 45, 35, 55, 255, 0, 0, 1, 11, 'Chupacabra'],
        ['Kitsunet',10, 9, 55, 40, 38, 62, 190, 13, 20, 1, 0, 'Kitsune'],
        ['Ninetail',10, 9, 70, 62, 55, 78, 90, 0, 0, 1, 9, 'Kitsune'],
        ['Hodlit',5, 0, 52, 50, 78, 25, 255, 15, 18, 0, 12, 'Hodag'],
        ['Hodag',5, 0, 72, 68, 98, 32, 120, 0, 0, 7, 12, 'Hodag'],
        ['Kapplet',3, 1, 44, 38, 42, 50, 255, 0, 0, 6, 5, 'Kappa'],
        ['Arcworm',6, 0, 42, 48, 38, 70, 255, 18, 22, 1, 13, 'Mongolian Death Worm'],
        ['Voltworm',6, 0, 64, 68, 55, 92, 120, 0, 0, 1, 13, 'Mongolian Death Worm'],
        ['Mosslet',1, 0, 50, 42, 55, 35, 255, 0, 0, 0, 4, 'Moss Man'],
        ['Mothgrub',11, 0, 45, 35, 45, 30, 255, 21, 14, 3, 11, 'Mothman'],
        ['Mothrake',11, 7, 62, 55, 50, 75, 120, 0, 0, 3, 11, 'Mothman'],
        ['Owlpip',7, 0, 35, 30, 28, 72, 255, 0, 0, 2, 6, 'Owlman'],
        ['Mudlurk',3, 5, 54, 50, 52, 30, 255, 0, 0, 0, 7, 'Lizard Man'],
        ['Ropen',9, 0, 48, 42, 40, 58, 190, 0, 0, 3, 9, 'Ropen'],
        ['Braypup',10, 0, 46, 44, 40, 42, 255, 0, 0, 1, 11, 'Beast of Bray Road'],
        ['Twigman',1, 0, 40, 40, 38, 48, 255, 0, 0, 5, 4, 'Wood Booger'],
        ['Skyjelly',7, 0, 42, 36, 34, 66, 255, 0, 0, 6, 6, 'Atmospheric Beast'],
        ['Shelldra',3, 0, 58, 45, 72, 28, 190, 0, 0, 0, 3, 'Gloucester Sea Serpent'],
        ['Kraklet',3, 10, 52, 62, 48, 58, 190, 30, 30, 4, 3, 'Kraken'],
        ['Krakon',3, 10, 74, 86, 66, 72, 90, 0, 0, 7, 3, 'Kraken'],
        ['Waxling',2, 8, 50, 45, 50, 42, 190, 32, 26, 6, 1, 'Will-o-Wisp'],
        ['Waxwretch',2, 8, 66, 66, 62, 52, 90, 0, 0, 5, 1, 'Will-o-Wisp'],
        ['Duskcat',8, 0, 40, 40, 35, 66, 255, 0, 0, 1, 8, 'Beast of Bodmin'],
        ['Goblinet',12, 0, 55, 45, 60, 50, 190, 0, 0, 6, 12, 'Hopkinsville Goblin'],
        ['Wispuff',9, 0, 45, 30, 40, 52, 255, 0, 0, 6, 9, 'Will-o-Wisp'],
        ['Squonkle',9, 1, 60, 40, 55, 45, 190, 0, 0, 0, 9, 'Squonk'],
        ['Gritter',5, 11, 48, 55, 60, 35, 255, 0, 0, 3, 12, 'Snoligoster'],
        ['Yetipup',4, 0, 44, 44, 42, 58, 255, 39, 22, 0, 14, 'Yeti'],
        ['Yetijaw',4, 10, 68, 72, 62, 70, 120, 0, 0, 7, 14, 'Yeti'],
        ['Glowmite',6, 9, 38, 40, 35, 80, 255, 41, 18, 3, 13, 'Skyfish'],
        ['Skyfish',6, 9, 55, 60, 50, 95, 120, 0, 0, 3, 13, 'Skyfish'],
        ['Puddlehop',3, 0, 42, 35, 38, 62, 255, 0, 0, 2, 3, 'Loveland Frog'],
        ['Reedle',1, 7, 45, 48, 40, 55, 255, 0, 0, 3, 4, 'Agropelter'],
        ['Bramblew',1, 0, 58, 62, 55, 42, 190, 0, 0, 0, 4, 'Hidebehind'],
        ['Scorchit',2, 0, 46, 58, 40, 64, 190, 0, 0, 2, 1, 'Firebird'],
        ['Ashling',2, 8, 52, 55, 48, 50, 255, 0, 0, 6, 1, 'Firebird'],
        ['Cobblet',5, 0, 44, 42, 60, 30, 255, 0, 0, 0, 12, 'Gargoyle'],
        ['Quarrel',5, 0, 62, 60, 82, 36, 120, 0, 0, 7, 12, 'Gargoyle'],
        ['Mistral',7, 4, 50, 50, 45, 70, 190, 0, 0, 6, 6, 'Ahool'],
        ['Gloomcap',8, 1, 55, 48, 60, 38, 190, 0, 0, 0, 8, 'Pukwudgie'],
        ['Sporeling',8, 11, 42, 40, 42, 44, 255, 0, 0, 0, 8, 'Pukwudgie'],
        ['Toxibloom',11, 1, 68, 60, 66, 46, 120, 0, 0, 0, 11, 'Snallygaster'],
        ['Snapvine',1, 10, 66, 78, 60, 52, 120, 0, 0, 4, 4, 'Horned Serpent'],
        ['Cindermaw',2, 10, 70, 84, 62, 58, 90, 0, 0, 4, 1, 'Horned Serpent'],
        ['Tideling',3, 0, 46, 42, 46, 52, 255, 0, 0, 0, 3, 'Kelpie'],
        ['Coralfin',3, 9, 64, 58, 70, 48, 120, 0, 0, 4, 3, 'Selkie'],
        ['Kelpcurl',3, 1, 58, 50, 62, 40, 190, 0, 0, 4, 4, 'Kelpie'],
        ['Skitter',11, 10, 44, 52, 40, 72, 255, 0, 0, 3, 11, 'Flatwoods Monster'],
        ['Widoweb',11, 8, 62, 70, 55, 82, 120, 0, 0, 3, 11, 'Flatwoods Monster'],
        ['Nightjar',8, 7, 54, 58, 45, 84, 190, 0, 0, 2, 8, 'Owlman'],
        ['Mournbell',12, 8, 60, 52, 68, 44, 120, 0, 0, 6, 12, 'Banshee'],
        ['Tombstone',5, 12, 70, 62, 90, 30, 90, 0, 0, 8, 12, 'Gargoyle'],
        ['Ghastrel',12, 0, 55, 65, 45, 70, 120, 0, 0, 6, 12, 'Puca'],
        ['Hollowmaw',8, 10, 78, 90, 70, 66, 45, 0, 0, 7, 8, 'Michigan Dogman'],
        ['Grinling',8, 0, 48, 60, 42, 68, 120, 0, 0, 9, 8, 'Grinning Man'],
        ['Palechoir',12, 9, 62, 55, 60, 58, 90, 0, 0, 5, 12, 'White Lady'],
        ['Choirling',12, 0, 46, 45, 42, 60, 190, 0, 0, 5, 12, 'White Lady'],
        ['Hushpaw',10, 8, 58, 72, 50, 74, 120, 0, 0, 1, 8, 'Black Shuck'],
        ['Dreadmoth',8, 7, 66, 70, 58, 80, 90, 0, 0, 3, 8, 'Mothman'],
        ['Emberveil',2, 12, 64, 74, 58, 66, 90, 0, 0, 9, 1, 'Piasa'],
        ['Tidewisp',3, 12, 70, 76, 66, 62, 90, 0, 0, 9, 3, 'Ningen'],
        ['Glaceling',4, 0, 48, 46, 50, 46, 255, 0, 0, 0, 14, 'Snow Snake'],
        ['Bergjaw',4, 5, 74, 78, 88, 38, 90, 0, 0, 7, 14, 'Yeren'],
        ['Snowmoth',4, 7, 54, 48, 50, 76, 190, 0, 0, 3, 14, 'Mothman']
    ];
    /* the rest of the collection is appended by nrmon_data2 content below */
    D.SPECIES2 = [
        ['Hailfling',4, 0, 44, 40, 44, 60, 255, 0, 0, 2, 14, 'Teakettler'],
        ['Cinderfly',2, 7, 62, 72, 50, 86, 120, 0, 0, 2, 1, 'Ropen'],
        ['Magmoth',2, 5, 80, 86, 82, 40, 45, 0, 0, 3, 1, 'Kongamato'],
        ['Sparkit',6, 10, 46, 52, 42, 70, 255, 0, 0, 1, 13, 'Spring-heeled Jack'],
        ['Voltane',6, 0, 66, 74, 58, 88, 90, 0, 0, 7, 13, 'Thunderbird'],
        ['Staticat',6, 10, 54, 58, 48, 82, 190, 0, 0, 1, 13, 'Ball-tailed Cat'],
        ['Mudmaw',3, 5, 66, 70, 78, 34, 120, 0, 0, 4, 7, 'Mokele-mbembe'],
        ['Reefguard',3, 5, 78, 72, 92, 36, 90, 0, 0, 7, 3, 'Taniwha'],
        ['Driftkelp',3, 8, 60, 54, 66, 42, 190, 0, 0, 4, 4, 'Bunyip'],
        ['Petalix',1, 9, 58, 52, 58, 66, 190, 0, 0, 5, 4, 'Fairy Ring'],
        ['Sunbloom',1, 9, 78, 70, 76, 60, 90, 0, 0, 5, 9, 'Fairy Ring'],
        ['Thistle',1, 11, 50, 56, 52, 58, 255, 0, 0, 3, 4, 'Pukwudgie'],
        ['Barkhide',1, 5, 72, 64, 86, 30, 120, 0, 0, 7, 4, 'Wood Booger'],
        ['Rootgrasp',1, 8, 66, 68, 72, 38, 120, 0, 0, 4, 4, 'Hidebehind'],
        ['Rimemourn',4, 12, 62, 66, 60, 56, 120, 0, 0, 9, 14, 'Yuki-onna'],
        ['Shiverlet',4, 8, 46, 44, 46, 54, 255, 0, 0, 0, 14, 'Tatzelwurm'],
        ['Glasswing',9, 7, 56, 60, 46, 92, 120, 0, 0, 3, 9, 'Ropen'],
        ['Prismite',9, 5, 64, 58, 74, 50, 90, 0, 0, 8, 9, 'Gnome'],
        ['Shardling',5, 9, 50, 54, 62, 44, 190, 0, 0, 8, 12, 'Dover Demon'],
        ['Crystalis',5, 9, 74, 72, 92, 48, 90, 0, 0, 8, 9, 'Dover Demon'],
        ['Voidling',8, 12, 52, 58, 50, 64, 120, 0, 0, 6, 8, 'Fresno Nightcrawler'],
        ['Nullmaw',8, 0, 70, 82, 64, 60, 90, 0, 0, 9, 8, 'Shadow Person'],
        ['Echolet',12, 7, 48, 46, 46, 72, 190, 0, 0, 6, 12, 'Banshee'],
        ['Resonant',12, 9, 66, 62, 64, 66, 120, 0, 0, 9, 12, 'Siren'],
        ['Dreamer',12, 0, 58, 54, 60, 54, 120, 0, 0, 6, 12, 'Baku'],
        ['Dreadlurk',8, 12, 84, 92, 72, 78, 30, 0, 0, 7, 8, 'Jersey Devil'],
        ['Shadekin',8, 0, 56, 66, 48, 76, 120, 0, 0, 5, 8, 'Shadow Person'],
        ['Umbrafang',8, 10, 72, 84, 62, 82, 90, 0, 0, 1, 8, 'Black Shuck'],
        ['Glimfin',3, 9, 54, 50, 52, 70, 190, 0, 0, 4, 9, 'Ningen'],
        ['Aurafin',3, 9, 70, 66, 68, 78, 90, 0, 0, 4, 9, 'Ningen'],
        ['Steamlet',2, 3, 50, 52, 48, 56, 190, 0, 0, 6, 5, 'Teakettler'],
        ['Boilback',2, 3, 72, 70, 74, 52, 90, 0, 0, 7, 5, 'Bunyip'],
        ['Sandskip',5, 7, 46, 44, 40, 74, 255, 0, 0, 2, 12, 'Tripodero'],
        ['Duneshell',5, 0, 64, 56, 84, 36, 120, 0, 0, 0, 12, 'Mongolian Death Worm'],
        ['Cactling',1, 5, 52, 56, 58, 42, 190, 0, 0, 5, 4, 'Cactus Cat'],
        ['Barbcrown',1, 5, 76, 74, 84, 44, 90, 0, 0, 7, 4, 'Cactus Cat'],
        ['Gustling',7, 0, 42, 40, 38, 70, 255, 0, 0, 6, 6, 'Fillyloo Bird'],
        ['Skyrend',7, 10, 70, 82, 58, 94, 90, 0, 0, 2, 6, 'Thunderbird'],
        ['Cloudpuff',7, 9, 50, 44, 48, 62, 190, 0, 0, 6, 6, 'Sky Jellyfish'],
        ['Stormherd',7, 6, 80, 84, 70, 88, 45, 0, 0, 7, 13, 'Thunderbird'],
        ['Barkling',1, 0, 40, 38, 44, 36, 255, 0, 0, 0, 4, 'Wood Booger'],
        ['Elderbark',1, 12, 84, 70, 96, 30, 45, 0, 0, 7, 4, 'Wood Booger'],
        ['Boglet',11, 3, 50, 48, 50, 40, 255, 0, 0, 0, 11, 'Bunyip'],
        ['Mirefang',11, 10, 68, 76, 58, 62, 120, 0, 0, 4, 11, 'Mokele-mbembe'],
        ['Fenlight',11, 9, 54, 50, 58, 66, 190, 0, 0, 6, 9, 'Will-o-Wisp'],
        ['Miasma',11, 8, 74, 70, 70, 58, 90, 0, 0, 6, 11, 'Skunk Ape'],
        ['Chimelet',12, 9, 44, 38, 42, 68, 190, 0, 0, 6, 12, 'Bell Witch'],
        ['Bellghast',12, 8, 68, 60, 68, 60, 90, 0, 0, 9, 12, 'Bell Witch'],
        ['Feardrake',8, 10, 82, 94, 74, 76, 30, 0, 0, 7, 8, 'Jersey Devil'],
        ['Sunscale',2, 9, 66, 70, 62, 72, 90, 0, 0, 4, 9, 'Feathered Serpent'],
        ['Moonpelt',4, 9, 64, 62, 60, 74, 90, 0, 0, 1, 14, 'Moon Rabbit'],
        ['Dawnhorn',9, 0, 60, 58, 62, 60, 190, 0, 0, 7, 9, 'Qilin'],
        ['Duskhorn',8, 0, 62, 64, 58, 66, 190, 0, 0, 7, 8, 'Wolpertinger'],
        ['Emberling',2, 0, 38, 40, 36, 50, 255, 0, 0, 0, 1, 'Fire Salamander'],
        ['Coalfang',2, 5, 70, 82, 76, 40, 90, 0, 0, 7, 1, 'Black Shuck'],
        ['Tidalisk',3, 0, 60, 56, 64, 56, 190, 0, 0, 4, 3, 'Cadborosaurus'],
        ['Abyssfang',3, 8, 82, 88, 78, 60, 30, 0, 0, 4, 3, 'Taniwha'],
        ['Glimbug',9, 0, 40, 34, 38, 66, 255, 0, 0, 3, 9, 'Skyfish'],
        ['Lumenmoth',9, 7, 58, 54, 50, 88, 120, 0, 0, 3, 9, 'Mothman'],
        ['Hushling',12, 0, 46, 42, 46, 58, 190, 0, 0, 6, 12, 'Shadow Person'],
        ['Whisper',12, 7, 62, 56, 58, 70, 120, 0, 0, 9, 12, 'Grinning Man'],
        ['Screamlet',12, 8, 56, 62, 50, 74, 120, 0, 0, 9, 12, 'Banshee'],
        ['Rattlejaw',8, 5, 60, 66, 72, 48, 120, 0, 0, 5, 12, 'Gargoyle'],
        ['Cryptclaw',8, 10, 72, 80, 66, 68, 90, 0, 0, 7, 8, 'Michigan Dogman'],
        ['Palewing',4, 8, 60, 58, 56, 82, 90, 0, 0, 2, 14, 'Owlman'],
        ['Rimecrown',4, 9, 84, 78, 86, 66, 30, 0, 0, 7, 14, 'Yeti'],
        ['Oldgrowth',1, 10, 100, 104, 96, 74, 20, 0, 0, 7, 4, 'Sasquatch'],
        ['Cindrex',2, 10, 98, 112, 90, 78, 20, 0, 0, 7, 1, 'Phoenix'],
        ['Abyssal',3, 12, 100, 96, 100, 80, 20, 0, 0, 4, 3, 'Leviathan'],
        ['Skystorm',7, 6, 96, 104, 84, 96, 20, 0, 0, 7, 13, 'Thunderbird'],
        ['Stonewomb',5, 12, 108, 88, 116, 40, 20, 0, 0, 8, 12, 'Golem'],
        ['Cantorel',12, 8, 92, 90, 88, 90, 25, 0, 0, 9, 12, 'Banshee'],
        ['Gloamking',8, 12, 106, 106, 100, 84, 15, 0, 0, 9, 8, 'Boogeyman'],
        ['Mirrorlit',9, 12, 94, 90, 94, 94, 25, 0, 0, 8, 9, 'Doppelganger'],
        ['Ashenpil',2, 8, 90, 96, 82, 76, 30, 0, 0, 5, 1, 'Grey Man'],
        ['The Hush',12, 8, 110, 100, 104, 100, 10, 0, 0, 9, 12, 'Original'],
        ['Starborn',9, 12, 100, 100, 100, 100, 10, 0, 0, 8, 9, 'Star Jelly']
    ];
    D.SPECIES = D.SPECIES.concat(D.SPECIES2);
    /* ------------------------------------------------------------------ care layer
     * Trainer-side systems the collection RPG genre grew around, kept as ordinary data so every
     * number is editable in the studio's Care tab:
     *   - Monster Rancher: weekly drills that raise one stat, fatigue and stress that shorten a
     *     monster's life, loyalty, training style (gentle = long life, spartan = fast gains), and
     *     combining two monsters into a child that inherits part of the better parent.
     *   - Robopon: one part per monster (flat stats plus RAM slots), software installed into those
     *     slots as extra moves, and two batteries sparked together to create a new species.
     * The battle maths (types, damage, catch odds, experience) stay identical to the cartridge
     * engines in engine/monrpg/source/mon.c; this layer runs in the studio and is the specification
     * the console ports follow.
     */
    const sid = n => { const i = D.SPECIES.findIndex(r => r[0] === n); return i < 0 ? 1 : i + 1; };
    D.BATTERIES = [[1, 'Sun'], [2, 'Moon'], [3, 'Ion'], [4, 'Volt'], [5, 'Ember'], [6, 'Tide'], [7, 'Bloom'], [8, 'Frost'], [9, 'Gloom'], [10, 'Gleam']];
    /* [id, name, stat, gain, energy cost, fatigue, stress, stat lost, amount lost] - the four light
       drills (Monster Rancher) and four heavy ones that cost a second stat. */
    D.DRILLS = [
        [1, 'Sprint', 'spd', 3, 12, 8, 3, '', 0], [2, 'Sparring', 'atk', 3, 12, 8, 3, '', 0],
        [3, 'Guard', 'def', 3, 12, 8, 3, '', 0], [4, 'Obstacle', 'hp', 4, 12, 8, 3, '', 0],
        [5, 'Hill Run', 'spd', 6, 24, 18, 8, 'hp', 1], [6, 'Power Lift', 'atk', 6, 24, 18, 8, 'spd', 1],
        [7, 'Stone Wall', 'def', 6, 24, 18, 8, 'atk', 1], [8, 'Endurance', 'hp', 7, 24, 18, 8, 'def', 1]
    ];
    /* [id, name, atk, def, spd, software slots, price, ability, eyes, horns, wings, aura, pattern, tint, mark]
     * A part is worn, not consumed (Robopon), and it changes the monster: the six look columns override the
     * species' own art while it is fitted (-1 leaves that feature alone), `tint` recolours it, `mark` draws an
     * accessory, and `ability` is a battle ability only available with the part on. */
    D.PARTS = [
        [1, 'Punch', 3, 0, 0, 1, 120, 0, 3, -1, -1, 4, 3, -1, 'plate'],
        [2, 'Armgun', 5, 0, 1, 2, 320, 6, 2, -1, 4, 1, -1, -1, 'ring'],
        [3, 'Shotgun', 7, -1, 0, 2, 560, 0, 5, 2, -1, 4, 5, -1, 'visor'],
        [4, 'Boots', 0, 1, 5, 1, 280, 6, 1, -1, 1, -1, -1, -1, 'ring'],
        [5, 'Shell', 0, 6, -1, 1, 460, 5, 1, 1, 0, -1, 2, 3, 'plate'],
        [6, 'Core', 2, 2, 2, 3, 900, 8, 0, 2, 2, 1, 0, -1, 'crown'],
        [7, 'Tide Coil', 1, 2, 3, 2, 640, 4, 4, -1, -1, 3, 2, 3, 'ring'],
        [8, 'Warhead Chip', 4, 0, 2, 2, 1100, 7, 3, 2, -1, 4, 4, 5, 'crown']
    ];
    /* [batteryA, batteryB, species] - sparking two batteries makes a Robopon (order does not matter) */
    D.SPARKS = [
        [1, 1, sid('Ropen')], [2, 2, sid('Gloomcap')], [1, 2, sid('Dawnhorn')],
        [3, 3, sid('Arcworm')], [3, 4, sid('Voltworm')], [4, 4, sid('Sparkit')],
        [5, 5, sid('Emberit')], [5, 6, sid('Steamlet')], [7, 7, sid('Budhare')],
        [8, 8, sid('Shiverlet')], [9, 9, sid('Wispuff')], [10, 10, sid('Sunbloom')],
        [6, 6, sid('Nesslet')], [2, 3, sid('Glowmite')], [5, 1, sid('Ashling')], [8, 6, sid('Mistral')]
    ];
    /* [speciesA, speciesB, child] - combining two monsters; an unlisted pair keeps speciesA's line */
    D.COMBINES = [
        [sid('Budhare'), sid('Nesslet'), sid('Puddlehop')],
        [sid('Emberit'), sid('Budhare'), sid('Ashling')],
        [sid('Nesslet'), sid('Emberit'), sid('Steamlet')],
        [sid('Batpuff'), sid('Chupit'), sid('Skyjelly')],
        [sid('Jackalop'), sid('Salamox'), sid('Snapvine')],
        [sid('Yetipup'), sid('Emberit'), sid('Ashling')],
        [sid('Gloomcap'), sid('Wispuff'), sid('Mournbell')],
        [sid('Arcworm'), sid('Skyjelly'), sid('Stormherd')]
    ];
    /* [id, name, foe level, entry fee, prize, three species] - the rank ladder of tournaments */
    D.RANKS = [
        [1, 'Rookie Cup', 10, 20, 400, [sid('Chupit'), sid('Batpuff'), sid('Owlpip')]],
        [2, 'Bronze Cup', 18, 60, 900, [sid('Jackalop'), sid('Hodlit'), sid('Mosslet')]],
        [3, 'Silver Cup', 28, 150, 2200, [sid('Ogopogo'), sid('Waxwretch'), sid('Widoweb')]],
        [4, 'Champion Cup', 40, 300, 5000, [sid('Gloamking'), sid('The Hush'), sid('Starborn')]]
    ];
    /* every number the care layer reads, in one editable block */
    D.CARE = {
        style: 3,
        styles: ['Doting', 'Fond', 'Soft', 'Even', 'Strict', 'Harsh', 'Spartan'],
        fallbackSpecies: sid('Batpuff'),
        rules: {
            fatigueMax: 100, stressMax: 100, lifeStart: 150, lifeLossAt: 70, lifeLossPer: 35, stressWeight: 2,
            weekFatigue: 5, weekStress: 2, restFatigue: 35, restStress: 18, feedStress: 12,
            loyaltyStart: 50, loyaltyWin: 3, loyaltyLose: 2, combineInherit: 0.55, combineKeep: 0.75,
            sparkLevel: 5, tournamentFee: 30
        },
        drills: D.DRILLS, parts: D.PARTS, sparks: D.SPARKS, combines: D.COMBINES, ranks: D.RANKS, batteries: D.BATTERIES
    };
    /* Moves: [name (<=7), type, power, accuracy, pp, effect, amount]
     * effect 0 damage, 1 lower foe atk, 2 lower foe def, 3 heal self, 4 drain half, 5 hits twice,
     * 6 high crit, 7 poison, 8 raise own def, 9 raise own atk, 10 raise own spd, 11 lower foe spd */
    D.MOVES = [
        ['Tackle', 10, 40, 100, 35, 0, 0], ['Nibble', 10, 35, 100, 30, 0, 0], ['Pounce', 10, 55, 95, 20, 0, 0],
        ['Rend', 10, 75, 90, 10, 6, 0], ['Bite', 8, 50, 100, 25, 0, 0], ['Maul', 8, 80, 85, 10, 0, 0],
        ['Sprout', 1, 35, 100, 30, 0, 0], ['Vinewhip', 1, 55, 95, 20, 0, 0], ['Leafstorm', 1, 85, 85, 8, 0, 0],
        ['Leech', 1, 30, 95, 15, 4, 0], ['Bloom', 1, 0, 100, 10, 3, 50], ['Thornvolley', 1, 45, 95, 15, 5, 0],
        ['Ember', 2, 40, 100, 30, 0, 0], ['Flare', 2, 65, 95, 15, 0, 0], ['Cinderrush', 2, 90, 85, 6, 0, 0],
        ['Scorch', 2, 55, 95, 15, 7, 0], ['Bubble', 3, 40, 100, 30, 0, 0], ['Aquajet', 3, 60, 95, 18, 0, 0],
        ['Tidalwave', 3, 88, 85, 6, 0, 0], ['Undertow', 3, 45, 95, 15, 11, 1], ['Siphon', 3, 35, 100, 15, 4, 0],
        ['Spark', 6, 40, 100, 30, 0, 0], ['Thunder', 6, 72, 90, 12, 0, 0], ['Voltcrash', 6, 92, 80, 5, 0, 0],
        ['Static', 6, 0, 100, 15, 11, 2], ['Frostbite', 4, 45, 100, 25, 0, 0], ['Icefang', 4, 65, 95, 15, 0, 0],
        ['Blizzard', 4, 90, 80, 5, 0, 0], ['Chill', 4, 0, 100, 15, 11, 2], ['Pebble', 5, 40, 100, 30, 0, 0],
        ['Rockslide', 5, 70, 90, 12, 0, 0], ['Quake', 5, 95, 75, 4, 0, 0], ['Harden', 5, 0, 100, 20, 8, 2],
        ['Gust', 7, 35, 100, 30, 0, 0], ['Airslash', 7, 60, 95, 18, 0, 0], ['Cyclone', 7, 82, 85, 7, 0, 0],
        ['Gale', 7, 45, 100, 15, 11, 1], ['Shadows', 8, 40, 100, 25, 0, 0], ['Nightfall', 8, 70, 90, 12, 0, 0],
        ['Gloomray', 8, 88, 80, 5, 2, 3], ['Haunt', 8, 50, 95, 15, 7, 0], ['Flash', 9, 40, 100, 25, 0, 0],
        ['Prism', 9, 72, 90, 12, 0, 0], ['Radiance', 9, 92, 80, 5, 0, 0], ['Dazzle', 9, 0, 100, 10, 1, 5],
        ['Venom', 11, 40, 100, 25, 7, 0], ['Toxiccloud', 11, 30, 90, 10, 7, 2], ['Sting', 11, 60, 95, 15, 0, 0],
        ['Wail', 12, 40, 95, 25, 0, 0], ['Soulrend', 12, 78, 90, 8, 0, 0], ['Curse', 12, 0, 90, 10, 2, 3],
        ['Mend', 0, 0, 100, 10, 3, 50], ['Focus', 0, 0, 100, 20, 9, 2], ['Guard', 0, 0, 100, 20, 8, 2],
        ['Haste', 0, 0, 100, 15, 10, 2], ['Screech', 0, 0, 85, 15, 2, 2], ['Mirror', 9, 0, 100, 10, 8, 1], ['Soothe', 12, 0, 100, 10, 3, 35]
    ];
    /* Towns: [id, name (<=13), theme, mapX, mapY, gymType, leader, shop, crestName] */
    D.TOWNS = [
        [1, 'Arbor Hollow', 'town', 20, 74, 1, 1, 1, 'Leaf Crest'],
        [2, 'Emberwick', 'town', 34, 62, 2, 2, 2, 'Cinder Crest'],
        [3, 'Tidefall', 'port', 52, 78, 3, 3, 2, 'Tide Crest'],
        [4, 'Coppervein', 'mine', 44, 44, 5, 4, 3, 'Stone Crest'],
        [5, 'Galecrest', 'cliff', 66, 34, 7, 5, 3, 'Gale Crest'],
        [6, 'Frostmere', 'snow', 78, 58, 4, 6, 4, 'Frost Crest'],
        [7, 'Marshveil', 'swamp', 62, 88, 11, 7, 4, 'Mire Crest'],
        [8, 'Prism Spire', 'league', 88, 82, 9, 8, 5, 'Prism Crest']
    ];
    /* Routes: [id, name, fromTown, toTown, theme, gateId, encounters[[species, minLv, maxLv]...], trainers[id...]] */
    D.ROUTES = [
        [1, 'Route 1 - Fernway', 1, 2, 'meadow', 0, [[12, 3, 5], [10, 3, 5], [25, 4, 6]], [1, 2]],
        [2, 'Route 2 - Cinder Road', 2, 4, 'ash', 0, [[45, 8, 11], [46, 9, 12], [14, 8, 10]], [3, 4]],
        [3, 'Route 3 - Copper Run', 4, 3, 'cave', 0, [[47, 12, 15], [37, 13, 16], [28, 12, 15]], [5, 6]],
        [4, 'Route 4 - Saltwind', 3, 5, 'coast', 1, [[55, 16, 19], [57, 16, 19], [42, 15, 18]], [7, 8]],
        [5, 'Route 5 - Highstep', 5, 6, 'mountain', 0, [[71, 20, 24], [72, 21, 24], [38, 20, 23]], [9, 10]],
        [6, 'Route 6 - Longnight', 6, 7, 'marsh', 2, [[117, 26, 30], [60, 27, 31], [118, 28, 31]], [11, 12]],
        [7, 'Route 7 - Spire Approach', 7, 8, 'spire', 3, [[129, 32, 36], [132, 33, 37], [123, 34, 38]], [13, 14]],
        [8, 'Route 8 - Shellshore', 1, 3, 'beach', 0, [[42, 5, 8], [28, 5, 8], [16, 4, 7]], [15]],
        [9, 'Route 9 - Ashen Pass', 2, 5, 'mountain', 4, [[78, 18, 22], [76, 19, 22], [40, 18, 21]], [16, 17]],
        [10, 'Route 10 - Deepvein', 4, 7, 'cave', 5, [[109, 22, 26], [38, 22, 26], [72, 21, 25]], [18]],
        [11, 'Route 11 - Snowmelt', 6, 8, 'snow', 6, [[139, 30, 34], [74, 30, 34], [90, 29, 33]], [19, 20]],
        [12, 'Route 12 - Cliffwalk', 5, 3, 'cliff', 0, [[111, 18, 22], [60, 19, 23], [49, 18, 21]], [21]],
        [13, 'Route 13 - Sunken Way', 7, 4, 'tunnel', 7, [[43, 28, 32], [117, 28, 32], [118, 29, 33]], [22]],
        [14, 'Route 14 - Victory Road', 8, 1, 'road', 8, [[146, 40, 44], [147, 41, 45], [149, 40, 44]], [23, 24]],
        [15, 'Route 15 - Seahollow', 3, 6, 'sea', 9, [[130, 24, 28], [104, 25, 29], [82, 24, 27]], [25]],
        [16, 'Route 16 - Smuggler Trail', 1, 7, 'forest', 10, [[44, 10, 14], [85, 11, 14], [59, 10, 13]], [26, 27]]
    ];
    /* Hidden areas: [id, name, theme, gateId, encounters, guardianSpecies, lore] */
    D.HIDDEN = [
        [1, 'Sunken Grotto', 'grotto', 9, [[103, 34, 38], [104, 35, 38], [83, 34, 37]], 143, 'The tide goes out twice a year and leaves a door behind it.'],
        [2, 'Ashfall Cavern', 'ashcave', 4, [[77, 26, 30], [129, 27, 30], [70, 26, 29]], 142, 'A mine that closed the day the mountain breathed out.'],
        [3, 'Mirror Lakebed', 'lakebed', 6, [[148, 38, 42], [91, 38, 42], [92, 37, 41]], 148, 'The lake keeps a second sky. Do not look at your own reflection for too long.'],
        [4, 'The Hush', 'hush', 8, [[150, 46, 50], [147, 45, 49], [146, 44, 48]], 150, 'No wind, no water, no birds. The quiet has a floor you can walk on.']
    ];
    /* Gates: [id, name, crestNeeded, flagNeeded, message] - flagNeeded is a story flag id, 0 for none */
    D.GATES = [
        [1, 'Saltwind Gate', 3, 0, 'The gate warden taps your crest case. Three crests and the coast road is yours.'],
        [2, 'Longnight Bog', 5, 0, 'The bog swallows anyone without five crests. The warden is not joking.'],
        [3, 'Spire Stair', 7, 0, 'Seven crests. The stair counts them itself, somehow.'],
        [4, 'Ashen Pass', 0, 14, 'A rockslide covers the pass. The warden says only the Ember Charm keeps the ash off your lungs.'],
        [5, 'Deepvein Door', 4, 0, 'A steel door with four crest-shaped sockets.'],
        [6, 'Snowmelt Toll', 6, 0, 'Six crests, or turn back before the snow turns you.'],
        [7, 'Sunken Way Seal', 3, 18, 'The seal wants three crests and a permit stamped by the Marshveil council.'],
        [8, 'Victory Gate', 8, 0, 'Eight crests. Beyond this, only the League.'],
        [9, 'Seahollow Bell', 0, 13, 'The bell rings under the water. You need the Dive Bell to answer it.'],
        [10, 'Smuggler Trail', 0, 17, 'Brambles grown thick as a wall. Something has to cut them: the Old Sickle.'],
        [11, 'Grotto Door', 0, 13, 'A door of wet stone, only open at low tide. The Dive Bell hums near it.'],
        [12, 'Ashfall Shaft', 0, 14, 'The shaft is hot. The Ember Charm makes it survivable.'],
        [13, 'Lakebed Steps', 0, 15, 'Steps go down into the water and keep going. The Mirror Shard lights them.'],
        [14, 'The Hush Mouth', 8, 16, 'Eight crests and the Hush Key. The opening breathes out cold air that smells of old paper.'],
        [15, 'Hollow Choir Camp', 0, 0, 'The Choir has camped here since the first town went quiet.' ]
    ];
    /* Trainers: [id, name (<=11), class, team[[species, level]...], ai, reward, before, after, bio]
     * The resource wars took every man of fighting age, twice, so every male character in the game is a
     * grandfather or a boy, and most of the roads are walked by women. The bios are editable in the Trainers
     * tab and are what the Towns tab shows beside each leader.
     */
    D.TRAINERS = [
        [1, 'Leader Fern', 'bloom', [[2, 14], [44, 15]], 0, 700,
            'The hedge remembers everyone who walks past. Show me what it remembers about you.',
            'The hedge likes you. That is rarer than it sounds.',
            'Seventy-one. She was the Chorus understudy the year the golden era ended and has pruned Arbor Hollow hedge every morning since, including the mornings the post brought a folded flag.','f'],
        [2, 'Leader Cinder', 'ember', [[5, 17], [32, 18]], 0, 900,
            'Cold hands, cold heart, cold food. None of that here.',
            'Warm enough. Take the Cinder Crest.',
            'A smith daughter who kept the foundry lit after the last apprentice was drafted. She runs the gym out of the old works and refuses to smelt anything a Link Co. robot could stamp instead.','f'],
        [3, 'Leader Marin', 'tide', [[8, 20], [56, 21]], 1, 1200,
            'The tide does not hurry and it always arrives.',
            'You arrived. That is the whole trick.',
            'Harbourmaster at nineteen, the year every captain was called up. She taught herself the tide tables from a water-stained book and has not lost a boat since.','f'],
        [4, 'Leader Flint', 'stone', [[15, 24], [48, 25]], 0, 1600,
            'Everything down here is older than your family name.',
            'Solid. The Stone Crest is yours.',
            'Ninety-one, the oldest leader alive. He was down Deepvein when the war began and came up three days later to a town that had stopped keeping his seat warm.','m'],
        [5, 'Leader Wren', 'gale', [[79, 28], [112, 29]], 1, 2000,
            'Hold your hat. Or do not. I am not your mother.',
            'You kept your feet. Impressive.',
            'A courier who carried the crest circuit letters through the last two years of the war. She knows which passes are open because she is the one who opened them.','f'],
        [6, 'Leader Boreal', 'frost', [[39, 32], [73, 33]], 0, 2400,
            'The snow is honest. It only kills people who lie to it.',
            'You did not lie to it.',
            'The snowmelt warden widow. Her husband went up the pass in the second draft and did not come back; she took the gym because there was nobody left in Frostmere with the patience for it.','f'],
        [7, 'Leader Mire', 'toxic', [[118, 36], [45, 37]], 1, 2800,
            'Everything in the bog is patient. Be patient back.',
            'Patience. Good. Take the Mire Crest.',
            'A bog chemist who stayed when Link Co. bought the peat rights. She can name every plant that grew back after the dredging stopped, and does, at length.','f'],
        [8, 'Champion Lumen', 'gleam', [[147, 44], [144, 45], [146, 46]], 2, 5000,
            'Eight crests and a quiet town behind you. Let us see which one you are.',
            'Then the Spire is yours, and the Hush is not.',
            'Fourteen years old, champion for two of them. Born the year the last draft ended; he has never met a man his father age who was not somebody grandfather.','m'],
        [9, 'Rival Kestrel', 'rival', [[5, 6], [18, 7]], 0, 300,
            'You took the one I wanted. Fine. I will take everything else.',
            'Lucky. That is all that was.',
            'Thirteen and one town ahead of you all year. His father never came back from the second draft. He says Team Warhead is the only outfit still hiring.','m'],
        [10, 'Rival Kestrel', 'rival', [[6, 18], [18, 19]], 1, 900,
            'Still walking? I have been training. Actually training.',
            'You are not bad. Do not let it go to your head.',
            'Thirteen, and still one town ahead. He has started wearing a Warhead pin and pretending it is a joke.','m'],
        [11, 'Rival Kestrel', 'rival', [[6, 34], [30, 35]], 1, 2600,
            'Warhead asked me to join. I said I had better enemies.',
            'Go on then. Finish it.',
            'Thirteen. He has stopped pretending the pin is a joke, and has not taken it off.','m'],
        [12, 'Old Bram', 'hiker', [[14, 6], [23, 6]], 0, 220,
            'These rocks are older than the sea. Do not tell the sea.',
            'Good walk. Good fight.',
            'Eighty-four, walks the pass with a stick and remembers when the road had carts on it.','m'],
        [13, 'Bug Kid Pip', 'bugcatcher', [[20, 7], [21, 8]], 0, 240,
            'I found a bug. It found me back.',
            'My bug says you are okay.',
            'Nine, and the best net in the valley. Knows which hedges survived the ash.','m'],
        [14, 'Angler Sol', 'angler', [[42, 9], [55, 10]], 0, 320,
            'The fish here have opinions about bait.',
            'They have opinions about you now too.',
            'Runs the tide pools her mother fished before the dredgers came. Will not sell a catch to anyone wearing a Link Co. badge.','f'],
        [15, 'Old Rook', 'sailor', [[28, 10], [57, 11]], 0, 360,
            'Been at sea thirty years. The sea has been at me longer.',
            'Ha! Good scrap.',
            'Ninety. The last hand on the last boat that still leaves harbour without a robot crew.','m'],
        [16, 'Scout Vale', 'scout', [[111, 19], [60, 20]], 1, 700,
            'I watch the pass. Nothing gets by. Except you, apparently.',
            'I will write that down.',
            'Watches Ashen Pass for the town council, which is to say she watches it for herself. Keeps a list of every wagon Warhead has taken through.','f'],
        [17, 'Gaffer Gus', 'miner', [[47, 20], [109, 21]], 0, 760,
            'Mind the ceiling. Mind the floor. Mind the middle, too.',
            'You mind well.',
            'Eighty-two, the last man who knows Deepvein lower shafts by heart, and the only one who will still go down them.','m'],
        [18, 'Spelunker Ada', 'spelunker', [[38, 23], [72, 24]], 1, 980,
            'I have been deeper than anyone. It is quiet down there.',
            'Not as quiet as you fight.',
            'Mapping caves nobody has bothered to map since the survey office closed. Finds a lot of old machinery.','f'],
        [19, 'Skier Nils', 'skier', [[74, 31], [90, 32]], 0, 1500,
            'Downhill is easy. It is the stopping that gets people.',
            'You stop well.',
            'Twelve. Fastest thing on the mountain and not allowed past the ropes.','m'],
        [20, 'Warden Ines', 'warden', [[139, 33], [75, 34]], 1, 1700,
            'The snowmelt toll is six crests. You have them. Fight me anyway.',
            'Paid in full.',
            'Keeps the toll and the list of everyone who did not come back down. The list is longer than the toll book.','f'],
        [21, 'Climber Theo', 'climber', [[49, 20], [112, 21]], 0, 800,
            'Every cliff is a staircase with an attitude.',
            'Nice footwork.',
            'Eleven. Climbs everything, has been rescued twice, insists both rescues were misunderstandings.','m'],
        [22, 'Tunnel Rat Mo', 'rat', [[43, 29], [117, 30]], 0, 1200,
            'Down here, everyone is a rat eventually.',
            'Squeak. Good one.',
            'Fourteen, lives under the city and trades in lost things, some of which were not lost.','f'],
        [23, 'Veteran Rosa', 'veteran', [[131, 40], [80, 41]], 1, 2400,
            'Victory Road is a lie. Nobody wins it. They just survive it.',
            'Survived. Well done.',
            'Fought in the last year of the war and does not talk about it. Walks Victory Road every week to make sure it is still only a road.','f'],
        [24, 'Granny Cass', 'veteran', [[123, 41], [126, 42]], 1, 2500,
            'I have been on this road since before you were born.',
            'And you still got past. Huh.',
            'Eighty-eight, and has been on this road since before you were born. Says it the way other people say good morning.','f'],
        [25, 'Pearl Diver Juno', 'diver', [[130, 26], [103, 27]], 0, 1400,
            'The sea keeps everything. It only lends.',
            'It lent you a win.',
            'Dives the flooded mill. Brings up brass fittings, wedding rings and, once, a robot that was still trying to work.','f'],
        [26, 'Smuggler Wix', 'smuggler', [[59, 12], [66, 13]], 0, 500,
            'You did not see me. I am not here. Fight me anyway.',
            'You saw me.',
            'Fifteen, moves medicine past the Warhead checkpoints in a bag lined with monster feed.','f'],
        [27, 'Warhead Acolyte', 'warhead', [[68, 14], [67, 15]], 1, 700,
            'The Hush is not cruel. It is only thorough.',
            'It will be thorough with you too.',
            'Sixteen, recruited off a poster that promised a wage and a future. Still believes both are coming.','m'],
        [28, 'Warhead Cantor', 'warhead', [[65, 30], [64, 31]], 1, 2200,
            'We do not take. We simply stop returning things.',
            'You will return. They always do.',
            'Runs the recruitment office. Never raises her voice, never lies to a child, and has not yet had to.','f'],
        [29, 'Warhead Precentor', 'warhead', [[96, 40], [135, 41]], 2, 3000,
            'Listen. Can you hear the space where a town used to be?',
            'You heard it. Good.',
            'Seventy-nine, one of the engineers who built the first Link Co. line, and the only one still willing to say so out loud.','m'],
        [30, 'Hush Warden', 'warhead', [[150, 48]], 2, 4000,
            'You brought eight crests and a key. You forgot to bring a reason.',
            'Then go. Learn one.',
            'Seventy-nine. The factory night watchman for forty years, and the only man still on the Link Co. payroll book. Has not been paid since the war ended and keeps the lights on anyway, out of habit.','m'],
        [31, 'Townsfolk', 'civilian', [[25, 4]], 0, 100,
            'My monster is shy. It will still fight you.',
            'It says sorry.',
            'A child with a shy monster and strong opinions about robots.','f'],
        [32, 'Rival Kestrel', 'rival', [[6, 46], [30, 47], [123, 48]], 2, 6000,
            'Last time. If you win, I stop following you. If I win, you stop being interesting.',
            'Fine. You are interesting. Go finish it.',
            'Thirteen, one last time. He wants the factory to be someone fault, and has not yet decided whether that is easier or harder than it being nobody.','m'],
    ];
    /* Romance (studio layer). After the player has beaten this many gyms, every NPC of the opposite
     * gender gets a relationship meter; at askAt the player can ask them out. A partner then gives tips
     * and encouragement for the rest of the run. All of it is editable in the Romance tab.
     */
    D.ROMANCE = {
        unlockGyms: 2, max: 100, askAt: 100, onlyOpposite: true,
        talkGain: 6, battleGain: 8, giftGain: 15, giftCost: 200,
        talkLabel: 'Talk', giftLabel: 'Give a gift'
    };
    /* What each NPC says once you are together: [id, something about their life, a tip, encouragement].
     * The meter only fills for NPCs of the opposite gender to the player. */
    D.PARTNER_LINES = [
        [1, 'She leaves the hedge gate unlocked now, and a cutting on the step for you every morning.',
            'The hedge can tell when a monster is unhappy. So can I. Feed it before you fight.',
            'You walk like someone the hedge likes. Keep walking.'],
        [2, 'She has started making two cups of tea and pretending the second one is for the forge.',
            'Ember melts Frost, but a Stone wall will outlast you. Carry something that hits Stone.',
            'The forge is still lit. So are you.'],
        [3, 'She writes tomorrow\u2019s tide times on the back of your crest case, in pencil, so you can rub them out.',
            'The tide beats Ember and Stone. Nothing beats the tide except a patient Bloom.',
            'Every boat comes back. Yours will.'],
        [4, 'He gives you the good lamp, the one with the brass shutter, and does not say why.',
            'Stone shrugs off Gale completely. If a bird is giving you trouble, bring Ember.',
            'Ninety-one years and the mountain still answers. So will you.'],
        [5, 'She flies your letters now, and adds one of her own to the bundle, unsigned.',
            'Gale carries you over Stone if you are quick. It is the slow fights that cost you.',
            'Hold your hat. You will land it.'],
        [6, 'She lets you warm your hands at the warden\u2019s stove and pretends not to watch.',
            'Frost cuts through Bloom and Gale. Nothing cuts through Ember, so keep a fire move.',
            'The snow is honest. So are you.'],
        [7, 'She names a bog plant after you, then denies it when you ask.',
            'Toxic eats Bloom and Gloom, and Stone simply ignores it. Learn which wall to walk around.',
            'The bog grows back. So do you.'],
        [8, 'He saves you the seat by the Spire window, and the whole League pretends not to notice.',
            'Gleam blinds Gloom, and Gloom blinds Gleam back. The mirror is the whole fight.',
            'Eight crests and a quiet town behind you. You are doing it right.'],
        [9, 'He stops one town ahead and waits, which for him is the same as saying it.',
            'Your rival hits hard and thinks harder. Hit the thing he is protecting, not him.',
            'You are still interesting. Do not stop.'],
        [10, 'He has stopped wearing the pin around you, and has not explained that either.',
            'A trainer with two monsters leads with the weak one. Break it and the rest is one fight.',
            'You are not bad. You never were.'],
        [11, 'He asks whether you would still like him if the factory were nobody\u2019s fault.',
            'Their teams are built in pairs. Break the first fast and the second arrives tired.',
            'Go on then. Finish it.'],
        [12, 'He waits at the pass with two sticks now, one for you.',
            'The pass is longer than it looks. Two heals, not one.',
            'Good walk, good fight, good company.'],
        [13, 'He gives you his second-best net and watches your face while you take it.',
            'Bug monsters are fast and breakable. Hit first.',
            'My bug says you are okay. My bug is never wrong.'],
        [14, 'She keeps the biggest catch for you and tells the others it was undersized.',
            'The tide pools refill. So does your party. Rest before the next road.',
            'The fish have opinions about you. Good ones.'],
        [15, 'He ties you a knot every sailor should know and cannot remember its name.',
            'A sailor\u2019s rule: never sail with an empty PP bar.',
            'Thirty years at sea. You will outlast it.'],
        [16, 'She writes your name in the pass ledger in the column she keeps for people she expects back.',
            'Watch the road before you walk it. Warhead moves at night.',
            'Nothing gets past. Including you.'],
        [17, 'He draws you the lower shafts from memory and marks the timbers that still hold.',
            'Down there you get one wall and one lamp. Spend them well.',
            'Mind the ceiling. You mind well.'],
        [18, 'She brings you a shard of something old and will not say what it is until you guess.',
            'Caves are where the rare ones live. Bring balls, not just heals.',
            'Deeper is quieter. You are not alone down there.'],
        [19, 'He races you to the bottom of the slope and lets you win, badly.',
            'Downhill is easy. Stopping is the trick. Save a switch.',
            'You stop well.'],
        [20, 'She crosses one name off the list of people who did not come back, and will not say whose.',
            'The toll is six crests. The mountain does not care how many you have.',
            'Come back down. That is all I ask.'],
        [21, 'He shows you the ledge he fell off, proudly, twice.',
            'Every cliff is a staircase. Take the stairs.',
            'Nice footwork.'],
        [22, 'She gives you a key that does not fit anything yet.',
            'Down here everyone is a rat. Rats share.',
            'Squeak. Good one.'],
        [23, 'She walks the road with you as far as the first bend, then watches until you are small.',
            'Victory Road is only a road. Do not let it be more.',
            'Survived. Well done.'],
        [24, 'She says the road was worse when she was your age, and means it kindly.',
            'Old roads have old tricks. Heal before the last stretch.',
            'You got past. Huh.'],
        [25, 'She brings you a brass fitting from the drowned mill and calls it good luck, which it is not.',
            'The sea keeps everything. Do not give it your last monster.',
            'It only lends. Get it back.'],
        [26, 'She shows you the false bottom of the bag and says nothing, which is a gift.',
            'Checkpoints do not look in the feed bag. Neither should you.',
            'You saw me. That is fine.'],
        [27, 'He asks whether the wage slip is real. You are the only person he asks.',
            'Warhead fights in pairs. Break the first one fast.',
            'The Hush is thorough. So are you.'],
        [28, 'She does not soften. She simply stops lying to you, which is worse and better.',
            'Their recruiters promise a future. Bring your own.',
            'You will return. They always do.'],
        [29, 'He tells you what the factory looked like before the war, and then cannot stop.',
            'The old engineer left a manual in the works. Read what he built.',
            'You heard it. Good.'],
        [30, 'He leaves the light on at the gate for you, the way he has for forty years for nobody.',
            'The factory has one door that still locks. Remember which.',
            'Bring a reason. Bring it anyway.'],
        [31, 'The child draws you into the family portrait and gives you the best crayon.',
            'Shy monsters grow brave. Give it time.',
            'It says sorry. It likes you.'],
        [32, 'He gives you the pin. Just the pin, no speech.',
            'Last time: hit the thing he is protecting.',
            'You are interesting. Go finish it.']
    ];
    /* Items: [id, name (<=7), kind, price, effect, amount]
     * kind 0 ball, 1 heal, 2 key, 3 revive, 4 repel. effect: ball = catch bonus %, heal = HP, revive = HP fraction */
    D.ITEMS = [
        [1, 'Ball', 0, 200, 100, 0], [2, 'GreatBall', 0, 600, 160, 0], [3, 'HushBall', 0, 1200, 230, 0],
        [4, 'CrestBall', 0, 3000, 320, 0], [5, 'Tonic', 1, 300, 20, 0], [6, 'Elixir', 1, 700, 50, 0],
        [7, 'Fullmend', 1, 2500, 200, 0], [8, 'Revive', 3, 1500, 0, 50], [9, 'Repel', 4, 350, 0, 100],
        [10, 'Crest Case', 2, 0, 0, 0], [11, 'Dex', 2, 0, 0, 0], [12, 'Town Map', 2, 0, 0, 0],
        [13, 'Dive Bell', 2, 0, 0, 0], [14, 'Ember Charm', 2, 0, 0, 0], [15, 'Mirror Shard', 2, 0, 0, 0],
        [16, 'Hush Key', 2, 0, 0, 0], [17, 'Old Sickle', 2, 0, 0, 0], [18, 'Marsh Permit', 2, 0, 0, 0],
        [19, 'Fern Tea', 1, 150, 12, 0], [20, 'Salt Loaf', 1, 200, 15, 0], [21, 'Moth Dust', 4, 500, 0, 150],
        [22, 'Cinder Pin', 2, 0, 0, 0], [23, 'Tide Chime', 2, 0, 0, 0], [24, 'Rime Feather', 2, 0, 0, 0]
    ];
    /* ------------------------------------------------------------------ TMs
     * [id, name, moveId, source, where, price, reusable]
     * source 'gym' means the leader whose id is in `where` hands it over when you win; 'route' is a machine
     * lying on that road; 'shop' is sold in the town whose id is in `where`. Moves are ids into D.MOVES.
     */
    D.TMS = [
        [1, 'TM Bloom', 9, 'gym', 1, 0, 1],
        [2, 'TM Ember', 15, 'gym', 2, 0, 1],
        [3, 'TM Tide', 19, 'gym', 3, 0, 1],
        [4, 'TM Stone', 32, 'gym', 4, 0, 1],
        [5, 'TM Gale', 36, 'gym', 5, 0, 1],
        [6, 'TM Frost', 28, 'gym', 6, 0, 1],
        [7, 'TM Toxic', 47, 'gym', 7, 0, 1],
        [8, 'TM Gleam', 44, 'gym', 8, 0, 1],
        [9, 'TM Thunder', 24, 'route', 9, 0, 1],
        [10, 'TM Shadow', 40, 'route', 10, 0, 1],
        [11, 'TM Spirit', 50, 'route', 13, 0, 1],
        [12, 'TM Beast', 6, 'route', 2, 0, 1],
        [13, 'TM Mind', 57, 'shop', 8, 2600, 1],
        [14, 'TM Body', 53, 'shop', 2, 1400, 1]
    ];
    /* the world the story happens in: a golden age, the war that ended it, and who is left */
    D.WORLD_LORE = [
        { id: 1, title: 'Before the war', text: 'The Hollow Chorus toured eight towns and every hedge along the way. There was work in the mines and the ports, mills on the rivers, and a train that ran on time. People call it the golden era. Nobody who remembers it agrees on when it ended.' },
        { id: 2, title: 'The resource wars', text: 'A decade of it. First the ore ran thin, then the rivers, then the patience. The draft took every man between seventeen and forty-five, twice. The towns kept their names and lost their sons. The crest circuit was invented so the children would have something to walk.' },
        { id: 3, title: 'Who is left', text: 'The only men in the towns are grandfathers and boys. Women run the shops, the gyms, the council and the roads. Nobody says this out loud. Every child old enough to carry a ball has been told, once, on which stretch of the road their father is buried.' },
        { id: 4, title: 'Link Co.', text: 'Team Warhead built a factory the size of a town and filled it with machines that could mine, smelt, haul and fight. The machines were cheap. The machines were very good. Within six years the mills were empty and the ports were quiet, and the only thing the towns manufactured was grief.' },
        { id: 5, title: 'Team Warhead', text: 'They do not rob anyone. They collect: old machines, old permits, old people who still remember how to run a mill. Their recruiters are polite and their robots are everywhere. Everyone agrees they are the reason the work is gone. Nobody can prove the war was theirs, and that is not the same as saying it was not.' },
        { id: 6, title: 'The Hush', text: 'When a town stops answering, the quiet it leaves behind does not blow away. The old people call that quiet the Hush and will not say more. It has been growing under the Link Co. factory since the last year of the war, and it has started to look like something.' },
    ];
    /* the shape of a new project: everything the editor edits lives under P.mon */
    D.STORY = [
        { id: 1, flag: 0, kind: 'intro', text: 'Arbor Hollow. You are fourteen and late. The hedge has been humming all morning, the way your grandmother says it hummed before the war.' },
        { id: 2, flag: 1, kind: 'start', text: 'The Warden is eighty and hands you a Budhare, a Crest Case and the worst map anyone has drawn. Eight towns. Eight crests. Everyone your father age is a name on the memorial and every road needs walking.' },
        { id: 3, flag: 2, kind: 'crest', text: 'The Ashfall road is choked with rock and ash. Past it, Leader Cinder has kept a foundry burning for nine years with no apprentices left to teach.' },
        { id: 4, flag: 3, kind: 'crest', text: 'The tide pulls back farther than it should. There is a door in the wet stone, and under the water a bell the drowned mill used to ring at shift change.' },
        { id: 5, flag: 4, kind: 'villain', text: 'Team Warhead does not rob anyone. Their trucks take the old machines out of the towns, and their recruiters hand children a wage slip and a promise, and the towns get quieter either way.' },
        { id: 6, flag: 5, kind: 'crest', text: 'Deepvein is closed. Warhead opened it and did not close it again. Gaffer Gus, eighty-two, is the only man left who knows the lower shafts and he will not go down alone.' },
        { id: 7, flag: 6, kind: 'rival', text: 'Kestrel has been one town ahead of you all year, and now he wears a Warhead pin. His father never came back from the second draft. He says it is the only outfit still hiring.' },
        { id: 8, flag: 7, kind: 'villain', text: 'The Hush is not a monster. It is the quiet left behind when a whole town stopped answering, and it has been growing a body in the shadow of the Link Co. factory ever since the war ended.' },
        { id: 9, flag: 8, kind: 'league', text: 'Eight crests. The Spire opens its doors and the Champion is fourteen, and has never met a man his father age who was not somebody grandfather.' },
        { id: 10, flag: 9, kind: 'clear', text: 'The Hush goes quiet for the first time in nine years, and the Link Co. line stops. In the morning, three towns open their mills for the first time since the war, badly and by hand.' },
        { id: 11, flag: 10, kind: 'postgame', text: 'Post-game: the grotto, the shaft, the lakebed and the Hush stay open. Warhead salvage crews are stripping the factory. Somewhere in the lake, something with one eye is waiting to be asked.' },
        { id: 12, flag: 11, kind: 'legend', text: 'It fell a long way to be here. It has not decided what to become. It looks at you as if you might know, and you are fourteen, and you do not.' }
    ];
    D.DEFAULT = {
        title: 'Hollow Chorus', author: 'Notareal', player: 'Wren', gender: 'f', startTown: 1, dexGoal: 151,
        money: 500, rival: 'Kestrel', villain: 'Team Warhead',
        intro: 'Arbor Hollow. You are fourteen and late. The hedge has been humming all morning, the way your grandmother says it hummed before the war.',
        blurb: 'A monster-collection RPG in the years after the resource wars: eight towns, sixteen roads, four places nobody maps, and 151 things that live in them. The only men left are grandfathers and boys. The work went to Link Co. robots. The crest circuit is what is left of the golden era.'
    };
    /* one field note per species, drawn from the cryptid written in its row's last column.
     * These are the dex entries every build that has room for text carries, and every one of them is
     * editable in the studio's Monsters tab. */
    D.LORE = {
        'Budhare': 'Caught young, it grows antlers in spring. The horns come up soft and mossy and the hedgerows lean toward it.',
        'Jackalop': 'A Budhare that survived its first winter. It boxes with its horns and never loses the same fight twice.',
        'Thornlope': 'Old jackalopes grow horns of black thorn. The thicket it sleeps in is where the last one was shot.',
        'Emberit': 'A salamander the colour of banked coal. It sleeps in cold hearths and wakes when someone is lonely.',
        'Salamox': 'The old books say it is born in fire and cannot be burned. The old books have never met one that was tired.',
        'Pyrander': 'It walks the ash roads on four patient legs and leaves a line of warm footprints that never cool.',
        'Nesslet': 'A lake serpent the length of a boot. It surfaces where the water is deepest and looks offended when you notice.',
        'Ogopogo': 'Two humps, one temper. It follows the fishing boats for scraps and has never once been caught on film.',
        'Leviath': 'The lakebed door opens on water with no bottom, and something down there answers the drowned shift bell.',
        'Batpuff': 'A puffball with a bat\u2019s face. It sleeps in the loft and drops on shoulders to steal warmth.',
        'Chupit': 'The towns blame it for every dry goat in the county. It drinks dew off fence posts and is never seen.',
        'Kitsunet': 'A fox kit with a second tail coming through. It follows travellers and forgets to hide, badly.',
        'Ninetail': 'Nine tails, one for every lie it has been told. The tips glow when it hears a true thing.',
        'Hodlit': 'A stone pup with a spine of slate. It chews the corners of buildings and spits the grit out later.',
        'Hodag': 'Seven horns, a spiked back and a laugh like a saw. The lumber camps invented it. It did not stay invented.',
        'Kapplet': 'A pond creature with a saucer of water on its head. Bow to it and it bows back, and loses its strength.',
        'Arcworm': 'A blind worm that hunts by voltage. It knocks on pipes and listens for the answering hum.',
        'Voltworm': 'Do not stand on the sand after a storm. The worm beneath it is still deciding what to bite.',
        'Mosslet': 'A ball of moss that walks slowly toward whoever is sitting still. It means well.',
        'Mothgrub': 'A grub with a red eye-spot on its back. It turns to watch you, which a grub should not be able to do.',
        'Mothrake': 'Wings as wide as a door and eyes that are always red. It stands on the reservoir fence and hums one note.',
        'Owlpip': 'A round owl with no neck. It repeats your last word in your own voice, a second too late.',
        'Mudlurk': 'It comes out of the swamp on three-toed feet and leaves a trail that stops at the water.',
        'Ropen': 'A flier with a light on its back. The light is not for seeing. Whatever it is for, it is not for seeing.',
        'Braypup': 'It walks the county road on two legs when it thinks nobody is out. Look again and it is a dog.',
        'Twigman': 'A walking bundle of branches. Camps that cut too much timber find one sitting in the fire circle.',
        'Skyjelly': 'A drifting thing with no bones. You know it by the shadow it drags across the road.',
        'Shelldra': 'A plated serpent that hauls itself onto the rocks to sun. The plates are the size of roof tiles.',
        'Kraklet': 'A squid the size of a fist with a beak too big for its body. It is very proud of the beak.',
        'Krakon': 'Its arms are longer than the boat. The harbour has a rule about not discussing what took the nets.',
        'Waxling': 'A candle that learned to walk. Its flame leans toward whoever is lying.',
        'Waxwretch': 'What a candle becomes after a long winter indoors. It carries its own draught and hates a closed door.',
        'Duskcat': 'A big cat the colour of the hour before dark. Farmers report it. Photographs do not.',
        'Goblinet': 'Something lidded that moves when the room is empty. It was a jar. Now it has opinions.',
        'Wispuff': 'A puff of cold light that follows the marsh gas home. It is warm to the touch and smells of rain.',
        'Squonkle': 'It weeps when cornered and dissolves into a puddle of honest tears. It comes back when it rains.',
        'Gritter': 'A beetle with a spiked tail it drags behind. It buries itself in ash and waits for footsteps.',
        'Yetipup': 'A white cub with feet too big for it. It steals boots, one at a time, and keeps them somewhere high.',
        'Yetijaw': 'The snow above the pass is marked with prints the length of a man. The mouth that made them is unfilmed.',
        'Glowmite': 'A mite that lights up to talk to other mites and to nothing else, which is why the field looks inhabited.',
        'Skyfish': 'A rod of light that crosses the sky too fast for the eye. Cameras catch it; witnesses are told they saw a bird.',
        'Puddlehop': 'A frog with a coat on. It waits by the puddles for rain and watches the road for headlights.',
        'Reedle': 'A reed-dwelling insect that throws sticks at anything near the nest. It has excellent aim.',
        'Bramblew': 'A briar that learned to stand up. It leans out of hedges and waits for something thicker than itself.',
        'Scorchit': 'A small bird that nests in chimneys and sets nothing on fire, though the sweep disagrees.',
        'Ashling': 'It rises from the ash pans at dawn and drifts with the smoke. It is warm as long as it is looked at.',
        'Cobblet': 'A paving stone that rolls uphill. Nobody in the county has caught one mid-roll.',
        'Quarrel': 'A gargoyle that was never carved, only grown. It crouches on the same wall every winter, heavier.',
        'Mistral': 'A flier with fur instead of feathers. It hunts the cold air over the ridge and sounds like a creaking rope.',
        'Gloomcap': 'A mushroom with a small careful face. The ring it grows in is where a house used to be.',
        'Sporeling': 'It wanders at dusk on a hundred small feet. Breathe the dust and dream of a town you have never seen.',
        'Toxibloom': 'The flower is beautiful and the roots go down into whatever the factory buried. Do not pick it.',
        'Snapvine': 'A serpent that grew bark. It lies along the fence line and lets the birds land on it.',
        'Cindermaw': 'A coal-serpent that dozes in the slag heaps. When the heap moves, the heap is hungry.',
        'Tideling': 'A pony made of pond water. It lets children ride it and always stops at the edge of the deep part.',
        'Coralfin': 'It grows a reef on its back and carries the reef from coast to coast, slowly, on purpose.',
        'Kelpcurl': 'A knot of kelp that swims. It tangles boats for fun and untangles them when it gets bored.',
        'Skitter': 'A flat, hard-shelled thing the size of a plate with too many joints. It stands in the shape of a door.',
        'Widoweb': 'A web the size of a barn door, and a spinner that came down off the ridge to make it.',
        'Nightjar': 'A bird that hunts by sound and flies without any. It follows the last wagon home.',
        'Mournbell': 'It rings once for every name the Hush has taken. Nobody has counted them all.',
        'Tombstone': 'A gravestone that stands up and walks the rows at night. It is looking for its own name.',
        'Ghastrel': 'A shape that borrows the coat of whoever died in it. It is polite, and it does not stop wearing the coat.',
        'Hollowmaw': 'The dog that walks the county road when the road is empty. It has never bitten anyone not already running.',
        'Grinling': 'It has too many teeth and knows it. It smiles wider when you look away.',
        'Palechoir': 'A hymn with no singers. Standing near it, you remember a song you never learned.',
        'Choirling': 'A small pale thing that hums in the chimney. It is a comfort until it keeps time with the factory.',
        'Hushpaw': 'It walks without sound on purpose. The quiet is a courtesy, not a threat.',
        'Dreadmoth': 'It came in with the ashfall the year the mill shut. It sits on the school wall and opens and closes.',
        'Emberveil': 'A masked thing of heat and paper. It stands at the edge of burning fields and counts the sparks.',
        'Tidewisp': 'A pale figure in the shallows that never quite comes ashore. It waits for a boat that sank years ago.',
        'Glaceling': 'A snow snake that coils in drainpipes and freezes them. It moves house when the thaw comes.',
        'Bergjaw': 'The ice above the pass has a jaw in it. The men who cut the road never came back to check.',
        'Snowmoth': 'It comes down out of the white weather in ones and twos. Its wings are the only warm thing in the valley.',
        'Hailfling': 'A small whistling thing that rides the hail. When the kettle sings too long, one is coming.',
        'Cinderfly': 'It glows over the ash flats and always flies in a straight line, which is how you know it is not a firefly.',
        'Magmoth': 'It hatched in the slag and has been drying its wings ever since. They are not wet with water.',
        'Sparkit': 'A leaping thing with too much voltage and no sense. It starts at its own reflection and finishes the fight.',
        'Voltane': 'The storm that walks. It stands in open fields during thunder and the lightning chooses it every time.',
        'Staticat': 'A cat with a club on the end of its tail. It knocks on doors at night and waits to see who is brave.',
        'Mudmaw': 'A river beast that blocks the water with its back. When the level drops, the town knows it is upstream.',
        'Reefguard': 'A guardian of the reef with a mane of stone. Fishermen leave it the first catch and it leaves the boats alone.',
        'Driftkelp': 'A raft of weed with a mind in it. It drifts up the estuary and remembers every drowned thing it passes.',
        'Petalix': 'A ring of flowers that closes in the evening. Step inside and the ring will not open until morning.',
        'Sunbloom': 'It only opens in full sun. The petals are warm and the bees will not go near it, which tells you something.',
        'Thistle': 'A walking thistle with a temper. It rolls into the path and dares you to keep walking.',
        'Barkhide': 'The bark on its back has rings you can count. The oldest in the county are older than the towns.',
        'Rootgrasp': 'It waits under the leaf litter with only the root-fingers showing. It grabs ankles, then apologises with moss.',
        'Rimemourn': 'A pale woman-shaped thing at the treeline in the snow. She is not lost. She waits for someone to be lost.',
        'Shiverlet': 'A small cold lump that crawls into sleeping bags. It means to share warmth and has none to share.',
        'Glasswing': 'Its wings are clear enough to see the road through. The light on them is the only part really there.',
        'Prismite': 'A crystal with a face inside. It answers questions with the light it throws on the wall.',
        'Shardling': 'A thin thing of pale stone and long fingers. It stands at the end of the lane and does not come closer.',
        'Crystalis': 'It grew around the memory of a house. The windows are real glass and the door does not open.',
        'Voidling': 'A pale shape that walks on legs it keeps hidden. It crosses the field at night, upright, and never arrives.',
        'Nullmaw': 'The hole in the world\u2019s coat. It is shaped like a mouth and it eats the sound first.',
        'Echolet': 'A small wailing thing that lives in drains. It learns one word a year and uses it all year.',
        'Resonant': 'A voice with a body of glass. It sings the mill songs back at the mill, and the mill answers.',
        'Dreamer': 'It eats nightmares and leaves the good ones. It sleeps in the rafters and is always very full.',
        'Dreadlurk': 'It has been at the edge of every photograph taken here since the war. It is patient and it is close.',
        'Shadekin': 'A person-shaped absence. It stands in doorways and is gone when the light is turned on.',
        'Umbrafang': 'The black dog of the crossroads. To see it is luck; to be seen by it is a different arrangement.',
        'Glimfin': 'A fish with a lamp. It swims up the flooded shafts and lights the way for nobody in particular.',
        'Aurafin': 'The lamp on its head is the only light in the deep lake. It is not an invitation.',
        'Steamlet': 'A small kettle-shaped thing that whistles at the back door until it is let in.',
        'Boilback': 'It sleeps in the hot springs and keeps them hot. The town\u2019s laundry has never once frozen.',
        'Sandskip': 'A tripod on stilts that crosses the dunes in three strides. Its tracks are never there in the morning.',
        'Duneshell': 'Something under the sand that follows the sound of footsteps. It is not fast. It does not need to be.',
        'Cactling': 'A cactus with a taste for boots. It is not a plant and not an animal and it is very thirsty.',
        'Barbcrown': 'A barrel cactus that walks at night wearing its spines like a crown. It leaves the husks behind.',
        'Gustling': 'A bird that flies upside down to keep the rain out of its eyes. Always confused, always cheerful.',
        'Skyrend': 'The storm bird. It rides the front of the thunder and lands only to tear the roof off something.',
        'Cloudpuff': 'A handful of cloud with a face. It rains on the same person all day, on purpose.',
        'Stormherd': 'The horses that run in the front of the storm. You hear them before the thunder and they are gone by the rain.',
        'Barkling': 'A splinter of living wood. It grows a ring a year and holds it up like a badge.',
        'Elderbark': 'Villagers leave letters in its hollows. Sometimes it answers.',
        'Boglet': 'A mud creature that sits in the bog with only its eyes above water. The eyes are the polite part.',
        'Mirefang': 'The bog has a river in it that eats. The old survey maps mark it as a channel, which it is not.',
        'Fenlight': 'A light over the bog that leads kindly and then not kindly. It burns cold and it does not go out.',
        'Miasma': 'It smells like the inside of a struck match, and the town has learned to open windows when it passes.',
        'Chimelet': 'A small bell that rings when someone is about to be talked about. It is very busy in this town.',
        'Bellghast': 'The bell in the drowned mill rings at shift change. The mill has not had a bell for nine years.',
        'Feardrake': 'What the factory makes when it dreams. Wings, a long face, and a mouth that goes back further than it should.',
        'Sunscale': 'A feathered serpent that suns itself on the reservoir wall. The feathers are warm and the eyes are not.',
        'Moonpelt': 'A hare the size of a dog that comes out only at full moon. It keeps the road clear of what should not be on it.',
        'Dawnhorn': 'The horned thing that comes off the mountain at first light to drink. Nobody awake has ever seen it.',
        'Duskhorn': 'A small antlered creature with wings it does not need. It nests in chimneys and moults an antler each autumn.',
        'Emberling': 'A coal with legs. It rolls into the grate at night and is warm by morning.',
        'Coalfang': 'A hound made of banked fire. It lies by the forge and the smith has stopped asking where it came from.',
        'Tidalisk': 'A long-backed sea beast that surfaces off the point each autumn. The fleet keeps a schedule around it.',
        'Abyssfang': 'The lakebed door has a keeper. It has been down there since the water came in and it is not pleased to be awake.',
        'Glimbug': 'A beetle with a lamp on its back. It lands on windows and reads over your shoulder.',
        'Lumenmoth': 'A moth the size of a hand that comes to the brightest window in town. It has done this for nine years.',
        'Hushling': 'A small quiet thing that follows people who are grieving. It does not help. It stays.',
        'Whisper': 'It tells you what the town is saying about you. It is always accurate and never kind.',
        'Screamlet': 'A small pale thing that screams when the factory line runs. Everyone has stopped noticing.',
        'Rattlejaw': 'A skeleton that walks the old quarry road. It carries its own jaw and is very proud of the noise.',
        'Cryptclaw': 'Something with long arms that has been living under the cemetery since the second draft.',
        'Palewing': 'A pale owl the size of a child. It sits in the church tower and keeps the same hours as the Hush.',
        'Rimecrown': 'The winter king of the pass. Its crown of ice grows a year for every name it remembers.',
        'Oldgrowth': 'The forest\u2019s oldest argument. Twelve feet of bark and temper, seen by three generations and photographed by none.',
        'Cindrex': 'It burns and is not consumed. It came out of the foundry the year it closed and has not stopped burning.',
        'Abyssal': 'The thing the lake was built over. It is longer than the lake and it has been very patient.',
        'Skystorm': 'The storm has a body. It walks in front of the thunder and everything with a roof locks it.',
        'Stonewomb': 'It grew around the old quarry machinery and wears it as a shell. When it moves, metal moves.',
        'Cantorel': 'A choir of pale things that sing for the dead. When they finish they start again, because there is no end to the names.',
        'Gloamking': 'The first thing that was ever afraid of the dark. It has been afraid ever since.',
        'Mirrorlit': 'It stands in glass and copies what it sees, one second late and one detail wrong.',
        'Ashenpil': 'The grey man of the high ridge. Seen in bad weather, always uphill, always the same distance away.',
        'The Hush': 'Not a monster. A silence that grew a body so it could follow people home.',
        'Starborn': 'It fell a long way to be here and has not decided what to become.'
    };
    /* ------------------------------------------------------------------ battle layer (Pokemon rules)
     * The collection genre's other half. Everything here is ordinary data and every number is editable in
     * the studio's Battle rules tab: the type chart is a real matrix (attacker row x defender type), so a
     * dual-typed defender reads two rows, and a move's category decides whether it uses Attack/Defence or
     * Sp.Atk/Sp.Def. The studio plays these rules; the cartridge engines keep their own simpler wheel until
     * mon.c is extended (see docs/MONSTER_RPG_REFERENCE.md).
     */
    D.BATTLE = {
        crit: 0.0625, critMul: 1.5, stab: 1.5, rollLow: 0.85, rollHigh: 1,
        burnMul: 0.5, paraSpeed: 0.5, paraSkip: 0.25, sleepMin: 1, sleepMax: 3, freezeThaw: 0.2,
        poisonTurn: 0.125, burnTurn: 0.0625, maxMoves: 4, expBase: 7, expTrainer: 12, levelCost: 24,
        natureUp: 1.1, natureDown: 0.9, escapeBase: 0.35, wildLevelVar: 2, berryAt: 0.25
    };
    /* 13 x 13: row = the move's type, column = one of the defender's types. 2 = weak to it, 0.5 = resists,
       0 = immune, 1 = normal. A dual-typed defender multiplies its two columns (so 2 x 0.5 = 1). */
    D.TYPECHART = [
        [1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1],
        [1, 1, 0.5, 2, 1, 2, 1, 0.5, 1, 1, 1, 0.5, 1],
        [1, 2, 1, 0.5, 2, 0.5, 1, 1, 1, 1, 1, 1, 0.5],
        [1, 0.5, 2, 0.5, 1, 2, 1, 1, 1, 1, 1, 1, 1],
        [1, 2, 0.5, 0.5, 0.5, 2, 1, 2, 1, 1, 1, 1, 1],
        [1, 0.5, 2, 1, 1, 1, 2, 0, 1, 1, 0.5, 0.5, 1],
        [1, 0.5, 1, 2, 1, 0, 0.5, 2, 1, 1, 1, 1, 1],
        [1, 2, 1, 1, 0.5, 0.5, 0.5, 1, 1, 1, 2, 2, 1],
        [1, 1, 1, 1, 1, 1, 0.5, 1, 1, 2, 0.5, 0.5, 2],
        [1, 1, 1, 1, 1, 1, 1, 1, 0, 0.5, 2, 2, 0.5],
        [1, 1, 1, 1, 2, 2, 1, 0.5, 0, 1, 1, 0.5, 1],
        [1, 2, 1, 1, 1, 0, 1, 1, 0.5, 2, 1, 0.5, 0.5],
        [1, 1, 0.5, 1, 1, 1, 1, 1, 2, 0.5, 2, 1, 0.5]
    ];
    /* [id, name, raised stat, lowered stat] - a nature lifts one stat 10% and drops another */
    D.NATURES = [
        [1, 'Hardy', '', ''], [2, 'Lonely', 'atk', 'def'], [3, 'Brave', 'atk', 'spe'],
        [4, 'Bold', 'def', 'atk'], [5, 'Relaxed', 'def', 'spe'], [6, 'Modest', 'spa', 'atk'],
        [7, 'Mild', 'spa', 'def'], [8, 'Calm', 'sdef', 'atk'], [9, 'Gentle', 'sdef', 'def'],
        [10, 'Timid', 'spe', 'atk'], [11, 'Hasty', 'spe', 'def'], [12, 'Naive', 'spe', 'sdef']
    ];
    /* [id, name, kind, amount] - a kind the engine understands; amount is the size of the effect */
    D.ABILITIES = [
        [0, 'None', 'none', 0],
        [1, 'Thick Hide', 'thick', 10], [2, 'Overgrow', 'overgrow', 50], [3, 'Blaze', 'blaze', 50],
        [4, 'Torrent', 'torrent', 50], [5, 'Sturdy', 'sturdy', 1], [6, 'Swift', 'swift', 20],
        [7, 'Poison Touch', 'poison', 20], [8, 'Regenerator', 'regen', 12]
    ];
    /* [id, name, kind, amount] - held items */
    D.HELD = [
        [0, 'Nothing', 'none', 0], [1, 'Leftovers', 'leftovers', 6], [2, 'Oran Berry', 'berry', 33],
        [3, 'Power Band', 'band', 10], [4, 'Speed Scarf', 'scarf', 10], [5, 'Amulet Coin', 'amulet', 100]
    ];
    /* the ability a species starts with, picked by its first type (all editable per species) */
    D.ABILITY_BY_TYPE = [0, 2, 3, 4, 1, 5, 6, 6, 7, 1, 0, 7, 8];
    /* the types that read as special attacks; the rest are physical */
    D.SPECIAL_TYPES = [1, 2, 3, 4, 6, 8, 9, 12];
    /* ------------------------------------------------------------------ PC storage (the box screen)
     * The collection lives in boxes once the party is full. Sizes and names are data, so a user can run a
     * 14 x 30 modern PC or a single small box without touching code. Contents are run state (run.pc).
     */
    D.PC = {
        boxes: 14, slots: 30, autoSort: 'dex',
        names: ['Hollow Shelf', 'Wet Stones', 'Dry Season', 'Chorus Row', 'Ledger Hall', 'Glass Case',
            'Old Barn', 'Tide Rack', 'Ash Drawer', 'Moth Box', 'Crest Vault', 'Long Room',
            'Quiet Shelf', 'The Hush']
    };
    /* ------------------------------------------------------------------ weather
     * Weather is a data row: which types it strengthens and weakens, how much it chips per turn, how it
     * touches accuracy, catching and the wild encounter rate. A route picks one (Routes tab) and a battle
     * started on that route runs under it for P.mon.weather.turns turns.
     */
    D.WEATHER = [
        { id: 0, key: 'clear', name: 'Clear', colour: '#7fc9ff', boosts: [], weakens: [], boostMul: 1.5, weakenMul: 0.67, chip: 0, chipSafe: [], accMul: 1, catchMul: 1, encMul: 1, note: 'A good day to walk.' },
        { id: 1, key: 'rain', name: 'Rain', colour: '#4f8fd8', boosts: [3], weakens: [2], boostMul: 1.5, weakenMul: 0.67, chip: 0, chipSafe: [], accMul: 0.95, catchMul: 1, encMul: 1.15, note: 'Tide moves hit harder and Ember moves fizzle.' },
        { id: 2, key: 'sun', name: 'Harsh sun', colour: '#f0a23a', boosts: [2], weakens: [3], boostMul: 1.5, weakenMul: 0.67, chip: 0, chipSafe: [], accMul: 1, catchMul: 1, encMul: 0.9, note: 'Ember moves blaze and Tide moves dry up.' },
        { id: 3, key: 'sand', name: 'Sandstorm', colour: '#c9a86a', boosts: [], weakens: [], boostMul: 1.5, weakenMul: 0.67, chip: 0.0625, chipSafe: [4, 5, 10], accMul: 0.9, catchMul: 1, encMul: 1.1, note: 'Grit chips everything that is not stone, frost or beast.' },
        { id: 4, key: 'snow', name: 'Snow', colour: '#cfe8f2', boosts: [4], weakens: [], boostMul: 1.5, weakenMul: 0.67, chip: 0, chipSafe: [], accMul: 1, catchMul: 1.05, encMul: 1.15, note: 'Frost moves sharpen and tracks show in the snow.' },
        { id: 5, key: 'storm', name: 'Storm', colour: '#8f7bff', boosts: [6], weakens: [], boostMul: 1.5, weakenMul: 0.67, chip: 0, chipSafe: [], accMul: 0.85, catchMul: 0.9, encMul: 1.3, note: 'Spark moves arc between everything; aiming is hard.' },
        { id: 6, key: 'fog', name: 'Fog', colour: '#a8b0bb', boosts: [], weakens: [], boostMul: 1.5, weakenMul: 0.67, chip: 0, chipSafe: [], accMul: 0.8, catchMul: 1.1, encMul: 0.85, note: 'Nobody can aim, and things walk past you unseen.' },
        { id: 7, key: 'ash', name: 'Ashfall', colour: '#9a9a9a', boosts: [2], weakens: [], boostMul: 1.25, weakenMul: 0.67, chip: 0.04, chipSafe: [2, 5], accMul: 1, catchMul: 1, encMul: 0.9, note: 'Fine ash settles on everything and embers find fuel in it.' },
        { id: 8, key: 'hush', name: 'Hushmirk', colour: '#6a5a86', boosts: [8, 12], weakens: [9], boostMul: 1.5, weakenMul: 0.67, chip: 0.03, chipSafe: [8, 9, 12], accMul: 0.95, catchMul: 1.15, encMul: 1.35, note: 'The Hush weather: quiet, cold, and very good for things that like the dark.' }
    ];
    /* ------------------------------------------------------------------ world scale per console
     * How large a Pokémon world is on each machine, in its own units, so the studio can size this project
     * against it. `refTiles` comes from a published count of route and town map cells; where no such count
     * exists it is derived from the area size times the number of areas. The cartridge engines draw a fixed
     * small map (26 x 20 tiles is the C buffer) until mon.c is rebuilt, which the World tab says plainly.
     */
    D.WORLD = [
        { id: 'gbc', name: 'Game Boy Color', gen: 'Gold / Silver / Crystal', tilePx: 8, screen: [160, 144],
          town: [30, 26], route: [30, 30], hidden: [24, 20], area: [30, 30], refRoutes: 54, refTowns: 23, refTiles: 75260,
          note: 'Crystal: 54 route maps and 23 town maps of roughly 30 x 30 tiles, about 75,000 tiles of world.' },
        { id: 'gba', name: 'Game Boy Advance', gen: 'Ruby / Sapphire / Emerald / FireRed', tilePx: 8, screen: [240, 160],
          town: [36, 30], route: [40, 32], hidden: [30, 24], area: [40, 40], refRoutes: 41, refTowns: 16, refTiles: 111487,
          note: 'Emerald land routes average about 46 x 46 tiles; FireRed with the Sevii Islands is 57 routes and 19 towns, about 111,000 tiles.' },
        { id: 'nds', name: 'Nintendo DS', gen: 'Diamond / Pearl / Platinum / Black / White', tilePx: 16, screen: [256, 192],
          town: [32, 32], route: [32, 32], hidden: [32, 32], area: [32, 32], loaded: 4, refRoutes: 40, refTowns: 18,
          note: 'Gen 4 and 5 maps are 32 x 32 tile models and four can be loaded at once, so one screen of world is a 64 x 64 block.' },
        { id: 'n64', name: 'Nintendo 64', gen: 'Pokemon Stadium / Snap', tilePx: 16, screen: [320, 240],
          town: [48, 40], route: [56, 48], hidden: [40, 32], area: [64, 64], refRoutes: 30, refTowns: 12,
          note: 'A 3D world, not a tile grid: the areas are the arenas and routes, and the 64 x 64 target is a courtyard you could walk in.' },
        { id: 'psx', name: 'PlayStation', gen: 'ports and the 3D era', tilePx: 16, screen: [320, 240],
          town: [48, 40], route: [56, 48], hidden: [40, 32], area: [64, 64], refRoutes: 30, refTowns: 12,
          note: '3D like the N64: the same 64 x 64 courtyard in a 320 x 240 view.' }
    ];
    root.NRMonData = D;
    if (typeof module !== 'undefined' && module.exports) module.exports = D;
})(typeof window !== 'undefined' ? window : globalThis);
