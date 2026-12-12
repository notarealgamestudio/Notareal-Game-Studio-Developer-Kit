#!/usr/bin/env python3
"""
extract_sk8land.py - unpack Tony Hawk's American Sk8land (NDS, USA, game code AH9E)

Kept verbatim from the owner's upload of 12 December 2026. It needs the owner's own ROM; the ROM is not in
this repository.

Usage:  python3 extract_sk8land.py "Tony Hawk's American Sk8land (USA).nds" OUTDIR [--no-files]

Needs:  pip install ndspy

Writes:
  OUTDIR/arm9.bin                 static ARM9 binary (load address 0x02000000)
  OUTDIR/overlays/ovNN.bin        the 12 ARM9 overlays (+ overlays.txt with RAM addresses)
  OUTDIR/files/NNNNN.bin          14.5k reassembled game files (skipped with --no-files)
  OUTDIR/summary.txt              counts / sizes

GFC/GOB format (reverse engineered here, verified: 14,593 files rebuilt vs 14,606 in header):
  main.gfc  = big-endian
    0x00  u32 0x8008 (magic/version)
    0x04  u32 total size of main.gob (0x146b554 = 21,411,156 - matches)
    0x08  u32 chunk record count  (0x486c = 18,540)
    0x0c  u32 file count          (0x390e = 14,606)
    0x10  chunk records, 16 bytes each: u32 stored_size, u32 gob_offset, u32 0x00007fff, u32 type<<24
          type 0x7a ('z') = deflate, 0x30 ('0') = stored raw
    after the records: a hash table (name/content hashes, no readable filenames)
  main.gob  = concatenated chunks.
    'z' chunks start with 78 9c but the zlib ADLER32 is NOT valid -> decompress as RAW deflate:
        zlib.decompressobj(-15).decompress(chunk[2:])
    every chunk decompresses to <= 8192 bytes.
  A file = consecutive chunk records until a chunk shorter than 8192 bytes.
  Many records point at the same (offset,size): chunks are de-duplicated.
"""
import struct, sys, os, zlib
import ndspy.rom

def main():
    if len(sys.argv) < 3:
        print(__doc__); sys.exit(1)
    rom_path, out = sys.argv[1], sys.argv[2]
    write_files = '--no-files' not in sys.argv
    os.makedirs(out, exist_ok=True)
    rom = ndspy.rom.NintendoDSRom.fromFile(rom_path)
    open(f'{out}/arm9.bin', 'wb').write(rom.arm9)
    os.makedirs(f'{out}/overlays', exist_ok=True)
    lines = []
    for oid, ov in sorted(rom.loadArm9Overlays().items()):
        open(f'{out}/overlays/ov{oid:02d}.bin', 'wb').write(ov.data)
        lines.append(f'ov{oid:02d} ram=0x{ov.ramAddress:08x} size={len(ov.data)}')
    open(f'{out}/overlays/overlays.txt', 'w').write('\n'.join(lines) + '\n')

    idx = rom.getFileByName('vvobj/generated/gob/main.gfc')
    gob = rom.getFileByName('vvobj/generated/gob/main.gob')
    magic, gobsize, nchunks, nfiles = struct.unpack('>4I', idx[:16])
    cache = {}
    def chunk(i):
        sz, off, _fl, ty = struct.unpack('>4I', idx[16 + i*16: 32 + i*16])
        key = (off, sz)
        if key not in cache:
            raw = bytes(gob[off:off+sz])
            cache[key] = zlib.decompressobj(-15).decompress(raw[2:]) if (ty >> 24) == 0x7a else raw
        return cache[key]
    files, cur = [], []
    for i in range(nchunks):
        c = chunk(i); cur.append(c)
        if len(c) < 8192:
            files.append(b''.join(cur)); cur = []
    if cur: files.append(b''.join(cur))
    if write_files:
        os.makedirs(f'{out}/files', exist_ok=True)
        for n, f in enumerate(files):
            open(f'{out}/files/{n:05d}.bin', 'wb').write(f)
    open(f'{out}/summary.txt', 'w').write(
        f'chunks={nchunks} unique_chunks={len(cache)} files_rebuilt={len(files)} files_in_header={nfiles} '
        f'total_bytes={sum(map(len, files))}\n')
    print(open(f'{out}/summary.txt').read())

if __name__ == '__main__':
    main()
