/* ------------------------------------------------------------------ Cruise 64 tab: cars, stages, the race story and the ROM */

/* the project's Cruise 64 game, created from the engine defaults on first open */
const cruiseSel = { car: 0, stage: 0 };
function cruiseCfg() {
    if (!P.race) P.race = {};
    if (!P.race.n64 || !Array.isArray(P.race.n64.cars) || !Array.isArray(P.race.n64.stages)) P.race.n64 = JSON.parse(JSON.stringify(NRCruise64.DEFAULT));
    const C = NRCruise64, d = P.race.n64;
    d.cars = d.cars.slice(0, C.MAX_CARS);
    d.stages = d.stages.slice(0, C.MAX_STAGES);
    return d;
}

/* packed 5-bit car colours (r in the low bits, then g, then b) <-> the browser's colour input */
const cruiseHex = v => '#' + [v & 31, (v >> 5) & 31, (v >> 10) & 31].map(c => Math.round(c * 255 / 31).toString(16).padStart(2, '0')).join('');
const cruisePack = hex => { const n = parseInt(String(hex).slice(1), 16); return NRCruise64.rgb(n >> 16 & 255, n >> 8 & 255, n & 255); };

function cruiseTab(main) {
    const C = NRCruise64, D = cruiseCfg(), box = el('div', { class: 'pane' });
    let ci = Math.max(0, Math.min(cruiseSel.car, D.cars.length - 1)), si = Math.max(0, Math.min(cruiseSel.stage, D.stages.length - 1));
    const touch = () => { dirty = true; renderAll(); };
    const num = (label, obj, key, lo, hi, title) => el('label', { title: title || '' }, label + ' ', el('input', { type: 'number', min: lo, max: hi, value: obj[key], style: 'width:72px', onchange: e => { obj[key] = Math.max(lo, Math.min(hi, Math.round(+e.target.value || 0))); touch(); } }));
    const text = (label, obj, key, max, wide) => el('label', { style: 'margin-right:10px' }, label + ' ', el('input', { value: obj[key] || '', maxlength: max, style: 'width:' + (wide ? 260 : 150) + 'px', oninput: e => { obj[key] = e.target.value.slice(0, max); dirty = true; } }));
    const pick = (label, obj, key, list) => el('label', {}, label + ' ', el('select', { onchange: e => { obj[key] = +e.target.value; touch(); } },
        ...list.map((n, i) => { const o = el('option', { value: i }, n); if (+obj[key] === i) o.selected = true; return o; })));
    const para = (label, obj, key, max) => el('label', { style: 'display:block;margin:4px 0' }, label, el('textarea', { rows: 2, style: 'width:100%', maxlength: max, oninput: e => { obj[key] = e.target.value.slice(0, max); dirty = true; } }, obj[key] || ''));
    const rowSel = (list, at, set) => el('div', { class: 'row wrap' }, ...list.map((it, i) => el('button', { class: 'mini' + (i === at ? ' on' : ''), onclick: () => set(i) }, it.name || ('row ' + i))));
    /* the rival is a car by name, not a number: 0..cars-1 in the byte */
    const rivalPick = (s) => { if ((s.rival | 0) >= D.cars.length || (s.rival | 0) < 0) s.rival = 0; return el('label', {}, 'Rival car ', el('select', { onchange: e => { s.rival = +e.target.value; touch(); } }, ...D.cars.map((c, i) => { const o = el('option', { value: i }, c.name); if ((s.rival | 0) === i) o.selected = true; return o; }))); };

    box.append(el('h2', {}, 'Get Away Drivers'),
        el('p', { class: 'hint' }, 'A true-3D N64 racer. Your cars, roads, weather and story are packed into the game and the export patches them into the studio\'s Cruise 64 ROM. A road piece is [length in 8 m units, curve (+ right), hill (+ up), flags, scenery]; flags add up: ramp 1, gap 2, tunnel 4, bridge 8, walls 16, checkpoint 32, narrow 64; scenery is a left and a right pick (the engine\'s ' + C.SCENERY.length + ' kinds) packed as left + right × 16.'));

    /* ---- the game ---- */
    box.append(el('div', { class: 'row wrap' }, text('Title', D, 'title', 22, true), num('Difficulty', D, 'difficulty', 0, 2, '0 easy, 1 normal, 2 hard'),
        el('button', { class: 'go', onclick: exportCruise64Rom }, '⬇ Export Nintendo 64 Cruise 64 ROM (.z64)')));

    /* ---- cars ---- */
    const car = D.cars[ci] || D.cars[0];
    box.append(el('div', { class: 'gfxpanel', style: 'margin:10px 0' },
        el('h3', {}, 'Cars (' + D.cars.length + ' of ' + C.MAX_CARS + ')'),
        rowSel(D.cars, ci, i => { cruiseSel.car = i; renderAll(); }),
        el('div', { class: 'row wrap' }, text('Name', car, 'name', 15), pick('Style', car, 'style', C.STYLES),
            num('Top speed (×2 mph)', car, 'top', 40, 160), num('Accel', car, 'accel', 10, 100), num('Grip', car, 'grip', 10, 100),
            num('Weight', car, 'weight', 10, 100), num('Nitro', car, 'nitro', 0, 100), pick('Unlock', car, 'unlock', ['Always', 'Clear the story', 'Win every stage'])),
        el('div', { class: 'row wrap' }, el('b', {}, 'Paint: '),
            ...car.colors.map((c, k) => el('label', {}, 'colour ' + (k + 1) + ' ', el('input', { type: 'color', value: cruiseHex(c), onchange: e => { car.colors[k] = cruisePack(e.target.value); touch(); } })))),
        el('div', { class: 'row wrap' },
            el('button', { class: 'mini', onclick: () => { if (D.cars.length >= C.MAX_CARS) return notify('Cruise 64 carries ' + C.MAX_CARS + ' cars.'); D.cars.push(JSON.parse(JSON.stringify(D.cars[ci] || C.CARS[0]))); cruiseSel.car = D.cars.length - 1; touch(); } }, '+ Add a car (copy of this one)'),
            el('button', { class: 'mini alt', onclick: () => { if (D.cars.length < 2) return notify('Keep at least two cars.'); D.cars.splice(ci, 1); cruiseSel.car = Math.max(0, ci - 1); touch(); } }, 'Remove this car'))));

    /* ---- stages ---- */
    const st = D.stages[si] || D.stages[0]; Object.keys(C.RULE_DEFAULTS).forEach(k => { if (st[k] == null) st[k] = C.RULE_DEFAULTS[k]; });
    /* a piece is edited by name: length/curve/hill, the seven flags as boxes, the two scenery picks, and a plain line */
    const pieceRow = (p, k) => {
        const dim = (label, j, lo, hi) => el('label', { style: 'margin-right:8px' }, label + ' ', el('input', { type: 'number', value: p[j], style: 'width:64px', onchange: e => { p[j] = Math.max(lo, Math.min(hi, Math.round(+e.target.value || 0))); touch(); } }));
        const flagBox = ([name, bit]) => { const c = el('input', { type: 'checkbox', onchange: () => { p[3] = (((p[3] | 0) & ~bit) | (c.checked ? bit : 0)) & 255; touch(); } }); c.checked = !!((p[3] | 0) & bit); return el('label', { style: 'margin-right:8px' }, c, ' ' + name); };
        const scPick = (side, label) => { const cur = side ? (((p[4] | 0) >> 4) & 15) : ((p[4] | 0) & 15), s = el('select', { onchange: e => { const v = +e.target.value & 15; p[4] = side ? (((p[4] | 0) & 15) | (v << 4)) : (((p[4] | 0) & 0xf0) | v); touch(); } }, ...C.SCENERY.map((n, i) => { const o = el('option', { value: i }, n); if (i === cur) o.selected = true; return o; })); return el('label', { style: 'margin-right:8px' }, label + ' ', s); };
        return el('div', { class: 'row wrap', style: 'margin:2px 0' }, el('b', { style: 'min-width:52px' }, '#' + k),
            dim('Length (8 m)', 0, 2, 255), dim('Curve (+ right)', 1, -127, 127), dim('Hill (+ up)', 2, -127, 127),
            ...C.FLAG_LIST.map(flagBox), scPick(0, 'Scenery left'), scPick(1, 'Scenery right'),
            el('span', { class: 'hint', style: 'margin-right:8px' }, C.pieceText(p)),
            el('button', { class: 'mini alt', onclick: () => { st.pieces.splice(k, 1); touch(); } }, '−'));
    };
    box.append(el('div', { class: 'gfxpanel', style: 'margin:10px 0' },
        el('h3', {}, 'Stages (' + D.stages.length + ' of ' + C.MAX_STAGES + ')'),
        rowSel(D.stages, si, i => { cruiseSel.stage = i; renderAll(); }),
        el('div', { class: 'row wrap' }, text('Name', st, 'name', 23), text('Tag line', st, 'tag', 31, true),
            pick('Theme', st, 'theme', C.THEMES), pick('Time of day', st, 'tod', C.TOD), pick('Weather', st, 'weather', C.WEATHER),
            num('Traffic', st, 'traffic', 0, 9), rivalPick(st),
            num('Rival speed', st, 'rivalSpeed', 30, 120), num('Start time', st, 'time0', 20, 250, 'seconds on the clock at the start'),
            num('Checkpoint adds', st, 'timeCheck', 10, 120, 'seconds a checkpoint adds'), num('Road width', st, 'width', 6, 20)),
        el('div', { class: 'row wrap' }, el('b', { style: 'min-width:90px' }, 'Rules + sound'),
            pick('Song', st, 'song', C.SONGS), pick('Solid roadside props', st, 'solid', ['Off: props can be driven through', 'On: props are solid too'], true),
            num('Wreck sensitivity %', st, 'wreckPct', 0, 200, '100 = standard, higher wrecks on lighter hits, 0 = never wreck (bounce only)'),
            num('Stall after wreck %', st, 'stallPct', 0, 200, 'how long the engine stays dead after a wreck, 100 = standard'),
            num('Music volume %', st, 'musVol', 0, 200), num('Sound volume %', st, 'sfxVol', 0, 200)),
        para('Intro (shows before the race)', st, 'intro', C.STORY_INTRO - 1), para('Outro (shows after it)', st, 'outro', C.STORY_OUTRO - 1),
        el('div', { class: 'row wrap' }, el('b', {}, 'Road: ' + st.pieces.length + ' of ' + C.MAX_PIECES + ' pieces, ' + Math.round(C.stageLength(st) / 1000) + ' km'),
            ...[['+ straight', [20, 0, 0, 0, 0]], ['+ curve', [20, 24, 0, 0, 0]], ['+ hill', [16, 0, 12, 0, 0]], ['+ ramp', [8, 0, 0, C.FLAGS.RAMP, 0]], ['+ gap jump', [7, 0, 0, C.FLAGS.GAP, 0]], ['+ checkpoint', [20, 0, 0, C.FLAGS.CHECK, 0]]]
                .map(([lab, p]) => el('button', { class: 'mini', onclick: () => { if (st.pieces.length >= C.MAX_PIECES) return notify('A stage carries ' + C.MAX_PIECES + ' pieces.'); st.pieces.push(p.slice()); touch(); } }, lab))),
        ...st.pieces.map(pieceRow),
        el('div', { class: 'row wrap' },
            el('button', { class: 'mini', onclick: () => { if (D.stages.length >= C.MAX_STAGES) return notify('Cruise 64 carries ' + C.MAX_STAGES + ' stages.'); D.stages.push(JSON.parse(JSON.stringify(D.stages[si] || C.STAGES[0]))); cruiseSel.stage = D.stages.length - 1; touch(); } }, '+ Add a stage (copy of this one)'),
            el('button', { class: 'mini alt', onclick: () => { if (D.stages.length < 1) return; D.stages.splice(si, 1); cruiseSel.stage = Math.max(0, si - 1); touch(); } }, 'Remove this stage'))));

    box.append(el('p', { class: 'hint' }, 'The export writes a .z64; open it in ares, Mupen64Plus or on an N64 flash cart. Data only: this machine has no N64 toolchain, so the engine itself is the prebuilt one the studio carries.'));
    main.append(box);
}

async function exportCruise64Rom() {
    try {
        cruiseCfg();
        const res = NRCruise64.build(P), out = NRKit.patchROM(await gunzipB64(ROMS.n64_cruise64), res.block), vchk = NRVerify.rom(out.rom, { file: 'cruise64.z64' });
        const nm = ((P.meta && P.meta.title) || (P.race && P.race.n64 && P.race.n64.title) || 'cruise64').replace(/\W+/g, '_');
        await download(nm + '.z64', out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.z64 (' + res.cars + ' cars, ' + res.stages + ' stages, ' + Math.round(res.bytes / 1024) + ' KB of your data). ' + NRVerify.brief(vchk) + (vchk.ok ? '' : ' ' + vchk.errors.join(' ')) + ' Open it in ares, Mupen64Plus or on an N64 flash cart.');
    } catch (e) { notify('Could not build the Cruise 64 ROM: ' + e.message); }
}
