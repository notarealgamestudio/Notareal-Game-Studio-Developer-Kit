"""cam10.py - a monotone-ramp scan of main RAM while the character walks.

The previous pass required an exactly constant step, which a camera that accelerates never gives. This probe takes five
samples ten frames apart while walking, keeps words that move in one direction every sample with a step between 1,000
and 200,000 (0.015 to 3 units a frame in 16.16), and drops anything that also moves while standing still.
"""
import sys
import numpy as np
sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask

p = TF()
p.cycle(20)


def snap():
    return np.frombuffer(p.raw(), dtype='<i4').copy()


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
ok = mono & (mag > 40) & (mag < 200000) & ~idle_moves
idx = np.where(ok)[0]
print('monotone 32-bit ramps: %d' % len(idx))
order = sorted(((abs(int(step[i])), int(i)) for i in idx), reverse=True)[:14]
for s, i in order:
    print('  %#x step %d : %s' % (0x02000000 + i * 4, s, ' '.join(str(int(v)) for v in A[:, i])))

# 8.8 fixed point in a halfword: 0.1 units a frame is 26, so the threshold has to be small.
H = np.stack(W).view('<i2').astype(np.int64)
dh = np.diff(H, axis=0)
monoh = ((dh > 0).all(0) | (dh < 0).all(0))
magh = np.abs(dh.mean(0))
okh = monoh & (magh > 8) & (magh < 3000)
idxh = np.where(okh)[0]
print('monotone 16-bit ramps: %d' % len(idxh))
for s, i in sorted(((abs(int(magh[i])), int(i)) for i in idxh), reverse=True)[:10]:
    print('  %#x step %d : %s' % (0x02000000 + i * 2, s, ' '.join(str(int(v)) for v in H[:, i])))
