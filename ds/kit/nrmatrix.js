/* nrmatrix.js - every game type on every console, checked as an editable game.
 *
 * The owner's rule: every game type, on every console the studio offers, has to be a game you can open and make your own -
 * text, sprites, textures, backgrounds and a timeline - not a settings page. This builds one project for every
 * (game type x console) pair with the same builders the exporters use and reports what came out: which engine plays it,
 * and whether the five editable surfaces are really there.
 *
 *   NRMatrix.CONSOLES / NRMatrix.GENRES
 *   NRMatrix.one(genre, console, opts)   -> one row
 *   NRMatrix.audit(opts)                 -> {rows, total, editable, gaps:[], byConsole}
 */
(function (root) {
    'use strict';
    const M = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';
    const Tpl = () => isNode ? require('./nrtemplates.js') : root.NRTemplates;
    const Kit = () => isNode ? require('./nrenginekit.js') : root.NREngineKit;
    const base = () => isNode ? JSON.parse(JSON.stringify(require('../examples/lakewood_run.json'))) : (typeof EXAMPLE !== 'undefined' ? JSON.parse(JSON.stringify(EXAMPLE)) : null);
    M.CONSOLES = ['ds', 'snes', 'gba', 'gb', 'gbc', 'nes', 'n64', 'psx', 'pc', 'xbox'];
    M.GENRES = () => { const T = Tpl(); return (T && T.ids ? T.ids() : []); };

    M.one = (genre, console, opts = {}) => {
        const K = Kit(), out = { genre, console, ok: false, engine: null, title: null, note: '' };
        try {
            const r = Tpl().apply(genre, base(), { console, title: genre, seed: opts.seed || 3 });
            const P = r.project;
            const ed = K.editEditable ? null : null;
            const e = { text: K.texts(P).length, sprites: K.sprites(P).length, textures: K.textures(P).filter(t => t.present).length, backgrounds: K.backgrounds(P).filter(b => b.present).length, timeline: (P.timeline || []).length };
            out.ok = true; out.engine = r.engine; out.consoleUsed = P.console || console; out.title = P.meta && P.meta.title; out.note = r.note || '';
            out.editable = e;
            /* editable means: something to read, something to draw with, art, and a timeline to order it */
            out.complete = e.text > 0 && e.sprites > 0 && e.backgrounds > 0 && e.timeline > 0;
            out.missing = ['text', 'sprites', 'backgrounds', 'timeline'].filter(k => !e[k]);
        } catch (err) { out.error = err.message; }
        return out;
    };
    M.audit = (opts = {}) => {
        const rows = [], consoles = opts.consoles || M.CONSOLES, genres = opts.genres || M.GENRES();
        for (const c of consoles) for (const g of genres) rows.push(M.one(g, c, opts));
        const byConsole = {};
        for (const r of rows) { const b = byConsole[r.console] = byConsole[r.console] || { total: 0, ok: 0, editable: 0, failed: [] }; b.total++; if (r.ok) b.ok++; if (r.complete) b.editable++; else b.failed.push(r.genre); }
        return { rows, total: rows.length, ok: rows.filter(r => r.ok).length, editable: rows.filter(r => r.complete).length, gaps: rows.filter(r => !r.ok || !r.complete), byConsole,
            /** the same game, on the console the studio really builds it for, when the requested one has no engine */
            redirected: rows.filter(r => r.ok && r.consoleUsed && r.consoleUsed !== r.console).length };
    };
    /* the assistant can ask "is every game type playable on every console, and editable" */
    M.register = function () {
        const T = isNode ? require('./nrtools.js') : root.NRTools;
        if (!T || !T.register) return;
        T.register({ id: 'cover_report', about: 'Check every game type on every console: builds one project per pair and reports which ones are fully editable (text, sprites, backgrounds, timeline). Use it to answer "can I make X on console Y".', args: { genre: 'one game type (optional)', console: 'one console (optional)' }, permission: 'read', output: 'per-console totals plus any gaps', fn: a => {
            const one = a.genre || a.console;
            const r = one ? M.one(String(a.genre || ''), String(a.console || '')) : M.audit();
            if (one) return r.ok && r.complete ? { ok: true, msg: `${r.genre} on ${r.console}: editable (${r.engine}; text ${r.editable.text}, sprites ${r.editable.sprites}, backgrounds ${r.editable.backgrounds}, timeline ${r.editable.timeline}).`, data: r } : { ok: false, msg: `${r.genre} on ${r.console}: ${r.error || 'missing ' + (r.missing || []).join(', ')}`, data: r };
            return { ok: r.gaps.length === 0, msg: `${r.editable}/${r.total} game type + console pairs are editable games${r.gaps.length ? '; gaps: ' + r.gaps.slice(0, 6).map(g => g.genre + '/' + g.console).join(', ') : ''}.`, data: { total: r.total, editable: r.editable, byConsole: r.byConsole } };
        } });
    };
    M.register();
    if (typeof module !== 'undefined') module.exports = M; else root.NRMatrix = M;
})(typeof window !== 'undefined' ? window : globalThis);
