#!/usr/bin/env python3
"""Build the DS hardware-3D textures for Convenience Store DS from source/store_art.h.

Reads the existing painted art (ground tiles, storefront facades, signs, house fronts) and writes
paletted DS GL textures into data/:
  ground_a.bin  256x256 8bpp atlas (GT 0..15, 4x4 tiles of 64x64), 512-byte palette + texels
  ground_b.bin  256x128 8bpp atlas (GT 16..21 road/water/sand/rail/dirt variants + 2 spare tiles)
  facade.bin    12 x 128x64 8bpp storefronts, each with its own 256-colour palette (512 + 8192 bytes)
  sign.bin      12 x 128x32 4bpp shop signs, each with a 16-colour palette (32 + 2048 bytes)
  house.bin     4 x 128x64 4bpp house fronts, each with a 16-colour palette (32 + 4096 bytes)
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
