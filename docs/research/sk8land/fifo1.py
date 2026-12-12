"""fifo1.py - catch the model matrix two ways in one boot.

Route A: a write breakpoint on the geometry FIFO port 0x04000400. On this hardware the data usually arrives by DMA, and a
CPU write breakpoint does not see DMA, so this may fire zero times.

Route B: the skater's position is obj+0x9c (x), obj+0xa0 (z), obj+0xa4 (height), all 16.16. A model matrix must carry
that position in its translation. So scan the whole 4 MB for three words that match the position, in exact 16.16 and in
the 1.3.12 form (>>4), and report where they sit together.

Usage: fifo1.py [spin]   - with `spin`, LEFT is held so the model yaws while the frame is scanned.
"""
import struct
import sys

import numpy as np

sys.path.insert(0, '.')
from pg import PG
from desmume.controls import Keys, keymask

SPIN = 'spin' in sys.argv

p = PG()
p.cycle(40)
OBJ = 0x2338618


def w(o):
    return struct.unpack('<i', bytes(p.emu.memory.unsigned[OBJ + o:OBJ + o + 4]))[0]


p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(50)
p.emu.input.keypad_add_key(keymask(Keys.KEY_B))
p.cycle(14)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_B))
if SPIN:
    p.emu.input.keypad_add_key(keymask(Keys.KEY_LEFT))
p.cycle(8)

reg = p.emu.memory.register_arm9
hits = {}


def cb(a, s):
    k = (reg.r15, reg.r14, reg.r0)
    hits[k] = hits.get(k, 0) + 1


p.emu.memory.register_write(0x04000400, cb, 4)
p.cycle(4)
try:
    p.emu.memory.register_write(0x04000400, None, 4)
except Exception:
    pass
print('FIFO write breakpoint hits:', sum(hits.values()))
for (pc, lr, r0), c in sorted(hits.items(), key=lambda kv: -kv[1])[:6]:
    print('  pc %#010x lr %#010x r0 %#x x%d' % (pc, lr, r0, c))

x, z, h = w(0x9c), w(0xa0), w(0xa4)
print('skater position  16.16: %d %d %d   (units %.3f %.3f %.3f)' % (x, z, h, x / 65536.0, z / 65536.0, h / 65536.0))
W = np.frombuffer(p.raw(), dtype='<i4').astype(np.int64)
print('words scanned:', len(W))

for name, div in (('16.16', 1), ('1.3.12', 16), ('1.4.12', 8)):
    vx, vz, vh = x // div, z // div, h // div
    found = []
    for v in (vx, vz, vh):
        idx = np.where(W == v)[0]
        found.append(idx)
    n = min(len(a) for a in found)
    print('%s: matches x %d, z %d, h %d' % (name, len(found[0]), len(found[1]), len(found[2])))
    if n == 0:
        continue
    bases = set()
    for ix in found[0]:
        for iz in found[1]:
            for ih in found[2]:
                if abs(int(iz) - int(ix)) <= 0x40 and abs(int(ih) - int(ix)) <= 0x40:
                    bases.add(int(ix) // 4 * 4)
    for b in sorted(bases)[:6]:
        print('   candidate base %#x: %s' % (0x02000000 + b * 4,
                                              ' '.join(str(v) for v in W[max(0, b - 4):b + 16])))

if SPIN:
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_LEFT))
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
