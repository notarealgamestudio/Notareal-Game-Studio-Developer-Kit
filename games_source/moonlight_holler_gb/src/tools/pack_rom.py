#!/usr/bin/env python3
"""Puts the data banks (cover art, maps, text, music, minigame art) into the compiled ROM and fixes the header.

The compiler (with GBDK's autobank) fills ROM banks 0..FIRST_DATA_BANK-1 with code.  The data banks start at
FIRST_DATA_BANK and are written over the empty space the linker left there.

usage: pack_rom.py build/game.gb build/databank.bin build/moonlight-holler.gb
"""
import json
import re
import sys
from pathlib import Path

BANK = 0x4000
SIZE_CODE = {2: 0x00, 4: 0x01, 8: 0x02, 16: 0x03, 32: 0x04, 64: 0x05, 128: 0x06, 256: 0x07, 512: 0x08}
MBC5_RAM_BATT = 0x1B


def header_checksum(rom):
    x = 0
    for b in rom[0x134:0x14D]:
        x = (x - b - 1) & 0xFF
    return x


def fix_header(rom, banks):
    rom[0x147] = MBC5_RAM_BATT
    rom[0x148] = SIZE_CODE[banks]
    rom[0x149] = 0x02  # 8 KB of battery-backed save RAM
    rom[0x14D] = header_checksum(rom)
    rom[0x14E] = rom[0x14F] = 0
    total = (sum(rom) - rom[0x14E] - rom[0x14F]) & 0xFFFF
    rom[0x14E], rom[0x14F] = total >> 8, total & 0xFF


def home_bank_usage(game):
    """Returns (end address of the always-visible code, limit) from the linker map."""
    mp = game.with_suffix(".map")
    if not mp.exists():
        return None
    text = mp.read_text()
    m = re.search(r"^_CODE\s+([0-9A-F]{8})\s+([0-9A-F]{8})", text, re.M)
    if not m:
        return None
    return int(m.group(1), 16) + int(m.group(2), 16)


def main():
    if len(sys.argv) != 4:
        sys.exit(__doc__)
    game, data_path, out = (Path(a) for a in sys.argv[1:])
    info = json.loads((game.parent / "rom_info.json").read_text())
    banks = info["rom_banks"]
    first = info["first_data_bank"]
    rom = bytearray(game.read_bytes())
    data = data_path.read_bytes()
    end = home_bank_usage(game)
    if end is not None and end > BANK:
        sys.exit(f"The always-visible code (bank 0) is {end - 0x200} bytes, which is more than fits in one bank.\n"
                 "Move a source file to a banked module (add '#pragma bank 255' at its top).")
    rom = rom.ljust(banks * BANK, b"\xff")
    spill = [b for b in rom[first * BANK:] if b not in (0x00, 0xFF)]
    if spill:
        sys.exit(f"The compiled code reaches bank {first}, where the data banks start. Raise FIRST_DATA_BANK in "
                 "tools/make_assets.py and the -Wb-max= value in the Makefile.")
    code_end = max((i for i, b in enumerate(rom[:first * BANK]) if b not in (0x00, 0xFF)), default=0) + 1
    rom = rom[:first * BANK] + data
    rom = rom.ljust(banks * BANK, b"\xff")
    if len(rom) != banks * BANK:
        sys.exit(f"data is {len(data)} bytes but the ROM only has {banks} banks")
    rom = bytearray(rom)
    fix_header(rom, banks)
    out.write_bytes(rom)
    print(f"packed {out}: {len(rom) // 1024} KB; code reaches {code_end} bytes (banks 0-{(code_end - 1) // BANK}), "
          f"{len(data)} bytes of data in banks {first}-{banks - 1}")


if __name__ == "__main__":
    main()
