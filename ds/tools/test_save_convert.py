#!/usr/bin/env python3
"""test_save_convert.py - does an old four-stat Tony Soprano DS career survive the upgrade to eight stats?

The career record grew from 37 bytes (four stats) to 41 bytes (eight stats). sv_from_old() in skate3d.c is meant to
read the old record and convert it instead of throwing the career away, but it was never run against a real old save.

This test makes a real old save: a 64 KB backup chip image holding a four-stat record with the right magic and
checksum, the kind the 60deee18 build wrote. It imports that image into the cart backup of a headless DeSmuME, boots
the shipped ROM, lets it read the record at boot (sv_load calls sv_from_old and then sv_save), then looks in the
game's RAM for the career record and checks that every old field is still there and the four new stats start at zero.

Run:  python3 ds/tools/test_save_convert.py [rom]

The ROM path defaults to the zip folder the owner plays from. Needs the same DeSmuME python bindings as the other
ds/tools probes (see docs/EMULATORS.md).
"""
import os
import struct
import sys

os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME

MAGIC = 0x53505354
CHIP = 64 * 1024           # 512 Kbit EEPROM, the size the game asks for
MAIN = 0x02000000
MAIN_SIZE = 0x400000
DEFAULT_ROM = 'downloads/ROMs_2026-12-12/roms/NDS/Tony Soprano Pro Skater - Glorified Crew.nds'


def crc_of(rec, size):
    c = 7
    for i in range(4, size - 1):
        c = (c * 31 + rec[i]) & 0xFF
    return c


def old_record():
    """A four-stat career: level bests, goals, four stats, clean levels, ending, skater."""
    body = struct.pack('<I', MAGIC)
    body += struct.pack('<5I', 1200, 3400, 0, 500, 9999)       # hi[5], level best scores
    body += bytes([0b00000111, 0b00000011, 0, 0, 0b00000100])   # goals[5]
    body += bytes([3, 4, 2, 5])                                # st[4]: the four old stats
    body += bytes([0b00000011, 1, 2])                           # full, ending, skater
    assert len(body) == 36, len(body)
    return body + bytes([crc_of(body + b'\0', 37)])


def build_image(rec, size=CHIP):
    img = bytearray(size)
    img[0:len(rec)] = rec
    return bytes(img)


def find_records(ram):
    """Every 41-byte career record in RAM that has the magic and a checksum that matches (the new format)."""
    want = struct.pack('<I', MAGIC)
    out = []
    at = ram.find(want)
    while at >= 0:
        if at + 41 <= len(ram):
            rec = ram[at:at + 41]
            if crc_of(rec, 41) == rec[40]:
                out.append((MAIN + at, rec))
        at = ram.find(want, at + 1)
    return out


def main():
    rom = sys.argv[1] if len(sys.argv) > 1 else DEFAULT_ROM
    if not os.path.exists(rom):
        print('FAIL no ROM at %s' % rom)
        return 2

    old = old_record()
    img_path = '/tmp/tsps_old.sav'
    with open(img_path, 'wb') as f:
        f.write(build_image(old))

    emu = DeSmuME()
    emu.open(rom)
    emu.volume_set(0)
    if not emu.backup.import_file(img_path, CHIP):
        print('FAIL the emulator would not import the backup image')
        return 2
    for _ in range(360):
        emu.cycle(with_joystick=False)
    try:
        emu.screenshot().convert('RGB').save('/tmp/tsps_boot.png')
    except Exception:
        pass

    ram = bytes(emu.memory.unsigned[MAIN:MAIN + MAIN_SIZE])
    found = find_records(ram)
    ok = True

    def check(name, got, want):
        nonlocal ok
        good = got == want
        ok = ok and good
        print('%s %s: %s (want %s)' % ('ok  ' if good else 'FAIL', name, got, want))

    if not found:
        print('FAIL no career record in RAM with a valid checksum (the career was reset)')
        # an all-zero record would mean sv_from_old refused the file
        return 1

    at, new = found[0]
    print('ok   record found at %#x, %d byte(s) of %d' % (at, len(found), len(found)))
    hi = struct.unpack('<5I', new[4:24])
    goals = list(new[24:29])
    st = list(new[29:37])
    full, ending, skater, crc = new[37], new[38], new[39], new[40]

    check('magic', hex(struct.unpack('<I', new[0:4])[0]), hex(MAGIC))
    check('level bests kept', hi, (1200, 3400, 0, 500, 9999))
    check('goals kept', goals, [0b00000111, 0b00000011, 0, 0, 0b00000100])
    check('old four stats kept', st[0:4], [3, 4, 2, 5])
    check('new four stats start at zero', st[4:8], [0, 0, 0, 0])
    check('clean levels kept', full, 0b00000011)
    check('ending kept', ending, 1)
    check('skater kept', skater, 2)
    check('checksum matches', crc, crc_of(new, 41))
    print('RESULT %s' % ('PASS' if ok else 'FAIL'))
    return 0 if ok else 1


if __name__ == '__main__':
    sys.exit(main())
