"""cam4.py - which of the candidate objects holds the player's position?

cam3.py gave three heap/static candidates that the gameplay pad readers carry: 0x02209ae4, 0x022cfa90 and 0x021714d4.
For each one, sample 4 KB five times while the character walks and keep the words that ramp in one direction with a
steady step. A position ramps; a buffer refill jumps.
"""
import sys
import numpy as np
sys.path.insert(0, '.')
from tf import TF

CANDS = (0x02209ae4, 0x022cfa90, 0x021714d4)
N = 0x1000

p = TF()
p.cycle(20)


def snap(base):
    return np.frombuffer(bytes(p.emu.memory.unsigned[base:base + N]), dtype='<i4').copy()


p.emu.input.keypad_add_key(__import__('desmume.controls', fromlist=['Keys']).keymask(
    __import__('desmume.controls', fromlist=['Keys']).Keys.KEY_UP))
p.cycle(20)
for base in CANDS:
    S = [snap(base)]
    for i in range(4):
        p.cycle(8)
        S.append(snap(base))
    A = np.stack(S).astype(np.int64)
    d = np.diff(A, axis=0)
    step = d[0]
    same = (d == step).all(0) & (np.abs(step) > 0)
    idx = np.where(same)[0]
    print('%#x: steady words %d' % (base, len(idx)))
    for i in idx[:10]:
        print('   +%#05x step %d : %s' % (i * 4, step[i], ' '.join(str(int(v)) for v in A[:, i])))
p.emu.input.keypad_rm_key(__import__('desmume.controls', fromlist=['Keys']).keymask(
    __import__('desmume.controls', fromlist=['Keys']).Keys.KEY_UP))
