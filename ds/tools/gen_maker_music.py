#!/usr/bin/env python3
"""Somari Maker music: six original chiptune songs (three platformer-bounce songs, three fast hedgehog-speed songs).
One source of truth: the songs below are written as note text (name:length in 16th steps, r = rest) and compiled into
  engine/maker2d/source/mk_songs.h   (what the DS plays: 3 PSG voices per song, 8 bars each, looping)
  library/somari_maker/music/*.mid   (standard MIDI files, format 1: lead / harmony / bass tracks)
The songs are original compositions written in those two styles; they do not quote any existing tune.
usage: python3 tools/gen_maker_music.py          (then rebuild the ROM: cd engine/maker2d && make -B)"""
import os, struct, sys
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
PC = {'c': 0, 'd': 2, 'e': 4, 'f': 5, 'g': 7, 'a': 9, 'b': 11}

def note(tok):
    name, d = tok.split(':'); d = int(d)
    if name == 'r': return (0, d)
    n = name[0]; rest = name[1:]; acc = 0
    while rest and rest[0] in '#b': acc += 1 if rest[0] == '#' else -1; rest = rest[1:]
    return (12 * (int(rest) + 1) + PC[n] + acc, d)

def line(bars):
    ev = []
    for i, b in enumerate(bars):
        e = [note(t) for t in b.split()]
        assert sum(d for _, d in e) == 16, 'bar %d is %d steps: %s' % (i + 1, sum(d for _, d in e), b)
        ev += e
    return ev

ROOTS = {'C': 48, 'D': 50, 'E': 52, 'F': 53, 'G': 55, 'A': 57, 'B': 59, 'Bb': 58}
def chord(name, shift=0):
    q = 'm' if name.endswith('m') else 'M'; r = ROOTS[name.rstrip('m')] + shift
    third = 3 if q == 'm' else 4
    if name == 'B' and False: pass
    return r, [r + 12, r + 12 + third, r + 19]

def bass_half(style, r):
    f = {
        'oompah': [(r, 2), (0, 2), (r + 7, 2), (0, 2)],
        'octave': [(r, 1), (r + 12, 1)] * 4,
        'walk':   [(r, 2), (0, 2), (r + 12, 1), (0, 1), (r, 2)],
        'funk':   [(r, 2), (r, 1), (0, 1), (r, 1), (0, 1), (r + 12, 1), (0, 1)],
        'pedal':  [(r, 1), (0, 1), (r, 1), (0, 1), (r, 1), (0, 1), (r + 7, 1), (r + 5, 1)],
        'gallop': [(r, 1), (r, 1), (r, 2), (r, 1), (r, 1), (r, 2)],
    }[style]
    assert sum(d for _, d in f) == 8, style
    return f

def arp_half(style, t):
    f = {
        'up':    [(t[0], 1), (t[1], 1), (t[2], 1), (t[1], 1)] * 2,
        'stab':  [(0, 3), (t[1], 1), (0, 3), (t[2], 1)],
        'pulse': [(t[0], 1), (0, 1), (t[0], 1), (0, 1), (t[1], 1), (0, 1), (t[2], 1), (0, 1)],
    }[style]
    assert sum(d for _, d in f) == 8, style
    return f

def build(sp):
    lead = line(sp['lead']); bass = []; harm = []
    for c in sp['chords']:
        r, t = chord(c, sp.get('shift', 0)); bass += bass_half(sp['bass'], r); harm += arp_half(sp['arp'], t)
    return [lead, harm, bass]

SONGS = [
    dict(name='GRASS BOUNCE', style='platformer bounce', frames=6, duty=2, shift=0, bass='oompah', arp='up',
         lead=['c5:2 r:1 c5:1 e5:2 g5:2 e5:2 c5:2 a4:2 c5:2', 'd5:2 r:1 d5:1 f5:2 a5:2 f5:2 d5:2 b4:2 d5:2', 'e5:2 r:1 e5:1 g5:2 c6:2 g5:2 e5:2 c5:2 e5:2', 'd5:4 b4:2 g4:2 c5:4 r:2 g4:2',
               'f5:2 r:1 f5:1 a5:2 c6:2 a5:2 f5:2 c5:2 f5:2', 'g5:2 r:1 g5:1 b5:2 d6:2 b5:2 g5:2 d5:2 g5:2', 'c6:4 g5:2 e5:2 a5:4 f5:2 d5:2', 'e5:2 d5:2 c5:2 d5:2 e5:4 g5:4'],
         chords='C C Dm Dm C C G C F F G G C Dm C G'.split()),
    dict(name='CAVE STROLL', style='platformer underground', frames=7, duty=1, shift=0, bass='walk', arp='stab',
         lead=['d4:1 r:1 f4:1 r:1 a4:2 g4:1 r:1 f4:1 r:1 e4:2 r:4', 'd4:1 r:1 f4:1 r:1 a4:2 g4:1 r:1 f4:1 r:1 e4:2 r:4', 'g4:1 r:1 bb4:1 r:1 d5:2 c5:1 r:1 bb4:1 r:1 a4:2 r:4', 'g4:1 r:1 bb4:1 r:1 d5:2 c5:1 r:1 bb4:1 r:1 a4:2 r:4',
               'd4:1 r:1 f4:1 r:1 a4:2 g4:1 r:1 f4:1 r:1 e4:2 r:4', 'd4:1 r:1 f4:1 r:1 a4:2 g4:1 r:1 f4:1 r:1 e4:2 r:4', 'c5:1 r:1 a4:1 r:1 f4:2 e4:2 d4:2 r:6', 'a3:2 d4:2 f4:2 a4:2 d5:4 r:4'],
         chords='Dm Dm Dm Dm Gm Gm Gm Gm Dm Dm Dm Dm Dm Dm Dm A'.replace('Gm', 'Gm').split()),
    dict(name='STAR HOP', style='platformer hopping', frames=5, duty=2, shift=0, bass='octave', arp='up',
         lead=['f5:1 f5:1 r:1 f5:1 r:1 c5:1 a4:2 c5:1 c5:1 r:1 c5:1 r:1 a4:1 f4:2', 'g5:1 g5:1 r:1 g5:1 r:1 d5:1 bb4:2 d5:1 d5:1 r:1 d5:1 r:1 bb4:1 g4:2',
               'a5:1 a5:1 r:1 a5:1 r:1 e5:1 c5:2 c6:1 r:1 a5:1 r:1 f5:1 r:1 c5:2', 'bb5:2 a5:2 g5:2 f5:2 e5:2 g5:2 c6:4',
               'f5:1 f5:1 r:1 f5:1 r:1 c5:1 a4:2 c5:1 c5:1 r:1 c5:1 r:1 a4:1 f4:2', 'g5:1 g5:1 r:1 g5:1 r:1 d5:1 bb4:2 d5:1 d5:1 r:1 d5:1 r:1 bb4:1 g4:2',
               'a5:2 g5:2 f5:2 e5:2 d5:2 e5:2 f5:2 g5:2', 'a5:4 c6:4 f6:6 r:2'],
         chords='F F Gm Gm Am Am Bb C F F Gm Gm Am Dm F F'.split()),
    dict(name='HILL SPRINT', style='speed bright', frames=5, duty=3, shift=0, bass='funk', arp='pulse',
         lead=['d5:2 r:1 e5:1 f#5:2 a5:2 r:1 a5:1 f#5:2 e5:2 d5:2', 'e5:2 r:1 f#5:1 g5:2 b5:2 r:1 b5:1 g5:2 f#5:2 e5:2', 'f#5:1 f#5:1 a5:2 d6:4 c#6:2 b5:2 a5:2 f#5:2', 'e5:3 r:1 b4:2 e5:2 d5:4 r:2 a4:2',
               'a5:1 g5:1 f#5:1 e5:1 d5:2 e5:2 f#5:1 e5:1 d5:1 b4:1 a4:4', 'b5:2 r:1 a5:1 g5:2 f#5:2 e5:2 g5:2 b5:2 e6:2', 'd6:2 r:1 b5:1 a5:2 f#5:2 g5:2 a5:2 b5:2 c#6:2', 'd6:4 a5:2 f#5:2 d5:6 r:2'],
         chords='D D Em Em D A Em D D Bm G Em D A D D'.split()),
    dict(name='NIGHT FUNK', style='speed dark funk', frames=6, duty=4, shift=-12, bass='pedal', arp='pulse',
         lead=['e5:2 r:2 g5:1 r:1 e5:2 b4:2 r:2 d5:2 e5:2', 'g5:2 r:1 a5:1 b5:2 r:2 a5:2 g5:2 e5:4', 'c6:2 r:2 b5:1 r:1 g5:2 a5:2 r:2 e5:2 g5:2', 'f#5:2 e5:2 d#5:2 e5:2 b4:6 r:2',
               'e5:1 g5:1 b5:2 e6:2 b5:2 a5:1 g5:1 e5:2 d5:2 b4:2', 'c6:1 b5:1 a5:2 g5:2 e5:2 g5:2 a5:2 b5:4', 'e6:2 d6:2 b5:2 g5:2 a5:2 b5:2 c6:2 d6:2', 'e6:4 b5:4 e5:6 r:2'],
         chords='Em Em Em Am Am Em B Em Em Am Am Em Em C B Em'.split()),
    dict(name='BOSS CHASE', style='speed chase', frames=4, duty=3, shift=0, bass='gallop', arp='pulse',
         lead=['a5:2 a5:2 r:2 c6:2 b5:2 a5:2 g5:2 e5:2', 'f5:2 f5:2 r:2 a5:2 g5:2 f5:2 e5:2 c5:2', 'd5:2 d5:2 r:2 f5:2 e5:2 d5:2 c5:2 b4:2', 'e5:4 e6:4 d6:2 c6:2 b5:2 g#5:2',
               'a5:1 c6:1 e6:2 c6:2 a5:2 e5:2 a5:2 c6:2 a5:2', 'f5:1 a5:1 c6:2 f6:2 c6:2 d5:1 f5:1 a5:2 d6:2 a5:2', 'g5:1 b5:1 d6:2 g6:2 d6:2 e5:1 g#5:1 b5:2 e6:2 b5:2', 'a5:2 c6:2 e6:2 a5:2 e6:6 r:2'],
         chords='Am Am F F Dm Dm E E Am Am F Dm G E Am Am'.split()),
]
# NOTE: shift for NIGHT FUNK drops the chord roots one octave (E minor sits low); every song is 8 bars = 128 sixteenth steps.

def vlq(n):
    out = [n & 0x7f]
    n >>= 7
    while n: out.append((n & 0x7f) | 0x80); n >>= 7
    return bytes(reversed(out))

def midi_file(sp, tracks):
    bpm = 900 // sp['frames']; ppq = 480; step = ppq // 4
    def trk(events, prog, ch, name):
        d = b'\x00\xff\x03' + bytes([len(name)]) + name.encode() + b'\x00' + bytes([0xc0 | ch, prog])
        t = 0; pend = []
        for m, dur in events:
            if m: pend.append((t, 0x90 | ch, m, 96)); pend.append((t + dur * step - 6, 0x80 | ch, m, 0))
            t += dur * step
        last = 0
        for tm, st, a, b in sorted(pend, key=lambda x: (x[0], x[1] & 0xf0 == 0x90)):
            d += vlq(tm - last) + bytes([st, a, b]); last = tm
        d += vlq(t - last) + b'\xff\x2f\x00'; return b'MTrk' + struct.pack('>I', len(d)) + d
    meta = b'\x00\xff\x03' + bytes([len(sp['name'])]) + sp['name'].encode() + b'\x00\xff\x51\x03' + (60000000 // bpm).to_bytes(3, 'big') + b'\x00\xff\x58\x04\x04\x02\x18\x08' + b'\x00\xff\x2f\x00'
    out = b'MThd' + struct.pack('>IHHH', 6, 1, 4, ppq) + b'MTrk' + struct.pack('>I', len(meta)) + meta
    for ev, prog, ch, nm in zip(tracks, (80, 81, 38), (0, 1, 2), ('lead', 'harmony', 'bass')): out += trk(ev, prog, ch, nm)
    return out

def compile_all():
    h = ['// generated by tools/gen_maker_music.py - six original chiptune songs, 3 voices each: (midi note or 0 = rest, length in 16th steps) pairs, 8 bars looping', '#pragma once']
    names = []
    for i, sp in enumerate(SONGS):
        tr = build(sp)
        for ev in tr: assert sum(d for _, d in ev) == 128, (sp['name'], sum(d for _, d in ev))
        for v, ev in enumerate(tr): h.append('static const u8 SG%d_%d[] = { %s };' % (i, v, ','.join('%d,%d' % e for e in ev)))
        names.append(sp['name'])
        d = os.path.join(ROOT, 'library/somari_maker/music'); os.makedirs(d, exist_ok=True)
        open(os.path.join(d, '%d_%s.mid' % (i + 1, sp['name'].lower().replace(' ', '_'))), 'wb').write(midi_file(sp, tr))
    h.append('#define NSONG %d' % len(SONGS))
    h.append('static const u8 *const SONG_EV[NSONG][3] = { %s };' % ', '.join('{ SG%d_0, SG%d_1, SG%d_2 }' % (i, i, i) for i in range(len(SONGS))))
    h.append('static const u16 SONG_N[NSONG][3] = { %s };' % ', '.join('{ %s }' % ', '.join('sizeof SG%d_%d / 2' % (i, v) for v in range(3)) for i in range(len(SONGS))))
    h.append('static const u8 SONG_FR[NSONG] = { %s };' % ', '.join(str(s['frames']) for s in SONGS))
    h.append('static const u8 SONG_DUTY[NSONG] = { %s };' % ', '.join(str(s['duty']) for s in SONGS))
    h.append('static const char *const SONG_NAME[NSONG] = { %s };' % ', '.join('"%s"' % n for n in names))
    open(os.path.join(ROOT, 'engine/maker2d/source/mk_songs.h'), 'w').write('\n'.join(h) + '\n')
    for i, sp in enumerate(SONGS): print('%d %-13s %-24s %3d BPM, 8 bars' % (i + 1, sp['name'], sp['style'], 900 // sp['frames']))

if __name__ == '__main__': compile_all()
