"""cam13.py - parse the display list as a GX command stream and pull out the matrices.

cam9.py grabbed the live list (2247 words at 0x02290bac, DMA3 into 0x04000400) but scanning for 0x16 anywhere hits
vertex data. This probe walks the stream properly: every GX command is one byte plus a fixed number of parameter words,
so the list can be decoded end to end. Every matrix load is printed as 1.3.12 fixed point (value / 4096), which is how
the DS stores them.

The view (camera) matrix is the one whose translation is the camera's position; the projection matrix has no translation.
"""
import sys
import struct
sys.path.insert(0, '.')
from tf import TF

# opcode -> parameter words, from the DS GX command list
LEN = {
    0x10: 1, 0x11: 0, 0x12: 1, 0x13: 1, 0x14: 1, 0x15: 0,
    0x16: 16, 0x17: 12, 0x18: 16, 0x19: 12, 0x1A: 9, 0x1B: 3, 0x1C: 3,
    0x20: 1, 0x21: 1, 0x22: 1, 0x23: 2, 0x24: 1, 0x25: 1, 0x26: 1, 0x27: 1, 0x28: 1,
    0x29: 1, 0x2A: 1, 0x2B: 1, 0x30: 1, 0x31: 1, 0x32: 1, 0x33: 1, 0x34: 32,
    0x40: 1, 0x41: 0, 0x50: 1, 0x60: 1, 0x70: 3, 0x71: 2, 0x72: 1,
}

p = TF()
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
        grabbed.append((src, cnt))


p.emu.memory.register_write(0x040000DC, cb, 4)
p.cycle(3)
try:
    p.emu.memory.register_write(0x040000DC, None, 4)
except Exception:
    pass

if not grabbed:
    print('no list grabbed')
    raise SystemExit
src, cnt = grabbed[0]
raw = bytes(p.emu.memory.unsigned[src:src + cnt * 4])
print('list %#010x  %d words' % (src, cnt))

i = 0
mats = []
while i < len(raw):
    op = raw[i]
    n = LEN.get(op)
    if n is None:
        print('unknown opcode %#04x at byte %#x - stop' % (op, i))
        break
    if op in (0x16, 0x17, 0x18, 0x19):
        vals = []
        for k in range(n):
            w = struct.unpack('<i', raw[i + 1 + k * 4:i + 5 + k * 4])[0]
            vals.append(w / 4096.0)
        mats.append((op, i, vals))
    i += 1 + n * 4

print('matrix commands: %d' % len(mats))
for op, off, v in mats[:10]:
    print('  op %#04x at +%#x' % (op, off))
    for r in range(0, len(v), 4):
        print('     %s' % ' '.join('%9.3f' % x for x in v[r:r + 4]))
