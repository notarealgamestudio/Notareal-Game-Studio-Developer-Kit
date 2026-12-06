// The care layer of the monster-collection RPG: training, fatigue/stress/lifespan, parts and software,
// battery sparking, combining, wild battles with the engine's own maths, catching and tournaments.
// node tests/test_moncare.js
const fs = require('fs'), path = require('path');
const M = require('../kit/nrmon.js'), D = require('../kit/nrmon_data.js'), C = require('../kit/nrmon_care.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const txt = p => fs.readFileSync(path.join(__dirname, '..', p), 'utf8');
const P = () => ({ mon: M.defaultProject() });

t('the care layer ships complete: drills, parts, batteries, sparks, combines, ranks, rules', () => {
    const p = P(), c = p.mon.care;
    ok(c && c.rules, 'care block');
    ok(c.drills.length >= 8, 'drills ' + c.drills.length);
    ok(c.parts.length >= 6, 'parts ' + c.parts.length);
    ok(c.batteries.length >= 8, 'batteries ' + c.batteries.length);
    ok(c.sparks.length >= 12, 'spark recipes ' + c.sparks.length);
    ok(c.combines.length >= 6, 'combine recipes ' + c.combines.length);
    eq(c.ranks.length, 4, 'ranks');
    const v = C.verify(p);
    ok(v.ok, v.checks.filter(x => x.status === 'fail').map(x => x.label + ': ' + x.detail).join('; '));
    eq(new Set(c.drills.map(d => d.stat)).size, 4, 'every stat has a drill');
    ok(c.drills.some(d => d.drop), 'at least one heavy drill costs a stat');
    ok(c.ranks.every(r => r.species.length === 3 && r.species.every(id => p.mon.monsters.some(m => m.id === id))), 'tournament teams resolve');
});

t('care defaults are copied per project, not shared between them', () => {
    const a = P(), b = P();
    a.mon.care.drills[0].gain = 99;
    a.mon.care.rules.lifeStart = 12;
    ok(b.mon.care.drills[0].gain !== 99, 'drills are independent');
    eq(b.mon.care.rules.lifeStart, 150, 'rules are independent');
    eq(a.mon.care, a.mon.care, 'same object on one project');
});

t('a new run starts with a monster, batteries, a part and balls', () => {
    const p = P(), run = C.newRun(p, 7);
    eq(run.party.length, 1, 'party');
    eq(run.party[0].level, 5, 'starter level');
    eq(run.party[0].hp, run.party[0].maxhp, 'starter is healthy');
    ok(Object.keys(run.battery).length >= 8, 'batteries stocked');
    ok(Object.keys(run.parts).length >= 1, 'a part in the workshop');
    ok(Object.values(run.items).some(n => n > 0), 'balls in the bag');
    eq(run.week, 1, 'week one');
});

t('a drill raises its stat and costs fatigue, stress and a week of life', () => {
    const p = P(), run = C.newRun(p), mon = run.party[0];
    const gain0 = mon.bonus.atk, life0 = mon.life;
    const r = C.train(p, run, 0, 2);   // Sparring raises attack
    ok(r.ok, 'train ok: ' + JSON.stringify(r.msgs));
    ok(mon.bonus.atk > gain0, 'attack bonus ' + gain0 + ' -> ' + mon.bonus.atk);
    ok(mon.fatigue > 0 && mon.stress > 0, 'fatigue ' + mon.fatigue + ', stress ' + mon.stress);
    ok(mon.life < life0, 'life ' + life0 + ' -> ' + mon.life);
    eq(run.week, 2, 'one week passed');
    eq(mon.atk, C.statOther(C.species(p, mon.species).atk, mon.level) + mon.bonus.atk, 'attack follows the base stat line');
});

t('heavy drills trade a second stat and a tired monster trains worse', () => {
    const p = P(), run = C.newRun(p), mon = run.party[0];
    const hp0 = mon.bonus.hp;
    C.train(p, run, 0, 5);             // Hill Run: speed up, HP down
    ok(mon.bonus.spd > 0, 'speed rose');
    eq(mon.bonus.hp, Math.max(0, hp0 - 1), 'hp fell by the drill cost');
    mon.fatigue = 95; mon.stress = 95;
    const life = mon.life, r = C.train(p, run, 0, 2);
    ok(r.tired || mon.life < life - 1, 'over-trained monster loses extra weeks or refuses');
    ok(C.lifeIndex(p, mon) > p.mon.care.rules.lifeLossAt, 'life index is over the safe line');
    ok(['Weary', 'Tired', 'Strained'].includes(C.condition(p, mon)), 'condition reads ' + C.condition(p, mon));
});

t('rest clears fatigue and stress and heals, and a spent monster retires', () => {
    const p = P(), run = C.newRun(p), mon = run.party[0];
    mon.fatigue = 80; mon.stress = 60; mon.hp = 1;
    C.rest(p, run, 0);
    ok(mon.fatigue < 50, 'fatigue ' + mon.fatigue);
    ok(mon.stress < 45, 'stress ' + mon.stress);
    eq(mon.hp, mon.maxhp, 'healed');
    mon.life = 1;
    C.rest(p, run, 0);
    eq(run.party.length, 0, 'retired monster leaves the party');
    eq(run.retired.length, 1, 'retired list');
    ok(run.over, 'an empty ranch ends the run');
});

t('feeding spends the item, heals and calms the monster', () => {
    const p = P(), run = C.newRun(p), mon = run.party[0];
    const tonic = p.mon.items.find(i => i.kind === 1);
    run.items[tonic.id] = 2; mon.hp = 1; mon.stress = 30;
    const before = run.items[tonic.id];
    const r = C.feed(p, run, 0, tonic.id);
    ok(r.ok, 'feed');
    eq(run.items[tonic.id], before - 1, 'item spent');
    eq(mon.hp, Math.min(mon.maxhp, 1 + tonic.effect), 'healed by the item');
    ok(mon.stress < 30, 'stress fell');
});

t('sparking two batteries makes the recipe species and spends both', () => {
    const p = P(), run = C.newRun(p), recipe = p.mon.care.sparks[0];
    const n0 = run.party.length + run.box.length, a0 = run.battery[recipe.a], b0 = run.battery[recipe.b];
    const r = C.spark(p, run, recipe.a, recipe.b);
    ok(r.ok, 'spark');
    eq(r.species, recipe.species, 'recipe species');
    eq(run.battery[recipe.a], a0 - (recipe.a === recipe.b ? 2 : 1), 'battery A spent');
    eq(run.battery[recipe.b], b0 - (recipe.a === recipe.b ? 2 : 1), 'battery B spent');
    eq(run.party.length + run.box.length, n0 + 1, 'new monster joins');
    const odd = C.spark(p, run, p.mon.care.batteries[9].id, p.mon.care.batteries[4].id);
    ok(odd.ok, 'unlisted pair still wakes something');
    ok(odd.dud === false || odd.dud === true, 'dud flag is explicit');
});

t('combining two monsters leaves one child that inherits stats and level', () => {
    const p = P(), run = C.newRun(p);
    const recipe = p.mon.care.combines[0];
    run.party.push(C.newMon(p, recipe.a, 12), C.newMon(p, recipe.b, 14));
    run.party[1].bonus.atk = 20; run.party[2].bonus.atk = 10;
    const before = run.party.length;
    const r = C.combine(p, run, 1, 2);
    ok(r.ok, 'combine');
    eq(run.party.length, before - 1, 'two become one');
    eq(r.mon.species, recipe.species, 'recipe child');
    ok(r.mon.level >= 9 && r.mon.level <= 12, 'level carried by ' + Math.round(p.mon.care.rules.combineKeep * 100) + '% -> ' + r.mon.level);
    ok(r.mon.bonus.atk === Math.round(20 * p.mon.care.rules.combineInherit), 'inherited attack ' + r.mon.bonus.atk);
    ok(r.mon.life <= p.mon.care.rules.lifeStart && r.mon.life >= p.mon.care.rules.lifeStart - 2, 'a child starts with a full life (' + r.mon.life + ' of ' + p.mon.care.rules.lifeStart + ')');
});

t('parts add their stats and hold that much software', () => {
    const p = P(), run = C.newRun(p), mon = run.party[0];
    const part = p.mon.care.parts.find(x => (run.parts[x.id] || 0) > 0);
    const atk0 = mon.atk;
    C.equip(p, run, 0, part.id);
    eq(mon.atk, atk0 + part.atk, 'part attack');
    const first = p.mon.moves[0], second = p.mon.moves[1];
    ok(C.install(p, run, 0, first.id).ok, 'first program fits');
    if (part.slots >= 2) ok(C.install(p, run, 0, second.id).ok, 'second program fits');
    if (part.slots < 2) ok(!C.install(p, run, 0, second.id).ok, 'slots are a real limit');
    const moves = C.movesFor(p, mon);
    ok(moves.includes(first.id), 'software is in the move list');
});

t('a wild battle uses the engine damage/type maths and hands out experience', () => {
    const p = P(), run = C.newRun(p), mon = run.party[0];
    mon.level = 30; C.recalc(p, mon); mon.hp = mon.maxhp;
    const weak = p.mon.monsters.find(m => m.id === 10);   // Puffbat: the weakest first-route flyer
    const r = C.encounter(p, run, 0, { species: weak.id, level: 3 }, {});
    ok(r.ok, 'encounter');
    ok(r.win, 'a level 30 monster beats a level 3 one');
    ok(r.log.join(' ').includes('damage'), 'battle log has damage');
    ok(mon.exp > 0 || mon.level > 30, 'experience ' + mon.exp + ' at level ' + mon.level);
    // the dice are seeded: the same run seed and monster give the same fight
    const p2 = P(), run2 = C.newRun(p2, run.seed), mon2 = run2.party[0];
    mon2.level = 30; C.recalc(p2, mon2); mon2.hp = mon2.maxhp;
    const r2 = C.encounter(p2, run2, 0, { species: weak.id, level: 3 }, {});
    eq(r2.log.length, r.log.length, 'deterministic turn count');
});

t('a low-level monster can faint, and a ball can catch a weakened wild monster', () => {
    const p = P(), run = C.newRun(p), mon = run.party[0];
    const brute = p.mon.monsters.find(m => m.id === 150);  // The Hush
    const r = C.encounter(p, run, 0, { species: brute.id, level: 40 }, {});
    ok(r.ok && !r.win && mon.hp === 0, 'a level 5 starter faints against a level 40 legend');
    // catching: the engine's odds are ball effect x species catch x missing HP, rolled under 255
    let caught = 0, balls = 0;
    for (let seed = 1; seed <= 20; seed++) {
        const pp = P(), rr = C.newRun(pp, seed), mm = rr.party[0];
        mm.level = 12; C.recalc(pp, mm); mm.hp = mm.maxhp;
        const ball = pp.mon.items.find(i => i.kind === 0), foil = pp.mon.monsters.find(x => x.id === 10);
        rr.items[ball.id] = 20;
        const res = C.encounter(pp, rr, 0, { species: foil.id, level: 25 }, { ballId: ball.id, catchBelow: 1 });
        if (res.caught) caught++;
        balls += 20 - (rr.items[ball.id] || 0);
    }
    ok(caught > 0, 'at least one catch in 20 seeded runs (' + caught + ')');
    ok(balls > 0, 'balls were spent (' + balls + ')');
    const luck = C.ball(P(), (() => { const r = C.newRun(P(), 3); r.items[1] = 3; return r; })(), { species: 10, maxhp: 20, hp: 1 }, 1);
    ok(luck.chance >= 0 && luck.chance <= 255, 'chance is a 0..255 roll (' + luck.chance + ')');
});

t('evolving at the species level changes form and recalculates stats', () => {
    const p = P(), run = C.newRun(p), mon = run.party[0];
    const sp = C.species(p, mon.species);
    ok(sp.evoTo && sp.evoLv, 'the starter evolves');
    const before = mon.species;
    mon.level = sp.evoLv - 1; mon.exp = (mon.level * 24) - 1; C.recalc(p, mon); mon.hp = mon.maxhp;
    const log = [];
    C.gainExp(p, run, mon, 50, log);
    ok(mon.species !== before, 'evolved ' + before + ' -> ' + mon.species);
    ok(log.some(l => /evolves/.test(l)), 'evolution is announced');
    eq(run.dex.caught[mon.species], 1, 'dex records the new form');
});

t('tournaments charge the fee, pay the prize and open the next rank', () => {
    const p = P(), run = C.newRun(p), mon = run.party[0];
    mon.level = 60; C.recalc(p, mon); mon.hp = mon.maxhp;
    run.money = 5000;
    const rank = p.mon.care.ranks[0], money0 = run.money;
    const r = C.tournament(p, run, 0);
    ok(r.ok, 'tournament ran');
    ok(r.won, 'a level 60 monster wins the Rookie Cup');
    eq(run.money, money0 - rank.fee + rank.prize, 'fee out, prize in');
    eq(run.rank, 1, 'rank opened');
    eq(run.wins, 1, 'wins recorded');
});

t('the preflight catches broken care data', () => {
    const p = P();
    p.mon.care.sparks[0].species = 999;
    p.mon.care.drills[0].stat = 'luck';
    const v = C.verify(p);
    ok(!v.ok, 'broken data is refused');
    ok(v.checks.some(c => c.id === 'sparks' && c.status === 'fail'), 'spark recipe flagged');
    ok(v.checks.some(c => c.id === 'drillgain' && c.status === 'fail'), 'drill stat flagged');
});

t('care data does not grow the cartridge block', () => {
    const p = P();
    const plain = M.build({ mon: Object.assign({}, p.mon, { care: undefined }) }, {});
    const withCare = M.build(p, {});
    eq(withCare.used, plain.used, 'the packed game is unchanged by studio-only systems');
});

t('the studio carries the care module and its tabs', () => {
    ok(/nrmon_care\.js/.test(txt('editor/build_editor.py')), 'the editor bundle lists the module');
    ok(/Care & training/.test(txt('editor/editor_mon.js')) && /Ranch bench/.test(txt('editor/editor_mon.js')), 'the Care and Ranch tabs exist');
    ok(/monCareRun/.test(txt('editor/editor_mon.js')), 'the bench keeps a run');
    ok(/NRMonCare\.verify/.test(txt('editor/editor_mon.js')), 'the Care tab runs the preflight');
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
