#!/usr/bin/env python3
"""Generate all SPC700-side audio data for Hounds: Reloaded.
Outputs build/audio_data.bin (sample directory + BRR samples + music + sfx table, to be placed at ARAM $1000)
and build/audio.inc (symbols for both the SPC driver and the 65816 game code)."""
import numpy as np, wave, os, sys, math, subprocess
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, 'build'); os.makedirs(B, exist_ok=True)
VOICE = os.path.join(ROOT, 'assets', 'voice')
DATA_BASE = 0x0600          # ARAM address where audio_data.bin is loaded (right after the driver)
rng = np.random.default_rng(1234)

# ------------------------------------------------------------------ BRR
def brr_decode_block(block, p1, p2):
    hdr = block[0]; shift = hdr >> 4; filt = (hdr >> 2) & 3
    out = []
    for i in range(16):
        byte = block[1 + i // 2]
        n = (byte & 15) if (i & 1) else (byte >> 4)
        if n >= 8: n -= 16
        s = ((n << shift) >> 1) if shift <= 12 else (-2048 if n < 0 else 0)
        if filt == 1: s += p1 + ((-p1) >> 4)
        elif filt == 2: s += (p1 << 1) + ((-((p1 << 1) + p1)) >> 5) - p2 + (p2 >> 4)
        elif filt == 3: s += (p1 << 1) + ((-(p1 + (p1 << 2) + (p1 << 3))) >> 6) - p2 + (((p2 << 1) + p2) >> 4)
        s = max(-32768, min(32767, s))
        s2 = ((s << 1) & 0xFFFF); s2 = s2 - 0x10000 if s2 & 0x8000 else s2
        p2, p1 = p1, s2 >> 1
        out.append(s2)
    return out, p1, p2

def brr_encode(x, loop_start=None):
    """x: float array in [-1,1]. Returns bytes. Uses filters 0/1 only (filter 0 on first block and loop block)."""
    x = np.asarray(x, dtype=float)
    n = int(math.ceil(len(x) / 16.0)) * 16
    if loop_start is not None:
        # make loop start block aligned
        assert loop_start % 16 == 0
    xs = np.zeros(n); xs[:len(x)] = x
    target = np.clip(xs * 16000, -16000, 16000)  # 15-bit domain target (output = 2*s)
    out = bytearray(); p1 = p2 = 0
    nblocks = n // 16
    for b in range(nblocks):
        seg = target[b * 16:(b + 1) * 16]
        best = None
        filters = [0] if (b == 0 or (loop_start is not None and b == loop_start // 16)) else [0, 1]
        for filt in filters:
            for shift in range(0, 13):
                q1, q2 = p1, p2; nib = []; err = 0.0; ok = True
                for i in range(16):
                    pred = 0
                    if filt == 1: pred = q1 + ((-q1) >> 4)
                    want = seg[i] - pred
                    # s = (n<<shift)>>1  -> n ~= want*2 / 2^shift
                    nn = int(round(want * 2 / (1 << shift))) if shift > 0 else int(round(want * 2))
                    nn = max(-8, min(7, nn))
                    s = ((nn << shift) >> 1) + pred
                    if s > 32767 or s < -32768: ok = False
                    s = max(-32768, min(32767, s))
                    s2 = ((s << 1) & 0xFFFF); s2 = s2 - 0x10000 if s2 & 0x8000 else s2
                    q2, q1 = q1, s2 >> 1
                    err += (q1 - seg[i]) ** 2
                    nib.append(nn & 15)
                if not ok: err += 1e12
                if best is None or err < best[0]:
                    best = (err, filt, shift, nib, q1, q2)
        err, filt, shift, nib, q1, q2 = best
        hdr = (shift << 4) | (filt << 2)
        if b == nblocks - 1:
            hdr |= 1
            if loop_start is not None: hdr |= 2
        blk = bytearray([hdr]) + bytes((nib[i * 2] << 4) | nib[i * 2 + 1] for i in range(8))
        # verify with reference decoder
        dec, p1n, p2n = brr_decode_block(blk, p1, p2)
        p1, p2 = p1n, p2n
        out += blk
    return bytes(out)

def brr_decode_all(data):
    p1 = p2 = 0; out = []
    for i in range(0, len(data), 9):
        d, p1, p2 = brr_decode_block(data[i:i + 9], p1, p2)
        out += d
    return np.array(out) / 32768.0

# ------------------------------------------------------------------ helpers
def readwav(fn):
    w = wave.open(fn); sr = w.getframerate(); x = np.frombuffer(w.readframes(w.getnframes()), np.int16).astype(float) / 32768
    if w.getnchannels() == 2: x = x[::2]
    return x, sr

def envelope_trim(x, sr, thr=0.10):
    e = np.array([np.abs(x[i:i + sr // 100]).mean() for i in range(0, len(x), sr // 100)])
    on = np.where(e > e.max() * thr)[0]
    a = max(0, on[0] * (sr // 100) - sr // 50); b = min(len(x), (on[-1] + 1) * (sr // 100) + sr // 25)
    return x[a:b]

def shorten_gaps(x, sr, maxgap=0.07, thr=0.03):
    # compress long silences (e.g. after "Cover me!") to keep the callout punchy
    hop = sr // 100
    e = np.array([np.abs(x[i:i + hop]).mean() for i in range(0, len(x), hop)])
    quiet = e < e.max() * thr
    keep = np.ones(len(x), bool); i = 0
    while i < len(quiet):
        if quiet[i]:
            j = i
            while j < len(quiet) and quiet[j]: j += 1
            run = (j - i) * hop
            if run > maxgap * sr:
                cut_a = i * hop + int(maxgap * sr / 2); cut_b = j * hop - int(maxgap * sr / 2)
                keep[cut_a:cut_b] = False
            i = j
        else: i += 1
    return x[keep]

def pre_emphasis(x, a=0.6):
    y = np.copy(x); y[1:] = x[1:] - a * x[:-1]; return y

def normalize(x, peak=0.9):
    m = np.abs(x).max(); return x * (peak / m) if m > 0 else x

def soft_clip(x, drive=1.6):
    return np.tanh(x * drive) / np.tanh(drive)

# ------------------------------------------------------------------ samples
samples = []   # list of (name, brr_bytes, loop_block_offset or None)
def add_sample(name, x, loop_start=None):
    data = brr_encode(x, loop_start)
    samples.append((name, data, loop_start))
    return len(samples) - 1

# player recordings (assets/voice/cover_me_*.mp3): female + male "Cover me, I'm reloading!"
VOICE_SR = 12000            # played at DSP pitch $0600
VOICES = [('VOX_FEMALE', 'cover_me_female.mp3'), ('VOX_MALE', 'cover_me_male.mp3'), ('VOX_LAUGH', 'clown_laugh.mp3')]
VOICE_RATE = {'VOX_LAUGH': 10000}   # the laugh plays at DSP pitch $0500
VOICE_MAXLEN = {'VOX_LAUGH': 2.1}
voice_meta = {}
for sym, src in VOICES:
    fn = os.path.join(B, 'vox_%s.wav' % sym)
    subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-i', os.path.join(VOICE, src), '-ac', '1',
                    '-af', 'highpass=f=110,lowpass=f=5200,afftdn=nf=-30', '-ar', str(VOICE_RATE.get(sym, VOICE_SR)), fn], check=True)
    x, sr = readwav(fn)
    assert sr == VOICE_RATE.get(sym, VOICE_SR), sr
    x = normalize(x, 1.0)
    x = envelope_trim(x, sr, 0.06)
    x = shorten_gaps(x, sr, 0.09, 0.02)
    if sym in VOICE_MAXLEN: x = x[:int(sr * VOICE_MAXLEN[sym])]
    x = normalize(x, 1.0)
    x = soft_clip(x, 1.4) * 0.95        # keeps the line readable over gunfire without crushing the voice
    f = int(sr * 0.01); x[:f] *= np.linspace(0, 1, f); x[-f:] *= np.linspace(1, 0, f)
    idx = add_sample(sym, x)
    voice_meta[sym] = (idx, len(x) / sr)
    dec = brr_decode_all(samples[-1][1])
    w = wave.open(os.path.join(B, 'check_%s.wav' % sym), 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(VOICE_RATE.get(sym, VOICE_SR))
    w.writeframes((np.clip(dec, -1, 1) * 32767).astype(np.int16).tobytes()); w.close()

# recorded death sounds (assets/sfx): zombie splat, alien wet impact, boss slime roar with reverb
SFXREC = [  # sym, file, rate, start trim (s), max length (s), fade-out (s)
    ('DIE_ZOMBIE', 'zombie_splat.mp3',     8000, 0.08, 0.45, 0.16),
    ('DIE_ALIEN',  'alien_wet_impact.mp3', 8000, 0.36, 0.50, 0.20),
    ('DIE_BOSS',   'boss_slime_reverb.mp3', 5300, 0.08, 1.15, 0.45),
]
SFXREC_RATE = {}
for sym, src, rate, st, ml, fo in SFXREC:
    fn = os.path.join(B, 'rec_%s.wav' % sym)
    subprocess.run(['ffmpeg', '-hide_banner', '-loglevel', 'error', '-y', '-i', os.path.join(ROOT, 'assets', 'sfx', src), '-ac', '1',
                    '-af', 'highpass=f=60,lowpass=f=%d' % (rate * 45 // 100), '-ar', str(rate), fn], check=True)
    x, sr = readwav(fn)
    x = x[int(sr * st):]
    x = normalize(x, 1.0)
    x = envelope_trim(x, sr, 0.02)
    x = x[:int(sr * ml)]
    f = int(sr * fo); x[-f:] *= np.linspace(1, 0, f) ** 1.5
    f = int(sr * 0.004); x[:f] *= np.linspace(0, 1, f)
    x = soft_clip(normalize(x, 1.0), 1.3) * 0.95
    idx = add_sample(sym, x)
    voice_meta[sym] = (idx, len(x) / sr)
    SFXREC_RATE[sym] = rate
    dec = brr_decode_all(samples[-1][1])
    w = wave.open(os.path.join(B, 'check_%s.wav' % sym), 'wb'); w.setnchannels(1); w.setsampwidth(2); w.setframerate(rate)
    w.writeframes((np.clip(dec, -1, 1) * 32767).astype(np.int16).tobytes()); w.close()

SR = 16000
def t(sec, sr=SR): return np.arange(int(sec * sr)) / sr
# gun mechanism click / magazine
def click():
    n = t(0.05); x = rng.uniform(-1, 1, len(n)) * np.exp(-n * 120) + 0.6 * np.sin(2 * np.pi * 2400 * n) * np.exp(-n * 90)
    return normalize(x, 0.8)
def mag_clack():
    n = t(0.16); x = np.zeros(len(n))
    for start, f in ((0.0, 1500), (0.08, 900)):
        m = n >= start; tt = n[m] - start
        x[m] += (rng.uniform(-1, 1, m.sum()) * 0.6 + np.sin(2 * np.pi * f * tt)) * np.exp(-tt * 70)
    return normalize(x, 0.8)
def kick():
    n = t(0.25); f = 110 * np.exp(-n * 18) + 40; ph = 2 * np.pi * np.cumsum(f) / SR
    return normalize(np.sin(ph) * np.exp(-n * 12) + 0.2 * rng.uniform(-1, 1, len(n)) * np.exp(-n * 80), 0.9)
def snare():
    n = t(0.22); x = rng.uniform(-1, 1, len(n)) * np.exp(-n * 18) * 0.8 + np.sin(2 * np.pi * 190 * n) * np.exp(-n * 30) * 0.6
    return normalize(x, 0.85)
def growl():
    n = t(0.5); f0 = 85 + 25 * np.sin(2 * np.pi * 7 * n); ph = 2 * np.pi * np.cumsum(f0) / SR
    src = np.sign(np.sin(ph)) * 0.5 + rng.uniform(-1, 1, len(n)) * 0.5
    from scipy.signal import lfilter, butter
    b, a = butter(2, [300 / (SR / 2), 1400 / (SR / 2)], btype='band'); y = lfilter(b, a, src)
    env = np.minimum(1, n * 20) * np.exp(-n * 3.5)
    return normalize(y * env, 0.9)
def screech():
    n = t(0.4); f0 = 900 + 500 * np.sin(2 * np.pi * 3 * n) + 300 * n; ph = 2 * np.pi * np.cumsum(f0) / SR
    y = (np.sin(ph) + 0.5 * np.sin(2.01 * ph) + 0.4 * rng.uniform(-1, 1, len(n))) * np.minimum(1, n * 30) * np.exp(-n * 4)
    return normalize(y, 0.85)
def gunshot():
    n = t(0.28); from scipy.signal import lfilter, butter
    w = rng.uniform(-1, 1, len(n)); b, a = butter(1, 3500 / (SR / 2)); w = lfilter(b, a, w)
    body = np.sin(2 * np.pi * (180 * np.exp(-n * 25) + 60) * n) * np.exp(-n * 30)
    x = w * (np.exp(-n * 30) * 0.9 + 0.15 * np.exp(-n * 6)) + 0.7 * body
    return normalize(soft_clip(x * 1.5, 2), 0.95)
def boom():
    n = t(0.55); from scipy.signal import lfilter, butter
    w = rng.uniform(-1, 1, len(n)); b, a = butter(2, 900 / (SR / 2)); w = lfilter(b, a, w)
    rumble = np.sin(2 * np.pi * (70 * np.exp(-n * 4) + 30) * n)
    x = (w * 0.9 + rumble * 0.6) * np.exp(-n * 6.5) * np.minimum(1, n * 200)
    return normalize(soft_clip(x * 1.6, 2), 0.95)
noise_loop = rng.uniform(-0.8, 0.8, 512)
def wave_cycle(kind, n=32):
    p = np.arange(n) / n
    if kind == 'saw': return (2 * p - 1) * 0.7
    if kind == 'square': return np.where(p < 0.5, 0.6, -0.6)
    if kind == 'pulse25': return np.where(p < 0.25, 0.6, -0.6)
    if kind == 'tri': return (1 - 4 * np.abs(p - 0.5)) * 0.8
    if kind == 'pad':  # soft detuned-ish cycle with harmonics
        return (np.sin(2 * np.pi * p) * 0.6 + np.sin(4 * np.pi * p) * 0.25 + np.sin(6 * np.pi * p) * 0.15 + np.sin(10 * np.pi * p) * 0.05)
    if kind == 'bass':
        return (np.sin(2 * np.pi * p) * 0.6 + (2 * p - 1) * 0.35)
def looped(cycle, reps):
    x = np.tile(cycle, reps); return x
SMP = {}
SMP['CLICK'] = add_sample('CLICK', click())
SMP['MAG'] = add_sample('MAG', mag_clack())
SMP['KICK'] = add_sample('KICK', kick())
SMP['SNARE'] = add_sample('SNARE', snare())
SMP['GROWL'] = add_sample('GROWL', growl())
SMP['SCREECH'] = add_sample('SCREECH', screech())
SMP['GUN'] = add_sample('GUN', gunshot())
SMP['BOOM'] = add_sample('BOOM', boom())
# looped instruments: one 16-sample-aligned loop. we store 2 copies (first as non-loop lead-in block to settle filter)
def add_loop(name, cyc):
    reps = max(1, 64 // len(cyc))
    body = np.tile(cyc, reps)
    x = np.concatenate([body, body])
    SMP[name] = add_sample(name, x, loop_start=len(body))
add_loop('NOISE', noise_loop)
add_loop('SAW', wave_cycle('saw'))
add_loop('SQUARE', wave_cycle('square'))
add_loop('PAD', wave_cycle('pad'))
add_loop('BASS', wave_cycle('bass'))
add_loop('TRI', wave_cycle('tri'))
for sym, _ in VOICES: SMP[sym] = voice_meta[sym][0]
for r in SFXREC: SMP[r[0]] = voice_meta[r[0]][0]

# ------------------------------------------------------------------ music
# note numbers: 0 = C1. instruments (index into INST table)
NOTE = {'C': 0, 'C#': 1, 'D': 2, 'D#': 3, 'E': 4, 'F': 5, 'F#': 6, 'G': 7, 'G#': 8, 'A': 9, 'A#': 10, 'B': 11}
def nn(s):
    name = s[:-1]; octv = int(s[-1]); return NOTE[name] + (octv - 1) * 12
# instrument table: (sample, adsr1, adsr2, base_shift) base_shift: semitone correction so that note->pitch is right
# pitch for looped 32-sample cycle: P = f*4096/1000. our sample cycles are 32 samples (pad/bass/saw/sq/tri: 32)
INST = [
    ('BASS', 0xFF, 0xE0 | 0x0E),  # 0 bass
    ('PAD', 0x8A, 0xE0 | 0x0A),   # 1 pad (slow attack)
    ('SAW', 0xFE, 0xC0 | 0x10),   # 2 lead saw
    ('SQUARE', 0xFF, 0xA0 | 0x12),# 3 pulse stab
    ('KICK', 0xFF, 0xE0),         # 4 kick (fixed note)
    ('SNARE', 0xFF, 0xE0),        # 5 snare
    ('NOISE', 0xFF, 0x20 | 0x1A), # 6 hihat-ish (short decay)
    ('TRI', 0xFC, 0xE0 | 0x0C),   # 7 tri lead
]
# pitch table for 96 notes, assuming 32-sample cycles; drums (16k samples) natural at P=0x0800 => use note 47
def pitch_for(n):
    f = 32.703 * 2 ** (n / 12.0)
    return min(0x3FFF, int(round(f * 4096 / 1000.0)))
PITCH = [pitch_for(i) for i in range(96)]

# event encoding: note 0..95, dur ; 0x60 rest dur ; 0xE0 inst ; 0xE1 vol ; 0xFE loop ; 0xFF end
TICK = 100  # ticks per second
def seq(events):
    out = bytearray()
    for e in events:
        if e[0] == 'n':
            out += bytes([e[1], e[2]])
        elif e[0] == 'r': out += bytes([0x60, e[1]])
        elif e[0] == 'i': out += bytes([0xE0, e[1]])
        elif e[0] == 'v': out += bytes([0xE1, e[1]])
        elif e[0] == 'loop': out += bytes([0xFE])
        elif e[0] == 'end': out += bytes([0xFF])
    return out
def notes(inst, vol, pattern, step, loop=True, transpose=0):
    """pattern: string tokens like 'A2 . . E2 x' ; '.' extends previous note, 'x' rest, '-' rest"""
    ev = [('i', inst), ('v', vol)]
    toks = pattern.split()
    i = 0
    while i < len(toks):
        tk = toks[i]; length = 1
        while i + length < len(toks) and toks[i + length] == '.': length += 1
        dur = step * length
        while dur > 255: ev.append(('r', 255) if tk in 'x-' else ('n', nn(tk) + transpose, 255)); dur -= 255
        if tk in ('x', '-'): ev.append(('r', dur))
        else: ev.append(('n', nn(tk) + transpose, dur))
        i += length
    ev.append(('loop',) if loop else ('end',))
    return seq(ev)
def drums(pattern, step, vol=100, loop=True):
    ev = [('v', vol)]
    for tk in pattern.split():
        if tk == 'k': ev += [('i', 4), ('n', 47, step)]
        elif tk == 's': ev += [('i', 5), ('n', 47, step)]
        elif tk == 'h': ev += [('i', 6), ('n', 84, step)]
        else: ev.append(('r', step))
    ev.append(('loop',) if loop else ('end',))
    return seq(ev)

S = 12  # base step (ticks) ~ 125 bpm 16ths at 100Hz → 12 ticks = 0.12s
TRACKS = {}
# TITLE: slow, grim: pad chords + low bass pulse + distant snare
TRACKS['MUS_TITLE'] = [
    notes(1, 70, 'D3 . . . . . . . A#2 . . . . . . . F2 . . . . . . . C3 . . . . . . .', S * 2),
    notes(1, 55, 'F3 . . . . . . . D3 . . . . . . . A2 . . . . . . . E3 . . . . . . .', S * 2),
    notes(0, 90, 'D2 x D2 x D2 x D2 D2 A#1 x A#1 x A#1 x A#1 A#1 F1 x F1 x F1 x F1 F1 C2 x C2 x C2 x C2 C2', S),
    drums('k - - - - - - - s - - - - - - - k - - - - - k - s - - - - - - -', S, 90),
]
# HUB: calm military ambience
TRACKS['MUS_HUB'] = [
    notes(1, 60, 'A2 . . . . . . . F2 . . . . . . . G2 . . . . . . . E2 . . . . . . .', S * 2),
    notes(7, 45, 'x x E4 . . . D4 . C4 . . . x x x x x x C4 . . . D4 . E4 . . . x x x x', S),
    notes(0, 70, 'A1 . . . x x x x F1 . . . x x x x G1 . . . x x x x E1 . . . x x x x', S * 2),
    drums('- - - - h - - - - - - - h - - - - - - - h - - - - - - - h - h -', S, 60),
]
# MISSION: tense ostinato
TRACKS['MUS_MISSION'] = [
    notes(0, 100, 'E2 E2 x E2 G2 x E2 x E2 E2 x E2 A#2 x A2 x E2 E2 x E2 G2 x E2 x D2 D2 x D2 F2 x D2 x', S),
    notes(2, 55, 'E3 . . . . . . . G3 . . . F#3 . . . E3 . . . . . . . D3 . . . . . . .', S * 2),
    notes(1, 45, 'B2 . . . . . . . . . . . . . . . A2 . . . . . . . . . . . . . . .', S * 2),
    drums('k - h - s - h - k k h - s - h h k - h - s - h - k - h k s - s s', S, 95),
]
# BOSS: faster, heavier
TRACKS['MUS_BOSS'] = [
    notes(0, 110, 'C2 C2 C2 C3 C2 C2 D#2 C2 C2 C2 C2 C3 C2 F2 D#2 D2 C2 C2 C2 C3 C2 C2 D#2 C2 G#1 G#1 G#1 G#2 A#1 A#1 B1 B1', 10),
    notes(2, 65, 'C4 . . . D#4 . . . D4 . C4 . G3 . . . G#3 . . . G3 . . . F3 . D#3 . D3 . . .', 10),
    notes(3, 50, 'x C3 x C3 x C3 x D#3 x C3 x C3 x C3 x D3 x G#2 x G#2 x G#2 x G#2 x A#2 x A#2 x B2 x B2', 10),
    drums('k h s h k k s h k h s h k k s s k h s h k k s h k h s h k s s s', 10, 105),
]
# RESULTS / extraction fanfare (non-looping)
TRACKS['MUS_VICTORY'] = [
    notes(2, 70, 'D4 . D4 . A4 . . . G4 . F4 . E4 . . . F4 . G4 . A4 . . . . . . . x x x x', S, loop=False),
    notes(1, 60, 'D3 . . . . . . . A#2 . . . . . . . C3 . . . . . . . D3 . . . . . . .', S, loop=False),
    notes(0, 90, 'D2 . . . D2 . . . A#1 . . . A#1 . . . C2 . . . C2 . . . D2 . . . . . . .', S, loop=False),
    drums('k - - - s - - - k - - - s - - - k - k - s - - - k - - - s s s s', S, 90, loop=False),
]
# GAME OVER / defeat (non-looping)
TRACKS['MUS_DEFEAT'] = [
    notes(1, 70, 'D3 . . . . . . . C#3 . . . . . . . C3 . . . . . . . . . . . . . . .', S, loop=False),
    notes(0, 80, 'D2 . . . . . . . C#2 . . . . . . . C2 . . . . . . . . . . . . . . .', S, loop=False),
    notes(2, 40, 'A3 . . . . . . . G#3 . . . . . . . G3 . . . . . . . . . . . . . . .', S, loop=False),
    drums('k - - - - - - - k - - - - - - - k - - - - - - - - - - - - - - -', S, 80, loop=False),
]
# RELOADED: competitive, punchy
TRACKS['MUS_RELOADED'] = [
    notes(0, 105, 'A1 A1 A2 A1 A1 A2 A1 G1 A1 A1 A2 A1 C2 C2 D2 E2 F1 F1 F2 F1 F1 F2 F1 E1 G1 G1 G2 G1 B1 B1 C2 D2', S - 2),
    notes(3, 50, 'A3 x x A3 x x C4 x A3 x x A3 x x E4 x F3 x x F3 x x A3 x G3 x x G3 x x B3 x', S - 2),
    notes(1, 40, 'E3 . . . . . . . . . . . . . . . C3 . . . . . . . D3 . . . . . . .', S - 2),
    drums('k - h k s - h - k - h k s - h h k - h k s - h - k k h k s s h s', S - 2, 100),
]
MUSIC_ORDER = ['MUS_TITLE', 'MUS_HUB', 'MUS_MISSION', 'MUS_BOSS', 'MUS_VICTORY', 'MUS_DEFEAT', 'MUS_RELOADED']

# ------------------------------------------------------------------ SFX table
# fields: sample, pitch(16), slide(s8 per tick, applied to pitch hi-res /4), vol, decay/tick, ticks, priority
SFX = [
    # name           sample     pitch   slide vol decay ticks pri
    ('SFX_RIFLE',    'GUN',     0x1000,   0, 110, 14,  8, 2),
    ('SFX_SHOTGUN',  'GUN',     0x0A80,   0, 127, 8,  16, 3),
    ('SFX_SNIPER',   'GUN',     0x0C00,  -4, 127, 5,  24, 4),
    ('SFX_MINIGUN',  'GUN',     0x1500,   0, 95,  24,  4, 1),
    ('SFX_GLAUNCH',  'KICK',    0x0900,   0, 127, 10, 12, 3),
    ('SFX_PISTOL',   'GUN',     0x1380,   0, 100, 18,  6, 2),
    ('SFX_EXPLODE',  'BOOM',    0x0800,   0, 127, 2,  60, 6),
    ('SFX_HIT',      'CLICK',   0x0C00,   0, 90,  20,  4, 1),
    ('SFX_RELOAD',   'MAG',     0x0800,   0, 110, 4,  18, 3),
    ('SFX_EMPTY',    'CLICK',   0x0600,   0, 100, 25,  4, 2),
    ('SFX_INFECTED', 'GROWL',   0x0800,   0, 100, 3,  45, 2),
    ('SFX_ALIEN',    'SCREECH', 0x0800,   0, 105, 3,  40, 3),
    ('SFX_DIE',      'GROWL',   0x0600,  -2, 110, 3,  45, 3),
    ('SFX_UI_MOVE',  'SQUARE',  0x1A00,   0, 60,  12,  5, 5),
    ('SFX_UI_OK',    'SQUARE',  0x2400,  16, 70,  6,  10, 5),
    ('SFX_UI_BACK',  'SQUARE',  0x1400, -10, 60,  6,  10, 5),
    ('SFX_RADIO',    'NOISE',   0x1800,   0, 50,  4,  14, 4),
    ('SFX_HURT',     'GROWL',   0x0C00,   8, 100, 8,  14, 4),
    ('SFX_SKILL',    'SAW',     0x0800,  40, 90,  4,  24, 5),
    ('SFX_HEAL',     'TRI',     0x1000,  24, 80,  3,  30, 5),
    ('SFX_FREEZE',   'TRI',     0x3000, -40, 90,  3,  30, 5),
    ('SFX_ALARM',    'SQUARE',  0x1800,   0, 80,  2,  40, 6),
    ('SFX_PICKUP',   'TRI',     0x1800,  60, 80,  6,  12, 4),
    ('SFX_SPIT',     'NOISE',   0x0A00, -20, 90,  6,  14, 2),
    ('SFX_BOSSROAR', 'DIE_BOSS', 0x02A6,  0, 127, 1, 110, 7),   # the boss's voice: the slime alien roar
    ('SFX_SONIC',    'SAW',     0x0400,  30, 110, 3,  30, 5),
    # recorded deaths: sample rate -> DSP pitch (rate * $1000 / 32000), no decay, ticks = length (100 Hz)
    ('SFX_DIE_ZOMBIE', 'DIE_ZOMBIE', 0x0400, 0, 127, 0, 47, 4),
    ('SFX_DIE_ALIEN',  'DIE_ALIEN',  0x0400, 0, 127, 0, 52, 4),
    ('SFX_DIE_BOSS',   'DIE_BOSS',   0x02A6, 0, 127, 0, 118, 7),
]

# ------------------------------------------------------------------ layout
# audio_data.bin at DATA_BASE:
#   +$000: sample directory (aligned to page; 4 bytes per sample)
#   +$100: pitch table (96*2)
#   +$1C0: instrument table (8 * 4)
#   +$1E0: music track pointer table (7 tracks * 4 channels * 2)
#   then sfx table (8 bytes each), music data, samples
assert DATA_BASE % 256 == 0
blob = bytearray(0x400)
sym = {}
cur = 0x400
sfx_bin = bytearray()
for name, smp, pitch, slide, vol, decay, ticks, pri in SFX:
    sfx_bin += bytes([SMP[smp], pitch & 0xFF, pitch >> 8, slide & 0xFF, vol, decay, ticks, pri])
sym['SFX_TABLE'] = DATA_BASE + cur; blob += sfx_bin; cur += len(sfx_bin)
music_ptrs = []
for m in MUSIC_ORDER:
    ptrs = []
    for trk in TRACKS[m]:
        ptrs.append(DATA_BASE + cur); blob += trk; cur += len(trk)
    music_ptrs.append(ptrs)
for i, (name, data, loop) in enumerate(samples):
    start = DATA_BASE + cur
    lp = start + (loop // 16) * 9 if loop is not None else start
    blob[i * 4:i * 4 + 4] = bytes([start & 0xFF, start >> 8, lp & 0xFF, lp >> 8])
    blob += data; cur += len(data)
for i, p in enumerate(PITCH):
    blob[0x100 + i * 2:0x102 + i * 2] = bytes([p & 0xFF, p >> 8])
for i, (smp, a1, a2) in enumerate(INST):
    blob[0x1C0 + i * 4:0x1C4 + i * 4] = bytes([SMP[smp], a1, a2, 0])
for mi, ptrs in enumerate(music_ptrs):
    for ch, p in enumerate(ptrs):
        o = 0x1E0 + (mi * 4 + ch) * 2; blob[o:o + 2] = bytes([p & 0xFF, p >> 8])
assert 0x1E0 + len(MUSIC_ORDER) * 8 <= 0x400
end = DATA_BASE + len(blob)
print('audio data: %d bytes, ARAM $%04X-$%04X, %d samples' % (len(blob), DATA_BASE, end, len(samples)))
for name, data, loop in samples: print('   %-12s %6d bytes' % (name, len(data)))
if end > 0xFF00:
    sys.exit('ERROR: audio data exceeds ARAM')
open(os.path.join(B, 'audio_data.bin'), 'wb').write(blob)
with open(os.path.join(B, 'audio.inc'), 'w') as f:
    f.write('; generated by make_audio.py\n')
    f.write('AUDIO_DATA_BASE = $%04X\nAUDIO_DIR_PAGE = $%02X\nAUDIO_PITCH = $%04X\nAUDIO_INST = $%04X\nAUDIO_MUSPTR = $%04X\nAUDIO_SFXTAB = $%04X\nAUDIO_DATA_END = $%04X\n' %
            (DATA_BASE, DATA_BASE >> 8, DATA_BASE + 0x100, DATA_BASE + 0x1C0, DATA_BASE + 0x1E0, sym['SFX_TABLE'], end))
    for i, s in enumerate(SFX): f.write('%s = %d\n' % (s[0], i))
    f.write('SFX_COUNT = %d\n' % len(SFX))
    for i, m in enumerate(MUSIC_ORDER): f.write('%s = %d\n' % (m, i))
    for sym_, _ in VOICES: f.write('S_%s = %d\n' % (sym_, voice_meta[sym_][0]))
    f.write('S_VOX_P1 = S_VOX_MALE\nS_VOX_P2 = S_VOX_FEMALE\nS_VOX_MERCER = S_VOX_MALE\n')
    for k, v in SMP.items(): f.write('SMP_%s = %d\n' % (k, v))
print('voices:', {k: round(v[1], 2) for k, v in voice_meta.items()})
