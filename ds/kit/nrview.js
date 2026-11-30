/* nrview.js - one live example frame of a project, drawn by the same engine that plays and exports it.
 * The editor's "See it in the game" panel uses this on every customisation tab, so a setting is shown in the game
 * instead of only as a number or a dropdown. There is no DOM here: the caller passes a 2D context (a canvas, or a stub
 * in the tests), which is what lets every mode be checked without a browser.
 *
 *   NRView.kind(P)                -> 'arcade' | '2d' | 'none'
 *   NRView.modes()                -> every arcade mode that can be drawn
 *   NRView.config(P, o)           -> the cfg the engine gets (your options, not the engine defaults)
 *   NRView.make(P, o)             -> {mode, game, cfg, caption}     game = {s, C, step(keys), draw(ctx)}
 *   NRView.step(frame, n, keys)   -> frame                          advance n sixtieths of a second
 *   NRView.draw(frame, ctx)       -> frame                          draw the current frame
 *   NRView.caption(mode, cfg)     -> the line under the picture
 *   NRView.camera(P, o)           -> {level,x,y,w,h,lw,lh}          the 2D window around the hero start
 */
(function (root) {
    'use strict';
    const V = {};
    /* the engine registers its modes on the NRArcade object: the page's global, or the module in node */
    const arcade = () => {
        if (root.NRArcade && root.NRArcade.MODES) return root.NRArcade;
        try { return require('./nrarcade.js'); } catch (e) { return null; }
    };
    V.modes = () => { const A = arcade(); return A ? Object.keys(A.MODES) : []; };
    V.kind = P => {
        const A = arcade(), a = P && P.arcade;
        if (A && a && a.mode && A.MODES[a.mode]) return 'arcade';
        /* a fight, puzzle, world, race or music project may carry leftover levels from the base project; it is not 2D */
        if (P && (P.fight || P.puzzle || P.world || P.race || P.sigil || P.bracelet || P.godsim || P.coloring || P.miniMode)) return 'none';
        if (P && P.levels && P.levels.length) return '2d';
        return 'none';
    };
    /* the project's own values win over the engine defaults; the engine fills the rest in itself.
     * A military game also gets the project's cast, so the live preview shows the squad as it is edited in Characters. */
    V.config = (P, o = {}) => {
        const cfg = Object.assign({}, ((P && P.arcade) || {}).cfg || {}, o.cfg || {}), A = arcade(), mode = o.mode || ((P && P.arcade) || {}).mode;
        if (A && A.withCast && mode === 'military' && P && Array.isArray(P.cast) && P.cast.length) return A.withCast(cfg, P.cast);
        return cfg;
    };
    V.make = (P, o = {}) => {
        const A = arcade(); if (!A) throw new Error('the game engines are not loaded');
        const mode = o.mode || ((P && P.arcade) || {}).mode;
        if (!mode || !A.MODES[mode]) throw new Error('this project has no game type yet');
        const cfg = V.config(P, o), seed = o.seed == null ? 7 : o.seed;
        const game = A.create(mode, cfg, { seed: seed });
        return { mode: mode, game: game, cfg: cfg, caption: V.caption(mode, cfg) };
    };
    V.step = (frame, n, keys) => { for (let i = 0; i < (n == null ? 1 : n); i++) frame.game.step(keys || {}); return frame; };
    V.draw = (frame, ctx) => { frame.game.draw(ctx); const A = arcade(); if (A && A.post) { try { A.post(ctx, frame.cfg, frame.mode); } catch (e) {} } return frame; };
    V.caption = (mode, cfg) => {
        const A = arcade(), M = (A && A.MODES[mode]) || {};
        if (!M.name) return 'No game type is picked yet: choose one and its example appears here.';
        const title = cfg && cfg.title ? '“' + cfg.title + '” · ' : '';
        return title + M.name + '. ' + (M.controls ? 'In the game: ' + M.controls + '. ' : '') + 'Drawn live by the engine that plays and exports this game.';
    };
    /* a camera the size of the game screen (160x120 world pixels) around the level's start */
    V.camera = (P, o = {}) => {
        const levels = (P && P.levels) || [], level = levels[o.level || 0];
        if (!level) return null;
        const W = o.w || 160, H = o.h || 120, objects = level.objects || [];
        const start = objects.find(q => q.type === 'start') || objects[0] || { x: 2, y: level.h - 4 };
        const lw = level.w * 16, lh = level.h * 16, hx = start.x * 16, hy = start.y * 16 + 16;
        const x = Math.max(0, Math.min(Math.max(0, lw - W), hx - W / 2)), y = Math.max(0, Math.min(Math.max(0, lh - H), hy - H + 24));
        return { level: level, x: x, y: y, w: Math.min(W, lw), h: Math.min(H, lh), lw: lw, lh: lh };
    };
    if (typeof module !== 'undefined') module.exports = V; else root.NRView = V;
})(typeof window !== 'undefined' ? window : globalThis);
