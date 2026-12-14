#!/usr/bin/env python3
"""Turns the owner's three belt paintings into DS art for the belt shop.

The pictures arrive as JPEGs on black. Each one is cut to the belt itself, scaled to fit 208x64 and written as raw
RGB555 little-endian, which is the format the DS bottom screen can copy straight into its 16-bit framebuffer. Black
is written as 0 so the shop can draw the belt over its own background.

    python3 tools/gen_belt_art.py            # writes data/belt_world.bin, belt_womens.bin, belt_extreme.bin

Source files live in the repository root, exactly as the owner uploaded them.
"""
import os
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.abspath(os.path.join(HERE, '..', '..', '..'))
OUT = os.path.join(HERE, '..', 'data')
W, H = 208, 64
# order matches BELT_WORLD, BELT_WOMENS, BELT_EXTREME
SRC = [('belt_world', 'image_37242f26.jpg'), ('belt_womens', 'image_14e91414.jpg'), ('belt_extreme', 'image_7adf6fe4.jpg')]


def cut(im):
    """the belt: every pixel that is not the black backdrop"""
    im = im.convert('RGB')
    px = im.load()
    w, h = im.size
    x0, y0, x1, y1 = w, h, 0, 0
    for y in range(h):
        for x in range(w):
            r, g, b = px[x, y]
            if max(r, g, b) > 32:
                if x < x0: x0 = x
                if y < y0: y0 = y
                if x > x1: x1 = x
                if y > y1: y1 = y
    if x1 <= x0 or y1 <= y0:
        return im
    return im.crop((x0, y0, x1 + 1, y1 + 1))


def fit(im):
    """keep the shape of the belt, centre it on a 208x64 black field"""
    w, h = im.size
    s = min(W / w, H / h)
    nw, nh = max(1, int(w * s)), max(1, int(h * s))
    im = im.resize((nw, nh), Image.LANCZOS)
    field = Image.new('RGB', (W, H), (0, 0, 0))
    field.paste(im, ((W - nw) // 2, (H - nh) // 2))
    return field


def main():
    os.makedirs(OUT, exist_ok=True)
    for name, fn in SRC:
        path = os.path.join(ROOT, fn)
        im = fit(cut(Image.open(path)))
        data = bytearray()
        for y in range(H):
            for x in range(W):
                r, g, b = im.getpixel((x, y))
                if max(r, g, b) < 12:                      # the backdrop: transparent on the DS screen
                    v = 0
                else:
                    v = (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)
                data += bytes((v & 255, v >> 8))
        out = os.path.join(OUT, name + '.bin')
        open(out, 'wb').write(data)
        print(f'{out}: {len(data)} B')


if __name__ == '__main__':
    main()
