/* nrchecklist.js - WP-2.3: the always-visible project checklist.
 *   NRChecklist.build(P, kit?) -> { engine, console, items: [{id,label,status,note,why,tab,blockedBy}], done, doing, blocked, todo, total, next }
 * Statuses: 'done', 'doing' (partly there), 'todo' (not started), 'blocked' (cannot be started until something earlier is done), 'na' (this console has no such thing).
 * It is fed by NRPlan.audit (the studio's own audits turned into checks), so there is one list of what a finished game needs. */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const Plan = () => isNode ? require('./nrplan.js') : root.NRPlan;
    const Kit = () => { try { return isNode ? require('./nrenginekit.js') : root.NREngineKit; } catch (e) { return null; } };
    const C = {};
    /* an item cannot be started until these are done (the studio's order of work) */
    C.BLOCKED_BY = { gameplay: ['playable'], ending: ['gameplay'], timeline: ['title', 'gameplay'], prerender: ['playable'], touchscenes: ['bottomscreen'], editors: ['playable'] };
    /* where the person goes to do each item */
    C.TAB = { playable: 'templates', title: 'timeline', gameplay: 'timeline', ending: 'timeline', music: 'music', sfx: 'sound', banner: 'identity', bottomscreen: 'kit', touchscenes: 'timeline', cast: 'chars', art: 'assets', editors: 'kit', timeline: 'timeline', prerender: 'kit' };
    C.build = (P, kit) => {
        if (!P) return { engine: null, console: null, items: [], done: 0, doing: 0, blocked: 0, todo: 0, total: 0, next: null };
        const K = Kit(); kit = kit || (K && P.kit && K.get(P.kit.engine)) || { id: (P.kit && P.kit.engine) || '?', engine: '?', console: P.console || 'ds' };
        let a; try { a = Plan().audit(P, kit); } catch (e) { a = { items: [], caps: [] }; }
        const byId = {}; a.items.forEach(i => byId[i.id] = i);
        const items = a.items.map(i => {
            let st = i.status === 'done' ? 'done' : i.status === 'na' ? 'na' : i.status === 'partial' ? 'doing' : 'todo';
            const waits = st === 'todo' ? (C.BLOCKED_BY[i.id] || []).filter(d => byId[d] && byId[d].status !== 'done' && byId[d].status !== 'na') : [];
            if (waits.length) st = 'blocked';
            return { id: i.id, label: i.label, status: st, note: st === 'blocked' ? 'Waiting for: ' + waits.map(d => byId[d].label).join('; ') : (i.note || ''), why: i.why || '', tab: C.TAB[i.id] || null, blockedBy: waits };
        });
        for (const c of (a.caps || [])) items.push({ id: 'cap:' + c.id, label: c.label, status: c.status === 'done' ? 'done' : c.status === 'partial' ? 'doing' : c.status === 'na' ? 'na' : 'todo', note: c.note || '', why: 'Engine feature', tab: null, blockedBy: [] });
        const live = items.filter(i => i.status !== 'na'), n = s => live.filter(i => i.status === s).length;
        const next = live.find(i => i.status === 'doing') || live.find(i => i.status === 'todo') || null;
        return { engine: kit.id, console: kit.console, items, done: n('done'), doing: n('doing'), blocked: n('blocked'), todo: n('todo'), total: live.length, next };
    };
    C.summary = r => r.total ? r.done + ' of ' + r.total + ' done' + (r.next ? ' · next: ' + r.next.label : ' · everything is in place') : 'no project';
    if (isNode) module.exports = C; else root.NRChecklist = C;
})(typeof window !== 'undefined' ? window : globalThis);
