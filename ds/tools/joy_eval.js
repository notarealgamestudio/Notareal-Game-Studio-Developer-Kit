#!/usr/bin/env node
/* joy_eval.js - score a planner against tests/joy_eval.json.
   node tools/joy_eval.js                 scores the offline keyword router (no AI): the floor Joy must beat
   node tools/joy_eval.js --plans f.json  scores recorded plans: {"<request>": ["tool", ...]} (e.g. from a local model run)
   Prints pass rate, recall and every failed case. */
'use strict';
global.window = global;
const fs = require('fs'), path = require('path'), E = require('../kit/nrjoyeval.js'), T = require('../kit/nrtools.js');
const cases = JSON.parse(fs.readFileSync(path.join(__dirname, '..', 'tests', 'joy_eval.json'), 'utf8')).cases;
const i = process.argv.indexOf('--plans'); const plans = i > 0 ? JSON.parse(fs.readFileSync(process.argv[i + 1], 'utf8')) : null;
E.score(cases, req => plans ? (plans[req] || []) : T.route(req).map(s => s.tool)).then(r => {
    console.log((plans ? 'recorded plans' : 'offline keyword router') + ': ' + r.pass + '/' + r.total + ' pass (' + Math.round(r.passRate * 100) + '%), recall ' + Math.round(r.recall * 100) + '%');
    for (const x of r.rows.filter(x => !x.pass).slice(0, 60)) console.log('  FAIL ' + x.request + ' -> missing ' + x.missing.join(',') + (x.forbidden.length ? ' forbidden ' + x.forbidden.join(',') : ''));
});
