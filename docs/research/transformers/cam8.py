"""cam8.py - read the display list the game DMAs into the 3D engine.

cam7.py showed the geometry port (0x04000400) is written by DMA, so the command words never sit in a register. The DMA
registers do hold the source: channel 3 has SAD 0x0228ef50 and DAD 0x04000400. This probe reads that source and decodes
the list, printing every matrix-load command (0x16 = MTX_LOAD_4x4, 0x17 = MTX_LOAD_4x3) as 1.3.12 fixed point.
"""
import sys
import struct
sys.path.insert(0, '.')
from tf import TF

p = TF()
p.cycle(20)


def u32(a):
    return struct.unpack('<I', bytes(p.emu.memory.unsigned[a:a + 4]))[0]


for ch, base in (('3', 0x040000D4), ('4', 0x040000E0)):
    print('DMA%s SAD %#010x  DAD %#010x  CNT %#010x' % (ch, u32(base), u32(base + 4), u32(base + 8)))

src = u32(0x040000D4)
cnt = u32(0x040000DC) & 0x1FFFFF
print('list at %#010x, %d words' % (src, cnt))
if 0x02000000 <= src < 0x02400000 and 0 < cnt < 0x4000:
    words = struct.unpack('<%dI' % cnt, bytes(p.emu.memory.unsigned[src:src + cnt * 4]))
    print('words: %s' % ' '.join('%08x' % w for w in words[:24]))
    found = 0
    for i, w in enumerate(words):
        if (w & 0xFF) in (0x16, 0x17) and i + 17 < len(words):
            n = 16 if (w & 0xFF) == 0x16 else 12
            m = [struct.unpack('<i', struct.pack('<I', words[i + 1 + k]))[0] / 4096.0 for k in range(n)]
            print('cmd %#04x at +%#x: %s' % (w & 0xFF, i * 4, ' '.join('%.2f' % v for v in m)))
            found += 1
            if found >= 8:
                break
    print('matrix loads found: %d' % found)
