"""mtx1.py - break the matrix multiply at 0x02001ff0 and read its three arguments.

Disassembly of the routine (see the README) shows the argument convention:

    out[i] = A[0]*B[i] + A[1]*B[0x10+i] + A[2]*B[0x20+i] + A[3]*B[0x30+i], i = 0..11

so r0 = A, row-major 4x4; r1 = B, column-major with a 16-byte stride; r2 = out. If r2 == r1 the result goes to a
stack buffer. The translation of a column-major matrix is the 4th element of each column: +0xc, +0x1c, +0x2c.

The point of the break: the call whose A is the world matrix is the root of the chain, and the child B carries the
wrestler's own position before the parent is applied.
"""
import struct
import sys

sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
reg = p.emu.memory.register_arm9
p.cycle(5)


def words(a, n=12):
    if not a or not (0x02000000 <= a < 0x02400000):
        return None
    try:
        return list(struct.unpack('<%di' % n, bytes(p.emu.memory.unsigned[a:a + 4 * n])))
    except Exception:
        return None


hits = {}


def cb(a, s):
    k = (reg.r15, reg.r14, reg.r0, reg.r1, reg.r2, reg.r3)
    hits[k] = hits.get(k, 0) + 1


p.emu.memory.register_exec(0x02001ff0, cb, 4)
p.cycle(2)
try:
    p.emu.memory.register_exec(0x02001ff0, None, 4)
except Exception as e:
    print('unregister:', e)

print('calls in 2 frames:', sum(hits.values()), 'unique', len(hits))
for (pc, lr, r0, r1, r2, r3), c in sorted(hits.items(), key=lambda kv: -kv[1])[:24]:
    print('lr %#010x  A(r0) %#x  B(r1) %#x  out(r2) %#x  x%d' % (lr, r0, r1, r2, c))
    w = words(r1, 16)
    if w:
        print('   B @ %#x: %s' % (r1, ' '.join(str(v) for v in w)))
        print('   B translation (col 3)  %d %d %d  (1.3.12: %.3f %.3f %.3f)' % (
            w[12], w[13], w[14], w[12] / 4096.0, w[13] / 4096.0, w[14] / 4096.0))
    o = words(r2, 16)
    if o:
        print('   out translation        %d %d %d' % (o[12], o[13], o[14]))
