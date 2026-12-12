"""spin3.py - the frame the game's own "180" text appears.

The trick line sits at the bottom of the top screen: "180" at about x 8-45, the score at about x 120-140, y 168-190.
Counting bright pixels in that box every frame during one ollie tells us the exact frame the game shows 180 degrees.
That frame, against the frame the ollie leaves the ground, is the spin rate in degrees a frame - the game's own number,
not a memory reading.
"""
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

for i in range(60):
    p.cycle(1)
    g = np.asarray(p.emu.screenshot().convert('L'), dtype=np.int16)
    box = g[168:190, 0:60]
    bright = int((box > 200).sum())
    print('f%02d  height %6d  bright %3d' % (i, h(), bright))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_LEFT))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
