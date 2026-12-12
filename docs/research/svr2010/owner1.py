"""owner1.py - who writes the transform vectors at 0x22d3154 and 0x22d31e4? That code's caller owns the wrestler."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
reg = p.emu.memory.register_arm9
p.cycle(10)
hits = {}


def mk(tag):
    def cb(a, s):
        k = (tag, reg.r15, reg.r14, reg.r0, reg.r1, reg.r2, reg.r3)
        hits[k] = hits.get(k, 0) + 1
    return cb


for a in (0x22d3154, 0x22d31e4):
    p.emu.memory.register_write(a, mk(a), 4)
p.cycle(4)
for a in (0x22d3154, 0x22d31e4):
    try:
        p.emu.memory.register_write(a, None, 4)
    except Exception:
        pass
print('writers:', len(hits))
for (tag, pc, lr, r0, r1, r2, r3), c in sorted(hits.items(), key=lambda kv: -kv[1])[:16]:
    print('  %#x  pc %#010x lr %#010x r0 %#x r1 %#x r2 %#x r3 %#x  x%d' % (tag, pc, lr, r0, r1, r2, r3, c))
