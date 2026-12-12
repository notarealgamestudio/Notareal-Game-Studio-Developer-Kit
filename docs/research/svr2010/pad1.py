"""pad1.py - find the pad reader by breaking on the key register itself.

The route that worked in Proving Ground: the pad library reads 0x04000130 once a frame. A read breakpoint on that
register fires from the reader; its caller is the pad update, and the pad struct it fills is the way in to the player.
"""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
reg = p.emu.memory.register_arm9
hits = {}


def cb(a, s):
    k = (reg.r15, reg.r14)
    hits[k] = hits.get(k, 0) + 1


p.emu.memory.register_read(0x04000130, cb, 2)
p.cycle(4)
try:
    p.emu.memory.register_read(0x04000130, None, 2)
except Exception as e:
    print('unregister:', e)
print('readers of 0x04000130:', len(hits))
for (pc, lr), c in sorted(hits.items(), key=lambda kv: -kv[1])[:12]:
    print('  pc %#010x lr %#010x  x%d' % (pc, lr, c))
