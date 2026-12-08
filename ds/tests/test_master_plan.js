// Guards the shared master plan (docs/MASTER_PLAN.md, docs/plan/tasks.json, docs/TASKBOARD.md, docs/COORDINATION.md).
const fs = require('fs'), path = require('path'), cp = require('child_process');
const root = path.join(__dirname, '..', '..'); let pass = 0, fail = 0;
const ck = (name, ok, info) => { if (ok) pass++; else fail++; console.log((ok ? 'PASS ' : 'FAIL ') + name + (ok || info === undefined ? '' : ' ' + JSON.stringify(info))); };
const { tasks } = JSON.parse(fs.readFileSync(path.join(root, 'docs/plan/tasks.json'), 'utf8'));
const ids = new Set(tasks.map(t => t.id));
ck('task ids are unique', ids.size === tasks.length);
ck('every task has the required fields', tasks.every(t => ['id', 'phase', 'title', 'start_from', 'deliverable', 'done_when', 'suggest', 'depends', 'status', 'owner', 'updated'].every(k => k in t)));
ck('status is one of todo/doing/done/blocked', tasks.every(t => ['todo', 'doing', 'done', 'blocked'].includes(t.status)), tasks.filter(t => !['todo', 'doing', 'done', 'blocked'].includes(t.status)).map(t => t.id));
ck('a claimed task names its owner and date', tasks.every(t => t.status === 'todo' || (t.owner && t.updated)), tasks.filter(t => t.status !== 'todo' && !(t.owner && t.updated)).map(t => t.id));
ck('suggest is claude/freebuff/either/owner', tasks.every(t => ['claude', 'freebuff', 'either', 'owner'].includes(t.suggest)));
ck('dependencies point at real tasks', tasks.every(t => t.depends.every(d => ids.has(d))), tasks.filter(t => !t.depends.every(d => ids.has(d))).map(t => t.id));
const missing = []; for (const t of tasks) for (const f of t.start_from) if (!fs.existsSync(path.join(root, f))) missing.push(t.id + ': ' + f);
ck('every "start from" file exists in the repo', missing.length === 0, missing);
ck('a done task has all its dependencies done', tasks.every(t => t.status !== 'done' || t.depends.every(d => tasks.find(x => x.id === d).status === 'done')));
ck('every task id appears in MASTER_PLAN.md', (() => { const p = fs.readFileSync(path.join(root, 'docs/MASTER_PLAN.md'), 'utf8'); return tasks.every(t => p.includes(t.id)); })());
try { cp.execSync('node ' + path.join(root, 'tools/gen_taskboard.js') + ' --check', { stdio: 'pipe' }); ck('TASKBOARD.md matches tasks.json', true); } catch (e) { ck('TASKBOARD.md matches tasks.json (run node tools/gen_taskboard.js)', false); }
ck('owner handoff is stored (docx + text)', fs.existsSync(path.join(root, 'docs/handoff/Notareal_Game_Studio_Master_Implementation_Handoff.docx')) && fs.existsSync(path.join(root, 'docs/handoff/MASTER_IMPLEMENTATION_HANDOFF.md')));
ck('session log starts with a dated entry', /^## \d{4}-\d{2}-\d{2} — /m.test(fs.readFileSync(path.join(root, 'docs/SESSION_LOG.md'), 'utf8')));
ck('AGENTS.md points agents at the shared plan', /docs\/COORDINATION\.md/.test(fs.readFileSync(path.join(root, 'AGENTS.md'), 'utf8')));
console.log(pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
