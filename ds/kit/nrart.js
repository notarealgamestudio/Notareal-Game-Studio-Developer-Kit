/* nrart.js - what pictures a game needs, and a framework that makes them on this computer.
 *
 * The internal AI only ever writes words. This module is the part that knows which images and objects a game's
 * customisation slots can use, how big each one is, and how to draw it: seamless wall textures, wallpapers, posters,
 * roof covers, ground and sky, clothing fabric, icons, props, character sprites and cover art. It routes a plain
 * description to a procedural generator (nrtex.js), or writes a ready-to-paste prompt for an image model, or says
 * plainly that a slot needs a real photo (faces).
 *
 *   NRArt.NEEDS                     -> the catalogue: [{id, slot, name, what, why, size, gen, keys, prompt}]
 *   NRArt.suggest(text, n)          -> the needs a description calls for, best first
 *   NRArt.brief(id, subject)        -> a prompt for an image model, with size and use
 *   NRArt.make(id, {text, seed})     -> {need, image:{w,h,data}, plan} or {need, photo:true, ...} for faces
 *   NRArt.kit(text, {count, seed})  -> a matching set of images for one game, all from the same seed/palette
 *   NRArt.apply(project, items, enc) -> drops images into the project slots that take pictures (walls, posters,
 *                                       clothing, sky, land) and reports what changed; enc(image) -> data URL
 *   NRArt.guide()                   -> one paragraph the AI gets so it knows what can be made
 */
(function (root) {
    'use strict';
    const A = {};
    const req = n => (typeof require === 'function' && typeof module !== 'undefined') ? require('./' + n) : root[n];
    const T = () => req('nrtex.js');
    const FAC = () => req('nrfacade.js');
    const CL = () => req('nrcloth.js');

    A.NEEDS = [
        { id: 'wall_exterior', slot: 'facade', name: 'Building exterior wall', size: 64, gen: 'wall', keys: ['wall', 'building', 'exterior', 'facade', 'brick', 'concrete', 'siding', 'stone', 'alley', 'house', 'shop', 'city', 'street', 'warehouse', 'tower'], about: 'A seamless wall a building can wear.', where: '3D level builder > Building > Wall look (Your pictures).', prompt: 'seamless tileable pixel-art building wall' },
        { id: 'wallpaper', slot: 'facade', name: 'Wallpaper', size: 64, gen: 'wallpaper', keys: ['wallpaper', 'interior', 'inside', 'bedroom', 'parlour', 'parlor', 'kitchen', 'stripes', 'floral', 'damask', 'polka', 'checker', 'panelling', 'paneling', 'room'], about: 'An interior-style pattern, usable on any wall or built room.', where: '3D level builder > Building > Wall look > Wallpaper.', prompt: 'seamless tileable wallpaper pattern' },
        { id: 'poster', slot: 'poster', name: 'Poster', size: 64, gen: 'poster', keys: ['poster', 'bill', 'advert', 'advertisement', 'sign', 'wanted', 'gig', 'concert', 'movie', 'sale', 'notice', 'flyer', 'neon'], about: 'A printed poster hung on a building wall.', where: '3D level builder > Building > Poster.', prompt: 'retro pixel-art poster with a frame and a title band' },
        { id: 'roof', slot: 'roof', name: 'Roof cover', size: 64, gen: 'roof', keys: ['roof', 'tile', 'slate', 'thatch', 'shingle', 'ceiling', 'top'], about: 'A tiled cover drawn over the top of a building.', where: '3D level builder > Building > Roof.', prompt: 'seamless pixel-art roof tiles seen from above' },
        { id: 'ground', slot: 'land', name: 'Ground / floor', size: 64, gen: 'ground', keys: ['ground', 'floor', 'grass', 'dirt', 'sand', 'road', 'street', 'path', 'carpet', 'snow', 'mud', 'field', 'tiles', 'cobble'], about: 'A seamless ground or floor texture.', where: 'Asset library (Land types) and the 2D tile set.', prompt: 'seamless pixel-art ground texture' },
        { id: 'sky', slot: 'sky', name: 'Sky / backdrop', size: [256, 96], gen: 'sky', keys: ['sky', 'sunset', 'night', 'cloud', 'stars', 'space', 'background', 'backdrop', 'horizon', 'mountains', 'sea', 'dusk', 'dawn'], about: 'A wide sky or background picture.', where: 'Asset library (Skylines) and game backgrounds.', prompt: 'pixel-art sky backdrop' },
        { id: 'clothing', slot: 'cloth', name: 'Clothing picture', size: 64, gen: 'fabric', keys: ['clothing', 'clothes', 'shirt', 'tshirt', 't-shirt', 'dress', 'suit', 'outfit', 'fabric', 'denim', 'jacket', 'uniform', 'top'], about: 'A clothing picture worn on a 3D character.', where: '3D level builder > Person / Player look > Clothing picture.', prompt: 'seamless pixel-art clothing fabric' },
        { id: 'face', slot: 'face', name: 'Face wrap', size: 64, gen: 'photo', keys: ['face', 'portrait', 'photo', 'head', 'selfie'], about: 'A real face photo for a character head, cropped square.', where: 'Person / Player look > Face picture, or the Face wrap maker.', prompt: 'front-facing portrait photo, even light, centred' },
        { id: 'sprite', slot: 'sprite', name: 'Character or enemy sprite', size: 32, gen: 'icon', keys: ['sprite', 'character', 'enemy', 'hero', 'monster', 'player', 'robot', 'creature'], about: 'A small standing character read at a glance.', where: 'Characters tab / sprite sheet.', prompt: 'single pixel-art character sprite, centred, plain background' },
        { id: 'prop', slot: 'prop', name: 'Prop or object', size: 32, gen: 'icon', keys: ['prop', 'object', 'crate', 'barrel', 'tree', 'rock', 'chest', 'coin', 'key', 'potion', 'sword', 'chest', 'bush'], about: 'A small object placed in a level.', where: '3D level builder > Prop, or the sprite sheet.', prompt: 'single pixel-art game object, centred, plain background' },
        { id: 'ui_icon', slot: 'icon', name: 'UI icon', size: 16, gen: 'icon', keys: ['icon', 'button', 'hud', 'heart', 'star', 'coin', 'arrow', 'menu', 'ui'], about: 'A tiny icon for the HUD, menus and pickups.', where: 'HUD and menu art.', prompt: 'single pixel-art UI icon, centred, transparent background' },
        { id: 'cover', slot: 'cover', name: 'Cover / title art', size: [256, 96], gen: 'cover', keys: ['cover', 'title', 'box art', 'banner', 'logo', 'title screen'], about: 'Wide art for the title screen and cover.', where: 'Identity tab (cover picture) and the title screen.', prompt: 'wide pixel-art game cover, space for a title' }
    ];
    A.IDS = A.NEEDS.map(n => n.id);
    A.need = id => A.NEEDS.find(n => n.id === id) || A.NEEDS[0];

    const ROUTE = [
        [/brick|terracotta/i, 'brick', 'brick'], [/stone|rock|cobble|granite|marble/i, 'stone', 'stone'],
        [/concrete|cement|plaster|render/i, 'concrete', 'concrete'], [/metal|steel|iron|rivet|corrugat/i, 'metal', 'metal'],
        [/wood|plank|timber|board/i, 'wood', 'wood'], [/grass|moss|leaf|leaves|foliage|jungle/i, 'grass', 'grass'],
        [/dirt|soil|earth/i, 'dirt', 'dirt'], [/mud|swamp|bog/i, 'mud', 'mud'],
        [/sand|beach|desert/i, 'sand', 'sand'], [/snow|ice|frost|winter/i, 'snow', 'snow'],
        [/lava|magma|volcan|fire/i, 'lava', 'lava'], [/water|sea|ocean|river|wave/i, 'water', 'water'],
        [/asphalt|road|street|tarmac/i, 'asphalt', 'asphalt'], [/tile|ceramic|bathroom|aqua/i, 'tile', 'tile'],
        [/carpet|rug|felt/i, 'carpet', 'carpet'], [/fabric|cloth|denim|canvas|cotton/i, 'fabric', 'fabric'],
        [/rust|corrod|scrap/i, 'rust', 'rust'], [/leaves|forest|bush/i, 'leaves', 'leaves']
    ];
    const route = (text, def) => { const s = String(text || ''); for (const [re, k, p] of ROUTE) if (re.test(s)) return { kind: k, palette: p }; return { kind: def.kind, palette: def.palette }; };
    const seedOf = (o, i) => (o && o.seed ? o.seed : 7) + i * 101;
    const put = (im, x, y, c) => { x |= 0; y |= 0; if (x < 0 || y < 0 || x >= im.w || y >= im.h) return; const i = (y * im.w + x) * 4; im.data[i] = c[0]; im.data[i + 1] = c[1]; im.data[i + 2] = c[2]; im.data[i + 3] = c[3] == null ? 255 : c[3]; };
    const rect = (im, x, y, w, h, c) => { for (let j = 0; j < h; j++) for (let i = 0; i < w; i++) put(im, x + i, y + j, c); };
    const mix = (a, b, t) => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];
    const ACCENT = { red: [214, 62, 52], blue: [58, 120, 214], yellow: [244, 204, 56], green: [70, 168, 84], purple: [150, 80, 196], orange: [238, 132, 40], cyan: [70, 210, 220], pink: [230, 108, 168] };
    const accentOf = text => { for (const k of Object.keys(ACCENT)) if (new RegExp(k, 'i').test(text)) return ACCENT[k]; return ACCENT.red; };

    const tex = (text, size, seed, def) => { const r = route(text, def), N = T(); return N.texture(r.kind, { size: size, seed: seed, palette: r.palette }) || N.texture(r.kind, { size: size, seed: seed }); };

    /* an interior pattern on top of a texture: stripes, dots, checker, floral, damask */
    const pattern = (im, kind, seed) => {
        const acc = [220, 206, 186], dark = [150, 128, 108], S = im.w;
        const at = (x, y) => { const i = (y * S + x) * 4; return [im.data[i], im.data[i + 1], im.data[i + 2]]; };
        if (kind === 'dots') { for (let y = 6; y < S; y += 12) for (let x = 6 + ((y / 12 | 0) % 2 ? 6 : 0); x < S; x += 12) rect(im, x - 1, y - 1, 3, 3, dark); }
        else if (kind === 'checker') { for (let y = 0; y < S; y += 8) for (let x = 0; x < S; x += 8) if (((x + y) / 8 | 0) % 2) rect(im, x, y, 8, 8, mix(at(x, y), dark, .55)); }
        else if (kind === 'floral') { for (let y = 8; y < S; y += 16) for (let x = 8; x < S; x += 16) { rect(im, x - 1, y - 3, 2, 7, acc); rect(im, x - 3, y - 1, 7, 2, acc); rect(im, x - 1, y - 1, 2, 2, ACCENT.yellow); } }
        else if (kind === 'damask') { for (let y = 8; y < S; y += 16) for (let x = 8; x < S; x += 16) { rect(im, x - 1, y - 5, 3, 11, acc); rect(im, x - 4, y - 1, 9, 3, acc); rect(im, x, y - 2, 2, 5, dark); } }
        else { for (let x = 0; x < S; x += 10) rect(im, x, 0, 4, S, mix(at(x, 0), acc, .5)); }
    };
    /* a poster: texture, dark frame, title band and a motif */
    const poster = (text, size, seed) => {
        const im = tex(text, size, seed, { kind: 'fabric', palette: 'fabric' }), S = im.w, acc = accentOf(text);
        for (let x = 0; x < S; x++) for (let y = 0; y < S; y++) if (x < 2 || y < 2 || x > S - 3 || y > S - 3) put(im, x, y, [26, 24, 30]);
        rect(im, 3, 3, S - 6, Math.round(S * .3), mix(acc, [20, 20, 24], .45));
        rect(im, 6, 5, S - 12, 2, [246, 240, 220]); rect(im, 6, 9, Math.round((S - 12) * .6), 2, [246, 240, 220]);
        rect(im, 5, Math.round(S * .42), S - 10, Math.round(S * .12), acc);
        for (let i = 0; i < 3; i++) rect(im, 8, Math.round(S * .62) + i * 6, S - 16 - i * 7, 2, [230, 226, 214]);
        const cx = S >> 1, cy = Math.round(S * .34);
        for (let i = 0; i < 5; i++) { const a = -Math.PI / 2 + i * Math.PI * .4; rect(im, cx + Math.cos(a) * 5 - 1, cy + Math.sin(a) * 5 - 1, 3, 3, [250, 220, 120]); }
        return im;
    };
    /* a roof cover: texture plus tile or shingle rows */
    const roof = (text, size, seed) => {
        const im = tex(text, size, seed, { kind: 'tile', palette: 'tile' }), S = im.w;
        if (/thatch|straw/i.test(text)) { for (let i = 0; i < 180; i++) { const x = (i * 37 + seed) % S, y = (i * 59 + seed * 3) % S; rect(im, x, y, 3 + (i % 3), 1, [186, 158, 96]); } }
        else if (/metal|steel|corrugat/i.test(text)) { for (let x = 0; x < S; x += 4) rect(im, x, 0, 1, S, [150, 156, 164]); }
        else { for (let y = 0; y < S; y += 8) for (let x = 0; x < S; x += 8) { rect(im, x, y, 8, 1, [40, 34, 30, 160]); rect(im, x, y + 1, 6, 1, [255, 255, 255, 40]); } }
        return im;
    };
    /* a small icon: coin, heart, star, sword, key, potion, crate, tree, arrow */
    const icon = (text, size, seed) => {
        const S = Math.max(8, size), im = { w: S, h: S, data: new Uint8ClampedArray(S * S * 4) }, s = S / 16, t = String(text || '');
        const R = (x, y, w, h, c) => rect(im, Math.round(x * s), Math.round(y * s), Math.max(1, Math.round(w * s)), Math.max(1, Math.round(h * s)), c);
        const gold = [246, 200, 60], dark = [110, 76, 20];
        if (/heart|life|health/i.test(t)) { const c = [226, 62, 80]; R(3, 4, 4, 4, c); R(9, 4, 4, 4, c); R(3, 6, 10, 5, c); R(5, 10, 6, 3, c); R(7, 12, 2, 2, c); }
        else if (/coin|gold|money/i.test(t)) { for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) if (Math.hypot(x - 8, y - 8) < 6.4) R(x, y, 1, 1, Math.hypot(x - 8, y - 8) < 4 ? gold : dark); R(6, 6, 2, 5, [255, 240, 170]); }
        else if (/star|goal/i.test(t)) { for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) { const d = Math.abs(Math.hypot(x - 8, y - 8) - 6); if (d < 2 || (Math.abs(x - 8) < 1.4 && y > 3 && y < 14) || (Math.abs(y - 8) < 1.4 && x > 3 && x < 14)) R(x, y, 1, 1, gold); } }
        else if (/sword|blade|weapon/i.test(t)) { R(7, 2, 2, 9, [210, 216, 226]); R(6, 1, 4, 2, [240, 244, 250]); R(4, 11, 8, 2, [160, 120, 60]); R(7, 13, 2, 3, [110, 80, 40]); }
        else if (/key/i.test(t)) { R(2, 7, 7, 2, gold); R(1, 5, 3, 3, gold); R(1, 8, 3, 3, gold); R(9, 6, 2, 4, gold); R(11, 6, 2, 1, gold); R(11, 8, 2, 1, gold); }
        else if (/potion|bottle|elixir/i.test(t)) { R(6, 2, 4, 2, [190, 200, 210]); R(5, 4, 6, 2, [190, 200, 210]); R(4, 6, 8, 8, [120, 220, 150]); R(4, 6, 8, 2, [80, 170, 110]); }
        else if (/crate|box/i.test(t)) { R(2, 2, 12, 12, [170, 120, 60]); R(2, 2, 12, 1, [210, 170, 100]); R(2, 7, 12, 1, [120, 80, 40]); R(7, 2, 1, 12, [120, 80, 40]); }
        else if (/tree|bush|plant/i.test(t)) { R(7, 7, 2, 8, [110, 76, 46]); for (let y = 0; y < 10; y++) for (let x = 0; x < 16; x++) if (Math.hypot(x - 8, y - 6) < 6) R(x, y, 1, 1, [64, 148, 70]); }
        else if (/arrow|menu|way/i.test(t)) { R(6, 2, 4, 8, [240, 240, 246]); for (let i = 0; i < 4; i++) R(2 + i, 9 + i, 12 - i * 2, 2, [240, 240, 246]); }
        else { for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) { const d = Math.hypot(x - S / 2, y - S / 2); if (d < S * .34) R(x, y, 1, 1, d < S * .22 ? gold : dark); } }
        return im;
    };

    A.suggest = (text, n) => {
        const s = String(text || '').toLowerCase(), scored = A.NEEDS.map(need => { let score = 0; for (const k of need.keys) if (s.includes(k)) score += k.length >= 6 ? 3 : 2; if (s.includes(need.slot)) score += 2; return { need, score }; });
        scored.sort((a, b) => b.score - a.score);
        const hit = scored.filter(x => x.score > 0).map(x => x.need);
        const base = A.NEEDS.filter(x => ['wall_exterior', 'ground', 'sky', 'ui_icon'].includes(x.id));
        const out = hit.slice();
        for (const b of base) if (!out.includes(b)) out.push(b);
        return out.slice(0, Math.max(1, n || 6));
    };
    A.brief = (id, subject) => { const need = A.need(id), sz = Array.isArray(need.size) ? need.size.join('x') : need.size; return (subject ? String(subject) + ': ' : '') + need.prompt + '. ' + sz + ' pixels, ' + (need.gen === 'photo' ? 'a real photograph, not drawn' : 'pixel art, no text, no watermark') + '. Used as ' + need.where; };
    A.guide = () => 'Pictures this studio can use, and their sizes: ' + A.NEEDS.map(n => n.name + ' (' + (Array.isArray(n.size) ? n.size.join('x') : n.size) + 'px) - ' + n.about + ' It goes in: ' + n.where).join(' | ') + '. You can make these from a description with NRArt (procedural, offline); faces must be real photos.';

    A.make = (id, o = {}) => {
        const need = A.need(id), seed = (o.seed || 7) + A.IDS.indexOf(need.id) * 37;
        if (need.gen === 'photo') return { need: need, photo: true, note: 'A face wrap is a real photo of a face: upload one in the Person tool or the Face wrap maker. Nothing is drawn for this slot.' };
        let image = null, plan = { need: need.id, seed: seed };
        if (need.gen === 'wall') image = tex(o.text, need.size, seed, { kind: 'brick', palette: 'brick' });
        else if (need.gen === 'wallpaper') { image = tex(o.text, need.size, seed, { kind: 'fabric', palette: 'fabric' }); const k = /dots|polka/i.test(o.text) ? 'dots' : /check/i.test(o.text) ? 'checker' : /floral|flower/i.test(o.text) ? 'floral' : /damask/i.test(o.text) ? 'damask' : 'stripes'; pattern(image, k, seed); plan.pattern = k; }
        else if (need.gen === 'poster') image = poster(o.text, need.size, seed);
        else if (need.gen === 'roof') image = roof(o.text, need.size, seed);
        else if (need.gen === 'ground') { image = tex(o.text, need.size, seed, { kind: 'grass', palette: 'grass' }); plan.kind = route(o.text, { kind: 'grass', palette: 'grass' }).kind; }
        else if (need.gen === 'fabric') { image = tex(o.text, need.size, seed, { kind: 'fabric', palette: 'fabric' }); plan.kind = 'fabric'; }
        else if (need.gen === 'sky') {
            const N = T(), list = N.backgrounds(), kind = list.find(k => new RegExp(k.split('_').join('|'), 'i').test(String(o.text || ''))) || (/night|space|star/i.test(o.text) ? (list.includes('night') ? 'night' : list[0]) : list[0]);
            const bg = N.background(kind, { w: need.size[0], h: need.size[1], seed: seed });
            image = bg.flat || (bg.layers && bg.layers[bg.layers.length - 1]); plan.kind = kind;
        } else if (need.gen === 'cover') {
            const N = T(), bg = N.background('city', { w: need.size[0], h: need.size[1], seed: seed });
            image = bg.flat || (bg.layers && bg.layers[bg.layers.length - 1]);
            for (let x = 0; x < image.w; x++) for (let y = Math.round(image.h * .66); y < image.h; y++) { const i = (y * image.w + x) * 4; image.data[i] = Math.round(image.data[i] * .4); image.data[i + 1] = Math.round(image.data[i + 1] * .4); image.data[i + 2] = Math.round(image.data[i + 2] * .45); }
            rect(image, 0, 0, image.w, 3, [20, 20, 28]); rect(image, 0, image.h - 3, image.w, 3, [20, 20, 28]);
        } else image = icon(o.text || need.prompt, need.size, seed);
        return { need: need, image: image, plan: plan };
    };
    A.kit = (text, o = {}) => {
        const needs = o.needs ? o.needs.map(A.need) : A.suggest(text, o.count || 6), seed = o.seed || 7, out = [];
        needs.forEach((n, i) => { const made = A.make(n.id, { text: (o.subject ? o.subject + ' ' : '') + String(text || ''), seed: seed + i * 13 }); out.push(made); });
        return out;
    };
    /* drop made images into the slots that take pictures; enc(image) must turn one into a data URL */
    A.apply = (P, items, enc) => {
        if (!P) throw new Error('no project');
        const out = [];
        P.level3d = P.level3d || { half: 40, spawn: { x: 0, z: -30 }, yaw: 180, objs: [] };
        const L = P.level3d, F = FAC(), url = img => enc ? enc(img) : null;
        if (!url) throw new Error('apply needs a way to encode images');
        const safe = s => String(s || 'Art').replace(/\s+/g, ' ').trim().slice(0, 24) || 'Art';
        for (const it of items || []) {
            if (!it || !it.image) continue;
            const slot = it.need.slot;
            if (slot === 'facade') { L.facades = L.facades || {}; const k = F.freeKey(L.facades); L.facades[k] = { name: safe(it.plan && it.plan.pattern ? it.need.name + ' ' + it.plan.pattern : it.need.name), src: url(it.image) }; out.push({ slot: 'facade', key: k, label: 'wall look' }); }
            else if (slot === 'poster') { L.posters = L.posters || {}; let i = 1; while (L.posters['posters_' + i]) i++; const k = 'posters_' + i; L.posters[k] = { name: safe('Poster'), src: url(it.image) }; out.push({ slot: 'poster', key: k, label: 'poster' }); }
            else if (slot === 'cloth') { L.cloth = L.cloth || {}; let i = 1; while (L.cloth['cloth_' + i]) i++; const k = 'cloth_' + i; L.cloth[k] = { name: safe('Clothing'), src: url(it.image) }; out.push({ slot: 'cloth', key: k, label: 'clothing picture' }); }
            else if (slot === 'sky') { P.assets = P.assets || {}; P.assets.sky = url(it.image); out.push({ slot: 'sky', label: 'sky' }); }
            else if (slot === 'land') { P.assets = P.assets || {}; P.assets.land = url(it.image); out.push({ slot: 'land', label: 'land texture' }); }
        }
        return out;
    };
    if (typeof module !== 'undefined') module.exports = A; else root.NRArt = A;
})(typeof window !== 'undefined' ? window : globalThis);
