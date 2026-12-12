"""mtx2.py - who feeds the matrix stack, and which word in it is a position?

Two questions in one run, because booting this ROM is slow:

1. At the write to 0x22d3154, dump every register and the words at each RAM pointer in them. That names the parent,
   the child and the output without an exec breakpoint (exec breakpoints do not fire in this binding).
2. Walk the wrestler for 30 frames and list every word in 0x22d2000-0x22d3fff that ramps. A world matrix's
   translation column must be there.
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


def words(a, n=16):
    if not a or not (0x02000000 <= a < 0x02400000):
        return None
    try:
        return list(struct.unpack('<%di' % n, bytes(p.emu.memory.unsigned[a:a + 4 * n])))
    except Exception:
        return None


# 1. registers at the write
seen = []


def cb(a, s):
    if len(seen) < 3:
        seen.append([getattr(reg, 'r%d' % i) for i in range(13)] + [reg.sp, reg.r14, reg.r15])


p.emu.memory.register_write(0x22d3154, cb, 4)
p.cycle(2)
try:
    p.emu.memory.register_write(0x22d3154, None, 4)
except Exception:
    pass

NAMES = ['r%d' % i for i in range(13)] + ['sp', 'lr', 'pc']
for k, row in enumerate(seen):
    print('--- write %d' % k)
    print('   ' + ' '.join('%s %#x' % (NAMES[i], v) for i, v in enumerate(row)))
    for i, v in enumerate(row):
        w = words(v)
        if w:
            print('   %s @ %#x: %s' % (NAMES[i], v, ' '.join(str(x) for x in w[:16])))

# 2. walk and diff the stack
LO, HI = 0x22d2000, 0x22d4000
N = (HI - LO) // 4


def dump():
    return np.frombuffer(bytes(p.emu.memory.unsigned[LO:HI]), dtype='<i4').astype(np.int64).copy()


p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.emu.input.keypad_add_key(keymask(Keys.KEY_LEFT))
S = [dump()]
for _ in range(30):
    p.cycle(1)
    S.append(dump())
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_LEFT))

A = np.stack(S)
moved = [i for i in range(N) if A[:, i].max() != A[:, i].min()]
print('words in 0x22d2000-0x22d3fff that moved while walking: %d of %d' % (len(moved), N))
for i in moved[:24]:
    series = A[:, i]
    d = np.diff(series)
    print('  %#x  %s' % (LO + 4 * i, ' '.join(str(int(v)) for v in series[::3])))
