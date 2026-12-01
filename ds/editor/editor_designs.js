/* ------------------------------------------------------------------ content builders for the arcade engines (shown in the level / world builder tab)
   Shoot-em-up: enemy types + scheduled waves + boss. Breakout: brick grid. Stored in P.arcade.cfg.design; PC / Xbox and the DS ROM both play it. */
function dsgSel(opts, cur, fn) { return el('select', { onchange: e => fn(e.target.value) }, ...opts.map(([v, n]) => { const o = el('option', { value: v }, n); if (String(v) === String(cur)) o.selected = true; return o; })); }
function dsgNum(v, mn, mx, st, fn, w) { return el('input', { type: 'number', min: mn, max: mx, step: st || 1, value: v, style: 'width:' + (w || 58) + 'px', onchange: e => { fn(Math.max(mn, Math.min(mx, +e.target.value || 0))); dirty = true; } }); }
function shmupDesignTab(main) {
    const A = P.arcade; A.cfg = A.cfg || {}; if (!A.cfg.design) A.cfg.design = NRArcade.SHMUP_DESIGN(); const D = A.cfg.design, box = el('div', { class: 'pane' });
    box.append(el('h2', {}, '🚀 Shoot-em-up designer'), el('p', { class: 'hint' }, 'Design your enemies, then schedule them in waves. Times are in seconds from the start. The boss appears after the last wave if "Boss" is on in the Arcade tab. Up to 6 enemy types and 16 waves (the DS ROM holds exactly that).'),
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { A.cfg.design = NRArcade.SHMUP_DESIGN(); dirty = true; renderAll(); } }, 'Reset to the starter design')));
    const patterns = [[0, 'Straight down'], [1, 'Weave side to side'], [2, 'Chase the player'], [3, 'Hover then dive']], colors = [[0, 'Red'], [1, 'Yellow'], [2, 'Green'], [3, 'Purple'], [4, 'White']], sizes = [[0, 'Small'], [1, 'Medium'], [2, 'Large']], forms = [[0, 'Line'], [1, 'V shape'], [2, 'Column'], [3, 'Both sides']];
    const tt = el('table', { class: 'tbl' }, el('tr', {}, ...['Enemy', 'HP', 'Speed', 'Moves', 'Fires every (frames, 0 = never)', 'Score', 'Colour', 'Size', ''].map(h => el('th', {}, h))));
    D.types.forEach((t, i) => tt.append(el('tr', {}, el('td', {}, el('input', { value: t.name, style: 'width:90px', onchange: e => { t.name = e.target.value.slice(0, 12); dirty = true; renderAll(); } })), el('td', {}, dsgNum(t.hp, 1, 60, 1, v => t.hp = v)), el('td', {}, dsgNum(t.speed, .5, 6, .5, v => t.speed = v)),
        el('td', {}, dsgSel(patterns, t.pattern, v => { t.pattern = +v; dirty = true; })), el('td', {}, dsgNum(t.fire, 0, 600, 10, v => t.fire = v, 70)), el('td', {}, dsgNum(t.score, 10, 2500, 10, v => t.score = v, 70)),
        el('td', {}, dsgSel(colors, t.color, v => { t.color = +v; dirty = true; })), el('td', {}, dsgSel(sizes, t.size, v => { t.size = +v; dirty = true; })), el('td', {}, D.types.length > 1 ? el('button', { class: 'alt', onclick: () => { D.types.splice(i, 1); D.waves.forEach(w => { if (w.type >= D.types.length) w.type = 0; else if (w.type > i) w.type--; }); dirty = true; renderAll(); } }, 'Remove') : ''))));
    box.append(el('h3', {}, 'Enemy types'), tt, D.types.length < 6 ? el('button', { class: 'alt', onclick: () => { D.types.push({ name: 'Enemy ' + (D.types.length + 1), hp: 2, speed: 1, pattern: 0, fire: 120, score: 100, color: D.types.length % 5, size: 1 }); dirty = true; renderAll(); } }, '+ Add enemy type') : '');
    const wt = el('table', { class: 'tbl' }, el('tr', {}, ...['Appears at (seconds)', 'Enemy', 'How many', 'Formation', 'Centre x (0-255)', ''].map(h => el('th', {}, h))));
    D.waves.forEach((w, i) => wt.append(el('tr', {}, el('td', {}, dsgNum(Math.round(w.at / 6) / 10, 0, 1000, .5, v => w.at = Math.round(v * 60))), el('td', {}, dsgSel(D.types.map((t, k) => [k, t.name]), w.type, v => { w.type = +v; dirty = true; })), el('td', {}, dsgNum(w.n, 1, 12, 1, v => w.n = v)),
        el('td', {}, dsgSel(forms, w.form, v => { w.form = +v; dirty = true; })), el('td', {}, dsgNum(w.x, 0, 255, 8, v => w.x = v, 64)), el('td', {}, el('button', { class: 'alt', onclick: () => { D.waves.splice(i, 1); dirty = true; renderAll(); } }, 'Remove')))));
    box.append(el('h3', {}, 'Waves'), wt, el('div', { class: 'row wrap' }, D.waves.length < 16 ? el('button', { class: 'alt', onclick: () => { const last = D.waves.length ? D.waves[D.waves.length - 1].at : 0; D.waves.push({ at: last + 300, type: 0, n: 4, form: 0, x: 128 }); dirty = true; renderAll(); } }, '+ Add wave') : '', el('button', { class: 'alt', onclick: () => { D.waves.sort((a, b) => a.at - b.at); dirty = true; renderAll(); } }, 'Sort by time')));
    const bar = el('canvas', { width: 600, height: 40, style: 'width:100%;max-width:600px;border:1px solid #444;border-radius:4px' }), g = bar.getContext('2d'), end = Math.max(600, ...D.waves.map(w => w.at + 200)); g.fillStyle = '#0a0c1a'; g.fillRect(0, 0, 600, 40);
    D.waves.forEach(w => { const x = w.at / end * 590 + 4; g.fillStyle = ['#ff5a5a', '#ffd24a', '#5be08a', '#c07aff', '#fff'][(D.types[w.type] || {}).color | 0]; g.fillRect(x, 8, Math.max(4, w.n * 3), 24); }); g.fillStyle = '#888'; g.font = '10px sans-serif'; g.fillText('0s', 2, 38); g.fillText(Math.round(end / 60) + 's', 570, 38);
    box.append(bar);
    const bs = D.boss = D.boss || { hp: 40, pattern: 0, fire: 40 };
    box.append(el('h3', {}, 'Boss'), el('div', { class: 'row wrap' }, el('label', {}, 'HP ', dsgNum(bs.hp, 1, 255, 5, v => bs.hp = v)), el('label', {}, 'Moves ', dsgSel([[0, 'Slow sweep'], [1, 'Fast sweep'], [2, 'Chases the player']], bs.pattern, v => { bs.pattern = +v; dirty = true; })), el('label', {}, 'Fires every (frames) ', dsgNum(bs.fire, 10, 255, 5, v => bs.fire = v)),
        el('label', {}, el('input', { type: 'checkbox', checked: !!A.cfg.boss, onchange: e => { A.cfg.boss = e.target.checked ? 1 : 0; dirty = true; } }), ' Boss at the end')));
    main.append(box);
}
const BKD = { v: 1 };
function breakoutDesignTab(main) {
    const A = P.arcade; A.cfg = A.cfg || {}; if (!A.cfg.design) A.cfg.design = NRArcade.BREAKOUT_DESIGN(); const D = A.cfg.design, box = el('div', { class: 'pane' }), COL = ['#161a2e', '#7ae87a', '#4ae8ff', '#f5c542', '#ff5a5a'];
    box.append(el('h2', {}, '🧱 Brick layout designer'), el('p', { class: 'hint' }, 'Click a cell to cycle it: empty, then bricks that take 1, 2, 3 or 4 hits. Up to 8 rows by 16 columns.'));
    const rows = D.grid.length, cols = Math.max(2, ...D.grid.map(r => r.length));
    box.append(el('div', { class: 'row wrap' }, el('label', {}, 'Rows ', dsgNum(rows, 1, 8, 1, v => { while (D.grid.length < v) D.grid.push(new Array(cols).fill(1)); D.grid.length = v; renderAll(); }, 50)), el('label', {}, 'Columns ', dsgNum(cols, 2, 16, 1, v => { D.grid.forEach(r => { while (r.length < v) r.push(1); r.length = v; }); renderAll(); }, 50)),
        el('button', { class: 'alt', onclick: () => { A.cfg.design = NRArcade.BREAKOUT_DESIGN(); dirty = true; renderAll(); } }, 'Reset to the starter layout'), el('button', { class: 'alt', onclick: () => { D.grid.forEach(r => r.fill(1)); dirty = true; renderAll(); } }, 'Fill'), el('button', { class: 'alt', onclick: () => { D.grid.forEach(r => r.fill(0)); dirty = true; renderAll(); } }, 'Clear')));
    const gr = el('div', { style: 'display:grid;grid-template-columns:repeat(' + cols + ',34px);gap:2px;margin:8px 0' });
    D.grid.forEach((row, y) => { for (let x = 0; x < cols; x++) { const v = row[x] | 0; gr.append(el('button', { 'data-cell': y + ',' + x, style: 'width:34px;height:20px;border:1px solid #444;border-radius:3px;cursor:pointer;color:#000;font-size:10px;background:' + COL[v], onclick: () => { row[x] = ((row[x] | 0) + 1) % 5; dirty = true; renderAll(); } }, v ? String(v) : '')); } });
    box.append(gr, el('div', { class: 'hint' }, D.grid.reduce((n, r) => n + r.filter(v => v > 0).length, 0) + ' bricks'));
    main.append(box);
}
/* SNES Mode 7 kart: draw the real circuit that goes into the ROM (NRKartTrack makes the picture, collision map and rival waypoints) */
function snesCircuitPanel(A) {
    const K = NRKartTrack, C = A.cfg = A.cfg || {}; if (!C.snesCircuit) C.snesCircuit = JSON.parse(JSON.stringify(K.DEFAULT));
    const sp = C.snesCircuit, wrap = el('div', { class: 'gfxpanel' }), hex = c => '#' + c.map(v => Math.max(0, Math.min(255, v | 0)).toString(16).padStart(2, '0')).join(''), unhex = v => [1, 3, 5].map(i => parseInt(v.slice(i, i + 2), 16));
    const touch = () => { dirty = true; };
    const cv = el('canvas', { width: 512, height: 512, 'data-circuit': '1', style: 'width:100%;max-width:512px;border:1px solid #444;border-radius:6px;touch-action:none;background:#2a7a30' }), g = cv.getContext('2d');
    const msg = el('div', { class: 'hint' });
    const draw = () => {
        const v = K.validate(sp), pc = sp.colors || (sp.colors = {}), D = K.DEFAULT.colors, col = k => hex(pc[k] || D[k]);
        g.fillStyle = col('grass1'); g.fillRect(0, 0, 512, 512); msg.textContent = v.ok ? 'Lap length ' + v.length + '. Drag a point to bend the road, click empty grass to add a point, double-click a point to remove it.' : '⚠ ' + v.problems.join(' ');
        msg.style.color = v.ok ? '' : '#ff9a6b';
        const toC = q => [q[0] / 2, q[1] / 2];
        if (sp.points.length >= 4) { try { const P2 = K.path(sp); g.strokeStyle = col('kerbB'); g.lineWidth = sp.width / 2 + 3; g.lineJoin = 'round'; g.beginPath(); P2.dense.forEach((q, i) => i ? g.lineTo(q[0] / 2, q[1] / 2) : g.moveTo(q[0] / 2, q[1] / 2)); g.closePath(); g.stroke();
            g.strokeStyle = col('road1'); g.lineWidth = sp.width / 2 - 2; g.stroke();
            (sp.boosts || []).forEach(b => { const w = P2.wps[b]; if (w) { g.fillStyle = col('boost1'); g.fillRect(w[0] / 2 - 5, w[1] / 2 - 5, 10, 10); } });
            const w0 = P2.wps[0]; g.fillStyle = '#fff'; g.fillRect(w0[0] / 2 - 6, w0[1] / 2 - 2, 12, 4); } catch (e) { } }
        sp.points.forEach((q, i) => { const c = toC(q); g.fillStyle = i === 0 ? '#ffd23f' : '#ff4a4a'; g.beginPath(); g.arc(c[0], c[1], 7, 0, 7); g.fill(); g.strokeStyle = '#000'; g.lineWidth = 1; g.stroke(); });
    };
    let drag = -1; const pos = e => { const r = cv.getBoundingClientRect(); return [Math.round((e.clientX - r.left) / r.width * 1024), Math.round((e.clientY - r.top) / r.height * 1024)]; };
    const near = q => sp.points.findIndex(p => Math.hypot(p[0] - q[0], p[1] - q[1]) < 28);
    const clampP = q => [Math.max(100, Math.min(930, q[0])), Math.max(100, Math.min(930, q[1]))];
    cv.onpointerdown = e => { const q = pos(e), i = near(q); if (i >= 0) { drag = i; cv.setPointerCapture(e.pointerId); } else if (sp.points.length < 20) { /* insert next to the closest segment */ let best = 0, bd = 1e9; sp.points.forEach((p, k) => { const n = sp.points[(k + 1) % sp.points.length], m = [(p[0] + n[0]) / 2, (p[1] + n[1]) / 2], d = Math.hypot(m[0] - q[0], m[1] - q[1]); if (d < bd) { bd = d; best = k; } }); sp.points.splice(best + 1, 0, clampP(q)); drag = best + 1; cv.setPointerCapture(e.pointerId); touch(); draw(); } };
    cv.onpointermove = e => { if (drag < 0) return; sp.points[drag] = clampP(pos(e)); touch(); draw(); };
    cv.onpointerup = () => { drag = -1; };
    cv.ondblclick = e => { const i = near(pos(e)); if (i >= 0 && sp.points.length > 6) { sp.points.splice(i, 1); touch(); draw(); } };
    const colRow = el('div', { class: 'row wrap' });
    [['grass1', 'Grass'], ['grass2', 'Grass 2'], ['road1', 'Road'], ['road2', 'Road 2'], ['kerbA', 'Kerb'], ['kerbB', 'Kerb 2'], ['dash', 'Centre line'], ['boost1', 'Boost pad'], ['boost2', 'Boost 2'], ['wall1', 'Wall'], ['wall2', 'Wall 2'], ['line1', 'Start line'], ['line2', 'Start line 2']].forEach(([k, n]) => {
        colRow.append(el('label', {}, n + ' ', el('input', { type: 'color', 'data-circuit-col': k, value: hex((sp.colors || {})[k] || K.DEFAULT.colors[k]), oninput: e => { (sp.colors = sp.colors || {})[k] = unhex(e.target.value); if (k === 'grass1') { C.design = C.design || {}; C.design.grass = sp.colors.grass1; } touch(); draw(); } })));
    });
    const bsel = el('div', { class: 'row wrap' }, el('b', {}, 'Boost pads at waypoints: '), ...[0, 1, 2].map(n => el('label', {}, '#' + (n + 1) + ' ', dsgNum((sp.boosts || [])[n] == null ? 0 : sp.boosts[n], 0, 63, 1, v => { sp.boosts = sp.boosts || []; sp.boosts[n] = v; touch(); draw(); }, 52))));
    wrap.append(el('b', {}, '🏁 SNES circuit — draw the real Mode 7 track'),
        el('p', { class: 'hint' }, 'This circuit is built into the exported SNES kart ROM: the road picture, the walls, the boost pads, the start line and the lanes the rivals drive. Yellow point = start. Laps, rivals, speed class and title are in the Arcade tab.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Road width ', dsgNum(sp.width, 30, 64, 1, v => { sp.width = v; touch(); draw(); }, 52)),
            el('button', { class: 'alt', onclick: () => { C.snesCircuit = JSON.parse(JSON.stringify(K.DEFAULT)); touch(); renderAll(); } }, 'Reset to the shipped circuit'),
            el('button', { class: 'alt', 'data-circuit-random': '1', onclick: () => { const c0 = sp.colors; C.snesCircuit = K.random((Math.random() * 1e9) | 0); C.snesCircuit.colors = c0; touch(); renderAll(); } }, '🎲 Random circuit')),
        bsel, colRow, cv, msg); draw(); return wrap;
}
function raceDesignTab(main) {
    if (P.arcade && P.arcade.mode === 'kartparty') return kartDesignTab(main);
    const A = P.arcade; A.cfg = A.cfg || {}; if (!A.cfg.design || !A.cfg.design.track) A.cfg.design = NRArcade.RACE_DESIGN(); const D = A.cfg.design, box = el('div', { class: 'pane' });
    box.append(el('h2', {}, '🏁 Track designer'), el('p', { class: 'hint' }, 'Build the track as sections: how long each is and how hard it bends (negative = left, positive = right). Up to 16 sections. The lap counter, time limit and rival cars are in the Arcade tab.'));
    if (P.console === 'snes') box.append(snesCircuitPanel(A));
    box.append(
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { const g = D.grass; A.cfg.design = NRArcade.RACE_DESIGN(); A.cfg.design.grass = g; dirty = true; renderAll(); } }, 'Reset to the starter track'), el('button', { class: 'alt', onclick: () => { D.track = [{ len: 6, curve: 0 }]; dirty = true; renderAll(); } }, 'Straight road'),
            el('label', {}, 'Grass ', el('input', { type: 'color', value: '#' + (D.grass || [42, 138, 42]).map(v => v.toString(16).padStart(2, '0')).join(''), onchange: e => { const v = e.target.value; D.grass = [1, 3, 5].map(i => parseInt(v.slice(i, i + 2), 16)); dirty = true; renderAll(); } }))));
    const tt = el('table', { class: 'tbl' }, el('tr', {}, ...['#', 'Length', 'Bend (-6 left … 6 right)', ''].map(h => el('th', {}, h))));
    D.track.forEach((q, i) => tt.append(el('tr', {}, el('td', {}, String(i + 1)), el('td', {}, dsgNum(q.len, 1, 20, 1, v => q.len = v)), el('td', {}, el('input', { type: 'range', min: -6, max: 6, value: q.curve, onchange: e => { q.curve = +e.target.value; dirty = true; renderAll(); } }), ' ' + q.curve),
        el('td', {}, el('button', { class: 'alt', onclick: () => { D.track.splice(i + 1, 0, { len: q.len, curve: q.curve }); dirty = true; renderAll(); } }, 'Duplicate'), D.track.length > 1 ? el('button', { class: 'alt', onclick: () => { D.track.splice(i, 1); dirty = true; renderAll(); } }, 'Remove') : ''))));
    box.append(tt, D.track.length < 16 ? el('button', { class: 'alt', onclick: () => { D.track.push({ len: 3, curve: 0 }); dirty = true; renderAll(); } }, '+ Add section') : '');
    const cv = el('canvas', { width: 400, height: 400, style: 'width:100%;max-width:400px;border:1px solid #444;border-radius:6px;background:#1b3a1b' }), g = cv.getContext('2d'); let x = 200, y = 360, a = -Math.PI / 2; g.strokeStyle = '#999'; g.lineWidth = 10; g.beginPath(); g.moveTo(x, y);
    for (const q of D.track) for (let k = 0; k < q.len * 4; k++) { a += q.curve * .006; x += Math.cos(a) * 3; y += Math.sin(a) * 3; g.lineTo(x, y); } g.stroke(); box.append(el('div', { class: 'hint' }, 'Top-down sketch of the road (a straight-ahead view in the game, not a loop).'), cv);
    main.append(box);
}
/* ---------------------------------------------------------------- kart racing: the arcade kart racing / road-trip menu, cups, cars and track looks */
function kartDesignTab(main) {
    const A = P.arcade, C = A.cfg = A.cfg || {}, DEF = NRArcade.DEFAULTS.kartparty, box = el('div', { class: 'pane' });
    const mode = C.mode || DEF.mode, cupIdx = Math.max(0, Math.min(3, C.cup | 0)), cup = NRArcade.KART_CUPS[cupIdx], trackIdx = Math.max(0, Math.min(3, C.track | 0)), track = cup.tracks[trackIdx];
    const set = (k, v) => { C[k] = v; dirty = true; renderAll(); };
    box.append(el('h2', {}, '🏁 Kart racing — menus, cups and cars'),
        el('p', { class: 'hint' }, 'This engine mixes arcade kart racing with the road-trip series. Build the menu the player sees: Quick Race, a four-race Grand Prix with points and a podium, or a solo Time Trial. Pick the cup, the speed class, the car, the camera, the laps, the rivals and the weapons. Everything here is played in the studio and the PC / Xbox export; a console ROM uses its own prebuilt racing engine.'));
    box.append(el('div', { class: 'row wrap' }, ...[
        ['Race mode', el('select', { onchange: e => set('mode', e.target.value) }, ...[['quick', 'Quick race (one track)'], ['gp', 'Grand Prix (4 tracks, points)'], ['timetrial', 'Time trial (solo, best lap)']].map(([v, n]) => { const o = el('option', { value: v }, n); if (mode === v) o.selected = true; return o; }))],
        ['Cup', el('select', { onchange: e => { C.cup = +e.target.value; C.track = 0; dirty = true; renderAll(); } }, ...NRArcade.KART_CUPS.map((c, i) => { const o = el('option', { value: i }, c.name); if (i === cupIdx) o.selected = true; return o; }))],
        ['Track', el('select', { onchange: e => set('track', +e.target.value) }, ...cup.tracks.map((t, i) => { const o = el('option', { value: i }, t.name); if (i === trackIdx) o.selected = true; return o; }))],
        ['Speed class', el('select', { onchange: e => set('cc', +e.target.value) }, ...[1, 2, 3].map(v => { const o = el('option', { value: v }, ['50cc', '100cc', '150cc'][v - 1]); if ((C.cc | 0 || 2) === v) o.selected = true; return o; }))],
        ['Vehicle', el('select', { onchange: e => set('vehicle', e.target.value) }, ...(typeof NRDrive !== 'undefined' ? NRDrive.VEHICLES : [{ id: 'kart', name: 'Go-kart' }]).map(v => { const o = el('option', { value: v.id }, v.name + ' · ' + v.cls); if ((C.vehicle || 'kart') === v.id) o.selected = true; return o; }))],
        ['Camera', el('select', { onchange: e => set('camera', e.target.value) }, ...(typeof NRDrive !== 'undefined' ? NRDrive.VIEWS : [{ id: 'chase', name: '3rd person' }]).map(v => { const o = el('option', { value: v.id }, v.name); if ((C.camera || 'chase') === v.id) o.selected = true; return o; }))],
        ['Handling', el('select', { onchange: e => set('handling', e.target.value) }, ...(typeof NRDrive !== 'undefined' ? NRDrive.PRESETS : [{ id: 'kart', name: 'Kart' }]).map(v => { const o = el('option', { value: v.id }, v.name); if ((C.handling || 'kart') === v.id) o.selected = true; return o; }))],
        ['Laps', dsgNum(C.laps || 3, 1, 9, 1, v => set('laps', v), 50)],
        ['CPU rivals', dsgNum(C.cpus == null ? 3 : C.cpus, 0, 3, 1, v => set('cpus', v), 50)],
        ['CPU skill', el('select', { onchange: e => set('skill', +e.target.value) }, ...[['0', 'Mixed'], ['1', 'Racer'], ['2', 'Ace']].map(([v, n]) => { const o = el('option', { value: +v }, n); if ((C.skill | 0) === +v) o.selected = true; return o; }))],
        ['Items', el('label', {}, el('input', { type: 'checkbox', checked: C.items !== 0, onchange: e => set('items', e.target.checked ? 1 : 0) }), ' On')],
        ['Drift & mini-turbo', el('label', {}, el('input', { type: 'checkbox', checked: C.drift !== 0, onchange: e => set('drift', e.target.checked ? 1 : 0) }), ' On')],
        ['Track palette', el('label', {}, el('input', { type: 'checkbox', checked: C.themeMode === 'global', onchange: e => {
            C.themeMode = e.target.checked ? 'global' : 'tracks';
            if (e.target.checked) C.theme = Object.assign({}, (typeof NRPresets !== 'undefined' ? NRPresets.theme(P) : {}), C.theme || {});
            dirty = true; renderAll();
        } }), ' Use one palette on every track')]
    ].map(([l, c]) => el('label', {}, l + ' ', c))));
    box.append(el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { A.cfg = Object.assign({}, NRArcade.DEFAULTS.kartparty); dirty = true; renderAll(); } }, 'Reset every racing option'),
        el('span', { class: 'hint' }, 'Menu controls: Up/Down pick a row, Left/Right change it, Z starts. In a race, hold brake + steer to drift; release for a mini-turbo.')));

    /* ---- the car roster: real numbers, editable down to the handling ---- */
    if (typeof NRDrive !== 'undefined') {
        const tt = el('table', { class: 'tbl' }, el('tr', {}, ...['Vehicle', 'Class', 'Top', 'Accel', 'Handling', 'Weight', 'Body colour', ''].map(h => el('th', {}, h))));
        NRDrive.VEHICLES.forEach(v => {
            const base = NRDrive.stats(v.id, C.handling || 'kart'), T = (C.tuning = C.tuning || {})[v.id] = C.tuning[v.id] || {};
            const val = (k, st) => el('input', { type: 'number', min: 0, max: k === 'top' ? 99 : 1, step: st, value: T[k] == null ? +base[k].toFixed(3) : T[k], style: 'width:62px', onchange: e => { T[k] = +e.target.value; dirty = true; } });
            tt.append(el('tr', {}, el('td', {}, el('b', {}, v.name)), el('td', {}, v.cls), el('td', {}, val('top', .1)), el('td', {}, val('accel', .001)), el('td', {}, val('handling', .001)), el('td', {}, val('weight', .05)),
                el('td', {}, el('input', { type: 'color', value: '#' + (v.body || [200, 80, 80]).map(x => x.toString(16).padStart(2, '0')).join(''), onchange: e => { C.carColors = C.carColors || {}; C.carColors[v.id] = e.target.value; dirty = true; } })),
                el('td', {}, el('button', { class: 'mini alt', onclick: () => { C.vehicle = v.id; dirty = true; renderAll(); } }, (C.vehicle || 'kart') === v.id ? 'In use' : 'Use'))));
        });
        box.append(el('h3', {}, 'Car roster'), tt, el('p', { class: 'hint' }, 'Top, acceleration and handling are the values the kart uses (before the speed class). Leave a field alone and the roster default is used. Body colour tints the car in the 3D platformers; the kart draws its own colour per player.'));
        const cc = el('div', { class: 'row wrap' }, el('b', {}, 'Player colours '));
        for (let i = 0; i < 4; i++) cc.append(el('label', {}, 'P' + (i + 1) + ' ', el('input', { type: 'color', value: (C.playerColors && C.playerColors[i]) || ['#ff5a3a', '#f5d63a', '#ff6ad0', '#3aeee0'][i], onchange: e => { C.playerColors = C.playerColors || []; C.playerColors[i] = e.target.value; dirty = true; } })));
        box.append(cc);
    }

    /* ---- the four tracks in the selected cup, with their own look ---- */
    const cupFull = NRArcade.kartCup(cup.id, C);
    box.append(el('h3', {}, cup.name + ' — track looks'));
    cupFull.tracks.forEach((t, i) => {
        const key = cup.id + ':' + i, ed = (C.trackEdits = C.trackEdits || {})[key] = C.trackEdits[key] || {};
        ed.env = ed.env || {}; const env = t.env || {};
        const rgb = e => [1, 3, 5].map(j => parseInt(String(e.target.value).slice(j, j + 2), 16));
        box.append(el('div', { class: 'gfxpanel' }, el('div', { class: 'row wrap' }, el('b', {}, (i + 1) + '. '), el('label', {}, 'Name ', el('input', { value: t.name, style: 'width:140px', onchange: e => { ed.name = e.target.value.slice(0, 24); dirty = true; renderAll(); } })),
            el('label', {}, 'Seed ', el('input', { type: 'number', value: t.seed, style: 'width:70px', onchange: e => { ed.seed = +e.target.value || 1; dirty = true; renderAll(); } })),
            el('label', {}, 'Sky ', el('input', { type: 'color', value: NRPresets ? NRPresets.hex(env.sky) : '#468cff', onchange: e => { ed.env.sky = rgb(e); dirty = true; } })),
            el('label', {}, 'Ground ', el('input', { type: 'color', value: NRPresets ? NRPresets.hex(env.ground) : '#2e8c34', onchange: e => { ed.env.ground = rgb(e); dirty = true; } })),
            el('label', {}, 'Road ', el('input', { type: 'color', value: NRPresets ? NRPresets.hex(env.road) : '#6c6c76', onchange: e => { ed.env.road = rgb(e); dirty = true; } })),
            el('label', {}, 'Accent ', el('input', { type: 'color', value: NRPresets ? NRPresets.hex(env.accent) : '#ffd23c', onchange: e => { ed.env.accent = rgb(e); ed.env.kerb = rgb(e); dirty = true; } })),
            el('button', { class: 'mini alt', onclick: () => { C.track = i; dirty = true; renderAll(); } }, trackIdx === i ? 'In use' : 'Use'))));
    });
    /* top-down sketch of the selected track */
    const Tk = NRArcade.kartTrack(track.seed), pv = el('canvas', { width: 300, height: 200, style: 'width:100%;max-width:440px;border:1px solid #444;border-radius:6px;background:#12203a' }), pg = pv.getContext('2d');
    const xs = Tk.line.map(p => p[0]), ys = Tk.line.map(p => p[1]), mnx = Math.min(...xs), mxx = Math.max(...xs), mny = Math.min(...ys), mxy = Math.max(...ys), sc = Math.min(280 / Math.max(1, mxx - mnx), 180 / Math.max(1, mxy - mny));
    pg.strokeStyle = NRPresets ? NRPresets.hex(track.env.accent) : '#ffd23c'; pg.lineWidth = 5; pg.lineCap = 'round'; pg.beginPath();
    Tk.line.forEach((p, i) => { const X = 10 + (p[0] - mnx) * sc, Y = 10 + (p[1] - mny) * sc; i ? pg.lineTo(X, Y) : pg.moveTo(X, Y); }); pg.stroke();
    box.append(el('h3', {}, 'Track preview'), el('p', { class: 'hint' }, track.name + ' · ' + cup.name + ' · seed ' + track.seed + '. Change the seed for a different circuit shape.'), pv, el('p', { class: 'hint' }, 'The preview is the real road the engine builds. The palette above colours its sky, ground and tarmac; the Style lab can repaint all 16 tracks at once.'));
    main.append(box);
}
function brawlerDesignTab(main) {
    const A = P.arcade; A.cfg = A.cfg || {}; if (!A.cfg.design || !A.cfg.design.types) A.cfg.design = NRArcade.BRAWLER_DESIGN(); const D = A.cfg.design, box = el('div', { class: 'pane' });
    box.append(el('h2', {}, '👊 Stage designer (beat-em-up)'), el('p', { class: 'hint' }, 'Design your fighters and the order they come at you. Waves play one after another; the next starts when the last is beaten. Up to 4 enemy types and 16 waves (8 fighters per wave).'),
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { A.cfg.design = NRArcade.BRAWLER_DESIGN(); dirty = true; renderAll(); } }, 'Reset to the starter stage')));
    const colors = [[0, 'Default'], [1, 'Yellow'], [2, 'Green'], [3, 'Purple'], [4, 'White']];
    const tt = el('table', { class: 'tbl' }, el('tr', {}, ...['Fighter', 'HP', 'Speed', 'Damage', 'Score', 'Colour', ''].map(h => el('th', {}, h))));
    D.types.forEach((t, i) => tt.append(el('tr', {}, el('td', {}, el('input', { value: t.name, style: 'width:90px', onchange: e => { t.name = e.target.value.slice(0, 12); dirty = true; renderAll(); } })), el('td', {}, dsgNum(t.hp, 1, 60, 1, v => t.hp = v)), el('td', {}, dsgNum(t.speed, .5, 2.5, .1, v => t.speed = v)), el('td', {}, dsgNum(t.dmg, 1, 9, 1, v => t.dmg = v)), el('td', {}, dsgNum(t.score, 10, 2500, 10, v => t.score = v, 70)), el('td', {}, dsgSel(colors, t.color, v => { t.color = +v; dirty = true; })),
        el('td', {}, D.types.length > 1 ? el('button', { class: 'alt', onclick: () => { D.types.splice(i, 1); D.waves.forEach(w => { if (w.type >= D.types.length) w.type = 0; else if (w.type > i) w.type--; }); dirty = true; renderAll(); } }, 'Remove') : ''))));
    box.append(el('h3', {}, 'Fighters'), tt, D.types.length < 4 ? el('button', { class: 'alt', onclick: () => { D.types.push({ name: 'Fighter ' + (D.types.length + 1), hp: 3, speed: 1, dmg: 1, score: 50, color: D.types.length }); dirty = true; renderAll(); } }, '+ Add fighter') : '');
    const wt = el('table', { class: 'tbl' }, el('tr', {}, ...['Wave', 'Fighter', 'How many', 'Comes from', ''].map(h => el('th', {}, h))));
    D.waves.forEach((w, i) => wt.append(el('tr', {}, el('td', {}, String(i + 1)), el('td', {}, dsgSel(D.types.map((t, k) => [k, t.name]), w.type, v => { w.type = +v; dirty = true; })), el('td', {}, dsgNum(w.n, 1, 8, 1, v => w.n = v)), el('td', {}, dsgSel([[0, 'Right'], [1, 'Left'], [2, 'Both sides']], w.side, v => { w.side = +v; dirty = true; })), el('td', {}, el('button', { class: 'alt', onclick: () => { D.waves.splice(i, 1); dirty = true; renderAll(); } }, 'Remove')))));
    const bs = D.boss = D.boss || { hp: 30, dmg: 3 };
    box.append(el('h3', {}, 'Waves'), wt, D.waves.length < 16 ? el('button', { class: 'alt', onclick: () => { D.waves.push({ type: 0, n: 3, side: 2 }); dirty = true; renderAll(); } }, '+ Add wave') : '',
        el('h3', {}, 'Boss'), el('div', { class: 'row wrap' }, el('label', {}, 'HP ', dsgNum(bs.hp, 1, 250, 5, v => bs.hp = v)), el('label', {}, 'Damage ', dsgNum(bs.dmg, 1, 9, 1, v => bs.dmg = v)), el('label', {}, el('input', { type: 'checkbox', checked: !!A.cfg.boss, onchange: e => { A.cfg.boss = e.target.checked ? 1 : 0; dirty = true; } }), ' Boss at the end')));
    main.append(box);
}
function dsgColor(v, fn) { return el('input', { type: 'color', value: v, onchange: e => { fn(e.target.value); dirty = true; renderAll(); } }); }
function dsgRange(v, mn, mx, st, fn) { return el('span', {}, el('input', { type: 'range', min: mn, max: mx, step: st, value: v, onchange: e => { fn(+e.target.value); dirty = true; renderAll(); } }), ' ' + (+v).toFixed(2)); }
function basketballDesignTab(main) {
    const A = P.arcade; A.cfg = A.cfg || {};
    const DEF = NRArcade.BASKETBALL_DESIGN();
    if (!A.cfg.design || !A.cfg.design.home) A.cfg.design = DEF;
    const D = A.cfg.design;
    for (const side of ['home', 'away']) {
        const base = DEF[side], T = D[side] = Object.assign({}, base, D[side] || {});
        T.players = (Array.isArray(T.players) ? T.players : []).slice(0, 4).map((p, i) => Object.assign({}, base.players[i % base.players.length], p));
        while (T.players.length < 2) T.players.push(Object.assign({}, base.players[T.players.length]));
    }
    D.hidden = (Array.isArray(D.hidden) ? D.hidden : DEF.hidden).map((h, i) => Object.assign({}, DEF.hidden[i % DEF.hidden.length], h));
    D.scores = Array.isArray(D.scores) ? D.scores : [];
    const box = el('div', { class: 'pane' });
    const rule = (k, label, mn, mx, def, sub) => el('label', {}, label + ' ', dsgNum(sub ? ((A.cfg[sub] || {})[k] == null ? def : A.cfg[sub][k]) : (A.cfg[k] == null ? def : A.cfg[k]), mn, mx, 1, v => { if (sub) { A.cfg[sub] = A.cfg[sub] || {}; A.cfg[sub][k] = v; } else A.cfg[k] = v; }, 52));
    const call = (k, label, def) => el('label', {}, label + ' ', el('input', { type: 'text', maxlength: 12, 'data-callout': k, value: (A.cfg.callouts || {})[k] || def, style: 'width:110px', oninput: e => { A.cfg.callouts = A.cfg.callouts || {}; A.cfg.callouts[k] = e.target.value; dirty = true; } }));
    const rules = el('div', { class: 'gfxpanel' }, el('b', {}, '📏 Game rules (exported into the SNES basketball ROM)'),
        el('div', { class: 'row wrap' }, rule('basket', 'Basket points', 1, 9, 2, 'points'), rule('three', 'Three points', 1, 9, 3, 'points'), rule('dunk', 'Dunk points', 1, 9, 2, 'points'), rule('shotClock', 'Shot clock (s)', 5, 60, 24), rule('overtime', 'Overtime (s)', 5, 120, 20), rule('threeDistance', 'Three-point distance', 40, 200, 120), rule('dunkRange', 'Dunk range', 10, 120, 38)),
        el('div', { class: 'row wrap' }, call('dunk', 'Dunk call-out', 'SLAM DUNK!'), call('basket', 'Basket call-out', 'SWISH!'), call('three', 'Three call-out', 'SWISH THREE!')),
        el('p', { class: 'hint' }, 'Player names, speed, shooting and defence below also go into the SNES ROM (first two players of each team). The player look and the secret characters are the PC game art and are not drawn by the SNES engine.'));
    box.append(el('h2', {}, '🏀 Team builder (street basketball)'),
        el('p', { class: 'hint' }, 'Build the two teams and their secret characters. Every player has nine ratings, a skin tone, hair and a look; colour the jerseys, trim and shorts; then play the court preview below. The baskets are in the top-left and top-right corners, and the ball, players, passes, blocks, dunks and celebrations are drawn by the game.'));
    if (P.console === 'snes') box.append(el('div', { class: 'gfxpanel' }, el('b', {}, 'SNES export'), el('p', { class: 'hint' }, 'The SNES ROM reads each team\'s jersey, trim, shorts and first player\'s skin tone, the court wood colour and the title. Player names, the nine ratings, secret characters and the initials board are the built-in 2-on-2 set there; export the PC build to play with all of them.')));
    box.append(
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { A.cfg.design = NRArcade.BASKETBALL_DESIGN(); dirty = true; renderAll(); } }, 'Reset to the starter teams'),
            el('label', {}, 'Court ', dsgColor(D.court || '#c8905a', v => D.court = v))));
    const lookPicker = (cur, fn) => el('select', { onchange: e => { fn(e.target.value); dirty = true; renderAll(); } },
        ...NRArcade.BASKETBALL_LOOKS.map(l => { const o = el('option', { value: l.id }, l.name); if ((cur || 'human') === l.id) o.selected = true; return o; }));
    const statSpecs = [['speed', 'Speed', .6, 1.5], ['shooting', 'Shooting', .5, 1.5], ['three', '3-point', .5, 1.5], ['dunk', 'Dunk', 0, 1.5],
        ['passing', 'Passing', .4, 1.6], ['blocking', 'Blocking', .4, 1.6], ['stealing', 'Stealing', .4, 1.6], ['defense', 'Defense', .4, 1.6], ['stamina', 'Stamina', .5, 1.6]];
    const stats = p => el('details', { open: '' }, el('summary', {}, 'Ability ratings'),
        el('div', { class: 'row wrap' }, ...statSpecs.map(([k, l, mn, mx]) => el('label', {}, l + ' ', dsgRange(p[k] == null ? 1 : p[k], mn, mx, .05, v => p[k] = v)))));
    const playerCard = (p, team, i) => el('div', { class: 'gfxpanel' },
        el('div', { class: 'row wrap' }, el('b', {}, 'Player ' + (i + 1)), el('label', {}, 'Name ', el('input', { value: p.name || '', maxlength: 12, style: 'width:110px', onchange: e => { p.name = e.target.value.slice(0, 12); dirty = true; } })),
            el('label', {}, 'Look ', lookPicker(p.look, v => p.look = v)), el('label', {}, 'Skin ', dsgColor(p.skin || '#d9a37a', v => p.skin = v)), el('label', {}, 'Hair ', dsgColor(p.hair || '#241a12', v => p.hair = v))),
        stats(p));
    for (const [key, label] of [['home', 'Your team'], ['away', 'Rivals']]) {
        const T = D[key];
        box.append(el('h3', {}, label), el('div', { class: 'row wrap' },
            el('label', {}, 'Team name ', el('input', { value: T.name || '', style: 'width:110px', maxlength: 14, onchange: e => { T.name = e.target.value.slice(0, 14); dirty = true; } })),
            el('label', {}, 'Jersey ', dsgColor(T.color || '#f58a42', v => T.color = v)), el('label', {}, 'Trim ', dsgColor(T.trim || '#ffffff', v => T.trim = v)),
            el('label', {}, 'Shorts ', dsgColor(T.shorts || '#222222', v => T.shorts = v))));
        T.players.forEach((p, i) => box.append(playerCard(p, key, i)));
    }
    box.append(el('h3', {}, 'Secret characters'), el('p', { class: 'hint' }, 'These do not look like basketball players. Set what unlocks each one, then it joins your team in later games. Unlock conditions are checked when the final buzzer goes.'),
        ...D.hidden.map((h, i) => el('div', { class: 'gfxpanel' },
            el('div', { class: 'row wrap' }, el('b', {}, 'Secret ' + (i + 1)), el('label', {}, 'Name ', el('input', { value: h.name || '', maxlength: 12, style: 'width:100px', onchange: e => { h.name = e.target.value.slice(0, 12); dirty = true; } })),
                el('label', {}, 'Look ', lookPicker(h.look, v => h.look = v)),
                el('label', {}, 'Unlock ', el('select', { onchange: e => { h.unlock = e.target.value; dirty = true; renderAll(); } }, ...[['dunks', 'Dunks'], ['score', 'Team score'], ['blocks', 'Blocks'], ['steals', 'Steals'], ['win', 'Win by']].map(([v, n]) => { const o = el('option', { value: v }, n); if (h.unlock === v) o.selected = true; return o; }))),
                el('label', {}, 'Need ', el('input', { type: 'number', min: 1, max: 40, value: h.need || 1, style: 'width:56px', onchange: e => { h.need = Math.max(1, Math.min(40, +e.target.value)); dirty = true; } })),
                el('label', {}, el('input', { type: 'checkbox', ...(h.unlocked ? { checked: '' } : {}), onchange: e => { h.unlocked = e.target.checked; dirty = true; } }), ' Unlocked')),
            el('div', { class: 'row wrap' }, el('label', {}, 'Skin ', dsgColor(h.skin || '#77d66a', v => h.skin = v)), el('label', {}, 'Jersey ', dsgColor(h.jersey || '#8a3ad8', v => h.jersey = v)), el('label', {}, 'Shorts ', dsgColor(h.shorts || '#2a1a4a', v => h.shorts = v))),
            stats(h))),
        el('div', { class: 'row wrap' }, D.hidden.length < 6 ? el('button', { class: 'alt', onclick: () => {
            const h = Object.assign({}, NRArcade.basketballHidden()[0], { id: 'secret' + (D.hidden.length + 1), name: 'Secret ' + (D.hidden.length + 1), unlocked: false });
            D.hidden.push(h); dirty = true; renderAll();
        } }, '+ Add secret character') : '', el('button', { class: 'alt', onclick: () => { D.hidden.forEach(h => h.unlocked = true); dirty = true; renderAll(); } }, 'Unlock all (test)'),
            el('button', { class: 'alt', onclick: () => { D.hidden.forEach(h => h.unlocked = false); dirty = true; renderAll(); } }, 'Lock all')));
    const hs = D.scores.slice().sort((a, b) => b.score - a.score).slice(0, 5);
    box.append(el('h3', {}, 'High scoreboard'), el('p', { class: 'hint' }, 'The game asks for three initials at the final buzzer. These scores are saved with the project; Clear starts a fresh board.'),
        hs.length ? el('table', { class: 'tbl' }, el('tr', {}, ...['#', 'Initials', 'Score', 'Result'].map(x => el('th', {}, x))), ...hs.map((row, i) => el('tr', {}, el('td', {}, String(i + 1)), el('td', {}, row.name), el('td', {}, String(row.score)), el('td', {}, row.win ? 'Win' : 'Loss')))) : el('p', { class: 'hint' }, 'No scores yet.'),
        D.scores.length ? el('button', { class: 'alt', onclick: () => { D.scores = []; dirty = true; renderAll(); } }, 'Clear scores') : '');
    const cv = el('canvas', { width: 320, height: 240, style: 'width:100%;max-width:520px;border:1px solid #444;border-radius:6px;image-rendering:pixelated;background:#161c2c' });
    try { const game = NRArcade.create('basketball', { design: D, seconds: 1 }, { seed: 1 }); game.draw(cv.getContext('2d')); } catch (e) { }
    box.append(el('h3', {}, 'Court preview'), cv, el('p', { class: 'hint' }, 'Baskets: top-left and top-right corners. Players are drawn with their skin, hair and jersey colours; pass, block, dunk and celebration poses are part of the game, not separate pictures.'));
    box.append(rules);
    main.append(box);
}

function baseballDesignTab(main) {
    const A = P.arcade; A.cfg = A.cfg || {}; if (!A.cfg.design || !A.cfg.design.pitcher) A.cfg.design = NRArcade.BASEBALL_DESIGN(); const D = A.cfg.design, box = el('div', { class: 'pane' });
    box.append(el('h2', {}, '⚾ Pitcher and ballpark designer'), el('p', { class: 'hint' }, 'Choose which pitches the pitcher throws, how often they are strikes and how fast, then colour the ballpark. Plays on PC, Xbox and the desktop window; the DS has no baseball engine yet.'),
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { A.cfg.design = NRArcade.BASEBALL_DESIGN(); dirty = true; renderAll(); } }, 'Reset'), el('label', {}, 'Your team ', el('input', { value: D.you, style: 'width:100px', onchange: e => { D.you = e.target.value.slice(0, 12); dirty = true; } })), el('label', {}, 'Rivals ', el('input', { value: D.cpu, style: 'width:100px', onchange: e => { D.cpu = e.target.value.slice(0, 12); dirty = true; } }))));
    const pt = D.pitcher; box.append(el('h3', {}, 'Pitcher'), el('div', { class: 'row wrap' }, ...[['fastball', 'Fastball'], ['curve', 'Curveball'], ['change', 'Changeup'], ['slider', 'Slider']].map(([k, n]) => el('label', {}, el('input', { type: 'checkbox', checked: !!pt.pitches[k], onchange: e => { pt.pitches[k] = e.target.checked; dirty = true; } }), ' ' + n))),
        el('div', { class: 'row wrap' }, el('label', {}, 'Strike rate ', dsgRange(pt.strikeRate, .3, .9, .02, v => pt.strikeRate = v)), el('label', {}, 'Speed ', dsgRange(pt.speed, .7, 1.4, .05, v => pt.speed = v))),
        el('h3', {}, 'Ballpark'), el('div', { class: 'row wrap' }, el('label', {}, 'Grass ', dsgColor(D.field.grass, v => D.field.grass = v)), el('label', {}, 'Sky ', dsgColor(D.field.sky, v => D.field.sky = v)), el('label', {}, 'Infield dirt ', dsgColor(D.field.dirt, v => D.field.dirt = v))));
    main.append(box);
}
const FD = { tool: '#' };
function fpsDesignTab(main) {
    const A = P.arcade; A.cfg = A.cfg || {}; if (!A.cfg.design || !A.cfg.design.map) A.cfg.design = NRArcade.FPS_DESIGN(); const D = A.cfg.design, box = el('div', { class: 'pane' }), N = Math.max(D.map.length, ...D.map.map(r => r.length)), C = 22;
    D.map = D.map.map(r => r.padEnd(N, '#')); while (D.map.length < N) D.map.push('#'.repeat(N));
    box.append(el('h2', {}, '🔫 First-person level designer'), el('p', { class: 'hint' }, 'Paint the level: walls, floor, enemies, health and ammo pickups, where you start, and the exit (PC; the DS level ends when every enemy is down). The edge is always wall. Up to 24 x 24, 16 enemies and 12 pickups on the DS.'));
    const tools = [['#', 'Wall'], ['.', 'Floor'], ['E', 'Enemy'], ['H', 'Health'], ['A', 'Ammo'], ['S', 'Start'], ['X', 'Exit']];
    box.append(el('div', { class: 'row wrap' }, ...tools.map(([k, n]) => el('button', { class: FD.tool === k ? 'go' : 'alt', onclick: () => { FD.tool = k; renderAll(); } }, n)), el('label', {}, 'Size ', dsgNum(N, 8, 24, 1, v => { const m = []; for (let y = 0; y < v; y++) m.push((D.map[y] || '').padEnd(v, '#').slice(0, v)); D.map = m; renderAll(); }, 50)),
        el('button', { class: 'alt', onclick: () => { A.cfg.design = NRArcade.FPS_DESIGN(); dirty = true; renderAll(); } }, 'Reset to the starter level'), el('button', { class: 'alt', onclick: () => { D.map = D.map.map((r, y) => r.split('').map((c, x) => x === 0 || y === 0 || x === N - 1 || y === N - 1 ? '#' : (c === 'S' ? 'S' : '.')).join('')); dirty = true; renderAll(); } }, 'Open room')));
    const cv = el('canvas', { width: N * C, height: N * C, style: 'border:1px solid #444;border-radius:4px;cursor:crosshair;max-width:100%' }), g = cv.getContext('2d'), COL = { '#': '#4a4f66', '.': '#14161f', E: '#ff4b4b', H: '#ff4b6b', A: '#ffd24a', S: '#4ae8ff', X: '#4ae87a' };
    D.map.forEach((r, y) => r.split('').forEach((c, x) => { g.fillStyle = COL[c] || COL['.']; g.fillRect(x * C, y * C, C - 1, C - 1); if ('EHASX'.includes(c)) { g.fillStyle = '#000'; g.font = 'bold 12px sans-serif'; g.fillText(c, x * C + 6, y * C + 15); } }));
    const count = ch => D.map.join('').split(ch).length - 1;
    cv.onclick = e => { const r = cv.getBoundingClientRect(), x = Math.floor((e.clientX - r.left) / r.width * N), y = Math.floor((e.clientY - r.top) / r.height * N); if (x < 0 || y < 0 || x >= N || y >= N) return; if (x === 0 || y === 0 || x === N - 1 || y === N - 1) return;
        let t = FD.tool; if (t === 'S' || t === 'X') D.map = D.map.map(r => r.replace(t, '.')); const row = D.map[y].split(''); row[x] = t; D.map[y] = row.join(''); dirty = true; renderAll(); };
    box.append(cv, el('div', { class: 'hint' }, count('E') + ' enemies · ' + count('H') + ' health · ' + count('A') + ' ammo' + (count('S') ? '' : ' · no start set') + (count('E') > 16 ? ' · the DS holds 16 enemies' : '')));
    main.append(box);
}
function railDesignTab(main) {
    const A = P.arcade; A.cfg = A.cfg || {}; if (!A.cfg.design || !A.cfg.design.waves) A.cfg.design = NRArcade.RAIL_DESIGN(); const D = A.cfg.design, box = el('div', { class: 'pane' });
    box.append(el('h2', {}, '🎯 Rail shooter designer'), el('p', { class: 'hint' }, 'Script each wave: how many gunmen, how many civilians walk through (shooting one costs a life), how tough and fast they are, and how often they fire. Then the boss and the look of the room. Plays on PC, Xbox and the desktop window; the DS has no rail-shooter engine yet.'),
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { A.cfg.design = NRArcade.RAIL_DESIGN(); dirty = true; renderAll(); } }, 'Reset to the starter script')));
    const tb = el('table', { class: 'tbl' }, el('tr', {}, ...['Wave', 'Gunmen', 'Civilians', 'Gunman HP', 'Speed', 'Fires every (frames)', ''].map(h => el('th', {}, h))));
    D.waves.forEach((w, i) => tb.append(el('tr', {}, el('td', {}, String(i + 1)), el('td', {}, dsgNum(w.grunts, 1, 14, 1, v => w.grunts = v)), el('td', {}, dsgNum(w.civilians, 0, 8, 1, v => w.civilians = v)), el('td', {}, dsgNum(w.hp, 1, 6, 1, v => w.hp = v)), el('td', {}, dsgNum(w.speed, .6, 1.8, .1, v => w.speed = v)), el('td', {}, dsgNum(w.fire, 40, 200, 10, v => w.fire = v, 70)),
        el('td', {}, D.waves.length > 1 ? el('button', { class: 'alt', onclick: () => { D.waves.splice(i, 1); dirty = true; renderAll(); } }, 'Remove') : ''))));
    const bs = D.boss = D.boss || { hp: 14, fire: 80 }, th = D.theme = D.theme || { wall: '#2b3b52', floor: '#1a2230', lines: '#3d5272' };
    box.append(el('h3', {}, 'Waves'), tb, D.waves.length < 12 ? el('button', { class: 'alt', onclick: () => { const l = D.waves[D.waves.length - 1]; D.waves.push(Object.assign({}, l)); dirty = true; renderAll(); } }, '+ Add wave (copy of the last)') : '',
        el('h3', {}, 'Boss'), el('div', { class: 'row wrap' }, el('label', {}, 'HP ', dsgNum(bs.hp, 1, 99, 1, v => bs.hp = v)), el('label', {}, 'Fires every (frames) ', dsgNum(bs.fire, 30, 200, 10, v => bs.fire = v))),
        el('h3', {}, 'Room'), el('div', { class: 'row wrap' }, el('label', {}, 'Wall ', dsgColor(th.wall, v => th.wall = v)), el('label', {}, 'Floor ', dsgColor(th.floor, v => th.floor = v)), el('label', {}, 'Grid lines ', dsgColor(th.lines, v => th.lines = v))));
    main.append(box);
}

/* Memory match: paint the card pictures (16x16, 15 colours + transparent). Pairs = number of cards. */
const MMD = { sel: 0, ci: 1 };
function memoryDesignTab(main) {
    const A = P.arcade; A.cfg = A.cfg || {}; if (!A.cfg.design) A.cfg.design = NRArcade.MEMORY_DESIGN(); const D = A.cfg.design, box = el('div', { class: 'pane' });
    if (MMD.sel >= D.cards.length) MMD.sel = 0;
    box.append(el('h2', {}, '🃏 Memory card designer'), el('p', { class: 'hint' }, 'Each card is a 16x16 picture; every card you add becomes a pair in the game (2 to 16). Pick a colour, then click or drag on the grid. Colour 0 is see-through.'),
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { A.cfg.design = NRArcade.MEMORY_DESIGN(); MMD.sel = 0; dirty = true; renderAll(); } }, 'Reset to the starter cards'), el('label', {}, 'Card back ', dsgColor(A.cfg.color || '#4ae87a', v => A.cfg.color = v))));
    const pal = el('div', { class: 'row wrap' }); D.pal.forEach((c, i) => pal.append(el('span', { style: 'display:inline-block;width:26px;height:26px;border:2px solid ' + (MMD.ci === i ? '#fff' : '#444') + ';background:' + (i ? c : 'repeating-conic-gradient(#888 0 25%,#555 0 50%) 0/10px 10px') + ';cursor:pointer', title: 'colour ' + i, onclick: () => { MMD.ci = i; renderAll(); } }), i ? dsgColor(c, v => D.pal[i] = v) : ''));
    box.append(el('h3', {}, 'Palette'), pal);
    const cv = el('canvas', { width: 320, height: 320, style: 'border:1px solid #444;image-rendering:pixelated;touch-action:none;cursor:crosshair' }), g = cv.getContext('2d'), card = D.cards[MMD.sel];
    const draw = () => { g.clearRect(0, 0, 320, 320); for (let k = 0; k < 256; k++) { const c = parseInt(card.px[k], 16) || 0, x = (k % 16) * 20, y = Math.floor(k / 16) * 20; g.fillStyle = c ? D.pal[c] : ((k % 16 + Math.floor(k / 16)) & 1 ? '#555' : '#666'); g.fillRect(x, y, 20, 20); } };
    let down = 0; const put = e => { const r = cv.getBoundingClientRect(), x = Math.floor((e.clientX - r.left) / r.width * 16), y = Math.floor((e.clientY - r.top) / r.height * 16); if (x < 0 || y < 0 || x > 15 || y > 15) return; const k = y * 16 + x; if (card.px[k] === MMD.ci.toString(16)) return; card.px = card.px.slice(0, k) + MMD.ci.toString(16) + card.px.slice(k + 1); dirty = true; draw(); };
    cv.onpointerdown = e => { down = 1; put(e); }; cv.onpointermove = e => { if (down) put(e); }; cv.onpointerup = cv.onpointerleave = () => { if (down) { down = 0; renderAll(); } }; draw();
    const list = el('div', { class: 'row wrap' }); D.cards.forEach((c, i) => { const t = el('canvas', { width: 32, height: 32, style: 'border:2px solid ' + (i === MMD.sel ? '#fff' : '#444') + ';cursor:pointer;image-rendering:pixelated;background:#666', onclick: () => { MMD.sel = i; renderAll(); } }), tg = t.getContext('2d'); for (let k = 0; k < 256; k++) { const v = parseInt(c.px[k], 16) || 0; if (v) { tg.fillStyle = D.pal[v]; tg.fillRect((k % 16) * 2, Math.floor(k / 16) * 2, 2, 2); } } list.append(t); });
    box.append(el('h3', {}, 'Cards (' + D.cards.length + ' pairs)'), list, el('div', { class: 'row wrap' }, el('label', {}, 'Name ', el('input', { value: card.name, style: 'width:110px', onchange: e => { card.name = e.target.value.slice(0, 12); dirty = true; } })),
        D.cards.length < 16 ? el('button', { class: 'alt', onclick: () => { D.cards.push({ name: 'Card ' + (D.cards.length + 1), px: '0'.repeat(256) }); MMD.sel = D.cards.length - 1; dirty = true; renderAll(); } }, 'Add card') : '',
        D.cards.length > 2 ? el('button', { class: 'alt', onclick: () => { D.cards.splice(MMD.sel, 1); MMD.sel = 0; dirty = true; renderAll(); } }, 'Remove this card') : '',
        el('button', { class: 'alt', onclick: () => { card.px = '0'.repeat(256); dirty = true; renderAll(); } }, 'Clear')), cv);
    main.append(box);
}


/* Maze chase: paint the maze (19 x 13). Walls, dots, big dots, the player start and the ghost start. */
const MZD = { tool: '#' };
function mazeDesignTab(main) {
    const A = P.arcade; A.cfg = A.cfg || {}; if (!A.cfg.design) A.cfg.design = NRArcade.MAZE_DESIGN(); const D = A.cfg.design, box = el('div', { class: 'pane' });
    const TOOLS = [['#', 'Wall', '#2a3cc8'], ['.', 'Dot', '#f5e6b0'], ['o', 'Big dot', '#ffffff'], [' ', 'Empty', '#111'], ['P', 'Player start', '#f5c542'], ['G', 'Ghost start', '#e84a4a']];
    const rows = D.rows.map(r => r.split('')), save = () => { D.rows = rows.map(r => r.join('')); dirty = true; };
    box.append(el('h2', {}, '🟡 Maze designer'), el('p', { class: 'hint' }, 'Pick a tool, then click or drag on the maze. You need exactly one player start and one ghost start, and every dot must be reachable. If the maze has a problem the game uses the built-in maze instead and the Export button explains why.'),
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { A.cfg.design = NRArcade.MAZE_DESIGN(); dirty = true; renderAll(); } }, 'Reset to the starter maze'), el('label', {}, 'Lives ', dsgNum(A.cfg.lives == null ? 3 : A.cfg.lives, 1, 9, 1, v => A.cfg.lives = v)), el('label', {}, 'Ghosts ', dsgNum(A.cfg.ghosts == null ? 3 : A.cfg.ghosts, 0, 3, 1, v => A.cfg.ghosts = v)), el('label', {}, 'Speed (frames per step, lower = faster) ', dsgNum(A.cfg.stepFrames || 9, 2, 20, 1, v => A.cfg.stepFrames = v)), el('label', {}, 'Big dot power (frames) ', dsgNum(A.cfg.powerFrames || 360, 60, 900, 30, v => A.cfg.powerFrames = v))));
    const tl = el('div', { class: 'row wrap' }); TOOLS.forEach(([ch, nm, col]) => tl.append(el('span', { style: 'display:inline-block;padding:4px 8px;margin:2px;cursor:pointer;border:2px solid ' + (MZD.tool === ch ? '#fff' : '#444') + ';background:' + col + ';color:' + (ch === '#' || ch === 'G' ? '#fff' : '#000'), onclick: () => { MZD.tool = ch; renderAll(); } }, nm)));
    const cv = el('canvas', { width: 19 * 24, height: 13 * 24, style: 'border:1px solid #444;touch-action:none;cursor:crosshair;margin-top:8px' }), g = cv.getContext('2d');
    const draw = () => { g.fillStyle = '#05050f'; g.fillRect(0, 0, cv.width, cv.height); for (let y = 0; y < 13; y++) for (let x = 0; x < 19; x++) { const c = rows[y][x], X = x * 24, Y = y * 24; if (c === '#') { g.fillStyle = '#2a3cc8'; g.fillRect(X + 1, Y + 1, 22, 22); } else if (c === '.') { g.fillStyle = '#f5e6b0'; g.fillRect(X + 10, Y + 10, 4, 4); } else if (c === 'o') { g.fillStyle = '#fff'; g.beginPath(); g.arc(X + 12, Y + 12, 7, 0, 7); g.fill(); } else if (c === 'P') { g.fillStyle = '#f5c542'; g.beginPath(); g.arc(X + 12, Y + 12, 10, 0, 7); g.fill(); } else if (c === 'G') { g.fillStyle = '#e84a4a'; g.fillRect(X + 3, Y + 3, 18, 18); } } };
    const status = el('p', {}), check = () => { const bad = NRArcade.mazeCheck(rows.map(r => r.join(''))); status.textContent = bad.length ? '⚠ ' + bad.join(' ') : '✔ Maze is playable: ' + rows.join('').split('').filter(c => c === '.' || c === 'o').length + ' dots.'; status.style.color = bad.length ? '#fc6' : '#7e7'; };
    let down = 0; const put = e => { const r = cv.getBoundingClientRect(), x = Math.floor((e.clientX - r.left) / r.width * 19), y = Math.floor((e.clientY - r.top) / r.height * 13); if (x < 0 || y < 0 || x > 18 || y > 12 || rows[y][x] === MZD.tool) return; if (MZD.tool === 'P' || MZD.tool === 'G') rows.forEach(rr => rr.forEach((c, i) => { if (c === MZD.tool) rr[i] = ' '; })); rows[y][x] = MZD.tool; save(); draw(); check(); };
    cv.onpointerdown = e => { down = 1; put(e); }; cv.onpointermove = e => { if (down) put(e); }; cv.onpointerup = cv.onpointerleave = () => { down = 0; }; draw(); check();
    box.append(tl, cv, status); main.append(box);
}

/* Falling blocks: draw the pieces (4x4 grid each, up to 12), pick colours, set how fast it speeds up. */
const FBD = { sel: 0 };
function fallingDesignTab(main) {
    const A = P.arcade; A.cfg = A.cfg || {}; if (!A.cfg.design) A.cfg.design = NRArcade.FALLING_DESIGN(); const D = A.cfg.design, box = el('div', { class: 'pane' }); if (FBD.sel >= D.pieces.length) FBD.sel = 0; const pc = D.pieces[FBD.sel];
    box.append(el('h2', {}, '🧩 Block piece designer'), el('p', { class: 'hint' }, 'Draw each falling piece on its 4x4 grid (click squares on and off). Pieces turn in 4 directions. Up to 12 pieces; the game picks them at random.'),
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { A.cfg.design = NRArcade.FALLING_DESIGN(); FBD.sel = 0; dirty = true; renderAll(); } }, 'Reset to the classic 7 pieces'),
            el('label', {}, 'Speeds up per line ', dsgNum(D.speedUp == null ? 1.2 : D.speedUp, 0, 6, .1, v => D.speedUp = v)), el('label', {}, 'Fastest (frames per step) ', dsgNum(D.fastest || 5, 2, 40, 1, v => D.fastest = v)),
            el('label', {}, 'Well width ', dsgNum(A.cfg.w || 10, 6, 14, 1, v => A.cfg.w = v, 50)), el('label', {}, 'Well height ', dsgNum(A.cfg.h || 18, 10, 22, 1, v => A.cfg.h = v, 50)), el('label', {}, 'Start speed ', dsgNum(A.cfg.startSpeed || 30, 6, 60, 1, v => A.cfg.startSpeed = v, 50)), el('label', {}, 'Lines to win ', dsgNum(A.cfg.goalLines || 20, 1, 99, 1, v => A.cfg.goalLines = v, 50))));
    const list = el('div', { class: 'row wrap' }); D.pieces.forEach((p, i) => { const t = el('canvas', { width: 32, height: 32, style: 'border:2px solid ' + (i === FBD.sel ? '#fff' : '#444') + ';cursor:pointer;background:#111', onclick: () => { FBD.sel = i; renderAll(); } }), g = t.getContext('2d'); g.fillStyle = p.color; for (let k = 0; k < 16; k++) if (p.cells[k] === '1') g.fillRect((k % 4) * 8, Math.floor(k / 4) * 8, 7, 7); list.append(t); });
    const grid = el('div', { style: 'display:grid;grid-template-columns:repeat(4,44px);gap:3px;margin:8px 0' }); for (let k = 0; k < 16; k++) grid.append(el('div', { style: 'width:44px;height:44px;cursor:pointer;border:1px solid #555;background:' + (pc.cells[k] === '1' ? pc.color : '#1a1a2a'), onclick: () => { pc.cells = pc.cells.slice(0, k) + (pc.cells[k] === '1' ? '0' : '1') + pc.cells.slice(k + 1); dirty = true; renderAll(); } }));
    box.append(el('h3', {}, 'Pieces (' + D.pieces.length + ')'), list, el('div', { class: 'row wrap' }, el('label', {}, 'Name ', el('input', { value: pc.name, style: 'width:110px', onchange: e => { pc.name = e.target.value.slice(0, 12); dirty = true; } })), el('label', {}, 'Colour ', dsgColor(pc.color, v => pc.color = v)),
        D.pieces.length < 12 ? el('button', { class: 'alt', onclick: () => { D.pieces.push({ name: 'Piece ' + (D.pieces.length + 1), cells: '0000011001100000', color: '#ffffff' }); FBD.sel = D.pieces.length - 1; dirty = true; renderAll(); } }, 'Add piece') : '',
        D.pieces.length > 1 ? el('button', { class: 'alt', onclick: () => { D.pieces.splice(FBD.sel, 1); FBD.sel = 0; dirty = true; renderAll(); } }, 'Remove this piece') : ''), grid);
    main.append(box);
}
