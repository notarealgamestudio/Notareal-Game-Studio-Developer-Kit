/* test_getaway.js - Getaway Valley: one open-world game built from six engines.
 * Checks the engine really plays each borrowed loop, that a template starts it, and that the studio and the
 * assistant can reach it (tab, capability, tools, build list). No browser, no emulator. */
const A = require('../kit/nrarcade.js'), G = require('../kit/nr3d_getaway.js'), Ph = require('../kit/nrphys.js');
require('../kit/nr3d.js'); require('../kit/nranim.js'); require('../kit/nrmoonlight.js'); require('../kit/nrwrestling64.js');
const T = require('../kit/nrtools.js'), NRScope = require('../kit/nrscope.js'), Templates = require('../kit/nrtemplates.js');
const fs = require('fs'), path = require('path');
let pass = 0, fail = 0; const ok = (c, m) => { c ? pass++ : (fail++, console.log('FAIL', m)); };
const ctxStub = () => ({
    fillStyle: '', font: '', textAlign: '', textBaseline: '', lineWidth: 1, strokeStyle: '',
    fillRect() { }, strokeRect() { }, fillText() { }, beginPath() { }, moveTo() { }, lineTo() { }, stroke() { },
    save() { }, restore() { }, rect() { }, clip() { }, drawImage() { },
    createImageData(w, h) { return { width: w, height: h, data: new Uint8ClampedArray(w * h * 4) }; }, putImageData() { }
});
const keys = {}; const press = (g, k) => { keys[k] = true; g.step(keys); keys[k] = false; g.step(keys); };
const mk = (cfg, seed) => A.create('getaway', cfg || G.DEFAULT(), { seed: seed || 5 });

/* 1. registered like every other mode */
ok(!!A.MODES.getaway && !!A.DEFAULTS.getaway && typeof A.getaway === 'function', 'getaway is an arcade mode with defaults and a factory');

/* 2. it runs and draws */
let g = mk();
for (let i = 0; i < 3; i++) g.step({});
g.draw(ctxStub());
ok(g.s.status === 'play' && g.s.places.length >= 6, 'a run starts on foot in a town with six places');

/* 3. the car uses the physics library's handling (Cruise / Richmond) */
const spec = Ph.vehicle(G.DEFAULT().car);
ok(Math.abs(spec.maxSpeed - Ph.vehicle('stallion').maxSpeed) < .001, 'the default car is a real handling-table car');
press(g, 'z');
ok(g.s.car.active === 1 && g.s.mode === 'car', 'Z at the garage gets into the car');
keys.ArrowUp = true; for (let i = 0; i < 120; i++) g.step(keys); keys.ArrowUp = false;
ok(Math.abs(g.s.p.speed) > 8, 'the car actually accelerates (' + g.s.p.speed.toFixed(1) + ' m/s)');
ok(Math.abs(g.s.p.speed) <= spec.maxSpeed + .5, 'the car respects the handling table top speed');

/* 4. the getaway job pays and raises heat, then the police come */
g = mk(); g.s.p.x = 0; g.s.p.z = 0; g.step({}); press(g, 'z');
ok(!!g.s.mission, 'a job is taken on the plaza');
const before = g.s.cash; g.s.p.x = g.s.mission.x; g.s.p.z = g.s.mission.z; g.step({});
ok(!g.s.mission && g.s.cash > before, 'reaching the marker pays the job');
ok(g.s.heat > 0 && g.s.cop.active === 1, 'finishing a job raises heat and sends the police');

/* 5. the diner shift (store-sim loop) pays for served customers */
g = mk(Object.assign(G.DEFAULT(), { job: { name: 'Plate', pay: 20, customers: 3, window: .45 } }));
g.s.p.x = 14; g.s.p.z = -14; g.step({}); press(g, 'z');
ok(g.s.mode === 'job' && g.s.job.left === 3, 'clocking in at the diner starts a shift');
const cash0 = g.s.cash;
for (let i = 0; i < 400 && g.s.mode === 'job'; i++) { if (i % 14 === 0) press(g, 'z'); else g.step({}); }
ok(g.s.mode === 'foot' && g.s.cash >= cash0, 'the shift finishes and pays (' + g.s.cash + ' from ' + cash0 + ')');

/* 6. the wrestling bout uses the Wrestling 64 move table */
const W = require('../kit/nrwrestling64.js'), jab = W.MOVES.find(m => m.id === 0), slam = W.MOVES.find(m => m.id === 7);
ok(G.MOVES[0].name === jab.name && G.MOVES[0].dmg === jab.dmg, 'the jab is the wrestling table\'s jab');
ok(G.MOVES[1].name === slam.name && G.MOVES[1].dmg === slam.dmg, 'the slam is the wrestling table\'s body slam');
g = mk(); g.s.p.x = 58; g.s.p.z = -58; g.step({}); press(g, 'z');
ok(g.s.mode === 'fight' && g.s.fight.foeHp > 0, 'Z at the gym starts the bout');
const cashF = g.s.cash;
for (let i = 0; i < 400 && g.s.mode === 'fight'; i++) { if (i % 20 === 0) press(g, 'z'); else g.step({}); }
ok(g.s.mode === 'foot' && g.s.cash !== cashF, 'the bout resolves (won or knocked out) and pays or costs cash');

/* 7. the farm uses Moonlight Holler's crops */
const moon = require('../kit/nrmoonlight.js');
ok(G.DEFAULT().crops[0].name === moon.DEFAULT.crops[0].name, 'the crops are Moonlight Holler\'s crops');
g = mk(); g.s.p.x = -60; g.s.p.z = -60; g.step({}); press(g, 'z'); press(g, 'z');
ok(g.s.farm.plots[0].crop && g.s.farm.plots[0].watered, 'Z plants and waters a crop');
g.s.farm.plots[0].grown = 99; const cashC = g.s.cash; press(g, 'z');
ok(g.s.cash > cashC && !g.s.farm.plots[0].crop, 'a grown crop harvests for cash');

/* 8. skate: ollie, flip, land, points; bank at the park */
g = mk(); g.step({});
g.s.p.board = 1; g.s.mode = 'skate';
press(g, 'z'); ok((g.s.p.y || 0) > 0, 'Z ollies the board');
press(g, 'x'); for (let i = 0; i < 110; i++) g.step({});
ok(g.s.skate.pts > 0, 'the flip lands and scores points (' + g.s.skate.pts + ')');
g.s.p.x = 58; g.s.p.z = 58; g.step({}); const cashS = g.s.cash; press(g, 'x');
ok(g.s.cash > cashS, 'the park pays out the trick points (X while on the board, so Z can still ollie)');

/* 9. the template starts a whole project */
const base = { meta: { title: 'Base' }, levels: [{ w: 10, h: 10, objects: [] }], sprites: {} };
const r = Templates.apply('getaway_valley', base, { title: 'Valley Test' });
ok(r && r.tab === 'getaway' && r.engine === 'arcade', 'the template opens on the Getaway tab');
ok(r.project.getaway && r.project.arcade.mode === 'getaway', 'the project carries the getaway data and the mode');
ok(r.project.meta.title === 'Valley Test', 'the template renames the game');
ok(!r.project.levels || !r.project.levels.length, 'the previous project\'s platformer levels are not kept');
ok(Templates.all().some(t => t.id === 'getaway_valley'), 'the named game is in the Templates list');

/* 10. the studio + assistant can reach it */
const root = path.join(__dirname, '..');
const ed = fs.readFileSync(path.join(root, 'editor/editor.js'), 'utf8'), tabFile = fs.readFileSync(path.join(root, 'editor/editor_getaway.js'), 'utf8');
ok(/function getawayTab/.test(tabFile), 'the Getaway tab exists');
ok(/getaway: getawayTab/.test(ed), 'the tab is wired into the editor');
ok(/data-tab="getaway"/.test(fs.readFileSync(path.join(root, 'editor/editor.html'), 'utf8')), 'the nav has the Getaway button');
ok(/nr3d_getaway\.js/.test(fs.readFileSync(path.join(root, 'editor/build_editor.py'), 'utf8')), 'the editor build carries the engine');
ok(/editor_getaway\.js/.test(fs.readFileSync(path.join(root, 'editor/build_editor.py'), 'utf8')), 'the editor build carries the tab');
ok(NRScope.engine(r.project) === 'getaway' && NRScope.show(r.project, 'getaway'), 'the workspace opens on the Getaway tab for this game');
ok(!NRScope.show(r.project, 'level'), 'the platformer level editor is not offered for it');

/* 11. assistant tools edit the same data */
let P = r.project; const ctx = () => ({ P: () => P, hooks: { markDirty: () => { } } });
let tr = T.run('getaway_data', {}, ctx());
ok(tr.ok && /car /.test(tr.msg), 'getaway_data reads the game');
tr = T.run('getaway_set', { path: 'goalCash', value: 900 }, ctx());
ok(tr.ok && P.getaway.goalCash === 900, 'getaway_set changes the goal');
tr = T.run('getaway_set', { path: 'crops.0.sell', value: 55 }, ctx());
ok(tr.ok && P.getaway.crops[0].sell === 55, 'getaway_set reaches nested crop data');
tr = T.run('getaway_set', { path: 'car', value: 'cheetah' }, ctx());
ok(tr.ok && P.getaway.car === 'cheetah', 'getaway_set changes the car');
tr = T.run('getaway_set', { path: 'nope.nope', value: 1 }, ctx());
ok(!tr.ok, 'an unknown path is refused, not invented');

console.log('test_getaway', pass + '/' + (pass + fail) + (fail ? ' FAILED' : ' pass'));
process.exit(fail ? 1 : 0);
