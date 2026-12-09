"""Render areas to PNG the way the SNES will draw them (ground, then overlay)."""
import sys
sys.path.insert(0, "tools")
from PIL import Image
import sets, maps


def untile(b):
    px = []
    for y in range(8):
        b0, b1, b2, b3 = b[y * 2], b[y * 2 + 1], b[16 + y * 2], b[16 + y * 2 + 1]
        for x in range(8):
            bit = 7 - x
            px.append(((b0 >> bit) & 1) | (((b1 >> bit) & 1) << 1) | (((b2 >> bit) & 1) << 2) | (((b3 >> bit) & 1) << 3))
    return px


def draw_mt(img, s, dec, mt, ox, oy):
    for k, w in enumerate(s.mt.words[mt]):
        t = w & 0x3FF
        pal = s.pals[((w >> 10) & 7) - 2]
        fx, fy = w & 0x4000, w & 0x8000
        px = dec[t]
        for y in range(8):
            for x in range(8):
                sx, sy = (7 - x) if fx else x, (7 - y) if fy else y
                c = px[sy * 8 + sx]
                if c:
                    img.putpixel((ox + (k % 2) * 8 + x, oy + (k // 2) * 8 + y), pal[c])


def render_area(a):
    s = a.set
    dec = [untile(t) for t in s.tiles.data]
    img = Image.new("RGB", (a.w * 16, a.h * 16), (0, 0, 0))
    for y in range(a.h):
        for x in range(a.w):
            draw_mt(img, s, dec, a.g[y][x], x * 16, y * 16)
    for y in range(a.h):
        for x in range(a.w):
            if a.o[y][x]:
                draw_mt(img, s, dec, a.o[y][x], x * 16, y * 16)
    return img


def render(names, out_dir="/tmp"):
    built = {f().name: f() for f in sets.ALL}
    areas = maps.build(built)
    for a in areas:
        if names and a.name not in names:
            continue
        s = a.set
        dec = [untile(t) for t in s.tiles.data]
        img = Image.new("RGB", (a.w * 16, a.h * 16), (0, 0, 0))
        for y in range(a.h):
            for x in range(a.w):
                draw_mt(img, s, dec, a.g[y][x], x * 16, y * 16)
        for y in range(a.h):
            for x in range(a.w):
                if a.o[y][x]:
                    draw_mt(img, s, dec, a.o[y][x], x * 16, y * 16)
        img.save(f"{out_dir}/map_{a.name}.png")


if __name__ == "__main__":
    render(sys.argv[1:])
