/* nrworld3d.js - DS (and later PSX / N64) version of the kit's 3D game types. Takes the SAME world definitions the PC / Xbox engines play
   (nr3d_sandbox.js, nr3d_war.js, nr3d_rpg.js: boxes, ramps, squads, enemy and weapon tables, physics numbers) and packs them into the W3DW section of
   engine/world3d's data block. build(P) -> { block, warnings, stats }. Layout mirrors engine/world3d/source/main.c (Hd 80 bytes, Bx 24, Ent 8, Wp 24, Et 16). */
(function (root) {
    'use strict'; const node = typeof module !== 'undefined', W3 = {}, req = n => node ? require('./' + n) : root[{ 'nr3d_sandbox.js': 'NRSandbox', 'nr3d_war.js': 'NRWar', 'nr3d_rpg.js': 'NRRpg', 'nr3d_store.js': 'NRStore', 'nr3d_frontier.js': 'NRFrontier' }[n]];
    const rgb15 = c => (c[0] >> 3 | (c[1] >> 3) << 5 | (c[2] >> 3) << 10 | 0x8000), s16 = v => Math.max(-32768, Math.min(32767, Math.round(v))), clampu = (v, m) => Math.max(0, Math.min(m, Math.round(+v || 0)));
    W3.MODES = { sandbox3d: 0, warfare3d: 1, rpg3d: 2, rhodesia: 6 };   // rhodesia: the Battle for Rhodesia: C Squadron campaign (kit/nrrhodesia.js)
    W3.SOFT = { store3d: 3, frontier3d: 4, combat: 5 };   // N64 / PlayStation only (engine/w3soft store mode); the DS engine has no store game
    W3.idx = m => m in W3.MODES ? W3.MODES[m] : W3.SOFT[m];
    /* starting inventory for the DS rpg3d game type: the same items the PC kit uses (ds/engine/world3d/source/inv.c reads these).
       kind: 0 not usable, 1 heal HP, 2 remove rads, 3 ammo (the DS engine has no radiation, so rad items show but refuse to be used). */
    W3.DS_ITEMS = [
        { item: 'stim', name: 'STIMPAK', kind: 1, amount: 45 },
        { item: 'radaway', name: 'RADAWAY', kind: 2, amount: 120 },
        { item: 'radx', name: 'RAD-X', kind: 2, amount: 90 },
        { item: 'soda', name: 'COLA', kind: 1, amount: 10 },
        { item: 'bullets', name: 'ROUNDS', kind: 3, amount: 20 },
        { item: 'shells', name: 'SHELLS', kind: 3, amount: 10 },
        { item: 'scrap', name: 'SCRAP', kind: 0, amount: 0 },
        { item: 'chip', name: 'CHIP', kind: 0, amount: 0 },
    ];
    W3.INV_SLOTS = 8;
    W3.inventoryTable = () => W3.DS_ITEMS.map((it, i) => ({ id: i + 1, item: it.item, name: it.name, kind: it.kind, amount: it.amount }));
    W3.inventoryDefault = () => [{ item: 'stim', count: 2 }, { item: 'radx', count: 1 }, { item: 'bullets', count: 36 }, { item: 'soda', count: 1 }];
    /* one validator for the packer and for the AI tools: ids, counts, duplicates and the 8-slot limit */
    W3.validateInventory = (slots, mode) => {
        const problems = [], out = [], seen = {};
        if (mode && mode !== 'rpg3d') return { ok: false, problems: ['only the rpg3d game type has an inventory on the DS (got "' + mode + '")'], slots: [] };
        if (slots == null) slots = W3.inventoryDefault();
        if (!Array.isArray(slots)) return { ok: false, problems: ['inventory must be a list of { item, count }'], slots: [] };
        if (slots.length > W3.INV_SLOTS) problems.push(slots.length + ' slots: the DS engine shows ' + W3.INV_SLOTS);
        slots.slice(0, W3.INV_SLOTS).forEach((s, i) => {
            if (!s || typeof s !== 'object') { problems.push('slot ' + (i + 1) + ' is not an item'); return; }
            const id = typeof s.id === 'number' ? s.id : W3.DS_ITEMS.findIndex(it => it.item === s.item) + 1;
            const def = W3.DS_ITEMS[id - 1]; if (!def) { problems.push('slot ' + (i + 1) + ': unknown item ' + (s.item || s.id)); return; }
            const count = Math.round(Number(s.count));
            if (!Number.isFinite(count) || count < 1 || count > 255) { problems.push('slot ' + (i + 1) + ' (' + def.item + '): count must be 1-255'); return; }
            if (seen[id]) { problems.push(def.item + ' is in two slots; the DS save format keeps one'); return; }
            seen[id] = 1; out.push({ id, item: def.item, name: def.name, count });
        });
        return { ok: problems.length === 0, problems, slots: out };
    };
    /* ---- engine rules (the RULS section of the data block): the knobs a user turns to make a different game
       out of the same engine, without touching C. Borrowed from three places at once - wasteland RPG for the
       systems (tougher world, better loot, settlements), open-frontier western for the open-world feel (long
       days, honor that moves when you kill) and a sandbox mode that floods the map with enemies.
       Physics feel (run / jump / gravity) is already in the header and comes from the game config. */
    W3.RULE_VERSION = 1;
    W3.RULE_LIMITS = { enemyScale: [50, 300], lootChance: [0, 100], dayLen: [0, 3600], honorStart: [-100, 100], honorStep: [-10, 10], extraSpawns: [0, 16] };
    W3.PRESETS = {
        wasteland: { name: 'Wasteland', note: 'Richer loot, a slow day cycle, honor drifts down with every kill.', enemyScale: 100, lootChance: 55, dayLen: 600, honorStart: 0, honorStep: -2, extraSpawns: 2 },
        frontier: { name: 'Frontier', note: 'Long days, slightly softer enemies, honor rises with every kill.', enemyScale: 90, lootChance: 35, dayLen: 900, honorStart: 25, honorStep: 3, extraSpawns: 0 },
        mayhem: { name: 'Sandbox mayhem', note: 'More enemies, more loot, short days, no honor worth keeping.', enemyScale: 150, lootChance: 80, dayLen: 300, honorStart: 0, honorStep: -1, extraSpawns: 8 }
    };
    W3.rulesDefault = () => ({ preset: 'wasteland', enemyScale: 100, lootChance: 40, dayLen: 0, honorStart: 0, honorStep: 0, extraSpawns: 0 });
    W3.ruleModes = () => ['sandbox3d', 'warfare3d', 'rpg3d'];
    /* one validator for the packer and the tools: ranges, types, unknown presets */
    W3.validateRules = input => {
        const problems = [], r = Object.assign(W3.rulesDefault(), input && typeof input === 'object' ? input : {}), out = {};
        if (input && typeof input === 'object' && input.preset && !W3.PRESETS[input.preset]) problems.push('unknown preset "' + input.preset + '" (try ' + Object.keys(W3.PRESETS).join(', ') + ')');
        for (const k of Object.keys(W3.RULE_LIMITS)) {
            const [lo, hi] = W3.RULE_LIMITS[k], v = Number(r[k]);
            if (!Number.isFinite(v)) { problems.push(k + ' must be a number'); out[k] = W3.rulesDefault()[k]; continue; }
            if (v < lo || v > hi) problems.push(k + ' must be ' + lo + '-' + hi + ' (got ' + v + ')');
            out[k] = Math.max(lo, Math.min(hi, Math.round(v)));
        }
        out.preset = r.preset || 'wasteland';
        return { ok: problems.length === 0, problems, rules: out };
    };
    /* preset first, explicit fields on top; null when this game type has no rules block */
    W3.resolveRules = (cfg, mode) => {
        if (!mode || W3.ruleModes().indexOf(mode) < 0) return null;
        if (cfg && cfg.rules === false) return null;
        const raw = (cfg && cfg.rules && typeof cfg.rules === 'object') ? cfg.rules : {};
        const preset = W3.PRESETS[raw.preset] ? raw.preset : 'wasteland';
        return W3.validateRules(Object.assign({}, W3.PRESETS[preset], { preset }, raw));
    };
    /* 16 bytes: 'RULS' ver flags enemyScale lootChance dayLen honorStart honorStep extraSpawns pad */
    W3.packRules = r => {
        const b = new Uint8Array(16), v = new DataView(b.buffer);
        b.set([82, 85, 76, 83], 0); b[4] = W3.RULE_VERSION;
        b[5] = (r.honorStart || r.honorStep) ? 1 : 0;
        b[6] = r.enemyScale & 255; b[7] = r.lootChance & 255;
        v.setUint16(8, r.dayLen, true); v.setInt16(10, r.honorStart, true); v.setInt16(12, r.honorStep, true);
        b[14] = r.extraSpawns & 255; b[15] = 0;
        return b;
    };
    const WP = w => ({ name: w.name, dmg: w.dmg, rate: w.rate, mag: w.mag, pellets: w.pellets || 1, reserve: w.reserve, spread: Math.round((w.spread || 0) * 1000), autof: w.auto ? 1 : 0, reload: w.reload || 90 });
    const ST = (name, hp, sh, spd, dmg, cd, burst, acc, score, scale, range, col) => ({ name, hp, sh, spd, dmg, cd, burst, acc, score, scale, range, col });
    function sandbox(cfg) {
        const S = req('nr3d_sandbox.js'), w = S.world(), boxes = w.S.map(b => ({ x0: b.x0, y0: b.y0, z0: b.z0, x1: b.x1, y1: b.y1, z1: b.z1, col: b.col || [150, 120, 90], top: b.top, ramp: b.ramp }));
        const stars = S.STARS.map(s => ({ type: 4, x: s.x, y: s.y, z: s.z })), P = S.PHYS;
        return { boxes, ents: stars, weapons: [], etypes: [], half: w.half + 4, spawn: { x: 0.4, z: -12, yaw: 180 }, ex: 0, ez: 0, sky: [[110, 170, 230], [180, 215, 245]], ground: [96, 168, 80], run: P.run, jump: P.jump, grav: P.gHold, hp: cfg.health || 6, sh: 0, goal: Math.min(stars.length, cfg.goalStars || 6), time: 0 };
    }
    function warfare(cfg) {
        const Wr = req('nr3d_war.js'), w = Wr.world(), boxes = w.S.map(b => ({ x0: b.x0, y0: b.y0, z0: b.z0, x1: b.x1, y1: b.y1, z1: b.z1, col: b.col, ramp: b.ramp })), ents = [], idx = { grunt: 0, warden: 1, hawk: 2 };
        for (const sq of Wr.SQUADS) for (const u of sq.units) ents.push({ type: idx[u[0]] || 0, x: u[1], z: u[2], y: 0, hide: u[3] ? 1 : 0 });
        const cv = w.cover.filter((c, i) => i % Math.max(1, Math.floor(w.cover.length / 12)) === 0).slice(0, 12); cv.forEach((c, i) => ents.push({ type: i % 2 ? 6 : 5, x: c.x + c.nx * 1.5, z: c.z + c.nz * 1.5, y: .3 }));
        const E = Wr.ENEMIES, d = cfg.difficulty || 1, et = [ST('grunt', E.grunt.hp * d, E.grunt.sh, E.grunt.spd * 10, E.grunt.dmg, E.grunt.cd, E.grunt.burst, E.grunt.acc * 100, E.grunt.score, E.grunt.scale * 100, 14, [150, 70, 50]), ST('warden', E.warden.hp * d, E.warden.sh, E.warden.spd * 10, E.warden.dmg, E.warden.cd, E.warden.burst, E.warden.acc * 100, E.warden.score, E.warden.scale * 100, 18, [60, 70, 150]), ST('hawk', E.hawk.hp * d, E.hawk.sh, E.hawk.spd * 10, E.hawk.dmg, E.hawk.cd, 1, 0, E.hawk.score, E.hawk.scale * 100, 40, [60, 110, 60])];
        return { boxes, ents, weapons: ['ar', 'pistol', 'shotgun', 'sniper'].map(k => WP(Wr.WEAPONS[k])), etypes: et, half: 110, spawn: { x: w.spawn.x, z: w.spawn.z, yaw: 180 - (w.spawn.yaw || 0) * 57.2958 }, ex: w.extract.x, ez: w.extract.z, sky: [[196, 170, 130], [230, 205, 170]], ground: [168, 146, 112], run: 6.4, jump: 7.6, grav: 22, hp: cfg.health || 100, sh: cfg.shield == null ? 100 : cfg.shield, goal: 0, time: 0 };
    }
    function rpg(cfg) {
        const R = req('nr3d_rpg.js'), w = R.world(), boxes = [], ents = [], d = cfg.enemies || 1;
        for (const b of w.B) boxes.push({ x0: b.x0, y0: 0, z0: b.z0, x1: b.x1, y1: b.h, z1: b.z1, col: b.col });
        for (const r of w.rocks) boxes.push({ x0: r.x - r.s * .8, y0: 0, z0: r.z - r.s * .8, x1: r.x + r.s * .8, y1: r.s * 1.1, z1: r.z + r.s * .8, col: [130, 112, 92] });
        for (const t of w.trees) boxes.push({ x0: t.x - .25, y0: 0, z0: t.z - .25, x1: t.x + .25, y1: 2.2 * t.s, z1: t.z + .25, col: [96, 78, 56], top: [86, 120, 60] });
        for (const c of w.crates) ents.push({ type: 7, x: c.x, z: c.z, y: .4 });
        for (const n of w.npcs) ents.push({ type: 8, x: n.x, z: n.z, y: 0 });
        const pl = w.places, ring = (p, n, r, type) => { for (let i = 0; i < n; i++) { const a = i / n * 6.283 + .5; ents.push({ type, x: p.x + Math.cos(a) * r, z: p.z + Math.sin(a) * r, y: 0 }); } };
        ring(pl.camp, Math.round(4 * d), 6, 0); ring(pl.ruins, Math.round(3 * d), 5, 0); ring(pl.vault, 2, 4, 0); ents.push({ type: 1, x: pl.vault.x, z: pl.vault.z, y: 0 }); ring(pl.crater, 3, 10, 3); ring({ x: -20, z: 30 }, 2, 6, 2);
        [[-30, 10], [30, -15], [10, 40], [-10, -40]].forEach((p, i) => ents.push({ type: i % 2 ? 6 : 5, x: p[0], z: p[1], y: .3 }));
        const E = R.ENEMIES, Rw = R.WEAPONS, wp = (k, auto) => ({ name: Rw[k].name.slice(0, 11), dmg: Rw[k].dmg, rate: Math.round(Rw[k].rate * 60), mag: Rw[k].clip, pellets: Rw[k].pellets || 1, reserve: Rw[k].clip * 6, spread: Math.round(Rw[k].spread * 1000), autof: auto ? 1 : 0, reload: 90 });
        const et = [ST('raider', E.raider.hp * d, 0, E.raider.speed * 10, E.raider.dmg, 50, 3, 6, E.raider.xp * 4, 100, 15, [150, 100, 60]), ST('chief', E.chief.hp * d, 40, E.chief.speed * 10, E.chief.dmg, 40, 4, 4, E.chief.xp * 4, 115, 18, [120, 50, 50]), ST('dog', E.dog.hp * d, 0, E.dog.speed * 10, E.dog.dmg, 40, 1, 0, E.dog.xp * 4, 70, 0, [140, 110, 80]), ST('scorpion', E.scorpion.hp * d, 0, E.scorpion.speed * 10, E.scorpion.dmg, 50, 1, 0, E.scorpion.xp * 4, 90, 0, [120, 70, 40])];
        const inv = W3.validateInventory(cfg.inventory, 'rpg3d');
        return { boxes, ents, weapons: [wp('pistol', 0), wp('rifle', 0), wp('shotgun', 0)], etypes: et, half: 75, spawn: { x: 0, z: 14, yaw: 0 }, ex: 0, ez: 0, sky: [[210, 180, 130], [236, 210, 160]], ground: [190, 160, 110], run: 5.4, jump: 7, grav: 22, hp: cfg.health || 100, sh: 0, goal: 0, time: 0, inv: { items: W3.DS_ITEMS, slots: inv.slots, problems: inv.problems } };
    }

    function store(cfg) {
        const St = req('nr3d_store.js'), d = cfg || {}, w = St.world(d.store), PR = d.store && d.store.products && d.store.products.length ? d.store.products : St.PRODUCTS, pidx = id => { const k = St.PRODUCTS.findIndex(q => q.id === id); return k >= 0 ? k : Math.min(5, Math.max(0, PR.findIndex(q => q.id === id))); }, boxes = [], ents = [], E = (type, flags, x, z, y) => ents.push({ type, flags: flags || 0, x, z, y: y || 0 });
        for (const b of w.S) { if (b.kind === 'kerb' && b.ghost) { boxes.push({ x0: b.x0, y0: b.y0, z0: b.z0, x1: b.x1, y1: b.y1, z1: b.z1, col: b.col }); continue; } const inv = (b.kind === 'invis' || b.kind === 'npc' || b.kind === 'car' || !b.col);   /* parked cars are collision boxes here and drawn as Cruise 64 cars by entity 18 */ boxes.push({ x0: b.x0, y0: b.y0, z0: b.z0, x1: b.x1, y1: b.y1, z1: b.z1, col: b.col || [90, 90, 90], top: b.top, inv }); }
        w.shelves.forEach((s, i) => { const px = pidx(s.id); E(9, px, s.fx, s.fz); E(16, px, s.x, s.z, Math.round((s.face === 'x-' ? -7 : s.w) * 8)); });
        w.piles.forEach(p => E(10, pidx(p.id), p.fx, p.fz));
        E(11, 0, w.reg.x, w.reg.z); w.queue.forEach((q, i) => E(12, i, q.x, q.z)); E(13, 0, w.hobo.x, w.hobo.z); E(14, 0, w.dealer.x, w.dealer.z); E(15, 0, w.door.x, w.door.z); E(15, 1, w.spawnOut.x, w.spawnOut.z);
        E(17, 0, w.zone.x0, w.zone.z0); E(17, 1, w.zone.x1, w.zone.z1);
        /* vehicles (entity 18): flags bits0-3 Cruise roster index, bits4-5 paint, bit6 drivable; y = heading in tenths of a radian (0 faces -z, +15.7 faces +x). The three parked-car boxes of the street
           keep their size and become Falcon GT / Pioneer Wagon / Tempest 4x4; two more cars the player can get into stand in the lot. */
        { const CARS = [[0, 0], [1, 0], [6, 2], [3, 1]]; let ci = 0; for (const b of w.S) if (b.kind === 'car') { const sp = CARS[1 + (ci++ % 3)], cx = (b.x0 + b.x1) / 2, cz = (b.z0 + b.z1) / 2, along = b.x1 - b.x0 >= b.z1 - b.z0; E(18, sp[0] | (sp[1] << 4), cx, cz, along ? 1.5708 * 10 : 0); }
          E(18, 0 | 64, -5, -16, 15.708); E(18, 1 | 64, 9, -17, -15.708); }
        const hr = (+d.startHour || 14) | ((+d.endHour || 22) << 8), fl = Math.round((d.thieves == null ? .16 : d.thieves) * 100) | ((d.hobo === false ? 0 : 1) << 8) | ((d.dealer === false ? 0 : 2) << 8) | ((d.robbery === false ? 0 : 4) << 8) | (d.mission ? 8 : 0);
        return { boxes, ents, weapons: [], etypes: [], half: 45, spawn: { x: w.spawnHero.x, z: w.spawnHero.z, yaw: 0 }, ex: 0, ez: 0, sky: [[110, 170, 230], [180, 215, 245]], ground: [92, 96, 104], run: 4.4, jump: 0, grav: 24, hp: 100, sh: Math.round(d.wallet == null ? 25 : d.wallet), time: Math.round(d.shiftSeconds || 300), goal: Math.round(d.goal || 20), pad: [Math.round(d.till || 100), hr, fl] };
    }
    function frontier(cfg) {
        const Fr = req('nr3d_frontier.js'), w = Fr.world(cfg.seed || 7, cfg), d = cfg || {}, boxes = w.S.map(b => ({ x0: b.x0, y0: b.y0, z0: b.z0, x1: b.x1, y1: b.y1, z1: b.z1, col: b.col, top: b.top })), k = d.difficulty || 1;
        const et = Fr.ENEMIES.map(e => ST(e.n, e.hp * k, e.sh, e.spd, e.dmg, e.cd, e.burst, e.acc, e.score, e.scale, e.range, e.col));
        return { boxes, ents: w.ents, weapons: Fr.WEAPONS.map(WP), etypes: et, half: w.half, spawn: w.spawn, ex: 0, ez: 0, sky: [[228, 170, 110], [246, 214, 160]], ground: [196, 160, 108], run: 5.6, jump: 0, grav: 22, hp: d.health || 100, sh: 0, goal: d.questsToWin || 3, time: 0, pad: [Math.round(d.startMoney == null ? 20 : d.startMoney), 0, 0], front: Fr.pack(d) };
    }
    /* vehicle combat (N64 / PlayStation): header (mode 5) + the KcCfg block of shared/kartcombat.h; the same numbers the DS arcade ROM and the PC engine use */
    const hexc = h => [1, 3, 5].map(i => parseInt((h || '#000000').slice(i, i + 2), 16) || 0);
    W3.combatBlock = cfg => {
        const A = require_('nrarcade.js'), D = Object.assign({}, A.DEFAULTS.combat, cfg || {}), b = new Uint8Array(112), dv = new DataView(b.buffer); b[0] = 5;
        const t = String(D.title || 'Scrap Run').slice(0, 31).toUpperCase(); for (let i = 0; i < t.length; i++) b[32 + i] = t.charCodeAt(i) & 127;
        const v = [D.laps, D.rivals, D.hp, D.rivalHp, D.missiles, D.mines, D.gunDamage, D.missileDamage, D.mineDamage, D.maxSpeed, D.curves, D.timeLimit, Math.round((D.difficulty || 1) * 10)];
        v.forEach((x, i) => dv.setInt16(80 + i * 2, Math.max(-32768, Math.min(32767, Math.round(+x || 0))), true)); dv.setUint16(106, rgb15(hexc(D.color)), true); dv.setUint16(108, rgb15(hexc(D.color2)), true);
        return b;
    };
    const require_ = n => node ? require('./' + n) : root.NRArcade;
    /* shared 3D level builder (editor tab "3D level builder"): objs = [{ t, x, z, w, d, h, col, id, axis }] in metres. Replaces the built-in map's boxes, pickups and spawn;
       enemy / weapon tables of the chosen game type stay. Props are blocky on purpose: this engine draws boxes. */
    const PROP = { tree: [[.5, 1.6, [110, 74, 40]], [2.2, 1.8, [50, 130, 60], 1.6]], pine: [[.4, 1.2, [100, 70, 40]], [2, 3, [36, 100, 60], 1.2]], bush: [[1.4, .9, [60, 140, 70]]], rock: [[1.3, 1.1, [130, 130, 138]]], crate: [[1, 1, [170, 120, 60]]], barrel: [[.8, 1, [150, 90, 50]]],
        bench: [[1.6, .5, [160, 110, 60]]], lamp: [[.2, 3.4, [70, 70, 76]]], sign: [[.2, 2.2, [90, 70, 50]]], car: [[2.2, 1.2, [200, 50, 50]]], fence: [[3, 1, [190, 170, 130]]], cone: [[.5, .7, [250, 120, 30]]], hydrant: [[.4, .8, [210, 40, 40]]], trash_can: [[.6, .9, [100, 106, 116]]], rail: [[3, .9, [180, 184, 196]]], chest: [[.9, .7, [150, 100, 50]]], torch: [[.2, 1.8, [110, 74, 40]]] };
    /* lava / water patches (the editor's Hazard tool). The PC sandbox compiles these as damage volumes; the console data block
       carries the same rectangles in HAZD so an exported level never silently loses them. 64 is the same order as the other
       fixed-size console tables, and keeps the whole block comfortably inside the 64 KB game-data window. */
    W3.HAZARD_MAX = 64; W3.HAZARD_KINDS = ['lava', 'water'];
    const packHazards = (list, half) => {
        const src = Array.isArray(list) ? list : [], out = [];
        for (const h of src) {
            if (!h || typeof h !== 'object') continue;
            if (out.length >= W3.HAZARD_MAX) break;
            const x = +h.x, z = +h.z, w = +h.w, d = +h.d;
            if (![x, z, w, d].every(Number.isFinite)) continue;
            out.push({ x: Math.max(-half, Math.min(half, x)), z: Math.max(-half, Math.min(half, z)), w: Math.max(1, Math.min(1023, w)), d: Math.max(1, Math.min(1023, d)), kind: h.kind === 'water' ? 1 : 0 });
        }
        const b = new Uint8Array(4 + out.length * 12), dv = new DataView(b.buffer); b[0] = 1; b[1] = out.length;
        out.forEach((h, i) => { const o = 4 + i * 12; dv.setInt16(o, s16(h.x * 8), true); dv.setInt16(o + 2, s16(h.z * 8), true); dv.setUint16(o + 4, Math.round(h.w * 8), true); dv.setUint16(o + 6, Math.round(h.d * 8), true); b[o + 8] = h.kind; b[o + 9] = h.kind ? 1 : 2; b[o + 10] = 0; b[o + 11] = 0; });
        return { bytes: b, count: out.length, dropped: Math.max(0, src.length - out.length) };
    };
    /* A console engine without texture support can still wear the picture's average colour: uploaded facade records
       carry `col` (set by the editor when the picture is read), so a ROM does not fall back to the unrelated building colour. */
    W3.wallColor = (L, o) => {
        const f = L && L.facades && o && L.facades[o.skin];
        return f && Array.isArray(f.col) && f.col.length > 2 ? f.col : (o && o.col) || [150, 120, 90];
    };
    W3.levelOver = (L, g, mode) => {
        const boxes = [], ents = [], hazards = [], half = Math.max(20, Math.min(120, L.half || 45)), clampH = v => Math.max(-half, Math.min(half, v));
        for (let oi = 0; oi < L.objs.length; oi++) {
            const o = L.objs[oi];
            const x = +o.x || 0, z = +o.z || 0, col = o.col || [150, 120, 90];
            /* `wall: oi` marks the box as building oi's walls: props and ramps pack into boxes too, so box order alone
               cannot say which building a packed colour belongs to (level3d_rom_check reads these marks). */
            if (o.t === 'building') { const w = Math.max(2, o.w || 8), d = Math.max(2, o.d || 8), h = Math.max(2, o.h || 10), wc = W3.wallColor(L, o); boxes.push({ x0: x - w / 2, y0: 0, z0: z - d / 2, x1: x + w / 2, y1: h, z1: z + d / 2, col: wc, top: wc.map(v => Math.max(0, v - 40)), wall: oi }); }
            else if (o.t === 'ramp') { const w = Math.max(2, o.w || 6), d = Math.max(2, o.d || 8), h = Math.max(.5, o.h || 2.5), ax = o.axis === 'x' ? 'x' : 'z'; boxes.push({ x0: x - w / 2, y0: 0, z0: z - d / 2, x1: x + w / 2, y1: h, z1: z + d / 2, col: col, ramp: { axis: ax, h0: 0, h1: h } }); }
            else if (o.t === 'prop') { const parts = PROP[o.id] || [[1, 1, col]]; for (const p of parts) { const s = p[0], h = p[1], y0 = p[3] || 0; boxes.push({ x0: x - s / 2, y0, z0: z - s / 2, x1: x + s / 2, y1: y0 + h, z1: z + s / 2, col: p[2] }); } }
            else if (o.t === 'star') ents.push({ type: 4, x, z, y: .5 }); else if (o.t === 'health') ents.push({ type: 5, x, z, y: .3 }); else if (o.t === 'ammo') ents.push({ type: 6, x, z, y: .3 });
            else if (o.t === 'enemy') ents.push({ type: Math.max(0, Math.min(3, o.kind | 0)), x, z, y: 0 }); else if (o.t === 'npc') ents.push({ type: 8, x, z, y: 0 }); else if (o.t === 'boss') ents.push({ type: 3, x, z, y: 0 });
            else if (o.t === 'hazard') hazards.push({ x, z, w: +o.w || 6, d: +o.d || 6, kind: o.kind === 'water' ? 'water' : 'lava' });
        }
        const sp = L.spawn || { x: 0, z: -half + 6 };
        const nStars = ents.filter(e => e.type === 4).length;
        /* a campaign level can set its own goal, enemy table and starting weapon: the final rival is a real boss, not scenery */
        return Object.assign({}, g, mode === 'sandbox3d' ? { goal: Math.max(1, L.goal != null ? L.goal : nStars) } : {}, {
            boxes, ents, hazards, half, spawn: { x: clampH(sp.x), z: clampH(sp.z), yaw: L.yaw != null ? L.yaw : 180 },
            sky: Array.isArray(L.sky) && L.sky.length > 1 ? L.sky : g.sky, ground: Array.isArray(L.ground) ? L.ground : g.ground,
            etypes: L.etypes || g.etypes, weapons: L.weapons || g.weapons, hp: L.hp || g.hp, sh: L.sh != null ? L.sh : g.sh
        });
    };
    W3.build = P => {
        const A = P.arcade; if (!A || W3.idx(A.mode) === undefined) throw new Error('No 3D game (sandbox3d / warfare3d / rpg3d / store3d / frontier3d / rhodesia) set up yet'); const cfg = A.cfg || {}, warn = [];
        if (A.mode === 'rhodesia') { const R = node ? require('./nrrhodesia.js') : root.NRRhodesia; return R.build(P); }
        if (A.mode === 'combat') { const b = W3.combatBlock(cfg), hdr = 32, blk = new Uint8Array(hdr + b.length + 16), v = new DataView(blk.buffer); blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(12, blk.length, true); v.setUint32(16, 1, true); blk.set([...'W3DW'].map(c => c.charCodeAt(0)), 20); v.setUint32(24, hdr, true); v.setUint32(28, b.length, true); blk.set(b, hdr); return { block: blk, warnings: warn, stats: { mode: 'combat', boxes: 0, entities: 0, weapons: 3, enemyTypes: 1, bytes: b.length } }; }
        let g = A.mode === 'frontier3d' ? frontier(cfg) : A.mode === 'store3d' ? store(cfg) : A.mode === 'sandbox3d' ? sandbox(cfg) : A.mode === 'warfare3d' ? warfare(cfg) : rpg(cfg);
        const packedLevel = A.mode === 'sandbox3d' || A.mode === 'warfare3d' || A.mode === 'rpg3d';
        if (P.level3d && P.level3d.objs && P.level3d.objs.length && packedLevel) {
            g = W3.levelOver(P.level3d, g, A.mode);   // the shared level builder replaces the built-in map
            const artWalls = (P.level3d.facades && P.level3d.objs || []).filter(o => { const f = P.level3d.facades[o.skin]; return o.t === 'building' && f && Array.isArray(f.col) && f.col.length > 2; }).length;
            if (artWalls) warn.push(artWalls + ' uploaded wall picture' + (artWalls === 1 ? ' is' : 's are') + ' packed as average colour: the console engine is prebuilt without wall textures. The in-editor 3D game and PC export keep the picture.');
        }
        let boxes = g.boxes.filter(b => b.x1 > b.x0 && b.z1 > b.z0 && b.y1 > b.y0); if (boxes.length > 290) { const big = boxes.slice().sort((a, b) => (b.x1 - b.x0) * (b.z1 - b.z0) * (b.y1 - b.y0) - (a.x1 - a.x0) * (a.z1 - a.z0) * (a.y1 - a.y0)).slice(0, 290); warn.push(`${boxes.length - 290} small objects left out to fit the DS (290 solid boxes max).`); boxes = boxes.filter(b => big.includes(b)); }
        /* which packed box holds each building's walls, after the fit filtering above: checked tools report the packed
           colour against the building object it came from, not against the first N boxes. */
        const packedWalls = boxes.map((x, i) => x.wall == null ? null : { index: x.wall, box: i, colour: (x.col || [150, 120, 90]).slice(0, 3) }).filter(Boolean);
        const rules = W3.resolveRules(cfg, A.mode); if (rules && rules.problems.length) warn.push('rules: ' + rules.problems.join('; '));
        let ents = g.ents.slice(0, 64); if (g.ents.length > 64) warn.push(`${g.ents.length - 64} extra enemies / pickups left out (64 max).`);
        const wps = g.weapons.slice(0, 4), ets = g.etypes.slice(0, 4), nb = boxes.length, ne = ents.length, nw = wps.length, nt = ets.length, size = 80 + nb * 24 + ne * 8 + nw * 24 + nt * 16, b = new Uint8Array(size), dv = new DataView(b.buffer);
        let o = 0; const u8 = v => { b[o++] = v; }, u16 = v => { dv.setUint16(o, v & 0xffff, true); o += 2; }, i16 = v => { dv.setInt16(o, s16(v), true); o += 2; };
        u8(W3.idx(A.mode)); u8((cfg.camera === 'third' ? 1 : 0) | (A.mode === 'sandbox3d' && (cfg.platformer || String(P.genre) === 'platformer_3d') ? 2 : 0)); u16(nb); u16(ne); u8(nw); u8(nt); i16(g.spawn.x * 8); i16(g.spawn.z * 8); i16(g.spawn.yaw || 0); i16(g.half * 8); u16(rgb15(g.sky[0])); u16(rgb15(g.sky[1])); u16(rgb15(g.ground)); u16(g.time); i16(g.ex * 8); i16(g.ez * 8); u16(g.goal); u16(0);
        const t = String(cfg.title || 'Notareal 3D').slice(0, 31).toUpperCase(); for (let i = 0; i < 32; i++) u8(i < t.length ? t.charCodeAt(i) & 127 : 0); u16(Math.round(g.run * 10)); u16(Math.round(g.jump * 10)); u16(Math.round(g.grav * 10)); u16(g.hp); u16(g.sh); u16((g.pad || [])[0] || 0); u16((g.pad || [])[1] || 0); u16((g.pad || [])[2] || 0);
        if (o !== 80) throw new Error('header size ' + o);
        for (const x of boxes) { i16(x.x0 * 8); i16(x.y0 * 8); i16(x.z0 * 8); i16(x.x1 * 8); i16(x.y1 * 8); i16(x.z1 * 8); u16(rgb15(x.col || [150, 120, 90])); u16(x.top ? rgb15(x.top) : 0); u8(x.ramp ? 2 : x.inv ? 3 : 0); u8(x.ramp ? (x.ramp.axis === 'x' ? 1 : 2) : 0); i16(x.ramp ? x.ramp.h0 * 8 : 0); i16(x.ramp ? x.ramp.h1 * 8 : 0); i16(0); }
        for (const e of ents) { u8(e.type); u8(e.flags || (e.hide ? 1 : 0)); i16(e.x * 8); i16((e.y || 0) * 8); i16(e.z * 8); }
        for (const w of wps) { for (let i = 0; i < 12; i++) u8(i < w.name.length ? w.name.toUpperCase().charCodeAt(i) & 127 : 0); u8(clampu(w.dmg, 255)); u8(clampu(w.rate, 255)); u8(clampu(w.mag, 255)); u8(clampu(w.pellets, 255)); u16(clampu(w.reserve, 65535)); u8(clampu(w.spread, 255)); u8(w.autof); u16(clampu(w.reload, 65535)); u8(0); u8(0); }
        for (const e of ets) { u16(clampu(e.hp, 65535)); u16(clampu(e.sh, 65535)); u16(clampu(e.spd, 65535)); u8(clampu(e.dmg, 255)); u8(clampu(e.cd, 255)); u8(clampu(e.burst, 255)); u8(clampu(e.acc, 255)); u16(clampu(e.score, 65535)); u8(clampu(e.scale, 255)); u8(clampu(e.range, 255)); u16(rgb15(e.col)); }
        if (o !== size) throw new Error('size mismatch ' + o + ' vs ' + size);
        let invBytes = null;
        if (g.inv) { const n = g.inv.items.length, sl = g.inv.slots; invBytes = new Uint8Array(2 + n * 12 + sl.length * 2); invBytes[0] = n; invBytes[1] = sl.length;
            g.inv.items.forEach((it, i) => { const at = 2 + i * 12; for (let k = 0; k < 10 && k < it.name.length; k++) invBytes[at + k] = it.name.charCodeAt(k) & 127; invBytes[at + 10] = it.kind & 255; invBytes[at + 11] = it.amount & 255; });
            sl.forEach((s, i) => { invBytes[2 + n * 12 + i * 2] = s.id; invBytes[3 + n * 12 + i * 2] = s.count; }); }
        const ruleBytes = rules ? W3.packRules(rules.rules) : null;
        const hz = packHazards(g.hazards, g.half); if (hz.dropped) warn.push(`${hz.dropped} hazard${hz.dropped === 1 ? '' : 's'} left out (${W3.HAZARD_MAX} max).`);
        /* a character painted in the studio (docs/RIG_FORMAT.md): the console engines draw it in place of the stock enemy figure */
        let rigBytes = null;
        try {
            const em = cfg.enemyModel;
            if (em && (em.voxels && em.voxels.length || em.blocks && em.blocks.length)) {
                const V = node ? require('./nrvoxrig.js') : root.NRVoxRig, c = JSON.parse(JSON.stringify(em)); V.ensure(c); if (c.voxels.length) V.bake(c);
                if (!(c.clips || []).some(k => k.id === 'motion_walk')) V.bakeMotion(c, 'walk', 8);
                const walk = c.clips.find(k => k.id === 'motion_walk'), bd = V.budget(c, P.console === 'psx' ? 'psx' : P.console === 'ds' ? 'ds' : 'n64');
                if (!bd.ok) warn.push('The enemy model is too big for the console engine, so the stock figure is used: ' + bd.warnings[0]);
                else { const rig = V.exportRig(c, { clips: [walk] }); rigBytes = new Uint8Array(4 + rig.length); rigBytes[0] = 1; rigBytes[1] = 255; rigBytes[2] = rig.length & 255; rigBytes[3] = rig.length >> 8; rigBytes.set(rig, 4); if (rigBytes.length > 12000) { warn.push('The enemy model is too large to carry in the game data; the stock figure is used.'); rigBytes = null; } }
            }
            if (cfg.enemyModels && Object.keys(cfg.enemyModels).length) warn.push('Models set for one enemy type are drawn by the browser and PC build; the N64 and PlayStation engines use the model set for all enemies.');
        } catch (e) { warn.push('The enemy model could not be packed: ' + e.message); rigBytes = null; }
        const secs = [['W3DW', b]]; if (hz.count) secs.push(['HAZD', hz.bytes]); if (g.front) secs.push(['FRNT', g.front]); if (invBytes) secs.push(['INVT', invBytes]); if (ruleBytes) secs.push(['RULS', ruleBytes]); if (rigBytes) secs.push(['RIGM', rigBytes]); const hdr = 20 + secs.length * 12; let off = (hdr + 15) & ~15, total = off; for (const x of secs) total += (x[1].length + 15) & ~15;
        const blk = new Uint8Array(total), v = new DataView(blk.buffer); blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(12, blk.length, true); v.setUint32(16, secs.length, true);
        secs.forEach((x, i) => { blk.set([...x[0]].map(c => c.charCodeAt(0)), 20 + i * 12); v.setUint32(24 + i * 12, off, true); v.setUint32(28 + i * 12, x[1].length, true); blk.set(x[1], off); off += (x[1].length + 15) & ~15; });
        if (g.inv && g.inv.problems && g.inv.problems.length) warn.push('inventory: ' + g.inv.problems.join('; '));
        return { block: blk, warnings: warn, stats: { mode: A.mode, boxes: nb, entities: ne, weapons: nw, enemyTypes: nt, bytes: size, hazards: hz.count, items: g.inv ? g.inv.items.length : 0, inventorySlots: g.inv ? g.inv.slots.length : 0, rules: rules ? rules.rules : null, walls: packedWalls } };
    };
    if (node) module.exports = W3; else root.NRWorld3D = W3;
})(typeof window !== 'undefined' ? window : globalThis);
