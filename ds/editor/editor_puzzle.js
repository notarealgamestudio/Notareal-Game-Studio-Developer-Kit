/* ------------------------------------------------------------------ Puzzle tab: the match-3 game.
   The bracelet-arranging board that used to sit next to it was a copy-the-pattern toy rather than an editable game, so
   it was removed from the devkit. Bracelets are made and edited on the Bracelet shop tab, which writes a real DS ROM. */
function puzzleCfg() {
    if (!P.puzzle || typeof P.puzzle !== 'object') P.puzzle = {};
    if (!P.puzzle.match3) P.puzzle.match3 = Object.assign({}, NRPuzzle.MATCH3, { palette: NRPuzzle.GEMS.slice() });
    P.puzzle.mode = 'match3';
    return P.puzzle;
}
function puzzleSet(c) { return c.match3; }
function puzzleTab(main) {
    const C = puzzleCfg(), S = puzzleSet(C), box = el('div', { class: 'pane' });
    const num = (lbl, k, mn, mx) => el('label', {}, lbl + ' ', el('input', { type: 'number', min: mn, max: mx, value: S[k], style: 'width:60px', onchange: e => { S[k] = Math.max(mn, Math.min(mx, +e.target.value || mn)); dirty = true; } }));
    box.append(el('h2', {}, 'Puzzle game'), el('p', { class: 'hint' }, 'The match-3 game: board size, gem colours, how many moves the player gets and the score that wins. Z picks a gem, arrows move to a neighbour, Z again to swap. Every number here is written into the DS ROM and the playable PC page.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Title ', el('input', { value: S.title, onchange: e => { S.title = e.target.value; dirty = true; } }))));
    box.append(packPicker('puzzle'));
    box.append(el('div', { class: 'row wrap' }, num('Width', 'w', 5, 10), num('Height', 'h', 5, 10), num('Gem colours', 'colors', 3, 6), num('Moves', 'moves', 5, 80), num('Score goal', 'goal', 100, 20000)));
    box.append(el('h3', {}, 'Gem colours'), el('div', { class: 'row wrap' }, ...S.palette.map((c, i) => el('input', { type: 'color', value: c, onchange: e => { S.palette[i] = e.target.value; dirty = true; } }))));
    box.append(el('div', { class: 'row' }, el('button', { class: 'go', onclick: playPuzzle }, 'Play'), el('button', { class: 'go', title: 'Real Nintendo DS ROM: plays in DraStic on the RG DS Plus', onclick: exportPuzzleRom }, 'Export DS ROM'), el('button', { class: 'alt', onclick: async () => { await download('puzzle.html', NRPc.puzzleHTML(P), 'text/html'); notify('Saved puzzle.html: open in Edge or Chrome, controller works.'); } }, 'Export playable puzzle')));
    box.append(el('p', { class: 'hint' }, 'The bracelet-matching board was removed: it was a toy (copy the pattern shown), not a game you could design. The bracelet SHOP - beads, customers, chapters, endings and its DS ROM - is on the Bracelet tab.'));
    main.append(box);
}
async function playPuzzle() {
    const C = puzzleCfg(), S = puzzleSet(C), cv = el('canvas', { width: 384, height: 216, class: 'pix play' }), k = {};
    cv.style.cssText = 'width:768px;height:432px;image-rendering:pixelated';
    let close = () => { };
    const kd = e => { k[e.key] = true; if (e.key === 'Escape') close(); if (e.key.startsWith('Arrow')) e.preventDefault(); }, ku = e => { k[e.key] = false; };
    addEventListener('keydown', kd); addEventListener('keyup', ku);
    const poll = setInterval(() => { const p = (navigator.getGamepads && [...navigator.getGamepads()].find(x => x && x.connected)); if (!p) return; const b = i => !!(p.buttons[i] && p.buttons[i].pressed); k.ArrowLeft = k.ArrowLeft || p.axes[0] < -0.45 || b(14); k.ArrowRight = k.ArrowRight || p.axes[0] > 0.45 || b(15); k.ArrowUp = k.ArrowUp || p.axes[1] < -0.45 || b(12); k.ArrowDown = k.ArrowDown || p.axes[1] > 0.45 || b(13); k.z = k.z || b(0); k.x = k.x || b(1); }, 16);
    const game = NRPuzzle.play(cv, 'match3', S, { keys: k, seed: Date.now() & 0xffff }); window.__puzzle = game;
    close = () => { game.stop(); clearInterval(poll); removeEventListener('keydown', kd); removeEventListener('keyup', ku); m.remove(); };
    const m = modal('Puzzle: ' + S.title, el('div', {}, cv, el('p', { class: 'hint' }, 'Arrows move, Z select/swap, X cancel, Esc closes')), [['Close', () => { close(); return false; }, 'alt']]);
}
async function exportPuzzleRom() {
    try { const res = NRKit.buildDSPuzzle(P), tpl = await gunzipB64(ROMS.ds_puzzle), out = NRKit.patchROM(tpl, res.block); const nm = ((puzzleSet(puzzleCfg()).title) || 'puzzle').replace(/\W+/g, '_');
        await download(nm + '.nds', await withBanner(out.rom), 'application/octet-stream'); notify('Saved ' + nm + '.nds: copy to your RG DS Plus (roms/NDS) and open in DraStic. It opens on the NOTAREAL logo.'); }
    catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}
