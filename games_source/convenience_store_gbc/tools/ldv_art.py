"""Last Daydream V art: map metatiles, party sprites and monsters, drawn in code.
Writes src/ldv/gen_ldv_art.h (included by the Last Daydream front end) and build/ldv_art_preview.png.
All designs are original: classic RPG archetypes (fighter, thief, monk, three mages; slimes, bats, wolves...).
Colour index 0 = transparent / backdrop, 1 = dark outline, 2 = mid, 3 = light.
"""
import math
from pathlib import Path


class C:
    def __init__(s, w, h):
        s.w, s.h = w, h
        s.g = [[0] * w for _ in range(h)]

    def px(s, x, y, c):
        x, y = int(round(x)), int(round(y))
        if 0 <= x < s.w and 0 <= y < s.h:
            s.g[y][x] = c

    def rect(s, x0, y0, x1, y1, c):
        for y in range(int(y0), int(y1) + 1):
            for x in range(int(x0), int(x1) + 1):
                s.px(x, y, c)

    def ell(s, cx, cy, rx, ry, c):
        for y in range(s.h):
            for x in range(s.w):
                if ((x + .5 - cx) / max(rx, .5)) ** 2 + ((y + .5 - cy) / max(ry, .5)) ** 2 <= 1:
                    s.g[y][x] = c

    def poly(s, pts, c):
        ys = [p[1] for p in pts]
        for y in range(max(0, int(min(ys))), min(s.h, int(max(ys)) + 1)):
            xs = []
            n = len(pts)
            for i in range(n):
                (x0, y0), (x1, y1) = pts[i], pts[(i + 1) % n]
                if (y0 <= y + .5 < y1) or (y1 <= y + .5 < y0):
                    xs.append(x0 + (y + .5 - y0) * (x1 - x0) / (y1 - y0))
            xs.sort()
            for i in range(0, len(xs) - 1, 2):
                for x in range(int(math.ceil(xs[i] - .5)), int(xs[i + 1] - .5) + 1):
                    s.px(x, y, c)

    def line(s, x0, y0, x1, y1, c, w=1):
        n = int(max(abs(x1 - x0), abs(y1 - y0)) * 2) + 1
        for i in range(n + 1):
            t = i / n
            x, y = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
            for dx in range(w):
                for dy in range(w):
                    s.px(x + dx - w // 2, y + dy - w // 2, c)

    def outline(s, c=1):
        src = [r[:] for r in s.g]
        for y in range(s.h):
            for x in range(s.w):
                if src[y][x] == 0 and any(0 <= x + dx < s.w and 0 <= y + dy < s.h and src[y + dy][x + dx] not in (0, c)
                                          for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1))):
                    s.g[y][x] = c

    def flip(s):
        o = C(s.w, s.h)
        o.g = [r[::-1] for r in s.g]
        return o

    def tiles(s):
        """8x8 tiles, row-major across the canvas"""
        out = []
        for ty in range(s.h // 8):
            for tx in range(s.w // 8):
                out.append([s.g[ty * 8 + y][tx * 8:tx * 8 + 8] for y in range(8)])
        return out


def tile_bytes(t):
    b = []
    for row in t:
        lo = hi = 0
        for i, v in enumerate(row):
            lo |= (v & 1) << (7 - i)
            hi |= ((v >> 1) & 1) << (7 - i)
        b += [lo, hi]
    return b


def rgb(r, g, b):
    return r | (g << 5) | (b << 10)


# ============================================================================ map metatiles (16x16)
def noise(c, col, n, seed):
    import random
    rnd = random.Random(seed)
    for _ in range(n):
        c.px(rnd.randrange(16), rnd.randrange(16), col)


def mt_grass():
    c = C(16, 16); c.rect(0, 0, 15, 15, 2); noise(c, 3, 10, 1); noise(c, 1, 4, 2); return c
def mt_forest():
    c = C(16, 16); c.rect(0, 0, 15, 15, 2)
    for x, y in ((4, 5), (11, 4), (8, 11)):
        c.ell(x, y, 4, 4, 1); c.ell(x - .5, y - .5, 3, 3, 3); c.px(x - 1, y - 1, 2)
    return c
def mt_mount():
    c = C(16, 16); c.rect(0, 0, 15, 15, 2)
    c.poly([(0, 15), (6, 2), (12, 15)], 1); c.poly([(1, 15), (6, 4), (11, 15)], 3); c.poly([(6, 4), (8, 8), (6, 9), (5, 7)], 0)
    c.poly([(8, 15), (12, 6), (16, 15)], 1); c.poly([(9, 15), (12, 8), (15, 15)], 3)
    return c
def mt_water():
    c = C(16, 16); c.rect(0, 0, 15, 15, 2)
    for y in (3, 9, 14):
        for x in range(0, 16, 6): c.line(x + (y % 4), y, x + 3 + (y % 4), y, 3)
    return c
def mt_snow():
    c = C(16, 16); c.rect(0, 0, 15, 15, 3); noise(c, 2, 8, 5); return c
def mt_town():
    c = C(16, 16); c.rect(0, 0, 15, 15, 2); noise(c, 3, 6, 7)
    c.poly([(1, 8), (5, 3), (9, 8)], 1); c.rect(2, 8, 8, 13, 3); c.rect(4, 10, 5, 13, 1)
    c.poly([(8, 7), (12, 2), (16, 7)], 1); c.rect(9, 7, 15, 12, 3); c.rect(11, 9, 12, 12, 1)
    return c
def mt_cave():
    c = C(16, 16); c.rect(0, 0, 15, 15, 2); c.ell(8, 10, 8, 8, 1); c.ell(8, 11, 5, 6, 0); return c
def mt_castle():
    c = C(16, 16); c.rect(0, 0, 15, 15, 2)
    c.rect(2, 5, 13, 15, 1); c.rect(3, 6, 12, 15, 3)
    for x in (2, 6, 10): c.rect(x, 2, x + 3, 5, 1); c.rect(x + 1, 3, x + 2, 5, 3)
    c.rect(6, 10, 9, 15, 1); return c
def mt_bridge():
    c = mt_water(); c.rect(0, 3, 15, 12, 2)
    for x in range(0, 16, 4): c.line(x, 3, x, 12, 1)
    c.line(0, 3, 15, 3, 1); c.line(0, 12, 15, 12, 1); return c
def mt_road():
    c = C(16, 16); c.rect(0, 0, 15, 15, 3); noise(c, 2, 12, 9); return c
def mt_floor():
    c = C(16, 16); c.rect(0, 0, 15, 15, 2)
    c.line(0, 15, 15, 15, 3); c.line(15, 0, 15, 15, 3); noise(c, 3, 3, 11); return c
def mt_wall():
    c = C(16, 16); c.rect(0, 0, 15, 15, 1)
    for y in (0, 8):
        c.rect(0, y, 15, y + 6, 2); c.line(0, y + 6, 15, y + 6, 1)
        for x in ((3, 11) if y else (7, 15)): c.line(x, y, x, y + 6, 1)
    c.line(0, 0, 15, 0, 3); c.line(0, 8, 15, 8, 3); return c
def mt_stairs():
    c = C(16, 16); c.rect(0, 0, 15, 15, 1)
    for i, y in enumerate(range(1, 16, 3)): c.rect(i, y, 15 - i, y + 1, 3 if i % 2 == 0 else 2)
    return c
def mt_chest(opened):
    c = mt_floor()
    c.rect(2, 5, 13, 13, 1); c.rect(3, 6, 12, 12, 3); c.line(3, 9, 12, 9, 1); c.rect(7, 8, 8, 10, 2)
    if opened: c.rect(3, 6, 12, 8, 1); c.rect(4, 4, 11, 5, 3)
    return c
def mt_door():
    c = mt_wall(); c.rect(4, 3, 11, 15, 1); c.rect(5, 4, 10, 15, 0); c.px(9, 10, 3); return c
def mt_counter():
    c = C(16, 16); c.rect(0, 0, 15, 15, 2); c.rect(0, 4, 15, 12, 1); c.rect(0, 5, 15, 7, 3); c.rect(0, 8, 15, 11, 2); return c
def sign(letter_px):
    c = mt_counter(); c.rect(3, 0, 12, 4, 3); c.rect(3, 0, 12, 0, 1)
    for (x, y) in letter_px: c.px(x, y, 1)
    return c
def mt_npc():
    c = mt_floor(); c.ell(8, 5, 3, 3, 3); c.rect(5, 8, 10, 13, 2); c.rect(6, 14, 6, 15, 1); c.rect(9, 14, 9, 15, 1); c.outline(1); return c
def mt_orb():
    c = mt_floor(); c.rect(5, 11, 10, 15, 1); c.ell(8, 7, 5, 5, 1); c.ell(8, 7, 4, 4, 3); c.ell(7, 6, 1.5, 1.5, 2); return c
def mt_decor():
    c = mt_floor(); c.rect(6, 2, 9, 13, 1); c.rect(7, 3, 8, 12, 3); c.ell(7.5, 2, 3, 2, 3); return c
def mt_void():
    return C(16, 16)

METATILES = [mt_grass(), mt_forest(), mt_mount(), mt_water(), mt_snow(), mt_town(), mt_cave(), mt_castle(),
             mt_bridge(), mt_road(), mt_floor(), mt_wall(), mt_stairs(), mt_chest(0), mt_chest(1), mt_door(),
             mt_counter(), sign([(5, 1), (5, 2), (5, 3), (7, 1), (7, 2), (7, 3), (9, 1), (9, 2), (9, 3)]),  # INN
             sign([(7, 1), (7, 2), (7, 3), (6, 1), (8, 1)]),            # item shop
             sign([(5, 3), (6, 2), (7, 1), (9, 3), (10, 2)]),           # weapon shop
             sign([(6, 1), (8, 1), (10, 1), (6, 2), (10, 2), (7, 3), (9, 3)]),  # armor shop
             mt_npc(), mt_orb(), mt_decor(), mt_void()]
# which of the six BG palettes each metatile uses
MT_PAL = [0, 1, 2, 3, 0, 4, 2, 4, 3, 0, 0, 2, 2, 5, 5, 4, 4, 4, 4, 4, 4, 5, 5, 1, 0]
# palette variants by map (ldv_mapinfo_t.pal): 0 world 1 town 2 forest 3 cave 4 ice 5 castle 6 set
def P(*cols):
    return [rgb(*c) for c in cols]
VARIANT = []
for v in range(7):
    ground = [((6, 16, 6), (12, 24, 8), (20, 28, 12)),   # world grass
              ((10, 8, 6), (20, 16, 12), (28, 26, 20)),  # town cobbles
              ((4, 10, 4), (10, 18, 8), (16, 24, 10)),   # forest floor
              ((6, 5, 6), (12, 10, 12), (20, 18, 18)),   # cave stone
              ((10, 14, 20), (20, 24, 28), (28, 30, 31)),  # ice
              ((8, 4, 8), (16, 10, 14), (24, 18, 20)),   # castle
              ((2, 2, 6), (10, 4, 14), (26, 20, 6))][v]  # the set: dark stage, gold
    base = [(1, 1, 3)]
    VARIANT.append([
        P(base[0], *ground),                                         # 0 ground / floor / snow / road
        P(base[0], (2, 8, 2), (6, 14, 4), (12, 22, 8)),              # 1 trees / decor
        P(base[0], (8, 6, 4), (16, 13, 10), (26, 24, 22)),           # 2 mountains / walls / stairs
        P(base[0], (2, 6, 16), (6, 12, 26), (20, 26, 31)),           # 3 water / bridge
        P(base[0], (14, 4, 4), (22, 14, 8), (30, 26, 18)),           # 4 buildings / shops
        P(base[0], (6, 4, 2), (20, 14, 2), (31, 28, 10)),            # 5 chests / orbs / people
    ])

# ============================================================================ party (16x16, 3 poses x 2 frames)
JOB_HEAD = ["helm", "bandana", "band", "plume", "hood", "point"]
JOB_PAL = [((0, 0, 0), (2, 2, 4), (16, 16, 22), (28, 20, 14)),   # fighter: steel armour
           ((0, 0, 0), (2, 2, 4), (4, 16, 6), (28, 20, 14)),     # thief: green
           ((0, 0, 0), (2, 2, 4), (24, 10, 2), (28, 20, 14)),    # monk: orange gi
           ((0, 0, 0), (2, 2, 4), (24, 4, 4), (28, 20, 14)),     # red mage
           ((0, 0, 0), (2, 2, 4), (30, 30, 31), (28, 20, 14)),   # white mage: white robe
           ((0, 0, 0), (2, 2, 4), (6, 6, 20), (31, 28, 4))]      # black mage: blue robe, yellow eyes


def hero(job, pose, frame):
    """pose 0 front, 1 back, 2 side (facing right)"""
    c = C(16, 16)
    mage = job >= 3
    # body / robe
    if mage:
        c.poly([(4, 15), (6, 8), (10, 8), (12, 15)], 2)
    else:
        c.rect(5, 8, 10, 12, 2)
        leg = 1 if frame else 0
        c.rect(5 + leg, 13, 6 + leg, 15, 1); c.rect(9 - leg, 13, 10 - leg, 15, 1)
    if job == 2: c.rect(4, 8, 4, 11, 3); c.rect(11, 8, 11, 11, 3)        # monk's bare arms
    # head
    face = 3 if job != 5 else 1
    c.ell(8, 5, 3.5, 3.5, face if pose != 1 else 2)
    h = JOB_HEAD[job]
    if h == "helm": c.rect(4, 1, 11, 3, 2); c.rect(7, 0, 8, 1, 3)
    elif h == "bandana": c.rect(4, 2, 11, 3, 2); c.px(12, 3, 2); c.px(13, 4, 2)
    elif h == "band": c.rect(4, 3, 11, 3, 2)
    elif h == "plume": c.rect(3, 2, 12, 3, 2); c.poly([(8, 2), (13, -1), (11, 2)], 3)
    elif h == "hood": c.ell(8, 4, 4.5, 4.5, 2); c.ell(8, 5.5, 2.5, 2.5, 3 if pose != 1 else 2); c.line(4, 8, 12, 8, 1)
    elif h == "point": c.poly([(2, 4), (8, -2), (14, 4)], 2); c.rect(3, 4, 13, 4, 2)
    if pose == 0:
        if job == 5: c.px(6, 6, 3); c.px(9, 6, 3)
        else: c.px(6, 5, 1); c.px(9, 5, 1)
    if pose == 2:
        if job == 5: c.px(10, 6, 3)
        else: c.px(10, 5, 1)
        # weapon / staff forward on the side pose; frame 1 swings it
        if mage: c.line(12, 6 if frame else 9, 14, 15, 1)
        elif job == 2: c.rect(11, 9 if frame else 10, 13, 10 if frame else 11, 3)
        else: c.line(11, 10, 15 if frame else 13, 3 if frame else 6, 3)
    c.outline(1)
    return c


SPR_TILES = []
for job in range(6):
    for pose in range(3):
        for frame in range(2):
            SPR_TILES += hero(job, pose, frame).tiles()          # 24 tiles per job, 4 per frame
# cursor (hand) + hit spark
cur = C(8, 8); cur.poly([(0, 2), (5, 2), (7, 4), (5, 6), (0, 6)], 3); cur.outline(1)
spark = C(8, 8); spark.line(0, 0, 7, 7, 3); spark.line(7, 0, 0, 7, 3); spark.line(4, 0, 4, 7, 2)
SPR_TILES += cur.tiles() + spark.tiles()
SPR_CURSOR = 6 * 24
SPR_SPARK = SPR_CURSOR + 1
SPR_PALS = [P(*p) for p in JOB_PAL] + [P((0, 0, 0), (1, 1, 3), (31, 31, 31), (31, 31, 31)),
                                       P((0, 0, 0), (31, 14, 2), (31, 30, 10), (31, 31, 31))]

# ============================================================================ monsters
def m_slime():
    c = C(24, 24); c.ell(12, 16, 10, 7, 2); c.poly([(5, 14), (12, 2), (19, 14)], 2); c.ell(10, 11, 3, 3, 3)
    c.px(9, 15, 1); c.px(15, 15, 1); c.outline(); return c
def m_bat():
    c = C(24, 24); c.ell(12, 12, 4, 5, 2)
    c.poly([(8, 10), (0, 6), (2, 14), (5, 12), (6, 16)], 2); c.poly([(16, 10), (24, 6), (22, 14), (19, 12), (18, 16)], 2)
    c.px(10, 11, 3); c.px(14, 11, 3); c.poly([(9, 8), (10, 4), (11, 8)], 2); c.poly([(13, 8), (14, 4), (15, 8)], 2); c.outline(); return c
def m_goblin():
    c = C(24, 24); c.ell(12, 8, 6, 5, 2); c.poly([(5, 8), (0, 5), (6, 10)], 2); c.poly([(19, 8), (24, 5), (18, 10)], 2)
    c.rect(8, 13, 16, 19, 2); c.rect(7, 20, 9, 23, 1); c.rect(15, 20, 17, 23, 1); c.px(9, 8, 3); c.px(15, 8, 3)
    c.line(9, 11, 15, 11, 1); c.line(18, 14, 22, 6, 3, 2); c.outline(); return c
def m_wolf():
    c = C(24, 24); c.ell(11, 14, 8, 4, 2); c.ell(19, 10, 4, 3.5, 2); c.poly([(18, 7), (19, 2), (21, 7)], 2)
    c.poly([(21, 11), (24, 12), (21, 13)], 2); c.rect(5, 17, 6, 22, 2); c.rect(9, 17, 10, 22, 2); c.rect(14, 17, 15, 22, 2)
    c.line(3, 13, 0, 9, 2, 2); c.px(20, 9, 3); c.line(6, 11, 15, 11, 3); c.outline(); return c
def m_skeleton():
    c = C(24, 24); c.ell(12, 5, 4, 4, 3); c.px(10, 5, 1); c.px(14, 5, 1); c.line(10, 8, 14, 8, 1)
    for y in (11, 13, 15): c.line(9, y, 15, y, 3)
    c.line(12, 10, 12, 18, 3); c.line(9, 11, 6, 17, 3); c.line(15, 11, 19, 6, 3); c.line(19, 6, 21, 2, 2)
    c.line(11, 18, 9, 23, 3); c.line(13, 18, 15, 23, 3); c.outline(); return c
def m_eye():
    c = C(24, 24); c.ell(12, 11, 9, 8, 3); c.ell(12, 11, 4.5, 5, 2); c.ell(12, 11, 2, 2.5, 1)
    for x in (6, 12, 18): c.line(x, 18, x + (x - 12) // 3, 23, 2)
    c.outline(); return c
def m_mushroom():
    c = C(24, 24); c.ell(12, 9, 10, 7, 2); c.rect(9, 13, 15, 21, 3); c.ell(7, 7, 2, 2, 3); c.ell(15, 6, 2.5, 2, 3)
    c.px(10, 16, 1); c.px(14, 16, 1); c.outline(); return c
def m_ghost():
    c = C(24, 24); c.ell(12, 10, 8, 8, 3); c.poly([(4, 10), (20, 10), (20, 22), (16, 19), (12, 23), (8, 19), (4, 22)], 3)
    c.ell(9, 9, 1.5, 2.5, 1); c.ell(15, 9, 1.5, 2.5, 1); c.ell(12, 15, 2, 1.5, 1); c.line(4, 12, 0, 16, 2); c.outline(); return c
def m_bear():
    c = C(24, 24); c.ell(12, 15, 10, 8, 2); c.ell(12, 7, 6, 5, 2); c.ell(7, 3, 2, 2, 2); c.ell(17, 3, 2, 2, 2)
    c.ell(12, 9, 2.5, 2, 3); c.px(10, 6, 1); c.px(14, 6, 1); c.ell(12, 16, 5, 5, 3)
    for x in (3, 21): c.line(x, 13, x, 20, 2, 2)
    c.outline(); return c
def m_golem():
    c = C(24, 24); c.rect(6, 7, 17, 18, 2); c.rect(8, 1, 15, 6, 2); c.rect(1, 8, 5, 17, 2); c.rect(18, 8, 22, 17, 2)
    c.rect(7, 19, 10, 23, 2); c.rect(13, 19, 16, 23, 2); c.rect(9, 3, 10, 4, 3); c.rect(13, 3, 14, 4, 3)
    c.line(7, 10, 16, 15, 1); c.line(10, 8, 9, 17, 3); c.outline(); return c
def m_knight():
    c = C(24, 24); c.rect(8, 1, 15, 7, 3); c.line(9, 4, 14, 4, 1); c.poly([(11, 1), (12, -2), (13, 1)], 2)
    c.rect(7, 8, 16, 16, 3); c.rect(8, 17, 10, 23, 2); c.rect(13, 17, 15, 23, 2); c.rect(1, 8, 6, 17, 2)
    c.line(3, 10, 3, 15, 3); c.line(18, 16, 22, 0, 3, 2); c.line(17, 6, 21, 6, 2); c.outline(); return c
def m_extra():
    c = C(24, 24); c.ell(12, 5, 4, 4.5, 3); c.rect(9, 3, 15, 5, 1); c.px(10, 4, 3); c.px(14, 4, 3)
    c.poly([(7, 10), (17, 10), (19, 22), (5, 22)], 2); c.line(7, 11, 2, 16, 2, 2); c.line(17, 11, 22, 7, 2, 2)
    c.ell(22, 6, 1.5, 1.5, 3); c.line(9, 14, 15, 14, 3); c.outline(); return c
def m_drone():
    c = C(24, 24); c.rect(7, 9, 16, 15, 2); c.ell(12, 12, 3, 3, 3); c.ell(12, 12, 1.5, 1.5, 1)
    for x in (2, 17): c.line(x, 6, x + 5, 6, 3); c.line(x + 2, 6, x + 4, 10, 2)
    c.px(16, 10, 3); c.line(9, 16, 7, 20, 2); c.line(14, 16, 16, 20, 2); c.outline(); return c

def b_grizz():
    c = C(32, 32); c.ell(16, 21, 14, 11, 2); c.ell(16, 10, 9, 8, 2); c.ell(8, 4, 3, 3, 2); c.ell(24, 4, 3, 3, 2)
    c.ell(16, 13, 3.5, 2.5, 3); c.px(13, 9, 1); c.px(19, 9, 1); c.ell(16, 23, 7, 6, 3)
    c.poly([(10, 4), (12, 0), (14, 3), (16, -1), (18, 3), (20, 0), (22, 4)], 3); c.ell(16, 3, 2, 2, 1)   # crown + orb socket
    for x in (3, 29): c.line(x, 17, x, 27, 2, 3)
    c.outline(); return c
def b_warden():
    c = C(32, 32); c.rect(10, 1, 21, 10, 2); c.rect(12, 4, 19, 6, 1); c.px(14, 5, 3); c.px(17, 5, 3)
    c.rect(7, 11, 24, 24, 2); c.rect(9, 13, 22, 15, 3); c.rect(9, 25, 13, 31, 2); c.rect(18, 25, 22, 31, 2)
    c.rect(1, 12, 6, 23, 2); c.rect(25, 12, 30, 21, 2); c.line(28, 21, 28, 26, 1); c.ell(28, 28, 3, 3, 3)   # lantern
    c.ell(8, 26, 3, 2, 1); c.line(8, 24, 12, 18, 1); c.outline(); return c
def b_wyrm():
    c = C(32, 32); c.ell(15, 22, 11, 7, 2); c.line(22, 18, 27, 6, 2, 4); c.ell(27, 6, 4, 3.5, 2)
    c.poly([(30, 6), (32, 8), (29, 8)], 3); c.px(27, 5, 1); c.poly([(25, 3), (24, -1), (27, 2)], 3)
    c.poly([(9, 17), (0, 2), (6, 4), (12, 0), (14, 15)], 3); c.line(4, 24, 0, 30, 2, 3)
    c.rect(9, 27, 11, 31, 2); c.rect(18, 27, 20, 31, 2); c.line(9, 21, 21, 21, 3); c.outline(); return c
def b_king():
    c = C(32, 32); c.ell(16, 8, 6, 6, 3); c.px(13, 8, 1); c.px(18, 8, 1); c.line(13, 12, 19, 12, 1)
    c.poly([(9, 3), (11, -1), (13, 2), (16, -2), (19, 2), (21, -1), (23, 3)], 2); c.ell(16, 1, 2, 2, 3)   # spotlight crown
    c.poly([(8, 15), (24, 15), (28, 31), (4, 31)], 2); c.poly([(11, 15), (21, 15), (19, 31), (13, 31)], 1)
    for y in (18, 21, 24): c.line(13, y, 19, y, 3)
    c.line(26, 16, 30, 2, 3, 2); c.ell(30, 2, 2, 2, 3); c.outline(); return c
def b_director():
    c = C(32, 32); c.ell(16, 7, 5, 5.5, 3); c.rect(10, 1, 22, 3, 1); c.rect(13, 4, 19, 6, 1); c.px(14, 5, 3); c.px(18, 5, 3)
    c.poly([(8, 13), (24, 13), (25, 24), (7, 24)], 2); c.line(23, 15, 29, 10, 2, 2); c.poly([(28, 7), (32, 4), (32, 14), (28, 11)], 3)  # megaphone
    c.rect(6, 24, 26, 26, 1); c.line(8, 26, 6, 31, 1, 2); c.line(24, 26, 26, 31, 1, 2)                 # director's chair
    for x, y in ((2, 4), (3, 16)): c.rect(x, y, x + 4, y + 3, 1); c.px(x + 2, y + 1, 3)               # cameras watching
    c.outline(); return c

MON = [m_slime(), m_bat(), m_goblin(), m_wolf(), m_skeleton(), m_eye(), m_mushroom(), m_ghost(), m_bear(), m_golem(),
       m_knight(), m_extra(), m_drone()]
BOSS = [b_grizz(), b_warden(), b_wyrm(), b_king(), b_director()]
# monster palettes, by ldv_mon_t.pal (colour 0 is replaced by the battle backdrop at run time)
MON_PALS = [P((0, 0, 0), (2, 4, 12), (6, 18, 31), (24, 30, 31)),   # 0 blue
            P((0, 0, 0), (4, 2, 2), (20, 8, 6), (30, 22, 18)),     # 1 red-brown
            P((0, 0, 0), (2, 6, 2), (14, 22, 6), (28, 30, 16)),    # 2 green
            P((0, 0, 0), (6, 3, 8), (16, 10, 18), (28, 22, 28)),   # 3 purple
            P((0, 0, 0), (4, 4, 4), (16, 16, 16), (30, 30, 28)),   # 4 grey / bone
            P((0, 0, 0), (10, 2, 2), (28, 8, 6), (31, 28, 10)),    # 5 fire
            P((0, 0, 0), (6, 6, 10), (18, 18, 26), (31, 31, 31)),  # 6 pale
            P((0, 0, 0), (4, 6, 8), (12, 20, 24), (26, 30, 31)),   # 7 steel
            P((0, 0, 0), (2, 8, 14), (10, 22, 30), (28, 31, 31)),  # 8 ice
            P((0, 0, 0), (8, 4, 2), (20, 12, 6), (30, 24, 14)),    # 9 brown
            P((0, 0, 0), (2, 2, 6), (14, 6, 20), (26, 20, 31)),    # 10 spectral
            P((0, 0, 0), (6, 4, 0), (24, 18, 2), (31, 30, 14))]    # 11 gold

# ============================================================================ emit
def emit(root="."):
    out = Path(root) / "src" / "ldv" / "gen_ldv_art.h"
    L = ["/* GENERATED by tools/ldv_art.py - do not edit */", "#ifndef GEN_LDV_ART_H", "#define GEN_LDV_ART_H"]
    def arr(name, data, typ="uint8_t"):
        L.append(f"static const {typ} {name}[] = {{")
        for i in range(0, len(data), 16):
            L.append("    " + ", ".join((f"0x{b:02X}" if typ == "uint8_t" else str(b)) for b in data[i:i + 16]) + ",")
        L.append("};")
    mt = [b for m in METATILES for t in m.tiles() for b in tile_bytes(t)]
    L.append(f"#define LA_MT_TILES {len(METATILES) * 4}")
    arr("la_mt", mt)
    arr("la_mt_pal", MT_PAL)
    arr("la_variant", [w for v in VARIANT for p in v for w in p], "uint16_t")
    L.append(f"#define LA_SPR_TILES {len(SPR_TILES)}")
    L.append(f"#define LA_SPR_CURSOR {SPR_CURSOR}")
    L.append(f"#define LA_SPR_SPARK {SPR_SPARK}")
    arr("la_spr", [b for t in SPR_TILES for b in tile_bytes(t)])
    arr("la_spr_pal", [w for p in SPR_PALS for w in p], "uint16_t")
    # monsters: regular 24x24 (9 tiles) by fig 0..12, bosses 32x32 (16 tiles) by fig 16..20
    arr("la_mon", [b for m in MON for t in m.tiles() for b in tile_bytes(t)])
    arr("la_boss", [b for m in BOSS for t in m.tiles() for b in tile_bytes(t)])
    arr("la_mon_pal", [w for p in MON_PALS for w in p], "uint16_t")
    L.append(f"#define LA_N_MON {len(MON)}")
    L.append("#endif")
    out.write_text("\n".join(L) + "\n")
    # preview
    try:
        from PIL import Image
        S = 3
        im = Image.new("RGB", (430 * S, 150 * S), (40, 40, 40))
        def blit(cv, x0, y0, pal):
            for y in range(cv.h):
                for x in range(cv.w):
                    v = cv.g[y][x]
                    w = pal[v]
                    col = ((w & 31) * 8, ((w >> 5) & 31) * 8, ((w >> 10) & 31) * 8) if v else (60, 60, 70)
                    for dy in range(S):
                        for dx in range(S):
                            im.putpixel(((x0 + x) * S + dx, (y0 + y) * S + dy), col)
        for i, m in enumerate(METATILES):
            blit(m, i * 17, 0, VARIANT[0][MT_PAL[i]])
            blit(m, i * 17, 17, VARIANT[5][MT_PAL[i]])
        for j in range(6):
            for k in range(6):
                blit(hero(j, k // 2, k % 2), (j * 6 + k) * 11 + (j * 6 + k) * 0, 36, SPR_PALS[j]) if False else None
        for j in range(6):
            for k in range(6):
                blit(hero(j, k // 2, k % 2), k * 17 + (j % 3) * 110, 36 + (j // 3) * 18, SPR_PALS[j])
        for i, m in enumerate(MON):
            blit(m, i * 26, 74, MON_PALS[i % 12])
        for i, m in enumerate(BOSS):
            blit(m, i * 34, 102, MON_PALS[[9, 4, 8, 11, 5][i]])
        Path(root, "build").mkdir(exist_ok=True)
        im.save(Path(root) / "build" / "ldv_art_preview.png")
    except Exception as e:
        print("preview skipped:", e)
    print(f"ldv_art: {len(METATILES)} metatiles, {len(SPR_TILES)} sprite tiles, {len(MON)} monsters, {len(BOSS)} bosses")


if __name__ == "__main__":
    emit()
