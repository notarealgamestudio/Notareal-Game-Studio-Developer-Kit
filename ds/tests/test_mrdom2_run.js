// No One Can Stop Mr. Domino 2 on the DOMINO RUN engine (PlayStation, PSn00bSDK): builds the generated synth
// assets, compiles the WHOLE engine against ds/tests/host/psx (stand-in PS libraries) and plays it on the PC:
// title screen (drawn logo, PRESS ANY BUTTON), main menu (START, RESTART X0, OPTION), option screen (memory
// card, score ranking, sound mixing, opening, controls, exit), score ranking, controls, the intro that plays
// once from START (skippable, or off with OPENING SKIP), SELECT CHARACTER (5), SELECT NUMBER (top and bottom
// dots 0-9 per character), SELECT SPEED (SLOW/FAST), the stage card with the chosen number, 88-domino supply,
// laying with any face button, pause, the full-lap bump and standing-still
// chain, a gap stopping the chain, trick switches armed and fired, the stage clearing only when all five tricks
// fire, stamina/recover/GAME OVER, the reset tile, results, the ending card and the full seven-stage campaign
// with the built-in test bot.
// No console, no PSX toolchain, no owner's disc.  See ds/tests/mrdom2_host_dump.c for each check.
const { execFileSync } = require('child_process');
const fs = require('fs'), os = require('os'), path = require('path');
let ok = 0, bad = 0;
const t = (n, c, x) => { c ? ok++ : (bad++, console.log('FAIL', n, x || '')); };
const root = path.resolve(__dirname, '..', '..');
const game = path.join(root, 'games_source', 'domino_run_psx');
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'nr_domino2_run_'));
const assets = path.join(tmp, 'assets'), exe = path.join(tmp, 'mrdom2');
let out = '';
try {
    execFileSync('python3', [path.join(game, 'tools', 'make_assets.py'), assets], { cwd: game, stdio: 'pipe' });
    t('the Domino Run asset generator runs without Pillow (host build)', true);
    execFileSync(process.env.CC || 'cc', ['-std=gnu99', '-O1', '-w', '-DNR_AUTOTEST',
        '-I', path.join(__dirname, 'host', 'psx'), '-I', assets, '-I', path.join(game, 'src'),
        '-o', exe, path.join(__dirname, 'mrdom2_host_dump.c')], { stdio: 'pipe' });
    t('No One Can Stop Mr. Domino 2 builds against the host PlayStation stand-ins', true);
    out = execFileSync(exe, [], { encoding: 'utf8', timeout: 120000 });
} catch (e) {
    t('the Mr. Domino 2 engine builds and plays on the host', false, (e.stderr || e.message || '').toString().slice(0, 800));
}
const lines = out.split('\n').filter(l => /^(PASS|FAIL) /.test(l));
for (const l of lines) t(l.slice(5), l.startsWith('PASS'));
const info = out.split('\n').find(l => l.startsWith('INFO '));
if (info) console.log(info);
t('the harness ran its checks', lines.length >= 44, lines.length + ' checks');
try { fs.rmSync(tmp, { recursive: true, force: true }); } catch (e) { }
console.log('No One Can Stop Mr. Domino 2 (PSX, host, Domino Run base)', ok, 'pass', bad, 'fail');
process.exit(bad ? 1 : 0);
