/* The all-console harness: every console the studio exports to, played frame by frame and screenshotted.
 *
 *   node ds/tests/test_emu_harness.js            # SKIPs a console whose core is not provisioned / ROM is missing
 *   node ds/tests/test_emu_harness.js --require   # any skip is a failure
 *
 * It boots the real cores through kit/nremu.js, the same path the assistant's emulator_run and the Console bench
 * use, and checks the PNGs are real frames: the console's own resolution and more than one colour (except the mini
 * GBA/NES demos, whose whole job is to paint one background colour).
 */
const fs = require('fs'), os = require('os'), path = require('path');
const { PNG } = require(path.join(__dirname, '../tools/node_modules/pngjs'));
const E = require('../kit/nremu.js');
const need = process.argv.includes('--require');
const root = path.join(__dirname, '..');

/* console -> a ROM that is in this repository, what its frame must look like, and the script that gets it there */
const CASES = [
    { console: 'gb', rom: 'engine/gb_moonlight/moonlight-holler.gb', adapter: 'lr_gb', frames: 300, shots: [150], keys: '20-30:START', size: [160, 144], colours: 8, what: 'the Moonlight Holler title screen' },
    { console: 'gba', rom: '../mini/gba/nr_mini_gba.gba', adapter: 'lr_gba', frames: 200, shots: [120], size: [240, 160], colours: 1, what: 'the mini GBA hardware demo (one background colour)' },
    { console: 'nes', rom: '../mini/nes/nr_mini_nes.nes', adapter: 'lr_nes', frames: 200, shots: [120], size: [256, 240], colours: 1, what: 'the mini NES hardware demo (one background colour)' },
    { console: 'psx', rom: '../mini/psx/nr_mini_psx.exe', adapter: 'lr_psx', frames: 240, shots: [140], size: [700, 480], colours: 4, what: 'the mini PSX spinning cube' },
    { console: 'n64', rom: 'artifacts/tony_soprano_pro_skater/glorified_crew.z64', adapter: 'lr_n64', frames: 460, shots: [320], keys: '380-390:A', size: [640, 240], colours: 8, what: 'the Glorified Crew level select' },
    /* NO SNES IMAGE EXISTS IN THIS REPO: snes9x is provisioned and reported, but there is nothing to boot. */
];

let pass = 0, fail = 0, skip = 0;
const t = (name, ok, msg) => { if (ok) { pass++; console.log('PASS ' + name + (msg ? ': ' + msg : '')); } else { fail++; console.log('FAIL ' + name + (msg ? ': ' + msg : '')); } };

const framesOf = png => { const set = new Set(); const d = png.data; for (let i = 0; i < d.length; i += 4) set.add(d[i] + ',' + d[i + 1] + ',' + d[i + 2]); return set.size; };

/* the harness is described for every console, provisioned or not */
const harness = E.adapters().filter(a => a.batch).map(a => a.platforms[0]);
['nds', 'snes', 'gba', 'gb', 'gbc', 'nes', 'n64', 'psx'].forEach(p => t('a harness is described for ' + p, harness.includes(p)));

for (const c of CASES) {
    const rom = path.join(root, c.rom), probe = E.probe(c.adapter);
    if (!probe.available) { skip++; console.log('SKIP ' + c.console + ' harness not provisioned: ' + probe.why); if (need) fail++; continue; }
    if (!fs.existsSync(rom)) { skip++; console.log('SKIP ' + c.console + ' no ROM at ' + c.rom); if (need) fail++; continue; }
    const out = fs.mkdtempSync(path.join(os.tmpdir(), 'nr-harness-' + c.console + '-'));
    const r = E.open(c.adapter).runTest(rom, { frames: c.frames, shots: c.shots, keys: c.keys }, out);
    t(c.console + ' boots and exits cleanly', r.ok, r.msg + ' ' + (r.ok ? '' : r.log));
    if (!r.ok) continue;
    const f = (r.screenshots || [])[0];
    let png = null; try { png = PNG.sync.read(fs.readFileSync(f)); } catch (e) { }
    t(c.console + ' frame is ' + c.size.join('x') + ' (' + c.what + ')', !!png && png.width === c.size[0] && png.height === c.size[1], png ? png.width + 'x' + png.height : 'unreadable');
    if (png) t(c.console + ' frame is drawn, not noise', framesOf(png) >= c.colours, framesOf(png) + ' colours');
}

/* the DS harness keeps its own contract (DeSmuME, not a libretro core) */
t('the DS harness is still DeSmuME', E.adapters().find(a => a.id === 'desmume').capabilities.runTest === true);

console.log(`emu harness tests ${pass} pass ${fail} fail ${skip} skip`);
process.exitCode = fail ? 1 : 0;
