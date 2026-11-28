// Artificial Life engine tests (offline). node ds/tests/test_alife.js
const AL = require('../kit/nralife.js');
let pass = 0, fail = 0; const out = [];
function t(name, fn) { try { fn(); pass++; out.push(['PASS', name]); } catch (e) { fail++; out.push(['FAIL', name + ': ' + e.message]); } }
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m ? m + ': ' : '') + 'expected ' + JSON.stringify(b) + ', got ' + JSON.stringify(a)); };
const between = (v, a, b, m) => ok(v >= a && v <= b, (m || 'value') + ' ' + v + ' not in ' + a + '..' + b);
const G0 = seed => AL.create({ seed }, seed);

t('starts a household with needs, personalities, jobs and a furnished home', () => {
    const G = G0(5), s = G.s;
    eq(s.chars.length, 4); eq(s.day, 1); eq(s.hour, 8); eq(s.status, 'play');
    for (const c of s.chars) { for (const n of AL.NEEDS) between(c.needs[n], 0, 100, n); eq(Object.keys(c.personality).length, 6); between(c.ageDays, 0, 200); }
    eq(s.objects.length, AL.HOUSE.objects.length);
    eq(s.chars[0].job.id, 'medicine'); eq(s.chars[1].job.id, 'culinary');
    ok(s.funds > 0, 'household funds');
});

t('same seed is deterministic across every subsystem', () => {
    const a = G0(41), b = G0(41);
    AL.step(a, 400); AL.step(b, 400);
    eq(AL.save(a), AL.save(b), 'identical after 400 minutes');
    const c = G0(42); AL.step(c, 400);
    ok(AL.save(a) !== AL.save(c), 'different seed diverges');
});

t('needs decay at the documented rates and actions restore the right need', () => {
    const G = G0(8), c = G.s.chars[0];
    const h0 = c.needs.hunger; AL.step(G, 5);
    ok(c.needs.hunger < h0, 'hunger decays');
    between(h0 - c.needs.hunger, .2, 1, 'five-minute hunger decay');
    const before = c.needs.hunger;
    const r = G.api.order(c.id, 'eat');
    ok(r.ok, r.msg);
    AL.step(G, 26);
    ok(c.needs.hunger > before + 25, 'meal restores hunger: ' + before + ' -> ' + c.needs.hunger);
    eq(c.act, null);
});

t('the planner reserves objects so two people cannot use the fridge at once', () => {
    const G = G0(9), a = G.s.chars[0], b = G.s.chars[1];
    const r1 = G.api.order(a.id, 'eat'); ok(r1.ok, r1.msg);
    const r2 = G.api.order(b.id, 'eat'); ok(!r2.ok, 'second eater must be refused');
    const fridge = G.s.objects.find(o => o.kind === 'fridge'); eq(fridge.by, a.id);
    AL.step(G, 26);
    eq(fridge.by, null, 'reservation released after the meal');
    G.api.cancel(b.id); G.api.cancel(a.id);
    const r3 = G.api.order(b.id, 'eat'); ok(r3.ok, 'fridge free again: ' + r3.msg);
});

t('autonomous members plan, execute and record routine memories', () => {
    const G = G0(12);
    AL.step(G, 240);
    const acted = G.s.chars.filter(c => c.plan === 'EXECUTING' || c.plan === 'RESERVED' || c.plan === 'COMPLETE');
    ok(acted.length > 0, 'someone picked an action');
    ok(G.s.memories.some(m => m.kind === 'routine' || m.kind === 'work'), 'routine memory recorded');
    for (const c of G.s.chars) ok(['IDLE', 'PLANNING', 'RESERVED', 'EXECUTING', 'COMPLETE'].includes(c.plan), 'valid planner state ' + c.plan);
});

t('social actions move friendship and romance separately', () => {
    const G = G0(14), a = G.s.chars[0], b = G.s.chars[1], c = G.s.chars[2];
    G.api.cancel(a.id); G.api.cancel(b.id); G.api.cancel(c.id);
    const r = G.api.social(a.id, b.id, 'chat'); ok(r.ok, r.msg);
    const rel = AL.getRel(G.s, a.id, b.id);
    ok(rel.friendship > 62, 'friendship rose');
    const before = rel.romance;
    const f = G.api.social(a.id, b.id, 'flirt'); ok(f.ok, f.msg);
    ok(rel.romance > before, 'romance rose on flirt');
    const t0 = rel.friendship;
    const bad = G.api.social(a.id, b.id, 'argue'); ok(bad.ok, bad.msg);
    ok(rel.friendship < t0, 'argument lowered friendship');
    const k = G.api.social(a.id, c.id, 'kiss'); ok(!k.ok, 'kiss needs romance');
    ok(AL.relationshipLabel(rel).length > 0, 'relationship label');
});

t('switching members does not reset the other member activity', () => {
    const G = G0(16), a = G.s.chars[0], b = G.s.chars[1];
    const r = G.api.order(a.id, 'eat'); ok(r.ok, r.msg);
    AL.step(G, 3); const at = a.act.t;
    ok(G.api.switchTo(b.id).ok, 'switched');
    eq(G.s.controlled, b.id);
    AL.step(G, 10);
    ok(a.act && a.act.t > at, 'first member kept eating');
    eq(a.needs.hunger >= 0, true);
});

t('save and load round-trip every field, and corruption is refused', () => {
    const G = G0(21); AL.step(G, 700);
    const save = AL.save(G), H = AL.load(save);
    eq(AL.save(H), save, 're-saved state is identical');
    eq(JSON.stringify(H.s), JSON.stringify(G.s));
    const d = JSON.parse(save); d.s.chars[0].needs.hunger += 30;
    let threw = false; try { AL.load(JSON.stringify(d)); } catch (e) { threw = /corrupt/i.test(e.message); }
    ok(threw, 'checksum mismatch rejected');
    let bad = false; try { AL.load('{"magic":"NOPE"}'); } catch (e) { bad = true; } ok(bad, 'foreign file rejected');
});

t('save survives two load cycles with relationship and family data intact', () => {
    const G = G0(23); AL.step(G, 300);
    const relBefore = JSON.stringify(G.s.rel), treeBefore = JSON.stringify(G.s.tree);
    const H = AL.load(AL.save(AL.load(AL.save(G))));
    eq(JSON.stringify(H.s.rel), relBefore); eq(JSON.stringify(H.s.tree), treeBefore);
});

t('pregnancy produces a unique child with valid parents and inherited traits', () => {
    const G = G0(31), a = G.s.chars[0], b = G.s.chars[1];
    AL.getRel(G.s, a.id, b.id).romance = 70;
    const r = G.api.tryForBaby(a.id, b.id); ok(r.ok, r.msg);
    ok(a.pregnant, 'pregnancy set');
    for (let d = 0; d < 3; d++) AL.step(G, 1440);
    const baby = G.s.chars.find(c => c.parentA === a.id && c.parentB === b.id);
    ok(baby, 'baby born'); eq(baby.stage, 'baby');
    ok(!G.s.chars.some(c => c !== baby && c.id === baby.id), 'unique id');
    ok(baby.id > 4, 'new id allocated');
    for (const t of AL.PERSONALITY) between(baby.personality[t], 0, 10, 'inherited ' + t);
    eq(G.s.tree[baby.id].parentA, a.id); eq(G.s.tree[baby.id].parentB, b.id);
    ok(G.s.tree[a.id].children.includes(baby.id), 'family tree child link');
    const H = AL.load(AL.save(G)); ok(H.s.chars.some(c => c.id === baby.id), 'baby survives save');
});

t('life stages advance at the designed ages', () => {
    eq(AL.stageOf(0), 'baby'); eq(AL.stageOf(6), 'child'); eq(AL.stageOf(36), 'teen'); eq(AL.stageOf(72), 'adult'); eq(AL.stageOf(168), 'elder');
    const G = G0(33), c = G.s.chars[3]; c.ageDays = 35; G.api.ageUp(c.id); eq(c.stage, 'teen');
});

t('a career shift pays the household and raises performance', () => {
    const G = G0(35), a = G.s.chars[0];
    G.api.cancel(a.id); G.s.hour = 9; G.s.min = 0; G.s.day = 1;
    eq(AL.onShift(G.s, 'medicine'), true, 'Monday 9 AM is a medicine shift');
    const f0 = G.s.funds, p0 = a.job.perf;
    const r = G.api.order(a.id, 'work'); ok(r.ok, r.msg);
    AL.step(G, 241);
    ok(G.s.funds > f0, 'pay added: ' + f0 + ' -> ' + G.s.funds);
    ok(a.job.perf > p0, 'performance rose');
});

t('ALCF console block packs and unpacks the household', () => {
    const G = G0(37); AL.step(G, 60);
    const b = AL.pack(G);
    eq(String.fromCharCode(b[0], b[1], b[2], b[3]), 'ALCF');
    eq(b.length, 16 + G.s.chars.length * 36 + G.s.objects.length * 7 + Object.keys(G.s.rel).length * 4);
    const u = AL.unpack(b);
    eq(u.chars.length, G.s.chars.length); eq(u.objects.length, G.s.objects.length);
    eq(u.chars[0].needs.hunger, Math.round(G.s.chars[0].needs.hunger));
    eq(u.chars[0].stage, G.s.chars[0].stage);
    ok(u.rel[AL.relKey(1, 2)].friendship > 0, 'relationships packed');
    let bad = false; try { AL.unpack(new Uint8Array([1, 2, 3])); } catch (e) { bad = true; } ok(bad, 'bad magic refused');
});

t('platform status does not claim console ROMs that do not exist', () => {
    eq(AL.PLATFORMS.pc, 'playable'); eq(AL.PLATFORMS.xbox, 'playable');
    eq(AL.PLATFORMS.ds, 'not-built'); eq(AL.PLATFORMS.n64, 'not-built'); eq(AL.PLATFORMS.psx, 'not-built');
});

t('the PC / Xbox build is registered and renders headlessly', () => {
    const A = require('../kit/nrarcade.js'); require('../kit/nralife_ui.js');
    ok(A.DEFAULTS.alife && A.MODES.alife, 'mode registered');
    ok(A.MODES.alife.genres.includes('life_sim'), 'life_sim genre advertised');
    const ctx = { createImageData: (w, h) => ({ width: w, height: h, data: new Uint8ClampedArray(w * h * 4) }), putImageData() {}, fillRect() {}, fillText() {}, set font(v) {}, set textAlign(v) {}, set textBaseline(v) {}, set fillStyle(v) {} };
    const g = A.create('alife', { seed: 3 }, { seed: 3 });
    for (let i = 0; i < 90; i++) { g.step({}); g.draw(ctx); }
    ok(g.s.tick > 0, 'game advanced');
    ok(g.G && g.G.s === g.s, 'simulation exposed for tests');
});

t('the PC export bundles the engine (single-file HTML)', () => {
    const PC = require('../kit/nrpc.js');
    const src = PC.sources();
    ok(src.nrarcade.includes('Artificial Life') || src.nrarcade.includes('nralife'), 'engine source bundled');
    const html = PC.arcadeHTML({ meta: { title: 'Life Test' }, arcade: { mode: 'alife', cfg: { title: 'Life Test' } } }, { sources: src });
    ok(html.includes('Artificial Life') || html.includes('nralife') || html.includes('alife'), 'page names the mode');
});

out.forEach(r => console.log(r[0] + ' ' + r[1]));
console.log(`artificial life tests ${pass} pass ${fail} fail`);
process.exitCode = fail ? 1 : 0;
