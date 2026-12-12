"""bones2.py - look for the bone chain in the high region, with a scale-free test.

bones1.py found 1463 orthonormal 3x3 bases in main RAM and none of them turns faster than 2.9 degrees a frame, so the
chain is not there in 1.3.12 form. This run widens the search: the high region 0x027c0000-0x027fffff, and a test that
accepts any scale (equal row lengths, near-zero dot products), so a 1.19 or 4.12 matrix would be caught too.
"""
import math
import struct
import sys

import numpy as np

sys.path.insert(0, '.')
from pg import PG
from desmume.controls import Keys, keymask

p = PG('/tmp/sk8land/game1.dst')
p.cycle(40)
OBJ = 0x2338618
LO, HI = 0x027c0000, 0x02800000


def h():
    return struct.unpack('<i', bytes(p.emu.memory.unsigned[OBJ + 0xa4:OBJ + 0xa8]))[0]


def dump():
    return np.frombuffer(bytes(p.emu.memory.unsigned[LO:HI]), dtype='<i4').astype(np.int64)


p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(40)
p.emu.input.keypad_add_key(keymask(Keys.KEY_B))
p.cycle(14)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_B))
p.emu.input.keypad_add_key(keymask(Keys.KEY_LEFT))

W = dump()
n = len(W) - 9
a = [W[i:n + i] for i in range(9)]
n0 = a[0] ** 2 + a[1] ** 2 + a[2] ** 2
n1 = a[3] ** 2 + a[4] ** 2 + a[5] ** 2
n2 = a[6] ** 2 + a[7] ** 2 + a[8] ** 2
d01 = a[0] * a[3] + a[1] * a[4] + a[2] * a[5]
d02 = a[0] * a[6] + a[1] * a[7] + a[2] * a[8]
d12 = a[3] * a[6] + a[4] * a[7] + a[5] * a[8]
small = (n0 > 100000) & (n0 < 10000000)
eq = (np.abs(n0 - n1) < n0 // 20) & (np.abs(n0 - n2) < n0 // 20)
orth = (np.abs(d01) < n0 // 12) & (np.abs(d02) < n0 // 12) & (np.abs(d12) < n0 // 12)
cand = np.where(small & eq & orth)[0]
print('high-region bases found:', len(cand))

frames = []
for i in range(10):
    p.cycle(1)
    frames.append((h(), dump()))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_LEFT))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
print('heights:', ' '.join(str(f[0]) for f in frames))

best = []
for c in cand:
    m = np.array([f[1][c:c + 9].reshape(3, 3) for f in frames], dtype=float)
    worst = 0.0
    for r in range(3):
        yy = [math.degrees(math.atan2(m[k, r, 0], m[k, r, 2])) for k in range(len(frames))]
        for u, v in zip(yy, yy[1:]):
            d = v - u
            while d > 90:
                d -= 180
            while d < -90:
                d += 180
            worst = max(worst, abs(d))
    best.append((worst, int(c)))
best.sort(reverse=True)
for mag, c in best[:8]:
    print('base %#x  fastest row yaw step %.2f' % (LO + c * 4, mag))
