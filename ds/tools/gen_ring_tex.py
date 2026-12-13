#!/usr/bin/env python3
"""gen_ring_tex.py - repaints the ICW arena's pre-rendered floor and crowd textures.

The engine reads plain paletted textures: 'PT', bpp, flags, then a colour table (256 entries at 8 bpp, 16 at 4 bpp)
of RGB555 little endian, then the pixels (4 bpp: low nibble first). Both files are used with repeating texture
coordinates, so every feature here is drawn to wrap at the edges.

  tex_floor.bin   64x64, 4 bpp, 16 colours  - polished arena concrete, 3.75 m a tile in the ring
  tex_crowd.bin  128x64, 8 bpp, 256 colours - the banked crowd on three sides of the ring

The mat, the apron and the tron keep their own art (they carry the ICW logo and the sponsor boards).

usage: python3 tools/gen_ring_tex.py [--out DIR] [--preview DIR]
       --out defaults to icw_source/data; --preview writes PNGs of the new textures for a look.
"""
import os
import random
import struct
import sys

from PIL import Image, ImageDraw, ImageFilter

HERE = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(HERE, '..', 'icw_source', 'data')


def write_pt(path, im, bpp):
    """Write an RGB image as the engine's 'PT' paletted texture."""
    n = 256 if bpp == 8 else 16
    q = im.quantize(colors=n, method=Image.MEDIANCUT, dither=Image.NONE)
    pal = q.getpalette()[:n * 3] + [0] * max(0, n * 3 - len(q.getpalette()))
    idx = list(q.getdata())
    out = bytearray(b'PT') + bytes((bpp, 0))
    for i in range(n):
        r, g, b = pal[i * 3], pal[i * 3 + 1], pal[i * 3 + 2]
        out += struct.pack('<H', (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10))
    if bpp == 8:
        out += bytes(i & 255 for i in idx)
    else:
        for i in range(0, len(idx), 2):
            out.append((idx[i] & 15) | ((idx[i + 1] & 15) << 4))
    with open(path, 'wb') as f:
        f.write(out)
    return len(out)


def floor():
    """Polished arena concrete: slab joints, a tone per slab, speckle and a few scuffs. Tiles at 64 px."""
    S = 4
    im = Image.new('RGB', (64 * S, 64 * S), (58, 62, 74))
    d = ImageDraw.Draw(im)
    r = random.Random(9)
    for sy in range(2):                      # four slabs in the tile, each a slightly different tone
        for sx in range(2):
            base = 56 + r.randrange(10)
            d.rectangle([sx * 32 * S, sy * 32 * S, (sx + 1) * 32 * S - 1, (sy + 1) * 32 * S - 1],
                        fill=(base, base + 4, base + 16))
    for k in range(2):                       # joints, drawn twice so they wrap
        d.rectangle([0, k * 32 * S, 64 * S, k * 32 * S + S - 1], fill=(34, 36, 44))
        d.rectangle([k * 32 * S, 0, k * 32 * S + S - 1, 64 * S], fill=(34, 36, 44))
        d.rectangle([0, k * 32 * S + S, 64 * S, k * 32 * S + 2 * S - 1], fill=(70, 74, 88))   # lit edge
        d.rectangle([k * 32 * S + S, 0, k * 32 * S + 2 * S - 1, 64 * S], fill=(70, 74, 88))
    for _ in range(600):                     # aggregate speckle
        x, y = r.randrange(64 * S), r.randrange(64 * S)
        c = 44 + r.randrange(28)
        d.point((x, y), fill=(c, c + 2, c + 12))
    for _ in range(40):                      # scuffs and tyre marks
        x, y = r.randrange(64 * S), r.randrange(64 * S)
        w = 3 + r.randrange(14)
        d.line([x, y, x + w, y + r.randrange(-2, 3)], fill=(40, 42, 52), width=1)
    # a little polish: blur the grain and blend it back, so the slabs read as worn and shiny, not noisy
    im = Image.blend(im, im.filter(ImageFilter.GaussianBlur(2 * S)), 0.35)
    return im.resize((64, 64), Image.LANCZOS).filter(ImageFilter.SMOOTH)


def crowd():
    """The banked crowd: five rows of people in team colours, some with a raised arm or a sign. Tiles at 128 px."""
    S = 3
    W, H = 128 * S, 64 * S
    im = Image.new('RGB', (W, H), (16, 17, 24))
    d = ImageDraw.Draw(im)
    r = random.Random(4)
    skin = [(232, 190, 158), (206, 160, 126), (176, 128, 96), (140, 98, 70), (108, 72, 52), (246, 214, 186)]
    shirt = [(214, 58, 52), (52, 96, 196), (232, 196, 56), (58, 158, 88), (168, 84, 200), (232, 232, 238),
             (46, 46, 56), (238, 132, 48), (60, 188, 200), (148, 96, 56)]
    hair = [(28, 22, 20), (60, 40, 26), (110, 74, 40), (176, 150, 96), (122, 122, 130), (8, 8, 10)]

    def body(x, y, headr, shirt_c, skin_c, arm, sign):
        # shoulders and torso, then the head, so the depth reads under a dark tier
        d.ellipse([x - 7 * S, y + 2 * S, x + 7 * S, y + 14 * S], fill=shirt_c)
        d.rectangle([x - 7 * S, y + 8 * S, x + 7 * S, y + 16 * S], fill=shirt_c)
        d.rectangle([x - 5 * S, y + 8 * S, x + 5 * S, y + 11 * S], fill=tuple(min(255, c + 18) for c in shirt_c))
        d.ellipse([x - headr, y - headr, x + headr, y + headr], fill=skin_c)                       # head
        d.ellipse([x - headr, y - headr - S, x + headr, y - headr / 2], fill=r.choice(hair))       # hair
        if sign:
            d.rectangle([x - 9 * S, y - 11 * S, x + 9 * S, y - 4 * S], fill=(240, 236, 226))
            for k in range(-6, 7, 3):
                d.rectangle([x + k * S, y - 9 * S, x + (k + 2) * S, y - 8 * S], fill=(150, 30, 40))
        elif arm:
            ax = x + (6 if arm > 0 else -6) * S
            d.line([ax, y + 6 * S, ax + (3 if arm > 0 else -3) * S, y - 8 * S], fill=skin_c, width=2 * S)
            d.ellipse([ax + (3 if arm > 0 else -4) * S, y - 11 * S, ax + (5 if arm > 0 else -2) * S, y - 7 * S], fill=skin_c)

    rows = [(4, 3.4), (17, 3.8), (30, 4.2), (43, 4.6), (56, 5.0)]
    for ri, (y, headr) in enumerate(rows):
        sh = 1.0 - ri * 0.06                       # lower rows a touch darker, as seats are in shadow
        x = -6 + r.randrange(8)
        while x < 128:
            x += 9 + r.randrange(4)
            sc = r.choice(shirt)
            sc = tuple(int(c * sh) for c in sc)
            arm = 0
            if r.random() < 0.14: arm = 1 if r.random() < 0.5 else -1
            sign = r.random() < 0.05 and ri < 3
            for wrap in (-128, 0, 128):            # draw again shifted, so a person crossing the edge wraps
                body((x + wrap) * S, y * S, headr * S, sc, r.choice(skin), arm, sign)
    im = im.resize((128, 64), Image.LANCZOS)
    # a rail across the front of the stand and a dark band at the top, both repeatable
    d = ImageDraw.Draw(im)
    d.rectangle([0, 60, 127, 63], fill=(30, 30, 38))
    d.rectangle([0, 60, 127, 60], fill=(56, 56, 68))
    d.rectangle([0, 0, 127, 1], fill=(10, 10, 16))
    return im


def main():
    args = sys.argv[1:]
    out = DATA
    if '--out' in args:
        out = args[args.index('--out') + 1]
    for name, im, bpp in (('tex_floor', floor(), 4), ('tex_crowd', crowd(), 8)):
        path = os.path.join(out, name + '.bin')
        n = write_pt(path, im, bpp)
        print('%s %s %d bytes' % (name, im.size, n))
    if '--preview' in args:
        p = args[args.index('--preview') + 1]
        os.makedirs(p, exist_ok=True)
        floor().resize((256, 256), Image.NEAREST).save(os.path.join(p, 'tex_floor.png'))
        crowd().resize((512, 256), Image.NEAREST).save(os.path.join(p, 'tex_crowd.png'))
        print('preview in', p)
    return 0


if __name__ == '__main__':
    sys.exit(main())
