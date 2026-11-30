/* Coloring book tab: make your own coloring pages and play them. Pages are plain shapes (ellipse, rounded rectangle, polygon) with a "magic hint" colour each, drawn on a 320x196 sheet.
   Tools: Select/move (drag, resize handle, polygon vertices), Ellipse, Rectangle, Polygon (click points, double-click / Enter closes), Freehand, mirror drawing for symmetrical art, snap, undo / redo,
   forward / back, duplicate, flip, rotate. Built-in pages can be copied and changed. Mandalas and stained-glass windows can be generated and edited. "Play my pages" tries them in the real engine.
   Pages live in the project (P.coloring) and are copied into every Coloring-book game in it (the Arcade tab game and Timeline sections), so exports carry them. */
const CS = { tool: 'select', sel: -1, page: 0, snap: true, mirror: false, hint: 12, undo: [], redo: [], drag: null, pts: [], only: false };
const CPW = 320, CPH = 196, CSC = 2;

function syncColoring() {
    const pages = ((P.coloring && P.coloring.pages) || []).map(NRColor.cleanPage).filter(p => p.regions.length), only = !!(P.coloring && P.coloring.only), put = cfg => { if (!cfg) return; if (pages.length) { cfg.custom = JSON.parse(JSON.stringify(pages)); cfg.onlyCustom = only; } else { delete cfg.custom; delete cfg.onlyCustom; } };
    if (P.arcade && P.arcade.mode === 'coloring') { P.arcade.cfg = P.arcade.cfg || {}; put(P.arcade.cfg); }
    (P.timeline || []).forEach(s => { if (s.type === 'arcade' && s.mode === 'coloring') { s.cfg = s.cfg || {}; put(s.cfg); } });
}
function colorTab(main) {
    P.coloring = P.coloring || { pages: [], only: false }; const pages = P.coloring.pages, box = el('div', { class: 'pane' }); CS.only = !!P.coloring.only;
    if (CS.page >= pages.length) CS.page = Math.max(0, pages.length - 1); const pg = pages[CS.page] || null, regs = pg ? pg.regions : [];
    const changed = (keepUndo) => { dirty = true; P.coloring.pages = pages; syncColoring(); }, push = () => { if (!pg) return; CS.undo.push(JSON.stringify(pg.regions)); if (CS.undo.length > 60) CS.undo.shift(); CS.redo = []; };
    box.append(el('h2', {}, '🖍 Coloring book pages'), el('p', { class: 'hint' }, 'Draw your own coloring pages. Each shape is one tap-to-fill area. The "magic hint" colour is the colour the game suggests for it (players earn stars for matching it). Make a Coloring game on the Arcade tab or add "Coloring book" to the Timeline to play them.'));
    const left = el('div', { style: 'width:230px;flex:none;max-height:calc(100vh - 220px);overflow:auto' }), right = el('div', { style: 'flex:1;min-width:0' });
    box.append(el('div', { class: 'tlwrap' }, left, right));
    /* thumbnails use the real engine so what you see is what the game draws */
    const thumb = (page, w) => { const cv = el('canvas', { width: w, height: Math.round(w * CPH / CPW), style: 'background:#fff;border-radius:6px;display:block' }), g = cv.getContext('2d'); try { const e = NRArcade.create('coloring', { custom: [page], onlyCustom: true }, { seed: 1 }); g.save(); g.scale(w / CPW, w / CPW); e.snapshot(g, 1); g.restore(); } catch (x) { } return cv; };
    left.append(el('h4', {}, 'My pages'), el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { pages.push({ name: 'Page ' + (pages.length + 1), theme: 'mine', bg: 18, regions: [] }); CS.page = pages.length - 1; CS.sel = -1; CS.undo = []; changed(); renderAll(); } }, '+ Blank'), el('button', { class: 'alt', title: 'A new mandala you can edit', onclick: () => { const m = NRColor.mandala(Math.floor(Math.random() * 9999) + 1); pages.push({ name: 'Mandala', theme: 'mine', bg: m.bg, regions: JSON.parse(JSON.stringify(m.regions)) }); CS.page = pages.length - 1; CS.undo = []; changed(); renderAll(); } }, '+ Mandala'), el('button', { class: 'alt', title: 'A new stained-glass window you can edit', onclick: () => { const m = NRColor.glass(Math.floor(Math.random() * 9999) + 1); pages.push({ name: 'Stained glass', theme: 'mine', bg: m.bg, regions: JSON.parse(JSON.stringify(m.regions)) }); CS.page = pages.length - 1; CS.undo = []; changed(); renderAll(); } }, '+ Glass')));
    if (!pages.length) left.append(el('p', { class: 'hint' }, 'No pages yet. Make a blank one, a mandala, or copy a built-in page below.'));
    pages.forEach((p, i) => { const it = el('div', { class: 'it', style: 'display:block;cursor:pointer;border-left:4px solid ' + (i === CS.page ? '#fff' : '#888') + ';padding:4px', onclick: () => { CS.page = i; CS.sel = -1; CS.undo = []; CS.redo = []; renderAll(); } }, thumb(p, 150), el('small', {}, (i + 1) + '. ' + p.name + ' (' + p.regions.length + ')')); left.append(it); });
    left.append(el('label', { style: 'display:block;margin:6px 0' }, el('input', { type: 'checkbox', ...(CS.only ? { checked: '' } : {}), onchange: e => { P.coloring.only = e.target.checked; changed(); renderAll(); } }), ' Play only my pages (skip the built-in ones)'));
    left.append(el('h4', {}, 'Built-in pages (copy one to edit)'), ...NRColor.PAGES.map((p, i) => el('div', { class: 'it', style: 'display:flex;gap:6px;cursor:default;border-left-color:#555' }, thumb(p, 70), el('div', {}, el('small', {}, p.name), el('br'), el('button', { class: 'mini alt', onclick: () => { pages.push({ name: p.name + ' copy', theme: 'mine', bg: p.bg, regions: JSON.parse(JSON.stringify(p.regions)) }); CS.page = pages.length - 1; CS.undo = []; changed(); renderAll(); } }, 'copy')))));
    if (!pg) { right.append(el('p', { class: 'hint' }, 'Pick or make a page on the left to start drawing.')); main.append(box); return; }

    /* ---- toolbar ---- */
    const tools = [['select', '↖ Select / move'], ['ellipse', '⬭ Ellipse'], ['rect', '▭ Rectangle'], ['poly', '⬠ Polygon'], ['free', '✎ Freehand']];
    right.append(el('div', { class: 'row wrap' }, el('input', { value: pg.name, style: 'width:170px', oninput: e => { pg.name = e.target.value.slice(0, 24); changed(); } }), ...tools.map(([k, n]) => el('button', { class: CS.tool === k ? 'go' : 'alt', onclick: () => { CS.tool = k; CS.pts = []; renderAll(); } }, n)),
        el('label', {}, el('input', { type: 'checkbox', ...(CS.snap ? { checked: '' } : {}), onchange: e => { CS.snap = e.target.checked; } }), 'Snap'), el('label', {}, el('input', { type: 'checkbox', ...(CS.mirror ? { checked: '' } : {}), onchange: e => { CS.mirror = e.target.checked; renderAll(); } }), 'Mirror'),
        el('button', { class: 'mini alt', onclick: () => { if (CS.undo.length) { CS.redo.push(JSON.stringify(pg.regions)); pg.regions = JSON.parse(CS.undo.pop()); CS.sel = -1; changed(); renderAll(); } } }, '↶ Undo'), el('button', { class: 'mini alt', onclick: () => { if (CS.redo.length) { CS.undo.push(JSON.stringify(pg.regions)); pg.regions = JSON.parse(CS.redo.pop()); CS.sel = -1; changed(); renderAll(); } } }, '↷ Redo')));
    right.append(el('div', { class: 'row wrap' }, el('small', {}, 'Backdrop'), el('select', { onchange: e => { pg.bgStyle = +e.target.value; changed(); renderAll(); } }, ...NRColor.BGS.map((nm, i) => el('option', { value: i, ...((pg.bgStyle || 0) === i ? { selected: '' } : {}) }, nm))), el('small', {}, 'Frame'), el('select', { onchange: e => { pg.frame = +e.target.value; changed(); renderAll(); } }, ...NRColor.FRAMES.map((nm, i) => el('option', { value: i, ...((pg.frame || 0) === i ? { selected: '' } : {}) }, nm))), el('small', { class: 'hint' }, 'The game paints these under and around the picture (the DS ROM stays fill-only and keeps its 24 colours).')));
    const sw = el('div', { class: 'row wrap', style: 'gap:2px' }, el('small', {}, 'Magic hint colour: '));
    NRColor.PALETTE.forEach((c, i) => sw.append(el('span', { title: NRColor.PNAMES[i], style: `display:inline-block;width:18px;height:18px;border-radius:4px;background:${c};cursor:pointer;border:2px solid ${i === CS.hint ? '#fff' : 'transparent'}`, onclick: () => { CS.hint = i; if (CS.sel >= 0 && regs[CS.sel]) { push(); regs[CS.sel].hint = i; changed(); } renderAll(); } })));
    right.append(sw);

    /* ---- the canvas ---- */
    const cv = el('canvas', { width: CPW * CSC, height: CPH * CSC, class: 'tlroom', style: 'width:' + CPW * CSC + 'px;max-width:100%;background:#fff;touch-action:none', tabindex: '0' }), g = cv.getContext('2d');
    const pos = e => { const b = cv.getBoundingClientRect(); let x = (e.clientX - b.left) * CPW / b.width, y = (e.clientY - b.top) * CPH / b.height; if (CS.snap) { x = Math.round(x / 4) * 4; y = Math.round(y / 4) * 4; } return { x: Math.max(0, Math.min(CPW, x)), y: Math.max(0, Math.min(CPH, y)) }; };
    const bb = rg => { if (rg.k === 'e') return [rg.cx - rg.rx, rg.cy - rg.ry, rg.cx + rg.rx, rg.cy + rg.ry]; if (rg.k === 'r') return [rg.x, rg.y, rg.x + rg.w, rg.y + rg.h]; const xs = rg.pts.map(p => p[0]), ys = rg.pts.map(p => p[1]); return [Math.min(...xs), Math.min(...ys), Math.max(...xs), Math.max(...ys)]; };
    const mirrorOf = rg => { const m = JSON.parse(JSON.stringify(rg)); if (m.k === 'e') { m.cx = CPW - m.cx; m.rot = -m.rot; } else if (m.k === 'r') m.x = CPW - m.x - m.w; else m.pts = m.pts.map(p => [CPW - p[0], p[1]]).reverse(); return m; };
    const addShape = rg => { push(); rg.hint = CS.hint; regs.push(rg); CS.sel = regs.length - 1; if (CS.mirror) { const b = bb(rg), cx = (b[0] + b[2]) / 2; if (Math.abs(cx - CPW / 2) > 6) { regs.push(mirrorOf(rg)); } } changed(); };
    const paint = () => { g.fillStyle = '#fff'; g.fillRect(0, 0, cv.width, cv.height); g.save(); g.scale(CSC, CSC); try { NRArcade.create('coloring', { custom: [{ name: 'x', regions: regs.length ? regs : [{ k: 'e', cx: -99, cy: -99, rx: 1, ry: 1 }] }], onlyCustom: true }, { seed: 1 }).snapshot(g, 1); } catch (x) { }
        g.strokeStyle = 'rgba(0,0,0,.07)'; g.lineWidth = .5; for (let x = 0; x <= CPW; x += 20) { g.beginPath(); g.moveTo(x, 0); g.lineTo(x, CPH); g.stroke(); } for (let y = 0; y <= CPH; y += 20) { g.beginPath(); g.moveTo(0, y); g.lineTo(CPW, y); g.stroke(); }
        if (CS.mirror) { g.strokeStyle = 'rgba(200,0,200,.35)'; g.setLineDash([4, 4]); g.beginPath(); g.moveTo(CPW / 2, 0); g.lineTo(CPW / 2, CPH); g.stroke(); g.setLineDash([]); }
        regs.forEach((r, i) => { const b = bb(r); g.fillStyle = NRColor.PALETTE[r.hint % NRColor.PALETTE.length] || '#f0f'; g.fillRect(b[0], b[1], 5, 5); });
        if (CS.sel >= 0 && regs[CS.sel]) { const r = regs[CS.sel], b = bb(r); g.strokeStyle = '#1a73e8'; g.lineWidth = 1.5; g.setLineDash([3, 2]); g.strokeRect(b[0], b[1], b[2] - b[0], b[3] - b[1]); g.setLineDash([]); g.fillStyle = '#1a73e8'; if (r.k === 'p') r.pts.forEach(p => g.fillRect(p[0] - 3, p[1] - 3, 6, 6)); else g.fillRect(b[2] - 3, b[3] - 3, 7, 7); }
        if (CS.pts.length) { g.strokeStyle = '#d00'; g.lineWidth = 1.5; g.beginPath(); CS.pts.forEach((p, i) => i ? g.lineTo(p[0], p[1]) : g.moveTo(p[0], p[1])); if (CS.cur) g.lineTo(CS.cur.x, CS.cur.y); g.stroke(); CS.pts.forEach(p => { g.fillStyle = '#d00'; g.fillRect(p[0] - 2, p[1] - 2, 4, 4); }); }
        if (CS.drag && CS.drag.kind === 'new') { const d = CS.drag, x0 = Math.min(d.x, d.cx), y0 = Math.min(d.y, d.cy), x1 = Math.max(d.x, d.cx), y1 = Math.max(d.y, d.cy); g.strokeStyle = '#d00'; g.lineWidth = 1.5; if (CS.tool === 'ellipse') { g.beginPath(); g.ellipse((x0 + x1) / 2, (y0 + y1) / 2, Math.max(1, (x1 - x0) / 2), Math.max(1, (y1 - y0) / 2), 0, 0, 7); g.stroke(); } else g.strokeRect(x0, y0, x1 - x0, y1 - y0); }
        g.restore(); };
    const closePoly = () => { if (CS.pts.length >= 3) addShape({ k: 'p', pts: CS.pts.map(p => [Math.round(p[0]), Math.round(p[1])]) }); CS.pts = []; renderAll(); };
    const hitTest = p => { for (let i = regs.length - 1; i >= 0; i--) if (NRColor.inside(regs[i], p.x, p.y)) return i; return -1; };
    cv.onpointerdown = e => { cv.focus(); cv.setPointerCapture(e.pointerId); const p = pos(e); CS.cur = p;
        if (CS.tool === 'select') { const r = regs[CS.sel]; if (r) { if (r.k === 'p') { const v = r.pts.findIndex(q => Math.hypot(q[0] - p.x, q[1] - p.y) < 6); if (v >= 0) { push(); CS.drag = { kind: 'vert', v }; return; } } else { const b = bb(r); if (Math.hypot(b[2] - p.x, b[3] - p.y) < 7) { push(); CS.drag = { kind: 'size' }; return; } } } const h = hitTest(p); CS.sel = h; if (h >= 0) { push(); CS.drag = { kind: 'move', x: p.x, y: p.y }; } renderAll(); return; }
        if (CS.tool === 'poly') { if (CS.pts.length >= 3 && Math.hypot(CS.pts[0][0] - p.x, CS.pts[0][1] - p.y) < 6) { closePoly(); return; } CS.pts.push([p.x, p.y]); paint(); return; }
        if (CS.tool === 'free') { CS.pts = [[p.x, p.y]]; CS.drag = { kind: 'free' }; return; }
        CS.drag = { kind: 'new', x: p.x, y: p.y, cx: p.x, cy: p.y }; };
    cv.onpointermove = e => { const p = pos(e); CS.cur = p; const d = CS.drag; if (!d) { if (CS.tool === 'poly' && CS.pts.length) paint(); return; }
        if (d.kind === 'new') { d.cx = p.x; d.cy = p.y; } else if (d.kind === 'free') { const l = CS.pts[CS.pts.length - 1]; if (Math.hypot(l[0] - p.x, l[1] - p.y) > 5) CS.pts.push([p.x, p.y]); }
        else if (d.kind === 'move') { const r = regs[CS.sel], dx = p.x - d.x, dy = p.y - d.y; if (r) { if (r.k === 'e') { r.cx += dx; r.cy += dy; } else if (r.k === 'r') { r.x += dx; r.y += dy; } else r.pts.forEach(q => { q[0] += dx; q[1] += dy; }); } d.x = p.x; d.y = p.y; }
        else if (d.kind === 'vert') { const r = regs[CS.sel]; if (r) { r.pts[d.v][0] = p.x; r.pts[d.v][1] = p.y; } }
        else if (d.kind === 'size') { const r = regs[CS.sel]; if (r) { if (r.k === 'e') { r.rx = Math.max(2, Math.abs(p.x - r.cx)); r.ry = Math.max(2, Math.abs(p.y - r.cy)); } else { r.w = Math.max(4, p.x - r.x); r.h = Math.max(4, p.y - r.y); } } }
        paint(); };
    cv.onpointerup = e => { const d = CS.drag; CS.drag = null; if (!d) return; const p = pos(e);
        if (d.kind === 'new') { const x0 = Math.min(d.x, p.x), y0 = Math.min(d.y, p.y), x1 = Math.max(d.x, p.x), y1 = Math.max(d.y, p.y); if (x1 - x0 >= 6 && y1 - y0 >= 6) { addShape(CS.tool === 'ellipse' ? { k: 'e', cx: (x0 + x1) / 2, cy: (y0 + y1) / 2, rx: (x1 - x0) / 2, ry: (y1 - y0) / 2, rot: 0 } : { k: 'r', x: x0, y: y0, w: x1 - x0, h: y1 - y0, r: 6 }); } renderAll(); }
        else if (d.kind === 'free') { const pts = CS.pts; CS.pts = []; if (pts.length >= 4) addShape({ k: 'p', pts: pts.map(q => [Math.round(q[0]), Math.round(q[1])]) }); renderAll(); }
        else { changed(); renderAll(); } };
    cv.ondblclick = () => { if (CS.tool === 'poly') closePoly(); };
    cv.onkeydown = e => { const r = regs[CS.sel]; if (e.key === 'Enter' && CS.tool === 'poly') closePoly(); else if (e.key === 'Escape') { CS.pts = []; paint(); } else if ((e.key === 'Delete' || e.key === 'Backspace') && r) { push(); regs.splice(CS.sel, 1); CS.sel = -1; changed(); renderAll(); } else if (r && e.key.startsWith('Arrow')) { e.preventDefault(); push(); const dx = e.key === 'ArrowLeft' ? -2 : e.key === 'ArrowRight' ? 2 : 0, dy = e.key === 'ArrowUp' ? -2 : e.key === 'ArrowDown' ? 2 : 0; if (r.k === 'e') { r.cx += dx; r.cy += dy; } else if (r.k === 'r') { r.x += dx; r.y += dy; } else r.pts.forEach(q => { q[0] += dx; q[1] += dy; }); changed(); paint(); } };
    right.append(cv); paint();
    right.append(el('p', { class: 'hint' }, CS.tool === 'poly' ? 'Click points. Click the first point, double-click or press Enter to close the shape. Esc cancels.' : CS.tool === 'free' ? 'Draw a closed outline with the mouse, touch or pen.' : CS.tool === 'select' ? 'Click a shape to select it. Drag to move. Drag the blue corner (or a polygon dot) to resize. Delete removes, arrow keys nudge.' : 'Drag out the shape. Mirror draws the other side too.'));
    /* shape actions */
    const r = regs[CS.sel], act = (n, f) => el('button', { class: 'alt', onclick: () => { if (!regs[CS.sel]) return; push(); f(regs[CS.sel]); changed(); renderAll(); } }, n);
    right.append(el('div', { class: 'row wrap' }, el('b', {}, r ? 'Selected shape ' + (CS.sel + 1) + '/' + regs.length : 'No shape selected'),
        act('⬆ Forward', () => { if (CS.sel < regs.length - 1) { [regs[CS.sel], regs[CS.sel + 1]] = [regs[CS.sel + 1], regs[CS.sel]]; CS.sel++; } }), act('⬇ Back', () => { if (CS.sel > 0) { [regs[CS.sel], regs[CS.sel - 1]] = [regs[CS.sel - 1], regs[CS.sel]]; CS.sel--; } }),
        act('⧉ Duplicate', s => { const c = JSON.parse(JSON.stringify(s)); if (c.k === 'e') { c.cx += 8; c.cy += 8; } else if (c.k === 'r') { c.x += 8; c.y += 8; } else c.pts.forEach(q => { q[0] += 8; q[1] += 8; }); regs.push(c); CS.sel = regs.length - 1; }),
        act('⇋ Flip', s => { const b = bb(s), cx = (b[0] + b[2]) / 2; if (s.k === 'e') { s.cx = 2 * cx - s.cx; s.rot = -s.rot; } else if (s.k === 'r') { /* symmetric */ } else s.pts = s.pts.map(q => [2 * cx - q[0], q[1]]).reverse(); }),
        act('⟳ Rotate 15°', s => { const b = bb(s), cx = (b[0] + b[2]) / 2, cy = (b[1] + b[3]) / 2, a = Math.PI / 12; if (s.k === 'e') s.rot = (s.rot || 0) + a; else if (s.k === 'p') s.pts = s.pts.map(q => { const dx = q[0] - cx, dy = q[1] - cy; return [Math.round(cx + dx * Math.cos(a) - dy * Math.sin(a)), Math.round(cy + dx * Math.sin(a) + dy * Math.cos(a))]; }); }),
        act('🗑 Delete', () => { regs.splice(CS.sel, 1); CS.sel = -1; })));
    right.append(el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: () => colorPlay(pg) }, '▶ Try this page'), el('button', { class: 'go', onclick: () => colorPlay(null) }, '▶ Play all my pages'),
        el('button', { class: 'alt', onclick: () => { if (pages.length > 1) { pages.splice(CS.page, 1); CS.page = Math.max(0, CS.page - 1); CS.sel = -1; changed(); renderAll(); } else { pages.length = 0; CS.sel = -1; changed(); renderAll(); } } }, '🗑 Delete page'),
        el('button', { class: 'mini alt', onclick: () => { if (CS.page > 0) { [pages[CS.page - 1], pages[CS.page]] = [pages[CS.page], pages[CS.page - 1]]; CS.page--; changed(); renderAll(); } } }, '↑ Page up'), el('button', { class: 'mini alt', onclick: () => { if (CS.page < pages.length - 1) { [pages[CS.page + 1], pages[CS.page]] = [pages[CS.page], pages[CS.page + 1]]; CS.page++; changed(); renderAll(); } } }, '↓ Page down')));
    /* ---- notebook: pictures the player saved with G while playing ---- */
    const nb = P.coloring.notebook || [], nbBox = el('div', { class: 'row wrap' });
    const nbThumb = (e2, w) => { const cv = el('canvas', { width: w, height: Math.round(w * CPH / CPW), style: 'background:#fff;border-radius:6px;display:block' }), gg = cv.getContext('2d'); try { const src = pages[e2.page] || NRColor.pageAt(e2.page, 1), en = NRArcade.create('coloring', { custom: [NRColor.cleanPage(src)], onlyCustom: true }, { seed: 1 }); en.s.fills = JSON.parse(JSON.stringify(e2.fills || {})); en.s.strokes = JSON.parse(JSON.stringify(e2.strokes || [])); en.s.stamps = JSON.parse(JSON.stringify(e2.stamps || [])); gg.save(); gg.scale(w / CPW, w / CPW); en.snapshot(gg, 1); gg.restore(); } catch (x) { } return cv; };
    nb.forEach((e2, i) => nbBox.append(el('div', { class: 'it', style: 'display:block;border-left-color:#555' }, nbThumb(e2, 110), el('small', {}, (e2.name || 'Page') + (e2.when ? ' · ' + new Date(e2.when).toLocaleDateString() : '')), el('br'), el('button', { class: 'mini alt', onclick: () => { P.coloring.notebook.splice(i, 1); changed(); renderAll(); } }, '🗑 Remove'))));
    right.append(el('h4', {}, '📓 Notebook — pictures saved in the game'), el('p', { class: 'hint' }, 'While playing, G saves the coloured picture into the notebook and L loads it back. Saved pictures live in the project, so they are still here next time.'), nbBox, nb.length ? el('div', { class: 'row wrap' }, el('button', { class: 'mini alt', onclick: () => download('notebook.json', JSON.stringify(P.coloring.notebook, null, 1), 'application/json') }, '⬇ Export notebook'), el('button', { class: 'mini alt', onclick: () => { P.coloring.notebook = []; changed(); renderAll(); } }, '🗑 Clear notebook')) : el('p', { class: 'hint' }, 'Nothing saved yet.'));
    if (!(P.arcade && P.arcade.mode === 'coloring') && !(P.timeline || []).some(s => s.mode === 'coloring')) right.append(el('p', { class: 'hint' }, 'To play these in your game: Arcade tab → pick "Coloring book", or add "Coloring book" to the Timeline. Your pages are attached automatically.'));
    main.append(box);
}
function colorPlay(only) {
    const pages = ((P.coloring && P.coloring.pages) || []).map(NRColor.cleanPage).filter(p => p.regions.length), use = only ? [NRColor.cleanPage(only)] : pages; if (!use.length) { notify('Draw at least one shape first.'); return; }
    if (typeof openGameShell !== 'function' || typeof NRPlayMenu === 'undefined') { notify('The game shell is not loaded. Rebuild the studio page.'); return; }
    return openGameShell({
        w: 320, h: 240,
        controls: ['Click / drag to colour', 'G save picture', 'L load picture', 'K / J sticker catalogue', '[ / ] resize', 'Esc pause'],
        hint: 'Your colouring book as the game draws it: pages, palette and brush. The notebook is saved back into this project when you close the window.',
        make: async (cv, keys) => {
            const G = NRArcade.create('coloring', { custom: use, onlyCustom: true, pages: use.length, notebook: ((P.coloring && P.coloring.notebook) || []).slice(0, 60) }, { seed: Date.now() & 0xffff });
            return {
                step: () => G.step(keys),
                draw: g => G.draw(g),
                stop: () => { P.coloring = P.coloring || { pages: [] }; P.coloring.notebook = (G.s.gallery || []).slice(0, 60); dirty = true; }
            };
        }
    });
}
