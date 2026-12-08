/* WP-2.3: the project checklist strip. Always visible under the tabs; click it to open the full list. Each row jumps to the tab that does it. */
let CHK_OPEN = false, CHK_MEM = false;
function checklistRender() {
    const host = document.getElementById('checklist'); if (!host) return;
    host.innerHTML = '';
    if (!P || typeof NRChecklist === 'undefined') { host.style.display = 'none'; return; }
    host.style.display = '';
    let r; try { r = NRChecklist.build(P); } catch (e) { host.style.display = 'none'; return; }
    const icon = { done: '✓', doing: '◐', todo: '○', blocked: '⛔', na: '–' }, col = { done: '#6fdc8c', doing: '#ffd166', todo: '#9a93bd', blocked: '#ff8a7a', na: '#6c6690' };
    const pct = r.total ? Math.round(r.done / r.total * 100) : 0;
    const bar = el('div', { style: 'display:flex;align-items:center;gap:10px;padding:4px 12px;cursor:pointer;background:#1b1633;border-bottom:1px solid #3d3460;font-size:13px', onclick: () => { CHK_OPEN = !CHK_OPEN; checklistRender(); } },
        el('b', {}, '☑ Checklist'), el('span', { style: 'flex:0 0 120px;height:8px;background:#2c2552;border-radius:4px;overflow:hidden' }, el('span', { style: 'display:block;height:100%;width:' + pct + '%;background:#6fdc8c' })),
        el('span', {}, NRChecklist.summary(r)), el('span', { style: 'margin-left:auto;opacity:.7' }, (r.blocked ? r.blocked + ' blocked · ' : '') + (CHK_OPEN ? 'hide ▲' : 'show ▼')));
    host.append(bar);
    if (!CHK_OPEN) return;
    const list = el('div', { style: 'display:grid;grid-template-columns:repeat(auto-fill,minmax(300px,1fr));gap:4px 14px;padding:8px 12px;background:#17122b;border-bottom:1px solid #3d3460;max-height:260px;overflow:auto' });
    for (const g of [['Next up', r.items.filter(i => i.status === 'doing' || i.status === 'todo')], ['Blocked', r.items.filter(i => i.status === 'blocked')], ['Done', r.items.filter(i => i.status === 'done')], ['Not on this console', r.items.filter(i => i.status === 'na')]]) {
        if (!g[1].length) continue;
        list.append(el('div', { style: 'grid-column:1/-1;font-weight:bold;opacity:.8;margin-top:4px' }, g[0] + ' (' + g[1].length + ')'));
        g[1].forEach(i => list.append(el('div', { title: i.why, style: 'display:flex;gap:6px;align-items:baseline;' + (i.tab && i.status !== 'done' && i.status !== 'na' ? 'cursor:pointer' : ''), onclick: () => { if (i.tab && i.status !== 'done' && i.status !== 'na') { tab = i.tab; renderAll(); } } },
            el('span', { style: 'color:' + col[i.status] + ';width:16px' }, icon[i.status]), el('span', {}, i.label, i.note && i.status !== 'done' ? el('small', { style: 'display:block;opacity:.65' }, i.note) : ''))));
    }
    host.append(list);
    /* WP-4.1: what Joy knows about this project, readable and editable */
    if (typeof NRMemory !== 'undefined') {
        const m = NRMemory.summarize(P), box = el('details', { ontoggle: e => { CHK_MEM = e.target.open; }, style: 'padding:6px 12px;background:#14102a;border-bottom:1px solid #3d3460;font-size:13px' }, el('summary', { style: 'cursor:pointer' }, '🧠 What Joy knows about this project'),
            el('pre', { style: 'white-space:pre-wrap;margin:6px 0;font:inherit;opacity:.9' }, NRMemory.text(P)));
        const inp = el('input', { placeholder: 'Add a note for Joy (a decision or rule for this game)', maxlength: 300, style: 'width:60%' });
        const add = () => { try { NRMemory.addNote(P, inp.value); NRMemory.save(P); dirty = true; CHK_OPEN = true; checklistRender(); } catch (e) { notify(e.message); } };
        inp.addEventListener('keydown', e => { if (e.key === 'Enter') add(); });
        box.append(el('div', { class: 'row wrap' }, inp, el('button', { class: 'mini', onclick: add }, 'Add note')), ...m.notes.map((n, i) => el('div', {}, '• ' + n.text + ' ', el('button', { class: 'mini alt', onclick: () => { NRMemory.removeNote(P, i); NRMemory.save(P); dirty = true; checklistRender(); } }, 'remove'))));
        if (CHK_MEM) box.open = true;
        host.append(box);
        const au = (P.nr && P.nr.audit) || [], lg = el('details', { style: 'padding:6px 12px;background:#14102a;border-bottom:1px solid #3d3460;font-size:13px' }, el('summary', { style: 'cursor:pointer' }, '📜 What Joy and the tools did (' + au.length + ')'),
            el('div', { style: 'max-height:160px;overflow:auto;margin-top:6px' }, ...(au.length ? au.slice(-40).reverse().map(a => el('div', { style: 'opacity:.9' }, a.at.slice(11, 19) + ' · ' + a.tool + ' [' + a.class + '] ' + (a.ok ? '✓' : '✗') + ' ' + (a.msg || ''))) : [el('i', {}, 'Nothing yet.')])));
        const ask = el('label', { style: 'display:block;margin-top:6px' }, (() => { const i = el('input', { type: 'checkbox', onchange: e => joyAskSet(e.target.checked) }); i.checked = joyAsk(); return i; })(), ' Ask me before Joy removes or replaces work, runs a program or goes online (Joy always keeps a copy to undo from, whatever this is set to)');
        lg.append(ask); host.append(lg);
    }
}
