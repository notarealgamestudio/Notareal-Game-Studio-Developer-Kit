/* The development manager (nrtasks.js): task states, journal, per-tool permissions, guided approval, release gate, checkpoints. */
const K = require('../kit/nrtasks.js'), A = require('../kit/nrarcade.js');
let ok = 0, bad = 0; const t = (n, c) => { if (c) ok++; else { bad++; console.log('FAIL', n); } };
const P = () => proj; let proj = { meta: { title: 'x' }, console: 'ds', arcade: { mode: 'shmup', cfg: { design: A.SHMUP_DESIGN() } } };
const calls = [];
const ctx = { P: () => proj, hooks: { markDirty: () => calls.push('dirty'), setProject: j => { proj = j; calls.push('setProject'); }, exportRom: () => calls.push('export') } };

/* states */
t('nine states from the plan', K.STATES.length === 9 && K.STATES.includes('awaiting_approval') && K.STATES.includes('repairing'));
t('two modes', K.MODES.join(',') === 'autonomous,guided');
let k = K.create({ task: 'Create a Nintendo DS RPG', platform: 'nds', mode: 'autonomous', engine: 'rpg_engine', operations: ['create_project', 'build_rom'] });
t('created pending with a journal line', k.state === 'pending' && k.journal.length === 1 && k.platform === 'nds');
t('release approval is required by default', k.approval.release_export === 'required' && k.approval.file_changes === 'workspace');
t('illegal transition refused', !K.to(k, 'awaiting_approval').ok && k.state === 'pending');
t('a task can be closed without steps', (() => { const q = K.create({ mode: 'autonomous' }); return K.finish(q, true).ok && q.state === 'completed'; })());
t('pending -> planning -> executing', K.start(k).ok && k.state === 'executing');
t('cannot skip to awaiting_approval from completed', (() => { const q = K.create({ mode: 'autonomous' }); K.finish(q, true); return !K.to(q, 'executing').ok; })());
t('unknown mode falls back to guided', K.create({ mode: 'yolo' }).mode === 'guided');

/* permissions */
t('read tools do not change the project', K.permission('get_design') === 'read' && K.permission('check_project') === 'read');
t('editing tools are workspace', K.permission('set_design') === 'workspace' && K.permission('use_template') === 'workspace');
t('export is a release', K.permission('export_rom') === 'release');
t('unknown tool defaults to workspace (never silently read)', K.permission('something_new') === 'workspace');
t('permission table is a copy', K.permissions().export_rom === 'release' && (K.permissions().export_rom = 'read', K.permission('export_rom') === 'release'));

/* autonomous: edits run, releases wait */
proj.arcade.cfg.design.types[0].hp = 3;
let r = K.step(k, 'set_design', { path: 'design.types.0.hp', value: 7 }, ctx);
t('autonomous step runs', r.ok && proj.arcade.cfg.design.types[0].hp === 7);
t('a checkpoint was taken before the change', k.checkpoints.length === 1 && /types/.test(k.journal.filter(j => j.kind === 'tool').pop().args.path));
r = K.step(k, 'export_rom', {}, ctx);
t('release waits for approval instead of running', r.awaiting && !calls.includes('export') && k.state === 'awaiting_approval' && k.proposals.length === 1);
t('waiting step is in the journal', k.journal.some(j => j.kind === 'approval' && j.tool === 'export_rom'));
r = K.approve(k, k.proposals[0].id, ctx);
t('approved release runs', r.ok && calls.includes('export') && k.proposals.length === 0 && k.state === 'executing');
t('approved step is journalled', k.journal.some(j => j.kind === 'approved' && j.tool === 'export_rom'));

/* guided: nothing runs without a yes */
const g = K.create({ task: 'Make the scouts tougher', platform: 'nds', mode: 'guided' });
r = K.step(g, 'set_design', { path: 'design.types.0.hp', value: 2 }, ctx);
t('guided step proposes only', r.awaiting && proj.arcade.cfg.design.types[0].hp === 7 && g.done.length === 0);
t('guided task shows the files/tools it would change', g.proposals[0].tool === 'set_design' && g.state === 'awaiting_approval');
r = K.reject(g, g.proposals[0].id, 'too weak');
t('rejected step changes nothing', r.ok && proj.arcade.cfg.design.types[0].hp === 7 && g.proposals.length === 0 && g.state === 'executing');
t('rejection keeps the reason', g.journal.some(j => j.kind === 'rejected' && /too weak/.test(j.why)));

/* failures are recorded and put the task into repairing */
r = K.step(g, 'set_design', { path: 'design.nope.hp', value: 1 }, ctx, { approved: true });
t('a failed tool is recorded, not hidden', !r.ok && g.state === 'repairing' && g.failed.length === 1 && g.done.length === 0);
const rep = K.report(g);
t('report lists the failed step and the state', /FAILED/.test(rep.text) && /repairing/.test(rep.text) && /1 step\(s\) failed/.test(rep.text));
r = K.step(g, 'set_design', { path: 'design.types.0.hp', value: 9 }, ctx, { approved: true });
t('a repair step works and returns to executing', r.ok && g.state === 'executing' && proj.arcade.cfg.design.types[0].hp === 9);

/* checkpoints / the user takes over */
t('undo restores the last checkpoint', K.undo(g, ctx).ok && proj.arcade.cfg.design.types[0].hp === 7 && calls.includes('setProject'));
t('undo marks the project dirty', calls.filter(c => c === 'dirty').length >= 2);
t('undo with nothing left is refused, not crashed', !K.undo(K.create({ mode: 'guided' }), ctx).ok);
const noHook = K.create({ mode: 'autonomous' }); K.step(noHook, 'set_title', { title: 'Y' }, { P: () => proj, hooks: {} });
t('undo without a restore hook is refused', !K.undo(noHook, { P: () => proj, hooks: {} }).ok);

/* guard for direct tool callers */
const gd = K.create({ task: 'x', mode: 'autonomous' });
t('guard refuses a release', K.guard(gd)('export_rom').ok === false);
t('guard allows an edit', K.guard(gd)('set_title').ok === true);
t('guard refuses any step on a finished task', (() => { const f = K.create({ mode: 'autonomous' }); K.finish(f, true); return K.guard(f)('set_title').ok === false; })());

/* journal shape */
t('every journal line is numbered', k.journal.every((j, i) => j.n === i + 1));
t('task ids are unique', K.create({}).id !== K.create({}).id);

console.log(ok + ' passed, ' + bad + ' failed'); process.exit(bad ? 1 : 0);
