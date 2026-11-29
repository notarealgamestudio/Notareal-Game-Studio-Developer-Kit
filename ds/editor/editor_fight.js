/* ------------------------------------------------------------------ Fight tab: wrestling / fighting roster + play test */
function fightCfg() { if (!P.fight) { const ks = Object.keys(P.sprites); P.fight = JSON.parse(JSON.stringify(NRFight.DEFAULT)); P.fight.fighters[0].sprite = ks.includes('hero') ? 'hero' : ks[0]; P.fight.fighters[1].sprite = ks.includes('walker') ? 'walker' : ks[ks.length - 1]; } return P.fight; }

function wrestleCfg() { if (!P.wrestle) P.wrestle = NRKit.WRESTLE_DEFAULT(); return P.wrestle; }
function wrestle64Panel(box) {
    const C = NRWrestling64.settings(P), R = (castInit(), NRKit.castFor(P, 'wrestling')).slice(0, 4);
    const WM = NRWrestling64;
    const setNum = (k, v) => { C[k] = v; dirty = true; };
    const selC = (k, label, opts, val) => el('label', {}, label + ' ', el('select', { onchange: e => setNum(k, +e.target.value) }, ...opts.map(([v, n]) => { const o = el('option', { value: v }, n); if ((+val()) === +v) o.selected = true; return o; })));
    const rules = C.rules;
    const title = (P.meta && P.meta.title) || C.title || 'Notareal Wrestling 64';
    const preset = (w, id) => {
        const f = WM.finisherIndex(w);
        const set = {
            balanced: [0, 2, 6, 7, 8, 9, 11, 13, 16, f, 4, 22],
            striker: [1, 2, 8, 12, 6, 7, 11, 15, 17, f, 23, 22],
            grappler: [0, 2, 9, 10, 6, 7, 11, 13, 16, f, 4, 22],
            flyer: [0, 3, 8, 12, 6, 9, 11, 15, 17, f, 4, 22],
            powerhouse: [0, 2, 9, 10, 7, 6, 11, 14, 16, f, 5, 22]
        }[id];
        w.n64moves = set.slice(); dirty = true; renderAll();
    };
    box.append(el('div', { class: 'gfxpanel' }, el('b', {}, '🕹 Nintendo 64: AKI-inspired match engine'),
        el('p', { class: 'hint' }, 'A real .z64 ROM built from the N64 engine in this kit. It follows the AKI wrestling model: a spirit meter, timed reversals, limb damage, rope breaks, weak/strong strikes, front and back grapples, running and top-rope moves, pins with a kick-out mash, and a finisher you can only hit when the spirit bar is full. The engine uses the 24 moves below; the Move Lab chooses which moves fill each wrestler\'s 12 slots. Coders can edit the C source in ds/engine/wrestling64 and replace the ROM in Engines & updates.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Title ', el('input', { value: title, onchange: e => { if (!P.meta) P.meta = {}; P.meta.title = e.target.value; C.title = e.target.value; dirty = true; } })),
            selC('matchType', 'Match type', WM.MATCHES.map(m => [m.id, m.name]), () => C.matchType),
            selC('arena', 'Arena', [[0, 'Arena'], [1, 'Backyard'], [2, 'Cage / underground']], () => C.arena)),
        el('div', { class: 'row wrap' }, selC('difficulty', 'CPU', [[0, 'Easy'], [1, 'Normal'], [2, 'Hard']], () => C.difficulty),
            selC('minutes', 'Time', [[5, '5 min'], [10, '10 min'], [15, '15 min']], () => C.minutes),
            el('label', {}, el('input', { type: 'checkbox', ...(rules.ropeBreak ? { checked: '' } : {}), onchange: e => { rules.ropeBreak = e.target.checked; dirty = true; } }), ' Rope breaks'),
            el('label', {}, el('input', { type: 'checkbox', ...(rules.limbDamage ? { checked: '' } : {}), onchange: e => { rules.limbDamage = e.target.checked; dirty = true; } }), ' Limb damage'),
            el('label', {}, el('input', { type: 'checkbox', ...(rules.reversals ? { checked: '' } : {}), onchange: e => { rules.reversals = e.target.checked; dirty = true; } }), ' Reversals')),
        el('p', { class: 'hint' }, WM.MATCHES[C.matchType] ? WM.MATCHES[C.matchType].hint : ''),
        R.length < 4 ? el('p', { class: 'hint' }, 'The N64 menu shows four wrestlers. Add ' + (4 - R.length) + ' more in Assets > Characters to fill a Fatal 4-Way.') : '',
        ...R.map((w, i) => el('details', { class: 'gfxpanel' }, el('summary', {}, el('b', {}, (w.name || ('Wrestler ' + (i + 1))) + ' - move lab'), el('span', { class: 'hint' }, '  ' + (WM.MOVES[WM.finisherIndex(w)] || {}).name)),
            el('div', { class: 'row wrap' }, el('b', {}, 'AKI preset: '), ...['balanced', 'striker', 'grappler', 'flyer', 'powerhouse'].map(id => el('button', { class: 'mini alt', onclick: () => preset(w, id) }, id)),
                el('button', { class: 'mini alt', onclick: () => { R.forEach(x => x.n64moves = WM.slots(w).slice()); dirty = true; renderAll(); } }, 'copy to all')),
            el('div', { class: 'row wrap' }, el('label', {}, 'Finisher ', el('select', { onchange: e => { w.fin64 = +e.target.value; w.n64moves = WM.slots(w); dirty = true; renderAll(); } }, ...WM.MOVES.filter(m => m.type === 'finish').map(m => { const o = el('option', { value: m.id }, m.name); if (WM.finisherIndex(w) === m.id) o.selected = true; return o; }))),
                el('label', {}, 'AI style ', el('select', { onchange: e => { w.ai = +e.target.value; dirty = true; } }, ...['Balanced', 'Striker', 'Grappler', 'High flyer', 'Powerhouse'].map((n, k) => { const o = el('option', { value: k }, n); if ((w.ai | 0) === k) o.selected = true; return o; })))),
            el('div', { class: 'row wrap' }, ...WM.SLOTS.map(([slot, label], k) => {
                const cur = WM.slots(w)[k], choices = WM.moveChoices(k);
                return el('label', {}, label + ' ', el('select', { onchange: e => { w.n64moves = WM.slots(w); w.n64moves[k] = +e.target.value; dirty = true; } }, ...choices.map(m => { const o = el('option', { value: m.id }, m.name + (m.type === 'submit' ? ' (submission)' : '')); if (cur === m.id) o.selected = true; return o; })));
            })),
            el('p', { class: 'hint' }, 'Move timing is fixed by the engine so every wrestler can reverse it: startup / active / recovery frames, damage, body part and reversal difficulty are shown in the JSON export.'))),
        el('div', { class: 'row wrap' },
            el('button', { class: 'go', onclick: exportWrestle64Rom }, '⬇ Export Nintendo 64 wrestling ROM (.z64)'),
            el('button', { class: 'alt', onclick: () => download('wrestling64_moves.json', JSON.stringify({ format: WM.FORMAT, moves: WM.MOVES, slots: WM.SLOTS, roster: R.map(w => ({ name: w.name, finisher: WM.finisherIndex(w), moves: WM.slots(w) })) }, null, 2), 'application/json') }, 'Export move data (JSON)'),
            el('button', { class: 'alt', onclick: async () => { const f = await pickFile('.json'); if (!f) return; try { const j = JSON.parse(await f.text()); if (j.format !== WM.FORMAT || !Array.isArray(j.roster)) throw new Error('not a Wrestling 64 move file'); j.roster.forEach((x, i) => { if (R[i] && Array.isArray(x.moves)) { R[i].n64moves = x.moves.slice(0, 12); if (x.finisher != null) R[i].fin64 = x.finisher; } }); dirty = true; renderAll(); notify('Imported movesets for ' + Math.min(R.length, j.roster.length) + ' wrestler(s).'); } catch (x) { notify('Could not import: ' + x.message); } } }, 'Import move data…')),
        el('p', { class: 'hint' }, 'The N64 download opens on the NOTAREAL logo, then Choose Wrestler > Choose Opponent > Match Type. A strike, B grapple/strong, Z block or reverse, R run, C-down pin, C-up taunt, C-left climb, Start pause. The engine is software-rendered, so it runs on stock N64 emulators and flash carts.')));
}

async function exportWrestle64Rom() {
    try {
        const res = NRWrestling64.build(P);
        const out = NRKit.patchROM(await gunzipB64(ROMS.n64_wrestling64), res.block), vchk = NRVerify.rom(out.rom, { file: 'wrestling64.z64' });
        const nm = ((P.meta && P.meta.title) || (P.wrestle && P.wrestle.n64 && P.wrestle.n64.title) || 'wrestling64').replace(/\W+/g, '_');
        await download(nm + '.z64', out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.z64 (' + res.roster + ' wrestlers). ' + NRVerify.brief(vchk) + (vchk.ok ? '' : ' ' + vchk.errors.join(' ')) + ' Open it in ares, Mupen64Plus or on an N64 flash cart. It opens on the NOTAREAL logo. The match type, arena, time, CPU difficulty, rules, roster moves and finishers all came from this project.');
    } catch (e) { notify('Could not build the N64 wrestling ROM: ' + e.message); }
}

function wrestlePanel(box) {
    const W = wrestleCfg(), R = (castInit(), NRKit.castFor(P, 'wrestling')), num = (o, k, l, mn, mx, st) => el('label', {}, l + ' ', el('input', { type: 'number', min: mn, max: mx, step: st || 1, value: o[k], style: 'width:62px', onchange: e => { o[k] = Math.max(mn, Math.min(mx, +e.target.value)); dirty = true; } }));
    const sel = (o, k, l, names) => el('label', {}, l + ' ', el('select', { onchange: e => { o[k] = +e.target.value; dirty = true; } }, ...names.map((n, i) => { const x = el('option', { value: i }, n); if ((o[k] | 0) === i) x.selected = true; return x; })));
    const MT = ['Singles', 'No disqualification', '2 out of 3 falls', 'Steel cage', 'Last man standing', 'Ask before each match'];
    box.append(el('div', { class: 'gfxpanel' }, el('b', {}, '🤼 3D wrestling game for the Nintendo DS (the ICW match engine)'),
        el('p', { class: 'hint' }, 'Real 3D ring, referee, pins, ropes, finishers and move hints. Add 2 to 8 wrestlers: each gets a generated face and body, a finisher, a theme song and heel or face. The same game is what the DS ROM plays.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Title ', el('input', { value: W.title || '', onchange: e => { W.title = e.target.value; dirty = true; } })), sel(W, 'matchType', 'Match type', MT)),
        el('label', { class: 'row wrap' }, el('input', { type: 'checkbox', ...(W.limbs === false ? {} : { checked: '' }), onchange: e => { W.limbs = e.target.checked; dirty = true; } }), ' Body-part damage: a worked-over arm hits softer, hurt legs slow a wrestler and make kick-outs harder, head damage keeps him down longer. The HUD shows HEAD / BODY / ARM / LEG damage under each spirit bar.'),
        ...R.map((w, i) => el('div', { class: 'gfxpanel' }, el('div', { class: 'row wrap' }, el('b', {}, w.name + ' '), el('small', {}, '(look and body: Assets > Characters) '),
            sel(w, 'fin', 'Finisher', ['Barn Burner', 'Graveyard Shift', 'Snake Bite', 'Forehead Tap']), sel(w, 'heel', 'Role', ['Face', 'Heel']),
            el('button', { class: 'alt', onclick: () => { if (R.length > 2) { w.games = w.games || {}; w.games.wrestling = false; dirty = true; renderAll(); } } }, 'Take out of this game')),
            el('div', { class: 'row wrap' }, el('b', {}, 'Stats (%): '), num(w, 'power', 'Power', 40, 200, 5), num(w, 'tough', 'Toughness', 40, 200, 5), num(w, 'speed', 'Speed', 40, 200, 5), num(w, 'gain', 'Momentum gain', 40, 200, 5), el('small', {}, 'Power = damage dealt. Toughness = damage taken is divided by it.')),
            el('div', { class: 'row wrap' }, el('b', {}, 'Grapple moves (B + direction): '), ...['Up', 'Down', 'Left', 'Right'].map((dn, k) => { w.moves = w.moves || [1, 2, 3, 4]; return el('label', {}, dn + ' ', el('select', { onchange: e => { w.moves[k] = +e.target.value; dirty = true; } }, ...['Suplex', 'Body slam', 'Belly suplex', 'Snap DDT', 'Neckbreaker'].map((n, i) => { const o = el('option', { value: i }, n); if (w.moves[k] === i) o.selected = true; return o; }))); })),
            el('div', { class: 'row wrap' }, sel(w, 'preset', 'Entrance theme', ['Rock', 'Dark', 'Punk']), num(w, 'key', 'Key 0-11', 0, 11), num(w, 'tempo', 'Tempo', 60, 200, 4)))),
        el('div', { class: 'row' }, R.length < 8 ? el('button', { class: 'alt', onclick: () => { const c = NRKit.CAST_NEW(P.cast.length); c.name = 'Wrestler ' + (R.length + 1); c.games.skate = false; P.cast.push(c); dirty = true; renderAll(); } }, '+ Add wrestler') : '',
            el('button', { class: 'go', title: 'Real Nintendo DS ROM: plays in DraStic on the RG DS Plus', onclick: exportWrestleRom }, '⬇ Export 3D wrestling DS ROM')),
        el('p', { class: 'hint' }, 'The ring, crowd and move list are built into the engine for now. There is no in-editor preview of the 3D match: export the ROM to play it.')));
}
async function exportWrestleRom() {
    try { const W = wrestleCfg(), res = NRKit.buildDSWrestling(P); res.block = await withAssets(res.block); const out = NRKit.patchROM(await gunzipB64(ROMS.ds_wrestling), res.block), finalRom = await withBanner(out.rom), vchk = NRVerify.rom(finalRom, { file: 'wrestling.nds' }), nm = (W.title || 'wrestling').replace(/\W+/g, '_');
        await download(nm + '.nds', finalRom, 'application/octet-stream'); notify('Saved ' + nm + '.nds: ' + NRVerify.brief(vchk) + ' Copy to RG DS Plus roms/NDS, open in DraStic. Pick a match type, your wrestler and your rival. A strike, B grapple, Y pin, X taunt.'); }
    catch (e) { notify('Could not build the wrestling ROM: ' + e.message); }
}
function fightTab(main) {
    const C = fightCfg(), box = el('div', { class: 'pane' }), keys = Object.keys(P.sprites);
    box.append(el('h2', {}, '🤼 Wrestling / fighting'), el('p', { class: 'hint' }, 'Two fighters in a ring. A strikes (3-hit combo), B grabs then throws, Y blocks, X taunts to build momentum. When the gold momentum bar is full, hold A+B up close for a finisher. Knock your rival down below 40% health, stand close and hold A for a three count to win by pin. Controller or keyboard (arrows, Z, X, C, V). Use the Graphics tab Wrestler style on your sprites first.'),
        el('label', {}, 'Match title ', el('input', { value: C.title, onchange: e => { C.title = e.target.value; dirty = true; } })));
    box.append(el('label', { class: 'gfxpanel' }, el('input', { type: 'checkbox', ...(C.moveset ? { checked: '' } : {}), onchange: e => { C.moveset = e.target.checked; dirty = true; renderAll(); } }), ' Pro-wrestling moveset: 30 moves with real body movement (jabs and chops, suplexes, DDT, powerbomb, running clothesline, dropkick, ground drops, top-rope splash, finishers). A/B pick the move from the situation: running, behind, opponent down, low health, ropes.'));
    if (C.moveset) box.append(el('div', { class: 'row wrap' }, ...C.fighters.map((f, i) => el('label', {}, (f.name || 'Fighter ' + (i + 1)) + ' finisher ', el('select', { onchange: e => { f.finisher = e.target.value; dirty = true; } }, ...NRWrestling.MOVES.filter(m => m.type === 'finisher').map(m => { const o = el('option', { value: m.id }, m.name); if (f.finisher === m.id) o.selected = true; return o; }))))));
    box.append(packPicker('fighting'));
    wrestlePanel(box);
    wrestle64Panel(box);
    box.append(el('p', { class: 'hint' }, 'Below: the simple 2D fighter (used for the PC page and the small 2D fighting ROM).'));
    C.fighters.forEach((f, i) => box.append(el('div', { class: 'gfxpanel' }, el('b', {}, i ? 'Fighter 2 (computer or player 2)' : 'Fighter 1 (you)'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Name ', el('input', { value: f.name, style: 'width:110px', onchange: e => { f.name = e.target.value; dirty = true; } })),
            el('label', {}, 'Sprite ', el('select', { onchange: e => { f.sprite = e.target.value; dirty = true; } }, ...keys.map(k => { const o = el('option', { value: k }, k); if (k === f.sprite) o.selected = true; return o; }))),
            ...[['hp', 'Health', 40, 300], ['power', 'Power', 0.5, 2], ['speed', 'Speed', 0.5, 1.6]].map(([k, l, mn, mx]) => el('label', {}, l + ' ', el('input', { type: 'number', step: k === 'hp' ? 10 : 0.1, min: mn, max: mx, value: f[k], style: 'width:64px', onchange: e => { f[k] = Math.max(mn, Math.min(mx, +e.target.value)); dirty = true; } })))))));
    box.append(el('div', { class: 'row' }, el('button', { class: 'go', onclick: playFight }, '▶ Play a match'), el('button', { class: 'go', title: 'Real Nintendo DS ROM: plays in DraStic on the RG DS Plus', onclick: exportFightRom }, '⬇ Export simple 2D fighter DS ROM'), el('button', { class: 'alt', title: 'One HTML file: double-click to play with keyboard or Xbox controller', onclick: async () => { await download('match.html', NRPc.fightHTML(P, { images: Object.fromEntries(Object.entries(P.sprites).map(([k, v]) => [k, libUrl(v.image)])) }), 'text/html'); notify('Saved match.html: open it in Edge or Chrome, controller works.'); } }, '💾 Export playable match'), el('button', { class: 'alt', onclick: () => { C.fighters.push({ name: 'Fighter ' + (C.fighters.length + 1), sprite: keys[0], hp: 100, power: 1, speed: 1, color: '#88c' }); dirty = true; renderAll(); } }, '+ Fighter (roster)')));
    main.append(box);
}
async function playFight() {
    const C = fightCfg(), cv = el('canvas', { width: 384, height: 216, class: 'pix play' }), imgs = {}, k = {}, k2 = {};
    cv.style.cssText = 'width:768px;height:432px;image-rendering:pixelated';
    for (const [n, s] of Object.entries(P.sprites)) imgs[n] = await loadImage(s.image);
    const kd = e => { k[e.key] = true; if (e.key === 'Escape') close(); if (e.key.startsWith('Arrow')) e.preventDefault(); }, ku = e => { k[e.key] = false; };
    addEventListener('keydown', kd); addEventListener('keyup', ku);
    const padPoll = setInterval(() => { const p = (navigator.getGamepads && [...navigator.getGamepads()].find(x => x && x.connected)); if (!p) return; const b = i => !!(p.buttons[i] && p.buttons[i].pressed); k.ArrowLeft = k.ArrowLeft || p.axes[0] < -0.45 || b(14); k.ArrowRight = k.ArrowRight || p.axes[0] > 0.45 || b(15); k.z = k.z || b(0); k.x = k.x || b(2); k.c = k.c || b(1); k.v = k.v || b(3); }, 16);
    const game = NRFight.play(cv, { title: C.title, ring: C.ring || NRFight.DEFAULT.ring, moveset: C.moveset, fighters: C.fighters.slice(0, 2) }, { keys: k, keys2: null, images: imgs, sprites: P.sprites, sound: () => {} });
    window.__fight = game; const close = () => { game.stop(); clearInterval(padPoll); removeEventListener('keydown', kd); removeEventListener('keyup', ku); m.remove(); };
    const m = modal('🤼 ' + C.title, el('div', {}, cv, el('p', { class: 'hint' }, 'Arrows move · Z strike · X grab/throw · C block · V taunt · A+B finisher · Esc closes')), [['Close', () => { close(); return false; }, 'alt']]);
}

async function exportFightRom() {
    try { const C = fightCfg(), imgs = new Map(); for (const f of C.fighters.slice(0, 2)) { const sp = P.sprites[f.sprite]; if (sp && !imgs.has(sp.image)) imgs.set(sp.image, await imageData(sp.image)); }
        const res = NRKit.buildDSFight(P, { img: r => imgs.get(r) }), out = NRKit.patchROM(await gunzipB64(ROMS.ds_fight), res.block), nm = (C.title || 'fight').replace(/\W+/g, '_');
        await download(nm + '.nds', await withBanner(out.rom), 'application/octet-stream'); notify('Saved ' + nm + '.nds: copy to RG DS Plus roms/NDS, open in DraStic. D-pad moves, A strike, B grab/throw, Y block, X taunt.' + (res.warnings.length ? ' ' + res.warnings.join(' ') : '')); }
    catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}
