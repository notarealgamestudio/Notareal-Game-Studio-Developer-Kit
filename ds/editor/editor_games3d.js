/* ------------------------------------------------------------------ 3D world games: The Hollow and the bracelet town.
   Both music and bracelet games are 3D worlds on the DS, not just a music screen or a design screen.
   These panels edit the world content (areas / people / shops / events / rivals) and build the same
   content into a real walkable 3D level (P.level3d) for the prebuilt world3d engine, then export it
   as a .nds (and the N64 / PlayStation builds use the same level). */

const g3Num = (label, o, k, mn, mx, after) => el('label', {}, label + ' ', el('input', { type: 'number', min: mn, max: mx, value: o[k], style: 'width:64px', onchange: e => { o[k] = Math.max(mn, Math.min(mx, +e.target.value || mn)); dirty = true; if (after) after(); } }));
const g3Txt = (o, k, len, w) => el('input', { value: o[k] || '', maxlength: len, style: 'width:' + (w || 150) + 'px', onchange: e => { o[k] = e.target.value.slice(0, len); dirty = true; } });
const g3Sel = (o, k, opts, after) => el('select', { onchange: e => { o[k] = e.target.value; dirty = true; if (after) after(); } }, ...opts.map(v => { const x = el('option', { value: v }, String(v)); if (String(o[k]) === String(v)) x.selected = true; return x; }));


/* ---- the same customization surface the other 3D engines get: world palette, hero look, building skins,
   people looks and the packed health/camera. Everything here is data; the console ROMs flat-colour what
   the browser / PC draw with textures. */
const g3HexRgb = h => [1, 3, 5].map(i => parseInt(String(h || '#000000').slice(i, i + 2), 16) || 0);
const g3RgbHex = c => '#' + (c || [0, 0, 0]).map(v => Math.max(0, Math.min(255, v | 0)).toString(16).padStart(2, '0')).join('');
function g3SyncWorld(W) {
    const L = P && P.level3d;
    if (!L || !W) return;
    L.sky = [g3HexRgb(W.skyTop), g3HexRgb(W.skyBottom)];
    L.ground = g3HexRgb(W.ground);
    L.hp = W.health;
    if (P.arcade && P.arcade.cfg) P.arcade.cfg.health = W.health;
}
function g3WorldLook(W, presets, commit) {
    if (!W) return '';
    const set = (k, v) => { W[k] = v; commit(); };
    const title = el('label', {}, 'Title ', el('input', { value: (P.meta && P.meta.title) || '', maxlength: 31, style: 'width:180px', onchange: e => { if (!P.meta) P.meta = {}; P.meta.title = e.target.value.slice(0, 31); if (P.arcade && P.arcade.cfg) P.arcade.cfg.title = P.meta.title; dirty = true; } }));
    const col = (label, k) => el('label', {}, label + ' ', el('input', { type: 'color', value: g3RgbHex(g3HexRgb(W[k])), style: 'width:36px;height:24px;padding:0', onchange: e => set(k, e.target.value) }));
    const presetsRow = el('div', { class: 'row wrap' }, el('b', {}, 'Looks:'), ...Object.entries(presets || {}).map(([id, p]) => el('button', {
        class: 'alt', title: p.name + ' — sky and ground colours the world3d header packs', onclick: () => { Object.assign(W, { preset: id, skyTop: p.skyTop, skyBottom: p.skyBottom, ground: p.ground }); commit(); renderAll(); }
    }, p.name)));
    const health = el('label', {}, 'Health / lives ', el('input', { type: 'number', min: 1, max: 100, value: W.health, style: 'width:58px', onchange: e => { W.health = Math.max(1, Math.min(100, +e.target.value || 1)); if (P.arcade && P.arcade.cfg) P.arcade.cfg.health = W.health; commit(); } }));
    const box = el('div', {},
        presetsRow,
        el('div', { class: 'row wrap' }, title, col('Sky top', 'skyTop'), col('Horizon', 'skyBottom'), col('Ground', 'ground'), health),
        el('p', { class: 'hint' }, 'Sky, ground and starting health are packed into the world3d header, so the DS / N64 / PSX ROMs and the browser preview all use them. The DS sandbox shows health as lives. Title is the build title packed in the header. Building skins and people looks below are written into the level when you Build; they show in the browser / PC build, while the console ROMs paint flat colours and shared people.'));
    return el('details', { open: '' }, el('summary', {}, '🎨 World look and health'), box);
}
function g3BuildingLook(o, commit) {
    if (typeof NRFacade === 'undefined') return '';
    const ids = ['plain'].concat(NRFacade.exteriors().filter(id => id !== 'plain'), NRFacade.wallpapers());
    const sel = (label, key, list, dflt, nameOf) => el('label', { title: 'The same building options as the 3D level builder; flat colour in the console ROMs' }, label + ' ', el('select', { onchange: e => { o[key] = e.target.value || undefined; commit(); } },
        dflt ? el('option', { value: '' }, dflt) : '', ...list.map(it => { const v = it.id || it, n = nameOf ? nameOf(it) : it.name; const x = el('option', { value: v }, n); if ((o[key] || '') === v) x.selected = true; return x; })));
    return el('span', { class: 'row wrap' }, sel('building', 'skin', ids.map(id => ({ id, name: NRFacade.info(id).name })), '', it => it.name),
        sel('poster', 'poster', NRFacade.POSTERS, '— none —', it => it.name), sel('roof', 'roof', NRFacade.ROOFS, '— plain top —', it => it.name));
}
function g3CastInfo(id) {
    const S = typeof NRArcade !== 'undefined' && NRArcade.NRSandbox;
    if (!S) return null;
    try { return S.castInfo(id); } catch (e) { return null; }
}
function g3PersonLook(o, commit, roleToo) {
    const S = typeof NRArcade !== 'undefined' && NRArcade.NRSandbox;
    if (!S) return [];
    const look = g3CastInfo(o.look) || S.CAST[0];
    const sel = (label, key, list, after) => el('label', {}, label + ' ', el('select', { onchange: e => { o[key] = e.target.value; if (after) after(e.target.value); commit(); } },
        ...list.map(x => { const v = x.id, n = x.name; const op = el('option', { value: v }, n); if (String(o[key] == null ? '' : o[key]) === String(v)) op.selected = true; return op; })));
    const out = [el('label', {}, 'look ', el('select', { onchange: e => {
        const c = g3CastInfo(e.target.value) || S.CAST[0]; o.look = c.id; o.sex = c.sex; if (!o.role) o.role = c.role;
        commit(); renderAll();
    } }, ...S.CAST.map(c => { const op = el('option', { value: c.id }, c.name); if ((o.look || look.id) === c.id) op.selected = true; return op; }))),
        el('label', {}, 'sex ', g3Sel(o, 'sex', ['f', 'm'], commit)),
        ...(roleToo ? [el('label', {}, 'does ', g3Sel(o, 'role', S.ROLES.map(r => r.id), commit))] : []),
        ...(typeof NRCloth !== 'undefined' ? [sel('body', 'body', NRCloth.BODIES), sel('wearing', 'outfit', NRCloth.KINDS)] : [])];
    return out;
}
function g3HeroLook() {
    if (!P.arcade || typeof NRCloth === 'undefined') return '';
    const cfg = P.arcade.cfg = P.arcade.cfg || {}, look = cfg.heroLook = cfg.heroLook || { body: 'average', outfit: 'tshirt' };
    const set = (k, v) => { cfg.heroLook = Object.assign({}, cfg.heroLook || look, { [k]: v }); dirty = true; renderAll(); };
    const pic = (label, map, key, onpick) => {
        const L = level3dInit(), M = L[map] = L[map] || {}, row = el('div', { class: 'row wrap', style: 'gap:4px;align-items:center' }, el('span', { class: 'hint' }, label + ' '));
        if (key && M[key]) {
            const c = el('canvas', { width: 32, height: 32, title: M[key].name || key, style: 'width:32px;height:32px;image-rendering:pixelated;border-radius:3px;background:#222' });
            imageData(M[key].src).then(im => { const t = el('canvas', { width: im.w, height: im.h }); t.getContext('2d').putImageData(new ImageData(new Uint8ClampedArray(im.data), im.w, im.h), 0, 0); c.getContext('2d').drawImage(t, 0, 0, 32, 32); }).catch(() => { });
            row.append(c, el('span', {}, M[key].name || key), el('button', { class: 'alt', onclick: () => { onpick(null); dirty = true; renderAll(); } }, 'Remove'));
        }
        row.append(el('label', { class: 'hint' }, 'Upload ', el('input', { type: 'file', accept: 'image/*', onchange: async e => {
            const f = e.target.files && e.target.files[0]; if (!f) return;
            try {
                const url = await new Promise((res, rej) => { const rd = new FileReader(); rd.onload = () => res(rd.result); rd.onerror = rej; rd.readAsDataURL(f); }); await imageData(url);
                let i = 1; while (M[map + '_' + i]) i++; const k = map + '_' + i;
                M[k] = { name: f.name.replace(/\.[a-z0-9]+$/i, '').slice(0, 24), src: url }; onpick(k); dirty = true; renderAll();
                notify('Added "' + M[k].name + '" as the hero’s ' + label.toLowerCase() + '. The browser / PC build draws it; the console ROMs reduce it to its main colours.');
            } catch (err) { notify('Could not read that picture: ' + err.message); }
        } })));
        return row;
    };
    return el('details', {}, el('summary', {}, '🧍 Player look: body, clothing and pictures (the hero)'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Body ', el('select', { onchange: e => set('body', e.target.value) }, ...NRCloth.BODIES.map(b => { const o = el('option', { value: b.id }, b.name); if (look.body === b.id) o.selected = true; return o; }))),
            el('label', {}, 'Wearing ', el('select', { onchange: e => set('outfit', e.target.value) }, ...NRCloth.KINDS.map(k => { const o = el('option', { value: k.id }, k.name); if (look.outfit === k.id) o.selected = true; return o; }))),
            pic('Clothing picture', 'cloth', look.clothKey, k => set('clothKey', k || undefined)), pic('Face picture', 'faces', look.faceKey, k => set('faceKey', k || undefined))),
        el('p', { class: 'hint' }, 'The hero wears the outfit over the body preset; an uploaded clothing picture sets the chest colours and a face picture replaces the generated face. This is the same Player look the 3D level builder edits, and the same one the browser preview and PC build draw.'));
}


/* Building a campaign level is destructive: the 3D level tab may hold objects the user moved.
   Ask before replacing, and say so in the panel. Cancel always keeps the current level exactly as it is. */
function g3LevelCount() { return P && P.level3d && Array.isArray(P.level3d.objs) ? P.level3d.objs.length : 0; }
function g3KeepOrReplace(what) {
    const n = g3LevelCount();
    if (!n) return true;
    return confirm('The 3D level tab already holds ' + n + ' objects, including anything you moved there.\n\nRebuilding ' + what + ' replaces the level with a fresh one.\n\nOK = replace the level.\nCancel = keep your level untouched.');
}
function g3Note() {
    const n = g3LevelCount();
    return n ? '⚠️ Your 3D level already has ' + n + ' objects (including anything you moved in the 3D level tab). Building or exporting asks first and replaces them; Cancel keeps your level exactly as it is.'
        : 'Building puts the campaign into the 3D level tab. There is no existing level to replace yet.';
}
const g3KeepMsg = () => 'Kept your 3D level (' + g3LevelCount() + ' objects). Nothing was changed.';


/* Play / Test a project's 3D world: the browser sandbox (NRArcade -> NR3DSandbox) builds its world from
   P.level3d, so the Hollow / Friendship Town can be walked here instead of only seen on the tool screens.
   This is a preview of the packed world, not the DS hardware and not the music/bench minigames. */
async function playWorld3D() {
    if (!P) return;
    const L = P.level3d;
    if (!L || !Array.isArray(L.objs) || !L.objs.length) {
        const tab = P.bracelet ? 'Bracelet' : 'Sigil';
        return notify('No 3D world in this project yet: open the ' + tab + ' tab and press Build the 3D world first.');
    }
    if (typeof NRView === 'undefined' || typeof NRArcade === 'undefined') return notify('The 3D preview engine is not loaded.');
    let frame, pl = {};
    try { pl = await level3dPayload(); } catch (e) { pl = {}; }   /* uploaded pictures are optional; never stop Play for one */
    try {
        const LV = pl.level3d || L;
        const cfg = Object.assign({}, (P.arcade && P.arcade.cfg) || {}, {
            level3d: LV, facades: pl.facades || {}, cloth: pl.cloth || {}, faces: pl.faces || {}, posters: pl.posters || {},
            goalStars: Math.max(1, +LV.goal || LV.objs.filter(o => o.t === 'star').length || 1)
        });
        if (pl.heroStyle) cfg.heroStyle = pl.heroStyle;
        if (LV.hp) cfg.health = LV.hp;
        frame = NRView.make(P, { mode: 'sandbox3d', cfg: cfg, seed: 7 });
    } catch (e) { return notify('The 3D preview could not start: ' + e.message); }
    const st = frame.game.s;
    if (st && st.king) st.king.dead = 1;                 // a project world has no sandbox king
    const cv = el('canvas', { width: 320, height: 240, class: 'pix play', style: 'width:min(640px,100%);height:auto;image-rendering:pixelated' });
    const controls = el('p', { class: 'hint' }, 'Arrows walk · Left/Right steer the camera · Z jump · X punch / dive · C crouch / ground pound · Esc closes. Live 3D from this project’s level, using the same world data the DS / N64 / PSX build packs.');
    const limits = el('p', { class: 'hint' }, 'What this preview does not show: the music maker or the bead bench (those stay on their own tabs), the sigil / reputation gates (all areas are open here), the final rival (the browser sandbox has no boss from the level), and all 52 town people (the browser sandbox draws at most 40). It also lets you punch enemies, which the exported DS sandbox cannot.');
    let stop = false, raf = 0; const keys = {};
    const close = () => { if (stop) return; stop = true; cancelAnimationFrame(raf); window.removeEventListener('keydown', kd); window.removeEventListener('keyup', ku); m.remove(); };
    const kd = e => { const k = e.key.length === 1 ? e.key.toLowerCase() : e.key; keys[k] = true; if (k === 'Escape') close(); if (e.key.indexOf('Arrow') === 0 || e.key === ' ') e.preventDefault(); };
    const ku = e => { const k = e.key.length === 1 ? e.key.toLowerCase() : e.key; keys[k] = false; };
    const m = modal('Test play: ' + ((P.meta && P.meta.title) || '3D world'), el('div', {}, cv, controls, limits), [['Close', close, 'alt']]);
    window.addEventListener('keydown', kd); window.addEventListener('keyup', ku);
    const g = cv.getContext('2d');
    const tick = () => { if (stop) return; if (!cv.isConnected) { close(); return; } frame.game.step(keys); frame.game.draw(g); raf = requestAnimationFrame(tick); };
    tick();
}

async function g3ExportDS(level, title, consoleName) {
    try {
        const proj = { arcade: { mode: 'sandbox3d', cfg: { title } }, level3d: level, genre: 'platformer_3d' };
        const res = NRWorld3D.build(proj); res.block = await withAssets(res.block);
        if (consoleName === 'n64' || consoleName === 'psx') {
            const con = consoleName, out = NRKit.patchROM(await gunzipB64(con === 'n64' ? ROMS.n64_world3d : ROMS.psx_world3d), res.block), nm = title.replace(/\W+/g, '_'), ext = con === 'n64' ? 'z64' : 'exe';
            await download(nm + '.' + ext, out.rom, 'application/octet-stream');
            return notify('Saved ' + nm + '.' + ext + ' - the same 3D world on ' + (con === 'n64' ? 'Nintendo 64' : 'PlayStation') + '.' + (res.warnings.length ? ' ' + res.warnings[0] : ''));
        }
        const out = NRKit.patchROM(await gunzipB64(ROMS.ds_world3d), res.block), nm = title.replace(/\W+/g, '_');
        await download(nm + '.nds', await withBanner(out.rom), 'application/octet-stream');
        notify('Saved ' + nm + '.nds: a walkable 3D world (' + res.stats.boxes + ' buildings/props, ' + res.stats.entities + ' people and pickups). Copy it to roms/NDS on your RG DS Plus and open it in DraStic.' + (res.warnings.length ? ' ' + res.warnings[0] : ''));
    } catch (e) { notify('Could not build the 3D world: ' + e.message); }
}

/* build / export buttons shared by both campaign panels: every one of them replaces P.level3d,
   so all four go through the same keep-or-replace prompt and export from the newly built level. */
function g3CampaignButtons(getLevel, name, romTitle, labels) {
    const go = con => {
        const L = getLevel();
        if (!g3KeepOrReplace(name)) return notify(g3KeepMsg());
        P.level3d = L;
        if (con === 'build') {
            dirty = true; renderAll();
            notify('Built ' + name + ' (' + L.objs.length + ' objects: venues, people, objectives, gates, the final rival). Open the 3D level tab to move anything.');
            return;
        }
        g3ExportDS(L, romTitle, con === 'ds' ? '' : con);
    };
    const buildLabel = g3LevelCount() ? '🧱 Rebuild ' + labels.short + ' (replaces level)' : '🧱 Build the ' + labels.short;
    return [
        el('button', { class: 'go', onclick: () => go('build') }, buildLabel),
        el('button', { class: 'go', onclick: () => go('ds') }, labels.ds),
        el('button', { class: 'alt', onclick: () => go('n64') }, '⬇ N64'),
        el('button', { class: 'alt', onclick: () => go('psx') }, '⬇ PSX')
    ];
}

/* ================================================================== The Hollow (music game) */
function hollowPanel(box) {
    if (typeof NRHollow === 'undefined') return;
    let C = NRHollow.content(P);
    g3SyncWorld(C.world);
    const commit = () => { NRHollow.set(P, C); g3SyncWorld(C.world); dirty = true; };   /* keep the edited objects the panel is bound to; P gets a repaired copy */
    const stats = () => {
        const s = NRHollow.stats(C), v = NRHollow.validate(C), camp = NRHollow.campaign(C);
        return `${s.areas} areas (${s.gigs} gig venues), ${s.rivals} rivals, ${s.sigils} sigils, ${s.objectives} track/sigil objectives, ${s.gates} gated areas, final rival ${camp.finalRival ? camp.finalRival.name : 'missing'}.` + (v.warnings.length ? ' ⚠️ ' + v.warnings.slice(0, 2).join(' ') : '');
    };
    const statLine = el('p', { class: 'hint' }, stats());
    const areasBox = el('div', {}), rivalsBox = el('div', {}), sigBox = el('div', {});

    const drawAreas = () => {
        areasBox.innerHTML = '';
        C.areas.forEach((a, i) => {
            const row = el('div', { class: 'row wrap', style: 'margin:2px 0;align-items:center' });
            row.append(g3Txt(a, 'name', 28, 150), g3Sel(a, 'kind', NRHollow.KINDS, commit), g3Num('respect', a, 'open', 0, 999, commit),
                el('label', { title: 'a sigil the player must own before this area opens' }, 'gate ', g3Sel(a, 'sigil', [''].concat(C.sigils.map(x => x.id)), commit)),
                el('label', { title: 'the track/sigil this area holds' }, 'objective ', g3Txt(a.objective, 'name', 40, 160)),
                g3Sel(a.objective, 'kind', [''].concat(NRHollow.OBJECTIVE_KINDS), commit),
                el('label', { title: 'the last area: needs every objective and ends with the final rival' }, el('input', { type: 'checkbox', checked: !!a.final, onchange: e => { a.final = e.target.checked; commit(); } }), ' final'),
                el('label', { title: 'cash a DJ gig here pays' }, '$ ', el('input', { type: 'number', min: 0, max: 9999, value: a.pay, style: 'width:66px', onchange: e => { a.pay = +e.target.value || 0; commit(); } })),
                el('input', { type: 'color', value: a.col, style: 'width:32px;height:22px;padding:0', onchange: e => { a.col = e.target.value; commit(); } }),
                g3BuildingLook(a, commit), g3Txt(a, 'about', 140, 260),
                el('button', { class: 'mini alt', onclick: () => { C.areas.splice(i, 1); commit(); drawAreas(); statLine.textContent = stats(); } }, '✕'));
            areasBox.append(row);
        });
        areasBox.append(el('button', { class: 'alt', onclick: () => { C.areas.push({ id: 'area' + (C.areas.length + 1), name: 'New area', about: '', kind: 'hub', open: 0, sigil: '', pay: 0, col: '#5a4a8a', final: false, objective: { kind: 'track', name: '' } }); commit(); drawAreas(); } }, '+ Add area'));
    };
    const drawRivals = () => {
        rivalsBox.innerHTML = '';
        C.rivals.forEach((r, i) => {
            rivalsBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0;align-items:center' },
                g3Txt(r, 'name', 28, 130), el('label', {}, 'in ', g3Sel(r, 'area', C.areas.map(a => a.id), commit)), g3Txt(r, 'style', 80, 180),
                el('label', {}, '$ ', el('input', { type: 'number', min: 0, max: 9999, value: r.reward.cash, style: 'width:64px', onchange: e => { r.reward.cash = +e.target.value || 0; commit(); } })),
                el('label', {}, 'respect ', el('input', { type: 'number', min: 0, max: 999, value: r.reward.respect, style: 'width:56px', onchange: e => { r.reward.respect = +e.target.value || 0; commit(); } })),
                el('label', { title: 'the sigil beating this rival grants' }, 'gives ', g3Sel(r, 'sigil', [''].concat(C.sigils.map(x => x.id)), commit)),
                ...g3PersonLook(r, commit, true),
                el('button', { class: 'mini alt', onclick: () => { C.rivals.splice(i, 1); commit(); drawRivals(); } }, '✕')));
        });
        rivalsBox.append(el('button', { class: 'alt', onclick: () => { C.rivals.push({ id: 'rival' + (C.rivals.length + 1), name: 'New rival', area: C.areas[0].id, style: '', reward: { cash: 100, respect: 8 }, sigil: '' }); commit(); drawRivals(); } }, '+ Add rival'));
    };
    const drawSigils = () => {
        sigBox.innerHTML = '';
        C.sigils.forEach((s, i) => sigBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0;align-items:center' },
            g3Txt(s, 'name', 28, 140), g3Txt(s, 'how', 120, 220), g3Txt(s, 'place', 40, 120), g3Txt(s, 'unlocks', 120, 220),
            el('button', { class: 'mini alt', onclick: () => { C.sigils.splice(i, 1); commit(); drawSigils(); } }, '✕'))));
        sigBox.append(el('button', { class: 'alt', onclick: () => { C.sigils.push({ id: 'sigil' + (C.sigils.length + 1), name: 'New sigil', unlocks: '', how: '', place: '' }); commit(); drawSigils(); } }, '+ Add sigil'));
    };
    drawAreas(); drawRivals(); drawSigils();
    box.append(el('h3', {}, '🗺 The Hollow - 3D world and its game content'),
        el('p', { class: 'hint' }, 'The songs are the soundtrack; this is the game they are played in. Eight areas you walk around on the DS, each with a venue, a rival, a gate (respect or sigil) and one mixtape track. Edit them here, then build or export the 3D world.'),
        statLine, g3WorldLook(C.world, NRHollow.WORLDS, commit), g3HeroLook(),
        el('p', { class: 'hint' }, g3Note()),
        el('div', { class: 'row wrap' },
            ...g3CampaignButtons(() => { C = NRHollow.set(P, C); return NRHollow.level(C); }, 'The Hollow', (P.meta && P.meta.title) || 'The Hollow', { short: '3D world', ds: '⬇ 3D DS ROM (.nds)' }),
            el('button', { class: 'alt', onclick: () => download('hollow_content.json', JSON.stringify(NRHollow.content(P), null, 1), 'application/json') }, '⬇ Export content'),
            el('button', { class: 'alt', onclick: async () => { const f = await pickFile('.json'); if (!f) return; try { C = NRHollow.set(P, JSON.parse(await f.text())); dirty = true; renderAll(); } catch (e) { notify('Could not read that file: ' + e.message); } } }, '⬆ Import content'),
            el('button', { class: 'alt', onclick: () => { if (!confirm('Reset The Hollow to the shipped areas, rivals and sigils?')) return; C = NRHollow.reset(P); dirty = true; renderAll(); } }, '↻ Reset'),
            el('button', { class: 'alt', title: 'Walk the gates in order and prove the campaign can be finished', onclick: () => { const r = NRHollow.simulate(C); notify(r.ok ? 'Win path exists: ' + r.steps.length + ' steps, all ' + r.objectives + ' objectives, final rival beaten (' + r.state.sigils.join(', ') + ').' : 'No win path: ' + (r.stuck[0] ? r.stuck[0].name + ' needs ' + JSON.stringify(r.stuck[0].needs) : 'the final rival is unreachable')); } }, '✅ Test win path')),
        el('p', { class: 'hint' }, 'The 3D ROM takes the world from the prebuilt world3d engine (data-only): buildings and props are boxes, people are NPC characters. It is the whole map you walk, not a menu.'),
        el('details', { open: '' }, el('summary', {}, 'Areas (' + C.areas.length + ')'), areasBox),
        el('details', { open: '' }, el('summary', {}, 'Rivals (' + C.rivals.length + ')'), rivalsBox),
        el('details', {}, el('summary', {}, 'Sigils (' + C.sigils.length + ')'), sigBox));
}

/* ================================================================== Friendship Bracelets (3D town) */
let bLifePage = 0, bCompPage = 0, bPatPage = 0;
function braceLifePanel(box) {
    if (typeof NRLifeEdit === 'undefined') return;
    let L = NRLifeEdit.ensure(P);
    g3SyncWorld(L.world);
    const commit = () => { NRLifeEdit.set(P, L); g3SyncWorld(L.world); dirty = true; };   /* keep the edited objects; P gets a repaired copy */
    const statLine = el('p', { class: 'hint' }, '');
    const stats = () => { const s = NRLifeEdit.stats(L), camp = NRLifeEdit.campaign(L); statLine.textContent = `${s.districts} districts, ${s.npcs} people, ${s.comps} jewelry parts, ${s.patterns} patterns, ${s.types} jewelry types, ${s.venues} business stages, ${s.events} events, ${s.commissions} commission kinds, ${s.rivals} rivals, ${s.chapters} chapters, ${s.endings} endings. ${camp.objectives.length} design objectives; final contest: ${camp.finalRival ? camp.finalRival.n : 'missing'}.`; };
    stats();
    const distBox = el('div', {}), npcBox = el('div', {}), typeBox = el('div', {}), venueBox = el('div', {}), eventBox = el('div', {}), jobBox = el('div', {}), rivalBox = el('div', {}), storyBox = el('div', {}), compBox = el('div', {}), patBox = el('div', {});
    const nth = (arr, n) => arr.slice(n * 8, n * 8 + 8);

    const drawDist = () => {
        distBox.innerHTML = '';
        L.districts.forEach(d => distBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0' },
            g3Txt(d, 'n', 28, 150), g3Num('rep', d, 'open', 0, 999, commit), g3Txt(d, 'design', 40, 170), g3Txt(d, 'music', 16, 90), g3BuildingLook(d, commit), g3Txt(d, 'about', 160, 300),
            el('input', { type: 'color', value: '#' + d.col.map(v => v.toString(16).padStart(2, '0')).join(''), style: 'width:32px;height:22px;padding:0', onchange: e => { d.col = [1, 3, 5].map(i => parseInt(e.target.value.slice(i, i + 2), 16) || 100); commit(); } }))));
        distBox.append(el('p', { class: 'hint' }, 'The "rep" number is the reputation a player needs before shopkeepers there will talk to them.'));
    };
    const drawNpc = () => {
        npcBox.innerHTML = '';
        const rows = nth(L.npcs, bLifePage);
        npcBox.append(el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { bLifePage = Math.max(0, bLifePage - 1); drawNpc(); } }, '◀'), el('span', { class: 'hint' }, `people ${bLifePage * 8 + 1}-${Math.min(L.npcs.length, bLifePage * 8 + 8)} of ${L.npcs.length}`), el('button', { class: 'alt', onclick: () => { bLifePage = Math.min(Math.max(0, Math.ceil(L.npcs.length / 8) - 1), bLifePage + 1); drawNpc(); } }, '▶')));
        rows.forEach(n => npcBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0' },
            g3Txt(n, 'n', 28, 130), g3Txt(n, 'career', 40, 130), g3Txt(n, 'age', 14, 60), el('label', {}, 'lives ', g3Sel(n, 'home', L.districts.map(d => d.id), commit)), el('label', {}, 'circle ', g3Sel(n, 'circle', L.circles.map(c => c.id), commit)),
            ...[0, 1].map(k => el('label', {}, 'style ' + (k + 1) + ' ', el('select', { onchange: e => { n.styles = n.styles || []; n.styles[k] = e.target.value; commit(); } }, ...NRLifeData.STYLES.map(v => { const o = el('option', { value: v }, v); if (n.styles[k] === v) o.selected = true; return o; })))),
            el('input', { type: 'number', min: 1, max: 112, value: n.birthday, title: 'birthday (day 1-112)', style: 'width:56px', onchange: e => { n.birthday = +e.target.value || 1; commit(); } }),
            g3Txt(n, 'about', 160, 220),
            ...g3PersonLook(n, commit, true))));
    };
    const drawTypes = () => {
        typeBox.innerHTML = '';
        L.types.forEach(t => typeBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0' }, g3Txt(t, 'n', 30, 180), g3Num('tier', t, 'tier', 0, 3, commit), el('label', {}, '$ ', el('input', { type: 'number', min: 0, max: 9999, step: .5, value: t.base, style: 'width:66px', onchange: e => { t.base = +e.target.value || 0; commit(); } })), g3Num('min', t, 'labor', 0, 600, commit))));
    };
    const drawVenues = () => {
        venueBox.innerHTML = '';
        L.venues.forEach(v => venueBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0' }, g3Txt(v, 'n', 26, 150), el('label', {}, 'rent ', el('input', { type: 'number', min: 0, max: 99999, value: v.rent, style: 'width:70px', onchange: e => { v.rent = +e.target.value || 0; commit(); } })), g3Num('traffic', v, 'traffic', 0, 500, commit), g3Num('capacity', v, 'cap', 1, 500, commit))));
    };
    const drawEvents = () => {
        eventBox.innerHTML = '';
        L.weekly.forEach(e => eventBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0' }, g3Txt(e, 'n', 32, 170), el('label', {}, 'day ', g3Sel(e, 'wd', [0, 1, 2, 3, 4, 5, 6], commit)), g3Num('from', e, 'from', 0, 23, commit), g3Num('to', e, 'to', 0, 23, commit), g3Txt(e, 'kind', 12, 90))));
        L.seasonal.forEach(e => eventBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0;opacity:.9' }, g3Txt(e, 'n', 32, 170), el('label', {}, 'season ', g3Sel(e, 'season', [0, 1, 2, 3], commit)), g3Num('day', e, 'day', 1, 28, commit), g3Txt(e, 'kind', 12, 90))));
    };
    const drawJobs = () => {
        jobBox.innerHTML = '';
        L.commissions.forEach(c => jobBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0' }, g3Txt(c, 'n', 40, 210), el('label', {}, '$ ', el('input', { type: 'number', min: 0, max: 99999, value: c.budget[0], style: 'width:64px', onchange: e => { c.budget[0] = +e.target.value || 0; commit(); } })), el('label', {}, 'to $', el('input', { type: 'number', min: 0, max: 99999, value: c.budget[1], style: 'width:64px', onchange: e => { c.budget[1] = +e.target.value || 0; commit(); } })), g3Num('days', c, 'days', 1, 60, commit), g3Num('quality', c, 'q', 0, 100, commit))));
    };
    const drawRivals = () => {
        rivalBox.innerHTML = '';
        L.rivals.forEach(r => rivalBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0' }, g3Txt(r, 'n', 28, 140), g3Num('skill', r, 'skill', 0, 10, commit), g3Txt(r, 'about', 120, 240))));
    };
    const drawStory = () => {
        storyBox.innerHTML = '';
        L.chapters.forEach(c => storyBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0' }, g3Txt(c, 'n', 32, 160), g3Txt(c, 'goal', 200, 380))));
        L.endings.forEach(e => storyBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0;opacity:.9' }, g3Txt(e, 'n', 32, 160), g3Txt(e, 'about', 120, 300))));
    };
    const drawComps = () => {
        compBox.innerHTML = '';
        const rows = L.comps.slice(bCompPage * 8, bCompPage * 8 + 8);
        compBox.append(el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { bCompPage = Math.max(0, bCompPage - 1); drawComps(); } }, '◀'), el('span', { class: 'hint' }, `parts ${bCompPage * 8 + 1}-${Math.min(L.comps.length, bCompPage * 8 + 8)} of ${L.comps.length}`), el('button', { class: 'alt', onclick: () => { bCompPage = Math.min(Math.max(0, Math.ceil(L.comps.length / 8) - 1), bCompPage + 1); drawComps(); } }, '▶')));
        rows.forEach(c => compBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0' }, g3Txt(c, 'n', 32, 170), g3Sel(c, 'kind', ['bead', 'letter', 'charm', 'stone'], commit), g3Num('tier', c, 'tier', 0, 3, commit), el('label', {}, '$ ', el('input', { type: 'number', min: .01, max: 999, step: .01, value: c.v, style: 'width:64px', onchange: e => { c.v = +e.target.value || .2; commit(); } })))));
    };
    const drawPats = () => {
        patBox.innerHTML = '';
        const rows = L.patterns.slice(bPatPage * 8, bPatPage * 8 + 8);
        patBox.append(el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { bPatPage = Math.max(0, bPatPage - 1); drawPats(); } }, '◀'), el('span', { class: 'hint' }, `patterns ${bPatPage * 8 + 1}-${Math.min(L.patterns.length, bPatPage * 8 + 8)} of ${L.patterns.length}`), el('button', { class: 'alt', onclick: () => { bPatPage = Math.min(Math.max(0, Math.ceil(L.patterns.length / 8) - 1), bPatPage + 1); drawPats(); } }, '▶')));
        rows.forEach(p => patBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0' }, g3Txt(p, 'n', 32, 190), el('label', {}, 'shape ', g3Sel(p, 'struct', Object.keys(NRLifeData.STRUCT), commit)), el('label', {}, 'palette ', g3Sel(p, 'palette', Object.keys(NRLifeData.PALETTES), commit)))));
    };
    drawDist(); drawNpc(); drawTypes(); drawVenues(); drawEvents(); drawJobs(); drawRivals(); drawStory(); drawComps(); drawPats();

    box.append(el('h3', {}, '🏘 Friendship Town - the 3D DS world'),
        el('p', { class: 'hint' }, 'The bracelet game is a walkable 3D town on the DS, not only the bench screen: eight districts, every one of the 52 people standing in the district they live in, each district\'s shops and a gathering spot. The bead and design tools stay the workbench inside that town. Everything below is the game data.'),
        statLine, g3WorldLook(L.world, NRLifeEdit.WORLDS, commit), g3HeroLook(),
        el('p', { class: 'hint' }, g3Note()),
        el('div', { class: 'row wrap' },
            ...g3CampaignButtons(() => { L = NRLifeEdit.set(P, L); return NRLifeEdit.level(L, P); }, 'Friendship Town', (P.meta && P.meta.title) || 'Friendship Town', { short: '3D town', ds: '⬇ 3D DS town ROM (.nds)' }),
            el('button', { class: 'alt', onclick: () => download('friendship_town.json', JSON.stringify(NRLifeEdit.ensure(P), null, 1), 'application/json') }, '⬇ Export world data'),
            el('button', { class: 'alt', onclick: async () => { const f = await pickFile('.json'); if (!f) return; try { L = NRLifeEdit.set(P, JSON.parse(await f.text())); dirty = true; renderAll(); } catch (e) { notify('Could not read that file: ' + e.message); } } }, '⬆ Import world data'),
            el('button', { class: 'alt', onclick: () => { if (!confirm('Reset the town to the generated world?')) return; P.bracelet.life = NRLifeEdit.seed((P.bracelet.cfg || {}).seed || 7); L = P.bracelet.life; dirty = true; renderAll(); } }, '↻ Reset'),
            el('button', { class: 'alt', title: 'Earn reputation, open every district, collect all eight designs and win the final contest', onclick: () => { const r = NRLifeEdit.simulate(L); notify(r.ok ? 'Win path exists: ' + r.steps.length + ' steps, all ' + r.objectives + ' designs, final contest won at ' + r.state.rep + ' reputation.' : 'No win path: ' + (r.stuck[0] ? r.stuck[0].name + ' needs ' + r.stuck[0].needs.rep + ' reputation (have ' + r.stuck[0].rep + ')' : 'the final contest is unreachable')); } }, '✅ Test win path')),
        el('p', { class: 'hint' }, 'Both ROMs are data-only builds on the prebuilt world3d engine. The bead-shop ROM (Export DS ROM at the top of the tab) is the workbench activity; this is the town it sits in.'),
        el('details', { open: '' }, el('summary', {}, 'Districts (' + L.districts.length + ')'), distBox),
        el('details', { open: '' }, el('summary', {}, 'People (' + L.npcs.length + ')'), npcBox),
        el('details', {}, el('summary', {}, 'Shops and rent (' + L.venues.length + ')'), venueBox),
        el('details', {}, el('summary', {}, 'Jewelry types (' + L.types.length + ')'), typeBox),
        el('details', {}, el('summary', {}, 'Events (' + (L.weekly.length + L.seasonal.length) + ')'), eventBox),
        el('details', {}, el('summary', {}, 'Commissions (' + L.commissions.length + ')'), jobBox),
        el('details', {}, el('summary', {}, 'Rivals (' + L.rivals.length + ')'), rivalBox),
        el('details', {}, el('summary', {}, 'Chapters and endings'), storyBox),
        el('details', {}, el('summary', {}, 'Jewelry parts (' + L.comps.length + ')'), compBox),
        el('details', {}, el('summary', {}, 'Patterns (' + L.patterns.length + ')'), patBox));
}
