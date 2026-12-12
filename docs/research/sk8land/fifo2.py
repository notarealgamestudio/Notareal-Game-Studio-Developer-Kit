"""fifo2.py - follow the scene node that carries the skater's position through a spin.

fifo1.py found the position triple (x, z, height) as three consecutive words at 0x232a6c0 and 0x232d070, with values in
the 1.3.12 range (about 4096 = 1.0) just before them. That is a node: a rotation basis followed by a position, which is
exactly the model matrix. Sample those bytes every frame while the skater spins and read the yaw.

The yaw of a 3x3 basis: with rows (r0, r1, r2), the model's forward axis in the ground plane is the projection of the
basis onto x/z. If the basis is built as [right; up; forward] the yaw is atan2(right.z, right.x); if it is
[forward; up; right] the yaw is atan2(f.z, f.x). Both are printed so the direction can be told apart.
"""
import math
import struct
import sys

import numpy as np

sys.path.insert(0, '.')
from pg import PG
from desmume.controls import Keys, keymask

p = PG()
p.cycle(40)
OBJ = 0x2338618


def w(o):
    return struct.unpack('<i', bytes(p.emu.memory.unsigned[OBJ + o:OBJ + o + 4]))[0]


def win(a, n=32):
    return struct.unpack('<%di' % n, bytes(p.emu.memory.unsigned[a:a + 4 * n]))


p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(50)
p.emu.input.keypad_add_key(keymask(Keys.KEY_B))
p.cycle(14)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_B))
p.emu.input.keypad_add_key(keymask(Keys.KEY_LEFT))

A0 = 0x232a680
B0 = 0x232d030
rows = []
for i in range(14):
    p.cycle(1)
    rows.append((w(0xa4), win(A0, 40), win(B0, 44)))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_LEFT))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))

for label, idx in (('0x232a680', 1), ('0x232d030', 2)):
    M = np.array([r[idx] for r in rows])
    print('=== %s  (height column: %s)' % (label, ' '.join(str(r[0]) for r in rows)))
    changed = [i for i in range(M.shape[1]) if M[:, i].max() != M[:, i].min()]
    print('  words that change: %d -> %s' % (len(changed), ' '.join('%d' % i for i in changed[:20])))
    print('  first frame: %s' % ' '.join(str(v) for v in M[0]))
    print('  last frame : %s' % ' '.join(str(v) for v in M[-1]))
    for i in changed[:6]:
        print('  word %d (addr %#x): %s' % (i, (A0 if idx == 1 else B0) + 4 * i,
                                            ' '.join('%d' % v for v in M[:, i])))
