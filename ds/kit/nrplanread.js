/* nrplanread.js - lets Joy read the shared plan (WP-4.7, docs/COORDINATION.md section 2 and 5).
   Source: docs/plan/tasks.json (status of every work package) and the top entries of docs/SESSION_LOG.md. In node (tests, the desktop program) the files are read from the repo;
   in the studio page they are bundled at build time as NR_PLAN = { tasks, log } so Joy answers offline from the same text agents read.
   The pick rule is the one in COORDINATION.md: finish what is `doing`, else the lowest-numbered `todo` whose `depends` are all done, the owner's tasks being reported, not taken. */
(function (root) {
    'use strict';
    const R = {}, node = typeof module !== 'undefined' && typeof require === 'function';
    R.load = () => {
        if (typeof NR_PLAN !== 'undefined' && NR_PLAN) return NR_PLAN;
        if (root.NR_PLAN) return root.NR_PLAN;
        if (!node) return null;
        try { const fs = require('fs'), path = require('path'), d = path.join(__dirname, '..', '..', 'docs'); return { tasks: JSON.parse(fs.readFileSync(path.join(d, 'plan', 'tasks.json'), 'utf8')), log: fs.readFileSync(path.join(d, 'SESSION_LOG.md'), 'utf8') }; } catch (e) { return null; }
    };
    const list = t => Array.isArray(t) ? t : (t && t.tasks) || [];
    const num = id => String(id).replace(/^WP-/, '').split('.').map(Number);
    const cmp = (a, b) => { const x = num(a.id), y = num(b.id); return x[0] - y[0] || x[1] - y[1]; };
    R.summary = data => {
        const d = data || R.load(); if (!d) return null; const ts = list(d.tasks).slice().sort(cmp), st = {}; ts.forEach(t => { st[t.id] = t.status; });
        const open = ts.filter(t => t.status !== 'done'), blockedBy = t => (t.depends || []).filter(x => st[x] !== 'done');
        const doing = open.filter(t => t.status === 'doing'), ready = open.filter(t => t.status === 'todo' && !blockedBy(t).length), waiting = open.filter(t => t.status === 'todo' && blockedBy(t).length);
        const counts = { total: ts.length, done: ts.length - open.length, doing: doing.length, todo: open.filter(t => t.status === 'todo').length, blocked: open.filter(t => t.status === 'blocked').length };
        const mine = ready.filter(t => t.suggest !== 'owner'), owner = open.filter(t => t.suggest === 'owner' || /^Owner /i.test(t.title));
        return { counts, doing, next: mine[0] || null, ready: mine, waiting: waiting.map(t => ({ id: t.id, title: t.title, waitingFor: blockedBy(t) })), owner, last: R.lastReport(d.log) };
    };
    R.lastReport = log => { if (!log) return null; const m = /^## (.+)$/m.exec(log); if (!m) return null; const i = log.indexOf(m[0]), j = log.indexOf('\n## ', i + 3); const body = log.slice(i + m[0].length, j < 0 ? undefined : j).trim(); return { title: m[1].trim(), body: body.length > 1400 ? body.slice(0, 1400) + ' …' : body }; };
    R.text = data => {
        const s = R.summary(data); if (!s) return 'The shared plan is not available here (docs/plan/tasks.json and docs/SESSION_LOG.md were not found).';
        const f = t => t.id + ' ' + t.title + (t.owner ? ' (' + t.owner + ')' : ''), out = [];
        out.push('Plan: ' + s.counts.done + ' of ' + s.counts.total + ' work packages done, ' + s.counts.doing + ' in progress, ' + s.counts.todo + ' to do' + (s.counts.blocked ? ', ' + s.counts.blocked + ' blocked' : '') + '.');
        if (s.doing.length) out.push('In progress: ' + s.doing.map(f).join('; ') + '.');
        out.push(s.next ? 'Next ready work package: ' + f(s.next) + (s.next.done_when ? ' - done when ' + s.next.done_when : '') + '.' : 'No work package is ready to start.');
        if (s.ready.length > 1) out.push('Also ready: ' + s.ready.slice(1, 6).map(t => t.id).join(', ') + '.');
        if (s.owner.length) out.push('Needs the owner: ' + s.owner.map(f).join('; ') + '.');
        if (s.last) out.push('Last session report - ' + s.last.title + ':\n' + s.last.body);
        return out.join('\n');
    };
    if (node) module.exports = R; else root.NRPlanRead = R;
})(typeof window !== 'undefined' ? window : globalThis);
