/* test_import.js - WP-1.7: one import interface; the original is kept, every change is a warning. node ds/tests/test_import.js */
'use strict';
const I = require('../kit/nrimport.js'), S = require('../kit/nrproject.js');
let pass = 0, fail = 0; const ok = (c, m) => { if (c) pass++; else { fail++; console.log('FAIL ' + m); } };
const img = (w, h, f) => { const d = new Uint8ClampedArray(w * h * 4); for (let i = 0; i < w * h; i++) { const c = f(i % w, (i / w) | 0); d.set(c, i * 4); } return { w, h, data: d }; };
const bytes = s => new TextEncoder().encode(s);
ok(['image', 'hero', 'face', 'sound', 'midi', 'model'].every(k => I.kinds().includes(k)), 'all six importers are registered');
/* image */
let r = I.run('image', { name: 'tile.png', bytes: bytes('PNGDATA'), image: img(12, 8, (x, y) => [x * 20, y * 30, 5, y < 2 ? 0 : 255]) });
ok(r.ok && r.converted.w === 12 && r.warnings.some(w => /multiple of 8/.test(w)) && r.warnings.some(w => /transparent/.test(w)), 'image: size and transparency warnings');
ok(r.original.name === 'tile.png' && r.original.data && r.original.hash, 'image: the original is kept next to the result');
/* same bytes -> same id, and the id differs by kind */
ok(I.run('image', { bytes: bytes('PNGDATA'), image: img(8, 8, () => [1, 2, 3, 255]) }).id === r.id, 'the same file gives the same id');
/* hero */
r = I.run('hero', { name: 'hero.png', bytes: bytes('h'), image: img(144, 16, (x, y) => [x, y * 10, 99, 255]) }); ok(r.ok && r.converted.poses === 9 && r.warnings.some(w => /reduced/.test(w)), 'hero 144x16: 9 poses, colour warning');
r = I.run('hero', { bytes: bytes('h'), image: img(32, 32, () => [0, 0, 0, 255]) }); ok(!r.ok && r.warnings.some(w => /144x16/.test(w)), 'hero with the wrong size is refused with the sizes named');
r = I.run('hero', { bytes: bytes('h'), image: img(64, 16, () => [9, 9, 9, 255]) }); ok(r.ok && r.warnings.some(w => /4 frames/.test(w)), 'hero 64x16: 4-frame warning');
/* face */
r = I.run('face', { bytes: bytes('f'), image: img(40, 80, (x, y) => [200, 150, 120, 255]) }); ok(r.ok && r.converted.size === 64 && r.warnings.some(w => /not square/.test(w)) && r.warnings.some(w => /smaller than 64/.test(w)), 'face: stretch and blocky warnings');
/* sound: build a tiny WAV (stereo, 44100, 16-bit, 0.1 s) */
const wav = (ch, rate, bits, n) => { const u = new Uint8Array(44 + n), dv = new DataView(u.buffer); u.set(bytes('RIFF'), 0); dv.setUint32(4, 36 + n, true); u.set(bytes('WAVEfmt '), 8); dv.setUint32(16, 16, true); dv.setUint16(20, 1, true); dv.setUint16(22, ch, true); dv.setUint32(24, rate, true); dv.setUint32(28, rate * ch * bits / 8, true); dv.setUint16(32, ch * bits / 8, true); dv.setUint16(34, bits, true); u.set(bytes('data'), 36); dv.setUint32(40, n, true); return u; };
r = I.run('sound', { name: 'a.wav', bytes: wav(2, 44100, 16, 17640) }); ok(r.ok && r.converted.channels === 2 && r.warnings.some(w => /stereo/.test(w)) && r.warnings.some(w => /44100/.test(w)), 'sound: stereo and sample-rate warnings');
r = I.run('sound', { bytes: bytes('not a wav at all, definitely not, padding padding padding') }); ok(!r.ok && r.warnings.some(w => /only WAV/.test(w)), 'sound: a non-WAV is refused plainly');
r = I.run('sound', { bytes: wav(1, 11025, 8, 1000) }); ok(r.ok && r.warnings.length === 0, 'sound: a small mono 11 kHz file converts with no warnings');
/* midi: a minimal type-0 file with one note */
const mid = Uint8Array.from([0x4d, 0x54, 0x68, 0x64, 0, 0, 0, 6, 0, 0, 0, 1, 0, 96, 0x4d, 0x54, 0x72, 0x6b, 0, 0, 0, 12, 0, 0x90, 60, 100, 60, 0x80, 60, 0, 0, 0xff, 0x2f, 0]);
r = I.run('midi', { name: 'a.mid', bytes: mid }); ok(r.ok && r.converted.notes === 1, 'midi: a one-note file imports'); r = I.run('midi', { bytes: bytes('nope') }); ok(!r.ok && r.warnings.some(w => /not a MIDI/.test(w)), 'midi: a non-MIDI file is refused');
/* model */
r = I.run('model', { name: 'a.obj', bytes: bytes('v 0 0 0\nv 1 0 0\nv 0 1 0\nf 1 2 3\n') }); ok(r.ok && r.converted.triangles === 1 && r.warnings.some(w => /texture coordinates/.test(w)), 'model: counts and a no-UV warning');
r = I.run('model', { bytes: bytes('hello') }); ok(!r.ok, 'model: an empty file is refused');
/* big originals keep only a fingerprint, and the record says so */
const big = new Uint8Array(I.KEEP_LIMIT + 10); r = I.run('image', { bytes: big, image: img(8, 8, () => [1, 1, 1, 255]) }); ok(!r.original.data && r.warnings.some(w => /only its name, size and fingerprint/.test(w)), 'a large original keeps only name, size and hash, and says so');
/* store in the project and re-convert from the kept original */
const P = { format: 'notareal-project', version: 2, meta: { title: 'T' }, levels: [] }; const m = I.run('midi', { name: 'a.mid', bytes: mid }); const id = I.add(P, m); S.migrate(P); ok(P.imports[id] && S.validate(P).ok, 'the record sits in the project and the project still validates');
const again = I.reconvert(P.imports[id], {}); ok(again.ok && again.converted.notes === 1 && again.id === id, 'reconvert works from the kept original');
const gone = JSON.parse(JSON.stringify(m)); delete gone.original.data; let threw = false; try { I.reconvert(gone, {}); } catch (e) { threw = /not kept/.test(e.message); } ok(threw, 'reconvert says plainly when the original was not kept');
console.log('import: ' + pass + ' passed, ' + fail + ' failed'); process.exit(fail ? 1 : 0);
