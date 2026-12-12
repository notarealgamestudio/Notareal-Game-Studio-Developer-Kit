"""cam3.py - who calls the gameplay pad readers, and what object do they belong to?

cam2.py found the non-library readers of the pad struct: 0x020e2f48, 0x020e3038, 0x020e31a0, 0x020e3ae0, 0x020e3b1c
(all with r0 = 0x0217445c, the pad base), plus 0x02036144 and 0x020d95c0 on the released word. This probe breaks on
each of them while the character walks and logs r0-r8 and lr, looking for a register that points at a heap object
(0x022xxxxx / 0x023xxxxx). That object is the candidate player.
"""
import sys
sys.path.insert(0, '.')
from tf import TF

TARGETS = (0x020e2f48, 0x020e3038, 0x020e31a0, 0x020e3ae0, 0x020e3b1c, 0x02036144, 0x020d95c0)

p = TF()
reg = p.emu.memory.register_arm9
p.cycle(20)
seen = {}


def make(tag):
    def cb(a, s):
        k = (tag, reg.r14)
        if k not in seen:
            seen[k] = tuple(getattr(reg, 'r%d' % i) for i in range(9))
    return cb


for t in TARGETS:
    p.emu.memory.register_exec(t, make(t), 4)
p.cycle(30, 'UP')
for t in TARGETS:
    p.emu.memory.register_exec(t, None, 4)

print('hits: %d' % len(seen))
for (pc, lr), v in sorted(seen.items()):
    print('  pc %#010x lr %#010x  r0 %#010x r1 %#010x r2 %#010x r3 %#010x r4 %#010x r5 %#010x r6 %#010x r7 %#010x r8 %#010x'
          % ((pc, lr) + v))
