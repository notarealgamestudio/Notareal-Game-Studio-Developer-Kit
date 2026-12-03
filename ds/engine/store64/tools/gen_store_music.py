#!/usr/bin/env python3
"""Generates CONVENIENCE STORE 64's music: instrument WAVs (n64/assets/*.wav, converted to .wav64 by the Makefile), the song event tables
(source/store_songs.h) and PC preview renders (/tmp/store_music/*.wav) so a song can be checked without the console.
Songs (all original):  0 QUICK MART OVERTURE (title: raga + chiptune)   1 COUCH STATIC (bedroom pop, daytime)   2 SHARMA SPICE (raga Yaman, shops/mandir)
                       3 NIGHT SHIFT (lofi + sitar, night)            4 CHROME HOUNDS (chiptune heavy metal, police chase)
Joy: songs are written as Python note lists in the SONGS section; steps are 16th notes. Add a song = add a function + an entry in SONG_DEFS."""
import os, sys, wave, math
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import music_inst as MI
HERE = os.path.dirname(os.path.abspath(__file__)); OUT_ASSETS = os.path.join(HERE, '..', 'n64', 'assets'); OUT_H = os.path.join(HERE, '..', 'source', 'store_songs.h')
NCH = 12
INST = MI.all_instruments(); NAMES = list(INST.keys()); IDX = {n: i for i, n in enumerate(NAMES)}

class Song:
    def __init__(self, name, bpm, steps): self.name, self.bpm, self.steps, self.ev = name, bpm, steps, []
    def n(self, step, inst, note, length=2, vel=100):
        if 0 <= step < self.steps: self.ev.append((int(step), inst, int(note), int(length), int(vel)))
    def chord(self, step, inst, notes, length, vel=90):
        for k in notes: self.n(step, inst, k, length, vel)
def midi(name):
    base = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}; s = base[name[0]]; i = 1
    while i < len(name) and name[i] in '#b': s += 1 if name[i] == '#' else -1; i += 1
    return 12 * (int(name[i:]) + 1) + s

# ------------------------------------------------------------------ SONGS
YAMAN = [0, 2, 4, 6, 7, 9, 11]          # Sa Re Ga Ma# Pa Dha Ni  (D = Sa)
def sc(i, sa=62):                       # scale index -> MIDI note (0 = Sa, -1 = low Ni, 7 = upper Sa)
    return sa + 12 * (i // 7) + YAMAN[i % 7]
def teental(S, base, dense):
    bols = ['tab_dha', 'tab_dhin', 'tab_dhin', 'tab_dha'] * 2 + ['tab_dha', 'tab_tin', 'tab_tin', 'tab_na', 'tab_na', 'tab_dhin', 'tab_dhin', 'tab_dha']
    for b, bol in enumerate(bols):
        S.n(base + 4 * b, bol, 0, 2, 105 if b % 4 == 0 else 85)
        if dense and b % 2 == 1: S.n(base + 4 * b + 2, 'tab_te', 0, 1, 55)
        if dense and b in (7, 15): S.n(base + 4 * b + 3, 'tab_na', 0, 1, 70)
def song_sharma():
    S = Song('SHARMA SPICE', 92, 128)
    S.n(0, 'tanpura', 0, 128, 90)
    teental(S, 0, False); teental(S, 64, True)
    A = [(-1, 4), (1, 4), (2, 8), (1, 4), (0, 12), (None, 4), (4, 4), (3, 4), (2, 4), (1, 4), (2, 8), (0, 8)]        # Ni Re Ga Re Sa ... Pa Ma Ga Re Ga Sa
    B = [(2, 2), (3, 2), (4, 4), (5, 2), (4, 2), (6, 4), (5, 2), (4, 2), (3, 2), (2, 2), (1, 2), (2, 2), (0, 6), (None, 2), (7, 4), (6, 2), (5, 2), (4, 4), (3, 2), (2, 2), (1, 2), (2, 2), (0, 4), (None, 4), (2, 2), (1, 2), (0, 2), (2, 2), (1, 2), (0, 2), (2, 2), (1, 2), (0, 8)]   # fast phrase + tihai
    c = 0
    for deg, ln in A:
        if deg is not None: S.n(c, 'sitar', sc(deg), ln, 100 if ln >= 8 else 88)
        c += ln
    c = 64
    for deg, ln in B:
        if deg is not None:
            S.n(c, 'sitar', sc(deg), ln, 96)
            if ln >= 4 and deg in (4, 6, 7): S.n(c + ln - 2, 'sitar', sc(deg - 1), 2, 70)
        c += ln
    S.chord(64, 'flute', [sc(0) - 12 + 12, sc(4)], 28, 40); S.chord(96, 'flute', [sc(0) + 12 - 12, sc(2)], 28, 38)
    return S
def song_title():
    S = Song('QUICK MART OVERTURE', 84, 128)
    S.n(0, 'tanpura', 0, 128, 80)
    for b in range(0, 128, 8): S.n(b, 'kick_lofi', 0, 2, 95 if b % 16 == 0 else 80); S.n(b + 4, 'snare_lofi', 0, 2, 85)
    for b in range(0, 128, 2): S.n(b, 'hat', 0, 1, 50 if b % 4 else 70)
    for b in range(0, 128, 16): S.n(b, 'bass_sub', 38, 14, 105); S.n(b + 8, 'bass_sub', 45, 6, 90)
    mel = [(0, 4, 2), (4, 4, 3), (8, 8, 4), (16, 4, 3), (20, 4, 2), (24, 8, 1), (32, 2, 0), (34, 2, 1), (36, 4, 2), (40, 4, 4), (44, 4, 3), (48, 8, 2), (56, 4, 1), (60, 4, -1)]
    for st, ln, d in mel: S.n(st, 'sitar', sc(d), ln, 100)
    for st, ln, d in mel: S.n(st + 64, 'chip_square', sc(d + 7), ln, 52); S.n(st + 64, 'sitar', sc(d), ln, 90)
    for b in range(64, 128, 4): S.n(b, 'chip_tri', sc(0 if (b // 16) % 2 == 0 else 4) - 12, 3, 60)
    S.n(0, 'crash', 0, 8, 70); S.n(64, 'crash', 0, 8, 80)
    return S
def song_couch():
    S = Song('COUCH STATIC', 88, 256)
    Am9 = [57, 60, 64, 67, 71]; Fm7 = [53, 57, 60, 64, 67]; Cm7 = [48, 55, 59, 64, 67]; G6 = [55, 59, 62, 64, 69]
    prog = [(Am9, 45), (Fm7, 41), (Cm7, 36), (G6, 43)]
    for bar in range(16):
        ch, root = prog[bar % 4]; base = bar * 16
        sec = bar // 4
        for st, k in zip((0, 3, 6, 8, 11, 14), (0, 2, 1, 3, 4, 2)): S.n(base + st, 'rhodes', ch[k] + (12 if st in (6, 14) else 0), 3, 70 if st else 82)
        S.n(base, 'bass_sub', root, 7, 100); S.n(base + 7, 'bass_sub', root, 3, 80); S.n(base + 10, 'bass_sub', root + (7 if bar % 2 else 0), 5, 85)
        for st in (0, 10): S.n(base + st, 'kick_lofi', 0, 2, 100 if st == 0 else 80)
        if bar % 4 == 3: S.n(base + 6, 'kick_lofi', 0, 2, 60)
        for st in (4, 12): S.n(base + st, 'snare_lofi', 0, 2, 92)
        S.n(base + 15, 'rim', 0, 1, 55)
        for st in range(0, 16, 2): S.n(base + st, 'hat' if st % 4 else 'hat', 0, 1, 62 if st % 4 == 0 else 40)
        if sec >= 1: S.chord(base, 'pad', [ch[0] + 12, ch[2] + 12, ch[3]], 15, 46)
        if sec >= 2:
            for st in (2, 7, 10): S.chord(base + st, 'gtr_clean', [ch[0] + 12, ch[2] + 12, ch[4] + 12 - (12 if ch[4] > 70 else 0)], 3, 62)
        if bar % 8 == 7: S.n(base + 14, 'hat_open', 0, 1, 60)
    lead = {4: [(0, 69, 4), (4, 72, 2), (6, 76, 6), (12, 74, 4)], 5: [(0, 72, 4), (4, 69, 4), (8, 67, 8)], 6: [(0, 69, 2), (2, 72, 2), (4, 76, 4), (8, 79, 4), (12, 76, 4)], 7: [(0, 74, 6), (6, 72, 2), (8, 69, 8)],
            12: [(0, 76, 4), (4, 79, 4), (8, 81, 4), (12, 79, 4)], 13: [(0, 77, 6), (6, 76, 2), (8, 72, 8)], 14: [(0, 72, 2), (2, 76, 2), (4, 79, 6), (10, 76, 2), (12, 74, 4)], 15: [(0, 72, 8), (8, 69, 8)]}
    for bar, notes in lead.items():
        for st, nt, ln in notes: S.n(bar * 16 + st, 'flute', nt, ln, 72)
    return S
def song_night():
    S = Song('NIGHT SHIFT', 72, 256)
    Dm9 = [50, 57, 60, 64, 65]; Bbm7 = [46, 58, 62, 65, 69]; Gm9 = [43, 55, 58, 62, 69]; A7s = [45, 52, 57, 62, 64]
    prog = [(Dm9, 38), (Bbm7, 34), (Gm9, 31), (A7s, 33)]
    S.n(0, 'tanpura', 0, 256, 55)
    for bar in range(16):
        ch, root = prog[bar % 4]; base = bar * 16; sec = bar // 4
        S.n(base, 'bass_sub', root, 14, 105)
        for st, k in zip((0, 4, 8, 10, 12), (1, 2, 3, 2, 4)): S.n(base + st, 'rhodes', ch[k] + 12, 6 if st != 12 else 4, 66 if st else 78)
        S.chord(base, 'pad', [ch[1] + 12, ch[2] + 12, ch[3] + 12], 15, 42)
        for st in (0, 8): S.n(base + st, 'kick_lofi', 0, 2, 92 if st == 0 else 70)
        S.n(base + 12, 'snare_lofi', 0, 2, 75)
        for st in (4, 14): S.n(base + st, 'rim', 0, 1, 45)
        for st in range(0, 16, 4): S.n(base + st, 'hat', 0, 1, 36)
        if sec >= 1 and bar % 2 == 1: S.n(base + 8, 'hat_open', 0, 1, 40)
    D = lambda i: 62 + [0, 1, 3, 5, 7, 8, 10][i % 7] + 12 * (i // 7)          # D phrygian-ish
    mel = {4: [(0, D(4), 6), (6, D(3), 2), (8, D(2), 8)], 5: [(0, D(1), 4), (4, D(0), 12)], 6: [(0, D(2), 4), (4, D(3), 4), (8, D(4), 8)], 7: [(0, D(5), 6), (6, D(4), 2), (8, D(3), 4), (12, D(1), 4)],
           8: [(0, D(7), 8), (8, D(6), 4), (12, D(4), 4)], 9: [(0, D(3), 4), (4, D(4), 4), (8, D(2), 8)], 10: [(0, D(2), 4), (4, D(1), 4), (8, D(0), 8)], 11: [(0, D(1), 6), (6, D(0), 2), (8, D(-1) , 8)],
           12: [(0, D(4), 4), (4, D(5), 4), (8, D(7), 8)], 13: [(0, D(6), 4), (4, D(5), 4), (8, D(4), 8)], 14: [(0, D(3), 4), (4, D(2), 4), (8, D(1), 4), (12, D(2), 4)], 15: [(0, D(0), 14)]}
    for bar, notes in mel.items():
        for st, nt, ln in notes: S.n(bar * 16 + st, 'sitar', nt, ln, 92)
    for bar in (8, 9, 10, 11): S.chord(bar * 16 + 2, 'gtr_clean', [prog[bar % 4][0][2] + 12, prog[bar % 4][0][3] + 12], 4, 52); S.chord(bar * 16 + 10, 'gtr_clean', [prog[bar % 4][0][2] + 12, prog[bar % 4][0][4] + 12], 4, 48)
    return S
def song_chase():
    S = Song('CHROME HOUNDS', 172, 256)
    D2, F2, C3, Eb2, G2, A2, Bb2 = 38, 41, 48, 39, 43, 45, 46
    riff = [D2, D2, D2, F2, D2, D2, C3 - 12, D2]                      # chug pattern roots over a bar (8 eighths) ; semitones for the power chord fifth = +7
    bars = [D2, D2, F2, Eb2, D2, D2, G2, A2, D2, D2, Bb2, C3 - 12, D2, F2, G2, A2]
    for bar in range(16):
        base = bar * 16; root = bars[bar]; sec = bar // 8
        for st in range(16):
            acc = st in (0, 3, 6, 10, 12, 14)
            S.n(base + st, 'gtr_metal', root + (0 if not (st in (6, 14)) else 12 if bar % 4 == 3 else 0), 1, 105 if acc else 78)
            if acc: S.n(base + st, 'gtr_metal', root + 7, 1, 88)
        for st in range(16):
            if sec == 0 and st in (0, 3, 6, 10, 12, 14): S.n(base + st, 'kick_hard', 0, 1, 110)
            elif sec == 1 and st % 2 == 0: S.n(base + st, 'kick_hard', 0, 1, 104 if st % 4 == 0 else 84)
        for st in (4, 12): S.n(base + st, 'snare_hard', 0, 1, 110)
        for st in range(0, 16, 2): S.n(base + st, 'hat', 0, 1, 54)
        if bar % 4 == 0: S.n(base, 'crash', 0, 6, 95)
        S.n(base, 'chip_tri', root + 12, 14 if bar % 2 == 0 else 6, 70); 
        if bar % 2 == 1: S.n(base + 8, 'chip_tri', root + 12 + (7 if bar % 4 == 3 else 0), 8, 70)
    arp = lambda r, th: [r + 24, r + 24 + th, r + 24 + 7, r + 24 + 12]
    for bar in range(8, 16):
        base = bar * 16; root = bars[bar]; th = 3 if bar not in (10, 12) else 4
        for k in range(16): S.n(base + k, 'chip_square', arp(root, th)[k % 4], 1, 40)
    lead = {0: [(0, 74, 4), (4, 77, 4), (8, 81, 6), (14, 79, 2)], 1: [(0, 77, 4), (4, 74, 4), (8, 72, 8)], 2: [(0, 77, 4), (4, 81, 4), (8, 84, 6), (14, 81, 2)], 3: [(0, 79, 4), (4, 77, 4), (8, 74, 8)]}
    for bar in range(4, 8):
        for st, nt, ln in lead[bar - 4]: S.n(bar * 16 + st, 'chip_square', nt + 12 - 12, ln, 62)
    for bar in range(12, 16):
        for st, nt, ln in lead[bar - 12]: S.n(bar * 16 + st, 'chip_square', nt + 12, ln, 66); S.n(bar * 16 + st, 'chip_square', nt, ln, 44)
    return S
SONG_DEFS = [song_title, song_couch, song_sharma, song_night, song_chase]

# ------------------------------------------------------------------ voice allocation + export
def allocate(S):
    """Returns the final event list (step, ch, inst_index, note, vel, len) including explicit OFF events (inst 255) for looped instruments."""
    ev = sorted(S.ev, key=lambda e: (e[0], e[1])); free_at = [0.0] * NCH; spb = 15.0 / S.bpm            # seconds per 16th
    out = []
    for step, inst, note, length, vel in ev:
        d = INST[inst]; looped = d[2]; dur_steps = length if looped else min(length + 0, len(d[0]) / MI.SR / spb)
        if not looped: dur_steps = len(d[0]) / MI.SR / spb                    # decaying samples keep their channel until they end
        t = step * spb
        cands = [c for c in range(NCH) if free_at[c] <= t + 1e-6]
        if cands: c = min(cands, key=lambda c: free_at[c])
        else: c = min(range(NCH), key=lambda c: free_at[c])              # steal the voice that finishes first
        free_at[c] = t + dur_steps * spb if not looped else t + (length + 0.5) * spb
        out.append((step, c, IDX[inst], note, vel, length))
        if looped: out.append((min(S.steps, step + length), c, 255, 0, 0, 0))
    out.sort(key=lambda e: (e[0], 0 if e[2] == 255 else 1))
    return [e for e in out if e[0] < S.steps or e[2] != 255] 

def write_wav(path, x):
    with wave.open(path, 'wb') as w: w.setnchannels(1); w.setsampwidth(2); w.setframerate(MI.SR); w.writeframes((np.clip(x, -1, 1) * 32000).astype('<i2').tobytes())

def render(S, evs, loops=1, out_sr=22050):
    """PC preview with the same rules as the console: pitch ratio = note_hz/root_hz, loop sustain, OFF fades."""
    spb = 15.0 / S.bpm; n = int(S.steps * spb * out_sr * loops) + out_sr * 3; mix = np.zeros(n); active = {}
    def hz(m): return 440.0 * 2 ** ((m - 69) / 12.0)
    for lp in range(loops):
        for step, c, ii, note, vel, ln in evs:
            t0 = int((lp * S.steps + step) * spb * out_sr)
            if ii == 255:
                if c in active: active[c][1] = t0; 
                continue
            name = NAMES[ii]; smp, root, looped, gain, pan = INST[name]; ratio = 1.0 if root <= 1.0 else hz(note) / root
            if c in active and active[c][2] > t0: pass
            active[c] = [name, None, 10 ** 12]
            m = int(len(smp) / ratio * out_sr / MI.SR)
            if looped:
                dur = int(ln * spb * out_sr) + 800; k = np.arange(dur) * ratio * MI.SR / out_sr; x = smp[(k.astype(int)) % len(smp)]; fade = np.minimum(1.0, np.arange(dur) / 400.0); fade[-800:] *= np.linspace(1, 0, 800); x = x * fade
            else:
                k = np.arange(m) * ratio * MI.SR / out_sr; x = np.interp(k, np.arange(len(smp)), smp)
            mix[t0:t0 + len(x)] += x * (vel / 127.0) * gain * 0.5
    return mix[:int(S.steps * spb * out_sr * loops) + out_sr]

def main():
    os.makedirs(OUT_ASSETS, exist_ok=True)
    for n in NAMES: write_wav(os.path.join(OUT_ASSETS, 'mus_%s.wav' % n), INST[n][0])
    os.makedirs('/tmp/store_music', exist_ok=True); songs = [f() for f in SONG_DEFS]; h = ['/* GENERATED by tools/gen_store_music.py - do not edit.  Song events: step (16ths), voice, instrument, note (0 = unpitched), velocity, length. */',
        '#define NINST %d\n#define NSONGS %d\n#define MUS_NCH %d\ntypedef struct { unsigned short step; unsigned char ch, inst, note, vel; unsigned short len; } MEv;\ntypedef struct { const char *file; float root_hz, gain, pan; unsigned char loop; } MInst;' % (len(NAMES), len(songs), NCH)]
    h.append('static const MInst MINST[NINST] = {\n' + ',\n'.join('    { "rom:/mus_%s.wav64", %.3ff, %.2ff, %.2ff, %d }' % (n, INST[n][1], INST[n][3], INST[n][4], 1 if INST[n][2] else 0) for n in NAMES) + '\n};')
    defs = []
    for i, S in enumerate(songs):
        evs = allocate(S); h.append('static const MEv song%d_ev[%d] = {\n' % (i, len(evs)) + ',\n'.join('    { %d, %d, %d, %d, %d, %d }' % (s, c, ii, nt, v, ln) for s, c, ii, nt, v, ln in evs) + '\n};')
        defs.append('    { "%s", song%d_ev, %d, %d, %d }' % (S.name, i, len(evs), S.steps, S.bpm))
        pcm = render(S, evs, 1); pk = np.max(np.abs(pcm)); rms = float(np.sqrt(np.mean(pcm ** 2)))
        wavpath = '/tmp/store_music/%d_%s.wav' % (i, S.name.replace(' ', '_')); w = wave.open(wavpath, 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(22050); w.writeframes((np.clip(pcm, -1, 1) * 30000).astype('<i2').tobytes()); w.close()
        print('%-20s %3d bpm %4d steps %4d events  %5.1fs  peak %.2f rms %.3f' % (S.name, S.bpm, S.steps, len(evs), len(pcm) / 22050.0, pk, rms))
    h.append('typedef struct { const char *name; const MEv *ev; int n, steps, bpm; } SongDef;\nstatic const SongDef SONGS[NSONGS] = {\n' + ',\n'.join(defs) + '\n};')
    h.append('enum { SONG_TITLE, SONG_COUCH, SONG_SHARMA, SONG_NIGHT, SONG_CHASE };')
    open(OUT_H, 'w').write('\n'.join(h) + '\n'); print('wrote', OUT_H, os.path.getsize(OUT_H) // 1024, 'KB;', len(NAMES), 'instrument WAVs in', OUT_ASSETS)
if __name__ == '__main__': main()
