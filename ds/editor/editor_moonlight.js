/* ------------------------------------------------------------------ Moonlight Holler DS tab: items, crops, prices, day length and the starting bag. Data from kit/nrmoonlight.js. */
function moonCfg() { P.moonlight = NRMoonlight.fix(P.moonlight); return P.moonlight; }
const moonHex = v => '#' + [v & 31, (v >> 5) & 31, (v >> 10) & 31].map(c => Math.round(c * 255 / 31).toString(16).padStart(2, '0')).join('');
const moonPack = hex => { const n = parseInt(String(hex).slice(1), 16); return NRMoonlight.rgb((n >> 16 & 255) >> 3, (n >> 8 & 255) >> 3, (n & 255) >> 3); };
function moonlightTab(main) {
    const M = NRMoonlight, D = moonCfg(), box = el('div', { class: 'pane' }), touch = () => { dirty = true; };
    const num = (label, obj, key, lo, hi, title, w) => el('label', { title: title || '', style: 'margin-right:10px' }, label + ' ', el('input', { type: 'number', min: lo, max: hi, value: obj[key], style: 'width:' + (w || 64) + 'px', onchange: e => { obj[key] = Math.max(lo, Math.min(hi, Math.round(+e.target.value || 0))); touch(); } }));
    const txt = (obj, key, max, w) => el('input', { value: obj[key] || '', maxlength: max, style: 'width:' + (w || 120) + 'px', oninput: e => { obj[key] = e.target.value.toUpperCase().slice(0, max); touch(); } });
    const col = (obj) => el('input', { type: 'color', value: moonHex(obj.col), onchange: e => { obj.col = moonPack(e.target.value); touch(); } });
    box.append(el('h2', {}, 'Moonlight Holler DS'),
        el('p', { class: 'hint' }, 'A Stardew-style farm in a real 3D world: the farm is on the top screen and the bottom screen is the stylus screen (aerial map with pins, bag, chest and shipping bin with drag and drop, and the touch keyboard for naming yourself, the farm and the guinea pigs). Everything below is packed into the game and the export patches it into the studio\'s Nintendo DS Moonlight Holler ROM.'),
        el('div', { class: 'row wrap' }, num('Starting gold', D, 'gold', 0, 65535, 'gold the farmer starts with', 80), num('Frames per game minute', D, 'minutes', 8, 255, '42 = a day lasts about 14 real minutes (60 frames a second); lower is faster', 70),
            num('Bank loan (0 = none)', D, 'debt', 0, 65535, 'gold owed to the bank at the start; paid at the bank post by the road', 80), num('Loan due on day', D, 'deadline', 7, 255, 'miss it: +10% and 14 more days once, then the land is lost', 60),
            el('button', { class: 'go', onclick: exportMoonlightRom }, '⬇ Export Nintendo DS Moonlight Holler ROM (.nds)')));
    const items = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Items (name, shipping price in gold, stack size, colour)'));
    D.items.forEach((it, i) => items.append(el('div', { class: 'row wrap' }, el('b', { style: 'width:22px' }, String(i + 1)), txt(it, 'name', 12, 134), num('Sells for', it, 'sell', 0, 65535), num('Stack', it, 'stack', 1, 99), num('Shop price (0 = not sold)', it, 'buy', 0, 65535), col(it))));
    const crops = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Crops (each seed grows into one of these when watered every day)'));
    D.crops.forEach(c => crops.append(el('div', { class: 'row wrap' }, txt(c, 'name', 9, 110), num('Days to grow', c, 'days', 1, 30), num('Harvest count', c, 'yield', 1, 9), col(c))));
    const start = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Starting bag (8 slots: item number from the list above, 0 = empty, and how many)'));
    D.start.forEach((r, i) => { const o = { id: r[0], n: r[1] }; start.append(el('label', { style: 'margin-right:14px' }, 'Slot ' + (i + 1) + ' ',
        el('input', { type: 'number', min: 0, max: M.NITEMS, value: o.id, style: 'width:50px', onchange: e => { r[0] = Math.max(0, Math.min(M.NITEMS, Math.round(+e.target.value || 0))); if (r[0] && !r[1]) r[1] = 1; touch(); } }), ' × ',
        el('input', { type: 'number', min: 0, max: 99, value: o.n, style: 'width:50px', onchange: e => { r[1] = Math.max(0, Math.min(99, Math.round(+e.target.value || 0))); touch(); } }))); });
    const people = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'People (stand in the hollow; walk up and press A to hear each line in turn; leave the name empty to remove one)'));
    D.npcs.forEach((n, i) => { people.append(el('div', { class: 'row wrap' }, el('b', { style: 'width:22px' }, String(i + 1)), txt(n, 'name', 12, 110), el('label', {}, 'Shirt ', el('input', { type: 'color', value: moonHex(n.shirt), onchange: e => { n.shirt = moonPack(e.target.value); touch(); } })), el('label', {}, ' Pants ', el('input', { type: 'color', value: moonHex(n.pants), onchange: e => { n.pants = moonPack(e.target.value); touch(); } })), num('East/west', n, 'x', -26, 26, 'metres from the middle of the farm', 56), num('North/south', n, 'z', -18, 18, 'metres; the farmer starts at 4', 56)));
        people.append(el('div', { class: 'row wrap', style: 'margin-left:26px' }, ...n.lines.map((ln, k) => el('input', { value: ln, maxlength: 36, placeholder: 'line ' + (k + 1), style: 'width:260px', oninput: e => { n.lines[k] = e.target.value.toUpperCase().slice(0, 36); touch(); } })))); });
    const errands = el('div', { class: 'gfxpanel', style: 'margin:10px 0' }, el('h3', {}, 'Errands (a person asks for items; hand them in by talking to them again for gold. Person 1-4 from the list above, item number from the item list, person 0 = none)'));
    D.quests.forEach((q, i) => { const g = { n: q.giver === 255 ? 0 : q.giver + 1 };
        errands.append(el('div', { class: 'row wrap' }, el('b', { style: 'width:22px' }, String(i + 1)), el('label', {}, 'Asked by person ', el('input', { type: 'number', min: 0, max: 4, value: g.n, style: 'width:50px', onchange: e => { q.giver = Math.max(0, Math.min(4, Math.round(+e.target.value || 0))) - 1; if (q.giver < 0) q.giver = 255; touch(); } })), num('Item', q, 'item', 0, M.NITEMS, 'item number; 0 = no errand', 56), num('How many', q, 'count', 0, 99, '', 56), num('Reward gold', q, 'reward', 0, 65535, '', 80)),
            el('div', { class: 'row wrap', style: 'margin-left:26px' }, el('input', { value: q.ask, maxlength: 36, placeholder: 'asking line', style: 'width:260px', oninput: e => { q.ask = e.target.value.toUpperCase().slice(0, 36); touch(); } }), el('input', { value: q.thanks, maxlength: 36, placeholder: 'thank-you line', style: 'width:260px', oninput: e => { q.thanks = e.target.value.toUpperCase().slice(0, 36); touch(); } }))); });
    box.append(items, crops, start, people, errands, el('p', { class: 'hint' }, 'World layout, music, minigames and the story are the next milestones of this engine; today the farm layout, guinea pigs and controls are the engine\'s own.'));
    main.append(box);
}
async function exportMoonlightRom() {
    try {
        moonCfg(); const res = NRMoonlight.build(P), out = NRKit.patchROM(await gunzipB64(ROMS.ds_moonlight), res.block), vchk = NRVerify.rom(out.rom, { file: 'moonlight.nds' });
        const nm = ((P.meta && P.meta.title) || P.moonlight.title || 'moonlight').replace(/\W+/g, '_');
        await download(nm + '.nds', out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.nds (' + res.stats.items + ' items, 3 crops). ' + NRVerify.brief(vchk) + (vchk.ok ? '' : ' ' + vchk.errors.join(' ')) + ' Open it in DeSmuME, melonDS or on a DS flash cart.');
    } catch (e) { notify('Could not build the Moonlight Holler DS ROM: ' + e.message); }
}
