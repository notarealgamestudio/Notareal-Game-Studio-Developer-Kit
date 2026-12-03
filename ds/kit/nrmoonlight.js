/* nrmoonlight.js - the editor-facing half of MOONLIGHT HOLLER DS (engine/moonlight3d): items, crops, clock speed and the starting bag.
 * M.DEFAULT mirrors the tables at the top of engine/moonlight3d/source/mh_core.h; M.build(P) packs them into an MHDT section of an NRGDATA1 block
 * (layout documented above mh_apply in mh_core.h); M.parse reads one back (tests check the round trip). */
(function (root) {
    'use strict';
    const node = typeof module !== 'undefined' && typeof require !== 'undefined', M = {};
    const rgb = (r, g, b) => (r & 31) | ((g & 31) << 5) | ((b & 31) << 10);
    M.rgb = rgb; M.BYTES = 320; M.KINDS = ['', 'Tool', 'Seed', 'Crop', 'Goods'];
    M.DEFAULT = {
        title: 'Moonlight Holler DS', gold: 250, minutes: 42,
        items: [
            { name: 'HOE', sell: 0, stack: 1, col: rgb(20, 14, 6) }, { name: 'WATER CAN', sell: 0, stack: 1, col: rgb(6, 14, 28) },
            { name: 'TURNIP SEED', sell: 10, stack: 99, col: rgb(26, 26, 26) }, { name: 'PUMPKIN SEED', sell: 25, stack: 99, col: rgb(28, 20, 4) }, { name: 'CARROT SEED', sell: 15, stack: 99, col: rgb(28, 14, 4) },
            { name: 'TURNIP', sell: 35, stack: 99, col: rgb(28, 24, 28) }, { name: 'PUMPKIN', sell: 90, stack: 99, col: rgb(31, 17, 2) }, { name: 'CARROT', sell: 50, stack: 99, col: rgb(31, 12, 2) },
            { name: 'EGG', sell: 20, stack: 99, col: rgb(30, 29, 24) }, { name: 'HAY', sell: 5, stack: 99, col: rgb(26, 24, 8) }, { name: 'WILDFLOWER', sell: 12, stack: 99, col: rgb(28, 10, 24) }
        ].concat([]),
        crops: [{ name: 'TURNIP', days: 4, yield: 1, col: rgb(24, 20, 26) }, { name: 'PUMPKIN', days: 8, yield: 1, col: rgb(30, 16, 2) }, { name: 'CARROT', days: 5, yield: 2, col: rgb(30, 12, 2) }],
        start: [[1, 1], [2, 1], [3, 12], [4, 4], [5, 6], [0, 0], [0, 0], [0, 0]]
    };
    /* the engine has 11 real items (ids 1..11); the block carries 12 rows like the C table's size, the last one unused */
    M.NITEMS = 11;
    const up = (s, n) => String(s == null ? '' : s).toUpperCase().replace(/[^A-Z0-9 .'!?&-]/g, '').slice(0, n);
    M.clone = () => JSON.parse(JSON.stringify(M.DEFAULT));
    M.fix = d => {
        const o = M.clone(); if (!d) return o;
        o.gold = Math.max(0, Math.min(65535, Math.round(+d.gold >= 0 ? +d.gold : o.gold))); o.minutes = Math.max(8, Math.min(255, Math.round(+d.minutes || o.minutes)));
        o.items = o.items.map((it, i) => { const s = (d.items || [])[i] || {}; return { name: up(s.name || it.name, 11) || it.name, sell: Math.max(0, Math.min(65535, Math.round(+s.sell >= 0 ? +s.sell : it.sell))), stack: Math.max(1, Math.min(99, Math.round(+s.stack || it.stack))), col: s.col == null ? it.col : s.col & 0x7fff }; });
        o.crops = o.crops.map((c, i) => { const s = (d.crops || [])[i] || {}; return { name: up(s.name || c.name, 9) || c.name, days: Math.max(1, Math.min(30, Math.round(+s.days || c.days))), yield: Math.max(1, Math.min(9, Math.round(+s.yield || c.yield))), col: s.col == null ? c.col : s.col & 0x7fff }; });
        o.start = o.start.map((r, i) => { const s = (d.start || [])[i] || r, id = Math.max(0, Math.min(M.NITEMS, Math.round(+s[0] || 0))); return [id, id ? Math.max(1, Math.min(99, Math.round(+s[1] || 1))) : 0]; });
        o.title = d.title || o.title; return o;
    };
    M.build = P => {
        const d = M.fix(P && P.moonlight), b = new Uint8Array(M.BYTES), dv = new DataView(b.buffer);
        b[0] = 1; b[1] = M.NITEMS; b[2] = 3; b[3] = d.minutes; dv.setUint16(4, d.gold, true);
        d.items.forEach((it, i) => { const o = 16 + i * 20; for (let k = 0; k < it.name.length; k++) b[o + k] = it.name.charCodeAt(k); dv.setUint16(o + 12, it.sell, true); b[o + 14] = it.stack; dv.setUint16(o + 16, it.col, true); });
        d.crops.forEach((c, i) => { const o = 16 + 240 + i * 16; for (let k = 0; k < c.name.length; k++) b[o + k] = c.name.charCodeAt(k); b[o + 10] = c.days; b[o + 11] = c.yield; dv.setUint16(o + 12, c.col, true); });
        d.start.forEach((r, i) => { b[16 + 240 + 48 + i * 2] = r[0]; b[16 + 240 + 48 + i * 2 + 1] = r[1]; });
        const off = 48, blk = new Uint8Array((off + M.BYTES + 15) & ~15), v = new DataView(blk.buffer);
        blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(12, blk.length, true); v.setUint32(16, 1, true);
        blk.set([...'MHDT'].map(c => c.charCodeAt(0)), 20); v.setUint32(24, off, true); v.setUint32(28, M.BYTES, true); blk.set(b, off);
        return { block: blk, warnings: d.items.filter(i => !i.name).length ? ['an item has no name'] : [], stats: { items: M.NITEMS, crops: 3, bytes: M.BYTES } };
    };
    M.parse = blk => {
        const v = new DataView(blk.buffer, blk.byteOffset, blk.byteLength); if (String.fromCharCode(...blk.subarray(0, 8)) !== 'NRGDATA1') return null;
        const off = v.getUint32(24, true), b = blk.subarray(off, off + M.BYTES), dv = new DataView(b.buffer, b.byteOffset, b.byteLength), txt = (o, n) => { let s = ''; for (let k = 0; k < n && b[o + k]; k++) s += String.fromCharCode(b[o + k]); return s; };
        const d = M.clone(); d.minutes = b[3]; d.gold = dv.getUint16(4, true);
        d.items = d.items.map((it, i) => { const o = 16 + i * 20; return { name: txt(o, 12), sell: dv.getUint16(o + 12, true), stack: b[o + 14], col: dv.getUint16(o + 16, true) & 0x7fff }; });
        d.crops = d.crops.map((c, i) => { const o = 16 + 240 + i * 16; return { name: txt(o, 10), days: b[o + 10], yield: b[o + 11], col: dv.getUint16(o + 12, true) & 0x7fff }; });
        d.start = d.start.map((r, i) => [b[16 + 240 + 48 + i * 2], b[16 + 240 + 48 + i * 2 + 1]]); return d;
    };
    if (node) module.exports = M; else root.NRMoonlight = M;
})(typeof window !== 'undefined' ? window : globalThis);
