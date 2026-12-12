"""owner2.py - the transform copy comes from 0x27e3650 in the high region. Dump it and disassemble the caller."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import struct
from svr import SVR
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM

p = SVR(state='/tmp/wr/live.dst')
p.cycle(10)
md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
for lo, hi in ((0x02001fd0, 0x02002020), (0x02025a70, 0x02025ae0)):
    code = bytes(p.emu.memory.unsigned[lo:hi])
    print('--- live %#x ---' % lo)
    for i in md.disasm(code, lo):
        print('   %#010x %-8s %s' % (i.address, i.mnemonic, i.op_str))

lo, hi = 0x27e3600, 0x27e3760
raw = bytes(p.emu.memory.unsigned[lo:hi])
print('--- high region %#x ---' % lo)
for a in range(lo, hi, 16):
    w = struct.unpack('<4I', raw[a - lo:a - lo + 16])
    print('%#x  %s' % (a, ' '.join('%08x' % x for x in w)))
