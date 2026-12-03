/* nrringtex.js (v1.0) - the painted details that make a 3D wrestling match read like a late-1990s AKI game.
 *
 * WrestleMania 2000 / No Mercy get most of their detail from small hand-painted textures rather than polygons: a
 * painted face on the head, trunk and singlet patterns, a canvas with a logo and wear, an apron banner, spiral ropes,
 * turnbuckle pads, a crowd of drawn people behind the barricade and a video wall showing the show. This module draws
 * all of those procedurally into RGBA images the software renderer already understands (NR3D.texQuad / texBox and the
 * faceTex / clothTex hooks in NRAnim), from the project's own colours and names, so a renamed show or a recoloured
 * ring repaints them.
 *
 * Everything here is data in, pixels out: deterministic (same input, same texture), no canvas and no files.
 *   const T = NRingTex;
 *   T.mat(cfg)            ring canvas, woven and scuffed, with the show's mark in the middle
 *   T.apron(cfg)          skirt with pleats, gold trim and the show name
 *   T.pad(cfg)            turnbuckle pad with trim and a star
 *   T.crowd(cfg, layer)   one billboard of drawn crowd (layer 0 front, 1 back)
 *   T.tron(cfg)           the video wall
 *   T.face(o)             a painted face: eyes, brows, nose, mouth, beard, paint, sweat
 *   T.tights(o)           cloth for trunks / a singlet, with a pattern
 */
(function (root) {
    'use strict';
    const T = {};

    /* ------------------------------------------------------------------ pixels, colour, noise */
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    const mk = (w, h, fn) => {
        const d = new Uint8Array(w * h * 4);
        for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) fn(x, y, (y * w + x) * 4, d);
        return { w, h, data: d };
    };
    const put = (im, x, y, r, g, b) => {
        x = Math.round(x); y = Math.round(y);
        if (x < 0 || y < 0 || x >= im.w || y >= im.h) return;
        const i = (y * im.w + x) * 4, d = im.data;
        d[i] = clamp(r, 0, 255); d[i + 1] = clamp(g, 0, 255); d[i + 2] = clamp(b, 0, 255); d[i + 3] = 255;
    };
    const mix = (a, b, t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
    /* the project stores arena colours in the hardware's 5-bit range; textures want 0..255 */
    T.c8 = c => {
        const a = Array.isArray(c) ? c : [c || 0, c || 0, c || 0];
        const hi = Math.max(a[0] | 0, a[1] | 0, a[2] | 0);
        return hi <= 31 ? [Math.round(a[0] * 255 / 31), Math.round(a[1] * 255 / 31), Math.round(a[2] * 255 / 31)] : [a[0] | 0, a[1] | 0, a[2] | 0];
    };
    const rngOf = seed => { let s = (seed >>> 0) || 7; return () => (s = (s * 1664525 + 1013904223) >>> 0) / 4294967296; };
    const shade = (c, k) => [clamp(c[0] * k, 0, 255), clamp(c[1] * k, 0, 255), clamp(c[2] * k, 0, 255)];
    const hash = (x, y, s) => { let h = (x * 374761393 + y * 668265263 + (s | 0) * 2147483647) | 0; h = (h ^ (h >>> 13)) * 1274126177; return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };

    /* a 3x5 font: big enough to letter an apron or a video wall at texture size, small enough to stay crisp */
    const FONT = {
        A: '010,101,111,101,101', B: '110,101,110,101,110', C: '011,100,100,100,011', D: '110,101,101,101,110',
        E: '111,100,110,100,111', F: '111,100,110,100,100', G: '011,100,101,101,011', H: '101,101,111,101,101',
        I: '111,010,010,010,111', J: '001,001,001,101,010', K: '101,101,110,101,101', L: '100,100,100,100,111',
        M: '101,111,111,101,101', N: '101,111,111,111,101', O: '010,101,101,101,010', P: '110,101,110,100,100',
        Q: '010,101,101,110,011', R: '110,101,110,101,101', S: '011,100,010,001,110', T: '111,010,010,010,010',
        U: '101,101,101,101,011', V: '101,101,101,101,010', W: '101,101,111,111,101', X: '101,101,010,101,101',
        Y: '101,101,010,010,010', Z: '111,001,010,100,111', '0': '111,101,101,101,111', '1': '010,110,010,010,111',
        '2': '110,001,010,100,111', '3': '110,001,010,001,110', '4': '101,101,111,001,001', '5': '111,100,110,001,110',
        '6': '011,100,111,101,011', '7': '111,001,010,010,010', '8': '111,101,111,101,111', '9': '111,101,111,001,110',
        ' ': '000,000,000,000,000', '.': '000,000,000,000,010', '-': '000,000,111,000,000', '&': '010,101,010,101,011',
        ':': '000,010,000,010,000', "'": '010,010,000,000,000'
    };
    T.textW = (t, s) => String(t).length * 4 * s - s;
    T.textIn = (im, text, x, y, s, col, dith) => {
        const str = String(text || '').toUpperCase(); let cx = x;
        for (const ch of str) {
            const g = (FONT[ch] || FONT[' ']).split(',');
            for (let ry = 0; ry < 5; ry++) for (let rx = 0; rx < 3; rx++) if (g[ry][rx] === '1') {
                for (let yy = 0; yy < s; yy++) for (let xx = 0; xx < s; xx++) put(im, cx + rx * s + xx, y + ry * s + yy, col[0], col[1], col[2]);
            }
            if (dith) for (let yy = 0; yy < 5 * s; yy++) put(im, cx + 3 * s, y + yy, col[0] * .5, col[1] * .5, col[2] * .5);
            cx += 4 * s;
        }
        return cx - x;
    };
    T.textFit = (text, w, maxScale) => {
        const n = String(text || '').length || 1;
        return Math.max(1, Math.min(maxScale || 3, Math.floor((w - 4) / (n * 4))));
    };
    T.disc = (im, cx, cy, r, col) => {
        for (let y = Math.floor(cy - r); y <= cy + r; y++) for (let x = Math.floor(cx - r); x <= cx + r; x++) {
            const d = Math.hypot(x + .5 - cx, y + .5 - cy); if (d <= r) put(im, x, y, col[0], col[1], col[2]);
        }
    };
    T.ring = (im, cx, cy, r, thick, col) => {
        for (let y = Math.floor(cy - r - 1); y <= cy + r + 1; y++) for (let x = Math.floor(cx - r - 1); x <= cx + r + 1; x++) {
            const d = Math.hypot(x + .5 - cx, y + .5 - cy); if (Math.abs(d - r) <= thick) put(im, x, y, col[0], col[1], col[2]);
        }
    };
    T.rect = (im, x0, y0, x1, y1, col) => { for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) put(im, x, y, col[0], col[1], col[2]); };

    /* ------------------------------------------------------------------ the ring */
    /* canvas: woven cloth, seams, scuffs and the show's mark, all from the project's mat and ring colours */
    T.mat = cfg => {
        cfg = cfg || {}; const C = cfg.colors || {}, base = T.c8(C.mat || [8, 18, 30]), ringC = T.c8(C.ring || [24, 8, 10]), gold = [246, 196, 74];
        const dark = shade(base, .78), lite = shade(base, 1.12), rnd = rngOf(11 + (cfg.seed | 0));
        const im = mk(128, 128, (x, y, i, d) => {
            let c = base;
            /* the weave: two-pixel threads in both directions, then slow staining and scuffs */
            if ((x & 1) === 0 && (y & 1) === 0) c = mix(c, lite, .18);
            else if ((x & 1) === 1 && (y & 1) === 1) c = mix(c, dark, .16);
            const stain = hash(x >> 2, y >> 2, 5) * .16 + hash(x >> 5, y >> 5, 9) * .12;
            c = mix(c, dark, stain);
            if (Math.abs(x - 64) < 1 || Math.abs(y - 64) < 1) c = mix(c, dark, .25);          /* centre seam */
            d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255;
        });
        /* ring posts wear the canvas at the corners, and the crew wipe it in long streaks */
        for (let k = 0; k < 26; k++) {
            const x = 8 + rnd() * 112, y = 8 + rnd() * 112, len = 3 + rnd() * 12, horiz = rnd() < .5;
            for (let i = 0; i < len; i++) put(im, x + (horiz ? i : 0), y + (horiz ? 0 : i), dark[0], dark[1], dark[2]);
        }
        for (let k = 0; k < 5; k++) { const cx = 20 + rnd() * 88, cy = 20 + rnd() * 88, r = 2 + rnd() * 5; T.disc(im, cx, cy, r, mix(base, dark, .5)); }
        /* the mark: a gold ring, an inner ring and the show's initials, the way a canvas is painted */
        T.ring(im, 64, 64, 19, 1.5, mix(gold, base, .12));
        T.ring(im, 64, 64, 13, 1, mix(gold, base, .35));
        T.disc(im, 64, 64, 10, shade(base, .78));
        const title = cfg.title || 'SQUARED CIRCLE ICONS', words = title.split(/\s+/).filter(Boolean);
        const mark = words.length > 1 ? words.map(w => w[0]).join('').slice(0, 3) : title.slice(0, 4);
        const s = 1, tw = T.textW(mark, s);
        T.textIn(im, mark, Math.round(64 - tw / 2), 62, s, gold, false);
        return im;
    };
    /* apron: pleated skirt, gold trim, the show name across it */
    T.apron = cfg => {
        cfg = cfg || {}; const C = cfg.colors || {}, base = T.c8(C.apron || [12, 12, 16]), ringC = T.c8(C.ring || [24, 8, 10]), gold = [246, 196, 74];
        const im = mk(128, 32, (x, y, i, d) => {
            let c = base;
            const pleat = (x % 8) < 2 ? .22 : (x % 8) > 5 ? -.14 : 0;
            c = mix(c, pleat > 0 ? shade(base, 1.3) : shade(base, .7), Math.abs(pleat));
            if (y < 2) c = mix(c, gold, .85);                       /* top trim against the canvas */
            if (y > 29) c = mix(c, [0, 0, 0], .45);                  /* bottom shadow */
            d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255;
        });
        const title = String(cfg.title || 'SQUARED CIRCLE ICONS').toUpperCase();
        const words = title.split(/\s+/).filter(Boolean);
        const line = (words.length > 1 ? words.slice(0, 2).join(' ') : title).slice(0, 18);
        const s = 1, tw = T.textW(line, s);
        T.textIn(im, line, Math.round((128 - tw) / 2), Math.round((32 - 5 * s) / 2) + 1, s, gold, true);
        T.rect(im, 0, 2, 127, 2, mix(gold, base, .55));
        T.rect(im, 0, 29, 127, 29, mix(ringC, [0, 0, 0], .4));
        return im;
    };
    /* turnbuckle pad: padded leather, gold piping and a fold of highlight */
    T.pad = cfg => {
        cfg = cfg || {}; const C = cfg.colors || {}, base = T.c8(C.rope || [30, 24, 8]), gold = [246, 196, 74];
        const im = mk(32, 32, (x, y, i, d) => {
            const dx = (x - 15.5) / 15, dy = (y - 15.5) / 15, r = Math.hypot(dx, dy);
            let c = mix(base, [0, 0, 0], r * .35);
            if (r > .72 && r < .88) c = mix(c, gold, .8);
            if (r > .95) c = shade(base, .5);
            if ((x - y) > 18 && r < .7) c = mix(c, [255, 255, 255], .1);
            d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255;
        });
        for (let k = 0; k < 5; k++) {
            const a = -Math.PI / 2 + k * Math.PI * 2 / 5, a2 = a + Math.PI / 5;
            T.rect(im, 16 + Math.cos(a) * 7, 17 + Math.sin(a) * 7, 16 + Math.cos(a2) * 5, 17 + Math.sin(a2) * 5, mix(base, gold, .55));
        }
        return im;
    };

    /* ------------------------------------------------------------------ the room */
    /* a billboard of drawn people: skins, hair, shirts, raised arms, a few signs and camera flashes */
    T.crowd = (cfg, layer) => {
        cfg = cfg || {}; layer = layer | 0;
        const rnd = rngOf(21 + layer * 7), SKIN = [[214, 168, 128], [176, 122, 84], [132, 88, 58], [236, 198, 164], [96, 62, 42], [204, 148, 108]];
        const SHIRT = [[58, 66, 96], [96, 44, 44], [40, 52, 44], [92, 84, 64], [52, 48, 76], [110, 92, 60], [66, 84, 104], [84, 52, 72]];
        const HAIR = [[28, 22, 18], [62, 42, 26], [112, 84, 44], [22, 22, 26], [138, 128, 118], [86, 44, 30]];
        const dim = layer ? .62 : 1, rows = layer ? 3 : 4;
        const im = mk(96, 64, (x, y, i, d) => {
            const t = y / 63, c = mix([13 + layer * 4, 13 + layer * 3, 22 + layer * 5], [30 + layer * 6, 26 + layer * 5, 40 + layer * 6], t);
            d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255;
        });
        for (let r = 0; r < rows; r++) {
            const y0 = 12 + r * (14 - layer), scale = 1 - layer * .12;
            for (let k = 0; k < 11; k++) {
                const cx = 4 + k * 8.6 + (r & 1) * 3 + rnd() * 1.6, cy = y0 + rnd() * 2;
                const skin = SKIN[(rnd() * SKIN.length) | 0], shirt = SHIRT[(rnd() * SHIRT.length) | 0], hair = HAIR[(rnd() * HAIR.length) | 0];
                const torso = shade(shirt, dim * (.7 + rnd() * .5)), head = shade(skin, dim);
                /* shoulders and chest */
                for (let y = 0; y < 7 * scale; y++) for (let x = -4 * scale; x <= 4 * scale; x++) {
                    const w = 4.6 * scale - Math.abs(x) * .18;
                    if (Math.abs(x) <= w) put(im, cx + x, cy + 4 + y, torso[0], torso[1], torso[2]);
                }
                /* head, hair, and a hint of the face */
                T.disc(im, cx, cy + 1, 2.6 * scale, head);
                for (let y = -3 * scale; y <= 0; y++) for (let x = -2.6 * scale; x <= 2.6 * scale; x++) if (Math.hypot(x, y * 1.2) <= 2.7 * scale) put(im, cx + x, cy + 1 + y, hair[0], hair[1], hair[2]);
                if (!layer && rnd() < .5) { put(im, cx - 1, cy + 1, 20, 16, 14); put(im, cx + 1, cy + 1, 20, 16, 14); }
                /* a raised arm now and then */
                if (rnd() < .3) for (let y = 0; y < 6 * scale; y++) put(im, cx + 4 * scale, cy + 3 - y, skin[0], skin[1], skin[2]);
                /* a handheld sign over the rail */
                if (!layer && rnd() < .16) {
                    const sc = rnd() < .5 ? [214, 204, 184] : (rnd() < .5 ? [186, 58, 58] : [232, 200, 60]);
                    T.rect(im, cx - 5, cy - 7, cx + 5, cy - 3, sc);
                    T.rect(im, cx - 3, cy - 6, cx + 3, cy - 4, shade(sc, .55));
                }
            }
        }
        if (!layer) for (let k = 0; k < 4; k++) {         /* camera flashes */
            const x = 6 + rnd() * 84, y = 8 + rnd() * 40;
            put(im, x, y, 255, 252, 232); put(im, x - 1, y, 255, 246, 210); put(im, x + 1, y, 255, 246, 210); put(im, x, y - 1, 255, 246, 210); put(im, x, y + 1, 255, 246, 210);
        }
        return im;
    };
    /* the video wall (4:1, the shape of the screen box in the match): gold frame, show name, a live feed below */
    T.tron = cfg => {
        cfg = cfg || {}; const gold = [246, 196, 74], base = T.c8((cfg.colors || {}).mat || [8, 18, 30]);
        const W = 128, H = 32;
        const im = mk(W, H, (x, y, i, d) => {
            const edge = Math.min(x, y, W - 1 - x, H - 1 - y);
            let c;
            if (edge < 2) c = gold; else if (edge < 3) c = shade(gold, .5);
            else {
                c = mix([14, 16, 28], [30, 34, 54], y / (H - 1));
                if (y >= 20 && y <= 29 && x >= 4 && x <= 123) {                  /* the picture on the screen */
                    c = mix(base, [38, 52, 84], .5);
                    if (y === 24 || y === 27) c = mix(gold, c, .4);              /* ring ropes in the feed */
                    if ((Math.abs(x - 48) < 2 || Math.abs(x - 74) < 2 || Math.abs(x - 61) < 2) && y > 21 && y < 28) c = [228, 198, 162];  /* three wrestlers */
                    if (y > 28) c = shade(c, .55);
                }
                if (y % 2 === 0) c = shade(c, .82);                              /* scanlines */
            }
            d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255;
        });
        const title = String(cfg.title || 'SQUARED CIRCLE ICONS').toUpperCase();
        const words = title.split(/\s+/).filter(Boolean);
        const mark = (words.length > 1 ? words.map(w => w[0]).join('') : title).slice(0, 3);
        const s = T.textFit(mark, 34, 3), tw = T.textW(mark, s);
        T.textIn(im, mark, Math.round((W - tw) / 2) + 3, 3, s, gold, false);
        const sub = words.slice(-1)[0].slice(0, 16), ss = 1, sw = T.textW(sub, ss);
        if (sw < 76) T.textIn(im, sub, Math.round((W - sw) / 2) + 3, 14, ss, mix(gold, [255, 255, 255], .25), false);
        T.disc(im, 8, 10, 2, [224, 58, 58]);
        T.textIn(im, 'LIVE', 12, 8, 1, [236, 220, 200], false);
        return im;
    };
    T.face = o => {
        o = o || {};
        const skin = o.skin || [198, 144, 104], hair = o.hair || [34, 24, 18], eye = o.eye || [70, 52, 36];
        const beard = clamp(o.beard | 0, 0, 3), paint = clamp(o.paint | 0, 0, 3), heel = o.heel ? 1 : 0;
        const im = mk(32, 32, (x, y, i, d) => {
            const fy = y / 31, fx = (x - 15.5) / 15.5;
            let c = mix(shade(skin, 1.06), shade(skin, .82), fy * .9);            /* forehead lit, jaw in shadow */
            c = mix(c, shade(skin, .9), Math.min(1, Math.abs(fx) * .8) * .35);     /* cheek edges round off */
            if (y < 4) c = mix(c, hair, .35);
            if (Math.abs(fx) > .82) c = mix(c, shade(skin, .78), .7);               /* temple */
            d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255;
        });
        /* brow ridge shading */
        for (let x = 6; x < 26; x++) for (let y = 8; y < 10; y++) put(im, x, y, shade(skin, .9)[0], shade(skin, .9)[1], shade(skin, .9)[2]);
        /* eyes: socket, sclera, iris, pupil, catchlight */
        for (const sx of [-1, 1]) {
            const ex = 16 + sx * 5.4, ey = 11.5;
            T.disc(im, ex, ey, 3.1, shade(skin, .82));
            T.disc(im, ex, ey, 2.4, [238, 234, 226]);
            T.disc(im, ex + sx * .5, ey + .3, 1.5, eye);
            T.disc(im, ex + sx * .5, ey + .3, .8, [18, 14, 16]);
            put(im, ex + sx * .5 + 1, ey - 1, 250, 250, 250);
        }
        /* brows: flat for a face, tilted down toward the nose for a heel */
        for (const sx of [-1, 1]) for (let k = 0; k < 6; k++) {
            const bx = 16 + sx * (2.4 + k), by = 7 + (heel ? Math.round(k * .32) : Math.round(Math.abs(k - 3) * .18));
            for (let t = -1; t <= 1; t++) put(im, bx, by + t, hair[0], hair[1], hair[2]);
        }
        /* nose and mouth, with a line for the lips and a shadow under the lower lip */
        for (let y = 13; y < 21; y++) { const w = 1.6 - (y - 13) * .12; for (let x = -w; x <= w; x++) put(im, 16 + x, y, shade(skin, .92)[0], shade(skin, .92)[1], shade(skin, .92)[2]); }
        put(im, 15, 20, shade(skin, .7)[0], shade(skin, .7)[1], shade(skin, .7)[2]);
        put(im, 17, 20, shade(skin, .7)[0], shade(skin, .7)[1], shade(skin, .7)[2]);
        for (let x = 12; x <= 20; x++) put(im, x, 24, 116, 62, 58);
        for (let x = 13; x <= 19; x++) put(im, x, 25, 150, 92, 84);
        for (let x = 13; x <= 19; x++) put(im, x, 26, shade(skin, .74)[0], shade(skin, .74)[1], shade(skin, .74)[2]);
        /* facial hair: stubble, a goatee, or a full beard with a moustache */
        if (beard >= 1) for (let y = 22; y < 32; y++) for (let x = 4; x < 28; x++) {
            const edge = Math.abs(x - 15.5) / 15.5; if (edge > .82 - (y - 22) * .02) continue;
            if (beard === 1) { if (hash(x, y, 3) < .34) put(im, x, y, hair[0], hair[1], hair[2]); }
            else if (beard === 2) { if (y > 24 || (Math.abs(x - 15.5) < 4 && y > 20)) put(im, x, y, hair[0], hair[1], hair[2]); }
            else put(im, x, y, hair[0], hair[1], hair[2]);
        }
        if (beard >= 2) { for (let x = 11; x <= 21; x++) for (let y = 21; y <= 22; y++) put(im, x, y, hair[0], hair[1], hair[2]); }
        /* face paint: cheek stripes, an eye band, or a half mask */
        if (paint === 1) for (const sx of [-1, 1]) for (let k = 0; k < 3; k++) for (let y = 15; y < 21; y++) put(im, 16 + sx * (3 + k * 1.6), y, 200, 40, 44);
        if (paint === 2) for (let x = 4; x < 28; x++) for (let y = 9; y < 13; y++) if (hash(x, y, 7) > .12) put(im, x, y, 30, 30, 46);
        if (paint === 3) for (let y = 0; y < 32; y++) for (let x = 0; x < 32; x++) if (y < 18 || Math.abs(x - 15.5) > 10) put(im, x, y, mix([40, 34, 60], [90, 30, 46], y / 31)[0], mix([40, 34, 60], [90, 30, 46], y / 31)[1], mix([40, 34, 60], [90, 30, 46], y / 31)[2]);
        /* sweat: two highlights on the forehead and one on the cheek */
        for (const [sx, sy, r] of [[11, 5, 1], [21, 6, 1], [8, 17, 1]]) T.disc(im, sx, sy, r, mix(skin, [255, 255, 245], .55));
        return im;
    };
    /* a singlet chest panel: cloth in the trunks colour, trim down both sides and a small emblem - the AKI singlet */
    T.tights = o => {
        o = o || {};
        const base = o.base || [180, 60, 70], trim = o.trim || [30, 30, 36];
        const im = mk(32, 32, (x, y, i, d) => {
            let c = shade(base, ((x + y) & 1) ? 1.06 : .95);
            if (x < 4 || x > 27) c = trim;                                  /* side trim */
            if (y < 3) c = mix(trim, [0, 0, 0], .25);                        /* collar */
            if (y > 28) c = mix(base, trim, .6);
            if (Math.abs(x - 15.5) < 1 && y > 8) c = mix(c, [255, 255, 255], .12);
            d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255;
        });
        const mark = String(o.mark || '').toUpperCase().slice(0, 3);
        if (mark) { const tw = T.textW(mark, 1); T.textIn(im, mark, Math.round((32 - tw) / 2), 7, 1, mix(base, [255, 255, 255], .6), false); }
        else T.disc(im, 16, 10, 3, mix(base, [255, 246, 210], .55));
        return im;
    };
    /* trunks cloth: the pattern itself, with a waistband, no lettering, so it reads as tights and not as a label */
    T.trunks = o => {
        o = o || {};
        const base = o.base || [180, 60, 70], trim = o.trim || [30, 30, 36], gold = [240, 200, 90];
        const pat = clamp(o.pattern | 0, 0, 6), rnd = rngOf(41 + (o.seed | 0));
        const im = mk(32, 32, (x, y, i, d) => {
            let c = shade(base, ((x * 3 + y) & 3) ? 1.04 : .94);
            if (pat === 1) c = (x % 7) < 3 ? trim : base;                                      /* stripes */
            else if (pat === 2) { if (y > 25 - Math.abs(Math.sin(x * .8)) * 6) c = mix(base, [222, 132, 42], .8); }  /* flame hem */
            else if (pat === 3) { if (hash(x >> 1, y >> 1, 4) > .86) c = mix(base, gold, .8); }                          /* sparks */
            else if (pat === 4) { const n = hash(x >> 2, y >> 2, 6); c = n > .58 ? mix(base, trim, .5) : n < .3 ? mix(base, [255, 255, 255], .12) : base; } /* camo */
            else if (pat === 5) c = mix(base, shade(base, .4), y / 31);                        /* fade */
            else if (pat === 6) c = (x + y) < 30 ? base : mix(base, trim, .8);                  /* split */
            if (y < 3) c = mix(trim, [0, 0, 0], .2);                                            /* waistband */
            if (y === 3) c = gold;                                                              /* belt line */
            d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255;
        });
        for (let k = 0; k < 3; k++) { const x = 4 + rnd() * 24, y = 10 + rnd() * 18; put(im, x, y, mix(base, [255, 255, 255], .3)[0], mix(base, [255, 255, 255], .3)[1], mix(base, [255, 255, 255], .3)[2]); }
        return im;
    };

    /* ------------------------------------------------------------------ cache (the match builds these once per look) */
    const CACHE = new Map();
    T.shade = shade; T.mix = mix;
    T.get = (kind, key, build) => {
        const k = kind + '|' + key;
        if (!CACHE.has(k)) { CACHE.set(k, build()); if (CACHE.size > 96) CACHE.delete(CACHE.keys().next().value); }
        return CACHE.get(k);
    };
    T.clear = () => CACHE.clear();

    if (typeof module !== 'undefined') module.exports = T; else root.NRingTex = T;
})(typeof window !== 'undefined' ? window : globalThis);
