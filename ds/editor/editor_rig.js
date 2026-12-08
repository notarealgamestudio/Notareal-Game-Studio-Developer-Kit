/* Character builder for the 3D engines (N64, PlayStation, PC): joint limits, block-by-block body painting, your own animations, size budgets and the .rig export.
   Everything works on the model that the Sprite3D tab is editing (kit/nrvoxrig.js holds the logic). */
const RIG = { part: '', axis: 'z', slice: 0, color: 3, mirror: true, clip: '', scrub: 0, play: false, joint: '', platform: 'n64', tool: 'paint' };

function rigPanels(m, box, redraw) {
    const V = NRVoxRig; V.ensure(m);
    const deg = r => Math.round(r * 180 / Math.PI), rad = d => d * Math.PI / 180;
    const num = (val, on, o) => el('input', { type: 'number', value: val, min: o && o.min, max: o && o.max, step: (o && o.step) || 1, style: 'width:64px', onchange: e => on(+e.target.value) });
    const changed = () => { dirty = true; redraw(); };
    const guard = fn => { try { return fn(); } catch (e) { notify(e.message); } };
    if (!RIG.joint || !V.limitOf && !m.limits[RIG.joint]) RIG.joint = (m.joints[0] || {}).id;

    /* ---------------------------------------------------------------- 5 · limits */
    const limBox = el('div', {});
    function limRefresh() {
        limBox.innerHTML = '';
        const sel = el('select', { onchange: e => { RIG.joint = e.target.value; limRefresh(); } }, ...m.joints.map(j => { const o = el('option', { value: j.id }, j.id); if (j.id === RIG.joint) o.selected = true; return o; }));
        const rows = ['x', 'y', 'z'].map(ax => { const L = m.limits[RIG.joint][ax], nm = { x: 'Bend forward/back', y: 'Twist', z: 'Swing sideways' }[ax];
            return el('div', { class: 'row wrap', style: 'align-items:center;gap:6px' }, el('span', { style: 'width:130px' }, nm), 'from', num(deg(L[0]), v => guard(() => { V.setLimit(m, RIG.joint, ax, rad(v), L[1]); changed(); limRefresh(); }), { min: -180, max: 180 }), '° to', num(deg(L[1]), v => guard(() => { V.setLimit(m, RIG.joint, ax, L[0], rad(v)); changed(); limRefresh(); }), { min: -180, max: 180 }), '°'); });
        limBox.append(el('div', { class: 'row wrap' }, 'Joint ', sel, el('button', { class: 'mini alt', onclick: () => { m.limits[RIG.joint] = V.defaultLimit(RIG.joint); changed(); limRefresh(); } }, 'Reset to normal human range')), ...rows,
            el('p', { class: 'hint' }, 'The joint can never bend outside these angles: the walk cycles, your own animations and the game all stay inside them.'));
    }
    box.append(el('h3', {}, '5 · How far each joint can move'), el('p', { class: 'hint' }, 'Pick a joint, then set the lowest and highest angle it may turn on each direction. A knee that only bends backwards, a head that cannot spin all the way round, a wing that swings wide: it is all set here and travels with the character.'), limBox);
    limRefresh();

    /* ---------------------------------------------------------------- 6 · paint */
    const palRow = el('div', { class: 'row wrap', style: 'gap:3px' });
    const gridWrap = el('div', { style: 'overflow:auto;max-width:100%' });
    const cv = el('canvas', { style: 'border:1px solid #3d3460;background:#15112a;touch-action:none;cursor:crosshair' });
    const partSel = el('select', { onchange: e => { RIG.part = e.target.value; RIG.slice = 0; paintRefresh(); } });
    const infoLine = el('p', { class: 'hint' });
    const CELL = 20;
    const part = () => m.voxels.find(p => p.id === RIG.part);
    function rebuild() { V.bake(m); dirty = true; redraw(); infoLine.textContent = bakeInfo(); }
    function bakeInfo() { const p = part(); return p ? (V.count(p) + ' painted blocks in this part · ' + m.blocks.length + ' boxes in the whole character after merging same-colour neighbours') : 'Make a part to start painting.'; }
    function drawGrid() {
        const p = part(), g = cv.getContext('2d'); if (!p) { cv.width = 10; cv.height = 10; return; }
        const [sx, sy, sz] = p.size, ax = RIG.axis;
        const W = ax === 'x' ? sz : sx, H = sy, D = ax === 'x' ? sx : ax === 'y' ? sy : sz;
        let w = W, h = ax === 'y' ? sz : H; cv.width = w * CELL; cv.height = h * CELL; RIG.slice = Math.max(0, Math.min(D - 1, RIG.slice));
        g.clearRect(0, 0, cv.width, cv.height);
        for (let a = 0; a < w; a++) for (let b = 0; b < h; b++) { const c = cellAt(p, a, b); g.fillStyle = c ? spr3dHex(m.palette[c]) : ((a + b) & 1 ? '#201a3a' : '#1a1531'); g.fillRect(a * CELL, b * CELL, CELL, CELL); g.strokeStyle = 'rgba(255,255,255,.07)'; g.strokeRect(a * CELL + .5, b * CELL + .5, CELL - 1, CELL - 1); }
    }
    /* grid (a,b) <-> part cell (i,j,k) for the chosen slice direction; b counts downward on screen */
    function ijk(p, a, b) { const ax = RIG.axis, s = RIG.slice; if (ax === 'z') return [a, p.size[1] - 1 - b, s]; if (ax === 'x') return [s, p.size[1] - 1 - b, a]; return [a, s, b]; }
    function cellAt(p, a, b) { const [i, j, k] = ijk(p, a, b); return p.cells[i + ',' + j + ',' + k] || 0; }
    let down = null;
    function hit(e, erase) {
        const p = part(); if (!p) return; const r = cv.getBoundingClientRect(), a = Math.floor((e.clientX - r.left) / r.width * (cv.width / CELL)), b = Math.floor((e.clientY - r.top) / r.height * (cv.height / CELL));
        const [i, j, k] = ijk(p, a, b); const ci = erase || RIG.tool === 'erase' ? 0 : RIG.color;
        if (RIG.tool === 'pick' && !erase) { const c = cellAt(p, a, b); if (c) { RIG.color = c; palRefresh(); } return; }
        guard(() => V.paint(m, p, i, j, k, ci, { mirrorX: RIG.mirror })); drawGrid();
    }
    cv.addEventListener('contextmenu', e => e.preventDefault());
    cv.addEventListener('pointerdown', e => { down = e.button === 2 ? 'erase' : 'paint'; cv.setPointerCapture(e.pointerId); hit(e, e.button === 2); });
    cv.addEventListener('pointermove', e => { if (down) hit(e, down === 'erase'); });
    const up = () => { if (down) { down = null; rebuild(); } };
    cv.addEventListener('pointerup', up); cv.addEventListener('pointercancel', up);
    function palRefresh() {
        palRow.innerHTML = '';
        m.palette.forEach((c, i) => { if (!i) return; palRow.append(el('button', { title: 'colour ' + i, style: 'width:24px;height:24px;border-radius:4px;cursor:pointer;background:' + spr3dHex(c) + ';border:2px solid ' + (RIG.color === i ? '#fff' : '#3d3460'), onclick: () => { RIG.color = i; palRefresh(); } })); });
        const cur = m.palette[RIG.color] || [200, 200, 200];
        palRow.append(el('input', { type: 'color', title: 'change the selected colour', value: spr3dHex(cur), onchange: e => { m.palette[RIG.color] = spr3dRgb(e.target.value); rebuild(); palRefresh(); drawGrid(); } }),
            el('button', { class: 'mini alt', title: 'add a new colour', onclick: () => { if (m.palette.length >= 32) return notify('A character can use 32 colours.'); m.palette.push([200, 200, 200]); RIG.color = m.palette.length - 1; palRefresh(); } }, '+ colour'));
    }
    function paintRefresh() {
        partSel.innerHTML = ''; m.voxels.forEach(p => { const o = el('option', { value: p.id }, p.name + ' (' + p.bone + ')'); if (p.id === RIG.part) o.selected = true; partSel.append(o); });
        if (!m.voxels.length) partSel.append(el('option', { value: '' }, '(no parts yet)'));
        if (!part() && m.voxels.length) { RIG.part = m.voxels[0].id; partSel.value = RIG.part; }
        palRefresh(); drawGrid(); infoLine.textContent = bakeInfo();
    }
    const boneSel = el('select', {}, ...m.joints.map(j => el('option', { value: j.id }, j.id)));
    const dimIn = [8, 8, 8].map(v => el('input', { type: 'number', min: 1, max: 16, value: v, style: 'width:52px' }));
    const toolBtn = (id, label) => el('button', { class: 'mini ' + (RIG.tool === id ? 'go' : 'alt'), onclick: e => { RIG.tool = id; [...e.target.parentNode.children].forEach(b => b.className = 'mini alt'); e.target.className = 'mini go'; } }, label);
    const sliceIn = el('input', { type: 'range', min: 0, max: 15, value: 0, oninput: e => { RIG.slice = +e.target.value; sliceLabel.textContent = 'layer ' + (RIG.slice + 1); drawGrid(); } });
    const sliceLabel = el('span', {}, 'layer 1');
    function syncSlice() { const p = part(); if (!p) return; const D = RIG.axis === 'x' ? p.size[0] : RIG.axis === 'y' ? p.size[1] : p.size[2]; sliceIn.max = D - 1; sliceIn.value = Math.min(RIG.slice, D - 1); RIG.slice = +sliceIn.value; sliceLabel.textContent = 'layer ' + (RIG.slice + 1) + ' of ' + D; }
    const axisSel = el('select', { onchange: e => { RIG.axis = e.target.value; RIG.slice = 0; syncSlice(); drawGrid(); } }, el('option', { value: 'z' }, 'Front view (layers go front to back)'), el('option', { value: 'x' }, 'Side view (layers go left to right)'), el('option', { value: 'y' }, 'Top view (layers go bottom to top)'));
    const oldRefresh = paintRefresh; const paintRefresh2 = () => { oldRefresh(); syncSlice(); }; partSel.onchange = e => { RIG.part = e.target.value; RIG.slice = 0; paintRefresh2(); };
    box.append(el('h3', {}, '6 · Paint the body block by block'),
        el('p', { class: 'hint' }, 'Make a part (for example "Torso") and attach it to a bone of the skeleton, then paint it one small block at a time, layer by layer. The part moves with its bone, so painted legs swing with the leg joints. Left-drag paints, right-drag erases. "Mirror" paints the matching block on the other side so both arms and legs match.'),
        el('div', { class: 'row wrap' }, 'New part on bone ', boneSel, ' size ', ...dimIn, ' blocks ', el('button', { class: 'alt', onclick: () => guard(() => { const p = V.newPart(m, { bone: boneSel.value, name: boneSel.value + ' part', size: dimIn.map(i => +i.value), pos: undefined }); const j = NRSprite3D.joint(m, boneSel.value); p.pos = [j.x - p.size[0] * p.cell / 2, j.y - p.size[1] * p.cell / 2, j.z - p.size[2] * p.cell / 2]; RIG.part = p.id; paintRefresh2(); rebuild(); }) }, '+ Add part'),
            el('button', { class: 'alt mini', title: 'copy this part onto the opposite left/right bone', onclick: () => guard(() => { const q = V.mirrorPart(m, part()); RIG.part = q.id; paintRefresh2(); rebuild(); }) }, '⇋ Mirror part to other side'),
            el('button', { class: 'alt mini', onclick: () => { const p = part(); if (!p) return; m.voxels = m.voxels.filter(x => x !== p); RIG.part = ''; paintRefresh2(); rebuild(); } }, 'Delete part')),
        el('div', { class: 'row wrap' }, 'Part ', partSel, ' ', axisSel, ' ', sliceIn, sliceLabel),
        el('div', { class: 'row wrap' }, toolBtn('paint', '✏ Paint'), toolBtn('erase', '⌫ Erase'), toolBtn('pick', '⌖ Pick colour'),
            el('label', {}, (() => { const i = el('input', { type: 'checkbox', onchange: e => RIG.mirror = e.target.checked }); i.checked = RIG.mirror; return i; })(), ' Mirror left/right'),
            el('button', { class: 'mini alt', onclick: () => { const p = part(); if (!p) return; const [a, b] = [[0, 0, 0], [p.size[0] - 1, p.size[1] - 1, p.size[2] - 1]]; if (confirm('Fill the whole part with the selected colour?')) { V.fillBox(m, p, a, b, RIG.color); drawGrid(); rebuild(); } } }, 'Fill part'),
            el('button', { class: 'mini alt', onclick: () => { const p = part(); if (!p) return; p.cells = {}; drawGrid(); rebuild(); } }, 'Clear part')),
        palRow, gridWrap, infoLine);
    gridWrap.append(cv);
    paintRefresh2();

    /* ---------------------------------------------------------------- 7 · animations */
    const clipBox = el('div', {}); const clipDraw = () => { SPR3D.demo = 'clip'; redraw(); };
    function clipRefresh() {
        clipBox.innerHTML = '';
        const c = m.clips.find(x => x.id === RIG.clip) || m.clips[0]; RIG.clip = c ? c.id : '';
        const csel = el('select', { onchange: e => { RIG.clip = e.target.value; RIG.scrub = 0; clipRefresh(); clipDraw(); } }, ...m.clips.map(x => { const o = el('option', { value: x.id }, x.name); if (c && x.id === c.id) o.selected = true; return o; }), el('option', { value: '' }, c ? '' : '(none yet)'));
        const top = el('div', { class: 'row wrap' }, 'Animation ', csel,
            el('button', { class: 'alt mini', onclick: () => { const n = V.newClip(m, 'Move ' + (m.clips.length + 1), 800, true); RIG.clip = n.id; RIG.scrub = 0; changed(); clipRefresh(); } }, '+ New'),
            el('select', { id: 'rigBuiltin', title: 'start from one of the ready-made motions' }, ...['walk', 'run', 'idle', 'jump', 'attack', 'wave'].map(x => el('option', { value: x }, x))),
            el('button', { class: 'alt mini', onclick: () => guard(() => { const mo = box.querySelector('#rigBuiltin').value, k = V.bakeMotion(m, mo, 8); RIG.clip = k.id; changed(); clipRefresh(); }) }, 'Copy ready-made motion into an editable animation'));
        clipBox.append(top);
        if (!c) { clipBox.append(el('p', { class: 'hint' }, 'No animations yet. Press + New, or copy a ready-made motion and change it.')); return; }
        clipBox.append(el('div', { class: 'row wrap' }, 'Name ', el('input', { value: c.name, maxlength: 8, style: 'width:90px', onchange: e => { c.name = e.target.value.slice(0, 8) || c.name; changed(); clipRefresh(); } }), ' length ', num(c.ms, v => { c.ms = Math.max(100, Math.min(10000, v)); changed(); clipRefresh(); }, { min: 100, max: 10000, step: 50 }), ' ms ',
            el('label', {}, (() => { const i = el('input', { type: 'checkbox', onchange: e => { c.loop = e.target.checked; changed(); } }); i.checked = !!c.loop; return i; })(), ' loops'),
            el('button', { class: 'mini alt', onclick: () => { m.clips = m.clips.filter(x => x !== c); RIG.clip = ''; changed(); clipRefresh(); } }, 'Delete')));
        const scr = el('input', { type: 'range', min: 0, max: c.ms, value: RIG.scrub, style: 'width:260px', oninput: e => { RIG.scrub = +e.target.value; RIG.play = false; playCb.checked = false; tl.textContent = RIG.scrub + ' ms'; fillSliders(); clipDraw(); } });
        const tl = el('span', {}, RIG.scrub + ' ms'), playCb = el('input', { type: 'checkbox', onchange: e => { RIG.play = e.target.checked; clipDraw(); } }); playCb.checked = !!RIG.play;
        const jsel = el('select', { onchange: e => { RIG.joint = e.target.value; fillSliders(); } }, ...m.joints.map(j => { const o = el('option', { value: j.id }, j.id); if (j.id === RIG.joint) o.selected = true; return o; }));
        const sl = {}; const rotRow = ['x', 'y', 'z'].map(ax => { const s = el('input', { type: 'range', step: 1, style: 'width:200px', oninput: () => { poseNow(); } }); sl[ax] = s; return el('div', { class: 'row wrap' }, el('span', { style: 'width:130px' }, { x: 'Bend forward/back', y: 'Twist', z: 'Swing sideways' }[ax]), s, el('span', { id: 'rigv' + ax })); });
        function fillSliders() { const smp = V.sample(m, c, RIG.scrub)[RIG.joint] || { x: 0, y: 0, z: 0 }, L = m.limits[RIG.joint]; for (const ax of ['x', 'y', 'z']) { sl[ax].min = deg(L[ax][0]); sl[ax].max = deg(L[ax][1]); sl[ax].value = deg(smp[ax]); const v = box.querySelector('#rigv' + ax); if (v) v.textContent = sl[ax].value + '°'; } }
        function poseNow() { guard(() => { RIG.play = false; playCb.checked = false; V.setKey(m, c, RIG.scrub, RIG.joint, { x: rad(+sl.x.value), y: rad(+sl.y.value), z: rad(+sl.z.value) }); dirty = true; for (const ax of ['x', 'y', 'z']) { const v = box.querySelector('#rigv' + ax); if (v) v.textContent = sl[ax].value + '°'; } keyList(); clipDraw(); }); }
        const kl = el('div', { class: 'row wrap', style: 'gap:4px' });
        function keyList() { kl.innerHTML = ''; c.keys.forEach(k => kl.append(el('button', { class: 'mini ' + (k.t === RIG.scrub ? 'go' : 'alt'), title: 'go to this pose', onclick: () => { RIG.scrub = k.t; scr.value = k.t; tl.textContent = k.t + ' ms'; keyList(); fillSliders(); clipDraw(); } }, k.t + ' ms'))); if (c.keys.length > 1) kl.append(el('button', { class: 'mini alt', onclick: () => { const i = c.keys.findIndex(k => k.t === RIG.scrub); if (i > 0) { c.keys.splice(i, 1); RIG.scrub = c.keys[Math.max(0, i - 1)].t; changed(); clipRefresh(); } else notify('Move the slider to a key pose after the first one, then press this to remove it.'); } }, '✕ remove key at slider')); }
        clipBox.append(el('div', { class: 'row wrap' }, 'Time ', scr, tl, el('label', {}, playCb, ' play')), el('div', { class: 'row wrap' }, 'Pose joint ', jsel), ...rotRow,
            el('p', { class: 'hint' }, 'Move the time slider to where a pose should happen, pick a joint and drag its sliders: a key pose is made at that time. The slider ends are the joint limits from step 5, so a pose can never break the character. Poses in between are blended automatically.'), el('div', { class: 'row wrap' }, 'Key poses: '), kl);
        keyList(); fillSliders();
    }
    box.append(el('h3', {}, '7 · Your own animations'), clipBox);
    clipRefresh();

    /* ---------------------------------------------------------------- 8 · budget + export */
    const budBox = el('div', {});
    function budRefresh() {
        budBox.innerHTML = ''; const b = V.budget(m, RIG.platform);
        budBox.append(el('div', { class: 'row wrap' }, 'Check for ', el('select', { onchange: e => { RIG.platform = e.target.value; budRefresh(); } }, ...[['n64', 'Nintendo 64'], ['psx', 'PlayStation'], ['ds', 'Nintendo DS'], ['pc', 'PC / Windows']].map(([v, n]) => { const o = el('option', { value: v }, n); if (v === RIG.platform) o.selected = true; return o; })),
            el('span', { style: 'font-weight:bold;color:' + (b.ok ? '#6fdc8c' : '#ffb25c') }, b.ok ? 'Fits' : 'Too big'), ' · ' + b.boxes + '/' + b.limit.boxes + ' boxes · ' + b.joints + '/' + b.limit.joints + ' joints · ' + b.clips + '/' + b.limit.clips + ' animations'), ...b.warnings.map(w => el('p', { class: 'hint', style: 'color:#ffb25c' }, w)));
    }
    box.append(el('h3', {}, '8 · Will it fit, and export'), el('p', { class: 'hint' }, 'Each console can draw a limited number of boxes per character. The count shown is after neighbouring same-colour blocks are merged. The .rig file holds the skeleton, joint limits, boxes and animations in one small file the N64 and PlayStation engines read.'), budBox,
        el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: () => guard(() => { V.bake(m); const bytes = V.exportRig(m); const a = document.createElement('a'); a.href = URL.createObjectURL(new Blob([bytes], { type: 'application/octet-stream' })); a.download = (m.name || 'character').replace(/[^A-Za-z0-9 _.-]/g, '') + '.rig'; document.body.appendChild(a); a.click(); a.remove(); notify('Saved ' + a.download + ' (' + bytes.length + ' bytes).'); }) }, '⬇ Download .rig'),
            el('button', { class: 'alt', onclick: () => { rebuild(); budRefresh(); notify('Rebuilt the boxes from your painting.'); } }, '↻ Rebuild boxes from painting')));
    budRefresh();
    /* keep the budget current whenever the painting changes */
    box.addEventListener('pointerup', () => setTimeout(budRefresh, 0));
}
