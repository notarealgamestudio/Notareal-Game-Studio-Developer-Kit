"""spin2.py - how many degrees does the game award for a given number of spin frames?

One ollie with LEFT held for the whole air gave 180 degrees and a score of 75, over a 35-frame air. This checks that the
award depends on how long LEFT is held: three trials with LEFT held for 15, 25 and 35 frames of the air.

The output of each trial is a 3x crop of the trick line on the top screen, so the degrees and the score can be read.
"""
import struct
import sys

sys.path.insert(0, '.')
from pg import PG
from desmume.controls import Keys, keymask

HOLDS = [int(a) for a in sys.argv[1:]] or [15, 25, 40]
p = PG('/tmp/sk8land/game1.dst')
p.cycle(40)
OBJ = 0x2338618


def h():
    return struct.unpack('<i', bytes(p.emu.memory.unsigned[OBJ + 0xa4:OBJ + 0xa8]))[0]


for hold in HOLDS:
    p.emu.savestate.load_file('/tmp/sk8land/game1.dst')
    p.cycle(40)
    p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
    p.cycle(50)
    p.emu.input.keypad_add_key(keymask(Keys.KEY_B))
    p.cycle(14)
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_B))
    p.emu.input.keypad_add_key(keymask(Keys.KEY_LEFT))
    p.cycle(hold)
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_LEFT))
    air = 0
    peak = 0
    for i in range(120):
        p.cycle(1)
        v = h()
        if v > 0:
            air += 1
            peak = max(peak, v)
        elif air and v == 0:
            break
    p.cycle(2)
    im = p.emu.screenshot().convert('RGB').crop((0, 168, 200, 190)).resize((600, 66))
    im.save('/tmp/sk8land/award_%d.png' % hold)
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
    print('hold %d: remaining air %d peak %.3f -> /tmp/sk8land/award_%d.png' % (
        hold, air, peak / 65536.0, hold))
