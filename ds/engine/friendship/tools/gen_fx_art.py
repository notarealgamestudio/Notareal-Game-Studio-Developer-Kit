#!/usr/bin/env python3
"""Pre-rendered art for the Friendship Bracelets DS visual effects (all generated at build-prep time).

Writes into ds/engine/friendship/data (the engine includes the generated *_bin.h headers):
  fx_sky.bin    512x256 8bpp panorama (131072 B). Index 0..47 sky gradient (horizon -> zenith), 48..55 clouds,
                56..59 sun/moon disc and halo, 60..63 far hills/skyline. The engine re-themes palette 0..63 per
                district and hour; rows 248..255 are reserved (a BG1 tile map is written over them at runtime).
  fx_pal.bin    256 RGB15 colours (512 B): default sky theme + the shimmer overlay colours at 128..191.
  fx_shim.bin   HDMA shimmer overlay for BG1: 64 8x8 8bpp tiles (4096 B) then the 32x32 tile map (2048 B).
  fx_env.bin    64x64 RGBA spherical environment map (matcap) for chrome/glass reflections (8192 B).
  fx_spr.bin    foreground particle sprites: 16 colour palette (32 B) + two 16x16 4bpp sprites (256 B).

Run from the repo root:  python3 ds/engine/friendship/tools/gen_fx_art.py
"""
import math
import os
import random
import struct
from PIL import Image

HERE = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "data")
PREVIEW = "/tmp/fb_fx"
os.makedirs(PREVIEW, exist_ok=True)


def rgb15(r, g, b):
    r = max(0, min(31, int(round(r)))); g = max(0, min(31, int(round(g)))); b = max(0, min(31, int(round(b))))
    return r | (g << 5) | (b << 10)


def to8(c):
    return (c & 31) * 255 // 31, ((c >> 5) & 31) * 255 // 31, ((c >> 10) & 31) * 255 // 31


# ------------------------------------------------------------------ animation.new sky palette stops
SKY_KEYS = [(31, 26, 16), (31, 19, 25), (19, 13, 31), (7, 9, 29)]   # horizon -> low -> mid -> zenith


def sky_palette():
    pal = [0] * 256
    n = 48
    for i in range(n):
        t = i / (n - 1) * (len(SKY_KEYS) - 1)
        k = min(len(SKY_KEYS) - 2, int(t)); f = t - k
        a, b = SKY_KEYS[k], SKY_KEYS[k + 1]
        pal[i] = rgb15(a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f, a[2] + (b[2] - a[2]) * f)
    cloud_lo, cloud_hi = (31, 31, 31), (17, 13, 26)
    for i in range(8):
        f = i / 7.0
        pal[48 + i] = rgb15(cloud_lo[0] + (cloud_hi[0] - cloud_lo[0]) * f, cloud_lo[1] + (cloud_hi[1] - cloud_lo[1]) * f,
                            cloud_lo[2] + (cloud_hi[2] - cloud_lo[2]) * f)
    pal[56] = rgb15(30, 22, 18); pal[57] = rgb15(31, 27, 19); pal[58] = rgb15(31, 30, 23); pal[59] = rgb15(31, 31, 29)
    pal[60] = rgb15(18, 16, 27); pal[61] = rgb15(12, 12, 23); pal[62] = rgb15(8, 8, 17); pal[63] = rgb15(5, 5, 12)
    # shimmer overlay colours (palette 128..191): four brightness ramps, one per hue
    ramps = [((14, 9, 2), (31, 29, 12)), ((14, 10, 13), (31, 27, 30)), ((2, 9, 13), (17, 31, 31)), ((13, 2, 8), (31, 15, 25))]
    for g, (a, b) in enumerate(ramps):
        for i in range(16):
            f = i / 15.0
            pal[128 + g * 16 + i] = rgb15(a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f, a[2] + (b[2] - a[2]) * f)
    return pal


# ------------------------------------------------------------------ animation.new sky panorama
def make_sky():
    W, H, HOR = 512, 256, 152
    img = [[47] * W for _ in range(H)]
    sun_x, sun_y, sun_r = 366, 66, 21

    def sky_index(x, y):
        t = max(0.0, min(1.0, (HOR - y) / float(HOR)))
        idx = (t ** 0.82) * 46.0
        d = math.hypot(x - sun_x, y - sun_y)
        if d < 96:
            idx -= (96 - d) / 96.0 * 11.0
        return max(0, min(47, int(idx)))

    for y in range(H):
        for x in range(W):
            img[y][x] = sky_index(x, y) if y < HOR else 47

    # clouds: clusters of ellipses, brighter on top
    rnd = random.Random(771)
    clouds = [(70, 96, 96), (190, 60, 80), (300, 112, 120), (430, 86, 92), (478, 40, 60), (120, 34, 54), (250, 128, 70), (392, 132, 84)]
    for cx, cy, cw in clouds:
        blobs = []
        n = 6 + rnd.randrange(4)
        for i in range(n):
            bx = cx + (i - (n - 1) / 2.0) * cw / n * 1.15 + rnd.uniform(-5, 5)
            br = cw * rnd.uniform(0.16, 0.30)
            by = cy + rnd.uniform(-br * 0.35, br * 0.25)
            blobs.append((bx, by, br * 1.35, br))
        for bx, by, rx, ry in blobs:
            for yy in range(int(by - ry), int(by + ry) + 1):
                if yy < 0 or yy >= HOR - 2:
                    continue
                for xx in range(int(bx - rx), int(bx + rx) + 1):
                    dx = (xx - bx) / rx; dy = (yy - by) / ry
                    if dx * dx + dy * dy <= 1.0:
                        v = (dy + 1.0) * 0.5                      # 0 top .. 1 bottom of the puff
                        shade = 48 + int(v * 5.2 + ((xx * 7 + yy * 3) & 3) * 0.35)
                        for wx in (xx, xx - W, xx + W):
                            if 0 <= wx < W and shade < img[yy][wx]:
                                img[yy][wx] = min(55, shade)
    # sun disc: halo, rim, core
    for y in range(H):
        for x in range(W):
            d = math.hypot(x - sun_x, y - sun_y)
            if d < sun_r * 0.62:
                img[y][x] = 59
            elif d < sun_r:
                img[y][x] = 58
            elif d < sun_r * 1.7:
                img[y][x] = 57
            elif d < sun_r * 2.6 and img[y][x] >= 0:
                img[y][x] = 56
    # far hills and skyline silhouettes on the horizon
    rnd = random.Random(4242)
    blds = []
    x = 0
    while x < W:
        bw = rnd.randrange(9, 24); bh = rnd.randrange(5, 19)
        blds.append((x, bw, bh)); x += bw + rnd.randrange(0, 3)
    for x in range(W):
        h1 = 139 - 9 * math.sin(x * 0.0125 + 1.3) - 5 * math.sin(x * 0.033 + 0.4)
        h2 = 146 - 5 * math.sin(x * 0.021 + 2.1) - 3 * math.sin(x * 0.052)
        y1 = int(h1); y2 = int(h2)
        for y in range(y1, HOR):
            img[y][x] = 60
        for y in range(y2, HOR):
            img[y][x] = 61
    for bx, bw, bh in blds:
        top = HOR - 4 - bh
        for xx in range(bx, bx + bw):
            if not (0 <= xx < W):
                continue
            for y in range(top, HOR):
                img[y][xx] = 63 if (xx - bx) in (1, bw - 2) else 62
            if bh > 12 and (xx - bx) % 4 == 2:
                for y in range(top + 2, HOR - 2, 4):
                    img[y][xx] = 59 if (bh > 16) else 57
    rows = [bytes(img[y]) for y in range(H)]
    for y in range(248, 256):
        rows[y] = bytes(W)
    return b"".join(rows)


# ------------------------------------------------------------------ shimmer overlay tiles + map
def make_shimmer():
    tiles = [bytearray(64) for _ in range(64)]

    def put(t, x, y, c):
        if 0 <= x < 8 and 0 <= y < 8:
            tiles[t][y * 8 + x] = c

    def base(hue, b):
        return 128 + hue * 16 + b
    # 1..8 single dots in four hues (soft and bright)
    for i in range(8):
        put(1 + i, 3 + (i & 1), 3 + ((i >> 1) & 1), base(i & 3, 9 + (i >> 2) * 5))
    # 9..16 3px plus glints
    for i in range(8):
        c = base(i & 3, 11 + (i >> 2) * 4); t = 9 + i
        put(t, 4, 3, c); put(t, 3, 4, c); put(t, 4, 4, base(i & 3, 6)); put(t, 5, 4, c); put(t, 4, 5, c)
    # 17..24 4-point stars
    for i in range(8):
        c = base(i & 3, 13 + (i >> 2) * 2); t = 17 + i
        put(t, 4, 4, base(i & 3, 15)); put(t, 4, 3, c); put(t, 4, 5, c); put(t, 3, 4, c); put(t, 5, 4, c)
        put(t, 2, 4, base(i & 3, 7)); put(t, 6, 4, base(i & 3, 7)); put(t, 4, 2, base(i & 3, 7)); put(t, 4, 6, base(i & 3, 7))
    # 25..32 diagonal dashes
    for i in range(8):
        c = base(i & 3, 10 + (i >> 2) * 4); t = 25 + i
        for k in range(3):
            put(t, 2 + k, 2 + k, c if k != 1 else base(i & 3, 14))
    # 33..40 2x2 soft dots
    for i in range(8):
        c = base(i & 3, 8 + (i >> 2) * 5); t = 33 + i
        put(t, 3, 3, c); put(t, 4, 3, c); put(t, 3, 4, c); put(t, 4, 4, base(i & 3, 13))
    # 41..48 short horizontal wave dashes
    for i in range(8):
        c = base(i & 3, 9 + (i >> 2) * 4); t = 41 + i
        put(t, 1, 4, base(i & 3, 6)); put(t, 2, 4, c); put(t, 3, 3, base(i & 3, 14)); put(t, 4, 4, c); put(t, 5, 5, c); put(t, 6, 5, base(i & 3, 6))
    # 49..63 small trailing dots
    for i in range(15):
        put(49 + i, 2 + (i % 5), 2 + (i // 5), base(i & 3, 7 + (i % 3) * 3))
    rnd = random.Random(99)
    m = [0] * (32 * 32)
    for _ in range(74):
        cx = rnd.randrange(32); cy = rnd.randrange(32)
        n = rnd.randrange(1, 4)
        for _k in range(n):
            x = (cx + rnd.randrange(-1, 2)) & 31; y = (cy + rnd.randrange(-1, 2)) & 31
            m[y * 32 + x] = rnd.randrange(1, 49)
    out = b"".join(bytes(t) for t in tiles) + struct.pack("<1024H", *m)
    return out, tiles, m


# ------------------------------------------------------------------ chrome / glass environment map
def make_env():
    S = 64
    px = []
    for y in range(S):
        for x in range(S):
            nx = (x - 31.5) / 32.0; ny = -(y - 31.5) / 32.0
            r2 = nx * nx + ny * ny
            nz = math.sqrt(max(0.0, 1.0 - r2))
            # base: studio sky above, dark plum floor below, pale horizon line
            if ny > 0:
                t = ny ** 0.7
                r = 30 - 20 * t + 10 * (1 - nz); g = 26 - 8 * t; b = 31 - 2 * t
            else:
                t = (-ny) ** 0.6
                r = 18 - 10 * t; g = 12 - 6 * t; b = 26 - 8 * t
            # horizon glow
            hz = math.exp(-(ny * ny) * 90.0)
            r += 14 * hz; g += 12 * hz; b += 6 * hz
            # sun highlight upper-right
            sx, sy = 0.40, 0.46
            ds = math.hypot(nx - sx, ny - sy)
            hl = max(0.0, 1.0 - ds / 0.30) ** 2
            r += 34 * hl; g += 30 * hl; b += 20 * hl
            # pink neon band and cyan band (stylised studio strips)
            p = abs(ny - (-0.32 + 0.28 * nx * nx))
            pb = math.exp(-(p * p) * 260.0)
            r += 26 * pb; g += 8 * pb; b += 18 * pb
            c = abs(ny - (0.30 * nx + 0.52))
            cb = math.exp(-(c * c) * 220.0)
            r += 4 * cb; g += 20 * cb; b += 26 * cb
            # rim darkening at the grazing edge of the sphere
            edge = max(0.0, 1.0 - nz) ** 2
            r *= 1.0 - 0.55 * edge; g *= 1.0 - 0.55 * edge; b *= 1.0 - 0.45 * edge
            col = rgb15(r * 31 / 32.0, g * 31 / 32.0, b * 31 / 32.0) | 0x8000
            px.append(col)
    return struct.pack("<%dH" % (S * S), *px)


# ------------------------------------------------------------------ particle sprites (16x16 4bpp)
def make_sprites():
    pal = [0] * 16
    pal[1] = rgb15(31, 31, 31); pal[2] = rgb15(31, 27, 11); pal[3] = rgb15(31, 15, 24); pal[4] = rgb15(31, 24, 29)
    pal[5] = rgb15(15, 30, 31); pal[6] = rgb15(31, 23, 13); pal[7] = rgb15(24, 12, 22)
    spr = [[[0] * 16 for _ in range(16)] for _ in range(2)]
    # 0: four-point sparkle
    for y in range(16):
        for x in range(16):
            dx = x - 7.5; dy = y - 7.5
            ax, ay = abs(dx), abs(dy)
            if ax < 0.6 and ay < 7.5:
                spr[0][y][x] = 1 if ay < 3.5 else 2
            elif ay < 0.6 and ax < 7.5:
                spr[0][y][x] = 1 if ax < 3.5 else 2
            elif ax + ay < 4.2:
                spr[0][y][x] = 1 if ax + ay < 2.2 else 3
            elif ax + ay < 5.4:
                spr[0][y][x] = 4
    # 1: petal / heart
    for y in range(16):
        for x in range(16):
            fx = (x - 7.5) / 6.2; fy = (y - 8.2) / 6.6
            v = (fx * fx + fy * fy - 0.55) ** 3 - fx * fx * fy ** 3 * 2.2
            if v < -0.18:
                spr[1][y][x] = 4 if (x + y) % 5 == 0 else 3
            elif v < 0.0:
                spr[1][y][x] = 4
    tiles = []
    for s in range(2):
        for t in range(4):
            tx = (t & 1) * 8; ty = (t >> 1) * 8
            data = bytearray(32)
            for y in range(8):
                for xb in range(4):
                    lo = spr[s][ty + y][tx + xb * 2] & 15
                    hi = spr[s][ty + y][tx + xb * 2 + 1] & 15
                    data[y * 4 + xb] = lo | (hi << 4)
            tiles.append(bytes(data))
    return struct.pack("<16H", *pal) + b"".join(tiles)


def main():
    pal = sky_palette()
    sky = make_sky()
    assert len(sky) == 512 * 256
    open(os.path.join(HERE, "fx_sky.bin"), "wb").write(sky)
    open(os.path.join(HERE, "fx_pal.bin"), "wb").write(struct.pack("<256H", *pal))
    shim, tiles, m = make_shimmer()
    open(os.path.join(HERE, "fx_shim.bin"), "wb").write(shim)
    env = make_env()
    open(os.path.join(HERE, "fx_env.bin"), "wb").write(env)
    spr = make_sprites()
    open(os.path.join(HERE, "fx_spr.bin"), "wb").write(spr)
    print("fx_sky.bin", len(sky), "fx_pal.bin", 512, "fx_shim.bin", len(shim), "fx_env.bin", len(env), "fx_spr.bin", len(spr))

    # previews (decoded back from the generated data)
    im = Image.new("RGB", (512, 256))
    for y in range(256):
        for x in range(512):
            im.putpixel((x, y), to8(pal[sky[y * 512 + x]]))
    im.save(os.path.join(PREVIEW, "sky.png"))
    im = Image.new("RGB", (64, 64))
    for y in range(64):
        for x in range(64):
            im.putpixel((x, y), to8(struct.unpack_from("<H", env, (y * 64 + x) * 2)[0]))
    im.resize((256, 256), Image.NEAREST).save(os.path.join(PREVIEW, "env.png"))
    im = Image.new("RGB", (256, 256))
    for y in range(256):
        for x in range(256):
            t = m[(y // 8) * 32 + (x // 8)]
            c = tiles[t][(y % 8) * 8 + (x % 8)]
            im.putpixel((x, y), to8(pal[c]) if c else (20, 16, 36))
    im.save(os.path.join(PREVIEW, "shimmer.png"))
    im = Image.new("RGB", (32, 16))
    for s in range(2):
        for y in range(16):
            for x in range(16):
                t = s * 4 + (y // 8) * 2 + (x // 8)
                b = spr[32 + t * 32 + (y % 8) * 4 + (x % 8) // 2]
                c = (b & 15) if (x % 2) == 0 else (b >> 4)
                im.putpixel((s * 16 + x, y), to8(struct.unpack_from("<H", spr, c * 2)[0]) if c else (20, 16, 36))
    im.resize((256, 128), Image.NEAREST).save(os.path.join(PREVIEW, "sprites.png"))


if __name__ == "__main__":
    main()
