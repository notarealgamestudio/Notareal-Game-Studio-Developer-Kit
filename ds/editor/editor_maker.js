/* Maker levels tab (WP-2.4): paint Somari Maker levels in the studio. A level is the engine's own Slot (kit/nrmaker.js), so a level painted here is the same data the
   in-ROM editor exports as .nrl, and the export packs up to eight of them as the ROM's 'MKLV' section. */
const MKS = { cur: 0, tile: 1, obj: 0, tool: 'tile', x0: 0, down: false, msg: '' };
const MK_COL = { GROUND: '#8b5a2b', BRICK: '#c0603a', HARD: '#6b6b7a', QCOIN: '#e8c84a', QGROW: '#e8c84a', QSHOOT: '#e8c84a', QSTAR: '#e8c84a', SPIKE: '#d94141', SPRING: '#41d9a0', COIN: '#ffd700', GOAL: '#41d95a', START: '#4aa3ff', ONEWAY: '#b08d57', USED: '#555', HIDDEN: '#444', NOTE: '#d96fd9', PIPE: '#2fa84f', CONVL: '#777', CONVR: '#777', CHECK: '#4ad9d9', BURNER: '#ff7a1a', FIREBAR: '#ff4a1a', SLOPER: '#a07040', SLOPEL: '#a07040', LOOP: '#4a8bd9', BOOSTR: '#ffe14a', BOOSTL: '#ffe14a', KEY: '#ffd700', DOOR: '#8a5a2a', WARP: '#7a41d9', LIFT: '#9aa', FALL: '#a98' };
const MK_OBJ_COL = ['', '#c04040', '#40a040', '#d0d040', '#a040c0', '#40c0c0', '#c08040', '#c04080', '#ff8040'];
function makerLevel() { const m = NRMaker.ensure(P); if (MKS.cur >= m.levels.length) MKS.cur = 0; return m.levels[MKS.cur]; }
function makerPaint(L, cx, cy, erase) {
    if (cx < 0 || cx >= L.len || cy < 0 || cy >= NRMaker.LH) return;
    if (MKS.tool === 'obj') { L.o[cy][cx] = erase ? 0 : (MKS.obj | (MKS.wing && MKS.obj >= 1 && MKS.obj <= 8 ? NRMaker.O_WING : 0)); }
    else { const id = erase ? 0 : MKS.tile; if (id === NRMaker.TILES.indexOf('START')) for (let r = 0; r < NRMaker.LH; r++) for (let c = 0; c < NRMaker.LW; c++) if (L.t[r][c] === id) L.t[r][c] = 0; L.t[cy][cx] = id; if (id) L.o[cy][cx] = 0; }
    dirty = true;
}
function makerDraw(cv, L) {
    const cs = 20, g = cv.getContext('2d'); cv.width = L.len * cs; cv.height = NRMaker.LH * cs; g.fillStyle = ['#7cc4ff', '#2a2540', '#8fd0ff', '#3a2a2a', '#3b3558', '#4aa0c8'][L.theme] || '#7cc4ff'; g.fillRect(0, 0, cv.width, cv.height);
    for (let r = 0; r < NRMaker.LH; r++) for (let c = 0; c < L.len; c++) {
        const t = L.t[r][c], o = L.o[r][c];
        if (t) { g.fillStyle = MK_COL[NRMaker.TILES[t]] || '#999'; g.fillRect(c * cs + 1, r * cs + 1, cs - 2, cs - 2); if (NRMaker.TILES[t] === 'COIN') { g.fillStyle = '#7a5a00'; g.beginPath(); g.arc(c * cs + cs / 2, r * cs + cs / 2, 5, 0, 7); g.fill(); } if (t >= 4 && t <= 7) { g.fillStyle = '#000'; g.font = '12px sans-serif'; g.fillText('?', c * cs + 6, r * cs + 15); } if (NRMaker.TILES[t] === 'START' || NRMaker.TILES[t] === 'GOAL') { g.fillStyle = '#000'; g.font = '11px sans-serif'; g.fillText(NRMaker.TILES[t] === 'START' ? 'S' : 'G', c * cs + 6, r * cs + 15); } }
        if (o && o < 128) { g.fillStyle = MK_OBJ_COL[o & 63] || '#f0f'; g.beginPath(); g.arc(c * cs + cs / 2, r * cs + cs / 2, 7, 0, 7); g.fill(); if (o & 64) { g.fillStyle = '#fff'; g.fillRect(c * cs + 2, r * cs + 2, 8, 3); } }
    }
    g.strokeStyle = 'rgba(0,0,0,.15)'; for (let c = 0; c <= L.len; c += 1) { g.beginPath(); g.moveTo(c * cs, 0); g.lineTo(c * cs, cv.height); g.stroke(); } for (let r = 0; r <= NRMaker.LH; r++) { g.beginPath(); g.moveTo(0, r * cs); g.lineTo(cv.width, r * cs); g.stroke(); }
}
function makerTab(main) {
    if (!P) return; const M = NRMaker, m = M.ensure(P), L = makerLevel(), box = el('div', { class: 'pane' }), touch = () => { dirty = true; };
    const redraw = () => { makerDraw(cv, L); checkOut.textContent = makerCheckText(L); };
    const cv = el('canvas', { style: 'border:1px solid #444;border-radius:6px;image-rendering:pixelated;cursor:crosshair;display:block' }), wrap = el('div', { style: 'overflow-x:auto;max-width:100%;padding-bottom:6px' }, cv);
    const checkOut = el('pre', { style: 'background:#0f0d16;border-radius:8px;padding:8px;min-height:40px;font-size:12px;white-space:pre-wrap;margin:6px 0' });
    const at = e => { const r = cv.getBoundingClientRect(); return [Math.floor((e.clientX - r.left) / (r.width / L.len)), Math.floor((e.clientY - r.top) / (r.height / M.LH))]; };
    cv.addEventListener('contextmenu', e => e.preventDefault());
    cv.addEventListener('pointerdown', e => { MKS.down = e.button === 2 ? 2 : 1; const [x, y] = at(e); makerPaint(L, x, y, MKS.down === 2); redraw(); });
    cv.addEventListener('pointermove', e => { if (!MKS.down) return; const [x, y] = at(e); makerPaint(L, x, y, MKS.down === 2); redraw(); });
    window.addEventListener('pointerup', () => { MKS.down = false; });
    const tabs = el('div', { class: 'row wrap' }, ...m.levels.map((l, i) => el('button', { class: 'mini ' + (i === MKS.cur ? '' : 'alt'), onclick: () => { MKS.cur = i; renderAll(); } }, (i + 1) + ' ' + l.name)),
        m.levels.length < M.NSLOT ? el('button', { class: 'mini alt', onclick: () => { m.levels.push(M.blank(L.theme)); m.levels[m.levels.length - 1].name = 'WORLD ' + m.levels.length; MKS.cur = m.levels.length - 1; touch(); renderAll(); } }, '+ New level') : null,
        m.levels.length > 1 ? el('button', { class: 'mini alt', onclick: () => { m.levels.splice(MKS.cur, 1); MKS.cur = 0; touch(); renderAll(); } }, 'Delete this level') : null);
    const num = (label, key, lo, hi, after) => el('label', {}, label + ' ', el('input', { type: 'number', min: lo, max: hi, value: L[key], style: 'width:70px', onchange: e => { L[key] = Math.max(lo, Math.min(hi, +e.target.value | 0)); touch(); if (after) after(); renderAll(); } }));
    const sel = (label, key, names) => el('label', {}, label + ' ', el('select', { onchange: e => { L[key] = +e.target.value; touch(); redraw(); } }, ...names.map((n, i) => { const o = el('option', { value: i }, n); if (i === L[key]) o.selected = true; return o; })));
    const props = el('div', { class: 'row wrap' }, el('label', {}, 'Name ', el('input', { value: L.name, maxlength: 13, style: 'width:130px', oninput: e => { L.name = e.target.value.toUpperCase().replace(/[^A-Z0-9 !?.-]/g, '').slice(0, 13); touch(); } })), sel('World', 'theme', M.THEMES), sel('Art style', 'style', M.STYLES), num('Length (tiles)', 'len', M.MINLEN, M.LW), num('Time limit', 'timer', 30, 999));
    const pal = el('div', { class: 'row wrap', style: 'gap:3px' });
    M.TILES.forEach((n, i) => { if (!i) return; pal.append(el('button', { class: 'mini ' + (MKS.tool === 'tile' && MKS.tile === i ? '' : 'alt'), title: M.TILE_HELP[n] || n, style: 'border-left:8px solid ' + (MK_COL[n] || '#999'), onclick: () => { MKS.tool = 'tile'; MKS.tile = i; renderAll(); } }, n)); });
    const opal = el('div', { class: 'row wrap', style: 'gap:3px' }, ...M.OBJECTS.slice(1).map((n, i) => el('button', { class: 'mini ' + (MKS.tool === 'obj' && MKS.obj === i + 1 ? '' : 'alt'), style: 'border-left:8px solid ' + MK_OBJ_COL[i + 1], onclick: () => { MKS.tool = 'obj'; MKS.obj = i + 1; renderAll(); } }, n)), el('label', {}, el('input', { type: 'checkbox', onchange: e => { MKS.wing = e.target.checked; } }), ' winged'));
    const files = el('div', { class: 'row wrap' },
        el('button', { class: 'alt mini', onclick: () => { const v = M.validate(L); if (v.errors.length) return notify('Cannot export: ' + v.errors[0]); download(L.name.replace(/\W+/g, '_') + '.nrl', M.toNrl(L), 'application/octet-stream'); } }, '⬇ Save this level (.nrl)'),
        el('label', { class: 'mini alt', style: 'cursor:pointer' }, '⬆ Open a level (.nrl) ', el('input', { type: 'file', accept: '.nrl', style: 'display:none', onchange: async e => { try { const f = e.target.files[0]; m.levels[MKS.cur] = M.fromNrl(new Uint8Array(await f.arrayBuffer())); touch(); renderAll(); notify('Opened ' + f.name); } catch (er) { notify('Could not open it: ' + er.message); } } })),
        el('button', { class: 'alt mini', onclick: () => { makerFill(L, 'ground'); touch(); redraw(); } }, 'Flatten ground'), el('button', { class: 'alt mini', onclick: () => { for (let r = 0; r < M.LH; r++) for (let c = 0; c < M.LW; c++) { L.t[r][c] = 0; L.o[r][c] = 0; } makerFill(L, 'ground'); L.t[9][3] = M.TILES.indexOf('START'); L.t[9][L.len - 6] = M.TILES.indexOf('GOAL'); touch(); redraw(); } }, 'Clear level'));
    const exp = el('div', { class: 'pane', style: 'margin-top:8px' }, el('h3', {}, 'Export'), el('p', { class: 'hint' }, 'Packs every level here (and your Logic rules, if the ROM can run them) into the Somari Maker Nintendo DS ROM, checks the result and writes a build record.'),
        el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: () => exportMakerRom(false) }, '⬇ Export Nintendo DS ROM (.nds)'), el('button', { class: 'alt mini', onclick: () => exportMakerRom(true) }, 'Check only (no file)'), el('button', { class: 'go', 'data-maker-run': '1', onclick: () => makerRunTest(false) }, '▶ Run in the emulator'), el('button', { class: 'alt', 'data-maker-bot': '1', onclick: () => makerRunTest(true) }, '🤖 Run + test it')),
        el('pre', { id: 'maker-test-out', style: 'background:#0f0d16;border-radius:8px;padding:8px;min-height:30px;font-size:12px;white-space:pre-wrap;margin-top:6px' }, emuAvailable() ? 'Run starts the exported game in the built-in player. Run + test it also taps through the menus, starts your first level and checks the picture at every step.' : 'The built-in player needs the desktop program; this plain file cannot serve it. Export the ROM and open it in DeSmuME or melonDS.'));
    box.append(el('h2', {}, '🧱 Maker levels'), el('p', { class: 'hint' }, 'Click or drag to paint, right-click to erase. These levels use the Nintendo DS Somari Maker engine\'s own level format, so they match the in-game editor. Up to ' + M.NSLOT + ' levels go in the ROM\'s build slots. Each level needs one start (S) and a goal (G).'),
        tabs, props, el('h3', {}, 'Tiles'), pal, el('h3', {}, 'Enemies'), opal, wrap, el('div', { class: 'row' }, el('button', { class: 'go mini', onclick: () => { redraw(); } }, '✔ Check level')), checkOut, files, exp);
    main.append(box); redraw();
}
function makerFill(L, what) { const T = NRMaker; for (let c = 0; c < L.len; c++) { L.t[10][c] = 1; L.t[11][c] = 1; } }
function makerCheckText(L) { const v = NRMaker.validate(L), bad = v.errors.length ? [] : NRMaker.playable(L), lines = []; v.errors.forEach(e => lines.push('✗ ' + e)); v.warnings.forEach(e => lines.push('! ' + e)); bad.forEach(e => lines.push('! ' + e)); if (!lines.length) lines.push('✓ Looks playable: one start, a goal, no gap or step too big to cross.'); return lines.join('\n'); }

async function makerSha(bytes) { const h = new Uint8Array(await crypto.subtle.digest('SHA-256', bytes)); return Array.from(h, b => b.toString(16).padStart(2, '0')).join(''); }
/* WP-3.2: the whole export in one function so the tab, Joy and the tests share it: build -> patch the engine ROM -> post-build check -> record. Returns {ok, rom, record, errors, warnings, name} */
async function makerExport(P0) {
    const R = { ok: false, errors: [], warnings: [] }, b = NRMaker.build(P0); R.warnings = b.warnings.slice();
    if (!b.ok) { R.errors = b.errors; return R; }
    const engine = await gunzipB64(ROMS.ds_maker2d), out = NRKit.patchROM(engine, b.block), v = NRVerify.rom(out.rom, { file: 'game.nds' });
    const ids = (NRVerify.nrg(out.rom).sections || []).map(s => s.id), want = b.sections.map(s => s.id), miss = want.filter(i => ids.indexOf(i) < 0);
    if (miss.length) R.errors.push('The finished ROM is missing section(s) ' + miss.join(', ') + '.');
    if (!v.ok) v.errors.forEach(e => R.errors.push(e));
    const name = ((P0.meta && P0.meta.title) || 'somari_maker').replace(/\W+/g, '_') + '.nds';
    R.record = NRMaker.record(P0, { output: name, outputSha256: await makerSha(out.rom), outputBytes: out.rom.length, engineSha256: await makerSha(engine), studioVersion: typeof NR_VERSION !== 'undefined' ? NR_VERSION : '', studioBuild: typeof NR_BUILD !== 'undefined' ? NR_BUILD : '', sourceHash: typeof NR_SRC_HASH !== 'undefined' ? NR_SRC_HASH : '', sections: b.sections, verify: { ok: v.ok, brief: NRVerify.brief(v), errors: v.errors, warnings: v.warnings }, warnings: b.warnings });
    R.rom = out.rom; R.name = name; R.ok = !R.errors.length;
    if (typeof NRBuild !== 'undefined') NRBuild.log(P0, { kit: 'ds_maker2d', ok: R.ok, output: name, sha256: R.record.outputSha256, note: b.notes.join('; ') });
    return R;
}
async function exportMakerRom(checkOnly) {
    try {
        const R = await makerExport(P); dirty = true;
        if (!R.ok) return notify('Not exported: ' + R.errors.join(' '));
        if (checkOnly) return notify('Ready to export. ' + R.record.verify.brief + (R.warnings.length ? ' Warnings: ' + R.warnings.join(' ') : ''));
        await download(R.name, R.rom, 'application/octet-stream'); await download(R.name.replace(/\.nds$/, '') + '.buildrecord.json', new TextEncoder().encode(JSON.stringify(R.record, null, 2)), 'application/json');
        notify('Saved ' + R.name + ' (' + R.rom.length + ' bytes) and its build record. ' + R.record.verify.brief + (R.warnings.length ? ' Warnings: ' + R.warnings.join(' ') : '') + ' Not tested on hardware yet.');
    } catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}

/* WP-3.3: export, boot the result in the built-in player and (optionally) drive it like a player. The checks are what a screenshot can show: the screen drew, and it changed after each tap or button. It reads no game memory,
   so it proves the game responds, not that a score is right (tests/maker_export_e2e.py does that in DeSmuME). */
async function makerRunTest(bot) {
    const out = document.getElementById('maker-test-out'), say = t => { if (out) out.textContent = t; };
    try {
        say('Exporting…'); const R = await makerExport(P); dirty = true; if (!R.ok) return say('Not run: ' + R.errors.join(' '));
        lastBuild = { bytes: R.rom, name: R.name, platform: 'nds' }; if (!emuAvailable()) return say('Exported, but the built-in player needs the desktop program. Save the ROM with Export and open it in DeSmuME or melonDS.');
        say('Starting the player…'); await emuOpen(R.rom, R.name, 'nds'); if (!bot) return say('Running ' + R.name + '. ' + R.record.verify.brief);
        const log = [], step = async (label, act, wantChange) => { await act(); await NR_PLAYER.cmd('wait', { frames: 45 }); const r = await NR_PLAYER.cmd('shot'), an = r.ok ? await NR_PLAYER.analyze(r.dataUrl) : { colours: 0, changed: null }; const ok = an.colours > 6 && (!wantChange || (an.changed != null && an.changed > 0.02)); log.push((ok ? '✓ ' : '✗ ') + label + ' (' + an.colours + ' colours' + (an.changed == null ? '' : ', ' + Math.round(an.changed * 100) + '% changed') + ')'); say(log.join('\n')); return ok; };
        const tap = (x, y) => () => NR_PLAYER.cmd('tap', { x, y, frames: 8 }), press = b => () => NR_PLAYER.cmd('press', { btn: b, frames: 8 });
        await NR_PLAYER.cmd('wait', { frames: 120 }); let good = await step('title screen drew', async () => { }, false);
        good = (await step('touch leaves the title (menu)', tap(128, 96), true)) && good; good = (await step('Build levels opens your level list', tap(128, 30), true)) && good;
        good = (await step('A starts your first level', press('a'), true)) && good;
        good = (await step('holding right runs the hero', async () => { await NR_PLAYER.cmd('hold', { btn: 'right', on: true }); await NR_PLAYER.cmd('wait', { frames: 90 }); await NR_PLAYER.cmd('hold', { btn: 'right', on: false }); }, true)) && good;
        say((good ? 'PASS' : 'FAIL') + ': ' + R.name + ' started and responded to input.\n' + log.join('\n') + '\nThis checks the picture only; it is not a hardware test.'); return good;
    } catch (e) { say('Could not run it: ' + e.message); return false; }
}
