// Unit tests for the shared ROM build/export layer. node tests/test_build.js
const fs = require('fs'), path = require('path');
const B = require('../kit/nrbuild.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };

const base = () => JSON.parse(fs.readFileSync(path.join(__dirname, '../examples/lakewood_run.json'), 'utf8'));

t('every engine kit has a build target and an output extension', () => {
    const kits = B.kits();
    ok(kits.length >= 20, 'kits ' + kits.length);
    ok(kits.every(k => k.id && k.name && k.console && k.ext), 'complete kit rows');
    ok(kits.some(k => k.id === 'ds_side2d') && kits.some(k => k.id === 'psx_wrestling64'), 'DS platformer and PSX wrestling');
    eq(B.romId('mini_gbc'), 'mini_gb');
});

t('a platformer defaults to the DS build plus the PC page', () => {
    const P = base(), b = B.normalize(P);
    ok(Array.isArray(b.presets) && b.presets.length >= 2, 'presets');
    eq(b.presets[0].engine, 'ds_side2d');
    ok(b.presets.some(p => p.console === 'pc'), 'PC preset');
    eq(B.recommended(P), 'ds_side2d');
    ok(B.compatibility(P, B.kit('snes_side2d')).ok, 'SNES port of the same game is allowed');
    ok(!B.compatibility(P, B.kit('ds_sigil')).ok, 'a music engine does not fit a platformer');
});

t('a wrestling starter has a roster and can build for all three match cores', () => {
    const K = require('../kit/nrenginekit.js');
    const P = K.start('ds_wrestling', { title: 'Ring Test' });
    ok((P.cast || []).length >= 2, 'starter cast has an opponent');
    const p = B.normalize(P).presets[0];
    ok(B.validate(P, p, {}).ok, 'preflight accepts the starter');
    ok(B.compatibility(P, B.kit('n64_wrestling64')).ok, 'N64 match core');
    ok(B.compatibility(P, B.kit('psx_wrestling64')).ok, 'PlayStation match core');
});

t('release and test output names are different and safe', () => {
    const P = base(); P.meta.title = 'Moon Base: Act 1!';
    const p = B.normalize(P).presets[0];
    eq(B.output(P, p), 'moon_base_act_1.nds');
    p.mode = 'test';
    eq(B.output(P, p), 'moon_base_act_1_test.nds');
    p.output = 'my game.nds';
    eq(B.output(P, p), 'my game.nds');
    p.output = '';
    p.title = 'Own Title';
    eq(B.output(P, p), 'own_title_test.nds');
});

t('the music maker is recognised by its data, not only its genre string', () => {
    const P = base(); P.sigil = { name: 'song' }; P.genre = 'platformer_3d';
    eq(B.recommended(P), 'ds_sigil');
    eq(B.pcExtension(P), 'wav');
    ok(B.normalize(P).presets.some(p => p.engine === 'ds_sigil'), 'sigil preset');
});

t('a game type with no PC package does not get a broken PC preset', () => {
    const P = base(); P.fight = { fighters: [] }; P.levels = []; delete P.world; delete P.arcade;
    P.genre = 'fighting';
    eq(B.recommended(P), 'ds_fight');
    eq(B.normalize(P).presets.filter(p => p.console === 'pc').length, 0);
    ok(!B.compatibility(P, B.kit('pc')).ok, 'PC is not offered');
});

t('preflight reports missing engines, bad templates and empty titles', () => {
    const P = base(), p = B.normalize(P).presets[0], env = { hasEngine: id => ['ds_side2d', 'ds_sigil'].includes(id) };
    const good = B.validate(P, p, env);
    ok(good.ok, good.errors.join('; '));
    ok(good.checks.some(c => c.id === 'carried' && c.status === 'pass'), 'engine check');
    const bad = B.validate(P, Object.assign({}, p, { engine: 'ds_sigil' }), env);
    ok(!bad.ok && bad.checks.some(c => c.id === 'compatible' && c.status === 'fail'), bad.errors.join('; '));
    P.meta.title = '';
    const blank = B.validate(P, p, env);
    ok(!blank.ok && blank.errors.some(x => /title/i.test(x)), 'blank title');
    const missing = B.validate(P, p, { hasEngine: () => false });
    ok(!missing.ok && missing.errors.some(x => /not in this copy/.test(x)), 'missing engine');
});

t('apply sets the target console and every title the packers read', () => {
    const P = base(); P.arcade = { mode: 'shmup', cfg: {} }; P.meta.title = 'Old';
    const p = B.preset(P, 'ds_arcade', { title: 'New Name', mode: 'release' });
    B.apply(P, p);
    eq(P.console, 'ds');
    eq(P.meta.title, 'New Name');
    eq(P.arcade.cfg.title, 'New Name');
});

t('the build log is kept in the project and capped', () => {
    const P = base(); B.normalize(P);
    for (let i = 0; i < 80; i++) B.log(P, { presetId: 'p', name: 'build ' + i, status: 'ok' });
    eq(P.build.log.length, 60);
    ok(B.latest(P).name === 'build 79', 'latest');
    B.clearLog(P); eq(P.build.log.length, 0);
});

t('the editor wires the build tab, top bar and every engine row', () => {
    const src = p => fs.readFileSync(path.join(__dirname, '..', 'editor', p), 'utf8');
    const ed = src('editor.js'), page = src('editor.html'), eng = src('editor_engines.js'), build = src('editor_build.js'), bundle = src('build_editor.py');
    ok(/id="build"/.test(page) && /data-tab="build"/.test(page), 'top bar and tab');
    ok(/build: buildPanel/.test(ed), 'tab route');
    ok(/buildWithEngine\(e\.id\)/.test(eng), 'engine row build button');
    ok(/runPresetBuild/.test(build) && /preflight/i.test(build) && /Build log/.test(build), 'build runner and UI');
    ok(/nrbuild\.js/.test(bundle) && /editor_build\.js/.test(bundle), 'bundle list');
});

console.log('\\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
