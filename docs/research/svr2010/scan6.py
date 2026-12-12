"""scan6.py - look at the region that holds the six copies of the ramping value: 0x2212f00..0x2213300."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import struct
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
lo, hi = 0x2212f00, 0x2213300
raw = bytes(p.emu.memory.unsigned[lo:hi])
for a in range(lo, hi, 16):
    w = struct.unpack('<4I', raw[a - lo:a - lo + 16])
    f = struct.unpack('<4f', raw[a - lo:a - lo + 16])
    print('%#x  %s | %s' % (a, ' '.join('%08x' % x for x in w), ' '.join('%.2f' % x for x in f)))
