/* nrcell.js - COSMOS KEEPER, Stage I: CELL. The headless cell stage and the Cell Workshop.
 *
 * This is Milestone 1 of the Cosmos Keeper blueprint (docs/COSMOS_KEEPER_M1.md), built the way the other
 * engines were: a deterministic, headless simulation that a test can drive frame by frame, plus a workshop
 * data model with validation and save/load. The DS side (engine/godsim/source/cell.c + main.c) is the same
 * rules ported to C and is source only until the toolchain is available.
 *
 *   const g = NRCell.create({ build, seed: 7, goal: 24 });
 *   g.step({ tx, ty, down, b });      // stylus steering + the sting/bite button
 *   g.s.status  -> 'play' | 'clear' | 'lose'
 *   g.openWorkshop() / g.closeWorkshop(newBuild)
 *
 * The workshop is a pure data model: parts on attach points, palette, pattern, complexity and stats.
 * NRCell.workshop.save/load carry a version and a checksum, so a tampered or foreign creation is refused.
 */
(function (root) {
    'use strict';
    const C = {};
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    const rnd = seed => { let s = (seed >>> 0) || 1; return () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296; };

    C.WORLD = { w: 256, h: 192 };          // DS top screen: the tide pool is exactly one screen
    C.SLOTS = ['move', 'mouth', 'armor', 'sense', 'weapon', 'decor'];
    C.PATTERNS = ['plain', 'spots', 'stripes', 'rings'];
    C.PALETTE = [
        { id: 0, name: 'PALE', rgb: [214, 232, 220] },
        { id: 1, name: 'ACID', rgb: [150, 240, 110] },
        { id: 2, name: 'TOXIC', rgb: [222, 236, 90] },
        { id: 3, name: 'BRUISE', rgb: [150, 96, 210] },
        { id: 4, name: 'RUST', rgb: [214, 128, 78] },
        { id: 5, name: 'CYAN', rgb: [96, 216, 226] },
        { id: 6, name: 'INK', rgb: [28, 30, 44] },
        { id: 7, name: 'BLOOD', rgb: [206, 72, 84] }
    ];

    /* The part palette. Every part has a slot, a complexity cost and stat modifiers; nothing is dominant:
     * speed costs armour, armour costs speed, weapons cost complexity you could spend on sensors. */
    C.PARTS = {
        flagellum:   { name: 'FLAGELLUM',    slot: 'move',   cost: 1, stats: { speed: 0.55 } },
        cilia:       { name: 'CILIA',        slot: 'move',   cost: 1, stats: { speed: 0.25, turn: 0.30 } },
        filter:      { name: 'FILTER MOUTH', slot: 'mouth',  cost: 1, stats: { plant: 0.50, reach: 2 } },
        jaw:         { name: 'JAW',          slot: 'mouth',  cost: 2, stats: { meat: 0.50, bite: 1, reach: 2 } },
        shell:       { name: 'SHELL',        slot: 'armor',  cost: 2, stats: { armor: 0.60, speed: -0.20 } },
        spikes:      { name: 'SPIKES',       slot: 'armor',  cost: 2, stats: { thorns: 1 } },
        eyespot:     { name: 'EYESPOT',      slot: 'sense',  cost: 1, stats: { sense: 34 } },
        antenna:     { name: 'ANTENNA',      slot: 'sense',  cost: 1, stats: { sense: 50, turn: 0.15 } },
        toxin:       { name: 'TOXIN GLAND',  slot: 'weapon', cost: 2, stats: { toxin: 1 } },
        shock:       { name: 'ELECTRIC ORGAN', slot: 'weapon', cost: 3, stats: { shock: 1 } },
        frill:       { name: 'FRILL',        slot: 'decor',  cost: 0, stats: {} }
    };
    C.PART_IDS = Object.keys(C.PARTS);
    C.LIMITS = { parts: 8, name: 15, startMutations: 0 };

    C.defaultBuild = () => ({
        name: 'FIRST SPARK',
        parts: [{ id: 'flagellum' }, { id: 'filter' }],
        color: 0, pattern: 0
    });

    /* ---- workshop: validate, normalise, stats ---- */
    C.workshop = {};
    C.workshop.validate = build => {
        const problems = [];
        if (!build || typeof build !== 'object' || Array.isArray(build)) return { ok: false, problems: ['a creation must be an object'], clean: null };
        const name = String(build.name == null ? '' : build.name).trim();
        if (!name) problems.push('the creation needs a name');
        if (name.length > C.LIMITS.name) problems.push('the name is longer than ' + C.LIMITS.name + ' characters');
        if (!Array.isArray(build.parts)) problems.push('parts must be a list');
        const parts = Array.isArray(build.parts) ? build.parts : [];
        if (!parts.length) problems.push('a cell needs at least one part');
        if (parts.length > C.LIMITS.parts) problems.push('a cell takes at most ' + C.LIMITS.parts + ' parts');
        const clean = [];
        for (const p of parts) {
            const id = p && typeof p === 'object' ? p.id : p;
            if (typeof id !== 'string' || !C.PARTS[id]) { problems.push('unknown part "' + id + '"'); continue; }
            clean.push({ id, x: Number.isFinite(+p.x) ? +p.x : 0, y: Number.isFinite(+p.y) ? +p.y : 0 });
        }
        const color = build.color == null ? 0 : build.color, pattern = build.pattern == null ? 0 : build.pattern;
        if (!C.PALETTE.some(c => c.id === color)) problems.push('unknown colour ' + color);
        if (!Number.isInteger(pattern) || pattern < 0 || pattern >= C.PATTERNS.length) problems.push('unknown pattern ' + pattern);
        return { ok: problems.length === 0, problems, clean: problems.length ? null : { name, parts: clean, color, pattern } };
    };
    C.workshop.stats = build => {
        const st = { speed: 0.90, turn: 0.10, sense: 20, armor: 0, thorns: 0, toxin: 0, shock: 0, plant: 0.15, meat: 0.10, bite: 0, reach: 6, complexity: 0, parts: 0 };
        const list = (build && build.parts) || [];
        for (const p of list) {
            const def = C.PARTS[p && typeof p === 'object' ? p.id : p];
            if (!def) continue;
            st.parts++; st.complexity += def.cost;
            for (const [k, v] of Object.entries(def.stats)) st[k] += v;
        }
        st.speed = clamp(st.speed, 0.4, 2.6);
        st.turn = clamp(st.turn, 0.04, 0.9);
        st.sense = clamp(st.sense, 12, 120);
        st.armor = clamp(st.armor, 0, 0.9);
        st.plant = clamp(st.plant, 0.05, 1.2);
        st.meat = clamp(st.meat, 0.05, 1.2);
        st.diet = st.plant > st.meat * 1.25 ? 'plant' : st.meat > st.plant * 1.25 ? 'meat' : 'mixed';
        return st;
    };

    /* ---- creations: a versioned record with a checksum, so a foreign or edited save is refused ---- */
    C.workshop.SAVE_VERSION = 1;
    const fnv = s => { let h = 0x811c9dc5; for (let i = 0; i < s.length; i++) { h ^= s.charCodeAt(i); h = (h * 0x01000193) >>> 0; } return h >>> 0; };
    const canon = b => JSON.stringify({ name: b.name, color: b.color, pattern: b.pattern, parts: (b.parts || []).map(p => [p.id, Math.round(+p.x || 0), Math.round(+p.y || 0)]) });
    C.workshop.save = build => {
        const v = C.workshop.validate(build);
        if (!v.ok) return { ok: false, problems: v.problems, record: null };
        const body = canon(v.clean);
        return { ok: true, problems: [], record: { v: C.workshop.SAVE_VERSION, kind: 'cell', build: v.clean, sum: fnv(body).toString(16) } };
    };
    C.workshop.load = record => {
        if (!record || typeof record !== 'object') return { ok: false, problems: ['not a creation record'], build: null };
        if (record.kind !== 'cell') return { ok: false, problems: ['that is not a cell creation'], build: null };
        if (record.v !== C.workshop.SAVE_VERSION) return { ok: false, problems: ['creation version ' + record.v + ' is not ' + C.workshop.SAVE_VERSION + ' (rebuild it)'], build: null };
        const v = C.workshop.validate(record.build);
        if (!v.ok) return { ok: false, problems: v.problems, build: null };
        if (fnv(canon(v.clean)).toString(16) !== record.sum) return { ok: false, problems: ['the creation checksum does not match (it was edited or damaged)'], build: null };
        return { ok: true, problems: [], build: v.clean };
    };
    /* a short, human-typeable creation code (name colour pattern parts) for sharing on a flashcart forum */
    C.workshop.toCode = build => {
        const v = C.workshop.validate(build); if (!v.ok) return null;
        const b = v.clean;
        return [b.name.replace(/\s+/g, '_'), b.color, b.pattern, b.parts.map(p => p.id).join('+')].join('~');
    };
    C.workshop.fromCode = code => {
        const s = String(code || '').split('~');
        if (s.length !== 4) return { ok: false, problems: ['a creation code has four fields'], build: null };
        const build = { name: s[0].replace(/_/g, ' '), color: +s[1], pattern: +s[2], parts: s[3] ? s[3].split('+').map(id => ({ id })) : [] };
        const v = C.workshop.validate(build);
        return v.ok ? { ok: true, problems: [], build: v.clean } : { ok: false, problems: v.problems, build: null };
    };

    /* ---- the tide pool ---- */
    C.DEFAULTS = { goal: 24, canEvolveAt: 12, plants: 14, prey: 5, predators: 3, energyDrain: 0.055, health: 100, seed: 7 };

    C.create = (cfg, opt) => {
        cfg = Object.assign({}, C.DEFAULTS, cfg || {});
        const w = C.WORLD.w, h = C.WORLD.h, r = rnd((opt && opt.seed) || cfg.seed);
        const build = (C.workshop.validate(cfg.build || C.defaultBuild()).clean) || C.workshop.validate(C.defaultBuild()).clean;
        const st = C.workshop.stats(build);
        const s = {
            status: 'play', t: 0, px: w / 2, py: h / 2, vx: 0, vy: 0,
            health: cfg.health, energy: 100, growth: 0, mutations: cfg.startMutations || 0,
            plant: 0, meat: 0, eaten: { plant: 0, prey: 0 }, hurt: 0, kills: 0,
            build, stats: st, paused: false, mode: 'play',
            food: [], prey: [], predators: [], nest: { x: w / 2, y: h - 26 },
            goal: cfg.goal, canEvolveAt: cfg.canEvolveAt, last: '', lastT: 0,
            diet: st.diet, seeds: { plants: cfg.plants, prey: cfg.prey, predators: cfg.predators, drain: cfg.energyDrain }
        };
        const spot = (pad) => ({ x: pad + r() * (w - pad * 2), y: pad + r() * (h - pad * 2) });
        for (let i = 0; i < cfg.plants; i++) { const p = spot(14); s.food.push({ x: p.x, y: p.y, r: 3 + Math.floor(r() * 2), on: 1, kind: 'plant' }); }
        for (let i = 0; i < cfg.prey; i++) { const p = spot(20); s.prey.push({ x: p.x, y: p.y, vx: 0, vy: 0, r: 4, hp: 2, on: 1 }); }
        for (let i = 0; i < cfg.predators; i++) { const p = spot(30); s.predators.push({ x: p.x, y: p.y, r: 8, hp: 3, cd: 60, on: 1, stun: 0 }); }

        const radius = () => clamp(4 + Math.sqrt(s.growth) * 1.1, 4, 10);
        const say = (m) => { s.last = m; s.lastT = 90; };
        const move = (input) => {
            const tx = Number.isFinite(+input.tx) ? +input.tx : s.px, ty = Number.isFinite(+input.ty) ? +input.ty : s.py;
            let dx = 0, dy = 0;
            if (input.down) { dx = tx - s.px; dy = ty - s.py; const d = Math.hypot(dx, dy) || 1; dx /= d; dy /= d; }
            const acc = 0.045 + st.turn * 0.12;
            s.vx += dx * acc; s.vy += dy * acc;
            s.vx *= 0.94; s.vy *= 0.94;
            const sp = Math.hypot(s.vx, s.vy), cap = st.speed;
            if (sp > cap) { s.vx *= cap / sp; s.vy *= cap / sp; }
            s.px = clamp(s.px + s.vx, 8, w - 8); s.py = clamp(s.py + s.vy, 8, h - 8);
        };
        const eatPlant = () => {
            for (const f of s.food) {
                if (!f.on) continue;
                if (Math.hypot(f.x - s.px, f.y - s.py) < radius() + f.r + st.reach * 0.4) {
                    f.on = 0; s.eaten.plant++; s.plant++;
                    s.energy = clamp(s.energy + 12 * st.plant + 4, 0, 100);
                    s.growth += 1.1 + st.plant; s.mutations += 1;
                    say('ATE ' + (f.kind === 'plant' ? 'ALGAE' : 'REMAINS'));
                }
            }
        };
        const hunt = (input) => {
            for (const p of s.prey) {
                if (!p.on) continue;
                const d = Math.hypot(p.x - s.px, p.y - s.py);
                if (d < 48) { const a = Math.atan2(s.py - p.y, s.px - p.x); p.vx -= Math.cos(a) * 0.10 * (st.meat + 0.2); p.vy -= Math.sin(a) * 0.10 * (st.meat + 0.2); }
                if (input.b && d < radius() + p.r + 4 && st.bite > 0) { p.hp -= 1 + st.bite; s.energy = clamp(s.energy + 2, 0, 100); if (p.hp <= 0) { p.on = 0; s.eaten.prey++; s.meat++; s.energy = clamp(s.energy + 16 * st.meat + 6, 0, 100); s.growth += 2.4 + st.meat * 2; s.mutations += 6; say('HUNTED'); } }
                p.vx *= 0.9; p.vy *= 0.9; p.x = clamp(p.x + p.vx, 10, w - 10); p.y = clamp(p.y + p.vy, 10, h - 10);
            }
        };
        const sting = (input) => {
            if (!input.b) return;
            const weapon = st.toxin ? 'toxin' : st.shock ? 'shock' : null;
            if (!weapon || s.t % (st.toxin ? 90 : 150) !== 0) return;
            let best = null, bd = st.toxin ? 34 : 52;
            for (const p of s.predators) { if (!p.on) continue; const d = Math.hypot(p.x - s.px, p.y - s.py); if (d < bd) { bd = d; best = p; } }
            if (!best) return;
            best.hp -= st.shock ? 3 : 2;
            if (best.hp <= 0) { best.on = 0; s.kills++; s.mutations += 4; say(weapon === 'toxin' ? 'POISONED ONE' : 'SHOCKED ONE'); }
            else { best.stun = 45; say(weapon === 'toxin' ? 'TOXIN HIT' : 'SHOCK HIT'); }
        };
        const predators = () => {
            for (const p of s.predators) {
                if (!p.on) continue;
                if (p.stun > 0) { p.stun--; continue; }
                const d = Math.hypot(s.px - p.x, s.py - p.y);
                if (d < 130) { const a = Math.atan2(s.py - p.y, s.px - p.x), sp = 0.42 + (s.predators.length ? 0 : 0); p.x += Math.cos(a) * sp; p.y += Math.sin(a) * sp; }
                if (p.cd > 0) p.cd--;
                if (d < p.r + radius() + 2 && p.cd === 0) {
                    p.cd = 45;
                    const dmg = Math.max(2, Math.round(16 * (1 - st.armor)));
                    s.health -= dmg; s.hurt = 20;
                    if (st.thorns) { p.hp -= 1; if (p.hp <= 0) { p.on = 0; s.kills++; s.mutations += 3; say('SPIKED ONE'); } }
                    if (s.health <= 0) { s.health = 0; s.status = 'lose'; say('CONSUMED'); }
                }
            }
        };
        return {
            s, cfg,
            step(input) {
                input = input || {};
                if (s.status !== 'play' || s.paused) return s;
                s.t++; if (s.lastT > 0) s.lastT--; if (s.hurt > 0) s.hurt--;
                move(input); eatPlant(); hunt(input); sting(input); predators();
                const effort = Math.hypot(s.vx, s.vy);
                s.energy -= cfg.energyDrain + effort * 0.02;
                if (s.energy <= 0) { s.energy = 0; s.health -= 0.35; if (s.health <= 0) { s.health = 0; s.status = 'lose'; say('STARVED'); } }
                if (s.t % 300 === 0) for (const f of s.food) if (!f.on) { const x = 14 + ((s.t * 37) % (w - 28)), y = 14 + ((s.t * 53) % (h - 28)); f.x = x; f.y = y; f.on = 1; break; }
                if (s.mutations >= s.goal) { s.status = 'clear'; say('THE FIRST SPARK'); }
                return s;
            },
            /* the workshop pauses the pool; closing it with a new creation applies the new stats at once */
            openWorkshop() { s.paused = true; s.mode = 'workshop'; return s; },
            closeWorkshop(newBuild) {
                if (newBuild) {
                    const v = C.workshop.validate(newBuild);
                    if (!v.ok) return { ok: false, problems: v.problems, s };
                    s.build = v.clean; s.stats = C.workshop.stats(v.clean); s.diet = s.stats.diet;
                }
                s.paused = false; s.mode = 'play'; return { ok: true, problems: [], s };
            },
            /* mid-run snapshot: everything a save needs, no functions */
            snapshot() { return { status: s.status, t: s.t, px: s.px, py: s.py, health: s.health, energy: s.energy, growth: s.growth, mutations: s.mutations, build: s.build, eaten: s.eaten }; }
        };
    };

    /* ---- the CELL section the DS engine reads (engine/godsim/source/main.c -> cell_unpack) ----
     * 48 bytes: version, parts, colour, pattern, goal, canEvolveAt, plants, prey, predators, drain,
     * 8 part ids, 15-byte name. The C test holds the same bytes, so the two layouts cannot drift apart. */
    C.SECTION = { id: 'CELL', size: 48, version: 1 };
    C.pack = (cfg, build) => {
        cfg = Object.assign({}, C.DEFAULTS, cfg || {});
        const v = C.workshop.validate(build || cfg.build || C.defaultBuild());
        if (!v.ok) throw new Error('The cell data is not valid: ' + v.problems[0]);
        const b = v.clean, out = new Uint8Array(C.SECTION.size);
        out[0] = C.SECTION.version; out[1] = b.parts.length; out[2] = b.color; out[3] = b.pattern;
        const goal = Math.max(0, Math.min(65535, Math.round(+cfg.goal || 0)));
        const evo = Math.max(0, Math.min(65535, Math.round(+cfg.canEvolveAt || 0)));
        out[4] = goal & 255; out[5] = goal >> 8; out[6] = evo & 255; out[7] = evo >> 8;
        out[8] = Math.max(0, Math.min(255, +cfg.plants | 0));
        out[9] = Math.max(0, Math.min(255, +cfg.prey | 0));
        out[10] = Math.max(0, Math.min(255, +cfg.predators | 0));
        out[11] = Math.max(0, Math.min(255, Math.round((+cfg.energyDrain || 0) * 100)));
        b.parts.forEach((p, i) => { out[12 + i] = C.PART_IDS.indexOf(p.id); });
        for (let i = 0; i < 15; i++) out[20 + i] = i < b.name.length ? b.name.charCodeAt(i) : 0;
        return out;
    };
    /* the DS campaign block: one CELL section in an NRGDATA1 block, the same shape nrgodsim GSDT uses */
    C.build = P => {
        const cfg = Object.assign({}, C.DEFAULTS, (P && P.cell) || {});
        const sec = C.pack(cfg, cfg.build);
        const warn = [];
        const st = C.workshop.stats(cfg.build || C.defaultBuild());
        if (st.complexity > 8) warn.push('A complexity of ' + st.complexity + ' is a lot for one cell; the first pool is meant to be simple.');
        if (st.diet === 'mixed') warn.push('A mixed diet is the hardest build to feed; it is allowed, just slower.');
        const hdr = 20 + 12, off = (hdr + 15) & ~15, total = (off + sec.length + 15) & ~15;
        const blk = new Uint8Array(total), v = new DataView(blk.buffer);
        blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0);
        v.setUint32(12, blk.length, true); v.setUint32(16, 1, true);
        blk.set([...'CELL'].map(c => c.charCodeAt(0)), 20);
        v.setUint32(24, off, true); v.setUint32(28, sec.length, true);
        blk.set(sec, off);
        return { block: blk, warnings: warn, stats: { stage: 'I', name: 'CELL', parts: st.parts, complexity: st.complexity, diet: st.diet, goal: cfg.goal, bytes: sec.length } };
    };

    /* restore a snapshot into a fresh game (the pool regenerates from the same seed, so it is deterministic) */
    C.restore = (cfg, snap) => {
        const g = C.create(cfg, { seed: (cfg && cfg.seed) || 7 });
        if (!snap || typeof snap !== 'object') return g;
        const v = C.workshop.validate(snap.build);
        if (v.ok) { g.s.build = v.clean; g.s.stats = C.workshop.stats(v.clean); }
        for (const k of ['status', 't', 'px', 'py', 'health', 'energy', 'growth', 'mutations', 'eaten']) if (snap[k] !== undefined) g.s[k] = snap[k];
        return g;
    };

    if (typeof module !== 'undefined') module.exports = C; else root.NRCell = C;
})(typeof window !== 'undefined' ? window : globalThis);
