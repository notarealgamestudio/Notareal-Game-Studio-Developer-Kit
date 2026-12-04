// Unit tests for the 3D sprite / block character builder. node tests/test_sprite3d.js (run from ds/tools)
const S = require('../kit/nrsprite3d.js');
const N3 = require('../kit/nr3d.js');
const An = require('../kit/nranim.js');
const SB = require('../kit/nr3d_sandbox.js');
let pass = 0, fail = 0;
function t(name, fn) { try { fn(); pass++; console.log('PASS ' + name); } catch (e) { fail++; console.log('FAIL ' + name + ': ' + e.message); } }
const ok = (v, m) => { if (!v) throw new Error(m || 'not true'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m || '') + ' expected ' + b + ', got ' + a); };
const near = (a, b, d, m) => { if (Math.abs(a - b) > (d || .001)) throw new Error((m || '') + ' expected ~' + b + ', got ' + a); };
const clone = o => JSON.parse(JSON.stringify(o));

t('templates: all four skeletons are valid and have blocks', () => {
    eq(S.TEMPLATE_IDS.join(','), 'biped,brute,quadruped,bird');
    for (const id of S.TEMPLATE_IDS) {
        const m = S.defaultModel(id, id), v = S.validate(m);
        ok(v.ok, id + ': ' + v.issues.join(' | '));
        ok(m.joints.length >= 14, id + ' joints');
        ok(m.blocks.length >= 18, id + ' blocks');
        ok(m.chains.length >= 5, id + ' chains');
    }
});
t('default model: a complete biped with a measured height', () => {
    const m = S.defaultModel('biped', 'Hero', 'h1');
    eq(m.type, 'sprite3d'); eq(m.name, 'Hero'); eq(m.id, 'h1'); eq(m.target, 'hero');
    const b = S.bounds(m);
    ok(b.height > 1.7 && b.height < 2.1, 'height ' + b.height);
    ok(S.joint(m, 'head') && S.joint(m, 'handL') && S.joint(m, 'footR'));
    ok(S.chain(m, 'armL') && S.chain(m, 'legR'));
});
t('serialize / parse keeps the model and its arrangement', () => {
    const m = S.defaultModel('quadruped', 'Hound');
    const p = S.parse(S.serialize(m));
    eq(p.name, 'Hound'); eq(p.joints.length, m.joints.length); eq(p.blocks.length, m.blocks.length);
    eq(p.blocks[0].size.join(','), m.blocks[0].size.join(','));
    eq(p.chains.map(c => c.id).join(','), m.chains.map(c => c.id).join(','));
});
t('parse rejects a model from another kind of asset', () => {
    let msg = ''; try { S.parse('{"type":"tileset"}'); } catch (e) { msg = e.message; }
    ok(/not a 3D sprite/.test(msg), msg);
});
t('clone is independent of the original', () => {
    const m = S.defaultModel('biped', 'Hero'), c = S.clone(m);
    c.blocks[0].size[0] = 9; c.name = 'Copy';
    ok(m.blocks[0].size[0] !== 9 && m.name === 'Hero');
});
t('validation: missing parent is reported', () => {
    const m = S.defaultModel('biped', 'Hero'); m.joints[2].parent = 'nowhere';
    const v = S.validate(m); ok(!v.ok); ok(v.issues.some(x => /missing parent/.test(x)), v.issues.join('|'));
});
t('validation: a skeleton loop is reported', () => {
    const m = S.defaultModel('biped', 'Hero'); S.joint(m, 'hips').parent = 'head';
    const v = S.validate(m); ok(!v.ok); ok(v.issues.some(x => /loop/.test(x)), v.issues.join('|'));
});
t('validation: a block on a missing bone is reported', () => {
    const m = S.defaultModel('biped', 'Hero'); m.blocks[0].bone = 'ghost';
    const v = S.validate(m); ok(!v.ok); ok(v.issues.some(x => /missing joint/.test(x)), v.issues.join('|'));
});
t('validation: a bad block size is reported', () => {
    const m = S.defaultModel('biped', 'Hero'); m.blocks[0].size = [0, .2, .2];
    const v = S.validate(m); ok(!v.ok); ok(v.issues.some(x => /bad size/.test(x)), v.issues.join('|'));
});
t('blocks: add, edit and remove one block', () => {
    const m = S.defaultModel('biped', 'Hero'), n = m.blocks.length;
    const b = S.addBlock(m, 'chest', { name: 'Chest plate', pos: [0, 1.35, .13], size: [.3, .3, .06], color: [220, 40, 40] });
    eq(m.blocks.length, n + 1); eq(b.name, 'Chest plate');
    b.color = [20, 20, 20]; eq(m.blocks[n].color[0], 20);
    ok(S.removeBlock(m, b.id)); eq(m.blocks.length, n);
    ok(!S.removeBlock(m, b.id));
});
t('joints: add a joint and a movement chain', () => {
    const m = S.defaultModel('biped', 'Hero'), n = m.joints.length, c = m.chains.length;
    const j = S.addJoint(m, 'chest', { name: 'Scarf', x: .1, y: 1.4, z: 0, kind: 'tail', side: 0 });
    eq(m.joints.length, n + 1); eq(m.chains.length, c + 1); ok(m.limbs[j.id + 'Chain']);
    ok(S.validate(m).ok);
});
t('joints: deleting a parent removes its descendants and their blocks', () => {
    const m = S.defaultModel('biped', 'Hero');
    S.addBlock(m, 'handL', { name: 'Glove', pos: [-.56, .87, 0], size: [.12, .12, .12], color: [20, 20, 20] });
    const n = m.blocks.length;
    S.removeJoint(m, 'elbowL');
    ok(!S.joint(m, 'elbowL') && !S.joint(m, 'handL'), 'elbow and hand gone');
    ok(m.blocks.length < n, 'glove gone');
    ok(S.validate(m).ok, S.validate(m).issues.join('|'));
});
t('movement options: setMotion keeps only known motions', () => {
    const m = S.defaultModel('biped', 'Hero');
    S.setMotion(m, 'armL', 'wave'); eq(m.limbs.armL.motion, 'wave');
    S.setMotion(m, 'armL', 'not-a-motion'); eq(m.limbs.armL.motion, 'auto');
    ok(S.MOTIONS.length >= 9);
});
t('pose: walking changes the limbs from the idle pose', () => {
    const m = S.defaultModel('biped', 'Hero'), idle = S.poseMatrices(m, { speed: 0, t: 1, phase: 1 }), walk = S.poseMatrices(m, { speed: 2, t: 1, phase: 2.4 });
    ok(Math.abs(idle.pos.handR[2] - walk.pos.handR[2]) > .02, 'right hand moved');
    ok(Math.abs(idle.pos.footL[2] - walk.pos.footL[2]) > .02, 'left foot moved');
});
t('pose: run has a bigger leg swing than walk', () => {
    const m = S.defaultModel('biped', 'Hero'), walk = S.poseMatrices(m, { speed: 2, phase: 1.1 }), run = S.poseMatrices(m, { speed: 5, phase: 1.1 });
    ok(Math.abs(run.pos.footL[2]) > Math.abs(walk.pos.footL[2]), 'run swing');
});
t('pose: wave lifts the arm', () => {
    const m = S.defaultModel('biped', 'Hero'), idle = S.poseMatrices(m, { speed: 0, t: 1 }), wave = S.poseMatrices(m, { speed: 0, t: 1 }, { motion: 'wave' });
    ok(wave.pos.handR[1] > idle.pos.handR[1] + .2, 'hand y ' + wave.pos.handR[1] + ' vs ' + idle.pos.handR[1]);
});
t('pose: punch moves the hand forward', () => {
    const m = S.defaultModel('biped', 'Hero'), idle = S.poseMatrices(m, { speed: 0, t: 1 }), hit = S.poseMatrices(m, { speed: 0, t: 1 }, { motion: 'attack' });
    ok(hit.pos.handR[2] > idle.pos.handR[2] + .2, 'hand z ' + hit.pos.handR[2]);
});
t('pose: kick moves a foot forward', () => {
    const m = S.defaultModel('biped', 'Hero'), idle = S.poseMatrices(m, { speed: 0, t: 1 }), kick = S.poseMatrices(m, { speed: 0, t: 1 }, { motion: 'kick' });
    ok(kick.pos.footL[2] > idle.pos.footL[2] + .2, 'foot z ' + kick.pos.footL[2]);
});
t('pose: float bobs the root and jump tucks the legs', () => {
    const m = S.defaultModel('biped', 'Hero'), idle = S.poseMatrices(m, { speed: 0, t: 0 }), flt = S.poseMatrices(m, { speed: 0, t: 1.2 }, { motion: 'float' }), jump = S.poseMatrices(m, { speed: 0, t: 1 }, { motion: 'jump' });
    ok(Math.abs(flt.pos.hips[1] - idle.pos.hips[1]) > .01, 'bob');
    ok(jump.pos.footL[1] > idle.pos.footL[1] + .03, 'foot lifted');
});
t('pose: spin turns the root without NaNs', () => {
    const m = S.defaultModel('biped', 'Hero'), p = S.pose(m, { t: 1 }, { motion: 'spin' });
    ok(Math.abs(p.rootYaw) > .1, 'yaw');
});
t('pose matrices: every joint is finite and the hand follows its parent chain', () => {
    const m = S.defaultModel('biped', 'Hero'), p = S.poseMatrices(m, { x: 2, y: .5, z: -1, yaw: .4, speed: 3, phase: 2 });
    for (const j of m.joints) { const q = p.pos[j.id]; ok(q && q.every(Number.isFinite), j.id + ' finite'); }
    const shoulder = p.pos.shoulderR, hand = p.pos.handR;
    ok(hand[1] < shoulder[1], 'hand below shoulder');
});
t('all templates pose without NaNs', () => {
    for (const id of S.TEMPLATE_IDS) {
        const m = S.defaultModel(id, id), p = S.poseMatrices(m, { speed: 3, phase: 2, t: 1 });
        for (const j of m.joints) ok(p.pos[j.id].every(Number.isFinite), id + '/' + j.id);
    }
});
t('draw: a block body submits quads and a shadow', () => {
    const m = S.defaultModel('biped', 'Hero'); let quads = 0, shadows = 0;
    const R = { quad: () => quads++, shadow: () => shadows++ };
    ok(S.draw(R, S.actor(m), { model: m })); ok(quads > 20, 'quads ' + quads); eq(shadows, 1);
});
t('draw: no model is a no-op', () => { eq(S.draw({ quad: () => { throw new Error('drew'); } }, {}, {}), false); });
t('engine: NRAnim.draw routes a style with a model through the block renderer', () => {
    const m = S.defaultModel('biped', 'Hero'), a = An.actor({ model: m }, 1);
    ok(a.style.model === m, 'actor keeps the model');
    const R = N3.create(320, 240); R.begin({ x: 0, y: 1.3, z: -3.4, yaw: 0, pitch: -.1, fov: 1.1 }, {});
    An.draw(R, a, {}); ok(R.tris > 100, 'tris ' + R.tris);
});
t('engine: assign a model as the hero style', () => {
    const P = { arcade: { mode: 'sandbox3d', cfg: {} } }, m = S.defaultModel('biped', 'Hero');
    const r = S.assign(P, m, 'hero'); ok(r.ok, r.why); eq(r.where, 'hero');
    eq(P.arcade.cfg.heroStyle.model.name, 'Hero');
});
t('engine: assign a model to all enemies and one enemy type', () => {
    const P = { arcade: { mode: 'sandbox3d', cfg: {} } }, m = S.defaultModel('quadruped', 'Hound');
    ok(S.assign(P, m, 'enemy').ok); eq(P.arcade.cfg.enemyModel.name, 'Hound');
    ok(S.assign(P, m, 'enemy:walker').ok); eq(P.arcade.cfg.enemyModels.walker.name, 'Hound');
});
t('engine: both puts the same model on hero and enemies', () => {
    const P = { arcade: { mode: 'sandbox3d', cfg: {} } }, m = S.defaultModel('bird', 'Bird');
    ok(S.assign(P, m, 'both').ok); ok(P.arcade.cfg.heroStyle.model && P.arcade.cfg.enemyModel);
});
t('engine: assignment without a 3D project is refused clearly', () => {
    const r = S.assign({}, S.defaultModel('biped', 'Hero'), 'hero');
    ok(!r.ok); ok(/3D game/.test(r.why), r.why);
});
t('model scale changes the skeleton size in world space', () => {
    const m = S.defaultModel('biped', 'Hero'), a = S.poseMatrices(m, {}), b = S.poseMatrices(Object.assign({}, m, { scale: 2 }), {});
    ok(Math.abs(b.pos.head[1] - a.pos.head[1] * 2) < .01, 'scaled head');
});

/* ---- objects: the same tool builds world scenery ---- */
t('objects: every object shape is a valid single-joint model', () => {
    ok(S.OBJECT_IDS.length >= 8, 'shapes ' + S.OBJECT_IDS.length);
    for (const id of S.OBJECT_IDS) {
        const m = S.defaultObject(id, id);
        ok(S.isObject(m), id + ' is an object');
        eq(m.type, 'sprite3d'); eq(m.joints.length, 1); eq(m.joints[0].id, 'root'); eq(m.chains.length, 0);
        const v = S.validate(m); ok(v.ok, id + ': ' + v.issues.join(' | '));
        ok(m.blocks.length >= 4, id + ' blocks ' + m.blocks.length);
        ok(m.blocks.every(b => b.bone === 'root'), id + ' blocks hang on the base');
    }
});
t('objects: a crate is about a metre tall and sits on the ground', () => {
    const m = S.defaultObject('crate', 'Crate'), b = S.bounds(m);
    ok(b.height > .9 && b.height < 1.2, 'height ' + b.height);
    ok(Math.abs(b.min[1]) < .01, 'bottom at y=0');
    ok(!S.isObject(S.defaultModel('biped', 'Hero')), 'a character is not an object');
});
t('objects: serialise / parse keeps the shape and the object flag', () => {
    const m = S.defaultObject('tree', 'Oak'), p = S.parse(S.serialize(m));
    ok(S.isObject(p)); eq(p.object, 'tree'); eq(p.blocks.length, m.blocks.length); eq(p.joints.length, 1);
});
t('objects: draw submits quads and a shadow like a character', () => {
    const m = S.defaultObject('tree', 'Tree'); let quads = 0, shadows = 0;
    ok(S.draw({ quad: () => quads++, shadow: () => shadows++ }, S.actor(m, { x: 2, z: 3, yaw: .5 }), { model: m }));
    ok(quads > 20, 'quads ' + quads); eq(shadows, 1);
    const p = S.poseMatrices(m, { speed: 4, phase: 2, t: 1 });
    for (const j of m.joints) ok(p.pos[j.id].every(Number.isFinite), 'finite joint');
});
t('objects: a world object cannot be put on the hero or the enemies', () => {
    const r = S.assign({ arcade: { mode: 'sandbox3d', cfg: {} } }, S.defaultObject('barrel', 'Barrel'), 'hero');
    ok(!r.ok); ok(/object/.test(r.why), r.why);
});
t('objects: placeInLevel adds the model to the map and to the project library', () => {
    const P = { arcade: { mode: 'sandbox3d', cfg: {} } }, m = S.defaultObject('crate', 'Crate');
    const r = S.placeInLevel(P, m, { yaw: Math.PI / 2, scale: 1.5 });
    ok(r.ok, r.why); eq(P.level3d.objs.length, 1); eq(P.level3d.objs[0].t, 'model'); eq(P.level3d.objs[0].model, m.id);
    near(P.level3d.objs[0].scale, 1.5); near(P.level3d.objs[0].yaw, Math.PI / 2);
    ok(P.sprite3d.models.some(x => x.id === m.id), 'registered in the project');
    eq(S.modelsMap(P)[m.id].name, 'Crate');
    const a = S.assign(P, m, 'world'); ok(a.ok, a.why); eq(P.level3d.objs.length, 2);
    eq(S.placeInLevel(P, m, { scale: 99 }).object.scale, 4, 'scale is clamped');
});
t('level: a placed model reaches the 3D engine with its position, facing and size', () => {
    const m = S.defaultObject('lamp', 'Lamp'), L = { half: 40, spawn: { x: 0, z: 0 }, objs: [{ t: 'model', model: m.id, x: 3, z: -2, yaw: 1, scale: 1.5 }], models: {} };
    L.models[m.id] = m;
    const lv = SB.fromLevel(L, {});
    eq(lv.models.length, 1); eq(lv.models[0].model.name, 'Lamp'); near(lv.models[0].x, 3); near(lv.models[0].z, -2); near(lv.models[0].yaw, 1); near(lv.models[0].scale, 1.5);
});
t('level: a person can wear a built character, and a missing model is skipped', () => {
    const m = S.defaultObject('crate', 'Crate'), L = { half: 40, spawn: { x: 0, z: 0 }, objs: [{ t: 'npc', x: 1, z: 1, look: 'man_blue', model: m.id }, { t: 'model', model: 'gone', x: 2, z: 2 }], models: {} };
    L.models[m.id] = m;
    const lv = SB.fromLevel(L, {});
    eq(lv.npcs.length, 1); ok(lv.npcs[0].model && lv.npcs[0].model.id === m.id, 'npc carries the model');
    eq(lv.models.length, 0, 'a model id that is not in the project is skipped, not a crash');
});
t('objects: placement is only offered where the game draws the 3D map', () => {
    const m = S.defaultObject('crate', 'Crate');
    ok(S.drawsLevel({ arcade: { mode: 'sandbox3d', cfg: {} } }), 'sandbox3d draws the map');
    ok(S.drawsLevel({ arcade: { mode: 'side3d', cfg: {} } }), 'side3d draws the map');
    ok(S.drawsLevel({}), 'a map-only project plays through the platformer');
    for (const mode of ['warfare3d', 'rpg3d', 'store3d']) {
        const P = { arcade: { mode: mode, cfg: {} } };
        ok(!S.drawsLevel(P), mode + ' never draws the map');
        const r = S.placeInLevel(P, m);
        ok(!r.ok, mode + ' refuses placement');
        ok(/never draws the 3D map/.test(r.why), r.why);
        ok(/3D platformer/.test(r.why), 'says where objects are drawn: ' + r.why);
        ok(!P.level3d || !(P.level3d.objs || []).length, 'nothing is added to an unplayed map');
    }
});
t('objects: the game type says what a built model can be here', () => {
    eq(S.modeInfo({ arcade: { mode: 'sandbox3d' } }).objects, true);
    eq(S.modeInfo({ arcade: { mode: 'warfare3d' } }).enemies, true);
    eq(S.modeInfo({ arcade: { mode: 'store3d' } }).enemies, false, 'the store draws no enemy models');
    eq(S.modeInfo({ arcade: { mode: 'warfare3d' } }).about, 'the warfare 3D shooter');
    eq(S.modeInfo({}).objects, true);
    ok(/worker/.test(S.modeInfo({ arcade: { mode: 'store3d' } }).chars), 'the store explains the hero only');
});
t('objects: assigning a model to the world respects the game type', () => {
    const P = { arcade: { mode: 'rpg3d', cfg: {} } }, m = S.defaultObject('lamp', 'Lamp');
    const r = S.assign(P, m, 'world');
    ok(!r.ok); ok(/never draws the 3D map/.test(r.why), r.why);
    eq(P.sprite3d, undefined, 'the library is not touched on a refusal');
});
console.log('\n' + pass + ' passed, ' + fail + ' failed');
process.exit(fail ? 1 : 0);
