/* nrmemory.js - WP-4.1: project memory. A structured, inspectable summary of the open project that Joy reads.
 *   NRMemory.summarize(P)  -> { title, engine, console, genre, counts:{...}, assets:[...], models:[...], checklist:{done,total,next,blocked:[...]}, knownIssues:[...], notes:[...] }
 *   NRMemory.text(P)       -> the same as short plain lines (what Joy is given, and what the person can read in the studio)
 *   NRMemory.save(P)       -> writes the summary into P.nr.memory (regenerated each time; the notes the person or Joy added are kept)
 *   NRMemory.addNote(P, text) / removeNote(P, index) -> the only parts that are written by hand
 * Everything is derived from the project file: nothing is stored that cannot be read back out of it, and nothing leaves the project. */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const Chk = () => { try { return isNode ? require('./nrchecklist.js') : root.NRChecklist; } catch (e) { return null; } };
    const Tl = () => { try { return isNode ? require('./nrtimeline.js') : root.NRTimeline; } catch (e) { return null; } };
    const M = {};
    const len = a => Array.isArray(a) ? a.length : 0;
    M.summarize = P => {
        if (!P) return null;
        const meta = P.meta || {}, nr = P.nr || {}, out = { title: meta.title || '', engine: (P.kit && P.kit.engine) || (nr.engine && nr.engine.id) || null, console: P.console || null, genre: P.genre || null, style: P.style || null };
        out.counts = { levels: len(P.levels), maps: P.world ? len(P.world.maps) : 0, songs: len(P.songs), sounds: Object.keys(P.sfx || {}).length, characters: len(P.cast) || len(P.characters), timelineSteps: len(P.timeline), models3d: P.sprite3d ? len(P.sprite3d.models) : 0, logicRules: P.logic ? len(P.logic.rules) : 0 };
        out.assets = []; try { const g = nr.assets; if (g && Array.isArray(g.items || g)) out.assets = (g.items || g).slice(0, 40).map(a => a.id || a.path || String(a)); } catch (e) { }
        out.models = P.sprite3d ? (P.sprite3d.models || []).map(m => ({ name: m.name, parts: len(m.voxels), boxes: len(m.blocks), animations: len(m.clips) })) : [];
        const C = Chk(); let r = null; try { r = C && C.build(P); } catch (e) { r = null; }
        out.checklist = r ? { done: r.done, total: r.total, next: r.next ? r.next.label : null, blocked: r.items.filter(i => i.status === 'blocked').map(i => i.label), todo: r.items.filter(i => i.status === 'todo' || i.status === 'doing').map(i => i.label) } : null;
        out.knownIssues = []; try { const T = Tl(); if (T && P.timeline && P.timeline.length) { const v = T.validate(P, P.console || 'ds'); (v.errors || []).slice(0, 5).forEach(e => out.knownIssues.push('timeline: ' + e)); } } catch (e) { }
        if (P.sprite3d) for (const m of P.sprite3d.models || []) { try { const V = isNode ? require('./nrvoxrig.js') : root.NRVoxRig; const b = V.budget(m, P.console === 'ds' ? 'ds' : 'n64'); b.warnings.forEach(w => out.knownIssues.push(m.name + ': ' + w)); } catch (e) { } }
        out.notes = ((nr.memory && nr.memory.notes) || []).slice();
        return out;
    };
    M.text = P => {
        const s = M.summarize(P); if (!s) return 'No project is open.';
        const L = [];
        L.push('Game: ' + (s.title || '(untitled)') + (s.genre ? ' - ' + s.genre : '') + '. Engine: ' + (s.engine || 'none opened yet') + (s.console ? ' on ' + String(s.console).toUpperCase() : '') + '.');
        const c = s.counts; L.push('Contains: ' + [c.levels && c.levels + ' levels', c.maps && c.maps + ' maps', c.songs && c.songs + ' songs', c.sounds && c.sounds + ' sounds', c.characters && c.characters + ' characters', c.models3d && c.models3d + ' 3D models', c.logicRules && c.logicRules + ' logic rules', c.timelineSteps && c.timelineSteps + ' timeline steps'].filter(Boolean).join(', ') + '.');
        if (s.models.length) L.push('3D models: ' + s.models.map(m => m.name + ' (' + m.parts + ' painted parts, ' + m.boxes + ' boxes, ' + m.animations + ' animations)').join('; ') + '.');
        if (s.checklist) L.push('Checklist: ' + s.checklist.done + ' of ' + s.checklist.total + ' done' + (s.checklist.next ? '; next: ' + s.checklist.next : '') + (s.checklist.blocked.length ? '; blocked: ' + s.checklist.blocked.join(', ') : '') + '.');
        if (s.knownIssues.length) L.push('Known issues: ' + s.knownIssues.join(' | '));
        if (s.notes.length) L.push('Notes: ' + s.notes.map(n => n.text).join(' | '));
        return L.join('\n');
    };
    M.save = P => { if (!P) return null; P.nr = P.nr || { schema: 1 }; const s = M.summarize(P); const notes = (P.nr.memory && P.nr.memory.notes) || []; P.nr.memory = Object.assign({}, s, { notes, savedAt: new Date().toISOString().slice(0, 10) }); return P.nr.memory; };
    M.addNote = (P, text) => { text = String(text || '').trim().slice(0, 300); if (!P) throw new Error('No project is open.'); if (!text) throw new Error('The note is empty.'); P.nr = P.nr || { schema: 1 }; P.nr.memory = P.nr.memory || { notes: [] }; P.nr.memory.notes = P.nr.memory.notes || []; if (P.nr.memory.notes.length >= 40) throw new Error('A project keeps up to 40 notes. Remove one first.'); P.nr.memory.notes.push({ text, by: 'user' }); return P.nr.memory.notes.length; };
    M.removeNote = (P, i) => { const n = P && P.nr && P.nr.memory && P.nr.memory.notes; if (!n || !n[i]) throw new Error('There is no note ' + (i + 1) + '.'); return n.splice(i, 1)[0]; };
    if (isNode) module.exports = M; else root.NRMemory = M;
})(typeof window !== 'undefined' ? window : globalThis);
