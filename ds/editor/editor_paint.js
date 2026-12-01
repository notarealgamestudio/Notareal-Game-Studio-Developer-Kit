/* ------------------------------------------------------------------ Paint Studio: pixel art that obeys the console it is for (kit/nrpaint.js)
   Sprites, tiles, backgrounds, textures/skins and props for any engine. The profile (colours, sizes, texture memory) is enforced while you draw
   and checked in plain words. Pictures are kept with the game (P.paint) and can be put into the shared asset library (sky, land, building, prop). */
const PNT = { id: null, hist: null, tool: 'pencil', color: 1, size: 1, shape: 'square', fill: 'area', mirror: 'none', zoom: 0, grid: true, filled: false, drag: null, snap: null, newKind: 'sprite', newProfile: '', over: null };
if (typeof NRPaint !== 'undefined') NRPaint.dataUrl = d => { const c = el('canvas'); c.width = d.w; c.height = d.h; const g = c.getContext('2d'); g.putImageData(new ImageData(NRPaint.toRGBA(d), d.w, d.h), 0, 0); return c.toDataURL('image/png'); };
const paintHex = c => '#' + c.map(v => Math.max(0, Math.min(255, v | 0)).toString(16).padStart(2, '0')).join('');
function paintCur() { const it = NRPaint.getItem(P, PNT.id); if (!it) return null; if (!PNT.hist || PNT.hist.itemId !== it.id) { PNT.hist = NRPaint.History(NRPaint.decode(it.doc)); PNT.hist.itemId = it.id; } return it; }
function paintSave() { const it = paintCur(); if (!it) return; NRPaint.saveItem(P, it, PNT.hist.doc); dirty = true; }
function paintDraw(cv, tilePrev) {
    const d = PNT.hist.doc, z = PNT.zoom || Math.max(2, Math.min(24, Math.floor(512 / Math.max(d.w, d.h)))), g = cv.getContext('2d'); cv.width = d.w * z; cv.height = d.h * z; cv.style.width = cv.width + 'px'; cv.style.height = cv.height + 'px';
    for (let y = 0; y < d.h; y++) for (let x = 0; x < d.w; x++) { g.fillStyle = ((x + y) & 1) ? '#3a3a44' : '#30303a'; g.fillRect(x * z, y * z, z, z); }
    const prof = NRPaint.profile(d.profile), src = PNT.over || d;
    for (let y = 0; y < d.h; y++) for (let x = 0; x < d.w; x++) { const i = src.px[y * d.w + x]; if (prof.transparent && i === 0) continue; const c = d.pal[i] || [255, 0, 255]; g.fillStyle = paintHex(c); g.fillRect(x * z, y * z, z, z); }
    if (PNT.grid && z >= 6) { g.strokeStyle = 'rgba(255,255,255,.12)'; g.lineWidth = 1; g.beginPath(); for (let x = 0; x <= d.w; x++) { g.moveTo(x * z + .5, 0); g.lineTo(x * z + .5, d.h * z); } for (let y = 0; y <= d.h; y++) { g.moveTo(0, y * z + .5); g.lineTo(d.w * z, y * z + .5); } g.stroke(); g.strokeStyle = 'rgba(255,200,80,.35)'; g.beginPath(); for (let x = 0; x <= d.w; x += 8) { g.moveTo(x * z + .5, 0); g.lineTo(x * z + .5, d.h * z); } for (let y = 0; y <= d.h; y += 8) { g.moveTo(0, y * z + .5); g.lineTo(d.w * z, y * z + .5); } g.stroke(); }
    if (tilePrev) { const s = Math.max(1, Math.floor(96 / Math.max(d.w, d.h))), tg = tilePrev.getContext('2d'); tilePrev.width = d.w * s * 3; tilePrev.height = d.h * s * 3; const rgba = NRPaint.toRGBA(d, [90, 90, 100]), tmp = el('canvas'); tmp.width = d.w; tmp.height = d.h; tmp.getContext('2d').putImageData(new ImageData(rgba, d.w, d.h), 0, 0); tg.imageSmoothingEnabled = false; for (let a = 0; a < 3; a++) for (let b = 0; b < 3; b++) tg.drawImage(tmp, a * d.w * s, b * d.h * s, d.w * s, d.h * s); }
}
function paintTab(main) {
    NRPaint.items(P); if (!PNT.id || !NRPaint.getItem(P, PNT.id)) PNT.id = (NRPaint.items(P)[0] || {}).id || null; const it = paintCur(), box = el('div', { class: 'pane', id: 'paintPane' });
    const con = NRPaint.forConsole(P && P.console), curProf = it ? NRPaint.profile(it.profile) : NRPaint.profile(PNT.newProfile || con);
    box.append(el('h2', {}, '🖌 Paint studio'), el('p', { class: 'hint' }, 'Draw sprites, tiles, backgrounds, 3D textures and skins for the console this game is for. The rules of that console (colours, sizes, texture memory) are applied while you draw. Pictures are saved with the game; "Use in game" puts one into the asset library the engines read.'));
    /* new picture */
    const kindSel = el('select', { 'data-paint-kind': '1', onchange: e => { PNT.newKind = e.target.value; renderAll(); } }, ...NRPaint.KINDS.map(k => { const o = el('option', { value: k.id }, k.name); if (k.id === PNT.newKind) o.selected = true; return o; }));
    const profSel = el('select', { 'data-paint-profile': '1', onchange: e => { PNT.newProfile = e.target.value; renderAll(); } }, ...NRPaint.PROFILES.map(p => { const o = el('option', { value: p.id }, p.name); if (p.id === (PNT.newProfile || con)) o.selected = true; return o; }));
    const sz = NRPaint.sizeFor(PNT.newProfile || con, PNT.newKind), wIn = el('input', { type: 'number', value: sz[0], min: 1, style: 'width:60px', 'data-paint-w': '1' }), hIn = el('input', { type: 'number', value: sz[1], min: 1, style: 'width:60px', 'data-paint-h': '1' }), nm = el('input', { placeholder: 'name', style: 'width:130px', 'data-paint-name': '1' });
    box.append(el('div', { class: 'row wrap' }, el('b', {}, 'New: '), kindSel, profSel, wIn, '×', hIn, nm, el('button', { class: 'go', 'data-paint-new': '1', onclick: () => { const d = NRPaint.create(+wIn.value, +hIn.value, PNT.newProfile || con), item = NRPaint.addItem(P, nm.value, PNT.newKind, d); PNT.id = item.id; PNT.hist = null; PNT.color = 1; dirty = true; renderAll(); } }, '+ New picture')));
    const items = NRPaint.items(P);
    box.append(el('div', { class: 'row wrap' }, el('b', {}, 'Pictures: '), ...items.map(i => el('button', { class: i.id === PNT.id ? 'go' : 'alt', onclick: () => { PNT.id = i.id; PNT.hist = null; renderAll(); } }, i.name + ' (' + i.w + '×' + i.h + ')')), items.length ? '' : el('span', { class: 'hint' }, 'None yet. Make one above, or import a PNG below.')));
    const file = el('input', { type: 'file', accept: 'image/*', style: 'display:none', onchange: async e => { const f = e.target.files[0]; if (!f) return; const prof = NRPaint.profile(PNT.newProfile || con), url = URL.createObjectURL(f), im = await new Promise((res, rej) => { const i = new Image(); i.onload = () => res(i); i.onerror = rej; i.src = url; }); URL.revokeObjectURL(url);
        const s = Math.min(1, prof.maxW / im.width, prof.maxH / im.height, 256 / Math.max(im.width, im.height)); let w = Math.max(1, Math.round(im.width * s)), h = Math.max(1, Math.round(im.height * s)); if (prof.mult > 1) { w = Math.max(prof.mult, Math.round(w / prof.mult) * prof.mult); h = Math.max(prof.mult, Math.round(h / prof.mult) * prof.mult); }
        if (prof.pow2) { const p2 = v => 1 << Math.round(Math.log2(Math.max(1, v))); w = p2(w); h = p2(h); } const c = el('canvas'); c.width = w; c.height = h; const g = c.getContext('2d'); g.imageSmoothingEnabled = false; g.drawImage(im, 0, 0, w, h);
        const d = NRPaint.fromRGBA(g.getImageData(0, 0, w, h).data, w, h, prof.id, { dither: false }), item = NRPaint.addItem(P, f.name.replace(/\.[^.]+$/, ''), PNT.newKind, d); PNT.id = item.id; PNT.hist = null; dirty = true; renderAll(); } });
    box.append(el('div', { class: 'row wrap' }, file, el('button', { class: 'alt', onclick: () => file.click() }, '⬆ Import a PNG (cut to this console’s colours)')));
    box.append(tileBrowserPanel());
    if (!it) { main.append(box); return; }
    const H = PNT.hist, d = H.doc, prof = NRPaint.profile(d.profile);
    /* tools */
    const tools = [['pencil', '✏ Pencil'], ['eraser', '🧽 Eraser'], ['line', '╱ Line'], ['rect', '▭ Rectangle'], ['ellipse', '◯ Ellipse'], ['fill', '🪣 Bucket'], ['pick', '💧 Pick colour']];
    box.append(el('div', { class: 'row wrap' }, ...tools.map(([k, n]) => el('button', { class: PNT.tool === k ? 'go' : 'alt', 'data-paint-tool': k, onclick: () => { PNT.tool = k; renderAll(); } }, n)),
        el('label', {}, 'Brush ', el('select', { onchange: e => { PNT.size = +e.target.value; } }, ...[1, 2, 3, 4].map(v => { const o = el('option', { value: v }, v + ' px'); if (v === PNT.size) o.selected = true; return o; }))),
        el('label', {}, 'Bucket ', el('select', { onchange: e => { PNT.fill = e.target.value; } }, ...[['area', 'connected area'], ['index', 'this colour everywhere']].map(([v, n]) => { const o = el('option', { value: v }, n); if (v === PNT.fill) o.selected = true; return o; }))),
        el('label', {}, 'Mirror ', el('select', { onchange: e => { PNT.mirror = e.target.value; } }, ...[['none', 'off'], ['h', 'left-right'], ['v', 'up-down'], ['both', 'both']].map(([v, n]) => { const o = el('option', { value: v }, n); if (v === PNT.mirror) o.selected = true; return o; }))),
        el('label', {}, el('input', { type: 'checkbox', checked: PNT.filled, onchange: e => { PNT.filled = e.target.checked; } }), ' Filled shapes'), el('label', {}, el('input', { type: 'checkbox', checked: PNT.grid, onchange: e => { PNT.grid = e.target.checked; paintDraw(cv, tp); } }), ' Grid'),
        el('label', {}, 'Zoom ', el('select', { onchange: e => { PNT.zoom = +e.target.value; paintDraw(cv, tp); } }, ...[[0, 'auto'], [4, '4x'], [8, '8x'], [12, '12x'], [16, '16x'], [24, '24x']].map(([v, n]) => { const o = el('option', { value: v }, n); if (v === PNT.zoom) o.selected = true; return o; })))));
    const cv = el('canvas', { 'data-paint-canvas': '1', style: 'image-rendering:pixelated;border:1px solid #555;border-radius:4px;touch-action:none;cursor:crosshair;max-width:100%' }), tp = el('canvas', { style: 'image-rendering:pixelated;border:1px solid #444;border-radius:4px;background:#222' });
    const at = e => { const r = cv.getBoundingClientRect(), z = cv.width / d.w; return [Math.floor((e.clientX - r.left) / r.width * cv.width / z), Math.floor((e.clientY - r.top) / r.height * cv.height / z)]; };
    const stroke = (x, y, idx) => { if (PNT.mirror !== 'none') NRPaint.ops.mirrorDraw(d, x, y, idx, PNT.mirror, PNT.size); else NRPaint.ops.brush(d, x, y, idx, PNT.size, 'square'); };
    const shapeTo = (x0, y0, x1, y1) => { const c0 = PNT.color; const rx = Math.min(x0, x1), ry = Math.min(y0, y1), w = Math.abs(x1 - x0) + 1, h = Math.abs(y1 - y0) + 1; if (PNT.tool === 'line') NRPaint.ops.line(d, x0, y0, x1, y1, c0, PNT.size); else if (PNT.tool === 'rect') NRPaint.ops.rect(d, rx, ry, w, h, c0, PNT.filled); else NRPaint.ops.ellipse(d, rx, ry, w, h, c0, PNT.filled); };
    cv.onpointerdown = e => {
        const [x, y] = at(e); cv.setPointerCapture && cv.setPointerCapture(e.pointerId);
        if (PNT.tool === 'pick') { if (x >= 0 && y >= 0 && x < d.w && y < d.h) { PNT.color = d.px[y * d.w + x]; renderAll(); } return; }
        H.begin();
        if (PNT.tool === 'fill') { NRPaint.ops.fill(d, x, y, PNT.color, PNT.fill); H.commit(); paintSave(); paintDraw(cv, tp); paintInfo(); return; }
        if (PNT.tool === 'pencil' || PNT.tool === 'eraser') { PNT.drag = { x, y }; stroke(x, y, PNT.tool === 'eraser' ? 0 : PNT.color); }
        else { PNT.drag = { x, y, x0: x, y0: y }; PNT.snapPx = Uint8Array.from(d.px); }
        paintDraw(cv, tp);
    };
    cv.onpointermove = e => { if (!PNT.drag) return; const [x, y] = at(e);
        if (PNT.tool === 'pencil' || PNT.tool === 'eraser') { const idx = PNT.tool === 'eraser' ? 0 : PNT.color, p = PNT.drag; if (PNT.mirror === 'none') NRPaint.ops.line(d, p.x, p.y, x, y, idx, PNT.size); else stroke(x, y, idx); PNT.drag = { x, y }; }
        else { d.px.set(PNT.snapPx); shapeTo(PNT.drag.x0, PNT.drag.y0, x, y); }
        paintDraw(cv, tp); };
    cv.onpointerup = () => { if (!PNT.drag) return; PNT.drag = null; H.commit(); paintSave(); paintDraw(cv, tp); paintInfo(); };
    const info = el('div', { class: 'labdb', id: 'paintInfo' });
    function paintInfo() { const ch = NRPaint.check(d); info.innerHTML = ''; info.append(el('b', { style: 'color:' + (ch.ok ? '#7bd88f' : '#ff9a6b') }, ch.ok ? '✔ Fits ' + prof.name : '⚠ Does not fit ' + prof.name + ' yet'), ...ch.problems.map(p => el('div', { style: 'color:#ff9a6b' }, '• ' + p)), ...ch.notes.map(n => el('div', { class: 'hint' }, n))); }
    /* palette */
    const pal = el('div', { class: 'row wrap', style: 'gap:3px' });
    d.pal.forEach((c, i) => pal.append(el('div', { 'data-paint-swatch': i, title: (i === 0 && prof.transparent ? 'see-through' : 'colour ' + i) + ' ' + paintHex(c), style: 'width:26px;height:26px;border:2px solid ' + (i === PNT.color ? '#fff' : '#444') + ';border-radius:4px;cursor:pointer;background:' + (i === 0 && prof.transparent ? 'repeating-conic-gradient(#555 0 25%,#333 0 50%) 0 0/8px 8px' : paintHex(c)), onclick: () => { PNT.color = i; renderAll(); } })));
    const cc = el('input', { type: 'color', 'data-paint-color': '1', value: paintHex(d.pal[PNT.color] || [0, 0, 0]), onchange: e => { H.apply(x => NRPaint.ops.setColor(x, PNT.color, [1, 3, 5].map(k => parseInt(e.target.value.slice(k, k + 2), 16)))); paintSave(); renderAll(); } });
    const swapSel = el('select', {}, el('option', { value: '' }, 'swap with…'), ...d.pal.map((c, i) => i === PNT.color ? '' : el('option', { value: i }, 'colour ' + i)));
    swapSel.onchange = () => { if (swapSel.value === '') return; H.apply(x => NRPaint.ops.swap(x, PNT.color, +swapSel.value)); paintSave(); renderAll(); };
    box.append(el('div', { class: 'row wrap' }, el('b', {}, 'Palette (' + d.pal.length + '/' + prof.colors + '): '), pal), el('div', { class: 'row wrap' }, 'Colour ' + PNT.color + ': ', cc,
        el('button', { class: 'alt', onclick: () => { H.begin(); const n = NRPaint.ops.addColor(d, [200, 200, 200]); if (n < 0) { H.pending = null; notify('This console allows ' + prof.colors + ' colours in a palette.'); return; } H.commit(); PNT.color = n; paintSave(); renderAll(); } }, '+ Add colour'),
        el('button', { class: 'alt', title: 'Adds lighter and darker versions of this colour for shading', onclick: () => { H.begin(); NRPaint.ops.ramp(d, PNT.color, 2); H.commit(); paintSave(); renderAll(); } }, '🌗 Make shades'), swapSel,
        el('button', { class: 'alt', title: 'Every pixel of the colour chosen in "swap with" becomes this colour', onclick: () => { const to = PNT.color; if (swapSel.value === '') { notify('Choose a colour in "swap with…" first.'); return; } H.apply(x => NRPaint.ops.replace(x, +swapSel.value, to)); paintSave(); renderAll(); } }, 'Replace it with this')));
    /* transform */
    const T = (label, fn, title) => el('button', { class: 'alt', title, onclick: () => { H.apply(fn); paintSave(); renderAll(); } }, label);
    box.append(el('div', { class: 'row wrap' }, T('⇆ Flip', x => NRPaint.ops.flipH(x)), T('⇅ Flip up/down', x => NRPaint.ops.flipV(x)), T('⟳ Rotate', x => NRPaint.ops.rotate(x, 1)), T('← Shift', x => NRPaint.ops.shift(x, -1, 0), 'Wraps round, so tiles stay seamless'), T('→ Shift', x => NRPaint.ops.shift(x, 1, 0)), T('↑ Shift', x => NRPaint.ops.shift(x, 0, -1)), T('↓ Shift', x => NRPaint.ops.shift(x, 0, 1)),
        T('Clear', x => NRPaint.ops.clear(x, 0)), el('button', { class: 'alt', 'data-paint-undo': '1', onclick: () => { if (H.undoStep()) { paintSave(); renderAll(); } } }, '↶ Undo'), el('button', { class: 'alt', 'data-paint-redo': '1', onclick: () => { if (H.redoStep()) { paintSave(); renderAll(); } } }, '↷ Redo'),
        el('label', {}, 'Size ', el('input', { type: 'number', value: d.w, min: 1, style: 'width:56px', id: 'paintW' }), '×', el('input', { type: 'number', value: d.h, min: 1, style: 'width:56px', id: 'paintH' })), el('button', { class: 'alt', onclick: () => { H.apply(x => NRPaint.ops.resize(x, +document.getElementById('paintW').value, +document.getElementById('paintH').value)); paintSave(); renderAll(); } }, 'Resize')));
    box.append(el('div', { class: 'row', style: 'align-items:flex-start;gap:14px;flex-wrap:wrap' }, cv, el('div', {}, el('div', { class: 'hint' }, 'Tiled 3×3 (is it seamless?)'), tp, info)));
    /* what to do with it */
    const use = cat => el('button', { class: 'go', 'data-paint-use': cat, onclick: () => { paintSave(); NRPaint.useAsAsset(P, it, cat); dirty = true; notify('"' + it.name + '" is now in the asset library as ' + cat + ' and chosen for this game.'); } }, 'Use as ' + cat);
    const nm2 = el('input', { value: it.name, style: 'width:160px', onchange: e => { it.name = e.target.value.slice(0, 40) || it.name; dirty = true; renderAll(); } });
    box.append(el('div', { class: 'row wrap' }, el('b', {}, 'Use in game: '), use('sky'), use('land'), use('building'), use('prop'), el('span', { class: 'hint' }, 'The 3D engines write ground, skyline and walls into the ROM; 2D engines use the skyline as the backdrop.')),
        el('div', { class: 'row wrap' }, 'Name ', nm2, el('button', { class: 'alt', onclick: async () => { const c = el('canvas'); c.width = d.w; c.height = d.h; c.getContext('2d').putImageData(new ImageData(NRPaint.toRGBA(d), d.w, d.h), 0, 0); const blob = await new Promise(r => c.toBlob(r, 'image/png')); await download(it.name.replace(/\W+/g, '_') + '.png', blob, 'image/png'); } }, '⬇ PNG'),
            el('button', { class: 'alt', title: 'The console’s own tile bytes and RGB555 palette, for ROM data', onclick: async () => { const nat = NRPaint.native(d), pb = NRPaint.paletteRGB555(d), base = it.name.replace(/\W+/g, '_'); await download(base + '_tiles.bin', nat, 'application/octet-stream'); await download(base + '_palette.bin', pb, 'application/octet-stream'); } }, '⬇ Console tile data + palette'),
            el('button', { class: 'alt', onclick: () => { const c = NRPaint.encode(d), n = NRPaint.addItem(P, it.name + ' copy', it.kind, NRPaint.decode(c)); PNT.id = n.id; PNT.hist = null; dirty = true; renderAll(); } }, 'Duplicate'),
            el('button', { class: 'alt', onclick: () => { const l = NRPaint.items(P), k = l.indexOf(it); if (k >= 0 && confirm('Delete "' + it.name + '"?')) { l.splice(k, 1); PNT.id = null; PNT.hist = null; dirty = true; renderAll(); } } }, 'Delete')),
        el('p', { class: 'hint' }, 'Rules for ' + prof.name + ': ' + prof.note));
    main.append(box); paintDraw(cv, tp); paintInfo();
}
document.addEventListener('keydown', e => { if (typeof tab === 'undefined' || tab !== 'paint' || !PNT.hist || /input|select|textarea/i.test((e.target || {}).tagName || '')) return; if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'z') { e.preventDefault(); if (e.shiftKey ? PNT.hist.redoStep() : PNT.hist.undoStep()) { paintSave(); renderAll(); } } else if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'y') { e.preventDefault(); if (PNT.hist.redoStep()) { paintSave(); renderAll(); } } });

/* ROM tile browser: open a ROM or any file, pick an offset and a tile format, see the art, send it to the Paint studio. */
const TBR = { bytes: null, name: '', off: 0, fmt: '4bpp-snes', tw: 16, th: 16, zoom: 3 };
function tileBrowserPanel() {
    const det = el('details', { class: 'pane', 'data-tbr': '1' }), TB = NRTileBrowse;
    det.append(el('summary', {}, '🔎 ROM tile browser (find where a game keeps its art)'));
    const cv = el('canvas', { 'data-tbr-canvas': '1', style: 'image-rendering:pixelated;background:#111;max-width:100%' }), info = el('div', { class: 'hint', 'data-tbr-info': '1' });
    const draw = () => {
        if (!TBR.bytes) { cv.width = 8; cv.height = 8; info.textContent = 'Open a ROM or data file to start.'; return; }
        TBR.off = Math.max(0, Math.min(TBR.bytes.length - 1, TBR.off | 0)); const d = TB.decode(TBR.bytes, TBR.off, TBR.fmt, TBR.tw, TBR.th); cv.width = d.w; cv.height = d.h; cv.style.width = d.w * TBR.zoom + 'px';
        const g = cv.getContext('2d'), im = g.createImageData(d.w, d.h); for (let i = 0; i < d.px.length; i++) { const c = d.pal[d.px[i]] || [0, 0, 0]; im.data[i * 4] = c[0]; im.data[i * 4 + 1] = c[1]; im.data[i * 4 + 2] = c[2]; im.data[i * 4 + 3] = 255; } g.putImageData(im, 0, 0);
        info.textContent = TBR.name + ' - offset 0x' + TBR.off.toString(16).toUpperCase() + ' of 0x' + TBR.bytes.length.toString(16).toUpperCase() + ' - ' + TB.fmt(TBR.fmt).name + ' - ' + d.bytes + ' bytes shown';
        offIn.value = TBR.off;
    };
    const offIn = el('input', { type: 'number', value: 0, min: 0, style: 'width:110px', 'data-tbr-offset': '1', onchange: e => { TBR.off = +e.target.value || 0; draw(); } });
    const step = n => () => { TBR.off += n * TB.bytesPer(TBR.fmt); draw(); };
    const file = el('input', { type: 'file', style: 'display:none', onchange: async e => { const f = e.target.files[0]; if (!f) return; TBR.bytes = new Uint8Array(await f.arrayBuffer()); TBR.name = f.name; TBR.off = 0; draw(); } });
    const fmtSel = el('select', { 'data-tbr-format': '1', onchange: e => { TBR.fmt = e.target.value; draw(); } }, ...TB.FORMATS.map(f => { const o = el('option', { value: f.id }, f.name); if (f.id === TBR.fmt) o.selected = true; return o; }));
    const dimIn = (k, label) => el('label', {}, label + ' ', el('input', { type: 'number', value: TBR[k], min: 1, max: 64, style: 'width:56px', onchange: e => { TBR[k] = Math.max(1, Math.min(64, +e.target.value || 16)); draw(); } }));
    const scanOut = el('div', { class: 'row wrap' });
    det.append(el('div', { class: 'row wrap' }, file, el('button', { class: 'alt', 'data-tbr-open': '1', onclick: () => file.click() }, '⬆ Open ROM / file'), fmtSel, el('label', {}, 'Offset ', offIn), dimIn('tw', 'Tiles wide'), dimIn('th', 'high')),
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: step(-TBR.tw * TBR.th) }, '◀ page'), el('button', { class: 'alt', onclick: step(-TBR.tw) }, '▲ row'), el('button', { class: 'alt', onclick: step(TBR.tw) }, '▼ row'), el('button', { class: 'alt', onclick: step(TBR.tw * TBR.th) }, 'page ▶'),
            el('button', { class: 'alt', 'data-tbr-scan': '1', onclick: () => { if (!TBR.bytes) return; scanOut.innerHTML = ''; TB.scan(TBR.bytes, TBR.fmt, 0, 8).forEach(r => scanOut.append(el('button', { class: 'alt', onclick: () => { TBR.off = r.offset; draw(); } }, '0x' + r.offset.toString(16)))); } }, '✨ Find likely art'),
            el('button', { class: 'go', 'data-tbr-send': '1', onclick: () => { if (!TBR.bytes) return; const prof = NRPaint.forConsole(P && P.console), d = TB.decode(TBR.bytes, TBR.off, TBR.fmt, TBR.tw, TBR.th), it = TB.toPaint(NRPaint, P, 'ROM 0x' + TBR.off.toString(16), d, prof, 'tile'); PNT.id = it.id; PNT.hist = null; dirty = true; renderAll(); } }, '🖌 Send to Paint studio')),
        scanOut, cv, info);
    NRTileBrowse.source = () => TBR.bytes ? { bytes: TBR.bytes, name: TBR.name } : null;
    draw(); return det;
}
