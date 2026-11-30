/* test_staples.js - the two named games the owner asked for:
 *   Nova Run / Gradius-style: a real four-stage campaign with a DS CMP4 export.
 *   Money Stackaz: the falling-block staple in the Puzzle section, with a real DS FALD export
 *   and a playable console-bench preview on NES, SNES, GBA and DS.
 */
'use strict';
const path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js');
const A = require('../kit/nrarcade.js'); require('../kit/nrgradius.js');
const T = require('../kit/nrtemplates.js'), TL = require('../kit/nrtimeline.js'), NR = require('../kit/nrkit.js');
const C = require('../kit/nrconsole.js'), PM = require('../kit/nrplaymenu.js'), PC = require('../kit/nrpc.js');
const base = require('../examples/lakewood_run.json');
let pass = 0, fail = 0;
const t = (n, fn) => { try { fn(); pass++; console.log('  ok   ' + n); } catch (e) { fail++; console.log('  FAIL ' + n + ': ' + e.message); } };
const ok = (v, m) => { if (!v) throw new Error(m || 'assertion failed'); };
const eq = (a, b, m) => { if (a !== b) throw new Error((m ? m + ': ' : '') + 'expected ' + JSON.stringify(b) + ', got ' + JSON.stringify(a)); };
const ctx = () => new Proxy({
    canvas: { width: 320, height: 240 }, measureText: () => ({ width: 10 }),
    createLinearGradient: () => ({ addColorStop() { } }),
    getImageData: (x, y, w, h) => ({ width: w, height: h, data: new Uint8ClampedArray(w * h * 4) })
}, { get: (o, k) => (k in o ? o[k] : (() => { })), set: (o, k, v) => { o[k] = v; return true; } });

t('Money Stackaz is its own registered falling-block mode', () => {
    ok(A.MODES.money && A.DEFAULTS.money, 'mode and defaults');
    const g = A.create('money', {}, { seed: 5 });
    eq(g.C.title, 'Money Stackaz'); eq(g.C.color, '#ffd24a');
    ok(A.DEFAULTS.money.design.pieces.length >= 7, 'editable piece set');
    ok(g.s.b.length > 0, 'board exists');
});

const money = () => T.apply('money_stackaz', JSON.parse(JSON.stringify(base)), { console: 'ds', seed: 3 }).project;

t('the Money Stackaz template sets the title and its own puzzle data', () => {
    const P = money();
    eq(P.meta.title, 'Money Stackaz'); eq(P.arcade.mode, 'money'); eq(P.arcade.cfg.title, 'Money Stackaz');
    ok(P.money && P.money.design && P.money.design.pieces.length >= 7, 'P.money design');
    ok(P.timeline.some(s => s.type === 'arcade' && s.mode === 'money'), 'timeline has the game');
    const items = PM.items(P);
    eq(items[0].action, 'play');
    const shell = PM.create(P, { w: 320, h: 240 });
    eq(shell.state.title, 'Money Stackaz');
});

t('the DS ROM for Money Stackaz carries the title and the FALD piece table', () => {
    const P = money(), res = NR.buildDSArcade(P), s = Buffer.from(res.block);
    ok(s.includes('FALD'), 'FALD section');
    ok(s.includes('Money Stackaz'), 'ROM title');
    const timeline = NR.buildDSScenes(P);
    ok(Buffer.from(timeline.block).includes('FALD'), 'timeline DS router also carries FALD');
});

t('Money Stackaz plays on the NES, SNES, GBA and DS console bench', () => {
    const P = money();
    for (const id of ['nes', 'snes', 'gba', 'ds']) {
        const b = C.open(P, id, { seed: 4 }), g = ctx();
        eq(b.kind, 'arcade', id + ' engine');
        const boot = b.boot(); ok(boot.ok, id + ' boots: ' + boot.errors.join(' '));
        b.run(180, { z: true }); b.draw(g);
        ok(!b.errors.length, id + ' drew: ' + b.errors.join(' '));
        const shot = b.screenshot(g); ok(shot && shot.w === C.get(id).screen[0], id + ' screenshot');
    }
});

t('Money Stackaz has a playable PC page whose title menu reads Money Stackaz', () => {
    const html = PC.arcadeHTML(money(), { sources: PC.sources() });
    ok(/<title>Money Stackaz<\/title>/.test(html), 'page title');
    ok(html.includes('Money Stackaz'), 'shell title');
    ok(/NRArcade\.play\(cv,D\.mode/.test(html) && /"mode":"money"/.test(html), 'plays the money mode');
});

t('Nova Run applies the four-stage Gradius-style campaign, not a generic shooter', () => {
    const named = T.get('nova_run');
    eq(named.kind, 'gradius'); eq(named.name, 'Nova Run (Gradius-style)');
    const r = T.apply('nova_run', JSON.parse(JSON.stringify(base)), { console: 'ds', seed: 3 }), P = r.project;
    eq(P.arcade.mode, 'gradius'); eq(P.arcade.cfg.title, 'Nova Run'); eq(P.meta.title, 'Nova Run');
    ok(P.timeline.some(s => s.type === 'arcade' && s.mode === 'gradius'), 'campaign timeline');
    const res = NR.buildDSArcade(P), s = Buffer.from(res.block);
    ok(s.includes('CMP4'), 'CMP4 campaign table'); ok(s.includes('Nova Run'), 'ROM title');
    const timeline = NR.buildDSScenes(P);
    ok(Buffer.from(timeline.block).includes('CMP4'), 'timeline DS router carries CMP4');
    ok(PC.arcadeHTML(P, { sources: PC.sources() }).includes('gradiusCampaign'), 'PC page carries the campaign engine');
    for (const id of ['nes', 'snes', 'gba', 'ds']) {
        const b = C.open(P, id, { seed: 4 }), g = ctx();
        eq(b.kind, 'arcade', id + ' engine');
        const boot = b.boot(); ok(boot.ok, id + ' boots: ' + boot.errors.join(' '));
        b.run(120, { z: true }); b.draw(g);
        ok(!b.errors.length, id + ' drew: ' + b.errors.join(' '));
    }
});

t('the puzzle timeline palette offers Money Stackaz', () => {
    const step = TL.fromPalette('money');
    eq(step.mode, 'money'); eq(step.cfg.title, 'Money Stackaz');
    ok(TL.DS_ARCADE.includes('money') && TL.DS_ARCADE.includes('gradius'), 'DS router whitelist');
});

console.log(`\n${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
