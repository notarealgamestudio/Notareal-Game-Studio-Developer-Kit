/* nrrhodesia.js - Battle for Rhodesia: C Squadron, a DS 3D first-person campaign on the world3d base.
 * Fifteen fictionalised historical missions about Rhodesian SAS C Squadron: deep-penetration reconnaissance,
 * bridge sabotage, and cross-border raids into Mozambique and Zambia. The data is fully editable in the
 * C Squadron tab and packs into the W3DW + RHOD sections of engine/world3d's NRGDATA1 block, next to the
 * pre-rendered art pack (RART 16 screens, RSPR 4 enemy sprites + 4 weapon viewmodels, RTEX 7 textures).
 *
 * Historical note: Rhodesia was an unrecognised white-minority state. The game is a fictionalised combat
 * treatment of real special operations, not an endorsement of that state. Zimbabwe became independent in 1980.
 * Casualty claims for the operations shown here are disputed.
 */
(function (root) {
    'use strict';
    const node = typeof module !== 'undefined', R = {};
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    const rgb15 = c => (((c[0] | 0) >> 3) | (((c[1] | 0) >> 3) << 5) | (((c[2] | 0) >> 3) << 10) | 0x8000) & 0xffff;
    const rgb = (r, g, b) => [r, g, b];
    const copy = o => JSON.parse(JSON.stringify(o));
    const ART = node ? require('./nrrhodesia_art.js') : (root.NRRhodesiaArt || null);
    const TEX = { stone: 0, thatch: 1, wood: 2, earth: 3, grass: 4, water: 5, metal: 6 };
    R.TEX = TEX;
    R.TEX_NAMES = ART ? ART.texNames.slice() : ['Stone wall', 'Thatch roof', 'Wood planks', 'Earth ground', 'Grass ground', 'Water', 'Metal'];
    R.ART_NAMES = ART ? ART.artNames.slice() : [];

    R.TYPES = ['Reconnaissance', 'Sabotage', 'Raid'];
    R.KINDS = ['Reach point', 'Plant charge (hold B)', 'Designate target (hold B)', 'Eliminate hostiles', 'Extraction'];
    // Objective flags for kind 3 (eliminate): 0 = hostiles inside the radius at mission start, 1 = the camp commander (type 3),
    // 2 = squad leaders and the commander, 3 = every hostile on the map. 1 and 2 fall back to the radius if no such enemy exists.
    R.OBJ_TARGETS = ['Hostiles in radius', 'Camp commander', 'Leaders and commander', 'All hostiles on map'];
    R.TRIGGERS = ['Mission start (opening radio)', 'Objective complete', 'Reach area', 'First contact', 'Extraction start', 'Timer (X seconds)', 'Kills reach X', 'All objectives done'];
    R.WHOS = ['Squad', 'C Squadron', 'Command', 'Exfil'];
    R.CAMS = ['Player view', 'Sweep camera', 'Extraction pull-up', 'Close camera at point'];
    R.ACTS = ['Radio line only', 'Explosion at point', 'End mission after beat', 'Alert all enemies', 'Air strike at point', 'Resupply ammo & health'];
    R.BTNS = ['A', 'B', 'X', 'Y', 'L', 'R'];
    R.ACTIONS = ['Fire', 'Aim', 'Reload', 'Interact', 'Weapon', 'Knife'];
    R.KEYS_DEFAULT = () => [0, 1, 2, 3, 4, 5];   // button index per action: A fire, B aim, X reload, Y use, L weapon, R knife
    // Default cutscene/radio script beats: opening radio call, squad line after the first objective, a reach-area line,
    // first-contact shout and a scripted extraction sequence (camera pull-up, end mission when the beat finishes).
    // Beat text uses period Rhodesian radio voice procedure and forces slang (see AUTHENTICITY_DIVE.md B4/B5):
    // Command speaks the official language ("terrorist", "Sunray", "Three Zero") while the squad talks like soldiers
    // ("terrs", "floppies", "Charlie Tango", "bombshell", "on the tracks", "sticks", "casevac"). Every line is <= 39 chars.
    R.defaultScript = (m, i) => {
        const OPEN = [
            'SUNRAY, THIS IS THREE ZERO. GO.', 'SUNRAY, DROP THE BRIDGES. COPIED?', 'SUNRAY, HIT THE TERRORIST CAMP. GO.',
            'SUNRAY, SILENCE THE MORTARS, OVER.', 'SUNRAY, DROP THE CULVERTS. COPIED?', 'SUNRAY, CROSS THE RIVER, MARK IT. GO.',
            'SUNRAY, BURN THE TERRORIST DEPOT. GO.', 'SUNRAY, CLEAR THE VILLAGE. GO.', 'SUNRAY, STOP THE CONVOY ON THE ROAD.',
            'SUNRAY, CUT THE RIVER SPAN AT DAWN. GO', 'SUNRAY, BLOW THE STORES AND DUMP. GO.', 'SUNRAY, DROP THE MINE SHAFT AND GO.',
            'SUNRAY, FIND THE CAMP AND MARK IT. GO.', 'SUNRAY, FOLLOW THE COLD TRAIL NORTH. GO', 'SUNRAY, DROP THE LAST BRIDGE AND GO.'
        ][Math.max(0, Math.min(14, i || 0))];
        const SQUAD = ['GOOD WORK. TERRS ARE ON THE RUN. PUSH.', 'ONE FOR THE TALLY. KEEP MOVING.', 'FLOPPIES DOWN. STAY SHARP.', 'NICE SHOOTING. NEXT MARKER.', 'CLEAR. WATCH FOR CHARLIE TANGO.', 'GOOD. KEEP LOW, STICKS, PUSH ON.', 'HALF THE JOB DONE. MOVE, STICKS.', 'WELL DONE. NEXT STOP, MOVE.', 'THEY ARE ON THE TRACKS. PUSH ON.', 'GOOD SHOOTING. STAY SHARP.', 'ONE LESS TERR. KEEP MOVING.', 'NICE WORK. ON TO THE NEXT ONE.', 'CLEAR. WATCH THE FLANKS NOW.', 'THAT IS IT. NEXT STOP.', 'LAST LEG. KEEP MOVING.'][Math.max(0, Math.min(14, i || 0))];
        const CONTACT = ['CONTACT! THEY SEE US. RETURN FIRE.', 'BOMBSHELL! MOVEMENT IN THE BUSH.', 'FLOPPIES IN THE BUSH. WATCH FRONT.', 'CONTACT LEFT! CHARLIE TANGO, GO GO!'][Math.max(0, Math.min(3, i || 0))];
        const o0 = (m.objs && m.objs[0]) || { x: 0, z: 0 };
       	return [
            { trig: 0, who: 2, cam: 0, act: 0, dur: 150, x: 0, z: 0, r: 0, text: OPEN },
            { trig: 1, who: 0, cam: 0, act: 0, dur: 140, x: 0, z: 0, r: 0, text: SQUAD },
            { trig: 2, who: 0, cam: 0, act: 0, dur: 140, x: o0.x || 0, z: o0.z || 0, r: 9, text: 'MARKER AHEAD. STICKS, MOVE IN. GO.' },
            { trig: 3, who: 1, cam: 0, act: 0, dur: 130, x: 0, z: 0, r: 0, text: CONTACT },
            { trig: 4, who: 3, cam: 2, act: 2, dur: 150, x: (m.ex && m.ex.x) || 0, z: (m.ex && m.ex.z) || 0, r: 6, text: 'CASEVAC INBOUND. POP BLUE SMOKE.' }
        ];
    };
    R.NOTES = {
        history: 'Rhodesia was an unrecognised white-minority state. This game is a fictionalised combat replay of real C Squadron SAS operations and does not endorse that state. Zimbabwe became independent in 1980. Casualty figures for these operations are disputed.',
        controls: 'D-pad move and strafe (CONTROLS: D-pad sides -> Turn)  Stylus / right stick look  L / R fire  Touch AIM aims  A reload  B interact  X weapon  Y knife  START pause',
        ds: 'Copy Battle for Rhodesia - C Squadron.nds to roms/NDS on the RG DS Plus and open it with DraStic.'
    };

    const C = {
        earth: rgb(128, 102, 68), earth2: rgb(148, 120, 82), sand: rgb(184, 158, 112), grass: rgb(90, 116, 62), grass2: rgb(110, 132, 70),
        bush: rgb(70, 98, 52), pine: rgb(50, 84, 56), trunk: rgb(92, 68, 44), thatch: rgb(176, 146, 86), thatch2: rgb(196, 166, 104),
        mud: rgb(148, 122, 88), wall: rgb(158, 142, 112), wood: rgb(120, 90, 60), water: rgb(52, 104, 152), road: rgb(168, 144, 104),
        steel: rgb(116, 122, 132), darksteel: rgb(84, 90, 100), canvas: rgb(170, 160, 128), crate: rgb(128, 102, 64), rock: rgb(134, 126, 114),
        cliff: rgb(104, 94, 82), red: rgb(156, 68, 52), white: rgb(216, 212, 196), smoke: rgb(90, 90, 88)
    };

    const texFor = col => col === C.water ? TEX.water : (col === C.road || col === C.sand || col === C.earth || col === C.earth2 || col === C.mud) ? TEX.earth : (col === C.grass || col === C.grass2 || col === C.bush || col === C.pine) ? TEX.grass : (col === C.thatch || col === C.thatch2 || col === C.canvas) ? TEX.thatch : (col === C.wood || col === C.trunk || col === C.crate) ? TEX.wood : (col === C.steel || col === C.darksteel) ? TEX.metal : TEX.stone;
    R.texFor = texFor;
    const box = (x0, y0, z0, x1, y1, z1, col, top, tex) => ({ x0, y0, z0, x1, y1, z1, col: (col || C.earth).slice(), top: (top || col || C.earth).slice(), tex: tex == null ? texFor(col || C.earth) : tex, kind: 0 });
    const cbox = (x, z, w, d, y0, y1, col, top, tex) => box(x - w / 2, y0, z - d / 2, x + w / 2, y1, z + d / 2, col, top, tex);
    // collision-only box (kind 3): solid for the walker, enemies and line of sight, but the engine draws a scored 3D mesh prop in its place
    const solid = (x, z, w, d, y0, y1) => { const b = cbox(x, z, w, d, y0, y1, C.mud, null, TEX.earth); b.kind = 3; return b; };
    // scenery mesh props: 0 acacia, 1 round hut, 2 A-frame tent, 3 kopje rock, 4 watchtower, 5 truck, 6 bush, 7 flagpole, 8 radio mast, 9 camp gate arch, 10 fuel drums, 11 campfire
    const PT = { tree: 0, hut: 1, tent: 2, rock: 3, tower: 4, truck: 5, bush: 6, flag: 7, mast: 8, arch: 9, drums: 10, fire: 11 };
    const prop = (a, t, x, z, yaw, s) => { const p = a.props || (a.props = []); if (p.length >= 170) return; p.push({ t, x: +(+x).toFixed(2), z: +(+z).toFixed(2), yaw: Math.round((((yaw || 0) % 360 + 360) % 360) / 360 * 255) & 255, s: +(+(s || 1)).toFixed(2) }); };
    const pyaw = (x, z) => (Math.abs(Math.round((x * 73 + z * 31) * 7)) % 360);
    const ground = (a, x0, z0, x1, z1, col, h, tex) => a.push(box(x0, 0, z0, x1, h == null ? 0.06 : h, z1, col, col, tex == null ? texFor(col) : tex));
    const hut = (a, x, z, w, d, h, wall, roof) => { w = w || 5; d = d || 5; h = h || 2.3; a.push(solid(x, z, w * 0.92, d * 0.92, 0, h)); prop(a, PT.hut, x, z, pyaw(x, z), (w + d) / 10); };
    const tent = (a, x, z, w, d) => { w = w || 5; d = d || 4; a.push(solid(x, z, w * 0.86, d * 0.86, 0, 1.9)); prop(a, PT.tent, x, z, pyaw(x, z), w / 5); };
    const tree = (a, x, z, s) => { s = s || 1; a.push(solid(x, z, 0.9, 0.9, 0, 3.0 * s)); prop(a, PT.tree, x, z, pyaw(x, z), s); };
    const bush = (a, x, z) => { prop(a, PT.bush, x, z, pyaw(x, z), 1); };
    const rock = (a, x, z, s) => { s = s || 1.2; a.push(solid(x, z, s * 1.5, s * 1.2, 0, s)); prop(a, PT.rock, x, z, pyaw(x, z), s); };
    const watchtower = (a, x, z) => { for (const sx of [-1, 1]) for (const sz of [-1, 1]) a.push(solid(x + sx * 0.95, z + sz * 0.95, 0.4, 0.4, 0, 3.2)); prop(a, PT.tower, x, z, pyaw(x, z), 1); };
    const truck = (a, x, z, alongZ) => { const az = alongZ !== false; a.push(solid(x, z, az ? 2.4 : 5.0, az ? 5.0 : 2.4, 0, 2.2)); prop(a, PT.truck, x, z, az ? 0 : 90, 1); };
    const wall = (a, x0, z0, x1, z1, h, col) => a.push(box(Math.min(x0, x1), 0, Math.min(z0, z1), Math.max(x0, x1), h || 2.2, Math.max(z0, z1), col || C.wood, null, texFor(col || C.wood)));
    const flagpole = (a, x, z, s) => prop(a, PT.flag, x, z, 0, s || 1);
    const mast = (a, x, z, s) => prop(a, PT.mast, x, z, 0, s || 1);
    const arch = (a, x, z, yaw, s) => prop(a, PT.arch, x, z, yaw || 0, s || 1);
    const drums = (a, x, z, yaw) => { a.push(solid(x, z, 1.3, 1.3, 0, 0.9)); prop(a, PT.drums, x, z, yaw || 0, 1); };
    const fire = (a, x, z) => { a.push(solid(x, z, 1.0, 1.0, 0, 0.35)); prop(a, PT.fire, x, z, 0, 1); };
    const bridge = (a, x0, z0, x1, z1, axis, deckCol) => {
        const dc = deckCol || C.steel, rc = C.darksteel;
        a.push(box(x0, 0, z0, x1, 0.45, z1, dc, null, TEX.metal));
        if (axis === 'z') { a.push(box(x0 - 0.35, 0.45, z0, x0, 1.35, z1, rc, null, TEX.metal)); a.push(box(x1, 0.45, z0, x1 + 0.35, 1.35, z1, rc, null, TEX.metal)); }
        else { a.push(box(x0, 0.45, z0 - 0.35, x1, 1.35, z0, rc, null, TEX.metal)); a.push(box(x0, 0.45, z1, x1, 1.35, z1 + 0.35, rc, null, TEX.metal)); }
    };
    const cliffs = (a, h) => {
        h = h == null ? 5 : h;
        a.push(box(-56, 0, -56, 56, h, -52, C.cliff, null, TEX.stone)); a.push(box(-56, 0, 52, 56, h, 56, C.cliff, null, TEX.stone));
        a.push(box(-56, 0, -52, -52, h, 52, C.cliff, null, TEX.stone)); a.push(box(52, 0, -52, 56, h, 52, C.cliff, null, TEX.stone));
    };
    const ent = (type, x, z, flags) => ({ type, x, z, y: 0, flags: flags || 0 });
    const obj = (kind, x, z, radius, text, hold, power, flags) => ({ kind, x, z, radius, text, hold: hold || 0, power: power || 0, flags: flags || 0 });
    const E = (type, x, z, flags) => ent(type, x, z, flags);
    // drivable vehicles are entities 8, 9, 10; heading in degrees goes in flags (0 = facing -Z, clockwise)
    const V = (t, x, z, deg) => ent(8 + t, x, z, Math.round(((deg || 0) / 360) * 256) & 255);
    R.VEHICLES = [{ id: 8, name: 'Land Rover' }, { id: 9, name: 'Alouette III' }, { id: 10, name: 'River boat' }];
    // railway pieces and horses are plain entities too: 11 horse with mounted trooper, 12 rail track 6 m, 13 girder bridge span 6 m, 14 train wagon, 15 locomotive.
    // Heading goes in flags (0-255 clockwise from north); an optional y is the base height (metres), e.g. 0.45 for a girder span on a bridge deck.
    R.RAIL = [{ id: 11, name: 'Horse (mounted trooper)' }, { id: 12, name: 'Railway track 6 m' }, { id: 13, name: 'Railway bridge 6 m' }, { id: 14, name: 'Train wagon' }, { id: 15, name: 'Locomotive' }];
    const HD = (deg) => Math.round(((deg || 0) / 360) * 256) & 255;
    // lay a straight line of 6 m rail pieces from (x0,z0) to (x1,z1); kind 12 = ballasted track, 13 = girder bridge span
    const rail = (ents, x0, z0, x1, z1, kind, y) => {
        const dx = x1 - x0, dz = z1 - z0, L = Math.hypot(dx, dz), n = Math.max(1, Math.round(L / 6)), fl = HD(Math.atan2(dx, -dz) * 180 / Math.PI);
        for (let i = 0; i < n; i++) { const t = (i + 0.5) / n, e = ent(kind, +(x0 + dx * t).toFixed(2), +(z0 + dz * t).toFixed(2), fl); e.y = y || 0; ents.push(e); }
    };
    const train = (ents, x, z, deg, loco, y) => { const e = ent(loco ? 15 : 14, x, z, HD(deg)); e.y = y || 0; ents.push(e); };
    const H = (x, z, deg) => ent(11, x, z, HD(deg));   // horse (mounted trooper)

    R.WEAPONS_DEFAULT = () => [
        { name: 'R1 RIFLE', dmg: 28, rate: 9, mag: 20, pellets: 1, reserve: 160, spread: 6, auto: false, reload: 80 },
        { name: 'MAG', dmg: 22, rate: 5, mag: 50, pellets: 1, reserve: 250, spread: 15, auto: true, reload: 120 },
        { name: 'AK-47', dmg: 25, rate: 6, mag: 30, pellets: 1, reserve: 180, spread: 12, auto: true, reload: 90 },
        { name: 'AM-180', dmg: 13, rate: 4, mag: 60, pellets: 1, reserve: 240, spread: 14, auto: true, reload: 100 }
    ];
    R.ENEMIES_DEFAULT = () => [
        { id: 'militia', name: 'MILITIA', hp: 38, spd: 2.5, dmg: 4, cd: 58, burst: 2, acc: 9, score: 100, scale: 100, range: 16, col: rgb(104, 112, 74) },
        { id: 'gunner', name: 'GUNNER', hp: 72, spd: 2.2, dmg: 5, cd: 42, burst: 4, acc: 7, score: 200, scale: 108, range: 18, col: rgb(116, 96, 66) },
        { id: 'marksman', name: 'MARKSMAN', hp: 44, spd: 2.3, dmg: 12, cd: 125, burst: 1, acc: 0, score: 260, scale: 100, range: 20, col: rgb(74, 104, 64) },
        { id: 'commander', name: 'COMMANDER', hp: 140, spd: 2.6, dmg: 7, cd: 38, burst: 4, acc: 6, score: 600, scale: 112, range: 20, col: rgb(100, 62, 54) }
    ];

    /* ------------------------------------------------------------------ mission maps */
    // OP NEUTRON rebuilt as one real 3D place: a track from the landing zone to a walled ZANLA camp with a gate,
    // a store hut you can walk into (thick walls, door gap, roof, crates), living huts, tents, two watchtowers,
    // a truck, a yard of crates and sandbags, and scrub, trees and granite around it.
    function mNeutron() {
        const a = [], ents = [], objs = [];
        cliffs(a, 5.0);
        ground(a, -50, 14, 50, 21, C.sand, 0.05);                 // dry riverbed
        ground(a, -2.6, -6, 2.6, 42, C.road, 0.06);               // track from the LZ to the camp gate
        ground(a, -32, -32, 32, 6, C.earth2, 0.04);               // packed camp ground
        // perimeter wall (mud, 2.6 m) with a 4 m gate where the track enters, on the south side
        wall(a, -32, 5.6, -2, 6.2, 2.6, C.mud); wall(a, 2, 5.6, 32, 6.2, 2.6, C.mud);
        wall(a, -32.4, -32, -31.8, 6, 2.6, C.mud); wall(a, 31.8, -32, 32.4, 6, 2.6, C.mud);
        wall(a, -32, -32.4, 32, -31.8, 2.6, C.mud);
        for (const sx of [-1, 1]) { a.push(cbox(sx * 2.6, 6.0, 1.1, 1.1, 0, 3.4, C.wood)); a.push(cbox(sx * 2.6, 6.0, 1.5, 1.5, 3.4, 3.8, C.thatch, C.thatch2)); }
        arch(a, 0, 5.9, 0);                                       // timber gate arch with painted sign over the track
        flagpole(a, -5.0, 7.4);                                   // camp flagpole just inside the gate
        mast(a, -11.5, -24.6);                                    // tall lattice radio mast behind the store hut
        drums(a, -17.2, -15.0, 20); drums(a, 19.4, -14.2, -15);   // fuel drum dumps by the store and the truck
        fire(a, 4.2, -2.8);                                       // cook fire in the yard
        // store hut: 10 x 7 m, 3 m walls with a 2.6 m door on the south side, thatch roof, crates inside
        a.push(box(-15.2, 0, -21.7, -14.8, 3.0, -14.3, C.mud, C.mud, TEX.earth)); a.push(box(-5.2, 0, -21.7, -4.8, 3.0, -14.3, C.mud, C.mud, TEX.earth));
        a.push(box(-15.2, 0, -22.2, -4.8, 3.0, -21.7, C.mud, C.mud, TEX.earth));
        a.push(box(-15.2, 0, -14.4, -11.4, 3.0, -13.9, C.mud, C.mud, TEX.earth)); a.push(box(-8.6, 0, -14.4, -4.8, 3.0, -13.9, C.mud, C.mud, TEX.earth));
        a.push(box(-15.8, 3.0, -22.4, -4.2, 3.8, -13.6, C.thatch, C.thatch2, TEX.thatch));
        a.push(cbox(-13.4, -19.4, 1.7, 1.7, 0, 1.2, C.crate)); a.push(cbox(-12.8, -17.6, 1.2, 1.2, 0, 0.7, C.crate)); a.push(cbox(-6.8, -20.2, 1.5, 1.5, 0, 1.0, C.crate));
        // living huts, tents, watchtowers, truck, yard
        hut(a, -22, -4, 5, 5, 2.3, C.mud, C.thatch); hut(a, 20, -4, 5, 5, 2.3, C.mud, C.thatch);
        hut(a, 13, -22, 5.4, 5, 2.4, C.mud, C.thatch); hut(a, -24, -22, 5, 5, 2.3, C.mud, C.thatch);
        tent(a, -8, -5, 4.6, 4); tent(a, 8, -11, 4.6, 4); tent(a, 22, -17, 4.6, 4);
        watchtower(a, 14, 3); watchtower(a, -27, 2);
        truck(a, 24, -11, true);
        for (const [x, z, h] of [[6.2, 1.6, 1.0], [7.8, 1.2, 0.7], [6.6, 0.0, 0.8], [-5.4, -9.2, 1.1], [-4.0, -9.6, 0.8], [18.4, -14.6, 0.9]]) a.push(cbox(x, z, 1.5, 1.5, 0, h, C.crate));
        wall(a, -8.5, 3.4, -4.0, 3.8, 1.1, C.sand); wall(a, 4.0, 3.8, 8.5, 3.4, 1.1, C.sand);   // sandbag posts inside the gate
        wall(a, -7.5, 8.6, -3.0, 9.0, 1.0, C.rock); wall(a, 3.0, 9.0, 7.5, 8.6, 1.0, C.rock);     // low stone wall at the overlook
        // scrub, acacia trees and granite outside the walls
        for (const [x, z] of [[6, 36], [-6, 30], [14, 24], [-13, 19], [9, 10], [-12, 16], [26, 14], [-26, 16], [36, 9], [-36, 8], [38, -10], [-38, -8],
            [-5, 34], [-9, 31], [-4.5, 28], [5, 30], [8.5, 33], [9.5, 17], [-9, 14], [15, 12], [-17, 12], [20, 8], [-22, 10], [18, 30], [-20, 33], [10, 37], [-12, 39],
            [4.2, 21], [-4.2, 19], [-2.9, 29], [2.8, 33], [-26, 30], [24, 33], [-15, 26], [15, 23], [-31, 24], [31, 28], [-30, 14], [28, 17], [-18, 36], [20, 37], [-9, 9], [7, 7]]) bush(a, x, z);
        for (const [x, z, s] of [[-8.5, 11.5, 1.8], [8.5, 11.5, 1.6], [24, 20, 1.8], [-27, 22, 1.6], [35, -6, 1.8], [-36, -4, 1.8],
            [-11, 19, 0.95], [12, 9, 0.9], [-7.4, 32, 0.8], [9.4, 27, 0.8], [22, 36, 1.4], [-24, 11, 1.1]]) rock(a, x, z, s);
        for (const [x, z, s] of [[-10, 34, 1.15], [11, 31, 1.05], [17, 20, 1.2], [-19, 26, 1.1], [-29, 34, 1.3], [29, 29, 1.2], [36, 17, 1.15], [-35, 19, 1.25], [39, -2, 1.2], [-39, -3, 1.2], [26, 37, 1.1], [-22, 38, 1.1], [-41, 30, 1.25], [41, 26, 1.2], [-6.5, 27, 1.12], [7.2, 23, 1.06], [-13, 20, 1.2], [13.5, 15, 1.12],
            [-16, 29, 1.2], [12, 35, 1.05], [-16, 36, 1.25], [18, 36, 1.1], [4.8, 27, 1.0], [-4.9, 22, 1.05], [26, 24, 1.2], [-30, 26, 1.1]]) tree(a, x, z, s);
        // C Squadron landing zone beside the start: truck, ammo crates and a sandbag post, so the first view has framing
        truck(a, -8.5, 37.5, true);
        for (const [x, z, h] of [[-5.8, 38.6, 0.8], [-5.2, 40.6, 0.5], [6.2, 41.2, 0.9], [6.9, 39.4, 0.5]]) a.push(cbox(x, z, 1.4, 1.4, 0, h, C.crate));
        wall(a, 4.0, 39.6, 7.4, 39.2, 0.9, C.sand);
        // outside sentries, then the camp guard: gate pair, yard patrols, store door, tower marksman, commander in the store
        ents.push(E(0, 0, 15), E(0, 5, 16), E(0, -5, 11), E(0, 0, 2), E(1, 4.6, -1.6), E(0, -6, -1));   // sentries start outside the 21 m sight range of the LZ spawn
        ents.push(E(0, 9, -7), E(0, -16, -8), E(1, 18, -8), E(0, 0, -12.6), E(0, 15, 1), E(2, 13, 0));
        ents.push(E(0, -10, -16), E(0, 21, -23), E(1, -20, -27), E(3, -9.5, -16.6));
        ents.push(ent(5, 4, 20), ent(6, -4, 17), ent(5, 11.6, -9.8), ent(6, -20, -17));
        objs.push(obj(0, 0, 9.5, 5, 'REACH THE OVERLOOK ABOVE THE CAMP'), obj(1, -10, -15.6, 4, 'PLANT CHARGE ON THE STORE HUT', 25, 22), obj(3, 0, -13, 26, 'ELIMINATE THE CAMP GUARDS', 0, 0, 3), obj(4, 0, 40, 5, 'EXFIL TO THE LANDING ZONE'));
        return { art: 1, code: 'OP NEUTRON', name: 'THE LONG WALK', place: 'CHIMOIO, MOZAMBIQUE', date: 'MARCH 1979', type: 0, wp: [3, 0], airstrikes: 0, stealth: false, sky: rgb(198, 154, 110), ground: rgb(150, 130, 92), spawn: { x: 0, z: 40, yaw: 0 }, ex: { x: 0, z: 40 }, brief: 'Walk deep into Mozambique. Reach the overlook, blow the camp store hut, clear the guards and get back to the LZ.', note: 'Op Neutron, Mar 1979: two SAS men reconnoed a ZANLA camp near Chimoio and called in an air strike, then walked out.', boxes: a, ents, objs };
    }

    function mShovel() {
        const a = [], ents = [], objs = [];
        cliffs(a, 4.5);
        // Zambezi river, wide, running east-west across the map
        ground(a, -56, -6, 56, 6, C.water, 0.12);
        ground(a, -56, -8, 56, -6, C.sand, 0.08); ground(a, -56, 6, 56, 8, C.sand, 0.08);
        // north and south approach roads
        ground(a, -2.6, 8, 2.6, 46, C.road, 0.06); ground(a, -2.6, -46, 2.6, -8, C.road, 0.06);
        // Tete bridge: stone abutments, steel deck, girder sides, rail track on top
        bridge(a, -2.6, -8, 2.6, 8, 'z', C.steel);
        a.push(cbox(-3.8, 0, 1.4, 3.0, 0, 3.2, C.darksteel)); a.push(cbox(3.8, 0, 1.4, 3.0, 0, 3.2, C.darksteel));
        a.push(cbox(-3.8, 0, 1.2, 3.0, 3.2, 4.6, C.cliff, C.cliff)); a.push(cbox(3.8, 0, 1.2, 3.0, 3.2, 4.6, C.cliff, C.cliff));
        // stone piers in the river
        a.push(cbox(-3.6, -3.0, 1.6, 1.6, 0, 4.0, C.cliff, C.cliff)); a.push(cbox(3.6, -3.0, 1.6, 1.6, 0, 4.0, C.cliff, C.cliff));
        a.push(cbox(-3.6, 3.0, 1.6, 1.6, 0, 4.0, C.cliff, C.cliff)); a.push(cbox(3.6, 3.0, 1.6, 1.6, 0, 4.0, C.cliff, C.cliff));
        // south bank: fenced camp with HQ hut, store huts, tents, watchtower, truck and crate yard
        wall(a, -34, -46, 34, -44, 2.4, C.wood); wall(a, -36, -44, -34, -10, 2.4, C.wood); wall(a, 34, -44, 36, -10, 2.4, C.wood);
        wall(a, -36, -12, -5, -10, 2.4, C.wood); wall(a, 5, -12, 36, -10, 2.4, C.wood);
        for (const sx of [-1, 1]) { a.push(cbox(sx * 5.6, -11, 1.0, 1.0, 0, 3.0, C.wood)); a.push(cbox(sx * 5.6, -11, 1.4, 1.4, 3.0, 3.3, C.thatch, C.thatch2)); }
        hut(a, 0, -30, 7.2, 6.0, 2.8, C.mud, C.thatch);
        hut(a, -14, -16, 5, 5, 2.3, C.mud, C.thatch); hut(a, 12, -18, 5, 5, 2.3, C.mud, C.thatch);
        hut(a, -22, -28, 5, 5, 2.3, C.mud, C.thatch); hut(a, 20, -30, 5, 5, 2.3, C.mud, C.thatch);
        hut(a, -10, -38, 4.6, 4.4, 2.2, C.wood, C.thatch); hut(a, 10, -38, 4.6, 4.4, 2.2, C.wood, C.thatch);
        tent(a, -24, -22, 4.6, 4); tent(a, 24, -24, 4.6, 4); tent(a, -28, -34, 4.6, 4); tent(a, 28, -34, 4.6, 4);
        watchtower(a, -10, -10); watchtower(a, 10, -10); watchtower(a, -30, -42); watchtower(a, 30, -42);
        truck(a, -28, -38, true); truck(a, 26, -12, true);
        arch(a, 0, -10.8, 0); flagpole(a, -7.2, -16.5); mast(a, 9.6, -40.2);
        drums(a, -22.5, -20.5, 20); drums(a, 22.4, -27.2, -12); fire(a, -5.2, -17.8); fire(a, 18.6, -34.4);
        for (const [x, z] of [[6, -16], [8.2, -15.4], [6.4, -17.6], [10.4, -16.6], [-6, -22], [-4, -21.4]]) a.push(cbox(x, z, 1.6, 1.6, 0, 0.9 + (x === 8.2 ? 0.5 : 0), C.crate));
        wall(a, -11, -13, -6, -12.5, 1.1, C.sand); wall(a, 6, -12.5, 13, -13, 1.1, C.sand);
        // north bank: light scrub and a small watch post
        hut(a, -16, 16, 4.6, 4.6, 2.2, C.mud, C.thatch); tent(a, 18, 20, 4.4, 4);
        watchtower(a, -8, 18); truck(a, 9, 22, true);
        // armoured train parked on the south approach road
        rail(ents, 0, 44, 0, 8, 12, 0.07);
        rail(ents, 0, 8, 0, -8, 13, 0.45);
        rail(ents, 0, -8, 0, -25, 12, 0.07);
        train(ents, 0, -14, 0, 0, 0.07); train(ents, 0, -20, 0, 0, 0.07); train(ents, 0, -26, 0, 1, 0.07);
        // vegetation and rocks on both banks
        for (const [x, z, s] of [[-12, 40, 1.1], [12, 38, 1.1], [-18, 32, 1.2], [18, 29, 1.2], [-9, 24, 1], [12, 18, 1.1], [-20, 14, 1.2], [20, 10, 1.2], [-26, 37, 1.3], [27, 35, 1.3], [-28, 23, 1.2], [29, 19, 1.2], [-26, -16, 1.2], [27, -17, 1.2], [-22, -36, 1.3], [22, -37, 1.3], [-34, -8, 1.2], [35, -9, 1.2], [-38, 20, 1.2], [38, 18, 1.2]]) tree(a, x, z, s);
        for (const [x, z] of [[6, 41], [-7, 35], [13, 23], [-12, 17], [-14, 4], [14, 2], [-22, -9], [24, -20], [-6, -25], [8, -31], [-15, -31], [18, -14], [6, 12], [-7, 8]]) bush(a, x, z);
        for (const [x, z, s] of [[-22, 9, 2.0], [23, 5, 2.2], [-31, 15, 1.6], [32, 25, 1.8], [-32, -25, 1.8], [31, -31, 1.6], [-38, 12, 1.8], [38, 10, 1.8]]) rock(a, x, z, s);
        ents.push(E(0, 0, 32), E(0, -13, 26), E(0, 13, 21), E(1, -6, -6), E(0, 6, -6), E(0, -12, -19), E(1, 9, -20), E(0, -4, -24), E(2, 13, -14));
        ents.push(E(0, -24, -34), E(0, 24, -34), E(1, -30, -42), E(0, 30, -42), E(0, -20, 12), E(2, 20, 12));
        ents.push(ent(5, 4, 33), ent(6, -4, 31), ent(6, -14, -13), ent(5, -17, -17), ent(6, 5, -21), ent(5, -20, 10), ent(6, 12, 16));
        objs.push(obj(1, -1.9, 0, 4, 'PLACE CHARGE ON WEST PIER', 20, 9), obj(1, 1.9, 0, 4, 'PLACE CHARGE ON EAST PIER', 20, 9), obj(1, 0, 0, 4, 'CUT THE CENTRE SPAN', 16, 15), obj(4, 0, 44, 5, 'EXFIL TO THE DROP ZONE'));
        return { art: 2, code: 'OP SHOVEL', name: 'THE BRIDGE', place: 'TETE, MOZAMBIQUE', date: 'DECEMBER 1978', type: 1, wp: [0, 1], airstrikes: 1, stealth: false, sky: rgb(128, 150, 178), ground: rgb(142, 124, 88), spawn: { x: 0, z: 44, yaw: 0 }, ex: { x: 0, z: 44 }, brief: 'A demolition team near Tete must cut the railway bridge. Fight the guards and place three charges on the span.', note: 'Op Shovel, Dec 1978: about 20 SAS paratroopers demolished a Moatize-Beira railway bridge in Mozambique.', boxes: a, ents, objs };
    }

    function mDingo() {
        const a = [], ents = [], objs = [];
        cliffs(a, 4.5);
        ground(a, -2.8, -4, 2.8, 48, C.road, 0.06);
        // perimeter: rear, sides, front with a gate
        wall(a, -38, -44, 38, -42, 2.4, C.wood); wall(a, -40, -42, -38, -4, 2.4, C.wood); wall(a, 38, -42, 40, -4, 2.4, C.wood);
        wall(a, -40, -6, -5, -4, 2.4, C.wood); wall(a, 5, -6, 40, -4, 2.4, C.wood);
        for (const sx of [-1, 1]) { a.push(cbox(sx * 5.6, -5, 1.0, 1.0, 0, 3.0, C.wood)); a.push(cbox(sx * 5.6, -5, 1.4, 1.4, 3.0, 3.3, C.thatch, C.thatch2)); }
        hut(a, 0, -32, 9.2, 7.2, 3.1, C.mud, C.thatch);
        hut(a, -17, -18, 5, 5, 2.3, C.mud, C.thatch); hut(a, -11, -18, 5, 5, 2.3, C.mud, C.thatch);
        hut(a, -26, -13, 5, 5, 2.3, C.mud, C.thatch); hut(a, 26, -13, 5, 5, 2.3, C.mud, C.thatch);
        hut(a, -26, -30, 5, 5, 2.3, C.mud, C.thatch); hut(a, 26, -30, 5, 5, 2.3, C.mud, C.thatch);
        hut(a, -14, -35, 5, 5, 2.3, C.mud, C.thatch); hut(a, 14, -35, 5, 5, 2.3, C.mud, C.thatch);
        tent(a, -20, -25, 4.6, 4); tent(a, 20, -24, 4.6, 4); tent(a, 24, -19, 4.6, 4); tent(a, -25, -20, 4.6, 4);
        watchtower(a, -8, -8); watchtower(a, 8, -8); watchtower(a, -34, -40); watchtower(a, 34, -40);
        truck(a, -31, -36, true); truck(a, 30, -8, true);
        for (const [x, z] of [[12, -23], [14.2, -22.4], [12, -25.2], [16.4, -23.6]]) a.push(cbox(x, z, 1.6, 1.6, 0, 0.9 + (x === 14.2 ? 0.5 : 0), C.crate));
        a.push(cbox(11, -27.5, 3.4, 1.2, 0, 1.0, C.sand)); a.push(cbox(16, -27.5, 3.0, 1.2, 0, 1.0, C.sand));
        arch(a, 0, -5.0, 0); flagpole(a, -6.4, -15.2); mast(a, 6.4, -40.2);
        drums(a, 16.6, -24.8, -10); drums(a, -9.6, -26.4, 20); fire(a, -5.4, -20.6); fire(a, 4.6, -22.6);
        for (const [x, z, s] of [[-10, 41, 1.2], [11, 39, 1.1], [-16, 33, 1.2], [17, 30, 1.2], [-9, 25, 1], [10, 21, 1.1], [-19, 15, 1.2], [19, 13, 1.2], [-26, 38, 1.3], [27, 35, 1.3], [-28, 24, 1.2], [29, 22, 1.2], [-43, 2, 1.3], [43, 0, 1.3], [-44, -24, 1.3], [44, -26, 1.3]]) tree(a, x, z, s);
        for (const [x, z] of [[6, 42], [-7, 35], [14, 26], [-13, 21], [-16, 5], [16, 3], [-44, 22], [45, 18], [-44, -12], [45, -14]]) bush(a, x, z);
        for (const [x, z, s] of [[-20, 44, 1.8], [21, 43, 1.8], [-44, 36, 2.2], [44, 34, 2.2], [-46, 14, 2.0], [46, 10, 2.0]]) rock(a, x, z, s);
        ents.push(E(0, 0, 22), E(0, -11, 10), E(0, 11, 8), E(1, -6, -3), E(1, 6, -3));
        ents.push(E(0, -21, -12), E(0, -12, -12), E(1, 21, -12), E(0, 12, -12), E(0, -26, -36), E(0, 24, -36), E(0, 0, -18), E(1, 24, -22), E(0, -21, -17));
        ents.push(E(0, -4, -27), E(1, 4, -27), E(0, -8, -32), E(0, 8, -32), E(3, 0, -25), E(1, -16, -38), E(0, 16, -39), E(2, -34, -38), E(2, 34, -38));
        ents.push(ent(5, 3, 36), ent(6, -4, 34), ent(6, -22, -8), ent(5, -30, -10), ent(5, 22, -10), ent(6, 30, -34), ent(5, 0, 8));
        objs.push(obj(1, -14, -13.6, 4, 'DEMOLISH THE STORE HUTS', 20, 10), obj(1, 13, -17, 4, 'DESTROY THE AMMO DUMP', 20, 11), obj(3, 0, -30, 13, 'ELIMINATE THE CAMP COMMANDER', 0, 0, 1), obj(4, 0, 48, 5, 'WITHDRAW TO THE LZ'));
        return { art: 3, code: 'OP DINGO', name: 'THE CAMP', place: 'CHIMOIO CAMP, MOZAMBIQUE', date: 'NOVEMBER 1977', type: 2, wp: [0, 1], airstrikes: 2, stealth: false, sky: rgb(134, 158, 190), ground: rgb(150, 128, 90), spawn: { x: 0, z: 48, yaw: 0 }, ex: { x: 0, z: 48 }, brief: 'Cross into Mozambique and hit the ZANLA camp. Level the store huts and ammo dump, kill the commander, break for the LZ.', note: 'Op Dingo, Nov 1977: a large SAS-led raid on ZANLA bases at Chimoio and Tembue, then the war\'s biggest external battle.', boxes: a, ents, objs };
    }

    function mGatling() {
        const a = [], ents = [], objs = [];
        cliffs(a, 4.5);
        ground(a, -2.4, -6, 2.4, 50, C.road, 0.06); ground(a, -32, -10, 32, -5.6, C.road, 0.06); ground(a, 16, -24, 20.4, -6, C.road, 0.06);
        hut(a, 0, -38, 11.0, 8.0, 3.3, C.mud, C.thatch);
        tent(a, -14, -25, 5, 4.2); tent(a, -28, -24, 5, 4.2); tent(a, -32, -33, 5, 4.2); tent(a, 14, -33, 5, 4.2); tent(a, 28, -29, 5, 4.2); tent(a, 30, -15, 5, 4.2); tent(a, -30, -15, 5, 4.2);
        hut(a, -8, -43, 4.6, 4.4, 2.2, C.wood, C.thatch); hut(a, 8, -43, 4.6, 4.4, 2.2, C.wood, C.thatch);
        watchtower(a, -14, -8); watchtower(a, 14, -8); watchtower(a, -34, -42); watchtower(a, 34, -42);
        // mortar pit
        for (const [x, z, w, d] of [[-27, -10, 1.4, 4.6], [-17, -10, 1.4, 4.6], [-22, -14.2, 7.0, 1.2]]) a.push(cbox(x, z, w, d, 0, 0.95, C.sand));
        a.push(cbox(-23.2, -11.4, 0.35, 0.35, 0, 1.5, C.darksteel)); a.push(cbox(-22.8, -11.0, 0.9, 0.9, 0, 0.4, C.darksteel));
        a.push(cbox(-24.8, -7.5, 1.8, 1.6, 0, 0.9, C.crate)); a.push(cbox(-19.6, -7.6, 1.4, 1.4, 0, 0.8, C.crate));
        // ammo dump
        for (const [x, z, h] of [[18, -23.6, 1.0], [20.2, -23.2, 1.3], [16.2, -25.4, 0.9], [19.2, -21.8, 0.9], [21.8, -25.8, 1.1]]) a.push(cbox(x, z, 1.8, 1.8, 0, h, C.crate));
        wall(a, 14, -26.5, 23, -26, 0.9, C.sand); wall(a, 14, -21, 14.5, -25, 0.9, C.sand);
        truck(a, -10, -13, false); truck(a, 26, -38, true);
        arch(a, 0, -4.6, 0); flagpole(a, -6.4, -32.4); mast(a, 8.4, -41.0);
        drums(a, 12.2, -20.2, 15); drums(a, -29.8, -8.2, -10); fire(a, -12.8, -21.4); fire(a, 23.0, -29.4);
        for (const [x, z, s] of [[-11, 43, 1.2], [11, 42, 1.1], [-17, 35, 1.2], [17, 32, 1.2], [-10, 27, 1], [10, 22, 1.1], [-20, 19, 1.2], [21, 15, 1.2], [-28, 39, 1.3], [28, 35, 1.3], [-31, 25, 1.2], [31, 21, 1.2], [-38, 12, 1.3], [38, 10, 1.3], [-40, -8, 1.3], [40, -10, 1.3], [-42, -28, 1.3], [42, -28, 1.3], [-24, -46, 1.2], [24, -47, 1.2], [-40, 34, 1.3], [40, 38, 1.3]]) tree(a, x, z, s);
        for (const [x, z] of [[6, 45], [-7, 38], [14, 28], [-14, 23], [-12, 4], [12, 3], [-34, -8], [35, -8], [-38, -20], [38, -20], [-24, -30], [24, -30], [-12, -40], [12, -40]]) bush(a, x, z);
        for (const [x, z, s] of [[-24, 44, 2.0], [24, 44, 2.0], [-43, 20, 2.2], [43, 18, 2.2], [-40, -36, 2.0], [40, -34, 2.0]]) rock(a, x, z, s);
        ents.push(E(0, 0, 30), E(0, -4, 16), E(0, 4, 8), E(1, -23, -6.6), E(0, -25, -11), E(0, -19, -12), E(0, -29, -7));
        ents.push(E(1, 18, -20), E(0, 21, -21), E(0, 15, -24), E(0, 20, -28));
        ents.push(E(1, -4, -28), E(1, 4, -28), E(0, -7, -35), E(0, 7, -35), E(3, 0, -29), E(0, -13, -21), E(0, 14, -29.5), E(0, -28, -20.5), E(0, 28, -25.5), E(0, 30, -11.5), E(0, -30, -11.5));
        ents.push(E(2, -14, -6.5), E(2, 14, -6.5), E(1, -32, -38), E(0, 32, -38), E(0, 0, -18), E(0, -8, -22), E(0, 8, -22));
        ents.push(ent(5, 3, 38), ent(6, -4, 35), ent(5, -6, 2), ent(6, 22, -8), ent(5, -20.5, -4.8), ent(6, 10, -30), ent(5, 0, 14), ent(6, -6, -34));
        objs.push(obj(1, -22, -7.6, 4, 'SILENCE THE MORTAR PIT', 18, 10), obj(1, 18, -17.4, 4, 'BLOW THE AMMO DUMP', 20, 11), obj(3, 0, -32, 15, 'CLEAR THE MKUSHI HQ', 0, 0, 2), obj(4, 0, 50, 5, 'REACH THE EXTRACTION LZ'));
        return { art: 4, code: 'OP GATLING', name: 'MKUSHI', place: 'MKUSHI, ZAMBIA', date: 'OCTOBER 1978', type: 2, wp: [2, 1], airstrikes: 2, stealth: false, sky: rgb(120, 148, 184), ground: rgb(146, 128, 94), spawn: { x: 0, z: 50, yaw: 0 }, ex: { x: 0, z: 50 }, brief: 'SAS spearheads the raid into Zambia. Silence the mortar pit, blow the ammo dump, clear the HQ, fight back to the LZ.', note: 'Mkushi, Oct 1978: GREEN LEADER told LUSAKA to keep out as the SAS hit ZIPRA. RBC aired it on 22 OCTOBER 1978.', boxes: a, ents, objs };
    }

    function mDice() {
        const a = [], ents = [], objs = [];
        cliffs(a, 4.5);
        // river 1 (east-west at z 18..24) and river 2 (north-south at x 8..14, north of z -6)
        ground(a, -50, 18, 50, 24, C.water, 0.12);
        ground(a, 8, -50, 14, -6, C.water, 0.12);
        ground(a, 8, -8, 14, -6, C.sand, 0.08);
        // roads
        ground(a, -32.5, 24, -23.5, 44, C.road, 0.06); ground(a, -32.5, -36, -23.5, 18, C.road, 0.06);
        ground(a, -40, 44, -23.5, 48, C.road, 0.06);              // spur to the start
        ground(a, -36, -28, 8, -24, C.road, 0.06); ground(a, 14, -28, 38, -24, C.road, 0.06);
        ground(a, 32, -24, 36, 7, C.road, 0.06); ground(a, 32, 17, 36, 44, C.road, 0.06);
        ground(a, 8, 10, 32, 14, C.water, 0.1);                    // small stream at the north culvert
        ground(a, 34, 40, 48, 44, C.road, 0.06);
        // bridges
        bridge(a, -32.5, 15, -23.5, 27, 'z', C.steel);
        bridge(a, 4, -30.5, 18, -21.5, 'x', C.steel);
        bridge(a, 29.5, 7, 38.5, 17, 'z', C.darksteel);
        // small roadside outposts
        hut(a, -15, -34, 4.6, 4.6, 2.2, C.mud, C.thatch); tent(a, 23, 22, 4.4, 4); tent(a, 23, 31, 4.4, 4);
        hut(a, 43, 22, 4.6, 4.6, 2.2, C.mud, C.thatch);
        a.push(cbox(24, 26.5, 2.0, 1.8, 0, 0.9, C.crate)); a.push(cbox(22.4, 27.0, 1.4, 1.4, 0, 0.8, C.crate));
        a.push(cbox(42, 28, 1.6, 1.6, 0, 0.9, C.crate)); a.push(cbox(40.2, 27.6, 1.4, 1.4, 0, 0.8, C.crate));
        watchtower(a, 44, 34);
        flagpole(a, 46.6, 24.6); mast(a, -11.0, -31.0); drums(a, 25.6, 24.4, 15); drums(a, -11.8, -34.6, -15); fire(a, 20.6, 27.2); fire(a, 45.6, 30.6);
        for (const [x, z, s] of [[-42, 36, 1.2], [-16, 40, 1.2], [6, 40, 1.1], [22, 44, 1.2], [42, 46, 1.2], [-40, 10, 1.2], [-16, 8, 1.2], [22, 2, 1.2], [44, 2, 1.2], [-42, -12, 1.2], [-20, -16, 1.2], [0, -14, 1.2], [24, -14, 1.2], [44, -14, 1.2], [-40, -36, 1.3], [26, -40, 1.2], [44, -36, 1.3], [-14, -44, 1.2], [4, 32, 1.1], [26, 19, 1.0]]) tree(a, x, z, s);
        for (const [x, z] of [[-42, 0], [-18, 2], [4, 2], [20, 6], [44, 18], [-14, -26], [6, -34], [22, -34], [42, -26], [-36, -18], [28, 34], [-36, 34], [18, 34]]) bush(a, x, z);
        for (const [x, z, s] of [[-38, 28, 2.0], [-18, 26, 1.6], [22, 26, 1.8], [-42, 18, 2.0], [46, 10, 2.0], [-42, -22, 2.0], [22, -40, 1.8], [46, -30, 2.0]]) rock(a, x, z, s);
        ents.push(E(0, -28, 33), E(0, -28, 9), E(1, -28, -10), E(0, -28, -26), E(0, -12, -26), E(0, 6, -24), E(1, 16, -27), E(0, 24, -26));
        ents.push(E(0, 34, -6), E(0, 34, 22), E(1, 34, 32), E(2, 42, 30), E(0, 39, 40), E(0, 45, 37), E(2, -38, 31), E(0, -22, -32), E(0, 20, 28));
        ents.push(ent(5, -36, 44), ent(6, -33, 43), ent(6, -27, -16), ent(5, -27, -19), ent(5, 35, 3), ent(6, 35, 0), ent(6, 19, 25), ent(5, 41, 41));
        objs.push(obj(1, -28, 21, 4, 'DROP THE SOUTH BRIDGE', 20, 10), obj(1, 11, -26, 4, 'DROP THE RIVER CROSSING', 20, 10), obj(1, 34, 12, 4, 'DROP THE NORTH CULVERT', 18, 10), obj(4, 43, 42, 5, 'REACH THE PICKUP LZ'));
        return { art: 5, code: 'OP DICE', name: 'THE ROAD TO LUSAKA', place: 'LUSAKA ROAD, ZAMBIA', date: 'NOVEMBER 1979', type: 1, wp: [3, 2], airstrikes: 1, stealth: true, sky: rgb(88, 112, 148), ground: rgb(128, 118, 92), spawn: { x: -38, z: 46, yaw: 25 }, ex: { x: 43, z: 42 }, brief: 'A night patrol inside Zambia. Move by road and river, drop three bridges around Lusaka and slip away to the pickup LZ.', note: 'Op Dice, Nov 1979: SAS teams destroyed road bridges around Lusaka, including the Zambia-Tanzania route, then flew out.', boxes: a, ents, objs };
    }

    // Enemy AI defaults: each enemy gets a patrol line (spawn -> P1 -> P2 -> P1 ...), a cover point beside the nearest
    // low wall/hut/sandbag near its post, a role (0 rifleman, 1 squad leader, 2 marksman) and a squad id (0-3).
    R.ROLES = ['Rifleman', 'Squad leader', 'Marksman'];
    R.autoAIEnt = (m, e, idx) => {
        const boxes = m.boxes || []; let bx = 0, bz = 0, best = 1e9;
        for (const b of boxes) { const bh = (b.y1 == null ? 2 : b.y1) - (b.y0 || 0); if (bh < 0.4) continue;
            const hx = (b.x0 + b.x1) / 2, hz = (b.z0 + b.z1) / 2, ddx = e.x - hx, ddz = e.z - hz, d2 = ddx * ddx + ddz * ddz;
            if (d2 > 14 * 14 || d2 >= best) continue; best = d2;
            if (e.x >= b.x0 && e.x <= b.x1 && e.z >= b.z0 && e.z <= b.z1) { bx = b.x1 + 0.9; bz = e.z; }
            else { const qx = Math.max(b.x0, Math.min(b.x1, e.x)), qz = Math.max(b.z0, Math.min(b.z1, e.z)); let vx = e.x - qx, vz = e.z - qz; const vl = Math.hypot(vx, vz) || 1; bx = qx + vx / vl * 0.9; bz = qz + vz / vl * 0.9; }
            bx = Math.round(bx * 2) / 2; bz = Math.round(bz * 2) / 2;
        }
        e.cx = bx; e.cz = bz;
        const cl = (v) => Math.max(-58, Math.min(58, Math.round(v * 2) / 2)), off = (idx % 2 ? 1 : -1) * (3.5 + (idx % 3));
        e.p1x = cl(e.x + off); e.p1z = cl(e.z - off * 0.5); e.p2x = cl(e.x - off); e.p2z = cl(e.z + off * 0.5);
        e.role = (idx % 4 === 0) ? 1 : (idx % 5 === 4 ? 2 : 0); e.squad = Math.floor(idx / 2) % 4;
    };
    R.applyDefaultAI = (m) => { let i = 0; (m.ents || []).forEach(e => { if (!e || e.type > 3 || e.type < 0) return; if (e.cx == null || e.p1x == null || e.role == null || e.squad == null) R.autoAIEnt(m, e, i); i++; }); };

    // Ten authored operations: every mission has its own ground layout, buildings, props and enemy posts.
    function campRoad(a, w) { ground(a, -w, -48, w, 50, C.road, 0.06); }
    function hwall(a, x0, x1, z, h, col, gap) { if (!gap) return wall(a, x0, z - 0.5, x1, z + 0.5, h, col); if (gap[0] > x0) wall(a, x0, z - 0.5, gap[0], z + 0.5, h, col); if (gap[1] < x1) wall(a, gap[1], z - 0.5, x1, z + 0.5, h, col); }
    function vwall(a, x, z0, z1, h, col, gap) { if (!gap) return wall(a, x - 0.5, z0, x + 0.5, z1, h, col); if (gap[0] > z0) wall(a, x - 0.5, z0, x + 0.5, gap[0], h, col); if (gap[1] < z1) wall(a, x - 0.5, gap[1], x + 0.5, z1, h, col); }
    function gate(a, x, z) { for (const sx of [-1, 1]) { a.push(cbox(x + sx * 3.0, z, 1.0, 1.0, 0, 3.0, C.wood)); a.push(cbox(x + sx * 3.0, z, 1.4, 1.4, 3.0, 3.3, C.thatch, C.thatch2)); } arch(a, x, z - 0.5, 0); }
    function plant(a, pts) { for (const p of pts) { if (p[2] === 'b') bush(a, p[0], p[1]); else if (p[2] === 'r') rock(a, p[0], p[1], p[3] || 1.6); else tree(a, p[0], p[1], p[2] || 1.1); } }
    function crates(a, x, z, n) { for (let i = 0; i < n; i++) a.push(cbox(x + (i % 2) * 1.6, z + Math.floor(i / 2) * 1.6, 1.4, 1.4, 0, 0.9, C.crate, null, TEX.wood)); }
    const kit5 = (ents, arr) => { for (const e of arr) ents.push(E(e[0], e[1], e[2])); };
    const om = (objs, arr) => { for (const o of arr) objs.push(obj(o[0], o[1], o[2], o[3], o[4], o[5] || 0, o[6] || 0, o[7] || 0)); };
    const FICT = 'Fictionalised; Rhodesia was an unrecognised white-minority state; casualties disputed.';
    const mk = (c, a, ents, objs) => ({ art: c.art, code: c.code, name: c.name, place: c.place, date: c.date, type: c.type, wp: c.wp, airstrikes: c.airstrikes || 0, stealth: !!c.stealth, sky: c.sky || rgb(128, 152, 184), ground: c.ground || rgb(146, 128, 92), spawn: { x: 0, z: 48, yaw: 0 }, ex: { x: 0, z: 48 }, brief: c.brief, note: c.note, boxes: a, ents, objs });
    function mAztec() {
        const a = [], ents = [], objs = []; cliffs(a, 5.0);
        ground(a, -50, 6, 50, 20, C.water, 0.12); ground(a, -50, 4.5, 50, 6, C.sand, 0.08); ground(a, -50, 20, 50, 21.5, C.sand, 0.08);
        ground(a, -2.8, 21, 3.4, 50, C.road, 0.06); ground(a, -1.8, -4, 2.8, 6, C.earth, 0.06);
        bridge(a, -2.9, 4.0, 2.9, 22.0, 'z', C.wood);
        drums(a, -8.4, 26.4, 20); fire(a, -12.0, 25.2); crates(a, 8.0, 28.0, 3); flagpole(a, -14.0, 30.0);
        hut(a, 0, -36, 9.0, 7.0, 3.0, C.mud, C.thatch);
        hut(a, -14, -19, 5, 5, 2.3, C.mud, C.thatch); hut(a, -17, -29, 5, 5, 2.3, C.mud, C.thatch);
        hut(a, 14, -21, 5, 5, 2.3, C.mud, C.thatch); hut(a, 17, -31, 5, 5, 2.3, C.mud, C.thatch);
        tent(a, -9, -32, 4.6, 4); tent(a, 9, -33, 4.6, 4); watchtower(a, 9, -15);
        flagpole(a, -4, -33); mast(a, 8, -40); fire(a, 4, -23); drums(a, 10.5, -37, 10); crates(a, -6, -24, 4);
        plant(a, [[-9, 44, 1.2], [11, 41, 1.1], [-14, 35, 1.2], [16, 34, 1.2], [-9, 24, 1], [8, 24, 1], [-24, 12, 1.3], [24, 14, 1.2], [-30, -6, 1.3], [30, -8, 1.4], [-36, -20, 1.3], [36, -22, 1.3], [-28, -38, 1.4], [30, -40, 1.4], [-46, 32, 1.4], [46, 30, 1.4], [-44, -10, 1.4], [44, -12, 1.4], [-6, 36, 'b'], [13, 30, 'b'], [-3, 2, 'b'], [12, -10, 'b'], [-20, -10, 'b']]);
        plant(a, [[-22, 44, 'r', 1.9], [23, 45, 'r', 1.8], [-44, 22, 'r', 2.2], [45, 22, 'r', 2.0], [-22, -44, 'r', 2.0], [24, -44, 'r', 2.0]]);
        kit5(ents, [[0, 0, 27], [0, -10, 25], [0, 10, 20], [0, -7, -6], [0, 7, -8], [0, 0, -16], [1, -15, -23], [0, 16, -25], [2, 0, -22], [1, 0, -29]]);
        ents.push(ent(5, 4, 38), ent(6, -4, 38), ent(5, -12, -24), ent(6, 12, -27), ent(5, 0, -12), H(-4, 44, 0));
        ents.push(V(0, 1.8, 45, 0), V(2, -16, 12, 270), V(1, -6, 45, 0));
        om(objs, [[0, 0, 11, 5, 'REACH THE PONTOON CROSSING'], [1, 0, 5.4, 4, 'CUT THE PONTOON BRIDGE', 20, 10], [4, 0, 48, 5, 'EXFIL TO THE DZ']]);
        return mk({ art: 6, code: 'OP AZTEC', name: 'THE CROSSING', place: 'ZAMBEZI ESCARPMENT', date: 'JANUARY 1978', type: 0, wp: [0, 3], airstrikes: 1, stealth: true, sky: rgb(112, 156, 196), brief: 'Walk the river line, cross the pontoon and cut it behind you, then slip back to the DZ before first light.', note: 'Recon and demolition task. ' + FICT }, a, ents, objs);
    }
    function mBumper() {
        const a = [], ents = [], objs = []; cliffs(a, 4.5); campRoad(a, 2.8); ground(a, -8, -30, 8, -4, C.earth2, 0.065, TEX.earth);
        hwall(a, -24, 24, -4, 2.4, C.wood, [-4, 4]); hwall(a, -24, 24, -40, 2.4, C.wood);
        vwall(a, -24, -40, -4, 2.4, C.wood); vwall(a, 24, -40, -4, 2.4, C.wood);
        gate(a, 0, -4); watchtower(a, -7, -7); watchtower(a, 7, -7);
        hut(a, 0, -32, 10, 6.2, 3.2, C.mud, C.thatch);
        hut(a, -15, -15, 5, 5, 2.3, C.mud, C.thatch); hut(a, -16, -31, 5, 5, 2.3, C.mud, C.thatch); hut(a, 15, -16, 5, 5, 2.3, C.mud, C.thatch);
        tent(a, -10, -27, 4.6, 4); tent(a, 10, -12, 4.6, 4);
        drums(a, 18, -29, 10); drums(a, 19.4, -30.6, -20); fire(a, 17.4, -26.2); drums(a, -19, -10, 15);
        crates(a, -6.5, -24, 4); crates(a, 11, -22, 4); flagpole(a, -6, -37); mast(a, 8, -37); arch(a, 0, -4.5, 0);
        truck(a, 12.5, -8.5, false); fire(a, -2, -16);
        plant(a, [[-11, 44, 1.2], [12, 41, 1.1], [-16, 34, 1.2], [17, 32, 1.2], [-9, 26, 1], [9, 22, 1], [-33, 10, 1.3], [33, 12, 1.3], [-33, -10, 1.3], [33, -12, 1.3], [-34, -30, 1.3], [34, -32, 1.4], [-28, -45, 1.4], [30, -45, 1.4], [-46, 32, 1.4], [46, 34, 1.4], [-46, -20, 1.4], [46, -22, 1.4], [8, 36, 'b'], [-14, 28, 'b'], [-28, 2, 'b'], [28, 0, 'b']]);
        plant(a, [[-22, 44, 'r', 1.9], [23, 45, 'r', 1.8], [-46, 14, 'r', 2.2], [46, 16, 'r', 2.1], [-38, 42, 'r', 1.8], [40, 40, 'r', 1.8]]);
        kit5(ents, [[0, 0, 2], [0, -5, 4], [0, 5, 6], [0, -8, -12], [0, 8, -17], [0, 0, -22], [0, -6, -26.5], [0, 8, -26], [0, 14, -22], [1, -14, -20], [1, 15, -20], [2, -17, -11.5]]);
        ents.push(ent(5, 4, 40), ent(6, -4, 38), ent(5, -2, -18), ent(6, 3, -8), ent(5, 16, -36), V(0, 1.8, 45, 0), V(1, -5.5, 45, 0));
        om(objs, [[0, 0, 1, 5, 'REACH THE DEPOT GATE'], [1, 0, -27, 4, 'BLOW THE AMMO STORE', 20, 11], [1, 18, -25.8, 4, 'BURN THE FUEL DUMP', 18, 10], [4, 0, 48, 5, 'WITHDRAW TO THE LZ']]);
        return mk({ art: 7, code: 'OP BUMPER', name: 'THE DEPOT', place: 'INYANGA, RHODESIA', date: 'FEBRUARY 1978', type: 1, wp: [1, 0], airstrikes: 1, sky: rgb(126, 150, 178), brief: 'A supply depot feeds the border groups. Reach the gate, blow the ammo store and the fuel dump, and pull out.', note: 'Fictionalised depot raid. ' + FICT }, a, ents, objs);
    }
    function mCauldron() {
        const a = [], ents = [], objs = []; cliffs(a, 4.5);
        ground(a, -2.4, 8, 2.4, 50, C.road, 0.06); ground(a, -22, -30, 22, 10, C.earth2, 0.065, TEX.earth);
        hut(a, 0, -25, 6.5, 5.5, 2.5, C.mud, C.thatch);
        hut(a, -12, -4, 5, 5, 2.3, C.mud, C.thatch); hut(a, -12, -15, 5, 5, 2.3, C.mud, C.thatch);
        hut(a, -5.5, -21, 5, 5, 2.3, C.mud, C.thatch); hut(a, 5.5, -21, 5, 5, 2.3, C.mud, C.thatch);
        hut(a, 12, -15, 5, 5, 2.3, C.mud, C.thatch); hut(a, 12, -4, 5, 5, 2.3, C.mud, C.thatch);
        hut(a, -10, 4, 5, 5, 2.3, C.mud, C.thatch); hut(a, 10, 4, 5, 5, 2.3, C.mud, C.thatch);
        fire(a, 0, -6); drums(a, -15, -1, 15); crates(a, -4, -17, 3); flagpole(a, -4, -28);
        watchtower(a, 17, -22);
        wall(a, 15, 2, 27, 2.5, 1.1, C.wall); wall(a, 15, 11.5, 27, 12, 1.1, C.wall); wall(a, 26.5, 2, 27, 12, 1.1, C.wall);
        wall(a, 15, 2, 15.5, 5.5, 1.1, C.wall); wall(a, 15, 8.5, 15.5, 12, 1.1, C.wall);
        plant(a, [[-9, 44, 1.2], [11, 41, 1.1], [-15, 36, 1.2], [16, 33, 1.2], [-8, 28, 1], [8, 24, 1], [-24, 16, 1.3], [25, 17, 1.2], [-24, -12, 1.3], [24, -12, 1.3], [-28, -34, 1.4], [28, -32, 1.4], [-36, 34, 1.4], [37, 35, 1.4], [-40, -8, 1.4], [40, -6, 1.4], [-6, 35, 'b'], [13, 31, 'b'], [-6, 12, 'b'], [6, 12, 'b'], [-22, -24, 'b'], [22, -28, 'b'], [-26, 24, 'b'], [27, 24, 'b']]);
        plant(a, [[-22, 44, 'r', 1.9], [23, 45, 'r', 1.8], [-44, 22, 'r', 2.2], [45, 24, 'r', 2.0], [-32, -44, 'r', 2.0], [30, -44, 'r', 2.0]]);
        kit5(ents, [[0, 0, 3], [0, -5, -2], [0, 5, -3], [0, -14, -9], [0, 14, -9], [0, -6.5, -14], [0, 6, -16], [0, 0, -30], [0, 20, 7], [0, -17, 5], [1, 12, 9]]);
        ents.push(ent(5, 4, 42), ent(6, -4, 40), ent(5, -8, 8), ent(6, 7, 8.5), H(-4, 44, 0), V(0, 2, 45, 0), V(1, -6, 45, 0));
        om(objs, [[0, 0, 8, 5, 'ENTER THE VILLAGE'], [1, 0, -20.5, 4, 'DEMOLISH THE VILLAGE STORE', 20, 10], [4, 0, 48, 5, 'WITHDRAW TO THE LZ']]);
        return mk({ art: 8, code: 'OP CAULDRON', name: 'THE VILLAGE', place: 'MANICA, MOZAMBIQUE', date: 'APRIL 1978', type: 2, wp: [2, 1], airstrikes: 2, sky: rgb(136, 160, 190), ground: rgb(152, 126, 88), brief: 'Clear the village that shelters the group. Fight through the huts, level the store and break for the LZ.', note: 'Fictionalised village raid. ' + FICT }, a, ents, objs);
    }
    function mEland() {
        const a = [], ents = [], objs = []; cliffs(a, 4.5);
        ground(a, -50, 14, 50, 26, C.water, 0.12); ground(a, -50, 12.5, 50, 14, C.sand, 0.08); ground(a, -50, 26, 50, 27.5, C.sand, 0.08);
        ground(a, -2.8, 27, 3.4, 50, C.road, 0.06); ground(a, -2.8, -50, 2.8, 13.5, C.road, 0.06); ground(a, -32, -8.5, 32, -3.5, C.road, 0.06);
        bridge(a, -2.9, 13.5, 2.9, 26.5, 'z', C.darksteel);
        truck(a, -14, -6, false); truck(a, -6, -6, false); truck(a, 9, -6, false);
        drums(a, -20, -9, 10); fire(a, -23, -5.5); crates(a, 14, -3, 3);
        hut(a, -16, -16, 5, 5, 2.3, C.mud, C.thatch); hut(a, 16, -18, 5, 5, 2.3, C.mud, C.thatch); tent(a, 10, -14, 4.6, 4);
        watchtower(a, 8, -10); flagpole(a, -8, -14); arch(a, 0, -12, 0); drums(a, 20, -5, -15); fire(a, 4, -14); crates(a, -8, -20, 4);
        plant(a, [[-11, 44, 1.2], [12, 41, 1.1], [-17, 34, 1.2], [18, 33, 1.2], [-24, 14, 1.3], [24, 15, 1.2], [-34, 6, 1.3], [34, 8, 1.3], [-34, -20, 1.4], [34, -22, 1.4], [-28, -42, 1.4], [30, -42, 1.4], [-44, -12, 1.4], [44, -10, 1.4], [8, 38, 'b'], [-14, 30, 'b'], [-20, 2, 'b'], [22, 0, 'b'], [-6, -24, 'b'], [8, -26, 'b']]);
        plant(a, [[-22, 44, 'r', 1.9], [23, 45, 'r', 1.8], [-44, 20, 'r', 2.2], [44, 22, 'r', 2.0], [-22, -46, 'r', 2.0], [24, -46, 'r', 2.0]]);
        kit5(ents, [[0, 0, 32], [0, -9, 28], [0, 9, 28], [0, -15, -1], [0, 11, -1], [0, -4, -10], [0, 6, -11], [0, -14, -13], [0, 16, -12], [0, -22, -9], [0, 22, -9], [2, 0, -22]]);
        ents.push(ent(5, 4, 40), ent(6, -4, 38), ent(5, -20, -11.5), ent(6, 22, -12), H(-4, 44, 0), V(0, 2, 45, 0), V(2, -16, 18, 270), V(1, -6, 45, 0));
        om(objs, [[0, 0, -2, 5, 'REACH THE CONVOY ROAD'], [1, 0, -6, 5, 'DESTROY THE CONVOY', 20, 11], [0, 0, -13, 5, 'SEIZE THE ROAD JUNCTION'], [4, 0, 48, 5, 'WITHDRAW TO THE LZ']]);
        return mk({ art: 9, code: 'OP ELAND', name: 'THE CONVOY', place: 'TETE ROAD, MOZAMBIQUE', date: 'MAY 1978', type: 1, wp: [3, 1], airstrikes: 1, sky: rgb(128, 152, 184), brief: 'A convoy is parked by the river crossing. Reach the road, destroy the trucks and hold the junction.', note: 'Fictionalised convoy task. ' + FICT }, a, ents, objs);
    }
    function mGriffin() {
        const a = [], ents = [], objs = []; cliffs(a, 4.5);
        ground(a, -50, 14, 50, 26, C.water, 0.12); ground(a, -50, 12.5, 50, 14, C.sand, 0.08); ground(a, -50, 26, 50, 27.5, C.sand, 0.08);
        ground(a, -2.8, 27, 3.4, 50, C.road, 0.06); ground(a, -2.8, -48, 2.8, 13.5, C.road, 0.06);
        bridge(a, -2.9, 13.5, 2.9, 26.5, 'z', C.steel);
        hwall(a, -22, 22, -4, 2.4, C.wood, [-4, 4]); hwall(a, -22, 22, -28, 2.4, C.wood);
        vwall(a, -22, -28, -4, 2.4, C.wood); vwall(a, 22, -28, -4, 2.4, C.wood);
        gate(a, 0, -4); watchtower(a, -8, -7); watchtower(a, 8, -7);
        hut(a, -12, -22, 5, 5, 2.3, C.mud, C.thatch); hut(a, 0, -25, 7, 5.5, 2.8, C.mud, C.thatch); hut(a, 12, -22, 5, 5, 2.3, C.mud, C.thatch);
        tent(a, -14, -13, 4.6, 4); tent(a, 14, -13, 4.6, 4);
        wall(a, -10, -9, -4, -8.5, 1.0, C.sand); wall(a, 4, -9, 10, -8.5, 1.0, C.sand);
        crates(a, -16, -25, 4); flagpole(a, -5, -24); drums(a, 8, -24, 10); fire(a, -8, -18); mast(a, 16, -25);
        plant(a, [[-11, 44, 1.2], [12, 41, 1.1], [-17, 34, 1.2], [18, 33, 1.2], [-26, 12, 1.3], [26, 13, 1.2], [-32, -2, 1.3], [32, -4, 1.3], [-32, -20, 1.4], [32, -22, 1.4], [-28, -38, 1.4], [29, -37, 1.4], [-44, -12, 1.4], [44, -10, 1.4], [8, 38, 'b'], [-14, 30, 'b'], [-28, -12, 'b'], [28, -13, 'b']]);
        plant(a, [[-22, 44, 'r', 1.9], [23, 45, 'r', 1.8], [-44, 20, 'r', 2.2], [44, 22, 'r', 2.0], [-20, -44, 'r', 2.0], [24, -44, 'r', 2.0]]);
        kit5(ents, [[0, 0, 32], [0, -9, 28], [0, 9, 28], [0, -4, 10], [0, 4, 10], [0, 0, 3], [0, -6, -5], [0, 6, -6], [0, -10, -12], [0, 10, -12], [0, 0, -14], [1, -16, -17], [1, 16, -17], [2, 0, -19]]);
        ents.push(ent(5, 4, 40), ent(6, -4, 38), ent(5, -19, -9.5), ent(6, 19, -9.5), V(0, 2, 45, 0), V(2, -16, 18, 270), V(1, -6, 45, 0));
        om(objs, [[1, -1.9, 20, 4, 'PLACE CHARGE ON WEST SPAN', 18, 9], [1, 1.9, 20, 4, 'PLACE CHARGE ON EAST SPAN', 18, 9], [1, 0, 20, 4, 'CUT THE CENTRE SPAN', 16, 15], [4, 0, 48, 5, 'EXFIL TO THE DZ']]);
        return mk({ art: 10, code: 'OP GRIFFIN', name: 'THE BRIDGEHEAD', place: 'RUYA RIVER, MOZAMBIQUE', date: 'JUNE 1978', type: 1, wp: [1, 2], airstrikes: 1, sky: rgb(128, 152, 184), brief: 'A road bridge carries supplies across the Ruya. Place three charges on the span and fight back to the LZ.', note: 'Fictionalised bridge task. ' + FICT }, a, ents, objs);
    }
    function mHeavy() {
        const a = [], ents = [], objs = []; cliffs(a, 4.5); campRoad(a, 2.8); ground(a, -7, -28, 7, -4, C.earth2, 0.065, TEX.earth);
        hwall(a, -30, 30, -6, 2.4, C.wood, [-4, 4]); hwall(a, -30, 30, -42, 2.4, C.wood);
        vwall(a, -30, -42, -6, 2.4, C.wood); vwall(a, 30, -42, -6, 2.4, C.wood);
        gate(a, 0, -6); watchtower(a, -7, -9); watchtower(a, 7, -9);
        hut(a, 0, -34, 12, 7, 3.4, C.mud, C.thatch); hut(a, -19, -34, 8, 6, 3.0, C.mud, C.thatch);
        hut(a, -22, -15, 5, 5, 2.3, C.mud, C.thatch); hut(a, 22, -22, 5, 5, 2.3, C.mud, C.thatch);
        tent(a, 16, -12, 4.6, 4); tent(a, -14, -12, 4.6, 4);
        drums(a, 20, -35, 10); drums(a, 21.4, -36.6, -20); fire(a, 19.4, -32); crates(a, 8.5, -29, 4); crates(a, -8.5, -29, 4);
        truck(a, 12, -18, false); flagpole(a, -10, -38); mast(a, 10, -38); fire(a, -2, -20);
        rail(ents, 6, 48, 6, 2, 12, 0.07); train(ents, 6, 4.6, 0, 1, 0.07); train(ents, 6, 10.8, 0, 0, 0.07); train(ents, 6, 17.0, 0, 0, 0.07);
        plant(a, [[-12, 44, 1.2], [15, 41, 1.1], [-17, 34, 1.2], [18, 33, 1.2], [-26, 12, 1.3], [26, 13, 1.2], [-40, -2, 1.3], [40, -4, 1.3], [-40, -20, 1.4], [40, -22, 1.4], [-30, -47, 1.4], [30, -47, 1.4], [-46, -12, 1.4], [46, -10, 1.4], [-18, 38, 'b'], [14, 32, 'b'], [-36, 8, 'b'], [36, 6, 'b'], [-6, -26, 'b'], [12, -26, 'b']]);
        plant(a, [[-22, 44, 'r', 1.9], [23, 45, 'r', 1.8], [-46, 22, 'r', 2.2], [46, 24, 'r', 2.0], [-20, -46, 'r', 2.0], [24, -46, 'r', 2.0]]);
        ents.push(E(0, 0, 0), E(0, -5, 2), E(0, 5, 4), E(0, -8, -13), E(0, 8, -15), E(0, 0, -22), E(0, -2.5, -26), E(0, 7, -27), E(0, 15, -27), E(1, -14, -18), E(1, 14, -24), E(2, -22, -26), E(3, -10, -31.5), E(0, 20, -18), E(0, 24, -12));
        ents.push(ent(5, 4, 40), ent(6, -4, 38), ent(5, 0, -18), ent(6, 3, -12), ent(5, 14, -36), V(0, 2.0, 45, 0), V(1, -6, 45, 0));
        om(objs, [[1, 0, -28.5, 4, 'BLOW THE STORE HUTS', 20, 12], [1, 20, -30.5, 4, 'DESTROY THE AMMO DUMP', 20, 11], [3, 0, -30, 14, 'ELIMINATE THE CAMP COMMANDER', 0, 0, 1], [4, 0, 48, 5, 'WITHDRAW TO THE LZ']]);
        return mk({ art: 11, code: 'OP HEAVY', name: 'THE STORE', place: 'CHIMOIO BELT, MOZAMBIQUE', date: 'JULY 1978', type: 2, wp: [0, 1], airstrikes: 2, sky: rgb(122, 146, 178), ground: rgb(144, 124, 88), brief: 'Stores and an ammo dump sit inside the belt camp. Blow both, kill the commander, and leave by the south road.', note: 'Fictionalised supply raid. ' + FICT }, a, ents, objs);
    }
    function mQuartz() {
        const a = [], ents = [], objs = []; cliffs(a, 4.5); campRoad(a, 2.8); ground(a, -4, -30, 10, -18, C.earth, 0.065, TEX.earth);
        rail(ents, -6, 48, -6, 4, 12, 0.07); train(ents, -6, 6.6, 0, 1, 0.07); train(ents, -6, 12.8, 0, 0, 0.07); train(ents, -6, 19.0, 0, 0, 0.07);
        for (const sx of [-1, 1]) { a.push(solid(4 + sx * 2.2, -29, 0.7, 0.7, 0, 4.6)); a.push(solid(4 + sx * 1.6, -30.2, 0.6, 0.6, 0, 4.2)); }
        a.push(box(0.4, 4.4, -29.4, 7.6, 4.9, -28.6, C.darksteel, null, TEX.metal)); a.push(box(1.0, 5.5, -30.1, 7.0, 5.9, -29.3, C.thatch, C.thatch2, TEX.thatch));
        ground(a, 2.4, -28.4, 5.6, -25.6, C.cliff, 0.09, TEX.stone);
        a.push(box(2.0, 0, -25.6, 6.0, 1.0, -25.2, C.wood, null, TEX.wood));
        rock(a, -6, -32, 1.8); rock(a, 13, -32, 1.7); rock(a, -2, -34, 1.5); rock(a, -22, -18, 2.2); rock(a, -24, -13, 1.7); rock(a, 22, -24, 2.0); rock(a, 24, -19, 1.5);
        hut(a, -14, -14, 5, 5, 2.3, C.mud, C.thatch); hut(a, 14, -12, 5, 5, 2.3, C.mud, C.thatch); hut(a, -16, -28, 5, 5, 2.3, C.mud, C.thatch); hut(a, -4, -34, 4.6, 4.2, 2.1, C.mud, C.thatch);
        tent(a, 11, -19, 4.6, 4); tent(a, -8, -20, 4.6, 4); watchtower(a, 10, -7); flagpole(a, 9, -29); drums(a, 11, -27, 12); fire(a, -6, -9); crates(a, -11, -22, 4);
        plant(a, [[-9, 44, 1.2], [11, 41, 1.1], [-15, 35, 1.2], [17, 34, 1.2], [-20, 12, 1.3], [22, 14, 1.2], [-28, -4, 1.3], [28, -6, 1.3], [-32, -24, 1.4], [32, -26, 1.4], [-30, -42, 1.4], [30, -42, 1.4], [-44, 30, 1.4], [44, 32, 1.4], [-44, -8, 1.4], [44, -10, 1.4], [-12, 36, 'b'], [13, 31, 'b'], [-18, -6, 'b'], [18, -2, 'b'], [8, -36, 'b']]);
        plant(a, [[-22, 44, 'r', 1.8], [23, 45, 'r', 1.9], [-42, 22, 'r', 2.2], [43, 24, 'r', 2.1], [-24, -44, 'r', 2.2], [19, -44, 'r', 1.9]]);
        kit5(ents, [[0, 0, 14], [0, 4, 10], [0, -4, 8], [0, 10, 2], [0, -12, 0], [0, -14, -8], [0, 13, -8], [0, -4.5, -16.5], [0, 12, -22], [0, 0, -22], [1, 15, -28], [2, -14, -22]]);
        ents.push(ent(5, 4, 40), ent(6, -4, 38), ent(5, -10, -26), ent(6, 18, -14), ent(5, 2, -6), V(0, 2.0, 45, 0), H(-4, 44, 0));
        om(objs, [[0, 0, 6, 5, 'REACH THE MINE TRACK'], [1, 4, -22, 4, 'DROP THE MINE SHAFT', 20, 12], [4, 0, 48, 5, 'EXFIL TO THE DZ']]);
        return mk({ art: 12, code: 'OP QUARTZ', name: 'THE MINE', place: 'MUTARE HIGHLANDS', date: 'AUGUST 1978', type: 1, wp: [3, 0], airstrikes: 1, sky: rgb(118, 150, 188), brief: 'A mine shaft supplies the border groups. Reach the highlands camp, drop the shaft and withdraw before daybreak.', note: 'Fictionalised mine task. ' + FICT }, a, ents, objs);
    }
    function mSnoop() {
        const a = [], ents = [], objs = []; cliffs(a, 4.5);
        ground(a, -1.8, -14, 1.8, 50, C.earth2, 0.06, TEX.earth); ground(a, -20, -36, 20, -8, C.grass2, 0.065, TEX.grass);
        fire(a, -3, -20); fire(a, 3, -23); fire(a, 0, -17);
        hut(a, -10, -24, 5, 5, 2.3, C.mud, C.thatch); hut(a, -12, -14, 5, 5, 2.3, C.mud, C.thatch);
        hut(a, 11, -16, 5, 5, 2.3, C.mud, C.thatch); hut(a, 9, -27, 5, 5, 2.3, C.mud, C.thatch);
        tent(a, -6, -31, 4.6, 4); tent(a, 5, -31, 4.6, 4);
        flagpole(a, 6, -24); drums(a, -8, -28, 15);
        watchtower(a, 15, -21); crates(a, -14, -28, 3);
        plant(a, [[-9, 44, 1.2], [11, 41, 1.1], [-15, 35, 1.2], [16, 33, 1.2], [-8, 27, 1], [9, 23, 1], [-22, 10, 1.3], [23, 12, 1.2], [-22, -6, 1.3], [22, -8, 1.3], [-26, -22, 1.4], [26, -24, 1.4], [-32, -36, 1.4], [32, -38, 1.4], [-40, 26, 1.4], [40, 24, 1.4], [-40, -10, 1.4], [42, -12, 1.4], [6, 34, 'b'], [-12, 29, 'b'], [-16, 2, 'b'], [16, 0, 'b'], [-18, -32, 'b'], [18, -32, 'b'], [-6, -8, 'b'], [6, -8, 'b']]);
        plant(a, [[-22, 44, 'r', 1.9], [23, 45, 'r', 1.8], [-44, 22, 'r', 2.2], [45, 24, 'r', 2.0], [-24, -44, 'r', 2.0], [26, -44, 'r', 2.0]]);
        kit5(ents, [[0, 0, 28], [0, -8, 18], [0, 9, 16], [0, -6, 2], [0, 6, 0], [0, -12, -8], [0, 12, -10], [2, -6, -28], [0, 1, -28], [1, 0, -35]]);
        ents.push(ent(5, 4, 40), ent(6, -4, 38), ent(5, 12, -6), ent(6, -12, -4), H(-4, 42, 0), H(7, -4, 120), V(0, 2, 45, 0), V(1, -6, 45, 0));
        om(objs, [[0, 0, 8, 5, 'FOLLOW THE CAMP TRACK'], [0, 0, -20, 6, 'SEARCH THE CAMPFIRE SITE'], [2, 0, -22, 4, 'MARK THE CAMPFIRE CAMP', 25, 20], [4, 0, 48, 5, 'EXFIL TO THE DZ']]);
        return mk({ art: 13, code: 'OP SNOOP', name: 'THE CAMPFIRE', place: 'GORONGOSA, MOZAMBIQUE', date: 'DECEMBER 1978', type: 0, wp: [2, 3], airstrikes: 2, stealth: true, sky: rgb(106, 142, 182), brief: 'Find the camp by its fires, mark it for the strike and get clear before the aircraft arrive.', note: 'Fictionalised recon task. ' + FICT }, a, ents, objs);
    }
    function mUric() {
        const a = [], ents = [], objs = []; cliffs(a, 4.0);
        ground(a, -2.2, -34, 2.2, 50, C.earth, 0.06); ground(a, -16, -34, 16, -6, C.earth2, 0.065, TEX.earth);
        rock(a, -18, -16, 2.0); rock(a, -21, -24, 1.8); rock(a, -13, -30, 1.7); rock(a, 19, -18, 2.1); rock(a, 21, -27, 1.8); rock(a, 11, -33, 1.6);
        hut(a, -8, -21, 5, 5, 2.3, C.mud, C.thatch); hut(a, 0, -29, 5.5, 5, 2.4, C.mud, C.thatch); hut(a, 8, -22, 5, 5, 2.3, C.mud, C.thatch);
        tent(a, -14, -11, 4.4, 3.8); tent(a, 12, -11, 4.4, 3.8);
        crates(a, -0.8, -16.5, 4); drums(a, -5, -9, 10); drums(a, 4, -13, -15); fire(a, 6, -17); flagpole(a, 3, -32); watchtower(a, -10, -11);
        truck(a, 16, 30, true); drums(a, 18.4, 30.2, 10); fire(a, 14, 34);
        plant(a, [[-9, 44, 1.2], [11, 41, 1.1], [-16, 35, 1.3], [19, 26, 1.2], [-8, 24, 1], [8, 20, 1], [-22, 14, 1.3], [23, 12, 1.2], [-24, -4, 1.3], [25, -6, 1.3], [-30, -20, 1.4], [31, -22, 1.4], [-26, -40, 1.4], [28, -41, 1.4], [-42, 30, 1.4], [42, 32, 1.4], [-42, -10, 1.4], [43, -12, 1.4], [6, 34, 'b'], [-12, 28, 'b'], [-18, 4, 'b'], [18, 2, 'b'], [-4, -4, 'b'], [5, -5, 'b'], [-16, -36, 'b'], [16, -36, 'b']]);
        plant(a, [[-22, 44, 'r', 1.9], [23, 45, 'r', 1.8], [-44, 22, 'r', 2.2], [45, 24, 'r', 2.0], [-24, -46, 'r', 2.0], [26, -46, 'r', 2.0]]);
        kit5(ents, [[0, 0, 30], [0, -6, 22], [0, 7, 18], [0, 0, 10], [0, -10, 4], [0, 10, 2], [0, -19, -12.5], [0, 16, -14], [0, -6, -25], [0, 8, -27], [2, 0, -35], [1, -12, -18], [1, 12, -24]]);
        ents.push(ent(5, 4, 40), ent(6, -4, 38), ent(5, -4, 8), ent(6, 4, 6), H(-4, 44, 0), V(0, 2.0, 44, 0), V(1, -6, 44, 0));
        om(objs, [[0, 0, 2, 5, 'REACH THE BUSH CAMP'], [1, 0, -12, 4, 'CUT THE SUPPLY CACHE', 20, 11], [4, 0, 48, 5, 'EXFIL TO THE LZ']]);
        return mk({ art: 14, code: 'OP URIC', name: 'THE COLD TRAIL', place: 'LUPANE, RHODESIA', date: 'JANUARY 1979', type: 1, wp: [1, 3], airstrikes: 1, sky: rgb(130, 152, 178), ground: rgb(148, 126, 90), brief: 'Track the group to a bush camp, cut the supply cache and get back to the pickup point.', note: 'Fictionalised cache task. ' + FICT }, a, ents, objs);
    }
    function mWinter() {
        const a = [], ents = [], objs = []; cliffs(a, 4.5);
        ground(a, -50, 14, 50, 26, C.water, 0.12); ground(a, -50, 12.5, 50, 14, C.sand, 0.08); ground(a, -50, 26, 50, 27.5, C.sand, 0.08);
        ground(a, -2.8, 27, 3.4, 50, C.road, 0.06); ground(a, -2.8, -48, 2.8, 13.5, C.road, 0.06);
        bridge(a, -2.9, 13.5, 2.9, 26.5, 'z', C.darksteel);
        wall(a, -12, -1, -2, -0.5, 1.0, C.sand); wall(a, 2, -1, 12, -0.5, 1.0, C.sand);
        truck(a, -1.6, -8, true); truck(a, 1.6, -8, true);
        hut(a, 8, -10, 5, 5, 2.3, C.mud, C.thatch); hut(a, -10, -13, 6, 5, 2.4, C.mud, C.thatch);
        watchtower(a, -7, -4); watchtower(a, 7, -4);
        flagpole(a, 8, -19); drums(a, 5, -16, 12); drums(a, 6.4, -17, -10); fire(a, -5, -18); crates(a, -4, -22, 4);
        tent(a, -14, -22, 4.6, 4); tent(a, 14, -24, 4.6, 4);
        plant(a, [[-11, 44, 1.2], [12, 41, 1.1], [-17, 34, 1.2], [18, 33, 1.2], [-26, 12, 1.3], [26, 13, 1.2], [-32, -2, 1.3], [32, -4, 1.3], [-32, -24, 1.4], [32, -26, 1.4], [-26, -42, 1.4], [28, -42, 1.4], [-44, -12, 1.4], [44, -10, 1.4], [8, 38, 'b'], [-14, 30, 'b'], [-20, 2, 'b'], [20, 0, 'b'], [-20, -30, 'b'], [18, -32, 'b']]);
        plant(a, [[-22, 44, 'r', 1.9], [23, 45, 'r', 1.8], [-44, 20, 'r', 2.2], [44, 22, 'r', 2.0], [-20, -46, 'r', 2.0], [24, -46, 'r', 2.0]]);
        kit5(ents, [[0, 0, 32], [0, -8, 28], [0, 8, 28], [0, -4, 8], [0, 4, 8], [0, 0, 2], [0, -8, -4], [0, -3, -3], [1, 3, -3], [0, 8, -4], [0, 0, -14], [0, -12, -8], [0, 12, -10], [0, -15, -18], [1, 12, -17], [1, 0, -24], [2, 8, -27]]);
        ents.push(ent(5, 4, 40), ent(6, -4, 38), ent(5, -12, 2), ent(6, 12, 0), H(-4, 44, 0), V(0, 2, 45, 0), V(2, -16, 18, 270), V(1, -6, 45, 0));
        om(objs, [[1, 0, 20, 4, 'DROP THE LAST BRIDGE', 20, 12], [3, 0, -8, 16, 'CLEAR THE ROAD BLOCK', 0, 0, 3], [4, 0, 48, 5, 'FINAL PICKUP AT THE LZ']]);
        return mk({ art: 15, code: 'OP WINTER', name: 'THE LAST ROAD', place: 'LUSAKA OUTSKIRTS, ZAMBIA', date: 'FEBRUARY 1980', type: 2, wp: [3, 2], airstrikes: 2, sky: rgb(128, 152, 184), brief: 'The last road bridge inside Zambia. Drop the span, clear the road block and make the final pickup.', note: 'Fictionalised; 1980, Zimbabwe independent; unrecognised white-minority state; casualties disputed.' }, a, ents, objs);
    }
    R.MISSIONS_DEFAULT = () => [mNeutron(), mShovel(), mDingo(), mGatling(), mDice(), mAztec(), mBumper(), mCauldron(), mEland(), mGriffin(), mHeavy(), mQuartz(), mSnoop(), mUric(), mWinter()];
    const artMax = () => Math.max(0, (ART ? ART.art.length : 16) - 1);
    R.defaults = () => {
        const ms = R.MISSIONS_DEFAULT(); ms.forEach((m, i) => { if (m.art == null) m.art = Math.min(i + 1, artMax()); if (!Array.isArray(m.script)) m.script = R.defaultScript(m, i); R.applyDefaultAI(m); });
        return { version: 1, title: 'BATTLE FOR RHODESIA: C SQUADRON', health: 100, enemyPct: 100, keys: R.KEYS_DEFAULT(), weapons: R.WEAPONS_DEFAULT(), enemies: R.ENEMIES_DEFAULT(), missions: ms, note: R.NOTES.history };
    };
    R.freshMission = (i) => {
        const m = { script: [], art: Math.min(1 + ((i || 0) % Math.max(1, artMax())), artMax()), code: 'OP NEW', name: 'NEW PATROL', place: 'ZAMBEZI VALLEY', date: '1978', type: 0, wp: [0, 1], airstrikes: 0, stealth: false, sky: rgb(118, 154, 190), ground: rgb(148, 126, 90), spawn: { x: 0, z: 44, yaw: 0 }, ex: { x: 0, z: 44 }, brief: 'A new mission. Edit the brief, place objectives and build the map.', note: 'Add a short historical note for this mission.', boxes: [], ents: [], objs: [] };
        const a = m.boxes; cliffs(a, 4.5); ground(a, -2.4, -4, 2.4, 44, C.road, 0.06);
        hut(a, -10, -16, 5, 5, 2.3, C.mud, C.thatch); tree(a, 9, 30, 1.1); tree(a, -10, 22, 1.1); rock(a, 8, 8, 1.4);
        m.ents.push(ent(0, -2, -12), ent(0, 4, -10), ent(5, 4, 40), ent(6, -4, 38));
        m.objs.push(obj(0, 0, -8, 5, 'REACH THE CAMP OVERLOOK'), obj(4, 0, 44, 5, 'EXFIL TO THE LZ'));
        return m;
    };
    R.freshBlock = (name) => ({ x0: -3, y0: 0, z0: -3, x1: 3, y1: 2.3, z1: 3, col: [148, 122, 88].slice(), top: [176, 146, 86].slice(), label: name || 'hut' });
    R.PALETTE = [
        { id: 'hut', name: 'Hut', kind: 'compound', make: (x, z) => { const b = []; hut(b, x, z, 5, 5, 2.3, C.mud, C.thatch); return b; } },
        { id: 'tent', name: 'Tent', kind: 'compound', make: (x, z) => { const b = []; tent(b, x, z, 5, 4); return b; } },
        { id: 'tower', name: 'Watchtower', kind: 'compound', make: (x, z) => { const b = []; watchtower(b, x, z); return b; } },
        { id: 'tree', name: 'Tree', kind: 'cover', make: (x, z) => { const b = []; tree(b, x, z, 1.1); return b; } },
        { id: 'rock', name: 'Rock', kind: 'cover', make: (x, z) => { const b = []; rock(b, x, z, 1.4); return b; } },
        { id: 'wall', name: 'Wall 8m', kind: 'cover', make: (x, z) => { const b = []; wall(b, x - 4, z - 0.3, x + 4, z + 0.3, 2.2, C.wood); return b; } },
        { id: 'sandbag', name: 'Sandbags 4m', kind: 'cover', make: (x, z) => { const b = []; wall(b, x - 2, z - 0.4, x + 2, z + 0.4, 1.0, C.sand); return b; } },
        { id: 'truck', name: 'Truck', kind: 'compound', make: (x, z) => { const b = []; truck(b, x, z, true); return b; } },
        { id: 'flagpole', name: 'Flagpole', kind: 'compound', make: (x, z) => { const b = []; flagpole(b, x, z, 1); return b; } },
        { id: 'mast', name: 'Radio mast', kind: 'compound', make: (x, z) => { const b = []; mast(b, x, z, 1); return b; } },
        { id: 'arch', name: 'Camp gate arch', kind: 'compound', make: (x, z) => { const b = []; arch(b, x, z, 0, 1); return b; } },
        { id: 'drums', name: 'Fuel drums', kind: 'cover', make: (x, z) => { const b = []; drums(b, x, z, 0); return b; } },
        { id: 'fire', name: 'Campfire', kind: 'compound', make: (x, z) => { const b = []; fire(b, x, z); return b; } },
        { id: 'water', name: 'Water 12x8', kind: 'terrain', make: (x, z) => [box(x - 6, 0, z - 4, x + 6, 0.12, z + 4, C.water, null, TEX.water)] },
        { id: 'road', name: 'Road 4x12', kind: 'terrain', make: (x, z) => [box(x - 2, 0, z - 6, x + 2, 0.06, z + 6, C.road, null, TEX.earth)] },
        { id: 'crate', name: 'Crates', kind: 'cover', make: (x, z) => [cbox(x, z, 2.0, 2.0, 0, 1.0, C.crate, null, TEX.wood), cbox(x + 1.4, z + 0.2, 1.3, 1.3, 0, 0.8, C.crate, null, TEX.wood)] },
        { id: 'stonewall', name: 'Stone wall 8m', kind: 'cover', make: (x, z) => [box(x - 4, 0, z - 0.4, x + 4, 2.6, z + 0.4, C.rock, C.rock, TEX.stone)] },
        { id: 'enemy', name: 'Enemy: militia', kind: 'enemy', enemy: 0 },
        { id: 'enemy1', name: 'Enemy: gunner', kind: 'enemy', enemy: 1 },
        { id: 'enemy2', name: 'Enemy: marksman', kind: 'enemy', enemy: 2 },
        { id: 'enemy3', name: 'Enemy: commander', kind: 'enemy', enemy: 3 },
        { id: 'health', name: 'Health pack', kind: 'pickup', pickup: 5 },
        { id: 'ammo', name: 'Ammo box', kind: 'pickup', pickup: 6 },
        { id: 'rover', name: 'Vehicle: Land Rover', kind: 'vehicle', vehicle: 8 },
        { id: 'heli', name: 'Vehicle: Alouette III', kind: 'vehicle', vehicle: 9 },
        { id: 'boat', name: 'Vehicle: River boat', kind: 'vehicle', vehicle: 10 },
        { id: 'horse', name: 'Horse (mounted trooper)', kind: 'ent', ent: 11 },
        { id: 'rail', name: 'Railway track 6 m', kind: 'ent', ent: 12 },
        { id: 'railbridge', name: 'Railway bridge 6 m', kind: 'ent', ent: 13 },
        { id: 'wagon', name: 'Train wagon', kind: 'ent', ent: 14 },
        { id: 'loco', name: 'Locomotive', kind: 'ent', ent: 15 }
    ];

    /* ------------------------------------------------------------------ validation */
    function nearRect(x, z, r, b) { return x + r > b.x0 && x - r < b.x1 && z + r > b.z0 && z - r < b.z1; }
    function blocksAt(b, y) { return b.y0 < y + 1.6 && b.y1 > y + 0.62; }
    function cellFree(boxes, x, z, y) {
        if (Math.abs(x) > 61.2 || Math.abs(z) > 61.2) return false;
        for (const b of boxes) if (blocksAt(b, y == null ? 0 : y) && nearRect(x, z, 0.46, b)) return false;
        return true;
    }
    R.cellFree = cellFree;
    function reachSet(boxes, spawn, half) {
        const step = 1, n = Math.floor((half || 61) * 2) + 1, off = Math.floor(n / 2);
        const id = (ix, iz) => (iz + off) * n + (ix + off);
        const inb = (ix, iz) => ix >= -off && ix <= off && iz >= -off && iz <= off;
        const seen = new Uint8Array(n * n);
        let sx = Math.round(spawn.x), sz = Math.round(spawn.z);
        if (!cellFree(boxes, sx, sz)) {                     // find the closest free cell to the spawn
            let best = null, bd = 1e9;
            for (let dz = -3; dz <= 3; dz++) for (let dx = -3; dx <= 3; dx++) if (cellFree(boxes, sx + dx, sz + dz)) { const d = dx * dx + dz * dz; if (d < bd) { bd = d; best = [sx + dx, sz + dz]; } }
            if (!best) return { seen, n, off, step, startOk: false };
            sx = best[0]; sz = best[1];
        }
        const q = [[sx, sz]]; seen[id(sx, sz)] = 1;
        for (let qi = 0; qi < q.length; qi++) {
            const [x, z] = q[qi];
            for (const [dx, dz] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) {
                const nx = x + dx, nz = z + dz; if (!inb(nx, nz)) continue; const k = id(nx, nz); if (seen[k]) continue;
                if (!cellFree(boxes, nx, nz)) continue; seen[k] = 1; q.push([nx, nz]);
            }
        }
        return { seen, n, off, step, startOk: true };
    }
    R.analyze = (m) => {
        const boxes = m.boxes || [], half = 61, n = half * 2 + 1, off = half;
        const reach = reachSet(boxes, m.spawn || { x: 0, z: 0 }, half), idx = (x, z) => (z + off) * n + (x + off);
        const cellReach = (x, z) => { const ix = Math.round(x), iz = Math.round(z); return ix >= -off && ix <= off && iz >= -off && iz <= off && reach.seen[idx(ix, iz)]; };
        const objReach = (o) => {
            const r = Math.max(1, o.radius || 3), R0 = Math.ceil(r);
            for (let dz = -R0; dz <= R0; dz++) for (let dx = -R0; dx <= R0; dx++) { if (dx * dx + dz * dz > r * r) continue; if (cellReach(o.x + dx, o.z + dz)) return true; }
            return false;
        };
        return { cellReach, objReach, startOk: reach.startOk, reach };
    };
    R.escape = s => String(s == null ? '' : s).replace(/[^\x20-\x7E]/g, ' ').replace(/\s+/g, ' ').trim();

    R.validate = (P) => {
        const D = P && P.rhodesia; const problems = [], warnings = [];
        if (!D || typeof D !== 'object') return { ok: false, problems: ['no Rhodesia campaign data (P.rhodesia)'], warnings, stats: { missions: 0 } };
        const title = R.escape(D.title || '').slice(0, 31);
        if (!title) problems.push('the game title is empty');
        const ms = Array.isArray(D.missions) ? D.missions : [];
        if (ms.length < 1) problems.push('the campaign needs at least one mission');
        if (ms.length > 15) problems.push('the DS campaign holds at most 15 missions');
        if (!Array.isArray(D.weapons) || D.weapons.length < 2) problems.push('the game needs at least two weapons');
        if (!Array.isArray(D.enemies) || D.enemies.length < 1) problems.push('the game needs at least one enemy type');
        const wp = D.weapons || [], et = D.enemies || [];
        if (wp.length > 4) problems.push('the DS engine holds at most 4 weapons');
        if (et.length > 4) problems.push('the DS engine holds at most 4 enemy types');
        wp.forEach((w, i) => { if (!R.escape(w.name)) problems.push('weapon ' + (i + 1) + ' has no name'); if (!(w.dmg > 0 && w.rate > 0 && w.mag > 0)) problems.push('weapon ' + (i + 1) + ' needs damage, rate and magazine above zero'); });
        et.forEach((e, i) => { if (!R.escape(e.name)) problems.push('enemy ' + (i + 1) + ' has no name'); if (!(e.hp > 0 && e.spd > 0 && e.dmg > 0)) problems.push('enemy ' + (i + 1) + ' needs health, speed and damage above zero'); });
        if (!(D.enemyPct >= 50 && D.enemyPct <= 200)) problems.push('enemy toughness must be 50-200%');
        { const ky = Array.isArray(D.keys) ? D.keys : R.KEYS_DEFAULT(); if (ky.length !== 6 || ky.some(v => !(Number.isInteger(v) && v >= 0 && v < 6))) problems.push('control bindings must be six button codes 0-5'); }
        let totalBoxes = 0, totalEnts = 0, totalObjs = 0, totalEnemies = 0;
        ms.forEach((m, mi) => {
            const tag = 'mission ' + (mi + 1) + ' (' + (R.escape(m.code) || '?') + ')';
            const boxes = m.boxes || [], ents = m.ents || [], objs = m.objs || [];
            if (!R.escape(m.code)) problems.push(tag + ': no operation code');
            if (!R.escape(m.name)) problems.push(tag + ': no mission name');
            if (!objs.length) problems.push(tag + ': no objectives');
            if (objs.length > 12) problems.push(tag + ': more than 12 objectives');
            if (boxes.length > 280) problems.push(tag + ': ' + boxes.length + ' boxes; the DS engine allows 280');
            { const npr = ((boxes.props) || []).length; if (npr > 170) problems.push(tag + ': ' + npr + ' scenery props; the DS engine allows 170'); }
            if (ents.length > 60) problems.push(tag + ': ' + ents.length + ' entities; the DS engine allows 60');
            { let ai = 0; (m.ents || []).forEach((e, ei) => { if (!e || e.type > 3 || e.type < 0) return; ai++; const b = tag + ': enemy ' + ai;
                if (e.role != null && ![0, 1, 2].includes(e.role)) problems.push(b + ' has an unknown role'); if (e.squad != null && !(Number.isInteger(e.squad) && e.squad >= 0 && e.squad <= 3)) problems.push(b + ' squad must be 0-3');
                for (const k of ['cx', 'cz', 'p1x', 'p1z', 'p2x', 'p2z']) if (e[k] != null && !(Number.isFinite(+e[k]) && +e[k] >= -62 && +e[k] <= 62)) problems.push(b + ' field ' + k + ' must be inside the map'); }); }
            { const scr = Array.isArray(m.script) ? m.script : [];
              if (scr.length > 12) problems.push(tag + ': more than 12 script beats');
              scr.forEach((sc, si) => { const b = tag + ': script beat ' + (si + 1);
                if (![0, 1, 2, 3, 4, 5, 6, 7].includes(sc.trig)) problems.push(b + ' has an unknown trigger'); if (![0, 1, 2, 3].includes(sc.who)) problems.push(b + ' has an unknown speaker');
                if (![0, 1, 2, 3].includes(sc.cam)) problems.push(b + ' has an unknown camera'); if (![0, 1, 2, 3, 4, 5].includes(sc.act)) problems.push(b + ' has an unknown action');
                if ((sc.trig === 5 || sc.trig === 6) && !(+sc.x >= 1)) problems.push(b + ' needs X at least 1 (seconds or kills)');
                if (!(Number.isFinite(+sc.dur) && +sc.dur >= 0 && +sc.dur <= 255)) problems.push(b + ' duration must be 0-255 frames');
                const tx = R.escape(sc.text || ''); if (!tx) problems.push(b + ' has no radio text'); if (tx.length > 39) problems.push(b + ' radio text is over 39 characters');
                if (!Number.isFinite(+sc.x) || !Number.isFinite(+sc.z) || !(+sc.r >= 0)) problems.push(b + ' needs numeric x, z and radius'); }); }
            if (m.art != null && !(Number.isInteger(m.art) && m.art >= 0 && m.art < (ART ? ART.art.length : 1))) problems.push(tag + ': loading art must be 0-' + ((ART ? ART.art.length : 1) - 1));
            if (![0, 1, 2].includes(m.type)) problems.push(tag + ': unknown mission type');
            if (!(m.wp && m.wp.length === 2 && Number.isInteger(m.wp[0]) && Number.isInteger(m.wp[1]) && m.wp[0] >= 0 && m.wp[1] >= 0 && m.wp[0] < wp.length && m.wp[1] < wp.length)) problems.push(tag + ': starting weapons must be two valid weapon indices');
            if (!(m.spawn && Number.isFinite(+m.spawn.x) && Number.isFinite(+m.spawn.z))) problems.push(tag + ': no spawn point');
            let enemies = 0, heals = 0, ammo = 0;
            ents.forEach((e, ei) => { if (e.type >= 0 && e.type <= 3) { enemies++; if (!Number.isInteger(e.type) || e.type >= et.length) problems.push(tag + ': enemy ' + (ei + 1) + ' uses a missing enemy type'); } else if (e.type === 5) heals++; else if (e.type === 6) ammo++; else if (e.type >= 8 && e.type <= 11) { /* drivable mount: 8 Land Rover, 9 Alouette III, 10 river boat, 11 horse */ } else if (e.type >= 12 && e.type <= 15) { /* static railway: 12 track, 13 bridge span, 14 wagon, 15 locomotive */ } else { problems.push(tag + ': entity ' + (ei + 1) + ' has unknown type ' + e.type); } if (!cellFree(boxes, +e.x, +e.z)) warnings.push(tag + ': entity ' + (ei + 1) + ' at ' + e.x + ',' + e.z + ' starts inside or too close to an obstacle'); });
            if (enemies > 40) problems.push(tag + ': ' + enemies + ' enemies; the DS engine allows 40');
            if (enemies === 0) warnings.push(tag + ': no enemies on the map');
            boxes.forEach((b, bi) => {
                if (![b.x0, b.y0, b.z0, b.x1, b.y1, b.z1].every(Number.isFinite) || !(b.x1 > b.x0 && b.y1 > b.y0 && b.z1 > b.z0)) { problems.push(tag + ': box ' + (bi + 1) + ' is empty or invalid'); return; }
                if (Math.min(b.x0, b.z0) < -70 || Math.max(b.x1, b.z1) > 70) warnings.push(tag + ': box ' + (bi + 1) + ' lies outside the map edge');
                if (!Array.isArray(b.col) || b.col.length < 3) problems.push(tag + ': box ' + (bi + 1) + ' has no colour');
                if (b.tex != null && !(Number.isInteger(b.tex) && b.tex >= 0 && b.tex < 7)) problems.push(tag + ': box ' + (bi + 1) + ' has an unknown texture (0-6)');
            });
            if (!cellFree(boxes, +m.spawn.x, +m.spawn.z)) problems.push(tag + ': the spawn at ' + m.spawn.x + ',' + m.spawn.z + ' is inside an obstacle');
            const A = R.analyze(m);
            if (!A.startOk || !A.cellReach(+m.spawn.x, +m.spawn.z)) problems.push(tag + ': no walkable route from the spawn');
            let exfil = 0, elim = 0;
            objs.forEach((o, oi) => {
                const ot = tag + ' objective ' + (oi + 1);
                if (![0, 1, 2, 3, 4].includes(o.kind)) problems.push(ot + ': unknown objective kind');
                if (![o.x, o.z].every(Number.isFinite)) problems.push(ot + ': no position');
                if (!(o.radius >= 1.5 && o.radius <= 30)) problems.push(ot + ': radius must be 1.5-30 m');
                if (o.kind === 4) exfil++;
                if (o.kind === 3) elim++;
                if (o.kind === 1 || o.kind === 2) { if (!(o.hold >= 2 && o.hold <= 100)) problems.push(ot + ': hold length must be 0.2-10.0 s'); if (o.text == null || !R.escape(o.text)) problems.push(ot + ': no text'); }
                if (o.kind !== 3 && !A.objReach(o)) problems.push(ot + ' ("' + (R.escape(o.text) || '') + '") cannot be reached on foot from the spawn');
                if (o.kind === 3) {
                    const fl = o.flags | 0; if (fl < 0 || fl > 3) problems.push(ot + ': target mode must be 0-3');
                    let tagged = 0, hasCmd = false, hasLead = false;
                    ents.forEach(e => { if (e.type < 0 || e.type > 3) return; if (e.type === 3) hasCmd = true; if (e.role === 1) hasLead = true; });
                    ents.forEach(e => { if (e.type < 0 || e.type > 3) return;
                        const inr = Math.hypot(+e.x - o.x, +e.z - o.z) <= o.radius;
                        if (fl === 3 || (fl === 1 && (hasCmd ? e.type === 3 : inr)) || (fl === 2 && ((hasCmd || hasLead) ? (e.type === 3 || e.role === 1) : inr)) || (fl === 0 && inr)) tagged++; });
                    if (!tagged) warnings.push(ot + ': no enemies match its target mode, so it clears at once');
                }
                if (o.kind !== 3 && !A.objReach(o) && o.power >= 8) { /* the blast is not a path issue */ }
            });
            if (!exfil) problems.push(tag + ': needs an extraction objective (kind 4) as the last objective');
            else if (objs[objs.length - 1].kind !== 4) problems.push(tag + ': extraction must be the last objective');
            totalBoxes += boxes.length; totalEnts += ents.length; totalObjs += objs.length; totalEnemies += enemies;
        });
        return { ok: problems.length === 0, problems, warnings, stats: { missions: ms.length, boxes: totalBoxes, entities: totalEnts, enemies: totalEnemies, objectives: totalObjs, weapons: wp.length, enemyTypes: et.length } };
    };

    /* ------------------------------------------------------------------ binary pack */
    const s16 = v => Math.max(-32768, Math.min(32767, Math.round(v)));
    const u16 = v => Math.max(0, Math.min(65535, Math.round(v)));
    const u8 = v => Math.max(0, Math.min(255, Math.round(v)));
    function putStr(b, o, n, s) { const t = R.escape(s).slice(0, n - 1); for (let i = 0; i < n; i++) b[o + i] = i < t.length ? t.charCodeAt(i) & 127 : 0; }
    function packW3DW(D) {
        const wp = D.weapons.slice(0, 4), et = D.enemies.slice(0, 4), size = 80 + wp.length * 24 + et.length * 16;
        const b = new Uint8Array(size), v = new DataView(b.buffer); let o = 0;
        const U8 = x => { b[o++] = x & 255; }, U16 = x => { v.setUint16(o, x & 0xffff, true); o += 2; }, I16 = x => { v.setInt16(o, s16(x), true); o += 2; };
        const m0 = D.missions[0] || {};
        U8(6); U8(0); U16(0); U16(0); U8(wp.length); U8(et.length);
        I16((m0.spawn ? m0.spawn.x : 0) * 8); I16((m0.spawn ? m0.spawn.z : 0) * 8); I16(m0.spawn ? m0.spawn.yaw || 0 : 0); I16(62 * 8);
        U16(rgb15(m0.sky || [118, 154, 190])); U16(rgb15(m0.sky || [118, 154, 190])); U16(rgb15(m0.ground || [148, 126, 90])); U16(0);
        I16(0); I16(0); U16(0); U16(0);
        putStr(b, o, 32, String(D.title || 'BATTLE FOR RHODESIA').toUpperCase().slice(0, 31)); o += 32;
        U16(Math.round(6.4 * 10)); U16(0); U16(22 * 10); U16(D.health || 100); U16(0); U16(0); U16(0); U16(0);
        if (o !== 80) throw new Error('W3DW header size ' + o);
        for (const w of wp) {
            putStr(b, o, 12, String(w.name || 'GUN').toUpperCase()); o += 12;
            U8(u8(w.dmg)); U8(u8(w.rate)); U8(u8(w.mag)); U8(u8(w.pellets || 1)); U16(u16(w.reserve)); U8(u8(w.spread)); U8(w.auto ? 1 : 0); U16(u16(w.reload)); U8(0); U8(0);
        }
        for (const e of et) { U16(u16(e.hp)); U16(0); U16(u16((e.spd || 2.4) * 10)); U8(u8(e.dmg)); U8(u8(e.cd || 50)); U8(u8(e.burst || 1)); U8(u8(e.acc || 5)); U16(u16(e.score || 100)); U8(u8(e.scale || 100)); U8(u8(e.range || 16)); U16(rgb15(e.col || [100, 100, 80])); }
        if (o !== size) throw new Error('W3DW size ' + o + ' vs ' + size);
        return b;
    }
    function packRHOD(D) {
        const ms = D.missions.slice(0, 15), parts = [];
        const head = new Uint8Array(8); head[0] = 1; head[1] = ms.length; head[2] = u8(D.enemyPct || 100); parts.push(head);
        for (let mi = 0; mi < ms.length; mi++) {
            const m = ms[mi];
            R.applyDefaultAI(m);
            const boxes = (m.boxes || []).slice(0, 280), ents = (m.ents || []).slice(0, 60), objs = (m.objs || []).slice(0, 12), scr = (Array.isArray(m.script) ? m.script : []).slice(0, 12);
            const aiE = ents.filter(e => e.type <= 3);
            const hdr = new Uint8Array(352), v = new DataView(hdr.buffer);
            hdr[0] = m.type & 3; hdr[1] = (m.wp && m.wp[0]) | 0; hdr[2] = (m.wp && m.wp[1]) | 0; hdr[3] = m.stealth ? 1 : 0; hdr[4] = u8(m.airstrikes || 0);
            hdr[6] = u8(scr.length); hdr[7] = u8(aiE.length);
            hdr[5] = u8(ART && Number.isInteger(m.art) && m.art >= 0 && m.art < ART.art.length ? m.art : Math.min(1 + (mi % Math.max(1, artMax())), artMax()));
            v.setInt16(8, s16((m.spawn ? m.spawn.x : 0) * 8), true); v.setInt16(10, s16((m.spawn ? m.spawn.z : 0) * 8), true); v.setInt16(12, s16(m.spawn ? m.spawn.yaw || 0 : 0), true);
            v.setUint16(14, boxes.length, true); v.setUint16(16, ents.length, true); v.setUint16(18, objs.length, true);
            v.setUint16(20, rgb15(m.sky || [118, 154, 190]), true); v.setUint16(22, rgb15(m.ground || [148, 126, 90]), true);
            { const ky = Array.isArray(D.keys) && D.keys.length === 6 ? D.keys : R.KEYS_DEFAULT(); let bm = 0; for (let i = 0; i < 6; i++) bm |= (Math.max(0, Math.min(5, ky[i] | 0)) << (i * 3)); v.setUint16(24, bm & 0xffff, true); v.setUint16(26, (bm >> 16) & 0xff, true); }
            v.setInt16(28, s16((m.ex ? m.ex.x : 0) * 8), true); v.setInt16(30, s16((m.ex ? m.ex.z : 0) * 8), true);
            putStr(hdr, 32, 16, m.code || ''); putStr(hdr, 48, 24, m.name || ''); putStr(hdr, 72, 24, m.place || ''); putStr(hdr, 96, 16, m.date || ''); putStr(hdr, 112, 120, m.brief || ''); putStr(hdr, 232, 120, m.note || '');
            parts.push(hdr);
            for (const b of boxes) {
                const x = new Uint8Array(24), dv = new DataView(x.buffer);
                dv.setInt16(0, s16(b.x0 * 8), true); dv.setInt16(2, s16(b.y0 * 8), true); dv.setInt16(4, s16(b.z0 * 8), true); dv.setInt16(6, s16(b.x1 * 8), true); dv.setInt16(8, s16(b.y1 * 8), true); dv.setInt16(10, s16(b.z1 * 8), true);
                dv.setUint16(12, rgb15(b.col || [150, 120, 90]), true); dv.setUint16(14, rgb15(b.top || b.col || [150, 120, 90]), true); x[16] = (b.kind || 0) & 255; x[17] = (b.axis || 0) & 255; dv.setInt16(18, s16((b.h0 || 0) * 8), true); dv.setInt16(20, s16((b.h1 || 0) * 8), true); dv.setInt16(22, b.tex == null ? 0 : s16(b.tex), true); parts.push(x);
            }
            for (const e of ents) {
                const x = new Uint8Array(8), dv = new DataView(x.buffer);
                x[0] = e.type & 255; x[1] = (e.flags || 0) & 255; dv.setInt16(2, s16(e.x * 8), true); dv.setInt16(4, s16((e.y || 0) * 8), true); dv.setInt16(6, s16(e.z * 8), true); parts.push(x);
            }
            for (const o of objs) {
                const x = new Uint8Array(50), dv = new DataView(x.buffer);
                x[0] = o.kind & 255; x[1] = u8(o.hold || 0); x[2] = (o.flags || 0) & 255; x[3] = u8(o.power || 0); dv.setInt16(4, s16(o.x * 8), true); dv.setInt16(6, s16(o.z * 8), true); dv.setUint16(8, u16((o.radius || 4) * 8), true); putStr(x, 10, 40, o.text || ''); parts.push(x);
            }
            for (const sc of scr) {
                const x = new Uint8Array(56), dv = new DataView(x.buffer);
                x[0] = sc.trig & 255; x[1] = (sc.who || 0) & 255; x[2] = (sc.cam || 0) & 255; x[3] = (sc.act || 0) & 255; x[4] = u8(sc.dur == null ? 150 : sc.dur);
                dv.setInt16(8, s16(+sc.x || 0), true); dv.setInt16(10, s16(+sc.z || 0), true); dv.setUint16(12, u16(Math.max(0, +sc.r || 0)), true); putStr(x, 16, 40, sc.text || ''); parts.push(x);
            }
            for (const e of aiE) {
                const x = new Uint8Array(16), dv = new DataView(x.buffer);
                dv.setInt16(0, s16(+e.p1x || 0), true); dv.setInt16(2, s16(+e.p1z || 0), true); dv.setInt16(4, s16(+e.p2x || 0), true); dv.setInt16(6, s16(+e.p2z || 0), true);
                dv.setInt16(8, s16(+e.cx || 0), true); dv.setInt16(10, s16(+e.cz || 0), true); x[12] = (e.role || 0) & 255; x[13] = (e.squad || 0) & 255; parts.push(x);
            }
        }
        let n = 0; for (const p of parts) n += p.length;
        const out = new Uint8Array(n); let at = 0; for (const p of parts) { out.set(p, at); at += p.length; }
        return out;
    }
    // scenery mesh props (RPRP): per mission u16 count then 8-byte records [type, yaw, x*8, z*8, scale*256]
    R.packRPRP = function (D) {
        const ms = (D.missions || []).slice(0, 15), parts = [];
        const head = new Uint8Array(8); head[0] = 1; head[1] = ms.length; parts.push(head);
        for (const m of ms) {
            const ps = ((m.boxes && m.boxes.props) || []).filter(p => p && p.t >= 0 && p.t <= 11).slice(0, 170);
            const b = new Uint8Array(2 + ps.length * 8), dv = new DataView(b.buffer);
            dv.setUint16(0, ps.length, true);
            ps.forEach((p, i) => { const o = 2 + i * 8; b[o] = p.t & 255; b[o + 1] = (p.yaw || 0) & 255; dv.setInt16(o + 2, s16((+p.x || 0) * 8), true); dv.setInt16(o + 4, s16((+p.z || 0) * 8), true); dv.setUint16(o + 6, u16((+p.s || 1) * 256), true); });
            parts.push(b);
        }
        let n = 0; for (const p of parts) n += p.length;
        const out = new Uint8Array(n); let at = 0; for (const p of parts) { out.set(p, at); at += p.length; }
        return out;
    };
    R.packW3DW = packW3DW; R.packRHOD = packRHOD;

    /* pre-rendered art pack: each section is [1, count, 0..0] then u16 length + PT texture per entry */
    const b64dec = s => { if (node) return new Uint8Array(Buffer.from(s, 'base64')); const bin = atob(s), out = new Uint8Array(bin.length); for (let i = 0; i < bin.length; i++) out[i] = bin.charCodeAt(i); return out; };
    function packSeq(list) {
        const ps = list.map(x => b64dec(typeof x === 'string' ? x : x.data)), n = ps.reduce((a, p) => a + p.length, 0);
        const out = new Uint8Array(8 + ps.length * 2 + n), dv = new DataView(out.buffer); out[0] = 1; out[1] = ps.length; let o = 8;
        for (const p of ps) { dv.setUint16(o, p.length, true); o += 2; out.set(p, o); o += p.length; }
        return out;
    }
    // LZSS (4 KB window, 3-18 byte matches) for the 16 art screens: each entry is a u32 length with bit 31 set when compressed, then the payload (u32 raw length + stream).
    function lzss(src) {
        const N = src.length, out = [], head = new Int32Array(4096).fill(-1), prev = new Int32Array(N).fill(-1);
        const hash = p => ((src[p] << 4) ^ (src[p + 1] || 0)) & 4095;
        let pos = 0, fp = -1, bits = 0, flag = 0;
        while (pos < N) {
            if (bits === 0) { fp = out.length; out.push(0); flag = 0; }
            const h = hash(pos); let bl = 0, bo = 0, cand = head[h], chain = 0, max = Math.min(18, N - pos);
            while (cand >= 0 && pos - cand < 4096 && chain < 24) { let l = 0; while (l < max && src[cand + l] === src[pos + l]) l++; if (l > bl) { bl = l; bo = pos - cand; if (l === max) break; } cand = prev[cand]; chain++; }
            prev[pos] = head[h]; head[h] = pos;
            if (bl >= 3) { out.push(bo & 255, ((bo >> 8) & 15) | ((bl - 3) << 4)); flag |= 1 << bits; for (let k = 1; k < bl; k++) { if (pos + k < N) { const hh = hash(pos + k); prev[pos + k] = head[hh]; head[hh] = pos + k; } } pos += bl; }
            else { out.push(src[pos]); pos++; }
            bits++; if (bits === 8) { out[fp] = flag; bits = 0; }
        }
        if (bits) out[fp] = flag;
        return Uint8Array.from(out);
    }
    R._lzss = lzss;
    function packSeqLz(list) {
        const ps = list.map(x => { const raw = b64dec(typeof x === 'string' ? x : x.data), c = lzss(raw); if (c.length + 4 >= raw.length) return { z: 0, d: raw };
            const d = new Uint8Array(4 + c.length), dv = new DataView(d.buffer); dv.setUint32(0, raw.length, true); d.set(c, 4); return { z: 1, d }; });
        const n = ps.reduce((a, p) => a + p.d.length, 0), out = new Uint8Array(8 + ps.length * 4 + n), dv = new DataView(out.buffer); out[0] = 1; out[1] = ps.length; let o = 8;
        for (const p of ps) { dv.setUint32(o, (p.d.length | (p.z ? 0x80000000 : 0)) >>> 0, true); o += 4; out.set(p.d, o); o += p.d.length; }
        return out;
    }
    R.packRART = () => ART ? packSeqLz(ART.art) : new Uint8Array(0);
    R.packRSPR = () => ART ? packSeq(ART.sprites.concat(ART.weapons || [ART.weapon], ART.reload || [])) : new Uint8Array(0);
    R.packRTEX = () => ART ? packSeq(ART.tex) : new Uint8Array(0);
    R.artCount = () => (ART ? ART.art.length : 0);
    R.artPreview = idx => (ART && ART.art[idx]) ? b64dec(ART.art[idx].data) : null;
    R.decodeTex = b64 => b64dec(b64);

    R.build = (P) => {
        const D = P && P.rhodesia; const chk = R.validate(P);
        if (!chk.ok) throw new Error('C Squadron campaign has problems: ' + chk.problems.join('; '));
        const w3 = packW3DW(D), rh = packRHOD(D), pr = R.packRPRP(D), secs = [['W3DW', w3], ['RHOD', rh], ['RPRP', pr]]; const artBytes = [0, 0, 0];
        if (ART) { const ra = R.packRART(), rs = packSeq(ART.sprites.concat(ART.weapons || [ART.weapon], ART.reload || [])), rt = packSeq(ART.tex); artBytes[0] = ra.length; artBytes[1] = rs.length; artBytes[2] = rt.length; secs.push(['RART', ra], ['RSPR', rs], ['RTEX', rt]); }
        else chk.warnings.push('the pre-rendered art pack is not loaded: this ROM uses flat colours only');
        const hdr = 20 + secs.length * 12;
        let off = (hdr + 15) & ~15, total = off; for (const x of secs) total += (x[1].length + 15) & ~15;
        if (total > 1024 * 1024) throw new Error('campaign data is ' + total + ' bytes; the DS data window holds 1 MB');
        const blk = new Uint8Array(total), v = new DataView(blk.buffer);
        blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(12, total, true); v.setUint32(16, secs.length, true);
        secs.forEach((x, i) => { blk.set([...x[0]].map(c => c.charCodeAt(0)), 20 + i * 12); v.setUint32(24 + i * 12, off, true); v.setUint32(28 + i * 12, x[1].length, true); blk.set(x[1], off); off += (x[1].length + 15) & ~15; });
        return { block: blk, warnings: chk.warnings, stats: Object.assign({}, chk.stats, { bytes: total, w3dwBytes: w3.length, rhodBytes: rh.length, art: artBytes[0], sprites: artBytes[1], textures: artBytes[2] }) };
    };
    if (node) module.exports = R; else root.NRRhodesia = R;
})(typeof window !== 'undefined' ? window : globalThis);
