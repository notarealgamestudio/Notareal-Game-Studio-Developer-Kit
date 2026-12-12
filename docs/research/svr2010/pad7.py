"""pad7.py - who reads the held-keys word at 0x21691bc? The non-library reader is the gameplay input handler."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/live.dst')
reg = p.emu.memory.register_arm9
p.cycle(6)
hits = {}


def cb(a, s):
    k = (reg.r15, reg.r14, reg.r0, reg.r1)
    hits[k] = hits.get(k, 0) + 1


p.emu.memory.register_read(0x21691bc, cb, 4)
p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(4)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
try:
    p.emu.memory.register_read(0x21691bc, None, 4)
except Exception as e:
    print('unregister:', e)
print('readers:', len(hits))
for (pc, lr, r0, r1), c in sorted(hits.items(), key=lambda kv: -kv[1])[:20]:
    print('  pc %#010x lr %#010x r0 %#x r1 %#x  x%d' % (pc, lr, r0, r1, c))
