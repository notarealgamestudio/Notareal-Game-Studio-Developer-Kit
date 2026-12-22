/* nrlifeedit.js - the Friendship Bracelets game as an editable 3D world.
 *
 * kit/nrlife_data.js generates the town (8 districts, 52 people, 305 parts, 150 patterns) and holds
 * the tables the sim reads (jewelry types, venues/rent, events, commissions, rivals, chapters,
 * endings, circles). This module turns all of it into one editable object on the project
 * (P.bracelet.life), and builds the 3D town level (P.level3d) the DS / N64 / PSX world engine plays:
 * every district is a plaza with its shops, every one of the 52 people stands in their home district,
 * and each district has a gathering spot to collect. The jewelry bench stays the tool; the game is
 * the walkable town.
 *
 *   E.seed(seed)          -> editable copy of the generated town + the tables
 *   E.ensure(P)           -> create or repair P.bracelet.life, return it
 *   E.get(P)              -> P.bracelet.life or null
 *   E.fix(life, P)        -> fill/clamp/repair
 *   E.world(life, seed)   -> the object NRLife.create uses (edits over generated, geometry kept)
 *   E.tables(life)        -> LD-shaped tables the sim reads (TYPES, VENUES, WEEKLY, ...)
 *   E.level(life)         -> { half, spawn, yaw, objs } for NRWorld3D.build (P.level3d)
 */
(function (root) {
    'use strict';
    const node = typeof module !== 'undefined' && typeof require !== 'undefined';
    const LD = root.NRLifeData || (node ? require('./nrlife_data.js') : null);
    const E = {}; E.VER = 1;
    const clone = o => JSON.parse(JSON.stringify(o));
    const num = (v, d, lo, hi) => { const n = +v; return isFinite(n) ? Math.max(lo, Math.min(hi, n)) : d; };
    const txt = (v, n) => String(v == null ? '' : v).replace(/\s+/g, ' ').trim().slice(0, n);
    const rgb15 = c => (c[0] >> 3) | (c[1] >> 3) << 5 | (c[2] >> 3) << 10;
    const rgb3 = (a, d) => (Array.isArray(a) ? [0, 1, 2].map(i => num(a[i], d[i], 0, 255)) : d.slice());
    const HAIRS = ['short', 'ponytail', 'long', 'bun', 'curly', 'bob', 'braids', 'twin', 'wavy', 'buzz', 'bald'];
    const SKINS = ['pale', 'fair', 'tan', 'brown', 'dark'];
    const SKIN_RGB = { pale: [236, 206, 186], fair: [226, 186, 156], tan: [200, 146, 108], brown: [150, 98, 66], dark: [96, 62, 44] };
    const PART_KINDS = ['bead', 'letter', 'cord', 'charm', 'stone', 'metal'];
    /* dialogue: same shape as LD.LINES, every line trimmed, a missing line keeps the generated one (the DS game and the browser game both read it) */
    const linesFix = l => {
        const B = LD.LINES, s = l && typeof l === 'object' ? l : {}, one = (v, d, n) => txt(v, n) || d;
        return {
            stage: B.stage.map((row, i) => row.map((def, k) => one(((s.stage || [])[i] || [])[k], def, 60))),
            trait: Object.keys(B.trait).reduce((o, k) => (o[k] = one((s.trait || {})[k], B.trait[k], 80), o), {}),
            gift: Object.keys(B.gift).reduce((o, k) => (o[k] = B.gift[k].map((def, i) => one(((s.gift || {})[k] || [])[i], def, 60)), o), {}),
            remember: B.remember.map((def, i) => one((s.remember || [])[i], def, 60)),
            circle: Object.keys(B.circle).reduce((o, k) => (o[k] = one((s.circle || {})[k], B.circle[k], 80), o), {}),
            ask: B.ask.map((def, i) => one((s.ask || [])[i], def, 60))
        };
    };
    E.HAIRS = HAIRS; E.SKINS = SKINS; E.PART_KINDS = PART_KINDS;

    const DESIGNS = { square: 'Friendship Square design', bead: 'Beadwork showcase design', arts: 'Gallery collection design', fashion: 'Runway statement design', boardwalk: 'Seashell summer design', old: 'Vintage heirloom design', mall: 'Market day design', row: 'Signature collection design' };

    /* the town's own look: packed into the world3d header (sky and ground) and shown by the browser preview */
    E.WORLDS = {
        spring: { name: 'Friendship spring', skyTop: '#7ab8e8', skyBottom: '#d8ecf8', ground: '#6aa85a' },
        market: { name: 'Market day', skyTop: '#e8b86a', skyBottom: '#f8e2b8', ground: '#b89a6a' },
        runway: { name: 'Runway night', skyTop: '#1a1428', skyBottom: '#5a3a6a', ground: '#3a3448' }
    };
    const hex = v => /^#[0-9a-f]{6}$/i.test(v || '') ? String(v).toLowerCase() : '';
    const hexRgb = h => [parseInt(h.slice(1, 3), 16) || 100, parseInt(h.slice(3, 5), 16) || 100, parseInt(h.slice(5, 7), 16) || 100];
    /* the town data has no sex column; a name ending in a/e/i/y is a good default and the panel can change it */
    const sexOf = n => /[aeiy]$/i.test(String(n || '').split(' ')[0] || '') && !/^(Mr|Mrs|Ms|Dr)\./i.test(String(n || '')) ? 'f' : 'm';
    const worldDefault = () => Object.assign({ preset: 'spring', health: 100 }, E.WORLDS.spring);
    const worldFix = w => {
        const o = w && typeof w === 'object' ? w : {}, preset = E.WORLDS[o.preset] ? o.preset : 'spring', base = E.WORLDS[preset];
        return { preset, skyTop: hex(o.skyTop) || base.skyTop, skyBottom: hex(o.skyBottom) || base.skyBottom, ground: hex(o.ground) || base.ground, health: num(o.health, 100, 1, 100) };
    };
    E.seed = seed => {
        const w = LD.build(seed || 7);
        return {
            ver: E.VER, world: worldDefault(),
            districts: w.districts.map(d => ({ id: d.id, n: d.n, about: d.about, open: d.open || 0, music: d.music || 'town', col: (d.col || [200, 190, 160]).slice(0, 3), shops: (d.shops || []).map(s => s[1]), design: DESIGNS[d.id] || (d.n + ' design'), skin: 'plain' })),
            npcs: w.npcs.map((n, i) => ({ id: n.id, n: n.n, circle: n.circle, age: n.age, career: n.career, about: n.about,             styles: (n.styles || []).slice(0, 3), traits: (n.traits || []).slice(0, 3), home: n.home, birthday: n.birthday, major: !!n.major, look: (sexOf(n.n) === 'f' ? ['woman_red', 'woman_green', 'girl'] : ['man_blue', 'man_worker', 'man_guard'])[i % 3], sex: sexOf(n.n), role: 'wander', body: 'average', outfit: 'tshirt',
                skin: SKINS.includes(n.skin) ? n.skin : 'tan', hair: (n.looks && n.looks.hair) || 'short', hairCol: ((n.looks && n.looks.hairCol) || [24, 18, 14]).slice(0, 3), shirt: ((n.looks && n.looks.shirt) || [120, 190, 230]).slice(0, 3), pants: ((n.looks && n.looks.pants) || [60, 60, 90]).slice(0, 3) })),
            buildings: w.buildings.map(b => ({ id: b.id, n: b.n, kind: b.kind, district: b.district })),
            lines: linesFix(LD.LINES),
            types: LD.TYPES.map(t => ({ id: t.id, n: t.n, tier: t.tier, base: t.base, labor: t.labor, slots: (t.slots || [10, 20]).slice(0, 2), tags: (t.tags || []).slice(0, 4) })),
            comps: w.comps.map(c => ({ id: c.id, n: c.n, kind: c.kind, tier: c.tier, rgb: (c.rgb || [200, 200, 200]).slice(0, 3), v: c.v, st: (c.st || []).slice(0, 4), letter: c.letter || '' })),
            patterns: w.patterns.map(p => ({ id: p.id, n: p.n, struct: p.struct, palette: p.palette })),
            venues: LD.VENUES.map(v => ({ id: v.id, n: v.n, stage: v.stage, rent: v.rent, traffic: v.traffic, cap: v.cap, about: v.about })),
            weekly: LD.WEEKLY.map(e => ({ id: e.id, n: e.n, wd: e.wd, from: e.from, to: e.to, at: e.at, circle: e.circle || '', kind: e.kind })),
            seasonal: LD.SEASONAL.map((e, i) => ({ id: 'seas_' + i, season: e.season, day: e.day, n: e.n, theme: e.theme, kind: e.kind })),
            commissions: LD.COMMISSION_KINDS.map(k => ({ id: k.id, n: k.n, count: k.count, type: k.type || null, budget: (k.budget || [20, 40]).slice(0, 2), days: k.days, q: k.q, rep: k.rep, circles: (k.circles || []).slice(0, 4) })),
            rivals: LD.RIVALS.map(r => ({ id: r.id, n: r.n, about: r.about, skill: r.skill, themes: (r.themes || []).slice(0, 2) })),
            chapters: LD.CHAPTERS.map(c => ({ n: c.n, goal: c.goal })),
            endings: LD.ENDINGS.map(e => ({ id: e.id, n: e.n, about: e.about })),
            circles: LD.CIRCLES.map(c => ({ id: c.id, n: c.n, about: c.about, styles: (c.styles || []).slice(0, 4), home: c.home, hang: c.hang, skill: c.skill, perk: c.perk, teaches: c.teaches }))
        };
    };

    E.get = P => (P && P.bracelet && P.bracelet.life) || null;
    E.ensure = P => { if (!P.bracelet) P.bracelet = {}; P.bracelet.life = E.fix(P.bracelet.life || E.seed((P.bracelet.cfg || {}).seed || 7), P); return P.bracelet.life; };
    E.set = (P, life) => { if (!P.bracelet) P.bracelet = {}; P.bracelet.life = E.fix(life, P); return P.bracelet.life; };

    const distIds = () => LD.DISTRICTS.map(d => d.id);
    const circleIds = () => LD.CIRCLES.map(c => c.id);
    const styleIds = () => LD.STYLES;
    const structIds = () => Object.keys(LD.STRUCT);
    const paletteIds = () => Object.keys(LD.PALETTES);

    const LISTS = ['districts', 'npcs', 'buildings', 'types', 'comps', 'patterns', 'venues', 'weekly', 'seasonal', 'commissions', 'rivals', 'chapters', 'endings', 'circles'];
    E.fix = (life, P) => {
        const seed = typeof P === 'number' ? P : (((P && P.bracelet && P.bracelet.cfg) || {}).seed || 7);
        const o = life && typeof life === 'object' ? clone(life) : {};
        /* the generated town is only built when a list is missing: fixing a complete world does not regenerate 450 objects */
        const missing = LISTS.some(k => !Array.isArray(o[k]) || !o[k].length) || !o.lines || typeof o.lines !== 'object';
        const d = missing ? E.seed(seed) : { districts: [], npcs: [], buildings: [], types: [], comps: [], patterns: [], venues: [], weekly: [], seasonal: [], commissions: [], rivals: [], chapters: [], endings: [], circles: [], lines: null };
        const L = { ver: E.VER, world: worldFix(o.world) }, DL = distIds(), CL = circleIds(), ST = styleIds(), typeIds = LD.TYPES.map(t => t.id);
        L.districts = (Array.isArray(o.districts) && o.districts.length ? o.districts : d.districts).map((x, i) => ({ id: x.id || (d.districts[i] && d.districts[i].id) || 'district' + i, n: txt(x.n, 28) || 'District ' + (i + 1), about: txt(x.about, 160), open: num(x.open, 0, 0, 999), music: txt(x.music, 16) || 'town', col: (Array.isArray(x.col) ? x.col.slice(0, 3) : [200, 190, 160]).map(v => num(v, 190, 0, 255)), shops: (Array.isArray(x.shops) ? x.shops : []).slice(0, 8).map(s => txt(s, 28)), design: txt(x.design, 40) || 'New design', skin: txt(x.skin, 32) || 'plain', poster: txt(x.poster, 32), roof: txt(x.roof, 32) }));
        L.npcs = (Array.isArray(o.npcs) && o.npcs.length ? o.npcs : d.npcs).map((x, i) => ({
            id: x.id || (d.npcs[i] && d.npcs[i].id) || 'npc' + i, n: txt(x.n, 28) || 'Person ' + (i + 1), circle: CL.includes(x.circle) ? x.circle : CL[0],
            age: txt(x.age, 14) || 'adult', career: txt(x.career, 40), about: txt(x.about, 160),
            styles: (Array.isArray(x.styles) ? x.styles : []).filter(s => ST.includes(s)).slice(0, 3),
            traits: (Array.isArray(x.traits) ? x.traits : []).slice(0, 3).map(t => txt(t, 16)).filter(Boolean),
            home: DL.includes(x.home) ? x.home : DL[0], birthday: Math.round(num(x.birthday, 1, 1, 112)), major: !!x.major,
            look: txt(x.look, 24) || ((x.sex === 'f' || (!x.sex && sexOf(x.n) === 'f')) ? ['woman_red', 'woman_green', 'girl'] : ['man_blue', 'man_worker', 'man_guard'])[i % 3],
            sex: x.sex === 'f' || (!x.sex && sexOf(x.n) === 'f') ? 'f' : 'm', role: txt(x.role, 16) || 'wander',
            body: txt(x.body, 16) || 'average', outfit: txt(x.outfit, 16) || 'tshirt',
            skin: SKINS.includes(x.skin) ? x.skin : 'tan', hair: HAIRS.includes(x.hair) ? x.hair : 'short',
            hairCol: rgb3(x.hairCol, [24, 18, 14]), shirt: rgb3(x.shirt, [120, 190, 230]), pants: rgb3(x.pants, [60, 60, 90])
        }));
        L.types = (Array.isArray(o.types) && o.types.length ? o.types : d.types).map((x, i) => ({
            id: x.id || (d.types[i] && d.types[i].id) || 'type' + i, n: txt(x.n, 30) || 'Type ' + (i + 1), tier: Math.round(num(x.tier, 0, 0, 3)),
            base: num(x.base, 2, 0, 9999), labor: num(x.labor, 40, 0, 600),
            slots: [num((x.slots || [])[0], 10, 1, 40), num((x.slots || [])[1], 20, 1, 40)].sort((a, b) => a - b),
            tags: (Array.isArray(x.tags) ? x.tags : []).filter(t => ST.includes(t)).slice(0, 4)
        }));
        L.comps = (Array.isArray(o.comps) && o.comps.length ? o.comps : d.comps).map((x, i) => ({
            id: x.id || (d.comps[i] && d.comps[i].id) || 'comp' + i, n: txt(x.n, 32) || 'Part ' + (i + 1), kind: PART_KINDS.includes(x.kind) ? x.kind : 'bead', letter: txt(x.letter, 1).toUpperCase(),
            tier: Math.round(num(x.tier, 0, 0, 3)), rgb: (Array.isArray(x.rgb) ? x.rgb.slice(0, 3) : [200, 200, 200]).map(v => num(v, 200, 0, 255)),
            v: num(x.v, 0.2, 0.01, 999), st: (Array.isArray(x.st) ? x.st : []).map(t => txt(t, 16)).filter(Boolean).slice(0, 4)
        }));
        L.patterns = (Array.isArray(o.patterns) && o.patterns.length ? o.patterns : d.patterns).map((x, i) => ({
            id: x.id || (d.patterns[i] && d.patterns[i].id) || 'pat' + i, n: txt(x.n, 32) || 'Pattern ' + (i + 1),
            struct: structIds().includes(x.struct) ? x.struct : structIds()[0], palette: paletteIds().includes(x.palette) ? x.palette : paletteIds()[0]
        }));
        L.venues = (Array.isArray(o.venues) && o.venues.length ? o.venues : d.venues).map((x, i) => ({ id: x.id || (d.venues[i] && d.venues[i].id) || 'venue' + i, n: txt(x.n, 26) || 'Venue ' + (i + 1), stage: Math.round(num(x.stage, i + 1, 1, 6)), rent: num(x.rent, 0, 0, 99999), traffic: Math.round(num(x.traffic, 1, 0, 500)), cap: Math.round(num(x.cap, 2, 1, 500)), about: txt(x.about, 160) }));
        L.weekly = (Array.isArray(o.weekly) && o.weekly.length ? o.weekly : d.weekly).map((x, i) => ({ id: x.id || 'weekly' + i, n: txt(x.n, 32) || 'Event ' + (i + 1), wd: Math.round(num(x.wd, 0, 0, 6)), from: Math.round(num(x.from, 10, 0, 23)), to: Math.round(num(x.to, 18, 0, 23)), at: txt(x.at, 24) || 'square', circle: CL.includes(x.circle) ? x.circle : '', kind: txt(x.kind, 12) || 'social' }));
        L.seasonal = (Array.isArray(o.seasonal) && o.seasonal.length ? o.seasonal : d.seasonal).map((x, i) => ({ id: x.id || 'seas_' + i, season: num(x.season, 0, 0, 3), day: num(x.day, 1, 1, 28), n: txt(x.n, 32) || 'Season event ' + (i + 1), theme: ST.includes(x.theme) ? x.theme : 'colorful', kind: txt(x.kind, 12) || 'festival' }));
        L.commissions = (Array.isArray(o.commissions) && o.commissions.length ? o.commissions : d.commissions).map((x, i) => { const c = { id: x.id || 'job' + i, n: txt(x.n, 64) || 'Commission ' + (i + 1), count: Math.round(num(x.count, 1, 1, 20)), budget: [num((x.budget || [])[0], 20, 0, 99999), num((x.budget || [])[1], 40, 0, 99999)].sort((a, b) => a - b), days: Math.round(num(x.days, 5, 1, 60)), q: Math.round(num(x.q, 30, 0, 100)), rep: Math.round(num(x.rep, 0, 0, 999)), circles: (Array.isArray(x.circles) ? x.circles : []).filter(c => CL.includes(c)).slice(0, 4) }; if (x.type !== undefined) c.type = x.type && typeIds.includes(x.type) ? x.type : null; return c; });
        L.rivals = (Array.isArray(o.rivals) && o.rivals.length ? o.rivals : d.rivals).map((x, i) => ({ id: x.id || 'rival' + i, n: txt(x.n, 28) || 'Rival ' + (i + 1), about: txt(x.about, 120), skill: num(x.skill, 5, 0, 10), themes: (Array.isArray(x.themes) ? x.themes : []).filter(t => ST.includes(t)).slice(0, 2) }));
        L.chapters = (Array.isArray(o.chapters) && o.chapters.length ? o.chapters : d.chapters).map((x, i) => ({ n: txt(x.n, 32) || 'Chapter ' + (i + 1), goal: txt(x.goal, 200) }));
        L.endings = (Array.isArray(o.endings) && o.endings.length ? o.endings : d.endings).map((x, i) => ({ id: x.id || 'end' + i, n: txt(x.n, 32) || 'Ending ' + (i + 1), about: txt(x.about, 120) }));
        L.circles = (Array.isArray(o.circles) && o.circles.length ? o.circles : d.circles).map((x, i) => ({ id: x.id || 'circle' + i, n: txt(x.n, 30) || 'Circle ' + (i + 1), about: txt(x.about, 140), styles: (Array.isArray(x.styles) ? x.styles : []).filter(t => ST.includes(t)).slice(0, 4), home: DL.includes(x.home) ? x.home : DL[0], hang: txt(x.hang, 24), skill: txt(x.skill, 16), perk: txt(x.perk, 80), teaches: txt(x.teaches, 80) }));
        L.buildings = (Array.isArray(o.buildings) && o.buildings.length ? o.buildings : d.buildings).map((x, i) => ({
            id: x.id || (d.buildings[i] && d.buildings[i].id) || 'bldg' + i, n: txt(x.n, 28) || 'Shop ' + (i + 1), kind: txt(x.kind, 12) || 'shop', district: DL.includes(x.district) ? x.district : DL[0]
        }));
        L.lines = linesFix(o.lines || d.lines);
        return L;
    };

    /* generated geometry (plate positions, doorways, schedules) stays; the editable fields win */
    const worldOf = (L, seed) => {
        const w = LD.build(seed || 7);
        const pick = (g, x, keys) => { const o = Object.assign({}, g); for (const k of keys) if (x[k] !== undefined) o[k] = x[k]; return o; };
        const dm = new Map(L.districts.map(d => [d.id, d])), bm = new Map((L.buildings || []).map(b => [b.id, b.n]));
        const districts = w.districts.filter(d => dm.has(d.id)).map(d => pick(d, dm.get(d.id), ['n', 'about', 'open', 'music']));
        const keep = new Set(districts.map(d => d.id));
        const buildings = w.buildings.filter(b => keep.has(b.district)).map(b => { const d = dm.get(b.district), o = d ? Object.assign({}, b, { open: d.open }) : Object.assign({}, b); if (bm.get(b.id)) o.n = bm.get(b.id); return o; });
        const npcs = L.npcs.map(n => { const g = w.npcs.find(x => x.id === n.id); if (!g) return Object.assign({ idx: 0, mood: 'content', skills: {}, gifts: {}, secret: '', goal: '', looks: {}, work: 'square', hang: 'cafe', weekday: [], weekend: [], links: [], arc: '' }, n);
            const o = pick(g, n, ['n', 'circle', 'age', 'career', 'about', 'styles', 'traits', 'home', 'birthday', 'major']);
            o.sex = n.sex === 'f' || n.sex === 'm' ? n.sex : sexOf(n.n);
            o.skin = SKINS.includes(n.skin) ? n.skin : g.skin;
            o.looks = Object.assign({}, g.looks, { hair: n.hair || g.looks.hair, hairCol: n.hairCol || g.looks.hairCol, shirt: n.shirt || g.looks.shirt, pants: n.pants || g.looks.pants });
            if (SKIN_RGB[o.skin]) o.looks.skin = SKIN_RGB[o.skin].slice();
            return o; });
        return { districts, buildings, npcs, comps: L.comps, patterns: L.patterns };
    };

    /* LD-shaped tables so nrlife.js reads the edited numbers without changes at every call site */
    const tablesOf = L => {
        const byId = (base, rows) => { const m = new Map(base.map(x => [x.id, x])); return rows.map(x => Object.assign({}, m.get(x.id) || {}, x)); };
        return {
            TYPES: byId(LD.TYPES, L.types),
            VENUES: byId(LD.VENUES, L.venues),
            WEEKLY: L.weekly.map(x => ({ id: x.id, n: x.n, wd: x.wd, from: x.from, to: x.to, at: x.at, circle: x.circle || null, kind: x.kind })),
            SEASONAL: L.seasonal.map(x => ({ season: x.season, day: x.day, n: x.n, theme: x.theme, kind: x.kind })),
            COMMISSION_KINDS: byId(LD.COMMISSION_KINDS, L.commissions),
            RIVALS: L.rivals,
            CHAPTERS: L.chapters,
            ENDINGS: L.endings,
            CIRCLES: byId(LD.CIRCLES, L.circles),
            LINES: L.lines,
            STYLES: LD.STYLES
        };
    };

    E.world = (life, seed) => worldOf(E.fix(life, seed), seed);
    E.tables = (life, seed) => tablesOf(E.fix(life, seed));
    /* one repair, one world and one set of tables: NRLife.create used to fix the whole town twice */
    E.resolve = (life, seed) => { const L = E.fix(life, seed); return { life: L, world: worldOf(L, seed), tables: tablesOf(L) }; };

    /* ---------------- the 3D town: what the DS / N64 / PSX world engine walks around in ----------------
       Eight plazas in a 4 x 2 grid, each with its venue and two shops; all 52 people stand in the
       district they live in and each district has a gathering spot to collect. The bench/studio are
       the venue buildings, so the game world is the town the jewelry game happens in. */

    /* ---------------- the campaign: reputation gates, designs and the final contest ----------------
       Districts open on reputation (the fashion district at 25, Jewelry Row at 60). Each district holds one
       design; the Row's final contest is the last rival, and it needs all eight designs and 60 reputation.
       E.simulate walks a legal route and fails honestly when a gate can never open. */
    const finalDistrict = L => L.districts.find(d => d.id === 'row') || L.districts.slice().sort((a, b) => (b.open || 0) - (a.open || 0))[0] || null;
    const bestRival = L => L.rivals.slice().sort((a, b) => (b.skill || 0) - (a.skill || 0))[0] || null;
    const campaignOf = L => {
        const finalD = finalDistrict(L);
        const districts = L.districts.map(d => ({
            id: d.id, name: d.n, final: finalD && d.id === finalD.id, requires: { rep: d.open || 0 },
            objectives: [{ id: d.id + ':design', kind: 'design', name: d.design || (d.n + ' design'), area: d.id }]
        }));
        const objectives = districts.flatMap(d => d.objectives);
        const finalRival = bestRival(L);
        return { districts, objectives, finalArea: finalD ? finalD.id : null, finalRival, commissions: L.commissions, weekly: L.weekly, seasonal: L.seasonal };
    };
    E.campaign = (life, seed) => campaignOf(E.fix(life, seed));
    E.canEnter = (state, district) => (state.rep || 0) >= district.requires.rep;
    E.simulate = (life, seed) => {
        const L = E.fix(life, seed), camp = campaignOf(L), state = { rep: 0, cash: 0, designs: [], commissions: 0, won: false, rivalBeaten: false }, steps = [], done = new Set(), jobs = new Set();
        let progress = true, guard = 0;
        while (progress && guard++ < 60) {
            progress = false;
            for (const d of camp.districts) {
                if (done.has(d.id) || !E.canEnter(state, d)) continue;
                state.rep += 4; steps.push({ district: d.id, what: 'travel', rep: 4 });
                for (const c of L.commissions) {
                    if (jobs.has(c.id) || state.rep < 5) continue;
                    jobs.add(c.id); state.commissions++; state.rep += c.rep || 4; state.cash += c.budget ? c.budget[0] : 0;
                    steps.push({ district: d.id, what: 'commission', commission: c.n, rep: c.rep || 4 });
                }
                for (const o of d.objectives) { state.designs.push(o.id); steps.push({ district: d.id, what: 'design', objective: o.name }); }
                if (d.final) {
                    state.rivalBeaten = !!camp.finalRival;
                    state.won = state.rivalBeaten && state.designs.length === camp.objectives.length && state.rep >= d.requires.rep;
                    steps.push({ district: d.id, what: 'final contest', rival: camp.finalRival ? camp.finalRival.n : '', won: state.won });
                }
                done.add(d.id); progress = true;
            }
        }
        const stuck = camp.districts.filter(d => !done.has(d.id)).map(d => ({ district: d.id, name: d.name, needs: d.requires, rep: state.rep }));
        if (!state.won && done.has(camp.finalArea)) stuck.push({ district: camp.finalArea, name: 'Final contest', needs: { designs: camp.objectives.length, rep: (camp.districts.find(d => d.id === camp.finalArea) || {}).requires.rep, rival: camp.finalRival ? camp.finalRival.n : null }, rep: state.rep });
        return { ok: state.won, steps, state, stuck, objectives: camp.objectives.length };
    };

    E.SPACING = 46;
    E.level = (life, seed) => {
        const L = E.fix(life, seed), objs = [], cols = 4, half = 96, W = L.world;
        const at = i => ({ x: (i % cols - (cols - 1) / 2) * E.SPACING, z: (Math.floor(i / cols) - .5) * (E.SPACING + 8) });
        L.districts.forEach((d, i) => {
            const p = at(i), col = d.col || [200, 190, 160];
            objs.push({ t: 'building', x: p.x, z: p.z - 13, w: 20, d: 12, h: 8, col, skin: d.skin || 'plain', poster: d.poster || undefined, roof: d.roof || undefined });
            (d.shops || []).slice(0, 2).forEach((s, k) => objs.push({ t: 'building', x: p.x + (k ? 12 : -12), z: p.z + 4, w: 8, d: 8, h: 5, col: col.map(v => Math.max(0, v - 40)), skin: d.skin || 'plain' }));
            objs.push({ t: 'prop', id: 'lamp', x: p.x - 7, z: p.z + 8 }, { t: 'prop', id: 'bench', x: p.x + 7, z: p.z + 8 }, { t: 'prop', id: 'sign', x: p.x, z: p.z + 11 });
            const mine = L.npcs.filter(n => n.home === d.id), ring = Math.max(4, Math.min(11, 3 + mine.length * .8));
            mine.forEach((n, k) => { const a = k / Math.max(1, mine.length) * 6.283; objs.push({ t: 'npc', x: p.x + Math.cos(a) * ring, z: p.z + Math.sin(a) * ring, name: n.n, role: n.role || 'wander', line: n.career || n.about, look: n.look, sex: n.sex, body: n.body, outfit: n.outfit }); });
            objs.push({ t: 'star', x: p.x, z: p.z + 2, name: d.design || (d.n + ' design') });   // design objective
        });
        /* anyone whose home district was removed still appears, in the square */
        const known = new Set(L.districts.map(d => d.id)), orphans = L.npcs.filter(n => !known.has(n.home));
        orphans.slice(0, 12).forEach((n, k) => objs.push({ t: 'npc', x: -20 + k * 3, z: 40, name: n.n, role: n.role || 'wander', look: n.look, sex: n.sex, body: n.body, outfit: n.outfit }));
        const finalD = finalDistrict(L), fi = L.districts.indexOf(finalD);
        if (fi >= 0) { const p = at(fi); objs.push({ t: 'boss', x: p.x + 2, z: p.z + 6 }); }
        const objectives = L.districts.map((d, i) => { const p = at(i); return { id: d.id + ':design', kind: 'design', name: d.design || (d.n + ' design'), area: d.id, areaName: d.n, x: p.x, z: p.z + 2 }; });
        const gates = L.districts.filter(d => (d.open || 0) > 0).map(d => ({ area: d.id, name: d.n, rep: d.open || 0, x: at(L.districts.indexOf(d)).x, z: at(L.districts.indexOf(d)).z + 13 }));
        const finalRival = bestRival(L) || { n: 'Rival', skill: 5 };
        const boss = { name: String(finalRival.n).toUpperCase().slice(0, 31), hp: 420 + (finalRival.skill || 5) * 30, sh: 0, spd: 30, dmg: 13, cd: 48, burst: 2, acc: 36, score: 4000, scale: 160, range: 14, col: [200, 110, 160] };
        const etypes = [
            { name: 'shopper', hp: 50, sh: 0, spd: 24, dmg: 5, cd: 60, burst: 1, acc: 30, score: 80, scale: 100, range: 11, col: [180, 150, 120] },
            { name: 'critic', hp: 90, sh: 0, spd: 26, dmg: 8, cd: 55, burst: 1, acc: 33, score: 150, scale: 110, range: 12, col: [150, 120, 180] },
            { name: 'rival jeweler', hp: 160, sh: 0, spd: 28, dmg: 10, cd: 50, burst: 2, acc: 36, score: 240, scale: 115, range: 13, col: [120, 140, 200] },
            boss
        ];
        const weapons = [{ name: 'TOOL KIT', dmg: 11, rate: 11, mag: 10, pellets: 1, reserve: 100, spread: 25, autof: 0, reload: 65 }];
        const sp = at(0);
        const sky = [hexRgb(W.skyTop), hexRgb(W.skyBottom)], ground = hexRgb(W.ground);
        return { half, spawn: { x: sp.x, z: sp.z + 16 }, yaw: 180, objs, objectives, gates, boss: { name: boss.name, area: finalD ? finalD.id : '', hp: boss.hp }, goal: objectives.length, hp: W.health, sky, ground, etypes, weapons };
    };

    E.stats = (life, seed) => { const L = E.fix(life, seed); return { districts: L.districts.length, npcs: L.npcs.length, types: L.types.length, comps: L.comps.length, patterns: L.patterns.length, venues: L.venues.length, events: L.weekly.length + L.seasonal.length, commissions: L.commissions.length, rivals: L.rivals.length, chapters: L.chapters.length, endings: L.endings.length }; };

    if (node) module.exports = E; else root.NRLifeEdit = E;
})(typeof self !== 'undefined' ? self : this);
