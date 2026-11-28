// Mednafen boot smoke test: really start the emulator with a ROM and prove it stayed alive.
// node ds/tests/test_emu_mednafen.js [--require]
// SKIPs (exit 0) when NR_MEDNAFEN/mednafen is missing; --require turns that into a failure.
// No frames are claimed: Mednafen exposes no screenshot API to this adapter (capabilities.screenshot is false).
const path = require('path');
const E = require('../kit/nremu.js');
const need = process.argv.includes('--require'), probe = E.probe('mednafen');
let pass = 0, fail = 0;
const t = (name, ok, msg) => { console.log((ok ? 'PASS ' : 'FAIL ') + name + (msg ? ': ' + msg : '')); ok ? pass++ : fail++; };
if (!probe.available) {
    console.log('SKIP Mednafen is not available here: ' + probe.why);
    if (need) process.exitCode = 1;
} else {
    const opts = { ms: 1500, extraArgs: ['-video.driver', 'softfb'] };
    const gb = E.smoke('mednafen', path.join(__dirname, '../engine/gb_moonlight/moonlight-holler.gb'), opts);
    t('Game Boy ROM boots and the emulator stays alive', gb.ok, gb.msg);
    t('Mednafen picked its gb module', /Using module: gb/.test(gb.log || ''), (gb.log || '').split('\n').filter(l => /module|Loading/.test(l)).join(' | '));
    const snes = E.smoke('mednafen', path.join(__dirname, '../../snes/side2d/nr_side2d.sfc'), opts);
    t('SNES ROM boots and the emulator stays alive', snes.ok, snes.msg);
    t('Mednafen picked its snes module', /Using module: snes/.test(snes.log || ''), (snes.log || '').split('\n').filter(l => /module|Loading/.test(l)).join(' | '));
    const m = E.matrix(), ready = p => (m.find(x => x.platform === p) || { ready: [] }).ready;
    t('the matrix lists Mednafen for SNES and Game Boy', ready('snes').includes('mednafen') && ready('gb').includes('mednafen'), JSON.stringify({ snes: ready('snes'), gb: ready('gb') }));
    t('the adapter does not claim screenshots it cannot take', E.capabilities('mednafen').screenshot === false, 'screenshot');
    console.log(`mednafen smoke tests ${pass} pass ${fail} fail`);
    process.exitCode = fail ? 1 : 0;
}
