/* nr3d_getaway.js (v1.0) - GETAWAY VALLEY: one open-world game assembled from the engines the studio already has.
 *
 * The six things it borrows, and where each one comes from:
 *   cars + getaway driving  kit/nrphys.js        Ph.car() handling straight from the city-driving table (grip, slide,
 *                                                gears, brake); a timed getaway delivery, heat and a police chase.
 *   wrestling               kit/nrwrestling64.js W.MOVES dmg / startup / range for the three-move street set.
 *   skateboarding           kit/nrarcade.js      the trick values from the skate move book (flip / grab / grind points).
 *   the 3D job simulator    kit/nr3d_store.js     the shift loop: clock in, serve customers, get paid, one mistake costs.
 *   the ICW open world      ds/icw_source        a walkable town of blocks, roads and named places, on foot or by car.
 *   Moonlight Holler        kit/nrmoonlight.js    its crops, grow days and sell prices, planted on a plot at the edge of town.
 *
 * Everything is data in P.getaway (the Getaway tab writes it), drawn with kit/nr3d.js at the DS's 256x192, and the
 * whole run is a plain state machine: g = A.create('getaway', cfg, {seed}); g.step(keys); g.draw(ctx); g.s = state.
 *
 * Controls: Up/Down walk or drive, Left/Right turn, C sprint / handbrake, Z context action (enter car, serve, plant,
 * strike, ollie), X second action (wrestling grapple, skate flip), V get on/off the board.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const A = isNode ? require('./nrarcade.js') : root.NRArcade, N3 = isNode ? require('./nr3d.js') : root.NR3D;
    const An = isNode ? require('./nranim.js') : root.NRAnim, Ph = isNode ? require('./nrphys.js') : root.NRPhys;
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
        job: { name: 'The Blue Plate', pay: 18, customers: 5, window: .18 },
        farm: { plots: 4, crop: 'TURNIP' },
        wrestle: { name: 'Rook', hp: 46, pay: 55, cool: 1.1 },
        skate: { bank: 30, multiplier: 1 },
        getaway: { pay: 120, seconds: 45 },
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
        cfg.job = Object.assign({}, d.job, cfg.job || {});
        cfg.job.pay = clamp(Math.round(+cfg.job.pay || d.job.pay), 1, 999);
        cfg.job.customers = clamp(Math.round(+cfg.job.customers || d.job.customers), 1, 12);
        cfg.job.window = clamp(+cfg.job.window || d.job.window, .05, .45);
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
        const PACK = Ph.character('gta');
        const hero = An.actor(Object.assign({}, An.STYLES.austin), 11);
        const rook = An.actor(Object.assign({}, An.STYLES[Object.keys(An.STYLES)[0]] || An.randomStyle(5)), 12);
        rook.x = places.gym.x + 4; rook.z = places.gym.z + 2; rook.yaw = -Math.PI / 2;
        const p = { x: Wd.start.x, z: Wd.start.z, yaw: Wd.start.yaw, vx: 0, vz: 0, speed: 0, stamina: 1, board: 0, air: 0, vy: 0, trick: null, trickT: 0, chain: 0 };
        const car = { spec: Ph.car(cfg.car, { x: Wd.start.x + 2.5, z: Wd.start.z, yaw: Wd.start.yaw }), name: cfg.car, active: 0, slide: 0 };
        const cop = { spec: Ph.car('police', { x: 60, z: 60, yaw: 0 }), active: 0 };
        const s = {
            status: 'play', t: 0, time: 0, day: cfg.day, cash: cfg.cash, heat: 0, prompt: '', msg: '', msgT: 0, log: [],
            mode: 'foot', job: null, farm: null, fight: null, skate: { pts: 0, best: 0, trick: '', comboT: 0 }, mission: null,
            places: Object.keys(places), hint: '', stats: { jobs: 0, fights: 0, crops: 0, getaways: 0, tricks: 0 }, _last: {}, p, car, cop, anim: hero, cfg
        };
        hero.x = p.x; hero.z = p.z; hero.yaw = p.yaw;
        const say = (m, t) => { s.msg = m; s.msgT = t || 150; s.log.push(m); if (s.log.length > 40) s.log.shift(); };
        const near = (id, rad) => { const q = places[id]; return q && Math.hypot(q.x - p.x, q.z - p.z) < (rad || Math.max(q.w, q.d) / 2 + 2.2); };
        const edge = (k, n) => { const v = !!k[n], was = !!s._last[n]; s._last[n] = v; return v && !was; };
        const money = n => { s.cash = Math.round((s.cash + n) * 100) / 100; if (s.cash >= cfg.goalCash && s.status === 'play') { s.status = 'win'; say('You made $' + cfg.goalCash + '. The valley is yours.', 999); } };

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
                const gain = def.sell * def.yield; money(gain); s.stats.crops++;
                say('Harvested ' + q.crop + ' +$' + gain); q.crop = null; q.grown = 0; q.watered = false;
            }
        };
        /* ---------------------------------------------------------------- the job shift (store sim loop) */
        const startShift = () => {
            s.job = { left: cfg.job.customers, hits: 0, misses: 0, bar: .5, dir: 1, wait: 0, over: false };
            s.mode = 'job'; say('Shift started: Z when the bar is in the green.', 180);
        };
        const jobStep = (dt, k) => {
            const J = s.job; if (!J) return;
            if (J.wait > 0) { J.wait -= dt; if (J.wait <= 0) { if (J.left <= 0) { const pay = J.hits * cfg.job.pay; money(pay); s.stats.jobs++; s.mode = 'foot'; s.job = null; say('Shift over: ' + J.hits + ' served, +$' + pay); } } return; }
            J.bar += J.dir * dt * (1.5 + J.hits * .08); if (J.bar > 1) { J.bar = 1; J.dir = -1; } if (J.bar < 0) { J.bar = 0; J.dir = 1; }
            if (edge(k, 'z')) {
                if (Math.abs(J.bar - .5) < cfg.job.window) { J.hits++; J.left--; J.wait = .45; say('Served! (' + J.hits + ')'); }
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
            if (F.foeHp <= 0) { money(cfg.wrestle.pay); s.stats.fights++; s.mode = 'foot'; s.fight = null; say('You win the bout. +$' + cfg.wrestle.pay); }
            else if (F.hp <= 0) { s.cash = Math.max(0, s.cash - 20); s.mode = 'foot'; s.fight = null; say('You are knocked out. -$20'); }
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
            money(cfg.getaway.pay); s.stats.getaways++; s.heat = Math.min(cfg.heatMax, s.heat + 35);
            s.mission = null; Wd.drop.hide = true;
            if (cfg.police) { cop.active = 1; cop.spec.x = p.x + 26; cop.spec.z = p.z + 26; cop.spec.yaw = 0; say('Paid. Now lose the police!', 220); }
            else say('Paid +$' + cfg.getaway.pay);
        };
        /* ---------------------------------------------------------------- one step */
        const stepFoot = (dt, k) => {
            const up = !!k.ArrowUp, dn = !!k.ArrowDown, tr = (k.ArrowRight ? 1 : 0) - (k.ArrowLeft ? 1 : 0);
            const sprint = !!k.c && p.stamina > .02;
            const spd = (p.board ? 7.6 : (sprint ? PACK.sprint : PACK.run)) * (p.board ? 1 : (.75 + .25 * p.stamina));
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
                    if (p.y <= 0) { p.air = 0; p.y = 0; p.vy = 0; hero.play('land', { replace: true }); if (p.trick) { s.skate.pts += p.trick.pts; s.skate.trick = p.trick.name; s.stats.tricks++; p.trick = null; } }
                    else if (edge(k, 'x') && !p.trick) { const t = TRICKS.flip[Math.floor(r() * TRICKS.flip.length)]; p.trick = t; p.chain = 1; }
                } else {
                    for (const b of grid.near(p.x, p.z, 1.4)) if (b.kind === 'rail' && Math.abs(p.x - (b.x0 + b.x1) / 2) < 2 && Math.abs(p.z - (b.z0 + b.z1) / 2) < 1) {
                        if (p.grind == null) { p.grind = 0; s.skate.pts += TRICKS.grind[Math.floor(r() * TRICKS.grind.length)].pts; s.skate.trick = 'GRIND'; }
                    }
                }
            }
            hero.x = p.x; hero.z = p.z; hero.yaw = p.yaw;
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
        };
        const stepPolice = (dt) => {
            if (!cop.active) return;
            const c = cop.spec, dx = p.x - c.x, dz = p.z - c.z, d = Math.hypot(dx, dz);
            c.step(dt, { throttle: d > 6 ? 1 : 0, brake: d < 4 ? 1 : 0, steer: clamp(angDiff(c.yaw, Math.atan2(dx, dz)) * 1.6, -1, 1) });
            if (d < 3.2) {
                if (car.active) { s.heat = Math.min(cfg.heatMax, s.heat + 8 * dt * 4); s.cash = Math.max(0, s.cash - 12 * dt); }
                else { s.cash = Math.max(0, Math.round(s.cash * .8)); s.heat = 0; cop.active = 0; s.mission = null; Wd.drop.hide = true; say('Busted. The police took 20% of your cash.', 240); }
            }
            if (d > 62) { cop.active = 0; s.heat = Math.max(0, s.heat - 40); say('You lost the police.'); }
        };
        s.step = keys => {
            const k = keys || {};
            if (s.status !== 'play') return;
            const dt = 1 / 60; s.t += dt; s.time += dt; s.msgT = Math.max(0, s.msgT - 1); s.prompt = '';
            if (s.time > 120) { s.time = 0; s.day++; farmPlots().plots.forEach(q => { if (q.crop && q.watered) q.grown++; }); say('Day ' + s.day + '. Crops that were watered grew.'); }
            /* day-to-day screen modes first */
            if (s.mode === 'job') { jobStep(dt, k); return; }
            if (s.mode === 'fight') { fightStep(dt, k); return; }
            if (car.active) {
                stepCar(dt, k); if (edge(k, 'v')) { car.active = 0; s.mode = 'foot'; }
            } else {
                if (edge(k, 'v')) {
                    const nearCar = Math.hypot(car.spec.x - p.x, car.spec.z - p.z) < 3.4;
                    if (p.board) { p.board = 0; p.grind = null; say('Off the board.'); }
                    else if (nearCar) { car.active = 1; s.mode = 'car'; say('In the ' + car.name + '. Up gas, Down brake, C handbrake, Z out.'); }
                    else { p.board = 1; s.mode = 'skate'; say('On the board: Z ollie, X flip, grind the rails.'); }
                }
                stepFoot(dt, k);
            }
            stepPolice(dt);
            /* context prompt + Z action on foot */
            if (!car.active && s.mode !== 'job' && s.mode !== 'fight') {
                if (near('garage', 7)) { s.prompt = 'Z get in the car  ·  V board'; if (edge(k, 'z')) { car.active = 1; s.mode = 'car'; } }
                else if (near('diner', 6)) { s.prompt = 'Z clock in for a shift ($' + cfg.job.pay + ' a customer)'; if (edge(k, 'z')) startShift(); }
                else if (near('gym', 7)) { s.prompt = 'Z fight ' + cfg.wrestle.name + ' ($' + cfg.wrestle.pay + ')'; if (edge(k, 'z')) startFight(); }
                else if (near('farm', 11)) { s.prompt = 'Z plant / water / harvest  ·  plots ' + cfg.farm.plots; if (edge(k, 'z')) farmAct(); }
                else if (near('park', 9)) { s.prompt = (p.board ? 'X' : 'Z') + ' bank ' + s.skate.pts + ' trick points ($' + Math.round(s.skate.pts / 10) + ')'; if ((edge(k, 'z') || edge(k, 'x')) && s.skate.pts > 0) { const pay = Math.round(s.skate.pts / 10); money(pay); say('Park paid $' + pay + ' for ' + s.skate.pts + ' points.'); s.skate.pts = 0; } }
                else if (s.mission) { const d = Math.hypot(s.mission.x - p.x, s.mission.z - p.z); s.prompt = 'Getaway: ' + d.toFixed(0) + 'm  ·  ' + Math.ceil(s.mission.left) + 's'; if (d < 3) finishMission(); }
                else if (near('plaza', 8)) { s.prompt = 'Z take a getaway job ($' + cfg.getaway.pay + ')'; if (edge(k, 'z')) newMission(); }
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
            const C = cfg.colours, eyeH = car.active ? 2.6 : 2.2, back = car.active ? 8.2 : 6.4;
            const cx = p.x - Math.sin(p.yaw) * back, cz = p.z - Math.cos(p.yaw) * back;
            R.begin({ x: cx, y: eyeH, z: cz, yaw: p.yaw, pitch: -.16, fov: 1.2 }, { top: [C.sky[0], C.sky[1], C.sky[2]], bottom: [C.sky[0] * .7, C.sky[1] * .7, C.sky[2] * .72], fog: [C.sky[0] * .85, C.sky[1] * .85, C.sky[2] * .9], fogNear: 30, fogFar: 120 });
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
            if (cop.active) R.box(cop.spec.x, .35, cop.spec.z, 2.1, .9, 4.4, [40, 70, 190], cop.spec.yaw);
            /* the delver, the wrestler, the crops */
            if (!car.active) An.draw(R, hero, { lod: 0 });
            An.draw(R, rook, { lod: 1 });
            const F = s.farm;
            if (F) F.plots.forEach((q, i) => { if (!q.crop) return; const pp = plotPos(i), def = cfg.crops.find(c => c.name === q.crop) || cfg.crops[0], h = .3 + .8 * Math.min(1, q.grown / def.days); R.box(pp.x, .1, pp.z, .7, h, .7, q.watered ? [70, 160, 80] : [110, 120, 70]); });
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
            g.fillStyle = '#efe9ff'; g.fillText('DAY ' + s.day, 66, 4);
            g.fillStyle = s.heat > 40 ? '#ff6a6a' : '#b9aee0'; g.fillText('HEAT ' + Math.round(s.heat), 120, 4);
            g.fillStyle = '#b9aee0'; g.fillText('BEST ' + Math.max(s.skate.best, s.skate.pts), 196, 4);
            if (s.prompt) { g.fillStyle = 'rgba(6,5,14,.82)'; g.fillRect(0, G.H - 22, G.W, 22); g.fillStyle = '#efe9ff'; g.font = '10px monospace'; g.fillText(s.prompt, 5, G.H - 17); }
            if (s.msgT > 0 && s.msg && !s.prompt) { g.fillStyle = 'rgba(6,5,14,.72)'; g.fillRect(0, G.H - 22, G.W, 22); g.fillStyle = '#f5c542'; g.font = '10px monospace'; g.fillText(s.msg, 5, G.H - 17); }
            /* the bottom strip: the six places, so the map is readable on the DS screen */
            const by = G.H + 4, bh = H - G.H - 8;
            g.fillStyle = '#0d0b16'; g.fillRect(0, G.H, W, H - G.H);
            g.font = '8px monospace'; g.fillStyle = '#9d92b8';
            g.fillText('PLACES', 4, by);
            s.places.forEach((id, i) => {
                const px = 48 + i * 34;
                g.fillStyle = id === 'garage' ? '#6a5a3a' : id === 'diner' ? '#b04a4a' : id === 'farm' ? '#5a8a3a' : id === 'park' ? '#8a8a9a' : id === 'gym' ? '#4a5a9a' : '#7a6a4a';
                g.fillRect(px, by - 1, 8, 8);
                g.fillStyle = '#cfc6ea'; g.fillText(id.slice(0, 5).toUpperCase(), px + 10, by);
            });
            if (s.mode === 'job' && s.job) {
                const J = s.job;
                g.fillStyle = 'rgba(6,5,14,.86)'; g.fillRect(20, 40, W - 40, 54);
                g.fillStyle = '#efe9ff'; g.font = 'bold 10px monospace'; g.fillText('SHIFT  served ' + J.hits + '  misses ' + J.misses, 28, 46);
                g.fillStyle = '#2a2038'; g.fillRect(28, 62, W - 56, 10);
                g.fillStyle = '#22c55e'; g.fillRect(28 + (W - 56) * (0.5 - cfg.job.window), 62, (W - 56) * cfg.job.window * 2, 10);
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
    A.MODES.getaway = { name: 'Getaway Valley (open world: cars, wrestling, skate, jobs, farm)', controls: 'Up/Down walk or drive, Left/Right turn, C sprint or handbrake, Z act (enter car, clock in, fight, plant, ollie), X wrestle slam / skate flip, V board or get out', genres: ['open_world_3d', 'racing', 'vehicle_combat', 'trick_sports', 'job_sim', 'farm_sim', 'wrestling'] };
    A.SIGNATURE = A.SIGNATURE || {};
    A.SIGNATURE.getaway = { tint: [255, 200, 140], amt: .04, sat: 1.08, con: 1.05, scan: .06, grain: .012 };

    if (typeof module !== 'undefined') module.exports = G; else root.NRGetaway = G;
})(typeof window !== 'undefined' ? window : globalThis);
