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

    /* ---- the three ways to start a life ----
     * cell: the tide pool. humanoid: a sperm race, a womb and then the creature stage. nudibranch: a reef
     * where every meal is a body plan, from photosynthesis to a starfish's regeneration. */
    C.MODES = {
        cell: { id: 'cell', name: 'CELL', short: 'Tide pool', phases: ['cell'], desc: 'Swim, eat, grow and rebuild a cell.' },
        humanoid: { id: 'humanoid', name: 'HUMANOID', short: 'Sperm to creature', phases: ['sperm', 'womb', 'creature'], desc: 'Absorb rival sperm, reach the egg, grow in the womb, then walk out into the creature stage.' },
        nudibranch: { id: 'nudibranch', name: 'NUDIBRANCH', short: 'Eat to evolve', phases: ['reef'], desc: 'Eat plants for photosynthesis and animals for their bodies: starfish regeneration, crab armour, giant size.' }
    };
    C.MODE_IDS = Object.keys(C.MODES);
    C.mode = m => C.MODES[m] ? m : 'cell';

    /* Every ability is a body plan stolen from a meal. Stats are added on top of the workshop build. */
    C.ABILITIES = {
        photosynthesis: { name: 'PHOTOSYNTHESIS', stats: { plant: 0.20 }, energy: 0.06, desc: 'Sunlight feeds you while you swim.' },
        fast: { name: 'SWIFT FIN', stats: { speed: 0.24 }, desc: 'A fish fin: faster swimming.' },
        armour: { name: 'CRAB SHELL', stats: { armor: 0.18 }, desc: 'A crab shell: bites hurt less.' },
        thorns: { name: 'URCHIN SPINES', stats: { thorns: 1 }, desc: 'Spines punish anything that bites you.' },
        shock: { name: 'JELLY STING', stats: { shock: 1 }, desc: 'A jellyfish sting: shock nearby predators.' },
        regenerate: { name: 'STARFISH REGENERATION', regen: 0.07, desc: 'A starfish arm: health comes back over time.' },
        giant: { name: 'GIANT BODY', size: 0.65, desc: 'A giant meal: grow far beyond your starting size.' },
        sense: { name: 'SENSE ORGANS', stats: { sense: 8 }, desc: 'Rival sperm cannot hide from you.' },
        enzyme: { name: 'ENZYME COAT', stats: { reach: 3, speed: 0.06 }, desc: 'Digest and absorb from further away.' },
        hardy: { name: 'HARDY MEMBRANE', stats: { armor: 0.06 }, desc: 'A tougher membrane.' }
    };
    C.SPERM_TYPES = [
        { kind: 'fast', ability: 'fast', name: 'FAST SPERM', color: 'RUST' },
        { kind: 'enzyme', ability: 'enzyme', name: 'ENZYME SPERM', color: 'ACID' },
        { kind: 'armour', ability: 'hardy', name: 'HARDY SPERM', color: 'INK' },
        { kind: 'sense', ability: 'sense', name: 'SENSE SPERM', color: 'CYAN' },
        { kind: 'giant', ability: 'giant', name: 'BIG SPERM', color: 'BRUISE' }
    ];
    C.PREY_TYPES = [
        { kind: 'fish', ability: 'fast', name: 'FISH' },
        { kind: 'crab', ability: 'armour', name: 'CRAB' },
        { kind: 'starfish', ability: 'regenerate', name: 'STARFISH' },
        { kind: 'giant', ability: 'giant', name: 'GIANT CREATURE' },
        { kind: 'urchin', ability: 'thorns', name: 'URCHIN' },
        { kind: 'jelly', ability: 'shock', name: 'JELLYFISH' }
    ];
    C.preyType = (kind, i) => {
        const k = String(kind || '').toLowerCase(), alias = { jellyfish: 'jelly', fish: 'fish', starfish: 'starfish' }[k] || k;
        return C.PREY_TYPES.find(p => p.kind === alias) || C.PREY_TYPES[(i || 0) % C.PREY_TYPES.length];
    };

    C.defaultBuild = (mode) => {
        const m = C.mode(mode);
        if (m === 'humanoid') return { name: 'HUMAN SPERM', parts: [{ id: 'flagellum' }, { id: 'filter' }], color: 0, pattern: 0 };
        if (m === 'nudibranch') return { name: 'NUDIBRANCH', parts: [{ id: 'flagellum' }, { id: 'filter' }, { id: 'jaw' }, { id: 'frill' }], color: 5, pattern: 1 };
        return { name: 'FIRST SPARK', parts: [{ id: 'flagellum' }, { id: 'filter' }], color: 0, pattern: 0 };
    };

    /* Apply the bodies a nudibranch (or a sperm) has absorbed. A copy, so the workshop build is never changed. */
    C.applyAbilities = (stats, abilities) => {
        const st = Object.assign({}, stats);
        for (const [id, n] of Object.entries(abilities || {})) {
            const a = C.ABILITIES[id];
            if (!a || !n) continue;
            for (const [k, v] of Object.entries(a.stats || {})) st[k] = (st[k] || 0) + v * n;
        }
        st.speed = clamp(st.speed, 0.4, 4.0);
        st.turn = clamp(st.turn, 0.04, 0.9);
        st.sense = clamp(st.sense, 12, 160);
        st.armor = clamp(st.armor, 0, 0.9);
        st.plant = clamp(st.plant, 0.05, 1.6);
        st.meat = clamp(st.meat, 0.05, 1.6);
        st.diet = st.plant > st.meat * 1.25 ? 'plant' : st.meat > st.plant * 1.25 ? 'meat' : 'mixed';
        return st;
    };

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
        const mode = C.mode(cfg.mode);
        const w = C.WORLD.w, h = C.WORLD.h, r = rnd((opt && opt.seed) || cfg.seed);
        const fallback = C.defaultBuild(mode);
        const build = (C.workshop.validate(cfg.build || fallback).clean) || C.workshop.validate(fallback).clean;
        const st = C.workshop.stats(build);
        const s = {
            status: 'play', t: 0, px: w / 2, py: h / 2, vx: 0, vy: 0,
            health: cfg.health, energy: 100, growth: 0, mutations: cfg.startMutations || 0,
            plant: 0, meat: 0, eaten: { plant: 0, prey: 0 }, hurt: 0, kills: 0,
            build, stats: st, paused: false, mode, phase: mode === 'humanoid' ? 'sperm' : mode === 'nudibranch' ? 'reef' : 'cell',
            food: [], prey: [], predators: [], nest: { x: w / 2, y: h - 26 },
            goal: cfg.goal, canEvolveAt: cfg.canEvolveAt, last: '', lastT: 0,
            target: null, abilities: {}, traits: [], size: 1, absorbed: 0, devoured: {},
            egg: null, rivals: [], womb: null, creature: null, world: null,
            diet: st.diet, seeds: { plants: cfg.plants, prey: cfg.prey, predators: cfg.predators, drain: cfg.energyDrain }
        };
        const spot = (pad) => ({ x: pad + r() * (w - pad * 2), y: pad + r() * (h - pad * 2) });
        for (let i = 0; i < cfg.plants; i++) { const p = spot(14); s.food.push({ x: p.x, y: p.y, r: 3 + Math.floor(r() * 2), on: 1, kind: 'plant' }); }
        for (let i = 0; i < cfg.prey; i++) { const p = spot(20); const kind = C.preyType(null, i); s.prey.push({ x: p.x, y: p.y, vx: 0, vy: 0, r: 4, hp: 2, on: 1, kind: kind.kind, name: kind.name }); }
        for (let i = 0; i < cfg.predators; i++) { const p = spot(30); s.predators.push({ x: p.x, y: p.y, r: 8, hp: 3, cd: 60, on: 1, stun: 0 }); }
        if (mode === 'humanoid') {
            s.food = []; s.prey = []; s.predators = []; s.egg = { x: w - 30, y: h / 2, r: 16 };
            for (let i = 0; i < 10; i++) {
                const kind = C.SPERM_TYPES[i % C.SPERM_TYPES.length], p = spot(18);
                s.rivals.push({ x: p.x, y: p.y, vx: 0, vy: 0, r: 4, on: 1, kind: kind.kind, ability: kind.ability, name: kind.name, color: kind.color });
            }
        }
        if (mode === 'nudibranch') {
            s.phase = 'reef'; s.abilities = {}; s.devoured = {}; s.size = 1;
        }

        const radius = () => clamp((4 + Math.sqrt(s.growth) * 1.1) * (s.size || 1), 4, mode === 'nudibranch' ? 26 : 14);
        const say = (m) => { s.last = m; s.lastT = 90; };
        const recalc = () => { s.stats = C.applyAbilities(C.workshop.stats(s.build), s.abilities); s.diet = s.stats.diet; };
        const move = (input) => {
            let tx = Number.isFinite(+input.tx) ? +input.tx : s.px, ty = Number.isFinite(+input.ty) ? +input.ty : s.py, go = false;
            if (s.target) {
                tx = s.target.x; ty = s.target.y; go = true;
                if (Math.hypot(tx - s.px, ty - s.py) < 3) { s.target = null; go = false; }
            } else if (input.down) go = true;
            let dx = 0, dy = 0;
            if (go) { dx = tx - s.px; dy = ty - s.py; const d = Math.hypot(dx, dy) || 1; dx /= d; dy /= d; }
            const acc = 0.045 + s.stats.turn * 0.12;
            s.vx += dx * acc; s.vy += dy * acc;
            s.vx *= 0.94; s.vy *= 0.94;
            const sp = Math.hypot(s.vx, s.vy), cap = s.stats.speed;
            if (sp > cap) { s.vx *= cap / sp; s.vy *= cap / sp; }
            const bw = s.world ? s.world.w : w, bh = s.world ? s.world.h : h;
            s.px = clamp(s.px + s.vx, 8, bw - 8); s.py = clamp(s.py + s.vy, 8, bh - 8);
        };
        const setTarget = (x, y) => {
            const bw = s.world ? s.world.w : w, bh = s.world ? s.world.h : h;
            s.target = { x: clamp(+x || bw / 2, 8, bw - 8), y: clamp(+y || bh / 2, 8, bh - 8) };
            return s.target;
        };
        /* ---- absorbed bodies. A nudibranch keeps every body plan it eats; a sperm keeps every rival it absorbs. ---- */
        const gainAbility = id => {
            if (!C.ABILITIES[id]) return;
            s.abilities[id] = (s.abilities[id] || 0) + 1;
            recalc();
        };
        const devour = p => {
            const def = C.preyType(p.kind, 0), a = C.ABILITIES[def.ability] || {};
            s.devoured[def.kind] = (s.devoured[def.kind] || 0) + 1;
            if (a.size) s.size = Math.min(2.5, s.size + a.size);
            gainAbility(def.ability);
            say('ATE ' + def.name + ' - ' + (a.name || 'NEW BODY'));
        };
        const absorb = r => {
            if (!r || !r.on) return;
            r.on = 0; s.absorbed++;
            if (r.name && s.traits.indexOf(r.name) < 0) s.traits.push(r.name);
            const a = C.ABILITIES[r.ability] || {};
            if (a.size) s.size = Math.min(2.5, s.size + a.size);
            gainAbility(r.ability);
            say('ABSORBED ' + r.name + ' - ' + (a.name || 'ABILITY'));
        };
        const beginWomb = () => {
            if (s.phase !== 'sperm') return;
            s.phase = 'womb'; s.px = w / 2; s.py = h / 2; s.vx = s.vy = 0; s.target = null;
            s.food = []; s.prey = []; s.predators = [];
            s.womb = { t: 0, goal: 5, eaten: 0, food: [] };
            for (let i = 0; i < 8; i++) { const p = spot(20); s.womb.food.push({ x: p.x, y: p.y, r: 4, on: 1 }); }
            say('EGG REACHED - WOMB STAGE');
        };
        const beginCreature = () => {
            s.phase = 'creature'; s.world = { w: 384, h: 288 };
            s.px = 192; s.py = 240; s.vx = s.vy = 0; s.target = null;
            s.energy = 100; s.health = 100;
            s.creature = { t: 0, goal: 6, eaten: 0, props: [], food: [] };
            for (let i = 0; i < 22; i++) s.creature.props.push({ x: 18 + r() * 348, y: 18 + r() * 252, r: 4 + Math.floor(r() * 5), kind: ['tree', 'rock', 'bush'][i % 3] });
            for (let i = 0; i < 12; i++) s.creature.food.push({ x: 18 + r() * 348, y: 18 + r() * 252, r: 4, on: 1, kind: i % 3 === 0 ? 'meat' : 'fruit' });
            say('BORN - CREATURE STAGE');
        };
        const stepSperm = input => {
            move(input);
            for (let i = 0; i < s.rivals.length; i++) {
                const q = s.rivals[i];
                if (!q.on) continue;
                const a = Math.atan2(s.egg.y - q.y, s.egg.x - q.x);
                q.x = clamp(q.x + Math.cos(a) * 0.22 + Math.sin((s.t + i * 31) / 18) * 0.08, 8, w - 8);
                q.y = clamp(q.y + Math.sin(a) * 0.22 + Math.cos((s.t + i * 23) / 21) * 0.08, 8, h - 8);
                if (Math.hypot(q.x - s.px, q.y - s.py) < radius() + q.r + 2) absorb(q);
            }
            if (Math.hypot(s.egg.x - s.px, s.egg.y - s.py) < s.egg.r + radius()) beginWomb();
        };
        const stepWomb = input => {
            move(input); s.womb.t++;
            for (const f of s.womb.food) if (f.on && Math.hypot(f.x - s.px, f.y - s.py) < radius() + f.r + 2) {
                f.on = 0; s.womb.eaten++; s.growth += 1.4; s.mutations += 1; s.energy = clamp(s.energy + 8, 0, 100);
                say('WOMB NUTRIENT ' + s.womb.eaten + '/' + s.womb.goal);
            }
            if (s.womb.eaten >= s.womb.goal) beginCreature();
        };
        const stepCreature = input => {
            move(input); s.creature.t++;
            for (const f of s.creature.food) if (f.on && Math.hypot(f.x - s.px, f.y - s.py) < radius() + f.r + 3) {
                f.on = 0; s.creature.eaten++; s.growth += 1.5; s.mutations += 2; s.energy = clamp(s.energy + 10, 0, 100);
                say('ATE ' + (f.kind === 'meat' ? 'A CREATURE' : 'A FRUIT'));
            }
        };
        const eatPlant = () => {
            const st = s.stats;
            for (const f of s.food) {
                if (!f.on) continue;
                if (Math.hypot(f.x - s.px, f.y - s.py) < radius() + f.r + st.reach * 0.4) {
                    f.on = 0; s.eaten.plant++; s.plant++;
                    s.energy = clamp(s.energy + 12 * st.plant + 4, 0, 100);
                    s.growth += 1.1 + st.plant; s.mutations += 1;
                    if (s.mode === 'nudibranch') { gainAbility('photosynthesis'); say('ATE PLANT - PHOTOSYNTHESIS'); }
                    else say('ATE ' + (f.kind === 'plant' ? 'ALGAE' : 'REMAINS'));
                }
            }
        };
        const hunt = (input) => {
            const st = s.stats;
            for (const p of s.prey) {
                if (!p.on) continue;
                const d = Math.hypot(p.x - s.px, p.y - s.py);
                if (d < 48) { const a = Math.atan2(s.py - p.y, s.px - p.x); p.vx -= Math.cos(a) * 0.10 * (st.meat + 0.2); p.vy -= Math.sin(a) * 0.10 * (st.meat + 0.2); }
                if (input.b && d < radius() + p.r + 4 && st.bite > 0) { p.hp -= 1 + st.bite; s.energy = clamp(s.energy + 2, 0, 100); if (p.hp <= 0) { p.on = 0; s.eaten.prey++; s.meat++; s.energy = clamp(s.energy + 16 * st.meat + 6, 0, 100); s.growth += 2.4 + st.meat * 2; s.mutations += 6; if (s.mode === 'nudibranch') devour(p); else say('HUNTED'); } }
                p.vx *= 0.9; p.vy *= 0.9; p.x = clamp(p.x + p.vx, 10, w - 10); p.y = clamp(p.y + p.vy, 10, h - 10);
            }
        };
        const sting = (input) => {
            const st = s.stats;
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
            const st = s.stats;
            for (const p of s.predators) {
                if (!p.on) continue;
                if (p.stun > 0) { p.stun--; continue; }
                const d = Math.hypot(s.px - p.x, s.py - p.y);
                if (d < 130) { const a = Math.atan2(s.py - p.y, s.px - p.x), sp = 0.42; p.x += Math.cos(a) * sp; p.y += Math.sin(a) * sp; }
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
                if (s.mode === 'humanoid') {
                    if (s.phase === 'sperm') stepSperm(input);
                    else if (s.phase === 'womb') stepWomb(input);
                    else if (s.phase === 'creature') stepCreature(input);
                    return s;
                }
                move(input); eatPlant(); hunt(input); sting(input); predators();
                if (s.mode === 'nudibranch') {
                    if (s.abilities.photosynthesis) s.energy = clamp(s.energy + 0.06 * s.abilities.photosynthesis, 0, 100);
                    if (s.abilities.regenerate) s.health = clamp(s.health + 0.07 * s.abilities.regenerate, 0, 100);
                }
                const effort = Math.hypot(s.vx, s.vy);
                s.energy -= cfg.energyDrain + effort * 0.02;
                if (s.energy <= 0) { s.energy = 0; s.health -= 0.35; if (s.health <= 0) { s.health = 0; s.status = 'lose'; say('STARVED'); } }
                if (s.t % 300 === 0) for (const f of s.food) if (!f.on) { const x = 14 + ((s.t * 37) % (w - 28)), y = 14 + ((s.t * 53) % (h - 28)); f.x = x; f.y = y; f.on = 1; break; }
                if (s.mutations >= s.goal) { s.status = 'clear'; say('THE FIRST SPARK'); }
                return s;
            },
            /* the workshop pauses the pool; closing it with a new creation applies the new stats at once */
            openWorkshop() { s.paused = true; s.workshop = true; return s; },
            closeWorkshop(newBuild) {
                if (newBuild) {
                    const v = C.workshop.validate(newBuild);
                    if (!v.ok) return { ok: false, problems: v.problems, s };
                    s.build = v.clean; recalc(); s.stats = C.applyAbilities(C.workshop.stats(v.clean), s.abilities); s.diet = s.stats.diet;
                }
                s.paused = false; s.workshop = false; return { ok: true, problems: [], s };
            },
            setTarget(x, y) { return setTarget(x, y); },
            moveToMap(x, y) { return setTarget(x, y); },
            /* mid-run snapshot: everything a save needs, no functions */
            snapshot() { return { status: s.status, t: s.t, px: s.px, py: s.py, health: s.health, energy: s.energy, growth: s.growth, mutations: s.mutations, build: s.build, eaten: s.eaten, mode: s.mode, phase: s.phase, abilities: s.abilities, size: s.size, absorbed: s.absorbed, traits: s.traits, devoured: s.devoured, target: s.target, egg: s.egg, rivals: s.rivals, womb: s.womb, creature: s.creature, world: s.world }; }
        };
    };

    /* ---- the CELL section the DS engine reads (engine/godsim/source/main.c -> cell_unpack) ----
     * 48 bytes: version, parts, colour, pattern, goal, canEvolveAt, plants, prey, predators, drain,
     * 8 part ids, 15-byte name, then the mode in the first unused byte after the name. The C test holds the
     * same bytes, so the two layouts cannot drift apart. Mode 0 is the original tide pool, so old CELL data
     * still loads. */
    C.SECTION = { id: 'CELL', size: 48, version: 1 };
    C.pack = (cfg, build) => {
        cfg = Object.assign({}, C.DEFAULTS, cfg || {});
        const v = C.workshop.validate(build || cfg.build || C.defaultBuild(cfg.mode));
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
        out[35] = Math.max(0, C.MODE_IDS.indexOf(C.mode(cfg.mode)));
        return out;
    };

    /* ---- Stage I campaign data (the CLVL section; engine/godsim/source/cellcamp.h is the same table) ----
     * Six levels: goal as a percent of the CELL goal, counts, hazards, colours, positions and story lines. Level 1 takes its plant and
     * prey counts from the CELL section, the last level is always the boss. The DS engine clamps whatever it reads. */
    C.CAMPAIGN = [{"name":"TIDE POOL","gm":200,"plants":14,"prey":5,"preds":1,"phpt":2,"cur":0,"nvent":0,"nkelp":0,"boss":0,"bgA":[2,8,16],"bgB":[1,4,10],"vx":[0,0,0,0],"vy":[0,0,0,0],"kx":[0,0,0,0],"ky":[0,0,0,0],"intro":["LEVEL 1  THE TIDE POOL","","A WARM POOL ON A YOUNG EARTH.","EAT ALGAE. HUNT THE DRIFTERS.","TOUCH TO SWIM. B TO STING.","START OPENS THE WORKSHOP."],"outro":["THE POOL HOLDS YOUR KIND NOW.","BUT THE TIDE IS RISING AND","SOMETHING HUNGRY CAME WITH IT.","","NEW PARTS: SHELL, EYESPOT"]},{"name":"REEF SHALLOWS","gm":260,"plants":14,"prey":6,"preds":2,"phpt":3,"cur":1,"nvent":0,"nkelp":0,"boss":0,"bgA":[2,12,17],"bgB":[1,6,12],"vx":[0,0,0,0],"vy":[0,0,0,0],"kx":[0,0,0,0],"ky":[0,0,0,0],"intro":["LEVEL 2  REEF SHALLOWS","","THE TIDE CARRIED YOU OUT TO","THE REEF. CURRENTS PUSH YOU","SIDEWAYS AND HUNTERS PATROL.","A SHELL BLUNTS THEIR BITE."],"outro":["YOU OUTLASTED THE PATROLS.","BEYOND THE REEF THE KELP","GROWS TALL AND DARK.","","NEW PARTS: ANTENNA, SPIKES"]},{"name":"KELP FOREST","gm":320,"plants":16,"prey":7,"preds":3,"phpt":3,"cur":1,"nvent":0,"nkelp":4,"boss":0,"bgA":[3,13,9],"bgB":[1,7,6],"vx":[0,0,0,0],"vy":[0,0,0,0],"kx":[50,120,190,215],"ky":[80,140,60,120],"intro":["LEVEL 3  KELP FOREST","","HIDE IN THE KELP AND HUNTERS","LOSE YOUR SCENT. WAIT FOR","THEM TO DRIFT AWAY, THEN","STRIKE FIRST."],"outro":["THE KELP KEEPS YOUR SECRET.","NOW THE FLOOR DROPS AWAY","INTO THE OPEN SEA.","","NEW PART: TOXIN"]},{"name":"OPEN SEA","gm":380,"plants":12,"prey":6,"preds":4,"phpt":4,"cur":2,"nvent":0,"nkelp":0,"boss":0,"bgA":[1,6,18],"bgB":[0,2,9],"vx":[0,0,0,0],"vy":[0,0,0,0],"kx":[0,0,0,0],"ky":[0,0,0,0],"intro":["LEVEL 4  THE OPEN SEA","","NOWHERE TO HIDE. STRONG","CURRENTS AND FOUR HUNTERS.","TOXIN LETS YOU FIGHT BACK","FROM A DISTANCE."],"outro":["YOU RULE THE OPEN WATER.","BUT HEAT SHIMMERS FAR BELOW.","SOMETHING BURNS IN THE DARK.","","NEW PART: SHOCK"]},{"name":"DEEP VENTS","gm":440,"plants":12,"prey":5,"preds":3,"phpt":4,"cur":0,"nvent":4,"nkelp":0,"boss":0,"bgA":[6,2,3],"bgB":[3,1,2],"vx":[40,120,200,120],"vy":[70,120,80,150],"kx":[0,0,0,0],"ky":[0,0,0,0],"intro":["LEVEL 5  DEEP VENTS","","HOT TOXIC PLUMES POUR FROM","THE SEABED. THEY BURN, BUT","ALGAE GROWS THICK AROUND","THEM. STAY OUT OF THE RED."],"outro":["YOU LIVE WHERE NOTHING SHOULD.","FROM THE ABYSS COMES A","HUGE SHADOW. THE LEVIATHAN","HAS WOKEN.","","BUILD A WEAPON FIRST."]},{"name":"THE ABYSS","gm":0,"plants":10,"prey":4,"preds":2,"phpt":3,"cur":0,"nvent":2,"nkelp":0,"boss":1,"bgA":[1,1,6],"bgB":[0,0,2],"vx":[70,190,0,0],"vy":[80,140,0,0],"kx":[0,0,0,0],"ky":[0,0,0,0],"intro":["LEVEL 6  THE ABYSS","","THE LEVIATHAN CELL, OLD GIANT","OF THE DEEP. IT HUNTS ALL.","STAY FAR. STING. RETREAT.","TOXIN OR SHOCK IS A MUST."],"outro":[]}];
    C.CAMPAIGN_SECTION = { id: 'CLVL', size: 3076, version: 1, levels: 6, record: 512, lineMax: 30, linesMax: 7 };
    C.campaignValidate = lv => {
        const p = [];
        if (!Array.isArray(lv) || lv.length !== 6) return { ok: false, problems: ['The campaign needs exactly six levels.'] };
        lv.forEach((L, i) => {
            const n = i + 1;
            if (!L || typeof L !== 'object') { p.push('Level ' + n + ' is missing.'); return; }
            if (!String(L.name || '').trim()) p.push('Level ' + n + ' needs a name.');
            if (String(L.name || '').length > 16) p.push('Level ' + n + ' name is longer than 16 characters.');
            for (const k of ['intro', 'outro']) {
                const ls = L[k] || [];
                if (!Array.isArray(ls) || ls.length > 7) p.push('Level ' + n + ' ' + k + ' has more than 7 lines.');
                else ls.forEach(t => { if (String(t).length > 30) p.push('Level ' + n + ' ' + k + ' line "' + String(t).slice(0, 12) + '..." is longer than 30 characters.'); });
            }
            if (i < 5 && !(L.gm > 0)) p.push('Level ' + n + ' needs a goal percent above 0.');
            if ((L.plants | 0) > 24 || (L.prey | 0) > 8 || (L.preds | 0) > 6 || (L.nvent | 0) > 4 || (L.nkelp | 0) > 4) p.push('Level ' + n + ' has more creatures or hazards than the engine can hold (24 algae, 8 prey, 6 hunters, 4 vents, 4 kelp).');
        });
        return { ok: p.length === 0, problems: p };
    };
    C.packCampaign = lv => {
        lv = lv || C.CAMPAIGN;
        const v = C.campaignValidate(lv);
        if (!v.ok) throw new Error(v.problems[0]);
        const out = new Uint8Array(C.CAMPAIGN_SECTION.size); out[0] = 1; out[1] = 6;
        const cl = (x, a, b) => Math.max(a, Math.min(b, x | 0));
        lv.forEach((L, i) => {
            const r = 4 + i * 512, gm = i === 5 ? 0 : cl(L.gm, 1, 2000);
            out[r] = gm & 255; out[r + 1] = gm >> 8; out[r + 2] = cl(L.plants, 0, 24); out[r + 3] = cl(L.prey, 0, 8); out[r + 4] = cl(L.preds, 0, 6);
            out[r + 5] = cl(L.phpt, 1, 20); out[r + 6] = cl(L.cur, 0, 2); out[r + 7] = cl(L.nvent, 0, 4); out[r + 8] = cl(L.nkelp, 0, 4); out[r + 9] = i === 5 ? 1 : 0;
            for (let k = 0; k < 3; k++) { out[r + 10 + k] = cl((L.bgA || [])[k], 0, 28); out[r + 13 + k] = cl((L.bgB || [])[k], 0, 28); }
            for (let k = 0; k < 4; k++) { out[r + 16 + k] = cl((L.vx || [])[k], 0, 255); out[r + 20 + k] = cl((L.vy || [])[k], 0, 191); out[r + 24 + k] = cl((L.kx || [])[k], 0, 255); out[r + 28 + k] = cl((L.ky || [])[k], 0, 191); }
            const nm = String(L.name || '').toUpperCase(); for (let k = 0; k < 16; k++) out[r + 32 + k] = k < nm.length ? nm.charCodeAt(k) & 127 : 0;
            const put = (lines, slot0) => lines.forEach((t, j) => { const s = String(t).toUpperCase(); for (let q = 0; q < s.length && q < 30; q++) out[r + 50 + (slot0 + j) * 31 + q] = s.charCodeAt(q) & 127; });
            const intro = L.intro || [], outro = i === 5 ? [] : (L.outro || []);
            out[r + 48] = intro.length; out[r + 49] = outro.length; put(intro, 0); put(outro, 7);
        });
        return out;
    };

    /* the DS campaign block: one CELL section in an NRGDATA1 block, the same shape nrgodsim GSDT uses */
    C.build = P => {
        const cfg = Object.assign({}, C.DEFAULTS, (P && P.cell) || {});
        const sec = C.pack(cfg, cfg.build);
        const warn = [];
        const st = C.workshop.stats(cfg.build || C.defaultBuild(cfg.mode));
        if (st.complexity > 8) warn.push('A complexity of ' + st.complexity + ' is a lot for one cell; the first pool is meant to be simple.');
        if (st.diet === 'mixed') warn.push('A mixed diet is the hardest build to feed; it is allowed, just slower.');
        const camp = (P && P.cell && P.cell.campaign) ? C.packCampaign(P.cell.campaign) : null, nsec = camp ? 2 : 1;
        const hdr = 20 + 12 * nsec, off = (hdr + 15) & ~15, off2 = (off + sec.length + 15) & ~15, total = ((camp ? off2 + camp.length : off + sec.length) + 15) & ~15;
        const blk = new Uint8Array(total), v = new DataView(blk.buffer);
        blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0);
        v.setUint32(12, blk.length, true); v.setUint32(16, nsec, true);
        blk.set([...'CELL'].map(c => c.charCodeAt(0)), 20);
        v.setUint32(24, off, true); v.setUint32(28, sec.length, true);
        blk.set(sec, off);
        if (camp) { blk.set([...'CLVL'].map(c => c.charCodeAt(0)), 32); v.setUint32(36, off2, true); v.setUint32(40, camp.length, true); blk.set(camp, off2); }
        return { block: blk, warnings: warn, stats: { stage: 'I', name: C.MODES[C.mode(cfg.mode)].name, mode: C.mode(cfg.mode), parts: st.parts, complexity: st.complexity, diet: st.diet, goal: cfg.goal, bytes: sec.length } };
    };

    /* restore a snapshot into a fresh game (the pool regenerates from the same seed, so it is deterministic) */
    C.restore = (cfg, snap) => {
        cfg = Object.assign({}, cfg || {}, snap && snap.mode ? { mode: snap.mode } : {});
        const g = C.create(cfg, { seed: (cfg && cfg.seed) || 7 });
        if (!snap || typeof snap !== 'object') return g;
        const v = C.workshop.validate(snap.build);
        if (v.ok) { g.s.build = v.clean; g.s.stats = C.workshop.stats(v.clean); }
        for (const k of ['status', 't', 'px', 'py', 'health', 'energy', 'growth', 'mutations', 'eaten', 'phase', 'abilities', 'size', 'absorbed', 'traits', 'devoured', 'target', 'egg', 'rivals', 'womb', 'creature', 'world']) if (snap[k] !== undefined) g.s[k] = snap[k];
        g.s.stats = C.applyAbilities(C.workshop.stats(g.s.build), g.s.abilities); g.s.diet = g.s.stats.diet;
        return g;
    };

    if (typeof module !== 'undefined') module.exports = C; else root.NRCell = C;
})(typeof window !== 'undefined' ? window : globalThis);
