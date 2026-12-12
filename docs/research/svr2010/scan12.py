"""scan12.py - the wrestler roots: 3-word vectors inside the ring (|x|,|z| < 4.5) with a low height, that move.

The ring ropes sit at +-4.35 units (scan11), so a wrestler's root must be inside that and near the mat.
"""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
for k in range(9):
    p.cycle(8)
    snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
A = np.stack(snaps).view('<i4').astype(np.int64)
n = A.shape[1]
print('samples', len(A))

hits = []
for i in range(0, n - 2):
    v = A[:, i:i + 3]
    if not (np.abs(v[:, 0]) < 0x4800).all() or not (np.abs(v[:, 2]) < 0x4800).all():
        continue
    if not ((v[:, 1] > -0x800) & (v[:, 1] < 0x3000)).all():
        continue
    span = v.max(0) - v.min(0)
    if not ((span > 0x400) & (span < 0x9000)).all():
        continue
    step = np.abs(np.diff(v, axis=0)).max(0)
    if not (step < span * 0.7).all():
        continue
    hits.append((int(span.sum()), i))
hits.sort(reverse=True)
print('roots inside the ring:', len(hits))
for s, i in hits[:12]:
    v = A[:, i:i + 3]
    print('  %#x  x %s' % (0x02000000 + i * 4, ' | '.join(' '.join('%.2f' % (x / 4096.0) for x in v[:, k]) for k in range(3))))
