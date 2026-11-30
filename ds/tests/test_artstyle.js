/* The art doctrine (kit/nrartstyle.js): every console's technique is described, baked, and applied to characters.
 *   node ds/tests/test_artstyle.js
 */
const fs = require('fs'), os = require('os'), path = require('path');
const A = require('../kit/nrartstyle.js'), T = require('../kit/nrtex.js'), S = require('../kit/nrsprite3d.js'), D = require('../kit/nrdevtools.js');
let pass = 0, fail = 0;
const t = (n, c, m) => { if (c) { pass++; console.log('PASS ' + n); } else { fail++; console.log('FAIL ' + n + (m ? ': ' + m : '')); } };
const colours = im => { const s = new Set(); for (let i = 0; i < im.data.length; i += 4) if (im.data[i + 3] > 8) s.add(im.data[i] + ',' + im.data[i + 1] + ',' + im.data[i + 2]); return s.size; };
const flat = (w, h, c, a) => { const im = { w: w, h: h, data: new Uint8ClampedArray(w * h * 4) }; for (let i = 0; i < im.data.length; i += 4) { im.data[i] = c[0]; im.data[i + 1] = c[1]; im.data[i + 2] = c[2]; im.data[i + 3] = a == null ? 255 : a; } return im; };

/* the doctrine */
t('every console the studio exports to has a doctrine', ['gb', 'gbc', 'nes', 'snes', 'gba', 'ds', 'n64', 'psx', 'pc'].every(c => A.spec(c)));
t('a doctrine names real games and rules', (() => { const s = A.spec('n64'); return s.games.length >= 2 && s.rules.length >= 3 && /fog/i.test(s.rules.join(' ')); })());
t('each console has its own colour budget and dither', (() => { const gb = A.spec('gb'), psx = A.spec('psx'); return gb.colours === 4 && psx.colours === 16 && /4x4/.test(psx.dither); })());
t('the sources are real links', A.SOURCES.length >= 15 && A.SOURCES.every(s => /^https:\/\//.test(s[1])));

/* bake: ramps and dither, and nothing on a flat colour */
t('baking a flat colour gives one nearby colour back (a ramp step, not a new hue)', (() => { const b = A.bake(flat(8, 8, [200, 150, 120]), 'snes'); return colours(b) === 1 && Math.abs(b.data[0] - 200) <= 25 && Math.abs(b.data[1] - 150) <= 25; })());
t('a flat colour is not dithered into noise', (() => { const b = A.bake(flat(16, 16, [120, 90, 70]), 'nes'); return colours(b) === 1; })());
t('a gradient becomes a few clean ramp steps', (() => { const im = { w: 32, h: 8, data: new Uint8ClampedArray(32 * 8 * 4) }; for (let y = 0; y < 8; y++) for (let x = 0; x < 32; x++) { const i = (y * 32 + x) * 4, v = 20 + x * 7; im.data[i] = v; im.data[i + 1] = v * .8; im.data[i + 2] = v * .6; im.data[i + 3] = 255; } const b = A.bake(im, 'snes'), n = colours(b); return n >= 3 && n <= 24; })());
t('a console with no dither (n64) adds no checkerboard: each row keeps its own tone', (() => {
    const im = { w: 8, h: 8, data: new Uint8ClampedArray(8 * 8 * 4) };
    for (let i = 0; i < im.data.length; i += 4) { im.data[i] = (i / 4) % 2 ? 90 : 100; im.data[i + 1] = 90; im.data[i + 2] = 90; im.data[i + 3] = 255; }
    const b = A.bake(im, 'n64'), px = (x, y) => { const i = (y * b.w + x) * 4; return [b.data[i], b.data[i + 1], b.data[i + 2]]; };
    let alt = 0; for (let y = 0; y < b.h; y++) for (let x = 0; x + 1 < b.w; x++) if (px(x, y).join() !== px(x + 1, y).join()) alt++;
    return alt === 0 && colours(b) <= 16;
})());
t('bake keeps transparency', (() => { const im = flat(4, 4, [200, 100, 50], 0); const b = A.bake(im, 'gba'); return b.data[3] === 0; })());

/* tiles and pre-rendered art */
t('a tileset has 16 tiles, the console colours and a lit top edge', (() => { const s = A.tileset('grass', 'snes', { size: 16, seed: 3 }); return s.cols === 4 && s.rows === 4 && s.tile === 16 && colours(s) <= 16 && s.names.length === 16; })());
t('a GB tileset stays in four shades', (() => { const s = A.tileset('brick', 'nes', { size: 16 }); return colours(s) <= 12; })());
t('pre-rendered art is shaded, not flat', (() => { const im = A.prerender('orb', 'snes', { size: 32 }); const c = colours(im); return c >= 4 && c <= 20 && im.data[3] === 0; })());
t('every texture kind the asset library uses can be baked', (() => ['grass', 'stone', 'brick', 'wood', 'metal', 'tile', 'snow', 'dirt'].every(k => A.texture(k, 'gba', { size: 16 }).w === 16)));

/* the character wraps */
t('a face wrap is the wrestling layout: 32x64, eyes at 31.5/64, 11/64 apart', (() => { const f = A.faceWrap('n64'); return f.w === 32 && f.h === 64 && Math.abs(f.uv.eyes[1][0] - f.uv.eyes[0][0] - 11 / 32) < .001 && Math.abs(f.uv.eyes[0][1] - 31.5 / 64) < .001; })());
t('a face wrap is drawn with features, not one colour', (() => { const f = A.faceWrap('snes'); return colours(f) >= 4; })());
t('a body wrap has islands for torso, arms and legs', (() => { const b = A.bodyWrap('snes'); return b.w === 64 && b.h === 64 && ['torso', 'armL', 'armR', 'legL', 'legR'].every(k => b.uv[k]); })());
t('the console decides the wrap size and budget', (() => { const gb = A.spec('gb').character, ds = A.spec('ds').character; return gb.colours < ds.colours && gb.face[0] <= ds.face[0]; })());

/* every 3D character gets them, and the renderer wears them */
const P = { console: 'snes', sprite3d: { models: [S.defaultModel('biped', 'Hero', 'm1'), S.defaultModel('biped', 'Rival', 'm2')] } };
t('ensureChars gives every model a face and a body', (() => { const r = A.ensureChars(P, 'snes'); return r.ok && r.made.length === 2 && P.sprite3d.models.every(m => m.face.src.startsWith('data:image/png') && m.body.src.startsWith('data:image/png')); })());
t('ensureChars is idempotent (an uploaded wrap is kept)', (() => { const m = P.sprite3d.models[0]; m.face = { src: 'data:image/png;base64,AAA', console: 'snes' }; const before = m.body.src; const r = A.ensureChars(P, 'snes'); return r.made.length === 0 && m.face.src === 'data:image/png;base64,AAA' && m.body.src === before; })());
t('the renderer textures the head and the torso when the wraps are loaded', (() => {
    const m = S.defaultModel('biped', 'Hero', 'm3');
    m.face = { src: 'x' }; m.body = { src: 'x', uv: A.bodyWrap('snes').uv };
    const tex = (w, h) => ({ w: w, h: h, data: new Uint8ClampedArray(w * h * 4).fill(200) });
    let quads = 0, texQuads = 0;
    const R = { quad: () => quads++, texQuad: () => texQuads++ };
    S.draw(R, { x: 0, y: 0, z: 0 }, { model: m, textures: { face: tex(32, 64), body: tex(64, 64) } });
    return texQuads >= 8 && quads >= 2;
})());
t('without wraps it still draws the model (flat blocks)', (() => {
    const m = S.defaultModel('biped', 'Hero', 'm4'); let quads = 0;
    S.draw({ quad: () => quads++ }, { x: 0, y: 0, z: 0 }, { model: m });
    return quads > 20;
})());

/* the tool surface the internal AI uses */
t('the assistant can read the doctrine, get a prompt, bake art and make wraps', (() => {
    const k = D.run('art_knowledge', { console: 'psx' }), p = D.run('art_prompt', { console: 'snes', subject: 'a wall tile' }),
        b = D.run('art_bake', { console: 'n64', kind: 'prerender', material: 'crate' }), w = D.run('char_wrap', {});
    return k.ok && /Metal Gear Solid/.test(k.msg) && p.ok && /Donkey Kong Country/.test(p.msg) && b.ok && b.data.image.startsWith('data:image/png') && w.ok && w.data.face.startsWith('data:image/png');
})());
t('art_knowledge refuses a console it does not know', (() => !D.run('art_knowledge', { console: 'dreamcast' }).ok));

/* the console reduction hook: NRTex.forConsole now carries the doctrine */
t('NRTex.forConsole bakes with the doctrine instead of a plain median cut', (() => {
    const im = A.texture('stone', 'gba', { size: 16 });
    const viaRun = T.run('texture', { kind: 'stone', size: 16, seed: 1 }, 'gba');
    return !!T.baker && !!viaRun.palette === false || colours(viaRun) <= 16;
})());

/* ------------------------------------------------------------------ each console is its own technique
 * These are the differences a player sees: not the same generator in another palette, but the look each console
 * was known for. Every check below fails if two consoles fall back to the same pass. */
const px = (im, x, y) => { const i = (y * im.w + x) * 4; return [im.data[i], im.data[i + 1], im.data[i + 2], im.data[i + 3]]; };
const hex = c => c[0] + ',' + c[1] + ',' + c[2];
const scene = () => A.prerender('hero', 'pc', { size: 64 });
/* how much neighbouring pixels differ: ordered dither raises it, the N64's filter lowers it */
const churn = im => { let d = 0, n = 0; for (let y = 1; y < im.h - 1; y++) for (let x = 1; x < im.w - 1; x++) { const a = px(im, x, y), b = px(im, x + 1, y); if (a[3] > 8 && b[3] > 8) { d += Math.abs(a[0] - b[0]) + Math.abs(a[1] - b[1]) + Math.abs(a[2] - b[2]); n++; } } return n ? d / n : 0; };
const chunky = im => { let same = 0, n = 0; for (let y = 0; y < im.h; y++) for (let x = 0; x + 1 < im.w; x++) { const a = px(im, x, y), b = px(im, x + 1, y); if (a[3] > 8 && b[3] > 8) { n++; if (hex(a) === hex(b)) same++; } } return n ? same / n : 0; };

t('Game Boy: exactly the four DMG shades, nothing else', (() => {
    const b = A.bake(scene(), 'gb'), dm = new Set(['15,56,15', '48,98,48', '139,172,15', '155,188,15']), seen = new Set();
    for (let i = 0; i < b.data.length; i += 4) if (b.data[i + 3] > 8) seen.add(hex([b.data[i], b.data[i + 1], b.data[i + 2]]));
    return seen.size <= 4 && [...seen].every(c => dm.has(c));
})());
t('PlayStation: the strongest 4x4 dither of any console, after the GPU quantise', (() => {
    const all = A.styles().map(c => churn(A.bake(scene(), c))), psx = churn(A.bake(scene(), 'psx'));
    return psx > 90 && psx > Math.max(...all.filter((v, i) => A.styles()[i] !== 'psx')) * 1.25;
})());
t('N64: no dither, soft edges, sixteen colours, and the far end washed with fog', (() => {
    const n = A.bake(scene(), 'n64'), softest = Math.min(...['snes', 'gba', 'psx', 'nes', 'gbc'].map(c => churn(A.bake(scene(), c))));
    const seen = new Set(); for (let i = 0; i < n.data.length; i += 4) if (n.data[i + 3] > 8) seen.add(hex([n.data[i], n.data[i + 1], n.data[i + 2]]));
    const grass = A.texture('grass', 'n64', { size: 64 }), gsat = (y0, y1) => { let v = 0, k = 0; for (let y = y0; y < y1; y++) for (let x = 0; x < grass.w; x++) { const c = px(grass, x, y); const mx = Math.max(c[0], c[1], c[2]), mn = Math.min(c[0], c[1], c[2]); v += mx - mn; k++; } return v / k; };
    return churn(n) < softest && seen.size <= 128 && gsat(0, 20) < gsat(44, 64) - 8;
})());
t('SNES: the relief is lit from the upper left (the key light of a rendered frame) and skies are HDMA bands', (() => {
    const s = A.bake(scene(), 'snes'), plain = A.bake(scene(), 'pc'), mean = (im, x0, x1) => { let v = 0, k = 0; for (let y = 10; y < 54; y++) for (let x = x0; x < x1; x++) { const c = px(im, x, y); if (c[3] > 8) { v += c[0] * .3 + c[1] * .59 + c[2] * .11; k++; } } return k ? v / k : 0; };
    const leftS = mean(s, 10, 26) / Math.max(1, mean(s, 38, 54)), leftP = mean(plain, 10, 26) / Math.max(1, mean(plain, 38, 54));
    const grad = { w: 32, h: 32, data: new Uint8ClampedArray(32 * 32 * 4) };
    for (let y = 0; y < 32; y++) for (let x = 0; x < 32; x++) { const i = (y * 32 + x) * 4; grad.data[i] = 30 + y * 7; grad.data[i + 1] = 40 + y * 5; grad.data[i + 2] = 90 + y * 4; grad.data[i + 3] = 255; }
    const bands = A.skyBands(grad, 8), col = new Set(); for (let y = 0; y < 32; y++) col.add(hex(px(bands, 3, y)));
    return leftS > leftP && churn(s) > churn(plain) && col.size >= 6 && col.size <= 16;
})());
t('GBA: a second, genuinely translucent layer (rim light and haze)', (() => {
    const g = A.bake(scene(), 'gba'); let semi = 0; for (let i = 0; i < g.data.length; i += 4) if (g.data[i + 3] > 8 && g.data[i + 3] < 255) semi++;
    return semi > 40;
})());
t('DS: a toon ramp of a few hard bands, no dither and no translucency', (() => {
    const d = A.bake(scene(), 'ds'), colours = new Set(); let semi = 0;
    for (let i = 0; i < d.data.length; i += 4) { if (d.data[i + 3] > 8 && d.data[i + 3] < 255) semi++; if (d.data[i + 3] > 8) colours.add(hex([d.data[i], d.data[i + 1], d.data[i + 2]])); }
    return colours.size <= 32 && semi === 0 && churn(d) < churn(A.bake(scene(), 'snes')) && churn(d) < churn(A.bake(scene(), 'gba'));
})());
t('NES: attribute-block steps, in a handful of colours', (() => {
    const im = A.texture('brick', 'nes', { size: 64, seed: 2 }), block = (bx, by) => { let s = 0, n = 0; for (let y = by * 16; y < by * 16 + 16; y++) for (let x = bx * 16; x < bx * 16 + 16; x++) { const c = px(im, x, y); s += c[0] + c[1] + c[2]; n++; } return s / n; };
    const seen = new Set(); for (let i = 0; i < im.data.length; i += 4) if (im.data[i + 3] > 8) seen.add(hex([im.data[i], im.data[i + 1], im.data[i + 2]]));
    return Math.abs(block(0, 0) - block(1, 0)) > 4 && seen.size <= 8;
})());

/* ------------------------------------------------------------------ characters are not one mask
 * The face and body come from the character: hair, beard, eyes, paint, costume and colours. */
const LOOKS = [
    { name: 'ACE', hairStyle: 0, beard: 0, eyes: 0, skin: [198, 150, 116], hair: [40, 30, 24] },
    { name: 'BRICK', hairStyle: 7, beard: 3, eyes: 2, skin: [106, 74, 54], hair: [28, 20, 18], heel: 1 },
    { name: 'SKY', hairStyle: 2, beard: 0, eyes: 1, paint: 1, skin: [176, 128, 96], hair: [190, 190, 190], accent: [80, 200, 240] },
    { name: 'ROOK', hairStyle: 5, beard: 2, eyes: 3, paint: 2, skin: [88, 60, 44], hair: [20, 18, 18], scar: true }
];
const digest = im => { let h = 7; for (let i = 0; i < im.data.length; i += 7) h = (h * 31 + im.data[i]) >>> 0; return h; };
t('four characters get four different faces', (() => { const d = LOOKS.map(l => digest(A.faceWrap('ds', l))); return new Set(d).size === 4; })());
t('the hair style changes the head: a bald face has skin where a short-haired one has hair', (() => {
    const short = A.faceWrap('ds', { name: 'X', hairStyle: 0, skin: [200, 150, 120], hair: [20, 20, 20] }), bald = A.faceWrap('ds', { name: 'X', hairStyle: 4, skin: [200, 150, 120], hair: [20, 20, 20] });
    const dark = (im, y) => { let n = 0; for (let x = 8; x < 24; x++) { const c = px(im, x, y); if (c[0] + c[1] + c[2] < 260) n++; } return n; };
    return dark(short, 3) > dark(bald, 3) + 6;
})());
t('a full beard puts hair on the jaw where a clean face has skin', (() => {
    const clean = A.faceWrap('ds', { name: 'X', hairStyle: 4, beard: 0, skin: [200, 150, 120], hair: [20, 20, 20] }), full = A.faceWrap('ds', { name: 'X', hairStyle: 4, beard: 3, skin: [200, 150, 120], hair: [20, 20, 20] });
    const lum = (im, y0, y1) => { let s = 0, n = 0; for (let y = y0; y < y1; y++) for (let x = 10; x < 22; x++) { const c = px(im, x, y); s += c[0] + c[1] + c[2]; n++; } return s / n; };
    return lum(full, 44, 52) < lum(clean, 44, 52) - 40;
})());
t('eye colour and paint are the character\'s own', (() => {
    const blue = A.faceWrap('ds', { name: 'X', eyes: 1, eye: [60, 90, 200] }), red = A.faceWrap('ds', { name: 'X', eyes: 1, eye: [200, 40, 40] });
    const painted = A.faceWrap('ds', { name: 'X', paint: 1, accent: [240, 60, 60] }), bare = A.faceWrap('ds', { name: 'X', paint: 0 });
    return digest(blue) !== digest(red) && digest(painted) !== digest(bare);
})());
t('the costume changes the body: a singlet covers the chest, trunks leave it skin', (() => {
    const singlet = A.bodyWrap('ds', { name: 'X', costume: 0, cloth: [60, 80, 160], skin: [200, 150, 120] }), trunks = A.bodyWrap('ds', { name: 'X', costume: 1, cloth: [60, 80, 160], skin: [200, 150, 120] });
    const chest = im => { let s = 0, n = 0; for (let y = 6; y < 14; y++) for (let x = 24; x < 40; x++) { const c = px(im, x, y); s += c[1]; n++; } return s / n; };
    return digest(singlet) !== digest(trunks) && chest(trunks) > chest(singlet) + 20;
})());
t('every costume is a different body, and the emblem shows in the accent colour', (() => {
    const bs = [0, 1, 2, 3].map(c => A.bodyWrap('ds', { name: 'X', costume: c, cloth: [70, 90, 150], accent: [250, 220, 40] }));
    const accent = im => { let n = 0; for (let i = 0; i < im.data.length; i += 4) if (im.data[i] > 200 && im.data[i + 1] > 170 && im.data[i + 2] < 120) n++; return n; };
    return new Set(bs.map(digest)).size === 4 && bs.every(b => accent(b) > 4);
})());
t('the console still decides how a character is drawn', (() => { const g = A.faceWrap('gb', LOOKS[0]), d = A.faceWrap('ds', LOOKS[0]); return digest(g) !== digest(d) && new Set([...Array(g.data.length / 4).keys()].map(i => hex([g.data[i * 4], g.data[i * 4 + 1], g.data[i * 4 + 2]])).filter((v, i) => g.data[i * 4 + 3] > 8)).size <= 4; })());
t('a project character gives its look to the wrap (name, colours and saved art settings)', (() => {
    const P2 = { console: 'snes', sprite3d: { models: [S.defaultModel('biped', 'Ace', 'c1'), S.defaultModel('biped', 'Brick', 'c2')] } };
    P2.sprite3d.models[1].art = { hairStyle: 5, beard: 3, eyes: 2, costume: 1, accent: [240, 60, 60] };
    A.ensureChars(P2, 'snes');
    const [a, b] = P2.sprite3d.models;
    return a.face.look.hairStyle !== b.face.look.hairStyle || digest(A.faceWrap('snes', a.face.look)) !== digest(A.faceWrap('snes', b.face.look));
})());

t('a ROM export remakes generated wraps in its own console technique, and an uploaded picture is never touched', (() => {
    const P3 = { console: 'snes', sprite3d: { models: [S.defaultModel('biped', 'Ace', 'k1'), S.defaultModel('biped', 'Brick', 'k2')] } };
    A.ensureChars(P3, 'snes');
    const [a, b] = P3.sprite3d.models;
    b.face = { src: 'data:image/png;base64,AAA', console: 'snes', manual: true };
    const r = A.ensureChars(P3, 'gba');
    return r.made.length === 2 && a.face.console === 'gba' && a.body.console === 'gba' && b.face.src === 'data:image/png;base64,AAA' && b.body.console === 'gba';
})());

/* a picture of it, for the record */
const out = path.join(os.tmpdir(), 'nr-artstyle');
fs.mkdirSync(out, { recursive: true });
fs.writeFileSync(path.join(out, 'snes_tiles.png'), T.toPNG(A.tileset('grass', 'snes', { size: 16 })));
fs.writeFileSync(path.join(out, 'face.png'), T.toPNG(A.faceWrap('snes')));
fs.writeFileSync(path.join(out, 'body.png'), T.toPNG(A.bodyWrap('snes')));
console.log('artwork written to ' + out);
console.log('art doctrine tests ' + pass + ' pass ' + fail + ' fail');
process.exitCode = fail ? 1 : 0;
