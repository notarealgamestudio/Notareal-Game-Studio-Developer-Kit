// Technical machines: gyms give them, roads hide them, shops sell them, and a monster learns the move.
// Also the parts half of the same request: a fitted part changes the look and lends its own ability.
// node tests/test_montm.js
const fs = require('fs'), path = require('path');
const M = require('../kit/nrmon.js'), C = require('../kit/nrmon_care.js'), B = require('../kit/nrmon_battle.js');
const A = require('../kit/nrmon_art.js'), TM = require('../kit/nrmon_tm.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const txt = p => fs.readFileSync(path.join(__dirname, '..', p), 'utf8');
const proj = () => ({ mon: M.defaultProject() });
const newRun = P => { const r = C.newRun(P, 11); while (!r.party.length) r.party.push(C.newMon(P, 1, 12)); return r; };

t('the shipped machine table passes its own preflight', () => {
    const P = proj(), v = TM.verify(P);
    ok(v.ok, v.checks.filter(c => c.status === 'fail').map(c => c.label + ': ' + c.detail).join(' | '));
    eq(TM.cfg(P).length, 14, 'machines');
    eq(TM.verify(P).checks.filter(c => c.status === 'warn').length, 0, 'no warnings');
});

t('every gym leader and the Champion hands out their own machine', () => {
    const P = proj();
    const leaders = P.mon.trainers.filter(x => /^(Leader|Champion)\b/i.test(x.name));
    eq(leaders.length, 8, 'leaders');
    for (const tr of leaders) {
        const mine = TM.forTrainer(P, tr.id);
        eq(mine.length, 1, tr.name);
        eq(TM.moveOf(P, mine[0]).type, P.mon.towns.find(t2 => t2.leader === tr.id).gymType, tr.name + ' teaches its own type');
    }
});

t('beating a leader awards the TM once, and only once', () => {
    const P = proj(), run = newRun(P);
    eq(TM.bag(P, run).length, 0, 'starts empty');
    const first = TM.award(P, run, 3);
    eq(first.length, 1, 'one machine');
    eq(first[0].tm.name, 'TM Tide', 'the tide gym');
    eq(first[0].mv.name, 'Tidalwave', 'and its move');
    eq(TM.award(P, run, 3).length, 0, 'no duplicate on a rematch');
    eq(TM.bag(P, run).length, 1, 'owned once');
    eq(TM.award(P, run, 99).length, 0, 'an unknown trainer gives nothing');
});

t('roads hide machines and the shop sells them for gold', () => {
    const P = proj(), run = newRun(P);
    const road = TM.forRoute(P, 9);
    eq(road.length, 1, 'one on route 9');
    eq(road[0].name, 'TM Thunder', 'the road machine');
    const got = TM.pickup(P, run, 9);
    eq(got.length, 1, 'picked up');
    eq(TM.pickup(P, run, 9).length, 0, 'only once');
    eq(TM.pickupAll(P, run).length, 3, 'the other three roads');
    ok(TM.buy(P, run, 13).ok === false, 'too poor at the start');
    run.money = 5000;
    const bought = TM.buy(P, run, 13);
    ok(bought.ok, 'can buy once there is money');
    eq(run.money, 2400, 'price taken');
    ok(TM.buy(P, run, 13).ok === false, 'already owned');
    eq(TM.shop(P, run, 8)[0].owned, true, 'the shop knows it is owned');
});

t('a machine teaches its move, replacing the weakest when the slots are full', () => {
    const P = proj(), run = newRun(P), mon = run.party[0];
    mon.moves = [];
    mon.pp = {};
    const weak = 44, strong = 9;
    mon.moves = [weak, 15, 19, 32];
    TM.give(P, run, 13);
    mon.pp = { 44: 5, 15: 5, 19: 5, 32: 5 };
    const full = TM.teach(P, run, 0, 13);
    ok(full.needsSlot, 'asks before forgetting');
    const taught = TM.teach(P, run, 0, 13, { replace: true });
    ok(taught.ok, taught.reason);
    ok(taught.forgotten, 'a move was forgotten');
    eq(taught.mv.name, 'Mirror', 'the machine move');
    ok(mon.moves.indexOf(taught.mv.id) >= 0, 'the move is on the monster');
    eq(mon.pp[taught.mv.id] > 0, true, 'it has PP');
});

t('a single-use machine is used up, a reusable one stays', () => {
    const P = proj(), run = newRun(P);
    TM.give(P, run, 1);
    P.mon.tms.find(x => x.id === 1).reusable = false;
    run.party[0].moves = [];
    const r = TM.teach(P, run, 0, 1);
    ok(r.ok, r.reason);
    eq(r.used, true, 'used up');
    eq(TM.owned(run, 1), false, 'no longer in the bag');
    TM.give(P, run, 2);
    run.party[0].moves = [];
    const r2 = TM.teach(P, run, 0, 2);
    eq(r2.used, false, 'reusable');
    eq(TM.owned(run, 2), true, 'still owned');
});

t('a fitted part changes the drawing and lends an ability only while worn', () => {
    const P = proj(), run = newRun(P), mon = run.party[0];
    mon.moves = [];
    const base = A.look(P, mon);
    const baseArt = A.signature(base);
    ok(A.parts(P, base, { tier: 'gba' }).length > 0, 'draws something');
    const part = P.mon.care.parts.find(p => p.id === 2);
    ok(part.ability > 0, 'the armgun carries an ability');
    const eq2 = C.equip(P, run, 0, 2);
    ok(eq2.ok, eq2.msgs && eq2.msgs.join(', '));
    const look = A.look(P, mon);
    ok(A.signature(look) !== baseArt, 'the look changed');
    eq(look.art.eyes, part.look.eyes < 0 ? base.art.eyes : part.look.eyes, 'part eyes');
    eq(look.art.horns, part.look.horns < 0 ? base.art.horns : part.look.horns, 'part horns');
    eq(look.tint, part.look.tint < 0 ? base.tint : part.look.tint, 'part palette');
    eq(look.partMark, part.mark, 'part accessory');
    ok(A.parts(P, look, { tier: 'gba' }).length > A.parts(P, base, { tier: 'gba' }).length, 'the accessory is drawn');
    const ab = B.abilityOf(P, mon);
    ok(ab, 'has an ability');
    eq(ab.id, part.ability, 'the part ability wins');
    mon.part = 0;
    C.recalc(P, mon);
    eq(mon.part, 0, 'part removed');
    mon.ability = 0;
    eq(B.abilityOf(P, mon).kind, 'none', 'no part ability once the part is off');
    const speciesId = P.mon.battle.abilities[1].id;
    mon.ability = speciesId;
    eq(B.abilityOf(P, mon).id, speciesId, 'back to the species ability');
    ok(part.ability !== speciesId, 'the part ability is its own');
});

t('every part with an ability can be read from the data, and the look fields are all valid', () => {
    const P = proj(), parts = P.mon.care.parts, F = M.ART_FEATURES;
    ok(parts.length >= 8, 'parts: ' + parts.length);
    ok(parts.filter(p => p.ability > 0).length >= 4, 'parts with abilities');
    for (const p of parts) {
        for (const k of ['eyes', 'horns', 'wings', 'aura', 'pattern']) {
            ok(p.look[k] === -1 || (p.look[k] >= 0 && p.look[k] < F[k].length), p.name + '.' + k + '=' + p.look[k]);
        }
        ok(p.look.tint === -1 || (p.look.tint >= 0 && p.look.tint < 16), p.name + '.tint');
        ok(['', 'plate', 'ring', 'visor', 'crown'].indexOf(p.mark) >= 0, p.name + '.mark=' + p.mark);
    }
});

t('the studio edits all of it on screen: TMs, part looks, trainer stories', () => {
    const ed = txt('editor/editor_mon.js');
    ok(/Technical machines/.test(ed), 'a TMs section');
    ok(/NRMonTM\.teach/.test(ed), 'teaching from the bench');
    ok(/NRMonTM\.pickupAll/.test(ed), 'road pickups');
    ok(/Ability while worn/.test(ed), 'a part ability control');
    ok(/Accessory/.test(ed), 'a part accessory control');
    ok(/Background story/.test(ed), 'a trainer story field');
    ok(/The world before the game/.test(ed), 'a history editor');
    ok(/NRMonArt\.look/.test(ed), 'portraits use the part look');
    ok(/nrmon_tm\.js/.test(txt('editor/build_editor.py')), 'the module ships in the studio');
    ok(fs.existsSync(path.join(__dirname, '..', 'kit/nrmon_tm.js')), 'the module exists');
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
