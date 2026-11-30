/* editor_mon.js - the Monsters tab: the whole monster-collection RPG, editable.
 *
 * Everything a player would want to change is a control here: the 151 species (names, types, stats,
 * evolution, body plan, colour, dex lore), the eight towns and their leaders, the sixteen routes with
 * their encounter tables and trainers, the four hidden areas, every gate (crest count and key item),
 * the trainers' teams and dialogue, and the story beats. Every change is stored in P.mon and packed by
 * NRMon into the same block the GBC, GBA, DS, N64 and PlayStation engines read.
 */
const MON_UI = { tab: 'mon', sel: 0, town: 0, route: 0, hide: 0, gate: 0, tr: 0, story: 0 };
function monData() { return NRMon.normalize(P); }
function monTouch() { dirty = true; }
function monField(label, value, onchange, type) {
    const input = el('input', { type: type || 'text', value: value == null ? '' : value, style: 'width:110px', onchange: e => { onchange(type === 'number' ? +e.target.value : e.target.value); monTouch(); renderAll(); } });
    return el('label', {}, label + ' ', input);
}
function monSelect(label, value, options, onchange) {
    return el('label', {}, label + ' ', el('select', { onchange: e => { onchange(e.target.value); monTouch(); renderAll(); } },
        ...options.map(o => { const v = Array.isArray(o) ? o[0] : o, n = Array.isArray(o) ? o[1] : o; return el('option', Object.assign({ value: v }, String(value) === String(v) ? { selected: '' } : {}), n); })));
}
function monTypes() { return NRMonData.TYPES.map(t => [t.id, t.name]); }
function monSpeciesList() { return monData().monsters.map(m => [m.id, m.id + '. ' + m.name]); }
/* a live preview of the selected species, drawn from the same shape and tint the consoles use */
function monPreviewCanvas(canvas, m) {
    const g = canvas.getContext('2d'), W = canvas.width, H = canvas.height;
    const body = ['#c8a878', '#c04a4a', '#4a90c0', '#4a90c0', '#5fbf5f', '#8fd6e8', '#8a6ab0', '#5fbf5f', '#2a2a3e', '#e8c85a', '#c8a878', '#c8a878', '#c8a878', '#e8c85a', '#8fd6e8', '#c8a878'][m.tint & 15];
    const accent = ['#ffffff', '#e8c85a', '#5fbf5f', '#8fd6e8', '#4a90c0', '#ffffff', '#ffffff', '#8fd6e8', '#8a6ab0', '#ffffff', '#8a6ab0', '#5fbf5f', '#c04a4a', '#c04a4a', '#ffffff', '#8fd6e8'][m.tint & 15];
    g.fillStyle = '#101018'; g.fillRect(0, 0, W, H);
    g.fillStyle = '#1d2a1d'; g.fillRect(0, H * .78, W, H * .22);
    const cx = W / 2, bw = W * .52, bh = H * .5, by = H * .74;
    g.fillStyle = body;
    if (m.shape === 4) { for (let i = 0; i < 3; i++) g.fillRect(cx - bw / 2 + i * 6, by - bh + i * bh / 4, bw - 8, bh / 4 + 6); }
    else if (m.shape === 8) { g.beginPath(); g.moveTo(cx, by - bh); g.lineTo(cx + bw / 2, by - bh / 2); g.lineTo(cx, by); g.lineTo(cx - bw / 2, by - bh / 2); g.closePath(); g.fill(); }
    else {
        g.beginPath(); g.ellipse(cx, by - bh / 2, bw / 2, bh / 2, 0, 0, Math.PI * 2); g.fill();
        g.beginPath(); g.ellipse(cx, by - bh * .82, bw / 4, bh / 4, 0, 0, Math.PI * 2); g.fill();
        g.fillStyle = '#fff'; g.fillRect(cx - bw / 8, by - bh * .88, 5, 5); g.fillRect(cx + bw / 12, by - bh * .88, 5, 5);
        g.fillStyle = '#000'; g.fillRect(cx - bw / 8 + 1, by - bh * .88 + 1, 2, 2); g.fillRect(cx + bw / 12 + 1, by - bh * .88 + 1, 2, 2);
        g.fillStyle = accent;
        if (m.shape === 2) { g.fillRect(cx - bw * .7, by - bh * .7, bw * .2, bh * .5); g.fillRect(cx + bw * .5, by - bh * .7, bw * .2, bh * .5); }
        if (m.shape === 3) for (let i = 0; i < 3; i++) g.fillRect(cx - bw / 2 + i * bw / 3, by - 4, 6, 8);
        if (m.shape === 5 || m.shape === 9) g.fillRect(cx - bw / 2.5, by - 10, bw / 1.25, 10);
        if (m.shape === 7) { g.fillRect(cx - bw * .75, by - bh * .6, 10, bh * .35); g.fillRect(cx + bw * .6, by - bh * .6, 10, bh * .35); }
        if (m.shape === 9) { g.fillStyle = '#111'; g.fillRect(cx - bw / 4, by - bh * .72, bw / 2, bh / 4); g.fillStyle = '#e04040'; g.fillRect(cx - 8, by - bh * .66, 4, 4); g.fillRect(cx + 4, by - bh * .66, 4, 4); }
    }
    g.fillStyle = '#fff'; g.font = '10px sans-serif'; g.fillText(m.name, 8, 14);
    g.fillStyle = NRMonData.TYPES[m.t1].color; g.fillText(NRMonData.TYPES[m.t1].name + (m.t2 ? ' / ' + NRMonData.TYPES[m.t2].name : ''), 8, 27);
}
function monTab(main) {
    const m = monData(), box = el('div', { class: 'pane' });
    const tabs = [['mon', 'Monsters'], ['town', 'Towns'], ['route', 'Routes'], ['hide', 'Hidden areas'], ['gate', 'Gates'], ['tr', 'Trainers'], ['story', 'Story'], ['export', 'Export & check']];
    box.append(el('h2', {}, '👾 Monsters: the collection RPG'),
        el('p', { class: 'hint' }, 'Hollow Chorus is one game on five consoles: Game Boy Color, Game Boy Advance, Nintendo DS, Nintendo 64 and PlayStation. 151 species, eight towns, sixteen roads, four places nobody maps, gates that hold you back until a crest or a key item, and a story in twelve beats. Change anything below and every console build follows.'),
        el('div', { class: 'row wrap' }, ...tabs.map(([id, name]) => el('button', { class: 'mini ' + (MON_UI.tab === id ? '' : 'alt'), onclick: () => { MON_UI.tab = id; renderAll(); } }, name))),
        el('div', { class: 'row wrap' }, monField('Title', m.title, v => { m.title = v; P.meta = P.meta || {}; P.meta.title = v; }), monField('Author', m.author, v => m.author = v),
            monField('Player', m.player, v => { m.player = v; }), monField('Dex goal', m.dexGoal, v => m.dexGoal = v, 'number'), monField('Start money', m.money, v => m.money = v, 'number'),
            monSelect('Start town', m.startTown, m.towns.map(t => [t.id, t.name]), v => m.startTown = +v)));
    const body = el('div');
    box.append(body);

    if (MON_UI.tab === 'mon') {
        if (MON_UI.sel >= m.monsters.length) MON_UI.sel = 0;
        const sp = m.monsters[MON_UI.sel];
        const cv = el('canvas', { width: 220, height: 130, style: 'border:1px solid #333;border-radius:6px;max-width:100%' });
        setTimeout(() => monPreviewCanvas(cv, sp), 0);
        body.append(el('div', { class: 'row wrap', style: 'align-items:flex-start;gap:10px' },
            el('div', { class: 'row wrap', style: 'max-width:430px' },
                monSelect('Species', sp.id, monSpeciesList(), v => { MON_UI.sel = +v - 1; }),
                el('button', { class: 'alt', onclick: () => { MON_UI.sel = (MON_UI.sel + 1) % m.monsters.length; renderAll(); } }, 'Next ▸'),
                el('button', { class: 'alt', onclick: () => { m.monsters.push(Object.assign({}, sp, { id: Math.max(...m.monsters.map(x => x.id)) + 1, name: 'Newmon', evoTo: 0, evoLv: 0 })); MON_UI.sel = m.monsters.length - 1; monTouch(); renderAll(); } }, '+ New species'),
                monField('Name', sp.name, v => sp.name = v.slice(0, 9)),
                monSelect('Type 1', sp.t1, monTypes(), v => sp.t1 = +v), monSelect('Type 2', sp.t2, [[0, '(none)'], ...monTypes().slice(1)], v => sp.t2 = +v),
                monField('HP', sp.hp, v => sp.hp = v, 'number'), monField('Attack', sp.atk, v => sp.atk = v, 'number'), monField('Defence', sp.def, v => sp.def = v, 'number'), monField('Speed', sp.spd, v => sp.spd = v, 'number'),
                monField('Catch rate', sp.catch, v => sp.catch = v, 'number'),
                monSelect('Evolves into', sp.evoTo, [[0, '(never)'], ...monSpeciesList()], v => sp.evoTo = +v), monField('at level', sp.evoLv, v => sp.evoLv = v, 'number'),
                monSelect('Body plan', sp.shape, [[0, 'Blob (cute)'], [1, 'Quadruped'], [2, 'Bird'], [3, 'Insect'], [4, 'Serpent'], [5, 'Humanoid'], [6, 'Floating'], [7, 'Hulking'], [8, 'Crystal'], [9, 'Masked (creepy)']], v => sp.shape = +v),
                monSelect('Colour', sp.tint, Array.from({ length: 16 }, (_, i) => [i, 'Palette ' + (i + 1)]), v => sp.tint = +v),
                el('label', { style: 'display:block;width:100%' }, 'Dex lore ', el('textarea', { rows: 2, style: 'width:100%', oninput: e => { sp.lore = e.target.value; monTouch(); } }, sp.lore || ''))),
            el('div', {}, cv, el('p', { class: 'hint' }, 'The picture is the same body plan and palette the engines draw, so a new species already has a look on every console.'))));
        body.append(el('details', { style: 'margin-top:8px' }, el('summary', { class: 'hint' }, 'Species table (' + m.monsters.length + ')'),
            el('div', { style: 'max-height:220px;overflow:auto' }, el('table', { class: 'tbl' }, el('tr', {}, ...['#', 'Name', 'Type', 'HP', 'Atk', 'Def', 'Spd', 'Evolves'].map(h => el('th', {}, h))),
                ...m.monsters.map((s, i) => el('tr', { onclick: () => { MON_UI.sel = i; renderAll(); }, style: 'cursor:pointer' }, el('td', {}, String(s.id)), el('td', {}, s.name), el('td', {}, NRMonData.TYPES[s.t1].name + (s.t2 ? '/' + NRMonData.TYPES[s.t2].name : '')), el('td', {}, String(s.hp)), el('td', {}, String(s.atk)), el('td', {}, String(s.def)), el('td', {}, String(s.spd)), el('td', {}, s.evoTo ? 'lv' + s.evoLv : '—')))))));
    }

    if (MON_UI.tab === 'town') {
        body.append(el('p', { class: 'hint' }, 'Eight towns, each with its own leader, shop stock and crest. The leader id points into the trainer table.'));
        for (const t of m.towns) body.append(el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:6px 0' },
            el('b', { style: 'min-width:120px' }, t.id + '. ' + t.name),
            monField('Name', t.name, v => t.name = v.slice(0, 13)),
            monSelect('Theme', t.theme, NRMon.THEME_NAMES || [[1, 'Town'], [2, 'Port'], [3, 'Mine'], [4, 'Cliff'], [5, 'Snow'], [6, 'Swamp'], [7, 'League']], v => t.theme = +v),
            monField('Leader id', t.leader, v => t.leader = v, 'number'), monField('Shop tier', t.shop, v => t.shop = v, 'number'),
            monSelect('Gym type', t.gymType, monTypes().slice(1), v => t.gymType = +v), monField('Crest', t.crest, v => t.crest = v)));
    }
    if (MON_UI.tab === 'route') {
        body.append(el('p', { class: 'hint' }, 'Sixteen roads. "From" and "To" are town ids; the gate is the record that can block the road. Encounter rows are species id, lowest level and highest level.'));
        for (const r of m.routes) body.append(el('details', { style: 'border-bottom:1px solid #26262e;padding:4px 0' }, el('summary', {}, r.id + '. ' + r.name + ' · gate ' + (r.gate || '—')),
            el('div', { class: 'row wrap' }, monField('Name', r.name, v => r.name = v.slice(0, 13)), monField('From', r.from, v => r.from = v, 'number'), monField('To', r.to, v => r.to = v, 'number'), monField('Gate', r.gate, v => r.gate = v, 'number'),
                monSelect('Theme', r.theme, NRMon.THEME_NAMES || [[8, 'Meadow']], v => r.theme = +v)),
            ...(r.enc || []).map((e, i) => el('div', { class: 'row wrap' }, monSelect('Species', e.species, monSpeciesList(), v => e.species = +v), monField('min lv', e.lv, v => e.lv = v, 'number'), monField('max lv', e.maxLv, v => e.maxLv = v, 'number'),
                el('button', { class: 'alt', onclick: () => { r.enc.splice(i, 1); monTouch(); renderAll(); } }, 'Remove'))),
            el('button', { class: 'alt', onclick: () => { r.enc = r.enc || []; r.enc.push({ species: 1, lv: 5, maxLv: 7 }); monTouch(); renderAll(); } }, '+ Encounter'),
            el('p', { class: 'hint' }, 'Trainer ids: ' + (r.trainers || []).join(', '))));
    }
    if (MON_UI.tab === 'hide') {
        body.append(el('p', { class: 'hint' }, 'Four places nobody maps. Each hides behind a gate and ends with a guardian species.'));
        for (const h of m.hidden) body.append(el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:6px 0' },
            el('b', { style: 'min-width:120px' }, h.id + '. ' + h.name),
            monField('Name', h.name, v => h.name = v.slice(0, 13)), monField('Gate', h.gate, v => h.gate = v, 'number'),
            monSelect('Guardian', h.guardian, monSpeciesList(), v => h.guardian = +v),
            el('label', { style: 'width:100%' }, 'Lore ', el('input', { value: h.lore || '', style: 'width:70%', onchange: e => { h.lore = e.target.value; monTouch(); } }))));
    }
    if (MON_UI.tab === 'gate') {
        body.append(el('p', { class: 'hint' }, 'A gate opens when the player has the crest count and the key item. Key items come from the story as crests are won.'));
        for (const g of m.gates) body.append(el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:6px 0' },
            el('b', { style: 'min-width:120px' }, g.id + '. ' + g.name),
            monField('Crests needed', g.crest, v => g.crest = v, 'number'),
            monSelect('Key item', g.flag, [[0, '(none)'], ...m.items.map(i => [i.id, i.id + '. ' + i.name])], v => g.flag = +v),
            el('label', { style: 'width:100%' }, 'Message ', el('input', { value: g.msg || '', style: 'width:70%', onchange: e => { g.msg = e.target.value; monTouch(); } }))));
    }
    if (MON_UI.tab === 'tr') {
        body.append(el('p', { class: 'hint' }, 'Leaders, the rival, route trainers and the Hollow Choir. Team rows are species id and level.'));
        for (const t of m.trainers) body.append(el('details', { style: 'border-bottom:1px solid #26262e;padding:4px 0' }, el('summary', {}, t.id + '. ' + t.name + ' (' + t.cls + ')'),
            el('div', { class: 'row wrap' }, monField('Name', t.name, v => t.name = v.slice(0, 10)), monField('Class', t.cls, v => t.cls = v), monField('Reward', t.reward, v => t.reward = v, 'number'), monField('AI', t.ai, v => t.ai = v, 'number')),
            ...(t.team || []).map((x, i) => el('div', { class: 'row wrap' }, monSelect('Species', x.species, monSpeciesList(), v => x.species = +v), monField('Level', x.lv, v => x.lv = v, 'number'),
                el('button', { class: 'alt', onclick: () => { t.team.splice(i, 1); monTouch(); renderAll(); } }, 'Remove'))),
            el('button', { class: 'alt', onclick: () => { t.team = t.team || []; t.team.push({ species: 1, lv: 5 }); monTouch(); renderAll(); } }, '+ Monster'),
            el('div', { class: 'row wrap' }, el('label', { style: 'flex:1' }, 'Before ', el('input', { value: t.before || '', style: 'width:90%', onchange: e => { t.before = e.target.value; monTouch(); } })),
                el('label', { style: 'flex:1' }, 'After ', el('input', { value: t.after || '', style: 'width:90%', onchange: e => { t.after = e.target.value; monTouch(); } })))));
    }
    if (MON_UI.tab === 'story') {
        body.append(el('p', { class: 'hint' }, 'Twelve beats. The flag number is the progression bit the engines set; "kind" picks where it shows (intro, crest, rival, villain, league, clear, postgame).'));
        for (const s of m.story) body.append(el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:6px 0' },
            el('b', { style: 'min-width:32px' }, String(s.id)),
            monField('Flag', s.flag, v => s.flag = v, 'number'),
            monSelect('Kind', s.kind, Object.keys(NRMon.KIND).filter(k => k !== 'none'), v => s.kind = v),
            el('label', { style: 'flex:1' }, el('input', { value: s.text || '', style: 'width:100%', onchange: e => { s.text = e.target.value; monTouch(); } }))));
    }
    if (MON_UI.tab === 'export') {
        const v = NRMon.verify(P);
        body.append(el('h3', {}, 'Check the game'), el('div', {}, ...v.checks.map(c => el('div', { class: 'row', style: 'padding:2px 0' },
            el('span', { style: 'width:18px' }, { pass: '✅', warn: '⚠️', fail: '❌' }[c.status] || '•'),
            el('b', { style: 'margin-right:8px' }, c.label), el('span', { class: 'hint' }, c.detail)))));
        body.append(el('h3', { style: 'margin-top:12px' }, 'Build a cartridge'),
            el('p', { class: 'hint' }, 'Every file is the same game: ' + v.counts.monsters + ' species, ' + v.counts.towns + ' towns, ' + v.counts.routes + ' routes, ' + v.counts.hidden + ' hidden areas, ' + v.counts.trainers + ' trainers, ' + v.counts.items + ' items. The packed data is ' + Math.round(NRMon.build(P, {}).used / 1024) + ' KB.'),
            el('div', { class: 'row wrap' },
                el('button', { class: 'go', onclick: () => exportMonRom('gba') }, '⬇ Game Boy Advance (.gba)'),
                el('button', { class: 'go', onclick: () => exportMonRom('nds') }, '⬇ Nintendo DS (.nds)'),
                el('button', { class: 'go', onclick: () => exportMonRom('n64') }, '⬇ Nintendo 64 (.z64)'),
                el('button', { class: 'alt', onclick: () => exportMonRom('gbc'), title: 'Needs the Game Boy Color engine ROM; the packer trims lore text to fit 16 KB' }, '⬇ Game Boy Color (.gbc)'),
                el('button', { class: 'alt', onclick: () => exportMonRom('psx'), title: 'PlayStation engine source ships; the PS-EXE template needs PSn00bSDK to build' }, '⬇ PlayStation (.exe)'),
                el('button', { class: 'alt', onclick: () => { download('hollow_chorus.nrproj.json', JSON.stringify(P), 'application/json'); } }, '💾 Save project')),
            el('p', { class: 'hint' }, 'Copy the ROM to your flash card or emulator. Every Notareal ROM opens on the logo. GBA keeps a real SRAM save; the other ports currently start fresh each boot.'));
    }
    main.append(box);
}
async function exportMonRom(con) {
    try {
        const m = monData(), small = con === 'gbc', ext = { gbc: 'gbc', gba: 'gba', nds: 'nds', n64: 'z64', psx: 'exe' }[con] || 'bin';
        const key = 'mon_' + con;
        if (!ROMS[key]) throw new Error('The ' + con.toUpperCase() + ' engine ROM is not carried in this build of the studio. Rebuild the editor after adding it to build_editor.py.');
        const res = NRMon.build(P, { small });
        const rom = await gunzipB64(ROMS[key]);
        const out = NRMon.patch(rom, res.block, con);
        const nm = String(m.title || 'hollow_chorus').replace(/[^a-z0-9]+/gi, '_').toLowerCase();
        await download(nm + '.' + ext, out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.' + ext + ' — ' + res.counts.monsters + ' species, ' + res.counts.towns + ' towns, ' + res.counts.routes + ' routes, ' + res.counts.hidden + ' hidden areas.' + (res.warnings.length ? ' ' + res.warnings.join(' ') : ''));
    } catch (e) { notify('Could not build the ' + con.toUpperCase() + ' ROM: ' + e.message); }
}
