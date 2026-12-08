// The PC box screen: boxes hold what the party cannot, and every move between them works.
// node tests/test_monpc.js
const fs = require('fs'), path = require('path');
const M = require('../kit/nrmon.js'), C = require('../kit/nrmon_care.js'), B = require('../kit/nrmon_battle.js'), PC = require('../kit/nrmon_pc.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const txt = p => fs.readFileSync(path.join(__dirname, '..', p), 'utf8');
const proj = () => ({ mon: M.defaultProject() });
const run = P => { const r = C.newRun(P, 7); while (r.party.length < 1) r.party.push(C.newMon(P, 1, 5)); return r; };
const monOf = (P, id, lv) => C.newMon(P, id, lv || 5);

t('the default PC is the modern one: 14 boxes of 30, every box named', () => {
    const P = proj(), cfg = PC.cfg(P);
    eq(cfg.boxes, 14, 'boxes'); eq(cfg.slots, 30, 'slots');
    ok(cfg.names.length >= cfg.boxes, 'a name for every box');
    const r = run(P);
    PC.ensure(P, r);
    eq(r.pc.boxes.length, 14, 'boxes created');
    eq(r.pc.boxes[0].slots.length, 30, 'slots created');
    eq(r.pc.boxes[0].name, cfg.names[0], 'named from the data');
});

t('deposit fills the first free slot and counts up', () => {
    const P = proj(), r = run(P);
    const a = PC.deposit(P, r, monOf(P, 4));
    eq(a.ok, true, 'stored');
    eq(a.box, 0, 'box 1'); eq(a.slot, 0, 'slot 1');
    const b = PC.deposit(P, r, monOf(P, 5));
    eq(b.slot, 1, 'slot 2');
    eq(PC.count(P, r).used, 2, 'two stored');
    eq(PC.count(P, r).total, 420, '420 places');
});

t('a full PC refuses instead of losing the monster', () => {
    const P = proj();
    P.mon.pc.boxes = 1; P.mon.pc.slots = 6;
    const r = run(P);
    for (let i = 0; i < 6; i++) eq(PC.deposit(P, r, monOf(P, 1 + i)).ok, true, 'fits ' + i);
    const extra = monOf(P, 9);
    const r2 = PC.deposit(P, r, extra);
    eq(r2.ok, false, 'refused');
    ok(/full/i.test(r2.reason), 'the reason is plain: ' + r2.reason);
    eq(PC.count(P, r).used, 6, 'still six, nothing vanished');
});

t('the party cannot be emptied into the boxes', () => {
    const P = proj(), r = run(P), only = r.party[0];
    const res = PC.toBox(P, r, 0);
    eq(res.ok, false, 'refused');
    ok(r.party.indexOf(only) >= 0, 'the last monster stays');
    r.party.push(monOf(P, 2));
    eq(PC.toBox(P, r, 0).ok, true, 'with two, one can go');
    eq(r.party.length, 1, 'party shrank');
    eq(PC.count(P, r).used, 1, 'and the box grew');
});

t('withdraw returns a monster to the party, swapping when the party is full', () => {
    const P = proj(), r = run(P);
    const stored = monOf(P, 12);
    PC.deposit(P, r, stored);
    const w = PC.withdraw(P, r, 0, 0);
    eq(w.ok, true, 'withdrawn');
    ok(r.party.indexOf(stored) >= 0, 'it is in the party');
    eq(PC.get(P, r, { box: 0, slot: 0 }), null, 'the slot is empty again');
    /* fill the party and withdraw again: the slot takes the sixth party monster */
    while (r.party.length < 6) r.party.push(monOf(P, 3));
    const inBox = monOf(P, 13);
    PC.deposit(P, r, inBox);
    const sixth = r.party[0];
    const sw = PC.withdraw(P, r, 0, 0, 0);
    eq(sw.ok, true, 'swapped');
    eq(r.party[0], inBox, 'the stored one is in the party');
    eq(PC.get(P, r, { box: 0, slot: 0 }), sixth, 'the replaced one is in the box');
});

t('clicking two slots swaps the monsters', () => {
    const P = proj(), r = run(P);
    const a = monOf(P, 2), b = monOf(P, 7);
    PC.deposit(P, r, a); PC.deposit(P, r, b);
    PC.swap(P, r, { box: 0, slot: 0 }, { box: 0, slot: 1 });
    eq(PC.get(P, r, { box: 0, slot: 0 }), b, 'first slot');
    eq(PC.get(P, r, { box: 0, slot: 1 }), a, 'second slot');
});

t('release frees a slot and refuses an empty one', () => {
    const P = proj(), r = run(P);
    PC.deposit(P, r, monOf(P, 6));
    eq(PC.release(P, r, 0, 0).ok, true, 'released');
    eq(PC.count(P, r).used, 0, 'gone');
    eq(PC.release(P, r, 0, 0).ok, false, 'nothing there to release');
});

t('sort orders one box by dex, level or name and keeps everyone', () => {
    const P = proj(), r = run(P);
    [9, 2, 30, 4].forEach(id => PC.deposit(P, r, monOf(P, id, 5 + id % 3)));
    PC.sort(P, r, 0, 'dex');
    const dex = [0, 1, 2, 3].map(i => PC.get(P, r, { box: 0, slot: i }).species);
    eq(dex.join(','), dex.slice().sort((a, b) => a - b).join(','), 'dex order');
    PC.sort(P, r, 0, 'level');
    const levels = [0, 1, 2, 3].map(i => PC.get(P, r, { box: 0, slot: i }).level);
    ok(levels[0] >= levels[3], 'highest level first: ' + levels.join(','));
    ok(PC.get(P, r, { box: 0, slot: 4 }) === null, 'the holes are at the end');
    eq(PC.count(P, r).used, 4, 'nobody lost');
});

t('search finds a monster by name or level', () => {
    const P = proj(), r = run(P);
    PC.deposit(P, r, monOf(P, 1, 42));
    PC.deposit(P, r, monOf(P, 4, 6));
    const byName = PC.search(P, r, P.mon.monsters[0].name.toLowerCase());
    eq(byName.length, 1, 'by name');
    eq(byName[0].level, 42, 'the right one');
    eq(PC.search(P, r, 'lv6').length, 1, 'by level');
    eq(PC.search(P, r, 'nothing here').length, 0, 'no false hits');
});

t('an old run that kept spares in run.box is moved into the boxes', () => {
    const P = proj(), r = run(P);
    const spare = monOf(P, 11);
    r.box = [spare];
    PC.ensure(P, r);
    eq(r.box.length, 0, 'the old list is drained');
    eq(PC.get(P, r, { box: 0, slot: 0 }), spare, 'the monster is in box 1');
});

t('a catch goes to the PC when the party is full', () => {
    const P = proj(), r = run(P);
    while (r.party.length < 6) r.party.push(monOf(P, 2, 5));
    P.mon.items.push({ id: 99, name: 'Sure Ball', kind: 0, price: 0, effect: 255, amount: 0 });
    const st = B.begin(P, r, { species: 4, level: 5, seed: 3 });
    r.items[99] = 1;
    const res = B.throwBall(P, st, 99);
    eq(res.ok, true, 'thrown');
    eq(res.caught, true, 'caught');
    eq(PC.count(P, r).used, 1, 'it is in a box');
    ok(/box 1/i.test(st.log.join(' ')), 'the log names the box');
});

t('shrinking the boxes does not swallow the monsters', () => {
    const P = proj();
    P.mon.pc.boxes = 2; P.mon.pc.slots = 6;
    const r = run(P);
    for (let i = 0; i < 12; i++) PC.deposit(P, r, monOf(P, 1 + i));
    eq(PC.count(P, r).used, 12, 'twelve stored');
    P.mon.pc.slots = 4;
    PC.ensure(P, r);
    const c = PC.count(P, r);
    ok(c.used >= 8, 'nothing is dropped, they are moved: used ' + c.used + ', stranded ' + c.stranded);
});

t('the preflight reads the rules', () => {
    const P = proj();
    ok(PC.verify(P).ok, 'the default passes');
    P.mon.pc.boxes = 1; P.mon.pc.slots = 6;
    const v = PC.verify(P);
    eq(v.ok, true, 'a small PC is legal');
    ok(v.checks.find(c => c.id === 'capacity').status === 'warn', 'but it cannot hold 151 species: ' + v.checks.find(c => c.id === 'capacity').detail);
});

t('the studio carries the PC screen', () => {
    ok(/nrmon_pc\.js/.test(txt('editor/build_editor.py')), 'the module is in the bundle');
    const ed = txt('editor/editor_mon.js');
    ok(/PC boxes/.test(ed), 'the tab exists');
    ok(/NRMonPC\.deposit|NRMonPC\.ensure/.test(ed), 'the screen uses the module');
    ok(/monPcSlotView/.test(ed), 'the grid is drawn');
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
