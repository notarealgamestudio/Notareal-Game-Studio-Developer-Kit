"""cam11.py - the same ramp scan over the high region, where this game keeps its per-frame state.

cam10.py found no monotone 16.16 ramp anywhere in the 4 MB of main RAM while the character walked, and the previous
pass found no float either. The input copy destinations live at 0x027e2xxx, outside main RAM, so this probe scans
0x027c0000-0x027fffff for both float and 16.16 ramps.
"""
import sys
import numpy as np
sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask

LO, HI = 0x027C0000, 0x02800000
p = TF()
p.cycle(20)


def snap():
    return np.frombuffer(bytes(p.emu.memory.unsigned[LO:HI]), dtype='<i4').copy()


idle = [snap()]
for i in range(2):
    p.cycle(10)
    idle.append(snap())
I = np.stack(idle).astype(np.int64)
idle_moves = (I.max(0) != I.min(0))

p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
W = [snap()]
for i in range(4):
    p.cycle(10)
    W.append(snap())
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
A = np.stack(W).astype(np.int64)
d = np.diff(A, axis=0)
step = d.mean(0)
mono = ((d > 0).all(0) | (d < 0).all(0))
mag = np.abs(step)
ok = mono & (mag > 300) & (mag < 200000) & ~idle_moves
idx = np.where(ok)[0]
print('high region int ramps: %d' % len(idx))
for s, i in sorted(((abs(int(step[i])), int(i)) for i in idx), reverse=True)[:10]:
    print('  %#x step %d : %s' % (LO + i * 4, s, ' '.join(str(int(v)) for v in A[:, i])))

F = A.view('<f4') if A.dtype == np.int64 else None
Af = np.stack(W).view('<f4') if False else None
raw = np.stack(W)
fl = raw.view('<f4')
df = np.diff(fl, axis=0)
monof = ((df > 0).all(0) | (df < 0).all(0))
magf = np.abs(df.mean(0))
okf = monof & (magf > 0.005) & (magf < 3.0) & np.isfinite(fl).all(0) & (np.abs(fl).max(0) < 5000)
idx = np.where(okf)[0]
print('high region float ramps: %d' % len(idx))
for s, i in sorted(((float(magf[i]), int(i)) for i in idx), reverse=True)[:10]:
    print('  %#x : %s' % (LO + i * 4, ' '.join('%.3f' % v for v in fl[:, i])))
