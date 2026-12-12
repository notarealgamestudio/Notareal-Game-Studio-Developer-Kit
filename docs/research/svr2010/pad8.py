"""pad8.py - disassemble the reader at 0x020c4e50 and its caller at 0x020f0598."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM

p = SVR(state='/tmp/wr/live.dst')
md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
for lo, hi in ((0x020c4e20, 0x020c4f60), (0x020f0540, 0x020f05d0)):
    code = bytes(p.emu.memory.unsigned[lo:hi])
    print('--- live %#x ---' % lo)
    for i in md.disasm(code, lo):
        print('   %#010x %-8s %s' % (i.address, i.mnemonic, i.op_str))
