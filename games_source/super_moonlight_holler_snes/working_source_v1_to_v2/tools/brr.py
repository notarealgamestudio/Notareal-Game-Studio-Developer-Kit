"""BRR (SNES sample) encoding and a few audio helpers (from the Hounds: Reloaded tools)."""
import numpy as np, wave, math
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
