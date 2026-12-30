/* ------------------------------------------------------------------ Sigil Studio: the Memphis Sigil music workstation (drum machine + 16-step sequencer + song chain).
   An editor only: patterns, sounds, pitch, volume, song chain, melody layer, kits, gear switches, row FX sends,
   vocal take reference, presets and the exports. No game is played here. */
function sigilProj() { if (!P.sigil) P.sigil = NRSigil.starter('boom-bap'); return P.sigil; }
let sigilPat = 0, sigilAudio = null, sigilMelPage = 0, sigilCb = 0, sigilDecay = 2, sigilRoll = 0, sigilVinyl = 0, sigilMute = 0, sigilSolo = 0;
function sigilStop() { if (sigilAudio) { try { sigilAudio.stop(); } catch (e) { } sigilAudio = null; } }
function sigilResetLive() { sigilCb = 0; sigilDecay = 2; sigilRoll = 0; sigilVinyl = 0; sigilMute = 0; sigilSolo = 0; }
/* live controls that the .msig v4 format has no fields for (they reset on opening a .msig or loading a starter, like on the DS): 808 decay, ROLL, cowbell lock, vinyl texture, mute/solo */
function sigilOpts(S, bars) { return { bars: bars || (S.songmode ? S.chainlen : 2), pattern: sigilPat, rate: 44100, decay: sigilDecay, roll: sigilRoll, cb: sigilCb, vinyl: sigilVinyl, mute: sigilMute, solo: sigilSolo }; }
async function sigilPlay(bars) {
    sigilStop(); const S = sigilProj(), r = NRSigil.renderWav(S, sigilOpts(S, bars)), ac = AC(), buf = await ac.decodeAudioData(r.wav.buffer.slice(0));
    const src = ac.createBufferSource(); src.buffer = buf; src.connect(ac.destination); src.start(); sigilAudio = src; src.onended = () => { if (sigilAudio === src) sigilAudio = null; };
}
function sigilSnap(note) { return NRSigil.scaleSnap(note, sigilCb); }
function sigilTab(main) {
    const S = sigilProj(), box = el('div', { class: 'pane' }), NAMES = NRSigil.SOUNDS.map(s => s[0]), D = NRSigil.data(), rowName = r => NRSigil.insShort(S.snd[r]);
    const SELSND = NAMES.concat(NRSigil.SAMPLE_NAMES.map(n => 'SAMPLE ' + n + ' (recorded on the street)')), SELVAL = NAMES.map((_, i) => i).concat(NRSigil.SAMPLE_NAMES.map((_, i) => 0x80 | (NRSigil.SAMPLE_DEATH + i)));
    if (!S.mel) S.mel = NRSigil.blank().mel;
    if (!S.row_fx_send) S.row_fx_send = new Array(8).fill(0);
    box.append(el('h2', {}, '🎚 Music workstation'), el('p', { class: 'hint' }, 'A pocket music workstation for the Nintendo DS: 8 drum rows x 16 steps, 5 patterns (A-E), a song chain, swing, an 808 bass line, a melody layer, four drum kits, tape/grit/screwed-speed gear and vocal take settings. What you hear here is what the DS plays (same integer synth and sequencer rules), and the WAV export follows them too: swing, triplet grid, ROLL, hat choke, 808 decay, Tape Dirt and Slapback sends, mute/solo, melody and the gear switches. Grooves come from the KORG M01 ROM; the drum voices are tuned from the Korg DS-10 patches. The Phonk House 132 starter follows the Phonk Producer Toolkit template: 132 BPM, F minor, kick 4-on-the-floor, clap on 2 and 4, 1/8 hats, 808 bass grooves, cowbell hooks, riser, vinyl bed and WARM tape colour on the drum and 808 rows.'));
    const num = (label, key, mn, mx, w = 60) => el('label', {}, label + ' ', el('input', { type: 'number', min: mn, max: mx, value: S[key], style: 'width:' + w + 'px', onchange: e => { S[key] = Math.max(mn, Math.min(mx, +e.target.value || mn)); dirty = true; } }));
    box.append(el('div', { class: 'row wrap' }, el('label', {}, 'Song name ', el('input', { value: S.name, maxlength: 15, onchange: e => { S.name = e.target.value.toUpperCase().slice(0, 15); dirty = true; } })), num('BPM', 'bpm', 40, 240), num('Swing (0-10)', 'swing', 0, 10), num('Master', 'master', 4, 127),
        el('label', {}, 'Bass root ', el('select', { onchange: e => { S.bassnote = +e.target.value; dirty = true; } }, ...[21, 28, 33, 36, 40, 45, 48, 57].map(n => { const o = el('option', { value: n }, noteName(n)); if (n === S.bassnote) o.selected = true; return o; })))));
    /* starters: the Phonk Producer Toolkit template + three genre beats + the six Korg DS-10 demo layouts */
    const starters = [['phonk-house', 'Phonk House 132'], ['boom-bap', 'Boom bap 92'], ['trap', 'Trap 140'], ['house', 'House 124'], ...[0, 1, 2, 3, 4, 5].map(i => ['demo' + i, 'DS-10 ' + ['Demo 1 (130)', 'Demo -1 (126)', 'Demo -2 (132)', 'Think (130)', 'Demo 01 (120)', 'Demo 02 (120)'][i]])];
    box.append(el('div', { class: 'row wrap' }, el('b', {}, 'Start from:'), ...starters.map(([k, n]) => el('button', { class: 'alt', onclick: () => {
        P.sigil = k.startsWith('demo') ? NRSigil.fromKorgDemo(+k.slice(4)) : NRSigil.starter(k);
        sigilResetLive(); if (k === 'phonk-house') { sigilCb = 2; sigilVinyl = 1; }
        dirty = true; renderAll();
    } }, n))));
    /* the same tempo/swing presets the Recipes tab offers, one click here. The numbered ones are the tempos measured in the
       scanned Korg DS-10 demo songs; the named ones are this engine's own starter grooves. */
    box.append(el('div', { class: 'row wrap' }, el('b', {}, 'Presets:'), ...NRRecipes.ingredients().filter(i => i.target === 'sigil').map(i => el('button', {
        class: 'mini alt', title: i.name + ' — ' + i.what + ' (from ' + i.origin + ')',
        onclick: () => { Object.assign(S, i.set); dirty = true; renderAll(); notify('Preset: ' + i.name + ' — from ' + i.origin); }
    }, i.name.replace(/^Sigil (groove|tempo) /, '')))), el('p', { class: 'hint' }, 'Presets come from the Research Lab recipes: the named grooves are the starter presets of this engine, the "N BPM" ones are the tempos measured in the Korg DS-10 demo songs that were scanned.'));
    /* pattern tabs */
    box.append(el('div', { class: 'row' }, el('b', {}, 'Pattern:'), ...'ABCDE'.split('').map((l, i) => el('button', { class: i === sigilPat ? 'go' : 'alt', onclick: () => { sigilPat = i; renderAll(); } }, l)),
        el('button', { class: 'alt', onclick: () => { clipSig = JSON.parse(JSON.stringify({ p: S.pat[sigilPat], n: S.note[sigilPat], m: S.mel[sigilPat] })); notify('Pattern copied'); } }, 'Copy'), el('button', { class: 'alt', onclick: () => { if (!clipSig) return; S.pat[sigilPat] = JSON.parse(JSON.stringify(clipSig.p)); S.note[sigilPat] = clipSig.n.slice(); S.mel[sigilPat] = clipSig.m.slice(); dirty = true; renderAll(); } }, 'Paste'),
        el('button', { class: 'alt', onclick: () => { S.pat[sigilPat].forEach(r => r.fill(0)); S.note[sigilPat].fill(0); S.mel[sigilPat].fill(255); dirty = true; renderAll(); } }, 'Clear'), el('button', { class: 'alt', onclick: () => { NRSigil.randomise(S, sigilPat); dirty = true; renderAll(); } }, 'Randomise'),
        el('button', { class: 'alt', title: 'Replace this pattern with a groove mined from the KORG M01 drum-pattern bank', onclick: () => { grvIx = (grvIx + 1) % D.grooves.length; for (let r = 0; r < 8; r++) for (let s = 0; s < 16; s++) S.pat[sigilPat][r][s] = D.grooves[grvIx][r][s]; dirty = true; renderAll(); } }, 'M01 groove ▸ #' + (grvIx + 1))));
    /* drum kit + gear switches (the same controls the DS has in PAD, SEQ, MIX and TPE) */
    const seg = (label, title, opts, cur, set) => [el('b', {}, label), ...opts.map(([n, v]) => el('button', { class: cur === v ? 'go' : 'alt', title, onclick: () => { set(v); dirty = true; renderAll(); } }, n))];
    box.append(el('div', { class: 'row wrap' },
        ...seg('Kit:', 'Drum kit: rewrites the eight row sounds, patterns are untouched (saved in .msig v3+)', NRSigil.KIT_LIST.map((k, i) => [k.name, i]), S.kit, v => NRSigil.applyKit(S, v)),
        ...seg('Grid:', '16TH = 16 steps x 24 ticks; 12TRP = 12-step triplet bar (saved in .msig v4)', [['16TH', 0], ['12TRP', 1]], S.grid_mode | 0, v => { S.grid_mode = v; }),
        el('button', { class: sigilRoll ? 'go' : 'alt', title: 'DR-660 stutter: every closed-hat hit adds three fast repeats (live control, not saved)', onclick: () => { sigilRoll ^= 1; dirty = true; renderAll(); } }, 'ROLL'),
        el('button', { class: sigilVinyl ? 'go' : 'alt', title: 'Looping vinyl noise bed on the DS free channel 15 and in the WAV export (Phonk Producer Toolkit texture; live control, not saved)', onclick: () => { sigilVinyl ^= 1; dirty = true; renderAll(); } }, 'VINYL')), el('div', { class: 'row wrap' },
        ...seg('Grit:', 'Quantise the drum and key sounds to 6 bits (12B) or 4 bits (8B) and hold every second sample at 11025 Hz (saved in .msig v4)', [['OFF', 0], ['12B', 1], ['8B', 2]], S.grit_mode | 0, v => { S.grit_mode = v; }),
        ...seg('Speed:', 'Screwed master speed: sequence tempo and every playback rate scale together (saved in .msig v4)', [['SPD 100', 0], ['SPD 85', 1], ['SPD 75', 2]], S.screwed_speed | 0, v => { S.screwed_speed = v; }),
        ...seg('808 decay:', '808 decay on row 8: short punch, mid or the full sample (live control, not saved)', [['SHRT', 0], ['MID', 1], ['LONG', 2]], sigilDecay, v => { sigilDecay = v; }),
        ...seg('Cowbell lock:', 'Play the melody with the pitched 808 cowbell and lock the note rows to C natural minor or C phrygian (live control, not saved)', [['OFF', 0], ['MIN', 1], ['PHR', 2]], sigilCb, v => { sigilCb = v; })));
    /* grid: sound, pitch, volume, mute, solo, 16 steps */
    const grid = el('div', { style: 'display:grid;grid-template-columns:150px 70px 60px 24px 24px repeat(16,26px);gap:2px;align-items:center;margin:8px 0' });
    for (let r = 0; r < 8; r++) {
        grid.append(el('select', { onchange: e => { S.snd[r] = +e.target.value; dirty = true; renderAll(); } }, ...SELSND.map((n, i) => { const o = el('option', { value: SELVAL[i] }, n); if (SELVAL[i] === S.snd[r]) o.selected = true; return o; })),
            el('input', { type: 'number', title: 'pitch in semitones', min: -12, max: 12, value: S.pitch[r], style: 'width:60px', onchange: e => { S.pitch[r] = Math.max(-12, Math.min(12, +e.target.value || 0)); dirty = true; } }),
            el('input', { type: 'number', title: 'volume', min: 0, max: 127, value: S.vol[r], style: 'width:52px', onchange: e => { S.vol[r] = Math.max(0, Math.min(127, +e.target.value || 0)); dirty = true; } }),
            el('button', { class: (sigilMute >> r) & 1 ? 'go' : 'alt', title: 'Mute this row in preview and WAV export (live control, not saved)', style: 'padding:1px 0;font-size:10px;width:24px', onclick: () => { sigilMute ^= 1 << r; dirty = true; renderAll(); } }, 'M'),
            el('button', { class: (sigilSolo >> r) & 1 ? 'go' : 'alt', title: 'Solo this row: when any row is soloed only soloed rows play (live control, not saved)', style: 'padding:1px 0;font-size:10px;width:24px', onclick: () => { sigilSolo ^= 1 << r; dirty = true; renderAll(); } }, 'S'));
        for (let s = 0; s < 16; s++) {
            const v = S.pat[sigilPat][r][s], c = el('div', { style: `height:24px;border-radius:3px;cursor:pointer;text-align:center;font-size:10px;line-height:24px;color:#111;background:${v ? (v > 110 ? '#e8c860' : v > 75 ? '#b89a3a' : '#7a5ab0') : (s >> 2) & 1 ? '#2a2a34' : '#1c1c24'}` }, r === 7 && v ? String(S.note[sigilPat][s]) : '');
            c.onmousedown = e => { const cur = S.pat[sigilPat][r][s]; if (e.shiftKey && cur) { S.pat[sigilPat][r][s] = cur > 110 ? 100 : cur > 75 ? 64 : cur > 40 ? 32 : 127; } else S.pat[sigilPat][r][s] = cur ? 0 : 100; dirty = true; renderAll(); };
            grid.append(c);
        }
    }
    box.append(grid, el('p', { class: 'hint' }, 'Click a cell to toggle a hit; shift-click cycles loud / medium / soft. Columns: sound, pitch, volume, M (mute), S (solo), then 16 steps. Row 8 is the 808 bass: pick its notes below.'));
    /* row FX sends (MIX tab on the DS): Tape Dirt (upper nibble) and Slapback echo (lower nibble), 0-15 per row */
    box.append(el('div', { class: 'row wrap' }, el('b', {}, 'Row FX sends (0-15):'), ...Array.from({ length: 8 }, (_, r) => el('span', { style: 'white-space:nowrap;font-size:11px' }, rowName(r) + ' D',
        el('input', { type: 'number', title: 'Tape Dirt send: plays an overdriven copy of the row sound', min: 0, max: 15, value: (S.row_fx_send[r] >> 4) & 15, style: 'width:38px', onchange: e => { S.row_fx_send[r] = (Math.max(0, Math.min(15, +e.target.value || 0)) << 4) | (S.row_fx_send[r] & 15); dirty = true; } }), ' E',
        el('input', { type: 'number', title: 'Slapback send: two echoes 19 and 37 ticks after the hit', min: 0, max: 15, value: S.row_fx_send[r] & 15, style: 'width:38px', onchange: e => { S.row_fx_send[r] = (S.row_fx_send[r] & 240) | Math.max(0, Math.min(15, +e.target.value || 0)); dirty = true; } }))), el('span', { class: 'hint' }, 'D = Tape Dirt, E = Slapback (saved in .msig v4).')));
    /* 808 bass notes */
    box.append(el('div', { class: 'row wrap' }, el('b', {}, '808 bass notes (semitones above root):'), ...Array.from({ length: 16 }, (_, s) => el('select', { style: 'width:46px', onchange: e => { S.note[sigilPat][s] = +e.target.value; dirty = true; } }, ...Array.from({ length: 25 }, (_, k) => { const o = el('option', { value: k }, k); if (k === S.note[sigilPat][s]) o.selected = true; return o; })))));
    box.append(el('div', { class: 'row wrap' }, el('b', {}, 'Phonk toolkit 808 grooves:'), ...NRSigil.GROOVES.map((g, k) => el('button', { class: 'alt', title: 'Bass groove ' + g.name + ' on 808 notes, steps 1, 5, 9 and 13', onclick: () => { NRSigil.applyBassGroove(S, sigilPat, k); dirty = true; renderAll(); } }, g.name))));
    /* melody layer: 12 Crypt Keys voices, own octave, 25 notes over two pages, cowbell scale lock */
    const noteAt = n => noteName(12 * (S.meloct + 1) + n);
    box.append(el('h3', {}, 'Melody layer'), el('div', { class: 'row wrap' },
        el('button', { class: 'alt', onclick: () => { S.melv = (S.melv + 11) % 12; dirty = true; renderAll(); } }, '◀'), el('b', {}, NRSigil.MELODY[S.melv]), el('button', { class: 'alt', onclick: () => { S.melv = (S.melv + 1) % 12; dirty = true; renderAll(); } }, '▶'),
        el('button', { class: 'alt', onclick: () => { if (S.meloct > 2) S.meloct--; dirty = true; renderAll(); } }, 'OCT-'), el('b', {}, 'O' + S.meloct), el('button', { class: 'alt', onclick: () => { if (S.meloct < 5) S.meloct++; dirty = true; renderAll(); } }, 'OCT+'),
        el('button', { class: sigilMelPage ? 'alt' : 'go', onclick: () => { sigilMelPage = 0; renderAll(); } }, 'LOW ' + noteAt(0) + '-' + noteAt(12)), el('button', { class: sigilMelPage ? 'go' : 'alt', onclick: () => { sigilMelPage = 1; renderAll(); } }, 'HIGH ' + noteAt(13) + '-' + noteAt(24)),
        el('button', { class: 'alt', onclick: () => { S.mel[sigilPat].fill(255); dirty = true; renderAll(); } }, 'Clear melody'), ...NRSigil.HOOKS.map((h, k) => el('button', { class: 'alt', title: 'Cowbell hook from the Phonk Producer Toolkit: ' + h.name + ' (16-step hook, C phrygian / F minor set)', onclick: () => { NRSigil.applyHook(S, sigilPat, k); dirty = true; renderAll(); } }, 'Hook: ' + h.name))));
    const mg = el('div', { style: 'display:grid;grid-template-columns:46px repeat(16,26px);gap:2px;align-items:center;margin:6px 0' });
    for (let k = 12; k >= 0; k--) {
        const note = sigilMelPage * 12 + k; if (note >= NRSigil.MEL) continue;
        const ok = NRSigil.scaleOk(note, sigilCb);
        mg.append(el('span', { style: 'font-size:10px;color:' + (ok ? '#bbb' : '#555') }, noteAt(note)));
        for (let s = 0; s < 16; s++) {
            const on = S.mel[sigilPat][s] === note, bg = on ? (ok ? '#e8c860' : '#8a6a2a') : !ok ? '#14141a' : (s >> 2) & 1 ? '#2a2a34' : '#1c1c24';
            mg.append(el('div', { title: noteAt(note) + ' — step ' + (s + 1), style: `height:16px;border-radius:2px;cursor:pointer;background:${bg}`, onclick: () => { if (!ok) { notify(noteAt(note) + ' is out of scale: turn cowbell lock off or pick a dimmed row'); return; } S.mel[sigilPat][s] = S.mel[sigilPat][s] === note ? 255 : sigilSnap(note); dirty = true; renderAll(); } }));
        }
    }
    box.append(mg, el('p', { class: 'hint' }, 'One melody note per step on top of the drums and the 808 bass. It plays with its own preset (the 12 Crypt Keys voices) and own octave, so it never overwrites the bass line. LOW covers 13 notes up from the octave base C, HIGH covers the top 12. With CBEL on the notes snap to C natural minor (MIN) or C phrygian (PHR) and out-of-scale rows are dimmed.'));
    /* vocal take reference (v4): the audio lives in the DS cart flash (VOC tab); the .msig stores the take number and playback settings */
    box.append(el('h3', {}, 'Vocal take (v4)'), el('div', { class: 'row wrap' },
        el('label', {}, 'Take ', el('select', { onchange: e => { S.vocal_slot = +e.target.value; dirty = true; } }, ...[['NONE', 255], ['1', 0], ['2', 1], ['3', 2], ['4', 3]].map(([n, v]) => { const o = el('option', { value: v }, n); if (S.vocal_slot === v) o.selected = true; return o; }))),
        el('label', {}, 'Rate ', el('select', { onchange: e => { S.vocal_rate_mode = +e.target.value; dirty = true; } }, ...[['6 kHz', 0], ['4 kHz', 1], ['8 kHz', 2], ['3 kHz', 3]].map(([n, v]) => { const o = el('option', { value: v }, n); if (S.vocal_rate_mode === v) o.selected = true; return o; }))),
        num('Trim in (0.1 s)', 'vocal_trim_start', 0, 600, 56), num('Trim out (0.1 s)', 'vocal_trim_end', 0, 600, 56), num('Pitch', 'vocal_pitch', -12, 12, 46),
        el('label', {}, el('input', { type: 'checkbox', checked: !!(S.vocal_flags & 1), onchange: e => { S.vocal_flags = (S.vocal_flags & ~1) | (e.target.checked ? 1 : 0); dirty = true; } }), ' Reverse')),
        el('p', { class: 'hint' }, 'The take audio is recorded on the DS (VOC tab: mic, 4-bit ADPCM) and kept in the cart flash; the .msig stores which take a song uses and how it plays (rate, trim, pitch in semitones, reverse, plus the song\'s grit and screwed speed). On the DS the vocal plays on channel 10 when you press PLAY in the VOC tab.'));
    /* song chain */
    box.append(el('h3', {}, 'Song chain'), el('div', { class: 'row wrap' }, el('label', {}, el('input', { type: 'checkbox', checked: !!S.songmode, onchange: e => { S.songmode = e.target.checked ? 1 : 0; dirty = true; } }), ' Play the chain (otherwise the DS loops the pattern you edit) '), num('Length', 'chainlen', 1, 16, 50),
        ...Array.from({ length: 16 }, (_, i) => el('select', { style: i < S.chainlen ? '' : 'opacity:.35', onchange: e => { S.chain[i] = +e.target.value; dirty = true; } }, ...'ABCDE'.split('').map((l, k) => { const o = el('option', { value: k }, l); if (k === S.chain[i]) o.selected = true; return o; })))));
    const sm = NRSigil.summary(S);
    box.append(el('div', { class: 'row wrap' }, el('button', { class: 'go', onclick: () => sigilPlay() }, '▶ Play'), el('button', { class: 'alt', onclick: sigilStop }, '■ Stop'),
        el('button', { class: 'go', title: 'The real DS ROM boots into this song', onclick: exportSigilRom }, '⬇ Export DS ROM (.nds)'), el('button', { class: 'alt', title: 'Mono 16-bit WAV rendered with the same rules as the DS sequencer (melody, kit, gear, sends, speed, mute/solo included)', onclick: () => { const r = NRSigil.renderWav(S, sigilOpts(S, S.songmode ? S.chainlen : 4)); download((S.name || 'song').replace(/\W+/g, '_') + '.wav', r.wav, 'audio/wav'); } }, '⬇ WAV'),
        el('button', { class: 'alt', title: 'Same file the DS saves on its SD card (MEMPHIS_SIGIL/PROJECTS/SONG_001.msig)', onclick: () => download((S.name || 'song').replace(/\W+/g, '_') + '.msig', NRSigil.pack(S), 'application/octet-stream') }, '⬇ .msig'),
        el('button', { class: 'alt', onclick: async () => { const f = await pickFile('.msig'); if (!f) return; const r = NRSigil.unpack(new Uint8Array(await f.arrayBuffer())); if (r.ok) return notify('Not a valid .msig file (code ' + r.ok + ')'); P.sigil = r.proj; sigilResetLive(); dirty = true; renderAll(); } }, '⬆ Open .msig')),
        el('p', { class: 'hint' }, `${sm.hits} hits, ${sm.mel} melody notes, ${sm.bars} bar(s) in the chain, about ${sm.seconds} s. On the DS: stylus edits the grid, X plays, Y records live from the pads, L/R switch pattern, Up/Down change tempo; SAVE writes this same .msig to the SD card (or a RAM slot if there is no SD). 808 decay, ROLL, cowbell lock, vinyl texture and mute/solo are live controls (they reset when a .msig is opened or a starter is loaded, like on the DS); kit, grid, grit, speed and row FX sends are saved in the file.`));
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
