/* test_artai.js - the art-needs catalogue and the art framework: what pictures a game can use, how big each is,
 * making them offline from a description, where each one goes, and the AI art director's plan/fallback.
 * Runs from ds/tools: node ../tests/test_artai.js */
const Art = require('../kit/nrart.js');
const AI = require('../kit/nrai.js');
let pass = 0, fail = 0;
const t = (name, fn) => { try { fn(); pass++; console.log('  ok   ' + name); } catch (e) { fail++; console.log('  FAIL ' + name + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };
const sizeOk = (im, w, h) => im && im.w === (w || h) && im.h === (h || w) && im.data.length === im.w * im.h * 4;

t('the catalogue knows every picture a game can use', () => {
    const slots = new Set(Art.NEEDS.map(n => n.slot));
    for (const s of ['facade', 'poster', 'roof', 'land', 'sky', 'cloth', 'face', 'sprite', 'prop', 'icon', 'cover']) ok(slots.has(s), 'missing slot: ' + s);
    for (const n of Art.NEEDS) { ok(n.name && n.about && n.where && n.prompt, n.id + ' needs a name, what it is, where it goes and a prompt'); ok(n.size && (Array.isArray(n.size) ? n.size.length === 2 : n.size >= 8), n.id + ' needs a size'); }
    ok(Art.NEEDS.filter(n => n.slot === 'facade').length >= 2, 'both building walls and wallpaper are in the catalogue');
    ok(Art.need('nope').id === Art.NEEDS[0].id, 'an unknown need falls back to the first');
    ok(/64|256|16|32/.test(Art.guide()) && /wall/i.test(Art.guide()), 'the guide tells the AI names, sizes and uses');
});

t('a description picks the pictures it needs', () => {
    const hit = Art.suggest('a rainy neon city at night with brick walls and posters in the alley', 8).map(n => n.id);
    ok(hit.includes('wall_exterior'), 'a city with brick walls needs a wall picture');
    ok(hit.includes('poster'), 'posters in the alley need a poster');
    ok(hit.includes('sky'), 'at night needs a sky');
    ok(Art.suggest('a forest platformer', 6).some(n => n.id === 'ground'), 'a forest game needs ground');
    ok(Art.suggest('my game', 6).length >= 4, 'even a vague name gets the basics');
});

t('every generator makes the right size', () => {
    const cases = [['wall_exterior', 64], ['wallpaper', 64], ['poster', 64], ['roof', 64], ['ground', 64], ['clothing', 64], ['sky', 256, 96], ['cover', 256, 96], ['ui_icon', 16], ['prop', 32], ['sprite', 32]];
    for (const [id, w, h] of cases) { const r = Art.make(id, { text: 'mossy stone wall at night', seed: 4 }); ok(!r.photo, id + ' should be drawable'); ok(sizeOk(r.image, w, h), id + ' size'); ok(r.need.id === id, id + ' keeps its need'); }
    const face = Art.make('face');
    ok(face.photo && /photo/i.test(face.note), 'a face wrap asks for a real photo instead of drawing one');
});

t('the same seed makes the same picture, a new seed makes a new one', () => {
    const a = Art.make('wall_exterior', { text: 'brick wall', seed: 11 }).image, b = Art.make('wall_exterior', { text: 'brick wall', seed: 11 }).image, c = Art.make('wall_exterior', { text: 'brick wall', seed: 12 }).image;
    ok(a.data.every((v, i) => v === b.data[i]), 'same seed is deterministic');
    ok(a.data.some((v, i) => v !== c.data[i]), 'a different seed changes the picture');
});

t('a kit is a matching set for one game', () => {
    const kit = Art.kit('neon city at night with brick walls, posters and rain', { count: 7, seed: 31 });
    ok(kit.length >= 5, 'expected several pictures, got ' + kit.length);
    ok(kit.every(k => k.image || k.photo), 'every piece of the kit is usable or flagged as a photo');
    ok(new Set(kit.map(k => k.need.slot)).size >= 3, 'the kit covers several slots');
});

t('made pictures drop into the project slots that take them', () => {
    const enc = im => 'data:image/png;size=' + im.w + 'x' + im.h;
    const P = { level3d: { half: 40, spawn: { x: 0, z: 0 }, objs: [] } };
    const wall = Art.make('wall_exterior', { text: 'brick', seed: 2 }), poster = Art.make('poster', { text: 'sale', seed: 3 }), cloth = Art.make('clothing', { text: 'denim', seed: 4 }), sky = Art.make('sky', { text: 'night', seed: 5 }), ground = Art.make('ground', { text: 'grass', seed: 6 });
    const done = Art.apply(P, [wall, poster, cloth, sky, ground], enc);
    ok(P.level3d.facades && Object.keys(P.level3d.facades).length === 1, 'the wall went into the wall pictures');
    ok(P.level3d.posters && Object.keys(P.level3d.posters).length === 1, 'the poster went into the posters');
    ok(P.level3d.cloth && Object.keys(P.level3d.cloth).length === 1, 'the clothing picture went into the clothing');
    ok(P.assets && P.assets.sky && P.assets.land, 'sky and land went into the asset library');
    ok(done.length === 5, 'every placement is reported');
    Art.apply(P, [wall, poster], enc);
    ok(Object.keys(P.level3d.facades).length === 2 && Object.keys(P.level3d.posters).length === 2, 'a second apply adds new keys instead of overwriting');
});

t('a prompt is written with the size and the place it is used', () => {
    const b = Art.brief('poster', 'a gig poster for a rock band');
    ok(/gig poster/i.test(b) && /64/.test(b) && /poster/i.test(b), 'the brief names the subject, the size and the use: ' + b.slice(0, 80));
    ok(/photograph/i.test(Art.brief('face')), 'faces are briefed as photographs');
});

const ta = async (name, fn) => { try { await fn(); pass++; console.log('  ok   ' + name); } catch (e) { fail++; console.log('  FAIL ' + name + ': ' + e.message); } };
(async () => {
    await ta('the AI art director plans with a model and falls back to keywords', async () => {
        const noAI = await AI.artPlan('neon city with posters', null);
        ok(noAI.source === 'keywords' && noAI.assets.length >= 3, 'without a model the keywords pick the pictures');
        ok(noAI.assets.every(a => Art.IDS.includes(a.need)), 'the fallback only names pictures the studio can make');
        const fake = async () => '{"assets":[{"need":"poster","subject":"a neon gig poster"},{"need":"wall_exterior","subject":"wet brick wall"},{"need":"not_a_slot","subject":"x"}]}';
        const plan = await AI.artPlan('neon city', fake);
        ok(plan.source === 'ai' && plan.assets.length === 2, 'the model plan is filtered to real slots');
        ok(plan.assets[0].need === 'poster' && plan.assets[0].subject === 'a neon gig poster', 'the model subject is kept');
        const kit = await AI.artKit('neon city at night', fake, { seed: 3 });
        ok(kit.items.length === 2 && kit.items.every(i => i.image), 'the plan is drawn into pictures');
        const bad = await AI.artPlan('x', async () => 'not json at all');
        ok(bad.source === 'keywords' && bad.assets.length, 'an unusable answer falls back instead of failing');
    });
    console.log('\n' + pass + ' pass, ' + fail + ' fail');
    process.exit(fail ? 1 : 0);
})();
