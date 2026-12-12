"""pad9.py - readers of the other words that moved with the pad: 0x21691a8, 0x21691c0, 0x20b09e0, 0x20b09e8."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/live.dst')
reg = p.emu.memory.register_arm9
p.cycle(6)
addrs = [0x21691a8, 0x21691c0, 0x20b09e0, 0x20b09e8]
hits = {}


def mk(tag):
    def cb(a, s):
        k = (tag, reg.r15, reg.r14)
        hits[k] = hits.get(k, 0) + 1
    return cb


for a in addrs:
    p.emu.memory.register_read(a, mk(a), 4)
p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
p.cycle(4)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
for a in addrs:
    try:
        p.emu.memory.register_read(a, None, 4)
    except Exception:
        pass
print('readers:', len(hits))
for (tag, pc, lr), c in sorted(hits.items(), key=lambda kv: -kv[1])[:24]:
    print('  %#x  pc %#010x lr %#010x  x%d' % (tag, pc, lr, c))
