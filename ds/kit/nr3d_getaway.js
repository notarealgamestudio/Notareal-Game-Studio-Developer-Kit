/* nr3d_getaway.js (v1.0) - GETAWAY VALLEY: one open-world game assembled from the engines the studio already has.
 *
 * The six things it borrows, and where each one comes from:
 *   cars + getaway driving  kit/nrphys.js        PH().car() handling straight from the city-driving table (grip, slide,
 *                                                gears, brake); a timed getaway delivery, heat and an armed police
 *                                                pursuit that shoots at your car and PITs you at speed.
 *   wrestling               kit/nrwrestling64.js W.MOVES dmg / startup / range for the three-move street set.
 *   skateboarding           kit/nrarcade.js      the trick values from the skate move book (flip / grab / grind points).
 *   the 3D job simulator    kit/nr3d_store.js     the shift loop: clock in, serve customers, get paid, one mistake costs.
 *   the ICW open world      ds/icw_source        a walkable town of blocks, roads and named places, on foot or by car.
 *   Moonlight Holler        kit/nrmoonlight.js    its crops, grow days and sell prices, planted on a plot at the edge of town.
 *   guns, health, shootouts kit/nr3d_war.js       the weapon / health / projectile loop: three guns, crew waves that shoot
 *                                                back, bounties, a warehouse shootout, drive-bys and armed police.
 *
 * Everything is data in P.getaway (the Getaway tab writes it), drawn with kit/nr3d.js at the DS's 256x192, and the
 * whole run is a plain state machine: g = A.create('getaway', cfg, {seed}); g.step(keys); g.draw(ctx); g.s = state.
 *
 * Controls: Up/Down walk or drive, Left/Right turn, C sprint / handbrake, Z context action (enter car, shift, plant,
 * fight, punch, ollie), X fire the gun (or wrestle slam / skate flip / shrine / race), R swap weapon on foot or radio in
 * the car, V board or get out, Space jump.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const A = isNode ? require('./nrarcade.js') : root.NRArcade, N3 = isNode ? require('./nr3d.js') : root.NR3D;
    const An = isNode ? require('./nranim.js') : root.NRAnim, PH = () => isNode ? require('./nrphys.js') : root.NRPhys;   /* looked up when used: the studio page bundles nrphys.js after this file, so a load-time lookup was undefined there */
    const Wr = (() => { try { return isNode ? require('./nrwrestling64.js') : root.NRWrestling64; } catch (e) { return null; } })();
    const Mo = (() => { try { return isNode ? require('./nrmoonlight.js') : root.NRMoonlight; } catch (e) { return null; } })();
    const G = {};
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    const rng = seed => { let s = (seed >>> 0) || 1; return () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296; };
    const angDiff = (a, b) => { let d = b - a; while (d > Math.PI) d -= 2 * Math.PI; while (d < -Math.PI) d += 2 * Math.PI; return d; };
    G.W = 256; G.H = 192;                    /* the DS screen, drawn 1:1 into the 320x240 window */
    G.TITLE = 'Getaway Valley';

    /* the three street moves, straight out of the wrestling table (fallback keeps the file standalone) */
    const MOVES = (() => {
        const src = (Wr && Wr.MOVES) || [];
        const pick = (id, fallback) => { const m = src.find(q => q.id === id); return m ? { name: m.name, dmg: m.dmg, startup: m.startup, range: m.range, spirit: m.spirit } : fallback; };
        return [
            pick(0, { name: 'Jab', dmg: 4, startup: 5, range: 1.4, spirit: 4 }),
            pick(7, { name: 'Body Slam', dmg: 13, startup: 16, range: 1.5, spirit: 10 }),
            pick(18, { name: 'Stunner', dmg: 30, startup: 16, range: 1.6, spirit: 0 })
        ];
    })();
    /* the trick book values mirror kit/nrarcade.js Sk.TRICKS (flip / grab / grind) */
    const TRICKS = {
        flip: [{ name: 'Kickflip', pts: 150 }, { name: 'Heelflip', pts: 150 }, { name: 'Pop Shove-it', pts: 120 }, { name: 'Varial Kickflip', pts: 220 }, { name: '360 Flip', pts: 300 }, { name: 'Impossible', pts: 260 }, { name: 'Nightmare Flip', pts: 480 }],
        grab: [{ name: 'Indy', pts: 100 }, { name: 'Melon', pts: 110 }, { name: 'Method', pts: 200 }, { name: 'Christ Air', pts: 260 }],
        grind: [{ name: '50-50', pts: 90 }, { name: 'Boardslide', pts: 140 }, { name: 'Crooked', pts: 190 }, { name: 'Noseblunt Slide', pts: 230 }]
    };
    G.MOVES = MOVES; G.TRICKS = TRICKS;

    /* ------------------------------------------------------------------ the data every part of the game reads */
    G.DEFAULT = () => ({
        title: G.TITLE, seed: 7, cash: 40, goalCash: 600, day: 1,
        car: 'stallion', cars: ['stallion', 'sentinel', 'cheetah'],
        heatMax: 100, police: true,
        /* the pursuit: the cruiser shoots during a chase and turns you with a PIT when it gets alongside at speed */
        pursuit: { gunDmg: 6, gunRate: 1.6, gunRange: 26, spread: .12, pitSpeed: 7, pitKick: .55, pitRate: 5, pitDmg: 12 },
        job: { name: 'The Blue Plate', pay: 18, customers: 5, window: .18, speed: 1.5 },
        /* a shift at more than one workplace: the same store-sim loop, its own numbers */
        jobs: [
            { place: 'diner', name: 'The Blue Plate', pay: 18, customers: 5, window: .18, speed: 1.5 },
            { place: 'store', name: 'Valley 24/7', pay: 26, customers: 4, window: .14, speed: 2.2 },
            { place: 'museum', name: 'Night Museum', pay: 34, customers: 3, window: .12, speed: 1.8 }
        ],
        /* guns and violent action: your health, the crew that comes for you, and the weapons you carry */
        combat: { hp: 100, waves: 3, perWave: 3, thugHp: 26, thugDmg: 7, thugRate: 1.5, pay: 220, bounty: 18, heat: 45 },
        weapons: [
            { name: 'Pistol', dmg: 9, rate: .3, mag: 12, spread: .05, range: 30 },
            { name: 'Shotgun', dmg: 20, rate: .85, mag: 6, spread: .16, range: 16 },
            { name: 'SMG', dmg: 6, rate: .12, mag: 30, spread: .09, range: 22 }
        ],
        farm: { plots: 4, crop: 'TURNIP' },
        wrestle: { name: 'Rook', hp: 46, pay: 55, cool: 1.1 },
        skate: { bank: 30, multiplier: 1 },
        getaway: { pay: 120, seconds: 45 },
        /* the wider Notareal crossover: levelling, a street race, fishing, a crate puzzle, a shrine, relics and faces */
        xp: 0, level: 1, dayLength: 120, relicPay: 300,
        race: { pay: 240, seconds: 75, rivals: 1 },
        fish: { pay: 16, tries: 3, window: .16 },
        puzzle: { pay: 90 },
        shrine: { cost: 60, speed: .1 },
        radio: { station: 0, stations: ['KVLY 101.5 Valley Radio', 'Moonlight AM 660', 'ICW Metro 88.1', 'Wrestling 64 Live', 'Cruise FM'] },
        relics: [
            { name: 'Richmond PD badge', line: 'Dented, still warm. The Richmond night shift never clocked off.' },
            { name: 'Cruise hubcap', line: 'Chrome off the cruiser that started the whole getaway business.' },
            { name: 'Wrestling 64 belt', line: 'The house strap. Rook keeps it behind the ring and wants it back.' },
            { name: 'Nightmare deck', line: 'A skate deck with a 480-point trick scratched into the grip tape.' },
            { name: 'Blue Plate apron', line: 'From the diner shift. Smells of coffee and three-strike warnings.' },
            { name: 'Moonlight seed packet', line: 'Holler turnip seeds. Somebody carried them out of the valley and into town.' },
            { name: 'ICW metro card', line: 'Unlimited rides on a line that does not appear on any map in this town.' },
            { name: 'Sigil shard', line: 'Hums a note when you hold it. The song engine is in there somewhere.' },
            { name: 'Bracelet of Notareal', line: 'A studio keepsake. The clasp is a tiny joystick.' },
            { name: 'Godsim idol', line: 'A palm-sized idol. Put a coin in its hand and it blesses the investor.' },
            { name: 'Block Avenue brick', line: 'Stamped NR-01. The first street this studio ever built, by hand.' },
            { name: 'Corridor Patrol keycard', line: 'Red level. Opens a door in a corridor that is not in this town.' }
        ],
        cast: [
            { name: 'Steve', line: 'Steve from Moonlight Holler. "Turnips grow on day four. Water them and they pay."' },
            { name: 'Rebecca', line: 'Rebecca, the diner manager. "Green window. Hit it or the customer walks."' },
            { name: 'Austin', line: 'Austin, at the gym. "Jab to build spirit, slam at 50, stunner at 100. Same as the ring."' },
            { name: 'Joe', line: 'Joe, who drives. "Sentinel grips. Cheetah runs. Stallion is the one you want in a chase."' },
            { name: 'Ol\' Gus', line: 'Ol\' Gus, by the pond. "Old Gus has been fishing here since the ICW bus still ran."' },
            { name: 'Mack', line: 'Mack from Block Avenue. "Every brick in this town is a level somebody drew first."' }
        ],
        colours: { road: '#4a4a52', walk: '#8a8478', build: '#5a4a6a', roof: '#3a3048', grass: '#4a7a3a', mark: '#f5c542', sky: [120, 170, 230] },
        crops: (Mo && Mo.DEFAULT.crops ? Mo.DEFAULT.crops.map(c => ({ name: c.name, days: c.days, yield: c.yield, sell: (Mo.DEFAULT.items.find(i => i.name === c.name) || {}).sell || 20 })) : [
            { name: 'TURNIP', days: 4, yield: 1, sell: 35 }, { name: 'PUMPKIN', days: 8, yield: 1, sell: 90 }, { name: 'CARROT', days: 5, yield: 2, sell: 50 }
        ])
    });
    G.normalise = raw => {
        const d = G.DEFAULT(), cfg = Object.assign({}, d, raw || {});
        cfg.title = String(cfg.title || d.title).slice(0, 30);
        cfg.seed = clamp(Math.round(+cfg.seed || 7), 1, 99999);
        for (const k of ['cash', 'goalCash', 'day', 'heatMax']) cfg[k] = clamp(Math.round(+cfg[k] == null ? d[k] : +cfg[k]), k === 'goalCash' ? 10 : 0, 99999);
        cfg.car = String(cfg.car || d.car); cfg.cars = (Array.isArray(cfg.cars) && cfg.cars.length ? cfg.cars : d.cars).slice(0, 8).map(String);
        cfg.police = cfg.police !== false;
        /* the chase numbers: one set for the cruiser's gun and its PIT, so a pursuit is tunable without code */
        const dp = d.pursuit;
        cfg.pursuit = Object.assign({}, dp, cfg.pursuit || {});
        for (const k of ['gunDmg', 'gunRange', 'pitSpeed', 'pitDmg']) cfg.pursuit[k] = clamp(Math.round(+cfg.pursuit[k] == null ? dp[k] : +cfg.pursuit[k]), k === 'gunDmg' ? 1 : 0, k === 'gunRange' ? 80 : 99);
        cfg.pursuit.gunRate = clamp(+cfg.pursuit.gunRate || dp.gunRate, .2, 5);
        cfg.pursuit.spread = clamp(+cfg.pursuit.spread == null ? dp.spread : +cfg.pursuit.spread, .01, .5);
        cfg.pursuit.pitSpeed = clamp(+cfg.pursuit.pitSpeed || 0, 0, 40);
        cfg.pursuit.pitKick = clamp(+cfg.pursuit.pitKick == null ? dp.pitKick : +cfg.pursuit.pitKick, 0, 1.5);
        cfg.pursuit.pitRate = clamp(+cfg.pursuit.pitRate || dp.pitRate, 1, 20);
        /* the shifts: jobs[] is the list, job stays the first one so old projects, tools and tabs keep working */
        const wasJob = cfg.job || null, dj = d.jobs[0];
        cfg.jobs = (Array.isArray(cfg.jobs) && cfg.jobs.length ? cfg.jobs : [wasJob || dj]).slice(0, 4).map((j, i) => {
            const f = d.jobs[i] || dj, q = j || {};
            return {
                place: String(q.place || f.place).slice(0, 10),
                name: String(q.name || f.name).slice(0, 24),
                pay: clamp(Math.round(+q.pay || f.pay), 1, 999),
                customers: clamp(Math.round(+q.customers || f.customers), 1, 12),
                window: clamp(+q.window || f.window, .05, .45),
                speed: clamp(+q.speed || f.speed, .4, 5)
            };
        });
        /* a project written before jobs[] existed only has job: fold it into the diner shift */
        if (wasJob && cfg.jobs[0] && cfg.jobs[0] !== wasJob) {
            const j0 = cfg.jobs[0];
            if (wasJob.name) j0.name = String(wasJob.name).slice(0, 24);
            if (wasJob.pay != null) j0.pay = clamp(Math.round(+wasJob.pay || j0.pay), 1, 999);
            if (wasJob.customers != null) j0.customers = clamp(Math.round(+wasJob.customers || j0.customers), 1, 12);
            if (wasJob.window != null) j0.window = clamp(+wasJob.window || j0.window, .05, .45);
        }
        cfg.job = cfg.jobs[0];
        /* combat: the same numbers the war engine uses, so a shootout is tunable without touching code */
        const dc = d.combat;
        cfg.combat = Object.assign({}, dc, cfg.combat || {});
        for (const k of ['hp', 'waves', 'perWave', 'thugHp', 'thugDmg', 'pay', 'bounty', 'heat']) cfg.combat[k] = clamp(Math.round(+cfg.combat[k] == null ? dc[k] : +cfg.combat[k]), k === 'hp' ? 10 : k === 'thugHp' ? 5 : 0, k === 'pay' ? 9999 : 999);
        cfg.combat.thugRate = clamp(+cfg.combat.thugRate || dc.thugRate, .2, 5);
        cfg.weapons = (Array.isArray(cfg.weapons) && cfg.weapons.length ? cfg.weapons : d.weapons).slice(0, 5).map((w, i) => {
            w = w || {};
            return {
                name: String(w.name || ('Gun ' + (i + 1))).slice(0, 12),
                dmg: clamp(Math.round(+w.dmg || 5), 1, 999),
                rate: clamp(+w.rate || .4, .05, 3),
                mag: clamp(Math.round(+w.mag || 8), 1, 99),
                spread: clamp(+w.spread == null ? .06 : +w.spread, .01, .5),
                range: clamp(Math.round(+w.range || 20), 5, 80)
            };
        });
        cfg.farm = Object.assign({}, d.farm, cfg.farm || {});
        cfg.farm.plots = clamp(Math.round(+cfg.farm.plots || d.farm.plots), 1, 8);
        cfg.wrestle = Object.assign({}, d.wrestle, cfg.wrestle || {});
        cfg.wrestle.hp = clamp(Math.round(+cfg.wrestle.hp || d.wrestle.hp), 5, 999);
        cfg.wrestle.pay = clamp(Math.round(+cfg.wrestle.pay || d.wrestle.pay), 1, 999);
        cfg.wrestle.cool = clamp(+cfg.wrestle.cool || d.wrestle.cool, .3, 4);
        cfg.skate = Object.assign({}, d.skate, cfg.skate || {});
        cfg.skate.bank = clamp(Math.round(+cfg.skate.bank || d.skate.bank), 1, 999);
        cfg.getaway = Object.assign({}, d.getaway, cfg.getaway || {});
        cfg.getaway.pay = clamp(Math.round(+cfg.getaway.pay || d.getaway.pay), 1, 9999);
        cfg.getaway.seconds = clamp(Math.round(+cfg.getaway.seconds || d.getaway.seconds), 10, 300);
        for (const k of ['xp', 'level', 'dayLength', 'relicPay']) cfg[k] = clamp(Math.round(+cfg[k] == null ? d[k] : +cfg[k]), k === 'level' ? 1 : 0, k === 'dayLength' ? 30 : 99999);
        for (const k of ['race', 'fish', 'puzzle', 'shrine', 'radio']) cfg[k] = Object.assign({}, d[k], cfg[k] || {});
        cfg.race.pay = clamp(Math.round(+cfg.race.pay || d.race.pay), 10, 9999);
        cfg.race.seconds = clamp(Math.round(+cfg.race.seconds || d.race.seconds), 20, 300);
        cfg.fish.pay = clamp(Math.round(+cfg.fish.pay || d.fish.pay), 1, 999);
        cfg.fish.tries = clamp(Math.round(+cfg.fish.tries || d.fish.tries), 1, 9);
        cfg.fish.window = clamp(+cfg.fish.window || d.fish.window, .05, .4);
        cfg.puzzle.pay = clamp(Math.round(+cfg.puzzle.pay || d.puzzle.pay), 1, 999);
        cfg.shrine.cost = clamp(Math.round(+cfg.shrine.cost || d.shrine.cost), 1, 999);
        cfg.shrine.speed = clamp(+cfg.shrine.speed || d.shrine.speed, 0, .5);
        cfg.radio.station = clamp(Math.round(+cfg.radio.station || 0), 0, 9);
        cfg.radio.stations = (Array.isArray(cfg.radio.stations) && cfg.radio.stations.length ? cfg.radio.stations : d.radio.stations).slice(0, 9).map(x => String(x).slice(0, 24));
        cfg.relics = (Array.isArray(cfg.relics) && cfg.relics.length ? cfg.relics : d.relics).slice(0, 16).map((q, i) => ({ name: String(q.name || 'Relic ' + (i + 1)).slice(0, 24), line: String(q.line || '').slice(0, 120) }));
        cfg.cast = (Array.isArray(cfg.cast) && cfg.cast.length ? cfg.cast : d.cast).slice(0, 8).map((q, i) => ({ name: String(q.name || 'Face ' + (i + 1)).slice(0, 14), line: String(q.line || '').slice(0, 140) }));
        cfg.colours = Object.assign({}, d.colours, cfg.colours || {});
        cfg.crops = (Array.isArray(cfg.crops) && cfg.crops.length ? cfg.crops : d.crops).slice(0, 6).map((c, i) => ({
            name: String(c.name || 'CROP ' + (i + 1)).toUpperCase().slice(0, 10),
            days: clamp(Math.round(+c.days || 3), 1, 40), yield: clamp(Math.round(+c.yield || 1), 1, 9), sell: clamp(Math.round(+c.sell || 10), 1, 999)
        }));
        return cfg;
    };

    /* ------------------------------------------------------------------ the town (ICW-style open world) */
    const buildWorld = cfg => {
        const r = rng(cfg.seed), S = [], C = cfg.colours, box = (x, z, sx, sz, h, col, kind) => { const b = N3.box(x, 0, z, sx, h, sz, kind); b.col = N3.hex(col); S.push(b); return b; };
        const ground = N3.box(0, -.4, 0, 150, .4, 150, 'ground'); ground.col = N3.hex(C.grass); ground.ghost = true; S.push(ground);
        const BLOCK = 22, ROAD = 9, N = 3;   /* 3x3 blocks, roads between them */
        const span = N * BLOCK;
        const places = {};
        const roadCol = C.road, walkCol = C.walk;
        for (let i = -N; i <= N; i++) {
            /* asphalt strips in both directions */
            box(i * BLOCK, 0, 0, ROAD, span * 2, .02, roadCol, 'road');
            box(0, 0, i * BLOCK, span * 2, .02, ROAD, roadCol, 'road');
        }
        for (let bx = -N; bx < N; bx++) for (let bz = -N; bz < N; bz++) {
            const cx = bx * BLOCK + BLOCK / 2, cz = bz * BLOCK + BLOCK / 2;
            if (Math.abs(bx) === 0 && Math.abs(bz) === 0) continue;    /* the middle block is the plaza */
            box(cx, 0, cz, BLOCK - ROAD, .05, BLOCK - ROAD, walkCol, 'walk');
            const nb = 1 + Math.floor(r() * 2);
            for (let k = 0; k < nb; k++) {
                const w = 6 + r() * 7, d = 6 + r() * 7, h = 3 + r() * 7;
                const ox = (r() - .5) * (BLOCK - ROAD - w), oz = (r() - .5) * (BLOCK - ROAD - d);
                const b = box(cx + ox, cz + oz, w, d, h, C.build, 'build');
                b.roof = N3.hex(C.roof);
            }
        }
        /* the six places, on the road edges so they are reachable by car */
        const put = (id, x, z, sx, sz, h, col, extra) => { const b = box(x, z, sx, h, sz, col, id); places[id] = { x, z, b, w: sx, d: sz, ...extra }; return b; };
        put('garage', -BLOCK / 2 - 3, BLOCK / 2 + 3, 9, 8, 3.2, '#6a5a3a');
        put('diner', BLOCK / 2 + 3, -BLOCK / 2 - 3, 9, 8, 3.6, '#b04a4a');
        put('farm', -span + 6, -span + 6, 16, 14, .6, '#5a4a2a');
        put('park', span - 8, span - 8, 18, 16, .3, '#6a6a78');
        put('gym', span - 8, -span + 8, 12, 10, 4.2, '#3a4a7a');
        put('plaza', 0, 0, 12, 12, .02, walkCol);
        /* the crossover corners: a museum (crate puzzle) and a duck pond (fishing), so the town has an eighth and ninth place */
        put('museum', -span + 8, 0, 11, 9, 4.4, '#5a4a3a');
        put('pond', -span + 10, span - 10, 14, 12, .02, '#2a4a6a');
        /* two more workplaces: a convenience store (a second shift) and a crew warehouse (the shootout) */
        put('store', span - 12, 34, 10, 9, 3.4, '#3a7a6a');
        put('warehouse', span - 12, -34, 12, 10, 3.6, '#4a3a3a');
        /* rails for the skater: three low boxes on the park's edge */
        for (let i = 0; i < 3; i++) box(span - 16 + i * 4, .2, span - 14, 3.2, .5, .5, '#c8d2e8', 'rail');
        /* the getaway drop-off is moved each job */
        const drop = box(0, .1, 0, 2, .2, 2, C.mark, 'drop'); drop.hide = true;
        const grid = N3.grid(S.filter(b => b.kind !== 'ground'), 6);
        /* start and the car sit on the road in front of the garage, never inside a building */
        /* facing along the east-west road, so the first drive is down a street and not into a wall */
        const start = { x: places.garage.x, z: places.garage.z + places.garage.d / 2 + 2.8, yaw: Math.PI / 2 };
        return { S, grid, places, start, drop, span, BLOCK };
    };

    /* ------------------------------------------------------------------ the engine */
    A.DEFAULTS.getaway = G.DEFAULT();
    G.create = (raw, o) => {
        const cfg = G.normalise(raw), r = rng((o && o.seed) || cfg.seed), Wd = buildWorld(cfg), grid = Wd.grid, places = Wd.places;
        const R = N3.create(G.W, G.H), W = A.W, H = A.H;
        const PACK = PH().character('gta');
        const hero = An.actor(Object.assign({}, An.STYLES.austin), 11);
        const rook = An.actor(Object.assign({}, An.STYLES[Object.keys(An.STYLES)[0]] || An.randomStyle(5)), 12);
        rook.x = places.gym.x + 4; rook.z = places.gym.z + 2; rook.yaw = -Math.PI / 2;
        const p = { x: Wd.start.x, z: Wd.start.z, yaw: Wd.start.yaw, vx: 0, vz: 0, speed: 0, stamina: 1, board: 0, air: 0, vy: 0, trick: null, trickT: 0, chain: 0 };
        const car = { spec: PH().car(cfg.car, { x: Wd.start.x + 2.5, z: Wd.start.z, yaw: Wd.start.yaw }), name: cfg.car, active: 0, slide: 0 };
        const cop = { spec: PH().car('police', { x: 60, z: 60, yaw: 0 }), active: 0, gunCd: 0, pitCd: 0, flash: 0, side: 1 };
        const s = {
            status: 'play', t: 0, time: 0, day: cfg.day, cash: cfg.cash, heat: 0, prompt: '', msg: '', msgT: 0, log: [],
            mode: 'foot', job: null, farm: null, fight: null, skate: { pts: 0, best: 0, trick: '', comboT: 0 }, mission: null,
            places: Object.keys(places), hint: '', stats: { jobs: 0, fights: 0, crops: 0, getaways: 0, tricks: 0, races: 0, fish: 0, puzzles: 0, kills: 0, shootouts: 0, downs: 0 }, _last: {}, p, car, cop, anim: hero, cfg,
            xp: cfg.xp, level: cfg.level, race: null, fish: null, puzzle: null, bless: 0, relics: [], relicsGot: 0, radio: cfg.radio.station, cast: [], talk: null,
            hp: cfg.combat.hp, maxHp: cfg.combat.hp, weapon: 0, mag: cfg.weapons.map(w => w.mag), cd: 0, reload: 0,
            bullets: [], thugs: [], bodies: [], shootout: null, shake: 0, blood: 0
        };
        hero.x = p.x; hero.z = p.z; hero.yaw = p.yaw;
        const say = (m, t) => { s.msg = m; s.msgT = t || 150; s.log.push(m); if (s.log.length > 40) s.log.shift(); };
        const near = (id, rad) => { const q = places[id]; return q && Math.hypot(q.x - p.x, q.z - p.z) < (rad || Math.max(q.w, q.d) / 2 + 2.2); };
        const edge = (k, n) => { const v = !!k[n], was = !!s._last[n]; s._last[n] = v; return v && !was; };
        const money = n => { s.cash = Math.round((s.cash + n) * 100) / 100; if (s.cash >= cfg.goalCash && s.status === 'play') { s.status = 'win'; say('You made $' + cfg.goalCash + '. The valley is yours.', 999); } };
        const addXp = n => { s.xp += n; const lv = 1 + Math.floor(s.xp / 150); if (lv > s.level) { s.level = lv; say('Level ' + lv + '! You run faster and sprint longer.', 220); } };

        /* ---------------------------------------------------------------- the Notareal relics: one keepsake from each engine, hidden on the road grid */
        const relicSpots = () => {
            const R = rng(cfg.seed * 31 + 7), xs = [-44, -22, 0, 22, 44], spots = [];
            for (const x of xs) for (const z of xs) if (!(x === 0 && z === 0)) spots.push({ x: x + (R() - .5) * 3, z: z + (R() - .5) * 3 });
            for (let i = spots.length - 1; i > 0; i--) { const j = Math.floor(R() * (i + 1)); const t = spots[i]; spots[i] = spots[j]; spots[j] = t; }
            return spots.slice(0, cfg.relics.length).map((q, i) => ({ id: i, x: q.x, z: q.z, got: false, name: cfg.relics[i].name, line: cfg.relics[i].line }));
        };
        s.relics = relicSpots();
        const relicStep = () => {
            for (const q of s.relics) if (!q.got && Math.hypot(q.x - p.x, q.z - p.z) < 2.2) {
                q.got = true; s.relicsGot++; addXp(20); say(q.name + ': ' + q.line, 320);
                if (s.relicsGot >= s.relics.length) { money(cfg.relicPay); say('All ' + s.relics.length + ' Notareal relics found. +$' + cfg.relicPay, 320); }
            }
        };
        /* ---------------------------------------------------------------- the faces of the universe, standing around town */
        const castPos = [
            { x: 11, z: 11 }, { x: -11, z: 11 }, { x: 11, z: -11 }, { x: -11, z: -11 },
            { x: places.park.x - 3, z: places.park.z + 8 }, { x: places.pond.x + 6, z: places.pond.z - 8 }
        ];
        s.cast = cfg.cast.slice(0, castPos.length).map((q, i) => ({ name: q.name, line: q.line, x: castPos[i].x, z: castPos[i].z, yaw: i * 1.1, bob: i }));
        const nearCast = () => { let best = null, bd = 2.6; for (const c of s.cast) { const d = Math.hypot(c.x - p.x, c.z - p.z); if (d < bd) { bd = d; best = c; } } return best; };
        /* ---------------------------------------------------------------- street race (kart/rival engine) */
        const raceSpots = () => [{ x: -22, z: 0 }, { x: 0, z: -44 }, { x: 44, z: 22 }, { x: 0, z: 44 }];
        const startRace = () => {
            const c = car.spec; s.race = { i: 0, left: cfg.race.seconds, pts: raceSpots(), riv: PH().car('sentinel', { x: c.x + 4, z: c.z + 3, yaw: c.yaw }), rivI: 0, lost: false };
            say('Street race: ' + s.race.pts.length + ' checkpoints, $' + cfg.race.pay + ' to the winner. Go!', 220);
        };
        const raceStep = dt => {
            const Rc = s.race; Rc.left -= dt;
            const next = Rc.pts[Rc.i], d = Math.hypot(next.x - car.spec.x, next.z - car.spec.z);
            if (d < 5.5) { Rc.i++; if (Rc.i >= Rc.pts.length) { money(cfg.race.pay); s.stats.races++; addXp(60); s.race = null; say('Race won. +$' + cfg.race.pay, 240); return; } say('Checkpoint ' + Rc.i + '/' + Rc.pts.length, 120); }
            /* the rival drives the same handling table to the same checkpoints */
            const q = Rc.pts[Math.min(Rc.i, Rc.pts.length - 1)], rv = Rc.riv;
            const dx = q.x - rv.x, dz = q.z - rv.z, ang = Math.atan2(dx, dz);
            rv.step(dt, { throttle: Math.hypot(dx, dz) > 6 ? 1 : .3, steer: clamp(angDiff(rv.yaw, ang) * 1.8, -1, 1) });
            if (Math.hypot(q.x - rv.x, q.z - rv.z) < 6) Rc.rivI++;
            if (Rc.left <= 0) { s.race = null; say('The race timed out. The rival took it.', 240); }
        };
        /* ---------------------------------------------------------------- fishing at the pond (Berea-style rod) */
        const startFish = () => { s.fish = { tries: cfg.fish.tries, caught: 0, bar: 0, dir: 1, wait: .8 + r() * 1.4, phase: 'wait' }; s.mode = 'fish'; say('Cast: wait for the float to dip, then Z.', 200); };
        const fishStep = (dt, k) => {
            const F = s.fish; if (!F) return;
            if (F.phase === 'wait') { F.wait -= dt; edge(k, 'z'); if (F.wait <= 0) { F.phase = 'sweep'; F.bar = 0; F.dir = 1; } return; }   /* track the key so a held cast does not eat the first bite */
            F.bar += F.dir * dt * 1.4; if (F.bar > 1) { F.bar = 1; F.dir = -1; } if (F.bar < 0) { F.bar = 0; F.dir = 1; }
            if (edge(k, 'z')) {
                if (Math.abs(F.bar - .5) < cfg.fish.window) { F.caught++; money(cfg.fish.pay); s.stats.fish++; addXp(8); say('Caught one! +$' + cfg.fish.pay, 140); }
                else { say('It got away.', 120); }
                F.tries--; if (F.tries <= 0) { s.mode = 'foot'; s.fish = null; say('That is enough fishing for today (' + F.caught + ' caught).', 200); return; }
                F.phase = 'wait'; F.wait = .8 + r() * 1.4;
            }
        };
        /* ---------------------------------------------------------------- the museum crate puzzle (the box-pushing engine) */
        const PUZ = { n: 7, wall: 0 };
        const puzzleReset = () => {
            s.puzzle = {
                px: 1, pz: 1, moves: 0,
                crates: [{ x: 2, z: 2 }, { x: 3, z: 4 }, { x: 4, z: 1 }],
                plates: [{ x: 5, z: 5 }, { x: 1, z: 5 }, { x: 5, z: 1 }]
            };
            s.mode = 'puzzle';
        };
        const startPuzzle = () => { puzzleReset(); say('Push every crate onto a plate. Arrows move, Z resets.', 240); };
        const puzStep = (dt, k) => {
            const Q = s.puzzle; if (!Q) return;
            if (edge(k, 'z')) { puzzleReset(); return; }
            const mv = edge(k, 'ArrowUp') ? [0, -1] : edge(k, 'ArrowDown') ? [0, 1] : edge(k, 'ArrowLeft') ? [-1, 0] : edge(k, 'ArrowRight') ? [1, 0] : null;
            if (!mv) return;
            const nx = Q.px + mv[0], nz = Q.pz + mv[1];
            if (nx < 1 || nz < 1 || nx >= PUZ.n - 1 || nz >= PUZ.n - 1) return;
            const crate = Q.crates.find(c => c.x === nx && c.z === nz);
            if (crate) {
                const tx = nx + mv[0], tz = nz + mv[1];
                if (tx < 1 || tz < 1 || tx >= PUZ.n - 1 || tz >= PUZ.n - 1) return;
                if (Q.crates.some(c => c !== crate && c.x === tx && c.z === tz)) return;
                crate.x = tx; crate.z = tz;
            }
            Q.px = nx; Q.pz = nz; Q.moves++;
            if (Q.plates.every(pl => Q.crates.some(c => c.x === pl.x && c.z === pl.z))) {
                money(cfg.puzzle.pay); s.stats.puzzles++; addXp(30); s.puzzle = null; s.mode = 'foot';
                say('The museum pays $' + cfg.puzzle.pay + ' for the display.', 240);
            }
        };
        /* ---------------------------------------------------------------- the shrine (godsim blessing) */
        const shrineAct = () => {
            if (s.cash < cfg.shrine.cost) { say('The shrine wants $' + cfg.shrine.cost + '. Come back with more.', 160); return; }
            money(-cfg.shrine.cost); s.bless++; say('Blessed. The valley lets you run a little faster (' + Math.round(cfg.shrine.speed * 100 * s.bless) + '% so far).', 240);
        };

        /* ---------------------------------------------------------------- farming (Moonlight Holler crops) */
        const farmPlots = () => {
            s.farm = s.farm || { plots: Array.from({ length: cfg.farm.plots }, () => ({ crop: null, grown: 0, watered: false })), sel: 0, t: 0 };
            return s.farm;
        };
        const plotPos = i => ({ x: places.farm.x - 5 + (i % 2) * 5, z: places.farm.z - 3 + Math.floor(i / 2) * 5 });
        const farmAct = () => {
            const F = farmPlots(), q = F.plots[F.sel], crop = cfg.crops.find(c => c.name === cfg.farm.crop) || cfg.crops[0];
            if (!q.crop) { q.crop = crop.name; q.grown = 0; q.watered = false; say('Planted ' + crop.name + '. Water it: Z again.'); }
            else if (!q.watered) { q.watered = true; say(q.crop + ' watered. It grows as the days pass.'); }
            else {
                const def = cfg.crops.find(c => c.name === q.crop) || crop;
                if (q.grown < def.days) { say(q.crop + ' is still growing (' + q.grown + '/' + def.days + ' days).'); return; }
                const gain = def.sell * def.yield; money(gain); s.stats.crops++; addXp(10);
                say('Harvested ' + q.crop + ' +$' + gain); q.crop = null; q.grown = 0; q.watered = false;
            }
        };
        /* ---------------------------------------------------------------- the job shift (store sim loop) */
        const jobAt = id => cfg.jobs.find(j => j.place === id) || cfg.jobs[0];
        const startShift = id => {
            const J = jobAt(id);
            s.job = { name: J.name, pay: J.pay, window: J.window, speed: J.speed, left: J.customers, hits: 0, misses: 0, bar: .5, dir: 1, wait: 0 };
            s.mode = 'job'; say('Clocked in at ' + J.name + ': Z when the bar is in the green.', 200);
        };
        const jobStep = (dt, k) => {
            const J = s.job; if (!J) return;
            if (J.wait > 0) { J.wait -= dt; if (J.wait <= 0 && J.left <= 0) { const pay = J.hits * J.pay; money(pay); s.stats.jobs++; addXp(25); s.mode = 'foot'; s.job = null; say('Shift at ' + J.name + ' over: ' + J.hits + ' served, +$' + pay); } return; }
            J.bar += J.dir * dt * (J.speed + J.hits * .08); if (J.bar > 1) { J.bar = 1; J.dir = -1; } if (J.bar < 0) { J.bar = 0; J.dir = 1; }
            if (edge(k, 'z')) {
                if (Math.abs(J.bar - .5) < J.window) { J.hits++; J.left--; J.wait = .45; say('Served! (' + J.hits + ')'); }
                else { J.misses++; s.cash = Math.max(0, s.cash - 4); J.wait = .5; say('Wrong moment: the customer walked. -$4'); }
                if (J.misses >= 3) { s.job = null; s.mode = 'foot'; say('You were let go for the day.'); }
            }
        };
        /* ---------------------------------------------------------------- wrestling (street set) */
        const startFight = () => {
            s.fight = { hp: cfg.wrestle.hp, maxHp: cfg.wrestle.hp, spirit: 0, foe: 0, foeHp: cfg.wrestle.hp, cd: 0, foeCd: 1.2, log: [], over: false };
            s.mode = 'fight'; say('Square up: Z jab, X slam, C stunner at full spirit.', 200);
        };
        const fightStep = (dt, k) => {
            const F = s.fight; if (!F) return;
            F.cd = Math.max(0, F.cd - dt); F.foeCd = Math.max(0, F.foeCd - dt);
            const hit = (i, cost) => {
                if (F.cd > 0) return; if (i === 2 && F.spirit < 100) { F.log.push('Stunner needs a full spirit meter.'); return; }
                const m = MOVES[i]; F.cd = m.startup / 60;
                F.foeHp = Math.max(0, F.foeHp - m.dmg); F.spirit = i === 2 ? 0 : Math.min(100, F.spirit + m.spirit);
                F.log.push('You land the ' + m.name + ' (' + m.dmg + ').');
                hero.play(i === 2 ? 'kick' : 'punch', { replace: true }); hero.x = p.x; hero.z = p.z; hero.yaw = p.yaw;
            };
            if (edge(k, 'z')) hit(0); if (edge(k, 'x')) hit(1); if (edge(k, 'c')) hit(2);
            if (F.foeCd <= 0 && F.foeHp > 0) {
                F.foeCd = cfg.wrestle.cool + r() * .6;
                const dmg = 3 + Math.floor(r() * 6); F.hp = Math.max(0, F.hp - dmg); F.log.push(cfg.wrestle.name + ' hits you (' + dmg + ').');
                s.mode = 'fight';
            }
            if (F.foeHp <= 0) { money(cfg.wrestle.pay); s.stats.fights++; addXp(40); s.mode = 'foot'; s.fight = null; say('You win the bout. +$' + cfg.wrestle.pay); }
            else if (F.hp <= 0) { s.cash = Math.max(0, s.cash - 20); s.mode = 'foot'; s.fight = null; say('You are knocked out. -$20'); }
        };
        /* ---------------------------------------------------------------- guns, health and violent action (the war engine's loop) */
        const WPN = () => cfg.weapons[s.weapon] || cfg.weapons[0];
        const thugAt = rad => { let best = null, bd = rad == null ? 1e9 : rad; for (const t of s.thugs) { const d = Math.hypot(t.x - p.x, t.z - p.z); if (d < bd) { bd = d; best = t; } } return best; };
        const spawnThug = (ang, dist) => {
            const a = ang == null ? r() * Math.PI * 2 : ang, dd = dist == null ? 13 + r() * 8 : dist;
            const t = { x: clamp(p.x + Math.sin(a) * dd, -Wd.span, Wd.span), z: clamp(p.z + Math.cos(a) * dd, -Wd.span, Wd.span), hp: cfg.combat.thugHp, maxHp: cfg.combat.thugHp, cd: .8 + r(), yaw: a, hit: 0 };
            s.thugs.push(t); return t;
        };
        const killThug = t => {
            const i = s.thugs.indexOf(t); if (i >= 0) s.thugs.splice(i, 1);
            s.bodies.push({ x: t.x, z: t.z, t: 5, yaw: r() * 6 });
            s.stats.kills++; addXp(12); money(cfg.combat.bounty); s.blood = Math.min(.6, s.blood + .08);
            say('Crew member down (+$' + cfg.combat.bounty + ')', 110);
        };
        const hitPlayer = dmg => {
            if (car.active) {
                /* rounds punch through the car: half the damage, and the chase gets hotter */
                s.hp = Math.max(0, s.hp - Math.max(1, Math.round(dmg * .5)));
                s.heat = Math.min(cfg.heatMax, s.heat + dmg * .6);
                s.blood = Math.min(1, s.blood + .12); s.shake = Math.min(.5, s.shake + .1);
                if (s.hp <= 0) down();
                return;
            }
            s.hp = Math.max(0, s.hp - dmg); s.blood = Math.min(1, s.blood + .34); s.shake = Math.min(.5, s.shake + .18);
            if (s.hp <= 0) down();
        };
        const down = () => {
            const bill = Math.round(s.cash * .15);
            s.cash = Math.max(0, s.cash - bill); s.heat = 0; s.hp = s.maxHp; s.stats.downs++;
            s.thugs.length = 0; s.bullets.length = 0; s.shootout = null; cop.active = 0; s.mission = null; Wd.drop.hide = true;
            car.active = 0; s.mode = 'foot'; p.board = 0; p.grind = null;
            p.x = Wd.start.x; p.z = Wd.start.z; p.yaw = Wd.start.yaw; p.speed = 0; p.y = 0; p.vx = p.vz = p.vy = 0;
            say('You went down. The clinic patched you up for $' + bill + ' and dumped you outside the garage.', 320);
        };
        const startShootout = () => {
            s.shootout = { wave: 1, t: 0 };
            s.thugs.length = 0; s.hp = s.maxHp;
            for (let i = 0; i < cfg.combat.perWave; i++) spawnThug(-Math.PI / 2 + (i - (cfg.combat.perWave - 1) / 2) * .5, 12 + i * 2);
            say('Crew shootout, wave 1/' + cfg.combat.waves + '. X shoots, R swaps weapon, Z punches. $' + cfg.combat.pay + ' for the whole crew.', 260);
        };
        const shoot = () => {
            if (s.cd > 0 || s.reload > 0) return false;
            const w = WPN();
            if ((s.mag[s.weapon] || 0) <= 0) { s.reload = .9; return false; }
            s.mag[s.weapon]--; s.cd = w.rate;
            const aim = thugAt(w.range);                 /* auto-aim: a DS-sized screen needs a fighting chance */
            const base = aim ? Math.atan2(aim.x - p.x, aim.z - p.z) : p.yaw;
            const a = base + (r() - .5) * w.spread * 2;
            s.bullets.push({ x: p.x + Math.sin(base) * .6, z: p.z + Math.cos(base) * .6, vx: Math.sin(a) * 70, vz: Math.cos(a) * 70, dmg: w.dmg, life: w.range / 70, foe: 0 });
            s.shake = Math.min(.35, s.shake + (w.dmg > 15 ? .15 : .06));
            hero.play('punch', { replace: true }); hero.x = p.x; hero.z = p.z; hero.yaw = p.yaw;
            if ((s.mag[s.weapon] || 0) <= 0) s.reload = .9;
            return true;
        };
        const brawl = () => {
            const t = thugAt(2.6); if (!t || s.cd > 0) return false;
            const m = MOVES[0]; s.cd = .35; t.hp -= m.dmg * 2; t.hit = .2; s.shake = Math.min(.3, s.shake + .08);
            hero.play('punch', { replace: true }); hero.x = p.x; hero.z = p.z; hero.yaw = p.yaw;
            if (t.hp <= 0) killThug(t);
            return true;
        };
        const bulletStep = dt => {
            for (let i = s.bullets.length - 1; i >= 0; i--) {
                const b = s.bullets[i]; b.life -= dt;
                const body = { x: b.x, y: 0, z: b.z, r: .15, h: 1.6, vx: b.vx * dt, vy: 0, vz: b.vz * dt };
                N3.collide(grid.near(b.x, b.z, 2), body, .1); b.x = body.x; b.z = body.z;
                let hit = !!body.wall || b.life <= 0;
                if (!hit && b.foe) { if (Math.hypot(b.x - p.x, b.z - p.z) < 1.1) { hitPlayer(b.dmg); hit = true; } }
                if (!hit && !b.foe) for (const t of s.thugs) if (Math.hypot(b.x - t.x, b.z - t.z) < .95) {
                    t.hp -= b.dmg; t.hit = .18; s.blood = Math.min(.6, s.blood + .03); hit = true;
                    if (t.hp <= 0) killThug(t);
                    break;
                }
                if (hit) s.bullets.splice(i, 1);
            }
        };
        const thugStep = dt => {
            for (let i = s.thugs.length - 1; i >= 0; i--) if (s.thugs[i].hp <= 0) killThug(s.thugs[i]);
            for (const t of s.thugs) {
                t.hit = Math.max(0, t.hit - dt); t.cd -= dt;
                const dx = p.x - t.x, dz = p.z - t.z, d = Math.hypot(dx, dz) || 1, want = Math.atan2(dx, dz);
                t.yaw = want;
                if (d > 9) {
                    const nx = t.x + Math.sin(want) * 3.2 * dt, nz = t.z + Math.cos(want) * 3.2 * dt;
                    const body = { x: t.x, y: 0, z: t.z, r: .34, h: 1.7, vx: nx - t.x, vy: 0, vz: nz - t.z };
                    N3.collide(grid.near(nx, nz, 2.4), body, .25);
                    t.x = clamp(body.x, -Wd.span, Wd.span); t.z = clamp(body.z, -Wd.span, Wd.span);
                } else if (d < 4.5) { t.x -= Math.sin(want) * 2.2 * dt; t.z -= Math.cos(want) * 2.2 * dt; }
                if (d < 26 && t.cd <= 0) {
                    t.cd = cfg.combat.thugRate + r() * .7;
                    const a = want + (r() - .5) * .14;
                    s.bullets.push({ x: t.x, z: t.z, vx: Math.sin(a) * 60, vz: Math.cos(a) * 60, dmg: cfg.combat.thugDmg, life: .5, foe: 1 });
                }
            }
            /* the waves keep coming until the crew is gone; then the purse pays and the police hear the noise */
            const So = s.shootout;
            if (So && !s.thugs.length) {
                So.t += dt;
                if (So.t > 1.6) {
                    So.t = 0; So.wave++;
                    if (So.wave > cfg.combat.waves) {
                        money(cfg.combat.pay); s.stats.shootouts++; addXp(70); s.heat = Math.min(cfg.heatMax, s.heat + cfg.combat.heat);
                        if (cfg.police) { cop.active = 1; cop.spec.x = p.x + 22; cop.spec.z = p.z + 22; cop.spec.yaw = 0; }
                        s.shootout = null; say('The crew is wiped out. +$' + cfg.combat.pay + '. The police heard the noise.', 300);
                    } else {
                        for (let i = 0; i < cfg.combat.perWave; i++) spawnThug(null, 12 + i * 3);
                        say('Wave ' + So.wave + ' of ' + cfg.combat.waves + '.', 160);
                    }
                }
            }
            for (let i = s.bodies.length - 1; i >= 0; i--) { s.bodies[i].t -= dt; if (s.bodies[i].t <= 0) s.bodies.splice(i, 1); }
        };
        /* ---------------------------------------------------------------- the getaway job */
        const newMission = () => {
            const ang = r() * Math.PI * 2, dist = 30 + r() * 30;
            const x = clamp(Math.cos(ang) * dist, -Wd.span, Wd.span), z = clamp(Math.sin(ang) * dist, -Wd.span, Wd.span);
            s.mission = { x, z, left: cfg.getaway.seconds, active: true };
            Wd.drop.hide = false; Wd.drop.x0 = x - 1.4; Wd.drop.x1 = x + 1.4; Wd.drop.z0 = z - 1.4; Wd.drop.z1 = z + 1.4;
            say('Getaway job: reach the marker in ' + cfg.getaway.seconds + 's. It pays $' + cfg.getaway.pay + '.', 220);
        };
        const finishMission = () => {
            money(cfg.getaway.pay); s.stats.getaways++; addXp(35); s.heat = Math.min(cfg.heatMax, s.heat + 35);
            s.mission = null; Wd.drop.hide = true;
            if (cfg.police) { cop.active = 1; cop.spec.x = p.x + 26; cop.spec.z = p.z + 26; cop.spec.yaw = 0; say('Paid. Now lose the police!', 220); }
            else say('Paid +$' + cfg.getaway.pay);
        };
        /* ---------------------------------------------------------------- one step */
        const stepFoot = (dt, k) => {
            const up = !!k.ArrowUp, dn = !!k.ArrowDown, tr = (k.ArrowRight ? 1 : 0) - (k.ArrowLeft ? 1 : 0);
            const sprint = !!k.c && p.stamina > .02;
            const lvl = 1 + .03 * (s.level - 1) + cfg.shrine.speed * s.bless;   /* levels and shrine blessings are real speed */
            const spd = (p.board ? 7.6 : (sprint ? PACK.sprint : PACK.run)) * (p.board ? 1 : (.75 + .25 * p.stamina)) * lvl;
            p.yaw += tr * PACK.turn * dt * (p.board ? .8 : 1);
            const target = up ? spd : dn ? -spd * .5 : 0;
            p.speed += (target - p.speed) * Math.min(1, 10 * dt);
            p.stamina = clamp(p.stamina + (sprint ? -PACK.staminaDrain : PACK.staminaRegen) * dt, 0, 1);
            const nx = p.x + Math.sin(p.yaw) * p.speed * dt, nz = p.z + Math.cos(p.yaw) * p.speed * dt;
            const body = { x: p.x, y: 0, z: p.z, r: .34, h: 1.7, vx: nx - p.x, vy: 0, vz: nz - p.z };
            N3.collide(grid.near(nx, nz, 3), body, .3); p.x = clamp(body.x, -Wd.span - 8, Wd.span + 8); p.z = clamp(body.z, -Wd.span - 8, Wd.span + 8);
            /* skateboard: ollie, flip, grind on the rails */
            if (p.board) {
                if (edge(k, 'z') && p.air <= 0) { p.vy = 5.2; p.air = .78; p.trick = null; hero.play('jump', { replace: true }); }
                if (p.air > 0 || (p.y || 0) > 0) {
                    p.air = Math.max(0, p.air - dt); p.vy -= 9.4 * dt; p.y = (p.y || 0) + p.vy * dt;
                    if (p.y <= 0) { p.air = 0; p.y = 0; p.vy = 0; hero.play('land', { replace: true }); if (p.trick) { s.skate.pts += p.trick.pts; s.skate.trick = p.trick.name; s.stats.tricks++; addXp(5); p.trick = null; } }
                    else if (edge(k, 'x') && !p.trick) { const t = TRICKS.flip[Math.floor(r() * TRICKS.flip.length)]; p.trick = t; p.chain = 1; }
                } else {
                    for (const b of grid.near(p.x, p.z, 1.4)) if (b.kind === 'rail' && Math.abs(p.x - (b.x0 + b.x1) / 2) < 2 && Math.abs(p.z - (b.z0 + b.z1) / 2) < 1) {
                        if (p.grind == null) { p.grind = 0; s.skate.pts += TRICKS.grind[Math.floor(r() * TRICKS.grind.length)].pts; s.skate.trick = 'GRIND'; }
                    }
                }
            }
            /* a plain jump on foot (the platformer engine), so kerbs, rails and the pond bank are all reachable */
            if (!p.board) {
                if ((edge(k, ' ') || edge(k, 'Space') || edge(k, 'Spacebar')) && (p.y || 0) <= 0) { p.vy = 4.8; hero.play('jump', { replace: true }); }
                if ((p.y || 0) > 0 || (p.vy || 0) > 0) {
                    p.vy -= 12 * dt; p.y = (p.y || 0) + p.vy * dt;
                    if (p.y <= 0) { p.y = 0; p.vy = 0; hero.play('land', { replace: true }); }
                }
            }
            hero.x = p.x; hero.z = p.z; hero.y = p.y || 0; hero.yaw = p.yaw;
            hero.update(dt, { speed: Math.abs(p.speed), grounded: (p.y || 0) <= 0, yaw: p.yaw });
            s.mode = p.board ? 'skate' : 'foot';
        };
        const stepCar = (dt, k) => {
            const c = car.spec, up = !!k.ArrowUp, dn = !!k.ArrowDown;
            c.step(dt, { throttle: up ? 1 : 0, brake: dn ? 1 : 0, steer: (k.ArrowRight ? 1 : 0) - (k.ArrowLeft ? 1 : 0), handbrake: !!k.c });
            const fx = Math.sin(c.yaw), fz = Math.cos(c.yaw);
            let hit = false;
            for (const sgn of [1, -1]) { const bx = c.x + fx * 1.4 * sgn, bz = c.z + fz * 1.4 * sgn, body = { x: bx, y: 0, z: bz, r: 1, h: 1.4, vx: 0, vy: 0, vz: 0 }; N3.collide(grid.near(bx, bz, 4), body, .3); if (Math.abs(body.x - bx) > .01 || Math.abs(body.z - bz) > .01) hit = true; }
            if (hit) { c.vx *= -.2; c.vz *= -.2; c.speed *= -.2; if (Math.abs(c.speed) > 6) { s.heat = Math.min(cfg.heatMax, s.heat + 6); say('Crash!', 60); } }
            c.x = clamp(c.x, -Wd.span - 10, Wd.span + 10); c.z = clamp(c.z, -Wd.span - 10, Wd.span + 10);
            p.x = c.x; p.z = c.z; p.yaw = c.yaw; p.speed = c.speed;
            if (edge(k, 'z') && Math.abs(c.speed) < 2.2) { car.active = 0; s.mode = 'foot'; p.yaw = c.yaw; p.x = c.x + Math.cos(c.yaw) * 2.4; p.z = c.z - Math.sin(c.yaw) * 2.4; say('Out of the car.'); }
            if (edge(k, 'r')) { s.radio = (s.radio + 1) % cfg.radio.stations.length; say('Radio: ' + cfg.radio.stations[s.radio] + ' (no speaker on this screen, the station name is the detail)', 200); }
        };
        const stepPolice = (dt) => {
            if (!cop.active) return;
            const c = cop.spec, Q = cfg.pursuit;
            const dx = p.x - c.x, dz = p.z - c.z, d = Math.hypot(dx, dz);
            /* in a car chase the cruiser aims at your rear quarter panel, so the contact is a PIT and not a head-on shove */
            const side = cop.side || 1;
            let ax = p.x, az = p.z;
            if (car.active) { ax = p.x - Math.sin(p.yaw) * 1.6 + Math.cos(p.yaw) * 1.4 * side; az = p.z - Math.cos(p.yaw) * 1.6 - Math.sin(p.yaw) * 1.4 * side; }
            const ad = Math.hypot(ax - c.x, az - c.z) || 1;
            c.step(dt, { throttle: ad > 3 ? 1 : 0, brake: ad < 2 ? 1 : 0, steer: clamp(angDiff(c.yaw, Math.atan2(ax - c.x, az - c.z)) * 1.6, -1, 1) });
            cop.gunCd = Math.max(0, cop.gunCd - dt); cop.pitCd = Math.max(0, cop.pitCd - dt); cop.flash = Math.max(0, cop.flash - dt);
            /* the pursuit is armed: the cruiser shoots back whether you are on foot or behind the wheel */
            if (d < Q.gunRange && d > 2.5 && cop.gunCd <= 0) {
                cop.gunCd = Q.gunRate; cop.flash = .12;
                const a = Math.atan2(dx, dz) + (r() - .5) * Q.spread * 2;
                s.bullets.push({ x: c.x + Math.sin(a) * 2.8, z: c.z + Math.cos(a) * 2.8, vx: Math.sin(a) * 70, vz: Math.cos(a) * 70, dmg: Q.gunDmg, life: Q.gunRange / 70, foe: 1 });
                s.shake = Math.min(.3, s.shake + .05);
            }
            /* the PIT: alongside at speed, it turns your car and half-spins you out */
            if (car.active && d < 6.4 && cop.pitCd <= 0 && Math.abs(c.speed) >= Q.pitSpeed && Q.pitKick > 0) {
                cop.pitCd = Q.pitRate; cop.side = -side;
                const cf = car.spec, ofx = Math.sin(cf.yaw), ofz = Math.cos(cf.yaw);
                const vf = cf.vx * ofx + cf.vz * ofz;
                cf.yaw += Q.pitKick * side;
                const nfx = Math.sin(cf.yaw), nfz = Math.cos(cf.yaw), sp = Math.max(0, vf) * .45;
                cf.vx = nfx * sp + nfz * 6 * side; cf.vz = nfz * sp - nfx * 6 * side; cf.speed = sp; cf.slip = 6;
                s.hp = Math.max(0, s.hp - Q.pitDmg); s.blood = Math.min(1, s.blood + .2); s.shake = .55;
                s.heat = Math.min(cfg.heatMax, s.heat + 6);
                say('PIT! The cruiser turns you into the kerb. (' + s.hp + '/' + s.maxHp + ' hp)', 150);
                if (s.hp <= 0) down();
            }
            if (d < 3.2) {
                if (car.active) { s.heat = Math.min(cfg.heatMax, s.heat + 8 * dt * 4); s.cash = Math.max(0, s.cash - 12 * dt); s.shake = Math.max(s.shake, .12); }
                else { s.cash = Math.max(0, Math.round(s.cash * .8)); s.heat = 0; cop.active = 0; s.mission = null; Wd.drop.hide = true; say('Busted. The police took 20% of your cash.', 240); }
            }
            if (d > 62) { cop.active = 0; s.heat = Math.max(0, s.heat - 40); say('You lost the police.'); }
        };
        s.step = keys => {
            const k = keys || {};
            if (s.status !== 'play') return;
            const dt = 1 / 60; s.t += dt; s.time += dt; s.msgT = Math.max(0, s.msgT - 1); s.prompt = '';
            if (s.time > (cfg.dayLength || 120)) { s.time = 0; s.day++; farmPlots().plots.forEach(q => { if (q.crop && q.watered) q.grown++; }); say('Day ' + s.day + '. Crops that were watered grew.'); }
            /* day-to-day screen modes first */
            if (s.mode === 'job') { jobStep(dt, k); return; }
            if (s.mode === 'fight') { fightStep(dt, k); return; }
            if (s.mode === 'fish') { fishStep(dt, k); return; }
            if (s.mode === 'puzzle') { puzStep(dt, k); return; }
            if (car.active) {
                stepCar(dt, k); if (edge(k, 'v')) { car.active = 0; s.mode = 'foot'; if (s.race) { s.race = null; say('Race abandoned.'); } }
                if (s.race) raceStep(dt);
                else if (thugAt(34) && edge(k, 'x')) shoot();                 /* drive-by */
                else if (edge(k, 'x') && near('garage', 13)) startRace();
                else if (thugAt(34)) s.prompt = 'X drive-by  ·  R radio  ·  Z out';
                else if (!s.race && near('garage', 13)) s.prompt = 'X street race ($' + cfg.race.pay + ')  ·  R radio  ·  Z out';
            } else {
                /* guns live in the world: X fires at the nearest crew member, Z brawls at arm's length, R swaps weapon */
                if (!p.board && (thugAt(30) || s.shootout) && edge(k, 'x')) shoot();
                if (!p.board && thugAt(2.6) && edge(k, 'z')) brawl();
                if (edge(k, 'r')) { s.weapon = (s.weapon + 1) % cfg.weapons.length; say('Weapon: ' + WPN().name + ' (' + (s.mag[s.weapon] || 0) + '/' + WPN().mag + ')', 140); }
                if (edge(k, 'v')) {
                    const nearCar = Math.hypot(car.spec.x - p.x, car.spec.z - p.z) < 3.4;
                    if (p.board) { p.board = 0; p.grind = null; say('Off the board.'); }
                    else if (nearCar) { car.active = 1; s.mode = 'car'; say('In the ' + car.name + '. Up gas, Down brake, C handbrake, Z out.'); }
                    else { p.board = 1; s.mode = 'skate'; say('On the board: Z ollie, X flip, grind the rails.'); }
                }
                stepFoot(dt, k);
                relicStep();
            }
            stepPolice(dt);
            thugStep(dt); bulletStep(dt);
            s.cd = Math.max(0, s.cd - dt);
            if (s.reload > 0) { s.reload -= dt; if (s.reload <= 0) { s.reload = 0; s.mag[s.weapon] = WPN().mag; say(WPN().name + ' reloaded.', 90); } }
            s.shake = Math.max(0, s.shake - dt * 1.4); s.blood = Math.max(0, s.blood - dt * .8);
            /* context prompt + Z action on foot */
            if (!car.active && s.mode !== 'job' && s.mode !== 'fight') {
                const who = nearCast();
                if (who) { s.prompt = 'Z talk to ' + who.name; if (edge(k, 'z')) say(who.name + ': ' + who.line, 320); }
                else if (near('garage', 7)) { s.prompt = 'Z get in the car  ·  V board  ·  X street race (in the car)'; if (edge(k, 'z')) { car.active = 1; s.mode = 'car'; } }
                else if (near('diner', 6)) { const J = jobAt('diner'); s.prompt = 'Z clock in at ' + J.name + ' ($' + J.pay + ' a customer)'; if (edge(k, 'z')) startShift('diner'); }
                else if (near('store', 7)) { const J = jobAt('store'); s.prompt = 'Z clock in at ' + J.name + ' ($' + J.pay + ' a customer)'; if (edge(k, 'z')) startShift('store'); }
                else if (near('warehouse', 9)) { s.prompt = 'Z crew shootout, ' + cfg.combat.waves + ' waves ($' + cfg.combat.pay + ')  ·  X shoots'; if (edge(k, 'z')) startShootout(); }
                else if (near('gym', 7)) { s.prompt = 'Z fight ' + cfg.wrestle.name + ' ($' + cfg.wrestle.pay + ')'; if (edge(k, 'z')) startFight(); }
                else if (near('farm', 11)) { s.prompt = 'Z plant / water / harvest  ·  plots ' + cfg.farm.plots; if (edge(k, 'z')) farmAct(); }
                else if (near('park', 9)) { s.prompt = (p.board ? 'X' : 'Z') + ' bank ' + s.skate.pts + ' trick points ($' + Math.round(s.skate.pts / 10) + ')'; if ((edge(k, 'z') || edge(k, 'x')) && s.skate.pts > 0) { const pay = Math.round(s.skate.pts / 10); money(pay); say('Park paid $' + pay + ' for ' + s.skate.pts + ' points.'); s.skate.pts = 0; } }
                else if (s.mission) { const d = Math.hypot(s.mission.x - p.x, s.mission.z - p.z); s.prompt = 'Getaway: ' + d.toFixed(0) + 'm  ·  ' + Math.ceil(s.mission.left) + 's'; if (d < 3) finishMission(); }
                else if (near('museum', 9)) { const MJ = jobAt('museum'); s.prompt = 'Z the crate puzzle ($' + cfg.puzzle.pay + ')  ·  X clock in at ' + MJ.name + ' ($' + MJ.pay + ')'; if (edge(k, 'z')) startPuzzle(); else if (edge(k, 'x')) startShift('museum'); }
                else if (near('pond', 9)) { s.prompt = 'Z fish (Z when the float dips, $' + cfg.fish.pay + ' a catch)'; if (edge(k, 'z')) startFish(); }
                else if (near('plaza', 8)) { s.prompt = 'Z getaway job ($' + cfg.getaway.pay + ')  ·  X bless at the shrine ($' + cfg.shrine.cost + ')'; if (edge(k, 'z')) newMission(); else if (edge(k, 'x')) shrineAct(); }
            }
            if (s.mission) {
                s.mission.left -= dt;
                if (Math.hypot(s.mission.x - p.x, s.mission.z - p.z) < 3) finishMission();
                else if (s.mission.left <= 0) { s.mission = null; Wd.drop.hide = true; s.heat = Math.min(cfg.heatMax, s.heat + 10); say('The job timed out. The client is not happy.', 200); }
            }
            s.heat = Math.max(0, s.heat - dt * .6);
            if (s.heat > 20 && cfg.police && !cop.active && s.mission === null) { cop.active = 1; cop.spec.x = p.x + 24; cop.spec.z = p.z + 24; say('The police are on you.', 160); }
        };

        /* ---------------------------------------------------------------- drawing */
        const drawWorld = () => {
            const C = cfg.colours, eyeH = car.active ? 2.6 : 2.2 + (p.y || 0), back = car.active ? 8.2 : 6.4;
            const cx = p.x - Math.sin(p.yaw) * back, cz = p.z - Math.cos(p.yaw) * back;
            /* the town clock: the sky dims at night and the fog closes in, so the day goal has a look */
            const tod = (s.time % (cfg.dayLength || 120)) / (cfg.dayLength || 120), light = .4 + .6 * Math.max(0, Math.sin(tod * Math.PI));
            const shk = s.shake;
            R.begin({ x: cx + Math.sin(s.t * 91) * shk * 3, y: eyeH + Math.cos(s.t * 71) * shk * 2, z: cz, yaw: p.yaw, pitch: -.16, fov: 1.2 }, {
                top: [C.sky[0] * light, C.sky[1] * light, C.sky[2] * light],
                bottom: [C.sky[0] * .7 * light, C.sky[1] * .7 * light, C.sky[2] * .72 * light],
                fog: [C.sky[0] * .85 * light, C.sky[1] * .85 * light, C.sky[2] * .9 * light], fogNear: 30 * light, fogFar: 120
            });
            R.fx = false;
            for (const b of Wd.S) {
                if (b.hide) continue;
                const d = Math.hypot((b.x0 + b.x1) / 2 - cx, (b.z0 + b.z1) / 2 - cz);
                if (d > 95) continue;
                const col = b.col || [120, 120, 130];
                R.box((b.x0 + b.x1) / 2, b.y0, (b.z0 + b.z1) / 2, b.x1 - b.x0, b.y1 - b.y0, b.z1 - b.z0, col, 0, b.kind === 'build' ? [N3.shade(col, .82), N3.shade(col, .82), N3.shade(col, .82), N3.shade(col, .82), b.roof || N3.shade(col, .7), N3.shade(col, .82)] : null);
            }
            /* the drop marker glows */
            if (s.mission && !Wd.drop.hide) { R.box(s.mission.x, .4 + Math.sin(s.t * 3) * .3, s.mission.z, 1.4, 2.4, 1.4, [245, 197, 66]); }
            /* the car */
            if (!car.active) { const c = car.spec; R.box(c.x, .35, c.z, 2, .8, 4.2, N3.hex(cfg.colours.mark), c.yaw); }
            else { R.box(car.spec.x, .35, car.spec.z, 2, .8, 4.2, [200, 60, 60], car.spec.yaw); }
            if (cop.active) {
                R.box(cop.spec.x, .35, cop.spec.z, 2.1, .9, 4.4, [40, 70, 190], cop.spec.yaw);
                R.box(cop.spec.x, 1.22, cop.spec.z, 1.3, .18, .5, s.t % .4 < .2 ? [235, 40, 55] : [60, 110, 255], cop.spec.yaw);   /* the light bar */
                if (cop.flash > 0) R.box(cop.spec.x + Math.sin(cop.spec.yaw) * 2.7, 1.2, cop.spec.z + Math.cos(cop.spec.yaw) * 2.7, .42, .42, .42, [255, 240, 150]);
            }
            /* the delver, the wrestler, the crops */
            if (!car.active) An.draw(R, hero, { lod: 0 });
            An.draw(R, rook, { lod: 1 });
            const F = s.farm;
            if (F) F.plots.forEach((q, i) => { if (!q.crop) return; const pp = plotPos(i), def = cfg.crops.find(c => c.name === q.crop) || cfg.crops[0], h = .3 + .8 * Math.min(1, q.grown / def.days); R.box(pp.x, .1, pp.z, .7, h, .7, q.watered ? [70, 160, 80] : [110, 120, 70]); });
            /* the Notareal relics, floating and turning until someone picks them up */
            for (const q of s.relics) if (!q.got) R.box(q.x, .7 + Math.sin(s.t * 2 + q.id) * .18, q.z, .5, .7, .5, [80, 230, 255], s.t + q.id);
            /* the faces of the universe, each a different colour so they read at a distance */
            const FACE = [[230, 180, 120], [180, 120, 230], [120, 200, 230], [230, 120, 150], [150, 220, 150], [240, 210, 110]];
            s.cast.forEach((c, i) => { R.box(c.x, .9 + Math.sin(s.t + i) * .02, c.z, .55, 1.7, .55, FACE[i % FACE.length]); R.box(c.x, 1.9, c.z, .42, .42, .42, [240, 226, 210]); });
            /* the race: the next checkpoint as a beam, and the rival on the same handling table */
            if (s.race) {
                const q = s.race.pts[s.race.i];
                if (q) R.box(q.x, 1.6 + Math.sin(s.t * 3) * .4, q.z, 1.2, 3.2, 1.2, [80, 230, 255]);
                R.box(s.race.riv.x, .35, s.race.riv.z, 2, .8, 4.2, [235, 90, 60], s.race.riv.yaw);
            }
            /* the crew: bodies that read as hostile at a distance, and their fire in the air */
            for (const t of s.thugs) {
                R.box(t.x, .9, t.z, .62, 1.8, .62, t.hit > 0 ? [255, 70, 70] : [140, 40, 52]);
                R.box(t.x, 1.95, t.z, .42, .42, .42, [236, 206, 186]);
                if (t.cd > cfg.combat.thugRate - .09) R.box(t.x + Math.sin(t.yaw) * .5, 1.35, t.z + Math.cos(t.yaw) * .5, .3, .3, .3, [255, 240, 160]);
            }
            for (const b of s.bullets) R.box(b.x, 1.25, b.z, .18, .18, .18, b.foe ? [255, 130, 60] : [255, 244, 160]);
            /* what is left on the street */
            for (const b of s.bodies) { R.box(b.x, .06, b.z, 1.3, .08, 2, [96, 12, 20]); R.box(b.x, .1, b.z, .7, .12, .7, [120, 60, 60], b.yaw); }
            R.end(null);
        };
        const draw = ctx => {
            const g = ctx; g.imageSmoothingEnabled = false;
            g.fillStyle = '#0a0810'; g.fillRect(0, 0, W, H);
            drawWorld();
            if (R.buf && R.w && R.w === G.W) {
                const img = g.createImageData ? (g._img && g._img.width === G.W ? g._img : (g._img = g.createImageData(G.W, G.H))) : null;
                if (img && img.data && img.data.set) { img.data.set(R.buf); g.putImageData(img, 0, 0); }
            }
            hud(g);
            if (s.blood > .02) { g.fillStyle = 'rgba(150,10,20,' + (s.blood * .45).toFixed(3) + ')'; g.fillRect(0, 0, W, H); }
            if (s.status === 'win') panel(g, 'GETAWAY VALLEY CLEARED', '$' + Math.round(s.cash) + ' banked. Z to play again.', '#f5c542');
        };
        const panel = (g, title, sub, col) => {
            g.fillStyle = 'rgba(6,5,12,.82)'; g.fillRect(0, 0, W, H);
            g.textAlign = 'center'; g.fillStyle = col || '#f5c542'; g.font = 'bold 16px monospace'; g.fillText(title, W / 2, H / 2 - 10);
            g.fillStyle = '#efe9ff'; g.font = '11px monospace'; g.fillText(sub, W / 2, H / 2 + 12); g.textAlign = 'left';
        };
        const hud = g => {
            g.fillStyle = 'rgba(6,5,14,.74)'; g.fillRect(0, 0, W, 18);
            g.fillStyle = '#f5c542'; g.font = 'bold 10px monospace'; g.textBaseline = 'top';
            g.fillText('$' + Math.round(s.cash), 4, 4);
            g.fillStyle = '#9df0b0'; g.fillText('LV ' + s.level, 64, 4);
            g.fillStyle = '#4ae8ff'; g.fillText('\u2605' + s.relicsGot + '/' + s.relics.length, 106, 4);
            g.fillStyle = s.heat > 40 ? '#ff6a6a' : '#b9aee0'; g.fillText('HEAT ' + Math.round(s.heat), 162, 4);
            g.fillStyle = '#2a2038'; g.fillRect(64, 16, 36, 2); g.fillStyle = '#9df0b0'; g.fillRect(64, 16, 36 * ((s.xp % 150) / 150), 2);
            /* health and the gun in hand, so a shootout reads at a glance */
            g.fillStyle = '#2a2038'; g.fillRect(4, 22, 46, 4);
            g.fillStyle = s.hp > s.maxHp * .35 ? '#5ee06a' : '#ff5a5a'; g.fillRect(4, 22, 46 * clamp(s.hp / s.maxHp, 0, 1), 4);
            g.fillStyle = '#efe9ff'; g.font = '8px monospace'; g.fillText(WPN().name.toUpperCase() + ' ' + (s.mag[s.weapon] || 0), 56, 20);
            if (s.shootout) { g.fillStyle = '#ff8a5a'; g.fillText('CREW ' + Math.min(s.shootout.wave, cfg.combat.waves) + '/' + cfg.combat.waves + '  ' + s.thugs.length + ' left', 110, 20); }
            if (car.active) { g.fillStyle = '#f5c542'; g.fillText('R ' + cfg.radio.stations[s.radio].slice(0, 18), 4, 25); }
            if (s.prompt) { g.fillStyle = 'rgba(6,5,14,.82)'; g.fillRect(0, G.H - 22, G.W, 22); g.fillStyle = '#efe9ff'; g.font = '10px monospace'; g.fillText(s.prompt, 5, G.H - 17); }
            if (s.msgT > 0 && s.msg && !s.prompt) { g.fillStyle = 'rgba(6,5,14,.72)'; g.fillRect(0, G.H - 22, G.W, 22); g.fillStyle = '#f5c542'; g.font = '10px monospace'; g.fillText(s.msg, 5, G.H - 17); }
            /* the bottom strip: the six places, so the map is readable on the DS screen */
            const by = G.H + 4, bh = H - G.H - 8;
            g.fillStyle = '#0d0b16'; g.fillRect(0, G.H, W, H - G.H);
            g.font = '7px monospace'; g.fillStyle = '#9d92b8';
            g.fillText('PLACES', 2, by);
            s.places.forEach((id, i) => {
                const px = 32 + i * 19;
                g.fillStyle = id === 'garage' ? '#6a5a3a' : id === 'diner' ? '#b04a4a' : id === 'farm' ? '#5a8a3a' : id === 'park' ? '#8a8a9a' : id === 'gym' ? '#4a5a9a' : id === 'museum' ? '#8a6a4a' : id === 'pond' ? '#3a6a9a' : id === 'store' ? '#3a8a78' : id === 'warehouse' ? '#8a3a3a' : '#7a6a4a';
                g.fillRect(px, by - 1, 6, 6);
                g.fillStyle = '#cfc6ea'; g.fillText(id.slice(0, 3).toUpperCase(), px + 7, by);
            });
            /* a real minimap of the town, so relics and places are findable without guessing */
            const mm = 22, mx = 228, my = by - 4, sc = q => mx + mm / 2 + (q / (Wd.span + 10)) * (mm / 2 - 2);
            g.fillStyle = '#151222'; g.fillRect(mx, my, mm, mm);
            Object.keys(places).forEach(id => { const q = places[id]; g.fillStyle = id === 'plaza' ? '#f5c542' : '#7d739a'; g.fillRect(sc(q.x) - 1, sc(q.z) - 1, 3, 3); });
            s.relics.forEach(q => { if (q.got) return; g.fillStyle = '#4ae8ff'; g.fillRect(sc(q.x), sc(q.z), 2, 2); });
            g.fillStyle = '#ffffff'; g.fillRect(sc(p.x) - 1, sc(p.z) - 1, 3, 3);
            if (s.race) { g.fillStyle = '#80e6ff'; g.fillText('RACE ' + s.race.i + '/' + s.race.pts.length + '  ' + Math.ceil(s.race.left) + 's', 4, by + 10); }
            if (s.mode === 'fish' && s.fish) {
                const Fs = s.fish;
                g.fillStyle = 'rgba(6,5,14,.86)'; g.fillRect(16, 34, W - 32, 46);
                g.fillStyle = '#efe9ff'; g.font = 'bold 10px monospace'; g.fillText('FISHING  caught ' + Fs.caught + '  casts left ' + Fs.tries, 24, 40);
                if (Fs.phase === 'wait') { g.fillStyle = '#b9aee0'; g.fillText('wait for the float...', 24, 56); }
                else {
                    g.fillStyle = '#2a2038'; g.fillRect(24, 54, W - 48, 10);
                    g.fillStyle = '#22c55e'; g.fillRect(24 + (W - 48) * (.5 - cfg.fish.window), 54, (W - 48) * cfg.fish.window * 2, 10);
                    g.fillStyle = '#f5c542'; g.fillRect(24 + (W - 48) * Fs.bar - 1, 52, 3, 14);
                    g.fillStyle = '#b9aee0'; g.fillText('Z in the green', 24, 66);
                }
            }
            if (s.mode === 'puzzle' && s.puzzle) {
                const Q = s.puzzle, S2 = 13, ox = Math.floor((W - 98) / 2), oy = 40;
                g.fillStyle = 'rgba(6,5,14,.9)'; g.fillRect(0, 18, W, H - 40);
                for (let y = 0; y < 7; y++) for (let x = 0; x < 7; x++) {
                    const wall = x === 0 || y === 0 || x === 6 || y === 6;
                    g.fillStyle = wall ? '#332a44' : ((x + y) % 2 ? '#1c1830' : '#221d36');
                    g.fillRect(ox + x * S2, oy + y * S2, S2 - 1, S2 - 1);
                }
                s.puzzle.plates.forEach(pl => { g.fillStyle = '#f5c542'; g.fillRect(ox + pl.x * S2 + 3, oy + pl.z * S2 + 3, S2 - 7, S2 - 7); });
                s.puzzle.crates.forEach(c => { g.fillStyle = '#a9743a'; g.fillRect(ox + c.x * S2 + 1, oy + c.z * S2 + 1, S2 - 3, S2 - 3); });
                g.fillStyle = '#4ae8ff'; g.fillRect(ox + s.puzzle.px * S2 + 2, oy + s.puzzle.pz * S2 + 2, S2 - 5, S2 - 5);
                g.fillStyle = '#b9aee0'; g.font = '9px monospace'; g.fillText('CRATE PUZZLE - arrows push, Z resets', 20, 132);
            }
            if (s.mode === 'job' && s.job) {
                const J = s.job;
                g.fillStyle = 'rgba(6,5,14,.86)'; g.fillRect(20, 40, W - 40, 54);
                g.fillStyle = '#efe9ff'; g.font = 'bold 10px monospace'; g.fillText(J.name + '  served ' + J.hits + '  misses ' + J.misses, 28, 46);
                g.fillStyle = '#2a2038'; g.fillRect(28, 62, W - 56, 10);
                g.fillStyle = '#22c55e'; g.fillRect(28 + (W - 56) * (0.5 - J.window), 62, (W - 56) * J.window * 2, 10);
                g.fillStyle = '#f5c542'; g.fillRect(28 + (W - 56) * J.bar - 1, 60, 3, 14);
                g.fillStyle = '#b9aee0'; g.fillText('Z in the green', 28, 78);
            }
            if (s.mode === 'fight' && s.fight) {
                const F = s.fight;
                g.fillStyle = 'rgba(6,5,14,.86)'; g.fillRect(12, 30, W - 24, 70);
                g.fillStyle = '#efe9ff'; g.font = 'bold 10px monospace'; g.fillText(cfg.wrestle.name + '  ' + F.foeHp + '/' + F.maxHp, 20, 36);
                g.fillText('YOU  ' + F.hp + '/' + F.maxHp, 20, 50);
                g.fillStyle = '#2a2038'; g.fillRect(20, 60, 100, 6); g.fillStyle = '#4ae87a'; g.fillRect(20, 60, F.spirit, 6);
                g.fillStyle = '#b9aee0'; g.font = '8px monospace';
                g.fillText(F.log.slice(-2).join('  '), 20, 72);
                g.fillText('Z ' + MOVES[0].name + '   X ' + MOVES[1].name + '   C ' + MOVES[2].name + ' (spirit 100)', 20, 84);
            }
            if (s.mode === 'skate') { g.fillStyle = '#4ae8ff'; g.font = 'bold 9px monospace'; g.fillText('SKATE  ' + s.skate.pts + ' pts' + (s.skate.trick ? '  ' + s.skate.trick : ''), 4, 22); }
        };
        return { s, cfg, step: s.step, draw: draw };
    };
    A.getaway = (cfg, o) => G.create(cfg, o);
    A.MODES.getaway = { name: 'Getaway Valley (open world: cars, race, wrestling, skate, jobs, shooting, farm, fishing, puzzle, relics)', controls: 'Up/Down walk or drive, Left/Right turn, C sprint or handbrake, Z act (talk, car, shift, fight, punch, plant, fish, puzzle, ollie) or clock in, X shoot / wrestle slam / skate flip / shrine / race, R swap weapon on foot or radio in the car, V board or get out, Space jump', genres: ['open_world_3d', 'racing', 'vehicle_combat', 'shooter', 'brawler', 'trick_sports', 'job_sim', 'farm_sim', 'wrestling', 'fishing', 'puzzle'] };
    A.SIGNATURE = A.SIGNATURE || {};
    A.SIGNATURE.getaway = { tint: [255, 200, 140], amt: .04, sat: 1.08, con: 1.05, scan: .06, grain: .012 };

    if (typeof module !== 'undefined') module.exports = G; else root.NRGetaway = G;
})(typeof window !== 'undefined' ? window : globalThis);
