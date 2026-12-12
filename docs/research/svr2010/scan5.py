"""scan5.py - the biggest movers over 60 frames of a live match, as float and as fixed point.

The wrestlers are thrown around, so a position is a word with a large, smooth total change. Print the top movers with
their whole series so a position can be told from a counter.
"""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
for k in range(7):
    p.cycle(10)
    snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
A = np.stack(snaps)
F = A.view('<f4')
I = A.view('<i4').astype(np.int64)
print('samples', len(A))

fin = np.isfinite(F).all(0)
span = F.max(0) - F.min(0)
ok = fin & (span > 0.4) & (span < 40) & (np.abs(F).max(0) < 200)
idx = np.where(ok)[0]
order = sorted(((float(span[i]), int(i)) for i in idx), reverse=True)[:14]
print('--- float movers ---')
for s, i in order:
    print('  %#x span %.2f : %s' % (0x02000000 + i * 4, s, ' '.join('%.2f' % v for v in F[:, i])))

d = np.abs(np.diff(I, axis=0)).sum(0)
ok2 = (d > 0x2000) & (d < 0x200000)
idx2 = np.where(ok2)[0]
order2 = sorted(((int(d[i]), int(i)) for i in idx2), reverse=True)[:14]
print('--- fixed movers ---')
for s, i in order2:
    print('  %#x sum %d : %s' % (0x02000000 + i * 4, s, ' '.join(str(int(v)) for v in I[:, i])))
