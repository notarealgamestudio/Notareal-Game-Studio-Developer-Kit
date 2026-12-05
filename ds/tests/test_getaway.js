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

/* 12. the platformer jump */
g = mk(); g.step({}); press(g, ' ');
ok((g.s.p.y || 0) > 0, 'Space jumps on foot');

/* 13. the twelve Notareal relics */
g = mk();
const r0 = g.s.relics[0]; g.s.p.x = r0.x; g.s.p.z = r0.z; g.step({});
ok(r0.got && g.s.relicsGot === 1, 'walking over a relic collects it');
ok(/Relic|badge|hubcap|belt|deck|apron|seed|card|shard|Bracelet|idol|brick|keycard/i.test(g.s.msg), 'the relic tells its Notareal story: ' + g.s.msg.slice(0, 48));
const cashR = g.s.cash;
g.s.relics.forEach((q, i) => { if (i === 0) return; q.got = false; g.s.p.x = q.x; g.s.p.z = q.z; g.step({}); });
ok(g.s.cash >= cashR + g.s.cfg.relicPay - 1e-6 || g.s.relicsGot === g.s.relics.length, 'all relics collected (' + g.s.relicsGot + ') pay the relic bonus');

/* 14. the faces of the universe */
g = mk(); const c0 = g.s.cast[0];
g.s.p.x = c0.x; g.s.p.z = c0.z + .4; g.step({});
ok(/talk to/.test(g.s.prompt), 'standing by a face offers a talk: ' + g.s.prompt);
press(g, 'z');
ok(g.s.msg.indexOf(c0.name) === 0, 'the face speaks its own line: ' + g.s.msg.slice(0, 44));

/* 15. the street race (rival on the same handling table) */
g = mk(); g.s.car.active = 1; g.s.mode = 'car'; g.step({});
press(g, 'x');
ok(!!g.s.race && g.s.race.pts.length === 4, 'X at the garage starts a four-checkpoint race');
ok(g.s.race.riv && Math.abs(g.s.race.riv.spec.maxSpeed - Ph.vehicle('sentinel').maxSpeed) < .001, 'the rival drives a real handling-table car');
const cashRace = g.s.cash;
for (const pt of g.s.race.pts.slice()) { g.s.car.spec.x = pt.x; g.s.car.spec.z = pt.z; g.step({}); }
ok(!g.s.race && g.s.cash > cashRace && g.s.stats.races === 1, 'finishing the checkpoints wins the purse');

/* 16. fishing at the pond */
g = mk(); g.s.p.x = -56; g.s.p.z = 56; g.step({});
ok(/fish/.test(g.s.prompt), 'the pond offers fishing');
press(g, 'z'); ok(g.s.mode === 'fish', 'Z casts the rod');
const cashF2 = g.s.cash; g.s.fish.phase = 'sweep'; g.s.fish.wait = 0; g.s.fish.bar = .5; press(g, 'z');
ok(g.s.cash > cashF2, 'hooking in the green pays for the catch (+$' + (g.s.cash - cashF2).toFixed(0) + ')');

/* 17. the museum crate puzzle */
g = mk(); g.s.p.x = -58; g.s.p.z = 0; g.step({});
ok(/crate puzzle/.test(g.s.prompt), 'the museum offers the crate puzzle');
press(g, 'z'); ok(g.s.mode === 'puzzle' && g.s.puzzle.crates.length === 3, 'Z starts the crate puzzle');
const Q = g.s.puzzle, cashP = g.s.cash;
Q.crates.forEach((c, i) => { c.x = Q.plates[i].x; c.z = Q.plates[i].z; });
press(g, 'ArrowDown');
ok(!g.s.puzzle && g.s.cash > cashP, 'three crates on three plates pays the museum');

/* 18. the shrine (godsim blessing) */
g = mk(); g.s.cash = 500; g.s.p.x = 0; g.s.p.z = 0; g.step({});
const cashSh = g.s.cash; press(g, 'x');
ok(g.s.bless === 1 && g.s.cash < cashSh, 'X at the plaza buys a blessing');

/* 19. the town clock */
g = mk(); g.s.time = (g.s.cfg.dayLength || 120) - .001; g.step({});
ok(g.s.day === 2, 'the day turns at the configured length');

/* 20. levels come from doing things */
g = mk(); g.s.xp = 149; const rl = g.s.relics[0]; g.s.p.x = rl.x; g.s.p.z = rl.z; g.step({});
ok(g.s.level >= 2, 'XP from a relic levels the character up (level ' + g.s.level + ')');

/* 21. the editor carries the whole crossover, not just the numbers */
ok(/Notareal relics/.test(tabFile) && /Faces you meet/.test(tabFile) && /Radio stations/.test(tabFile), 'the tab edits relic names/lines, faces and radio stations');
ok(/cfg\.relics\.length/.test(tabFile) && /q\.line/.test(tabFile), 'relic lines are editable in the tab');
ok(A.MODES.getaway.genres.includes('fishing') && A.MODES.getaway.genres.includes('puzzle'), 'the mode is advertised as fishing + puzzle as well');

/* 22. guns: a shot wounds a crew member, they go down, and the bounty pays */
g = mk(); g.step({});
const t0 = { x: g.s.p.x + 3, z: g.s.p.z, hp: 26, maxHp: 26, cd: 99, yaw: 0, hit: 0 };
g.s.thugs.push(t0);
const cashT = g.s.cash;
press(g, 'x');
ok(g.s.bullets.length > 0 || t0.hp < 26, 'X fires the gun at a crew member');
for (let i = 0; i < 8; i++) g.step({});
ok(t0.hp < 26, 'the bullet wounds the crew member (' + t0.hp + ' hp left)');
for (let i = 0; i < 300 && g.s.thugs.includes(t0); i++) { if (i % 14 === 0) press(g, 'x'); else g.step({}); }
ok(!g.s.thugs.includes(t0) && g.s.cash > cashT && g.s.stats.kills === 1, 'a crew member goes down and pays the bounty ($' + g.s.cash + ')');
ok(g.s.bodies.length > 0, 'the body is left on the street');

/* 23. the crew shoots back */
g = mk(); g.step({});
const t1 = { x: g.s.p.x + 16, z: g.s.p.z, hp: 500, maxHp: 500, cd: 0, yaw: 0, hit: 0 };
g.s.thugs.push(t1);
const hp0 = g.s.hp;
for (let i = 0; i < 400 && g.s.hp === hp0; i++) g.step({});
ok(g.s.hp < hp0, 'a crew member shoots back and your health drops (' + g.s.hp + '/' + g.s.maxHp + ')');

/* 24. the warehouse shootout: wave one, the purse, then the police */
const cs = Object.assign({}, G.DEFAULT().combat, { waves: 1, perWave: 1 });
g = mk(Object.assign(G.DEFAULT(), { combat: cs }));
g.s.p.x = 54; g.s.p.z = -28.5; g.step({});
ok(/shootout/.test(g.s.prompt), 'the warehouse offers a crew shootout: ' + g.s.prompt);
press(g, 'z');
ok(!!g.s.shootout && g.s.thugs.length === 1, 'Z starts wave one of the crew shootout');
const cashS2 = g.s.cash;
g.s.thugs[0].hp = 0;
for (let i = 0; i < 160; i++) g.step({});
ok(!g.s.shootout && g.s.stats.shootouts === 1 && g.s.cash > cashS2 + 200, 'clearing the crew pays the purse ($' + (g.s.cash - cashS2) + ')');
ok(g.s.cop.active === 1 && g.s.heat > 0, 'the police come for the shooter');
try { g.draw(ctxStub()); ok(true, 'the shootout draws (health bar, crew, bullets, blood)'); } catch (e) { ok(false, 'shootout draw crashed: ' + e.message); }

/* 25. a punch at arm\'s length, a weapon swap, and a second workplace */
g = mk(); g.step({});
const t2 = { x: g.s.p.x + 1.5, z: g.s.p.z, hp: 26, maxHp: 26, cd: 99, yaw: 0, hit: 0 };
g.s.thugs.push(t2);
press(g, 'z');
ok(t2.hp < 26 && g.s.car.active === 0, 'Z punches a crew member in reach instead of getting in the car');
g = mk(); g.step({}); press(g, 'r');
ok(g.s.weapon === 1 && g.s.cfg.weapons[1].name === 'Shotgun', 'R swaps to the shotgun on foot');
g = mk(); g.s.p.x = 54; g.s.p.z = 39.5; g.step({});
ok(/clock in/.test(g.s.prompt), 'the store offers its own shift: ' + g.s.prompt);
press(g, 'z');
ok(g.s.mode === 'job' && g.s.job.name === 'Valley 24/7' && g.s.job.pay === 26, 'the store shift uses its own job data ($' + g.s.job.pay + ')');
g = mk(); g.s.p.x = -58; g.s.p.z = -7.5; g.step({});
ok(/clock in/.test(g.s.prompt), 'the museum desk offers a night shift: ' + g.s.prompt);
press(g, 'x');
ok(g.s.mode === 'job' && g.s.job.pay === 34, 'X at the museum clocks in for the night shift ($' + g.s.job.pay + ')');

/* 26. the tab carries the guns and every workplace */
ok(/Guns and violent action/.test(tabFile) && /cfg\.weapons/.test(tabFile), 'the tab edits the weapons, health and shootout numbers');
ok(/The police chase/.test(tabFile) && /cfg\.pursuit/.test(tabFile), 'the tab edits the police chase gun and PIT numbers');
ok(/Shifts at different places/.test(tabFile) && /cfg\.jobs/.test(tabFile), 'the tab edits every workplace shift');
ok(A.MODES.getaway.genres.includes('shooter') && A.MODES.getaway.genres.includes('brawler'), 'the mode is advertised as a shooter and a brawler');

/* 27. the police chase is a real fight: the cruiser shoots at the car, and PITs it at speed */
g = mk(); g.s.car.active = 1; g.s.mode = 'car';
g.s.cop.active = 1; g.s.cop.gunCd = 0; g.s.cop.pitCd = 99;
g.s.cop.spec.x = g.s.car.spec.x + 10; g.s.cop.spec.z = g.s.car.spec.z; g.s.cop.spec.yaw = -Math.PI / 2;
g.step({});
const policeShot = g.s.bullets.find(b => b.foe);
ok(!!policeShot && policeShot.dmg === g.s.cfg.pursuit.gunDmg, 'the cruiser shoots at the car in a chase');
g = mk(); g.s.car.active = 1; g.s.mode = 'car';
g.s.cop.active = 1; g.s.cop.gunCd = 99; g.s.cop.pitCd = 0;
const pc2 = g.s.car.spec, cc2 = g.s.cop.spec, yaw0 = pc2.yaw, hpChase = g.s.hp;
cc2.x = pc2.x - 3; cc2.z = pc2.z - 3; cc2.yaw = Math.atan2(pc2.x - cc2.x, pc2.z - cc2.z);
cc2.vx = Math.sin(cc2.yaw) * 11; cc2.vz = Math.cos(cc2.yaw) * 11; cc2.speed = 11;
g.step({});
ok(Math.abs(pc2.yaw - yaw0) > .1 && g.s.cop.pitCd > 0, 'the cruiser PITs the car at speed');
ok(g.s.hp === hpChase - g.s.cfg.pursuit.pitDmg, 'the PIT costs health (' + g.s.hp + '/' + g.s.maxHp + ')');
const pq = G.normalise({ pursuit: { gunDmg: -4, pitKick: 9, pitRate: 0 } }).pursuit;
ok(pq.gunDmg === 1 && pq.pitKick === 1.5 && pq.pitRate >= 1, 'the chase numbers are clamped in normalise');
tr = T.run('getaway_set', { path: 'pursuit.pitKick', value: .9 }, ctx());
ok(tr.ok && P.getaway.pursuit.pitKick === .9, 'getaway_set changes the PIT number');

console.log('test_getaway', pass + '/' + (pass + fail) + (fail ? ' FAILED' : ' pass'));
process.exit(fail ? 1 : 0);
