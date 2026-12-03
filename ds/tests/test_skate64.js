// The N64 3D skate engine: the built ROM, the game-data block the studio patches, and the build/export wiring.
// node tests/test_skate64.js
const fs = require('fs'), path = require('path');
const V = require('../kit/nrverify.js'), Kit = require('../kit/nrkit.js'), K = require('../kit/nrenginekit.js'), B = require('../kit/nrbuild.js');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('PASS ' + n); } catch (e) { fail++; console.log('FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const ROM = path.join(__dirname, '../engine/skate64/n64/nr_skate64_n64.z64');
const rom = () => new Uint8Array(fs.readFileSync(ROM));
const skate = console => {
    const P = K.start('n64_skate3d');
    P.console = console || 'n64';
    P.meta.title = 'TEST PARK';
    P.arcade.cfg.title = 'TEST PARK';
    P.skatepark = Object.assign({ on: true }, Kit.SKATE_NEW(0));
    P.arcade.cfg.coachOn = true;
    return P;
};

t('the N64 skate engine ROM is a real libdragon build', () => {
    const d = rom(), r = V.rom(d, { platform: 'n64', name: 'nr_skate64_n64.z64', file: 'nr_skate64_n64.z64' });
    ok(r.ok, 'verify: ' + r.errors.join('; '));
    eq(r.info.title, 'NOTAREAL SKATE 64');
    ok(d.length % 4 === 0 && d.length >= 1 << 20, 'size ' + d.length);
    eq(r.block.capacity, 65536, 'game-data capacity');
    eq(r.block.used, 0, 'a bare engine carries no game data');
});

t('a skate park, campaign and coach patch into the N64 ROM and still verify', () => {
    const P = skate();
    const out = Kit.patchROM(rom(), Kit.buildDSSkate(P, { campaign: true }).block), d = out.rom;
    const r = V.rom(d, { platform: 'n64', name: 'test_park.z64', file: 'test_park.z64' });
    ok(r.ok, 'verify: ' + r.errors.join('; '));
    eq(r.sections.map(s => s.id).join(','), 'SKCF,SKPK,SKLV,SKCH,SKLM');
    eq(r.info.gameData.count, 5);
    ok(r.info.gameData.used > 2000, 'used ' + r.info.gameData.used);
    // the section table in the ROM names each section, and its data is inside the block
    const at = r.block.at;
    for (let i = 0; i < r.sections.length; i++) {
        const o = at + 20 + i * 12, id = Buffer.from(d.slice(o, o + 4)).toString('latin1'), off = d[o + 4] | d[o + 5] << 8 | d[o + 6] << 16 | d[o + 7] << 24, size = d[o + 8] | d[o + 9] << 8 | d[o + 10] << 16 | d[o + 11] << 24;
        eq(id, r.sections[i].id, 'record ' + i);
        eq(off, r.sections[i].offset); eq(size, r.sections[i].size);
        ok(off >= 80 && off + size <= r.block.capacity, id + ' inside the block');
    }
    const data = id => { const s = r.sections.find(x => x.id === id); return d.slice(at + s.offset, at + s.offset + s.size); };
    eq(data('SKPK')[0], 1, 'SKPK is a live park blob');
    eq(data('SKLV')[0], 4, 'SKLV carries the four campaign levels');
    eq(data('SKCH')[0], 7, 'SKCH carries the seven coach cards');
    eq(Buffer.from(data('SKCF').slice(40, 49)).toString('latin1'), 'TEST PARK', 'SKCF title');
    // the landmarks come from the project's levels, not from a table in the engine
    const lm = data('SKLM'), lmdv = new DataView(lm.buffer, lm.byteOffset, lm.byteLength);
    eq(lm[0], 4, 'SKLM carries four landmarks');
    eq(Buffer.from(lm.slice(4, 20)).toString('latin1').replace(/\0.*$/, ''), 'NORTH CALDWELL');
    eq(lmdv.getInt16(29, true), 570, 'first landmark stands 57 m ahead of the spawn, as the far-end backdrop of the big level');
    Kit.skateLevels(P)[0].landmark.wall = [9, 8, 7];
    const re = Kit.patchROM(rom(), Kit.buildDSSkate(P, { campaign: true }).block).rom;
    const rr = V.rom(re, { platform: 'n64', name: 'recolour.z64', file: 'recolour.z64' });
    ok(rr.ok, 'recolour verifies: ' + rr.errors.join('; '));
    const s2 = rr.sections.find(x => x.id === 'SKLM'), lm2 = re.slice(rr.block.at + s2.offset, rr.block.at + s2.offset + s2.size);
    eq([lm2[20], lm2[21], lm2[22]].join(','), '9,8,7', 'a recoloured landmark reaches the ROM');
});

t('the N64 trick-sports engine is a carried, buildable target', () => {
    const kit = B.kit('n64_skate3d'), st = K.statusOf('n64_skate3d');
    ok(kit, 'build target');
    eq(kit.console, 'n64'); eq(kit.ext, 'z64'); eq(kit.genre, 'trick_sports');
    ok(st && st.kind === 'rom', 'status is a built ROM');
    ok(K.coverage().ok, 'every carried engine has a starter');
});

t('an N64 skate project builds for the N64 engine, a DS one for the DS engine', () => {
    eq(B.recommended(skate('n64')), 'n64_skate3d');
    eq(B.recommended(skate('ds')), 'ds_skate3d');
    const P = skate('n64');
    ok(B.compatibility(P, B.kit('ds_skate3d')).ok, 'the same park builds for the DS engine too');
    ok(B.compatibility(P, B.kit('n64_skate3d')).ok);
    ok(!B.compatibility(P, B.kit('ds_puzzle')).ok, 'a puzzle engine does not fit a skate game');
    const v = B.validate(P, B.preset(P, 'n64_skate3d'), { hasEngine: id => id === 'n64_skate3d' });
    ok(v.ok, v.errors.join('; '));
    eq(v.output, 'test_park.z64');
});

t('the studio page carries the ROM and routes N64 skate exports to it', () => {
    const be = fs.readFileSync(path.join(__dirname, '../editor/build_editor.py'), 'utf8');
    ok(/engine\/skate64\/nr_skate64_n64\.z64/.test(be), 'build_editor reads the ROM');
    ok(/n64_skate3d:\"\{base64\.b64encode\(sk64rom\)/.test(be), 'build_editor embeds it as n64_skate3d');
    const ed = fs.readFileSync(path.join(__dirname, '../editor/editor.js'), 'utf8');
    ok(/P\.console === 'n64' && P\.arcade && P\.arcade\.mode === 'skate'\) return exportSkate64Rom\(\)/.test(ed), 'editor.js dispatches N64 skate');
    const tpl = fs.readFileSync(path.join(__dirname, '../editor/editor_templates.js'), 'utf8');
    ok(/async function exportSkate64Rom\(\)/.test(tpl) && /ROMS\.n64_skate3d/.test(tpl), 'exportSkate64Rom patches ROMS.n64_skate3d');
    const info = fs.readFileSync(path.join(__dirname, '../editor/editor_engines.js'), 'utf8');
    ok(/n64_skate3d: \['Trick-sports 3D engine \(N64\)'/.test(info), 'engine table row');
});

t('the engine sources read the same sections the studio writes', () => {
    const c = fs.readFileSync(path.join(__dirname, '../engine/skate64/source/skate64.c'), 'utf8');
    for (const id of ['SKCF', 'SKPK', 'SKLV', 'SKCH', 'SKLM']) ok(c.includes('"' + id + '"'), id + ' section');
    ok(!/LM_COL\[/.test(c), 'no hard-coded landmark colour table left in the N64 engine');
    const d3 = fs.readFileSync(path.join(__dirname, '../engine/skate3d/source/skate3d.c'), 'utf8');
    ok(/"SKLM"/.test(d3) && !/LM_COL\[/.test(d3), 'the DS engine reads the same SKLM section');
    ok(/NRGDATA1/.test(c), 'finds the data block by its magic');
    const mk = fs.readFileSync(path.join(__dirname, '../engine/skate64/n64/Makefile'), 'utf8');
    ok(/nr_skate64_n64\.z64/.test(mk) && /N64_ROM_TITLE="NOTAREAL SKATE 64"/.test(mk), 'Makefile names the ROM');
});

console.log(pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
