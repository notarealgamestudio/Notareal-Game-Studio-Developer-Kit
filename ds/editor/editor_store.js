/* ------------------------------------------------------------------ store builder (shown in the 3D level builder tab when the project is the store job sim)
   Your own store: products with names and prices, shelves placed on a floor plan, the counter / register, outside props. Stored in P.arcade.cfg.store; the 3D store engine (N64 / PlayStation, and the PC host build) plays it. */
const SB = { tool: 'shelf', prod: null, face: -1, len: 7, decor: 'dumpster' };
function storeInit() {
    const A = P.arcade; A.cfg = A.cfg || {}; if (!A.cfg.store) A.cfg.store = NRStore.DEFAULT_STORE(); const s = A.cfg.store;
    s.look = NRStore.LOOK(s); if (!A.cfg.customerStyles) A.cfg.customerStyles = {}; if (!A.cfg.types) A.cfg.types = {}; if (!A.cfg.people) A.cfg.people = {};
    SB.prod = SB.prod && s.products.some(p => p.id === SB.prod) ? SB.prod : (s.products[0] || {}).id; return s;
}
function storeDraw(cv) {
    const s = storeInit(), g = cv.getContext('2d'), W = 30, S = cv.width / W, X = x => (x + 15) * S, Y = z => (z + 20) * S, rgb = c => `rgb(${c[0]},${c[1]},${c[2]})`;
    g.fillStyle = '#c9c3b0'; g.fillRect(0, 0, cv.width, cv.height); g.fillStyle = '#6a6a70'; g.fillRect(0, 0, cv.width, Y(-9)); g.fillStyle = '#e8e4d6'; g.fillRect(X(-14), Y(-9), 28 * S, 18 * S); g.fillStyle = '#d6d2c2'; g.fillRect(X(-14), Y(9), 8 * S, 8 * S);
    g.strokeStyle = '#444'; g.lineWidth = 3; g.strokeRect(X(-14), Y(-9), 28 * S, 18 * S); g.lineWidth = 1; g.fillStyle = '#000'; g.font = '10px sans-serif'; g.fillText('street / door', X(-2), Y(-9.6)); g.fillText('back room', X(-13), Y(9.8));
    s.shelves.forEach(q => { const p = s.products.find(z => z.id === q.id) || { col: [150, 150, 150], name: q.id }, x = q.face === 'x-', w = x ? 1.2 : q.w, d = x ? 7 : .9; g.fillStyle = rgb(p.col); g.fillRect(X(q.x - w / 2), Y(q.z - d / 2), w * S, d * S); g.strokeStyle = '#000'; g.strokeRect(X(q.x - w / 2), Y(q.z - d / 2), w * S, d * S); g.fillStyle = '#000'; g.fillText(p.name, X(q.x - w / 2) + 2, Y(q.z) + 3); const f = q.face === 1 ? .9 : q.face === -1 ? -.9 : 0; g.fillStyle = '#c33'; g.fillRect(X(q.x) - 3, Y(q.z + f * 1.0) - (q.face === 'x-' ? 0 : 0), 6, 6); });
    s.decor.forEach(d => { g.fillStyle = '#486'; g.fillRect(X(d.x) - 8, Y(d.z) - 8, 16, 16); g.fillStyle = '#fff'; g.fillText(d.kind[0].toUpperCase(), X(d.x) - 3, Y(d.z) + 4); });
    g.fillStyle = '#964'; g.fillRect(X(s.counter.x - 3), Y(s.counter.z - .4), 6 * S, .8 * S); g.fillStyle = '#000'; g.fillText('REGISTER', X(s.counter.x - 2), Y(s.counter.z) + 3);
}
function storeTab(main) {
    const s = storeInit(), box = el('div', { class: 'pane' }), cv = el('canvas', { width: 600, height: 780, style: 'width:100%;max-width:600px;border:1px solid #444;border-radius:6px;cursor:crosshair' });
    box.append(el('h2', {}, '🏪 Store builder'), el('p', { class: 'hint' }, 'Design your own store: set the products and prices, then place shelves and the counter on the floor plan. Customers shop only for products that have a shelf. Click the live 3D preview to edit any person, shelf, prop or wall.'));
    storeVisualPanel(s, box);
    box.append(el('div', { class: 'row wrap' }, el('button', { class: 'alt', onclick: () => { P.arcade.cfg.store = NRStore.DEFAULT_STORE(); dirty = true; renderAll(); } }, 'Reset to the default store'), el('button', { class: 'alt', onclick: () => { s.shelves = []; dirty = true; renderAll(); } }, 'Clear shelves')));
    box.append(packPicker3d('store'));
    const tools = [['shelf', 'Shelf'], ['counter', 'Move register'], ['decor', 'Outside prop'], ['erase', 'Erase']];
    box.append(el('div', { class: 'row wrap' }, ...tools.map(([k, n]) => el('button', { class: SB.tool === k ? 'go' : 'alt', onclick: () => { SB.tool = k; renderAll(); } }, n))));
    const sel = (opts, cur, fn) => el('select', { onchange: e => fn(e.target.value) }, ...opts.map(([v, n]) => { const o = el('option', { value: v }, n); if (String(v) === String(cur)) o.selected = true; return o; }));
    const o2 = el('div', { class: 'row wrap' });
    if (SB.tool === 'shelf') o2.append(el('label', {}, 'Product ', sel(s.products.map(p => [p.id, p.name]), SB.prod, v => { SB.prod = v; })), el('label', {}, 'Faces ', sel([[-1, 'south (aisle toward the door)'], [1, 'north'], ['x-', 'west (tall wall unit)']], SB.face, v => { SB.face = v === 'x-' ? v : +v; })), el('label', {}, 'Length m ', el('input', { type: 'number', min: 2, max: 14, value: SB.len, style: 'width:56px', onchange: e => { SB.len = Math.max(2, Math.min(14, +e.target.value)); } })));
    if (SB.tool === 'decor') o2.append(sel(['dumpster', 'crate', 'barrel', 'car', 'lamp', 'bench', 'tree'].map(k => [k, k]), SB.decor, v => { SB.decor = v; }));
    box.append(o2, cv);
    const tb = el('table', { class: 'tbl' }, el('tr', {}, ...['Product', 'Name', 'Sell $', 'Cost $', 'Colour', ''].map(h => el('th', {}, h))));
    const hex = c => '#' + c.map(v => v.toString(16).padStart(2, '0')).join('');
    s.products.forEach((p, i) => tb.append(el('tr', {}, el('td', {}, p.id), el('td', {}, el('input', { value: p.name, style: 'width:110px', onchange: e => { p.name = e.target.value.slice(0, 14) || p.id; dirty = true; storeDraw(cv); } })),
        el('td', {}, el('input', { type: 'number', step: .01, min: .1, max: 99, value: p.price, style: 'width:64px', onchange: e => { p.price = Math.max(.1, +e.target.value || 1); dirty = true; } })), el('td', {}, el('input', { type: 'number', step: .01, min: .05, max: 99, value: p.cost, style: 'width:64px', onchange: e => { p.cost = Math.max(.05, +e.target.value || .5); dirty = true; } })),
        el('td', {}, el('input', { type: 'color', value: hex(p.col), onchange: e => { const v = e.target.value; p.col = [1, 3, 5].map(k => parseInt(v.slice(k, k + 2), 16)); dirty = true; storeDraw(cv); } })),
        el('td', {}, s.products.length > 1 ? el('button', { class: 'alt', onclick: () => { s.products.splice(i, 1); s.shelves = s.shelves.filter(q => q.id !== p.id); dirty = true; renderAll(); } }, 'Remove') : ''))));
    box.append(el('h3', {}, 'Products'), tb, s.products.length < 8 ? el('button', { class: 'alt', onclick: () => { let n = 1; while (s.products.some(p => p.id === 'item' + n)) n++; s.products.push({ id: 'item' + n, name: 'Item ' + n, price: 2, cost: 1, col: [120 + n * 15 % 120, 140, 200] }); dirty = true; renderAll(); } }, '+ Add product') : '', el('div', { class: 'hint' }, s.shelves.length + ' shelves · ' + s.products.length + ' products (up to 8)'));
    cv.onclick = e => {
        const r = cv.getBoundingClientRect(), S = r.width / 30, x = Math.round(((e.clientX - r.left) / S - 15) * 2) / 2, z = Math.round(((e.clientY - r.top) / S - 20) * 2) / 2;
        if (SB.tool === 'shelf') { if (s.shelves.length < 12 && SB.prod) s.shelves.push({ id: SB.prod, x: Math.max(-12, Math.min(13.5, x)), z: Math.max(-7.5, Math.min(8, z)), w: SB.len, face: SB.face }); }
        else if (SB.tool === 'counter') s.counter = { x: Math.max(-9, Math.min(10, x)), z: Math.max(-6.5, Math.min(5, z)) };
        else if (SB.tool === 'decor') { if (s.decor.length < 12) s.decor.push({ kind: SB.decor, x: Math.max(-28, Math.min(28, x)), z: Math.max(-26, Math.min(-9.5, z)) }); }
        else { let best = null, bd = 2.5; s.shelves.forEach((q, i) => { const d = Math.hypot(q.x - x, q.z - z); if (d < bd) { bd = d; best = ['shelves', i]; } }); s.decor.forEach((q, i) => { const d = Math.hypot(q.x - x, q.z - z); if (d < bd) { bd = d; best = ['decor', i]; } }); if (best) s[best[0]].splice(best[1], 1); }
        dirty = true; renderAll();
    };
    main.append(box); storeDraw(cv);
}

/* ------------------------------------------------------------------ click-to-edit store visuals
   These controls write into the same store/character data the 3D engine reads, so the live preview and
   the export always agree. Arrays are copied on edit so the engine's stock palettes are never altered. */
function sbRGB(c) { return Array.isArray(c) && c.length === 3 ? c : [150, 150, 150]; }
function sbHex(c) { return '#' + sbRGB(c).map(v => Math.max(0, Math.min(255, v | 0)).toString(16).padStart(2, '0')).join(''); }
function sbRead(h) { return [1, 3, 5].map(i => parseInt(h.slice(i, i + 2), 16)); }
function sbChanged() { dirty = true; if (typeof PV !== 'undefined') { PV.sig = ''; PV.frame = null; PV.live = null; } if (typeof pvTick === 'function') pvTick(); }
function sbColorRow(obj, keys, commit) {
    return keys.map(([k, label]) => el('label', {}, label + ' ', el('input', { type: 'color', value: sbHex(obj[k]), onchange: e => { obj[k] = sbRead(e.target.value); commit(); } })));
}
function sbStyleFields(style, commit) {
    const rows = [];
    rows.push(el('div', { class: 'row wrap' }, sbColorRow(style, [['skin', 'Skin'], ['hair', 'Hair'], ['shirt', 'Top'], ['pants', 'Trousers'], ['shoes', 'Shoes'], ['eye', 'Eyes']], commit)));
    const extras = [['jacket', 'Jacket'], ['apron', 'Apron'], ['helmet', 'Helmet'], ['beanie', 'Beanie'], ['cap', 'Cap'], ['mask', 'Mask']].filter(([k]) => Array.isArray(style[k]));
    if (extras.length) rows.push(el('div', { class: 'row wrap' }, sbColorRow(style, extras, commit)));
    const hairStyles = ['short', 'long', 'bun', 'curly', 'bald', 'mohawk', 'ponytail', 'crewcut'];
    rows.push(el('div', { class: 'row wrap' },
        el('label', {}, 'Hair style ', el('select', { onchange: e => { style.hairStyle = e.target.value; commit(); } }, ...hairStyles.map(n => { const o = el('option', { value: n }, n); if (style.hairStyle === n) o.selected = true; return o; }))),
        el('label', {}, 'Height ', el('input', { type: 'range', min: .8, max: 1.3, step: .01, value: style.height || 1, onchange: e => { style.height = +e.target.value; commit(); } })),
        el('label', {}, 'Build ', el('input', { type: 'range', min: .7, max: 1.4, step: .01, value: style.bulk || 1, onchange: e => { style.bulk = +e.target.value; commit(); } }))));
    const feats = [['glasses', 'Glasses'], ['sunglasses', 'Sunglasses'], ['stubble', 'Stubble'], ['mustache', 'Moustache']];
    rows.push(el('div', { class: 'row wrap' }, ...feats.map(([k, n]) => el('label', {}, el('input', { type: 'checkbox', ...(style[k] ? { checked: '' } : {}), onchange: e => { style[k] = e.target.checked; commit(); } }), ' ' + n))));
    return rows;
}
function sbNum(obj, k, label, min, max, step, commit) {
    return el('label', {}, label + ' ', el('input', { type: 'number', min: min, max: max, step: step || 1, value: obj[k], style: 'width:66px', onchange: e => { obj[k] = Math.max(min, Math.min(max, +e.target.value || min)); commit(); } }));
}
/* the store engine paints faces from colours and a hair style, so its face targets write those numbers back */
function storeFaceTargets() {
    const A = P.arcade && P.arcade.cfg; if (!A) return [];
    const PPL = A.people || {}, CST = A.customerStyles || {}, TY = A.types || {}, out = [];
    const mk = (st, id, name) => {
        if (!st) return;
        st.art = st.art || {};
        out.push({ id: id, name: name, kind: 'style', data: st, textures: false,
            art: () => st.art,
            face: () => null, faceOff: () => true, clearFace: () => { }, setFace: () => { },
            sync: (d, look) => {
                d.skin = look.skin; d.hair = look.hair; d.eye = look.eye;
                if (typeof look.hairStyle === 'number' && typeof NRArtStyle !== 'undefined') d.hairStyle = NRArtStyle.hairStyles()[((look.hairStyle % 8) + 8) % 8];
                d.stubble = (look.beard | 0) >= 1; d.mustache = (look.beard | 0) >= 2;
            } });
    };
    mk(A.heroStyle || (typeof NRAnim !== 'undefined' ? NRAnim.STYLES[A.hero] : null), 'clerk', 'Your clerk');
    mk(PPL.hobo, 'gus', "Ol' Gus");
    mk(PPL.dealer, 'mack', 'Mack');
    Object.keys(CST).forEach(k => mk(CST[k], 'cust_' + k, (TY[k] && TY[k].label) || k));
    return out;
}
function storeVisualPanel(s, box) {
    const A = P.arcade, C = A.cfg, look = s.look = NRStore.LOOK(s), commit = sbChanged;
    const colors = [['wall', 'Walls'], ['trim', 'Trim / awning'], ['floor', 'Shop floor'], ['floorLine', 'Floor tiles'], ['shelf', 'Shelves'], ['shelfX', 'Wall shelves'], ['counter', 'Counter'], ['counterTop', 'Counter top'], ['sign', 'Sign'], ['awning', 'Red band'], ['street', 'Street'], ['lot', 'Car park'], ['sidewalk', 'Pavement'], ['backRoom', 'Back room']];
    box.append(el('details', { class: 'gfxpanel', open: '' }, el('summary', {}, '🎨 Storefront, interior and lighting'),
        el('p', { class: 'hint' }, 'Repaint the whole shop and the street outside. Every colour here is used by the 3D engine. Click any wall in the live picture to edit it again.'),
        el('div', { class: 'row wrap' }, ...sbColorRow(look, colors, commit)),
        el('div', { class: 'row wrap' }, el('label', {}, 'Shop sign ', el('input', { value: look.title || '', maxlength: 24, style: 'width:150px', onchange: e => { look.title = e.target.value.slice(0, 24); commit(); } })),
            el('label', {}, 'Light ', el('input', { type: 'range', min: .3, max: 1.7, step: .05, value: look.light, onchange: e => { look.light = +e.target.value; commit(); } })),
            el('label', {}, 'Glow ', el('input', { type: 'range', min: 0, max: 2, step: .05, value: look.glow, onchange: e => { look.glow = +e.target.value; commit(); } })),
            el('label', {}, 'Shelf detail ', el('select', { onchange: e => { look.detail = +e.target.value; commit(); } }, ...[0, 1, 2].map(v => { const o = el('option', { value: v }, ['Sparse', 'Normal', 'Packed'][v]); if (look.detail === v) o.selected = true; return o; })))),
        el('p', { class: 'hint' }, 'Shift rules and difficulty'), el('div', { class: 'row wrap' },
            el('label', {}, 'Shop name ', el('input', { value: C.title || '', style: 'width:130px', onchange: e => { C.title = e.target.value; commit(); } })),
            sbNum(C, 'shiftSeconds', 'Shift seconds', 60, 1200, 10, commit), sbNum(C, 'startHour', 'Open hour', 0, 23, 1, commit), sbNum(C, 'endHour', 'Close hour', 1, 24, 1, commit),
            sbNum(C, 'goal', 'Profit goal $', 0, 500, 5, commit), sbNum(C, 'till', 'Starting till $', 0, 500, 5, commit), sbNum(C, 'rate', 'Customer rate', .2, 4, .1, commit), sbNum(C, 'thieves', 'Shoplifter rate', 0, 1, .01, commit)),
        el('div', { class: 'row wrap' }, ...[['preShift', 'Walk in from the street'], ['traffic', 'Traffic and pedestrians'], ['hobo', "Ol' Gus outside"], ['dealer', 'Mack the dealer'], ['robbery', 'Late-night robbery'], ['assist', 'Change-counting assist']].map(([k, n]) => el('label', {}, el('input', { type: 'checkbox', ...(C[k] ? { checked: '' } : {}), onchange: e => { C[k] = e.target.checked; commit(); } }), ' ' + n)))));
    /* hero */
    const h = C.heroStyle = Object.assign({}, NRAnim.STYLES[C.hero] || NRAnim.STYLES.austin, C.heroStyle || {});
    box.append(el('details', { class: 'gfxpanel' }, el('summary', {}, '🧍 Your clerk — face, body and clothes'),
        el('p', { class: 'hint' }, 'This is the person you play. The same style is used by the 3D store engine and the live picture.'), ...sbStyleFields(h, commit)));
    if (typeof faceStudio === 'function') box.append(faceStudio({ targets: storeFaceTargets, title: '😀 Face tools — the clerk, the street and every customer',
        hint: 'The store engine paints each face from these numbers, so the portrait here is the face it will draw and the controls write straight into the clerk, the street characters and every customer type. A photo sets the skin tone; the hair style, beard and colours come from the controls.',
        numberNote: 'The same face is used by the live 3D picture and the store game.' }));
    /* the two street characters */
    const PPL = C.people = C.people || {}, hb = PPL.hobo = Object.assign({}, NRAnim.STYLES.hobo, PPL.hobo || {}), dl = PPL.dealer = Object.assign({}, NRAnim.STYLES.dealer, PPL.dealer || {});
    box.append(el('details', { class: 'gfxpanel' }, el('summary', {}, '🧢 Ol’ Gus and Mack — names, faces and clothes'),
        el('div', { class: 'row wrap' }, el('label', {}, "Ol' Gus name ", el('input', { value: PPL.hoboName || "Ol' Gus", style: 'width:130px', onchange: e => { PPL.hoboName = e.target.value.slice(0, 18); commit(); } })),
            el('label', {}, 'Dealer name ', el('input', { value: PPL.dealerName || 'Mack', style: 'width:130px', onchange: e => { PPL.dealerName = e.target.value.slice(0, 18); commit(); } }))),
        el('h4', {}, "Ol' Gus"), ...sbStyleFields(hb, commit), el('h4', {}, 'Mack'), ...sbStyleFields(dl, commit)));
    storeCustomerPanel(box);
}
function storeCustomerPanel(box) {
    const C = P.arcade.cfg, CST = C.customerStyles = C.customerStyles || {}, TY = C.types = C.types || {};
    const types = Object.keys(NRStore.TYPES).filter(k => (NRStore.TYPES[k].w || 0) > 0 || k === 'criminal' || k === 'psycho');
    box.append(el('details', { class: 'gfxpanel' }, el('summary', {}, '🧑‍🤝‍🧑 Customers and shoplifters — every type editable'),
        el('p', { class: 'hint' }, 'Each type has its own look, patience, temper, fear, lawfulness and spawn weight. A look you set here is shared by every customer of that type. Shoplifters and the robber also have their own looks.')));
    types.forEach((k, i) => {
        const base = NRStore.TYPES[k], look = CST[k] = CST[k] || Object.assign({}, NRAnim.randomStyle(i * 17 + 9)), ty = TY[k] = Object.assign({}, base, TY[k] || {});
        box.append(el('details', { class: 'gfxpanel' }, el('summary', {}, (base.label || k) + (base.w ? ' · ' + base.w + ' in ' + types.reduce((a, q) => a + (NRStore.TYPES[q].w || 0), 0) : ' · special') + ' — look & behaviour'),
            el('div', { class: 'row wrap' }, el('label', {}, 'Type name ', el('input', { value: ty.label || base.label || k, style: 'width:120px', onchange: e => { ty.label = e.target.value.slice(0, 20); sbChanged(); } })),
                sbNum(ty, 'fear', 'Fear', 0, 100, 1, sbChanged), sbNum(ty, 'temper', 'Patience', 0, 100, 1, sbChanged), sbNum(ty, 'law', 'Lawfulness', 0, 100, 1, sbChanged), sbNum(ty, 'defend', 'Toughness', .5, 3, .1, sbChanged), sbNum(ty, 'w', 'Spawn weight', 0, 20, 1, sbChanged)),
            ...sbStyleFields(look, sbChanged)));
    });
}
function storePreviewEditor(hit) {
    const C = P.arcade.cfg, s = storeInit(), box = el('div', { class: 'gfxpanel', style: 'margin-top:6px' }, el('b', {}, '🎯 Selected: ' + hit.label));
    const wrap = (label, ...kids) => el('div', { class: 'row wrap', style: 'margin-top:4px' }, el('b', { style: 'font-size:12px' }, label), ...kids);
    if (hit.kind === 'hero') {
        const h = C.heroStyle = Object.assign({}, NRAnim.STYLES[C.hero] || NRAnim.STYLES.austin, C.heroStyle || {});
        box.append(el('p', { class: 'hint' }, 'The clerk you play. Change the face, body, clothes and colours here; the 3D model updates immediately.'), ...sbStyleFields(h, sbChanged));
    } else if (hit.kind === 'customer') {
        const c = hit.customer, key = hit.ckind === 'thief' ? 'thief' : hit.ckind === 'robber' ? 'robber' : hit.ctype;
        const base = NRAnim.STYLES[key] || hit.customer.actor.style;
        const style = C.customerStyles = C.customerStyles || {}; style[key] = style[key] || Object.assign({}, base);
        const types = C.types = C.types || {}, ty = types[hit.ctype] = Object.assign({}, NRStore.TYPES[hit.ctype] || {}, types[hit.ctype] || {});
        box.append(el('p', { class: 'hint' }, 'This ' + (hit.label || '').toLowerCase() + ' uses the “' + key + '” look and “' + hit.ctype + '” behaviour. Changes apply to every customer of that type.'), ...sbStyleFields(style[key], sbChanged),
            wrap('Behaviour', el('label', {}, 'Name ', el('input', { value: ty.label || hit.ctype, style: 'width:110px', onchange: e => { ty.label = e.target.value; sbChanged(); } })), sbNum(ty, 'fear', 'Fear', 0, 100, 1, sbChanged), sbNum(ty, 'temper', 'Patience', 0, 100, 1, sbChanged), sbNum(ty, 'law', 'Lawfulness', 0, 100, 1, sbChanged), sbNum(ty, 'defend', 'Toughness', .5, 3, .1, sbChanged)));
    } else if (hit.kind === 'npc') {
        const PPL = C.people = C.people || {}, who = hit.who === 'dealer' ? 'dealer' : 'hobo', nm = who === 'dealer' ? 'dealerName' : 'hoboName';
        PPL[who] = Object.assign({}, NRAnim.STYLES[who], PPL[who] || {});
        box.append(el('p', { class: 'hint' }, who === 'hobo' ? "The man outside with the barrel fire." : 'The gear dealer across the lot.'), wrap('Name', el('input', { value: PPL[nm] || (who === 'hobo' ? "Ol' Gus" : 'Mack'), style: 'width:140px', onchange: e => { PPL[nm] = e.target.value.slice(0, 18); sbChanged(); } })), ...sbStyleFields(PPL[who], sbChanged));
    } else if (hit.kind === 'shelf' && hit.shelf) {
        const q = hit.shelf.cfg || s.shelves.find(x => x.id === hit.shelf.id && x.x === hit.shelf.x) || {};
        box.append(wrap('Product', el('select', { onchange: e => { q.id = e.target.value; sbChanged(); } }, ...s.products.map(p => { const o = el('option', { value: p.id }, p.name); if (p.id === q.id) o.selected = true; return o; }))),
            wrap('Facing', el('select', { onchange: e => { q.face = e.target.value === 'x-' ? 'x-' : +e.target.value; sbChanged(); } }, ...[[-1, 'Aisle side'], [1, 'Back side'], ['x-', 'Tall wall unit']].map(([v, n]) => { const o = el('option', { value: v }, n); if (String(q.face) === String(v)) o.selected = true; return o; }))),
            wrap('Position', el('label', {}, 'X ', el('input', { type: 'number', step: .5, value: q.x, style: 'width:64px', onchange: e => { q.x = +e.target.value; sbChanged(); } })), el('label', {}, 'Z ', el('input', { type: 'number', step: .5, value: q.z, style: 'width:64px', onchange: e => { q.z = +e.target.value; sbChanged(); } })),
                el('label', {}, 'Length ', el('input', { type: 'number', min: 2, max: 14, value: q.w || 7, style: 'width:64px', onchange: e => { q.w = Math.max(2, Math.min(14, +e.target.value)); sbChanged(); } })),
                el('button', { class: 'alt', onclick: () => { const i = s.shelves.indexOf(q); if (i >= 0) s.shelves.splice(i, 1); sbChanged(); } }, 'Remove shelf')));
    } else if (hit.kind === 'counter' || hit.kind === 'display') {
        box.append(el('p', { class: 'hint' }, 'Move the checkout in the floor plan or edit its exact position here.'), wrap('Register', el('label', {}, 'X ', el('input', { type: 'number', step: .5, value: s.counter.x, style: 'width:64px', onchange: e => { s.counter.x = +e.target.value; sbChanged(); } })), el('label', {}, 'Z ', el('input', { type: 'number', step: .5, value: s.counter.z, style: 'width:64px', onchange: e => { s.counter.z = +e.target.value; sbChanged(); } }))));
    } else if (hit.kind === 'pile' && hit.pile) {
        const p = s.products.find(x => x.id === hit.pile.id) || {};
        box.append(el('p', { class: 'hint' }, 'A case of ' + (p.name || hit.pile.id) + ' in the back room. Use the floor plan to move shelves; pick this up in the game to restock its aisle.'));
    } else if ((hit.kind === 'car' || hit.kind === 'solid' || hit.kind === 'crate' || hit.kind === 'decor') && hit.box && hit.box.cfg) {
        const d = hit.box.cfg;
        box.append(wrap('Outside prop', el('select', { onchange: e => { d.kind = e.target.value; sbChanged(); } }, ...['dumpster', 'crate', 'barrel', 'car', 'lamp', 'bench', 'tree'].map(k => { const o = el('option', { value: k }, k); if (d.kind === k) o.selected = true; return o; }))),
            wrap('Position', el('label', {}, 'X ', el('input', { type: 'number', step: .5, value: d.x, style: 'width:64px', onchange: e => { d.x = +e.target.value; sbChanged(); } })), el('label', {}, 'Z ', el('input', { type: 'number', step: .5, value: d.z, style: 'width:64px', onchange: e => { d.z = +e.target.value; sbChanged(); } })), el('button', { class: 'alt', onclick: () => { const i = s.decor.indexOf(d); if (i >= 0) s.decor.splice(i, 1); sbChanged(); } }, 'Remove prop')));
    } else if (hit.kind === 'pedestrian') {
        const key = hit.idx | 0, S = C.pedStyles = C.pedStyles || [], st = S[key] = S[key] || Object.assign({}, (hit.ped && hit.ped.a && hit.ped.a.style) || NRAnim.randomStyle(key + 3));
        box.append(el('p', { class: 'hint' }, 'A pedestrian outside. Editing this one also restyles that pavement walker.'), ...sbStyleFields(st, sbChanged));
    } else if (hit.kind === 'wall' || hit.kind === 'spill') {
        box.append(el('p', { class: 'hint' }, hit.kind === 'wall' ? 'The walls, floors, sign and street are all part of the storefront palette.' : 'A spill is a gameplay event, so it has no permanent look. Change the floor colour to make future spills easier to spot.'), el('button', { class: 'alt', onclick: () => { storeVisualPanel(storeInit(), box); } }, 'Open storefront colours'));
    }
    if (typeof storeVisualPanel === 'function' && !/hero|customer|npc|pedestrian/.test(hit.kind)) {
        box.append(el('div', { class: 'hint' }, 'Tip: click the wall or a prop in the picture to edit its position; everything here is saved in the project.'));
    }
    return box;
}
