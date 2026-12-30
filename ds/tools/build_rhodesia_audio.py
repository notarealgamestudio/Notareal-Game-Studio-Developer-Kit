#!/usr/bin/env python3
"""Battle for Rhodesia audio pack: original Rhodesian-era style instruments, ambience and sound effects.

All audio is synthesised here (no external samples); nothing is copied from recordings or existing tunes.
The music is in the styles Rhodesians listened to in the 1970s (owner: "music that was listened to by the Rhodesian people",
not modern Zimbabwean music): regimental brass-band marches with snare and bass drum, and pipe-band retreat airs with
bagpipe chanter and drones. Instruments:
  cornet   - brass cornet note, bright harmonic stack with a brassy formant and light vibrato (f0 = 523.25 Hz at 11025)
  lowbrass - tenor horn / trombone / tuba note, warm low harmonic stack (f0 = 523.25 Hz at 11025; played slower for low notes)
  snare    - military snare drum stroke: crisp skin tone plus bright wire buzz
  bassdrum - military bass drum stroke: deep pitch-dropping thump with a soft beater noise
  pipe     - bagpipe chanter note, reedy buzzing double-reed tone with two slightly detuned reeds (f0 = 523.25 Hz at 11025)
  drone    - looping bagpipe bass drone on A (two octaves with slow beating), crossfaded for a seamless loop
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


def cornet(dur=0.42, hz=523.25, seed=21):
    """Brass cornet note: bright harmonic stack with a brassy formant, quick attack and a light vibrato."""
    rnd = random.Random(seed)
    n = int(dur * RATE)
    harm = []
    for k in range(1, 11):
        base = 1.0 / (k ** 0.85)
        form = 1.0 + 0.55 * math.exp(-((k * hz - 1250.0) / 750.0) ** 2) + 0.25 * math.exp(-((k * hz - 2500.0) / 900.0) ** 2)
        harm.append((k, base * form))
    buf, ph = [], 0.0
    for i in range(n):
        t = i / RATE
        f = hz * (1.0 + 0.0022 * math.sin(2.0 * math.pi * 5.3 * t) * min(1.0, t / 0.14))
        ph += 2.0 * math.pi * f / RATE
        s = 0.0
        for k, a in harm:
            bloom = 1.0 - math.exp(-t * (60.0 + 180.0 / k))       # upper partials speak a little later
            s += a * math.sin(k * ph) * bloom
        env = (1.0 - math.exp(-t / 0.011)) * (0.60 + 0.40 * math.exp(-t * 3.0))
        breath = (rnd.random() * 2.0 - 1.0) * 0.08 * math.exp(-t * 70.0)
        buf.append((s * env * 0.5 + breath))
    return fade(normalise(buf, 0.9), 6, 110)


def lowbrass(dur=0.62, hz=523.25, seed=22):
    """Tenor horn / trombone / tuba note: warm low harmonic stack with a soft attack (played lower for bass lines)."""
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf, ph = [], 0.0
    for i in range(n):
        t = i / RATE
        f = hz * (1.0 + 0.0012 * math.sin(2.0 * math.pi * 4.6 * t) * min(1.0, t / 0.18))
        ph += 2.0 * math.pi * f / RATE
        s = 0.0
        for k in range(1, 7):
            a = 1.0 / (k ** 1.35)
            bloom = 1.0 - math.exp(-t * (40.0 + 90.0 / k))
            s += a * math.sin(k * ph) * bloom
        env = (1.0 - math.exp(-t / 0.024)) * (0.62 + 0.38 * math.exp(-t * 2.0))
        breath = (rnd.random() * 2.0 - 1.0) * 0.05 * math.exp(-t * 50.0)
        buf.append((s * env * 0.62 + breath))
    return fade(normalise(buf, 0.9), 8, 160)


def snare(dur=0.15, seed=23):
    """Military snare drum stroke: crisp skin tone plus a bright wire buzz."""
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf, prev, lp = [], 0.0, 0.0
    for i in range(n):
        t = i / RATE
        x = rnd.random() * 2.0 - 1.0
        hp = x - prev * 0.86                     # wire brightness
        prev = x
        lp += (x - lp) * 0.35                    # skin body
        tone = math.sin(2.0 * math.pi * 186.0 * t) * math.exp(-t * 34.0) * 0.55
        tone += math.sin(2.0 * math.pi * 331.0 * t) * math.exp(-t * 52.0) * 0.30
        buzz = hp * math.exp(-t * 40.0) * 0.80
        body = lp * math.exp(-t * 62.0) * 0.55
        buf.append(tone + buzz + body)
    return fade(normalise(buf, 0.88), 2, 70)


def bassdrum(dur=0.34, seed=24):
    """Military bass drum stroke: deep pitch-dropping thump with a soft beater noise."""
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf, ph, lp = [], 0.0, 0.0
    for i in range(n):
        t = i / RATE
        f = 52.0 + 44.0 * math.exp(-t * 18.0)
        ph += 2.0 * math.pi * f / RATE
        env = 0.80 * math.exp(-t * 8.5) + 0.20 * math.exp(-t * 28.0)
        x = rnd.random() * 2.0 - 1.0
        lp += (x - lp) * 0.12
        beat = lp * math.exp(-t * 70.0) * 0.45
        buf.append(math.sin(ph) * env + beat)
    return fade(normalise(buf, 0.92), 3, 140)


def pipe(dur=0.34, hz=523.25, seed=25):
    """Bagpipe chanter note: reedy buzzing double-reed tone with two slightly detuned reeds."""
    rnd = random.Random(seed)
    n = int(dur * RATE)
    harm = []
    for k in range(1, 13):
        a = 1.0 / (k ** 0.55)
        a *= 1.0 + 0.45 * math.exp(-((k * hz - 1400.0) / 800.0) ** 2)
        harm.append((k, a))
    buf, ph1, ph2 = [], 0.0, 0.0
    for i in range(n):
        t = i / RATE
        ph1 += 2.0 * math.pi * hz * 0.998 / RATE
        ph2 += 2.0 * math.pi * hz * 1.002 / RATE
        s = 0.0
        for k, a in harm:
            bloom = 1.0 - math.exp(-t * (90.0 + 160.0 / k))
            s += a * (math.sin(k * ph1) + math.sin(k * ph2)) * 0.5 * bloom
        env = (1.0 - math.exp(-t / 0.007)) * (0.78 + 0.22 * math.exp(-t * 4.0))
        breath = (rnd.random() * 2.0 - 1.0) * 0.04 * math.exp(-t * 90.0)
        buf.append(s * env * 0.34 + breath)
    return fade(normalise(buf, 0.88), 4, 160)


def drone(dur=1.2, hz=110.0, seed=26):
    """Seamless looping bagpipe bass drone: A2 with its octave and a detuned twin so it beats slowly."""
    n = int(dur * RATE)
    xf = int(0.30 * RATE)
    total = n + xf
    sig = []
    for i in range(total):
        t = i / RATE
        s = 0.55 * math.sin(2.0 * math.pi * hz * t) + 0.28 * math.sin(2.0 * math.pi * hz * 1.004 * t + 0.6)
        s += 0.24 * math.sin(2.0 * math.pi * hz * 2.0 * t) + 0.12 * math.sin(2.0 * math.pi * hz * 2.008 * t + 1.3)
        s += 0.07 * math.sin(2.0 * math.pi * hz * 3.0 * t) + 0.05 * math.sin(2.0 * math.pi * hz * 4.0 * t)
        sig.append(s)
    buf = sig[:n]
    for i in range(xf):
        w = i / xf
        buf[i] = sig[i] * w + sig[n + i] * (1.0 - w)
    return normalise(fade(buf, 0, 0), 0.70)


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


def click(dur=0.125, seed=31):
    """Empty-chamber dry-fire click: a sharp metallic tick with a tiny spring noise."""
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf = []
    for i in range(n):
        t = i / RATE
        x = rnd.random() * 2.0 - 1.0
        ring = math.sin(2.0 * math.pi * 2400.0 * t) * math.exp(-t * 90.0) * 0.55
        ring += math.sin(2.0 * math.pi * 3650.0 * t) * math.exp(-t * 130.0) * 0.35
        tick = x * math.exp(-t * 260.0) * 0.8
        buf.append((ring + tick) * min(1.0, t / 0.001))
    return fade(normalise(buf, 0.85), 2, 60)


def jingle(dur=1.55):
    """Original 5-note brass station ident (G4 pickup, C5, E5, D5, C5 over a low-brass root), written for this game."""
    total = int(dur * RATE)
    buf = [0.0] * total

    def add(note, start, gain):
        s0 = int(start * RATE)
        for i, v in enumerate(note):
            if s0 + i < total:
                buf[s0 + i] += v * gain

    c4, g4, c5, d5, e5 = 261.63, 392.0, 523.25, 587.33, 659.25
    add(cornet(dur=0.16, hz=g4, seed=41), 0.00, 0.50)
    add(cornet(dur=0.22, hz=c5, seed=42), 0.16, 0.55)
    add(cornet(dur=0.22, hz=e5, seed=43), 0.38, 0.55)
    add(cornet(dur=0.18, hz=d5, seed=44), 0.60, 0.52)
    add(cornet(dur=0.60, hz=c5, seed=45), 0.78, 0.58)
    add(lowbrass(dur=0.60, hz=c4, seed=46), 0.78, 0.45)
    add(lowbrass(dur=0.30, hz=g4 * 0.5, seed=47), 0.00, 0.25)
    return fade(normalise(buf, 0.90), 8, 220)


def hollow(dur=0.17, seed=33):
    """Body-hit thud: a low soft thump with a little cloth noise, duller than rau_hit."""
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf, ph, lp = [], 0.0, 0.0
    for i in range(n):
        t = i / RATE
        ph += 2.0 * math.pi * (72.0 + 46.0 * math.exp(-t * 34.0)) / RATE
        x = rnd.random() * 2.0 - 1.0
        lp += (x - lp) * 0.08
        buf.append(math.sin(ph) * math.exp(-t * 24.0) * 0.9 + lp * math.exp(-t * 50.0) * 0.55)
    return fade(normalise(buf, 0.82), 2, 90)


def headclick(dur=0.10, seed=34):
    """Head-hit crack: a short bright tick, higher and drier than rau_hollow."""
    rnd = random.Random(seed)
    n = int(dur * RATE)
    buf, prev = [], 0.0
    for i in range(n):
        t = i / RATE
        x = rnd.random() * 2.0 - 1.0
        hp = x - prev * 0.92
        prev = x
        ring = math.sin(2.0 * math.pi * 3100.0 * t) * math.exp(-t * 110.0) * 0.5
        buf.append((hp * math.exp(-t * 170.0) * 0.75 + ring) * min(1.0, t / 0.0008))
    return fade(normalise(buf, 0.9), 2, 50)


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
        ('cornet', cornet()),
        ('lowbrass', lowbrass()),
        ('snare', snare()),
        ('bassdrum', bassdrum()),
        ('pipe', pipe()),
        ('drone', drone()),
        ('rifle', rifle()),
        ('eshot', rifle(dur=0.30, seed=14, low=0.7)),
        ('boom', boom()),
        ('knife', knife()),
        ('reload', reload_click()),
        ('hit', hit()),
        ('static', static_burst()),
        ('chime', chime()),
        ('wind', wind()),
        ('click', click()),
        ('jingle', jingle()),
        ('hollow', hollow()),
        ('headclick', headclick()),
    ]
    out = ['// rhodesia_audio.h - generated by ds/tools/build_rhodesia_audio.py. Do not edit by hand.',
           '// Original 8-bit signed PCM samples (11025 Hz, mono) for Battle for Rhodesia: Rhodesian-era style instruments',
           '// (brass band cornet and low brass, military snare and bass drum, pipe band chanter and drone), a looping bush wind bed and weapon / UI / radio effects.',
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
