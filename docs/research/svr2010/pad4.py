"""pad4.py - disassemble the two helpers the pad reader calls: 0x0200dda8 and 0x0200e0f4."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM

p = SVR(state='/tmp/wr/live.dst')
md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
for lo, hi in ((0x0200dda8, 0x0200de30), (0x0200e0f4, 0x0200e180)):
    code = bytes(p.emu.memory.unsigned[lo:hi])
    print('--- live %#x ---' % lo)
    for i in md.disasm(code, lo):
        print('   %#010x %-8s %s' % (i.address, i.mnemonic, i.op_str))
