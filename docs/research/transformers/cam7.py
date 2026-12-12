"""cam7.py - watch the geometry FIFO port, where the camera matrix has to go.

The DS 3D engine is fed through a write-only port at 0x04000400. Every matrix the game uses - including the view
(camera) matrix - is pushed through it. The bindings expose no GPU state, so this is the only way to see the camera.

First step: log the first writes to the port with their registers, to learn which register carries the command word and
which instruction does the store.
"""
import sys
sys.path.insert(0, '.')
from tf import TF

p = TF()
reg = p.emu.memory.register_arm9
p.cycle(20)
rows = []


def cb(a, s):
    if len(rows) < 24:
        rows.append((reg.r15, reg.r0, reg.r1, reg.r2, reg.r3, reg.r14))


p.emu.memory.register_write(0x04000400, cb, 4)
p.cycle(2)
try:
    p.emu.memory.register_write(0x04000400, None, 4)
except Exception:
    pass
print('writes seen: %d' % len(rows))
for pc, r0, r1, r2, r3, lr in rows:
    print('  pc %#010x lr %#010x  r0 %#010x r1 %#010x r2 %#010x r3 %#010x' % (pc, lr, r0, r1, r2, r3))
