#!/usr/bin/env node
// Renders docs/plan/tasks.json (the source of truth) into docs/TASKBOARD.md. Run after every status change.
// Usage: node tools/gen_taskboard.js          (--check: exit 1 if TASKBOARD.md is out of date, for tests)
const fs = require('fs'), path = require('path');
const root = path.join(__dirname, '..');
const { tasks } = JSON.parse(fs.readFileSync(path.join(root, 'docs/plan/tasks.json'), 'utf8'));
const PH = ['Phase 0 - baseline and contracts', 'Phase 1 - shared foundation', 'Phase 2 - beginner creation workflow', 'Phase 3 - DS reference vertical slice', 'Phase 4 - Joy as project operator', 'Phase 5 - shared editors and engines', 'Phase 6 - emulator lab and creator ecosystem', 'Phase 7 - game upgrade track (studio-quality polish for nine games)', 'Phase 8 - Friendship Bracelets DS (handoff rebuild)'];
const done = new Set(tasks.filter(t => t.status === 'done').map(t => t.id));
const cell = s => String(s || '').replace(/\|/g, '/');
let md = '# Task board (generated from docs/plan/tasks.json - do not edit by hand)\n\nPlan: `docs/MASTER_PLAN.md`. Protocol: `docs/COORDINATION.md`. Regenerate: `node tools/gen_taskboard.js`.\n\n';
const count = s => tasks.filter(t => t.status === s).length;
md += `**${tasks.length} work packages:** ${count('done')} done, ${count('doing')} in progress, ${count('blocked')} blocked, ${count('todo')} to do.\n\n`;
const ready = tasks.filter(t => t.status === 'todo' && t.depends.every(d => done.has(d)));
md += '**Ready to start now:** ' + (ready.map(t => `${t.id} (${t.suggest})`).join(', ') || 'none') + '\n';
PH.forEach((name, p) => {
    md += `\n## ${name}\n\n| ID | Work package | Status | Owner | Suggested | Depends on | Done when |\n|---|---|---|---|---|---|---|\n`;
    for (const t of tasks.filter(t => t.phase === p)) md += `| ${t.id} | ${cell(t.title)} | ${t.status}${t.updated ? ' (' + t.updated + ')' : ''} | ${t.owner || '-'} | ${t.suggest} | ${t.depends.join(', ') || '-'} | ${cell(t.done_when)}${t.notes ? ' — ' + cell(t.notes) : ''} |\n`;
});
const out = path.join(root, 'docs/TASKBOARD.md');
if (process.argv.includes('--check')) { const cur = fs.existsSync(out) ? fs.readFileSync(out, 'utf8') : ''; if (cur !== md) { console.error('docs/TASKBOARD.md is out of date: run node tools/gen_taskboard.js'); process.exit(1); } console.log('TASKBOARD.md up to date'); }
else { fs.writeFileSync(out, md); console.log('wrote docs/TASKBOARD.md: ' + tasks.length + ' work packages, ' + ready.length + ' ready'); }
