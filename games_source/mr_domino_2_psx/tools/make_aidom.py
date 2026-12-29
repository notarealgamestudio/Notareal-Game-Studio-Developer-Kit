#!/usr/bin/env python3
"""AIDOM - the chrome domino made by AI: Mr. Domino 2's sixth character (bonus unlock).

He is built from scratch here (no disc or rip needed), like the stage art in tools/gen_stage_art.py:
  build_assets_local/aidom.bin      his mesh (model.bin format: 1 object, 92 vertices, 134 prims)
  build_assets_local/aidom_tex.bin  his own 256 x 224 4bpp sheet (128 x 224 VRAM pixels)
  build_assets_local/anim_6.bin     his 6 animation clips: stand, run, cheer, jump, stumble, result pose
  python3 tools/make_aidom.py [--preview DIR]   also writes preview PNGs of the sheet and the model.

The mesh keeps the original characters' layout (upright domino tile, Y up, feet at y = 0, front toward +z,
back face at z = -14 where draw_back_pips() draws the 3D number) so src/main.c draws him with the same
code.  The chrome look is his own: a beveled mirror-chrome plate, a black visor with cyan LED eyes, a
speaker-grille smile, an "AI" chip on his forehead, a cyan glowing divider, LED pips, an antenna with a
glowing orb (his own flare) and jointed robot arms and legs.  All texture regions except the back tile
live in u < 128; the back tile (u 128..191) is his own brushed-chrome back plate and the engine skips its
char_back_clean remap for him (the other heroes' backs are plain white with the engine drawing the pips)."""
import math
import os
import struct
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "build_assets_local")

# the chrome CLUT (16 colours), uploaded at VRAM (768, 480) in src/main.c (AIDOM_CLUT)
CHROME = [
    (0, 0, 0), (22, 26, 36), (42, 50, 68), (64, 76, 102), (88, 104, 136), (114, 134, 170), (142, 164, 200), (172, 194, 228),
    (204, 222, 248), (250, 252, 255), (10, 12, 18), (90, 220, 255), (30, 130, 210), (255, 196, 64), (236, 244, 252), (255, 255, 255),
]
# palette indices with names
INK, GLOW, DEEP, AMBER = 10, 11, 12, 13

SW, SH = 256, 224
# sheet regions (texel coordinates, v down).  u >= 128 is the back tile (remapped to the plain texel at 160, 2).
FRONT_UV = (4, 4, 91, 118)             # the big front artwork: x -53..53, y 176..38 of the model
TILES = {"side": (96, 0), "limb": (96, 32), "dark": (96, 64), "foot": (96, 96),
         "bulb": (96, 128), "hand": (96, 160), "frame": (96, 192)}
BACK_RECT = (128, 0, 191, 63)


def clamp(v, a, b):
    return a if v < a else (b if v > b else v)


class Sheet:
    def __init__(self):
        self.px = [[0] * SW for _ in range(SH)]

    def put(self, x, y, i):
        x = int(math.floor(x + 0.5)); y = int(math.floor(y + 0.5))
        if 0 <= x < SW and 0 <= y < SH:
            self.px[y][x] = i

    def get(self, x, y):
        if 0 <= x < SW and 0 <= y < SH:
            return self.px[y][x]
        return 0

    def rect(self, x0, y0, x1, y1, i):
        for y in range(int(y0), int(y1) + 1):
            for x in range(int(x0), int(x1) + 1):
                self.put(x, y, i)

    def disc(self, cx, cy, rx, ry, i):
        for y in range(int(math.floor(cy - ry)), int(math.ceil(cy + ry)) + 1):
            for x in range(int(math.floor(cx - rx)), int(math.ceil(cx + rx)) + 1):
                if ((x - cx) / max(rx, 0.01)) ** 2 + ((y - cy) / max(ry, 0.01)) ** 2 <= 1.0:
                    self.put(x, y, i)

    def to_4bpp(self):
        out = bytearray()
        for y in range(SH):
            row = self.px[y]
            for x in range(0, SW, 2):
                out.append((row[x] & 15) | ((row[x + 1] & 15) << 4))   # PSX 4bpp: even texel in the low nibble
        return bytes(out)

    def to_rgb(self, pal=CHROME):
        return [[pal[self.px[y][x]] for x in range(SW)] for y in range(SH)]


# ---------------------------------------------------------------- chrome tiles (32 x 32 each, u 96..127)
def paint_tiles(sh):
    def tile(name, fn):
        tx, ty = TILES[name]
        for y in range(32):
            for x in range(32):
                sh.put(tx + x, ty + y, fn(x, y))

    def brushed(x, y):
        """brushed mirror chrome: bright sky on top, a dark horizon, ground reflection below, a diagonal sheen"""
        b = y / 31.0 + 0.10 * (abs(x - 15.5) / 15.5) ** 2
        for lim, idx in ((0.10, 4), (0.18, 6), (0.26, 8), (0.34, 9), (0.40, 7), (0.46, 2), (0.52, 3), (0.60, 5),
                         (0.70, 7), (0.80, 8), (0.88, 9), (0.94, 7)):
            if b < lim:
                return idx
        return 6

    def with_streak(x, y, base):
        s = (x * 0.6 + y) % 23
        if base <= 8 and 5 <= s <= 7:
            return min(9, base + (3 if s == 6 else 2))
        return base

    tile("side", lambda x, y: with_streak(x, y, brushed(x, y)))

    def limb(x, y):
        d = abs(x - 15.5) / 15.5
        idx = 9 - int(d * d * 6.5)
        if y < 2 or y > 29:
            idx = max(1, idx - 3)
        if 19 <= y <= 21:
            idx = 2 if d < 0.7 else 3              # a ring joint line
        return clamp(idx, 2, 9)

    tile("limb", limb)

    def dark(x, y):
        idx = 2 + (1 if y < 10 else 0)
        if x in (2, 29) or y in (2, 29):
            idx = 1
        if (x, y) in ((4, 4), (27, 4), (4, 27), (27, 27)):
            idx = 6
        return idx

    tile("dark", dark)

    def foot(x, y):
        if y < 12:                                  # sole with tread notches
            return INK if (x % 6 in (0, 1)) and 3 <= y <= 11 else 1
        if y == 12:
            return GLOW if 3 <= x <= 28 else DEEP    # a cyan strip along the sole
        return with_streak(x, y, brushed(x, y - 8)) if y > 13 else 7

    tile("foot", foot)

    def bulb(x, y):
        r = math.hypot(x - 15.5, y - 15.5)
        if r < 3.2:
            return 15
        if r < 5.6:
            return GLOW
        if r < 8.6:
            return DEEP
        if r < 11.5:
            return 5
        if r < 14.0:
            return 2
        return 1

    tile("bulb", bulb)

    def hand(x, y):
        idx = with_streak(x, y, brushed(x, y))
        if 14 <= y <= 16:
            idx = GLOW if y == 15 else DEEP
        if y > 16 and x in (10, 21):
            idx = INK                              # the claw split
        return idx

    tile("hand", hand)

    def frame(x, y):
        b = (x + y * 0.7) % 26
        idx = 2 if b < 8 else (3 if b < 14 else (4 if b < 19 else 5))
        if 14 <= y <= 17:
            idx = GLOW if y == 15 else (DEEP if y == 14 or y == 16 else 3)
        return idx

    tile("frame", frame)


# ---------------------------------------------------------------- the front plate artwork (u 4..91, v 4..118)
# local plate coordinates: x -53..53 (left..right), y 176..38 (top..bottom)
FX0, FY0, FX1, FY1 = FRONT_UV


def fx(x):
    return FX0 + (x + 53.0) * (FX1 - FX0) / 106.0


def fy(y):
    return FY0 + (176.0 - y) * (FY1 - FY0) / 138.0


def paint_front(sh):
    # 1. mirror-chrome plate: sky on top, a dark horizon band, ground reflection below, two diagonal sheen strokes
    for py in range(FY0, FY1 + 1):
        for px in range(FX0, FX1 + 1):
            lx = (px - FX0) / (FX1 - FX0) * 106.0 - 53.0
            ly = 176.0 - (py - FY0) / (FY1 - FY0) * 138.0
            u = lx / 53.0
            b = (ly - 38.0) / 138.0 + 0.09 * (u * u * 2.0 - 0.5)
            for lim, idx in ((0.10, 3), (0.17, 5), (0.24, 7), (0.31, 8), (0.37, 9), (0.42, 3), (0.47, 2), (0.52, 3),
                             (0.60, 5), (0.70, 7), (0.80, 8), (0.87, 9), (0.93, 7)):
                if b < lim:
                    idx = idx
                    break
            else:
                idx = 6
            s = (lx * 0.55 + (ly - 38.0)) % 52.0
            if (5.0 <= s <= 8.0 or 11.0 <= s <= 12.5) and idx <= 8:
                idx = min(9, idx + (3 if 6.0 <= s <= 7.0 else 2))
            if abs(lx) > 48.0:
                idx = max(2, idx - 2)
            sh.put(px, py, idx)
    # 2. beveled rim: bright top-left, dark bottom-right, then a thin dark seam
    for px in range(FX0, FX1 + 1):
        sh.put(px, FY0, 9); sh.put(px, FY0 + 1, 8); sh.put(px, FY1, 2); sh.put(px, FY1 - 1, 4)
        sh.put(px, FY0 + 3, INK); sh.put(px, FY1 - 3, INK)
    for py in range(FY0, FY1 + 1):
        sh.put(FX0, py, 9); sh.put(FX0 + 1, py, 8); sh.put(FX1, py, 2); sh.put(FX1 - 1, py, 4)
        sh.put(FX0 + 3, py, INK); sh.put(FX1 - 3, py, INK)
    for a in (0, 1):                                # round the rim corners a little
        for b in (0, 1):
            sh.put(FX0 + 2 + a, FY0 + 2 + b if b == 0 else FY0 + 2, 5)
    # 3. black visor with two glowing cyan LED eyes (rounded rect x -42..42, y 128..160)
    vx0, vx1 = int(round(fx(-42))), int(round(fx(42)))
    vy0, vy1 = int(round(fy(160))), int(round(fy(128)))
    sh.rect(vx0 - 1, vy0 - 1, vx1 + 1, vy1 + 1, 5)          # steel bezel
    sh.rect(vx0 - 1, vy1 + 1, vx1 + 1, vy1 + 1, 2)
    sh.rect(vx0, vy0 - 1, vx1, vy0 - 1, 9)
    sh.rect(vx0, vy0, vx1, vy1, INK)
    for cx, cy in ((vx0, vy0), (vx1, vy0), (vx0, vy1), (vx1, vy1)):
        sh.put(cx, cy, 5)
    gl = (vy0 + 3)                                          # glass reflection strokes
    for x in range(vx0 + 4, vx1 - 3):
        if (x - vx0) % 17 < 3:
            sh.put(x, gl, 3)
        elif (x - vx0) % 17 in (6, 7) and x < vx0 + 30:
            sh.put(x, gl, 2)
    for sgn in (-1, 1):
        ex, ey = fx(sgn * 20.0), fy(144.0)
        sh.rect(ex - 3, ey - 4, ex + 3, ey + 3, DEEP)       # LED socket
        sh.rect(ex - 3, ey - 4, ex + 3, ey - 4, GLOW)
        sh.rect(ex - 3, ey - 3, ex + 3, ey + 2, GLOW)
        sh.rect(ex - 2, ey - 2, ex + 2, ey + 2, 15)         # hot core
        sh.rect(ex - 2, ey - 2, ex, ey - 1, 15)
        sh.put(ex - 3, ey + 3, DEEP); sh.put(ex + 3, ey + 3, DEEP)
        sh.put(int(ex) + 2, int(ey) + 2, GLOW)
        sh.put(int(ex) - 2, int(ey) - 3, 15)
        # brow slot above each eye: a robot's determined look
        sh.rect(ex - 4, ey - 7, ex + 4, ey - 7, 4)
    # 4. speaker-grille smile: five dark slots whose tops make a smile arc (x -20..20, bottom y 100)
    for lx, h in ((-20, 8), (-10, 13), (0, 18), (10, 13), (20, 8)):
        x0, x1 = int(round(fx(lx - 2.2))), int(round(fx(lx + 2.2)))
        y0, y1 = int(round(fy(100 + h))), int(round(fy(100)))
        sh.rect(x0, y0, x1, y1, 5)
        sh.rect(x0 + 1, y0 + 1, x1 - 1, y1, INK)
        sh.rect(x0 + 1, y1, x1 - 1, y1, 3)
        sh.rect(x0 + 1, y0 + 1, x1 - 1, y0 + 1, 2)
    # 5. the AI chip on his forehead (x -14..14, y 162..175)
    cx0, cx1 = int(round(fx(-13))), int(round(fx(13)))
    cy0, cy1 = int(round(fy(175))), int(round(fy(162)))
    sh.rect(cx0 - 2, cy0 + 2, cx0 - 1, cy0 + 2, AMBER)      # chip pins left and right
    sh.rect(cx0 - 2, cy1 - 2, cx0 - 1, cy1 - 2, AMBER)
    sh.rect(cx1 + 1, cy0 + 2, cx1 + 2, cy0 + 2, AMBER)
    sh.rect(cx1 + 1, cy1 - 2, cx1 + 2, cy1 - 2, AMBER)
    sh.rect(cx0, cy0, cx1, cy1, 3)
    sh.rect(cx0 + 1, cy0 + 1, cx1 - 1, cy1 - 1, 1)
    # "AI" in a 3x5 pixel font, doubled: 6x10 and 2x10 at half scale (3x5) so it fits the 7 px tall chip
    A = ["01110", "10001", "10001", "11111", "10001", "10001", "10001"]
    I = ["111", "010", "010", "010", "010", "010", "111"]
    tx = (cx0 + cx1) // 2 - 5
    ty = cy0 + max(0, (cy1 - cy0 - 7) // 2)
    for row in range(7):
        for col in range(5):
            if A[row][col] == "1":
                sh.put(tx + col, ty + row, GLOW)
                if col == 3 and row == 3:
                    sh.put(tx + col, ty + row, 15)
    for row in range(7):
        for col in range(3):
            if I[row][col] == "1":
                sh.put(tx + 7 + col, ty + row, GLOW)
    # 6. the glowing divider strip and its chrome hinge (y 82..87, hinge at 0, 84.5)
    dx0, dx1 = int(round(fx(-46))), int(round(fx(46)))
    dy_line = int(round(fy(84.5)))
    sh.rect(dx0, dy_line - 3, dx1, dy_line - 3, 3)
    sh.rect(dx0, dy_line - 2, dx1, dy_line - 2, DEEP)
    sh.rect(dx0, dy_line - 1, dx1, dy_line - 1, GLOW)
    sh.rect(dx0, dy_line, dx1, dy_line, 15)
    sh.rect(dx0, dy_line + 1, dx1, dy_line + 1, GLOW)
    sh.rect(dx0, dy_line + 2, dx1, dy_line + 2, DEEP)
    sh.rect(dx0, dy_line + 3, dx1, dy_line + 3, 2)
    hx, hy, hr = fx(0), fy(84.5), 6.2
    sh.disc(hx, hy, hr + 1.4, hr + 1.4, 2)
    sh.disc(hx, hy, hr, hr, 4)
    sh.disc(hx - 1.5, hy - 1.5, hr - 3.2, hr - 3.2, 8)
    sh.disc(hx + 1.0, hy + 1.0, hr - 3.6, hr - 3.6, 3)
    sh.disc(hx, hy, 2.2, 2.2, INK)
    sh.disc(hx, hy, 1.2, 1.2, 15)
    # 7. five LED pips in the lower half: chrome-rimmed lenses with a cyan glint (domino 5)
    for lx, ly in ((-27, 67), (27, 67), (-27, 50), (27, 50), (0, 58.5)):
        cx, cy = fx(lx), fy(ly)
        r = 6.6
        sh.disc(cx, cy, r + 1.2, r + 1.2, 2)
        sh.disc(cx, cy, r + 0.4, r + 0.4, 4)
        for ang in range(-160, -40, 12):                    # bright rim arc, upper left
            a = math.radians(ang)
            sh.put(int(round(cx + (r + 0.2) * math.cos(a))), int(round(cy + (r + 0.2) * math.sin(a))), 9)
        sh.disc(cx, cy, r - 1.4, r - 1.4, INK)
        sh.disc(cx + 0.6, cy + 0.6, r - 3.4, r - 3.4, 2)
        sh.disc(cx + 1.0, cy + 1.0, r - 4.6, r - 4.6, DEEP)
        sh.disc(cx - 2.0, cy - 2.0, 1.6, 1.6, GLOW)
        sh.put(int(round(cx - 2.4)), int(round(cy - 2.4)), 15)
    # 8. cyan circuit traces down both cheeks into the divider and on to the pips
    def polyline(pts, idx, w=1):
        for (ax, ay), (bx, by) in zip(pts, pts[1:]):
            n = int(max(abs(bx - ax), abs(by - ay)) * 2) + 1
            for k in range(n + 1):
                t = k / float(n)
                x = int(round(ax + (bx - ax) * t)); y = int(round(ay + (by - ay) * t))
                sh.rect(x, y, x + w - 1, y + w - 1, idx)
    for sgn in (-1, 1):
        polyline([(fx(sgn * 46), fy(126)), (fx(sgn * 46), fy(94)), (fx(sgn * 42), fy(89))], DEEP)
        polyline([(fx(sgn * 46), fy(126)), (fx(sgn * 46), fy(94)), (fx(sgn * 42), fy(89))], GLOW, 1)
        sh.put(int(round(fx(sgn * 46))), int(round(fy(126))), 15)
        sh.put(int(round(fx(sgn * 46))), int(round(fy(94))), AMBER)
        polyline([(fx(sgn * 44), fy(80)), (fx(sgn * 44), fy(74)), (fx(sgn * 38), fy(72))], DEEP)
        sh.put(int(round(fx(sgn * 38))), int(round(fy(72))), AMBER)
    # 9. rivets at the four corners of the plate
    for lx, ly in ((-46, 167), (46, 167), (-46, 44), (46, 44)):
        cx, cy = int(round(fx(lx))), int(round(fy(ly)))
        sh.rect(cx - 1, cy - 1, cx + 1, cy + 1, 1)
        sh.put(cx, cy, 6); sh.put(cx - 1, cy - 1, 9); sh.put(cx + 1, cy + 1, 2)


def paint_back(sh):
    """the back tile (u 128..191, v 0..63): AIDOM's own brushed mirror-chrome back plate.  The original heroes' backs
    are remapped to plain white by the engine (char_back_clean) because their pip tiles are baked into the sheet;
    the engine skips that remap for AIDOM, so this tile is what the camera sees from behind (SELECT NUMBER and the
    run) with draw_back_pips() drawing his number pips and divider bar on top of it.  The top and bottom stay
    bright (indices 6..9) so the grey pips and the black bar read against the chrome."""
    x0, y0, x1, y1 = BACK_RECT
    for y in range(0, 64):
        for x in range(128, 256):
            sh.put(x, y, 7)                          # the unused rest of the back strip (u 192..255) stays plain
    for py in range(y0, y1 + 1):
        for px in range(x0, x1 + 1):
            x = px - x0; y = py - y0                 # 0..63, top (the slab's top edge) to bottom
            b = y / 63.0 + 0.06 * (abs(x - 31.5) / 31.5) ** 2
            # bright sky (rows 0..17: the top pips), a dark horizon band (rows ~21..27, behind the divider bar the
            # engine draws at rows 24..25), bright ground reflection (rows 30..63: the bottom pips)
            for lim, idx in ((0.08, 6), (0.15, 7), (0.23, 8), (0.29, 9), (0.33, 8), (0.36, 4), (0.42, 3),
                             (0.47, 5), (0.55, 7), (0.68, 9), (0.82, 8), (0.92, 9)):
                if b < lim:
                    break
            else:
                idx = 7
            s = (x * 0.55 + y) % 40.0                # two diagonal sheen strokes, as on the front plate
            if (4.0 <= s <= 7.0 or 9.0 <= s <= 10.5) and idx <= 8:
                idx = min(9, idx + (2 if 5.0 <= s <= 6.0 else 1))
            sh.put(px, py, idx)
    # beveled rim (bright top-left, dark bottom-right) and four corner rivets, like the front plate
    for px in range(x0, x1 + 1):
        sh.put(px, y0, 9); sh.put(px, y0 + 1, 8); sh.put(px, y1, 2); sh.put(px, y1 - 1, 4)
    for py in range(y0, y1 + 1):
        sh.put(x0, py, 9); sh.put(x0 + 1, py, 8); sh.put(x1, py, 2); sh.put(x1 - 1, py, 4)
    for cx, cy in ((x0 + 4, y0 + 4), (x1 - 4, y0 + 4), (x0 + 4, y1 - 4), (x1 - 4, y1 - 4)):
        sh.rect(cx - 1, cy - 1, cx + 1, cy + 1, 1)
        sh.put(cx, cy, 6); sh.put(cx - 1, cy - 1, 9); sh.put(cx + 1, cy + 1, 2)


def build_sheet():
    sh = Sheet()
    paint_back(sh)
    paint_tiles(sh)
    paint_front(sh)
    return sh


# ---------------------------------------------------------------- mesh
class Mesh:
    def __init__(self):
        self.v = []
        self.bone = []
        self.p = []            # (quad, tex, [i0, i1, i2, i3], [u0, v0, ... 8])

    def vert(self, x, y, z, bone):
        self.v.append((int(round(x)), int(round(y)), int(round(z))))
        self.bone.append(bone)
        return len(self.v) - 1

    def quad(self, a, b, c, d, uva, uvb, uvc, uvd):
        # a quad goes out as two textured triangles (a,b,c) and (a,c,d): the original heroes' meshes are all
        # triangles too, and the PSX quad primitive (POLY_FT4) mis-maps half of a big textured face
        self.tri(a, b, c, uva, uvb, uvc)
        self.tri(a, c, d, uva, uvc, uvd)

    def tri(self, a, b, c, uva, uvb, uvc):
        self.p.append((0, 1, [a, b, c, c], list(uva) + list(uvb) + list(uvc) + [0, 0]))


def tile_uv(tname, corner):
    tx, ty = TILES[tname]
    return {"bl": (tx, ty + 31), "br": (tx + 31, ty + 31), "tr": (tx + 31, ty), "tl": (tx, ty)}[corner]


def box(m, x0, x1, y0, y1, z0, z1, tiles, bone, front_uv=None):
    """an axis-aligned box; tiles: name or {face: tile name}; faces front, back, left, right, top, bottom"""
    if isinstance(tiles, str):
        tiles = {f: tiles for f in ("front", "back", "left", "right", "top", "bottom")}
    i = {}
    for name, (x, y, z) in {"l0": (x0, y0, z0), "r0": (x1, y0, z0), "l1": (x0, y1, z0), "r1": (x1, y1, z0),
                            "l0f": (x0, y0, z1), "r0f": (x1, y0, z1), "l1f": (x0, y1, z1), "r1f": (x1, y1, z1)}.items():
        i[name] = m.vert(x, y, z, bone)

    def face(tname, corners, uv4=None):
        a, b, c, d = corners
        if tname is None:                          # hidden face (the plate's back sits on the slab)
            return
        if uv4 is not None:
            m.quad(a, b, c, d, uv4[0], uv4[1], uv4[2], uv4[3])
        elif isinstance(tname, tuple) and tname[0] == "rect":
            _, x0, y0, x1, y1 = tname
            m.quad(a, b, c, d, (x0, y1), (x1, y1), (x1, y0), (x0, y0))
        else:
            m.quad(a, b, c, d, tile_uv(tname, "bl"), tile_uv(tname, "br"), tile_uv(tname, "tr"), tile_uv(tname, "tl"))

    face(tiles["front"], [i["l0f"], i["r0f"], i["r1f"], i["l1f"]], front_uv)
    face(tiles["back"], [i["r0"], i["l0"], i["l1"], i["r1"]])
    face(tiles["left"], [i["l0"], i["l0f"], i["l1f"], i["l1"]])
    face(tiles["right"], [i["r0f"], i["r0"], i["r1"], i["r1f"]])
    face(tiles["top"], [i["l1f"], i["r1f"], i["r1"], i["l1"]])
    face(tiles["bottom"], [i["l0"], i["r0"], i["r0f"], i["l0f"]])


# bones: 0 body (slab, front plate, antenna), 1 bulb, 2 left arm, 3 right arm, 4 left leg, 5 right leg
BODY, BULB, ARML, ARMR, LEGL, LEGR = range(6)
PIVOT = {BODY: (0, 30, 0), BULB: (0, 182, 0), ARML: (-66, 110, 0), ARMR: (66, 110, 0), LEGL: (-33, 32, 0), LEGR: (33, 32, 0)}


def build_mesh():
    m = Mesh()
    # the main chrome slab: back at z = -14 (draw_back_pips draws on z = -15, as for the original heroes)
    box(m, -60, 60, 30, 182, -14, 9, {"front": "frame", "back": ("rect",) + BACK_RECT, "left": "side", "right": "side",
                                      "top": "side", "bottom": "side"}, BODY)
    # the raised front plate with his face, chip, divider and pips.  The u corners run FX1 -> FX0 across the
    # face: the PSX camera sees the plate from the front (against the model's +z), so this is what makes the
    # sheet read the right way round on screen (the "AI" chip and the cheek traces; the preview renderer
    # mirrors x for the same reason)
    box(m, -53, 53, 38, 176, 9, 14, {"front": "side", "back": None, "left": "dark", "right": "dark",
                                     "top": "dark", "bottom": "dark"}, BODY,
        front_uv=[(FX1, FY1), (FX0, FY1), (FX0, FY0), (FX1, FY0)])
    # the antenna: a tapered 3-sided mast up from the top of the tile (his own flare)
    ang = [math.radians(a) for a in (90, 210, 330)]
    base = [m.vert(math.cos(a) * 4.5, 182, math.sin(a) * 4.5, BODY) for a in ang]
    top = [m.vert(math.cos(a) * 2.5, 204, math.sin(a) * 2.5, BODY) for a in ang]
    for k in range(3):
        k2 = (k + 1) % 3
        m.quad(base[k], base[k2], top[k2], top[k], tile_uv("dark", "bl"), tile_uv("dark", "br"), tile_uv("dark", "tr"), tile_uv("dark", "tl"))
    m.tri(base[2], base[1], base[0], (104, 80), (108, 80), (106, 84))
    m.tri(top[0], top[1], top[2], (106, 88), (108, 88), (104, 88))
    # the glowing orb on the antenna (octahedron, textured with the bulb tile)
    bc = (0, 214, 0); br = 7.5
    o_top = m.vert(0, bc[1] + br, 0, BULB); o_bot = m.vert(0, bc[1] - br, 0, BULB)
    o_xp = m.vert(br, bc[1], 0, BULB); o_xm = m.vert(-br, bc[1], 0, BULB)
    o_zp = m.vert(0, bc[1], br, BULB); o_zm = m.vert(0, bc[1], -br, BULB)

    def buv(idx):
        x, y, z = m.v[idx]
        return (int(round(15.5 + 6.5 * x / br)), int(round(15.5 - 6.5 * (y - bc[1]) / br)))
    for a, b, c in ((o_top, o_zp, o_xp), (o_top, o_xm, o_zp), (o_top, o_zm, o_xm), (o_top, o_xp, o_zm),
                    (o_bot, o_xp, o_zp), (o_bot, o_zp, o_xm), (o_bot, o_xm, o_zm), (o_bot, o_zm, o_xp)):
        m.tri(a, b, c, buv(a), buv(b), buv(c))
    # robot arms: upper arm + hand (chrome, cyan groove, claw split)
    for sgn, arm, leg in ((-1, ARML, LEGL), (1, ARMR, LEGR)):
        box(m, sgn * 72, sgn * 60, 94, 122, -7, 7, "limb", arm)
        box(m, sgn * 76, sgn * 62, 72, 96, -8, 8, "hand", arm)
        box(m, sgn * 44, sgn * 22, 14, 34, -8, 8, "limb", leg)
        box(m, sgn * 46, sgn * 20, 0, 14, -14, 14, {"front": "foot", "back": "foot", "left": "limb", "right": "limb",
                                                     "top": "limb", "bottom": "dark"}, leg)
    # The slab's front face (the "frame" tile, the first two prims) is never seen face-on: the raised plate covers
    # it from the front and the white back covers it from behind.  Emit it LAST: in one ordering-table bucket the
    # engine draws the first prim on top, and at close camera range (SELECT NUMBER) the frame face shares a bucket
    # with the back face and showed through as a brown wedge.  Moved to the end, it loses every tie.
    m.p = m.p[2:] + m.p[:2]
    return m


# ---------------------------------------------------------------- animation rig
def rot_x(p, piv, deg):
    a = math.radians(deg); c, s = math.cos(a), math.sin(a)
    y, z = p[1] - piv[1], p[2] - piv[2]
    return (p[0], piv[1] + y * c - z * s, piv[2] + y * s + z * c)


def rot_z(p, piv, deg):
    a = math.radians(deg); c, s = math.cos(a), math.sin(a)
    x, y = p[0] - piv[0], p[1] - piv[1]
    return (piv[0] + x * c - y * s, piv[1] + x * s + y * c, p[2])


def pose(m, clip, f, nf):
    """one frame of a clip: (dx, dy, dz) per vertex.  Clips: 0 stand, 1 run, 2 cheer, 3 jump, 4 stumble, 5 result."""
    t = f / float(max(nf, 1))
    ph = 2.0 * math.pi * f / nf if clip == 1 else 0.0
    dy_body = 0.0; lean_fwd = 0.0; lean_side = 0.0; twist = 0.0
    arm_x = [0.0, 0.0]; arm_z = [0.0, 0.0]; leg_x = [0.0, 0.0]; leg_z = [0.0, 0.0]; bulb_x = 0.0; bulb_z = 0.0
    if clip == 0:                                    # stand: slow breathing bob and a little antenna sway
        bob = (0, 1, 2, 2, 1, 0, 0)[f % 7]
        dy_body = bob
        lean_side = (-1.2, -0.6, 0.3, 1.1, 0.6, 0.0, -0.6)[f % 7]
        sway = (-4, -2, 2, 4, 2, -1, -3)[f % 7]
        arm_x = [sway, -sway]; arm_z = [-2.0, 2.0]
        bulb_x = (2, 1, 0, -1, -2, -1, 0)[f % 7]; bulb_z = sway * 0.5
    elif clip == 1:                                  # run: 8-frame cycle, legs and arms opposite, twice-fast bob
        s = math.sin(ph); c = math.cos(ph)
        leg_x = [-30.0 * s, 30.0 * s]
        arm_x = [34.0 * s - 16.0, -34.0 * s - 16.0]
        arm_z = [-4.0, 4.0]
        dy_body = 3.0 * abs(c) - 1.0
        lean_fwd = 7.0
        lean_side = 2.6 * s
        twist = 4.0 * s
        bulb_x = -12.0 * s; bulb_z = -4.0 * s
    elif clip == 2:                                  # cheer: arms up, a hop
        hop = (0, 16, 22, 9)[f % 4]
        dy_body = hop
        arm_x = [-118.0, -118.0]; arm_z = [-22.0, 22.0]
        leg_x = [-8.0, 8.0]
        bulb_x = (6, 10, 8, 4)[f % 4]; bulb_z = (-4, 0, 4, 0)[f % 4]
    elif clip == 3:                                  # jump
        hop = 55.0 * math.sin(math.pi * t)
        dy_body = hop
        up = math.sin(math.pi * t)
        arm_x = [-95.0 * up, -95.0 * up]; arm_z = [-12.0, 12.0]
        leg_x = [28.0 * up, 28.0 * up]
        lean_fwd = -8.0 * up
        bulb_x = 14.0 * up
    elif clip == 4:                                  # stumble: reels back and recovers, arms flailing
        reel = (0, -12, -24, -30, -26, -16, -6, 0)[f % 8]
        lean_fwd = reel
        dy_body = (0, 1, 2, 2, 2, 1, 0, 0)[f % 8]
        ai = min(f, 5)
        arm_x = [(-40, -70, -95, -70, -40, -15)[ai], (-55, -90, -110, -80, -45, -20)[ai]]
        leg_x = [(-20) * reel / -30.0, 10.0 * reel / -30.0]
        bulb_x = reel * 0.8
    elif clip == 5:                                  # result pose: flat on his back, face up, arms out
        arm_x = [-18.0, -18.0]; arm_z = [-8.0, 8.0]
        leg_x = [10.0, -10.0]
    out = []
    for idx, p in enumerate(m.v):
        b = m.bone[idx]
        q = p
        if clip == 5:
            q = rot_x(q, (0, 0, 0), -78.0)
            q = (q[0], q[1] + 8.0, q[2])
            if b in (ARML, ARMR):
                q = rot_x(q, PIVOT[b], arm_x[0 if b == ARML else 1])
            if b in (LEGL, LEGR):
                q = rot_x(q, PIVOT[b], leg_x[0 if b == LEGL else 1])
            if b == BULB:
                q = rot_x(q, PIVOT[BULB], -14.0)
        else:
            if b == BODY:
                q = rot_z(q, PIVOT[BODY], lean_side)
                q = rot_x(q, PIVOT[BODY], lean_fwd)
                q = (q[0] - math.sin(math.radians(twist)) * q[2], q[1] + dy_body, q[2] + math.sin(math.radians(twist)) * q[0])
            elif b == BULB:
                q = rot_x(q, PIVOT[BULB], lean_fwd * 0.5 + bulb_x)
                q = rot_z(q, PIVOT[BULB], lean_side + bulb_z)
                q = (q[0], q[1] + dy_body, q[2])
            elif b in (ARML, ARMR):
                k = 0 if b == ARML else 1
                q = rot_x(q, PIVOT[b], arm_x[k])
                q = rot_z(q, PIVOT[b], arm_z[k])
            elif b in (LEGL, LEGR):
                k = 0 if b == LEGL else 1
                q = rot_x(q, PIVOT[b], leg_x[k])
                q = rot_z(q, PIVOT[b], leg_z[k])
        out.append((int(round(q[0] - p[0])), int(round(q[1] - p[1])), int(round(q[2] - p[2]))))
    return out


CLIPS = [("stand", 7), ("run", 8), ("cheer", 4), ("jump", 7), ("stumble", 8), ("result", 1)]


def build_anim(m):
    b = struct.pack("<H", len(CLIPS))
    for cid, (name, nf) in enumerate(CLIPS):
        b += struct.pack("<HH", nf, len(m.v))
        for f in range(nf):
            for d in pose(m, cid, f, nf):
                b += struct.pack("<3h", *d)
    return b


def pack_model(m):
    vs = m.v
    cx = (min(v[0] for v in vs) + max(v[0] for v in vs)) // 2
    cy = (min(v[1] for v in vs) + max(v[1] for v in vs)) // 2
    cz = (min(v[2] for v in vs) + max(v[2] for v in vs)) // 2
    r = int(max(((v[0] - cx) ** 2 + (v[1] - cy) ** 2 + (v[2] - cz) ** 2) ** 0.5 for v in vs)) + 1
    b = struct.pack("<I", 1) + struct.pack("<HH4h", len(vs), len(m.p), cx, cy, cz, r)
    for v in vs:
        b += struct.pack("<4h", v[0], v[1], v[2], 0)
    for quad, tex, idx, uv in m.p:
        b += struct.pack("<BB4H8BHH3B3x", quad, tex, *idx, *uv, 21, 32340, 128, 128, 128)
    return b


# ---------------------------------------------------------------- preview renderer (z-buffer, for looking at the model on a PC)
def render(m, sh, yaw_deg, pitch_deg, path, W=400, H=420, scale=1.55):
    pal = sh.to_rgb()
    a = math.radians(yaw_deg); ca, sa = math.cos(a), math.sin(a)
    b = math.radians(pitch_deg); cb, sb = math.cos(b), math.sin(b)
    cx, cy = W / 2.0, H / 2.0 + 6.0

    def cam(v):
        x, y, z = float(v[0]), float(v[1]) - 108.0, float(v[2])
        x, z = x * ca + z * sa, -x * sa + z * ca
        y, z = y * cb - z * sb, y * sb + z * cb
        return (cx - x * scale, cy - y * scale, z)      # screen x (mirrored like the PSX front view), screen y, depth

    cv = [cam(v) for v in m.v]
    im = [[(40, 44, 56)] * W for _ in range(H)]
    zb = [[-1e9] * W for _ in range(H)]
    for quad, tex, idx, uv in m.p:
        n = 4 if quad else 3
        ids = idx[:n]
        pts = [cv[k] for k in ids]
        uvs = [(uv[k * 2], uv[k * 2 + 1]) for k in range(n)]
        order = [(0, 1, 2), (0, 2, 3)] if quad else [(0, 1, 2)]   # the PSX splits a quad along its 0-2 diagonal
        for tri in order:
            P = [pts[k] for k in tri]; U = [uvs[k] for k in tri]
            xs = [p[0] for p in P]; ys = [p[1] for p in P]; zs = [p[2] for p in P]
            den = (ys[1] - ys[2]) * (xs[0] - xs[2]) + (xs[2] - xs[1]) * (ys[0] - ys[2])
            if abs(den) < 1e-6:
                continue
            x0 = max(0, int(min(xs))); x1 = min(W - 1, int(max(xs)) + 1)
            y0 = max(0, int(min(ys))); y1 = min(H - 1, int(max(ys)) + 1)
            for yy in range(y0, y1 + 1):
                for xx in range(x0, x1 + 1):
                    px, py = xx + 0.5, yy + 0.5
                    w0 = ((ys[1] - ys[2]) * (px - xs[2]) + (xs[2] - xs[1]) * (py - ys[2])) / den
                    w1 = ((ys[2] - ys[0]) * (px - xs[2]) + (xs[0] - xs[2]) * (py - ys[2])) / den
                    w2 = 1.0 - w0 - w1
                    if w0 < -0.001 or w1 < -0.001 or w2 < -0.001:
                        continue
                    z = w0 * zs[0] + w1 * zs[1] + w2 * zs[2]
                    if z <= zb[yy][xx]:
                        continue
                    u = int(round(w0 * U[0][0] + w1 * U[1][0] + w2 * U[2][0]))
                    v = int(round(w0 * U[0][1] + w1 * U[1][1] + w2 * U[2][1]))
                    if 0 <= u < SW and 0 <= v < SH:
                        zb[yy][xx] = z
                        im[yy][xx] = pal[v][u]
    from PIL import Image
    out = Image.new("RGB", (W, H))
    out.putdata([p for row in im for p in row])
    out.save(path)


def main():
    args = sys.argv[1:]
    preview = None
    if "--preview" in args:
        preview = args[args.index("--preview") + 1]
    os.makedirs(OUT, exist_ok=True)
    sh = build_sheet()
    m = build_mesh()
    open(os.path.join(OUT, "aidom_tex.bin"), "wb").write(sh.to_4bpp())
    open(os.path.join(OUT, "aidom.bin"), "wb").write(pack_model(m))
    open(os.path.join(OUT, "anim_6.bin"), "wb").write(build_anim(m))
    print("aidom: %d vertices, %d prims, %d clips (%s); sheet 256x224 4bpp" % (
        len(m.v), len(m.p), len(CLIPS), ", ".join("%s %d" % c for c in CLIPS)))
    if preview:
        os.makedirs(preview, exist_ok=True)
        from PIL import Image
        rgb = sh.to_rgb()
        big = Image.new("RGB", (SW * 2, SH * 2))
        big.putdata([rgb[y // 2][x // 2] for y in range(SH * 2) for x in range(SW * 2)])
        big.save(os.path.join(preview, "aidom_sheet.png"))
        for name, yaw, pitch in (("front", 0, 0), ("q34", 32, 6), ("side", 78, 0), ("back", 180, 0)):
            render(m, sh, yaw, pitch, os.path.join(preview, "aidom_%s.png" % name))


if __name__ == "__main__":
    main()
