// No One Can Stop Mr. Domino 2 on this machine: compiles the whole PSX engine against ds/tests/host/psx (stand-in
// PSn00bSDK headers) and stand-in asset blobs, then plays the game — character select, Slow/Fast, the run-lay-chain
// rules, pause, gaps, running out and the results screen.  No console, no disc and no PSX toolchain needed; see
// ds/tests/domino2_host_dump.c for what each check means.
const { execFileSync } = require('child_process');
const os = require('os'), path = require('path');
let ok = 0, bad = 0;
const t = (n, c, x) => { c ? ok++ : (bad++, console.log('FAIL', n, x || '')); };
const dir = __dirname, cc = process.env.CC || 'cc';
const exe = path.join(os.tmpdir(), `nr_domino2_${process.pid}`);
let out = '';
try {
    execFileSync(cc, ['-std=gnu99', '-O1', '-w', '-I', path.join(dir, 'host', 'psx'), '-o', exe,
        path.join(dir, 'domino2_host_dump.c'), path.join(dir, 'domino2_host_assets.c')], { stdio: 'pipe' });
    t('the Mr. Domino 2 engine builds against the host PlayStation stand-ins', true);
    out = execFileSync(exe, [], { encoding: 'utf8', timeout: 120000 });
} catch (e) {
    t('the Mr. Domino 2 engine builds and plays on the host', false, (e.stderr || e.message || '').toString().slice(0, 800));
}
const lines = out.split('\n').filter(l => /^(PASS|FAIL) /.test(l));
for (const l of lines) t(l.slice(5), l.startsWith('PASS'));
t('the harness ran its checks', lines.length >= 40, lines.length + ' checks');
// S1: the stage data lives in stages/*.json; the committed headers must match the JSON (python3 tools/... --check)
const game = path.join(dir, '..', '..', 'games_source', 'mr_domino_2_psx');
for (const [tool, hdr] of [['make_track.py', 'tracks.h'], ['stage_data.py', 'stages.h']]) {
    try {
        execFileSync('python3', [path.join(game, 'tools', tool), '--check'], { encoding: 'utf8', timeout: 60000, stdio: 'pipe' });
        t(`the stage JSON files match src/${hdr} (${tool} --check)`, true);
    } catch (e) {
        t(`the stage JSON files match src/${hdr} (${tool} --check)`, false, ((e.stdout || '') + (e.stderr || e.message || '')).toString().slice(0, 400));
    }
}
try {
    execFileSync('python3', [path.join(game, 'tools', 'overlay_dis.py'), '--selftest'], { encoding: 'utf8', timeout: 60000, stdio: 'pipe' });
    t('the overlay decoder decodes a synthetic STAGEnn.BIN (overlay_dis.py --selftest)', true);
} catch (e) {
    t('the overlay decoder decodes a synthetic STAGEnn.BIN (overlay_dis.py --selftest)', false, ((e.stdout || '') + (e.stderr || e.message || '')).toString().slice(0, 400));
}
try {
    execFileSync('python3', [path.join(game, 'tools', 'render_movies.py'), '--check'], { encoding: 'utf8', timeout: 60000, stdio: 'pipe' });
    t('every staff roll credit line fits the 320-pixel picture (render_movies.py --check)', true);
} catch (e) {
    t('every staff roll credit line fits the 320-pixel picture (render_movies.py --check)', false, ((e.stdout || '') + (e.stderr || e.message || '')).toString().slice(0, 400));
}
try { require('fs').unlinkSync(exe); } catch (e) { }
console.log('Mr. Domino 2 rules and front end (PSX, host)', ok, 'pass', bad, 'fail');
process.exit(bad ? 1 : 0);
