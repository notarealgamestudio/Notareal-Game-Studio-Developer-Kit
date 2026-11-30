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
        { id: 'ds_godsim', name: 'God sim (DS)', console: 'ds', genre: 'god_sim', engine: 'godsim', makes: '12-stage evolution sim', screen: [256, 192], ext: 'nds', note: 'Tap, upgrade and pick traits from the Big Bang to the Singularity.' },
        { id: 'ds_bracelet', name: 'Bead-shop sim (DS)', console: 'ds', genre: 'crafting_sim', engine: 'bracelet', makes: 'crafting + customers + 28 days', screen: [256, 192], ext: 'nds', note: 'Beads, orders, money and days in a shop sim.' },
        { id: 'ds_world3d', name: '3D world (DS)', console: 'ds', genre: 'platformer_3d', engine: 'arcade', makes: '3D platformer, open world, shooter, survival RPG', screen: [256, 192], ext: 'nds', note: 'Sandbox 3D on the DS, with the shared sky/land/wall textures.' },
        { id: 'n64_world3d', name: '3D world (N64)', console: 'n64', genre: 'platformer_3d', engine: 'arcade', makes: 'software-rendered 3D on the N64', screen: [320, 240], ext: 'z64', note: 'The same world as the DS build, flat shaded, software rendered.' },
        { id: 'psx_world3d', name: '3D world (PlayStation)', console: 'psx', genre: 'platformer_3d', engine: 'arcade', makes: 'software-rendered 3D on the PlayStation', screen: [320, 240], ext: 'exe', note: 'The same world again as a PS-EXE.' },
        { id: 'gb_moonlight', name: 'Farm & life sim (Game Boy Color)', console: 'gbc', genre: 'farm_sim', engine: 'gb_moonlight', custom: 'moonlight', makes: 'a complete farm RPG, as an editable template', screen: [160, 144], ext: 'gbc', note: 'A finished ROM is the starter: edit its signs, neighbours, dialogue, title art, tiles, item names/values and farm map.' },
        { id: 'mini_gb', name: 'Mini engine (Game Boy)', console: 'gb', genre: 'platformer', engine: 'side2d', makes: 'platformer / RPG on the Game Boy', screen: [160, 144], ext: 'gb', note: 'The small-console engine: 4 tones, 2bpp tiles, cutscenes.' },
        { id: 'mini_gbc', name: 'Mini engine (Game Boy Color)', console: 'gbc', genre: 'platformer', engine: 'side2d', makes: 'platformer / RPG in colour on the GBC', screen: [160, 144], ext: 'gbc', note: 'The same engine with the GBC palette.' },
        { id: 'mini_nes', name: 'Mini engine (NES)', console: 'nes', genre: 'platformer', engine: 'side2d', makes: 'platformer / RPG on the NES', screen: [256, 240], ext: 'nes', note: '4 colours per tile, the NES sound driver.' },
        { id: 'mini_gba', name: 'Mini engine (GBA)', console: 'gba', genre: 'platformer', engine: 'side2d', makes: 'platformer / RPG on the GBA', screen: [240, 160], ext: 'gba', note: 'The GBA build: 256 colours, its own sound.' },
        { id: 'mini_n64', name: 'Mini engine (N64)', console: 'n64', genre: 'platformer', engine: 'side2d', makes: '2D game on the Nintendo 64', screen: [320, 240], ext: 'z64', note: '2D on the N64 through the mini engine.' },
        { id: 'mini_psx', name: 'Mini engine (PlayStation)', console: 'psx', genre: 'platformer', engine: 'side2d', makes: '2D game on the PlayStation', screen: [320, 240], ext: 'exe', note: '2D PS-EXE through the mini engine.' },
        { id: 'gbc_mon', name: 'Monster RPG (Game Boy Color)', console: 'gbc', genre: 'monster_rpg', engine: 'monrpg', makes: 'a 151-monster collection RPG on the Game Boy Color', screen: [160, 144], ext: 'gbc', note: 'The compact build: every species, town, road and hidden area, with lore text trimmed to fit 16 KB.' },
        { id: 'gba_mon', name: 'Monster RPG (Game Boy Advance)', console: 'gba', genre: 'monster_rpg', engine: 'monrpg', makes: 'a 151-monster collection RPG on the GBA', screen: [240, 160], ext: 'gba', note: 'The full colour build: procedural creatures, turn battles, catching, crests and gates, SRAM save.' },
        { id: 'nds_mon', name: 'Monster RPG (Nintendo DS)', console: 'ds', genre: 'monster_rpg', engine: 'monrpg', makes: 'a 151-monster collection RPG on the DS', screen: [256, 192], ext: 'nds', note: 'The same game on the DS top screen at 256x192.' },
        { id: 'n64_mon', name: 'Monster RPG (Nintendo 64)', console: 'n64', genre: 'monster_rpg', engine: 'monrpg', makes: 'a 151-monster collection RPG on the N64', screen: [320, 240], ext: 'z64', note: 'The same game on the N64 software renderer at 320x240.' },
        { id: 'psx_mon', name: 'Monster RPG (PlayStation)', console: 'psx', genre: 'monster_rpg', engine: 'monrpg', makes: 'a 151-monster collection RPG on the PlayStation', screen: [320, 240], ext: 'exe', note: 'The same game as a PS-EXE; building it needs PSn00bSDK.' },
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
        gba_mon: { kind: 'rom', studio: 'Monsters tab', export: 'GBA .gba', source: 'engine/monrpg/gba', checked: 'built with arm-none-eabi; header + 11 game-data sections verified', gaps: ['Not run on GBA hardware or an emulator in this checkout.'] },
        nds_mon: { kind: 'rom', studio: 'Monsters tab', export: 'DS .nds', source: 'engine/monrpg/nds', checked: 'built with BlocksDS; DS header + 11 game-data sections verified', gaps: ['No save backend on the DS port yet; the game starts fresh each boot.'] },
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
        ds_godsim: { kind: 'rom', studio: 'Cosmos tab', export: 'DS .nds', source: 'engine/godsim', checked: 'node (no hardware run)', gaps: ['The DS ROM is the 12-stage tap game; the Cell stage C source exists but the ROM was not rebuilt here.'] },
        ds_bracelet: { kind: 'rom', studio: 'Bracelets tab', export: 'DS .nds', source: 'engine/bracelet', checked: 'node + data checks', gaps: ['No save file and no 3D town on DS; bead/pattern/customer data is editable.'] },
        ds_world3d: { kind: 'rom', studio: '3D world preview', export: 'DS .nds', source: 'engine/world3d', checked: 'earlier DeSmuME runs', gaps: ['Box geometry only on DS; no store, dialogue or music; the store/frontier modes are N64/PSX-only.'] },
        n64_world3d: { kind: 'rom', studio: '3D world preview', export: 'N64 .z64', source: 'engine/w3soft', checked: 'host tests + N64 emulator', gaps: ['Software-rendered and flat-shaded; store/frontier scope is reduced; not run on real hardware here.'] },
        psx_world3d: { kind: 'rom', studio: '3D world preview', export: 'PSX .exe', source: 'engine/w3soft', checked: 'host tests + PCSX', gaps: ['Software-rendered PS-EXE (not a disc image); store/frontier scope is reduced; slow on real hardware.'] },
        gb_moonlight: { kind: 'rom', studio: 'Moonlight Holler tab', export: 'GBC .gbc', source: 'engine/gb_moonlight', checked: 'PyBoy + host data checks', gaps: ['The farm map\'s tiles and collision, dialogue, signs, tiles, palettes and item names/values are editable; the other area maps are still fixed.'] },
        mini_gb: { kind: 'rom', studio: '2D preview', export: 'GB .gb', source: 'mini/gb', checked: 'PyBoy', gaps: ['The base ROM is the platformer; race and RPG are separate GB builds.'] },
        mini_gbc: { kind: 'rom', studio: '2D preview', export: 'GBC .gbc', source: 'mini/gb', checked: 'mGBA', gaps: ['Uses the same GB engine with the GBC flag/palette; there is no separate GBC-only build.'] },
        mini_nes: { kind: 'rom', studio: '2D preview', export: 'NES .nes', source: 'mini/nes', checked: 'Mesen (audio not measured)', gaps: ['The base ROM is the platformer; race and RPG are separate NES builds.'] },
        mini_gba: { kind: 'rom', studio: '2D preview', export: 'GBA .gba', source: 'mini/gba', checked: 'mGBA (audio channels only)', gaps: ['Only the platformer GBA ROM is built; there are no GBA race/RPG builds.'] },
        mini_n64: { kind: 'rom', studio: '2D preview', export: 'N64 .z64', source: 'mini/n64', checked: 'N64 emulator (audio not measured)', gaps: ['Only the platformer ROM is built; no N64 race/RPG build; not run on real hardware.'] },
        mini_psx: { kind: 'rom', studio: '2D preview', export: 'PSX .exe', source: 'mini/psx', checked: 'PCSX (audio not measured)', gaps: ['Only the platformer ROM is built; no PSX race/RPG build; PS-EXE is not a disc image.'] },
        pc: { kind: 'host', studio: 'Browser / desktop', export: 'PC / Xbox .html', source: 'kit/*', checked: 'Chromium + host tests', gaps: ['This is an HTML game page, not a native Xbox GDK build.'] }
    };
    K.EXTRA_STATUS = [
        { id: 'psx_wrestling64', name: 'Wrestling (PlayStation)', console: 'psx', kind: 'rom-no-kit', export: 'PSX .exe', studio: 'No starter; Engines tab only', source: 'engine/wrestling64/psx', checked: 'ROM embedded; no kit test', gaps: ['The ROM is carried and exports, but Engine kits has no PlayStation wrestling starter.'] },
        { id: 'ds_basketball', name: 'Basketball (DS)', console: 'ds', kind: 'source-only', export: 'none', studio: 'No DS player', source: 'engine/basketball', checked: 'not built', gaps: ['C and data sources only; there is no .nds in this checkout. SNES basketball is the built basketball engine.'] },
        { id: 'kart_combat', name: 'Kart combat (host test)', console: 'host', kind: 'host-test', export: 'none', studio: 'No starter; test binary only', source: 'engine/kart/host_test.c + shared/kartcombat.h', checked: 'host test; no console build', gaps: ['Only a C host test that drives the shared kart-combat rules and writes a PPM frame; there is no ROM, starter or studio player. SNES kart is the built kart engine.'] },
        { id: 'frontier3d', name: 'Frontier shooter', console: 'n64/psx', kind: 'editor-rom', export: 'N64 .z64 / PSX .exe', studio: 'Frontier editor tab; no canvas player', source: 'kit/nr3d_frontier.js + engine/w3soft', checked: 'host tests; not in-studio play', gaps: ['No A.MODES entry, so there is no in-studio or PC player; it plays only in the N64/PSX soft-engine exports.'] },
        { id: 'cell', name: 'Cosmos Stage I - Cell', console: 'pc/ds', kind: 'studio-only', export: 'none yet', studio: 'Cosmos tab pool + workshop', source: 'kit/nrcell.js + engine/godsim/source/cell.c', checked: 'node tests + browser not played', gaps: ['The pool and workshop are playable on PC; the DS cell.c is source only until the DS ROM is rebuilt.'] },
        { id: 'coloring', name: 'Cuddle & Color', console: 'pc/ds', kind: 'partial-rom', export: 'DS .nds (fill only) / PC', studio: 'Coloring tab + canvas player', source: 'kit/nrcolor.js + engine/side2d COLR', checked: 'node tests; DS export decoded', gaps: ['The DS ROM is fill-only; brush, stamps, backdrops, frames and the notebook are PC-only.'] },
        { id: 'life3d', name: 'Friendship Bracelets 3D town', console: 'pc', kind: 'studio-only', export: 'PC HTML', studio: 'Bracelets tab 3D town', source: 'kit/nrlife_ui.js + nrlife.js', checked: 'host tests; not clicked in a browser', gaps: ['No DS/N64/PSX 3D-town port; the DS Bracelets ROM is the 2D shop game.'] },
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
            'ds_skate3d', 'n64_skate3d', 'ds_sigil', 'ds_godsim', 'ds_bracelet', 'ds_world3d', 'n64_world3d', 'n64_wrestling64', 'psx_world3d', 'gb_moonlight'];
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
    K.sprites = P => P && P.sprites ? Object.entries(P.sprites).map(([key, s]) => ({ key, label: SPRITE_LABEL[key] || key, ref: s.image, w: s.w, h: s.h, frames: s.frames || 1 })) : [];
    /* the sprites the player actually controls in this engine, so the editor can say what they do */
    K.spriteRoles = P => {
        const out = { hero: 'The player', coin: 'Collecting', goal: 'Winning the level', walker: 'Enemies', hopper: 'Enemies', flyer: 'Enemies' };
        return K.sprites(P).map(s => Object.assign({}, s, { role: out[s.key] || '' }));
    };

    /* ------------------------------------------------------------------ textures + backgrounds */
    K.textures = P => {
        const out = [], A = Assets();
        if (P && P.tileset && P.tileset.image) out.push({ slot: 'tileset', label: 'Tile sheet (every level is built from these tiles)', ref: P.tileset.image, w: 16, h: 16, bpp: 4, present: true, tiles: (P.tileset.cols || []).length });
        if (P && P.assets) for (const [slot, label] of [['sky', 'Skyline / backdrop texture'], ['land', 'Ground texture'], ['wall', 'Building wall texture']]) {
            const s = A && A.SLOTS ? A.SLOTS[slot] : null;
            out.push({ slot: 'assets.' + slot, label, ref: P.assets[slot] || null, w: s ? s.w : 64, h: s ? s.h : 64, bpp: s ? s.bpp : 4, present: !!P.assets[slot] });
        }
        return out;
    };
    K.backgrounds = P => {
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
        for (let y = 0; y < h; y++) {
            const ft = raw[y * (stride + 1)], line = raw.subarray(y * (stride + 1) + 1, y * (stride + 1) + 1 + stride), prev = y ? px.subarray((y - 1) * w * 4, y * w * 4) : null;
            for (let i = 0; i < stride; i++) {
                const a = i >= chans ? line[i - chans] : 0, b = prev ? prev[i] : 0, c = prev && i >= chans ? prev[i - chans] : 0;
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

    function composeScreen(P, kit, levelIndex) {
        const [W, H] = kit.screen, out = frame(W, H, [58, 74, 110]);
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
        const [w, h] = kit.screen, rgba = composeScreen(P, kit, opts.level | 0);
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
