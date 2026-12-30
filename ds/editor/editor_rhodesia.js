/* editor_rhodesia.js - the C Squadron tab for Battle for Rhodesia: C Squadron.
 * Everything the DS campaign uses is edited here: missions (code, name, place, date, type, brief, historical note,
 * weapons, stealth, airstrikes, spawn, exfil, sky/ground), the 2D map (boxes, enemies, pickups, objectives with
 * drag/move/add/erase and undo/redo), the selected item's own fields, and the global weapon, enemy and title tables.
 * A live 3D view of the selected mission is drawn from the same packed data the DS ROM uses (NRRhodesia.packWOD/W3DW). */
(function () {
    'use strict';
    const RV = { mi: 0, sel: null, tool: '', undo: [], redo: [], cam: null, drag: null, lastMi: -1 };
    const R = () => (typeof NRRhodesia !== 'undefined' ? NRRhodesia : null);
    const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
    const snap = v => Math.round(v * 2) / 2;
    const rgbS = (c, a) => 'rgba(' + (c[0] | 0) + ',' + (c[1] | 0) + ',' + (c[2] | 0) + ',' + a + ')';
    const hexOf = c => '#' + c.map(v => clamp(Math.round(v), 0, 255).toString(16).padStart(2, '0')).join('');
    const rgbOf = h => [parseInt(h.slice(1, 3), 16) || 0, parseInt(h.slice(3, 5), 16) || 0, parseInt(h.slice(5, 7), 16) || 0];

    function ensure() {
        if (!P) return false; const r = R(); if (!r) return false;
        if (!P.rhodesia || !Array.isArray(P.rhodesia.missions) || !P.rhodesia.weapons || !P.rhodesia.enemies) P.rhodesia = r.defaults();
        if (!P.arcade || P.arcade.mode !== 'rhodesia') P.arcade = { mode: 'rhodesia', cfg: Object.assign({ title: P.rhodesia.title || 'BATTLE FOR RHODESIA: C SQUADRON', health: 100, shield: 0 }, (P.arcade && P.arcade.cfg) || {}) };
        if (!P.rhodesia.missions.length) P.rhodesia.missions.push(r.freshMission(0));
        if (RV.mi >= P.rhodesia.missions.length) RV.mi = P.rhodesia.missions.length - 1; if (RV.mi < 0) RV.mi = 0;
        return true;
    }
    function mission() { return P.rhodesia.missions[RV.mi]; }
    function pushUndo() { RV.undo.push(JSON.stringify(P.rhodesia.missions)); if (RV.undo.length > 40) RV.undo.shift(); RV.redo.length = 0; }
    function commit() { dirty = true; }
    function doUndo() { if (!RV.undo.length) return notify('Nothing to undo.'); RV.redo.push(JSON.stringify(P.rhodesia.missions)); P.rhodesia.missions = JSON.parse(RV.undo.pop()); if (RV.mi >= P.rhodesia.missions.length) RV.mi = P.rhodesia.missions.length - 1; RV.sel = null; dirty = true; renderAll(); }
    function doRedo() { if (!RV.redo.length) return notify('Nothing to redo.'); RV.undo.push(JSON.stringify(P.rhodesia.missions)); P.rhodesia.missions = JSON.parse(RV.redo.pop()); RV.sel = null; dirty = true; renderAll(); }

    /* ---------------------------------------------------------------- software 3D view (same look as the DS boxes) */
    function rhDraw3D(cv, m, cam, D, editor) {
        const g = cv.getContext('2d'), W = cv.width, H = cv.height;
        const sky = m.sky || [118, 154, 190], gr = m.ground || [148, 126, 90];
        const sy = Math.sin(cam.yaw), cy = Math.cos(cam.yaw), sp = Math.sin(cam.pitch || 0), cp = Math.cos(cam.pitch || 0);
        const focal = (H / 2) / Math.tan(35 * Math.PI / 180), pitch = cam.pitch || 0;
        const hy = clamp(H / 2 + Math.tan(pitch) * focal, 0, H);
        const grad = g.createLinearGradient(0, 0, 0, Math.max(1, hy)); grad.addColorStop(0, rgbS(sky.map(v => v * 0.72), 1)); grad.addColorStop(1, rgbS(sky, 1));
        g.fillStyle = grad; g.fillRect(0, 0, W, hy);
        const grd = g.createLinearGradient(0, hy, 0, H); grd.addColorStop(0, rgbS(gr.map(v => v * 0.82), 1)); grd.addColorStop(1, rgbS(gr, 1));
        g.fillStyle = grd; g.fillRect(0, hy, W, H - hy);
        const ex = cam.x, ey = 1.62, ez = cam.z;
        const project = (x, y, z) => { const dx = x - ex, dy = y - ey, dz = z - ez; return [cy * dx + sy * dz, -sy * sp * dx + cp * dy + cy * sp * dz, sy * cp * dx + sp * dy - cy * cp * dz]; };
        const toScreen = p => [W / 2 + p[0] / p[2] * focal, H / 2 - p[1] / p[2] * focal];
        function clipNear(pts) { const out = [], N = 0.12; for (let i = 0; i < pts.length; i++) { const a = pts[i], b = pts[(i + 1) % pts.length], ina = a[2] >= N, inb = b[2] >= N; if (ina) out.push(a); if (ina !== inb) { const t = (N - a[2]) / (b[2] - a[2]); out.push([a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, N]); } } return out; }
        const faces = [];
        function addFace(ptsWorld, col, factor) {
            const pts = []; let depth = 0;
            for (const w of ptsWorld) { const p = project(w[0], w[1], w[2]); if (p[2] <= 0.06) return; pts.push(p); depth += p[2]; }
            const cl = clipNear(pts); if (cl.length < 3) return;
            faces.push({ pts: cl, col, factor, depth: depth / pts.length });
        }
        function addBox(x0, y0, z0, x1, y1, z1, col, top) {
            if (Math.hypot((x0 + x1) / 2 - ex, (z0 + z1) / 2 - ez) > 95) return;
            if (ey > y1) addFace([[x0, y1, z0], [x1, y1, z0], [x1, y1, z1], [x0, y1, z1]], top || col, 1.0);
            if (ex < x0) addFace([[x0, y0, z0], [x0, y1, z0], [x0, y1, z1], [x0, y0, z1]], col, 0.78);
            if (ex > x1) addFace([[x1, y0, z0], [x1, y1, z0], [x1, y1, z1], [x1, y0, z1]], col, 0.87);
            if (ez > z1) addFace([[x0, y0, z1], [x1, y0, z1], [x1, y1, z1], [x0, y1, z1]], col, 0.82);
            if (ez < z0) addFace([[x0, y0, z0], [x1, y0, z0], [x1, y1, z0], [x0, y1, z0]], col, 0.7);
        }
        for (const b of (m.boxes || [])) addBox(+b.x0, +b.y0, +b.z0, +b.x1, +b.y1, +b.z1, b.col || [150, 120, 90], b.top);
        const enemies = (D && D.enemies) || [];
        for (const e of (m.ents || [])) {
            const x = +e.x, z = +e.z, y = +e.y || 0;
            if (e.type >= 0 && e.type <= 3) { const c = (enemies[e.type] && enemies[e.type].col) || [104, 112, 74]; addBox(x - 0.26, y, z - 0.26, x + 0.26, y + 1.72, z + 0.26, c, [196, 166, 132]); addBox(x - 0.15, y + 1.72, z - 0.15, x + 0.15, y + 2.0, z + 0.15, [196, 166, 132], [210, 180, 146]); }
            else if (e.type === 5) addBox(x - 0.28, y + 0.25, z - 0.28, x + 0.28, y + 0.85, z + 0.28, [56, 196, 86], [120, 240, 140]);
            else if (e.type === 6) addBox(x - 0.3, y + 0.2, z - 0.3, x + 0.3, y + 0.8, z + 0.3, [66, 126, 216], [130, 184, 250]);
            else if (e.type === 8) { addBox(x - 0.9, y + 0.5, z - 1.9, x + 0.9, y + 1.1, z + 1.9, [86, 104, 58], [104, 124, 70]); addBox(x - 0.8, y + 1.1, z - 1.3, x + 0.8, y + 1.6, z + 0.6, [78, 96, 52], [104, 124, 70]); }
            else if (e.type === 9) { addBox(x - 0.65, y + 0.5, z - 1.2, x + 0.65, y + 1.6, z + 1.4, [86, 104, 58], [104, 124, 70]); addBox(x - 0.12, y + 1.1, z - 4.5, x + 0.12, y + 1.3, z - 1.2, [78, 96, 52], [104, 124, 70]); addBox(x - 2.0, y + 1.72, z - 0.1, x + 2.0, y + 1.78, z + 0.1, [40, 44, 36], [40, 44, 36]); }
            else if (e.type === 10) addBox(x - 0.65, y + 0.05, z - 2.2, x + 0.65, y + 0.5, z + 2.4, [54, 78, 96], [70, 98, 118]);
            else if (e.type === 11) { addBox(x - 0.3, y + 0.9, z - 0.9, x + 0.3, y + 1.4, z + 0.9, [124, 78, 44], [140, 96, 60]); addBox(x - 0.2, y + 1.44, z - 0.2, x + 0.2, y + 2.24, z + 0.2, [96, 116, 64], [196, 166, 132]); }
            else if (e.type === 12 || e.type === 13) addBox(x - 1.2, y, z - 3, x + 1.2, y + (e.type === 13 ? 0.4 : 0.12), z + 3, [92, 86, 78], [120, 124, 128]);
            else if (e.type === 14 || e.type === 15) addBox(x - 1.2, y + 0.1, z - 2.7, x + 1.2, y + (e.type === 15 ? 2.2 : 1.6), z + 2.7, e.type === 15 ? [48, 56, 58] : [64, 74, 62], [72, 82, 70]);
        }
        const curO = cam.obj != null ? cam.obj : 0;
        (m.objs || []).forEach((o, i) => {
            const x = +o.x, z = +o.z; if (!Number.isFinite(x) || !Number.isFinite(z)) return; if (!editor && i !== curO) return;
            const col = o.kind === 4 ? [66, 206, 86] : [242, 202, 64]; const r = clamp((+o.radius || 3) * 0.25, 0.5, 2.2);
            addBox(x - r * 0.35, 0.05, z - r * 0.35, x + r * 0.35, 2.3 + Math.sin(cam.t * 3 + i) * 0.2, z + r * 0.35, col, [255, 232, 130]);
            addBox(x - r, 0.05, z - 0.07, x + r, 0.09, z + 0.07, col, col); addBox(x - 0.07, 0.05, z - r, x + 0.07, 0.09, z + r, col, col);
        });
        if (editor) {
            const sp = m.spawn || { x: 0, z: 0 }; addBox(sp.x - 0.2, 0, sp.z - 0.2, sp.x + 0.2, 2.2, sp.z + 0.2, [96, 186, 246], [160, 220, 255]);
            const ex2 = m.ex || { x: 0, z: 0 }; addBox(ex2.x - 1.2, 0.04, ex2.z - 1.2, ex2.x + 1.2, 0.14, ex2.z + 1.2, [66, 206, 86], [66, 206, 86]);
        }
        faces.sort((a, b) => b.depth - a.depth);
        for (const f of faces) {
            const c = f.col, k = f.factor; g.fillStyle = 'rgb(' + Math.round(clamp(c[0] * k, 0, 255)) + ',' + Math.round(clamp(c[1] * k, 0, 255)) + ',' + Math.round(clamp(c[2] * k, 0, 255)) + ')';
            g.beginPath(); const s0 = toScreen(f.pts[0]); g.moveTo(s0[0], s0[1]); for (let i = 1; i < f.pts.length; i++) { const s = toScreen(f.pts[i]); g.lineTo(s[0], s[1]); } g.closePath(); g.fill();
        }
        // simple dark vignette so the DS-style view reads well
        g.fillStyle = 'rgba(0,0,0,0.18)'; g.fillRect(0, 0, W, 3); g.fillRect(0, H - 3, W, 3); g.fillRect(0, 0, 3, H); g.fillRect(W - 3, 0, 3, H);
    }

    /* ---------------------------------------------------------------- live preview player (▶ Play / Test play) */
    function playRhodesia() {
        if (!ensure()) return;
        const r = R(); if (typeof modal !== 'function') return notify('Open the C Squadron tab to preview the campaign.');
        let idx = RV.mi, stop = false; const keys = {}, cam = { yaw: 0, pitch: -0.02 };
        const cv = el('canvas', { width: 384, height: 288, class: 'pix', style: 'width:768px;max-width:100%;border-radius:8px;background:#000;display:block;outline:none', tabindex: '0' });
        const info = el('p', { class: 'hint' }, '');
        function load() {
            const m = P.rhodesia.missions[idx]; cam.yaw = ((m.spawn && m.spawn.yaw) || 0) * Math.PI / 180; cam.pitch = -0.02;
            cv._m = m; cv._x = +m.spawn.x || 0; cv._z = +m.spawn.z || 0;
            const free = r.cellFree(m.boxes || [], cv._x, cv._z, 0), o = (m.objs || [])[0];
            info.textContent = 'Mission ' + (idx + 1) + ' / ' + P.rhodesia.missions.length + ': ' + m.code + ' - ' + m.name + ' (' + m.place + ', ' + m.date + '). ' + (free ? 'Spawn is walkable.' : 'Spawn is blocked by an obstacle.') + ' First objective: ' + (o ? o.text : 'none') + '. This preview walks the packed map in 3D; enemy AI, hold-to-plant, blasts and the debrief run in the DS ROM.';
            try { cv.focus(); } catch (e) { }
        }
        load();
        const kd = e => { if (!cv.isConnected || !document.body.contains(cv)) return; const k = e.key.toLowerCase(); keys[k] = true; if (['arrowup', 'arrowdown', 'arrowleft', 'arrowright', ' '].includes(k)) e.preventDefault(); if (k === 'n' || k === 'p') { idx = (idx + (k === 'n' ? 1 : P.rhodesia.missions.length - 1)) % P.rhodesia.missions.length; load(); } };
        const ku = e => { keys[e.key.toLowerCase()] = false; };
        document.addEventListener('keydown', kd); document.addEventListener('keyup', ku);
        const box = el('div', {}, cv, info, el('p', { class: 'hint' }, 'W/S or Up/Down walk, A/D or Left/Right turn, Q/E strafe, mouse drag to look, N next mission, P previous mission. This is the studio preview, not the DS hardware.'));
        modal('▶ Battle for Rhodesia: C Squadron - live map preview', box, [['Close', () => { stop = true; document.removeEventListener('keydown', kd); document.removeEventListener('keyup', ku); return true; }, 'alt']]);
        let down = false, lx = 0, ly = 0;
        cv.addEventListener('mousedown', e => { down = true; lx = e.clientX; ly = e.clientY; });
        window.addEventListener('mouseup', () => { if (!cv.isConnected) return; down = false; });
        cv.addEventListener('mousemove', e => { if (!down) return; cam.yaw += (e.clientX - lx) * 0.008; cam.pitch = clamp(cam.pitch - (e.clientY - ly) * 0.006, -1.1, 1.1); lx = e.clientX; ly = e.clientY; });
        let last = performance.now();
        function tick(t) {
            if (stop || !cv.isConnected || !document.body.contains(cv)) { document.removeEventListener('keydown', kd); document.removeEventListener('keyup', ku); return; }
            const dt = Math.min(0.05, Math.max(0.001, (t - last) / 1000)); last = t; const m = cv._m;
            cam.yaw += ((keys.d || keys.arrowright ? 1 : 0) - (keys.a || keys.arrowleft ? 1 : 0)) * 1.9 * dt;
            const fwd = (keys.w || keys.arrowup ? 1 : 0) - (keys.s || keys.arrowdown ? 1 : 0), str = (keys.e ? 1 : 0) - (keys.q ? 1 : 0), sp = (keys.shift ? 8.5 : 5.5) * dt;
            const dx = (Math.sin(cam.yaw) * fwd + Math.cos(cam.yaw) * str) * sp, dz = (-Math.cos(cam.yaw) * fwd + Math.sin(cam.yaw) * str) * sp, boxes = m.boxes || [];
            if (r.cellFree(boxes, cv._x + dx, cv._z, 0)) cv._x += dx; if (r.cellFree(boxes, cv._x, cv._z + dz, 0)) cv._z += dz;
            rhDraw3D(cv, m, { x: cv._x, z: cv._z, yaw: cam.yaw, pitch: cam.pitch, obj: 0, t: t / 1000 }, P.rhodesia, false);
            requestAnimationFrame(tick);
        }
        requestAnimationFrame(tick);
    }

    /* ---------------------------------------------------------------- the tab */
    function rhodesiaTab(main) {
        if (!ensure()) { main.append(el('div', { class: 'pane' }, el('h2', {}, '🎖 C Squadron'), el('p', {}, 'The C Squadron module is not loaded.'))); return; }
        const r = R(), D = P.rhodesia, m = mission();
        if (!RV.cam || RV.lastMi !== RV.mi) { RV.cam = { yaw: ((m.spawn && m.spawn.yaw) || 0) * Math.PI / 180, pitch: -0.02, auto: true }; RV.lastMi = RV.mi; }
        if (RV.sel && (RV.sel.mi !== RV.mi)) RV.sel = null;

        const pane = el('div', { class: 'pane', style: 'max-width:none' });
        const statusEl = el('p', { class: 'hint', style: 'margin:4px 0' }, '');
        const playBtn = el('button', { class: 'go', onclick: () => playRhodesia() }, '▶ Play');
        const expBtn = el('button', { class: 'go', onclick: async () => { const v = r.validate(P); if (!v.ok) return notify('Fix the campaign problems first: ' + v.problems.slice(0, 2).join('; ')); await exportArcadeDS(); } }, '⬇ Export DS ROM (.nds)');
        pane.append(el('h2', {}, '🎖 Battle for Rhodesia: C Squadron'),
            el('p', { class: 'hint' }, 'A first-person campaign on the world3d DS engine: deep-penetration reconnaissance, bridge sabotage and cross-border raids. Edit every mission, box, enemy, pickup, objective, weapon, enemy type and historical note here; the live 3D view, the map and the DS ROM use this same data. Rhodesia was an unrecognised white-minority state; this is a fictionalised historical treatment and does not endorse it.'),
            el('div', { class: 'row' }, playBtn, expBtn, el('button', { class: 'alt', onclick: doUndo }, '↶ Undo'), el('button', { class: 'alt', onclick: doRedo }, '↷ Redo'), statusEl));

        const left = el('div', { class: 'side', style: 'width:330px;max-height:none' });
        const center = el('div', { style: 'flex:1;min-width:470px;background:#0f0d16;border-radius:12px;padding:10px' });
        const right = el('div', { class: 'side', style: 'width:330px;max-height:none' });
        pane.append(el('div', { class: 'split', style: 'flex-wrap:wrap' }, left, center, right));
        main.append(pane);

        /* ---- left: mission list and mission fields */
        const mlist = el('div', { class: 'row', style: 'gap:4px' });
        D.missions.forEach((mm, i) => mlist.append(el('button', { class: 'mini' + (i === RV.mi ? ' on' : ''), onclick: () => { RV.mi = i; RV.sel = null; RV.cam = null; renderAll(); } }, (i + 1) + ' ' + (mm.code || 'OP'))));
        mlist.append(el('button', { class: 'mini alt', title: 'Add a new mission map', onclick: () => { pushUndo(); D.missions.push(r.freshMission(D.missions.length)); RV.mi = D.missions.length - 1; RV.sel = null; RV.cam = null; commit(); renderAll(); } }, '+ New'));
        left.append(el('h3', {}, 'Missions'), mlist);
        if (D.missions.length > 1) left.append(el('div', { class: 'row' }, el('button', { class: 'mini alt', onclick: () => { if (!confirm('Delete mission ' + (RV.mi + 1) + ' (' + m.code + ')?')) return; pushUndo(); D.missions.splice(RV.mi, 1); RV.mi = Math.max(0, RV.mi - 1); RV.sel = null; RV.cam = null; commit(); renderAll(); } }, '✕ Delete this mission')));
        left.append(el('h3', {}, 'Mission ' + (RV.mi + 1) + ' settings'));
        const txtIn = (obj, key, max, width) => el('input', { value: obj[key] == null ? '' : obj[key], maxlength: max, style: 'width:' + (width || 160) + 'px', oninput: e => { obj[key] = e.target.value; commit(); refresh(); } });
        const numIn = (obj, key, min, max, step) => el('input', { type: 'number', value: obj[key] == null ? 0 : obj[key], min, max, step: step || 1, style: 'width:66px', oninput: e => { const v = +e.target.value; if (Number.isFinite(v)) { obj[key] = clamp(v, min == null ? -999 : min, max == null ? 999 : max); commit(); refresh(); } } });
        const lab = (t, n) => el('label', {}, t, n);
        const selIn = (obj, key, opts, fn) => el('select', { onchange: e => { obj[key] = fn ? fn(e.target.value) : e.target.value; commit(); if (fn) refresh(); else refresh(); } }, ...opts.map(([v, n]) => el('option', Object.assign({ value: v }, String(obj[key]) === String(v) ? { selected: '' } : {}), n)));
        const colorIn = (get, set) => el('input', { type: 'color', value: hexOf(get()), style: 'width:36px;height:22px;padding:0', oninput: e => { set(rgbOf(e.target.value)); commit(); refresh(); } });
        const artCv = el('canvas', { width: 256, height: 192, title: 'Pre-rendered loading screen for this mission', style: 'width:180px;border-radius:6px;display:block;background:#111' });
        function drawArtPreview() {
            const g = artCv.getContext('2d'); g.fillStyle = '#111'; g.fillRect(0, 0, 256, 192);
            const n = r.artCount(), idx = clamp(m.art || 0, 0, Math.max(0, n - 1)), pt = r.artPreview(idx);
            if (!pt || pt[0] !== 80 || pt[1] !== 84 || pt.length < 4 + 512 + 256 * 192) { g.fillStyle = '#888'; g.font = '13px sans-serif'; g.fillText(n ? 'No pre-rendered art' : 'Art pack not loaded', 12, 28); return; }
            const img = g.createImageData(256, 192);
            for (let i = 0; i < 256 * 192; i++) { const k = 4 + pt[516 + i] * 2, c = pt[k] | (pt[k + 1] << 8); img.data[i * 4] = (c & 31) * 255 / 31; img.data[i * 4 + 1] = ((c >> 5) & 31) * 255 / 31; img.data[i * 4 + 2] = ((c >> 10) & 31) * 255 / 31; img.data[i * 4 + 3] = 255; }
            g.putImageData(img, 0, 0);
        }
        left.append(
            el('div', { class: 'row' }, lab('Code', txtIn(m, 'code', 15, 130)), lab('Type', selIn(m, 'type', r.TYPES.map((n, i) => [i, n]), v => +v))),
            el('div', { class: 'row' }, lab('Name', txtIn(m, 'name', 23, 180))),
            el('div', { class: 'row' }, lab('Place', txtIn(m, 'place', 23, 180))),
            el('div', { class: 'row' }, lab('Date', txtIn(m, 'date', 15, 130)), lab('Stealth', el('input', { type: 'checkbox', checked: !!m.stealth, onchange: e => { m.stealth = e.target.checked; commit(); refresh(); } }))),
            el('div', { class: 'row' }, lab('Weapon 1', selIn(m.wp, 0, D.weapons.map((w, i) => [i, w.name]), v => +v)), lab('Weapon 2', selIn(m.wp, 1, D.weapons.map((w, i) => [i, w.name]), v => +v))),
            el('div', { class: 'row' }, lab('Loading art', selIn(Object.assign(m, { art: m.art || 1 }), 'art', r.ART_NAMES.map((n, i) => [i, n]).slice(1), v => +v)), el('span', { class: 'hint' }, 'Pre-rendered 256x192 screen shown on the top screen while this mission loads. The pack has the title plus one screen per mission.')),
            el('div', { class: 'row' }, artCv, el('span', { class: 'hint' }, 'Preview of this mission\'s loading screen (DS palette).')),
            el('div', { class: 'row' }, lab('Airstrikes', numIn(m, 'airstrikes', 0, 9)), lab('Sky', colorIn(() => m.sky || [118, 154, 190], c => { m.sky = c; })), lab('Ground', colorIn(() => m.ground || [148, 126, 90], c => { m.ground = c; }))),
            el('div', { class: 'row' }, lab('Spawn X', numIn(m.spawn, 'x', -61, 61, 0.5)), lab('Z', numIn(m.spawn, 'z', -61, 61, 0.5)), lab('Yaw', numIn(m.spawn, 'yaw', -180, 180))),
            el('div', { class: 'row' }, lab('Exfil X', numIn(m.ex, 'x', -61, 61, 0.5)), lab('Z', numIn(m.ex, 'z', -61, 61, 0.5))),
            el('div', { class: 'row' }, el('button', { class: 'mini alt', onclick: () => { m.ex.x = m.spawn.x; m.ex.z = m.spawn.z; commit(); refresh(); } }, 'Exfil = spawn')),
            el('label', { style: 'display:block' }, 'Brief (shown on the DS title screen, max 119 chars)'), el('textarea', { rows: 3, maxlength: 119, oninput: e => { m.brief = e.target.value; commit(); } }, m.brief || ''),
            el('label', { style: 'display:block' }, 'Historical note (shown on the DS debrief screen, max 119 chars)'), el('textarea', { rows: 3, maxlength: 119, oninput: e => { m.note = e.target.value; commit(); } }, m.note || '')
        );
        /* ---- cutscene & radio script beats (editable per mission) */
        if (!Array.isArray(m.script)) m.script = [];
        { const scrRows = el('div', {});
          m.script.forEach((sc, si) => { sc.trig = +sc.trig || 0; sc.who = +sc.who || 0; sc.cam = +sc.cam || 0; sc.act = +sc.act || 0; if (sc.x == null) sc.x = 0; if (sc.z == null) sc.z = 0; if (sc.r == null) sc.r = 6; if (sc.dur == null) sc.dur = 150;
            scrRows.append(el('div', { class: 'row', style: 'border-top:1px solid #333;padding:4px 0;flex-wrap:wrap;width:100%' },
              el('b', {}, 'Beat ' + (si + 1)),
              lab('Trigger', selIn(sc, 'trig', r.TRIGGERS.map((n, i) => [i, n]), v => +v)),
              lab('Speaker', selIn(sc, 'who', r.WHOS.map((n, i) => [i, n]), v => +v)),
              lab('Camera', selIn(sc, 'cam', r.CAMS.map((n, i) => [i, n]), v => +v)),
              lab('Action', selIn(sc, 'act', r.ACTS.map((n, i) => [i, n]), v => +v)),
              lab('X', numIn(sc, 'x', -61, 61)), lab('Z', numIn(sc, 'z', -61, 61)), lab('Radius m', numIn(sc, 'r', 0, 80)), lab('Frames', numIn(sc, 'dur', 0, 255)),
              el('button', { class: 'mini alt', onclick: () => { pushUndo(); m.script.splice(si, 1); commit(); renderAll(); } }, '✕ Delete beat'),
              el('div', { style: 'width:100%' }, el('input', { value: sc.text || '', maxlength: 39, style: 'width:100%', placeholder: 'Radio line (max 39 characters)', oninput: e => { sc.text = e.target.value; commit(); refresh(); } }))));
          });
          left.append(el('h3', {}, 'Cutscene & radio script (up to 12 beats)'),
            el('p', { class: 'hint' }, 'Each beat fires once. Triggers: mission start, objective complete, reach area (X/Z and radius), first contact, extraction start, timer (X = seconds), kills reach X, all objectives done. Speaker sets the radio tag. Camera 0 keeps the player view, 1 sweeps around the beat point, 2 pulls up from the LZ, 3 is a close camera. Actions: 1 blasts the point, 2 ends the mission when the beat finishes, 3 alerts every enemy, 4 calls an air strike at the point, 5 resupplies ammo and health. Frames = radio and camera time (0 uses 150).'),
            el('div', { class: 'row' }, el('button', { class: 'mini alt', title: 'Give every enemy a patrol line, a cover point, a role and a squad', onclick: () => { pushUndo(); (m.ents || []).forEach(e => { if (e && e.type <= 3) { delete e.cx; delete e.p1x; delete e.role; delete e.squad; } }); r.applyDefaultAI(m); commit(); renderAll(); } }, 'Auto AI for all enemies'), el('button', { class: 'mini alt', onclick: () => { if (m.script.length >= 12) return notify('Up to 12 beats.'); pushUndo(); m.script.push({ trig: 0, who: 2, cam: 0, act: 0, dur: 150, x: 0, z: 0, r: 0, text: 'RADIO CHECK. SUNRAY, COME IN.' }); commit(); renderAll(); } }, '+ Radio beat'),
              el('button', { class: 'mini alt', onclick: () => { if (m.script.length >= 12) return notify('Up to 12 beats.'); pushUndo(); m.script.push({ trig: 4, who: 3, cam: 2, act: 2, dur: 150, x: (m.ex && m.ex.x) || 0, z: (m.ex && m.ex.z) || 0, r: 6, text: 'DUSTOFF INBOUND. HOLD THE LZ.' }); commit(); renderAll(); } }, '+ Extraction sequence'),
              el('button', { class: 'mini alt', onclick: () => { if (m.script.length >= 12) return notify('Up to 12 beats.'); pushUndo(); const o = (m.objs && m.objs[0]) || { x: 0, z: 0 }; m.script.push({ trig: 3, who: 1, cam: 0, act: 0, dur: 130, x: o.x || 0, z: o.z || 0, r: 6, text: 'CONTACT! THEY HAVE SEEN US.' }); commit(); renderAll(); } }, '+ Squad line'),
              el('button', { class: 'mini alt', title: 'Radio line after X seconds of play (X field = seconds)', onclick: () => { if (m.script.length >= 12) return notify('Up to 12 beats.'); pushUndo(); m.script.push({ trig: 5, who: 2, cam: 0, act: 0, dur: 150, x: 30, z: 0, r: 0, text: 'SUNRAY, CHECK IN. WHAT DO YOU SEE?' }); commit(); renderAll(); } }, '+ Timed radio'),
              el('button', { class: 'mini alt', title: 'Air strike or blast at X/Z when the trigger fires', onclick: () => { if (m.script.length >= 12) return notify('Up to 12 beats.'); pushUndo(); const o = (m.objs && m.objs[0]) || { x: 0, z: 0 }; m.script.push({ trig: 1, who: 3, cam: 0, act: 4, dur: 140, x: o.x || 0, z: o.z || 0, r: 13, text: 'FAST AIR INBOUND. KEEP YOUR HEADS DOWN.' }); commit(); renderAll(); } }, '+ Air strike beat')),
            scrRows); }

        /* ---- centre: 3D view, tool palette, map, selected item */
        const cv3 = el('canvas', { width: 384, height: 288, class: 'pix', style: 'width:100%;max-width:440px;border-radius:8px;display:block;cursor:grab;background:#000' });
        const viewHint = el('p', { class: 'hint' }, 'Live 3D view of this mission at its spawn (drag to look, double-click to reset; it spins slowly when left alone). Every box, enemy, pickup, objective, spawn and exfil edit below appears here at once.');
        const tools = el('div', { class: 'row', style: 'gap:4px' });
        const pal = el('div', { class: 'row', style: 'gap:4px' });
        const mapC = el('canvas', { width: 440, height: 440, style: 'width:100%;max-width:440px;border-radius:8px;display:block;background:#16130e;cursor:crosshair' });
        const selBox = el('div', { class: 'builder', style: 'margin:8px 0 0' });
        center.append(cv3, viewHint, el('h3', {}, 'Map tools'), tools, el('h3', {}, 'Place on the map'), pal, el('h3', {}, 'Map (3.5 px per metre)'), mapC, selBox);
        function paintTools() {
            tools.innerHTML = ''; pal.innerHTML = '';
            tools.append(el('button', { class: 'mini' + (!RV.tool ? ' on' : ''), onclick: () => { RV.tool = ''; paintTools(); } }, '🔍 Select / drag'), el('button', { class: 'mini' + (RV.tool === 'erase' ? ' on' : ''), onclick: () => { RV.tool = 'erase'; paintTools(); } }, '🧹 Erase'));
            r.PALETTE.forEach(p => { const kindCol = p.kind === 'enemy' ? '🔴 ' : p.kind === 'pickup' ? '🟢 ' : p.kind === 'vehicle' ? '🟨 ' : p.kind === 'terrain' ? '🟦 ' : '🟫 '; pal.append(el('button', { class: 'mini' + (RV.tool === p.id ? ' on' : ''), title: 'Click the map to place: ' + p.name, onclick: () => { RV.tool = p.id; paintTools(); } }, kindCol + p.name)); });
            pal.append(el('span', { class: 'hint' }, 'Selected tool is reused for each click; right-click erases.'));
        }
        paintTools();

        /* map coordinates */
        const MW = 440, PPM = MW / 124, MC = MW / 2;
        const MX = x => MC + (+x) * PPM, MZ = z => MC + (+z) * PPM;
        const spMark = (mm, x, z) => [MX(x) - 6, MZ(z) - 6], exMark = (mm, x, z) => [MX(x) + 6, MZ(z) + 6];
        function drawMap() {
            const g = mapC.getContext('2d'); g.clearRect(0, 0, MW, MW); g.fillStyle = '#1b1711'; g.fillRect(0, 0, MW, MW);
            g.strokeStyle = 'rgba(255,255,255,0.05)'; g.lineWidth = 1;
            for (let v = -60; v <= 60; v += 10) { g.beginPath(); g.moveTo(MX(v), 0); g.lineTo(MX(v), MW); g.moveTo(0, MZ(v)); g.lineTo(MW, MZ(v)); g.stroke(); }
            (m.boxes || []).forEach((b, i) => {
                const sel = RV.sel && RV.sel.kind === 'box' && RV.sel.i === i;
                g.fillStyle = rgbS(b.top || b.col || [150, 120, 90], (+b.y1 || 0) > 3 ? 0.55 : (+b.y1 || 0) <= 0.2 ? 0.35 : 0.8);
                const x0 = MX(b.x0), z0 = MZ(b.z0), w = Math.max(1.5, (b.x1 - b.x0) * PPM), d = Math.max(1.5, (b.z1 - b.z0) * PPM);
                g.fillRect(x0, z0, w, d); if (sel) { g.strokeStyle = '#ffd34d'; g.lineWidth = 2; g.strokeRect(x0 - 1, z0 - 1, w + 2, d + 2); }
            });
            // exfil and spawn markers
            if (m.ex) { const c = exMark(m, m.ex.x, m.ex.z), sel = RV.sel && RV.sel.kind === 'ex'; g.fillStyle = sel ? '#ffd34d' : '#2ecc71'; g.fillRect(c[0], c[1], 12, 12); g.fillStyle = '#062'; g.font = 'bold 10px monospace'; g.fillText('X', c[0] + 3, c[1] + 10); if (sel) g.strokeRect(c[0] - 2, c[1] - 2, 16, 16); }
            if (m.spawn) { const c = spMark(m, m.spawn.x, m.spawn.z), sel = RV.sel && RV.sel.kind === 'spawn'; g.fillStyle = sel ? '#ffd34d' : '#38bdf8'; g.fillRect(c[0], c[1], 12, 12); g.fillStyle = '#012'; g.font = 'bold 10px monospace'; g.fillText('S', c[0] + 3, c[1] + 10); if (sel) g.strokeRect(c[0] - 2, c[1] - 2, 16, 16); }
            // objectives
            (m.objs || []).forEach((o, i) => {
                const x = MX(o.x), z = MZ(o.z), sel = RV.sel && RV.sel.kind === 'obj' && RV.sel.i === i, col = o.kind === 4 ? '#4ade80' : '#facc15';
                g.beginPath(); g.arc(x, z, (clamp(+o.radius || 3, 1.5, 30)) * PPM, 0, Math.PI * 2); g.strokeStyle = rgbS(o.kind === 4 ? [74, 222, 128] : [250, 204, 21], 0.45); g.lineWidth = 1; g.stroke();
                g.beginPath(); g.arc(x, z, 5, 0, Math.PI * 2); g.fillStyle = col; g.fill(); g.fillStyle = '#111'; g.font = 'bold 9px monospace'; g.fillText(String(i + 1), x - 2.5, z + 3);
                if (sel) { g.strokeStyle = '#fff'; g.lineWidth = 2; g.beginPath(); g.arc(x, z, 8, 0, Math.PI * 2); g.stroke(); }
            });
            // entities
            (m.ents || []).forEach((e, i) => {
                const x = MX(e.x), z = MZ(e.z), sel = RV.sel && RV.sel.kind === 'ent' && RV.sel.i === i;
                if (e.type >= 0 && e.type <= 3) { g.fillStyle = '#ef4444'; g.beginPath(); g.arc(x, z, 3.4, 0, Math.PI * 2); g.fill(); g.fillStyle = '#fff'; g.font = '8px monospace'; g.fillText(String(e.type + 1), x - 2.5, z - 4); }
                else if (e.type === 5) { g.fillStyle = '#22c55e'; g.fillRect(x - 3, z - 3, 6, 6); }
                else if (e.type >= 8 && e.type <= 11) { g.fillStyle = '#eab308'; g.fillRect(x - 4, z - 4, 8, 8); g.fillStyle = '#111'; g.font = '7px monospace'; g.fillText(e.type === 8 ? 'R' : e.type === 9 ? 'A' : e.type === 10 ? 'B' : 'H', x - 2.5, z + 2.5); }
                else if (e.type >= 12 && e.type <= 15) { g.fillStyle = e.type <= 13 ? '#cbd5e1' : '#94a3b8'; g.fillRect(x - 2, z - 2, 4, 4); }
                else { g.fillStyle = '#3b82f6'; g.fillRect(x - 3, z - 3, 6, 6); }
                if (sel) { g.strokeStyle = '#ffd34d'; g.lineWidth = 2; g.beginPath(); g.arc(x, z, 7, 0, Math.PI * 2); g.stroke(); }
            });
            g.strokeStyle = 'rgba(255,255,255,0.14)'; g.strokeRect(0.5, 0.5, MW - 1, MW - 1);
        }
        function hitAt(mx, my) {
            if (m.ex) { const c = exMark(m, m.ex.x, m.ex.z); if (mx >= c[0] - 2 && mx <= c[0] + 14 && my >= c[1] - 2 && my <= c[1] + 14) return { kind: 'ex', mi: RV.mi }; }
            if (m.spawn) { const c = spMark(m, m.spawn.x, m.spawn.z); if (mx >= c[0] - 2 && mx <= c[0] + 14 && my >= c[1] - 2 && my <= c[1] + 14) return { kind: 'spawn', mi: RV.mi }; }
            for (let i = (m.objs || []).length - 1; i >= 0; i--) if (Math.hypot(mx - MX(m.objs[i].x), my - MZ(m.objs[i].z)) <= 7) return { kind: 'obj', i, mi: RV.mi };
            for (let i = (m.ents || []).length - 1; i >= 0; i--) if (Math.hypot(mx - MX(m.ents[i].x), my - MZ(m.ents[i].z)) <= 6) return { kind: 'ent', i, mi: RV.mi };
            let best = null, ba = 1e12;
            (m.boxes || []).forEach((b, i) => { const wx = (mx - MC) / PPM, wz = (my - MC) / PPM; if (wx >= b.x0 - 0.5 && wx <= b.x1 + 0.5 && wz >= b.z0 - 0.5 && wz <= b.z1 + 0.5) { const a = (b.x1 - b.x0) * (b.z1 - b.z0); if (a < ba) { ba = a; best = { kind: 'box', i, mi: RV.mi }; } } });
            return best;
        }
        function delSel() {
            const s = RV.sel; if (!s) return;
            if (s.kind === 'box') m.boxes.splice(s.i, 1); else if (s.kind === 'ent') m.ents.splice(s.i, 1);
            else if (s.kind === 'obj') { if (m.objs.length <= 1) return notify('A mission needs at least one objective.'); m.objs.splice(s.i, 1); }
            else return notify('The spawn and the extraction point cannot be deleted; drag them instead.');
            RV.sel = null;
        }
        mapC.addEventListener('contextmenu', e => { e.preventDefault(); const p = mapXY(e), hit = hitAt(p[0], p[1]); if (!hit) return; RV.sel = hit; pushUndo(); delSel(); commit(); refresh(); drawSel(); });
        function mapXY(e) { const rc = mapC.getBoundingClientRect(); return [(e.clientX - rc.left) * mapC.width / Math.max(1, rc.width), (e.clientY - rc.top) * mapC.height / Math.max(1, rc.height)]; }
        mapC.addEventListener('mousedown', e => {
            if (e.button !== 0) return; const p = mapXY(e);
            if (RV.tool && RV.tool !== 'erase') {
                const item = r.PALETTE.find(q => q.id === RV.tool); if (!item) return;
                const wx = snap((p[0] - MC) / PPM), wz = snap((p[1] - MC) / PPM);
                if (clamp(wx, -60, 60) !== wx || clamp(wz, -60, 60) !== wz) return notify('Place inside the 60 m map.');
                pushUndo();
                if (item.enemy != null) { m.ents.push({ type: item.enemy, x: wx, z: wz, y: 0, flags: 0 }); RV.sel = { kind: 'ent', i: m.ents.length - 1, mi: RV.mi }; }
                else if (item.pickup != null || item.vehicle != null || item.ent != null) { m.ents.push({ type: item.ent != null ? item.ent : item.vehicle != null ? item.vehicle : item.pickup, x: wx, z: wz, y: 0, flags: 0 }); RV.sel = { kind: 'ent', i: m.ents.length - 1, mi: RV.mi }; }
                else { const made = item.make(wx, wz) || []; made.forEach(b => m.boxes.push({ x0: b.x0, y0: b.y0, z0: b.z0, x1: b.x1, y1: b.y1, z1: b.z1, col: (b.col || [150, 120, 90]).slice(), top: (b.top || b.col || [150, 120, 90]).slice() })); RV.sel = { kind: 'box', i: m.boxes.length - 1, mi: RV.mi }; }
                commit(); refresh(); drawSel(); return;
            }
            const hit = hitAt(p[0], p[1]);
            if (RV.tool === 'erase') { if (!hit) return; RV.sel = hit; pushUndo(); delSel(); commit(); refresh(); drawSel(); return; }
            RV.sel = hit; drawSel();
            if (!hit) { drawMap(); return; }
            pushUndo();
            const start = hit.kind === 'box' ? { x0: m.boxes[hit.i].x0, z0: m.boxes[hit.i].z0 } : hit.kind === 'ent' ? { x: m.ents[hit.i].x, z: m.ents[hit.i].z } : hit.kind === 'obj' ? { x: m.objs[hit.i].x, z: m.objs[hit.i].z } : hit.kind === 'spawn' ? { x: m.spawn.x, z: m.spawn.z } : { x: m.ex.x, z: m.ex.z };
            RV.drag = { hit, start, mx: p[0], my: p[1] }; drawMap();
        });
        /* drag: boxes move from the full box stored on the first move */
        mapC.addEventListener('mousemove', e => {
            if (!RV.drag) return; const d = RV.drag, p = mapXY(e), dxw = Math.round((p[0] - d.mx) / PPM * 2) / 2, dzw = Math.round((p[1] - d.my) / PPM * 2) / 2;
            if (d.hit.kind === 'box') { const b = m.boxes[d.hit.i]; if (!d.full) d.full = { x0: b.x0, z0: b.z0, x1: b.x1, z1: b.z1 }; b.x0 = clamp(d.full.x0 + dxw, -62, 62); b.x1 = clamp(d.full.x1 + dxw, -62, 62); b.z0 = clamp(d.full.z0 + dzw, -62, 62); b.z1 = clamp(d.full.z1 + dzw, -62, 62); }
            else if (d.hit.kind === 'ent') { m.ents[d.hit.i].x = clamp(d.start.x + dxw, -61, 61); m.ents[d.hit.i].z = clamp(d.start.z + dzw, -61, 61); }
            else if (d.hit.kind === 'obj') { m.objs[d.hit.i].x = clamp(d.start.x + dxw, -61, 61); m.objs[d.hit.i].z = clamp(d.start.z + dzw, -61, 61); }
            else if (d.hit.kind === 'spawn') { m.spawn.x = clamp(d.start.x + dxw, -61, 61); m.spawn.z = clamp(d.start.z + dzw, -61, 61); }
            else if (d.hit.kind === 'ex') { m.ex.x = clamp(d.start.x + dxw, -61, 61); m.ex.z = clamp(d.start.z + dzw, -61, 61); }
            commit(); drawMap(); if (RV.sel && RV.sel.kind === 'obj') void 0;
        });
        window.addEventListener('mouseup', () => { if (!RV.drag || !mapC.isConnected) return; RV.drag = null; commit(); refresh(); drawSel(); });

        /* selected item editor */
        function drawSel() {
            selBox.innerHTML = ''; const s = RV.sel; if (!s) { selBox.append(el('p', { class: 'hint' }, 'Nothing selected. Use Select and click a box, enemy, pickup, objective, S (spawn) or X (exfil) on the map. Drag to move it; right-click or Erase removes it.')); return; }
            const nf = (obj, key, min, max, step) => el('input', { type: 'number', value: obj[key], min, max, step: step || 0.5, style: 'width:60px', oninput: e => { const v = +e.target.value; if (Number.isFinite(v)) { obj[key] = clamp(v, min, max); commit(); refresh(); } } });
            const dd = (label, n) => el('label', {}, label, n);
            const delB = el('button', { class: 'mini alt', onclick: () => { pushUndo(); delSel(); commit(); renderAll(); } }, '✕ Delete');
            if (s.kind === 'box') {
                const b = m.boxes[s.i]; if (!b) { RV.sel = null; return drawSel(); }
                selBox.append(el('div', { class: 'row' }, el('b', {}, 'Box ' + (s.i + 1) + ' of ' + m.boxes.length)), dd('x0', nf(b, 'x0', -62, 62)), dd('y0', nf(b, 'y0', 0, 8, 0.1)), dd('z0', nf(b, 'z0', -62, 62)), dd('x1', nf(b, 'x1', -62, 62)), dd('y1', nf(b, 'y1', 0.05, 10, 0.1)), dd('z1', nf(b, 'z1', -62, 62)),
                    dd('Texture', selIn(Object.assign(b, { tex: b.tex || 0 }), 'tex', r.TEX_NAMES.map((n, i) => [i, n]), v => +v)), dd('Colour', colorIn(() => b.col || [150, 120, 90], c => { b.col = c; })), dd('Top', colorIn(() => b.top || b.col || [150, 120, 90], c => { b.top = c; })), delB,
                    el('button', { class: 'mini alt', onclick: () => { pushUndo(); const nb = Object.assign({}, b, { col: (b.col || [150, 120, 90]).slice(), top: (b.top || b.col || [150, 120, 90]).slice() }); nb.x0 += 2; nb.x1 += 2; m.boxes.push(nb); RV.sel = { kind: 'box', i: m.boxes.length - 1, mi: RV.mi }; commit(); renderAll(); } }, '⧉ Duplicate +2m X'));
                return;
            }
            if (s.kind === 'ent') {
                const e = m.ents[s.i]; if (!e) { RV.sel = null; return drawSel(); }
                const opts = D.enemies.map((en, i) => [i, 'Enemy: ' + en.name]).concat([[5, 'Health pack'], [6, 'Ammo box'], [8, 'Vehicle: Land Rover'], [9, 'Vehicle: Alouette III'], [10, 'Vehicle: River boat'], [11, 'Horse (mounted trooper)'], [12, 'Railway track 6 m'], [13, 'Railway bridge 6 m'], [14, 'Train wagon'], [15, 'Locomotive']]);
                selBox.append(el('div', { class: 'row' }, el('b', {}, 'Entity ' + (s.i + 1) + ' of ' + m.ents.length)),
                    dd('Type', el('select', { onchange: ev => { e.type = +ev.target.value; commit(); refresh(); drawSel(); } }, ...opts.map(([v, n]) => el('option', Object.assign({ value: v }, e.type === v ? { selected: '' } : {}), n)))),
                    dd('X', nf(e, 'x', -61, 61)), dd('Z', nf(e, 'z', -61, 61)), dd('Y', nf(e, 'y', 0, 6, 0.1)), dd('Flags', el('input', { type: 'number', value: e.flags || 0, min: 0, max: 255, style: 'width:56px', title: 'enemy: bit 1 starts alert; vehicle, horse, rail, train: heading 0-255 (0 = north, clockwise)', oninput: ev => { e.flags = clamp(+ev.target.value || 0, 0, 255); commit(); refresh(); } })), delB);
                if (e.type >= 0 && e.type <= 3) {
                    const ni = (key, min, max, title) => dd(title || key.toUpperCase(), el('input', { type: 'number', value: e[key] == null ? 0 : e[key], min, max, step: 0.5, style: 'width:62px', oninput: ev => { const v = +ev.target.value; if (Number.isFinite(v)) { e[key] = clamp(v, min, max); commit(); refresh(); } } }));
                    e.role = [0, 1, 2].includes(e.role) ? e.role : 0; e.squad = Number.isInteger(e.squad) ? clamp(e.squad, 0, 3) : 0;
                    selBox.append(el('div', { class: 'row', style: 'flex-wrap:wrap' }, el('b', {}, 'Enemy AI'),
                        dd('Role', el('select', { onchange: ev => { e.role = +ev.target.value; commit(); refresh(); } }, ...r.ROLES.map((n, i) => el('option', Object.assign({ value: i }, e.role === i ? { selected: '' } : {}), n)))),
                        dd('Squad', el('input', { type: 'number', value: e.squad, min: 0, max: 3, style: 'width:52px', title: 'Squad id 0-3: squad mates wake up together', oninput: ev => { e.squad = clamp(+ev.target.value || 0, 0, 3); commit(); refresh(); } })),
                        ni('cx', -62, 62, 'COVER X'), ni('cz', -62, 62, 'COVER Z'), ni('p1x', -62, 62, 'PATROL 1 X'), ni('p1z', -62, 62, 'PATROL 1 Z'), ni('p2x', -62, 62, 'PATROL 2 X'), ni('p2z', -62, 62, 'PATROL 2 Z'),
                        el('button', { class: 'mini alt', title: 'Pick the nearest wall or hut as cover and a patrol line around this post', onclick: () => { pushUndo(); let idx = 0; for (let k = 0; k < s.i; k++) if (m.ents[k] && m.ents[k].type <= 3) idx++; r.autoAIEnt(m, e, idx); commit(); refresh(); drawSel(); } }, 'Auto cover & patrol')));
                }
                return;
            }
            if (s.kind === 'obj') {
                const o = m.objs[s.i]; if (!o) { RV.sel = null; return drawSel(); }
                selBox.append(el('div', { class: 'row' }, el('b', {}, 'Objective ' + (s.i + 1) + ' of ' + m.objs.length)),
                    dd('Kind', el('select', { onchange: ev => { o.kind = +ev.target.value; commit(); refresh(); drawSel(); } }, ...r.KINDS.map((n, i) => el('option', Object.assign({ value: i }, o.kind === i ? { selected: '' } : {}), n)))),
                    dd('X', nf(o, 'x', -61, 61)), dd('Z', nf(o, 'z', -61, 61)), dd('Radius m', nf(o, 'radius', 1.5, 30, 0.5)),
                    o.kind === 3 && r.OBJ_TARGETS ? dd('Target', el('select', { title: 'Which enemy tag counts for this eliminate objective', onchange: ev => { o.flags = +ev.target.value; commit(); refresh(); } }, ...r.OBJ_TARGETS.map((n, i) => el('option', Object.assign({ value: i }, (o.flags || 0) === i ? { selected: '' } : {}), n)))) : null,
                    el('div', { class: 'row' }, dd('Text', el('input', { value: o.text || '', maxlength: 39, style: 'width:320px', oninput: ev => { o.text = ev.target.value; commit(); } })),
                        dd('Hold s', el('input', { type: 'number', value: o.hold || 0, min: 0, max: 10, step: 0.1, style: 'width:60px', oninput: ev => { o.hold = clamp(+ev.target.value || 0, 0, 10); commit(); } })),
                        dd('Power', el('input', { type: 'number', value: o.power || 0, min: 0, max: 60, style: 'width:60px', oninput: ev => { o.power = clamp(+ev.target.value || 0, 0, 60); commit(); } })), delB),
                    el('p', { class: 'hint' }, 'Kinds: reach is automatic in the radius; plant and designate need A held for Hold seconds; eliminate clears when its targets are down (Target: 0 = guards inside the radius, 1 = commander, 2 = squad leaders and commander, 3 = all hostiles in the mission); extraction is the last objective and ends the mission. Power is the blast radius/damage strength.'));
                return;
            }
            if (s.kind === 'spawn') { selBox.append(el('div', { class: 'row' }, el('b', {}, 'Spawn (S)'), dd('X', nf(m.spawn, 'x', -61, 61)), dd('Z', nf(m.spawn, 'z', -61, 61)), dd('Yaw deg', nf(m.spawn, 'yaw', -180, 180, 5)), el('span', { class: 'hint' }, 'Drag the blue S on the map.'))); return; }
            if (s.kind === 'ex') { selBox.append(el('div', { class: 'row' }, el('b', {}, 'Exfil (X) - extraction point'), dd('X', nf(m.ex, 'x', -61, 61)), dd('Z', nf(m.ex, 'z', -61, 61)), el('span', { class: 'hint' }, 'Drag the green X on the map.'))); return; }
        }

        /* ---- right: global tables */
        right.append(el('h3', {}, 'Global campaign settings'));
        const gIn = (key, max, width) => el('input', { value: D[key] == null ? '' : D[key], maxlength: max, style: 'width:' + (width || 180) + 'px', oninput: e => { D[key] = e.target.value; if (key === 'title') { P.arcade.cfg.title = e.target.value; if (P.meta) P.meta.title = e.target.value; } commit(); refresh(); } });
        right.append(el('div', { class: 'row' }, el('label', {}, 'Title', gIn('title', 31, 190))), el('div', { class: 'row' }, el('label', {}, 'Health', el('input', { type: 'number', value: D.health || 100, min: 20, max: 255, style: 'width:64px', oninput: e => { D.health = clamp(+e.target.value || 100, 20, 255); commit(); } })), el('label', {}, 'Enemy toughness %', el('input', { type: 'number', value: D.enemyPct || 100, min: 50, max: 200, style: 'width:64px', oninput: e => { D.enemyPct = clamp(+e.target.value || 100, 50, 200); commit(); refresh(); } }))),
            el('label', { style: 'display:block' }, 'Historical framing note'), el('textarea', { rows: 4, oninput: e => { D.note = e.target.value; commit(); } }, D.note || ''));
        right.append(el('h3', {}, 'Controls (DS buttons)'));
        if (!Array.isArray(D.keys) || D.keys.length !== 6) D.keys = r.KEYS_DEFAULT();
        D.keys.forEach((kc, i) => { D.keys[i] = [0, 1, 2, 3, 4, 5].includes(kc) ? kc : r.KEYS_DEFAULT()[i]; });
        right.append(el('p', { class: 'hint' }, 'Pick the DS button for each action. Players can also change these in the game pause menu (START then CONTROLS); that menu saves to a .remap file next to the ROM.'));
        right.append(el('div', { class: 'row', style: 'flex-wrap:wrap' }, ...r.ACTIONS.map((an, i) => lab(an, el('select', { onchange: e => { D.keys[i] = +e.target.value; commit(); refresh(); } }, ...r.BTNS.map((bn, bi) => el('option', Object.assign({ value: bi }, D.keys[i] === bi ? { selected: '' } : {}), bn)))))));
        right.append(el('div', { class: 'row' }, el('button', { class: 'mini alt', onclick: () => { pushUndo(); D.keys = r.KEYS_DEFAULT(); commit(); renderAll(); } }, 'Reset controls to default')));
        right.append(el('h3', {}, 'Weapons (up to 4)'));
        D.weapons.forEach((w, i) => {
            const wf = (key, min, max, width) => el('input', { type: 'number', value: w[key] == null ? 0 : w[key], min, max, style: 'width:' + (width || 46) + 'px', title: key, oninput: e => { w[key] = clamp(+e.target.value || 0, min, max); commit(); refresh(); } });
            right.append(el('div', { class: 'row', style: 'gap:3px' }, el('input', { value: w.name || '', maxlength: 11, style: 'width:76px', title: 'name', oninput: e => { w.name = e.target.value; commit(); refresh(); } }),
                el('span', { class: 'hint', title: 'damage / rate / mag / pellets / reserve / spread / reload' }, 'dmg'), wf('dmg', 1, 255), el('span', { class: 'hint' }, 'rate'), wf('rate', 1, 255), el('span', { class: 'hint' }, 'mag'), wf('mag', 1, 255),
                el('span', { class: 'hint' }, 'res'), wf('reserve', 0, 999, 52), el('span', { class: 'hint' }, 'spr'), wf('spread', 0, 100, 40), el('span', { class: 'hint' }, 'rld'), wf('reload', 10, 255),
                el('label', { title: 'automatic fire' }, el('input', { type: 'checkbox', checked: !!w.auto, onchange: e => { w.auto = e.target.checked; commit(); refresh(); } }), 'auto')));
        });
        right.append(el('h3', {}, 'Enemy types (up to 4)'));
        D.enemies.forEach((en, i) => {
            const ef = (key, min, max, width, step) => el('input', { type: 'number', value: en[key] == null ? 0 : en[key], min, max, step: step || 1, style: 'width:' + (width || 46) + 'px', title: key, oninput: e => { en[key] = clamp(+e.target.value || 0, min, max); commit(); refresh(); } });
            right.append(el('div', { class: 'row', style: 'gap:3px' }, el('input', { value: en.name || '', maxlength: 11, style: 'width:84px', oninput: e => { en.name = e.target.value; commit(); refresh(); } }),
                el('input', { type: 'color', value: hexOf(en.col || [100, 110, 80]), style: 'width:28px;height:22px;padding:0', title: 'uniform colour', oninput: e => { en.col = rgbOf(e.target.value); commit(); refresh(); } }),
                el('span', { class: 'hint' }, 'hp'), ef('hp', 5, 999), el('span', { class: 'hint' }, 'spd'), ef('spd', 0.5, 9, 46, 0.1), el('span', { class: 'hint' }, 'dmg'), ef('dmg', 1, 99), el('span', { class: 'hint', title: 'fire cooldown frames' }, 'cd'), ef('cd', 10, 255),
                el('span', { class: 'hint', title: 'rounds per burst' }, 'brs'), ef('burst', 1, 12), el('span', { class: 'hint', title: 'aim error' }, 'acc'), ef('acc', 0, 30), el('span', { class: 'hint', title: 'score' }, 'pts'), ef('score', 10, 2000)));
            right.append(el('div', { class: 'row', style: 'gap:3px;margin-left:8px' }, el('span', { class: 'hint' }, 'scale %'), ef('scale', 70, 160), el('span', { class: 'hint', title: 'preferred fighting range in metres' }, 'range m'), ef('range', 2, 45)));
        });

        /* ---- refresh loop */
        function refresh() {
            const v = r.validate(P);
            statusEl.style.color = v.ok ? '' : '#fca5a5';
            statusEl.textContent = (v.ok ? '✅ Campaign is valid. ' : '❌ ' + v.problems.length + ' problem(s): ' + v.problems.slice(0, 2).join('; ')) + ' ' + v.stats.missions + ' missions, ' + v.stats.boxes + ' boxes, ' + v.stats.enemies + ' enemies, ' + v.stats.objectives + ' objectives.' + (v.warnings.length ? ' ⚠️ ' + v.warnings.length + ' warning(s): ' + v.warnings.slice(0, 2).join('; ') : '');
            drawMap(); drawSel(); drawArtPreview();
        }
        function draw3d(now) {
            const t = (now || 0) / 1000;
            if (RV.cam.auto) RV.cam.yaw += 0.0035;
            rhDraw3D(cv3, m, { x: m.spawn.x, z: m.spawn.z, yaw: RV.cam.yaw, pitch: RV.cam.pitch, t: t }, D, true);
        }
        let down = false, lx = 0, ly = 0;
        cv3.addEventListener('mousedown', e => { down = true; lx = e.clientX; ly = e.clientY; RV.cam.auto = false; cv3.style.cursor = 'grabbing'; });
        window.addEventListener('mouseup', () => { if (!cv3.isConnected) return; down = false; cv3.style.cursor = 'grab'; });
        cv3.addEventListener('mousemove', e => { if (!down) return; RV.cam.yaw -= (e.clientX - lx) * 0.008; RV.cam.pitch = clamp(RV.cam.pitch - (e.clientY - ly) * 0.006, -1.1, 1.1); lx = e.clientX; ly = e.clientY; });
        cv3.addEventListener('dblclick', () => { RV.cam.yaw = ((m.spawn && m.spawn.yaw) || 0) * Math.PI / 180; RV.cam.pitch = -0.02; RV.cam.auto = true; });
        drawSel(); refresh();
        let last3 = 0;
        function frame(now) { if (!cv3.isConnected) return; if (now - last3 > 40) { last3 = now; draw3d(now); } requestAnimationFrame(frame); }
        requestAnimationFrame(frame);
    }

    window.rhodesiaTab = rhodesiaTab;
    window.playRhodesia = playRhodesia;
    window.rhDraw3D = rhDraw3D;
})();
