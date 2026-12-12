"""cam16.py - the four structs the render context points at.

cam15.py found the render context at 0x022909fc with the display list embedded at +0x1b0, and four pointers at its
start: 0x02097498, 0x020afbc0, 0x02290b38, 0x02251b40. A camera is usually one of these. This probe dumps each one as
words and as 1.3.12 fixed point, and samples them twice while walking so a moving one stands out.
"""
import sys
import struct
sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask

CTX = 0x022909fc
p = TF()
p.cycle(20)


def u32(a):
    return struct.unpack('<I', bytes(p.emu.memory.unsigned[a:a + 4]))[0]


ptrs = [u32(CTX + 4 * i) for i in range(4)]
print('pointers: %s' % [hex(x) for x in ptrs])


def dump(a, n=0x80):
    raw = bytes(p.emu.memory.unsigned[a:a + n])
    out = []
    for off in range(0, n, 16):
        w = struct.unpack('<4I', raw[off:off + 16])
        f = struct.unpack('<4i', raw[off:off + 16])
        out.append('  +%#05x  %s | %s' % (off, ' '.join('%08x' % x for x in w),
                                          ' '.join('%9.3f' % (v / 4096.0) for v in f)))
    return out


for a in ptrs:
    if not (0x02000000 <= a < 0x02400000):
        print('%#010x not in main RAM' % a)
        continue
    print('--- %#010x ---' % a)
    for line in dump(a):
        print(line)
