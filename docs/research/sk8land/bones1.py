"""bones1.py - find the bone that carries the spin, by scanning for rotating bases.

The skater's pose basis and his render node both lack a yaw, so the rotation lives below them, in the bone chain. A bone
matrix is a 3x3 of 1.3.12 words whose rows are orthonormal with norm 4096. Find every such window in main RAM once, then
sample only those addresses each frame through a spin and report the ones that turn.

Efficiency: the candidate scan is one vectorised pass over 1 MB of words; the per-frame cost is only the candidates.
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


def h():
    return struct.unpack('<i', bytes(p.emu.memory.unsigned[OBJ + 0xa4:OBJ + 0xa8]))[0]


p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(40)
p.emu.input.keypad_add_key(keymask(Keys.KEY_B))
p.cycle(14)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_B))
p.emu.input.keypad_add_key(keymask(Keys.KEY_LEFT))

W = np.frombuffer(p.raw(), dtype='<i4').astype(np.int64)
n = len(W) - 9
w0, w1, w2 = W[0:n], W[1:n + 1], W[2:n + 2]
w3, w4, w5 = W[3:n + 3], W[4:n + 4], W[5:n + 5]
w6, w7, w8 = W[6:n + 6], W[7:n + 7], W[8:n + 8]

n0 = w0 * w0 + w1 * w1 + w2 * w2
n1 = w3 * w3 + w4 * w4 + w5 * w5
n2 = w6 * w6 + w7 * w7 + w8 * w8
d01 = w0 * w3 + w1 * w4 + w2 * w5
d02 = w0 * w6 + w1 * w7 + w2 * w8
d12 = w3 * w6 + w4 * w7 + w5 * w8

ok = ((np.abs(n0 - 16777216) < 5000000) & (np.abs(n1 - 16777216) < 5000000) &
      (np.abs(n2 - 16777216) < 5000000) &
      (np.abs(d01) < 2000000) & (np.abs(d02) < 2000000) & (np.abs(d12) < 2000000))
cand = np.where(ok)[0]
print('orthonormal bases found:', len(cand))

if len(cand) == 0:
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_LEFT))
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
    raise SystemExit

if len(cand) > 4000:
    cand = cand[:: max(1, len(cand) // 4000)]
    print('sampled down to', len(cand))

frames = []
for i in range(12):
    p.cycle(1)
    frames.append((h(), np.frombuffer(p.raw(), dtype='<i4').astype(np.int64)))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_LEFT))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))

print('heights during the sample:', ' '.join(str(f[0]) for f in frames))

best = []
for a in cand:
    m = np.array([f[1][a:a + 9].reshape(3, 3) for f in frames], dtype=float)
    yaws = []
    for r in range(3):
        yy = [math.degrees(math.atan2(m[k, r, 0], m[k, r, 2])) for k in range(len(frames))]
        steps = []
        for u, v in zip(yy, yy[1:]):
            d = v - u
            while d > 90:
                d -= 180
            while d < -90:
                d += 180
            steps.append(d)
        yaws.append(max(steps, key=abs))
    peak = max(yaws, key=abs)
    best.append((abs(peak), int(a), yaws, peak))

best.sort(reverse=True)
for mag, a, yaws, peak in best[:8]:
    print('base %#x  rows yaw steps %s' % (0x02000000 + a * 4, ' '.join('%.2f' % y for y in yaws)))
