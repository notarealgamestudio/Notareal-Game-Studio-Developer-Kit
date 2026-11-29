/* test_cutscene.js - the Cutscene builder (kit/nrcutscene.js): every engine can host a scene, the frame draws, the
 * scene becomes a Timeline step and plays, and the level/map audio is written where the engines read it.
 * Runs from ds/tools: node ../tests/test_cutscene.js */
'use strict';
const path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js');
const C = require('../kit/nrcutscene.js'), T = require('../kit/nrtimeline.js'), base = require('../examples/lakewood_run.json');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('  ok   ' + n); } catch (e) { fail++; console.log('  FAIL ' + n + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };
const ctx = () => { const g = { font: '', fillStyle: '', strokeStyle: '', textAlign: '', lineWidth: 1, globalAlpha: 1, canvas: { width: 320, height: 240 } }; for (const k of ['fillRect', 'strokeRect', 'clearRect', 'fillText', 'beginPath', 'closePath', 'moveTo', 'lineTo', 'arc', 'fill', 'stroke', 'save', 'restore', 'translate', 'rotate', 'scale', 'setTransform']) g[k] = () => {}; g.createLinearGradient = () => ({ addColorStop() {} }); return g; };
const project = () => {
    const P = JSON.parse(JSON.stringify(base));
    P.console = 'pc';
    P.songs = P.songs || [{ name: 'Main theme' }, { name: 'Tension' }];
    P.cast = P.cast || [
        { name: 'Bmac', role: 'hero', skin: 2, hair: 1, top: 3, pants: 2 },
        { name: 'Ruiz', role: 'ally', skin: 4, hair: 2, top: 2, pants: 3 },
        { name: 'Doyle', role: 'ally', skin: 1, hair: 5, top: 4, pants: 1 },
        { name: 'Kane', role: 'boss', skin: 6, hair: 0, top: 5, pants: 0 }
    ];
    P.world = P.world || { maps: [{ id: 'm1', name: 'Lakeside town', w: 32, h: 24, song: 0 }] };
    P.arcade = { mode: 'military', cfg: { title: 'War' } };
    P.level3d = { name: 'City block' };
    P.fight = { title: 'The ring', fighters: [{ name: 'Ruiz', skin: 3, top: 1 }] };
    P.puzzle = { mode: 'match3', title: 'Gems' };
    P.sigil = { title: 'The stage' }; P.bracelet = { title: 'The shop' }; P.godsim = { title: 'Cosmos' };
    P.berea = { title: 'The waste' }; P.mhgb = { title: 'The farm' };
    return P;
};

t('every engine in this project has a world to stand a scene in', () => {
    const P = project(), ws = C.worlds(P), engines = [...new Set(ws.map(w => w.engine))];
    for (const e of ['level', 'world', 'arcade', 'level3d', 'fight', 'puzzle', 'sigil', 'bracelet', 'godsim', 'berea', 'mhgb']) ok(engines.includes(e), 'no world for the ' + e + ' engine, got ' + engines.join());
    ok(ws.every(w => w.id && w.name && w.engine), 'every world has an id, a name and an engine');
    ok(ws.some(w => w.id.startsWith('level:')), 'platformer levels are listed');
});

t('a frontier game offers the western town too', () => {
    const P = project(); P.arcade = { mode: 'frontier3d', cfg: { title: 'Dust' } };
    ok(C.worlds(P).some(w => w.engine === 'frontier' && w.mode === 'frontier3d'), 'frontier3d maps to the western town');
});

t('characters come from the shared cast and the fight roster', () => {
    const P = project(), cast = C.cast(P);
    ok(cast.map(c => c.name).join() === 'Bmac,Ruiz,Doyle,Kane', 'cast names, got ' + cast.map(c => c.name).join());
    ok(C.castOf(P, 'Kane') && C.look(C.castOf(P, 'Kane').c).top, 'a character has a look drawn from the number in the cast');
    const A = { meta: { title: 'x' } };
    ok(C.cast(A).length === 1 && C.cast(A)[0].name === 'Hero', 'a project with no cast still has a hero');
});

t('a new scene picks a real world, characters and a speaker', () => {
    const P = project(), s = C.scene(P);
    ok(C.worldOf(P, s.world), 'the scene points at a world that exists');
    ok(s.cast.length === 2 && C.cast(P).some(c => c.name === s.cast[0]), 'two characters from the cast are in the shot');
    ok(s.speaker === s.cast[0], 'the speaker is one of them');
    ok(s.music === null && s.sfx === '' && s.dur === 300, 'no audio until it is picked');
});

t('the frame draws in every engine, with its own world and text', () => {
    const P = project();
    for (const w of C.worlds(P)) {
        const s = C.scene(P, { world: w.id, engine: w.engine, text: 'This is where it starts. The road out of town is closed.', speaker: 'Bmac', cast: ['Bmac', 'Ruiz'], music: 1, sfx: 'goal', shot: 'medium' });
        const r = C.frame(P, s, ctx(), { t: 400 });
        ok(r.world.id === w.id, 'the frame drew ' + w.id);
        ok(r.lines.length >= 2, 'the text wrapped into lines for ' + w.id);
        ok(r.engine === w.engine, 'the frame knows the engine for ' + w.id);
    }
});

t('the typing animation shows less text at the start than at the end', () => {
    const P = project(), s = C.scene(P, { text: 'One two three four five six seven eight nine ten eleven twelve thirteen fourteen' });
    const a = C.frame(P, s, ctx(), { t: 2 }), b = C.frame(P, s, ctx(), { t: 400 });
    ok(a.lines.join(' ').length < b.lines.join(' ').length, 'the text builds up over time');
});

t('shots change what is on screen', () => {
    const P = project(), drawn = [];
    const g = ctx(); g.fillRect = (x, y, w, h) => drawn.push([x, y, w, h]);
    for (const shot of Object.keys(C.SHOTS)) C.frame(P, C.scene(P, { shot: shot, cast: ['Bmac'] }), g, {});
    ok(drawn.length > Object.keys(C.SHOTS).length, 'each shot drew something');
});

t('a scene becomes a timeline step that validates and plays', () => {
    const P = project(), s = C.scene(P, { title: 'Opening', when: 'intro', text: 'We have to move.', speaker: 'Bmac', music: 0, sfx: 'coin' });
    P.timeline = [C.toStep(P, s), T.step('credits', { text: 'END' })];
    const step = P.timeline[0];
    ok(step.type === 'cutscene' && step.scene && step.scene.id === s.id, 'the step carries the scene');
    ok(step.speaker === 'Bmac' && step.text === 'We have to move.' && step.music === 0, 'the text and music are on the step too');
    ok(T.validate(P, 'pc').ok, 'the timeline validates: ' + T.validate(P, 'pc').errors.join('; '));
    const sess = T.session(P, { seed: 3 }); let f = 0;
    for (; f < 600 && !sess.finished; f++) { sess.step(f === 40 ? { z: true } : {}); sess.draw(ctx()); }
    ok(sess.finished, 'the cutscene played to the end of the timeline');
    const run = T.run(P);
    ok(run.state.finished && run.log[0].type === 'cutscene', 'the headless runner plays it too');
});

t('the scene is drawn by the cutscene renderer inside the timeline', () => {
    const P = project(), s = C.scene(P, { text: 'Line one' });
    P.timeline = [C.toStep(P, s)];
    const sess = T.session(P, {}), calls = [];
    const g = ctx(); g.arc = () => calls.push('arc'); g.fillText = () => calls.push('text');
    sess.step({}); sess.draw(g);
    ok(calls.filter(c => c === 'arc').length >= 2, 'the characters are drawn as figures, not on a plain card');
    ok(calls.includes('text'), 'the text box is drawn');
});

t('the builder puts the scenes into the timeline in the right order, once', () => {
    const P = project();
    P.timeline = [T.step('level', { level: 0 }), T.step('arcade', { mode: 'memory' }), T.step('credits', { text: 'END' })];
    P.cutscenes = [
        C.scene(P, { title: 'Intro', when: 'intro' }),
        C.scene(P, { title: 'Before two', when: 'level', level: 1 }),
        C.scene(P, { title: 'Before one', when: 'level', level: 0 }),
        C.scene(P, { title: 'Ending', when: 'ending' })
    ];
    const tl = C.applyTimeline(P);
    ok(tl.map(s => s.title).join('|') === 'Intro|Before one|Platformer level|Before two|Arcade / sport / mission game|Credits|Ending', 'order, got ' + tl.map(s => s.title).join('|'));
    ok(T.validate(P, 'pc').ok, 'the built timeline validates');
    const again = C.applyTimeline(P);
    ok(again.length === tl.length, 'applying it twice does not duplicate scenes');
    ok(again.filter(s => s.type === 'cutscene' && s.scene).length === 4, 'four scenes in the timeline, got ' + again.filter(s => s.type === 'cutscene' && s.scene).length);
    ok(P.timeline.filter(s => s.type === 'credits').length === 1, 'the hand-made steps stay exactly once');
});

t('an old cutscene step can be edited as a builder scene', () => {
    const P = project(), old = T.step('cutscene', { title: 'Briefing', speaker: 'Ruiz', text: 'Move out.' });
    const s = C.fromStep(old, P);
    ok(s.text === 'Move out.' && s.speaker === 'Ruiz', 'the text and speaker come across');
    ok(C.worldOf(P, s.world), 'it gets the project’s first world so it can be seen straight away');
});

t('levels and maps carry their own music and cue', () => {
    const P = project(), audio = C.levelAudio(P);
    ok(audio.length === P.levels.length + 1, 'one row per level plus the map, got ' + audio.length);
    audio[0].set(1);
    ok(P.levels[0].song === 1, 'picking a song writes levels[].song, which the platformer ROM reads');
    const map = audio.find(a => a.kind === 'map'); map.set(1);
    ok(P.world.maps[0].song === 1, 'a map song writes maps[].song, which the world engine reads');
});

t('the exported timeline page ships the cutscene renderer only when scenes use it', () => {
    const P = project(), plain = { meta: P.meta, timeline: [T.step('cutscene', { text: 'old' })] };
    ok((T.html(plain, {}).match(/<script>/g) || []).length === 4, 'a text-only cutscene keeps the page at 4 scripts');
    const withScene = { meta: P.meta, timeline: [C.toStep(P, C.scene(P))] }, src = { nrarcade: 'var NRArcade={MODES:{},DEFAULTS:{}};', nrmusic: '', nrtimeline: '', nrcutscene: require('fs').readFileSync(path.join(__dirname, '..', 'kit', 'nrcutscene.js'), 'utf8') };
    const html = T.html(withScene, src);
    ok((html.match(/<script>/g) || []).length === 5, 'a builder scene adds the renderer to the page');
    ok(/NRCutscene/.test(html), 'the page has the renderer code');
});

t('several lines make a real dialogue in the same shot', () => {
    const P = project();
    const s = C.scene(P, { title: 'Briefing', text: 'You are late.', speaker: 'Ruiz', lines: [{ speaker: 'Ruiz', text: 'You are late.' }, { speaker: 'Bmac', text: 'The road was closed.' }], music: 1 });
    const step = C.toStep(P, s);
    ok(step.type === 'dialogue' && step.lines.length === 2, 'the step is a dialogue with both lines');
    ok(step.music === 1 && step.scene.id === s.id, 'the music and the scene travel with it');
    P.timeline = [step, T.step('credits', { text: 'END' })];
    ok(T.validate(P, 'pc').ok, 'the dialogue validates: ' + T.validate(P, 'pc').errors.join('; '));
    const first = C.frame(P, s, ctx(), { t: 999, line: 0 }), second = C.frame(P, s, ctx(), { t: 999, line: 1 });
    ok(first.speaker === 'Ruiz' && second.speaker === 'Bmac', 'line 1 is Ruiz and line 2 is Bmac');
    const sess = T.session(P, { seed: 5 }); let f = 0, seen = new Set();
    for (; f < 900 && !sess.finished; f++) {
        const c = sess.current(); if (c && c.s && c.s.type === 'dialogue') seen.add(c.line);
        sess.step(f % 30 === 0 ? { z: true } : {}); sess.draw(ctx());
    }
    ok(sess.finished, 'the dialogue played to the end of the timeline');
    ok(seen.has(1), 'the player got to the second line');
});

t('old cutscene lists (Story & Banner) become editable scenes', () => {
    const P = project();
    P.cutscenes = [{ when: 'intro', speaker: 'Doyle', text: 'Keep your head down.', duration: 240 }, { when: 'level', level: 0, speaker: '', text: 'Welcome to the lake.' }];
    const list = C.scenes(P);
    ok(list.length === 2 && list.every(x => x.id && x.world), 'each one got an id and a world');
    ok(list[0].text === 'Keep your head down.' && list[0].when === 'intro', 'the text and the slot are kept');
    C.save(P, list); const tl = C.applyTimeline(P);
    ok(tl.filter(s => s.scene).length === 2, 'both appear in the timeline');
});

t('the PC / Xbox package carries the renderer with scene cutscenes', () => {
    const X = require('../kit/nrpc.js'), make = () => {
        const P = JSON.parse(JSON.stringify(base)); P.console = 'pc';
        P.songs = P.songs || [{ name: 'Main theme' }];
        P.cast = [{ name: 'Bmac', role: 'hero', skin: 2, hair: 1, top: 3, pants: 2 }];
        return P;
    };
    const P = make();
    P.timeline = [C.toStep(P, C.scene(P, { text: 'It begins here.' })), T.step('credits', { text: 'END' })];
    const pk = X.buildPackage(P, {}), files = pk.files || pk, page = files.find(f => /timeline\.html$/.test(f.name));
    ok(page, 'the package has timeline.html');
    ok(/the cutscene builder shared by every engine/.test(String(page.data)), 'the page ships the cutscene renderer');
    const plain = make(); plain.timeline = [T.step('cutscene', { text: 'old card' })];
    const pk2 = X.buildPackage(plain, {}), f2 = (pk2.files || pk2).find(f => /timeline\.html$/.test(f.name));
    ok(f2 && !/the cutscene builder shared by every engine/.test(String(f2.data)), 'a text-only cutscene keeps the page small');
});

console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
