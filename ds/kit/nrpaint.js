/* nrpaint.js - the Paint Studio's engine: indexed-colour pixel art that obeys the console it is for.
 *
 * Every console draws differently, so a picture is made against a PROFILE (colours per palette, colour depth, allowed sizes, tile size,
 * texture memory). The painter enforces the profile while you draw and says in plain words what is wrong when you ask it to check.
 *   NRPaint.PROFILES / profile(id)            the rules per engine
 *   NRPaint.create(w,h,profileId[,palette])   a new picture {w,h,pal,px,profile}
 *   NRPaint.History(doc)                      undo / redo wrapper (every change goes through it)
 *   NRPaint.ops                               pencil, line, rect, ellipse, fill (index / colour everywhere / zone), flip, rotate, shift, replace, swap
 *   NRPaint.snap(rgb, profile)                round a colour to what the console can show
 *   NRPaint.fromRGBA(rgba,w,h,profile)        any picture -> console palette (median cut, optional dithering)
 *   NRPaint.toRGBA(doc)                       back to RGBA for display / PNG export
 *   NRPaint.check(doc)                        plain-language problems and notes for the chosen console
 *   NRPaint.fromText(rows,legend,profile)     draw from text rows (for the assistant): each character is a palette letter
 *   NRPaint.encode(doc) / decode(obj)         compact JSON (palette + base64 pixels) kept in the project
 *   NRPaint.tiles(doc) / native(doc)          8x8 tile statistics, and the console's own tile bytes (GB/NES 2bpp, SNES 4bpp planar, GBA/DS 4bpp, 8bpp)
 * Pure JavaScript: runs in the studio page and in node tests. */
(function (root) {
    'use strict';
    const N = {}, clamp = (v, a, b) => v < a ? a : v > b ? b : v, isPow2 = v => v > 0 && (v & (v - 1)) === 0;
    /* ------------------------------------------------------------ the rules per engine */
    const P = (id, name, o) => Object.assign({ id, name, colors: 16, transparent: true, bits: 5, tile: 8, minSide: 8, maxW: 1024, maxH: 1024, mult: 8, pow2: false, note: '' }, o);
    N.PROFILES = [
        P('gb', 'Game Boy', { colors: 4, bits: 2, gray: true, maxW: 256, maxH: 256, note: '4 shades. In sprites the lightest shade is see-through. Dither and outline for depth.' }),
        P('gbc', 'Game Boy Color', { colors: 4, bits: 5, maxW: 256, maxH: 256, note: '4 colours per palette (8 palettes); colour 1 is see-through in sprites.' }),
        P('nes', 'NES / Famicom', { colors: 4, bits: 3, maxW: 256, maxH: 240, note: '3 colours + background per palette, 8x8 tiles, 4 palettes for backgrounds and 4 for sprites.' }),
        P('snes', 'Super Nintendo', { colors: 16, bits: 5, maxW: 1024, maxH: 1024, note: '15 colours + see-through per 16-colour palette (4 bits per pixel), 8x8 tiles; sprites 8-64 px.' }),
        P('snes7', 'Super Nintendo Mode 7 (ground)', { colors: 128, bits: 5, maxW: 1024, maxH: 1024, transparent: false, note: 'Rotating ground plane: up to 128 colours for the ground (the rest belong to the sprites), 8x8 tiles and at most 256 different tiles.' }),
        P('gba', 'Game Boy Advance', { colors: 16, bits: 5, maxW: 1024, maxH: 1024, note: '15 colours + see-through per palette (16 palettes) or one 255-colour palette; 8x8 tiles.' }),
        P('ds', 'Nintendo DS (2D sprite / tile)', { colors: 16, bits: 5, maxW: 1024, maxH: 1024, note: '15 colours + see-through per 4-bit palette, or 255 in 8-bit; 8x8 tiles; sprites 8-64 px.' }),
        P('ds3d', 'Nintendo DS (3D texture)', { colors: 256, bits: 5, pow2: true, mult: 1, minSide: 8, maxW: 1024, maxH: 1024, note: 'Textures are 8 to 1024 pixels on each side, powers of two. 16 or 256 colours keeps the 656 KB texture memory free.' }),
        P('n64', 'Nintendo 64 (texture)', { colors: 256, bits: 5, pow2: true, mult: 1, minSide: 4, maxW: 128, maxH: 128, tmem: 4096, note: 'A texture must fit in 4 KB of texture memory: 64x64 at 8 bits, 64x64 at 4 bits is only 2 KB. Powers of two are best.' }),
        P('psx', 'PlayStation (texture)', { colors: 256, bits: 5, maxW: 256, maxH: 256, mult: 1, pow2: false, note: '4-bit (16 colours) or 8-bit (256 colours) CLUT textures inside a 256x256 page; no bigger than 256 on a side.' }),
        P('genesis', 'Sega Genesis / Mega Drive', { colors: 16, bits: 3, maxW: 1024, maxH: 1024, note: '15 colours + see-through per palette (4 palettes), 9-bit colour (8 levels per channel), 8x8 tiles.' }),
        P('pc', 'PC / any (no limits)', { colors: 256, bits: 8, mult: 1, maxW: 2048, maxH: 2048, note: 'No console limit: 256 colours is the painter\'s own limit.' })
    ];
    N.profile = id => N.PROFILES.find(p => p.id === id) || N.PROFILES.find(p => p.id === 'pc');
    N.forConsole = (con, kind) => ({ gb: 'gb', gbc: 'gbc', gba: 'gba', nes: 'nes', snes: kind === 'ground' ? 'snes7' : 'snes', ds: kind === 'texture' ? 'ds3d' : 'ds', nds: kind === 'texture' ? 'ds3d' : 'ds', n64: 'n64', psx: 'psx', genesis: 'genesis', pc: 'pc' }[String(con || 'pc').toLowerCase()] || 'pc');
    N.KINDS = [
        { id: 'sprite', name: 'Sprite / character', sizes: { gb: [16, 16], gbc: [16, 16], nes: [16, 16], snes: [32, 32], gba: [32, 32], ds: [32, 32], psx: [64, 64], genesis: [32, 32], pc: [32, 32], n64: [32, 32], ds3d: [32, 32], snes7: [32, 32] } },
        { id: 'tile', name: 'Tile (repeats)', sizes: { gb: [8, 8], gbc: [8, 8], nes: [8, 8], snes: [16, 16], gba: [16, 16], ds: [16, 16], psx: [64, 64], genesis: [16, 16], pc: [32, 32], n64: [32, 32], ds3d: [32, 32], snes7: [64, 64] } },
        { id: 'background', name: 'Background / skyline', sizes: { gb: [160, 144], gbc: [160, 144], nes: [256, 240], snes: [256, 224], gba: [240, 160], ds: [256, 192], psx: [256, 128], genesis: [320, 224], pc: [256, 96], n64: [64, 64], ds3d: [256, 128], snes7: [128, 128] } },
        { id: 'texture', name: '3D texture / skin', sizes: { n64: [32, 32], ds3d: [64, 64], psx: [64, 64], pc: [64, 64], snes: [32, 32], gb: [16, 16], gbc: [16, 16], nes: [16, 16], gba: [32, 32], ds: [32, 32], genesis: [32, 32], snes7: [64, 64] } },
        { id: 'prop', name: 'Prop / object', sizes: { gb: [16, 16], gbc: [16, 16], nes: [16, 16], snes: [24, 24], gba: [24, 24], ds: [24, 24], psx: [32, 32], genesis: [24, 24], pc: [24, 24], n64: [32, 32], ds3d: [32, 32], snes7: [16, 16] } }
    ];
    N.sizeFor = (profileId, kindId) => { const k = N.KINDS.find(x => x.id === kindId) || N.KINDS[0]; return (k.sizes[profileId] || [32, 32]).slice(); };

    /* ------------------------------------------------------------ colour helpers */
    N.snap = (c, prof) => {
        const pr = typeof prof === 'string' ? N.profile(prof) : prof || N.profile('pc'), b = pr.bits || 8;
        if (pr.gray) { const l = Math.round(0.2126 * c[0] + 0.7152 * c[1] + 0.0722 * c[2]), q = clamp(Math.round(l / 85), 0, 3) * 85; return [q, q, q]; }
        if (b >= 8) return c.map(v => clamp(Math.round(v), 0, 255));
        const lv = (1 << b) - 1; return c.map(v => Math.round(clamp(Math.round(clamp(v, 0, 255) / 255 * lv), 0, lv) / lv * 255));
    };
    const DEF_PAL = [[0, 0, 0], [28, 28, 40], [92, 92, 110], [160, 160, 176], [248, 248, 248], [200, 48, 48], [248, 144, 48], [248, 216, 72], [72, 176, 72], [40, 104, 56], [72, 136, 232], [32, 56, 144], [136, 72, 200], [184, 120, 72], [112, 72, 40], [248, 184, 160]];
    N.defaultPalette = prof => { const pr = typeof prof === 'string' ? N.profile(prof) : prof; if (pr.gray) return [[0, 0, 0], [85, 85, 85], [170, 170, 170], [255, 255, 255]]; return DEF_PAL.slice(0, Math.min(pr.colors, 16)).map(c => N.snap(c, pr)); };

    /* ------------------------------------------------------------ the picture */
    N.create = (w, h, profileId, palette) => {
        const pr = N.profile(profileId); w = clamp(Math.round(w) || 8, 1, pr.maxW); h = clamp(Math.round(h) || 8, 1, pr.maxH);
        const pal = (palette && palette.length ? palette : N.defaultPalette(pr)).slice(0, pr.colors).map(c => N.snap(c, pr));
        return { w, h, profile: pr.id, pal, px: new Uint8Array(w * h) };      /* index 0 is see-through when the profile allows it */
    };
    N.clone = d => ({ w: d.w, h: d.h, profile: d.profile, pal: d.pal.map(c => c.slice()), px: Uint8Array.from(d.px) });
    const inb = (d, x, y) => x >= 0 && y >= 0 && x < d.w && y < d.h;
    const put = (d, x, y, i) => { if (inb(d, x, y)) d.px[y * d.w + x] = i; };

    /* ------------------------------------------------------------ drawing operations (each mutates the doc it is given) */
    const ops = N.ops = {};
    ops.pixel = (d, x, y, i) => put(d, x | 0, y | 0, clamp(i | 0, 0, d.pal.length - 1));
    ops.brush = (d, x, y, i, size, shape) => { size = clamp(size | 0 || 1, 1, 16); const r = size / 2, x0 = Math.round(x - (size - 1) / 2), y0 = Math.round(y - (size - 1) / 2); for (let j = 0; j < size; j++) for (let k = 0; k < size; k++) { if (shape === 'round' && size > 2 && Math.hypot(k + .5 - r, j + .5 - r) > r) continue; ops.pixel(d, x0 + k, y0 + j, i); } };
    ops.line = (d, x0, y0, x1, y1, i, size) => { x0 |= 0; y0 |= 0; x1 |= 0; y1 |= 0; const dx = Math.abs(x1 - x0), dy = -Math.abs(y1 - y0), sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1; let e = dx + dy; for (; ;) { ops.brush(d, x0, y0, i, size || 1, 'square'); if (x0 === x1 && y0 === y1) break; const e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } } };
    ops.rect = (d, x, y, w, h, i, filled) => { for (let j = 0; j < h; j++) for (let k = 0; k < w; k++) if (filled || j === 0 || k === 0 || j === h - 1 || k === w - 1) ops.pixel(d, x + k, y + j, i); };
    ops.ellipse = (d, x, y, w, h, i, filled) => { const cx = x + (w - 1) / 2, cy = y + (h - 1) / 2, rx = w / 2, ry = h / 2; for (let j = 0; j < h; j++) for (let k = 0; k < w; k++) { const nx = (x + k - cx) / rx, ny = (y + j - cy) / ry, v = nx * nx + ny * ny; if (filled ? v <= 1 : (v <= 1 && (((Math.abs(nx) + 1 / rx) ** 2 + ny * ny > 1) || ((nx * nx + (Math.abs(ny) + 1 / ry) ** 2) > 1)))) ops.pixel(d, k + x, j + y, i); } };
    /* bucket modes (from A-Pix DS): 'area' = connected region, 'index' = every pixel of that colour everywhere, 'zone' = that colour inside a box */
    ops.fill = (d, x, y, i, mode, zone) => {
        if (!inb(d, x, y)) return 0; const from = d.px[y * d.w + x]; i = clamp(i | 0, 0, d.pal.length - 1); if (from === i) return 0; let n = 0;
        if (mode === 'index' || mode === 'zone') { const z = zone || { x: 0, y: 0, w: d.w, h: d.h }; for (let j = z.y; j < z.y + z.h; j++) for (let k = z.x; k < z.x + z.w; k++) if (inb(d, k, j) && d.px[j * d.w + k] === from) { d.px[j * d.w + k] = i; n++; } return n; }
        const st = [[x, y]]; while (st.length) { const [a, b] = st.pop(); if (!inb(d, a, b) || d.px[b * d.w + a] !== from) continue; d.px[b * d.w + a] = i; n++; st.push([a + 1, b], [a - 1, b], [a, b + 1], [a, b - 1]); } return n;
    };
    ops.flipH = d => { for (let y = 0; y < d.h; y++) for (let x = 0; x < d.w >> 1; x++) { const a = y * d.w + x, b = y * d.w + d.w - 1 - x, t = d.px[a]; d.px[a] = d.px[b]; d.px[b] = t; } };
    ops.flipV = d => { for (let y = 0; y < d.h >> 1; y++) for (let x = 0; x < d.w; x++) { const a = y * d.w + x, b = (d.h - 1 - y) * d.w + x, t = d.px[a]; d.px[a] = d.px[b]; d.px[b] = t; } };
    ops.rotate = (d, times) => { times = ((times | 0) % 4 + 4) % 4; for (let t = 0; t < times; t++) { const o = Uint8Array.from(d.px), w = d.w, h = d.h; d.w = h; d.h = w; for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) d.px[x * h + (h - 1 - y)] = o[y * w + x]; } };
    ops.shift = (d, dx, dy) => { const o = Uint8Array.from(d.px); for (let y = 0; y < d.h; y++) for (let x = 0; x < d.w; x++) d.px[((y + dy) % d.h + d.h) % d.h * d.w + ((x + dx) % d.w + d.w) % d.w] = o[y * d.w + x]; };   /* wraps round, so a tile stays seamless */
    ops.swap = (d, a, b) => { a |= 0; b |= 0; if (a < 0 || b < 0 || a >= d.pal.length || b >= d.pal.length) return; const t = d.pal[a]; d.pal[a] = d.pal[b]; d.pal[b] = t; for (let k = 0; k < d.px.length; k++) { if (d.px[k] === a) d.px[k] = b; else if (d.px[k] === b) d.px[k] = a; } };
    ops.setColor = (d, i, rgb) => { if (i < 0 || i >= d.colorsMax) { } d.pal[clamp(i | 0, 0, d.pal.length - 1)] = N.snap(rgb, d.profile); };
    ops.addColor = (d, rgb) => { const pr = N.profile(d.profile); if (d.pal.length >= pr.colors) return -1; d.pal.push(N.snap(rgb, pr)); return d.pal.length - 1; };
    ops.replace = (d, from, to) => { let n = 0; for (let k = 0; k < d.px.length; k++) if (d.px[k] === from) { d.px[k] = to; n++; } return n; };
    ops.clear = (d, i) => d.px.fill(i | 0);
    ops.resize = (d, w, h, keep) => { const pr = N.profile(d.profile); w = clamp(w | 0, 1, pr.maxW); h = clamp(h | 0, 1, pr.maxH); const o = d.px, ow = d.w, oh = d.h, n = new Uint8Array(w * h); if (keep !== false) for (let y = 0; y < Math.min(h, oh); y++) for (let x = 0; x < Math.min(w, ow); x++) n[y * w + x] = o[y * ow + x]; d.w = w; d.h = h; d.px = n; };
    ops.mirrorDraw = (d, x, y, i, mode, size) => { ops.brush(d, x, y, i, size || 1, 'square'); if (mode === 'h' || mode === 'both') ops.brush(d, d.w - 1 - x, y, i, size || 1, 'square'); if (mode === 'v' || mode === 'both') ops.brush(d, x, d.h - 1 - y, i, size || 1, 'square'); if (mode === 'both') ops.brush(d, d.w - 1 - x, d.h - 1 - y, i, size || 1, 'square'); };
    /* shading helpers: a colour ramp of lighter / darker versions the palette gets as new entries (for the "shade" tool) */
    ops.ramp = (d, i, steps) => { const pr = N.profile(d.profile), base = d.pal[i], out = [i]; for (let s = 1; s <= (steps || 2); s++) for (const f of [-1, 1]) { const k = f * s * 0.18, c = base.map(v => clamp(Math.round(v + (f > 0 ? (255 - v) : v) * k), 0, 255)), sn = N.snap(c, pr); let at = d.pal.findIndex(q => q[0] === sn[0] && q[1] === sn[1] && q[2] === sn[2]); if (at < 0) at = ops.addColor(d, sn); if (at >= 0) out.push(at); } return out; };

    /* ------------------------------------------------------------ undo / redo (every editor change goes through this) */
    N.History = function (doc, limit) {
        const h = { doc, undo: [], redo: [], limit: limit || 60 };
        const snap = () => ({ w: h.doc.w, h: h.doc.h, pal: h.doc.pal.map(c => c.slice()), px: Uint8Array.from(h.doc.px) });
        h.begin = () => { h.pending = snap(); };
        h.commit = () => { if (!h.pending) return false; h.undo.push(h.pending); if (h.undo.length > h.limit) h.undo.shift(); h.redo.length = 0; h.pending = null; return true; };
        h.apply = fn => { h.begin(); const r = fn(h.doc); h.commit(); return r; };
        const restore = s => { h.doc.w = s.w; h.doc.h = s.h; h.doc.pal = s.pal; h.doc.px = s.px; };
        h.undoStep = () => { if (!h.undo.length) return false; h.redo.push(snap()); restore(h.undo.pop()); return true; };
        h.redoStep = () => { if (!h.redo.length) return false; h.undo.push(snap()); restore(h.redo.pop()); return true; };
        return h;
    };

    /* ------------------------------------------------------------ pictures in and out */
    N.toRGBA = (d, bg) => { const o = new Uint8ClampedArray(d.w * d.h * 4), pr = N.profile(d.profile); for (let k = 0; k < d.px.length; k++) { const i = d.px[k], c = d.pal[i] || [255, 0, 255], clear = pr.transparent && i === 0; o[k * 4] = c[0]; o[k * 4 + 1] = c[1]; o[k * 4 + 2] = c[2]; o[k * 4 + 3] = clear ? (bg ? 255 : 0) : 255; if (clear && bg) { o[k * 4] = bg[0]; o[k * 4 + 1] = bg[1]; o[k * 4 + 2] = bg[2]; } } return o; };
    const medianCut = (items, K) => {
        let boxes = [items.slice()];
        while (boxes.length < K) {
            let bi = -1, bs = 0; boxes.forEach((b, i) => { if (b.length < 2) return; let mn = [255, 255, 255], mx = [0, 0, 0]; for (const c of b) for (let k = 0; k < 3; k++) { mn[k] = Math.min(mn[k], c[k]); mx[k] = Math.max(mx[k], c[k]); } const s = Math.max(mx[0] - mn[0], mx[1] - mn[1], mx[2] - mn[2]) * b.length; if (s > bs) { bs = s; bi = i; } });
            if (bi < 0) break; const b = boxes[bi]; let ch = 0, best = -1; for (let k = 0; k < 3; k++) { let mn = 255, mx = 0; for (const c of b) { mn = Math.min(mn, c[k]); mx = Math.max(mx, c[k]); } if (mx - mn > best) { best = mx - mn; ch = k; } }
            b.sort((p, q) => p[ch] - q[ch]); const mid = b.length >> 1; boxes.splice(bi, 1, b.slice(0, mid), b.slice(mid));
        }
        return boxes.map(b => { let r = 0, g = 0, bl = 0; for (const c of b) { r += c[0]; g += c[1]; bl += c[2]; } const n = b.length || 1; return [Math.round(r / n), Math.round(g / n), Math.round(bl / n)]; });
    };
    /* any picture -> the console's palette. opts: {colors (<= profile), dither:true|false} */
    N.fromRGBA = (rgba, w, h, profileId, opts) => {
        opts = opts || {}; const pr = N.profile(profileId), K = clamp(opts.colors || pr.colors, 2, pr.colors), useT = pr.transparent;
        const items = []; for (let k = 0; k < w * h; k++) if (rgba[k * 4 + 3] >= 128 || !useT) items.push(N.snap([rgba[k * 4], rgba[k * 4 + 1], rgba[k * 4 + 2]], pr));
        let cols = items.length ? medianCut(items, useT ? K - 1 : K).map(c => N.snap(c, pr)) : [[0, 0, 0]]; const uniq = []; cols.forEach(c => { if (!uniq.some(u => u[0] === c[0] && u[1] === c[1] && u[2] === c[2])) uniq.push(c); });
        const pal = useT ? [[0, 0, 0]].concat(uniq) : uniq, doc = { w, h, profile: pr.id, pal, px: new Uint8Array(w * h) }, first = useT ? 1 : 0;
        const near = (r, g, b) => { let bi = first, bd = 1e9; for (let i = first; i < pal.length; i++) { const d = (pal[i][0] - r) ** 2 + (pal[i][1] - g) ** 2 + (pal[i][2] - b) ** 2; if (d < bd) { bd = d; bi = i; } } return bi; };
        const err = opts.dither ? new Float32Array(w * h * 3) : null;
        for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
            const k = y * w + x; if (useT && rgba[k * 4 + 3] < 128) { doc.px[k] = 0; continue; }
            let r = rgba[k * 4], g = rgba[k * 4 + 1], b = rgba[k * 4 + 2]; if (err) { r = clamp(r + err[k * 3], 0, 255); g = clamp(g + err[k * 3 + 1], 0, 255); b = clamp(b + err[k * 3 + 2], 0, 255); }
            const i = near(r, g, b); doc.px[k] = i;
            if (err) { const e = [r - pal[i][0], g - pal[i][1], b - pal[i][2]], sp = (xx, yy, f) => { if (xx >= 0 && xx < w && yy < h) for (let c = 0; c < 3; c++) err[(yy * w + xx) * 3 + c] += e[c] * f; }; sp(x + 1, y, 7 / 16); sp(x - 1, y + 1, 3 / 16); sp(x, y + 1, 5 / 16); sp(x + 1, y + 1, 1 / 16); }
        }
        return doc;
    };
    /* text rows -> picture. legend maps a character to a colour ('#rrggbb' or [r,g,b]); '.' or ' ' is see-through (when the profile has it). */
    N.fromText = (rows, legend, profileId) => {
        const pr = N.profile(profileId), list = (Array.isArray(rows) ? rows : String(rows).split(/\r?\n/)).map(r => String(r).replace(/\s+$/, '')).filter((r, i, a) => r.length || i < a.length - 1);
        const w = Math.max(1, ...list.map(r => r.length)), h = list.length || 1, d = N.create(w, h, pr.id, []), idx = {}, warn = [];
        d.pal = pr.transparent ? [[0, 0, 0]] : []; const rgb = v => Array.isArray(v) ? v : (/^#?[0-9a-f]{6}$/i.test(String(v)) ? [1, 3, 5].map(i => parseInt(String(v).replace('#', '').slice(i - 1, i + 1), 16)) : null);
        for (let y = 0; y < h; y++) for (let x = 0; x < list[y].length; x++) {
            const ch = list[y][x]; if (ch === '.' || ch === ' ') { if (pr.transparent) continue; }
            if (idx[ch] === undefined) { const c = rgb((legend || {})[ch]); if (!c) { warn.push('No colour for "' + ch + '" - drawn as the first colour.'); idx[ch] = d.pal.length ? 0 : (d.pal.push([0, 0, 0]), 0); } else if (d.pal.length >= pr.colors) { warn.push('More than ' + pr.colors + ' colours for ' + pr.name + '.'); idx[ch] = d.pal.length - 1; } else { d.pal.push(N.snap(c, pr)); idx[ch] = d.pal.length - 1; } }
            d.px[y * w + x] = idx[ch];
        }
        if (!d.pal.length) d.pal.push([0, 0, 0]); d.warnings = warn; return d;
    };
    N.encode = d => ({ v: 1, w: d.w, h: d.h, profile: d.profile, pal: d.pal.map(c => c.slice()), px: (typeof Buffer !== 'undefined' ? Buffer.from(d.px).toString('base64') : btoa(String.fromCharCode.apply(null, Array.from(d.px)))) });
    N.decode = o => { if (!o || !o.w || !o.h) return null; const bin = typeof Buffer !== 'undefined' ? Uint8Array.from(Buffer.from(o.px || '', 'base64')) : Uint8Array.from(atob(o.px || ''), c => c.charCodeAt(0)); const px = new Uint8Array(o.w * o.h); px.set(bin.subarray(0, px.length)); return { w: o.w, h: o.h, profile: N.profile(o.profile).id, pal: (o.pal || []).map(c => c.slice()), px }; };

    /* ------------------------------------------------------------ what the console will make of it */
    N.usedColors = d => { const s = new Set(d.px); return s.size; };
    N.tiles = d => { const T = 8, tw = Math.ceil(d.w / T), th = Math.ceil(d.h / T), seen = new Map(); let total = 0; for (let ty = 0; ty < th; ty++) for (let tx = 0; tx < tw; tx++) { let k = ''; for (let y = 0; y < T; y++) for (let x = 0; x < T; x++) { const px = tx * T + x, py = ty * T + y; k += String.fromCharCode(px < d.w && py < d.h ? d.px[py * d.w + px] : 0); } total++; seen.set(k, (seen.get(k) || 0) + 1); } return { total, unique: seen.size, cols: tw, rows: th }; };
    N.bytesPerPixel = d => { const u = d.pal.length; return u <= 4 ? 0.25 : u <= 16 ? 0.5 : u <= 256 ? 1 : 2; };
    N.check = d => {
        const pr = N.profile(d.profile), problems = [], notes = [], used = N.usedColors(d);
        if (d.w > pr.maxW || d.h > pr.maxH) problems.push('The picture is ' + d.w + 'x' + d.h + ' but ' + pr.name + ' allows at most ' + pr.maxW + 'x' + pr.maxH + '.');
        if (pr.pow2 && !(isPow2(d.w) && isPow2(d.h))) problems.push('Each side must be a power of two (8, 16, 32, 64...) for ' + pr.name + '. This one is ' + d.w + 'x' + d.h + '.');
        if (pr.mult > 1 && (d.w % pr.mult || d.h % pr.mult)) problems.push('The size must be a multiple of ' + pr.mult + ' (' + pr.tile + 'x' + pr.tile + ' tiles) for ' + pr.name + '. This one is ' + d.w + 'x' + d.h + '.');
        if (d.pal.length > pr.colors) problems.push('The palette has ' + d.pal.length + ' colours; ' + pr.name + ' allows ' + pr.colors + (pr.transparent ? ' (including the see-through one)' : '') + '.');
        if (pr.tmem) { const bytes = Math.ceil(d.w * d.h * N.bytesPerPixel(d)) + (d.pal.length > 16 ? 512 : 32); if (bytes > pr.tmem) problems.push('This texture needs about ' + bytes + ' bytes of texture memory but the Nintendo 64 has ' + pr.tmem + '. Use fewer colours (16 = half the size) or a smaller picture.'); else notes.push('Uses about ' + bytes + ' of the ' + pr.tmem + ' bytes of N64 texture memory.'); }
        if (pr.id === 'psx' && (d.w > 256 || d.h > 256)) problems.push('PlayStation textures must fit in a 256x256 page.');
        if (pr.id === 'snes7') { const t = N.tiles(d); if (t.unique > 256) problems.push('Mode 7 can hold 256 different 8x8 tiles; this picture has ' + t.unique + '. Repeat more of the ground or use fewer details.'); else notes.push(t.unique + ' of 256 Mode 7 tiles used.'); }
        if (pr.id === 'ds3d' && d.pal.length > 16 && d.pal.length <= 256) notes.push('More than 16 colours uses the 256-colour texture format (twice the memory of 16 colours).');
        if (pr.transparent && !d.px.some(v => v === 0)) notes.push('Nothing is see-through. For a sprite, colour 0 is the see-through colour.');
        const t = N.tiles(d); if (['gb', 'gbc', 'nes', 'snes', 'gba', 'ds', 'genesis'].includes(pr.id)) notes.push(t.total + ' tiles of 8x8, ' + t.unique + ' different (repeated tiles cost nothing extra in a tile map).');
        notes.push(used + ' of ' + pr.colors + ' colours used.');
        return { ok: problems.length === 0, problems, notes, profile: pr.id, colors: used, tiles: t };
    };
    /* the console's own tile bytes, so a picture can go straight into a ROM data block */
    N.native = (d, mode) => {
        const pr = N.profile(d.profile), m = mode || (pr.id === 'gb' || pr.id === 'gbc' || pr.id === 'nes' ? '2bpp' : pr.colors > 16 ? '8bpp' : '4bpp'), tw = Math.ceil(d.w / 8), th = Math.ceil(d.h / 8), out = [];
        const px = (x, y) => (x < d.w && y < d.h ? d.px[y * d.w + x] : 0);
        for (let ty = 0; ty < th; ty++) for (let tx = 0; tx < tw; tx++) {
            if (m === '2bpp') for (let y = 0; y < 8; y++) { let lo = 0, hi = 0; for (let x = 0; x < 8; x++) { const v = px(tx * 8 + x, ty * 8 + y) & 3; lo |= (v & 1) << (7 - x); hi |= (v >> 1) << (7 - x); } if (pr.id === 'nes') out.push(lo); else out.push(lo, hi); }
            if (m === '2bpp' && pr.id === 'nes') for (let y = 0; y < 8; y++) { let hi = 0; for (let x = 0; x < 8; x++) hi |= ((px(tx * 8 + x, ty * 8 + y) & 3) >> 1) << (7 - x); out.push(hi); }
            else if (m === '4bpp-planar') { for (let pair = 0; pair < 2; pair++) for (let y = 0; y < 8; y++) { let a = 0, b = 0; for (let x = 0; x < 8; x++) { const v = px(tx * 8 + x, ty * 8 + y) & 15; a |= ((v >> (pair * 2)) & 1) << (7 - x); b |= ((v >> (pair * 2 + 1)) & 1) << (7 - x); } out.push(a, b); } }
            else if (m === '4bpp') for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x += 2) out.push((px(tx * 8 + x, ty * 8 + y) & 15) | ((px(tx * 8 + x + 1, ty * 8 + y) & 15) << 4));
            else if (m === '8bpp') for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) out.push(px(tx * 8 + x, ty * 8 + y) & 255);
        }
        return Uint8Array.from(out);
    };
    N.paletteRGB555 = d => { const o = new Uint8Array(d.pal.length * 2); d.pal.forEach((c, i) => { const v = (c[0] >> 3) | ((c[1] >> 3) << 5) | ((c[2] >> 3) << 10); o[i * 2] = v & 255; o[i * 2 + 1] = v >> 8; }); return o; };


    /* ------------------------------------------------------------ pictures kept with the game (P.paint.items) and the assistant's tools */
    N.items = P => { if (!P) return []; P.paint = P.paint || { items: [] }; P.paint.items = P.paint.items || []; return P.paint.items; };
    N.getItem = (P, key) => { const l = N.items(P), k = String(key == null ? '' : key).toLowerCase(); return l.find(i => i.id === key) || l.find(i => String(i.name).toLowerCase() === k) || null; };
    N.saveItem = (P, item, doc) => { item.doc = N.encode(doc); item.profile = doc.profile; item.w = doc.w; item.h = doc.h; return item; };
    N.addItem = (P, name, kind, doc) => { const l = N.items(P), id = 'paint' + Date.now().toString(36) + l.length, it = { id, name: String(name || 'Picture ' + (l.length + 1)).slice(0, 40), kind: kind || 'sprite' }; N.saveItem(P, it, doc); l.push(it); return it; };
    N.dataUrl = null;   /* the page sets this to a function (doc) => 'data:image/png;base64,...' */
    N.install = T => {
        if (!T || !T.register || N._installed === T) return false; N._installed = T;
        const ok = (msg, data) => ({ ok: true, msg, data }), no = msg => ({ ok: false, msg }), dirty = c => c && c.hooks && c.hooks.markDirty && c.hooks.markDirty();
        const conOf = P => (P && P.console) || 'pc';
        const need = (a, c) => { const P = c.P(); if (!P) return { err: no('No game open.') }; const it = N.getItem(P, a.id != null ? a.id : a.name); if (!it) return { err: no('There is no picture "' + (a.id != null ? a.id : a.name) + '". Use paint_list to see the pictures, or paint_new to start one.') }; return { P, it, doc: N.decode(it.doc) }; };
        T.register({ id: 'paint_profiles', group: 'art', permission: 'read', output: 'the picture rules per console', about: 'The Paint Studio rules for each console (colours per palette, allowed sizes, tile size, texture memory) and the suggested size for each kind of picture. Read this before drawing for an engine.', args: {}, fn: (a, c) => { const P = c.P(), con = N.forConsole(conOf(P)); return ok(N.PROFILES.map(p => p.id + ' = ' + p.name + ': ' + p.colors + ' colours' + (p.pow2 ? ', power-of-two sides' : '') + (p.mult > 1 ? ', multiples of ' + p.mult : '') + '. ' + p.note).join('\n') + '\nThe open game uses profile "' + con + '". Kinds: ' + N.KINDS.map(k => k.id + ' (' + N.sizeFor(con, k.id).join('x') + ')').join(', ') + '.', N.PROFILES); } });
        T.register({ id: 'paint_list', group: 'art', permission: 'read', output: 'pictures made in the Paint Studio', about: 'List the pictures made in the Paint Studio for this game (name, kind, console profile, size).', args: {}, fn: (a, c) => { const P = c.P(); if (!P) return no('No game open.'); const l = N.items(P); return ok(l.length ? l.map(i => i.id + ': ' + i.name + ' - ' + i.kind + ', ' + i.profile + ', ' + i.w + 'x' + i.h).join('\n') : 'No pictures yet. Use paint_new or paint_text.', l.map(i => ({ id: i.id, name: i.name, kind: i.kind, profile: i.profile, w: i.w, h: i.h }))); } });
        T.register({ id: 'paint_new', group: 'art', permission: 'workspace', output: 'the new picture id', about: 'Start a blank picture in the Paint Studio for the open game\'s console. kind: sprite, tile, background, texture or prop. Size and profile default to what suits the console.', args: { name: 'a name', kind: 'sprite | tile | background | texture | prop', width: 'optional', height: 'optional', profile: 'optional console profile id' }, fn: (a, c) => { const P = c.P(); if (!P) return no('No game open.'); const kind = N.KINDS.some(k => k.id === a.kind) ? a.kind : 'sprite', prof = N.profile(a.profile || N.forConsole(conOf(P), kind)).id, sz = N.sizeFor(prof, kind), d = N.create(+a.width || sz[0], +a.height || sz[1], prof), it = N.addItem(P, a.name, kind, d); dirty(c); return ok('Started "' + it.name + '" (' + it.id + '): ' + d.w + 'x' + d.h + ' for ' + N.profile(prof).name + ', ' + d.pal.length + ' colours.', { id: it.id }); } });
        T.register({ id: 'paint_text', group: 'art', permission: 'workspace', output: 'the drawn picture', about: 'Draw a picture from rows of text. Each character is a colour you define in legend (e.g. {"R":"#ff0000","Y":"#ffd000"}); "." is see-through. Rows must be the same length. Creates the picture, or replaces the one with the same name. The picture is checked against the console rules and any problem is reported.', args: { name: 'picture name', kind: 'sprite | tile | background | texture | prop', rows: 'array of strings (one per pixel row) or one string with line breaks', legend: 'object: character -> "#rrggbb"', profile: 'optional console profile id' }, fn: (a, c) => {
            const P = c.P(); if (!P) return no('No game open.'); if (!a.rows) return no('Give rows of text.'); let legend = a.legend; if (typeof legend === 'string') { try { legend = JSON.parse(legend); } catch (e) { return no('The legend must be an object like {"R":"#ff0000"}.'); } }
            const kind = N.KINDS.some(k => k.id === a.kind) ? a.kind : 'sprite', prof = N.profile(a.profile || N.forConsole(conOf(P), kind)).id, d = N.fromText(a.rows, legend || {}, prof), exist = N.getItem(P, a.name); let it;
            if (exist) { it = exist; N.saveItem(P, it, d); } else it = N.addItem(P, a.name, kind, d); dirty(c); const ch = N.check(d);
            return ok('Drew "' + it.name + '" (' + it.id + '): ' + d.w + 'x' + d.h + '. ' + (ch.ok ? 'It fits the console rules.' : 'Problems: ' + ch.problems.join(' ')) + (d.warnings && d.warnings.length ? ' ' + d.warnings.join(' ') : ''), { id: it.id, ok: ch.ok, problems: ch.problems }); } });
        T.register({ id: 'paint_draw', group: 'art', permission: 'workspace', output: 'what was drawn', about: 'Apply drawing steps to a picture. ops is a list like [{"op":"rect","x":2,"y":2,"w":6,"h":6,"c":3,"fill":true},{"op":"line","x1":0,"y1":0,"x2":9,"y2":9,"c":1},{"op":"ellipse","x":0,"y":0,"w":8,"h":8,"c":2,"fill":true},{"op":"fill","x":3,"y":3,"c":4,"mode":"area|index"},{"op":"pixel","x":1,"y":1,"c":2},{"op":"color","i":3,"rgb":[255,0,0]},{"op":"flipH"},{"op":"flipV"},{"op":"rotate","times":1},{"op":"shift","dx":1,"dy":0},{"op":"replace","from":1,"to":2},{"op":"clear","c":0}]. c is a palette number.', args: { id: 'picture id or name', ops: 'list of steps' }, fn: (a, c) => {
            const r = need(a, c); if (r.err) return r.err; let ops = a.ops; if (typeof ops === 'string') { try { ops = JSON.parse(ops); } catch (e) { return no('ops must be a list of steps.'); } } if (!Array.isArray(ops) || !ops.length) return no('Give a list of steps in ops.');
            const d = r.doc; let n = 0; for (const o of ops.slice(0, 400)) { const k = String(o.op || '').toLowerCase(); try {
                if (k === 'pixel') N.ops.pixel(d, o.x, o.y, o.c); else if (k === 'line') N.ops.line(d, o.x1, o.y1, o.x2, o.y2, o.c, o.size); else if (k === 'rect') N.ops.rect(d, o.x, o.y, o.w, o.h, o.c, !!o.fill); else if (k === 'ellipse') N.ops.ellipse(d, o.x, o.y, o.w, o.h, o.c, !!o.fill);
                else if (k === 'fill') N.ops.fill(d, o.x, o.y, o.c, o.mode || 'area', o.zone); else if (k === 'color') N.ops.setColor(d, o.i, o.rgb); else if (k === 'addcolor') N.ops.addColor(d, o.rgb); else if (k === 'fliph') N.ops.flipH(d); else if (k === 'flipv') N.ops.flipV(d); else if (k === 'rotate') N.ops.rotate(d, o.times == null ? 1 : o.times);
                else if (k === 'shift') N.ops.shift(d, o.dx | 0, o.dy | 0); else if (k === 'replace') N.ops.replace(d, o.from, o.to); else if (k === 'swap') N.ops.swap(d, o.a, o.b); else if (k === 'clear') N.ops.clear(d, o.c); else if (k === 'resize') N.ops.resize(d, o.w, o.h); else continue; n++; } catch (e) { /* skip a bad step */ } }
            N.saveItem(r.P, r.it, d); dirty(c); const ch = N.check(d); return ok('Applied ' + n + ' of ' + ops.length + ' steps to "' + r.it.name + '". ' + (ch.ok ? 'Fits the console rules.' : 'Problems: ' + ch.problems.join(' ')), { applied: n, ok: ch.ok }); } });
        T.register({ id: 'paint_check', group: 'art', permission: 'read', output: 'problems and notes in plain words', about: 'Check a picture against its console\'s rules (size, colours, texture memory, tile budget) and say what to fix.', args: { id: 'picture id or name' }, fn: (a, c) => { const r = need(a, c); if (r.err) return r.err; const ch = N.check(r.doc); return ok((ch.ok ? 'Fits ' + N.profile(r.doc.profile).name + '. ' : 'Does not fit yet: ' + ch.problems.join(' ') + ' ') + ch.notes.join(' '), ch); } });
        T.register({ id: 'paint_use', group: 'art', permission: 'workspace', output: 'where the picture was added', about: 'Put a picture into the game\'s asset library so the engines use it: as = sky (backdrop), land (ground / floor), building or prop. Needs the studio page (it makes the PNG).', args: { id: 'picture id or name', as: 'sky | land | building | prop' }, fn: (a, c) => {
            const r = need(a, c); if (r.err) return r.err; const as = String(a.as || '').toLowerCase(); if (!['sky', 'land', 'building', 'prop'].includes(as)) return no('as must be sky, land, building or prop.'); if (!N.dataUrl) return no('Putting a picture into the asset library needs the studio page.');
            const ent = N.useAsAsset(r.P, r.it, as); dirty(c); return ok('Added "' + r.it.name + '" to the asset library as ' + as + ' and chose it.', ent); } });
        return true;
    };
    /* add a picture to P.assets (the shared library every engine reads) and pick it */
    N.useAsAsset = (P, it, cat) => {
        const A = P.assets = P.assets || {}; A.imports = A.imports || { sky: [], land: [], building: [], prop: [] }; ['sky', 'land', 'building', 'prop'].forEach(k => { A.imports[k] = A.imports[k] || []; }); A.buildings = A.buildings || []; A.props = A.props || [];
        const d = N.decode(it.doc), ent = { id: cat + '_paint_' + it.id, name: it.name.slice(0, 24), image: N.dataUrl(d) }, l = A.imports[cat], at = l.findIndex(e => e.id === ent.id); if (at >= 0) l[at] = ent; else l.push(ent);
        if (cat === 'sky') A.sky = ent.image; else if (cat === 'land') A.land = ent.image; else if (cat === 'building') { if (!A.buildings.includes(ent.id)) A.buildings.push(ent.id); } else { if (!A.props.includes(ent.id)) A.props.push(ent.id); }
        return ent;
    };
    if (typeof module !== 'undefined') { try { N.install(require('./nrtools.js')); } catch (e) { /* the page installs it */ } module.exports = N; } else { root.NRPaint = N; if (root.NRTools) N.install(root.NRTools); }
})(typeof self !== 'undefined' ? self : this);
