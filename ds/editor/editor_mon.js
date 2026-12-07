/* editor_mon.js - the Monsters tab: the whole monster-collection RPG, editable.
 *
 * Everything a player would want to change is a control here: the 151 species (names, types, stats,
 * evolution, body plan, colour, dex lore), the eight towns and their leaders, the sixteen routes with
 * their encounter tables and trainers, the four hidden areas, every gate (crest count and key item),
 * the trainers' teams and dialogue, and the story beats. Every change is stored in P.mon and packed by
 * NRMon into the same block the GBC, GBA, DS, N64 and PlayStation engines read.
 */
const MON_UI = { tab: 'mon', sel: 0, town: 0, route: 0, hide: 0, gate: 0, tr: 0, story: 0, party: 0, box: 0, slot: -1, world: 'gba', find: '', dexFind: '', dexFilter: 'all' };
/* the ranch bench keeps a live run between renders, so a drill, a spark and a tournament are one story */
let MON_RUN = null;
/* a live Pokemon-style battle, kept between renders so the log and the HP bars are one fight */
let MON_BATTLE = null;
function monBattleStart(kind, arg) {
    if (typeof NRMonBattle === 'undefined') return notify('The battle module is not in this build of the studio.');
    const run = monCareRun(), m = monData(), seed = (Date.now() & 0xffff) | 1;
    if (!run.party.length) return notify('The ranch has no monsters left: spark a battery pair, combine two, or start a new run.');
    if (kind === 'trainer') MON_BATTLE = NRMonBattle.begin(P, run, { trainer: arg || 1, seed: seed });
    else {
        const enc = ((m.routes[0] || {}).enc || [])[0] || { species: 1, lv: 5 };
        MON_BATTLE = NRMonBattle.begin(P, run, { species: enc.species, level: enc.lv || 5, seed: seed, route: 1 });
    }
    monTouch();
    renderAll();
}
function monBattleBar(mon, color) {
    const max = Math.max(1, NRMonBattle.stats(P, mon).maxhp), pct = Math.max(0, Math.min(100, Math.round(mon.hp / max * 100)));
    return el('div', { style: 'background:#161622;border:1px solid #333;border-radius:4px;width:190px;height:10px;overflow:hidden' },
        el('div', { style: 'width:' + pct + '%;height:100%;background:' + color }));
}
/* the battle screen: four moves with PP, switching, balls, items and a log, played on the ranch run */
function monBattlePanel() {
    const wrap = el('div', { style: 'border:1px solid #333;border-radius:8px;padding:8px;margin-top:10px;background:#101018' });
    wrap.append(el('h3', { style: 'margin:2px 0' }, '⚔ Battle'));
    if (typeof NRMonBattle === 'undefined') { wrap.append(el('p', { class: 'hint' }, 'The battle module is not in this build of the studio.')); return wrap; }
    const m = monData(), run = monCareRun();
    if (!MON_BATTLE) {
        wrap.append(el('p', { class: 'hint' }, 'The Pokemon half of the game: four moves with PP, both of a defender\u2019s types in the chart, status conditions, switching, a party of six, balls and prize money. It reads this project\u2019s own species, moves, items and battle rules.'),
            el('div', { class: 'row wrap' },
                el('button', { class: 'go', onclick: () => monBattleStart('wild') }, '⚔ Battle a wild monster'),
                ...m.trainers.slice(0, 2).map(t => el('button', { class: 'alt', onclick: () => monBattleStart('trainer', t.id) }, '⚔ ' + t.name)),
                el('button', { class: 'alt', onclick: () => monBattleStart('trainer', m.trainers[m.trainers.length - 1].id) }, '⚔ ' + m.trainers[m.trainers.length - 1].name)));
        return wrap;
    }
    const st = MON_BATTLE, own = st.own, foe = st.foe, foesp = NRMonBattle.speciesOf(P, foe.species);
    const foeCv = el('canvas', { width: 84, height: 84, style: 'background:#0d0d14;border-radius:6px;display:block' });
    const ownCv = el('canvas', { width: 84, height: 84, style: 'background:#0d0d14;border-radius:6px;display:block' });
    if (typeof NRMonArt !== 'undefined') setTimeout(() => {
        NRMonArt.draw(foeCv.getContext('2d'), P, NRMonArt.look(P, foe) || foesp, { tier: 'nds', size: 82 });
        NRMonArt.draw(ownCv.getContext('2d'), P, NRMonArt.look(P, own) || NRMonBattle.speciesOf(P, own.species), { tier: 'nds', size: 82 });
    }, 0);
    wrap.append(el('div', { class: 'row wrap', style: 'justify-content:space-between;align-items:flex-start;gap:10px' },
        el('div', {},
            foeCv,
            el('b', {}, (st.kind === 'trainer' ? st.trainerName + '\u2019s ' : 'Wild ') + foesp.name + ' \u00b7 lv' + foe.level),
            el('div', { class: 'hint' }, foe.status ? NRMonBattle.statusName(foe.status) : 'healthy'),
            monBattleBar(foe, '#d95757'),
            el('div', { class: 'hint' }, foe.hp + ' / ' + NRMonBattle.stats(P, foe).maxhp + ' HP'),
            st.foeTeam.length > 1 ? el('div', { class: 'hint' }, 'team ' + (st.foeIndex + 1) + ' of ' + st.foeTeam.length) : '',
            typeof NRMonDex !== 'undefined' ? el('button', { class: 'mini alt', onclick: () => { MON_UI.tab = 'dex'; MON_UI.dexFind = foesp.name; MON_UI.dexFilter = 'all'; renderAll(); } }, '\ud83d\udcd6 Its dex entry') : ''),
        el('div', {},
            ownCv,
            el('b', {}, NRMonBattle.nameOf(P, own) + ' \u00b7 lv' + own.level),
            el('div', { class: 'hint' }, (own.status ? NRMonBattle.statusName(own.status) : 'healthy') + ' \u00b7 ' + (own.exp | 0) + ' exp'),
            monBattleBar(own, '#57c077'),
            el('div', { class: 'hint' }, own.hp + ' / ' + NRMonBattle.stats(P, own).maxhp + ' HP'))));
    if (typeof NRMonWeather !== 'undefined') {
        wrap.append(el('div', { class: 'row wrap', style: 'margin:4px 0' },
            el('span', { style: 'display:inline-block;width:12px;height:12px;border-radius:3px;background:' + NRMonWeather.colour(P, st.weather) }),
            el('b', {}, NRMonWeather.name(P, st.weather)),
            el('span', { class: 'hint' }, st.weatherTurns ? st.weatherTurns + ' turns left \u00b7 ' + NRMonWeather.note(P, st.weather) : 'no spell'),
            ...NRMonWeather.kinds(P).map(k => el('button', { class: 'mini alt', onclick: () => { NRMonWeather.begin(P, MON_BATTLE, k.id); renderAll(); } }, k.name))));
    }
    wrap.append(el('pre', { style: 'max-height:150px;overflow:auto;font-size:12px;line-height:1.4;white-space:pre-wrap;margin:6px 0' }, st.log.slice(-8).join('\n')));
    if (st.over && !st.tmAward && st.kind === 'trainer' && st.winner === 'own' && typeof NRMonTM !== 'undefined') {
        st.tmAward = true;
        const got = NRMonTM.award(P, run, st.trainer);
        if (got.length) {
            st.log.push(`${st.trainerName} hands you ${got.map(g => g.tm.name).join(', ')}.`);
            notify('Won ' + got.map(g => g.tm.name + ' (' + g.mv.name + ')').join(', ') + ' \u2014 teach it on the Ranch bench.');
        }
    }
    if (st.over && st.winner === 'own' && st.kind === 'trainer' && !st.loveDone && typeof NRMonRomance !== 'undefined') {
        st.loveDone = true;
        const rec = NRMonRomance.recordWin(P, run, st.trainer);
        if (rec.ok && rec.newly) st.log.push('Behind you, people have started to notice you. Nobody says why.');
        const pid = NRMonRomance.partnerId(run);
        if (pid) {
            NRMonRomance.add(P, run, pid, NRMonRomance.cfg(P).battleGain, 'battle');
            const cheer = NRMonRomance.cheer(P, run);
            if (cheer) st.log.push(NRMonRomance.partner(P, run).name + ': ' + cheer);
        }
    }
    if (st.over) {
        const msg = st.winner === 'own' ? 'You won.' : st.winner === 'caught' ? 'Caught!' : st.winner === 'run' ? 'Got away safely.' : 'You lost.';
        wrap.append(el('div', { class: 'row wrap' }, el('b', {}, msg), el('span', { class: 'hint' }, st.turn + ' turns' + (st.money ? ' \u00b7 ' + st.money + ' gold' : '')),
            el('button', { onclick: () => { MON_BATTLE = null; renderAll(); } }, 'New battle')));
        return wrap;
    }
    if (st.needSwitch) {
        wrap.append(el('p', { class: 'hint' }, 'Choose a monster that can still fight.'),
            el('div', { class: 'row wrap' }, ...run.party.map((p, i) => el('button', { class: 'alt', 'data-hp': String(p.hp), onclick: () => { if (p.hp <= 0) return; NRMonBattle.action(P, MON_BATTLE, { kind: 'switch', i }); monTouch(); renderAll(); } }, NRMonBattle.nameOf(P, p) + ' lv' + p.level + ' (' + p.hp + ' HP)' + (p.hp <= 0 ? ' \u2014 fainted' : '')))));
        return wrap;
    }
    const moveRow = el('div', { class: 'row wrap' });
    (own.moves || []).forEach((id, i) => {
        if (!id) return;
        const mv = NRMonBattle.moveOf(P, id), eff = NRMonBattle.eff(P, mv.type, foesp);
        moveRow.append(el('button', { title: 'Power ' + mv.power + ' \u00b7 accuracy ' + mv.acc + ' \u00b7 ' + (eff > 1 ? 'super effective' : eff === 0 ? 'no effect' : eff < 1 ? 'not very effective' : 'normal'), onclick: () => { NRMonBattle.action(P, MON_BATTLE, { kind: 'move', i: i }); monTouch(); renderAll(); } },
            mv.name + ' ' + (own.pp[id] | 0) + '/' + mv.pp + (eff > 1 ? ' \u2191' : eff === 0 ? ' \u2715' : eff < 1 ? ' \u2193' : '')));
    });
    wrap.append(moveRow, el('div', { class: 'row wrap' },
        ...run.party.map((p, i) => i === st.ownIndex || p.hp <= 0 ? '' : el('button', { class: 'alt', onclick: () => { NRMonBattle.action(P, MON_BATTLE, { kind: 'switch', i: i }); renderAll(); } }, 'Switch to ' + NRMonBattle.nameOf(P, p))),
        ...(m.items || []).filter(it => (it.kind === 0 || it.kind === 1) && (run.items[it.id] || 0) > 0).map(it => el('button', { class: 'alt', onclick: () => { NRMonBattle.action(P, MON_BATTLE, it.kind === 0 ? { kind: 'ball', id: it.id } : { kind: 'item', id: it.id }); monTouch(); renderAll(); } }, (it.kind === 0 ? 'Throw ' : 'Use ') + it.name + ' \u00d7' + run.items[it.id])),
        el('button', { class: 'alt', onclick: () => { NRMonBattle.action(P, MON_BATTLE, { kind: 'run' }); monTouch(); renderAll(); } }, 'Run')));
    return wrap;
}
/* one card of the bestiary: the monster, its number, its cryptid, its field note and this run's mark */
function monDexCard(e) {
    const sp = e.sp, evo = e.evoTo ? monSpeciesOf(e.evoTo) : null;
    const badge = e.status === 'caught' ? '\u2713 Caught' : e.status === 'seen' ? '\u25c9 Seen' : '\u00b7 Not met yet';
    const col = e.status === 'caught' ? '#57c077' : e.status === 'seen' ? '#e8c15a' : '#3a3a48';
    return el('div', { style: 'border:1px solid ' + col + ';border-radius:8px;padding:8px;background:#101018;display:flex;gap:8px;align-items:flex-start' },
        monThumb(sp, 56),
        el('div', { style: 'flex:1;min-width:0' },
            el('div', {}, el('b', {}, '#' + String(e.no).padStart(3, '0') + ' ' + e.name), el('span', { class: 'hint' }, ' \u00b7 ' + e.types)),
            el('div', { class: 'hint', style: 'font-size:11px' }, 'Inspired by ' + (e.cryptid || 'nothing recorded') + (evo ? ' \u00b7 grows into ' + evo.name + ' at lv' + e.evoLv : '')),
            el('div', { style: 'font-size:11px;color:' + col }, badge),
            el('p', { style: 'margin:4px 0 0;font-size:12px;line-height:1.4' }, e.lore || 'No dex entry yet: write one on the Monsters tab.')));
}
/* the in-game dex screen: every species, its cryptid and its entry, with this run's seen/caught marks */
function monDexPanel() {
    const wrap = el('div');
    if (typeof NRMonDex === 'undefined') { wrap.append(el('p', { class: 'hint' }, 'The dex module is not in this build of the studio.')); return wrap; }
    const run = monCareRun(), m = monData();
    /* owning a monster is a sighting and a catch; if that changed the notebook, the project has unsaved work */
    const was = JSON.stringify(NRMonDex.progress(P, run));
    NRMonDex.sync(P, run);
    if (JSON.stringify(NRMonDex.progress(P, run)) !== was) monTouch();
    const pr = NRMonDex.progress(P, run), filter = MON_UI.dexFilter || 'all';
    const labels = { all: 'Every species', caught: 'Caught', seen: 'Seen or caught', unknown: 'Never seen' };
    wrap.append(el('h3', { style: 'margin:2px 0' }, '\ud83d\udcd6 The bestiary'),
        el('p', { class: 'hint' }, 'The whole roster as folklore: every species with the creature it is drawn from and its own field note. Meeting a wild monster in a battle marks it seen; catching one \u2014 or owning it from the start, a spark or a combine \u2014 marks it caught. The entries and the cryptids are edited on the Monsters tab, so the bestiary is always this project\u2019s own.'),
        el('div', { class: 'row wrap', style: 'align-items:center;gap:10px' },
            el('b', {}, pr.caught + ' / ' + pr.total + ' caught'),
            el('span', { class: 'hint' }, pr.seen + ' seen \u00b7 ' + pr.unknown + ' not met yet \u00b7 ' + pr.pct + '% complete'),
            el('div', { style: 'background:#161622;border:1px solid #333;border-radius:4px;width:220px;height:9px;overflow:hidden' },
                el('div', { style: 'width:' + pr.pct + '%;height:100%;background:#57c077' }))),
        el('div', { class: 'row wrap' },
            ...NRMonDex.FILTERS.map(id => el('button', { class: 'mini ' + (filter === id ? '' : 'alt'), onclick: () => { MON_UI.dexFilter = id; renderAll(); } },
                labels[id] + ' ' + NRMonDex.list(P, run, { filter: id }).length)),
            el('label', {}, 'Find ', el('input', { value: MON_UI.dexFind || '', placeholder: 'name, cryptid or a word from the note', style: 'width:220px', onchange: e => { MON_UI.dexFind = e.target.value; renderAll(); } })),
            el('button', { class: 'alt', onclick: () => { MON_UI.dexFind = ''; MON_UI.dexFilter = 'all'; renderAll(); } }, 'Clear')));
    const list = NRMonDex.list(P, run, { q: MON_UI.dexFind, filter: filter });
    wrap.append(el('p', { class: 'hint' }, list.length + ' of ' + m.monsters.length + ' species' + (MON_UI.dexFind ? ' matching \u201c' + MON_UI.dexFind + '\u201d' : '') + (filter !== 'all' ? ' \u00b7 ' + labels[filter].toLowerCase() : '') + '.'));
    if (list.length) {
        const grid = el('div', { style: 'display:grid;grid-template-columns:repeat(auto-fill,minmax(300px,1fr));gap:8px' });
        for (const e of list) grid.append(monDexCard(e));
        wrap.append(grid);
    } else wrap.append(el('p', { class: 'hint' }, 'Nothing in the dex matches that. Clear the search or pick another filter.'));
    wrap.append(el('p', { class: 'hint', style: 'margin-top:8px' }, 'The marks are saved with the project (P.mon.dex), so a new run and a reload of the file keep them: only \u201cSave project\u201d is needed. The roster, the cryptids and the entries themselves are saved in the project too.'));
    return wrap;
}
function monCareRun() {
    if (!MON_RUN || MON_RUN.project !== P) MON_RUN = { project: P, run: NRMonCare.newRun(P, 7) };
    return MON_RUN.run;
}
function monData() { return NRMon.normalize(P); }
function monTouch() { dirty = true; }
function monField(label, value, onchange, type) {
    const input = el('input', { type: type || 'text', value: value == null ? '' : value, style: 'width:110px', onchange: e => { onchange(type === 'number' ? +e.target.value : e.target.value); monTouch(); renderAll(); } });
    return el('label', {}, label + ' ', input);
}
function monSelect(label, value, options, onchange) {
    return el('label', {}, label + ' ', el('select', { onchange: e => { onchange(e.target.value); monTouch(); renderAll(); } },
        ...options.map(o => { const v = Array.isArray(o) ? o[0] : o, n = Array.isArray(o) ? o[1] : o; return el('option', Object.assign({ value: v }, String(value) === String(v) ? { selected: '' } : {}), n); })));
}
function monTypes() { return NRMonData.TYPES.map(t => [t.id, t.name]); }
function monWeatherOptions() { return (typeof NRMonWeather === 'undefined' ? [[0, 'Clear']] : NRMonWeather.kinds(P).map(k => [k.id, k.name])); }
function monWeatherOptionsAll() { return [[0, '(none)'], ...monWeatherOptions().filter(o => o[0] !== 0)]; }
/* a small drawing of a species, for the box grid and the party strip */
function monThumb(sp, size, mon) {
    const c = el('canvas', { width: size, height: size, style: 'background:#0d0d14;border-radius:4px;display:block;margin:0 auto' });
    if (typeof NRMonArt !== 'undefined' && sp) setTimeout(() => {
        const g = c.getContext('2d');
        g.fillStyle = '#0d0d14'; g.fillRect(0, 0, size, size);
        NRMonArt.draw(g, P, (mon && NRMonArt.look(P, mon)) || sp, { tier: 'gba', size: size - 6, x: 3, y: 3 });
    }, 0);
    return c;
}
function monSpeciesOf(id) { return monData().monsters.find(x => x.id === id) || monData().monsters[0]; }
/* one cell of the box grid: draws the monster, selects it, and moves a selection into an empty slot */
function monPcSlotView(run, b, s) {
    const mon = run.pc.boxes[b].slots[s] || null;
    const sp = mon ? monSpeciesOf(mon.species) : null;
    const on = MON_UI.box === b && MON_UI.slot === s;
    return el('div', {
        style: 'border:1px solid ' + (on ? '#5cc8cc' : '#26262e') + ';border-radius:6px;padding:4px;cursor:pointer;background:' + (mon ? '#15151f' : '#0f0f16'),
        onclick: () => {
            if (MON_UI.slot >= 0 && !mon) {
                const from = { box: MON_UI.box, slot: MON_UI.slot };
                if (!(from.box === b && from.slot === s)) NRMonPC.swap(P, run, from, { box: b, slot: s });
                MON_UI.slot = -1;
            } else { MON_UI.box = b; MON_UI.slot = mon ? s : -1; }
            monTouch(); renderAll();
        }
    }, s === 0 ? el('div', { class: 'hint', style: 'font-size:9px' }, '1') : '',
        mon ? monThumb(sp, 42, mon) : el('div', { style: 'height:42px;line-height:42px;color:#33333f;text-align:center' }, '\u00b7'),
        el('div', { class: 'hint', style: 'font-size:11px;text-align:center' }, mon ? sp.name : 'empty'),
        el('div', { class: 'hint', style: 'font-size:10px;text-align:center' }, mon ? ('lv' + mon.level + ' \u00b7 ' + (mon.hp | 0) + ' HP') : ''));
}
/* the world drawn at the chosen console's scale: a town is a square of its own map size */
function monWorldCanvas(con) {
    const c = el('canvas', { width: 640, height: 340, style: 'border:1px solid #333;border-radius:6px;max-width:100%;margin-top:8px' });
    setTimeout(() => {
        const g = c.getContext('2d'), m = monData(), areas = NRMonWorld.areas(P);
        g.fillStyle = '#0f0f16'; g.fillRect(0, 0, c.width, c.height);
        const towns = m.towns, xs = towns.map(t => t.x), ys = towns.map(t => t.y);
        const minX = Math.min(...xs), maxX = Math.max(...xs), minY = Math.min(...ys), maxY = Math.max(...ys);
        const sx = (c.width - 80) / Math.max(1, maxX - minX), sy = (c.height - 90) / Math.max(1, maxY - minY), k = Math.min(sx, sy);
        const at = t => ({ x: 40 + (t.x - minX) * k, y: 30 + (t.y - minY) * k });
        for (const r of m.routes) {
            const a = towns.find(t => t.id === r.from), b = towns.find(t => t.id === r.to);
            if (!a || !b) continue;
            const pa = at(a), pb = at(b);
            g.strokeStyle = '#42523f'; g.lineWidth = Math.max(2, Math.min(16, (r.w || 26) / 6));
            g.beginPath(); g.moveTo(pa.x, pa.y); g.lineTo(pb.x, pb.y); g.stroke();
        }
        for (const t of towns) {
            const p = at(t), w = Math.max(10, Math.min(56, (t.w || 24) * k / 18));
            g.fillStyle = '#c9b489'; g.fillRect(p.x - w / 2, p.y - w / 2, w, w);
            g.fillStyle = '#14141c'; g.font = '9px sans-serif'; g.fillText(t.name.slice(0, 11), p.x - w / 2 + 2, p.y + 2);
        }
        g.fillStyle = '#8a8fa3'; g.font = '10px sans-serif';
        g.fillText(con.name + ': ' + con.route[0] + ' x ' + con.route[1] + ' tiles a road \u00b7 ' + areas.length + ' areas \u00b7 ' + NRMonWorld.measure(P).tiles.toLocaleString() + ' tiles of world', 10, c.height - 10);
    }, 0);
    return c;
}
function monSpeciesList() { return monData().monsters.map(m => [m.id, m.id + '. ' + m.name]); }
/* a live preview of the selected species, drawn from the same shape and tint the consoles use */
function monPreviewCanvas(canvas, m) {
    const g = canvas.getContext('2d'), W = canvas.width, H = canvas.height;
    g.fillStyle = '#101018'; g.fillRect(0, 0, W, H);
    g.fillStyle = '#1d2a1d'; g.fillRect(0, H * .78, W, H * .22);
    if (typeof NRMonArt !== 'undefined') {
        const size = Math.min(H - 6, W - 8);
        NRMonArt.draw(g, P, m, { tier: 'pc', size: size, x: (W - size) / 2, y: (H - size) / 2 - 2 });
    }
    g.fillStyle = '#fff'; g.font = '10px sans-serif'; g.fillText(m.name, 8, 14);
    g.fillStyle = NRMonData.TYPES[m.t1].color; g.fillText(NRMonData.TYPES[m.t1].name + (m.t2 ? ' / ' + NRMonData.TYPES[m.t2].name : ''), 8, 27);
}
/* the same monster at each console's own detail level (kit/nrmon_art.js) */
function monConsoleStrip(sp) {
    const row = el('div', { class: 'row wrap', style: 'gap:6px;align-items:flex-end;margin-top:6px' });
    if (typeof NRMonArt === 'undefined') return row;
    for (const t of NRMonArt.TIERS) {
        const c = el('canvas', { width: t.px, height: t.px + 12, style: 'background:#101018;border:1px solid #2a2a38;border-radius:4px' });
        setTimeout(() => {
            const g = c.getContext('2d');
            g.fillStyle = '#101018'; g.fillRect(0, 0, c.width, c.height);
            NRMonArt.draw(g, P, sp, { tier: t.id, size: t.px });
            g.fillStyle = '#8a8fa3'; g.font = '9px sans-serif'; g.fillText(t.name.slice(0, 15), 3, c.height - 3);
        }, 0);
        row.append(c);
    }
    return row;
}
/* every look is data on the species: the selects edit P.mon.monsters[i].art */
function monArtFields(sp) {
    if (typeof NRMon === 'undefined') return [];
    if (!sp.art || typeof sp.art !== 'object') sp.art = NRMon.artDefaults(sp);
    const a = sp.art, F = NRMon.ART_FEATURES, out = [];
    for (const k of ['eyes', 'horns', 'wings', 'tail', 'limbs', 'pattern', 'mouth', 'aura']) out.push(monSelect(k.charAt(0).toUpperCase() + k.slice(1), a[k], F[k].map((n, i) => [i, n]), v => a[k] = +v));
    out.push(monSelect('Size', a.size, F.size.map((n, i) => [i, n]), v => a.size = +v));
    out.push(monSelect('Build', a.bulk, F.bulk.map((n, i) => [i, n]), v => a.bulk = +v));
    out.push(el('button', { class: 'alt', onclick: () => { Object.assign(a, { eyes: 1, mouth: 1, horns: 0, aura: 0, pattern: 1, size: 0 }); monTouch(); renderAll(); } }, '\\ud83e\\udd70 Cuter'));
    out.push(el('button', { class: 'alt', onclick: () => { Object.assign(a, { eyes: 3, mouth: 3, horns: 2, aura: 3, pattern: 4 }); monTouch(); renderAll(); } }, '\\ud83d\\ude08 Scarier'));
    out.push(el('button', { class: 'alt', onclick: () => { sp.art = NRMon.artDefaults(Object.assign({}, sp, { id: (sp.id * 31 + (Date.now() % 89)) })); monTouch(); renderAll(); } }, '\\ud83c\\udfb2 Surprise me'));
    return out;
}
async function monArtSheet() {
    if (typeof NRMonArt === 'undefined') return notify('The art module is not in this build of the studio.');
    const m = monData(), cols = 10, cell = 80, rows = Math.ceil(m.monsters.length / cols);
    const c = document.createElement('canvas'); c.width = cols * cell; c.height = rows * cell;
    const g = c.getContext('2d');
    m.monsters.forEach((s, i) => {
        const x = (i % cols) * cell, y = Math.floor(i / cols) * cell;
        g.fillStyle = (i % 2) ? '#15151f' : '#101018'; g.fillRect(x, y, cell, cell);
        NRMonArt.draw(g, P, s, { tier: 'gba', size: cell - 16, x: x + 6, y: y + 3 });
        g.fillStyle = '#8a8fa3'; g.font = '8px sans-serif'; g.fillText(s.id + ' ' + s.name, x + 3, y + cell - 3);
    });
    await download('hollow_chorus_monsters.png', bytesFromDataUrl(c.toDataURL('image/png')), 'image/png');
    notify('Saved a sheet of all ' + m.monsters.length + ' monsters at Game Boy Advance colour.');
}
function monTab(main) {
    const m = monData(), box = el('div', { class: 'pane' });
    const tabs = [['mon', 'Monsters'], ['town', 'Towns'], ['route', 'Routes'], ['hide', 'Hidden areas'], ['gate', 'Gates'], ['tr', 'Trainers'], ['story', 'Story'], ['love', 'Romance'], ['care', 'Care & training'], ['ranch', 'Ranch bench'], ['dex', 'Dex'], ['pc', 'PC boxes'], ['battle', 'Battle rules'], ['world', 'World'], ['export', 'Export & check']];
    box.append(el('h2', {}, '👾 Monsters: the collection RPG'),
        el('p', { class: 'hint' }, 'Hollow Chorus is one game on five consoles: Game Boy Color, Game Boy Advance, Nintendo DS, Nintendo 64 and PlayStation. 151 species, eight towns, sixteen roads, four places nobody maps, gates that hold you back until a crest or a key item, and a story in twelve beats. Change anything below and every console build follows.'),
        el('p', { class: 'hint' }, 'The roster is a cryptid bestiary in the genre\u2019s clothes: every species is built on a creature people already report seeing \u2014 Mothman, the Hodag, the Jackalope, the Jersey Devil, the Fresno Nightcrawler, the Mongolian Death Worm \u2014 with its own dex entry and an \u201cInspired by\u201d line you can change.'),
        el('p', { class: 'hint' }, 'Care & training is the raising layer the genre grew on: Monster Rancher \u2019s weekly drills, fatigue, stress, lifespan, loyalty and combining; Robopon \u2019s parts, software slots and battery sparking; Pokémon \u2019s own damage, catch and evolution maths. Cartridges carry the collection and battle game; the ranch bench plays the raising game with the same numbers.'),
        el('div', { class: 'row wrap' }, ...tabs.map(([id, name]) => el('button', { class: 'mini ' + (MON_UI.tab === id ? '' : 'alt'), onclick: () => { MON_UI.tab = id; renderAll(); } }, name))),
        el('div', { class: 'row wrap' }, monField('Title', m.title, v => { m.title = v; P.meta = P.meta || {}; P.meta.title = v; }), monField('Author', m.author, v => m.author = v),
            monField('Player', m.player, v => { m.player = v; }), monSelect('Player is a', m.gender || 'f', [['f', 'Girl'], ['m', 'Boy']], v => m.gender = v), monField('Dex goal', m.dexGoal, v => m.dexGoal = v, 'number'), monField('Start money', m.money, v => m.money = v, 'number'),
            el('button', { class: 'alt', onclick: () => monArtSheet() }, '\ud83d\uddbc Art sheet'),
            monSelect('Start town', m.startTown, m.towns.map(t => [t.id, t.name]), v => m.startTown = +v)));
    const body = el('div');
    box.append(body);

    if (MON_UI.tab === 'mon') {
        if (MON_UI.sel >= m.monsters.length) MON_UI.sel = 0;
        const sp = m.monsters[MON_UI.sel];
        const cv = el('canvas', { width: 220, height: 130, style: 'border:1px solid #333;border-radius:6px;max-width:100%' });
        setTimeout(() => monPreviewCanvas(cv, sp), 0);
        body.append(el('div', { class: 'row wrap', style: 'align-items:flex-start;gap:10px' },
            el('div', { class: 'row wrap', style: 'max-width:430px' },
                monSelect('Species', sp.id, monSpeciesList(), v => { MON_UI.sel = +v - 1; }),
                el('button', { class: 'alt', onclick: () => { MON_UI.sel = (MON_UI.sel + 1) % m.monsters.length; renderAll(); } }, 'Next ▸'),
                el('button', { class: 'alt', onclick: () => { m.monsters.push(Object.assign({}, sp, { id: Math.max(...m.monsters.map(x => x.id)) + 1, name: 'Newmon', evoTo: 0, evoLv: 0 })); MON_UI.sel = m.monsters.length - 1; monTouch(); renderAll(); } }, '+ New species'),
                monField('Name', sp.name, v => sp.name = v.slice(0, 9)),
                monSelect('Type 1', sp.t1, monTypes(), v => sp.t1 = +v), monSelect('Type 2', sp.t2, [[0, '(none)'], ...monTypes().slice(1)], v => sp.t2 = +v),
                monField('HP', sp.hp, v => sp.hp = v, 'number'), monField('Attack', sp.atk, v => sp.atk = v, 'number'), monField('Defence', sp.def, v => sp.def = v, 'number'), monField('Speed', sp.spd, v => sp.spd = v, 'number'),
                monField('Catch rate', sp.catch, v => sp.catch = v, 'number'),
                monSelect('Evolves into', sp.evoTo, [[0, '(never)'], ...monSpeciesList()], v => sp.evoTo = +v), monField('at level', sp.evoLv, v => sp.evoLv = v, 'number'),
                monSelect('Body plan', sp.shape, [[0, 'Blob (cute)'], [1, 'Quadruped'], [2, 'Bird'], [3, 'Insect'], [4, 'Serpent'], [5, 'Humanoid'], [6, 'Floating'], [7, 'Hulking'], [8, 'Crystal'], [9, 'Masked (creepy)']], v => sp.shape = +v),
                monSelect('Colour', sp.tint, Array.from({ length: 16 }, (_, i) => [i, 'Palette ' + (i + 1)]), v => sp.tint = +v),
                monField('Sp. Atk', sp.spa, v => sp.spa = v, 'number'), monField('Sp. Def', sp.sdef, v => sp.sdef = v, 'number'),
                monSelect('Ability', sp.ability, m.battle.abilities.map(a => [a.id, a.name]), v => sp.ability = +v),
                monSelect('Evolves by', sp.evoMethod || 'level', [['level', 'Level'], ['item', 'Item'], ['friend', 'Friendship']], v => sp.evoMethod = v),
                monField('Friendship needed', sp.evoFriend, v => sp.evoFriend = v, 'number'),
                monSelect('Evolution item', sp.evoItem, [[0, '(none)'], ...m.items.map(i => [i.id, i.name])], v => sp.evoItem = +v),
                monField('Inspired by', sp.cryptid || '', v => sp.cryptid = v.slice(0, 40)),
                ...monArtFields(sp),
                el('label', { style: 'display:block;width:100%' }, 'Dex lore ', el('textarea', { rows: 2, style: 'width:100%', oninput: e => { sp.lore = e.target.value; monTouch(); } }, sp.lore || '')),
                el('p', { class: 'hint' }, 'Inspired by is the cryptid the species is drawn from (Mothman, the Hodag, the Fresno Nightcrawler, the Mongolian Death Worm). It is stored with the species, shown in the species table below and written into the lore line above, so the folklore is never separate from the monster.')),
            el('div', {}, cv, monConsoleStrip(sp), el('p', { class: 'hint' }, 'The big picture is the full studio drawing; the row under it is the same monster at each console\u2019s own detail level, from the Game Boy Color\u2019s flat 4-colour silhouette up to the PC.'))));
        body.append(el('details', { style: 'margin-top:8px' }, el('summary', { class: 'hint' }, 'Species table (' + m.monsters.length + ')'),
            el('div', { style: 'max-height:220px;overflow:auto' }, el('table', { class: 'tbl' }, el('tr', {}, ...['#', 'Name', 'Type', 'HP', 'Atk', 'Def', 'Spd', 'Evolves', 'Inspired by'].map(h => el('th', {}, h))),
                ...m.monsters.map((s, i) => el('tr', { onclick: () => { MON_UI.sel = i; renderAll(); }, style: 'cursor:pointer' }, el('td', {}, String(s.id)), el('td', {}, s.name), el('td', {}, NRMonData.TYPES[s.t1].name + (s.t2 ? '/' + NRMonData.TYPES[s.t2].name : '')), el('td', {}, String(s.hp)), el('td', {}, String(s.atk)), el('td', {}, String(s.def)), el('td', {}, String(s.spd)), el('td', {}, s.evoTo ? 'lv' + s.evoLv : '—'), el('td', {}, s.cryptid || '—')))))));
        if (typeof NRMonBattle !== 'undefined') {
            if (!Array.isArray(sp.learn) || !sp.learn.length) sp.learn = NRMonBattle.learnset(P, sp).map(e => ({ lv: e.lv, move: e.move }));
            body.append(el('details', { style: 'margin-top:8px' },
                el('summary', { class: 'hint' }, 'Learnset: when ' + sp.name + ' learns which move (' + sp.learn.length + ')'),
                ...sp.learn.map((e, i) => el('div', { class: 'row wrap' },
                    monField('Level', e.lv, v => e.lv = v, 'number'),
                    monSelect('Move', e.move, m.moves.map(mv => [mv.id, mv.name]), v => e.move = +v),
                    el('button', { class: 'alt', onclick: () => { sp.learn.splice(i, 1); monTouch(); renderAll(); } }, 'Remove'))),
                el('button', { class: 'alt', onclick: () => { sp.learn.push({ lv: Math.min(100, (sp.learn.length ? sp.learn[sp.learn.length - 1].lv : 0) + 8), move: m.moves[0].id }); monTouch(); renderAll(); } }, '+ Learn level'),
                el('p', { class: 'hint' }, 'A monster keeps four moves. When all four slots are full a new move replaces the weakest one.')));
        }
    }

    if (MON_UI.tab === 'town') {
        body.append(el('p', { class: 'hint' }, 'Eight towns, each with its own leader, shop stock and crest. The leader id points into the trainer table.'));
        for (const t of m.towns) body.append(el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:6px 0' },
            el('b', { style: 'min-width:120px' }, t.id + '. ' + t.name),
            monField('Name', t.name, v => t.name = v.slice(0, 13)),
            monSelect('Theme', t.theme, NRMon.THEME_NAMES || [[1, 'Town'], [2, 'Port'], [3, 'Mine'], [4, 'Cliff'], [5, 'Snow'], [6, 'Swamp'], [7, 'League']], v => t.theme = +v),
            monField('Leader id', t.leader, v => t.leader = v, 'number'), monField('Shop tier', t.shop, v => t.shop = v, 'number'),
            monSelect('Gym type', t.gymType, monTypes().slice(1), v => t.gymType = +v), monField('Crest', t.crest, v => t.crest = v),
            (() => { const tr = m.trainers.find(x => x.id === t.leader); return el('div', { class: 'hint', style: 'width:100%' }, tr ? tr.name + ': ' + (tr.bio || 'no story yet') : 'No leader set for this town.'); })()));
    }
    if (MON_UI.tab === 'route') {
        body.append(el('p', { class: 'hint' }, 'Sixteen roads. "From" and "To" are town ids; the gate is the record that can block the road. Encounter rows are species id, lowest level and highest level.'));
        for (const r of m.routes) body.append(el('details', { style: 'border-bottom:1px solid #26262e;padding:4px 0' }, el('summary', {}, r.id + '. ' + r.name + ' · gate ' + (r.gate || '—')),
            el('div', { class: 'row wrap' }, monField('Name', r.name, v => r.name = v.slice(0, 13)), monField('From', r.from, v => r.from = v, 'number'), monField('To', r.to, v => r.to = v, 'number'), monField('Gate', r.gate, v => r.gate = v, 'number'),
                monSelect('Theme', r.theme, NRMon.THEME_NAMES || [[8, 'Meadow']], v => r.theme = +v),
                monSelect('Weather', r.weather == null ? '' : r.weather, [['', '(region default)'], ...monWeatherOptions().filter(o => o[0] !== 0)], v => r.weather = v === '' ? null : +v)),
            ...(r.enc || []).map((e, i) => el('div', { class: 'row wrap' }, monSelect('Species', e.species, monSpeciesList(), v => e.species = +v), monField('min lv', e.lv, v => e.lv = v, 'number'), monField('max lv', e.maxLv, v => e.maxLv = v, 'number'),
                el('button', { class: 'alt', onclick: () => { r.enc.splice(i, 1); monTouch(); renderAll(); } }, 'Remove'))),
            el('button', { class: 'alt', onclick: () => { r.enc = r.enc || []; r.enc.push({ species: 1, lv: 5, maxLv: 7 }); monTouch(); renderAll(); } }, '+ Encounter'),
            el('p', { class: 'hint' }, 'Trainer ids: ' + (r.trainers || []).join(', ')),
            typeof NRMonTM === 'undefined' ? '' : el('p', { class: 'hint' }, 'TM on this road: ' + (NRMonTM.forRoute(P, r.id).map(t => t.name + ' (' + (NRMonTM.moveOf(P, t) || {}).name + ')').join(', ') || 'none'))));
    }
    if (MON_UI.tab === 'hide') {
        body.append(el('p', { class: 'hint' }, 'Four places nobody maps. Each hides behind a gate and ends with a guardian species.'));
        for (const h of m.hidden) body.append(el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:6px 0' },
            el('b', { style: 'min-width:120px' }, h.id + '. ' + h.name),
            monField('Name', h.name, v => h.name = v.slice(0, 13)), monField('Gate', h.gate, v => h.gate = v, 'number'),
            monSelect('Guardian', h.guardian, monSpeciesList(), v => h.guardian = +v),
            el('label', { style: 'width:100%' }, 'Lore ', el('input', { value: h.lore || '', style: 'width:70%', onchange: e => { h.lore = e.target.value; monTouch(); } }))));
    }
    if (MON_UI.tab === 'gate') {
        body.append(el('p', { class: 'hint' }, 'A gate opens when the player has the crest count and the key item. Key items come from the story as crests are won.'));
        for (const g of m.gates) body.append(el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:6px 0' },
            el('b', { style: 'min-width:120px' }, g.id + '. ' + g.name),
            monField('Crests needed', g.crest, v => g.crest = v, 'number'),
            monSelect('Key item', g.flag, [[0, '(none)'], ...m.items.map(i => [i.id, i.id + '. ' + i.name])], v => g.flag = +v),
            el('label', { style: 'width:100%' }, 'Message ', el('input', { value: g.msg || '', style: 'width:70%', onchange: e => { g.msg = e.target.value; monTouch(); } }))));
    }
    if (MON_UI.tab === 'tr') {
        body.append(el('p', { class: 'hint' }, 'Leaders, the rival, route trainers and the Hollow Choir. Team rows are species id and level.'));
        for (const t of m.trainers) body.append(el('details', { style: 'border-bottom:1px solid #26262e;padding:4px 0' }, el('summary', {}, t.id + '. ' + t.name + ' (' + t.cls + ')'),
            el('div', { class: 'row wrap' }, monField('Name', t.name, v => t.name = v.slice(0, 10)), monField('Class', t.cls, v => t.cls = v), monField('Reward', t.reward, v => t.reward = v, 'number'), monField('AI', t.ai, v => t.ai = v, 'number')),
            ...(t.team || []).map((x, i) => el('div', { class: 'row wrap' }, monSelect('Species', x.species, monSpeciesList(), v => x.species = +v), monField('Level', x.lv, v => x.lv = v, 'number'),
                el('button', { class: 'alt', onclick: () => { t.team.splice(i, 1); monTouch(); renderAll(); } }, 'Remove'))),
            el('button', { class: 'alt', onclick: () => { t.team = t.team || []; t.team.push({ species: 1, lv: 5 }); monTouch(); renderAll(); } }, '+ Monster'),
            el('div', { class: 'row wrap' }, el('label', { style: 'flex:1' }, 'Before ', el('input', { value: t.before || '', style: 'width:90%', onchange: e => { t.before = e.target.value; monTouch(); } })),
                el('label', { style: 'flex:1' }, 'After ', el('input', { value: t.after || '', style: 'width:90%', onchange: e => { t.after = e.target.value; monTouch(); } }))),
            el('label', { style: 'display:block;width:100%', class: 'hint' }, 'Background story ', el('textarea', { rows: 2, style: 'width:100%', onchange: e => { t.bio = e.target.value; monTouch(); renderAll(); } }, t.bio || ''))));
    }
    if (MON_UI.tab === 'story') {
        body.append(el('p', { class: 'hint' }, 'Twelve beats. The flag number is the progression bit the engines set; "kind" picks where it shows (intro, crest, rival, villain, league, clear, postgame).'));
        body.append(el('h3', {}, 'The world before the game'), el('p', { class: 'hint' }, 'The history the game is set after: the golden era, the decade-long resource war, the men it took, and the Link Co. factory whose robots took the work. These blocks are read by the story and by the dex\u2019s lore panel.'),
            ...(m.lore || []).map((b, i) => el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:6px 0' },
                el('b', { style: 'min-width:32px' }, String(b.id)),
                monField('Title', b.title, v => b.title = v.slice(0, 24)),
                el('label', { style: 'flex:1' }, el('input', { value: b.text || '', style: 'width:100%', onchange: e => { b.text = e.target.value; monTouch(); } })),
                el('button', { class: 'alt', onclick: () => { m.lore.splice(i, 1); monTouch(); renderAll(); } }, 'Remove'))),
            el('button', { class: 'alt', onclick: () => { m.lore.push({ id: Math.max(0, ...m.lore.map(x => x.id)) + 1, title: 'New chapter', text: '' }); monTouch(); renderAll(); } }, '+ History block'),
            el('h3', { style: 'margin-top:10px' }, 'Story beats'));
        for (const s of m.story) body.append(el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:6px 0' },
            el('b', { style: 'min-width:32px' }, String(s.id)),
            monField('Flag', s.flag, v => s.flag = v, 'number'),
            monSelect('Kind', s.kind, Object.keys(NRMon.KIND).filter(k => k !== 'none'), v => s.kind = v),
            el('label', { style: 'flex:1' }, el('input', { value: s.text || '', style: 'width:100%', onchange: e => { s.text = e.target.value; monTouch(); } }))));
    }
    if (MON_UI.tab === 'love') {
        body.append(el('p', { class: 'hint' }, 'Nobody in the game mentions this. Once you have beaten the number of gyms below, every NPC of the opposite gender quietly gets a relationship meter: talking, gifts and battles fill it, and at the top you can ask them to be your girlfriend or boyfriend. After that they talk about their own life, give you tips and cheer you on. All of it is data here - the player\u2019s gender, each NPC\u2019s gender, the words they say and every number.'));
        if (typeof NRMonRomance === 'undefined') body.append(el('p', { class: 'hint' }, 'The romance module is not in this build of the studio.'));
        else {
            const run = monCareRun(), c = m.romance, v = NRMonRomance.verify(P);
            const gyms = NRMonRomance.gyms(P, run), need = Math.max(0, c.unlockGyms | 0), open = gyms >= need;
            const max = Math.max(1, c.max | 0), askAt = c.askAt | 0;
            body.append(el('div', {}, ...v.checks.map(ch => el('div', { class: 'row', style: 'padding:1px 0' },
                el('span', { style: 'width:18px' }, { pass: '\u2705', warn: '\u26a0\ufe0f', fail: '\u274c' }[ch.status] || '\u2022'),
                el('b', { style: 'margin-right:8px' }, ch.label), el('span', { class: 'hint' }, ch.detail)))));
            body.append(el('h3', {}, 'Rules'),
                el('div', { class: 'row wrap' },
                    monField('Gyms before it opens', c.unlockGyms, x => c.unlockGyms = x, 'number'),
                    monField('Meter full at', c.max, x => c.max = x, 'number'),
                    monField('Can ask at', c.askAt, x => c.askAt = x, 'number'),
                    monField('Talk adds', c.talkGain, x => c.talkGain = x, 'number'),
                    monField('Battle adds', c.battleGain, x => c.battleGain = x, 'number'),
                    monField('Gift adds', c.giftGain, x => c.giftGain = x, 'number'),
                    monField('Gift costs', c.giftCost, x => c.giftCost = x, 'number'),
                    monSelect('Player is a', m.gender || 'f', [['f', 'Girl'], ['m', 'Boy']], x => m.gender = x),
                    el('label', {}, el('input', { type: 'checkbox', checked: c.onlyOpposite ? '' : null, onchange: e => { c.onlyOpposite = e.target.checked; monTouch(); renderAll(); } }), ' only the opposite gender')));
            body.append(el('h3', {}, open ? 'Open: ' + gyms + ' gyms beaten' : 'Locked: ' + gyms + ' of ' + need + ' gyms'),
                el('p', { class: 'hint' }, open
                    ? 'Every ' + (m.gender === 'm' ? 'girl' : 'boy') + ' below has a meter now. Fill it to ' + askAt + ' and ask.'
                    : 'Win ' + Math.max(0, need - gyms) + ' more gym battle' + (Math.max(0, need - gyms) === 1 ? '' : 's') + ' and the meters appear on their own, with no announcement.'),
                el('div', { class: 'row wrap' }, ...m.trainers.filter(t => /^(Leader|Champion)\b/i.test(t.name)).map(t => el('button', { class: 'alt', onclick: () => monBattleStart('trainer', t.id) }, '\u2694 ' + t.name))));
            const partner = NRMonRomance.partner(P, run);
            if (partner) body.append(el('div', { style: 'border:1px solid #5a3d5a;border-radius:8px;padding:8px;margin-top:8px;background:#181018' },
                el('b', {}, 'You and ' + partner.name + ' (' + NRMonRomance.romanceWord(P, partner) + ')'),
                el('p', { class: 'hint' }, partner.dating),
                el('p', {}, 'Tip: ' + partner.tip),
                el('p', { style: 'font-style:italic' }, '\u201c' + partner.cheer + '\u201d'),
                el('p', { class: 'hint' }, 'The tip shows on the Ranch bench; the encouragement shows after a won battle.')));
            else body.append(el('p', { class: 'hint' }, 'Not seeing anyone yet.'));
            body.append(el('h3', {}, 'People you can get to know'));
            for (const tr of m.trainers) {
                const can = NRMonRomance.eligible(P, tr), meter = NRMonRomance.meter(P, run, tr.id);
                const pct = Math.round(meter / max * 100);
                const bar = el('div', { style: 'background:#161622;border:1px solid #333;border-radius:4px;width:120px;height:9px;overflow:hidden;align-self:center' },
                    el('div', { style: 'width:' + pct + '%;height:100%;background:#d67bd6' }));
                body.append(el('details', { style: 'border-bottom:1px solid #26262e;padding:4px 0' },
                    el('summary', {}, tr.id + '. ' + tr.name + ' \u00b7 ' + (tr.gender === 'm' ? 'boy' : tr.gender === 'f' ? 'girl' : 'no gender') + (can ? ' \u00b7 meter ' + meter + '/' + max : ' \u00b7 not available')),
                    el('div', { class: 'row wrap' },
                        monSelect('Gender', tr.gender || '', [['', '(none)'], ['f', 'Girl'], ['m', 'Boy']], x => tr.gender = x),
                        can ? bar : el('span', { class: 'hint' }, 'Not of the opposite gender.'),
                        can && open && !partner ? el('button', { class: 'alt', onclick: () => { const r2 = NRMonRomance.talk(P, run, tr.id); notify(r2.ok ? tr.name + ': ' + r2.meter + '/' + max : r2.reason); monTouch(); renderAll(); } }, c.talkLabel + ' +' + c.talkGain) : '',
                        can && open && !partner ? el('button', { class: 'alt', onclick: () => { const r2 = NRMonRomance.gift(P, run, tr.id); notify(r2.ok ? 'Gift given: ' + r2.meter + '/' + max + ' (-' + r2.price + ' gold)' : r2.reason); monTouch(); renderAll(); } }, c.giftLabel + ' (' + c.giftCost + 'g)') : '',
                        can && open && !partner ? el('button', { class: 'go', onclick: () => { const r2 = NRMonRomance.ask(P, run, tr.id); notify(r2.ok ? 'You ask ' + tr.name + ' to be your ' + NRMonRomance.romanceWord(P, tr) + '. They say yes.' : r2.reason); monTouch(); renderAll(); } }, 'Ask to be your ' + (tr.gender === 'f' ? 'girlfriend' : 'boyfriend')) : '',
                        partner && partner.id === tr.id ? el('span', { class: 'hint' }, 'With you.') : ''),
                    el('div', { class: 'row wrap' },
                        el('label', { style: 'flex:1' }, 'About their life ', el('input', { value: tr.dating || '', style: 'width:100%', onchange: e => { tr.dating = e.target.value; monTouch(); } })),
                        el('label', { style: 'flex:1' }, 'Tip ', el('input', { value: tr.tip || '', style: 'width:100%', onchange: e => { tr.tip = e.target.value; monTouch(); } }))),
                    el('label', { style: 'display:block;width:100%' }, 'Encouragement ', el('input', { value: tr.cheer || '', style: 'width:100%', onchange: e => { tr.cheer = e.target.value; monTouch(); } }))));
            }
            body.append(el('p', { class: 'hint' }, 'The meter and the relationship belong to the live run on the Ranch bench, not to the project: a new run starts before any of it. The genders, lines and numbers are saved with the project.'));
        }
    }
    if (MON_UI.tab === 'care') {
        const c = m.care, R = c.rules, statOpts = (typeof NRMonCare !== 'undefined' ? NRMonCare.STATS : ['hp', 'atk', 'def', 'spd']).map(k => [k, ({ hp: 'HP', atk: 'Attack', def: 'Defence', spd: 'Speed' })[k]]);
        body.append(el('p', { class: 'hint' }, 'Everything here is played on the Ranch bench and stored with the project. Drills, parts, batteries, recipes and prizes are all data: add, rename, renumber or remove a row and the bench follows.'));
        if (typeof NRMonCare === 'undefined') body.append(el('p', { class: 'hint' }, 'The care module is not in this build of the studio.'));
        else {
            const v = NRMonCare.verify(P);
            body.append(el('div', {}, ...v.checks.map(ch => el('div', { class: 'row', style: 'padding:1px 0' },
                el('span', { style: 'width:18px' }, { pass: '✅', warn: '⚠️', fail: '❌' }[ch.status] || '•'),
                el('b', { style: 'margin-right:8px' }, ch.label), el('span', { class: 'hint' }, ch.detail)))));
        }
        body.append(el('h3', {}, 'Rules'),
            el('div', { class: 'row wrap' },
                monSelect('Training style', c.style, c.styles.map((n, i) => [i, n]), x => c.style = +x),
                monField('Life (weeks)', R.lifeStart, x => R.lifeStart = x, 'number'),
                monField('Safe stress line', R.lifeLossAt, x => R.lifeLossAt = x, 'number'),
                monField('Extra weeks per', R.lifeLossPer, x => R.lifeLossPer = x, 'number'),
                monField('Stress weight', R.stressWeight, x => R.stressWeight = x, 'number'),
                monField('Rest fatigue', R.restFatigue, x => R.restFatigue = x, 'number'),
                monField('Rest stress', R.restStress, x => R.restStress = x, 'number'),
                monField('Combining inherits %', Math.round(R.combineInherit * 100), x => R.combineInherit = x / 100, 'number'),
                monField('Combining keeps level %', Math.round(R.combineKeep * 100), x => R.combineKeep = x / 100, 'number'),
                monField('Spark level', R.sparkLevel, x => R.sparkLevel = x, 'number'),
                monField('Tournament fee', R.tournamentFee, x => R.tournamentFee = x, 'number'),
                monSelect('Dud species', c.fallbackSpecies, monSpeciesList(), x => c.fallbackSpecies = +x)));
        body.append(el('h3', {}, 'Drills'), el('p', { class: 'hint' }, 'Light drills raise one stat. A drill with a stat in \u201cCosts\u201d is a heavy drill: it takes that much back. Fatigue and stress are what shorten a life.'),
            el('div', { style: 'max-height:280px;overflow:auto' }, ...c.drills.map(d => el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:4px 0' },
                monField('Name', d.name, x => d.name = x.slice(0, 10)), monSelect('Trains', d.stat, statOpts, x => d.stat = x),
                monField('Gain', d.gain, x => d.gain = x, 'number'), monField('Fatigue', d.fatigue, x => d.fatigue = x, 'number'),
                monField('Stress', d.stress, x => d.stress = x, 'number'),
                monSelect('Costs', d.drop || '', [['', '(nothing)'], ...statOpts], x => d.drop = x),
                monField('By', d.dropAmt, x => d.dropAmt = x, 'number'),
                el('button', { class: 'alt', onclick: () => { c.drills.splice(c.drills.indexOf(d), 1); monTouch(); renderAll(); } }, 'Remove')))),
            el('button', { class: 'alt', onclick: () => { c.drills.push({ id: Math.max(0, ...c.drills.map(x => x.id)) + 1, name: 'Drill', stat: 'hp', gain: 3, cost: 12, fatigue: 8, stress: 3, drop: '', dropAmt: 0 }); monTouch(); renderAll(); } }, '+ Drill'));
        body.append(el('h3', {}, 'Parts and software'), el('p', { class: 'hint' }, 'A part is worn: it adds stats and holds that many extra moves (software) from the move table and the species\u2019 own pool.'),
            el('p', { class: 'hint' }, 'A fitted part also changes how the monster looks: its eyes, horns, wings, aura, pattern and palette, plus an accessory. Leave a look field on \u201c(keep)\u201d to use the species\u2019 own. Its ability only works while the part is worn.'),
            el('div', { style: 'max-height:420px;overflow:auto' }, ...c.parts.map(p => {
                const lookOpts = k => [[-1, '(keep)'], ...((NRMon.ART_FEATURES || {})[k] || ['none']).map((n, i) => [i, n])];
                return el('details', { style: 'border-bottom:1px solid #26262e;padding:4px 0' },
                    el('summary', {}, p.id + '. ' + p.name + ' \u00b7 atk+' + p.atk + ' def+' + p.def + ' spd+' + p.spd + ' \u00b7 ' + p.slots + ' software' + (p.ability ? ' \u00b7 ' + ((m.battle.abilities.find(a => a.id === p.ability) || {}).name || 'ability') : '')),
                    el('div', { class: 'row wrap' },
                        monField('Name', p.name, x => p.name = x.slice(0, 10)), monField('Atk', p.atk, x => p.atk = x, 'number'),
                        monField('Def', p.def, x => p.def = x, 'number'), monField('Spd', p.spd, x => p.spd = x, 'number'),
                        monField('Software slots', p.slots, x => p.slots = x, 'number'), monField('Price', p.price, x => p.price = x, 'number'),
                        monSelect('Ability while worn', p.ability || 0, [[0, '(none: use the species\u2019 ability)'], ...m.battle.abilities.map(a => [a.id, a.name])], x => p.ability = +x),
                        monSelect('Accessory', p.mark || '', [['', '(none)'], ['plate', 'Shoulder plates'], ['ring', 'Ring'], ['visor', 'Visor'], ['crown', 'Crown']], x => p.mark = x)),
                    el('div', { class: 'row wrap' },
                        monSelect('Eyes', p.look.eyes, lookOpts('eyes'), x => p.look.eyes = +x),
                        monSelect('Horns', p.look.horns, lookOpts('horns'), x => p.look.horns = +x),
                        monSelect('Wings', p.look.wings, lookOpts('wings'), x => p.look.wings = +x),
                        monSelect('Aura', p.look.aura, lookOpts('aura'), x => p.look.aura = +x),
                        monSelect('Pattern', p.look.pattern, lookOpts('pattern'), x => p.look.pattern = +x),
                        monSelect('Palette', p.look.tint, [[-1, '(keep)'], ...Array.from({ length: 16 }, (_, i) => [i, 'Palette ' + (i + 1)])], x => p.look.tint = +x)),
                    el('div', { class: 'row wrap' },
                        el('button', { class: 'alt', onclick: () => { c.parts.splice(c.parts.indexOf(p), 1); monTouch(); renderAll(); } }, 'Remove part')));
            })),
            el('button', { class: 'alt', onclick: () => { c.parts.push({ id: Math.max(0, ...c.parts.map(x => x.id)) + 1, name: 'Part', atk: 2, def: 0, spd: 0, slots: 1, price: 200, ability: 0, mark: '', look: { eyes: -1, horns: -1, wings: -1, aura: -1, pattern: -1, tint: -1 } }); monTouch(); renderAll(); } }, '+ Part'));
        body.append(el('h3', {}, 'Sparking'), el('p', { class: 'hint' }, 'Two batteries make a monster (Robopon 2). An unlisted pair wakes the dud species.'),
            el('div', { style: 'max-height:200px;overflow:auto' }, ...c.sparks.map(s => el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:4px 0' },
                monSelect('Battery', s.a, c.batteries.map(b => [b.id, b.name]), x => s.a = +x),
                monSelect('+', s.b, c.batteries.map(b => [b.id, b.name]), x => s.b = +x),
                monSelect('=' , s.species, monSpeciesList(), x => s.species = +x),
                el('button', { class: 'alt', onclick: () => { c.sparks.splice(c.sparks.indexOf(s), 1); monTouch(); renderAll(); } }, 'Remove')))),
            el('button', { class: 'alt', onclick: () => { c.sparks.push({ a: c.batteries[0].id, b: c.batteries[0].id, species: 1 }); monTouch(); renderAll(); } }, '+ Recipe'));
        body.append(el('h3', {}, 'Combining'), el('p', { class: 'hint' }, 'Two monsters combine into a child (Monster Rancher). An unlisted pair keeps the first parent\u2019s line.'),
            el('div', { style: 'max-height:200px;overflow:auto' }, ...c.combines.map(s => el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:4px 0' },
                monSelect('Parent', s.a, monSpeciesList(), x => s.a = +x),
                monSelect('+', s.b, monSpeciesList(), x => s.b = +x),
                monSelect('= child', s.species, monSpeciesList(), x => s.species = +x),
                el('button', { class: 'alt', onclick: () => { c.combines.splice(c.combines.indexOf(s), 1); monTouch(); renderAll(); } }, 'Remove')))),
            el('button', { class: 'alt', onclick: () => { c.combines.push({ a: 1, b: 1, species: 1 }); monTouch(); renderAll(); } }, '+ Recipe'));
        body.append(el('h3', {}, 'Tournaments'), el('p', { class: 'hint' }, 'Each rank is three fights at that level. Winning pays the prize and opens the next rank.'),
            el('div', { style: 'max-height:240px;overflow:auto' }, ...c.ranks.map(r => el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:4px 0' },
                monField('Name', r.name, x => r.name = x.slice(0, 14)), monField('Foe level', r.level, x => r.level = x, 'number'),
                monField('Fee', r.fee, x => r.fee = x, 'number'), monField('Prize', r.prize, x => r.prize = x, 'number'),
                ...(r.species || []).slice(0, 3).map((sp, i) => monSelect('Foe ' + (i + 1), sp, monSpeciesList(), x => r.species[i] = +x)),
                el('button', { class: 'alt', onclick: () => { c.ranks.splice(c.ranks.indexOf(r), 1); monTouch(); renderAll(); } }, 'Remove')))),
            el('button', { class: 'alt', onclick: () => { c.ranks.push({ id: Math.max(0, ...c.ranks.map(x => x.id)) + 1, name: 'Cup', level: 20, fee: 80, prize: 1200, species: [1, 2, 3] }); monTouch(); renderAll(); } }, '+ Rank'));
    }
    if (MON_UI.tab === 'ranch') {
        if (typeof NRMonCare === 'undefined') { body.append(el('p', { class: 'hint' }, 'The care module is not in this build of the studio.')); }
        else {
            const run = monCareRun(), rules = m.care.rules;
            const idx = Math.min(MON_UI.party | 0, Math.max(0, run.party.length - 1)); MON_UI.party = idx;
            const mon = run.party[idx];
            body.append(el('p', { class: 'hint' }, 'A week at a time, like a ranch game: train, rest, feed, equip, spark, combine, fight and enter tournaments. Lifespan only moves forward, so a monster trained hard has fewer weeks left. This bench uses the project\u2019s own species, moves, items and numbers.'));
            body.append(el('div', { class: 'row wrap' }, ...run.party.map((p, i) => el('button', { class: 'mini ' + (i === idx ? '' : 'alt'), onclick: () => { MON_UI.party = i; renderAll(); } }, 'Party ' + (i + 1) + ': ' + NRMonCare.name(P, p.species) + ' lv' + p.level)),
                el('button', { class: 'alt', onclick: () => { MON_RUN = null; renderAll(); } }, 'New run'),
                el('button', { class: 'alt', onclick: () => { MON_UI.tab = 'dex'; MON_UI.dexFind = ''; MON_UI.dexFilter = 'all'; renderAll(); } }, '\ud83d\udcd6 Open the dex')));
            if (mon) {
                const part = NRMonCare.part(P, mon.part);
                body.append(el('div', { class: 'row wrap', style: 'gap:10px' },
                    el('b', {}, NRMonCare.name(P, mon.species) + ' lv' + mon.level),
                    el('span', {}, 'HP ' + mon.hp + '/' + mon.maxhp), el('span', {}, 'ATK ' + mon.atk), el('span', {}, 'DEF ' + mon.def), el('span', {}, 'SPD ' + mon.spd),
                    el('span', { class: 'hint' }, 'EXP ' + mon.exp + '/' + (mon.level * 24) + ' \u00b7 part ' + (part ? part.name : 'none') + ' \u00b7 software ' + (mon.software || []).length + '/' + (part ? part.slots : 0))));
                body.append(el('div', { class: 'row wrap' },
                    el('b', {}, 'Fatigue ' + mon.fatigue + ' \u00b7 Stress ' + mon.stress + ' \u00b7 Life ' + mon.life + ' weeks \u00b7 Loyalty ' + mon.loyalty),
                    el('span', { class: 'hint' }, NRMonCare.condition(P, mon) + ' (life index ' + NRMonCare.lifeIndex(P, mon) + '; the safe line is ' + rules.lifeLossAt + ')' )));
                body.append(el('div', { class: 'row wrap' },
                    ...m.care.drills.map(d => el('button', { class: 'alt', onclick: () => { NRMonCare.train(P, run, idx, d.id); monTouch(); renderAll(); } },
                        d.name + ' +' + d.gain + ' ' + ({ hp: 'HP', atk: 'ATK', def: 'DEF', spd: 'SPD' })[d.stat] + (d.drop ? ' \u2212' + d.dropAmt : '') + ' (' + d.fatigue + 'f)')),
                    el('button', { onclick: () => { NRMonCare.rest(P, run, idx); renderAll(); } }, 'Rest a week'),
                    el('button', { class: 'alt', onclick: () => { const it = (m.items || []).find(i => i.kind === 1); if (it) NRMonCare.feed(P, run, idx, it.id); renderAll(); } }, 'Feed'),
                    el('button', { class: 'alt', onclick: () => { const p = m.care.parts.find(x => (run.parts[x.id] || 0) > 0); if (p) NRMonCare.equip(P, run, idx, p.id); renderAll(); } }, 'Equip a part'),
                    el('button', { class: 'alt', onclick: () => { const mv = (m.moves || [])[0]; if (mv) NRMonCare.install(P, run, idx, mv.id); renderAll(); } }, 'Install software'),
                    el('button', { class: 'alt', onclick: () => { const enc = (m.routes[0] && m.routes[0].enc) || []; const e = enc[0] || { species: 1, lv: 5 }; const ball = (m.items || []).find(i => i.kind === 0); NRMonCare.encounter(P, run, idx, { species: e.species, level: e.lv || 5 }, { ballId: ball && ball.id, catchBelow: .4 }); monTouch(); renderAll(); } }, 'Battle a wild monster'),
                    el('button', { onclick: () => { NRMonCare.tournament(P, run, idx); monTouch(); renderAll(); } }, 'Enter the ' + (((m.care.ranks[run.rank] || {}).name) || 'tournament'))));
            }
            body.append(el('div', { class: 'row wrap' }, ...m.care.batteries.map(b => el('span', { class: 'hint' }, b.name + ' \u00d7' + (run.battery[b.id] || 0)))),
                el('div', { class: 'row wrap' },
                    el('button', { class: 'alt', onclick: () => { const bs = m.care.batteries.filter(b => (run.battery[b.id] || 0) > 0); if (bs.length) NRMonCare.spark(P, run, bs[0].id, bs[1] ? bs[1].id : bs[0].id); monTouch(); renderAll(); } }, 'Spark two batteries'),
                    el('button', { class: 'alt', onclick: () => { if (run.party.length >= 2) NRMonCare.combine(P, run, 0, 1); monTouch(); renderAll(); } }, 'Combine party 1 + 2'),
                    el('button', { class: 'alt', onclick: () => { NRMonCare.healAll(P, run); renderAll(); } }, 'Heal the party')));
            body.append(monBattlePanel());
            if (typeof NRMonTM !== 'undefined') {
                const bag = NRMonTM.bag(P, run), tv = NRMonTM.verify(P);
                body.append(el('h3', { style: 'margin:10px 0 2px' }, 'Technical machines'),
                    el('div', {}, ...tv.checks.map(ch => el('div', { class: 'row', style: 'padding:1px 0' },
                        el('span', { style: 'width:18px' }, { pass: '\u2705', warn: '\u26a0\ufe0f', fail: '\u274c' }[ch.status] || '\u2022'),
                        el('b', { style: 'margin-right:8px' }, ch.label), el('span', { class: 'hint' }, ch.detail)))),
                    el('p', { class: 'hint' }, 'TMs are obtained the way Pokemon hands them out: a gym leader gives you one for winning, one lies on a road, and a shop sells one. A machine teaches its move to a party monster; when all four move slots are full it replaces the weakest move.'),
                    el('div', { class: 'row wrap' },
                        el('button', { class: 'alt', onclick: () => { const g = NRMonTM.pickupAll(P, run); notify(g.length ? 'Picked up ' + g.map(x => x.tm.name).join(', ') + ' on the roads.' : 'Every road TM is already yours.'); monTouch(); renderAll(); } }, 'Walk the roads for TMs'),
                        el('button', { class: 'alt', onclick: () => { let n = 0; for (const t of NRMonTM.cfg(P).filter(x => x.source === 'shop')) if (NRMonTM.buy(P, run, t.id).ok) n++; notify(n ? 'Bought ' + n + ' machine' + (n === 1 ? '' : 's') + '.' : 'Nothing on the shelves you can afford or do not already own.'); monTouch(); renderAll(); } }, 'Buy what the shops have')),
                    el('div', { class: 'row wrap' }, ...(bag.length ? bag.map(x => el('button', { class: 'alt', title: NRMonTM.sourceText(P, x), onclick: () => {
                        if (!mon) return;
                        const r2 = NRMonTM.teach(P, run, idx, x.id, { replace: true });
                        notify(r2.ok ? r2.mv.name + ' taught to ' + NRMonCare.name(P, mon.species) + (r2.forgotten ? ' (' + r2.forgotten.name + ' forgotten)' : '') : r2.reason);
                        monTouch(); renderAll();
                    } }, x.name + ' \u2192 ' + x.mv.name)) : [el('span', { class: 'hint' }, 'No TMs yet: beat a leader, walk a road, or buy one.')])));
            }
            body.append(el('p', { class: 'hint' }, 'The PC holds ' + ((typeof NRMonPC === 'undefined') ? run.box.length : NRMonPC.count(P, run).used) + ' monsters' + (typeof NRMonWeather === 'undefined' ? '' : ' \u00b7 the first road runs under ' + NRMonWeather.name(P, (m.routes[0] || {}).weather)) + '. The PC boxes tab is the box screen.'));
            if (typeof NRMonRomance !== 'undefined') {
                const pt = NRMonRomance.partner(P, run);
                if (pt) body.append(el('p', { class: 'hint' }, '\ud83d\udcac ' + pt.name + ' says: \u201c' + NRMonRomance.tip(P, run) + '\u201d'));
            }
            body.append(el('p', { class: 'hint' }, 'Week ' + run.week + ' \u00b7 ' + run.money + ' gold \u00b7 rank ' + (run.rank + 1) + ' of ' + m.care.ranks.length + ' \u00b7 ' + run.wins + ' wins, ' + run.losses + ' losses \u00b7 ' + (NRMonDex.progress(P, run).caught) + ' caught, ' + NRMonDex.progress(P, run).seen + ' seen \u00b7 ' + run.box.length + ' in the box, ' + run.retired.length + ' retired'));
            body.append(el('pre', { style: 'max-height:260px;overflow:auto;font-size:12px;line-height:1.45;white-space:pre-wrap' }, run.log.slice(-16).join('\n')));
        }
    }
    if (MON_UI.tab === 'battle') {
        const b = m.battle, R = b.rules;
        body.append(el('p', { class: 'hint' }, 'The Pokemon half of the rules, all editable: the type chart is a real matrix (a move against both of a defender\u2019s types), a move is physical, special or status, and status conditions, stat stages, natures, abilities and held items all work in the Ranch battle screen.'));
        if (typeof NRMonBattle === 'undefined') body.append(el('p', { class: 'hint' }, 'The battle module is not in this build of the studio.'));
        else body.append(el('div', {}, ...NRMonBattle.verify(P).checks.map(c => el('div', { class: 'row', style: 'padding:1px 0' },
            el('span', { style: 'width:18px' }, { pass: '\u2705', warn: '\u26a0\ufe0f', fail: '\u274c' }[c.status] || '\u2022'),
            el('b', { style: 'margin-right:8px' }, c.label), el('span', { class: 'hint' }, c.detail)))));
        body.append(el('h3', {}, 'Damage and status numbers'),
            el('div', { class: 'row wrap' },
                monField('Critical %', Math.round((+R.crit || 0) * 1000) / 10, v => R.crit = v / 100, 'number'),
                monField('Critical damage %', Math.round((+R.critMul || 1.5) * 100), v => R.critMul = v / 100, 'number'),
                monField('Same-type bonus %', Math.round((+R.stab || 1.5) * 100), v => R.stab = v / 100, 'number'),
                monField('Damage roll low %', Math.round((+R.rollLow || .85) * 100), v => R.rollLow = v / 100, 'number'),
                monField('Damage roll high %', Math.round((+R.rollHigh || 1) * 100), v => R.rollHigh = v / 100, 'number'),
                monField('Burn halves physical to %', Math.round((+R.burnMul || .5) * 100), v => R.burnMul = v / 100, 'number'),
                monField('Paralysis speed %', Math.round((+R.paraSpeed || .5) * 100), v => R.paraSpeed = v / 100, 'number'),
                monField('Paralysis full-stop %', Math.round((+R.paraSkip || .25) * 100), v => R.paraSkip = v / 100, 'number'),
                monField('Sleep turns low', R.sleepMin, v => R.sleepMin = v, 'number'),
                monField('Sleep turns high', R.sleepMax, v => R.sleepMax = v, 'number'),
                monField('Freeze thaw %', Math.round((+R.freezeThaw || .2) * 100), v => R.freezeThaw = v / 100, 'number'),
                monField('Poison damage % a turn', Math.round((+R.poisonTurn || .125) * 100), v => R.poisonTurn = v / 100, 'number'),
                monField('Burn damage % a turn', Math.round((+R.burnTurn || .0625) * 100), v => R.burnTurn = v / 100, 'number'),
                monField('Moves per monster', R.maxMoves, v => R.maxMoves = v, 'number'),
                monField('Exp per foe level', R.expBase, v => R.expBase = v, 'number'),
                monField('Trainer exp bonus', R.expTrainer, v => R.expTrainer = v, 'number'),
                monField('Exp to level x level', R.levelCost, v => R.levelCost = v, 'number'),
                monField('Nature up %', Math.round((+R.natureUp || 1.1) * 100), v => R.natureUp = v / 100, 'number'),
                monField('Nature down %', Math.round((+R.natureDown || .9) * 100), v => R.natureDown = v / 100, 'number'),
                monField('Berry eaten under % HP', Math.round((+R.berryAt || .25) * 100), v => R.berryAt = v / 100, 'number')));
        const grid = el('table', { class: 'tbl' });
        grid.append(el('tr', {}, el('th', {}, 'move \u2193 vs \u2192'), ...NRMonData.TYPES.slice(1).map(t => el('th', { title: t.name }, t.name.slice(0, 4)))));
        for (let a = 1; a <= 12; a++) {
            const row = el('tr', {}, el('th', { title: NRMonData.TYPES[a].name }, NRMonData.TYPES[a].name.slice(0, 6)));
            for (let d = 1; d <= 12; d++) row.append(el('td', {}, el('select', { onchange: e => { b.chart[a][d] = +e.target.value; monTouch(); } },
                ...[['0', '0'], ['0.5', '\u00bd'], ['1', '1'], ['2', '2']].map(([v, n]) => el('option', Object.assign({ value: v }, String(b.chart[a][d]) === String(v) ? { selected: '' } : {}), n)))));
            grid.append(row);
        }
        body.append(el('h3', {}, 'Type chart'), el('p', { class: 'hint' }, 'Rows are the move\u2019s type, columns are the defender\u2019s. A dual-typed defender multiplies both columns, so 2 and \u00bd cancel out. 0 means immune.'), el('div', { style: 'overflow:auto;max-height:420px' }, grid));
        body.append(el('h3', {}, 'Moves'), el('p', { class: 'hint' }, 'Category decides the stats: Physical reads Attack and Defence, Special reads Sp.Atk and Sp.Def, Status does not damage. Effect numbers are the list in kit/nrmon_battle.js.'),
            el('div', { style: 'max-height:320px;overflow:auto' }, ...m.moves.map(mv => el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:3px 0' },
                monField('Name', mv.name, v => mv.name = v.slice(0, 7)),
                monSelect('Type', mv.type, monTypes(), v => mv.type = +v),
                monSelect('Category', mv.cls == null ? 0 : mv.cls, [[0, 'Physical'], [1, 'Special'], [2, 'Status']], v => mv.cls = +v),
                monField('Power', mv.power, v => mv.power = v, 'number'), monField('Acc', mv.acc, v => mv.acc = v, 'number'), monField('PP', mv.pp, v => mv.pp = v, 'number'),
                monSelect('Effect', mv.effect, NRMonBattle.EFFECTS, v => mv.effect = +v), monField('Amount', mv.amount, v => mv.amount = v, 'number'),
                monField('Priority', mv.priority || 0, v => mv.priority = v, 'number')))),
            el('button', { class: 'alt', onclick: () => { m.moves.push({ id: Math.max(0, ...m.moves.map(x => x.id)) + 1, name: 'Newmove', type: 0, power: 40, acc: 100, pp: 20, effect: 0, amount: 0, cls: 0, priority: 0 }); monTouch(); renderAll(); } }, '+ Move'));
        body.append(el('h3', {}, 'Natures'), el('div', { style: 'max-height:220px;overflow:auto' }, ...b.natures.map(n => el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:3px 0' },
            monField('Name', n.name, v => n.name = v.slice(0, 12)),
            monSelect('Raises', n.up || '', [['', '(nothing)'], ...NRMonBattle.STATS.filter(k => k !== 'hp').map(k => [k, NRMonBattle.STAT_NAMES[k]])], v => n.up = v),
            monSelect('Lowers', n.down || '', [['', '(nothing)'], ...NRMonBattle.STATS.filter(k => k !== 'hp').map(k => [k, NRMonBattle.STAT_NAMES[k]])], v => n.down = v),
            el('button', { class: 'alt', onclick: () => { b.natures.splice(b.natures.indexOf(n), 1); monTouch(); renderAll(); } }, 'Remove')))),
            el('button', { class: 'alt', onclick: () => { b.natures.push({ id: Math.max(0, ...b.natures.map(x => x.id)) + 1, name: 'Nature', up: 'atk', down: 'def' }); monTouch(); renderAll(); } }, '+ Nature'));
        body.append(el('h3', {}, 'Abilities'), el('div', { style: 'max-height:220px;overflow:auto' }, ...b.abilities.map(a => el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:3px 0' },
            monField('Name', a.name, v => a.name = v.slice(0, 14)),
            monSelect('Does', a.kind, NRMonBattle.ABILITY_KINDS, v => a.kind = v),
            monField('Amount', a.amount, v => a.amount = v, 'number'),
            el('button', { class: 'alt', onclick: () => { b.abilities.splice(b.abilities.indexOf(a), 1); monTouch(); renderAll(); } }, 'Remove')))),
            el('button', { class: 'alt', onclick: () => { b.abilities.push({ id: Math.max(0, ...b.abilities.map(x => x.id)) + 1, name: 'Ability', kind: 'thick', amount: 10 }); monTouch(); renderAll(); } }, '+ Ability'));
        body.append(el('h3', {}, 'Held items'), el('div', { style: 'max-height:200px;overflow:auto' }, ...b.held.map(h => el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:3px 0' },
            monField('Name', h.name, v => h.name = v.slice(0, 12)),
            monSelect('Does', h.kind, NRMonBattle.HELD_KINDS, v => h.kind = v),
            monField('Amount', h.amount, v => h.amount = v, 'number'),
            el('button', { class: 'alt', onclick: () => { b.held.splice(b.held.indexOf(h), 1); monTouch(); renderAll(); } }, 'Remove')))),
            el('button', { class: 'alt', onclick: () => { b.held.push({ id: Math.max(0, ...b.held.map(x => x.id)) + 1, name: 'Item', kind: 'leftovers', amount: 6 }); monTouch(); renderAll(); } }, '+ Held item'));
        body.append(el('h3', {}, 'Technical machines'), el('p', { class: 'hint' }, 'A TM teaches one move. Gym TMs are handed over by a leader when you win, road TMs lie on a route, and shop TMs are sold in a town. Untick reusable and the machine is used up when it teaches.'),
            typeof NRMonTM === 'undefined' ? el('p', { class: 'hint' }, 'The TM module is not in this build of the studio.') : el('div', {},
                ...NRMonTM.verify(P).checks.map(c => el('div', { class: 'row', style: 'padding:1px 0' },
                    el('span', { style: 'width:18px' }, { pass: '\u2705', warn: '\u26a0\ufe0f', fail: '\u274c' }[c.status] || '\u2022'),
                    el('b', { style: 'margin-right:8px' }, c.label), el('span', { class: 'hint' }, c.detail))),
                el('div', { style: 'max-height:280px;overflow:auto' }, ...m.tms.map(t => {
                    const whereOpts = t.source === 'gym' ? m.trainers.map(x => [x.id, x.name])
                        : t.source === 'route' ? m.routes.map(x => [x.id, x.name])
                        : m.towns.map(x => [x.id, x.name]);
                    return el('div', { class: 'row wrap', style: 'border-bottom:1px solid #26262e;padding:3px 0' },
                        monField('Name', t.name, v => t.name = v.slice(0, 12)),
                        monSelect('Teaches', t.move, m.moves.map(mv => [mv.id, mv.name]), v => t.move = +v),
                        monSelect('From', t.source, [['gym', 'A gym leader'], ['route', 'A road'], ['shop', 'A shop']], v => { t.source = v; t.where = (v === 'gym' ? m.trainers[0].id : v === 'route' ? m.routes[0].id : m.towns[0].id); monTouch(); }),
                        monSelect(t.source === 'gym' ? 'Leader' : t.source === 'route' ? 'Road' : 'Town', t.where, whereOpts, v => t.where = +v),
                        t.source === 'shop' ? monField('Price', t.price, v => t.price = v, 'number') : '',
                        el('label', {}, el('input', { type: 'checkbox', checked: t.reusable ? '' : null, onchange: e => { t.reusable = e.target.checked; monTouch(); } }), ' reusable'),
                        el('button', { class: 'alt', onclick: () => { m.tms.splice(m.tms.indexOf(t), 1); monTouch(); renderAll(); } }, 'Remove'));
                })),
                el('button', { class: 'alt', onclick: () => { m.tms.push({ id: Math.max(0, ...m.tms.map(x => x.id)) + 1, name: 'TM New', move: m.moves[0].id, source: 'gym', where: m.trainers[0].id, price: 0, reusable: true }); monTouch(); renderAll(); } }, '+ TM')));
        const wx = m.weather;
        body.append(el('h3', {}, 'Weather'),
            el('p', { class: 'hint' }, 'Weather is a row of data, not a hard-coded effect: each kind names the types it strengthens and weakens, how hard it chips a turn, and how it touches accuracy, catching and the wild encounter rate. A road picks one in the Routes tab, and a battle on that road runs under it for the number of turns below.'));
        if (typeof NRMonWeather === 'undefined') body.append(el('p', { class: 'hint' }, 'The weather module is not in this build of the studio.'));
        else {
            body.append(el('div', {}, ...NRMonWeather.verify(P).checks.map(c => el('div', { class: 'row', style: 'padding:1px 0' },
                el('span', { style: 'width:18px' }, { pass: '\u2705', warn: '\u26a0\ufe0f', fail: '\u274c' }[c.status] || '\u2022'),
                el('b', { style: 'margin-right:8px' }, c.label), el('span', { class: 'hint' }, c.detail)))));
            body.append(el('div', { class: 'row wrap' },
                monSelect('Default weather', wx.default, monWeatherOptions(), v => wx.default = +v),
                monField('Turns a spell lasts', wx.turns, v => wx.turns = v, 'number')));
            body.append(el('div', { style: 'max-height:420px;overflow:auto' }, ...wx.kinds.map(k => {
                const typeOpts = monTypes();
                const set2 = (arr, i, v) => { const out = (arr || []).slice(); while (out.length < 2) out.push(0); out[i] = v | 0; k[arr === k.boosts ? 'boosts' : 'weakens'] = out.filter(x => x > 0); };
                return el('details', { style: 'border-bottom:1px solid #26262e;padding:4px 0' },
                    el('summary', {}, el('span', { style: 'display:inline-block;width:12px;height:12px;border-radius:3px;background:' + (k.colour || '#888') + ';margin-right:6px' }), k.id + '. ' + k.name + ' \u00b7 ' + (k.boosts || []).map(t => (NRMonData.TYPES[t] || {}).name).join('/') + (k.chip ? ' \u00b7 chips ' + Math.round(k.chip * 100) + '%' : '')),
                    el('div', { class: 'row wrap' },
                        monField('Name', k.name, v => k.name = v.slice(0, 14)),
                        el('label', {}, 'Colour ', el('input', { type: 'color', value: k.colour || '#888888', onchange: e => { k.colour = e.target.value; monTouch(); renderAll(); } })),
                        monSelect('Boosts', (k.boosts || [0])[0] || 0, [[0, '(none)'], ...typeOpts.slice(1)], v => set2(k.boosts, 0, +v)),
                        monSelect('and', (k.boosts || [])[1] || 0, [[0, '(none)'], ...typeOpts.slice(1)], v => set2(k.boosts, 1, +v)),
                        monField('Boost %', Math.round((k.boostMul == null ? 1.5 : k.boostMul) * 100), v => k.boostMul = v / 100, 'number'),
                        monSelect('Weakens', (k.weakens || [0])[0] || 0, [[0, '(none)'], ...typeOpts.slice(1)], v => { k.weakens = (v | 0) ? [+v] : []; }),
                        monField('Weaken %', Math.round((k.weakenMul == null ? 0.67 : k.weakenMul) * 100), v => k.weakenMul = v / 100, 'number'),
                        monField('Chip % a turn', Math.round((k.chip || 0) * 1000) / 10, v => k.chip = v / 100, 'number'),
                        monField('Accuracy %', Math.round((k.accMul == null ? 1 : k.accMul) * 100), v => k.accMul = v / 100, 'number'),
                        monField('Catch rate %', Math.round((k.catchMul == null ? 1 : k.catchMul) * 100), v => k.catchMul = v / 100, 'number'),
                        monField('Encounters %', Math.round((k.encMul == null ? 1 : k.encMul) * 100), v => k.encMul = v / 100, 'number'),
                        el('label', { style: 'width:100%' }, 'Note ', el('input', { value: k.note || '', style: 'width:80%', onchange: e => { k.note = e.target.value; monTouch(); } }))));
            })),
            el('button', { class: 'alt', onclick: () => { wx.kinds.push({ id: Math.max(...wx.kinds.map(k => k.id)) + 1, key: 'new', name: 'New weather', colour: '#88aacc', boosts: [], weakens: [], boostMul: 1.5, weakenMul: 0.67, chip: 0, chipSafe: [], accMul: 1, catchMul: 1, encMul: 1, note: '' }); monTouch(); renderAll(); } }, '+ Weather kind'));
        }
    }
    if (MON_UI.tab === 'dex') body.append(monDexPanel());
    if (MON_UI.tab === 'pc') {
        if (typeof NRMonPC === 'undefined' || typeof NRMonCare === 'undefined') body.append(el('p', { class: 'hint' }, 'The PC module is not in this build of the studio.'));
        else {
            const run = monCareRun(), pc = NRMonPC.ensure(P, run), cfg = NRMonPC.cfg(P);
            const box = Math.max(0, Math.min(MON_UI.box | 0, pc.boxes.length - 1)); MON_UI.box = box;
            const count = NRMonPC.count(P, run), vp = NRMonPC.verify(P);
            body.append(el('p', { class: 'hint' }, 'The PC in the ranch office: six monsters walk with you and everything else waits in the boxes. Click a stored monster, then click an empty slot to move it; use the buttons under the grid to send one back to the party or release it. A catch goes here on its own when the party is full.'));
            body.append(el('div', {}, ...vp.checks.map(c => el('div', { class: 'row', style: 'padding:1px 0' },
                el('span', { style: 'width:18px' }, { pass: '\u2705', warn: '\u26a0\ufe0f', fail: '\u274c' }[c.status] || '\u2022'),
                el('b', { style: 'margin-right:8px' }, c.label), el('span', { class: 'hint' }, c.detail)))));
            body.append(el('div', { class: 'row wrap' }, el('b', {}, count.used + ' / ' + count.total + ' slots used'),
                el('span', { class: 'hint' }, count.boxes + ' boxes of ' + count.slots + ' \u00b7 ' + count.party + ' in the party'),
                el('label', {}, 'Find ', el('input', { value: MON_UI.find || '', placeholder: 'name, type or lv', style: 'width:150px', onchange: e => { MON_UI.find = e.target.value; monTouch(); renderAll(); } }))));
            const hits = MON_UI.find ? NRMonPC.search(P, run, MON_UI.find) : [];
            if (MON_UI.find) body.append(el('div', { class: 'row wrap' }, ...(hits.length ? hits.slice(0, 10).map(h => el('button', { class: 'alt', onclick: () => { MON_UI.box = h.box; MON_UI.slot = h.slot; renderAll(); } }, h.name + ' lv' + h.level + ' \u00b7 ' + pc.boxes[h.box].name + ' ' + (h.slot + 1))) : [el('span', { class: 'hint' }, 'Nothing in the boxes matches \u201c' + MON_UI.find + '\u201d.')])));
            body.append(el('h3', { style: 'margin:8px 0 2px' }, 'In the party'),
                el('div', { class: 'row wrap' }, ...run.party.map((mon, i) => {
                    const sp = monSpeciesOf(mon.species);
                    return el('div', { style: 'width:118px;border:1px solid #2f4a3a;border-radius:6px;padding:4px;background:#131a16' },
                        monThumb(sp, 42, mon), el('div', { class: 'hint', style: 'font-size:11px;text-align:center' }, sp.name + ' lv' + mon.level + (mon.part ? ' \u00b7 part' : '')),
                        el('button', { class: 'alt', style: 'width:100%;font-size:11px', onclick: () => { const r2 = NRMonPC.toBox(P, run, i); if (!r2.ok) notify(r2.reason); MON_UI.slot = -1; monTouch(); renderAll(); } }, 'Store'));
                })));
            body.append(el('h3', { style: 'margin:10px 0 2px' }, 'Boxes'),
                el('div', { class: 'row wrap', style: 'max-height:120px;overflow:auto' }, ...pc.boxes.map((bx, i) => el('button', { class: 'mini ' + (i === box ? '' : 'alt'), onclick: () => { MON_UI.box = i; MON_UI.slot = -1; renderAll(); } }, bx.name))));
            body.append(el('div', { class: 'row wrap' }, monField('Box name', pc.boxes[box].name, v2 => NRMonPC.rename(P, run, box, v2))));
            const grid = el('div', { style: 'display:grid;grid-template-columns:repeat(6, minmax(0, 1fr));gap:6px;max-width:820px' });
            for (let sl = 0; sl < cfg.slots; sl++) grid.append(monPcSlotView(run, box, sl));
            body.append(grid);
            const sel = MON_UI.slot >= 0 ? pc.boxes[box].slots[MON_UI.slot] : null;
            body.append(el('div', { class: 'row wrap', style: 'margin-top:8px' },
                sel ? el('b', {}, NRMonPC.name(P, sel) + ' lv' + (sel.level | 0)) : el('span', { class: 'hint' }, 'Click a monster to select it.'),
                sel ? el('button', { class: 'go', onclick: () => { const r2 = NRMonPC.withdraw(P, run, box, MON_UI.slot); if (!r2.ok) notify(r2.reason); MON_UI.slot = -1; monTouch(); renderAll(); } }, 'Send to the party') : '',
                sel ? el('button', { class: 'alt', onclick: () => { if (!confirm('Release ' + NRMonPC.name(P, sel) + '? This cannot be undone.')) return; NRMonPC.release(P, run, box, MON_UI.slot); MON_UI.slot = -1; monTouch(); renderAll(); } }, 'Release') : '',
                el('button', { class: 'alt', onclick: () => { NRMonPC.sort(P, run, box, cfg.autoSort); monTouch(); renderAll(); } }, 'Sort this box'),
                el('button', { class: 'alt', onclick: () => { NRMonPC.sortAll(P, run, cfg.autoSort); monTouch(); renderAll(); } }, 'Sort every box')));
            body.append(el('details', { style: 'margin-top:8px' }, el('summary', { class: 'hint' }, 'PC rules and box names'),
                el('div', { class: 'row wrap' },
                    monField('Boxes', m.pc.boxes, v2 => m.pc.boxes = v2, 'number'),
                    monField('Slots a box', m.pc.slots, v2 => m.pc.slots = v2, 'number'),
                    monSelect('Sort order', m.pc.autoSort, [['dex', 'Dex number'], ['level', 'Level'], ['name', 'Name'], ['type', 'Type']], v2 => m.pc.autoSort = v2)),
                el('p', { class: 'hint' }, 'Contents are the live run, not the project: a new run starts with an empty PC. The sizes and names are saved with the project, so every run of this game gets the same PC.'),
                el('div', { class: 'row wrap' }, ...pc.boxes.map((bx, i) => el('label', { style: 'width:190px' }, (i + 1) + '. ',
                    el('input', { value: bx.name, style: 'width:130px', onchange: e => { NRMonPC.rename(P, run, i, e.target.value); monTouch(); } }))))));
        }
    }
    if (MON_UI.tab === 'world') {
        if (typeof NRMonWorld === 'undefined') body.append(el('p', { class: 'hint' }, 'The world module is not in this build of the studio.'));
        else {
            const con = NRMonWorld.console(MON_UI.world), cmp = NRMonWorld.compare(P, con.id), mz = NRMonWorld.measure(P), vw = NRMonWorld.verify(P);
            body.append(el('p', { class: 'hint' }, 'A Pokemon region is dozens of town and road maps laid edge to edge. This tab measures this world the same way - areas, tiles of walking, screens - and compares it with the published size of each console generation. Size the areas to match, then add roads until the count lines up.'));
            body.append(el('div', {}, ...vw.checks.map(c => el('div', { class: 'row', style: 'padding:1px 0' },
                el('span', { style: 'width:18px' }, { pass: '\u2705', warn: '\u26a0\ufe0f', fail: '\u274c' }[c.status] || '\u2022'),
                el('b', { style: 'margin-right:8px' }, c.label), el('span', { class: 'hint' }, c.detail)))));
            body.append(el('div', { class: 'row wrap' }, ...NRMonWorld.CONSOLES().map(c => el('button', { class: 'mini ' + (c.id === con.id ? '' : 'alt'), onclick: () => { MON_UI.world = c.id; renderAll(); } }, c.name))));
            body.append(el('div', { class: 'row wrap', style: 'gap:16px;margin-top:6px' },
                el('div', { style: 'max-width:320px' }, el('b', {}, con.name + ' \u00b7 ' + con.gen), el('div', { class: 'hint' }, con.note)),
                el('div', {}, el('b', {}, mz.areas + ' areas, ' + mz.tiles.toLocaleString() + ' tiles of world'),
                    el('div', { class: 'hint' }, cmp.areaRatio + '% of its ' + cmp.refAreas + ' areas \u00b7 ' + cmp.ratio + '% of its ' + cmp.refTiles.toLocaleString() + ' tiles \u00b7 ' + cmp.screens + ' screens of walking (' + cmp.grid[0] + ' \u00d7 ' + cmp.grid[1] + ' tiles a screen)'),
                    el('div', { class: 'hint' }, 'A town here is ' + con.town[0] + ' \u00d7 ' + con.town[1] + ', a road ' + con.route[0] + ' \u00d7 ' + con.route[1] + ', a hidden place ' + con.hidden[0] + ' \u00d7 ' + con.hidden[1] + '.'))));
            body.append(el('div', { class: 'row wrap' },
                el('button', { class: 'go', onclick: () => { const r = NRMonWorld.resize(P, con.id); monTouch(); renderAll(); notify('Sized every area like ' + con.name + ': ' + r.town + ' towns, ' + r.routes + ' roads, ' + r.hidden + ' hidden areas, ' + r.tiles.toLocaleString() + ' tiles of world.'); } }, 'Size every area like ' + con.name),
                el('button', { class: 'alt', onclick: () => { const r = NRMonWorld.grow(P, con.id); monTouch(); renderAll(); notify('Added ' + r.routes + ' roads and ' + r.hidden + ' hidden areas.' + (r.stopped ? ' ' + r.stopped : '')); } }, 'Add roads toward ' + (con.refRoutes + con.refTowns) + ' areas'),
                el('button', { class: 'alt', onclick: () => { const mm = monData(); for (const t of mm.towns) { t.w = 24; t.h = 18; } for (const r of mm.routes) { r.w = 26; r.h = 18; } for (const h of mm.hidden) { h.w = 20; h.h = 14; } monTouch(); renderAll(); } }, 'Back to the engine sizes')));
            body.append(monWorldCanvas(con));
            body.append(el('h3', {}, 'Every area'), el('p', { class: 'hint' }, 'Width and height are in tiles. A map larger than 26 \u00d7 20 shows in the studio and in the project file; the cartridge draws its own fixed map until mon.c is rebuilt with a bigger buffer.'),
                el('div', { style: 'max-height:320px;overflow:auto' }, el('table', { class: 'tbl' },
                    el('tr', {}, ...['Area', 'Kind', 'Width', 'Height', 'Tiles', 'Weather'].map(h => el('th', {}, h))),
                    ...NRMonWorld.areas(P).map(a => el('tr', {},
                        el('td', {}, a.name), el('td', {}, NRMonWorld.kindName[a.kind]),
                        el('td', {}, el('input', { type: 'number', value: a.w, style: 'width:64px', onchange: e => { NRMonWorld.resizeArea(P, a.kind, a.id, +e.target.value, a.h); monTouch(); renderAll(); } })),
                        el('td', {}, el('input', { type: 'number', value: a.h, style: 'width:64px', onchange: e => { NRMonWorld.resizeArea(P, a.kind, a.id, a.w, +e.target.value); monTouch(); renderAll(); } })),
                        el('td', {}, String(a.tiles)),
                        el('td', {}, a.kind === 'town' ? '\u2014' : (typeof NRMonWeather === 'undefined' ? '' : NRMonWeather.name(P, a.weather == null ? m.weather.default : a.weather))))))));
        }
    }
    if (MON_UI.tab === 'export') {
        const v = NRMon.verify(P);
        body.append(el('h3', {}, 'Check the game'), el('div', {}, ...v.checks.map(c => el('div', { class: 'row', style: 'padding:2px 0' },
            el('span', { style: 'width:18px' }, { pass: '✅', warn: '⚠️', fail: '❌' }[c.status] || '•'),
            el('b', { style: 'margin-right:8px' }, c.label), el('span', { class: 'hint' }, c.detail)))));
        body.append(el('h3', { style: 'margin-top:12px' }, 'Build a cartridge'),
            el('p', { class: 'hint' }, 'Every file is the same game: ' + v.counts.monsters + ' species, ' + v.counts.towns + ' towns, ' + v.counts.routes + ' routes, ' + v.counts.hidden + ' hidden areas, ' + v.counts.trainers + ' trainers, ' + v.counts.items + ' items. The packed data is ' + Math.round(NRMon.build(P, {}).used / 1024) + ' KB.'),
            el('div', { class: 'row wrap' },
                el('button', { class: 'go', onclick: () => exportMonRom('gba') }, '⬇ Game Boy Advance (.gba)'),
                el('button', { class: 'go', onclick: () => exportMonRom('nds') }, '⬇ Nintendo DS (.nds)'),
                el('button', { class: 'go', onclick: () => exportMonRom('n64') }, '⬇ Nintendo 64 (.z64)'),
                el('button', { class: 'alt', onclick: () => exportMonRom('gbc'), title: 'Needs the Game Boy Color engine ROM; the packer trims lore text to fit 16 KB' }, '⬇ Game Boy Color (.gbc)'),
                el('button', { class: 'alt', onclick: () => exportMonRom('psx'), title: 'PlayStation engine source ships; the disc template needs PSn00bSDK to build' }, '⬇ PlayStation (.bin + .cue)'),
                el('button', { class: 'alt', onclick: () => { download('hollow_chorus.nrproj.json', JSON.stringify(P), 'application/json'); } }, '💾 Save project')),
            el('p', { class: 'hint' }, 'Copy the ROM to your flash card or emulator. Every Notareal ROM opens on the logo. GBA keeps a real SRAM save; the other ports currently start fresh each boot.'));
    }
    main.append(box);
}
async function exportMonRom(con) {
    try {
        const m = monData(), small = con === 'gbc', ext = { gbc: 'gbc', gba: 'gba', nds: 'nds', n64: 'z64' }[con] || 'bin';
        const key = 'mon_' + con;
        if (!ROMS[key]) throw new Error('The ' + con.toUpperCase() + ' engine ROM is not carried in this build of the studio. Rebuild the editor after adding it to build_editor.py.');
        const res = NRMon.build(P, { small });
        const rom = await gunzipB64(ROMS[key]);
        const out = NRMon.patch(rom, res.block, con);
        const nm = String(m.title || 'hollow_chorus').replace(/[^a-z0-9]+/gi, '_').toLowerCase();
        if (con === 'psx') {
            /* a PlayStation program is not a Windows program: save the disc the handheld boots */
            const d = await downloadPsxDisc(out.rom, nm);
            return notify('Saved ' + d.binName + ' + ' + d.cueName + ' — ' + res.counts.monsters + ' species, ' + res.counts.towns + ' towns, ' + res.counts.routes + ' routes, ' + res.counts.hidden + ' hidden areas. Copy both files to roms/PSX on the RG DS Plus and open the .cue in RetroArch (PCSX ReARMed).' + (res.warnings.length ? ' ' + res.warnings.join(' ') : ''));
        }
        await download(nm + '.' + ext, out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.' + ext + ' — ' + res.counts.monsters + ' species, ' + res.counts.towns + ' towns, ' + res.counts.routes + ' routes, ' + res.counts.hidden + ' hidden areas.' + (res.warnings.length ? ' ' + res.warnings.join(' ') : ''));
    } catch (e) { notify('Could not build the ' + con.toUpperCase() + ' ROM: ' + e.message); }
}
