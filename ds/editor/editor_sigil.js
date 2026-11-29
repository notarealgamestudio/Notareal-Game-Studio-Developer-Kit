/* ------------------------------------------------------------------ Sigil Studio: the Memphis Sigil music workstation (drum machine + 16-step sequencer + song chain).
   An editor only: patterns, sounds, pitch, volume, song chain, presets and the exports. No game is played here. */
function sigilProj() { if (!P.sigil) P.sigil = NRSigil.starter('boom-bap'); return P.sigil; }
let sigilPat = 0, sigilAudio = null;
function sigilStop() { if (sigilAudio) { try { sigilAudio.stop(); } catch (e) { } sigilAudio = null; } }
async function sigilPlay(bars) {
    sigilStop(); const S = sigilProj(), r = NRSigil.renderWav(S, { bars: bars || (S.songmode ? S.chainlen : 2), pattern: sigilPat, rate: 44100 }), ac = AC(), buf = await ac.decodeAudioData(r.wav.buffer.slice(0));
    const src = ac.createBufferSource(); src.buffer = buf; src.connect(ac.destination); src.start(); sigilAudio = src; src.onended = () => { if (sigilAudio === src) sigilAudio = null; };
}
function sigilTab(main) {
    const S = sigilProj(), box = el('div', { class: 'pane' }), NAMES = NRSigil.SOUNDS.map(s => s[0]), D = NRSigil.data(), rowName = r => NRSigil.SOUNDS[S.snd[r]][1];
    box.append(el('h2', {}, '🎚 Sigil Studio - Memphis Sigil'), el('p', { class: 'hint' }, 'A pocket music workstation for the Nintendo DS: 8 drum rows x 16 steps, 5 patterns (A-E), a song chain, swing, an 808 bass line and 12 original synthesised sounds. What you hear here is exactly what the DS plays (same integer synth). Grooves come from the KORG M01 ROM; the drum voices are tuned from the Korg DS-10 patches.'));
    const num = (label, key, mn, mx, w = 60) => el('label', {}, label + ' ', el('input', { type: 'number', min: mn, max: mx, value: S[key], style: 'width:' + w + 'px', onchange: e => { S[key] = Math.max(mn, Math.min(mx, +e.target.value || mn)); dirty = true; } }));
    box.append(el('div', { class: 'row wrap' }, el('label', {}, 'Song name ', el('input', { value: S.name, maxlength: 15, onchange: e => { S.name = e.target.value.toUpperCase().slice(0, 15); dirty = true; } })), num('BPM', 'bpm', 40, 240), num('Swing (0-10)', 'swing', 0, 10), num('Master', 'master', 4, 127),
        el('label', {}, 'Bass root ', el('select', { onchange: e => { S.bassnote = +e.target.value; dirty = true; } }, ...[21, 28, 33, 36, 40, 45, 48, 57].map(n => { const o = el('option', { value: n }, noteName(n)); if (n === S.bassnote) o.selected = true; return o; })))));
    /* starters: three genre beats + the six Korg DS-10 demo layouts */
    const starters = [['boom-bap', 'Boom bap 92'], ['trap', 'Trap 140'], ['house', 'House 124'], ...[0, 1, 2, 3, 4, 5].map(i => ['demo' + i, 'DS-10 ' + ['Demo 1 (130)', 'Demo -1 (126)', 'Demo -2 (132)', 'Think (130)', 'Demo 01 (120)', 'Demo 02 (120)'][i]])];
    box.append(el('div', { class: 'row wrap' }, el('b', {}, 'Start from:'), ...starters.map(([k, n]) => el('button', { class: 'alt', onclick: () => { P.sigil = k.startsWith('demo') ? NRSigil.fromKorgDemo(+k.slice(4)) : NRSigil.starter(k); dirty = true; renderAll(); } }, n))));
    /* the same tempo/swing presets the Recipes tab offers, one click here. The numbered ones are the tempos measured in the
       scanned Korg DS-10 demo songs; the named ones are this engine's own starter grooves. */
    box.append(el('div', { class: 'row wrap' }, el('b', {}, 'Presets:'), ...NRRecipes.ingredients().filter(i => i.target === 'sigil').map(i => el('button', {
        class: 'mini alt', title: i.name + ' — ' + i.what + ' (from ' + i.origin + ')',
        onclick: () => { Object.assign(S, i.set); dirty = true; renderAll(); notify('Preset: ' + i.name + ' — from ' + i.origin); }
    }, i.name.replace(/^Sigil (groove|tempo) /, '')))),
        el('p', { class: 'hint' }, 'Presets come from the Research Lab recipes: the named grooves are the starter presets of this engine, the "N BPM" ones are the tempos measured in the Korg DS-10 demo songs that were scanned.'));
    /* pattern tabs */
    box.append(el('div', { class: 'row' }, el('b', {}, 'Pattern:'), ...'ABCDE'.split('').map((l, i) => el('button', { class: i === sigilPat ? 'go' : 'alt', onclick: () => { sigilPat = i; renderAll(); } }, l)),
        el('button', { class: 'alt', onclick: () => { clipSig = JSON.parse(JSON.stringify({ p: S.pat[sigilPat], n: S.note[sigilPat] })); notify('Pattern copied'); } }, 'Copy'), el('button', { class: 'alt', onclick: () => { if (!clipSig) return; S.pat[sigilPat] = JSON.parse(JSON.stringify(clipSig.p)); S.note[sigilPat] = clipSig.n.slice(); dirty = true; renderAll(); } }, 'Paste'),
        el('button', { class: 'alt', onclick: () => { S.pat[sigilPat].forEach(r => r.fill(0)); S.note[sigilPat].fill(0); dirty = true; renderAll(); } }, 'Clear'), el('button', { class: 'alt', onclick: () => { NRSigil.randomise(S, sigilPat); dirty = true; renderAll(); } }, 'Randomise'),
        el('button', { class: 'alt', title: 'Replace this pattern with a groove mined from the KORG M01 drum-pattern bank', onclick: () => { grvIx = (grvIx + 1) % D.grooves.length; for (let r = 0; r < 8; r++) for (let s = 0; s < 16; s++) S.pat[sigilPat][r][s] = D.grooves[grvIx][r][s]; dirty = true; renderAll(); } }, 'M01 groove ▸ #' + (grvIx + 1))));
    /* grid */
    const grid = el('div', { style: 'display:grid;grid-template-columns:150px 70px 60px repeat(16,26px);gap:2px;align-items:center;margin:8px 0' });
    for (let r = 0; r < 8; r++) {
        grid.append(el('select', { onchange: e => { S.snd[r] = +e.target.value; dirty = true; renderAll(); } }, ...NAMES.map((n, i) => { const o = el('option', { value: i }, n); if (i === S.snd[r]) o.selected = true; return o; })),
            el('input', { type: 'number', title: 'pitch in semitones', min: -12, max: 12, value: S.pitch[r], style: 'width:60px', onchange: e => { S.pitch[r] = Math.max(-12, Math.min(12, +e.target.value || 0)); dirty = true; } }),
            el('input', { type: 'number', title: 'volume', min: 0, max: 127, value: S.vol[r], style: 'width:52px', onchange: e => { S.vol[r] = Math.max(0, Math.min(127, +e.target.value || 0)); dirty = true; } }));
        for (let s = 0; s < 16; s++) {
            const v = S.pat[sigilPat][r][s], c = el('div', { style: `height:24px;border-radius:3px;cursor:pointer;text-align:center;font-size:10px;line-height:24px;color:#111;background:${v ? (v > 110 ? '#e8c860' : v > 75 ? '#b89a3a' : '#7a5ab0') : (s >> 2) & 1 ? '#2a2a34' : '#1c1c24'}` }, r === 7 && v ? String(S.note[sigilPat][s]) : '');
            c.onmousedown = e => { const cur = S.pat[sigilPat][r][s]; if (e.shiftKey && cur) { S.pat[sigilPat][r][s] = cur > 110 ? 100 : cur > 75 ? 64 : cur > 40 ? 32 : 127; } else S.pat[sigilPat][r][s] = cur ? 0 : 100; dirty = true; renderAll(); };
            grid.append(c);
        }
    }
    box.append(grid, el('p', { class: 'hint' }, 'Click a cell to toggle a hit; shift-click cycles loud / medium / soft. Columns: sound, pitch, volume, then 16 steps. Row 8 is the 808 bass: pick its notes below.'));
    box.append(el('div', { class: 'row wrap' }, el('b', {}, '808 bass notes (semitones above root):'), ...Array.from({ length: 16 }, (_, s) => el('select', { style: 'width:46px', onchange: e => { S.note[sigilPat][s] = +e.target.value; dirty = true; } }, ...Array.from({ length: 25 }, (_, k) => { const o = el('option', { value: k }, k); if (k === S.note[sigilPat][s]) o.selected = true; return o; })))));
    /* song chain */
    box.append(el('h3', {}, 'Song chain'), el('div', { class: 'row wrap' }, el('label', {}, el('input', { type: 'checkbox', checked: !!S.songmode, onchange: e => { S.songmode = e.target.checked ? 1 : 0; dirty = true; } }), ' Play the chain (otherwise the DS loops the pattern you edit) '), num('Length', 'chainlen', 1, 16, 50),
        ...Array.from({ length: 16 }, (_, i) => el('select', { style: i < S.chainlen ? '' : 'opacity:.35', onchange: e => { S.chain[i] = +e.target.value; dirty = true; } }, ...'ABCDE'.split('').map((l, k) => { const o = el('option', { value: k }, l); if (k === S.chain[i]) o.selected = true; return o; })))));
    const sm = NRSigil.summary(S);
    box.append(el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: () => sigilPlay() }, '▶ Play'), el('button', { class: 'alt', onclick: sigilStop }, '■ Stop'),
        el('button', { class: 'go', title: 'The real DS ROM boots into this song', onclick: exportSigilRom }, '⬇ Export DS ROM (.nds)'), el('button', { class: 'alt', onclick: () => { const r = NRSigil.renderWav(S, { bars: S.songmode ? S.chainlen : 4, rate: 44100 }); download((S.name || 'song').replace(/\W+/g, '_') + '.wav', r.wav, 'audio/wav'); } }, '⬇ WAV'),
        el('button', { class: 'alt', title: 'Same file the DS saves on its SD card (MEMPHIS_SIGIL/PROJECTS/SONG_001.msig)', onclick: () => download((S.name || 'song').replace(/\W+/g, '_') + '.msig', NRSigil.pack(S), 'application/octet-stream') }, '⬇ .msig'),
        el('button', { class: 'alt', onclick: async () => { const f = await pickFile('.msig'); if (!f) return; const r = NRSigil.unpack(new Uint8Array(await f.arrayBuffer())); if (r.ok) return notify('Not a valid .msig file (code ' + r.ok + ')'); P.sigil = r.proj; dirty = true; renderAll(); } }, '⬆ Open .msig')),
        el('p', { class: 'hint' }, `${sm.hits} hits, ${sm.bars} bar(s) in the chain, about ${sm.seconds} s. On the DS: stylus edits the grid, X plays, Y records live from the pads, L/R switch pattern, Up/Down change tempo; SAVE writes this same .msig to the SD card (or a RAM slot if there is no SD).`));
    /* Korg data this engine borrows */
    const kd = el('details', {}, el('summary', {}, '🎹 Korg data used by this engine'), el('p', { class: 'hint' }, `From the DS-10 ROM: ${D.ds10_patches.length} synth patches (${D.ds10_patches.map(p => p.name).join(', ')}) tune the drum voices, and the ${D.ds10_demos.filter(x => x.chain.length).length} demo songs supply tempo and section layouts. From the KORG M01 ROM: ${D.grooves.length} drum grooves, plus ${D.m01_programs.length} sound-program names (${D.m01_kits.length} drum kits) as a naming and kit-structure reference. Only structure and parameter values are used; no audio or artwork is copied.`));
    box.append(kd);
    if (typeof hollowPanel === 'function') hollowPanel(box);
    main.append(box);
}
let clipSig = null, grvIx = -1;
async function exportSigilRom() {
    try { const res = NRSigil.buildDS(sigilProj()), out = NRKit.patchROM(await gunzipB64(ROMS.ds_sigil), res.block), nm = (sigilProj().name || 'sigil').replace(/\W+/g, '_'); await download(nm + '.nds', await withBanner(out.rom), 'application/octet-stream'); notify('Saved ' + nm + '.nds: copy it to roms/NDS on your RG DS Plus and open it in DraStic. It boots into this song.'); }
    catch (e) { notify('Could not build the DS ROM: ' + e.message); }
}

/* The game panel that used to sit here (mixtape slots, beat battles, DJ gigs, day/cash progression) was playable
   game logic inside an editing tab, so it was removed: this tab is for making songs, not for playing the game. */
