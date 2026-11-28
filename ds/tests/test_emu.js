/* Emulator adapter (nremu.js): capability honesty, unsupported operations, and the batch run path with a scripted spawn. */
const fs = require('fs'), os = require('os'), path = require('path');
const E = require('../kit/nremu.js');
let ok = 0, bad = 0; const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'nremu-'));

/* capability reporting */
const list = E.adapters({ desmume: false });
t('adapters are listed', list.length >= 1 && list.every(a => a.id && a.capabilities));
t('an unavailable adapter says why', list[0].available === false && /not installed|unavailable|injected/.test(list[0].why));
t('DeSmuME honestly denies save states, pause and reset', list[0].capabilities.saveState === false && list[0].capabilities.pause === false && list[0].capabilities.reset === false);
t('it does claim input, screenshots and batch runs', list[0].capabilities.input && list[0].capabilities.screenshot && list[0].capabilities.runTest);
t('melonDS is listed as not integrated', list.find(a => a.id === 'melonds').capabilities.launch === false);
t('install steps are real instructions', E.installSteps().join(' ').includes('dsrun.py'));

/* every interface method exists and unsupported ones say so */
const emu = E.open('desmume', { desmume: false });
t('the adapter implements the whole interface', E.INTERFACE.every(k => typeof emu[k] === 'function'));
t('launch without the emulator returns unavailable, not success', (() => { const r = emu.launch('/tmp/x.nds'); return r.ok === false && r.code === 'unavailable'; })());
['reset', 'pause', 'resume', 'sendInput', 'captureScreenshot', 'saveState', 'loadState'].forEach(m => {
    const r = emu[m]();
    t(m + ' reports unsupported instead of pretending', r.ok === false && r.code === 'unsupported' && /capabilities/.test(r.msg));
});

/* the batch path, with a scripted spawn standing in for DeSmuME (no emulator is installed here) */
const calls = [];
const fake = (cmd, args) => { calls.push(args); const prefix = args[2]; fs.writeFileSync(prefix + '_00060.png', 'png'); fs.writeFileSync(prefix + '_00300.png', 'png'); return { status: 0, stdout: 'ran', stderr: '' }; };
const live = E.open('desmume', { desmume: true, python: 'python3', harness: '/kit/tools/dsrun.py', spawn: fake });
const launched = live.launch('/tmp/game.nds');
t('launch succeeds when the emulator is available', launched.ok && /batch/.test(launched.msg));
const run = live.runTest('/tmp/game.nds', { frames: 600, keys: '120-125:START', shots: [60, 300] }, tmp);
t('runTest passes frames, keys and shot frames to the harness', calls.length === 1 && calls[0].includes('600') && calls[0].includes('120-125:START') && calls[0].includes('60,300'));
t('runTest collects the screenshots it produced', run.ok && run.screenshots.length === 2 && run.code === 'ok');
t('runTest reports the frame count', run.frames === 600 && live.status().last.shots === 2);
t('frames are clamped to a sane range', (() => { const r = live.runTest('/tmp/game.nds', { frames: 999999 }, tmp); return /Played 60000 frames/.test(r.msg); })());
t('a failing emulator run is reported as failed', (() => { const bad2 = E.open('desmume', { desmume: true, spawn: () => ({ status: 2, stdout: '', stderr: 'boom' }) }); const r = bad2.runTest('/tmp/game.nds', { frames: 10 }, tmp); return r.ok === false && r.code === 'failed' && /boom/.test(r.log); })());
t('an unknown adapter id returns null', E.open('definitely-not-an-emulator') === null);
// A known adapter opens even when its binary is missing; the unsupported/unavailable answers come from its methods.
t('a known adapter opens and says what it can do', (() => { const a = E.open('retroarch'); if (!a || typeof a.capabilities !== 'function' || typeof a.runTest !== 'function') return false; const r = a.runTest('/tmp/game.gba', { frames: 10 }); return r.ok === false && /unsupported|unavailable/.test(r.code || ''); })());
t('stop is a real no-op that works', E.open('desmume', { desmume: true }).stop().ok === true);

console.log(ok + ' passed, ' + bad + ' failed');
fs.rmSync(tmp, { recursive: true, force: true });
process.exit(bad ? 1 : 0);
