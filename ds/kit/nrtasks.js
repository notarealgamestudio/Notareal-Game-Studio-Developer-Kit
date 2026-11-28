/* nrtasks.js - the development manager around the tool box (nrtools.js). Every AI assignment becomes ONE task with:
 *   - a state machine (pending -> planning -> executing -> building/testing/repairing -> completed/failed)
 *   - a journal of what ran, what changed and what failed (so the user can read what the AI did)
 *   - a permission level per tool, so "autonomous" still cannot export a release without approval
 *   - checkpoints of the open project, so any step can be reverted
 *   - two modes: autonomous (acts, asks only for releases) and guided (proposes, waits for approve/reject)
 * Works with no AI installed: the same tools and the same keyword router from nrtools.js.
 *
 *   const t = NRTasks.create({ task:'Create a Nintendo DS RPG', platform:'nds', mode:'autonomous',
 *                               engine:'rpg_engine', operations:['create_project','build_rom'] })
 *   NRTasks.start(t)
 *   NRTasks.step(t, 'use_template', { id:'jrpg' }, ctx)      -> runs, or waits for approval
 *   NRTasks.approve(t, proposalId, ctx) / NRTasks.reject(t, proposalId, 'why')
 *   NRTasks.undo(t, ctx)                                      -> back to the last checkpoint
 *   NRTasks.report(t)                                         -> the plain-text development report
 * ctx is the nrtools ctx: { P:()=>project, hooks:{ markDirty, setProject, exportRom, ... } }
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const Tools = () => isNode ? require('./nrtools.js') : root.NRTools;
    const T = {};
    /* the nine states from the plan. Terminal states take no more steps. */
    T.STATES = ['pending', 'planning', 'executing', 'building', 'testing', 'repairing', 'awaiting_approval', 'completed', 'failed'];
    const NEXT = {
        pending: ['planning', 'executing', 'completed', 'failed'],
        planning: ['executing', 'completed', 'failed'],
        executing: ['building', 'testing', 'repairing', 'awaiting_approval', 'completed', 'failed'],
        building: ['testing', 'executing', 'repairing', 'awaiting_approval', 'completed', 'failed'],
        testing: ['repairing', 'building', 'executing', 'awaiting_approval', 'completed', 'failed'],
        repairing: ['executing', 'building', 'testing', 'awaiting_approval', 'failed'],
        awaiting_approval: ['executing', 'repairing', 'failed'],
        completed: [], failed: []
    };
    T.MODES = ['autonomous', 'guided'];
    /* permission levels, lowest first. 'destructive' cannot be undone from the project itself, 'release' leaves the computer. */
    T.LEVELS = ['read', 'workspace', 'command', 'destructive', 'release'];
    /* which of the existing nrtools.js tools changes something the user can see or run */
    const PERM = {
        read: ['open_tab', 'get_design', 'list_templates', 'timeline_show', 'design_weapon', 'design_armor', 'enemy_for_level',
            'spell_cost', 'rank_ladder', 'berea_validate', 'berea_simulate', 'berea_quest_check', 'library_search', 'genre_advice',
            'how_to_scan', 'check_project'],
        workspace: ['use_template', 'set_title', 'set_console', 'set_race', 'set_arcade', 'set_design', 'add_design_item',
            'remove_design_item', 'berea_apply_real', 'berea_build'],
        release: ['export_rom'],
        command: []
    };
    const TABLE = {};
    T.LEVELS.forEach(l => (PERM[l] || []).forEach(id => { TABLE[id] = l; }));
    /* built-in tools are listed below; tools added by other modules (nrdevtools.js) carry their own level. */
    T.permission = id => { if (TABLE[String(id)]) return TABLE[String(id)]; try { const t = Tools().list().find(x => x.id === id && x.permission); if (t) return t.permission; } catch (e) {} return 'workspace'; };
    T.permissions = () => JSON.parse(JSON.stringify(TABLE));
    T.permissionOf = () => Object.keys(PERM).map(l => ({ level: l, tools: (PERM[l] || []).slice() }));
    const now = () => (typeof Date !== 'undefined' ? Date.now() : 0);
    let seq = 0;
    const note = (task, entry) => { entry.n = task.journal.length + 1; entry.at = now(); task.journal.push(entry); return entry; };
    const snapshot = ctx => { try { return ctx && ctx.P && ctx.P() ? JSON.stringify(ctx.P()) : null; } catch (e) { return null; } };
    /* legal state change. Illegal ones are refused, never forced (a stale AI cannot skip to "completed"). */
    T.to = (task, state) => {
        if (!task) return { ok: false, msg: 'No task.' }; if (!T.STATES.includes(state)) return { ok: false, msg: 'There is no state called ' + state + '.' };
        if (state === task.state) return { ok: true, msg: 'Already ' + state + '.' };
        if (!(NEXT[task.state] || []).includes(state)) return { ok: false, msg: 'Cannot go from ' + task.state + ' to ' + state + '.' };
        const was = task.state; task.state = state; note(task, { kind: 'state', from: was, to: state }); return { ok: true, msg: was + ' -> ' + state };
    };
    /* create a task from the assignment shape in the plan (task, platform, mode, engine, operations, approval) */
    T.create = spec => {
        spec = spec || {}; const mode = T.MODES.includes(spec.mode) ? spec.mode : 'guided';
        const t = {
            id: 'task-' + (++seq) + '-' + now().toString(36), task: String(spec.task || 'Untitled assignment').slice(0, 200),
            platform: String(spec.platform || 'nds').toLowerCase(), mode, engine: String(spec.engine || ''), operations: (spec.operations || []).map(String),
            approval: Object.assign({ file_changes: 'workspace', release_export: 'required' }, spec.approval || {}),
            state: 'pending', journal: [], checkpoints: [], proposals: [], done: [], failed: [], createdAt: now()
        };
        if (!T.MODES.includes(spec.mode || '') && spec.mode) note(t, { kind: 'note', text: 'Unknown mode "' + spec.mode + '"; started guided.' });
        note(t, { kind: 'note', text: 'Task created: ' + t.task + ' (' + t.platform + ', ' + t.mode + ')' });
        return t;
    };
    T.start = task => { const r = T.to(task, task.state === 'pending' ? 'planning' : 'executing'); if (r.ok) T.to(task, 'executing'); return r; };
    /* the approval gate: a guided step, or a release, becomes a proposal instead of running */
    const propose = (task, tool, args, why) => {
        const p = { id: 'p' + (task.proposals.length + 1) + '-' + now().toString(36), tool, args: args || {}, why, at: now() };
        task.proposals.push(p); T.to(task, 'awaiting_approval');
        note(task, { kind: 'approval', tool, args: p.args, why, proposal: p.id });
        return { ok: false, awaiting: true, proposal: p, msg: 'Waiting for your approval: ' + tool + ' (' + why + ').' };
    };
    /* one step: permission check -> checkpoint -> run -> journal. Every failure is recorded, not hidden. */
    T.step = (task, tool, args, ctx, o) => {
        o = o || {}; args = args || {};
        if (!task) return { ok: false, msg: 'No task.' };
        if (task.state === 'completed' || task.state === 'failed') return { ok: false, msg: 'This task is ' + task.state + '; start a new one.' };
        if (typeof tool !== 'string' || !tool) return { ok: false, msg: 'No tool named.' };
        if (task.state === 'pending') T.start(task);
        const level = T.permission(tool);
        if (!o.approved && task.mode === 'guided') return propose(task, tool, args, 'every change in guided mode is shown before it runs');
        if (!o.approved && level === 'destructive') return propose(task, tool, args, 'destructive operations always need approval');
        if (!o.approved && level === 'release' && task.approval.release_export === 'required') return propose(task, tool, args, 'release exports need approval');
        if (task.state === 'awaiting_approval') T.to(task, 'executing');
        let cp = null;
        if (level !== 'read') { cp = snapshot(ctx); if (cp) { task.checkpoints.push({ n: task.checkpoints.length + 1, at: now(), snapshot: cp, tool }); while (task.checkpoints.length > 10) task.checkpoints.shift(); note(task, { kind: 'checkpoint', tool }); } }
        const r = Tools().run(tool, args, ctx) || { ok: false, msg: 'The tool returned nothing.' };
        note(task, { kind: 'tool', tool, args, ok: !!r.ok, msg: String(r.msg || '') });
        if (r.ok) { task.done.push({ tool, args, msg: r.msg }); if (task.state !== 'executing') T.to(task, 'executing'); return { ok: true, msg: r.msg, data: r.data, checkpoint: cp ? task.checkpoints.length : 0 }; }
        task.failed.push({ tool, args, msg: r.msg }); if (task.state !== 'repairing') T.to(task, 'repairing');
        return { ok: false, msg: r.msg, data: r.data };
    };
    T.approve = (task, proposalId, ctx) => {
        if (!task) return { ok: false, msg: 'No task.' }; const i = task.proposals.findIndex(p => p.id === proposalId);
        if (i < 0) return { ok: false, msg: 'There is no waiting step called ' + proposalId + '.' }; const p = task.proposals[i];
        task.proposals.splice(i, 1); note(task, { kind: 'approved', tool: p.tool, proposal: p.id });
        if (task.state === 'awaiting_approval') T.to(task, 'executing');
        const r = T.step(task, p.tool, p.args, ctx, { approved: true }); return Object.assign({}, r, { approved: true });
    };
    T.reject = (task, proposalId, why) => {
        if (!task) return { ok: false, msg: 'No task.' }; const i = task.proposals.findIndex(p => p.id === proposalId);
        if (i < 0) return { ok: false, msg: 'There is no waiting step called ' + proposalId + '.' }; const p = task.proposals[i];
        task.proposals.splice(i, 1); if (task.state === 'awaiting_approval') T.to(task, 'executing');
        note(task, { kind: 'rejected', tool: p.tool, proposal: p.id, why: String(why || '') });
        return { ok: true, msg: 'Rejected ' + p.tool + (why ? ': ' + why : '') + '. Nothing was changed.' };
    };
    /* checkpoint rollback: the user takes over, or the AI made it worse */
    T.undo = (task, ctx) => {
        if (!task) return { ok: false, msg: 'No task.' }; const cp = task.checkpoints.pop();
        if (!cp) return { ok: false, msg: 'There is no checkpoint to go back to. Only tools that change the project make one.' };
        if (!ctx || !ctx.hooks || !ctx.hooks.setProject) return { ok: false, msg: 'This workspace cannot restore a checkpoint.' };
        try { ctx.hooks.setProject(JSON.parse(cp.snapshot)); } catch (e) { return { ok: false, msg: 'Could not restore the checkpoint: ' + e.message }; }
        note(task, { kind: 'undo', checkpoint: cp.n, tool: cp.tool }); if (ctx.hooks.markDirty) ctx.hooks.markDirty();
        return { ok: true, msg: 'Reverted the project to the checkpoint before ' + cp.tool + '.' };
    };
    T.finish = (task, ok, say) => { const r = T.to(task, ok ? 'completed' : 'failed'); if (say) note(task, { kind: 'note', text: String(say) }); return r; };
    /* what is still open: failed steps and steps waiting for approval */
    T.open = task => ({ failed: (task.failed || []).length, awaiting: (task.proposals || []).length, checkpoints: (task.checkpoints || []).length, steps: (task.done || []).length });
    /* the development report (the plan's testing-report layout, as plain text) */
    T.report = task => {
        if (!task) return { ok: false, msg: 'No task.', text: '' };
        const o = T.open(task), lines = [];
        lines.push('Task: ' + task.task);
        lines.push('Platform: ' + task.platform + (task.engine ? ' - engine ' + task.engine : '') + '  |  Mode: ' + task.mode + '  |  State: ' + task.state);
        (task.done || []).forEach((s, i) => lines.push((i + 1) + '. OK      ' + s.tool + ' - ' + String(s.msg || '').slice(0, 120)));
        (task.failed || []).forEach((s, i) => lines.push((task.done.length + i + 1) + '. FAILED  ' + s.tool + ' - ' + String(s.msg || '').slice(0, 120)));
        (task.proposals || []).forEach(p => lines.push('? WAITING ' + p.tool + ' - ' + p.why));
        lines.push(o.failed ? 'Not finished: ' + o.failed + ' step(s) failed. ' : 'No failed steps. ');
        if (o.awaiting) lines.push(o.awaiting + ' step(s) waiting for your approval.');
        if (!o.steps && !o.failed) lines.push('Nothing has run yet.');
        return { ok: true, msg: lines.join('\n'), text: lines.join('\n'), data: Object.assign({ state: task.state }, o) };
    };
    /* a guard for anyone else calling the tools directly (the keyword router, a script): no release without approval */
    T.guard = task => (tool) => {
        if (!task) return { ok: true };
        if (task.state === 'completed' || task.state === 'failed') return { ok: false, msg: 'This task is ' + task.state + '.' };
        const lvl = T.permission(tool);
        if (lvl === 'destructive') return { ok: false, msg: 'Destructive operations always need approval. Use NRTasks.step() so it is proposed, then approve it.' };
        if (lvl === 'release' && task.approval.release_export === 'required')
            return { ok: false, msg: 'Release exports need approval. Ask the user, then use NRTasks.approve.' };
        return { ok: true };
    };
    if (isNode) module.exports = T; else root.NRTasks = T;
})(typeof window !== 'undefined' ? window : globalThis);
