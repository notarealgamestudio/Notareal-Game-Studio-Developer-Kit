/* test_voxrig.js - 3D character builder: limits, painting, merging, clips, budgets, RIG1 export. node ds/tests/test_voxrig.js */
'use strict';
const V = require('../kit/nrvoxrig.js'), S = require('../kit/nrsprite3d.js');
let pass = 0, fail = 0; const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };
const near = (a, b, e) => Math.abs(a - b) <= (e || 1e-6);
const model = () => V.ensure(S.defaultModel('biped', 'Test', 'test'));
/* ---- limits ---- */
let m = model();
ok(m.limits.kneeL && m.limits.kneeL.x[0] < 0.01 && m.limits.kneeL.x[1] > 2, 'a knee bends forward only: x from about 0 to 2.6');
ok(V.clampRot(m, 'kneeL', { x: -1, y: 0, z: 0 }).x >= -0.1, 'a knee cannot bend backwards past its limit');
V.setLimit(m, 'elbowR', 'x', 0, 1.0); ok(near(V.clampRot(m, 'elbowR', { x: 2.5, y: 0, z: 0 }).x, 1.0), 'a limit you set (elbow max 1.0) is enforced');
let threw = false; try { V.setLimit(m, 'elbowR', 'x', 2, 1); } catch (e) { threw = /lowest angle/.test(e.message); } ok(threw, 'a backwards range is refused plainly');
threw = false; try { V.setLimit(m, 'wing9', 'x', 0, 1); } catch (e) { threw = /no joint/.test(e.message); } ok(threw, 'an unknown joint is refused');
/* the built-in motions never leave the limits, even with a big swing */
m.limbs.legL = { motion: 'kick', amp: 2.5, speed: 1 }; let worst = 0; for (let t = 0; t < 6; t += .1) { const p = V.pose(m, { speed: 5, t }, { t }); for (const id of Object.keys(p.rots)) { const l = m.limits[id], r = p.rots[id]; for (const ax of ['x', 'y', 'z']) worst = Math.max(worst, l[ax][0] - r[ax], r[ax] - l[ax][1]); } } ok(worst <= 1e-9, 'every posed angle stays inside its joint limits (worst overshoot ' + worst + ')');
/* ---- painting ---- */
const head = V.newPart(m, { bone: 'head', size: [6, 6, 6], cell: 0.04 });
ok(V.paint(m, head, 0, 0, 0, 3) && V.count(head) === 1, 'painting one cell');
ok(!V.paint(m, head, 6, 0, 0, 3), 'painting outside the grid is refused (returns false)');
threw = false; try { V.paint(m, head, 0, 0, 0, 99); } catch (e) { threw = /not in the palette/.test(e.message); } ok(threw, 'a colour that is not in the palette is refused');
V.paint(m, head, 1, 2, 3, 5, { mirrorX: true }); ok(head.cells['1,2,3'] === 5 && head.cells['4,2,3'] === 5, 'mirror painting sets the matching cell on the other side');
V.erase(m, head, 1, 2, 3, { mirrorX: true }); ok(!head.cells['1,2,3'] && !head.cells['4,2,3'], 'erasing (with mirror) clears both');
/* ---- merging: a solid 4x3x2 colour block is ONE box; two colours are two ---- */
const p2 = V.newPart(m, { bone: 'chest', size: [8, 8, 8], cell: 0.05 }); V.fillBox(m, p2, [0, 0, 0], [3, 2, 1], 8); let bx = V.toBoxes(m, p2); ok(bx.length === 1 && near(bx[0].size[0], .2) && near(bx[0].size[1], .15) && near(bx[0].size[2], .1), 'a solid block of one colour merges into a single box of the right size');
V.fillBox(m, p2, [4, 0, 0], [5, 2, 1], 12); bx = V.toBoxes(m, p2); ok(bx.length === 2 && bx.every(b => b.bone === 'chest'), 'two colours give two boxes on the same bone');
V.paint(m, p2, 0, 0, 0, 0); ok(V.toBoxes(m, p2).length >= 2, 'a hole removes the single cell and the rest still covers everything');
const cover = V.toBoxes(m, p2).reduce((s, b) => s + b.size[0] * b.size[1] * b.size[2], 0); ok(near(cover, V.count(p2) * .05 ** 3, 1e-9), 'the boxes cover exactly the painted cells (no gaps, no overlap)');
/* ---- bake into sprite3d blocks, hand-placed blocks survive ---- */
const hand = m.blocks.length; const n = V.bake(m); ok(m.blocks.filter(b => b.from).length === n && m.blocks.length >= hand, 'bake adds the painted boxes'); const again = V.bake(m); ok(again === n && m.blocks.filter(b => b.from).length === n, 'baking twice does not duplicate boxes');
ok(m.blocks.filter(b => !b.from).length === hand, 'boxes placed by hand are kept'); ok(S.validate(m).ok !== false, 'the model is still a valid sprite3d model: ' + (S.validate(m).issues || []).join('; '));
/* ---- mirror a limb part ---- */
const arm = V.newPart(m, { bone: 'shoulderL', size: [3, 6, 3], pos: [-.4, 1.3, 0], cell: .04, name: 'Left arm' }); V.fillBox(m, arm, [0, 0, 0], [0, 5, 0], 4); const arm2 = V.mirrorPart(m, arm);
ok(arm2.bone === 'shoulderR' && near(arm2.pos[0], .4) && arm2.cells['2,0,0'] === 4 && !arm2.cells['0,0,0'], 'a left part mirrors to the right bone, position and cells'); threw = false; try { V.mirrorPart(m, head); } catch (e) { threw = /no left\/right partner/.test(e.message); } ok(threw, 'a centre part has no mirror partner');
/* ---- clips ---- */
const c = V.newClip(m, 'Big kick', 600, false); V.setKey(m, c, 0, 'hipL', { x: 0, y: 0, z: 0 }); V.setKey(m, c, 300, 'hipL', { x: -1.2, y: 0, z: 0 }); V.setKey(m, c, 600, 'hipL', { x: 0, y: 0, z: 0 });
ok(near(V.sample(m, c, 150).hipL.x, -0.6, 1e-9) && near(V.sample(m, c, 300).hipL.x, -1.2, 1e-9), 'a clip blends between keys');
V.setKey(m, c, 300, 'hipL', { x: -9, y: 0, z: 0 }); ok(V.sample(m, c, 300).hipL.x >= m.limits.hipL.x[0], 'a key beyond the limit is held at the limit'); ok(near(V.sample(m, c, 9999).hipL.x, 0), 'a non-looping clip holds its last pose');
const w = V.bakeMotion(m, 'walk', 8); ok(w.keys.length === 8 && m.clips.some(x => x.id === 'motion_walk'), 'a built-in motion bakes into a clip with 8 keys'); V.bakeMotion(m, 'walk', 8); ok(m.clips.filter(x => x.id === 'motion_walk').length === 1, 'baking again replaces, not duplicates');
/* ---- budget ---- */
const bg = V.budget(m, 'n64'); ok(bg.ok && bg.boxes === m.blocks.length, 'a small model fits the Nintendo 64 budget'); const big = model(); const bp = V.newPart(big, { bone: 'chest', size: [16, 16, 16] }); for (let i = 0; i < 16; i++) for (let j = 0; j < 16; j++) for (let k = 0; k < 16; k++) V.paint(big, bp, i, j, k, 1 + ((i + j + k) % 7)); V.bake(big); const bb = V.budget(big, 'n64'); ok(!bb.ok && /bigger blocks/.test(bb.warnings[0]), 'a model with too many boxes warns and says what to do'); ok(V.budget(big, 'pc').boxes === big.blocks.length && V.budget(big, 'pc').limit.boxes === 2000, 'PC has a much larger box budget');
threw = false; try { V.budget(m, 'atari'); } catch (e) { threw = /unknown platform/.test(e.message); } ok(threw, 'unknown platform is refused');
/* ---- RIG1 export round trip ---- */
const bin = V.exportRig(m), r = V.parseRig(bin);
ok(String.fromCharCode(...bin.slice(0, 4)) === 'RIG1' && r.joints.length === m.joints.length && r.boxes.length === m.blocks.length && r.clips.length === m.clips.length, 'RIG1: header counts match the model');
ok(r.joints[0].parent === -1 && r.joints[1].parent === 0, 'RIG1: the root has no parent and children point at it'); const kj = m.joints.findIndex(j => j.id === 'kneeL'); ok(r.joints[kj].lo[0] <= 0 && r.joints[kj].hi[0] === Math.round(m.limits.kneeL.x[1] * V.ANG), 'RIG1: joint limits are stored in 1/40 radian');
const b0 = m.blocks[0], rb = r.boxes[0]; ok(Math.abs(rb.x / 1000 - b0.pos[0]) < .001 && Math.abs(rb.w / 1000 - b0.size[0]) < .001, 'RIG1: box position and size are stored in millimetres');
const wk = r.clips.find(x => x.name === 'walk'); ok(wk && wk.keys.length >= 1 && wk.keys[0].rots.length === m.joints.length, 'RIG1: each key holds one rotation triple per joint (clip names are cut to 8 characters)');
const lim = V.parseRig(V.exportRig(m)).clips.every(c => c.keys.every(k => k.rots.every((t, ji) => t.every((v, a) => v >= r.joints[ji].lo[a] && v <= r.joints[ji].hi[a])))); ok(lim, 'RIG1: no stored angle is outside its joint limit');
threw = false; try { V.parseRig(Uint8Array.from([1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12])); } catch (e) { threw = /not a RIG1/.test(e.message); } ok(threw, 'a wrong file is refused');
ok(bin.length < 6000, 'a small character is small: ' + bin.length + ' bytes');
console.log('voxrig: ' + pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
