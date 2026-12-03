"""Instruments and sound effects for GET AWAY DRIVERS (numpy only, 16 kHz mono).  Re-uses the Store 64 instruments (tools/music_inst.py) and adds the racing kit:
marimba, steel drum, pluck bass, saw lead, brass stab, dance drums, and the car sounds (engine / turbo / skid / dirt loops, crash, thud, scrape, nitro, UI blips).
Joy: change a recipe, run gen_cruise_music.py, rebuild; the game code only knows instrument NAMES."""
import os, sys
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'store64', 'tools'))
import music_inst as MI
from music_inst import SR, TAU, T, peak, lowpass, highpass, bandpass, attack, release_fade, noise
rs = np.random.RandomState(11)
def nz(n): return rs.uniform(-1, 1, n)

def marimba():
    t = T(0.9); f = 261.63; y = sum(a * np.sin(TAU * f * r * t) * np.exp(-t / d) for r, a, d in ((1, 1.0, 0.38), (3.98, 0.38, 0.10), (9.9, 0.12, 0.035)))
    y += 0.25 * lowpass(nz(len(t)), 2500) * np.exp(-t / 0.006); return release_fade(peak(attack(y, 0.6)), 20), f, False
def steel_drum():
    t = T(1.1); f = 440.0; vib = 1 + 0.003 * np.sin(TAU * 5.5 * t)
    y = sum(a * np.sin(TAU * f * r * t * vib) * np.exp(-t / d) for r, a, d in ((1, 1.0, 0.55), (2.0, 0.55, 0.40), (3.02, 0.30, 0.25), (4.17, 0.14, 0.14), (0.5, 0.18, 0.30)))
    return release_fade(peak(attack(y, 1.5)), 30), f, False
def synth_bass():
    f = 55.0; t = T(0.55); y = np.zeros_like(t)
    for k in range(1, 28):
        if f * k > 2400: break
        y += (1.0 / k) * np.sin(TAU * f * k * t + 0.4 * k) * np.exp(-t / (0.55 / (1 + 0.45 * k)))        # high partials die first = a plucked/filtered saw
    y += 0.9 * np.sin(TAU * f * t) * np.exp(-t / 0.35)
    return release_fade(peak(np.tanh(1.3 * attack(y, 1.0) / np.max(np.abs(y)))), 25), f, False
def saw_lead():
    f = 440.0; t = T(0.9); y = np.zeros_like(t)
    for det in (0.994, 1.0, 1.006):
        for k in range(1, 14):
            if f * k > 6500: break
            y += (1.0 / k) * np.sin(TAU * f * det * k * t + k * det)
    env = np.exp(-t / 0.55) * (1 - np.exp(-t / 0.012)); y = lowpass(y * env, 4200)
    return release_fade(peak(y), 30), f, False
def brass_stab():
    f = 220.0; t = T(0.45); y = sum((1.0 / k ** 0.8) * np.sin(TAU * f * k * t + 0.5 * k) for k in range(1, 18) if f * k < 5800)
    env = (1 - np.exp(-t / 0.02)) * np.exp(-t / 0.16); return release_fade(peak(lowpass(np.tanh(1.5 * y / np.max(np.abs(y))) * env, 3800)), 25), f, False
def clap():
    t = T(0.28); y = np.zeros_like(t)
    for i, d in enumerate((0.0, 0.012, 0.024, 0.040)):
        n0 = int(d * SR); seg = bandpass(nz(len(t)), 900, 2800) * np.exp(-np.maximum(t - d, 0) / (0.010 if i < 3 else 0.09)); seg[:n0] = 0; y += seg
    return release_fade(peak(y), 20), 1.0, False
def kick_dance():
    t = T(0.30); f = 46 + 130 * np.exp(-t / 0.028); y = np.sin(np.cumsum(f) * TAU / SR) * np.exp(-t / 0.13) + 0.35 * highpass(nz(len(t)), 2200) * np.exp(-t / 0.004)
    return release_fade(peak(np.tanh(1.5 * y)), 12), 1.0, False
def snare_dance():
    t = T(0.26); y = 0.6 * np.sin(TAU * 190 * t) * np.exp(-t / 0.045) + bandpass(nz(len(t)), 1100, 6500) * np.exp(-t / 0.075)
    return release_fade(peak(np.tanh(1.6 * y)), 15), 1.0, False
def tom():
    t = T(0.35); f = 90 + 70 * np.exp(-t / 0.05); y = np.sin(np.cumsum(f) * TAU / SR) * np.exp(-t / 0.16) + 0.2 * lowpass(nz(len(t)), 900) * np.exp(-t / 0.01)
    return release_fade(peak(y), 15), 1.0, False

# ---- car sounds ----
def engine():
    """looped; root 100 Hz.  8 identical-phase cycles of a V8-ish burble: low harmonics, uneven firing pulses, a little roughness."""
    cyc = 160; k = np.arange(cyc) / cyc; w = np.zeros(cyc)
    for h, a in ((1, 1.0), (2, 0.75), (3, 0.55), (4, 0.45), (5, 0.30), (6, 0.22), (8, 0.20), (10, 0.12), (12, 0.08)): w += a * np.sin(TAU * h * k + h * 0.9)
    w += 0.5 * np.sin(TAU * 0.5 * k)                        # the cam lope: every other cycle differs a little
    out = []
    for c in range(8): out.append(w * (1.0 + 0.10 * np.sin(TAU * c / 8.0 + 0.4)) + 0.05 * nz(cyc) * 0)
    y = np.concatenate(out); y = np.tanh(1.4 * y / np.max(np.abs(y)))
    return peak(lowpass(y, 2600), 0.9), 100.0, True
def whine():
    t = np.arange(int(0.2 * SR)) / SR; y = np.sin(TAU * 400 * t) + 0.35 * np.sin(TAU * 800 * t + 1) + 0.12 * np.sin(TAU * 1200 * t); return peak(y, 0.6), 400.0, True
def _loopable(x, fade=800):
    L = len(x) - fade; w = np.linspace(0, 1, fade); out = x[:L].copy(); out[:fade] = out[:fade] * w + x[L:] * (1 - w); return out
def skid():
    y = bandpass(nz(int(0.55 * SR) + 800), 1500, 3600); y = y * (0.8 + 0.2 * np.sin(TAU * 14 * np.arange(len(y)) / SR)); return peak(_loopable(y), 0.8), 1.0, True
def dirt():
    y = lowpass(nz(int(0.55 * SR) + 800), 650) * (0.7 + 0.5 * np.abs(np.sin(TAU * 9 * np.arange(int(0.55 * SR) + 800) / SR))); return peak(_loopable(y), 0.9), 1.0, True
def crash_big():
    t = T(1.2); y = lowpass(nz(len(t)), 5000) * np.exp(-t / 0.22) + 0.9 * np.sin(np.cumsum(70 - 40 * (1 - np.exp(-t / 0.3))) * TAU / SR) * np.exp(-t / 0.28)
    y += sum(a * np.sin(TAU * f * t) * np.exp(-t / d) for f, a, d in ((380, 0.25, 0.30), (1130, 0.12, 0.2), (2310, 0.07, 0.12)))
    return release_fade(peak(np.tanh(1.7 * attack(y, 0.4))), 60), 1.0, False
def thud():
    t = T(0.28); y = np.sin(TAU * 72 * t) * np.exp(-t / 0.08) + 0.7 * lowpass(nz(len(t)), 500) * np.exp(-t / 0.05); return release_fade(peak(y), 15), 1.0, False
def scrape():
    t = T(0.40); y = bandpass(nz(len(t)), 900, 3600) * (0.6 + 0.4 * np.sin(TAU * 38 * t)) * np.exp(-t / 0.22); return release_fade(peak(attack(y, 2)), 40), 1.0, False
def nitro():
    t = T(0.9); y = bandpass(nz(len(t)), 1200, 5200) * np.minimum(1, t / 0.15) * np.exp(-np.maximum(t - 0.2, 0) / 0.35)
    y += 0.4 * np.sin(np.cumsum(200 + 900 * t) * TAU / SR) * np.exp(-t / 0.5); return release_fade(peak(y), 40), 1.0, False
def blip():
    t = T(0.14); f = 880.0; y = np.sign(np.sin(TAU * f * t)) * np.exp(-t / 0.05) * 0.8 + 0.3 * np.sin(TAU * f * 2 * t) * np.exp(-t / 0.03); return release_fade(peak(attack(y, 0.5)), 20), f, False
def bell():
    t = T(0.9); f = 1046.5; y = sum(a * np.sin(TAU * f * r * t) * np.exp(-t / d) for r, a, d in ((1, 1.0, 0.35), (2.76, 0.4, 0.22), (5.4, 0.2, 0.12))); return release_fade(peak(attack(y, 0.5)), 40), f, False

def all_instruments():
    I = MI.all_instruments()
    def add(n, v, gain=1.0, pan=0.5): I[n] = (np.asarray(v[0], dtype=np.float32), float(v[1]), bool(v[2]), gain, pan)
    add('marimba', marimba(), 0.85, 0.4); add('steel_drum', steel_drum(), 0.8, 0.6); add('synth_bass', synth_bass(), 1.0, 0.5); add('saw_lead', saw_lead(), 0.7, 0.5)
    add('brass_stab', brass_stab(), 0.7, 0.55); add('clap', clap(), 0.8, 0.5); add('kick_dance', kick_dance(), 1.0, 0.5); add('snare_dance', snare_dance(), 0.85, 0.5); add('tom', tom(), 0.8, 0.5)
    add('engine', engine(), 0.9, 0.5); add('whine', whine(), 0.5, 0.5); add('skid', skid(), 0.7, 0.5); add('dirt', dirt(), 0.7, 0.5)
    add('crash_big', crash_big(), 1.2, 0.5); add('thud', thud(), 1.1, 0.5); add('scrape', scrape(), 0.9, 0.5); add('nitro', nitro(), 0.9, 0.5); add('blip', blip(), 0.8, 0.5); add('bell', bell(), 0.8, 0.5)
    return I
