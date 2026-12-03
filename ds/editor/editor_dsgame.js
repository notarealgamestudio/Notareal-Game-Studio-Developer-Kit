/* ------------------------------------------------------------------ DS game settings tab: one form, driven by kit/nrdsgames.js, for Wreck Road, Sandlot Sluggers, Street Hoops, Odd Jobs, Corridor Patrol, Block Avenue and Tiny Town */
function dsgameCfg() { if (!P.dsgame || !NRDsGames.GAMES[P.dsgame.game]) P.dsgame = NRDsGames.start('kart', (P.meta && P.meta.title) || ''); P.dsgame.v = NRDsGames.fix(P.dsgame.game, P.dsgame.v); return P.dsgame; }
const dsgHex = v => '#' + [v & 31, (v >> 5) & 31, (v >> 10) & 31].map(c => Math.round(c * 255 / 31).toString(16).padStart(2, '0')).join('');
const dsgPack = hex => { const n = parseInt(String(hex).slice(1), 16); return NRDsGames.rgb((n >> 16 & 255) >> 3, (n >> 8 & 255) >> 3, (n & 255) >> 3); };
function dsgameTab(main) {
    const Dg = NRDsGames, cur = dsgameCfg(), g = Dg.GAMES[cur.game], v = cur.v, box = el('div', { class: 'pane' }), touch = () => { dirty = true; };
    box.append(el('h2', {}, '🎮 ' + g.name), el('p', { class: 'hint' }, g.blurb + ' Everything below is packed into the game; the export patches it into the studio\'s Nintendo DS ROM for this game, so the result plays as the game you set up.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Game ', el('select', { onchange: e => { const id = e.target.value; P.dsgame = Dg.start(id, (P.meta && P.meta.title) || ''); touch(); renderAll(); } }, ...Dg.IDS.map(id => { const o = el('option', { value: id }, Dg.GAMES[id].name); if (id === cur.game) o.selected = true; return o; }))),
            el('button', { class: 'go', onclick: exportDsGameRom }, '⬇ Export Nintendo DS ROM (.nds)'), el('button', { class: 'alt mini', onclick: () => { P.dsgame = Dg.start(cur.game); touch(); renderAll(); } }, 'Reset to the built-in game')));
    const panel = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }); box.append(panel);
    g.fields.forEach(f => {
        let inp;
        if (f.type === 'str') inp = el('input', { value: v[f.key], maxlength: f.len, style: 'width:' + Math.min(260, 40 + f.len * 9) + 'px', oninput: e => { v[f.key] = e.target.value.toUpperCase().slice(0, f.len); touch(); } });
        else if (f.type === 'col') inp = el('input', { type: 'color', value: dsgHex(v[f.key]), onchange: e => { v[f.key] = dsgPack(e.target.value); touch(); } });
        else inp = el('input', { type: 'number', min: f.lo, max: f.hi, step: f.div ? 1 / f.div : f.mul || 1, value: v[f.key], style: 'width:90px', onchange: e => { v[f.key] = +e.target.value; P.dsgame.v = Dg.fix(cur.game, v); touch(); renderAll(); } });
        panel.append(el('div', { class: 'row wrap' }, el('label', { style: 'min-width:240px;display:inline-block' }, f.label + ' '), inp, f.type === 'u8' || f.type === 'u16' ? el('small', { style: 'opacity:.6;margin-left:8px' }, f.lo + ' to ' + f.hi) : ''));
    });
    main.append(box);
}
async function exportDsGameRom() {
    try {
        const cur = dsgameCfg(), g = NRDsGames.GAMES[cur.game], res = NRDsGames.build(P), out = NRKit.patchROM(await gunzipB64(ROMS[g.rom]), res.block), vchk = NRVerify.rom(out.rom, { file: cur.game + '.nds' });
        const nm = ((P.meta && P.meta.title) || cur.v.title || g.name).replace(/\W+/g, '_');
        await download(nm + '.nds', out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.nds (' + g.name + ', ' + res.bytes + ' bytes of your settings). ' + NRVerify.brief(vchk) + (vchk.ok ? '' : ' ' + vchk.errors.join(' ')) + ' Open it in DeSmuME, melonDS or on a DS flash cart.');
    } catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}
