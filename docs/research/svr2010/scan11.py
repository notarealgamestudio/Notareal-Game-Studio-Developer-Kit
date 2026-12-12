"""scan11.py - find the feet: 3-word vectors in the transform array whose height is near the mat.

The mat is y = 0 in this data (joint heights run 1.5 to 18). A wrestler's root sits on the mat, so the root vectors are
the ones with y near zero.
"""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
LO, HI = 0x22d2000, 0x22d3400
found = []
for a in range(LO, HI - 8, 4):
    x, y, z = p.i(a), p.i(a + 4), p.i(a + 8)
    if abs(y) < 0x600 and abs(x) < 0x30000 and abs(z) < 0x30000 and (abs(x) > 0x1000 or abs(z) > 0x1000):
        found.append((a, x / 4096.0, y / 4096.0, z / 4096.0))
print('vectors with height near the mat:', len(found))
for a, x, y, z in found[:30]:
    print('  %#x  (%.2f, %.2f, %.2f)' % (a, x, y, z))
