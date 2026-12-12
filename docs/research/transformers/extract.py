"""extract.py - pull the ARM9 image out of the Transformers: Autobots cartridge and find the pad poller.

The image is copyrighted game data, so it is written outside the repository (/tmp/tf/arm9.bin) and never committed.
Method: the NDS header gives the ARM9 ROM offset at 0x20 and its size at 0x2C. The image is loaded at RAM 0x02000000,
so file offset = RAM address - 0x02000000 (docs/research/sk8land/README.md).

Then: the pad hardware register is 0x04000130. Find that literal in the image and every `ldr rN, [pc, #imm]` that
loads it, which is where the pad poller lives.
"""
import struct
import sys

from capstone import Cs, CS_ARCH_ARM, CS_MODE_ARM

ROM = '/tmp/tf/out/1161 - Transformers - Autobots (U)(XenoPhobia).nds'
OUT = '/tmp/tf/arm9.bin'
BASE = 0x02000000


def main():
    rom = open(ROM, 'rb').read()
    a9_off, a9_entry, a9_ram, a9_size = struct.unpack('<IIII', rom[0x20:0x30])
    print('title %r code %s' % (rom[0:12].decode('ascii', 'replace').strip(), rom[0x0c:0x10].decode('ascii', 'replace')))
    print('ARM9 rom offset %#x  entry %#x  ram %#x  size %#x (%d bytes)' % (a9_off, a9_entry, a9_ram, a9_size, a9_size))
    a9 = rom[a9_off:a9_off + a9_size]
    open(OUT, 'wb').write(a9)
    print('wrote %s  first bytes %s' % (OUT, a9[:8].hex()))

    lit = struct.pack('<I', 0x04000130)
    print('\noccurrences of the 0x04000130 literal:')
    at = a9.find(lit)
    while at >= 0:
        addr = BASE + at
        print('  literal at %#x' % addr)
        at = a9.find(lit, at + 1)

    md = Cs(CS_ARCH_ARM, CS_MODE_ARM)
    print('\ninstructions that load it with a pc-relative load:')
    hits = 0
    for i in md.disasm(a9, BASE):
        if i.mnemonic == 'ldr' and i.op_str.startswith('r') and '[pc' in i.op_str:
            try:
                imm = int(i.op_str.split('#')[1].rstrip(']'), 0)
            except (IndexError, ValueError):
                continue
            target = i.address + 8 + imm
            if target < BASE or target > BASE + len(a9) - 4:
                continue
            if a9[target - BASE:target - BASE + 4] == lit:
                print('  %#010x  %s %s  -> %#x' % (i.address, i.mnemonic, i.op_str, target))
                hits += 1
    print('loads: %d' % hits)


if __name__ == '__main__':
    sys.exit(main())
