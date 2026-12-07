// Monster art: each of the 151 species has its own look, every look is data, and the six console tiers
// add the detail each machine can carry (GBC 4 colours -> PC full shading).
// node tests/test_monart.js
const fs = require('fs'), path = require('path');
const M = require('../kit/nrmon.js'), D = require('../kit/nrmon_data.js'), A = require('../kit/nrmon_art.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const txt = p => fs.readFileSync(path.join(__dirname, '..', p), 'utf8');
const P = () => ({ mon: M.defaultProject() });
const sig = s => A.signature(s);
const draws = (p, s, tier) => JSON.stringify(A.parts(p, s, { tier: tier }));

t('the feature vocabulary is complete and every species carries it', () => {
    eq(Object.keys(M.ART_FEATURES).join(','), M.ART_KEYS.join(','), 'the key lists agree');
    eq(M.ART_KEYS.length, 10, 'ten features');
    const p = P();
    for (const s of p.mon.monsters) for (const k of M.ART_KEYS) {
        ok(Number.isInteger(s.art[k]), s.name + ' has a whole ' + k);
        ok(s.art[k] >= 0 && s.art[k] < M.ART_FEATURES[k].length, s.name + ' ' + k + ' is in range');
    }
});

t('all 151 species look different from each other', () => {
    const p = P(), sigs = new Set(p.mon.monsters.map(sig));
    eq(sigs.size, 151, 'distinct feature sets');
    const v = A.verify(p);
    ok(v.ok, v.checks.filter(c => c.status === 'fail').map(c => c.label + ': ' + c.detail).join('; '));
    ok(v.checks.find(c => c.id === 'unique').status === 'pass', 'the preflight agrees');
});

t('the consoles get 132 distinct body-plan/palette pairs, the most 10 x 16 allows', () => {
    const p = P(), pairs = new Set(p.mon.monsters.map(s => (s.shape | 0) + '/' + (s.tint | 0)));
    ok(pairs.size >= 130, 'pairs ' + pairs.size);
    // no pair is wasted while a species still shares one: the maximum is sum(min(count per shape, 16))
    const per = {};
    for (const s of p.mon.monsters) per[s.shape] = (per[s.shape] || 0) + 1;
    const ceiling = Object.values(per).reduce((n, c) => n + Math.min(c, 16), 0);
    eq(pairs.size, ceiling, 'every shape uses its palettes before repeating');
});

t('two projects do not share art, and an older project is filled in', () => {
    const a = P(), b = P();
    a.mon.monsters[0].art.eyes = 5;
    ok(b.mon.monsters[0].art.eyes !== 5, 'art is copied per project');
    ok(a.mon.care !== b.mon.care && a.mon.battle !== b.mon.battle, 'the other layers are independent too');
    const old = P();
    delete old.mon.monsters[3].art;
    M.normalize(old);
    ok(old.mon.monsters[3].art && Object.keys(old.mon.monsters[3].art).length === 10, 'normalize backfills a missing art block');
});

t('every console tier draws more than the one below it', () => {
    const p = P();
    for (const s of p.mon.monsters) {
        let last = 0;
        for (const t of A.TIER_IDS) {
            const n = A.parts(p, s, { tier: t }).length;
            ok(n > last, s.name + ' at ' + t + ': ' + n + ' parts, below had ' + last);
            last = n;
        }
    }
});

t('the Game Boy Color is held to four colours and the PC is not', () => {
    const p = P(), s = p.mon.monsters[0];
    const fills = tier => new Set(A.parts(p, s, { tier: tier }).map(x => x.fill).filter(Boolean)).size;
    ok(fills('gbc') <= 4, 'GBC fills ' + fills('gbc'));
    ok(fills('pc') > fills('gbc'), 'PC fills ' + fills('pc') + ' vs GBC ' + fills('gbc'));
    ok(fills('nds') >= fills('gba'), 'DS is at least as rich as GBA');
});

t('the drawing is deterministic and the tier changes the extras, not the creature', () => {
    const p = P(), s = p.mon.monsters[9];
    eq(draws(p, s, 'n64'), draws(p, s, 'n64'), 'same input, same parts');
    eq(A.signature(s), A.signature(Object.assign({}, s)), 'the signature follows the data');
    const gbc = A.parts(p, s, { tier: 'gbc' }), pc = A.parts(p, s, { tier: 'pc' });
    const body = list => list.reduce((a, b) => ((b.rx || 0) * (b.ry || 0) > (a.rx || 0) * (a.ry || 0) ? b : a));
    const g0 = body(gbc), p0 = body(pc);
    eq([g0.x, g0.y, g0.rx, g0.ry].join(','), [p0.x, p0.y, p0.rx, p0.ry].join(','), 'the creature itself is the same on every tier');
    ok(pc.length > gbc.length, 'the PC adds the extras on top');
});

t('features change the picture: eyes, wings, horns, aura and a whole reroll', () => {
    const p = P(), base = JSON.parse(JSON.stringify(p.mon.monsters[15]));
    const withArt = over => Object.assign({}, base, { art: Object.assign({}, base.art, over) });
    ok(draws(p, withArt({ eyes: 0 }), 'pc') !== draws(p, withArt({ eyes: 5 }), 'pc'), 'eyes matter');
    ok(draws(p, withArt({ wings: 0 }), 'pc') !== draws(p, withArt({ wings: 3 }), 'pc'), 'wings matter');
    ok(draws(p, withArt({ horns: 0 }), 'pc') !== draws(p, withArt({ horns: 2 }), 'pc'), 'horns matter');
    ok(draws(p, withArt({ aura: 0 }), 'pc') !== draws(p, withArt({ aura: 3 }), 'pc'), 'aura matters');
    const reroll = M.artDefaults(Object.assign({}, base, { id: base.id + 7 }));
    ok(JSON.stringify(reroll) !== JSON.stringify(base.art) || base.art.tail !== reroll.tail, 'a reroll changes the set');
});

t('two species with the same body plan and palette still draw differently', () => {
    const p = P(), a = p.mon.monsters[0];
    const b = JSON.parse(JSON.stringify(a));
    b.art = Object.assign({}, a.art, { eyes: 3, mouth: 3, wings: 4, tail: 4, horns: 2, aura: 3, pattern: 5 });
    eq((a.shape | 0) + '/' + (a.tint | 0), (b.shape | 0) + '/' + (b.tint | 0), 'same console pair');
    ok(draws(p, a, 'psx') !== draws(p, b, 'psx'), 'the feature set separates them on screen');
});

t('the palette follows the tint byte and every colour is a hex value', () => {
    const p = P(), s = p.mon.monsters[4];
    const c = A.colours(s, A.tier('pc'));
    for (const [k, v] of Object.entries(c)) ok(/^#[0-9a-f]{6}$/i.test(v), k + ' is a colour (' + v + ')');
    const other = A.colours(Object.assign({}, s, { tint: (s.tint + 5) % 16 }), A.tier('pc'));
    ok(c.base !== other.base, 'a different tint is a different colour');
    const few = A.colours(s, A.tier('gbc'));
    eq(few.ink, '#101014', 'the weak tier uses the fixed ink');
    eq(A.HUES.length, 16, 'sixteen palettes');
});

t('cute early, terrifying late: the tone follows the body plan and the catch rate', () => {
    const p = P();
    const scary = s => (s.art.eyes >= 3 || s.art.mouth === 3) ? 1 : 0;
    for (const id of [1, 4, 7]) {
        const s = p.mon.monsters[id - 1];
        ok(s.art.eyes <= 1 && s.art.mouth <= 1, s.name + ' is one of the soft starters');
        eq(scary(s), 0, s.name + ' is not terrifying');
    }
    const legend = p.mon.monsters.find(s => s.catch <= 10);
    ok(legend, 'a legendary exists');
    ok(legend.art.aura > 0, legend.name + ' has an aura (' + legend.art.aura + ')');
    ok(legend.art.eyes >= 3, legend.name + ' has strange eyes (' + legend.art.eyes + ')');
    const early = p.mon.monsters.slice(0, 25).filter(scary).length, late = p.mon.monsters.slice(-25).filter(scary).length;
    ok(late > early, 'the late dex is the scary half (' + late + ' vs ' + early + ')');
});

t('every body plan has a head anchor, and bad feature numbers are clamped', () => {
    for (let shape = 0; shape < 10; shape++) {
        const h = A.headOf(shape);
        ok(h && Number.isFinite(h.x) && Number.isFinite(h.y) && h.rx > 0 && h.ry > 0, 'shape ' + shape + ' has a head');
    }
    const p = P(), s = Object.assign({}, p.mon.monsters[2]);
    s.art = { eyes: 99, horns: -4, wings: 42, tail: 0, limbs: 0, pattern: 0, mouth: 0, aura: 0, size: 0, bulk: 0 };
    const art = A.artOf(s);
    ok(art.eyes < M.ART_FEATURES.eyes.length && art.horns >= 0 && art.wings < M.ART_FEATURES.wings.length, 'out-of-range values are clamped');
});

t('drawing without a canvas is harmless', () => {
    const p = P();
    eq(A.draw(null, p, p.mon.monsters[0], { tier: 'pc' }), 0, 'no context, no work');
    ok(typeof document === 'undefined', 'this test runs in node');
    eq(A.canvas(p, p.mon.monsters[0], { tier: 'gba' }), null, 'a canvas needs a document');
});

t('monster art is studio data: the packed cartridge is unchanged', () => {
    const p = P();
    const plain = M.build({ mon: Object.assign({}, p.mon, { monsters: p.mon.monsters.map(s => Object.assign({}, s, { art: undefined })) }) }, {});
    eq(M.build(p, {}).used, plain.used, 'art does not travel in the game block');
    // but the two bytes the consoles DO draw changed: every pair is unique where it can be
    const pairs = new Set(p.mon.monsters.map(s => s.shape + '/' + s.tint));
    ok(pairs.size > 65, 'more than the old ' + 65 + ' distinct console looks (' + pairs.size + ')');
});

t('the studio carries the art module, the console strip and the art controls', () => {
    ok(/nrmon_art\.js/.test(txt('editor/build_editor.py')), 'the editor bundle lists the module');
    const ed = txt('editor/editor_mon.js');
    ok(/monConsoleStrip/.test(ed), 'the console strip is used');
    ok(/monArtFields/.test(ed) && /ART_FEATURES/.test(ed), 'every feature has a control');
    ok(/Art sheet/.test(ed) && /monArtSheet/.test(ed), 'the art sheet export exists');
    ok(/NRMonArt\.draw/.test(ed), 'the preview draws with the art module');
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
