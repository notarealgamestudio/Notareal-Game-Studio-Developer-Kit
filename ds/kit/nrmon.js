/* nrmon.js - monster-collection RPG packer ("Hollow Chorus").
 *
 * One content model (nrmon_data.js) and one binary block, read by five native engines:
 *   ds/engine/monrpg/{gbc,gba,nds,n64,psx}
 *
 *   const proj = NRMon.defaultProject();      // what a new project gets (P.mon)
 *   const built = NRMon.build(P, {small:0});  // { block, sections, counts, warnings, used }
 *   NRMon.patch(romBytes, built.block, 'z64') // { rom, offset, capacity, used }
 *   NRMon.verify(P)                           // preflight checks for the Build tab
 *   NRMon.inspect(bytes)                      // read a built ROM's block back
 *
 * Block layout (little endian, identical in C):
 *   magic "NRGDATA1" | capacity u32 | used u32 | count u32 | count x { id[4], offset u32, size u32 }
 * The Game Boy Color build uses "NRMDATA1" with u16 capacity / used / count and u16 table entries, because a
 * 32 KB cartridge cannot spare the wide header (the engine is built with -DNR_SMALL and reads the same
 * record bodies).
 *
 * Records (offsets inside each record):
 *   META 44  title[20] author[12] startTown u8 crests u8 dexGoal u16 money u16 flags u16 textN u16 storyN u8 pad
 *   MONS 28  id name[10] t1 t2 hp atk def spd catch evoTo evoLv shape tint flags rarity m1 m2 m3 lore
 *   MOVS 14  id name[7] type power acc pp effect amount
 *   TOWN 28  id name[14] theme mapX mapY gymType leader shop music warps[4] pad[2]
 *   ROUT 36  id name[14] from to theme gate encN enc[4]{species,lv} trN tr[4] pad[3]
 *   HIDE 28  id name[14] theme gate encN enc[3]{species,lv} guardian lore pad[2]
 *   GATE 16  id name[11] crest flag msg pad
 *   TRNR 30  id name[11] class teamN team[4]{species,lv} ai reward u16 before after pad[3]
 *   ITEM 14  id name[7] kind price u16 effect amount pad
 *   TEXT --  count u16, offsets u16[count], then NUL-terminated strings
 *   STRY 8   id flag kind text next pad[3]
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const D = isNode ? require('./nrmon_data.js') : root.NRMonData;
    const M = {};
    M.VERSION = 1;
    M.magic = 'NRGDATA1';
    M.magicSmall = 'NRMDATA1';
    M.sections = ['META', 'MONS', 'MOVS', 'TOWN', 'ROUT', 'HIDE', 'GATE', 'TRNR', 'ITEM', 'TEXT', 'STRY'];
    M.capacity = 98304;
    M.capacitySmall = 16384;
    M.size = { META: 44, MONS: 28, MOVS: 14, TOWN: 28, ROUT: 36, HIDE: 28, GATE: 16, TRNR: 30, ITEM: 14, STRY: 8 };
    M.limits = { small: { MONS: 151, MOVS: 64, TOWN: 16, ROUT: 24, HIDE: 8, GATE: 32, TRNR: 32, ITEM: 24, STRY: 16, text: 4096 } };
    /* story beat kinds, so the C engines can branch without comparing strings */
    M.THEME_NAMES = [[1, 'Town'], [2, 'Port'], [3, 'Mine'], [4, 'Cliff'], [5, 'Snow'], [6, 'Swamp'], [7, 'League'], [8, 'Meadow'], [9, 'Ash'], [10, 'Cave'], [11, 'Coast'], [12, 'Mountain'], [13, 'Marsh'], [14, 'Spire'], [15, 'Beach'], [16, 'Tunnel'], [17, 'Road'], [18, 'Sea'], [19, 'Forest'], [20, 'Grotto'], [21, 'Ash cave'], [22, 'Lakebed'], [23, 'Hush']];
    M.THEME = { town: 1, port: 2, mine: 3, cliff: 4, snow: 5, swamp: 6, league: 7, meadow: 8, ash: 9, cave: 10, coast: 11, mountain: 12, marsh: 13, spire: 14, beach: 15, tunnel: 16, road: 17, sea: 18, forest: 19, grotto: 20, ashcave: 21, lakebed: 22, hush: 23 };
    M.themeId = t => typeof t === 'number' ? t : (M.THEME[t] || 1);
    M.KIND = { none: 0, intro: 1, start: 2, crest: 3, villain: 4, rival: 5, league: 6, clear: 7, postgame: 8, legend: 9 };
    M.kindId = k => typeof k === 'number' ? k : (M.KIND[k] || 0);

    const W = function (n) { this.b = new Uint8Array(n); this.p = 0; };
    W.prototype.u8 = function (v) { this.b[this.p++] = v & 255; return this; };
    W.prototype.u16 = function (v) { this.b[this.p++] = v & 255; this.b[this.p++] = v >> 8 & 255; return this; };
    W.prototype.u32 = function (v) { for (let i = 0; i < 4; i++) this.b[this.p++] = v >> (i * 8) & 255; return this; };
    W.prototype.str = function (s, n) {
        const t = String(s == null ? '' : s).replace(/[^\x20-\x7E]/g, '?');
        for (let i = 0; i < n; i++) this.b[this.p++] = i < t.length ? t.charCodeAt(i) : 0;
        return this;
    };
    W.prototype.out = function () { return this.b; };
    const pad = (w, n) => { while (w.p < n) w.u8(0); return w; };
    const txt = v => String(v == null ? '' : v).replace(/[^\x20-\x7E]/g, '?');

    /* ------------------------------------------------------------------ project shape */
    M.defaultProject = function (over) {
        const d = D.DEFAULT, sp = D.SPECIES.map((r, i) => {
            const s = {
                id: i + 1, name: r[0], t1: r[1], t2: r[2], hp: r[3], atk: r[4], def: r[5], spd: r[6],
                catch: r[7], evoTo: r[8], evoLv: r[9], shape: r[10], tint: r[11],
                /* the creature this one is drawn from: a cryptid for the roster, editable per species */
                cryptid: r[12] || '',
                /* the Pokemon split: special attack and special defence start as a reading of the base stats and
                   are ordinary editable numbers from the studio's Monsters tab */
                spa: Math.min(255, Math.max(5, Math.round(r[4] * 0.8 + r[5] * 0.4))),
                sdef: Math.min(255, Math.max(5, Math.round(r[5] * 0.8 + r[4] * 0.4))),
                ability: D.ABILITY_BY_TYPE[r[1]] || 0, learn: [], evoMethod: 'level', evoItem: 0, evoFriend: 100,
                lore: D.LORE[r[0]] || '', moves: [], art: null
            };
            s.art = M.artDefaults(s);
            return s;
        });
        /* the cartridge engines draw a monster from its body plan and palette only, so no two species keep the
           same pair while the 10 x 16 space lasts: the closest free palette keeps the authored colour family. */
        const pairs = new Set();
        for (const s of sp) {
            const key = s.shape + '/' + s.tint;
            if (!pairs.has(key)) { pairs.add(key); continue; }
            let best = -1, bestD = 99;
            for (let t = 0; t < 16; t++) {
                if (pairs.has(s.shape + '/' + t)) continue;
                const dist = Math.min(Math.abs(t - s.tint), 16 - Math.abs(t - s.tint));
                if (dist < bestD) { bestD = dist; best = t; }
            }
            if (best >= 0) { s.tint = best; pairs.add(s.shape + '/' + best); }
        }
        /* the feature sets are derived, so two species can land on the same one: nudge the tail and pattern
           of the later one until every monster has a look of its own. */
        const arts = new Set();
        for (const s of sp) {
            let guard = 0;
            while (arts.has(JSON.stringify(s.art)) && guard < 40) {
                s.art.tail = (s.art.tail + 1) % M.ART_FEATURES.tail.length;
                if (guard % 5 === 4) s.art.pattern = (s.art.pattern + 1) % M.ART_FEATURES.pattern.length;
                guard++;
            }
            arts.add(JSON.stringify(s.art));
        }
        return Object.assign({
            title: d.title, author: d.author, player: d.player, gender: d.gender || 'f', startTown: d.startTown, dexGoal: d.dexGoal,
            money: d.money, rival: d.rival, villain: d.villain, intro: d.intro, blurb: d.blurb,
            monsters: sp,
            moves: D.MOVES.map((r, i) => ({
                id: i + 1, name: r[0], type: r[1], power: r[2], acc: r[3], pp: r[4], effect: r[5], amount: r[6],
                /* 0 physical, 1 special, 2 status: the category decides which pair of stats the move reads */
                cls: r[2] ? (D.SPECIAL_TYPES.indexOf(r[1]) >= 0 ? 1 : 0) : 2, priority: 0
            })),
            towns: D.TOWNS.map(r => ({ id: r[0], name: r[1], theme: r[2], x: r[3], y: r[4], gymType: r[5], leader: r[6], shop: r[7], crest: r[8], warps: [], w: 24, h: 18 })),
            routes: D.ROUTES.map(r => ({ id: r[0], name: r[1], from: r[2], to: r[3], theme: r[4], gate: r[5], enc: r[6].map(e => ({ species: e[0], lv: e[1], maxLv: e[2] })), trainers: r[7].slice(), w: 26, h: 18, weather: null })),
            hidden: D.HIDDEN.map(r => ({ id: r[0], name: r[1], theme: r[2], gate: r[3], enc: r[4].map(e => ({ species: e[0], lv: e[1], maxLv: e[2] })), guardian: r[5], lore: r[6], w: 20, h: 14, weather: null })),
            gates: D.GATES.map(r => ({ id: r[0], name: r[1], crest: r[2], flag: r[3], msg: r[4] })),
            trainers: D.TRAINERS.map(r => {
                const pl = D.PARTNER_LINES.find(x => x[0] === r[0]) || [];
                return {
                    id: r[0], name: r[1], cls: r[2], team: r[3].map(t => ({ species: t[0], lv: t[1] })), ai: r[4], reward: r[5],
                    before: r[6], after: r[7], bio: r[8] || '',
                    /* who they are for the romance layer: their gender, and what they say once you are together */
                    gender: r[9] || '', dating: pl[1] || '', tip: pl[2] || '', cheer: pl[3] || ''
                };
            }),
            items: D.ITEMS.map(r => ({ id: r[0], name: r[1], kind: r[2], price: r[3], effect: r[4], amount: r[5] })),
            story: D.STORY.map(s => Object.assign({}, s)),
            /* the care layer (training, parts, sparking, combining, tournaments) is studio data: the
               cartridge engines carry the collection and battle game, the studio plays the raising game */
            care: M.careDefaults(),
            /* the Pokemon-style battle rules: type matrix, natures, abilities, held items */
            battle: M.battleDefaults(),
            /* the PC in the ranch office: how many boxes, how many slots, what the boxes are called */
            pc: M.pcDefaults(),
            /* weather kinds and how long a spell lasts on the road */
            weather: M.weatherDefaults(),
            /* the machines that teach moves, and where each one comes from */
            tms: M.tmDefaults(),
            /* romance: when the meter opens, how fast it fills and what a partner says afterwards */
            romance: M.romanceDefaults(),
            /* the history of the world: the golden era, the war, Link Co. and Team Warhead */
            lore: M.loreDefaults(),
            /* the bestiary notebook: who the player has met and caught. This is player progress saved with
               the project, not with a run, so the Dex survives a New run and a reload of the file. */
            dex: M.dexDefaults(),
            flags: { crests: 0, badges: 0, seen: {}, caught: {} }
        }, over || {});
    };
    /* the dex notebook is project data (P.mon.dex): { seen: {species: 1}, caught: {species: 1} } */
    M.dexDefaults = function () { return { seen: {}, caught: {} }; };
    /* the one notebook every run and every screen reads. A run is handed the same object, so a battle, a
       catch, a spark or a combine writes straight into what the project saves. Marks held only by an old
       live run (from before they moved into the project) are folded in instead of lost. */
    M.dexStore = function (P, run) {
        const m = M.normalize(P);
        let d = m.dex;
        if (!d || typeof d !== 'object' || Array.isArray(d)) d = m.dex = M.dexDefaults();
        for (const k of ['seen', 'caught']) {
            const v = d[k];
            if (Array.isArray(v)) {
                const o = {};
                for (const id of v) { const n = +id; if (n > 0) o[n] = 1; }
                d[k] = o;
            } else if (!v || typeof v !== 'object') d[k] = {};
        }
        if (run && run.dex && run.dex !== d) {
            for (const k of ['seen', 'caught']) {
                const from = run.dex[k];
                if (!from) continue;
                const ids = Array.isArray(from) ? from : Object.keys(from);
                for (const id of ids) { const n = +id; if (n > 0 && (Array.isArray(from) || from[id])) d[k][n] = 1; }
            }
        }
        if (run && typeof run === 'object') run.dex = d;
        return d;
    };
    /* P.mon may be missing or older than the data file: fill in what is absent without overwriting edits */
    M.normalize = function (P) {
        const base = M.defaultProject();
        if (!P) return base;
        if (!P.mon) { P.mon = base; P.mon.__created = 1; return P.mon; }
        const m = P.mon;
        for (const k of ['monsters', 'moves', 'towns', 'routes', 'hidden', 'gates', 'trainers', 'items', 'story']) if (!Array.isArray(m[k])) m[k] = base[k];
        for (const k of ['title', 'author', 'player', 'intro', 'blurb', 'rival', 'villain']) if (m[k] == null) m[k] = base[k];
        if (!m.care || typeof m.care !== 'object') m.care = base.care;
        else for (const k of ['drills', 'parts', 'sparks', 'combines', 'ranks', 'batteries', 'styles']) if (!Array.isArray(m.care[k])) m.care[k] = base.care[k];
        if (m.care.rules == null || typeof m.care.rules !== 'object') m.care.rules = base.care.rules;
        if (m.care.style == null) m.care.style = base.care.style;
        if (m.care.fallbackSpecies == null) m.care.fallbackSpecies = base.care.fallbackSpecies;
        if (m.gender == null) m.gender = base.gender;
        if (!m.romance || typeof m.romance !== 'object') m.romance = base.romance;
        else for (const k of Object.keys(base.romance)) if (m.romance[k] == null) m.romance[k] = base.romance[k];
        if (!Array.isArray(m.tms) || !m.tms.length) m.tms = base.tms;
        if (!Array.isArray(m.lore) || !m.lore.length) m.lore = base.lore;
        for (const t of m.trainers) {
            if (t.bio == null) t.bio = '';
            const dflt = base.trainers.find(x => x.id === t.id) || {};
            if (t.gender == null) t.gender = dflt.gender || '';
            for (const k of ['dating', 'tip', 'cheer']) if (t[k] == null) t[k] = dflt[k] || '';
        }
        for (const pt of ((m.care && m.care.parts) || [])) {
            if (pt.ability == null) pt.ability = 0;
            if (!pt.look || typeof pt.look !== 'object') pt.look = { eyes: -1, horns: -1, wings: -1, aura: -1, pattern: -1, tint: -1 };
            else for (const k of ['eyes', 'horns', 'wings', 'aura', 'pattern', 'tint']) if (pt.look[k] == null) pt.look[k] = -1;
            if (pt.mark == null) pt.mark = '';
        }
        if (!m.pc || typeof m.pc !== 'object') m.pc = base.pc;
        else { for (const k of ['boxes', 'slots']) if (m.pc[k] == null) m.pc[k] = base.pc[k]; if (!Array.isArray(m.pc.names) || !m.pc.names.length) m.pc.names = base.pc.names; if (m.pc.autoSort == null) m.pc.autoSort = base.pc.autoSort; }
        if (!m.weather || typeof m.weather !== 'object') m.weather = base.weather;
        else {
            if (m.weather.default == null) m.weather.default = base.weather.default;
            if (m.weather.turns == null) m.weather.turns = base.weather.turns;
            if (!Array.isArray(m.weather.kinds) || !m.weather.kinds.length) m.weather.kinds = base.weather.kinds;
        }
        for (const t of m.towns) { if (t.w == null) t.w = 24; if (t.h == null) t.h = 18; }
        for (const r of m.routes) { if (r.w == null) r.w = 26; if (r.h == null) r.h = 18; if (r.weather === undefined) r.weather = null; }
        for (const h of m.hidden) { if (h.w == null) h.w = 20; if (h.h == null) h.h = 14; if (h.weather === undefined) h.weather = null; }
        if (!m.battle || typeof m.battle !== 'object') m.battle = base.battle;
        else {
            if (!m.battle.rules || typeof m.battle.rules !== 'object') m.battle.rules = base.battle.rules;
            else for (const k of Object.keys(base.battle.rules)) if (m.battle.rules[k] == null) m.battle.rules[k] = base.battle.rules[k];
            for (const k of ['chart', 'natures', 'abilities', 'held']) if (!Array.isArray(m.battle[k]) || !m.battle[k].length) m.battle[k] = base.battle[k];
        }
        /* older projects predate the Pokemon split: fill the new per-species fields in place */
        for (const s of m.monsters) {
            if (!s.art || typeof s.art !== 'object') s.art = M.artDefaults(s);
            else { const dflt = M.artDefaults(s); for (const k of Object.keys(dflt)) if (s.art[k] == null) s.art[k] = dflt[k]; }
            if (s.spa == null) s.spa = Math.min(255, Math.max(5, Math.round(s.atk * 0.8 + s.def * 0.4)));
            if (s.sdef == null) s.sdef = Math.min(255, Math.max(5, Math.round(s.def * 0.8 + s.atk * 0.4)));
            if (s.ability == null) s.ability = D.ABILITY_BY_TYPE[s.t1] || 0;
            if (!Array.isArray(s.learn)) s.learn = [];
            if (s.evoMethod == null) s.evoMethod = 'level';
            if (s.evoItem == null) s.evoItem = 0;
            if (s.evoFriend == null) s.evoFriend = 100;
            if (s.cryptid == null) s.cryptid = (base.monsters.find(x => x.id === s.id) || {}).cryptid || '';
        }
        for (const mv of m.moves) {
            if (mv.cls == null) mv.cls = mv.power ? (D.SPECIAL_TYPES.indexOf(mv.type) >= 0 ? 1 : 0) : 2;
            if (mv.priority == null) mv.priority = 0;
        }
        if (m.startTown == null) m.startTown = base.startTown;
        if (m.dexGoal == null) m.dexGoal = 151;
        if (m.money == null) m.money = 500;
        return m;
    };
    /* a fresh, independent copy of the care layer's numbers (training, parts, sparking, tournaments) */
    M.careDefaults = function () {
        const c = D.CARE;
        return {
            style: c.style, styles: c.styles.slice(), fallbackSpecies: c.fallbackSpecies,
            rules: Object.assign({}, c.rules),
            drills: c.drills.map(r => ({ id: r[0], name: r[1], stat: r[2], gain: r[3], cost: r[4], fatigue: r[5], stress: r[6], drop: r[7], dropAmt: r[8] })),
            parts: c.parts.map(r => ({
                id: r[0], name: r[1], atk: r[2], def: r[3], spd: r[4], slots: r[5], price: r[6],
                /* the part's own battle ability, and the look it puts on the monster wearing it */
                ability: r[7] | 0, mark: r[14] || '',
                look: { eyes: r[8] == null ? -1 : r[8], horns: r[9] == null ? -1 : r[9], wings: r[10] == null ? -1 : r[10], aura: r[11] == null ? -1 : r[11], pattern: r[12] == null ? -1 : r[12], tint: r[13] == null ? -1 : r[13] }
            })),
            sparks: c.sparks.map(r => ({ a: r[0], b: r[1], species: r[2] })),
            combines: c.combines.map(r => ({ a: r[0], b: r[1], species: r[2] })),
            ranks: c.ranks.map(r => ({ id: r[0], name: r[1], level: r[2], fee: r[3], prize: r[4], species: r[5].slice() })),
            batteries: c.batteries.map(r => ({ id: r[0], name: r[1] }))
        };
    };
    /* ------------------------------------------------------------------ monster art
     * What a species looks like beyond its two cartridge bytes: the features the studio and the stronger
     * ports draw. The defaults are derived from the species itself, so all 151 arrive with their own look
     * and every one of them is editable afterwards in the Monsters tab.
     */
    M.ART_FEATURES = {
        eyes: ['Dots', 'Big', 'Narrow', 'Many', 'Single', 'Glowing'],
        horns: ['None', 'Two', 'Crown', 'Single', 'Antlers'],
        wings: ['None', 'Small', 'Feathered', 'Bat', 'Shards'],
        tail: ['None', 'Thin', 'Fluffy', 'Spiked', 'Forked'],
        limbs: ['None', 'Two arms', 'Four legs', 'Six legs', 'Tendrils'],
        pattern: ['None', 'Stripes', 'Spots', 'Belly', 'Cracks', 'Runes'],
        mouth: ['Hidden', 'Small', 'Wide', 'Fangs'],
        aura: ['None', 'Glow', 'Embers', 'Mist', 'Sparks'],
        size: ['Small', 'Normal', 'Large'],
        bulk: ['Slim', 'Normal', 'Round']
    };
    M.ART_KEYS = ['eyes', 'horns', 'wings', 'tail', 'limbs', 'pattern', 'mouth', 'aura', 'size', 'bulk'];
    M.artDefaults = function (sp) {
        let x = 2166136261 >>> 0;
        const mix = v => { x ^= (((v | 0) + 0x9e3779b9 + (x << 6) + (x >>> 2)) >>> 0); x >>>= 0; };
        for (const k of ['id', 't1', 't2', 'shape', 'hp', 'atk', 'def', 'spd', 'catch', 'tint']) mix(sp && sp[k]);
        const pick = (shift, arr) => arr[(x >>> shift) % arr.length];
        const shape = sp && sp.shape | 0, rare = num0(sp && sp.catch, 100);
        /* the tone runs from cute to terrifying: body plan first, then rarity and catch rate */
        let tone = shape <= 2 ? 0 : shape <= 6 ? 1 : shape === 7 || shape === 8 ? 2 : 3;
        if (rare <= 30) tone = 3; else if (rare <= 90 && tone < 2) tone = 2;
        return {
            eyes: tone === 0 ? pick(3, [1, 1, 0]) : tone === 1 ? pick(3, [0, 1, 2]) : tone === 2 ? pick(3, [2, 2, 3, 5]) : pick(3, [3, 4, 5, 5]),
            mouth: tone <= 1 ? pick(5, [1, 0, 1]) : tone === 2 ? pick(5, [2, 1, 2, 3]) : pick(5, [3, 3, 2, 3]),
            horns: tone === 0 ? pick(7, [0, 0, 1]) : tone === 1 ? pick(7, [0, 1, 2]) : tone === 2 ? pick(7, [1, 2, 3, 4]) : pick(7, [2, 3, 4]),
            wings: shape === 2 ? pick(9, [2, 3]) : shape === 3 ? pick(9, [1, 4]) : shape === 6 || shape === 7 ? pick(9, [1, 2, 3, 4]) : pick(9, [0, 0, 1, 4]),
            tail: shape === 4 ? 0 : pick(11, [0, 1, 2, 3, 4]),
            limbs: shape === 1 ? 2 : shape === 3 ? 3 : shape === 5 || shape === 7 || shape === 9 ? 1 : shape === 8 ? 0 : pick(13, [0, 1]),
            pattern: tone === 0 ? pick(15, [0, 1, 2]) : tone === 1 ? pick(15, [0, 1, 2, 3]) : tone === 2 ? pick(15, [1, 2, 3, 4]) : pick(15, [3, 4, 5]),
            aura: tone === 3 ? pick(17, [1, 2, 3, 4]) : rare <= 60 ? pick(17, [0, 1]) : pick(17, [0, 0, 2]),
            size: pick(19, [0, 1, 1, 2]),
            bulk: shape === 7 ? 2 : shape === 2 ? 0 : pick(21, [0, 1, 1, 2])
        };
    };
    const num0 = (v, d) => { const n = +v; return Number.isFinite(n) ? n : d; };
    /* a fresh copy of the PC storage rules and the box names */
    M.pcDefaults = function () {
        const p = D.PC;
        return { boxes: p.boxes, slots: p.slots, autoSort: p.autoSort, names: p.names.slice() };
    };
    /* a fresh copy of the romance rules (unlock, meter size, gains, gift price) */
    M.romanceDefaults = function () {
        return Object.assign({}, D.ROMANCE);
    };
    /* a fresh copy of the TM table: which machine teaches which move, and where it is handed out */
    M.tmDefaults = function () {
        return D.TMS.map(r => ({ id: r[0], name: r[1], move: r[2], source: r[3], where: r[4], price: r[5], reusable: !!r[6] }));
    };
    /* the world's history: an editable block of title and text */
    M.loreDefaults = function () {
        return D.WORLD_LORE.map(r => ({ id: r.id, title: r.title, text: r.text }));
    };
    /* the size of a Pokemon region on each console, so the studio can measure this world against it */
    M.worldConsoles = function () {
        return D.WORLD.map(c => Object.assign({}, c, {
            screen: c.screen.slice(), town: c.town.slice(), route: c.route.slice(),
            hidden: c.hidden.slice(), area: c.area.slice()
        }));
    };
    /* a fresh copy of the weather table (one row per kind, all numbers editable) */
    M.weatherDefaults = function () {
        return {
            default: 0, turns: 5,
            kinds: D.WEATHER.map(r => Object.assign({}, r, { boosts: r.boosts.slice(), weakens: r.weakens.slice(), chipSafe: r.chipSafe.slice() }))
        };
    };
    /* a fresh, independent copy of the Pokemon battle rules (matrix, natures, abilities, held items) */
    M.battleDefaults = function () {
        return {
            rules: Object.assign({}, D.BATTLE),
            chart: D.TYPECHART.map(r => r.slice()),
            natures: D.NATURES.map(r => ({ id: r[0], name: r[1], up: r[2], down: r[3] })),
            abilities: D.ABILITIES.map(r => ({ id: r[0], name: r[1], kind: r[2], amount: r[3] })),
            held: D.HELD.map(r => ({ id: r[0], name: r[1], kind: r[2], amount: r[3] }))
        };
    };
    /* three moves per species, chosen from the move table by type when the user has not picked any */
    M.movesFor = function (sp, moves) {
        if (sp.moves && sp.moves.length) return sp.moves.slice(0, 3);
        const byType = moves.filter(m => m.type === sp.t1), normal = moves.filter(m => m.type === 10 || m.type === 0);
        const pick = (arr, i) => (arr[i] || arr[0] || moves[0] || { id: 1 }).id;
        const dmg = byType.filter(m => m.power > 0).sort((a, b) => a.power - b.power), util = byType.filter(m => !m.power);
        return [pick(dmg, 0), pick(dmg, dmg.length - 1), pick(util.length ? util : normal, 0)];
    };

    /* ------------------------------------------------------------------ text pool */
    function textPool(add) {
        const list = [], seen = new Map();
        return { add: s => { s = txt(s); if (!s) return 0; if (seen.has(s)) return seen.get(s); if (list.length >= 255) return 0; list.push(s); const i = list.length; seen.set(s, i); return i; }, list };
    }
    function textSection(pool) {
        const strings = pool.list, offs = [];
        let n = 2 + strings.length * 2, body = '';
        for (const s of strings) { offs.push(n + body.length); body += s + '\0'; }
        const w = new W(n + body.length);
        w.u16(strings.length); for (const o of offs) w.u16(o);
        for (let i = 0; i < body.length; i++) w.u8(body.charCodeAt(i));
        return w.out();
    }

    /* ------------------------------------------------------------------ build */
    M.build = function (P, opts) {
        const o = opts || {}, small = !!o.small, lim = small ? M.limits.small : null;
        const mon = M.normalize(P), warnings = [];
        const take = (arr, n) => { if (arr.length > n) { warnings.push(`${arr.length} records, the ${small ? 'Game Boy Color' : 'engine'} block holds ${n}; the rest are left out.`); return arr.slice(0, n); } return arr; };
        const mons = take(mon.monsters, lim ? lim.MONS : 151);
        const moves = take(mon.moves, lim ? lim.MOVS : 64);
        const towns = take(mon.towns, lim ? lim.TOWN : 16);
        const routes = take(mon.routes, lim ? lim.ROUT : 24);
        const hidden = take(mon.hidden, lim ? lim.HIDE : 8);
        const gates = take(mon.gates, lim ? lim.GATE : 32);
        const trainers = take(mon.trainers, lim ? lim.TRNR : 48);
        const items = take(mon.items, lim ? lim.ITEM : 32);
        const story = take(mon.story, lim ? lim.STRY : 16);
        const pool = textPool();
        const loreIdx = mons.map(sp => (small ? 0 : pool.add(sp.lore || '')));
        const gateMsg = gates.map(g => (small ? 0 : pool.add(g.msg || '')));
        const storyTxt = story.map(s => pool.add(s.text || ''));
        const beforeIdx = trainers.map(t => (small ? 0 : pool.add(t.before || '')));
        const afterIdx = trainers.map(t => (small ? 0 : pool.add(t.after || '')));
        const secs = {};

        const mt = new W(M.size.META);
        mt.str(mon.title, 20).str(mon.author, 12).u8(mon.startTown | 0).u8((mon.flags && mon.flags.crests) | 0)
            .u16(mon.dexGoal | 0).u16(mon.money | 0).u16(mon.flags && mon.flags.flags || 0).u16(pool.list.length).u8(story.length).u8(0);
        secs.META = pad(mt, M.size.META).out();

        const mo = new W(mons.length * M.size.MONS);
        for (let i = 0; i < mons.length; i++) {
            const sp = mons[i], mv = M.movesFor(sp, moves);
            mo.u8((sp.id == null ? i + 1 : sp.id) & 255).str(sp.name, 10).u8(sp.t1 | 0).u8(sp.t2 | 0)
                .u8(sp.hp | 0).u8(sp.atk | 0).u8(sp.def | 0).u8(sp.spd | 0).u8(sp.catch | 0)
                .u8(sp.evoTo | 0).u8(sp.evoLv | 0).u8(sp.shape | 0).u8(sp.tint | 0).u8(0).u8(sp.rarity | 0)
                .u8(mv[0] | 0).u8(mv[1] | 0).u8(mv[2] | 0).u8(loreIdx[i]);
        }
        secs.MONS = mo.out();

        const mw = new W(moves.length * M.size.MOVS);
        for (let i = 0; i < moves.length; i++) { const m = moves[i]; mw.u8((m.id == null ? i + 1 : m.id) & 255).str(m.name, 7).u8(m.type | 0).u8(m.power | 0).u8(m.acc | 0).u8(m.pp | 0).u8(m.effect | 0).u8(m.amount | 0); }
        secs.MOVS = mw.out();

        const tw = new W(towns.length * M.size.TOWN);
        for (let i = 0; i < towns.length; i++) { const t = towns[i]; tw.u8((t.id == null ? i + 1 : t.id) & 255).str(t.name, 14).u8(M.themeId(t.theme)).u8(t.x | 0).u8(t.y | 0).u8(t.gymType | 0).u8(t.leader | 0).u8(t.shop | 0).u8(t.music | 0); for (let k = 0; k < 4; k++) tw.u8((t.warps || [])[k] | 0); pad(tw, (i + 1) * M.size.TOWN); }
        secs.TOWN = tw.out();

        const rw = new W(routes.length * M.size.ROUT);
        for (let i = 0; i < routes.length; i++) {
            const r = routes[i]; rw.u8((r.id == null ? i + 1 : r.id) & 255).str(r.name, 14).u8(r.from | 0).u8(r.to | 0).u8(M.themeId(r.theme)).u8(r.gate | 0);
            const enc = r.enc || []; rw.u8(enc.length);
            for (let k = 0; k < 4; k++) { rw.u8(enc[k] ? enc[k].species : 0); rw.u8(enc[k] ? (enc[k].lv | 0) : 0); }
            const tr = r.trainers || []; rw.u8(tr.length); for (let k = 0; k < 4; k++) rw.u8(tr[k] | 0);
            pad(rw, (i + 1) * M.size.ROUT);
        }
        secs.ROUT = rw.out();

        const hw = new W(hidden.length * M.size.HIDE);
        for (let i = 0; i < hidden.length; i++) {
            const h = hidden[i]; hw.u8((h.id == null ? i + 1 : h.id) & 255).str(h.name, 14).u8(M.themeId(h.theme)).u8(h.gate | 0);
            const enc = h.enc || []; hw.u8(enc.length);
            for (let k = 0; k < 3; k++) { hw.u8(enc[k] ? enc[k].species : 0); hw.u8(enc[k] ? (enc[k].lv | 0) : 0); }
            hw.u8(h.guardian | 0).u8(small ? 0 : pool.add(h.lore || '')); pad(hw, (i + 1) * M.size.HIDE);
        }
        secs.HIDE = hw.out();

        const gw = new W(gates.length * M.size.GATE);
        for (let i = 0; i < gates.length; i++) { const g = gates[i]; gw.u8((g.id == null ? i + 1 : g.id) & 255).str(g.name, 11).u8(g.crest | 0).u8(g.flag | 0).u8(gateMsg[i]); pad(gw, (i + 1) * M.size.GATE); }
        secs.GATE = gw.out();

        const nw = new W(trainers.length * M.size.TRNR);
        for (let i = 0; i < trainers.length; i++) {
            const t = trainers[i]; nw.u8((t.id == null ? i + 1 : t.id) & 255).str(t.name, 11).u8(t.cls == null ? 0 : (typeof t.cls === 'number' ? t.cls : 1));
            const team = t.team || []; nw.u8(team.length);
            for (let k = 0; k < 4; k++) { nw.u8(team[k] ? team[k].species : 0); nw.u8(team[k] ? (team[k].lv | 0) : 0); }
            nw.u8(t.ai | 0).u16(t.reward | 0).u8(beforeIdx[i]).u8(afterIdx[i]); pad(nw, (i + 1) * M.size.TRNR);
        }
        secs.TRNR = nw.out();

        const iw = new W(items.length * M.size.ITEM);
        for (let i = 0; i < items.length; i++) { const it = items[i]; iw.u8((it.id == null ? i + 1 : it.id) & 255).str(it.name, 7).u8(it.kind | 0).u16(it.price | 0).u8(it.effect | 0).u8(it.amount | 0); pad(iw, (i + 1) * M.size.ITEM); }
        secs.ITEM = iw.out();

        const sw = new W(story.length * M.size.STRY);
        for (let i = 0; i < story.length; i++) { const s = story[i]; sw.u8(s.id | 0).u8(s.flag | 0).u8(M.kindId(s.kind)).u8(storyTxt[i]).u8((story[i + 1] && story[i + 1].id) | 0); pad(sw, (i + 1) * M.size.STRY); }
        secs.STRY = sw.out();

        secs.TEXT = textSection(pool);
        if (small && secs.TEXT.length > M.limits.small.text) { warnings.push('Text overflow on GBC: story and lore lines were trimmed.'); secs.TEXT = secs.TEXT.slice(0, M.limits.small.text); }

        const block = M.pack(secs, small);
        return { block, sections: secs, counts: { monsters: mons.length, moves: moves.length, towns: towns.length, routes: routes.length, hidden: hidden.length, gates: gates.length, trainers: trainers.length, items: items.length, story: story.length, text: pool.list.length }, warnings, used: block.length, capacity: small ? M.capacitySmall : M.capacity, small };
    };

    /* the section table + block bytes, shared by every target */
    M.pack = function (secs, small) {
        const ids = M.sections.filter(id => secs[id] && secs[id].length);
        const hdr = small ? 14 + ids.length * 8 : 20 + ids.length * 12, align = small ? 4 : 16;
        let off = (hdr + align - 1) & ~(align - 1);
        const placed = ids.map(id => { const o = off; off = (off + secs[id].length + align - 1) & ~(align - 1); return [id, secs[id], o]; });
        const blk = new Uint8Array(off), dv = new DataView(blk.buffer);
        const magic = small ? M.magicSmall : M.magic;
        for (let i = 0; i < 8; i++) blk[i] = magic.charCodeAt(i);
        if (small) { dv.setUint16(8, M.capacitySmall, true); dv.setUint16(10, off, true); dv.setUint16(12, ids.length, true); }
        else { dv.setUint32(8, M.capacity, true); dv.setUint32(12, off, true); dv.setUint32(16, ids.length, true); }
        placed.forEach(([id, b, o], i) => {
            const rec = small ? 14 + i * 8 : 20 + i * 12;
            for (let k = 0; k < 4; k++) blk[rec + k] = id.charCodeAt(k);
            if (small) { dv.setUint16(rec + 4, o, true); dv.setUint16(rec + 6, b.length, true); }
            else { dv.setUint32(rec + 4, o, true); dv.setUint32(rec + 8, b.length, true); }
            blk.set(b, o);
        });
        return blk;
    };
    /* ------------------------------------------------------------------ patch a built block into an engine ROM */
    M.patch = function (rom, block, platform) {
        const small = M.isSmall(platform), magic = small ? M.magicSmall : M.magic;
        let at = -1;
        outer: for (let i = 0; i + 20 <= rom.length; i += small ? 2 : 4) {
            for (let k = 0; k < 8; k++) if (rom[i + k] !== magic.charCodeAt(k)) continue outer;
            const cap = small ? (rom[i + 8] | rom[i + 9] << 8) : ((rom[i + 8] | rom[i + 9] << 8 | rom[i + 10] << 16 | rom[i + 11] << 24) >>> 0);
            if (cap >= (small ? 8192 : 65536) && cap <= (small ? 32768 : 4 << 20)) { at = i; break; }
        }
        if (at < 0) throw new Error('This ROM is not a Notareal monster-RPG engine template (' + (small ? 'NRMDATA1' : 'NRGDATA1') + ' not found)');
        const cap = small ? (rom[at + 8] | rom[at + 9] << 8) : ((rom[at + 8] | rom[at + 9] << 8 | rom[at + 10] << 16 | rom[at + 11] << 24) >>> 0);
        if (block.length > cap) throw new Error('Game is too big: ' + block.length + ' bytes, this engine holds ' + cap);
        const out = Uint8Array.from(rom);
        out.fill(0, at, at + cap);
        out.set(block, at);
        if (small) { out[at + 8] = cap & 255; out[at + 9] = cap >> 8 & 255; }
        else { out[at + 8] = cap & 255; out[at + 9] = cap >> 8 & 255; out[at + 10] = cap >> 16 & 255; out[at + 11] = cap >> 24 & 255; }
        const used = small ? block.length : block.length;
        if (small) { out[at + 10] = used & 255; out[at + 11] = used >> 8 & 255; }
        else { out[at + 12] = used & 255; out[at + 13] = used >> 8 & 255; out[at + 14] = used >> 16 & 255; out[at + 15] = used >> 24 & 255; }
        return { rom: out, offset: at, capacity: cap, used: block.length };
    };
    M.isSmall = p => String(p || '').toLowerCase() === 'gbc' || String(p || '').toLowerCase() === 'gb';

    /* read a block (or a whole ROM) back: the same walk the C engines do */
    M.read = function (bytes) {
        const d = bytes, u16 = o => d[o] | d[o + 1] << 8, u32 = o => (d[o] | d[o + 1] << 8 | d[o + 2] << 16 | d[o + 3] << 24) >>> 0;
        const small = (() => { for (let i = 0; i + 14 <= d.length; i++) { if (String.fromCharCode(d[i], d[i + 1], d[i + 2], d[i + 3], d[i + 4], d[i + 5], d[i + 6], d[i + 7]) === M.magicSmall) return true; } return false; })();
        const magic = small ? M.magicSmall : M.magic;
        let at = -1;
        outer: for (let i = 0; i + 14 <= d.length; i += small ? 2 : 4) {
            for (let k = 0; k < 8; k++) if (d[i + k] !== magic.charCodeAt(k)) continue outer;
            at = i; break;
        }
        if (at < 0) throw new Error('No game-data block in these bytes');
        const capacity = small ? u16(at + 8) : u32(at + 8), used = small ? u16(at + 10) : u32(at + 12), count = small ? u16(at + 12) : u32(at + 16);
        const out = { at, capacity, used, count, small, sections: {}, sizes: {} };
        for (let i = 0; i < count; i++) {
            const rec = small ? at + 14 + i * 8 : at + 20 + i * 12;
            const id = String.fromCharCode(d[rec], d[rec + 1], d[rec + 2], d[rec + 3]);
            const off = small ? u16(rec + 4) : u32(rec + 4), size = small ? u16(rec + 6) : u32(rec + 8);
            if (off + size > d.length) continue;
            out.sections[id] = d.subarray(at + off, at + off + size); out.sizes[id] = size;
        }
        const recN = size => (size && out.sections[size] ? Math.floor(out.sections[size].length / M.size[size]) : 0);
        out.records = { monsters: recN('MONS'), moves: recN('MOVS'), towns: recN('TOWN'), routes: recN('ROUT'), hidden: recN('HIDE'), gates: recN('GATE'), trainers: recN('TRNR'), items: recN('ITEM'), story: recN('STRY') };
        const meta = out.sections.META;
        if (meta && meta.length >= 44) {
            const str = (o, n) => { let s = ''; for (let i = 0; i < n && meta[o + i]; i++) s += String.fromCharCode(meta[o + i]); return s; };
            out.meta = { title: str(0, 20), author: str(20, 12), startTown: meta[32], crests: meta[33], dexGoal: meta[34] | meta[35] << 8, money: meta[36] | meta[37] << 8, flags: meta[38] | meta[39] << 8, textCount: meta[40] | meta[41] << 8, storyCount: meta[42] };
        }
        return out;
    };
    /* the first species, town, route and trainer, decoded from the block: used by the node tests and the
       editor's preview so both read exactly what the console will read */
    M.decode = function (block) {
        const r = M.read(block), s = r.sections, str = (b, o, n) => { let v = ''; for (let i = 0; i < n && b[o + i]; i++) v += String.fromCharCode(b[o + i]); return v; };
        const first = (id, n) => (s[id] && s[id].length >= n ? s[id].subarray(0, n) : null);
        const mon = first('MONS', 28), tow = first('TOWN', 28), rt = first('ROUT', 36), tr = first('TRNR', 30), mv = first('MOVS', 14);
        return {
            meta: r.meta, records: r.records, sizes: r.sizes,
            monster: mon ? { id: mon[0], name: str(mon, 1, 10), t1: mon[11], t2: mon[12], hp: mon[13], atk: mon[14], def: mon[15], spd: mon[16], catch: mon[17], evoTo: mon[18], evoLv: mon[19], shape: mon[20], tint: mon[21], moves: [mon[24], mon[25], mon[26]] } : null,
            move: mv ? { id: mv[0], name: str(mv, 1, 7), type: mv[8], power: mv[9] } : null,
            town: tow ? { id: tow[0], name: str(tow, 1, 14), theme: tow[15], x: tow[16], y: tow[17], gymType: tow[18], leader: tow[19], shop: tow[20] } : null,
            route: rt ? { id: rt[0], name: str(rt, 1, 14), from: rt[15], to: rt[16], theme: rt[17], gate: rt[18], enc: [rt[20], rt[21], rt[22], rt[23]] } : null,
            trainer: tr ? { id: tr[0], name: str(tr, 1, 11), teamN: tr[13], team: [tr[14], tr[15], tr[16], tr[17]] } : null
        };
    };

    /* ------------------------------------------------------------------ preflight for the Build tab */
    M.ROMS = { gbc: 'gbc_mon', gba: 'gba_mon', nds: 'nds_mon', n64: 'n64_mon', psx: 'psx_mon' };
    M.verify = function (P) {
        const m = M.normalize(P), out = [], add = (id, label, status, detail) => out.push({ id, label, status, detail });
        const spIds = new Set(), townIds = new Set(), trIds = new Set(), gateIds = new Set();
        m.monsters.forEach(s => spIds.add(s.id)); m.towns.forEach(t => townIds.add(t.id)); m.trainers.forEach(t => trIds.add(t.id)); m.gates.forEach(g => gateIds.add(g.id));
        add('dex', 'Dex size', m.monsters.length >= 151 ? 'pass' : 'warn', m.monsters.length + ' of 151 species' + (m.dexGoal && m.dexGoal > m.monsters.length ? ' (goal ' + m.dexGoal + ')' : ''));
        add('unique', 'Species ids and names unique', (spIds.size === m.monsters.length && new Set(m.monsters.map(s => s.name)).size === m.monsters.length) ? 'pass' : 'fail', 'Duplicates would break the dex, the party and the box.');
        const badEvo = m.monsters.filter(s => s.evoTo && !spIds.has(s.evoTo));
        add('evo', 'Every evolution points at a real species', badEvo.length ? 'fail' : 'pass', badEvo.length ? badEvo.map(s => s.name).join(', ') : 'All ' + m.monsters.filter(s => s.evoTo).length + ' evolutions resolve.');
        const towns = m.towns.map(t => t.id);
        const badTown = m.routes.filter(r => !towns.includes(r.from) || !towns.includes(r.to));
        add('routes', '8 towns, 16 routes', (m.towns.length === 8 && m.routes.length === 16) ? 'pass' : 'warn', m.towns.length + ' towns, ' + m.routes.length + ' routes' + (badTown.length ? '; ' + badTown.length + ' routes point at a missing town' : ''));
        add('hidden', '4 hidden areas', m.hidden.length === 4 ? 'pass' : 'warn', m.hidden.map(h => h.name).join(', '));
        const badEnc = [...m.routes, ...m.hidden].flatMap(r => (r.enc || []).filter(e => !spIds.has(e.species)));
        add('enc', 'Encounters reference real species', badEnc.length ? 'fail' : 'pass', badEnc.length ? badEnc.length + ' encounter rows point at a missing species.' : 'All encounter tables resolve.');
        const badTeam = m.trainers.flatMap(t => (t.team || []).filter(x => !spIds.has(x.species)));
        add('teams', 'Trainer teams reference real species', badTeam.length ? 'fail' : 'pass', badTeam.length ? badTeam.length + ' team slots point at a missing species.' : m.trainers.length + ' trainers, all teams resolve.');
        const badGate = m.gates.filter(g => g.flag && !m.story.some(s => s.flag === g.flag));
        add('gates', 'Gates lead somewhere', badGate.length ? 'warn' : 'pass', badGate.length ? badGate.map(g => g.name).join(', ') + ' ask for a story flag nothing sets.' : m.gates.length + ' gates, ' + m.gates.filter(g => g.crest).length + ' need crests and ' + m.gates.filter(g => g.flag).length + ' need story items.');
        const badRouteTr = m.routes.flatMap(r => (r.trainers || []).filter(id => !trIds.has(id)));
        add('tr', 'Route trainers exist', badRouteTr.length ? 'fail' : 'pass', badRouteTr.length ? 'Unknown trainer ids: ' + badRouteTr.join(', ') : 'All route trainers are in the trainer table.');
        add('start', 'Starting town', townIds.has(m.startTown) ? 'pass' : 'fail', 'Starts in ' + ((m.towns.find(t => t.id === m.startTown) || {}).name || 'nowhere'));
        add('story', 'Story beats', m.story.length >= 8 ? 'pass' : 'warn', m.story.length + ' beats, ' + m.story.filter(s => /crest|league|clear/.test(String(s.kind))).length + ' tied to progression.');
        const built = M.build(P, {});
        add('size', 'Data fits the engines', built.used <= built.capacity ? 'pass' : 'fail', Math.round(built.used / 1024) + ' KB of ' + Math.round(built.capacity / 1024) + ' KB (GBC holds ' + Math.round(M.capacitySmall / 1024) + ' KB)');
        return { ok: !out.some(c => c.status === 'fail'), checks: out, counts: built.counts, used: built.used };
    };
    root.NRMon = M;
    if (typeof module !== 'undefined' && module.exports) module.exports = M;
})(typeof window !== 'undefined' ? window : globalThis);
