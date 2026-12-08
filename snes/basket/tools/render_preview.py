#!/usr/bin/env python3
"""Render the SNES basketball court from the built ROM, so the layout can be looked at without a console.

    python3 tools/render_preview.py [nr_basket.sfc] [out.png]

Reads the tile, map and palette sections out of the ROM using its .sym file (so what you see is what the
cartridge contains, not what the generator was asked for), composes the opening frame - court, both hoops,
the four players, the ball and your marker - and writes a PNG. `[out]_sheet.png` gets the sprite frames."""
import sys, os, struct, zlib

ROM = sys.argv[1] if len(sys.argv) > 1 else os.path.join(os.path.dirname(__file__), '..', 'nr_basket.sfc')
OUT = sys.argv[2] if len(sys.argv) > 2 else 'basket_preview.png'
sym = {}
for line in open(ROM.replace('.sfc', '.sym')):
    p = line.split()
    if len(p) == 2: sym[p[1]] = int(p[0], 16)
rom = open(ROM, 'rb').read()
def section(name, endname):
    a, b = sym[name], sym[endname]
    o = ((a >> 16) - 0x80) * 0x8000 + (a & 0xFFFF) - 0x8000
    return rom[o:o + (b - a)]
def col15(v): return ((v & 31) * 255 // 31, ((v >> 5) & 31) * 255 // 31, ((v >> 10) & 31) * 255 // 31)
def pix4(data, tile, x, y):
    base = tile * 32; px = 0
    for pl in range(4):
        px |= ((data[base + (pl >> 1) * 16 + y * 2 + (pl & 1)] >> (7 - x)) & 1) << pl
    return px

bg_tiles = section('bg_tiles', 'bg_tiles_end'); bg_map = section('bg_map', 'bg_map_end')
bg_pal = [struct.unpack_from('<H', section('bg_pal', 'bg_pal_end'), i * 2)[0] for i in range(16)]
obj_tiles = section('obj_tiles', 'obj_tiles_end')
obj_pal = [struct.unpack_from('<H', section('obj_pal', 'obj_pal_end'), i * 2)[0] for i in range(64)]

W, H = 256, 224
img = [[(0, 0, 0)] * W for _ in range(H)]
for ty in range(H // 8):
    for tx in range(W // 8):
        t = bg_map[(ty * 32 + tx) * 2]
        for y in range(8):
            for x in range(8): img[ty * 8 + y][tx * 8 + x] = col15(bg_pal[pix4(bg_tiles, t, x, y)])

def sprite(frame, sx, sy, pal=0, flip=0):
    t0 = (frame & 7) * 2 + (frame >> 3) * 32
    for y in range(16):
        for x in range(16):
            v = pix4(obj_tiles, t0 + (y >> 3) * 16 + (x >> 3), x & 7, y & 7)
            if not v: continue
            xx = sx + (15 - x if flip else x); yy = sy + y
            if 0 <= xx < W and 0 <= yy < H: img[yy][xx] = col15(obj_pal[pal * 16 + v])

HX0, HX1, HFY = 20, 236, 156                       # main.c
sprite(7, HX0 - 8, HFY - 7, 0, 0); sprite(7, HX1 - 8, HFY - 7, 0, 1)
players = [(70, 160), (110, 130), (230, 160), (200, 130)]   # kickoff()
for i, (px, py) in enumerate(players):
    sprite(6, px - 8, py - 14, 0, 0)                         # shadow
    sprite(0 if i == 1 else 1, px - 8, py - 16, i >> 1, 1 if i >> 1 else 0)
sprite(5, players[0][0], players[0][1] - 10, 0, 0)            # ball, held
sprite(8, players[0][0] - 8, players[0][1] - 28, 0, 0)        # your marker

def png(path, w, h, rows):
    def chunk(t, d): return struct.pack('>I', len(d)) + t + d + struct.pack('>I', zlib.crc32(t + d) & 0xffffffff)
    out = bytearray(b'\x89PNG\r\n\x1a\n') + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
    out += chunk(b'IDAT', zlib.compress(b''.join(b'\x00' + r for r in rows), 9)) + chunk(b'IEND', b'')
    open(path, 'wb').write(out)

png(OUT, W, H, [b''.join(bytes(c) for c in row) for row in img])
Z = 6
sheet = [[(26, 26, 30)] * (144 * Z) for _ in range(16 * Z)]
for f in range(9):
    for y in range(16):
        for x in range(16):
            v = pix4(obj_tiles, (f & 7) * 2 + (f >> 3) * 32 + (y >> 3) * 16 + (x >> 3), x & 7, y & 7)
            c = col15(obj_pal[v]) if v else (26, 26, 30)
            for dy in range(Z):
                for dx in range(Z): sheet[y * Z + dy][(f * 16 + x) * Z + dx] = c
png(OUT.replace('.png', '_sheet.png'), 144 * Z, 16 * Z, [b''.join(bytes(c) for c in row) for row in sheet])
print('wrote', OUT, 'and', OUT.replace('.png', '_sheet.png'))
