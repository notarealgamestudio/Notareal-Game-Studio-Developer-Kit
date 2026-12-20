/* NOTAREAL kit - MIDI -> 'MUSC' song data for the DS engine.
 * A song is a list of events on a 60 Hz clock: drums (kick, snare, hat, clap) and three melodic voices (bass, lead, pad)
 * that the DS plays with its own wavetable voices. Everything is plain bytes so the editor can show and edit it.
 *
 * MUSC section: u8 count, 3 pad, then per song { u32 off, u32 size } (off relative to the section start);
 * song: u32 events, u32 frames, then events: varint dt (frames since the last event, 7 bits per byte, high bit = more),
 *       byte voice|vel<<3 (voice 0 kick 1 snare 2 hat 3 clap 4 bass 5 lead 6 pad; vel is 0..31), byte note, byte dur/2 (frames). */
(function (root) {
    'use strict';
    const M = {};
    M.VOICES = ['kick', 'snare', 'hat', 'clap', 'bass', 'lead', 'pad'];
    /* parse a standard MIDI file into { notes:[{track, ch, note, vel, t0, t1 (seconds)}], tracks:[{name, ch, drum}] } */
    M.parse = (u8) => {
        const dv = new DataView(u8.buffer, u8.byteOffset, u8.length);
        if (String.fromCharCode(...u8.subarray(0, 4)) !== 'MThd') throw new Error('not a MIDI file');
        const ntr = dv.getUint16(10), div = dv.getUint16(12); if (div & 0x8000) throw new Error('SMPTE timing is not supported');
        let p = 8 + dv.getUint32(4); const tempo = [{ tick: 0, us: 500000 }], tracks = [], raw = [];
        for (let t = 0; t < ntr && p + 8 <= u8.length; t++) {
            if (String.fromCharCode(...u8.subarray(p, p + 4)) !== 'MTrk') break;
            const len = dv.getUint32(p + 4), end = Math.min(u8.length, p + 8 + len); p += 8;
            let tick = 0, run = 0, name = '', prog = {}; const on = {}, notes = [];
            const vl = () => { let v = 0, b; do { b = u8[p++]; v = (v << 7) | (b & 127); } while (b & 128 && p < end); return v; };
            while (p < end) {
                tick += vl(); let st = u8[p]; if (st & 128) { p++; if (st < 0xF0) run = st; } else st = run;
                if (st === 0xFF) { const type = u8[p++], l = vl(); if (type === 3 && !name) name = String.fromCharCode(...u8.subarray(p, p + l)).replace(/[^\x20-\x7e]/g, '').trim(); if (type === 0x51 && l === 3) tempo.push({ tick, us: (u8[p] << 16) | (u8[p + 1] << 8) | u8[p + 2] }); p += l; run = 0; }
                else if (st === 0xF0 || st === 0xF7) { p += vl(); }
                else {
                    const ty = st & 0xF0, ch = st & 15, a = u8[p++], b = (ty === 0xC0 || ty === 0xD0) ? 0 : u8[p++];
                    if (ty === 0xC0) prog[ch] = a;
                    else if (ty === 0x90 && b > 0) { const k = ch + ':' + a; if (on[k] !== undefined) notes.push({ ch, note: a, vel: on[k].vel, t0: on[k].t, t1: tick }); on[k] = { t: tick, vel: b }; }
                    else if (ty === 0x80 || ty === 0x90) { const k = ch + ':' + a; if (on[k] !== undefined) { notes.push({ ch, note: a, vel: on[k].vel, t0: on[k].t, t1: tick }); delete on[k]; } }
                }
            }
            p = end; raw.push({ name, notes, prog });
        }
        tempo.sort((a, b) => a.tick - b.tick);
        const sec = (tick) => { let s = 0, lt = 0, us = 500000; for (const e of tempo) { if (e.tick > tick) break; s += (e.tick - lt) * us / 1e6 / div; lt = e.tick; us = e.us; } return s + (tick - lt) * us / 1e6 / div; };
        const notes = [], tr = [];
        raw.forEach((r, ti) => {
            const chs = [...new Set(r.notes.map(n => n.ch))];
            for (const ch of chs) {
                const ns = r.notes.filter(n => n.ch === ch), drum = ch === 9 || /drum|kit|perc/i.test(r.name);
                const id = tr.length; tr.push({ name: r.name || ('track ' + ti), ch, drum, program: r.prog[ch], count: ns.length });
                for (const n of ns) notes.push({ track: id, ch, note: n.note, vel: n.vel, t0: sec(n.t0), t1: sec(n.t1) });
            }
        });
        return { notes, tracks: tr };
    };
    const DR = { 35: 0, 36: 0, 41: 0, 43: 0, 45: 0, 38: 1, 40: 1, 37: 1, 47: 1, 48: 1, 50: 1, 39: 3, 42: 2, 44: 2, 46: 2, 49: 2, 51: 2, 52: 2, 53: 2, 55: 2, 57: 2, 59: 2 };
    /* decide each melodic track's voice: lowest / 'bass' -> bass, chordy -> pad, otherwise lead */
    M.assign = (mid) => {
        const out = {}, mel = mid.tracks.map((t, i) => ({ t, i })).filter(x => !x.t.drum && x.t.count);
        for (const x of mel) {
            const ns = mid.notes.filter(n => n.track === x.i).sort((a, b) => a.t0 - b.t0);
            x.avg = ns.reduce((s, n) => s + n.note, 0) / ns.length; let ov = 0; for (let k = 1; k < ns.length; k++) if (ns[k].t0 < ns[k - 1].t1 - 0.02) ov++;
            x.poly = ov / ns.length;
        }
        for (const x of mel) out[x.i] = (/bass/i.test(x.t.name) || x.avg < 48) ? 4 : (x.poly > 0.3 ? 6 : 5);
        for (const t of mid.tracks.map((t, i) => i)) if (mid.tracks[t].drum) out[t] = -1;
        return out;
    };
    /* events for one song, trimmed to maxSec and thinned until the encoding fits in budget bytes */
    M.events = (mid, opt) => {
        opt = opt || {}; const maxSec = opt.maxSec || 120, budget = opt.budget || 10000, vmap = M.assign(mid), FPS = 60;
        let drop = { pad: false, hat: false, lead2: false }, ev;
        const build = () => {
            ev = []; const seen = new Set();
            for (const n of mid.notes) {
                if (n.t0 >= maxSec) continue; const frame = Math.round(n.t0 * FPS), vel = Math.max(1, Math.min(31, n.vel >> 2)); let v, note = n.note, dur = Math.max(1, Math.round((Math.min(n.t1, maxSec) - n.t0) * FPS));
                if (mid.tracks[n.track].drum) { v = DR[n.note]; if (v === undefined) continue; if (v === 2 && drop.hat) continue; const key = v + ':' + frame; if (seen.has(key)) continue; seen.add(key); dur = 0; }
                else {
                    v = vmap[n.track]; if (v === undefined || v < 0) continue;
                    /* the DS speaker is silent below ~110 Hz (MIDI 45): fold low notes up by octaves. The bass voice is monophonic, so a second
                     * note on the same frame goes to the pad voices instead of overwriting the first. */
                    if (v === 4) { while (note < 45) note += 12; const k = 'b:' + frame; if (seen.has(k)) v = 6; else seen.add(k); }
                    if (v === 6 && drop.pad) continue; if (v === 5 && drop.lead2 && mid.tracks[n.track].count < 80) continue;
                    if (dur < 8) dur = 8; if (dur > 510) dur = 510;     /* very short notes were clicks, not notes */
                }
                ev.push({ f: frame, v, vel, note, dur });
            }
            ev.sort((a, b) => a.f - b.f || a.v - b.v);
        };
        const size = () => { let s = 8, last = 0; for (const e of ev) { s += (e.f - last) < 128 ? 4 : 5; last = e.f; } return s; };
        build();
        if (size() > budget) { drop.hat = true; build(); }
        if (size() > budget) { drop.pad = true; build(); }
        if (size() > budget) { drop.lead2 = true; build(); }
        let ms = maxSec; while (size() > budget && ms > 20) { ms *= 0.92; opt = Object.assign({}, opt); build(); ev = ev.filter(e => e.f < ms * FPS); }
        return { ev, frames: ev.length ? ev[ev.length - 1].f + (ev[ev.length - 1].dur | 0) + 12 : 0, dropped: Object.keys(drop).filter(k => drop[k]) };
    };
    M.encodeSong = (s) => {
        const out = []; let last = 0;
        for (const e of s.ev) { let dt = e.f - last; last = e.f; if (dt < 128) out.push(dt); else out.push(0x80 | (dt & 127), dt >> 7); out.push(e.v | (e.vel << 3), e.note & 127, Math.min(255, (e.dur + 1) >> 1)); }
        const b = new Uint8Array(8 + out.length), dv = new DataView(b.buffer); dv.setUint32(0, s.ev.length, true); dv.setUint32(4, s.frames, true); b.set(out, 8); return b;
    };
    /* songs: array of Uint8Array (MIDI files); returns the MUSC section payload */
    /* share `total` bytes between songs: short songs keep all they need, the rest is split evenly among the long ones */
    M.fitBudgets = (files, total, maxSec) => {
        const need = files.map(f => M.encodeSong(M.events(M.parse(f), { budget: 1 << 20, maxSec: maxSec || 120 })).length + 8);
        const out = need.map(() => 0); let left = total, open = need.map((_, i) => i);
        while (open.length) { const share = Math.floor(left / open.length), fit = open.filter(i => need[i] <= share);
            if (!fit.length) { open.forEach(i => out[i] = share); break; }
            fit.forEach(i => { out[i] = need[i]; left -= need[i]; }); open = open.filter(i => need[i] > share); }
        return out;
    };
    /* a kit/nrmusic.js song -> MUSC events. The composer's tracks become the DS voices: a drum-kit track's sounds
     * become kick/snare/hat/clap, the bass track the bass voice, the highest other melodic track the lead and the rest
     * the pad voices. Durations and the 60 Hz clock match the MIDI path, so a song plays at the tempo it was written at. */
    M.fromSong = (song, opt) => {
        opt = opt || {}; const maxSec = opt.maxSec || 120, budget = opt.budget || 12000, FPS = 60;
        const MU = (typeof module !== 'undefined' && typeof require === 'function') ? require('./nrmusic.js') : root.NRMusic;
        if (!MU) throw new Error('nrmusic.js is needed to pack a composed song');
        const stepSec = Math.max(0.02, (+song.tempo || 6.3) / 60), steps = song.steps | 0, ch = song.ch || [], inst = song.inst || [];   /* song.tempo is frames per step, as nrmusic.renderSong reads it */
        const nch = Math.min(ch.length, inst.length), fr = s => Math.round(s * FPS);
        const drumVoice = name => /kick|tom lo|808/i.test(name) ? 0 : /snare|tom hi|conga|bongo|timbale/i.test(name) ? 1 : /clap|clave|cowbell|block/i.test(name) ? 3 : 2;
        const tr = [];
        for (let c = 0; c < nch; c++) {
            const id = inst[c], inf = MU.info(id) || {}, ns = ch[c] || [], kit = !!inf.drums || id === 'noise';
            let sum = 0, k = 0; for (let i = 0; i < steps; i++) if (ns[i] > 0 && ns[i] < 128) { sum += ns[i]; k++; }
            tr.push({ id, inf, kit, notes: ns, avg: k ? sum / k : 60, vol: song.vol && song.vol[c] != null ? song.vol[c] : 90 });
        }
        const mel = tr.filter(t => !t.kit), bass = mel.find(t => /bass/i.test(t.inf.group || '')) || mel.slice().sort((a, b) => a.avg - b.avg)[0];
        const lead = mel.filter(t => t !== bass).sort((a, b) => b.avg - a.avg)[0];
        const drop = { pad: false, hat: false }; let ev = [];
        const build = () => {
            ev = []; const seen = new Set(), lastF = maxSec * FPS;
            for (const t of tr) {
                const vel = Math.max(1, Math.min(31, Math.round(t.vol / 4)));
                if (t.kit) {
                    for (let i = 0; i < steps; i++) {
                        const n = t.notes[i]; if (!(n > 0 && n < 128)) continue;
                        const v = t.id === 'noise' ? 2 : drumVoice((t.inf.drums && t.inf.drums[n]) || ''); if (v === 2 && drop.hat) continue;
                        const f = fr(i * stepSec); if (f >= lastF) continue; const key = v + ':' + f; if (seen.has(key)) continue; seen.add(key);
                        ev.push({ f, v, vel, note: 60, dur: 0 });
                    }
                    continue;
                }
                const v = t === bass ? 4 : t === lead ? 5 : 6; if (v === 6 && drop.pad) continue;
                for (let i = 0; i < steps; i++) {
                    const n = t.notes[i]; if (!(n > 0 && n < 128)) continue;
                    let len = 1; while (i + len < steps && t.notes[i + len] === 128) len++;
                    const f = fr(i * stepSec); if (f >= lastF) continue;
                    let note = n; if (v === 4) { while (note < 45) note += 12; const k = 'b:' + f; if (seen.has(k)) continue; seen.add(k); }
                    let dur = Math.max(3, Math.round(len * stepSec * FPS)); if (dur > 510) dur = 510;
                    ev.push({ f, v, vel, note, dur });
                }
            }
            ev.sort((a, b) => a.f - b.f || a.v - b.v);
        };
        const size = () => { let s = 8, last = 0; for (const e of ev) { s += (e.f - last) < 128 ? 4 : 5; last = e.f; } return s; };
        build(); if (size() > budget) { drop.hat = true; build(); } if (size() > budget) { drop.pad = true; build(); }
        for (let k = 0; k < 8 && size() > budget; k++) { ev = ev.filter((e, i) => e.v !== 6 || i % 2 === 0); }
        const frames = ev.length ? ev[ev.length - 1].f + (ev[ev.length - 1].dur | 0) + 12 : 0;
        return { ev, frames, dropped: Object.keys(drop).filter(k => drop[k]) };
    };
    /* shared layout: u8 count, 3 pad, { u32 off, u32 size } per song, then the songs */
    const pack = songs => {
        let off = 4 + songs.length * 8, total = off; for (const s of songs) total += (s.length + 3) & ~3;
        const out = new Uint8Array(total), dv = new DataView(out.buffer); out[0] = songs.length; let o = off;
        songs.forEach((s, i) => { dv.setUint32(4 + i * 8, o, true); dv.setUint32(8 + i * 8, s.length, true); out.set(s, o); o += (s.length + 3) & ~3; });
        return out;
    };
    M.musc = (files, opt) => {
        const per = (opt && opt.perSong) || Math.floor(((opt && opt.total) || 40000) / files.length), songs = files.map((f, i) => M.encodeSong(M.events(M.parse(f), { budget: (opt && opt.budgets && opt.budgets[i]) || per, maxSec: (opt && opt.maxSec) || 120 })));
        return pack(songs);
    };
    /* append MIDI files to an existing MUSC section (the original soundtrack, for example): the old songs are kept
     * byte for byte and the new ones are thinned to fit opt.total bytes. Returns the new section. */
    M.extend = (section, files, opt) => {
        const dv = new DataView(section.buffer, section.byteOffset, section.length), n = section[0], old = [];
        for (let i = 0; i < n; i++) { const o = dv.getUint32(4 + i * 8, true), sz = dv.getUint32(8 + i * 8, true); old.push(section.subarray(o, o + sz)); }
        const budgets = M.fitBudgets(files, (opt && opt.total) || 7000, (opt && opt.maxSec) || 150);
        const add = files.map((f, i) => M.encodeSong(M.events(M.parse(f), { budget: budgets[i], maxSec: (opt && opt.maxSec) || 150 })));
        return pack(old.concat(add));
    };
    /* voices used by one packed song: [kick, snare, hat, clap, bass, lead, pad] event counts */
    M.songVoices = (song) => {
        const d = new DataView(song.buffer, song.byteOffset, song.length), evn = d.getUint32(0, true), use = [0, 0, 0, 0, 0, 0, 0, 0];
        let p = 8; for (let e = 0; e < evn && p < song.length; e++) { let b; do { b = song[p++]; } while (b & 128); const v = song[p++] & 7; p += 2; if (v < 8) use[v]++; }
        return use;
    };
    /* a bare stem is one instrument alone (bass only, drums only...), drums with no melody, or melody with no drums */
    M.isBare = (use) => {
        const drums = use[0] + use[1] + use[2] + use[3], mel = use[4] + use[5] + use[6], kinds = use.slice(0, 7).filter(c => c > 0).length;
        return kinds < 2 || !drums || !mel;
    };
    /* remove bare stems from a MUSC section; returns { section, dropped } with the dropped 0-based song numbers */
    M.stripBare = (section) => {
        const dv = new DataView(section.buffer, section.byteOffset, section.length), n = section[0], keep = [], dropped = [];
        for (let i = 0; i < n; i++) { const o = dv.getUint32(4 + i * 8, true), sz = dv.getUint32(8 + i * 8, true), s = section.subarray(o, o + sz); if (M.isBare(M.songVoices(s))) dropped.push(i); else keep.push(s); }
        return { section: dropped.length ? pack(keep) : section, dropped };
    };
    /* composed songs (kit/nrmusic.js) -> MUSC section, same layout as M.musc */
    M.muscFromSongs = (songs, opt) => {
        const per = (opt && opt.perSong) || Math.floor(((opt && opt.total) || 40000) / Math.max(1, songs.length));
        return pack(songs.map((s, i) => M.encodeSong(M.fromSong(s, { budget: (opt && opt.budgets && opt.budgets[i]) || per, maxSec: (opt && opt.maxSec) || 120 }))));
    };
    if (typeof module !== 'undefined') module.exports = M; else root.NRMidi = M;
})(typeof window !== 'undefined' ? window : globalThis);
