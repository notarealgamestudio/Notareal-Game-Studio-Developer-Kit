/* ------------------------------------------------------------------ shared 3D level builder (tab "3D level builder")
   Top-down editor for the 3D game types: place buildings (from the Asset library), props, ramps, stars / pickups / enemies and the spawn. P.level3d feeds NRWorld3D.build,
   so the DS, PlayStation and N64 3D world engines play your map instead of the built-in one; the in-editor 3D platformer
   (sandbox3d / side3d) builds its world from the same map. Buildings pick a wall skin (windows, glass office, brick...) or
   a picture you upload, and the Enemy tool places any of the six enemy kinds. */
const L3 = { tool: 'select', undo: [], redo: [], asset: null, w: 10, d: 10, h: 12, axis: 'z', sel: -1, skin: 'plain', eKind: 'walker', look: 'man_blue', carStyle: 'sedan', toolId: 'pistol', power: 'speed', poster: null, roof: null, trash: null, hazard: 'lava', modelId: null, modelYaw: 0, modelScale: 1, npcModel: '' };
/* models built in the 3D sprite builder (characters and objects) that this map can place, and the colour a model
   gets as a marker on the top-down map */
function l3Models() { return ((P && P.sprite3d && Array.isArray(P.sprite3d.models)) ? P.sprite3d.models : []).filter(m => m && m.id); }
function l3ModelById(id) { return l3Models().find(m => m.id === id) || null; }
function l3ModelColour(m) { if (typeof NRSprite3D !== 'undefined') return NRSprite3D.objectColour(m); const bs = (m && m.blocks) || []; return bs.length ? bs[0].color || [150, 140, 120] : [150, 140, 120]; }
function l3ModelName(m) { if (!m) return 'missing model'; return m.name + (typeof NRSprite3D !== 'undefined' && NRSprite3D.isObject(m) ? '  ·  object' : '  ·  character'); }
async function l3Facades() {
    const L = level3dInit(), out = {};
    for (const [k, f] of Object.entries(L.facades || {})) { if (!f || !f.src) continue; try { const tex = NRFacade.fromImage(await imageData(f.src), { size: 64 }); out[k] = tex; if (!Array.isArray(f.col) || f.col.length < 3) f.col = NRFacade.avg(tex); } catch (e) { } }
    return out;
}
/* old projects saved wall pictures before facades carried their flat console colour: decode those pictures before a
   direct ROM export, so the data block uses the average colour even when the preview was never opened. */
async function l3EnsureFacadeColours() {
    const L = level3dInit();
    if (!L.facades || !Object.keys(L.facades).length) return;
    await l3Facades();
}
/* uploaded clothing pictures and faces: stored on the project, decoded to the same small textures the engine draws */
async function l3TexMap(map, make) {
    const L = level3dInit(), out = {};
    for (const [k, f] of Object.entries(L[map] || {})) { if (!f || !f.src) continue; try { out[k] = make(await imageData(f.src)); } catch (e) { } }
    return out;
}
async function l3Cloth() { return l3TexMap('cloth', im => NRCloth.fromImage(im, { size: 64 })); }
async function l3Faces() { return l3TexMap('faces', im => NRCloth.faceFromImage(im, { size: 64 })); }
async function l3Posters() { return l3TexMap('posters', im => NRFacade.fromImage(im, { size: 64 })); }
/* the hero's own body, outfit and pictures, applied to the style the engine draws him with */
async function level3dHeroStyle(cloth, faces) {
    const cfg = (P.arcade && P.arcade.cfg) || {}, look = cfg.heroLook;
    if (!look || !(look.body || look.outfit || look.clothKey || look.faceKey)) return null;
    const base = cfg.heroStyle || (typeof NRAnim !== 'undefined' && NRAnim.STYLES && (NRAnim.STYLES[cfg.hero] || NRAnim.STYLES.austin)) || {};
    cloth = cloth || (look.clothKey ? await l3Cloth() : {}); faces = faces || (look.faceKey ? await l3Faces() : {});
    return NRCloth.style(base, { body: look.body, outfit: look.outfit, clothTex: cloth[look.clothKey], faceTex: faces[look.faceKey] });
}
async function level3dPayload() {
    const facades = await l3Facades(), cloth = await l3Cloth(), faces = await l3Faces(), heroStyle = await level3dHeroStyle(cloth, faces);
    /* the map carries every built model by id, so what is placed in the world is drawn by whichever engine plays it */
    const level = JSON.parse(JSON.stringify(level3dInit()));
    level.models = typeof NRSprite3D !== 'undefined' ? NRSprite3D.modelsMap(P) : {};
    return { level3d: level, facades: facades, cloth: cloth, faces: faces, posters: await l3Posters(), heroStyle: heroStyle };
}
function level3dInit() { P.level3d = P.level3d || { half: 40, spawn: { x: 0, z: -30 }, yaw: 180, objs: [] }; return P.level3d; }
async function assetColor(ref, fallback) { try { const im = await imageData(ref); let r = 0, g = 0, b = 0, n = 0; for (let i = 0; i < im.data.length; i += 4) if (im.data[i + 3] > 128) { r += im.data[i]; g += im.data[i + 1]; b += im.data[i + 2]; n++; } return n ? [Math.round(r / n), Math.round(g / n), Math.round(b / n)] : fallback; } catch (e) { return fallback; } }
async function level3dSample() {
    const L = level3dInit(), bl = assetList('building'), pr = ['tree', 'pine', 'rock', 'crate', 'lamp', 'car', 'bench', 'bush'], o = [];
    const colOf = async id => { const e = bl.find(q => q.id === id); return e ? assetColor(e.ref, [150, 120, 100]) : [150, 120, 100]; };
    const rows = [[-22, -8, 'building_house', 8, 8, 6, 'siding', null, 'redtile'], [-8, -8, 'building_shop', 9, 8, 7, 'storefront', 'sale', 'flat'], [8, -8, 'building_office', 9, 9, 16, 'office', null, 'metal'], [22, -8, 'building_warehouse', 10, 8, 8, 'panels', 'warning', 'metal'], [-20, 14, 'building_store', 10, 8, 7, 'storefront', 'pet', 'flat'], [0, 16, 'building_skyscraper', 9, 9, 26, 'marble', null, 'glass'], [20, 14, 'building_gym', 10, 8, 9, 'brick', 'movie', 'flat']];
    for (const [x, z, id, w, d, h, skin, poster, roof] of rows) o.push({ t: 'building', id, x, z, w, d, h, skin, poster: poster || undefined, roof: roof || undefined, col: await colOf(id) });
    pr.forEach((id, i) => o.push({ t: 'prop', id, x: -30 + i * 8, z: -20 + (i % 2) * 4 })); o.push({ t: 'ramp', x: 0, z: -22, w: 6, d: 8, h: 2.5, axis: 'z', col: [160, 120, 70] });
    [[-14, 0], [14, 0], [0, 8], [-26, 8], [26, 6], [-6, 26], [8, 28], [30, -18]].forEach(([x, z]) => o.push({ t: 'star', x, z }));
    o.push({ t: 'npc', x: -4, z: -24, look: 'woman_red', sex: 'f', role: 'wander' }, { t: 'npc', x: 6, z: -24, look: 'man_guard', sex: 'm', role: 'guard' });
    o.push({ t: 'car', x: 12, z: -30, style: 'sedan', col: [200, 60, 60], yaw: 0 }, { t: 'car', x: 18, z: -30, style: 'kart', col: [230, 60, 180], yaw: 0 });
    o.push({ t: 'tool', x: -8, z: -18, tool: 'pistol' }, { t: 'tool', x: 24, z: -22, tool: 'trampoline' });
    o.push({ t: 'powerup', x: 0, z: -12, power: 'speed' }, { t: 'powerup', x: -12, z: -12, power: 'shield' });
    L.objs = o; L.spawn = { x: 0, z: -32 }; L.half = 40; dirty = true;
}
async function level3dDraw(cv) {
    const L = level3dInit(), g = cv.getContext('2d'), S = cv.width / (L.half * 2), X = x => (x + L.half) * S, Y = z => (z + L.half) * S; g.imageSmoothingEnabled = false;
    g.fillStyle = '#5a8a50'; g.fillRect(0, 0, cv.width, cv.height);
    if (P.assets && P.assets.land) { const im = await loadImage(P.assets.land); for (let x = 0; x < cv.width; x += 32) for (let y = 0; y < cv.height; y += 32) g.drawImage(im, x, y, 32, 32); }
    g.strokeStyle = 'rgba(0,0,0,.12)'; for (let m = -L.half; m <= L.half; m += 10) { g.beginPath(); g.moveTo(X(m), 0); g.lineTo(X(m), cv.height); g.moveTo(0, Y(m)); g.lineTo(cv.width, Y(m)); g.stroke(); }
    L.objs.forEach((o, i) => {
        const c = o.col || [150, 120, 90], col = `rgb(${c[0]},${c[1]},${c[2]})`;
        if (o.t === 'building' || o.t === 'ramp') { g.fillStyle = col; g.fillRect(X(o.x - o.w / 2), Y(o.z - o.d / 2), o.w * S, o.d * S); g.strokeStyle = o.t === 'ramp' ? '#fff' : '#222'; g.strokeRect(X(o.x - o.w / 2), Y(o.z - o.d / 2), o.w * S, o.d * S); g.fillStyle = '#fff'; g.font = '10px sans-serif'; g.fillText(o.t === 'ramp' ? 'ramp ' + o.h : o.h + 'm', X(o.x - o.w / 2) + 3, Y(o.z - o.d / 2) + 11); }
        else if (o.t === 'prop') { g.fillStyle = col; g.beginPath(); g.arc(X(o.x), Y(o.z), 4, 0, 7); g.fill(); g.fillStyle = '#000'; g.font = '9px sans-serif'; g.fillText(o.id, X(o.x) + 5, Y(o.z) + 3); }
        else if (o.t === 'hazard') { const hw = (o.w || 6) * S, hd = (o.d || 6) * S; g.fillStyle = o.kind === 'water' ? '#2a6ed0' : '#e84218'; g.fillRect(X(o.x) - hw / 2, Y(o.z) - hd / 2, hw, hd); g.strokeStyle = o.kind === 'water' ? '#8fd0ff' : '#ffb040'; g.strokeRect(X(o.x) - hw / 2, Y(o.z) - hd / 2, hw, hd); g.fillStyle = '#fff'; g.font = 'bold 10px sans-serif'; g.fillText(o.kind === 'water' ? 'WATER' : 'LAVA', X(o.x) - 16, Y(o.z) + 4); }
        else if (o.t === 'model') { const md = l3ModelById(o.model), mc = l3ModelColour(md), nm = md ? md.name : (o.model || 'model'); g.fillStyle = `rgb(${mc[0]},${mc[1]},${mc[2]})`; g.strokeStyle = '#111'; g.lineWidth = 2; g.beginPath(); g.arc(X(o.x), Y(o.z), 7 * Math.min(2, o.scale || 1), 0, 7); g.fill(); g.stroke(); g.lineWidth = 1; g.fillStyle = '#fff'; g.font = '9px sans-serif'; g.fillText(nm, X(o.x) + 8, Y(o.z) + 3); }
        else { const ic = { star: ['#ffd23c', '★'], health: ['#4be04b', '+'], ammo: ['#4b8cff', 'A'], enemy: ['#ff4b4b', 'E'], npc: ['#d4a', 'N'], car: ['#4aa8ff', 'C'], tool: ['#d8d8e0', 'T'], powerup: ['#b04ae8', 'P'] }[o.t]; g.fillStyle = ic[0]; g.beginPath(); g.arc(X(o.x), Y(o.z), 6, 0, 7); g.fill(); g.fillStyle = '#000'; g.font = 'bold 9px sans-serif'; g.fillText(ic[1], X(o.x) - 3, Y(o.z) + 3); }
        if (i === L3.sel) { g.strokeStyle = '#f0f'; g.lineWidth = 2; g.strokeRect(X(o.x) - 8, Y(o.z) - 8, 16, 16); g.lineWidth = 1; }
    });
    g.fillStyle = '#fff'; g.strokeStyle = '#000'; g.beginPath(); g.arc(X(L.spawn.x), Y(L.spawn.z), 7, 0, 7); g.fill(); g.stroke(); g.fillStyle = '#000'; g.font = 'bold 9px sans-serif'; g.fillText('S', X(L.spawn.x) - 3, Y(L.spawn.z) + 3);
}
function l3snap() { const L = level3dInit(); L3.undo.push(JSON.stringify({ o: L.objs, s: L.spawn, h: L.half })); if (L3.undo.length > 60) L3.undo.shift(); L3.redo = []; }
function l3restore(from, to) { const L = level3dInit(); if (!from.length) return false; to.push(JSON.stringify({ o: L.objs, s: L.spawn, h: L.half })); const d = JSON.parse(from.pop()); L.objs = d.o; L.spawn = d.s; L.half = d.h; L3.sel = -1; dirty = true; return true; }
function l3pick(L, x, z) { let bi = -1, bd = 1e9; L.objs.forEach((o, i) => { const hw = (o.w || 0) / 2, hd = (o.d || 0) / 2, dx = Math.max(Math.abs(o.x - x) - hw, 0), dz = Math.max(Math.abs(o.z - z) - hd, 0), d = Math.hypot(dx, dz); if (d < bd) { bd = d; bi = i; } }); return bd < 3 ? bi : -1; }

/* ---------- editing inside the live preview picture ----------
   The 3D platformer records which map object every projected box / person came from, so a click on the picture
   selects that wall or person and these controls edit it in place. The same project data is written by the
   top-down builder below, so both views stay one map. */
function l3PvSet(fn) {
    fn(); dirty = true;
    if (typeof PV !== 'undefined') PV.sig = '';
    if (typeof pvTick === 'function') pvTick();
    if (L3.refresh) L3.refresh();
}
function l3PvChars() {
    tab = 'chars'; navGrp = 'Assets'; renderAll();
    setTimeout(() => { const b = document.getElementById('charbuilder'); if (b && b.scrollIntoView) b.scrollIntoView({ behavior: 'smooth', block: 'start' }); }, 0);
}
function l3PvName(id, L, kind) {
    if (kind === 'skin') return (NRFacade && NRFacade.has(id)) ? NRFacade.info(id).name : ((L.facades && L.facades[id] && L.facades[id].name) || id);
    if (kind === 'poster') return (L.posters && L.posters[id] && L.posters[id].name) || (NRFacade.poster(id) || {}).name || id;
    return id;
}
function l3PvChooser(label, entries, cur, onpick) {
    const s = el('select', { onchange: e => onpick(e.target.value) }, ...entries.map(([v, n]) => { const o = el('option', { value: v }, n); if (v === cur) o.selected = true; return o; }));
    return el('label', {}, label + ' ', s);
}
function l3PvNum(o, key, label, min, max, step) {
    return el('label', {}, label + ' ', el('input', { type: 'number', min: min, max: max, step: step || 1, value: o[key], style: 'width:64px', onchange: e => { l3PvSet(() => { o[key] = Math.max(min, Math.min(max, +e.target.value)); }); l3PreviewRefresh(); } }));
}
function l3PvUploadWall(o) {
    const inp = el('input', { type: 'file', accept: 'image/*', onchange: async e => {
        const f = e.target.files && e.target.files[0]; if (!f) return;
        try {
            const url = await new Promise((res, rej) => { const rd = new FileReader(); rd.onload = () => res(rd.result); rd.onerror = rej; rd.readAsDataURL(f); }); const im = await imageData(url);
            const L = level3dInit(); L.facades = L.facades || {}; const key = NRFacade.freeKey(L.facades);
            L.facades[key] = { name: f.name.replace(/\.[a-z0-9]+$/i, '').slice(0, 24), src: url, col: NRFacade.avg(im) };
            l3PvSet(() => { o.skin = key; }); l3PreviewRefresh();
            notify('Added "' + L.facades[key].name + '" as the wall picture for this building. The 3D preview uses the full picture; console exports use its average colour.');
        } catch (err) { notify('Could not read that picture: ' + err.message); }
    } });
    return el('label', { class: 'hint' }, '🖼 Upload a wall picture ', inp);
}
function l3PvWallStrip(L, cur, onpick) {
    const make = (id, name, src) => {
        const c = el('canvas', { width: 44, height: 44, title: name, style: 'width:44px;height:44px;image-rendering:pixelated;border-radius:4px;display:block;background:#222' });
        const paint = tex => { const t = el('canvas'); t.width = tex.w; t.height = tex.h; t.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(tex.data), tex.w, tex.h), 0, 0); c.getContext('2d').drawImage(t, 0, 0, 44, 44); };
        if (src) imageData(src).then(im => paint(im)).catch(() => { }); else if (NRFacade.has(id)) paint(NRFacade.texture(id)); else paint(NRFacade.texture('plain'));
        return el('button', { class: 'mini alt', title: name + (id === cur ? ' — in use' : ''), style: 'padding:2px;border:2px solid ' + (id === cur ? '#ffd23c' : 'transparent'), onclick: () => onpick(id) }, c);
    };
    const row = (title, entries) => { const r = el('div', { class: 'row wrap', style: 'gap:3px;align-items:center;flex-wrap:nowrap;overflow-x:auto;padding:2px 0' }, el('small', { style: 'min-width:68px;color:#bbb' }, title)); for (const [id, name, src] of entries) r.append(make(id, name, src)); return r; };
    return el('div', {}, row('Exterior', NRFacade.exteriors().map(id => [id, NRFacade.info(id).name])), row('Wallpaper', NRFacade.wallpapers().map(id => [id, NRFacade.info(id).name])),
        Object.keys(L.facades || {}).length ? row('Your pictures', Object.keys(L.facades || {}).map(k => [k, '🖼 ' + l3PvName(k, L, 'skin'), L.facades[k].src])) : '');
}
function l3PvPic(label, map, cur, onpick) {
    const L = level3dInit(), M = L[map] = L[map] || {}, row = el('div', { class: 'row wrap', style: 'gap:4px;align-items:center' }, el('span', { class: 'hint' }, label + ' '));
    if (cur && M[cur]) {
        const c = el('canvas', { width: 32, height: 32, style: 'width:32px;height:32px;image-rendering:pixelated;border-radius:3px;background:#222' });
        imageData(M[cur].src).then(im => { const t = el('canvas'); t.width = im.w; t.height = im.h; t.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(im.data), im.w, im.h), 0, 0); c.getContext('2d').drawImage(t, 0, 0, 32, 32); }).catch(() => { });
        row.append(c, el('span', {}, M[cur].name || cur), el('button', { class: 'alt mini', onclick: () => { l3PvSet(() => onpick(null)); l3PreviewRefresh(); } }, 'Remove'));
    }
    row.append(el('label', { class: 'hint' }, 'Upload ', el('input', { type: 'file', accept: 'image/*', onchange: async e => {
        const f = e.target.files && e.target.files[0]; if (!f) return;
        try {
            const url = await new Promise((res, rej) => { const rd = new FileReader(); rd.onload = () => res(rd.result); rd.onerror = rej; rd.readAsDataURL(f); }); await imageData(url);
            let i = 1; while (M[map + '_' + i]) i++; const key = map + '_' + i;
            M[key] = { name: f.name.replace(/\.[a-z0-9]+$/i, '').slice(0, 24), src: url };
            l3PvSet(() => onpick(key)); l3PreviewRefresh();
            notify('Added "' + M[key].name + '" as ' + label.toLowerCase() + '. It is drawn on this person in the 3D preview and is saved with the project.');
        } catch (err) { notify('Could not read that picture: ' + err.message); }
    } })));
    return row;
}
function l3PreviewEditor() {
    const box = el('div', { class: 'gfxpanel', style: 'margin:8px 0;border:1px solid #3d3460' });
    PV.ed = box; l3PreviewRefresh(); return box;
}
function l3PreviewRefresh() {
    if (typeof PV === 'undefined' || !PV.ed) return;
    const ed = PV.ed; ed.innerHTML = '';
    const L = level3dInit(), o = L.objs[PV.sel];
    if (!o) { PV.sel = -1; ed.append(el('h3', {}, '🖱 Edit in the picture'), el('p', { class: 'hint' }, 'Click a wall to change the picture it wears, or a person to open their character editor. The picture above is the game scene, not a mock-up: changes show in it immediately.'), el('button', { class: 'alt', onclick: async () => { await level3dSample(); renderAll(); } }, 'Start from a sample town')); return; }
    if (o.t === 'building') {
        ed.append(el('h3', {}, '🧱 Wall / building'), el('p', { class: 'hint' }, 'The wall picture is saved on this building. Pick any exterior, wallpaper or picture you uploaded, or add your own image.'));
        const entries = [...NRFacade.exteriors().map(id => [id, NRFacade.info(id).name]), ...NRFacade.wallpapers().map(id => [id, NRFacade.info(id).name]), ...Object.keys(L.facades || {}).map(k => [k, '🖼 ' + l3PvName(k, L, 'skin')])];
        ed.append(l3PvChooser('Wall picture ', entries, o.skin || 'plain', v => { l3PvSet(() => { o.skin = v; }); l3PreviewRefresh(); }), l3PvUploadWall(o), l3PvWallStrip(L, o.skin || 'plain', v => { l3PvSet(() => { o.skin = v; }); l3PreviewRefresh(); }),
            el('div', { class: 'row wrap' }, l3PvNum(o, 'w', 'Width', 2, 40), l3PvNum(o, 'd', 'Depth', 2, 40), l3PvNum(o, 'h', 'Height', 1, 60, .5)),
            l3PvChooser('Poster ', [['', '— none —'], ...NRFacade.POSTERS.map(p => [p.id, p.name]), ...Object.keys(L.posters || {}).map(k => [k, '🖼 ' + l3PvName(k, L, 'poster')])], o.poster || '', v => { l3PvSet(() => { o.poster = v || undefined; }); l3PreviewRefresh(); }),
            l3PvChooser('Roof ', [['', '— plain top —'], ...NRFacade.ROOFS.map(r => [r.id, r.name])], o.roof || '', v => { l3PvSet(() => { o.roof = v || undefined; }); l3PreviewRefresh(); }));
        return;
    }
    if (o.t === 'npc') {
        const SB = NRArcade.NRSandbox, cast = SB.castInfo(o.look || 'woman_red');
        ed.append(el('h3', {}, '🧑 Character editor · ' + (o.name || cast.name)), el('p', { class: 'hint' }, 'This is the person you clicked. Their body, clothing, face picture, name, role and line are all editable here and saved in the map.'));
        ed.append(l3PvChooser('Look ', SB.CAST.map(c => [c.id, c.name + (c.sex === 'f' ? ' (female)' : ' (male)')]), o.look || cast.id, v => { l3PvSet(() => { o.look = v; o.sex = SB.castInfo(v).sex; }); l3PreviewRefresh(); }),
            el('div', { class: 'row wrap' }, el('label', {}, 'Name ', el('input', { type: 'text', maxlength: 18, value: o.name || '', placeholder: cast.name, style: 'width:130px', onchange: e => l3PvSet(() => { o.name = e.target.value.slice(0, 18); }) })),
                el('label', {}, 'Sex ', el('select', { onchange: e => { l3PvSet(() => { o.sex = e.target.value; }); l3PreviewRefresh(); } }, ...['m', 'f'].map(v => { const op = el('option', { value: v }, v === 'f' ? 'Female' : 'Male'); if ((o.sex || cast.sex) === v) op.selected = true; return op; }))),
                l3PvChooser('Role ', SB.ROLES.map(r => [r.id, r.name]), o.role || cast.role, v => { l3PvSet(() => { o.role = v; }); l3PreviewRefresh(); })),
            el('label', {}, 'Line ', el('input', { type: 'text', maxlength: 40, value: o.line || '', placeholder: cast.line, style: 'width:100%;max-width:420px', onchange: e => l3PvSet(() => { o.line = e.target.value.slice(0, 40); }) })),
            l3PvChooser('Body ', NRCloth.BODIES.map(b => [b.id, b.name]), o.body || 'average', v => { l3PvSet(() => { o.body = v; }); l3PreviewRefresh(); }),
            l3PvChooser('Wearing ', NRCloth.KINDS.map(c => [c.id, c.name]), o.outfit || 'tshirt', v => { l3PvSet(() => { o.outfit = v; }); l3PreviewRefresh(); }),
            l3PvPic('Clothing picture', 'cloth', o.clothKey, k => { o.clothKey = k || undefined; }),
            l3PvPic('Face picture', 'faces', o.faceKey, k => { o.faceKey = k || undefined; }),
            el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: l3PvChars }, '🧍 Open the full character editor (2D hero + face wrap)'), el('span', { class: 'hint' }, 'The full Characters tab also has the premade hero picker and the 2D character builder.')));
        return;
    }
    ed.append(el('h3', {}, '✏️ ' + o.t + (o.id ? ' · ' + o.id : '')), el('p', { class: 'hint' }, 'This object is selected in the preview and in the top-down map. Its full controls are in the level builder below.'), el('button', { class: 'alt', onclick: () => { L3.sel = PV.sel; L3.refresh && L3.refresh(); const b = document.getElementById('l3sel'); if (b && b.scrollIntoView) b.scrollIntoView({ behavior: 'smooth', block: 'center' }); } }, 'Open its controls in the builder'));
}

function level3dTab(main) {
    if (P.arcade && P.arcade.mode === 'skate') return skateparkTab(main);
    if (P.arcade && P.arcade.mode === 'store3d') return storeTab(main);
    if (P.arcade && P.arcade.mode === 'shmup') return shmupDesignTab(main);
    if (P.arcade && P.arcade.mode === 'breakout') return breakoutDesignTab(main);
    if (P.arcade && (P.arcade.mode === 'race' || P.arcade.mode === 'combat' || P.arcade.mode === 'kartparty')) return raceDesignTab(main);
    if (P.arcade && P.arcade.mode === 'brawler') return brawlerDesignTab(main);
    if (P.arcade && P.arcade.mode === 'fps') return fpsDesignTab(main);
    if (P.arcade && P.arcade.mode === 'rail') return railDesignTab(main);
    if (P.arcade && P.arcade.mode === 'memory') return memoryDesignTab(main);
    if (P.arcade && P.arcade.mode === 'falling') return fallingDesignTab(main);
    if (P.arcade && P.arcade.mode === 'maze') return mazeDesignTab(main);
    if (P.arcade && P.arcade.mode === 'basketball') return basketballDesignTab(main);
    if (P.arcade && P.arcade.mode === 'baseball') return baseballDesignTab(main);
    const L = level3dInit(), box = el('div', { class: 'pane' }), cv = el('canvas', { width: 640, height: 640, style: 'width:100%;max-width:640px;border:1px solid #444;border-radius:6px;cursor:crosshair;image-rendering:pixelated' });
    box.append(el('h2', {}, '🏙 3D level builder'), el('p', { class: 'hint' }, 'Build the map for the 3D game types (open world, war, RPG world) on any console that has a 3D engine: DS, PlayStation, N64, and the in-editor 3D platformer on PC. Pick a tool, click the map. Buildings take their colour from your Asset library and can wear any of 24 wall looks (16 building exteriors and 8 wallpapers) or a picture you upload, hang one of 8 posters (or your own poster picture) on the side facing the spawn, and wear one of 7 roof covers; the Enemy tool places any of six enemy kinds with different abilities. The Person tool places a man or a woman you can rename, change from male to female, give another look, job and line; the Car tool places one of eight cars you can drive; the Tool tool places guns and trampolines; and the Power-up tool places a pickup with the ability you choose.'));
    const tools = [['select', '↖ Select / move'], ['building', '🏢 Building'], ['prop', '🌳 Prop'], ['model', '🧱 Built model'], ['ramp', '⛰ Ramp'], ['hazard', '🌋 Hazard'], ['star', '★ Star'], ['health', '+ Health'], ['ammo', 'Ammo'], ['enemy', 'Enemy'], ['npc', '🧑 Person'], ['car', '🚗 Car'], ['tool', '🔧 Tool'], ['powerup', '⚡ Power-up'], ['spawn', 'S Spawn'], ['erase', '🗑 Erase']];
    const bAssets = assetList('building'), pAssets = assetList('prop').filter(a => a.id.replace('prop_', '') in { tree: 1, pine: 1, bush: 1, rock: 1, crate: 1, barrel: 1, bench: 1, lamp: 1, sign: 1, car: 1, fence: 1, cone: 1, hydrant: 1, trash_can: 1, rail: 1, chest: 1, torch: 1 });
    if (!L3.asset) L3.asset = bAssets[0] ? bAssets[0].id : null;
    /* wall looks: the procedural skins from NRFacade plus every picture the user uploaded (stored as a data URL in P.level3d.facades) */
    const artKeys = () => Object.keys(L.facades || {}), artName = id => (NRFacade && NRFacade.has(id)) ? NRFacade.info(id).name : ((L.facades && L.facades[id] && L.facades[id].name) || id);
    const optOf = (v, n, cur) => { const o = el('option', { value: v }, n); if (v === cur) o.selected = true; return o; };
    const skinPicker = (cur, onpick) => el('label', {}, 'Wall look ', el('select', { onchange: e => onpick(e.target.value) },
        el('optgroup', { label: 'Building exterior' }, ...NRFacade.exteriors().map(id => optOf(id, NRFacade.info(id).name, cur || 'plain'))),
        el('optgroup', { label: 'Wallpaper' }, ...NRFacade.wallpapers().map(id => optOf(id, NRFacade.info(id).name, cur || 'plain'))),
        artKeys().length ? el('optgroup', { label: 'Your pictures' }, ...artKeys().map(k => optOf(k, '🖼 ' + artName(k), cur))) : ''));
    /* posters: eight printed designs plus any picture the user uploads */
    const posterKeys = () => Object.keys(L.posters || {});
    const posterName = id => (L.posters && L.posters[id] && L.posters[id].name) || NRFacade.poster(id).name;
    const posterAbout = id => el('span', { class: 'hint' }, id ? ((L.posters && L.posters[id]) ? 'Your own picture, hung on the wall the map\u2019s spawn faces.' : NRFacade.poster(id).about) : 'No poster. Pick one and it is hung on the side of the building that faces the map\u2019s spawn.');
    const posterPicker = (cur, onpick) => el('label', {}, 'Poster ', el('select', { onchange: e => onpick(e.target.value || null) },
        el('option', { value: '' }, '— none —'),
        el('optgroup', { label: 'Poster designs' }, ...NRFacade.POSTERS.map(p => optOf(p.id, p.name, cur))),
        posterKeys().length ? el('optgroup', { label: 'Your pictures' }, ...posterKeys().map(k => optOf(k, posterName(k), cur))) : ''));
    const roofAbout = id => el('span', { class: 'hint' }, id ? NRFacade.roof(id).about : 'The roof is a plain flat top; pick a cover to change it.');
    const roofPicker = (cur, onpick) => el('label', {}, 'Roof ', el('select', { onchange: e => onpick(e.target.value || null) }, el('option', { value: '' }, '— plain top —'), ...NRFacade.ROOFS.map(r => optOf(r.id, r.name, cur))));
    /* pictures of each poster and roof, drawn by the same code the game samples */
    const texStrip = (list, texOf, cur, onpick) => {
        const row = el('div', { class: 'row wrap', style: 'gap:4px;align-items:flex-end' });
        const paint = (c, t) => { const tmp = el('canvas'); tmp.width = t.w; tmp.height = t.h; tmp.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(t.data), t.w, t.h), 0, 0); c.getContext('2d').drawImage(tmp, 0, 0, 64, 64); };
        for (const it of list) {
            const c = el('canvas', { width: 64, height: 64, style: 'width:52px;height:52px;image-rendering:pixelated;border-radius:4px;display:block' });
            if (it.src) imageData(it.src).then(im => paint(c, im)).catch(() => { }); else { const t = texOf(it.id); if (t) paint(c, t); }
            row.append(el('button', { class: 'mini alt', title: it.name + (it.id === cur ? ' — in use' : ''), style: 'padding:2px;border:2px solid ' + (it.id === cur ? '#ffd23c' : 'transparent'), onclick: () => onpick(it.id) }, c, el('small', { style: 'display:block;max-width:56px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap' }, it.name)));
        }
        return row;
    };
    const posterStrip = (cur, onpick) => texStrip([...NRFacade.POSTERS, ...posterKeys().map(k => ({ id: k, name: posterName(k), src: L.posters[k].src }))], id => NRFacade.posterTex(id), cur, onpick);
    const roofStrip = (cur, onpick) => texStrip(NRFacade.ROOFS, id => NRFacade.roofTex(id), cur, onpick);
    const uploadPic = onkey => el('label', { class: 'hint' }, 'Upload a wall picture ', el('input', { type: 'file', accept: 'image/*', onchange: async e => {
        const f = e.target.files && e.target.files[0]; if (!f) return;
        try { const url = await new Promise((res, rej) => { const rd = new FileReader(); rd.onload = () => res(rd.result); rd.onerror = rej; rd.readAsDataURL(f); }); const im = await imageData(url);
            L.facades = L.facades || {}; const key = NRFacade.freeKey(L.facades);
            L.facades[key] = { name: f.name.replace(/\.[a-z0-9]+$/i, '').slice(0, 24), src: url, col: NRFacade.avg(im) }; dirty = true; onkey(key); renderAll();
            notify('Added "' + L.facades[key].name + '" as a 3D wall picture. Rename or delete it in the Wall pictures list. The in-editor 3D games and the PC export use the full picture; console ROMs are prebuilt without wall textures, so they use its average colour.');
        } catch (err) { notify('Could not read that picture: ' + err.message); }
    } }));
    /* every uploaded wall picture, with a thumbnail, a name you can change and a Delete button; deleting puts the
       buildings that wore it back on 'plain' and keeps the last one on the side so it can be restored */
    const picManager = () => {
        const box = el('div', { class: 'row wrap' }), keys = NRFacade.pictures(L.facades);
        box.append(el('b', {}, '🖼 Wall pictures (' + keys.length + ') '));
        if (!keys.length) box.append(el('span', { class: 'hint' }, 'No pictures uploaded yet. "Upload a wall picture" adds one, and it then appears in every Wall skin list.'));
        for (const k of keys) {
            const f = L.facades[k], row = el('div', { class: 'row wrap', style: 'align-items:center;gap:6px;border:1px solid #3a3a46;border-radius:6px;padding:4px;margin:2px 0' });
            const thumb = el('canvas', { width: 32, height: 32, title: f.name || k, style: 'width:32px;height:32px;image-rendering:pixelated;border-radius:4px;background:#222' });
            imageData(f.src).then(im => { const t = el('canvas', { width: im.w, height: im.h }); t.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(im.data), im.w, im.h), 0, 0); thumb.getContext('2d').drawImage(t, 0, 0, 32, 32); }).catch(() => { });
            const nameIn = el('input', { type: 'text', maxlength: 24, value: f.name || k, title: 'Type a new name for this picture', style: 'width:150px', onchange: e => { const n = NRFacade.renamePicture(L.facades, k, e.target.value); if (n === null) return; e.target.value = n; dirty = true; renderAll(); notify('Renamed the wall picture to "' + n + '". Every Wall skin list shows the new name; buildings wearing it keep it.'); } });
            const uses = NRFacade.countUse(L, k);
            row.append(thumb, nameIn, el('span', { class: 'hint' }, k + ' · ' + uses + ' building' + (uses === 1 ? '' : 's')),
                el('button', { class: 'alt', onclick: () => {
                    const pic = NRFacade.dropPicture(L.facades, k); if (!pic) return;
                    const n = NRFacade.unskin(L, k); L3.trash = { key: k, pic: pic, objs: n }; if (L3.skin === k) L3.skin = 'plain'; dirty = true; renderAll();
                    notify('Deleted "' + pic.name + '". ' + (n ? n + ' building' + (n === 1 ? '' : 's') + ' now use Plain stucco. ' : '') + 'You can bring it back with "↩ Restore last deleted picture".');
                } }, '🗑 Delete'));
            box.append(row);
        }
        if (L3.trash) box.append(el('button', { class: 'alt', onclick: () => {
            const t = L3.trash; L.facades = L.facades || {}; const key = L.facades[t.key] ? NRFacade.freeKey(L.facades) : t.key;
            L.facades[key] = t.pic; L3.trash = null; dirty = true; renderAll();
            notify('Restored "' + t.pic.name + '" as ' + key + '. Buildings reset to Plain stucco keep that look: pick the picture again on them to put it back.');
        } }, '↩ Restore last deleted picture'));
        return box;
    };
    /* a picture of every wall option, drawn from the same facade code the game samples, so each choice is seen
       before it is picked (the uploaded pictures are drawn from the user's own image) */
    const skinStrip = (cur, onpick) => {
        const box = el('div', {});
        const add = (row, id, name, tex, art) => {
            const c = el('canvas', { width: 64, height: 64, style: 'width:52px;height:52px;image-rendering:pixelated;border-radius:4px;display:block' });
            const btn = el('button', { class: 'mini alt', title: name + (art ? ' (your uploaded picture)' : '') + (id === (cur || 'plain') ? ' — in use' : ''), style: 'padding:2px;border:2px solid ' + (id === (cur || 'plain') ? '#ffd23c' : 'transparent'), onclick: () => onpick(id) }, c,
                el('small', { style: 'display:block;max-width:56px;overflow:hidden;text-overflow:ellipsis;white-space:nowrap' }, name));
            const paint = tex => { const t = el('canvas'); t.width = 64; t.height = 64; t.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(tex.data), 64, 64), 0, 0); c.getContext('2d').drawImage(t, 0, 0); };
            if (tex) paint(tex); else if (art) imageData(art).then(im => { const t = el('canvas'); t.width = im.w; t.height = im.h; t.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(im.data), im.w, im.h), 0, 0); c.getContext('2d').drawImage(t, 0, 0, 64, 64); }).catch(() => { });
            row.append(btn);
        };
        const rowOf = (label, ids) => { const row = el('div', { class: 'row wrap', style: 'gap:4px;align-items:flex-end' }, el('small', { style: 'min-width:76px;color:#bbb' }, label)); for (const id of ids) add(row, id, NRFacade.info(id).name, NRFacade.texture(id)); return row; };
        box.append(rowOf('Exterior', NRFacade.exteriors()), rowOf('Wallpaper', NRFacade.wallpapers()));
        if (artKeys().length) { const row = el('div', { class: 'row wrap', style: 'gap:4px;align-items:flex-end' }, el('small', { style: 'min-width:76px;color:#bbb' }, 'Your pictures')); for (const k of artKeys()) add(row, k, artName(k), null, L.facades[k].src); box.append(row); }
        return box;
    };
    const enemyPicker = (cur, onpick) => el('label', {}, 'Enemy ', el('select', { onchange: e => onpick(e.target.value) }, ...NRArcade.NRSandbox.ENEMIES.map(x => { const o = el('option', { value: x.id }, x.name); if (x.id === (cur || 'walker')) o.selected = true; return o; })));
    const enemyAbout = id => el('span', { class: 'hint' }, (NRArcade.NRSandbox.enemyInfo(id || 'walker').about || ''));
    /* people, cars, tools and power-ups: one picker each, and the picker says what the choice does in the game */
    const SBX = NRArcade.NRSandbox;
    const listPicker = (label, list, cur, onpick, fmt) => el('label', {}, label + ' ', el('select', { onchange: e => onpick(e.target.value) }, ...list.map(x => { const o = el('option', { value: x.id }, fmt ? fmt(x) : x.name); if (x.id === (cur || list[0].id)) o.selected = true; return o; })));
    const castPicker = (cur, onpick) => listPicker('Person ', SBX.CAST, cur, onpick, c => c.name + (c.sex === 'f' ? ' (female)' : ' (male)'));
    const castAbout = id => { const c = SBX.castInfo(id); return el('span', { class: 'hint' }, c.name + ' says “' + c.line + '”. ' + SBX.roleInfo(c.role).about); };
    const rolePicker = (cur, onpick) => listPicker('Does ', SBX.ROLES, cur, onpick);
    const carPicker = (cur, onpick) => listPicker('Car ', SBX.CARS, cur, onpick);
    const carAbout = id => { const c = SBX.carInfo(id); return el('span', { class: 'hint' }, c.about + ' Top speed ' + c.speed + '. Walk up to it and press X to drive; X again to get out.'); };
    const toolPicker = (cur, onpick) => listPicker('Tool ', SBX.TOOLS, cur, onpick);
    const toolAbout = id => { const t = SBX.toolInfo(id); return el('span', { class: 'hint' }, t.about); };
    const powerPicker = (cur, onpick) => listPicker('Ability ', SBX.POWERUPS, cur, onpick);
    const powerAbout = id => { const w = SBX.powerInfo(id); return el('span', { class: 'hint' }, w.about); };
    /* clothing and bodies: five outfits, seven realistic builds, and pictures uploaded for each character */
    const clothPicker = (cur, onpick) => listPicker('Wearing ', NRCloth.KINDS, cur, onpick);
    const clothAbout = id => el('span', { class: 'hint' }, NRCloth.kind(id).about);
    const bodyPicker = (cur, onpick) => listPicker('Body ', NRCloth.BODIES, cur, onpick);
    const bodyAbout = id => { const b = NRCloth.body(id); return el('span', { class: 'hint' }, b.about + ' Drawn at the detail the console allows.'); };
    const charPic = (label, map, cur, onpick) => {
        const M = L[map] = L[map] || {}, row = el('div', { class: 'row wrap', style: 'gap:4px;align-items:center' }, el('span', { class: 'hint' }, label + ' '));
        if (cur && M[cur]) {
            const c = el('canvas', { width: 32, height: 32, title: M[cur].name || cur, style: 'width:32px;height:32px;image-rendering:pixelated;border-radius:3px;background:#222' });
            imageData(M[cur].src).then(im => { const t = el('canvas', { width: im.w, height: im.h }); t.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(im.data), im.w, im.h), 0, 0); c.getContext('2d').drawImage(t, 0, 0, 32, 32); }).catch(() => { });
            row.append(c, el('span', {}, M[cur].name || cur), el('button', { class: 'alt', onclick: () => { l3snap(); onpick(null); dirty = true; renderAll(); } }, 'Remove'));
        }
        row.append(el('label', { class: 'hint' }, 'Upload ', el('input', { type: 'file', accept: 'image/*', onchange: async e => {
            const f = e.target.files && e.target.files[0]; if (!f) return;
            try {
                const url = await new Promise((res, rej) => { const rd = new FileReader(); rd.onload = () => res(rd.result); rd.onerror = rej; rd.readAsDataURL(f); }); await imageData(url);
                let i = 1; while (M[map + '_' + i]) i++; const key = map + '_' + i;
                M[key] = { name: f.name.replace(/\.[a-z0-9]+$/i, '').slice(0, 24), src: url };
                l3snap(); dirty = true; onpick(key); renderAll();
                notify('Added "' + M[key].name + '" as ' + label.toLowerCase() + '. The in-editor 3D game and the PC export draw it on the character; the DS / PlayStation / N64 ROMs reduce it to its main colours. Every console draws the body preset.');
            } catch (err) { notify('Could not read that picture: ' + err.message); }
        } })));
        return row;
    };
    const heroLook = () => {
        if (!P.arcade) return null;
        const cfg = P.arcade.cfg = P.arcade.cfg || {}, look = cfg.heroLook = cfg.heroLook || { body: 'average', outfit: 'tshirt' };
        const set = (k, v) => { cfg.heroLook = Object.assign({}, look, { [k]: v }); dirty = true; renderAll(); };
        return el('details', {}, el('summary', {}, '🧍 Player look: body, clothing and face picture (the hero)'),
            el('div', { class: 'row wrap' }, bodyPicker(look.body, v => set('body', v)), bodyAbout(look.body), clothPicker(look.outfit, v => set('outfit', v)), clothAbout(look.outfit),
                charPic('Clothing picture', 'cloth', look.clothKey, k => set('clothKey', k || undefined)), charPic('Face picture', 'faces', look.faceKey, k => set('faceKey', k || undefined))),
            el('p', { class: 'hint' }, 'The hero wears the outfit over the body preset, and an uploaded clothing picture is drawn on the chest and sets its colours. A face picture is drawn on the front of the head in place of the generated face. The in-editor 3D game and the PC export draw the pictures; the console ROMs reduce them to their main colours, and the DS wrestling engine already paints its own face wraps.'));
    };
    /* the car handling preset and camera are shared with the kart racer: one place to tune every drivable car */
    const driveLook = () => {
        if (!P.arcade) return null;
        const cfg = P.arcade.cfg = P.arcade.cfg || {};
        const setCfg = (k, v) => { cfg[k] = v; dirty = true; renderAll(); };
        return el('details', {}, el('summary', {}, '🚗 Car handling & camera (the same system as the kart racer)'),
            el('div', { class: 'row wrap' },
                el('label', {}, 'Handling ', dsgSel(SBX.DRIVE_PRESETS.map(p => [p.id, p.name + ' — ' + p.about]), cfg.drivePreset || 'arcade', v => setCfg('drivePreset', v))),
                el('label', {}, 'Default view ', dsgSel(SBX.DRIVE_VIEWS.map(v => [v.id, v.name + ' — ' + v.about]), cfg.driveCam || 'chase', v => setCfg('driveCam', v))),
                el('button', { class: 'alt', onclick: () => { cfg.drivePreset = 'kart'; cfg.driveCam = 'hood'; dirty = true; renderAll(); } }, 'Kart-racer feel')),
            el('p', { class: 'hint' }, 'Walk up to a car and press X. Arrows drive, hold C to drift and release for a mini-turbo, V swaps 1st person (hood / bumper) and 3rd person, X gets out. Every 3D game with a car uses this preset, including the open-world, war, RPG and life sims.'));
    };
    const bar = el('div', { class: 'row wrap' }, ...tools.map(([k, n]) => el('button', { class: L3.tool === k ? 'go' : 'alt', onclick: () => { L3.tool = k; L3.asset = k === 'building' ? (bAssets[0] || {}).id : k === 'prop' ? (pAssets[0] || {}).id : L3.asset; renderAll(); } }, n)));
    const opt = (list, cur) => el('select', { onchange: e => { L3.asset = e.target.value; } }, ...list.map(a => { const o = el('option', { value: a.id }, a.name); if (a.id === cur) o.selected = true; return o; }));
    const sz = (k, l, mn, mx) => el('label', {}, l + ' ', el('input', { type: 'number', min: mn, max: mx, value: L3[k], style: 'width:56px', onchange: e => { L3[k] = Math.max(mn, Math.min(mx, +e.target.value)); } }));
    const opts = el('div', { class: 'row wrap' });
    if (L3.tool === 'building') opts.append(opt(bAssets, L3.asset), skinPicker(L3.skin, v => { L3.skin = v; renderAll(); }), skinStrip(L3.skin, v => { L3.skin = v; renderAll(); }), uploadPic(v => { L3.skin = v; }), picManager(),
        sz('w', 'Width m', 2, 40), sz('d', 'Depth m', 2, 40), sz('h', 'Height m', 2, 60),
        el('div', { class: 'row wrap' }, posterPicker(L3.poster, v => { L3.poster = v; renderAll(); }), posterAbout(L3.poster), charPic('Poster picture', 'posters', L3.poster && String(L3.poster).indexOf('posters_') === 0 ? L3.poster : null, k => { L3.poster = k; })),
        posterStrip(L3.poster, v => { L3.poster = v; renderAll(); }),
        el('div', { class: 'row wrap' }, roofPicker(L3.roof, v => { L3.roof = v; renderAll(); }), roofAbout(L3.roof)),
        roofStrip(L3.roof, v => { L3.roof = v; renderAll(); }),
        el('p', { class: 'hint' }, 'Each picture in a strip is that look drawn by the same code the game uses: click one to wear it. Exterior walls, wallpaper, posters and roofs all show in the in-editor 3D platformer and the PC export; the DS / PlayStation / N64 ROMs are prebuilt without wall textures and paint the average colour of an uploaded picture instead. A poster hangs on the side of the building that faces the map\u2019s spawn.'));
    if (L3.tool === 'prop') opts.append(opt(pAssets, L3.asset));
    /* the built-model tool: every character and object made in the 3D sprite builder can be placed in the map. The
       object stands where it is clicked; the whole model list is one picker so a crate, a tree or a whole character
       is placed the same way. */
    const builtModels = l3Models();
    if (!builtModels.some(m => m.id === L3.modelId)) L3.modelId = builtModels[0] ? builtModels[0].id : null;
    const builderBtn = (label) => el('button', { class: 'alt', onclick: () => { tab = 'sprite3d'; navGrp = 'Assets'; renderAll(); } }, label || '🧱 Open the 3D sprite / object builder');
    const modelPicker = (cur, onpick) => el('select', { onchange: e => onpick(e.target.value) }, ...builtModels.map(m => optOf(m.id, l3ModelName(m), cur || '')));
    const yawInput = (cur, onpick) => el('label', {}, 'Faces ', el('input', { type: 'number', min: 0, max: 359, step: 15, value: Math.round((cur || 0) * 180 / Math.PI), style: 'width:60px', onchange: e => onpick((+e.target.value || 0) * Math.PI / 180) }));
    const scaleInput = (cur, onpick) => el('label', {}, 'Size ', el('input', { type: 'number', min: .2, max: 4, step: .1, value: cur == null ? 1 : cur, style: 'width:58px', onchange: e => onpick(Math.max(.2, Math.min(4, +e.target.value || 1))) }));
    if (L3.tool === 'model') {
        if (!builtModels.length) opts.append(el('p', { class: 'hint' }, 'Nothing built yet. The 3D sprite / object builder makes a character on a skeleton you draw, or a world object (crate, barrel, chest, tree, rock, street lamp, sign, fence, torch) block by block; whatever you build appears in this list and can be placed here.'), builderBtn());
        else opts.append(el('span', { class: 'hint' }, 'Model '), modelPicker(L3.modelId, v => { L3.modelId = v; renderAll(); }),
            yawInput(L3.modelYaw, v => { L3.modelYaw = v; }), scaleInput(L3.modelScale, v => { L3.modelScale = v; }), builderBtn(),
            el('p', { class: 'hint' }, 'Click the map to put the model there. It is drawn by the in-editor 3D platformer and the PC build; the prebuilt DS / PlayStation / N64 ROMs skip custom block models. Objects stand still; a built character stands where placed. Move, turn, resize or delete it with the Select tool; a Person can also wear a built character as its look.'));
    }
    if (L3.tool === 'hazard') opts.append(el('label', {}, 'Kind ', el('select', { onchange: e => { L3.hazard = e.target.value; } }, ...['lava', 'water'].map(v => { const o = el('option', { value: v }, v === 'lava' ? 'Lava (2 damage)' : 'Water (1 damage)'); if (L3.hazard === v) o.selected = true; return o; }))), sz('w', 'Width m', 2, 40), sz('d', 'Depth m', 2, 40), el('p', { class: 'hint' }, 'Visible in the in-editor 3D game and the PC / Xbox build. Lava hurts; water is a visible hazard too. Place it on the ground so it can be seen; the editor and the engine draw it above the floor.'));
    if (L3.tool === 'enemy') opts.append(enemyPicker(L3.eKind, v => { L3.eKind = v; renderAll(); }), enemyAbout(L3.eKind));
    if (L3.tool === 'npc') opts.append(castPicker(L3.look, v => { L3.look = v; renderAll(); }), castAbout(L3.look), el('p', { class: 'hint' }, 'Every person can be renamed, changed from male to female, given another look or job, and given his or her own line: click one with the Select tool, or place it and select it.'));
    if (L3.tool === 'car') opts.append(carPicker(L3.carStyle, v => { L3.carStyle = v; renderAll(); }), carAbout(L3.carStyle));
    if (L3.tool === 'tool') opts.append(toolPicker(L3.toolId, v => { L3.toolId = v; renderAll(); }), toolAbout(L3.toolId), el('p', { class: 'hint' }, 'Guns are pickups: walk over one and X shoots. A trampoline is a bounce pad you place and jump on.'));
    if (L3.tool === 'powerup') opts.append(powerPicker(L3.power, v => { L3.power = v; renderAll(); }), powerAbout(L3.power), el('p', { class: 'hint' }, 'Place one object per ability: collect it and that ability is yours for its time. Every object can be given any of the presets.'));
    if (L3.tool === 'ramp') opts.append(sz('w', 'Width m', 2, 30), sz('d', 'Length m', 2, 30), sz('h', 'Height m', 1, 12), el('label', {}, 'Rises along ', el('select', { onchange: e => { L3.axis = e.target.value; } }, ...['z', 'x'].map(a => { const o = el('option', { value: a }, a === 'z' ? 'north-south' : 'east-west'); if (L3.axis === a) o.selected = true; return o; }))));
    const selbox = el('div', { class: 'row wrap', id: 'l3sel' });
    const fillSel = () => { selbox.innerHTML = ''; const o = L.objs[L3.sel]; if (L3.tool !== 'select' || !o) { selbox.append(el('span', { class: 'hint' }, L3.tool === 'select' ? 'Click an object to select it, drag to move it. Arrow keys nudge. Delete removes it.' : '')); return; }
        const f = (k, l, mn, mx, st) => el('label', {}, l + ' ', el('input', { type: 'number', min: mn, max: mx, step: st || 1, value: o[k], style: 'width:60px', onchange: e => { l3snap(); o[k] = Math.max(mn, Math.min(mx, +e.target.value)); dirty = true; level3dDraw(cv); } }));
        selbox.append(el('b', {}, o.t + (o.id ? ' ' + o.id : '') + ' '), f('x', 'X', -120, 120), f('z', 'Z', -120, 120));
        if (o.t === 'building' || o.t === 'ramp' || o.t === 'hazard') selbox.append(f('w', 'Width', 2, 40), f('d', 'Depth', 2, 40));
        if (o.t === 'building' || o.t === 'ramp') selbox.append(f('h', 'Height', 1, 60, 0.5));
        if (o.t === 'hazard') selbox.append(el('label', {}, 'Kind ', el('select', { onchange: e => { l3snap(); o.kind = e.target.value; dirty = true; renderAll(); } }, ...['lava', 'water'].map(v => { const op = el('option', { value: v }, v === 'lava' ? 'Lava' : 'Water'); if ((o.kind || 'lava') === v) op.selected = true; return op; }))));
        if (o.t === 'building') selbox.append(skinPicker(o.skin || 'plain', v => { l3snap(); o.skin = v; dirty = true; renderAll(); }), skinStrip(o.skin || 'plain', v => { l3snap(); o.skin = v; dirty = true; renderAll(); }), uploadPic(v => { l3snap(); o.skin = v; dirty = true; }), picManager(),
            posterPicker(o.poster || null, v => { l3snap(); o.poster = v || undefined; dirty = true; renderAll(); }), posterAbout(o.poster), posterStrip(o.poster || null, v => { l3snap(); o.poster = v; dirty = true; renderAll(); }),
            charPic('Poster picture', 'posters', o.poster && String(o.poster).indexOf('posters_') === 0 ? o.poster : null, k => { l3snap(); o.poster = k || undefined; dirty = true; renderAll(); }),
            roofPicker(o.roof || null, v => { l3snap(); o.roof = v || undefined; dirty = true; renderAll(); }), roofAbout(o.roof), roofStrip(o.roof || null, v => { l3snap(); o.roof = v; dirty = true; renderAll(); }));
        if (o.t === 'enemy') selbox.append(enemyPicker(o.kind, v => { l3snap(); o.kind = v; dirty = true; renderAll(); }), enemyAbout(o.kind));
        if (o.t === 'npc') selbox.append(castPicker(o.look, v => { l3snap(); o.look = v; o.sex = SBX.castInfo(v).sex; dirty = true; renderAll(); }),
            el('label', {}, 'Name ', el('input', { type: 'text', maxlength: 18, value: o.name || '', placeholder: SBX.castInfo(o.look).name, style: 'width:120px', onchange: e => { l3snap(); o.name = e.target.value.slice(0, 18); dirty = true; } })),
            el('label', {}, 'Sex ', el('select', { onchange: e => { l3snap(); o.sex = e.target.value; dirty = true; renderAll(); } }, ...['m', 'f'].map(v => { const op = el('option', { value: v }, v === 'f' ? 'Female' : 'Male'); if ((o.sex || SBX.castInfo(o.look).sex) === v) op.selected = true; return op; }))),
            rolePicker(o.role || SBX.castInfo(o.look).role, v => { l3snap(); o.role = v; dirty = true; }),
            el('label', { title: 'Draw this person with a character you built instead of the preset look' }, 'Built model ', el('select', { onchange: e => { l3snap(); o.model = e.target.value || undefined; dirty = true; renderAll(); } },
                el('option', { value: '' }, '— the person’s own look —'), ...builtModels.filter(m => !(typeof NRSprite3D !== 'undefined' && NRSprite3D.isObject(m))).map(m => optOf(m.id, m.name, o.model || '')))),
            el('label', {}, 'Line ', el('input', { type: 'text', maxlength: 40, value: o.line || '', placeholder: SBX.castInfo(o.look).line, style: 'width:180px', onchange: e => { l3snap(); o.line = e.target.value.slice(0, 40); dirty = true; } })), castAbout(o.look),
            bodyPicker(o.body, v => { l3snap(); o.body = v; dirty = true; renderAll(); }), bodyAbout(o.body),
            clothPicker(o.outfit, v => { l3snap(); o.outfit = v; dirty = true; renderAll(); }), clothAbout(o.outfit),
            charPic('Clothing picture', 'cloth', o.clothKey, k => { l3snap(); o.clothKey = k || undefined; dirty = true; renderAll(); }),
            charPic('Face picture', 'faces', o.faceKey, k => { l3snap(); o.faceKey = k || undefined; dirty = true; renderAll(); }));
        if (o.t === 'car') selbox.append(carPicker(o.style, v => { l3snap(); o.style = v; o.col = SBX.carInfo(v).body; dirty = true; renderAll(); }),
            el('label', {}, 'Faces ', el('input', { type: 'number', min: 0, max: 359, step: 15, value: Math.round(((o.yaw || 0) * 180 / Math.PI) % 360), style: 'width:60px', onchange: e => { l3snap(); o.yaw = (+e.target.value || 0) * Math.PI / 180; dirty = true; level3dDraw(cv); } })), carAbout(o.style));
        if (o.t === 'model') selbox.append(el('span', { class: 'hint' }, 'Model '), builtModels.length ? modelPicker(o.model, v => { l3snap(); o.model = v; dirty = true; renderAll(); }) : builderBtn(),
            yawInput(o.yaw, v => { l3snap(); o.yaw = v; dirty = true; level3dDraw(cv); }), scaleInput(o.scale, v => { l3snap(); o.scale = v; dirty = true; level3dDraw(cv); }),
            el('span', { class: 'hint' }, 'Built in the 3D sprite builder; drawn by the in-editor 3D game and the PC build.'));
        if (o.t === 'tool') selbox.append(toolPicker(o.tool, v => { l3snap(); o.tool = v; dirty = true; renderAll(); }), toolAbout(o.tool));
        if (o.t === 'powerup') selbox.append(powerPicker(o.power, v => { l3snap(); o.power = v; dirty = true; renderAll(); }), powerAbout(o.power));
        selbox.append(el('button', { class: 'alt', onclick: () => { l3snap(); const c = JSON.parse(JSON.stringify(o)); c.x += 3; c.z += 3; L.objs.push(c); L3.sel = L.objs.length - 1; dirty = true; renderAll(); } }, 'Duplicate'), el('button', { class: 'alt', onclick: () => { l3snap(); L.objs.splice(L3.sel, 1); L3.sel = -1; dirty = true; renderAll(); } }, '🗑 Delete')); };
    const undoBar = el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { if (l3restore(L3.undo, L3.redo)) renderAll(); } }, '↶ Undo'), el('button', { class: 'alt', onclick: () => { if (l3restore(L3.redo, L3.undo)) renderAll(); } }, '↷ Redo'));
    fillSel();
    L3.refresh = () => { fillSel(); level3dDraw(cv); };
    box.append(bar, opts, undoBar);
    box.append(el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: () => { if (PV && PV.cv && PV.cv.scrollIntoView) PV.cv.scrollIntoView({ behavior: 'smooth', block: 'center' }); } }, '🎨 Edit a wall / person in the picture'), el('button', { class: 'alt', onclick: l3PvChars }, '🧍 Character editor'), builderBtn('🧱 3D sprite / object builder')));
    const hl = heroLook(); if (hl) box.append(hl);
    /* the ICW / Tony Soprano face tools, on this world's own tab: the hero and every person placed here */
    if (typeof faceStudioLevel === 'function' && P.level3d) { const fl = faceStudioLevel(); if (fl) box.append(fl); }
    const dl = driveLook(); if (dl) box.append(dl);
    box.append(selbox, cv, el('div', { class: 'row wrap' }, el('label', {}, 'Map half-size m ', el('input', { type: 'number', min: 20, max: 120, value: L.half, style: 'width:60px', onchange: e => { L.half = Math.max(20, Math.min(120, +e.target.value)); dirty = true; renderAll(); } })),
        el('button', { class: 'alt', onclick: async () => { await level3dSample(); renderAll(); } }, 'Start from a sample town'), el('button', { class: 'alt', onclick: () => { L.objs = []; dirty = true; renderAll(); } }, 'Clear map'),
        el('span', { class: 'hint' }, L.objs.length + ' objects (the DS engine holds about 290 boxes and 60 pickups / people; extra ones are dropped on export with a warning).')));
    cv.onclick = async e => {
        const r = cv.getBoundingClientRect(), S = r.width / (L.half * 2), x = Math.round((e.clientX - r.left) / S - L.half), z = Math.round((e.clientY - r.top) / S - L.half);
        if (L3.tool === 'select') return;
        l3snap();
        if (L3.tool === 'spawn') L.spawn = { x, z };
        else if (L3.tool === 'erase') { let bi = -1, bd = 1e9; L.objs.forEach((o, i) => { const d = Math.hypot(o.x - x, o.z - z) - (o.w || 1) / 2; if (d < bd) { bd = d; bi = i; } }); if (bi >= 0 && bd < 4) L.objs.splice(bi, 1); }
        else if (L3.tool === 'building') { const a = bAssets.find(q => q.id === L3.asset); L.objs.push({ t: 'building', id: L3.asset, x, z, w: L3.w, d: L3.d, h: L3.h, skin: L3.skin, poster: L3.poster || undefined, roof: L3.roof || undefined, col: a ? await assetColor(a.ref, [150, 120, 100]) : [150, 120, 100] }); }
        else if (L3.tool === 'prop') { const a = pAssets.find(q => q.id === L3.asset); L.objs.push({ t: 'prop', id: (L3.asset || 'prop_crate').replace('prop_', ''), x, z, col: a ? await assetColor(a.ref, [150, 120, 100]) : [150, 120, 100] }); }
        else if (L3.tool === 'model') { if (!L3.modelId) { notify('Build a character or object in the 3D sprite builder first.'); } else L.objs.push({ t: 'model', model: L3.modelId, x, z, yaw: L3.modelYaw || 0, scale: L3.modelScale == null ? 1 : L3.modelScale }); }
        else if (L3.tool === 'ramp') L.objs.push({ t: 'ramp', x, z, w: L3.w, d: L3.d, h: L3.h, axis: L3.axis, col: [160, 120, 70] });
        else if (L3.tool === 'hazard') L.objs.push({ t: 'hazard', kind: L3.hazard, x, z, w: L3.w, d: L3.d });
        else if (L3.tool === 'enemy') L.objs.push({ t: 'enemy', x, z, kind: L3.eKind });
        else if (L3.tool === 'npc') { const c = SBX.castInfo(L3.look); L.objs.push({ t: 'npc', x, z, look: c.id, sex: c.sex, role: c.role, name: '', line: '', body: 'average', outfit: c.sex === 'f' && c.style && c.style.skirt ? 'dress' : 'tshirt' }); }
        else if (L3.tool === 'car') { const c = SBX.carInfo(L3.carStyle); L.objs.push({ t: 'car', x, z, style: c.id, col: c.body, yaw: 0 }); }
        else if (L3.tool === 'tool') L.objs.push({ t: 'tool', x, z, tool: L3.toolId });
        else if (L3.tool === 'powerup') L.objs.push({ t: 'powerup', x, z, power: L3.power });
        else L.objs.push({ t: L3.tool, x, z });
        dirty = true; level3dDraw(cv); box.querySelector('.hint:last-child') && 0;
    };
    let drag = null; const pos = e => { const r = cv.getBoundingClientRect(), S = r.width / (L.half * 2); return { x: (e.clientX - r.left) / S - L.half, z: (e.clientY - r.top) / S - L.half }; };
    cv.onpointerdown = e => { if (L3.tool !== 'select') return; const p = pos(e), i = l3pick(L, p.x, p.z); L3.sel = i; fillSel(); level3dDraw(cv); if (i >= 0) { drag = { i, dx: L.objs[i].x - p.x, dz: L.objs[i].z - p.z, moved: false }; cv.setPointerCapture(e.pointerId); } };
    cv.onpointermove = e => { if (!drag) return; const p = pos(e), o = L.objs[drag.i]; if (!drag.moved) { l3snap(); drag.moved = true; } o.x = Math.round(p.x + drag.dx); o.z = Math.round(p.z + drag.dz); dirty = true; level3dDraw(cv); };
    cv.onpointerup = () => { if (drag && drag.moved) fillSel(); drag = null; };
    cv.tabIndex = 0; cv.onkeydown = e => { const o = L.objs[L3.sel]; if (L3.tool !== 'select' || !o) return; const k = e.key; if (k === 'Delete' || k === 'Backspace') { l3snap(); L.objs.splice(L3.sel, 1); L3.sel = -1; dirty = true; renderAll(); e.preventDefault(); } else if (k.startsWith('Arrow')) { l3snap(); if (k === 'ArrowLeft') o.x--; if (k === 'ArrowRight') o.x++; if (k === 'ArrowUp') o.z--; if (k === 'ArrowDown') o.z++; dirty = true; fillSel(); level3dDraw(cv); e.preventDefault(); } };
    main.append(box); level3dDraw(cv);
}
