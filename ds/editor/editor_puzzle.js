/* ------------------------------------------------------------------ Puzzle tab: match-3 and Money Stackaz.
   Money Stackaz is the studio's falling-block staple: the same NRArcade falling engine, with its own
   name, bank colours and an editable set of 4x4 pieces. It can be previewed on the NES, SNES, GBA and
   DS console bench at each machine's real screen size, and exported as a real DS ROM or PC page. */
function puzzleCfg() {
    if (!P.puzzle || typeof P.puzzle !== 'object') P.puzzle = {};
    if (!P.puzzle.match3) P.puzzle.match3 = Object.assign({}, NRPuzzle.MATCH3, { palette: NRPuzzle.GEMS.slice() });
    P.puzzle.mode = 'match3';
    return P.puzzle;
}
function puzzleSet(c) { return c.match3; }

function puzzleStaple() {
    if (P.pzStaple === 'money' || P.pzStaple === 'match3') return P.pzStaple;
    return P.arcade && (P.arcade.mode === 'money' || P.arcade.mode === 'falling') ? 'money' : 'match3';
}
function moneyCfg() {
    if (!P.money || typeof P.money !== 'object') P.money = {};
    const M = P.money, D = NRArcade.DEFAULTS.money || NRArcade.DEFAULTS.falling;
    ['w', 'h', 'startSpeed', 'goalLines'].forEach(k => { if (M[k] == null) M[k] = D[k]; });
    if (!M.color) M.color = '#ffd24a';
    if (!M.color2) M.color2 = '#e84a9a';
    if (!M.design || !Array.isArray(M.design.pieces) || !M.design.pieces.length) M.design = NRArcade.FALLING_DESIGN();
    M.title = 'Money Stackaz';
    /* if Money Stackaz is already this project's arcade game, the Puzzle tab edits the same object it plays */
    if (P.arcade && P.arcade.mode === 'money') P.arcade.cfg = M;
    return M;
}
function moneyProject(con) {
    const M = moneyCfg();
    const Q = Object.assign({}, P, {
        meta: Object.assign({}, (P && P.meta) || {}, { title: 'Money Stackaz', tagline: 'A falling-block puzzle for every console.' }),
        genre: 'puzzle_falling', console: con || 'pc',
        banner: Object.assign({}, (P && P.banner) || {}, { title: 'Money Stackaz' }),
        arcade: { mode: 'money', cfg: M }
    });
    /* the current project may have a shooter or platformer menu; Money Stackaz uses its own family menu */
    delete Q.menu;
    return Q;
}
function stapleConsole(con, project) {
    if (typeof EMU === 'undefined') return notify('The console bench is not loaded in this build.');
    EMU.project = project && project !== P ? project : null;
    EMU.con = con;
    EMU.bench = null;
    EMU.frames = 0;
    tab = 'emu';
    renderAll();
}
function stapleConsoles(project) {
    const cs = [['nes', 'NES'], ['snes', 'SNES'], ['gba', 'GBA'], ['ds', 'DS']];
    return el('div', { class: 'row wrap' }, ...cs.map(([id, name]) => el('button', {
        class: 'alt mini',
        title: 'Open the ' + name + ' console bench at its real screen size',
        onclick: () => stapleConsole(id, project)
    }, 'Play on ' + name)));
}

function moneyDesignBox(box, M) {
    const D = M.design;
    if (M.sel == null || M.sel >= D.pieces.length) M.sel = 0;
    const pc = D.pieces[M.sel];
    const num = (lbl, k, mn, mx, st) => el('label', {}, lbl + ' ', el('input', {
        type: 'number', min: mn, max: mx, step: st || 1, value: M[k] == null ? '' : M[k], style: 'width:64px',
        onchange: e => { M[k] = Math.max(mn, Math.min(mx, +e.target.value || mn)); dirty = true; }
    }));
    box.append(el('h3', {}, '🧩 Money Stackaz board and pieces'));
    box.append(el('div', { class: 'row wrap' },
        num('Well width', 'w', 6, 14), num('Well height', 'h', 10, 22), num('Start speed', 'startSpeed', 6, 60),
        num('Lines to win', 'goalLines', 1, 99), el('label', {}, 'Gold ', el('input', { type: 'color', value: M.color, onchange: e => { M.color = e.target.value; dirty = true; } })),
        el('label', {}, 'Accent ', el('input', { type: 'color', value: M.color2, onchange: e => { M.color2 = e.target.value; dirty = true; } }))));
    box.append(el('div', { class: 'row wrap' },
        el('label', {}, 'Speeds up per line ', el('input', { type: 'number', min: 0, max: 6, step: .1, value: D.speedUp == null ? 1.2 : D.speedUp, style: 'width:64px', onchange: e => { D.speedUp = Math.max(0, Math.min(6, +e.target.value || 0)); dirty = true; } })),
        el('label', {}, 'Fastest (frames) ', el('input', { type: 'number', min: 2, max: 40, value: D.fastest || 5, style: 'width:64px', onchange: e => { D.fastest = Math.max(2, Math.min(40, +e.target.value || 5)); dirty = true; } })),
        el('button', { class: 'alt', onclick: () => { M.design = NRArcade.FALLING_DESIGN(); M.sel = 0; dirty = true; renderAll(); } }, 'Reset to the classic 7 pieces')));
    const list = el('div', { class: 'row wrap' });
    D.pieces.forEach((p, i) => {
        const t = el('canvas', { width: 36, height: 36, title: p.name || ('Piece ' + (i + 1)), style: 'border:2px solid ' + (i === M.sel ? '#fff' : '#444') + ';cursor:pointer;background:#111', onclick: () => { M.sel = i; renderAll(); } }), g = t.getContext('2d');
        g.fillStyle = p.color || '#fff';
        for (let k = 0; k < 16; k++) if ((p.cells || '')[k] === '1') g.fillRect((k % 4) * 9, Math.floor(k / 4) * 9, 8, 8);
        list.append(t);
    });
    box.append(el('h4', {}, 'Your block pieces (' + D.pieces.length + ' of 12)'), list);
    if (pc) {
        const grid = el('div', { style: 'display:grid;grid-template-columns:repeat(4,40px);gap:3px;margin:8px 0' });
        for (let k = 0; k < 16; k++) grid.append(el('div', {
            style: 'width:40px;height:40px;cursor:pointer;border:1px solid #555;background:' + ((pc.cells || '')[k] === '1' ? pc.color : '#1a1a2a'),
            onclick: () => { pc.cells = pc.cells.slice(0, k) + (pc.cells[k] === '1' ? '0' : '1') + pc.cells.slice(k + 1); dirty = true; renderAll(); }
        }));
        box.append(el('div', { class: 'row wrap' },
            el('label', {}, 'Piece name ', el('input', { value: pc.name || '', style: 'width:110px', onchange: e => { pc.name = e.target.value.slice(0, 12); dirty = true; } })),
            el('label', {}, 'Colour ', el('input', { type: 'color', value: pc.color || '#ffffff', onchange: e => { pc.color = e.target.value; dirty = true; } })),
            D.pieces.length < 12 ? el('button', { class: 'alt', onclick: () => { D.pieces.push({ name: 'Piece ' + (D.pieces.length + 1), cells: '0000011001100000', color: '#ffffff' }); M.sel = D.pieces.length - 1; dirty = true; renderAll(); } }, 'Add piece') : '',
            D.pieces.length > 1 ? el('button', { class: 'alt', onclick: () => { D.pieces.splice(M.sel, 1); M.sel = 0; dirty = true; renderAll(); } }, 'Remove this piece') : ''),
            grid, el('p', { class: 'hint' }, 'Click squares on the 4x4 grid to draw this piece. Every piece turns in four directions; the game picks them at random.'));
    }
}

function moneyTab(box) {
    const M = moneyCfg();
    box.append(el('h2', {}, '💰 Money Stackaz'), el('p', { class: 'hint' }, 'The falling-block staple. The start screen title menu reads Money Stackaz, and every number, colour and block here is written into the DS ROM and the playable PC page.'));
    box.append(el('div', { class: 'row wrap' }, el('label', {}, 'Title ', el('strong', {}, 'Money Stackaz')), el('span', { class: 'hint' }, 'The staple title is fixed so the start menu reads Money Stackaz.')));
    moneyDesignBox(box, M);
    box.append(el('div', { class: 'row wrap' },
        el('button', { class: 'go', onclick: playMoney }, 'Play Money Stackaz'),
        el('button', { class: 'go', title: 'Real Nintendo DS ROM: plays in DraStic on the RG DS Plus', onclick: exportMoneyRom }, 'Export DS ROM'),
        el('button', { class: 'alt', onclick: exportMoneyPc }, 'Export playable PC page')));
    box.append(el('h3', {}, 'Play it on a console'), stapleConsoles(moneyProject()));
    box.append(el('p', { class: 'hint' }, 'DS gets a real .nds ROM. The NES, SNES and GBA buttons open the console bench at those machines\' real screen sizes and play the same falling-block board with that console\'s pad; there is no native NES / SNES / GBA cartridge build for this engine yet, so none is claimed.'));
    box.append(el('p', { class: 'hint' }, 'Money Stackaz is also available as a template from the Templates tab, so any project can start with it.'));
}

function puzzleTab(main) {
    const mode = puzzleStaple(), box = el('div', { class: 'pane' });
    const pick = (v, label) => { const o = el('option', { value: v }, label); if (v === mode) o.selected = true; return o; };
    box.append(el('h2', {}, 'Puzzle game'), el('p', { class: 'hint' }, 'Pick the puzzle the studio plays, edits and exports. Match-3 and Money Stackaz are both real playable engines, not settings pages.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Puzzle type ', el('select', {
            onchange: e => { P.pzStaple = e.target.value; dirty = true; renderAll(); }
        }, pick('match3', 'Match-3'), pick('money', 'Money Stackaz (falling blocks)')))));
    if (mode === 'money') { moneyTab(box); main.append(box); return; }

    const C = puzzleCfg(), S = puzzleSet(C);
    const num = (lbl, k, mn, mx) => el('label', {}, lbl + ' ', el('input', { type: 'number', min: mn, max: mx, value: S[k], style: 'width:60px', onchange: e => { S[k] = Math.max(mn, Math.min(mx, +e.target.value || mn)); dirty = true; } }));
    box.append(el('p', { class: 'hint' }, 'The match-3 game: board size, gem colours, how many moves the player gets and the score that wins. Z picks a gem, arrows move to a neighbour, Z again to swap. Every number here is written into the DS ROM and the playable PC page.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Title ', el('input', { value: S.title, onchange: e => { S.title = e.target.value; dirty = true; } }))));
    box.append(packPicker('puzzle'));
    box.append(el('div', { class: 'row wrap' }, num('Width', 'w', 5, 10), num('Height', 'h', 5, 10), num('Gem colours', 'colors', 3, 6), num('Moves', 'moves', 5, 80), num('Score goal', 'goal', 100, 20000)));
    box.append(el('h3', {}, 'Gem colours'), el('div', { class: 'row wrap' }, ...S.palette.map((c, i) => el('input', { type: 'color', value: c, onchange: e => { S.palette[i] = e.target.value; dirty = true; } }))));
    box.append(el('div', { class: 'row' }, el('button', { class: 'go', onclick: playPuzzle }, 'Play'), el('button', { class: 'go', title: 'Real Nintendo DS ROM: plays in DraStic on the RG DS Plus', onclick: exportPuzzleRom }, 'Export DS ROM'), el('button', { class: 'alt', onclick: async () => { await download('puzzle.html', NRPc.puzzleHTML(P), 'text/html'); notify('Saved puzzle.html: open in Edge or Chrome, controller works.'); } }, 'Export playable puzzle')));
    box.append(el('p', { class: 'hint' }, 'The bracelet-matching board was removed: it was a toy (copy the pattern shown), not a game you could design. The bracelet SHOP - beads, customers, chapters, endings and its DS ROM - is on the Bracelet tab.'));
    main.append(box);
}

async function playMoney() {
    if (typeof playArcadeGame !== 'function') return notify('The arcade engine is not loaded. Rebuild the studio page.');
    return playArcadeGame('money', moneyProject());
}
async function exportMoneyRom() {
    try {
        const Q = moneyProject('ds'), res = NRKit.buildDSArcade(Q), tpl = await gunzipB64(ROMS.ds_arcade), out = NRKit.patchROM(tpl, res.block);
        await download('Money_Stackaz.nds', await withBanner(out.rom, Q), 'application/octet-stream');
        notify('Saved Money_Stackaz.nds: copy it to roms/NDS on your RG DS Plus and open it in DraStic.' + (res.warnings && res.warnings.length ? ' Warnings: ' + res.warnings.join(' ') : ''));
    } catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}
async function exportMoneyPc() {
    try {
        const Q = moneyProject(), html = NRPc.arcadeHTML(Q, { sources: effectiveSources(), assets: assetsDataUrls() });
        await download('money_stackaz.html', html, 'text/html');
        notify('Saved money_stackaz.html: double-click it to play offline in Edge or Chrome (Xbox controller works).');
    } catch (e) { notify('Could not export the PC page: ' + e.message); }
}

async function playPuzzle() {
    const C = puzzleCfg(), S = puzzleSet(C);
    if (typeof openGameShell !== 'function' || typeof NRPlayMenu === 'undefined') return notify('The game shell is not loaded. Rebuild the studio page.');
    return openGameShell({
        w: 384, h: 216,
        controls: ['Arrows move', 'Z select / swap', 'X cancel', 'Esc pause'],
        hint: S.title + ' — the same match-3 board the DS ROM plays. Board size, gem colours, moves and score goal are on the Puzzle tab.',
        make: async (cv, keys, choice) => {
            const G = (typeof NRGameMenus !== 'undefined') ? NRGameMenus : null;
            const session = G ? G.session(P, choice || { mode: 'arcade' }) : { kind: 'arcade', stages: 1 };
            const make = stage => {
                const cfg = Object.assign({}, S, G ? G.stageCfg(P, 'puzzle', stage, session) : {});
                const game = NRPuzzle.play(cv, 'match3', cfg, { keys: keys, seed: (Date.now() + stage * 7919) & 0xffff, manual: true });
                window.__puzzleInner = game;
                return { game: game, state: game.state, step: () => game.step(1), draw: () => { }, stop: () => game.stop() };
            };
            if (typeof NRGameRun === 'undefined') { const g = make(1); window.__puzzle = g; return g; }
            const run = NRGameRun.make({
                key: G ? G.scoreKey(P, session.mode) : '', mode: session.kind, stages: session.stages, time: session.time || 0,
                safe: session.safe, make: make,
                step: g => g.step(), draw: () => { },
                over: g => g.state.over ? { win: !!g.state.over.win, text: g.state.over.text } : null,
                score: g => g.state.score
            });
            window.__puzzle = run;
            return run;
        }
    });
}
async function exportPuzzleRom() {
    try { const res = NRKit.buildDSPuzzle(P), tpl = await gunzipB64(ROMS.ds_puzzle), out = NRKit.patchROM(tpl, res.block); const nm = ((puzzleSet(puzzleCfg()).title) || 'puzzle').replace(/\W+/g, '_');
        await download(nm + '.nds', await withBanner(out.rom), 'application/octet-stream'); notify('Saved ' + nm + '.nds: copy to your RG DS Plus (roms/NDS) and open in DraStic. It opens on the NOTAREAL logo.'); }
    catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}
