/* nralife.js (v1.0) - "Artificial Life": the household life-simulation engine behind the life-sim games.
 * One deterministic, fixed-tick simulation shared by the playable PC / Xbox build and the console ports:
 * characters with six needs and nine emotions, personality, skills, careers, separate friendship/romance,
 * autonomous action planning with object reservations, household funds and member switching, life stages,
 * family links, memories, and a versioned, checksummed save.  No rendering lives here.
 *
 *   const G = AL.create(cfg, seed);           G.s = state, G.api = player + test actions
 *   AL.step(G, minutes)                       fixed one-minute ticks
 *   AL.save(G) / AL.load(text)                versioned save (magic + checksum)
 *   AL.pack(G) / AL.unpack(bytes)             compact ALCF block for the console engines
 *
 * The console ROM modes and the PC build run these same rules: needs, decay rates, action table, planner
 * scores, relationship deltas and stage thresholds are exported so no port re-invents them.
 */
(function (root) {
    'use strict';
    const AL = {};
    const NEEDS = ['hunger', 'energy', 'hygiene', 'social', 'comfort', 'fun'];
    const NEED_NAMES = { hunger: 'Hunger', energy: 'Energy', hygiene: 'Hygiene', social: 'Social', comfort: 'Comfort', fun: 'Fun' };
    const SKILLS = ['cooking', 'charisma', 'creativity', 'mechanical', 'fitness', 'logic'];
    const STAGES = [{ id: 'baby', name: 'Baby', until: 6 }, { id: 'child', name: 'Child', until: 36 }, { id: 'teen', name: 'Teen', until: 72 }, { id: 'adult', name: 'Adult', until: 168 }, { id: 'elder', name: 'Elder', until: 99999 }];
    const EMOTIONS = ['happy', 'sad', 'angry', 'anxious', 'bored', 'excited', 'embarrassed', 'confident', 'lonely'];
    const EMOTION_FACE = { happy: ':D', sad: ':(', angry: '>:', anxious: ':/', bored: '-_-', excited: '^_^', embarrassed: 'o_o', confident: 'B)', lonely: '...' };
    const CAREERS = {
        business: { name: 'Business', wage: 22, days: [0, 1, 2, 3, 4] },
        entertainment: { name: 'Entertainment', wage: 18, days: [1, 2, 3, 4, 5] },
        medicine: { name: 'Medicine', wage: 28, days: [0, 1, 2, 3, 4] },
        law: { name: 'Law Enforcement', wage: 24, days: [0, 1, 2, 3, 4] },
        culinary: { name: 'Culinary', wage: 17, days: [2, 3, 4, 5, 6] }
    };
    /* ---- the house is data so the renderers and the save agree on where every object is ---- */
    const HOUSE = {
        w: 12, d: 10, h: 2.8, door: { x: 0, z: 5 },
        objects: [
            { kind: 'fridge', x: -4.4, z: -4.2, yaw: 0 },
            { kind: 'stove', x: -1.6, z: -4.2, yaw: 0 },
            { kind: 'shower', x: 4.4, z: -4.2, yaw: 0 },
            { kind: 'bed', x: 0.2, z: 3.6, yaw: 0 },
            { kind: 'sofa', x: -4.2, z: 1.0, yaw: Math.PI / 2 },
            { kind: 'tv', x: -4.8, z: 0.2, yaw: Math.PI / 2 },
            { kind: 'table', x: 0.4, z: 0.6, yaw: 0 },
            { kind: 'bookshelf', x: 4.7, z: 0.4, yaw: -Math.PI / 2 },
            { kind: 'phone', x: 2.6, z: 3.7, yaw: 0 },
            { kind: 'toilet', x: 5.0, z: 2.2, yaw: -Math.PI / 2 }
        ]
    };
    const OBJECT_INFO = {
        fridge: { name: 'Fridge', h: 1.9, w: 0.9, d: 0.8, col: [196, 208, 214] },
        stove: { name: 'Stove', h: 0.95, w: 1.0, d: 0.75, col: [205, 205, 198] },
        shower: { name: 'Shower', h: 2.1, w: 1.3, d: 1.3, col: [150, 190, 206] },
        bed: { name: 'Bed', h: 0.55, w: 1.9, d: 2.2, col: [110, 130, 190] },
        sofa: { name: 'Sofa', h: 0.85, w: 2.2, d: 0.95, col: [150, 90, 80] },
        tv: { name: 'TV', h: 0.75, w: 1.2, d: 0.4, col: [45, 48, 55] },
        table: { name: 'Table', h: 0.78, w: 1.7, d: 1.0, col: [150, 110, 70] },
        bookshelf: { name: 'Bookshelf', h: 2.0, w: 0.5, d: 1.6, col: [120, 86, 56] },
        phone: { name: 'Phone', h: 0.16, w: 0.28, d: 0.2, col: [40, 44, 50] },
        toilet: { name: 'Toilet', h: 0.7, w: 0.6, d: 0.75, col: [220, 226, 228] }
    };
    /* Action table: minutes, which object, need gains, skill practice, cash cost, and whether it is autonomous. */
    const ACTIONS = {
        eat: { name: 'Eat a meal', obj: 'fridge', mins: 25, need: { hunger: 55, fun: 3 }, skill: { cooking: 1 }, cost: 5 },
        cook: { name: 'Cook a meal', obj: 'stove', mins: 40, need: { hunger: 62, fun: 8 }, skill: { cooking: 3 }, cost: 8 },
        sleep: { name: 'Sleep', obj: 'bed', mins: 420, need: { energy: 95, comfort: 10 }, skill: {} },
        nap: { name: 'Take a nap', obj: 'bed', mins: 90, need: { energy: 38, comfort: 6 }, skill: {} },
        shower: { name: 'Take a shower', obj: 'shower', mins: 20, need: { hygiene: 88 }, skill: {} },
        toilet: { name: 'Use the toilet', obj: 'toilet', mins: 6, need: { comfort: 34, hygiene: 4 }, skill: {} },
        watch: { name: 'Watch TV', obj: 'tv', mins: 45, need: { fun: 38, comfort: 8 }, skill: {} },
        read: { name: 'Read a book', obj: 'bookshelf', mins: 35, need: { fun: 18, comfort: 6 }, skill: { logic: 2 } },
        call: { name: 'Call someone', obj: 'phone', mins: 15, need: { social: 26 }, skill: { charisma: 1 } },
        lounge: { name: 'Relax on the sofa', obj: 'sofa', mins: 30, need: { comfort: 30, fun: 8 }, skill: {} },
        work: { name: 'Work a shift', obj: null, mins: 240, need: { fun: -8 }, skill: {}, money: true, shift: true }
    };
    const SOCIAL = {
        chat: { name: 'Chat', need: { social: 12 }, friend: 6, romance: 0, minStage: 'child' },
        joke: { name: 'Tell a joke', need: { social: 10, fun: 8 }, friend: 5, romance: 1, minStage: 'child' },
        compliment: { name: 'Compliment', need: { social: 8 }, friend: 4, romance: 4, minStage: 'teen' },
        deep: { name: 'Heart to heart', need: { social: 18 }, friend: 11, romance: 2, minStage: 'teen' },
        hug: { name: 'Hug', need: { social: 14, comfort: 8 }, friend: 7, romance: 5, minStage: 'child' },
        flirt: { name: 'Flirt', need: { social: 8, fun: 6 }, friend: 3, romance: 9, minStage: 'teen' },
        kiss: { name: 'Kiss', need: { social: 12, fun: 8 }, friend: 4, romance: 13, minStage: 'teen', romanceNeed: 35 },
        argue: { name: 'Argue', need: { social: 2 }, friend: -13, romance: -8, minStage: 'child' },
        insult: { name: 'Insult', need: { social: -4 }, friend: -18, romance: -12, minStage: 'child' }
    };
    const PERSONALITY = ['neat', 'outgoing', 'active', 'playful', 'nice', 'ambitious'];
    const FIRST = ['Ada', 'Bram', 'Cleo', 'Dot', 'Eli', 'Faye', 'Gus', 'Hana', 'Ivo', 'June', 'Kit', 'Lena', 'Milo', 'Nia', 'Otto', 'Pia', 'Quinn', 'Rex', 'Sage', 'Tam', 'Uma', 'Vik', 'Wren', 'Yara', 'Zed'];
    const LAST = ['Rivet', 'Marlow', 'Vance', 'Okafor', 'Lindqvist', 'Ferreira', 'Nakamura', 'Bell', 'Osei', 'Novak'];
    const LOOK = [{ skin: [236, 206, 186], hair: [60, 42, 30], hairStyle: 'short' }, { skin: [200, 146, 108], hair: [30, 22, 18], hairStyle: 'bun' }, { skin: [150, 98, 66], hair: [24, 18, 14], hairStyle: 'curly' }, { skin: [96, 62, 44], hair: [20, 16, 14], hairStyle: 'long' }, { skin: [226, 186, 156], hair: [150, 110, 60], hairStyle: 'ponytail' }];
    const SHIRT = ['sky', 'pink', 'yellow', 'green', 'coral', 'purple', 'white', 'black'];
    const SHIRT_RGB = { sky: [90, 155, 220], pink: [230, 120, 170], yellow: [235, 200, 80], green: [110, 180, 110], coral: [230, 120, 90], purple: [160, 110, 200], white: [230, 230, 225], black: [45, 45, 55] };
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v, r1 = v => Math.round(v * 10) / 10;

    const rng = s => { s.rng = (s.rng + 0x6D2B79F5) | 0; let t = s.rng; t = Math.imul(t ^ t >>> 15, t | 1); t ^= t + Math.imul(t ^ t >>> 7, t | 61); return ((t ^ t >>> 14) >>> 0) / 4294967296; };
    const pick = (s, arr) => arr[Math.floor(rng(s) * arr.length) % arr.length];
    const stageOf = days => (STAGES.find(x => days < x.until) || STAGES[STAGES.length - 1]).id;
    const stageName = id => (STAGES.find(x => x.id === id) || STAGES[3]).name;

    /* honest platform matrix: the PC / Xbox build is this file plus nralife_ui.js; the console modes are not built yet,
       so nothing here may claim a ROM that does not exist.  ALCF is the data contract those modes will read. */
    AL.PLATFORMS = { pc: 'playable', xbox: 'playable', ds: 'not-built', n64: 'not-built', psx: 'not-built' };
    AL.NEEDS = NEEDS; AL.NEED_NAMES = NEED_NAMES; AL.SKILLS = SKILLS; AL.STAGES = STAGES; AL.EMOTIONS = EMOTIONS; AL.EMOTION_FACE = EMOTION_FACE;
    AL.CAREERS = CAREERS; AL.ACTIONS = ACTIONS; AL.SOCIAL = SOCIAL; AL.PERSONALITY = PERSONALITY; AL.HOUSE = HOUSE; AL.OBJECT_INFO = OBJECT_INFO; AL.SHIRT_RGB = SHIRT_RGB;
    AL.stageOf = stageOf; AL.stageName = stageName;
    AL.money = v => '$' + (Math.round(v * 100) / 100).toFixed(2);
    AL.needColor = v => v < 25 ? '#e05a4a' : v < 50 ? '#e0a53a' : '#65c078';
    AL.relKey = (a, b) => a < b ? a + '|' + b : b + '|' + a;
    AL.defaults = (o) => Object.assign({ title: 'Artificial Life', seed: 11, household: 'The Rivets', startFunds: 2400 }, o || {});

    /* ------------------------------------------------------------------ creation */
    function makeChar(s, o) {
        const id = o.id, look = o.look || pick(s, LOOK), age = o.ageDays == null ? 18 : o.ageDays;
        const p = o.personality || {}, need = o.needs || {};
        const c = {
            id, name: o.name, ageDays: age, stage: stageOf(age), parentA: o.parentA || null, parentB: o.parentB || null,
            needs: {}, personality: {}, skills: {}, look: { skin: look.skin, hair: look.hair, hairStyle: look.hairStyle, shirt: SHIRT_RGB[o.shirt || pick(s, SHIRT)], shirtName: o.shirt || 'sky', pants: [60, 60, 90] },
            emotion: 'happy', emotionT: 0, career: o.career || null, act: null, plan: 'IDLE', cooldown: {}, pos: { x: o.x == null ? 0 : o.x, z: o.z == null ? 2 : o.z, yaw: o.yaw == null ? Math.PI : o.yaw, moving: false }, pregnant: null, flags: {}
        };
        for (const n of NEEDS) c.needs[n] = clamp(need[n] == null ? 55 + rng(s) * 35 : need[n], 0, 100);
        for (const t of PERSONALITY) c.personality[t] = clamp(p[t] == null ? 2 + Math.floor(rng(s) * 8) : p[t], 0, 10);
        for (const k of SKILLS) c.skills[k] = clamp(o.skills && o.skills[k] != null ? o.skills[k] : Math.floor(rng(s) * 3), 0, 10);
        if (c.career && CAREERS[c.career]) c.job = { id: c.career, level: o.level || 1, perf: o.perf == null ? 45 : o.perf };
        else c.job = null;
        return c;
    }

    function newState(o, seed) {
        const s = { rng: (seed >>> 0) || 1, tick: 0, day: 1, hour: 8, min: 0, controlled: 1, speed: 1, funds: o.startFunds, status: 'play', title: o.title, household: o.household, chars: [], objects: [], rel: {}, memories: [], nextId: 1, log: [], tree: {}, flags: {} };
        const mk = (name, age, career, x, z) => { const c = makeChar(s, { id: s.nextId++, name, ageDays: age, career, x, z }); s.chars.push(c); s.tree[c.id] = { name, parentA: null, parentB: null, children: [] }; return c; };
        const a = mk('Ada Rivet', 78, 'medicine', -1.5, 2.2); a.personality.nice = 8; a.personality.neat = 7; a.skills.logic = 5;
        const b = mk('Bram Rivet', 80, 'culinary', 1.4, 2.0); b.personality.outgoing = 8; b.personality.playful = 7; b.skills.cooking = 6;
        const t = mk('Cleo Rivet', 46, null, -0.4, 3.1); t.personality.playful = 8; t.skills.creativity = 4; t.skills.charisma = 3;
        const d = mk('Dot Rivet', 18, null, 1.0, 3.4); d.personality.playful = 9;
        for (const c of s.chars) { s.tree[c.id].parentA = (c === t || c === d) ? a.id : null; s.tree[c.id].parentB = (c === t || c === d) ? b.id : null; }
        s.tree[t.id].parentA = a.id; s.tree[t.id].parentB = b.id; s.tree[d.id].parentA = a.id; s.tree[d.id].parentB = b.id;
        s.tree[a.id].children = [t.id, d.id]; s.tree[b.id].children = [t.id, d.id];
        setRel(s, a.id, b.id, { friendship: 62, romance: 66, trust: 55, status: 'partner' });
        setRel(s, a.id, t.id, { friendship: 58, romance: 0, trust: 60, status: 'family' });
        setRel(s, b.id, t.id, { friendship: 54, romance: 0, trust: 60, status: 'family' });
        setRel(s, a.id, d.id, { friendship: 60, romance: 0, trust: 62, status: 'family' });
        setRel(s, b.id, d.id, { friendship: 57, romance: 0, trust: 62, status: 'family' });
        setRel(s, t.id, d.id, { friendship: 34, romance: 0, trust: 40, status: 'sibling' });
        HOUSE.objects.forEach((q, i) => s.objects.push({ id: i + 1, kind: q.kind, x: q.x, z: q.z, yaw: q.yaw || 0, by: null }));
        s.log.push({ t: 0, text: 'The Rivet household wakes up in their starter home.' });
        return s;
    }
    function setRel(s, a, b, v) { s.rel[AL.relKey(a, b)] = Object.assign({ friendship: 0, romance: 0, trust: 0, status: 'stranger' }, v); }
    const getRel = (s, a, b) => s.rel[AL.relKey(a, b)] || (s.rel[AL.relKey(a, b)] = { friendship: 0, romance: 0, trust: 0, status: 'stranger' });
    AL.getRel = getRel;
    AL.relationshipLabel = r => { if (!r) return 'stranger'; if (r.status === 'partner' || r.romance >= 65) return 'partners'; if (r.romance >= 35) return 'dating'; if (r.romance >= 12) return 'crush'; if (r.friendship <= -35) return 'enemies'; if (r.friendship >= 78) return 'best friends'; if (r.friendship >= 45) return 'friends'; if (r.friendship >= 12) return 'acquaintances'; return r.status === 'family' ? 'family' : 'stranger'; };
    AL.char = (G, id) => G.s.chars.find(c => c.id === id);
    AL.object = (G, id) => G.s.objects.find(o => o.id === id);
    AL.objectName = kind => (OBJECT_INFO[kind] || {}).name || kind;

    /* ------------------------------------------------------------------ emotions + needs */
    function mood(c) {
        const n = c.needs, avg = NEEDS.reduce((a, k) => a + n[k], 0) / NEEDS.length;
        if (c.emotionT > 0) { c.emotionT--; return; }
        let e = 'happy';
        if (n.social < 18) e = 'lonely';
        else if (n.hygiene < 18) e = 'embarrassed';
        else if (n.energy < 14) e = 'anxious';
        else if (n.fun < 18) e = 'bored';
        else if (n.comfort < 15) e = 'sad';
        else if (avg > 78) e = 'excited';
        else if (c.job && c.job.perf >= 75) e = 'confident';
        c.emotion = e;
    }
    function decay(c, mins) {
        const h = mins / 60, p = c.personality, working = c.act && c.act.id === 'work';
        c.needs.hunger = clamp(c.needs.hunger - h * (4.1 + p.active * .04), 0, 100);
        if (!(c.act && (c.act.id === 'sleep' || c.act.id === 'nap'))) c.needs.energy = clamp(c.needs.energy - h * (3.2 + p.active * .05), 0, 100);
        c.needs.hygiene = clamp(c.needs.hygiene - h * (2.2 + p.neat * .03), 0, 100);
        c.needs.social = clamp(c.needs.social - h * (2.4 + p.outgoing * .04), 0, 100);
        c.needs.comfort = clamp(c.needs.comfort - h * 1.5, 0, 100);
        c.needs.fun = clamp(c.needs.fun - h * (2.0 + p.playful * .04) + (working ? h * .6 : 0), 0, 100);
    }
    AL.moodScore = s => NEEDS.reduce((a, k) => a + s.needs[k], 0) / NEEDS.length;

    /* ------------------------------------------------------------------ planning */
    function freeObject(s, kind) { return s.objects.find(o => o.kind === kind && !o.by); }
    function startAction(c, id, s, target) {
        const spec = ACTIONS[id]; if (!spec) return { ok: false, msg: 'No such action.' };
        if (c.act) return { ok: false, msg: c.name + ' is already ' + ACTIONS[c.act.id].name.toLowerCase() + '.' };
        if (spec.shift && !(c.job && CAREERS[c.job.id])) return { ok: false, msg: c.name + ' has no job.' };
        if (spec.shift && !onShift(s, c.job.id)) return { ok: false, msg: 'Not a shift right now (' + CAREERS[c.job.id].name + ').' };
        let obj = null;
        if (spec.obj) { obj = freeObject(s, spec.obj); if (!obj) return { ok: false, msg: 'The ' + AL.objectName(spec.obj).toLowerCase() + ' is in use.' }; obj.by = c.id; }
        c.act = { id, obj: obj ? obj.id : null, t: 0, dur: spec.mins, target: target || null, label: spec.name };
        c.plan = 'RESERVED';
        return { ok: true, msg: c.name + ': ' + spec.name + (obj ? ' at the ' + AL.objectName(obj.kind).toLowerCase() : '') + '.' };
    }
    function finishAction(G, c) {
        const s = G.s, spec = ACTIONS[c.act.id], out = { id: c.act.id, need: {} };
        if (spec.shift) {
            if (c.job) {
                const wage = CAREERS[c.job.id].wage * (0.6 + c.job.level * .08) * (0.7 + c.job.perf / 180), pay = Math.round(wage);
                s.funds += pay; c.job.perf = clamp(c.job.perf + 9, 0, 100);
                if (c.job.perf >= 100 && c.job.level < 10) { c.job.level++; c.job.perf = 20; memory(s, c.id, 'Promoted to ' + CAREERS[c.job.id].name + ' level ' + c.job.level + '.', 'work', 2); }
                memory(s, c.id, 'Finished a ' + CAREERS[c.job.id].name + ' shift (+' + AL.money(pay) + ').', 'work', 1);
                out.pay = pay;
            }
        } else {
            for (const k in (spec.need || {})) c.needs[k] = clamp(c.needs[k] + spec.need[k], 0, 100);
            for (const k in (spec.skill || {})) { c.skills[k] = clamp(c.skills[k] + spec.skill[k] * .12, 0, 10); }
            if (spec.cost) s.funds = Math.max(0, s.funds - spec.cost);
            memory(s, c.id, spec.name + ' at the ' + AL.objectName(spec.obj).toLowerCase() + '.', 'routine', 1);
        }
        const o = c.act.obj && AL.object(G, c.act.obj); if (o) o.by = null;
        c.act = null; c.plan = 'COMPLETE'; c.cooldown[c.act ? c.act.id : out.id] = 10;
        mood(c);
        s.log.push({ t: s.tick, text: out.id === 'work' ? c.name + ' came home from work.' : c.name + ' finished: ' + spec.name + '.' });
        if (s.log.length > 60) s.log.shift();
        return out;
    }
    function plan(c, s) {
        if (c.act || c.stage === 'baby') return null;
        const n = c.needs, p = c.personality;
        let best = null, bs = 0;
        const consider = (id, score) => { if (score > bs) { bs = score; best = id; } };
        consider('sleep', (100 - n.energy) * 1.25 + (n.energy < 25 ? 65 : 0));
        consider('eat', (100 - n.hunger) * 1.15 + (n.hunger < 30 ? 45 : 0));
        consider('shower', (100 - n.hygiene) * .85 + p.neat * 2);
        consider('watch', (100 - n.fun) * .7 + p.playful * 2);
        consider('lounge', (100 - n.comfort) * .75);
        consider('call', (100 - n.social) * .8 + p.outgoing * 2);
        consider('cook', (100 - n.hunger) * .5 + c.skills.cooking * 3);
        consider('read', (100 - n.fun) * .4 + p.ambitious * 2);
        if (c.job && onShift(s, c.job.id) && c.stage !== 'baby' && c.stage !== 'child') consider('work', 95 + (100 - c.job.perf) * .4);
        if (!best) return null;
        for (const id of Object.keys(ACTIONS)) if (ACTIONS[id].obj && (ACTIONS[id].obj === ACTIONS[best].obj) && !freeObject(s, ACTIONS[best].obj)) return null;
        return best;
    }
    const onShift = (s, career) => { if (!career) return false; const d = CAREERS[career]; if (!d.days.includes((s.day - 1) % 7)) return false; return s.hour >= 9 && s.hour < 13; };
    AL.onShift = onShift;
    function memory(s, id, text, kind, val) { s.memories.push({ id: s.memories.length + 1, who: id, t: s.tick, text, kind, val: val || 0 }); if (s.memories.length > 120) s.memories.shift(); }
    AL.memory = memory;

    /* ------------------------------------------------------------------ daily life */
    function dayRollover(G) {
        const s = G.s; s.day++;
        for (const c of s.chars.slice()) {
            c.ageDays++;
            const st = stageOf(c.ageDays); if (st !== c.stage) { c.stage = st; memory(s, c.id, 'Became a ' + stageName(st) + '.', 'milestone', 3); s.log.push({ t: s.tick, text: c.name + ' is now a ' + stageName(st) + '.' }); }
            if (c.pregnant) { c.pregnant.days--; if (c.pregnant.days <= 0) birth(G, c); }
            if (c.job) { c.job.perf = clamp(c.job.perf - 1.2, 0, 100); }
            mood(c);
        }
    }
    function birth(G, mother) {
        const s = G.s, father = AL.char(G, mother.pregnant.father) || mother;
        const id = s.nextId++, name = pick(s, FIRST) + ' ' + (mother.name.split(' ')[1] || 'Rivet');
        const inherit = {};
        for (const t of PERSONALITY) inherit[t] = clamp(Math.round((mother.personality[t] + father.personality[t]) / 2 + (rng(s) * 3 - 1.5)), 0, 10);
        const look = rng(s) < .5 ? mother.look : father.look;
        const c = makeChar(s, { id, name, ageDays: 0, parentA: mother.id, parentB: father.id, personality: inherit, look, x: mother.pos.x, z: mother.pos.z, needs: { hunger: 80, energy: 80, hygiene: 80, social: 85, comfort: 80, fun: 80 } });
        c.stage = 'baby'; s.chars.push(c);
        s.tree[id] = { name, parentA: mother.id, parentB: father.id, children: [] };
        s.tree[mother.id].children.push(id); s.tree[father.id].children.push(id);
        setRel(s, mother.id, id, { friendship: 75, romance: 0, trust: 90, status: 'family' });
        setRel(s, father.id, id, { friendship: 75, romance: 0, trust: 90, status: 'family' });
        mother.pregnant = null;
        memory(s, mother.id, name + ' was born.', 'milestone', 4); memory(s, father.id, name + ' was born.', 'milestone', 4);
        s.log.push({ t: s.tick, text: name + ' was born into the household.' });
        return c;
    }

    /* ------------------------------------------------------------------ public core */
    AL.create = (cfg, seed) => {
        const o = AL.defaults(cfg || {}), s = newState(o, (seed == null ? o.seed : seed) >>> 0);
        const G = { s, cfg: o };
        installApi(G);
        return G;
    };
    AL.hydrate = (s, cfg) => { const G = { s, cfg: cfg || AL.defaults({}) }; installApi(G); return G; };
    function installApi(G) {
        const s = G.s;
        G.api = {
            controlled: () => AL.char(G, s.controlled),
            switchTo: id => { const c = AL.char(G, id); if (!c) return { ok: false, msg: 'No such household member.' }; s.controlled = id; return { ok: true, msg: 'Now playing ' + c.name + '.' }; },
            order: (id, act, target) => { const c = AL.char(G, id || s.controlled); if (!c) return { ok: false, msg: 'No such character.' }; if (c.stage === 'baby') return { ok: false, msg: 'Babies cannot do that yet.' }; return startAction(c, act, s, target); },
            cancel: id => { const c = AL.char(G, id || s.controlled); if (!c || !c.act) return { ok: false, msg: 'Nothing to cancel.' }; const o = c.act.obj && AL.object(G, c.act.obj); if (o) o.by = null; c.act = null; c.plan = 'IDLE'; return { ok: true, msg: 'Cancelled.' }; },
            social: (a, b, kind) => social(G, a, b, kind),
            setCareer: (id, career) => { const c = AL.char(G, id); if (!c) return { ok: false, msg: 'No such character.' }; if (!CAREERS[career]) return { ok: false, msg: 'Unknown career.' }; if (c.stage === 'baby' || c.stage === 'child') return { ok: false, msg: 'Too young to work.' }; c.job = { id: career, level: 1, perf: 45 }; c.career = career; return { ok: true, msg: c.name + ' joined ' + CAREERS[career].name + '.' }; },
            tryForBaby: (a, b) => tryForBaby(G, a || s.controlled, b),
            ageUp: id => { const c = AL.char(G, id || s.controlled); if (!c) return { ok: false, msg: 'No such character.' }; c.ageDays += 1; c.stage = stageOf(c.ageDays); return { ok: true, msg: c.name + ' is now ' + stageName(c.stage) + '.' }; },
            buy: (kind, cost) => { const price = cost == null ? 250 : cost; if (s.funds < price) return { ok: false, msg: 'Not enough household funds.' }; s.funds -= price; const info = OBJECT_INFO[kind]; if (!info) return { ok: false, msg: 'Unknown object.' }; s.objects.push({ id: s.objects.length + 1, kind, x: 3.5, z: 4.2, yaw: 0, by: null }); return { ok: true, msg: 'Bought a ' + info.name + '.' }; },
            moveIn: (name, ageDays, career) => addMember(G, name, ageDays, career),
            get: id => AL.char(G, id)
        };
    }
    function addMember(G, name, ageDays, career) {
        const s = G.s, c = makeChar(s, { id: s.nextId++, name: name || pick(s, FIRST) + ' Guest', ageDays: ageDays == null ? 72 : ageDays, career: career || null, x: 0, z: 4 });
        s.chars.push(c); s.tree[c.id] = { name: c.name, parentA: null, parentB: null, children: [] };
        memory(s, c.id, 'Moved into the household.', 'milestone', 2); return c;
    }
    function social(G, aId, bId, kind) {
        const s = G.s, a = AL.char(G, aId), b = AL.char(G, bId), spec = SOCIAL[kind];
        if (!a || !b || a === b) return { ok: false, msg: 'Pick two different people.' };
        if (!spec) return { ok: false, msg: 'Unknown social action.' };
        if (spec.minStage && STAGES.findIndex(x => x.id === a.stage) < STAGES.findIndex(x => x.id === spec.minStage)) return { ok: false, msg: a.name + ' is too young for that.' };
        if (a.act || b.act) return { ok: false, msg: 'Someone is busy.' };
        const rel = getRel(s, a.id, b.id);
        if (spec.romanceNeed && rel.romance < spec.romanceNeed) return { ok: false, msg: 'Not close enough for that yet.' };
        const nice = (a.personality.nice - 5) / 18, friendly = spec.friend > 0 ? 1 + nice : 1 - nice;
        const compat = (a.personality.outgoing + b.personality.outgoing + a.personality.playful + b.personality.playful) / 40 - .5;
        const df = Math.round((spec.friend * friendly + (spec.friend > 0 ? compat * 4 : 0)) * 10) / 10;
        const dr = Math.round((spec.romance * (1 + (b.personality.outgoing - 5) / 20)) * 10) / 10;
        rel.friendship = clamp(rel.friendship + df, -100, 100); rel.romance = clamp(rel.romance + dr, -100, 100);
        rel.trust = clamp(rel.trust + (spec.friend > 0 ? 1.5 : -3), -100, 100);
        rel.status = rel.romance >= 65 ? 'partner' : rel.status;
        a.needs.social = clamp(a.needs.social + ((spec.need || {}).social || 0), 0, 100); b.needs.social = clamp(b.needs.social + ((spec.need || {}).social || 0) * .8, 0, 100);
        a.needs.fun = clamp(a.needs.fun + ((spec.need || {}).fun || 0), 0, 100); b.needs.fun = clamp(b.needs.fun + ((spec.need || {}).fun || 0) * .6, 0, 100);
        if (spec.friend < 0) { a.emotion = 'angry'; a.emotionT = 25; b.emotion = 'sad'; b.emotionT = 20; }
        else { a.emotion = 'happy'; a.emotionT = 12; b.emotion = 'happy'; b.emotionT = 12; }
        memory(s, a.id, spec.name + ' with ' + b.name + ' (' + (df >= 0 ? '+' : '') + df + ' friendship).', 'social', df >= 0 ? 1 : -1);
        memory(s, b.id, spec.name + ' with ' + a.name + '.', 'social', df >= 0 ? 1 : -1);
        s.log.push({ t: s.tick, text: a.name + ' and ' + b.name + ': ' + spec.name.toLowerCase() + '.' }); if (s.log.length > 60) s.log.shift();
        return { ok: true, msg: spec.name + ': friendship ' + (df >= 0 ? '+' : '') + df + ', romance ' + (dr >= 0 ? '+' : '') + dr + '.', df, dr };
    }
    function tryForBaby(G, aId, bId) {
        const s = G.s, a = AL.char(G, aId), b = bId ? AL.char(G, bId) : s.chars.find(c => c.id !== aId && getRel(s, aId, c.id).romance >= 55);
        if (!a || !b) return { ok: false, msg: 'No partner.' };
        if (a.stage !== 'adult' && a.stage !== 'elder') return { ok: false, msg: 'Only adults can start a family.' };
        if (a.pregnant || b.pregnant) return { ok: false, msg: 'Already expecting.' };
        const rel = getRel(s, a.id, b.id); if (rel.romance < 55) return { ok: false, msg: 'The romance needs to be at least 55.' };
        a.pregnant = { days: 3, father: b.id, other: b.id };
        memory(s, a.id, 'Pregnant with ' + b.name + "'s child.", 'milestone', 3); memory(s, b.id, a.name + ' is pregnant.', 'milestone', 3);
        s.log.push({ t: s.tick, text: a.name + ' and ' + b.name + ' are expecting a baby.' });
        return { ok: true, msg: a.name + ' is expecting. A baby arrives in three days.' };
    }
    AL.tryForBaby = (G, a, b) => tryForBaby(G, a, b);

    AL.step = (G, mins) => {
        const s = G.s, n = Math.max(1, Math.min(1440, mins == null ? 1 : mins | 0));
        for (let i = 0; i < n; i++) {
            s.tick++; s.min++;
            if (s.min >= 60) { s.min = 0; s.hour++; if (s.hour >= 24) { s.hour = 0; dayRollover(G); } }
            for (const c of s.chars) {
                decay(c, 1);
                if (c.act) {
                    c.act.t++; if (c.act.t === 2 && c.plan === 'RESERVED') c.plan = 'EXECUTING';
                    if (c.act.t >= c.act.dur) finishAction(G, c);
                }
                if (c.emotionT > 0) c.emotionT--;
                else if (s.tick % 15 === 0) mood(c);
                if (!c.act && c.plan !== 'EXECUTING' && c.stage !== 'baby' && s.tick % 10 === 0) {
                    c.plan = 'PLANNING'; const a = plan(c, s);
                    if (a) startAction(c, a, s, null); else c.plan = 'IDLE';
                }
                if (!c.act && c.plan === 'COMPLETE') c.plan = 'IDLE';
            }
            // babies and toddlers are cared for by the nearest awake adult when their needs get low
            for (const c of s.chars) if (c.stage === 'baby' && c.needs.hunger < 40 && s.tick % 30 === 0) { const carer = s.chars.find(x => x.stage !== 'baby' && !x.act); if (carer) { c.needs.hunger = 80; c.needs.hygiene = Math.max(c.needs.hygiene, 70); memory(s, carer.id, 'Looked after ' + c.name + '.', 'family', 1); } }
            if (s.memories.length > 120) s.memories.splice(0, s.memories.length - 120);
        }
        mood(AL.char(G, s.controlled));
        return G;
    };

    /* ------------------------------------------------------------------ save / load */
    const fnv = str => { let h = 0x811c9dc5; for (let i = 0; i < str.length; i++) { h ^= str.charCodeAt(i); h = Math.imul(h, 0x01000193); } return (h >>> 0).toString(16); };
    AL.save = G => { const s = JSON.stringify(G.s); return JSON.stringify({ magic: 'NRAL', v: 1, crc: fnv(s), cfg: G.cfg, s: JSON.parse(s) }); };
    AL.load = text => {
        let d; try { d = typeof text === 'string' ? JSON.parse(text) : text; } catch (e) { throw new Error('Artificial Life save is not valid JSON.'); }
        if (!d || d.magic !== 'NRAL' || d.v !== 1 || !d.s) throw new Error('Not an Artificial Life save.');
        const raw = JSON.stringify(d.s); if (fnv(raw) !== d.crc) throw new Error('Artificial Life save is corrupted (checksum mismatch).');
        return AL.hydrate(d.s, d.cfg);
    };
    AL.checksum = fnv;

    /* ------------------------------------------------------------------ compact console block (ALCF) */
    const KIND_ID = Object.keys(OBJECT_INFO), STAGE_ID = STAGES.map(x => x.id), EMOTE_ID = EMOTIONS;
    AL.pack = G => {
        const s = G.s, chars = s.chars, objs = s.objects, rels = Object.keys(s.rel);
        const size = 16 + chars.length * 36 + objs.length * 7 + rels.length * 4, b = new Uint8Array(size), dv = new DataView(b.buffer);
        b[0] = 65; b[1] = 76; b[2] = 67; b[3] = 70; dv.setUint16(4, 1, true); dv.setUint16(6, chars.length, true); dv.setUint16(8, objs.length, true); dv.setUint16(10, rels.length, true); dv.setUint32(12, s.tick, true);
        let p = 16;
        chars.forEach((c, i) => { b[p++] = i; b[p++] = STAGE_ID.indexOf(c.stage); b[p++] = EMOTE_ID.indexOf(c.emotion); for (const n of NEEDS) b[p++] = Math.round(c.needs[n]); for (const t of PERSONALITY) b[p++] = c.personality[t]; for (const k of SKILLS) b[p++] = Math.round(c.skills[k] * 10); dv.setInt32(p, Math.round(s.funds), true); p += 4; dv.setUint16(p, c.ageDays, true); p += 2; b[p++] = c.job ? Object.keys(CAREERS).indexOf(c.job.id) : 255; b[p++] = c.job ? c.job.level : 0; b[p++] = c.job ? Math.round(c.job.perf) : 0; b[p++] = 0; dv.setInt16(p, Math.round(c.pos.x * 10), true); p += 2; dv.setInt16(p, Math.round(c.pos.z * 10), true); p += 2; b[p++] = Math.round((c.pos.yaw / (Math.PI * 2)) * 255); });
        for (const o of objs) { b[p++] = o.id; b[p++] = KIND_ID.indexOf(o.kind); dv.setInt16(p, Math.round(o.x * 10), true); p += 2; dv.setInt16(p, Math.round(o.z * 10), true); p += 2; b[p++] = Math.round((o.yaw / (Math.PI * 2)) * 255); }
        for (const k of rels) { const [a, bb] = k.split('|').map(Number), r = s.rel[k]; b[p++] = a; b[p++] = bb; b[p++] = clamp(Math.round(r.friendship), -128, 127); b[p++] = clamp(Math.round(r.romance), -128, 127); }
        return b;
    };
    AL.unpack = bytes => {
        const b = bytes instanceof Uint8Array ? bytes : new Uint8Array(bytes), dv = new DataView(b.buffer, b.byteOffset, b.byteLength);
        if (b[0] !== 65 || b[1] !== 76 || b[2] !== 67 || b[3] !== 70) throw new Error('Not an ALCF block.');
        const v = dv.getUint16(4, true), nc = dv.getUint16(6, true), no = dv.getUint16(8, true), nr = dv.getUint16(10, true), tick = dv.getUint32(12, true);
        let p = 16; const chars = [], objects = [], rel = {};
        for (let i = 0; i < nc; i++) { const id = b[p++], stage = b[p++], emo = b[p++], needs = {}, personality = {}, skills = {}; for (const n of NEEDS) needs[n] = b[p++]; for (const t of PERSONALITY) personality[t] = b[p++]; for (const k of SKILLS) skills[k] = b[p++] / 10; const funds = dv.getInt32(p, true); p += 4; const ageDays = dv.getUint16(p, true); p += 2; const car = b[p++], lvl = b[p++], perf = b[p++]; p++; const x = dv.getInt16(p, true) / 10; p += 2; const z = dv.getInt16(p, true) / 10; p += 2; const yaw = b[p++] / 255 * Math.PI * 2; chars.push({ id, stage: STAGE_ID[stage] || 'adult', emotion: EMOTE_ID[emo] || 'happy', needs, personality, skills, ageDays, x, z, yaw, job: car === 255 ? null : { id: Object.keys(CAREERS)[car], level: lvl, perf }, funds }); }
        for (let i = 0; i < no; i++) { const id = b[p++], kind = KIND_ID[b[p++]]; const x = dv.getInt16(p, true) / 10; p += 2; const z = dv.getInt16(p, true) / 10; p += 2; const yaw = b[p++] / 255 * Math.PI * 2; objects.push({ id, kind, x, z, yaw }); }
        for (let i = 0; i < nr; i++) { const a = b[p++], bb = b[p++], f = b[p++] << 24 >> 24, r = b[p++] << 24 >> 24; rel[a + '|' + bb] = { friendship: f, romance: r }; }
        return { version: v, tick, chars, objects, rel };
    };

    if (typeof module !== 'undefined' && module.exports) module.exports = AL; else root.NRALife = AL;
})(typeof self !== 'undefined' ? self : this);
