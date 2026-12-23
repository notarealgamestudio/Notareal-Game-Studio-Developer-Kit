#!/usr/bin/env python3
"""Build the DS hardware-3D textures for Convenience Store DS from source/store_art.h.

Reads the existing painted art (ground tiles, storefront facades, signs, house fronts) and writes
paletted DS GL textures into data/:
  ground_a.bin  256x256 8bpp atlas (GT 0..15, 4x4 tiles of 64x64), 512-byte palette + texels
  ground_b.bin  256x128 8bpp atlas (GT 16..21 road/water/sand/rail/dirt variants + 2 spare tiles)
  facade.bin    12 x 128x64 8bpp storefronts, each with its own 256-colour palette (512 + 8192 bytes)
  sign.bin      12 x 128x32 4bpp shop signs, each with a 16-colour palette (32 + 2048 bytes)
  house.bin     4 x 128x64 4bpp house fronts, each with a 16-colour palette (32 + 4096 bytes)
  wall.bin      64x64 8bpp tileable neutral brick (tinted per building by the vertex colour) (512 + 4096 bytes)
  siding.bin    64x64 8bpp tileable neutral clapboard siding for houses (512 + 4096 bytes)
  floor.bin     64x64 8bpp tileable vinyl interior floor checker (2x2 tiles, 1 m each) (512 + 4096 bytes)
  products.bin  128x32 8bpp shelf strip of shop products (1.6 m x 0.4 m) (512 + 4096 bytes)
  arcade.bin    32x32 4bpp pixel-art arcade screen (32 + 512 bytes)
All palette entries are DS RGB15 (r | g<<5 | b<<10). Run: python3 tools/gen_ds_art.py
"""
import os, re, sys
from PIL import Image

ROOT = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(ROOT, '..', 'source', 'store_art.h')
DATA = os.path.join(ROOT, '..', 'data')
os.makedirs(DATA, exist_ok=True)

text = open(SRC).read()

def read_array(name):
    m = re.search(r'static (?:const )?(?:u16_t|u8_t) ' + re.escape(name) + r'\[\d+\]\s*=\s*\{(.*?)\};', text, re.S)
    if not m:
        raise SystemExit('array not found: ' + name)
    return [int(v) for v in m.group(1).replace('\n', ' ').split(',') if v.strip()]

def n64_to_rgb15(v):
    r = (v >> 11) & 31; g = (v >> 6) & 31; b = (v >> 1) & 31
    return (r, g, b)

def rgb15_to_rgb8(c):
    return (c[0] * 255 // 31, c[1] * 255 // 31, c[2] * 255 // 31)

def pack_rgb15(c):
    return c[0] | (c[1] << 5) | (c[2] << 10)

def quantize(img, n):
    try:
        q = img.quantize(colors=n, dither=Image.Dither.NONE)
    except Exception:
        q = img.quantize(colors=n)
    pal = list(q.getpalette()[:n * 3])
    if len(pal) < n * 3:
        pal += [0] * (n * 3 - len(pal))
    out = bytearray()
    for i in range(n):
        c = (pal[i * 3] >> 3, pal[i * 3 + 1] >> 3, pal[i * 3 + 2] >> 3)
        v = pack_rgb15(c)
        out += bytes((v & 255, v >> 8))
    idx = bytes(q.getdata())
    assert len(idx) == img.size[0] * img.size[1]
    return bytes(out), idx

def write(name, data):
    p = os.path.join(DATA, name)
    open(p, 'wb').write(data)
    print('%-12s %7d bytes' % (name, len(data)))

def pack4(idx, w, h):
    out = bytearray()
    for y in range(h):
        row = idx[y * w:(y + 1) * w]
        for x in range(0, w, 2):
            out.append((row[x] & 15) | ((row[x + 1] & 15) << 4))
    return bytes(out)

# ---------- ground atlas A: GT 0..15 (4x4 tiles of 64x64 in a 256x256 image) ----------
art_ground = read_array('art_ground')
GT_N = 22
img = Image.new('RGB', (256, 256))
for t in range(16):
    tx, ty = (t & 3) * 64, (t >> 2) * 64
    base = t * 64 * 64
    for y in range(64):
        for x in range(64):
            img.putpixel((tx + x, ty + y), rgb15_to_rgb8(n64_to_rgb15(art_ground[base + y * 64 + x])))
pal, idx = quantize(img, 256)
write('ground_a.bin', pal + idx)

# ---------- ground atlas B: GT 16..21 (4x2 tiles of 64x64 in a 256x128 image) ----------
img = Image.new('RGB', (256, 128))
for i in range(8):
    t = 16 + i if 16 + i < GT_N else 0
    tx, ty = (i & 3) * 64, (i >> 2) * 64
    base = t * 64 * 64
    for y in range(64):
        for x in range(64):
            img.putpixel((tx + x, ty + y), rgb15_to_rgb8(n64_to_rgb15(art_ground[base + y * 64 + x])))
pal, idx = quantize(img, 256)
write('ground_b.bin', pal + idx)

# ---------- storefront facades: 128x80 -> 128x64, 8bpp ----------
fac_i = read_array('art_fac_g_i'); fac_p = read_array('art_fac_g_p')
FW, FH = 128, 80
out = bytearray()
for f in range(12):
    im = Image.new('RGB', (FW, FH))
    pal_f = fac_p[f * 256:(f + 1) * 256]
    for y in range(FH):
        base = f * FW * FH + y * FW
        for x in range(FW):
            im.putpixel((x, y), rgb15_to_rgb8(n64_to_rgb15(pal_f[fac_i[base + x] & 255])))
    im = im.resize((128, 64), Image.LANCZOS)
    p, i = quantize(im, 256)
    out += p + i
write('facade.bin', bytes(out))

# ---------- shop signs: 192x32 -> 128x32, 4bpp ----------
sgn_i = read_array('art_fac_sign_i'); sgn_p = read_array('art_fac_sign_p')
SW_, SH_ = 192, 32
out = bytearray()
for f in range(12):
    im = Image.new('RGB', (SW_, SH_))
    pal_f = sgn_p[f * 256:(f + 1) * 256]
    for y in range(SH_):
        base = f * SW_ * SH_ + y * SW_
        for x in range(SW_):
            im.putpixel((x, y), rgb15_to_rgb8(n64_to_rgb15(pal_f[sgn_i[base + x] & 255])))
    im = im.resize((128, 32), Image.LANCZOS)
    p, i = quantize(im, 16)
    out += p + pack4(i, 128, 32)
write('sign.bin', bytes(out))

# ---------- house fronts: 256x80 -> 128x64, 4bpp ----------
hs_i = read_array('art_house_front_i'); hs_p = read_array('art_house_front_p')
HW_, HH_ = 256, 80
out = bytearray()
for v in range(4):
    im = Image.new('RGB', (HW_, HH_))
    pal_v = hs_p[v * 256:(v + 1) * 256]
    for y in range(HH_):
        base = v * HW_ * HH_ + y * HW_
        for x in range(HW_):
            im.putpixel((x, y), rgb15_to_rgb8(n64_to_rgb15(pal_v[hs_i[base + x] & 255])))
    im = im.resize((128, 64), Image.LANCZOS)
    p, i = quantize(im, 16)
    out += p + pack4(i, 128, 64)
write('house.bin', bytes(out))

def tile_write(name, img, n=256):
    """quantize a generated RGB image (RGB15 colours already) and write an 8bpp texture"""
    p, i = quantize(img, n)
    write(name, p + i)

def v15(r, g, b):
    return (max(0, min(31, r)) * 255 // 31, max(0, min(31, g)) * 255 // 31, max(0, min(31, b)) * 255 // 31)

# ---------- neutral brick for building side walls: bright bricks + dark mortar, tinted in the 3D scene ----------
im = Image.new('RGB', (64, 64))
for y in range(64):
    row = y >> 3
    for x in range(64):
        xx = (x + (16 if row & 1 else 0)) & 63
        bx = xx >> 4; px = xx & 15; py = y & 7
        if py == 0 or px == 0:
            c = v15(15, 14, 14)                                # mortar
        else:
            v = 27 + ((bx * 7 + row * 5) % 3)                  # 27..29 per brick
            if py == 1: v += 2                                 # top light edge
            if py == 7: v -= 4                                 # bottom shadow
            c = v15(v, v - 1, v - 2)
        im.putpixel((x, y), c)
tile_write('wall.bin', im)

# ---------- neutral horizontal clapboard siding for house walls ----------
im = Image.new('RGB', (64, 64))
for y in range(64):
    py = y & 7
    for x in range(64):
        if py == 7:
            c = v15(12, 12, 13)                                # dark seam under each board
        elif py == 0:
            c = v15(30, 30, 30)                                # light top edge of the next board
        else:
            v = 28 - (py * 5) // 7
            c = v15(v, v, v - 1)
        # a few vertical nail/board joints
        if (x & 31) == 5 and py in (1, 2):
            c = v15(18, 18, 18)
        im.putpixel((x, y), c)
tile_write('siding.bin', im)

# ---------- interior vinyl floor tiles: 2x2 checker of 32 px (1 m) tiles with grout lines ----------
im = Image.new('RGB', (64, 64))
for y in range(64):
    for x in range(64):
        tx = x >> 5; ty = y >> 5; px = x & 31; py = y & 31
        if px == 0 or py == 0:
            c = v15(14, 14, 15)                                # grout line
        else:
            light_tile = ((tx + ty) & 1) == 0
            h = ((x * 13 + y * 7) % 5) - 2                      # subtle speckle
            v = (30 if light_tile else 22) + h
            if px == 1 or py == 1: v += 2                      # bevel highlight
            if px == 31 or py == 31: v -= 2                    # bevel shadow
            c = v15(v, v, v - (0 if light_tile else 1))
        im.putpixel((x, y), c)
tile_write('floor.bin', im)

# ---------- shelf strip of shop products: one 128x32 strip = 1.6 m wide x 0.4 m high ----------
PK = [(28, 6, 6), (30, 26, 6), (6, 24, 8), (6, 12, 28), (30, 16, 4), (20, 8, 26), (29, 29, 29), (6, 24, 28), (26, 12, 20), (12, 28, 14)]
im = Image.new('RGB', (128, 32), v15(7, 7, 9))
x = 1; k = 0
while x < 127:
    w = 9 + (k * 5) % 6                                        # package width 9..14 px
    h = 20 + (k * 7) % 9                                       # package height 20..28 px
    col = PK[(k * 3 + 1) % len(PK)]
    y0 = 32 - h
    for yy in range(y0, 32):
        for xx in range(x, min(128, x + w)):
            if yy == y0 or xx == x or xx == x + w - 1:
                c = v15(max(0, col[0] - 9), max(0, col[1] - 9), max(0, col[2] - 9))   # dark outline
            elif y0 + 3 <= yy <= y0 + 8:
                c = v15(29, 29, 28)                            # white label band near the top
            elif y0 + 5 <= yy <= y0 + 6 and (xx - x) % 4 != 0:
                c = v15(col[0], col[1], col[2])                # label print
            elif yy >= 32 - 4:
                c = v15(col[0] * 3 // 4, col[1] * 3 // 4, col[2] * 3 // 4)             # shadow at the base
            else:
                c = v15(col[0], col[1], col[2])
            im.putpixel((xx, yy), c)
    x += w + 1 + (k & 1); k += 1
tile_write('products.bin', im)

# ---------- arcade cabinet screen art 32x32 4bpp: dark starfield, colourful rows, player cannon ----------
AX = [(1, 1, 4), (3, 3, 8), (29, 29, 31), (6, 26, 10), (26, 6, 22), (6, 24, 28), (30, 26, 6), (28, 8, 8), (30, 14, 4), (12, 10, 28), (18, 18, 20), (6, 12, 20), (20, 30, 8), (28, 18, 22), (16, 16, 16), (2, 2, 6)]
im = Image.new('P', (32, 32))
pal = []
for c in AX: pal += list(v15(*c))
pal += [0] * (768 - len(pal)); im.putpalette(pal)
for y in range(32):
    for x in range(32): im.putpixel((x, y), 0)
for i in range(14):                                            # starfield
    im.putpixel(((i * 7 + 3) % 32, (i * 11 + 5) % 14), 2)
for yy, base in ((3, 15), (6, 15)):                            # score digits
    for xx in range(2, 30):
        if ((xx * 3 + yy) % 5) < 2: im.putpixel((xx, yy), 15 if yy == 3 else 8)
for row, (ry, c) in enumerate(((10, 3), (13, 4), (16, 5))):    # three rows of invader blobs
    for i in range(5):
        cx = 3 + i * 6 + (row & 1)
        for dx, dy in ((0, 0), (1, 0), (2, 0), (1, 1), (0, 2), (2, 2)):
            if 0 <= cx + dx < 32: im.putpixel((cx + dx, ry + dy), c if row != 1 else (4 if (i & 1) else 5))
for xx in range(9, 23):                                        # ground line and cannon
    im.putpixel((xx, 27), 12)
im.putpixel((15, 25), 6); im.putpixel((16, 25), 6); im.putpixel((15, 26), 8); im.putpixel((16, 26), 8)
im.putpixel((10, 25), 7); im.putpixel((21, 25), 7); im.putpixel((5, 12), 2); im.putpixel((26, 19), 13)
idx = bytes(im.getdata())
im = im.convert('RGB')
p, i = quantize(im, 16)
write('arcade.bin', p + pack4(i, 32, 32))
