"""scan10.py - who points at the joint table? Look for pointers to 0x22d3120, 0x22d3000, 0x22d2e54, 0x22d1c60."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import struct
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
ram = p.raw()
for target in (0x22d3120, 0x22d3000, 0x22d2e54, 0x22d1c60, 0x22d3100, 0x22d2c00):
    pat = struct.pack('<I', target)
    at = ram.find(pat)
    owners = []
    while at >= 0 and len(owners) < 10:
        owners.append(0x02000000 + at)
        at = ram.find(pat, at + 1)
    print('%#x <- %s' % (target, [hex(o) for o in owners]))
