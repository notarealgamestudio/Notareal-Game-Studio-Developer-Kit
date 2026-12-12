"""mtx6.py - find the wrestlers by watching the translation rows in the packed matrix list.

0x02001fbc is not the multiply: it is a packer (four times: ldm r0!, {r2,r3,ip}; add r0,r0,#4; stm r1!, {r2,r3,ip}),
called 57 times in 2 frames from lr 0x02025abc with r1 walking up a 48-byte grid from 0x22d2e30. Each packed matrix is
12 words: three rotation rows and a translation row, e.g. at 0x22d2e30

    3974 318 942 | -950 2374 3200 | -294 -3324 2376 | 68731 59327 -50342

The rotation rows have norm about 4096 (1.3.12). So the last row is a position. Walk the wrestler and see which slots
in that grid move.
"""
import struct
import sys

import numpy as np

sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/live.dst')
p.cycle(5)

BASE = 0x22d2e30
STRIDE = 0x30
SLOTS = 40
LO, HI = BASE, BASE + STRIDE * SLOTS


def slots():
    w = np.frombuffer(bytes(p.emu.memory.unsigned[LO:HI]), dtype='<i4').astype(np.int64)
    return w.reshape(SLOTS, 12)


p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
S = [slots()]
for _ in range(40):
    p.cycle(1)
    S.append(slots())
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
A = np.stack(S)  # frames x slots x 12

for k in range(SLOTS):
    tr = A[:, k, 9:12]
    span = tr.max(0) - tr.min(0)
    if span.max() > 2:
        rows = [float(np.linalg.norm(A[0, k, r * 3:r * 3 + 3])) for r in range(3)]
        print('slot %d @ %#x  rotation norms %.0f %.0f %.0f' % (k, BASE + STRIDE * k, *rows))
        print('   translation over 40 frames (every 4th):')
        print('   ' + ' | '.join('%d %d %d' % tuple(tr[i]) for i in range(0, len(tr), 4)))
        print('   xyz/4096 first %.2f %.2f %.2f  last %.2f %.2f %.2f' % (
            tr[0][0] / 4096.0, tr[0][1] / 4096.0, tr[0][2] / 4096.0,
            tr[-1][0] / 4096.0, tr[-1][1] / 4096.0, tr[-1][2] / 4096.0))
