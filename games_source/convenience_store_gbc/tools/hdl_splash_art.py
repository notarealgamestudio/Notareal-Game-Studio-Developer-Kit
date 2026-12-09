"""Draws the Hindu Defense League recruitment-poster splash (160x144, 4 shades).

Shade 0 = lightest, 3 = darkest (Game Boy DMG order).
Writes hdl_splash.png (indexed, 1x) and hdl_splash_preview.png (4x, DMG green).
"""
import math
import sys
from PIL import Image

W, H = 160, 144
img = [[0] * W for _ in range(H)]


def px(x, y, c):
    if 0 <= x < W and 0 <= y < H:
        img[y][x] = c


def rect(x0, y0, x1, y1, c):
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            px(x, y, c)


def ellipse(cx, cy, rx, ry, c):
    for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
        for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
            if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0:
                px(x, y, c)


def ellipse_ring(cx, cy, rx, ry, c, t=1.0):
    for y in range(int(cy - ry) - 2, int(cy + ry) + 3):
        for x in range(int(cx - rx) - 2, int(cx + rx) + 3):
            d = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2
            if 1.0 - t * 2 / max(rx, ry) <= d <= 1.0:
                px(x, y, c)


def line(x0, y0, x1, y1, c):
    n = max(abs(x1 - x0), abs(y1 - y0), 1)
    for i in range(n + 1):
        px(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), c)


def poly(pts, c):
    ys = [p[1] for p in pts]
    for y in range(min(ys), max(ys) + 1):
        xs = []
        for i in range(len(pts)):
            (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % len(pts)]
            if (y0 <= y < y1) or (y1 <= y < y0):
                xs.append(x0 + (y - y0) * (x1 - x0) / (y1 - y0))
        xs.sort()
        for a, b in zip(xs[::2], xs[1::2]):
            for x in range(math.ceil(a), math.floor(b) + 1):
                px(x, y, c)


def outline(region_color, out_color, box):
    """Draw out_color on pixels not of region_color that touch region_color."""
    x0, y0, x1, y1 = box
    hits = []
    for y in range(y0, y1 + 1):
        for x in range(x0, x1 + 1):
            if img[y][x] != region_color:
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    xx, yy = x + dx, y + dy
                    if 0 <= xx < W and 0 <= yy < H and img[yy][xx] == region_color:
                        hits.append((x, y))
                        break
    for x, y in hits:
        img[y][x] = out_color


# ---------------------------------------------------------------- font 5x7
FONT = {
    'A': ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    'D': ["11110", "10001", "10001", "10001", "10001", "10001", "11110"],
    'E': ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    'F': ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
    'G': ["01110", "10001", "10000", "10111", "10001", "10001", "01111"],
    'H': ["10001", "10001", "10001", "11111", "10001", "10001", "10001"],
    'I': ["01110", "00100", "00100", "00100", "00100", "00100", "01110"],
    'J': ["00111", "00010", "00010", "00010", "00010", "10010", "01100"],
    'L': ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    'N': ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    'O': ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    'P': ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    'R': ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    'S': ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    'T': ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    'U': ["10001", "10001", "10001", "10001", "10001", "10001", "01110"],
    'Y': ["10001", "10001", "01010", "00100", "00100", "00100", "00100"],
    '!': ["00100", "00100", "00100", "00100", "00100", "00000", "00100"],
    '.': ["00000", "00000", "00000", "00000", "00000", "00000", "00100"],
    ' ': ["00000"] * 7,
}


def text_row(row, s, fg, bg):
    """Tile-aligned text: each char fills one 8x8 cell, centered on the row."""
    col0 = (20 - len(s)) // 2
    rect(0, row * 8, W - 1, row * 8 + 7, bg)
    for i, ch in enumerate(s):
        g = FONT[ch]
        for gy in range(7):
            for gx in range(5):
                if g[gy][gx] == '1':
                    px((col0 + i) * 8 + 1 + gx, row * 8 + gy, fg)


# ---------------------------------------------------------------- the poster
PANEL_Y0, PANEL_Y1 = 16, 103
CX, CY = 80, 48


class Shape:
    """A set of pixels; drawn as fill plus a 1px dark outline outside it."""
    def __init__(self):
        self.p = set()

    def ell(self, cx, cy, rx, ry):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0:
                    self.p.add((x, y))
        return self

    def rect(self, x0, y0, x1, y1):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                self.p.add((x, y))
        return self

    def poly(self, pts):
        ys = [q[1] for q in pts]
        for y in range(min(ys), max(ys) + 1):
            xs = []
            for i in range(len(pts)):
                (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % len(pts)]
                if (y0 <= y < y1) or (y1 <= y < y0):
                    xs.append(x0 + (y - y0) * (x1 - x0) / (y1 - y0))
            xs.sort()
            for a, b in zip(xs[::2], xs[1::2]):
                for x in range(math.ceil(a), math.floor(b) + 1):
                    self.p.add((x, y))
        return self

    def draw(self, fill, edge=3, clip_y=PANEL_Y1):
        for (x, y) in self.p:
            if y <= clip_y:
                px(x, y, fill)
        if edge is None:
            return
        for (x, y) in self.p:
            for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                q = (x + dx, y + dy)
                if q not in self.p and q[1] <= clip_y:
                    px(q[0], q[1], edge)


# sunburst behind everything (saffron rays)
for y in range(PANEL_Y0, PANEL_Y1 + 1):
    for x in range(W):
        a = math.atan2(y - CY, x - CX)
        img[y][x] = 5 if int((a + math.pi) / (2 * math.pi) * 20) % 2 else 4

# halo
Shape().ell(CX, CY, 30, 30).draw(0)

# long matted locks behind the shoulders
Shape().poly([(64, 44), (74, 40), (72, 82), (60, 84)]).draw(3)
Shape().poly([(86, 40), (96, 44), (100, 84), (88, 82)]).draw(3)

# torso, bare chest
Shape().poly([(80, 62), (106, 70), (112, 104), (48, 104), (54, 70)]).draw(1)
# chest shading
line(80, 78, 80, 92, 2)
line(70, 80, 76, 84, 2)
line(84, 84, 90, 80, 2)

# raised blessing hand (abhaya mudra), viewer left
arm = Shape().rect(44, 76, 52, 104).ell(48, 70, 6, 8)
for fx in (43, 46, 49, 52):
    arm.rect(fx, 58, fx + 1, 66)
arm.rect(53, 68, 55, 72)                      # thumb
arm.draw(1)
line(45, 72, 51, 72, 2)                        # palm crease
for gx in (45, 48, 51):
    line(gx, 59, gx, 65, 3)                    # gaps between fingers
ellipse(48, 69, 1, 1, 2)

# trishul (trident), viewer right
Shape().rect(118, 26, 119, 104).draw(3, None)
tri = Shape().rect(111, 33, 126, 35)
tri.poly([(111, 34), (113, 34), (113, 22), (112, 19), (111, 22)])
tri.poly([(124, 34), (126, 34), (126, 22), (125, 19), (124, 22)])
tri.poly([(117, 34), (120, 34), (120, 21), (118, 15), (117, 21)])
tri.draw(3, None)
Shape().poly([(113, 38), (124, 38), (119, 43)]).poly([(119, 43), (124, 48), (113, 48)]).draw(0)
# arm reaching to the shaft
Shape().poly([(100, 72), (108, 74), (116, 86), (116, 92), (104, 92)]).ell(118, 88, 5, 4).draw(1)
line(117, 85, 117, 91, 2); line(119, 85, 119, 91, 2)

# neck
Shape().rect(76, 56, 84, 68).draw(1)
# hair crown and bun (jata)
Shape().ell(80, 29, 10, 12).ell(80, 42, 13, 8).draw(3)
for x in (76, 80, 84):
    line(x, 20, x, 36, 2)
# crescent moon in the hair
moon = Shape().ell(75, 27, 4, 4)
moon.p -= Shape().ell(77, 26, 3, 3).p
moon.draw(0, None)
# face
Shape().ell(80, 50, 9, 11).draw(1)
# hairline over the forehead
rect(72, 39, 88, 41, 3); rect(70, 42, 72, 47, 3); rect(88, 42, 90, 47, 3)
# tripundra (three ash lines) and the third eye
line(74, 44, 86, 44, 0)
line(75, 46, 85, 46, 0)
px(80, 47, 3); px(80, 48, 3); px(79, 48, 3); px(81, 48, 3); px(80, 49, 3)
# brows and calm, half-closed eyes
line(73, 50, 77, 50, 2); line(83, 50, 87, 50, 2)
line(74, 52, 77, 53, 3); line(83, 53, 86, 52, 3)
# nose and serene smile
px(80, 54, 2); px(80, 55, 2); px(79, 56, 2)
line(78, 59, 82, 59, 3); px(77, 58, 2); px(83, 58, 2)
# earrings
Shape().ell(70, 55, 1, 2).draw(0)
Shape().ell(90, 55, 1, 2).draw(0)

# the snake (Vasuki) draped round the neck, hood raised by the right shoulder
snake = Shape()
for t in range(0, 61):
    u = t / 60
    x = 62 + 34 * u
    y = 70 - 5 * math.sin(u * math.pi)
    snake.ell(x, y, 1.6, 1.6)
snake.ell(99, 63, 4, 6)
snake.draw(6)
px(98, 62, 0); px(100, 62, 0)
for t in range(64, 98, 4):
    px(t, round(70 - 5 * math.sin((t - 62) / 34 * math.pi)), 1)   # scale pattern

# rudraksha bead necklace
for t in range(0, 13):
    u = t / 12
    rect(round(65 + 29 * u), round(78 + 10 * math.sin(u * math.pi)), round(65 + 29 * u) + 1,
         round(78 + 10 * math.sin(u * math.pi)) + 1, 3)

# ---------------------------------------------------------------- text bands
text_row(0, "THE HDL NEEDS YOU!", 0, 3)
# bunting border: saffron pennants
rect(0, 8, W - 1, 15, 3)
for bx in range(0, W, 8):
    poly([(bx, 8), (bx + 8, 8), (bx + 4, 14)], 4)
rect(0, 8, W - 1, 8, 5)
# bottom: the call to action
text_row(13, "JOIN THE", 0, 3)
text_row(14, "HINDU DEFENSE LEAGUE", 7, 3)
text_row(15, "TODAY!", 0, 3)
rect(0, 128, W - 1, 135, 3)
text_row(17, "PRESS START", 7, 3)

# ---------------------------------------------------------------- output
# drawing used colour ids 0-7 (4-7 = saffron rays, snake green, saffron text); the DMG image folds them to 4 shades
IDS = len(sys.argv) > 3 and sys.argv[3] == "ids"
if not IDS:
    fold = {4: 1, 5: 2, 6: 2, 7: 1}
    img = [[fold.get(c, c) for c in row] for row in img]
out = Image.new("P", (W, H))
out.putpalette([255, 255, 255, 170, 170, 170, 85, 85, 85, 0, 0, 0] + [0] * 756)
out.putdata([c for row in img for c in row])
out.save(sys.argv[1] if len(sys.argv) > 1 else "hdl_splash.png")

green = [(224, 248, 208), (136, 192, 112), (52, 104, 86), (8, 24, 32)]
prev = Image.new("RGB", (W, H))
prev.putdata([green[min(c, 3)] for row in img for c in row])
prev = prev.resize((W * 4, H * 4), Image.NEAREST)
prev.save(sys.argv[2] if len(sys.argv) > 2 else "hdl_splash_preview.png")

# unique tile count (what the Game Boy has to store)
tiles = set()
for ty in range(18):
    for tx in range(20):
        tiles.add(tuple(img[ty * 8 + y][tx * 8 + x] for y in range(8) for x in range(8)))
print("unique tiles:", len(tiles))
