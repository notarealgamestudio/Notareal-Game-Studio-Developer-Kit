#!/usr/bin/env node
/* Regression test for the Cruise 64 data writer: encode, parse, wrap, size limits, editing. */
const C = require('../kit/nrcruise64.js');
const assert = require('assert');
let n = 0;
const ok = (v, msg) => { assert.ok(v, msg); n++; };
ok(C.CARS.length === 10 && C.STAGES.length === 8, '10 cars and 8 stages');
ok(C.CARS.every(c => c.colors.length === 4 && c.name.length <= 15), 'car colours and name length');
ok(C.STAGES.every(s => s.pieces.length >= 12 && s.pieces.length <= C.MAX_PIECES), 'pieces per stage in range');
ok(C.STAGES.every(s => C.stageLength(s) > 2500), 'every stage is a real road');
const built = C.build({});
ok(built.cars === 10 && built.stages === 8, 'build counts');
ok(built.block.length < 65536, 'fits the 64K NRG window');
ok(String.fromCharCode(...built.block.slice(0, 8)) === 'NRGDATA1', 'NRGDATA1 magic');
const dv = new DataView(built.block.buffer);
ok(dv.getUint32(16, true) === 2, 'two sections (CR64, CRST)');
const off = dv.getUint32(24, true), size = dv.getUint32(28, true);
const G = C.parse(built.block.slice(off, off + size));
ok(G.cars.length === 10 && G.stages.length === 8, 'parse counts');
ok(G.cars[0].name === C.CARS[0].name && G.cars[0].top === C.CARS[0].top, 'car round trip');
ok(G.cars[8].unlock === 1 && G.cars[9].unlock === 2, 'unlock rules round trip');
ok(JSON.stringify(G.stages[3].pieces) === JSON.stringify(C.STAGES[3].pieces), 'track pieces round trip');
ok(G.stages[0].song === 0 && G.stages[0].solid === 1 && G.stages[0].wreckPct === 100 && G.stages[0].musVol === 100, 'rules default to standard when unset');
{ const H = JSON.parse(JSON.stringify(C.DEFAULT)); Object.assign(H.stages[1], { song: 3, solid: 0, wreckPct: 0, stallPct: 150, musVol: 40, sfxVol: 0 });
  const b2 = C.parse(C.encode(H)); const r = b2.stages[1];
  ok(r.song === 3 && r.solid === 0 && r.wreckPct === 0 && r.stallPct === 150 && r.musVol === 40 && r.sfxVol === 0, 'song / solid / wreck / stall / volume rules round trip (incl. 0%)'); }
ok(G.stages[7].name === C.STAGES[7].name && G.stages[2].weather === C.STAGES[2].weather, 'stage settings round trip');
/* editing: a changed car and a longer track survive */
const E = JSON.parse(JSON.stringify(C.DEFAULT)); E.title = 'Test Race'; E.cars[1].name = 'Edited'; E.cars[1].top = 77; E.stages[0].pieces.push([6, 20, 0, 0, 0x22]); E.stages[0].intro = 'Hello road.';
const b2 = C.build(E), d2 = new DataView(b2.block.buffer), o2 = d2.getUint32(24, true), s2 = d2.getUint32(28, true), G2 = C.parse(b2.block.slice(o2, o2 + s2));
ok(G2.title === 'Test Race' && G2.cars[1].name === 'Edited' && G2.cars[1].top === 77, 'edited car and title');
ok(G2.stages[0].pieces.length === E.stages[0].pieces.length && G2.stages[0].pieces[G2.stages[0].pieces.length - 1][1] === 20, 'edited track piece');
const so = d2.getUint32(36, true); const txt = Buffer.from(b2.block.slice(so, so + 40)).toString().replace(/\0.*$/, '');
ok(txt === 'Hello road.', 'story text written');
let threw = false; try { C.parse(new Uint8Array(64)); } catch (e) { threw = true; } ok(threw, 'junk is rejected');
/* named pieces: the editor shows flags and scenery by name, the ROM keeps the byte */
const P = [8, 0, 0, C.FLAGS.RAMP | C.FLAGS.CHECK, 4 | (5 << 4)];
ok(C.pieceFlags(P).join(',') === 'Ramp,Checkpoint', 'flags decode by name');
ok(C.pieceScenery(P).left === 'Cliff / rock' && C.pieceScenery(P).right === 'Water / void', 'scenery decodes to left/right names');
ok(/^8 units, straight, level/.test(C.pieceText(P)) && /Ramp/.test(C.pieceText(P)), 'a piece reads as plain text');
{ const E3 = JSON.parse(JSON.stringify(C.DEFAULT)); E3.stages[0].pieces = [[12, 24, 0, C.FLAGS.BRIDGE, 2 | (6 << 4)]]; const G3 = C.parse(C.encode(E3));
  ok(G3.stages[0].pieces[0][3] === C.FLAGS.BRIDGE && C.pieceScenery(G3.stages[0].pieces[0]).left === 'Dense' && C.pieceScenery(G3.stages[0].pieces[0]).right === 'Billboards', 'named flags and scenery survive a pack and parse'); }
console.log('cruise64 data writer ok: ' + n + ' checks');
