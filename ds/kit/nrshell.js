/* nrshell.js - the game shell every game type gets, on every console.
 *
 * A pair of (game type x console) is only a game if it opens like one: a title, a menu with something to choose,
 * a story that says who you are and what you are doing, and an ending with credits. This module writes that shell
 * into the project and checks it, for all 430 pairs, without pretending a feature an engine cannot draw.
 *
 * Where it ends up:
 *   - P.meta.title / tagline, P.story {intro, goal, ending}, P.credits: read by every kit (engine kit text, title cards).
 *   - P.menu.items: the start menu, editable in the Story tab and shipped as data.
 *   - P.timeline: title -> story card -> the game -> credits. On the DS arcade engine the timeline IS the scene
 *     router (NR.buildDSScenes -> SCNS), so the title, story and credits cards really are screens in the ROM.
 *   - P.cutscenes: intro and ending for the engines that draw CUTS (DS/SNES/PC/2D mini).
 *
 *   NRShell.complete(P, engine) -> {filled[], problems[]}
 *   NRShell.audit(P)            -> {ok, missing[]}
 *   NRShell.set(P, path, value) -> true
 */
(function (root) {
    'use strict';
    const S = {}, isNode = typeof module !== 'undefined' && typeof require === 'function';

    const MENU = [['Start', 'play'], ['Story', 'story'], ['How to play', 'help'], ['Credits', 'credits']];

    S.defaults = (title, genre) => ({
        intro: (title || 'This game') + ' opens on a small world with one problem and one person able to fix it.',
        goal: 'Get to the end of every level in ' + (title || 'this game') + '.',
        ending: 'The last flag is down and ' + (title || 'this game') + ' is over. Thanks for playing.',
        credits: (title || 'This game') + ' was made with Notareal Game Studio. Design, art and music: you.'
    });

    const blank = v => !v || !String(v).trim();

    /* write the shell into a project. Idempotent: what is already there is kept. */
    S.complete = (P, engine) => {
        if (!P) return { filled: [], problems: ['No project.'] };
        const filled = [], problems = [];
        const title = (P.meta && P.meta.title) || (P.arcade && P.arcade.cfg && P.arcade.cfg.title) || 'My Game';
        P.meta = P.meta || {}; if (blank(P.meta.title)) P.meta.title = title;
        if (blank(P.meta.tagline)) { P.meta.tagline = 'An original ' + (P.genre || 'game').replace(/_/g, ' ') + ' for ' + String(P.console || 'DS').toUpperCase(); filled.push('tagline'); }
        const d = S.defaults(title, P.genre);
        P.story = Object.assign({}, d, P.story || {});
        for (const k of ['intro', 'goal', 'ending']) if (blank(P.story[k])) { P.story[k] = d[k]; filled.push('story ' + k); }
        if (blank(P.credits)) { P.credits = typeof P.story.credits === 'string' ? P.story.credits : d.credits; filled.push('credits'); }
        if (!P.menu || !Array.isArray(P.menu.items) || !P.menu.items.length) {
            P.menu = { title: title, items: MENU.map(([label, action]) => ({ label, action })), about: P.story.goal };
            filled.push('start menu');
        } else if (!P.menu.items.some(i => i && i.action === 'play')) {
            P.menu.items.unshift({ label: 'Start', action: 'play' }); filled.push('Start menu item');
        }
        /* the engines that draw cutscenes: a real intro and ending, not just fields */
        const CUT = ['side2d', 'mini', 'rpgmini', 'race', 'puzzle', 'fight'];
        if (CUT.includes(engine)) {
            P.cutscenes = Array.isArray(P.cutscenes) ? P.cutscenes : [];
            const who = (P.cast && P.cast[0] && P.cast[0].name) || '';
            if (!P.cutscenes.some(c => c && (c.when || 'intro') === 'intro' && !blank(c.text))) {
                P.cutscenes.unshift({ when: 'intro', level: 0, speaker: who, text: P.story.intro, duration: 300, shell: true }); filled.push('intro cutscene');
            }
            if (!P.cutscenes.some(c => c && c.when === 'ending' && !blank(c.text))) {
                P.cutscenes.push({ when: 'ending', level: 0, speaker: who, text: P.story.ending, duration: 300, shell: true }); filled.push('ending cutscene');
            }
            /* the character from the Characters tab speaks the intro, so editing the cast changes the story */
            const intro = P.cutscenes.find(c => c && (c.when || 'intro') === 'intro' && !blank(c.text));
            if (intro && blank(intro.speaker) && who) { intro.speaker = who; filled.push('cast speaker'); }
        }
        /* the timeline: title, the story, the game, the credits. The DS arcade engine turns this into SCNS screens. */
        const TL = isNode ? require('./nrtimeline.js') : root.NRTimeline;
        if (TL && TL.step) {
            P.timeline = Array.isArray(P.timeline) ? P.timeline : [];
            const kind = s => s && (s.type || s.kind);
            if (!P.timeline.some(s => kind(s) === 'title')) { P.timeline.unshift(TL.step('title', { title: 'Title screen', text: title })); filled.push('title step'); }
            if (!P.timeline.some(s => kind(s) === 'credits')) { P.timeline.push(TL.step('credits', { title: 'Credits', text: P.credits })); filled.push('credits step'); }
            if (!P.timeline.some(s => ['cutscene', 'dialogue'].includes(kind(s)))) {
                const at = P.timeline.findIndex(s => ['title', 'menu'].includes(kind(s))) + 1;
                P.timeline.splice(at, 0, TL.step('cutscene', { title: 'Story', text: P.story.intro, lines: [{ speaker: '', text: P.story.intro }] }));
                filled.push('story step');
            }
        }
        if (problems.length) return { filled, problems };
        return { filled, problems };
    };

    /* what a player would look for before calling it a game */
    S.audit = P => {
        const missing = [];
        if (!P) return { ok: false, missing: ['no project'] };
        if (blank(P.meta && P.meta.title)) missing.push('title');
        if (!P.story || blank(P.story.intro)) missing.push('story intro');
        if (!P.story || blank(P.story.goal)) missing.push('story goal');
        if (!P.story || blank(P.story.ending)) missing.push('story ending');
        if (blank(P.credits)) missing.push('credits');
        const it = (P.menu && P.menu.items) || [];
        if (it.length < 3) missing.push('a menu with at least three items');
        else if (!(it[0] && it[0].action === 'play')) missing.push('Start as the first menu item');
        const tl = P.timeline || [], kind = s => s && (s.type || s.kind);
        if (!tl.some(s => kind(s) === 'title')) missing.push('title on the timeline');
        if (!tl.some(s => kind(s) === 'credits')) missing.push('credits on the timeline');
        if (!tl.some(s => ['cutscene', 'dialogue'].includes(kind(s)))) missing.push('a story scene on the timeline');
        return { ok: missing.length === 0, missing };
    };

    /* edit one shell field by dotted path, the way the Story panel and the assistant do */
    S.set = (P, path, value) => {
        if (!P || !path) return false;
        const parts = String(path).split('.'), last = parts.pop();
        let o = P; for (const k of parts) { if (!o[k] || typeof o[k] !== 'object') o[k] = {}; o = o[k]; }
        o[last] = value;
        /* a story edit also reaches the cutscenes the shell wrote, so the ROM and the field agree */
        const intro = parts.join('.') === 'story' && last === 'intro', end = parts.join('.') === 'story' && last === 'ending';
        if ((intro || end) && Array.isArray(P.cutscenes)) for (const c of P.cutscenes) {
            if (c && c.shell && (c.when || 'intro') === (intro ? 'intro' : 'ending')) c.text = value;
        }
        return true;
    };

    S.MENU_ACTIONS = MENU.map(m => m[1]);
    if (typeof module !== 'undefined') module.exports = S; else root.NRShell = S;
})(typeof window !== 'undefined' ? window : globalThis);
