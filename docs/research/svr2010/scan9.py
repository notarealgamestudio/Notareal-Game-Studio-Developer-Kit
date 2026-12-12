"""scan9.py - the two wrestler positions found by the midpoint test: 0x22d3154 and 0x22d31e4.

Dump the struct around them, and look for pointers to them (the owner object).
"""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import struct
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
lo, hi = 0x22d3100, 0x22d3260
raw = bytes(p.emu.memory.unsigned[lo:hi])
for a in range(lo, hi, 16):
    w = struct.unpack('<4I', raw[a - lo:a - lo + 16])
    f = struct.unpack('<4f', raw[a - lo:a - lo + 16])
    print('%#x  %s | %s' % (a, ' '.join('%08x' % x for x in w), ' '.join('%.2f' % x for x in f)))

ram = p.raw()
for target in (0x22d3154, 0x22d31e4, 0x2169a48):
    pat = struct.pack('<I', target)
    at = ram.find(pat)
    owners = []
    while at >= 0 and len(owners) < 8:
        owners.append(0x02000000 + at)
        at = ram.find(pat, at + 1)
    print('pointers to %#x: %s' % (target, [hex(o) for o in owners]))
