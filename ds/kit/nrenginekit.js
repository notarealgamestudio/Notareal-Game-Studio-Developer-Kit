/* nrenginekit.js - one COMPLETE, playable starter for every engine the studio ships, and the four things a person
 * needs to turn that starter into their own game: its text, its sprites, its textures and its backgrounds - plus the
 * timeline for that engine and a prerenderer that writes the screen out as a PNG.
 *
 *   NREngineKit.list()                 -> [{id, name, console, genre, engine, makes, screen, note}]
 *   NREngineKit.get(id)                -> one entry
 *   NREngineKit.start(id, opts)        -> a full project that plays today (levels / world / mode / music data)
 *   NREngineKit.texts(P)               -> [{path, label, value}] every string the player will read
 *   NREngineKit.setText(P, path, v)    -> writes one of those strings
 *   NREngineKit.sprites(P)             -> [{key, label, ref, w, h, frames}]
 *   NREngineKit.textures(P)            -> [{slot, label, ref, w, h, bpp, present}]
 *   NREngineKit.backgrounds(P)         -> [{slot, label, ref, present}]
 *   NREngineKit.timeline(P, id)        -> NRTimeline steps for this engine's game
 *   NREngineKit.prerender(P, opts)     -> {w, h, rgba, png}   the game's opening screen, rendered
 *   NREngineKit.sheet(P)               -> {w, h, rgba, png}   every sprite of the project on one sheet
 *   NREngineKit.card(P)                -> {w, h, rgba, png}   a prerendered title card
 *
 * The starters come from the studio's own builders (nrtemplates.js), so they are the same projects the exporters
 * already turn into ROMs and packages - not a second, parallel set of made-up data. The prerenderer works without a
 * browser: it decodes the library PNGs itself (node's zlib) and writes PNG with stored deflate blocks, so tests and
 * the desktop program produce exactly the same picture.
 */
(function (root) {
    'use strict';
    const K = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';
    const need = m => { if (!isNode) throw new Error('This part of the engine kit reads files, so it needs the desktop program.'); return require(m); };
    const Templates = () => isNode ? require('./nrtemplates.js') : root.NRTemplates;
    const Timeline = () => isNode ? require('./nrtimeline.js') : root.NRTimeline;
    const Assets = () => isNode ? require('./nrassets.js') : root.NRAssets;
    const Kit = () => isNode ? require('./nrkit.js') : root.NRKit;

    /* ------------------------------------------------------------------ the engines */
    /* id is the engine ROM the studio patches (editor_engines.js), genre+console are what makes the starter, screen is
     * the engine's own resolution so the prerender matches what the hardware draws. */
    K.KITS = [
        { id: 'ds_side2d', name: 'Side-scroller (DS)', console: 'ds', genre: 'platformer', engine: 'side2d', makes: 'platformer, runner, collectathon', screen: [256, 192], ext: 'nds', note: 'Levels, enemies, coins, cutscenes, bottom screen - the game most people start from.' },
        { id: 'snes_side2d', name: 'Side-scroller (SNES)', console: 'snes', genre: 'platformer', engine: 'side2d', makes: 'platformer on the Super Nintendo', screen: [256, 224], ext: 'sfc', note: 'The SNES build of the same side-scroller (Mode 1, 4bpp tiles, its own sound).' },
        { id: 'snes_kart', name: 'Kart racer (SNES)', console: 'snes', genre: 'kart_racing', engine: 'race', makes: 'Mode 7 kart racing', screen: [256, 224], ext: 'sfc', note: 'Mode 7 road, rivals, weapons. The prebuilt circuit is fixed; its grass colour, laps, class, rivals and title export.' },
        { id: 'snes_basket', name: 'Street basketball (SNES)', console: 'snes', genre: 'basketball', engine: 'arcade', makes: '2-on-2 basketball', screen: [256, 224], ext: 'sfc', note: 'Dribble, pass, shoot, blocks, overtime on the SNES. Team colours and court export; names/ratings are the built-in 2-on-2 set.' },
        { id: 'ds_puzzle', name: 'Puzzle (DS)', console: 'ds', genre: 'minigames', engine: 'puzzle', makes: 'match-3, falling blocks, bracelets', screen: [256, 192], ext: 'nds', note: 'The puzzle engine: pick the mode, the gems and the palette.' },
        { id: 'ds_fight', name: 'Fighter (DS)', console: 'ds', genre: 'fighting', engine: 'fight', makes: '1-on-1 fighting', screen: [256, 192], ext: 'nds', note: 'Two fighters, moves, hitboxes; sprites come from the sprite editor.' },
        { id: 'ds_wrestling', name: 'Wrestling (DS)', console: 'ds', genre: 'wrestling', engine: 'fight', makes: '3D ring wrestling', screen: [256, 192], ext: 'nds', note: 'Ring, ropes, pins, finishers, match types, face painter.' },
        { id: 'n64_wrestling64', name: 'Wrestling (N64)', console: 'n64', genre: 'wrestling', engine: 'fight', makes: 'N64 match core', screen: [320, 240], ext: 'z64', note: 'Spirit meter, reversals, limb damage, 24-move table, 8 match types.' },
        { id: 'ds_arcade', name: 'Arcade (DS)', console: 'ds', genre: 'shmup', engine: 'arcade', makes: 'shmup, breakout, brawler, memory, maze, hoops, falling blocks', screen: [256, 192], ext: 'nds', note: 'Change the game in the Minigames tab; the same engine plays a dozen kinds.' },
        { id: 'ds_skate3d', name: 'Trick sports (DS)', console: 'ds', genre: 'trick_sports', engine: 'skate', makes: 'skating, snowboarding, BMX', screen: [256, 192], ext: 'nds', note: 'The trick-sports engine: park, tricks, goals, audio.' },
        { id: 'n64_skate3d', name: 'Trick sports (N64)', console: 'n64', genre: 'trick_sports', engine: 'skate', makes: 'skating, snowboarding, BMX on the N64', screen: [320, 240], ext: 'z64', note: 'The same park, skater, goals and campaign on the N64 software renderer.' },
        { id: 'ds_sigil', name: 'Music workstation (DS)', console: 'ds', genre: 'music_maker', engine: 'music', makes: 'drum machine, sequencer, mixtape', screen: [256, 192], ext: 'nds', note: '8 tracks, 16 steps, song chain, WAV export.' },
        { id: 'ds_moonlight', name: 'Moonlight Holler DS (3D farm)', console: 'ds', genre: 'farm_sim', engine: 'moonlight', makes: 'Stardew-style 3D farm with a stylus screen', screen: [256, 192], ext: 'nds', note: 'Top screen is the 3D farm; the bottom screen is the aerial map, bag, chest, shipping bin and touch keyboard.' },
        { id: 'ds_godsim', name: 'God sim (DS)', console: 'ds', genre: 'god_sim', engine: 'godsim', makes: '12-stage evolution sim', screen: [256, 192], ext: 'nds', note: 'Tap, upgrade and pick traits from the Big Bang to the Singularity.' },
        { id: 'ds_bracelet', name: 'Bead-shop sim (DS)', console: 'ds', genre: 'crafting_sim', engine: 'bracelet', makes: 'crafting + customers + 28 days', screen: [256, 192], ext: 'nds', note: 'Beads, orders, money and days in a shop sim.' },
        { id: 'ds_world3d', name: '3D world (DS)', console: 'ds', genre: 'platformer_3d', engine: 'arcade', makes: '3D platformer, open world, shooter, survival RPG', screen: [256, 192], ext: 'nds', note: 'Sandbox 3D on the DS, with the shared sky/land/wall textures.' },
        { id: 'n64_world3d', name: '3D world (N64)', console: 'n64', genre: 'platformer_3d', engine: 'arcade', makes: 'software-rendered 3D on the N64', screen: [320, 240], ext: 'z64', note: 'The same world as the DS build, flat shaded, software rendered.' },
        { id: 'psx_world3d', name: '3D world (PlayStation)', console: 'psx', genre: 'platformer_3d', engine: 'arcade', makes: 'software-rendered 3D on the PlayStation', screen: [320, 240], ext: 'bin', note: 'The same world again as a PlayStation disc image.' },
        { id: 'gb_moonlight', name: 'Farm & life sim (Game Boy Color)', console: 'gbc', genre: 'farm_sim', engine: 'gb_moonlight', custom: 'moonlight', makes: 'a complete farm RPG, as an editable template', screen: [160, 144], ext: 'gbc', note: 'A finished ROM is the starter: edit its signs, neighbours, dialogue, title art, tiles, item names/values and farm map.' },
        { id: 'mini_gb', name: 'Mini engine (Game Boy)', console: 'gb', genre: 'platformer', engine: 'side2d', makes: 'platformer / RPG on the Game Boy', screen: [160, 144], ext: 'gb', note: 'The small-console engine: 4 tones, 2bpp tiles, cutscenes.' },
        { id: 'mini_gbc', name: 'Mini engine (Game Boy Color)', console: 'gbc', genre: 'platformer', engine: 'side2d', makes: 'platformer / RPG in colour on the GBC', screen: [160, 144], ext: 'gbc', note: 'The same engine with the GBC palette.' },
        { id: 'mini_nes', name: 'Mini engine (NES)', console: 'nes', genre: 'platformer', engine: 'side2d', makes: 'platformer / RPG on the NES', screen: [256, 240], ext: 'nes', note: '4 colours per tile, the NES sound driver.' },
        { id: 'mini_gba', name: 'Mini engine (GBA)', console: 'gba', genre: 'platformer', engine: 'side2d', makes: 'platformer / RPG on the GBA', screen: [240, 160], ext: 'gba', note: 'The GBA build: 256 colours, its own sound.' },
        { id: 'mini_n64', name: 'Mini engine (N64)', console: 'n64', genre: 'platformer', engine: 'side2d', makes: '2D game on the Nintendo 64', screen: [320, 240], ext: 'z64', note: '2D on the N64 through the mini engine.' },
        { id: 'mini_psx', name: 'Mini engine (PlayStation)', console: 'psx', genre: 'platformer', engine: 'side2d', makes: '2D game on the PlayStation', screen: [320, 240], ext: 'bin', note: '2D game through the mini engine, saved as a disc image.' },
        { id: 'gbc_mon', name: 'Monster RPG (Game Boy Color)', console: 'gbc', genre: 'monster_rpg', engine: 'monrpg', makes: 'a 151-monster collection RPG on the Game Boy Color', screen: [160, 144], ext: 'gbc', note: 'The compact build: every species, town, road and hidden area, with lore text trimmed to fit 16 KB.' },
        { id: 'gba_mon', name: 'Monster RPG (Game Boy Advance)', console: 'gba', genre: 'monster_rpg', engine: 'monrpg', makes: 'a 151-monster collection RPG on the GBA', screen: [240, 160], ext: 'gba', note: 'The full colour build: procedural creatures, turn battles, catching, crests and gates, SRAM save.' },
        { id: 'nds_mon', name: 'Monster RPG (Nintendo DS)', console: 'ds', genre: 'monster_rpg', engine: 'monrpg', makes: 'a 151-monster collection RPG on the DS', screen: [256, 192], ext: 'nds', note: 'The same game on the DS top screen at 256x192.' },
        { id: 'n64_mon', name: 'Monster RPG (Nintendo 64)', console: 'n64', genre: 'monster_rpg', engine: 'monrpg', makes: 'a 151-monster collection RPG on the N64', screen: [320, 240], ext: 'z64', note: 'The same game on the N64 software renderer at 320x240.' },
        { id: 'psx_mon', name: 'Monster RPG (PlayStation)', console: 'psx', genre: 'monster_rpg', engine: 'monrpg', makes: 'a 151-monster collection RPG on the PlayStation', screen: [320, 240], ext: 'bin', note: 'The same game as a PlayStation disc image; building it needs PSn00bSDK.' },
        { id: 'pc', name: 'PC / Xbox package', console: 'pc', genre: 'platformer', engine: 'side2d', makes: 'a game page that plays offline with a controller', screen: [320, 200], ext: 'html', note: 'No emulator needed: one HTML file with the game, gamepad support included.' }
    ];

    K.list = () => K.KITS.map(k => Object.assign({}, k, { exportName: 'Export ' + (k.ext === 'html' ? 'game page' : '.' + k.ext.toUpperCase()) }));
    K.get = id => K.KITS.find(k => k.id === id) || null;
    K.ids = () => K.KITS.map(k => k.id);

    /* ------------------------------------------------------------------ honest status
     * A starter existing is not the same as an engine being finished. These rows say what is actually
     * built, what runs where, and what is still a gap. `kind` is deliberately plain:
     *   rom          a real engine ROM is embedded and exportable (verified as noted)
     *   host         a PC / browser page; no console ROM
     *   rom-no-kit   the ROM exists, but there is no starter in Engine kits
     *   source-only  C / data sources with no built ROM in this checkout
     *   host-test    a C host test / harness, with no ROM or starter
     *   studio-only  a canvas engine with no console export
     *   editor-rom   an editor tab and a console ROM, but no in-studio player
     *   partial-rom  a ROM that only implements part of the editor's feature set
     * Gaps are shown in the studio; they are not silently counted as done by the plan checklist. */
    K.STATUS_LABEL = { rom: 'Built ROM', host: 'PC / HTML', 'rom-no-kit': 'ROM, no starter', 'source-only': 'Source only', 'host-test': 'Host test only', 'studio-only': 'Studio / PC only', 'editor-rom': 'Editor + ROM', 'partial-rom': 'Partial ROM' };
    K.KIT_STATUS = {
        gba_mon: { kind: 'rom', studio: 'Monsters tab', export: 'GBA .gba', source: 'engine/monrpg/gba', checked: 'built with arm-none-eabi; header checksum + 11 game-data sections verified; SRAM save', gaps: ['Not run on GBA hardware or an emulator in this checkout.'] },
        nds_mon: { kind: 'rom', studio: 'Monsters tab', export: 'DS .nds', source: 'engine/monrpg/nds', checked: 'built with BlocksDS; DS header + 11 game-data sections verified; party/HP/crest/dex panel on the second screen', gaps: ['No save backend on the DS port yet; the game starts fresh each boot.', 'The bottom-screen panel compiles and is drawn, but has not been seen on hardware or an emulator in this checkout.'] },
        n64_mon: { kind: 'rom', studio: 'Monsters tab', export: 'N64 .z64', source: 'engine/monrpg/n64', checked: 'built with libdragon; ROM header + 11 game-data sections verified', gaps: ['Not run on N64 hardware or an emulator in this checkout.', 'No save backend on the N64 port yet.'] },
        gbc_mon: { kind: 'source-only', studio: 'Monsters tab', export: 'GBC .gbc (needs a GBDK build)', source: 'engine/monrpg/source', checked: 'packer and editor tested; the GBC ROM is not built in this checkout', gaps: ['GBDK is not installed here, so no .gbc template is embedded.'] },
        psx_mon: { kind: 'source-only', studio: 'Monsters tab', export: 'PS-EXE (needs PSn00bSDK)', source: 'engine/monrpg/psx', checked: 'engine source only', gaps: ['PSn00bSDK + CMake are not installed here, so no .exe template is embedded.'] },
        ds_side2d: { kind: 'rom', studio: '2D preview', export: 'DS .nds', source: 'engine/side2d', checked: 'node + DeSmuME', gaps: [] },
        snes_side2d: { kind: 'rom', studio: '2D preview', export: 'SNES .sfc', source: 'snes/side2d', checked: 'Snes9x + checksum tests', gaps: [] },
        snes_kart: { kind: 'rom', studio: '2D preview', export: 'SNES .sfc', source: 'snes/kart', checked: 'Snes9x + ROM patch tests', gaps: ['The prebuilt circuit layout is fixed; grass colour, laps, class, rivals and title export.'] },
        snes_basket: { kind: 'rom', studio: '2D preview', export: 'SNES .sfc', source: 'snes/basket', checked: 'Snes9x + ROM patch tests', gaps: ['Player names and ratings are compiled into the SNES engine; only team colours, court and title export.'] },
        ds_puzzle: { kind: 'rom', studio: 'Puzzle tab', export: 'DS .nds', source: 'engine/puzzle', checked: 'node + DeSmuME', gaps: [] },
        ds_fight: { kind: 'rom', studio: 'Fight tab', export: 'DS .nds', source: 'engine/fight', checked: 'node + DeSmuME', gaps: ['One player against the computer; there is no two-player DS mode.'] },
        ds_wrestling: { kind: 'rom', studio: 'Wrestling tab', export: 'DS .nds', source: 'engine/wrestling', checked: 'node + DeSmuME', gaps: ['The move set is fixed; the roster and looks are editable.'] },
        n64_wrestling64: { kind: 'rom', studio: 'Wrestling tab', export: 'N64 .z64', source: 'engine/wrestling64', checked: 'host tests + N64 emulator', gaps: ['Not run on real N64 hardware in this checkout.'] },
        ds_arcade: { kind: 'rom', studio: 'Arcade / Minigames', export: 'DS .nds', source: 'engine/arcade', checked: 'node + DeSmuME', gaps: ['The DS ROM supports a subset of the 32 studio modes; per-mode editors and content differ (see Minigames).'] },
        ds_skate3d: { kind: 'rom', studio: 'Skate park builder', export: 'DS .nds', source: 'engine/skate3d', checked: 'node + DeSmuME', gaps: ['Three built-in parks; a custom park exports, but its goals still come from the selected base park.'] },
        n64_skate3d: { kind: 'rom', studio: 'Skate park builder', export: 'N64 .z64', source: 'engine/skate64', checked: 'built with libdragon; ROM header + SKCF/SKPK game-data checks', gaps: ['Not run on real N64 hardware or an emulator in this checkout; software-rendered flat-shaded 3D.', 'The same custom-park limitation as the DS engine: a custom park exports, but its goals come from the base park.'] },
        ds_sigil: { kind: 'rom', studio: 'Sigil tab', export: 'DS .nds', source: 'engine/sigil', checked: 'node + emulator counters', gaps: ['The FAT save path has not been verified on hardware.'] },
        ds_moonlight: { kind: 'rom', studio: 'Moonlight tab', export: 'DS .nds', source: 'engine/moonlight3d', checked: 'DeSmuME headless run with taps (no hardware run); host test of the rules', gaps: ['Milestone 1: flat-shaded boxes, no textures, dialogue, NPCs, music, shop, animal care or story yet.', 'The farm layout, guinea pig pen, controls and crop list are fixed; only items, crops, prices, day length and the starting bag are editable.', 'No world / building / character editor for this engine yet.'] },
        ds_godsim: { kind: 'rom', studio: 'Cosmos tab', export: 'DS .nds', source: 'engine/godsim', checked: 'node (no hardware run)', gaps: ['The DS ROM in the repo is the 12-stage tap game. Cell (Stage I) and Stages II-V (spore.c + sporegame.h, SPOR data) are in the source but the ROM predates them, so it needs a BlocksDS rebuild before those stages can run.', 'Stage names, goals, upgrades, traits, history, people and endings are editable (Cosmos tab); the tap / build / evolve / people / time screens and the 12-stage count are fixed.'] },
        ds_bracelet: { kind: 'rom', studio: 'Bracelets tab', export: 'DS .nds', source: 'engine/bracelet', checked: 'node + data checks', gaps: ['No save file and no 3D town on DS; bead/pattern/customer data is editable.'] },
        ds_world3d: { kind: 'rom', studio: '3D world preview', export: 'DS .nds', source: 'engine/world3d', checked: 'earlier DeSmuME runs', gaps: ['Box geometry only on DS; no store, dialogue or music; the store/frontier modes are N64/PSX-only.'] },
        n64_world3d: { kind: 'rom', studio: '3D world preview', export: 'N64 .z64', source: 'engine/w3soft', checked: 'host tests + N64 emulator', gaps: ['Software-rendered and flat-shaded; store/frontier scope is reduced; not run on real hardware here.'] },
        psx_world3d: { kind: 'rom', studio: '3D world preview', export: 'PSX .exe', source: 'engine/w3soft', checked: 'host tests + PCSX', gaps: ['Software-rendered PS-EXE, saved by the studio as a .bin + .cue disc image; store/frontier scope is reduced; slow on real hardware.'] },
        gb_moonlight: { kind: 'rom', studio: 'Moonlight Holler tab', export: 'GBC .gbc', source: 'engine/gb_moonlight', checked: 'PyBoy + host data checks', gaps: ['The farm map\'s tiles and collision, dialogue, signs, tiles, palettes and item names/values are editable; the other area maps are still fixed.'] },
        mini_gb: { kind: 'rom', studio: '2D preview', export: 'GB .gb', source: 'mini/gb', checked: 'PyBoy', gaps: ['The base ROM is the platformer; race and RPG are separate GB builds.'] },
        mini_gbc: { kind: 'rom', studio: '2D preview', export: 'GBC .gbc', source: 'mini/gb', checked: 'mGBA', gaps: ['Uses the same GB engine with the GBC flag/palette; there is no separate GBC-only build.'] },
        mini_nes: { kind: 'rom', studio: '2D preview', export: 'NES .nes', source: 'mini/nes', checked: 'Mesen (audio not measured)', gaps: ['The base ROM is the platformer; race and RPG are separate NES builds.'] },
        mini_gba: { kind: 'rom', studio: '2D preview', export: 'GBA .gba', source: 'mini/gba', checked: 'mGBA (audio channels only)', gaps: ['Only the platformer GBA ROM is built; there are no GBA race/RPG builds.'] },
        mini_n64: { kind: 'rom', studio: '2D preview', export: 'N64 .z64', source: 'mini/n64', checked: 'N64 emulator (audio not measured)', gaps: ['Only the platformer ROM is built; no N64 race/RPG build; not run on real hardware.'] },
        mini_psx: { kind: 'rom', studio: '2D preview', export: 'PSX .exe', source: 'mini/psx', checked: 'PCSX (audio not measured)', gaps: ['Only the platformer ROM is built; no PSX race/RPG build; the studio saves the PS-EXE as a .bin + .cue disc image.'] },
        pc: { kind: 'host', studio: 'Browser / desktop', export: 'PC / Xbox .html', source: 'kit/*', checked: 'Chromium + host tests', gaps: ['This is an HTML game page, not a native Xbox GDK build.'] }
    };
    K.EXTRA_STATUS = [
        { id: 'psx_wrestling64', name: 'Wrestling (PlayStation)', console: 'psx', kind: 'rom-no-kit', export: 'PSX .exe', studio: 'DS game settings tab', source: 'engine/wrestling64/psx', checked: 'ROM embedded; no kit test', gaps: ['The ROM is carried and exports, but Engine kits has no PlayStation wrestling starter.'] },
        { id: 'ds_basketball', name: 'Basketball (DS)', console: 'ds', kind: 'rom-no-kit', export: 'DS .nds', studio: 'DS game settings tab', source: 'engine/basketball', checked: 'built here; header validates; booted headless in DeSmuME (game draws, 2026-12-03)', gaps: ['Every number, name and colour the ROM reads is editable in the DS game settings tab (game clock, shot clock, points to win, team names, colours); the court, move set and 2-on-2 format are fixed. No Engine-kits starter; the basketball template on DS opens this tab.'] },
        { id: 'kart_combat', name: 'Kart combat (DS)', console: 'ds', kind: 'rom-no-kit', export: 'DS .nds', studio: 'DS game settings tab', source: 'engine/kart + shared/kartcombat.h', checked: 'built here; header validates; booted headless in DeSmuME (game draws, 2026-12-03)', gaps: ['Rules, damage, laps, rivals, speed, time and colours are editable (DS game settings tab); the road layout and the weapon types are fixed.'] },
        { id: 'ds_baseball', name: 'Baseball (DS)', console: 'ds', kind: 'rom-no-kit', export: 'DS .nds', studio: 'DS game settings tab', source: 'engine/baseball', checked: 'built here; header validates; booted headless in DeSmuME (game draws, 2026-12-03)', gaps: ['Title, team name, innings, pitch speed, timing window, difficulty and field colours are editable; the field, positions and the three-pitch rules are fixed.'] },
        { id: 'ds_jobsim', name: 'Job sim (DS)', console: 'ds', kind: 'rom-no-kit', export: 'DS .nds', studio: 'DS game settings tab', source: 'engine/jobsim', checked: 'built here; header validates; booted headless in DeSmuME (game draws, 2026-12-03)', gaps: ['Days, rent, energy, pay and energy cost per job, job names and colours are editable; the four job mini-games are fixed.'] },
        { id: 'ds_rail', name: 'Rail shooter (DS)', console: 'ds', kind: 'rom-no-kit', export: 'DS .nds', studio: 'DS game settings tab', source: 'engine/railshooter', checked: 'built here; header validates; booted headless in DeSmuME (game draws, 2026-12-03)', gaps: ['Waves, enemies, health, magazine, reload, warning time, boss health, difficulty and colours are editable; the corridor and enemy types are fixed.'] },
        { id: 'ds_side3d', name: 'Side-scroller 3D (DS)', console: 'ds', kind: 'rom-no-kit', export: 'DS .nds', studio: 'DS game settings tab', source: 'engine/side3d', checked: 'built here; header validates; booted headless in DeSmuME (game draws, 2026-12-03)', gaps: ['Levels, lives, speed, jump, gravity, lanes and colours are editable; the level layouts and obstacles are fixed.'] },
        { id: 'frontier3d', name: 'Frontier shooter', console: 'n64/psx', kind: 'editor-rom', export: 'N64 .z64 / PSX .exe', studio: 'Frontier editor tab; no canvas player', source: 'kit/nr3d_frontier.js + engine/w3soft', checked: 'host tests; not in-studio play', gaps: ['No A.MODES entry, so there is no in-studio or PC player; it plays only in the N64/PSX soft-engine exports.'] },
        { id: 'cell', name: 'Cosmos Stage I - Cell', console: 'pc/ds', kind: 'rom-no-kit', export: 'DS .nds', studio: 'Cosmos tab pool + workshop', source: 'kit/nrcell.js + engine/godsim/source/cell.c', checked: 'node tests; DS ROM rebuilt with the Cell stage; not booted in an emulator', gaps: ['The pool and workshop are playable on PC and now ship inside the rebuilt DS god-sim ROM; there is no separate Cell starter.'] },
        { id: 'coloring', name: 'Cuddle & Color', console: 'pc/ds', kind: 'partial-rom', export: 'DS .nds (fill only) / PC', studio: 'Coloring tab + canvas player', source: 'kit/nrcolor.js + engine/side2d COLR', checked: 'node tests; DS export decoded', gaps: ['The DS ROM is fill-only; brush, stamps, backdrops, frames and the notebook are PC-only.'] },
        { id: 'life3d', name: 'Friendship Bracelets 3D town', console: 'pc/ds', kind: 'rom-no-kit', export: 'DS .nds / PC HTML', studio: 'Bracelets tab 3D town + DS game settings tab', source: 'engine/life3d + kit/nrlife_ui.js + nrlife.js', checked: 'built here (DS); header validates; not booted in an emulator', gaps: ['Tiny Town is a standalone DS 3D-town build; the Bracelets tab still drives the PC canvas town, the DS game settings tab edits its L3DT section (town name, days, pay, rent, prices, colours), and no N64/PSX 3D-town port exists.'] },
        { id: 'arcade_room', name: 'Arcade room / air hockey / claw', console: 'pc', kind: 'studio-only', export: 'PC HTML', studio: 'Arcade modes', source: 'kit/nrroom.js', checked: 'node tests', gaps: ['Studio/PC modes only; there is no DS/N64/PSX port.'] }
    ];
    K.statusOf = id => K.KIT_STATUS[id] || K.EXTRA_STATUS.find(e => e.id === id) || null;
    K.inventory = () => {
        const kits = K.KITS.map(k => Object.assign({}, k, { kit: true }, K.KIT_STATUS[k.id] || { kind: 'rom', gaps: [] }));
        const extras = K.EXTRA_STATUS.map(e => Object.assign({}, e, { kit: false }));
        const rows = kits.concat(extras), byId = {}; for (const r of rows) byId[r.id] = r;
        const count = kind => rows.filter(r => r.kind === kind).length;
        return { rows, kits, extras, byId, counts: { total: rows.length, rom: count('rom'), host: count('host'), romNoKit: count('rom-no-kit'), sourceOnly: count('source-only'), hostTest: count('host-test'), studioOnly: count('studio-only'), editorRom: count('editor-rom'), partialRom: count('partial-rom') } };
    };
    K.summary = () => { const i = K.inventory(), gaps = i.rows.filter(r => (r.gaps || []).length); return Object.assign({}, i.counts, { withGaps: gaps.length, gapRows: gaps }); };
    /* the engine ROMs the studio carries, each with the starter that builds for it */
    K.coverage = () => {
        const ids = ['ds_side2d', 'snes_side2d', 'snes_kart', 'snes_basket', 'ds_puzzle', 'ds_fight', 'ds_wrestling', 'ds_arcade',
            'ds_skate3d', 'n64_skate3d', 'ds_sigil', 'ds_godsim', 'ds_bracelet', 'ds_world3d', 'n64_world3d', 'n64_wrestling64', 'psx_world3d', 'gb_moonlight',
            'gba_mon', 'nds_mon', 'n64_mon'];   /* the monster RPG's three built ROMs; GBC and PSX are source-only, so they are not claimed here */
        const missing = ids.filter(id => !K.get(id));
        return { ok: missing.length === 0, engines: ids.length, starters: K.KITS.length, missing };
    };

    /* ------------------------------------------------------------------ starters */
    const clone = o => JSON.parse(JSON.stringify(o));
    K.base = () => isNode ? clone(require('../examples/lakewood_run.json')) : clone(typeof EXAMPLE !== 'undefined' ? EXAMPLE : null);
    K.start = (id, opts = {}) => {
        const kit = K.get(id); if (!kit) throw new Error('There is no engine called ' + id + '. NREngineKit.list() shows them all.');
        const T = Templates(); if (!T) throw new Error('The templates module is not loaded.');
        const title = String(opts.title || kit.name).slice(0, 30);
        if (kit.custom === 'moonlight') {          /* the GBC game is complete: this engine's editable surface is its dialogue */
            const P0 = K.base(); P0.meta.title = title; P0.meta.author = opts.author || P0.meta.author; P0.console = 'gbc'; P0.genre = 'farm_sim';
            P0.kit = { engine: kit.id, starter: kit.name, genre: kit.genre, made: 'starter' }; P0.mh = { dialog: {} };
            P0.timeline = Timeline().forProject(P0, 'world');
            const Pl = isNode ? require('./nrplan.js') : root.NRPlan; if (Pl) P0.planReport = Pl.complete(P0, kit);
            return P0;
        }
        if (kit.engine === 'monrpg') {          /* the monster RPG's starter is the packed game: 151 species, 8 towns, 16 roads */
            const Mon = isNode ? require('./nrmon.js') : root.NRMon;
            if (!Mon) throw new Error('The monster RPG packer is not loaded.');
            const P = K.base();
            P.mon = Mon.defaultProject();
            /* this engine plays its own game, so the platformer content a base project carries is removed */
            P.levels = []; P.world = null; P.arcade = null; P.puzzle = null; P.fight = null; P.sigil = null; P.bracelet = null; P.godsim = null; P.skatepark = null; P.miniMode = null;
            P.meta.title = title; P.meta.author = opts.author || P.meta.author || 'Notareal Game Studio';
            P.meta.tagline = (P.mon.title || title) + ': catch, raise and battle ' + P.mon.monsters.length + ' creatures';
            P.console = kit.console; P.genre = 'monster_rpg';
            P.kit = { engine: kit.id, starter: kit.name, genre: kit.genre, made: 'starter' };
            P.timeline = Timeline().forProject(P, 'mon');
            const Plan0 = isNode ? require('./nrplan.js') : root.NRPlan;
            if (Plan0) P.planReport = Plan0.complete(P, kit);
            return P;
        }
        const r = T.apply(kit.genre, K.base(), { console: kit.console, title, seed: opts.seed || 7, theme: opts.theme, levels: opts.levels || 3, story: opts.story });
        const P = r.project;
        P.meta.title = title; P.meta.author = opts.author || P.meta.author || 'Notareal Game Studio';
        P.console = kit.console; P.genre = P.genre || kit.genre;
        P.kit = { engine: kit.id, starter: kit.name, genre: kit.genre, made: 'starter' };
        /* a wrestling starter needs an opponent before its ROM can pack a match; the shared cast is the roster */
        if (kit.genre === 'wrestling' && P.wrestle) {
            const W = Kit(); P.cast = P.cast || [];
            while (P.cast.length < 2 && W && W.CAST_NEW) { const c = W.CAST_NEW(P.cast.length); c.name = 'Wrestler ' + (P.cast.length + 1); P.cast.push(c); }
        }
        P.timeline = Timeline().forProject(P, r.engine);
        /* the same plan every engine is held to: title, the game, credits, music, sounds, DS banner + bottom screen,
         * the shared cast and library art (kit/nrplan.js). Filling it here is what makes a starter a whole game. */
        const Plan = isNode ? require('./nrplan.js') : root.NRPlan;
        if (Plan) P.planReport = Plan.complete(P, kit);
        return P;
    };

    /* ------------------------------------------------------------------ text */
    const getPath = (o, path) => { let v = o; for (const k of path) { if (v == null) return undefined; v = v[k]; } return v; };
    const setPath = (o, path, val) => { let v = o; for (let i = 0; i < path.length - 1; i++) { if (v[path[i]] == null) v[path[i]] = typeof path[i + 1] === 'number' ? [] : {}; v = v[path[i]]; } v[path[path.length - 1]] = val; };
    /* every string a player will read in this engine's game, with the path that owns it */
    K.texts = P => {
        if (!P) return [];
        const out = [], add = (path, label, long) => { const v = getPath(P, path); if (typeof v === 'string' && v !== undefined) out.push({ path, label, value: v, long: !!long }); };
        add(['meta', 'title'], 'Game title'); add(['meta', 'tagline'], 'Tagline (title screen)'); add(['meta', 'author'], 'Author');
        (P.levels || []).forEach((L, i) => add(['levels', i, 'name'], 'Level ' + (i + 1) + ' name'));
        if (P.arcade && P.arcade.cfg) add(['arcade', 'cfg', 'title'], 'Game title (arcade card)');
        if (P.fight) { add(['fight', 'title'], 'Match title'); (P.fight.fighters || []).forEach((f, i) => add(['fight', 'fighters', i, 'name'], 'Fighter ' + (i + 1) + ' name')); }
        if (P.puzzle && P.puzzle.match3) add(['puzzle', 'match3', 'title'], 'Puzzle title');
        if (P.sigil) add(['sigil', 'name'], 'Song / project name');
        if (P.bracelet && P.bracelet.cfg) add(['bracelet', 'cfg', 'title'], 'Shop name');
        if (P.godsim && P.godsim.cfg) add(['godsim', 'cfg', 'title'], 'World name');
        if (P.wrestle && P.wrestle.n64) add(['wrestle', 'n64', 'title'], 'N64 match title');
        if (P.world && P.world.maps) (P.world.maps || []).slice(0, 6).forEach((m, i) => add(['world', 'maps', i, 'name'], 'Map ' + (i + 1) + ' name'));
        (P.cutscenes || []).forEach((c, i) => { add(['cutscenes', i, 'speaker'], 'Cutscene ' + (i + 1) + ' speaker'); add(['cutscenes', i, 'text'], 'Cutscene ' + (i + 1) + ' text', true); });
        (P.ds && P.ds.bottomScreen && P.ds.bottomScreen.buttons || []).forEach((b, i) => add(['ds', 'bottomScreen', 'buttons', i, 'label'], 'Bottom-screen button ' + (i + 1)));
        (P.timeline || []).forEach((s, i) => { if (s.type === 'dialogue' || s.type === 'cutscene' || s.type === 'menu') { add(['timeline', i, 'title'], 'Timeline step ' + (i + 1) + ' title'); add(['timeline', i, 'text'], 'Timeline step ' + (i + 1) + ' text', true); } });
        if (P.mon) {          /* the monster RPG: every name and line the player reads in the packed game */
            const m = P.mon;
            add(['mon', 'title'], 'Game title (ROM header)'); add(['mon', 'blurb'], 'Back-of-the-box blurb', true);
            add(['mon', 'intro'], 'Opening story text', true); add(['mon', 'player'], 'Player name'); add(['mon', 'rival'], 'Rival name'); add(['mon', 'villain'], 'Villain name');
            (m.monsters || []).forEach((s, i) => add(['mon', 'monsters', i, 'name'], 'Species ' + s.id + ' name'));
            (m.towns || []).forEach((t, i) => add(['mon', 'towns', i, 'name'], 'Town ' + t.id + ' name'));
            (m.routes || []).forEach((r, i) => add(['mon', 'routes', i, 'name'], 'Route ' + r.id + ' name'));
            (m.hidden || []).forEach((h, i) => add(['mon', 'hidden', i, 'name'], 'Hidden area ' + h.id + ' name'));
            (m.items || []).forEach((it, i) => add(['mon', 'items', i, 'name'], 'Item ' + it.id + ' name'));
            (m.trainers || []).forEach((t, i) => { add(['mon', 'trainers', i, 'name'], 'Trainer ' + t.id + ' name'); add(['mon', 'trainers', i, 'line'], 'Trainer ' + t.id + ' line', true); });
            (m.gates || []).forEach((g, i) => add(['mon', 'gates', i, 'msg'], 'Gate ' + g.id + ' message', true));
            (m.story || []).forEach((b, i) => add(['mon', 'story', i, 'text'], 'Story beat ' + b.id + ' text', true));
            (m.moves || []).forEach((mv, i) => add(['mon', 'moves', i, 'name'], 'Move ' + (mv.id || i + 1) + ' name'));
        }
        if (P.mh) {           /* Moonlight Holler: every page of every sign, neighbour and tip */
            const src = isNode ? require('../presets/mh_dialog.json') : (typeof MH_DIALOG !== 'undefined' ? MH_DIALOG : null);
            if (src) for (const d of src.dialogs) { const pages = (P.mh.dialog && P.mh.dialog[d.id]) || d.pages;
                pages.forEach((pg, pi) => (pg || []).forEach((line, li) => out.push({ path: ['mh', 'dialog', d.id, pi, li], label: d.id + ' page ' + (pi + 1) + ' line ' + (li + 1), value: line, long: false, moonlight: true }))); }
        }
        return out;
    };
    K.setText = (P, path, value) => {
        if (P && P.mh && path[0] === 'mh') {         /* a Moonlight Holler line: keep the other lines of that page */
            const src = isNode ? require('../presets/mh_dialog.json') : (typeof MH_DIALOG !== 'undefined' ? MH_DIALOG : null), id = path[2], pi = path[3] | 0, li = path[4] | 0;
            P.mh.dialog = P.mh.dialog || {};
            const base = (P.mh.dialog[id] || (src && (src.dialogs.find(d => d.id === id) || {}).pages) || []).map(p => (p || []).slice());
            while (base.length <= pi) base.push(['', '', '']); base[pi][li] = String(value); P.mh.dialog[id] = base; return true;
        }
        setPath(P, path, String(value)); return true;
    };

    /* ------------------------------------------------------------------ sprites */
    const SPRITE_LABEL = { hero: 'Hero / player', walker: 'Enemy (walker)', hopper: 'Enemy (hopper)', flyer: 'Enemy (flyer)', coin: 'Pickup / coin', heart: 'Heart / health', goal: 'Goal', spring: 'Spring', block: 'Block' };
    K.sprites = P => {
        /* the monster RPG has no sprite files: every species is drawn from its body plan and palette by the engine,
         * so each species is listed here as the 'sprite' the player sees, marked procedural. */
        if (P && P.mon && (P.mon.monsters || []).length) return P.mon.monsters.map(s => ({ key: 'mon' + s.id, label: s.name, ref: null, w: 32, h: 32, frames: 1, procedural: true, shape: s.shape, tint: s.tint, species: s.id }));
        return P && P.sprites ? Object.entries(P.sprites).map(([key, s]) => ({ key, label: SPRITE_LABEL[key] || key, ref: s.image, w: s.w, h: s.h, frames: s.frames || 1 })) : [];
    };
    /* the sprites the player actually controls in this engine, so the editor can say what they do */
    K.spriteRoles = P => {
        const out = { hero: 'The player', coin: 'Collecting', goal: 'Winning the level', walker: 'Enemies', hopper: 'Enemies', flyer: 'Enemies' };
        return K.sprites(P).map(s => Object.assign({}, s, { role: out[s.key] || '' }));
    };

    /* ------------------------------------------------------------------ textures + backgrounds */
    K.textures = P => {
        const out = [], A = Assets();
        if (P && P.mon) {   /* a theme is a four-shade palette the engine paints every town, road and battle with */
            const Mon = isNode ? require('./nrmon.js') : root.NRMon, names = (Mon && Mon.THEME_NAMES) || [];
            for (const [id, name] of names) out.push({ slot: 'mon.theme.' + id, label: name + ' theme palette', ref: null, w: 16, h: 16, bpp: 2, present: true, palette: MONPAL[(id - 1) % MONPAL.length], theme: id });
            return out;
        }
        if (P && P.tileset && P.tileset.image) out.push({ slot: 'tileset', label: 'Tile sheet (every level is built from these tiles)', ref: P.tileset.image, w: 16, h: 16, bpp: 4, present: true, tiles: (P.tileset.cols || []).length });
        if (P && P.assets) for (const [slot, label] of [['sky', 'Skyline / backdrop texture'], ['land', 'Ground texture'], ['wall', 'Building wall texture']]) {
            const s = A && A.SLOTS ? A.SLOTS[slot] : null;
            out.push({ slot: 'assets.' + slot, label, ref: P.assets[slot] || null, w: s ? s.w : 64, h: s ? s.h : 64, bpp: s ? s.bpp : 4, present: !!P.assets[slot] });
        }
        return out;
    };
    K.backgrounds = P => {
        if (P && P.mon) return [
            { slot: 'mon.battle', label: 'Battle backdrop (3D arena on DS / N64)', ref: null, w: 256, h: 192, present: true },
            { slot: 'mon.title', label: 'Title screen', ref: P.background || null, w: 256, h: 192, present: !!(P && P.background) }
        ];
        const out = [{ slot: 'background', label: 'Backdrop (2D games, title screen)', ref: P && P.background || null, w: 256, h: 192, present: !!(P && P.background) }];
        if (P && P.assets && P.assets.sky) out.push({ slot: 'assets.sky', label: 'Skyline (3D engines)', ref: P.assets.sky, w: 128, h: 64, present: true });
        return out;
    };
    /* what the editor shows for this engine, in the words of the engine */
    K.editable = P => ({ text: K.texts(P).length, sprites: K.sprites(P).length, textures: K.textures(P).filter(t => t.present).length, backgrounds: K.backgrounds(P).filter(b => b.present).length, timeline: K.timeline(P).length });

    /* ------------------------------------------------------------------ timeline */
    K.timeline = (P, id) => {
        const kit = id ? K.get(id) : null, T = Timeline();
        if (!T) return [];
        return T.forProject(P, kit ? kit.engine : undefined);
    };

    /* ------------------------------------------------------------------ PNG (no browser needed) */
    const CRC = (() => { const t = new Int32Array(256); for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; t[n] = c; } return t; })();
    const crc32 = buf => { let c = -1; for (let i = 0; i < buf.length; i++) c = CRC[(c ^ buf[i]) & 255] ^ (c >>> 8); return (c ^ -1) >>> 0; };
    const adler = buf => { let a = 1, b = 0; for (let i = 0; i < buf.length; i++) { a = (a + buf[i]) % 65521; b = (b + a) % 65521; } return ((b << 16) | a) >>> 0; };
    const be32 = n => [(n >>> 24) & 255, (n >>> 16) & 255, (n >>> 8) & 255, n & 255];
    const chunk = (type, data) => { const len = be32(data.length), td = [...type].map(c => c.charCodeAt(0)), body = Uint8Array.from([...td, ...data]), crc = be32(crc32(body)); return Uint8Array.from([...len, ...body, ...crc]); };
    /* a valid zlib stream built from stored (uncompressed) deflate blocks: no compression library needed */
    function zlibStore(raw) {
        const out = [0x78, 0x01];
        for (let i = 0; i < raw.length || i === 0; i += 65535) {
            const n = Math.min(65535, raw.length - i), last = i + n >= raw.length;
            out.push(last ? 1 : 0, n & 255, n >> 8, ~n & 255, (~n >> 8) & 255);
            for (let j = 0; j < n; j++) out.push(raw[i + j]);
            if (last) break;
        }
        const ad = be32(adler(raw)); out.push(...ad); return Uint8Array.from(out);
    }
    K.png = (w, h, rgba) => {
        const raw = new Uint8Array(h * (w * 4 + 1));
        for (let y = 0; y < h; y++) { raw[y * (w * 4 + 1)] = 0; raw.set(rgba.subarray(y * w * 4, (y + 1) * w * 4), y * (w * 4 + 1) + 1); }
        const ihdr = Uint8Array.from([...be32(w), ...be32(h), 8, 6, 0, 0, 0]);
        const parts = [Uint8Array.from([137, 80, 78, 71, 13, 10, 26, 10]), chunk('IHDR', ihdr), chunk('IDAT', zlibStore(raw)), chunk('IEND', [])];
        const n = parts.reduce((s, p) => s + p.length, 0), out = new Uint8Array(n); let o = 0; for (const p of parts) { out.set(p, o); o += p.length; } return out;
    };
    /* read a PNG the library ships: 8-bit grey / RGB / indexed / RGBA, all five row filters */
    K.readPng = bytes => {
        const zlib = need('zlib'), u8 = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes);
        let o = 8, w = 0, h = 0, depth = 8, ctype = 6, pal = null, trns = null; const idat = [];
        while (o < u8.length) {
            const len = (u8[o] << 24 | u8[o + 1] << 16 | u8[o + 2] << 8 | u8[o + 3]) >>> 0, type = String.fromCharCode(...u8.subarray(o + 4, o + 8)), data = u8.subarray(o + 8, o + 8 + len);
            o += 12 + len;
            if (type === 'IHDR') { w = data[0] << 24 | data[1] << 16 | data[2] << 8 | data[3]; h = data[4] << 24 | data[5] << 16 | data[6] << 8 | data[7]; depth = data[8]; ctype = data[9]; }
            else if (type === 'PLTE') pal = data; else if (type === 'tRNS') trns = data; else if (type === 'IDAT') idat.push(data); else if (type === 'IEND') break;
        }
        if (depth !== 8) throw new Error('Only 8-bit PNGs can be prerendered (this one is ' + depth + '-bit).');
        const chans = { 0: 1, 2: 3, 3: 1, 4: 2, 6: 4 }[ctype]; if (!chans) throw new Error('Unknown PNG colour type ' + ctype);
        const raw = new Uint8Array(zlib.inflateSync(Buffer.concat(idat.map(d => Buffer.from(d)))));
        const stride = w * chans, px = new Uint8Array(w * h * 4);
        /* The PNG filters look at the previous row in the file's own channel layout (that row is already the
           unfiltered RGB/RGBA line, not the 4-byte-per-pixel output), so keep it separately. Reading it out of the
           RGBA buffer at a channel index sheared the picture into colour noise. */
        let prevLine = new Uint8Array(stride);
        for (let y = 0; y < h; y++) {
            const ft = raw[y * (stride + 1)], line = raw.subarray(y * (stride + 1) + 1, y * (stride + 1) + 1 + stride);
            for (let i = 0; i < stride; i++) {
                const a = i >= chans ? line[i - chans] : 0, b = prevLine[i], c = i >= chans ? prevLine[i - chans] : 0;
                let v = line[i];
                if (ft === 1) v += a; else if (ft === 2) v += b; else if (ft === 3) v += (a + b) >> 1;
                else if (ft === 4) { const p = a + b - c, pa = Math.abs(p - a), pb = Math.abs(p - b), pc = Math.abs(p - c); v += pa <= pb && pa <= pc ? a : pb <= pc ? b : c; }
                line[i] = v & 255;
            }
            for (let x = 0; x < w; x++) {
                const s = x * chans, d = (y * w + x) * 4;
                if (ctype === 6) { px[d] = line[s]; px[d + 1] = line[s + 1]; px[d + 2] = line[s + 2]; px[d + 3] = line[s + 3]; }
                else if (ctype === 2) { px[d] = line[s]; px[d + 1] = line[s + 1]; px[d + 2] = line[s + 2]; px[d + 3] = 255; }
                else if (ctype === 0) { px[d] = px[d + 1] = px[d + 2] = line[s]; px[d + 3] = 255; }
                else if (ctype === 4) { px[d] = px[d + 1] = px[d + 2] = line[s]; px[d + 3] = line[s + 1]; }
                else { const ix = line[s] * 3; px[d] = pal[ix]; px[d + 1] = pal[ix + 1]; px[d + 2] = pal[ix + 2]; px[d + 3] = trns && line[s] < trns.length ? trns[line[s]] : 255; }
            }
            prevLine.set(line);
        }
        return { w, h, data: px };
    };
    /* a 'lib:path' reference -> the image on disk (node) / decoded from the library data URL (browser) */
    K.image = ref => {
        if (!ref) return null;
        if (ref.startsWith('data:')) { const b = Buffer.from(ref.slice(ref.indexOf(',') + 1), 'base64'); return K.readPng(new Uint8Array(b)); }
        if (ref.startsWith('lib:')) { const p = ref.slice(4); return K.readPng(need('fs').readFileSync(need('path').join(__dirname, '..', 'library', p))); }
        return null;
    };

    const blit = (dst, dw, dh, img, dx, dy, sx, sy, sw, sh, scale) => {
        if (!img) return; for (let y = 0; y < sh; y++) for (let x = 0; x < sw; x++) {
            const sxx = sx + x, syy = sy + y; if (sxx >= img.w || syy >= img.h) continue;
            const si = (syy * img.w + sxx) * 4, a = img.data[si + 3] / 255; if (!a) continue;
            for (let yy = 0; yy < scale; yy++) for (let xx = 0; xx < scale; xx++) {
                const tx = dx + x * scale + xx, ty = dy + y * scale + yy; if (tx < 0 || ty < 0 || tx >= dw || ty >= dh) continue;
                const di = (ty * dw + tx) * 4;
                dst[di] = img.data[si] * a + dst[di] * (1 - a); dst[di + 1] = img.data[si + 1] * a + dst[di + 1] * (1 - a); dst[di + 2] = img.data[si + 2] * a + dst[di + 2] * (1 - a); dst[di + 3] = 255 * a + dst[di + 3] * (1 - a);
            }
        }
    };
    const frame = (w, h, rgb) => { const d = new Uint8Array(w * h * 4); for (let i = 0; i < w * h; i++) { d[i * 4] = rgb[0]; d[i * 4 + 1] = rgb[1]; d[i * 4 + 2] = rgb[2]; d[i * 4 + 3] = 255; } return d; };
    const tint = (img, w, h) => { const c = frame(w, h, [40, 60, 100]); blit(c, w, h, img, 0, 0, 0, 0, Math.min(img.w, w), Math.min(img.h, h), 1); return c; };
    /* the monster RPG's 20 theme palettes (dark, mid, light, accent), in the same order as the packer's themes */
    const MONPAL = [
        [[46, 52, 44], [96, 128, 84], [150, 176, 120], [232, 224, 176]], [[36, 56, 84], [64, 112, 152], [110, 168, 200], [230, 240, 252]],
        [[52, 40, 34], [112, 84, 60], [166, 130, 96], [240, 214, 160]], [[56, 44, 60], [110, 84, 116], [164, 132, 168], [240, 224, 244]],
        [[44, 52, 68], [92, 112, 140], [150, 176, 204], [240, 248, 255]], [[34, 46, 38], [66, 98, 70], [110, 148, 96], [206, 226, 172]],
        [[40, 36, 60], [84, 70, 120], [132, 116, 172], [236, 226, 255]], [[44, 62, 44], [104, 148, 88], [156, 192, 124], [246, 244, 196]],
        [[56, 40, 36], [126, 76, 62], [180, 118, 92], [248, 216, 180]], [[28, 30, 36], [70, 74, 84], [120, 126, 138], [214, 220, 230]],
        [[30, 50, 62], [68, 116, 138], [118, 170, 190], [232, 246, 250]], [[46, 46, 50], [104, 104, 112], [158, 158, 166], [240, 240, 244]],
        [[36, 44, 40], [78, 104, 84], [126, 152, 118], [222, 236, 200]], [[40, 34, 56], [92, 70, 134], [146, 120, 190], [240, 232, 255]],
        [[60, 54, 36], [140, 122, 70], [196, 176, 110], [252, 240, 190]], [[26, 30, 34], [64, 72, 80], [110, 120, 130], [206, 214, 224]],
        [[48, 44, 44], [112, 96, 92], [166, 146, 140], [240, 232, 226]], [[24, 40, 60], [52, 92, 130], [96, 144, 186], [220, 240, 255]],
        [[32, 48, 36], [72, 108, 74], [118, 156, 112], [226, 240, 206]], [[30, 34, 40], [70, 82, 96], [120, 136, 154], [222, 234, 246]]
    ];
    /* a species drawn the way the engine draws it: a body from its plan, shaded in its palette */
    function monCreature(out, W, H, cx, cy, r, pal, shape) {
        const put = (x, y, c) => { x |= 0; y |= 0; if (x < 0 || y < 0 || x >= W || y >= H) return; const i = (y * W + x) * 4; out[i] = c[0]; out[i + 1] = c[1]; out[i + 2] = c[2]; out[i + 3] = 255; };
        const rx = shape === 4 ? r * 1.3 : shape === 7 ? r * 1.15 : r, ry = shape === 4 ? r * 0.62 : shape === 2 ? r * 1.1 : r * 0.92;
        for (let y = -ry; y <= ry; y++) for (let x = -rx; x <= rx; x++) {
            const d = (x * x) / (rx * rx) + (y * y) / (ry * ry); if (d > 1) continue;
            put(cx + x, cy + y, d > 0.72 ? pal[0] : y < -ry * 0.25 ? pal[3] : pal[1]);
        }
        /* eyes, and ears / horn for the plans that have them */
        const er = Math.max(1, r * 0.13);
        for (const s of [-1, 1]) for (let y = -er * 2; y <= er * 2; y++) for (let x = -er * 2; x <= er * 2; x++) if (x * x + y * y <= er * er * 4) put(cx + s * r * 0.33 + x, cy - r * 0.12 + y, pal[0]);
        if (shape === 9) { for (let y = 0; y < r * 0.35; y++) for (let x = -rx * 0.8; x < rx * 0.8; x++) if (y > r * 0.05) put(cx + x, cy + y, pal[0]); }
        if (shape === 1 || shape === 7) for (const s of [-1, 1]) for (let y = 0; y < r * 0.7; y++) for (let x = 0; x < r * 0.22; x++) put(cx + s * (rx * 0.55 + x), cy - ry * 0.75 - y, pal[2]);
        if (shape === 5) for (let y = 0; y < r * 1.1; y++) for (let x = -r * 0.18; x < r * 0.18; x++) put(cx + x, cy + ry + y, pal[2]);
    }
    /* the monster RPG's opening screen: the town you start in, or the battle arena on the consoles that have one */
    function composeMon(P, W, H, battle) {
        const m = P.mon, Mon = isNode ? require('./nrmon.js') : root.NRMon;
        const town = (m.towns || [])[0] || { theme: 'town' }, id = (Mon && Mon.THEME && Mon.THEME[town.theme]) || 1, pal = MONPAL[(id - 1) % MONPAL.length];
        const out = frame(W, H, pal[1]), hor = Math.round(H * (battle ? 0.46 : 0.38));
        for (let y = 0; y < hor; y++) { const c = y < hor * 0.55 ? pal[3] : pal[2]; for (let x = 0; x < W; x++) { const i = (y * W + x) * 4; out[i] = c[0]; out[i + 1] = c[1]; out[i + 2] = c[2]; } }
        for (let y = hor; y < H; y++) for (let x = 0; x < W; x++) { const i = (y * W + x) * 4, c = ((y >> 3) & 1) ? pal[0] : pal[1]; out[i] = c[0]; out[i + 1] = c[1]; out[i + 2] = c[2]; }
        if (battle) {
            /* the arena's converging floor lines, then both creatures at different depths */
            for (let y = hor; y < H; y += 6) for (let x = 0; x < W; x++) { const d = (x - W / 2) * (y - hor) / (H - hor), i = (y * W + Math.round(W / 2 + d)) * 4; if (i >= 0 && i < out.length) { out[i] = pal[2][0]; out[i + 1] = pal[2][1]; out[i + 2] = pal[2][2]; } }
            const a = (m.monsters || [])[0] || { shape: 0, tint: 4 }, b = (m.monsters || [])[24] || { shape: 7, tint: 9 };
            monCreature(out, W, H, W * 0.74, hor - H * 0.14, Math.max(10, W * 0.1), MONPAL[(a.tint || 0) % MONPAL.length], a.shape || 0);
            monCreature(out, W, H, W * 0.3, hor + H * 0.16, Math.max(14, W * 0.14), MONPAL[(b.tint || 0) % MONPAL.length], b.shape || 0);
        } else {
            /* the town: roofs, a road out, and the grass you walk through */
            const bx = W * 0.12, by = hor - H * 0.22, bw = W * 0.22, bh = H * 0.22, roof = pal[0];
            for (let y = 0; y < bh; y++) for (let x = 0; x < bw; x++) for (const o of [0, bw * 1.3]) { const px = bx + o + x, py = by + y, i = ((py | 0) * W + (px | 0)) * 4; if (px < W && py >= 0 && py < H) { const c = y < bh * 0.35 ? roof : pal[3]; out[i] = c[0]; out[i + 1] = c[1]; out[i + 2] = c[2]; } }
            for (let y = hor; y < H; y++) for (let x = W * 0.38; x < W * 0.62; x++) { const i = ((y | 0) * W + (x | 0)) * 4; out[i] = pal[3][0]; out[i + 1] = pal[3][1]; out[i + 2] = pal[3][2]; }
            monCreature(out, W, H, W * 0.5, H * 0.74, Math.max(9, W * 0.09), MONPAL[((m.monsters || [{}])[0].tint || 0) % MONPAL.length], (m.monsters || [{}])[0].shape || 0);
        }
        return out;
    }

    /* ================================================================== the wrestling key art
     * "Squared Circle Icons" opens the way a late-1990s cartridge did: the game's own low-poly ring,
     * arena and cast, rendered by the same software 3D (NR3D) and character (NRAnim) pipeline the match
     * uses, then framed like a period title screen (logo, PRESS START, licence line). This is a render of
     * the project's own models rather than an illustration, so a recoloured arena, a renamed wrestler or a
     * renamed game changes what the screen shows.
     */
    const wrestlingKitModule = () => { try { const W = isNode ? require('./nrwrestling64.js') : root.NRWrestling64; return W && W.DEFAULT ? W : null; } catch (e) { return null; } };
    /* the pixel helpers the key art and the flat poster share */
    const BAYER4 = [[0, 8, 2, 10], [12, 4, 14, 6], [3, 11, 1, 9], [15, 7, 13, 5]];
    const bayer = (x, y) => (BAYER4[y & 3][x & 3] + 0.5) / 16;
    const c8 = v => v < 0 ? 0 : v > 255 ? 255 : v;
    const mixc = (a, b, t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
    const dith = (v, x, y, levels) => { const s = c8(v) / 255 * (levels - 1), f = Math.floor(s); return c8(Math.round((f + (s - f > bayer(x, y) ? 1 : 0)) * 255 / (levels - 1))); };
    const dp = (out, W, H, x, y, c) => { x = Math.round(x); y = Math.round(y); if (x < 0 || y < 0 || x >= W || y >= H) return; const i = (y * W + x) * 4; out[i] = c8(c[0]); out[i + 1] = c8(c[1]); out[i + 2] = c8(c[2]); out[i + 3] = 255; };
    const polyEach = (W, H, pts, cb) => {
        let top = H, bot = 0; for (const p of pts) { top = Math.min(top, p[1]); bot = Math.max(bot, p[1]); }
        for (let y = Math.max(0, Math.floor(top)); y <= Math.min(H - 1, Math.ceil(bot)); y++) {
            const xs = [];
            for (let i = 0; i < pts.length; i++) { const a = pts[i], b = pts[(i + 1) % pts.length]; if ((a[1] <= y && b[1] > y) || (b[1] <= y && a[1] > y)) xs.push(a[0] + (y - a[1]) / (b[1] - a[1]) * (b[0] - a[0])); }
            xs.sort((p, q) => p - q);
            for (let k = 0; k + 1 < xs.length; k += 2) for (let x = Math.round(xs[k]); x <= Math.round(xs[k + 1]); x++) cb(x, y);
        }
    };
    const glyphsOf = t => [...String(t).toUpperCase()].map(ch => (FONT[ch] || FONT[' ']).split(','));
    const textW = (t, s) => String(t).length * 6 * s - s;
    /* the 5x7 font as chunky logo type: a hard shadow pass, an outline pass, then the gold band fill */
    const drawGlyphs = (out, W, H, text, x0, y0, s, pad, colOf) => {
        const bits = glyphsOf(text); let x = x0;
        for (let k = 0; k < bits.length; k++) {
            const rows = bits[k];
            for (let ry = 0; ry < 7; ry++) for (let rx = 0; rx < 5; rx++) if (rows[ry][rx] === '1') {
                const c = typeof colOf === 'function' ? colOf(ry) : colOf;
                for (let yy = -pad; yy < s + pad; yy++) for (let xx = -pad; xx < s + pad; xx++) dp(out, W, H, x + rx * s + xx, y0 + ry * s + yy, c);
            }
            x += 6 * s;
        }
    };

    const Wrestling3D = () => {
        try { return { R: isNode ? require('./nr3d.js') : root.NR3D, A: isNode ? require('./nranim.js') : root.NRAnim, Aki: isNode ? require('./nraki.js') : root.NRAki }; } catch (e) { return null; }
    };

    function composeFight(P, W, H) {
        const u = H / 240, WM = wrestlingKitModule();
        const cfg = (P && P.wrestle && P.wrestle.n64) || (WM ? WM.DEFAULT() : { colors: {}, arena: 0, matchType: 0 });
        const c5 = v => (WM && WM.col8x3 ? WM.col8x3(v || [8, 8, 12]) : (v || [8, 8, 12]).map(x => x <= 31 ? Math.round(x * 255 / 31) : x));
        const raw = cfg.colors || {}, mat = c5(raw.mat), apron = c5(raw.apron), rope = c5(raw.rope), post = c5(raw.ring);
        const arena = cfg.arena | 0, gold = [246, 196, 74], cream = [255, 246, 214], ink = [10, 8, 14];
        const title = String((P && P.meta && P.meta.title) || cfg.title || 'Squared Circle Icons').toUpperCase();
        const cast = ((P && P.cast && P.cast.length ? P.cast : (P && P.wrestle && P.wrestle.roster) || [])).slice(0, 4);
        const out = frame(W, H, [8, 8, 14]);
        const M3 = Wrestling3D();
        /* the flat fallback is only for a window with no 3D modules: same logo and framing, no cast */
        if (!M3 || !M3.R || !M3.A) return composeFightPoster(out, W, H, title, arena, mat, apron, rope, post, gold, cream);

        /* ---- 1. the arena, the ring and the cast, drawn by the engine's own software 3D ---- */
        const R3 = M3.R.create(W, H); R3.fx = true; R3.sun = true;
        const camX = 0, camY = 2.7, camZ = 7.6;
        R3.begin({ x: camX, y: camY, z: camZ, yaw: Math.atan2(-camX, -camZ), pitch: Math.atan2(1.4 - camY, camZ), fov: 1.02 },
            { top: [17, 18, 34], bottom: [58, 45, 48], fog: arena === 1 ? [58, 56, 62] : [24, 22, 34], fogNear: 17, fogFar: 65, ambient: arena === 1 ? 0.82 : 0.66 });
        R3.floor(-24, -24, 24, 24, 0, [52, 50, 56], [41, 40, 46], 2);
        const feel = cfg.feel || {};
        /* the crowd: four rising tiers, some standing, signs and the odd camera flash */
        if (cfg.crowd !== 0) for (let r = 0; r < 4; r++) {
            const yy = 0.72 + r * 0.6, zz = -7.2 - r * 0.9;
            for (let x = -10; x <= 10; x += 1.2) {
                R3.box(x, yy - 0.55, zz, 0.7, 0.8, 0.5, [31 + r * 9, 29 + r * 8, 43 + r * 9]);
                const tall = ((x * 7 + r * 13) % 4 === 0) ? 0.08 : 0;
                R3.sphere(x, yy + 0.24 + tall, zz, 0.21, [128 + r * 14, 104 + r * 11, 92 + r * 9], 3, 6);
                if (feel.signs === true && ((x * 3 + r * 5) % 11 === 0)) R3.box(x, yy + 0.52, zz + 0.18, 0.55, 0.32, 0.03, (r & 1) ? [188, 62, 62] : [216, 206, 186]);
                if (feel.lights !== false && ((x * 5 + r * 3) % 17 === 0)) R3.box(x, yy + 0.3, zz + 0.2, 0.07, 0.07, 0.07, [255, 252, 226]);
            }
        }
        /* the stage behind the crowd: ramp, posts and the big screen */
        R3.box(0, 3.1, -12.1, 14, 5.2, 0.5, [19, 21, 33]);
        if (cfg.logo !== 0) {
            R3.box(0, 4.5, -11.78, 7.6, 2.4, 0.1, [186, 132, 38]);
            R3.box(0, 4.52, -11.7, 6.8, 1.7, 0.04, [30, 22, 16]);
            for (let i = 0; i < 3; i++) R3.box(0, 4.95 + i * 0.32, -11.66, 5.6 - i * 0.4, 0.16, 0.02, i === 1 ? [40, 30, 20] : [200, 150, 50]);
        }
        if (feel.rig !== false) {
            R3.box(0, 6.4, -8.6, 15, 0.22, 0.3, [26, 28, 40]);
            for (const lx of [-4.6, -1.6, 1.6, 4.6]) R3.prism(lx, 5.9, -8.6, 0.34, 0.5, 8, [42, 44, 56], 0.22);
        }
        if (feel.ramp !== false) {
            R3.box(0, 0, -7.4, 4.2, 0.1, 5.2, [36, 34, 42]);
            R3.box(-2.25, 0, -7.4, 0.16, 1.0, 5.2, [22, 24, 34]);
            R3.box(2.25, 0, -7.4, 0.16, 1.0, 5.2, [22, 24, 34]);
        }
        /* the ring: apron, mat, centre logo, turnbuckle pads and the ropes that sag */
        R3.box(0, 0, 0, 11.2, 0.44, 11.2, apron);
        R3.box(0, 0.44, 0, 9.7, 0.16, 9.7, mat);
        for (let i = 0; i < 9; i++) R3.box(-4.4 + i * 1.1, 0.62, 0, 0.05, 0.012, 9.2, i % 2 ? [226, 222, 212] : [176, 38, 42]);
        if (feel.matLogo !== false) {
            R3.prism(0, 0.61, 0, 1.5, 0.012, 20, [152, 120, 44]);
            R3.prism(0, 0.62, 0, 1.05, 0.012, 20, mat);
        }
        for (const sx of [-4.95, 4.95]) for (const sz of [-4.95, 4.95]) {
            R3.box(sx, 0.44, sz, 0.34, 2.8, 0.34, post);
            R3.box(sx, 0.44, sz, 0.5, 0.22, 0.5, apron);
            R3.box(sx, 1.02, sz, 0.52, 0.5, 0.52, rope);
            R3.box(sx, 1.62, sz, 0.52, 0.5, 0.52, rope);
        }
        for (let k = 0; k < 3; k++) {
            const yy = 0.94 + k * 0.5;
            for (const [rx, rz, sideways] of [[0, -5, 1], [0, 5, 1], [-5, 0, 0], [5, 0, 0]]) for (let s = -1; s <= 1; s++) {
                const sag = s === 0 ? 0.05 : 0;
                if (sideways) R3.box(s * 3.28, yy - sag, rz, 3.3, 0.075, 0.075, rope);
                else R3.box(rx, yy - sag, s * 3.28, 0.075, 0.075, 3.3, rope);
            }
        }
        /* ring steps, the commentary table with its monitors, the barricades */
        R3.box(6.6, 0, 0, 1.5, 0.7, 2.3, [42, 44, 54]);
        R3.box(6.6, 0.7, 0, 1.1, 0.2, 1.9, [54, 56, 68]);
        R3.box(-7.0, 0, 2.6, 2.9, 0.78, 1.2, [28, 30, 42]);
        R3.box(-7.0, 0.78, 2.6, 2.9, 0.08, 1.3, [88, 60, 38]);
        R3.box(-7.6, 0.86, 2.6, 0.5, 0.34, 0.06, [40, 90, 110]);
        R3.box(-6.4, 0.86, 2.6, 0.5, 0.34, 0.06, [40, 90, 110]);
        if (feel.barricades !== false) for (const [bx, bz, rot] of [[0, -6.6, 0], [-6.6, 0, 1], [6.6, 0, 1]]) {
            for (let i = -3; i <= 3; i++) R3.box(bx + (rot ? 0 : i * 1.5), 0, bz + (rot ? i * 1.5 : 0), rot ? 0.08 : 1.3, 0.95, rot ? 1.3 : 0.08, [66, 66, 80]);
            R3.box(bx, 0.62, bz, rot ? 0.1 : 9.4, 0.1, rot ? 9.4 : 0.1, [116, 116, 136]);
        }
        if (arena === 2) for (let i = -5; i <= 5; i++) {
            R3.box(i, 1.8, -5.06, 0.025, 1.8, 0.025, [95, 95, 105]); R3.box(i, 1.8, 5.06, 0.025, 1.8, 0.025, [95, 95, 105]);
            R3.box(-5.06, 1.8, i, 0.025, 1.8, 0.025, [95, 95, 105]); R3.box(5.06, 1.8, i, 0.025, 1.8, 0.025, [95, 95, 105]);
        }
        /* the cast, posed on the apron for the title screen, in each character's own colours */
        const H_STY = ['short', 'long', 'bun', 'curly', 'bald', 'mohawk', 'ponytail', 'crewcut'];
        const look = (c, i) => {
            if (M3.Aki && M3.Aki.style) return M3.Aki.style(c);
            const hex = (h, fb) => [1, 3, 5].map(k => parseInt(String(h || fb).slice(k, k + 2), 16) || 0);
            const pick = (pal, v, fb) => {
                if (!pal) return hex(fb);
                const h = pal[((v | 0) % pal.length + pal.length) % pal.length];
                return typeof h === 'string' && h[0] === '#' ? hex(h, fb) : (h || [120, 90, 70]);
            };
            return {
                skin: pick(WM && WM.SKIN, c.skin, '#b07a52'), hair: pick(WM && WM.HAIR, c.hairc, '#2a1c14'),
                hairStyle: H_STY[((c.hair | 0) % 8 + 8) % 8], shirt: pick(WM && WM.TRUNKS, c.pants, '#b03a3a'),
                pants: pick(WM && WM.TRUNKS, c.pants, '#b03a3a'), shoes: pick(WM && WM.BOOTS, c.boots, '#2a2a34'),
                height: c.height || 1, bulk: c.build || 1, eye: [60, 44, 30]
            };
        };
        for (let i = 0; i < 2; i++) {
            const c = cast[i] || cast[0] || { name: 'Wrestler ' + (i + 1) }, s = i ? 1 : -1;
            let a = null;
            try { a = M3.A.actor(look(c, i), 90 + i); } catch (e) { a = null; }
            if (!a) continue;
            a.x = s * 1.28; a.z = 3.15; a.y = 0.62; a.yaw = s * 0.12;   // square to the camera, angled a little toward the middle
            a.noIdle = true;                                     // a title-screen pose, not a life idle
            a.update(0.016, { speed: 0, grounded: true, yaw: a.yaw });
            /* the pose is written straight onto the actor, the way the match renderer sets a held or stunned
             * wrestler: one flexing, one with his arms folded, both squared up to the camera */
            if (i === 0) { a.pose.aLr = 1.2; a.pose.aRr = 1.2; a.pose.aLe = 1.8; a.pose.aRe = 1.8; a.pose.aLp = 0.1; a.pose.aRp = 0.1; a.pose.jaw = 0.32; a.pose.brow = -0.3; }
            else { a.pose.aLp = 1.0; a.pose.aLe = 2.1; a.pose.aLr = -0.55; a.pose.aRp = 1.0; a.pose.aRe = 2.1; a.pose.aRr = -0.55; }
            a.pose.lean += -0.06; a.pose.twist = -s * 0.1; a.pose.hy = -s * 0.16; a.pose.roll = s * 0.03;
            try { M3.A.draw(R3, a, { lod: 0 }); } catch (e) { }
        }
        /* the same vignette and dither the match render ends with, then the frame itself */
        let buf = null;
        try { buf = R3.end(); } catch (e) { buf = null; }
        if (buf) for (let i = 0; i < out.length && i < buf.length; i++) out[i] = buf[i];

        /* ---- 2. the period title framing over the capture: letterbox, logo, PRESS START, licence ---- */
        const bar = Math.round(H * 0.0417);
        for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
            const edge = y < bar || y >= H - bar, i = (y * W + x) * 4;
            const k = y < bar ? 0.28 + 0.72 * (y / bar) : y >= H - bar ? 0.28 + 0.72 * ((H - y) / bar) : 1;
            out[i] = out[i] * k; out[i + 1] = out[i + 1] * k; out[i + 2] = out[i + 2] * k;
        }
        const words = title.split(/\s+/).filter(Boolean);
        const fit = t => Math.max(1, Math.min(3, Math.floor((W * 0.78) / (String(t).length * 6))));
        let lines = [title];
        if (words.length > 1) {
            let best = null;
            for (let k = 1; k < words.length; k++) {
                const a = words.slice(0, k).join(' '), b = words.slice(k).join(' '), score = Math.max(a.length, b.length);
                if (!best || score < best.score) best = { score, lines: [a, b] };
            }
            if (Math.min(fit(best.lines[0]), fit(best.lines[1])) > fit(title)) lines = best.lines;
        }
        const ls = Math.max(1, Math.min(3, Math.min(...lines.map(fit))));
        const blockH = lines.length * 7 * ls + (lines.length - 1) * 2 * ls;
        let ly = Math.round(bar + 4 + (H * 0.3 - blockH) / 2);
        for (const line of lines) {
            const lx = Math.round((W - textW(line, ls)) / 2);
            drawGlyphs(out, W, H, line, lx + ls, ly + ls, ls, 0, [16, 8, 10]);
            drawGlyphs(out, W, H, line, lx, ly, ls, Math.max(1, Math.round(ls * 0.5)), [44, 20, 16]);
            drawGlyphs(out, W, H, line, lx, ly, ls, 0, ry => ry < 2 ? cream : ry < 5 ? gold : [176, 112, 26]);
            ly += 9 * ls;
        }
        const ps = H >= 220 ? 2 : 1, label = 'PRESS START';
        const pw = textW(label, ps), px = Math.round((W - pw - 8 * ps) / 2), py = Math.round(H * 0.815);
        polyEach(W, H, [[px, py - 3 * ps], [px + 5 * ps, py - 3 * ps + 3.5 * ps], [px, py - 3 * ps + 7 * ps]], (x, y) => dp(out, W, H, x, y, gold));
        drawGlyphs(out, W, H, label, px + 8 * ps + ps, py + ps, ps, 0, [12, 10, 16]);
        drawGlyphs(out, W, H, label, px + 8 * ps, py, ps, 0, _ry => [236, 240, 250]);
        const sign = '© 1998 NOTAREAL GAMES', ss = 1, tw = textW(sign, ss), sx = Math.round((W - tw) / 2), sy = Math.round(H * 0.9);
        if (tw < W - 8) {
            for (let y = sy - 2; y < sy + 9; y++) for (let x = sx - 3; x < sx + tw + 3; x++) {   // a dark plate keeps the small print legible over the ring
                if (x < 0 || y < 0 || x >= W || y >= H) continue;
                const i = (y * W + x) * 4; out[i] *= 0.3; out[i + 1] *= 0.3; out[i + 2] *= 0.3;
            }
            drawGlyphs(out, W, H, sign, sx, sy, ss, 0, [186, 192, 210]);
        }
        for (let k = 0; k < 2; k++) {
            const c = k ? H - 2 : 1;
            for (let x = 2; x < W - 2; x++) dp(out, W, H, x, c, k ? ink : gold);
            for (let y = 1; y < H - 1; y++) { dp(out, W, H, 2, y, k ? ink : gold); dp(out, W, H, W - 3, y, k ? ink : gold); }
        }
        return out;
    }

    /* the flat opening screen for a window with no 3D modules: the same logo and frame on a dithered arena */
    function composeFightPoster(out, W, H, title, arena, mat, apron, rope, post, gold, cream) {
        const skyTop = arena === 1 ? [104, 120, 158] : arena === 2 ? [26, 18, 22] : [34, 26, 64], skyBot = arena === 1 ? [60, 64, 78] : [8, 8, 15];
        for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
            let c = mixc(skyTop, skyBot, Math.pow(y / H, 0.8));
            const gx = (x - W * 0.5) / (W * 0.64), gy = (y - H * 0.17) / (H * 0.58), g = Math.max(0, 1 - Math.sqrt(gx * gx + gy * gy));
            c = mixc(c, [255, 232, 178], Math.pow(g, 1.7) * (arena === 1 ? 0.16 : 0.46));
            const vx = (x - W * 0.5) / (W * 0.72), vy = (y - H * 0.46) / (H * 0.82), v = Math.min(1, Math.sqrt(vx * vx + vy * vy));
            c = mixc(c, [6, 6, 13], Math.pow(v, 2.3) * 0.92);
            dp(out, W, H, x, y, [dith(c[0], x, y, 16), dith(c[1], x, y, 16), dith(c[2], x, y, 16)]);
        }
        const words = title.split(/\s+/).filter(Boolean), fit = t => Math.max(1, Math.min(3, Math.floor((W * 0.78) / (String(t).length * 6))));
        let lines = [title];
        if (words.length > 1) {
            let best = null;
            for (let k = 1; k < words.length; k++) {
                const a = words.slice(0, k).join(' '), b = words.slice(k).join(' '), score = Math.max(a.length, b.length);
                if (!best || score < best.score) best = { score, lines: [a, b] };
            }
            if (Math.min(fit(best.lines[0]), fit(best.lines[1])) > fit(title)) lines = best.lines;
        }
        const ls = Math.max(1, Math.min(3, Math.min(...lines.map(fit)))), blockH = lines.length * 7 * ls + (lines.length - 1) * 2 * ls;
        let ly = Math.round(H * 0.06 + (H * 0.3 - blockH) / 2);
        for (const line of lines) {
            const lx = Math.round((W - textW(line, ls)) / 2);
            drawGlyphs(out, W, H, line, lx + ls, ly + ls, ls, 0, [16, 8, 10]);
            drawGlyphs(out, W, H, line, lx, ly, ls, Math.max(1, Math.round(ls * 0.5)), [44, 20, 16]);
            drawGlyphs(out, W, H, line, lx, ly, ls, 0, ry => ry < 2 ? cream : ry < 5 ? gold : [176, 112, 26]);
            ly += 9 * ls;
        }
        const ps = H >= 220 ? 2 : 1, label = 'PRESS START', pw = textW(label, ps);
        drawGlyphs(out, W, H, label, Math.round((W - pw) / 2), H - Math.round(14 * H / 240), ps, 0, [236, 240, 250]);
        for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) { const bar = Math.round(H * 0.045); if (y < bar || y >= H - bar) { const i = (y * W + x) * 4; out[i] *= 0.3; out[i + 1] *= 0.3; out[i + 2] *= 0.3; } }
        return out;
    }
    function composeScreen(P, kit, levelIndex) {
        const [W, H] = kit.screen, out = frame(W, H, [58, 74, 110]);
        /* the wrestling starters open on their own pre-rendered key art, not the platformer backdrop */
        if (kit.genre === 'wrestling') return composeFight(P, W, H);
        let bg = null; try { bg = K.image(P && P.background); } catch (e) { bg = null; }
        if (!bg && P && P.assets) { try { bg = K.image(P.assets.sky); } catch (e) { bg = null; } }
        if (bg) { const s = Math.max(1, Math.ceil(Math.max(W / bg.w, H / bg.h))); for (let y = 0; y < H; y += bg.h * s) for (let x = 0; x < W; x += bg.w * s) blit(out, W, H, bg, x, y, 0, 0, bg.w, bg.h, s); }
        const L = P && P.levels && P.levels[levelIndex | 0];
        if (L && P.tileset) {
            let ts = null; try { ts = K.image(P.tileset.image); } catch (e) { ts = null; }
            const cols = P.tileset.cols || [], camY = Math.max(0, Math.min((L.h || 12) * 16 - H, 0));
            for (let my = 0; my < L.h; my++) for (let mx = 0; mx < Math.min(L.w, Math.ceil(W / 16) + 1); mx++) {
                const t = L.map[my * L.w + mx]; if (!t) continue; const tile = cols[t] || 0;
                if (ts) blit(out, W, H, ts, mx * 16, my * 16 - camY, tile * 16, 0, 16, 16, 1);
                else { const c = [[0, 0, 0], [104, 168, 96], [96, 96, 160], [200, 90, 80]][tile % 4]; for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) { const d = ((my * 16 + y - camY) * W + mx * 16 + x) * 4; if (d >= 0 && d < out.length) { out[d] = c[0]; out[d + 1] = c[1]; out[d + 2] = c[2]; } } }
            }
            const st = (L.objects || []).find(o => o.type === 'start') || { x: 2, y: 8 };
            let hero = null; try { hero = P.sprites && P.sprites.hero ? K.image(P.sprites.hero.image) : null; } catch (e) { hero = null; }
            if (hero) blit(out, W, H, hero, st.x * 16, st.y * 16 - camY, 0, 0, Math.min(16, hero.w), Math.min(32, hero.h), 1);
        } else if (P && P.assets) {
            const land = (() => { try { return K.image(P.assets.land); } catch (e) { return null; } })();
            if (land) for (let x = 0; x < W; x += land.w) for (let y = Math.floor(H * 0.66 / land.h) * land.h; y < H; y += land.h) blit(out, W, H, land, x, y, 0, 0, land.w, land.h, 1);
        }
        return out;
    }
    K.prerender = (P, opts = {}) => {
        const kit = (P && P.kit && K.get(P.kit.engine)) || K.get(opts.engine) || K.KITS[0];
        const [w, h] = kit.screen;
        if (P && P.mon) return { w, h, rgba: composeMon(P, w, h, opts.battle !== false), png: K.png(w, h, composeMon(P, w, h, opts.battle !== false)), engine: kit.id };
        const rgba = composeScreen(P, kit, opts.level | 0);
        return { w, h, rgba, png: K.png(w, h, rgba), engine: kit.id };
    };
    K.sheet = P => {
        const sp = K.sprites(P).map(s => { try { return Object.assign({}, s, { img: K.image(s.ref) }); } catch (e) { return null; } }).filter(Boolean);
        const W = 384, H = 96, rgba = new Uint8Array(W * H * 4), cell = 48; let n = 0;
        for (const s of sp) {
            const im = s.img || tint(null, 1, 1); const cx = (n % 8) * cell, cy = Math.floor(n / 8) * cell;
            for (let y = 0; y < cell; y++) for (let x = 0; x < cell; x++) { const i = ((cy + y) * W + cx + x) * 4; rgba[i] = 34; rgba[i + 1] = 40; rgba[i + 2] = 52; rgba[i + 3] = 255; }
            if (im) blit(rgba, W, H, im, cx, cy, 0, 0, Math.min(cell, s.w * Math.min(s.frames, 3)), Math.min(cell, s.h), 1);
            n++;
        }
        return { w: W, h: H, rgba, png: K.png(W, H, rgba), sprites: sp.length };
    };
    /* 5x7 capitals + digits + a little punctuation, enough for a title card */
    const FONT = { A: '01110,10001,10001,11111,10001,10001,10001', B: '11110,10001,11110,10001,10001,10001,11110', C: '01111,10000,10000,10000,10000,10000,01111', D: '11110,10001,10001,10001,10001,10001,11110', E: '11111,10000,11110,10000,10000,10000,11111', F: '11111,10000,11110,10000,10000,10000,10000', G: '01111,10000,10000,10111,10001,10001,01111', H: '10001,10001,11111,10001,10001,10001,10001', I: '11111,00100,00100,00100,00100,00100,11111', J: '00111,00010,00010,00010,10010,10010,01100', K: '10001,10010,10100,11000,10100,10010,10001', L: '10000,10000,10000,10000,10000,10000,11111', M: '10001,11011,10101,10001,10001,10001,10001', N: '10001,11001,10101,10011,10001,10001,10001', O: '01110,10001,10001,10001,10001,10001,01110', P: '11110,10001,10001,11110,10000,10000,10000', Q: '01110,10001,10001,10001,10101,10010,01101', R: '11110,10001,10001,11110,10100,10010,10001', S: '01111,10000,10000,01110,00001,00001,11110', T: '11111,00100,00100,00100,00100,00100,00100', U: '10001,10001,10001,10001,10001,10001,01110', V: '10001,10001,10001,10001,10001,01010,00100', W: '10001,10001,10001,10101,10101,11011,10001', X: '10001,01010,00100,00100,00100,01010,10001', Y: '10001,01010,00100,00100,00100,00100,00100', Z: '11111,00001,00010,00100,01000,10000,11111', '0': '01110,10001,10011,10101,11001,10001,01110', '1': '00100,01100,00100,00100,00100,00100,01110', '2': '01110,10001,00001,00110,01000,10000,11111', '3': '11111,00010,00100,00010,00001,10001,01110', '4': '00010,00110,01010,10010,11111,00010,00010', '5': '11111,10000,11110,00001,00001,10001,01110', '6': '00110,01000,10000,11110,10001,10001,01110', '7': '11111,00001,00010,00100,01000,01000,01000', '8': '01110,10001,10001,01110,10001,10001,01110', '9': '01110,10001,10001,01111,00001,00010,01100', ' ': '00000,00000,00000,00000,00000,00000,00000', '-': '00000,00000,00000,11111,00000,00000,00000', '!': '00100,00100,00100,00100,00100,00000,00100', '.': '00000,00000,00000,00000,00000,00000,00100', ':': '00000,00100,00000,00000,00100,00000,00000' };
    const drawText = (rgba, W, H, text, x0, y0, scale, col) => {
        let x = x0; const s = Math.max(1, scale | 0);
        for (const ch of String(text).toUpperCase()) {
            const g = FONT[ch] || FONT[' ']; const rows = g.split(',');
            for (let y = 0; y < 7; y++) for (let xx = 0; xx < 5; xx++) if (rows[y][xx] === '1') for (let sy = 0; sy < s; sy++) for (let sx = 0; sx < s; sx++) {
                const px = x + xx * s + sx, py = y0 + y * s + sy; if (px < 0 || py < 0 || px >= W || py >= H) continue;
                const i = (py * W + px) * 4; rgba[i] = col[0]; rgba[i + 1] = col[1]; rgba[i + 2] = col[2]; rgba[i + 3] = 255;
            }
            x += 6 * s;
        }
        return x;
    };
    K.card = P => {
        const kit = (P && P.kit && K.get(P.kit.engine)) || K.KITS[0], [w, h] = kit.screen;
        const rgba = composeScreen(P, kit, 0), title = String((P && P.meta && P.meta.title) || kit.name).toUpperCase().slice(0, 20);
        /* the wrestling screen is already the poster: a title card would put a second logo on it, so it gets a credit bar instead */
        if (kit.genre === 'wrestling') {
            for (let i = 0; i < rgba.length; i += 4) { rgba[i] *= 0.78; rgba[i + 1] *= 0.78; rgba[i + 2] *= 0.82; }
            /* the bar covers the opening screen's PRESS START and licence line, so the card keeps one clean credit block */
            const bh = Math.max(22, Math.round(h * 0.2)), top = h - bh;
            for (let y = top; y < h; y++) for (let x = 0; x < w; x++) { const i = (y * w + x) * 4, a = y === top ? 0 : 1; rgba[i] = rgba[i] * (1 - a) + 8 * a; rgba[i + 1] = rgba[i + 1] * (1 - a) + 7 * a; rgba[i + 2] = rgba[i + 2] * (1 - a) + 12 * a; }
            for (let x = Math.round(w * 0.05); x < Math.round(w * 0.95); x++) dp(rgba, w, h, x, top, [246, 196, 74]);
            const tag = String((P && P.meta && P.meta.tagline) || '').toUpperCase().slice(0, Math.floor((w * 0.9) / 6)), stacked = !!tag && bh >= 26;
            const s = Math.max(1, Math.min(stacked ? 1 : 2, Math.floor((w * 0.9) / (title.length * 6))));
            const blockTop = top + Math.max(3, Math.round((bh - (stacked ? 16 : 7 * s)) / 2));
            drawText(rgba, w, h, title, Math.round(w * 0.05), blockTop, s, [255, 246, 214]);
            if (stacked) drawText(rgba, w, h, tag, Math.round(w * 0.05), blockTop + 7 + 9 * s, 1, [190, 200, 220]);
            return { w, h, rgba, png: K.png(w, h, rgba), title };
        }
        for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = (y * w + x) * 4; rgba[i] = rgba[i] * 0.35; rgba[i + 1] = rgba[i + 1] * 0.35; rgba[i + 2] = rgba[i + 2] * 0.45; }
        const scale = Math.max(1, Math.floor(w / (title.length * 6 + 4)));
        drawText(rgba, w, h, title, Math.round((w - title.length * 6 * scale) / 2), Math.round(h / 2 - 7 * scale), scale, [255, 255, 255]);
        const tag = String((P && P.meta && P.meta.tagline) || '').slice(0, Math.floor(w / 6));
        if (tag) drawText(rgba, w, h, tag, Math.round((w - tag.length * 6) / 2), Math.round(h / 2 + 10 * scale), 1, [190, 220, 255]);
        return { w, h, rgba, png: K.png(w, h, rgba), title };
    };
    K.dataUrl = png => 'data:image/png;base64,' + (isNode ? Buffer.from(png).toString('base64') : (() => { let s = ''; for (let i = 0; i < png.length; i += 0x8000) s += String.fromCharCode.apply(null, png.subarray(i, i + 0x8000)); return btoa(s); })());

    if (typeof module !== 'undefined') module.exports = K; else root.NREngineKit = K;
})(typeof window !== 'undefined' ? window : globalThis);
