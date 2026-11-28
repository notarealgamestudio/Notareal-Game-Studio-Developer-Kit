// Live emulator test: actually boot a DS ROM through the adapter and check the frames.
// node ds/tests/test_emu_live.js [--require]
// SKIPs (exit 0) when DeSmuME/py-desmume is not installed; --require turns that into a failure.
const fs = require('fs'), os = require('os'), path = require('path');
const { PNG } = require(path.join(__dirname, '../tools/node_modules/pngjs'));
const E = require('../kit/nremu.js');
const need = process.argv.includes('--require');
const probe = E.probe('desmume');
if (!probe.available) {
    console.log('SKIP DeSmuME is not available here: ' + probe.why);
    if (need) process.exitCode = 1;
} else {
    const rom = process.argv.slice(2).find(a => /\.nds$/i.test(a)) || path.join(__dirname, '../engine/arcade/nr_arcade.nds');
    const out = fs.mkdtempSync(path.join(os.tmpdir(), 'nr-emu-live-'));
    const emu = E.open('desmume');
    const r = emu.runTest(rom, { frames: 600, shots: [300, 600], keys: '200-212:START,450-462:START' }, out);
    const checks = [];
    const t = (name, ok, msg) => checks.push([ok, name, msg]);
    t('the probe reports the adapter ready', true, probe.why);
    t('runTest boots the ROM and exits cleanly', r.ok, r.msg);
    t('screenshots were written', (r.screenshots || []).length >= 2, String((r.screenshots || []).length));
    (r.screenshots || []).slice(0, 2).forEach((f, i) => {
        let p = null; try { p = PNG.sync.read(fs.readFileSync(f)); } catch (e) {}
        t('screenshot ' + (i + 1) + ' is a real DS frame', !!p && p.width === 256 && p.height === 384, p ? p.width + 'x' + p.height : 'unreadable');
        if (p) {
            const set = new Set(); for (let k = 0; k < p.data.length; k += 4) set.add(p.data[k] + ',' + p.data[k + 1] + ',' + p.data[k + 2]);
            t('screenshot ' + (i + 1) + ' is not a blank screen', set.size > 4, set.size + ' colours');
        }
    });
    {
        const imgs = (r.screenshots || []).slice(0, 2).map(f => { try { return PNG.sync.read(fs.readFileSync(f)); } catch (e) { return null; } });
        t('the run animates (two frames differ)', !!(imgs[0] && imgs[1]) && Buffer.compare(Buffer.from(imgs[0].data), Buffer.from(imgs[1].data)) !== 0, 'two frames were identical');
    }
    t('the matrix lists DS as ready', E.matrix().find(x => x.platform === 'nds').ready.includes('desmume'), JSON.stringify(E.matrix().find(x => x.platform === 'nds').ready));
    let pass = 0, fail = 0;
    for (const [ok, name, msg] of checks) { console.log((ok ? 'PASS ' : 'FAIL ') + name + (msg ? ': ' + msg : '')); ok ? pass++ : fail++; }
    console.log(`live emulator tests ${pass} pass ${fail} fail (screenshots in ${out})`);
    process.exitCode = fail ? 1 : 0;
}
