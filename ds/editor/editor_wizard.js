/* WP-2.1: the New Game Wizard. Idea or game type -> platform (or "help me choose") -> what that platform can do (shown BEFORE anything is made)
   -> blank / generated starter / finished sample -> first character, name -> the game opens with its checklist. Logic lives in kit/nrwizard.js. */
function wizard() {
    const W = NRWizard, S = { step: 0, idea: '', genre: 'platformer', platform: null, start: 'template', style: 'classic', hero: null, title: 'My Game', author: '', why: '' };
    const steps = ['What', 'Where', 'What it can do', 'Start from', 'Your hero'];
    const body = el('div', {}); let bg = null;
    const T = () => NRTemplates.get(S.genre);
    function nav(back, next, label) {
        return el('div', { class: 'row end', style: 'margin-top:12px' }, el('button', { class: 'alt', onclick: () => bg.remove() }, 'Cancel'), back ? el('button', { class: 'alt', onclick: () => { S.step--; draw(); } }, '← Back') : '', next ? el('button', { class: 'go', onclick: next }, label || 'Next →') : '');
    }
    const head = () => el('div', { class: 'row wrap', style: 'gap:6px;margin-bottom:8px' }, ...steps.map((n, i) => el('span', { style: 'padding:3px 9px;border-radius:12px;font-size:12px;background:' + (i === S.step ? '#6c5ce7' : i < S.step ? '#2c5a46' : '#2c2552') }, (i + 1) + ' ' + n)));
    function pickGenre(id) { S.genre = id; const pf = W.platformsFor(id); if (!pf.some(p => p.id === S.platform)) S.platform = null; draw(); }
    function s0() {
        const ideaIn = el('input', { class: 'wide', value: S.idea, placeholder: 'Describe it in your own words: "a zombie survival game with cars", "a Mario-style jumper for SNES"', style: 'width:100%' });
        const sug = el('div', { class: 'cards small' });
        const find = () => { S.idea = ideaIn.value; sug.innerHTML = ''; const r = W.suggest(S.idea, 4); if (!r.length && S.idea.trim()) sug.append(el('p', { class: 'hint' }, 'No match for those words. Pick a type below, or try words like jump, race, shoot, farm, fight, puzzle.')); r.forEach(x => sug.append(el('div', { class: 'card' + (x.id === S.genre ? ' on' : ''), onclick: () => pickGenre(x.id) }, el('b', {}, '💡 ' + x.name), el('small', {}, x.family)))); };
        ideaIn.addEventListener('input', find); find();
        body.append(el('h3', {}, '1 · What do you want to make?'), ideaIn, el('p', { class: 'hint' }, 'Joy matches your words to the game types below, learned from the studio\'s ROM catalog.'), sug,
            el('h3', {}, 'or pick a game type'), ...[...new Set(NRTemplates.all().map(g => g.family))].map(fam => el('div', { class: 'famrow' }, el('b', {}, fam), el('div', { class: 'cards small' }, ...NRTemplates.all().filter(g => g.family === fam).map(g => el('div', { class: 'card' + (g.id === S.genre ? ' on' : ''), title: g.about, onclick: () => pickGenre(g.id) }, el('b', {}, g.name)))))),
            el('div', { class: 'genreinfo' }, el('b', {}, T().name), el('p', {}, T().about)), nav(false, () => { S.step = 1; draw(); }));
    }
    function s1() {
        const pf = W.platformsFor(S.genre), rec = W.recommend(S.genre, S.idea);
        body.append(el('h3', {}, '2 · Which console or computer?'), el('p', { class: 'hint' }, T().name + ' can be built for these. A star means the studio has an engine made for it there.'),
            el('div', { class: 'cards' }, ...pf.map(p => el('div', { class: 'card' + (p.id === S.platform ? ' on' : ''), onclick: () => { S.platform = p.id; S.why = ''; draw(); } }, el('b', {}, p.name + (p.dedicated ? ' ★' : ''))))),
            el('div', { class: 'row' }, el('button', { class: 'alt', onclick: () => { S.platform = rec.platform; S.why = rec.why; draw(); } }, '🧭 Help me choose')), S.why ? el('p', { class: 'genreinfo' }, '🧭 ' + S.why) : '',
            nav(true, () => { if (!S.platform) { notify('Pick a platform, or press Help me choose.'); return; } S.step = 2; draw(); }));
    }
    function s2() {
        const r = W.report(S.genre, S.platform);
        body.append(el('h3', {}, '3 · What ' + r.name + ' can do for this game'), el('p', { class: 'hint' }, 'This is what you get before anything is made.'),
            el('div', { class: 'genreinfo' }, el('p', {}, el('b', {}, 'Engine: '), r.engine || 'general ' + r.name + ' engine'), el('p', {}, el('b', {}, 'Screen: '), r.screen ? r.screen.join(' × ') : '?', r.colours ? ' · ' + r.colours + ' colours' : '', r.spriteLimit ? ' · up to ' + r.spriteLimit + ' px sprites' : ''),
                r.audio ? el('p', {}, el('b', {}, 'Sound: '), r.audio) : '', r.memory ? el('p', {}, el('b', {}, 'Memory: '), r.memory) : '', r.save ? el('p', {}, el('b', {}, 'Saving: '), r.save) : '',
                r.features.length ? el('div', {}, el('b', {}, 'This engine has: '), el('ul', {}, ...r.features.map(f => el('li', {}, f.label)))) : '', r.limits.length ? el('div', {}, el('b', {}, 'Hard limits: '), el('ul', {}, ...r.limits.map(l => el('li', {}, l)))) : '',
                ...r.warnings.map(w => el('p', { style: 'color:#ffb25c' }, '⚠ ' + w))), nav(true, () => { S.step = 3; draw(); }, 'Looks good →'));
    }
    function s3() {
        const st = W.starts(S.genre, S.platform); if (!st.find(x => x.id === S.start && x.ok)) S.start = 'template';
        body.append(el('h3', {}, '4 · Start from'), el('div', { class: 'cards' }, ...st.map(x => el('div', { class: 'card' + (x.id === S.start ? ' on' : '') + (x.ok ? '' : ' soon'), onclick: () => { if (x.ok) { S.start = x.id; draw(); } else notify(x.why); } }, el('b', {}, x.label), el('small', {}, x.ok ? x.about : x.why)))),
            el('h3', {}, 'Art style'), el('div', { class: 'cards small' }, ...LIB.styles.map(s => el('div', { class: 'card' + (s.id === S.style ? ' on' : ''), onclick: () => { S.style = s.id; S.hero = null; draw(); } }, el('b', {}, s.name)))), nav(true, () => { S.step = 4; draw(); }));
    }
    function s4() {
        const heroes = LIB.sprites.filter(s => s.role === 'hero' && (s.style || 'classic') === S.style); if (!S.hero || !heroes.some(h => h.id === S.hero)) S.hero = heroes[0] && heroes[0].id;
        const t = el('input', { value: S.title, class: 'wide', oninput: e => S.title = e.target.value }), a = el('input', { value: S.author, placeholder: 'Your name', class: 'wide', oninput: e => S.author = e.target.value });
        body.append(el('h3', {}, '5 · Your first character and your game\'s name'), el('div', { class: 'row' }, ...heroes.map(h => { const b = el('div', { class: 'pick' + (h.id === S.hero ? ' on' : ''), onclick: () => { S.hero = h.id; draw(); } }); thumb(b, 'lib:' + h.png, h.w, h.h, 0, h.h > 32 ? 2 : 3); return b; })),
            el('div', { class: 'row' }, t, a), el('p', { class: 'hint' }, 'The game opens with a playable level, the hero, and a title → play → ending loop already on the timeline. The checklist under the tabs shows what is left.'), nav(true, create, '✔ Create my game'));
    }
    function create() {
        window.WIZ_NEW = true;
        try {
            const sup = NRFit.consolesFor(S.genre), con = sup.includes(S.platform) ? S.platform : sup[0];
            const pf = W.platformsFor(S.genre).find(p => p.id === con), K = NREngineKit;
            if (S.start === 'sample' && pf && pf.kit) { const p = K.start(pf.kit, { title: S.title }); if (S.author) p.meta.author = S.author; setProject(p); }
            else if (S.start === 'blank') { const base = newProject({ console: con, genre: S.genre === 'platformer' ? 'platformer' : 'platformer', style: S.style, hero: S.hero, title: S.title, author: S.author }); if (S.genre !== 'platformer') base.genre = S.genre; base.console = con; setProject(base); }
            else createFromWizard({ console: con, genre: S.genre, style: S.style, hero: S.hero, music: null, title: S.title, author: S.author });
            if (P && P.meta) { P.meta.title = S.title || P.meta.title; if (S.author) P.meta.author = S.author; }
            if (P && S.hero && P.sprites && S.start !== 'sample') { const h = LIB.sprites.find(x => x.id === S.hero); if (h) P.sprites.hero = spriteRef(h); }
            if (P && (!P.timeline || !P.timeline.length) && typeof NRTimeline !== 'undefined') { try { const k = P.kit && K.get(P.kit.engine); P.timeline = NRTimeline.forProject(P, k ? k.engine : undefined); } catch (e) { } }
            try { NRMemory.addNote(P, 'Started in the New Game Wizard: ' + T().name + ' for ' + con.toUpperCase() + ' (' + S.start + ').'); NRMemory.save(P); } catch (e) { }
            dirty = true; CHK_OPEN = true; bg.remove(); renderAll(); notify('Your game is ready. The checklist under the tabs shows what is left to do.');
        } catch (e) { notify('Could not create the game: ' + e.message); }
        window.WIZ_NEW = false;
    }
    function draw() { body.innerHTML = ''; body.append(head()); [s0, s1, s2, s3, s4][S.step](); }
    draw(); bg = modal('New game', body, []);
}
