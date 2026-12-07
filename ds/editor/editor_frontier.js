/* ------------------------------------------------------------------ Frontier: the third-person western shooter for the Nintendo 64 and PlayStation (engine/w3soft, mode 4). Data from kit/nr3d_frontier.js. */
function frontCfg() { if (!P.arcade || P.arcade.mode !== 'frontier3d' || !P.arcade.cfg) P.arcade = { mode: 'frontier3d', cfg: { title: 'Frontier', seed: 7, difficulty: 1, startMoney: 20, health: 100, questsToWin: 3 } }; return P.arcade.cfg; }
function frontTouch() { dirty = true; }
function frontSelect(value, entries, onchange) {
    const s = el('select', { onchange: e => onchange(+e.target.value) });
    for (const [v, n] of entries) { const o = el('option', { value: v }, n); if (String(v) === String(value)) o.selected = true; s.append(o); }
    return s;
}
function frontText(value, max, onchange, width) {
    return el('input', { value: value == null ? '' : value, maxlength: max, style: 'width:' + (width || 150) + 'px', onchange: e => onchange(e.target.value.slice(0, max)) });
}
function frontNum(value, min, max, onchange) {
    return el('input', { type: 'number', value: value == null ? 0 : value, min, max, style: 'width:64px', onchange: e => onchange(Math.max(min, Math.min(max, +e.target.value || 0))) });
}
function frontierTab(main) {
    const C = frontCfg(), Fr = NRFrontier, box = el('div', { class: 'pane' });
    /* Editing starts from the built-in frontier, then all four tables live in the project. */
    if (!C.data) C.data = JSON.parse(JSON.stringify(Fr.data(C)));
    const D = C.data;
    D.NPCS = Array.isArray(D.NPCS) ? D.NPCS : [];
    D.DIALOGUES = Array.isArray(D.DIALOGUES) ? D.DIALOGUES : [];
    D.QUESTS = Array.isArray(D.QUESTS) ? D.QUESTS : [];
    D.FACTIONS = Array.isArray(D.FACTIONS) ? D.FACTIONS.slice(0, 3) : ['LAW', 'OUTLAWS', 'SETTLERS'];
    while (D.FACTIONS.length < 3) D.FACTIONS.push(['LAW', 'OUTLAWS', 'SETTLERS'][D.FACTIONS.length]);
    let r; try { r = NRWorld3D.build(P); } catch (e) { r = { stats: {}, warnings: [e.message] }; }
    const check = () => frontCheck(true);
    const change = () => { frontTouch(); check(); };
    const remake = () => { frontTouch(); check(); renderAll(); };
    const dialogueOptions = [[255, '(none)']].concat(D.DIALOGUES.map((d, i) => [i, (i + 1) + '. ' + String(d.t || '').slice(0, 32)]));
    const personOptions = [[255, '(none)']].concat(D.NPCS.map((n, i) => [i, String(n.n || 'Person ' + (i + 1))]));
    const questOptions = [[255, '(none)']].concat(D.QUESTS.map((q, i) => [i, String(q.n || 'Job ' + (i + 1))]));
    const kinds = [[0, 'Civilian'], [1, 'Lawman'], [2, 'Outlaw'], [3, 'Duelist'], [4, 'Horse']];
    const effects = [[0, 'End / no effect'], [1, 'Change standing'], [2, 'Give money'], [3, 'Take money'], [4, 'Start job'], [5, 'Turn in job'], [6, 'Buy ammo'], [7, 'Heal'], [8, 'Start duel'], [9, 'Pay bounty']];
    box.append(el('h2', {}, '🤠 Frontier: western shooter'),
        el('p', { class: 'hint' }, 'A third-person western shooter for the Nintendo 64 and PlayStation. Everything below is saved in this project and written into the FRNT tables the engine reads: people, dialogue choices, jobs and faction names. The town and landscape are built by the engine; the people and what they say are yours.'),
        el('div', { class: 'row wrap' }, el('label', {}, 'Title ', frontText(C.title, 31, v => { C.title = v; frontTouch(); }, 190)), frontNum(C.seed, 1, 9999, v => { C.seed = v; frontTouch(); }), frontNum(C.difficulty, .5, 3, v => { C.difficulty = v; frontTouch(); }), frontNum(C.startMoney, 0, 500, v => { C.startMoney = v; frontTouch(); }), frontNum(C.health, 40, 250, v => { C.health = v; frontTouch(); }), frontNum(C.questsToWin, 1, 8, v => { C.questsToWin = v; frontTouch(); })));
    box.append(packPicker3d('frontier'));
    box.append(el('p', {}, `${r.stats.boxes || 0} solid boxes, ${r.stats.entities || 0} people / enemies / pickups, ${D.NPCS.length} people, ${D.DIALOGUES.length} dialogues, ${D.QUESTS.length} jobs (${r.stats.bytes || 0} bytes).`), ...((r.warnings || []).map(w => el('p', { class: 'hint' }, '⚠ ' + w))));

    /* ---------------- factions ---------------- */
    box.append(el('h3', {}, 'Factions'), el('p', { class: 'hint' }, 'These names are shown in dialogue and on the job list. The three slots are fixed because the engine stores three faction reputations.'));
    box.append(el('div', { class: 'row wrap' }, ...D.FACTIONS.map((f, i) => el('label', {}, (i + 1) + '. ', frontText(f, 10, v => { D.FACTIONS[i] = String(v).toUpperCase().replace(/[^A-Z0-9 .,'$!?&-]/g, ''); change(); })))));

    /* ---------------- people ---------------- */
    const people = el('div', {});
    const drawPeople = () => {
        people.innerHTML = '';
        D.NPCS.forEach((n, i) => {
            const row = el('div', { class: 'gfxpanel' }, el('b', {}, 'Person ' + (i + 1)),
                el('div', { class: 'row wrap' },
                    el('label', {}, 'Name ', frontText(n.n, 10, v => { n.n = String(v).toUpperCase().replace(/[^A-Z0-9 .,'$!?&-]/g, ''); change(); }, 120)),
                    el('label', {}, 'Faction ', frontSelect(n.f, D.FACTIONS.map((f, k) => [k, f]), v => { n.f = v; change(); })),
                    el('label', {}, 'Kind ', frontSelect(n.kind || 0, kinds, v => { n.kind = v; change(); })),
                    el('label', {}, 'Talks ', frontSelect(n.d == null ? 255 : n.d, dialogueOptions, v => { n.d = v; change(); })),
                    el('label', {}, 'After job ', frontSelect(n.d2 == null ? 255 : n.d2, dialogueOptions, v => { n.d2 = v; change(); })),
                    el('label', {}, 'Gives job ', frontSelect(n.q == null ? 255 : n.q, questOptions, v => { n.q = v; change(); })),
                    el('label', {}, 'X ', frontNum(n.x, -90, 90, v => { n.x = v; change(); })),
                    el('label', {}, 'Z ', frontNum(n.z, -90, 90, v => { n.z = v; change(); })),
                    el('button', { class: 'mini alt', onclick: () => { D.NPCS.splice(i, 1); remake(); } }, '🗑')));
            people.append(row);
        });
        if (!D.NPCS.length) people.append(el('p', { class: 'hint' }, 'No people yet. The town will have nobody to talk to.'));
        people.append(el('button', { class: 'alt', onclick: () => { if (D.NPCS.length >= 16) return notify('The engine holds 16 people.'); D.NPCS.push({ n: 'NEW PERSON', f: 2, kind: 0, d: 255, d2: 255, q: 255, x: 0, z: 20 }); remake(); } }, '+ Add person'));
    };
    box.append(el('h3', {}, 'People'), el('p', { class: 'hint' }, 'Name, faction, kind, which dialogue they open, the dialogue after a job is finished, and where they stand (X/Z metres around the town street). Up to 16 people.'), people);
    drawPeople();

    /* ---------------- dialogue ---------------- */
    const dialogues = el('div', {});
    const drawDialogues = () => {
        dialogues.innerHTML = '';
        D.DIALOGUES.forEach((d, di) => {
            const card = el('div', { class: 'gfxpanel' }, el('b', {}, 'Dialogue ' + (di + 1)));
            card.append(el('div', { class: 'row wrap' }, el('label', {}, 'Text ', frontText(d.t, 44, v => { d.t = String(v).toUpperCase().replace(/[^A-Z0-9 .,'$!?&-]/g, ''); change(); }, 360)), el('button', { class: 'mini alt', onclick: () => { D.DIALOGUES.splice(di, 1); remake(); } }, '🗑')));
            if (!Array.isArray(d.o)) d.o = [];
            for (let k = 0; k < 3; k++) {
                const opt = el('div', { class: 'row wrap' }, el('b', {}, 'Choice ' + (k + 1)));
                const set = () => { if (!d.o[k]) d.o[k] = { l: '', eff: 0, a1: 0, a2: 0, next: 255, rf: 255, rv: 0 }; return d.o[k]; };
                const get = () => d.o[k] || { l: '', eff: 0, a1: 0, a2: 0, next: 255, rf: 255, rv: 0 };
                opt.append(el('label', {}, 'Label ', frontText(get().l, 20, v => { set().l = String(v).toUpperCase().replace(/[^A-Z0-9 .,'$!?&-]/g, ''); change(); }, 150)),
                    el('label', {}, 'Effect ', frontSelect(get().eff || 0, effects, v => { set().eff = v; change(); })),
                    el('label', {}, 'A1 ', frontNum(get().a1 || 0, 0, 255, v => { set().a1 = v; change(); })),
                    el('label', {}, 'A2 ', frontNum(get().a2 || 0, -99, 255, v => { set().a2 = v; change(); })),
                    el('label', {}, 'Next ', frontSelect(get().next == null ? 255 : get().next, dialogueOptions, v => { set().next = v; change(); })),
                    el('label', {}, 'Rep faction ', frontSelect(get().rf == null ? 255 : get().rf, [[255, '(none)']].concat(D.FACTIONS.map((f, i) => [i, f])), v => { set().rf = v; change(); })),
                    el('label', {}, 'Rep ', frontNum(get().rv || 0, -99, 99, v => { set().rv = v; change(); })),
                    el('button', { class: 'mini alt', onclick: () => { d.o[k] = null; remake(); } }, 'Clear'));
                card.append(opt);
            }
            dialogues.append(card);
        });
        if (!D.DIALOGUES.length) dialogues.append(el('p', { class: 'hint' }, 'No dialogue yet. People will have nothing to say.'));
        dialogues.append(el('button', { class: 'alt', onclick: () => { if (D.DIALOGUES.length >= 250) return notify('The engine holds 250 dialogues.'); D.DIALOGUES.push({ t: 'NEW DIALOGUE', o: [] }); remake(); } }, '+ Add dialogue'));
    };
    box.append(el('h3', {}, 'Dialogue trees'), el('p', { class: 'hint' }, 'Each person opens one dialogue. Every choice can change standing, give or take money, start or finish a job, heal, buy ammo, start a duel, or jump to another dialogue. A1/A2 are the effect amount and the optional faction. 44 letters per line (the engine font is 8x8 and uppercase).'), dialogues);
    drawDialogues();

    /* ---------------- jobs ---------------- */
    const jobs = el('div', {});
    const drawJobs = () => {
        jobs.innerHTML = '';
        D.QUESTS.forEach((q, i) => {
            jobs.append(el('div', { class: 'gfxpanel' }, el('b', {}, 'Job ' + (i + 1)),
                el('div', { class: 'row wrap' },
                    el('label', {}, 'Name ', frontText(q.n, 17, v => { q.n = String(v).toUpperCase().replace(/[^A-Z0-9 .,'$!?&-]/g, ''); change(); }, 170)),
                    el('label', {}, 'Type ', frontSelect(q.type, [[0, 'Kill faction members'], [1, 'Recover crates'], [3, 'Win the duel']], v => { q.type = v; change(); })),
                    el('label', {}, 'Giver ', frontSelect(q.giver, personOptions, v => { q.giver = v; change(); })),
                    el('label', {}, 'Count ', frontNum(q.count, 1, 99, v => { q.count = v; change(); })),
                    el('label', {}, 'Target faction ', frontSelect(q.tg, D.FACTIONS.map((f, k) => [k, f]), v => { q.tg = v; change(); })),
                    el('label', {}, 'Reward $', frontNum(q.reward * 5, 0, 1275, v => { q.reward = Math.round(v / 5); change(); })),
                    el('label', {}, 'Rep faction ', frontSelect(q.rf, D.FACTIONS.map((f, k) => [k, f]), v => { q.rf = v; change(); })),
                    el('label', {}, 'Rep ', frontNum(q.rd, -99, 99, v => { q.rd = v; change(); })),
                    el('button', { class: 'mini alt', onclick: () => { D.QUESTS.splice(i, 1); remake(); } }, '🗑'))));
        });
        if (!D.QUESTS.length) jobs.append(el('p', { class: 'hint' }, 'No jobs yet. People can still talk, but there is nothing to do.')) ;
        jobs.append(el('button', { class: 'alt', onclick: () => { if (D.QUESTS.length >= 8) return notify('The engine holds 8 jobs.'); D.QUESTS.push({ n: 'NEW JOB', type: 0, giver: 0, count: 3, tg: 1, reward: 10, rf: 0, rd: 5 }); remake(); } }, '+ Add job'));
    };
    box.append(el('h3', {}, 'Jobs'), el('p', { class: 'hint' }, 'Up to 8 jobs. Rewards are stored in $5 steps by the engine; the amount shown is the real reward. The giver must be one of the people above.'), jobs);
    drawJobs();

    box.append(el('div', { class: 'row wrap' }, el('button', { class: 'go', 'data-frontier-play': '1', onclick: () => playArcadeGame('frontier3d') }, '▶ Play in studio'), el('button', { class: 'go', onclick: exportFrontier }, '⬇ Export ' + (P.console === 'psx' ? 'PlayStation (.bin + .cue)' : 'Nintendo 64 (.z64)')), el('button', { class: 'alt', onclick: () => { delete C.data; frontTouch(); renderAll(); } }, 'Reset to built-in frontier')),
        el('p', { class: 'hint' }, 'Controls (N64 / PlayStation): D-pad / stick left-right turn, up walk, A talk / mount / dismount / confirm, B or Z / Square fire, L aim (over-the-shoulder, slow, accurate), C-down / Circle reload, C-up / Triangle Dead Eye, Start / Select switch gun. No save file: one run is one sitting. Not tried on real hardware. The PC / Xbox / DS shooter is a separate game.'));
    main.append(box);
}
async function exportFrontier() { if (P.console !== 'n64' && P.console !== 'psx') { notify('Frontier runs on the Nintendo 64 and PlayStation: set the console at the top, then export.'); return; } frontCfg(); if (!frontCheck()) return; return exportArcadeSoft(); }
function frontCheck(quiet) { try { NRFrontier.pack(frontCfg()); return true; } catch (e) { if (!quiet) notify('Fix the Frontier data first: ' + e.message); return false; } }
