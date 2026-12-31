/* MEMPHIS SIGIL kit side: .msig project codec (byte-identical to engine/sigil/source/msig.h), the integer drum synth (identical to synth.h, so the
   editor previews exactly what the DS plays), a WAV renderer that follows the DS sequencer rules (swing, pitch, volume, hat choke, song chain),
   starter projects built from the Korg DS-10 / M01 data, and the DS ROM data block (section "SGPJ"). */
(function (root) {
    const node = typeof module !== 'undefined', S = {};
    S.ROWS = 8; S.STEPS = 32; S.PATS = 5; S.VER = 4; S.HZ = 22050; S.MEL = 25; S.MEL_REST = 255; S.KITS = 4;
    S.PAY = { 1: 1504, 2: 1506, 3: 1669, 4: 1688 }; S.SIZE = 8 + S.PAY[4] + 4;   // v4 adds the vocal reference and gear tail (19 bytes)
    S.SOUNDS = [['808 KICK', 'KICK'], ['PUNCH KICK', 'PNCH'], ['SNARE', 'SNR'], ['CLAP', 'CLAP'], ['CLOSED HAT', 'CHAT'], ['OPEN HAT', 'OHAT'], ['COWBELL', 'COWB'], ['RIMSHOT', 'RIM'], ['METAL HAT', 'METL'], ['PERC TOM', 'PERC'], ['808 BASS', 'BASS'], ['SNAP SNARE', 'SNP2'], ['PHONK RISER', 'RISER']];
    const LEN = [11025, 5512, 4851, 5512, 1543, 8820, 6615, 1323, 3308, 6615, 19845, 4410, 19845], TUNE = [[0x11, 0x4c], [0x11, 0x43], [0x1d, 0x44], [0x1d, 0x21], [0x7f, 0], [0x7f, 1], [0x15, 0x1c], [0x39, 0], [0x7f, 3], [0x3e, 0], [0x0e, 0x61], [0x39, 0], [0, 0]];
    S.LEN = LEN; S.ROOT_MIDI = 33; S.PAN = [64, 64, 80, 40, 90, 100, 30, 64];
    /* ---------------- CRC32 + codec */
    const CT = new Uint32Array(256); for (let i = 0; i < 256; i++) { let c = i; for (let k = 0; k < 8; k++) c = c & 1 ? (c >>> 1) ^ 0xEDB88320 : c >>> 1; CT[i] = c >>> 0; }
    S.crc = (b, n) => { let c = 0xFFFFFFFF; for (let i = 0; i < n; i++) c = CT[(c ^ b[i]) & 255] ^ (c >>> 8); return (~c) >>> 0; };
    S.blank = () => ({ name: 'NEW SONG', bpm: 100, swing: 0, master: 110, npat: 5, chainlen: 1, chain: new Array(16).fill(0), songmode: 0, bassnote: 33, snd: [0, 2, 3, 4, 5, 6, 7, 10], pitch: new Array(8).fill(0), vol: [118, 100, 100, 80, 100, 70, 100, 115], tape: 0, bassv: 255, kit: 0, melv: 0, meloct: 4, pat: Array.from({ length: 5 }, () => Array.from({ length: 8 }, () => new Array(32).fill(0))), note: Array.from({ length: 5 }, () => new Array(32).fill(0)), mel: Array.from({ length: 5 }, () => new Array(32).fill(255)), vocal_slot: 255, vocal_rate_mode: 0, vocal_trim_start: 0, vocal_trim_end: 600, vocal_pitch: 0, vocal_flags: 0, grid_mode: 0, grit_mode: 0, screwed_speed: 0, row_fx_send: new Array(8).fill(0) });
    /* the four drum kits and the twelve melody presets, in the same order as engine/sigil/source/main.c */
    S.KIT_LIST = [{ id: 'graveyard', name: 'GRAVEYARD', snd: [0, 2, 3, 4, 5, 6, 7, 10] }, { id: 'cassette', name: 'CASSETTE', snd: [1, 11, 3, 4, 5, 7, 9, 10] }, { id: 'northside', name: 'NORTHSIDE', snd: [0, 2, 3, 8, 5, 9, 6, 10] }, { id: 'club', name: 'CLUB', snd: [1, 2, 3, 4, 5, 6, 9, 10] }];
    S.MELODY = ['MINOR PIANO', 'HAUNTED ORGAN', 'CHOIR PAD', 'COLD STRINGS', 'DETUNED BELLS', 'BLACK CANDLE', 'CHAPEL CHOIR', 'RADIO GHOST', 'CHURCH ORGAN', 'VINYL KEYS', 'FOG PAD', 'FUNK CLAV'];
    S.applyKit = (P, k) => { const kit = S.KIT_LIST[((+k % S.KITS) + S.KITS) % S.KITS]; P.kit = S.KIT_LIST.indexOf(kit); for (let r = 0; r < 8; r++) P.snd[r] = kit.snd[r]; P.snd[7] = 10; return P; };
    /* MS-28: the 8 North Memphis death sounds (mirror of engine/northmemphis/source/death_sfx.h), 8 kHz 1 s; a song row
       with S.INS_SMP set plays one of them (P.snd[row] = 0x80 | kind, kind 8..15) as the recorded street sample. */
    S.SAMPLE_DEATH = 8; S.SAMPLE_N = 16; S.INS_SMP = 0x80;
    S.SAMPLE_NAMES = ['GRUNT', 'SCREAM', 'GURGLE', 'COUGH', 'WAIL', 'YELP', 'THUD', 'GASP'];
    S.SAMPLE_SHORT = ['GRUNT', 'SCREM', 'GRGL', 'COUGH', 'WAIL', 'YELP', 'THUD', 'GASP'];
    S.insName = v => (v & 0x80) ? (S.SAMPLE_NAMES[(v & 0x7f) - S.SAMPLE_DEATH] || 'SAMPLE') : (S.SOUNDS[v] ? S.SOUNDS[v][0] : '808 KICK');
    S.insShort = v => (v & 0x80) ? (S.SAMPLE_SHORT[(v & 0x7f) - S.SAMPLE_DEATH] || 'SMP') : (S.SOUNDS[v] ? S.SOUNDS[v][1] : 'KICK');
    const dxLut = new Int16Array(256); for (let i = 0; i < 256; i++) { const x = i < 128 ? i : i - 128, u = x * (128 - x), s = Math.floor(32767 * 16 * u / (81920 - 4 * u)); dxLut[i] = i < 128 ? s : -s; }
    const dxInc = hz => { if (hz < 1) hz = 1; return Math.floor(hz * 4294967296 / 8000) >>> 0; };
    const dxSeries = new Map();
    S.death = id => {
        id = Math.max(0, Math.min(7, id | 0)); if (dxSeries.has(id)) return dxSeries.get(id);
        const active = [3400, 6600, 6000, 2200, 8000, 1300, 4200, 7400][id], out = new Int8Array(8000);
        let ph = 0, ph2 = 0, vib = 0, rng = (0x9E3779B9 + Math.imul(id, 2654435761)) >>> 0, lp = 0, prev = 0;
        const sin = p => dxLut[(p >>> 24) & 255], saw = p => (p >>> 16) - 32768;
        const noise = () => { rng = (rng ^ (rng << 13)) >>> 0; rng = (rng ^ (rng >>> 17)) >>> 0; rng = (rng ^ (rng << 5)) >>> 0; const n = (rng >>> 8) & 0xffff; return n >= 32768 ? n - 65536 : n; };
        for (let i = 0; i < active; i++) {
            let v = 0, env = 256;
            switch (id) {
            case 0: { const hz = 125 - Math.trunc(i * 47 / active); ph = (ph + dxInc(hz)) >>> 0; const w = saw(ph); lp += (w - lp) >> 2; vib = (vib + dxInc(28)) >>> 0; const nz = noise(); v = Math.trunc(lp * 3 / 4) + Math.trunc((nz >> 3) * (80 + (sin(vib) >> 9)) / 256); env = i < 50 ? Math.trunc(i * 256 / 50) : Math.trunc(256 * (active - i) / (active - 50)); break; }
            case 1: { let hz = i < 600 ? 520 + Math.trunc(i * 260 / 600) : 780 - Math.trunc((i - 600) * 350 / (active - 600)); vib = (vib + dxInc(8)) >>> 0; hz += (sin(vib) * 10) >> 15; ph = (ph + dxInc(hz)) >>> 0; const a = sin(ph), b = sin((ph * 2) >>> 0), c = saw(ph); v = Math.trunc(a * 3 / 4) + (b >> 2) + Math.trunc(c / 5); v += noise() >> 4; env = i < 80 ? Math.trunc(i * 256 / 80) : (i < 4800 ? 256 : Math.trunc(256 * (active - i) / (active - 4800))); break; }
            case 2: { ph = (ph + dxInc(68)) >>> 0; ph2 = (ph2 + dxInc(172)) >>> 0; const nz = noise(); lp += (nz - lp) >> 4; const g = Math.max(24, Math.min(255, (lp >> 8) + 128)); v = Math.trunc(sin(ph) * 5 / 6); v = (v * g) >> 8; v += Math.trunc(((sin(ph2) * g) >> 8) / 4); v += Math.trunc((nz >> 5) * (256 - g) / 1024); env = i < 60 ? Math.trunc(i * 256 / 60) : Math.trunc(256 * (active - i) / (active - 60)); break; }
            case 3: { let a = -1, b = -1; if (i < 420) { a = 0; b = 420; } else if (i >= 760 && i < 1180) { a = 760; b = 1180; } else if (i >= 1580) { a = 1580; b = 2200; } if (a >= 0) { const nz = noise(), hp = nz - prev; prev = nz; ph = (ph + dxInc(108)) >>> 0; const w = saw(ph); lp += (w - lp) >> 1; const k = i - a, len = b - a; env = k < 14 ? Math.trunc(k * 256 / 14) : Math.trunc(256 * (len - k) / len); v = Math.trunc(hp / 3) + (lp >> 2); } else env = 0; break; }
            case 4: { let hz = 440 - Math.trunc(i * 270 / active); vib = (vib + dxInc(6)) >>> 0; hz += (sin(vib) * 16) >> 15; ph = (ph + dxInc(hz)) >>> 0; const s = sin(ph), w = saw(ph); lp += (w - lp) >> 3; v = Math.trunc(s * 3 / 4) + Math.trunc(lp / 3); v += noise() >> 4; env = i < 350 ? Math.trunc(i * 256 / 350) : (i < 1100 ? 256 : Math.trunc(256 * (active - i) / (active - 1100))); break; }
            case 5: { const hz = 980 - Math.trunc(i * 380 / active); ph = (ph + dxInc(hz)) >>> 0; v = Math.trunc((sin(ph) + (sin((ph * 2) >>> 0) >> 2)) * 3 / 4); v += noise() >> 5; env = i < 20 ? Math.trunc(i * 256 / 20) : Math.trunc(256 * (active - i) / (active - 20)); break; }
            case 6: { if (i < 700) { const hz = 300 - Math.trunc(i * 160 / 700); ph = (ph + dxInc(hz)) >>> 0; v = (saw(ph) >> 1) + (sin(ph) >> 1); env = Math.trunc((i < 20 ? Math.trunc(i * 256 / 20) : Math.trunc(256 * (700 - i) / 680)) * 3 / 4); } else { const k = i - 700, hz = 52 + (k < 300 ? Math.trunc((300 - k) / 10) : 0); ph = (ph + dxInc(hz)) >>> 0; const nz = noise(); lp += (nz - lp) >> 2; v = Math.trunc(sin(ph) * 3 / 4) + (lp >> 2); env = Math.trunc(256 * (active - i) / (active - 700)); if (k < 120) env = Math.trunc(env * k / 120); } break; }
            default: { const nz = noise(); if (i < 2600) { const hp = nz - prev; prev = nz; v = Math.trunc(hp / 3); env = i < 220 ? Math.trunc(i * 256 / 220) : Math.trunc(256 * (2600 - i) / 2380); } else if (i < 3600) { env = 0; v = 0; } else { lp += (nz - lp) >> 2; ph = (ph + dxInc(138)) >>> 0; v = (lp >> 1) + Math.trunc(sin(ph) / 6); env = Math.trunc(256 * (active - i) / (active - 3600)); if (i - 3600 < 100) env = Math.trunc(env * (i - 3600) / 100); } break; }
            }
            if (env < 0) env = 0; if (env > 256) env = 256;
            const s = (v * env) >> 8;
            out[i] = Math.max(-128, Math.min(127, Math.max(-30000, Math.min(30000, s)) >> 8));
        }
        dxSeries.set(id, out); return out;
    };
    /* MS-29: Phonk Producer Toolkit helpers (mirror of engine/northmemphis/source/phonk_house.h): the vinyl texture loop,
       the three cowbell melodies and the two 808 bass grooves. Notes are melody-layer semitones above the C4 base (F=17, G=19, Ab=20, C=24). */
    S.VINYL_N = 4096; S.VINYL_VOL = 28;
    let vinylCache = null;
    S.vinyl = () => {
        if (vinylCache) return vinylCache;
        const o = new Int8Array(S.VINYL_N); let rs = 0xC4A7C10 >>> 0, lp = 0;
        const noise = () => { rs = (rs ^ (rs << 13)) >>> 0; rs = (rs ^ (rs >>> 17)) >>> 0; rs = (rs ^ (rs << 5)) >>> 0; return ((rs >>> 8) & 0xffff) << 16 >> 16; };
        for (let i = 0; i < S.VINYL_N; i++) {
            const nz = noise(); lp += (nz - lp) >> 3; let v = lp;
            if ((noise() & 1023) < 9) v += Math.trunc(noise() / 2);
            if ((noise() & 255) < 3) v += Math.trunc(noise() / 4);
            v = Math.trunc(v / 256); o[i] = v > 127 ? 127 : v < -128 ? -128 : v;
        }
        return (vinylCache = o);
    };
    S.PHONK_SECTIONS = ['INTRO', 'DRUMS', 'BASS', 'COWBELL LEAD', 'DROP', 'VARIATION', 'DROP', 'OUTRO'];
    S.HOOKS = [{ name: 'F F G Ab', note: [17, 255, 17, 255, 19, 255, 20, 255, 17, 255, 17, 255, 19, 255, 20, 255] },
        { name: 'F G Ab C', note: [17, 255, 19, 255, 20, 255, 24, 255, 17, 255, 19, 255, 20, 255, 24, 255] },
        { name: 'F Ab G F', note: [17, 255, 20, 255, 255, 19, 255, 255, 17, 255, 17, 255, 20, 255, 19, 17] }];
    S.GROOVES = [{ name: 'F F F C', note: [0, 0, 0, 7] }, { name: 'F G Ab F', note: [0, 2, 3, 0] }];
    /* bad pattern or index falls to 0, the same rule as phk_apply_hook / phk_apply_bass in phonk_house.h */
    S.applyHook = (P, p, h) => { p = p | 0; h = h | 0; if (p < 0 || p > 4) p = 0; if (h < 0 || h > 2) h = 0; const n = S.HOOKS[h].note; for (let s = 0; s < 32; s++) P.mel[p][s] = s < 16 ? n[s] : 255; return P; };
    S.applyBassGroove = (P, p, g) => {
        p = p | 0; g = g | 0; if (p < 0 || p > 4) p = 0; if (g < 0 || g > 1) g = 0; if (!P.note) P.note = S.blank().note;
        P.pat[p][7].fill(0); P.note[p].fill(0); const vel = [118, 108, 108, 112], n = S.GROOVES[g].note;
        for (let k = 0; k < 4; k++) { P.pat[p][7][k * 4] = vel[k]; P.note[p][k * 4] = n[k]; }
        return P;
    };
    /* clamp to the ranges unpack() accepts, so a project built from a capability-map value always reloads */
    S.sanitize = P => {
        const q = (v, a, z, d) => { v = Math.round(+v); return Number.isFinite(v) ? Math.max(a, Math.min(z, v)) : d; }, Q = Object.assign({}, P);
        Q.bpm = q(P.bpm, 40, 240, 100); Q.npat = q(P.npat, 1, 5, 5); Q.chainlen = q(P.chainlen, 1, 16, 1);
        Q.swing = q(P.swing, 0, 100, 0); Q.master = q(P.master, 0, 127, 110); Q.kit = q(P.kit, 0, 3, 0);
        Q.melv = q(P.melv, 0, 11, 0); Q.meloct = q(P.meloct, 2, 5, 4); Q.bassnote = q(P.bassnote, 0, 127, 33);
        Q.snd = (P.snd || []).map(v => { v = Math.round(+v); if (!Number.isFinite(v)) return 0; if (v & 0x80) { const k = v & 0x7f; return k >= S.SAMPLE_DEATH && k < S.SAMPLE_N ? (v & 0xff) : 0; } return Math.max(0, Math.min(S.SOUNDS.length - 1, v)); }); Q.vol = (P.vol || []).map(v => q(v, 0, 127, 100));
        Q.pitch = (P.pitch || []).map(v => q(v, -24, 24, 0)); Q.chain = (P.chain || []).slice(0, 16).map(v => q(v, 0, 4, 0));
        Q.vocal_slot = P.vocal_slot == null ? 255 : q(P.vocal_slot, 0, 255, 255); if (Q.vocal_slot !== 255 && Q.vocal_slot > 3) Q.vocal_slot = 255;
        Q.vocal_rate_mode = q(P.vocal_rate_mode, 0, 3, 0); Q.vocal_trim_start = q(P.vocal_trim_start, 0, 600, 0); Q.vocal_trim_end = q(P.vocal_trim_end == null ? 600 : P.vocal_trim_end, 0, 600, 600); if (Q.vocal_trim_end < Q.vocal_trim_start) Q.vocal_trim_end = Q.vocal_trim_start;
        Q.vocal_pitch = q(P.vocal_pitch, -12, 12, 0); Q.vocal_flags = q(P.vocal_flags, 0, 31, 0); Q.grid_mode = q(P.grid_mode, 0, 1, 0); Q.grit_mode = q(P.grit_mode, 0,2, 0); Q.screwed_speed = q(P.screwed_speed, 0, 2, 0);
        Q.row_fx_send = Array.from({ length: 8 }, (_, i) => q((P.row_fx_send || [])[i], 0, 255, 0));
        return Q;
    };
    S.pack = P => {
        P = S.sanitize(P);
        const b = new Uint8Array(S.SIZE); let o = 0; b.set([77, 83, 73, 71], 0); o = 4; b[o++] = S.VER; b[o++] = 0; const sz = o; o += 2;
        const nm = String(P.name || '').toUpperCase().slice(0, 15); for (let i = 0; i < 16; i++) b[o + i] = i < nm.length ? nm.charCodeAt(i) & 127 : 0; o += 16;
        b[o++] = P.bpm & 255; b[o++] = P.bpm >> 8; b[o++] = P.swing; b[o++] = P.master; b[o++] = P.npat; b[o++] = P.chainlen; for (let i = 0; i < 16; i++) b[o++] = P.chain[i] | 0; b[o++] = P.songmode; b[o++] = P.bassnote;
        for (let i = 0; i < 8; i++) b[o++] = P.snd[i]; for (let i = 0; i < 8; i++) b[o++] = P.pitch[i] & 255; for (let i = 0; i < 8; i++) b[o++] = P.vol[i];
        b[o++] = P.tape | 0; b[o++] = P.bassv == null ? 255 : P.bassv | 0;
        for (let p = 0; p < 5; p++) { for (let r = 0; r < 8; r++) for (let s = 0; s < 32; s++) b[o++] = P.pat[p][r][s] | 0; for (let s = 0; s < 32; s++) b[o++] = P.note[p][s] | 0; }
        b[o++] = P.kit | 0; b[o++] = P.melv | 0; b[o++] = P.meloct == null ? 4 : P.meloct | 0;
        for (let p = 0; p < 5; p++) for (let s = 0; s < 32; s++) b[o++] = P.mel[p][s] == null ? 255 : P.mel[p][s] | 0;
        b[o++] = P.vocal_slot & 255; b[o++] = P.vocal_rate_mode & 255; b[o++] = P.vocal_trim_start & 255; b[o++] = (P.vocal_trim_start >> 8) & 255;
        b[o++] = P.vocal_trim_end & 255; b[o++] = (P.vocal_trim_end >> 8) & 255; b[o++] = P.vocal_pitch & 255; b[o++] = P.vocal_flags & 255;
        b[o++] = P.grid_mode & 255; b[o++] = P.grit_mode & 255; b[o++] = P.screwed_speed & 255; for (let i = 0; i < 8; i++) b[o++] = P.row_fx_send[i] & 255;
        const pay = o - (sz + 2); b[sz] = pay & 255; b[sz + 1] = pay >> 8; const c = S.crc(b, o); b[o++] = c & 255; b[o++] = (c >>> 8) & 255; b[o++] = (c >>> 16) & 255; b[o++] = c >>> 24; return b.slice(0, o);
    };
    /* returns {ok:0, proj} or {ok:code}: 1 too short, 2 bad magic, 3 version too new, 4 bad crc, 5 size mismatch / out of range */
    S.unpack = b => {
        const n = b.length; if (n < 12) return { ok: 1 }; if (b[0] !== 77 || b[1] !== 83 || b[2] !== 73 || b[3] !== 71) return { ok: 2 }; const ver = b[4] | b[5] << 8; if (ver < 1 || ver > S.VER) return { ok: 3 };
        const pay = b[6] | b[7] << 8; if (n < 8 + pay + 4) return { ok: 1 }; const c = S.crc(b, 8 + pay), s = (b[8 + pay] | b[9 + pay] << 8 | b[10 + pay] << 16 | b[11 + pay] << 24) >>> 0; if (c !== s) return { ok: 4 }; if (pay !== S.PAY[ver]) return { ok: 5 };
        const P = S.blank(); let o = 8; let nm = ''; for (let i = 0; i < 16 && b[o + i]; i++) nm += String.fromCharCode(b[o + i]); P.name = nm; o += 16; P.bpm = b[o] | b[o + 1] << 8; o += 2; P.swing = b[o++]; P.master = b[o++]; P.npat = b[o++]; P.chainlen = b[o++];
        for (let i = 0; i < 16; i++) P.chain[i] = b[o++]; P.songmode = b[o++]; P.bassnote = b[o++]; for (let i = 0; i < 8; i++) P.snd[i] = b[o++]; for (let i = 0; i < 8; i++) P.pitch[i] = (b[o++] << 24) >> 24; for (let i = 0; i < 8; i++) P.vol[i] = b[o++];
        if (ver >= 2) { P.tape = b[o++]; P.bassv = b[o++]; } else { P.tape = 0; P.bassv = 255; }
        for (let p = 0; p < 5; p++) { for (let r = 0; r < 8; r++) for (let s2 = 0; s2 < 32; s2++) P.pat[p][r][s2] = b[o++]; for (let s2 = 0; s2 < 32; s2++) P.note[p][s2] = b[o++]; }
        if (ver >= 3) { P.kit = b[o++]; P.melv = b[o++]; P.meloct = b[o++]; for (let p = 0; p < 5; p++) for (let s2 = 0; s2 < 32; s2++) P.mel[p][s2] = b[o++]; }
        if (ver >= 4) { P.vocal_slot = b[o++]; P.vocal_rate_mode = b[o++]; P.vocal_trim_start = b[o] | b[o + 1] << 8; o += 2; P.vocal_trim_end = b[o] | b[o + 1] << 8; o += 2; P.vocal_pitch = (b[o++] << 24) >> 24; P.vocal_flags = b[o++]; P.grid_mode = b[o++]; P.grit_mode = b[o++]; P.screwed_speed = b[o++]; for (let i = 0; i < 8; i++) P.row_fx_send[i] = b[o++]; }
        if (P.bpm < 40 || P.bpm > 240 || P.npat > 5 || P.chainlen > 16) return { ok: 5 };
        if (P.kit >= S.KITS) P.kit = 0; if (P.melv > 11) P.melv = 0; if (P.meloct < 2 || P.meloct > 5) P.meloct = 4;
        for (let p = 0; p < 5; p++) for (let s2 = 0; s2 < 32; s2++) if (P.mel[p][s2] >= S.MEL && P.mel[p][s2] !== 255) P.mel[p][s2] = 255;
        if (P.vocal_slot !== 255 && P.vocal_slot > 3) P.vocal_slot = 255; if (P.vocal_rate_mode >= 4) P.vocal_rate_mode = 0;
        if (P.vocal_trim_start > 600) P.vocal_trim_start = 600; if (P.vocal_trim_end > 600) P.vocal_trim_end = 600; if (P.vocal_trim_end < P.vocal_trim_start) P.vocal_trim_end = P.vocal_trim_start;
        if (P.vocal_pitch < -12) P.vocal_pitch = -12; if (P.vocal_pitch > 12) P.vocal_pitch = 12; P.vocal_flags &= 0x1F;
        if (P.grid_mode > 1) P.grid_mode = 0; if (P.grit_mode > 2) P.grit_mode = 0; if (P.screwed_speed > 2) P.screwed_speed = 0;
        return { ok: 0, proj: P };
    };
    /* ---------------- the integer drum synth (mirror of synth.h) */
    const mul15 = (a, b) => Math.floor(a * b / 32768), clip16 = v => v > 32767 ? 32767 : v < -32768 ? -32768 : v, sat8 = v => v > 127 ? 127 : v < -128 ? -128 : v;
    const LUT = new Int16Array(256); for (let i = 0; i < 256; i++) { const x = i < 128 ? i : i - 128, u = x * (128 - x), s = Math.trunc(32767 * 16 * u / (81920 - 4 * u)); LUT[i] = i < 128 ? s : -s; }
    S.LUT = LUT; const osc = ph => LUT[ph >>> 24], inc = fq8 => Math.floor(fq8 * 194783 / 256) >>> 0;
    S.render = id => {
        const n = LEN[id], o = new Int8Array(n), t0 = TUNE[id][0], t1 = TUNE[id][1]; let rs = (0x9E3779B9 + id * 2654435) >>> 0; const noise = () => { rs = (rs ^ (rs << 13)) >>> 0; rs = (rs ^ (rs >>> 17)) >>> 0; rs = (rs ^ (rs << 5)) >>> 0; return ((rs >>> 8) & 0xffff) << 16 >> 16; };
        let ph = 0, ph2 = 0, env = 32767, envf = 32767, px = 0, lp = 0;
        for (let i = 0; i < n; i++) {
            let v = 0;
            switch (id) {
                case 0: { const f = (40 << 8) + Math.trunc((t0 << 7) / 17) * 2 + Math.floor(envf * (110 << 8) / 32768); ph = (ph + inc(f)) >>> 0; v = mul15(osc(ph), env); envf = (envf * 32723) >> 15; env = (env * (32760 - (t1 >> 5))) >> 15; if (i < 40) v += Math.trunc((i < 20 ? 6000 : -6000) * (40 - i) / 40); v = Math.trunc(v * 3 / 2); v = clip16(v); break; }
                case 1: { const f = (52 << 8) + Math.floor(envf * (260 << 8) / 32768); ph = (ph + inc(f)) >>> 0; v = mul15(osc(ph), env) * 2; v = clip16(v); envf = (envf * 32701) >> 15; env = (env * 32747) >> 15; break; }
                case 2: case 11: { const fr = id === 2 ? 185 + (t0 >> 3) : 240 + (t0 >> 3); ph = (ph + inc(fr << 8)) >>> 0; const tone = mul15(osc(ph), envf), nz = mul15(noise(), env); v = ((tone * (id === 2 ? 5 : 3)) >> 3) + ((nz * (id === 2 ? 5 : 7)) >> 3); envf = (envf * 32731) >> 15; env = (env * (id === 2 ? 32744 : 32723)) >> 15; break; }
                case 3: { const nz = noise(), hp = nz - px; px = nz; let g = 0; const ms = Math.trunc(i * 1000 / S.HZ); if (ms < 6 || (ms >= 11 && ms < 17) || (ms >= 22 && ms < 28)) g = 32767; else if (ms >= 28) g = env; if (ms >= 28) env = (env * 32747) >> 15; v = mul15(hp, g); break; }
                case 4: case 5: { const nz = noise(), hp = nz - px; px = nz; v = mul15(hp, env); env = (env * (id === 4 ? 32664 : 32755)) >> 15; break; }
                case 6: { ph = (ph + inc(540 << 8)) >>> 0; ph2 = (ph2 + inc(800 << 8)) >>> 0; const a = ph >>> 31 ? 14000 : -14000, b = ph2 >>> 31 ? 14000 : -14000; v = mul15(a + b, env); env = (env * 32753) >> 15; break; }
                case 7: { ph = (ph + inc(1700 << 8)) >>> 0; ph2 = (ph2 + inc(480 << 8)) >>> 0; v = Math.trunc(Math.floor((osc(ph) + osc(ph2)) * env / 32768) / 2); if (i < 10) v += (i & 1 ? -9000 : 9000); env = (env * 32634) >> 15; break; }
                case 8: { const m = [411, 616, 854, 1115, 1394, 1685]; let a = 0; for (let k = 0; k < 6; k++) { const q = Math.imul(inc(m[k] << 8), i + 1) >>> 0; a += (q >>> 31) ? 3500 : -3500; } v = mul15(a, env); env = (env * 32726) >> 15; break; }
                case 9: { const f = (110 << 8) + Math.floor(envf * (130 << 8) / 32768) + t0 * 12; ph = (ph + inc(f)) >>> 0; v = mul15(osc(ph), env); envf = (envf * 32738) >> 15; env = (env * 32750) >> 15; break; }
                case 10: { ph = (ph + inc((55 << 8) + 32)) >>> 0; const s1 = osc(ph), s2 = osc((ph * 2) >>> 0) >> 2; v = mul15(s1 + s2, env); v = Math.trunc(v * 5 / 4); v = clip16(v); env = (env * (32764 - (t1 >> 5))) >> 15; if (i > n - 400) v = Math.trunc(v * (n - i) / 400); if (i < 30) v = Math.trunc(v * i / 30); break; }
                case 12: {   /* MS-29: PHONK RISER, 0.9 s noise + tone sweep with a squared swell (mirror of synth.h S_RISER) */
                    const f = 110 + Math.trunc(i * 760 / n); ph = (ph + inc(f << 8)) >>> 0;
                    const nz = noise(); lp += ((nz - lp) * (16 + Math.trunc(i * 128 / n))) >> 8;
                    const a = Math.trunc(i * 32767 / n), a2 = (a * a) >> 15;
                    v = (lp * a2) >> 15; v += ((osc(ph) + (osc((ph * 2) >>> 0) >> 2)) * a2) >> 16;
                    if (i > n - 180) v = Math.trunc(v * (n - i) / 180);
                    break; }
            }
            o[i] = sat8(Math.floor(v / 256));
        }
        return o;
    };
    S.fnv = a => { let c = 2166136261; for (let i = 0; i < a.length; i++) c = Math.imul(c ^ (a[i] & 255), 16777619) >>> 0; return c; };
    const SEMI = [256, 271, 287, 304, 322, 341, 362, 383, 406, 430, 456, 483, 512];
    S.rate = semis => { let oct = 0; while (semis >= 12) { semis -= 12; oct++; } while (semis < 0) { semis += 12; oct--; } const hz = (S.HZ * SEMI[semis]) >> 8; return oct >= 0 ? hz << oct : hz >> -oct; };
    let cache = null; S.sounds = () => cache || (cache = S.SOUNDS.map((_, i) => S.render(i)));
    /* ---------------- Crypt Keys voices (mirror of keys_init in engine/sigil/source/main.c: 12 melody presets + 8 bass voices, 128-sample loops) */
    S.VOC_RATE = [6000, 4000, 8000, 3000];
    S.BASSV = ['SUB 808', 'BLACK BASS', 'REVEREND DRONE', 'CASSETTE WOBBLE', 'NORTH SQUARE', 'DISTORTED LOW', 'SERPENT FUNK', 'GRAVEYARD GROWL'];
    S.TAPE_NAMES = ['CLEAN', 'WARM', 'WORN', 'RADIO', 'DEAD'];
    const KH = [[100, 50, 30, 20, 10, 6, 3, 2], [100, 80, 60, 0, 40, 0, 0, 20], [100, 30, 60, 20, 25, 10, 10, 5], [100, 70, 55, 45, 35, 25, 18, 10], [100, 0, 0, 60, 0, 0, 45, 35], [100, 40, 10, 0, 0, 0, 0, 0],
        [80, 100, 50, 30, 15, 0, 10, 0], [0, 0, 0, 0, 0, 0, 0, 0], [100, 100, 0, 50, 0, 30, 0, 0], [100, 15, 40, 5, 12, 0, 3, 0], [100, 60, 0, 25, 0, 10, 0, 0], [60, 100, 70, 90, 50, 40, 30, 20],
        [100, 0, 0, 0, 0, 0, 0, 0], [100, 50, 33, 25, 20, 16, 14, 12], [100, 60, 0, 0, 0, 0, 0, 0], [100, 0, 50, 0, 30, 0, 20, 0], [100, 0, 33, 0, 20, 0, 14, 0], [100, 50, 33, 25, 20, 16, 14, 12], [100, 70, 90, 40, 50, 20, 25, 10], [100, 80, 70, 60, 50, 40, 40, 30]];
    let kwCache = null;
    S.keys = () => {
        if (kwCache) return kwCache;
        const out = []; let rs = 0x51C0FFEE >>> 0;
        const noise = () => { rs ^= rs << 13; rs >>>= 0; rs ^= rs >>> 17; rs ^= rs << 5; rs >>>= 0; return ((rs >>> 8) << 16) >> 16; };
        for (let v = 0; v < 20; v++) {
            let sw = 0, mx = 1; for (let h = 0; h < 8; h++) sw += KH[v][h];
            const tmp = new Int32Array(128); let lp = 0;
            for (let i = 0; i < 128; i++) {
                let a = 0;
                if (sw) { for (let h = 0; h < 8; h++) if (KH[v][h]) a += KH[v][h] * (LUT[((i * (h + 1)) << 25) >>> 24] >> 4); a = Math.trunc(a / sw); }
                else { const n = noise() >> 1; lp += (n - lp) >> 2; a = lp >> 1; }
                if (v === 17 || v === 19) a = a * 3;
                tmp[i] = a; if (a > mx) mx = a; if (-a > mx) mx = -a;
            }
            const o = new Int8Array(128);
            for (let i = 0; i < 128; i++) { const q = Math.trunc(tmp[i] * 110 / mx); o[i] = q > 127 ? 127 : q < -128 ? -128 : q; }
            out.push(o);
        }
        return (kwCache = out);
    };
    S.keyHz = m => { let s = m - 60, oct = 0; while (s >= 12) { s -= 12; oct++; } while (s < 0) { s += 12; oct--; } const hz = (33489 * SEMI[s]) >> 8; return oct >= 0 ? hz << oct : hz >> -oct; };
    S.vocHz = (mode, pitch) => { const r = S.VOC_RATE[(mode | 0) >= 0 && (mode | 0) < 4 ? mode | 0 : 0]; let s = pitch | 0, oct = 0; if (s < -12) s = -12; else if (s > 12) s = 12; while (s >= 12) { s -= 12; oct++; } while (s < 0) { s += 12; oct--; } const hz = (r * SEMI[s]) >> 8; return oct >= 0 ? hz << oct : hz >> -oct; };
    /* cowbell scale lock (gear_scale_ok in engine/sigil/source/gear.h): 1 = C natural minor, 2 = C phrygian */
    const SCALE = { 1: [1, 0, 1, 1, 0, 1, 0, 1, 1, 0, 1, 0], 2: [1, 1, 0, 1, 0, 1, 0, 1, 1, 0, 1, 0] };
    S.scaleOk = (note, mode) => { if (mode !== 1 && mode !== 2) return true; let p = note % 12; if (p < 0) p += 12; return !!SCALE[mode][p]; };
    S.scaleSnap = (note, mode) => { if (mode !== 1 && mode !== 2) return note; for (let n = note; n >= 0; n--) if (S.scaleOk(n, mode)) return n; return 0; };
    /* ---------------- sound bank following the DS engine: clean sounds -> tape colour (wow/flutter, drive, soft clip, low-pass, hiss, bits) -> grit (quantise + 11025 Hz hold) -> 808 short/mid decay copies; dirt send copy from the clean sounds */
    let wav0c = null, wavdc = null; const bankc = new Map();
    const wav0 = () => {
        if (wav0c) return wav0c; const snds = S.sounds(), off = []; let tot = 0;
        for (let i = 0; i < snds.length; i++) { off.push(tot); tot += (snds[i].length + 3) & ~3; }
        const buf = new Int8Array(tot); for (let i = 0; i < snds.length; i++) buf.set(snds[i], off[i]);
        return (wav0c = { buf, off });
    };
    S.dirtBuf = () => {
        if (wavdc) return wavdc; const W = wav0(), d = new Int8Array(W.buf.length);
        for (let k = 0; k < W.buf.length; k++) { let v = W.buf[k] * 2; v = v > 80 ? 80 + Math.trunc((v - 80) / 4) : v < -80 ? -80 + Math.trunc((v + 80) / 4) : v; d[k] = v > 127 ? 127 : v < -128 ? -128 : v; }
        return (wavdc = d);
    };
    const bank = (tape, grit, decay) => {
        const key = (tape | 0) + '|' + (grit | 0) + '|' + (decay | 0); let b = bankc.get(key); if (b) return b;
        const W = wav0(), snds = S.sounds(), base = new Int8Array(W.buf.length), fx = tape | 0;
        const lp = [255, 150, 110, 70, 90], bits = [8, 8, 6, 5, 4], gain = [16, 22, 26, 18, 34], clip = [127, 92, 78, 70, 60], hiss = [0, 1, 2, 3, 4], wob = [0, 4, 10, 6, 26], wobInc = [0, 780000, 1170000, 520000, 1450000];
        for (let i = 0; i < snds.length; i++) {
            const n = snds[i].length & ~3, c = snds[i], o = W.off[i]; let y = 0, ph = 0, rs = (0x7A9E1234 + i * 977) >>> 0;
            const noise = () => { rs ^= rs << 13; rs >>>= 0; rs ^= rs >>> 17; rs ^= rs << 5; rs >>>= 0; return ((rs >>> 8) << 16) >> 16; };
            for (let k = 0; k < n; k++) {
                let pos = k; if (wob[fx]) { ph = (ph + wobInc[fx]) >>> 0; pos += (LUT[ph >>> 24] * wob[fx]) >> 15; if (pos < 0) pos = 0; if (pos >= n) pos = n - 1; }
                let v = (c[pos] * gain[fx]) >> 4;
                if (fx) { const t = clip[fx]; v = v > t ? t + Math.trunc((v - t) / 4) : v < -t ? -t + Math.trunc((v + t) / 4) : v; }
                y += ((v - y) * lp[fx]) >> 8; if (fx) v = y;
                if (fx) v += noise() >> (15 - hiss[fx]);
                if (v > 127) v = 127; if (v < -128) v = -128;
                v &= ~((1 << (8 - bits[fx])) - 1); base[o + k] = v;
            }
        }
        if (grit) { let prev = 0; for (let k = 0; k < base.length; k++) { const v = base[k]; if (!(k & 1)) prev = (grit | 0) === 1 ? v & ~3 : v & ~15; base[k] = prev; } }
        const wb = [], bd = [4000, 9000], bo = W.off[10], full = snds[10].length & ~3;
        for (let d = 0; d < 2; d++) { let n = bd[d]; if (n > full) n = full; const arr = new Int8Array(n); for (let k = 0; k < n; k++) { const env = Math.trunc((n - k) * 32767 / n); arr[k] = (base[bo + k] * env) >> 15; } wb.push(arr); }
        b = { base, off: W.off, wavb: wb }; bankc.set(key, b); return b;
    };
    const keysGrit = (grit) => {
        const kw = S.keys(); if (!grit) return kw;
        return kw.map(row => { const o = Int8Array.from(row); let prev = 0; for (let i = 0; i < o.length; i++) { const v = o[i]; if (!(i & 1)) prev = (grit | 0) === 1 ? v & ~3 : v & ~15; o[i] = prev; } return o; });
    };
    /* ---------------- render a project to a mono 16-bit WAV, following the DS sequencer: 96 PPQ ticks, swing on odd straight steps, triplet grid (12 x 32), roll, 808 decay, hat choke, chain, tape/grit, row FX sends (Tape Dirt + Slapback), screwed speed, melody layer, optional vocal take (PCM) and row mute/solo.
       Options: rate (44100), bars, pattern, decay (0/1/2), roll (bool), cb (0/1/2 cowbell scale lock), mute / solo (bit masks over rows 0-7), take (Int8Array decoded vocal take at VOC_RATE[P.vocal_rate_mode]), vinyl (bool: MS-29 looping vinyl texture bed on channel 15). */
    S.renderWav = (P, o = {}) => {
        const sr = o.rate || 44100, pct = P.screwed_speed === 1 ? 85 : P.screwed_speed === 2 ? 75 : 100, spd = pct / 100;
        const decay = o.decay == null ? 2 : o.decay | 0, cb = o.cb | 0, rollOn = !!o.roll, mute = o.mute | 0, solo = o.solo | 0;
        const grid = P.grid_mode ? 1 : 0, ns = grid ? 12 : 16, tps = grid ? 32 : 24, barTicks = ns * tps;
        const tickSec = (60 / P.bpm / 96) * (100 / pct), totalTicks = (o.bars || (P.songmode && P.chainlen ? P.chainlen : 2)) * barTicks;
        const B = bank(P.tape, P.grit_mode, decay), KW = keysGrit(P.grit_mode), DB = S.dirtBuf(), wavd = DB;
        const voices = [], active = new Array(16).fill(null), echoes = [], hits = { n: 0 };
        const play = (ch, buf, len, hz, vol, tT, endT, loop) => {
            if (vol < 1 || !buf || len <= 0 || hz <= 0) return;
            const v = { ch, startT: tT, endT, buf, len: Math.min(len, buf.length), hz, vol, loop: !!loop };
            const p = active[ch]; if (p && p.endT > tT) p.endT = tT; active[ch] = v; voices.push(v);
        };
        const stopCh = (ch, tT) => { const p = active[ch]; if (p && p.endT > tT) p.endT = tT; active[ch] = null; };
        const sampleEnd = (tT, len, hz) => tT + (len / hz) / tickSec;
        const bassFire = (semis, v, tT) => { const hz = Math.trunc(S.keyHz(semis + S.ROOT_MIDI) * pct / 100), dur = decay === 0 ? 8 : decay === 1 ? 14 : 21; play(7, KW[12 + (P.bassv & 7)], 128, hz, v, tT, tT + dur, true); };
        const echoAdd = (row, vel, semis, ticks) => { if (echoes.length < 32) echoes.push({ row, vel, semis, ticks }); };
        const echoPlay = (e, tT) => {
            if (e.vel < 1) return; let s = P.snd[e.row] | 0; if (s & 0x80) return; if (s >= S.SOUNDS.length) s = 0;
            const hz = Math.trunc(S.rate(P.pitch[e.row] + e.semis) * pct / 100); let buf, len;
            if (e.row === 7 && s === 10 && decay < 2) { buf = B.wavb[decay]; len = buf.length; } else { len = LEN[s] & ~3; buf = B.base.subarray(B.off[s], B.off[s] + len); }
            play(11, buf, len, hz, e.vel, tT, sampleEnd(tT, len, hz), false);
        };
        const melFire = (m, tT) => {
            if (cb) { let hz = Math.trunc(S.rate(m - 60) * pct / 100); if (hz < 200) hz = 200; const len = LEN[6] & ~3; play(9, B.base.subarray(B.off[6], B.off[6] + len), len, hz, 105, tT, sampleEnd(tT, len, hz), false); return; }
            const v = P.melv > 11 ? 0 : P.melv; play(9, KW[v], 128, Math.trunc(S.keyHz(m) * pct / 100), 105, tT, tT + 22, true);
        };
        const fire = (row, vel, semis, tT) => {
            if (vel < 1 || ((mute >> row) & 1) || (solo && !((solo >> row) & 1))) return;
            let s = P.snd[row] | 0;
            const hz = Math.trunc(S.rate(P.pitch[row] + semis) * pct / 100); let v = Math.trunc(vel * P.vol[row] / 127); if (v > 127) v = 127;
            hits.n++;
            if (s & 0x80) {   /* MS-28: recorded death sample as the row sound */
                const k = s & 0x7f, did = k - S.SAMPLE_DEATH; if (did < 0 || did >= 8) return;
                let shz = Math.trunc(S.rate(P.pitch[row] + semis) * 8000 / S.HZ); if (shz < 500) shz = 500; shz = Math.trunc(shz * pct / 100);
                const dbuf = S.death(did); play(row, dbuf, dbuf.length, shz, v, tT, sampleEnd(tT, dbuf.length, shz), false); return;
            }
            if (s >= S.SOUNDS.length) s = 0;
            if (row === 7 && P.bassv < 8) { bassFire(semis, v, tT); return; }
            if (row === 3) stopCh(4, tT);
            let buf, len; const alen = LEN[s] & ~3;
            if (row === 7 && s === 10 && decay < 2) { buf = B.wavb[decay]; len = buf.length; } else { buf = B.base.subarray(B.off[s], B.off[s] + alen); len = alen; }
            play(row, buf, len, hz, v, tT, sampleEnd(tT, len, hz), false);
            const se = P.row_fx_send[row] | 0, d = se >> 4, e = se & 15;
            if (d) { const dv = Math.trunc((v * d + 9) / 18); play(12, wavd.subarray(B.off[s], B.off[s] + alen), alen, hz, dv, tT, sampleEnd(tT, alen, hz), false); }
            if (e) { echoAdd(row, Math.trunc((v * e + 9) / 18), semis, 19); echoAdd(row, Math.trunc((v * e + 18) / 36), semis, 37); }
        };
        const chain = P.chain || [], cpat = o.pattern || 0, mel = P.mel || [];
        let rollLeft = 0, rollTimer = 0, rollGap = grid ? 16 : 12, rollVel = 0, tick = 0, step = 0, chainpos = 0;
        for (let t = 0; t < totalTicks; t++) {
            for (let i = 0; i < echoes.length; ) { if (--echoes[i].ticks === 0) { const e = echoes[i]; echoes[i] = echoes[echoes.length - 1]; echoes.pop(); echoPlay(e, t); } else i++; }
            if (rollLeft > 0 && --rollTimer <= 0) { fire(3, Math.trunc(rollVel * 3 / 4), 0, t); rollLeft--; rollTimer = rollGap; }
            const pp = ((P.songmode && P.chainlen ? chain[chainpos] : cpat) | 0) % 5, sw = (!grid && (step & 1)) ? P.swing : 0;
            if (tick === sw) {
                for (let r = 0; r < 8; r++) { const v = P.pat[pp][r][step]; if (v) fire(r, v, r === 7 ? P.note[pp][step] + (P.bassnote - S.ROOT_MIDI) : 0, t); }
                const m = mel[pp] ? mel[pp][step] : 255; if (m !== 255 && m != null && m < S.MEL) melFire(12 * ((P.meloct == null ? 4 : P.meloct) + 1) + m, t);
                if (rollOn && P.pat[pp][3][step]) { rollLeft = 3; rollGap = grid ? 16 : 12; rollTimer = rollGap; rollVel = P.pat[pp][3][step]; }
            }
            if (++tick >= tps) { tick = 0; if (++step >= ns) { step = 0; if (P.songmode && P.chainlen) { if (++chainpos >= P.chainlen) chainpos = 0; } } }
        }
        const n = Math.ceil(sr * (totalTicks * tickSec + 1.2)), out = new Float32Array(n);
        voices.sort((a, b) => a.startT - b.startT);
        const limT = totalTicks + 2;
        for (const v of voices) {
            const s0 = Math.round(v.startT * tickSec * sr), s1 = Math.min(n, Math.round(Math.min(v.endT, limT) * tickSec * sr));
            const stepS = v.hz / sr, g = (v.vol / 127) * (P.master / 127) * 0.5; let pos = 0;
            for (let idx = s0; idx < s1; idx++) { const i = pos | 0; if (i >= v.len) break; out[idx] += (v.buf[i] / 128) * g; pos += stepS; if (v.loop && pos >= v.len) pos -= v.len; }
        }
        let vocalSeconds = 0;
        if (o.take && o.take.length) {
            const mode = P.vocal_rate_mode < 4 ? P.vocal_rate_mode | 0 : 0, rate = S.VOC_RATE[mode], tn = Math.min(o.take.length, 376832);
            let a = Math.trunc(P.vocal_trim_start * rate / 10) & ~3, e = Math.trunc(P.vocal_trim_end * rate / 10);
            if (P.vocal_trim_end >= 600 || e > tn) e = tn; e &= ~3;
            if (a < e) {
                const p = Int8Array.from(o.take.subarray(a, e)), count = p.length;
                if (P.vocal_flags & 1) p.reverse();
                if (P.grit_mode) { let prev = 0; for (let i = 0; i < count; i++) { const v = p[i]; if (!(i & 1)) prev = P.grit_mode === 1 ? v & ~3 : v & ~15; p[i] = prev; } }
                let hz = S.vocHz(mode, P.vocal_pitch); if (P.screwed_speed === 1) hz = Math.trunc(hz * 85 / 100); else if (P.screwed_speed === 2) hz = Math.trunc(hz * 75 / 100);
                if (count >= 4) { const stepS = hz / sr, g = (120 / 127) * (P.master / 127) * 0.5, lim = Math.ceil(count / stepS) + 1; let pos = 0; for (let k = 0; k < lim && k < n; k++, pos += stepS) out[k] += (p[pos | 0] / 128) * g; vocalSeconds = count / hz; }
            }
        }
        if (o.vinyl) {   /* MS-29: looping vinyl texture bed (DS channel 15 at 22.05 kHz, volume 28) */
            const vb = S.vinyl(), vg = (S.VINYL_VOL / 127) * (P.master / 127) * 0.5, stepV = S.HZ / sr; let vp = 0;
            for (let k = 0; k < n; k++) { out[k] += (vb[vp | 0] / 128) * vg; vp += stepV; if (vp >= vb.length) vp -= vb.length; }
        }
        let peak = 1; for (const v of out) peak = Math.max(peak, Math.abs(v)); const b = new Uint8Array(44 + n * 2), dv = new DataView(b.buffer), w = (p, t) => [...t].forEach((c, i) => b[p + i] = c.charCodeAt(0));
        w(0, 'RIFF'); dv.setUint32(4, 36 + n * 2, true); w(8, 'WAVEfmt '); dv.setUint32(16, 16, true); dv.setUint16(20, 1, true); dv.setUint16(22, 1, true); dv.setUint32(24, sr, true); dv.setUint32(28, sr * 2, true); dv.setUint16(32, 2, true); dv.setUint16(34, 16, true); w(36, 'data'); dv.setUint32(40, n * 2, true);
        for (let i = 0; i < n; i++) dv.setInt16(44 + i * 2, Math.max(-32768, Math.min(32767, Math.round(out[i] / peak * 30000))), true);
        return { wav: b, seconds: n / sr, hits: hits.n, voices: voices.length, vocalSeconds };
    };
    /* ---------------- starter projects: DS-10 demo tempos/chains + M01 grooves */
    const D = () => node ? require('./nrsigil_data.js') : root.NRSigilData;
    S.data = D;
    /* MS-29: the Phonk Producer Toolkit template, byte-identical to phk_build() in engine/northmemphis/source/phonk_house.h.
       132 BPM, F minor (bass root F1 = MIDI 29), kick 4-on-the-floor, clap on 2 and 4, 1/8 hats, open hat at step 14, 808 bass
       F F F C / F G Ab F, cowbell hooks on the melody layer locked to C phrygian (F minor set), riser at step 8 of B/D/E, vinyl bed,
       WARM tape, chain A A B C C D C E = Intro, Drums, Bass, Cowbell Lead, Drop, Variation, Drop, Outro. */
    S.phonkHouse = () => {
        const P = S.blank();
        P.name = 'PHONK HOUSE 132'; P.bpm = 132; P.swing = 0; P.master = 112; P.npat = 5; P.chainlen = 8;
        P.chain = [0, 0, 1, 2, 2, 3, 2, 4].concat(new Array(8).fill(0)); P.songmode = 1; P.bassnote = 29;
        P.snd = [0, 3, 2, 4, 5, 6, 12, 10]; P.vol = [122, 108, 96, 82, 86, 88, 96, 118]; P.pitch.fill(0);
        P.tape = 1; P.bassv = 255; P.kit = 0; P.melv = 0; P.meloct = 4;
        P.vocal_slot = 255; P.vocal_rate_mode = 0; P.vocal_trim_start = 0; P.vocal_trim_end = 600; P.vocal_pitch = 0; P.vocal_flags = 0;
        P.grid_mode = 0; P.grit_mode = 0; P.screwed_speed = 0; P.row_fx_send.fill(0);
        for (let p = 0; p < 4; p++) { P.pat[p][0][0] = 127; P.pat[p][0][4] = 112; P.pat[p][0][8] = 112; P.pat[p][0][12] = 112; P.pat[p][1][4] = 112; P.pat[p][1][12] = 112;
            P.pat[p][3][0] = 86; P.pat[p][3][2] = 62; P.pat[p][3][4] = 86; P.pat[p][3][6] = 62; P.pat[p][3][8] = 86; P.pat[p][3][10] = 62; P.pat[p][3][12] = 86; P.pat[p][4][14] = 88; }
        P.pat[1][2][15] = 52;
        for (let p = 2; p < 4; p++) { P.pat[p][3][3] = 44; P.pat[p][3][11] = 44; P.pat[p][2][7] = 54; P.pat[p][2][15] = 64; }
        P.pat[3][2][13] = 46; P.pat[3][2][14] = 58; P.pat[3][2][15] = 72;
        P.pat[4][0][0] = 127; P.pat[4][0][4] = 108; P.pat[4][0][8] = 112; P.pat[4][0][12] = 108; P.pat[4][1][4] = 90; P.pat[4][1][12] = 90;
        P.pat[4][3][0] = 80; P.pat[4][3][2] = 56; P.pat[4][3][4] = 80; P.pat[4][3][6] = 56; P.pat[4][3][8] = 80; P.pat[4][3][10] = 56; P.pat[4][3][12] = 80; P.pat[4][4][14] = 82;
        P.pat[1][6][8] = 96; P.pat[3][6][8] = 96; P.pat[4][6][8] = 92;
        S.applyBassGroove(P, 1, 0); S.applyBassGroove(P, 2, 0); S.applyBassGroove(P, 3, 1); S.applyBassGroove(P, 4, 0);
        [112, 102, 102, 106].forEach((v, k) => { P.pat[4][7][k * 4] = v; });
        S.applyHook(P, 2, 0); S.applyHook(P, 3, 1); S.applyHook(P, 4, 2);
        return P;
    };
    S.starter = (kind = 'boom-bap') => {
        if (kind === 'phonk-house') return S.phonkHouse();
        const P = S.blank(), K = (a, b) => { for (const s of b) P.pat[a][0][s] = s ? 100 : 127; };
        P.name = kind.toUpperCase().slice(0, 15); P.kit = 0; P.melv = 0; P.meloct = 4;
        const set = (p, r, steps, v) => steps.forEach(s => P.pat[p][r][s] = v), preset = {
            'boom-bap': { bpm: 92, sw: 3, k: [[0, 6, 10], [0, 3, 8, 10, 15]], sn: [4, 12], h: 2, bass: [[0, 0], [7, 7], [10, 3]] }, 'trap': { bpm: 140, sw: 0, k: [[0, 7, 10], [0, 3, 10, 13]], sn: [8], h: 1, bass: [[0, 0], [3, 0], [10, 5]] }, 'house': { bpm: 124, sw: 0, k: [[0, 4, 8, 12], [0, 4, 8, 12]], sn: [4, 12], h: 2, bass: [[2, 0], [6, 0], [10, 3], [14, 0]] }
        }[kind] || null; if (!preset) throw new Error('Unknown starter: ' + kind);
        P.bpm = preset.bpm; P.swing = preset.sw; for (let p = 0; p < 2; p++) { K(p, preset.k[p]); set(p, 1, preset.sn, 118); set(p, 2, preset.sn, 80); for (let s = 0; s < 16; s += preset.h) P.pat[p][3][s] = s % 4 ? 64 : 90; if (kind === 'trap') for (const s of [13, 14, 15]) P.pat[p][3][s] = 50; set(p, 4, [14], 90); for (const [s, n] of preset.bass) { P.pat[p][7][s] = 105; P.note[p][s] = n; }
            for (const [s, n] of [[0, 12], [3, 15], [6, 19], [10, 17], [12, 12]]) P.mel[p][s] = n; }
        const G = D().grooves; for (let p = 2; p < 5; p++) for (let r = 0; r < 7; r++) for (let s = 0; s < 16; s++) P.pat[p][r][s] = G[(p * 7 + 1) % G.length][r][s];
        P.chainlen = 4; P.chain.splice(0, 4, 0, 0, 1, 0); return P;
    };
    /* the DS-10 demos' tempo and section layout, mapped onto the 5 Sigil patterns */
    S.fromKorgDemo = i => { const d = D().ds10_demos.filter(x => x.chain.length)[i % 6], P = S.starter('boom-bap'), uniq = []; for (const c of d.chain) if (!uniq.includes(c)) uniq.push(c);
        P.name = ('DS10 ' + d.name).slice(0, 15); P.bpm = Math.max(40, Math.min(240, d.bpm)); const seq = []; for (const c of d.chain) { const q = uniq.indexOf(c) % 5; if (seq.length === 0 || seq[seq.length - 1] !== q) seq.push(q); } P.chainlen = Math.min(16, seq.length); P.chain = seq.concat(new Array(16).fill(0)).slice(0, 16); P.songmode = 1; return P; };
    S.randomise = (P, p, rnd) => { const R = rnd || Math.random; const g = P.pat[p]; for (const r of g) r.fill(0); P.note[p].fill(0); for (let s = 0; s < 16; s++) { if (s === 0 || (!(s & 3) && R() < .33) || (s & 1 && R() < .14)) g[0][s] = s ? 100 : 127; if (s === 4 || s === 12) g[1][s] = 118; if (!(s & 1)) g[3][s] = 55 + Math.floor(R() * 4) * 14; if (R() < .2) { g[7][s] = 100; P.note[p][s] = [0, 0, 3, 5, 7, 10, 12][Math.floor(R() * 7)]; } } };
    S.summary = P => { let hits = 0, mel = 0; for (let p = 0; p < 5; p++) { for (let r = 0; r < 8; r++) for (let s = 0; s < 16; s++) if (P.pat[p][r][s]) hits++; for (let s = 0; s < 16; s++) if (P.mel[p][s] !== 255) mel++; } return { hits, mel, bars: P.songmode ? P.chainlen : 1, seconds: Math.round((P.songmode ? P.chainlen : 1) * 4 * 60 / P.bpm * 10) / 10 }; };
    /* ---------------- DS ROM data block: a single SGPJ section holding the .msig bytes the engine boots into */
    S.buildDS = P => {
        const b = S.pack(P), hdr = 20 + 12, off = (hdr + 15) & ~15, blk = new Uint8Array((off + b.length + 15) & ~15), v = new DataView(blk.buffer);
        blk.set([...'NRGDATA1'].map(c => c.charCodeAt(0)), 0); v.setUint32(12, blk.length, true); v.setUint32(16, 1, true); blk.set([...'SGPJ'].map(c => c.charCodeAt(0)), 20); v.setUint32(24, off, true); v.setUint32(28, b.length, true); blk.set(b, off);
        return { block: blk, warnings: [] };
    };
    if (node) module.exports = S; else root.NRSigil = S;
})(typeof window !== 'undefined' ? window : globalThis);
