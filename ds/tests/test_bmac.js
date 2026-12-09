/* BMAC GOES TO WAR data writer: kit/nrbmac.js defaults match the engine tables, and the engine's own C reader (bm_block.h) applies what the kit writes. */
const cp = require('child_process'), fs = require('fs'), os = require('os'), path = require('path'), assert = require('assert');
const B = require('../kit/nrbmac.js');
let n = 0; const ok = (c, m) => { assert(c, m); n++; };
const exe = path.join(fs.mkdtempSync(path.join(os.tmpdir(), 'bm-')), 'dump');
cp.execFileSync('cc', ['-std=gnu99', '-o', exe, path.join(__dirname, 'bmac_dump.c')]);
const run = blk => { const f = exe + '.bin'; if (blk) fs.writeFileSync(f, Buffer.from(blk)); return JSON.parse(cp.execFileSync(exe, blk ? [f] : []).toString()); };
const near = (a, b, t = 0.0051) => Math.abs(a - b) <= t;
const base = run(); delete base.applied;
ok(JSON.stringify(base) === JSON.stringify(B.DEFAULTS), 'kit defaults are the engine tables (run tools/gen_bmac_defaults.js if this fails)');
let r = run(B.build({}).block); ok(r.applied === 3, 'default block applies all three sections');
ok(r.weapons.every((w, i) => near(w.dmg, base.weapons[i].dmg) && w.rate === base.weapons[i].rate && w.mag === base.weapons[i].mag && near(w.range, base.weapons[i].range, 0.06)) && r.etypes.every((e, i) => e.hp === base.etypes[i].hp && near(e.speed, base.etypes[i].speed, 0.0006)), 'the default block changes nothing in the engine');
const P = { bmac: { weapons: [{}, { dmg: 5.5, mag: 99, reserve: 500, rate: 9, range: 60 }], etypes: [{ hp: 20, speed: 0.05, name: 'rebel' }], missions: [{ soldiers: 3, heavies: 0 }, { scavs: 9 }] } };
r = run(B.build(P).block);
ok(near(r.weapons[1].dmg, 5.5) && r.weapons[1].mag === 99 && r.weapons[1].reserve === 500 && r.weapons[1].rate === 9 && near(r.weapons[1].range, 60, 0.06), 'an edited gun reaches the engine');
ok(r.etypes[0].hp === 20 && near(r.etypes[0].speed, 0.05, 0.0006), 'an edited enemy reaches the engine');
ok(r.missions[0].soldiers === 3 && r.missions[0].heavies === 0 && r.missions[1].scavs === 9 && r.missions[1].soldiers === base.missions[1].soldiers, 'edited mission counts reach the engine and the rest stay');
ok(r.weapons[2].dmg === base.weapons[2].dmg && r.weapons[0].dmg === 0, 'untouched guns and the fists are unchanged');
const wild = B.build({ bmac: { weapons: [{}, { dmg: 1e9, mag: -5, rate: 0 }], etypes: [{ hp: 0 }], missions: [{ soldiers: 999 }] } }); r = run(wild.block);
ok(r.weapons[1].mag === 0 && r.weapons[1].rate === 0 && r.weapons[1].dmg <= 99.99 && r.etypes[0].hp === 1 && r.missions[0].soldiers === 30, 'wild values are clamped on both sides');
ok(B.fix({ bmac: { etypes: [{ name: 'a very long enemy name' }] } }).etypes[0].name.length <= 12, 'names are trimmed to fit');
const bad = new Uint8Array(wild.block); bad[0] = 0; ok(run(bad).applied === 0, 'a block without the NRGDATA1 mark is ignored');
const cut = wild.block.slice(0, 40); ok(run(cut).applied === 0, 'a truncated block is ignored, not trusted');
/* studio wiring: the N64 template, the engine scope and the assistant's tools */
{ const T = require('../kit/nrtemplates.js'), S = require('../kit/nrscope.js'), K = require('../kit/nrenginekit.js'), TL = require('../kit/nrtools.js');
  const r = T.apply('bmac_goes_to_war', K.start('ds_skate3d', { seed: 1 }), { console: 'n64', title: 'Test' });
  ok(r.engine === 'bmac' && r.tab === 'bmac' && r.project.bmac && r.project.bmac.weapons.length === B.DEFAULTS.weapons.length, 'the N64 Bmac template starts a project with the weapon, enemy and mission tables');
  ok(S.engine(r.project) === 'bmac' && S.tabs(r.project).has('bmac'), 'the studio shows the Bmac tab for that project');
  const P = r.project, c = { P: () => P, hooks: { markDirty() {} } };
  ok(TL.run('bmac_set', { path: 'weapons.1.dmg', value: 2.5 }, c).ok && P.bmac.weapons[1].dmg === 2.5, 'bmac_set changes a gun');
  ok(!TL.run('bmac_set', { path: 'weapons.1.mag', value: 9999 }, c).ok && !TL.run('bmac_set', { path: 'weapons.1.bogus', value: 1 }, c).ok, 'bmac_set refuses a value or field the game cannot take');
  ok(TL.run('bmac_build', {}, c).ok, 'bmac_build packs the edited data'); }
console.log('bmac data writer: ' + n + ' checks, 0 failed');
