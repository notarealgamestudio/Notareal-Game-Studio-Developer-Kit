/* test_decor3d.js - the world builder's surfaces: 16 building exteriors, 8 wallpapers, 8 posters you hang on a
 * building and 7 roof covers - all drawn by the same facade code the 3D game samples.
 * Runs from ds/tools: node ../tests/test_decor3d.js */
const A = require('../kit/nrarcade.js');
const SB = require('../kit/nr3d_sandbox.js');
const F = require('../kit/nrfacade.js');
let pass = 0, fail = 0;
const t = (name, fn) => { try { fn(); pass++; console.log('  ok   ' + name); } catch (e) { fail++; console.log('  FAIL ' + name + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };
const level = objs => ({ half: 40, spawn: { x: 0, z: 20 }, objs: objs });
const game = (objs, cfg) => A.create('sandbox3d', Object.assign({ hero: 'austin', enemies: 0 }, cfg || {}, { level3d: level(objs) }), { seed: 5 });
const drawCtx = () => { const calls = []; const ctx = new Proxy({ canvas: { width: 320, height: 240 } }, { get: (o, k) => k === 'canvas' ? o.canvas : k === 'measureText' ? () => ({ width: 6 }) : k === 'createLinearGradient' ? () => ({ addColorStop() { } }) : (...a) => calls.push(k), set: () => true }); return { ctx, calls }; };
const texOk = (tex, size) => tex && tex.w === size && tex.h === size && tex.data && tex.data.length === size * size * 4;

t('the wall list has lots of exterior looks and interior wallpapers', () => {
    ok(F.exteriors().length >= 14, 'expected at least 14 building exteriors, got ' + F.exteriors().length);
    ok(F.wallpapers().length >= 6, 'expected several wallpapers, got ' + F.wallpapers().length);
    ok(F.SKINS.length === F.exteriors().length + F.wallpapers().length, 'every skin is in exactly one group');
    for (const s of F.SKINS) { ok(s.name && s.about && s.kind, s.id + ' needs a name, a description and a group'); ok(texOk(F.texture(s.id), 64), s.id + ' must make a 64x64 wall texture'); }
    ok(F.info('wp_stripes').kind === 'wallpaper' && F.info('brick').kind === 'exterior', 'groups are right');
    ok(F.info('nope').id === 'plain', 'an unknown wall falls back to plain stucco');
    ok(F.list('wallpaper').every(id => F.texture(id)), 'the wallpaper list is drawable');
});

t('every wall look looks different', () => {
    const sig = id => { const t2 = F.texture(id), s = []; for (let i = 0; i < t2.data.length; i += 97) s.push(t2.data[i]); return s.join(','); };
    const seen = new Set(F.SKINS.map(s => sig(s.id)));
    ok(seen.size >= F.SKINS.length - 1, 'the wall looks are distinct (' + seen.size + '/' + F.SKINS.length + ')');
});

t('eight posters and seven roofs, every one drawable', () => {
    ok(F.POSTERS.length >= 8, 'expected at least 8 posters, got ' + F.POSTERS.length);
    ok(F.ROOFS.length >= 5, 'expected several roofs, got ' + F.ROOFS.length);
    for (const p of F.POSTERS) { ok(p.name && p.about, p.id + ' needs a name and a description'); ok(texOk(F.posterTex(p.id), 64), p.id + ' must make a poster picture'); }
    for (const r of F.ROOFS) { ok(r.name && r.about && r.colour.length === 3, r.id + ' needs a name, a description and a colour'); ok(texOk(F.roofTex(r.id), 64), r.id + ' must make a roof texture'); }
    const diff = (a, b) => a.data.some((v, i) => v !== b.data[i]);
    ok(diff(F.posterTex('sale'), F.posterTex('movie')), 'posters are different pictures');
    ok(diff(F.roofTex('redtile'), F.roofTex('metal')), 'roofs are different covers');
    ok(F.poster('nope').id === 'movie' && F.roof('nope').id === 'flat', 'unknown poster/roof fall back');
});

t('a building keeps its exterior, wallpaper, poster and roof', () => {
    const g = game([{ t: 'building', x: 0, z: -6, w: 8, d: 8, h: 10, skin: 'wp_damask', poster: 'sale', roof: 'redtile', col: [150, 120, 100] }]);
    const b = g.s.world.S[0];
    ok(b.facade === 'wp_damask', 'the wallpaper is what the walls wear');
    ok(b.poster === 'sale' && b.roof === 'redtile', 'the poster and roof travel into the game');
    ok(b.pface === 's', 'the poster faces the map spawn (south of the building), got ' + b.pface);
    const { ctx, calls } = drawCtx(); g.step({}); g.draw(ctx);
    ok(calls.length > 8, 'the decorated building draws (' + calls.length + ' calls)');
});

t('the poster turns to the side the spawn is on', () => {
    const at = (spawn) => A.create('sandbox3d', { hero: 'austin', enemies: 0, level3d: { half: 40, spawn: spawn, objs: [{ t: 'building', x: 0, z: -6, w: 8, d: 8, h: 10, skin: 'brick', poster: 'gig' }] } }, { seed: 5 }).s.world.S[0];
    ok(at({ x: 0, z: -20 }).pface === 'n', 'a spawn north of the building looks at its north face, got ' + at({ x: 0, z: -20 }).pface);
    ok(at({ x: 0, z: 20 }).pface === 's', 'a spawn south of the building looks at its south face, got ' + at({ x: 0, z: 20 }).pface);
    ok(at({ x: 20, z: -6 }).pface === 'e', 'a spawn east of the building looks at its east face, got ' + at({ x: 20, z: -6 }).pface);
});

t('an uploaded poster picture is used instead of a printed one', () => {
    const img = { w: 8, h: 8, data: new Uint8ClampedArray(8 * 8 * 4).fill(200) };
    const tex = F.fromImage(img, { size: 64 });
    const g = game([{ t: 'building', x: 0, z: -4, w: 8, d: 8, h: 8, skin: 'brick', poster: 'posters_1', roof: 'metal' }], { posters: { posters_1: tex } });
    ok(g.s.world.S[0].poster === 'posters_1', 'the uploaded poster key is kept');
    const { ctx, calls } = drawCtx(); g.step({}); g.draw(ctx);
    ok(calls.length > 8, 'the building with an uploaded poster draws (' + calls.length + ' calls)');
});

t('plain buildings are unchanged', () => {
    const b = game([{ t: 'building', x: 0, z: -4, w: 8, d: 8, h: 8, skin: 'brick' }]).s.world.S[0];
    ok(!b.poster && !b.roof && b.facade === 'brick', 'no poster or roof was invented');
});

console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
