"""Title screen art: the QUICK MART at night (after the cover panel of the story image).

draw() returns a 160x144 grid of colour ids and the id -> RGB15 colour table. Rows 0-2 and 15-17 are left as
night sky / asphalt because the title text and PRESS START are printed over them at run time.
"""
import math

W, H = 160, 144
COLORS = {
    0: (1, 1, 3),       # night
    1: (3, 5, 12),      # sky
    2: (7, 8, 13),      # wall
    3: (30, 28, 19),    # store glow
    4: (27, 5, 6),      # sign red
    5: (31, 31, 30),    # white
    6: (4, 5, 9),       # wet asphalt
    7: (25, 19, 8),     # reflection gold
    8: (15, 3, 5),      # car maroon
    9: (10, 14, 20),    # car glass
    10: (2, 9, 6),      # palm
    11: (14, 24, 22),   # shelves teal
    12: (13, 13, 17),   # grey
    13: (31, 12, 10),   # tail light / neon
}

SMALL = {
    "Q": [".xx.", "x..x", "x..x", "x.xx", ".xxx"], "U": ["x..x", "x..x", "x..x", "x..x", ".xx."],
    "I": ["x", "x", "x", "x", "x"], "C": [".xx", "x..", "x..", "x..", ".xx"], "K": ["x..x", "x.x.", "xx..", "x.x.", "x..x"],
    "M": ["x...x", "xx.xx", "x.x.x", "x...x", "x...x"], "A": [".xx.", "x..x", "xxxx", "x..x", "x..x"],
    "R": ["xxx.", "x..x", "xxx.", "x.x.", "x..x"], "T": ["xxx", ".x.", ".x.", ".x.", ".x."], " ": ["..", "..", "..", "..", ".."],
}


def draw():
    g = [[1] * W for _ in range(H)]

    def px(x, y, c):
        if 0 <= x < W and 0 <= y < H:
            g[y][x] = c

    def rect(x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1):
                px(x, y, c)

    def line(x0, y0, x1, y1, c):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1):
            px(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), c)

    # sky gradient: darker at the top
    for y in range(0, 64):
        for x in range(W):
            if y < 40:
                g[y][x] = 0
    # stars
    for (x, y) in ((12, 30), (40, 27), (77, 33), (118, 26), (150, 35), (96, 29)):
        px(x, y, 5)
    # power pole and wires
    rect(8, 26, 9, 100, 0)
    rect(3, 30, 14, 31, 0)
    line(14, 30, 159, 38, 0)
    line(14, 34, 159, 44, 0)
    # palm tree on the right
    rect(146, 50, 147, 100, 0)
    for a in range(0, 360, 40):
        r = math.radians(a)
        for t in range(1, 14):
            px(146 + round(math.cos(r) * t), 48 + round(math.sin(r) * t * 0.6) + (t * t) // 40, 10)
    # store: roof, sign, windows
    rect(18, 50, 140, 104, 2)
    rect(16, 48, 142, 50, 0)
    rect(22, 54, 120, 66, 4)                     # sign board
    rect(22, 54, 120, 54, 5)
    rect(22, 66, 120, 66, 5)
    x = 34
    for ch in "QUICK MART":
        gl = SMALL[ch]
        for dy, row in enumerate(gl):
            for dx, c in enumerate(row):
                if c == "x":
                    rect(x + dx * 2, 57 + dy * 2 // 1 - dy, x + dx * 2 + 1, 57 + dy * 2 // 1 - dy, 5)
        x += len(gl[0]) * 2 + 2
    # little neon star logo at the right end of the sign
    for (dx, dy) in ((0, -2), (0, 2), (-2, 0), (2, 0), (0, 0), (-1, -1), (1, 1), (1, -1), (-1, 1)):
        px(128 + dx, 60 + dy, 5)
    rect(124, 55, 132, 65, 2)
    for (dx, dy) in ((0, -3), (0, 3), (-3, 0), (3, 0), (0, 0), (-1, -1), (1, 1), (1, -1), (-1, 1), (0, -1), (0, 1),
                     (-1, 0), (1, 0)):
        px(128 + dx, 60 + dy, 5)
    # windows full of lit shelves
    rect(22, 72, 134, 100, 3)
    for wx in range(22, 135, 16):
        rect(wx, 72, wx, 100, 2)
    rect(22, 80, 134, 80, 2)
    for sx in range(25, 133, 4):
        for sy in (75, 84, 90, 96):
            if (sx + sy) % 3:
                px(sx, sy, 11)
                px(sx + 1, sy, 11)
    # door
    rect(70, 74, 86, 104, 2)
    rect(72, 76, 84, 104, 11)
    rect(78, 76, 78, 104, 2)
    # curb and wet lot
    rect(0, 104, W - 1, 106, 9)
    rect(0, 107, W - 1, H - 1, 6)
    # reflections of the windows and sign in the wet asphalt
    for y in range(108, 140, 2):
        for x in range(24, 134, 3):
            if (x * 5 + y) % 7 < 3:
                px(x, y, 7)
    for y in range(108, 118, 2):
        for x in range(30, 118, 4):
            px(x, y, 7)
    # sedan idling in the lot (side view), facing right
    rect(14, 112, 74, 124, 8)
    rect(26, 104, 60, 112, 8)
    rect(29, 106, 42, 111, 9)
    rect(45, 106, 58, 111, 9)
    rect(14, 116, 74, 116, 0)
    for wx in (24, 62):
        rect(wx - 5, 120, wx + 5, 128, 0)
        rect(wx - 2, 123, wx + 2, 125, 9)
    rect(14, 113, 16, 116, 4)               # tail light
    rect(71, 113, 74, 115, 5)               # head light
    for i in range(1, 24):
        px(74 + i, 114 + i // 6, 7)
    return g, COLORS
