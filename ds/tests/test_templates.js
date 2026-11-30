/* Every template must keep its own engine. Applying a fighting, puzzle, world, arcade or music template over a
 * platformer used to leave the platformer's levels in the project, so Play and the preview fell back to 2D. */
const T = require('../kit/nrtemplates.js'), V = require('../kit/nrview.js');
let pass = 0, fail = 0;
const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL', m); } };

const base = {
    format: 'notareal-project', version: 2, console: 'ds', preset: 'side2d', style: 'classic',
    meta: { title: 'Base', author: 'Test', tagline: 'A base adventure', lives: 3, physics: { gravity: .1875, jump: 5, run: 1.25, runFast: 2.25, accel: .094, maxFall: 4 } },
    sprites: {
        hero: { image: '', w: 16, h: 24, frames: 4 }, walker: { image: '', w: 16, h: 16, frames: 2 },
        hopper: { image: '', w: 16, h: 16, frames: 2 }, flyer: { image: '', w: 16, h: 16, frames: 2 },
        coin: { image: '', w: 16, h: 16, frames: 2 }, goal: { image: '', w: 16, h: 16, frames: 2 },
        spring: { image: '', w: 16, h: 16, frames: 1 }, heart: { image: '', w: 16, h: 16, frames: 1 },
        check: { image: '', w: 16, h: 16, frames: 1 }
    },
    tileset: { image: '', cols: [0, 1, 2, 3], names: ['Empty', 'Grass', 'Platform', 'Spike'] },
    background: '', songs: [{ name: 'Theme', ch: [[60, 0, 0, 0], [0, 0, 0, 0]] }],
    levels: [{ name: 'Base level', w: 8, h: 4, map: [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], objects: [{ type: 'start', x: 2, y: 1 }] }],
    sfx: {}, cutscenes: [], timeline: []
};

const all = T.all();
ok(all.length >= 46, 'every template is present (' + all.length + ')');
const twoD = new Set(['platformer', 'puzzle_platformer', 'runner', 'collectathon2d', 'kids_first']);
const levelEngines = new Set(['side2d', 'race', 'fps3d']);
const arcadeEngines = new Set(['arcade', 'race', 'fps', 'skate', 'music', 'bracelet', 'godsim', 'coloring']);

for (const tpl of all) {
    let r;
    try { r = T.apply(tpl.id, base, { console: 'pc', title: tpl.id, seed: 7 }); }
    catch (e) { ok(false, tpl.id + ' threw: ' + e.message); continue; }
    const P = r.project || {};
    ok(!!P, tpl.id + ' returns a project');
    if (!P) continue;
    if (twoD.has(tpl.id)) ok(r.engine === 'side2d', tpl.id + ' is the 2D engine, not ' + r.engine);
    else ok(r.engine !== 'side2d', tpl.id + ' does not fall back to the 2D engine');
    if (!levelEngines.has(r.engine)) ok(!(P.levels && P.levels.length), tpl.id + ' did not inherit platformer levels');
    if (r.engine !== 'race') ok(!P.race, tpl.id + ' did not inherit race data');
    if (!arcadeEngines.has(r.engine)) ok(!P.arcade, tpl.id + ' did not inherit an arcade mode');
    if (r.engine !== 'world' && r.engine !== 'rpgmini') ok(!(P.world && P.world.maps && P.world.maps.length), tpl.id + ' did not inherit a world');
    if (r.engine !== 'fight') ok(!P.fight, tpl.id + ' did not inherit a fight');
    if (r.engine !== 'puzzle') ok(!P.puzzle, tpl.id + ' did not inherit a puzzle');
}

const kids = T.apply('kids_first', base, { console: 'pc', title: 'Kids' });
ok(kids.engine === 'side2d' && kids.project.genre === 'kids_first', 'kids-first is a 2D game, not a shoot-em-up');
for (const id of ['fighting', 'minigames', 'shmup', 'farm_sim']) {
    const P = T.apply(id, base, { console: 'ds', title: id }).project;
    ok(V.kind(P) !== '2d', id + ' preview is not the 2D engine (kind ' + V.kind(P) + ')');
}

console.log('template tests ' + pass + ' pass ' + fail + ' fail');
process.exit(fail ? 1 : 0);
