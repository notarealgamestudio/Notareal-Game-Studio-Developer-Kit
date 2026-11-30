// Emulator matrix tests (offline). node ds/tests/test_emu_matrix.js
const fs = require('fs'), os = require('os'), path = require('path');
const E = require('../kit/nremu.js'), Fit = require('../kit/nrfit.js');
let pass = 0, fail = 0; const out = [];
function t(name, fn) { try { fn(); pass++; out.push(['PASS', name]); } catch (e) { fail++; out.push(['FAIL', name + ': ' + e.message]); } }
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m ? m + ': ' : '') + 'expected ' + JSON.stringify(b) + ', got ' + JSON.stringify(a)); };
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'nremu-'));
const fake = path.join(tmp, 'snes9x');
fs.writeFileSync(fake, '#!/bin/sh\nprintf "%s\\n" "$@" > "' + path.join(tmp, 'args.txt') + '"\nexit 0\n'); fs.chmodSync(fake, 0o755);
const argsOf = () => fs.readFileSync(path.join(tmp, 'args.txt'), 'utf8').trim().split('\n');

t('every exported console has at least one adapter', () => {
    const consoles = Object.keys(Fit.CONSOLES), matrix = E.matrix().map(x => x.platform), alias = { ds: 'nds' };
    consoles.forEach(c => ok(matrix.includes(alias[c] || c), 'no adapter for ' + c));
    ok(matrix.length >= consoles.length, 'matrix ' + matrix.join(','));
});
t('adapter ids are unique and platforms are real', () => {
    const all = E.adapters(), ids = all.map(a => a.id);
    eq(new Set(ids).size, ids.length, 'unique ids');
    all.forEach(a => { ok(a.name && a.platforms.length, a.id + ' shape'); a.platforms.forEach(p => ok(E.PLATFORMS.includes(p), a.id + ' platform ' + p)); });
});
t('every console has a harness, and it claims scripted tests and screenshots', () => {
    const harness = E.adapters().filter(a => a.batch);
    ['nds', 'snes', 'gba', 'gb', 'gbc', 'nes', 'n64', 'psx'].forEach(p => ok(harness.some(a => a.platforms.includes(p)), 'no harness for ' + p));
    harness.forEach(a => ok(a.capabilities.runTest && a.capabilities.screenshot && a.capabilities.input, a.id + ' underclaims'));
    /* launch-only adapters must not claim any of it */
    E.adapters().filter(a => !a.batch).forEach(a => ok(!a.capabilities.runTest && !a.capabilities.screenshot && !a.capabilities.input, a.id + ' overclaims'));
});
t('a missing emulator says so and gives install steps', () => {
    const p = E.probe('snes9x', { bin: '/definitely/not/here' });
    ok(!p.available && /not installed/.test(p.why), p.why);
    ok(p.steps && p.steps.length && /install/i.test(p.steps[0]), 'steps');
    ok(E.install('snes9x').length > 0, 'install()');
});
t('retroarch without a core is not reported ready', () => {
    const p = E.probe('retroarch', { bin: fake, platform: 'snes' });
    ok(!p.available && /core/.test(p.why), p.why);
    const q = E.probe('retroarch', { bin: fake, platform: 'snes', core: '/cores/snes9x_libretro.so' });
    ok(q.available && q.core === '/cores/snes9x_libretro.so', 'core accepted');
});
t('play launches the emulator with the ROM', () => {
    const r = E.play('snes9x', '/games/test.sfc', { bin: fake, wait: true });
    ok(r.ok, r.msg + ' ' + (r.log || ''));
    const a = argsOf();
    eq(a[a.length - 1], '/games/test.sfc');
    ok(/snes9x/.test(r.cmd), r.cmd);
});
t('play refuses without a binary or a ROM', () => {
    ok(!E.play('snes9x', '/games/test.sfc', { bin: '/nope' }).ok, 'missing binary');
    ok(!E.play('snes9x', '').ok, 'missing rom');
    ok(!E.play('no-such-adapter', '/x', {}).ok, 'unknown adapter');
    ok(/runTest/.test(E.play('desmume', '/x.nds', {}).msg), 'DS harness has no CLI launch');
});
t('open() exposes launch-only for command adapters', () => {
    const emu = E.open('snes9x', { bin: fake });
    ok(emu.launch('/games/test.sfc').ok, 'launch');
    ok(!emu.runTest().ok && /cannot run a scripted test/.test(emu.runTest().msg), 'runTest refused');
    ok(!emu.saveState().ok, 'saveState refused');
});
t('the matrix reports what is ready, honestly', () => {
    const m = E.matrix({ binFor: id => id === 'snes9x' ? fake : null });
    const snes = m.find(x => x.platform === 'snes');
    ok(snes.ready.includes('snes9x'), 'fake snes9x ready: ' + snes.ready);
    /* a launch-only player that is not installed is not ready; a provisioned harness is (that is what it is for) */
    const psx = m.find(x => x.platform === 'psx'), psxCli = psx.adapters.filter(a => !a.batch).map(a => a.id);
    ok(!psx.ready.some(id => psxCli.includes(id)), 'psx launch-only should not be ready here: ' + psx.ready);
});
t('the PC target is labelled as not emulation', () => {
    const pc = E.adapters().find(a => a.id === 'browser');
    ok(pc && /not emulation/i.test(pc.note), 'browser note');
});

out.forEach(r => console.log(r[0] + ' ' + r[1]));
console.log(`emulator matrix tests ${pass} pass ${fail} fail`);
process.exitCode = fail ? 1 : 0;
