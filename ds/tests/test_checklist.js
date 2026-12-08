const C = require('../kit/nrchecklist.js'), K = require('../kit/nrenginekit.js');
let ok = 0, bad = 0; const t = (n, c) => { console.log((c ? 'PASS ' : 'FAIL ') + n); c ? ok++ : bad++; };
t('no project -> empty', C.build(null).total === 0);
const id = K.KITS[0].id, P = K.start(id, { title: 'T' }), r = C.build(P);
t('starter has a checklist', r.total > 5 && r.items.every(i => ['done', 'doing', 'todo', 'blocked', 'na'].includes(i.status)));
t('counts add up', r.done + r.doing + r.blocked + r.todo === r.total);
t('starter has a title step done', r.items.find(i => i.id === 'title').status === 'done');
const Q = JSON.parse(JSON.stringify(P)); Q.timeline = []; const r2 = C.build(Q);
t('empty timeline: gameplay not started or blocked', ['todo', 'blocked'].includes(r2.items.find(i => i.id === 'gameplay').status));
const Z = JSON.parse(JSON.stringify(P)); Z.levels = []; Z.world = null; Z.timeline = []; delete Z.arcade;
const r3 = C.build(Z); const g = r3.items.find(i => i.id === 'gameplay');
t('nothing playable -> gameplay is blocked and says why', g.status === 'blocked' && /Waiting for/.test(g.note));
t('next points at a real item', !r2.next || r2.items.includes(r2.next));
t('summary text', /of \d+ done/.test(C.summary(r)));
for (const k of K.KITS) { let e = null; try { C.build(K.start(k.id, { title: 'x' })); } catch (x) { e = x; } if (e) t('engine ' + k.id + ' builds', false); }
t('every engine starter builds a checklist', true);
console.log('checklist: ' + ok + ' passed, ' + bad + ' failed'); process.exit(bad ? 1 : 0);
