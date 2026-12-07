'use strict';
global.window = global;
const fs = require('fs'), path = require('path'), E = require('../kit/nrjoyeval.js'), T = require('../kit/nrtools.js'), D = require('../kit/nrdevtools.js');
let ok = 0, bad = 0; const t = (n, c) => { if (c) { ok++; } else { bad++; console.log('FAIL', n); } };
const J = JSON.parse(fs.readFileSync(path.join(__dirname, 'joy_eval.json'), 'utf8')), ids = new Set(T.list().map(x => x.id).concat(D.TOOLS.map(x => x.id)));
t('the set holds at least 50 cases', J.cases.length >= 50);
t('every case has a request and at least one required tool', J.cases.every(c => c.request && c.mustCall.length));
t('every tool named exists in the studio or developer registry', J.cases.every(c => c.mustCall.concat(c.mustNot).every(x => ids.has(x))));
t('requests are unique', new Set(J.cases.map(c => c.request)).size === J.cases.length);
t('scoreCase passes a complete plan', E.scoreCase(J.cases[0], J.cases[0].mustCall).pass);
t('scoreCase fails a plan that misses a tool and shows recall', (() => { const s = E.scoreCase(J.cases[0], [J.cases[0].mustCall[0]]); return !s.pass && s.recall > 0 && s.recall < 1; })());
t('scoreCase fails a forbidden tool', E.scoreCase({ mustCall: ['a'], mustNot: ['b'] }, ['a', 'b']).pass === false);
E.score(J.cases, r => J.cases.find(c => c.request === r).mustCall).then(s => {
    t('a perfect planner scores 100%', s.pass === J.cases.length && s.passRate === 1);
    return E.score(J.cases, () => []);
}).then(s => {
    t('an empty planner scores 0', s.pass === 0);
    console.log('joy eval:', ok, 'ok,', bad, 'failed'); process.exit(bad ? 1 : 0);
});
