"""Instrument synthesis for CONVENIENCE STORE 64's music (numpy only).  Every instrument is a short 16 kHz mono sample;
the game plays them at other pitches through libdragon's RSP mixer (rate = 16000 * note_hz / root_hz).
Joy: to change a sound edit the recipe here and run tools/gen_store_music.py; no code changes are needed in the game."""
import numpy as np
SR = 16000
TAU = 2 * np.pi
def T(d): return np.arange(int(d * SR)) / SR
def peak(x, p=0.9): return x / (np.max(np.abs(x)) + 1e-9) * p
def fft_filter(x, gain_fn):
    X = np.fft.rfft(x); f = np.fft.rfftfreq(len(x), 1.0 / SR); return np.fft.irfft(X * gain_fn(f), len(x))
def lowpass(x, fc, order=2): return fft_filter(x, lambda f: 1.0 / (1.0 + (f / fc) ** (2 * order)) ** 0.5)
def highpass(x, fc, order=2): return fft_filter(x, lambda f: 1.0 - 1.0 / (1.0 + (f / fc) ** (2 * order)) ** 0.5)
def bandpass(x, lo, hi): return highpass(lowpass(x, hi), lo)
def attack(x, ms=2.0): n = max(1, int(SR * ms / 1000)); x = x.copy(); x[:n] *= np.linspace(0, 1, n); return x
def release_fade(x, ms=6.0): n = max(1, int(SR * ms / 1000)); x = x.copy(); x[-n:] *= np.linspace(1, 0, n); return x
rng = np.random.RandomState(7)
def noise(n): return rng.uniform(-1, 1, n)

def additive(f, dur, amp_fn, tau_fn, stretch=0.0, kmax=None):
    t = T(dur); y = np.zeros_like(t); K = int((7200 if kmax is None else kmax) / f)
    for k in range(1, max(2, K + 1)):
        fk = f * k * (1.0 + stretch * k * k)
        if fk > 7600: break
        y += amp_fn(k) * np.sin(TAU * fk * t + 0.7 * k) * np.exp(-t / tau_fn(k))
    return y

# ---- Indian ----
SITAR_ROOT = 293.66      # D4
def sitar():
    f = SITAR_ROOT; t = T(1.5)
    y = additive(f, 1.5, lambda k: (1.0 / k ** 0.7) * (1.5 if 2 <= k <= 7 else 1.0), lambda k: 1.0 / k ** 0.30, stretch=0.0006)
    for ratio, a in ((1.5, 0.10), (2.0, 0.14), (1.335, 0.07)): y += a * np.sin(TAU * f * ratio * t * 1.002) * np.exp(-t / 1.1)     # sympathetic strings
    y = attack(y, 1.0); y = peak(y); g = 1.5 + 6.0 * np.exp(-t / 0.30); y = np.tanh(g * y) * (1.0 + 0.6 * np.exp(-t / 0.5))      # jawari bridge buzz
    return release_fade(peak(lowpass(y, 5200)), 20), SITAR_ROOT, False
def tanpura():
    f0 = 146.83; dur = 2.4; n = int(dur * SR); t = T(dur); y = np.zeros(n)           # D3 = Sa; strings Pa(low), Sa, Sa, Sa(low)
    for i, (fs, a) in enumerate(((110.0, 1.0), (146.83, 0.9), (146.83, 0.9), (73.42, 1.1))):
        t0 = int(i * 0.6 * SR); tt = (np.arange(n) - t0) % n / SR
        bloom = (1 - np.exp(-tt / 0.18)) * np.exp(-tt / 0.9)
        s = np.zeros(n)
        for k in range(1, 38):
            if fs * k > 7000: break
            s += (1.0 / k ** 0.5) * (0.35 + 1.7 * bloom * np.exp(-((k - 7 - 4 * i % 3) / 9.0) ** 2)) * np.sin(TAU * fs * k * tt + k) * np.exp(-tt / (1.8 / k ** 0.15))
        y += a * s * (1 - np.exp(-tt / 0.003))
    y = np.tanh(1.2 * y / np.max(np.abs(y)))
    return peak(lowpass(y, 5800), 0.85), 1.0, True       # root 1.0 = play at native pitch; the loop is the whole drone
def tabla():
    out = {}; t = T(0.45)
    def na():
        y = sum(a * np.sin(TAU * 292 * r * t) * np.exp(-t / d) for r, a, d in ((1, 1.0, 0.07), (2.0, 0.6, 0.05), (3.02, 0.45, 0.035), (4.1, 0.25, 0.025))); y += 0.7 * highpass(noise(len(t)), 2500) * np.exp(-t / 0.010); return y
    def tin():
        return sum(a * np.sin(TAU * 292 * r * t) * np.exp(-t / d) for r, a, d in ((1, 1.0, 0.30), (2.02, 0.55, 0.22), (3.0, 0.35, 0.15), (4.06, 0.2, 0.1)))
    def ge():
        f = 82 + 85 * np.exp(-t / 0.045); ph = np.cumsum(f) * TAU / SR; return np.sin(ph) * np.exp(-t / 0.20) * 1.2 + 0.6 * lowpass(noise(len(t)), 300) * np.exp(-t / 0.02)
    def te(): return bandpass(noise(len(t)), 1500, 4200) * np.exp(-t / 0.025) * 1.4
    d_na, d_tin, d_ge, d_te = na(), tin(), ge(), te()
    out['tab_na'] = d_na; out['tab_tin'] = d_tin; out['tab_ge'] = d_ge; out['tab_te'] = d_te
    out['tab_dha'] = d_na * 0.8 + d_ge; out['tab_dhin'] = d_tin * 0.8 + d_ge
    return {k: (release_fade(peak(attack(v, 0.5), 0.9)), 1.0, False) for k, v in out.items()}
def flute():
    f = 440.0; n = SR; t = T(1.0); vib = 1.0 + 0.006 * np.sin(TAU * 5 * t)     # integer Hz everywhere -> seamless 1 s loop
    y = np.sin(TAU * f * t * vib) + 0.25 * np.sin(TAU * 2 * f * t) + 0.08 * np.sin(TAU * 3 * f * t)
    y += 0.10 * bandpass(noise(n), 2500, 5200) * (1 + 0.3 * np.sin(TAU * 3 * t))
    return peak(lowpass(y, 5000), 0.8), f, True
# ---- bedroom pop / lofi ----
def rhodes():
    f = 261.63; t = T(1.7)
    idx = 2.2 * np.exp(-t / 0.25) + 0.25
    y = np.sin(TAU * f * t + idx * np.sin(TAU * f * t))                     # tine: 1:1 FM
    y += 0.35 * np.sin(TAU * f * 7.0 * t) * np.exp(-t / 0.035)               # bell attack
    y *= np.exp(-t / 0.9) * (1 + 0.18 * np.sin(TAU * 4.5 * t) * (1 - np.exp(-t / 0.5)))
    return release_fade(peak(lowpass(attack(y, 1.5), 3800)), 25), f, False
def gtr_clean():
    f = 196.0; y = np.zeros(int(1.4 * SR))
    for det in (-3, 3):
        y += additive(f * 2 ** (det / 1200.0), 1.4, lambda k: 1.0 / k ** 1.6, lambda k: 0.9 / k ** 0.5)
    y = lowpass(attack(y, 1.5), 3000); return release_fade(peak(y), 20), f, False
def pad():
    f = 220.0; t = T(1.0); y = np.zeros_like(t)
    for det in (-2, -1, 0, 1, 2):
        for k in range(1, 14):
            if (f + det) * k > 4200: break
            y += (1.0 / k) * np.sin(TAU * (f + det) * k * t + det) * (0.7 + 0.3 * np.sin(TAU * 1 * t + det))
    return peak(lowpass(y, 1800), 0.8), f, True
def bass_sub():
    f = 55.0; t = T(0.9); y = np.sin(TAU * f * t) + 0.35 * np.sin(TAU * 2 * f * t) * np.exp(-t / 0.2) + 0.12 * np.sin(TAU * 3 * f * t)
    y *= np.exp(-t / 0.55); return release_fade(peak(attack(y, 4.0)), 30), f, False
def kick_lofi():
    t = T(0.35); f = 48 + 75 * np.exp(-t / 0.05); y = np.sin(np.cumsum(f) * TAU / SR) * np.exp(-t / 0.15); y += 0.25 * lowpass(noise(len(t)), 900) * np.exp(-t / 0.008)
    return release_fade(peak(lowpass(y, 900)), 15), 1.0, False
def snare_lofi():
    t = T(0.3); y = 0.6 * np.sin(TAU * 185 * t) * np.exp(-t / 0.06) + bandpass(noise(len(t)), 900, 4500) * np.exp(-t / 0.07)
    return release_fade(peak(lowpass(y, 5000)), 15), 1.0, False
def hat(): t = T(0.07); return release_fade(peak(highpass(noise(len(t)), 5200) * np.exp(-t / 0.018)), 5), 1.0, False
def hat_open(): t = T(0.30); return release_fade(peak(highpass(noise(len(t)), 4800) * np.exp(-t / 0.09)), 20), 1.0, False
def rim(): t = T(0.08); return release_fade(peak(np.sin(TAU * 1700 * t) * np.exp(-t / 0.006) + 0.4 * bandpass(noise(len(t)), 1500, 3500) * np.exp(-t / 0.012)), 5), 1.0, False
# ---- chiptune metal ----
def chip_square():
    cyc = np.where(np.arange(32) < 8, 1.0, -1.0); y = np.tile(cyc, 15); return y * 0.8, 500.0, True       # 25% pulse, 32 samples = 500 Hz
def chip_tri():
    k = np.arange(32); cyc = np.where(k < 16, k / 8.0 - 1, 3 - k / 8.0); y = np.tile(cyc, 15); return y * 0.9, 500.0, True
def gtr_metal():
    f = 110.0; t = T(0.55); y = np.zeros_like(t)
    for k in range(1, 30):
        if f * k > 6000: break
        y += (1.0 / k) * np.sin(TAU * f * k * t + k * 0.3)
    y = np.tanh(14 * y / np.max(np.abs(y))); y = lowpass(highpass(y, 120), 4600) * (0.25 + 0.75 * np.exp(-t / 0.10))
    return release_fade(peak(attack(y, 1.0)), 20), f, False
def kick_hard():
    t = T(0.25); f = 42 + 140 * np.exp(-t / 0.025); y = np.sin(np.cumsum(f) * TAU / SR) * np.exp(-t / 0.10); y += 0.6 * highpass(noise(len(t)), 1800) * np.exp(-t / 0.006)
    return release_fade(peak(np.tanh(1.6 * y)), 10), 1.0, False
def snare_hard():
    t = T(0.30); y = 0.7 * np.sin(TAU * 225 * t) * np.exp(-t / 0.05) + highpass(noise(len(t)), 1200) * np.exp(-t / 0.10)
    return release_fade(peak(np.tanh(1.8 * y)), 15), 1.0, False
def crash(): t = T(1.0); return release_fade(peak(highpass(noise(len(t)), 3200) * np.exp(-t / 0.35)), 40), 1.0, False

def all_instruments():
    """name -> (float32 samples in -1..1, root_hz, loops, default gain, pan)."""
    I = {}
    def add(n, v, gain=1.0, pan=0.5): I[n] = (np.asarray(v[0], dtype=np.float32), float(v[1]), bool(v[2]), gain, pan)
    add('sitar', sitar(), 0.95, 0.42); add('tanpura', tanpura(), 0.55, 0.5)
    for k, v in tabla().items(): add(k, v, 0.9, 0.58)
    add('flute', flute(), 0.7, 0.55); add('rhodes', rhodes(), 0.85, 0.40); add('gtr_clean', gtr_clean(), 0.8, 0.62); add('pad', pad(), 0.6, 0.5); add('bass_sub', bass_sub(), 1.0, 0.5)
    add('kick_lofi', kick_lofi(), 1.0, 0.5); add('snare_lofi', snare_lofi(), 0.9, 0.5); add('hat', hat(), 0.5, 0.62); add('hat_open', hat_open(), 0.5, 0.38); add('rim', rim(), 0.6, 0.45)
    add('chip_square', chip_square(), 0.45, 0.55); add('chip_tri', chip_tri(), 0.7, 0.5); add('gtr_metal', gtr_metal(), 0.85, 0.38); add('kick_hard', kick_hard(), 1.0, 0.5); add('snare_hard', snare_hard(), 0.95, 0.5); add('crash', crash(), 0.6, 0.5)
    return I
