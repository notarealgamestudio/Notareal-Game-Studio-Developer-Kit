/* nrbracelet.js - data for the DS "Friendship Bracelets" ROM (engine/bracelet).
 *
 * The game is data: beads / letters / charms / stones (colour, kind, price, style tags), styles, ready-made
 * 12-bead patterns, customers (two favourite styles, favourite colour, budget), story chapters with earning goals,
 * and endings. Everything here is editable: P.bracelet.data holds it, kit/nrbracelet.js writes it, engine/bracelet reads it.
 *
 *   B.seed(P)  -> the starter data (48 beads, 30 patterns, 24 customers, 8 chapters, 8 endings); when the project has
 *                 a Friendship Town (P.bracelet.life) the bench uses its parts, people and story instead of the seed
 *   B.data(P)  -> P.bracelet.data when the project has its own, else the seeded data
 *   B.build(P) -> { block, warnings, stats } with one BRDT section in an NRGDATA1 block
 *
 * Limits come from the engine (source/main.c): stock[64] beads, u8 counts, 12 beads per bracelet.
 */
(function (root) {
    'use strict';
    const node = typeof module !== 'undefined' && typeof require !== 'undefined', LD = node ? require('./nrlife_data.js') : root.NRLifeData, LE = root.NRLifeEdit || (node ? require('./nrlifeedit.js') : null), B = {};
    const rgb15 = c => (c[0] >> 3) | (c[1] >> 3) << 5 | (c[2] >> 3) << 10, up = (s, n) => String(s).toUpperCase().replace(/[^A-Z0-9 .'$!?-]/g, '').slice(0, n);
    const dist = (a, b) => (a[0] - b[0]) ** 2 + (a[1] - b[1]) ** 2 + (a[2] - b[2]) ** 2;

    B.NB = 12;                                            // beads per bracelet
    B.LIMITS = { beads: 64, patterns: 30, customers: 24, chapters: 8, endings: 16 };   // engine/bracelet: stock[64], u8 counts
    B.KINDS = ['bead', 'letter', 'charm', 'stone'];

    /* the beads the DS game ships with, picked from the life sim's components */
    B.pick = (world, seed) => {
        const cs = world.comps, beads = [], seen = new Set(), add = c => { if (c && !seen.has(c.id) && beads.length < 48) { seen.add(c.id); beads.push(c); } };
        const byKind = k => cs.filter(c => c.kind === k && c.tier <= 1);
        const cols = []; for (const c of byKind('bead')) { const key = c.rgb.join(','); if (!cols.includes(key) && (c.id.startsWith('plastic') || c.id.startsWith('glass'))) { cols.push(key); add(c); } if (cols.length >= 20) break; }
        for (const c of byKind('letter').filter(c => 'MAYBFLOVEST'.includes(c.letter)).slice(0, 8)) add(c);
        byKind('charm').slice(0, 8).forEach(add); byKind('stone').slice(0, 12).forEach(add);
        return beads;
    };

    /* the starter data, in the same shape the editor writes: plain names, colours, prices in dollars */
    B.seed = P => {
        const cfg = (P && P.bracelet && P.bracelet.cfg) || {}, seed = cfg.seed || 7, life = P && P.bracelet && P.bracelet.life;
        /* the bench is the same town: names, parts, patterns and chapters come from Friendship Town when it exists */
        const res = life && LE ? LE.resolve(life, seed) : null, world = res ? res.world : LD.build(seed), STY = LD.STYLES;
        const beads = B.pick(world, 7).map(c => ({
            n: up(c.n.replace('Plastic bead', 'PLASTIC').replace('Alphabet bead', 'LETTER'), 13),
            rgb: c.rgb.slice(0, 3), kind: B.KINDS.includes(c.kind) ? c.kind : 'bead',
            v: Math.min(2.55, Math.max(0.03, +(c.v || 0.2))), st: (c.st || []).slice(0, 6), letter: c.letter || ''
        }));
        const nearest = rgb => { let bi = 0, bd = 1e9; beads.forEach((b, i) => { if (b.kind !== 'bead') return; const d = dist(b.rgb, rgb); if (d < bd) { bd = d; bi = i; } }); return bi; };
        const patterns = [], seenP = new Set();
        for (const p of world.patterns) {
            const key = p.struct + p.palette; if (seenP.has(key) || patterns.length >= B.LIMITS.patterns) continue;
            seenP.add(key); const pal = LD.PALETTES[p.palette], seq = LD.STRUCT[p.struct](B.NB, pal.length);
            patterns.push({ n: up(p.n, 13), seq: seq.map(i => nearest(LD.COLORS[pal[i % pal.length]] || [200, 200, 200])) });
        }
        const customers = world.npcs.filter(n => n.styles && n.styles.length).slice(0, B.LIMITS.customers).map(n => {
            const col = LD.COLORS[(n.colors || [])[0]] || [200, 200, 200];
            const s0 = Math.max(0, STY.indexOf(n.styles[0])), s1 = n.styles.length > 1 ? Math.max(0, STY.indexOf(n.styles[1])) : s0;
            return { n: up(n.n, 13), s0, s1, col: nearest(col), budget: Math.min(255, 12 + Math.round(((n.age || '').includes('adult') ? 1 : .7) * 18 + (n.career || '').length % 9 * 3)) };
        });
        const goals = [0, 15, 40, 120, 300, 600, 1000, 1600];
        const chapters = (res ? res.life.chapters : LD.CHAPTERS).slice(0, B.LIMITS.chapters).map((c, i) => ({ n: up(c.n, 23), goal: goals[i] == null ? 0 : goals[i] }));
        return { beads, patterns, customers, chapters, endings: (res ? res.life.endings : LD.ENDINGS).slice(0, B.LIMITS.endings).map(e => ({ n: up(e.n, 19) })) };
    };
    B.data = P => (P && P.bracelet && P.bracelet.data) || B.seed(P);

    B.build = P => {
        const cfg = (P && P.bracelet && P.bracelet.cfg) || (P && P.arcade && P.arcade.cfg) || {}, D = B.data(P), warn = [], STY = LD.STYLES;
        const beads = (D.beads || []).slice(0, B.LIMITS.beads);
        if ((D.beads || []).length > B.LIMITS.beads) warn.push('Only ' + B.LIMITS.beads + ' beads fit the DS game (the engine keeps 64 in stock); the rest were left out.');
        const pats = (D.patterns || []).slice(0, B.LIMITS.patterns);
        if ((D.patterns || []).length > B.LIMITS.patterns) warn.push('Only ' + B.LIMITS.patterns + ' patterns fit the DS game.');
        const custs = (D.customers || []).slice(0, B.LIMITS.customers);
        if ((D.customers || []).length > B.LIMITS.customers) warn.push('Only ' + B.LIMITS.customers + ' customers fit the DS game.');
        const chap = (D.chapters || []).slice(0, B.LIMITS.chapters);
        if ((D.chapters || []).length > B.LIMITS.chapters) warn.push('Only ' + B.LIMITS.chapters + ' chapters fit the DS game.');
        const ends = (D.endings || []).slice(0, B.LIMITS.endings);
        if (!beads.length) throw new Error('The bracelet game needs at least one bead.');
        if (!custs.length) throw new Error('The bracelet game needs at least one customer.');
        /* the engine stores a chapter goal in cents in 16 bits: anything over $655.35 cannot be stored */
        const goals = chap.map(c => { const g = Math.round(+(c.goal || 0) * 100); if (g > 65535) warn.push('Chapter "' + c.n + '" goal $' + c.goal + ' is over $655.35, the most the DS game can store; it was clamped.'); return Math.max(0, Math.min(65535, g)); });
        const size = 50 + STY.length * 10 + beads.length * 24 + pats.length * (14 + B.NB) + custs.length * 20 + chap.length * 26 + ends.length * 20;
        const b = new Uint8Array(size), dv = new DataView(b.buffer); let o = 0;
        const u8 = v => { b[o++] = v & 255; }, u16 = v => { dv.setUint16(o, v & 0xffff, true); o += 2; }, u32 = v => { dv.setUint32(o, v >>> 0, true); o += 4; }, str = (s, n) => { for (let i = 0; i < n; i++) u8(i < s.length ? s.charCodeAt(i) : 0); };
        const money = Math.max(0, Math.min(655.35, +(cfg.startMoney == null ? 60 : cfg.startMoney) || 0)), days = Math.max(1, Math.min(255, Math.round(+(cfg.days == null ? 28 : cfg.days) || 28)));
        u8(beads.length); u8(STY.length); u8(pats.length); u8(custs.length); u8(chap.length); u8(ends.length); u16(Math.round(money * 100)); u8(days); u8(B.NB);
        str(up(cfg.title || 'Friendship Bracelets', 31), 32); u32(0); u32(0);
        if (o !== 50) throw new Error('header ' + o);
        for (const s of STY) str(up(s, 9), 10);
        for (const c of beads) {
            const kind = B.KINDS.indexOf(c.kind) < 0 ? 0 : B.KINDS.indexOf(c.kind);
            str(up(c.n, 13), 14); u16(rgb15(c.rgb || [200, 200, 200]));
            u8(kind); u8(Math.min(255, Math.max(3, Math.round((+c.v || 0.2) * 100))));
            u32((c.st || []).reduce((m, s) => { const i = STY.indexOf(s); return i < 0 ? m : m | 1 << i; }, 0));
            u8(c.letter ? c.letter.toUpperCase().charCodeAt(0) : 0); u8(0);
        }
        for (const p of pats) {
            const seq = (p.seq || []).slice(0, B.NB);
            if (seq.length !== B.NB) warn.push('Pattern "' + p.n + '" needs ' + B.NB + ' beads; it was padded with the first bead.');
            str(up(p.n, 13), 14);
            for (let i = 0; i < B.NB; i++) { const v = seq[i] | 0; u8(v >= 0 && v < beads.length ? v : 0); }
        }
        for (const c of custs) { str(up(c.n, 13), 14); u8(Math.max(0, Math.min(255, c.s0 | 0))); u8(Math.max(0, Math.min(255, c.s1 | 0))); u8(Math.max(0, Math.min(255, c.col | 0))); u8(Math.max(0, Math.min(255, c.budget | 0))); u16(0); }
        chap.forEach((c, i) => { str(up(c.n, 23), 24); u16(goals[i]); });
        for (const e of ends) str(up(e.n, 19), 20);
        if (o > size) throw new Error('size ' + o + ' > ' + size);
        const hdr = 20 + 12, off = (hdr + 15) & ~15, blk = new Uint8Array((off + size + 15) & ~15), v = new DataView(blk.buffer);
        blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(12, blk.length, true); v.setUint32(16, 1, true); blk.set([...'BRDT'].map(c => c.charCodeAt(0)), 20); v.setUint32(24, off, true); v.setUint32(28, size, true); blk.set(b, off);
        return { block: blk, warnings: warn, stats: { beads: beads.length, patterns: pats.length, customers: custs.length, chapters: chap.length, bytes: size } };
    };
    if (node) module.exports = B; else root.NRBracelet = B;
})(typeof window !== 'undefined' ? window : globalThis);
