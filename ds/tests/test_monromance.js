// Romance: two gyms quietly open a relationship meter on every opposite-gender NPC, and at the top you can
// ask them out. After that they give you a life line, a tip and encouragement.
// node tests/test_monromance.js
const fs = require('fs'), path = require('path');
const M = require('../kit/nrmon.js'), C = require('../kit/nrmon_care.js'), R = require('../kit/nrmon_romance.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const txt = p => fs.readFileSync(path.join(__dirname, '..', p), 'utf8');
const proj = () => ({ mon: M.defaultProject() });
const newRun = P => C.newRun(P, 13);

t('the shipped cast passes the preflight, with a gender and lines for everyone', () => {
    const P = proj(), v = R.verify(P), m = M.normalize(P);
    ok(v.ok, v.checks.filter(c => c.status === 'fail').map(c => c.label + ': ' + c.detail).join(' | '));
    eq(v.checks.filter(c => c.status === 'warn').length, 0, 'no warnings');
    eq(m.trainers.length, 32, 'NPCs');
    ok(m.trainers.every(x => x.gender === 'f' || x.gender === 'm'), 'every NPC has a gender');
    ok(m.trainers.every(x => x.dating.length > 20 && x.tip.length > 15 && x.cheer.length > 10), 'every NPC has three lines');
});

t('nothing happens until two gyms are beaten, and only gym leaders count', () => {
    const P = proj(), run = newRun(P);
    eq(R.unlocked(P, run), false, 'locked at the start');
    eq(R.crestsLeft(P, run), 2, 'two crests to go');
    eq(R.talk(P, run, 4).ok, false, 'talking does nothing yet');
    eq(R.recordWin(P, run, 12).ok, false, 'a route trainer is not a gym');
    eq(R.gyms(P, run), 0, 'still none');
    const first = R.recordWin(P, run, 1);
    ok(first.ok && !first.unlocked, 'one gym is not enough');
    const second = R.recordWin(P, run, 2);
    ok(second.ok && second.unlocked && second.newly, 'the second gym opens it');
    ok(!R.recordWin(P, run, 2).newly, 'only once');
    eq(R.unlocked(P, run), true, 'open now');
});

t('only the opposite gender gets a meter, and the player can be either', () => {
    const P = proj(), run = newRun(P);
    R.recordWin(P, run, 1); R.recordWin(P, run, 2);
    eq(M.normalize(P).gender, 'f', 'the player starts as a girl in the shipped project');
    const boys = R.candidates(P, run).map(c => c.tr.name);
    ok(boys.indexOf('Leader Flint') >= 0, 'a boy is available');
    ok(boys.indexOf('Leader Fern') < 0, 'a girl is not');
    eq(R.talk(P, run, 1).ok, false, 'talking to a girl is refused');
    ok(R.talk(P, run, 4).ok, 'talking to a boy works');
    M.normalize(P).gender = 'm';
    const girls = R.candidates(P, run).map(c => c.tr.name);
    ok(girls.indexOf('Leader Fern') >= 0, 'as a boy, a girl is available');
    ok(girls.indexOf('Leader Flint') < 0, 'and a boy is not');
});

t('talk, gifts and battles fill the meter, which stops at the top', () => {
    const P = proj(), run = newRun(P), id = 4;
    R.recordWin(P, run, 1); R.recordWin(P, run, 2);
    run.money = 1000;
    const c = R.cfg(P);
    eq(R.meter(P, run, id), 0, 'starts empty');
    R.talk(P, run, id);
    eq(R.meter(P, run, id), c.talkGain, 'talk gain');
    R.gift(P, run, id);
    eq(R.meter(P, run, id), c.talkGain + c.giftGain, 'gift gain');
    eq(run.money, 1000 - c.giftCost, 'the gift cost gold');
    run.money = 0;
    const poor = R.gift(P, run, id);
    eq(poor.ok, false, 'no gift without gold');
    for (let i = 0; i < 30; i++) R.talk(P, run, id);
    eq(R.meter(P, run, id), c.max, 'clamped at the top');
    eq(R.add(P, run, id, 50).gained, 0, 'and does not overflow');
});

t('at the top of the meter you can ask, once', () => {
    const P = proj(), run = newRun(P), id = 8;
    R.recordWin(P, run, 1); R.recordWin(P, run, 2);
    eq(R.canAsk(P, run, id).ok, false, 'not at zero');
    for (let i = 0; i < 30; i++) R.talk(P, run, id);
    ok(R.canAsk(P, run, id).ok, 'full meter can ask');
    const asked = R.ask(P, run, id);
    ok(asked.ok, asked.reason);
    eq(asked.boyfriend, true, 'he is the boyfriend');
    eq(R.partnerId(run), id, 'the partner is remembered');
    eq(R.partner(P, run).name, 'Champion Lumen', 'and resolved');
    eq(R.ask(P, run, 4).ok, false, 'no second partner');
    eq(R.canAsk(P, run, 4).reason.indexOf('already with') >= 0, true, 'and says why');
});

t('a partner talks about their life and helps for the rest of the run', () => {
    const P = proj(), run = newRun(P), id = 4;
    R.recordWin(P, run, 1); R.recordWin(P, run, 2);
    for (let i = 0; i < 30; i++) R.talk(P, run, id);
    R.ask(P, run, id);
    ok(R.story(P, run).length > 20, 'a line about their life');
    ok(R.tip(P, run).length > 15, 'a tip');
    ok(R.cheer(P, run).length > 10, 'encouragement');
    ok(/Stone/i.test(R.tip(P, run)), 'the tip is about their own gym: ' + R.tip(P, run));
    const before = R.meter(P, run, id);
    R.add(P, run, id, R.cfg(P).battleGain, 'battle');
    ok(R.meter(P, run, id) >= before, 'a battle warms them further');
});

t('the bench run starts with a clean romance state', () => {
    const P = proj(), run = newRun(P);
    ok(run.love && typeof run.love === 'object', 'the run carries it');
    eq(run.love.partner, 0, 'nobody yet');
    eq(R.gyms(P, run), 0, 'no gyms');
    eq(R.meter(P, run, 4), 0, 'meters empty');
});

t('the studio edits all of it on screen', () => {
    const ed = txt('editor/editor_mon.js');
    ok(/Romance/.test(ed), 'a Romance tab');
    ok(/NRMonRomance\.talk/.test(ed) && /NRMonRomance\.gift/.test(ed) && /NRMonRomance\.ask/.test(ed), 'talk, gift and ask buttons');
    ok(/only the opposite gender/.test(ed), 'the gender rule');
    ok(/Player is a/.test(ed), 'the player gender control');
    ok(/recordWin/.test(ed), 'gym wins are recorded by the battle screen');
    ok(/NRMonRomance\.tip/.test(ed), 'the partner tip reaches the bench');
    ok(/nrmon_romance\.js/.test(txt('editor/build_editor.py')), 'the module ships in the studio');
    ok(fs.existsSync(path.join(__dirname, '..', 'kit/nrmon_romance.js')), 'the module exists');
});

console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
