/* Render-order visibility checks: foreground layers must not swallow hazards, pickups or other interactive things.
 * node ds/tests/test_render_visibility.js */
'use strict';
const fs = require('fs'), path = require('path');
const A = require('../kit/nrarcade.js'), W = require('../kit/nrworld.js');
let pass = 0, fail = 0;
const t = (name, fn) => { try { fn(); pass++; } catch (e) { fail++; console.log('FAIL', name + ': ' + e.message); } };
const ok = (v, msg) => { if (!v) throw new Error(msg || 'not true'); };

function recorder() {
    const state = { fillStyle: '', strokeStyle: '', font: '', textAlign: '', globalAlpha: 1, lineWidth: 1 };
    const calls = [];
    const ctx = new Proxy(state, {
        get(target, key) {
            if (key === 'fillRect') return (x, y, w, h) => calls.push({ kind: 'rect', x, y, w, h, style: target.fillStyle });
            if (key === 'drawImage') return (im, sx, sy, sw, sh, dx, dy, dw, dh) => calls.push({ kind: 'image', dx, dy, dw, dh });
            if (key === 'measureText') return () => ({ width: 1 });
            if (key === 'canvas') return { width: 320, height: 240 };
            return target[key] !== undefined ? target[key] : () => { };
        },
        set(target, key, value) { target[key] = value; return true; }
    });
    return { ctx, calls, state };
}
function canvas(ctx) { return { width: 320, height: 240, getContext: () => ctx }; }

t('race rivals are painted after every road band, so a near hill cannot hide them', () => {
    const g = A.create('race', { color2: '#123456', laneCars: 8 }, { seed: 1 });
    let found = null, calls = null;
    for (let z = 0; z < 600 && !found; z += 10) {
        g.s.z = z; const r = recorder(); g.draw(r.ctx);
        const i = r.calls.findIndex(c => c.kind === 'rect' && c.style === '#123456' && c.w > 2);
        if (i >= 0) { found = i; calls = r.calls; }
    }
    ok(found !== null, 'no rival car was drawn');
    const covered = calls.slice(found + 1).find(c => c.kind === 'rect' && c.x === 0 && c.w === 320 && c.h > 2);
    ok(!covered, 'a full-width road band was drawn after the rival car');
});

t('a World over-tile cannot hide an item without leaving a visible beacon', () => {
    const world = W.newWorld();
    const map = { id: 'm', name: 'Map', w: 20, h: 20, view: 'topdown', tileset: 't', song: 0,
        ground: new Array(400).fill(1), over: new Array(400).fill(0),
        entities: [{ id: 'e1', t: 'item', x: 3, y: 3, props: { item: 'coin' }, rules: [] }] };
    map.over[3 * 20 + 3] = 2;
    map.ground[5 * 20 + 5] = 3; map.over[5 * 20 + 5] = 2;
    world.maps.push(map);
    const P = { meta: { title: 'T', lives: 3 }, world, sprites: { hero: { image: {}, w: 16, h: 16, frames: 1 } },
        tileset: { image: {}, cols: [0, 0, 0, 3] },
        worldTilesets: { t: { image: {}, cols: [0, 0, 0, 3] } } };
    const r = recorder(), api = W.play(canvas(r.ctx), P, { manual: true, images: { __tileset: {} } });
    api.draw();
    const over = r.calls.findIndex(c => c.kind === 'image' && c.dx === 48 && c.dy === 48);
    const beacon = r.calls.findIndex(c => c.kind === 'rect' && c.x === 51 && c.y === 36 && c.w === 10 && c.h === 10);
    ok(over >= 0, 'over tile was not drawn');
    ok(beacon > over, 'beacon for the covered item was not drawn after the over layer');
    const hazard = r.calls.findIndex(c => c.kind === 'rect' && c.style === '#ff7a2a' && c.x === 87 && c.y === 69);
    ok(hazard > over, 'hazard under an over tile was not marked after the over layer');
});

t('the DS World engine keeps its over layer below sprites', () => {
    const src = fs.readFileSync(path.join(__dirname, '..', 'engine', 'side2d', 'source', 'world.inc'), 'utf8');
    ok(/bgSetPriority\(b2, 2\)/.test(src), 'over layer is not priority 2');
    ok(/bgSetPriority\(bg0, 3\)/.test(src), 'ground layer is not priority 3');
    ok(/mcol\[g\] == COL_HAZARD\) o = 0/.test(src), 'over tiles are not cleared above hazards');
});

console.log('render visibility', pass, 'pass', fail, 'fail');
process.exit(fail ? 1 : 0);
