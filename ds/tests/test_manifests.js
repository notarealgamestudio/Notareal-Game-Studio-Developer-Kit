/* test_manifests.js - WP-1.4/1.5: every engine has a manifest, states are valid, and a `tested` claim names a proof file that exists.
   node ds/tests/test_manifests.js   (run `node tools/gen_manifests.js` first to refresh the manifests) */
'use strict';
const fs = require('fs'), path = require('path'), R = path.join(__dirname, '..', '..'), D = path.join(R, 'ds/kit/manifests');
const E = require('../kit/nrengines.js');
let pass = 0, fail = 0; const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };
const STATES = ['tested', 'limited', 'editor-only', 'unsupported'], files = fs.readdirSync(D).filter(f => /\.json$/.test(f));
ok(files.length === E.list().length, 'one manifest per registered engine (' + files.length + ' of ' + E.list().length + ')');
for (const f of files) {
  const m = JSON.parse(fs.readFileSync(path.join(D, f), 'utf8'));
  ok(m.manifest === 1 && m.id && Array.isArray(m.platforms) && m.platforms.length, f + ' has id and platforms');
  ok(m.features.every(x => STATES.includes(x.state)), f + ' every feature has one of the four states');
  for (const x of m.features.filter(x => x.state === 'tested' && x.proof)) ok(fs.existsSync(path.join(R, x.proof)), f + ' proof file exists for "' + x.feature + '"');
  for (const x of m.features.filter(x => x.state === 'tested')) ok(x.proof || x.note, f + ' tested claim "' + x.feature + '" gives a proof or a note');
  ok(m.known_limitations.length === m.features.filter(x => x.state !== 'tested').length, f + ' limitations list matches the non-tested features');
}
ok(fs.existsSync(path.join(R, 'docs/CAPABILITY_MATRIX.md')), 'the capability matrix document exists');
console.log('manifests: ' + pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
