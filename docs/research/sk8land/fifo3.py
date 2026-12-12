"""fifo3.py - read the geometry-FIFO writer so the matrix commands can be filtered.

fifo1.py proved a write breakpoint on 0x04000400 fires (206,617 hits in 4 frames) from ITCM code at 0x01ff94e0, with
lr 0x01ff9450 or 0x01ff93bc. This run disassembles that code and logs the registers at the write, so we learn which
register carries the command byte and which carries its data.
"""
import struct
import sys

sys.path.insert(0, '.')
from pg import PG
from desmume.controls import Keys, keymask
import capstone

p = PG()
p.cycle(40)
p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(30)

md = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_ARM)
print('=== ITCM writer 0x01ff93a0-0x01ff9500')
for i in md.disasm(bytes(p.emu.memory.unsigned[0x01ff93a0:0x01ff9500]), 0x01ff93a0):
    print('%#010x  %-8s %s' % (i.address, i.mnemonic, i.op_str))

reg = p.emu.memory.register_arm9
hits = {}


def cb(a, s):
    k = (reg.r14, reg.r0, reg.r1, reg.r2, reg.r3, reg.r4, reg.r5)
    hits[k] = hits.get(k, 0) + 1


p.emu.memory.register_write(0x04000400, cb, 4)
p.cycle(2)
try:
    p.emu.memory.register_write(0x04000400, None, 4)
except Exception:
    pass
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))

print('=== writes to 0x04000400', sum(hits.values()), 'unique', len(hits))
for (lr, r0, r1, r2, r3, r4, r5), c in sorted(hits.items(), key=lambda kv: -kv[1])[:14]:
    print('lr %#010x r0 %#x r1 %#x r2 %#x r3 %#x r4 %#x r5 %#x  x%d' % (lr, r0, r1, r2, r3, r4, r5, c))
