// SNES basketball, drawing: compiles the engine's own C on this machine (host/snes.h stands in for PVSnesLib),
// runs one frame of draw() and checks the sprites it emits - hoops on the end lines in the middle of the court,
// players on their floor spots, nothing floating off the painted floor.
const { execFileSync } = require('child_process');
const os = require('os'), path = require('path'), fs = require('fs');
let ok = 0, bad = 0;
const t = (n, c) => { c ? ok++ : (bad++, console.log('FAIL', n)); };
const dir = __dirname, root = path.join(dir, '..', '..'), cc = process.env.CC || 'cc';
const exe = path.join(os.tmpdir(), `nr_basket_snes_draw_${process.pid}`);
let out = '';
try {
    execFileSync(cc, ['-std=gnu99', '-O1', '-w', '-I', path.join(dir, 'host'), '-o', exe, path.join(dir, 'basket_snes_draw_dump.c')], { stdio: 'pipe' });
    t('the SNES basketball drawing code builds on the host', true);
    out = execFileSync(exe, [path.join(root, 'snes', 'basket', 'build', 'bg_map.bin')], { encoding: 'utf8' });
} catch (e) {
    t('the SNES basketball drawing code builds on the host', false);
    console.log((e.stderr || e.message || '').toString().slice(0, 400));
}
const lines = out.split('\n').filter(l => /^(PASS|FAIL) /.test(l));
for (const l of lines) t(l.slice(5), l.startsWith('PASS'));
t('the harness checked the court', lines.length >= 15);
try { fs.unlinkSync(exe); } catch (e) { }
console.log('SNES basketball draw', ok, 'pass', bad, 'fail');
process.exit(bad ? 1 : 0);
