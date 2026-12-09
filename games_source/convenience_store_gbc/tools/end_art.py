"""Full-screen pictures for the endgame (160x144 grids of colour ids + id -> RGB15 table, like title_art.draw()).

canvas():  the estate-sale painting close-up. An ORIGINAL abstract canvas (scrawled figure, colour blocks, drips).
           It is not a copy of any real artwork and carries no real signature, text or trademark motif.
abraxas(): the secret ending. Abraxas in the old gem-amulet form (public-domain iconography from late-antique
           gems): rooster head, armoured torso, two serpent legs, whip in one hand, round shield in the other,
           in a burst of white light. Rows 15-17 are kept dark for the text printed at run time.
"""
import math

W, H = 160, 144


class Canvas:
    def __init__(self, bg):
        self.g = [[bg] * W for _ in range(H)]

    def px(self, x, y, c):
        if 0 <= x < W and 0 <= y < H:
            self.g[int(y)][int(x)] = c

    def rect(self, x0, y0, x1, y1, c):
        for y in range(int(y0), int(y1) + 1):
            for x in range(int(x0), int(x1) + 1):
                self.px(x, y, c)

    def ell(self, cx, cy, rx, ry, c):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2 <= 1.0:
                    self.px(x, y, c)

    def line(self, x0, y0, x1, y1, c, w=1):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(int(n) + 1):
            x = x0 + (x1 - x0) * i / n
            y = y0 + (y1 - y0) * i / n
            for d in range(w):
                self.px(round(x) + d, round(y), c)

    def poly(self, pts, c):
        ys = [p[1] for p in pts]
        for y in range(int(min(ys)), int(max(ys)) + 1):
            xs = []
            for i in range(len(pts)):
                (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % len(pts)]
                if (y0 <= y < y1) or (y1 <= y < y0):
                    xs.append(x0 + (y - y0) * (x1 - x0) / (y1 - y0))
            xs.sort()
            for a, b in zip(xs[::2], xs[1::2]):
                for x in range(math.ceil(a), math.floor(b) + 1):
                    self.px(x, y, c)


CANVAS_COLORS = {
    0: (2, 2, 3),       # frame / black paint
    1: (29, 27, 20),    # raw canvas
    2: (30, 22, 2),     # yellow
    3: (26, 4, 4),      # red
    4: (3, 9, 24),      # blue
    5: (31, 31, 31),    # white paint
    6: (6, 18, 8),      # green
    7: (12, 8, 5),      # wall brown
}


def canvas():
    c = Canvas(7)
    # gallery wall + frame
    c.rect(14, 8, 145, 128, 0)
    c.rect(18, 12, 141, 124, 1)
    # colour fields, laid on fast and unevenly
    c.rect(18, 12, 70, 50, 2)
    c.rect(96, 12, 141, 40, 4)
    c.rect(22, 92, 60, 124, 3)
    c.rect(110, 84, 141, 124, 6)
    c.poly([(70, 12), (96, 12), (88, 30), (74, 26)], 3)
    # drips
    for x, ln in ((26, 18), (40, 9), (55, 22), (100, 15), (118, 26), (133, 11), (30, 6)):
        c.line(x, 50 if x < 70 else 40, x, (50 if x < 70 else 40) + ln, 2 if x < 70 else 4)
    # the scrawled figure: a skull-like head drawn in a few hard strokes, arms raised
    c.ell(80, 58, 17, 15, 5)
    for a in range(0, 360, 6):
        t = math.radians(a)
        c.px(80 + 17 * math.cos(t), 58 + 15 * math.sin(t), 0)
    c.rect(70, 52, 75, 57, 0)                 # eyes: one square, one round
    c.ell(88, 55, 3, 3, 0)
    for x in range(68, 94, 4):                # teeth
        c.line(x, 66, x, 71, 0)
    c.line(66, 66, 94, 66, 0)
    c.line(66, 71, 94, 71, 0)
    c.line(80, 73, 80, 104, 0, 2)             # body
    c.line(80, 82, 52, 64, 0, 2)              # arms up
    c.line(80, 82, 110, 62, 0, 2)
    c.line(52, 64, 46, 56, 0)
    c.line(110, 62, 116, 54, 0)
    c.line(80, 104, 66, 122, 0, 2)            # legs
    c.line(80, 104, 96, 122, 0, 2)
    # ribs and scratches
    for y in range(80, 100, 4):
        c.line(74, y, 86, y, 0)
    for (x0, y0, x1, y1) in ((24, 60, 44, 70), (112, 46, 136, 52), (100, 96, 106, 118), (36, 80, 52, 86),
                             (120, 70, 138, 76), (62, 30, 66, 44)):
        c.line(x0, y0, x1, y1, 0)
    # white overpainting blots
    c.rect(28, 30, 40, 36, 5)
    c.rect(112, 22, 126, 28, 5)
    c.rect(120, 100, 132, 106, 5)
    # a little gallery light spill on the wall
    for y in range(129, 144):
        for x in range(10, 150):
            if (x + y) % 9 == 0:
                c.px(x, y, 0)
    return c.g, CANVAS_COLORS


ABRAXAS_COLORS = {
    0: (31, 31, 31),    # white light
    1: (31, 29, 20),    # pale gold light
    2: (28, 21, 6),     # gold
    3: (16, 9, 2),      # bronze shadow
    4: (2, 2, 4),       # dark
    5: (24, 4, 3),      # comb / wattle red
    6: (6, 15, 9),      # serpent green
    7: (13, 12, 16),    # armour steel
}


def abraxas():
    c = Canvas(0)
    # radiant burst
    for a in range(0, 360, 10):
        t = math.radians(a)
        for r in range(36, 120):
            if (r // 6) % 2 == 0:
                c.px(80 + r * math.cos(t), 64 + r * math.sin(t), 1)
    c.ell(80, 64, 34, 34, 0)
    # serpent legs: two coils curling out to each side
    for side in (-1, 1):
        for i in range(0, 90):
            u = i / 89
            x = 80 + side * (6 + 34 * u + 6 * math.sin(u * 9))
            y = 88 + 26 * u - 10 * math.sin(u * 3.2)
            c.ell(x, y, 4.2 - 2 * u, 4.2 - 2 * u, 6)
        hx, hy = 80 + side * 46, 104
        c.ell(hx, hy, 5, 3.5, 6)
        c.px(hx + side * 2, hy - 1, 4)
        c.line(hx + side * 5, hy + 1, hx + side * 9, hy + 2, 5)      # tongue
    # armoured torso and skirt
    c.poly([(68, 52), (92, 52), (96, 70), (90, 92), (70, 92), (64, 70)], 7)
    c.poly([(66, 80), (94, 80), (98, 94), (62, 94)], 3)
    for y in (58, 64, 70, 76):
        c.line(68, y, 92, y, 4)
    c.line(80, 52, 80, 92, 4)
    # rooster head
    c.ell(80, 40, 10, 11, 2)
    c.poly([(88, 40), (100, 44), (88, 47)], 3)                 # beak
    c.poly([(74, 30), (77, 22), (80, 29), (83, 21), (86, 30)], 5)  # comb
    c.ell(86, 51, 3, 4, 5)                                      # wattle
    c.ell(84, 37, 2, 2, 4)                                      # eye
    for y in range(44, 52, 3):
        c.line(73, y, 79, y + 1, 3)                             # neck feathers
    # left arm (viewer's left): round shield
    c.line(68, 58, 52, 66, 7, 3)
    c.ell(44, 66, 15, 15, 3)
    c.ell(44, 66, 12, 12, 2)
    c.ell(44, 66, 4, 4, 3)
    # right arm: raised whip
    c.line(92, 58, 110, 46, 7, 3)
    c.rect(109, 40, 112, 48, 3)
    for i in range(30):
        u = i / 29
        c.px(112 + 22 * u, 40 - 22 * u + 8 * math.sin(u * 6), 4)
        c.px(113 + 22 * u, 40 - 22 * u + 8 * math.sin(u * 6), 4)
    # rows 15-17 dark for the line printed over the picture
    c.rect(0, 120, 159, 143, 4)
    return c.g, ABRAXAS_COLORS


if __name__ == "__main__":
    from PIL import Image
    for name, fn in (("canvas", canvas), ("abraxas", abraxas)):
        g, col = fn()
        im = Image.new("RGB", (W, H))
        im.putdata([tuple(v * 8 for v in col[i]) for row in g for i in row])
        im.resize((W * 3, H * 3), Image.NEAREST).save(f"/tmp/claude-0/-home-claude/d7402274-3d20-51e9-921e-f002c9094495/scratchpad/{name}_raw.png")
