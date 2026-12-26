/* test_world_games.js - the music game and the bracelet game are 3D world DS games.
 * The Hollow (areas, rivals, sigils) and Friendship Town (districts, 52 people, shops, events,
 * commissions, rivals, chapters) must be editable, and each must build into a W3DW level the prebuilt
 * world3d engine walks: buildings, people, pickups, a spawn inside the map, and no silent truncation. */
'use strict';
const path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
const H = require('../kit/nrnorthmemphis.js');
const E = require('../kit/nrlifeedit.js');
const W3 = require('../kit/nrworld3d.js');
const Arcade = require('../kit/nrarcade.js');
require('../kit/nr3d_sandbox.js');
const LIFE = require('../kit/nrlife.js');
const B = require('../kit/nrbracelet.js');
const T = require('../kit/nrtemplates.js');
const base = require('../examples/lakewood_run.json');

let pass = 0, fail = 0;
const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };

/* the W3DW section: block magic NRGDATA1, count u32 at 16, entries at 20 (id, off, size) */
function section(block, id) {
    const v = new DataView(block.buffer, block.byteOffset, block.byteLength), n = v.getUint32(16, true);
    for (let i = 0; i < n; i++) { const p = 20 + i * 12, sid = String.fromCharCode(block[p], block[p + 1], block[p + 2], block[p + 3]); if (sid === id) return { at: v.getUint32(p + 4, true), size: v.getUint32(p + 8, true) }; }
    return null;
}
function header(block) {
    const s = section(block, 'W3DW'), v = new DataView(block.buffer, block.byteOffset + s.at, s.size);
    return { mode: v.getUint8(0), boxes: v.getUint16(2, true), ents: v.getUint16(4, true), weapons: v.getUint8(6), etypes: v.getUint8(7), spawn: [v.getInt16(8, true) / 8, v.getInt16(10, true) / 8], half: v.getInt16(14, true) / 8, sky0: v.getUint16(16, true), sky1: v.getUint16(18, true), ground: v.getUint16(20, true), goal: v.getUint16(28, true), title: String.fromCharCode(...Array.from({ length: 32 }, (_, i) => v.getUint8(32 + i))).replace(/\0+$/, '') };
}
const build = level => W3.build({ arcade: { mode: 'sandbox3d', cfg: { title: 'Test World' } }, level3d: level, genre: 'platformer_3d' });

/* ---------------- The Hollow ---------------- */
const C = H.defaults();
ok(C.areas.length === 8 && C.rivals.length === 6 && C.sigils.length === 6, 'the Hollow ships 8 areas, 6 rivals and 6 sigils');
ok(C.areas.filter(a => a.kind === 'gig').length === 1 && C.areas.filter(a => a.kind === 'studio').length === 1, 'the map has a studio and a gig venue');
const hl = H.level(C);
ok(hl.objs.filter(o => o.t === 'npc').length >= 6, 'every rival stands in the world as a person');
ok(hl.objs.filter(o => o.t === 'star').length >= 2 && hl.objs.some(o => o.t === 'enemy'), 'quest areas hold sigils and battle areas hold enemies');
ok(Math.abs(hl.spawn.x) <= hl.half && Math.abs(hl.spawn.z) <= hl.half, 'the Hollow spawn is inside the map');
const hb = build(hl), hs = header(hb.block);
ok(hb.stats.boxes > 15 && hs.boxes === hb.stats.boxes, 'the Hollow packs its buildings and props (' + hs.boxes + ' boxes)');
ok(hs.ents === hb.stats.entities && hs.ents >= 15, 'the Hollow packs people and pickups (' + hs.ents + ' entities)');
ok(hs.mode === 0 && hb.block[0] === 78 && hs.title === 'TEST WORLD', 'the W3DW header is a sandbox 3D world with the project title');
const rgb15 = c => (c[0] >> 3) | (c[1] >> 3) << 5 | (c[2] >> 3) << 10 | 0x8000;
ok(hs.sky0 === rgb15(hl.sky[0]) && hs.sky1 === rgb15(hl.sky[1]) && hs.ground === rgb15(hl.ground), 'the Hollow world look is packed into the W3DW header (sky and ground)');

/* editing the Hollow content reaches the world */
const P1 = {};
let c1 = H.set(P1, C);
c1.areas[1].name = 'Carnival Row';
c1.areas[1].kind = 'gig';
c1.areas[1].objective.name = 'Carnival Anthem';
c1.areas[1].open = 33;
c1.areas[1].sigil = 'sixfold_seal';
c1.rivals[0].area = 'strip';
c1.rivals[0].reward.cash = 777;
c1.rivals[0].name = 'The Barker';
H.set(P1, c1);
ok(H.content(P1).areas[1].name === 'Carnival Row' && H.content(P1).rivals[0].reward.cash === 777, 'edits to areas and rivals are kept on the project');
const lv2 = H.level(H.content(P1)), hc2 = H.campaign(H.content(P1));
ok(lv2.objs.filter(o => o.t === 'npc').length === 10, 'a moved rival and a new gig venue add their people to the 3D world');
const gate2 = hc2.areas.find(a => a.id === 'strip');
ok(gate2.requires.respect === 33 && gate2.requires.sigils.includes('sixfold_seal') && gate2.objectives[0].name === 'Carnival Anthem', 'edited respect, sigil and track name are the gate and objective the campaign reads');
ok(lv2.objectives.find(o => o.area === 'strip').name === 'Carnival Anthem' && lv2.gates.find(g => g.area === 'strip').respect === 33, 'the edited track and gate reach the level the ROM packs');
const lv2h = header(build(lv2).block);
ok(lv2h.goal === lv2.objectives.length && lv2h.goal === 7, 'the ROM goal follows the edited objective list');
const dup = H.fix({ areas: [{ id: 'x', name: 'A' }, { id: 'x', name: 'B' }] });
const cBoss = H.defaults(); cBoss.rivals.find(r => r.id === 'warden').name = 'The Curator';
const lb = H.level(cBoss);
ok(lb.boss.name === 'THE CURATOR' && lb.etypes[3].name === 'THE CURATOR', 'renaming the final rival renames the boss in the level and the packed enemy table');
ok(dup.areas.length === 2 && dup.areas[1].id !== 'x', 'duplicate area ids are repaired, not dropped');
ok(H.validate({ areas: [], rivals: [] }).errors.length >= 2, 'a map with no areas or rivals is refused with a reason');

/* ---------------- Friendship Town ---------------- */
const life = E.seed(7), st = E.stats(life);
ok(st.districts === 8 && st.npcs === 52 && st.comps >= 300 && st.patterns >= 100, 'the town ships 8 districts, 52 people, 300+ parts and 100+ patterns');
ok(st.types === 28 && st.venues === 6 && st.commissions === 7 && st.rivals === 6 && st.chapters === 8 && st.endings === 8, 'the plan tables are all there (28 types, 6 business stages, 7 commissions, 6 rivals, 8 chapters, 8 endings)');
const tl = E.level(life);
ok(tl.objs.filter(o => o.t === 'npc').length === 52, 'all 52 people stand in the 3D town');
ok(tl.objs.filter(o => o.t === 'star').length === 8, 'each district has its gathering spot');
ok(tl.objs.filter(o => o.t === 'building').length >= 24, 'every district plaza has its venue and shops');
const tb = build(tl), ts = header(tb.block);
ok(hs.half === 96 && ts.half === 96, 'both worlds use the same 192m map size');
ok(ts.boxes === 48 && ts.ents === 61 && tb.warnings.length === 0, 'the town packs 48 boxes and all 61 entities (52 people, 8 designs, the final rival) with no truncation warning');

/* editing the town reaches the sim and the world level */
const P2 = {};
const L2 = E.ensure(P2);
L2.districts[0].n = 'Maple Square';
L2.npcs[0].n = 'Nova Reyes';
L2.npcs[0].home = 'arts';
L2.venues[1].rent = 45;
E.set(P2, L2);
ok(E.get(P2).districts[0].n === 'Maple Square' && E.get(P2).npcs[0].n === 'Nova Reyes', 'district and person edits are kept');
const G = LIFE.create({ life: E.get(P2) }, 7);
ok(G.world.districts[0].n === 'Maple Square', 'the life sim walks the renamed district');
ok(G.world.npcs.some(n => n.n === 'Nova Reyes'), 'the renamed person is in the sim roster');
ok(E.tables(E.get(P2)).VENUES[1].rent === 45 && G.world.districts.length === 8, 'the edited rent reaches the business table');
const res2 = E.resolve(E.get(P2), 7);
ok(res2.world.districts[0].n === 'Maple Square' && res2.tables.VENUES[1].rent === 45, 'one repair feeds both the sim world and its tables');
E.get(P2).districts[0].design = 'Maple leaf design';
E.set(P2, E.get(P2));
ok(E.level(E.get(P2)).objectives[0].name === 'Maple leaf design', 'an edited design name reaches the 3D level objective');
const best = E.get(P2).rivals.slice().sort((a, b) => b.skill - a.skill)[0]; best.n = 'Maison Marchand';
ok(E.level(E.get(P2)).etypes[3].name === 'MAISON MARCHAND', 'renaming the best jeweler renames the final rival the town ROM packs');
const tm = build(E.level(E.get(P2))), tms = header(tm.block);
ok(tms.ents === 61 && tms.boxes === 48, 'the edited town still builds a complete 3D level');
/* the bead bench is the same town: parts, people and story come from Friendship Town */
const benchLife = E.seed(7);
benchLife.chapters[0].n = 'Town chapter one';
benchLife.npcs[0].n = 'Nova Reyes';
const bench = B.seed({ bracelet: { cfg: { seed: 7 }, life: benchLife } });
ok(bench.chapters[0].n === 'TOWN CHAPTER ONE', 'the exported bench chapters come from the town data');
ok(bench.customers.some(c => /NOVA REYES/.test(c.n)), 'the exported bench customers are the town people');


/* ---------------- a full win path exists in each level ---------------- */
const hw = H.simulate(C), hcamp = H.campaign(C);
ok(hw.ok && hw.objectives === 7 && hw.steps.filter(x => x.what === 'rival').length === 6, 'The North Memphis campaign can be finished: 6 rival battles, 7 objectives and the Warden');
ok(hw.steps.some(x => x.what === 'final' && x.won), 'the final rival is beaten at the end of the winning route');
ok(hw.steps.every((step, i, arr) => i === 0 || arr.findIndex(x => x.area === step.area) <= i), 'the winning route visits the areas in gate order');
ok(hcamp.objectives.length === 7 && hcamp.objectives.filter(o => o.kind === 'track').length === 6 && hcamp.objectives.some(o => o.kind === 'seal'), 'the objectives are six tracks plus the Sixth Seal, not anonymous stars');
ok(hcamp.finalRival && hcamp.finalRival.name === 'The Warden', 'the final rival is a named end boss');
const hg = hcamp.areas.filter(a => a.requires.respect > 0 || a.requires.sigils.length);
ok(hg.length === 3 && hg.find(a => a.id === 'north').requires.sigils.includes('sixfold_seal'), 'Rooftop, Radio and North Memphis are gated by respect and sigils');
ok(!H.canEnter({ respect: 999, sigils: [] }, hcamp.areas.find(a => a.id === 'north')), 'respect alone cannot open North Memphis: the Sixfold Seal is required');
ok(!H.canEnter({ respect: 0, sigils: ['sixfold_seal'] }, hcamp.areas.find(a => a.id === 'rooftop')), 'a sigil alone cannot open a respect gate');
const noGhost = H.content(C); noGhost.rivals = noGhost.rivals.filter(r => r.id !== 'ghost');
const dead = H.simulate(noGhost);
ok(!dead.ok && dead.stuck.some(x => x.area === 'north'), 'removing the sigil source makes the end unreachable and the test says why');
ok(hl.objectives.length === 7 && hl.objs.filter(o => o.t === 'star').length === 7 && hl.objs.filter(o => o.t === 'boss').length === 1, 'the level places exactly the 7 named objectives and the final rival');
const hlh = header(build(hl).block);
ok(hlh.goal === 7 && hlh.etypes === 4 && hlh.weapons === 1, 'the level goal is the 7 objectives, with a real boss enemy type and a starting weapon');

const tw = E.simulate(life), tcamp = E.campaign(life);
ok(tw.ok && tw.objectives === 8 && tw.state.designs.length === 8, 'the Friendship Town campaign can be finished: 8 designs and the final contest');
ok(tw.steps.some(x => x.what === 'final contest' && x.won), 'the final contest (highest-skill rival) is won at the end of the winning route');
ok(tcamp.objectives.every(o => o.kind === 'design') && tcamp.finalRival && tcamp.finalRival.skill >= 8, 'the objectives are the eight named designs and the final rival is the best jeweler');
const tg = tcamp.districts.filter(d => d.requires.rep > 0);
ok(tg.length === 2 && tg.some(d => d.requires.rep === 25) && tg.some(d => d.requires.rep === 60), 'the Fashion District (25) and Jewelry Row (60) are reputation gates');
ok(!E.canEnter({ rep: 59 }, tcamp.districts.find(d => d.id === 'row')) && E.canEnter({ rep: 60 }, tcamp.districts.find(d => d.id === 'row')), 'Jewelry Row opens exactly at 60 reputation, not before');
const locked = E.fix(E.seed(7)); locked.districts.find(d => d.id === 'row').open = 999;
const tdead = E.simulate(locked);
ok(!tdead.ok && tdead.stuck.some(x => x.district === 'row'), 'a gate that can never open leaves the final contest unreachable and is reported');
ok(tl.objectives.length === 8 && tl.objs.filter(o => o.t === 'star').length === 8 && tl.objs.filter(o => o.t === 'boss').length === 1, 'the town level places exactly the 8 designs and the final rival');
const tlh = header(build(tl).block);
ok(tlh.goal === 8 && tlh.etypes === 4 && tlh.weapons === 1, 'the town goal is the 8 designs, with a real boss enemy type and a starting weapon');

/* ---------------- templates start as 3D worlds ---------------- */
const rm = T.apply('music_maker', base, { title: 'Hollow Test', theme: 'space', levels: 1 });
ok(rm.engine === 'music' && rm.project.arcade && rm.project.arcade.mode === 'sandbox3d' && rm.project.level3d.goal === 7 && rm.project.level3d.objectives.length === 7, 'a music project is created as the 7-objective 3D world with the song in it');
const rb = T.apply('crafting_sim', base, { title: 'Town Test', console: 'ds', levels: 1 });
ok(rb.engine === 'bracelet' && rb.project.level3d && rb.project.level3d.objs.filter(o => o.t === 'npc').length === 52, 'a DS bracelet project is created as the 3D town with all its people');
ok(rb.project.bracelet.life && rb.project.arcade && rb.project.arcade.mode === 'sandbox3d', 'the bracelet project keeps its editable life data next to the 3D level');
const rp = T.apply('crafting_sim', base, { title: 'Town PC', console: 'pc', levels: 1 });
ok(rp.project.arcade.mode === 'life3d' && rp.project.arcade.cfg.life && rp.project.arcade.cfg.life.npcs.length === 52, 'the PC / Xbox life sim is handed the same editable town');

/* ---------------- the browser Play / Test preview runs the same project level ---------------- */
const previewOf = level => Arcade.create('sandbox3d', { level3d: level, goalStars: level.goal }, { seed: 7 });
const hpv = previewOf(hl);
ok(hpv.s.goal === 7 && hpv.s.starList.length === 7 && hpv.s.starList[0].name === 'Track 1 - Strip Sessions', 'Play builds the Hollow preview from the level, with all 7 named tracks');
ok(hpv.s.king.dead === 1 && hpv.s.npcs.some(n => n.name === 'The Memphis Ghost'), 'the preview hides the sandbox king and shows the Hollow rivals by name');
hpv.step({ ArrowUp: true });
ok(hpv.s.t > 0, 'the Hollow preview steps with the same movement keys');
const tpv = previewOf(tl);
ok(tpv.s.goal === 8 && tpv.s.starList.length === 8 && tpv.s.starList[0].name === 'Friendship Square design', 'Play builds the town preview with the 8 named designs');
ok(tpv.s.king.dead === 1 && tpv.s.npcs.length === 40 && tpv.s.npcs[0].name === 'Maya Flores', 'the town preview shows its people (capped at 40 by the browser sandbox) and no sandbox king');

/* the world look, building style, people look and hero look are editable data, not hard-coded art */
ok(hl.sky.length === 2 && hl.ground.length === 3 && hl.hp === 100, 'the Hollow level packs its own sky, ground and health from the world look');
const hbuild = hl.objs.find(o => o.t === 'building'), hrival = hl.objs.find(o => o.t === 'npc' && o.name === 'DJ Phantom');
ok(hbuild.skin === 'plain' && hbuild.poster === undefined && hbuild.roof === undefined, 'Hollow buildings carry their editable skin/poster/roof fields');
ok(hrival && hrival.look === 'man_old' && hrival.sex === 'm' && hrival.outfit === 'shirt', 'Hollow rivals carry their editable look, sex, role, body and outfit');
const hlook = H.defaults(); hlook.world = Object.assign({}, hlook.world, H.WORLDS.blacklight, { preset: 'blacklight' });
const hdark = H.level(hlook);
ok(hdark.sky[0][0] === 9 && hdark.sky[1][2] === 90, 'a Hollow world preset changes the packed sky colours');
ok(tl.sky.length === 2 && tl.ground.length === 3 && tl.hp === 100, 'the town level packs its own sky, ground and health from the world look');
const tbuild = tl.objs.find(o => o.t === 'building'), tnpc = tl.objs.find(o => o.t === 'npc' && o.name === 'Maya Flores');
ok(tbuild.skin === 'plain', 'town buildings carry their editable skin/poster/roof fields');
ok(tnpc && tnpc.look && tnpc.sex === 'f' && tnpc.role && tnpc.outfit, 'town people carry their editable look, sex, role, body and outfit');
const tlook = E.seed(7); tlook.world = Object.assign({}, tlook.world, E.WORLDS.runway, { preset: 'runway' });
ok(E.level(tlook).sky[0][0] === 26, 'a town world preset changes the packed sky colours');

/* an uploaded wall picture becomes its average colour in the console data block (no texture support in the prebuilt engine) */
const artWallLevel = {
    half: 30, spawn: { x: 0, z: -20 },
    facades: { art_1: { name: 'Test wall', src: '', col: [12, 80, 200] } },
    objs: [{ t: 'building', x: 0, z: 0, w: 8, d: 8, h: 10, skin: 'art_1', col: [1, 2, 3] }]
};
const artWall = build(artWallLevel);
const artSec = section(artWall.block, 'W3DW'), artView = new DataView(artWall.block.buffer, artWall.block.byteOffset + artSec.at, artSec.size);
ok(artView.getUint16(80 + 12, true) === rgb15([12, 80, 200]), 'an uploaded wall picture packs its average colour, not the unrelated building colour');
ok(artWall.warnings.some(w => /average colour/.test(w)), 'the console build says the wall picture became an average colour');
const softWall = W3.build({ arcade: { mode: 'frontier3d', cfg: { title: 'Soft world' } }, level3d: artWallLevel });
ok(!softWall.warnings.some(w => /average colour/.test(w)), 'a soft-rendered mode that does not pack level3d gets no wall-picture warning');

console.log(`3D world games: ${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
