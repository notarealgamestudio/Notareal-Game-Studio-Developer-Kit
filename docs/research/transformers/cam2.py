"""cam2.py - the held word is only read by the library, so try the other words of the pad struct.

cam1.py showed that `+8` (held) is read only from inside the pad wrapper (pc 0x02026930). The gameplay code must read a
different word, or a copy. This probe watches every other word of both pad structs: +0xc, +0x10, +0x14 (pressed),
+0x18 (released), and also the whole struct start, while the character walks.
"""
import sys
sys.path.insert(0, '.')
from tf import TF

PADS = (0x02174460, 0x020ab6b4)
OFFS = (0x0, 0x4, 0xc, 0x10, 0x14, 0x18)
LIB = (0x020268c0, 0x0202696c, 0x02026920, 0x0202d5c8)

p = TF()
reg = p.emu.memory.register_arm9
p.cycle(20)
seen = {}


def make(tag):
    def cb(a, s):
        k = (tag, reg.r15, reg.r14)
        if k not in seen:
            seen[k] = (reg.r0, reg.r1, reg.r2, reg.r3)
    return cb


for pad in PADS:
    for off in OFFS:
        p.emu.memory.register_read(pad + off, make('%x+%x' % (pad, off)), 4)
p.cycle(30, 'UP')
for pad in PADS:
    for off in OFFS:
        p.emu.memory.register_read(pad + off, None, 4)

print('readers: %d' % len(seen))
for (tag, pc, lr), v in sorted(seen.items()):
    mark = 'LIB' if pc in LIB else ''
    print('  %s  pc %#010x  lr %#010x  r0 %#010x r1 %#010x r2 %#010x r3 %#010x  %s'
          % (tag, pc, lr, v[0], v[1], v[2], v[3], mark))
