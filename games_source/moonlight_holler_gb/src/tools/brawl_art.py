"""Dirt Road Brawler 2 fighter art.

Every fighter is drawn from a jointed skeleton (hip, torso, head, two arms, two legs) posed with angles, so all
five fighters share one set of poses but keep their own build, head and colours.  A frame is 32x48 pixels:
15 sprites in 8x16 mode (5 columns x 3 rows).  Each 8x16 cell picks one of the fighter's three palettes
(head, top, legs).

Output
  bfx_<name>   POSES frames x 480 bytes (cells column by column, top half then bottom half of each 8x16 sprite)
  bfx_fx       effect sprites (sparks, projectiles, stars, dust), 16x16 each = 4 tiles
  src/scenes/brawl_gen.h   pose numbers, cell masks, palettes, where each blob is in ROM
Run through tools/make_assets.py.  `python3 tools/brawl_art.py` alone writes previews to art/preview/brawl_*.png
"""
from __future__ import annotations

import math
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
W, H = 40, 48
ANCHOR = 15  # hip x when facing right; the game draws the frame so this column sits on the fighter's x

# logical colours: 0 clear, 1 outline, 2 skin, 3 hair/hat, 4 shirt, 5 pants, 6 shoes (drawn as outline)
OUT, SKIN, HAIR, SHIRT, PANTS = 1, 2, 3, 4, 5
PALSETS = [(OUT, SKIN, HAIR), (OUT, SKIN, SHIRT), (OUT, SHIRT, PANTS), (OUT, PANTS, SKIN)]
# a frame may use only three of these four (three sprite palettes per fighter); the game loads the three a pose
# needs at the vertical blank in which that pose appears

POSES = ["IDLE0", "IDLE1", "WALK0", "WALK1", "CROUCH", "JUMP", "LP", "HP", "LK", "HK", "CLP", "CHP", "CLK",
         "CHK", "JP", "JK", "BLOCK", "CBLOCK", "HURT", "CHURT", "FALL", "DOWN", "SP1", "SP2", "SP3", "GRAB",
         "WIN", "RUN", "WIND", "DIZZY"]

# angles: arms/legs 0 = straight down, 90 = forward, 180 = up, negative = backward.  torso: 0 upright, + leans forward
# pose = torso, (back arm upper, fore), (front arm upper, fore), (back leg thigh, shin), (front leg thigh, shin), dx
P = {
    "IDLE0": (8, (40, 150), (60, 165), (-20, -12), (22, 8), 0),
    "IDLE1": (10, (42, 155), (62, 170), (-26, -8), (28, 4), 0),
    "WALK0": (10, (30, 140), (55, 160), (-30, -20), (30, 10), 0),
    "WALK1": (10, (45, 155), (65, 170), (8, -30), (-6, -6), 0),
    "CROUCH": (25, (45, 150), (70, 165), (-60, -170), (95, 5), 0),
    "JUMP": (15, (40, 120), (70, 150), (70, -40), (95, -10), 0),
    "LP": (12, (40, 150), (88, 90), (-22, -12), (24, 8), 0),
    "HP": (25, (92, 90), (40, 160), (-35, -25), (30, 15), 2),
    "LK": (-5, (30, 150), (60, 165), (-12, -10), (75, 40), 0),
    "HK": (-25, (10, 120), (40, 160), (-8, -8), (100, 95), 0),
    "CLP": (25, (45, 150), (90, 90), (-60, -170), (95, 5), 0),
    "CHP": (8, (20, 100), (165, 178), (-20, -15), (30, 10), 0),
    "CLK": (20, (45, 150), (70, 165), (-60, -170), (75, 80), 0),
    "CHK": (30, (60, 120), (80, 140), (-80, -175), (86, 92), 0),
    "JP": (20, (40, 120), (60, 62), (60, -50), (90, -10), 0),
    "JK": (-10, (20, 140), (60, 160), (30, -70), (62, 62), 0),
    "BLOCK": (-8, (70, 175), (55, 170), (-20, -15), (20, 10), -1),
    "CBLOCK": (15, (75, 175), (60, 172), (-60, -170), (95, 5), -1),
    "HURT": (-25, (-40, -10), (20, 70), (-14, -14), (18, 6), -2),
    "CHURT": (-5, (-30, 0), (20, 80), (-60, -170), (95, 5), -1),
    "FALL": (-50, (-120, -150), (150, 120), (40, 20), (60, 40), 3),
    "DOWN": (-60, (-70, -40), (40, 70), (80, 0), (110, 15), 4),
    "SP1": (15, (88, 92), (92, 88), (-35, -25), (35, 15), 0),
    "SP2": (8, (20, 90), (168, 178), (-15, -15), (60, 0), 0),
    "SP3": (35, (-30, 10), (60, 150), (-40, -60), (100, 0), 1),
    "GRAB": (12, (75, 60), (82, 55), (-25, -15), (28, 12), 0),
    "WIN": (2, (-30, 40), (172, 178), (-12, -8), (14, 6), 0),
    "RUN": (30, (-40, 40), (70, 150), (-45, -70), (55, -10), 1),
    "WIND": (-5, (40, 150), (-20, 110), (-25, -15), (25, 10), -1),
    "DIZZY": (22, (5, 15), (12, 25), (-12, -5), (14, 3), 0),
}

# per fighter overrides for the three special poses (and a few extras)
SPECIAL = {
    "duke": {"SP3": (20, (-50, -10), (90, 160), (-40, -60), (100, -5), 1)},  # flying knee
    "mae": {"SP3": (0, (-60, -10), (60, 170), (-72, -78), (72, 78), 4),     # spinning splits kick
            "SP2": (-20, (-30, 20), (40, 150), (-20, -20), (165, 175), 0)},  # rising swallow kick
    "bubba": {"SP2": (75, (80, 30), (90, 40), (120, -30), (130, -20), 2),  # barrel roll ball
              "SP3": (-20, (-50, -30), (-40, -20), (-30, -20), (30, 10), 0)},  # belly bump
    "lulu": {"SP2": (-55, (-80, -40), (60, 120), (-10, -30), (160, 172), 2),  # kite (flash) kick
             "SP3": (-40, (-60, -80), (40, 120), (-10, 60), (82, 86), 6)},  # sting slide
    "jim": {"SP1": (5, (40, 140), (150, 110), (-30, -20), (30, 10), 0),  # overhand jug toss
            "SP3": (40, (60, 40), (40, 30), (-40, -60), (50, 0), 1)},  # shoulder charge
}

FIGHTERS = [
    # name, scale, torso width, limb, head r, belly, hair style, short sleeves, colours (skin, hair, shirt, pants)
    dict(name="duke", label="Duke", scale=1.0, tw=8, limb=2.0, head=4.6, belly=0, style="hat", sleeves=False,
         pal=[(31, 21, 15), (30, 26, 8), (26, 6, 4), (6, 10, 24)], alt=[(31, 21, 15), (30, 26, 8), (6, 18, 26), (20, 6, 4)]),
    dict(name="mae", label="Mae", scale=0.93, tw=7, limb=1.8, head=4.5, belly=0, style="ponytail", sleeves=True,
         pal=[(31, 22, 16), (22, 9, 3), (6, 22, 8), (16, 9, 4)], alt=[(31, 22, 16), (10, 8, 6), (26, 8, 20), (8, 8, 18)]),
    dict(name="bubba", label="Bubba", scale=1.0, tw=11, limb=2.6, head=4.8, belly=2, style="beard", sleeves=True,
         pal=[(28, 18, 12), (14, 8, 3), (29, 29, 27), (10, 14, 6)], alt=[(28, 18, 12), (24, 12, 4), (30, 24, 10), (14, 6, 14)]),
    dict(name="lulu", label="Lulu", scale=0.98, tw=7, limb=1.9, head=4.5, belly=0, style="pigtails", sleeves=True,
         pal=[(25, 16, 11), (31, 28, 10), (31, 22, 2), (8, 8, 16)], alt=[(25, 16, 11), (31, 14, 22), (8, 24, 24), (16, 4, 10)]),
    dict(name="jim", label="Big Jim", scale=1.0, tw=10, limb=2.3, head=4.7, belly=0, style="tophat", sleeves=False,
         pal=[(27, 18, 13), (6, 6, 8), (14, 6, 18), (8, 8, 10)], alt=[(27, 18, 13), (24, 4, 4), (6, 14, 6), (12, 10, 8)]),
]
OUTLINE_RGB = (3, 2, 4)


class Layer:
    def __init__(self):
        self.px = {}

    def capsule(self, a, b, r, col):
        x0, y0 = a
        x1, y1 = b
        dx, dy = x1 - x0, y1 - y0
        ll = dx * dx + dy * dy or 1e-6
        for y in range(int(min(y0, y1) - r - 1), int(max(y0, y1) + r + 2)):
            for x in range(int(min(x0, x1) - r - 1), int(max(x0, x1) + r + 2)):
                cx, cy = x + 0.5, y + 0.5
                t = max(0.0, min(1.0, ((cx - x0) * dx + (cy - y0) * dy) / ll))
                ex, ey = x0 + t * dx - cx, y0 + t * dy - cy
                if ex * ex + ey * ey <= r * r:
                    self.px[(x, y)] = col

    def disc(self, c, r, col):
        self.capsule(c, c, r, col)

    def setp(self, x, y, col):
        self.px[(int(x), int(y))] = col


def vec(angle, length):
    a = math.radians(angle)
    return math.sin(a) * length, math.cos(a) * length


def draw_fighter(f, pose_name):
    pose = SPECIAL.get(f["name"], {}).get(pose_name, P[pose_name])
    torso, barm, farm, bleg, fleg, dx = pose
    s = f["scale"]
    thigh, shin, ua, fa, tl = 9 * s, 9 * s, 6.5 * s, 6.5 * s, 12.5 * s
    limb = f["limb"]
    hip = (0.0, 0.0)
    ta = math.radians(torso)
    neck = (hip[0] + math.sin(ta) * tl, hip[1] - math.cos(ta) * tl)
    shoulder = (neck[0] - math.sin(ta) * 1.5, neck[1] + math.cos(ta) * 1.5)
    head_c = (neck[0] + math.sin(ta) * (f["head"] + 0.5), neck[1] - math.cos(ta) * (f["head"] + 0.5))

    def limb_pts(base, a1, l1, a2, l2):
        k = (base[0] + vec(a1, l1)[0], base[1] + vec(a1, l1)[1])
        e = (k[0] + vec(a2, l2)[0], k[1] + vec(a2, l2)[1])
        return k, e

    layers = []

    def arm(a):
        L = Layer()
        el, hand = limb_pts(shoulder, a[0], ua, a[1], fa)
        L.capsule(shoulder, el, limb, SKIN if f["sleeves"] else SHIRT)
        if f["sleeves"]:
            L.capsule(shoulder, ((shoulder[0] * 2 + el[0]) / 3, (shoulder[1] * 2 + el[1]) / 3), limb + 0.3, SHIRT)
        L.capsule(el, hand, limb * 0.9, SKIN)
        L.disc(hand, limb + 0.6, SKIN)
        return L

    def leg(a):
        L = Layer()
        kn, ank = limb_pts(hip, a[0], thigh, a[1], shin)
        L.capsule(hip, kn, limb + 0.7, PANTS)
        L.capsule(kn, ank, limb + 0.3, PANTS if f["name"] != "mae" else SKIN)
        # foot points forward, perpendicular-ish to the shin
        fdir = a[1] + 90
        toe = (ank[0] + vec(fdir, 3.2)[0], ank[1] + vec(fdir, 3.2)[1])
        L.capsule(ank, toe, 1.6, OUT)
        return L

    def body():
        L = Layer()
        L.capsule(hip, neck, f["tw"] / 2, SHIRT)
        if f["belly"]:
            mid = ((hip[0] + neck[0]) / 2 + math.cos(ta) * 2, (hip[1] + neck[1]) / 2 + math.sin(ta) * 2)
            L.disc(mid, f["tw"] / 2 + f["belly"], SHIRT)
        L.disc(hip, f["tw"] / 2 + 0.3, PANTS)
        if f["style"] == "beard":  # overalls straps
            L.capsule(hip, ((hip[0] + neck[0]) / 2, (hip[1] + neck[1]) / 2), f["tw"] / 2 - 0.5, PANTS)
        if f["name"] == "jim":  # long coat tails
            L.capsule(hip, (hip[0] - 4, hip[1] + 7), 2.5, SHIRT)
        # belt
        bx, by = hip[0] + math.sin(ta) * 2.5, hip[1] - math.cos(ta) * 2.5
        for t in range(-4, 5):
            L.setp(bx + math.cos(ta) * t * 0.9, by + math.sin(ta) * t * 0.9, OUT)
        return L

    def head():
        L = Layer()
        r = f["head"]
        hx, hy = head_c
        L.disc(head_c, r, SKIN)
        st = f["style"]
        if st == "hat":
            L.capsule((hx - r - 2.5, hy - r + 1.5), (hx + r + 2.5, hy - r + 1.5), 1.1, HAIR)
            L.capsule((hx - r + 1.5, hy - r - 0.8), (hx + r - 1.5, hy - r - 0.8), 1.8, HAIR)
            L.setp(hx - 1, hy - r - 0.5, OUT)
        elif st == "tophat":
            L.capsule((hx - r - 2, hy - r + 1.5), (hx + r + 2, hy - r + 1.5), 0.9, HAIR)
            for y in range(int(hy - r - 4), int(hy - r + 1)):
                for x in range(int(hx - r + 1), int(hx + r)):
                    L.setp(x, y, HAIR)
        elif st == "ponytail":
            L.capsule((hx - r + 1, hy - r + 1), (hx + r - 1, hy - r + 1), 1.6, HAIR)
            L.capsule((hx - r + 0.5, hy - 1), (hx - r + 0.5, hy - r + 1), 1.6, HAIR)
            L.capsule((hx - r - 1, hy - r + 2), (hx - r - 4, hy + 3), 1.6, HAIR)
        elif st == "pigtails":
            L.capsule((hx - r + 1, hy - r + 1), (hx + r - 1, hy - r + 1), 1.5, HAIR)
            L.disc((hx - r - 1.5, hy - 0.5), 2.0, HAIR)
            L.disc((hx + r - 0.5, hy - r + 0.5), 1.6, HAIR)
        elif st == "beard":
            L.capsule((hx - 1, hy + r - 1.5), (hx + r - 1, hy + 1), 2.0, HAIR)
            L.capsule((hx - r + 1, hy - r + 2), (hx - r + 1, hy), 1.0, HAIR)
        # eye and brow on the facing side
        ex = hx + r * 0.45 * (1 if True else -1)
        L.setp(ex, hy - 0.5, OUT)
        if st in ("beard", "tophat"):
            L.setp(ex - 1, hy - 1.5, OUT)
        return L

    layers = [arm(barm), leg(bleg), body(), head(), leg(fleg), arm(farm)]
    # composite: part edges that land on body pixels become outline so overlaps stay readable
    canvas = {}
    for L in layers:
        pts = L.px
        for (x, y), c in pts.items():
            edge = any((x + ax, y + ay) not in pts for ax, ay in ((1, 0), (-1, 0), (0, 1), (0, -1)))
            if edge and (x, y) in canvas and canvas[(x, y)] != OUT and c != OUT:
                canvas[(x, y)] = OUT
            else:
                canvas[(x, y)] = c
    # silhouette outline
    filled = set(canvas)
    for (x, y) in list(filled):
        for ax, ay in ((1, 0), (-1, 0), (0, 1), (0, -1)):
            q = (x + ax, y + ay)
            if q not in filled:
                canvas.setdefault(q, OUT)
    # place: lowest pixel on the bottom row, hip on the anchor column
    maxy = max(y for _, y in canvas)
    minx = min(x for x, _ in canvas)
    maxx = max(x for x, _ in canvas)
    ox, oy = ANCHOR + dx, H - 1 - maxy
    if minx + ox < 0:  # slide the frame so nothing hangs off the left edge (knockback poses mostly)
        ox = -minx
    if maxx + ox > W - 1:
        ox = max(-minx, W - 1 - maxx)
    grid = [[0] * W for _ in range(H)]
    clipped = 0
    for (x, y), c in canvas.items():
        gx, gy = x + ox, y + oy
        if 0 <= gx < W and 0 <= gy < H:
            grid[gy][gx] = c
        else:
            clipped += 1
            if gy < 0:
                clipped += 1000
    return grid, clipped


def lum(c):
    r, g, b = c
    return r * 3 + g * 6 + b


def fighter_rgb(f, alt=False):
    skin, hair, shirt, pants = f["alt"] if alt else f["pal"]
    return {OUT: OUTLINE_RGB, SKIN: skin, HAIR: hair, SHIRT: shirt, PANTS: pants}


def cells(grid, rgb):
    """Splits a frame into 15 8x16 cells; returns tile bytes, used mask, palette slot per cell (0-2), the palette
    left out of the four (0-3)."""
    from gbasset import tile_2bpp
    cellpx = []
    used = 0
    for cx in range(5):
        for cy in range(3):
            px = [grid[cy * 16 + y][cx * 8 + x] for y in range(16) for x in range(8)]
            if any(px):
                used |= 1 << (cx * 3 + cy)
            cellpx.append(px)

    def cost(px, ps):
        return sum(1 for p in px if p and p not in ps)

    best = None
    for missing in range(4):
        trio = [i for i in range(4) if i != missing]
        total = sum(min(cost(px, PALSETS[t]) for t in trio) for px in cellpx)
        if best is None or total < best[0]:
            best = (total, missing, trio)
    _, missing, trio = best
    data = bytearray()
    palsel = []
    for px in cellpx:
        slot = min(range(3), key=lambda k: cost(px, PALSETS[trio[k]]))
        ps = PALSETS[trio[slot]]
        palsel.append(slot)
        rows = []
        for y in range(16):
            row = ""
            for x in range(8):
                p = px[y * 8 + x]
                if not p:
                    row += "0"
                elif p in ps:
                    row += str(ps.index(p) + 1)
                else:
                    tgt = lum(rgb[p])
                    k = min(range(1, 3), key=lambda i: abs(lum(rgb[ps[i]]) - tgt))
                    row += str(k + 1)
            rows.append(row)
        data += tile_2bpp(rows[:8]) + tile_2bpp(rows[8:])
    return bytes(data), used, palsel, missing


# ---------- effects: 16x16 sprites, colours 1..3 of the effect palette ----------
def fx_art():
    """Returns {name: 16 rows of 16 chars}.  Sparks/stars/dust use the spark palette (1 white, 2 yellow, 3 red);
    projectiles use their owner's head palette (1 outline, 2 skin, 3 hair)."""
    out = {}

    def blank():
        return [[0] * 16 for _ in range(16)]

    def put(g, x, y, c):
        if 0 <= x < 16 and 0 <= y < 16:
            g[y][x] = c

    def star(g, cx, cy, r, c, spikes=8, inner=0.4):
        for y in range(16):
            for x in range(16):
                ax, ay = x + 0.5 - cx, y + 0.5 - cy
                d = math.hypot(ax, ay)
                a = math.atan2(ay, ax)
                rr = r * (inner + (1 - inner) * abs(math.cos(a * spikes / 2)) ** 3)
                if d <= rr:
                    g[y][x] = c

    g = blank(); star(g, 8, 8, 8, 3); star(g, 8, 8, 6, 2, inner=0.5); star(g, 8, 8, 3, 1, inner=0.8); out["hit0"] = g
    g = blank(); star(g, 8, 8, 7.5, 3, spikes=6, inner=0.25); star(g, 8, 8, 4.5, 2, spikes=6, inner=0.4); out["hit1"] = g
    g = blank()
    for y in range(16):
        for x in range(16):
            d = math.hypot(x + 0.5 - 8, y + 0.5 - 8)
            if 5.5 <= d <= 7.5:
                g[y][x] = 1
            elif 3.5 <= d < 5.5 and (x + y) % 2 == 0:
                g[y][x] = 2
    out["block"] = g
    for n in range(2):
        g = blank()
        for k in range(3):
            a = (k * 120 + n * 60) * math.pi / 180
            cx, cy = 8 + math.cos(a) * 6, 6 + math.sin(a) * 2.5
            star(g, cx, cy, 2.6, 2, spikes=5, inner=0.5)
            put(g, int(cx), int(cy), 1)
        out[f"stars{n}"] = g
    g = blank()
    for (cx, cy, r) in ((5, 11, 3.5), (10, 10, 4), (8, 7, 2.5)):
        for y in range(16):
            for x in range(16):
                if math.hypot(x + 0.5 - cx, y + 0.5 - cy) <= r:
                    g[y][x] = 1 if y < cy else 2
    out["dust"] = g
    # shadow: a flat dark ellipse in the bottom rows (colour 3 of the misc palette)
    g = blank()
    for y in range(12, 16):
        for x in range(16):
            if ((x + 0.5 - 8) / 8) ** 2 + ((y + 0.5 - 14) / 2) ** 2 <= 1:
                g[y][x] = 3
    out["shadow"] = g
    # projectiles (owner palette: 1 outline, 2 skin, 3 hair)
    for n in range(2):
        g = blank()  # corn cob: yellow kernels (hair colour) in a husk outline, spinning
        for y in range(16):
            for x in range(16):
                ax, ay = x + 0.5 - 8, y + 0.5 - 8
                if n:
                    ax, ay = (ax - ay) * 0.7071, (ax + ay) * 0.7071
                if (ax / 7) ** 2 + (ay / 3.6) ** 2 <= 1:
                    g[y][x] = 3 if (int(ax + 8) + int(ay + 8)) % 3 else 2
                elif (ax / 8) ** 2 + (ay / 4.6) ** 2 <= 1:
                    g[y][x] = 1
        out[f"corn{n}"] = g
        g = blank()  # bee: striped body, wings flap
        for y in range(16):
            for x in range(16):
                ax, ay = x + 0.5 - 8, y + 0.5 - 9
                if (ax / 6) ** 2 + (ay / 4) ** 2 <= 1:
                    g[y][x] = 1 if int(ax + 8) % 4 < 2 else 3
        for y in range(16):
            for x in range(16):
                wy = 4 if n == 0 else 6
                if ((x + 0.5 - 7) / 3) ** 2 + ((y + 0.5 - wy) / 2.4) ** 2 <= 1 and not g[y][x]:
                    g[y][x] = 2
        put(g, 13, 8, 2); put(g, 14, 9, 1)
        out[f"bee{n}"] = g
        g = blank()  # moonshine jug, tumbling
        for y in range(16):
            for x in range(16):
                ax, ay = x + 0.5 - 8, y + 0.5 - 9
                if n:
                    ax, ay = -ay, ax
                if (ax / 6) ** 2 + (ay / 5.5) ** 2 <= 1:
                    g[y][x] = 2 if ay > -2 else 3
                elif abs(ax) <= 2 and -9 <= ay <= -4:
                    g[y][x] = 1
        out[f"jug{n}"] = g
        g = blank()  # harvest moon (super projectile)
        for y in range(16):
            for x in range(16):
                d = math.hypot(x + 0.5 - 8, y + 0.5 - 8)
                if d <= 7.5:
                    g[y][x] = 1 if d > 6.5 else (2 if (x + y + n) % 5 == 0 else 3)
        out[f"moon{n}"] = g
    return out


FX_ORDER = ["hit0", "hit1", "block", "stars0", "stars1", "dust", "shadow", "corn0", "corn1", "bee0", "bee1",
            "jug0", "jug1", "moon0", "moon1"]


def fx_blob():
    from gbasset import tile_2bpp
    art = fx_art()
    data = bytearray()
    for name in FX_ORDER:
        g = art[name]
        for cx in range(2):
            rows = ["".join(str(g[y][cx * 8 + x]) for x in range(8)) for y in range(16)]
            data += tile_2bpp(rows[:8]) + tile_2bpp(rows[8:])
    return bytes(data)


def build():
    """Returns ({blob name: bytes}, per-fighter info) for make_assets to pack."""
    blobs, info = {}, []
    for f in FIGHTERS:
        rgb = fighter_rgb(f)
        data = bytearray()
        masks = []
        for pname in POSES:
            grid, _clip = draw_fighter(f, pname)
            tiles, used, palsel, missing = cells(grid, rgb)
            data += tiles
            masks.append((used, palsel, missing))
        blobs["bfx_" + f["name"]] = bytes(data)
        info.append(masks)
    blobs["bfx_fx"] = fx_blob()
    return blobs, info


def header(items, info):
    from gbasset import rgb15
    lines = ["/* generated by tools/brawl_art.py - Dirt Road Brawler 2 fighter art */\n",
             "#ifndef BRAWL_GEN_H\n#define BRAWL_GEN_H\n",
             f"#define BF_KINDS {len(FIGHTERS)}\n#define BF_POSES {len(POSES)}\n#define BF_FRAME_BYTES 480\n"]
    for i, p in enumerate(POSES):
        lines.append(f"#define PO_{p} {i}\n")
    for i, n in enumerate(FX_ORDER):
        lines.append(f"#define FX_{n.upper()} {i * 4}\n")
    lines.append(f"#define FX_TILES {len(FX_ORDER) * 4}\n")
    bank, addr, _ = items["bfx_fx"]
    lines.append(f"#define BFX_FX_BANK {bank}\n#define BFX_FX_ADDR 0x{addr:04X}\n")
    lines.append("#ifdef BRAWL_GEN_DATA\n")
    lines.append("static const uint8_t bfx_bank[BF_KINDS] = {" + ", ".join(str(items['bfx_' + f['name']][0]) for f in FIGHTERS) + "};\n")
    lines.append("static const uint16_t bfx_addr[BF_KINDS] = {" + ", ".join(f"0x{items['bfx_' + f['name']][1]:04X}" for f in FIGHTERS) + "};\n")
    # used mask: 12 bits; palette select: 2 bits per cell packed in 4 bytes
    used = []
    pals = []
    for masks in info:
        for u, ps, missing in masks:
            used.append(u)
            v = missing << 30
            for i, p in enumerate(ps):
                v |= p << (i * 2)
            pals += [v & 0xFF, (v >> 8) & 0xFF, (v >> 16) & 0xFF, (v >> 24) & 0xFF]
    lines.append("static const uint16_t bfx_used[BF_KINDS * BF_POSES] = {" + ", ".join(f"0x{u:04X}" for u in used) + "};\n")
    lines.append("static const uint8_t bfx_pal[BF_KINDS * BF_POSES * 4] = {" + ", ".join(str(v) for v in pals) + "};\n")
    lines.append("#endif\n#ifdef BRAWL_GEN_PAL\n")
    vals = []
    for f in FIGHTERS:
        for alt in (False, True):
            rgb = fighter_rgb(f, alt)
            for ps in PALSETS:
                vals += [rgb15(0, 0, 0)] + [rgb15(*rgb[c]) for c in ps]
    lines.append("static const palette_color_t bf_pals[BF_KINDS * 2 * 16] = {" + ", ".join(f"0x{v:04X}" for v in vals) + "};\n")
    lines.append("static const char *const bf_names[BF_KINDS] = {" + ", ".join(f'"{f["label"]}"' for f in FIGHTERS) + "};\n")
    lines.append("#endif\n#endif\n")
    (ROOT / "src" / "scenes" / "brawl_gen.h").write_text("".join(lines), encoding="utf-8")


def preview():
    from PIL import Image
    out = ROOT / "art" / "preview"
    out.mkdir(parents=True, exist_ok=True)
    sc = 4
    for alt in (False, True):
        img = Image.new("RGB", (len(POSES) * (W + 2) * sc, len(FIGHTERS) * (H + 2) * sc), (120, 170, 220))
        for fi, f in enumerate(FIGHTERS):
            rgb = fighter_rgb(f, alt)
            for pi, pn in enumerate(POSES):
                grid, clip = draw_fighter(f, pn)
                for y in range(H):
                    for x in range(W):
                        c = grid[y][x]
                        if c:
                            col = tuple(v * 8 for v in rgb[c])
                            for yy in range(sc):
                                for xx in range(sc):
                                    img.putpixel(((pi * (W + 2) + x) * sc + xx, (fi * (H + 2) + y) * sc + yy), col)
                if clip:
                    print(f"{f['name']} {pn}: {clip} px clipped")
        img.save(out / f"brawl_fighters{'_alt' if alt else ''}.png")
    art = fx_art()
    img = Image.new("RGB", (len(FX_ORDER) * 18 * sc, 18 * sc), (120, 170, 220))
    cols = {1: (250, 250, 250), 2: (250, 220, 40), 3: (240, 50, 30)}
    for i, n in enumerate(FX_ORDER):
        for y in range(16):
            for x in range(16):
                c = art[n][y][x]
                if c:
                    for yy in range(sc):
                        for xx in range(sc):
                            img.putpixel(((i * 18 + x) * sc + xx, (y) * sc + yy), cols[c])
    img.save(out / "brawl_fx.png")


if __name__ == "__main__":
    import sys
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    preview()


def gb_preview(path="/tmp/gbprev.png", sc=3):
    """What the cartridge will actually show: each 8x16 cell limited to its chosen palette."""
    import sys
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from PIL import Image
    img = Image.new("RGB", (len(POSES) * (W + 2) * sc, len(FIGHTERS) * (H + 2) * sc), (120, 170, 220))
    for fi, f in enumerate(FIGHTERS):
        rgb = fighter_rgb(f)
        for pi, pn in enumerate(POSES):
            grid, _ = draw_fighter(f, pn)
            data, used, palsel, missing = cells(grid, rgb)
            trio = [i for i in range(4) if i != missing]
            for c in range(15):
                cx, cy = c // 3, c % 3
                ps = PALSETS[trio[palsel[c]]]
                t = data[c * 32:(c + 1) * 32]
                for y in range(16):
                    lo, hi = t[y * 2], t[y * 2 + 1]
                    for x in range(8):
                        v = ((lo >> (7 - x)) & 1) | (((hi >> (7 - x)) & 1) << 1)
                        if v:
                            col = tuple(k * 8 for k in rgb[ps[v - 1]])
                            for yy in range(sc):
                                for xx in range(sc):
                                    img.putpixel(((pi * (W + 2) + cx * 8 + x) * sc + xx, (fi * (H + 2) + cy * 16 + y) * sc + yy), col)
    img.save(path)
