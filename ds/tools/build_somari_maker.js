#!/usr/bin/env node
/* build_somari_maker.js - SOMARI MAKER: packs your own hero art/names into the prebuilt maker2d engine (cd engine/maker2d && make first).
 * Without arguments the ROM keeps the built-in original stand-in heroes. With art, the engine reads an optional 'MKH9' section (the older 4-frame 'MKHR' is still read):
 *   names[2][16] then 2 heroes x 9 poses x 16x16 RGB555 (bit 15 = opaque, 0 = transparent).
 *   Poses: 0 idle/crouch, 1-3 run, 4 jump (also the spin ball), 5 skid, 6 hurt, 7-8 goal.
 * usage: node tools/build_somari_maker.js [--heroA a.png] [--heroB b.png] [--nameA SOMARI] [--nameB NAME] [--out file.nds]
 *   a.png / b.png = a 144x16 sheet (nine 16x16 poses side by side) or a 64x16 sheet (idle, run1, run2, jump); transparent background. */
const path = require('path'), fs = require('fs'), root = path.join(__dirname, '..');
global.window = global;
const NR = require(path.join(root, 'kit/nrkit.js')), EK = require(path.join(root, 'kit/nrenginekit.js'));
function arg(n) { const i = process.argv.indexOf('--' + n); return i > 0 ? process.argv[i + 1] : null; }
function framesFromPng(file) {
    const p = EK.readPng(new Uint8Array(fs.readFileSync(file)));
    if ((p.w !== 64 && p.w !== 144) || p.h !== 16) throw new Error(file + ': hero art must be a 144x16 sheet (9 poses) or a 64x16 sheet (4 frames), got ' + p.w + 'x' + p.h);
    const nf = p.w / 16, out = new Uint16Array(nf * 256);
    for (let f = 0; f < nf; f++) for (let y = 0; y < 16; y++) for (let x = 0; x < 16; x++) {
        const i = (y * p.w + f * 16 + x) * 4, a = p.data[i + 3];
        out[f * 256 + y * 16 + x] = a < 128 ? 0 : (0x8000 | (p.data[i] >> 3) | ((p.data[i + 1] >> 3) << 5) | ((p.data[i + 2] >> 3) << 10));
    }
    return out;
}
const UMAP = [0, 1, 2, 1, 3, 0, 3, 0, 0];   // 4-frame sheets are expanded to the 9 poses with the same mapping the engine uses
function nine(fr) { if (!fr || fr.length === 9 * 256) return fr; const o = new Uint16Array(9 * 256); for (let k = 0; k < 9; k++) o.set(fr.subarray(UMAP[k] * 256, UMAP[k] * 256 + 256), k * 256); return o; }
function mkhr(a, b, nameA, nameB) {   // the section bytes: 'MKH9' = names + 2 heroes x 9 poses x 16x16 RGB555
    a = nine(a); b = nine(b);
    const buf = new Uint8Array(32 + 2 * 9 * 512);
    [nameA, nameB].forEach((n, k) => { for (let i = 0; i < 15 && n && i < n.length; i++) buf[k * 16 + i] = n.charCodeAt(i) & 127; });
    [a, b].forEach((fr, k) => { if (!fr) return; for (let i = 0; i < fr.length; i++) { const o = 32 + k * 9 * 512 + i * 2; buf[o] = fr[i] & 255; buf[o + 1] = fr[i] >> 8; } });
    return buf;
}
function block(section) {   // NRGDATA1 block with one section
    const hdr = 32, at = 48, blk = new Uint8Array(at + ((section.length + 15) & ~15)), v = new DataView(blk.buffer);
    blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(8, 64 * 1024, true); v.setUint32(12, blk.length, true); v.setUint32(16, 1, true);
    blk.set([...'MKH9'].map(c => c.charCodeAt(0)), 20); v.setUint32(24, at, true); v.setUint32(28, section.length, true); blk.set(section, at); void hdr;
    return blk;
}
if (require.main === module) {
    const out = arg('out') || path.join(root, 'artifacts/somari_maker/somari_maker.nds'), A = arg('heroA'), B = arg('heroB');
    let rom = new Uint8Array(fs.readFileSync(path.join(root, 'engine/maker2d/nr_maker2d.nds')));
    if (A || B) rom = NR.patchROM(rom, block(mkhr(A && framesFromPng(A), B && framesFromPng(B), arg('nameA'), arg('nameB')))).rom;
    try { rom = NR.patchBanner(rom, { title: 'SOMARI MAKER\nNotareal Game Studios' }); } catch (e) { console.log('banner', e.message); }
    fs.mkdirSync(path.dirname(out), { recursive: true }); fs.writeFileSync(out, rom); console.log(out, rom.length, A || B ? 'with custom hero art' : 'built-in heroes');
}
module.exports = { mkhr, block, framesFromPng };
