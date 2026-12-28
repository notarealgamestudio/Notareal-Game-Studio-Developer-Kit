/* nrtemplates.js (v1.1) - one working starter for EVERY game type in the catalog (40). Each template says which engine plays it today,
 * what it can be exported as, and what to do next. Applying a template gives a project you can play immediately.
 *   T.all() / T.ids() / T.get(id)          T.apply(id, base, {title, theme, levels, seed}) -> {engine, tab, project, ...}
 * Engines: side2d (DS + SNES ROM, PC), world (DS ROM, PC; the editor builds the starter town), puzzle (DS ROM, PC), fight (DS ROM, PC),
 * arcade (nrarcade.js: PC / desktop window), music (Music tab). 3D-only genres start as their 2D version and say so. */
(function (root) {
    'use strict';
    const T = {}, node = typeof require === 'function' && typeof module !== 'undefined', cl = o => JSON.parse(JSON.stringify(o)),
        Builder = node ? require('./nrbuilder.js') : root.NRBuilder, Arcade = node ? require('./nrarcade.js') : root.NRArcade, Puzzle = node ? require('./nrpuzzle.js') : root.NRPuzzle, Fight = node ? require('./nrfight.js') : root.NRFight;
    if (node) { require('./nrgradius.js'); require('./nr3d_sandbox.js'); require('./nr3d_war.js'); require('./nr3d_store.js'); require('./nr3d_rpg.js'); require('./nrlife_data.js'); require('./nrlife.js'); require('./nrlife_ui.js'); require('./nr3dpresets.js'); }
    let CAT = null; T.setCatalog = types => { CAT = types; };
    const catalog = () => CAT || (node ? require('../presets/genres.json').types : (typeof GENRES !== 'undefined' ? GENRES.types : []));
    /* id -> [engine, kind, honest note] */
    const MAP = {
        platformer: ['side2d', 'platformer'], puzzle_platformer: ['side2d', 'puzzle_platformer'], runner: ['side2d', 'runner'], collectathon2d: ['side2d', 'collectathon2d'],
        kids_first: ['side2d', 'kids_first'],
        platformer_3d: ['arcade', 'sandbox3d', 'Real 3D platformer (classic 3D platformer style): triple jump, long jump, wall kick, ground pound, stars, coins, a stompable boss. Runs on PC / Xbox, Nintendo 64, PlayStation and DS; the 2D-only consoles cannot run it.'], sidescroller_3d: ['arcade', 'side3d', '3D side-scroller (2.5D, classic side-scrolling style): the 3D hero and physics on a single plane, a generated course whose gaps widen as you go. PC / Xbox page, or the Nintendo DS ROM Block Avenue (DS game settings tab).'],
        action_adventure: ['world', 'adventure'], monster_rpg: ['world', 'rpg'], jrpg: ['world', 'rpg'], rpg_linear: ['world', 'rpg'], open_world_2d: ['world', 'open'], open_world_3d: ['world', 'open', 'Top-down map on every console; the PlayStation and Nintendo 64 builds can walk it in a 3D view.'], farm_sim: ['world', 'farm'], survival_rpg: ['world', 'survival', 'Wasteland action RPG: settlement hub, scavenging, raiders, mutant dogs, quests with story flags, a boss, and a bunker ending.'], adventure_explore: ['world', 'open', 'Starts as the top-down world map.'],
        fighting: ['fight', 'fighting'], wrestling: ['fight', 'wrestling'], beat_em_up: ['arcade', 'brawler'],
        shooter_fps: ['fps', 'fps'], shooter_tps: ['fps', 'fps', 'Over-the-shoulder third-person shooter (V toggles first person; zoom pulls the camera in). On PC / Xbox it is the 3D warfare engine with that camera; the DS runs the same world over the shoulder too (Y toggles); N64 / PSX use the frontier western shooter.'], military_shooter: ['fps', 'military', 'Campaign missions (clear, kill, intel, extract) and a zombie round mode: switch Mode in the Arcade tab.'], rail_shooter: ['arcade', 'rail', 'cover rail shooter style: aim, shoot, hold X for cover to reload, spare the civilians, weak points and a boss. PC / Xbox page, or the Nintendo DS ROM Corridor Patrol (DS game settings tab).'],         shmup: ['arcade', 'gradius', 'The four-stage Nova Run campaign (Gradius-style): four named stages, power-ups, a boss at the end of each, and the full CMP4 campaign table in the DS ROM. Open the Arcade tab to play it or export the DS ROM / PC page; the NES, SNES and GBA console bench shows the same game at those machines\' screen sizes. Those three consoles have no native Nova Run ROM in the studio yet, so no cartridge is produced for them.'],
        job_sim: ['arcade', 'store3d', 'Third-person 3D store shift (PC / Xbox / desktop window). Nintendo 64 and PlayStation run it too, in a reduced form (no AI traffic or cutscenes); the Nintendo DS runs Odd Jobs, packed by the DS game settings tab, and the other small consoles do not have it.'], racing: ['race', 'race'], kart_racing: ['race', 'race'], vehicle_combat: ['arcade', 'combat', 'Armed lap race (armed vehicle combat / arcade kart racing items): machine gun that overheats, homing missiles, mines, pickup crates, rivals that shoot back and wreck. Plays on the PC / Xbox package, the desktop window, and as ROMs for the Nintendo DS, Nintendo 64 and PlayStation (same rules on all of them). The SNES has its own Mode 7 kart racer (kart racing template).'],
        trick_sports: ['skate', 'skate', 'Trick skating on the real 3D skate engine: 16 flips, 14 grabs, 14 grinds, 3 manuals, 7 spins and 4 special moves across third-person 3D parks, with pushing, fakie, air control and chainable combos in the studio; the DS ROM is the same 3D park design. Plays on every console in the studio and exports as a DS ROM or a PC / Xbox page; the small consoles do not have a native skate ROM yet, so they never fall back to a platformer.'], snowboarding: ['skate', 'skate', 'Snowboarding on the same 3D trick engine (snow parks, grabs, spins). DS ROM and PC / Xbox page; no small-console skate ROM yet.'], bmx: ['skate', 'skate', 'BMX on the same 3D trick engine (street, dirt and vert, peg grinds and bar tricks). DS ROM and PC / Xbox page; no small-console skate ROM yet.'], basketball: ['arcade', 'basketball', '2-on-2 street basketball: dribble, pass, shoot with odds from distance and defenders, turbo dunks, blocks, steals, shot clock, overtime. PC / Xbox / desktop window, plus a SNES ROM (.sfc) of the same 2-on-2 game. The one-player free-throw shooting game is still in the Minigames list for DS ROMs.'], baseball: ['arcade', 'baseball', 'You bat against a computer pitcher: fastball, curve and changeup, strikes, balls, outs and innings. PC / Xbox page, or the Nintendo DS ROM Sandlot Sluggers (DS game settings tab).'],
        puzzle_falling: ['arcade', 'falling'], breakout: ['arcade', 'breakout'], memory_puzzle: ['arcade', 'memory'], maze_chase: ['arcade', 'maze'], minigames: ['puzzle', 'match3'], crafting_sim: ['arcade', 'life3d'],
        city_builder: ['arcade', 'sim'], god_sim: ['arcade', 'godsim', 'Cosmos Keeper: 12 stages from the Big Bang to the Singularity (tap, upgrade, pick traits that fit each era). On the DS this exports the full Cosmos Keeper ROM.'], coloring_book: ['arcade', 'paint'], music_maker: ['music', 'music']
    };
    const RUNS = { race: ['DS ROM (3D road)', 'Super Nintendo (Mode 7 kart)', 'GBA ROM', 'Game Boy Color / Game Boy ROM', 'NES ROM', 'PlayStation (3D)', 'Nintendo 64 (3D)', 'PC / Xbox package (3D road)'], side2d: ['DS ROM', 'SNES ROM', 'GBA ROM', 'Game Boy Color / Game Boy ROM', 'NES ROM', 'PlayStation (PS-EXE)', 'Nintendo 64 ROM', 'PC / Xbox package'], world: ['DS ROM', 'GBA ROM', 'Game Boy Color / Game Boy ROM', 'NES ROM', 'PlayStation ROM', 'Nintendo 64 ROM', 'PC / Xbox package'], fps: ['DS ROM', 'GBA ROM', 'PlayStation ROM', 'Nintendo 64 ROM', 'PC / Xbox package'], skate: ['DS ROM (3D skate park)', 'PC / Xbox package', 'Desktop window (no small-console skate ROM yet)'], puzzle: ['DS ROM', 'PC / Xbox package'], fight: ['DS ROM', 'PC / Xbox package'], arcade: ['DS ROM', 'PC / Xbox package'], music: ['DS ROM (Memphis Sigil workstation)', 'Song files (WAV / .msig / MIDI)'] };
    const TABS = { fps: 'arcade', skate: 'arcade', race: 'level', side2d: 'level', world: 'world', puzzle: 'puzzle', fight: 'fight', wrestling: 'wrestling', arcade: 'arcade', music: 'sigil' };
    const STEPS = {
        side2d: ['Press Play to try the generated levels.', 'Open Levels to move platforms, enemies and coins.', 'Open Characters to give your hero a face and clothes.', 'Open Music and Sounds, then export a ROM or a PC package.'],
        world: ['Open World and press Start from town, then edit maps with the painter.', 'Put people, signs and shops on the map and give them rules.', 'Add doors between areas, then press Play world.', 'Export a DS ROM or a PC package.'],
        puzzle: ['Pick the puzzle type and colours in the Puzzle tab.', 'Press Play, then tune moves and the score goal.', 'Export a DS ROM or a PC package.'],
        fight: ['Open Fighting, rename the fighters and pick their sprites.', 'Press Play (A hit, B grab, Y block, X taunt).', 'Export a DS ROM or a PC package.'],
        arcade: ['Press Play to try the game with the keyboard or a controller.', 'Change the numbers (lives, speed, difficulty) and the colours.', 'Press Export PC to get a game page that plays offline with an Xbox controller.'],
        music: ['Open Sigil Studio: pick a starter beat (boom bap, trap, house or a Korg DS-10 demo layout).', 'Click the 8 x 16 grid, change sounds, pitch and volume, chain patterns A-E into a song.', 'Press Play, then export a DS ROM (Memphis Sigil), a WAV or a .msig project.']
    };
    STEPS.fps = STEPS.arcade;     STEPS.skate = ['Press Play and skate in 3D: Up pushes, Left/Right steer, Down brakes, hold Z then release to ollie, X flips (chain X), C grabs or grinds, Left/Right spins in the air.', 'Make it yours in the Arcade tab: pushing cadence, air control, spin speed, landing window, 3D park look, skater body, goals and the full trick book (names, points, new moves).', 'Export the DS ROM (real 3D park) or the PC / Xbox page. Other consoles play it in the studio but have no native skate ROM yet.'];
    STEPS.race = ['Open Levels: the track is already built (road, kerbs, checkpoints). Paint your own road, move the start, rivals and checkpoints.', 'Pick your console on the top bar: the PlayStation and Nintendo 64 versions drive in 3D, the others from above.', 'Export a ROM (or the PC / Xbox package with the 3D road).'];
    STEPS.getaway = ['Press Play: you start outside the garage. Z gets in the car, Up/Down drive, C handbrake, X starts a street race, R changes radio station.', 'Take a getaway job on the plaza: reach the marker before the timer, then lose the police that follow. X at the plaza buys a shrine blessing.', 'Clock in at the diner or the store (Z in the green) for a shift, fight the gym wrestler (jab, slam, stunner), skate the park (Z ollie, X flip, grind, X at the park to bank), or push the museum crates onto the plates.', 'Go armed at the warehouse: Z starts a crew shootout, X fires at the nearest crew member, R swaps weapon, Z punches anyone in reach. Every kill pays a bounty, clearing the waves pays the purse and the police come. X is a drive-by in the car, and the police pursuit is armed: the cruiser shoots at your car and PITs you at speed.', 'Plant and water crops on the farm; watered crops grow when the day turns. Fish the pond and collect the twelve relics around town.', 'Talk to the faces from the other games (Z beside them) and reach the cash goal to clear the valley.'];
    /* the studio's own named games: they sit in front of the catalogue in the Templates tab and build a whole
     * project (title screen, campaign levels, enemies, weapons, cast, timeline) in one click. */
    const EXTRA = [{
        id: 'somari_maker', name: 'Somari Maker (2D level maker)', family: 'Platformer', engine: 'maker', kind: 'maker',
        about: 'The studio\'s DS 2D level maker with fast spin-and-loop physics: paint up to eight levels with the same tiles, enemies, themes and art styles as the in-game editor, add rules in the Logic tab, then export a Nintendo DS ROM that plays them.',
        note: 'Levels you paint in the Levels (maker) tab are the engine\'s own level format and are packed into the ROM; Logic rules run inside the ROM for sounds, score and spawns. Nintendo DS only.',
        runs: ['DS ROM (real .nds)'], tab: 'maker', steps: ['Open the Maker levels tab and paint your first level: one start, one goal.', 'Press Check level to see if a player can cross it.', 'Add rules in the Logic tab (score, sounds, spawns).', 'Export the DS ROM; your levels appear in its build slots.'],
        learnsFrom: ['spin dash and loops', 'level maker tiles and themes', 'build slots'], controls: 'D-pad run, A jump, B spin, X/Y actions'
    }, {
        id: 'money_stackaz', name: 'Money Stackaz', family: 'Puzzle', engine: 'arcade', kind: 'money',
        about: 'Money Stackaz is the studio\'s falling-block puzzle: gold and pink blocks, a stack that gets faster as you clear lines, and a run that ends when the bank is full. Every piece is drawable on a 4x4 grid, so the shapes are yours; the board width and height, start speed, line goal and colours are all editable in the Puzzle tab.',
        note: 'A staple puzzle game for every console project. The Puzzle tab and the start menu both read Money Stackaz. Exports a real DS ROM and a playable PC / Xbox page; the NES, SNES, GBA and DS console bench plays the same board at those screen sizes, but only the DS gets a native ROM from the studio today.',
        runs: ['DS ROM (real .nds)', 'PC / Xbox package', 'Console bench: NES, SNES, GBA and DS'], tab: 'puzzle', steps: STEPS.puzzle,
        learnsFrom: ['falling-block puzzles', 'line-clear scoring', 'editable piece shapes'], controls: 'Left/Right move, Up rotate, Down drop, Z restart when the round ends'
    }, {
        id: 'nova_run', name: 'Nova Run (Gradius-style)', family: 'Shooter', engine: 'arcade', kind: 'gradius',
        about: 'Nova Run is the studio\'s four-stage Gradius-style space shooter: a carrier that drops power-up capsules, speed and option upgrades, stage-exclusive weapons, a named boss at the end of each stage and a full CMP4 campaign table in the DS ROM. The campaign is the game that used to be hidden behind the generic Shoot-em-up starter.',
        note: 'Play and edit it in the Arcade tab. Exports a real DS ROM (the four-stage CMP4 campaign) and a PC / Xbox page. The NES, SNES, GBA and DS console bench plays the same campaign at those screen sizes; NES, SNES and GBA have no native Nova Run ROM in the studio yet.',
        runs: ['DS ROM (real .nds, CMP4 campaign)', 'PC / Xbox package', 'Console bench: NES, SNES, GBA and DS'], tab: 'arcade', steps: STEPS.arcade,
        learnsFrom: ['four-stage campaigns', 'carrier power-ups', 'boss ladders'], controls: 'D-pad move, Z fire, C Nova Bomb'
    }, {
        id: 'bmac_goes_to_war', name: 'Modern military shooter', family: 'Shooter', engine: 'arcade', kind: 'military',
        about: 'A modern military war campaign: a title screen, four story missions through post-apocalyptic Northern California (clear the burnt suburb, wipe out the garrison holding the gutted data centre, recover the black file from the fortified store, take Fort Kane) and a zombie finale, with a briefing before each one. Each mission runs through four named areas (burnt houses, ash street, server yard, rack hall, boarded storefronts, fort Kane...) and Bmac starts it with his fists: a Tekken-style move book with four limbs (1 left punch, 2 right punch, 3 left kick, 4 right kick, f/d/b modifiers, a ten-hit string of limb buttons, uppercut, knee and elbow launchers, roundhouse, low kick, leg sweep, suplex, parry and air juggles with damage scaling on a launched enemy); the controls and the whole move list live in the tabs of the start menu (Enter), not sprayed across the HUD, until he walks over a Halo-style UNSC or Covenant weapon (MA5B assault rifle, BR55 battle rifle, M6D magnum, M90 shotgun, SRS99 sniper, M41 rocket launcher, M7 SMG, needler, plasma rifle or energy sword) lying in the area. He carries one armour ability (sprint, active camo, jet pack, armour lock, drop shield, hologram or evade, fired with Q) and climbs a killstreak ladder (UAV, care package, sentry gun, napalm strike, chopper gunner, attack dogs, spent with R) and three perk slots chosen before each mission (lightweight, scavenger, hardline, flak jacket, second chance, marathon), with regenerating shields, strafing, jumping and crouching; Sgt. Ruiz and Doyle fight beside you and Colonel Kane commands the enemy at the command post. The four are edited in Characters; the ability, the perks, the ladder and every strike are edited in the Arcade tab.',
        note: 'Runs in the Arcade tab and exports as a DS ROM or PC page. Change the title, health, mission, rounds and colours in the Arcade tab; the cast is in Characters.',
        runs: RUNS.fps, tab: TABS.fps, steps: STEPS.fps, learnsFrom: ['squad campaigns', 'shielded movement', 'named mission areas'], controls: 'Up/Down move, Left/Right turn (Shift strafes), Space jump, Ctrl crouch, Z fire, X reload, C swap weapon, V melee; unarmed plays like a 3D fighting game: 1 Z left punch, 2 X right punch, 3 C left kick, 4 V right kick, f (Up) and d (Ctrl) prefixes, hold Down to guard, 1+2 throw, b+1+3 parry. Enter opens the start menu (controls tab and move list)'
    }, {
        id: 'getaway_valley', name: 'Getaway Valley', family: 'Open world', engine: 'arcade', kind: 'getaway',
        about: 'One open-world town built out of the engines the studio already had. You start outside a garage with a car whose handling comes from the city-driving table (kit/nrphys.js), take timed getaway jobs across town and lose the police that follow; clock in for a shift at the diner, the store or the museum (the Convenience Store loop); fight the gym\'s wrestler with three moves taken from the Wrestling 64 move table; go armed at the crew warehouse, where waves of crew shoot back and every kill pays a bounty (the shooting loop from kit/nr3d_war.js); skate the park on the skate engine\'s trick values; grow Moonlight Holler\'s crops at the edge of town; race a rival for a purse; fish the pond; push the museum\'s crates onto their plates; buy a shrine blessing; find twelve Notareal relics and talk to the faces from the other games. Cash is the goal; the town, its ten places, the car, the guns, the crops, the relics and every number are data in the Getaway tab.',
        note: 'Plays in the studio and the desktop window now: the town is walkable on foot, drivable by car, skatable, and all six loops pay cash toward the goal. The DS cartridge needs this open-world engine ported to C; that is not built here (no ARM toolchain on this computer). Every number, colour, car and crop is edited in the Getaway tab.',
        runs: ['Studio / desktop window (plays now)', 'PC / Xbox package (same page)', 'DS ROM (needs the open-world engine ported - not built on this computer)'],
        tab: 'getaway', steps: STEPS.getaway, learnsFrom: ['open city streets', 'getaway driving', 'wrestling moves', 'skate trick scoring', 'job shifts', 'third-person shooting', 'farm crops'],
        controls: 'Up/Down walk or drive, Left/Right turn, C sprint or handbrake, Z act (talk, enter car, clock in, fight, plant, fish, puzzle, ollie), X wrestle slam / skate flip / shrine / race at the garage, V board or get out, Space jump, R radio in the car'
    }, {
        id: 'battle_for_rhodesia', name: 'Battle for Rhodesia: C Squadron', family: 'Shooter', engine: 'arcade', kind: 'rhodesia',
        about: 'A Call of Duty-style first-person campaign about the Rhodesian SAS C Squadron in the Rhodesian Bush War, based on real special operations. Fifteen missions run from 1977 to 1980: deep-penetration reconnaissance, bridge sabotage, raids on camps and depots, convoy and mine demolition, and the last road inside Zambia. Each mission has its own 3D map, enemy patrols and squads with cover and flanking, two issued weapons, objectives (reach, plant a charge, designate a target, eliminate hostiles, extract), a cutscene/radio script (timed lines, air strikes, resupply, extraction camera) and an optional call-in airstrike.',
        note: 'A fictionalised historical treatment. Rhodesia was an unrecognised white-minority state; the game does not endorse it, and Zimbabwe became independent in 1980. Casualty claims for these operations are disputed. Play and edit it in the C Squadron tab: missions, maps, entities, objectives, weapons, enemies, briefs and historical notes are all editable, with a live 3D view. Exports a real Nintendo DS ROM (world3d engine, RHOD campaign mode).',
        runs: ['DS ROM (real .nds, RHOD campaign)', 'Studio live preview (C Squadron tab)'], tab: 'rhodesia',
        steps: ['Press ▶ Play in the C Squadron tab to walk the selected mission map in 3D.', 'Pick a mission, then place boxes, enemies, pickups and objectives on the map or drag them.', 'Edit the mission brief, historical note, weapons and enemy table on the right.', 'Export the DS ROM and play it with DraStic or an emulator on roms/NDS.'],
        learnsFrom: ['deep reconnaissance', 'bridge demolition', 'cross-border raids', 'hold-to-plant objectives', 'call-in airstrikes'],
        controls: 'DS: D-pad move, stylus aim/look, R fire, L aim, A reload, B use/plant/designate, X weapon, Y knife, START pause. Pause > CONTROLS remaps all six actions. Preview: W/S move, A/D turn, mouse drag look, N/P mission.'
    }];
    T.all = () => EXTRA.concat(catalog().map(g => { const m = MAP[g.id] || ['arcade', 'shmup']; return { id: g.id, name: g.name, family: g.family, about: g.about, engine: m[0], kind: m[1], note: m[2] || '', runs: m[1] === 'combat' ? ['DS ROM (3D road)', 'Nintendo 64 (3D road)', 'PlayStation (3D road)', 'PC / Xbox package', 'Desktop window'] : m[1] === 'basketball' ? ['PC / Xbox package', 'Desktop window', 'Super Nintendo (SNES ROM)', 'Nintendo DS (Street Hoops ROM)'] : m[1] === 'baseball' ? ['PC / Xbox package', 'Desktop window', 'Nintendo DS (Sandlot Sluggers ROM)'] : m[1] === 'store3d' ? ['PC / Xbox package (3D)', 'Desktop window', 'Nintendo 64 (3D)', 'PlayStation (3D)', 'Nintendo DS (Odd Jobs ROM)'] : RUNS[m[0]], tab: TABS[m[0]], steps: STEPS[m[0]], learnsFrom: (g.systems || []).slice(0, 6), controls: g.controls || '' }; }));
    T.ids = () => catalog().map(g => g.id); T.get = id => T.all().find(t => t.id === id) || T.all()[0];
    const THEME_COL = { forest: ['#4ae87a', '#8b5a2b'], castle: ['#b0b0ff', '#8a2be2'], space: ['#4ae8ff', '#ff5a8a'], cave: ['#c9a66b', '#6b4a2b'], city: ['#ffd24a', '#4a9be8'], ice: ['#a8f0ff', '#4a7be8'], fire: ['#ff8a42', '#e84a4a'], ocean: ['#4ab8ff', '#2a5ae8'], desert: ['#ffcf5a', '#c8762a'], factory: ['#c0c0c0', '#e8a33d'] };
    const ARC3D = { sidescroller_3d: 'side3d', platformer_3d: 'sandbox3d', open_world_3d: 'sandbox3d', military_shooter: 'warfare3d', shooter_tps: 'warfare3d', crafting_sim: 'life3d', survival_rpg: 'rpg3d', job_sim: 'store3d' };
    T.apply = (id, base, o = {}) => {
        const t0 = T.get(id), t = (id === 'crafting_sim' && !(o.console === 'pc' || o.console === 'xbox')) ? Object.assign({}, t0, { kind: 'craft' }) : (id === 'coloring_book') ? Object.assign({}, t0, { kind: 'coloring', note: o.console === 'ds' ? 'Coloring book: 40+ hand-built pages plus your own (Coloring tab), tap any shape on the bottom screen to fill it, 24 colours, magic-hint stars, page buttons. The DS version has fill only; brush, stamps and glitter are PC/Xbox.' : 'Full coloring book: 40+ hand-built pages plus endless mandalas and stained glass, fill / brush / stamps / glitter, 24 colours, 5 fill styles, undo, mouse and touch.' }) : t0, theme = Builder.pickTheme(o.theme), title = String(o.title || ((id === 'shmup' || id === 'nova_run') ? 'Nova Run' : t.name)).slice(0, 30), col = THEME_COL[theme];
                if (id === 'battle_for_rhodesia') {
            const Pb = cl(base), RH = node ? require('./nrrhodesia.js') : root.NRRhodesia, TL = node ? require('./nrtimeline.js') : root.NRTimeline, gameTitle = 'BATTLE FOR RHODESIA: C SQUADRON';
            Pb.meta = Pb.meta || {}; Pb.meta.title = gameTitle; Pb.meta.tagline = 'Fifteen missions of the Rhodesian SAS C Squadron, 1977-1980.'; Pb.genre = 'military_shooter'; Pb.theme = theme || 'desert'; Pb.console = 'ds'; Pb.levels = [];
            Pb.rhodesia = RH.defaults(); Pb.arcade = { mode: 'rhodesia', cfg: { title: gameTitle, health: 100, shield: 0 } };
            Pb.menu = { title: gameTitle, items: [{ label: 'Start', action: 'play' }, { label: 'How to play', action: 'help' }, { label: 'Credits', action: 'credits' }], about: 'Fifteen missions of the Rhodesian SAS C Squadron: reconnaissance, bridge sabotage and cross-border raids. A fictionalised historical campaign.' };
            if (TL) Pb.timeline = [TL.step('title', { title: 'Title screen', text: gameTitle }), TL.step('arcade', { title: gameTitle, mode: 'rhodesia', cfg: Pb.arcade.cfg }), TL.step('credits', { title: 'Credits', text: gameTitle + '\nA fictionalised historical campaign.\nMade with Notareal Game Studio' })];
            return { engine: 'arcade', tab: 'rhodesia', template: t, project: Pb, note: 'Battle for Rhodesia: C Squadron. The C Squadron tab edits all fifteen missions, their maps, objectives, scripts, controls, weapons, enemies and notes; ▶ Play walks the map in 3D; Export ROM builds the DS cartridge on the world3d engine.' };
        }
        if (id === 'shmup' || id === 'nova_run') {
            const Pb = cl(base), TL = node ? require('./nrtimeline.js') : root.NRTimeline, gameTitle = 'Nova Run', cfg = Object.assign({}, Arcade.DEFAULTS.gradius, { title: gameTitle, color: col[0], color2: col[1], campaign: 'gradius' });
            Pb.meta = Pb.meta || {}; Pb.meta.title = gameTitle; Pb.genre = 'shmup'; Pb.arcade = { mode: 'gradius', cfg: cfg };
            Pb.menu = { title: gameTitle, items: [{ label: 'Start', action: 'play' }, { label: 'How to play', action: 'help' }, { label: 'High scores', action: 'scores' }, { label: 'Options', action: 'options' }, { label: 'Credits', action: 'credits' }], about: 'Four stages of Nova Run. Keep the carrier power-ups, learn each boss and clear the campaign.' };
            if (o.console) Pb.console = o.console;
            if (TL) Pb.timeline = [TL.step('title', { title: 'Title screen', text: 'NOVA RUN' }), TL.step('arcade', { title: gameTitle, mode: 'gradius', cfg: cfg }), TL.step('credits', { title: 'Credits', text: 'NOVA RUN\nMade with Notareal Game Studio' })];
            return { engine: 'arcade', tab: 'arcade', template: t, project: Pb, note: 'Nova Run: the four-stage Gradius-style campaign. Play and edit it in the Arcade tab, export the real DS ROM (CMP4 campaign table) or the PC page. The NES, SNES, GBA and DS console bench plays it at each screen size; those first three consoles have no native Nova Run ROM in the studio yet.' };
        }
        if (id === 'somari_maker') {
            const Pb = cl(base), M = node ? require('./nrmaker.js') : root.NRMaker, TL = node ? require('./nrtimeline.js') : root.NRTimeline;
            Pb.meta = Pb.meta || {}; Pb.meta.title = title; Pb.genre = 'platformer_2d'; Pb.console = 'ds'; Pb.theme = theme;
            Pb.maker = { levels: [M.blank(0)] }; Pb.maker.levels[0].name = 'WORLD 1';
            { const LG = node ? require('./nrlogic.js') : root.NRLogic; if (LG) Pb.logic = LG.empty(); }   /* the Logic tab only shows in Maker mode once a project has logic, so a Maker project starts with an empty rule list */
            if (TL) Pb.timeline = [TL.step('title', { title: 'Title screen', text: String(title).toUpperCase() }), TL.step('credits', { title: 'Credits', text: String(title).toUpperCase() + '\nMade with Notareal Game Studio' })];
            return { engine: 'maker', tab: 'maker', template: t, project: Pb, note: 'Somari Maker: paint levels in the Maker levels tab; they are packed into the DS ROM and play in its build slots.' };
        }
        if (id === 'money_stackaz') {
            const Pb = cl(base), TL = node ? require('./nrtimeline.js') : root.NRTimeline;
            Pb.meta = Pb.meta || {}; Pb.meta.title = 'Money Stackaz'; Pb.genre = 'puzzle_falling';
            if (o.console) Pb.console = o.console;
            Pb.money = Object.assign({}, Arcade.DEFAULTS.money, { title: 'Money Stackaz', design: Arcade.FALLING_DESIGN() });
            Pb.arcade = { mode: 'money', cfg: Pb.money };
            Pb.menu = { title: 'Money Stackaz', items: [{ label: 'Start', action: 'play' }, { label: 'How to play', action: 'help' }, { label: 'High scores', action: 'scores' }, { label: 'Options', action: 'options' }, { label: 'Credits', action: 'credits' }], about: 'Stack the falling money, clear lines and fill the vault before the blocks reach the top.' };
            if (TL) Pb.timeline = [TL.step('title', { title: 'Title screen', text: 'MONEY STACKAZ' }), TL.step('arcade', { title: 'Money Stackaz', mode: 'money', cfg: Pb.money }), TL.step('credits', { title: 'Credits', text: 'MONEY STACKAZ\nMade with Notareal Game Studio' })];
            return { engine: 'arcade', tab: 'puzzle', template: t, project: Pb, note: 'Money Stackaz: the falling-block staple. Puzzle tab for the board, speed, goal, colours and piece shapes; Arcade export buttons for the real DS ROM and the PC page. NES, SNES, GBA and DS can all open the console bench; only the DS produces a native ROM from this template.' };
        }
        if (id === 'bmac_goes_to_war' && o.console === 'n64') { const BM = node ? require('./nrbmac.js') : root.NRBmac, Pb = cl(base); Pb.meta.title = title; Pb.genre = 'military_shooter'; Pb.theme = theme || 'factory'; Pb.console = 'n64'; Pb.bmac = JSON.parse(JSON.stringify(BM.DEFAULTS));
            return { engine: 'bmac', tab: 'bmac', template: t, project: Pb, note: 'Bmac Goes to War (N64): the Bmac tab edits every gun, enemy kind and mission enemy count, and exports the studio\'s N64 Bmac ROM with your numbers packed in.' }; }
        if (id === 'bmac_goes_to_war') {
            const Pb = cl(base), TL = node ? require('./nrtimeline.js') : root.NRTimeline, star = 'bmac';
            Pb.meta.title = 'Modern Military Shooter'; Pb.genre = 'military_shooter'; Pb.theme = theme || 'factory';
            if (o.console) Pb.console = o.console;
            Pb.arcade = { mode: 'military', cfg: Object.assign({}, Arcade.DEFAULTS.military, {
                title: 'MODERN MILITARY SHOOTER', mode: 'campaign', mission: 0, health: 100, rounds: 10,
                careerMode: 1, careerKey: 'bmac-goes-to-war',
                ability: 'camo', abilityPower: 90, killstreaks: 1, streakEase: 100,
                perks: ['lightweight', 'flak', 'second'],
                comboWindow: 26, comboScale: .2, juggleBonus: 1.6, swordLunge: 1, weapons: {},
                streakList: Arcade.STREAKS.map(s => ({ id: s.id, at: s.at, on: true })),
                color: '#7d8f5a', color2: '#e8c84a' }) };
            Pb.cast = [
                { id: star, name: 'Bmac', role: 'hero', skin: 2, hair: 1, top: 9, pants: 3, games: { arcade: true }, note: 'The soldier you play: his skin, hair, uniform and trousers are the arms and body on screen. Edit them in Characters and they change in the game. He ships in olive-drab combat kit, not bright colours.' },
                { id: 'ruiz', name: 'Sgt. Ruiz', role: 'ally', skin: 4, hair: 2, top: 3, pants: 1, games: { arcade: true }, note: 'Squad leader; fights beside Bmac in every mission and briefs the data centre mission. Coyote-tan kit.' },
                { id: 'doyle', name: 'Doyle', role: 'ally', skin: 1, hair: 5, top: 0, pants: 3, games: { arcade: true }, note: 'Demo and intel; fights beside Bmac and briefs the fortified-market mission. Grey-green kit.' },
                { id: 'kane', name: 'Colonel Kane', role: 'boss', skin: 6, hair: 0, top: 5, pants: 1, games: { arcade: true }, note: 'The enemy commander: he holds Fort Kane in the last mission, in black kit with his own name tag.' }
            ];
            const briefs = [
                ['Cinder Row', 'Command: The suburb is theirs by dawn. Clear the burnt houses and reach the extraction point.', 7],
                ['Dark Site', 'Sgt. Ruiz: They are dug in at the data centre. No survivors this time, Bmac.', 11],
                ['Company Store', 'Doyle: The black file is in the fortified market. Grab it and we all go home.', 13],
                ['Fort Kane', 'Command: Last push. Take Fort Kane and extract. Colonel Kane is inside.', 17]
            ];
            Pb.timeline = [TL.step('title', { title: 'Title screen', text: 'BMAC GOES TO WAR' })];
            briefs.forEach(([nm, line], m) => {
                Pb.timeline.push(TL.step('cutscene', { title: 'Briefing: ' + nm, speaker: 'Command', text: line }));
                Pb.timeline.push(TL.step('arcade', { title: nm, mode: 'military', cfg: { mode: 'campaign', mission: m, single: true, health: 100, title: nm.toUpperCase(), careerMode: 1, careerKey: 'bmac-goes-to-war', ability: 'camo', killstreaks: 1 }, sets: 'm' + (m + 1), reward: 300 + m * 100 }));
            });
            Pb.timeline.push(TL.step('cutscene', { title: 'After the last light', speaker: 'Bmac', text: 'The war is over. Then the dead start standing up.' }));
            Pb.timeline.push(TL.step('arcade', { title: 'Zombie mode', mode: 'military', cfg: { mode: 'zombies', rounds: 8, title: 'ZOMBIE MODE', ability: 'sprint', killstreaks: 1 }, needs: 'm4', reward: 1000 }));
            Pb.timeline.push(TL.step('credits', { title: 'Credits', text: 'MODERN MILITARY SHOOTER\nMade with Notareal Game Studio' }));
            return { engine: 'arcade', tab: 'arcade', template: t0, project: Pb, note: 'Modern military shooter: four campaign missions and a zombie finale, a ten-weapon Halo-style arsenal (UNSC firearms and Covenant energy weapons), seven armour abilities, six killstreak rewards, a squad and a Tekken-style hand-to-hand move book with a ten-hit string and juggles. Arcade tab for the game, its numbers, the arsenal, the armour ability, the three-slot perk loadout, the killstreak ladder and the move list; Characters tab for the cast.' };
        }
        if (id === 'crafting_sim' && o.console === 'ds') { const Pb = cl(base), LE = node ? require('./nrlifeedit.js') : root.NRLifeEdit; Pb.meta.title = title; Pb.genre = id; Pb.theme = theme; Pb.bracelet = { engine: 'friendship', cfg: { title, seed: o.seed || 7, startMoney: 60, days: 28 } }; if (LE) { Pb.bracelet.life = LE.seed(o.seed || 7); Pb.level3d = LE.level(Pb.bracelet.life, Pb); Pb.arcade = { mode: 'sandbox3d', cfg: { title: title || 'Friendship Town', theme: 'city', camera: 'third' } }; Pb.genre = 'platformer_3d'; } return { engine: 'bracelet', tab: 'bracelet', template: t, project: Pb, note: 'Friendship Bracelets (DS): the walkable 3D town in ds/engine/friendship (8 districts, 54 shop doors, 52 people, the bead bench, shops, business, chapters and endings). The Bracelet tab edits all of it; "Save for the DS ROM" writes nrlife_live.json for the build; the older 3D town and bead-shop ROMs also export from that tab.' }; }
        if (id === 'god_sim' && o.console === 'ds') { const Pg = cl(base); Pg.meta.title = title; Pg.genre = id; Pg.theme = theme; Pg.godsim = { cfg: { title, seed: o.seed || 7, pace: 25 } }; return { engine: 'godsim', tab: 'godsim', template: t, project: Pg, note: 'Cosmos Keeper (DS): 12-stage god sim from the Big Bang to the Singularity (evolution, household and incremental progression).' }; }
        if ((id === 'racing' || id === 'kart_racing') && o.console === 'n64') { const CR = node ? require('./nrcruise64.js') : root.NRCruise64, Pr = cl(base); Pr.meta.title = title; Pr.genre = id; Pr.theme = theme; Pr.levels = []; Pr.race = { n64: JSON.parse(JSON.stringify(CR.DEFAULT)) }; Pr.race.n64.title = String(title).slice(0, 22); return { engine: 'cruise64', tab: 'cruise', template: t, project: Pr, note: 'Nintendo 64 racing is Get Away Drivers: a true-3D cross-country racer. The Cruise 64 tab edits cars, stages, road pieces, weather, rival, story and each stage\'s rules and music.' }; }
        if (o.console === 'ds' && { vehicle_combat: 'kart', baseball: 'baseball', basketball: 'basketball', job_sim: 'jobsim', rail_shooter: 'rail', sidescroller_3d: 'side3d', life_sim: 'life3d' }[id]) { const DG = node ? require('./nrdsgames.js') : root.NRDsGames, gid = { vehicle_combat: 'kart', baseball: 'baseball', basketball: 'basketball', job_sim: 'jobsim', rail_shooter: 'rail', sidescroller_3d: 'side3d', life_sim: 'life3d' }[id], Pd = cl(base); Pd.meta.title = title; Pd.genre = id; Pd.theme = theme; Pd.levels = []; Pd.dsgame = DG.start(gid, title); return { engine: 'dsgame', tab: 'dsgame', template: t, project: Pd, note: DG.GAMES[gid].name + ' (DS): ' + DG.GAMES[gid].blurb + ' The DS game settings tab edits every number, name and colour the ROM reads.' }; }
        if (id === 'farm_sim' && o.console === 'ds') { const MLn = node ? require('./nrmoonlight.js') : root.NRMoonlight, Pm = cl(base); Pm.meta.title = title; Pm.genre = id; Pm.theme = theme; Pm.moonlight = MLn.fix({ title }); return { engine: 'moonlight', tab: 'moonlight', template: t, project: Pm, note: 'Moonlight Holler DS: a 3D farm on the top screen with a stylus screen below (aerial map, bag, chest, shipping bin, touch keyboard). The Moonlight tab edits items, crops, prices, day length and the starting bag.' }; }
        if (id === 'shooter_tps' && (o.console === 'n64' || o.console === 'psx')) { const Pf = cl(base); Pf.meta.title = title; Pf.genre = id; Pf.theme = theme; Pf.arcade = { mode: 'frontier3d', cfg: { title, seed: o.seed || 7, difficulty: 1, startMoney: 20, health: 100, questsToWin: 3 } }; return { engine: 'arcade', tab: 'frontier', template: t, project: Pf, note: 'Frontier (N64 / PlayStation): third-person western shooter with a horse, factions and reputation, dialogue choices, quests, duels, a bounty and Dead Eye slow-motion aim.' }; }
        if (id === 'kart_racing' && (o.console === 'pc' || o.console === 'xbox')) { const Pk = cl(base); Pk.meta.title = title; Pk.genre = id; Pk.theme = theme; Pk.arcade = { mode: 'kartparty', cfg: Object.assign({}, Arcade.DEFAULTS.kartparty, { title, color: col[0], color2: col[1], seed: o.seed || 7 }) }; return { engine: 'arcade', tab: 'arcade', template: t, project: Pk, note: 'Kart Party (PC / Xbox / desktop): 1-4 players on one screen (P2 joins with F or a gamepad button, P3 with H, P4 with 0), up to 3 CPU rivals of different skill (Rookie, Racer, Ace), 7 weapons: turbo, homing shell, mine, shield, oil slick, triple shell, shock. Change players, rivals, laps and speed class in the Arcade tab.' }; }
        if (ARC3D[id] && (o.console === 'pc' || o.console === 'xbox' || ((o.console === 'ds' || o.console === 'n64' || o.console === 'psx') && ['sandbox3d', 'warfare3d', 'rpg3d'].includes(ARC3D[id])) || ((o.console === 'n64' || o.console === 'psx') && ARC3D[id] === 'store3d'))) { const P3 = cl(base); P3.meta.title = title; P3.genre = id; P3.theme = theme; P3.console = o.console || P3.console; const m3 = ARC3D[id]; if (id === 'survival_rpg') P3.berea = (node ? require('./nrberea.js') : root.NRBerea).defaults(o.seed || 7); if (id === 'crafting_sim') { const LE = node ? require('./nrlifeedit.js') : root.NRLifeEdit; if (LE) { P3.bracelet = { life: LE.seed(o.seed || 7) }; } } P3.arcade = { mode: m3, cfg: Object.assign({}, Arcade.DEFAULTS[m3], { title, color: col[0], color2: col[1] }, id === 'shooter_tps' ? { camera: 'third' } : {}, id === 'survival_rpg' ? { berea: P3.berea } : {}, id === 'crafting_sim' && P3.bracelet ? { life: P3.bracelet.life } : {}) }; return { engine: 'arcade', tab: 'arcade', template: t, project: P3, note: m3 === 'store3d' ? 'Convenience Store 64 on the ' + (o.console === 'n64' ? 'Nintendo 64' : 'PlayStation') + ' (software 3D): Mission 1 The Night Shift (title, brief, three thieves, the fourth thief and the accident, Dr. Vane) plus the open shift sandbox. Up / down walk, left / right turn, R run, A do / talk / stock / mop / ring up, B tackle or use weapon, Select swaps weapon, Y third / first person. At the register: up/down = $1, left/right = 5c (hold R = 25c), A gives the change. up / down walk, left / right turn, R run, A (cross) do / talk / stock / mop / ring up, B (square) tackle or use weapon, Select swaps weapon, Y third / first person. At the register: up/down = $1, left/right = 5c (hold R = 25c), A gives the change.' : o.console === 'n64' || o.console === 'psx' ? 'Software-rendered 3D on the ' + (o.console === 'n64' ? 'Nintendo 64' : 'PlayStation') + ': the same world as the DS and PC versions (boxes, ramps, enemies, weapons), flat shaded, with a HUD and minimap. D-pad / stick moves, L/R turn, A (cross) jump, B / Z (square) fire, C-down (circle) reload, C-up (triangle) third person, Start (Select) switches weapon.' : o.console === 'ds' ? 'Real 3D on the Nintendo DS: the same world as the PC version (boxes, ramps, enemies, weapons) in one ROM. D-pad moves, L/R turn, stylus looks, A jump, B fire. Bottom screen: map and status.' : m3 === 'rpg3d' ? 'Open-world wasteland RPG on PC / Xbox (first or third person): SPECIAL stats, perks, VATS-style targeting, Pip-Boy menu, quests, dialogue checks, barter, a companion dog and radiation zones.' : m3 === 'life3d' ? 'Friendship Bracelets life sim on PC / Xbox: 3D town with 52 people, relationships, touch-style jewelry designer (300+ parts, 150+ patterns), commissions, events, and a business that grows from a bedroom to a luxury brand.' : m3 === 'side3d' ? '3D side-scroller (2.5D) on PC / Xbox: Left / Right run, Z jump (chain three for a triple), X punch / dive, C crouch / ground pound, jump at a wall to wall-kick. The course is generated and its gaps widen as you go.' : m3 === 'sandbox3d' ? '3D open world on PC / Xbox: open-world-style movement (jump chains, wall kicks, ground pound), coins, red coins and stars.' : '3D shielded shooter on PC / Xbox: regenerating shield, grenades, melee, motion tracker, large maps with cover and ambushes.' }; }
        if (t.engine === 'race') { const Mo = node ? require('./nrmodes.js') : root.NRModes, rp = Mo.raceProject(base, { title, tracks: o.levels || 3, seed: o.seed || 7, genre: id, laps: 3, rivals: id === 'kart_racing' ? 3 : 3 }); rp.arcade = { mode: 'race', cfg: Object.assign({}, Arcade.DEFAULTS.race, { title, color: col[0], color2: col[1] }) }; if (o.console) rp.console = o.console; return { engine: 'race', tab: 'level', template: t, project: rp }; }
        if (t.engine === 'fps' && (o.console === 'psx' || o.console === 'n64')) { const Mo = node ? require('./nrmodes.js') : root.NRModes, fp = Mo.fpsProject(base, { title, levels: o.levels || 3, seed: o.seed || 5, genre: id }); return { engine: 'fps3d', tab: 'level', template: t, project: fp, note: 'First-person shooter ROM (3D raycast maze): walk, turn, strafe, shoot, pick up hearts and coins, reach the exit. Edit the mazes in the Level tab.' }; }
        if (t.engine === 'side2d') return { engine: 'side2d', tab: 'level', template: t, project: Builder.fromBase(base, { title, genre: t.kind, theme, levels: o.levels || 3, seed: o.seed || 1, story: o.story, tagline: o.tagline, console: o.console }) };
        const P = cl(base); P.meta.title = title; P.genre = id; P.theme = theme; if (o.story) P.story = o.story;
        if (t.engine === 'world' && ['gb', 'gbc', 'nes', 'gba', 'n64', 'psx'].includes(o.console)) { const Mo = node ? require('./nrmodes.js') : root.NRModes, Wd = node ? require('./nrworld.js') : root.NRWorld, kind = { rpg: id === 'monster_rpg' ? 'monster' : 'jrpg', survival: 'jrpg', adventure: 'adventure', open: 'adventure', farm: 'adventure', town: 'adventure' }[t.kind] || 'jrpg', rp = Mo.rpgProject(base, { title, kind, genre: id, world: t.kind === 'survival' ? Wd.berea(base, 'classic_town') : undefined }); return { engine: 'rpgmini', tab: 'world', template: t, project: rp, note: 'RPG ROM for the small consoles: the World tab maps become the game (people, doors, chests, wild encounters).' }; }
        if (t.engine === 'world') return { engine: 'world', tab: 'world', template: t, project: P, starter: true, kind: t.kind, player: { rpg: { hp: 8, speed: 1.3, attack: 2 }, farm: { hp: 5, speed: 1.4, attack: 1 }, adventure: { hp: 6, speed: 1.5, attack: 2 }, open: { hp: 5, speed: 1.6, attack: 1 }, town: { hp: 5, speed: 1.4, attack: 1 }, survival: { hp: 12, speed: 1.2, attack: 2 } }[t.kind] };
        if (t.engine === 'puzzle') { P.puzzle = { mode: 'match3', match3: Object.assign({}, Puzzle.MATCH3, { title, palette: Puzzle.GEMS.slice() }) }; return { engine: 'puzzle', tab: 'puzzle', template: t, project: P }; }
        if (t.engine === 'fight') { const ks = Object.keys(P.sprites); if (o.console) P.console = o.console; P.fight = cl(Fight.DEFAULT); P.fight.title = title; P.fight.fighters[0].sprite = ks.includes('hero') ? 'hero' : ks[0]; P.fight.fighters[1].sprite = ks.includes('walker') ? 'walker' : ks[1] || ks[0]; if (t.kind === 'wrestling') { P.genre = 'wrestling'; P.fight.moveset = true; P.fight.fighters[0].hp = P.fight.fighters[1].hp = 120; P.fight.fighters[0].finisher = 'jabronidriver'; P.fight.fighters[1].finisher = 'stunner'; const W = node ? require('./nrwrestling64.js') : root.NRWrestling64; P.wrestle = P.wrestle || {}; P.wrestle.n64 = W.DEFAULT(); P.wrestle.n64.title = title; return { engine: 'fight', tab: 'wrestling', template: t, project: P }; } if (t.kind === 'fighting') { P.genre = 'fighting'; delete P.wrestle; P.fight.fighters[0].speed = 1.15; P.fight.fighters[1].speed = 1.1; P.fight.fighters[0].hp = P.fight.fighters[1].hp = 80; } return { engine: 'fight', tab: 'fight', template: t, project: P }; }
        if (t.engine === 'music') {
            const Sg = node ? require('./nrsigil.js') : root.NRSigil, H = node ? require('./nrnorthmemphis.js') : root.NRNorthMemphis;
            P.sigil = Sg.starter('boom-bap');
            /* the DS game is The Hollow: a 3D world you walk (the studio is a venue in it), with this song as its soundtrack */
            if (H) { const C = H.defaults(); P.level3d = H.level(C); P.arcade = { mode: 'sandbox3d', cfg: { title: 'The Hollow', theme: 'space', camera: 'third' } }; P.genre = 'platformer_3d'; }
            return { engine: 'music', tab: 'sigil', template: t, project: P };
        }
        if (t.kind === 'getaway') {
            const D = node ? require('./nr3d_getaway.js') : root.NRGetaway, Pg = cl(base);
            Pg.meta.title = title; Pg.genre = 'open_world_3d'; Pg.theme = theme; Pg.levels = [];
            Pg.getaway = D.normalise(Object.assign({}, D.DEFAULT(), { title, seed: o.seed || 7 }));
            Pg.arcade = { mode: 'getaway', cfg: Pg.getaway }; if (o.console) Pg.console = o.console;
            return { engine: 'arcade', tab: 'getaway', template: t, project: Pg, note: 'Getaway Valley: an open-world town where the car handling, the wrestling moves, the skate tricks, the guns, the job shifts and the farm all pay into one cash goal. Play it in the studio; the Getaway tab edits every number, the car, the weapons, the crops and the colours.' };
        }
        P.arcade = { mode: t.kind, cfg: Object.assign({}, Arcade.DEFAULTS[t.kind], { title, color: col[0], color2: col[1] }, id === 'snowboarding' ? { sport: 'snow' } : id === 'bmx' ? { sport: 'bmx' } : {}) }; if (o.console) P.console = o.console; return { engine: t.engine, tab: 'arcade', template: t, project: P };
    };
    /* Every applied template carries its timeline. The studio's template screen used to add it after the fact, which left
     * games made by the assistant, the tests and the coverage matrix without one. NRTimeline.forProject knows every game
     * type, so a game of any kind on any console opens on a timeline that already contains its own sections. */
    /* A template starts from the current project so it keeps its art and music, but it must not keep the previous
     * project's engine data. Otherwise a fighting or puzzle game applied over a platformer still has levels and Play
     * falls back to the 2D engine. Keep only the fields the new engine actually owns. */
    const ENGINE_FIELDS = ['levels', 'kit', 'miniMode', 'arcade', 'world', 'worldTilesets', 'fight', 'wrestle', 'puzzle', 'race', 'sigil', 'bracelet', 'godsim', 'moonlight', 'dsgame', 'maker', 'coloring', 'level3d', 'cast', 'berea', 'money', 'pzStaple', 'rpg', 'getaway', 'rhodesia'];
    const KEEP = {
        side2d: ['levels', 'kit'], race: ['levels', 'race', 'arcade', 'miniMode'], fps: ['arcade', 'miniMode'], fps3d: ['levels', 'miniMode'],
        rpgmini: ['levels', 'world', 'worldTilesets', 'miniMode', 'rpg'], world: ['world', 'worldTilesets'],
        fight: ['fight', 'wrestle'], puzzle: ['puzzle'],
        arcade: ['arcade', 'level3d', 'cast', 'berea', 'money', 'pzStaple', 'bracelet', 'getaway', 'rhodesia'],
        skate: ['arcade'], music: ['sigil', 'level3d', 'arcade'], bracelet: ['bracelet', 'level3d', 'arcade'],
        godsim: ['godsim', 'level3d', 'arcade'], moonlight: ['moonlight'], dsgame: ['dsgame'], maker: ['maker'], cruise64: ['race'], coloring: ['coloring', 'arcade']
    };
    const tidy = (Q, engine) => {
        if (!Q) return Q;
        const keep = KEEP[engine] || [];
        for (const k of ENGINE_FIELDS) if (!keep.includes(k)) delete Q[k];
        Q.engine = engine;
        return Q;
    };
    const applyPlain = T.apply;
    T.apply = (id, base, o = {}) => {
        const r = applyPlain(id, base, o), Q = r && r.project;
        if (Q) tidy(Q, r.engine);
        /* the bottom screen follows the engine that will actually run this project: a TPAD engine (2D side-scroller) gets
           the layout recommended for the game type, and an engine that draws its own second screen keeps no dead TPAD
           section its ROM ignores. The starter inherits the base project's touch block, so it has to be settled here. */
        if (Q) {
            const NT = node ? require('./nrtouch.js') : root.NRTouch;
            if (NT) {
                const sc = NT.engineScreen(Q);
                if (sc.control !== 'tpad') delete Q.touch;
                else { const rec = NT.recommend(Q.genre || id, Q.arcade && Q.arcade.mode); Q.touch = Object.assign({ theme: 'cute' }, Q.touch || {}, { layout: rec.id }); }
            }
        }
        /* the starter data carries Lakewood's tagline; do not put a platformer tagline on a racing or fighting menu */
        if (Q && Q.meta && base && base.meta && r.engine !== 'side2d' && Q.meta.tagline === base.meta.tagline && Q.genre) Q.meta.tagline = 'An original ' + String(Q.genre).replace(/_/g, ' ')
            .replace(/\bplatformer 3d\b/g, '3D platformer').replace(/\bopen world 3d\b/g, '3D open world')
            .replace(/\bjrpg\b/g, 'role-playing').replace(/\brpg\b/g, 'role-playing')
            .replace(/\bshmup\b/g, 'shoot-em-up').replace(/\bfps\b/g, 'first-person shooter')
            .replace(/\bminigames\b/g, 'mini-game').replace(/\bgodsim\b/g, 'god sim')
            .replace(/\bcraft\b/g, 'bracelet-making').replace(/\bcoloring\b/g, 'colouring')
            .replace(/\bskate\b/g, 'skateboarding').replace(/\bracing\b/g, 'racing') + ' game.';
        const TL = node ? require('./nrtimeline.js') : root.NRTimeline;
        if (Q && TL && TL.forProject && (!Array.isArray(Q.timeline) || !Q.timeline.length)) {
            try {
                const ttl = (Q.arcade && Q.arcade.cfg && Q.arcade.cfg.title) || (Q.meta && Q.meta.title) || 'My Game';
                Q.timeline = [TL.step('title', { title: 'Title screen', text: ttl }), ...TL.forProject(Q, r.engine), TL.step('credits', { title: 'Credits' })];
            } catch (e) { /* a game without a timeline is still playable; the matrix reports it */ }
        }
        if (Q) {
            try { const Sh = node ? require('./nrshell.js') : root.NRShell; if (Sh && Sh.complete) Sh.complete(Q, r.engine); } catch (e) { /* the shell is data; a failure is reported by tests/test_shell */ }
        }
        return r;
    };
    /* Bring an old project file up to the current format, in place, and say what it filled ([] for a file that is
       already current). Files written before format version 2 have no `genre`, `style`, `tileset.names`, `touch`,
       `songs` or `sfx` block, so the studio used to open them as a game missing everything added since - and saving
       wrote the old shape straight back. `lib` is the studio's LIB when called from the page; without it tile names
       are generic instead of the library's. Every value already in the file is kept. */
    const THEME = { classic: 'pocket', blocky: 'blocky', cute: 'cute', realistic: 'sleek' },
        PRESET_GENRE = { side2d: 'platformer', world: 'action_adventure', puzzle: 'puzzle_falling', fight: 'fighting', race: 'racing', fps: 'shooter_fps', skate: 'trick_sports', music: 'music_maker', arcade: 'shmup' };
    T.migrate = (P, lib) => {
        const done = [], add = k => { if (!done.includes(k)) done.push(k); };
        if (!P || typeof P !== 'object' || P.format !== 'notareal-project') return done;
        const Kit = node ? require('./nrkit.js') : root.NRKit, Music = node ? require('./nrmusic.js') : root.NRMusic,
            libj = lib || (node ? require('../library/library.json') : null);
        P.meta = P.meta && typeof P.meta === 'object' ? P.meta : {};
        if (!P.genre) { P.genre = PRESET_GENRE[P.preset] || 'platformer'; add('genre'); }
        if (!P.style) { P.style = 'classic'; add('art style'); }
        const G = catalog().find(g => g.id === P.genre) || {};
        if (!P.meta.title) { P.meta.title = 'My Game'; add('title'); }
        if (P.meta.author === undefined) P.meta.author = '';
        if (P.meta.tagline === undefined) P.meta.tagline = '';
        if (P.meta.lives === undefined) P.meta.lives = 5;
        if (!P.meta.physics) {
            const phys = G.preset_physics || 'classic';
            P.meta.physics = Object.assign({ preset: phys }, (Kit && Kit.PHYSICS && Kit.PHYSICS[phys]) || {});
            add('movement numbers');
        }
        if (!P.tileset || typeof P.tileset !== 'object') { P.tileset = {}; add('tile set'); }
        if (!Array.isArray(P.tileset.cols) || !P.tileset.cols.length) { P.tileset.cols = [0]; add('tile set'); }
        if (!Array.isArray(P.tileset.names) || P.tileset.names.length !== P.tileset.cols.length) {
            const want = String(P.tileset.image || '').replace(/^lib:/, ''), ts = libj && (libj.tilesets || []).find(t => t.png === want);
            P.tileset.names = ts && ts.tiles.length === P.tileset.cols.length ? ts.tiles.map(t => t.name) : P.tileset.cols.map((c, i) => 'Tile ' + (i + 1));
            add('tile names');
        }
        if (!P.touch || typeof P.touch !== 'object') { P.touch = {}; add('DS bottom screen'); }
        if (!P.touch.layout) {
            const NT = node ? require('./nrtouch.js') : root.NRTouch;
            P.touch.layout = (NT && NT.recommend ? NT.recommend(P.genre, P.arcade && P.arcade.mode).id : null) || G.touch_layout || 'stats';
            add('DS bottom screen');
        }
        if (!P.touch.theme) { P.touch.theme = THEME[P.style] || 'pocket'; add('DS bottom screen'); }
        if (!Array.isArray(P.songs) || !P.songs.length) {
            const m = G.music || 'chip_adventure';
            P.songs = Music && Music.compose ? [Music.compose(m, 11), Music.compose('chip_adventure', 12), Music.compose('chip_adventure', 13), Music.compose('chip_adventure', 14)] : [];
            if (P.songs.length) add('songs');
        }
        if (!P.sfx || typeof P.sfx !== 'object') { P.sfx = {}; add('sounds'); }
        if ((Number(P.version) || 1) < 2) { P.version = 2; add('format version'); }
        return done;
    };
    /* Repair a project made by the old small-console skate fallback: it was saved as a platformer with
       genre 'skate' and no arcade game, so Play and Build opened a 2D platformer. The real skate engine
       is the same on every console in the studio; the console only changes what can be exported. */
    T.repair = P => {
        if (!P || P.arcade) return false;
        const g = String(P.genre || '').toLowerCase();
        if (!['skate', 'trick_sports', 'snowboarding', 'bmx'].includes(g)) return false;
        const sport = g === 'snowboarding' ? 'snow' : g === 'bmx' ? 'bmx' : 'skate';
        P.arcade = { mode: 'skate', cfg: Object.assign({}, Arcade.DEFAULTS.skate, { title: (P.meta && P.meta.title) || 'Skate Session', sport }) };
        if (!P.console) P.console = 'pc';
        return true;
    };
    if (typeof module !== 'undefined') module.exports = T; else root.NRTemplates = T;
})(typeof window !== 'undefined' ? window : globalThis);
