/* Story & Banner tab (v1.5): the cutscene timeline (intro, before each level, ending) and the DS banner (icon + title lines shown by the DS menu / DraStic). */
const STORY = { slot: 'all' };
async function withBanner(rom, project) {
    const W = project || P; rom = applyPatches(rom);
    if (!W || !W.banner || (!W.banner.title && !W.banner.icon)) return rom;
    let icon = null; if (W.banner.icon) { const im = await loadImage(W.banner.icon), c = document.createElement('canvas'); c.width = im.width; c.height = im.height; const g = c.getContext('2d'); g.drawImage(im, 0, 0); icon = { w: c.width, h: c.height, data: g.getImageData(0, 0, c.width, c.height).data }; }
    return NRKit.patchBanner(rom, { title: W.banner.title, icon });
}
/* the game shell: title, story, menu and credits, for every game type on every console */
function shellPanel(box) {
    if (typeof NRShell === 'undefined' || !P) return;
    const Sh = NRShell;
    if (P) { const noCh = !(P.story && Array.isArray(P.story.chapters) && P.story.chapters.length); Sh.chapters(P); if (noCh) { Sh.syncChapters(P); dirty = true; } }
    const a = Sh.audit(P);
    const field = (label, path, value, long) => el('div', { class: 'row', style: 'margin:3px 0' }, el('label', { style: 'min-width:120px;font-size:12px' }, label),
        long ? el('textarea', { style: 'flex:1;min-height:44px', onchange: e => { Sh.set(P, path, e.target.value); dirty = true; } }, value)
             : el('input', { style: 'flex:1', value: value || '', onchange: e => { Sh.set(P, path, e.target.value); dirty = true; } }));
    const menu = el('div', {});
    const drawMenu = () => {
        menu.innerHTML = '';
        ((P.menu && P.menu.items) || []).forEach((it, i) => menu.append(el('div', { class: 'row' },
            el('input', { value: it.label, style: 'width:140px', onchange: e => { it.label = e.target.value; dirty = true; } }),
            el('select', { onchange: e => { it.action = e.target.value; dirty = true; } }, ...(Sh.MENU_ACTIONS || ['play', 'story', 'help', 'credits']).map(x => { const o = el('option', { value: x }, x); if (it.action === x) o.selected = true; return o; })),
            el('button', { class: 'alt', onclick: () => { P.menu.items.splice(i, 1); dirty = true; drawMenu(); } }, 'Remove'))));
        menu.append(el('button', { class: 'alt', onclick: () => { P.menu.items.push({ label: 'New item', action: 'story' }); dirty = true; drawMenu(); } }, '+ Add menu item'));
    };
    drawMenu();
    box.append(el('div', { class: 'pane' }, el('h2', {}, '🎬 Game shell: title, story, menu, credits'),
        el('p', { class: 'hint' }, 'Every game type on every console gets these, and they are what the player sees first. The DS arcade engine draws the title, story and credits as real screens (the scene router); the 2D engines play the story as cutscenes before the first level and after the last.'),
        el('p', { class: 'hint' }, a.ok ? '✓ The shell is complete.' : 'Missing: ' + a.missing.join(', ')),
        (() => {
            const cur = Sh.storyFor(P).id, pick = el('select', { onchange: e => { pick.dataset.id = e.target.value; } }, ...Sh.presets().map(x => { const o = el('option', { value: x.id }, x.name); if (x.id === cur) o.selected = true; return o; }));
            pick.dataset.id = cur;
            return el('div', { class: 'row wrap' }, el('b', {}, 'Story preset'), pick,
                el('button', { class: 'go', onclick: () => { const r = Sh.applyStory(P, pick.dataset.id); dirty = true; renderAll(); notify(r.ok ? 'Story set to ' + r.name + '. Every field below can still be edited.' : r.msg); } }, 'Use this story'),
                el('span', { class: 'hint' }, 'Starts from a story shaped for this engine, then you can rewrite every line.'));
        })(),
        field('Title', 'meta.title', P.meta && P.meta.title), field('Tagline', 'meta.tagline', P.meta && P.meta.tagline),
        field('Story: who you are', 'story.intro', P.story && P.story.intro, true),
        field('Story: what you do', 'story.goal', P.story && P.story.goal, true),
        field('Ending', 'story.ending', P.story && P.story.ending, true),
        el('h3', {}, 'Chapters: the full story, editable at any time'),
        el('p', { class: 'hint' }, 'Every game starts with a four-chapter arc written for its genre. Each chapter has a title, a speaker, a scene and a job for the player. Edit any line here and the game\u2019s Story page, cutscenes and timeline update together. Add, remove or reorder chapters whenever you like.'),
        chaptersPanel(),
        field('Credits', 'credits', P.credits, true),
        el('h3', {}, 'Start menu'),
        (() => {
            const look = (P.menu && P.menu.look) === 'studio' ? 'studio' : 'pokemon';
            const sel = el('select', { onchange: e => { P.menu = P.menu || {}; P.menu.look = e.target.value; dirty = true; notify(e.target.value === 'pokemon' ? 'The start and pause menus now use the cream handheld window with the ▶ cursor.' : 'The start and pause menus now use the studio’s dark gold window.'); } },
                ...[['pokemon', 'Handheld window: cream, ▶ cursor'], ['studio', 'Studio window: dark, gold']].map(([v, t]) => { const o = el('option', { value: v }, t); if (v === look) o.selected = true; return o; }));
            return el('div', { class: 'row wrap' }, el('b', {}, 'Window style'), sel,
                el('span', { class: 'hint' }, 'Frames the start menu and the pause menu. Saved with the project.'));
        })(),
        menu));
    function chaptersPanel() {
        const wrap = el('div', {});
        const draw = () => {
            wrap.innerHTML = '';
            const CS = Sh.chapters(P);
            CS.forEach((c, i) => {
                const sync = () => { Sh.syncChapters(P); dirty = true; };
                wrap.append(el('div', { class: 'gfxpanel' }, el('div', { class: 'row wrap' },
                    el('b', {}, 'Chapter ' + (i + 1)),
                    el('label', {}, 'Title ', el('input', { value: c.title || '', style: 'width:170px', oninput: e => { c.title = e.target.value; sync(); } })),
                    el('label', {}, 'Speaker ', el('input', { value: c.speaker || '', style: 'width:120px', oninput: e => { c.speaker = e.target.value; sync(); } })),
                    el('button', { class: 'mini alt', onclick: () => { if (i > 0) { [CS[i - 1], CS[i]] = [CS[i], CS[i - 1]]; sync(); draw(); } } }, '↑'),
                    el('button', { class: 'mini alt', onclick: () => { if (i < CS.length - 1) { [CS[i + 1], CS[i]] = [CS[i], CS[i + 1]]; sync(); draw(); } } }, '↓'),
                    el('button', { class: 'mini alt', onclick: () => { CS.splice(i, 1); sync(); draw(); } }, '🗑')),
                    el('textarea', { rows: 2, class: 'wide', oninput: e => { c.text = e.target.value; sync(); } }, c.text || ''),
                    el('label', { class: 'row' }, el('span', { style: 'min-width:90px;font-size:12px' }, 'Player\u2019s job'),
                        el('input', { style: 'flex:1', value: c.objective || '', oninput: e => { c.objective = e.target.value; sync(); } }))));
            });
            wrap.append(el('div', { class: 'row wrap' },
                el('button', { class: 'alt', onclick: () => { CS.push({ title: 'New chapter', speaker: 'Narrator', text: '', objective: '', chapter: CS.length + 1 }); Sh.syncChapters(P); dirty = true; draw(); } }, '+ Add chapter'),
                el('button', { class: 'alt', onclick: () => { P.story.chapters = Sh.chaptersFor(P); Sh.syncChapters(P); dirty = true; draw(); notify('The complete ' + Sh.storyFor(P).name + ' story arc is back. Every line is still editable.'); } }, '↺ Restore the full preset arc'),
                el('span', { class: 'hint' }, CS.length + ' chapters. The in-game Story page shows them one at a time.')));
        };
        draw();
        return wrap;
    }
}
/* branching dialogue (WP-5.2): write the talk as plain text, check it, and get the C header the game reads with nrdialog.h */
function dialoguePanel(box) {
    if (typeof NRDialog === 'undefined' || !P) return;
    P.dialogue = P.dialogue || { src: '@hello\nKEEPER: Welcome! What can I do for you?\n? Tell me more -> more\n? Nothing -> end\n@more [set asked]\nKEEPER: Ask me anything.\n-> hello\n' };
    const out = el('pre', { style: 'white-space:pre-wrap;font-size:12px;margin:4px 0' }), ta = el('textarea', { style: 'width:100%;min-height:150px;font-family:monospace', onchange: e => { P.dialogue.src = e.target.value; dirty = true; check(); } }, P.dialogue.src);
    const check = () => { const r = NRDialog.compile(ta.value); out.textContent = r.ok ? 'OK: ' + r.bytes.length + ' bytes, ' + Object.keys(r.entries).length + ' conversations (' + Object.keys(r.entries).join(', ') + '), ' + Object.keys(r.flags).length + ' flags.' + (r.warnings.length ? '\nWarnings:\n' + r.warnings.join('\n') : '') : 'Fix these first:\n' + r.errors.join('\n'); out.style.color = r.ok ? '' : '#d44'; return r; };
    box.append(el('div', { class: 'pane' }, el('h2', {}, '💬 Branching dialogue'),
        el('p', { class: 'hint' }, '@name starts a conversation. SPEAKER: text is a line. ? choice -> target gives the player a choice (up to 3; add [if flag] to show it only after a flag is set). [set flag] remembers something, [do action] asks the game to act (open a shop). -> target jumps. The game plays it with engine/common/nrdialog.h; the Moonlight Holler store keeper already does.'),
        ta, el('div', { class: 'row' }, el('button', { class: 'go', onclick: check }, 'Check'),
            el('button', { class: 'alt', onclick: () => { const r = check(); if (r.ok) download('dialog.h', r.header, 'text/plain'); } }, 'Download C header'),
            el('button', { class: 'alt', onclick: () => { const r = check(); if (!r.ok) return; const k = Object.keys(r.entries)[0]; out.textContent = NRDialog.transcript(r.bytes, [0, 0, 0], r.entries[k], 0).join('\n'); } }, 'Preview first choices')), out));
    check();
}
/* HUD layout (WP-5.3): pieces at screen anchors, drawn by engine/common/nrhud.h; the preview uses the same placing rules as the C code */
function hudPanel(box) {
    if (typeof NRHudLayout === 'undefined' || !P) return; const H = NRHudLayout;
    P.hud = P.hud || { console: 'ds', pieces: [{ kind: 'value', anchor: 'TL', text: 'SCORE %d', src: 0, src2: 0, color: 'white' }, { kind: 'meter', anchor: 'BL', text: 'HEALTH', src: 1, src2: 2, color: 'green' }, { kind: 'timer', anchor: 'TC', text: '', src: 3, src2: 0, color: 'white' }] };
    const cv = el('canvas', { width: 320, height: 240, style: 'background:#223;border:1px solid #556;max-width:100%' }), msg = el('div', { class: 'hint' }), rows = el('div', {});
    const vals = [1200, 60, 100, 95, 0, 0, 0, 0], col = n => '#' + ((H.COLORS[n] || 0xFFFF) >>> 0).toString(16).padStart(4, '0');
    const c565 = n => { const c = H.COLORS[n] || 0xFFFF, r = (c >> 11) * 255 / 31 | 0, g = (c >> 5 & 63) * 255 / 63 | 0, b = (c & 31) * 255 / 31 | 0; return `rgb(${r},${g},${b})`; };
    const draw = () => { const sc = H.SCREENS[P.hud.console], g = cv.getContext('2d'); cv.width = sc.w; cv.height = sc.h; g.fillStyle = '#334'; g.fillRect(0, 0, sc.w, sc.h); g.strokeStyle = '#668'; g.strokeRect(sc.safe, sc.safe, sc.w - 2 * sc.safe, sc.h - 2 * sc.safe); g.font = '8px monospace'; g.textBaseline = 'top';
        const pv = H.preview(P.hud.pieces, P.hud.console, vals); pv.forEach((q, i) => { const p = P.hud.pieces[i]; g.fillStyle = '#000'; g.fillText(q.text, q.x + 1, q.y + 1); g.fillStyle = c565(p.color); g.fillText(q.text, q.x, q.y); if (p.kind === 'meter') { g.fillStyle = '#111'; g.fillRect(q.x + 2, q.y + 9, 96, 3); g.fillStyle = c565(p.color); g.fillRect(q.x + 2, q.y + 9, 60, 3); } });
        const e = H.validate(P.hud.pieces, P.hud.console); msg.textContent = e.length ? 'Fix: ' + e.join('; ') : 'Layout is valid: ' + P.hud.pieces.length + ' pieces.'; msg.style.color = e.length ? '#d44' : ''; };
    const sel = (opts, v, f) => el('select', { onchange: e => { f(e.target.value); dirty = true; redraw(); } }, ...opts.map(o => { const x = el('option', { value: o }, o); if (o === v) x.selected = true; return x; }));
    const redraw = () => { rows.innerHTML = ''; P.hud.pieces.forEach((p, i) => rows.append(el('div', { class: 'row' }, sel(H.KINDS, p.kind, v => p.kind = v), sel(H.ANCHORS, p.anchor, v => p.anchor = v),
        el('input', { value: p.text, style: 'width:110px', onchange: e => { p.text = e.target.value; dirty = true; draw(); } }), el('span', { class: 'hint' }, 'number'), el('input', { type: 'number', value: p.src, min: 0, max: 31, style: 'width:46px', onchange: e => { p.src = +e.target.value; dirty = true; draw(); } }),
        el('input', { type: 'number', value: p.src2, min: 0, max: 31, style: 'width:46px', title: 'max (meters)', onchange: e => { p.src2 = +e.target.value; dirty = true; draw(); } }), sel(Object.keys(H.COLORS), p.color, v => p.color = v),
        el('button', { class: 'alt', onclick: () => { P.hud.pieces.splice(i, 1); dirty = true; redraw(); } }, 'Remove')))); draw(); };
    box.append(el('div', { class: 'pane' }, el('h2', {}, '🧭 HUD layout'), el('p', { class: 'hint' }, 'Pieces sit at screen corners inside the safe area and stack so they never overlap. label = fixed text, value = text with one %d, meter = label + number + max, timer = seconds, clock = minutes of the day. The game draws it with nrhud.h; Moonlight Holler DS top bar already does.'),
        el('div', { class: 'row' }, el('b', {}, 'Console'), sel(Object.keys(H.SCREENS), P.hud.console, v => P.hud.console = v), el('button', { class: 'alt', onclick: () => { P.hud.pieces.push(H.piece('label')); dirty = true; redraw(); } }, '+ Add piece'),
            el('button', { class: 'alt', onclick: () => { const r = H.compile(P.hud.pieces, 'NR_HUD'); if (r.ok) download('hud_gen.h', r.header, 'text/plain'); else msg.textContent = 'Fix: ' + r.errors.join('; '); } }, 'Download C header')), rows, cv, msg));
    redraw();
}
function packPanel(box) {
    if (typeof NRPackFile === 'undefined' || !P) return; const K = NRPackFile, msg = el('div', { class: 'hint' });
    const nm = el('input', { value: 'My pack', style: 'width:120px' }), au = el('input', { value: '', placeholder: 'author', style: 'width:100px' }), li = el('input', { value: 'CC-BY-4.0', style: 'width:90px' }), co = el('input', { type: 'checkbox', checked: true });
    const parts = K.PARTS.map(x => ({ x, c: el('input', { type: 'checkbox', checked: true }) }));
    const file = el('input', { type: 'file', accept: '.nrpack,application/json', onchange: e => { const f = e.target.files[0]; if (!f) return; f.text().then(t => { let pk; try { pk = JSON.parse(t); } catch (er) { msg.textContent = 'Not a pack file.'; return; } const r = K.importPack(P, pk); dirty = true; msg.textContent = r.ok ? 'Imported ' + r.added + ' items' + (r.renamed.length ? ' (renamed: ' + r.renamed.join(', ') + ')' : '') + '.' : 'Refused: ' + r.problems.join('; '); }); } });
    box.append(el('div', { class: 'pane' }, el('h2', {}, '📦 Packs'), el('p', { class: 'hint' }, 'Export sprites, tiles, songs and recipes as a .nrpack file with its licence, or import one made in another project. Nothing is overwritten; clashing names get _2.'),
        el('div', { class: 'row' }, nm, au, li, el('label', {}, co, ' commercial use OK')), el('div', { class: 'row' }, ...parts.map(q => el('label', {}, q.c, ' ' + q.x + ' '))),
        el('div', { class: 'row' }, el('button', { onclick: () => { const pk = K.exportPack(P, { name: nm.value, author: au.value, licence: { id: li.value, text: '', commercial: co.checked }, parts: parts.filter(q => q.c.checked).map(q => q.x) }); const c = K.check(pk); if (!c.ok) { msg.textContent = 'Fix: ' + c.problems.join('; '); return; } download((nm.value || 'pack').replace(/[^A-Za-z0-9_-]/g, '_') + '.nrpack', JSON.stringify(pk), 'application/json'); msg.textContent = 'Exported.'; } }, 'Export pack'), el('span', { class: 'hint' }, ' Import: '), file), msg));
}
function storyTab(main) {
    const box = el('div', { class: 'pane' }); shellPanel(main); dialoguePanel(main); hudPanel(main); packPanel(main); P.cutscenes = P.cutscenes || []; const CS = P.cutscenes, n = P.levels.length;
    box.append(el('h2', {}, '🎬 Story & Banner'), el('p', { class: 'hint' }, 'Cutscenes play on the Nintendo DS platformer ROM: an intro after the title screen, a scene before any level, and an ending after the last level. A / START / touch moves on. (SNES and the PC page do not play cutscenes yet.)'));
    const slots = [['all', 'All'], ['intro', 'Intro'], ...P.levels.map((l, i) => ['level' + i, 'Before ' + (i + 1)]), ['ending', 'Ending']];
    const count = k => CS.filter(c => k === 'all' || slotOf(c) === k).length, slotOf = c => c.when === 'ending' ? 'ending' : c.when === 'level' ? 'level' + (c.level | 0) : 'intro';
    box.append(el('div', { class: 'row wrap' }, ...slots.map(([k, l]) => el('button', { class: 'mini ' + (STORY.slot === k ? '' : 'alt'), onclick: () => { STORY.slot = k; renderAll(); } }, `${l} (${count(k)})`))));
    const list = el('div', {});
    CS.forEach((c, i) => { if (STORY.slot !== 'all' && slotOf(c) !== STORY.slot) return;
        const when = el('select', { onchange: e => { c.when = e.target.value; dirty = true; renderAll(); } }, ...[['intro', 'Intro'], ['level', 'Before level'], ['ending', 'Ending']].map(([v, t]) => { const o = el('option', { value: v }, t); if ((c.when || 'intro') === v) o.selected = true; return o; }));
        list.append(el('div', { class: 'tech' }, el('div', { class: 'row wrap' }, when,
            (c.when === 'level') ? el('label', {}, 'Level ', el('input', { type: 'number', min: 1, max: n, value: (c.level | 0) + 1, style: 'width:56px', onchange: e => { c.level = Math.max(0, Math.min(n - 1, +e.target.value - 1)); dirty = true; renderAll(); } })) : '',
            el('label', {}, 'Who ', el('input', { value: c.speaker || '', style: 'width:130px', oninput: e => { c.speaker = e.target.value.slice(0, 23); dirty = true; } })),
            el('label', {}, 'Seconds ', el('input', { type: 'number', min: 1, max: 30, step: 0.5, value: (c.duration || 300) / 60, style: 'width:60px', onchange: e => { c.duration = Math.round(Math.max(1, +e.target.value) * 60); dirty = true; } })),
            el('button', { class: 'mini alt', onclick: () => { if (i > 0) { [CS[i - 1], CS[i]] = [CS[i], CS[i - 1]]; dirty = true; renderAll(); } } }, '↑'), el('button', { class: 'mini alt', onclick: () => { if (i < CS.length - 1) { [CS[i + 1], CS[i]] = [CS[i], CS[i + 1]]; dirty = true; renderAll(); } } }, '↓'),
            el('button', { class: 'mini alt', onclick: () => { CS.splice(i, 1); dirty = true; renderAll(); } }, '🗑')),
            el('textarea', { rows: 2, class: 'wide', maxlength: 159, oninput: e => { c.text = e.target.value; dirty = true; } }, c.text || ''), el('small', {}, 'Up to 159 letters. It wraps by itself.'))); });
    if (!list.children.length) list.append(el('p', { class: 'hint' }, 'No scenes here yet.'));
    const add = w => { const s = STORY.slot; CS.push({ when: s === 'ending' ? 'ending' : /^level/.test(s) ? 'level' : 'intro', level: /^level/.test(s) ? +s.slice(5) : 0, speaker: '', text: '', duration: 300 }); dirty = true; renderAll(); };
    box.append(list, el('div', { class: 'row' }, el('button', { class: 'go', onclick: add }, '+ Add a scene'), el('button', { onclick: () => storyPreview(CS.filter(c => STORY.slot === 'all' || slotOf(c) === STORY.slot)) }, '▶ Preview')));
    /* banner */
    const B = P.banner = P.banner || { title: (P.meta.title || 'My Game') + '\nMade with Notareal\nGame Studio', icon: '' };
    const cv = el('canvas', { width: 32, height: 32, style: 'width:96px;height:96px;image-rendering:pixelated;background:#222' });
    const draw = async () => { const g = cv.getContext('2d'); g.clearRect(0, 0, 32, 32); if (B.icon) { const im = await loadImage(B.icon), s = Math.min(32 / im.width, 32 / im.height); g.imageSmoothingEnabled = false; g.drawImage(im, (32 - im.width * s) / 2, (32 - im.height * s) / 2, im.width * s, im.height * s); } };
    draw();
    const file = el('input', { type: 'file', accept: 'image/png,image/jpeg,image/gif', onchange: async e => { const f = e.target.files[0]; if (!f) return; B.icon = await new Promise(r => { const fr = new FileReader(); fr.onload = () => r(fr.result); fr.readAsDataURL(f); }); dirty = true; draw(); } });
    const hero = el('button', { onclick: async () => { const sp = P.sprites.hero || Object.values(P.sprites)[0]; if (!sp) return; const im = await loadImage(sp.image), c = document.createElement('canvas'); c.width = sp.w; c.height = sp.h; c.getContext('2d').drawImage(im, 0, 0, sp.w, sp.h, 0, 0, sp.w, sp.h); B.icon = c.toDataURL('image/png'); dirty = true; draw(); } }, 'Use my hero');
    const lines = el('textarea', { rows: 3, style: 'width:260px', maxlength: 100, oninput: e => { B.title = e.target.value; dirty = true; } }, B.title || '');
    box.append(el('h3', {}, 'DS banner (icon and title in the DS menu)'), el('p', { class: 'hint' }, 'The icon is scaled to 32x32 with 15 colours. Up to 3 title lines. Applied to every DS ROM you export (platformer, world, puzzle, fight, arcade). Check it on the RG DS Plus in DraStic.'),
        el('div', { class: 'row wrap' }, cv, el('div', {}, lines, el('div', { class: 'row' }, file, hero, el('button', { class: 'alt', onclick: () => { B.icon = ''; dirty = true; renderAll(); } }, 'Clear icon')))));
    main.append(box);
}
function storyPreview(scenes) {
    if (!scenes.length) { notify('No scenes to preview.'); return; }
    let i = 0; const t = el('div', { style: 'min-height:90px;background:#9cd;color:#112;padding:12px;font:15px monospace;text-align:center' }), show = () => { const c = scenes[i]; t.replaceChildren(el('b', {}, c.speaker || ''), el('p', {}, c.text || '')); };
    show(); modal('Scene preview', el('div', {}, t, el('small', {}, `Scene ${1} of ${scenes.length}`)), [['Next', () => { i++; if (i >= scenes.length) return true; show(); return false; }, 'go'], ['Close', () => true, 'alt']]);
}
