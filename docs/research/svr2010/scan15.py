"""scan15.py - the root sits on the mat: 3-word vectors with height near zero, inside the ring, that move.

The ring geometry is static, so anything that moves with a height near zero and stays inside +-4.35 is a wrestler's root.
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

hits = []
for i in range(0, n - 2):
    v = A[:, i:i + 3]
    if not (np.abs(v[:, 0]) < 0x4600).all() or not (np.abs(v[:, 2]) < 0x4600).all():
        continue
    if not (np.abs(v[:, 1]) < 0x800).all():
        continue
    span = v.max(0) - v.min(0)
    if not ((span > 0x200) & (span < 0x9000)).all():
        continue
    hits.append((int(span.sum()), i))
hits.sort(reverse=True)
print('moving roots on the mat:', len(hits))
for s, i in hits[:12]:
    v = A[:, i:i + 3]
    print('  %#x  x %s' % (0x02000000 + i * 4, ' | '.join(' '.join('%.2f' % (x / 4096.0) for x in v[:, k]) for k in range(3))))
