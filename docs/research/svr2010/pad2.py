"""pad2.py - disassemble the two readers of the key register, from live RAM (one is in the instruction cache)."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM

p = SVR(state='/tmp/wr/live.dst')
md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
for lo, hi in ((0x01ff8650, 0x01ff86d0), (0x0203be00, 0x0203be70)):
    code = bytes(p.emu.memory.unsigned[lo:hi])
    print('--- live %#x ---' % lo)
    for i in md.disasm(code, lo):
        print('   %#010x %-8s %s' % (i.address, i.mnemonic, i.op_str))
