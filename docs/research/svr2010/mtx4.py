"""mtx4.py - read the callers, not the callee.

An exec breakpoint at 0x02001ff0 never fires in this binding, so the way in is the write breakpoint on the stack word
0x22d3154 plus the code that calls the multiply. This run disassembles the caller (lr 0x02025abc) and the game's own
pad reader (0x020c4e50), and dumps the parent matrix that the write callback reports in r0.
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
for lo, hi, label in ((0x020259f0, 0x02025b40, 'caller of the multiply'),
                      (0x020c4e20, 0x020c5060, 'game pad reader')):
    print('=== %s  %#x-%#x' % (label, lo, hi))
    for i in md.disasm(bytes(p.emu.memory.unsigned[lo:hi]), lo):
        print('%#010x  %-8s %s' % (i.address, i.mnemonic, i.op_str))

seen = []


def cb(a, s):
    if not seen:
        seen.append((reg.r0, reg.r1, reg.r2, reg.r3, reg.r14, reg.r15))


p.emu.memory.register_write(0x22d3154, cb, 4)
p.cycle(2)
try:
    p.emu.memory.register_write(0x22d3154, None, 4)
except Exception:
    pass


def words(a, n=16):
    if not a or not (0x02000000 <= a < 0x02800000):
        return None
    try:
        return list(struct.unpack('<%di' % n, bytes(p.emu.memory.unsigned[a:a + 4 * n])))
    except Exception:
        return None


for r0, r1, r2, r3, lr, pc in seen:
    print('=== at the write: r0 %#x r1 %#x r2 %#x r3 %#x lr %#x' % (r0, r1, r2, r3, lr))
    for name, a in (('r0', r0), ('r1', r1)):
        w = words(a)
        if w:
            print('  %s @ %#x: %s' % (name, a, ' '.join(str(x) for x in w)))
