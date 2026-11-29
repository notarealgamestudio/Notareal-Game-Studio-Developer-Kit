/* test_ds_tpad.js - the DS bottom screen the ROM reads, checked in the real data block.
 * The exporter writes P.touch as a TPAD section (128x192 palette, the picture, the buttons, the widgets) and
 * engine/side2d reads it. This builds that block with the shipped library art and inspects the section. */
'use strict';
const fs = require('fs'), path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
const NR = require('../kit/nrkit.js');
const { PNG } = require(path.join(__dirname, '../tools/node_modules/pngjs'));
require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js'); require('../kit/nrtouch.js');
require('../kit/nrplan.js'); require('../kit/nrenginekit.js');
const K = require('../kit/nrenginekit.js'), T = require('../kit/nrtouch.js');

const LIB = path.join(__dirname, '../library/'), file = r => fs.readFileSync(LIB + r.slice(4));
const assets = { img: r => { const p = PNG.sync.read(file(r)); return { w: p.width, h: p.height, data: p.data }; }, snd: r => NR.toPCM8(NR.parseWav(new Uint8Array(file(r)))) };

/* the block is: 'NRGDATA1', u32 total at 12, u32 count at 16, then per section: 4-char id, u32 offset, u32 size */
function sections(block) {
    const dv = new DataView(block.buffer, block.byteOffset, block.byteLength), n = dv.getUint32(16, true), out = {};
    if (String.fromCharCode(...block.slice(0, 8)) !== 'NRGDATA1') throw new Error('not a data block');
    for (let i = 0; i < n; i++) {
        const p = 20 + i * 12, id = String.fromCharCode(block[p], block[p + 1], block[p + 2], block[p + 3]);
        out[id] = { at: dv.getUint32(p + 4, true), size: dv.getUint32(p + 8, true) };
    }
    return out;
}

let pass = 0, fail = 0;
const ok = (c, m) => { c ? pass++ : (fail++, console.log('FAIL ' + m)); };

/* 1. a DS starter gets a real touch layout from the plan */
const P = K.start('ds_side2d', { seed: 2 });
/* the plan picks the layout that fits this game type (see test_ds_screens.js): a side-scroller gets the live map */
ok(P.touch && P.touch.layout === T.recommend(P.genre, P.arcade && P.arcade.mode).id, 'the DS starter plans the layout recommended for its game type (' + (P.touch && P.touch.layout) + ')');
const tc = T.compile(P.touch);
ok(tc.buttons.length >= 2, 'that layout has real buttons (' + tc.buttons.length + ')');
ok(tc.buttons.every(b => b.action > 0), 'every button carries an engine action, not just a picture');
ok(tc.image && tc.image.w === 256 && tc.image.h === 192, 'the pad picture is 256x192');

/* 2. the block the exporter builds carries it */
const r = NR.buildDS(P, assets), secs = sections(r.block);
ok(!!secs.TPAD, 'the DS data block has a TPAD section');
ok(!secs.TCHN, 'and no dead section name the engine ignores');
const b = secs.TPAD, dv = new DataView(r.block.buffer, r.block.byteOffset, r.block.byteLength);
const nb = r.block[b.at + 2], nw = r.block[b.at + 3];
ok(nb === tc.buttons.length && nw === tc.widgets.length, 'TPAD records the same buttons and widgets (' + nb + '/' + nw + ')');
ok(b.size === 8 + 49152 + 512 + nb * 8 + nw * 8, 'TPAD size matches picture + palette + tables (' + b.size + ')');
let nonEmpty = 0; for (let i = 0; i < 49152; i++) if (r.block[b.at + 8 + i]) nonEmpty++;
ok(nonEmpty > 3000, 'the pad picture is not blank (' + nonEmpty + ' lit pixels)');

/* 3. the plan now tells the truth about both DS screen items */
const a = require('../kit/nrplan.js').audit(P, K.get('ds_side2d'));
ok(a.items.find(i => i.id === 'bottomscreen').status === 'done', 'plan: bottom screen the ROM reads = done');
const sc = a.items.find(i => i.id === 'touchscenes');
ok(sc.status === 'done', 'plan: scene buttons = done');
ok(/ROM/.test(sc.note || ''), 'and the note says what the ROM does with them');
const bs = P.ds.bottomScreen.buttons;
ok(bs.length >= 2 && bs.every(b => b.engine), 'every bottom-screen button names the engine action the ROM performs');
ok(bs.every(b => ['restart', 'pause', 'map', 'music', 'select'].includes(b.engine)), 'and that action is one the engine has');

/* 4. engines that draw their own second screen do not get a dead TPAD layout their ROM ignores */
for (const kid of ['ds_puzzle', 'ds_skate3d']) {
    const k = K.get(kid); if (!k) continue;
    const Q = K.start(kid, { seed: 5 });
    ok(Q.touch === undefined, kid + ': no dead TPAD layout (its prebuilt engine draws its own bottom screen)');
}

console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
