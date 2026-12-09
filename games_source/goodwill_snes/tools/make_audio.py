#!/usr/bin/env python3
"""Super Moonlight Holler - all SPC700-side audio: instruments, sound effects, the guinea pig, and the music.

Writes build/audio_data.bin (loaded into sound RAM at AUDIO_DATA_BASE), build/audio.inc (driver symbols),
src/sound_ids.h (SFX_* and MUS_* for the C code) and build/check_*.wav renders of every sample.
"""
import hashlib
import math
import os
import pickle
import subprocess
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from brr import brr_decode_all, brr_encode, normalize, readwav, soft_clip  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, "build")
os.makedirs(B, exist_ok=True)
rng = np.random.default_rng(77)

DATA_BASE = 0x0800          # after the driver
ECHO_EDL = 3                # 48 ms echo, 6 KB buffer
ECHO_PAGE = 0x100 - ECHO_EDL * 8   # buffer runs to the top of sound RAM
ECHO_START = ECHO_PAGE << 8

# ------------------------------------------------------------------ pitch
# table index k: pitch = 4096 * 0.44 * 2^((k-45)/12)  (a sample whose cycle is 32 samples plays A4 at k=45)
PITCH = [round(4096 * 0.44 * 2 ** ((k - 45) / 12)) for k in range(84)]
assert PITCH[-1] <= 0x3FFF

NOTE = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}


def midi(name):
    """'C4' = 60, 'F#3', 'Bb5'."""
    n = NOTE[name[0]]
    i = 1
    while i < len(name) and name[i] in "#b":
        n += 1 if name[i] == "#" else -1
        i += 1
    return n + 12 * (int(name[i:]) + 1)


# ------------------------------------------------------------------ samples
SAMPLES = []      # (name, brr, loop_block)
SMP = {}
_cache_fn = os.path.join(B, "brr_cache.pkl")
_cache = pickle.load(open(_cache_fn, "rb")) if os.path.exists(_cache_fn) else {}


def add_sample(name, x, loop_start=None):
    x = np.clip(np.asarray(x, float), -1, 1)
    n16 = int(math.ceil(len(x) / 16)) * 16
    if loop_start is not None:
        assert loop_start % 16 == 0 and n16 == len(x), name
    key = hashlib.sha1(x.tobytes() + repr(loop_start).encode()).hexdigest()
    if key not in _cache:
        _cache[key] = brr_encode(x, loop_start)
    data = _cache[key]
    SMP[name] = len(SAMPLES)
    SAMPLES.append((name, data, None if loop_start is None else loop_start // 16))
    return SMP[name]


def harm(P, amps, phase=None):
    t = np.arange(P) / P
    x = np.zeros(P)
    for k, a in enumerate(amps, 1):
        if a:
            ph = 0 if phase is None else phase[k - 1]
            x += a * np.sin(2 * np.pi * k * t + ph)
    return x


def looped(P, cycle, attack=None, reps=1):
    """attack (any length, padded to a whole number of cycles) then the cycle looped."""
    cyc = np.tile(cycle, reps)
    if attack is None:
        return np.concatenate([cyc, cyc]), len(cyc)
    na = int(math.ceil(len(attack) / P)) * P
    a = np.zeros(na)
    a[:len(attack)] = attack
    return np.concatenate([a, cyc]), na


def ks(P, n, bright=0.5, damp=0.996, pick=None):
    """Karplus-Strong string, period P samples, n samples long."""
    buf = rng.uniform(-1, 1, P)
    if pick is not None:
        buf = np.convolve(buf, np.ones(pick) / pick, "same")
    out = np.zeros(n)
    for i in range(n):
        j = i % P
        v = buf[j]
        out[i] = v
        nxt = buf[(j + 1) % P]
        buf[j] = damp * (bright * v + (1 - bright) * 0.5 * (v + nxt))
    return out


def ks_inst(P, n_attack, bright, damp, pick=None, drive=None):
    x = ks(P, n_attack + P, bright, damp, pick)
    x -= x.mean()
    if drive:
        x = np.tanh(x * drive)
    x = normalize(x, 0.95)
    cyc = x[n_attack:n_attack + P].copy()
    cyc -= cyc.mean()
    # the loop cycle carries on at the level the attack ended on
    return np.concatenate([x[:n_attack], cyc]), n_attack


INST = []      # (name, sample, adsr1, adsr2, j)


def adsr(ar, dr, sl, sr):
    return 0x80 | (dr << 4) | ar, (sl << 5) | sr


def inst(name, smp, env, j):
    INST.append((name, SMP[smp], env[0], env[1], j))
    return len(INST) - 1


def oneshot_j(sr_s, note=60):
    """j for a one-shot sample so that MIDI `note` plays it at its natural rate."""
    k = 45 + 12 * math.log2(sr_s / 32000 / 0.44)
    return (note - 24) - round(k)


# string and wind instruments (period 32 = "1000 Hz" reference, j = 0; period 64, j = -12)
x, lp = ks_inst(32, 1024, 0.15, 0.997, drive=1.4)
add_sample("banjo", x, lp)
x, lp = ks_inst(64, 1536, 0.55, 0.998, pick=3)
add_sample("guitar", x, lp)
x, lp = ks_inst(64, 1024, 0.75, 0.996, pick=5)
add_sample("ubass", np.tanh(x * 1.2), lp)
x, lp = ks_inst(32, 2048, 0.25, 0.999, drive=2.2)
add_sample("sitar", x, lp)

fid = harm(64, [1 / k * (1.6 if 3 <= k <= 6 else 1.0) * (0.85 ** max(0, k - 8)) for k in range(1, 24)])
add_sample("fiddle", *looped(64, normalize(fid, 0.9), reps=2))
pad = harm(64, [1 / k ** 1.4 if k % 2 else 0.6 / k ** 1.6 for k in range(1, 16)])
add_sample("pad", *looped(64, normalize(pad, 0.9), reps=2))
sub = harm(64, [1, 0.25, 0.18, 0.06])          # a little 2nd/3rd so it carries on small speakers
add_sample("sub", *looped(64, normalize(sub, 0.95), reps=2))
flu = harm(32, [1, 0.12, 0.06])
breath = rng.uniform(-1, 1, 512) * np.exp(-np.arange(512) / 120) * 0.25
add_sample("flute", *looped(32, normalize(flu, 0.9), attack=np.tile(normalize(flu, 0.9), 16) * np.linspace(0.3, 1, 512) + breath, reps=2))
ep_c = harm(32, [1, 0.18, 0.05])
ep_a = np.concatenate([harm(32, [1, 0.3, 0.1, 0, 0, 0, 0.5 * math.exp(-i / 6)]) for i in range(24)])
add_sample("ep", *looped(32, normalize(ep_c, 0.9), attack=normalize(ep_a, 0.95) * 0.95, reps=2))
bell_a = np.concatenate([harm(32, [1, 0, 0.4 * math.exp(-i / 8), 0.6 * math.exp(-i / 5), 0, 0, 0.3 * math.exp(-i / 3)]) for i in range(24)])
add_sample("bell", *looped(32, harm(32, [0.9]), attack=normalize(bell_a, 0.95), reps=2))
tan = harm(64, [1 / k ** 0.5 * (1.8 if 7 <= k <= 13 else 1) for k in range(1, 28)])
add_sample("tanpura", *looped(64, normalize(tan, 0.9), reps=2))
# "oo" choir: harmonics shaped by two formants
f1, f2 = 3.5, 9.0
ch = harm(64, [math.exp(-((k - f1) / 1.6) ** 2) + 0.5 * math.exp(-((k - f2) / 2.5) ** 2) + 0.1 / k for k in range(1, 20)])
add_sample("choir", *looped(64, normalize(ch, 0.9), reps=2))

# drums and percussion (one-shots)
def env(n, tau):
    return np.exp(-np.arange(n) / tau)


SR = 12000
n = int(SR * 0.22)
t = np.arange(n) / SR
f = 48 + 110 * np.exp(-t * 28)
kick = np.sin(2 * np.pi * np.cumsum(f) / SR) * env(n, SR * 0.09) + rng.uniform(-1, 1, n) * env(n, 40) * 0.4
add_sample("kick", normalize(soft_clip(kick, 1.8), 0.97))
n = int(SR * 0.16)
sn = rng.uniform(-1, 1, n) * env(n, SR * 0.045) + 0.6 * np.sin(2 * np.pi * 190 * np.arange(n) / SR) * env(n, SR * 0.03)
sn = np.convolve(sn, [0.5, 0.5], "same")
add_sample("snare", normalize(sn, 0.9))
SRH = 16000
n = int(SRH * 0.05)
h = rng.uniform(-1, 1, n)
h = np.diff(np.concatenate([[0], h])) * env(n, SRH * 0.012)
add_sample("hat", normalize(h, 0.6))
n = int(SR * 0.25)
tt = np.arange(n) / SR
na = sum(a * np.sin(2 * np.pi * 420 * k * tt) for k, a in ((1, 1), (2, 0.6), (3, 0.45), (4, 0.25)))
na = na * env(n, SR * 0.07) + rng.uniform(-1, 1, n) * env(n, 30) * 0.5
add_sample("tabla_na", normalize(na, 0.9))
SRG = 8000
n = int(SRG * 0.3)
tg = np.arange(n) / SRG
fg = 85 + 60 * (1 - np.exp(-tg * 9))
ge = np.sin(2 * np.pi * np.cumsum(fg) / SRG) * env(n, SRG * 0.11) + 0.2 * np.sin(4 * np.pi * np.cumsum(fg) / SRG) * env(n, SRG * 0.05)
add_sample("tabla_ge", normalize(ge, 0.95))

# sound effect samples
SRD = 8000
n = int(SRD * 0.12)
dirt = np.convolve(rng.uniform(-1, 1, n), np.ones(4) / 4, "same") * env(n, SRD * 0.03)
dirt += 0.7 * np.sin(2 * np.pi * np.cumsum(90 + 60 * env(n, 200)) / SRD) * env(n, SRD * 0.035)
add_sample("dirt", normalize(dirt, 0.95))
n = int(SRD * 0.3)
spl = rng.uniform(-1, 1, n)
spl = np.convolve(spl, np.ones(2) / 2, "same") * (np.minimum(1, np.arange(n) / 120)) * env(n, SRD * 0.08)
spl *= 1 + 0.5 * np.sin(2 * np.pi * 23 * np.arange(n) / SRD)
add_sample("splash", normalize(spl, 0.85))
SRC = 10000
n = int(SRC * 0.1)
chop = (np.sin(2 * np.pi * 380 * np.arange(n) / SRC) + 0.5 * np.sin(2 * np.pi * 820 * np.arange(n) / SRC)) * env(n, SRC * 0.018)
chop += rng.uniform(-1, 1, n) * env(n, 60) * 0.8
add_sample("chop", normalize(chop, 0.95))
SRK = 16000
n = int(SRK * 0.18)
tk = np.arange(n) / SRK
clink = sum(a * np.sin(2 * np.pi * fq * tk) * env(n, SRK * d) for fq, a, d in ((1850, 1, 0.05), (2930, 0.7, 0.03), (4400, 0.5, 0.02), (5300, 0.3, 0.012)))
clink += rng.uniform(-1, 1, n) * env(n, 40) * 0.6
add_sample("clink", normalize(clink, 0.9))
n = int(SRD * 0.08)
cr = rng.uniform(-1, 1, n) * (rng.uniform(0, 1, n) > 0.55) * env(n, SRD * 0.025)
add_sample("crunch", normalize(cr, 0.9))
tone = harm(32, [1, 0.05])
add_sample("tone", *looped(32, normalize(tone, 0.9), reps=2))

# the guinea pig (the user's recording)
GP_SR = 10000
gp_src = os.path.join(ROOT, "audio", "guineapig.mp3")
gp_wav = os.path.join(B, "gp.wav")
subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error", "-y", "-i", gp_src, "-ac", "1",
                "-af", "highpass=f=200,lowpass=f=4800", "-ar", str(GP_SR), gp_wav], check=True)
gp, _ = readwav(gp_wav)
gp = gp[int(GP_SR * 0.10):int(GP_SR * 1.16)]
gp = normalize(gp, 1.0)
f = int(GP_SR * 0.01)
gp[:f] *= np.linspace(0, 1, f)
gp[-f * 4:] *= np.linspace(1, 0, f * 4)
gp = soft_clip(gp, 1.3) * 0.97
add_sample("guineapig", gp)
GP_TICKS = int(len(gp) / GP_SR * 100) + 2

pickle.dump(_cache, open(_cache_fn, "wb"))

# ------------------------------------------------------------------ instruments
I_BANJO = inst("banjo", "banjo", adsr(15, 5, 2, 15), 0)
I_GUITAR = inst("guitar", "guitar", adsr(15, 4, 3, 12), -12)
I_FIDDLE = inst("fiddle", "fiddle", adsr(11, 6, 6, 3), -12)
I_UBASS = inst("ubass", "ubass", adsr(15, 5, 3, 13), -12)
I_EP = inst("ep", "ep", adsr(15, 3, 4, 9), 0)
I_PAD = inst("pad", "pad", adsr(6, 2, 6, 2), -12)
I_SUB = inst("sub", "sub", adsr(15, 2, 5, 9), -12)
I_KICK = inst("kick", "kick", adsr(15, 7, 7, 0), oneshot_j(12000))
I_SNARE = inst("snare", "snare", adsr(15, 7, 7, 0), oneshot_j(12000))
I_HAT = inst("hat", "hat", adsr(15, 7, 7, 0), oneshot_j(16000))
I_SITAR = inst("sitar", "sitar", adsr(15, 2, 4, 9), 0)
I_NA = inst("tabla_na", "tabla_na", adsr(15, 7, 7, 0), oneshot_j(12000))
I_GE = inst("tabla_ge", "tabla_ge", adsr(15, 7, 7, 0), oneshot_j(8000))
I_TANPURA = inst("tanpura", "tanpura", adsr(7, 1, 6, 4), -12)
I_FLUTE = inst("flute", "flute", adsr(9, 4, 6, 3), 0)
I_CHOIR = inst("choir", "choir", adsr(5, 2, 6, 2), -12)
I_BELL = inst("bell", "bell", adsr(15, 2, 3, 6), 0)
I_PLUCK = inst("pluck", "banjo", adsr(15, 6, 1, 17), 0)       # muted banjo chop / bedroom-pop pluck
I_STAB = inst("ep_stab", "ep", adsr(15, 6, 2, 16), 0)          # short EP for syncopated chords
INST_J = [i[4] for i in INST]

# ------------------------------------------------------------------ chords
QUAL = {"": (0, 4, 7), "m": (0, 3, 7), "7": (0, 4, 7, 10), "maj7": (0, 4, 7, 11), "m7": (0, 3, 7, 10),
        "m9": (0, 3, 7, 10, 14), "maj9": (0, 4, 7, 11, 14), "sus": (0, 5, 7), "sus2": (0, 2, 7), "6": (0, 4, 7, 9),
        "dim": (0, 3, 6), "add9": (0, 4, 7, 14), "m6": (0, 3, 7, 9), "13": (0, 4, 10, 14, 21)}


def chord(name, octave=3):
    i = 1
    if len(name) > 1 and name[1] in "#b":
        i = 2
    root = midi(name[:i] + str(octave))
    return [root + iv for iv in QUAL[name[i:]]]


# ------------------------------------------------------------------ song assembly
class Chan:
    def __init__(self, song, T):
        self.song, self.T = song, T
        self.head = []
        self.bars = []
        self.cur = []
        self.inst_now = None
        self.ticks = 0

    def _b(self, *bs):
        self.cur.extend(bs)

    # header (once per loop)
    def setup(self, inst_, vol=100, pan=64):
        vol = max(1, min(127, round(vol * self.song.gain)))
        self.head += [0xE0, inst_, 0xE1, vol, 0xE2, pan]
        self.inst_now = inst_
        return self

    def inst(self, i):
        if i != self.inst_now:
            self._b(0xE0, i)
            self.inst_now = i

    def vol(self, v):
        self._b(0xE1, v)

    def pan(self, p):
        self._b(0xE2, p)

    def bend(self, s):
        self._b(0xE3, s & 0xFF)

    def _len(self, ticks, first):
        assert ticks > 0, (self.song.name, first)
        self.ticks += ticks
        out = [first, min(ticks, 255)]
        ticks -= 255
        while ticks > 0:
            out += [0x61, min(ticks, 255)]
            ticks -= 255
        return out

    def note(self, m, s16):
        ticks = round(s16 * self.T)
        n = (midi(m) if isinstance(m, str) else m) - 24
        k = n - INST_J[self.inst_now]
        assert 0 <= k < len(PITCH), (self.song.name, m, self.inst_now, k)
        b = self._len(ticks, n)
        self.cur.extend(b)

    def rest(self, s16):
        ticks = round(s16 * self.T)
        if ticks:
            self.cur.extend(self._len(ticks, 0x60))

    def tie(self, s16):
        self.cur.extend(self._len(round(s16 * self.T), 0x61))

    def ticks_rest(self, t):
        if t:
            self.cur.extend(self._len(t, 0x60))

    def ticks_note(self, m, t):
        n = (midi(m) if isinstance(m, str) else m) - 24
        assert 0 <= n - INST_J[self.inst_now] < len(PITCH), (self.song.name, m)
        self.cur.extend(self._len(t, n))

    def bar(self):
        self.bars.append(bytes(self.cur))
        self.cur = []

    def mel(self, text):
        """'G4/2 A4/2 r/4 t/4 s-2 Db4/4 |'  notes/lengths in sixteenths, r rest, t tie, s bend, | bar line"""
        for tok in text.replace("|", " | ").split():
            if tok == "|":
                self.bar()
            elif tok[0] == "s" and tok[1] in "+-":
                self.bend(int(tok[1:]))
            elif tok[0] == "r":
                self.rest(float(tok.split("/")[1]))
            elif tok[0] == "t":
                self.tie(float(tok.split("/")[1]))
            else:
                m, l = tok.split("/")
                self.note(m, float(l))
        if self.cur:
            self.bar()

    def compile(self):
        """header + bars; identical bars become shared patterns (called with a repeat count)."""
        assert not self.cur
        counts = {}
        for b in self.bars:
            counts[b] = counts.get(b, 0) + 1
        out = list(self.head)
        i = 0
        while i < len(self.bars):
            b = self.bars[i]
            j = i
            while j < len(self.bars) and self.bars[j] == b:
                j += 1
            run = j - i
            if (counts[b] > 1 or run > 1) and len(b) > 4:
                while run > 0:
                    r = min(run, 255)
                    out.append(("call", b, r))
                    run -= r
            else:
                for _ in range(run):
                    out.extend(b)
            i = j
        out.append(0xFE)
        return out


class Song:
    def __init__(self, name, bpm, T, evol=0x20, efb=0x30, echo=0x3F, swing=0):
        self.name, self.T = name, T
        self.gain = GAIN.get(name, 1.0)
        self.div = round(480000 / (bpm * 4 * T))
        assert 1 <= self.div <= 255, (name, self.div)
        self.evol, self.efb, self.echo = evol, efb & 0xFF, echo
        self.ch = [Chan(self, T) for _ in range(6)]


SONGS = []
# loudness trim per song (measured from emulator renders: aim for the same level everywhere, no clipping)
GAIN = {"farm": 0.85, "meadow": 0.8, "town": 0.62, "lake": 0.64, "beach": 0.68, "busstop": 0.77, "mountain": 0.85,
        "desert": 0.77, "mine": 0.94, "indoor": 0.75, "quikstop": 1.5, "brawler": 0.72, "oldies": 0.7}


def song(*a, **k):
    s = Song(*a, **k)
    SONGS.append(s)
    return s


def per_bar(ch, chords, fn, bars_len=16):
    for c in chords:
        fn(ch, c)
        ch.bar()


# ---------- accompaniment helpers
def roll(ch, c, len16=16, base=3, pattern=(0, 1, 3, 0, 1, 3, 0, 1)):
    tones = chord(c, base)
    tones = [tones[0], tones[1] + 12 if tones[1] < tones[0] + 5 else tones[1], tones[2], tones[0] + 12]
    k = 0
    for i in range(int(len16)):
        ch.note(tones[pattern[k % len(pattern)]] + 12, 1)
        k += 1


def boomchuck(ch, c, len16=16):
    t = chord(c, 2)
    root, fifth = t[0], t[2] if t[2] - 12 < t[0] else t[2] - 12
    mid = chord(c, 3)
    for b in range(int(len16) // 4):
        bass = root if b % 2 == 0 else fifth
        ch.note(bass + 12, 2)
        ch.note(mid[1] + 12 if b % 2 == 0 else mid[2], 2)


def bass_rf(ch, c, len16=16, walk_to=None):
    t = chord(c, 2)
    ch.note(t[0], 8)
    ch.note(t[2] if t[2] < t[0] + 12 else t[2] - 12, 8)


def chop(ch, c, len16=16):
    t = chord(c, 4)
    for b in range(int(len16) // 4):
        ch.rest(2)
        ch.note(t[(b % 2) + 1], 1)
        ch.rest(1)


def drums_line(ch, pattern, T16=1.0):
    """pattern: string, one char per sixteenth: k kick, s snare, h hat, x kick+hat (kick), . rest
       o open hat (longer), r = hat roll (two 32nds)"""
    insts = {"k": I_KICK, "s": I_SNARE, "h": I_HAT, "o": I_HAT}
    i = 0
    T = ch.T
    while i < len(pattern):
        c = pattern[i]
        j = i + 1
        while j < len(pattern) and pattern[j] == ".":
            j += 1
        span = (j - i) * T
        if c == ".":
            ch.ticks_rest(span)
        elif c == "r":
            ch.inst(I_HAT)
            a = T // 2
            ch.ticks_note(60, a)
            ch.ticks_note(60, T - a)
            if span > T:
                ch.ticks_rest(span - T)
        elif c == "t":   # hat triplet roll inside one sixteenth
            ch.inst(I_HAT)
            a = T // 3
            ch.ticks_note(60, a)
            ch.ticks_note(60, a)
            ch.ticks_note(60, T - 2 * a)
            if span > T:
                ch.ticks_rest(span - T)
        else:
            ch.inst(insts[c])
            ch.ticks_note(60 if c != "o" else 58, span)
        i = j


# ================================================================== the songs
# --- 0 farm: "Holler Morning" - bluegrass chiptune, G major
s = song("farm", 104, 6, evol=0x18, efb=0x20, echo=0b100001)
mel, ban, gtr, bas, mnd, drm = s.ch
mel.setup(I_FIDDLE, 92, 70)
ban.setup(I_BANJO, 62, 96)
gtr.setup(I_GUITAR, 74, 40)
bas.setup(I_UBASS, 100, 64)
mnd.setup(I_PLUCK, 46, 30)
drm.setup(I_HAT, 70, 64)
A1 = "D4/2 G4/2 B4/4 A4/2 G4/2 B4/4 | D5/4 B4/2 G4/2 A4/4 B4/4 | C5/4 E5/2 D5/2 C5/4 B4/2 A4/2 | B4/2 A4/2 G4/4 D4/4 G4/4 | " \
     "D4/2 G4/2 B4/4 D5/2 E5/2 D5/4 | B4/2 D5/2 G5/4 F#5/2 E5/2 D5/4 |"
A_end1 = "A4/4 B4/2 C5/2 D5/4 F#4/4 | A4/4 F#4/2 E4/2 D4/8 |"
A_end2 = "A4/2 B4/2 C5/4 B4/2 A4/2 F#4/4 | G4/8 r/4 D4/4 |"
Bm = "E5/4 D5/2 B4/2 G4/4 B4/4 | E5/2 F#5/2 G5/4 F#5/2 E5/2 D5/4 | E5/4 C5/4 G4/4 C5/4 | D5/6 B4/2 G4/8 | " \
     "A4/2 C5/2 E5/4 D5/2 C5/2 A4/4 | F#4/2 A4/2 D5/4 C5/2 A4/2 F#4/4 | G4/2 B4/2 D5/4 E5/2 D5/2 B4/4 | G4/8 r/4 D4/4 |"
mel.mel(A1 + A_end1 + A1 + A_end2 + Bm + A1 + A_end2)
CA1 = ["G", "G", "C", "G", "G", "G", "D", "D"]
CA2 = ["G", "G", "C", "G", "G", "G", "D", "G"]
CB = ["Em", "Em", "C", "G", "Am", "D", "G", "G"]
FORM = CA1 + CA2 + CB + CA2
per_bar(ban, FORM, lambda c, x: roll(c, x))
per_bar(gtr, FORM, lambda c, x: boomchuck(c, x))
per_bar(bas, FORM, lambda c, x: bass_rf(c, x))
per_bar(mnd, FORM, lambda c, x: chop(c, x))
for i, c in enumerate(FORM):
    drums_line(drm, "h.h.s.h.h.h.s.hh" if i % 4 != 3 else "h.h.s.h.h.s.s.ss")
    drm.bar()

# --- 1 meadow: gentle bluegrass waltz, D major, 3/4
s = song("meadow", 84, 8, evol=0x28, efb=0x40, echo=0b011011)
mel, gtr, bas, ban, flu, _ = s.ch
mel.setup(I_FIDDLE, 84, 60)
gtr.setup(I_GUITAR, 70, 40)
bas.setup(I_UBASS, 92, 64)
ban.setup(I_BANJO, 40, 100)
flu.setup(I_FLUTE, 40, 84)
mel.mel("F#4/4 A4/4 D5/4 | C#5/2 D5/2 E5/4 D5/4 | B4/8 G4/4 | A4/12 | F#4/4 A4/4 D5/4 | F#5/6 E5/2 D5/4 | "
        "E5/4 G#4/4 B4/4 | A4/8 r/4 | F#4/4 A4/4 D5/4 | F#5/4 E5/4 D5/4 | G5/6 F#5/2 E5/2 D5/2 | F#5/12 | "
        "E5/4 D5/4 B4/4 | C#5/4 E5/4 A4/4 | D5/12 | t/8 r/4 |")
CW = ["D", "D", "G", "D", "D", "Bm", "E7", "A", "D", "D", "G", "D", "G", "A", "D", "D"]
for c in CW:
    t = chord(c, 3)
    gtr.note(t[0] - 12 + 12, 4)
    gtr.note(t[1] + 12 if t[1] < 60 else t[1], 4)
    gtr.note(t[2], 4)
    gtr.bar()
    bas.note(chord(c, 2)[0], 8)
    bas.note(chord(c, 2)[2], 4)
    bas.bar()
    tt = chord(c, 4)
    for k in (0, 1, 2, 1, 2, 3 % len(tt)):
        ban.note(tt[k] + (12 if k == 0 else 0), 2)
    ban.bar()
    flu.note(chord(c, 4)[1], 12)
    flu.bar()

# --- 2 town: bedroom pop, C major-ish (Fmaj7 Em7 Dm7 Cmaj7)
s = song("town", 86, 6, evol=0x24, efb=0x38, echo=0b100111)
lead, epa, pad_, bas, drm, hat = s.ch
lead.setup(I_FLUTE, 78, 74)
epa.setup(I_EP, 64, 50)
pad_.setup(I_PAD, 34, 80)
bas.setup(I_SUB, 64, 64)
drm.setup(I_KICK, 86, 64)
hat.setup(I_HAT, 60, 84)
TP = ["Fmaj7", "Em7", "Dm7", "Cmaj7"] * 2 + ["Am7", "Dm7", "G7", "Cmaj7", "Am7", "Dm7", "Fmaj7", "G7"] + ["Fmaj7", "Em7", "Dm7", "Cmaj7"]
lead.mel("r/4 E5/2 G5/2 A5/4 G5/2 E5/2 | D5/6 B4/2 r/8 | r/4 C5/2 D5/2 F5/4 E5/2 D5/2 | E5/12 r/4 | "
         "r/2 A5/2 G5/2 E5/2 C5/4 D5/4 | E5/4 D5/2 B4/2 G4/8 | A4/4 C5/4 D5/4 F5/4 | E5/16 | "
         "C6/4 B5/2 A5/2 G5/4 E5/4 | F5/6 E5/2 D5/8 | r/2 D5/2 G5/2 B5/2 D6/4 C6/2 B5/2 | G5/16 | "
         "A5/2 G5/2 E5/4 C5/4 E5/4 | F5/4 A5/4 D6/8 | C6/4 A5/2 F5/2 A5/4 G5/4 | t/8 r/8 | "
         "r/16 | r/16 | r/16 | r/16 |")
for c in TP:
    t = chord(c, 4)
    seq = [t[0], t[2], t[1] + 12, t[3], t[2], t[1] + 12, t[3] + 12, t[2]]
    for v in seq:
        epa.note(v, 2)
    epa.bar()
    pad_.note(chord(c, 3)[1] + 12, 8)
    pad_.note(chord(c, 3)[3], 8)
    pad_.bar()
    r = chord(c, 2)[0]
    bas.note(r, 6)
    bas.note(r, 2)
    bas.rest(2)
    bas.note(r + 12, 2)
    bas.note(r, 4)
    bas.bar()
    drums_line(drm, "k.....k.s.......")
    drm.bar()
    drums_line(hat, "h.h.hhh.h.h.h.hr")
    hat.bar()

# --- 3 lake: ambient bedroom pop, Eb
s = song("lake", 70, 8, evol=0x34, efb=0x50, echo=0b111111)
bell, padl, padr, sub_, ep, _ = s.ch
bell.setup(I_BELL, 70, 70)
padl.setup(I_PAD, 36, 44)
padr.setup(I_CHOIR, 40, 84)
sub_.setup(I_SUB, 70, 64)
ep.setup(I_EP, 44, 56)
LP = ["Ebmaj7", "Gm7", "Abmaj7", "Bbsus"]
bell.mel("G5/8 Bb5/8 | r/16 | D6/12 C6/4 | Bb5/16 | C6/8 Eb6/8 | r/16 | D6/16 | t/8 r/8 |"
         "Bb5/4 G5/4 Bb5/8 | r/16 | D6/4 C6/4 Bb5/8 | G5/16 | Ab5/8 C6/8 | Eb6/16 | F5/16 | t/16 |")
for c in LP * 2:
    t = chord(c, 3)
    padl.note(t[0] + 12, 32)
    padl.bar()
    padl.bar() if False else None
    padr.note(t[1] + 12, 32)
    padr.bar()
    sub_.note(chord(c, 2)[0], 12)
    sub_.note(chord(c, 2)[0], 4)
    sub_.rest(16)
    sub_.bar()
    tt = chord(c, 4)
    for v in (tt[0], tt[1], tt[2], tt[-1], tt[2], tt[1], tt[2], tt[-1]):
        ep.note(v, 4)
    ep.bar()
# the pads/sub bars above are 2 bars long: the bell's bars are 1 bar, but every voice loops on its own

# --- 4 beach: vaporwave (slowed smooth jazz), Ab
s = song("beach", 76, 7, evol=0x30, efb=0x48, echo=0b110111)
sax, ep1, ep2, bas, drm, hat = s.ch
sax.setup(I_FIDDLE, 70, 60)
ep1.setup(I_EP, 58, 40)
ep2.setup(I_EP, 52, 92)
bas.setup(I_SUB, 64, 64)
drm.setup(I_KICK, 84, 64)
hat.setup(I_HAT, 50, 70)
VP = ["Fm9", "Bbm9", "Ebmaj9", "Abmaj7"]
sax.mel("s-1 C5/6 Eb5/2 F5/8 | s-2 Ab5/12 G5/2 F5/2 | Eb5/4 s-1 G5/4 Bb5/8 | s-3 C6/16 | "
        "r/4 Ab5/2 G5/2 F5/4 Eb5/4 | s-2 F5/8 Db5/8 | Eb5/2 F5/2 G5/4 s-1 Bb5/8 | s-2 Ab5/16 |")
for c in VP * 2:
    t = chord(c, 4)
    ep1.bend(-1)
    ep1.note(t[1], 6)
    ep1.note(t[1], 10)
    ep1.bar()
    ep2.bend(-1)
    ep2.note(t[3] if len(t) > 3 else t[2], 6)
    ep2.note(t[-1] if t[-1] < 84 else t[-1] - 12, 10)
    ep2.bar()
    r = chord(c, 2)[0]
    bas.note(r, 10)
    bas.bend(-3)
    bas.note(r + 7, 6)
    bas.bar()
    drums_line(drm, "k.......s.....k.")
    drm.bar()
    drums_line(hat, "..h...h...h...hh")
    hat.bar()

# --- 5 bus stop: experimental vaporwave cloud rap, A minor (70 bpm, trap hats)
s = song("busstop", 70, 7, evol=0x2C, efb=0x58, echo=0b011101)
bel, cho, b808, kik, hat, snr = s.ch
bel.setup(I_BELL, 66, 88)
cho.setup(I_CHOIR, 44, 40)
b808.setup(I_SUB, 70, 64)
kik.setup(I_KICK, 84, 64)
hat.setup(I_HAT, 60, 76)
snr.setup(I_SNARE, 84, 60)
CP = ["Am", "F", "C", "E"]
for k, c in enumerate(CP * 4):
    t = chord(c, 5)
    if k < 8:
        for v in (t[0], t[2], t[1], t[2], t[0] + 12, t[2], t[1], t[2]):
            bel.note(v, 2)
    else:
        bel.note(t[0] + 12, 6)
        bel.note(t[2], 2)
        bel.rest(4)
        bel.bend(-2)
        bel.note(t[1], 4)
    bel.bar()
    cho.note(chord(c, 3)[1] + 12, 16)
    cho.bar()
    r = chord(c, 2)[0]
    b808.note(r, 6)
    b808.bend(-4)
    b808.note(r + 12, 4)
    b808.note(r, 6)
    b808.bar()
    drums_line(kik, "k.........k.....")
    kik.bar()
    drums_line(snr, "........s.......")
    snr.bar()
    drums_line(hat, "h.h.h.hrh.h.t.h." if k < 8 else "o...h.h.o...ttth")
    hat.bar()

# --- 6 mountain: fast bluegrass, A major
s = song("mountain", 126, 5, evol=0x14, efb=0x18, echo=0b000001)
mel, ban, gtr, bas, mnd, drm = s.ch
mel.setup(I_FIDDLE, 88, 74)
ban.setup(I_BANJO, 66, 30)
gtr.setup(I_GUITAR, 72, 100)
bas.setup(I_UBASS, 100, 64)
mnd.setup(I_PLUCK, 44, 84)
drm.setup(I_SNARE, 40, 64)
mel.mel("E5/8 C#5/4 A4/4 | B4/4 C#5/4 E5/8 | F#5/8 E5/4 D5/4 | C#5/16 | E5/8 C#5/4 A4/4 | B4/4 C#5/4 D5/4 E5/4 | "
        "B4/16 | t/8 r/8 | A5/8 E5/4 C#5/4 | B4/4 C#5/4 E5/8 | F#5/4 A5/4 F#5/4 D5/4 | F#5/16 | "
        "E5/4 C#5/4 A4/4 C#5/4 | B4/4 G#4/4 E4/8 | A4/16 | r/16 |")
CM = ["A", "A", "D", "A", "A", "A", "E", "E", "A", "A", "D", "D", "A", "E", "A", "A"]
per_bar(ban, CM, lambda c, x: roll(c, x, pattern=(0, 1, 3, 0, 2, 3, 0, 1)))
per_bar(gtr, CM, lambda c, x: boomchuck(c, x))
per_bar(bas, CM, lambda c, x: bass_rf(c, x))
per_bar(mnd, CM, lambda c, x: chop(c, x))
for c in CM:
    drums_line(drm, "....s.......s...")
    drm.bar()

# --- 7 desert: vaporwave cloud rap, D phrygian
s = song("desert", 66, 8, evol=0x30, efb=0x60, echo=0b011111)
mal, cho, b808, epv, kik, hat = s.ch
mal.setup(I_BELL, 64, 96)
cho.setup(I_CHOIR, 42, 30)
b808.setup(I_SUB, 70, 64)
epv.setup(I_EP, 46, 56)
kik.setup(I_KICK, 100, 64)
hat.setup(I_HAT, 54, 70)
DP_ = ["Dm", "Eb", "Dm", "C"]
mal.mel("D6/2 r/2 A5/2 r/2 Bb5/4 A5/4 | F5/8 G5/4 Eb5/4 | D5/2 r/2 F5/2 r/2 A5/4 Bb5/2 A5/2 | C6/8 Bb5/8 |"
        "r/16 | r/16 | r/16 | r/16 |"
        "A5/4 Bb5/4 A5/4 G5/4 | F5/4 Eb5/4 D5/8 | r/4 D6/2 C6/2 Bb5/4 A5/4 | s-2 G5/16 |"
        "r/16 | r/16 | D5/4 Eb5/4 F5/4 G5/4 | A5/16 |")
for c in DP_ * 4:
    cho.note(chord(c, 3)[0] + 12, 16)
    cho.bar()
    r = chord(c, 2)[0]
    b808.note(r, 8)
    b808.bend(5)
    b808.note(r, 4)
    b808.bend(-6)
    b808.note(r + 12, 4)
    b808.bar()
    t = chord(c, 4)
    epv.bend(-2)
    epv.note(t[1], 16)
    epv.bar()
    drums_line(kik, "k.....k...k.....")
    drums_line(kik, "") if False else None
    kik.bar()
    drums_line(hat, "h.h.r.h.h.ttt.s.")
    hat.bar()

# --- 8 mine: dark ambient cloud rap, C minor
s = song("mine", 60, 8, evol=0x34, efb=0x60, echo=0b111110)
sub_, cho, bel, kik, snr, _ = s.ch
sub_.setup(I_SUB, 60, 64)
cho.setup(I_CHOIR, 50, 50)
bel.setup(I_BELL, 52, 90)
kik.setup(I_KICK, 92, 64)
snr.setup(I_SNARE, 58, 40)
for c, b in (("Cm", "G5 Ab5"), ("Ab", "Eb6 D6"), ("Fm", "C6 B5"), ("G", "D6 Eb6"),
             ("Cm", "C5 Db5"), ("Db", "Ab5 G5"), ("Fm", "F5 E5"), ("G", "B4 C5")):
    sub_.note(chord(c, 2)[0], 12)
    sub_.bend(-2)
    sub_.note(chord(c, 2)[0], 4)
    sub_.bar()
    cho.note(chord(c, 3)[0], 8)
    cho.note(chord(c, 3)[1], 8)
    cho.bar()
    x, y = b.split()
    bel.rest(4)
    bel.note(x, 2)
    bel.note(y, 6)
    bel.rest(4)
    bel.bar()
    drums_line(kik, "k...........k...")
    kik.bar()
    drums_line(snr, "........s.......")
    snr.bar()

# --- 9 indoors: slow ambient melody, F
s = song("indoor", 64, 8, evol=0x30, efb=0x50, echo=0b001111)
flu, pad_, ep, bas, _, _ = s.ch
flu.setup(I_FLUTE, 70, 64)
pad_.setup(I_PAD, 32, 44)
ep.setup(I_EP, 40, 84)
bas.setup(I_SUB, 60, 64)
IP = ["Fmaj7", "Am7", "Bbmaj7", "C6"]
flu.mel("A5/8 C6/8 | E5/12 r/4 | D5/4 F5/4 A5/8 | G5/16 | A5/4 G5/4 F5/8 | E5/8 C5/8 | D5/4 E5/4 F5/8 | G5/12 r/4 |"
        "r/16 | C6/4 B5/4 A5/8 | F5/8 D5/8 | E5/16 | F5/4 A5/4 C6/8 | E6/8 C6/8 | Bb5/4 A5/4 G5/4 E5/4 | F5/16 |")
for c in IP * 4:
    pad_.note(chord(c, 3)[1] + 12, 16)
    pad_.bar()
    t = chord(c, 4)
    for v in (t[0], t[2], t[3], t[2]):
        ep.note(v, 4)
    ep.bar()
    bas.note(chord(c, 2)[0], 16)
    bas.bar()

# --- 10 Quik Stop (Austin's store): raag Bhairav, teentaal, sitar over tanpura
s = song("quikstop", 84, 6, evol=0x22, efb=0x40, echo=0b000011)
sit, tan_, tan2, ge, na, chk = s.ch
sit.setup(I_SITAR, 104, 70)
tan_.setup(I_TANPURA, 46, 40)
tan2.setup(I_TANPURA, 28, 90)
ge.setup(I_GE, 70, 56)
na.setup(I_NA, 56, 72)
chk.setup(I_PLUCK, 26, 100)
sit.mel("C4/4 s-2 Db4/4 C4/8 | E4/4 F4/4 G4/8 | s-2 Ab4/6 G4/2 F4/4 E4/4 | F4/4 E4/4 s-2 Db4/4 C4/4 | "
        "G4/4 Ab4/4 B4/4 C5/4 | s-2 Db5/6 C5/2 B4/4 Ab4/4 | G4/4 Ab4/2 G4/2 F4/4 E4/4 | s-2 Db4/4 C4/12 | "
        "C5/2 B4/2 C5/4 Db5/4 C5/4 | B4/2 Ab4/2 G4/4 Ab4/2 G4/2 F4/4 | E4/2 F4/2 G4/4 Ab4/4 B4/4 | C5/16 | "
        "Ab4/4 G4/4 F4/4 E4/4 | F4/2 E4/2 s-2 Db4/4 E4/4 F4/4 | G4/2 F4/2 E4/4 s-2 Db4/4 C4/4 | C4/16 |")
for i in range(16):
    tan_.note("G3", 4)
    tan_.note("C4", 4)
    tan_.note("C4", 4)
    tan_.note("C3", 4)
    tan_.bar()
    tan2.note("C3", 16)
    tan2.bar()
# teentaal: dha dhin dhin dha | dha dhin dhin dha | dha tin tin ta | ta dhin dhin dha  (one bol per beat)
THEKA = ["dha", "dhin", "dhin", "dha", "dha", "dhin", "dhin", "dha", "dha", "tin", "tin", "ta", "ta", "dhin", "dhin", "dha"]
for rep in range(4):
    for bar_ in range(4):
        bols = THEKA[bar_ * 4:bar_ * 4 + 4]
        for j, bol in enumerate(bols):
            low = bol in ("dha", "dhin")
            if low:
                ge.note("C4", 4)
            else:
                ge.rest(4)
            fill = (rep == 3 and bar_ == 3 and j >= 2)
            if fill:     # tirakita
                for k in range(4):
                    na.note("C4" if k % 2 == 0 else "D4", 1)
            elif bol in ("dhin", "tin"):
                na.note("D4", 2)
                na.note("C4", 2)
            else:
                na.note("C4", 4)
        ge.bar()
        na.bar()
for i in range(16):
    chk.rest(2)
    chk.note("C5", 2)
    chk.rest(2)
    chk.note("C6", 2)
    chk.rest(2)
    chk.note("C5", 2)
    chk.rest(4)
    chk.bar()

# --- 11 Dirt Road Brawler: banjo shred over trap drums, E minor
s = song("brawler", 140, 4, evol=0x14, efb=0x20, echo=0b000010)
ban, fid, bas, kik, snr, hat = s.ch
ban.setup(I_BANJO, 70, 60)
fid.setup(I_FIDDLE, 80, 74)
bas.setup(I_SUB, 70, 64)
kik.setup(I_KICK, 88, 64)
snr.setup(I_SNARE, 90, 64)
hat.setup(I_HAT, 54, 84)
BP = ["Em", "C", "D", "B7"] * 2
per_bar(ban, BP, lambda c, x: roll(c, x, pattern=(0, 1, 2, 3, 2, 1, 0, 2)))
fid.mel("E5/4 G5/4 B5/4 A5/2 G5/2 | E5/8 C5/8 | D5/4 F#5/4 A5/4 G5/2 F#5/2 | D#5/16 | "
        "E5/2 E5/2 G5/2 E5/2 B5/4 A5/4 | G5/4 E5/4 C5/8 | D5/2 E5/2 F#5/2 A5/2 G5/4 F#5/4 | B4/16 |")
for c in BP:
    r = chord(c, 2)[0]
    bas.note(r, 3)
    bas.note(r, 3)
    bas.rest(2)
    bas.note(r + 12, 2)
    bas.note(r, 6)
    bas.bar()
    drums_line(kik, "k..k......k..k..")
    kik.bar()
    drums_line(snr, "....s.......s...")
    snr.bar()
    drums_line(hat, "hhhrhhhhhhrhhhth")
    hat.bar()

# --- 13 oldies: the Goodwill store radio, golden oldies into pop rock, C (doo-wop I-vi-IV-V, then a rock chorus)
s = song("oldies", 132, 5, evol=0x1C, efb=0x28, echo=0b010110)
gtr, pno, ooh, bas, kik, hat = s.ch
gtr.setup(I_GUITAR, 76, 70)
pno.setup(I_STAB, 56, 44)
ooh.setup(I_CHOIR, 38, 88)
bas.setup(I_UBASS, 80, 64)
kik.setup(I_KICK, 84, 64)
hat.setup(I_HAT, 52, 80)
OP = ["C", "Am", "F", "G"] * 2 + ["F", "G", "C", "Am", "F", "G", "C", "C"]
gtr.mel("E5/4 G5/4 A5/2 G5/2 E5/4 | C6/6 A5/2 G5/8 | A5/4 F5/2 A5/2 C6/4 A5/4 | B5/8 G5/4 D5/4 | "
        "E5/2 E5/2 G5/4 C6/8 | A5/4 C6/4 E6/4 C6/4 | D6/4 C6/2 A5/2 F5/4 A5/4 | G5/12 r/4 | "
        "A5/2 A5/2 A5/4 G5/2 F5/2 A5/4 | B5/4 D6/4 B5/4 G5/4 | C6/6 B5/2 A5/4 G5/4 | E5/8 A5/8 | "
        "F5/4 A5/4 C6/4 D6/4 | D6/4 B5/4 G5/4 B5/4 | C6/16 | r/8 G5/2 A5/2 B5/4 |")
for k, c in enumerate(OP):
    t = chord(c, 4)
    # piano: pumping eighth-note chords, the 50s way (root/third/fifth rotating on top)
    for i in range(8):
        pno.note(t[(0, 1, 2, 1)[i % 4]] if t[0] < 72 else t[(0, 1, 2, 1)[i % 4]] - 12, 2)
    pno.bar()
    ooh.note(chord(c, 3)[1] + 12, 16)
    ooh.bar()
    # walking upright bass: root, third, fifth, sixth
    b = chord(c, 2)
    third = b[1]
    walk = [b[0], third, b[2], b[2] + 2 if k % 2 == 0 else b[2] - 1]
    for v in walk:
        bas.note(v, 4)
    bas.bar()
    drums_line(kik, "k.....k.k.......") if k < 8 else drums_line(kik, "k...k...k...k.k.")
    kik.bar()
    drums_line(hat, "h.h.s.h.h.h.s.hh") if k < 8 else drums_line(hat, "hhhhshhhhhhhshhh")
    hat.bar()

for sg in SONGS:
    lens = {i: c.ticks for i, c in enumerate(sg.ch) if c.ticks}
    assert len(set(lens.values())) == 1, (sg.name, lens)
SONG_IDS = {s.name: i for i, s in enumerate(SONGS)}

# ------------------------------------------------------------------ sound effects
SFX = []   # (name, entry fn)


def pitch_of(note_or_raw, j=0):
    if isinstance(note_or_raw, str):
        return PITCH[midi(note_or_raw) - 24 - j]
    return note_or_raw


def raw_rate(sr_s, mult=1.0):
    return min(0x3FFF, round(4096 * sr_s / 32000 * mult))


def sfx(name, smp, pitch, slide=0, vol=100, decay=0, ticks=20, pri=3):
    SFX.append((name, ("one", SMP[smp], pitch, slide, vol, decay, ticks, pri)))


def jingle(name, smp, j, notes, vol=90, decay=3, pri=4):
    seq = []
    for m, t in notes:
        k = midi(m) - 24 - j
        assert 0 <= k < 84, (name, m)
        seq += [k, t]
    seq.append(0xFF)
    SFX.append((name, ("jingle", SMP[smp], bytes(seq), vol, decay, pri)))


sfx("MENU_MOVE", "tone", pitch_of("E6"), 0, 46, 10, 4, 1)
jingle("MENU_OK", "tone", 0, [("C6", 3), ("G6", 6)], 64, 8, 2)
jingle("MENU_BACK", "tone", 0, [("G5", 3), ("C5", 6)], 60, 8, 2)
sfx("ERROR", "pad", pitch_of("A2", -12), -2, 80, 4, 16, 2)
sfx("TALK", "tone", pitch_of("C6"), 4, 40, 10, 4, 1)
sfx("HOE", "dirt", raw_rate(8000), 0, 116, 0, 15, 3)
sfx("WATER", "splash", raw_rate(8000, 1.35), -6, 96, 2, 30, 3)
sfx("AXE", "chop", raw_rate(10000), 0, 124, 0, 12, 3)
sfx("PICK", "clink", raw_rate(16000), 0, 104, 0, 18, 3)
sfx("ROCK", "crunch", raw_rate(8000, 0.7), -4, 124, 2, 22, 4)
sfx("TREE_FALL", "dirt", raw_rate(8000, 0.5), -2, 127, 1, 45, 5)
sfx("HARVEST", "tone", pitch_of("C5"), 60, 92, 9, 10, 3)
sfx("PICKUP", "tone", pitch_of("G5"), 80, 84, 10, 8, 2)
sfx("PLANT", "dirt", raw_rate(8000, 1.6), 0, 70, 4, 10, 2)
jingle("COIN", "bell", 0, [("B6", 4), ("E7", 14)], 92, 4, 4)
sfx("FISH_BITE", "tone", pitch_of("A5"), -40, 104, 6, 16, 5)
jingle("FISH_CATCH", "ep", 0, [("C5", 5), ("E5", 5), ("G5", 5), ("C6", 18)], 104, 3, 5)
jingle("FISH_LOST", "ep", 0, [("E5", 6), ("C5", 6), ("A4", 16)], 96, 3, 5)
sfx("CAST", "hat", raw_rate(16000, 0.5), 30, 90, 4, 14, 3)
sfx("PLOP", "splash", raw_rate(8000, 1.9), 0, 84, 8, 10, 3)
sfx("DOOR", "chop", raw_rate(10000, 0.6), 0, 96, 4, 14, 2)
jingle("EAT", "crunch", oneshot_j(8000), [("C4", 9), ("C4", 9), ("D4", 12)], 110, 6, 3)
sfx("HIT", "kick", raw_rate(12000, 1.3), 0, 124, 3, 14, 4)
sfx("HURT", "snare", raw_rate(12000, 0.7), -8, 124, 3, 18, 5)
sfx("MONSTER_DIE", "crunch", raw_rate(8000, 0.55), -6, 124, 2, 26, 4)
jingle("LADDER", "chop", oneshot_j(10000), [("C4", 7), ("A3", 7), ("F3", 7), ("D3", 10)], 100, 4, 4)
sfx("BELL", "bell", pitch_of("C5"), 0, 110, 0, 160, 6)
jingle("FANFARE", "ep", 0, [("G5", 6), ("C6", 6), ("E6", 6), ("G6", 6), ("C7", 30)], 110, 2, 7)
jingle("SLEEP", "flute", 0, [("E5", 12), ("C5", 12), ("G4", 12), ("C5", 34)], 90, 1, 6)
sfx("GUINEAPIG", "guineapig", raw_rate(GP_SR), 0, 120, 0, GP_TICKS, 6)
jingle("HEART", "bell", 0, [("E6", 5), ("G6", 5), ("B6", 16)], 88, 4, 4)
sfx("PUNCH", "snare", raw_rate(12000, 1.2), 0, 120, 4, 10, 4)
jingle("LEVEL_UP", "bell", 0, [("C6", 5), ("E6", 5), ("G6", 5), ("C7", 5), ("E7", 24)], 100, 3, 7)
sfx("SHIP", "chop", raw_rate(10000, 1.4), 0, 100, 4, 10, 3)
SFX_IDS = {n: i for i, (n, _) in enumerate(SFX)}

# ------------------------------------------------------------------ layout
# +$000 sample directory (64 x 4), +$100 pitch table (84 x 2), +$1A8 instruments (x 4), then song table,
# sfx table, jingle data, song data, samples
blob = bytearray(0x100 + 0x100)
assert len(SAMPLES) <= 64
for k, p in enumerate(PITCH):
    blob[0x100 + k * 2:0x102 + k * 2] = bytes([p & 0xFF, p >> 8])
INST_OFF = 0x1A8
assert len(INST) * 4 <= 0x58
for k, (nm, smp, a1, a2, j) in enumerate(INST):
    blob[INST_OFF + k * 4:INST_OFF + k * 4 + 4] = bytes([smp, a1, a2, (-j) & 0xFF])
sym = {}


def here():
    return DATA_BASE + len(blob)


SONGTAB = here()
blob += bytes(2 * len(SONGS))
SFXTAB = here()
blob += bytes(8 * len(SFX))
for k, (nm, e) in enumerate(SFX):
    o = SFXTAB - DATA_BASE + k * 8
    if e[0] == "one":
        _, smp, p, sl, v, d, t, pri = e
        blob[o:o + 8] = bytes([smp, p & 0xFF, p >> 8, sl & 0xFF, v, d, t, pri])
    else:
        _, smp, seq, v, d, pri = e
        a = here()
        blob += seq
        blob[o:o + 8] = bytes([0xFF, smp, a & 0xFF, a >> 8, v, d, 0, pri])

song_bytes = {}
for si, sg in enumerate(SONGS):
    pats = {}
    chans = [c.compile() for c in sg.ch]
    for c in chans:
        for tok in c:
            if isinstance(tok, tuple):
                pats.setdefault(tok[1], None)
    start = here()
    for b in pats:
        pats[b] = here()
        blob += b + bytes([0xE5])
    hdr = here()
    blob += bytes(12) + bytes([sg.div, sg.evol, sg.efb, sg.echo])
    for ci, c in enumerate(chans):
        has_notes = any(c2.bars and any(len(bb) for bb in c2.bars) for c2 in [sg.ch[ci]])
        if not has_notes:
            continue
        a = here()
        for tok in c:
            if isinstance(tok, tuple):
                p = pats[tok[1]]
                blob += bytes([0xE4, p & 0xFF, p >> 8, tok[2]])
            else:
                blob.append(tok)
        o = hdr - DATA_BASE + ci * 2
        blob[o:o + 2] = bytes([a & 0xFF, a >> 8])
    o = SONGTAB - DATA_BASE + si * 2
    blob[o:o + 2] = bytes([hdr & 0xFF, hdr >> 8])
    song_bytes[sg.name] = here() - start

for k, (nm, data, loop) in enumerate(SAMPLES):
    a = here()
    lp = a + loop * 9 if loop is not None else a
    blob[k * 4:k * 4 + 4] = bytes([a & 0xFF, a >> 8, lp & 0xFF, lp >> 8])
    blob += data

end = here()
print("audio: %d bytes, $%04X-$%04X (echo buffer from $%04X), %d samples, %d instruments, %d songs, %d sfx"
      % (len(blob), DATA_BASE, end, ECHO_START, len(SAMPLES), len(INST), len(SONGS), len(SFX)))
print("  songs:", song_bytes)
print("  samples:", sum(len(d) for _, d, _ in SAMPLES), "bytes;", {n: len(d) for n, d, _ in SAMPLES})
if end > ECHO_START:
    sys.exit("ERROR: audio data runs into the echo buffer by %d bytes" % (end - ECHO_START))
open(os.path.join(B, "audio_data.bin"), "wb").write(blob)
with open(os.path.join(B, "audio.inc"), "w") as f:
    f.write("; generated by make_audio.py\n")
    f.write("AUDIO_DATA_BASE = $%04X\nAUDIO_DIR_PAGE = $%02X\nAUDIO_PITCH = $%04X\nAUDIO_INST = $%04X\n"
            "AUDIO_SONGS = $%04X\nAUDIO_SFXTAB = $%04X\nSFX_COUNT = %d\nECHO_PAGE = $%02X\nECHO_EDL = %d\n"
            % (DATA_BASE, DATA_BASE >> 8, DATA_BASE + 0x100, DATA_BASE + INST_OFF, SONGTAB, SFXTAB, len(SFX),
               ECHO_PAGE, ECHO_EDL))
with open(os.path.join(ROOT, "src", "sound_ids.h"), "w") as f:
    f.write("/* generated by tools/make_audio.py */\n#ifndef SOUND_IDS_H\n#define SOUND_IDS_H\n")
    for n, i in SFX_IDS.items():
        f.write("#define SFX_%s %d\n" % (n, i))
    for n, i in SONG_IDS.items():
        f.write("#define MUS_%s %d\n" % (n.upper(), i))
    f.write("#define AUDIO_DATA_BASE 0x%04X\n#endif\n" % DATA_BASE)
# a listenable check of every sample
import wave  # noqa: E402
for nm, data, loop in SAMPLES:
    d = brr_decode_all(data)
    w = wave.open(os.path.join(B, "check_%s.wav" % nm), "wb")
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(16000)
    w.writeframes((np.clip(d, -1, 1) * 32767).astype(np.int16).tobytes())
    w.close()
