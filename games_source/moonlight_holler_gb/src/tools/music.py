#!/usr/bin/env python3
"""Moonlight Holler's music: elevator-lounge / chiptune jazz, composed by rules and written out as note streams.

Every song has four hardware channels
    CH2  melody  (soft pulse)            - the tune
    CH1  comping (pulse, plucked)         - broken-chord "vibraphone" rhythm
    CH3  bass    (wave channel)           - walking upright-bass line
    CH4  brushes (noise, very quiet)      - swishes on the off-beats
Each stream is pairs of bytes:  pitch, length-in-ticks.   pitch 0 = rest, bit 7 = play softly (echo / ghost note),
0xFE = jump back to the start (loop), 0xFF = stop.   A tick is an eighth note; the player alternates two tick
lengths (in video frames) to give the "swing".

Run by tools/make_assets.py, which writes src/songs.h.
"""
from __future__ import annotations

import random

NOTE = {"C": 0, "Db": 1, "D": 2, "Eb": 3, "E": 4, "F": 5, "Gb": 6, "G": 7, "Ab": 8, "A": 9, "Bb": 10, "B": 11}
QUAL = {
    "maj7": [0, 4, 7, 11, 14],
    "maj9": [0, 4, 7, 11, 14],
    "6": [0, 4, 7, 9, 14],
    "m7": [0, 3, 7, 10, 14],
    "m9": [0, 3, 7, 10, 14],
    "7": [0, 4, 7, 10, 14],
    "9": [0, 4, 7, 10, 14],
    "m7b5": [0, 3, 6, 10, 13],
}
SCALE = {  # which scale suits each chord quality (semitones above the root)
    "maj7": [0, 2, 4, 6, 7, 9, 11],
    "maj9": [0, 2, 4, 7, 9, 11],
    "6": [0, 2, 4, 7, 9],
    "m7": [0, 2, 3, 5, 7, 9, 10],
    "m9": [0, 2, 3, 5, 7, 9, 10],
    "7": [0, 2, 4, 5, 7, 9, 10],
    "9": [0, 2, 4, 5, 7, 9, 10],
    "m7b5": [0, 2, 3, 5, 6, 8, 10],
}

# rhythms for one bar of melody (8 ticks); negative = rest
RHYTHMS = [
    [2, 1, 1, 2, 2], [3, 1, 2, 2], [1, 1, 2, 4], [2, 2, 4], [4, 2, 2], [2, 1, 1, 1, 1, 2],
    [1, 1, 2, 2, 2], [-1, 1, 2, 2, 2], [2, 2, 3, 1], [3, 1, 4], [1, 2, 1, 4], [2, 1, 1, 4],
]
CALM = [[4, 4], [6, 2], [3, 3, 2], [4, 2, 2], [2, 2, 4], [8], [-2, 2, 4], [3, 1, 4]]


def chord_tones(sym):
    root, q = sym
    return [NOTE[root] + i for i in QUAL[q]]


def scale_pcs(sym):
    root, q = sym
    return [(NOTE[root] + i) % 12 for i in SCALE[q]]


def candidates(sym, lo, hi):
    pcs = set(scale_pcs(sym))
    return [n for n in range(lo, hi + 1) if n % 12 in pcs]


def tone_candidates(sym, lo, hi):
    root, q = sym
    pcs = {(NOTE[root] + i) % 12 for i in QUAL[q]}
    return [n for n in range(lo, hi + 1) if n % 12 in pcs]


def pick(rng, options, prev, favour, lo, hi):
    """Choose the option closest to 'prev' with a gentle random nudge and a pull towards 'favour' (arch contour)."""
    best, best_score = options[0], 1e9
    for n in options:
        s = abs(n - prev)
        if s == 0:
            s += 2.5
        if s > 5:
            s += (s - 5) * 1.5
        s += abs(n - favour) * 0.25
        s += rng.random() * 3.0
        if s < best_score:
            best, best_score = n, s
    return best


def melody(rng, chords, rhythms, lo=62, hi=81, start=72, calm=False):
    """chords: list of symbols, one per bar (8 ticks).  Returns [(pitch, length)]."""
    out = []
    prev = start
    for bar, sym in enumerate(chords):
        rhy = list(rng.choice(rhythms))
        # the last bar of a 4-bar phrase lands on a long chord tone
        if bar % 4 == 3:
            rhy = [-1, 3, 4] if not calm else [-2, 6]
        tick = 0
        for r in rhy:
            ln = abs(r)
            if r < 0:
                out.append((0, ln))
                tick += ln
                continue
            strong = tick % 4 == 0 or ln >= 3
            arch = [0, 3, 5, 2][bar % 4] + 2
            favour = start + arch
            opts = tone_candidates(sym, lo, hi) if strong else candidates(sym, lo, hi)
            n = pick(rng, opts, prev, favour, lo, hi)
            out.append((n, ln))
            prev = n
            tick += ln
    return out


def bass_line(rng, chords, walking=True, lo=40, hi=55):
    """One note per beat (2 ticks): root, chord tone, passing tone, chromatic approach to the next root."""
    out = []
    for i, sym in enumerate(chords):
        root, q = sym
        nxt = chords[(i + 1) % len(chords)]
        r = NOTE[root]
        base = next(n for n in range(lo, lo + 12) if n % 12 == r)
        tones = [base, base + QUAL[q][1] - (12 if base + QUAL[q][1] > hi else 0), base + 7 - (12 if base + 7 > hi else 0)]
        nroot = NOTE[nxt[0]]
        nb = next(n for n in range(lo - 1, lo + 11) if n % 12 == nroot)
        if not walking:
            out += [(base, 6), (0, 1), (tones[2], 1)]
            continue
        approach = nb - 1 if rng.random() < 0.5 else nb + 1
        if i % 2:
            beat = [base, tones[2], tones[1], approach]
        else:
            beat = [base, tones[1], tones[2], approach]
        for n in beat:
            while n < lo:
                n += 12
            while n > hi:
                n -= 12
            out.append((n, 2))
    return out


def comp(rng, chords, style="bossa", lo=55, hi=76):
    """Broken-chord comping, one bar = 8 ticks."""
    out = []
    pat = {
        "bossa": [(0, 1), (2, 1), (3, 1), (5, 1), (6, 1)],    # offsets of hits inside the bar
        "ballad": [(0, 1), (2, 1), (4, 1), (6, 1)],
        "swing": [(0, 1), (3, 1), (4, 1), (7, 1)],
        "ambient": [(0, 1), (4, 1)],
    }[style]
    for sym in chords:
        voices = [n for n in tone_candidates(sym, lo, hi)]
        # keep one octave's worth of 3rd / 5th / 7th / 9th voices
        root, q = sym
        base = NOTE[root] + 48
        v = [base + QUAL[q][1], base + QUAL[q][2], base + QUAL[q][3], base + QUAL[q][4] - 12 if base + QUAL[q][4] - 12 > 55 else base + QUAL[q][4]]
        v = [x if x <= hi else x - 12 for x in v]
        v = [x if x >= lo else x + 12 for x in v]
        seq = [v[0], v[1], v[2], v[1], v[3]]
        pos = 0
        for k, (off, ln) in enumerate(pat):
            if off > pos:
                out.append((0, off - pos))
            n = seq[k % len(seq)]
            out.append((n | (0x80 if k % 2 else 0), ln))
            pos = off + ln
        if pos < 8:
            out.append((0, 8 - pos))
    return out


def brushes(chords, style="bossa"):
    out = []
    for i, _ in enumerate(chords):
        if style in ("ballad", "ambient"):
            pat = [(0, 1), (3, 1), (4, 1), (7, 1)] if style == "ballad" else [(0, 1)]
        else:
            pat = [(1, 1), (3, 1), (5, 1), (7, 1)]
        pos = 0
        for off, ln in pat:
            if off > pos:
                out.append((0, off - pos))
            out.append((60 + (0x80 if off % 2 == 0 else 0), ln))  # noise: the pitch byte just selects soft/normal
            pos = off + ln
        if pos < 8:
            out.append((0, 8 - pos))
    return out


def fit(stream, total):
    """Cut a stream to exactly 'total' ticks."""
    out, used = [], 0
    for n, ln in stream:
        if used + ln > total:
            if total - used > 0:
                out.append((n, total - used))
            used = total
            break
        out.append((n, ln))
        used += ln
    return out


def echo(mel, delay=3):
    """A soft, delayed copy of the melody (cave echo)."""
    out = [(0, delay)]
    for n, ln in mel:
        out.append((n | 0x80 if n else 0, ln))
    return fit(out, sum(l for _, l in mel))


def merge(stream):
    """Join rests; make sure lengths fit in a byte."""
    out = []
    for n, ln in stream:
        while ln > 255:
            out.append((n, 255))
            ln -= 255
        if out and out[-1][0] == 0 and n == 0:
            out[-1] = (0, out[-1][1] + ln)
        else:
            out.append((n, ln))
    return out


def chords_from(text, per_bar=1):
    bars = []
    for tok in text.split("|"):
        tok = tok.strip()
        if not tok:
            continue
        parts = tok.split()
        for p in parts:
            root = p[:2] if len(p) > 1 and p[1] in "b" else p[:1]
            q = p[len(root):] or "maj7"
            bars.append((root, q))
    return bars


def bars_of(text):
    """'Fmaj7 | Dm7 | Gm7 C7' -> one chord symbol per half-bar is not supported; two chords in a bar = first one."""
    out = []
    for tok in text.split("|"):
        tok = tok.strip()
        if tok:
            p = tok.split()[0]
            root = p[:2] if len(p) > 1 and p[1] == "b" else p[:1]
            q = p[len(root):] or "maj7"
            out.append((root, q))
    return out


SONGS = []


def song(name, seed, tempo, prog_a, prog_b, style, calm=False, extra=None, rhythms=None, form="AABA", walking=True,
         lead_range=(62, 81), start=72):
    rng = random.Random(seed)
    A, B = bars_of(prog_a), bars_of(prog_b)
    rh = rhythms or (CALM if calm else RHYTHMS)
    lo, hi = lead_range
    mA = melody(rng, A, rh, lo, hi, start, calm)
    mA2 = melody(rng, A, rh, lo, hi, start, calm)
    mB = melody(rng, B, rh, lo, hi, start + 2, calm)
    # second A: slightly different tune so the form does not feel copy-pasted
    seen_a = 0
    chords, mel = [], []
    for c in form:
        if c == "A":
            seen_a += 1
            ch, m = A, (mA if seen_a == 1 else (mA2 if seen_a == 2 else mA))
        else:
            ch, m = B, mB
        chords += ch
        mel += m
    streams = [
        merge(comp(rng, chords, style)),
        merge(mel),
        merge(bass_line(rng, chords, walking)),
        merge(brushes(chords, style if style != "swing" else "bossa")),
    ]
    if extra == "echo":
        streams[0] = merge(echo(mel, 3))
    ticks = [sum(l for _, l in s) for s in streams]
    assert len(set(ticks)) == 1, (name, ticks)
    SONGS.append({"name": name, "tempo": tempo, "streams": streams, "loop": True})


def build():
    SONGS.clear()
    # 0 farm, morning: bright bossa-swing in F
    song("FARM", 11, (17, 13),
         "Fmaj7 | Dm7 | Gm7 | C7 | Fmaj7 | Dm7 | Gm7 | C7",
         "Bbmaj7 | Gm7 | Am7 | D7 | Gm7 | C7 | Am7 | Dm7",
         "bossa", form="AABA", lead_range=(60, 79), start=69)
    # 1 farm, night: slow ballad in Eb
    song("NIGHT", 23, (22, 16),
         "Ebmaj7 | Cm7 | Fm7 | Bb7 | Ebmaj7 | Cm7 | Fm7 | Bb7",
         "Abmaj7 | Fm7 | Gm7 | C7 | Fm7 | Bb7 | Gm7 | Bb7",
         "ballad", calm=True, form="AABA", lead_range=(58, 75), start=66)
    # 2 village and store: light swing in C
    song("VILLAGE", 37, (16, 12),
         "Cmaj7 | A7 | Dm7 | G7 | Em7 | A7 | Dm7 | G7",
         "Fmaj7 | Fm7 | Em7 | A7 | Dm7 | G7 | Cmaj7 | G7",
         "swing", form="AABA", lead_range=(60, 79), start=69)
    # 3 lake: easy bossa in G
    song("LAKE", 41, (18, 14),
         "Gmaj7 | Em7 | Am7 | D7 | Gmaj7 | Em7 | Am7 | D7",
         "Cmaj7 | Am7 | Bm7 | E7 | Am7 | D7 | Gmaj7 | D7",
         "bossa", form="AABA", lead_range=(60, 79), start=69)
    # 4 caves: slow, sparse, echoing
    song("CAVE", 53, (26, 18),
         "Dm9 | Bbmaj7 | Gm7 | A7 | Dm9 | Bbmaj7 | Gm7 | A7",
         "Gm7 | Dm7 | Ebmaj7 | A7 | Gm7 | Dm7 | Ebmaj7 | A7",
         "ambient", calm=True, extra="echo", form="AB", walking=False, lead_range=(57, 74), start=64)
    # 5 bunkhouse, trailer: lounge bossa in A minor/C
    song("LOUNGE", 67, (19, 15),
         "Cmaj7 | Am7 | Dm7 | G7 | Cmaj7 | Am7 | Dm7 | G7",
         "Ebmaj7 | Cm7 | Fm7 | Bb7 | Dm7 | G7 | Cmaj7 | Am7",
         "ballad", form="AABA", lead_range=(58, 77), start=67)
    return SONGS


def note_hz(n):
    return 440.0 * 2 ** ((n - 69) / 12)


FREQ_LO, FREQ_HI = 24, 108


def freq_table():
    out = []
    for n in range(FREQ_LO, FREQ_HI + 1):
        out.append(max(0, min(2047, round(2048 - 131072 / note_hz(n)))))
    return out


def c_header():
    songs = build()
    lines = ["/* generated by tools/music.py: do not edit */\n"]
    ft = freq_table()
    lines.append(f"#define FREQ_LO {FREQ_LO}\n#define FREQ_HI {FREQ_HI}\n")
    lines.append("static const uint16_t freq_tab[] = {" + ", ".join(str(v) for v in ft) + "};\n")
    for i, s in enumerate(songs):
        for c, st in enumerate(s["streams"]):
            data = []
            for n, ln in st:
                data += [n, ln]
            data += [0xFE if s["loop"] else 0xFF, 0]
            lines.append(f"static const uint8_t song{i}_{c}[] = {{" + ", ".join(str(v) for v in data) + "};\n")
    lines.append("#define SONG_COUNT %d\n" % len(songs))
    lines.append("static const uint8_t *const song_streams[SONG_COUNT][4] = {\n")
    for i in range(len(songs)):
        lines.append("    {song%d_0, song%d_1, song%d_2, song%d_3},\n" % (i, i, i, i))
    lines.append("};\n")
    lines.append("static const uint8_t song_tempo[SONG_COUNT][2] = {" + ", ".join("{%d, %d}" % s["tempo"] for s in songs) + "};\n")
    for i, s in enumerate(songs):
        lines.append(f"#define SONG_{s['name']} {i}\n")
    return "".join(lines)


if __name__ == "__main__":
    import sys

    songs = build()
    for i, s in enumerate(songs):
        ticks = sum(l for _, l in s["streams"][0])
        secs = ticks / 2 * (s["tempo"][0] + s["tempo"][1]) / 60
        sizes = [len(st) * 2 + 2 for st in s["streams"]]
        print(f"song {i} {s['name']:8s} {ticks // 8} bars  {secs:5.1f} s  bytes {sizes}")
    if len(sys.argv) > 1:
        open(sys.argv[1], "w").write(c_header())
