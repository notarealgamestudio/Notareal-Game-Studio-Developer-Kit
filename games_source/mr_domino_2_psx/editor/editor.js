/* Mr. Domino 2 no-code stage editor UI. Uses model.js for all data/math and the real stage JSON schema. */
(function () {
    'use strict';
    const M = window.NRDominoModel, $ = id => document.getElementById(id);
    if (!M) { alert('model.js did not load'); return; }
    let stages = (window.DOMINO_EDITOR_STAGES || []).map(M.clone);
    if (!stages.length) stages = [M.defaultStage(1)];
    let cur = 0, partI = 0, tool = 'select', sel = null;
    let undoStack = [], redoStack = [], fieldSnap = null, drag = null, pan = null;
    let branchFork = null, intruderLo = null, sceneryModel = 0;
    const view = { cx: 0, cz: 0, scale: 0.08, fit: true };
    const cv = $('board'), g = cv.getContext('2d');
    const stage = () => stages[cur];
    const part = () => M.parts(stage())[Math.min(partI, M.parts(stage()).length - 1)];
    const routes = p => {
        const tr = M.tracksForPart(p), out = [{ route: 0, track: tr.main, obj: p }];
        (p.branches || []).forEach((b, i) => out.push({ route: i + 1, track: tr.branches[i], obj: b }));
        return out;
    };
    const routeInfo = (p, route) => routes(p)[route || 0] || routes(p)[0];
    const trackOf = (p, route) => routeInfo(p, route).track;
    const objOf = (p, route) => routeInfo(p, route).obj;
    const listOf = (p, route, which) => { const o = objOf(p, route); return which === 'trick' ? (o.tricks || []) : (o.tiles || []); };
    const clamp = (v, a, b) => Math.max(a, Math.min(b, v));
    const int = (v, d) => { const n = Number(v); return Number.isFinite(n) ? Math.round(n) : d; };

    function snapshot() { return JSON.stringify(stage()); }
    function remember() { if (fieldSnap === null) fieldSnap = snapshot(); }
    function commitField() { if (fieldSnap !== null) { if (fieldSnap !== snapshot()) { undoStack.push(fieldSnap); if (undoStack.length > 80) undoStack.shift(); redoStack = []; } fieldSnap = null; } }
    function before() { undoStack.push(snapshot()); if (undoStack.length > 80) undoStack.shift(); redoStack = []; }
    function restore(s) { stages[cur] = JSON.parse(s); sel = null; branchFork = intruderLo = null; view.fit = true; refresh(); }
    function undo() { commitField(); if (!undoStack.length) return; redoStack.push(snapshot()); restore(undoStack.pop()); }
    function redo() { commitField(); if (!redoStack.length) return; undoStack.push(snapshot()); restore(redoStack.pop()); }

    /* ---------------------------------------------------------------- tiny DOM helpers */
    function h(tag, attrs, ...kids) {
        const e = document.createElement(tag);
        if (attrs) for (const [k, v] of Object.entries(attrs)) {
            if (k === 'class') e.className = v; else if (k === 'style') e.style.cssText = v;
            else if (k === 'text') e.textContent = v; else if (k.startsWith('on')) e[k] = v;
            else if (v !== false && v !== null && v !== undefined) e.setAttribute(k, v === true ? '' : v);
        }
        kids.flat().forEach(k => { if (k === null || k === undefined || k === false) return; e.append(k.nodeType ? k : document.createTextNode(String(k))); });
        return e;
    }
    function fnum(obj, key, min, max, step, label, after) {
        const i = h('input', { type: 'number', min, max, step: step || 1, value: obj[key] == null ? '' : obj[key] });
        i.addEventListener('focus', remember);
        i.addEventListener('change', () => { const v = int(i.value, obj[key] || 0); obj[key] = clamp(v, min, max); i.value = obj[key]; commitField(); (after || live)(); });
        return h('label', { class: 'fld' }, label + ' ', i);
    }
    function ftext(obj, key, max, label, after, upper) {
        const i = h('input', { type: 'text', maxlength: max, value: obj[key] == null ? '' : obj[key] });
        i.addEventListener('focus', remember);
        i.addEventListener('change', () => { obj[key] = (upper ? i.value.toUpperCase() : i.value).slice(0, max); i.value = obj[key]; commitField(); (after || live)(); });
        return h('label', { class: 'fld' }, label + ' ', i);
    }
    function fbool(obj, key, label, after) {
        const i = h('input', { type: 'checkbox' }); i.checked = !!obj[key];
        i.addEventListener('change', () => { remember(); obj[key] = i.checked; commitField(); (after || live)(); });
        return h('label', { class: 'fld chk' }, i, ' ' + label);
    }
    function fsel(obj, key, opts, label, after) {
        const s = h('select', null, ...opts.map(([v, n]) => h('option', { value: v, text: n })));
        s.value = String(obj[key]); s.addEventListener('focus', remember);
        s.addEventListener('change', () => { const old = obj[key]; obj[key] = isNaN(+s.value) ? s.value : +s.value; commitField(); if (after) after(old); });
        return h('label', { class: 'fld' }, label + ' ', s);
    }
    function button(text, fn, cls, title) { return h('button', { class: cls || '', title: title || '', onclick: fn, text }); }
    function row(...kids) { return h('div', { class: 'row wrap' }, ...kids); }

    /* ---------------------------------------------------------------- track helpers and drawing */
    function fitView() {
        const p = part(), tr = routes(p).filter(r => r.track.pts.length);
        if (!tr.length) return;
        let x0 = Infinity, z0 = Infinity, x1 = -Infinity, z1 = -Infinity;
        for (const r of tr) { const [a, b, c, d] = M.bounds(r.track); x0 = Math.min(x0, a); z0 = Math.min(z0, b); x1 = Math.max(x1, c); z1 = Math.max(z1, d); }
        const w = Math.max(100, cv.width), hh = Math.max(100, cv.height);
        view.cx = (x0 + x1) / 2; view.cz = (z0 + z1) / 2;
        view.scale = Math.max(0.005, Math.min((w - 80) / Math.max(200, x1 - x0), (hh - 80) / Math.max(200, z1 - z0)));
        view.fit = false;
    }
    function sizeCanvas() {
        const wrap = $('canvasWrap'), w = Math.max(300, wrap.clientWidth), hh = Math.max(300, wrap.clientHeight);
        if (cv.width !== w || cv.height !== hh) { cv.width = w; cv.height = hh; view.fit = true; }
    }
    const w2s = (x, z) => [cv.width / 2 + (x - view.cx) * view.scale, cv.height / 2 + (z - view.cz) * view.scale];
    const s2w = (px, py) => [view.cx + (px - cv.width / 2) / view.scale, view.cz + (py - cv.height / 2) / view.scale];
    function pathFor(track) {
        g.beginPath();
        const L = track.len, ss = new Set();
        for (let s = 0; s < L; s += M.STEP) ss.add(s);
        (track.corners || []).forEach(c => { ss.add(c.s - c.k); ss.add(c.s); ss.add(c.s + c.k); });
        const list = [...ss].filter(s => s >= 0 && s <= L).sort((a, b) => a - b);
        if (!track.closed) list.push(L);
        list.forEach((s, i) => { const p = M.pointAt(track, s, 0), q = w2s(p[0], p[1]); if (i) g.lineTo(q[0], q[1]); else g.moveTo(q[0], q[1]); });
        if (track.closed) g.closePath();
    }
    function circle(x, z, r, fill, stroke, lw) {
        const q = w2s(x, z); g.beginPath(); g.arc(q[0], q[1], r, 0, Math.PI * 2);
        if (fill) { g.fillStyle = fill; g.fill(); }
        if (stroke) { g.strokeStyle = stroke; g.lineWidth = lw || 1.5; g.stroke(); }
    }
    function label(x, z, text, color, dy) {
        const q = w2s(x, z); g.font = 'bold 10px system-ui,sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle';
        const w = g.measureText(text).width + 6; g.fillStyle = 'rgba(10,12,18,.72)'; g.fillRect(q[0] - w / 2, q[1] + (dy || 12) - 7, w, 14);
        g.fillStyle = color || '#fff'; g.fillText(text, q[0], q[1] + (dy || 12));
    }
    function selIs(type, route, index) { return sel && sel.type === type && (route === undefined || sel.route === route) && (index === undefined || sel.index === index); }

    function draw() {
        sizeCanvas();
        if (view.fit) fitView();
        g.clearRect(0, 0, cv.width, cv.height);
        g.fillStyle = '#141821'; g.fillRect(0, 0, cv.width, cv.height);
        const p = part(), lane = p.loop.lane || 220, rs = routes(p);
        const [ax, az] = s2w(0, 0), [bx, bz] = s2w(cv.width, cv.height);
        g.strokeStyle = 'rgba(255,255,255,.055)'; g.lineWidth = 1;
        const step = view.scale > 0.04 ? 500 : 1000;
        for (let x = Math.floor(ax / step) * step; x <= bx; x += step) { const q = w2s(x, az); g.beginPath(); g.moveTo(q[0], 0); g.lineTo(q[0], cv.height); g.stroke(); }
        for (let z = Math.floor(az / step) * step; z <= bz; z += step) { const q = w2s(ax, z); g.beginPath(); g.moveTo(0, q[1]); g.lineTo(cv.width, q[1]); g.stroke(); }
        /* road bands and branches */
        rs.forEach((r, ri) => {
            if (!r.track.pts.length) return;
            pathFor(r.track);
            g.lineCap = 'round'; g.lineJoin = 'round';
            g.strokeStyle = ri === 0 ? '#2c3342' : '#3c2c55'; g.lineWidth = Math.max(8, (lane * 2 + 120) * view.scale); g.stroke();
            g.strokeStyle = ri === 0 ? '#aab2c4' : '#b898ee'; g.lineWidth = 1.5; g.setLineDash(ri ? [7, 5] : []); g.stroke(); g.setLineDash([]);
        });
        /* start marker */
        if (rs[0].track.pts.length) {
            const sp = M.pointAt(rs[0].track, 0, 0), n = M.pointAt(rs[0].track, 80, 0);
            circle(sp[0], sp[1], 7, '#35d07f', '#062', 2); label(sp[0], sp[1], 'START', '#8fffc0', 16);
            const a = w2s(sp[0], sp[1]), b = w2s(n[0], n[1]); g.strokeStyle = '#8fffc0'; g.lineWidth = 2; g.beginPath(); g.moveTo(a[0], a[1]); g.lineTo(b[0], b[1]); g.stroke();
        }
        /* floor tiles */
        rs.forEach((r, ri) => (r.obj.tiles || []).forEach((t, ti) => {
            if (!r.track.pts.length || !M.TILE_BY_ID[t.kind]) return;
            const pt = M.pointAt(r.track, t.s, t.lat || 0), q = w2s(pt[0], pt[1]), k = M.TILE_BY_ID[t.kind];
            const need = M.TILE_NEEDS[t.kind] || [];
            if (need.indexOf('to_s') >= 0 && M.isInt(t.to_s)) {
                const dst = M.pointAt(r.track, t.to_s, need.indexOf('to_lat') >= 0 ? (M.isInt(t.to_lat) ? t.to_lat : t.lat) : t.lat), dq = w2s(dst[0], dst[1]);
                g.strokeStyle = k.color; g.lineWidth = 1.5; g.setLineDash([4, 3]); g.beginPath(); g.moveTo(q[0], q[1]); g.lineTo(dq[0], dq[1]); g.stroke(); g.setLineDash([]);
            }
            const sz = clamp(55 * view.scale, 5, 17), on = selIs('tile', ri, ti);
            g.save(); g.translate(q[0], q[1]); g.rotate(Math.PI / 4); g.fillStyle = k.color; g.strokeStyle = on ? '#fff' : '#0b0d13'; g.lineWidth = on ? 2.5 : 1.2;
            g.fillRect(-sz, -sz, sz * 2, sz * 2); g.strokeRect(-sz, -sz, sz * 2, sz * 2); g.restore();
            if (on || view.scale > 0.055) label(pt[0], pt[1], k.name, k.color, 15);
        }));
        /* intruder patrol */
        if (p.intruder) {
            const ob = p.intruder, main = rs[0].track, pts = [];
            if (main.pts.length && ob.hi > ob.lo) { for (let s = ob.lo; s <= ob.hi + 0.1; s += 100) pts.push(M.pointAt(main, Math.min(s, ob.hi), ob.lat || 0)); }
            if (pts.length > 1) { g.strokeStyle = '#ff8a35'; g.lineWidth = 5; g.lineCap = 'round'; g.beginPath(); pts.forEach((q0, i) => { const q = w2s(q0[0], q0[1]); i ? g.lineTo(q[0], q[1]) : g.moveTo(q[0], q[1]); }); g.stroke(); }
            const mx = pts.length ? pts[Math.floor(pts.length / 2)] : null;
            if (mx) {
                circle(mx[0], mx[1], 9, '#ff8a35', sel && sel.type === 'intruder' ? '#fff' : '#401800', sel && sel.type === 'intruder' ? 3 : 1.5);
                label(mx[0], mx[1], 'OBSTACLE', '#ffd0a0', 17);
                label(pts[0][0], pts[0][1], 'LO', '#ffd0a0', -10); label(pts[pts.length - 1][0], pts[pts.length - 1][1], 'HI', '#ffd0a0', -10);
            }
        }
        /* branches points + fork/join */
        (p.branches || []).forEach((b, bi) => {
            const r = rs[bi + 1]; if (!r || !r.track.pts.length) return;
            const f = M.pointAt(rs[0].track, r.track.fork_s, 0), j = M.pointAt(rs[0].track, r.track.join_s, 0);
            circle(f[0], f[1], 5, '#c8a8ff', '#2b1640', 1); circle(j[0], j[1], 5, '#c8a8ff', '#2b1640', 1);
            label(f[0], f[1], 'FORK ' + (bi + 1), '#dcc8ff', -11); label(j[0], j[1], 'JOIN', '#dcc8ff', -11);
            b.points.forEach((q, pi) => {
                const on = sel && sel.type === 'branch' && sel.route === bi + 1 && sel.pi === pi;
                circle(q[0], q[1], on ? 6 : 4, on ? '#fff' : '#d9b8ff', '#301a4a', on ? 2.5 : 1);
            });
            if (b.name) label(rs[bi + 1].track.pts[Math.floor(rs[bi + 1].track.pts.length / 2)][0], rs[bi + 1].track.pts[Math.floor(rs[bi + 1].track.pts.length / 2)][1], b.name, '#d9b8ff', 18);
        });
        /* camera rail anchors */
        (p.camera || []).forEach((a, ai) => {
            if (!rs[0] || !rs[0].track.pts.length) return;
            const pt = M.pointAt(rs[0].track, a[0], 0);
            circle(pt[0], pt[1], 4, '#4fd8ff', '#062434', 1);
            if (ai === 0) label(pt[0], pt[1], 'CAM', '#9fe8ff', -12);
        });
        /* scenery */
        (stage().scenery || []).forEach((sc, si) => {
            const q = w2s(sc.x, sc.z), on = selIs('scenery', undefined, si), r = on ? 8 : 5;
            g.save(); g.translate(q[0], q[1]); g.rotate((sc.angle || 0) * Math.PI / 180);
            g.fillStyle = on ? '#fff' : '#58c8ff'; g.strokeStyle = '#123'; g.lineWidth = on ? 2 : 1;
            g.fillRect(-r, -r, r * 2, r * 2); g.strokeRect(-r, -r, r * 2, r * 2); g.restore();
            label(sc.x, sc.z, 'PROP ' + sc.model, '#9fe0ff', 14);
        });
        /* trick switches: the markers from every level */
        rs.forEach((r, ri) => (r.obj.tricks || []).forEach((t, ti) => {
            if (!r.track.pts.length) return;
            const pt = M.pointAt(r.track, t.s, t.lat || 0), q = w2s(pt[0], pt[1]), on = selIs('trick', ri, ti);
            const fill = t.required ? '#ffc83c' : '#9fd8ff', edge = on ? '#fff' : '#1a1200';
            g.beginPath(); g.moveTo(q[0], q[1] - 12); g.lineTo(q[0] + 11, q[1]); g.lineTo(q[0], q[1] + 12); g.lineTo(q[0] - 11, q[1]); g.closePath();
            g.fillStyle = fill; g.fill(); g.strokeStyle = edge; g.lineWidth = on ? 3 : 1.5; g.stroke();
            g.fillStyle = '#141821'; g.font = 'bold 10px system-ui,sans-serif'; g.textAlign = 'center'; g.textBaseline = 'middle'; g.fillText(t.required ? 'R' : 'O', q[0], q[1] + 0.5);
            label(pt[0], pt[1], (ti + 1) + ' ' + (t.name || 'TRICK'), fill, 20);
        }));
        /* placement drafts */
        if (tool === 'branch' && branchFork !== null && !branchFork.join) {
            const sp = M.pointAt(rs[0].track, branchFork.s, 0); circle(sp[0], sp[1], 7, '#e0c8ff', '#fff', 2); label(sp[0], sp[1], 'FORK: CLICK JOIN', '#e0c8ff', -16);
        }
        if (tool === 'intruder' && intruderLo !== null) {
            const sp = M.pointAt(rs[0].track, intruderLo, 0); circle(sp[0], sp[1], 6, '#ffb060', '#fff', 2); label(sp[0], sp[1], 'LO: CLICK HI', '#ffd0a0', -16);
        }
        /* selected subtle status in corner */
        g.fillStyle = 'rgba(10,12,18,.75)'; g.fillRect(8, 8, 260, 22); g.fillStyle = '#dbe4f0'; g.font = '12px system-ui,sans-serif'; g.textAlign = 'left'; g.textBaseline = 'middle';
        g.fillText(stage().title + ' · part ' + (partI + 1) + '/' + M.parts(stage()).length + ' · loop ' + rs[0].track.len + ' · lane ' + lane, 14, 19);
    }

    /* ---------------------------------------------------------------- editing actions */
    function live() { updateStatus(); draw(); }
    function refresh() { renderStageBar(); renderPalette(); renderInspector(); updateStatus(); draw(); }
    function select(s) { sel = s; branchFork = intruderLo = null; renderInspector(); draw(); }
    function setTool(t) { tool = t; branchFork = intruderLo = null; renderPalette(); draw(); updateStatus(); }
    function partChanged(i) { commitField(); partI = clamp(i, 0, M.parts(stage()).length - 1); sel = null; branchFork = intruderLo = null; view.fit = true; refresh(); }
    function stageChanged(i) { commitField(); cur = clamp(i, 0, stages.length - 1); partI = 0; sel = null; branchFork = intruderLo = null; view.fit = true; refresh(); }

    function nearestRoute(wx, wz) {
        const p = part(), rs = routes(p); let best = null;
        for (const r of rs) {
            if (!r.track.pts.length) continue;
            const n = M.nearestOnTrack(r.track, wx, wz); if (!best || n.dist < best.dist) { best = n; best.route = r.route; }
        }
        return best;
    }
    function snapS(s, len) { let v = Math.round(s / M.STEP) * M.STEP; v = ((v % len) + len) % len; return v; }
    function placeAt(wx, wz) {
        const p = part(), lane = p.loop.lane || 220;
        if (tool === 'scenery') {
            before(); const sc = M.addScenery(stage(), wx, wz, sceneryModel);
            if (!sc) { undoStack.pop(); return; }
            sel = { type: 'scenery', index: stage().scenery.length - 1 }; refresh(); return;
        }
        const nr = nearestRoute(wx, wz);
        if (!nr || nr.dist > Math.max(900, 2600 / Math.max(0.01, view.scale) * 0.12)) return;
        const r = routeInfo(p, nr.route), len = r.track.len; if (!len) return;
        const s = snapS(nr.s, len), lat = clamp(Math.round(nr.lat / 10) * 10, -lane, lane);
        if (tool === 'trickReq' || tool === 'trickOpt') {
            before(); const t = M.addTrick(p, nr.route, s, lat, tool === 'trickReq');
            if (!t) { undoStack.pop(); updateStatus('This part already has 12 switches (the engine limit).'); return; }
            const arr = listOf(p, nr.route, 'trick'); sel = { type: 'trick', route: nr.route, index: arr.length - 1 }; refresh(); return;
        }
        if (tool.startsWith('tile:')) {
            const kind = tool.slice(5); before(); const t = M.addTile(p, nr.route, kind, s, lat);
            if (!t) { undoStack.pop(); updateStatus('This part already has 32 floor tiles (the engine limit).'); return; }
            const arr = listOf(p, nr.route, 'tile'); sel = { type: 'tile', route: nr.route, index: arr.length - 1 }; refresh(); return;
        }
        if (tool === 'intruder') {
            const s100 = clamp(Math.round(nr.s / 100) * 100, 0, Math.max(0, Math.floor(len / 100) * 100));
            if (intruderLo === null) { intruderLo = s100; updateStatus('Obstacle start set at s=' + intruderLo + '. Click the end point on the main loop.'); draw(); return; }
            let lo = Math.min(intruderLo, s100), hi = Math.max(intruderLo, s100);
            if (hi <= lo) { if (hi + 100 <= len) hi += 100; else lo = Math.max(0, lo - 100); }
            if (hi <= lo) { intruderLo = null; updateStatus('The loop is too short for a patrol.'); return; }
            before(); p.intruder = { lo, hi, lat: clamp(Math.round(nr.lat / 10) * 10, -lane, lane) };
            intruderLo = null; sel = { type: 'intruder' }; refresh(); return;
        }
        if (tool === 'branch') {
            if (!branchFork) { branchFork = { s: snapS(nr.s, len) }; updateStatus('Fork set. Click the join point on the main loop.'); draw(); return; }
            before();
            try {
                const b = M.newBranch(p, branchFork.s, s, -1);
                b.tricks = []; b.tiles = [];
                if (!p.branches) p.branches = [];
                if (p.branches.length >= M.MAXBR) { undoStack.pop(); branchFork = null; updateStatus('A part can have at most 4 branches.'); draw(); return; }
                p.branches.push(b);
                const bi = p.branches.length - 1;
                sel = { type: 'branch', route: bi + 1 }; branchFork = null; refresh();
            } catch (e) { undoStack.pop(); branchFork = null; updateStatus('Branch failed: ' + e.message); draw(); }
            return;
        }
    }
    function hitTest(wx, wz) {
        const p = part(), rs = routes(p), tol = 14 / Math.max(0.005, view.scale);
        let best = null, bd = tol * tol;
        const test = (x, z, s) => { const d = (x - wx) ** 2 + (z - wz) ** 2; if (d < bd) { bd = d; best = s; } };
        rs.forEach((r, ri) => {
            if (!r.track.pts.length) return;
            (r.obj.tricks || []).forEach((t, i) => { const q = M.pointAt(r.track, t.s, t.lat || 0); test(q[0], q[1], { type: 'trick', route: ri, index: i }); });
            (r.obj.tiles || []).forEach((t, i) => { const q = M.pointAt(r.track, t.s, t.lat || 0); test(q[0], q[1], { type: 'tile', route: ri, index: i }); });
        });
        (stage().scenery || []).forEach((sc, i) => test(sc.x, sc.z, { type: 'scenery', index: i }));
        if (p.intruder) {
            const mid = (p.intruder.lo + p.intruder.hi) / 2, q = M.pointAt(rs[0].track, mid, p.intruder.lat || 0); test(q[0], q[1], { type: 'intruder' });
        }
        (p.branches || []).forEach((b, bi) => b.points.forEach((q0, pi) => test(q0[0], q0[1], { type: 'branch', route: bi + 1, pi })));
        return best;
    }
    function onDown(ev) {
        const r = cv.getBoundingClientRect(), px = (ev.clientX - r.left) * cv.width / r.width, py = (ev.clientY - r.top) * cv.height / r.height;
        const [wx, wz] = s2w(px, py);
        if (ev.button === 2 || ev.button === 1 || (tool === 'select' && ev.shiftKey)) { pan = { px, py, cx: view.cx, cz: view.cz }; ev.preventDefault(); return; }
        if (ev.button !== 0) return;
        if (tool === 'select') {
            const hit = hitTest(wx, wz);
            if (hit) {
                sel = hit; renderInspector(); draw();
                const p = part(), r0 = routeInfo(p, hit.route || 0);
                let orig = null;
                if (hit.type === 'trick' || hit.type === 'tile') { const o = listOf(p, hit.route || 0, hit.type)[hit.index]; orig = { s: o.s, lat: o.lat }; }
                else if (hit.type === 'scenery') orig = { x: stage().scenery[hit.index].x, z: stage().scenery[hit.index].z };
                else if (hit.type === 'branch') { const q = p.branches[hit.route - 1].points[hit.pi]; orig = { x: q[0], z: q[1] }; }
                drag = { hit, px, py, moved: false, orig };
            } else { pan = { px, py, cx: view.cx, cz: view.cz }; sel = null; renderInspector(); draw(); }
            return;
        }
        placeAt(wx, wz);
    }
    function onMove(ev) {
        const r = cv.getBoundingClientRect(), px = (ev.clientX - r.left) * cv.width / r.width, py = (ev.clientY - r.top) * cv.height / r.height;
        if (pan) {
            view.cx = pan.cx - (px - pan.px) / view.scale; view.cz = pan.cz - (py - pan.py) / view.scale; draw(); return;
        }
        if (!drag) return;
        if (Math.hypot(px - drag.px, py - drag.py) * view.scale < 2 && !drag.moved) return;
        if (!drag.moved) { before(); drag.moved = true; }
        const [wx, wz] = s2w(px, py), p = part(), hit = drag.hit, lane = p.loop.lane || 220;
        if (hit.type === 'trick' || hit.type === 'tile') {
            const tr = trackOf(p, hit.route || 0), n = M.nearestOnTrack(tr, wx, wz), o = listOf(p, hit.route || 0, hit.type)[hit.index];
            o.s = snapS(n.s, tr.len); o.lat = clamp(Math.round(n.lat / 10) * 10, -lane, lane);
        } else if (hit.type === 'scenery') { const o = stage().scenery[hit.index]; o.x = Math.round(wx); o.z = Math.round(wz); }
        else if (hit.type === 'branch') { const q = p.branches[hit.route - 1].points[hit.pi]; q[0] = Math.round(wx); q[1] = Math.round(wz); }
        live();
    }
    function onUp() {
        if (drag) { if (drag.moved) { sel = drag.hit; commitField(); renderInspector(); updateStatus(); } drag = null; }
        if (pan) pan = null;
    }
    cv.addEventListener('mousedown', onDown); window.addEventListener('mousemove', onMove); window.addEventListener('mouseup', onUp);
    cv.addEventListener('contextmenu', e => e.preventDefault());
    cv.addEventListener('wheel', e => {
        e.preventDefault(); const r = cv.getBoundingClientRect(), px = (e.clientX - r.left) * cv.width / r.width, py = (e.clientY - r.top) * cv.height / r.height;
        const [wx, wz] = s2w(px, py); view.scale = clamp(view.scale * (e.deltaY < 0 ? 1.15 : 1 / 1.15), 0.003, 0.6);
        view.cx = wx - (px - cv.width / 2) / view.scale; view.cz = wz - (py - cv.height / 2) / view.scale; view.fit = false; draw();
    }, { passive: false });
    new ResizeObserver(() => { view.fit = true; draw(); }).observe($('canvasWrap'));

    /* ---------------------------------------------------------------- toolbar and palette */
    function renderStageBar() {
        const bar = $('stageBar'); bar.innerHTML = '';
        const selSt = h('select', null, ...stages.map((s, i) => h('option', { value: i, text: (i + 1) + '. ' + s.title + ' (T' + s.id + ')' })));
        selSt.value = cur; selSt.onchange = e => stageChanged(+e.target.value);
        const ps = M.parts(stage());
        const selPart = h('select', null, ...ps.map((p, i) => h('option', { value: i, text: 'Part ' + (i + 1) + ' · ' + M.mainTrack(p).len + ' units' })));
        selPart.value = Math.min(partI, ps.length - 1); selPart.onchange = e => partChanged(+e.target.value);
        bar.append(
            h('span', { class: 'brand' }, '🎯 Mr. Domino 2 Stage Maker'),
            selSt, selPart,
            button('＋ New stage', () => {
                const id = Math.max(1, ...stages.map(s => s.id)) + 1; before(); stages.push(M.defaultStage(id)); cur = stages.length - 1; partI = 0; sel = null; view.fit = true; refresh();
            }),
            button('⧉ Duplicate', () => {
                const id = Math.max(1, ...stages.map(s => s.id)) + 1, c = M.clone(stage()); c.id = id; c.track = 'T' + id; c.title = (c.title + ' COPY').slice(0, 28);
                before(); stages.push(c); cur = stages.length - 1; partI = 0; sel = null; view.fit = true; refresh();
            }),
            button('↶ Undo', undo, '', 'Ctrl+Z'), button('↷ Redo', redo, '', 'Ctrl+Y'),
            button('⌖ Fit view', () => { view.fit = true; draw(); }),
            button('✓ Validate', () => { updateStatus('Validation complete: ' + M.validate(stage()).length + ' problem(s).'); }),
            button('⬇ Export stage JSON', exportJson, 'go'),
            button('🚀 Export + Build', exportBuild, 'go', 'Validate every stage, download domino2_build.json, then run the one build command'),
            button('📥 Load stage JSON', () => $('fileIn').click()),
            button('📋 Copy JSON', copyJson)
        );
    }
    function renderPalette() {
        const pal = $('palette'); pal.innerHTML = '';
        pal.append(h('h3', null, 'Select / place'));
        const addTool = (id, name, note, color) => {
            const b = h('button', { class: 'tool' + (tool === id ? ' on' : ''), title: note || '', onclick: () => setTool(id) }, h('span', { class: 'dot', style: 'background:' + (color || '#aaa') }), name);
            pal.append(b);
        };
        addTool('select', 'Select / drag', 'Click an object to edit it. Drag objects or empty space to pan. Wheel zooms.', '#dbe4f0');
        pal.append(h('h3', null, 'Trick switches (markers)'));
        addTool('trickReq', 'Required trick switch', 'Gold diamond: must fire to clear the stage.', '#ffc83c');
        addTool('trickOpt', 'Optional trick switch', 'Blue diamond: extra trick, not required to clear.', '#9fd8ff');
        pal.append(h('h3', null, 'Floor tiles'));
        M.TILE_KINDS.forEach(k => addTool('tile:' + k.id, k.name, k.note, k.color));
        pal.append(h('h3', null, 'Obstacle'));
        addTool('intruder', 'Intruder patrol', 'Click the patrol start, then the patrol end on the main loop. Makes Dom reel and shoves him into the next lane.', '#ff8a35');
        pal.append(h('h3', null, 'Alternate route'));
        addTool('branch', 'Branch route', 'Click the fork on the main loop, then the join. Then edit its waypoints and place branch switches/tiles.', '#c8a8ff');
        pal.append(h('h3', null, 'Scenery prop'));
        addTool('scenery', 'Scenery prop', 'Click the map to place a static prop from the stage prop file.', '#58c8ff');
        const mi = h('input', { type: 'number', min: 0, max: 255, value: sceneryModel, style: 'width:58px' });
        mi.onchange = () => { sceneryModel = clamp(int(mi.value, 0), 0, 255); mi.value = sceneryModel; };
        pal.append(h('label', { class: 'fld' }, 'Prop model # ', mi));
        pal.append(h('p', { class: 'hint' }, 'Tip: pick a tool, then click the course. Markers snap to the loop at their s and lat. Required and optional switches, all eleven tile kinds (including the old levels\' stall, drag, goal, jump, drop and drain tiles), the patrolling obstacle, branches and scenery props are all here.'));
    }
    function addPart() {
        before(); const ps = M.makeMultiPart(stage()); if (ps.length >= 3) { undoStack.pop(); updateStatus('A stage can have at most 3 parts.'); return; }
        ps.push(M.newPart()); partI = ps.length - 1; sel = null; view.fit = true; refresh();
    }
    function removePart() {
        const st = stage(), ps = M.parts(st); if (!st.parts || ps.length <= 1) return;
        before(); st.parts.splice(Math.min(partI, ps.length - 1), 1); partI = clamp(partI, 0, st.parts.length - 1); sel = null; view.fit = true; refresh();
    }
    function flattenStage() {
        const st = stage(); if (!st.parts || st.parts.length !== 1) return;
        before(); const p = st.parts[0]; st.loop = p.loop; st.tricks = p.tricks; st.tiles = p.tiles; st.intruder = p.intruder; if (p.branches && p.branches.length) st.branches = p.branches; delete st.parts;
        partI = 0; sel = null; view.fit = true; refresh();
    }

    /* ---------------------------------------------------------------- inspector */
    function heightsEditor(obj, after) {
        const hts = obj.heights = obj.heights || { mode: 'none' }, wrap = h('div', { class: 'sub' });
        const ms = h('select', null, ...[['none', 'None (flat 0)'], ['const', 'Constant height'], ['knots', 'Height knots'], ['list', 'Per-sample list']].map(([v, n]) => h('option', { value: v, text: n })));
        ms.value = hts.mode || 'none';
        ms.onchange = () => {
            remember(); obj.heights = { mode: ms.value };
            if (ms.value === 'const') obj.heights.y = 0;
            if (ms.value === 'knots') { let len = 1000; try { len = M.mainTrack(part()).len; } catch (e) { } obj.heights.knots = [[0, 0], [len, 0]]; }
            if (ms.value === 'list') { let n = 1; try { n = M.mainTrack(part()).pts.length; } catch (e) { } obj.heights.values = Array(n).fill(0); }
            commitField(); after(); renderInspector(); draw(); updateStatus();
        };
        wrap.append(h('label', { class: 'fld' }, 'Height mode ', ms));
        if (hts.mode === 'const') wrap.append(fnum(hts, 'y', -10000, 10000, 10, 'Y', after));
        if (hts.mode === 'knots') {
            hts.knots.forEach((q, i) => {
                const sx = h('input', { type: 'number', value: q[0], style: 'width:64px' }), sy = h('input', { type: 'number', value: q[1], style: 'width:64px' });
                sx.onfocus = remember; sy.onfocus = remember;
                sx.onchange = () => { q[0] = int(sx.value, 0); commitField(); after(); }; sy.onchange = () => { q[1] = int(sy.value, 0); q[1] = int(sy.value, 0); commitField(); after(); };
                wrap.append(row(sx, sy, button('✕', () => { if (hts.knots.length <= 2) return; before(); hts.knots.splice(i, 1); refresh(); }, 'mini alt')));
            });
            wrap.append(button('+ Height knot', () => { before(); const k = hts.knots, last = k[k.length - 1] || [0, 0]; k.push([last[0] + 500, last[1]]); refresh(); }, 'mini'));
        }
        if (hts.mode === 'list') {
            const ta = h('textarea', { rows: 2, style: 'width:100%' }); ta.value = (hts.values || []).join(', ');
            ta.onfocus = remember; ta.onchange = () => { hts.values = ta.value.split(',').map(v => int(v.trim(), 0)); commitField(); after(); updateStatus(); };
            wrap.append(ta, h('p', { class: 'hint' }, 'Comma-separated heights, one per track sample.'));
        }
        return wrap;
    }
    function loopEditor(p) {
        const lp = p.loop, wrap = h('div', { class: 'sub' });
        const kind = h('select', null, ...[['rounded_rect', 'Rounded rectangle'], ['waypoints', 'Waypoints loop']].map(([v, n]) => h('option', { value: v, text: n })));
        kind.value = lp.kind;
        kind.onchange = () => {
            remember();
            if (kind.value === 'waypoints' && !lp.points) {
                const r = lp.rect || [-2500, -1850, 2500, 1850];
                lp.points = [[r[0], r[1]], [r[2], r[1]], [r[2], r[3]], [r[0], r[3]]]; delete lp.rect; delete lp.r; delete lp.start_x; lp.fillet = lp.fillet || 250;
            } else if (kind.value === 'rounded_rect' && !lp.rect) {
                const xs = (lp.points || [[-2500, -1850], [2500, 1850]]).map(q => q[0]), zs = (lp.points || []).map(q => q[1]);
                lp.rect = [Math.min(...xs), Math.min(...zs), Math.max(...xs), Math.max(...zs)]; lp.r = 300; lp.start_x = lp.rect[0]; delete lp.points;
            }
            lp.kind = kind.value; commitField(); view.fit = true; renderInspector(); draw(); updateStatus();
        };
        wrap.append(h('label', { class: 'fld' }, 'Shape ', kind));
        if (lp.kind === 'rounded_rect') {
            if (!Array.isArray(lp.rect)) lp.rect = [-2500, -1850, 2500, 1850];
            wrap.append(row(...['x0', 'z0', 'x1', 'z1'].map((n, i) => {
                const inp = h('input', { type: 'number', value: lp.rect[i], style: 'width:74px', title: n });
                inp.onfocus = remember; inp.onchange = () => { lp.rect[i] = int(inp.value, lp.rect[i]); commitField(); view.fit = true; live(); };
                return h('label', { class: 'fld' }, n + ' ', inp);
            })));
            wrap.append(row(fnum(lp, 'r', 1, 20000, 10, 'Corner r'), fnum(lp, 'start_x', -50000, 50000, 10, 'Start x')));
        } else {
            lp.points = lp.points || [[-2500, 0], [0, -1850], [2500, 0], [0, 1850]];
            lp.points.forEach((q, i) => {
                const ix = h('input', { type: 'number', value: q[0], style: 'width:72px' }), iz = h('input', { type: 'number', value: q[1], style: 'width:72px' });
                ix.onfocus = remember; iz.onfocus = remember;
                ix.onchange = () => { q[0] = int(ix.value, q[0]); commitField(); live(); }; iz.onchange = () => { q[1] = int(iz.value, q[1]); commitField(); live(); };
                wrap.append(row(h('b', null, (i + 1) + '.'), ix, iz, button('✕', () => { if (lp.points.length <= 3) return; before(); lp.points.splice(i, 1); refresh(); }, 'mini alt')));
            });
            wrap.append(row(button('+ Waypoint', () => { before(); const q = lp.points, a = q[q.length - 1], b = q[0]; q.push([Math.round((a[0] + b[0]) / 2), Math.round((a[1] + b[1]) / 2)]); refresh(); }, 'mini'),
                fnum(lp, 'fillet', 0, 5000, 10, 'Fillet', live)));
        }
        wrap.append(row(fnum(lp, 'lane', 1, 380, 5, 'Lane half-width', live)));
        const rot = h('input', { type: 'checkbox' }); rot.checked = !!lp.rotate_to;
        rot.onchange = () => { remember(); if (rot.checked) lp.rotate_to = [0, 0]; else delete lp.rotate_to; commitField(); renderInspector(); draw(); };
        wrap.append(h('label', { class: 'fld chk' }, rot, ' Rotate loop start to point'));
        if (lp.rotate_to) wrap.append(row(fnum(lp.rotate_to, 0, -50000, 50000, 10, 'start x', live), fnum(lp.rotate_to, 1, -50000, 50000, 10, 'start z', live)));
        wrap.append(h('h4', null, 'Heights'), heightsEditor(lp, live));
        return wrap;
    }
    /* camera rail: cyclic anchors [s, back, height, pitch, yaw_offset, side] blended by the engine chase camera */
    function cameraEditor(p, after) {
        const wrap = h('div', { class: 'sub' }), cam = p.camera = p.camera || [];
        let len = 3000; try { len = M.mainTrack(p).len; } catch (e) { }
        wrap.append(h('p', { class: 'hint' }, 'Cyclic rail around the loop: s = course position, back = chase distance (200..1200), height = camera height (120..1200), pitch = downward tilt in degrees (0..70), yaw = view yaw offset in degrees (-45..45), side = side offset (-200..220; positive keeps Dom left, negative moves him right). The engine blends between anchors.'));
        cam.forEach((a, i) => {
            const sort = () => { cam.sort((x, y) => x[0] - y[0]); renderInspector(); after(); };
            wrap.append(row(h('b', null, '#' + (i + 1)),
                fnum(a, 0, 0, Math.max(0, len - 1), 32, 's', sort),
                fnum(a, 1, 200, 1200, 5, 'back', after), fnum(a, 2, 120, 1200, 5, 'height', after),
                fnum(a, 3, 0, 70, 1, 'pitch', after), fnum(a, 4, -45, 45, 1, 'yaw', after),
                fnum(a, 5, -200, 220, 5, 'side', after),
                button('✕', () => { if (cam.length <= 2) { updateStatus('A camera rail needs at least 2 anchors.'); return; } before(); cam.splice(i, 1); refresh(); }, 'mini alt')));
        });
        wrap.append(button('+ Camera anchor', () => {
            if (cam.length >= M.MAXCAM) { updateStatus('A camera rail can have at most ' + M.MAXCAM + ' anchors.'); return; }
            before(); const s = cam.length ? (cam[cam.length - 1][0] + Math.round(len / (cam.length + 1))) % len : 0;
            const c = M.cameraAt({ camera: cam }, s); cam.push([Math.round(s), c.back, c.height, c.pitch, c.yaw, c.side]);
            cam.sort((x, y) => x[0] - y[0]); refresh();
        }, 'mini'));
        if (!cam.length) wrap.append(button('Build rail from loop', () => { before(); p.camera = []; const n = 8; for (let k = 0; k < n; k++) { const s = Math.round(k * len / n); const c = M.cameraAt({ camera: [] }, s); p.camera.push([s, c.back, c.height, c.pitch, c.yaw, c.side]); } refresh(); }, 'mini'));
        return wrap;
    }
    /* the sequel's own stage rule for this part: freezer, lift, spill, mirror, tide, timetable, conveyor or playroom */
    function ruleEditor(p, after) {
        const wrap = h('div', { class: 'sub' });
        let len = 16000; try { len = M.mainTrack(p).len; } catch (e) { }
        const kinds = [['', 'No rule']].concat(M.RULE_KINDS.map(k => [k.id, k.name]));
        const ksel = h('select', null, ...kinds.map(([v, n]) => h('option', { value: v, text: n })));
        ksel.value = p.rule && M.RULE_BY_ID[p.rule.kind] ? p.rule.kind : '';
        ksel.onchange = () => {
            remember();
            if (!ksel.value) delete p.rule; else p.rule = M.ruleDefault(ksel.value, len);
            commitField(); renderInspector(); after();
        };
        wrap.append(h('label', { class: 'fld' }, 'Stage rule ', ksel));
        if (p.rule && M.RULE_BY_ID[p.rule.kind]) {
            const r = p.rule, rk = M.RULE_BY_ID[r.kind];
            wrap.append(h('p', { class: 'hint' }, rk.note));
            if (rk.spatial) {
                wrap.append(row(fnum(r, 's', 0, Math.max(0, len - 100), 100, 'Start s', after), fnum(r, 'len', 100, len, 100, 'Length', after)));
                wrap.append(h('p', { class: 'hint' }, 'Spatial rule: s..s+len must sit inside the ' + len + ' unit main loop (len >= 100).'));
            } else if (rk.id === 'mirror') {
                wrap.append(h('p', { class: 'hint' }, 'Screen flip has a fixed 600 frame cycle (300 normal, 300 mirrored); len stays 0.'));
            } else {
                wrap.append(row(fnum(r, 'len', 60, 3600, 20, 'Period (frames)', after)));
                wrap.append(h('p', { class: 'hint' }, 'Timed rule: len is the period in frames (60 or more).'));
            }
        }
        wrap.append(h('p', { class: 'hint' }, 'The rule is the sequel\'s own twist for this stage or part. One rule per part; pick none for a plain stage.'));
        return wrap;
    }
    function deleteSelected() {
        if (!sel) return; const p = part(); before();
        if (sel.type === 'trick') { const a = listOf(p, sel.route || 0, 'trick'), i = sel.route > 0 ? sel.index : sel.index; a.splice(i, 1); }
        else if (sel.type === 'tile') { listOf(p, sel.route || 0, 'tile').splice(sel.index, 1); }
        else if (sel.type === 'scenery') { stage().scenery.splice(sel.index, 1); }
        else if (sel.type === 'branch') { p.branches.splice(sel.route - 1, 1); }
        else if (sel.type === 'intruder') { p.intruder = { lo: 0, hi: 100, lat: 100 }; }
        sel = null; refresh();
    }
    function selectedEditor() {
        if (!sel) return h('p', { class: 'hint' }, 'Click an object on the map or pick one from the lists below. Use a palette tool to place new switches, tiles, obstacles, branches and scenery.');
        const p = part(), wrap = h('div', { class: 'selbox' });
        if (sel.type === 'trick') {
            const t = listOf(p, sel.route || 0, 'trick')[sel.index]; if (!t) { sel = null; return selectedEditor(); }
            wrap.append(h('h3', null, 'Trick switch ' + (sel.route ? '(branch ' + sel.route + ')' : '(main loop)')),
                ftext(t, 'name', 16, 'Name', live, true),
                row(fnum(t, 's', 0, 1000000, 32, 's', live), fnum(t, 'lat', -380, 380, 5, 'lat', live)),
                row(fnum(t, 'prop', 0, 255, 1, 'Prop model', live), fnum(t, 'refund', 0, 255, 5, 'Refund dominoes', live)),
                fbool(t, 'required', 'Required to clear the stage', live));
            if (!t.fx || !M.FX_BY_ID[t.fx]) t.fx = 'hop';
            if (!M.TRICK_VALUES.includes(t.val)) t.val = 150;
            const fxd = M.FX_BY_ID[t.fx];
            if (!M.isInt(t.fa)) t.fa = fxd.fa;
            if (!M.isInt(t.fb)) t.fb = fxd.fb;
            wrap.append(row(
                fsel(t, 'val', M.TRICK_VALUES.map(v => [v, v + ' points']), 'Trick value', live),
                fsel(t, 'fx', M.FX_KINDS.map(x => [x.id, x.name]), 'Motion', () => {
                    const d = M.fxDefaults(t.fx); t.fa = d.fa; t.fb = d.fb; renderInspector(); draw();
                })));
            wrap.append(row(fnum(t, 'fa', 0, 4000, 5, fxd.faLabel, live), fnum(t, 'fb', 0, 4000, 1, fxd.fbLabel, live)));
            wrap.append(h('p', { class: 'hint' }, 'The motion plays in the cutscene when the falling row hits this switch; then the reaction knocks the next row standing on a marked spot (switch or hint tile) down. Value = points x chain link. fa/fb are the motion\'s own distance/height and turns/hold frames (0 uses the default: ' + fxd.fa + ' / ' + fxd.fb + ').'));
            if (p.branches && sel.route > 0) wrap.append(h('p', { class: 'hint' }, 'Branch switch: placed on alternate route ' + sel.route + '.'));
            wrap.append(row(button('🗑 Delete switch', deleteSelected, 'alt'), button('⧉ Duplicate', () => { before(); const c = M.clone(t); c.s = (c.s + 256) % Math.max(1, trackOf(p, sel.route || 0).len); c.name = M.trickName(p, t.required ? 'TRICK' : 'EXTRA'); listOf(p, sel.route || 0, 'trick').push(c); sel.index = listOf(p, sel.route || 0, 'trick').length - 1; refresh(); })));
        } else if (sel.type === 'tile') {
            const t = listOf(p, sel.route || 0, 'tile')[sel.index], k = M.TILE_BY_ID[t.kind];
            wrap.append(h('h3', null, 'Floor tile ' + (sel.route ? '(branch ' + sel.route + ')' : '(main loop)')),
                fsel(t, 'kind', M.TILE_KINDS.map(x => [x.id, x.name + ' — ' + x.note]), 'Kind', () => {
                    before(); const need = M.TILE_NEEDS[t.kind] || [], len = trackOf(p, sel.route || 0).len || 1000;
                    for (const x of ['to_s', 'to_lat']) if (need.indexOf(x) >= 0 && !M.isInt(t[x])) t[need.indexOf(x) === 0 ? 'to_s' : 'to_lat'] = x === 'to_s' ? (t.s + 160) % len : t.lat;
                    renderInspector(); draw(); updateStatus();
                }),
                h('p', { class: 'hint' }, k.note),
                row(fnum(t, 's', 0, 1000000, 32, 's', live), fnum(t, 'lat', -380, 380, 5, 'lat', live)));
            if (t.kind === 'jump' || t.kind === 'drop' || t.kind === 'drain' || 'to_s' in t || 'to_lat' in t) {
                if ((M.TILE_NEEDS[t.kind] || []).indexOf('to_s') >= 0 && !M.isInt(t.to_s)) t.to_s = (t.s + 160) % Math.max(1, trackOf(p, sel.route || 0).len);
                if ((M.TILE_NEEDS[t.kind] || []).indexOf('to_lat') >= 0 && !M.isInt(t.to_lat)) t.to_lat = t.lat;
                wrap.append(row('to_s ' in t ? fnum(t, 'to_s', 0, 1000000, 32, 'to_s (landing)', live) : null, 'to_lat' in t ? fnum(t, 'to_lat', -380, 380, 5, 'to_lat (landing)', live) : null));
            }
            wrap.append(button('🗑 Delete tile', deleteSelected, 'alt'));
        } else if (sel.type === 'intruder') {
            wrap.append(h('h3', null, 'Intruder obstacle'), h('p', { class: 'hint' }, 'The patrol walks the main loop from lo to hi in 100-unit legs. Difference must be a multiple of 100.'),
                row(fnum(p.intruder, 'lo', 0, 1000000, 100, 'lo (start)', live), fnum(p.intruder, 'hi', 0, 1000000, 100, 'hi (end)', live), fnum(p.intruder, 'lat', -380, 380, 5, 'lat', live)),
                button('↺ Reset obstacle', deleteSelected, 'alt'));
        } else if (sel.type === 'branch') {
            const b = p.branches[sel.route - 1]; if (!b) { sel = null; return selectedEditor(); }
            wrap.append(h('h3', null, 'Branch route ' + sel.route), ftext(b, 'name', 24, 'Name', live), fsel(b, 'side', [[1, 'Left lane (+ side)'], [-1, 'Right lane (- side)']], 'Fork side', live),
                fnum(b, 'fillet', 0, 5000, 10, 'Fillet', live));
            wrap.append(h('h4', null, 'Waypoints (fork ... join)'));
            (b.points || []).forEach((q, pi) => {
                const ix = h('input', { type: 'number', value: q[0], style: 'width:72px' }), iz = h('input', { type: 'number', value: q[1], style: 'width:72px' });
                ix.onfocus = remember; iz.onfocus = remember;
                ix.onchange = () => { q[0] = int(ix.value, q[0]); commitField(); live(); }; iz.onchange = () => { q[1] = int(iz.value, q[1]); commitField(); live(); };
                wrap.append(row(h('b', null, (pi + 1) + '.'), ix, iz, button('✕', () => { if (b.points.length <= 2) return; before(); b.points.splice(pi, 1); refresh(); }, 'mini alt')));
            });
            wrap.append(button('+ Waypoint', () => {
                before(); const q = b.points, a = q[q.length - 2], z = q[q.length - 1];
                q.splice(q.length - 1, 0, [Math.round((a[0] + z[0]) / 2) + 120, Math.round((a[1] + z[1]) / 2)]); refresh();
            }, 'mini'));
            wrap.append(h('h4', null, 'Branch heights'), heightsEditor(b, live));
            wrap.append(button('🗑 Delete branch', deleteSelected, 'alt'));
        } else if (sel.type === 'scenery') {
            const sc = stage().scenery[sel.index]; if (!sc) { sel = null; return selectedEditor(); }
            wrap.append(h('h3', null, 'Scenery prop ' + (sel.index + 1)),
                row(fnum(sc, 'x', -50000, 50000, 10, 'x', live), fnum(sc, 'y', -10000, 10000, 10, 'y', live), fnum(sc, 'z', -50000, 50000, 10, 'z', live)),
                row(fnum(sc, 'model', 0, 255, 1, 'Model #', live), fnum(sc, 'angle', 0, 359, 15, 'Angle', live), fnum(sc, 'variant', 0, 255, 1, 'Variant', live)),
                button('🗑 Delete prop', deleteSelected, 'alt'));
        }
        return wrap;
    }
    function renderInspector() {
        const ins = $('inspector'), st = stage(), p = part(); ins.innerHTML = '';
        ins.append(selectedEditor());

        const dLoop = h('details', { class: 'panel' }, h('summary', null, '🗺 Course loop & heights'), loopEditor(p)); ins.append(dLoop);
        const dCam = h('details', { class: 'panel' }, h('summary', null, '🎥 Camera rail (' + ((p.camera || []).length) + ' anchors)'), cameraEditor(p, live)); ins.append(dCam);
        const dRule = h('details', { class: 'panel' }, h('summary', null, '⚙ Stage rule' + (p.rule && M.RULE_BY_ID[p.rule.kind] ? ': ' + M.RULE_BY_ID[p.rule.kind].name : ' (none)')), ruleEditor(p, live)); ins.append(dRule);
        if (p.rule) dRule.open = true;

        const dStage = h('details', { class: 'panel' }, h('summary', null, '🎴 Stage card, numbers, ranks & assets'));
        const meta = h('div', { class: 'sub' });
        meta.append(ftext(st, 'title', 28, 'Title', live, true), ftext(st, 'sub', 40, 'Subtitle', live, true));
        meta.append(ftext(st, 'story', 50, 'Story line', live, true));
        meta.append(h('p', { class: 'hint' }, 'The story line is the one-line thread shown on the stage card (at most 50 allowed uppercase characters).'));
        if (!M.isInt(st.music)) st.music = 0;
        meta.append(fsel(st, 'music', M.MUSIC_TRACKS.map(m => [m.track, m.name]), 'Stage music', live));
        meta.append(h('p', { class: 'hint' }, 'Stage music picks one of the owner\'s seven CD-DA songs (tracks 2..8); stage order keeps the engine\'s built-in mapping.'));
        meta.append(fbool(st, 'demo', 'Title attract demo (plays by itself after the title is left idle)', live));
        if (Array.isArray(st.blurb)) { st.blurb.forEach((l, i) => { st.blurb[i] = String(l); meta.append(ftext(st.blurb, i, 50, 'Blurb ' + (i + 1), live, true)); }); }
        const idInp = h('input', { type: 'number', min: 1, max: 99, value: st.id, style: 'width:60px' });
        idInp.onfocus = remember; idInp.onchange = () => { st.id = clamp(int(idInp.value, st.id), 1, 99); st.track = 'T' + st.id; commitField(); refresh(); };
        meta.append(row(h('label', { class: 'fld' }, 'Stage id ', idInp), fnum(st, 'supply', 1, 500, 5, 'Dominoes', live)));
        meta.append(h('h4', null, 'Rank thresholds (TOWN → UNIVERSE)'));
        const ranks = h('div', { class: 'row wrap' }); st.ranks.forEach((v, i) => { ranks.append(fnum(st.ranks, i, 1, 9999999, 100, M.RANKWORD[i], live)); });
        meta.append(ranks);
        meta.append(h('h4', null, 'Rival table (10 descending scores)'));
        const rv = h('div', { class: 'sub' }); st.rivals.forEach((r, i) => rv.append(row(h('b', null, (i + 1) + '.'), ftext(r, 'name', 10, 'Name', live, true), fnum(r, 'score', 0, 999999, 100, 'Score', live))));
        meta.append(rv);
        meta.append(h('h4', null, 'Card, asset files & prop indices'));
        meta.append(row(ftext(st.assets, 'floor', 16, 'Floor', live, true), ftext(st.assets, 'props', 16, 'Props', live, true)));
        meta.append(row(ftext(st.assets, 'pal', 16, 'Palette', live, true), ftext(st.assets, 'y256', 16, 'Y256', live, true)));
        const tex = st.assets.tex = st.assets.tex || [];
        tex.forEach((v, i) => { const inp = h('input', { type: 'text', maxlength: 16, value: v }); inp.onfocus = remember; inp.onchange = () => { tex[i] = inp.value.toUpperCase().slice(0, 16); commitField(); live(); }; meta.append(row(h('b', null, 'Tex ' + (i + 1)), inp, tex.length > 1 ? button('✕', () => { before(); tex.splice(i, 1); refresh(); }, 'mini alt') : null)); });
        if (tex.length < 5) meta.append(button('+ Texture page', () => { before(); tex.push('S1' + (tex.length + 10) + '.BIN'); refresh(); }, 'mini'));
        meta.append(row(fnum(st.assets, 'y256_x', 0, 1024, 16, 'y256 x', live), fnum(st.assets, 'char_x', 0, 1024, 16, 'char x', live), fnum(st.assets, 'char_y', 0, 512, 16, 'char y', live), fnum(st.assets, 'char_tp', 0, 31, 1, 'char tpage', live)));
        meta.append(row(fnum(st.props, 'domino', 0, 255, 1, 'Domino prop', live), fnum(st.props, 'pad', 0, 255, 1, 'Pad prop', live), fnum(st.props, 'side', 0, 500, 5, 'Side', live), fnum(st.props, 'dom_dy', -500, 500, 5, 'Dom dy', live)));
        dStage.append(meta); ins.append(dStage);

        const dParts = h('details', { class: 'panel' }, h('summary', null, '🧩 Parts (' + M.parts(st).length + '/3)'));
        const pp = h('div', { class: 'sub' });
        M.parts(st).forEach((q, i) => pp.append(button((i === partI ? '● ' : '○ ') + 'Part ' + (i + 1) + ' · ' + (() => { try { return M.mainTrack(q).len + ' units'; } catch (e) { return 'invalid'; } })(), () => partChanged(i), i === partI ? 'on mini' : 'mini')));
        pp.append(row(button('+ Add part', addPart, 'mini'), st.parts && st.parts.length > 1 ? button('− Remove part', removePart, 'mini alt') : null, st.parts && st.parts.length === 1 ? button('Flatten to one part', flattenStage, 'mini') : null));
        pp.append(h('p', { class: 'hint' }, 'A stage has one course, or up to three parts played in order (like the Domino Factory).'));
        dParts.append(pp); ins.append(dParts);

        const dTricks = h('details', { class: 'panel' }, h('summary', null, '◆ Trick switches (' + routes(p).reduce((a, r) => a + (r.obj.tricks || []).length, 0) + '/12)'));
        const tl = h('div', { class: 'sub' });
        routes(p).forEach((r, ri) => {
            const arr = r.obj.tricks || [], need = arr.filter(t => t.required).length;
            if (!ri && arr.length) tl.append(h('h4', null, 'Main loop · ' + need + ' required'));
            if (ri) tl.append(h('h4', null, 'Branch ' + ri + ' · ' + (r.obj.name || '') + ' · ' + need + ' required'));
            arr.forEach((t, i) => tl.append(h('div', { class: 'li' + (selIs('trick', ri, i) ? ' on' : '') }, h('span', { class: 'co', onclick: () => select({ type: 'trick', route: ri, index: i }) }, (t.required ? 'R ' : 'O ') + t.name + '  s=' + t.s + ' lat=' + t.lat), button('✕', () => { before(); arr.splice(i, 1); if (sel && sel.type === 'trick' && sel.route === ri && sel.index === i) sel = null; refresh(); }, 'mini alt'))));
        });
        if (!tl.children.length) tl.append(h('p', { class: 'hint' }, 'No switches yet. Pick Required or Optional switch in the palette and click the course.'));
        dTricks.append(tl); ins.append(dTricks);

        const dTiles = h('details', { class: 'panel' }, h('summary', null, '▦ Floor tiles (' + routes(p).reduce((a, r) => a + (r.obj.tiles || []).length, 0) + '/32)'));
        const tl2 = h('div', { class: 'sub' });
        routes(p).forEach((r, ri) => {
            const arr = r.obj.tiles || []; if (!arr.length) return;
            tl2.append(h('h4', null, ri ? 'Branch ' + ri + ' tiles' : 'Main loop tiles'));
            arr.forEach((t, i) => tl2.append(h('div', { class: 'li' + (selIs('tile', ri, i) ? ' on' : '') }, h('span', { class: 'co', onclick: () => select({ type: 'tile', route: ri, index: i }) }, (M.TILE_BY_ID[t.kind] ? M.TILE_BY_ID[t.kind].name : t.kind) + '  s=' + t.s + ' lat=' + t.lat + (M.isInt(t.to_s) ? ' to_s=' + t.to_s : '') + (M.isInt(t.to_lat) ? ' to_lat=' + t.to_lat : '')), button('✕', () => { before(); arr.splice(i, 1); if (sel && sel.type === 'tile' && sel.route === ri && sel.index === i) sel = null; refresh(); }, 'mini alt'))));
        });
        if (!tl2.children.length) tl2.append(h('p', { class: 'hint' }, 'No floor tiles yet. Pick a tile kind in the palette and click the course.'));
        dTiles.append(tl2); ins.append(dTiles);

        const scenery = st.scenery || [];
        const dSc = h('details', { class: 'panel' }, h('summary', null, '🌳 Scenery props (' + scenery.length + ')'));
        const sl = h('div', { class: 'sub' });
        scenery.forEach((sc, i) => sl.append(h('div', { class: 'li' + (selIs('scenery', undefined, i) ? ' on' : '') }, h('span', { class: 'co', onclick: () => select({ type: 'scenery', index: i }) }, 'Prop ' + sc.model + ' @ ' + sc.x + ', ' + sc.z + ' y=' + sc.y + ' angle ' + sc.angle), button('✕', () => { before(); scenery.splice(i, 1); if (sel && sel.type === 'scenery' && sel.index === i) sel = null; refresh(); }, 'mini alt'))));
        if (!scenery.length) sl.append(h('p', { class: 'hint' }, 'Pick Scenery prop in the palette, choose a model number, then click the map.'));
        dSc.append(sl); ins.append(dSc);

        const dHelp = h('details', { class: 'panel' }, h('summary', null, '❔ What each marker does'),
            h('p', { class: 'hint' }, 'Required tricks clear the stage. Optional tricks pay extra. Tiles change Dom\'s run. The obstacle reels Dom and shoves him into the next lane (no death, it does not block the course). Branches are alternate routes with their own switches, tiles and heights. Scenery is static art from the stage prop file.'),
            h('p', { class: 'hint' }, 'Export JSON replaces games_source/mr_domino_2_psx/stages/stageNN.json (id must be unique), then run python3 tools/make_track.py and python3 tools/stage_data.py to rebuild the C tables. The engine supports up to 12 switches, 32 floor tiles and 4 hint tiles a part.'),
            h('p', { class: 'hint' }, 'Export + Build validates every stage, downloads domino2_build.json and prints the one command that rebuilds everything: python3 tools/editor_build.py ~/Downloads/domino2_build.json (add --no-art, --no-iso or --serve as needed).'));
        ins.append(dHelp);
        if (ins.querySelectorAll('details').length && dLoop) dLoop.open = true;
    }
    function updateStatus(msg) {
        const errs = M.validate(stage());
        const box = $('status'); box.className = errs.length ? 'bad' : 'good';
        if (msg) box.dataset.msg = msg; else delete box.dataset.msg;
        box.innerHTML = '';
        box.append(h('b', null, errs.length ? '⚠ ' + errs.length + ' problem(s)' : '✅ Valid stage: ready for stage_data.py'));
        if (errs.length) box.append(h('ul', null, ...errs.slice(0, 12).map(e => h('li', null, e))), errs.length > 12 ? h('small', null, '+' + (errs.length - 12) + ' more') : '');
        else if (box.dataset.msg) box.append(h('small', null, box.dataset.msg));
    }
    function exportJson() {
        const text = M.exportJson(stage()), id = String(stage().id).padStart(2, '0'), a = h('a', { href: URL.createObjectURL(new Blob([text], { type: 'application/json' })), download: 'stage' + id + '.json' });
        document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 2000);
        updateStatus('Exported stage' + id + '.json (' + text.length + ' bytes).');
    }
    /* C6 one-click export -> build: validate the whole stage set, download one bundle, print the build command */
    function validateAll() {
        const errs = [], ids = new Set();
        stages.forEach((s, i) => {
            M.validate(s).forEach(e => errs.push('stage ' + (i + 1) + ' (' + (s.title || '?') + '): ' + e));
            if (M.isInt(s.id)) { if (ids.has(s.id)) errs.push('stage id ' + s.id + ' is used twice'); ids.add(s.id); }
        });
        return errs;
    }
    function buildBundle() {
        return { tool: 'domino2-stage-builder', version: 1, builtBy: 'Mr. Domino 2 Stage Maker', stages: stages.map(s => JSON.parse(M.exportJson(s))) };
    }
    function exportBuild() {
        const errs = validateAll();
        if (errs.length) { updateStatus(errs[0] + (errs.length > 1 ? ' (+' + (errs.length - 1) + ' more)' : '')); return; }
        const text = JSON.stringify(buildBundle(), null, 1) + '\n';
        const a = h('a', { href: URL.createObjectURL(new Blob([text], { type: 'application/json' })), download: 'domino2_build.json' });
        document.body.append(a); a.click(); a.remove(); setTimeout(() => URL.revokeObjectURL(a.href), 2000);
        const cmd = 'python3 tools/editor_build.py ~/Downloads/domino2_build.json';
        const bh = $('buildHelp');
        if (bh) { bh.style.display = 'block'; bh.innerHTML = ''; bh.append(h('b', null, 'Build bundle downloaded: '), 'domino2_build.json (' + stages.length + ' stages). Now run in games_source/mr_domino_2_psx: ', h('code', null, cmd)); }
        updateStatus('Exported domino2_build.json (' + stages.length + ' stages, ' + text.length + ' bytes). Run: ' + cmd);
    }
    function copyJson() {
        const text = M.exportJson(stage());
        if (navigator.clipboard && navigator.clipboard.writeText) navigator.clipboard.writeText(text).then(() => updateStatus('Copied stage JSON to the clipboard.'), () => updateStatus('Clipboard blocked; use Export.'));
        else updateStatus('Clipboard unavailable; use Export.');
        $('copyOut').value = text; $('copyWrap').open = true;
    }
    $('fileIn').addEventListener('change', e => {
        const f = e.target.files && e.target.files[0]; if (!f) return;
        const rd = new FileReader(); rd.onload = () => {
            try {
                const obj = JSON.parse(rd.result); if (!obj || typeof obj !== 'object' || Array.isArray(obj)) throw new Error('not a stage object');
                before(); const ex = stages.findIndex(s => s.id === obj.id);
                if (ex >= 0) { stages[ex] = obj; cur = ex; } else { stages.push(obj); cur = stages.length - 1; }
                partI = 0; sel = null; view.fit = true; refresh(); updateStatus('Loaded ' + f.name + '.');
            } catch (err) { updateStatus('Could not load that file: ' + err.message); }
        };
        rd.readAsText(f); e.target.value = '';
    });
    window.addEventListener('keydown', e => {
        if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'z') { e.preventDefault(); if (e.shiftKey) redo(); else undo(); }
        else if ((e.ctrlKey || e.metaKey) && e.key.toLowerCase() === 'y') { e.preventDefault(); redo(); }
    });
    window.addEventListener('resize', () => { view.fit = true; draw(); });
    refresh();
})();
