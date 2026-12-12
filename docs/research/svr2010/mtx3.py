"""mtx3.py - two routes to the wrestler roots in one boot.

1. A read breakpoint on the pad held-keys word 0x21691bc names the code that consumes the pad and the object it
   belongs to. That object is the match, and the match holds both wrestlers.
2. A straight walk (UP only, no turn) and a diff of 0x22d2000-0x22d3fff: a world matrix's translation must ramp
   monotonically with a constant step while the wrestler walks in a straight line.
"""
import struct
import sys

import numpy as np

sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/live.dst')
reg = p.emu.memory.register_arm9
p.cycle(5)

hits = {}


def cb(a, s):
    k = (reg.r15, reg.r14, reg.r0, reg.r1, reg.r2, reg.r3)
    hits[k] = hits.get(k, 0) + 1


p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.emu.memory.register_read(0x21691bc, cb, 4)
p.cycle(4)
try:
    p.emu.memory.register_read(0x21691bc, None, 4)
except Exception:
    pass

print('readers of the pad held word:', sum(hits.values()), 'unique', len(hits))
for (pc, lr, r0, r1, r2, r3), c in sorted(hits.items(), key=lambda kv: -kv[1])[:14]:
    print('  pc %#010x lr %#010x r0 %#x r1 %#x r2 %#x r3 %#x  x%d' % (pc, lr, r0, r1, r2, r3, c))

LO, HI = 0x22d2000, 0x22d4000


def dump():
    return np.frombuffer(bytes(p.emu.memory.unsigned[LO:HI]), dtype='<i4').astype(np.int64).copy()


S = [dump()]
for _ in range(40):
    p.cycle(1)
    S.append(dump())
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
A = np.stack(S)
N = A.shape[1]
dd = np.diff(A, axis=0)
step = dd[0]
ramp = (dd == step).all(0) & (np.abs(step) > 4)
idx = np.where(ramp)[0]
print('constant-step words in 0x22d2000-0x22d3fff while walking straight:', len(idx))
for i in idx[:16]:
    print('  %#x step %d  %s' % (LO + 4 * i, step[i], ' '.join(str(int(v)) for v in A[::4, i])))
