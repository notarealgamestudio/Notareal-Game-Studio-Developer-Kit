/* ------------------------------------------------------------------ Fight tab: wrestling / fighting roster + play test */
function fightCfg() { if (!P.fight) { const ks = Object.keys(P.sprites); P.fight = JSON.parse(JSON.stringify(NRFight.DEFAULT)); P.fight.fighters[0].sprite = ks.includes('hero') ? 'hero' : ks[0]; P.fight.fighters[1].sprite = ks.includes('walker') ? 'walker' : ks[ks.length - 1]; } return P.fight; }

function wrestleCfg() { if (!P.wrestle) P.wrestle = NRKit.WRESTLE_DEFAULT(); return P.wrestle; }
function wrestle64Panel(box) {
    const C = NRWrestling64.settings(P), R = (castInit(), NRKit.castFor(P, 'wrestling'));
    const WM = NRWrestling64;
    const setNum = (k, v) => { C[k] = v; dirty = true; };
    const selC = (k, label, opts, val) => el('label', {}, label + ' ', el('select', { onchange: e => setNum(k, +e.target.value) }, ...opts.map(([v, n]) => { const o = el('option', { value: v }, n); if ((+val()) === +v) o.selected = true; return o; })));
    const rules = C.rules;
    const title = (P.meta && P.meta.title) || C.title || 'Squared Circle Icons';
    const preset = (w, id) => {
        const f = WM.finisherIndex(w);
        const set = {
            balanced: [0, 2, 6, 7, 8, 9, 11, 13, 16, f, 4, 22],
            striker: [1, 2, 8, 12, 6, 7, 11, 15, 17, f, 23, 22],
            grappler: [0, 2, 9, 10, 6, 7, 11, 13, 16, f, 4, 22],
            flyer: [0, 3, 8, 12, 6, 9, 11, 15, 17, f, 4, 22],
            powerhouse: [0, 2, 9, 10, 7, 6, 11, 14, 16, f, 5, 22]
        }[id];
        w.n64moves = set.slice();
        /* the studio lab follows the same archetype, so a preset changes both movesets at once */
        delete w.moves64;
        w.moves64 = WM.pcSlots({ fin64: w.fin64, ai: { balanced: 0, striker: 1, grappler: 2, flyer: 3, powerhouse: 4 }[id] });
        dirty = true; renderAll();
    };
    /* the 16-slot studio moveset, stored on the wrestler as moves64 (the 12 cartridge slots keep n64moves) */
    const labRow = w => el('div', { class: 'row wrap' }, el('b', {}, 'Move Lab (16 slots): '),
        ...WM.PC_SLOTS.map(([kind, label], k) => {
            const cur = WM.pcSlots(w)[k], choices = WM.moveChoices(k);
            return el('label', { title: kind }, label + ' ', el('select', { onchange: e => {
                const base = WM.pcSlots(w).slice(); base[k] = +e.target.value; w.moves64 = base; dirty = true;
            } }, ...choices.map(m => { const o = el('option', { value: m.id }, m.name + (m.type === 'submit' ? ' (submission)' : '') + (m.id >= WM.ROM_MOVES ? ' ★' : '')); if (cur === m.id) o.selected = true; return o; })));
        }),
        el('button', { class: 'mini alt', onclick: () => { delete w.moves64; dirty = true; renderAll(); } }, 'back to style defaults'));
    const cartRow = w => el('div', { class: 'row wrap' }, el('b', {}, 'Cartridge slots (12): '),
        ...WM.SLOTS.map(([slot, label], k) => {
            const cur = WM.slots(w)[k], choices = WM.romChoices(k);
            return el('label', {}, label + ' ', el('select', { onchange: e => { w.n64moves = WM.slots(w); w.n64moves[k] = +e.target.value; dirty = true; } }, ...choices.map(m => { const o = el('option', { value: m.id }, m.name + (m.type === 'submit' ? ' (submission)' : '')); if (cur === m.id) o.selected = true; return o; })));
        }));
    box.append(el('div', { class: 'gfxpanel' }, el('b', {}, '🕹 N64 / PlayStation / Windows: AKI-inspired match engine'),
        el('p', { class: 'hint' }, 'A real .z64 ROM built from the N64 engine in this kit. It follows the AKI wrestling model: a spirit meter, timed reversals, limb damage, rope breaks, weak/strong strikes, front and back grapples, running and top-rope moves, pins with a kick-out mash, and a finisher you can only hit when the spirit bar is full. The prebuilt cartridge has a fixed table of 24 moves; each wrestler\'s 12 cartridge slots are chosen below, and the Move Lab adds the 16-slot studio moveset (whip, corner, springboard, rebound, signature, submissions) that Test Play and the Windows / PSX exports use. Every wrestler\'s look, stats, moves and finisher are written into the ROM header, picked by the name of the cartridge\'s own art: 16 shirts, 12 trunk styles, 12 painted faces, four builds and three weight classes. Coders can edit the C source in ds/engine/wrestling64 and replace the ROM in Engines & updates.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Title ', el('input', { value: title, onchange: e => { if (!P.meta) P.meta = {}; P.meta.title = e.target.value; C.title = e.target.value; dirty = true; } })),
            selC('matchType', 'Match type', WM.MATCHES.map(m => [m.id, m.name]), () => C.matchType),
            selC('arena', 'Arena', WM.ARENAS.map(a => [a.id, a.name]), () => C.arena)),
        el('div', { class: 'row wrap' }, selC('difficulty', 'CPU', [[0, 'Easy'], [1, 'Normal'], [2, 'Hard']], () => C.difficulty),
            el('label', {}, 'Time (min) ', el('input', { type: 'number', min: 1, max: 30, value: C.minutes, style: 'width:56px', onchange: e => { C.minutes = Math.max(1, Math.min(30, Math.round(+e.target.value || 5))); dirty = true; } })),
            el('label', {}, el('input', { type: 'checkbox', ...(rules.ropeBreak ? { checked: '' } : {}), onchange: e => { rules.ropeBreak = e.target.checked; dirty = true; } }), ' Rope breaks'),
            el('label', {}, el('input', { type: 'checkbox', ...(rules.limbDamage ? { checked: '' } : {}), onchange: e => { rules.limbDamage = e.target.checked; dirty = true; } }), ' Limb damage'),
            el('label', { title: 'stand outside the ropes for ten seconds and the referee counts you out; the ROM and the studio both read it' }, el('input', { type: 'checkbox', ...(rules.countOut !== false ? { checked: '' } : {}), onchange: e => { rules.countOut = e.target.checked; dirty = true; } }), ' Count out (10)'),
            el('label', {}, el('input', { type: 'checkbox', ...(rules.reversals ? { checked: '' } : {}), onchange: e => { rules.reversals = e.target.checked; dirty = true; } }), ' Reversals')),
        el('p', { class: 'hint' }, (WM.MATCHES[C.matchType] ? WM.MATCHES[C.matchType].hint : '') + '  ·  ' + WM.matchText(C)),
        w64ArenaFields(C),
        w64CustomMatchFields(C),
        w64FeelFields(C),
        wrestle64Scene(C, R),
        typeof faceStudioCast === 'function' ? faceStudioCast('wrestling', { title: '😀 Face tools — the wrestlers in this match',
            targetOpts: { sync: (c, look) => { c.hair = ((look.hairStyle | 0) % 8 + 8) % 8; c.beard = Math.max(0, Math.min(3, look.beard | 0)); c.eyes = Math.max(0, Math.min(3, look.eyes | 0)); c.paint = Math.max(0, Math.min(2, look.paint | 0)); c.heel = look.heel ? 1 : 0; } },
            hint: 'The same face as the ICW games: the controls draw a create-a-wrestler face, a photo becomes one, and the N64 / PlayStation build paints it on the head. Hair, beard, eyes and role also change the body the engine draws.' }) : '',
        wrestleStoryPanel(),
        el('div', { class: 'row wrap' }, el('b', {}, 'Wrestlers (' + R.length + ' of 15)'),
            R.length < 15 ? el('button', { class: 'alt mini', onclick: () => { if (!P.cast) P.cast = []; const c = NRKit.CAST_NEW(P.cast.length); c.name = 'Wrestler ' + (R.length + 1); c.games = c.games || {}; c.games.wrestling = true; P.cast.push(c); dirty = true; renderAll(); notify('Added ' + c.name + ' to the roster and the shared cast.'); } }, '+ Add a wrestler') : el('span', { class: 'hint' }, 'The cartridge carries fifteen wrestlers plus its own create-a-wrestler slot.'),
            el('span', { class: 'hint' }, ' The first four fill the ring; every one is on the ROM\'s select screen.')),
        ...R.map((w, i) => { const card = el('details', { class: 'gfxpanel', id: 'w64card-' + i }, el('summary', {}, el('b', {}, (w.name || ('Wrestler ' + (i + 1))) + ' - look, body and move lab'), el('span', { class: 'hint' }, '  ' + (WM.MOVES[WM.finisherIndex(w)] || {}).name + ' · ' + WM.lookText(w, i))),
            ...w64LookFields(w, i),
            el('div', { class: 'row wrap' }, el('b', {}, 'AKI preset: '), ...['balanced', 'striker', 'grappler', 'flyer', 'powerhouse'].map(id => el('button', { class: 'mini alt', onclick: () => preset(w, id) }, id)),
                el('button', { class: 'mini alt', onclick: () => { R.forEach(x => { x.n64moves = WM.slots(w).slice(); x.moves64 = WM.pcSlots(w).slice(); }); dirty = true; renderAll(); } }, 'copy to all'),
                el('button', { class: 'mini alt', onclick: () => { if (R.length <= 2) return notify('A match needs two wrestlers.'); w.games = w.games || {}; w.games.wrestling = false; dirty = true; renderAll(); notify((w.name || 'This wrestler') + ' is out of the wrestling game (still in the shared cast).'); } }, 'Take out of this game')),
            el('div', { class: 'row wrap' }, el('label', {}, 'Finisher ', el('select', { onchange: e => { w.fin64 = +e.target.value; w.n64moves = WM.slots(w); dirty = true; renderAll(); } }, ...WM.MOVES.filter(m => m.type === 'finish').map(m => { const o = el('option', { value: m.id }, m.name); if (WM.finisherIndex(w) === m.id) o.selected = true; return o; }))),
                el('label', {}, 'AI style ', el('select', { onchange: e => { w.ai = +e.target.value; dirty = true; } }, ...['Balanced', 'Striker', 'Grappler', 'High flyer', 'Powerhouse'].map((n, k) => { const o = el('option', { value: k }, n); if ((w.ai | 0) === k) o.selected = true; return o; })))),
            cartRow(w),
            labRow(w),
            el('p', { class: 'hint' }, 'Move timing is fixed by the engine so every wrestler can reverse it: startup / active / recovery frames, damage, body part and reversal difficulty are shown in the JSON export. A ★ move only exists in the studio engine: the cartridge has 24 move entries and folds a ★ pick onto its nearest equivalent when the ROM is built.')); return card; }),
        el('div', { class: 'row wrap' },
            el('button', { class: 'go', onclick: exportWrestle64Rom }, '⬇ Export Nintendo 64 wrestling ROM (.z64)'),
            el('button', { class: 'go', onclick: exportWrestlePCZip }, '⬇ Export Windows 3D wrestling (.zip)'),
            el('button', { class: 'alt', onclick: exportWrestlePC }, '💾 Export playable Windows page (.html)'),
            el('button', { class: 'go', onclick: exportWrestlePSX }, '⬇ Export Sony PlayStation wrestling (.bin + .cue)'),
            el('button', { class: 'alt', onclick: () => download('wrestling64_moves.json', JSON.stringify({ format: WM.FORMAT, moves: WM.MOVES, slots: WM.SLOTS, roster: R.map(w => ({ name: w.name, finisher: WM.finisherIndex(w), moves: WM.slots(w), moves64: WM.pcSlots(w) })) }, null, 2), 'application/json') }, 'Export move data (JSON)'),
            el('button', { class: 'alt', onclick: async () => { const f = await pickFile('.json'); if (!f) return; try { const j = JSON.parse(await f.text()); if (j.format !== WM.FORMAT || !Array.isArray(j.roster)) throw new Error('not a Wrestling 64 move file'); j.roster.forEach((x, i) => { if (R[i] && Array.isArray(x.moves)) { R[i].n64moves = x.moves.slice(0, 12); if (Array.isArray(x.moves64)) R[i].moves64 = x.moves64.slice(0, 16); if (x.finisher != null) R[i].fin64 = x.finisher; } }); dirty = true; renderAll(); notify('Imported movesets for ' + Math.min(R.length, j.roster.length) + ' wrestler(s).'); } catch (x) { notify('Could not import: ' + x.message); } } }, 'Import move data…')),
        el('p', { class: 'hint' }, 'The N64 and PlayStation downloads open on the NOTAREAL logo, then Choose Wrestler > Choose Opponent > Match Type. The PlayStation download is a .bin + .cue disc image: on the RG DS Plus copy both files to roms/PSX and open the .cue in RetroArch (PCSX ReARMed or Beetle PSX), on a PC open the .cue in DuckStation, or burn both files to a CD-R (a bare PlayStation .exe is not a Windows program). The .z64 goes in roms/N64. They are exhibition-only: the prebuilt ROM / PS-EXE cannot be rebuilt here to add the JS story and create-a-wrestler screens. The studio Test Play and the Windows downloads run Story Mode and Create a Wrestler. N64: A strike, B grapple/strong, Z block or reverse, R run, C-down pin, C-up taunt, C-left climb, Start pause. PlayStation: Cross strike, Circle grapple, Square block/reverse, R1 run, L1 pin, Triangle taunt, L2 climb, Start pause.')));
}

async function exportWrestle64Rom() {
    try {
        const res = NRWrestling64.build(P);
        const out = NRKit.patchROM(await gunzipB64(ROMS.n64_wrestling64), res.block), vchk = NRVerify.rom(out.rom, { file: 'wrestling64.z64' });
        const nm = ((P.meta && P.meta.title) || (P.wrestle && P.wrestle.n64 && P.wrestle.n64.title) || 'wrestling64').replace(/\W+/g, '_');
        await download(nm + '.z64', out.rom, 'application/octet-stream');
        notify('Saved ' + nm + '.z64 (' + res.roster + ' wrestlers). ' + NRVerify.brief(vchk) + (vchk.ok ? '' : ' ' + vchk.errors.join(' ')) + ' Open it in ares, Mupen64Plus or on an N64 flash cart. It opens on the NOTAREAL logo. The match type, arena, time, CPU difficulty, rules, roster moves and finishers all came from this project.');
    } catch (e) { notify('Could not build the N64 wrestling ROM: ' + e.message); }
}

/* The complete Story Mode, editable here. The same data drives the story screens in the studio test play
   and the Windows / offline game, and the Create-a-Wrestler mode in both. */
function wrestleStoryPanel() {
    const WM = NRWrestling64, R = (castInit(), NRKit.castFor(P, 'wrestling'));
    if (!P.wrestle) P.wrestle = NRKit.WRESTLE_DEFAULT();
    if (!P.wrestle.story || !Array.isArray(P.wrestle.story.chapters)) P.wrestle.story = WM.STORY_DEFAULT();
    const S = P.wrestle.story, CS = S.chapters;
    const touch = () => { dirty = true; };
    const line = (label, key, long) => el('label', { class: 'row', style: 'margin:2px 0' }, el('span', { style: 'min-width:88px;font-size:12px' }, label),
        long ? el('textarea', { rows: 2, class: 'wide', oninput: e => { S[key] = e.target.value; touch(); } }, S[key] || '')
             : el('input', { style: 'flex:1', value: S[key] || '', oninput: e => { S[key] = e.target.value; touch(); } }));
    const chapters = el('div', {});
    const drawChapters = () => {
        chapters.innerHTML = '';
        CS.forEach((ch, i) => {
            const card = el('details', { class: 'gfxpanel' }, el('summary', {}, el('b', {}, 'Chapter ' + (i + 1) + ': ' + (ch.title || 'Untitled')),
                el('span', { class: 'hint' }, '  vs ' + ((R[ch.opponent | 0] || {}).name || 'CPU') + '  ·  ' + ((WM.MATCHES[ch.stipulation | 0] || {}).name || ''))));
            card.append(
                el('div', { class: 'row wrap' },
                    el('label', {}, 'Title ', el('input', { value: ch.title || '', style: 'width:170px', oninput: e => { ch.title = e.target.value; touch(); } })),
                    el('label', {}, 'Opponent ', el('select', { onchange: e => { ch.opponent = +e.target.value; touch(); } }, ...R.map((w, k) => { const o = el('option', { value: k }, w.name || ('Wrestler ' + (k + 1))); if ((ch.opponent | 0) === k) o.selected = true; return o; }))),
                    el('label', {}, 'Match ', el('select', { onchange: e => { ch.stipulation = +e.target.value; touch(); } }, ...WM.MATCHES.map(m => { const o = el('option', { value: m.id }, m.name); if ((ch.stipulation | 0) === m.id) o.selected = true; return o; }))),
                    el('button', { class: 'mini alt', onclick: () => { if (i > 0) { [CS[i - 1], CS[i]] = [CS[i], CS[i - 1]]; touch(); drawChapters(); } } }, '↑'),
                    el('button', { class: 'mini alt', onclick: () => { if (i < CS.length - 1) { [CS[i + 1], CS[i]] = [CS[i], CS[i + 1]]; touch(); drawChapters(); } } }, '↓'),
                    el('button', { class: 'mini alt', onclick: () => { CS.splice(i, 1); touch(); drawChapters(); } }, '🗑')),
                el('label', { class: 'row' }, el('span', { style: 'min-width:88px;font-size:12px' }, 'Venue'), el('input', { style: 'flex:1', value: ch.venue || '', oninput: e => { ch.venue = e.target.value; touch(); } })),
                el('label', { class: 'row' }, el('span', { style: 'min-width:88px;font-size:12px' }, 'Job'), el('input', { style: 'flex:1', value: ch.objective || '', oninput: e => { ch.objective = e.target.value; touch(); } })),
                el('label', { class: 'row' }, el('span', { style: 'min-width:88px;font-size:12px' }, 'Before'), el('textarea', { rows: 2, class: 'wide', oninput: e => { ch.intro = e.target.value; touch(); } }, ch.intro || '')),
                el('label', { class: 'row' }, el('span', { style: 'min-width:88px;font-size:12px' }, 'Win'), el('textarea', { rows: 2, class: 'wide', oninput: e => { ch.win = e.target.value; touch(); } }, ch.win || '')),
                el('label', { class: 'row' }, el('span', { style: 'min-width:88px;font-size:12px' }, 'Loss'), el('textarea', { rows: 2, class: 'wide', oninput: e => { ch.loss = e.target.value; touch(); } }, ch.loss || '')));
            chapters.append(card);
        });
    };
    drawChapters();
    const box = el('details', { class: 'gfxpanel' }, el('summary', {}, el('b', {}, '📖 Story Mode: ' + (S.title || 'The First Bell')), el('span', { class: 'hint' }, '  ' + CS.length + ' chapters · playable in the studio and the Windows game')),
        el('p', { class: 'hint' }, 'A complete eight-chapter arc ships with every wrestling game. Each chapter sets the opponent, the venue, the match type, the scene before the bell and what happens after a win or a loss. The player picks their wrestler once and the story follows them. Story Mode and Create-a-Wrestler run in the studio Test Play and the Windows export; the prebuilt N64 ROM and PS1 EXE are exhibition-only and cannot be rebuilt here.'),
        line('Story title', 'title'), line('Your wrestler', 'protagonist'), line('Opening', 'intro', true), line('Ending', 'ending', true),
        chapters, el('div', { class: 'row wrap' },
            el('button', { class: 'alt', onclick: () => { CS.push({ title: 'New chapter', opponent: 1, venue: '', stipulation: 0, objective: '', intro: '', win: '', loss: '' }); touch(); drawChapters(); renderAll(); } }, '+ Add chapter'),
            el('button', { class: 'alt', onclick: () => { P.wrestle.story = WM.STORY_DEFAULT(); dirty = true; renderAll(); notify('The complete Story Mode arc is back.'); } }, '↺ Restore the full story')));
    return box;
}

function wrestlePanel(box) {
    const W = wrestleCfg(), R = (castInit(), NRKit.castFor(P, 'wrestling')), num = (o, k, l, mn, mx, st) => el('label', {}, l + ' ', el('input', { type: 'number', min: mn, max: mx, step: st || 1, value: o[k], style: 'width:62px', onchange: e => { o[k] = Math.max(mn, Math.min(mx, +e.target.value)); dirty = true; } }));
    const sel = (o, k, l, names) => el('label', {}, l + ' ', el('select', { onchange: e => { o[k] = +e.target.value; dirty = true; } }, ...names.map((n, i) => { const x = el('option', { value: i }, n); if ((o[k] | 0) === i) x.selected = true; return x; })));
    const MT = ['Singles', 'No disqualification', '2 out of 3 falls', 'Steel cage', 'Last man standing', 'Ask before each match'];
    box.append(el('div', { class: 'gfxpanel' }, el('b', {}, '🤼 3D wrestling game for the Nintendo DS (the ICW match engine)'),
        el('p', { class: 'hint' }, 'Real 3D ring, referee, pins, ropes, finishers and TV-style presentation. No permanent move hints: the pause menu (START, or the PAUSE tab) has the move list, live status and presentation options. Add 2 to 12 wrestlers: each gets a generated face and body, a finisher, a theme song and heel or face. The same game is what the DS ROM plays, and the DS select screen lays twelve out 6 x 2.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Title ', el('input', { value: W.title || '', onchange: e => { W.title = e.target.value; dirty = true; } })), sel(W, 'matchType', 'Match type', MT)),
        el('label', { class: 'row wrap' }, el('input', { type: 'checkbox', ...(W.limbs === false ? {} : { checked: '' }), onchange: e => { W.limbs = e.target.checked; dirty = true; } }), ' Body-part damage: a worked-over arm hits softer, hurt legs slow a wrestler and make kick-outs harder, head damage keeps him down longer. The HUD shows HEAD / BODY / ARM / LEG damage under each spirit bar.'),
        el('div', { class: 'row wrap' }, el('b', {}, 'Match timing (frames): '), num(W, 'floorFrames', 'Floor time after a two-man move', 60, 255), num(W, 'topRopeFrames', 'Top-rope dive', 100, 250), num(W, 'topRopeLand', 'Dive lands at', 20, 180), el('small', {}, 'TNA Impact: Cross the Line: a downed rival lies 75 frames and gets up in 55 (130), and the top-rope crossbody is a 60-frame clip inside a 130-frame dive. The victim also lies longer the more health the move took (plus 100 - health).')),
        el('div', { class: 'row wrap' }, el('b', {}, 'Guard and reversal (frames): '), num(W, 'guardFrames', 'Hold L guard lasts', 5, 60), num(W, 'reverseFrames', 'Reversal window from guard start', 1, 24), num(W, 'hitWindow', 'Strike stays live after hit frame', 1, 24), el('small', {}, 'Holding L keeps guard up for chip damage only. Tap L just before a blow lands (inside the reversal window) to counter it. The reverse window is capped one frame below the guard duration so a held guard always blocks first.')), 
        el('div', { class: 'row wrap' }, el('label', {}, el('input', { type: 'checkbox', ...(W.tvCard === false ? {} : { checked: '' }), onchange: e => { W.tvCard = e.target.checked; dirty = true; } }), ' TV match card before the bell: VS card on the bottom screen and a wide arena shot.')),
        el('div', { class: 'row wrap' }, el('label', {}, el('input', { type: 'checkbox', ...(W.tvAnnouncer === false ? {} : { checked: '' }), onchange: e => { W.tvAnnouncer = e.target.checked; dirty = true; } }), ' Ring announcer voice (placeholder voice for now; real clips can replace it later).')),
        el('div', { class: 'row wrap' }, el('label', {}, el('input', { type: 'checkbox', ...(W.tvCommentary === false ? {} : { checked: '' }), onchange: e => { W.tvCommentary = e.target.checked; dirty = true; } }), ' Commentary bar on the bottom screen, plus kick-out / reversal-window / finisher-ready status and touchscreen or A mashing to kick out.')),
        el('div', { class: 'row wrap' }, el('label', {}, el('input', { type: 'checkbox', ...(W.tvCrowd === false ? {} : { checked: '' }), onchange: e => { W.tvCrowd = e.target.checked; dirty = true; } }), ' Crowd audio: cheers for faces, boos for heels, gasps at near falls and a quiet crowd bed.')),
        el('div', { class: 'row wrap' }, el('label', {}, el('input', { type: 'checkbox', ...(W.tvChants === false ? {} : { checked: '' }), onchange: e => { W.tvChants = e.target.checked; dirty = true; } }), ' Crowd chants: "This is awesome" and "Hey, hey, goodbye".')),
        ...R.map((w, i) => el('div', { class: 'gfxpanel' }, el('div', { class: 'row wrap' }, el('b', {}, w.name + ' '), el('small', {}, '(look and body: Assets > Characters) '),
            sel(w, 'fin', 'Finisher', ['Barn Burner', 'Graveyard Shift', 'Snake Bite', 'Forehead Tap']), sel(w, 'heel', 'Role', ['Face', 'Heel']),
            el('button', { class: 'alt', onclick: () => { if (R.length > 2) { w.games = w.games || {}; w.games.wrestling = false; dirty = true; renderAll(); } } }, 'Take out of this game')),
            el('div', { class: 'row wrap' }, el('b', {}, 'Stats (%): '), num(w, 'power', 'Power', 40, 200, 5), num(w, 'tough', 'Toughness', 40, 200, 5), num(w, 'speed', 'Speed', 40, 200, 5), num(w, 'gain', 'Momentum gain', 40, 200, 5), el('small', {}, 'Power = damage dealt. Toughness = damage taken is divided by it.')),
            el('div', { class: 'row wrap' }, el('b', {}, 'Grapple moves (B + direction): '), ...['Up', 'Down', 'Left', 'Right'].map((dn, k) => { w.moves = w.moves || [1, 2, 3, 4]; return el('label', {}, dn + ' ', el('select', { onchange: e => { w.moves[k] = +e.target.value; dirty = true; } }, ...['Suplex', 'Body slam', 'Belly suplex', 'Snap DDT', 'Neckbreaker'].map((n, i) => { const o = el('option', { value: i }, n); if (w.moves[k] === i) o.selected = true; return o; }))); })),
            el('div', { class: 'row wrap' }, sel(w, 'preset', 'Entrance theme', ['Rock', 'Dark', 'Punk']), num(w, 'key', 'Key 0-11', 0, 11), num(w, 'tempo', 'Tempo', 60, 200, 4)))),
        el('div', { class: 'row' }, R.length < (NRKit.WRESTLE_MAX || 12) ? el('button', { class: 'alt', onclick: () => { const c = NRKit.CAST_NEW(P.cast.length); c.name = 'Wrestler ' + (R.length + 1); c.games.skate = false; P.cast.push(c); dirty = true; renderAll(); } }, '+ Add wrestler') : '',
            el('button', { class: 'go', title: 'Real Nintendo DS ROM: plays in DraStic on the RG DS Plus', onclick: exportWrestleRom }, '⬇ Export 3D wrestling DS ROM')),
        typeof faceStudioCast === 'function' ? faceStudioCast('wrestling', { title: '😀 Face tools — the DS wrestlers',
            targetOpts: { sync: (c, look) => { c.hair = ((look.hairStyle | 0) % 8 + 8) % 8; c.beard = Math.max(0, Math.min(3, look.beard | 0)); c.eyes = Math.max(0, Math.min(3, look.eyes | 0)); c.paint = Math.max(0, Math.min(2, look.paint | 0)); c.heel = look.heel ? 1 : 0; } },
            hint: 'Exactly the ICW face tools: a generated face or a photo, saved as the 64x64 wrap the DS match engine paints on the head (kit/nrkit.js writes it as the FACE section of the ROM). Hair, beard and eyes also change the generated body.' }) : '',
        el('p', { class: 'hint' }, 'The 3D match preview at the top of the Wrestling tab uses this same roster, ring and cast. Export the ROM to play the full DS match.')));
}
async function exportWrestleRom() {
    try { const W = wrestleCfg(), res = NRKit.buildDSWrestling(P); res.block = await withAssets(res.block); const out = NRKit.patchROM(await gunzipB64(ROMS.ds_wrestling), res.block), finalRom = await withBanner(out.rom), vchk = NRVerify.rom(finalRom, { file: 'wrestling.nds' }), nm = (W.title || 'wrestling').replace(/\W+/g, '_');
        await download(nm + '.nds', finalRom, 'application/octet-stream'); notify('Saved ' + nm + '.nds: ' + NRVerify.brief(vchk) + ' Copy to RG DS Plus roms/NDS, open in DraStic. Pick a match type, your wrestler and your rival. A strike, B grapple, Y pin, X taunt.'); }
    catch (e) { notify('Could not build the wrestling ROM: ' + e.message); }
}
function fightTab(main) {
    const C = fightCfg(), box = el('div', { class: 'pane' }), keys = Object.keys(P.sprites);
    box.append(el('h2', {}, '👊 2D fighting'), el('p', { class: 'hint' }, 'Two fighters in a side-on ring. A strikes (3-hit combo), B grabs then throws, Y blocks, X taunts to build momentum. When the gold momentum bar is full, hold A+B up close for a finisher. Knock your rival down below 40% health, stand close and hold A for a three count to win by pin. This is the 2D fight engine, not the 3D wrestling game — open the Wrestling (3D) tab for that.'),
        el('label', {}, 'Match title ', el('input', { value: C.title, onchange: e => { C.title = e.target.value; dirty = true; } })));
    const ringCommit = () => { dirty = true; if (typeof PV !== 'undefined') { PV.sig = ''; PV.live = null; } };
    box.append(el('details', { class: 'gfxpanel', open: '' }, el('summary', {}, '🎨 Ring, arena and crowd'), el('p', { class: 'hint' }, 'Repaint the ring and the arena. The 2D engine and the live picture use these colours; the N64 ring keeps its own palette in the N64 section below.'), ...fightRingFields(C, ringCommit)));
    box.append(el('label', { class: 'gfxpanel' }, el('input', { type: 'checkbox', ...(C.moveset ? { checked: '' } : {}), onchange: e => { C.moveset = e.target.checked; dirty = true; renderAll(); } }), ' Pro-wrestling moveset: 30 moves with real body movement (jabs and chops, suplexes, DDT, powerbomb, running clothesline, dropkick, ground drops, top-rope splash, finishers). A/B pick the move from the situation: running, behind, opponent down, low health, ropes.'));
    if (C.moveset) box.append(el('div', { class: 'row wrap' }, ...C.fighters.map((f, i) => el('label', {}, (f.name || 'Fighter ' + (i + 1)) + ' finisher ', el('select', { onchange: e => { f.finisher = e.target.value; dirty = true; } }, ...NRWrestling.MOVES.filter(m => m.type === 'finisher').map(m => { const o = el('option', { value: m.id }, m.name); if (f.finisher === m.id) o.selected = true; return o; }))))));
    box.append(packPicker('fighting'));
    if (P.wrestle) box.append(el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: () => { tab = 'wrestling'; renderAll(); } }, '🤼 Open the 3D wrestling editor')));
    box.append(el('p', { class: 'hint' }, 'These are the simple 2D fighters used for the PC page and the small 2D fighting ROM. The 3D DS / N64 wrestling games live in their own tab.'));
    C.fighters.forEach((f, i) => box.append(el('div', { class: 'gfxpanel' }, el('b', {}, i ? 'Fighter 2 (computer or player 2)' : 'Fighter 1 (you)'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Name ', el('input', { value: f.name, style: 'width:110px', onchange: e => { f.name = e.target.value; dirty = true; } })),
            el('label', {}, 'Sprite ', el('select', { onchange: e => { f.sprite = e.target.value; dirty = true; } }, ...keys.map(k => { const o = el('option', { value: k }, k); if (k === f.sprite) o.selected = true; return o; }))),
            ...[['hp', 'Health', 40, 300], ['power', 'Power', 0.5, 2], ['speed', 'Speed', 0.5, 1.6]].map(([k, l, mn, mx]) => el('label', {}, l + ' ', el('input', { type: 'number', step: k === 'hp' ? 10 : 0.1, min: mn, max: mx, value: f[k], style: 'width:64px', onchange: e => { f[k] = Math.max(mn, Math.min(mx, +e.target.value)); dirty = true; } })))))));
    box.append(el('div', { class: 'row' }, el('button', { class: 'go', onclick: playFight }, '▶ Play a match'), el('button', { class: 'go', title: 'Real Nintendo DS ROM: plays in DraStic on the RG DS Plus', onclick: exportFightRom }, '⬇ Export simple 2D fighter DS ROM'), el('button', { class: 'alt', title: 'One HTML file: double-click to play with keyboard or Xbox controller', onclick: async () => { await download('match.html', NRPc.fightHTML(P, { images: Object.fromEntries(Object.entries(P.sprites).map(([k, v]) => [k, libUrl(v.image)])) }), 'text/html'); notify('Saved match.html: open it in Edge or Chrome, controller works.'); } }, '💾 Export playable match'), el('button', { class: 'alt', onclick: () => { C.fighters.push({ name: 'Fighter ' + (C.fighters.length + 1), sprite: keys[0], hp: 100, power: 1, speed: 1, color: '#88c' }); dirty = true; renderAll(); } }, '+ Fighter (roster)')));
    main.append(box);
}
async function playFight() {
    const C = fightCfg();
    if (typeof openGameShell !== 'function' || typeof NRPlayMenu === 'undefined') return notify('The game shell is not loaded. Rebuild the studio page.');
    return openGameShell({
        w: 384, h: 216,
        controls: ['Arrows move', 'Z strike', 'X grab / throw', 'C block', 'V taunt', 'Esc pause'],
        hint: C.title + ' — the match is drawn by the same wrestling engine the DS / PC export uses. A+B up close when the momentum bar is full is the finisher.',
        make: async (cv, keys, choice) => {
            const imgs = {};
            for (const [n, s] of Object.entries(P.sprites)) imgs[n] = await loadImage(s.image);
            const G = (typeof NRGameMenus !== 'undefined') ? NRGameMenus : null;
            const session = G ? G.session(P, choice || { mode: 'arcade' }) : { kind: 'arcade', stages: 1 };
            const make = stage => {
                const extra = Math.max(0, stage - 1);
                const fighters = C.fighters.slice(0, 2).map((f, i) => Object.assign({}, f, {
                    hp: (f.hp || 100) + (i ? extra * 25 : 0),
                    power: (f.power || 1) * (i ? 1 + extra * .08 : 1),
                    speed: (f.speed || 1) * (i ? 1 + extra * .04 : 1)
                }));
                const game = NRFight.play(cv, { title: C.title, ring: C.ring || NRFight.DEFAULT.ring, moveset: C.moveset, fighters: fighters }, { keys: keys, keys2: null, images: imgs, sprites: P.sprites, sound: () => { }, manual: true });
                window.__fightInner = game;
                return { game: game, state: game.state, step: () => game.step(1), draw: () => { }, stop: () => game.stop() };
            };
            if (typeof NRGameRun === 'undefined') { const g = make(1); window.__fight = g; return g; }
            const run = NRGameRun.make({
                key: G ? G.scoreKey(P, session.mode) : '', mode: session.kind, stages: session.stages, time: 0,
                make: make,
                step: g => g.step(), draw: () => { },
                over: g => g.state.over ? { win: g.state.over.winner === C.fighters[0].name, text: g.state.over.winner + ' wins by ' + g.state.over.how } : null,
                score: () => 0, bonus: (g, stage) => (stage - 1) * 1000
            });
            window.__fight = run;
            return run;
        }
    });
}

async function exportFightRom() {
    try { const C = fightCfg(), imgs = new Map(); for (const f of C.fighters.slice(0, 2)) { const sp = P.sprites[f.sprite]; if (sp && !imgs.has(sp.image)) imgs.set(sp.image, await imageData(sp.image)); }
        const res = NRKit.buildDSFight(P, { img: r => imgs.get(r) }), out = NRKit.patchROM(await gunzipB64(ROMS.ds_fight), res.block), nm = (C.title || 'fight').replace(/\W+/g, '_');
        await download(nm + '.nds', await withBanner(out.rom), 'application/octet-stream'); notify('Saved ' + nm + '.nds: copy to RG DS Plus roms/NDS, open in DraStic. D-pad moves, A strike, B grab/throw, Y block, X taunt.' + (res.warnings.length ? ' ' + res.warnings.join(' ') : '')); }
    catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}

/* ------------------------------------------------------------------ ring / arena colours for the 2D and N64 wrestlers
   Both engines keep their ring palette in the project. The N64 exporter writes the four main colours into the
   WR64 header; the 2D engine reads the same fields, so one set of controls customises both. */
function fightRGB(v, fb) { if (typeof v === 'string') { const h = v[0] === '#' ? v.slice(1) : v; const n = parseInt(h, 16); return isFinite(n) ? n : (fb || 0); } return v == null ? (fb || 0) : v; }
function fightHex(v, fb) { return '#' + (fightRGB(v, fb) >>> 0).toString(16).padStart(6, '0'); }
function fightRead(h) { const n = parseInt(h.slice(1), 16); return isFinite(n) ? n : 0; }
function fightRing(C) { return C.ring = Object.assign({}, NRFight.DEFAULT.ring, C.ring || {}); }
function fightRingFields(C, commit) {
    const R = fightRing(C), cols = [['floor', 'Ring mat'], ['canvas', 'Canvas edge'], ['apron', 'Apron'], ['rope', 'Ropes'], ['turnbuckle', 'Turnbuckles'], ['crowd', 'Crowd / hall']];
    return [el('div', { class: 'row wrap' }, ...cols.map(([k, n]) => el('label', {}, n + ' ', el('input', { type: 'color', value: fightHex(R[k]), onchange: e => { R[k] = fightRead(e.target.value); commit(); } })))),
        el('div', { class: 'row wrap' }, ...[['crowdOn', 'Crowd'], ['lights', 'Spotlights']].map(([k, n]) => el('label', {}, el('input', { type: 'checkbox', ...(R[k] !== false ? { checked: '' } : {}), onchange: e => { R[k] = e.target.checked; commit(); } }), ' ' + n)))];
}
function fightPreviewEditor(hit) {
    const C = P.fight; if (!C) return el('div', { class: 'hint' }, 'This match has no project data yet.');
    const box = el('div', { class: 'gfxpanel', style: 'margin-top:6px' }, el('b', {}, '🎯 Selected: ' + hit.label));
    const commit = () => { dirty = true; if (typeof PV !== 'undefined') { PV.sig = ''; PV.live = null; } if (typeof pvTick === 'function') pvTick(); };
    if (hit.kind === 'fighter') {
        const f = C.fighters[hit.idx]; if (!f) return box;
        box.append(el('p', { class: 'hint' }, 'Editing fighter ' + (hit.idx + 1) + '. These are the exact values the fight engine plays with.'),
            el('div', { class: 'row wrap' }, el('label', {}, 'Name ', el('input', { value: f.name || '', style: 'width:120px', onchange: e => { f.name = e.target.value; commit(); } })),
                el('label', {}, 'Shirt / shorts colour ', el('input', { type: 'color', value: /^#[0-9a-f]{6}$/i.test(f.color || '') ? f.color : '#e8a33d', onchange: e => { f.color = e.target.value; commit(); } })),
                el('label', {}, 'Health ', el('input', { type: 'number', min: 20, max: 300, step: 10, value: f.hp || 100, style: 'width:64px', onchange: e => { f.hp = Math.max(20, Math.min(300, +e.target.value || 100)); commit(); } })),
                el('label', {}, 'Power ', el('input', { type: 'number', min: .5, max: 2, step: .1, value: f.power || 1, style: 'width:64px', onchange: e => { f.power = Math.max(.5, Math.min(2, +e.target.value || 1)); commit(); } })),
                el('label', {}, 'Speed ', el('input', { type: 'number', min: .5, max: 1.6, step: .1, value: f.speed || 1, style: 'width:64px', onchange: e => { f.speed = Math.max(.5, Math.min(1.6, +e.target.value || 1)); commit(); } }))),
            el('div', { class: 'row wrap' }, el('label', {}, 'Sprite ', el('select', { onchange: e => { f.sprite = e.target.value; commit(); } }, ...Object.keys(P.sprites || {}).map(k => { const o = el('option', { value: k }, k); if (k === f.sprite) o.selected = true; return o; }))),
                el('button', { class: 'alt', onclick: () => { tab = 'chars'; renderAll(); } }, '🧍 Open character editor')));
    } else {
        box.append(el('p', { class: 'hint' }, 'The ring, ropes, apron, crowd and lighting. The same palette is used by the 2D fight engine and the wrestling preview.'),
            el('label', {}, 'Match title ', el('input', { value: C.title || '', style: 'width:180px', onchange: e => { C.title = e.target.value; commit(); } })), ...fightRingFields(C, commit));
    }
    return box;
}

/* ------------------------------------------------------------------ Nintendo 64 wrestling: arena palette and live 3D ring preview
   The preview is drawn with the same software 3D renderer and the same animated people as the games, using the
   project's own cast and WR64 ring colours. Clicking a wrestler opens their look/body controls. */
const W64 = { sel: 0, orbit: .62, zoom: 9.5, timer: 0, refresh: null };
/* The header stores 5-bit channels (the engine's rgb() masks with 31); the editor shows 8-bit hex and the preview
   scales the same numbers, so the picture here and the ROM agree. */
function w64Hex(c) { return NRWrestling64.hex(c); }
function w64Read(h) { return NRWrestling64.fromHex(h); }
function w64Col(c) { return NRWrestling64.col8x3(c); }
function w64Num(obj, k, label, min, max, step) {
    return el('label', {}, label + ' ', el('input', { type: 'number', min: min, max: max, step: step || 1, value: obj[k], style: 'width:64px', onchange: e => { obj[k] = Math.max(min, Math.min(max, +e.target.value)); dirty = true; if (W64.refresh) W64.refresh(); } }));
}
function w64Sel(obj, k, label, names) {
    return el('label', {}, label + ' ', el('select', { onchange: e => { obj[k] = +e.target.value; dirty = true; if (W64.refresh) W64.refresh(); } }, ...names.map((n, i) => { const o = el('option', { value: i }, n); if ((obj[k] | 0) === i) o.selected = true; return o; })));
}
/* Match feel switches: everything the studio engine can dress differently without new art. They live in
   P.wrestle.n64.feel so they save with the project and travel into the Windows / PSX exports. */
/* Create-a-Match: the project's own stipulations. Every switch here is read by the studio match, the Windows page
   and the PSX page; the built-in match types stay untouched, and the game menu lists these after them. */
function w64CustomMatchFields(C) {
    const WM = NRWrestling64;
    if (!Array.isArray(C.custom)) C.custom = [];
    const list = C.custom;
    const set = () => { dirty = true; if (W64.refresh) W64.refresh(); renderAll(); };
    list.forEach((c, i) => {
        if (!c) c = {};
        const d = WM.CUSTOM_DEFAULT();
        c.win = Object.assign({}, d.win, c.win || {});
        c.rules = Object.assign({}, d.rules, c.rules || {});
        if (c.name == null) c.name = d.name;
        if (c.base == null) c.base = d.base;
        if (c.minutes == null) c.minutes = d.minutes;
        list[i] = c;
    });
    const chk = (c, group, key, label) => el('label', { title: '' }, el('input', { type: 'checkbox', ...(c[group][key] ? { checked: '' } : {}), onchange: e => { c[group][key] = e.target.checked; set(); } }), ' ' + label);
    const seld = (c, key, label, opts) => el('label', {}, label + ' ', el('select', { onchange: e => { c[key] = +e.target.value; set(); } }, ...opts.map(([v, n]) => { const o = el('option', { value: v }, n); if ((c[key] | 0) === +v) o.selected = true; return o; })));
    const baseName = c => ((WM.CUSTOM_BASES.find(b => b[0] === (c.base | 0)) || ['', 'Singles'])[1]);
    return el('div', { class: 'gfxpanel', style: 'background:#141026' }, el('b', {}, '🥊 Create-a-Match'),
        el('p', { class: 'hint' }, 'Your own stipulations. They are saved with the project and listed in the game menu right after the built-in match types, and the studio match, the Windows page and the PSX page all play them. The prebuilt .z64 cannot read them: its rules are fixed in C.'),
        el('div', { class: 'row wrap' },
            ...WM.CUSTOM_PRESETS.map(p => el('button', { class: 'mini alt', title: 'add this preset', onclick: () => { list.push(JSON.parse(JSON.stringify(p))); set(); } }, '+ ' + p.name)),
            el('button', { class: 'mini', onclick: () => { list.push(WM.CUSTOM_DEFAULT()); set(); } }, '+ blank match')),
        ...list.map((c, i) => el('details', { class: 'gfxpanel', style: 'background:#191428', ...(i === 0 ? { open: '' } : {}) },
            el('summary', {}, el('b', {}, (c.name || 'Match')), el('span', { class: 'hint' }, '  ' + baseName(c) + ' · ' + (c.minutes ? c.minutes + ' min' : 'no time limit'))),
            el('div', { class: 'row wrap' },
                el('label', {}, 'Name ', el('input', { value: c.name || '', style: 'width:160px', onchange: e => { c.name = e.target.value.slice(0, 22).toUpperCase(); set(); } })),
                seld(c, 'base', 'Base', WM.CUSTOM_BASES),
                seld(c, 'minutes', 'Time', [[0, 'No limit'], [5, '5 min'], [10, '10 min'], [15, '15 min']])),
            el('div', { class: 'row wrap' }, el('b', {}, 'Win by: '),
                chk(c, 'win', 'pin', 'Pinfall'), chk(c, 'win', 'sub', 'Submission'), chk(c, 'win', 'ko', 'Knockout'),
                (c.base | 0) >= 7 ? el('span', { class: 'hint' }, 'escape only (the base stipulation)') : ''),
            el('div', { class: 'row wrap' }, el('b', {}, 'Rules: '),
                chk(c, 'rules', 'dq', 'DQ for chair shots'), chk(c, 'rules', 'ropeBreak', 'Rope breaks'), chk(c, 'rules', 'countOut', 'Count out (10)'), chk(c, 'rules', 'weapons', 'Weapons'),
                chk(c, 'rules', 'blood', 'Blood'), chk(c, 'rules', 'stamina', 'Stamina'), chk(c, 'rules', 'reversals', 'Reversals')),
            el('div', { class: 'row wrap' },
                el('label', {}, el('input', { type: 'checkbox', ...(c.quit ? { checked: '' } : {}), onchange: e => { c.quit = e.target.checked; set(); } }), ' A submission makes them say "I quit"'),
                el('button', { class: 'mini alt', onclick: () => { list.splice(i, 1); set(); } }, 'delete this match')))));
}

function w64FeelFields(C) {
    const F = C.feel = Object.assign(NRWrestling64.FEEL_DEFAULT(), C.feel || {});
    const set = () => { dirty = true; if (W64.refresh) W64.refresh(); };
    const box = (k, n, hint) => el('label', { title: hint || '' }, el('input', { type: 'checkbox', ...(F[k] ? { checked: '' } : {}), onchange: e => { F[k] = e.target.checked; set(); } }), ' ' + n);
    const pick = (k, n, opts) => el('label', {}, n + ' ', el('select', { onchange: e => { F[k] = +e.target.value; set(); } }, ...opts.map(([v, t]) => { const o = el('option', { value: v }, t); if ((F[k] | 0) === +v) o.selected = true; return o; })));
    return el('div', { class: 'gfxpanel', style: 'background:#121522' }, el('b', {}, '🎛 Match feel and arena dressing'),
        el('p', { class: 'hint' }, 'These switches are read by the studio match engine (Test Play, the Windows page and ZIP, the PSX page) and saved with the project. The prebuilt .z64 has its own fixed rules and does not read them.'),
        el('div', { class: 'row wrap' }, box('stamina', 'Stamina bar', 'spending stamina slows movement, cuts damage and empties the run bar'),
            box('weapons', 'Chairs and tables', 'TLC gets chairs, tables and a ladder; G picks a chair up and the chair adds damage'),
            box('wakeTaunt', 'Wake-up taunt', 'V over a downed opponent builds spirit instead of attacking'),
            box('blood', 'Blood', 'heavy head damage draws blood and shows on the wrestler'),
            box('ramp', 'Entrance ramp', 'stage, tron and ramp behind the ring'),
            box('barricades', 'Barricades', 'crowd barrier and ringside monitors'),
            box('rig', 'Lighting rig', 'overhead truss and spotlights'),
            box('matLogo', 'Mat logo', 'promotion logo painted on the canvas'),
            box('signs', 'Crowd signs', 'handheld signs and camera flashes in the crowd')),
        el('div', { class: 'row wrap' }, pick('camStyle', 'Camera', [[0, 'Hard cam'], [1, 'Broadcast'], [2, 'Ringside']]),
            pick('reversal', 'Reversals', [[0, 'Off'], [1, 'Normal'], [2, 'Wild']]),
            el('button', { class: 'mini alt', onclick: () => { C.feel = NRWrestling64.FEEL_DEFAULT(); dirty = true; renderAll(); } }, 'reset feel')));
}
function w64ArenaFields(C) {
    const col = C.colors = Object.assign({}, NRWrestling64.DEFAULT().colors, C.colors || {});
    const set = () => { dirty = true; if (W64.refresh) W64.refresh(); };
    const preset = a => { C.colors = { ring: a.colors.ring.slice(), mat: a.colors.mat.slice(), rope: a.colors.rope.slice(), apron: a.colors.apron.slice() }; C.crowd = a.crowd; C.lights = a.lights; C.logo = a.logo; C.arena = a.id; set(); renderAll(); };
    return el('div', { class: 'gfxpanel', style: 'background:#121522' }, el('b', {}, '🏟 Arena palette and crowd'),
        el('p', { class: 'hint' }, 'The four colours and the three switches are written into the N64 ROM header. The palette is the hardware\'s 15-bit one (5 bits a channel), which is why the picker snaps.'),
        el('div', { class: 'row wrap' }, el('b', {}, 'AKI venue looks: '), ...NRWrestling64.ARENAS.map(a => el('button', { class: 'alt mini', title: a.hint, onclick: () => preset(a) }, a.name))),
        el('div', { class: 'row wrap' }, ...[['ring', 'Ring frame'], ['mat', 'Mat'], ['rope', 'Ropes'], ['apron', 'Apron']].map(([k, n]) => el('label', {}, n + ' ', el('input', { type: 'color', value: w64Hex(col[k]), onchange: e => { col[k] = w64Read(e.target.value); set(); } })))),
        el('div', { class: 'row wrap' }, ...[['crowd', 'Crowd'], ['lights', 'Spotlights'], ['logo', 'Logo / tron']].map(([k, n]) => el('label', {}, el('input', { type: 'checkbox', ...(C[k] ? { checked: '' } : {}), onchange: e => { C[k] = e.target.checked; set(); } }), ' ' + n))));
}
function w64LookFields(w, i) {
    /* Every control is one byte the cartridge reads, picked by the name of the art it draws: the 16 shirt designs,
       the 12 trunk styles, the 12 painted faces plus Auto, the four body builds and the three weight classes. The
       two colour bands snap to the 32 colours the engine's palette can draw. */
    const WM = NRWrestling64, L = () => WM.lookOf(w, i);
    const line = el('p', { class: 'hint' }, WM.lookText(w, i));
    const touch = () => { dirty = true; line.textContent = WM.lookText(w, i); if (W64.refresh) W64.refresh(); };
    const sel = (label, key, names, title) => el('label', { title: title || '' }, label + ' ',
        el('select', { onchange: e => { WM.setLook(w, key, +e.target.value); touch(); } },
            ...names.map((n, k) => { const o = el('option', { value: k }, n); if (L()[key] === k) o.selected = true; return o; })));
    const colour = (label, key, pal, hint) => el('label', { title: hint || '' }, label + ' ',
        el('input', { type: 'color', value: pal[L()[key] % pal.length], onchange: e => { WM.setLook(w, key, key === 'bootColor' ? WM.nearestBoots(e.target.value) : WM.nearestTrunks(e.target.value)); touch(); } }));
    return [
        el('div', { class: 'row wrap' }, el('b', {}, 'Look: '), sel('Body', 'sex', ['Male', 'Female']),
            sel('Skin', 'skin', WM.SKIN.map((_, k) => 'Tone ' + (k + 1))), sel('Hair', 'hair', WM.HAIR_STYLES),
            sel('Hair colour', 'hairColor', WM.HAIR.map((_, k) => 'Colour ' + (k + 1))), sel('Eyes', 'eyes', WM.EYE_COLOURS),
            sel('Face', 'face', WM.FACES, 'the cartridge\'s 12 painted faces; Auto lets the body decide')),
        el('div', { class: 'row wrap' }, el('b', {}, 'Outfit: '), sel('Shirt', 'shirt', WM.SHIRTS),
            sel('Trunks style', 'trunkStyle', WM.TRUNK_STYLES),
            colour('Trunks colour', 'trunkColor', WM.TRUNKS), colour('Boots colour', 'bootColor', WM.BOOTS),
            colour('Accent', 'accent', WM.TRUNKS, 'the singlet\'s main colour and the trim on trunks and boots'),
            sel('Body build', 'build', WM.BUILDS), sel('Weight class', 'weight', WM.WEIGHTS, 'the cartridge draws the body size and bulk from Light / Medium / Heavy')),
        line,
        el('p', { class: 'hint' }, 'Skin, hair and the colour bands are the engine\'s own 32-colour tables, so a picker snaps to a colour the cartridge can actually draw (a narrow band on purpose, like the tights in the AKI games). The face list is the twelve prerendered faces the ROM paints on the head.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Name ', el('input', { value: w.name || '', style: 'width:140px', onchange: e => { w.name = e.target.value.slice(0, 15); dirty = true; } })),
            el('label', {}, 'Entrance theme ', el('select', { onchange: e => { w.preset = +e.target.value; dirty = true; if (W64.refresh) W64.refresh(); } }, ...['Rock', 'Dark', 'Punk'].map((n, k) => { const o = el('option', { value: k }, n); if ((w.preset | 0) === k) o.selected = true; return o; }))),
            w64Num(w, 'key', 'Theme key', 0, 11, 1), w64Num(w, 'tempo', 'Theme tempo', 60, 200, 4),
            el('label', {}, 'Role ', el('select', { onchange: e => { w.heel = +e.target.value; dirty = true; } }, ...[['0', 'Face'], ['1', 'Heel']].map(([v, n]) => { const o = el('option', { value: v }, n); if ((w.heel ? 1 : 0) === +v) o.selected = true; return o; })))),
        el('p', { class: 'hint' }, 'The entrance theme is written in AKI\'s song format — notes and commands a player reads sixty times a second — so it costs about 2 KB instead of the 4,050 bytes a second a recorded sample would. The theme, key and tempo are what the N64 ROM plays: preset picks the arrangement (Rock, Dark, Punk), key the scale root and tempo the speed.'),
        el('div', { class: 'row wrap' }, el('b', {}, 'Stats (%): '), ...[['power', 'Power'], ['tough', 'Toughness'], ['speed', 'Speed'], ['gain', 'Momentum']].map(([k, n]) => w64Num(w, k, n, 0, 100, 5)))
    ];
}
function w64RGB(hex) { const s = String(hex || '#888888').replace('#', ''); return [0, 2, 4].map(i => parseInt(s.slice(i, i + 2), 16) || 0); }
function w64Style(c) {
    /* the match engine paints the face and cloth too, so the preview asks it for the style: one source of truth */
    if (typeof NRAki !== 'undefined' && NRAki.style) return NRAki.style(c);
    /* the engine's own tables, so the preview wears exactly what the ROM draws: 8 skins, 8 hair colours, the 32-colour
       trunks and boot bands, and a singlet in the trunks colour */
    const H = ['short', 'long', 'bun', 'curly', 'bald', 'mohawk', 'ponytail', 'crewcut'];
    const pick = (pal, i) => pal[((i | 0) % pal.length + pal.length) % pal.length];
    const L = NRWrestling64.lookOf(c, 0);
    const trunks = pick(NRWrestling64.TRUNKS, L.trunkColor), boots = pick(NRWrestling64.BOOTS, L.bootColor), accent = pick(NRWrestling64.TRUNKS, L.accent);
    return { skin: w64RGB(pick(NRWrestling64.SKIN, L.skin)), hair: w64RGB(pick(NRWrestling64.HAIR, L.hairColor)), hairStyle: H[L.hair],
        shirt: L.shirt ? w64RGB(accent) : w64RGB(pick(NRWrestling64.SKIN, L.skin)), pants: w64RGB(trunks), shoes: w64RGB(boots),
        height: (L.sex ? .95 : 1) + L.weight * .02, bulk: (L.sex ? .92 : 1.08) + L.weight * .07, eye: [60, 44, 30] };
}
function wrestle64Scene(C, R) {
    const cv = el('canvas', { width: 320, height: 240, style: 'width:100%;max-width:440px;image-rendering:pixelated;border-radius:6px;background:#080a12;display:block;cursor:pointer' });
    const label = el('b', { style: 'color:#ffd84a' }, 'Click a wrestler');
    const hint = el('span', { class: 'hint' }, ' — click any wrestler to open their look and body controls.');
    if (!R.length) return el('div', { class: 'hint' }, 'Add at least two wrestlers in Assets > Characters to see the 3D ring.');
    const R3 = NR3D.create(320, 240); R3.fx = true; R3.sun = true;
    let boxes = [], actors = [], actorKey = '';
    const draw = () => {
        if (!cv.isConnected) { if (W64.timer) clearInterval(W64.timer); W64.timer = 0; W64.refresh = null; return; }
        const g = cv.getContext('2d'), W = 320, H = 240, raw = C.colors || NRWrestling64.DEFAULT().colors,
            col = { ring: w64Col(raw.ring), mat: w64Col(raw.mat), rope: w64Col(raw.rope), apron: w64Col(raw.apron), title: raw.title };
        const ang = W64.orbit * Math.PI * 2, dist = W64.zoom, cx = Math.cos(ang) * dist, cz = Math.sin(ang) * dist;
        R3.begin({ x: cx, y: 4.7, z: cz, yaw: Math.atan2(-cx, -cz), pitch: Math.atan2(1.25 - 4.7, dist), fov: 1.07 },
            { top: [17, 18, 34], bottom: [58, 45, 48], fog: [24, 22, 34], fogNear: 17, fogFar: 65, ambient: .68 });
        R3.floor(-22, -22, 22, 22, 0, [55, 52, 58], [44, 42, 48], 2);
        /* crowd stands and tron */
        if (C.crowd) for (let r = 0; r < 4; r++) { const yy = .8 + r * .55, zz = -7.4 - r * .8; for (let x = -10; x <= 10; x += 1.25) { R3.box(x, yy - .55, zz, .7, .75, .45, [38 + r * 8, 34 + r * 7, 48 + r * 8]); R3.sphere(x, yy + .22, zz, .22, [135 + r * 12, 110 + r * 9, 96 + r * 7], 3, 6); } }
        R3.box(0, 3.2, -11.8, 13, 4.6, .4, [25, 27, 40]); if (C.logo) { R3.box(0, 4.4, -11.5, 7.2, 2.2, .08, [185, 132, 40]); R3.box(0, 4.42, -11.42, 6.4, 1.6, .05, [36, 26, 18]); }
        /* ring: apron, mat, turnbuckle posts, three ropes per side */
        R3.box(0, 0, 0, 11, .42, 11, col.apron); R3.box(0, .42, 0, 9.7, .16, 9.7, col.mat);
        for (let i = 0; i < 9; i++) R3.box(-4.4 + i * 1.1, .6, 0, .04, .012, 9.2, i % 2 ? [225, 220, 210] : [180, 40, 44]);
        for (const sx of [-4.9, 4.9]) for (const sz of [-4.9, 4.9]) { R3.box(sx, .42, sz, .32, 2.55, .32, col.ring); R3.box(sx, 1.9, sz, .44, .2, .44, col.apron); }
        for (let k = 0; k < 3; k++) { const yy = .88 + k * .46; R3.box(0, yy, -5.0, 9.8, .075, .075, col.rope); R3.box(0, yy, 5.0, 9.8, .075, .075, col.rope); R3.box(-5.0, yy, 0, .075, .075, 9.8, col.rope); R3.box(5.0, yy, 0, .075, .075, 9.8, col.rope); }
        /* ring steps and commentary table */
        R3.box(6.4, 0, 0, 1.4, .65, 2.2, [42, 44, 54]); R3.box(-6.8, 0, 2.6, 2.8, .75, 1.1, [30, 32, 44]); R3.box(-6.8, .75, 2.6, 2.8, .08, 1.2, [90, 62, 40]);
        /* wrestlers */
        const key = R.map(c => [c.skin, c.hair, c.hairc, c.top, c.pants, c.boots, c.height, c.build, c.eyes, c.beard, c.paint, c.pattern].join('.')).join('|');
        if (key !== actorKey) { actors = R.map((c, i) => { const a = NRAnim.actor(w64Style(c), 80 + i); a.x = 0; a.z = 0; return a; }); actorKey = key; }
        const n = Math.min(actors.length, 4), pos = n <= 2 ? [[-1.4, 0], [1.4, 0]] : [[-1.5, -1.5], [1.5, -1.5], [-1.5, 1.5], [1.5, 1.5]];
        boxes = [];
        actors.slice(0, 4).forEach((a, i) => { const q = pos[i] || [0, 0]; a.x = q[0]; a.z = q[1]; a.y = .58; a.yaw = Math.atan2(-q[0], -q[1]); a.look = { x: 0, y: 1.4, z: 0 }; a.update(.13, { speed: 0, grounded: true, yaw: a.yaw }); NRAnim.draw(R3, a, { lod: 0 }); const f = R3.project(a.x, .58, a.z), h = R3.project(a.x, .58 + 1.85 * (a.style.height || 1), a.z); if (f && h) { const w = Math.max(10, Math.abs(f[1] - h[1]) * .34); boxes.push({ idx: i, x0: f[0] - w, y0: h[1] - 8, x1: f[0] + w, y1: f[1] + 6 }); } });
        R3.end(g);
        /* arena lighting beams and a chrome title */
        if (C.lights) for (const lx of [58, 160, 262]) { g.fillStyle = 'rgba(255,244,200,.07)'; g.beginPath(); g.moveTo(lx, 0); g.lineTo(lx - 72, 174); g.lineTo(lx + 72, 174); g.closePath(); g.fill(); }
        g.fillStyle = 'rgba(4,5,10,.78)'; g.fillRect(0, 0, 320, 22); g.fillStyle = '#ffd84a'; g.font = 'bold 10px monospace'; g.textAlign = 'left'; g.fillText('NOTAREAL WRESTLING 64', 7, 14);
        g.textAlign = 'right'; g.fillStyle = '#fff'; g.font = '9px monospace'; g.fillText((C.colors && C.colors.title) || (R[W64.sel] && R[W64.sel].name) || '', 313, 14);
        g.fillStyle = 'rgba(4,5,10,.7)'; g.fillRect(0, 222, 320, 18); g.textAlign = 'left'; g.font = '8px monospace'; g.fillStyle = '#9fe8ff'; g.fillText('CLICK A WRESTLER  ·  DRAG ORBIT / ZOOM BELOW  ·  ' + Math.min(R.length, 4) + ' IN RING', 7, 234);
        const sel = boxes[W64.sel]; if (sel) { g.save(); g.strokeStyle = '#ffd23c'; g.lineWidth = 2; g.setLineDash([5, 4]); g.strokeRect(sel.x0, sel.y0, sel.x1 - sel.x0, sel.y1 - sel.y0); g.setLineDash([]); g.strokeStyle = '#fff'; g.beginPath(); g.moveTo((sel.x0 + sel.x1) / 2, sel.y0 - 12); g.lineTo((sel.x0 + sel.x1) / 2 - 5, sel.y0 - 4); g.lineTo((sel.x0 + sel.x1) / 2 + 5, sel.y0 - 4); g.closePath(); g.fill(); g.restore(); }
    };
    const opt = el('div', { class: 'row wrap' }, el('label', {}, 'Orbit ', el('input', { type: 'range', min: 0, max: 1, step: .01, value: W64.orbit, onchange: e => { W64.orbit = +e.target.value; draw(); } })),
        el('label', {}, 'Zoom ', el('input', { type: 'range', min: 7, max: 15, step: .2, value: W64.zoom, onchange: e => { W64.zoom = +e.target.value; draw(); } })),
        el('button', { class: 'alt mini', onclick: () => { W64.orbit = .62; W64.zoom = 9.5; W64.refresh = draw; renderAll(); } }, 'Reset camera'));
    cv.onclick = e => {
        const r = cv.getBoundingClientRect(), sx = (e.clientX - r.left) * cv.width / Math.max(1, r.width), sy = (e.clientY - r.top) * cv.height / Math.max(1, r.height);
        const hit = boxes.find(q => sx >= q.x0 && sx <= q.x1 && sy >= q.y0 && sy <= q.y1);
        if (!hit) return; W64.sel = hit.idx; const w = R[hit.idx]; label.textContent = 'Selected: ' + ((w && w.name) || ('Wrestler ' + (hit.idx + 1)));
        const card = document.getElementById('w64card-' + hit.idx); if (card) { card.open = true; try { card.scrollIntoView({ block: 'nearest', behavior: 'smooth' }); } catch (err) { } }
    };
    const wrap = el('div', { class: 'gfxpanel', style: 'background:#0b0d17;border-color:#3a3355' },
        el('div', { class: 'row wrap' }, el('b', { style: 'color:#ffd84a' }, '🕹 Live 3D ring'), hint), cv, el('div', { class: 'row wrap' }, label, opt),
        el('p', { class: 'hint' }, 'This is the project’s real cast and ring palette drawn in 3D, at the same camera scale as the wrestling engine. Clicking a wrestler selects that card below; colours, face, body and outfit update here immediately.'));
    if (W64.timer) clearInterval(W64.timer);
    W64.refresh = draw; setTimeout(draw, 0); W64.timer = setInterval(draw, 140);
    return wrap;
}

/* ------------------------------------------------------------------ shared 3D wrestling preview (main picture + N64 panel)
   The live preview and the N64 tab both call this renderer, so the ring, cast, crowd and camera match. */
function w64Changed() { dirty = true; if (typeof PV !== 'undefined') { PV.sig = ''; PV.live = null; } if (W64.refresh) W64.refresh(); if (typeof pvTick === 'function') pvTick(); }
function w64Render(g, C, R, st) {
    const W = 320, H = 240, R3 = st.R3 || (st.R3 = NR3D.create(W, H)); R3.fx = true; R3.sun = true;
    const rawc = C.colors || NRWrestling64.DEFAULT().colors,
        col = { ring: w64Col(rawc.ring), mat: w64Col(rawc.mat), rope: w64Col(rawc.rope), apron: w64Col(rawc.apron) };
    st.t = (st.t || 0) + .13;
    const ang = (st.orbit == null ? .62 : st.orbit) * Math.PI * 2, dist = st.zoom || 10.2, cx = Math.cos(ang) * dist, cz = Math.sin(ang) * dist;
    R3.begin({ x: cx, y: 4.7, z: cz, yaw: Math.atan2(-cx, -cz), pitch: Math.atan2(1.25 - 4.7, dist), fov: 1.07 },
        { top: [17, 18, 34], bottom: [58, 45, 48], fog: [24, 22, 34], fogNear: 17, fogFar: 65, ambient: .68 });
    R3.floor(-22, -22, 22, 22, 0, [55, 52, 58], [44, 42, 48], 2);
    if (C.crowd) for (let r = 0; r < 4; r++) { const yy = .8 + r * .55, zz = -7.4 - r * .8; for (let x = -10; x <= 10; x += 1.25) { R3.box(x, yy - .55, zz, .7, .75, .45, [38 + r * 8, 34 + r * 7, 48 + r * 8]); R3.sphere(x, yy + .22, zz, .22, [135 + r * 12, 110 + r * 9, 96 + r * 7], 3, 6); } }
    R3.box(0, 3.2, -11.8, 13, 4.6, .4, [25, 27, 40]); if (C.logo) { R3.box(0, 4.4, -11.5, 7.2, 2.2, .08, [185, 132, 40]); R3.box(0, 4.42, -11.42, 6.4, 1.6, .05, [36, 26, 18]); }
    R3.box(0, 0, 0, 11, .42, 11, col.apron); R3.box(0, .42, 0, 9.7, .16, 9.7, col.mat);
    for (let i = 0; i < 9; i++) R3.box(-4.4 + i * 1.1, .6, 0, .04, .012, 9.2, i % 2 ? [225, 220, 210] : [180, 40, 44]);
    for (const sx of [-4.9, 4.9]) for (const sz of [-4.9, 4.9]) { R3.box(sx, .42, sz, .32, 2.55, .32, col.ring); R3.box(sx, 1.9, sz, .44, .2, .44, col.apron); }
    for (let k = 0; k < 3; k++) { const yy = .88 + k * .46; R3.box(0, yy, -5.0, 9.8, .075, .075, col.rope); R3.box(0, yy, 5.0, 9.8, .075, .075, col.rope); R3.box(-5.0, yy, 0, .075, .075, 9.8, col.rope); R3.box(5.0, yy, 0, .075, .075, 9.8, col.rope); }
    R3.box(6.4, 0, 0, 1.4, .65, 2.2, [42, 44, 54]); R3.box(-6.8, 0, 2.6, 2.8, .75, 1.1, [30, 32, 44]); R3.box(-6.8, .75, 2.6, 2.8, .08, 1.2, [90, 62, 40]);
    const key = R.map(c => [c.skin, c.hair, c.hairc, c.top, c.pants, c.boots, c.height, c.build, c.eyes, c.beard, c.paint, c.pattern].join('.')).join('|');
    if (key !== st.actorKey) { st.actors = R.map((c, i) => NRAnim.actor(w64Style(c), 80 + i)); st.actorKey = key; }
    const n = Math.min(st.actors.length, 4), pos = n <= 2 ? [[-1.4, 0], [1.4, 0]] : [[-1.5, -1.5], [1.5, -1.5], [-1.5, 1.5], [1.5, 1.5]], live = st.match && st.match.fighters, dt = st.dt || .13;
    const boxes = [];
    st.actors.slice(0, 4).forEach((a, i) => {
        let q = pos[i] || [0, 0], speed = 0, yaw = Math.atan2(-q[0], -q[1]), down = 0;
        if (live && live[i]) { const f = live[i]; q = [f.x, f.z]; yaw = f.yaw; speed = f.speed || 0; down = f.down || 0; if (f.anim && f.animTag !== a.__tag) { try { a.play(f.anim, { fade: .06 }); } catch (e) { } a.__tag = f.animTag; } }
        a.x = q[0]; a.z = q[1]; a.y = .58; a.yaw = yaw; a.look = { x: 0, y: 1.4, z: 0 };
        a.update(dt, { speed: speed, grounded: true, yaw: yaw });
        if (down) { a.pose.lean = 1.38; a.pose.y = -.3; a.pose.aLp = .5; a.pose.aRp = .5; }
        NRAnim.draw(R3, a, { lod: 0 });
        const f2 = R3.project(a.x, .58, a.z), h2 = R3.project(a.x, .58 + 1.85 * (a.style.height || 1), a.z);
        if (f2 && h2) { const w = Math.max(10, Math.abs(f2[1] - h2[1]) * .34); boxes.push({ idx: i, x0: f2[0] - w, y0: h2[1] - 8, x1: f2[0] + w, y1: f2[1] + 6 }); }
    });
    R3.end(g);
    st.boxes = boxes;
    return boxes;
}
function w64Bracket(g, boxes, sel) {
    if (sel == null) return;
    const idx = String(sel).indexOf('wrestler:') === 0 ? +String(sel).split(':')[1] : String(sel).indexOf('fighter:') === 0 ? +String(sel).split(':')[1] : -1;
    const b = boxes.find(q => q.idx === idx); if (!b) return;
    g.save(); g.strokeStyle = '#ffd23c'; g.lineWidth = 2; g.setLineDash([5, 4]); g.strokeRect(b.x0, b.y0, b.x1 - b.x0, b.y1 - b.y0); g.setLineDash([]); g.strokeStyle = '#fff'; g.beginPath(); g.moveTo((b.x0 + b.x1) / 2, b.y0 - 12); g.lineTo((b.x0 + b.x1) / 2 - 5, b.y0 - 4); g.lineTo((b.x0 + b.x1) / 2 + 5, b.y0 - 4); g.closePath(); g.fill(); g.restore();
}
function w64LivePreview(P) {
    const C = NRWrestling64.settings(P), R = (castInit(), NRKit.castFor(P, 'wrestling')).slice(0, 4), st = { orbit: .62, zoom: 10.2 };
    const api = { mode: 'wrestle64', state: st, sel: null, step() { },
        draw(g) {
            const boxes = w64Render(g, C, R, st);
            w64Bracket(g, boxes, api.sel);
            g.fillStyle = 'rgba(4,5,10,.8)'; g.fillRect(0, 0, 320, 20);
            g.fillStyle = '#ffd84a'; g.font = 'bold 9px monospace'; g.textAlign = 'left'; g.fillText((P.meta && P.meta.title ? P.meta.title : 'WRESTLING 64').toUpperCase().slice(0, 25), 6, 13);
            g.textAlign = 'right'; g.fillStyle = '#9fe8ff'; g.fillText((NRWrestling64.MATCHES[C.matchType] || {}).name || 'SINGLES', 314, 13);
            g.fillStyle = 'rgba(4,5,10,.65)'; g.fillRect(0, 226, 320, 14); g.textAlign = 'left'; g.fillStyle = '#cfd8ff'; g.font = '7px monospace'; g.fillText('CLICK A WRESTLER TO EDIT  ·  ' + Math.min(R.length, 4) + ' IN THE RING', 6, 236);
        },
        pick(sx, sy) {
            const b = (st.boxes || []).find(q => sx >= q.x0 && sx <= q.x1 && sy >= q.y0 && sy <= q.y1);
            if (b) { const w = R[b.idx]; return { src: 'wrestler:' + b.idx, kind: 'fighter', idx: b.idx, label: (w && w.name) || ('Wrestler ' + (b.idx + 1)), w64: true }; }
            return { src: 'ring', kind: 'ring', label: 'Ring and arena', w64: true };
        },
        caption: '🤼 Wrestling 64 — the 3D ring, crowd, ropes, mat and your cast. Click a wrestler to edit their look; the Wrestling tab writes the same data into the ROM.' };
    return api;
}
function wrestle64PreviewEditor(hit) {
    const C = NRWrestling64.settings(P), R = (castInit(), NRKit.castFor(P, 'wrestling')), box = el('div', { class: 'gfxpanel', style: 'margin-top:6px' }, el('b', {}, '🎯 Selected: ' + hit.label));
    const commit = () => { dirty = true; if (typeof PV !== 'undefined') { PV.sig = ''; PV.live = null; } if (typeof pvTick === 'function') pvTick(); };
    if (hit.kind === 'fighter' && R[hit.idx]) {
        const w = R[hit.idx];
        box.append(el('p', { class: 'hint' }, 'This is a shared cast wrestler. The face, body, outfit and stats below are exactly what the N64 engine reads when it builds the match.'), ...w64LookFields(w, hit.idx),
            el('div', { class: 'row wrap' }, el('label', {}, 'Finisher ', el('select', { onchange: e => { w.fin64 = +e.target.value; w.n64moves = NRWrestling64.slots(w); commit(); } }, ...NRWrestling64.MOVES.filter(m => m.type === 'finish').map(m => { const o = el('option', { value: m.id }, m.name); if (NRWrestling64.finisherIndex(w) === m.id) o.selected = true; return o; }))),
                el('button', { class: 'alt', onclick: () => { tab = 'wrestling'; renderAll(); } }, '🏟 Open the full wrestling editor')));
    } else {
        box.append(el('p', { class: 'hint' }, 'The N64 arena palette and switches. These are written into the .z64 header and used by this 3D ring preview.'),
            el('div', { class: 'row wrap' }, el('label', {}, 'Match ', el('select', { onchange: e => { C.matchType = +e.target.value; commit(); } }, ...NRWrestling64.MATCHES.map(m => { const o = el('option', { value: m.id }, m.name); if (C.matchType === m.id) o.selected = true; return o; }))),
                el('label', {}, 'Arena ', el('select', { onchange: e => { C.arena = +e.target.value; commit(); } }, ...[[0, 'Arena'], [1, 'Backyard'], [2, 'Cage / underground']].map(([v, n]) => { const o = el('option', { value: v }, n); if (C.arena === v) o.selected = true; return o; }))),
                el('label', {}, 'Minutes ', el('input', { type: 'number', min: 1, max: 30, value: C.minutes, style: 'width:56px', onchange: e => { C.minutes = +e.target.value; commit(); } }))),
            w64ArenaFields(C));
    }
    return box;
}
function wrestlingTab(main) {
    const box = el('div', { class: 'pane' });
    box.append(el('h2', {}, '🤼 Wrestling (3D)'), el('p', { class: 'hint' }, 'The 3D ring game: a real mat, ropes, turnbuckles, crowd and 2 to 4 wrestlers from your shared cast. This tab is separate from the 2D fighting game. The live picture above is the 3D match; click a wrestler in it to edit their face, body and outfit. Story Mode and Create a Wrestler are part of the game in Test Play and the Windows download.'));
    box.append(el('div', { class: 'row wrap' }, el('b', {}, 'Console: ' + ((P.console || 'ds').toUpperCase()) + '. '), el('span', { class: 'hint' }, P.console === 'n64' ? 'The Nintendo 64 build uses the AKI-inspired Wrestling 64 engine.' : P.console === 'ds' ? 'The DS build uses the ICW 3D wrestling engine.' : 'This console plays the match in the studio; the DS / N64 ROMs use their own 3D engines.'),
        el('button', { class: 'alt', onclick: () => { tab = 'fight'; renderAll(); } }, '👊 Open 2D fighting instead')));
    if (P.console === 'n64') wrestle64Panel(box); else { wrestlePanel(box); wrestle64Panel(box); }
    main.append(box);
}

/* A 3D exhibition match in the same ring renderer as the preview. It is a studio sparring mode, not the N64
   program itself: the .z64 build adds the full AKI rules, reversals, limb damage, rope breaks and move lab. */
function w64PlayGame(P, keys) {
    const C = NRWrestling64.settings(P), R = (castInit(), NRKit.castFor(P, 'wrestling')).slice(0, 2);
    if (!R.length) { const c = NRKit.CAST_NEW(P.cast.length); c.name = 'Wrestler'; P.cast.push(c); R.push(c); }
    if (R.length < 2) R.push(R[0]);
    const st = { orbit: .62, zoom: 9.8, dt: 1 / 60, match: { fighters: [] } }, F = st.match.fighters;
    const mk = (i) => ({ x: i ? 1.35 : -1.35, z: 0, yaw: i ? Math.PI : 0, hp: 110, spirit: 0, down: 0, hurt: 0, atkCd: 0, speed: 0, block: false, anim: '', animTag: 0, pin: 0 });
    F.push(mk(0), mk(1));
    const names = [R[0].name || 'You', R[1].name || 'Rival'];
    let timer = Math.max(1, C.minutes || 5) * 60, over = null, pinT = 0, prevZ = false, prevX = false, prevV = false, aiBlock = 0;
    const api = { state: { F, over: null, timer: timer }, stop: () => { } };
    const dist = (a, b) => Math.hypot(a.x - b.x, a.z - b.z);
    const face = (a, b) => { a.yaw = Math.atan2(b.x - a.x, b.z - a.z); };
    const hit = (a, b, dmg, anim, knock) => {
        if (a.atkCd > 0 || a.down > 0 || over) return;
        a.atkCd = anim === 'kick' ? .62 : .38; a.anim = anim; a.animTag++;
        const d = dist(a, b); if (d > 1.5) return;
        if (b.block && Math.random() < .55) { a.spirit = Math.min(100, a.spirit + 3); return; }
        b.hp = Math.max(0, b.hp - dmg); b.hurt = .3; b.anim = 'hurt'; b.animTag++;
        a.spirit = Math.min(100, a.spirit + (anim === 'kick' ? 14 : 8));
        if (knock && b.hp > 0) b.down = 1.5;
        if (b.hp <= 0) { b.down = 4; b.hp = 0; }
    };
    api.step = k => {
        k = k || {}; if (over) return;
        timer = Math.max(0, timer - 1 / 60); api.state.timer = timer;
        const p = F[0], ai = F[1];
        F.forEach(f => { f.atkCd = Math.max(0, f.atkCd - 1 / 60); f.hurt = Math.max(0, f.hurt - 1 / 60); f.pin = 0; });
        const z = !!(k.z || k.Z), x = !!(k.x || k.X), v = !!(k.v || k.V), pressZ = z && !prevZ, pressX = x && !prevX, pressV = v && !prevV;
        prevZ = z; prevX = x; prevV = v;
        /* walk, always facing the rival */
        let dx = 0, dz = 0;
        if (k.ArrowLeft) dx--; if (k.ArrowRight) dx++; if (k.ArrowUp) dz--; if (k.ArrowDown) dz++;
        if (p.down > 0) { p.down = Math.max(0, p.down - 1 / 60); p.speed = 0; if (!p.down) { p.hp = 35; } }
        else {
            const l = Math.hypot(dx, dz) || 1; p.x += dx / l * 2.3 / 60; p.z += dz / l * 2.3 / 60; p.speed = dx || dz ? 1.7 : 0;
            p.x = Math.max(-4.2, Math.min(4.2, p.x)); p.z = Math.max(-4.2, Math.min(4.2, p.z));
            p.block = !!k.c || !!k.C; face(p, ai);
            if (pressZ && ai.down > 0 && dist(p, ai) < 1.35) { pinT = 3; p.anim = 'punch'; p.animTag++; }
            else if (pressZ) hit(p, ai, 6, 'punch', false);
            if (pressX) hit(p, ai, 12, 'kick', true);
            if (pressV && p.spirit < 100) { p.spirit = Math.min(100, p.spirit + 16); p.anim = 'shout'; p.animTag++; }
        }
        /* the CPU closes in, blocks sometimes and takes its openings */
        if (ai.down > 0) { ai.down = Math.max(0, ai.down - 1 / 60); ai.speed = 0; if (!ai.down) ai.hp = 35; }
        else {
            aiBlock = Math.max(0, aiBlock - 1 / 60); if (aiBlock <= 0 && Math.random() < .012) aiBlock = .45;
            ai.block = aiBlock > 0;
            const d = dist(ai, p); face(ai, p);
            if (d > 1.28) { ai.x += (p.x - ai.x) / d * 1.65 / 60; ai.z += (p.z - ai.z) / d * 1.65 / 60; ai.speed = 1.3; }
            else { ai.speed = 0; if (ai.atkCd <= 0 && Math.random() < .035) hit(ai, p, 5, 'punch', false); }
            ai.x = Math.max(-4.2, Math.min(4.2, ai.x)); ai.z = Math.max(-4.2, Math.min(4.2, ai.z));
        }
        if (pinT > 0) {
            if (ai.down > 0 && dist(p, ai) < 1.45) { pinT -= 1 / 60; p.anim = 'punch'; p.animTag++; if (pinT <= 0) over = { win: true, text: 'PIN! ' + names[0] + ' WINS' }; }
            else pinT = 0;
        }
        if (p.hp <= 0 && !p.down) { p.down = 4; }
        if (ai.hp <= 0 && !ai.down) { ai.down = 4; }
        if (timer <= 0 && !over) over = { win: p.hp >= ai.hp, text: 'TIME! ' + (p.hp >= ai.hp ? names[0] : names[1]) + ' WINS' };
        api.state.over = over;
    };
    api.draw = g => {
        w64Render(g, C, R, st);
        g.save();
        g.fillStyle = 'rgba(5,6,12,.86)'; g.fillRect(0, 0, 320, 30);
        for (const [i, f] of F.entries()) {
            const x = i ? 180 : 8, w = 132, n = names[i], hp = Math.max(0, f.hp) / 110;
            g.fillStyle = '#ffd84a'; g.font = 'bold 8px monospace'; g.textAlign = 'left'; g.fillText(n.toUpperCase().slice(0, 15), x, 9);
            g.fillStyle = '#321820'; g.fillRect(x, 12, w, 7); g.fillStyle = f.hp > 35 ? '#4ade80' : '#f87171'; g.fillRect(x, 12, w * hp, 7);
            g.fillStyle = '#1e2a48'; g.fillRect(x, 21, w, 4); g.fillStyle = '#7dd3fc'; g.fillRect(x, 21, w * Math.min(1, f.spirit / 100), 4);
            g.strokeStyle = '#0a0b12'; g.lineWidth = 1; g.strokeRect(x, 12, w, 7);
        }
        const mm = Math.floor(timer / 60), ss = Math.floor(timer % 60);
        g.fillStyle = '#fff'; g.font = 'bold 10px monospace'; g.textAlign = 'center'; g.fillText(mm + ':' + String(ss).padStart(2, '0'), 160, 14);
        g.fillStyle = 'rgba(5,6,12,.8)'; g.fillRect(0, 222, 320, 18);
        g.fillStyle = '#cfd8ff'; g.font = '7px monospace'; g.textAlign = 'left'; g.fillText('Z STRIKE  X KICK/GRAPE  C BLOCK  V TAUNT  ·  PIN A DOWNED RIVAL WITH Z', 6, 233);
        if (over) {
            g.fillStyle = 'rgba(4,5,10,.82)'; g.fillRect(0, 82, 320, 74);
            g.fillStyle = over.win ? '#7CFF9B' : '#FF7A7A'; g.font = 'bold 16px monospace'; g.textAlign = 'center'; g.fillText(over.win ? 'YOU WIN' : 'YOU LOSE', 160, 112);
            g.fillStyle = '#ffd84a'; g.font = 'bold 8px monospace'; g.fillText(over.text, 160, 130);
            g.fillStyle = '#cfd8ff'; g.font = '7px monospace'; g.fillText('ESC  MENU  ·  RESTART FROM THE PAUSE MENU', 160, 145);
        }
        g.restore();
    };
    return api;
}
async function exportWrestlePSX() {
    try {
        const res = NRWrestling64.build(P);
        const out = NRKit.patchROM(await gunzipB64(ROMS.psx_wrestling64), res.block), vchk = NRVerify.rom(out.rom, { file: 'wrestling_psx.exe' });
        const nm = ((P.meta && P.meta.title) || (P.wrestle && P.wrestle.n64 && P.wrestle.n64.title) || 'wrestling').replace(/\W+/g, '_');
        const d = await downloadPsxDisc(out.rom, nm + '_psx');
        notify('Saved ' + d.binName + ' + ' + d.cueName + ' (' + Math.round(d.bytes / 1024) + ' KB disc). ' + NRVerify.brief(vchk) + (vchk.ok ? '' : ' ' + vchk.errors.join(' ')) + ' The PlayStation boots from a disc: on the RG DS Plus copy both files to roms/PSX and open the .cue in RetroArch (PCSX ReARMed or Beetle PSX), on a PC open it in DuckStation, or burn the pair to a CD-R for a real PS1. A PlayStation program on its own is a .exe Windows cannot run. It is the real PSn00bSDK match core: 3D ring, spirit meter, reversals, limb damage, rope breaks, pins, eight match types. D-pad move, Cross strike, Circle grapple, Square block/reverse, R1 run, L1 pin, Triangle taunt, L2 climb, Start pause.');
    } catch (e) { notify('Could not build the PlayStation wrestling disc: ' + e.message); }
}

async function playWrestle64() {
    if (typeof openGameShell !== 'function' || typeof NRPlayMenu === 'undefined') return notify('The play window is not loaded. Rebuild the studio page.');
    return openGameShell({
        w: 320, h: 240,
        controls: ['Arrows move', 'Z strike / pin', 'X kick / grapple', 'C block', 'V taunt', 'Esc pause'],
        hint: 'A 3D exhibition in the Wrestling 64 ring. This is the studio sparring mode with the same cast, ring and palette; the exported .z64 runs the full AKI rules, reversals, limb damage, rope breaks and move lab.',
        make: async (cv, keys) => w64PlayGame(P, keys)
    });
}

/* ------------------------------------------------------------------ shared AKI match play / PC + Windows export
   This replaces the old sparring-only w64PlayGame above: the studio test play, the
   Windows page and the Windows package all run kit/nraki.js, the JS port of the N64
   match core (spirit, reversals, limb damage, rope breaks, pins, eight match types). */
function w64PlayGame(P, keys) {
    if (typeof NRAki === 'undefined') throw new Error('The AKI wrestling engine is not loaded. Rebuild the studio page.');
    const api = NRAki.play(P, null, keys);
    return {
        state: api.state,
        step: k => api.step(k),
        draw: g => api.draw(g),
        stop: () => api.stop(),
        restart: () => api.restart()
    };
}

async function exportWrestlePC() {
    try {
        const html = NRPc.wrestlingHTML(P, { sources: (typeof effectiveSources === 'function' ? effectiveSources() : NRPc.sources()) });
        const nm = ((P.meta && P.meta.title) || 'wrestling').replace(/\W+/g, '_');
        await download(nm + '_windows.html', html, 'text/html');
        notify('Saved ' + nm + '_windows.html. Double-click it in Edge or Chrome: it runs offline with keyboard or Xbox controller. Main menu: Story Mode, Exhibition and Create a Wrestler. The story is the full eight-chapter arc from this project, and a created wrestler is saved in the browser.');
    } catch (e) { notify('Could not build the Windows wrestling page: ' + e.message); }
}

async function exportWrestlePCZip() {
    try {
        const pk = NRPc.buildWrestlingPackage(P, { sources: (typeof effectiveSources === 'function' ? effectiveSources() : NRPc.sources()) });
        await download(pk.slug + '_windows.zip', pk.zip(), 'application/zip');
        notify('Saved ' + pk.slug + '_windows.zip (' + (pk.bytes / 1024).toFixed(0) + ' KB). Unzip it and open index.html or windows/play_edge.bat. It is the full 3D AKI-style game: Story Mode, Exhibition, Create a Wrestler, eight match types, spirit meter, reversals, limb damage, rope breaks and pins.');
    } catch (e) { notify('Could not build the Windows wrestling package: ' + e.message); }
}

async function playWrestle64() {
    if (typeof openGameShell !== 'function' || typeof NRPlayMenu === 'undefined') return notify('The play window is not loaded. Rebuild the studio page.');
    return openGameShell({
        w: 320, h: 240,
        controls: ['Arrows / WASD move', 'Z strike / confirm', 'X grapple / back', 'C block / reverse', 'V taunt / random CAW', 'Q pin', 'E climb', 'G pick up a chair', 'Shift run', 'Y save CAW', 'Esc pause'],
        hint: 'Story Mode, Exhibition and Create a Wrestler. Story Mode is the complete eight-chapter arc from the Story Mode panel; pick your wrestler once and the story follows them through every opponent, venue and stipulation. Create a Wrestler has the same appearance, body, outfit, stat, move-set, finisher and theme controls the developer kit uses, and saves the wrestler in this browser.',
        make: async (cv, keys) => w64PlayGame(P, keys)
    });
}
