"""cam12.py - is a 16-bit ramp a position or a clock?

cam10.py found 615 monotone 16-bit ramps. A position stops when the character stops; a clock keeps going. This probe
samples the best candidates while walking and then while standing still, and dumps the neighbourhood of the cleanest one
(0x22cfe90, which ramps by exactly 2560 every ten frames) as halfwords and words.
"""
import sys
import struct
sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask

CANDS = (0x22cfe90, 0x2156244, 0x22e34d4, 0x226bbd8, 0x22eb92c)

p = TF()
p.cycle(20)


def h(a):
    return struct.unpack('<h', bytes(p.emu.memory.unsigned[a:a + 2]))[0]


def row(tag):
    print('%s %s' % (tag, ' '.join('%s=%d' % (hex(a), h(a)) for a in CANDS)))


row('idle  ')
p.cycle(20)
row('idle  ')
p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(20)
row('walk  ')
p.cycle(20)
row('walk  ')
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
p.cycle(20)
row('stop  ')
p.cycle(20)
row('stop  ')

print('--- around 0x22cfe90 ---')
base = 0x22cfe60
for a in range(base, base + 0x60, 8):
    w = struct.unpack('<4h', bytes(p.emu.memory.unsigned[a:a + 8]))
    print('  %#x  %s' % (a, ' '.join('%6d' % v for v in w)))
