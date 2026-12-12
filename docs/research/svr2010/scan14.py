"""scan14.py - the two wrestlers as a pair: two 3-word vectors inside the ring whose distance changes.

Two wrestlers are sometimes touching and sometimes apart, so the distance between their roots varies. Two rows of one
matrix are rigidly linked, so their distance never changes (that is how the earlier 2.28 pair was ruled out).
"""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
for k in range(11):
    p.cycle(10)
    snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
A = np.stack(snaps).view('<i4').astype(np.int64)
n = A.shape[1]
print('samples', len(A))

cand = []
for i in range(0, n - 2):
    v = A[:, i:i + 3]
    if not (np.abs(v[:, 0]) < 0x4800).all() or not (np.abs(v[:, 2]) < 0x4800).all():
        continue
    if not ((v[:, 1] > -0x1000) & (v[:, 1] < 0x4000)).all():
        continue
    span = v.max(0) - v.min(0)
    if not ((span > 0x300) & (span < 0x9000)).all():
        continue
    cand.append(i)
print('candidates inside the ring:', len(cand))

best = []
for a in range(len(cand)):
    for b in range(a + 1, len(cand)):
        i, j = cand[a], cand[b]
        vi, vj = A[:, i:i + 3], A[:, j:j + 3]
        d = np.sqrt(((vi - vj) ** 2).sum(1)) / 4096.0
        if d.max() < 6.0 and (d.max() - d.min()) > 0.4:
            best.append((float(d.max() - d.min()), i, j, d))
best.sort(reverse=True)
print('pairs whose distance changes:', len(best))
for s, i, j, d in best[:6]:
    print('  %#x and %#x  distance %s' % (0x02000000 + i * 4, 0x02000000 + j * 4, ' '.join('%.2f' % x for x in d)))
