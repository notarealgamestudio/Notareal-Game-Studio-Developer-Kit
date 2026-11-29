/* nrpacks.js - starter art packs: a hero, its enemies, a four-tile sheet and a backdrop for each engine, so a new project
 * starts looking like a real game instead of placeholder blocks.
 *
 * Everything is drawn from a palette and a shape name, so a pack is a dozen numbers rather than a folder of files, and the
 * result lands in exactly the fields the existing editors already edit: project.sprites (chars tab) and project.tileset
 * (level tab / asset library). Nothing here is engine-specific data; it is the same sprite and tile format the packers read.
 *
 *   NRPacks.list('platformer')            -> packs for that engine (id, name, about, colours, shape, tiles, backdrop)
 *   NRPacks.hero(pack)                    -> {w,h,frames,pixels}     RGBA, ready for a canvas
 *   NRPacks.enemy(pack)                   -> {w,h,pixels}
 *   NRPacks.tileset(pack)                 -> {cols, tiles, w,h,pixels}    a sheet, 16px tiles in a row
 *   NRPacks.apply(project, pack, toUrl)   -> writes sprites, tileset and backdrop; toUrl(w,h,pixels) makes an image ref
 */
(function (root) {
    'use strict';
    const P = {};
    const W = 16, H = 24, TW = 16;

    /* ---- a tiny pixel buffer ---- */
    const buf = (w, h) => ({ w, h, px: new Uint8Array(w * h * 4) });
    const rgba = c => c.length === 4 ? c : [c[0], c[1], c[2], 255];
    const put = (b, x, y, c) => { x |= 0; y |= 0; if (x < 0 || y < 0 || x >= b.w || y >= b.h) return; const i = (y * b.w + x) * 4, q = rgba(c); b.px[i] = q[0]; b.px[i + 1] = q[1]; b.px[i + 2] = q[2]; b.px[i + 3] = q.length > 3 ? q[3] : 255; };
    const rect = (b, x, y, w, h, c) => { for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) put(b, x + i, y + j, c); };
    const ell = (b, cx, cy, rx, ry, c) => { for (let y = -ry; y <= ry; y++) for (let x = -rx; x <= rx; x++) if ((x * x) / (rx * rx) + (y * y) / (ry * ry) <= 1) put(b, cx + x, cy + y, c); };
    const line = (b, x0, y0, x1, y1, c) => { const n = Math.max(Math.abs(x1 - x0), Math.abs(y1 - y0)) || 1; for (let k = 0; k <= n; k++) put(b, Math.round(x0 + (x1 - x0) * k / n), Math.round(y0 + (y1 - y0) * k / n), c); };

    /* ---- the characters: one body shape, four ways to wear it ---- */
    P.SHAPES = { blob: 'Round body, big eyes', robo: 'Boxy body, visor and antenna', critter: 'Furry body with ears and a tail', knight: 'Helmet, plume and shoulder plates', imp: 'Small horned sprite with wings' };
    P.hero = (pack, frame) => {
        const b = buf(W, H), pal = pack.pal, skin = pal[1], skin2 = pal[2], dark = pal[0], eye = pal[3], accent = pal[4] || pal[3];
        const leg = [0, 1, 2, 1][(frame || 0) & 3];
        if (pack.shape === 'robo') {
            rect(b, 3, 9, 10, 10, skin); rect(b, 3, 9, 10, 1, skin2);
            rect(b, 4, 11, 8, 3, eye); rect(b, 5, 12, 2, 1, dark);
            rect(b, 7, 5, 2, 3, dark); put(b, 8, 4, accent);
            rect(b, 2, 10, 1, 5, skin2); rect(b, 13, 10, 1, 5, skin2);
            rect(b, 4, 19, 3, 3 + leg, dark); rect(b, 9, 19, 3, 3 - leg, dark);
        } else if (pack.shape === 'critter') {
            ell(b, 8, 15, 5, 6, skin); ell(b, 8, 10, 4, 4, skin);
            put(b, 5, 5, skin); put(b, 6, 6, skin); put(b, 11, 5, skin); put(b, 10, 6, skin);
            put(b, 6, 9, eye); put(b, 10, 9, eye); put(b, 8, 11, dark);
            line(b, 12, 16, 15, 13 + (frame % 2), accent);
            rect(b, 5, 20, 2, 3 + leg, dark); rect(b, 9, 20, 2, 3 - leg, dark);
        } else if (pack.shape === 'knight') {
            ell(b, 8, 16, 5, 5, skin); rect(b, 4, 19, 3, 3 + leg, dark); rect(b, 9, 19, 3, 3 - leg, dark);
            rect(b, 4, 5, 8, 7, skin2); rect(b, 5, 7, 6, 2, eye); rect(b, 7, 2, 2, 3, accent);
            rect(b, 2, 13, 3, 4, skin2); rect(b, 11, 13, 3, 4, skin2);
        } else if (pack.shape === 'imp') {
            ell(b, 8, 15, 4, 5, skin); ell(b, 8, 9, 4, 4, skin);
            put(b, 4, 5, accent); put(b, 12, 5, accent); put(b, 5, 6, accent); put(b, 11, 6, accent);
            put(b, 6, 8, eye); put(b, 10, 8, eye);
            line(b, 4, 13, 0, 9 + (frame % 2), skin2); line(b, 12, 13, 15, 9 + (frame % 2), skin2);
            rect(b, 6, 20, 2, 3 + leg, dark); rect(b, 9, 20, 2, 3 - leg, dark);
        } else {   /* blob */
            ell(b, 8, 15, 6, 7, skin); ell(b, 8, 9, 4, 4, skin2);
            put(b, 6, 8, eye); put(b, 10, 8, eye); put(b, 8, 10, dark); put(b, 8, 11, dark);
            rect(b, 4, 21, 3, 2 + leg, dark); rect(b, 9, 21, 3, 2 - leg, dark);
            put(b, 8, 3, accent); put(b, 8, 4, accent); put(b, 8, 5, accent);
        }
        return { w: W, h: H, frames: 4, pixels: b.px };
    };
    P.enemy = (pack, kind) => {
        const b = buf(12, 12), pal = pack.pal, body = kind === 'flyer' ? pal[2] : pal[1], dark = pal[0], eye = pal[3];
        ell(b, 6, 6, 5, 4, body);
        if (kind === 'hopper') { put(b, 2, 1, body); put(b, 9, 1, body); }
        if (kind === 'flyer') { line(b, 1, 3, 0, 1, body); line(b, 10, 3, 11, 1, body); }
        put(b, 4, 5, eye); put(b, 7, 5, eye); rect(b, 4, 8, 4, 1, dark);
        return { w: 12, h: 12, pixels: b.px };
    };
    /* ---- tiles: four 16x16 squares, one style per pack ---- */
    P.TILE_STYLES = ['grass', 'brick', 'metal', 'candy', 'circuit', 'sand'];
    P.tileset = (pack, n) => {
        const cols = Math.max(4, Math.min(48, n || 4)), b = buf(TW * cols, TW), pal = pack.pal, top = pal[1], mid = pal[2], dark = pal[0], hi = pal[3];
        for (let t = 0; t < cols; t++) {
            const x0 = t * TW;
            for (let y = 0; y < TW; y++) for (let x = 0; x < TW; x++) put(b, x0 + x, y, mid);
            const st = pack.tiles;
            if (st === 'grass') { rect(b, x0, 0, TW, 4, top); for (let x = 0; x < TW; x++) if ((x * 7 + t * 3) % 5 === 0) put(b, x0 + x, 4, top); for (let k = 0; k < 6; k++) put(b, x0 + ((k * 5 + t * 3) % TW), 8 + (k * 3) % 7, dark); }
            else if (st === 'brick') { for (let r = 0; r < 4; r++) { rect(b, x0, r * 4, TW, 1, dark); for (let c = 0; c < 2; c++) rect(b, x0 + ((c * 8 + (r % 2) * 4) % TW), r * 4, 1, 4, dark); } }
            else if (st === 'metal') { rect(b, x0 + 1, 1, TW - 2, TW - 2, t % 2 ? mid : top); for (const [x, y] of [[3, 3], [12, 3], [3, 12], [12, 12]]) put(b, x0 + x, y, hi); rect(b, x0 + 6, 7, 4, 2, dark); }
            else if (st === 'candy') { for (let k = 0; k < 8; k++) ell(b, x0 + 4 + (k * 5) % 11, 4 + (k * 7) % 11, 1, 1, k % 2 ? hi : top); rect(b, x0, 14, TW, 2, top); }
            else if (st === 'circuit') { for (let k = 0; k < 3; k++) { line(b, x0 + 2, 3 + k * 5, x0 + 13, 3 + k * 5, top); put(b, x0 + ((k * 6 + 4) % 14) + 1, 3 + k * 5, hi); } rect(b, x0 + 7, 1, 2, 14, dark); }
            else { for (let k = 0; k < 5; k++) line(b, x0 + 1 + k * 3, 2 + (k % 2) * 3, x0 + 2 + k * 3, 14, top); for (let k = 0; k < 4; k++) put(b, x0 + 3 + k * 3, 6 + (k * 5) % 8, dark); }
            rect(b, x0, 15, TW, 1, dark);
        }
        const names = []; for (let i = 0; i < cols; i++) names.push(['Ground', 'Block', 'Edge', 'Detail'][i % 4] + ' ' + pack.tiles);
        return { cols, w: TW * cols, h: TW, pixels: b.px, names };
    };

    /* ---- the packs themselves: two per engine, each with its own colours and style ---- */
    P.PACKS = [
        { id: 'mossy', engine: 'platformer', name: 'Mossy Ruins', about: 'A green ruin overgrown with vines: a round hero, hoppers and grass-brick ground.', pal: [[18, 40, 30], [96, 186, 122], [58, 128, 92], [244, 250, 210], [232, 196, 92]], shape: 'blob', tiles: 'grass', backdrop: [108, 186, 226] },
        { id: 'ember', engine: 'platformer', name: 'Ember City', about: 'Neon rooftops at dusk: a boxy courier in a visor, flying drones and metal tiles.', pal: [[20, 18, 34], [222, 96, 84], [58, 48, 92], [255, 226, 120], [120, 214, 255]], shape: 'robo', tiles: 'metal', backdrop: [36, 26, 62] },
        { id: 'neon', engine: 'arcade', name: 'Neon Fleet', about: 'Wireframe ships over a violet grid: a visored pilot, drone wingmen and circuit tiles.', pal: [[10, 8, 24], [96, 226, 255], [150, 96, 226], [255, 255, 255], [255, 120, 210]], shape: 'robo', tiles: 'circuit', backdrop: [14, 10, 34] },
        { id: 'candy', engine: 'arcade', name: 'Candy Comet', about: 'A pastel shooter: a round hero, jelly hoppers and striped candy blocks.', pal: [[92, 40, 78], [255, 172, 206], [255, 132, 168], [255, 255, 255], [120, 240, 200]], shape: 'blob', tiles: 'candy', backdrop: [255, 226, 240] },
        { id: 'pit', engine: 'fighting', name: 'Pit Champions', about: 'Two bruisers under arena lights: helmeted fighters, plumed, on stone and metal.', pal: [[24, 20, 26], [210, 96, 60], [120, 84, 58], [255, 240, 190], [230, 180, 60]], shape: 'knight', tiles: 'brick', backdrop: [64, 40, 44] },
        { id: 'dojo', engine: 'fighting', name: 'Dojo Dusk', about: 'A quiet dojo at sunset: a furry fighter, paper walls and sand floors.', pal: [[40, 24, 20], [226, 170, 110], [176, 112, 72], [255, 250, 236], [200, 60, 60]], shape: 'critter', tiles: 'sand', backdrop: [232, 172, 140] },
        { id: 'gem', engine: 'puzzle', name: 'Gem Garden', about: 'A cosy match-3 garden: a round helper, bright gems and candy blocks.', pal: [[30, 40, 52], [120, 224, 176], [86, 168, 210], [255, 255, 255], [255, 206, 96]], shape: 'blob', tiles: 'candy', backdrop: [30, 52, 64] },
        { id: 'glyph', engine: 'puzzle', name: 'Glyph Vault', about: 'An ancient vault of carved stones: a horned guardian and circuit-carved tiles.', pal: [[26, 22, 18], [200, 176, 120], [140, 112, 70], [255, 246, 200], [110, 220, 210]], shape: 'imp', tiles: 'circuit', backdrop: [40, 34, 28] },
        { id: 'tide', engine: 'cell', name: 'Tide Pool', about: 'The first pool: a pale cell, bright algae and mineral-veined water.', pal: [[6, 26, 38], [150, 240, 210], [86, 176, 200], [255, 255, 255], [255, 220, 120]], shape: 'blob', tiles: 'grass', backdrop: [6, 26, 38] },
        { id: 'vent', engine: 'cell', name: 'Vent Field', about: 'Black smokers and hot minerals: a rust cell, acid green food, dark stone.', pal: [[10, 8, 10], [214, 128, 78], [120, 60, 40], [255, 236, 180], [150, 240, 110]], shape: 'critter', tiles: 'metal', backdrop: [12, 10, 14] }
    ];
    P.list = engine => P.PACKS.filter(p => p.engine === engine);
    P.get = id => P.PACKS.find(p => p.id === id) || null;
    P.engines = () => [...new Set(P.PACKS.map(p => p.engine))];

    /* write the pack into a project, using toUrl(w,h,pixels) to turn a pixel buffer into an image reference */
    P.apply = (project, packOrId, toUrl) => {
        const pack = typeof packOrId === 'string' ? P.get(packOrId) : packOrId;
        if (!pack) return { ok: false, problems: ['unknown pack'], project: null };
        if (typeof toUrl !== 'function') return { ok: false, problems: ['apply needs a function that turns pixels into an image reference'], project: null };
        const out = JSON.parse(JSON.stringify(project || {}));
        out.sprites = out.sprites || {};
        const heroImg = toUrl(W, H, P.hero(pack, 0).pixels), walkImg = toUrl(W, H * 4, P.heroSheet(pack));
        out.sprites.hero = { image: walkImg, w: W, h: H, frames: 4 };
        for (const [id, kind] of [['walker', 'walker'], ['hopper', 'hopper'], ['flyer', 'flyer']]) {
            const e = P.enemy(pack, kind); out.sprites[id] = { image: toUrl(e.w, e.h, e.pixels), w: e.w, h: e.h, frames: 1 };
        }
        /* keep the project's tile count so existing level maps stay valid; the pack just repaints those tiles */
        const n = Math.max(4, (project && project.tileset && Array.isArray(project.tileset.cols)) ? project.tileset.cols.length : 4);
        const ts = P.tileset(pack, n);
        out.tileset = { image: toUrl(ts.w, ts.h, ts.pixels), cols: new Array(ts.cols).fill(3), names: ts.names };
        out.meta = out.meta || {}; out.meta.backdrop = pack.backdrop.slice();
        return { ok: true, problems: [], project: out, pack: { id: pack.id, name: pack.name, engine: pack.engine } };
    };
    /* one row of four frames, the layout the editors draw a sprite's animation from */
    P.heroSheet = pack => {
        const rows = [0, 1, 2, 3].map(f => P.hero(pack, f).pixels), out = new Uint8Array(W * H * 4 * 4);
        rows.forEach((px, i) => out.set(px, i * W * H * 4));
        return out;
    };
    /* ================================================================== 3D engine packs
     * The 3D engines (warfare, sandbox, store, RPG, frontier, skate) do not draw sprites: they paint a skyline, a ground
     * texture and a wall texture, and the ones that draw people build them from a colour look. So a 3D pack is a sky, a
     * ground tile, a wall tile and that look, and it lands in the slots the editors already own: project.assets.sky /
     * .land / .wall (the ASET textures the 3D engines upload, and what the Asset library tab edits) and
     * project.arcade.cfg.heroStyle (the look the 3D games hand to NRAnim). The skate pack also fills the shared cast,
     * because that ROM reads numeric sliders. */
    const mixc = (a, b, t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
    const mulc = (c, k) => [Math.max(0, Math.min(255, c[0] * k)), Math.max(0, Math.min(255, c[1] * k)), Math.max(0, Math.min(255, c[2] * k))];
    const h3 = (x, y, s) => { let h = Math.imul(x | 0, 374761393) ^ Math.imul(y | 0, 668265263) ^ Math.imul(s | 0, 2654435761); h = Math.imul(h ^ (h >>> 13), 1274126177); return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };

    P.SKY3D_STYLES = ['city', 'factory', 'mesa', 'hills', 'strip', 'neon', 'prairie'];
    P.LAND3D_STYLES = ['concrete', 'slab', 'asphalt', 'tile', 'lino', 'wood', 'grass', 'sand', 'snow', 'rust'];
    P.WALL3D_STYLES = ['brick', 'metal', 'wood', 'stone', 'plaster'];

    /* 256x96 skyline: gradient, sun or moon, stars, and a silhouette in the pack's style, so two packs never look alike */
    P.sky3d = pack => {
        const S = pack.sky, w = 256, h = 96, b = buf(w, h), base = h;
        for (let y = 0; y < h; y++) { const t = y / (h - 1), c = mixc(S.top, S.bottom, t); for (let x = 0; x < w; x++) put(b, x, y, c); }
        if (S.stars) for (let i = 0; i < 110; i++) { const x = (h3(i, 1, 7) * w) | 0, y = (h3(i, 2, 7) * 54) | 0, v = 190 + h3(i, 3, 7) * 60; put(b, x, y, [v, v, v * .92]); }
        if (S.sun) { const sx = S.sun[0], sy = S.sun[1], sr = S.sun[2] || 8, sc = S.sun[3] || [255, 240, 200]; ell(b, sx, sy, sr, sr, sc); ell(b, sx, sy, Math.max(1, sr - 3), Math.max(1, sr - 3), mixc(sc, [255, 255, 255], .35)); }
        const sil = S.sil || 'hills', dark = S.sil_col || mulc(S.bottom, .55), lit = S.win || [255, 214, 120];
        if (sil === 'city' || sil === 'neon') {
            let x = 0, i = 0;
            while (x < w) {
                const bw = 10 + ((h3(i, 4, 3) * 16) | 0), bh = 14 + ((h3(i, 5, 3) * 34) | 0);
                rect(b, x, base - bh, bw, bh, mixc(dark, mulc(dark, 1.25), h3(i, 6, 3)));
                if (sil === 'neon') { rect(b, x + 1, base - bh, 1, bh, S.neon || [90, 240, 255]); rect(b, x + bw - 2, base - bh + 3, 1, bh - 3, [255, 110, 200]); }
                for (let wy = base - bh + 4; wy < base - 4; wy += 6) for (let wx = x + 2; wx < x + bw - 2; wx += 4) if (h3(wx, wy, i) > .55) rect(b, wx, wy, 2, 2, lit);
                x += bw + 2; i++;
            }
        } else if (sil === 'factory') {
            rect(b, 0, base - 8, w, 8, dark);
            for (let i = 0; i < 8; i++) {
                const bx = (i * 33 + 4) % w, bh = 12 + ((h3(i, 8, 2) * 20) | 0);
                rect(b, bx, base - 8 - bh, 22, bh, mixc(dark, mulc(dark, 1.2), .5));
                rect(b, bx + 16, base - 8 - bh - 12, 3, 12, mulc(dark, 1.35));
                if (h3(i, 9, 2) > .4) rect(b, bx + 17, base - 26 - bh, 5, 3, [190, 190, 196]);
            }
            for (let x = 0; x < w; x += 32) rect(b, x, base - 3, 20, 3, [60, 58, 54]);
        } else if (sil === 'mesa') {
            rect(b, 0, base - 4, w, 4, dark);
            for (let k = 0; k < 3; k++) { const mx = (k * 86 + 10) % w, mw = 54 + k * 12, mh = 18 + k * 10, col = mixc(dark, S.mesa || [180, 110, 70], .18 + k * .16); rect(b, mx, base - 4 - mh, mw, mh, col); rect(b, mx + 8, base - 4 - mh - 6, mw - 20, 6, mulc(col, 1.08)); }
        } else if (sil === 'strip') {
            rect(b, 0, base - 10, w, 10, mulc(dark, 1.1));
            for (let i = 0; i < 5; i++) {
                const sx2 = i * 54 + 6, sw = 40, sh = 14 + (i % 2) * 4;
                rect(b, sx2, base - 10 - sh, sw, sh, mixc(dark, [230, 230, 226], .22));
                rect(b, sx2 + 3, base - 10 - sh, sw - 6, 4, i % 2 ? [220, 90, 90] : [90, 150, 210]);
                for (let wx = sx2 + 4; wx < sx2 + sw - 4; wx += 7) rect(b, wx, base - 10 - sh + 7, 4, 5, lit);
            }
            for (let x = 0; x < w; x += 24) { rect(b, x + 10, base - 8, 1, 6, [150, 150, 148]); put(b, x + 10, base - 9, [255, 236, 170]); }
        } else if (sil === 'prairie') {
            for (let x = 0; x < w; x++) { const top = base - 8 - Math.round((h3(x, 11, 5) + h3(x >> 2, 12, 5)) * 3); rect(b, x, top, 1, base - top, dark); }
            for (let x = 6; x < w; x += 28) { rect(b, x, base - 14, 1, 10, [96, 70, 46]); rect(b, x - 3, base - 15, 7, 1, [110, 82, 54]); }
        } else {
            for (let x = 0; x < w; x++) { const top = base - 10 - Math.round(Math.sin(x / 26) * 6 + h3(x, 13, 4) * 3); rect(b, x, top, 1, base - top, dark); }
        }
        return { w, h, pixels: b.px };
    };

    /* 32x32 ground tile, seamless in both directions (the patterns repeat on the tile period) */
    P.land3d = pack => {
        const L = pack.land, b = buf(32, 32), B = L.base, A = L.alt || mulc(B, .82), st = L.style, s = 11 + (pack.id.length || 1);
        for (let y = 0; y < 32; y++) for (let x = 0; x < 32; x++) put(b, x, y, mixc(B, A, h3(x, y, s) * .6 + h3(x >> 1, y >> 1, s + 3) * .2));
        if (st === 'concrete' || st === 'slab') {
            for (let x = 0; x < 32; x += 16) for (let y = 0; y < 32; y++) put(b, x, y, mulc(B, .72));
            for (let y = 0; y < 32; y += 16) for (let x = 0; x < 32; x++) put(b, x, y, mulc(B, .72));
            for (let i = 0; i < 30; i++) put(b, (h3(i, 3, s) * 32) | 0, (h3(i, 4, s) * 32) | 0, mulc(A, .9));
            if (st === 'slab') for (let k = 0; k < 5; k++) { const x = (h3(k, 5, s) * 28) | 0, y = (h3(k, 6, s) * 28) | 0; rect(b, x, y, 3 + ((h3(k, 7, s) * 4) | 0), 1, mulc(A, .8)); }
        } else if (st === 'asphalt') {
            for (let i = 0; i < 90; i++) put(b, (h3(i, 1, s) * 32) | 0, (h3(i, 2, s) * 32) | 0, mixc(A, [0, 0, 0], .25));
            for (let y = 0; y < 32; y++) put(b, 0, y, mulc(B, .84));
            for (let k = 0; k < 8; k++) { const x = (h3(k, 8, s) * 24) | 0, y = (h3(k, 9, s) * 24) | 0; line(b, x, y, x + 4, y + 3, mulc(A, .85)); }
        } else if (st === 'tile') {
            for (let y = 0; y < 32; y++) for (let x = 0; x < 32; x++) { const q = (Math.floor(x / 16) + Math.floor(y / 16)) & 1; put(b, x, y, mixc(q ? A : B, q ? B : A, h3(x, y, s) * .12)); }
            for (let k = 0; k < 32; k += 16) { for (let y = 0; y < 32; y++) put(b, k, y, mulc(A, .7)); for (let x = 0; x < 32; x++) put(b, x, k, mulc(A, .7)); }
        } else if (st === 'lino') {
            for (let y = 0; y < 32; y++) for (let x = 0; x < 32; x++) { const q = ((x >> 3) + (y >> 3)) & 1; put(b, x, y, mixc(q ? A : B, B, h3(x, y, s) * .18)); }
            for (let k = 0; k < 32; k += 8) { for (let y = 0; y < 32; y++) put(b, k, y, mulc(A, .78)); for (let x = 0; x < 32; x++) put(b, x, k, mulc(A, .78)); }
            for (let k = 0; k < 32; k += 8) for (let m = 0; m < 32; m += 8) put(b, k + 1, m + 1, mulc(B, 1.08));
        } else if (st === 'wood') {
            for (let y = 0; y < 32; y++) for (let x = 0; x < 32; x++) { const row = y >> 3, g = h3(x + row * 7, y, s); put(b, x, y, mixc(B, A, .25 + g * .55 + (row & 1) * .08)); }
            for (let y = 0; y < 32; y += 8) for (let x = 0; x < 32; x++) put(b, x, y, mulc(A, .62));
            for (let row = 0; row < 4; row++) for (let k = 0; k < 3; k++) { const x = (h3(row, k, s) * 30) | 0; line(b, x, row * 8 + 2 + (k & 1), x + 3, row * 8 + 4 + (k & 1) * 2, mulc(A, .85)); }
        } else if (st === 'grass') {
            for (let i = 0; i < 120; i++) { const x = (h3(i, 1, s) * 32) | 0, y = (h3(i, 2, s) * 32) | 0; line(b, x, y, x + ((i & 1) ? 1 : -1), y - 2, mixc(A, [210, 240, 150], .22)); }
            for (let i = 0; i < 20; i++) put(b, (h3(i, 5, s) * 32) | 0, (h3(i, 6, s) * 32) | 0, [250, 236, 140]);
        } else if (st === 'sand') {
            for (let k = 0; k < 10; k++) { const y = (h3(k, 1, s) * 32) | 0, x0 = (h3(k, 2, s) * 32) | 0; for (let x = 0; x < 10; x++) put(b, (x0 + x) & 31, y, mixc(B, [255, 244, 210], .3)); }
            for (let i = 0; i < 40; i++) put(b, (h3(i, 3, s) * 32) | 0, (h3(i, 4, s) * 32) | 0, mulc(A, .9));
        } else if (st === 'snow') {
            for (let i = 0; i < 70; i++) { const x = (h3(i, 1, s) * 32) | 0, y = (h3(i, 2, s) * 32) | 0; rect(b, x, y, 2, 2, mixc(B, [255, 255, 255], .55)); }
            for (let i = 0; i < 12; i++) put(b, (h3(i, 3, s) * 32) | 0, (h3(i, 4, s) * 32) | 0, mixc(A, [160, 184, 214], .5));
        } else {  /* rust */
            for (let i = 0; i < 60; i++) { const x = (h3(i, 1, s) * 30) | 0, y = (h3(i, 2, s) * 30) | 0; rect(b, x, y, 2, 2, mixc(A, [60, 34, 20], .45)); }
            for (let k = 0; k < 6; k++) { const x = (h3(k, 3, s) * 28) | 0; for (let y = 0; y < 32; y++) put(b, x, y, mixc(B, [190, 110, 50], .3)); }
        }
        return { w: 32, h: 32, pixels: b.px };
    };

    /* 32x32 wall tile */
    P.wall3d = pack => {
        const Wl = pack.wall, b = buf(32, 32), B = Wl.base, A = Wl.alt || mulc(B, .8), st = Wl.style, s = 23 + (pack.id.length || 1);
        for (let y = 0; y < 32; y++) for (let x = 0; x < 32; x++) put(b, x, y, mixc(B, A, h3(x, y, s) * .55 + h3(x >> 1, y >> 1, s + 2) * .18));
        if (st === 'brick') {
            for (let y = 0; y < 32; y++) for (let x = 0; x < 32; x++) { const row = y >> 3, off = (row & 1) ? 8 : 0, xx = (x + off) & 31; if ((y & 7) === 0 || (xx & 15) === 0) put(b, x, y, mixc(A, [210, 206, 196], .35)); else if (h3(x >> 4, row, s) > .7) put(b, x, y, mulc(B, .9)); }
        } else if (st === 'metal') {
            for (let x = 0; x < 32; x++) { put(b, 16, x, mulc(A, .7)); } for (let y = 0; y < 32; y++) { put(b, y, 16, mulc(A, .7)); }
            for (const [x, y] of [[3, 3], [12, 3], [3, 12], [12, 12], [19, 3], [28, 3], [19, 12], [28, 12], [3, 19], [28, 19], [3, 28], [28, 28]]) put(b, x, y, mixc(A, [230, 236, 244], .5));
            for (let i = 0; i < 40; i++) { const x = (h3(i, 1, s) * 32) | 0, y = (h3(i, 2, s) * 32) | 0; rect(b, x, y, 1, 2, mulc(B, .92)); }
            rect(b, 5, 22, 6, 2, mulc(A, .55));
        } else if (st === 'wood') {
            for (let x = 0; x < 32; x++) for (let y = 0; y < 32; y++) { const col = x >> 3, g = h3(x, y + col * 11, s); put(b, x, y, mixc(B, A, .2 + g * .6)); }
            for (let x = 0; x < 32; x += 8) for (let y = 0; y < 32; y++) put(b, x, y, mulc(A, .6));
            for (let k = 0; k < 8; k++) { const y = (h3(k, 3, s) * 30) | 0; line(b, (h3(k, 4, s) * 24) | 0, y, 31, y, mulc(A, .8)); }
        } else if (st === 'stone') {
            for (let y = 0; y < 32; y++) for (let x = 0; x < 32; x++) { const row = Math.floor(y / 11), off = (row & 1) ? 8 : 0, xx = (x + off) & 31; if (y % 11 === 0 || xx % 16 === 0) put(b, x, y, mixc(A, [40, 36, 32], .3)); else if (h3(xx >> 4, row, s) > .55) put(b, x, y, mixc(B, A, .35 + h3(x, y, s) * .3)); }
        } else {  /* plaster */
            for (let i = 0; i < 80; i++) { const x = (h3(i, 1, s) * 32) | 0, y = (h3(i, 2, s) * 32) | 0; rect(b, x, y, 2, 1, mixc(B, A, .45)); }
            for (let x = 0; x < 32; x++) { rect(b, x, 0, 1, 2, mulc(B, 1.08)); rect(b, x, 30, 1, 2, mulc(A, .72)); }
            for (let k = 0; k < 3; k++) { const x = (h3(k, 5, s) * 30) | 0, y = 8 + ((h3(k, 6, s) * 14) | 0); line(b, x, y, x + 2, y + 6, mulc(A, .82)); }
        }
        return { w: 32, h: 32, pixels: b.px };
    };

    /* ---- the 3D packs: two per engine, each its own skyline, ground, wall and character look ---- */
    P.PACKS3D = [
        {
            id: 'ashfront', engine: 'warfare', name: 'Ash Front', about: 'A dusk assault over a smoke-belching factory: concrete and steel ground, olive armour, a respirator helmet.',
            sky: { top: [18, 24, 40], bottom: [176, 140, 96], sil: 'factory', sun: [196, 70, 18, [248, 150, 70]] },
            land: { style: 'concrete', base: [116, 116, 110], alt: [86, 88, 84] }, wall: { style: 'metal', base: [104, 112, 124], alt: [62, 70, 82] },
            look: { skin: [196, 150, 112], hair: [26, 22, 20], hairStyle: 'short', shirt: [92, 110, 74], pants: [70, 88, 60], shoes: [34, 30, 26], helmet: [76, 94, 62], eye: [60, 44, 30], height: 1.04, bulk: 1.16 }
        },
        {
            id: 'polar', engine: 'warfare', name: 'Polar Siege', about: 'A whiteout on an arctic ridge: snow ground, frosted steel walls and a white-camo soldier with a pale helmet.',
            sky: { top: [120, 146, 178], bottom: [216, 228, 238], sil: 'hills', sun: [210, 26, 10, [250, 250, 255]], sil_col: [148, 162, 180] },
            land: { style: 'snow', base: [228, 236, 246], alt: [196, 210, 228] }, wall: { style: 'metal', base: [140, 150, 164], alt: [96, 106, 120] },
            look: { skin: [210, 166, 132], hair: [60, 50, 44], hairStyle: 'buzz', shirt: [220, 226, 232], pants: [186, 194, 208], shoes: [50, 50, 54], helmet: [232, 238, 244], eye: [60, 44, 30], height: 1.0, bulk: 1.1 }
        },
        {
            id: 'sunlit', engine: 'sandbox', name: 'Sunlit Kingdom', about: 'Bright hills and a golden sun: grass underfoot, warm brick castle walls, a red-shirted hero with a round cap.',
            sky: { top: [86, 160, 232], bottom: [178, 222, 246], sil: 'hills', sun: [206, 20, 9, [255, 240, 170]], sil_col: [80, 150, 90] },
            land: { style: 'grass', base: [84, 158, 74], alt: [56, 120, 56] }, wall: { style: 'brick', base: [196, 150, 110], alt: [150, 110, 78] },
            look: { skin: [232, 186, 150], hair: [54, 34, 22], hairStyle: 'short', cap: [212, 70, 58], shirt: [214, 72, 60], pants: [54, 88, 170], shoes: [60, 44, 34], eye: [50, 40, 30], height: .98, bulk: .98 }
        },
        {
            id: 'cloudtop', engine: 'sandbox', name: 'Cloudtop Circus', about: 'A pastel sky above a striped big top: pale tiles, cream plaster walls and an acrobat in bright clothes.',
            sky: { top: [108, 168, 236], bottom: [255, 198, 224], sil: 'hills', sun: [220, 18, 9, [255, 250, 210]], sil_col: [212, 138, 196] },
            land: { style: 'tile', base: [236, 226, 240], alt: [204, 188, 224] }, wall: { style: 'plaster', base: [250, 236, 210], alt: [226, 206, 178] },
            look: { skin: [226, 180, 150], hair: [206, 110, 60], hairStyle: 'ponytail', shirt: [96, 206, 190], pants: [240, 180, 70], shoes: [220, 80, 120], eye: [60, 44, 30], height: .94, bulk: .92 }
        },
        {
            id: 'nightshift', engine: 'store', name: 'Night Shift', about: 'A neon city at 2 a.m.: lino aisle floor, pale walls, a blue apron and a name badge ready for the till.',
            sky: { top: [6, 8, 20], bottom: [46, 32, 62], sil: 'city', stars: true, sil_col: [16, 16, 28], win: [255, 214, 120], neon: [120, 240, 255] },
            land: { style: 'lino', base: [196, 196, 190], alt: [176, 178, 174] }, wall: { style: 'plaster', base: [226, 222, 208], alt: [194, 190, 178] },
            look: { skin: [200, 150, 110], hair: [30, 24, 20], hairStyle: 'short', shirt: [70, 120, 170], pants: [46, 52, 64], shoes: [32, 30, 30], apron: [206, 62, 62], eye: [50, 36, 26], height: 1.0, bulk: 1.0 }
        },
        {
            id: 'sunnymart', engine: 'store', name: 'Sunny Mart', about: 'A strip mall on a summer morning: bright floor tiles, warm brick outside, a red polo and a green apron.',
            sky: { top: [114, 186, 238], bottom: [238, 242, 246], sil: 'strip', sun: [216, 16, 8, [255, 248, 200]], sil_col: [150, 150, 152], win: [255, 226, 150] },
            land: { style: 'tile', base: [232, 232, 228], alt: [206, 208, 204] }, wall: { style: 'brick', base: [186, 150, 118], alt: [146, 112, 84] },
            look: { skin: [226, 180, 146], hair: [120, 80, 48], hairStyle: 'bun', shirt: [214, 86, 66], pants: [58, 62, 74], shoes: [44, 40, 36], apron: [90, 160, 120], eye: [50, 36, 26], height: .96, bulk: .95 }
        },
        {
            id: 'bonedust', engine: 'rpg', name: 'Bone Dust', about: 'A cracked desert under a low sun: sand and sandstone, a mohawked wanderer in a patched duster.',
            sky: { top: [88, 74, 52], bottom: [214, 184, 134], sil: 'mesa', sun: [212, 20, 9, [255, 226, 160]], sil_col: [150, 116, 80], mesa: [176, 124, 80] },
            land: { style: 'sand', base: [196, 166, 112], alt: [170, 138, 92] }, wall: { style: 'stone', base: [150, 132, 110], alt: [110, 94, 78] },
            look: { skin: [198, 150, 120], hair: [30, 24, 20], hairStyle: 'mohawk', shirt: [90, 40, 40], pants: [50, 48, 44], shoes: [30, 26, 22], jacket: [70, 52, 44], stubble: true, eye: [40, 30, 24], height: 1.0, bulk: 1.05 }
        },
        {
            id: 'vaultgreen', engine: 'rpg', name: 'Vault Green', about: 'Sickly green light in a rusted vault: corroded plating, olive metal walls and a ghoul-pale survivor.',
            sky: { top: [26, 36, 26], bottom: [132, 160, 96], sil: 'hills', sun: [48, 22, 8, [190, 220, 120]], sil_col: [70, 94, 52] },
            land: { style: 'rust', base: [110, 120, 86], alt: [80, 92, 64] }, wall: { style: 'metal', base: [120, 136, 110], alt: [80, 96, 74] },
            look: { skin: [150, 170, 120], hair: [60, 70, 50], hairStyle: 'bald', shirt: [92, 108, 80], pants: [70, 78, 58], shoes: [40, 42, 34], eye: [210, 230, 90], height: .98, bulk: .94 }
        },
        {
            id: 'highnoon', engine: 'frontier', name: 'High Noon', about: 'A bleached desert town at midday: sand underfoot, plank walls, a lawman in a pale shirt and a tan hat.',
            sky: { top: [104, 164, 220], bottom: [246, 206, 150], sil: 'mesa', sun: [196, 24, 10, [255, 244, 190]], sil_col: [168, 122, 82], mesa: [198, 142, 96] },
            land: { style: 'sand', base: [212, 180, 128], alt: [184, 150, 102] }, wall: { style: 'wood', base: [152, 108, 66], alt: [118, 80, 48] },
            look: { skin: [206, 158, 118], hair: [120, 100, 78], hairStyle: 'short', cap: [116, 86, 54], shirt: [196, 188, 158], pants: [64, 70, 92], shoes: [60, 44, 34], mustache: true, eye: [60, 44, 30], height: 1.04, bulk: 1.08 }
        },
        {
            id: 'dustiron', engine: 'frontier', name: 'Dust & Iron', about: 'A dust storm rolling over a prairie: dry ground, stone walls, a long-coated drifter with a stubbled jaw.',
            sky: { top: [64, 62, 70], bottom: [188, 150, 110], sil: 'prairie', sun: [40, 18, 8, [240, 190, 120]], sil_col: [110, 96, 80] },
            land: { style: 'sand', base: [174, 150, 112], alt: [146, 122, 90] }, wall: { style: 'stone', base: [122, 108, 92], alt: [92, 80, 68] },
            look: { skin: [180, 132, 96], hair: [40, 34, 30], hairStyle: 'long', shirt: [120, 96, 70], pants: [60, 54, 46], shoes: [40, 32, 26], coat: [92, 74, 54], stubble: true, eye: [50, 36, 26], height: 1.02, bulk: 1.12 }
        },
        {
            id: 'downtown', engine: 'skate', name: 'Downtown Plaza', about: 'A city plaza in the afternoon: waxed concrete slabs, graffiti brick, a skater in a red tee and white shoes.',
            sky: { top: [120, 180, 232], bottom: [232, 226, 210], sil: 'city', sun: [200, 18, 8, [255, 244, 206]], sil_col: [150, 150, 158], win: [240, 220, 160] },
            land: { style: 'slab', base: [176, 176, 172], alt: [146, 146, 144] }, wall: { style: 'brick', base: [168, 120, 96], alt: [126, 86, 66] },
            look: { skin: [214, 166, 128], hair: [40, 30, 24], hairStyle: 'short', cap: [40, 44, 56], shirt: [214, 80, 60], pants: [66, 74, 96], shoes: [240, 240, 240], eye: [50, 36, 26], height: 1.0, bulk: .96 },
            skate: { skin: 2, hair: 0, hairc: 1, eyes: 1, beard: 0, top: 1, pants: 2, boots: 4, skaterHeight: 1, skaterBuild: 1 }
        },
        {
            id: 'bowlbash', engine: 'skate', name: 'Bowl Bash', about: 'A neon bowl at dusk: worn concrete, steel coping walls, a curly-haired rider in teal and yellow shoes.',
            sky: { top: [30, 42, 70], bottom: [232, 150, 110], sil: 'neon', stars: true, sil_col: [24, 26, 44], win: [255, 220, 140], neon: [255, 120, 200] },
            land: { style: 'concrete', base: [150, 156, 164], alt: [118, 124, 132] }, wall: { style: 'metal', base: [120, 128, 140], alt: [84, 92, 104] },
            look: { skin: [196, 140, 102], hair: [222, 120, 60], hairStyle: 'curly', shirt: [80, 190, 180], pants: [40, 42, 50], shoes: [250, 220, 80], eye: [50, 36, 26], height: .96, bulk: .9 },
            skate: { skin: 4, hair: 5, hairc: 5, eyes: 2, beard: 1, top: 6, pants: 3, boots: 7, skaterHeight: .98, skaterBuild: .95 }
        }
    ];
    P.MODE3D = { warfare: 'warfare3d', sandbox: 'sandbox3d', store: 'store3d', rpg: 'rpg3d', frontier: 'frontier3d', skate: 'skate' };
    P.list3d = engine => P.PACKS3D.filter(p => p.engine === engine);
    P.get3d = id => P.PACKS3D.find(p => p.id === id) || null;
    P.engines3d = () => [...new Set(P.PACKS3D.map(p => p.engine))];
    P.styleKey = pack => 'pack_' + pack.id;
    P.textures3d = pack => ({ sky: P.sky3d(pack), land: P.land3d(pack), wall: P.wall3d(pack) });
    /* write a 3D pack into a project: the three asset-library textures, the character look on the engine's config, and
       (for skate, whose ROM reads numbers) the shared-cast skater. Everything else in the project is left alone. */
    P.apply3d = (project, packOrId, toUrl) => {
        const pack = typeof packOrId === 'string' ? P.get3d(packOrId) : packOrId;
        if (!pack || !pack.engine || !P.MODE3D[pack.engine]) return { ok: false, problems: ['unknown 3D pack'], project: null };
        if (typeof toUrl !== 'function') return { ok: false, problems: ['apply needs a function that turns pixels into an image reference'], project: null };
        const out = JSON.parse(JSON.stringify(project || {})), tx = P.textures3d(pack), key = P.styleKey(pack), look = JSON.parse(JSON.stringify(pack.look));
        out.assets = out.assets || {};
        out.assets.sky = toUrl(tx.sky.w, tx.sky.h, tx.sky.pixels);
        out.assets.land = toUrl(tx.land.w, tx.land.h, tx.land.pixels);
        out.assets.wall = toUrl(tx.wall.w, tx.wall.h, tx.wall.pixels);
        out.assets.buildings = out.assets.buildings || []; out.assets.props = out.assets.props || [];
        out.assets.imports = out.assets.imports || { sky: [], land: [], building: [], prop: [] };
        out.arcade = out.arcade || { mode: P.MODE3D[pack.engine], cfg: {} };
        out.arcade.cfg = Object.assign({}, out.arcade.cfg || {}, { heroStyle: look, hero: key });
        if (pack.engine === 'skate' && pack.skate) {
            Object.assign(out.arcade.cfg, JSON.parse(JSON.stringify(pack.skate)), { __s3: 1 });
            out.cast = Array.isArray(out.cast) ? out.cast : [];
            const at = out.cast.findIndex(c => c && c.games && c.games.skate);
            const base = at >= 0 ? out.cast[at] : out.cast[0];
            const skater = Object.assign({ name: 'Skater', sex: 0 }, base || {}, JSON.parse(JSON.stringify(pack.skate)), { games: Object.assign({ wrestling: true, skate: true }, (base && base.games) || {}) });
            skater.games.skate = true;
            if (at >= 0) out.cast[at] = skater; else out.cast.push(skater);
        }
        return { ok: true, problems: [], project: out, pack: { id: pack.id, name: pack.name, engine: pack.engine }, styleKey: key };
    };
    if (typeof module !== 'undefined') module.exports = P; else root.NRPacks = P;
})(typeof window !== 'undefined' ? window : globalThis);
