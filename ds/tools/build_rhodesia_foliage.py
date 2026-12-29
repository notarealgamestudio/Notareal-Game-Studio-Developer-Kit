#!/usr/bin/env python3
"""Battle for Rhodesia: pre-rendered foliage cut-out sprites.

Draws original acacia tree, thorn-bush and combat-knife cut-outs (4x supersampled, flat shaded palette),
keys out the background to palette index 0, and writes both the source PNGs
(ds/artifacts/battle_for_rhodesia/source_art/fol_*.png) and the C header used by the DS engine
(ds/engine/world3d/source/foliage_art.h). 16-colour PT textures: colour 0 is clear.
"""
import os, math, random
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, 'ds', 'artifacts', 'battle_for_rhodesia', 'source_art')
HDR = os.path.join(ROOT, 'ds', 'engine', 'world3d', 'source', 'foliage_art.h')

# palette index 1..15 (RGB 0..255): trunk browns, leaf greens from deep shade to sunlit, dry tips
TREE_PAL = [
    (22, 14, 8),      # 1 deep trunk shade
    (72, 48, 26),     # 2 trunk lit
    (34, 42, 18),     # 3 deepest leaf shade
    (50, 68, 28),     # 4 dark leaf
    (78, 100, 40),    # 5 mid leaf
    (106, 126, 52),   # 6 light leaf
    (142, 150, 68),   # 7 sunlit highlight
    (120, 104, 52),   # 8 dry leaf edge
    (44, 38, 18),     # 9 twig olive
    (12, 16, 8),      # 10 near-black gap
    (174, 160, 86),   # 11 pale sun rim
    (62, 52, 28),     # 12 branch mid
    (24, 30, 14),     # 13 under-canopy shadow
    (92, 80, 40),     # 14 dry branch
    (122, 66, 38),    # 15 warm trunk highlight
]
BUSH_PAL = [
    (20, 16, 8),      # 1 deep shade
    (42, 54, 22),     # 2 dark leaf
    (64, 86, 34),     # 3 mid leaf
    (90, 112, 46),    # 4 light leaf
    (126, 138, 62),   # 5 sunlit leaf
    (160, 154, 82),   # 6 top highlight
    (96, 82, 42),     # 7 dry twig
    (66, 52, 28),     # 8 thorn branch
    (12, 14, 7),      # 9 gap
    (110, 92, 46),    # 10 dry grass
    (140, 118, 66),   # 11 dry tip
    (30, 38, 16),     # 12 underside
    (76, 58, 32),     # 13 branch lit
    (104, 122, 54),   # 14 rim
    (52, 72, 30),     # 15 deep mid
]

KNIFE_PAL = [
    (16, 18, 20),     # 1 steel deep shade
    (46, 52, 58),     # 2 steel dark
    (92, 100, 108),   # 3 steel mid
    (150, 158, 166),  # 4 steel light
    (220, 226, 232),  # 5 steel edge highlight
    (70, 46, 28),     # 6 glove dark
    (112, 78, 48),    # 7 glove mid
    (150, 110, 70),   # 8 glove lit
    (52, 58, 34),     # 9 sleeve dark
    (84, 96, 54),     # 10 sleeve mid
    (112, 124, 72),   # 11 sleeve lit
    (36, 26, 16),     # 12 guard / grip shade
    (74, 54, 30),     # 13 grip leather
    (120, 92, 54),    # 14 grip highlight
    (190, 196, 200),  # 15 glint
]


def col(pal, i):
    r, g, b = pal[i - 1]
    return (r, g, b, 255)


def ellipse(d, cx, cy, rx, ry, c):
    d.ellipse([cx - rx, cy - ry, cx + rx, cy + ry], fill=c)


def cluster(d, pal, cx, cy, rx, ry, layers, rnd, holes=True):
    """Leaf clump: dark base, mid body, top-left highlight, a few sky gaps."""
    ellipse(d, cx, cy + ry * 0.18, rx, ry, col(pal, layers[0]))
    for _ in range(5):
        a = rnd.uniform(0, 6.283); rr = rnd.uniform(0.15, 0.5)
        ex, ey = cx + math.cos(a) * rx * rr, cy + math.sin(a) * ry * rr * 0.6
        ellipse(d, ex, ey + ry * 0.05, rx * rnd.uniform(0.42, 0.62), ry * rnd.uniform(0.55, 0.8), col(pal, layers[0]))
    ellipse(d, cx - rx * 0.10, cy - ry * 0.05, rx * 0.86, ry * 0.78, col(pal, layers[1]))
    for _ in range(7):
        a = rnd.uniform(0, 6.283); rr = rnd.uniform(0.1, 0.55)
        ex, ey = cx + math.cos(a) * rx * rr - rx * 0.12, cy + math.sin(a) * ry * rr * 0.55 - ry * 0.12
        ellipse(d, ex, ey, rx * rnd.uniform(0.22, 0.40), ry * rnd.uniform(0.32, 0.5), col(pal, layers[1]))
    ellipse(d, cx - rx * 0.24, cy - ry * 0.28, rx * 0.52, ry * 0.48, col(pal, layers[2]))
    for _ in range(4):
        ex = cx - rx * rnd.uniform(0.15, 0.6); ey = cy - ry * rnd.uniform(0.2, 0.5)
        ellipse(d, ex, ey, rx * rnd.uniform(0.14, 0.26), ry * rnd.uniform(0.2, 0.32), col(pal, layers[2]))
    if len(layers) > 3:
        ellipse(d, cx - rx * 0.34, cy - ry * 0.42, rx * 0.26, ry * 0.24, col(pal, layers[3]))
        for _ in range(3):
            ex = cx - rx * rnd.uniform(0.2, 0.6); ey = cy - ry * rnd.uniform(0.32, 0.55)
            ellipse(d, ex, ey, rx * rnd.uniform(0.08, 0.15), ry * rnd.uniform(0.12, 0.2), col(pal, layers[3]))
    if holes:
        for _ in range(3):
            a = rnd.uniform(0, 6.283); rr = rnd.uniform(0.3, 0.72)
            ex, ey = cx + math.cos(a) * rx * rr, cy + math.sin(a) * ry * rr * 0.55
            ellipse(d, ex, ey, rx * rnd.uniform(0.10, 0.20), ry * rnd.uniform(0.16, 0.28), None)


def draw_tree():
    """Acacia: leaning trunk, three forks and a layered umbrella canopy (64x96 logical, 4x drawn)."""
    S = 4
    W, H = 64 * S, 96 * S
    pal = TREE_PAL
    img = Image.new('RGBA', (W, H), (255, 0, 255, 0))
    d = ImageDraw.Draw(img)
    rnd = random.Random(11)

    def trunk_pt(pts, w0, w1, c0, c1):
        """Tapered trunk segment as a polygon with a lit strip on the left."""
        (x0, y0), (x1, y1) = pts
        dx, dy = x1 - x0, y1 - y0
        L = math.hypot(dx, dy) or 1
        nx, ny = -dy / L, dx / L
        p = [(x0 + nx * w0, y0 + ny * w0), (x1 + nx * w1, y1 + ny * w1), (x1 - nx * w1, y1 - ny * w1), (x0 - nx * w0, y0 - ny * w0)]
        d.polygon(p, fill=col(pal, c0))
        q = [(x0 + nx * w0, y0 + ny * w0), (x1 + nx * w1, y1 + ny * w1), (x1 + nx * w1 * 0.2, y1 + ny * w1 * 0.2), (x0 + nx * w0 * 0.2, y0 + ny * w0 * 0.2)]
        d.polygon(q, fill=col(pal, c1))

    # main trunk (logical coords scaled)
    def T(x, y): return (x * S, y * S)
    trunk_pt((T(31, 96), T(34, 70)), 4.8 * S, 3.4 * S, 1, 2)
    trunk_pt((T(34, 70), T(37, 52)), 3.4 * S, 2.6 * S, 1, 2)
    # root flare
    ellipse(d, 31 * S, 95 * S, 7.0 * S, 2.6 * S, col(pal, 1))
    ellipse(d, 30 * S, 95 * S, 3.2 * S, 1.4 * S, col(pal, 2))
    # forks
    trunk_pt((T(37, 54), T(19, 42)), 2.4 * S, 1.2 * S, 9, 12)
    trunk_pt((T(37, 54), T(50, 40)), 2.4 * S, 1.2 * S, 9, 12)
    trunk_pt((T(37, 52), T(34, 36)), 2.2 * S, 1.1 * S, 9, 12)
    trunk_pt((T(27, 48), T(24, 40)), 1.3 * S, 0.8 * S, 12, 14)
    trunk_pt((T(45, 46), T(48, 38)), 1.2 * S, 0.7 * S, 12, 14)

    # canopy: back dark row first, then main umbrella, then lit top clusters
    dark = [3, 3, 4, 3]
    mid = [3, 4, 5, 6]
    lit = [4, 5, 6, 7]
    for (cx, cy, rx, ry) in [(30, 30, 27, 8), (14, 31, 12, 6), (49, 29, 13, 6), (25, 23, 19, 7), (41, 21, 16, 6), (34, 14, 13, 5)]:
        cluster(d, pal, cx * S, cy * S, rx * S, ry * S, dark, rnd, holes=False)
    # shadow band under the canopy
    ellipse(d, 32 * S, 36.5 * S, 20 * S, 4.0 * S, col(pal, 13))
    for (cx, cy, rx, ry) in [(29, 27, 25, 7.5), (13, 28.5, 11, 5.5), (50, 26.5, 12, 5.5), (23, 20, 17, 6), (42, 18, 14, 5), (33, 11.5, 11, 4.2)]:
        cluster(d, pal, cx * S, cy * S, rx * S, ry * S, mid, rnd)
    for (cx, cy, rx, ry) in [(26, 23, 15, 4.6), (45, 20.5, 10, 4.0), (15, 25.5, 7, 3.4), (35, 13, 8.5, 3.0)]:
        cluster(d, pal, cx * S, cy * S, rx * S, ry * S, lit, rnd, holes=False)
    # a few dry twigs poking through the canopy edge and warm rim spots
    for (x0, y0, x1, y1) in [(8, 34, 2, 38), (56, 32, 62, 36), (30, 8, 27, 2), (43, 9, 46, 3)]:
        d.line([x0 * S, y0 * S, x1 * S, y1 * S], fill=col(pal, 14), width=int(1.2 * S))
    for _ in range(26):
        a = rnd.uniform(0.4, 5.9); rr = rnd.uniform(0.3, 0.86)
        ex = 30 + math.cos(a) * 24 * rr; ey = 24 + math.sin(a) * 11 * rr
        if ey < 30:
            ellipse(d, ex * S, ey * S, rnd.uniform(1.0, 2.2) * S, rnd.uniform(0.7, 1.4) * S, col(pal, rnd.choice([7, 11])))
    return img, pal


def draw_bush():
    """Thorn bush: three low clumps with twig gaps and dry tips (64x64 logical)."""
    S = 4
    W, H = 64 * S, 64 * S
    pal = BUSH_PAL
    img = Image.new('RGBA', (W, H), (255, 0, 255, 0))
    d = ImageDraw.Draw(img)
    rnd = random.Random(23)
    # ground shadow tuft
    ellipse(d, 32 * S, 58 * S, 24 * S, 4.0 * S, col(pal, 12))
    # back dark clumps
    for (cx, cy, rx, ry) in [(24, 42, 16, 10), (43, 43, 15, 10), (33, 34, 16, 11), (16, 48, 10, 6), (50, 49, 10, 6)]:
        cluster(d, pal, cx * S, cy * S, rx * S, ry * S, [2, 2, 15, None][:3], rnd, holes=False)
    # mid clumps
    for (cx, cy, rx, ry) in [(25, 40, 14, 8.5), (42, 40, 13, 8.5), (33, 32, 15, 9)]:
        cluster(d, pal, cx * S, cy * S, rx * S, ry * S, [2, 3, 4, 5], rnd)
    # top lit lobes
    for (cx, cy, rx, ry) in [(27, 36, 9, 5.2), (40, 34, 9, 5.2), (33, 26, 10, 5.4), (17, 45, 5.5, 3.4), (50, 45, 5.5, 3.4)]:
        cluster(d, pal, cx * S, cy * S, rx * S, ry * S, [3, 4, 5, 6], rnd, holes=False)
    # twigs and dry grass tips
    for (x0, y0, x1, y1) in [(12, 56, 8, 40), (20, 57, 17, 44), (33, 56, 31, 42), (46, 57, 49, 43), (54, 56, 58, 41), (28, 56, 25, 46), (38, 56, 41, 45)]:
        d.line([x0 * S, y0 * S, x1 * S, y1 * S], fill=col(pal, 8), width=int(1.0 * S))
        d.ellipse([x1 * S - 1.6 * S, y1 * S - 1.2 * S, x1 * S + 1.6 * S, y1 * S + 1.2 * S], fill=col(pal, rnd.choice([10, 11])))
    for _ in range(18):
        a = rnd.uniform(0.3, 5.9); rr = rnd.uniform(0.25, 0.85)
        ex = 32 + math.cos(a) * 22 * rr; ey = 34 + math.sin(a) * 12 * rr
        if ey < 44:
            ellipse(d, ex * S, ey * S, rnd.uniform(0.9, 1.8) * S, rnd.uniform(0.6, 1.2) * S, col(pal, rnd.choice([5, 6, 14])))
    return img, pal


def draw_knife():
    """Combat knife in a gloved hand with an olive sleeve (64x64 logical, blade up-left)."""
    S = 4
    W, H = 64 * S, 64 * S
    pal = KNIFE_PAL
    img = Image.new('RGBA', (W, H), (255, 0, 255, 0))
    d = ImageDraw.Draw(img)
    P = lambda i: col(pal, i)
    # olive sleeve / forearm from the bottom-right corner
    d.polygon([(64 * S, 40 * S), (64 * S, 64 * S), (40 * S, 64 * S), (44 * S, 52 * S)], fill=P(10))
    d.polygon([(64 * S, 40 * S), (64 * S, 48 * S), (47 * S, 57 * S), (44 * S, 52 * S)], fill=P(11))
    d.polygon([(40 * S, 64 * S), (46 * S, 64 * S), (49 * S, 56 * S), (44 * S, 52 * S)], fill=P(9))
    # blade pointing up-left with a clipped point and bright cutting edge
    d.polygon([(28 * S, 34 * S), (10 * S, 9 * S), (7 * S, 4 * S), (9 * S, 11 * S), (23 * S, 39 * S)], fill=P(3))
    d.polygon([(28 * S, 34 * S), (10 * S, 9 * S), (7 * S, 4 * S), (15 * S, 20 * S), (26 * S, 37 * S)], fill=P(4))
    d.line([(28 * S, 34 * S), (8 * S, 6 * S)], fill=P(5), width=2 * S)
    d.line([(23 * S, 38 * S), (16 * S, 27 * S)], fill=P(2), width=2 * S)
    d.line([(22 * S, 30 * S), (14 * S, 16 * S)], fill=P(15), width=1 * S)
    # cross guard and leather grip
    d.polygon([(26 * S, 32 * S), (32 * S, 39 * S), (35 * S, 36 * S), (29 * S, 29 * S)], fill=P(12))
    d.polygon([(30 * S, 36 * S), (42 * S, 50 * S), (46 * S, 46 * S), (34 * S, 32 * S)], fill=P(13))
    for i in range(3):
        d.line([(33 * S + i * 3 * S, 36 * S + i * 3 * S), (36 * S + i * 3 * S, 33 * S + i * 3 * S)], fill=P(14), width=1 * S)
    # gloved hand wrapped round the grip
    ellipse(d, 42 * S, 46 * S, 9 * S, 8 * S, P(7))
    d.pieslice([33 * S, 37 * S, 51 * S, 55 * S], 100, 230, fill=P(6))
    for i in range(3):
        d.ellipse([(35 + i * 3.4) * S, (40 + i * 1.2) * S, (39.4 + i * 3.4) * S, (45 + i * 1.2) * S], fill=P(8))
    return img, pal


def to_indexed(img, pal, w, h):
    """Downsample with box filter, map to the nearest palette colour, index 0 = clear."""
    small = img.resize((w, h), Image.BOX)
    px = small.load()
    out = [0] * (w * h)
    for y in range(h):
        for x in range(w):
            r, g, b, a = px[x, y]
            if a < 110:
                out[y * w + x] = 0
                continue
            best, bi = 1 << 30, 1
            for i, (pr, pg, pb) in enumerate(pal):
                d = (pr - r) * (pr - r) + (pg - g) * (pg - g) + (pb - b) * (pb - b)
                if d < best:
                    best, bi = d, i + 1
            out[y * w + x] = bi
    return out


def rgb15(r, g, b):
    return ((r * 31 + 127) // 255) | (((g * 31 + 127) // 255) << 5) | (((b * 31 + 127) // 255) << 10)


def resize_idx(idx, w, h, nw, nh):
    out = [0] * (nw * nh)
    for y in range(nh):
        sy = min(h - 1, y * h // nh)
        for x in range(nw):
            out[y * nw + x] = idx[sy * w + min(w - 1, x * w // nw)]
    return out


def save_idx_png(idx, pal, name, w, h):
    prev = Image.new('RGB', (w, h), (40, 40, 40))
    pp = prev.load()
    for y in range(h):
        for x in range(w):
            i = idx[y * w + x]
            if i:
                pp[x, y] = pal[i - 1][:3]
            else:
                c = 90 if ((x // 4 + y // 4) & 1) else 60
                pp[x, y] = (c, c + 8, c)
    os.makedirs(SRC, exist_ok=True)
    prev.save(os.path.join(SRC, name))


def c_array(name, data):
    lines = []
    for i in range(0, len(data), 24):
        lines.append('    ' + ','.join(str(v) for v in data[i:i + 24]) + ',')
    return 'static const u8 %s[%d] = {\n%s\n};\n' % (name, len(data), '\n'.join(lines))


def c_pal(name, pal):
    vals = ['0'] + [str(rgb15(*c)) for c in pal]
    return 'static const u16 %s[16] = { %s };\n' % (name, ', '.join(vals))


def main():
    tree_img, tree_pal = draw_tree()
    bush_img, bush_pal = draw_bush()
    knife_img, knife_pal = draw_knife()
    tw, th, bw, bh, kw, kh = 64, 128, 64, 64, 64, 64
    # DS textures must be power-of-two: draw the acacia at 64x96 then resample the indices to 64x128
    tidx = resize_idx(to_indexed(tree_img, tree_pal, 64, 96), 64, 96, tw, th)
    bidx = to_indexed(bush_img, bush_pal, bw, bh)
    kidx = to_indexed(knife_img, knife_pal, kw, kh)
    save_idx_png(tidx, tree_pal, 'fol_tree.png', tw, th)
    save_idx_png(bidx, bush_pal, 'fol_bush.png', bw, bh)
    save_idx_png(kidx, knife_pal, 'fol_knife.png', kw, kh)
    hdr = ['/* Battle for Rhodesia: pre-rendered foliage cut-out sprites (generated by tools/build_rhodesia_foliage.py).',
           ' * 16-colour, colour 0 clear. Tree: 64x128 acacia; bush: 64x64 thorn bush; knife: 64x64 combat knife in hand. Original art, drawn for this game. */',
           '#ifndef FOLIAGE_ART_H', '#define FOLIAGE_ART_H', '',
           '#define FOL_TREE_W 64', '#define FOL_TREE_H 128', '#define FOL_BUSH_W 64', '#define FOL_BUSH_H 64', '#define FOL_KNIFE_W 64', '#define FOL_KNIFE_H 64', '',
           c_pal('fol_tree_pal', tree_pal), c_array('fol_tree_px', tidx),
           c_pal('fol_bush_pal', bush_pal), c_array('fol_bush_px', bidx),
           c_pal('fol_knife_pal', knife_pal), c_array('fol_knife_px', kidx),
           '#endif', '']
    with open(HDR, 'w') as f:
        f.write('\n'.join(hdr))
    print('wrote %s and foliage_art.h (%d + %d + %d bytes)' % (SRC, len(tidx), len(bidx), len(kidx)))


if __name__ == '__main__':
    main()
