/* test_bracelet_edit.js - the Friendship Bracelets game has to be editable, not generated.
 * Edits go into P.bracelet.data and must appear in the BRDT section the DS ROM reads. */
'use strict';
const path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
const B = require('../kit/nrbracelet.js');

let pass = 0, fail = 0;
const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };

/* the block is NRGDATA1: section id at 20, u32 offset at 24, u32 size at 28 */
function section(block, id) {
    const dv = new DataView(block.buffer, block.byteOffset, block.byteLength), n = dv.getUint32(16, true);
    for (let i = 0; i < n; i++) {
        const p = 20 + i * 12, sid = String.fromCharCode(block[p], block[p + 1], block[p + 2], block[p + 3]);
        if (sid === id) return { at: dv.getUint32(p + 4, true), size: dv.getUint32(p + 8, true) };
    }
    return null;
}

const P = { console: 'ds', bracelet: { cfg: { title: 'Moon Shop', seed: 4, startMoney: 40, days: 30 } } };
const D = B.seed(P);
ok(D.beads.length > 20 && D.patterns.length >= 10 && D.customers.length > 5, 'the starter data is a full shop (' + D.beads.length + ' beads, ' + D.patterns.length + ' patterns, ' + D.customers.length + ' customers)');
ok(D.chapters.length === 8 && D.endings.length === 8, 'eight chapters and eight endings');

/* the starter, built */
const r0 = B.build(P), s0 = section(r0.block, 'BRDT');
ok(!!s0, 'the block has a BRDT section');
const b0 = r0.block.subarray(s0.at, s0.at + s0.size);
ok(b0[0] === D.beads.length && b0[2] === D.patterns.length && b0[3] === D.customers.length, 'the header carries the bead, pattern and customer counts');
ok(b0[4] === 8 && b0[5] === 8, 'and the chapter and ending counts');
ok(b0[8] === 30 && b0[9] === 12, 'days and twelve beads per bracelet');

/* edit it the way the panel and the assistant do */
P.bracelet.data = JSON.parse(JSON.stringify(D));
P.bracelet.data.beads[0].n = 'MOONSTONE';
P.bracelet.data.beads[0].v = 1.25;
P.bracelet.data.beads[0].rgb = [240, 220, 180];
P.bracelet.data.patterns[0].n = 'MY STRAND';
P.bracelet.data.patterns[0].seq = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11];
P.bracelet.data.customers[0].n = 'JUNIPER';
P.bracelet.data.customers[0].budget = 42;
P.bracelet.data.chapters[3].n = 'THE MARKET';
P.bracelet.data.chapters[3].goal = 250;
P.bracelet.data.endings[7].n = 'MOONLIGHT SHOP';
const r1 = B.build(P), s1 = section(r1.block, 'BRDT'), t1 = Buffer.from(r1.block.subarray(s1.at, s1.at + s1.size)).toString('latin1');
ok(s1.size === s0.size, 'editing values does not change the section size');
ok(t1.indexOf('MOONSTONE') >= 0, 'the bead name is in the ROM data');
ok(t1.indexOf('MY STRAND') >= 0, 'the pattern name is in the ROM data');
ok(t1.indexOf('JUNIPER') >= 0, 'the customer name is in the ROM data');
ok(t1.indexOf('THE MARKET') >= 0, 'the chapter name is in the ROM data');
ok(t1.indexOf('MOONLIGHT SHOP') >= 0, 'the ending name is in the ROM data');
const beadAt = 50 + 17 * 10;                                  // header + 17 styles x 10 bytes
ok(r1.block[s1.at + beadAt + 14 + 2 + 1] === 125, 'the bead price is 125 cents');
const rgb = r1.block[s1.at + beadAt + 14] | (r1.block[s1.at + beadAt + 15] << 8);
ok(rgb === ((240 >> 3) | (220 >> 3) << 5 | (180 >> 3) << 10), 'the bead colour is stored as RGB15');
const patAt = beadAt + D.beads.length * 24;
ok(t1.substr(patAt, 9).replace(/\0+$/, '') === 'MY STRAND', 'the pattern name starts its record');
const seqOk = [0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11].every((v, i) => r1.block[s1.at + patAt + 14 + i] === v);
ok(seqOk, 'the twelve edited bead slots are the pattern the ROM reads');
const chapAt = patAt + D.patterns.length * (14 + 12) + D.customers.length * 20;
const goal = r1.block[s1.at + chapAt + 3 * 26 + 24] | (r1.block[s1.at + chapAt + 3 * 26 + 25] << 8);
ok(goal === 25000, 'the chapter goal is stored in cents (' + goal + ')');

/* limits and honest warnings */
P.bracelet.data = JSON.parse(JSON.stringify(D));
P.bracelet.data.beads = new Array(80).fill(0).map((v, i) => ({ n: 'B' + i, rgb: [i, i, i], kind: 'bead', v: 0.1, st: [], letter: '' }));
P.bracelet.data.chapters[2].goal = 900;
const r2 = B.build(P), s2 = section(r2.block, 'BRDT');
ok(r2.block[s2.at] === 64, 'only the 64 beads the engine can stock are written');
ok(r2.warnings.some(w => /64 beads/.test(w)), 'and the build says so');
ok(r2.warnings.some(w => /655/.test(w)), 'a chapter goal over $655.35 is reported, not silently wrapped');
const g2 = r2.block[s2.at + 50 + 170 + 64 * 24 + 30 * 26 + 24 * 20 + 2 * 26 + 24];
ok(g2 === 255, 'the clamped goal is stored as 655.35, the largest 16-bit value (' + g2 + ')');
let refused = false; try { B.build({ bracelet: { cfg: {}, data: { beads: [], patterns: [], customers: [], chapters: [], endings: [] } } }); } catch (e) { refused = /at least one bead/.test(e.message); }
ok(refused, 'an empty shop is refused with a reason');

console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
