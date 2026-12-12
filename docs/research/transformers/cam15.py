"""cam15.py - the render context behind the display list.

cam14.py decoded the submit path: it reads a context pointer from r7, takes the display list from [ctx+0x4c] and its
length from [ctx+0x50], and starts DMA3 into 0x04000400. That context is the renderer's own struct and is the best
remaining place for the camera. This probe breaks there, takes r7, and dumps the struct as words and as 1.3.12 fixed
point, looking for a position, a look-at target and angles.
"""
import sys
import struct
sys.path.insert(0, '.')
from tf import TF

p = TF()
reg = p.emu.memory.register_arm9
p.cycle(20)
seen = []


def cb(a, s):
    if not seen:
        seen.append(reg.r7)


p.emu.memory.register_exec(0x01ff9b48, cb, 4)
p.cycle(3)
try:
    p.emu.memory.register_exec(0x01ff9b48, None, 4)
except Exception:
    pass
print('r7 seen: %s' % [hex(x) for x in seen])
if seen:
    ctx = seen[0]
    print('context %#010x' % ctx)
    raw = bytes(p.emu.memory.unsigned[ctx:ctx + 0x200])
    for off in range(0, 0x200, 16):
        w = struct.unpack('<4I', raw[off:off + 16])
        f = struct.unpack('<4i', raw[off:off + 16])
        fx = [v / 4096.0 for v in f]
        print('  +%#05x  %s | 1.3.12 %s' % (off, ' '.join('%08x' % x for x in w),
                                            ' '.join('%9.3f' % v for v in fx)))
