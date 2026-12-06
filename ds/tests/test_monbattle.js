// The Pokemon half of the monster-collection RPG: the type matrix, physical/special split, status
// conditions, stat stages, PP and learnsets, switching and fainting, balls and the box, trainer teams,
// experience, evolution methods, natures, abilities and held items.
// node tests/test_monbattle.js
const fs = require('fs'), path = require('path');
const M = require('../kit/nrmon.js'), D = require('../kit/nrmon_data.js'), C = require('../kit/nrmon_care.js'), B = require('../kit/nrmon_battle.js'), PC = require('../kit/nrmon_pc.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const near = (a, b, tol, m) => { if (Math.abs(a - b) > tol) throw new Error((m || '') + ' expected about ' + b + ', got ' + a); };
const txt = p => fs.readFileSync(path.join(__dirname, '..', p), 'utf8');
const P = () => ({ mon: M.defaultProject() });
// a monster with a known moveset, so a test is about one rule and not about the learnset
const fixed = (p, species, level, moves) => {
    const run = C.newRun(p, 11), mon = C.newMon(p, species, level);
    mon.moves = moves.slice(); mon.pp = {};
    for (const id of mon.moves) mon.pp[id] = B.moveOf(p, id).pp;
    run.party = [mon];
    B.ensure(p, mon);
    return { run: run, mon: mon };
};
const move = (id, type, power, cls, extra) => Object.assign({ id: id, name: 'T' + id, type: type, power: power, acc: 100, pp: 20, effect: 0, amount: 0, cls: cls, priority: 0 }, extra || {});

t('the battle layer ships complete: matrix, natures, abilities, held items and rules', () => {
    const p = P(), b = p.mon.battle;
    ok(b && b.rules, 'battle block');
    eq(b.chart.length, 13, 'chart rows');
    ok(b.chart.every(r => r.length === 13), 'chart is 13 x 13');
    ok(b.natures.length >= 10, 'natures ' + b.natures.length);
    ok(b.abilities.length >= 6, 'abilities ' + b.abilities.length);
    ok(b.held.length >= 4, 'held items ' + b.held.length);
    const v = B.verify(p);
    ok(v.ok, v.checks.filter(c => c.status === 'fail').map(c => c.label + ': ' + c.detail).join('; '));
});

t('battle defaults are copied per project, not shared', () => {
    const a = P(), b = P(), base = b.mon.battle.chart[1][2];
    a.mon.battle.chart[1][2] = 2;
    a.mon.battle.rules.crit = 0.5;
    eq(b.mon.battle.chart[1][2], base, 'matrix is independent');
    near(b.mon.battle.rules.crit, 0.0625, 1e-9, 'rules are independent');
});

t('a move reads both of the defender\'s types', () => {
    const p = P();
    const dual = p.mon.monsters.find(m => m.t2);           // a dual-typed species
    ok(dual, 'a dual-typed species exists');
    const single = p.mon.monsters.find(m => !m.t2 && m.t1 === dual.t1);
    const chart = p.mon.battle.chart;
    const type = 8;                                         // gloom: beats beast, neutral on bloom
    const expectedDual = chart[type][dual.t1] * chart[type][dual.t2];
    eq(B.eff(p, type, dual), expectedDual, 'dual typing multiplies both columns');
    if (single) eq(B.eff(p, type, single), chart[type][single.t1], 'single typing reads one column');
    ok(B.eff(p, type, dual) !== chart[type][dual.t1], 'the second type changes the result');
});

t('immunities are real and the engine reports them', () => {
    const p = P();
    eq(B.eff(p, 6, { t1: 5, t2: 0 }), 0, 'spark cannot touch a stone monster');
    eq(B.eff(p, 5, { t1: 7, t2: 0 }), 0, 'stone cannot touch a gale monster');
    eq(B.eff(p, 10, { t1: 8, t2: 0 }), 0, 'beast cannot touch a gloom monster');
});

t('same-type bonus and the damage roll apply to the formula', () => {
    const p = P(), x = fixed(p, 1, 30, [1, 2, 3]);
    const foe = B.makeMon(p, 10, 30), foeSp = B.speciesOf(p, foe.species);
    const st = () => ({ seed: 99, log: [] });
    const stages = B.freshStages();
    const ownSp = B.speciesOf(p, x.mon.species);
    // a neutral type that is not the attacker's own: gloom against a gale defender is 1x
    const neutral = 8;
    const stabMove = move(90, ownSp.t1, 60, ownSp.spa > ownSp.atk ? 1 : 0);
    const plainMove = move(91, neutral, 60, ownSp.spa > ownSp.atk ? 1 : 0);
    const r1 = B.damageRoll(p, st(), x.mon, foe, stabMove, stages, B.freshStages());
    const r2 = B.damageRoll(p, st(), x.mon, foe, plainMove, stages, B.freshStages());
    const e1 = B.eff(p, stabMove.type, foeSp), e2 = B.eff(p, plainMove.type, foeSp);
    ok(e1 > 0 && e2 > 0, 'both moves reach the defender (' + e1 + ', ' + e2 + ')');
    near(r1.dmg / r2.dmg, (1.5 / 1) * (e1 / e2), 0.05, 'STAB is a 1.5x multiplier on top of the type chart');
});

t('physical and special moves read different stats', () => {
    const p = P(), x = fixed(p, 1, 40, [1, 2, 3]);
    x.mon.bonus = { hp: 0, atk: 0, def: 0, spd: 0 };
    const sp = B.speciesOf(p, x.mon.species);
    sp.atk = 20; sp.spa = 200;                             // a special attacker
    const foe = B.makeMon(p, 10, 40);
    const phys = B.damageRoll(p, { seed: 5 }, x.mon, foe, move(1, 0, 60, 0), B.freshStages(), B.freshStages());
    const spec = B.damageRoll(p, { seed: 5 }, x.mon, foe, move(2, 0, 60, 1), B.freshStages(), B.freshStages());
    ok(spec.dmg > phys.dmg * 2, 'special damage (' + spec.dmg + ') should dwarf physical (' + phys.dmg + ')');
});

t('burn halves physical damage and nothing else', () => {
    const p = P(), x = fixed(p, 1, 30, [1, 2, 3]);
    const foe = B.makeMon(p, 10, 30);
    const mv = move(1, 0, 70, 0);
    const clean = B.damageRoll(p, { seed: 21 }, x.mon, foe, mv, B.freshStages(), B.freshStages());
    x.mon.status = 'brn';
    const burned = B.damageRoll(p, { seed: 21 }, x.mon, foe, mv, B.freshStages(), B.freshStages());
    near(burned.dmg / clean.dmg, p.mon.battle.rules.burnMul, 0.03, 'burn multiplier');
    const spec = B.damageRoll(p, { seed: 21 }, x.mon, foe, move(2, 0, 70, 1), B.freshStages(), B.freshStages());
    ok(spec.dmg > 0, 'special moves are not weakened by a burn');
});

t('status conditions stop a turn: sleep, paralysis and freeze', () => {
    const p = P(), x = fixed(p, 1, 30, [1, 2, 3]);
    x.mon.status = 'slp'; x.mon.sleep = 2;
    const st = B.begin(p, x.run, { species: 10, level: 5, seed: 3 });
    st.own = x.mon; st.ownIndex = 0;
    const before = st.foe.hp;
    B.action(p, st, { kind: 'move', i: 0 });
    ok(st.log.join(' ').includes('fast asleep'), 'it slept through the turn');
    eq(st.foe.hp, before, 'the foe was not hurt while our monster slept');
    x.mon.status = 'frz';
    const st2 = B.begin(p, x.run, { species: 10, level: 5, seed: 3 });
    st2.own = x.mon;
    B.action(p, st2, { kind: 'move', i: 0 });
    ok(/frozen solid|thawed/.test(st2.log.join(' ')), 'freeze is announced');
});

t('PP is spent and an empty moveset falls back to Struggle', () => {
    const p = P(), x = fixed(p, 1, 30, [1, 2, 3]);
    const pp0 = x.mon.pp[1];
    const st = B.begin(p, x.run, { species: 10, level: 20, seed: 9 });
    st.own = x.mon;
    B.action(p, st, { kind: 'move', i: 0 });
    eq(x.mon.pp[1], pp0 - 1, 'one PP spent');
    for (const id of x.mon.moves) x.mon.pp[id] = 0;
    const st2 = B.begin(p, x.run, { species: 10, level: 20, seed: 9 });
    st2.own = x.mon;
    B.action(p, st2, { kind: 'move', i: 0 });
    ok(st2.log.join(' ').includes('Struggle'), 'Struggle when every move is out of PP');
});

t('stat stages stop at plus or minus six', () => {
    const p = P(), s = B.freshStages(), st = { log: [] };
    for (let i = 0; i < 12; i++) B.bump(st, s, 'atk', 1, B.say, 'It', true);
    eq(s.atk, 6, 'attack stage cap');
    near(B.stageMul(6), 4, 1e-9, 'plus six is four times');
    near(B.stageMul(-6), 1 / 4, 1e-9, 'minus six is a quarter');
    near(B.stageMul(0), 1, 1e-9, 'neutral');
});

t('a party of six switches, and a faint asks for another', () => {
    const p = P(), run = C.newRun(p, 5);
    run.party.push(C.newMon(p, 4, 6));
    B.prepare(p, run);
    const st = B.begin(p, run, { species: 10, level: 4, seed: 4 });
    const first = st.ownIndex;
    B.action(p, st, { kind: 'switch', i: 1 });
    ok(st.ownIndex !== first, 'the active monster changed');
    eq(st.own, run.party[1], 'the new monster is active');
    eq(st.stagesA.atk, 0, 'stages reset on the way in');
    run.party[0].hp = 0; run.party[1].hp = 1;
    st.own = run.party[1]; st.ownIndex = 1;
    B.afterFaint(p, st, 'own');
    ok(st.needSwitch, 'the game asks for another monster');
    ok(!st.over, 'the battle is not over while one can fight');
    run.party[0].hp = 0; run.party[1].hp = 0;
    st.needSwitch = false;
    B.afterFaint(p, st, 'own');
    ok(st.over && st.winner === 'foe', 'no monsters left ends the battle');
    ok(run.party.every(m => m.hp > 0), 'the party wakes up at the ranch');
});

t('a ball fills the party and then the box', () => {
    const p = P(), run = C.newRun(p, 6);
    while (run.party.length < 6) run.party.push(C.newMon(p, 10, 5));
    const ball = p.mon.items.find(i => i.kind === 0);
    run.items[ball.id] = 5;
    const box0 = PC.count(p, run).used;
    const st = B.begin(p, run, { species: 10, level: 5, seed: 12 });
    st.foe.hp = 1;
    const r = B.throwBall(p, st, ball.id);
    ok(r.ok && r.caught, 'a nearly-dead monster is caught');
    eq(run.party.length, 6, 'the party stays at six');
    eq(PC.count(p, run).used, box0 + 1, 'the PC box takes the catch');
    eq(st.winner, 'caught', 'the battle ends as a catch');
    eq(run.dex.caught[st.foe.species], 1, 'the dex records it');
});

t('a trainer battle sends out its whole team and pays prize money', () => {
    const p = P(), run = C.newRun(p, 8), mon = run.party[0];
    mon.level = 60; C.recalc(p, mon); mon.hp = mon.maxhp;
    const trainer = p.mon.trainers[0];
    const st = B.begin(p, run, { trainer: trainer.id, seed: 2 });
    ok(st.foeTeam.length >= 1, 'team size ' + st.foeTeam.length);
    ok(st.log.join(' ').includes('wants to battle'), 'the trainer announces itself');
    const money0 = run.money;
    for (let i = 0; i < st.foeTeam.length; i++) {
        st.foe.hp = 1;
        st.own.hp = B.stats(p, st.own).maxhp;
        const r = B.action(p, st, { kind: 'move', i: 0 });
        ok(r.ok, 'a turn resolved: ' + st.log.slice(-2).join(' '));
        if (st.over) break;
    }
    ok(st.over && st.winner === 'own', 'the trainer is beaten: ' + st.log.slice(-2).join(' '));
    eq(run.money, money0 + trainer.reward, 'prize money is paid');
});

t('experience levels a monster up and it learns its level move', () => {
    const p = P(), run = C.newRun(p, 3), mon = run.party[0];
    const sp = B.speciesOf(p, mon.species);
    sp.learn = [{ lv: mon.level + 1, move: p.mon.moves[4].id }];
    mon.moves = [p.mon.moves[0].id]; mon.pp = {}; mon.pp[mon.moves[0]] = 20;
    mon.exp = mon.level * p.mon.battle.rules.levelCost - 1;
    const st = { log: [], run: run, seed: 1 };
    B.gainExp(p, st, mon, 5);
    eq(mon.level, 6, 'level 5 -> 6');
    ok(mon.moves.includes(p.mon.moves[4].id), 'the level-six move was learned');
    ok(st.log.some(l => /grew to level/.test(l)), 'the level up is announced');
});

t('four moves is the cap and a stronger move replaces the weakest', () => {
    const p = P(), run = C.newRun(p, 3), mon = run.party[0];
    const weak = p.mon.moves[0].id, strong = p.mon.moves.find(m => m.power >= 80).id;
    mon.moves = [weak, weak + 1, weak + 2, weak + 3]; mon.pp = {};
    const sp = B.speciesOf(p, mon.species);
    sp.learn = [{ lv: mon.level + 1, move: strong }];
    mon.exp = mon.level * p.mon.battle.rules.levelCost - 1;
    B.gainExp(p, { log: [], seed: 1 }, mon, 5);
    eq(mon.moves.length, 4, 'still four moves');
    ok(mon.moves.includes(strong), 'the strong move took a slot');
});

t('evolution by level, by item and by friendship', () => {
    const p = P();
    // level
    {
        const run = C.newRun(p, 4), mon = run.party[0], sp = B.speciesOf(p, mon.species);
        ok(sp.evoTo && sp.evoLv, 'the starter evolves');
        mon.level = sp.evoLv - 1; mon.exp = mon.level * p.mon.battle.rules.levelCost - 1;
        B.gainExp(p, { log: [], seed: 1 }, mon, 60);
        eq(mon.species, sp.evoTo, 'level evolution');
    }
    // item
    {
        const run = C.newRun(p, 4), mon = run.party[0], sp = B.speciesOf(p, mon.species);
        sp.evoMethod = 'item'; sp.evoItem = 8; sp.evoTo = p.mon.monsters[5].id;
        run.items[8] = 1;
        const r = B.evolveItem(p, run, 0, 8);
        ok(r.ok, 'item evolution ran');
        eq(mon.species, p.mon.monsters[5].id, 'the stone changed it');
        eq(run.items[8], 0, 'the stone was spent');
    }
    // friendship
    {
        const run = C.newRun(p, 4), mon = run.party[0], sp = B.speciesOf(p, mon.species);
        sp.evoMethod = 'friend'; sp.evoFriend = 10; sp.evoLv = 1; sp.evoTo = p.mon.monsters[5].id;
        mon.loyalty = 80; mon.level = 1;
        ok(B.evolveAtLevel(p, { log: [] }, mon), 'friendship evolution');
        eq(mon.species, p.mon.monsters[5].id, 'it evolved on friendship');
    }
});

t('natures, abilities and held items change the numbers', () => {
    const p = P(), run = C.newRun(p, 4), mon = run.party[0];
    mon.level = 30; C.recalc(p, mon);
    mon.nature = 1;
    const neutral = B.stats(p, mon);
    mon.nature = 2;                                        // Lonely: attack up, defence down
    const lonely = B.stats(p, mon);
    ok(lonely.atk > neutral.atk, 'nature raised attack');
    ok(lonely.def < neutral.def, 'nature lowered defence');
    mon.nature = 1;
    const plainSpe = B.stats(p, mon).spe;
    mon.ability = p.mon.battle.abilities.find(a => a.kind === 'swift').id;
    ok(B.stats(p, mon).spe > plainSpe, 'Swift raises speed');
    mon.ability = 0;
    mon.hp = 5;
    mon.held = p.mon.battle.held.find(h => h.kind === 'leftovers').id;
    const st = { log: [], run: run, seed: 1, over: false, needSwitch: false, stagesA: B.freshStages(), stagesB: B.freshStages(), kind: 'wild' };
    st.own = mon; st.foe = B.makeMon(p, 10, 30);
    const hp0 = mon.hp;
    B.endOfTurn(p, st);
    ok(mon.hp > hp0, 'leftovers healed ' + hp0 + ' -> ' + mon.hp);
});

t('the preflight catches a broken chart and a broken nature', () => {
    const p = P();
    p.mon.battle.chart[1][2] = 3;
    p.mon.battle.natures[1].up = 'luck';
    const v = B.verify(p);
    ok(!v.ok, 'broken rules are refused');
    ok(v.checks.some(c => c.id === 'chart' && c.status === 'fail'), 'chart cell flagged');
    ok(v.checks.some(c => c.id === 'natures' && c.status === 'fail'), 'nature stat flagged');
});

t('learnsets are deterministic and reference real moves', () => {
    const p = P(), ids = new Set(p.mon.moves.map(m => m.id));
    for (const sp of p.mon.monsters.slice(0, 30)) {
        const a = B.learnset(p, sp), b = B.learnset(p, sp);
        ok(a.length >= 3, sp.name + ' learnset ' + a.length);
        eq(JSON.stringify(a), JSON.stringify(b), 'same species, same learnset');
        ok(a.every(e => ids.has(e.move) && e.lv >= 1 && e.lv <= 100), sp.name + ' learnset resolves');
        ok(a.every((e, i) => !i || e.lv >= a[i - 1].lv), sp.name + ' learnset is in level order');
    }
});

t('the battle layer is studio-side: it does not grow the cartridge block', () => {
    const p = P();
    const plain = M.build({ mon: Object.assign({}, p.mon, { battle: undefined }) }, {});
    eq(M.build(p, {}).used, plain.used, 'the packed game is unchanged by the battle rules');
});

t('the studio carries the battle module, its tab and the battle screen', () => {
    ok(/nrmon_battle\.js/.test(txt('editor/build_editor.py')), 'the editor bundle lists the module');
    const ed = txt('editor/editor_mon.js');
    ok(/Battle rules/.test(ed), 'the Battle rules tab exists');
    ok(/monBattlePanel/.test(ed) && /NRMonBattle\.action/.test(ed), 'the ranch bench plays a battle');
    ok(/monSelect\('Ability'/.test(ed) && /Learnset/.test(ed), 'species carry an ability and a learnset');
    ok(/Type chart/.test(ed), 'the chart is editable');
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
