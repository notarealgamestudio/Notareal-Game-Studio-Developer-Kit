/* ------------------------------------------------------------------ The AI dock: one box at the bottom of EVERY screen. Tell the studio what you want; the built-in offline AI plans it and
   runs the studio's own tools one step at a time (the same tools the buttons use), checks each result and fixes mistakes. No AI installed = the keyword assistant answers instead. */
const AID = { open: false, log: [], busy: false, st: '' };
function joyAsk() { try { return localStorage.getItem('nr_joy_ask') === '1'; } catch (e) { return false; } }
function joyAskSet(v) { try { localStorage.setItem('nr_joy_ask', v ? '1' : '0'); } catch (e) { } }
function aiCtx() { return { confirm: i => !joyAsk() || window.confirm('Joy wants to run "' + i.tool + '" (' + (i.class === 'destructive' ? 'this removes or replaces work' : 'this runs a program, reaches the network or builds a release') + ').\n\n' + String(i.about || '').slice(0, 220) + '\n\nAllow it?'), P: () => P, tesRef: () => (typeof bereaRef === 'function' ? bereaRef() : null), codedb: () => CODEDB.concat(labLoad()), scans: () => (typeof scanLib === 'function' ? scanLib() : { games: {} }), measured: () => MEASURED, refs: () => REFS, catalog: () => CATALOG, hooks: { markDirty: () => { dirty = true; }, useTemplate: (id, o) => useTemplate(id, o), setProject: p => { P = p; curLevel = 0; dirty = true; if (typeof imgCache !== 'undefined') imgCache.clear(); renderAll(); }, exportRom: () => exportRom(), saveFile: () => saveFile(), play: () => testPlay(), newProject: () => wizard(), openProject: () => openFile(), currentTab: () => tab, openTab: t => { if (!window.NR_TABS_OK(t)) return false; tab = t; renderAll(); return true; },
        makeGame: async (text, con) => { try { const r = await NRAI.make(text, tplBase(), aiClient(), null, Object.assign({ scans: (typeof scanLib === 'function' ? scanLib() : { games: {} }), records: CODEDB.concat(labLoad()) }, con ? { console: con } : {})); if (!r || !r.project) return { ok: false, msg: 'The planner did not produce a game.' }; const use = () => { applyResult(r); return { ok: true, msg: 'Built ' + (r.project.meta.title || 'the game') + ' (' + (r.project.genre || 'game') + ').', data: { title: r.project.meta.title, genre: r.project.genre, engine: r.engine } }; }; if (P && dirty) { modal('Replace your game?', el('p', {}, 'The new game \"' + r.project.meta.title + '\" is ready. Starting it replaces the one you are working on.'), [['Cancel', () => true, 'alt'], ['Use it', () => { use(); return true; }, 'go']]); return { ok: true, msg: 'The new game is ready; confirm \"Use it\" in the window to replace the open game.' }; } return use(); } catch (e) { return { ok: false, msg: 'Make me a game failed: ' + e.message }; } } } }; }
/* The developer tools (project_create, file_read, build_project, rom_validate, gameplay_test...) run in the
   desktop program's Node process. Register that bridge once; in a plain web page they refuse honestly. */
function aiDevBridge() { try { if (typeof NRDevTools === 'undefined' || !NRDevTools.setBridge) return false; return NRDevTools.setBridge((id, args) => DESK.ok ? deskCall('/api/dev', { tool: id, args: args || {} }) : { ok: false, msg: 'The developer tools need the Notareal Studio desktop program (a browser tab has no file system).' }); } catch (e) { return false; } }
aiDevBridge();

/* Joy's web research (kit/nrweb.js): the page cannot fetch other sites, so the desktop program does it. Off until the user switches it on. */
function aiWebBridge() { try { if (typeof NRWeb === 'undefined' || !NRWeb.setBridge) return false; return NRWeb.setBridge((path, body) => DESK.ok ? deskCall(path, body) : Promise.resolve({ ok: false, msg: 'Web research needs the Notareal Studio desktop program (a browser tab cannot fetch other sites).' })); } catch (e) { return false; } }
aiWebBridge();
function aiRomLibBridge() { try { if (typeof NRRomLib === 'undefined' || !NRRomLib.setBridge) return false; return NRRomLib.setBridge((path, body) => DESK.ok ? deskCall(path, body) : Promise.resolve({ ok: false, msg: 'The ROM libraries are read by the Notareal Studio desktop program.' })); } catch (e) { return false; } }
aiRomLibBridge();
function romLibraryPanel() {
    const box = el('div', { class: 'gfxpanel', id: 'romLibPanel' }), st = el('p', { class: 'hint' }, 'Looking for the ROM libraries…'), out = el('div', { class: 'labdb' }), q = el('input', { class: 'wide', placeholder: 'Search the ROM source: "mode 7 hdma", "kart physics", "dialogue box", "n64 texture"…' });
    const go = async () => { out.innerHTML = ''; const r = await NRRomLib.search(q.value, 12); if (!r || r.ok === false) { out.append(el('p', { class: 'hint' }, '✘ ' + (r && r.msg || 'No answer.'))); return; } if (!r.results.length) out.append(el('p', { class: 'hint' }, 'Nothing found. Try other words.'));
        r.results.forEach(x => out.append(el('div', { class: 'row' }, el('div', { style: 'flex:1' }, el('b', {}, x.file), el('small', {}, ' [' + x.lib + '] ' + x.size + ' bytes'), el('div', { class: 'hint' }, x.snippet || '')),
            el('button', { class: 'alt', onclick: async ev => { ev.target.disabled = true; const g = await NRRomLib.read(x.lib, x.file, 6000); ev.target.disabled = false; const pre = el('pre', { style: 'max-height:300px;overflow:auto;background:#111;padding:6px;white-space:pre-wrap' }, g && g.ok !== false ? g.text : '✘ ' + (g && g.msg || 'failed')); ev.target.closest('.row').after(pre); } }, 'Read')))); };
    q.onkeydown = e => { if (e.key === 'Enter') go(); };
    box.append(el('h3', {}, '📚 ROM source libraries (Joy can search these too)'), st, el('div', { class: 'row' }, q, el('button', { class: 'big', onclick: go }, 'Search'), el('button', { class: 'alt', title: 'Look again after adding zips', onclick: async () => { await NRRomLib.refresh(); loadSt(); } }, 'Rescan')), out);
    const loadSt = async () => { const r = await NRRomLib.status(); st.textContent = r && r.ok !== false ? r.note + (r.libraries.length ? ' ' + r.libraries.map(l => l.id + ' (' + l.files + ' files)').join(', ') : '') : '✘ ' + (r && r.msg || 'Not available.'); }; loadSt();
    return box;
}
const WEBUI = { on: false };
async function webRefresh() { try { const r = await NRWeb.status(); WEBUI.on = !!(r && r.enabled); } catch (e) { WEBUI.on = false; } const b = document.getElementById('aidWeb'); if (b) { b.textContent = WEBUI.on ? '🌐 Research: ON' : '🌐 Research: off'; b.className = WEBUI.on ? 'go' : 'alt'; } return WEBUI.on; }
async function webToggle() { const r = await NRWeb.setEnabled(!WEBUI.on); if (r && r.ok === false) { AID.log.push({ k: 'bad', t: '✘ ' + r.msg }); AID.open = true; aiDockDraw(); return; } await webRefresh(); AID.log.push({ k: 'dim', t: WEBUI.on ? 'Joy can now look things up online. Only search words and page addresses leave this computer; nothing from your game does.' : 'Online research is off. Joy works fully offline again.' }); AID.open = true; aiDockDraw(); const lab = document.getElementById('webPanel'); if (lab) lab.replaceWith(researchPanel()); }
/* the Research Lab card: switch, search, read-and-keep, and the notes kept with this game (no code needed) */
function researchPanel() {
    const box = el('div', { class: 'gfxpanel', id: 'webPanel' }), out = el('div', { class: 'labdb' }), notes = el('div', { class: 'labdb' });
    const q = el('input', { class: 'wide', placeholder: 'Ask the web: "how do kart games handle drifting", "real skateboard trick names", "Mario 64 jump height"…' });
    const drawNotes = () => { notes.innerHTML = ''; const l = P ? NRWeb.notes(P) : []; notes.append(el('h4', {}, '📚 Notes kept with this game (' + l.length + ') - Joy reads these too')); l.slice().reverse().forEach((n, ri) => { const i = l.length - 1 - ri; notes.append(el('div', { class: 'row' }, el('div', { style: 'flex:1' }, el('b', {}, n.title), n.url ? el('small', {}, ' ' + n.url) : '', el('div', { class: 'hint' }, n.text.slice(0, 240))), el('button', { class: 'alt', onclick: () => { l.splice(i, 1); dirty = true; drawNotes(); } }, '✕'))); }); if (!l.length) notes.append(el('p', { class: 'hint' }, 'Nothing saved yet. Search, then press "Read and keep".')); };
    const go = async () => {
        out.innerHTML = ''; if (!WEBUI.on) { out.append(el('p', { class: 'hint' }, 'Online research is off. Press the switch above first.')); return; }
        out.append(el('p', { class: 'hint' }, 'Searching…')); const r = await NRWeb.search(q.value, 8); out.innerHTML = '';
        if (!r || r.ok === false) { out.append(el('p', { class: 'hint' }, '✘ ' + (r && r.msg || 'No answer.'))); return; }
        if (!r.results.length) out.append(el('p', { class: 'hint' }, 'Nothing found. Try other words.'));
        r.results.forEach(x => out.append(el('div', { class: 'row' }, el('div', { style: 'flex:1' }, el('b', {}, x.title), el('small', {}, ' ' + x.url), el('div', { class: 'hint' }, x.snippet)),
            el('button', { class: 'alt', onclick: async ev => { ev.target.textContent = '…'; const g = await NRWeb.read(x.url, 4000); if (!g || g.ok === false) { ev.target.textContent = '✘ ' + (g && g.msg || 'failed').slice(0, 40); return; } if (!P) { ev.target.textContent = 'Open a game first'; return; } NRWeb.addNote(P, { title: g.title || x.title, url: g.url, text: g.text.slice(0, 1500), tags: [] }); dirty = true; ev.target.textContent = '✔ kept'; drawNotes(); } }, 'Read and keep'))));
    };
    q.onkeydown = e => { if (e.key === 'Enter') go(); };
    box.append(el('h3', {}, '🌐 Web research (Joy can use this too)'), el('p', { class: 'hint' }, 'Off by default: the studio works fully offline. When it is on, only your search words and the page address you open are sent; nothing from your game is. Web text is kept as notes with the game, never run as instructions.'),
        el('div', { class: 'row' }, el('button', { id: 'aidWebLab', class: WEBUI.on ? 'go' : 'alt', onclick: webToggle }, WEBUI.on ? '🌐 Research: ON (press to turn off)' : '🌐 Research: off (press to turn on)'), q, el('button', { class: 'big', onclick: go }, 'Search')), out, notes);
    drawNotes(); webRefresh().then(on => { const b = box.querySelector('#aidWebLab'); if (b) { b.textContent = on ? '🌐 Research: ON (press to turn off)' : '🌐 Research: off (press to turn on)'; b.className = on ? 'go' : 'alt'; } });
    return box;
}
/* Joy's capability / needs checklist (NRCapabilities.joyNeeds): one card for every kind of work Joy can do, with the
   desktop program, local AI, web switch or permission level it needs and what is missing on this computer. The same
   rows are the joy_needs tool, so Joy can read the list out instead of failing. */
async function joyNeedsEnv() {
    const env = { desktop: !!(typeof DESK !== 'undefined' && DESK.ok), model: false, web: false };
    if (env.desktop) { try { const s = await deskCall('/api/ai/status'); env.model = !!(s && s.ready); } catch (e) { } }
    try { const w = await NRWeb.status(); env.web = !!(w && w.ok !== false && w.enabled); } catch (e) { }
    return env;
}
function joyNeedsPanel() {
    const box = el('div', { class: 'gfxpanel', id: 'joyNeedsPanel' });
    if (typeof NRCapabilities === 'undefined' || !NRCapabilities.joyNeeds) { box.append(el('p', { class: 'hint' }, 'The capability checklist is not in this build.')); return box; }
    const st = el('p', { class: 'hint' }, 'Checking what Joy has here…'), out = el('div', { class: 'labdb' });
    const draw = async () => {
        st.textContent = 'Checking what Joy has here…'; out.innerHTML = '';
        const env = await joyNeedsEnv(), r = NRCapabilities.joyNeeds(env);
        st.textContent = 'Joy on this computer: ' + (r.env.desktop ? 'desktop program' : 'a browser tab only') + ', ' + (r.env.model ? 'local AI installed' : 'no local AI (keyword mode)') + ', web research ' + (r.env.web ? 'ON' : 'off') + '. ' + r.ready.length + ' of ' + r.rows.length + ' kinds of work are ready now; ' + r.blocked.length + ' need something first. Ask Joy "what do you need" and it reads this same list.';
        for (const x of r.rows) {
            const row = el('div', { style: 'margin:6px 0;padding:6px;border-left:3px solid ' + (x.ready ? '#3f8f4f' : '#8f4f3f') },
                el('div', {}, el('b', {}, (x.ready ? '✔ ' : '✘ ') + x.label), el('span', { class: 'hint' }, ' — ' + x.permissionLabel)),
                el('div', { class: 'hint' }, x.what));
            x.blocked.forEach(n => row.append(el('div', { class: 'hint' }, '• Needs ' + n.label + ': ' + n.why + ' To get it: ' + n.fix)));
            if (x.asks) row.append(el('div', { class: 'hint' }, '• Asks first: ' + x.asks + '.'));
            if (x.via) row.append(el('div', { class: 'hint' }, '• Reads pages in ' + x.via + '.'));
            if (x.also) row.append(el('div', { class: 'hint' }, '• Also needs ' + x.also + '.'));
            x.degraded.forEach(n => row.append(el('div', { class: 'hint' }, '⚠ ' + n.label + ': it still works, in keyword mode. For better plans: ' + n.fix)));
            out.append(row);
        }
    };
    box.append(el('h3', {}, '🧭 What Joy needs'),
        el('p', { class: 'hint' }, 'Every kind of work Joy can do, with the program, model, switch or permission level it needs. Anything marked ✘ is not broken: it needs something first, and this says what and how to get it.'),
        el('div', { class: 'row' }, el('button', { class: 'big', onclick: draw }, 'Check again')), st, out);
    draw();
    return box;
}
async function aiDockStatus() {
    const chip = document.getElementById('aidChip'); if (!chip) return;
    if (!DESK.ok) { chip.textContent = TPL.ai.kind === 'none' ? '⚠ Joy (keyword mode: the built-in AI is in the desktop program)' : '🧠 Joy (local AI)'; chip.className = 'aidchip warn'; return; }
    try { const s = await deskCall('/api/ai/status'); const inst = s.hasServer && s.models.length;
        chip.textContent = s.ready ? '🟢 Joy is ready' : s.phase === 'download' ? '⬇ ' + s.msg + (s.pct ? ' ' + s.pct + '%' : '') : s.phase === 'loading' ? '⏳ ' + s.msg : inst ? '🟡 Joy is installed - starts when you ask' : '🔴 Joy needs the AI installed';
        chip.className = 'aidchip ' + (s.ready ? 'ok' : inst ? 'mid' : 'warn'); const ib = document.getElementById('aidInstall'); if (ib) ib.style.display = inst || s.phase === 'download' ? 'none' : ''; } catch (e) { chip.textContent = 'Joy: status unavailable'; }
}
function aiDockDraw() {
    const dock = document.getElementById('aidock'); if (!dock) return; const lg = document.getElementById('aidLog'); lg.innerHTML = ''; AID.log.slice(-40).forEach(l => lg.append(el('div', { class: 'aidl ' + (l.k || '') }, l.t))); lg.scrollTop = lg.scrollHeight; lg.style.display = AID.open && AID.log.length ? '' : 'none';
}
async function aiDockRun(text) {
    text = String(text || '').trim(); if (!text || AID.busy) return; AID.busy = true; AID.open = true; AID.log.push({ k: 'me', t: '▶ You: ' + text }); aiDockDraw();
    try {
        const llm = typeof aiClient === 'function' ? aiClient() : null; if (!llm && TPL.ai.kind === 'bundled') AID.log.push({ k: 'dim', t: 'The AI is not installed yet, so the keyword assistant is answering. Press "Install the AI" once.' });
        const r = await NRTools.agent(text, Object.assign(aiCtx(), { hist: AID.hist || [] }), llm, st => { AID.log.push({ k: st.ok ? 'ok' : 'bad', t: (st.ok ? '✔ ' : '✘ ') + st.msg }); aiDockDraw(); });
        if (r.chat) { AID.log.push({ k: 'joy', t: '💬 Joy: ' + r.say }); AID.hist = (AID.hist || []).concat([{ me: 1, t: text }, { t: r.say }]).slice(-12); AID.busy = false; aiDockDraw(); aiDockStatus(); return; }
        if (r.source !== 'ai') r.steps.forEach(s => AID.log.push({ k: s.ok ? 'ok' : 'bad', t: (s.ok ? '✔ ' : '✘ ') + s.msg }));
        /* a refused step says what it needs, not only that it failed: the same line the joy_needs tool gives Joy */
        const failed = r.steps.filter(s => !s.ok);
        if (failed.length && typeof NRTools !== 'undefined' && NRTools.has && NRTools.has('joy_needs')) {
            const said = {};
            for (const s of failed) {
                try { const q = await NRTools.run('joy_needs', { tool: s.tool }, {}); if (q && q.ok && q.msg && !said[q.msg]) { said[q.msg] = 1; AID.log.push({ k: 'dim', t: '🧭 ' + q.msg }); } } catch (e) { }
            }
        }
        const nbad = r.steps.filter(s => !s.ok).length; AID.log.push({ k: nbad ? 'bad' : 'dim', t: r.understood ? (nbad ? 'NOT finished: ' + nbad + ' of ' + r.steps.length + ' steps failed (the red lines above). Nothing was fixed for those. ' + (r.say ? 'The AI said: ' + r.say : '') : (r.say || 'Done.')) + '  (' + (r.source === 'ai' ? 'offline AI' : 'keywords') + ')' : 'I did not understand that. Try: "make a kart racing game with 3 rivals and 5 laps", "make the scouts tougher", "check my game".' });
        if (P) { dirty = true; renderAll(); }
    } catch (e) { AID.log.push({ k: 'bad', t: 'Something went wrong: ' + (e && e.message || e) }); }
    AID.busy = false; aiDockDraw(); aiDockStatus();
}
function aiDockInit() {
    if (document.getElementById('aidock')) return;
    const css = el('style', {}, `#aidock{position:fixed;left:0;right:0;bottom:0;z-index:50;background:#14141e;border-top:2px solid #6a7fd8;font-size:13px}#aidock .aidrow{display:flex;gap:6px;padding:6px 8px;align-items:center}#aidock input{flex:1;padding:8px;font-size:14px;background:#0c0c14;color:#fff;border:1px solid #444;border-radius:4px}#aidLog{max-height:220px;overflow:auto;padding:4px 10px;border-bottom:1px solid #333}.aidl{padding:1px 0;white-space:pre-wrap}.aidl.ok{color:#7ae87a}.aidl.bad{color:#ff8a7a}.aidl.me{color:#9fb4ff}.aidl.dim{color:#aaa}.aidchip{padding:2px 8px;border-radius:10px;font-size:12px;white-space:nowrap}.aidchip.ok{background:#1f4d2a}.aidchip.mid{background:#4d4420}.aidchip.warn{background:#5a2a2a}#main{padding-bottom:70px}`);
    document.head.append(css);
    const inp = el('input', { id: 'aidIn', placeholder: '🧠 Tell Joy what to build or change: "make a haunted castle platformer", "make the kart game 5 laps and 3 rivals", "make the boss tougher", "check my game"...', onkeydown: e => { if (e.key === 'Enter') { const v = e.target.value; e.target.value = ''; aiDockRun(v); } } });
    const dock = el('div', { id: 'aidock' }, el('div', { id: 'aidLog', style: 'display:none' }), el('div', { class: 'aidrow' }, el('span', { id: 'aidChip', class: 'aidchip warn' }, '...'), inp,
        el('button', { class: 'go', onclick: () => { const v = inp.value; inp.value = ''; aiDockRun(v); } }, 'Do it'),
        el('button', { id: 'aidWeb', class: 'alt', title: 'Let Joy look things up on the web (off by default)', onclick: webToggle }, '🌐 Research: off'),
        el('button', { id: 'aidInstall', class: 'alt', style: 'display:none', onclick: async () => { const r = await deskCall('/api/ai/download', {}); AID.log.push({ k: 'dim', t: 'AI download: ' + r.msg + ' (about 2 GB, one time). The chip shows progress.' }); AID.open = true; aiDockDraw(); } }, 'Install the AI'),
        el('button', { class: 'alt', onclick: () => { AID.open = !AID.open; aiDockDraw(); } }, '▾▴')));
    document.body.append(dock); aiDockStatus(); webRefresh(); setInterval(aiDockStatus, 3000);
}
if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', () => setTimeout(aiDockInit, 400)); else setTimeout(aiDockInit, 400);
