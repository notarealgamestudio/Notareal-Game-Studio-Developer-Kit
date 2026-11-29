/* The DS side2d power-up path: object types 9-16 in the packed level, patched into the real engine ROM,
 * and the rebuilt engine source actually handling those types. */
const fs = require('fs'), path = require('path');
const NR = require('../kit/nrkit.js'), PW = require('../kit/nr2dpowers.js'), PL = require('../kit/nrplatform.js');
const { PNG } = require(path.join(__dirname, '../tools/node_modules/pngjs'));
let ok = 0, bad = 0;
const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const LIB = path.join(__dirname, '../library/');
const assets = {
    img: r => { const p = PNG.sync.read(fs.readFileSync(LIB + r.slice(4))); return { w: p.width, h: p.height, data: p.data }; },
    snd: r => NR.toPCM8(NR.parseWav(new Uint8Array(fs.readFileSync(LIB + r.slice(4)))))
};
const section = (block, id) => {
    const dv = new DataView(block.buffer, block.byteOffset), n = dv.getUint32(16, true);
    for (let i = 0; i < n; i++) if (Buffer.from(block.slice(20 + i * 12, 24 + i * 12)).toString() === id)
        return { off: dv.getUint32(24 + i * 12, true), size: dv.getUint32(28 + i * 12, true) };
    return null;
};
const P = JSON.parse(fs.readFileSync(path.join(__dirname, '../examples/lakewood_run.json')));
P.levels = [P.levels[0]];
const before = P.levels[0].objects.length;
PW.IDS.forEach((id, i) => P.levels[0].objects.push({ type: 'power', power: id, x: 4 + i * 2, y: 10 }));

const built = NR.buildDS(P, assets), lv = section(built.block, 'LVLS');
t('the project with all eight powers still packs', !!lv && built.block.length > 1000);
t('no power-up is dropped from the DS build', !built.warnings.some(w => /power-up/i.test(w)));

let types = [], count = 0;
if (lv) {
    const b = built.block, q = lv.off + 4, w = b[q + 24] | b[q + 25] << 8, h = b[q + 26], n = b[q + 32] | b[q + 33] << 8;
    const obj = q + 36 + ((w * h + 3) & ~3);
    count = n;
    for (let i = 0; i < n; i++) types.push(b[obj + i * 4]);
}
t('the eight powers add eight packed objects', count === before + 8);
t('the packed type bytes are 9 through 16', PW.IDS.every((id, i) => types.includes(NR.POWER_BASE + i)));
t('the type mapping matches the shared power order', NR.POWER_BASE === 9 && PW.IDS.length === 8 && PW.IDS[7] === 'life');

const engine = new Uint8Array(fs.readFileSync(path.join(__dirname, '../engine/side2d/nr_side2d.nds')));
const out = NR.patchROM(engine, built.block);
const patched = out.rom.subarray(out.offset, out.offset + built.block.length);
t('the real engine ROM accepts the powered block', String.fromCharCode(...patched.slice(0, 8)) === 'NRGDATA1');
t('the powered block keeps its level types in the patched ROM', patched.length === built.block.length && patched.every((v, i) => (i >= 8 && i < 12) || v === built.block[i]));
const v = PL.validate(out.rom);
t('the patched ROM still has a valid DS header', v.ok, v.problems && v.problems.join(' '));

/* World export: a platformer converted to maps goes through WRLD, not only LVLS. */
const World = require('../kit/nrworld.js');
const wp = JSON.parse(JSON.stringify(P)); World.fromPlatformer(wp, true);
const ws = World.compileDS(wp.world, { sheetIndex: {}, tileOff: { side: 0 } });
const wr = ws.WRLD, wdv = new DataView(wr.buffer, wr.byteOffset), wmp = wdv.getUint32(12, true);
const wmw = wr[wmp + 2], wmh = wr[wmp + 3], wcount = wr[wmp + 10] | wr[wmp + 11] << 8;
let wq = wmp + 12 + 2 * wmw * wmh; wq = (wq + 3) & ~3;
const worldPowers = [];
for (let i = 0; i < wcount; i++) {
    const rec = wq, nr = wr[rec + 25];
    if (wr[rec] === 13) worldPowers.push(wr[rec + 16]);
    let r = rec + 32;
    for (let k = 0; k < nr; k++) { const cl = wr[r + 6] | wr[r + 7] << 8; r += 8 + cl + ((8 + cl) & 1); }
    wq = r;
}
t('World export writes power entities as type 13', worldPowers.length === 8);
t('World export keeps the power index in the record', worldPowers.every((id, i) => id === i));
const wb = NR.buildDSWorld(wp, assets), wl = section(wb.block, 'WRLD');
t('the World DS build carries a WRLD section', !!wl);
t('the World block patches into the rebuilt engine', PL.validate(NR.patchROM(engine, wb.block).rom).ok);

const src = fs.readFileSync(path.join(__dirname, '../engine/side2d/source/main.c'), 'utf8');
const wsrc = fs.readFileSync(path.join(__dirname, '../engine/side2d/source/world.inc'), 'utf8');
t('the engine defines the power object type', /OB_POWER/.test(src));
t('the engine decodes the type byte into a power index', /type >= OB_POWER/.test(src) && /type - OB_POWER/.test(src));
t('the engine implements the eight effects', /id == 7/.test(src) && /power_id == 0/.test(src) && /power_id == 1/.test(src) &&
    /power_id == 2/.test(src) && /power_id == 3/.test(src) && /power_id == 4/.test(src) && /power_id == 5/.test(src) && /power_id == 6/.test(src));
t('the rebuilt engine ROM is a valid DS image', PL.validate(engine).ok);
t('World mode defines and draws power pickups', /T_POWER/.test(wsrc) && /spr_power\(e->rec\[16\]/.test(wsrc));
t('World mode implements all eight effects', /w_grant_power/.test(wsrc) && /power_id == 0/.test(wsrc) && /power_id == 1/.test(wsrc) &&
    /power_id == 2/.test(wsrc) && /power_id == 3/.test(wsrc) && /power_id == 4/.test(wsrc) && /power_id == 5/.test(wsrc) && /power_id != 6/.test(wsrc));

console.log((bad ? 'FAILED ' : 'ok ') + ok + ' checks' + (bad ? ', ' + bad + ' failed' : ''));
process.exit(bad ? 1 : 0);
