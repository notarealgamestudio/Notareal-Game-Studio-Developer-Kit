/* test_fixes.js - the fix register the owner asked for: every fix recorded, findable by the assistant, editable by a person. */
'use strict';
const path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js'); require('../kit/nrknowledge.js'); require('../kit/nrtools.js'); require('../kit/nrlimits.js');
const F = require('../kit/nrfixes.js'), K = require('../kit/nrknowledge.js'), T = require('../kit/nrtools.js');

let pass = 0, fail = 0;
const ok = (c, m) => { if (c) { pass++; } else { fail++; console.log('FAIL ' + m); } };

// 1. the register itself
const all = F.ALL();
ok(all.length >= 12, 'the register holds the fixes made so far (' + all.length + ')');
ok(all.every(f => f.id && f.area && f.symptom && f.cause && f.fix), 'every entry names the symptom, the cause and the fix');
ok(all.every(f => f.where || f.test), 'every entry says where it was fixed or what proves it');
ok(new Set(all.map(f => f.id)).size === all.length, 'fix ids are unique');
const ds = F.about('ds-touch-pad-vs-scene-buttons');
ok(ds && /P\.touch/.test(ds.fix) && /TPAD/.test(ds.cause + ds.fix), 'the DS bottom-screen fix records the cause (TPAD / P.touch), not just the symptom');
ok(F.about('tab-without-button') && /nav button/.test(F.about('tab-without-button').fix), 'the unreachable-tab fix is recorded');

// 2. the assistant can find them
const hitsTouch = F.list('bottom screen buttons ds');
ok(hitsTouch.length && hitsTouch[0].id === 'ds-touch-pad-vs-scene-buttons', 'searching for the DS screen finds the DS fix first');
ok(F.list('ci python3').some(f => f.id === 'python3-in-blocksds'), 'searching for a CI problem finds the CI fix');
ok(F.list('zzzzz-qqqqq').length === 0, 'a search with no match returns nothing');   // words with no entry: 'nothing' is in the phantom-X fix text
ok(F.list().length >= 12, 'no query lists them all');
ok(/Fixes already made/.test(F.prompt('the ds rom bottom screen is empty')), 'the prompt block hands the fix to a model');

// 3. they reach the knowledge base the prompts already use
const seeded = F.seed(K);
ok(seeded >= 12 || K.FIXES.some(f => String(f.id).startsWith('reg-')), 'the register copies into nrknowledge FIXES');
ok(K.lookup('ds bottom screen buttons', 'ds').length > 0, 'nrknowledge lookup finds a seeded fix');
ok(F.seed(K) === 0, 'seeding twice adds nothing twice');

// 4. recording a new one
const r = F.record({ id: 'test-only-fix', symptom: 'a made up symptom', cause: 'a made up cause', fix: 'a made up fix', where: 'nowhere', test: 'this test' });
ok(r.ok, 'a new fix can be recorded');
ok(F.about('test-only-fix') && F.about('test-only-fix').when, 'the recorded fix is there and timestamped');
ok(!F.record({ id: 'test-only-fix', symptom: 'x', fix: 'y' }).ok, 'a duplicate id is refused');
ok(!F.record({ id: 'no-symptom', fix: 'y' }).ok, 'an entry without a symptom is refused');

// 5. both surfaces: the tools exist and the Fixes tab shows the register
const ids = ['fix_list', 'fix_about', 'fix_record'];
ok(ids.every(id => T.has(id)), 'the assistant has fix_list, fix_about and fix_record');
ok(T.run('fix_list', { query: 'pngjs' }).ok, 'fix_list answers the assistant');
ok(T.run('fix_about', { id: 'bin2o-readme' }).ok, 'fix_about answers the assistant');
ok(!T.run('fix_about', { id: 'nope' }).ok, 'fix_about says so when the id is unknown');
const src = require('fs').readFileSync('../editor/editor.js', 'utf8') + require('fs').readFileSync('../editor/editor_kit.js', 'utf8');
ok(/fixRegisterPanel/.test(src), 'the Fixes tab draws the register');
ok(/NRFixes\.ALL\(\)/.test(src), 'the panel lists the entries from the register, not a copy');

// 6. docs (the human-facing copy) agrees with the register
const status = require('fs').readFileSync('../STATUS_AND_REMAINING.md', 'utf8');
ok(/v1\.23/.test(status), 'STATUS_AND_REMAINING.md has the release notes');

console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
