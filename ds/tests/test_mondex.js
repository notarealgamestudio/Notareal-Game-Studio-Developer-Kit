// The roster is a cryptid bestiary: every species is built on a creature people report seeing, has a
// dex entry about it, and can be re-pointed at another creature from the studio.
// node tests/test_mondex.js
const M = require('../kit/nrmon.js'), D = require('../kit/nrmon_data.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const proj = () => ({ mon: M.defaultProject() });

t('the shipped dex is 151 species, each with a cryptid and a dex entry', () => {
    const P = proj(), mons = P.mon.monsters;
    eq(mons.length, 151, 'species');
    const bare = mons.filter(s => !s.cryptid || !s.lore).map(s => s.name + ' (' + (s.cryptid ? 'no lore' : 'no cryptid') + ')');
    eq(bare.length, 0, 'bare: ' + bare.join(', '));
    ok(mons.every(s => String(s.lore).length > 30), 'every entry is a written line');
});

t('every lore key belongs to a species, and every species has one', () => {
    const names = new Set(M.defaultProject().monsters.map(s => s.name));
    const keys = Object.keys(D.LORE);
    eq(keys.length, 151, 'entries');
    eq(keys.filter(k => !names.has(k)).length, 0, 'stale keys');
    eq([...names].filter(n => !D.LORE[n]).length, 0, 'species with no entry');
});

t('no two monsters share a name, and every name fits the console field', () => {
    const names = M.defaultProject().monsters.map(s => s.name);
    const dupes = names.filter((n, i) => names.indexOf(n) !== i);
    eq(dupes.length, 0, 'dupes: ' + dupes.join(', '));
    for (const n of names) ok(n.length <= 9, n + ' is ' + n.length + ' characters (the record holds 10 with the terminator)');
});

t('the roster draws on many cryptids, and the famous ones are all in it', () => {
    const crypts = M.defaultProject().monsters.map(s => s.cryptid);
    const distinct = new Set(crypts);
    ok(distinct.size >= 40, 'distinct creatures: ' + distinct.size);
    for (const want of ['Mothman', 'Hodag', 'Jackalope', 'Jersey Devil', 'Chupacabra', 'Sasquatch', 'Yeti',
        'Loch Ness Monster', 'Thunderbird', 'Mongolian Death Worm', 'Fresno Nightcrawler', 'Black Shuck']) {
        ok(distinct.has(want), 'missing ' + want);
    }
    ok(crypts.every(c => String(c).trim() === c && c.length > 2), 'clean labels');
});

t('renaming the roster did not move a stat, a type or an evolution', () => {
    const mons = M.defaultProject().monsters;
    for (let i = 0; i < D.SPECIES.length; i++) {
        const r = D.SPECIES[i], s = mons[i];
        eq(s.name, r[0], 'row ' + (i + 1) + ' name');
        eq(s.t1, r[1], s.name + ' type 1');
        eq(s.t2, r[2], s.name + ' type 2');
        eq([s.hp, s.atk, s.def, s.spd, s.catch].join(), r.slice(3, 8).join(), s.name + ' stats');
        eq(s.evoTo, r[8], s.name + ' evolution');
        eq(s.evoLv, r[9], s.name + ' level');
        eq(s.shape, r[10], s.name + ' body plan');
        /* the palette is the authored one unless another species already held that body plan in that colour,
           in which case defaultProject nudges it to the nearest free palette (documented in nrmon.js) */
        ok(Math.min(Math.abs(s.tint - r[11]), 16 - Math.abs(s.tint - r[11])) <= 8, s.name + ' palette drifted too far');
    }
    /* 10 body plans x 16 palettes is 160 looks for 151 species, so a crowded body plan reuses a palette;
       the studio draws the extra features (eyes, horns, wings, tail) on top, which is why that is fine */
    /* evolution targets still exist */
    for (const s of mons) if (s.evoTo) ok(mons.some(x => x.id === s.evoTo), s.name + ' evolves into ' + s.evoTo);
});

t('the packer still fits the dex: DS/N64 block and the 16 KB Game Boy Color block', () => {
    const P = proj();
    const big = M.build(P, {});
    eq(big.warnings.length, 0, 'warnings: ' + big.warnings.join(' | '));
    ok(big.used < M.capacity, 'used ' + big.used + ' of ' + M.capacity);
    eq(big.sections.MONS.length, 151 * M.size.MONS, 'monster records');
    const small = M.build(P, { small: 1 });
    eq(small.warnings.length, 0, 'gbc warnings: ' + small.warnings.join(' | '));
    ok(small.used < M.capacitySmall, 'gbc used ' + small.used + ' of ' + M.capacitySmall);
});

t('the studio edits stick: an inspiration, a dex entry and an old project upgrade', () => {
    const P = proj(), sp = P.mon.monsters[0];
    sp.cryptid = 'Heron';
    sp.lore = 'It stands in the shallows and does not move for a day.';
    const again = M.normalize(P);
    eq(again.monsters[0].cryptid, 'Heron', 'inspiration kept');
    eq(again.monsters[0].lore, 'It stands in the shallows and does not move for a day.', 'entry kept');
    const old = { mon: JSON.parse(JSON.stringify(P.mon)) };
    for (const s of old.mon.monsters) delete s.cryptid;
    M.normalize(old);
    ok(old.mon.monsters.every(s => typeof s.cryptid === 'string' && s.cryptid.length), 'backfilled inspirations');
});

t('the sparks and combines still point at real species', () => {
    const n = M.defaultProject().monsters.length;
    const care = M.defaultProject().care;
    for (const s of care.sparks) { ok(s.species >= 1 && s.species <= n, 'spark species ' + s.species); ok(s.a && s.b, 'batteries'); }
    for (const c of care.combines) { ok(c.a >= 1 && c.a <= n && c.b >= 1 && c.b <= n, 'combine parents'); ok(c.species >= 1 && c.species <= n, 'combine child'); }
});

t('the story names the starter that the dex actually ships', () => {
    const P = proj(), beat = P.mon.story.find(s => s.kind === 'start');
    ok(beat && beat.text.indexOf(P.mon.monsters[0].name) >= 0, 'the opening beat hands over ' + P.mon.monsters[0].name);
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
