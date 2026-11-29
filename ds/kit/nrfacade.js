/* nrfacade.js - building facades for the 3D games: the wall texture a building wears, either a procedural "skin"
 * (windows, glass office, shop front, brick, metal panels, neon, wood ranch, plain stucco) or a picture the user
 * uploaded. Everything is a plain {w,h,data(RGBA)} image, which is what the software renderer samples, so the same
 * texture works in the desktop program, the browser and the exported PC game.
 *
 *   NRFacade.list()                     -> ['plain', 'windows', ...]
 *   NRFacade.info(id)                   -> {id, name, about}
 *   NRFacade.texture(id, {size, seed})  -> {w,h,data}
 *   NRFacade.fromImage(img, {size})     -> {w,h,data}      turns an uploaded picture into a facade
 *   NRFacade.avg(tex)                   -> [r,g,b]         the colour a flat-shaded engine can paint instead
 *
 * Uploaded pictures are kept by the editor in P.level3d.facades as key -> {name, src}; the functions below are the
 * list / rename / delete side of that, so the skin list can be tidied up without leaving orphaned buildings:
 *
 *   NRFacade.pictures(facades)          -> ['art_1', ...]   the uploads, in key order
 *   NRFacade.freeKey(facades)           -> 'art_3'          the next unused key
 *   NRFacade.cleanName(name, fallback)  -> 'My wall'        trimmed to 24 characters, never empty
 *   NRFacade.renamePicture(facades, key, name) -> name|null
 *   NRFacade.dropPicture(facades, key)  -> {name, src}|null
 *   NRFacade.countUse(level, key)       -> n               buildings wearing that picture
 *   NRFacade.unskin(level, key)         -> n               puts those buildings back on 'plain'
 */
(function (root) {
    'use strict';
    const F = {};
    const buf = (w, h) => ({ w, h, data: new Uint8ClampedArray(w * h * 4) });
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    const put = (b, x, y, c) => { x |= 0; y |= 0; if (x < 0 || y < 0 || x >= b.w || y >= b.h) return; const i = (y * b.w + x) * 4; b.data[i] = c[0]; b.data[i + 1] = c[1]; b.data[i + 2] = c[2]; b.data[i + 3] = 255; };
    const rect = (b, x, y, w, h, c) => { for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) put(b, x + i, y + j, c); };
    const mix = (a, b, t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
    const mul = (c, k) => [clamp(c[0] * k, 0, 255), clamp(c[1] * k, 0, 255), clamp(c[2] * k, 0, 255)];
    const hash = (x, y, s) => { let h = Math.imul(x | 0, 374761393) ^ Math.imul(y | 0, 668265263) ^ Math.imul(s | 0, 2654435761); h = Math.imul(h ^ (h >>> 13), 1274126177); return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };

    /* `kind` splits the list into outside walls and interior-style wallpaper; both can be worn by any building */
    F.SKINS = [
        { id: 'plain', name: 'Plain stucco', kind: 'exterior', about: 'A flat painted wall with a door and one small window. The cheapest look.' },
        { id: 'windows', name: 'Apartment windows', kind: 'exterior', about: 'Concrete wall with four rows of windows; a few are lit.' },
        { id: 'office', name: 'Glass office', kind: 'exterior', about: 'A blue glass curtain wall with mullions and a sky reflection.' },
        { id: 'storefront', name: 'Shop front', kind: 'exterior', about: 'Ground-floor glass, a striped awning and a sign band for a shop.' },
        { id: 'brick', name: 'Brick', kind: 'exterior', about: 'Red brick courses with two windows and a stone sill.' },
        { id: 'panels', name: 'Metal panels', kind: 'exterior', about: 'Industrial panels, rivets and a vent: warehouses, depots, labs.' },
        { id: 'neon', name: 'Neon block', kind: 'exterior', about: 'A dark city wall with neon strips and a glowing sign.' },
        { id: 'ranch', name: 'Wood ranch', kind: 'exterior', about: 'Horizontal planks, a porch door and white trim: western towns.' },
        { id: 'stone', name: 'Cut stone', kind: 'exterior', about: 'Blocked stone with a deep-set arched door: halls, churches, castles.' },
        { id: 'tiles', name: 'Glazed tiles', kind: 'exterior', about: 'Small glazed tiles in blue and white with a tall window.' },
        { id: 'siding', name: 'Clapboard siding', kind: 'exterior', about: 'Horizontal painted siding with shutters: houses and suburbs.' },
        { id: 'concrete', name: 'Board concrete', kind: 'exterior', about: 'Board-marked concrete with a strip of high windows: car parks, bunkers.' },
        { id: 'graffiti', name: 'Graffiti wall', kind: 'exterior', about: 'Brick covered in spray tags and a boarded door: back streets.' },
        { id: 'plaster', name: 'Timber plaster', kind: 'exterior', about: 'Cream plaster with dark timber framing: old town houses.' },
        { id: 'marble', name: 'Marble and brass', kind: 'exterior', about: 'Polished marble panels with a brass doorway: banks, hotels.' },
        { id: 'barn', name: 'Painted barn', kind: 'exterior', about: 'Red boards, white trim and a big cross-braced door: farms.' },
        { id: 'wp_stripes', name: 'Striped wallpaper', kind: 'wallpaper', about: 'Vertical stripes for a parlour or a bedroom.' },
        { id: 'wp_damask', name: 'Damask wallpaper', kind: 'wallpaper', about: 'A repeating damask motif on warm paper.' },
        { id: 'wp_dots', name: 'Polka dots', kind: 'wallpaper', about: 'Little dots on cream: nurseries, diners.' },
        { id: 'wp_checker', name: 'Checkerboard', kind: 'wallpaper', about: 'A two-tone checker: kitchens, bathrooms, skate shops.' },
        { id: 'wp_floral', name: 'Floral wallpaper', kind: 'wallpaper', about: 'Small flowers and leaves on pale paper.' },
        { id: 'wp_panel', name: 'Wood panelling', kind: 'wallpaper', about: 'Warm vertical boards: studies, cabins, pubs.' },
        { id: 'wp_brickwhite', name: 'Painted brick', kind: 'wallpaper', about: 'Whitewashed brick: lofts and bakeries.' },
        { id: 'wp_tile', name: 'Bathroom tiles', kind: 'wallpaper', about: 'Aqua tiles with white grout: bathrooms and pools.' }
    ];
    F.list = kind => F.SKINS.filter(s => !kind || s.kind === kind).map(s => s.id);
    F.info = id => F.SKINS.find(s => s.id === id) || F.SKINS[0];
    F.has = id => !!F.SKINS.find(s => s.id === id);
    F.exteriors = () => F.list('exterior');
    F.wallpapers = () => F.list('wallpaper');

    /* posters you can hang on a building, and roof covers. Same 64x64 image format as the walls. */
    F.POSTERS = [
        { id: 'movie', name: 'Movie poster', about: 'A framed film poster with a title band and a star.' },
        { id: 'gig', name: 'Gig poster', about: 'A black gig bill with neon lines.' },
        { id: 'sale', name: 'Sale sign', about: 'A loud yellow and red sale poster for a shop window.' },
        { id: 'warning', name: 'Warning sign', about: 'Yellow and black hazard stripes with a triangle.' },
        { id: 'map', name: 'Town map', about: 'A street map on a board, with a red dot for you.' },
        { id: 'wanted', name: 'Wanted poster', about: 'A sepia western wanted bill with a portrait.' },
        { id: 'art', name: 'Abstract art', about: 'Colour blocks in a gallery frame.' },
        { id: 'pet', name: 'Missing pet', about: 'A small lost-pet flyer with a photo and paw prints.' }
    ];
    F.ROOFS = [
        { id: 'flat', name: 'Flat tar roof', colour: [96, 96, 100], about: 'Seamed flat roof: shops, offices, apartments.' },
        { id: 'redtile', name: 'Red roof tiles', colour: [176, 86, 62], about: 'Round terracotta tiles: houses and villas.' },
        { id: 'slate', name: 'Slate roof', colour: [74, 78, 90], about: 'Overlapping grey slates: old town and church roofs.' },
        { id: 'metal', name: 'Corrugated metal', colour: [136, 142, 150], about: 'Ribbed metal sheeting: sheds and warehouses.' },
        { id: 'green', name: 'Green shingles', colour: [86, 128, 92], about: 'Mossy green shingles: cottages and cabins.' },
        { id: 'thatch', name: 'Thatch', colour: [186, 158, 96], about: 'Straw thatch: farmhouses and taverns.' },
        { id: 'glass', name: 'Glass roof', colour: [120, 156, 172], about: 'Glazed panels with mullions: atriums and greenhouses.' }
    ];
    F.poster = id => F.POSTERS.find(p => p.id === id) || F.POSTERS[0];
    F.roof = id => F.ROOFS.find(r => r.id === id) || F.ROOFS[0];

    /* one 64x64 facade; every pattern repeats on a 16 px period so it tiles around a building without a seam */
    F.texture = (id, o = {}) => {
        const S = o.size || 64, b = buf(S, S), k = S / 64, seed = o.seed || 1, sk = F.has(id) ? id : 'plain';
        const base = { plain: [198, 188, 170], windows: [184, 180, 172], office: [92, 132, 168], storefront: [210, 198, 182], brick: [164, 92, 74], panels: [112, 120, 130], neon: [30, 28, 40], ranch: [156, 116, 74], stone: [178, 170, 152], tiles: [214, 222, 228], siding: [214, 206, 188], concrete: [168, 170, 166], graffiti: [150, 96, 80], plaster: [226, 216, 196], marble: [230, 226, 218], barn: [170, 56, 46], wp_stripes: [220, 208, 180], wp_damask: [212, 202, 184], wp_dots: [246, 236, 222], wp_checker: [232, 226, 214], wp_floral: [236, 228, 214], wp_panel: [150, 110, 76], wp_brickwhite: [232, 230, 224], wp_tile: [206, 226, 228] }[sk] || [190, 184, 172];
        for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) put(b, x, y, mix(base, mul(base, .86), hash(x, y, seed) * .55 + hash(x >> 1, y >> 1, seed + 4) * .2));
        const R = (x, y, w, h, c) => rect(b, Math.round(x * k), Math.round(y * k), Math.max(1, Math.round(w * k)), Math.max(1, Math.round(h * k)), c);
        const glass = [40, 58, 78], lit = [255, 216, 132], frame = [70, 68, 64], white = [246, 244, 236];
        if (sk === 'plain') {
            R(0, 0, 64, 3, mul(base, 1.08)); R(28, 38, 10, 26, [96, 72, 52]); R(29, 39, 8, 24, [122, 92, 66]);
            R(8, 12, 18, 14, glass); R(8, 12, 18, 2, frame); R(8, 24, 18, 2, frame); R(8, 12, 2, 14, frame); R(24, 12, 2, 14, frame);
        } else if (sk === 'windows') {
            for (let r = 0; r < 4; r++) for (let c = 0; c < 4; c++) {
                const x = 4 + c * 16, y = 5 + r * 15, on = hash(c, r, seed + 9) > .58;
                R(x - 1, y - 1, 12, 12, mul(base, .78)); R(x, y, 10, 10, on ? lit : glass); R(x, y + 4, 10, 1, on ? mix(lit, frame, .4) : mul(glass, 1.4));
                R(x + 4, y, 2, 10, on ? mix(lit, frame, .35) : mul(glass, 1.2)); R(x - 2, y + 10, 14, 2, white);
            }
            R(0, 0, 64, 3, mul(base, .8));
        } else if (sk === 'office') {
            for (let x = 0; x < 64; x++) for (let y = 0; y < 64; y++) { const v = clamp(.35 + (hash(x >> 2, y >> 3, seed) * .25) + (1 - y / 64) * .3, 0, 1); put(b, x, y, mix([46, 74, 104], [150, 196, 220], v)); }
            for (let x = 0; x < 64; x += 16) R(x, 0, 2, 64, [58, 66, 74]);
            for (let y = 0; y < 64; y += 16) R(0, y, 64, 2, [58, 66, 74]);
            R(0, 62, 64, 2, [96, 104, 112]);
        } else if (sk === 'storefront') {
            R(0, 0, 64, 12, [176, 66, 58]); R(3, 3, 58, 6, [250, 236, 196]);
            for (let x = 0; x < 64; x += 8) R(x, 12, 4, 7, x % 16 ? [246, 244, 236] : [200, 70, 66]);
            R(0, 19, 64, 3, [90, 78, 66]);
            R(4, 24, 24, 36, glass); R(36, 24, 24, 36, glass); R(31, 24, 3, 38, frame); R(4, 24, 24, 2, frame); R(36, 24, 24, 2, frame);
            R(12, 46, 8, 14, [70, 52, 38]); R(44, 30, 10, 18, [220, 210, 180]);
        } else if (sk === 'brick') {
            for (let y = 0; y < 64; y += 8) { R(0, y, 64, 1, [206, 198, 184]); const off = (y / 8) % 2 ? 8 : 0; for (let x = -off; x < 64; x += 16) R(x, y, 1, 8, [206, 198, 184]); }
            for (let r = 0; r < 2; r++) for (let c = 0; c < 2; c++) { const x = 8 + c * 32, y = 10 + r * 28; R(x - 2, y - 2, 22, 20, [214, 204, 186]); R(x, y, 18, 16, glass); R(x + 8, y, 2, 16, frame); R(x - 3, y + 16, 24, 3, [206, 198, 184]); }
            R(0, 0, 64, 4, [190, 180, 164]);
        } else if (sk === 'panels') {
            for (let y = 0; y < 64; y += 16) { R(0, y, 64, 2, mul(base, .7)); for (let x = 0; x < 64; x += 16) R(x, y, 2, 16, mul(base, .76)); }
            for (let y = 4; y < 64; y += 16) for (let x = 4; x < 64; x += 16) { put(b, x * k | 0, y * k | 0, [206, 214, 226]); R(x - 1, y - 1, 3, 3, mix(base, white, .55)); }
            R(40, 22, 16, 10, mul(base, .55)); for (let i = 0; i < 4; i++) R(42, 24 + i * 2, 12, 1, [40, 44, 50]);
            R(0, 62, 64, 2, [46, 50, 58]);
        } else if (sk === 'neon') {
            for (let x = 0; x < 64; x++) for (let y = 0; y < 64; y++) put(b, x, y, mix([22, 22, 34], [44, 40, 62], hash(x >> 1, y >> 1, seed) * .7));
            R(6, 4, 3, 56, [90, 240, 255]); R(55, 4, 3, 56, [255, 110, 200]); R(6, 4, 52, 2, [120, 220, 255]);
            R(14, 12, 36, 16, [20, 18, 30]); R(16, 14, 32, 12, mix([60, 240, 220], [255, 120, 210], hash(3, 3, seed)));
            R(20, 38, 24, 18, [16, 14, 26]); R(22, 40, 20, 14, [255, 196, 80]); R(26, 44, 12, 2, [40, 30, 20]); R(26, 48, 12, 2, [40, 30, 20]);
        } else if (sk === 'stone') {
            for (let y = 0; y < 64; y += 10) { const off = ((y / 10) | 0) % 2 ? 7 : 0; R(0, y, 64, 1, [148, 142, 128]); for (let x = -off; x < 64; x += 14) R(x, y, 1, 10, [148, 142, 128]); }
            R(22, 26, 20, 38, [70, 66, 58]); R(24, 30, 16, 34, [104, 82, 60]); R(20, 24, 24, 4, [190, 184, 168]);
            R(7, 10, 11, 13, [52, 66, 82]); R(46, 10, 11, 13, [52, 66, 82]); R(9, 10, 2, 13, [178, 172, 156]); R(48, 10, 2, 13, [178, 172, 156]);
        } else if (sk === 'tiles') {
            for (let y = 0; y < 64; y += 8) for (let x = 0; x < 64; x += 8) R(x, y, 8, 8, ((x + y) / 8 | 0) % 2 ? [146, 186, 212] : [234, 240, 242]);
            for (let y = 0; y < 64; y += 8) { R(0, y, 64, 1, [250, 250, 250]); R(0, y + 4, 64, 1, [222, 232, 236]); }
            for (let x = 0; x < 64; x += 8) R(x, 0, 1, 64, [250, 250, 250]);
            R(20, 8, 24, 36, [46, 62, 78]); R(22, 10, 20, 32, [96, 138, 168]); R(22, 22, 20, 2, [238, 238, 230]); R(31, 10, 2, 32, [238, 238, 230]);
        } else if (sk === 'siding') {
            for (let y = 0; y < 64; y += 6) { R(0, y, 64, 1, mul(base, .78)); R(0, y + 1, 64, 1, mul(base, 1.07)); }
            R(18, 12, 20, 20, [56, 70, 86]); R(18, 12, 20, 2, white); R(27, 12, 2, 20, white); R(18, 22, 20, 2, white);
            R(13, 11, 4, 22, [96, 120, 100]); R(39, 11, 4, 22, [96, 120, 100]);
            R(26, 40, 12, 24, [86, 62, 46]); R(27, 41, 10, 22, [112, 82, 60]); R(30, 50, 2, 2, [226, 206, 150]);
        } else if (sk === 'concrete') {
            for (let x = 0; x < 64; x += 16) { R(x, 0, 1, 64, mul(base, .8)); R(x + 8, 0, 1, 64, mul(base, 1.05)); }
            for (let y = 0; y < 64; y += 16) R(0, y, 64, 1, mul(base, .84));
            for (let y = 6; y < 64; y += 16) for (let x = 6; x < 64; x += 16) put(b, x * k | 0, y * k | 0, [110, 112, 110]);
            R(8, 6, 48, 12, [64, 76, 86]); R(8, 6, 48, 2, [40, 46, 52]); for (let x = 8; x < 56; x += 8) R(x, 6, 1, 12, [40, 46, 52]);
            R(46, 34, 12, 26, [92, 94, 92]); R(47, 35, 10, 24, [120, 122, 120]);
        } else if (sk === 'graffiti') {
            for (let y = 0; y < 64; y += 8) { R(0, y, 64, 1, [206, 198, 184]); const off = (y / 8) % 2 ? 8 : 0; for (let x = -off; x < 64; x += 16) R(x, y, 1, 8, [206, 198, 184]); }
            const inks = [[60, 220, 200], [250, 120, 190], [250, 220, 90], [120, 160, 250], [240, 120, 90]];
            for (let s2 = 0; s2 < 5; s2++) { const c = inks[(hash(s2, 1, seed) * inks.length) | 0], x0 = (hash(s2, 3, seed) * 44) | 0, y0 = (hash(s2, 5, seed) * 34) | 0; for (let i = 0; i < 7; i++) R(x0 + ((hash(s2, 7 + i, seed) * 18) | 0), y0 + ((hash(s2, 11 + i, seed) * 14) | 0), 5, 2, c); }
            R(24, 40, 16, 24, [96, 78, 60]); R(25, 41, 14, 22, [130, 106, 82]); R(26, 46, 12, 3, [176, 150, 116]);
        } else if (sk === 'plaster') {
            for (let i = 0; i < 6; i++) { const x = (hash(i, 2, seed) * 60) | 0, y = (hash(i, 4, seed) * 60) | 0; R(x, y, 6, 1, mul(base, .84)); R(x + 4, y + 1, 1, 5, mul(base, .84)); }
            R(10, 0, 4, 64, [92, 66, 46]); R(46, 0, 4, 64, [92, 66, 46]); R(0, 8, 64, 4, [92, 66, 46]); R(0, 40, 64, 4, [92, 66, 46]);
            R(22, 18, 18, 18, [56, 70, 86]); R(22, 18, 18, 2, [240, 234, 216]); R(31, 18, 2, 18, [240, 234, 216]); R(22, 26, 18, 2, [240, 234, 216]);
        } else if (sk === 'marble') {
            for (let i = 0; i < 22; i++) { const x = (hash(i, 1, seed) * 64) | 0, y = (hash(i, 2, seed) * 64) | 0; R(x, y, 10, 1, mix(base, [164, 168, 178], .7)); R(x + 3, y + 1, 1, 6, mix(base, [164, 168, 178], .55)); }
            R(0, 0, 64, 2, [190, 188, 184]); R(0, 62, 64, 2, [190, 188, 184]); R(0, 0, 2, 64, [190, 188, 184]); R(62, 0, 2, 64, [190, 188, 184]);
            R(24, 32, 18, 32, [176, 140, 74]); R(26, 34, 14, 28, [206, 168, 92]); R(32, 34, 1, 28, [150, 118, 60]);
        } else if (sk === 'barn') {
            for (let x = 0; x < 64; x += 8) { R(x, 0, 1, 64, mul(base, .72)); R(x + 1, 0, 1, 64, mul(base, 1.08)); }
            R(0, 0, 64, 3, white); R(0, 3, 64, 1, mul(base, .7)); R(0, 61, 64, 3, white);
            R(18, 26, 28, 38, [236, 232, 220]); R(20, 28, 24, 34, [162, 46, 40]); R(21, 29, 22, 32, [140, 38, 34]); R(20, 44, 24, 2, [236, 232, 220]); R(31, 28, 2, 34, [236, 232, 220]);
            R(26, 8, 12, 10, [56, 44, 40]); R(26, 8, 12, 2, white);
        } else if (sk === 'wp_stripes') {
            for (let x = 0; x < 64; x += 12) { R(x, 0, 5, 64, [198, 168, 148]); R(x + 5, 0, 1, 64, [236, 226, 204]); }
        } else if (sk === 'wp_damask') {
            for (let y = 0; y < 64; y += 16) for (let x = 0; x < 64; x += 16) {
                const cx = x + 8, cy = y + 8, c = [156, 116, 96];
                R(cx - 1, cy - 6, 3, 13, c); R(cx - 5, cy - 2, 11, 3, c); R(cx - 3, cy - 5, 7, 9, mix(c, base, .45)); R(cx, cy - 4, 2, 7, c);
            }
        } else if (sk === 'wp_dots') {
            for (let y = 0; y < 64; y += 12) for (let x = 0; x < 64; x += 12) { const cx = x + ((y / 12 | 0) % 2 ? 6 : 0), cy = y + 6; R(cx - 2, cy - 2, 4, 4, [222, 128, 144]); }
        } else if (sk === 'wp_checker') {
            for (let y = 0; y < 64; y += 8) for (let x = 0; x < 64; x += 8) R(x, y, 8, 8, ((x + y) / 8 | 0) % 2 ? [176, 168, 152] : [238, 232, 220]);
        } else if (sk === 'wp_floral') {
            for (let y = 0; y < 64; y += 16) for (let x = 0; x < 64; x += 16) {
                const cx = x + 8 + ((y / 16 | 0) % 2 ? 4 : 0), cy = y + 8;
                R(cx - 1, cy - 4, 2, 8, [208, 124, 148]); R(cx - 4, cy - 1, 8, 2, [208, 124, 148]); R(cx - 2, cy - 2, 4, 4, [238, 196, 120]);
                R(cx + 3, cy + 3, 3, 1, [118, 154, 104]); R(cx + 4, cy + 4, 1, 3, [118, 154, 104]);
            }
        } else if (sk === 'wp_panel') {
            for (let x = 0; x < 64; x += 16) { R(x, 0, 1, 64, mul(base, .62)); R(x + 2, 0, 1, 64, mul(base, 1.12)); for (let i = 0; i < 8; i++) { const y = (hash(x, i, seed) * 60) | 0; R(x + 4 + ((hash(x, i + 9, seed) * 9) | 0), y, 3, 1, mul(base, .84)); } }
            R(0, 0, 64, 3, mul(base, .7)); R(0, 61, 64, 3, mul(base, .7));
        } else if (sk === 'wp_brickwhite') {
            for (let y = 0; y < 64; y += 8) { R(0, y, 64, 1, [206, 204, 196]); const off = (y / 8) % 2 ? 8 : 0; for (let x = -off; x < 64; x += 16) R(x, y, 1, 8, [206, 204, 196]); }
            for (let i = 0; i < 14; i++) R((hash(i, 1, seed) * 60) | 0, (hash(i, 2, seed) * 60) | 0, 3, 1, [214, 212, 204]);
        } else if (sk === 'wp_tile') {
            for (let y = 0; y < 64; y += 16) for (let x = 0; x < 64; x += 16) { R(x + 1, y + 1, 14, 14, ((x + y) / 16 | 0) % 2 ? [176, 212, 214] : [206, 230, 230]); }
            for (let y = 0; y < 64; y += 16) { R(0, y, 64, 1, [248, 248, 244]); R(0, y + 15, 64, 1, [248, 248, 244]); }
            for (let x = 0; x < 64; x += 16) R(x, 0, 1, 64, [248, 248, 244]);
        } else {  /* ranch */
            for (let y = 0; y < 64; y++) for (let x = 0; x < 64; x++) { const row = y >> 3, g = hash(x + row * 13, y, seed); put(b, x, y, mix(base, mul(base, .8), .2 + g * .6 + (row & 1) * .06)); }
            for (let y = 0; y < 64; y += 8) R(0, y, 64, 1, mul(base, .62));
            R(0, 0, 64, 4, white); R(0, 4, 64, 2, [176, 72, 60]);
            R(24, 34, 12, 30, [92, 66, 44]); R(25, 35, 10, 28, [124, 92, 62]); R(30, 42, 2, 2, [230, 210, 150]);
            R(42, 14, 14, 12, glass); R(42, 14, 14, 2, white); R(49, 14, 2, 12, white); R(42, 24, 14, 2, white);
        }
        return { w: S, h: S, data: b.data >= 0 ? b.data : b.data };
    };

    /* posters: a 64x64 picture hung on a building wall (or printed by the level builder's picker) */
    F.posterTex = (id, o = {}) => {
        const S = o.size || 64, b = buf(S, S), k = S / 64, p = id || 'movie';
        const R = (x, y, w, h, c) => rect(b, Math.round(x * k), Math.round(y * k), Math.max(1, Math.round(w * k)), Math.max(1, Math.round(h * k)), c);
        if (p === 'gig') {
            R(0, 0, 64, 64, [18, 16, 24]); R(8, 6, 4, 52, [70, 240, 230]); R(52, 6, 4, 52, [255, 110, 200]); R(20, 12, 24, 20, [38, 34, 54]); R(24, 16, 16, 12, [244, 228, 110]);
            R(16, 40, 32, 3, [230, 230, 240]); R(16, 46, 26, 2, [150, 150, 170]); R(16, 50, 30, 2, [150, 150, 170]);
        } else if (p === 'sale') {
            R(0, 0, 64, 64, [250, 206, 52]); R(0, 0, 64, 9, [214, 52, 44]); R(0, 55, 64, 9, [214, 52, 44]); R(6, 6, 52, 52, [246, 240, 220]);
            R(10, 16, 8, 22, [214, 52, 44]); R(20, 16, 3, 22, [214, 52, 44]); R(25, 16, 8, 3, [214, 52, 44]); R(25, 26, 8, 3, [214, 52, 44]);
            R(37, 16, 9, 22, [30, 30, 30]); R(38, 24, 7, 3, [246, 240, 220]); R(10, 46, 44, 3, [30, 30, 30]); R(10, 51, 30, 2, [120, 120, 120]);
        } else if (p === 'warning') {
            R(0, 0, 64, 64, [240, 196, 40]); for (let i = -8; i < 72; i += 10) { R(i, 0, 5, 9, [24, 22, 22]); R(i + 5, 55, 5, 9, [24, 22, 22]); }
            R(12, 20, 40, 3, [24, 22, 22]); R(16, 33, 32, 3, [24, 22, 22]); R(22, 44, 20, 3, [24, 22, 22]);
        } else if (p === 'map') {
            R(0, 0, 64, 64, [238, 236, 228]); R(0, 0, 64, 4, [150, 110, 74]);
            for (let x = 6; x < 64; x += 14) R(x, 4, 2, 56, [206, 204, 196]); for (let y = 12; y < 64; y += 14) R(0, y, 64, 2, [206, 204, 196]);
            for (let i = 0; i < 7; i++) R(8 + (i % 4) * 14, 16 + ((i / 4) | 0) * 14, 8, 8, [222, 220, 210]);
            R(4, 52, 56, 2, [96, 148, 196]); R(28, 22, 4, 4, [214, 52, 44]);
        } else if (p === 'wanted') {
            R(0, 0, 64, 64, [206, 182, 146]); R(0, 0, 64, 4, [120, 90, 56]); R(0, 60, 64, 4, [120, 90, 56]); R(0, 0, 4, 64, [120, 90, 56]); R(60, 0, 4, 64, [120, 90, 56]);
            R(20, 8, 24, 26, [186, 158, 122]); R(28, 12, 8, 8, [120, 94, 66]); R(24, 20, 16, 12, [140, 110, 78]);
            R(10, 38, 44, 3, [90, 66, 40]); R(14, 45, 36, 2, [120, 90, 56]); R(18, 50, 28, 2, [120, 90, 56]);
        } else if (p === 'art') {
            R(0, 0, 64, 64, [40, 38, 44]); R(4, 4, 56, 56, [246, 244, 238]);
            R(8, 8, 24, 20, [232, 96, 84]); R(32, 8, 24, 14, [70, 128, 200]); R(8, 30, 18, 24, [244, 196, 72]); R(28, 24, 28, 30, [120, 180, 140]); R(14, 48, 36, 8, [44, 44, 52]);
        } else if (p === 'pet') {
            R(0, 0, 64, 64, [250, 248, 242]); R(0, 0, 64, 5, [96, 148, 196]);
            R(14, 10, 36, 28, [206, 224, 236]); R(24, 16, 16, 12, [140, 116, 96]); R(30, 13, 4, 5, [140, 116, 96]);
            R(8, 42, 48, 3, [40, 40, 44]); R(8, 48, 36, 2, [130, 130, 130]); R(8, 53, 28, 2, [130, 130, 130]);
            for (const [x, y] of [[54, 22], [58, 28], [52, 30], [56, 36]]) R(x, y, 3, 3, [214, 100, 120]);
        } else {  /* movie */
            R(0, 0, 64, 64, [24, 22, 28]); R(4, 4, 56, 56, [240, 232, 210]); R(6, 6, 52, 24, [92, 40, 60]);
            R(30, 12, 4, 14, [250, 220, 120]); R(25, 16, 14, 4, [250, 220, 120]);
            R(6, 38, 52, 6, [180, 50, 48]); R(10, 48, 44, 2, [60, 56, 60]); R(10, 53, 30, 2, [60, 56, 60]); R(48, 52, 6, 6, [250, 210, 80]);
        }
        return { w: S, h: S, data: b.data };
    };
    /* roof covers: a 64x64 pattern drawn over the top of a building */
    F.roofTex = (id, o = {}) => {
        const S = o.size || 64, b = buf(S, S), k = S / 64, seed = o.seed || 1, rr = id || 'flat';
        const R = (x, y, w, h, c) => rect(b, Math.round(x * k), Math.round(y * k), Math.max(1, Math.round(w * k)), Math.max(1, Math.round(h * k)), c);
        const info = F.roof(rr), base = info.colour;
        for (let y = 0; y < 64; y++) for (let x = 0; x < 64; x++) put(b, x, y, mix(base, mul(base, .84), hash(x, y, seed) * .5));
        if (rr === 'redtile') {
            for (let y = 0; y < 64; y += 8) { for (let x = 0; x < 64; x += 8) { R(x, y, 8, 7, base); R(x + 1, y + 1, 6, 2, mul(base, 1.2)); R(x, y + 6, 8, 1, mul(base, .62)); } }
        } else if (rr === 'slate') {
            for (let y = 0; y < 64; y += 8) { const off = (y / 8) % 2 ? 8 : 0; for (let x = -off; x < 64; x += 16) { R(x, y, 16, 7, mul(base, .9 + hash(x, y, seed) * .25)); R(x, y + 7, 16, 1, mul(base, .6)); } }
        } else if (rr === 'metal') {
            for (let x = 0; x < 64; x += 4) { R(x, 0, 2, 64, mul(base, 1.12)); R(x + 2, 0, 1, 64, mul(base, .74)); }
        } else if (rr === 'green') {
            for (let y = 0; y < 64; y += 8) { const off = (y / 8) % 2 ? 6 : 0; for (let x = -off; x < 64; x += 12) { R(x, y, 12, 7, mul(base, .86 + hash(x, y, seed) * .3)); R(x + 1, y + 2, 10, 1, mul(base, 1.18)); } }
        } else if (rr === 'thatch') {
            for (let i = 0; i < 260; i++) { const x = (hash(i, 1, seed) * 63) | 0, y = (hash(i, 2, seed) * 63) | 0; R(x, y, 4 + ((hash(i, 3, seed) * 4) | 0), 1, mul(base, .78 + hash(i, 4, seed) * .4)); }
            for (let y = 0; y < 64; y += 12) R(0, y, 64, 1, mul(base, .7));
        } else if (rr === 'glass') {
            for (let x = 0; x < 64; x += 16) for (let y = 0; y < 64; y += 16) { R(x, y, 16, 16, [64 + ((x * 3) % 26), 96 + ((y * 2) % 30), 112 + ((x + y) % 34)]); R(x, y, 16, 1, [180, 200, 210]); }
            for (let x = 0; x < 64; x += 16) R(x, 0, 2, 64, [70, 80, 90]); for (let y = 0; y < 64; y += 16) R(0, y, 64, 2, [70, 80, 90]);
        } else {  /* flat tar */
            for (let x = 0; x < 64; x += 16) R(x, 0, 1, 64, mul(base, .78));
            for (let y = 0; y < 64; y += 21) R(0, y, 64, 1, mul(base, 1.14));
            for (let i = 0; i < 6; i++) R((hash(i, 4, seed) * 58) | 0, (hash(i, 6, seed) * 58) | 0, 5, 4, mul(base, .7));
        }
        return { w: S, h: S, data: b.data };
    };

    /* an uploaded picture -> facade; box-averaged to a square so it tiles and samples well */
    F.fromImage = (img, o = {}) => {
        const S = o.size || 64, out = buf(S, S), d = img && (img.data || img.pixels), iw = img && img.w, ih = img && img.h;
        if (!d || !iw || !ih) return F.texture('plain', { size: S });
        for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) {
            const x0 = Math.floor(x * iw / S), x1 = Math.max(x0 + 1, Math.floor((x + 1) * iw / S)), y0 = Math.floor(y * ih / S), y1 = Math.max(y0 + 1, Math.floor((y + 1) * ih / S));
            let r = 0, g = 0, b2 = 0, n = 0;
            for (let yy = y0; yy < y1; yy++) for (let xx = x0; xx < x1; xx++) { const i = (yy * iw + xx) * 4, a = (d[i + 3] == null ? 255 : d[i + 3]) / 255; r += d[i] * a + 150 * (1 - a); g += d[i + 1] * a + 150 * (1 - a); b2 += d[i + 2] * a + 150 * (1 - a); n++; }
            put(out, x, y, [r / n, g / n, b2 / n]);
        }
        return { w: S, h: S, data: Array.from(out.data) };
    };
    /* the uploads a user added: list, rename, delete */
    F.pictures = facades => Object.keys(facades || {}).filter(k => { const f = facades[k]; return !!(f && f.src); })
        .sort((a, b) => { const na = parseInt(String(a).replace(/[^0-9]+/g, ''), 10) || 0, nb = parseInt(String(b).replace(/[^0-9]+/g, ''), 10) || 0; return na - nb || (a < b ? -1 : a > b ? 1 : 0); });
    F.freeKey = facades => { let k = 'art_1'; for (let i = 2; (facades || {})[k]; i++) k = 'art_' + i; return k; };
    F.cleanName = (name, fallback) => { const s = String(name == null ? '' : name).replace(/\s+/g, ' ').trim().slice(0, 24); return s || String(fallback || 'Picture').replace(/\s+/g, ' ').trim().slice(0, 24) || 'Picture'; };
    F.renamePicture = (facades, key, name) => { const f = facades && facades[key]; if (!f || !f.src) return null; f.name = F.cleanName(name, f.name || key); return f.name; };
    F.dropPicture = (facades, key) => { const f = facades && facades[key]; if (!f || !f.src) return null; delete facades[key]; return f; };
    F.countUse = (level, key) => ((level && level.objs) || []).filter(o => o.t === 'building' && o.skin === key).length;
    F.unskin = (level, key) => { let n = 0; for (const o of (level && level.objs) || []) if (o.t === 'building' && o.skin === key) { o.skin = 'plain'; n++; } return n; };
    F.avg = tex => { const d = tex && (tex.data || tex.pixels); if (!d || !tex.w || !tex.h) return [150, 130, 110]; let r = 0, g = 0, b = 0, n = 0; for (let i = 0; i < d.length; i += 4) { r += d[i]; g += d[i + 1]; b += d[i + 2]; n++; } return [Math.round(r / n), Math.round(g / n), Math.round(b / n)]; };

    if (typeof module !== 'undefined') module.exports = F; else root.NRFacade = F;
})(typeof window !== 'undefined' ? window : globalThis);
