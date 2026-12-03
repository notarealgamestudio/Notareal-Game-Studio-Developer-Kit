/* Stage I campaign data: kit/nrcell.js CLVL section <-> the engine's cellcamp_unpack (compiled with the host cc and run for real). */
const fs = require('fs'), cp = require('child_process'), path = require('path'), os = require('os');
const C = require('../kit/nrcell.js');
let pass = 0, fail = 0; const ck = (n, ok) => { if (ok) pass++; else { fail++; console.log('FAIL', n); } };
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'clvl-')), exe = path.join(tmp, 'dump');
cp.execFileSync('cc', ['-std=c99', '-Wall', '-Wextra', '-Werror', '-Wno-unused-function', '-I', path.join(__dirname, '../engine/godsim/source'), path.join(__dirname, 'cellcamp_dump.c'), '-o', exe]);
const run = bytes => { const f = path.join(tmp, 'sec.bin'); fs.writeFileSync(f, Buffer.from(bytes)); return JSON.parse(cp.execFileSync(exe, [f]).toString()); };
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);

const def = C.packCampaign();
ck('default section is 3076 bytes', def.length === 3076 && def[0] === 1 && def[1] === 6);
let r = run(def);
ck('engine accepts the default section', r.rc === 0);
ck('the default JS campaign unpacks to exactly the static C table (names, goals, hazards, positions, every story line)',
   r.levels.every((L, i) => { const J = C.CAMPAIGN[i]; return L.name === J.name && L.gm === J.gm && L.preds === J.preds && L.phpt === J.phpt && L.cur === J.cur && L.nvent === J.nvent && L.nkelp === J.nkelp && L.boss === J.boss
        && same(L.bgA, J.bgA) && same(L.bgB, J.bgB) && same(L.intro, J.intro) && same(L.outro, J.outro) && (i === 0 || (L.plants === J.plants && L.prey === J.prey))
        && same(L.vx.slice(0, J.nvent), J.vx.slice(0, J.nvent)) && same(L.kx.slice(0, J.nkelp), J.kx.slice(0, J.nkelp)); }));

/* an edited campaign: level 2 renamed, harder, new colours and text; level 3 gets a vent */
const edit = JSON.parse(JSON.stringify(C.CAMPAIGN));
edit[1].name = 'Coral Run'; edit[1].gm = 333; edit[1].preds = 5; edit[1].phpt = 6; edit[1].cur = 2; edit[1].bgA = [10, 3, 5]; edit[1].intro = ['LEVEL 2  CORAL RUN', '', 'HELLO FROM THE EDITOR'];
edit[2].nvent = 1; edit[2].vx = [100, 0, 0, 0]; edit[2].vy = [90, 0, 0, 0];
r = run(C.packCampaign(edit));
ck('edited name, goal, hunters, hp, current and colour reach the engine', r.levels[1].name === 'CORAL RUN' && r.levels[1].gm === 333 && r.levels[1].preds === 5 && r.levels[1].phpt === 6 && r.levels[1].cur === 2 && same(r.levels[1].bgA, [10, 3, 5]));
ck('edited story lines (with a blank line) reach the engine', same(r.levels[1].intro, ['LEVEL 2  CORAL RUN', '', 'HELLO FROM THE EDITOR']));
ck('an added vent reaches the engine', r.levels[2].nvent === 1 && r.levels[2].vx[0] === 100 && r.levels[2].vy[0] === 90);
ck('untouched levels are unchanged', same(r.levels[4].intro, C.CAMPAIGN[4].intro) && r.levels[0].name === 'TIDE POOL');

/* refusals on the kit side */
const bad = (fn) => { const c = JSON.parse(JSON.stringify(C.CAMPAIGN)); fn(c); return C.campaignValidate(c); };
ck('five levels are refused', !C.campaignValidate(C.CAMPAIGN.slice(0, 5)).ok);
ck('a long story line is refused', !bad(c => { c[0].intro[0] = 'X'.repeat(31); }).ok);
ck('eight story lines are refused', !bad(c => { c[0].intro = Array(8).fill('A'); }).ok);
ck('an empty name is refused', !bad(c => { c[0].name = '  '; }).ok);
ck('too many hunters/vents are refused', !bad(c => { c[0].nvent = 5; }).ok && !bad(c => { c[1].plants = 25; }).ok);
ck('a zero goal on a normal level is refused', !bad(c => { c[2].gm = 0; }).ok);
let threw = false; try { C.packCampaign(edit.slice(0, 2)); } catch (e) { threw = true; } ck('packCampaign throws on an invalid campaign', threw);

/* a hostile section never overruns an engine array */
const evil = new Uint8Array(3076).fill(255); evil[0] = 1; evil[1] = 6; r = run(evil);
ck('hostile 0xFF bytes are clamped to engine limits', r.rc === 0 && r.levels.every(L => L.plants <= 24 && L.prey <= 8 && L.preds <= 6 && L.phpt <= 20 && L.nvent <= 4 && L.nkelp <= 4 && L.cur <= 2 && L.bgA.every(v => v <= 28) && L.vx.every(v => v >= 20 && v <= 236) && L.vy.every(v => v >= 52 && v <= 156)));
ck('only the last level is the boss, whatever the bytes say', r.levels.slice(0, 5).every(L => !L.boss && L.gm > 0) && r.levels[5].boss === 1 && r.levels[5].gm === 0);
ck('story text from hostile bytes is printable and at most 30 characters', r.levels.every(L => L.intro.concat(L.outro).every(t => t.length <= 30 && /^[ -~]*$/.test(t))));
ck('a short section is refused', run(def.slice(0, 100)).rc === -1);
const wrongver = Uint8Array.from(def); wrongver[0] = 2; ck('a future version is refused', run(wrongver).rc === -1);
const wrongcnt = Uint8Array.from(def); wrongcnt[1] = 5; ck('a wrong level count is refused', run(wrongcnt).rc === -1);
ck('after a refusal the static table is still in place', run(wrongver).levels[0].name === 'TIDE POOL');

/* the data block carries both sections and the single-section build is unchanged */
const one = C.build({ cell: {} }).block, two = C.build({ cell: { campaign: edit } }).block, dv = new DataView(two.buffer);
ck('default build still has one CELL section (80 bytes)', one.length === 80 && one[16] === 1);
ck('campaign build has CELL then CLVL', dv.getUint32(16, true) === 2 && String.fromCharCode(...two.slice(20, 24)) === 'CELL' && String.fromCharCode(...two.slice(32, 36)) === 'CLVL' && dv.getUint32(40, true) === 3076);
const off = dv.getUint32(36, true); ck('the CLVL bytes in the block equal packCampaign', same(Array.from(two.slice(off, off + 3076)), Array.from(C.packCampaign(edit))));
console.log(pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
