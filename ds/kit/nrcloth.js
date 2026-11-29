/* nrcloth.js - clothing and bodies for the 3D characters, and the pictures you upload for them.
 *
 * A character style (what `nranim.js` draws) can wear one of five outfits and one of seven bodies. A clothing picture
 * you upload becomes a small texture that is drawn over the chest, and its top and bottom halves also set the shirt and
 * trouser colours, so the character reads as wearing that picture from every angle. A face picture becomes a face wrap
 * that is drawn on the front of the head instead of the generated face.
 *
 *   NRCloth.KINDS                   -> [{id,name,about,sleeves,skirt,legs}]
 *   NRCloth.BODIES                  -> [{id,name,about,height,bulk,chest,waist,hips,shoulders}]
 *   NRCloth.DETAIL                  -> how much detail each console's graphics allow
 *   NRCloth.kind(id) / body(id)     -> one entry, falling back to the first
 *   NRCloth.fromImage(img, o)       -> {w,h,data,colours:{shirt,pants,skirt}}   clothing picture -> texture
 *   NRCloth.faceFromImage(img, o)   -> {w,h,data}                               face photo -> face wrap
 *   NRCloth.style(base, o)          -> a style with body, outfit, clothTex and faceTex applied
 */
(function (root) {
    'use strict';
    const C = {};
    const clamp = (v, a, b) => v < a ? a : v > b ? b : v;
    C.KINDS = [
        { id: 'tshirt', name: 'T-shirt', about: 'Covers the chest and shoulders with short sleeves; arms from the elbow down are bare.', sleeves: 'short', legs: false, skirt: false },
        { id: 'shirt', name: 'Shirt', about: 'Buttoned shirt: long sleeves and a collar.', sleeves: 'long', legs: false, skirt: false },
        { id: 'top', name: 'Top', about: 'Sleeveless top: the arms and shoulders stay bare.', sleeves: 'none', legs: false, skirt: false },
        { id: 'dress', name: 'Dress', about: 'A bodice and a skirt that falls to the knee.', sleeves: 'short', legs: false, skirt: true },
        { id: 'suit', name: 'Full body suit', about: 'Covers the whole body: chest, arms and legs in one colour or picture.', sleeves: 'long', legs: true, skirt: false }
    ];
    C.KIND_IDS = C.KINDS.map(k => k.id);
    /* proportions are multipliers on the measured skeleton in nranim.js; the same numbers every console's 3D engine draws */
    C.BODIES = [
        { id: 'average', name: 'Average', about: 'Balanced build, about seven heads tall.', height: 1, bulk: 1, chest: 1, waist: 1, hips: 1, shoulders: 1 },
        { id: 'slim', name: 'Slim', about: 'Narrow shoulders and waist.', height: 1, bulk: .86, chest: .93, waist: .88, hips: .95, shoulders: .93 },
        { id: 'athletic', name: 'Athletic', about: 'Broad shoulders, narrow waist, strong legs.', height: 1.04, bulk: 1.1, chest: 1.07, waist: .93, hips: .96, shoulders: 1.12 },
        { id: 'curvy', name: 'Curvy', about: 'Narrow waist with wider hips and chest.', height: .98, bulk: .98, chest: 1.09, waist: .92, hips: 1.16, shoulders: .95 },
        { id: 'heavy', name: 'Heavy', about: 'A big, solid build.', height: 1, bulk: 1.3, chest: 1.14, waist: 1.18, hips: 1.12, shoulders: 1.05 },
        { id: 'tall', name: 'Tall', about: 'Taller than the rest, with long legs.', height: 1.1, bulk: .98, chest: 1, waist: 1, hips: 1, shoulders: 1 },
        { id: 'short', name: 'Short', about: 'Shorter and stockier.', height: .86, bulk: 1.02, chest: 1, waist: 1, hips: 1, shoulders: 1.04 }
    ];
    C.BODY_IDS = C.BODIES.map(b => b.id);
    /* what each console's graphics can manage. The in-editor 3D game (PC) draws all of it; the prebuilt console ROMs
       use the same numbers but at their own polygon and texture sizes, so the picture becomes colours there. */
    C.DETAIL = {
        pc: { name: 'PC / in-editor 3D', note: 'Full detail: textured clothing and face wraps at 64x64, seven body presets.', textures: true, body: true },
        n64: { name: 'Nintendo 64', note: 'Low-poly: the body presets apply; clothing and face pictures reduce to their main colours in the ROM.', textures: false, body: true },
        psx: { name: 'PlayStation', note: 'Low-poly: body presets apply; clothing and face pictures reduce to colours in the ROM.', textures: false, body: true },
        ds: { name: 'Nintendo DS', note: 'Low-poly: body presets apply; the DS wrestling engine already paints a 64x64 face wrap on the head.', textures: false, body: true },
        snes: { name: 'Super Nintendo', note: 'No 3D characters on this console.', textures: false, body: false },
        gb: { name: 'Game Boy / Color', note: 'No 3D characters on this console.', textures: false, body: false }
    };
    C.kind = id => C.KINDS.find(k => k.id === id) || C.KINDS[0];
    C.body = id => C.BODIES.find(b => b.id === id) || C.BODIES[0];
    C.detail = id => C.DETAIL[id] || C.DETAIL.pc;

    const buf = (w, h) => ({ w: w, h: h, data: new Uint8ClampedArray(w * h * 4) });
    const px = (d, i) => [d[i], d[i + 1], d[i + 2], d[i + 3] == null ? 255 : d[i + 3]];
    /* an uploaded picture -> a square texture plus the two colours a flat-shaded console can use instead */
    C.fromImage = (img, o = {}) => {
        const S = o.size || 64, out = buf(S, S), d = img && (img.data || img.pixels), iw = img && img.w, ih = img && img.h;
        if (!d || !iw || !ih) return null;
        for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) {
            const x0 = Math.floor(x * iw / S), x1 = Math.max(x0 + 1, Math.floor((x + 1) * iw / S)), y0 = Math.floor(y * ih / S), y1 = Math.max(y0 + 1, Math.floor((y + 1) * ih / S));
            let r = 0, g = 0, b = 0, a = 0, n = 0;
            for (let yy = y0; yy < y1; yy++) for (let xx = x0; xx < x1; xx++) {
                const i = (yy * iw + xx) * 4, q = px(d, i), al = q[3] / 255;
                r += q[0] * al + 150 * (1 - al); g += q[1] * al + 150 * (1 - al); b += q[2] * al + 150 * (1 - al); a += q[3]; n++;
            }
            const j = (y * S + x) * 4; out.data[j] = r / n; out.data[j + 1] = g / n; out.data[j + 2] = b / n; out.data[j + 3] = 255;
        }
        /* the top half of the picture is the shirt colour, the bottom half the trousers / skirt colour */
        const band = (y0, y1) => {
            let r = 0, g = 0, b = 0, n = 0;
            for (let y = y0; y < y1; y++) for (let x = 0; x < S; x++) { const j = (y * S + x) * 4; r += out.data[j]; g += out.data[j + 1]; b += out.data[j + 2]; n++; }
            return n ? [Math.round(r / n), Math.round(g / n), Math.round(b / n)] : [180, 180, 190];
        };
        const top = band(0, Math.floor(S * .55)), bottom = band(Math.floor(S * .55), S);
        return { w: S, h: S, data: Array.from(out.data), colours: { shirt: top, pants: bottom, skirt: bottom } };
    };
    /* a face photo -> the square wrap drawn on the front of the head (centre square, so a portrait lines up) */
    C.faceFromImage = (img, o = {}) => {
        const S = o.size || 64, d = img && (img.data || img.pixels), iw = img && img.w, ih = img && img.h;
        if (!d || !iw || !ih) return null;
        const side = Math.min(iw, ih), sx0 = Math.floor((iw - side) * .5), sy0 = Math.floor((ih - side) * .35), out = buf(S, S);
        for (let y = 0; y < S; y++) for (let x = 0; x < S; x++) {
            const fx = sx0 + Math.min(side - 1, Math.floor((x + .5) * side / S)), fy = sy0 + Math.min(side - 1, Math.floor((y + .5) * side / S));
            const j = (fy * iw + fx) * 4, q = px(d, j), k = (y * S + x) * 4, al = q[3] / 255;
            out.data[k] = q[0] * al + 210 * (1 - al); out.data[k + 1] = q[1] * al + 190 * (1 - al); out.data[k + 2] = q[2] * al + 170 * (1 - al); out.data[k + 3] = 255;
        }
        return { w: S, h: S, data: Array.from(out.data) };
    };
    /* apply a body, an outfit and the uploaded textures to a character style */
    C.style = (base, o = {}) => {
        const st = Object.assign({}, base || {});
        /* the body preset: only when one is asked for, so a style that already has its numbers is left alone */
        if (o.body || st.bodyPreset) {
            const B = C.body(o.body || st.bodyPreset), h0 = st.baseHeight != null ? st.baseHeight : (st.height || 1), b0 = st.baseBulk != null ? st.baseBulk : (st.bulk || 1);
            st.bodyPreset = B.id; st.baseHeight = h0; st.baseBulk = b0;
            st.height = h0 * (B.height || 1); st.bulk = b0 * (B.bulk || 1);
            st.chest = B.chest; st.waist = B.waist; st.hips = B.hips; st.shoulders = B.shoulders;
        }
        /* the outfit decides the cut; the uploaded picture decides the colours when there is one */
        if (o.outfit || st.outfit || o.clothTex) {
            const K = C.kind(o.outfit || st.outfit || (st.skirt ? 'dress' : 'tshirt')), tex = o.clothTex || st.clothTex || null, col = tex && tex.colours;
            st.outfit = K.id;
            const shirt = o.colour || (col && col.shirt) || st.shirt, lower = (col && col.pants) || st.pants;
            if (K.legs) { st.shirt = shirt; st.pants = o.colour || shirt; }
            else if (K.skirt) { st.shirt = shirt; st.skirt = col ? col.skirt : (o.colour || st.skirt || st.pants || shirt); st.pants = lower; }
            else { st.shirt = shirt; st.pants = lower; if (st.skirt) delete st.skirt; }
            st.sleeveLong = K.sleeves === 'long'; st.sleeveNone = K.sleeves === 'none';
        }
        st.clothTex = o.clothTex || st.clothTex || null;
        if (o.faceTex) st.faceTex = o.faceTex;
        return st;
    };
    if (typeof module !== 'undefined') module.exports = C; else root.NRCloth = C;
})(typeof window !== 'undefined' ? window : globalThis);
