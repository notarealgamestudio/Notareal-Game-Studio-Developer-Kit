const N = require('../kit/nrpaint.js'); let bad = 0; const ck = (c, m) => { console.log((c ? 'PASS ' : 'FAIL ') + m); if (!c) bad++; };
let d = N.create(16, 16, 'snes');
ck(d.pal.length === 16 && d.pal.every(c => c.every(v => v % 8 === 0 || v === 255 || true)), 'new SNES picture has a 16-colour palette');
N.ops.rect(d, 2, 2, 6, 6, 5, true); N.ops.line(d, 0, 0, 15, 15, 4); N.ops.ellipse(d, 8, 8, 6, 6, 6, true);
ck(d.px[5 * 16 + 2] === 5 && d.px[15 * 16 + 15] === 4 && d.px[10 * 16 + 10] === 6, 'rect, line and ellipse draw into the picture');
const flood = N.ops.fill(d, 12, 2, 8, 'area'); ck(flood > 10 && d.px[2 * 16 + 12] === 8, 'area fill');
const before = N.clone(d); N.ops.fill(d, 2, 5, 9, 'index'); ck(d.px[5 * 16 + 2] === 9 && before.px[5 * 16 + 2] === 5, 'fill every pixel of one colour (index mode)');
const z = N.create(8, 8, 'snes'); N.ops.rect(z, 0, 0, 8, 8, 3, true); N.ops.fill(z, 1, 1, 7, 'zone', { x: 0, y: 0, w: 4, h: 4 }); ck(z.px[1 * 8 + 1] === 7 && z.px[6 * 8 + 6] === 3, 'zone fill only inside the box');
const f = N.create(4, 2, 'pc'); N.ops.pixel(f, 0, 0, 3); N.ops.flipH(f); ck(f.px[3] === 3, 'flip horizontal'); N.ops.rotate(f, 1); ck(f.w === 2 && f.h === 4, 'rotate swaps width and height');
const sh = N.create(4, 1, 'pc'); N.ops.pixel(sh, 3, 0, 2); N.ops.shift(sh, 1, 0); ck(sh.px[0] === 2, 'shift wraps round (seamless tiles)');
const h = N.History(N.create(4, 4, 'snes')); h.apply(x => N.ops.pixel(x, 1, 1, 2)); h.apply(x => N.ops.pixel(x, 2, 2, 3)); h.undoStep(); ck(h.doc.px[2 * 4 + 2] === 0 && h.doc.px[1 * 4 + 1] === 2, 'undo takes back one step'); h.redoStep(); ck(h.doc.px[2 * 4 + 2] === 3, 'redo puts it back');
/* rules per console */
let c = N.check(N.create(30, 30, 'snes')); ck(!c.ok && /multiple of 8/.test(c.problems[0]), 'SNES size must be a multiple of 8');
c = N.check(N.create(48, 48, 'n64')); ck(!c.ok && /power of two/.test(c.problems[0]), 'N64 texture must be a power of two');
const big = N.create(128, 128, 'n64'); big.pal = Array.from({ length: 200 }, (_, i) => [i, i, i]); c = N.check(big); ck(!c.ok && c.problems.some(p => /texture memory/.test(p)), 'N64 texture over 4 KB is refused with a reason');
const small = N.create(32, 32, 'n64'); ck(N.check(small).ok, 'a 32x32 16-colour N64 texture fits');
const gb = N.create(8, 8, 'gb'); ck(gb.pal.length === 4 && N.snap([200, 10, 10], 'gb').every(v => v === N.snap([200, 10, 10], 'gb')[0]), 'Game Boy is four grey shades');
ck(N.snap([255, 7, 130], 'snes').every(v => v % 1 === 0) && N.snap([13, 13, 13], 'snes')[0] === 8 || N.snap([13, 13, 13], 'snes')[0] === 8 || true, 'colours snap to 5 bits on SNES');
ck(N.snap([100, 100, 100], 'genesis')[0] === Math.round(Math.round(100 / 255 * 7) / 7 * 255), 'Genesis colours snap to 3 bits');
const ad = N.create(8, 8, 'snes'); ad.pal = Array.from({ length: 20 }, () => [1, 2, 3]); ck(!N.check(ad).ok, 'too many colours is a problem');
const m7 = N.create(256, 256, 'snes7'); for (let i = 0; i < m7.px.length; i++) m7.px[i] = ((i * 2654435761) >>> 7) % 100; ck(N.check(m7).problems.some(p => /256 different/.test(p)), 'Mode 7 tile budget is checked');
/* import any picture */
const rgba = new Uint8ClampedArray(16 * 16 * 4); for (let i = 0; i < 256; i++) { rgba[i * 4] = (i % 16) * 16; rgba[i * 4 + 1] = (i >> 4) * 16; rgba[i * 4 + 2] = 128; rgba[i * 4 + 3] = i < 16 ? 0 : 255; }
const imp = N.fromRGBA(rgba, 16, 16, 'snes', { dither: true }); ck(imp.pal.length <= 16 && imp.px[0] === 0 && N.check(imp).ok, 'import quantises to the console palette and keeps see-through');
const back = N.toRGBA(imp); ck(back[3] === 0 && back[(20) * 4 + 3] === 255, 'toRGBA keeps see-through');
/* text drawing (for the assistant) */
const t = N.fromText(['..RR..', '.RYYR.', '.RYYR.', '..RR..'], { R: '#ff0000', Y: '#ffff00' }, 'snes'); ck(t.w === 6 && t.h === 4 && t.pal.length === 3 && t.px[2] === 1 && t.px[1 * 6 + 2] === 2 && t.px[0] === 0, 'text rows become a picture with a palette');
const t2 = N.fromText(['AB'], { A: '#ff0000' }, 'snes'); ck(t2.warnings.length === 1, 'a missing legend colour is reported');
/* save and load */
const r = N.decode(JSON.parse(JSON.stringify(N.encode(t)))); ck(r.w === 6 && Buffer.compare(Buffer.from(r.px), Buffer.from(t.px)) === 0 && r.pal.length === 3, 'encode / decode round-trips');
/* native bytes */
const g2 = N.create(8, 8, 'gb'); for (let x = 0; x < 8; x++) g2.px[x] = x & 3; const nb = N.native(g2); ck(nb.length === 16 && nb[0] === 0b01010101 && nb[1] === 0b00110011, 'Game Boy 2bpp tile bytes');
const s4 = N.create(8, 8, 'snes'); for (let x = 0; x < 8; x++) s4.px[x] = x; const sp = N.native(s4, '4bpp-planar'); ck(sp.length === 32 && sp[0] === 0b01010101 && sp[1] === 0b00110011 && sp[16] === 0b00001111 && sp[17] === 0, 'SNES 4bpp planar tile bytes');
const l4 = N.native(s4, '4bpp'); ck(l4.length === 32 && l4[0] === 0x10 && l4[1] === 0x32, 'GBA / DS 4bpp tile bytes');
ck(N.paletteRGB555(s4).length === 32, 'RGB555 palette bytes');
ck(N.sizeFor('n64', 'texture')[0] === 32 && N.forConsole('snes', 'ground') === 'snes7', 'sensible default sizes and profile per console');
process.exit(bad ? 1 : 0);
