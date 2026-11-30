// Export regression: a template must export for the console it records.
// node ds/tests/test_export_console.js
const fs = require('fs'), path = require('path');
const { PNG } = require(path.join(__dirname, '../tools/node_modules/pngjs'));
const Kit = require('../kit/nrkit.js'), Snes = require('../kit/nrsnes.js'), PC = require('../kit/nrpc.js');
const Tpl = require('../kit/nrtemplates.js'), Fit = require('../kit/nrfit.js'), Caps = require('../kit/nrcaps.js');
let pass = 0, fail = 0; const out = [];
function t(name, fn) { try { fn(); pass++; out.push(['PASS', name]); } catch (e) { fail++; out.push(['FAIL', name + ': ' + e.message]); } }
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m ? m + ': ' : '') + 'expected ' + JSON.stringify(b) + ', got ' + JSON.stringify(a)); };
const LIB = path.join(__dirname, '../library/'), file = r => fs.readFileSync(LIB + String(r).replace(/^lib:/, ''));
const assets = { img: r => { const p = PNG.sync.read(file(r)); return { w: p.width, h: p.height, data: p.data }; }, snd: r => Kit.parseWav(new Uint8Array(file(r))) };
const base = () => JSON.parse(fs.readFileSync(path.join(__dirname, '../examples/lakewood_run.json'), 'utf8'));
const tags = block => { const n = block[10] | (block[11] << 8), a = []; for (let i = 0; i < n; i++) { const o = 16 + i * 12; a.push(String.fromCharCode(block[o], block[o + 1], block[o + 2], block[o + 3])); } return a; };
const has = (buf, text) => Buffer.from(buf).indexOf(Buffer.from(text)) >= 0;

/* ---------------- SNES platformer: build, patch the real engine ROM, accept the checksum ---------------- */
const SP = Tpl.apply('platformer', base(), { title: 'Snes Test', console: 'snes', seed: 5 }).project;
let sres = null, srom = null;
t('the SNES platformer template records snes', () => {
    eq(SP.console, 'snes');
    ok(!/does not export to/.test(Caps.brief(SP)), 'the brief must not warn about its own console');
});
t('the fit matrix says this genre exports to the recorded console', () => eq(Fit.supports(SP.genre, SP.console), true));
t('the SNES builder produces a game data block', () => {
    sres = Snes.build(SP, assets);
    eq(String.fromCharCode(...sres.block.subarray(0, 8)), 'NRGSNES1');
    ok(sres.used > 1000 && sres.used <= sres.capacity, 'used ' + sres.used);
});
t('the block carries this project, not a default one', () => {
    ok(has(sres.block, 'SNES TEST'), 'title in the META item');
    const tg = tags(sres.block);
    ['META', 'LV00', 'PALS', 'BG1T'].forEach(x => ok(tg.includes(x), 'missing ' + x + ' in ' + tg.slice(0, 12).join(',')));
});
t('the real SNES engine ROM accepts the block', () => {
    const engine = fs.readFileSync(path.join(__dirname, '../../snes/side2d/nr_side2d.sfc'));
    srom = Snes.patch(engine, sres.block);
    eq(srom.rom.length, engine.length, 'patched ROM keeps the engine size');
    eq(String.fromCharCode(...srom.rom.subarray(0x80000, 0x80008)), 'NRGSNES1', 'block at $80000');
    ok(has(srom.rom.subarray(0x80000, 0x80000 + sres.used), 'SNES TEST'), 'project data present in the ROM');
});
t('the patched ROM has a valid LoROM header checksum', () => {
    const b = Uint8Array.from(srom.rom), lo = b[0x7FDC] | (b[0x7FDD] << 8), sum = b[0x7FDE] | (b[0x7FDF] << 8);
    b[0x7FDC] = 0xFF; b[0x7FDD] = 0xFF; b[0x7FDE] = 0; b[0x7FDF] = 0;
    let s = 0; for (const v of b) s = (s + v) & 0xFFFF;
    eq(sum, s, 'stored checksum');
    eq(lo, (~s) & 0xFFFF, 'complement');
});

/* ---------------- PC store: the exported page must carry the store game ---------------- */
const WP = Tpl.apply('job_sim', base(), { title: 'Store Night', console: 'pc', seed: 5 }).project;
let html = '';
t('the PC store template records pc and the store engine', () => {
    eq(WP.console, 'pc');
    eq(WP.arcade.mode, 'store3d');
    ok(!/does not export to/.test(Caps.brief(WP)), 'no console warning');
});
t('the fit matrix says job_sim exports to pc', () => eq(Fit.supports('job_sim', 'pc'), true));
t('the PC exporter writes a self-contained page for store3d', () => {
    html = PC.arcadeHTML(WP);
    ok(html.length > 100000, 'page is ' + html.length + ' bytes');
    ok(/<!DOCTYPE html>/.test(html) && /NRArcade\.play/.test(html), 'player boot code');
    ok(/NRGameMenus/.test(html), 'the exported shell carries the family menu rules');
    ok(!/<script[^>]+src=|<link[^>]+href="http|src="https?:/.test(html), 'no external files');
    ok(/Store Night/.test(html), 'title in the page');
});
t('the page data is this project, not the arcade default', () => {
    /* The boot page now declares the shared keyboard map as `keys`, so the data block ends at
       the line break rather than at the old `const k={}` marker. */
    const m = html.match(/^const D=(\{.*\});$/m);
    ok(m, 'game data block found');
    const D = JSON.parse(m[1]);
    eq(D.mode, 'store3d');
    eq(D.cfg.title, 'Store Night');
    ok(/^#[0-9a-f]{6}$/i.test(D.cfg.color || ''), 'colour carried: ' + D.cfg.color);
});
t('the two templates still name the console they export for after a remix', () => {
    const a = JSON.parse(JSON.stringify(SP)), b = JSON.parse(JSON.stringify(WP));
    Caps.remix(a, { seed: 11 }); Caps.remix(b, { seed: 11 });
    eq(a.console, 'snes'); eq(b.console, 'pc');
    eq(Caps.find(a, 'console').value, 'snes');
    eq(Caps.find(b, 'console').value, 'pc');
});

out.forEach(r => console.log(r[0] + ' ' + r[1]));
console.log(`export console tests ${pass} pass ${fail} fail`);
process.exitCode = fail ? 1 : 0;
