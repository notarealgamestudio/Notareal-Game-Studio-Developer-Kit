"""pad3.py - the pad reader hands its key word to 0x0200deec. Disassemble that to find the pad struct it fills."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM

p = SVR(state='/tmp/wr/live.dst')
md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
code = bytes(p.emu.memory.unsigned[0x0200deec:0x0200df70])
print('--- live 0x0200deec ---')
for i in md.disasm(code, 0x0200deec):
    print('   %#010x %-8s %s' % (i.address, i.mnemonic, i.op_str))
