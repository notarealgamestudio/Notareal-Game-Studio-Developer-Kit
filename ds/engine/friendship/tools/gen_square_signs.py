#!/usr/bin/env python3
"""Friendship Square storefront and welcome-arch art for the Friendship Bracelets DS engine.

Four 128x64 storefront maps in the same format the ICW town uses (ds/icw_source/data/fa_*.bin):
a 16-entry RGB15 palette followed by 128x64 4bpp pixels, low nibble = left pixel. Each file is 4128 bytes.

Run from the repo root:  python3 ds/engine/friendship/tools/gen_square_signs.py
Previews (decoded back from the .bin files) are written to /tmp/fb_signs/*.png.
"""
import os
from PIL import Image, ImageDraw, ImageFont

W, H = 128, 64
HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data")
PREVIEW = "/tmp/fb_signs"


def font(size):
    try:
        return ImageFont.load_default(size)
    except TypeError:
        return ImageFont.load_default()


def text(d, s, y, size, fill, maxw=122):
    while size > 5:
        f = font(size)
        if d.textlength(s, font=f) <= maxw:
            break
        size -= 1
    f = font(size)
    tw = d.textlength(s, font=f)
    d.text(((W - tw) / 2, y), s, font=f, fill=fill)


def rgb15(im):
    px = []
    for y in range(H):
        row = []
        for x in range(W):
            c = im.getpixel((x, y))
            row.append((c[0] >> 3) | ((c[1] >> 3) << 5) | ((c[2] >> 3) << 10))
        px.append(row)
    return px


def write_bin(im, path):
    px = rgb15(im.convert("RGB"))
    order = []
    for y in range(H):
        for x in range(W):
            if px[y][x] not in order:
                order.append(px[y][x])
    if len(order) > 16:
        count = {}
        for y in range(H):
            for x in range(W):
                count[px[y][x]] = count.get(px[y][x], 0) + 1
        order = [c for c, _ in sorted(count.items(), key=lambda kv: -kv[1])[:16]]

        def near(v):
            r, g, b = v & 31, (v >> 5) & 31, (v >> 10) & 31
            best, bd = order[0], 1 << 30
            for c in order:
                dr, dg, db = r - (c & 31), g - ((c >> 5) & 31), b - ((c >> 10) & 31)
                dd = dr * dr + dg * dg + db * db
                if dd < bd:
                    best, bd = c, dd
            return best
        px = [[near(px[y][x]) for x in range(W)] for y in range(H)]
    pal = order + [0] * (16 - len(order))
    out = bytearray()
    for v in pal:
        out += bytes((v & 255, v >> 8))
    for y in range(H):
        for x in range(0, W, 2):
            out.append((order.index(px[y][x]) & 15) | ((order.index(px[y][x + 1]) & 15) << 4))
    open(path, "wb").write(out)
    return len(out)


def preview(name):
    raw = open(os.path.join(HERE, name + ".bin"), "rb").read()
    pal = [raw[i] | (raw[i + 1] << 8) for i in range(0, 32, 2)]
    out = Image.new("RGB", (W, H))
    for y in range(H):
        for x in range(W):
            b = raw[32 + y * 64 + x // 2]
            v = pal[(b >> 4) if x & 1 else (b & 15)]
            out.putpixel((x, y), ((v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3))
    out.resize((W * 4, H * 4), Image.NEAREST).save(os.path.join(PREVIEW, name + ".png"))


def window(d, x0, y0, x1, y1, frame, glass, cols=2, rows=1):
    d.rectangle([x0, y0, x1, y1], fill=frame)
    d.rectangle([x0 + 1, y0 + 1, x1 - 1, y1 - 1], fill=glass)
    for c in range(1, cols):
        x = x0 + (x1 - x0) * c // cols
        d.line([x, y0 + 1, x, y1 - 1], fill=frame)
    for r in range(1, rows):
        y = y0 + (y1 - y0) * r // rows
        d.line([x0 + 1, y, x1 - 1, y], fill=frame)
    d.line([x0 + 2, y0 + 6, x0 + 10, y0 + 2], fill=(238, 242, 250))


def door(d, x0, y0, x1, y1, frame, panel, glass=None):
    d.rectangle([x0, y0, x1, y1], fill=frame)
    d.rectangle([x0 + 1, y0 + 1, x1 - 1, y1 - 1], fill=panel)
    if glass:
        d.rectangle([x0 + 2, y0 + 2, x1 - 2, y0 + (y1 - y0) * 3 // 5], fill=glass)
    d.rectangle([x1 - 3, y0 + (y1 - y0) // 2, x1 - 2, y0 + (y1 - y0) // 2 + 4], fill=(236, 232, 206))


def cafe():
    im = Image.new("RGB", (W, H), (246, 236, 208))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W - 1, 17], fill=(212, 92, 96))
    d.rectangle([0, 18, W - 1, 19], fill=(150, 50, 60))
    text(d, "SUNNY SIDE CAFE", 1, 12, (255, 246, 224))
    for i in range(0, W, 8):
        d.rectangle([i, 20, i + 3, 26], fill=(250, 240, 216) if (i // 8) % 2 else (212, 92, 96))
    window(d, 6, 30, 46, 58, (128, 84, 52), (186, 214, 226), 2, 1)
    window(d, 82, 30, 122, 58, (128, 84, 52), (186, 214, 226), 2, 1)
    door(d, 52, 28, 76, 63, (96, 62, 40), (150, 96, 58), (206, 224, 228))
    d.ellipse([14, 42, 20, 48], fill=(240, 190, 100))
    d.rectangle([13, 45, 21, 49], fill=(250, 246, 236))
    d.rectangle([0, 60, W - 1, 63], fill=(176, 148, 110))
    return im


def hall():
    im = Image.new("RGB", (W, H), (214, 212, 204))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W - 1, 19], fill=(46, 68, 122))
    d.rectangle([0, 20, W - 1, 21], fill=(228, 190, 70))
    text(d, "TOWN HALL", 0, 12, (244, 214, 110))
    text(d, "AND EVENT STAGE", 11, 6, (198, 214, 236))
    for x in (8, 30, 96, 118):
        d.rectangle([x, 26, x + 5, 58], fill=(232, 230, 224))
        d.rectangle([x - 2, 24, x + 7, 27], fill=(180, 178, 172))
        d.rectangle([x - 2, 57, x + 7, 60], fill=(180, 178, 172))
    door(d, 48, 26, 80, 60, (120, 118, 112), (92, 70, 54), (60, 78, 96))
    for x in range(52, 78, 6):
        d.rectangle([x, 30, x + 2, 40], fill=(70, 50, 40))
    for x in range(42, 88, 8):
        d.ellipse([x, 21, x + 3, 24], fill=(250, 226, 120))
    d.rectangle([0, 61, W - 1, 63], fill=(160, 158, 150))
    return im


def workshop():
    im = Image.new("RGB", (W, H), (238, 208, 192))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W - 1, 17], fill=(116, 60, 132))
    d.rectangle([0, 18, W - 1, 19], fill=(240, 196, 100))
    text(d, "YOUR BEDROOM", 0, 11, (255, 246, 232))
    text(d, "WORKSHOP", 9, 10, (250, 214, 110))
    window(d, 8, 28, 50, 56, (110, 70, 50), (232, 214, 190), 2, 1)
    for i, c in enumerate([(236, 80, 120), (240, 200, 70), (60, 170, 170), (120, 80, 190), (240, 140, 70)]):
        d.ellipse([12 + i * 8, 34 + (i % 2) * 6, 18 + i * 8, 40 + (i % 2) * 6], fill=c)
        d.line([10 + i * 8, 30, 20 + i * 8, 30 + (i % 2) * 6], fill=(120, 90, 70))
    door(d, 78, 26, 104, 63, (90, 60, 46), (160, 108, 70), (222, 228, 222))
    d.rectangle([60, 36, 70, 48], fill=(236, 80, 120))
    d.ellipse([61, 39, 65, 44], fill=(238, 208, 192))
    d.ellipse([66, 39, 70, 44], fill=(238, 208, 192))
    d.rectangle([0, 60, W - 1, 63], fill=(176, 132, 108))
    return im


def arch():
    im = Image.new("RGB", (W, H), (22, 66, 74))
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, W - 1, 2], fill=(236, 196, 90))
    d.rectangle([0, 61, W - 1, 63], fill=(236, 196, 90))
    d.rectangle([0, 0, 2, 63], fill=(236, 196, 90))
    d.rectangle([W - 3, 0, W - 1, 63], fill=(236, 196, 90))
    text(d, "FRIENDSHIP", 6, 20, (250, 214, 100))
    text(d, "SQUARE", 28, 20, (248, 140, 170))
    cols = [(236, 80, 120), (240, 200, 70), (60, 170, 170), (120, 80, 190), (240, 140, 70), (110, 200, 110)]
    for i in range(14):
        c = cols[i % len(cols)]
        x = 8 + i * 8
        d.line([x, 57, x + 8, 57], fill=(230, 226, 210))
        d.ellipse([x + 1, 51, x + 6, 56], fill=c)
    return im


def main():
    os.makedirs(PREVIEW, exist_ok=True)
    for name, fn in [("fs_cafe", cafe), ("fs_hall", hall), ("fs_workshop", workshop), ("fs_arch", arch)]:
        size = write_bin(fn(), os.path.join(HERE, name + ".bin"))
        preview(name)
        print("%s.bin %d bytes" % (name, size))


if __name__ == "__main__":
    main()
