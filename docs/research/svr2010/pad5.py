"""pad5.py - the rest of the pad reader: where the button word (in fp) is stored."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM

p = SVR(state='/tmp/wr/live.dst')
md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
code = bytes(p.emu.memory.unsigned[0x01ff86cc:0x01ff8780])
print('--- live 0x01ff86cc ---')
for i in md.disasm(code, 0x01ff86cc):
    print('   %#010x %-8s %s' % (i.address, i.mnemonic, i.op_str))
