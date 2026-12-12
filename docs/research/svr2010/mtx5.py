"""mtx5.py - break the real entry of the matrix multiply.

0x02001ff0 is mid-function. The call that writes the stack word 0x22d3154 returns to lr 0x02025abc, and the
instruction before that is `bl 0x02001fbc` at 0x02025ab8. So the routine starts at 0x02001fbc.

This run disassembles it and breaks there, dumping the three argument matrices.
"""
import struct
import sys

sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR
import capstone

p = SVR(state='/tmp/wr/live.dst')
reg = p.emu.memory.register_arm9
p.cycle(5)

md = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_ARM)
print('=== 0x02001fbc')
for i in md.disasm(bytes(p.emu.memory.unsigned[0x02001fbc:0x02002000]), 0x02001fbc):
    print('%#010x  %-8s %s' % (i.address, i.mnemonic, i.op_str))


def words(a, n=16):
    if not a or not (0x02000000 <= a < 0x02800000):
        return None
    try:
        return list(struct.unpack('<%di' % n, bytes(p.emu.memory.unsigned[a:a + 4 * n])))
    except Exception:
        return None


hits = {}


def cb(a, s):
    k = (reg.r14, reg.r0, reg.r1, reg.r2, reg.r3)
    hits[k] = hits.get(k, 0) + 1


p.emu.memory.register_exec(0x02001fbc, cb, 4)
p.cycle(2)
try:
    p.emu.memory.register_exec(0x02001fbc, None, 4)
except Exception:
    pass

print('=== calls to 0x02001fbc in 2 frames:', sum(hits.values()), 'unique', len(hits))
for (lr, r0, r1, r2, r3), c in sorted(hits.items(), key=lambda kv: -kv[1])[:10]:
    print('lr %#010x r0 %#x r1 %#x r2 %#x r3 %#x x%d' % (lr, r0, r1, r2, r3, c))
    for name, a in (('r0', r0), ('r1', r1), ('r2', r2)):
        w = words(a)
        if w:
            print('   %s: %s' % (name, ' '.join(str(x) for x in w)))
