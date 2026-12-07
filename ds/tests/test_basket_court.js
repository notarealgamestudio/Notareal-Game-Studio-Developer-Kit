// Basketball court, DS engine: compiles the engine's own drawing code on this machine (host/nds.h stands in
// for libnds), renders a frame, and checks the court, the hoops and the players are laid out like a real court.
const { execFileSync } = require('child_process');
const os = require('os'), path = require('path');
let ok = 0, bad = 0;
const t = (n, c, x) => { c ? ok++ : (bad++, console.log('FAIL', n, x || '')); };
const dir = __dirname, cc = process.env.CC || 'cc';
const exe = path.join(os.tmpdir(), `nr_basket_court_${process.pid}`), ppm = exe + '.ppm';
let out = '';
try {
    execFileSync(cc, ['-std=gnu99', '-O1', '-w', '-I', path.join(dir, 'host'), '-o', exe, path.join(dir, 'basket_court_dump.c')], { stdio: 'pipe' });
    t('the DS court code builds on the host', true);
    out = execFileSync(exe, [ppm], { encoding: 'utf8' });
} catch (e) {
    t('the DS court code builds on the host', false, (e.stderr || e.message || '').toString().slice(0, 400));
}
const lines = out.split('\n').filter(l => /^(PASS|FAIL) /.test(l));
for (const l of lines) t(l.slice(5), l.startsWith('PASS'));
t('the renderer checked the court', lines.length >= 15, lines.length + ' checks');
t('the frame was written', !out || require('fs').existsSync(ppm));
try { require('fs').unlinkSync(ppm); } catch (e) { }
console.log('basketball court (DS)', ok, 'pass', bad, 'fail');
process.exit(bad ? 1 : 0);
