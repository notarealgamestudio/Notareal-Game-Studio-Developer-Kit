// The roster is a cryptid bestiary: every species is built on a creature people report seeing, has a
// dex entry about it, can be re-pointed at another creature from the studio, and is browsable in the
// in-game dex screen with this run's seen and caught marks.
// node tests/test_mondex.js
const fs = require('fs'), path = require('path');
const M = require('../kit/nrmon.js'), D = require('../kit/nrmon_data.js'), X = require('../kit/nrmon_dex.js');
const C = require('../kit/nrmon_care.js'), B = require('../kit/nrmon_battle.js');
const txt = p => fs.readFileSync(path.join(__dirname, '..', p), 'utf8');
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

t('the in-game dex lists every species with its cryptid, entry and seen/caught state', () => {
    const P = proj(), run = C.newRun(P, 7);
    X.sync(P, run);
    const list = X.list(P, run);
    eq(list.length, 151, 'entries');
    eq(list.filter(e => !e.cryptid || !e.lore).length, 0, 'every card has an inspiration and an entry');
    eq(X.status(P, run, 1), 'caught', 'the starter is in the dex because you own it');
    eq(X.status(P, run, 150), 'unknown', 'one you have never met');
    const pr = X.progress(P, run);
    eq(pr.total, 151, 'total'); eq(pr.caught, 1, 'caught'); ok(pr.seen >= 1, 'seen includes caught');
    eq(pr.unknown, pr.total - pr.seen, 'the rest are unknown');
});

t('meeting a monster marks it seen, catching it marks it caught', () => {
    const P = proj(), run = C.newRun(P, 7);
    X.sync(P, run);
    const st = B.begin(P, run, { species: 12, level: 5, seed: 3 });
    eq(X.status(P, run, 12), 'seen', 'a wild battle is a sighting');
    P.mon.items.push({ id: 99, name: 'Sure Ball', kind: 0, price: 0, effect: 255, amount: 0 });
    run.items[99] = 1;
    const res = B.throwBall(P, st, 99);
    eq(res.caught, true, 'caught');
    eq(X.status(P, run, 12), 'caught', 'the catch is in the dex');
    eq(X.progress(P, run).caught, 2, 'starter plus the catch');
    eq(P.mon.dex.caught[12], 1, 'the catch is written into the project, not only the run');
});

t('the marks are saved with the project, so a new run and a reload keep them', () => {
    const P = proj(), run = C.newRun(P, 7);
    ok(run.dex === P.mon.dex, 'the run writes the project notebook');
    X.sync(P, run);
    X.mark(P, run, 12, 'seen');
    X.mark(P, run, 40, 'caught');
    const reloaded = JSON.parse(JSON.stringify(P));            // the file saved and opened again
    eq(X.status(reloaded, C.newRun(reloaded, 9), 12), 'seen', 'a sighting survives the save file');
    eq(X.status(reloaded, C.newRun(reloaded, 9), 40), 'caught', 'a catch survives the save file');
    eq(X.status(P, C.newRun(P, 9), 40), 'caught', 'New run keeps the bestiary');
    eq(X.progress(P, C.newRun(P, 9)).caught, X.progress(P, run).caught, 'the caught count does not reset');
    eq(X.status(P, null, 40), 'caught', 'the dex reads without any run at all');
});

t('an older project or live run is folded into the project notebook', () => {
    const old = proj();
    old.mon.dex = { seen: [5], caught: [6] };
    const r1 = C.newRun(old, 7);
    eq(X.status(old, r1, 5), 'seen', 'an array-shaped project dex still reads');
    eq(X.status(old, r1, 6), 'caught', 'and its catches too');
    const legacy = proj(), r2 = C.newRun(legacy, 7);
    r2.dex = { seen: { 8: 1 }, caught: {} };
    eq(X.status(legacy, r2, 8), 'seen', 'marks held only by an old live run are folded in');
    eq(legacy.mon.dex.seen[8], 1, 'into the project');
    ok(r2.dex === legacy.mon.dex, 'and the run follows the notebook from then on');
});

t('a marked dex upgrades an old run and refuses a species that is not there', () => {
    const P = proj(), run = C.newRun(P, 7);
    run.dex = { seen: [5], caught: [] };
    eq(X.status(P, run, 5), 'seen', 'an array-shaped old dex still reads');
    eq(X.mark(P, run, 5, 'caught').ok, true, 'marked');
    eq(X.status(P, run, 5), 'caught', 'now caught');
    eq(X.mark(P, run, 9999, 'seen').ok, false, 'no such species');
    eq(X.mark(P, run, 6, 'hatched').ok, false, 'only seen or caught');
});

t('the dex searches names, cryptids, entries and types, and the filters split the roster', () => {
    const P = proj(), run = C.newRun(P, 7);
    X.sync(P, run);
    const byCryptid = X.find(P, run, 'jackalope');
    ok(byCryptid.length >= 1, 'the jackalope line is findable');
    ok(byCryptid.every(e => /jackalope/i.test(e.cryptid)), 'every hit names it');
    const first = P.mon.monsters[0];
    eq(X.find(P, run, first.name.toLowerCase())[0].id, first.id, 'by name');
    const word = first.lore.split(' ').find(w => w.length > 5);
    ok(X.find(P, run, word).some(e => e.id === first.id), 'by a word from the entry');
    eq(X.find(P, run, first.name + ' zzzz').length, 0, 'no false hits');
    X.mark(P, run, 12, 'seen');
    const pr = X.progress(P, run);
    eq(X.list(P, run, { filter: 'caught' }).length, pr.caught, 'caught filter');
    eq(X.list(P, run, { filter: 'seen' }).length, pr.seen, 'seen filter includes the caught');
    eq(X.list(P, run, { filter: 'unknown' }).length, pr.unknown, 'unknown filter');
    eq(X.list(P, run, { filter: 'caught' }).length + X.list(P, run, { filter: 'unknown' }).length + (X.list(P, run, { filter: 'seen' }).length - pr.caught), 151, 'the three filters cover the roster once');
});

t('the dex preflight says when an entry is bare', () => {
    const P = proj();
    ok(X.verify(P).ok, 'the shipped dex passes');
    const keep = P.mon.monsters[0].cryptid, keepLore = P.mon.monsters[0].lore;
    P.mon.monsters[0].cryptid = ' ';
    eq(X.verify(P).checks.find(c => c.id === 'cryptid').status, 'warn', 'missing inspiration');
    P.mon.monsters[0].cryptid = keep; P.mon.monsters[0].lore = 'short';
    eq(X.verify(P).checks.find(c => c.id === 'lore').status, 'warn', 'missing entry');
    P.mon.monsters[0].lore = keepLore;
    ok(X.verify(P).ok, 'restoring them passes again');
});

t('the studio carries the in-game dex screen and its buttons', () => {
    ok(/nrmon_dex\.js/.test(txt('editor/build_editor.py')), 'the module is in the bundle');
    const ed = txt('editor/editor_mon.js');
    ok(/\['dex', 'Dex'\]/.test(ed), 'the tab exists');
    ok(/monDexPanel/.test(ed), 'the screen is drawn');
    ok(/NRMonDex\.list/.test(ed) && /NRMonDex\.sync/.test(ed), 'the screen reads the module');
    ok(/cryptid/.test(ed) && /lore/.test(ed), 'the cards show the cryptid and the entry');
    ok(/Its dex entry/.test(ed), 'the battle screen links to the entry');
    ok(/P\.mon\.dex/.test(ed), 'the screen says the marks are saved with the project');
    ok(/NRMonDex\.progress\(P, run\)/.test(ed), 'the bench counts the same saved notebook');
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
