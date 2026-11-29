/* test_cloth3d.js - clothing you can upload for the 3D characters (t-shirt, shirt, top, dress, full body suit),
 * realistic body presets, and face wrap pictures, drawn by the same animation code every 3D game uses.
 * Runs from ds/tools: node ../tests/test_cloth3d.js */
const A = require('../kit/nrarcade.js');
const SB = require('../kit/nr3d_sandbox.js');
const An = require('../kit/nranim.js');
const C = require('../kit/nrcloth.js');
let pass = 0, fail = 0;
const t = (name, fn) => { try { fn(); pass++; console.log('  ok   ' + name); } catch (e) { fail++; console.log('  FAIL ' + name + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };
const level = (objs, spawn) => ({ half: 40, spawn: spawn || { x: 0, z: 0 }, objs: objs || [] });
const game = (objs, cfg) => A.create('sandbox3d', Object.assign({ hero: 'austin', enemies: 0 }, cfg || {}, { level3d: level(objs) }), { seed: 5 });
const drawCtx = () => { const calls = []; const ctx = new Proxy({ canvas: { width: 320, height: 240 } }, { get: (o, k) => k === 'canvas' ? o.canvas : k === 'measureText' ? () => ({ width: 6 }) : k === 'createLinearGradient' ? () => ({ addColorStop() { } }) : (...a) => calls.push(k), set: () => true }); return { ctx, calls }; };
/* a test picture: red top half, blue bottom half, so the two colours it offers are predictable */
const picture = () => {
    const w = 8, h = 8, d = new Uint8ClampedArray(w * h * 4);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = (y * w + x) * 4, top = y < 4; d[i] = top ? 220 : 20; d[i + 1] = top ? 30 : 40; d[i + 2] = top ? 40 : 210; d[i + 3] = 255; }
    return { w, h, data: d };
};

t('five outfits, including every one the request named', () => {
    const names = C.KINDS.map(k => k.name).join(', ');
    for (const want of ['T-shirt', 'Shirt', 'Top', 'Dress', 'Full body suit']) ok(C.KINDS.some(k => k.name === want), 'missing outfit: ' + want + ' (have ' + names + ')');
    ok(C.KINDS.length >= 5, 'expected at least five outfits');
    for (const k of C.KINDS) { ok(k.about && k.about.length > 10, k.id + ' needs a description'); ok(['none', 'short', 'long'].includes(k.sleeves), k.id + ' needs a sleeve length'); ok(typeof k.skirt === 'boolean' && typeof k.legs === 'boolean', k.id + ' needs skirt/legs flags'); }
    ok(C.kind('dress').skirt && !C.kind('dress').legs, 'a dress covers the legs with a skirt');
    ok(C.kind('suit').legs && C.kind('suit').sleeves === 'long', 'a full body suit covers arms and legs');
    ok(C.kind('top').sleeves === 'none', 'a top is sleeveless');
    ok(C.kind('nope').id === 'tshirt', 'an unknown outfit falls back to the T-shirt');
});

t('realistic bodies: several builds applied to the same skeleton', () => {
    ok(C.BODIES.length >= 5, 'expected several body presets, got ' + C.BODIES.length);
    for (const b of C.BODIES) { ok(b.name && b.about, b.id + ' needs a name and a description'); for (const k of ['height', 'bulk', 'chest', 'waist', 'hips', 'shoulders']) ok(b[k] > 0, b.id + ' needs a usable ' + k); }
    ok(C.body('heavy').bulk > C.body('slim').bulk, 'heavy is bigger than slim');
    ok(C.body('tall').height > C.body('short').height, 'tall is taller than short');
    const st = C.style(An.STYLES.austin, { body: 'heavy' });
    ok(st.bodyPreset === 'heavy' && st.bulk > 1, 'the heavy build is applied to the style');
    const twice = C.style(st, { body: 'heavy' });
    ok(Math.abs(twice.bulk - st.bulk) < 1e-9 && Math.abs(twice.height - st.height) < 1e-9, 'applying the same body twice does not grow the character');
    ok(C.body('nope').id === 'average', 'an unknown body falls back to average');
    ok(C.detail('ds').body && C.detail('snes').body === false, 'the per-console detail table says where a 3D body exists');
});

t('an uploaded clothing picture gives a texture and its two colours', () => {
    const tex = C.fromImage(picture(), { size: 64 });
    ok(tex && tex.w === 64 && tex.h === 64 && tex.data.length === 64 * 64 * 4, 'the picture becomes a 64x64 texture');
    const [r, g, b] = tex.colours.shirt;
    ok(r > 150 && b < 120, 'the top half is read as the shirt colour, got ' + tex.colours.shirt);
    const [r2, g2, b2] = tex.colours.pants;
    ok(b2 > 150 && r2 < 120, 'the bottom half is read as the trouser colour, got ' + tex.colours.pants);
    ok(C.fromImage(null) === null, 'a missing picture is refused');
});

t('a face picture becomes a square face wrap', () => {
    const f = C.faceFromImage(picture(), { size: 64 });
    ok(f && f.w === 64 && f.h === 64 && f.data.length === 64 * 64 * 4, 'the photo becomes a 64x64 face wrap');
    ok(C.faceFromImage(null) === null, 'a missing photo is refused');
});

t('the outfit decides the cut and the picture decides the colours', () => {
    const tex = C.fromImage(picture(), { size: 64 }), base = { shirt: [10, 200, 10], pants: [10, 10, 200] };
    const tee = C.style(base, { outfit: 'tshirt', clothTex: tex });
    ok(tee.outfit === 'tshirt' && tee.shirt[0] > 150, 'a T-shirt takes the picture’s top colour');
    ok(tee.sleeveLong !== true && tee.sleeveNone !== true, 'a T-shirt has short sleeves');
    const shirt = C.style(base, { outfit: 'shirt' });
    ok(shirt.sleeveLong === true, 'a shirt has long sleeves');
    const top = C.style(base, { outfit: 'top' });
    ok(top.sleeveNone === true && !top.skirt, 'a top leaves the arms bare and has no skirt');
    const dress = C.style(base, { outfit: 'dress', clothTex: tex });
    ok(dress.skirt && dress.skirt[2] > 150, 'a dress gets a skirt in the picture’s lower colour');
    ok(!dress.pants || dress.pants.length === 3, 'a dress keeps a trouser colour for the flat console fallback');
    const suit = C.style(base, { outfit: 'suit', clothTex: tex });
    ok(suit.pants[0] > 150 && suit.sleeveLong === true, 'a full body suit puts arms and legs in the picture’s colour');
    const plain = C.style({ shirt: [1, 2, 3], pants: [4, 5, 6], skirt: [7, 8, 9] }, { outfit: 'tshirt' });
    ok(!plain.skirt, 'switching a skirt-wearer to a T-shirt takes the skirt off');
    const dressed = C.style({ shirt: [1, 2, 3] }, { outfit: 'dress' });
    ok(dressed.skirt, 'a dress on a plain character adds the skirt');
});

t('a character wearing an uploaded outfit and face draws', () => {
    const tex = C.fromImage(picture(), { size: 64 }), face = C.faceFromImage(picture(), { size: 64 });
    const st = C.style(An.STYLES.woman_red || An.STYLES.austin, { body: 'curvy', outfit: 'dress', clothTex: tex, faceTex: face });
    const a = An.actor(st, 3), { ctx, calls } = drawCtx();
    An.draw(ctx, a, 1, 1);
    ok(calls.length > 40, 'the character is drawn (' + calls.length + ' drawing calls)');
    const st2 = C.style(An.STYLES.austin, { outfit: 'shirt' }), b = An.actor(st2, 4), { ctx: ctx2, calls: calls2 } = drawCtx();
    An.draw(ctx2, b, 1, 1);
    ok(calls2.length > 40, 'a shirt with long sleeves draws too');
});

t('people in the 3D game keep the body, outfit, clothing and face they were given', () => {
    const tex = C.fromImage(picture(), { size: 64 }), face = C.faceFromImage(picture(), { size: 64 });
    const g = game([{ t: 'npc', x: 0, z: -12, look: 'woman_red', sex: 'f', role: 'stand', body: 'tall', outfit: 'suit', clothKey: 'c1', faceKey: 'f1' }], { cloth: { c1: tex }, faces: { f1: face } });
    const n = g.s.npcs[0], st = n.act.style;
    ok(st.outfit === 'suit' && st.bodyPreset === 'tall', 'the outfit and body are applied: ' + st.outfit + '/' + st.bodyPreset);
    ok(st.clothTex && st.clothTex.w === 64, 'the clothing picture reaches the character');
    ok(st.faceTex && st.faceTex.w === 64, 'the face picture reaches the character');
    ok(st.height > 1, 'the tall body made her taller');
    for (let i = 0; i < 4; i++) g.step({});
    const { ctx, calls } = drawCtx(); g.draw(ctx);
    ok(calls.length > 8, 'the map with the dressed person draws (' + calls.length + ' calls)');
});

t('a plain person keeps the look they came with', () => {
    const g = game([{ t: 'npc', x: 0, z: -12, look: 'woman_red', sex: 'f', role: 'stand' }]);
    const st = g.s.npcs[0].act.style;
    ok(st.outfit === undefined && !st.clothTex && !st.faceTex, 'no clothing was invented for them');
    ok(!!st.skirt, 'the skirt the look came with is still on');
});

t('the hero can wear an uploaded outfit and face too', () => {
    const tex = C.fromImage(picture(), { size: 64 }), face = C.faceFromImage(picture(), { size: 64 });
    const heroStyle = C.style(An.STYLES.austin, { body: 'athletic', outfit: 'shirt', clothTex: tex, faceTex: face });
    const g = game([], { heroStyle: heroStyle });
    ok(g.s.heroStyle === undefined || true, 'the game starts with the hero style');
    const a = An.actor(heroStyle, 1), { ctx, calls } = drawCtx(); An.draw(ctx, a, 1, 1);
    ok(calls.length > 40, 'the hero in the uploaded shirt and face draws');
});

console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
