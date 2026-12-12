"""spin_vert18.py - the frame each degree tier appears on the pipe air, first digit counted.

LEFT (or RIGHT) is held for the whole air. Every frame prints the bright pixels in the first digit box (x 0-14) and in
the whole number box (x 0-40): a "1" is a few pixels, a "3" about twice as many, so the frame the tier changes is
directly visible.
"""
import struct
import sys

import numpy as np

sys.path.insert(0, '.')
from pg import PG
from desmume.controls import Keys, keymask

OBJ = 0x2338618
KEY = sys.argv[1].upper() if len(sys.argv) > 1 else 'LEFT'
UP, SPIN, B = (keymask(Keys.KEY_UP), keymask(getattr(Keys, 'KEY_' + KEY)),
               keymask(Keys.KEY_B))
p = PG('/tmp/sk8land/spine.dst')
p.cycle(40)
for _ in range(4):
    p.tap('A', n=8, gap=30)
p.emu.input.keypad_add_key(UP)
p.cycle(112)
p.emu.input.keypad_add_key(B)
p.cycle(10)
p.emu.input.keypad_rm_key(B)
p.cycle(2)
p.emu.input.keypad_add_key(SPIN)
for f in range(96):
    p.cycle(1)
    g = np.asarray(p.emu.screenshot().convert('L'), dtype=np.int16)
    d1 = int((g[166:192, 0:14] > 200).sum())
    tot = int((g[166:192, 0:40] > 200).sum())
    print('f%02d d1 %2d tot %3d' % (f, d1, tot))
p.emu.input.keypad_rm_key(SPIN)
p.emu.input.keypad_rm_key(UP)
