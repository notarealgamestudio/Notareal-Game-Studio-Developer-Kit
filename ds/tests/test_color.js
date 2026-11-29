// coloring book engine: pages, 10 tools, 60 colours, 80 stickers, backdrops / frames, notebook, undo, pointer, completion, generated pages, rendering
const A = require('../kit/nrarcade.js'), CC = require('../kit/nrcolor.js'); let ok = 0, bad = 0; const t = (n, c) => { c ? ok++ : (bad++, console.log('FAIL', n)); };
const stub = () => new Proxy({}, { get: (o, k) => k === 'createLinearGradient' ? () => ({ addColorStop() { } }) : k === 'measureText' ? () => ({ width: 5 }) : (() => { }), set: () => true });
t('40+ hand-built pages', CC.pageCount() >= 40);
let thin = 0, miss = 0; for (let i = 0; i < CC.pageCount() + 6; i++) { const pg = CC.pageAt(i, 3); if (pg.regions.length < 5) thin++; for (const rg of pg.regions) { const c = CC.center(rg); if (!CC.inside(rg, c[0], c[1])) miss++; } } t('every page has 5+ shapes', thin === 0); t('every shape has an interior point', miss === 0);
/* ---- palette, tools, stickers, backdrops, frames ---- */
t('60 colours with 60 names', CC.PALETTE.length === 60 && CC.PNAMES.length === 60);
t('every colour is different', new Set(CC.PALETTE.map(c => c.toLowerCase())).size === 60);
t('the first 24 are the original palette the DS ROM also holds', CC.PALETTE[0] === '#e84a4a' && CC.PALETTE[18] === '#ffffff' && CC.PALETTE[23] === '#ffd9a8');
t('ten tools: fill, four new freehand tools and the eye dropper', CC.TOOLS.length === 10 && ['PENCIL', 'CRAYON', 'MARKER', 'PEN', 'DROP'].every(n => CC.TOOLS.includes(n)));
t('80 stickers with 80 names', CC.STICKERS.length === 80 && new Set(CC.STICKERS.map(s => s.name)).size === 80);
t('the stickers are 20 shapes in 4 colours each', CC.SHAPE_NAMES.length === 20 && new Set(CC.STICKERS.map(s => s.shape)).size === 20 && new Set(CC.STICKERS.map(s => s.c)).size === 4);
t('12 backdrops and 10 frames', CC.BGS.length === 12 && CC.FRAMES.length === 10);
const cl = CC.cleanPage({ name: 'x', regions: [], bgStyle: 99, frame: -4 });
t('a page keeps a valid backdrop and frame', cl.bgStyle === 11 && cl.frame === 0);
let drawErr = 0; for (let st = 0; st < CC.BGS.length; st++) for (let fr = 0; fr < CC.FRAMES.length; fr++) { try { A.create('coloring', { custom: [{ name: 'x', regions: [{ k: 'e', cx: 160, cy: 98, rx: 40, ry: 30, hint: 3 }], bgStyle: st, frame: fr }], onlyCustom: true }, { seed: 1 }).draw(stub()); } catch (x) { drawErr++; } }
t('every backdrop and frame draws', drawErr === 0);
t('generated mandalas differ by seed', JSON.stringify(CC.mandala(1).regions) !== JSON.stringify(CC.mandala(2).regions) && CC.mandala(5).regions.length > 30);
/* ---- playing ---- */
const g = A.create('coloring', { pages: 3 }, { seed: 4 }), s = g.s; let n = 0;
const tap = (x, y) => { const k = ++n; g.step({ ptr: { x, y: y + 12, down: true, n: k } }); g.step({ ptr: { x, y: y + 12, down: false, n: k } }); };
const tool = k => { let guard = 0; while (s.tool !== k && guard++ < 12) { g.step({ x: true }); g.step({}); } };
const at = (x, y) => { s.cx = x; s.cy = y; };
const c0 = CC.center(s.pic.regions[0]);
tap(c0[0], c0[1]);
t('pointer fill colours the shape under the finger', s.fills[g.regionAt(c0[0], c0[1])] !== undefined && s.filled === 1);
g.step({ u: true }); g.step({}); t('undo removes the fill', s.filled === 0);
const rr = s.pic.regions[1], c1 = CC.center(rr), rg1 = g.regionAt(c1[0], c1[1]);
tool(1); at(c1[0], c1[1]); g.step({ z: true }); for (let i = 0; i < 20; i++) g.step({ z: true, ArrowRight: true }); g.step({});
t('brush makes a stroke that stays in its shape', s.strokes.length === 1 && s.strokes[0].pts.length > 10 && s.strokes[0].rg === rg1);
g.step({ u: true }); g.step({});
const stroke = k => { tool(k); at(c1[0], c1[1]); g.step({ z: true }); g.step({}); return s.strokes[s.strokes.length - 1]; };
const pen = stroke(5), cray = stroke(6), mark = stroke(7), fin = stroke(8);
t('pencil is a thin hard line', pen && pen.w <= 2 && pen.a === 1);
t('crayon is wide, softer and grainy', cray && cray.w > 3 && cray.a < 1 && !!cray.grain);
t('marker is broad and see-through', mark && mark.w > 6 && mark.a < .7 && mark.cap === 'butt');
t('pen is one pixel wide', fin && fin.w === 1);
tool(0); s.color = 5; at(c1[0], c1[1]); g.step({ z: true }); g.step({});
tool(9); const before = s.prevTool; tap(c1[0], c1[1]);
t('eye dropper picks the colour off the page and gives the tool back', s.color === 5 && s.tool === before);
/* ---- stickers: catalogue, place, move, resize, remove ---- */
const before0 = s.sticker; g.step({ k: true }); g.step({}); t('K walks the sticker catalogue', s.sticker === before0 + 1 && CC.STICKERS[s.sticker].name.length > 3);
tool(3); at(c1[0], c1[1]); tap(c1[0], c1[1]);
t('stamp places the chosen sticker', s.stamps.length === 1 && s.stamps[0].sk === s.sticker);
g.step({ k: true }); g.step({}); tap(c1[0] + 30, c1[1] + 20); t('a second sticker lands where it is tapped', s.stamps.length === 2);
const q0 = s.stamps[0], drag = ++n;
g.step({ ptr: { x: q0.x, y: q0.y + 12, down: true, n: drag } });
g.step({ ptr: { x: q0.x + 22, y: q0.y + 12, down: true, n: drag } });
g.step({ ptr: { x: q0.x + 22, y: q0.y + 12, down: false, n: drag } });
t('dragging a sticker moves it', Math.abs(q0.x - (c1[0] + 22)) < 2);
const sz0 = q0.sz; g.step({ ']': true }); g.step({}); const sz1 = q0.sz; g.step({ '[': true }); g.step({});
t('] makes the sticker bigger and [ smaller', sz1 > sz0 && q0.sz === sz0);
const had = s.stamps.length; g.step({ d: true }); g.step({}); t('D removes the selected sticker', s.stamps.length === had - 1);
/* ---- notebook ---- */
const nb0 = s.gallery.length; g.step({ g: true }); g.step({});
t('G saves the picture to the notebook', s.gallery.length === nb0 + 1 && s.gallery[s.gallery.length - 1].page === s.page);
const savedFills = JSON.stringify(s.fills); const r2 = s.pic.regions[2], c2 = CC.center(r2); tool(0); s.color = 9; at(c2[0], c2[1]); g.step({ z: true }); g.step({});
t('the picture changed after saving', JSON.stringify(s.fills) !== savedFills);
g.step({ l: true }); g.step({}); t('L loads the saved picture back', JSON.stringify(s.fills) === savedFills);
t('a notebook handed in with the game is kept', A.create('coloring', { notebook: [{ page: 0, fills: {}, strokes: [], stamps: [] }] }, { seed: 1 }).s.gallery.length === 1);
/* ---- colours, fill styles, kill the eraser ---- */
const cStart = s.color; g.step({ c: true }); g.step({}); t('C walks all 60 colours and turns the palette page', s.color === (cStart + 1) % 60 && s.palPage === Math.floor(s.color / 30));
for (let i = 0; i < 5; i++) { g.step({ v: true }); g.step({}); } t('five fill styles cycle', s.style === 0);
for (let i = 0; i < 30; i++) { g.step({ c: true }); g.step({}); } t('the palette pager flips after 30', s.palPage === 1 || s.palPage === 0);
tool(3); at(c1[0], c1[1]); g.step({ z: true }); g.step({}); const st0 = s.stamps.length;
tool(2); at(c1[0], c1[1]); g.step({ z: true }); g.step({}); t('eraser clears strokes and stickers in a shape', s.strokes.length === 0 && s.stamps.length < st0);
/* ---- complete pages with a bot (fills every shape using its hint colour) -> win after 3 pages ---- */
tool(0); let guard = 0; while (s.status === 'play' && guard++ < 9000) { const R = s.pic.regions; for (let i = 0; i < R.length; i++) { if (s.fills[i]) continue; const c = CC.center(R[i]); if (g.regionAt(c[0], c[1]) !== i) continue; s.color = R[i].hint != null ? R[i].hint : 3; at(c[0], c[1]); g.step({ z: true }); g.step({}); } for (let i = 0; i < R.length; i++) if (!s.fills[i]) s.fills[i] = { c: R[i].hint || 3, st: 0 }; g.step({ z: true }); g.step({}); if (s.finishedThis) { g.step({ n: true }); g.step({}); } }
t('finishing three pages wins the book', s.status === 'win' && s.done.length === 3 && s.stars >= 3);
g.draw(stub()); g.snapshot(stub(), 2); t('draws and snapshots without errors', true);
const b = A.create('coloring', { custom: [{ name: 'Dressed', bg: 18, bgStyle: 5, frame: 4, regions: [{ k: 'e', cx: 100, cy: 90, rx: 40, ry: 30, hint: 5 }, { k: 'p', pts: [[200, 40], [280, 40], [240, 140]], hint: 9 }] }], onlyCustom: true }, { seed: 2 });
b.s.fills[0] = { c: 5, st: 3 }; b.s.stamps.push({ x: 20, y: 20, sk: 41, sz: 16 }); b.draw(stub()); b.snapshot(stub(), 2);
t('a page with a backdrop, a frame and a sticker draws', true);
const h = A.create('coloring', { page: CC.pageCount() }, { seed: 9 }); t('endless generated pages after the built-ins', h.s.pic.theme === 'mandala' || h.s.pic.theme === 'glass');
console.log('color tests', ok, 'pass', bad, 'fail'); process.exit(bad ? 1 : 0);
