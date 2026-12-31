// Memphis Sigil kit tests: codec, synth parity with the C engine, starters, WAV render, ROM block
const S = require('../kit/nrsigil.js'), Kit = require('../kit/nrkit.js'), fs = require('fs'); let pass = 0, fail = 0;
const t = (n, ok) => { if (ok) pass++; else { fail++; console.log('FAIL', n); } };
const P = S.starter('boom-bap'), b = S.pack(P);
t('pack size', b.length === S.SIZE); const r = S.unpack(b); t('unpack ok', r.ok === 0 && r.proj.bpm === 92 && r.proj.name === 'BOOM-BAP'); t('roundtrip identical', Buffer.compare(Buffer.from(S.pack(r.proj)), Buffer.from(b)) === 0);
const bad = b.slice(); bad[100] ^= 1; t('crc detects flipped byte', S.unpack(bad).ok === 4); t('truncated', S.unpack(b.slice(0, 50)).ok === 1); const bm = b.slice(); bm[0] = 0; t('bad magic', S.unpack(bm).ok === 2);
const nv = b.slice(); nv[4] = 9; t('newer version refused', S.unpack(nv).ok === 3); t('negative pitch survives', (() => { const q = S.starter('trap'); q.pitch[2] = -5; return S.unpack(S.pack(q)).proj.pitch[2] === -5; })());
// synth: bit-identical to engine/northmemphis/source/synth.h (sounds 0..11 = engine/sigil/source/synth.h, 12 = MS-29 S_RISER; FNV-1a of each rendered sample, see test_phonk_house.c)
const C = [3326605122, 481781149, 3870653421, 2247826684, 2334177058, 4211005988, 1843299163, 4139580827, 380674355, 2260475656, 676750220, 1300796457, 4260245598];
S.SOUNDS.forEach((_, i) => t('synth parity ' + S.SOUNDS[i][0], S.fnv(S.render(i)) === C[i]));
t('8+ drum sounds', S.SOUNDS.filter(s => !/BASS|RISER/.test(s[0])).length >= 8);
t('sounds are audible', S.SOUNDS.every((_, i) => { let pk = 0; for (const v of S.render(i)) pk = Math.max(pk, Math.abs(v)); return pk > 40; }));
t('rate octaves', S.rate(0) === 22050 && S.rate(12) === 44100 && S.rate(-12) === 11025);
for (const k of ['boom-bap', 'trap', 'house']) { const q = S.starter(k); const w = S.renderWav(q, { bars: 2 }); t('render ' + k, w.hits > 20 && w.seconds > 2 && w.wav.length > 1e5 && S.unpack(S.pack(q)).ok === 0); }
const w = S.renderWav(S.starter('house'), { bars: 1 }), dv = new DataView(w.wav.buffer); let pk = 0; for (let i = 44; i < w.wav.length; i += 2) pk = Math.max(pk, Math.abs(dv.getInt16(i, true))); t('wav not silent', pk > 5000);
const D = S.data(); t('korg data: 24 DS-10 patches', D.ds10_patches.length === 24 && D.ds10_patches[16].name === 'KICK1'); t('korg data: 36 M01 grooves', D.grooves.length === 36); t('korg data: M01 programs and kits', D.m01_programs.length > 300 && D.m01_kits.length > 20);
t('DS-10 demo tempos plausible', D.ds10_demos.filter(x => x.chain.length).every(x => x.bpm >= 100 && x.bpm <= 140));
for (let i = 0; i < 6; i++) { const q = S.fromKorgDemo(i); t('korg demo ' + i, q.songmode === 1 && q.chainlen >= 1 && q.bpm >= 100 && S.unpack(S.pack(q)).ok === 0); }

// ---- v3: melody layer, drum kits and the old saves that must keep loading
const Q = S.starter('boom-bap');
Q.kit = 2; Q.melv = 5; Q.meloct = 3; Q.tape = 1; Q.mel[2][5] = 19; Q.mel[4][31] = 24;
Q.vocal_slot = 1; Q.vocal_rate_mode = 2; Q.vocal_trim_start = 15; Q.vocal_trim_end = 480; Q.vocal_pitch = -5; Q.vocal_flags = 0x15; Q.grid_mode = 1; Q.grit_mode = 2; Q.screwed_speed = 1; Q.row_fx_send = [3, 20, 37, 54, 71, 88, 105, 122];
const qb = S.pack(Q), qr = S.unpack(qb);
t('v4 pack size', qb.length === S.SIZE && S.SIZE === 1700 && qb[4] === 4);
t('v4 vocal reference round-trips', qr.ok === 0 && qr.proj.vocal_slot === 1 && qr.proj.vocal_rate_mode === 2 && qr.proj.vocal_trim_start === 15 && qr.proj.vocal_trim_end === 480 && qr.proj.vocal_pitch === -5);
t('v4 flags and row fx round-trip', qr.proj.vocal_flags === 0x15 && qr.proj.grid_mode === 1 && qr.proj.grit_mode === 2 && qr.proj.screwed_speed === 1 && qr.proj.row_fx_send[7] === 122);
t('v4 bad fields are clamped on load', (() => { const B = S.pack(S.blank()); const t0 = B.length - 23; B[t0] = 9; B[t0 + 1] = 7; B[t0 + 2] = 132; B[t0 + 3] = 3; B[t0 + 4] = 200; B[t0 + 5] = 0; B[t0 + 6] = 99; B[t0 + 7] = 255; B[t0 + 8] = 5; B[t0 + 9] = 9; B[t0 + 10] = 4; const c = S.crc(B, B.length - 4); B[B.length - 4] = c & 255; B[B.length - 3] = (c >>> 8) & 255; B[B.length - 2] = (c >>> 16) & 255; B[B.length - 1] = c >>> 24; const r = S.unpack(B); return r.ok === 0 && r.proj.vocal_slot === 255 && r.proj.vocal_rate_mode === 0 && r.proj.vocal_trim_start === 600 && r.proj.vocal_trim_end === 600 && r.proj.vocal_pitch === 12 && r.proj.vocal_flags === 31 && r.proj.grid_mode === 0 && r.proj.grit_mode === 0 && r.proj.screwed_speed === 0; })());
t('melody layer round-trips', qr.ok === 0 && qr.proj.mel[2][5] === 19 && qr.proj.mel[4][31] === 24 && qr.proj.mel[0][1] === 255);
t('kit and melody preset round-trip', qr.proj.kit === 2 && qr.proj.melv === 5 && qr.proj.meloct === 3);
t('tape colour round-trips (a v2 field the packer used to drop)', qr.proj.tape === 1 && S.unpack(S.pack(Object.assign(S.blank(), { tape: 4 }))).proj.tape === 4);
t('a melody note outside 0-24 becomes a rest on load', (() => { const P2 = S.blank(); P2.mel[1][3] = 25; return S.unpack(S.pack(P2)).proj.mel[1][3] === 255; })());
t('kits: four, eight voices each, all real sounds, bass on row 7', S.KIT_LIST.length === 4 && S.KIT_LIST.every(k => k.snd.length === 8 && k.snd.every(i => i >= 0 && i < S.SOUNDS.length) && k.snd[7] === S.SOUNDS.findIndex(x => x[1] === 'BASS')));
t('the four kits are distinct', new Set(S.KIT_LIST.map(k => k.snd.join(','))).size === 4);
t('applyKit sets the rows and remembers the kit', (() => { const P2 = S.blank(); S.applyKit(P2, 3); return P2.kit === 3 && P2.snd.join(',') === S.KIT_LIST[3].snd.join(','); })());
t('twelve melody presets, all different', S.MELODY.length === 12 && new Set(S.MELODY).size === 12);
const st = S.starter('house');
t('a starter carries a melody and a kit', st.kit >= 0 && st.kit < S.KITS && st.mel[0].filter(n => n !== 255).length >= 3);
t('summary counts melody notes', S.summary(st).mel >= 3 && S.summary(st).mel > S.summary(S.blank()).mel);
// a v3 file is the first 1669 payload bytes with version 3; v2 is 1506; v1 drops the tape/bassv pair
function older(ver) {
    const v4 = S.pack(Q), pay = v4.slice(8, 8 + 1688);
    const body = ver === 3 ? pay.slice(0, 1669) : ver === 2 ? pay.slice(0, 1506) : Buffer.concat([pay.slice(0, 64), pay.slice(66, 1506)]);
    const head = Buffer.from([77, 83, 73, 71, ver, 0, body.length & 255, body.length >> 8]);
    const all = Buffer.concat([head, body]); const c = S.crc(all, all.length);
    return Buffer.concat([all, Buffer.from([c & 255, (c >>> 8) & 255, (c >>> 16) & 255, c >>> 24])]);
}
const r3 = S.unpack(older(3));
t('a v3 save still loads', r3.ok === 0 && r3.proj.bpm === Q.bpm && r3.proj.kit === 2 && r3.proj.mel[2][5] === 19);
t('a v3 save gets the v4 defaults', r3.proj.vocal_slot === 255 && r3.proj.vocal_rate_mode === 0 && r3.proj.vocal_trim_end === 600 && r3.proj.vocal_pitch === 0 && r3.proj.vocal_flags === 0 && r3.proj.grid_mode === 0 && r3.proj.grit_mode === 0 && r3.proj.screwed_speed === 0 && r3.proj.row_fx_send.every(v => v === 0));
const r2 = S.unpack(older(2));
t('a v2 save still loads', r2.ok === 0 && r2.proj.bpm === Q.bpm && r2.proj.name === Q.name);
t('a v2 save keeps its tape and gets an empty melody', r2.proj.tape === 1 && r2.proj.kit === 0 && r2.proj.mel[2][5] === 255);
const r1 = S.unpack(older(1));
t('a v1 save still loads', r1.ok === 0 && r1.proj.bpm === Q.bpm && r1.proj.pat[0][0][0] === Q.pat[0][0][0]);
t('a v1 save gets the later defaults', r1.proj.tape === 0 && r1.proj.bassv === 255 && r1.proj.meloct === 4);


// ---- P3: full WAV renderer parity with the DS engine (Crypt Keys voices, melody layer, kits, gear, sends, mute/solo, vocal take)
const KH_C = [1858220490, 2155668739, 2480802800, 1812763670, 144673283, 3955344299, 2037790433, 910817311, 1214039493, 1824327372, 1494160319, 3706470304, 1269982042, 4245896470, 263137212, 2322830798, 161719761, 4245896470, 922618794, 1115290844];
t('keys: 20 voices of 128 samples', S.keys().length === 20 && S.keys().every(k => k.length === 128));
S.keys().forEach((k, i) => t('keys parity with test_keys_c.c voice ' + i, S.fnv(k) === KH_C[i]));
t('key pitch: C4 and C5 are an octave apart', S.keyHz(60) === 33489 && S.keyHz(72) === 66978);
t('vocal pitch follows the take rate', S.vocHz(0, 0) === 6000 && S.vocHz(0, 12) === 12000 && S.vocHz(0, -12) === 3000);
t('cowbell scale lock: C minor and C phrygian', !S.scaleOk(1, 1) && S.scaleOk(1, 2) && S.scaleOk(3, 1) && !S.scaleOk(4, 2) && S.scaleOk(5, 0) && S.scaleOk(6, 0) && S.scaleSnap(1, 1) === 0 && S.scaleSnap(4, 1) === 3);
const W0 = S.starter('boom-bap'); W0.mel = S.blank().mel;
const rw = S.renderWav(W0, { bars: 1 }), H0 = S.fnv(new Uint8Array(rw.wav));
t('WAV render is deterministic', S.fnv(new Uint8Array(S.renderWav(W0, { bars: 1 }).wav)) === H0);
t('WAV render reports voices and hits', rw.voices >= rw.hits && rw.hits > 10 && rw.vocalSeconds === 0);
const W1 = S.starter('boom-bap');
t('melody layer renders into the WAV', S.fnv(new Uint8Array(S.renderWav(W1, { bars: 1 }).wav)) !== H0 && S.renderWav(W1, { bars: 1 }).hits === rw.hits);
t('all 12 melody voices render', S.MELODY.every((_, v) => { const q = S.starter('boom-bap'); q.melv = v; return S.fnv(new Uint8Array(S.renderWav(q, { bars: 1 }).wav)) !== H0; }));
t('cowbell lock changes the melody sound', S.fnv(new Uint8Array(S.renderWav(W1, { bars: 1, cb: 1 }).wav)) !== S.fnv(new Uint8Array(S.renderWav(W1, { bars: 1 }).wav)));
const kicks = W0.pat[0][0].slice(0, 16).filter(v => v).length, hats = W0.pat[0][3].slice(0, 16).filter(v => v).length;
const rm = S.renderWav(W0, { bars: 1, mute: 1 });
t('mute silences a row', rm.hits === rw.hits - kicks && S.fnv(new Uint8Array(rm.wav)) !== H0);
const rs = S.renderWav(W0, { bars: 1, solo: 8 });
t('solo plays only the soloed row', rs.hits === hats && S.fnv(new Uint8Array(rs.wav)) !== H0);
const wr = S.renderWav(W0, { bars: 1, roll: true });
t('ROLL adds three closed-hat repeats per hat hit', wr.hits === rw.hits + 3 * hats && S.fnv(new Uint8Array(wr.wav)) !== H0);
t('808 decay changes the bass', S.fnv(new Uint8Array(S.renderWav(W0, { bars: 1, decay: 0 }).wav)) !== H0 && S.fnv(new Uint8Array(S.renderWav(W0, { bars: 1, decay: 1 }).wav)) !== H0);
const Wf = S.starter('boom-bap'); Wf.row_fx_send[1] = 0x8F;
const rf = S.renderWav(Wf, { bars: 1 });
t('row FX sends add Tape Dirt and Slapback voices', rf.hits === rw.hits && rf.voices > rw.voices && S.fnv(new Uint8Array(rf.wav)) !== H0);
const Wg = S.starter('boom-bap'); Wg.grit_mode = 1; const rg = S.renderWav(Wg, { bars: 1 }); Wg.grit_mode = 2; const rg2 = S.renderWav(Wg, { bars: 1 });
t('grit 12B and 8B change the WAV and differ from each other', S.fnv(new Uint8Array(rg.wav)) !== H0 && S.fnv(new Uint8Array(rg2.wav)) !== S.fnv(new Uint8Array(rg.wav)));
const Wt = S.starter('boom-bap'); Wt.tape = 2; Wt.grit_mode = 1;
t('tape colour and grit render together', S.fnv(new Uint8Array(S.renderWav(Wt, { bars: 1 }).wav)) !== H0);
const Wp = S.starter('boom-bap'); Wp.screwed_speed = 1; const rp = S.renderWav(Wp, { bars: 1 }); Wp.screwed_speed = 2; const rp2 = S.renderWav(Wp, { bars: 1 });
t('screwed speed slows the render', rp.seconds > rw.seconds + 0.3 && rp2.seconds > rp.seconds);
const W3 = S.starter('boom-bap'); W3.grid_mode = 1;
t('triplet grid: 12 steps, same bar length, first 12 steps play', S.renderWav(W3, { bars: 1 }).hits < rw.hits && (() => { const q = S.starter('boom-bap'); q.grid_mode = 1; q.pat[0][0][12] = 127; return S.renderWav(q, { bars: 1 }).hits === S.renderWav(W3, { bars: 1 }).hits; })());
const Wb = S.starter('boom-bap'); Wb.bassv = 1;
t('bass voice plays the pattern bass instead of the 808 sample', S.fnv(new Uint8Array(S.renderWav(Wb, { bars: 1 }).wav)) !== H0);
const take = new Int8Array(6000); for (let i = 0; i < take.length; i++) take[i] = Math.round(90 * Math.sin(i / 12));
const rv = S.renderWav(W0, { bars: 1, take }), Wv = Object.assign({}, W0, { vocal_flags: 1 }), rv2 = S.renderWav(Wv, { bars: 1, take });
t('vocal take mixes into the WAV (1 s at 6 kHz)', rv.vocalSeconds > 0.9 && rv.vocalSeconds < 1.1 && S.fnv(new Uint8Array(rv.wav)) !== H0);
t('vocal reverse flag changes the mix', S.fnv(new Uint8Array(rv2.wav)) !== S.fnv(new Uint8Array(rv.wav)));
t('vocal trim cuts the take', S.renderWav(Object.assign({}, W0, { vocal_trim_start: 20, vocal_trim_end: 40 }), { bars: 1, take }).vocalSeconds < 0.45);

// MS-28: recorded death samples as song rows (P.snd[row] = 0x80 | kind, kinds 8..15)
t('death samples: 8 names, 1 s buffers, audible', S.SAMPLE_NAMES.length === 8 && [...Array(8)].every((_, i) => { const d = S.death(i); let pk = 0; for (const v of d) pk = Math.max(pk, Math.abs(v)); return d.length === 8000 && pk > 30; }));
t('death samples differ and are deterministic', S.fnv(S.death(1)) !== S.fnv(S.death(3)) && S.fnv(S.death(4)) === S.fnv(S.death(4)));
const Ws = S.starter('boom-bap'); Ws.snd[0] = 0x80 | (S.SAMPLE_DEATH + 1); Ws.pat[0][0].fill(0); Ws.pat[0][0][0] = 120;
t('sample row round-trips through .msig', (() => { const u = S.unpack(S.pack(Ws)); return u.ok === 0 && u.proj.snd[0] === 0x89 && S.unpack(S.pack(u.proj)).proj.snd[0] === 0x89; })());
t('sample row sanitises to a recorded kind and synth rows clamp to the last sound (12 = riser)', S.sanitize(Object.assign({}, Ws, { snd: [0x8f, 0x89, 0x80 | 7, 0x80, 0x85, 99, -3, 0x80 | 15] })).snd.join() === [0x8f, 0x89, 0, 0, 0, 12, 0, 0x8f].join());
const rws = S.renderWav(Ws, { bars: 1 }), rwk = S.renderWav(Object.assign({}, Ws, { snd: S.starter('boom-bap').snd }), { bars: 1 });
t('sample row renders in place of the synth row', rws.hits === rwk.hits && S.fnv(new Uint8Array(rws.wav)) !== S.fnv(new Uint8Array(rwk.wav)) && S.fnv(new Uint8Array(rws.wav)) !== H0);
t('sample row labels', S.insShort(0x89) === 'SCREM' && S.insName(0x89) === 'SCREAM' && S.insShort(2) === 'SNR' && S.insName(4) === 'CLOSED HAT');
t('sample rows ignore row FX sends', (() => { const q = S.starter('boom-bap'); q.snd[0] = 0x88; q.pat[0][0].fill(0); q.pat[0][0][0] = 120; q.row_fx_send[0] = 0x8F; const a = S.renderWav(q, { bars: 1 }); q.row_fx_send[0] = 0; const c = S.renderWav(q, { bars: 1 }); return a.voices === c.voices; })());

// ---- MS-29: Phonk Producer Toolkit pass (PHONK RISER, Phonk House 132 template, hooks, 808 grooves, vinyl bed, master chain)
t('13 sounds: 12 drums/bass + PHONK RISER', S.SOUNDS.length === 13 && S.SOUNDS[12][1] === 'RISER' && S.LEN[12] === 19845);
t('riser swells and matches the C synth (FNV 4260245598)', (() => { const r = S.render(12); let pk = 0; for (const v of r) pk = Math.max(pk, Math.abs(v)); const q = k => { let s = 0; for (let i = Math.floor(k * r.length / 4); i < Math.floor((k + 1) * r.length / 4); i++) s += r[i] * r[i]; return s; }; return pk > 60 && q(3) > q(0) * 8; })());
const PH = S.starter('phonk-house');
t('phonk-house: 132 BPM F minor template, WARM tape, 8-part chain', PH.bpm === 132 && PH.name === 'PHONK HOUSE 132' && PH.bassnote === 29 && PH.tape === 1 && PH.songmode === 1 && PH.chainlen === 8 && PH.chain.slice(0, 8).join() === '0,0,1,2,2,3,2,4' && PH.snd.join() === '0,3,2,4,5,6,12,10');
t('phonk-house: packed bytes match the C template (phk_build)', S.fnv(S.pack(PH)) === 2350219129 && S.unpack(S.pack(PH)).ok === 0 && S.unpack(S.pack(PH)).proj.snd[6] === 12);
const kicks4 = p => [0, 4, 8, 12].every(s => PH.pat[p][0][s] === (s ? 112 : 127)) && [4, 12].every(s => PH.pat[p][1][s] === 112);
t('phonk-house drums: kick 4-on-the-floor and clap on 2 and 4', [0, 1, 2, 3].every(kicks4) && PH.pat[4][1][4] === 90 && PH.pat[4][0][4] === 108);
t('phonk-house hats: 1/8 closed hats and open hat at step 14', [0, 1, 2, 3].every(p => [0, 2, 4, 6, 8, 10, 12].every(s => PH.pat[p][3][s]) && PH.pat[p][4][14] === 88));
t('phonk-house bass: F F F C in B/C/E and F G Ab F in D', [[1, [0, 0, 0, 7]], [2, [0, 0, 0, 7]], [3, [0, 2, 3, 0]], [4, [0, 0, 0, 7]]].every(([p, n]) => [0, 4, 8, 12].every((s, k) => PH.pat[p][7][s] && PH.note[p][s] === n[k])));
t('phonk-house riser at step 8 of Bass, Variation and Outro only', PH.pat[1][6][8] === 96 && PH.pat[3][6][8] === 96 && PH.pat[4][6][8] === 92 && !PH.pat[0][6][8] && !PH.pat[2][6][8]);
t('phonk-house cowbell hooks on the melody layer, C phrygian set', PH.mel[2].slice(0, 16).join() === S.HOOKS[0].note.join() && PH.mel[3].slice(0, 16).join() === S.HOOKS[1].note.join() && PH.mel[4].slice(0, 16).join() === S.HOOKS[2].note.join() && S.HOOKS.every(h => h.note.filter(n => n !== 255).every(n => S.scaleOk(n, 2))) && PH.mel[2][16] === 255 && S.summary(PH).mel === 24 && S.summary(PH).seconds === 14.5);
t('toolkit hook and groove helpers write a pattern', (() => { const q = S.starter('phonk-house'); S.applyHook(q, 0, 1); S.applyBassGroove(q, 0, 1); return q.mel[0][6] === 24 && q.mel[0][16] === 255 && q.note[0][4] === 2 && q.pat[0][7][4] === 108 && q.pat[0][7][2] === 0; })());
t('toolkit hook and groove names are the pack note lists; hook 3 has 16th pickups at steps 5 and 15', S.HOOKS.map(h => h.name).join() === 'F F G Ab,F G Ab C,F Ab G F' && S.GROOVES.map(g => g.name).join() === 'F F F C,F G Ab F' && S.HOOKS[2].note[5] === 19 && S.HOOKS[2].note[15] === 17);
t('toolkit helpers clamp bad pattern and index to 0 like C', (() => { const q = S.starter('phonk-house'); S.applyHook(q, 0, 1); S.applyBassGroove(q, 0, 1); S.applyHook(q, -1, 5); S.applyBassGroove(q, 9, 9); return q.mel[0].slice(0, 16).join() === S.HOOKS[0].note.join() && q.note[0][12] === 7 && q.pat[0][7][12] === 112; })());
t('toolkit sections match the chain', S.PHONK_SECTIONS.join() === 'INTRO,DRUMS,BASS,COWBELL LEAD,DROP,VARIATION,DROP,OUTRO' && PHK_SECTIONS_OK());
function PHK_SECTIONS_OK() { return PH.chain.slice(0, 8).map(p => ['A', 'B', 'C', 'D', 'E'][p]).join('') === 'AABCCDCE'; }
const wph = S.renderWav(PH, {}), wphv = S.renderWav(PH, { vinyl: true });
t('phonk-house WAV: 8 bars, riser, bass and melody in the mix', wph.seconds > 15 && wph.seconds < 16.5 && wph.hits > 100 && wph.voices > wph.hits && wphv.hits === wph.hits);
t('vinyl bed: 4096-sample deterministic mirror of the C loop (FNV 9004732)', S.vinyl().length === 4096 && S.fnv(S.vinyl()) === 9004732 && S.vinyl().every(v => Math.abs(v) < 128));
t('vinyl option changes the WAV at the same hit count, deterministic', S.fnv(new Uint8Array(wphv.wav)) !== S.fnv(new Uint8Array(wph.wav)) && S.fnv(new Uint8Array(S.renderWav(PH, { vinyl: true }).wav)) === S.fnv(new Uint8Array(wphv.wav)));
t('riser row renders through the tape bank (row 6 = PHONK RISER)', (() => { const q = S.starter('phonk-house'); q.pat[0][6][8] = 100; const a = S.renderWav(q, {}); q.snd[6] = 4; const c = S.renderWav(q, {}); return S.fnv(new Uint8Array(a.wav)) !== S.fnv(new Uint8Array(c.wav)); })());
const sigSrc = fs.readFileSync(__dirname + '/../editor/editor_sigil.js', 'utf8');
t('editor offers the Phonk House 132 starter, hooks, grooves and vinyl toggle', sigSrc.includes("'phonk-house'") && sigSrc.includes('Phonk House 132') && sigSrc.includes('NRSigil.HOOKS') && sigSrc.includes('NRSigil.GROOVES') && sigSrc.includes('VINYL') && sigSrc.includes('vinyl: sigilVinyl') && sigSrc.includes('sigilResetLive'));

const blk = S.buildDS(P).block; t('block header', Buffer.from(blk.slice(0, 8)).toString() === 'NRGDATA1' && Buffer.from(blk.slice(20, 24)).toString() === 'SGPJ');
const rom = fs.readFileSync(__dirname + '/../engine/sigil/nr_sigil.nds'), out = Kit.patchROM(new Uint8Array(rom), blk); t('patchROM accepts the block', out.rom.length === rom.length && !!Buffer.from(out.rom).includes(Buffer.from(b.slice(0, 40))));
t('ROM has the NRGDATA1 block and is a sane size', rom.length > 200000 && rom.length < 600000 && Buffer.from(rom).includes(Buffer.from('NRGDATA1')));
const T = require('../kit/nrtemplates.js'), ap = T.apply('music_maker', JSON.parse(fs.readFileSync(__dirname + '/../examples/lakewood_run.json')), {}); t('music_maker template opens Sigil Studio', ap.tab === 'sigil' && ap.project.sigil && ap.project.sigil.bpm === 92);
console.log(`sigil: ${pass} passed, ${fail} failed`); process.exit(fail ? 1 : 0);
