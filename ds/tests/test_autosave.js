/* test_autosave.js - WP-1.3: autosave survives a kill in the middle of a write and a full disk. node ds/tests/test_autosave.js */
'use strict';
const N = require('../kit/nrautosave.js');
let pass = 0, fail = 0; const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };
const mem = () => { const d = {}; return { d, getItem: k => (k in d ? d[k] : null), setItem: (k, v) => { d[k] = v; }, removeItem: k => { delete d[k]; } }; };
const P = n => ({ format: 'notareal-project', version: 2, meta: { title: 'Game ' + n }, levels: [], n });
let s = mem(), A = N.make(s);
ok(!A.has() && A.recover() === null, 'nothing to recover on a fresh store');
A.save(P(1)); A.save(P(2)); A.save(P(3));
ok(A.recover().project.n === 3 && A.recover().title === 'Game 3', 'recovers the newest save');
/* a kill in the middle of the next write: the slot being written is cut short */
const slotsBefore = Object.keys(s.d).sort(); const r = A.save(P(4)); const cut = s.d[r.slot]; s.d[r.slot] = cut.slice(0, Math.floor(cut.length / 2));
const rec = A.recover(); ok(rec && rec.project.n === 3, 'a half-written slot is ignored and the previous good save (3) is recovered');
/* a corrupted slot with valid JSON but a wrong checksum is ignored too */
const o = JSON.parse(cut); o.json = o.json.replace('Game 4', 'Game X'); s.d[r.slot] = JSON.stringify(o); ok(A.recover().project.n === 3, 'a slot whose checksum does not match is ignored');
/* after the damage, the next save overwrites the bad slot and recovery moves on */
A.save(P(5)); ok(A.recover().project.n === 5, 'the next save repairs the damaged slot');
/* full disk: setItem throws; the earlier good copy stays and the failure is reported, not thrown */
let full = mem(); const B = N.make(full); B.save(P(1)); const set = full.setItem; full.setItem = () => { throw new Error('QuotaExceededError'); };
const rf = B.save(P(2)); ok(!rf.ok && /autosave failed/.test(rf.error) && B.recover().project.n === 1, 'a full disk is reported and the last good copy survives');
/* a project that cannot be turned into text is refused without touching storage */
const cyc = {}; cyc.self = cyc; ok(!N.make(mem()).save(cyc).ok, 'a project with a loop is refused');
/* clear after a normal Save */
A.clear(); ok(!A.has(), 'clear removes both slots'); ok(Object.keys(s.d).length === 0, 'storage is empty after clear');
/* sequence numbers keep growing so the newest always wins */
const C = N.make(mem()); const q = [C.save(P(1)).seq, C.save(P(2)).seq, C.save(P(3)).seq]; ok(q[0] < q[1] && q[1] < q[2], 'sequence numbers increase');
console.log('autosave: ' + pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
