#!/usr/bin/env node
// Friendship Bracelets (DS): builds the engine data headers from the kit content and (with --build) the ROM.
//
// Everything the DS game reads comes from ds/kit/nrlife_data.js - the same data the Studio edits - so a change
// to a district, a shop, a person, a bead, a rule or a line of dialogue reaches the DS engine through this script,
// with no C edit. If ds/kit/nrlife_live.json exists (a world exported from the editor's Bracelet tab with
// "Export for DS ROM"), its edited tables win and are merged over the generated town.
// Usage: node ds/tools/build_friendship.js            (write fs_data.h / fs_data.c)
//        node ds/tools/build_friendship.js --build    (also run make and copy the ROM to artifacts/)
//        node ds/tools/build_friendship.js --live <file>   (use another saved world instead of ds/kit/nrlife_live.json)
//        node ds/tools/build_friendship.js --out <dir>     (write the headers to another folder; used by the tests)
const fs = require('fs'), path = require('path'), cp = require('child_process');
const ds = path.join(__dirname, '..'), root = path.join(ds, '..');
const LD = require(path.join(ds, 'kit', 'nrlife_data.js'));
const LE = require(path.join(ds, 'kit', 'nrlifeedit.js'));
const argv = process.argv.slice(2), argOf = k => { const i = argv.indexOf(k); return i >= 0 ? argv[i + 1] : null; };
const LIVE = argOf('--live') || path.join(ds, 'kit', 'nrlife_live.json');
const OUT = argOf('--out') || path.join(ds, 'engine', 'friendship', 'source');
let life = null;
if (fs.existsSync(LIVE)) {
    try { life = LE.fix(JSON.parse(fs.readFileSync(LIVE, 'utf8'))); console.log('using edited world: ' + path.relative(root, LIVE)); }
    catch (e) { console.log(path.basename(LIVE) + ' unreadable (' + e.message + '): using nrlife_data.js'); }
}
if (OUT !== path.join(ds, 'engine', 'friendship', 'source') && argv.includes('--build')) throw new Error('--out writes headers only; run --build without --out.');
const res = life ? LE.resolve(life, 7) : null;
const world = res ? res.world : LD.build(7);
const D = res ? Object.assign({}, LD, res.tables) : LD;
// the editor's world copy drops the shop-source list of a component: keep the generated one when merging
if (res) world.comps.forEach((c, i) => { const g = LD.buildComps().find(x => x.id === c.id); if (g) c.from = g.from; else c.from = c.from || []; });

const STYLES = LD.STYLES.concat(Object.keys(LD.COLORS));         // real styles plus any extra tag used by parts (adventure)
const STY = s => STYLES.indexOf(s);
const mask = (arr, list) => (arr || []).reduce((m, s) => { const i = list.indexOf(s); return i >= 0 ? m | (1 << i) : m; }, 0) >>> 0;
const SK = ['beading', 'wirework', 'gemology', 'metalworking', 'design', 'business', 'social'];
const u = s => String(s == null ? '' : s).replace(/\r?\n/g, ' ').replace(/[^\x20-\x7e]/g, '?');
const cs = s => JSON.stringify(u(s));
const cents = v => Math.round((+v || 0) * 100);
const fl = v => { const n = +v; return (Number.isInteger(n) ? n + '.0' : String(Math.round(n * 1000) / 1000)) + 'f'; };

const distIdx = id => world.districts.findIndex(d => d.id === id);
const bldgIdx = id => world.buildings.findIndex(b => b.id === id);
const compIdx = id => world.comps.findIndex(c => c.id === id);
const circleIdx = id => LD.CIRCLES.findIndex(c => c.id === id);
const colorIdx = rgb => {
    const names = Object.keys(LD.COLORS); let best = 0, bd = 1e9;
    names.forEach((n, i) => { const c = LD.COLORS[n], d = Math.hypot(c[0] - rgb[0], c[1] - rgb[1], c[2] - rgb[2]); if (d < bd) { bd = d; best = i; } });
    return best;
};
const SKIN_TONES = { pale: 0, fair: 1, tan: 2, brown: 3, dark: 4 };
const HAIR_MAP = { short: 0, ponytail: 1, long: 2, bun: 3, curly: 4, bob: 5, braids: 6, twin: 7, wavy: 8, buzz: 9 };
const HAIRCOL = [[24, 18, 14], [70, 44, 28], [150, 110, 60], [40, 40, 44], [120, 50, 30], [190, 190, 195], [200, 70, 140], [60, 90, 200]];
const hairColIdx = rgb => { let b = 0, bd = 1e9; HAIRCOL.forEach((c, i) => { const d = Math.hypot(c[0] - rgb[0], c[1] - rgb[1], c[2] - rgb[2]); if (d < bd) { bd = d; b = i; } }); return b; };
const female = n => /[aeiy]$/i.test(String(n || '').split(' ')[0] || '') && !/^(Mr|Mrs|Ms|Dr)\./i.test(String(n || ''));

// shop list: every component source id in FB_SHOPS order (matches the 'from' lists in nrlife_data.js)
const SHOPS = [];
world.comps.forEach(c => c.from.forEach(f => { if (!SHOPS.includes(f)) SHOPS.push(f); }));
if (SHOPS.length > 16) throw new Error('too many component sources: ' + SHOPS.length);

const COMPS = world.comps.map(c => ({
    id: c.id, n: c.n, kind: ['bead', 'letter', 'cord', 'charm', 'stone', 'metal'].indexOf(c.kind), tier: c.tier,
    rgb: c.rgb, cents: Math.max(1, cents(c.v)), st: mask(c.st, STYLES), shops: SHOPS.reduce((m, s, i) => c.from.includes(s) ? m | (1 << i) : m, 0),
    letter: c.letter || ''
}));
const NPCS = world.npcs.map((n, i) => {
    const workB = bldgIdx(n.work), hangB = bldgIdx(n.hang), homeD = distIdx(n.home);
    const hair = HAIR_MAP[n.looks && n.looks.hair] != null ? HAIR_MAP[n.looks.hair] : 0;
    const looks = n.looks || {};
    return {
        id: n.id, n: n.n, about: n.about, secret: n.secret, goal: n.goal,
        circle: Math.max(0, circleIdx(n.circle)), home: Math.max(0, homeD), workB: workB < 0 ? 255 : workB, hangB: hangB < 0 ? 255 : hangB,
        birthday: n.birthday || 1, major: n.major ? 1 : 0, female: n.sex === 'f' ? 1 : n.sex === 'm' ? 0 : (female(n.n) ? 1 : 0),
        skin: SKIN_TONES[n.skin] != null ? SKIN_TONES[n.skin] : 2, hair, hairc: hairColIdx(looks.hairCol || [24, 18, 14]), eyes: i % 5,
        shirt: colorIdx(looks.shirt || [120, 190, 230]), pants: colorIdx(looks.pants || [60, 60, 90]), teaches: SK.indexOf(n.teaches || (LD.circle(n.circle) || {}).skill),
        styles: (n.styles || []).slice(0, 3).map(STY).map(v => v < 0 ? 0 : v), ns: Math.min(3, (n.styles || []).length),
        mats: (n.mats || []).slice(0, 2), cols: (n.colors || []).slice(0, 2).map(c => Math.max(0, Object.keys(LD.COLORS).indexOf(c))),
        traits: (n.traits || []).slice(0, 3).map(t => Math.max(0, LD.TRAITS.indexOf(t))),
        voice: LD.voice(n)
    };
});
const BLDGS = world.buildings.map(b => {
    const d = world.districts.find(x => x.id === b.district) || { cx: 0, cz: 0 };
    return {
        id: b.id, n: b.n, kind: b.kind, dist: distIdx(b.district), row: b.row,
        x: b.x - d.cx, z: b.z - d.cz, w: b.w, d: b.d, h: b.h, doorx: b.door.x - d.cx, doorz: b.door.z - d.cz,
        col: b.col, roof: b.roof
    };
});
const TYPES = D.TYPES.map(t => ({
    id: t.id, n: t.n, tier: t.tier, shape: ['ring', 'strand', 'drop', 'band'].indexOf(t.shape), s0: Math.min(t.slots[0], t.slots[1]), s1: Math.max(t.slots[0], t.slots[1]),
    need: SK.map(k => (t.need && t.need[k]) || 0), labor: t.labor, base100: cents(t.base), tags: mask(t.tags, STYLES)
}));
const PATTERNS = world.patterns.map(p => ({ n: p.n, s: Object.keys(LD.STRUCT).indexOf(p.struct), p: Object.keys(LD.PALETTES).indexOf(p.palette), level: Math.min(6, 'solid stripe pairs triples checker pulse wave gradient chevron mirror'.split(' ').indexOf(p.struct)) }));
const PALNAMES = Object.keys(LD.PALETTES);
const PALS = PALNAMES.map(n => LD.PALETTES[n].map(c => Object.keys(LD.COLORS).indexOf(c)));
const CLASPS = D.CLASPS.map(c => ({ id: c.id, n: c.n, q: c.q, cents: cents(c.v) }));
const DECOR = Object.keys(LD.DECOR).map(k => ({ n: k, cents: cents(LD.DECOR[k]) }));
const VENUES = D.VENUES.map(v => ({
    id: v.id, n: v.n, about: v.about, stage: v.stage, cap: v.cap, rent: v.rent, traffic: v.traffic, req_ch: v.req.chapter || 0, req_money: v.req.money || 0, req_rep: v.req.rep || 0,
    setup: v.setup || []
}));
const CIRCLES = D.CIRCLES.map(c => ({ id: c.id, n: c.n, about: c.about, perk: c.perk, home: Math.max(0, distIdx(c.home)), skill: Math.max(0, SK.indexOf(c.skill)), styles: (c.styles || []).slice(0, 4).map(STY), ns: Math.min(4, (c.styles || []).length) }));
const UPGRADES = D.HOME_UPGRADES.map(x => ({ id: x.id, n: x.n, effect: x.effect, cost: x.cost, needs: x.needs ? D.HOME_UPGRADES.findIndex(y => y.id === x.needs) : -1 }));
const HOMETYPES = D.HOME_TYPES.map(h => ({ n: h.n, cap: h.cap, req: h.req ? D.HOME_UPGRADES.findIndex(y => y.id === h.req) : -1 }));
const WEEKLY = D.WEEKLY.map(e => ({ id: e.id, n: e.n, kind: e.kind, at: e.at, wd: e.wd, from: e.from, to: e.to, circle: e.circle ? Math.max(0, circleIdx(e.circle)) : -1 }));
const SEASONAL = D.SEASONAL.map(e => ({ n: e.n, theme: e.theme, kind: e.kind, season: e.season, day: e.day }));
const COMMKINDS = D.COMMISSION_KINDS.map(k => ({ id: k.id, n: k.n, count: k.count, type: k.type ? D.TYPES.findIndex(t => t.id === k.type) : -1, b0: k.budget[0], b1: k.budget[1], days: k.days, q: k.q, rep: k.rep, circles: mask(k.circles, CIRCLES.map(c => c.id)) }));
const RIVALS = D.RIVALS.map(r => ({ id: r.id, n: r.n, about: r.about, skill: r.skill, themes: (r.themes || []).slice(0, 2).map(STY) }));
const CHAPTERS = D.CHAPTERS.map(c => ({ n: c.n, goal: c.goal }));
const ENDINGS = D.ENDINGS.map(e => ({ id: e.id, n: e.n, about: e.about }));
const JOBS = [
    { shop: 'bead_barn', n: 'Stock shelves at the Bead Barn', pay: 16, mins: 240, en: 20, skill: 'beading', xp: 4 },
    { shop: 'cafe', n: 'Cafe shift', pay: 14, mins: 240, en: 22, skill: 'social', xp: 5 },
    { shop: 'thread_emporium', n: 'Sort thread at the Thread Emporium', pay: 15, mins: 240, en: 20, skill: 'beading', xp: 3 },
    { shop: 'charm_shop', n: 'Run the Charm Shop counter', pay: 15, mins: 240, en: 18, skill: 'business', xp: 4 },
    { shop: 'old_town_antique', n: 'Dust antiques for Mr. Bellamy', pay: 18, mins: 240, en: 18, skill: 'metalworking', xp: 5 }
];
const GATHER = {
    beach: ['find_shell', 'find_driftwood', 'find_beachstone', 'seaglass_white', 'seaglass_teal', 'seaglass_green', 'seaglass_sky'],
    park: ['find_seed', 'find_dryflower', 'find_seed', 'find_dryflower'],
    flea: ['find_button', 'vintage_red', 'vintage_blue', 'vintage_green', 'vintage_purple', 'find_button'],
    trail: ['find_crystal_frag', 'find_mineral_frag', 'stone_jasper', 'stone_aventurine', 'stone_howlite', 'gem_amethyst_nugget', 'gem_citrine_nugget']
};
const GATHER_AT = { beach: 'beach', park: 'park', flea: 'old_town_market', trail: 'trail' };
const START_INV = [['cotton_pink', 3], ['cotton_blue', 3], ['cotton_yellow', 2], ['plastic_pink', 8], ['plastic_white', 8], ['plastic_sky', 8], ['glass_yellow', 6], ['glass_teal', 6], ['letter_M', 1], ['letter_A', 1], ['letter_Y', 1], ['charm_heart', 1], ['elastic', 3]];

/* what the saved world changed compared with the generated one: printed so a designer sees their edits in the build log */
const CHANGES = [];
if (life) {
    const gw = LD.build(7), the = D.LINES || LD.LINES;
    const nz = v => v == null ? '' : v, same = (a, b) => JSON.stringify(nz(a)) === JSON.stringify(nz(b));
    const cmp = (label, rows, base, key, fields) => rows.forEach(r => { const g = base.find(x => x.id === r.id); if (g && fields.some(f => !same(g[f], r[f]))) CHANGES.push(label + ' "' + g.n + '" -> "' + r.n + '"'); });
    cmp('person', world.npcs, gw.npcs, 'id', ['n', 'circle', 'home', 'styles', 'traits', 'birthday']);
    world.npcs.forEach(n => { const g = gw.npcs.find(x => x.id === n.id); if (g && !!g.major !== !!n.major) CHANGES.push('person "' + g.n + '" -> ' + (n.major ? 'major' : 'not major')); });
    cmp('shop', world.buildings, gw.buildings, 'id', ['n']);
    cmp('part', world.comps, gw.comps, 'id', ['n', 'kind', 'rgb', 'v', 'st', 'letter', 'tier']);
    cmp('district', world.districts, LD.DISTRICTS, 'id', ['n', 'about', 'open', 'music']);
    cmp('venue', D.VENUES, LD.VENUES, 'id', ['n', 'rent', 'traffic', 'cap']);
    cmp('jewelry type', D.TYPES, LD.TYPES, 'id', ['n', 'tier', 'base', 'labor', 'slots', 'tags']);
    cmp('event', D.WEEKLY, LD.WEEKLY, 'id', ['n', 'wd', 'from', 'to']);
    cmp('commission', D.COMMISSION_KINDS, LD.COMMISSION_KINDS, 'id', ['n', 'count', 'type', 'budget', 'days', 'q', 'rep', 'circles']);
    cmp('rival', D.RIVALS, LD.RIVALS, 'id', ['n', 'about', 'skill', 'themes']);
    cmp('ending', D.ENDINGS, LD.ENDINGS, 'id', ['n', 'about']);
    world.npcs.forEach(n => { const g = gw.npcs.find(x => x.id === n.id); if (g && ((g.sex || (female(g.n) ? 'f' : 'm')) !== n.sex || g.skin !== n.skin || JSON.stringify(g.looks) !== JSON.stringify(n.looks))) CHANGES.push('look ' + n.n + ' (' + n.skin + ', ' + n.looks.hair + ', ' + n.sex + ')'); });
    if (JSON.stringify(the) !== JSON.stringify(LD.LINES)) {
        let k = 0; const cnt = (a, b) => { if (typeof a === 'string' || typeof b === 'string') { if (a !== b) k++; } else if (a && b) Object.keys(a).forEach(x => cnt(a[x], b[x])); }; cnt(the, LD.LINES);
        CHANGES.push(k + ' dialogue line' + (k === 1 ? '' : 's'));
    }
    if (world.districts.length !== LD.DISTRICTS.length || world.buildings.length !== gw.buildings.length) CHANGES.push('districts ' + world.districts.length + ', shops ' + world.buildings.length);
    console.log('edits picked up from the saved world: ' + (CHANGES.length ? CHANGES.slice(0, 12).join('; ') + (CHANGES.length > 12 ? '; ... (' + CHANGES.length + ' in all)' : '') : 'none (same as the generated world)'));
}

/* ------------------------------------------------------------------ emit C */
let h = '', c = '';
h += '// Generated by ds/tools/build_friendship.js from ds/kit/nrlife_data.js' + (life ? ' and ds/kit/nrlife_live.json' : '') + ' - do not edit by hand.\n';
h += '// Run: node ds/tools/build_friendship.js\n#ifndef FS_DATA_H\n#define FS_DATA_H\n#include "fb.h"\n';
c += '// Generated by ds/tools/build_friendship.js - do not edit by hand.\n#include "fb.h"\n#include "fs_data.h"\n\n';

const arr = (name, type, rows) => {
    const m = /^(\w+)\[(\d+)\]$/.exec(type);
    const decl = m ? (m[1] + ' ' + name + '[' + rows.length + '][' + m[2] + ']') : (type + ' ' + name + '[' + rows.length + ']');
    h += 'extern const ' + decl + ';\n';
    c += 'const ' + decl + ' = {\n' + rows.map(r => '    ' + r + ',\n').join('') + '};\n';
};
const rgb = a => a[0] + ', ' + a[1] + ', ' + a[2];

arr('FB_STYLES', 'char *', STYLES.map(s => cs(s)));
arr('FB_TRAITS', 'char *', LD.TRAITS.map(s => cs(s)));
arr('FB_COLORS', 'FbColor', Object.keys(LD.COLORS).map(k => '{ ' + cs(k) + ', ' + rgb(LD.COLORS[k]) + ' }'));
arr('FB_SKILLS', 'char *', SK.map(cs));
arr('FB_STAGES', 'char *', LD.STAGES.map(cs));
arr('FB_STAGE_AT', 'u8', LD.STAGE_AT.map(v => String(v)));
arr('FB_SHOPS', 'char *', SHOPS.map(cs));
arr('FB_DISTRICTS', 'FbDistrict', world.districts.map((d, i) => {
    const b0 = world.buildings.findIndex(b => b.district === d.id);
    const bn = world.buildings.filter(b => b.district === d.id).length;
    return '{ ' + cs(d.id) + ', ' + cs(d.n) + ', ' + cs(d.music || 'town') + ', ' + cs(d.about) + ', ' + (d.open || 0) + ', ' + Math.max(0, b0) + ', ' + bn + ', ' + d.gx + ', ' + d.gy + ', ' + rgb(d.col) + ' }';
}));
arr('FB_BLDGS', 'FbBldg', BLDGS.map(b => '{ ' + cs(b.id) + ', ' + cs(b.n) + ', ' + cs(b.kind) + ', ' + b.dist + ', ' + b.row + ', ' + fl(b.x) + ', ' + fl(b.z) + ', ' + fl(b.w) + ', ' + fl(b.d) + ', ' + fl(b.h) + ', ' + fl(b.doorx) + ', ' + fl(b.doorz) + ', ' + rgb(b.col) + ', ' + rgb(b.roof) + ' }'));
arr('FB_NPCS', 'FbNpc', NPCS.map(n => '{ ' + cs(n.id) + ', ' + cs(n.n) + ', ' + cs(n.about) + ', ' + cs(n.secret) + ', ' + cs(n.goal) + ', ' + n.circle + ', ' + n.home + ', ' + n.workB + ', ' + n.hangB + ', ' + n.birthday + ', ' + n.major + ', ' + n.female + ', ' + n.skin + ', ' + n.hair + ', ' + n.hairc + ', ' + n.eyes + ', ' + n.shirt + ', ' + n.pants + ', ' + n.teaches + ', { ' + n.styles.join(', ') + ' }, ' + n.ns + ', { ' + cs(n.mats[0] || '') + ', ' + cs(n.mats[1] || '') + ' }, { ' + n.cols.join(', ') + ' }, { ' + n.traits.join(', ') + ' }, { ' + n.voice.map(cs).join(', ') + ' } }'));
arr('FB_COMPS', 'FbComp', COMPS.map(x => '{ ' + cs(x.id) + ', ' + cs(x.n) + ', ' + x.kind + ', ' + x.tier + ', ' + rgb(x.rgb) + ', ' + (x.letter ? "'" + String(x.letter)[0].replace(/'/g, '') + "'" : '0') + ', ' + x.cents + ', ' + x.st + 'u, ' + x.shops + ' }'));
arr('FB_TYPES', 'FbType', TYPES.map(t => '{ ' + cs(t.id) + ', ' + cs(t.n) + ', ' + t.tier + ', ' + t.shape + ', ' + t.s0 + ', ' + t.s1 + ', { ' + t.need.join(', ') + ' }, ' + t.labor + ', ' + t.base100 + ', ' + t.tags + 'u }'));
arr('FB_PATTERNS', 'FbPattern', PATTERNS.map(p => '{ ' + cs(p.n) + ', ' + p.s + ', ' + p.p + ', ' + p.level + ' }'));
arr('FB_PALN', 'u8', PALS.map(p => String(p.length)));
arr('FB_PALS', 'u8[6]', PALS.map(p => '{ ' + p.concat(Array(6 - p.length).fill(0)).join(', ') + ' }'));
arr('FB_CLASPS', 'FbClasp', CLASPS.map(k => '{ ' + cs(k.id) + ', ' + cs(k.n) + ', ' + k.q + ', ' + k.cents + ' }'));
arr('FB_DECOR', 'FbDecor', DECOR.map(d => '{ ' + cs(d.n) + ', ' + d.cents + ' }'));
arr('FB_VENUES', 'FbVenue', VENUES.map(v => '{ ' + cs(v.id) + ', ' + cs(v.n) + ', ' + cs(v.about) + ', ' + v.stage + ', ' + v.cap + ', ' + v.req_ch + ', ' + v.req_rep + ', ' + v.rent + ', ' + v.traffic + ', ' + v.req_money + ', { ' + (v.setup.length ? v.setup.map(cs).join(', ') : '0') + ' }, ' + v.setup.length + ' }'));
arr('FB_CIRCLES', 'FbCircle', CIRCLES.map(x => '{ ' + cs(x.id) + ', ' + cs(x.n) + ', ' + cs(x.about) + ', ' + cs(x.perk) + ', ' + x.home + ', ' + x.skill + ', { ' + x.styles.concat([0, 0, 0, 0]).slice(0, 4).join(', ') + ' }, ' + x.ns + ' }'));
arr('FB_UPGRADES', 'FbUpgrade', UPGRADES.map(x => '{ ' + cs(x.id) + ', ' + cs(x.n) + ', ' + cs(x.effect) + ', ' + x.cost + ', ' + x.needs + ' }'));
arr('FB_HOMETYPES', 'FbHomeType', HOMETYPES.map(x => '{ ' + cs(x.n) + ', ' + x.cap + ', ' + x.req + ' }'));
arr('FB_WEEKLY', 'FbWeekly', WEEKLY.map(x => '{ ' + cs(x.id) + ', ' + cs(x.n) + ', ' + cs(x.kind) + ', ' + cs(x.at) + ', ' + x.wd + ', ' + x.from + ', ' + x.to + ', ' + x.circle + ' }'));
arr('FB_SEASONAL', 'FbSeasonal', SEASONAL.map(x => '{ ' + cs(x.n) + ', ' + cs(x.theme) + ', ' + cs(x.kind) + ', ' + x.season + ', ' + x.day + ' }'));
arr('FB_COMMKINDS', 'FbCommKind', COMMKINDS.map(x => '{ ' + cs(x.id) + ', ' + cs(x.n) + ', ' + x.count + ', ' + x.type + ', ' + x.b0 + ', ' + x.b1 + ', ' + x.days + ', ' + x.q + ', ' + x.rep + ', ' + x.circles + 'u }'));
arr('FB_RIVALS', 'FbRival', RIVALS.map(x => '{ ' + cs(x.id) + ', ' + cs(x.n) + ', ' + cs(x.about) + ', ' + x.skill + ', { ' + x.themes.concat([0, 0]).slice(0, 2).join(', ') + ' } }'));
arr('FB_JOBS', 'FbJob', JOBS.map(j => '{ ' + cs(j.shop) + ', ' + cs(j.n) + ', ' + cs(j.skill) + ', ' + j.pay + ', ' + j.mins + ', ' + j.en + ', ' + j.xp + ' }'));
arr('FB_CHAPTERS', 'FbChapter', CHAPTERS.map(x => '{ ' + cs(x.n) + ', ' + cs(x.goal) + ' }'));
arr('FB_ENDINGS', 'FbEnding', ENDINGS.map(x => '{ ' + cs(x.id) + ', ' + cs(x.n) + ', ' + cs(x.about) + ' }'));

// dialogue
const L = D.LINES || LD.LINES;
arr('FB_L_STAGE', 'char *', L.stage.flatMap(a => a.map(cs)));
arr('FB_L_TRAIT', 'char *', LD.TRAITS.map(t => cs(L.trait[t] || '...')));
arr('FB_L_GIFT', 'char *', ['love', 'like', 'ok', 'dislike'].flatMap(k => L.gift[k].map(cs)));
arr('FB_L_REMEMBER', 'char *', L.remember.map(cs));
arr('FB_L_CIRCLE', 'char *', D.CIRCLES.map(x => cs(L.circle[x.id] || '...')));
arr('FB_L_ASK', 'char *', L.ask.map(cs));

// hero creator options
const HO = LD.HERO_OPTIONS;
arr('FB_HO_SKIN', 'u8[3]', HO.skin.map(rgb));
arr('FB_HO_HAIR', 'char *', HO.hair.map(cs));
arr('FB_HO_HAIRCOL', 'u8[3]', HO.hairCol.map(rgb));
arr('FB_HO_MAKEUP', 'char *', HO.makeup.map(cs));
arr('FB_HO_NAILS', 'char *', HO.nails.map(cs));
arr('FB_HO_EARRINGS', 'char *', HO.earrings.map(cs));
arr('FB_HO_BUILD', 'char *', HO.build.map(cs));
arr('FB_HO_OUTFIT', 'char *', HO.outfits.map(cs));

// gathering pools (component indices)
const AREAS = ['beach', 'park', 'flea', 'trail'];
arr('FB_GATHER_N', 'u8', AREAS.map(a => String(GATHER[a].length)));
arr('FB_GATHER', 'u8[8]', AREAS.map(a => '{ ' + GATHER[a].map(id => compIdx(id)).concat(Array(8 - GATHER[a].length).fill(0)).join(', ') + ' }'));
arr('FB_GATHER_AT', 'char *', AREAS.map(a => cs(GATHER_AT[a])));
arr('FB_START_INV', 'u8[2]', START_INV.map(([id, n]) => '{ ' + compIdx(id) + ', ' + n + ' }'));

// hero start look
h += '#define FB_DISTRICT_N ' + world.districts.length + '\n#define FB_BLDG_N ' + world.buildings.length + '\n#define FB_NPC_N ' + world.npcs.length + '\n';
h += '#define FB_COMP_N ' + world.comps.length + '\n#define FB_TYPE_N ' + TYPES.length + '\n#define FB_PATTERN_N ' + PATTERNS.length + '\n#define FB_STYLE_N ' + STYLES.length + '\n#define FB_COLOR_N ' + Object.keys(LD.COLORS).length + '\n';
h += '#define FB_CIRCLE_N ' + CIRCLES.length + '\n#define FB_CLASP_N ' + CLASPS.length + '\n#define FB_DECOR_N ' + DECOR.length + '\n#define FB_VENUE_N ' + VENUES.length + '\n#define FB_UPGRADE_N ' + UPGRADES.length + '\n#define FB_HOMETYPE_N ' + HOMETYPES.length + '\n';
h += '#define FB_WEEKLY_N ' + WEEKLY.length + '\n#define FB_SEASONAL_N ' + SEASONAL.length + '\n#define FB_COMMKIND_N ' + COMMKINDS.length + '\n#define FB_RIVAL_N ' + RIVALS.length + '\n#define FB_JOB_N ' + JOBS.length + '\n';
h += '#define FB_START_INV_N ' + START_INV.length + '\n#define FB_HO_HAIR_N ' + HO.hair.length + '\n#define FB_HO_HAIRCOL_N ' + HO.hairCol.length + '\n#define FB_HO_BUILD_N ' + HO.build.length + '\n#define FB_HO_OUTFIT_N ' + HO.outfits.length + '\n';
h += '#define FB_HO_HEIGHT_LO ' + fl(HO.height[0]) + '\n#define FB_HO_HEIGHT_HI ' + fl(HO.height[1]) + '\n';
h += '#define FB_DATA_LIVE ' + (life ? 1 : 0) + '\n#endif\n';

const outDir = OUT;
if (!fs.existsSync(outDir)) fs.mkdirSync(outDir, { recursive: true });
fs.writeFileSync(path.join(outDir, 'fs_data.h'), h);
fs.writeFileSync(path.join(outDir, 'fs_data.c'), c);
console.log('wrote fs_data.h/.c: ' + world.districts.length + ' districts, ' + world.buildings.length + ' buildings, ' + world.npcs.length + ' people, ' + world.comps.length + ' parts, ' + PATTERNS.length + ' patterns' + (life ? ' (edited world)' : ''));

if (process.argv.includes('--build')) {
    const env = Object.assign({}, process.env);
    const bd = env.WONDERFUL_TOOLCHAIN || '/tmp/bd';
    env.WONDERFUL_TOOLCHAIN = env.WONDERFUL_TOOLCHAIN || bd;
    env.BLOCKSDS = env.BLOCKSDS || bd + '/thirdparty/blocksds/core';
    env.BLOCKSDSEXT = env.BLOCKSDSEXT || bd + '/thirdparty/blocksds/external';
    env.PATH = bd + '/toolchain/gcc-arm-none-eabi/bin:' + bd + '/bin:' + env.PATH;
    const dir = path.join(ds, 'engine', 'friendship');
    const r = cp.spawnSync('make', ['-j4'], { cwd: dir, env, stdio: 'inherit' });
    if (r.status !== 0) process.exit(r.status || 1);
    const art = path.join(ds, 'artifacts', 'friendship_bracelets');
    fs.mkdirSync(art, { recursive: true });
    fs.copyFileSync(path.join(dir, 'nr_friendship.nds'), path.join(art, 'friendship_bracelets.nds'));
    console.log('copied artifact: ds/artifacts/friendship_bracelets/friendship_bracelets.nds (' + fs.statSync(path.join(art, 'friendship_bracelets.nds')).size + ' bytes)');
}
