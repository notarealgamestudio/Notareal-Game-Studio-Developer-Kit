"""scan8.py - find the two wrestler root positions.

0x2169a48 holds a 3-vector that is also copied to 0x22d2e54 and 0x22d1c60. If that is the focus point the camera looks
at, it is the midpoint of the two wrestlers. So for every 3-word vector in the entity region, work out the partner that
would make the midpoint, and look for that partner in the same region.
"""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
LO, HI = 0x22d0000, 0x22d4000
FOCUS = 0x2169a48
snaps = []
focus = []
for k in range(8):
    snaps.append(bytes(p.emu.memory.unsigned[LO:HI]))
    focus.append([p.i(FOCUS + 4 * c) for c in range(3)])
    p.cycle(6)
A = np.frombuffer(b''.join(snaps), dtype='<i4').reshape(len(snaps), -1).astype(np.int64)
F = np.array(focus, dtype=np.int64)
print('focus series', F.tolist())

vecs = {}
for i in range(0, A.shape[1] - 2):
    v = A[:, i:i + 3]
    if (np.abs(v) < 0x30000).all():
        vecs[i] = v

# for each vector, the partner needed to make the focus the midpoint
need = {}
for i, v in vecs.items():
    key = tuple(np.round((2 * F - v).ravel() / 64.0).astype(np.int64))
    need.setdefault(key, []).append(i)

best = []
for i, v in vecs.items():
    key = tuple(np.round(v.ravel() / 64.0).astype(np.int64))
    for j in need.get(key, []):
        if j <= i:
            continue
        best.append((int(np.abs(v - vecs[j]).sum()), i, j))
best.sort()
print('pairs whose midpoint is the focus:', len(best))
for d, i, j in best[:6]:
    print('  %#x and %#x  apart %d' % (LO + i * 4, LO + j * 4, d))
    print('     a %s' % ' | '.join(' '.join('%.2f' % (x / 4096.0) for x in vecs[i][:, k]) for k in range(3)))
    print('     b %s' % ' | '.join(' '.join('%.2f' % (x / 4096.0) for x in vecs[j][:, k]) for k in range(3)))
