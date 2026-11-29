/* Story + viewability regression checks. node ds/tests/test_story_view.js */
const A = require('../kit/nrarcade.js');
require('../kit/nr3d_sandbox.js');
const SB = require('../kit/nr3d_sandbox.js'), Sh = require('../kit/nrshell.js'), Caps = require('../kit/nrcaps.js');
let pass = 0, fail = 0;
const t = (name, fn) => { try { fn(); pass++; } catch (e) { fail++; console.log('FAIL', name + ': ' + e.message); } };
const ok = (v, msg) => { if (!v) throw new Error(msg || 'not true'); };
const eq = (a, b, msg) => { if (a !== b) throw new Error((msg ? msg + ': ' : '') + 'expected ' + JSON.stringify(b) + ', got ' + JSON.stringify(a)); };
const stub = () => {
    const c = { createImageData: (w, h) => ({ width: w, height: h, data: new Uint8ClampedArray(w * h * 4) }),
        putImageData: img => { c.img = img; }, fillRect() {}, fillText() {}, beginPath() {}, arc() {}, fill() {},
        save() {}, restore() {}, translate() {}, scale() {}, drawImage() {}, strokeRect() {}, clearRect() {} };
    return c;
};
const orange = img => { let n = 0; const d = img.data; for (let i = 0; i < d.length; i += 4) if (d[i] > 160 && d[i + 1] > 38 && d[i + 1] < 195 && d[i + 2] < 110) n++; return n; };

t('the default 3D world shows its lava pit, not ground over it', () => {
    const c = stub(), g = A.create('sandbox3d', {}, { seed: 1 });
    g.s.cam.x = 20; g.s.cam.y = 4; g.s.cam.z = -2; g.s.cam.yaw = Math.PI; g.s.cam.yawView = Math.PI; g.s.cam.pitch = 0;
    g.s.p.x = 20; g.s.p.z = -2; g.s.p.y = 0; g.draw(c);
    ok(SB.PIT.x1 > SB.PIT.x0 && SB.PIT.z1 > SB.PIT.z0, 'pit bounds');
    ok(orange(c.img) > 1200, 'lava pixels ' + orange(c.img));
});

t('a custom 3D hazard is compiled and visible', () => {
    const lv = { objs: [{ t: 'hazard', kind: 'lava', x: 0, z: 0, w: 20, d: 20 }], spawn: { x: 0, z: -14 } };
    const w = SB.fromLevel(lv, {});
    eq(w.hazards.length, 1); eq(w.hazards[0].kind, 'lava'); eq(w.hazards[0].w, 20);
    const c = stub(), g = A.create('sandbox3d', { level3d: lv }, { seed: 1 });
    g.s.cam.x = 0; g.s.cam.y = 4; g.s.cam.z = -18; g.s.cam.yaw = 0; g.s.cam.yawView = 0; g.s.cam.pitch = -.2;
    g.s.p.x = 0; g.s.p.z = -14; g.s.p.y = 0; g.draw(c);
    ok(orange(c.img) > 1200, 'custom hazard pixels ' + orange(c.img));
});

t('every story preset is original and complete', () => {
    const ids = Sh.presets().map(x => x.id), intros = new Set();
    ok(ids.length >= 18, 'presets ' + ids.length);
    for (const id of ids) {
        const d = Sh.defaults('Ashfall', null, id, {});
        ok(d.intro.includes('Ashfall'), id + ' intro names the game');
        ok(d.goal.length > 30 && d.ending.length > 30, id + ' goal/ending');
        ok(/Thanks for playing/i.test(d.ending), id + ' ending closes');
        ok(!/\{title\}/.test(d.intro + d.goal + d.ending), id + ' placeholder');
        intros.add(d.intro);
    }
    eq(intros.size, ids.length, 'presets are distinct');
});

t('every arcade mode resolves to an engine-shaped story', () => {
    for (const mode of Object.keys(A.MODES)) {
        const id = Sh.storyFor({ arcade: { mode } }).id;
        ok(id !== 'default', mode + ' has its own story');
    }
});

t('applying a preset rewrites shell scenes and leaves authored scenes alone', () => {
    const P = { meta: { title: 'Ashfall' }, story: { intro: 'old', goal: 'old goal', ending: 'old end' },
        cutscenes: [{ when: 'intro', shell: true, text: 'old' }, { when: 'intro', text: 'Mine' }], menu: { about: 'old' },
        timeline: [{ type: 'cutscene', text: 'old', lines: [{ text: 'old' }] }] };
    const r = Sh.applyStory(P, 'sandbox3d');
    ok(r.ok && r.key === 'sandbox3d', 'applied');
    ok(P.story.intro.includes('stars'), 'story intro');
    eq(P.cutscenes[0].text, P.story.intro); eq(P.cutscenes[1].text, 'Mine');
    eq(P.menu.about, P.story.goal); eq(P.timeline[0].text, P.story.intro); eq(P.timeline[0].lines[0].text, P.story.intro);
});

t('story is a capability lever and syncs to the shell', () => {
    const P = { meta: { title: 'T' }, story: { intro: 'a', goal: 'b', ending: 'c' }, cutscenes: [{ when: 'intro', shell: true, text: 'a' }] };
    ok(Caps.list(P).some(k => k.key === 'story.intro'), 'intro lever');
    ok(Caps.set(P, 'story.intro', 'new opening').ok, 'set intro');
    eq(P.story.intro, 'new opening'); eq(P.cutscenes[0].text, 'new opening');
});

console.log('story + viewability', pass, 'pass', fail, 'fail');
process.exit(fail ? 1 : 0);
