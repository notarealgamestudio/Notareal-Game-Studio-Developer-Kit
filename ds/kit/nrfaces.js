/* NOTAREAL Dev Kit: the face tools, for every 3D game.
 *
 * The studio has made create-a-wrestler faces since the ICW and Tony Soprano games: a photo becomes a square face wrap
 * with the eyes where a head texture expects them, and a character's own numbers draw a generated face. Those tools used
 * to live in the Characters / Cast tabs, so only the games whose cast they fed could reach them. This module is the same
 * face, described once, for every 3D engine: the look a face is drawn from, the picture in the project's own console
 * technique, the photo wrap reduced to a console's face size, and an adapter that lets each game's tab edit the faces of
 * its own people.
 *
 *   NRFaces.look(data, art)            -> the look a face is drawn from (indices or colours, whichever the game stores)
 *   NRFaces.portrait(data, art, con)   -> { src, w, h, im, look }  a generated face in that console's technique
 *   NRFaces.fromWrap(wrap, con)        -> { src, w, h, im }        a photo wrap at that console's face size
 *   NRFaces.menuPicture(im, o)         -> { src, w, h, im }        the 46x46 menu picture: the engine's own crop of a face wrap
 *   NRFaces.headImage(im, o)           -> { w, h, data }           the face picture wrapped round the DS head, as the engine maps it
 *   NRFaces.alignWrap(im, o)           -> { w:64, h:64, data }     the same pan/zoom baked into the picture
 *   NRFaces.photoPairs(names, files)   -> which photo goes to which person (a whole roster in one go)
 *   NRFaces.artPack(files)             -> a pack's portraits and face skins, sorted by the folder they are in
 *   NRFaces.rgb555B64(im, size)        -> base64 of a 64x64 RGB555 wrap (the wrestling FACE section)
 *   NRFaces.presets()                  -> named looks a non-coder can start from
 *   NRFaces.levelTargets(P)            -> the hero and every person of P.level3d, as editable faces
 *   NRFaces.castTargets(P, game, o)    -> the shared cast (wrestlers, the skater), as editable faces
 */
(function (root) {
'use strict';
const F = {};
const ART = () => (typeof root.NRArtStyle !== 'undefined' ? root.NRArtStyle : (typeof require === 'function' ? require('./nrartstyle.js') : null));
const KIT = () => (typeof root.NRKit !== 'undefined' ? root.NRKit : (typeof require === 'function' ? require('./nrkit.js') : null));
const idx = v => (typeof v === 'number' && isFinite(v)) ? (v | 0) : undefined;
const rgb = c => Array.isArray(c) && c.length >= 3 ? [c[0] | 0, c[1] | 0, c[2] | 0] : undefined;

/* The look a face is drawn from. A game stores whatever it has: the wrestling games store 0-7 indices, the store and
 * the skater store colours, and the editor's own controls store an `art` override next to the character. All three end
 * here as the one look object kit/nrartstyle.js draws. */
F.look = (data, art) => {
    const A = ART(); data = data || {};
    art = Object.assign({}, data.art || {}, art || {});
    const c = A.characterLook('pc', {
        name: data.name || data.n || '', sex: data.sex,
        skin: Array.isArray(data.skin) ? undefined : idx(data.skin),
        hairc: idx(data.hairc),
        hair: idx(typeof data.hair === 'number' ? data.hair : data.hairStyle),
        beard: idx(data.beard), eyes: idx(data.eyes), paint: idx(data.paint), heel: data.heel,
        skinColor: rgb(data.skin) || rgb(data.skinColor),
        hairColor: rgb(data.hair) || rgb(data.hairColor),
        eyeColor: rgb(data.eye) || rgb(data.eyeColor),
        cloth: rgb(data.shirt) || rgb(data.cloth), accent: rgb(data.accent), boot: rgb(data.shoes) || rgb(data.boot)
    });
    if (typeof data.hairStyle === 'string') c.hairStyle = Math.max(0, A.hairStyles().indexOf(data.hairStyle));
    if (art.hairStyle != null) c.hairStyle = typeof art.hairStyle === 'string' ? Math.max(0, A.hairStyles().indexOf(art.hairStyle)) : (art.hairStyle | 0);
    ['beard', 'eyes', 'paint', 'heel', 'scar'].forEach(k => { if (art[k] != null) c[k] = art[k]; });
    ['skin', 'hair', 'eye', 'accent', 'cloth', 'boot'].forEach(k => { if (rgb(art[k])) c[k] = rgb(art[k]); });
    return c;
};

/* the generated face, drawn in the console the project exports to (or another one, to look at it) */
F.portrait = (data, art, con) => {
    const A = ART(), look = F.look(data, art), im = A.faceWrap(con || 'ds', look);
    return { src: A.dataURL(im), w: im.w, h: im.h, im: im, look: look, con: con || 'ds' };
};

/* a photo wrap (NRFace.makeWrap output) at the console's face size, as a picture the project can keep */
F.fromWrap = (wrap, con) => {
    const A = ART(), sz = A.spec(con || 'ds').character.face, im = KIT().resize(F.square(wrap), sz[0], sz[1]);
    return { src: A.dataURL(im), w: sz[0], h: sz[1], im: im };
};

/* the middle square of a picture: a 128x160 promo portrait becomes a 128x128 one instead of being stretched thin.
 * A picture that is already square comes back untouched. */
F.square = im => {
    if (!im || im.w === im.h) return im;
    const s = Math.min(im.w, im.h);
    return KIT().crop(im, (im.w - s) >> 1, (im.h - s) >> 1, s, s);
};

/* The menu picture: the roster grid, the select screen and the match HUD show one picture per wrestler. The DS engine
 * crops it out of the 64x64 head texture (x 17..47 of 64, y 11..57, blown up to 46x46 - ui.c face_to_portrait), so that
 * crop is the default. This makes the same crop as a picture of its own, so a project can keep, replace or redraw it
 * without changing the face painted on the model (kit/nrkit.js writes it as the PORT section). */
F.MENU = [46, 46];
F.menuPicture = (im, o) => {
    o = o || {};
    const K = KIT(), A = ART(), w = F.MENU[0], h = F.MENU[1];
    /* a picture made as a menu picture (a promo shot framed head to chest) fills the square: the engine's head crop is
       for a face skin, and would zoom a portrait in on its own nose */
    if (o.whole) { const s = K.resize(F.square(im), w, h); return { src: A.dataURL(s), w: w, h: h, im: s }; }
    const base = K.resize(im, 64, 64);
    const out = { w: w, h: h, data: new Uint8ClampedArray(w * h * 4) };
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
        const sx = 17 + Math.min(29, Math.floor(x * 30 / w)), sy = 11 + y, i = (sy * 64 + sx) * 4, o = (y * w + x) * 4;
        out.data[o] = base.data[i]; out.data[o + 1] = base.data[i + 1]; out.data[o + 2] = base.data[i + 2]; out.data[o + 3] = 255;
    }
    return { src: A.dataURL(out), w: w, h: h, im: out };
};

/* A tile sampled the way the DS samples a face texture: wrap in both directions, nearest texel (the engine uploads these
 * as paletted 64x64 textures with GL_TEXTURE_WRAP_S | GL_TEXTURE_WRAP_T). */
const texel = (im, u, v) => {
    const w = im.w, h = im.h;
    const sx = (((Math.floor(u * w)) % w) + w) % w, sy = (((Math.floor(v * h)) % h) + h) % h;
    return (sy * w + sx) * 4;
};

/* THE HEAD, the way engine/wrestling/source/wrestler.c draws it: an ellipsoid lathe (H 0.27, RX 0.094, RZ 0.106, the jaw
 * narrowing below y 0.07) with the face picture wrapped round it cylindrically - u is the angle right round the head, v is
 * the height, and the picture's top edge is the crown. The studio's Test Play draws a face as a flat decal on the front of
 * the head, so a 64x64 tile from an art pack can look right there and still land its eyes in the wrong place on the DS:
 * this is the mapping the cartridge actually uses, which is what "does it match the model's UV map" means.
 *   NRFaces.headImage(im, { size, yaw, zoom, panX, panY, scale }) -> { w, h, data } RGBA
 * zoom/panX/panY are the same nudge alignWrap() bakes in (fractions of the picture, wrapping). */
F.headImage = (im, o) => {
    o = o || {};
    const S = Math.max(64, o.size || 160), H = 0.27, RX = 0.094, RZ = 0.106;
    const SEG = 24, RING = 14, yaw = o.yaw == null ? 0.34 : o.yaw, zoom = o.zoom || 1, px = o.panX || 0, py = o.panY || 0;
    const ps = (o.scale || S * 0.82) / H, cx = S / 2, cy = S / 2;
    const cyaw = Math.cos(yaw), syaw = Math.sin(yaw);
    const jaw = y => { let t = (y - 0.135) / 0.140, k = Math.sqrt(Math.max(0, 1 - t * t)); if (y < 0.07) k *= 0.78 + y * 3.1; return k; };
    const out = { w: S, h: S, data: new Uint8ClampedArray(S * S * 4) };
    const bg = o.bg || [16, 14, 22];
    for (let q = 0; q < S * S; q++) { out.data[q * 4] = bg[0]; out.data[q * 4 + 1] = bg[1]; out.data[q * 4 + 2] = bg[2]; out.data[q * 4 + 3] = 255; }
    const zb = new Float32Array(S * S).fill(-1e9), V = [];
    for (let j = 0; j <= RING; j++) {
        const y = H * j / RING, k = j === RING ? 0.18 : jaw(y), row = [];
        for (let i = 0; i <= SEG; i++) {
            const a = -Math.PI + 2 * Math.PI * i / SEG, sa = Math.sin(a), ca = Math.cos(a);
            const x = sa * RX * k, z = ca * RZ * k;
            const x2 = x * cyaw + z * syaw, z2 = z * cyaw - x * syaw;
            let nx = sa / RX, ny = (y - 0.135) * 3, nz = ca / RZ; const nl = Math.sqrt(nx * nx + ny * ny + nz * nz) || 1; nx /= nl; ny /= nl; nz /= nl;
            row.push({ x: cx + x2 * ps, y: cy - (y - H / 2) * ps, z: z2, u: i / SEG, v: 1 - y / H,
                n: nx * cyaw + nz * syaw });
        }
        V.push(row);
    }
    const L = [0.34, 0.30, 0.89], ll = Math.hypot(L[0], L[1], L[2]);
    const tri = (p, q, r, ny0) => {
        const minx = Math.max(0, Math.floor(Math.min(p.x, q.x, r.x))), maxx = Math.min(S - 1, Math.ceil(Math.max(p.x, q.x, r.x)));
        const miny = Math.max(0, Math.floor(Math.min(p.y, q.y, r.y))), maxy = Math.min(S - 1, Math.ceil(Math.max(p.y, q.y, r.y)));
        const d = (q.y - r.y) * (p.x - r.x) + (r.x - q.x) * (p.y - r.y); if (Math.abs(d) < 1e-9) return;
        for (let y = miny; y <= maxy; y++) for (let x = minx; x <= maxx; x++) {
            const sx = x + 0.5, sy = y + 0.5;
            const w0 = ((q.y - r.y) * (sx - r.x) + (r.x - q.x) * (sy - r.y)) / d;
            const w1 = ((r.y - p.y) * (sx - r.x) + (p.x - r.x) * (sy - r.y)) / d, w2 = 1 - w0 - w1;
            if (w0 < -1e-6 || w1 < -1e-6 || w2 < -1e-6) continue;
            const z = p.z * w0 + q.z * w1 + r.z * w2, s = y * S + x;
            if (z <= zb[s]) continue;
            zb[s] = z;
            const i = texel(im, (p.u * w0 + q.u * w1 + r.u * w2) * zoom + px, (p.v * w0 + q.v * w1 + r.v * w2) * zoom + py);
            const dot = Math.max(0, (p.n * w0 + q.n * w1 + r.n * w2) * L[0] + ny0 * L[1] + L[2] * 0.35) / ll;
            const sh = 0.58 + 0.42 * dot, o4 = s * 4;
            out.data[o4] = im.data[i] * sh; out.data[o4 + 1] = im.data[i + 1] * sh; out.data[o4 + 2] = im.data[i + 2] * sh; out.data[o4 + 3] = 255;
        }
    };
    for (let j = 0; j < RING; j++) for (let i = 0; i < SEG; i++) {
        const p = V[j][i], q = V[j][i + 1], r = V[j + 1][i], t = V[j + 1][i + 1], ny = V[j][i].n;
        tri(p, q, r, ny); tri(q, t, r, ny);
    }
    return out;
};

/* The nudge, baked: the same pan (fractions of the picture) and zoom, sampled with wrap, into a fresh 64x64 picture. The
 * engine's head mapping is a plain function of u and v, so warping the picture is exactly what moving its UVs would do -
 * the ROM and the FACE section keep the same 8196-byte record. */
F.alignWrap = (im, o) => {
    o = o || {};
    const s = KIT().resize(im, 64, 64), w = 64, h = 64, zoom = o.zoom || 1, px = o.panX || 0, py = o.panY || 0;
    const out = { w: w, h: h, data: new Uint8ClampedArray(w * h * 4) };
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
        const i = texel(s, (x + 0.5) / w * zoom + px, (y + 0.5) / h * zoom + py), d = (y * w + x) * 4;
        out.data[d] = s.data[i]; out.data[d + 1] = s.data[i + 1]; out.data[d + 2] = s.data[i + 2]; out.data[d + 3] = 255;
    }
    return out;
};

/* Pair a folder of photos with the people they belong to, so a whole roster can be given pictures in one go: a file
 * whose name holds the person's name wins, and the photos nobody claimed fill whoever is left in roster order.
 *   NRFaces.photoPairs(['Hero','Rival'], ['rival.png','hero face.jpg']) -> [{ i: 0, f: 1 }, { i: 1, f: 0 }]
 * f is the photo's index in the list, or -1 when that person is left without one. */
const nameKey = s => String(s == null ? '' : s).toLowerCase().replace(/\.[a-z0-9]{1,5}$/, '').replace(/[^a-z0-9]+/g, ' ').trim();
F.photoPairs = (names, files) => {
    const fl = (files || []).map(nameKey), used = new Array(fl.length).fill(false);
    const out = (names || []).map((name, i) => {
        const k = nameKey(name);
        if (k.length < 2) return { i: i, f: -1 };
        for (let j = 0; j < fl.length; j++) {
            if (used[j] || fl[j].length < 2) continue;
            if (fl[j].indexOf(k) >= 0 || k.indexOf(fl[j]) >= 0) { used[j] = true; return { i: i, f: j }; }
        }
        return { i: i, f: -1 };
    });
    let next = 0;
    out.forEach(p => {
        if (p.f >= 0) return;
        while (next < fl.length && used[next]) next++;
        if (next < fl.length) { used[next] = true; p.f = next; }
    });
    return out;
};

/* An art pack: the layout a character art pack comes in - one folder of menu pictures and one of face skins, one file
 * each per character, named after them:
 *     portraits/Steve.png      128x160, the player-menu picture (roster grid, select screen, match HUD)
 *     face_skins/Steve.png     64x64, the picture painted on the model's head
 * A folder called portraits / menus / select / promo / shot holds menu pictures; faces / heads / skins / wrap holds face
 * skins. Files that sit in no such folder come back in `loose`; when the pack has neither folder (one flat folder of
 * photos) it comes back `flat` and every photo is offered as a face skin.
 *   NRFaces.packFolder('art/face_skins/Steve.png') -> 'face'
 *   NRFaces.artPack(['portraits/Steve.png','face_skins/Steve.png']) -> { shots: [...], faces: [...], loose: [], flat: false }
 * Each entry is { i, name, path }, where i is the file's index in the list the caller passed (its File list). */
const SHOT_DIR = /(portrait|menu|select|promo|shot)/, FACE_DIR = /(face|head|skin|wrap)/;
F.packFolder = path => {
    const segs = String(path == null ? '' : path).replace(/\\/g, '/').split('/').filter(Boolean).slice(0, -1);
    let kind = '';
    segs.forEach(s => {
        if (kind) return;
        const k = nameKey(s);
        if (SHOT_DIR.test(k)) kind = 'shot'; else if (FACE_DIR.test(k)) kind = 'face';
    });
    return kind;
};
F.artPack = files => {
    const out = { shots: [], faces: [], loose: [], flat: false };
    (files || []).forEach((p, i) => {
        const name = String(p == null ? '' : p).replace(/\\/g, '/').split('/').pop(), kind = F.packFolder(p);
        const e = { i: i, name: name, path: p };
        if (kind === 'shot') out.shots.push(e); else if (kind === 'face') out.faces.push(e); else out.loose.push(e);
    });
    if (!out.shots.length && !out.faces.length) { out.flat = true; out.faces = out.loose.slice(); out.loose = []; }
    return out;
};

/* a 64x64 RGB555 wrap, base64: exactly what kit/nrkit.js writes into the wrestling FACE section and the N64 faces read */
F.rgb555B64 = (im, size) => {
    const s = size || 64, r = KIT().resize(im, s, s), u = new Uint8Array(s * s * 2);
    for (let q = 0; q < s * s; q++) {
        const i = q * 4, v = ((r.data[i] >> 3) & 31) | (((r.data[i + 1] >> 3) & 31) << 5) | (((r.data[i + 2] >> 3) & 31) << 10) | 0x8000;
        u[q * 2] = v & 255; u[q * 2 + 1] = (v >> 8) & 255;
    }
    if (typeof Buffer !== 'undefined') return Buffer.from(u).toString('base64');
    let s2 = ''; for (let q = 0; q < u.length; q++) s2 += String.fromCharCode(u[q]);
    return (root.btoa || btoa)(s2);
};

/* named faces for the picker: a whole look in one click, then the controls refine it */
F.presets = () => ([
    { id: 'everyman', name: 'The everyman', art: { hairStyle: 0, beard: 0, eyes: 0, paint: 0, scar: false, heel: false } },
    { id: 'veteran', name: 'Ring veteran', art: { hairStyle: 7, beard: 1, eyes: 2, paint: 0, scar: true, heel: false } },
    { id: 'heel', name: 'The heel', art: { hairStyle: 1, beard: 2, eyes: 2, paint: 0, scar: false, heel: true } },
    { id: 'warrior', name: 'Warrior paint', art: { hairStyle: 5, beard: 3, eyes: 2, paint: 1, scar: false, heel: false, accent: [200, 40, 40] } },
    { id: 'slick', name: 'Slick', art: { hairStyle: 1, beard: 0, eyes: 1, paint: 0, scar: false, heel: false } },
    { id: 'kid', name: 'Youngster', art: { hairStyle: 3, beard: 0, eyes: 1, paint: 0, scar: false, heel: false } },
    { id: 'oldtimer', name: 'Old timer', art: { hairStyle: 4, beard: 2, eyes: 3, paint: 0, scar: false, heel: false, hair: [190, 190, 190] } },
    { id: 'masked', name: 'Painted mask', art: { hairStyle: 4, beard: 0, eyes: 1, paint: 2, scar: false, heel: false, accent: [40, 90, 200] } }
]);

/* A person (or the hero) of a 3D level: the face picture lives in level.faces and the person points at it with faceKey,
 * which is exactly what kit/nrcloth.js and the in-editor 3D game already draw. */
F.levelTarget = (L, data, id, name) => ({
    id: id, name: name, kind: 'level', data: data, textures: true,
    art: () => (data.art = data.art || {}),
    face: () => { const f = data.faceKey && L.faces && L.faces[data.faceKey]; return f ? f.src : null; },
    faceOff: () => !!data.faceOff,
    setFace: rec => {
        L.faces = L.faces || {};
        const key = 'face_' + String(id).replace(/[^a-z0-9_]/gi, '_');
        L.faces[key] = { name: name || key, src: rec.src, w: rec.w, h: rec.h };
        data.faceKey = key; delete data.faceOff;
        return key;
    },
    clearFace: () => { delete data.faceKey; data.faceOff = true; }
});

F.levelTargets = P => {
    const L = P && P.level3d, out = [];
    if (!L) return out;
    if (P.arcade) {
        const cfg = P.arcade.cfg = P.arcade.cfg || {}, hero = cfg.heroLook = cfg.heroLook || { body: 'average', outfit: 'tshirt' };
        out.push(F.levelTarget(L, hero, 'hero', 'Hero (you)'));
    }
    (L.objs || []).forEach((o, i) => { if (o && o.t === 'npc') out.push(F.levelTarget(L, o, 'npc' + (i + 1), o.name || ('Person ' + (i + 1)))); });
    return out;
};

/* A shared cast character: the wrestling roster and the skater. The wrestling games paint the 64x64 wrap on the head
 * (kit/nrkit.js FACE section, N64 look.faceTex), so the target keeps both the picture and the numbers. */
F.castTargets = (P, game, o) => {
    o = o || {};
    const list = (typeof root.NRKit !== 'undefined' ? root.NRKit : (typeof require === 'function' ? require('./nrkit.js') : null)).castFor(P || {}, game);
    return list.map((c, i) => F.castTarget(c, { id: 'cast' + i, textures: o.textures, sync: o.sync }));
};

F.castTarget = (c, o) => {
    o = o || {};
    const t = {
        id: o.id || ('cast:' + (c.name || 'x')), name: c.name || 'Wrestler', kind: 'cast', data: c,
        textures: o.textures !== false,
        art: () => (c.art = c.art || {}),
        face: () => c.faceSrc || null,
        faceOff: () => !!c.faceOff,
        setFace: rec => {
            c.faceSrc = rec.src;
            if (rec.im) { try { c.faceWrap = { b64: F.rgb555B64(rec.im, 64), w: 64 }; } catch (e) { } }
            delete c.faceOff;
            if (o.sync) o.sync(c, rec.look || F.look(c, c.art), rec);
            return c.faceSrc;
        },
        clearFace: () => { delete c.faceWrap; delete c.faceSrc; c.faceOff = true; },
        /* the menu picture (roster grid, select screen, match HUD): its own image, not the face painted on the head */
        menuPicture: true,
        shot: () => c.portraitSrc || null,
        shotOff: () => !!c.portraitOff,
        setShot: rec => {
            c.portraitSrc = rec.src;
            if (rec.im) { try { c.portraitWrap = { b64: F.rgb555B64(rec.im, F.MENU[0]), w: F.MENU[0] }; } catch (e) { } }
            delete c.portraitOff;
            return c.portraitSrc;
        },
        clearShot: () => { delete c.portraitWrap; delete c.portraitSrc; c.portraitOff = true; }
    };
    return t;
};

if (typeof module !== 'undefined') module.exports = F; else root.NRFaces = F;
})(typeof self !== 'undefined' ? self : this);
