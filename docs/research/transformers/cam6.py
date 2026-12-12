"""cam6.py - the gameplay pad struct's own readers, and the objects they carry.

cam2.py showed the gameplay pad (0x020ab6b4) is read by 0x02036144 (r4 0x0228cc80, r5 0x0228cacc) and by 0x020d95c0
(r4 0x0216fcf8, r5 0x022445ec). cam5.py proved the character moves (18,932 screen pixels change on a walk) but the
earlier candidates do not change with it. This probe applies the same walk-only filter to these objects.
"""
import sys
import numpy as np
sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask

CANDS = (0x0228cc80, 0x0228cacc, 0x022445ec, 0x0216fcf8, 0x020ab3e4, 0x021740a4)
N = 0x1000

p = TF()
p.cycle(20)


def snap(base):
    return np.frombuffer(bytes(p.emu.memory.unsigned[base:base + N]), dtype='<i4').copy()


idle = []
for base in CANDS:
    S = [snap(base)]
    for i in range(3):
        p.cycle(6)
        S.append(snap(base))
    idle.append(np.stack(S).astype(np.int64))

p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
walk = []
for base in CANDS:
    S = [snap(base)]
    for i in range(3):
        p.cycle(10)
        S.append(snap(base))
    walk.append(np.stack(S).astype(np.int64))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))

for k, base in enumerate(CANDS):
    I, W = idle[k], walk[k]
    only = (W.max(0) != W.min(0)) & ~(I.max(0) != I.min(0))
    idx = np.where(only)[0]
    print('%#x: walk-only words %d' % (base, len(idx)))
    for i in idx[:12]:
        print('   +%#05x : %s' % (i * 4, ' '.join(str(int(v)) for v in W[:, i])))
