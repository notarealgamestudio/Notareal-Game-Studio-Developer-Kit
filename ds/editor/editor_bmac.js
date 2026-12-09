/* ------------------------------------------------------------------ Bmac Goes to War (N64) tab: guns, enemy kinds, mission enemy counts and the ROM */
function bmacCfg() {
    if (!P.bmac || !Array.isArray(P.bmac.weapons) || !Array.isArray(P.bmac.etypes) || !Array.isArray(P.bmac.missions)) P.bmac = JSON.parse(JSON.stringify(NRBmac.DEFAULTS));
    return P.bmac;
}
function bmacTab(main) {
    const B = NRBmac, D = bmacCfg(), box = el('div', { class: 'pane' });
    const touch = () => { dirty = true; };
    const grid = (title, hint, rows, lim, flags, named) => {
        const t = el('table', { class: 'grid' }), fields = Object.keys(lim);
        t.append(el('tr', {}, el('th', {}, named ? 'name' : ''), ...fields.map(f => el('th', {}, f)), ...flags.map(f => el('th', {}, f))));
        rows.forEach(r => t.append(el('tr', {}, el('td', {}, r.name || ''),
            ...fields.map(f => el('td', {}, el('input', { type: 'number', step: 'any', min: lim[f][0], max: lim[f][1], value: r[f], style: 'width:64px', onchange: e => { const v = Number(e.target.value); r[f] = Math.min(lim[f][1], Math.max(lim[f][0], isFinite(v) ? v : lim[f][0])); e.target.value = r[f]; touch(); } }))),
            ...flags.map(f => el('td', {}, el('input', { type: 'checkbox', checked: !!r[f], onchange: e => { r[f] = e.target.checked ? 1 : 0; touch(); } }))))));
        return el('div', { class: 'gfxpanel', style: 'margin:10px 0;overflow:auto' }, el('h3', {}, title), el('p', { class: 'hint' }, hint), t);
    };
    box.append(el('h2', {}, 'Bmac Goes to War (N64)'),
        el('p', { class: 'hint' }, 'The N64 shooter. Guns, enemy kinds and how many of each a mission spawns are packed into the game and the export patches them into the studio\'s Bmac ROM. Anything out of range is clamped, exactly as the game does when it starts.'),
        el('div', { class: 'row wrap' }, el('button', { onclick: () => { P.bmac = JSON.parse(JSON.stringify(B.DEFAULTS)); touch(); renderAll(); } }, 'Reset to the built-in values'),
            el('button', { class: 'go', onclick: exportBmac64Rom }, '⬇ Export Nintendo 64 Bmac ROM (.z64)')),
        grid('Weapons', 'dmg per shot, rate (frames between shots), magazine, reserve, spread, pellets, range, reload, burst, splash damage and radius.', D.weapons, B.LIMITS.weapon, [], true),
        grid('Enemy kinds', 'hp, speed, range, fire rate, damage, pellets, accuracy, size, shield and block.', D.etypes, B.LIMITS.etype, ['panic', 'melee'], true),
        grid('Missions', 'how many of each enemy a mission spawns.', D.missions, B.LIMITS.mission, [], false));
    main.append(box);
}
async function exportBmac64Rom() {
    try {
        bmacCfg();
        const res = NRBmac.build(P), out = NRKit.patchROM(await gunzipB64(ROMS.n64_bmac64), res.block), vchk = NRVerify.rom(out.rom, { file: 'bmac64.z64' });
        const nm = ((P.meta && P.meta.title) || 'bmac64').replace(/\W+/g, '_');
        await download(nm + '.z64', out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.z64 (' + Math.round((res.stats.bytes || 0) / 1024 * 10) / 10 + ' KB of your data). ' + NRVerify.brief(vchk) + (vchk.ok ? '' : ' ' + vchk.errors.join(' ')));
    } catch (e) { notify('Could not build the Bmac ROM: ' + e.message); }
}
