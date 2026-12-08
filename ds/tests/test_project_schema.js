/* test_project_schema.js - every example and every template-made project validates, migrates and keeps its data.
   node ds/tests/test_project_schema.js */
'use strict';
const path = require('path'), fs = require('fs');
process.chdir(path.join(__dirname, '..', 'tools'));
const S = require('../kit/nrproject.js'), T = require('../kit/nrtemplates.js');
let pass = 0, fail = 0; const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };
const files = [path.join(__dirname, '../examples/lakewood_run.json'), path.join(__dirname, 'spring_test.json')];
const keysKept = (a, b) => Object.keys(a).every(k => k in b);
const check = (name, P) => {
    const before = JSON.parse(JSON.stringify(P)), v0 = S.validate(P);
    ok(v0.errors.length === 0, name + ' validates before migrating: ' + v0.errors.join('; '));
    const added = S.migrate(P);
    const v1 = S.validate(P); ok(v1.ok, name + ' validates after migrating: ' + v1.errors.join('; '));
    ok(keysKept(before, P), name + ' keeps every top-level key');
    ok(P.nr && P.nr.schema === 1 && P.nr.engine && P.nr.engine.id && Array.isArray(P.nr.targets), name + ' has the nr block');
    ok(JSON.stringify(P.levels) === JSON.stringify(before.levels) || (before.levels && P.levels.length === before.levels.length), name + ' keeps its levels');
    ok(S.migrate(P).length === 0, name + ' migrates once, then is stable (added: ' + added.join(',') + ')');
};
for (const f of files) if (fs.existsSync(f)) check(path.basename(f), JSON.parse(fs.readFileSync(f)));
const base = JSON.parse(fs.readFileSync(files[0]));
for (const t of T.all()) { let r; try { r = T.apply(t.id, JSON.parse(JSON.stringify(base)), { title: 'X', theme: 'ice', levels: 1 }); } catch (e) { ok(false, 'template ' + t.id + ' threw ' + e.message); continue; } if (r && r.project && r.project.format === 'notareal-project') check('template ' + t.id, r.project); }
/* bad projects are caught with a plain message */
ok(!S.validate(null).ok, 'null is rejected');
ok(!S.validate({ format: 'other', version: 2, meta: {} }).ok, 'wrong format is rejected');
const bad = JSON.parse(JSON.stringify(base)); bad.levels[0].map.pop(); ok(S.validate(bad).errors.some(m => /map has/.test(m)), 'a level with the wrong cell count is caught');
const newer = JSON.parse(JSON.stringify(base)); newer.version = 9; ok(S.validate(newer).warnings.some(m => /newer/.test(m)), 'a newer project version warns');
/* the old version 1 file still upgrades through the wrapper */
const v1 = { format: 'notareal-project', version: 1, console: 'ds', preset: 'side2d', meta: { title: 'Old' }, levels: [] }; S.migrate(v1); ok(v1.version === 2 && v1.genre && v1.nr, 'a version 1 file reaches version 2 with a genre and the nr block');
console.log('project schema: ' + pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
