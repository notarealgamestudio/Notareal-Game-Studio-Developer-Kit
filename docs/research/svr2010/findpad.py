"""Find the pad reader: look for the key register 0x04000130 in the decrypted ARM9 and disassemble around it."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import struct
from svr import SVR
from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM

p = SVR(state='/tmp/wr/match_j.dst')
img = bytes(p.emu.memory.unsigned[0x02000000:0x02000000 + 0x5e294])
open('/tmp/wr/arm9_dec.bin', 'wb').write(img)
needle = struct.pack('<I', 0x04000130)
md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
at = img.find(needle)
hits = []
while at >= 0 and len(hits) < 12:
    hits.append(at)
    at = img.find(needle, at + 1)
print('literal 0x04000130 at', [hex(0x02000000 + h) for h in hits])
for h in hits:
    start = (h & ~3) - 32
    print('--- around %#x ---' % (0x02000000 + h))
    for i in md.disasm(img[start:start + 72], 0x02000000 + start):
        print('   %#010x %-8s %s' % (i.address, i.mnemonic, i.op_str))
