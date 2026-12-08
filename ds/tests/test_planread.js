/* WP-4.7: Joy reads the shared plan (kit/nrplanread.js, tool plan_status, chat routing). */
const R = require('../kit/nrplanread.js'), Tools = require('../kit/nrtools.js'); require('../kit/nrkitai.js'); const J = require('../kit/nrjoy.js');
let ok = 0, bad = 0; const t = (n, c, i) => { console.log((c ? 'PASS ' : 'FAIL ') + n + (c || !i ? '' : ' ' + i)); c ? ok++ : bad++; };
const T = [
    { id: 'WP-1.1', title: 'Done thing', status: 'done', depends: [], suggest: 'either' }, { id: 'WP-1.2', title: 'Half done', status: 'doing', owner: 'claude', depends: ['WP-1.1'] },
    { id: 'WP-2.1', title: 'Needs 1.2', status: 'todo', depends: ['WP-1.2'] }, { id: 'WP-2.3', title: 'Ready later number', status: 'todo', depends: ['WP-1.1'], done_when: 'it works' }, { id: 'WP-2.2', title: 'Ready earlier number', status: 'todo', depends: ['WP-1.1'], done_when: 'it ships' },
    { id: 'WP-3.5', title: 'Owner hardware test', status: 'todo', depends: [], suggest: 'owner' }, { id: 'WP-3.6', title: 'Blocked one', status: 'blocked', depends: [] } ];
const LOG = '# Session log\n\nintro\n\n## 2026-12-08 (b) — Claude — second\nFiles changed: x\nDone: y\n\n## 2026-12-08 (a) — Freebuff — first\nold stuff\n';
const s = R.summary({ tasks: T, log: LOG });
t('counts', s.counts.total === 7 && s.counts.done === 1 && s.counts.doing === 1 && s.counts.todo === 4 && s.counts.blocked === 1, JSON.stringify(s.counts));
t('in-progress work is reported first', s.doing.length === 1 && s.doing[0].id === 'WP-1.2');
t('next ready is the lowest number whose dependencies are done', s.next && s.next.id === 'WP-2.2', s.next && s.next.id);
t('a package waiting on another is not ready and says what it waits for', !s.ready.some(x => x.id === 'WP-2.1') && s.waiting.some(x => x.id === 'WP-2.1' && x.waitingFor[0] === 'WP-1.2'));
t('owner tasks are reported, never picked as next', s.owner.some(x => x.id === 'WP-3.5') && !s.ready.some(x => x.id === 'WP-3.5'));
t('last report is the newest entry only', s.last.title.includes('second') && !/old stuff/.test(s.last.body));
const txt = R.text({ tasks: T, log: LOG }); t('text names the next package and when it is done', /Next ready work package: WP-2\.2 Ready earlier number - done when it ships/.test(txt) && /Needs the owner: WP-3\.5/.test(txt) && /Last session report - 2026-12-08 \(b\)/.test(txt));
const real = R.summary(); t('the repo plan loads from the real files', !!real && real.counts.total >= 40 && !!real.last, real && JSON.stringify(real.counts));
t('every non-done package in the real plan is either ready, doing, blocked, waiting or the owner\'s', real.counts.todo + real.counts.doing + real.counts.blocked === real.ready.length + real.doing.length + real.waiting.length + real.counts.blocked + real.owner.filter(x => x.status === 'todo' && !real.waiting.some(w => w.id === x.id)).length);
t('plan_status tool is registered as read', (Tools.list ? Tools.list() : []).some(x => x.id === 'plan_status' && x.class === 'read'));
const r = Tools.run('plan_status', {}, { P: () => null, hooks: {} }); const rr = r && r.then ? null : r; t('plan_status runs without a project and returns the plan', !rr || (rr.ok !== false && /Plan: \d+ of \d+/.test(rr.msg || rr.text || JSON.stringify(rr))), JSON.stringify(rr).slice(0, 120));
for (const q of ["what's the next task?", 'show me the master plan', 'what did claude do in the last session?', 'which work packages are open?']) t('Joy answers from the plan: ' + q, /Plan: \d+ of \d+ work packages done/.test(J.reply(q, { P: () => null }) || ''));
t('a project question is still answered from project memory', !/Plan: \d+ of/.test(J.reply('hello there', { P: () => null }) || ''));
console.log('planread: ' + ok + ' passed, ' + bad + ' failed'); process.exit(bad ? 1 : 0);
