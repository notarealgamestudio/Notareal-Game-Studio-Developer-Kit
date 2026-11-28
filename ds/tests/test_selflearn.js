// Self-learning mode tests (offline). node ds/tests/test_selflearn.js
const fs = require('fs'), os = require('os'), path = require('path');
const SL = require('../kit/nrselflearn.js'), Tools = require('../kit/nrtools.js');
let pass = 0, fail = 0; const out = [], tests = [];
function t(name, fn) { tests.push([name, fn]); }
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m ? m + ': ' : '') + 'expected ' + JSON.stringify(b) + ', got ' + JSON.stringify(a)); };
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'nrlearn-'));
const roms = path.join(tmp, 'roms'); fs.mkdirSync(roms, { recursive: true });
const store = path.join(tmp, 'store');
const repo = path.join(__dirname, '..', '..');
const N64 = path.join(repo, 'ds/engine/w3soft/nr_w3soft_n64.z64'), SNES = path.join(repo, 'snes/side2d/nr_side2d.sfc');
fs.copyFileSync(N64, path.join(roms, 'world.z64'));
fs.copyFileSync(SNES, path.join(roms, 'side2d.sfc'));
fs.writeFileSync(path.join(roms, 'notes.bin'), Buffer.from('this is not a rom '.repeat(200)));

const fresh = (o = {}) => SL.open(Object.assign({ dir: store }, o));

t('open() creates a store and survives a missing file', () => {
    const s = fresh();
    ok(fs.existsSync(store), 'store dir');
    eq(s.store.facts.length, 0); eq(s.mode, 'offline'); eq(s.status, 'idle');
});
t('scanning a ROM turns measurements into sourced facts', () => {
    const s = fresh(), r = SL.scan(s, path.join(roms, 'world.z64'));
    ok(r.ok, r.reason || 'scan failed');
    ok(r.facts >= 4, 'facts ' + r.facts);
    const facts = SL.facts(s), texts = facts.map(f => f.fact).join(' | ');
    ok(/Nintendo 64/.test(texts), 'platform fact: ' + texts.slice(0, 120));
    ok(/MB/.test(texts), 'budget fact');
    facts.forEach(f => { ok(f.source.startsWith('rom:world.z64'), 'source ' + f.source); ok(f.confidence > 0.5, 'confidence'); });
    eq(SL.status(s).scans, 1);
});
t('scanning the same file twice stores nothing new', () => {
    const s = fresh(), before = s.store.facts.length;
    const r = SL.scan(s, path.join(roms, 'world.z64'));
    ok(r.ok && r.cached, 'cached');
    eq(s.store.facts.length, before); eq(s.store.scans.length, 1);
});
t('facts survive closing and reopening the store', () => {
    const s = fresh(), n = s.store.facts.length;
    ok(n > 0, 'facts on disk');
    eq(fresh().store.facts.length, n);
});
t('a file that is not a ROM is recorded as skipped, not retried forever', () => {
    const s = fresh(), r = SL.scan(s, path.join(roms, 'notes.bin'));
    ok(!r.ok && /Not a ROM/.test(r.reason), r.reason);
    ok(!SL.pending(s, [roms]).some(p => /notes\.bin$/.test(p)), 'still pending');
});
t('offline mode never calls a research function', async () => {
    const s = SL.open({ dir: path.join(tmp, 'offline'), mode: 'offline' });
    let called = 0; const research = () => { called++; return { answer: 'should not be used' }; };
    await SL.run(s, { roms: [roms], mode: 'offline', research, maxSteps: 8, stopWhenIdle: true });
    eq(called, 0); eq(s.mode, 'offline');
    ok(s.store.facts.length > 0, 'scanned while offline');
});
t('online mode asks the injected endpoint and stores the answer with its source', async () => {
    const s = SL.open({ dir: path.join(tmp, 'online'), mode: 'online' });
    let asked = []; const research = q => { asked.push(q); return { answer: 'Measured answer for: ' + q.slice(0, 30), source: 'unit-test' }; };
    const r = await SL.run(s, { roms: [roms], mode: 'online', research, maxSteps: 6, stopWhenIdle: true });
    ok(asked.length >= 1, 'research called');
    const f = s.store.facts.find(x => /^research:unit-test/.test(x.source));
    ok(f, 'research fact stored: ' + s.store.facts.map(x => x.source).join(','));
    ok(r.facts > 0);
});
t('online mode without an endpoint says so instead of pretending', async () => {
    const s = SL.open({ dir: path.join(tmp, 'nohook'), mode: 'online' });
    const r = await SL.step(s, { roms: [] });
    eq(r.did, 'idle');
    ok(/no research endpoint/.test(r.reason), r.reason);
});
t('a stop file stops the loop before it starts', async () => {
    const s = SL.open({ dir: path.join(tmp, 'stopfile') });
    const stop = SL.stopFileFor(s); SL.requestStopFile(stop);
    const r = await SL.run(s, { roms: [roms], stopFile: stop, maxSteps: 5 });
    eq(r.steps, 0); eq(r.status, 'stopped');
    SL.clearStopFile(stop);
});
t('the loop keeps going until it is told to stop', async () => {
    const s = SL.open({ dir: path.join(tmp, 'until-stop') });
    const r = await SL.run(s, { roms: [roms], mode: 'offline', stopFile: path.join(tmp, 'never'), maxSteps: 0, maxMs: 0,
        onStep: (x, sess) => { if (sess.steps >= 2) SL.requestStop(sess); } });
    eq(r.status, 'stopped');
    ok(r.steps >= 2, 'steps ' + r.steps);
    ok(r.session && r.session.mode === 'offline', 'session recorded');
});
t('the store is one JSON file with no ROM bytes', () => {
    const s = fresh(), raw = fs.readFileSync(s.file, 'utf8');
    ok(raw.length > 100 && JSON.parse(raw).version === 1, 'json');
    ok(!/this is not a rom/.test(raw), 'no scanned file text');
    s.store.scans.forEach(x => ok(x.size > 0, 'scan meta'));
});
t('learned facts are fed into the AI prompt', () => {
    process.env.NRSTUDIO_STORE = store;
    const prompt = Tools.retrieve({ P: () => null, refs: () => ({}), codedb: () => [], catalog: () => [] }, 'nintendo 64 budget');
    ok(/Learned from ROMs on this computer/.test(prompt), 'prompt: ' + prompt.slice(0, 200));
    ok(/Nintendo 64/.test(prompt), 'platform fact in prompt');
    delete process.env.NRSTUDIO_STORE;
});
t('the AI tools reach the learner and the emulator matrix', () => {
    const c = { P: () => null, hooks: { markDirty: () => {} } };
    const ls = Tools.run('learn_status', { store }, c); ok(ls.ok && /facts/.test(ls.msg), ls.msg);
    const sc = Tools.run('learn_scan', { rom: path.join(roms, 'side2d.sfc'), store }, c); ok(sc.ok, sc.msg);
    const em = Tools.run('emulator_matrix', {}, c); ok(em.ok && em.data.length >= 9, em.msg);
    const bad = Tools.run('emulator_play', { id: 'snes9x', rom: '/x.sfc' }, c);
    ok(!bad.ok && /Install/.test(bad.msg), bad.msg);
});

(async () => {
    for (const [name, fn] of tests) { try { await fn(); pass++; out.push(['PASS', name]); } catch (e) { fail++; out.push(['FAIL', name + ': ' + e.message]); } }
    for (const r of out) console.log(r[0] + ' ' + r[1]);
    console.log(`self-learning tests ${pass} pass ${fail} fail`);
    process.exitCode = fail ? 1 : 0;
})();
