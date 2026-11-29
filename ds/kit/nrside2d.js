/* nrside2d.js - 16-bit platformer + block-theme platformer style presets for the ds/side2d platformer.
 *
 * Two ideas, both data-only (they land in project.meta, which kit/nrkit.js already writes into the META
 * section of the game block - no engine change, no rebuild):
 *
 *   themes  block-theme editor's level themes: one choice sets the backdrop colour and the default feel
 *           (grass / cave / castle / ghost house, the four a platformer starts from).
 *   feels   16-bit platformer's movement: the measured movement presets already in NR.PHYSICS
 *           (classic is documented as SMW's run/P-speed and speed-dependent jump), so nothing here
 *           invents numbers.
 *
 *   const r = NRSide2D.apply(project, { theme: 'cave', feel: 'floaty', lives: 5 });
 *   r.ok, r.problems, r.project, r.meta
 *
 * Anything that would need engine code (a time limit, autoscroll, dragon coins, secret exits) is NOT
 * here on purpose: see docs/ENGINE_RULES.md, which lists it as not built.
 */
(function (root) {
    'use strict';
    const isNode = typeof module !== 'undefined' && typeof require === 'function';
    const S = {};
    const kit = () => isNode ? require('./nrkit.js') : root.NRKit;

    S.THEMES = {
        grass: { name: 'Overworld (grass)', source: '16-bit platformer: bright sky, green hills', backdrop: [100, 170, 240], feel: 'classic', lives: 3,
                 note: 'The default platformer look: blue sky, classic run and P-speed jump.' },
        cave: { name: 'Underground (cave)', source: '16-bit platformer: dark cave, tighter control', backdrop: [14, 14, 24], feel: 'snappy', lives: 3,
                note: 'Near-black backdrop. Snappy movement so tight cave jumps stay fair.' },
        castle: { name: 'Castle', source: '16-bit platformer: castle interiors, hazards', backdrop: [44, 16, 14], feel: 'classic', lives: 3,
                  note: 'Dark red backdrop; classic feel, for hazard-heavy levels.' },
        ghost: { name: 'Ghost house', source: '16-bit platformer: ghost houses, slow floating', backdrop: [30, 22, 46], feel: 'floaty', lives: 5,
                 note: 'Purple backdrop, floaty jumps and an extra life, for slower puzzle levels.' }
    };
    S.THEME_IDS = () => Object.keys(S.THEMES);
    S.FEEL_IDS = () => Object.keys(kit().PHYSICS);
    S.LIVES = [1, 9];
    S.applyable = project => !!(project && (project.meta || project.levels !== undefined));

    /* one validator for the tools and the packer path: unknown ids, lives range, nothing to do */
    S.validate = (opts, project) => {
        opts = opts && typeof opts === 'object' ? opts : {};
        const problems = [];
        const theme = opts.theme == null ? null : String(opts.theme);
        const feel = opts.feel == null ? null : String(opts.feel);
        if (theme && !S.THEMES[theme]) problems.push('unknown theme "' + theme + '" (try ' + S.THEME_IDS().join(', ') + ')');
        if (feel && !S.FEEL_IDS().includes(feel)) problems.push('unknown feel "' + feel + '" (try ' + S.FEEL_IDS().join(', ') + ')');
        if (!theme && !feel && opts.lives == null) problems.push('nothing to set: give a theme, a feel or lives');
        if (opts.lives != null) {
            const n = Number(opts.lives);
            if (!Number.isFinite(n) || n < S.LIVES[0] || n > S.LIVES[1]) problems.push('lives must be ' + S.LIVES[0] + '-' + S.LIVES[1] + ' (got ' + opts.lives + ')');
        }
        if (project !== undefined && !S.applyable(project)) problems.push('that does not look like a platformer project (no meta / levels)');
        return { ok: problems.length === 0, problems, theme, feel, lives: opts.lives == null ? null : Math.round(Number(opts.lives)) };
    };

    /* apply to a project object without touching disk; returns a new project, never mutates the input */
    S.apply = (project, opts) => {
        const v = S.validate(opts, project);
        if (!v.ok) return { ok: false, problems: v.problems, project: null, meta: null };
        const out = JSON.parse(JSON.stringify(project));
        out.meta = out.meta || {};
        const warnings = [];
        const theme = v.theme || (out.style && out.style.theme) || null;
        const t = theme ? S.THEMES[theme] : null;
        if (t) { out.meta.backdrop = t.backdrop.slice(); if (v.lives == null) out.meta.lives = t.lives; }
        const feelId = v.feel || (out.style && out.style.feel) || (t ? t.feel : null);
        if (feelId) {
            const p = kit().PHYSICS[feelId];
            if (!p) warnings.push('feel "' + feelId + '" is not in NR.PHYSICS; the packer will use its defaults');
            else out.meta.physics = Object.assign({ preset: feelId }, p);
        }
        if (v.lives != null) out.meta.lives = v.lives;
        out.style = Object.assign({}, out.style || {}, theme ? { theme } : {}, feelId ? { feel: feelId } : {});
        const meta = out.meta;
        // the packer already rejects these; say so here rather than letting a bad number through
        if (meta.lives != null && (meta.lives < S.LIVES[0] || meta.lives > S.LIVES[1])) warnings.push('lives ' + meta.lives + ' is outside ' + S.LIVES.join('-') + ' and will be replaced when packing');
        if (meta.backdrop && (!Array.isArray(meta.backdrop) || meta.backdrop.length !== 3)) warnings.push('backdrop must be [r, g, b]');
        return { ok: true, problems: [], warnings, project: out, meta: { theme: theme || null, feel: feelId || null, lives: meta.lives, backdrop: meta.backdrop || null, physics: meta.physics || null } };
    };

    /* what a theme means, in the shape the tools and the docs print */
    S.describe = () => S.THEME_IDS().map(id => {
        const t = S.THEMES[id], p = kit().PHYSICS[t.feel] || {};
        return { id, name: t.name, source: t.source, backdrop: t.backdrop, feel: t.feel, feel_name: p.name || t.feel, lives: t.lives, note: t.note };
    });

    S.doc = () => ['# ds/side2d style presets', ''].concat(S.describe().map(t =>
        '- **' + t.id + '** - ' + t.name + ' (' + t.source + '): backdrop rgb(' + t.backdrop.join(', ') + '), ' + t.feel_name + ', ' + t.lives + ' lives.'
    )).concat(['', 'Feels come from NR.PHYSICS: ' + S.FEEL_IDS().join(', ') + '.', 'Everything lands in project.meta; the packer writes META. Nothing here needs the engine rebuilt.'].join('\n'));

    if (typeof module !== 'undefined') module.exports = S; else root.NRSide2D = S;
})(typeof window !== 'undefined' ? window : globalThis);
