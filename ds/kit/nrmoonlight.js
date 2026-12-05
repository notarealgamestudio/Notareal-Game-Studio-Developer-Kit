/* nrmoonlight.js - the editor-facing half of MOONLIGHT HOLLER DS (engine/moonlight3d): items, crops, clock speed and the starting bag.
 * M.DEFAULT mirrors the tables at the top of engine/moonlight3d/source/mh_core.h; M.build(P) packs them into an MHDT section of an NRGDATA1 block
 * (layout documented above mh_apply in mh_core.h); M.parse reads one back (tests check the round trip). */
(function (root) {
    'use strict';
    const node = typeof module !== 'undefined' && typeof require !== 'undefined', M = {};
    const rgb = (r, g, b) => (r & 31) | ((g & 31) << 5) | ((b & 31) << 10);
    M.rgb = rgb; M.BASE = 320; M.QBASE = 832; M.BYTES = 1152; M.NNPC = 4; M.NQUEST = 4; M.LINE = 36; M.KINDS = ['', 'Tool', 'Seed', 'Crop', 'Goods'];
    M.DEFAULT = {
        title: 'Moonlight Holler DS', gold: 250, minutes: 42, debt: 2000, deadline: 28,
        items: [
            { name: 'HOE', sell: 0, stack: 1, col: rgb(20, 14, 6), buy: 0 }, { name: 'WATER CAN', sell: 0, stack: 1, col: rgb(6, 14, 28), buy: 0 },
            { name: 'TURNIP SEED', sell: 10, stack: 99, col: rgb(26, 26, 26), buy: 20 }, { name: 'PUMPKIN SEED', sell: 25, stack: 99, col: rgb(28, 20, 4), buy: 50 }, { name: 'CARROT SEED', sell: 15, stack: 99, col: rgb(28, 14, 4), buy: 30 },
            { name: 'TURNIP', sell: 35, stack: 99, col: rgb(28, 24, 28), buy: 0 }, { name: 'PUMPKIN', sell: 90, stack: 99, col: rgb(31, 17, 2), buy: 0 }, { name: 'CARROT', sell: 50, stack: 99, col: rgb(31, 12, 2), buy: 0 },
            { name: 'EGG', sell: 20, stack: 99, col: rgb(30, 29, 24), buy: 0 }, { name: 'HAY', sell: 5, stack: 99, col: rgb(26, 24, 8), buy: 8 }, { name: 'WILDFLOWER', sell: 12, stack: 99, col: rgb(28, 10, 24), buy: 0 }
        ].concat([]),
        crops: [{ name: 'TURNIP', days: 4, yield: 1, col: rgb(24, 20, 26) }, { name: 'PUMPKIN', days: 8, yield: 1, col: rgb(30, 16, 2) }, { name: 'CARROT', days: 5, yield: 2, col: rgb(30, 12, 2) }],
        start: [[1, 1], [2, 1], [3, 12], [4, 4], [5, 6], [0, 0], [0, 0], [0, 0]],
        npcs: [
            { name: 'REBECCA', shirt: 0x7c1f, pants: 0x4a52, x: -4, z: 9, lines: ['HI STEVE. THE TURNIPS LOOK GOOD.', 'WATER DAILY OR THEY WILL NOT GROW.', 'I WILL BRING LUNCH OUT LATER.'] },
            { name: 'AUSTIN', shirt: 0x2a60, pants: 0x4210, x: 6, z: 10, lines: ['NICE FARM. THE PIGS LOVE IT HERE.', 'SELL PUMPKINS, THEY PAY THE MOST.', 'COME BY THE ROAD ANY TIME.'] },
            { name: 'JOE', shirt: 0x5294, pants: 0x2d6b, x: 14, z: -6, lines: ['HEY NEIGHBOR. QUIET MORNING.', 'THE BIN PAYS OUT WHEN THE DAY ENDS.', "DON'T STAY UP TOO LATE."] },
            { name: '', shirt: 0, pants: 0, x: 0, z: 0, lines: ['', '', ''] }
        ],
        quests: [
            { giver: 0, item: 6, count: 3, reward: 120, ask: 'CAN YOU BRING ME 3 TURNIPS?', thanks: 'THANK YOU! THESE ARE PERFECT.' },
            { giver: 1, item: 7, count: 2, reward: 250, ask: 'I NEED 2 PUMPKINS FOR A PIE.', thanks: 'GREAT PUMPKINS. HERE IS YOUR PAY.' },
            { giver: 2, item: 11, count: 3, reward: 80, ask: 'GOT 3 WILDFLOWERS? I WANT A BUNCH.', thanks: 'THEY SMELL GREAT. TAKE THIS.' },
            { giver: 255, item: 0, count: 0, reward: 0, ask: '', thanks: '' }
        ]
    };
    /* the engine has 11 real items (ids 1..11); the block carries 12 rows like the C table's size, the last one unused */
    M.NITEMS = 11;
    const up = (s, n) => String(s == null ? '' : s).toUpperCase().replace(/[^A-Z0-9 .'!?&-]/g, '').slice(0, n);
    M.clone = () => JSON.parse(JSON.stringify(M.DEFAULT));
    M.fix = d => {
        const o = M.clone(); if (!d) return o;
        o.gold = Math.max(0, Math.min(65535, Math.round(+d.gold >= 0 ? +d.gold : o.gold))); o.minutes = Math.max(8, Math.min(255, Math.round(+d.minutes || o.minutes))); o.debt = Math.max(0, Math.min(65535, Math.round(+d.debt >= 0 ? +d.debt : o.debt))); o.deadline = Math.max(7, Math.min(255, Math.round(+d.deadline || o.deadline)));
        o.items = o.items.map((it, i) => { const s = (d.items || [])[i] || {}; return { name: up(s.name || it.name, 12) || it.name, sell: Math.max(0, Math.min(65535, Math.round(+s.sell >= 0 ? +s.sell : it.sell))), stack: Math.max(1, Math.min(99, Math.round(+s.stack || it.stack))), buy: Math.max(0, Math.min(65535, Math.round(+s.buy >= 0 ? +s.buy : it.buy))), col: s.col == null ? it.col : s.col & 0x7fff }; });
        o.crops = o.crops.map((c, i) => { const s = (d.crops || [])[i] || {}; return { name: up(s.name || c.name, 9) || c.name, days: Math.max(1, Math.min(30, Math.round(+s.days || c.days))), yield: Math.max(1, Math.min(9, Math.round(+s.yield || c.yield))), col: s.col == null ? c.col : s.col & 0x7fff }; });
        o.start = o.start.map((r, i) => { const s = (d.start || [])[i] || r, id = Math.max(0, Math.min(M.NITEMS, Math.round(+s[0] || 0))); return [id, id ? Math.max(1, Math.min(99, Math.round(+s[1] || 1))) : 0]; });
        o.npcs = o.npcs.map((n, i) => { const s = (d.npcs || [])[i] || n, ls = s.lines || n.lines; return { name: up(s.name == null ? n.name : s.name, 12), shirt: (+s.shirt || 0) & 0x7fff, pants: (+s.pants || 0) & 0x7fff, x: Math.max(-26, Math.min(26, Math.round(+s.x || 0))), z: Math.max(-18, Math.min(18, Math.round(+s.z || 0))), lines: [0, 1, 2].map(k => up(ls[k] == null ? n.lines[k] : ls[k], 36)) }; });
        o.quests = o.quests.map((q, i) => { const s = (d.quests || [])[i] || q, g = s.giver == null ? q.giver : +s.giver; return { giver: g >= 0 && g < M.NNPC ? Math.round(g) : 255, item: Math.max(0, Math.min(M.NITEMS, Math.round(+s.item || 0))), count: Math.max(0, Math.min(99, Math.round(+s.count || 0))), reward: Math.max(0, Math.min(65535, Math.round(+s.reward || 0))), ask: up(s.ask == null ? q.ask : s.ask, 36), thanks: up(s.thanks == null ? q.thanks : s.thanks, 36) }; });
        o.title = d.title || o.title; return o;
    };
    M.build = P => {
        const d = M.fix(P && P.moonlight), b = new Uint8Array(M.BYTES), dv = new DataView(b.buffer);
        b[0] = 1; b[1] = M.NITEMS; b[2] = 3; b[3] = d.minutes; dv.setUint16(4, d.gold, true); dv.setUint16(6, d.debt, true); b[8] = d.deadline; b[9] = 1;
        d.items.forEach((it, i) => { const o = 16 + i * 20; for (let k = 0; k < it.name.length; k++) b[o + k] = it.name.charCodeAt(k); dv.setUint16(o + 12, it.sell, true); b[o + 14] = it.stack; dv.setUint16(o + 16, it.col, true); dv.setUint16(o + 18, it.buy, true); });
        d.crops.forEach((c, i) => { const o = 16 + 240 + i * 16; for (let k = 0; k < c.name.length; k++) b[o + k] = c.name.charCodeAt(k); b[o + 10] = c.days; b[o + 11] = c.yield; dv.setUint16(o + 12, c.col, true); });
        d.start.forEach((r, i) => { b[16 + 240 + 48 + i * 2] = r[0]; b[16 + 240 + 48 + i * 2 + 1] = r[1]; });
        d.npcs.forEach((n, i) => { const o = M.BASE + i * 128; for (let k = 0; k < n.name.length; k++) b[o + k] = n.name.charCodeAt(k); dv.setUint16(o + 12, n.shirt, true); dv.setUint16(o + 14, n.pants, true); dv.setInt8(o + 16, n.x); dv.setInt8(o + 17, n.z);
            n.lines.forEach((ln, k) => { for (let j = 0; j < ln.length; j++) b[o + 20 + k * 36 + j] = ln.charCodeAt(j); }); });
        d.quests.forEach((q, i) => { const o = M.QBASE + i * 80; b[o] = q.giver; b[o + 1] = q.item; b[o + 2] = q.count; dv.setUint16(o + 4, q.reward, true);
            for (let j = 0; j < q.ask.length; j++) b[o + 8 + j] = q.ask.charCodeAt(j); for (let j = 0; j < q.thanks.length; j++) b[o + 44 + j] = q.thanks.charCodeAt(j); });
        const off = 48, blk = new Uint8Array((off + M.BYTES + 15) & ~15), v = new DataView(blk.buffer);
        blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(12, blk.length, true); v.setUint32(16, 1, true);
        blk.set([...'MHDT'].map(c => c.charCodeAt(0)), 20); v.setUint32(24, off, true); v.setUint32(28, M.BYTES, true); blk.set(b, off);
        return { block: blk, warnings: d.items.filter(i => !i.name).length ? ['an item has no name'] : [], stats: { items: M.NITEMS, crops: 3, bytes: M.BYTES } };
    };
    M.parse = blk => {
        const v = new DataView(blk.buffer, blk.byteOffset, blk.byteLength); if (String.fromCharCode(...blk.subarray(0, 8)) !== 'NRGDATA1') return null;
        const off = v.getUint32(24, true), size = v.getUint32(28, true), b = blk.subarray(off, off + Math.min(M.BYTES, size)), dv = new DataView(b.buffer, b.byteOffset, b.byteLength), txt = (o, n) => { let s = ''; for (let k = 0; k < n && b[o + k]; k++) s += String.fromCharCode(b[o + k]); return s; };
        const d = M.clone(); d.minutes = b[3]; d.gold = dv.getUint16(4, true); if (b[9] === 1) { d.debt = dv.getUint16(6, true); d.deadline = b[8]; }
        d.items = d.items.map((it, i) => { const o = 16 + i * 20; return { name: txt(o, 12), sell: dv.getUint16(o + 12, true), stack: b[o + 14], col: dv.getUint16(o + 16, true) & 0x7fff, buy: dv.getUint16(o + 18, true) }; });
        d.crops = d.crops.map((c, i) => { const o = 16 + 240 + i * 16; return { name: txt(o, 10), days: b[o + 10], yield: b[o + 11], col: dv.getUint16(o + 12, true) & 0x7fff }; });
        d.start = d.start.map((r, i) => [b[16 + 240 + 48 + i * 2], b[16 + 240 + 48 + i * 2 + 1]]);
        if (b.length >= M.QBASE) d.npcs = d.npcs.map((n, i) => { const o = M.BASE + i * 128; return { name: txt(o, 12), shirt: dv.getUint16(o + 12, true) & 0x7fff, pants: dv.getUint16(o + 14, true) & 0x7fff, x: dv.getInt8(o + 16), z: dv.getInt8(o + 17), lines: [0, 1, 2].map(k => txt(o + 20 + k * 36, 36)) }; });
        if (b.length >= M.BYTES) d.quests = d.quests.map((q, i) => { const o = M.QBASE + i * 80; return { giver: b[o], item: b[o + 1], count: b[o + 2], reward: dv.getUint16(o + 4, true), ask: txt(o + 8, 36), thanks: txt(o + 44, 36) }; });
        return d;
    };
    if (node) module.exports = M; else root.NRMoonlight = M;
})(typeof window !== 'undefined' ? window : globalThis);
