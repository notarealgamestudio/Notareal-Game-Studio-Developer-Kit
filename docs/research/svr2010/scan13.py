"""scan13.py - find the health word: a value that only falls while the AI beats the player.

Triple H is on the mat being hit in live.dst, so his health should step down over 120 frames. A health word is small,
never rises, and sits next to the wrestler's other state.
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
d = np.diff(A, axis=0)
falls = (d <= 0).all(0) & (d < 0).any(0)
v = A[:, :]
ok = falls & (A.min(0) >= 0) & (A.max(0) < 0x20000)
idx = np.where(ok)[0]
print('words that only fall:', len(idx))
for i in idx[:25]:
    print('  %#x : %s' % (0x02000000 + i * 4, ' '.join(str(int(x)) for x in A[:, i])))
