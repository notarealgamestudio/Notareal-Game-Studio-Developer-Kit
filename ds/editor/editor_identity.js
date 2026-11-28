/* Identity tab: every control is generated from NRCaps.list(P), so the panel cannot offer a value the kit
 * refuses. Nothing here knows the ranges itself - they live in kit/nrlimits.js and reach this file through
 * nrcaps.js. Remix uses the seeded, kit-safe remix; Remix level only commits arrangements the playability
 * checker proves finishable. */
'use strict';
function identityTab(main) {
    const box = el('div', { class: 'pane' });
    const head = el('div', { class: 'genreinfo' });
    const groups = NRCaps.groups(P), total = NRCaps.list(P).length;
    head.append(el('b', {}, NRCaps.engine(P) + ' · ' + total + ' levers'),
        el('p', {}, NRCaps.brief(P, { compact: true })));
    box.append(el('h2', {}, '🪪 Identity'), el('p', { class: 'hint' }, 'Every slider and box here comes from the capability map, so a value it lets you pick is a value the exporter accepts. Refusals change nothing.'), head);

    const apply = (key, value) => {
        const r = NRCaps.set(P, key, value);
        if (!r.ok) return notify(r.msg);
        dirty = true; notify(r.msg); renderAll();
    };
    const row = k => {
        const dom = k.domain || {}, label = el('label', { style: 'min-width:230px' }, k.label + ' ');
        let input;
        if (dom.enum) {
            input = el('select', { onchange: e => apply(k.key, isNaN(+e.target.value) ? e.target.value : +e.target.value) },
                ...dom.enum.map(v => { const o = el('option', { value: v }, (dom.labels && dom.labels[dom.enum.indexOf(v)]) || String(v)); if (String(k.value) === String(v)) o.selected = true; return o; }));
        } else if (dom.palette) {
            input = el('input', { type: 'color', value: /^#[0-9a-f]{6}$/i.test(k.value || '') ? k.value : '#ffffff', onchange: e => apply(k.key, e.target.value) });
        } else if (k.type === 'number') {
            input = el('input', { type: 'number', value: k.value, min: dom.min, max: dom.max, step: 'any', onchange: e => apply(k.key, +e.target.value) });
        } else {
            input = el('input', { value: k.value == null ? '' : k.value, maxlength: dom.maxLen, onchange: e => apply(k.key, e.target.value) });
        }
        const rule = dom.enum ? 'one of ' + dom.enum.map((v, i) => (dom.labels && dom.labels[i]) || v).join(' / ')
            : dom.palette ? '#rrggbb' : dom.min != null ? dom.min + '..' + dom.max : dom.maxLen != null ? 'up to ' + dom.maxLen + ' letters' : 'any';
        return el('div', { class: 'row' }, label, input, el('small', { class: 'hint' }, rule));
    };
    for (const g of ['identity', 'gameplay', 'level', 'music']) {
        if (!groups[g] || !groups[g].length) continue;
        box.append(el('h3', {}, g + ' (' + groups[g].length + ')'));
        groups[g].forEach(k => box.append(row(k)));
    }

    const seed = el('input', { type: 'number', value: Math.floor(Math.random() * 99999) });
    const remix = el('div', { class: 'row' }, el('label', {}, 'Seed ', seed),
        el('button', { class: 'go', onclick: () => { const r = NRCaps.remix(P, { seed: +seed.value || 1 }); if (!r.ok) return notify(r.msg); dirty = true; notify(r.msg); renderAll(); } }, '🎲 Remix identity'));
    if (P.levels && P.levels.length) {
        const sel = el('select', {}, ...P.levels.map((L, i) => { const o = el('option', { value: i }, (i + 1) + '. ' + L.name); if (i === curLevel) o.selected = true; return o; }));
        remix.append(sel, el('button', { onclick: () => { const r = NRCaps.remixLevel(P, +sel.value || 0, { seed: +seed.value || 1 }); if (!r.ok) return notify(r.msg); dirty = true; notify(r.msg); renderAll(); } }, '🧩 Remix level'));
    }
    box.append(el('h3', {}, 'Remix'), remix,
        el('p', { class: 'hint' }, 'Remix identity changes the title, palette and music plus only gameplay values the kit already enforces. Remix level moves coins and enemies, then keeps the result only if the exact player simulation proves the goal still reachable.'));
    main.append(box);
}
