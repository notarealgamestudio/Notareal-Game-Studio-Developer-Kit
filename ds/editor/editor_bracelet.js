/* ------------------------------------------------------------------ Bracelets: the Friendship Bracelets DS ROM (bead shop sim).
   Everything the game is made of is editable here: beads (name, colour, kind, price, style tags), the 12-bead patterns,
   the customers (favourite styles, colour, budget), the chapters with their earning goals, and the endings.
   The data lives in P.bracelet.data (kit/nrbracelet.js) and goes straight into the ROM's BRDT section. */
function braceProj() { if (!P.bracelet) P.bracelet = { cfg: { title: 'Friendship Bracelets', seed: 7, startMoney: 60, days: 28 } }; return P.bracelet.cfg; }
function braceData() { if (!P.bracelet.data) P.bracelet.data = NRBracelet.seed(P); return P.bracelet.data; }
const hexRgb = h => [parseInt(h.slice(1, 3), 16) || 0, parseInt(h.slice(3, 5), 16) || 0, parseInt(h.slice(5, 7), 16) || 0];
const rgbHex = c => '#' + (c || [0, 0, 0]).map(v => Math.max(0, Math.min(255, v | 0)).toString(16).padStart(2, '0')).join('');
function braceletTab(main) {
    const C = braceProj(), D = braceData(), box = el('div', { class: 'pane' }), LD = NRLifeData, STY = LD.STYLES;
    const num = (label, key, mn, mx) => el('label', {}, label + ' ', el('input', { type: 'number', min: mn, max: mx, value: C[key], style: 'width:70px', onchange: e => { C[key] = Math.max(mn, Math.min(mx, +e.target.value || mn)); dirty = true; renderAll(); } }));
    let r; try { r = NRBracelet.build(P); } catch (e) { r = { stats: { beads: 0, patterns: 0, customers: 0, bytes: 0 }, warnings: [e.message] }; }
    box.append(el('h2', {}, '📿 Friendship Bracelets'),
        el('p', { class: 'hint' }, 'The whole jewelry game is yours to edit: every bead and charm with its colour, price and style tags; the 12-bead patterns; the customers who walk in with a favourite style, colour and budget; the chapters with their earning goals; and the endings. Changes go straight into the DS ROM.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Title ', el('input', { value: C.title || '', maxlength: 31, onchange: e => { C.title = e.target.value.slice(0, 31); dirty = true; } })), num('Seed', 'seed', 1, 9999), num('Start $', 'startMoney', 0, 999), num('Days', 'days', 7, 99)),
        /* season presets straight from the Recipes tab (kit/nrrecipes.js), with where the numbers came from */
        el('div', { class: 'row wrap' }, el('b', {}, 'Presets:'), ...NRRecipes.ingredients().filter(i => i.target === 'bracelet').map(i => el('button', {
            class: 'mini alt', title: i.name + ' — ' + i.what + ' (from ' + i.origin + ')',
            onclick: () => { Object.assign(C, i.set); dirty = true; renderAll(); notify('Preset: ' + i.name + ' — from ' + i.origin); }
        }, i.name.replace(/^Bracelet shop: /, '')))),
        el('p', { class: 'hint' }, 'Presets are Research Lab recipes: starting money and season length tuned to cozy shop-life shop pacing.'),
        el('div', { class: 'row wrap' },
            el('button', { onclick: () => { if (!confirm('Rebuild the bench data from Friendship Town? Parts, customers and story follow the town; bead edits made here are replaced.')) return; P.bracelet.data = NRBracelet.seed(P); dirty = true; renderAll(); } }, '↻ Rebuild from Friendship Town (replaces bead edits)'),
            el('button', { class: 'alt', onclick: () => download('bracelets_data.json', JSON.stringify(D, null, 1), 'application/json') }, '⬇ Export data'),
            el('button', { class: 'alt', onclick: async () => { const f = await pickFile('.json'); if (!f) return; try { const j = JSON.parse(await f.text()); if (!Array.isArray(j.beads) || !Array.isArray(j.customers)) throw new Error('not bracelet data'); P.bracelet.data = j; dirty = true; renderAll(); } catch (e) { notify('Could not read that file: ' + e.message); } } }, '⬆ Import data')),
        el('p', {}, `${r.stats.beads} beads, ${r.stats.patterns} patterns, ${r.stats.customers} customers, ${(D.chapters || []).length} chapters, ${(D.endings || []).length} endings - ${r.stats.bytes} bytes of game data.`),
        ...(r.warnings || []).map(w => el('p', { class: 'hint' }, '⚠️ ' + w)));

    /* ---- beads */
    const beadBox = el('div', {});
    const drawBeads = () => {
        beadBox.innerHTML = '';
        const wrap = el('div', {});
        D.beads.forEach((b, i) => {
            b.rgb = b.rgb || [200, 200, 200];
            wrap.append(el('div', { class: 'row wrap', style: 'margin:2px 0;align-items:center' },
                el('input', { value: b.n, maxlength: 13, style: 'width:150px', title: 'Name the DS font can draw (A-Z 0-9)', onchange: e => { b.n = e.target.value; dirty = true; } }),
                el('input', { type: 'color', value: rgbHex(b.rgb), style: 'width:36px;height:24px;padding:0', onchange: e => { b.rgb = hexRgb(e.target.value); dirty = true; drawBeads(); } }),
                el('select', { onchange: e => { b.kind = e.target.value; dirty = true; } }, ...NRBracelet.KINDS.map(k => { const o = el('option', { value: k }, k); if (b.kind === k) o.selected = true; return o; })),
                el('label', {}, '$ ', el('input', { type: 'number', min: 0.03, max: 2.55, step: 0.01, value: b.v, style: 'width:62px', onchange: e => { b.v = Math.max(0.03, Math.min(2.55, +e.target.value || 0.03)); dirty = true; } })),
                el('select', { onchange: e => { if (!e.target.value) return; b.st = b.st || []; if (!b.st.includes(e.target.value)) b.st.push(e.target.value); dirty = true; drawBeads(); } },
                    el('option', { value: '' }, '+ style…'), ...STY.map(s => el('option', { value: s }, s))),
                ...(b.st || []).map(s => el('button', { class: 'mini alt', title: 'Remove style', onclick: () => { b.st = b.st.filter(x => x !== s); dirty = true; drawBeads(); } }, s + ' ✕')),
                b.kind === 'letter' ? el('input', { value: b.letter || '', maxlength: 1, style: 'width:28px', onchange: e => { b.letter = e.target.value.toUpperCase().slice(0, 1); dirty = true; } }) : '',
                el('button', { class: 'mini alt', onclick: () => { D.beads.splice(i, 1); dirty = true; drawBeads(); } }, 'Remove')));
        });
        beadBox.append(wrap, el('button', { class: 'alt', onclick: () => { D.beads.push({ n: 'NEW BEAD', rgb: [200, 120, 160], kind: 'bead', v: 0.25, st: [], letter: '' }); dirty = true; drawBeads(); } }, '+ Add bead'));
    };
    drawBeads();
    box.append(el('h3', {}, '🧿 Beads, letters, charms and stones'), el('p', { class: 'hint' }, 'Name, colour, kind, price and the styles it matches. A customer pays more when the bracelet matches their favourite styles and colour; letters and charms raise the quality score.'), beadBox);

    /* ---- patterns */
    const patBox = el('div', {});
    const drawPatterns = () => {
        patBox.innerHTML = '';
        D.patterns.forEach((p, i) => {
            p.seq = (p.seq || []).slice(0, 12); while (p.seq.length < 12) p.seq.push(0);
            patBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0;align-items:center' },
                el('input', { value: p.n, maxlength: 13, style: 'width:130px', onchange: e => { p.n = e.target.value; dirty = true; } }),
                ...p.seq.map((v, k) => el('select', { style: 'max-width:66px;font-size:10px', onchange: e => { p.seq[k] = +e.target.value; dirty = true; } },
                    ...D.beads.map((b, bi) => { const o = el('option', { value: bi }, b.n.slice(0, 9)); if (v === bi) o.selected = true; return o; }))),
                el('button', { class: 'mini alt', onclick: () => { D.patterns.splice(i, 1); dirty = true; drawPatterns(); } }, 'Remove')));
        });
        patBox.append(el('button', { class: 'alt', onclick: () => { D.patterns.push({ n: 'NEW PATTERN', seq: new Array(12).fill(0) }); dirty = true; drawPatterns(); } }, '+ Add pattern'));
    };
    drawPatterns();
    box.append(el('h3', {}, '🧵 Ready-made patterns'), el('p', { class: 'hint' }, 'A pattern is twelve beads. Players load one on the DESIGN screen and can copy the idea; symmetry, repeats and colour harmony decide how much the bracelet is worth.'), patBox);

    /* ---- customers */
    const custBox = el('div', {});
    const drawCustomers = () => {
        custBox.innerHTML = '';
        D.customers.forEach((c, i) => {
            const beadSel = val => el('select', { style: 'max-width:120px;font-size:11px', onchange: e => { c.col = +e.target.value; dirty = true; } },
                ...D.beads.map((b, bi) => { const o = el('option', { value: bi }, b.n); if ((c.col | 0) === bi) o.selected = true; return o; }));
            const stySel = (key) => el('select', { style: 'font-size:11px', onchange: e => { c[key] = +e.target.value; dirty = true; } }, ...STY.map((s, si) => { const o = el('option', { value: si }, s); if ((c[key] | 0) === si) o.selected = true; return o; }));
            custBox.append(el('div', { class: 'row wrap', style: 'margin:2px 0;align-items:center' },
                el('input', { value: c.n, maxlength: 13, style: 'width:130px', onchange: e => { c.n = e.target.value; dirty = true; } }),
                el('span', { class: 'hint' }, 'likes'), stySel('s0'), stySel('s1'), beadSel(c.col),
                el('label', {}, 'budget $', el('input', { type: 'number', min: 5, max: 255, value: c.budget, style: 'width:60px', onchange: e => { c.budget = Math.max(5, Math.min(255, +e.target.value || 5)); dirty = true; } })),
                el('button', { class: 'mini alt', onclick: () => { D.customers.splice(i, 1); dirty = true; drawCustomers(); } }, 'Remove')));
        });
        custBox.append(el('button', { class: 'alt', onclick: () => { D.customers.push({ n: 'NEW CUSTOMER', s0: 0, s1: 1, col: 0, budget: 20 }); dirty = true; drawCustomers(); } }, '+ Add customer'));
    };
    drawCustomers();
    box.append(el('h3', {}, '🧍 Customers'), el('p', { class: 'hint' }, 'Who visits the stall: their name, the two styles they like, the colour they want and the most they will pay.'), custBox);

    /* ---- chapters and endings */
    const chapBox = el('div', {});
    D.chapters.forEach((c, i) => chapBox.append(el('div', { class: 'row' },
        el('input', { value: c.n, maxlength: 23, style: 'width:220px', onchange: e => { c.n = e.target.value; dirty = true; } }),
        el('label', {}, 'earn $', el('input', { type: 'number', min: 0, max: 655, value: c.goal, style: 'width:80px', onchange: e => { c.goal = Math.max(0, Math.min(655, +e.target.value || 0)); dirty = true; } })),
        el('button', { class: 'mini alt', onclick: () => { D.chapters.splice(i, 1); dirty = true; renderAll(); } }, 'Remove'))));
    chapBox.append(el('button', { class: 'alt', onclick: () => { D.chapters.push({ n: 'NEW CHAPTER', goal: 100 }); dirty = true; renderAll(); } }, '+ Add chapter'));
    const endBox = el('div', { class: 'row wrap' });
    D.endings.forEach((e2, i) => endBox.append(el('span', { class: 'row' },
        el('input', { value: e2.n, maxlength: 19, style: 'width:200px', onchange: e => { e2.n = e.target.value; dirty = true; } }),
        el('button', { class: 'mini alt', onclick: () => { D.endings.splice(i, 1); dirty = true; renderAll(); } }, '✕'))));
    box.append(el('h3', {}, '📖 Chapters and endings'), el('p', { class: 'hint' }, 'Each chapter advances when the season has earned that much. The chapter you reach picks the ending.'), chapBox, el('h4', {}, 'Endings'), endBox);

    box.append(el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: exportBraceletRom }, '⬇ Export DS ROM (.nds)')),
        el('p', { class: 'hint' }, 'On the DS everything is stylus: BEAD SHOP buys beads, DESIGN builds a strand (PATTERN loads a ready one, FINISH uses up the beads), OPEN STALL serves customers - tap a bracelet, set the price and OFFER. Quality comes from symmetry, repeats, colour harmony and letters/charms. No save file yet: a season is one sitting.'));
    if (typeof braceLifePanel === 'function') braceLifePanel(box);
    main.append(box);
}
async function exportBraceletRom() {
    try { braceProj(); const res = NRBracelet.build(P), out = NRKit.patchROM(await gunzipB64(ROMS.ds_bracelet), res.block), nm = (braceProj().title || 'bracelets').replace(/\W+/g, '_'); await download(nm + '.nds', await withBanner(out.rom), 'application/octet-stream'); notify('Saved ' + nm + '.nds: copy it to roms/NDS on your RG DS Plus and open in DraStic.' + (res.warnings.length ? ' ' + res.warnings[0] : '')); }
    catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}
