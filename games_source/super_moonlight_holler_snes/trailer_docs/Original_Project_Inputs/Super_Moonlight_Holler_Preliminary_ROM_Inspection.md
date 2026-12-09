# Super Moonlight Holler — Preliminary ROM Technical Inspection

## Source file
- Filename: `super-moonlight-holler (1).sfc`
- File size: 2,097,152 bytes (2 MiB)
- SHA-256: `636d9a1206e4c1d9f19ace5d44f10e57be2de7338e7d95580836afa47f043b8b`

## Header observations
- Internal title: `SUPER MOONLIGHT HOLLR`
- SNES mapping: LoROM
- Speed mode: FastROM
- Header-declared ROM capacity: 4 MiB (header ROM-size byte `0x0C`)
- Declared RAM capacity: 32 KiB (header RAM-size byte `0x05`)
- Reset vector bytes at header offset `0x7FFC`: `04 83` (little endian; CPU address `$8304`)

## File-size / data distribution discrepancy
The supplied file is 2 MiB, while the header advertises 4 MiB. Byte analysis found:
- Data-rich region in the lower portion through the 0x8FFFF range.
- Starting at file offset `0x90000`, each inspected 64 KiB block is all zero through the end of the 2 MiB file.
- This may be padded/unused region, a truncated image relative to its header, or a custom build. It is not yet proven to be safe ROM expansion space.

## Important cautions
- Do not insert code or data into zero-filled space until all bank mappings, pointer tables, checksum handling, and references have been analyzed.
- Do not overwrite the original ROM. Use a separate working copy and maintain a patch workflow.
- The raw printable-ASCII scan did not establish the NPC roster or dialogue encoding. Dialogue may use a custom tile table, compression, or pointer structures.
- No feature has yet been implemented in the ROM.

## Next reverse-engineering steps
1. Establish emulator baseline: verify boot, game start, controls, and save/load on the exact source ROM.
2. Identify game code and data banks; disassemble the reset routine and follow startup initialization.
3. Locate NPC sprites, text/font tile sets, dialogue pointers, item/inventory tables, calendar/year variables, player movement, fishing state, shop transactions, and save routines.
4. Determine if text is compressed and decode the character mapping.
5. Map safe free space and validate ROM header/checksum strategy.
6. Create a small proof-of-concept patch (e.g. one dialogue edit) before any system-level modification.

## Tooling note
A command-line SNES emulator or 65C816 disassembler was not found in the initial system-path scan. The development environment will need a suitable emulator and assembler/disassembler (such as an SNES emulator, 65C816-aware disassembler, and assembler) installed or supplied before live ROM testing and patch building can proceed.
