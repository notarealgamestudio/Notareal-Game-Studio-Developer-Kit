"""owner3.py - the other pad reader at 0x020c1904 runs once a frame. If it is the match input handler, its object is a
wrestler. Disassemble around it and log the registers at the read."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/live.dst')
reg = p.emu.memory.register_arm9
p.cycle(10)
md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
code = bytes(p.emu.memory.unsigned[0x020c18b0:0x020c1960])
print('--- live 0x020c18b0 ---')
for i in md.disasm(code, 0x020c18b0):
    print('   %#010x %-8s %s' % (i.address, i.mnemonic, i.op_str))

hits = {}


def cb(a, s):
    k = (reg.r15, reg.r14, reg.r0, reg.r4, reg.r5, reg.r6, reg.r7)
    hits[k] = hits.get(k, 0) + 1


p.emu.memory.register_read(0x20b09e0, cb, 4)
p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(3)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
try:
    p.emu.memory.register_read(0x20b09e0, None, 4)
except Exception:
    pass
print('--- readers of 0x20b09e0 ---')
for (pc, lr, r0, r4, r5, r6, r7), c in sorted(hits.items(), key=lambda kv: -kv[1])[:10]:
    print('  pc %#010x lr %#010x r0 %#x r4 %#x r5 %#x r6 %#x r7 %#x x%d' % (pc, lr, r0, r4, r5, r6, r7, c))
