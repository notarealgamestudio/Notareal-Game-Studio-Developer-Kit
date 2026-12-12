"""spin1.py - read the spin degrees the game itself reports after a landing.

No internals: hold UP, ollie with B, hold LEFT for the whole air, land, and read the trick name and score the game shows.
The air time comes from obj+0xa4 going above zero and back to zero, so the degrees the game names can be divided by it.
"""
import struct
import sys

sys.path.insert(0, '.')
from pg import PG
from desmume.controls import Keys, keymask

STATE = sys.argv[1] if len(sys.argv) > 1 else '/tmp/sk8land/game1.dst'
WAIT = int(sys.argv[2]) if len(sys.argv) > 2 else 40
p = PG(STATE)
p.cycle(40)
OBJ = 0x2338618


def h():
    return struct.unpack('<i', bytes(p.emu.memory.unsigned[OBJ + 0xa4:OBJ + 0xa8]))[0]


p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(WAIT)
p.emu.input.keypad_add_key(keymask(Keys.KEY_B))
p.cycle(14)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_B))
p.emu.input.keypad_add_key(keymask(Keys.KEY_LEFT))

air = 0
peak = 0
for i in range(120):
    p.cycle(1)
    v = h()
    if v > 0:
        air += 1
        peak = max(peak, v)
    elif air > 0 and v == 0:
        break
p.emu.input.keypad_rm_key(keymask(Keys.KEY_LEFT))
print('air frames %d  peak %d = %.3f units' % (air, peak, peak / 65536.0))
for i, gap in enumerate((2, 8, 20, 40)):
    p.cycle(gap if i else 2)
    p.shot('/tmp/sk8land/trick%d.png' % i)
    if i == 0:
        p.emu.screenshot().convert('RGB').crop((0, 80, 210, 106)).resize((630, 78)).save('/tmp/sk8land/award.png')
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
print('shots written')
