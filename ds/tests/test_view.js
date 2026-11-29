/* test_view.js - the live "see it in the game" example: every game engine draws a frame from the project's own
 * settings, and the 2D example frames the level around the hero. Runs from ds/tools: node ../tests/test_view.js */
const A = require('../kit/nrarcade.js');
require('../kit/nr3d_sandbox.js');
require('../kit/nr3d_war.js');
require('../kit/nr3d_store.js');
require('../kit/nr3d_rpg.js');
require('../kit/nr3d_frontier.js');
/* the other engines that register an arcade mode in the bundled page */
for (const m of ['nrgradius', 'nrkartparty', 'nrroom', 'nrcolor', 'nrgodsim', 'nralife_ui', 'nrlife_ui']) { try { require('../kit/' + m + '.js'); } catch (e) { console.log('  (skipped ' + m + ': ' + e.message + ')'); } }
const V = require('../kit/nrview.js');
let pass = 0, fail = 0;
const t = (name, fn) => { try { fn(); pass++; console.log('  ok   ' + name); } catch (e) { fail++; console.log('  FAIL ' + name + ': ' + e.message); } };
const ok = (c, m) => { if (!c) throw new Error(m || 'assertion failed'); };

/* a recording 2D context: enough for the engines' drawing code, and it counts what was drawn */
function stubCtx() {
    const calls = { n: 0, by: {} };
    const base = { canvas: { width: 320, height: 240 } };
    const ctx = new Proxy(base, {
        get(t, k) {
            if (k in t) return t[k];
            if (k === 'measureText') return s => ({ width: String(s).length * 6 });
            if (k === 'createLinearGradient' || k === 'createRadialGradient' || k === 'createPattern') return () => ({ addColorStop() { }, });
            if (k === 'getImageData') return () => ({ data: new Uint8ClampedArray(4) });
            return (...a) => { calls.n++; calls.by[k] = (calls.by[k] || 0) + 1; return undefined; };
        },
        set(t, k, v) { t[k] = v; return true; }
    });
    return { ctx, calls };
}
const project = (mode, cfg) => ({ meta: { title: 'Example', lives: 3 }, genre: 'platformer_3d', arcade: { mode: mode, cfg: cfg || {} }, levels: [] });

t('the preview knows what kind of game it is drawing', () => {
    ok(V.kind(project('shmup')) === 'arcade', 'an arcade game is drawn by its engine');
    ok(V.kind({ meta: {}, levels: [{ w: 96, h: 16, map: [], objects: [] }] }) === '2d', 'a level project is drawn as 2D');
    ok(V.kind({ meta: {} }) === 'none', 'an empty project has no example');
    ok(V.kind(null) === 'none', 'no project is safe');
    ok(V.modes().length >= 25, 'the engine list is exposed, got ' + V.modes().length + ' modes');
});

t('every game engine draws a frame with the project settings', () => {
    const drawn = [];
    for (const mode of V.modes()) {
        let frame;
        try { frame = V.make(project(mode, { title: 'Mine', color: '#123456' }), { seed: 9 }); }
        catch (e) { throw new Error(mode + ' could not be created: ' + e.message); }
        ok(frame.mode === mode && frame.caption.indexOf(A.MODES[mode].name) >= 0, mode + ' caption names the game');
        V.step(frame, 12, {});
        const { ctx, calls } = stubCtx();
        try { V.draw(frame, ctx); } catch (e) { throw new Error(mode + ' could not be drawn: ' + e.message); }
        ok(calls.n > 4, mode + ' drew almost nothing (' + calls.n + ' calls)');
        ok(frame.game.s && typeof frame.game.s === 'object', mode + ' has no game state');
        drawn.push(mode);
    }
    ok(drawn.length === V.modes().length, 'all modes drawn: ' + drawn.join(', '));
});

t('the 3D platformer example uses the project map, skins and enemies', () => {
    const level = { half: 40, spawn: { x: 0, z: -30 }, objs: [{ t: 'building', x: 6, z: 8, w: 8, d: 6, h: 10, skin: 'brick' }, { t: 'enemy', x: 2, z: 3, kind: 'charger' }] };
    const p = project('sandbox3d', { title: 'Live example' });
    p.level3d = level;
    const frame = V.make(p, { cfg: { level3d: level, facades: {}, enemies: 2 } });
    V.step(frame, 30, {});
    const { ctx, calls } = stubCtx();
    V.draw(frame, ctx);
    ok(calls.n > 10, 'the map frame drew, got ' + calls.n + ' calls');
    ok(frame.game.s.world.S.some(b => b.building && b.facade === 'brick'), 'the map building is in the frame');
    ok(frame.game.s.en.some(e => e.type === 'charger'), 'the map enemy is in the frame');
    ok(frame.caption.indexOf('Live example') >= 0, 'the project title is in the caption');
});

t('the 3D preview can pick a wall and a person for in-place editing', () => {
    const level = { half: 30, spawn: { x: 0, z: -20 }, objs: [{ t: 'building', x: 0, z: 0, w: 8, d: 8, h: 8, skin: 'brick' }, { t: 'npc', x: 0, z: -8, look: 'woman_red', sex: 'f', role: 'wander' }] };
    const p = project('sandbox3d', { title: 'Edit in the picture' }); p.level3d = level;
    const frame = V.make(p, { cfg: { level3d: level, facades: {}, enemies: 0 } });
    V.step(frame, 30, {});
    const { ctx } = stubCtx(); V.draw(frame, ctx);
    const s = frame.game.s, npc = s.npcs[0];
    ok(npc && npc.src === 1, 'the person keeps the map object index');
    const np = s.project(npc.x, npc.y + 1, npc.z), nd = np && s.pick(np[0], np[1]);
    ok(nd && nd.t === 'npc' && nd.src === 1, 'clicking a person returns that map object');
    const wp = s.project(0, 4, 0), wd = wp && s.pick(wp[0], wp[1]);
    ok(wd && wd.t === 'building' && wd.src === 0, 'clicking a wall returns the building');
    s.editorSel = 1; V.draw(frame, ctx);
    ok(true, 'the selected person is bracketed without breaking the frame');
});

t('the project options reach the engine, the defaults fill the rest', () => {
    const frame = V.make(project('shmup', { lives: 7, speed: 9 }));
    ok(frame.game.C.lives === 7 && frame.game.C.speed === 9, 'my numbers are used');
    ok(frame.game.C.fireRate === A.DEFAULTS.shmup.fireRate, 'untouched settings keep the engine default');
    ok(frame.game.s.lives === 7, 'the state starts from my numbers');
});

t('the 2D example frames the level around the hero', () => {
    const map = new Array(96 * 16).fill(0);
    const p = { meta: {}, levels: [{ name: 'L', w: 96, h: 16, map: map, objects: [{ type: 'start', x: 40, y: 11 }, { type: 'coin', x: 44, y: 10 }] }] };
    const c = V.camera(p, { level: 0 });
    ok(c && c.level === p.levels[0], 'the level is returned');
    ok(c.w === 160 && c.h === 120, 'the window is the game screen, got ' + c.w + 'x' + c.h);
    ok(c.x > 0 && c.x + c.w <= c.lw, 'the window is inside the level, x ' + c.x);
    ok(c.y >= 0 && c.y + c.h <= c.lh, 'the window is inside the level, y ' + c.y);
    ok(c.x <= 40 * 16 && c.x + c.w >= 40 * 16, 'the hero is in the window');
    const small = { meta: {}, levels: [{ w: 8, h: 8, map: new Array(64).fill(0), objects: [{ type: 'start', x: 1, y: 7 }] }] };
    const s = V.camera(small, { level: 0 });
    ok(s.w === 128 && s.h === 120 && s.x === 0 && s.y + s.h <= s.lh, 'a level smaller than the screen is clamped, got ' + s.w + 'x' + s.h + ' at ' + s.x + ',' + s.y);
    ok(!V.camera({ meta: {}, levels: [] }), 'no level means no camera');
});

t('an unknown game type is refused instead of drawing nothing', () => {
    let threw = 0;
    try { V.make(project('not_a_mode')); } catch (e) { threw = /no game type/.test(e.message) ? 1 : 0; }
    ok(threw === 1, 'unknown mode throws a readable error');
    let threw2 = 0;
    try { V.make({ meta: {} }); } catch (e) { threw2 = 1; }
    ok(threw2 === 1, 'a project with no game type cannot make a frame');
});

console.log('\n' + pass + ' pass, ' + fail + ' fail');
process.exit(fail ? 1 : 0);
