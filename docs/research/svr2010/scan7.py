"""scan7.py - find 3-word vectors that move like a place: x, y, z in 1.3.12 or 16.16 fixed point.

A wrestler's position is three words that all change as he moves, each inside the ring, and they do not jump to a new
value and hold it (that is a buffer refill).
"""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
for k in range(9):
    p.cycle(6)
    snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
A = np.stack(snaps).view('<i4').astype(np.int64)
n = A.shape[1]
print('samples', len(A))

for name, scale, lo, hi in (('1.3.12', 4096.0, 0x800, 0x30000), ('16.16', 65536.0, 0x8000, 0x300000)):
    hits = []
    for i in range(0, n - 2):
        v = A[:, i:i + 3]
        if not (np.abs(v) < hi).all():
            continue
        span = v.max(0) - v.min(0)
        if not ((span > lo) & (span < hi)).all():
            continue
        # smooth: no single step bigger than half the whole span
        step = np.abs(np.diff(v, axis=0)).max(0)
        if not (step < span * 0.6).all():
            continue
        hits.append((int(span.sum()), i))
    hits.sort(reverse=True)
    print('--- %s candidates: %d ---' % (name, len(hits)))
    for s, i in hits[:10]:
        v = A[:, i:i + 3]
        print('  %#x  x %s' % (0x02000000 + i * 4, ' | '.join(' '.join('%.2f' % (x / scale) for x in v[:, k]) for k in range(3))))
