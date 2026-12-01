/* nrkarttrack.js - the SNES Mode 7 kart circuit maker.
 * The kart ROM (snes/kart) draws its road from a 1024x1024 picture cut into 8x8 tiles (a 128x128 map of up to 256 tiles), a surface map the physics
 * reads (grass / road / boost / wall), and 64 waypoints the rivals drive. This module makes all of that from a handful of control points,
 * the same recipe the original asset script used, so a user can draw ANY closed circuit, choose its colours, and export it into the ROM
 * (NRSnes.patchKart reads the ROM's own "NRGLYT1" layout table, so the data goes exactly where the engine reads it).
 *
 *   NRKartTrack.DEFAULT                      -> the circuit the ROM ships with (spec)
 *   NRKartTrack.validate(spec)               -> {ok, problems:[plain words], length}   (checked before every build)
 *   NRKartTrack.path(spec)                   -> {dense:[[x,y]], wps:[[x,y]x64], length}   (for drawing the editor preview)
 *   NRKartTrack.build(spec)                  -> {tiles, map, surf, wp, pal:{index:[r,g,b]}, startAngle, tilesUsed, tolerance, length}
 *   NRKartTrack.random(seed)                 -> a fresh valid circuit spec
 * spec = { points:[[x,y]...6..20 inside 100..930], width:30..64, boosts:[waypoint numbers 0..63], colors:{grass1,grass2,road1,road2,kerbA,kerbB,dash,sand,line1,line2,boost1,boost2,wall1,wall2,sky:[15 colours]} }
 * Pure JavaScript, no files, no network: it runs in the studio page and in node tests. */
(function (root) {
    'use strict';
    const K = {}, S = 1024, NW = 64, MARGIN = 100, MAXP = 930;
    K.DEFAULT = {
        points: [[210, 800], [150, 600], [190, 380], [330, 220], [540, 160], [730, 230], [850, 380], [790, 520], [660, 560], [700, 700], [860, 790], [760, 900], [540, 930], [400, 840], [340, 720], [300, 860]],
        width: 50, boosts: [14, 33, 50],
        colors: { grass1: [48, 144, 56], grass2: [40, 128, 48], road1: [112, 112, 120], road2: [96, 96, 112], kerbA: [240, 240, 240], kerbB: [216, 48, 48], dash: [232, 216, 120], sand: [208, 184, 120], line1: [16, 16, 24], line2: [240, 240, 240], boost1: [248, 208, 56], boost2: [248, 120, 40], wall1: [104, 80, 56], wall2: [80, 56, 40],
            sky: [[88, 144, 232], [96, 160, 232], [104, 168, 240], [120, 184, 240], [136, 192, 248], [160, 208, 248], [176, 216, 248], [200, 232, 248], [248, 248, 248], [232, 240, 248], [96, 104, 144], [80, 88, 128], [64, 72, 112], [120, 130, 164], [150, 158, 184]] }
    };
    /* palette slots in the Mode 7 palette (colours 0-127 belong to the circuit; 128+ are the kart sprites and are never touched) */
    K.SLOT = { grass1: 32, grass2: 33, road1: 34, road2: 35, kerbA: 36, kerbB: 37, dash: 38, sand: 39, line1: 40, line2: 41, boost1: 42, boost2: 43, wall1: 44, wall2: 45 };
    const clone = o => JSON.parse(JSON.stringify(o));
    const rgbOk = c => Array.isArray(c) && c.length === 3 && c.every(v => isFinite(v));
    const rgb = (c, d) => rgbOk(c) ? c.map(v => Math.max(0, Math.min(255, Math.round(+v)))) : d;
    const norm = spec => {
        const D = K.DEFAULT, s = spec || {}, out = { points: (s.points || D.points).map(p => [Math.round(+p[0]), Math.round(+p[1])]), width: Math.round(+s.width || D.width), boosts: (Array.isArray(s.boosts) ? s.boosts : D.boosts).map(v => Math.round(+v)).filter(v => v >= 0 && v < NW), colors: {} };
        const c = s.colors || {}; for (const k of Object.keys(D.colors)) if (k !== 'sky') out.colors[k] = rgb(c[k], D.colors[k]);
        out.colors.sky = D.colors.sky.map((d, i) => rgb(c.sky && c.sky[i], d)); return out;
    };
    const cr = (p0, p1, p2, p3, t) => [0, 1].map(i => 0.5 * ((2 * p1[i]) + (-p0[i] + p2[i]) * t + (2 * p0[i] - 5 * p1[i] + 4 * p2[i] - p3[i]) * t * t + (-p0[i] + 3 * p1[i] - 3 * p2[i] + p3[i]) * t * t * t));
    K.path = spec => {
        const s = norm(spec), P = s.points, n = P.length, dense = [];
        for (let i = 0; i < n; i++) for (let k = 0; k < 40; k++) dense.push(cr(P[(i - 1 + n) % n], P[i], P[(i + 1) % n], P[(i + 2) % n], k / 40));
        const cum = [0]; for (let i = 1; i <= dense.length; i++) cum.push(cum[i - 1] + Math.hypot(dense[i % dense.length][0] - dense[i - 1][0], dense[i % dense.length][1] - dense[i - 1][1]));
        const len = cum[cum.length - 1], wps = []; let j = 0;
        for (let w = 0; w < NW; w++) { const target = len * w / NW; while (j < dense.length - 1 && cum[j + 1] < target) j++; const f = (target - cum[j]) / Math.max(1e-6, cum[j + 1] - cum[j]), a = dense[j], b = dense[(j + 1) % dense.length]; wps.push([a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f]); }
        return { dense, wps, length: Math.round(len), spec: s };
    };
    const segX = (a, b, c, d) => { const o = (p, q, r) => Math.sign((q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])); return o(a, b, c) !== o(a, b, d) && o(c, d, a) !== o(c, d, b); };
    K.validate = spec => {
        const problems = [], s = norm(spec);
        if (s.points.length < 6 || s.points.length > 20) problems.push('A circuit needs 6 to 20 corner points (this one has ' + s.points.length + ').');
        if (s.points.some(p => !(p[0] >= MARGIN && p[0] <= MAXP && p[1] >= MARGIN && p[1] <= MAXP))) problems.push('Every point must stay inside the grass field (keep points away from the outer wall).');
        if (!(s.width >= 30 && s.width <= 64)) problems.push('Road width must be 30 to 64.');
        if (problems.length) return { ok: false, problems, length: 0 };
        const { dense, wps, length } = K.path(s), dec = dense.filter((_, i) => i % 6 === 0), m = dec.length;
        if (length < 1500 || length > 6500) problems.push('The lap is ' + length + ' long; make it between 1500 and 6500 (about 2 to 8 seconds per corner at normal speed).');
        let cross = false, close = false;
        for (let i = 0; i < m && !cross; i++) for (let j = i + 2; j < m; j++) { if (i === 0 && j === m - 1) continue; if (segX(dec[i], dec[(i + 1) % m], dec[j], dec[(j + 1) % m])) { cross = true; break; } }
        if (cross) problems.push('The road crosses itself. Move the points so the circuit is one loop that never crosses.');
        else {
            const min = s.width + 14; for (let i = 0; i < NW && !close; i++) for (let j = i + 5; j < NW; j++) { if (NW - (j - i) < 5) continue; if (Math.hypot(wps[i][0] - wps[j][0], wps[i][1] - wps[j][1]) < min) { close = true; break; } }
            if (close) problems.push('Two parts of the road are closer than the road width. Pull them apart.');
        }
        let sharp = false; for (let i = 0; i < NW; i++) { const a = wps[(i + NW - 2) % NW], b = wps[i], c = wps[(i + 2) % NW]; const a1 = Math.atan2(b[1] - a[1], b[0] - a[0]), a2 = Math.atan2(c[1] - b[1], c[0] - b[0]); let d = Math.abs(a2 - a1); if (d > Math.PI) d = 2 * Math.PI - d; if (d > 2.6) sharp = true; }
        if (sharp) problems.push('A corner is a hairpin that the karts cannot take. Use more points to round it off.');
        return { ok: problems.length === 0, problems, length };
    };
    K.random = seed => {
        let r = (seed >>> 0) || 1; const rnd = () => (r = (r * 1664525 + 1013904223) >>> 0) / 4294967296;
        for (let tries = 0; tries < 200; tries++) {
            const n = 8 + Math.floor(rnd() * 5), cx = 512, cy = 512, pts = [], R = 280 + rnd() * 100, ph = rnd() * 6.28;
            for (let i = 0; i < n; i++) { const a = ph + i / n * 6.2832, rr = R * (0.62 + rnd() * 0.5); pts.push([Math.round(cx + Math.cos(a) * rr), Math.round(cy + Math.sin(a) * rr * (0.8 + rnd() * 0.2))]); }
            const spec = { points: pts, width: 44 + Math.floor(rnd() * 12), boosts: [10, 30, 50] }; if (K.validate(spec).ok) return spec;
        }
        return clone(K.DEFAULT);
    };
    /* ---- the picture */
    K.build = spec => {
        const v = K.validate(spec); if (!v.ok) throw new Error(v.problems[0]);
        const { dense, wps, length, spec: s } = K.path(spec), C = s.colors, W = s.width, R0 = W / 2;
        const sl = K.SLOT, img = new Uint8Array(S * S), road = new Uint8Array(S * S);
        const disc = (buf, cx, cy, r, val) => { const x0 = Math.max(0, Math.floor(cx - r)), x1 = Math.min(S - 1, Math.ceil(cx + r)), y0 = Math.max(0, Math.floor(cy - r)), y1 = Math.min(S - 1, Math.ceil(cy + r)), r2 = r * r; for (let y = y0; y <= y1; y++) { const dy = y - cy; for (let x = x0; x <= x1; x++) { const dx = x - cx; if (dx * dx + dy * dy <= r2) buf[y * S + x] = val; } } };
        const line = (buf, a, b, r, val) => { const n = Math.max(1, Math.ceil(Math.hypot(b[0] - a[0], b[1] - a[1]))); for (let i = 0; i <= n; i++) disc(buf, a[0] + (b[0] - a[0]) * i / n, a[1] + (b[1] - a[1]) * i / n, r, val); };
        const nd = dense.length; for (let i = 0; i < nd; i++) line(road, dense[i], dense[(i + 1) % nd], R0, 1);
        const inner = new Uint8Array(S * S); inner.set(road);
        for (let it = 0; it < 3; it++) { const src = inner.slice(); for (let y = 1; y < S - 1; y++) for (let x = 1; x < S - 1; x++) { const i = y * S + x; inner[i] = src[i] && src[i - 1] && src[i + 1] && src[i - S] && src[i + S] ? 1 : 0; } }
        const G1 = sl.grass1, G2 = sl.grass2;
        for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) { const i = y * S + x; let c = ((x >> 4) + (y >> 4)) & 1 ? G1 : G2; if (x > 940 || x < 84 || y < 84 || y > 940) c = ((x >> 3) + (y >> 3)) & 1 ? sl.wall1 : sl.wall2; if (road[i]) c = ((x >> 3) + (y >> 3)) & 1 ? sl.road1 : sl.road2; img[i] = c; }
        const dash = new Uint8Array(S * S); for (let j = 0; j < nd; j += 6) line(dash, dense[j], dense[(j + 3) % nd], 1, 1);
        for (let i = 0; i < S * S; i++) if (dash[i] && inner[i]) img[i] = sl.dash;
        for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) { const i = y * S + x; if (road[i] && !inner[i]) img[i] = (((x / 6 | 0) + (y / 6 | 0)) & 1) ? sl.kerbA : sl.kerbB; }
        /* start line across the road at waypoint 0 */
        const frame = (a, b) => { const ang = Math.atan2(b[1] - a[1], b[0] - a[0]); return { nx: -Math.sin(ang), ny: Math.cos(ang), tx: Math.cos(ang), ty: Math.sin(ang), ang }; };
        { const p0 = wps[0], f = frame(p0, wps[1]); for (let q0 = -(W / 2 | 0); q0 <= (W / 2 | 0); q0++) for (let q = -4; q < 4; q++) { const px = Math.floor(p0[0] + f.nx * q0 + f.tx * q), py = Math.floor(p0[1] + f.ny * q0 + f.ty * q); if (px >= 0 && px < S && py >= 0 && py < S && road[py * S + px]) img[py * S + px] = (((q0 / 4 | 0) + (q / 4 | 0)) & 1) ? sl.line1 : sl.line2; } }
        for (const wi of s.boosts) { const a = wps[wi], f = frame(a, wps[(wi + 1) % NW]); for (let q0 = -9; q0 <= 9; q0++) for (let q = -9; q <= 9; q++) { const ch = Math.abs(q) - (Math.abs(q0) >> 1), col = ((ch + 20) % 8 + 8) % 8 < 4 ? sl.boost1 : sl.boost2, px = Math.floor(a[0] + f.nx * q0 + f.tx * q), py = Math.floor(a[1] + f.ny * q0 + f.ty * q); if (px >= 0 && px < S && py >= 0 && py < S && road[py * S + px] && Math.abs(q) <= 8 && Math.abs(q0) <= 8 && ((q + Math.abs(q0)) % 6 + 6) % 6 < 3) img[py * S + px] = col; } }
        /* cut into tiles; merge near-identical tiles until at most 256 are left */
        const NT = 128 * 128, tiles = new Uint8Array(NT * 64);
        for (let ty = 0; ty < 128; ty++) for (let tx = 0; tx < 128; tx++) { const t = (ty * 128 + tx) * 64; for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) tiles[t + y * 8 + x] = img[(ty * 8 + y) * S + tx * 8 + x]; }
        const keyOf = i => { let s2 = ''; const o = i * 64; for (let k = 0; k < 64; k++) s2 += String.fromCharCode(tiles[o + k]); return s2; };
        const uniqIdx = new Map(), first = [], cnt = [], inv = new Int32Array(NT);
        for (let i = 0; i < NT; i++) { const k = keyOf(i); let u = uniqIdx.get(k); if (u === undefined) { u = first.length; uniqIdx.set(k, u); first.push(i); cnt.push(0); } cnt[u]++; inv[i] = u; }
        const U = first.length, dist = (a, b, lim) => { let d = 0; const oa = first[a] * 64, ob = first[b] * 64; for (let k = 0; k < 64; k++) if (tiles[oa + k] !== tiles[ob + k] && ++d > lim) return d; return d; };
        let reps = null, mp = new Int32Array(U), T = 0;
        if (U <= 256) { reps = first.map((_, i) => i); for (let i = 0; i < U; i++) mp[i] = i; }
        else {
            const order = Array.from({ length: U }, (_, i) => i).sort((a, b) => cnt[b] - cnt[a]);
            for (T = 1; ; T = Math.min(64, T * 2)) {
                const rp = []; let over = false;
                for (const k of order) { let best = -1, bd = 99; for (let ri = 0; ri < rp.length; ri++) { const d = dist(k, rp[ri], Math.min(bd - 1, T)); if (d < bd) { bd = d; best = ri; if (d === 0) break; } } if (best >= 0 && bd <= T) mp[k] = best; else { rp.push(k); mp[k] = rp.length - 1; if (rp.length > 256) { over = true; break; } } }
                if (!over) { reps = rp; break; } if (T >= 64) throw new Error('This circuit has too much detail for the 256 tiles the console can hold. Use fewer points or a wider road.');
            }
        }
        const tilesOut = new Uint8Array(256 * 64); reps.forEach((u, i) => tilesOut.set(tiles.subarray(first[u] * 64, first[u] * 64 + 64), i * 64));
        const map = new Uint8Array(NT); for (let i = 0; i < NT; i++) map[i] = mp[inv[i]];
        /* what the physics sees per 8x8 tile: 0 grass, 1 road, 2 boost, 4 wall band (taken from the tile's own picture) */
        const surf = new Uint8Array(NT);
        for (let ty = 0; ty < 128; ty++) for (let tx = 0; tx < 128; tx++) { let boost = 0, roadpx = 0, wall = 0; for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) { const i = (ty * 8 + y) * S + tx * 8 + x, c = img[i]; if (c === sl.boost1 || c === sl.boost2) boost++; if (road[i]) roadpx++; if (c === sl.wall1 || c === sl.wall2) wall++; } surf[ty * 128 + tx] = boost > 6 ? 2 : roadpx >= 32 ? 1 : wall > 32 ? 4 : 0; }
        /* 64 waypoints: x, y, then the road's sideways direction (signed bytes) so rivals can pick a lane */
        const wp = new Uint8Array(NW * 6);
        for (let i = 0; i < NW; i++) { const a = wps[(i + NW - 1) % NW], b = wps[(i + 1) % NW], dx = b[0] - a[0], dy = b[1] - a[1], L = Math.hypot(dx, dy) || 1, x = Math.round(wps[i][0]), y = Math.round(wps[i][1]); wp[i * 6] = x & 255; wp[i * 6 + 1] = x >> 8; wp[i * 6 + 2] = y & 255; wp[i * 6 + 3] = y >> 8; wp[i * 6 + 4] = Math.round(-dy / L * 127) & 255; wp[i * 6 + 5] = Math.round(dx / L * 127) & 255; }
        const f0 = frame(wps[0], wps[1]), startAngle = Math.round((((f0.ang + Math.PI / 2) / (2 * Math.PI) * 256) % 256 + 256) % 256) & 255;
        const pal = {}; for (const k of Object.keys(sl)) pal[sl[k]] = C[k]; C.sky.forEach((c, i) => { pal[1 + i] = c; });
        return { tiles: tilesOut, map, surf, wp, pal, startAngle, tilesUsed: reps.length, tolerance: T, length };
    };
    if (typeof module !== 'undefined') module.exports = K; else root.NRKartTrack = K;
})(typeof self !== 'undefined' ? self : this);
