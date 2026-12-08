// WP-7.6: golden-frame regression framework. Structure checks run everywhere; the real comparison needs DeSmuME (python3 tools/golden.py check).
const fs = require('fs'), path = require('path'), cp = require('child_process'); const kit = path.join(__dirname, '..'); let pass = 0, fail = 0;
const ck = (n, ok, i) => { ok ? pass++ : fail++; console.log((ok ? 'PASS ' : 'FAIL ') + n + (ok || i === undefined ? '' : ' ' + JSON.stringify(i))); };
const M = JSON.parse(fs.readFileSync(path.join(kit, 'tests/golden/manifest.json'), 'utf8')).games;
ck('manifest has the DS showpiece games', ['somari_maker', 'tony_soprano_pro_skater', 'cosmos_keeper_stage1', 'moonlight_holler_ds', 'icw_engine'].every(id => M.some(g => g.id === id)));
ck('game ids are unique', new Set(M.map(g => g.id)).size === M.length);
ck('every ROM in the manifest exists', M.every(g => fs.existsSync(path.join(kit, g.rom))), M.filter(g => !fs.existsSync(path.join(kit, g.rom))).map(g => g.rom));
const miss = []; for (const g of M) for (const s of g.shots) { const f = path.join(kit, 'tests/golden', g.id + '_' + String(s).padStart(5, '0') + '.png'); if (!fs.existsSync(f) || fs.statSync(f).size < 1500) miss.push(g.id + ' ' + s); }
ck('every shot has an approved golden picture', miss.length === 0, miss);
let st = cp.spawnSync('python3', ['-W', 'ignore', path.join(kit, 'tools/golden.py'), 'selftest'], { encoding: 'utf8' });
if (st.error || /No module named/.test(st.stderr || '')) console.log('SKIP golden selftest: python3 with Pillow is not available here'); else ck('the comparison catches a changed, resized or blank frame', st.status === 0, st.stdout + st.stderr);
console.log(pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
