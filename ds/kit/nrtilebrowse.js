/* nrtilebrowse.js - ROM tile browser (the YY-CHR idea): read any ROM / file as console tile data and see it as pictures.
 * Why: to reskin a game you first need to find where its art lives. Pick a byte offset and a tile format, scroll until the sprites appear,
 * then send the picture to the Paint studio, repaint it, and export the console tile bytes back (NRPaint.native) to paste over the same offset.
 * Formats: 1bpp, 2bpp-nes (two planes 8 bytes apart), 2bpp-gb (row-interleaved planes), 4bpp-snes (planar, two plane pairs), 4bpp-gba (linear, low nibble first),
 *          4bpp-gen (Mega Drive, linear high nibble first), 8bpp (linear).
 * API: NRTileBrowse.FORMATS, bytesPer(fmt), decode(bytes, offset, fmt, tilesWide, tilesHigh, palette?) -> {w,h,px,pal,fmt,offset,bytes},
 *      encode(doc, fmt) -> Uint8Array (round-trips decode), toPaint(P, name, dec, profile) adds it as a Paint item, scan(bytes, fmt, step) -> best "looks like art" offsets. */
(function (root) {
    'use strict';
    const T = {}, node = typeof module !== 'undefined';
    T.FORMATS = [['1bpp', '1 bit (fonts)', 8, 2], ['2bpp-nes', 'NES / 2-bit planes', 16, 4], ['2bpp-gb', 'Game Boy 2-bit', 16, 4], ['4bpp-snes', 'SNES 4-bit planar', 32, 16], ['4bpp-gba', 'GBA / DS 4-bit', 32, 16], ['4bpp-gen', 'Mega Drive 4-bit', 32, 16], ['8bpp', '8-bit (DS, N64 CI8, PSX)', 64, 256]].map(f => ({ id: f[0], name: f[1], bytes: f[2], colors: f[3] }));
    T.fmt = id => T.FORMATS.find(f => f.id === id) || T.FORMATS[3];
    T.bytesPer = id => T.fmt(id).bytes;
    T.grayPalette = n => { const p = []; for (let i = 0; i < n; i++) { const v = Math.round(i / Math.max(1, n - 1) * 255); p.push([v, v, v]); } return p; };
    /* one 8x8 tile -> 64 indices (row-major) */
    const tileDecode = (b, o, fmt, out, k) => {
        const g = i => b[o + i] | 0;
        for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) {
            const bit = 7 - x; let v = 0;
            switch (fmt) {
                case '1bpp': v = (g(y) >> bit) & 1; break;
                case '2bpp-nes': v = ((g(y) >> bit) & 1) | (((g(y + 8) >> bit) & 1) << 1); break;
                case '2bpp-gb': v = ((g(y * 2) >> bit) & 1) | (((g(y * 2 + 1) >> bit) & 1) << 1); break;
                case '4bpp-snes': v = ((g(y * 2) >> bit) & 1) | (((g(y * 2 + 1) >> bit) & 1) << 1) | (((g(16 + y * 2) >> bit) & 1) << 2) | (((g(17 + y * 2) >> bit) & 1) << 3); break;
                case '4bpp-gba': { const q = g(y * 4 + (x >> 1)); v = x & 1 ? q >> 4 : q & 15; break; }
                case '4bpp-gen': { const q = g(y * 4 + (x >> 1)); v = x & 1 ? q & 15 : q >> 4; break; }
                case '8bpp': v = g(y * 8 + x); break;
            }
            out.t.push(v);
        }
    };
    T.decode = (bytes, offset, fmt, tw, th, palette) => {
        const f = T.fmt(fmt); tw = Math.max(1, tw | 0 || 16); th = Math.max(1, th | 0 || 16); offset = Math.max(0, offset | 0);
        const w = tw * 8, h = th * 8, px = new Uint8Array(w * h);
        for (let ty = 0; ty < th; ty++) for (let tx = 0; tx < tw; tx++) {
            const o = offset + (ty * tw + tx) * f.bytes; if (o >= bytes.length) continue;
            const buf = { t: [] }; tileDecode(bytes, o, f.id, buf, 0);
            for (let i = 0; i < 64; i++) px[(ty * 8 + (i >> 3)) * w + tx * 8 + (i & 7)] = buf.t[i];
        }
        return { w, h, px, pal: palette || T.grayPalette(f.colors), fmt: f.id, offset, bytes: Math.min(bytes.length - offset, tw * th * f.bytes) };
    };
    /* the opposite direction, for a picture whose size is whole tiles */
    T.encode = (doc, fmt) => {
        const f = T.fmt(fmt), tw = doc.w >> 3, th = doc.h >> 3, out = new Uint8Array(tw * th * f.bytes);
        for (let ty = 0; ty < th; ty++) for (let tx = 0; tx < tw; tx++) {
            const o = (ty * tw + tx) * f.bytes;
            for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) {
                const v = doc.px[(ty * 8 + y) * doc.w + tx * 8 + x] & (f.colors - 1), bit = 7 - x;
                switch (f.id) {
                    case '1bpp': out[o + y] |= (v & 1) << bit; break;
                    case '2bpp-nes': out[o + y] |= (v & 1) << bit; out[o + y + 8] |= ((v >> 1) & 1) << bit; break;
                    case '2bpp-gb': out[o + y * 2] |= (v & 1) << bit; out[o + y * 2 + 1] |= ((v >> 1) & 1) << bit; break;
                    case '4bpp-snes': out[o + y * 2] |= (v & 1) << bit; out[o + y * 2 + 1] |= ((v >> 1) & 1) << bit; out[o + 16 + y * 2] |= ((v >> 2) & 1) << bit; out[o + 17 + y * 2] |= ((v >> 3) & 1) << bit; break;
                    case '4bpp-gba': out[o + y * 4 + (x >> 1)] |= x & 1 ? v << 4 : v; break;
                    case '4bpp-gen': out[o + y * 4 + (x >> 1)] |= x & 1 ? v : v << 4; break;
                    case '8bpp': out[o + y * 8 + x] = v; break;
                }
            }
        }
        return out;
    };
    /* art looks smooth: neighbouring pixels are often equal, and the picture is not noise or flat. Score = share of equal horizontal neighbours, penalising flat and noisy. */
    T.score = dec => { let eq = 0, n = 0; const seen = new Set(); for (let y = 0; y < dec.h; y++) for (let x = 0; x < dec.w - 1; x++) { const a = dec.px[y * dec.w + x], b = dec.px[y * dec.w + x + 1]; if (a === b) eq++; n++; seen.add(a); } const r = n ? eq / n : 0, used = seen.size; if (used < 2) return 0; return r * Math.min(1, used / 4) * (r > .97 ? .3 : 1); };
    T.scan = (bytes, fmt, step, count) => { const f = T.fmt(fmt); step = step || f.bytes * 16; const out = []; for (let o = 0; o + f.bytes * 16 <= bytes.length; o += step) out.push({ offset: o, score: T.score(T.decode(bytes, o, fmt, 4, 4)) }); out.sort((a, b) => b.score - a.score); return out.slice(0, count || 12); };
    T.toPaint = (NP, P, name, dec, profile, kind) => { const pr = NP.profile(profile), d = NP.create(dec.w, dec.h, pr.id); for (let i = 0; i < d.px.length; i++) d.px[i] = Math.min(dec.px[i], d.pal.length - 1); return NP.addItem(P, name, kind || 'tile', d); };
    T.source = null;   /* the page sets this to () => ({bytes, name}) for the file open in the tile browser */
    T.install = R => {
        const ok = (msg, data) => ({ ok: true, msg, data }), no = msg => ({ ok: false, msg });
        R.register({ id: 'tiles_formats', group: 'art', permission: 'read', output: 'tile formats', about: 'The tile formats the ROM tile browser can show (1bpp, NES, Game Boy, SNES, GBA/DS, Mega Drive, 8-bit) with bytes per 8x8 tile and colours.', args: {}, fn: () => ok(T.FORMATS.map(f => f.id + ': ' + f.name + ', ' + f.bytes + ' bytes per tile, ' + f.colors + ' colours').join('\n'), T.FORMATS) });
        R.register({ id: 'tiles_scan', group: 'art', permission: 'read', output: 'offsets that look like art', about: 'Scan the file open in the ROM tile browser (or a file path on the desktop) for offsets that look like tile art in one format, best first. Open it in Paint studio > ROM tile browser, then use the offsets there.', args: { format: 'tile format id, default 4bpp-snes', file: 'optional path (desktop only)', count: 'how many offsets, default 8' }, fn: a => {
            let bytes = null, name = ''; if (T.source) { const s = T.source(); if (s && s.bytes) { bytes = s.bytes; name = s.name; } }
            if (!bytes && a.file && node) { try { bytes = require('fs').readFileSync(a.file); name = a.file; } catch (e) { return no('Cannot read ' + a.file); } }
            if (!bytes) return no('No file is open in the ROM tile browser. Open one in Paint studio first.');
            const r = T.scan(bytes, a.format || '4bpp-snes', 0, +a.count || 8); return ok(name + ': ' + r.map(x => '0x' + x.offset.toString(16) + ' (' + x.score.toFixed(2) + ')').join(', '), r); } });
    };
    if (node) { try { T.install(require('./nrtools.js')); } catch (e) { /* the page installs it */ } module.exports = T; } else { root.NRTileBrowse = T; if (root.NRTools) T.install(root.NRTools); }
})(typeof window !== 'undefined' ? window : globalThis);
