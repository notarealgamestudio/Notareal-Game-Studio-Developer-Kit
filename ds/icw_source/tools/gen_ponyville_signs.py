#!/usr/bin/env python3
"""Ponyville storefronts: the club, the belt shop and Janice's house.

Same format as the shipped fa_*.bin files: a 16-entry RGB15 palette followed by 128x64 4bpp pixels.
Run from ds/icw_source:  python3 tools/gen_ponyville_signs.py
"""
import os
from PIL import Image, ImageDraw, ImageFont

W, H = 128, 64
FONT_CANDIDATES = ["/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
                   "/tmp/n64/libdragon/examples/fontgallery/assets/chunkysans.ttf"]


def font(size):
    for path in FONT_CANDIDATES:
        try:
            return ImageFont.truetype(path, size)
        except OSError:
            pass
    try:
        return ImageFont.load_default(size)
    except TypeError:
        return ImageFont.load_default()


def fit_text(d, text, y, maxw, size, fill):
    while size > 6:
        f = font(size)
        w = d.textlength(text, font=f)
        if w <= maxw:
            d.text(((W - w) / 2, y), text, font=f, fill=fill)
            return
        size -= 1


def shop(name, wall, trim, glass, door, awning, title, title2, subcol=(255, 255, 255), plate=(250, 250, 240)):
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W, 21], fill=trim)
    if title2 and len(title2) > 16:
        fit_text(d, title, 0, W - 4, 11, subcol)
        fit_text(d, title2, 12, W - 4, 8, (255, 232, 150))
    elif title2:
        fit_text(d, title, 1, W - 4, 13, subcol)
        fit_text(d, title2, 12, W - 4, 9, subcol)
    else:
        fit_text(d, title, 4, W - 4, 14, subcol)
    for x0 in (4, 40, 88):
        d.rectangle([x0, 25, x0 + 32, 60], fill=(0, 0, 0))
        d.rectangle([x0 + 1, 26, x0 + 31, 59], fill=glass)
        for k in range(3):
            d.line([x0 + 4 + k * 9, 26, x0 + 1 + k * 9, 59], fill=(235, 240, 250), width=1)
        d.rectangle([x0 + 1, 26, x0 + 31, 28], fill=trim)
    d.rectangle([56, 25, 72, 63], fill=door)
    d.rectangle([57, 27, 71, 42], fill=glass)
    d.text((66, 46), "IN", font=font(6), fill=(250, 250, 255))
    for i in range(0, W, 8):
        d.rectangle([i, 21, i + 3, 24], fill=awning)
    fit_text(d, name, 51, 34, 6, plate)
    return im


def to_bin(im, path):
    im = im.convert("RGB").quantize(colors=16, method=Image.MEDIANCUT).convert("RGB")
    cols = []
    for y in range(H):
        for x in range(W):
            c = im.getpixel((x, y))
            v = ((c[0] >> 3) | ((c[1] >> 3) << 5) | ((c[2] >> 3) << 10))
            if v not in cols:
                cols.append(v)
            if len(cols) == 16:
                break
        if len(cols) == 16:
            break
    if len(cols) < 16:
        cols += [0] * (16 - len(cols))
    pal = cols[:16]
    out = bytearray()
    for v in pal:
        out += bytes((v & 255, v >> 8))
    for y in range(H):
        for x in range(0, W, 2):
            i0 = pal.index(((im.getpixel((x, y))[0] >> 3) | ((im.getpixel((x, y))[1] >> 3) << 5) | ((im.getpixel((x, y))[2] >> 3) << 10)))
            c1 = im.getpixel((x + 1, y))
            i1 = pal.index(((c1[0] >> 3) | ((c1[1] >> 3) << 5) | ((c1[2] >> 3) << 10)))
            out.append((i0 & 15) | ((i1 & 15) << 4))
    open(path, "wb").write(out)
    print(path, len(out))


def main():
    here = os.path.join(os.path.dirname(__file__), "..", "data")
    to_bin(shop("THE PALOMINO", (64, 26, 54), (128, 24, 72), (246, 186, 210), (40, 16, 34), (236, 196, 90),
                "THE PALOMINO", "LIVE DANCING", (255, 226, 240)), os.path.join(here, "fa_pal.bin"))
    to_bin(shop("HEMAVATI'S BELTS", (196, 166, 92), (72, 48, 26), (246, 236, 200), (96, 62, 32), (210, 60, 60),
                "HEMAVATI'S", "BELTS + TROPHIES", (255, 244, 214)), os.path.join(here, "fa_belts.bin"))
    to_bin(shop("JANICE'S HOUSE", (210, 190, 166), (86, 60, 44), (214, 234, 246), (110, 70, 46), (240, 240, 232),
                "JANICE'S", "HOUSE", (255, 250, 235)), os.path.join(here, "fa_janice.bin"))


if __name__ == "__main__":
    main()
