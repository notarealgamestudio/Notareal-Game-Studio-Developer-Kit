/* test_console.js - the built-in console bench (kit/nrconsole.js) and the assistant tools that drive it
 * (kit/nrcreativetools.js): every console plays, boots, saves and loads, and a person and the AI reach the same bench.
 * Runs from ds/tools: node ../tests/test_console.js */
'use strict';
const path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js'); require('../kit/nrfixes.js'); require('../kit/nrmatrix.js');
const T = require('../kit/nrtools.js'), C = require('../kit/nrconsole.js'), CT = require('../kit/nrcreativetools.js'),
    SC = require('../kit/nrcutscene.js'), Cap = require('../kit/nrcapabilities.js'), TL = require('../kit/nrtimeline.js'),
    Fg = require('../kit/nrfight.js'), Wd = require('../kit/nrworld.js'), fs = require('fs'),
    base = require('../examples/lakewood_run.json');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('  ok   ' + n); } catch (e) { fail++; console.log('  FAIL ' + n + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };
const ctx = () => new Proxy({
    canvas: { width: 320, height: 240 }, measureText: () => ({ width: 10 }),
    createLinearGradient: () => ({ addColorStop() { } }),
    getImageData: (x, y, w, h) => ({ width: w, height: h, data: new Uint8ClampedArray(w * h * 4) })
}, { get: (o, k) => (k in o ? o[k] : (() => { })), set: (o, k, v) => { o[k] = v; return true; } });
const fixture = () => {
    const P = JSON.parse(JSON.stringify(base));
    P.console = 'ds';
    P.cast = [{ name: 'Bmac', role: 'hero', skin: 2, hair: 1, top: 3, pants: 2 }, { name: 'Ruiz', role: 'ally', skin: 4, hair: 2, top: 2, pants: 3 }];
    P.songs = P.songs || [{ name: 'Theme' }];
    return P;
};
const arcade = () => { const P = fixture(); P.arcade = { mode: 'military', cfg: { mode: 'campaign', mission: 0, single: true } }; return P; };
const run = (id, args, P) => T.run(id, args || {}, { P: () => P, hooks: { markDirty: () => { }, openTab: () => true } });

t('every console has a built-in bench, with its real screen and file', () => {
    const list = C.list();
    ok(list.length >= 9, 'the bench lists every console, got ' + list.length);
    for (const id of ['ds', 'snes', 'gba', 'gb', 'gbc', 'nes', 'n64', 'psx', 'pc', 'xbox']) {
        const c = C.get(id); ok(c, 'no bench entry for ' + id);
        ok(c.screen[0] > 0 && c.screen[1] > 0 && c.file, id + ' has a screen and an export file');
        ok(c.buttons.A && c.buttons.B, id + ' has a pad mapping');
    }
    ok(C.list().every(c => c.playable), 'every console is playable in the bench');
});

t('the 2D platformer plays on every console: input, frames, save state, screenshot', () => {
    for (const c of C.list()) {
        const P = fixture(), b = C.open(P, c.id, { seed: 3 });
        ok(b.kind === '2d', c.id + ' detected the platformer, got ' + b.kind);
        const boot = b.boot(); ok(boot.ok, c.id + ' boots: ' + boot.errors.join(' '));
        const x0 = b.state().x, g = ctx();
        b.run(90, {}); b.run(120, { ArrowRight: true });
        ok(b.state().x >= x0, c.id + ' moved right, ' + x0 + ' -> ' + b.state().x);
        const savedAt = b.state().x, saved = b.save(); ok(saved && saved.length > 20, c.id + ' saved a state');
        b.run(60, { ArrowRight: true }); const x1 = b.state().x;
        ok(b.load(saved), c.id + ' loaded the state');
        ok(b.state().x === savedAt, c.id + ' went back to the saved frame, ' + b.state().x + ' vs ' + savedAt + ' (was ' + x1 + ')');
        b.draw(g); ok(!b.errors.length, c.id + ' drew without errors: ' + b.errors.join(' '));
        const shot = b.screenshot(g);
        ok(shot && shot.w === c.screen[0] && shot.h === c.screen[1], c.id + ' screenshot is ' + c.screen.join('x') + ', got ' + (shot ? shot.w + 'x' + shot.h : 'none'));
    }
});

t('an arcade game plays on every console through the same bench', () => {
    for (const c of C.list()) {
        const P = arcade(), b = C.open(P, c.id, { seed: 4 });
        ok(b.kind === 'arcade', c.id + ' detected the arcade engine');
        const boot = b.boot(); ok(boot.ok, c.id + ' boots the arcade game');
        const g = ctx(); b.run(120, { z: true }); b.draw(g);
        ok(b.state() && typeof b.state().score === 'number', c.id + ' reports a score');
        ok(!b.errors.length, c.id + ' drew the arcade game: ' + b.errors.join(' '));
    }
});

const fightProj = () => { const P = fixture(); P.fight = JSON.parse(JSON.stringify(Fg.DEFAULT)); return P; };
const puzzleProj = () => { const P = fixture(); P.puzzle = { mode: 'match3', match3: { w: 8, h: 8, colors: 5, moves: 12, goal: 500, palette: ['#e84a4a', '#4a9be8', '#4ae87a', '#f5c542', '#b04ae8'] } }; return P; };
const worldProj = () => { const P = fixture(), w = Wd.fromPlatformer(JSON.parse(JSON.stringify(base))); P.world = w.world || w; return P; };

t('the fight ring plays on every console, to a KO', () => {
    for (const c of C.list()) {
        const b = C.open(fightProj(), c.id, {}), g = ctx();
        ok(b.kind === 'fight', c.id + ' picked the fight ring, got ' + b.kind);
        ok(/fight ring/.test(b.engine), c.id + ' names the ring: ' + b.engine);
        const boot = b.boot(); ok(boot.ok, c.id + ' boots the fight: ' + boot.errors.join(' '));
        b.run(30, { z: true, ArrowRight: true }); b.draw(g);
        const st = b.state();
        ok(st.kind === 'fight' && st.hp.length === 2 && st.hp.every(h => h > 0), c.id + ' reports both fighters: ' + JSON.stringify(st));
        ok(!b.errors.length, c.id + ' drew the ring: ' + b.errors.join(' '));
        ok(b.report().playable && b.rewindable() === false, c.id + ' says it is playable and cannot be rewound');
    }
    const b = C.open(fightProj(), 'pc', {});
    for (let i = 0; i < 60 && !b.state().over; i++) b.run(30, { z: true, ArrowRight: true });
    ok(b.state().over === 'KO' && b.state().hp.some(h => h === 0), 'the fight ends in a KO: ' + JSON.stringify(b.state()));
});

t('the match-3 board plays on every console with the project numbers', () => {
    for (const c of C.list()) {
        const b = C.open(puzzleProj(), c.id, {}), g = ctx();
        ok(b.kind === 'puzzle', c.id + ' picked the puzzle board, got ' + b.kind);
        ok(/match-3/.test(b.engine), c.id + ' names the board: ' + b.engine);
        const boot = b.boot(); ok(boot.ok, c.id + ' boots the puzzle: ' + boot.errors.join(' '));
        b.run(40, { ArrowRight: true, z: true }); b.draw(g);
        const st = b.state();
        ok(st.kind === 'puzzle' && st.board === 'match3' && typeof st.score === 'number', c.id + ' reports the match-3 board: ' + JSON.stringify(st));
        ok(st.moves === 12 && st.goal === 500, c.id + ' reads moves and goal from the project: ' + JSON.stringify(st));
        ok(!b.errors.length, c.id + ' drew the board: ' + b.errors.join(' '));
        /* a swap the engine accepts must cost one move: the board is really being played, not just drawn */
        const gm = b.game.api.game, seen = b.state().moves;
        let did = false;
        for (let y = 0; y < 8 && !did; y++) for (let x = 0; x < 7 && !did; x++) if (gm.swap(x, y, x + 1, y)) did = true;
        ok(did && b.state().moves === seen - 1, c.id + ' a valid swap scores and costs one move: ' + JSON.stringify(b.state()));
        ok(b.state().over === null || typeof b.state().over === 'string', c.id + ' reports the game state');
    }
});

t('an RPG / world map plays on every console', () => {
    for (const c of C.list()) {
        const b = C.open(worldProj(), c.id, {}), g = ctx();
        ok(b.kind === 'world', c.id + ' picked the world map, got ' + b.kind);
        const boot = b.boot(); ok(boot.ok, c.id + ' boots the world: ' + boot.errors.join(' '));
        const before = b.state();
        ok(before.kind === 'world' && typeof before.map === 'string' && before.hp > 0, c.id + ' reports map and hp: ' + JSON.stringify(before));
        b.run(60, { ArrowRight: true }); b.draw(g);
        ok(!b.errors.length, c.id + ' drew the map: ' + b.errors.join(' '));
        ok(b.state().frame === 60, c.id + ' stepped 60 frames');
    }
});

t('an engine with no player is reported precisely, not promised', () => {
    for (const c of C.list()) {
        const P = fixture(); delete P.levels; delete P.arcade; P.level3d = { objs: [{ x: 1, y: 1, w: 2, h: 2 }] };
        const b = C.open(P, c.id, {});
        ok(b.kind === 'none', c.id + ' does not pretend: ' + b.kind);
        const rep = b.report();
        ok(!rep.playable && rep.present.join(' ').includes('3D map'), c.id + ' says what the project has: ' + rep.present.join(', '));
        ok(/Arcade tab/.test(rep.fix) && /sandbox3d/.test(rep.fix), c.id + ' says what would make it play: ' + rep.fix);
        ok(rep.plays.length >= 5 && rep.plays.join(' ').includes('fight ring') && rep.plays.join(' ').includes('world maps'), c.id + ' lists what it can play');
        const boot = b.boot();
        ok(!boot.ok && boot.errors.length && /no engine with a player/.test(boot.errors[0]), c.id + ' boot check fails with the reason: ' + boot.errors.join(' '));
        ok(/nothing playable/.test(boot.lines.join(' ')), c.id + ' boot report says nothing playable');
        const t2 = run('console_boot', { console: c.id }, P);
        ok(!t2.ok && /no engine with a player/.test(t2.msg), c.id + ' console_boot says the same');
    }
    const P = fightProj(), pt = run('console_playtest', { console: 'pc' }, P);
    ok(!pt.ok && /fight ring/.test(pt.msg), 'auto-playtest names the engine it cannot drive: ' + pt.msg);
    const cv = fs.readFileSync(require('path').join(__dirname, '..', 'editor', 'emu.js'), 'utf8');
    ok(/cannot play this one/.test(cv) && /The bench plays:/.test(cv) && !/Every console plays your game/i.test(cv), 'the tab itself states the per-project truth');
});

t('the bench can pick the player and every object on the 2D screen', () => {
    const b = C.open(fixture(), 'ds', {}), g = ctx(); b.draw(g);
    ok(typeof b.pick === 'function', 'the bench exposes a picker for click editing');
    const coin = b.game.things.find(o => o.type === 'coin'); ok(coin, 'the example has a coin');
    const hit = b.pick(coin.x * 16 + 8 - b.game.view.sx, coin.y * 16 + 8 - b.game.view.sy);
    ok(hit && hit.kind === 'obj' && hit.type === 'coin' && hit.index >= 0, 'a click on the coin picks it: ' + JSON.stringify(hit));
    const hero = b.pick(b.game.s.x + 4 - b.game.view.sx, b.game.s.y + 7 - b.game.view.sy);
    ok(hero && hero.kind === 'hero' && hero.key === 'hero', 'a click on the player picks the hero: ' + JSON.stringify(hero));
    const tall = C.open(fixture(), 'ds', { art: { hero: { im: {}, w: 16, h: 32 } } }); tall.draw(g);
    const head = tall.pick(tall.game.s.x + 4 - tall.game.view.sx, tall.game.s.y + 1 - tall.game.view.sy);
    ok(head && head.kind === 'hero', 'the whole 16x32 player sprite is clickable, including the head: ' + JSON.stringify(head));
    ok(b.pick(-100, -100) === null, 'a click on empty space picks nothing');
});

t('the bench draws the project sprite image when the editor supplies one', () => {
    let images = 0; const drawn = ctx();
    drawn.drawImage = () => { images++; };
    const art = { coin: { im: { fake: true }, w: 16, h: 16 }, hero: { im: { fake: true }, w: 16, h: 32 } };
    const b = C.open(fixture(), 'ds', { art: art }); b.draw(drawn);
    ok(images >= 2, 'the coin and player were drawn from their sprite images, got ' + images);
});

t('a scripted run reports frames, states and the shots it was asked for', () => {
    const b = C.open(fixture(), 'ds', {}), r = b.runScript({ frames: 300, keys: '0-120:RIGHT,140-160:Z', shots: '60,299' });
    ok(r.frames === 300 && r.shots.length === 2, 'ran 300 frames and took 2 shots, got ' + r.frames + '/' + r.shots.length);
    ok(r.state && typeof r.state.x === 'number', 'the run reports the hero position');
    ok(C.script('0-120:RIGHT,140-160:Z+X').length === 2 && C.script('0-120:RIGHT+X')[0].keys.length === 2, 'the input script parses holds');
});

t('hand-off to a hardware emulator refuses honestly when there is none', () => {
    const b = C.open(fixture(), 'snes', {}), r = b.handOff('game.sfc');
    ok(typeof r.ok === 'boolean' && typeof r.msg === 'string' && r.msg.length > 10, 'it says what happened: ' + r.msg);
});

t('the assistant has the console tools and they drive the same bench', () => {
    for (const id of ['console_list', 'console_boot', 'console_run', 'console_state', 'console_handoff']) ok(T.has(id), 'missing tool ' + id);
    const P = fixture();
    const list = run('console_list', {}, P); ok(list.ok && /Nintendo DS/.test(list.msg), 'console_list works');
    const boot = run('console_boot', { console: 'ds' }, P); ok(boot.ok, 'console_boot: ' + boot.msg);
    const played = run('console_run', { console: 'ds', frames: 240, keys: '0-120:RIGHT' }, P); ok(played.ok && played.data.frames === 240, 'console_run plays: ' + played.msg);
    const sv = run('console_state', { console: 'ds', action: 'save' }, P); ok(sv.ok && sv.data.state, 'console_state saves');
    const ld = run('console_state', { console: 'ds', action: 'load', state: sv.data.state }, P); ok(ld.ok, 'console_state loads');
    const ho = run('console_handoff', { console: 'ds', file: 'game.nds' }, P); ok(ho && typeof ho.ok === 'boolean', 'console_handoff answers');
});

t('the assistant has the cutscene, character, audio and search tools', () => {
    const ids = ['cutscene_list', 'cutscene_add', 'cutscene_set', 'cutscene_apply', 'cutscene_worlds', 'character_list', 'character_set', 'audio_list', 'audio_set', 'project_search'];
    for (const id of ids) ok(T.has(id), 'missing tool ' + id);
    const P = fixture();
    ok(run('cutscene_worlds', {}, P).ok, 'cutscene_worlds lists worlds and cast');
    const add = run('cutscene_add', { title: 'Opening', text: 'Move out.', speaker: 'Bmac', cast: 'Bmac,Ruiz', when: 'intro', music: 1, sfx: 'goal' }, P);
    ok(add.ok, 'cutscene_add: ' + add.msg);
    const set = run('cutscene_set', { index: 1, field: 'title', value: 'Briefing' }, P); ok(set.ok, 'cutscene_set: ' + set.msg);
    const ap = run('cutscene_apply', {}, P); ok(ap.ok && P.timeline.some(s => s.scene), 'cutscene_apply put the scene in the timeline');
    ok(TL.validate(P, 'pc').ok, 'the timeline with the AI-made scene validates: ' + TL.validate(P, 'pc').errors.join('; '));
    const cl = run('character_list', {}, P); ok(cl.ok && /Bmac/.test(cl.msg), 'character_list works');
    ok(run('character_set', { name: 'Bmac', field: 'top', value: 7 }, P).ok && P.cast[0].top === 7, 'character_set changes the cast number');
    ok(run('audio_list', {}, P).ok, 'audio_list lists levels and scenes');
    ok(run('audio_set', { target: 'level:1', music: 1, sfx: 'hurt' }, P).ok && P.levels[0].song === 0 && P.levels[0].sfx === 'hurt', 'audio_set writes the level audio');
    ok(run('audio_set', { target: 'scene:1', sfx: 'coin' }, P).ok && P.cutscenes[0].sfx === 'coin', 'audio_set writes a cutscene cue');
    const se = run('project_search', { query: 'briefing' }, P); ok(se.ok && se.data.length >= 1, 'project_search finds the scene title: ' + se.msg);
});

t('the bench auto-playtests a level: the bot can say whether it can be finished', () => {
    const b = C.open(fixture(), 'ds', {}), r = b.playtest({ frames: 3600 });
    ok(r.ok && r.frames > 60, 'the bot played ' + r.frames + ' frames');
    ok(typeof r.goal === 'boolean' && ['goal', 'stuck', 'ran out of time'].includes(r.reached), 'it says how far it got: ' + r.reached + ' at x=' + r.maxX);
    ok(r.maxX > r.startX, 'it moved forward: ' + r.startX + ' -> ' + r.maxX);
    const P = fixture(), t2 = run('console_playtest', { console: 'ds' }, P);
    ok(t2.ok && t2.data.frames > 0, 'console_playtest works: ' + t2.msg);
    const arc = arcade(), no2d = C.open(arc, 'ds', {}).playtest({});
    ok(!no2d.ok && /arcade/.test(no2d.why), 'it refuses arcade games honestly');
});

t('a project whose game is the timeline still plays on every console', () => {
    for (const c of C.list()) {
        const P = { meta: { title: 'Timeline game' }, timeline: [SC.toStep({ title: 'Intro', text: 'Hello', when: 'intro', world: 'x' })].filter(Boolean) };
        P.timeline = [TL.step('cutscene', { title: 'Intro', speaker: 'Narrator', text: 'Hello' }), TL.step('cutscene', { title: 'End', speaker: 'Narrator', text: 'Bye' })];
        const b = C.open(P, c.id, {});
        ok(b.kind === 'timeline', c.id + ' picked the timeline, got ' + b.kind);
        const boot = b.boot(); ok(boot.ok, c.id + ' boots a timeline game: ' + boot.errors.join(' '));
        const g = ctx(); b.draw(g); ok(!b.errors.length, c.id + ' draws the timeline card');
        b.step({}); ok(b.state().steps === 2, c.id + ' knows how many steps the game has');
        const r = b.playtest({ frames: 300 });
        ok(r.ok && r.goal && r.reached === 'goal', c.id + ' runs the whole game headless: ' + r.reached);
    }
});

t('project_replace changes text everywhere and reports the count', () => {
    const P = fixture(); P.meta.title = 'Lakewood Run';
    const r = run('project_replace', { query: 'Lakewood', replacement: 'Pinewood' }, P);
    ok(r.ok && r.data.changed >= 1 && P.meta.title === 'Pinewood Run', 'title replaced: ' + r.msg);
    ok(!run('project_replace', { query: 'zzzz-not-there', replacement: 'x' }, P).ok, 'it says when nothing matches');
});

t('every capability a person has is also an assistant tool, and the reverse holds', () => {
    const a = Cap.audit();
    ok(a.ok, 'audit found gaps: ui [' + a.uiMissing.join(', ') + '] ai [' + a.aiMissing.join(', ') + ']');
    const orphans = Cap.orphanTools();
    ok(!orphans.length, 'tools with no home in the studio: ' + orphans.join(', '));
    const rows = Cap.ALL();
    ok(rows.some(r => r.id === 'scenes') && rows.some(r => r.id === 'emu'), 'cutscene builder and console bench are declared');
});

console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
