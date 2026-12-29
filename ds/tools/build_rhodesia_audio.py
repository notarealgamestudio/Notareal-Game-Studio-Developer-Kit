#!/usr/bin/env python3
"""Battle for Rhodesia audio pack: original traditional-Rhodesian-style instruments, ambience and sound effects.

All audio is synthesised here (no external samples); nothing is copied from recordings.
Instruments follow the traditional music of the region (Shona mbira dzavadzimu, Ndebele/Shona ngoma drums and hosho shakers):
  mbira  - plucked thumb-piano note with inharmonic metallic partials and a fast buzz attack (reference pitch C5 = 523.25 Hz)
  ngoma  - low pitched drum with a fast pitch drop and a soft skin attack
  hosho  - dry seed-pod shaker (short filtered noise burst)
Every sample is 8-bit signed PCM, 11025 Hz, mono, length a multiple of 4 bytes, so the DS sound hardware can play it
one-shot or looped on any of the 16 channels (see snd.c / shared/mailbox.h). Writes ds/engine/world3d/source/rhodesia_audio.h.
"""
import math
import os
import random

RATE = 11025
HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, '..', 'engine', 'world3d', 'source', 'rhodesia_audio.h')


def normalise(buf, peak=0.92):
    m = max(1e-9, max(abs(v) for v in buf))
    k = peak / m
    return [v * k for v in buf]


def fade(buf, fin=12, fout=80):
    n = len(buf)
    for i in range(min(fin, n)):
        buf[i] *= i / fin
    for i in range(min(fout, n)):
        buf[n - 1 - i] *= i / fout
    return buf


def to_bytes(buf):
    out = bytearray()
    for v in buf:
        s = int(round(max(-1.0, min(1.0, v)) * 127))
        out.append(s & 255)
    while len(out) % 4:
        out.append(0)
    return bytes(out)


def mbira(dur=0.55, hz=523.25, seed=1):
    rnd = random.Random(seed)
    n = int(dur * RATE)
    w = 2.0 * math.pi * hz
    buf = []
    for i in range(n):
        t = i / RATE
        env = 0.72 * math.exp(-t * 7.0) + 0.28 * math.exp(-t * 26.0)
        s = math.sin(w * t)
        s += 0.42 * math.sin(w * 2.756 * t + 0.4) * math.exp(-t * 16.0)      # inharmonic tine partial
        s += 0.28 * math.sin(w * 3.0 * t + 0.1) * math.exp(-t * 20.0)
        s += 0.20 * math.sin(w * 2.0 * t) * math.exp(-t * 13.0)              # soundboard octave
        s += 0.14 * math.sin(w * 5.40 * t + 0.7) * math.exp(-t * 30.0)       # bright metallic edge
        buzz = 0.05 * math.sin(w * t) * math.sin(w * 0.5 * t + 0.9)          # bottle-cap buzz
        click = (rnd.random() * 2.0 - 1.0) * 0.30 * math.exp(-t * 420.0)
        buf.append((s * env + buzz * env + click) * 0.55)
    return fade(normalise(buf), 4, 200)


def drum(dur=0.42, seed=2):
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf, ph = [], 0.0
    for i in range(n):
        t = i / RATE
        f = 54.0 + 78.0 * math.exp(-t * 26.0)          # skin tension drops after the strike
        ph += 2.0 * math.pi * f / RATE
        env = 0.85 * math.exp(-t * 9.0) + 0.15 * math.exp(-t * 40.0)
        skin = (rnd.random() * 2.0 - 1.0) * 0.35 * math.exp(-t * 90.0)
        buf.append((math.sin(ph) * env + 0.30 * math.sin(ph * 1.52) * math.exp(-t * 18.0) + skin) * 0.8)
    return fade(normalise(buf), 2, 160)


def hosho(dur=0.14, seed=3, accent=1.0):
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf, prev = [], 0.0
    for i in range(n):
        t = i / RATE
        x = rnd.random() * 2.0 - 1.0
        hp = x - prev * 0.72
        prev = x
        env = min(1.0, t / 0.005) * math.exp(-t * 40.0)
        buf.append(hp * env * 0.55 * accent)
    return fade(normalise(buf), 2, 60)


def rifle(dur=0.36, seed=4, low=1.0):
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf, lp, ph = [], 0.0, 0.0
    for i in range(n):
        t = i / RATE
        x = rnd.random() * 2.0 - 1.0
        lp += (x - lp) * 0.18
        ph += 2.0 * math.pi * (62.0 + 60.0 * math.exp(-t * 40.0)) / RATE
        crack = x * math.exp(-t * 34.0)
        body = lp * math.exp(-t * 13.0) * 0.9 * low
        thump = math.sin(ph) * math.exp(-t * 20.0) * 0.75
        buf.append((crack * 0.85 + body + thump) * 0.85)
    return fade(normalise(buf, 0.95), 2, 220)


def boom(dur=0.65, seed=5):
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf, lp, lp2, ph = [], 0.0, 0.0, 0.0
    for i in range(n):
        t = i / RATE
        x = rnd.random() * 2.0 - 1.0
        lp += (x - lp) * 0.10
        lp2 += (lp - lp2) * 0.10
        ph += 2.0 * math.pi * (28.0 + 44.0 * math.exp(-t * 14.0)) / RATE
        env = math.exp(-t * 6.0)
        buf.append((lp2 * 2.6 * env + math.sin(ph) * 0.85 * math.exp(-t * 5.0) + x * 0.35 * math.exp(-t * 45.0)) * 0.8)
    return fade(normalise(buf, 0.98), 2, 300)


def knife(dur=0.20, seed=6):
    rnd = random.Random(6)
    n = int(dur * RATE)
    buf, prev, lp = [], 0.0, 0.0
    for i in range(n):
        t = i / RATE
        p = t / dur
        x = rnd.random() * 2.0 - 1.0
        hp = x - prev
        prev = x
        lp += (x - lp) * 0.06
        env = math.sin(math.pi * min(1.0, p)) ** 1.4
        tone = math.sin(2.0 * math.pi * (1900.0 - 1200.0 * p) * t) * 0.18
        buf.append((hp * 0.55 + lp * 1.0 * 0.5 + tone) * env)
    return fade(normalise(buf), 40, 120)


def reload_click(dur=0.28, seed=7):
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf = [0.0] * n
    for start in (0.0, 0.135):
        k0 = int(start * RATE)
        for i in range(k0, min(n, k0 + int(0.10 * RATE))):
            t = (i - k0) / RATE
            x = rnd.random() * 2.0 - 1.0
            ring = math.sin(2.0 * math.pi * (2350.0 if start == 0 else 1750.0) * t) * math.exp(-t * 70.0) * 0.5
            buf[i] += (x * math.exp(-t * 150.0) * 0.7 + ring + math.sin(2.0 * math.pi * 190.0 * t) * math.exp(-t * 80.0) * 0.5)
    return fade(normalise(buf), 2, 100)


def hit(dur=0.12, seed=8):
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf, ph = [], 0.0
    for i in range(n):
        t = i / RATE
        ph += 2.0 * math.pi * (85.0 + 80.0 * math.exp(-t * 60.0)) / RATE
        x = rnd.random() * 2.0 - 1.0
        buf.append(math.sin(ph) * math.exp(-t * 32.0) * 0.8 + x * math.exp(-t * 110.0) * 0.45)
    return fade(normalise(buf, 0.85), 2, 80)


def static_burst(dur=0.20, seed=9):
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf = []
    gate = 1.0
    for i in range(n):
        t = i / RATE
        if rnd.random() < 0.02:
            gate = 0.35 + rnd.random() * 0.65
        x = rnd.random() * 2.0 - 1.0
        env = min(1.0, t / 0.003) * math.exp(-t * 9.0)
        buf.append((x * gate * 0.8 + math.sin(2.0 * math.pi * 55.0 * t) * 0.15) * env)
    return fade(normalise(buf, 0.7), 2, 120)


def chime(dur=0.72, seed=10):
    n = int(dur * RATE)
    buf = []
    for i in range(n):
        t = i / RATE
        s = 0.0
        for hz, d, g in ((1046.5, 7.5, 0.7), (1568.0, 9.0, 0.45), (2093.0, 12.0, 0.25)):
            s += math.sin(2.0 * math.pi * hz * t) * math.exp(-t * d) * g
            s += 0.25 * math.sin(2.0 * math.pi * hz * 2.76 * t) * math.exp(-t * (d * 2.2)) * g
        buf.append(s * 0.45)
    return fade(normalise(buf, 0.9), 4, 200)


def wind(dur=1.6, seed=11):
    """Seamless looping bush-wind bed: soft low noise with slow gusts and a faint dry-grass hiss."""
    rnd = random.Random(seed)
    n = int(dur * RATE)
    xf = int(0.30 * RATE)
    total = n + xf
    sig, lp, lp2, hp = [], 0.0, 0.0, 0.0
    for i in range(total):
        t = i / RATE
        x = rnd.random() * 2.0 - 1.0
        lp += (x - lp) * 0.045
        lp2 += (lp - lp2) * 0.045
        hp += (x - hp) * 0.32
        gust = 0.55 + 0.30 * math.sin(2.0 * math.pi * 0.42 * t) + 0.15 * math.sin(2.0 * math.pi * 0.93 * t + 1.1)
        lowb = lp2 * 6.0
        hiss = (x - hp) * 0.16 * (0.35 + 0.65 * (0.5 + 0.5 * math.sin(2.0 * math.pi * 0.71 * t + 0.4)))
        sig.append((lowb + hiss) * gust)
    buf = sig[:n]
    for i in range(xf):
        w = i / xf
        buf[i] = sig[i] * w + sig[n + i] * (1.0 - w)
    return normalise(fade(buf, 0, 0), 0.55)


def emit(name, data_lines, data):
    b = to_bytes(data)
    data_lines.append('static const signed char rau_%s[%d] __attribute__((aligned(4))) = {' % (name, len(b)))
    row = []
    for i, byte in enumerate(b):
        v = byte - 256 if byte > 127 else byte
        row.append('%d' % v)
        if len(row) == 28:
            data_lines.append('    ' + ','.join(row) + ',')
            row = []
    if row:
        data_lines.append('    ' + ','.join(row) + ',')
    data_lines.append('};')
    return len(b)


def main():
    samples = [
        ('mbira', mbira()),
        ('drum', drum()),
        ('hosho', hosho()),
        ('rifle', rifle()),
        ('eshot', rifle(dur=0.30, seed=14, low=0.7)),
        ('boom', boom()),
        ('knife', knife()),
        ('reload', reload_click()),
        ('hit', hit()),
        ('static', static_burst()),
        ('chime', chime()),
        ('wind', wind()),
    ]
    out = ['// rhodesia_audio.h - generated by ds/tools/build_rhodesia_audio.py. Do not edit by hand.',
           '// Original 8-bit signed PCM samples (11025 Hz, mono) for Battle for Rhodesia: traditional-style instruments',
           '// (mbira, ngoma, hosho), a looping bush wind bed and real weapon / UI / radio effects.',
           '#pragma once', '']
    lens = []
    for name, data in samples:
        n = emit(name, out, data)
        lens.append((name, n))
    for name, n in lens:
        out.insert(5, '#define RAU_%s_N %d' % (name.upper(), n))
    out.append('')
    with open(OUT, 'w') as f:
        f.write('\n'.join(out))
    print('wrote', os.path.relpath(OUT, os.path.join(HERE, '..', '..')), 'samples', len(samples),
          'bytes', sum(n for _, n in lens))


if __name__ == '__main__':
    main()
