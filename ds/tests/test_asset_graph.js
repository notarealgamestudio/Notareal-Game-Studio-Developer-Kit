/* test_asset_graph.js - WP-1.2: stable asset ids and the dependency graph. node ds/tests/test_asset_graph.js */
'use strict';
const path = require('path'), fs = require('fs');
process.chdir(path.join(__dirname, '..', 'tools'));
const A = require('../kit/nrassets.js'), S = require('../kit/nrproject.js');
let pass = 0, fail = 0; const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };
const P = JSON.parse(fs.readFileSync(path.join(__dirname, '../examples/lakewood_run.json')));
const g = A.graph(P);
ok(g.count >= 10, 'finds the example project assets (' + g.count + ')');
ok(A.sourceId('lib:tiles/grass.png') === A.sourceId('lib:tiles/grass.png') && A.sourceId('lib:tiles/grass.png') !== A.sourceId('lib:tiles/dirt.png'), 'ids are stable and distinct');
const hero = g.assets[A.sourceId('lib:sprites/hero_austin.png')]; ok(hero && hero.kind === 'image' && hero.usedBy.includes('.sprites.hero.image') && hero.outputs.includes('sprite sheet'), 'hero sprite: kind, use path and output');
ok(g.assets[A.sourceId('lib:sfx/jump.wav')].kind === 'sound', 'sound kind');
const idsBefore = Object.keys(g.assets).sort().join();
ok(Object.keys(A.graph(JSON.parse(JSON.stringify(P))).assets).sort().join() === idsBefore, 'the same project gives the same ids');
/* a missing library file is reported, an existing one is not */
const lib = JSON.stringify(require('../library/library.json')); const gm = A.graph(P, { exists: p => lib.includes(p) && !/hero_austin/.test(p) }); ok(gm.warnings.some(w => /hero_austin/.test(w)), 'a library file that is not there is a warning');
/* embedded duplicates warn, and an asset used twice lists both places */
const Q = JSON.parse(JSON.stringify(P)); Q.cast = [{ face: 'data:image/png;base64,AAAA' }, { face: 'data:image/png;base64,AAAA' }]; const gq = A.graph(Q), emb = Object.values(gq.assets).find(a => a.embedded);
ok(emb && emb.usedBy.length === 2 && emb.warnings.some(w => /stored 2 times/.test(w)), 'the same embedded image used twice is flagged');
ok(A.dependents(P, A.sourceId('lib:tiles/grass.png')).length >= 1, 'dependents lists the paths that use an asset');
/* register stores the derived graph in the nr block and does not count itself as a use */
const R = JSON.parse(JSON.stringify(P)); S.migrate(R); A.register(R); ok(R.nr.assets && Object.keys(R.nr.assets).length === g.count, 'register writes P.nr.assets');
ok(A.graph(R).count === g.count, 'the stored graph is not scanned as a use'); ok(S.validate(R).ok, 'project with a graph still validates');
console.log('asset graph: ' + pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
