/* nrartstyle.js - the studio's art doctrine: for each console, the techniques the best-looking games on that
 * hardware used, and the code that bakes them into any image (prerendered art, ground tiles, wall and building
 * tiles, character wraps). Nothing here is a filter for its own sake: every rule below comes from a real game or
 * the hardware's own documentation (see ART.SOURCES and ART.games()).
 *
 *   ART.consoles()                     -> ['gb','gbc','nes','snes','gba','ds','n64','psx','pc']
 *   ART.spec(console)                  -> the doctrine the assistant reads: colours, dither, ramps, tile and character rules
 *   ART.bake(image, console, opts)     -> the same image in that console's technique (ramps + ordered dither)
 *   ART.texture(kind, console, opts)   -> a seamless texture in that style
 *   ART.tileset(kind, console, opts)   -> 16 ground tiles with edges, contact shadow and the console's ramps
 *   ART.prerender(kind, console, opts) -> pre-rendered (SGI/DKC) style art: shaded volume, baked light, then ramps
 *   ART.faceWrap(console, opts)        -> 32x64 face texture laid out like the create-a-wrestler faces
 *   ART.bodyWrap(console, opts)        -> 64x64 body atlas (torso, arms, legs) for a 3D character
 *   ART.ensureChars(project, console)  -> gives every 3D character a face and a body wrap in the project
 *   ART.prompt(console, subject)       -> the image-generation brief the internal AI should follow
 *   ART.games(console) / ART.SOURCES   -> the games and sources each rule came from
 */
(function (root) {
    'use strict';
    const A = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';
    const Tex = () => isNode ? require('./nrtex.js') : root.NRTex;
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v, mix = (a, b, t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
    const lum = (r, g, b) => .299 * r + .587 * g + .114 * b;
    const img = (w, h) => ({ w, h, data: new Uint8ClampedArray(w * h * 4) });
    const put = (im, x, y, c, a) => { if (x < 0 || y < 0 || x >= im.w || y >= im.h) return; const i = (y * im.w + x) * 4; im.data[i] = c[0]; im.data[i + 1] = c[1]; im.data[i + 2] = c[2]; im.data[i + 3] = a == null ? 255 : a; };
    const get = (im, x, y) => { const i = (((y | 0) % im.h + im.h) % im.h * im.w + (((x | 0) % im.w + im.w) % im.w)) * 4; return [im.data[i], im.data[i + 1], im.data[i + 2], im.data[i + 3]]; };
    const hash = (x, y, s) => { let h = (x * 374761393 + y * 668265263 + s * 1442695040) | 0; h = (h ^ (h >>> 13)) * 1274126177 | 0; return ((h ^ (h >>> 16)) >>> 0) / 4294967296; };
    const sm = t => t * t * (3 - 2 * t);
    const vnoise = (x, y, p, s) => { const x0 = Math.floor(x), y0 = Math.floor(y), fx = sm(x - x0), fy = sm(y - y0), w = v => ((v % p) + p) % p;
        const h = (a, b) => hash(w(a), w(b), s); return h(x0, y0) * (1 - fx) * (1 - fy) + h(x0 + 1, y0) * fx * (1 - fy) + h(x0, y0 + 1) * (1 - fx) * fy + h(x0 + 1, y0 + 1) * fx * fy; };
    const fbm = (x, y, p, s, oct) => { let a = .5, f = 1, t = 0, n = 0; for (let i = 0; i < (oct || 4); i++) { t += a * vnoise(x * f, y * f, p * f, s + i * 17); n += a; a *= .5; f *= 2; } return t / n; };
    /* the 4x4 ordered dither the PlayStation GPU uses, and the same idea on the other limited consoles */
    const BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5];
    const bayer = (x, y) => (BAYER[(y & 3) * 4 + (x & 3)] + .5) / 16 - .5;

    /* ------------------------------------------------------------------ the doctrine, per console
     * colours: how many a material may use; ramp: shades per material; dither: how the consoles that dither do it;
     * tile: how tiles are built; char: the face/body wrap sizes and colour budget; light: how light is applied.
     * Every entry names the games the rule comes from; SOURCES holds the links. */
    const DOCTRINE = {
        gb: {
            name: 'Game Boy (DMG)', colours: 4, ramp: 4, tilePx: 8,
            dither: 'sparse (a 2x2 checker only for a half tone, in small areas)', light: 'one baked key light, no smooth gradients',
            rules: ['Four shades only; sprites use three (index 0 is transparent).', 'One strict luminance ramp, darkest first; never a mid-grey between two steps.',
                'Patterns, not blends: a 2x2 checker stands in for a half shade, kept to small patches.', 'Silhouette first: readable in one shade at 160x144.'],
            char: { face: [32, 32], body: [64, 64], colours: 3 }, games: ['Link\u2019s Awakening DX', 'Donkey Kong (1994)', 'Shantae']
        },
        gbc: {
            name: 'Game Boy Color', colours: 32, ramp: 4, tilePx: 8,
            dither: 'sparse, as the DMG', light: 'palette-shifted light; fades are palette animation, not alpha',
            rules: ['Four colours per palette, eight background and eight sprite palettes.', 'Shift the palette for light, damage, fades and scene transitions.',
                'Keep each tile inside one palette.', 'Same four-step ramp discipline as the DMG, now with hue.'],
            char: { face: [32, 32], body: [64, 64], colours: 12 }, games: ['Pok\u00e9mon Crystal', 'Shantae', 'Wario Land 3']
        },
        nes: {
            name: 'NES', colours: 12, ramp: 4, tilePx: 8,
            dither: 'sparse 2x2 checker, small areas only', light: 'baked into the tile, never gradient',
            rules: ['8x8 tiles, 2bpp; background palettes of four with one shared base colour; sprites get three visible colours.',
                'Palette changes snap to 16x16 attribute blocks - design to that grid.', 'Cluster shading into a few strong steps.',
                'A sparse checker suggests a mid tone; a large dither field reads as noise.'],
            char: { face: [32, 32], body: [64, 64], colours: 9 }, games: ['Battletoads', 'Kirby\u2019s Adventure', 'Ninja Gaiden']
        },
        snes: {
            name: 'SNES', colours: 16, ramp: 5, tilePx: 8,
            dither: 'ordered / checker fades between two neighbouring ramp steps', light: 'pre-rendered light baked into the tile; HDMA bands for skies',
            rules: ['4bpp tiles pick one of sixteen 16-entry palettes: 15 visible colours plus transparent.', 'Build compact coordinated ramps, three to five shades per material, and keep a tile inside one palette.',
                'Pre-rendered art (Donkey Kong Country): model and light in 3D, render, then convert to tiles and reuse matching patches.', 'Hand-drawn edge (Yoshi\u2019s Island): irregular outlines, varied stroke weight, low-contrast distance.',
                'Skies: a few colours per scanline band, changing often enough to read as a smooth ramp.'],
            char: { face: [32, 64], body: [64, 64], colours: 15 }, games: ['Donkey Kong Country', 'Yoshi\u2019s Island', 'Super Metroid']
        },
        gba: {
            name: 'Game Boy Advance', colours: 16, ramp: 5, tilePx: 8,
            dither: 'ordered, subtle, on long ramps only', light: 'two-tone baked light with a bright rim',
            rules: ['4bpp tiles with 16-colour palettes; save 8bpp for where variety pays.', 'Depth from stacked parallax layers and transparency (Metroid Fusion).',
                'Big readable sprites; rotation and scaling as accents, not the whole picture.', 'Foreground silhouettes and interactables high-contrast on a small screen.'],
            char: { face: [32, 64], body: [64, 64], colours: 15 }, games: ['Golden Sun', 'Metroid Fusion', 'Mother 3']
        },
        ds: {
            name: 'Nintendo DS', colours: 32, ramp: 5, tilePx: 8,
            dither: 'ordered, very light', light: 'stepped toon ramp for 3D (a few bands, not a smooth gradient)',
            rules: ['Mix 2D and 3D on purpose: crisp tiled scenery, polygons for characters and props.', '3D budget is about 2,048 polygons and 6,144 vertices a frame; spend it on focal shapes.',
                'Toon look (Phantom Hourglass): a small stepped lighting ramp and large, legible characters.', 'Several independently scrolling 2D planes for depth; 3D accents share the 2D palette.'],
            char: { face: [64, 64], body: [64, 64], colours: 32 }, games: ['Zelda: Phantom Hourglass', 'Mario Kart DS', 'Castlevania: Dawn of Sorrow']
        },
        n64: {
            name: 'Nintendo 64', colours: 16, ramp: 4, tilePx: 16,
            dither: 'none (the RDP filters instead - avoid fine high-contrast noise)', light: 'vertex colours baked into the geometry; coloured distance fog',
            rules: ['4 KB of texture memory: a 4bpp/16-entry texture can be 64x64, a 16-bit one 2048 texels - work in small pieces.', 'Bake lighting into textures from a higher-resolution model (Banjo-Kazooie), and overlay a second texture for detail.',
                'Coloured distance fog hides draw distance and sets mood (Ocarina of Time, Star Fox 64).', 'The filter samples three texels, so soft low-frequency detail survives and fine noise turns to mud.'],
            char: { face: [32, 64], body: [64, 64], colours: 16 }, games: ['Banjo-Kazooie', 'Zelda: Ocarina of Time', 'Star Fox 64']
        },
        psx: {
            name: 'PlayStation', colours: 16, ramp: 5, tilePx: 16,
            dither: '4x4 ordered dither before the 15-bit quantise (the GPU\u2019s own matrix)', light: 'Gouraud vertex colours; affine UVs warp, so keep big surfaces subdivided',
            rules: ['4-bit CLUT is 16 colours, 8-bit is 256, 16-bit is direct; a texture page is 256x256 texels.', 'Apply the 4x4 ordered dither lightly on smooth ramps, never over flat areas.',
                'Shade with vertex colours: hard planes flat, curved forms Gouraud.', 'Long polygons warp (affine mapping) - split them, and let a little warp read as period-correct.'],
            char: { face: [32, 64], body: [64, 64], colours: 16 }, games: ['Metal Gear Solid', 'Vagrant Story', 'WipEout', 'WCW vs. the World']
        },
        pc: {
            name: 'PC / web', colours: 99999, ramp: 8, tilePx: 32,
            dither: 'none', light: 'smooth, with baked ambient occlusion',
            rules: ['Full colour: carry the same ramp discipline as the console version so the game reads as one style.', 'Bake ambient occlusion into textures and props.',
                'Keep the silhouette and the value structure of the console build - the PC build must not look like a different game.'],
            char: { face: [256, 256], body: [256, 256], colours: 99999 }, games: ['the studio\u2019s own look']
        }
    };
    A.SOURCES = [
        ['SNES palettes and tile budgets', 'https://snes.nesdev.org/wiki/Palettes'],
        ['Donkey Kong Country pre-rendered art pipeline (Nintendo manual)', 'https://www.nintendo.co.jp/clvs/manuals/common/pdf/CLV-P-SAALE.pdf'],
        ['Rare on DKC asset conversion', 'https://episodiccontentmag.com/2016/02/19/dkcountry1_chapter2'],
        ['Yoshi\u2019s Island hand-drawn process (Nintendo interview)', 'https://www.nintendo.com/en-gb/News/2017/October/Nintendo-Classic-Mini-SNES-developer-interview-Volume-5-Super-Mario-World-and-Super-Mario-World-2-Yoshi-s-Island-1290850.html'],
        ['SNES HDMA gradients', 'https://snes.nesdev.org/wiki/HDMA_examples'],
        ['GBA video and palettes (Tonc)', 'https://gbadev.net/tonc/video.html'],
        ['Golden Sun battle camera (developer interview)', 'https://shmuplations.com/goldensun'],
        ['Metroid Fusion transparency and scaling (Eurogamer)', 'https://www.eurogamer.net/r-metroidfusion-gba'],
        ['DS 3D budget and texture memory (GDC presentation)', 'https://media.gdcvault.com/gdc07/slides/S3727i1.pdf'],
        ['Phantom Hourglass toon shading (Aonuma interview)', 'https://web.archive.org/web/20070818043426/http:/www.gameinformer.com/News/Story/200708/N07.0802.1741.54921.htm'],
        ['N64 texture memory and formats (programming manual)', 'https://ultra64.ca/files/documentation/online-manuals/man/pro-man/pro13/13-08.html'],
        ['N64 texture filtering (programming manual)', 'https://ultra64.ca/files/documentation/online-manuals/man/pro-man/pro14/14-01.html'],
        ['Banjo-Kazooie baked lighting and 64x64 pieces (Retro Gamer via Nintendo Life)', 'https://www.nintendolife.com/news/2018/12/feature_20_years_after_the_release_of_banjo-kazooie_we_speak_to_the_guys_who_made_it'],
        ['PS1 dither matrix and texture formats (PSX-SPX)', 'https://psx-spx.consoledev.net/graphicsprocessingunitgpu'],
        ['PS1 affine mapping and subdivision (Digital Foundry, WipEout)', 'https://www.digitalfoundry.net/articles/digitalfoundry-2014-20-years-of-playstation-the-making-of-wipeout'],
        ['NES PPU graphics and palettes', 'https://famicom.party/book/09-theppu'],
        ['NES palette documentation', 'https://www.nesdev.org/wiki/PPU_palettes'],
        ['Game Boy graphics (Pan Docs)', 'https://gbdev.io/pandocs/Graphics'],
        ['Game Boy palettes (Pan Docs)', 'https://gbdev.io/pandocs/Palettes.html'],
        ['Link\u2019s Awakening DX palette-animation translucency', 'https://zladx.github.io/posts/links-awakening-partial-translucency'],
        ['AKI wrestling face textures, colours per game', 'https://vpw.ajworld.net/akitextures.html'],
        ['VPW Studio manual: face coverage and body layers', 'https://vpw.ajworld.net/vpwstudio/Manual/index.html'],
        ['32x64 face workflow (WrestleMania 2000 face guide)', 'https://aki.guide/wm2k/guide-creating-face-textures'],
        ['PS1 CLUT formats (Sony PsyQ overview)', 'https://psx.arthus.net/sdk/Psy-Q/DOCS/LIBOVR46.PDF']
    ];

    A.consoles = () => Object.keys(DOCTRINE);
    A.games = con => (DOCTRINE[con] || DOCTRINE.pc).games.slice();
    /* One line per console: what its bake actually does to a picture. This is what the studio asks for when it
     * must invent art or explain why the same drawing looks different on two machines. */
    const TECH = {
        gb: 'four DMG greens, a hard outline on the silhouette, and a thin 2x2 half-tone seam on gradients',
        gbc: 'a four-colour palette chosen per 8x8 tile, so neighbouring tiles shift palette instead of blending',
        nes: 'four colours stepped per 16x16 attribute block, sparse half-tone inside gradients',
        snes: 'the picture as a height field lit from the upper left (rim and contact shadow), five-step ramps and ordered dither, banded HDMA skies',
        gba: 'a clean 16-colour base plus a second translucent layer: rim light, haze band and sheen with real alpha',
        ds: 'a five-band toon ramp, no dither, saturated colour, crisp four-colour ramps per material',
        n64: 'the RDP 3-tap filter twice, no dither, a 16-colour CLUT and coloured distance fog added after the ramp',
        psx: 'half-resolution texels upscaled nearest, the 4x4 ordered dither, an affine row shear, then 15-bit colour',
        pc: 'smooth full colour with soft ambient occlusion from the relief, no quantise'
    };
    A.techniques = () => Object.assign({}, TECH);
    A.spec = con => { const d = DOCTRINE[con] || DOCTRINE.pc; return { console: con, name: d.name, colours: d.colours, shades: d.ramp, tilePx: d.tilePx, dither: d.dither, light: d.light, technique: TECH[con] || TECH.pc, rules: d.rules.slice(), character: { face: d.char.face.slice(), body: d.char.body.slice(), colours: d.char.colours, hairStyles: A.hairStyles(), beards: A.beards(), eyeShapes: A.eyeShapes(), paints: A.paints(), costumes: A.costumes() }, games: d.games.slice() }; };
    A.all = () => A.consoles().map(A.spec);

    /* ------------------------------------------------------------------ ramps and dither: the bake
     * Two steps, both straight from the doctrine: group the colours into materials (each gets its own ramp), then
     * choose a step inside that ramp with an ordered dither so a gradient becomes a few clean bands. */
    const medianCut = (px, K) => {
        let boxes = [px.slice()];
        while (boxes.length < K) {
            boxes.sort((a, b) => b.length - a.length);
            const b = boxes.shift(); if (b.length < 2) { boxes.push(b); break; }
            const rg = [0, 1, 2].map(c => { let lo = 255, hi = 0; for (const p of b) { if (p[c] < lo) lo = p[c]; if (p[c] > hi) hi = p[c]; } return hi - lo; });
            const c = rg.indexOf(Math.max(rg[0], rg[1], rg[2])); b.sort((p, q) => p[c] - q[c]);
            const m = b.length >> 1; boxes.push(b.slice(0, m), b.slice(m));
        }
        return boxes.filter(b => b.length).map(b => { const n = [0, 0, 0]; for (const p of b) { n[0] += p[0]; n[1] += p[1]; n[2] += p[2]; } return [n[0] / b.length, n[1] / b.length, n[2] / b.length]; });
    };
    const rampOf = (c, n) => { const out = []; for (let i = 0; i < n; i++) { const t = i / (n - 1); out.push(t < .5 ? mix(mix(c, [0, 0, 0], .62), c, t * 2) : mix(c, mix(c, [255, 255, 255], .5), (t - .5) * 2)); } return out; };
    /* how much the picture changes around a pixel: dithering belongs on gradients, never on a flat colour (that is
       what turns a clean ramp into visible checkerboard noise) */
    const flatAt = (im, x, y) => {
        const c = get(im, x, y), l = lum(c[0], c[1], c[2]); let d = 0;
        for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const q = get(im, x + dx, y + dy); d = Math.max(d, Math.abs(lum(q[0], q[1], q[2]) - l)); }
        return d < 3;
    };
    /* the ramp pipeline every style starts from: materials, then a step inside each material's ramp, with an
       ordered dither to break ties. opts: {shades, materials, dither, contrast, fog, fogAmount} */
    const rampBake = (im, opts) => {
        const out = img(im.w, im.h);
        const shades = Math.max(2, Math.round(opts.shades)), materials = Math.max(1, Math.min(64, Math.round(opts.materials || 8)));
        const px = []; for (let i = 0; i < im.data.length; i += 4) px.push([im.data[i], im.data[i + 1], im.data[i + 2]]);
        const solid = px.filter((p, i) => im.data[i * 4 + 3] > 8);
        if (!solid.length) return out;
        const ramps = medianCut(solid, materials).map(c => rampOf(c, shades));
        const k = opts.contrast == null ? 1.12 : opts.contrast;
        for (let y = 0; y < im.h; y++) for (let x = 0; x < im.w; x++) {
            const i = (y * im.w + x) * 4, a = im.data[i + 3];
            if (a < 8) { out.data[i + 3] = a; continue; }
            let c = [im.data[i], im.data[i + 1], im.data[i + 2]];
            c = c.map(v => clamp(128 + (v - 128) * k, 0, 255));
            if (opts.fog) c = mix(c, opts.fog, opts.fogAmount == null ? .25 : opts.fogAmount);
            let bi = 0, bd = 1e9;
            for (let m = 0; m < ramps.length; m++) { const mid = ramps[m][ramps[m].length >> 1], d = (mid[0] - c[0]) ** 2 * .3 + (mid[1] - c[1]) ** 2 * .59 + (mid[2] - c[2]) ** 2 * .11; if (d < bd) { bd = d; bi = m; } }
            const r = ramps[bi];
            let si = 0, sd = 1e9;
            for (let s = 0; s < r.length; s++) { const d = (r[s][0] - c[0]) ** 2 * .3 + (r[s][1] - c[1]) ** 2 * .59 + (r[s][2] - c[2]) ** 2 * .11; if (d < sd) { sd = d; si = s; } }
            const dith = flatAt(im, x, y) ? 0 : (opts.dither == null ? 1 : opts.dither) * bayer(x, y);
            put(out, x, y, r[clamp(Math.round(si + dith), 0, r.length - 1)], a);
        }
        out.ramps = ramps;
        return out;
    };

    /* ------------------------------------------------------------------ per-console style passes
     * A picture for the SNES and the same picture for the N64 are different techniques, not one bake in two palettes.
     * Each console has a pass below built from its doctrine; ART.bake dispatches to it, so every texture, tile,
     * pre-render, face and body the studio makes carries its console. */
    const DMG = [[15, 56, 15], [48, 98, 48], [139, 172, 15], [155, 188, 15]];
    const outlineAt = (im, x, y) => get(im, x, y)[3] > 8 && (get(im, x - 1, y)[3] <= 8 || get(im, x + 1, y)[3] <= 8 || get(im, x, y - 1)[3] <= 8 || get(im, x, y + 1)[3] <= 8);
    const luma = im => (x, y) => { const c = get(im, x, y); return lum(c[0], c[1], c[2]) / 255; };
    /* a weighted 3-tap blur: the RDP samples three texels and filters, which is why the N64 has no dither */
    const filter3 = im => {
        const o = img(im.w, im.h);
        for (let y = 0; y < im.h; y++) for (let x = 0; x < im.w; x++) {
            const a = get(im, x, y), b = get(im, x - 1, y), c = get(im, x + 1, y), d = get(im, x, y - 1), e = get(im, x, y + 1);
            put(o, x, y, [0, 1, 2].map(k => (a[k] * 2 + b[k] + c[k] + d[k] + e[k]) / 6), a[3]);
        }
        return o;
    };
    const quant15 = v => (Math.round(v / 8) * 8);
    const saturate = (c, t) => { const l = lum(c[0], c[1], c[2]); return [l + (c[0] - l) * t, l + (c[1] - l) * t, l + (c[2] - l) * t]; };
    const variety = im => { const L = luma(im); let mn = 1, mx = 0; for (let y = 0; y < im.h; y += 1) for (let x = 0; x < im.w; x += 1) { const v = L(x, y); if (v < mn) mn = v; if (v > mx) mx = v; } return mx - mn; };

    const PASS = {};
    /* Game Boy: four shades of one green ramp, a hard dark outline on the silhouette, a 2x2 checker only in a half
       tone. Nothing else survives - not the hue, not a gradient, not a dithered field. */
    PASS.gb = im => {
        const out = img(im.w, im.h), L = luma(im);
        for (let y = 0; y < im.h; y++) for (let x = 0; x < im.w; x++) {
            const i = (y * im.w + x) * 4, a = im.data[i + 3];
            if (a < 8) { out.data[i + 3] = 0; continue; }
            const l = L(x, y); let lvl = l < .30 ? 0 : l < .52 ? 1 : l < .76 ? 2 : 3;
            if (outlineAt(im, x, y)) lvl = 0;                         // silhouette reads at 160x144
            else if (l >= .50 && l < .545 && !flatAt(im, x, y)) lvl = ((x ^ y) & 1) ? 2 : 1;   // the DMG half tone: a thin seam, not a field
            put(out, x, y, DMG[lvl], a);
        }
        out.palette = DMG.map(c => c.slice()); out.colours = 4;
        return out;
    };
    /* Game Boy Color: a palette of four colours per 8x8 tile, so neighbouring tiles shift palette instead of blending */
    PASS.gbc = im => {
        const out = img(im.w, im.h), t = 8;
        for (let by = 0; by < im.h; by += t) for (let bx = 0; bx < im.w; bx += t) {
            const px = [];
            for (let y = by; y < Math.min(im.h, by + t); y++) for (let x = bx; x < Math.min(im.w, bx + t); x++) { const i = (y * im.w + x) * 4; if (im.data[i + 3] > 8) px.push([im.data[i], im.data[i + 1], im.data[i + 2]]); }
            if (!px.length) continue;
            const pal = medianCut(px, 4).map(c => rampOf(c, 4)).reduce((a, r) => a.concat(r), []).slice(0, 4);
            for (let y = by; y < Math.min(im.h, by + t); y++) for (let x = bx; x < Math.min(im.w, bx + t); x++) {
                const i = (y * im.w + x) * 4, a = im.data[i + 3]; if (a < 8) { out.data[i + 3] = 0; continue; }
                const c = [im.data[i], im.data[i + 1], im.data[i + 2]];
                let bi = 0, bd = 1e9; pal.forEach((p, k) => { const d = (p[0] - c[0]) ** 2 * .3 + (p[1] - c[1]) ** 2 * .59 + (p[2] - c[2]) ** 2 * .11; if (d < bd) { bd = d; bi = k; } });
                put(out, x, y, pal[bi], a);
            }
        }
        return out;
    };
    /* NES: four colours (black plus a three-step ramp), stepped per 16x16 attribute block, with a sparse checker in
       the blocks that hold a gradient. The block steps are what makes an NES picture look like an NES picture. */
    PASS.nes = im => {
        const base = rampBake(im, { shades: 4, materials: 2, dither: 0, contrast: 1.15 });
        const pal = [];                                       // the whole picture lives in a handful of colours
        for (let i = 0; i < base.data.length && pal.length < 8; i += 4) {
            if (base.data[i + 3] < 8) continue;
            const k = base.data[i] + ',' + base.data[i + 1] + ',' + base.data[i + 2];
            if (!pal.some(p => p[0] + ',' + p[1] + ',' + p[2] === k)) pal.push([base.data[i], base.data[i + 1], base.data[i + 2]]);
        }
        if (!pal.length) pal.push([128, 128, 128]);
        const out = img(im.w, im.h), b = 16;
        for (let y = 0; y < im.h; y++) for (let x = 0; x < im.w; x++) {
            const i = (y * im.w + x) * 4, a = im.data[i + 3]; if (a < 8) { out.data[i + 3] = 0; continue; }
            const shift = (((Math.floor(x / b) * 7 + Math.floor(y / b) * 3) % 3) - 1) * 14;   // attribute-block step
            const dith = (!flatAt(im, x, y) && ((x ^ y) & 1)) ? -10 : 0;
            const want = [base.data[i] + shift + dith, base.data[i + 1] + shift + dith, base.data[i + 2] + shift + dith];
            let bi = 0, bd = 1e9;
            pal.forEach((p, k) => { const d = (p[0] - want[0]) ** 2 * .3 + (p[1] - want[1]) ** 2 * .59 + (p[2] - want[2]) ** 2 * .11; if (d < bd) { bd = d; bi = k; } });
            put(out, x, y, pal[bi], a);
        }
        out.palette = pal;
        return out;
    };
    /* SNES pre-rendered: light the picture's own relief from the upper left the way a rendered model was lit before it
       became tiles, add a rim and a contact shadow, then five-step ramps with ordered dither at the seams. */
    PASS.snes = im => {
        const relief = img(im.w, im.h), L = luma(im), flat = variety(im) < .05;
        for (let y = 0; y < im.h; y++) for (let x = 0; x < im.w; x++) {
            const i = (y * im.w + x) * 4, a = im.data[i + 3]; if (a < 8) { relief.data[i + 3] = 0; continue; }
            let c = [im.data[i], im.data[i + 1], im.data[i + 2]];
            if (!flat) {
                const gx = L(x + 1, y) - L(x - 1, y), gy = L(x, y + 1) - L(x, y - 1);
                const key = clamp(.62 + (gx + gy) * 2.6, 0, 1.5);
                c = c.map(v => clamp(v * key, 0, 255));
                if (outlineAt(im, x, y)) c = mix(c, [255, 250, 235], .35);      // bright rim, as on a rendered sprite
                else if (get(im, x, y)[3] > 8 && (get(im, x + 2, y)[3] <= 8 || get(im, x - 2, y)[3] <= 8 || get(im, x, y + 2)[3] <= 8 || get(im, x, y - 2)[3] <= 8)) c = mix(c, [0, 0, 0], .28);
            }
            put(relief, x, y, c, a);
        }
        return rampBake(relief, { shades: 5, materials: flat ? 2 : 5, dither: 1, contrast: 1.16 });
    };
    /* PlayStation: half-resolution texels (a 256x256 texture page read at low res), the GPU's 4x4 ordered dither before
       the 15-bit quantise, and the affine warp a long polygon shows - the top and bottom of a quad shear. */
    PASS.psx = im => {
        const small = im.w >= 16 && im.h >= 16 ? img(Math.max(1, im.w >> 1), Math.max(1, im.h >> 1)) : im;
        if (small !== im) for (let y = 0; y < small.h; y++) for (let x = 0; x < small.w; x++) put(small, x, y, get(im, x * 2, y * 2), get(im, x * 2, y * 2)[3]);
        const chunky = img(im.w, im.h);
        for (let y = 0; y < im.h; y++) for (let x = 0; x < im.w; x++) put(chunky, x, y, get(small, Math.min(small.w - 1, Math.floor(x * small.w / im.w)), Math.min(small.h - 1, Math.floor(y * small.h / im.h))), get(small, Math.min(small.w - 1, Math.floor(x * small.w / im.w)), Math.min(small.h - 1, Math.floor(y * small.h / im.h)))[3]);
        const warped = img(im.w, im.h);
        for (let y = 0; y < im.h; y++) {
            const t = im.h > 1 ? y / (im.h - 1) : 0;
            const shear = Math.round(Math.pow(t - .5, 2) * 14 - 3.5);              // affine UV warp on a long quad
            for (let x = 0; x < im.w; x++) { const s = get(chunky, x + shear, y); put(warped, x, y, s, s[3]); }
        }
        const out = rampBake(warped, { shades: 5, materials: 4, dither: 2.0, contrast: 1.1 });
        for (let i = 0; i < out.data.length; i += 4) if (out.data[i + 3] > 8) { out.data[i] = quant15(out.data[i]); out.data[i + 1] = quant15(out.data[i + 1]); out.data[i + 2] = quant15(out.data[i + 2]); }
        return out;
    };
    /* N64: the RDP filters instead of dithering, so the picture is softened, cut to 16 CLUT colours, and washed with
       coloured distance fog. No checker anywhere; the low-frequency shapes are what survives. */
    PASS.n64 = im => {
        const soft = filter3(filter3(im)), fog = [126, 142, 168];
        const out = rampBake(soft, { shades: 4, materials: 4, dither: 0, contrast: 1.05 });
        /* the coloured fog is applied to the finished texture, as the hardware blends it per pixel: a wash that
           grows with distance, which on a wall or a body is the far end of the surface. It must come after the ramp
           or a four-step palette eats it. */
        for (let y = 0; y < out.h; y++) {
            const t = .06 + .34 * (out.h > 1 ? 1 - y / (out.h - 1) : 1);
            for (let x = 0; x < out.w; x++) {
                const i = (y * out.w + x) * 4; if (out.data[i + 3] < 8) continue;
                const c = mix([out.data[i], out.data[i + 1], out.data[i + 2]], fog, t);
                out.data[i] = c[0]; out.data[i + 1] = c[1]; out.data[i + 2] = c[2];
            }
        }
        out.fog = fog;
        return out;
    };
    /* GBA: a clean 16-colour base, then a second translucent layer over it - a rim light and a cool haze - composited
       with real alpha, the layered-transparency look (Metroid Fusion) rather than a flat texture. */
    PASS.gba = im => {
        const base = rampBake(im, { shades: 5, materials: 4, dither: .5, contrast: 1.14 }), out = img(im.w, im.h);
        for (let y = 0; y < im.h; y++) for (let x = 0; x < im.w; x++) {
            const i = (y * im.w + x) * 4, a = base.data[i + 3]; if (a < 8) { out.data[i + 3] = 0; continue; }
            let c = [base.data[i], base.data[i + 1], base.data[i + 2]], al = 255;
            if (outlineAt(im, x, y)) { c = mix(c, [255, 255, 240], .5); al = 220; }             // rim light layer
            else if (y < im.h * .22) { c = mix(c, [150, 190, 235], .30); al = 190; }             // haze layer, translucent
            else if (!flatAt(im, x, y) && ((x + y) & 3) === 0) { c = mix(c, [255, 255, 255], .18); al = 240; }   // soft sheen
            const sat = saturate(c, 1.1);
            put(out, x, y, [clamp(sat[0], 0, 255), clamp(sat[1], 0, 255), clamp(sat[2], 0, 255)], al);
        }
        return out;
    };
    /* DS: a toon ramp - five hard bands, no dither, saturated, crisp edges (Phantom Hourglass). */
    PASS.ds = im => {
        const b = rampBake(im, { shades: 5, materials: 6, dither: 0, contrast: 1.35 });
        for (let i = 0; i < b.data.length; i += 4) if (b.data[i + 3] > 8) { const c = saturate([b.data[i], b.data[i + 1], b.data[i + 2]], 1.18); b.data[i] = clamp(c[0], 0, 255); b.data[i + 1] = clamp(c[1], 0, 255); b.data[i + 2] = clamp(c[2], 0, 255); }
        return b;
    };
    /* PC: smooth, no quantise, a little ambient occlusion from the relief (the console build's value structure kept). */
    PASS.pc = im => {
        const o = img(im.w, im.h), L = luma(im);
        for (let y = 0; y < im.h; y++) for (let x = 0; x < im.w; x++) {
            const i = (y * im.w + x) * 4, a = im.data[i + 3]; if (a < 8) { o.data[i + 3] = 0; continue; }
            const ao = variety(im) < .05 ? 1 : clamp(.72 + .55 * L(x, y), .6, 1.15);
            put(o, x, y, [im.data[i] * ao, im.data[i + 1] * ao, im.data[i + 2] * ao], a);
        }
        return o;
    };

    /* the same picture, in one console's technique. opts: {shades, materials, dither, contrast, fog, fogAmount} */
    A.bake = (im, con, opts) => {
        const out = (PASS[con] || PASS.pc)(im, opts || {});
        out.console = con;
        if (opts && opts.shades) out.shades = opts.shades;
        return out;
    };
    A.styles = () => Object.keys(DOCTRINE);

    /* SNES skies are scanline bands (HDMA), not a smooth gradient: each column is cut into `bands` steps with a
       dithered seam, the way a Super Nintendo background changes colour line by line. */
    A.skyBands = (im, bands) => {
        const n = Math.max(3, Math.min(32, Math.round(bands || 10))), out = img(im.w, im.h);
        for (let k = 0; k < n; k++) {
            const y0 = Math.round(k * im.h / n), y1 = Math.round((k + 1) * im.h / n);
            if (y1 <= y0) continue;
            for (let x = 0; x < im.w; x++) {
                let r = 0, g = 0, b = 0, m = 0;
                for (let y = y0; y < y1; y++) { const c = get(im, x, y); r += c[0]; g += c[1]; b += c[2]; m++; }
                const band = [r / m, g / m, b / m];
                for (let y = y0; y < y1; y++) put(out, x, y, y === y0 + 1 && m > 2 ? mix(band, [255, 255, 255], .07) : band, 255);   // the seam line
            }
        }
        out.bands = n;
        return out;
    };

    /* A layered background in one console's technique. SNES: HDMA band sky over pre-rendered ground. GBA: translucent
       layers kept as alpha. N64: fog and filter. PSX: dither and warp. GB: four shades. */
    A.background = (kind, con, opts) => {
        opts = opts || {};
        const bg = Tex().background(kind, { w: opts.w || 256, h: opts.h || 144, seed: opts.seed || 1 });
        let flat = bg.flat;
        if (con === 'snes') flat = A.skyBands(flat, opts.bands || 12);
        if (con === 'gba') {
            flat = img(flat.w, flat.h);
            for (let i = 0; i < bg.flat.data.length; i += 4) { flat.data[i] = bg.flat.data[i]; flat.data[i + 1] = bg.flat.data[i + 1]; flat.data[i + 2] = bg.flat.data[i + 2]; flat.data[i + 3] = bg.flat.data[i + 3]; }
            for (let y = 0; y < Math.floor(flat.h * .45); y++) for (let x = 0; x < flat.w; x++) { const i = (y * flat.w + x) * 4; flat.data[i + 3] = 200; }   // sky layer kept translucent
        }
        const baked = A.bake(flat, con, { shades: con === 'gb' ? 4 : undefined });
        baked.kind = kind; baked.layers = bg.layers; baked.flat = baked;
        return baked;
    };

    /* ------------------------------------------------------------------ ground and wall tiles
     * Every tile keeps to the console palette, gains a contact shadow in its crevices (the thing that makes a tiled
     * floor look solid) and a lit top edge, then is baked into the console's ramps. */
    /* a small blur before the ramp: at 16px a noisy texture turns to mud once it has four steps (N64 doctrine) */
    const soften = (im, k) => { const o = img(im.w, im.h); for (let y = 0; y < im.h; y++) for (let x = 0; x < im.w; x++) { const a = get(im, x, y), b = get(im, x + 1, y), c = get(im, x, y + 1), d = get(im, x + 1, y + 1); put(o, x, y, [a[0] * k + (b[0] + c[0] + d[0]) / 3 * (1 - k), a[1] * k + (b[1] + c[1] + d[1]) / 3 * (1 - k), a[2] * k + (b[2] + c[2] + d[2]) / 3 * (1 - k)], a[3]); } return Object.assign(o, { cols: im.cols, rows: im.rows, tile: im.tile, names: im.names, kind: im.kind }); };
    A.tileset = (kind, con, opts) => {
        opts = Object.assign({ console: con }, opts || {});
        const D = DOCTRINE[con] || DOCTRINE.pc;
        const sheet = soften(Tex().tileset(kind, opts), opts.soften == null ? .55 : opts.soften);
        const out = img(sheet.w, sheet.h), n = sheet.tile;
        out.cols = sheet.cols; out.rows = sheet.rows; out.tile = n; out.names = sheet.names; out.kind = kind;
        for (let t = 0; t < sheet.cols * sheet.rows; t++) {
            const ox = (t % sheet.cols) * n, oy = Math.floor(t / sheet.cols) * n;
            const open = t, up = open & 1, right = open & 2, down = open & 4, left = open & 8;
            for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) {
                const s = get(sheet, ox + x, oy + y), above = get(sheet, ox + x, oy + Math.max(0, y - 1));
                let c = mix([s[0], s[1], s[2]], [above[0], above[1], above[2]], .35);      // crevice shading
                const edge = Math.min(up ? y : 99, down ? n - 1 - y : 99, left ? x : 99, right ? n - 1 - x : 99);
                if (edge === 0) c = mix(c, [0, 0, 0], .22);                                   // the tile's own rim
                if (up && y > 1 && y < 3) c = mix(c, [255, 255, 255], .22);                    // lit top lip
                put(out, ox + x, oy + y, c, 255);
            }
        }
        const baked = A.bake(out, con, { shades: D.ramp, materials: opts.materials || Math.max(3, Math.floor(D.colours / Math.max(3, D.ramp - 1))) });
        Object.assign(baked, { cols: out.cols, rows: out.rows, tile: out.tile, names: out.names, kind: kind });
        return baked;
    };
    A.texture = (kind, con, opts) => A.bake(Tex().texture(kind, opts || {}), con, opts || {});

    /* ------------------------------------------------------------------ pre-rendered art (the DKC pipeline)
     * A volume is lit from a key and a bounce light with occlusion in the creases, then the picture is reduced to the
     * console's ramps exactly like a rendered frame converted to tiles. kinds: rock, crate, hero, orb, tree. */
    A.prerender = (kind, con, o) => {
        o = o || {}; const n = o.size || 32, im = img(n, n), s = o.seed || 7, D = DOCTRINE[con] || DOCTRINE.pc;
        const shape = {
            orb: (u, v) => Math.hypot(u - .5, v - .5),
            rock: (u, v) => Math.hypot((u - .5) * .85, (v - .45) * 1.1) - .06 * fbm(u * 6, v * 6, 6, s, 3),
            crate: (u, v) => Math.max(Math.abs(u - .5), Math.abs(v - .5)),
            hero: (u, v) => Math.hypot((u - .5) / .34, (v - .62) / .5) - .05 * fbm(u * 8, v * 8, 8, s, 2),
            tree: (u, v) => Math.hypot((u - .5) / .4, (v - .55) / .45)
        }[kind] || ((u, v) => Math.hypot(u - .5, v - .5));
        const base = { orb: [210, 150, 60], rock: [120, 118, 112], crate: [150, 100, 56], hero: [70, 120, 200], tree: [60, 120, 60] }[kind] || [150, 150, 150];
        const height = (u, v) => { const d = shape(u, v); return clamp(1 - d / .5, 0, 1); };
        for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) {
            const u = (x + .5) / n, v = (y + .5) / n, h = height(u, v);
            if (h <= 0) { put(im, x, y, [0, 0, 0], 0); continue; }
            /* surface normal from the height field, then two lights: key from the upper left, cool bounce from below */
            const e = 1 / n, hx = height(u + e, v) - height(u - e, v), hy = height(u, v + e) - height(u, v - e);
            let ndl = clamp(.55 * -hx * 8 + .55 * -hy * 8 + .55, 0, 1.6);
            const ao = clamp(.45 + .55 * h, 0, 1);                                  // creases darken
            const rim = clamp((h - .82) * 4, 0, 1);                                  // bright rim on the top
            let c = mix(base, [255, 255, 255], clamp(ndl * .55, 0, .6));
            c = mix(c, [10, 14, 30], (1 - ao) * .55);
            c = mix(c, [255, 245, 210], rim * .5);
            c = mix(c, [8, 8, 14], clamp((.16 - h) * 3, 0, .55));                     // contact shadow on the silhouette edge
            if (o.texture !== false) c = mix(c, [c[0] * (0.9 + .2 * fbm(u * n / 3, v * n / 3, Math.max(2, n / 3), s + 3)), c[1] * (0.9 + .2 * fbm(u * n / 3, v * n / 3, Math.max(2, n / 3), s + 3)), c[2] * (0.9 + .2 * fbm(u * n / 3, v * n / 3, Math.max(2, n / 3), s + 3))], .45);
            put(im, x, y, c, 255);
        }
        const baked = A.bake(im, con, { shades: D.ramp, materials: Math.max(2, Math.floor(D.colours / D.ramp)), contrast: o.contrast == null ? 1.2 : o.contrast });
        baked.kind = kind;
        return baked;
    };

    /* ------------------------------------------------------------------ 3D character wraps
     * The create-a-wrestler layout, for every 3D engine: a face texture and a body atlas.
     * Face: square canvas, face centred, eyes at 31.5/64 of the height and 11/64 of the width apart, plain skin all
     * around so it wraps a head without a seam (that is the AKI layout; see ART.SOURCES).
     * Body: separate islands for torso, arms and legs with skin, cloth and a costume layer, mirrored left/right. */
    const skinOf = o => o.skin || [198, 150, 116];
    const hashStr = s => { let h = 7; const t = String(s == null ? '' : s); for (let i = 0; i < t.length; i++) h = (h * 31 + t.charCodeAt(i)) >>> 0; return h; };
    /* The eight hair styles the engines name, in their order. */
    const HAIR_STYLES = ['short', 'long', 'bun', 'curly', 'bald', 'mohawk', 'ponytail', 'crew cut'];
    A.hairStyles = () => HAIR_STYLES.slice();
    A.beards = () => ['none', 'stubble', 'goatee', 'full'];
    A.eyeShapes = () => ['almond', 'wide', 'sharp', 'sleepy'];
    A.paints = () => ['none', 'stripe', 'cheeks'];
    A.costumes = () => ['singlet', 'trunks', 'shirt', 'suit'];
    /* the look a character should get, from whatever the project knows: the studio's 8 skin and 8 hair tones, the
       32 trunks/boot colours the wrestling engine can draw, and the features the character editor stores. */
    const SKIN8 = [[223, 170, 138], [198, 150, 116], [176, 128, 96], [150, 106, 78], [128, 90, 66], [106, 74, 54], [88, 60, 44], [70, 48, 36]];
    const HAIR8 = [[36, 26, 22], [58, 40, 30], [92, 60, 40], [130, 90, 56], [170, 140, 96], [140, 60, 50], [190, 190, 190], [220, 210, 190]];
    A.characterLook = (con, c) => {
        c = c || {};
        const pick = (pal, i) => pal[((i | 0) % pal.length + pal.length) % pal.length];
        const seed = hashStr(c.name || 'character');
        return {
            name: c.name || '', seed, skin: c.skinColor || pick(SKIN8, c.skin == null ? seed % 8 : c.skin),
            hair: c.hairColor || pick(HAIR8, c.hairc == null ? (seed >> 3) % 8 : c.hairc),
            hairStyle: c.hair == null ? (seed >> 5) % 8 : c.hair, beard: c.beard == null ? 0 : c.beard,
            eyes: c.eyes == null ? (seed >> 7) % 4 : c.eyes, eye: c.eyeColor || [64, 96, 160],
            cloth: c.cloth || [58, 88, 150], accent: c.accent || [200, 60, 50], boot: c.boot || [36, 34, 34],
            costume: c.costume == null ? (seed % 3 === 0 ? 1 : 0) : c.costume, heel: c.heel ? 1 : 0,
            paint: c.paint == null ? (seed % 5 === 0 ? 1 : 0) : c.paint, scar: c.scar == null ? ((seed >> 9) % 7 === 0) : c.scar, sex: c.sex | 0
        };
    };

    /* A face from the character's own data: hair style and colour, beard shape, brows, eye shape and colour, mouth,
       paint, a scar and the costume collar. The layout is still the wrestling one (eyes at 31.5/64 of the height and
       11/64 apart, plain skin around so the head has no seam), but two characters no longer share a mask. */
    A.faceWrap = (con, o) => {
        o = o || {}; const D = DOCTRINE[con] || DOCTRINE.pc, size = D.char.face.slice(0, 2), w = size[0], h = size[1];
        const seed = o.seed == null ? hashStr(o.name) : (o.seed >>> 0);
        const skin = skinOf(o), hair = o.hair || [46, 32, 26], eye = o.eye || [64, 96, 160], cloth = o.cloth || [120, 60, 60], accent = o.accent || mix(cloth, [255, 255, 255], .35);
        const style = Math.abs(o.hairStyle | 0) % 8, beard = Math.max(0, Math.min(3, o.beard | 0)), shape = Math.abs(o.eyes | 0) % 4, paint = Math.max(0, Math.min(2, o.paint | 0));
        const im = img(w, h), cx = w / 2, ey = h * 31.5 / 64, ex = w * 11 / 64, s = Math.max(1, w / 32);
        const shade = mix(skin, [0, 0, 0], .26), lit = mix(skin, [255, 255, 255], .22), hairDark = mix(hair, [0, 0, 0], .35);
        const eyeH = [2.3, 2.6, 1.9, 1.6][shape] * s, eyeW = [3.1, 3.6, 3.3, 3.0][shape] * s;
        const angry = o.heel ? 1 : (seed >> 11) % 5 === 0 ? 1 : 0, grin = (seed >> 13) % 3 === 0;
        for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
            const u = (x + .5) / w, v = (y + .5) / h, dx = (x + .5 - cx) / w, dy = (y + .5 - ey) / h;
            const oval = Math.hypot(dx / .30, (dy + 0.02) / .40);
            let c = skin, a = 255;
            if (oval < 1.06) c = mix(skin, shade, clamp(Math.abs(dx) / .30 * .45 + Math.max(0, dy) * .25, 0, .5));
            if (oval < 1) {
                /* eyes: sclera, iris in the character's colour, pupil, one highlight */
                for (const side of [-1, 1]) {
                    const ex2 = x + .5 - (cx + side * ex), ey2 = y + .5 - ey;
                    if ((ex2 / eyeW) ** 2 + ((ey2 + (shape === 2 ? side * angry * 1.1 * s : 0)) / eyeH) ** 2 < 1) {
                        c = [238, 236, 230];
                        if (Math.hypot(ex2 / (1.7 * s), ey2 / (1.7 * s)) < 1) c = eye;
                        if (Math.hypot(ex2 / (0.8 * s), ey2 / (0.9 * s)) < 1) c = [18, 14, 18];
                        if (ex2 < -0.6 * s && ey2 < -0.6 * s) c = [250, 250, 250];
                    }
                    /* eyebrow: a bar that tilts for a heel */
                    const browY = ey - h * .085 - side * angry * 1.2 * s;
                    if (Math.abs(y + .5 - browY) < 1.4 * s && Math.abs(ex2) < 3.4 * s && Math.abs(ex2) > .6 * s) c = mix(hairDark, skin, .15);
                }
                /* nose: a shadow and two nostrils */
                if (Math.abs(x + .5 - cx) < 1.5 * s && Math.abs(y + .5 - (ey + 4.5 * s)) < 2.4 * s) c = mix(c, shade, .35);
                if (Math.abs(Math.abs(x + .5 - cx) - 1.3 * s) < .8 * s && Math.abs(y + .5 - (ey + 5.6 * s)) < .9 * s) c = mix(c, [40, 20, 20], .7);
                /* mouth: a line, or a grin that curves up at the corners */
                const mouthY = ey + h * .155, md = Math.abs(dx) / .055;
                const curve = grin ? -Math.abs(dx) * h * .5 : 0;
                if (Math.abs(y + .5 - (mouthY + curve)) < 1.1 * s && md < 1) c = mix([90, 40, 44], skin, grin ? .1 : .35);
                /* beard: stubble is a sparse dither, a goatee is a chin patch, full is the jaw and moustache */
                const jaw = y > ey + 6 * s && Math.abs(dx) < .24 && oval > .35;
                if (beard === 1 && jaw && ((x + y) & 1) === 0) c = mix(c, hairDark, .35);
                if (beard === 2 && Math.abs(dx) < .10 && y > ey + 7 * s && y < ey + 12 * s) c = mix(c, hairDark, .55);
                if (beard === 3 && (jaw || (Math.abs(y + .5 - (ey + 8.4 * s)) < 1.2 * s && md < .8))) c = mix(c, hairDark, .7);
            }
            /* hair: eight silhouettes, drawn over the forehead and around the head */
            const hTop = style === 4 ? 0 : style === 7 ? .155 : style === 5 ? .30 : style === 1 ? .19 : .205;
            if (style !== 4 && v < hTop) c = mix(c, hair, clamp((hTop - v) / .045, 0, 1));
            if (style === 1 && v > .16 && v < .74 && Math.abs(dx) > .255) c = mix(c, hair, .95);                // long
            if (style === 2 && Math.hypot((x + .5 - cx) / (7 * s), (y + .5 - h * .055) / (5 * s)) < 1) c = hair;  // bun
            if (style === 3 && v < .24 && ((x * 3 + y * 5 + (seed & 7)) % 7 < 3)) c = mix(c, hair, .95);       // curls
            if (style === 5 && Math.abs(dx) < .085 && v < .30) c = hair;                                       // mohawk
            if (style === 6 && v > .18 && v < .82 && dx > .22 && dx < .40) c = mix(c, hair, .9);               // ponytail
            if (style === 7 && v < .16) c = mix(c, hairDark, .85);                                             // crew cut
            if (style === 4 && v < .16 && Math.hypot(dx / .16, (v - .10) / .06) < 1) c = mix(c, lit, .55);     // bald shine
            /* face paint and a scar, the small marks that make a wrestler recognisable */
            if (paint === 1 && Math.abs(v - 31.5 / 64) < .022) c = mix(c, accent, .6);
            if (paint === 2 && v > .52 && v < .74 && Math.abs(Math.abs(dx) - .13) < .028) c = mix(c, accent, .65);
            if (o.scar && Math.abs(dx - .14) < .012 && v > .46 && v < .66) c = mix(c, [150, 90, 90], .8);
            if (v > .90) c = mix(c, cloth, .92);                                                               // collar
            if (v > .955) c = mix(c, accent, .7);                                                              // trim
            put(im, x, y, c, a);
        }
        const baked = A.bake(im, con, { shades: Math.max(3, Math.min(5, D.ramp)), materials: Math.max(3, D.char.colours > 32 ? 8 : 4), contrast: 1.1 });
        baked.wrap = 'face'; baked.uv = { eyes: [[.5 - 11 / 64, 31.5 / 64], [.5 + 11 / 64, 31.5 / 64]], head: [.5, .5] };
        baked.look = { hairStyle: style, beard, eyes: shape, paint };
        return baked;
    };

    /* A body wrap from the costume: singlet, trunks, shirt or suit, with the character's stripes, emblem, wristbands
       and boots. Islands are the wrestling layout the engines draw: torso, two arms, two legs. */
    A.bodyWrap = (con, o) => {
        o = o || {}; const D = DOCTRINE[con] || DOCTRINE.pc, size = D.char.body.slice(0, 2), w = size[0], h = size[1];
        const seed = o.seed == null ? hashStr(o.name || 'body') : (o.seed >>> 0);
        const cloth = o.cloth || [62, 120, 196], skin = skinOf(o), trim = o.trim || mix(cloth, [255, 255, 255], .3), boot = o.boot || [38, 34, 32], accent = o.accent || mix(cloth, [255, 255, 255], .45);
        const costume = Math.abs(o.costume | 0) % 4, stripeW = 1 + (seed % 3), emblem = seed % 3;
        const im = img(w, h);
        const isl = [[0, 0, w, h * .44], [0, h * .44, w / 2, h * .30], [w / 2, h * .44, w / 2, h * .30], [0, h * .74, w / 2, h * .26], [w / 2, h * .74, w / 2, h * .26]];
        isl.forEach((r, k) => {
            for (let y = Math.floor(r[1]); y < Math.floor(r[1] + r[3]); y++) for (let x = Math.floor(r[0]); x < Math.floor(r[0] + r[2]); x++) {
                const u = (x - r[0]) / r[2], v = (y - r[1]) / r[3], px = x - r[0], edge = Math.min(u, 1 - u) * r[2];
                let c;
                if (k === 0) {
                    /* torso: what the character wears */
                    if (costume === 0) c = cloth;                                        // singlet
                    else if (costume === 1) c = v > .38 ? cloth : skin;                  // trunks: bare chest
                    else if (costume === 2) c = cloth;                                   // shirt
                    else c = mix(cloth, [0, 0, 0], .3);                                  // suit
                    if (costume === 1 && v > .36 && v < .40) c = accent;                 // waistband
                    if (costume === 0 && v < .10) c = trim;                              // collar
                    if (costume === 1 && v < .10) c = mix(skin, [0, 0, 0], .2);
                    if (costume === 3) c = Math.abs(u - .5) < .02 ? mix(c, accent, .8) : c;  // zip
                    if (costume === 2 && v < .09) c = mix(c, trim, .7);                  // t-shirt collar
                    /* side stripes in the accent colour, and a chest emblem */
                    if (Math.abs(u - .5) > .40 && Math.abs(u - .5) < .40 + stripeW / r[2]) c = accent;
                    const emY = .22 + (seed % 4) * .04, emX = .5 + ((seed >> 4) % 3 - 1) * .10;
                    if (Math.hypot((u - emX) / .07, (v - emY) / .09) < 1) c = emblem === 0 ? accent : emblem === 1 ? trim : mix(accent, [255, 255, 255], .3);
                } else if (k <= 2) {
                    /* arms: bare, short sleeve or long sleeve */
                    const sleeveEnd = costume === 2 ? .55 : costume === 3 ? .95 : costume === 0 ? .12 : .10;
                    c = v < sleeveEnd ? cloth : mix(skin, [0, 0, 0], .06);
                    if (v > .86) c = accent;                                             // wristband
                } else {
                    /* legs: shorts / trunks, skin, then boots with a sole and laces */
                    const legEnd = costume === 1 ? .34 : .22;
                    c = v < legEnd ? cloth : mix(skin, [0, 0, 0], .05);
                    if (v >= legEnd - .04 && v < legEnd) c = accent;                     // short cuff
                    if (v > .74) { c = boot; if (v > .94) c = mix(boot, [0, 0, 0], .5); }  // boot and sole
                    if (v > .76 && v < .92 && (px % 3 === 0)) c = mix(c, trim, .35);      // laces
                }
                if (edge < 1.2) c = mix(c, [0, 0, 0], .35);                              // island edge
                c = mix(c, mix(c, [255, 255, 255], .3), clamp(1 - v, 0, 1) * .45);        // lit top
                c = mix(c, [0, 0, 0], clamp((v - .86) * 1.5, 0, .3));                     // shaded bottom
                put(im, x, y, c, 255);
            }
        });
        const baked = A.bake(im, con, { shades: Math.max(4, Math.min(6, D.ramp + 1)), materials: Math.max(4, D.char.colours > 32 ? 8 : 6), contrast: 1.18 });
        baked.wrap = 'body'; baked.uv = { torso: [0, 0, 1, .44], armL: [0, .44, .5, .30], armR: [.5, .44, .5, .30], legL: [0, .74, .5, .26], legR: [.5, .74, .5, .26] };
        baked.costume = A.costumes()[costume];
        return baked;
    };
    A.dataURL = im => {
        if (isNode) return 'data:image/png;base64,' + Tex().toPNG(im).toString('base64');
        return Tex().toCanvas(im).toDataURL('image/png');
    };
    /* Every 3D character also needs the console's face and body wrap, whatever engine it plays in. The look comes from
       the character: the colours on its blocks, the features its art settings hold (m.art: hair style, beard, eyes,
       costume, accent), and its name, so two characters are never the same mask. */
    A.modelLook = m => {
        const col = id => { const b = (m.blocks || []).find(x => x.id === id && x.color); return b ? b.color : null; };
        const art = m.art || {};
        return A.characterLook(null, Object.assign({ name: m.name || m.id, heel: art.heel }, art, {
            skinColor: col('head') || art.skinColor, hairColor: col('hair') || art.hairColor,
            cloth: col('torso') || art.cloth, boot: col('shoes') || art.boot
        }));
    };
    A.ensureChars = (P, console) => {
        if (!P || !P.sprite3d || !Array.isArray(P.sprite3d.models)) return { ok: false, why: 'This project has no 3D characters yet (open the 3D sprite builder and make one).', made: [] };
        const con = console || P.console || 'ds', made = [];
        P.sprite3d.models.forEach(m => {
            /* a wrap the user uploaded (manual) is never replaced; a generated one is remade when it was made for
               another console, so a ROM always ships its own console's technique */
            const makeFace = !m.face || (!m.face.manual && m.face.console !== con);
            const makeBody = !m.body || (!m.body.manual && m.body.console !== con);
            if (!makeFace && !makeBody) return;
            const look = A.modelLook(m);
            if (makeFace) m.face = Object.assign({ src: A.dataURL(A.faceWrap(con, look)), console: con, w: DOCTRINE[con].char.face[0], h: DOCTRINE[con].char.face[1], look: look });
            if (makeBody) m.body = Object.assign({ src: A.dataURL(A.bodyWrap(con, look)), console: con, w: DOCTRINE[con].char.body[0], h: DOCTRINE[con].char.body[1], look: look });
            made.push(m.id);
        });
        return { ok: true, console: con, made, total: P.sprite3d.models.length };
    };

    /* ------------------------------------------------------------------ the AI's brief
     * What the internal AI should ask an image generator for, and what to check afterwards. */
    A.prompt = (con, subject) => {
        const s = A.spec(con);
        return 'Make ' + (subject || 'a game texture') + ' for the ' + s.name + '. ' + s.rules.join(' ') +
            ' Use ' + s.colours + ' colours or fewer and ' + s.shades + ' shades per material, built as clean ramps (' + s.dither + '). ' +
            'Light: ' + s.light + '. Keep the silhouette readable at native size, no anti-aliasing, no photo texture noise, and tile seamlessly on a ' + s.tilePx + 'px grid. ' +
            'It should look like the best ' + s.name + ' games (' + s.games.join(', ') + '), not like a downscaled modern render.';
    };

    /* ------------------------------------------------------------------ engine hook
     * NRTex.forConsole hands every console reduction to this module, so a texture generated anywhere in the studio
     * (asset library, 3D builder, engine export) carries the console's technique instead of a generic median cut. */
    A.install = () => { const T = Tex(); if (T) T.baker = (im, con) => A.bake(im, con); return true; };
    A.install();
    if (typeof module !== 'undefined') module.exports = A; else root.NRArtStyle = A;
})(typeof window !== 'undefined' ? window : globalThis);
