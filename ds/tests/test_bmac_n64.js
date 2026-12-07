/* test_bmac_n64.js - the Bmac Goes to War N64 engine: compiles engine/bmac64/source/feature_test.c with the system C
 * compiler (the same game source the cartridge is built from) and runs it. Every exo move, Tekken 6 extra, Halo 2
 * behaviour, difficulty tier, checkpoint and survival wave is asserted there against the real game_tick().
 * Also checks the rebuilt cartridge is not older than its source (the stale-template trap). Runs from ds/tools. */
'use strict';
const fs = require('fs'), path = require('path'), cp = require('child_process');
const src = path.join(__dirname, '..', 'engine', 'bmac64', 'source');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('  ok   ' + n); } catch (e) { fail++; console.log('  FAIL ' + n + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };
const have = cp.spawnSync('gcc', ['--version']).status === 0;
if (!have) { console.log('  skip gcc not installed'); console.log('\n0 pass, 0 fail'); process.exit(0); }
const out = path.join(require('os').tmpdir(), 'nr_bmft_' + process.pid);
let log = '';
t('the engine feature harness compiles', () => {
    const r = cp.spawnSync('gcc', ['-O1', '-w', path.join(src, 'feature_test.c'), '-I', src, '-o', out, '-lm'], { encoding: 'utf8' });
    ok(r.status === 0, (r.stderr || '').split('\n').slice(0, 6).join(' | '));
});
t('every engine feature check passes', () => {
    const r = cp.spawnSync(out, [], { encoding: 'utf8', timeout: 120000 }); log = r.stdout || '';
    const bad = log.split('\n').filter(l => /^FAIL/.test(l));
    ok(r.status === 0 && !bad.length, bad.join('; ') || 'exit ' + r.status);
    ok(/\d+ checks, 0 failed/.test(log), 'harness summary missing');
    const n = +(log.match(/(\d+) checks/) || [])[1];
    ok(n >= 35, 'only ' + n + ' checks ran');
});
t('the bot still clears the whole campaign on Normal', () => {
    const exe = out + '_host';
    const c = cp.spawnSync('gcc', ['-O1', '-w', path.join(src, 'host.c'), '-I', src, '-o', exe, '-lm'], { encoding: 'utf8' });
    ok(c.status === 0, (c.stderr || '').slice(0, 300));
    const r = cp.spawnSync(exe, ['60000'], { encoding: 'utf8', timeout: 180000, env: Object.assign({}, process.env, { BM_BOT: '1', BM_STOPOVER: '1' }) });
    ok(/END state 7/.test(r.stderr || ''), 'campaign did not reach the ending: ' + (r.stderr || '').split('\n').slice(-3).join(' | '));
    try { fs.unlinkSync(exe); } catch (e) {}
});
t('the cartridge carries the current engine (not a stale build)', () => {
    const rom = path.join(__dirname, '..', 'engine', 'bmac64', 'n64', 'nr_bmac64.z64');
    ok(fs.existsSync(rom), 'no cartridge built');
    const bin = fs.readFileSync(rom);
    /* strings that exist only in the current source: if one is missing the ROM was not rebuilt after the change */
    for (const marker of ['HOLDOUT OVER', 'THROW BREAK', 'WALL SPLAT', 'EXO SLAM', 'CHECKPOINT', 'BERSERKER', 'DUAL WIELD', 'SHIELD DOWN', 'LEGENDARY'])
        ok(bin.includes(Buffer.from(marker)), 'the cartridge lacks "' + marker + '": rebuild engine/bmac64/n64 with make -B');
});
try { fs.unlinkSync(out); } catch (e) {}
console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
