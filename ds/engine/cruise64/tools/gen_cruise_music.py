#!/usr/bin/env python3
"""Generates GET AWAY DRIVERS' music + car sounds: instrument WAVs (filesystem/mus_*.wav), song tables (source/cruise_songs.h), PC previews (/tmp/cruise_music/*.wav).
Songs (all original):  0 OPEN ROAD (coast/plains, bright pop-funk)  1 DUST DEVIL (desert/sahara, sitar + tabla groove)  2 SWITCHBACK (mountain/alps, driving rock)
                       3 NEON DUSK (city/neon, synthwave)  4 GARAGE LOUNGE (menus, lofi)  5 PHOTO FINISH (results jingle)
Re-uses the Store 64 sequencer/allocator (tools/gen_store_music.py) with the cruise instrument bank (tools/cruise_inst.py).  The console plays them through
n64/nr_softmix.h (CPU mixer, no RSP).  Joy: add a song = add a function + an entry in SONG_DEFS; instruments are referenced by NAME."""
import os, sys, wave
import numpy as np
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); sys.path.insert(0, os.path.join(HERE, '..', '..', 'store64', 'tools'))
import cruise_inst as CI
import gen_store_music as G
from gen_store_music import Song, midi
G.INST = CI.all_instruments(); G.NAMES = list(G.INST.keys()); G.IDX = {n: i for i, n in enumerate(G.NAMES)}
INST, NAMES, IDX = G.INST, G.NAMES, G.IDX
OUT_FS = os.path.join(HERE, '..', 'assets'); OUT_H = os.path.join(HERE, '..', 'source', 'cruise_songs.h'); PREV = '/tmp/cruise_music'

def scale(root, kind):
    return {'maj': [0, 2, 4, 5, 7, 9, 11], 'min': [0, 2, 3, 5, 7, 8, 10], 'dom': [0, 1, 4, 5, 7, 8, 10]}[kind]
def deg(root, kind, i):      # scale degree (0 = tonic, negative = below) -> midi
    s = scale(root, kind); return root + 12 * (i // 7) + s[i % 7]
def dance_drums(S, bars, first=0, fill=True, hat_pat=None):
    for b in range(first, bars):
        base = b * 16
        for st in (0, 4, 8, 12): S.n(base + st, 'kick_dance', 0, 1, 112 if st == 0 else 100)
        for st in (4, 12): S.n(base + st, 'clap', 0, 1, 96); S.n(base + st, 'snare_dance', 0, 1, 70)
        for st in range(0, 16, 2): S.n(base + st, 'hat' if st % 4 == 0 else 'hat_open', 0, 1, 52 if st % 4 == 0 else 44)
        for st in (3, 7, 11, 15): S.n(base + st, 'hat', 0, 1, 34)
        if fill and b % 8 == 7: [S.n(base + 12 + k, 'tom', 0, 1, 80 + 6 * k) for k in range(4)]
def song_open():
    S = Song('OPEN ROAD', 126, 256); R = 60                       # C major
    prog = [(0, 4), (4, 4), (5, 4), (3, 4)]                        # I V vi IV as scale degrees (root of each chord)
    for bar in range(16):
        base = bar * 16; d, _ = prog[bar % 4]; root = deg(R, 'maj', d) - 24; triad = [deg(R, 'maj', d + k) for k in (0, 2, 4)]
        for st, o in ((0, 0), (3, 0), (6, 12), (8, 0), (11, 0), (14, 12)): S.n(base + st, 'synth_bass', root + o, 2 if st != 14 else 1, 105 if st == 0 else 88)
        sec = bar // 4
        if bar >= 2:
            for k, st in enumerate(range(0, 16, 2)): S.n(base + st, 'marimba', triad[k % 3] + 12 * (1 + (k // 3) % 2), 2, 66 if k % 4 == 0 else 52)
        if sec >= 1: S.chord(base, 'pad', [t + 12 for t in triad], 15, 40)
        if sec >= 2: [S.chord(base + st, 'brass_stab', [t for t in triad], 2, 60) for st in (2, 6, 10)]
    dance_drums(S, 16, 1)
    mel = {4: [(0, 9, 4), (4, 7, 2), (6, 9, 2), (8, 11, 8)], 5: [(0, 11, 4), (4, 9, 4), (8, 7, 8)], 6: [(0, 9, 4), (4, 7, 2), (6, 4, 2), (8, 7, 4), (12, 9, 4)], 7: [(0, 7, 6), (6, 5, 2), (8, 4, 8)],
           8: [(0, 11, 4), (4, 12, 4), (8, 14, 8)], 9: [(0, 14, 4), (4, 11, 4), (8, 9, 8)], 10: [(0, 12, 4), (4, 11, 2), (6, 9, 2), (8, 11, 4), (12, 12, 4)], 11: [(0, 14, 6), (6, 12, 2), (8, 11, 8)],
           12: [(0, 14, 4), (4, 16, 4), (8, 18, 4), (12, 16, 4)], 13: [(0, 14, 4), (4, 12, 4), (8, 11, 8)], 14: [(0, 12, 4), (4, 11, 4), (8, 9, 4), (12, 11, 4)], 15: [(0, 7, 12), (12, 9, 2), (14, 11, 2)]}
    for bar, notes in mel.items():
        for st, d, ln in notes: S.n(bar * 16 + st, 'steel_drum', deg(R, 'maj', d), ln, 84)
    S.n(0, 'crash', 0, 6, 70); S.n(128, 'crash', 0, 6, 70)
    return S
def song_dust():
    S = Song('DUST DEVIL', 112, 256); R = 57                      # A phrygian-dominant
    S.n(0, 'tanpura', 0, 256, 70)
    bass = [0, 0, 1, 0, 0, 0, 4, 3]                                # degrees per bar group
    for bar in range(16):
        base = bar * 16; d = bass[bar % 8]; root = deg(R - 12, 'dom', d)
        for st, o, ln in ((0, 0, 3), (4, 0, 2), (6, 7, 2), (8, 0, 3), (12, 12, 2), (14, 7, 2)): S.n(base + st, 'synth_bass', root + o, ln, 100 if st == 0 else 82)
        for b4 in range(4):
            S.n(base + b4 * 4, 'tab_dha' if b4 in (0, 2) else 'tab_dhin', 0, 2, 100 if b4 == 0 else 84); S.n(base + b4 * 4 + 2, 'tab_te' if b4 != 3 else 'tab_na', 0, 1, 58)
            if bar >= 4: S.n(base + b4 * 4 + 3, 'tab_tin', 0, 1, 52)
        if bar >= 4:
            for st in (0, 8): S.n(base + st, 'kick_hard', 0, 1, 70)
            for st in (4, 12): S.n(base + st, 'rim', 0, 1, 60)
            for st in range(0, 16, 2): S.n(base + st, 'hat', 0, 1, 40)
    riff = [(0, 0, 3), (3, 1, 1), (4, 2, 4), (8, 4, 2), (10, 2, 2), (12, 1, 2), (14, 0, 2)]
    for bar in range(2, 16):
        if bar % 8 in (0, 1): continue
        for st, d, ln in riff:
            n = deg(R, 'dom', d + (7 if bar >= 8 and (bar % 4 == 3) else 0))
            S.n(bar * 16 + st, 'sitar', n, ln, 96)
            if bar >= 10: S.n(bar * 16 + st, 'chip_square', n + 12, ln, 34)
    for bar in (8, 9): S.chord(bar * 16, 'pad', [deg(R, 'dom', 0), deg(R, 'dom', 2), deg(R, 'dom', 4)], 30, 38)
    S.n(0, 'crash', 0, 6, 60)
    return S
def song_switch():
    S = Song('SWITCHBACK', 142, 256); E = 40                       # E minor
    roots = [0, 0, 5, 6, 0, 0, 5, 4, 0, 0, 5, 6, 0, 5, 6, 4]      # i i VI VII ...  (degrees of E minor)
    for bar in range(16):
        base = bar * 16; d = roots[bar]; r = deg(E, 'min', d); sec = bar // 8
        for st in range(16):
            acc = st in (0, 3, 6, 10, 12, 14)
            S.n(base + st, 'gtr_metal', r + 12, 1, 100 if acc else 70)
            if acc: S.n(base + st, 'gtr_metal', r + 19, 1, 82)
        for st in range(16):
            if st % 4 == 0 or (sec == 1 and st in (6, 14)): S.n(base + st, 'kick_hard', 0, 1, 108)
        for st in (4, 12): S.n(base + st, 'snare_hard', 0, 1, 108)
        for st in range(0, 16, 2): S.n(base + st, 'hat', 0, 1, 56)
        for st, o in ((0, 0), (3, 0), (6, 0), (8, 0), (10, 7), (12, 0), (14, 12)): S.n(base + st, 'synth_bass', r - 12 + 12 * 0 + o, 1, 96)
        if bar % 4 == 0: S.n(base, 'crash', 0, 6, 90)
    lead = {0: [(0, 11, 4), (4, 9, 2), (6, 7, 2), (8, 9, 8)], 1: [(0, 7, 4), (4, 9, 4), (8, 11, 8)], 2: [(0, 14, 4), (4, 12, 4), (8, 11, 4), (12, 9, 4)], 3: [(0, 11, 12), (12, 12, 2), (14, 14, 2)]}
    for bar in range(4, 8):
        for st, d, ln in lead[bar - 4]: S.n(bar * 16 + st, 'saw_lead', deg(E + 12, 'min', d - 7), ln, 78)
    for bar in range(12, 16):
        for st, d, ln in lead[bar - 12]: S.n(bar * 16 + st, 'saw_lead', deg(E + 24, 'min', d - 7), ln, 80); S.n(bar * 16 + st, 'saw_lead', deg(E + 12, 'min', d - 7), ln, 55)
    for bar in range(8, 12):
        for k in range(16): S.n(bar * 16 + k, 'chip_square', deg(E + 24, 'min', roots[bar] + [0, 2, 4, 7][k % 4]), 1, 34)
    return S
def song_neon():
    S = Song('NEON DUSK', 108, 256); F = 53                       # F minor  i VI III VII
    prog = [0, 5, 2, 6]
    for bar in range(16):
        base = bar * 16; d = prog[bar % 4]; r = deg(F, 'min', d); tri = [deg(F, 'min', d + k) for k in (0, 2, 4)]; sec = bar // 4
        for st in range(0, 16, 2): S.n(base + st, 'synth_bass', r - 24 + (12 if st % 8 == 6 else 0), 1, 100 if st % 8 == 0 else 84)
        S.chord(base, 'pad', [t for t in tri], 15, 46)
        if bar >= 2:
            for k in range(8): S.n(base + k * 2, 'chip_square', tri[k % 3] + 12 * (1 + (k // 3)), 1, 38)
        for st in (0, 4, 8, 12): S.n(base + st, 'kick_dance', 0, 1, 100)
        for st in (4, 12): S.n(base + st, 'snare_dance', 0, 1, 100); S.n(base + st, 'clap', 0, 1, 70)
        for st in range(0, 16, 2): S.n(base + st, 'hat', 0, 1, 46)
        if sec >= 1: S.n(base + 14, 'hat_open', 0, 1, 56)
    lead = {4: [(0, 11, 6), (6, 10, 2), (8, 9, 8)], 5: [(0, 7, 6), (6, 9, 2), (8, 10, 8)], 6: [(0, 11, 4), (4, 12, 4), (8, 14, 8)], 7: [(0, 13, 6), (6, 12, 2), (8, 11, 8)],
            12: [(0, 14, 6), (6, 13, 2), (8, 11, 8)], 13: [(0, 12, 6), (6, 11, 2), (8, 9, 8)], 14: [(0, 11, 4), (4, 12, 4), (8, 14, 4), (12, 16, 4)], 15: [(0, 15, 12)]}
    for bar, notes in lead.items():
        for st, d, ln in notes: S.n(bar * 16 + st, 'saw_lead', deg(F, 'min', d - 7), ln, 76)
    S.n(0, 'crash', 0, 8, 60)
    return S
def song_lounge():
    S = Song('GARAGE LOUNGE', 84, 256); C = 57
    prog = [([57, 60, 64, 67], 45), ([53, 57, 60, 64], 41), ([48, 55, 59, 64], 36), ([55, 59, 62, 65], 43)]
    for bar in range(16):
        base = bar * 16; ch, root = prog[bar % 4]
        for st, k in zip((0, 3, 6, 8, 11, 14), (0, 2, 1, 3, 2, 1)): S.n(base + st, 'rhodes', ch[k] + 12, 3, 66 if st else 78)
        S.n(base, 'bass_sub', root, 7, 100); S.n(base + 10, 'bass_sub', root, 5, 84)
        for st in (0, 10): S.n(base + st, 'kick_lofi', 0, 2, 96)
        for st in (4, 12): S.n(base + st, 'snare_lofi', 0, 2, 88)
        for st in range(0, 16, 2): S.n(base + st, 'hat', 0, 1, 56 if st % 4 == 0 else 38)
        if bar >= 4: S.chord(base, 'pad', [ch[0] + 12, ch[2] + 12], 15, 40)
    mel = {8: [(0, 76, 4), (4, 72, 4), (8, 69, 8)], 9: [(0, 72, 6), (6, 74, 2), (8, 72, 8)], 10: [(0, 71, 4), (4, 67, 4), (8, 64, 8)], 11: [(0, 67, 6), (6, 71, 2), (8, 69, 8)],
           12: [(0, 79, 4), (4, 76, 4), (8, 74, 8)], 13: [(0, 77, 6), (6, 76, 2), (8, 72, 8)], 14: [(0, 74, 4), (4, 72, 4), (8, 71, 4), (12, 67, 4)], 15: [(0, 69, 14)]}
    for bar, ns in mel.items():
        for st, n, ln in ns: S.n(bar * 16 + st, 'flute', n, ln, 70)
    return S
def song_finish():
    S = Song('PHOTO FINISH', 120, 64); R = 60
    for k, (st, d, ln) in enumerate(((0, 0, 2), (2, 2, 2), (4, 4, 2), (6, 7, 2), (8, 9, 4), (12, 7, 4), (16, 9, 2), (18, 11, 2), (20, 14, 8), (28, 12, 4), (32, 11, 4), (36, 9, 4), (40, 7, 12))):
        S.n(st, 'steel_drum', deg(R + 12, 'maj', d), ln, 90)
    for bar in range(4):
        r = deg(R - 12, 'maj', (0, 3, 4, 0)[bar]); S.n(bar * 16, 'synth_bass', r, 3, 100); S.n(bar * 16 + 8, 'synth_bass', r, 3, 90)
        for st in (0, 4, 8, 12): S.n(bar * 16 + st, 'kick_dance', 0, 1, 100)
        for st in (4, 12): S.n(bar * 16 + st, 'clap', 0, 1, 90)
        S.chord(bar * 16, 'brass_stab', [deg(R, 'maj', (0, 3, 4, 0)[bar] + k) for k in (0, 2, 4)], 3, 70)
    S.n(0, 'crash', 0, 6, 80); S.n(48, 'crash', 0, 6, 80)
    return S
SONG_DEFS = [song_open, song_dust, song_switch, song_neon, song_lounge, song_finish]
ENUM = ['SONG_OPEN', 'SONG_DUST', 'SONG_SWITCH', 'SONG_NEON', 'SONG_LOUNGE', 'SONG_FINISH']

def main():
    os.makedirs(OUT_FS, exist_ok=True); os.makedirs(PREV, exist_ok=True)
    for n in NAMES: G.write_wav(os.path.join(OUT_FS, 'mus_%s.wav' % n), INST[n][0])
    songs = [f() for f in SONG_DEFS]
    h = ['/* GENERATED by tools/gen_cruise_music.py - do not edit.  Song events: step (16ths), voice, instrument, note (0 = unpitched), velocity, length. */',
         '#define NINST %d\n#define NSONGS %d\n#define MUS_NCH %d\ntypedef struct { unsigned short step; unsigned char ch, inst, note, vel; unsigned short len; } MEv;\ntypedef struct { const char *file; float root_hz, gain, pan; unsigned char loop; } MInst;' % (len(NAMES), len(songs), G.NCH)]
    h.append('enum {\n' + ',\n'.join('    INS_%s = %d' % (n, i) for i, n in enumerate(NAMES)) + '\n};')
    h.append('static const MInst MINST[NINST] = {\n' + ',\n'.join('    { "rom:/mus_%s.wav", %.3ff, %.2ff, %.2ff, %d }' % (n, INST[n][1], INST[n][3], INST[n][4], 1 if INST[n][2] else 0) for n in NAMES) + '\n};')
    defs = []
    for i, S in enumerate(songs):
        evs = G.allocate(S); h.append('static const MEv song%d_ev[%d] = {\n' % (i, len(evs)) + ',\n'.join('    { %d, %d, %d, %d, %d, %d }' % e for e in evs) + '\n};')
        defs.append('    { "%s", song%d_ev, %d, %d, %d }' % (S.name, i, len(evs), S.steps, S.bpm))
        pcm = G.render(S, evs, 1); pk = float(np.max(np.abs(pcm))); rms = float(np.sqrt(np.mean(pcm ** 2)))
        G.write_wav(os.path.join(PREV, '%d_%s.wav' % (i, S.name.replace(' ', '_'))), pcm / max(pk, 1e-6))
        print('%-14s %3d bpm %4d steps %4d events %5.1fs  peak %.2f rms %.3f' % (S.name, S.bpm, S.steps, len(evs), len(pcm) / 22050.0, pk, rms))
    h.append('typedef struct { const char *name; const MEv *ev; int n, steps, bpm; } SongDef;\nstatic const SongDef SONGS[NSONGS] = {\n' + ',\n'.join(defs) + '\n};')
    h.append('enum { ' + ', '.join(ENUM) + ' };')
    open(OUT_H, 'w').write('\n'.join(h) + '\n'); print('wrote', OUT_H, os.path.getsize(OUT_H) // 1024, 'KB;', len(NAMES), 'WAVs in', OUT_FS)
if __name__ == '__main__': main()
