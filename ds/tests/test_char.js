/* test_char.js - the create-a-character screen feeds the engine, and a .png becomes a real face wrap.
 * node ds/tests/test_char.js */
'use strict';
const path = require('path');
process.chdir(path.join(__dirname, '..', 'tools'));
require('../kit/nrcolor.js'); require('../kit/nr3d_sandbox.js');
const NR = require('../kit/nrkit.js'), F = require('../kit/nrfacepng.js');

let pass = 0, fail = 0;
const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };
function sections(block) {
    const dv = new DataView(block.buffer, block.byteOffset, block.byteLength), n = dv.getUint32(16, true), out = {};
    for (let i = 0; i < n; i++) { const p = 20 + i * 12, id = String.fromCharCode(block[p], block[p + 1], block[p + 2], block[p + 3]); out[id] = { at: dv.getUint32(p + 4, true), size: dv.getUint32(p + 8, true) }; }
    return out;
}

/* 1. the packer: any picture to 64x64 RGB555, nearest neighbour */
const red = new Uint8Array(32 * 32 * 4); for (let i = 0; i < 32 * 32; i++) { red[i * 4] = 255; red[i * 4 + 3] = 255; }
const w1 = F.fromRGBA(red, 32, 32);
ok(w1.bytes === 8192 && w1.w === 64 && w1.h === 64, 'a 32x32 picture becomes an 8192-byte 64x64 wrap');
ok(F.rgb555(255, 0, 0) === 31, 'pure red packs to RGB555 31');
const raw = Buffer.from(w1.b64, 'base64');
ok((raw[0] | (raw[1] << 8)) === 31 && raw.length === 8192, 'the wrap starts with the red pixel in little-endian RGB555');
const two = new Uint8Array(64 * 64 * 4); for (let y = 0; y < 64; y++) for (let x = 0; x < 64; x++) { const i = (y * 64 + x) * 4; if (x < 32) { two[i] = 255; } else { two[i + 2] = 255; } two[i + 3] = 255; }
const w2 = Buffer.from(F.fromRGBA(two, 64, 64).b64, 'base64');
ok((w2[0] | (w2[1] << 8)) === F.rgb555(255, 0, 0) && (w2[63 * 2] | (w2[63 * 2 + 1] << 8)) === F.rgb555(0, 0, 255), 'the top-left is red and the top-right is blue');
const skin = Buffer.from(F.fromRGBA(new Uint8Array(8 * 8 * 4), 8, 8, { skin: [200, 100, 50] }).b64, 'base64');
ok((skin[0] | (skin[1] << 8)) === F.rgb555(200, 100, 50), 'a transparent picture is filled with the skin tone');
let refused = false; try { F.fromRGBA(null, 0, 0); } catch (e) { refused = true; }
ok(refused, 'a missing picture is refused');

/* 2. the cast drives the wrestling ROM: name, look, dimensions and the face */
const P = { cast: [
    { name: 'Juniper', sex: 1, skin: 3, hair: 5, hairc: 6, eyes: 2, beard: 1, top: 7, pants: 4, boots: 9, height: 1.2, build: 0.85, fin: 2, heel: 0, preset: 1, key: 5, tempo: 120, power: 110, tough: 95, speed: 120, gain: 100, games: { wrestling: true }, faceWrap: { b64: w1.b64 } },
    { name: 'Rook', sex: 0, skin: 1, hair: 2, hairc: 2, eyes: 1, beard: 0, top: 2, pants: 2, boots: 3, height: 0.95, build: 1.25, games: { wrestling: true } }
], wrestle: { matchType: 3, title: 'Test' } };
const r = NR.buildDSWrestling(P), s = sections(r.block);
ok(!!s.WRCF && !!s.FACE, 'the block has WRCF and FACE');
const wr = r.block.subarray(s.WRCF.at, s.WRCF.at + s.WRCF.size);
ok(wr[0] === 2, 'two wrestlers are written');
ok(Buffer.from(wr.subarray(4, 4 + 7)).toString('latin1') === 'JUNIPER', 'the cast name is in WRCF');
ok(wr[4 + 16] === 1 && wr[4 + 17] === 3 && wr[4 + 18] === 5, 'sex, skin and hair style come from the cast');
ok(wr[4 + 19] === 6 && wr[4 + 20] === 2 && wr[4 + 21] === 1, 'hair colour, eyes and beard too');
ok(wr[4 + 25] === 120 && wr[4 + 26] === 85, 'height x100 and build x100 are the dimensions you set');
ok(wr[4 + 25 + 40] === 95 && wr[4 + 26 + 40] === 125, 'the second character keeps its own dimensions');
const face = r.block.subarray(s.FACE.at, s.FACE.at + s.FACE.size);
ok(face[0] === 1 && face[4] === 0, 'one face, on slot 0');
ok(face[8] === 31 && face[9] === 0, 'the face picture is the PNG that was uploaded');
ok(s.FACE.size === 4 + 8196, 'the FACE section is exactly one 64x64 wrap');
const P2 = JSON.parse(JSON.stringify(P)); delete P2.cast[0].faceWrap;
const r2 = NR.buildDSWrestling(P2), s2 = sections(r2.block);
ok(!s2.FACE, 'no face picture means no FACE section, and the engine draws its own');

console.log(`${pass} passed, ${fail} failed`);
process.exit(fail ? 1 : 0);
