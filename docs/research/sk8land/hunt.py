"""hunt.py - find the skater's height in Proving Ground's main RAM by the shape of an ollie.

The skater's Y makes a parabola during an ollie: it rises, turns over, falls, and comes back to where it
started. No other number in RAM moves like that, so the search looks for that shape, in 4-byte floats and in
20.12 fixed point, and prints the best matches with their addresses.

Run from this folder:  python3 hunt.py
Needs numpy (pip install --user numpy) and the ROM and savestate outside the repository (see pg.py).
"""
import sys
import numpy as np

sys.path.insert(0, '.')
from pg import PG, MAIN, SIZE

N = 26          # dumps
STEP = 3        # frames between dumps


def collect(p):
    """Press B (the ollie), release, and dumpRAM every STEP frames through the jump."""
    p.cycle(45, 'UP')          # get rolling
    p.cycle(18, 'B')           # crouch on B
    rows = []
    for i in range(N):
        rows.append(p.emu.memory.unsigned[MAIN:MAIN + SIZE])
        p.cycle(STEP)
    buf = np.frombuffer(b''.join(rows), dtype=np.uint8)
    f4 = np.frombuffer(buf.tobytes(), dtype='<f4').reshape(N, SIZE // 4)
    i4 = np.frombuffer(buf.tobytes(), dtype='<i4').reshape(N, SIZE // 4)
    return f4, i4


def shape(mat, scale=1.0, amp_lo=0.30, amp_hi=6.0):
    v = mat.astype(np.float64) / scale
    finite = np.isfinite(v).all(axis=0)
    vmin = np.where(finite, v.min(axis=0), 0.0)
    vmax = np.where(finite, v.max(axis=0), 0.0)
    amp = vmax - vmin
    peak = v.argmax(axis=0)
    lo, hi = int(N * 0.25), int(N * 0.85)
    endgap = np.abs(v[-1] - v[0])
    keep = finite & (amp > amp_lo) & (amp < amp_hi) & (peak > lo) & (peak < hi) & (endgap < 0.5 * amp)
    idx = np.flatnonzero(keep)
    order = idx[np.argsort(-amp[idx])]
    return order, amp, peak


def report(tag, mat, scale=1.0, top=22):
    order, amp, peak = shape(mat, scale)
    print('%s candidates %d' % (tag, len(order)))
    for i in order[:top]:
        col = mat[:, i].astype(np.float64) / scale
        print('%s %#x amp %.3f peak %d  %s' % (tag, MAIN + int(i) * 4, amp[i], peak[i],
                                              ' '.join('%.2f' % x for x in col)))


def main():
    p = PG()
    p.shot('/tmp/sk8land/h0.png')
    f4, i4 = collect(p)
    p.shot('/tmp/sk8land/h1.png')
    report('F', f4)
    report('I', i4, scale=4096.0)


if __name__ == '__main__':
    main()
