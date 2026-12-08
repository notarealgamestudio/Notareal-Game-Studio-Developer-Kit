/* nrmaker.js - Somari Maker (maker2d) levels made in the studio (WP-2.4).
   A level is exactly the engine's `Slot`: header used,theme,cleared,style,len,scroll,pad[2], u16 timer, char name[14], then t[12][240] and o[12][240] (row-major).
   M.toNrl / M.fromNrl read and write the same 5784 bytes the in-ROM editor exports as <rom>_lvN.nrl, so a level moves both ways.
   M.section writes the 'MKLV' NRGDATA1 section the engine reads at boot: u8 ver=1, u8 n, then per level the 24-byte Slot header, u16 tsize, u16 osize, RLE(t) RLE(o)
   (RLE = pairs of count 1..255, value; only the first `len` columns of each row are stored). tests/test_maker.js proves the layout against the C struct with gcc. */
(function (root) {
    'use strict';
    const M = {}, node = typeof module !== 'undefined' && typeof require !== 'undefined';
    M.LW = 240; M.LH = 12; M.NSLOT = 8; M.SLOT_BYTES = 24 + 2 * 240 * 12; M.MINLEN = 30;
    M.THEMES = ['MEADOW', 'CAVERN', 'SKY', 'FORT', 'HAUNT', 'WATER']; M.STYLES = ['8-BIT', 'CLASSIC', 'SMOOTH', 'HD'];
    M.TILES = ['AIR', 'GROUND', 'BRICK', 'HARD', 'QCOIN', 'QGROW', 'QSHOOT', 'QSTAR', 'SPIKE', 'SPRING', 'COIN', 'GOAL', 'START', 'ONEWAY', 'USED', 'HIDDEN', 'NOTE', 'PIPE', 'CONVL', 'CONVR', 'CHECK', 'BURNER', 'FIREBAR', 'SLOPER', 'SLOPEL', 'LOOP', 'BOOSTR', 'BOOSTL', 'KEY', 'DOOR', 'WARP', 'LIFT', 'FALL'];
    M.TILE_HELP = { AIR: 'erase', GROUND: 'solid ground', BRICK: 'breakable brick', HARD: 'hard block', QCOIN: '? block: coin', QGROW: '? block: grow', QSHOOT: '? block: shooter', QSTAR: '? block: star', SPIKE: 'spikes', SPRING: 'spring', COIN: 'coin', GOAL: 'goal flag', START: 'start (needed once)', ONEWAY: 'stand-on ledge', HIDDEN: 'hidden block', NOTE: 'bounce note', PIPE: 'pipe', CONVL: 'conveyor left', CONVR: 'conveyor right', CHECK: 'checkpoint', BURNER: 'flame burner', FIREBAR: 'fire bar', SLOPER: 'slope up right', SLOPEL: 'slope up left', LOOP: 'loop (4x4)', BOOSTR: 'boost right', BOOSTL: 'boost left', KEY: 'key', DOOR: 'locked door', WARP: 'warp pipe (pairs)', LIFT: 'moving lift', FALL: 'falling platform' };
    M.OBJECTS = ['NONE', 'WALK', 'SHELL', 'FLY', 'SPIKER', 'BHOP', 'BTHR', 'BCHG', 'BFLM']; M.O_WING = 64; M.O_LOOPMARK = 128;
    const tid = n => M.TILES.indexOf(n);
    M.blank = (theme) => { const t = [], o = []; for (let r = 0; r < M.LH; r++) { t.push(new Array(M.LW).fill(0)); o.push(new Array(M.LW).fill(0)); } const L = { name: 'LEVEL', theme: theme || 0, style: 1, len: 100, scroll: 0, timer: 280, t, o }; for (let c = 0; c < L.len; c++) { L.t[10][c] = 1; L.t[11][c] = 1; } L.t[9][3] = tid('START'); L.t[9][L.len - 6] = tid('GOAL'); return L; };
    M.ensure = P => { if (!P.maker) P.maker = { levels: [M.blank(0)] }; return P.maker; };
    M.validate = L => {
        const w = [], e = []; if (!L) return { errors: ['no level'], warnings: [] };
        if (!(L.len >= M.MINLEN && L.len <= M.LW)) e.push('length must be ' + M.MINLEN + ' to ' + M.LW + ' tiles (is ' + L.len + ')');
        if (!(L.theme >= 0 && L.theme < M.THEMES.length)) e.push('unknown world type'); if (!(L.style >= 0 && L.style < M.STYLES.length)) e.push('unknown art style');
        let st = 0, goal = 0, lid = 0, warp = 0, key = 0, door = 0;
        for (let r = 0; r < M.LH; r++) for (let c = 0; c < Math.min(L.len, M.LW); c++) { const v = L.t[r][c]; if (v === tid('START')) st++; if (v === tid('GOAL')) goal++; if (v === tid('WARP')) warp++; if (v === tid('KEY')) key++; if (v === tid('DOOR')) door++; if (v >= M.TILES.length) e.push('unknown tile ' + v + ' at ' + c + ',' + r); }
        if (st !== 1) e.push(st ? 'more than one start tile' : 'no start tile (the player has nowhere to begin)'); if (!goal) e.push('no goal flag, so the level cannot be finished');
        if (warp % 2) w.push('warp pipes come in pairs; one is left over'); if (door && !key) w.push('there is a locked door but no key'); if (L.name.length > 13) e.push('name is longer than 13 letters');
        return { errors: e, warnings: w };
    };
    const put16 = (a, v) => { a.push(v & 255, (v >> 8) & 255); };
    const nameBytes = s => { const b = new Array(14).fill(0); for (let i = 0; i < Math.min(13, s.length); i++) b[i] = s.charCodeAt(i) & 127; return b; };
    const header = L => { const a = [1, L.theme, 0, L.style, L.len, L.scroll || 0, 0, 0]; put16(a, L.timer || 0); return a.concat(nameBytes(L.name || '')); };
    M.toNrl = L => { const a = header(L); for (const g of [L.t, L.o]) for (let r = 0; r < M.LH; r++) for (let c = 0; c < M.LW; c++) a.push(c < L.len ? g[r][c] & 255 : 0); return Uint8Array.from(a); };
    M.fromNrl = b => {
        if (!b || b.length < M.SLOT_BYTES) throw new Error('not a level file (needs ' + M.SLOT_BYTES + ' bytes)'); const L = { name: '', theme: b[1], style: b[3], len: b[4], scroll: b[5], timer: b[8] | (b[9] << 8), t: [], o: [] };
        for (let i = 10; i < 24 && b[i]; i++) L.name += String.fromCharCode(b[i]); let p = 24;
        for (const g of [L.t, L.o]) for (let r = 0; r < M.LH; r++) { const row = []; for (let c = 0; c < M.LW; c++) row.push(b[p++]); g.push(row); }
        const v = M.validate(L); if (v.errors.length) throw new Error('level file is not usable: ' + v.errors[0]); return L;
    };
    const rle = bytes => { const a = []; for (let i = 0; i < bytes.length;) { let n = 1; while (n < 255 && i + n < bytes.length && bytes[i + n] === bytes[i]) n++; a.push(n, bytes[i]); i += n; } return a; };
    const unrle = (b, p, size, out, want) => { let q = 0; for (let i = 0; i < size; i += 2) { const n = b[p + i], v = b[p + i + 1]; if (!n) throw new Error('bad run'); for (let k = 0; k < n; k++) { if (q >= want) throw new Error('run too long'); out[q++] = v; } } if (q !== want) throw new Error('level data is the wrong size'); };
    M.section = levels => {
        if (!levels.length || levels.length > M.NSLOT) throw new Error('a game carries 1 to ' + M.NSLOT + ' levels'); const a = [1, levels.length];
        levels.forEach((L, i) => { const v = M.validate(L); if (v.errors.length) throw new Error('level ' + (i + 1) + ' (' + L.name + '): ' + v.errors[0]); const flat = g => { const f = []; for (let r = 0; r < M.LH; r++) for (let c = 0; c < L.len; c++) f.push(g[r][c] & 255); return f; }, rt = rle(flat(L.t)), ro = rle(flat(L.o)); a.push(...header(L)); put16(a, rt.length); put16(a, ro.length); a.push(...rt, ...ro); });
        return Uint8Array.from(a);
    };
    M.parseSection = b => {
        if (b[0] !== 1) throw new Error('unknown MKLV version'); const out = []; let p = 2;
        for (let i = 0; i < b[1]; i++) { const L = { name: '', theme: b[p + 1], style: b[p + 3], len: b[p + 4], scroll: b[p + 5], timer: b[p + 8] | (b[p + 9] << 8), t: [], o: [] }; for (let k = 10; k < 24 && b[p + k]; k++) L.name += String.fromCharCode(b[p + k]); const ts = b[p + 24] | (b[p + 25] << 8), os = b[p + 26] | (b[p + 27] << 8); p += 28;
            const ft = new Uint8Array(L.len * M.LH), fo = new Uint8Array(L.len * M.LH); unrle(b, p, ts, ft, ft.length); p += ts; unrle(b, p, os, fo, fo.length); p += os;
            for (let r = 0; r < M.LH; r++) { const tr = new Array(M.LW).fill(0), orr = new Array(M.LW).fill(0); for (let c = 0; c < L.len; c++) { tr[c] = ft[r * L.len + c]; orr[c] = fo[r * L.len + c]; } L.t.push(tr); L.o.push(orr); } out.push(L); }
        return out;
    };
    /* the single reachability rule the engine's own generator keeps: gaps <= 4 tiles, steps <= 2 tiles; flags what a player cannot cross */
    M.playable = L => {
        const top = c => { for (let r = 0; r < M.LH; r++) { const v = L.t[r][c]; if (v && v !== tid('COIN') && v !== tid('START') && v !== tid('GOAL') && v !== tid('CHECK') && v !== tid('KEY')) return r; } return M.LH; }, bad = []; let gap = 0;
        for (let c = 1; c < L.len; c++) { const a = top(c - 1), b = top(c); if (b >= M.LH) { gap++; if (gap === 5) bad.push('gap wider than 4 tiles near column ' + (c - 4)); } else { gap = 0; if (a < M.LH && a - b > 2 && L.t[b][c] !== tid('ONEWAY')) bad.push('step higher than 2 tiles at column ' + c); } }
        return bad;
    };

    /* ---- export (WP-3.2): the NRGDATA1 block the Somari Maker ROM reads, the logic check against what that ROM can run, and the build record ---- */
    M.SUPPORTED = { triggers: ['level_start', 'enter_area', 'button', 'timer'], actions: ['sound', 'add_score', 'spawn', 'set_var', 'set_switch', 'give_item', 'delay'] };
    const LG = () => { try { return root.NRLogic || (node ? require('./nrlogic.js') : null); } catch (e) { return null; } };
    const BLOCK_MAGIC = [78, 82, 71, 68, 65, 84, 65, 49];
    M.block = (secs, capacity) => {
        const n = secs.length, hdr = 20 + 12 * n; let off = (hdr + 15) & ~15; const offs = [];
        for (const s of secs) { offs.push(off); off = (off + s.data.length + 15) & ~15; }
        const out = new Uint8Array(off), v = new DataView(out.buffer); out.set(BLOCK_MAGIC, 0); v.setUint32(8, capacity || 65536, true); v.setUint32(12, off, true); v.setUint32(16, n, true);
        secs.forEach((s, i) => { for (let k = 0; k < 4; k++) out[20 + 12 * i + k] = s.id.charCodeAt(k); v.setUint32(24 + 12 * i, offs[i], true); v.setUint32(28 + 12 * i, s.data.length, true); out.set(s.data, offs[i]); });
        return out;
    };
    /* what would go into the ROM: {ok, errors, warnings, sections:[{id,data}], block, notes} - never throws */
    M.build = P => {
        const r = { ok: false, errors: [], warnings: [], sections: [], block: null, notes: [] }, m = P && P.maker;
        if (!m || !m.levels || !m.levels.length) { r.errors.push('This project has no Somari Maker levels. Open the Maker levels tab and paint one.'); return r; }
        try { r.sections.push({ id: 'MKLV', data: M.section(m.levels) }); } catch (e) { r.errors.push(e.message); }
        m.levels.forEach((L, i) => { const v = M.validate(L); v.warnings.forEach(w2 => r.warnings.push('Level ' + (i + 1) + ': ' + w2)); if (!v.errors.length) M.playable(L).forEach(w2 => r.warnings.push('Level ' + (i + 1) + ' (' + L.name + '): ' + w2)); });
        const Lg = LG();
        if (Lg && P.logic && P.logic.rules && P.logic.rules.length) {
            const v = Lg.validate(P, M.SUPPORTED); v.errors.forEach(e => r.errors.push('Logic: ' + e)); (v.blocked || []).forEach(b => r.errors.push('Logic: ' + b + ' Remove or change that rule, or the ROM would silently skip it.')); (v.warnings || []).forEach(w2 => r.warnings.push('Logic: ' + w2));
            if (!v.errors.length && !(v.blocked || []).length) { const b = Lg.compile(P); if (b.length > 2048) r.errors.push('Logic is ' + b.length + ' bytes; the ROM keeps up to 2048.'); else { r.sections.push({ id: 'LOGC', data: b }); r.notes.push(P.logic.rules.length + ' logic rule(s) packed'); } }
        }
        if (r.errors.length) return r;
        r.block = M.block(r.sections); r.ok = true; r.notes.unshift(m.levels.length + ' level(s) packed'); return r;
    };
    /* the build record kept with an export: what went in, the tools and hashes that make it reproducible, and what the post-build check said */
    M.record = (P, o) => ({
        game: (P && P.meta && P.meta.title) || 'Somari Maker game', target: 'Nintendo DS (maker2d engine)', at: o.at || new Date().toISOString(), output: o.output, outputSha256: o.outputSha256, outputBytes: o.outputBytes,
        engine: { id: 'ds_maker2d', romSha256: o.engineSha256, built: 'BlocksDS (devkitARM-free libnds), engine/maker2d' }, studio: { version: o.studioVersion || 'unknown', page: o.studioBuild || 'unknown', sourceHash: o.sourceHash || 'unknown' },
        sections: (o.sections || []).map(s => ({ id: s.id, bytes: s.data.length })), levels: ((P.maker && P.maker.levels) || []).map(L => ({ name: L.name, len: L.len, world: M.THEMES[L.theme], style: M.STYLES[L.style] })),
        verify: o.verify || null, warnings: o.warnings || [], tested: 'Not run on hardware. Engine reading of these sections is covered by emulator bots (maker_levels_e2e, logic_rom_e2e).'
    });
    if (node) module.exports = M; else root.NRMaker = M;
})(typeof window !== 'undefined' ? window : globalThis);
