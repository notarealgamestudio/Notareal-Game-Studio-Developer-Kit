"""cam14.py - the code that starts the geometry DMA, and what it is given.

cam9.py caught the transfer starting from pc 0x01ff9b88 (instruction cache). That code is the renderer's submit path.
Disassembling around it shows what it is handed - the display list pointer and, one step up, the camera.
"""
import sys
sys.path.insert(0, '.')
from tf import TF
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM

p = TF()
p.cycle(20)
md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
for lo, hi in ((0x01ff9b40, 0x01ff9bc0), (0x01ff9a00, 0x01ff9a60)):
    code = bytes(p.emu.memory.unsigned[lo:hi])
    print('--- %#010x ---' % lo)
    for i in md.disasm(code, lo):
        print('  %#010x %-8s %s' % (i.address, i.mnemonic, i.op_str))
