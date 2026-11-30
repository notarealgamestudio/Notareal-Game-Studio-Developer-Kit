#!/usr/bin/env node
/* build_soprano.js - build the Tony Soprano Pro Skater (Glorified Crew) skate game for both consoles the studio
 * ships it on, without opening the editor. It is the same path the Build & export buttons take:
 *   kit/nrkit.buildDSSkate -> NRGDATA1 block (SKCF park/run, SKLV four-level campaign, SKCH coach, SKLM landmarks)
 *   NRKit.patchROM into the engine/skate3d template (.nds) and the engine/skate64 template (.z64)
 *   NRKit.patchBanner for the DS menu title
 * Both ROMs are verified with NRVerify before they are written.
 *
 *   node tools/build_soprano.js [--out dir] [--title "TITLE"]
 */
const fs = require('fs'), path = require('path');
const root = path.join(__dirname, '..');
const K = require('../kit/nrenginekit.js'), NR = require('../kit/nrkit.js'), V = require('../kit/nrverify.js'), R = require('./n64romid.js');

const arg = (name, dflt) => { const i = process.argv.indexOf('--' + name); return i > 0 && process.argv[i + 1] ? process.argv[i + 1] : dflt; };
const outDir = arg('out', path.join(root, 'artifacts', 'tony_soprano_pro_skater'));
const title = arg('title', 'TONY SOPRANO PRO SKATER');

/* the project: the studio's skate starter, switched to the four-level Glorified Crew campaign with the combo coach */
const P = K.start('ds_skate3d', { seed: 4 });
P.meta.title = 'Tony Soprano Pro Skater';
P.arcade.cfg.title = title;
P.arcade.cfg.campaign = 'glorified';
P.arcade.cfg.coachOn = true;
if (!Array.isArray(P.cast) || !P.cast.length) P.cast = [NR.CAST_NEW(0)];
const built = NR.buildDSSkate(P, { campaign: true });
/* the shared asset library (ASET): skyline, ground and wall textures. The editor attaches these on export (withAssets); the headless builder
   skipped it, so the DS ROM drew a flat gradient sky and a plain green plane. North Caldwell uses the Downtown pack's textures with a lawn-green sky-to-haze and brick. */
const NRP = require('../kit/nrpacks.js'), NRA = require('../kit/nrassets.js');
const pack = JSON.parse(JSON.stringify(NRP.get3d('downtown')));
const tx = NRP.textures3d(pack), img = t => ({ w: t.w, h: t.h, data: t.pixels });
const block = built.block, blockDS = NRA.attach(built.block, NRA.payload({ sky: img(tx.sky), land: img(tx.land), wall: img(tx.wall) }, 'ds'));

const checks = [];
function build(name, template, ext, banner, blk) {
    const tpl = path.join(root, template);
    if (!fs.existsSync(tpl)) throw new Error('missing engine template ' + tpl);
    const patched = NR.patchROM(new Uint8Array(fs.readFileSync(tpl)), blk || block);
    let rom = patched.rom;
    if (banner) rom = NR.patchBanner(rom, { title: banner });
    /* the N64 cartridge header: a real title, product code and revision instead of the linker's placeholder */
    if (ext === 'z64') {
        rom = R.patch(rom, { title: 'TONY SOPRANO PRO SKAT', code: 'TSPE', revision: 1 });
        const h = R.read(rom);
        if (!h.ok) throw new Error('the N64 header does not read back: ' + h.problems.join('; '));
    }
    const file = path.join(outDir, name + '.' + ext);
    fs.mkdirSync(outDir, { recursive: true });
    fs.writeFileSync(file, rom);
    const v = V && V.rom ? V.rom(rom, { console: ext === 'nds' ? 'nds' : 'n64' }) : null;
    checks.push({ file, size: rom.length, used: patched.used, capacity: patched.capacity, verify: v });
    return { file, rom, v };
}

const ds = build('glorified_crew', 'engine/skate3d/nr_skate3d.nds', 'nds', 'TONY SOPRANO\nPRO SKATER\nGLORIFIED CREW', blockDS);
const n64 = build('glorified_crew', 'engine/skate64/nr_skate64_n64.z64', 'z64', null);

for (const c of checks) {
    const v = c.verify || {};
    console.log(path.relative(root, c.file) + '  ' + c.size + ' bytes  data ' + c.used + '/' + c.capacity);
    console.log('  verify: ' + (v.ok === false ? 'FAILED ' + (v.why || '') : 'ok') + (v.sections && v.sections.length ? '  sections ' + v.sections.map(s => s.id).join(',') : ''));
    if (v.ok === false) process.exitCode = 1;
}
if (built.warnings && built.warnings.length) console.log('warnings: ' + built.warnings.join(' '));
