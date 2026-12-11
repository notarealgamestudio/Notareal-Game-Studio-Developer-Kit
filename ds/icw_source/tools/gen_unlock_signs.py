#!/usr/bin/env python3
"""Storefront signs that appear after a story is finished.

Same format as the shipped fa_*.bin files: a 16-entry RGB15 palette followed by 128x64 4bpp pixels.
Run from ds/icw_source:  python3 tools/gen_unlock_signs.py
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
        return ImageFont.load_default(size)          # Pillow 10.1+ has a sized built-in bitmap font
    except TypeError:
        return ImageFont.load_default()


def fit_text(d, text, y, maxw, size, fill):
    """Draw the text at the largest size that fits maxw."""
    while size > 6:
        f = font(size)
        w = d.textlength(text, font=f)
        if w <= maxw:
            d.text(((W - w) / 2, y), text, font=f, fill=fill)
            return
        size -= 1


def shop(name, sub, wall, trim, glass, door, awning, title, title2, subcol=(255, 255, 255)):
    im = Image.new("RGB", (W, H), wall)
    d = ImageDraw.Draw(im)
    # sign band
    d.rectangle([0, 0, W, 21], fill=trim)
    if title2 and len(title2) > 16:                 # a long second line needs the title a little smaller
        fit_text(d, title, 0, W - 4, 11, subcol)
        fit_text(d, title2, 12, W - 4, 8, (255, 232, 150))      # and its own colour, or the two lines blend
    elif title2:
        fit_text(d, title, 1, W - 4, 13, subcol)
        fit_text(d, title2, 12, W - 4, 9, subcol)
    else:
        fit_text(d, title, 4, W - 4, 14, subcol)
    # windows either side of the door
    for x0 in (4, 40, 88):
        d.rectangle([x0, 25, x0 + 32, 60], fill=(0, 0, 0))
        d.rectangle([x0 + 1, 26, x0 + 31, 59], fill=glass)
        for k in range(3):
            d.line([x0 + 4 + k * 9, 26, x0 + 1 + k * 9, 59], fill=(235, 240, 250), width=1)
        d.rectangle([x0 + 1, 26, x0 + 31, 28], fill=trim)
    # door
    d.rectangle([56, 25, 72, 63], fill=door)
    d.rectangle([57, 27, 71, 42], fill=glass)
    d.text((66, 46), "IN", font=font(6), fill=(250, 250, 255))
    # awning stripes
    for i in range(0, W, 8):
        d.rectangle([i, 21, i + 3, 24], fill=awning)
    # name plate under the sign
    fit_text(d, sub, 51, 34, 6, (250, 250, 240))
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
    to_bin(shop("BINMART", "", (208, 186, 170), (250, 226, 214), (255, 222, 236), (150, 90, 110), (240, 150, 180),
                "FRIENDSHIP", "BRACELETS", (92, 40, 60)), os.path.join(here, "fa_binmart_jewel.bin"))
    to_bin(shop("DR. VANE", "", (196, 200, 206), (60, 92, 104), (206, 228, 236), (70, 92, 100), (90, 170, 190),
                "HINDU DEFENSE", "LEAGUE OFFICE", (240, 250, 255)), os.path.join(here, "fa_vane_hdl.bin"))
    to_bin(shop("HOLO HITS", "", (70, 40, 96), (150, 40, 120), (110, 190, 240), (50, 28, 70), (230, 90, 200),
                "HOLO HITS", "COMICS + ARCADE", (255, 220, 250)), os.path.join(here, "fa_cardshop_som.bin"))
    to_bin(shop("STEVE & REBECCA", "", (150, 96, 62), (246, 246, 240), (206, 228, 238), (96, 64, 44), (214, 214, 208),
                "STEVE & REBECCA", "HOME SWEET HOME", (78, 48, 28)), os.path.join(here, "fa_trailer.bin"))


if __name__ == "__main__":
    main()
