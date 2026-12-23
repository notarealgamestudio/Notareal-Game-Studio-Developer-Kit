#!/usr/bin/env python3
# Pre-rendered asset generator for Legend of Stevie (WP-7.137).
# Writes 16-bit RGB555 binary assets into ds/engine/stevie3d/data/.
# Bit 15 is the DS direct-colour alpha bit: 1 = opaque, 0 = transparent.
import math, os, random, struct
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.dirname(os.path.abspath(__file__))
DATA = os.path.join(ROOT, 'data')
os.makedirs(DATA, exist_ok=True)

def rgb15(r, g, b, a=True):
    r = max(0, min(255, int(r))); g = max(0, min(255, int(g))); b = max(0, min(255, int(b)))
    v = ((r >> 3) & 31) | (((g >> 3) & 31) << 5) | (((b >> 3) & 31) << 10)
    if a: v |= 0x8000
    return v

def save_u16(name, pixels, w, h):
    # pixels: list of (r,g,b,a) row-major, a 0..255
    out = bytearray()
    for (r, g, b, a) in pixels:
        out += struct.pack('<H', rgb15(r, g, b, a > 127))
    with open(os.path.join(DATA, name + '.bin'), 'wb') as f:
        f.write(out)
    print(name, w, h, len(out))

def save_img(name, img, alpha=True):
    img = img.convert('RGBA')
    w, h = img.size
    px = list(img.getdata())
    save_u16(name, px, w, h)

def vnoise(x, y, cells, seed, size=64):
    gx = x * cells // size; gy = y * cells // size
    rx = (x * cells) % size; ry = (y * cells) % size
    gx1 = (gx + 1) % cells; gy1 = (gy + 1) % cells
    def h(a, b):
        n = (a * 374761393 + b * 668265263 + seed * 2246822519) & 0xFFFFFFFF
        n ^= n >> 13; n = (n * 1274126177) & 0xFFFFFFFF
        return (n ^ (n >> 16)) & 255
    a = h(gx, gy); b = h(gx1, gy); c = h(gx, gy1); d = h(gx1, gy1)
    top = a * (size - rx) + b * rx
    bot = c * (size - rx) + d * rx
    return (top * (size - ry) + bot * ry) >> (2 * int(math.log2(size)))

def tex_grass():
    px = []
    for y in range(64):
        for x in range(64):
            n = vnoise(x, y, 8, 11); m = vnoise(x, y, 16, 37)
            h = (x * 73856093 ^ y * 19349663 ^ 73) & 0xFFFFFFFF
            grain = (h >> 24) & 15
            r = 8 + (n >> 3) + (m >> 4) + (grain >> 3)
            g = 22 + (n >> 1) + (m >> 2) + (grain >> 2)
            b = 7 + (n >> 4) + (m >> 4)
            if n > 150 and m > 170: g += 8; r -= 2
            if (h & 31) < 4: g += 14; r += 6; b += 2
            elif (h & 31) > 29: r += 10; g += 4; b += 4
            if (h & 1023) == 7: r, g, b = 190, 190, 110
            if (h & 2047) == 19: r, g, b = 220, 170, 210
            px.append((min(255, r), min(255, g), min(255, b), 255))
    save_u16('tex_grass', px, 64, 64)

def tex_sand():
    px = []
    for y in range(64):
        for x in range(64):
            n = vnoise(x, y, 8, 201); m = vnoise(x, y, 16, 211)
            ripple = int(10 * math.sin((x * 0.55 + y * 0.22 + n * 0.04)))
            h = (x * 92837111 ^ y * 689287499 ^ 17) & 0xFFFFFFFF
            grain = (h >> 24) & 15
            r = 178 + (n >> 3) + ripple + (grain >> 3)
            g = 142 + (n >> 4) + ripple + (grain >> 4)
            b = 84 + (n >> 5) + (ripple >> 1) + (grain >> 5)
            if (h & 255) == 3: r, g, b = 120, 92, 58
            if (h & 511) == 9: r, g, b = 214, 186, 128
            px.append((min(255, r), min(255, g), min(255, b), 255))
    save_u16('tex_sand', px, 64, 64)

def tex_snow():
    px = []
    for y in range(64):
        for x in range(64):
            n = vnoise(x, y, 8, 301); m = vnoise(x, y, 16, 311)
            h = (x * 19349663 ^ y * 83492791 ^ 29) & 0xFFFFFFFF
            grain = (h >> 24) & 15
            r = 190 + (n >> 3) + (grain >> 4)
            g = 204 + (n >> 3) + (grain >> 4)
            b = 222 + (n >> 4) + (grain >> 4)
            if n < 80 and m < 100: r -= 18; g -= 10; b += 2
            if (h & 511) == 5: r, g, b = 245, 250, 255
            px.append((min(255, r), min(255, g), min(255, b), 255))
    save_u16('tex_snow', px, 64, 64)

def tex_stone():
    px = []
    for y in range(64):
        for x in range(64):
            n = vnoise(x, y, 8, 401); m = vnoise(x, y, 16, 411)
            row = y // 16
            off = 8 if row & 1 else 0
            bx = (x + off) % 32; by = y % 16
            mortar = (bx < 2) or (by < 2)
            h = (x * 2654435761 ^ y * 40503 ^ 43) & 0xFFFFFFFF
            grain = (h >> 24) & 15
            tone = 112 + (n >> 3) + (m >> 4) + (grain >> 3)
            if mortar: tone -= 38
            r = tone + 4; g = tone + 2; b = tone - 2
            if n > 180 and m > 170 and not mortar: g += 10; r -= 4
            px.append((max(0, min(255, r)), max(0, min(255, g)), max(0, min(255, b)), 255))
    save_u16('tex_stone', px, 64, 64)

def tex_ash():
    px = []
    for y in range(64):
        for x in range(64):
            n = vnoise(x, y, 8, 501); m = vnoise(x, y, 16, 511)
            h = (x * 374761393 ^ y * 668265263 ^ 53) & 0xFFFFFFFF
            grain = (h >> 24) & 15
            tone = 34 + (n >> 4) + (m >> 5) + (grain >> 4)
            r = tone + 8; g = tone + 2; b = tone + 4
            if n > 190 and m > 180: r += 26; g += 8; b += 2
            if (h & 1023) == 11: r, g, b = 190, 78, 24
            px.append((min(255, r), min(255, g), min(255, b), 255))
    save_u16('tex_ash', px, 64, 64)

def tex_rock():
    px = []
    for y in range(64):
        for x in range(64):
            n = vnoise(x, y, 8, 601); m = vnoise(x, y, 16, 611)
            h = (x * 83492791 ^ y * 19349663 ^ 61) & 0xFFFFFFFF
            grain = (h >> 24) & 15
            layer = int(18 * math.sin((y * 0.42 + n * 0.035)))
            tone = 118 + (n >> 3) + (m >> 4) + (grain >> 3) + (layer >> 2)
            r = tone + 8; g = tone + 3; b = tone - 4
            if layer > 8: r += 10; g += 6; b -= 2
            elif layer < -8: r -= 12; g -= 10; b -= 8
            if n > 190 and m > 180 and layer > -4: g += 12; r -= 4
            px.append((max(0, min(255, r)), max(0, min(255, g)), max(0, min(255, b)), 255))
    save_u16('tex_rock', px, 64, 64)

def tex_wood():
    px = []
    for y in range(64):
        for x in range(64):
            n = vnoise(x, y, 8, 701); m = vnoise(x, y, 16, 711)
            grain = int(12 * math.sin(x * 0.55 + n * 0.08 + y * 0.08))
            plank = (y % 16) < 2
            h = (x * 2654435761 ^ y * 40503 ^ 71) & 0xFFFFFFFF
            tone = 112 + (n >> 4) + (m >> 5) + (grain >> 2) + ((h >> 24) & 7)
            if plank: tone -= 42
            r = tone + 34; g = tone + 8; b = tone - 22
            px.append((max(0, min(255, r)), max(0, min(255, g)), max(0, min(255, b)), 255))
    save_u16('tex_wood', px, 64, 64)

def tex_tree():
    img = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    # trunk
    d.rectangle([29, 44, 35, 63], fill=(74, 46, 24, 255))
    d.rectangle([31, 44, 33, 63], fill=(104, 68, 34, 255))
    # layered pine branches, dark to light
    layers = [
        ([(32, 2), (18, 22), (46, 22)], (18, 74, 34, 255)),
        ([(32, 10), (12, 34), (52, 34)], (22, 92, 40, 255)),
        ([(32, 20), (8, 46), (56, 46)], (28, 112, 46, 255)),
        ([(32, 30), (12, 56), (52, 56)], (34, 128, 52, 255)),
    ]
    for pts, col in layers:
        d.polygon(pts, fill=col)
    # sunlit left edges and dark right edges
    for pts, col in [([(32, 2), (18, 22), (26, 22)], (58, 150, 68, 255)),
                     ([(32, 10), (12, 34), (22, 34)], (62, 158, 72, 255)),
                     ([(32, 20), (8, 46), (20, 46)], (68, 166, 78, 255)),
                     ([(32, 30), (12, 56), (24, 56)], (74, 174, 84, 255))]:
        d.polygon(pts, fill=col)
    for pts in [[(32, 2), (46, 22), (38, 22)], [(32, 10), (52, 34), (42, 34)],
                [(32, 20), (56, 46), (44, 46)], [(32, 30), (52, 56), (42, 56)]]:
        d.polygon(pts, fill=(14, 58, 28, 255))
    # snow/light flecks
    for (x, y) in [(24, 18), (28, 28), (20, 40), (36, 14), (40, 38), (30, 48)]:
        d.point((x, y), fill=(150, 210, 140, 255))
    save_img('tex_tree', img)

def tex_cloud():
    img = Image.new('RGBA', (64, 64), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    blobs = [(18, 38, 16), (30, 30, 20), (44, 36, 17), (52, 42, 12), (12, 44, 11), (36, 44, 18)]
    for (cx, cy, r) in blobs:
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(232, 238, 250, 255))
    for (cx, cy, r) in [(24, 34, 10), (38, 28, 12), (48, 38, 9)]:
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(255, 255, 255, 255))
    for (cx, cy, r) in [(22, 46, 12), (40, 48, 14), (54, 46, 8)]:
        d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=(176, 194, 224, 255))
    save_img('tex_cloud', img)

def tex_sun():
    img = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    for r, col in [(15, (255, 190, 70, 255)), (12, (255, 224, 120, 255)), (9, (255, 250, 210, 255))]:
        d.ellipse([16 - r, 16 - r, 16 + r, 16 + r], fill=col)
    for a in range(0, 360, 45):
        x = 16 + math.cos(math.radians(a)) * 13; y = 16 + math.sin(math.radians(a)) * 13
        d.rectangle([x - 1, y - 1, x + 1, y + 1], fill=(255, 236, 150, 255))
    save_img('tex_sun', img)

def tex_moon():
    img = Image.new('RGBA', (32, 32), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)
    d.ellipse([4, 4, 28, 28], fill=(226, 232, 250, 255))
    d.ellipse([12, 2, 34, 24], fill=(0, 0, 0, 0))
    for (x, y, r) in [(10, 16, 2), (14, 22, 2), (8, 22, 1), (16, 12, 1)]:
        d.ellipse([x - r, y - r, x + r, y + r], fill=(176, 186, 214, 255))
    save_img('tex_moon', img)

def title_bg():
    W, H = 256, 192
    img = Image.new('RGB', (W, H))
    px = img.load()
    # sky gradient with dithering
    for y in range(H):
        t = y / 150.0
        if t < 0.55:
            k = t / 0.55
            r = int(18 + 40 * k); g = int(44 + 70 * k); b = int(112 + 70 * k)
        else:
            k = min(1.0, (t - 0.55) / 0.45)
            r = int(58 + 172 * k); g = int(114 + 96 * k); b = int(182 + 20 * k)
        for x in range(W):
            d = ((x + y) & 1) * 2 - 1
            px[x, y] = (max(0, min(255, r + d)), max(0, min(255, g + d)), max(0, min(255, b + d)))
    d = ImageDraw.Draw(img)
    # sun and halo
    for r, col in [(34, (255, 196, 120)), (26, (255, 220, 150)), (18, (255, 244, 200))]:
        d.ellipse([196 - r, 58 - r, 196 + r, 58 + r], fill=col)
    # clouds
    for (cx, cy, s) in [(50, 42, 1.0), (120, 30, 0.8), (220, 88, 0.7), (20, 82, 0.6)]:
        for (ox, oy, rr) in [(-18, 4, 10), (0, 0, 14), (18, 4, 11), (32, 7, 7)]:
            d.ellipse([cx + (ox - rr) * s, cy + (oy - rr * 0.6) * s, cx + (ox + rr) * s, cy + (oy + rr * 0.6) * s],
                      fill=(236, 240, 252))
    # far mountains
    d.polygon([(0, 132), (34, 92), (62, 118), (96, 78), (132, 116), (168, 86), (206, 120), (236, 96), (256, 118), (256, 160), (0, 160)],
              fill=(64, 84, 128))
    d.polygon([(0, 140), (46, 108), (82, 130), (120, 100), (158, 132), (198, 106), (232, 128), (256, 114), (256, 170), (0, 170)],
              fill=(48, 66, 104))
    # plateau hills
    d.polygon([(0, 150), (40, 132), (88, 140), (128, 126), (176, 138), (220, 128), (256, 140), (256, 192), (0, 192)],
              fill=(38, 104, 52))
    d.polygon([(0, 162), (52, 148), (104, 158), (150, 144), (206, 156), (256, 148), (256, 192), (0, 192)],
              fill=(28, 82, 42))
    # winding path
    d.polygon([(118, 192), (132, 168), (146, 154), (140, 146), (128, 156), (110, 192)], fill=(176, 148, 92))
    d.polygon([(122, 192), (134, 170), (146, 156), (142, 152), (130, 164), (114, 192)], fill=(206, 180, 118))
    # distant tower and trees
    d.rectangle([186, 112, 194, 142], fill=(58, 62, 82))
    d.polygon([(184, 112), (190, 98), (196, 112)], fill=(40, 44, 64))
    d.rectangle([188, 118, 192, 124], fill=(255, 214, 110))
    for (tx, ty, s) in [(24, 150, 1.0), (44, 158, 0.8), (70, 150, 1.1), (214, 152, 1.0), (236, 160, 0.8), (160, 150, 0.7)]:
        d.rectangle([tx - 2 * s, ty, tx + 2 * s, ty + 14 * s], fill=(64, 40, 22))
        for k in range(3):
            w = (14 - k * 3) * s; y0 = ty - 6 * s + k * 8 * s
            d.polygon([(tx, y0 - 10 * s), (tx - w, y0 + 8 * s), (tx + w, y0 + 8 * s)], fill=(18 + k * 6, 74 + k * 12, 34 + k * 4))
    # foreground grass blades and flowers
    rnd = random.Random(7)
    for _ in range(260):
        x = rnd.randrange(0, W); y = rnd.randrange(166, H)
        d.line([x, y, x + rnd.randrange(-2, 3), y - rnd.randrange(2, 6)], fill=(54, 132, 62))
    for _ in range(24):
        x = rnd.randrange(4, W - 4); y = rnd.randrange(168, H - 4)
        d.point((x, y), fill=(240, 220, 120))
    # dark vignette at bottom for title text
    for y in range(150, H):
        k = (y - 150) / 42.0
        for x in range(W):
            r, g, b = px[x, y]
            px[x, y] = (int(r * (1 - 0.45 * k)), int(g * (1 - 0.45 * k)), int(b * (1 - 0.45 * k)))
    save_img('title', img)

def ui_bg():
    W, H = 256, 192
    img = Image.new('RGB', (W, H))
    px = img.load()
    for y in range(H):
        for x in range(W):
            # deep navy to purple gradient with a subtle diamond lattice
            t = y / float(H - 1)
            r = int(8 + 10 * t); g = int(12 + 8 * t); b = int(26 + 18 * t)
            if ((x + y) % 16 == 0) or ((x - y) % 16 == 0):
                r += 5; g += 6; b += 10
            if (x % 32 == 0 and y % 32 == 0):
                r += 14; g += 12; b += 8
            # vignette
            dx = (x - W / 2) / (W / 2); dy = (y - H / 2) / (H / 2)
            v = 1.0 - 0.35 * min(1.0, dx * dx + dy * dy)
            px[x, y] = (int(r * v), int(g * v), int(b * v))
    d = ImageDraw.Draw(img)
    # gold corner ornaments and thin frame
    gold = (150, 124, 54); gold2 = (96, 78, 34)
    d.rectangle([0, 0, W - 1, H - 1], outline=gold2)
    d.rectangle([2, 2, W - 3, H - 3], outline=gold)
    for (cx, cy, sx, sy) in [(4, 4, 1, 1), (W - 5, 4, -1, 1), (4, H - 5, 1, -1), (W - 5, H - 5, -1, -1)]:
        d.line([cx, cy, cx + 18 * sx, cy], fill=gold)
        d.line([cx, cy, cx, cy + 18 * sy], fill=gold)
        d.polygon([(cx + 4 * sx, cy + 4 * sy), (cx + 10 * sx, cy + 4 * sy), (cx + 4 * sx, cy + 10 * sy)], fill=gold)
    save_img('ui_bg', img)

def icons():
    # 16 icons, 16x16 each, RGBA
    S = 16
    def new(): return Image.new('RGBA', (S, S), (0, 0, 0, 0))
    def rect(d, x0, y0, x1, y1, c): d.rectangle([x0, y0, x1, y1], fill=c)
    out = []
    # 0 sword
    im = new(); d = ImageDraw.Draw(im)
    d.polygon([(12, 2), (14, 4), (6, 12), (4, 12), (4, 10)], fill=(210, 220, 232, 255))
    d.line([(5, 11), (11, 5)], fill=(255, 255, 255, 255))
    rect(d, 2, 11, 5, 14, (190, 150, 50, 255)); rect(d, 1, 13, 3, 15, (120, 80, 30, 255))
    out.append(im)
    # 1 shield
    im = new(); d = ImageDraw.Draw(im)
    d.polygon([(3, 2), (13, 2), (13, 9), (8, 14), (3, 9)], fill=(70, 110, 170, 255))
    d.polygon([(5, 4), (11, 4), (11, 9), (8, 12), (5, 9)], fill=(120, 170, 230, 255))
    rect(d, 7, 4, 8, 11, (240, 220, 140, 255)); rect(d, 5, 7, 10, 8, (240, 220, 140, 255))
    out.append(im)
    # 2 glider
    im = new(); d = ImageDraw.Draw(im)
    d.polygon([(2, 4), (14, 4), (12, 8), (8, 6), (4, 8)], fill=(190, 80, 50, 255))
    d.line([(8, 6), (8, 14)], fill=(230, 210, 170, 255)); d.line([(5, 8), (8, 14)], fill=(230, 210, 170, 255)); d.line([(11, 8), (8, 14)], fill=(230, 210, 170, 255))
    out.append(im)
    # 3 slate
    im = new(); d = ImageDraw.Draw(im)
    rect(d, 3, 2, 12, 13, (30, 40, 54, 255)); rect(d, 4, 3, 11, 12, (70, 190, 210, 255))
    rect(d, 5, 4, 10, 6, (20, 60, 80, 255)); rect(d, 6, 8, 9, 9, (240, 240, 160, 255)); rect(d, 7, 10, 8, 11, (240, 240, 160, 255))
    out.append(im)
    # 4 horse
    im = new(); d = ImageDraw.Draw(im)
    rect(d, 4, 5, 11, 10, (140, 90, 50, 255)); rect(d, 10, 3, 13, 7, (160, 105, 60, 255))
    rect(d, 4, 10, 5, 14, (100, 60, 30, 255)); rect(d, 10, 10, 11, 14, (100, 60, 30, 255))
    rect(d, 3, 5, 4, 8, (60, 40, 20, 255)); rect(d, 11, 4, 12, 5, (20, 20, 20, 255))
    out.append(im)
    # 5 heart
    im = new(); d = ImageDraw.Draw(im)
    d.ellipse([2, 3, 8, 9], fill=(220, 40, 50, 255)); d.ellipse([8, 3, 14, 9], fill=(220, 40, 50, 255))
    d.polygon([(2, 7), (14, 7), (8, 14)], fill=(220, 40, 50, 255))
    d.ellipse([4, 4, 6, 6], fill=(255, 160, 160, 255))
    out.append(im)
    # 6 stamina
    im = new(); d = ImageDraw.Draw(im)
    d.polygon([(9, 1), (3, 9), (7, 9), (6, 15), (13, 6), (9, 6)], fill=(90, 220, 90, 255))
    out.append(im)
    # 7 shrine
    im = new(); d = ImageDraw.Draw(im)
    rect(d, 3, 12, 12, 14, (120, 120, 130, 255)); rect(d, 5, 6, 10, 12, (160, 160, 170, 255))
    d.polygon([(8, 1), (13, 6), (3, 6)], fill=(230, 150, 50, 255)); rect(d, 7, 8, 8, 11, (80, 230, 240, 255))
    out.append(im)
    # 8 camp
    im = new(); d = ImageDraw.Draw(im)
    d.polygon([(8, 2), (2, 13), (14, 13)], fill=(170, 120, 70, 255)); d.polygon([(8, 5), (5, 13), (11, 13)], fill=(80, 50, 30, 255))
    rect(d, 7, 10, 8, 13, (250, 180, 50, 255))
    out.append(im)
    # 9 token
    im = new(); d = ImageDraw.Draw(im)
    d.ellipse([3, 3, 12, 12], fill=(250, 210, 60, 255)); d.ellipse([5, 5, 10, 10], fill=(255, 245, 170, 255))
    rect(d, 7, 1, 8, 3, (250, 210, 60, 255)); rect(d, 7, 12, 8, 14, (250, 210, 60, 255))
    out.append(im)
    # 10 chest
    im = new(); d = ImageDraw.Draw(im)
    rect(d, 2, 6, 13, 13, (140, 86, 40, 255)); rect(d, 2, 4, 13, 7, (180, 120, 56, 255))
    rect(d, 2, 7, 13, 8, (240, 200, 70, 255)); rect(d, 7, 7, 8, 10, (240, 200, 70, 255))
    out.append(im)
    # 11 fire
    im = new(); d = ImageDraw.Draw(im)
    d.polygon([(8, 1), (12, 8), (10, 14), (6, 14), (4, 8)], fill=(240, 90, 30, 255))
    d.polygon([(8, 5), (10, 10), (8, 13), (6, 10)], fill=(255, 220, 80, 255))
    out.append(im)
    # 12 water
    im = new(); d = ImageDraw.Draw(im)
    d.polygon([(8, 1), (13, 8), (11, 13), (5, 13), (3, 8)], fill=(50, 130, 230, 255))
    d.ellipse([5, 8, 8, 11], fill=(170, 220, 255, 255))
    out.append(im)
    # 13 ice
    im = new(); d = ImageDraw.Draw(im)
    for a in range(0, 180, 60):
        dx = math.cos(math.radians(a)) * 6; dy = math.sin(math.radians(a)) * 6
        d.line([(8 - dx, 8 - dy), (8 + dx, 8 + dy)], fill=(160, 230, 255, 255), width=2)
    d.ellipse([6, 6, 9, 9], fill=(240, 250, 255, 255))
    out.append(im)
    # 14 shock
    im = new(); d = ImageDraw.Draw(im)
    d.polygon([(9, 1), (4, 8), (7, 8), (5, 15), (12, 6), (8, 6)], fill=(250, 230, 70, 255))
    out.append(im)
    # 15 wind
    im = new(); d = ImageDraw.Draw(im)
    for y in (4, 8, 12):
        d.arc([2, y - 3, 12, y + 3], 200, 340, fill=(170, 240, 200, 255), width=2)
        d.line([(8, y), (14, y)], fill=(170, 240, 200, 255), width=2)
    out.append(im)
    # pack 16x16 tiles into one 16*16*16*2 byte file
    outb = bytearray()
    for im in out:
        im = im.convert('RGBA')
        for (r, g, b, a) in im.getdata():
            outb += struct.pack('<H', rgb15(r, g, b, a > 127))
    with open(os.path.join(DATA, 'icons.bin'), 'wb') as f:
        f.write(outb)
    print('icons', 16, 16, len(outb))

def tex_face(name, hair, beard=False, lips=(170, 80, 74), skin=(252, 198, 152)):
    # 32x32 face card for the low-poly character models: skin, fringe, eyes, brows, nose and mouth.
    img = Image.new('RGBA', (32, 32), skin + (255,))
    d = ImageDraw.Draw(img)
    dark = tuple(max(0, c - 70) for c in hair)
    # hair fringe across the top and sideburns
    d.rectangle([0, 0, 31, 7], fill=hair + (255,))
    d.polygon([(0, 7), (8, 12), (16, 9), (24, 12), (31, 7), (31, 0), (0, 0)], fill=hair + (255,))
    d.rectangle([0, 6, 2, 18], fill=hair + (255,)); d.rectangle([29, 6, 31, 18], fill=hair + (255,))
    # brows
    d.rectangle([6, 11, 12, 12], fill=dark + (255,)); d.rectangle([19, 11, 25, 12], fill=dark + (255,))
    # eyes: white, dark pupil, small highlight
    for ex in (9, 22):
        d.ellipse([ex - 4, 13, ex + 4, 19], fill=(250, 250, 250, 255))
        d.ellipse([ex - 2, 14, ex + 2, 18], fill=(46, 32, 24, 255))
        d.point((ex - 1, 15), fill=(255, 255, 255, 255))
    # nose shading and mouth
    d.line([(16, 18), (15, 22), (17, 22)], fill=tuple(max(0, c - 36) for c in skin) + (255,))
    d.line([(12, 25), (16, 27), (20, 25)], fill=lips + (255,))
    if beard:
        d.rectangle([5, 23, 26, 31], fill=hair + (255,))
        d.line([(11, 24), (21, 24)], fill=lips + (255,))
    save_img(name, img)

def tex_actor():
    # 4x4 swatch atlas for the toon-shaded character models: the toon band multiplies the texel colour.
    sw = [(252, 198, 152), (54, 168, 74), (36, 118, 52), (92, 62, 36), (240, 96, 48), (198, 48, 56), (138, 30, 40),
          (82, 56, 36), (104, 84, 68), (224, 156, 48), (150, 140, 126), (100, 92, 84), (232, 232, 238), (220, 100, 56),
          (255, 80, 80), (130, 190, 250)]
    img = Image.new('RGBA', (64, 64))
    d = ImageDraw.Draw(img)
    for i, c in enumerate(sw):
        x0 = (i % 4) * 16; y0 = (i // 4) * 16
        d.rectangle([x0, y0, x0 + 15, y0 + 15], fill=c + (255,))
    save_img('tex_actor', img)

if __name__ == '__main__':
    tex_grass(); tex_sand(); tex_snow(); tex_stone(); tex_ash(); tex_rock(); tex_wood()
    tex_tree(); tex_cloud(); tex_sun(); tex_moon()
    tex_face('tex_face_ash', (62, 42, 26))
    tex_face('tex_face_stevie', (156, 50, 26), lips=(196, 70, 72))
    tex_face('tex_face_steve', (226, 226, 232), beard=True, lips=(120, 110, 110), skin=(238, 182, 140))
    tex_actor()
    title_bg(); ui_bg(); icons()
    print('assets done')
