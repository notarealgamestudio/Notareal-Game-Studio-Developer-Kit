"""cam1.py - who reads the pad structs? The route that found the skater in Proving Ground.

The pad library fills two structs once a frame (0x02174460 and 0x020ab6b4, held keys at +8). Put a READ breakpoint on
each held word while the character walks, and log the program counter and registers of every reader. The pad library
itself is the writer (0x02026920); the first reader that is not the library is the gameplay input handler, and the
object that handler belongs to owns the player.

Prints one line per distinct (pc, lr) pair with the registers seen there.
"""
import sys
sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask

PADS = (0x02174460, 0x020ab6b4)
LIB = (0x020268c0, 0x0202696c, 0x02026920, 0x0202d5c8)

p = TF()
reg = p.emu.memory.register_arm9
p.cycle(20)
seen = {}


def make(tag):
    def cb(a, s):
        k = (tag, reg.r15, reg.r14)
        if k not in seen:
            seen[k] = (reg.r0, reg.r1, reg.r2, reg.r3)
    return cb


for pad in PADS:
    p.emu.memory.register_read(pad + 8, make(hex(pad)), 4)
p.cycle(30, 'UP')
for pad in PADS:
    p.emu.memory.register_read(pad + 8, None, 4)

print('readers: %d' % len(seen))
for (tag, pc, lr), v in sorted(seen.items()):
    mark = 'LIB' if pc in LIB else ''
    print('  pad %s  pc %#010x  lr %#010x  r0 %#010x r1 %#010x r2 %#010x r3 %#010x  %s'
          % (tag, pc, lr, v[0], v[1], v[2], v[3], mark))
