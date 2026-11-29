// Celestial life-sim identity + cross-engine screen grade. node ds/tests/test_celestial.js
const A = require('../kit/nrarcade.js');
require('../kit/nralife_ui.js');
const An = require('../kit/nranim.js'), N = require('../kit/nrpresets.js');
let pass = 0, fail = 0; const out = [];
function t(name, fn) { try { fn(); pass++; out.push(['PASS', name]); } catch (e) { fail++; out.push(['FAIL', name + ': ' + e.message]); } }
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m ? m + ': ' : '') + 'expected ' + JSON.stringify(b) + ', got ' + JSON.stringify(a)); };
const ctx = { createImageData: (w, h) => ({ width: w, height: h, data: new Uint8ClampedArray(w * h * 4) }), putImageData() {}, fillRect() {}, fillText() {}, set font(v) {}, set textAlign(v) {}, set textBaseline(v) {}, set fillStyle(v) {} };
const LOOK = A.CELESTIAL.resolve({ celestial: { preset: 'choir' } });
const base = An.STYLES.austin;

t('the life sim ships four distinct celestial presets with their own palettes', () => {
    eq(A.CELESTIAL.presets.length, 4);
    eq(A.CELESTIAL.presets.map(p => p.id).join(','), 'choir,cuties,awe,dawn');
    for (const p of A.CELESTIAL.presets) {
        const l = A.CELESTIAL.resolve({ celestial: { preset: p.id } });
        eq(l.preset, p.id); ok(Array.isArray(l.wall) && l.wall.length === 3, p.id + ' wall');
        ok(p.id === 'choir' || l.wall.join() !== LOOK.wall.join() || l.accent2.join() !== LOOK.accent2.join(), p.id + ' has its own palette');
        ok(l.mix, p.id + ' mix');
    }
    eq(A.CELESTIAL.resolve({ celestial: { preset: 'nope' } }).preset, 'choir', 'unknown preset falls back');
});

t('the form mix moves from cute cherubs to many-eyed thrones', () => {
    const seen = {};
    for (const mix of ['mixed', 'alien', 'angel', 'awe']) {
        const look = Object.assign({}, LOOK, { mix }); seen[mix] = { cherub: 0, seraph: 0, watcher: 0, throne: 0 };
        for (let id = 1; id <= 60; id++) { const f = A.CELESTIAL.formOf({ id, stage: id % 17 === 0 ? 'child' : id % 19 === 0 ? 'elder' : 'adult' }, look); ok(seen[mix][f] != null, 'valid form ' + f); seen[mix][f]++; }
        eq(seen[mix].cherub > 0, true, mix + ' has cherubs');
    }
    ok(seen.alien.cherub > seen.angel.cherub, 'alien mix favours cherubs');
    ok(seen.awe.watcher > seen.alien.watcher, 'awe mix favours watchers');
    eq(A.CELESTIAL.formOf({ id: 2, stage: 'baby' }, LOOK), 'cherub', 'babies are cherubs');
    eq(A.CELESTIAL.formOf({ id: 2, stage: 'child' }, LOOK), 'cherub', 'children are cherubs');
});

t('the anatomy flags follow the form and stay inside the renderer limits', () => {
    const c = A.CELESTIAL.styleFor({ id: 1, stage: 'adult' }, Object.assign({}, LOOK, { mix: 'alien' }), base);
    eq(c.cosmicForm, 'cherub'); eq(c.alienEyes, 1); ok(c.antennae >= 1, 'antennae'); eq(c.wings, LOOK.wingsN, 'wings follow the control');
    const off = A.CELESTIAL.styleFor({ id: 1, stage: 'adult' }, Object.assign({}, LOOK, { mix: 'alien', eyes: 0, haloN: 0, wingsN: 0, antennae: 0 }), base);
    eq(off.halo, 0); eq(off.wings, 0); eq(off.antennae, 0); eq(off.manyEyes, 0);
    const t = A.CELESTIAL.styleFor({ id: 1, stage: 'elder' }, Object.assign({}, LOOK, { mix: 'awe', eyes: 10, haloN: 2, wingsN: 3 }), base);
    ok(t.manyEyes >= 7, 'elder many eyes: ' + t.manyEyes); eq(t.halo, 2); ok(t.wings >= 2 && t.wings <= 3, 'wing pairs');
    for (const f of ['cherub', 'seraph', 'watcher', 'throne']) ok(A.CELESTIAL.formName(f), 'name for ' + f);
});

t('every preset creates and draws a live household without throwing', () => {
    for (const p of A.CELESTIAL.presets) {
        const g = A.create('alife', { seed: 5, celestial: { preset: p.id } }, { seed: 5 });
        eq(g.look.preset, p.id);
        for (let i = 0; i < 20; i++) { g.step({}); g.draw(ctx); }
        ok(g.s.tick > 0, p.id + ' advanced');
        ok(g.formOf(g.s.chars[0]), p.id + ' resolves a form for the controlled member');
    }
});

t('the celestial settings are plain saved data and custom colours survive', () => {
    const cfg = { seed: 3, celestial: { preset: 'cuties', wall: [10, 20, 30], eyes: 7, stars: 0 } };
    const copy = JSON.parse(JSON.stringify(cfg)), l = A.CELESTIAL.resolve(copy);
    eq(l.preset, 'cuties'); eq(l.wall.join(','), '10,20,30'); eq(l.eyes, 7); eq(l.stars, 0);
});

t('every registered game has an art-direction signature, with a safe fallback for new engines', () => {
    for (const mode of Object.keys(A.MODES)) {
        const s = A.SIGNATURE[mode] || {};
        ok(!A.SIGNATURE[mode] || (s.tint && s.tint.length === 3), mode + ' tint');
        ok(!A.SIGNATURE[mode] || s.sat > 0, mode + ' saturation');
    }
    ok(Object.keys(A.SIGNATURE).length >= 30, 'signature coverage');
    eq(N.artLook({}).grade, 1, 'grade defaults to 1');
    const g = N.artLook({ presetStyle: { artLook: { grade: 0 } } }); eq(g.grade, 0, 'project can turn the grade off');
});

t('the post grade changes pixels, honours grade 0, and never touches a stub without image data', () => {
    const data = new Uint8ClampedArray(8 * 8 * 4); for (let i = 0; i < data.length; i += 4) { data[i] = 90; data[i + 1] = 120; data[i + 2] = 160; data[i + 3] = 255; }
    const before = data.slice(), c = { canvas: { width: 8, height: 8 }, getImageData: () => ({ width: 8, height: 8, data }), putImageData() {} };
    eq(A.post(c, { artLook: { grade: 1 } }, 'shmup'), true, 'grade applied');
    let changed = 0; for (let i = 0; i < data.length; i++) if (data[i] !== before[i]) changed++;
    ok(changed > 0, 'pixels changed');
    const keep = data.slice(); eq(A.post(c, { artLook: { grade: 0 } }, 'shmup'), false, 'grade 0 is a no-op');
    eq(data.join(), keep.join(), 'grade 0 leaves the frame alone');
    eq(A.post({}, {}, 'shmup'), false, 'stub context is safe');
});

out.forEach(r => console.log(r[0] + ' ' + r[1]));
console.log(`celestial tests ${pass} pass ${fail} fail`);
process.exitCode = fail ? 1 : 0;
