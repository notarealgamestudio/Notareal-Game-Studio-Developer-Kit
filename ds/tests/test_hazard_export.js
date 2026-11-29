/* Exported 3D levels must keep the editor's lava / water patches.
   The PC sandbox compiles them into damage volumes; the DS / N64 / PlayStation builds use the shared
   NRWorld3D packer, which writes them to the HAZD section next to W3DW. SNES has no 3D world exporter
   (its builds are the 2D side-scroller, Mode 7 kart and basketball), so there is no SNES 3D section to test. */
const W = require('../kit/nrworld3d.js');
let ok = 0, bad = 0;
const t = (n, c) => { c ? ok++ : (bad++, console.log('FAIL', n)); };
const sections = b => {
    const dv = new DataView(b.buffer, b.byteOffset), n = dv.getUint32(16, true), out = {};
    for (let i = 0; i < n; i++) out[String.fromCharCode(...b.slice(20 + i * 12, 24 + i * 12))] = { off: dv.getUint32(24 + i * 12, true), size: dv.getUint32(28 + i * 12, true) };
    return out;
};
const build = (mode, objs, extra) => W.build({ arcade: { mode, cfg: Object.assign({ title: 'Hazards' }, extra || {}) }, level3d: { objs, spawn: { x: 0, z: -10 }, half: 45 } });
const hazards = (block, S) => {
    const s = S.HAZD; if (!s) return null;
    const b = block.slice(s.off, s.off + s.size), dv = new DataView(b.buffer, b.byteOffset);
    return { version: b[0], count: b[1], records: Array.from({ length: b[1] }, (_, i) => {
        const o = 4 + i * 12;
        return { x: dv.getInt16(o, true) / 8, z: dv.getInt16(o + 2, true) / 8, w: dv.getUint16(o + 4, true) / 8, d: dv.getUint16(o + 6, true) / 8, kind: b[o + 8], damage: b[o + 9], flags: b[o + 10] };
    }), size: s.size };
};

const level = [
    { t: 'hazard', kind: 'lava', x: 3, z: -4, w: 10, d: 6 },
    { t: 'hazard', kind: 'water', x: -8, z: 9, w: 4, d: 12 },
];
for (const mode of ['sandbox3d', 'warfare3d', 'rpg3d']) {
    const r = build(mode, level), S = sections(r.block), h = hazards(r.block, S);
    t(mode + ': HAZD is in the exported block table', !!h);
    t(mode + ': stats report both patches', r.stats.hazards === 2);
    t(mode + ': version 1 and two records', h && h.version === 1 && h.count === 2 && h.size === 28);
    t(mode + ': lava keeps position, size, kind and 2 damage', h && h.records[0].x === 3 && h.records[0].z === -4 && h.records[0].w === 10 && h.records[0].d === 6 && h.records[0].kind === 0 && h.records[0].damage === 2);
    t(mode + ': water keeps position, size, kind and 1 damage', h && h.records[1].x === -8 && h.records[1].z === 9 && h.records[1].w === 4 && h.records[1].d === 12 && h.records[1].kind === 1 && h.records[1].damage === 1);
    t(mode + ': records are flag-clean and padded to 12 bytes', h && h.records.every(x => x.flags === 0) && S.HAZD.size === 4 + h.count * 12);
}

const none = build('sandbox3d', [{ t: 'star', x: 0, z: 0 }]);
t('a map with no hazards writes no HAZD section', !sections(none.block).HAZD && none.stats.hazards === 0);

const many = build('sandbox3d', Array.from({ length: 70 }, (_, i) => ({ t: 'hazard', kind: 'lava', x: i % 20, z: i % 10, w: 2, d: 2 })));
t('the 64-patch console limit is enforced', many.stats.hazards === 64 && sections(many.block).HAZD.size === 4 + 64 * 12);
t('left-out patches are reported, not silent', many.warnings.some(w => /6 hazards left out \(64 max\)/.test(w)));

const odd = build('sandbox3d', [{ t: 'hazard', kind: 'water', x: 999, z: -999, w: 0.1, d: 5000 }]);
const oh = hazards(odd.block, sections(odd.block));
t('out-of-world centres and unplayable sizes are clamped', oh.records[0].x === 45 && oh.records[0].z === -45 && oh.records[0].w === 1 && oh.records[0].d === 1023);

console.log(`hazard export: ${ok} passed, ${bad} failed`);
process.exit(bad ? 1 : 0);
