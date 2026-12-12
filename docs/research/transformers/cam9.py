"""cam9.py - catch the display list at the moment the DMA starts.

Reading the DMA registers after the frame gives a stale source (cam8.py decoded 85 words of something that is not a
display list). The transfer starts when the game writes the DMA3 control register, 0x040000DC. This probe breaks on that
write, reads the source address and the count straight away, and decodes the list while it is still the live one.
"""
import sys
import struct
sys.path.insert(0, '.')
from tf import TF

p = TF()
reg = p.emu.memory.register_arm9
p.cycle(20)
grabbed = []


def u32(a):
    return struct.unpack('<I', bytes(p.emu.memory.unsigned[a:a + 4]))[0]


def cb(a, s):
    if grabbed:
        return
    src = u32(0x040000D4)
    cnt = u32(0x040000DC) & 0x1FFFFF
    if 0x02000000 <= src < 0x02400000 and 4 < cnt < 0x8000:
        grabbed.append((src, cnt, reg.r15, reg.r14))


p.emu.memory.register_write(0x040000DC, cb, 4)
p.cycle(3)
try:
    p.emu.memory.register_write(0x040000DC, None, 4)
except Exception:
    pass
print('grabbed: %d' % len(grabbed))
for src, cnt, pc, lr in grabbed:
    print('list %#010x  %d words  (started from pc %#010x lr %#010x)' % (src, cnt, pc, lr))
    words = struct.unpack('<%dI' % cnt, bytes(p.emu.memory.unsigned[src:src + cnt * 4]))
    print('first 16: %s' % ' '.join('%08x' % w for w in words[:16]))
    found = 0
    for i, w in enumerate(words):
        if (w & 0xFF) in (0x16, 0x17) and i + 17 < len(words):
            n = 16 if (w & 0xFF) == 0x16 else 12
            m = [struct.unpack('<i', struct.pack('<I', words[i + 1 + k]))[0] / 4096.0 for k in range(n)]
            print('  cmd %#04x at +%#x: %s' % (w & 0xFF, i * 4, ' '.join('%.2f' % v for v in m)))
            found += 1
            if found >= 8:
                break
    print('  matrix loads: %d' % found)
