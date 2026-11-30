/* ------------------------------------------------------------------ Moonlight Holler (Game Boy Color): the studio's first game as a template.
   The finished ROM is the engine. This tab edits its dialogue (every sign, neighbor and tip), its 8x8 tiles and its CGB palette,
   then exports a new ROM with your words and art in it. Pages are 3 lines of 18 characters. */
const MH_ART_BANKS = [
    { id: 'font', n: 'Font, icons & small sprites', base: 0x270 },
    { id: 'title6', n: 'Title screen art (bank 6)', base: 0x18000 },
    { id: 'title16', n: 'Title screen art (bank 16)', base: 0x40000 },
    { id: 'map19', n: 'World / map tiles (bank 19)', base: 0x4c000 }
];
let MH_ROM = null;
async function mhRom() { if (!MH_ROM) MH_ROM = await gunzipB64(ROMS.gb_moonlight); return MH_ROM; }
function mhPalettes(rom) {
    const out = [];
    for (let p = 0; p < 8; p++) { const row = []; for (let c = 0; c < 4; c++) { const o = 0x224 + p * 8 + c * 2, v = rom[o] | (rom[o + 1] << 8); row.push([(v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3]); } out.push(row); }
    return out;
}
const mhHex = c => '#' + c.map(v => Math.max(0, Math.min(255, v | 0)).toString(16).padStart(2, '0')).join('');
const mhRgb = h => [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16));
function mhPixels(rom, bank, index, S) {
    const off = bank.base + index * 16;
    if (S.art.tiles && S.art.tiles[off]) return S.art.tiles[off].slice();
    const out = [];
    for (let r = 0; r < 8; r++) { const lo = rom[off + r * 2], hi = rom[off + r * 2 + 1]; for (let x = 0; x < 8; x++) out.push(((lo >> (7 - x)) & 1) | (((hi >> (7 - x)) & 1) << 1)); }
    return out;
}
function mhgbArt(mount) {
    const S = P ? (P.mh = P.mh || {}) : (window._mh = window._mh || {}); S.art = S.art || { tiles: {}, bank: 'font' };
    const wrap = el('div', { class: 'pane', style: 'margin-top:8px' }), head = el('h3', {}, '🎨 Graphics: tiles & CGB colours');
    wrap.append(head, el('p', { class: 'hint' }, 'These are the real 8×8 2bpp tiles and the 8×4 CGB palette table inside the ROM, not a mock-up. Pick a bank, click a tile, paint its pixels and export: the exporter patches those exact bytes. Bank 0 holds the font, icons and small sprites; banks 6 and 16 contain the title art; bank 19 holds the map/world tiles. Editing a bank changes every screen that uses those tiles, so back up the ROM if you are experimenting.'));
    mount.append(wrap);
    mhRom().then(rom => {
        const pal = S.art.palettes || mhPalettes(rom);
        const currentPal = () => S.art.palettes || pal;
        let bank = MH_ART_BANKS.find(b => b.id === S.art.bank) || MH_ART_BANKS[0];
        let cur = Math.max(0, Math.min(255, S.art.cur | 0)), ink = 3;
        const bankSel = el('select', { onchange: e => { S.art.bank = e.target.value; S.art.cur = 0; cur = 0; bank = MH_ART_BANKS.find(b => b.id === S.art.bank) || MH_ART_BANKS[0]; paintAll(); } }, ...MH_ART_BANKS.map(b => el('option', { value: b.id, selected: b.id === bank.id }, b.n)));
        const count = el('span', { class: 'hint' });
        const atlas = el('canvas', { width: 384, height: 384, style: 'display:block;background:#111;border:1px solid #333;image-rendering:pixelated;max-width:100%' });
        const tile = el('canvas', { width: 224, height: 224, style: 'display:block;background:#111;border:1px solid #333;image-rendering:pixelated' });
        const info = el('p', { class: 'hint' });
        const swatches = el('div', { class: 'row wrap' });
        const drawAtlas = () => {
            const g = atlas.getContext('2d'); g.fillStyle = '#181822'; g.fillRect(0, 0, 384, 384);
            for (let i = 0; i < 256; i++) {
                const px = mhPixels(rom, bank, i, S), x0 = (i % 16) * 24, y0 = Math.floor(i / 16) * 24;
                for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) { const c = currentPal()[0][px[y * 8 + x]]; g.fillStyle = mhHex(c); g.fillRect(x0 + x * 3, y0 + y * 3, 3, 3); }
                if (i === cur) { g.strokeStyle = '#ffd84a'; g.lineWidth = 2; g.strokeRect(x0 + 1, y0 + 1, 22, 22); }
            }
            count.textContent = Object.keys(S.art.tiles || {}).length + ' tile(s) repainted';
            info.textContent = bank.n + ' • tile ' + cur + ' at 0x' + (bank.base + cur * 16).toString(16).toUpperCase();
        };
        const drawTile = () => {
            const g = tile.getContext('2d'), px = mhPixels(rom, bank, cur, S);
            for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) { g.fillStyle = mhHex(currentPal()[0][px[y * 8 + x]]); g.fillRect(x * 28, y * 28, 28, 28); g.strokeStyle = 'rgba(0,0,0,.25)'; g.strokeRect(x * 28, y * 28, 28, 28); }
        };
        const storePixel = (x, y) => {
            const off = bank.base + cur * 16, px = mhPixels(rom, bank, cur, S);
            if (px[y * 8 + x] === ink) return;
            px[y * 8 + x] = ink; S.art.tiles[off] = px; dirty = true; drawAtlas(); drawTile();
        };
        atlas.onclick = e => { const r = atlas.getBoundingClientRect(), x = Math.floor((e.clientX - r.left) / (r.width / 16)), y = Math.floor((e.clientY - r.top) / (r.height / 16)); if (x < 0 || y < 0 || x > 15 || y > 15) return; cur = S.art.cur = y * 16 + x; drawAtlas(); drawTile(); };
        let down = false;
        tile.onmousedown = e => { down = true; paint(e); };
        tile.onmousemove = e => { if (down) paint(e); };
        tile.onmouseup = tile.onmouseleave = () => { down = false; };
        function paint(e) { const r = tile.getBoundingClientRect(), x = Math.floor((e.clientX - r.left) / (r.width / 8)), y = Math.floor((e.clientY - r.top) / (r.height / 8)); if (x >= 0 && y >= 0 && x < 8 && y < 8) storePixel(x, y); }
        const colors = [0, 1, 2, 3];
        const drawSwatches = () => { swatches.innerHTML = ''; colors.forEach(v => swatches.append(el('button', { class: v === ink ? 'go' : 'alt', style: 'background:' + mhHex(currentPal()[0][v]) + ';color:' + (v > 1 ? '#fff' : '#000') + ';min-width:34px', onclick: () => { ink = v; drawSwatches(); } }, String(v)))); };
        const setPalette = (p, c, hex) => {
            const next = (S.art.palettes || mhPalettes(rom)).map(row => row.map(x => x.slice())); next[p][c] = mhRgb(hex);
            S.art.palettes = next; S.art.paletteOffset = 0x224; dirty = true; drawAtlas(); drawTile(); drawSwatches(); drawPalette();
        };
        const palWrap = el('div', { class: 'row wrap' });
        function drawPalette() {
            palWrap.innerHTML = ''; const here = S.art.palettes || pal;
            here.forEach((row, p) => palWrap.append(el('div', { class: 'gfxpanel' }, el('b', {}, 'Palette ' + (p + 1)), el('div', { class: 'row wrap' }, ...row.map((c, i) => el('input', { type: 'color', value: mhHex(c), title: 'Palette ' + (p + 1) + ' colour ' + (i + 1), style: 'width:38px;height:30px;padding:0;border:1px solid #444', onchange: e => setPalette(p, i, e.target.value) }))))));
        }
        const reset = () => { delete S.art.tiles[bank.base + cur * 16]; dirty = true; drawAtlas(); drawTile(); };
        function paintAll() { drawAtlas(); drawTile(); drawSwatches(); drawPalette(); }
        wrap.append(el('div', { class: 'row wrap' }, el('label', {}, 'Bank ', bankSel), count),
            el('div', { class: 'row wrap', style: 'align-items:flex-start' }, atlas, el('div', {}, el('p', { class: 'hint' }, info), tile, el('p', { class: 'hint' }, 'Paint colour:'), swatches, el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: reset }, 'Reset this tile'), el('button', { class: 'alt', onclick: () => { S.art.tiles = {}; dirty = true; drawAtlas(); drawTile(); } }, 'Reset all tiles')))),
            el('h3', {}, 'CGB colour palettes (8 × 4)'), el('p', { class: 'hint' }, 'The palette table at 0x224. Palette 0 is used by the tile painter above; changing a colour changes every tile that uses it. This is the Game Boy Color hardware palette, so colours snap to 15-bit RGB.'), palWrap);
        paintAll();
    }).catch(e => wrap.append(el('p', { class: 'bad' }, 'Could not read the ROM: ' + e.message)));
}
function mhgbMap(mount) {
    const S = P ? (P.mh = P.mh || {}) : (window._mh = window._mh || {}); S.maps = S.maps || {}; S.art = S.art || { tiles: {}, bank: 'font' };
    mhRom().then(rom => {
        const defs = NRKit.gbMoonlightMaps(rom, MH_DIALOG);
        if (!defs.length) return;
        const pal = d => ((S.art && S.art.palettes) || mhPalettes(rom))[d.palette || 0], bank = d => ({ base: d.tileBase });
        const clone = d => ({ tiles: d.tiles.slice(), collision: d.collision.slice() });
        const stored = id => { const d = defs.find(x => x.id === id); return S.maps[id] || clone(d); };
        let id = defs.some(d => d.id === S.mapCur) ? S.mapCur : defs[0].id, mode = 'tile', brush = defs[0].tileFirst, collisionBrush = 0;
        const wrap = el('div', { class: 'pane', style: 'margin-top:8px' }), info = el('span', { class: 'hint' }), pos = el('span', { class: 'hint' });
        const mapSel = defs.length > 1 ? el('select', { onchange: e => { id = S.mapCur = e.target.value; paintAll(); } }, ...defs.map(d => el('option', { value: d.id, selected: d.id === id }, d.name))) : el('b', {}, defs[0].name);
        const canvas = el('canvas', { width: 0, height: 0, style: 'display:block;width:100%;max-width:704px;background:#111;border:1px solid #333;image-rendering:pixelated;cursor:crosshair' });
        const picker = el('canvas', { width: 336, height: 96, style: 'display:block;background:#111;border:1px solid #333;image-rendering:pixelated;max-width:100%;cursor:pointer' });
        const modeSel = el('select', { onchange: e => { mode = e.target.value; paintAll(); } }, el('option', { value: 'tile' }, 'Paint tiles'), el('option', { value: 'collision' }, 'Paint collision'));
        const collisionSel = el('select', { onchange: e => { collisionBrush = +e.target.value; paintAll(); } }, ...[0, 1, 2, 3, 4, 5, 6, 7].map(v => el('option', { value: v, selected: v === collisionBrush }, 'Collision ' + v)));
        const showCollision = el('input', { type: 'checkbox', checked: true, onchange: () => drawMap() });
        const drawTile = (g, t, x0, y0, scale, d) => {
            const px = mhPixels(rom, bank(d), t, S), c = pal(d);
            for (let y = 0; y < 8; y++) for (let x = 0; x < 8; x++) { g.fillStyle = mhHex(c[px[y * 8 + x]]); g.fillRect(x0 + x * scale, y0 + y * scale, scale, scale); }
        };
        const current = () => { const d = defs.find(x => x.id === id); return stored(id) || clone(d); };
        const drawMap = () => {
            const d = defs.find(x => x.id === id), st = current(), g = canvas.getContext('2d'), scale = 16;
            canvas.width = d.width * scale; canvas.height = d.height * scale;
            for (let y = 0; y < d.height; y++) for (let x = 0; x < d.width; x++) {
                const i = y * d.width + x, t = st.tiles[i]; drawTile(g, t, x * scale, y * scale, 2, d);
                const cv = st.collision[i];
                if (showCollision.checked && cv) { g.fillStyle = 'rgba(220,60,60,' + (mode === 'collision' ? .42 : .18) + ')'; g.fillRect(x * scale, y * scale, scale, scale); }
                if (mode === 'collision') { g.fillStyle = cv > 3 ? '#fff' : '#ffd84a'; g.font = 'bold 8px monospace'; g.textAlign = 'center'; g.fillText(String(cv), x * scale + scale / 2, y * scale + 11); }
            }
            g.strokeStyle = '#ffd84a'; g.lineWidth = 1; g.strokeRect(.5, .5, canvas.width - 1, canvas.height - 1);
        };
        const drawPicker = () => {
            const g = picker.getContext('2d'), first = defs[0].tileFirst, n = defs[0].tileCount, cols = 16, cell = 21;
            picker.width = cols * cell; picker.height = Math.ceil(n / cols) * cell;
            g.fillStyle = '#181822'; g.fillRect(0, 0, picker.width, picker.height);
            for (let i = 0; i < n; i++) { const x0 = (i % cols) * cell + 1, y0 = Math.floor(i / cols) * cell + 1; drawTile(g, first + i, x0 + 2, y0 + 2, 2, defs[0]); if (first + i === brush) { g.strokeStyle = '#ffd84a'; g.lineWidth = 2; g.strokeRect(x0 - 1, y0 - 1, 19, 19); } }
        };
        const count = () => { const d = defs.find(x => x.id === id), st = current(); return st.tiles.filter((v, i) => v !== d.tiles[i]).length + st.collision.filter((v, i) => v !== d.collision[i]).length; };
        const show = () => { info.textContent = count() + ' map cell(s) changed'; pos.textContent = 'Tile ' + brush + ' • collision ' + collisionBrush; };
        const paint = e => {
            const d = defs.find(x => x.id === id), r = canvas.getBoundingClientRect(), x = Math.floor((e.clientX - r.left) / (r.width / d.width)), y = Math.floor((e.clientY - r.top) / (r.height / d.height));
            if (x < 0 || y < 0 || x >= d.width || y >= d.height) return;
            const st = S.maps[id] = current(), i = y * d.width + x;
            if (mode === 'tile') st.tiles[i] = brush; else st.collision[i] = collisionBrush;
            dirty = true; drawMap(); show();
        };
        let down = false;
        canvas.onmousedown = e => { down = true; paint(e); };
        canvas.onmousemove = e => { if (down) paint(e); };
        canvas.onmouseup = canvas.onmouseleave = () => { down = false; };
        canvas.oncontextmenu = e => e.preventDefault();
        picker.onclick = e => { const r = picker.getBoundingClientRect(), cols = 16, cell = r.width / cols, x = Math.floor((e.clientX - r.left) / cell), y = Math.floor((e.clientY - r.top) / (r.width / cols)), i = y * 16 + x, first = defs[0].tileFirst, n = defs[0].tileCount; if (i >= 0 && i < n) { brush = first + i; drawPicker(); show(); } };
        const reset = () => { const d = defs.find(x => x.id === id); S.maps[id] = clone(d); dirty = true; paintAll(); };
        function paintAll() { drawMap(); drawPicker(); show(); }
        wrap.append(el('h3', {}, '🗺 Farm map (tiles & collision)'), el('p', { class: 'hint' }, 'The real 22×16 farm map from the ROM: the tile array at 0x416D8 and the collision/terrain array at 0x41838, drawn with the map tiles at 0x41248. Paint tiles from the picker, or switch to collision and click a cell to cycle its value. The 20 visible columns are the game screen; the last two columns are the map edge. Export patches these exact bytes.'),
            el('div', { class: 'row wrap' }, el('label', {}, 'Map ', mapSel), el('label', {}, 'Mode ', modeSel), el('label', {}, 'Collision ', collisionSel), el('label', {}, showCollision, ' show collision'), info),
            canvas, el('div', { class: 'row wrap', style: 'align-items:flex-start;margin-top:8px' }, el('div', {}, el('p', { class: 'hint' }, 'Tile picker (0x80–0xC1):'), picker, el('p', { class: 'hint' }, pos)), el('div', { class: 'row wrap', style: 'align-items:flex-start' }, el('button', { class: 'alt', onclick: reset }, 'Restore original map'))));
        mount.append(wrap); paintAll(); S.mapCur = id;
    }).catch(e => mount.append(el('p', { class: 'bad' }, 'Could not read the map: ' + e.message)));
}
function mhgbItems(mount) {
    const S = P ? (P.mh = P.mh || {}) : (window._mh = window._mh || {}); S.items = S.items || {};
    mhRom().then(rom => {
        const defs = NRKit.gbMoonlightItems(rom, MH_DIALOG);
        if (!defs.names.length) return;
        const storedNames = Array.isArray(S.items.names) && S.items.names.length === defs.names.length ? S.items.names.slice() : defs.names.slice();
        const stored = Array.isArray(S.items.prices) && S.items.prices.length === defs.prices.length ? S.items.prices.slice() : defs.prices.slice();
        const wrap = el('div', { class: 'pane', style: 'margin-top:8px' }), grid = el('div', {}), info = el('span', { class: 'hint' }), nameInputs = [], priceInputs = [];
        const show = () => { info.textContent = (storedNames.filter((v, i) => v !== defs.names[i]).length + stored.filter((v, i) => v !== defs.prices[i]).length) + ' item edit(s) changed'; };
        defs.names.forEach((name, i) => {
            const nameInp = el('input', { value: storedNames[i], maxlength: 16, style: 'width:12ch;font-family:monospace' }), msg = el('small', {});
            nameInp.onchange = () => { const v = nameInp.value, bad = [...v].filter(c => !MH_DIALOG.chars.includes(c)); if (!v.length || v.length > 16 || bad.length) { msg.textContent = !v.length ? ' name cannot be empty' : bad.length ? ' not in font: ' + [...new Set(bad)].join(' ') : ' max 16 characters'; nameInp.value = storedNames[i]; return; } msg.textContent = ''; storedNames[i] = v; S.items.names = storedNames.slice(); dirty = true; show(); };
            const inp = el('input', { type: 'number', min: 0, max: 65535, step: 1, value: stored[i], style: 'width:9ch' });
            inp.onchange = () => { const v = Math.max(0, Math.min(65535, Math.round(Number(inp.value) || 0))); inp.value = v; stored[i] = v; S.items.prices = stored.slice(); dirty = true; show(); };
            nameInputs.push(nameInp); priceInputs.push(inp);
            grid.append(el('label', { class: 'row', style: 'justify-content:space-between;gap:8px;padding:2px 6px;border-bottom:1px solid #2a2a36' }, el('span', {}, nameInp, msg), el('span', {}, inp, ' coins')));
        });
        wrap.append(el('h3', {}, '💰 Items: names & coin values'), el('p', { class: 'hint' }, 'The ROM\'s 34 item entries: edit the name or what ore, fish, foraged plants, cooked dishes and gems are worth. The item-name pointer table is rewritten when a name changes length, so all later names stay valid. The shop and selling screens read these values.'),
            el('div', { style: 'display:grid;grid-template-columns:repeat(auto-fit,minmax(260px,1fr));gap:2px 12px;max-height:420px;overflow:auto;margin:6px 0' }, grid),
            el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { S.items.names = defs.names.slice(); S.items.prices = defs.prices.slice(); storedNames.splice(0, storedNames.length, ...defs.names); stored.splice(0, stored.length, ...defs.prices); nameInputs.forEach((x, i) => { x.value = defs.names[i]; }); priceInputs.forEach((x, i) => { x.value = defs.prices[i]; }); dirty = true; show(); } }, 'Restore original items'), info));
        mount.append(wrap); show();
    }).catch(e => mount.append(el('p', { class: 'bad' }, 'Could not read the item table: ' + e.message)));
}
function mhgbTab(main) {
    const S = P ? (P.mh = P.mh || {}) : (window._mh = window._mh || {}); S.dialog = S.dialog || {};
    const box = el('div', { class: 'pane' }), list = el('div', {}), editor = el('div', {}); let cur = S.cur || MH_DIALOG.dialogs[0].id, filter = '';
    const fonts = MH_DIALOG.chars, pages = id => S.dialog[id] || MH_DIALOG.dialogs.find(d => d.id === id).pages, orig = id => MH_DIALOG.dialogs.find(d => d.id === id).pages;
    const edited = () => Object.keys(S.dialog).filter(id => JSON.stringify(S.dialog[id]) !== JSON.stringify(orig(id))).length;
    const info = el('span', { class: 'hint' });
    function drawList() { list.innerHTML = ''; MH_DIALOG.dialogs.filter(d => !filter || d.id.toLowerCase().includes(filter) || JSON.stringify(pages(d.id)).toLowerCase().includes(filter)).forEach(d => { const ch = JSON.stringify(pages(d.id)) !== JSON.stringify(d.pages); list.append(el('button', { class: d.id === cur ? 'go' : 'alt', style: 'display:block;width:100%;text-align:left;margin:1px 0;font-size:11px', onclick: () => { cur = S.cur = d.id; drawList(); drawEd(); } }, (ch ? '✎ ' : '') + d.id)); }); info.textContent = edited() + ' dialogue(s) changed'; }
    function drawEd() {
        editor.innerHTML = ''; const pg = pages(cur).map(p => p.slice()); editor.append(el('h3', {}, cur), el('p', { class: 'hint' }, "Each page is up to 3 lines of 18 characters. Letters, numbers and , . - : ! ? ' > / + $ only. The number of pages is fixed."));
        pg.forEach((page, pi) => {
            const row = el('div', { class: 'gfxpanel' }, el('b', {}, 'Page ' + (pi + 1)));
            for (let i = 0; i < 3; i++) { const inp = el('input', { value: page[i] || '', maxlength: 18, style: 'width:21ch;font-family:monospace;display:block;margin:2px 0' }), msg = el('small', {});
                inp.oninput = () => { const v = inp.value; const bad = [...v].filter(c => !fonts.includes(c)); msg.textContent = bad.length ? ' not in font: ' + [...new Set(bad)].join(' ') : ''; if (bad.length) return; page[i] = v; S.dialog[cur] = pg.map(p => { const o = p.slice(); while (o.length < 1) o.push(''); return o; }); dirty = true; drawListQuiet(); };
                row.append(el('div', {}, inp, msg)); }
            editor.append(row);
        });
        editor.append(el('button', { class: 'alt', onclick: () => { delete S.dialog[cur]; dirty = true; drawList(); drawEd(); } }, 'Put the original back'));
    }
    const drawListQuiet = () => { info.textContent = edited() + ' dialogue(s) changed'; };
    const search = el('input', { placeholder: 'Search dialogue (e.g. Daisy, corn, mill)', style: 'width:100%', oninput: e => { filter = e.target.value.toLowerCase(); drawList(); } });
    box.append(el('h2', {}, '🌙 Farm & life sim (Game Boy Color)'), el('p', { class: 'hint' }, 'A complete farm RPG as an editable template. The finished ROM is the engine: change what the neighbors, signs and tips say, repaint its 8×8 tiles and CGB palettes, rename items and change their coin values, paint the farm map and its collision, then export a ROM that runs on a Game Boy Color, in an emulator or on your handheld.'),
        el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: exportMhgb }, '⬇ Export .gbc'), info),
        el('div', { style: 'display:grid;grid-template-columns:230px 1fr;gap:12px' }, el('div', { style: 'max-height:520px;overflow:auto' }, search, list), editor));
    main.append(box); drawList(); drawEd(); mhgbMap(box); mhgbArt(box); mhgbItems(box);
}
async function exportMhgb() {
    try { const S = P ? (P.mh || {}) : (window._mh || {}), res = NRKit.buildGBMoonlight(await gunzipB64(ROMS.gb_moonlight), S.dialog || {}, MH_DIALOG, S.art || {}, S.items || {}, S.maps || {});
        if (res.problems.length) { notify('Fix this first: ' + res.problems[0]); return; }
        await download('moonlight_holler.gbc', res.rom, 'application/octet-stream'); notify('Saved moonlight_holler.gbc (' + res.changed + ' change(s): dialogue pages, tiles, colours, item names and values, and the farm map). Open it in a Game Boy Color emulator or copy to your handheld.'); }
    catch (e) { notify('Could not build Moonlight Holler: ' + e.message); }
}
