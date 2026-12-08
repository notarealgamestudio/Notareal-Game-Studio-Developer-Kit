// The SNES kart race rules on this machine: compiles snes/kart/src/main.c against host/snes.h, drives a bot round a
// synthetic circuit and checks lap counting (in order, forwards only, never cut), the Get Away Drivers handling and
// the item book. No emulator and no 65816 needed; see ds/tests/kart_lap_dump.c.
const { execFileSync } = require('child_process');
const os = require('os'), path = require('path');
let ok = 0, bad = 0;
const t = (n, c, x) => { c ? ok++ : (bad++, console.log('FAIL', n, x || '')); };
const dir = __dirname, cc = process.env.CC || 'cc';
const exe = path.join(os.tmpdir(), `nr_kart_laps_${process.pid}`);
let out = '';
try {
    execFileSync(cc, ['-std=gnu99', '-O1', '-w', '-I', path.join(dir, 'host'), '-o', exe, path.join(dir, 'kart_lap_dump.c'), '-lm'], { stdio: 'pipe' });
    t('the SNES kart race code builds on the host', true);
    out = execFileSync(exe, [], { encoding: 'utf8' });
} catch (e) {
    t('the SNES kart race code builds and runs on the host', false, (e.stderr || e.message || '').toString().slice(0, 600));
}
const lines = out.split('\n').filter(l => /^(PASS|FAIL) /.test(l));
for (const l of lines) t(l.slice(5), l.startsWith('PASS'));
t('the harness ran its checks', lines.length >= 30, lines.length + ' checks');
try { require('fs').unlinkSync(exe); } catch (e) { }
console.log('kart laps and handling (SNES, host)', ok, 'pass', bad, 'fail');
process.exit(bad ? 1 : 0);
