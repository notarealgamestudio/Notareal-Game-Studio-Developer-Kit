/* editor_scenes.js - the Cutscene builder tab: one scene = world + characters + text + audio, for EVERY engine.
   The list on the left is the project's P.cutscenes; the picture is NRCutscene.frame (the same renderer the Timeline
   uses), so what is set here is what plays. "Put them in the game" writes cutscene / dialogue steps into the Timeline
   in intro / before-world / ending order, which is what the preview, the PC package and the small-console cutscene
   tables read. */
const SCS = { id: null, t: 0, line: 0, timer: 0, playAll: -1 };

function scSceneLines(s) {
    const all = ((s && s.lines) || []).filter(l => l && (l.text || l.speaker));
    return all.length ? all : [{ speaker: (s && s.speaker) || '', text: (s && s.text) || '' }];
}
function scLiveDraw() {
    const cv = document.getElementById('scCanvas'); if (!cv || !P || typeof NRCutscene === 'undefined') return;
    const s = NRCutscene.scenes(P).find(x => x.id === SCS.id); if (!s) return;
    const g = cv.getContext('2d'); g.setTransform(1, 0, 0, 1, 0, 0); g.imageSmoothingEnabled = false;
    g.fillStyle = '#0b0d14'; g.fillRect(0, 0, cv.width, cv.height);
    g.save(); g.scale(cv.width / 320, cv.height / 240);
    try { NRCutscene.frame(P, s, g, { w: 320, h: 240, t: SCS.t, line: SCS.line | 0 }); } catch (e) { g.fillStyle = '#f88'; g.font = '10px monospace'; g.fillText('Scene could not be drawn: ' + e.message, 8, 20); }
    g.restore();
}
function scRedraw() {
    scLiveDraw();
    const cap = document.getElementById('scCaption'); if (!cap || !P || typeof NRCutscene === 'undefined') return;
    const s = NRCutscene.scenes(P).find(x => x.id === SCS.id); if (!s) return;
    const w = NRCutscene.worldOf(P, s.world), mus = s.music == null ? 'no music' : ((NRCutscene.music(P)[s.music] || {}).name || 'song ' + (s.music + 1));
    const n = scSceneLines(s).length;
    cap.textContent = (NRCutscene.ENGINE_NAME[s.engine] || s.engine) + ' · ' + (w ? w.name : 'no world') + ' · ' + (s.cast || []).join(', ') + ' · ' + mus + (n > 1 ? ' · dialogue, ' + n + ' lines' : '') + (s.sfx ? ' · sfx ' + s.sfx : '') + (s.shot ? ' · ' + NRCutscene.SHOTS[s.shot] : '');
}
function scStopPlay() { if (SCS.timer) clearInterval(SCS.timer); SCS.timer = 0; SCS.t = 0; SCS.line = 0; SCS.playAll = -1; scRedraw(); }
function scPlay(from) {
    const all = NRCutscene.scenes(P); if (!all.length) return notify('Make a scene first.');
    scStopPlay(); SCS.t = 0; SCS.line = 0;
    let i = from == null ? all.findIndex(s => s.id === SCS.id) : from; if (i < 0) i = 0;
    SCS.id = all[i].id; SCS.playAll = from == null ? -1 : i;
    renderAll();
    SCS.timer = setInterval(() => {
        if (SCS.playAll >= 0) i = SCS.playAll;
        const s = all[i] || {}, lines = scSceneLines(s);
        SCS.t += 2;
        let acc = 0, li = 0;
        for (let k = 0; k < lines.length; k++) { const d = String(lines[k].text || '').length * 1.6 + 40; if (SCS.t >= acc + d) { acc += d; li = k + 1; } else break; }
        if (li >= lines.length) {
            if (SCS.playAll >= 0 && SCS.playAll + 1 < all.length) { SCS.playAll++; SCS.id = all[SCS.playAll].id; SCS.t = 0; SCS.line = 0; renderAll(); return; }
            scStopPlay(); return;
        }
        SCS.line = li; scLiveDraw();
    }, 30);
}
function scPlayClick() { scPlay(null); }
function scPlayAll() { scPlay(0); }
async function scHearMusic(i) {
    const song = (P.songs || [])[i]; if (!song) return notify('Pick a song (Music tab) first.');
    if (typeof NRMusic === 'undefined') return notify('The music engine is not loaded here.');
    try {
        const ac = AC(), r = NRMusic.renderSong(JSON.parse(JSON.stringify(song)), 32768, 1), b = ac.createBuffer(2, r.L.length, r.sr);
        b.copyToChannel(r.L, 0); b.copyToChannel(r.R, 1);
        const src = ac.createBufferSource(); src.buffer = b; src.connect(ac.destination); src.start();
        setTimeout(() => { try { src.stop(); } catch (e) { } }, 4000);
    } catch (e) { notify('That song could not be played here.'); }
}

function scenesTab(main) {
    const C = NRCutscene, box = el('div', { class: 'pane' });
    P.cutscenes = C.scenes(P);
    const worlds = C.worlds(P), cast = C.cast(P), music = C.music(P), sfx = C.sfx();
    if (!P.cutscenes.length) P.cutscenes.push(C.scene(P, { title: 'Intro', text: '', when: 'intro' }));
    let cur = P.cutscenes.find(s => s.id === SCS.id) || P.cutscenes[0]; SCS.id = cur.id;
    const touch = () => { dirty = true; scRedraw(); };
    const after = () => { scRedraw(); renderAll(); };

    box.append(el('h2', {}, '🎬 Cutscene builder (every engine)'),
        el('p', { class: 'hint' }, 'Every engine can open with a scene: pick the WORLD it happens in (a platformer level, an RPG map, an arcade or sport engine, the fight ring, the puzzle board, the rhythm set, the bracelet shop, the god sim, the western town, the farm), put CHARACTERS in the shot, write what they SAY (one line or a whole conversation) and choose the MUSIC and SOUND CUE. The picture is drawn by the cutscene renderer the Timeline plays, so the shot you see is the shot in the game.'));

    /* ---- the scene strip ---- */
    const strip = el('div', { class: 'row wrap' });
    const sceneLine = s => {
        const w = C.worldOf(P, s.world), when = s.when === 'ending' ? 'Ending' : s.when === 'level' ? 'Before world ' + ((s.level | 0) + 1) : 'Intro';
        return (s.title || 'Scene') + ' · ' + when + ' · ' + (w ? w.name : 'no world');
    };
    P.cutscenes.forEach((s, i) => strip.append(el('div', { class: 'tech', style: 'padding:6px 8px;min-width:170px;max-width:230px' },
        el('div', { class: 'row', style: 'justify-content:space-between' }, el('button', { class: 'mini ' + (s.id === SCS.id ? '' : 'alt'), onclick: () => { SCS.id = s.id; SCS.t = 0; SCS.line = 0; renderAll(); } }, (i + 1) + '. ' + (s.title || 'Scene')),
            el('span', {}, el('button', { class: 'mini alt', title: 'Play from here', onclick: () => scPlay(i) }, '▶'), el('button', { class: 'mini alt', title: 'Move earlier', onclick: () => { if (i) { [P.cutscenes[i - 1], P.cutscenes[i]] = [P.cutscenes[i], P.cutscenes[i - 1]]; touch(); after(); } } }, '←'), el('button', { class: 'mini alt', onclick: () => { if (i < P.cutscenes.length - 1) { [P.cutscenes[i + 1], P.cutscenes[i]] = [P.cutscenes[i], P.cutscenes[i + 1]]; touch(); after(); } } }, '→'))),
        el('small', { class: 'hint' }, sceneLine(s)))));
    box.append(strip, el('div', { class: 'row wrap' },
        el('button', { class: 'go', onclick: () => { const s = C.scene(P, { title: 'Scene ' + (P.cutscenes.length + 1) }); P.cutscenes.push(s); SCS.id = s.id; touch(); after(); } }, '+ New scene'),
        el('button', { class: 'alt', onclick: () => { const c = JSON.parse(JSON.stringify(cur)); c.id = C.newId(); c.title = (c.title || 'Scene') + ' copy'; P.cutscenes.splice(P.cutscenes.indexOf(cur) + 1, 0, c); SCS.id = c.id; touch(); after(); } }, '⧉ Duplicate'),
        el('button', { class: 'alt', onclick: () => { if (P.cutscenes.length < 2) return notify('A game needs at least one scene here.'); P.cutscenes.splice(P.cutscenes.indexOf(cur), 1); SCS.id = P.cutscenes[0].id; touch(); after(); } }, '🗑 Delete'),
        el('button', { class: 'alt', onclick: scPlayAll }, '▶ Play all'),
        el('button', { class: 'go', onclick: () => {
            if (typeof NRTimeline === 'undefined') return notify('The timeline is not loaded here.');
            C.save(P, P.cutscenes); const tl = C.applyTimeline(P);
            const n = tl.filter(s => (s.type === 'cutscene' || s.type === 'dialogue') && s.scene).length;
            P.tlTouched = true; dirty = true;
            notify(n + ' scene' + (n === 1 ? '' : 's') + ' put into the Timeline (intro, before each world, ending). Press ▶ Play in the Timeline tab to watch the game.');
            renderAll();
        } }, '🎬 Put them in the game timeline')));

    /* ---- the picture ---- */
    const cv = el('canvas', { width: 640, height: 480, id: 'scCanvas', class: 'pix', style: 'width:min(100%,640px);background:#0b0d14;border:1px solid #3d3460;border-radius:10px;image-rendering:pixelated' });
    const cap = el('div', { class: 'hint', id: 'scCaption' });
    const tools = el('div', {});

    /* ---- one scene's settings ---- */
    const field = (label, input) => el('div', { class: 'row wrap', style: 'margin:3px 0' }, el('label', { style: 'min-width:104px;font-size:12px' }, label), input);
    const numIn = (v, lo, hi, step, on, w) => el('input', { type: 'number', min: lo, max: hi, step: step || 1, value: v, style: 'width:' + (w || 64) + 'px', onchange: e => on(Math.max(lo, Math.min(hi, +e.target.value || lo))) });

    const titleIn = el('input', { value: cur.title || '', style: 'flex:1', maxlength: 30, oninput: e => { cur.title = e.target.value; touch(); } });
    const whenSel = el('select', { onchange: e => { cur.when = e.target.value; touch(); renderAll(); } }, ...Object.entries(C.WHENS).map(([k, n]) => { const o = el('option', { value: k }, n); if (cur.when === k) o.selected = true; return o; }));
    const lvlSel = el('select', { onchange: e => { cur.level = +e.target.value; touch(); } }, ...worlds.map((w, i) => { const o = el('option', { value: i }, (i + 1) + '. ' + w.name); if ((cur.level | 0) === i) o.selected = true; return o; }));
    const worldSel = el('select', { onchange: e => { const w = worlds.find(x => x.id === e.target.value); cur.world = e.target.value; cur.engine = w ? w.engine : cur.engine; touch(); renderAll(); } },
        el('option', { value: '' }, '- pick a world -'), ...worlds.map(w => { const o = el('option', { value: w.id }, w.name + '  (' + (C.ENGINE_NAME[w.engine] || w.engine) + ')'); if (cur.world === w.id) o.selected = true; return o; }));
    const castRow = el('div', { class: 'row wrap' });
    const drawCast = () => {
        castRow.innerHTML = '';
        if (!cast.length) return castRow.append(el('span', { class: 'hint' }, 'No characters yet: add some in the Characters tab.'));
        cast.forEach(c => {
            const on = (cur.cast || []).includes(c.name);
            castRow.append(el('button', { class: 'mini ' + (on ? '' : 'alt'), title: on ? 'Click to take them out of the shot' : 'Click to put them in the shot', onclick: () => {
                if (!on && (cur.cast || []).length >= 3) return notify('Three characters fit in a shot.');
                cur.cast = (cur.cast || []).filter(n => n !== c.name);
                if (!on) cur.cast.push(c.name);
                touch(); drawCast();
            } }, (on ? '✓ ' : '+ ') + c.name));
        });
    };
    drawCast();
    const speakerSel = el('select', { onchange: e => { cur.speaker = e.target.value; touch(); } }, el('option', { value: '' }, 'Narrator'),
        ...cast.map(c => { const o = el('option', { value: c.name }, c.name); if (cur.speaker === c.name) o.selected = true; return o; }));
    const textIn = el('textarea', { rows: 3, style: 'width:100%;max-width:520px', maxlength: 300, oninput: e => { cur.text = e.target.value; touch(); } }, cur.text || '');
    /* dialogue: more than one line turns the scene into a conversation, each line typed out in the same shot */
    const linesBox = el('div', {});
    const drawLines = () => {
        linesBox.innerHTML = '';
        const L = cur.lines || [];
        if (!L.length) { linesBox.append(el('p', { class: 'hint' }, 'One line. Press the button below to turn this scene into a conversation.')); }
        L.forEach((l, i) => linesBox.append(el('div', { class: 'row wrap' }, el('b', { style: 'width:20px' }, (i + 1) + '.'),
            el('select', { onchange: e => { l.speaker = e.target.value; touch(); } }, el('option', { value: '' }, 'Narrator'), ...cast.map(c => { const o = el('option', { value: c.name }, c.name); if (l.speaker === c.name) o.selected = true; return o; })),
            el('input', { value: l.text || '', style: 'flex:1;min-width:200px', maxlength: 160, oninput: e => { l.text = e.target.value; touch(); } }),
            el('button', { class: 'mini alt', onclick: () => { L.splice(i, 1); touch(); drawLines(); } }, '🗑'))));
        linesBox.append(el('button', { class: 'alt', onclick: () => { cur.lines = cur.lines || []; cur.lines.push({ speaker: cur.speaker || (cast[0] || {}).name || '', text: '' }); touch(); drawLines(); } }, '+ Add a line'));
    };
    drawLines();
    const musicSel = el('select', { onchange: e => { cur.music = e.target.value === '' ? null : +e.target.value; touch(); } }, el('option', { value: '' }, 'No music'),
        ...music.map(m => { const o = el('option', { value: m.i }, '♪ ' + m.name); if (cur.music === m.i) o.selected = true; return o; }));
    const sfxSel = el('select', { onchange: e => { cur.sfx = e.target.value; touch(); } }, el('option', { value: '' }, 'No sound cue'),
        ...sfx.map(k => { const o = el('option', { value: k }, k); if (cur.sfx === k) o.selected = true; return o; }));
    const shotSel = el('select', { onchange: e => { cur.shot = e.target.value; touch(); } }, ...Object.entries(C.SHOTS).map(([k, n]) => { const o = el('option', { value: k }, n); if (cur.shot === k) o.selected = true; return o; }));
    const transSel = el('select', { onchange: e => { cur.transition = e.target.value; touch(); } }, ...(typeof NRTimeline !== 'undefined' ? Object.entries(NRTimeline.TRANSITIONS) : [['cut', 'Cut']]).map(([k, n]) => { const o = el('option', { value: k }, n); if ((cur.transition || 'cut') === k) o.selected = true; return o; }));

    tools.append(el('h3', {}, 'This scene'),
        field('Title', titleIn),
        field('Plays', whenSel),
        cur.when === 'level' ? field('Before world', lvlSel) : '',
        field('World', worldSel),
        field('Characters', castRow),
        field('Who talks', speakerSel),
        field('Text', textIn),
        field('Dialogue', linesBox),
        field('Music', el('div', { class: 'row' }, musicSel, el('button', { class: 'mini alt', title: 'Hear this song', onclick: () => scHearMusic(cur.music) }, '▶'))),
        field('Sound cue', el('div', { class: 'row' }, sfxSel, el('button', { class: 'mini alt', title: 'Hear this cue', onclick: () => { if (!cur.sfx) return notify('Pick a cue first.'); if (typeof playRef === 'function') playRef(P.sfx && P.sfx[cur.sfx]); } }, '▶'))),
        field('Shot', shotSel),
        field('Comes in with', transSel),
        field('On screen for', el('span', {}, numIn((cur.dur || 300) / 60, .5, 20, .5, v => { cur.dur = Math.round(v * 60); touch(); }), ' seconds')),
        el('p', { class: 'hint' }, 'With more than one dialogue line the scene becomes a conversation: Z (A / START on a handheld) advances line by line, and every line is typed out in the same shot.'),
        el('div', { class: 'row wrap' },
            el('button', { class: 'go', onclick: scPlayClick }, '▶ Play this scene'),
            el('button', { class: 'alt', onclick: () => { SCS.t = 0; SCS.line = 0; scRedraw(); } }, '⟲ Start the typing again'),
            el('button', { class: 'alt', onclick: () => {
                cur.lines = cur.lines || [];
                if (!cur.lines.length && (cur.text || cur.speaker)) cur.lines.push({ speaker: cur.speaker || '', text: cur.text || '' });
                cur.lines.push({ speaker: cur.speaker || (cast[0] || {}).name || '', text: '' });
                touch(); drawLines();
            } }, '💬 Turn into a dialogue')));
    box.append(el('div', { class: 'split' }, tools, el('div', {}, cv, cap)));
    main.append(box);

    /* ---- audio on every level / map ---- */
    const audio = C.levelAudio(P), audioBox = el('div', { class: 'pane' }, el('h2', {}, '🔊 Audio on every level and map'),
        el('p', { class: 'hint' }, 'Each level or world map plays its own song and can carry a sound cue (the Timeline steps and the PC package use both; the DS / SNES platformer reads the song). Cutscenes set their own music above.'));
    if (!audio.length) audioBox.append(el('p', { class: 'hint' }, 'Make a level (Platformer / Levels tab) or an open-world map (World tab) and its audio settings appear here.'));
    audio.forEach(a => audioBox.append(el('div', { class: 'row wrap' }, el('b', { style: 'min-width:120px' }, a.name),
        el('label', {}, '♪ ', el('select', { onchange: e => { a.set(+e.target.value); dirty = true; } }, ...((P.songs || []).length ? (P.songs || []).map((s, i) => { const o = el('option', { value: i }, s.name || s.style || 'Song ' + (i + 1)); if ((a.song | 0) === i) o.selected = true; return o; }) : [(() => { const o = el('option', { value: 0 }, 'No songs yet (Music tab)'); return o; })()]))),
        el('label', {}, 'Cue ', el('select', { onchange: e => {
            if (a.kind === 'level') { P.levels[a.index].sfx = e.target.value; } else { const m = ((P.world && P.world.maps) || []).find(m => m.id === a.index); if (m) m.sfx = e.target.value; }
            dirty = true;
        } }, el('option', { value: '' }, '- none -'), ...sfx.map(k => { const o = el('option', { value: k }, k); if (a.sfx === k) o.selected = true; return o; }))))));
    box.append(audioBox);

    /* ---- what this reaches ---- */
    const byEngine = {};
    worlds.forEach(w => { (byEngine[w.engine] = byEngine[w.engine] || []).push(w.name); });
    const cover = el('div', { class: 'pane' }, el('h2', {}, '🛠 What a scene can use in this project'),
        el('p', { class: 'hint' }, 'The builder is engine-agnostic: every world and every character the project has can be put in a scene, on top of the engine that plays it.'));
    if (!worlds.length) cover.append(el('p', { class: 'hint' }, 'No worlds yet: this project has no level, map or engine content to stand a scene in.'));
    Object.entries(byEngine).forEach(([e, list]) => cover.append(el('div', { class: 'row wrap' }, el('b', { style: 'min-width:150px' }, C.ENGINE_NAME[e] || e), el('span', {}, list.join(' · ')))));
    cover.append(el('p', { class: 'hint' }, (cast.length ? cast.length + ' characters can stand in a shot' : 'No characters yet') + ' · ' + music.length + ' song(s) · ' + sfx.length + ' sound cues.'));
    box.append(cover);

    setTimeout(scRedraw, 0);
}
