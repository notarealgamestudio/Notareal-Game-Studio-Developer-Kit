/* ------------------------------------------------------------------ the four campaign levels, as project data
   Glorified Crew is four levels. Each one is a park (rails, ramps, blocks, letters, quarter-pipe walls, colours), three
   goals, its own clock, a spawn point and a title. They live in the project (P.dsLevels), so the DS / N64 / PC builds
   write what is on this screen; kit/nrkit.js only holds the four the first project starts from. */
function sklHex(c) { return '#' + (c || [0, 0, 0]).map(v => Math.max(0, Math.min(255, v | 0)).toString(16).padStart(2, '0')).join(''); }
function sklRead(h) { return [1, 3, 5].map(i => parseInt(String(h || '#000000').slice(i, i + 2), 16) || 0); }
function sklDraw(cv, L) {
    const g = cv.getContext('2d'), W = cv.width, AR = L.arena || { ax: 18.2, az: 16.2 }, HV = Math.ceil(Math.max(AR.ax, AR.az, 18) / 5) * 5 + 2, S = W / (2 * HV), X = x => (x + HV) * S, Y = z => (z + HV) * S, rgb = c => `rgb(${c[0]},${c[1]},${c[2]})`;
    g.fillStyle = rgb(L.c.slab); g.fillRect(0, 0, W, W);
    g.strokeStyle = 'rgba(0,0,0,.14)'; g.lineWidth = 1;
    g.strokeStyle = 'rgba(255,255,255,.55)'; g.setLineDash([6, 4]); g.strokeRect(X(-AR.ax), Y(-AR.az), 2 * AR.ax * S, 2 * AR.az * S); g.setLineDash([]); g.strokeStyle = 'rgba(0,0,0,.14)';   /* the arena walls */
    for (let m = -HV; m <= HV; m += 5) { g.beginPath(); g.moveTo(X(m), 0); g.lineTo(X(m), W); g.moveTo(0, Y(m)); g.lineTo(W, Y(m)); g.stroke(); }
    if (L.qh > 0) { g.strokeStyle = 'rgba(255,255,255,.7)'; g.setLineDash([6, 4]); g.strokeRect(X(-AR.ax), Y(-(AR.az - 2.2)), 2 * AR.ax * S, 2 * (AR.az - 2.2) * S); g.setLineDash([]); }
    g.fillStyle = rgb(L.c.deck); L.ramps.forEach(r => { g.fillRect(X(r.x - r.hw), Y(r.z - r.hd), r.hw * 2 * S, r.hd * 2 * S); });
    g.fillStyle = rgb(L.c.walls); L.obs.forEach(o => { g.fillRect(X(o.x0), Y(o.z0), (o.x1 - o.x0) * S, (o.z1 - o.z0) * S); });
    L.rails.forEach(r => { g.strokeStyle = ['#e05252', '#4ab0e0', '#f0a020'][r.kind] || '#e05252'; g.lineWidth = 4; g.beginPath(); g.moveTo(X(r.x0), Y(r.z0)); g.lineTo(X(r.x1), Y(r.z1)); g.stroke(); g.lineWidth = 1; });
    g.font = 'bold 10px sans-serif'; g.textAlign = 'center';
    L.letters.forEach((l, i) => { g.fillStyle = '#ffd23c'; g.beginPath(); g.arc(X(l.x), Y(l.z), 7, 0, 7); g.fill(); g.strokeStyle = '#000'; g.stroke(); g.fillStyle = '#000'; g.fillText('SKATER'[i] || '!', X(l.x), Y(l.z) + 3); });
    g.fillStyle = '#fff'; g.beginPath(); g.arc(X(L.spawn.x), Y(L.spawn.z), 7, 0, 7); g.fill(); g.strokeStyle = '#000'; g.stroke();
    const a = (L.yaw || 0) * Math.PI / 180; g.strokeStyle = '#000'; g.beginPath(); g.moveTo(X(L.spawn.x), Y(L.spawn.z)); g.lineTo(X(L.spawn.x) + Math.sin(a) * 16, Y(L.spawn.z) - Math.cos(a) * 16); g.stroke();
    /* the landmark, placed the way both engines place it: ahead of and to the left of the spawn */
    const M = L.landmark || {}, ax = L.spawn.x + Math.sin(a) * (M.ahead || 0) + Math.cos(a) * (M.side || 0), az = L.spawn.z + Math.cos(a) * (M.ahead || 0) - Math.sin(a) * (M.side || 0), lw = Math.max(4, M.width || 9), lh = Math.max(4, lw * 0.5);
    g.fillStyle = rgb(M.wall || [200, 200, 200]); g.strokeStyle = rgb(M.roof || [80, 80, 80]); g.lineWidth = 2;
    if (Math.abs(Math.cos(a)) >= Math.abs(Math.sin(a))) { g.fillRect(X(ax - lw / 2), Y(az) - lh / 2, lw * S, lh); g.strokeRect(X(ax - lw / 2), Y(az) - lh / 2, lw * S, lh); }
    else { g.fillRect(X(ax) - lh / 2, Y(az - lw / 2), lh, lw * S); g.strokeRect(X(ax) - lh / 2, Y(az - lw / 2), lh, lw * S); }
    g.lineWidth = 1;
    g.textAlign = 'left';
}
function sklNum(obj, k, min, max, step, after, label) {
    const i = el('input', { type: 'number', min: min, max: max, step: step || 1, value: obj[k], style: 'width:62px' });
    i.onchange = () => { const v = +i.value; if (Number.isFinite(v)) obj[k] = Math.max(min, Math.min(max, v)); i.value = obj[k]; dirty = true; after(); };
    return el('label', {}, label + ' ', i);
}
function sklSel(obj, k, opts, after, label) {
    const s = el('select', { onchange: e => { obj[k] = +e.target.value; dirty = true; after(); } }, ...opts.map(([v, n]) => { const o = el('option', { value: v }, n); if ((obj[k] | 0) === v) o.selected = true; return o; }));
    return el('label', {}, label + ' ', s);
}
function sklSelS(obj, k, opts, after, label) {
    const sel = el('select', { onchange: e => { obj[k] = e.target.value; dirty = true; after(); } }, ...opts.map(([v, n]) => { const o = el('option', { value: v }, n); if (obj[k] === v) o.selected = true; return o; }));
    return el('label', {}, label + ' ', sel);
}
/* one editable list of park objects (rails, ramps, blocks, letters), capped like the engine's SKPK record */
function sklList(L, key, def, max, fields, after) {
    const wrap = el('div', {}, el('div', { class: 'row wrap' }, el('b', {}, key + ' (' + L[key].length + '/' + max + ')'),
        L[key].length < max ? el('button', { class: 'alt mini', onclick: () => { L[key].push(JSON.parse(JSON.stringify(def))); dirty = true; after(); renderAll(); } }, '+ Add') : el('span', { class: 'hint' }, ' full')));
    L[key].forEach((o, i) => {
        const row = el('div', { class: 'row wrap', style: 'margin:1px 0' }, el('b', {}, (i + 1) + '.'));
        fields.forEach(f => f[4] ? row.append(sklSel(o, f[0], f[4], after, f[5] || f[0])) : row.append(sklNum(o, f[0], f[1], f[2], f[3], after, f[5] || f[0])));
        row.append(el('button', { class: 'alt mini', title: 'Remove', onclick: () => { L[key].splice(i, 1); dirty = true; after(); renderAll(); } }, '✕'));
        wrap.append(row);
    });
    return wrap;
}
function skateLevelCard(L, i) {
    const cv = el('canvas', { width: 300, height: 300, style: 'width:100%;max-width:300px;border:1px solid #444;border-radius:6px;background:#111' });
    const redraw = () => { sklDraw(cv, L); };
    const touch = () => { dirty = true; redraw(); };
    const num = (obj, k, min, max, step, label) => sklNum(obj, k, min, max, step, touch, label);
    const det = el('details', i === 0 ? { open: '' } : {}, el('summary', {}, (i + 1) + '. ' + (L.title || L.name || 'LEVEL')));
    det.append(el('div', { class: 'row wrap' }, el('label', {}, 'Title ', el('input', { value: L.title || '', style: 'width:170px', maxlength: 23, onchange: e => { L.title = e.target.value.toUpperCase().slice(0, 23); L.name = L.title; dirty = true; renderAll(); } })),
        num(L, 'seconds', 10, 600, 5, 'Clock (seconds)'), num(L, 'goal', 0, 65535, 500, 'Score goal'),
        el('button', { class: 'alt mini', title: 'Put this level back to the one the game ships with', onclick: () => { NRKit.skateLevelReset(P, i); dirty = true; renderAll(); } }, 'Reset level')));
    det.append(el('div', { class: 'row wrap' }, el('b', {}, 'Arena half size m: '), num(L.arena, 'ax', 18.2, 38, .2, 'across'), num(L.arena, 'az', 16.2, 34, .2, 'deep'), el('b', {}, ' Spawn: '), num(L.spawn, 'x', -30, 30, .5, 'x'), num(L.spawn, 'z', -30, 30, .5, 'z'), num(L, 'yaw', 0, 359, 15, 'facing°'),
        el('b', {}, ' Park from: '), ...NRKit.SKATE_PARKS.map((p, k) => el('button', { class: 'alt mini', title: 'Copy ' + p.name + "'s rails, ramps, blocks, letters and colours", onclick: () => { const s = NRKit.SKATE_NEW(k); ['rails', 'ramps', 'obs', 'letters'].forEach(f => L[f] = JSON.parse(JSON.stringify(s[f]))); L.qh = s.qh; L.c = JSON.parse(JSON.stringify(s.c)); dirty = true; renderAll(); } }, p.name))));
    const M = L.landmark;
    det.append(el('div', { class: 'row wrap' }, el('b', {}, '🏠 Landmark: '),
        el('label', {}, 'name ', el('input', { value: M.name || '', style: 'width:140px', maxlength: 15, onchange: e => { M.name = e.target.value.toUpperCase().slice(0, 15); dirty = true; touch(); } })),
        sklSelS(M, 'decor', NRKit.SKATE_LANDMARK_DECORS.map(d => [d.id, d.label]), touch, 'decor')));
    det.append(el('div', { class: 'row wrap' },
        ...[['wall', 'Walls'], ['roof', 'Roof'], ['door', 'Door']].map(([k, n]) => el('label', {}, n + ' ', el('input', { type: 'color', value: sklHex(M[k]), onchange: e => { M[k] = sklRead(e.target.value); touch(); } }))),
        num(M, 'width', 4, 14, .5, 'frontage m'), num(M, 'height', 3, 8, .2, 'height m'),
        num(M, 'ahead', -6, 90, .5, 'ahead of spawn m'), num(M, 'side', -40, 40, .5, 'left of spawn m')));
    const cols = [['sky0', 'Sky top'], ['sky1', 'Sky bottom'], ['slab', 'Floor'], ['walls', 'Walls'], ['deck', 'Ramps']];
    det.append(el('div', { class: 'row wrap' }, ...cols.map(([k, n]) => el('label', {}, n + ' ', el('input', { type: 'color', value: sklHex(L.c[k]), onchange: e => { L.c[k] = sklRead(e.target.value); touch(); } }))), num(L, 'qh', 0, 5, .2, 'Quarter-pipe walls m')));
    det.append(el('div', { class: 'row wrap', style: 'align-items:flex-start;gap:16px' }, cv, el('div', { style: 'flex:1;min-width:280px' },
        sklList(L, 'rails', { x0: -4, z0: 0, x1: 4, z1: 0, h: .7, kind: 0 }, 8, [['x0', -40, 40, .5], ['z0', -40, 40, .5], ['x1', -40, 40, .5], ['z1', -40, 40, .5], ['h', .1, 5, .1], ['kind', 0, 2, 1, [[0, 'Rail'], [1, 'Ledge'], [2, 'Coping']], 'kind']], touch),
        sklList(L, 'ramps', { x: 0, z: 0, hw: 2, hd: 1.4, h: .7, kind: 0 }, 4, [['x', -40, 40, .5], ['z', -40, 40, .5], ['hw', .4, 8, .2], ['hd', .4, 8, .2], ['h', .1, 5, .1], ['kind', 0, 1, 1, [[0, 'Kicker'], [1, 'Funbox']], 'kind']], touch),
        sklList(L, 'obs', { x0: -2, z0: 0, x1: 2, z1: 2, h: 1 }, 2, [['x0', -40, 40, .5], ['z0', -40, 40, .5], ['x1', -40, 40, .5], ['z1', -40, 40, .5], ['h', .2, 5, .1]], touch),
        sklList(L, 'letters', { x: 0, y: 2, z: 0 }, 7, [['x', -40, 40, .5], ['z', -40, 40, .5], ['y', 0, 12, .2]], touch))));
    det.append(el('b', {}, 'Goals (three, in the order the HUD shows them)'));
    det.append(el('div', { class: 'row wrap' }, ...(L.goals || []).map((g, k) => el('span', { class: 'row wrap', style: 'margin:2px 10px 2px 0' }, el('b', {}, (k + 1) + '.'),
        sklSel(g, 'type', NRKit.SKATE_GOAL_TYPES.map(t => [t.id, t.label]), touch, 'type'),
        sklNum(g, 'n', 0, 65535, 100, touch, 'amount'),
        el('label', {}, 'text ', el('input', { value: g.text || '', style: 'width:170px', maxlength: 23, onchange: e => { g.text = e.target.value.toUpperCase().slice(0, 23); dirty = true; } }))))));
    det.append(el('p', { class: 'hint' }, 'A ' + (L.seconds || 0) + '-second run, score goal ' + (L.goal || 0).toLocaleString() + ', ' + L.rails.length + ' rails, ' + L.ramps.length + ' ramps, ' + L.obs.length + ' blocks, and the ' + (L.landmark ? L.landmark.name.toLowerCase() : 'landmark') + ' beside the spawn. This is what the DS and N64 builds write for level ' + (i + 1) + '.'));
    setTimeout(redraw, 0);
    return det;
}
function skateLevelsPanel(flat) {
    const list = NRKit.skateLevels(P), box = el('div', flat ? { style: 'margin-top:6px' } : { class: 'gfxpanel' });
    box.append(el('b', {}, '🏁 The four campaign levels'),
        el('p', { class: 'hint' }, 'Each level’s park, three goals, clock, spawn and title are saved in the project, not in the kit. Four levels make the Glorified Crew campaign; the DS / N64 / PC builds write exactly this. Add rails, ramps and blocks here, place and recolour the landmark beside the spawn, or start a level’s park from Plaza, Bowl or Street.'),
        el('div', { class: 'row wrap' }, el('button', { class: 'alt', title: 'Put all four levels back to the ones the game ships with', onclick: () => { P.dsLevels = null; NRKit.skateLevels(P); dirty = true; renderAll(); } }, 'Restore the shipped four')));
    list.forEach((L, i) => box.append(skateLevelCard(L, i)));
    return box;
}
