#!/usr/bin/env python3
"""Unlockable skins (Solid Hound medal): DR. GRIN (clown in a doctor's coat, surgical scissors on his back)
and KIRA (anime-style operator: red bikini top, short pleated skirt, combat boots).
Drawn procedurally at high resolution (front + back views) in the chunky shaded pixel style of the
soldier sheets, then cut by make_art3d.py like the user's figures."""
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, 'build')
W, H = 300, 460


def sh(c, f):
    return tuple(max(0, min(255, int(v * f))) for v in c[:3]) + (255,)


class Fig:
    def __init__(s):
        s.im = Image.new('RGBA', (W, H), (0, 0, 0, 0)); s.d = ImageDraw.Draw(s.im)

    def poly(s, pts, c, f=1.0):
        s.d.polygon([tuple(map(float, p)) for p in pts], fill=sh(c, f))

    def rect(s, x0, y0, x1, y1, c, f=1.0, r=0):
        if r: s.d.rounded_rectangle([x0, y0, x1, y1], r, fill=sh(c, f))
        else: s.d.rectangle([x0, y0, x1, y1], fill=sh(c, f))

    def ell(s, x0, y0, x1, y1, c, f=1.0):
        s.d.ellipse([x0, y0, x1, y1], fill=sh(c, f))

    def line(s, pts, c, w, f=1.0):
        s.d.line([tuple(map(float, p)) for p in pts], fill=sh(c, f), width=w)

    def shaded_rect(s, x0, y0, x1, y1, c, r=0):
        """left-lit volume: highlight band on the left, shadow on the right"""
        s.rect(x0, y0, x1, y1, c, 1.0, r)
        w = x1 - x0
        s.rect(x0 + w * 0.08, y0 + 2, x0 + w * 0.30, y1 - 2, c, 1.22, max(0, r - 2))
        s.rect(x0 + w * 0.72, y0 + 2, x1 - 2, y1 - 2, c, 0.72, max(0, r - 2))

    def finish(s):
        """dark pixel outline + slight posterize, like the sheets"""
        a = np.array(s.im)
        al = a[..., 3] > 100
        from scipy.ndimage import binary_dilation
        ring = binary_dilation(al, iterations=3) & ~al
        out = a.copy()
        out[ring] = (14, 12, 18, 255)
        rgb = out[..., :3].astype(int)
        out[..., :3] = (rgb // 12) * 12
        im = Image.fromarray(out)
        # chunky pixel look: down to 1/3 then back up (nearest)
        small = im.resize((W // 3, H // 3), Image.NEAREST)
        return small.resize((W, H), Image.NEAREST)


def rifle(f, x, y, ang_up=True, long=170):
    g = (52, 54, 58)
    f.poly([(x, y), (x + long, y - 34), (x + long + 4, y - 26), (x + 6, y + 9)], g)          # barrel/body
    f.poly([(x + 20, y - 2), (x + 70, y - 16), (x + 74, y + 2), (x + 26, y + 14)], g, 1.15)  # receiver
    f.poly([(x + 44, y + 6), (x + 58, y + 2), (x + 62, y + 30), (x + 50, y + 32)], g, 0.8)   # magazine
    f.poly([(x - 30, y + 10), (x + 4, y), (x + 8, y + 14), (x - 26, y + 24)], g, 0.9)         # stock


# ------------------------------------------------------------------ DR. GRIN
COAT = (226, 226, 216); SHIRT_R = (200, 40, 44); PANTS = (40, 40, 52); SHOE = (196, 30, 34)
SKIN_W = (240, 236, 228); HAIR_G = (60, 190, 70); NOSE = (230, 30, 30)
STEEL = (196, 204, 212); GRIP = (180, 30, 40)


def clown(front):
    f = Fig(); cx = W // 2
    # legs + big shoes
    for sx in (-1, 1):
        f.shaded_rect(cx + sx * 34 - 18, 300, cx + sx * 34 + 18, 420, PANTS, 6)
        f.ell(cx + sx * 40 - 36, 408, cx + sx * 40 + 36, 446, SHOE)
        f.ell(cx + sx * 40 - 26, 412, cx + sx * 40 + 10, 426, SHOE, 1.3)
    # long lab coat (tails to the knees)
    f.poly([(cx - 70, 130), (cx + 70, 130), (cx + 86, 360), (cx - 86, 360)], COAT)
    f.poly([(cx - 70, 130), (cx - 40, 130), (cx - 56, 360), (cx - 86, 360)], COAT, 1.08)
    f.poly([(cx + 40, 130), (cx + 70, 130), (cx + 86, 360), (cx + 56, 360)], COAT, 0.78)
    if front:
        # open coat: striped shirt, lapels, pocket with pens, stethoscope
        f.poly([(cx - 30, 134), (cx + 30, 134), (cx + 24, 300), (cx - 24, 300)], SHIRT_R)
        for y in range(146, 300, 20): f.rect(cx - 28, y, cx + 28, y + 8, (240, 240, 236))
        f.poly([(cx - 34, 132), (cx - 4, 132), (cx - 26, 210)], COAT, 1.15)
        f.poly([(cx + 34, 132), (cx + 4, 132), (cx + 26, 210)], COAT, 0.85)
        f.rect(cx - 64, 170, cx - 40, 196, COAT, 0.88)
        f.rect(cx - 60, 160, cx - 56, 178, (40, 80, 200)); f.rect(cx - 50, 162, cx - 46, 178, (200, 40, 40))
        f.line([(cx - 20, 140), (cx - 28, 196), (cx - 10, 220)], (40, 40, 44), 5)
        f.line([(cx + 20, 140), (cx + 28, 196), (cx + 10, 220)], (40, 40, 44), 5)
        f.ell(cx - 16, 214, cx + 2, 230, STEEL)
        f.rect(cx - 14, 296, cx + 14, 306, (30, 30, 30))
    else:
        # back: coat seam + belt tab, giant surgical scissors strapped diagonally
        f.line([(cx, 150), (cx, 360)], COAT, 3, 0.8)
        f.rect(cx - 40, 250, cx + 40, 262, COAT, 0.85)
        f.line([(cx - 64, 140), (cx + 60, 300)], (70, 50, 36), 10)          # strap
        # blades from the right shoulder down to the left hip (two crossed, slightly open)
        for side, fct in ((-1, 1.15), (1, 0.85)):
            bx0, by0 = cx + 40, 170
            bx1, by1 = cx - 66 + side * 16, 336
            f.poly([(bx0 - 8, by0), (bx0 + 8, by0 + 4), (bx1 + 4, by1), (bx1 - 3, by1 - 6)], STEEL, fct)
        # ring handles above the right shoulder
        f.ell(cx + 36, 120, cx + 84, 160, GRIP); f.ell(cx + 48, 130, cx + 72, 150, (20, 18, 22))
        f.ell(cx + 62, 146, cx + 104, 184, GRIP, 0.85); f.ell(cx + 73, 156, cx + 93, 174, (20, 18, 22))
        f.ell(cx + 32, 160, cx + 50, 178, STEEL, 0.7)                        # pivot screw
    # arms (sleeves) + gloved hands holding the rifle low across the body
    f.poly([(cx - 70, 136), (cx - 92, 150), (cx - 86, 250), (cx - 62, 246)], COAT, 1.05)
    f.poly([(cx + 70, 136), (cx + 92, 150), (cx + 80, 240), (cx + 56, 236)], COAT, 0.8)
    if front:
        rifle(f, cx - 96, 262)
        f.ell(cx - 92, 238, cx - 62, 266, (236, 236, 236))
        f.ell(cx + 46, 222, cx + 78, 250, (236, 236, 236))
    else:
        f.poly([(cx + 82, 236), (cx + 124, 200), (cx + 132, 208), (cx + 90, 246)], (52, 54, 58))   # barrel past the hip
        f.ell(cx - 98, 236, cx - 70, 262, (236, 236, 236)); f.ell(cx + 70, 226, cx + 98, 252, (236, 236, 236))
    # collar + head
    f.poly([(cx - 34, 116), (cx + 34, 116), (cx + 44, 140), (cx - 44, 140)], COAT, 1.1)
    f.ell(cx - 40, 30, cx + 40, 124, SKIN_W)
    # wild green hair tufts at the sides (and over the back of the head)
    for k, (hx, hy, r) in enumerate([(-46, 56, 24), (-52, 84, 22), (46, 56, 24), (52, 84, 22), (-30, 34, 18), (30, 34, 18)]):
        f.ell(cx + hx - r, hy - r, cx + hx + r, hy + r, HAIR_G, 1.0 + 0.12 * (k % 2))
    if front:
        f.ell(cx - 40, 26, cx + 40, 60, SKIN_W)              # bald dome
        f.ell(cx - 26, 60, cx - 8, 76, (20, 20, 30)); f.ell(cx + 8, 60, cx + 26, 76, (20, 20, 30))      # eyes
        f.ell(cx - 22, 62, cx - 14, 70, (250, 250, 250)); f.ell(cx + 12, 62, cx + 20, 70, (250, 250, 250))
        f.line([(cx - 30, 52), (cx - 6, 58)], (20, 20, 30), 4); f.line([(cx + 30, 52), (cx + 6, 58)], (20, 20, 30), 4)
        f.ell(cx - 10, 74, cx + 10, 94, NOSE); f.ell(cx - 6, 77, cx + 0, 83, (255, 200, 200))
        # huge red grin with teeth
        f.d.chord([cx - 32, 78, cx + 32, 118], 10, 170, fill=sh(SHIRT_R, 1.0))
        f.d.chord([cx - 26, 84, cx + 26, 112], 12, 168, fill=(245, 240, 220, 255))
        for tx in range(cx - 22, cx + 24, 8): f.line([(tx, 98), (tx, 108)], (120, 30, 30), 2)
    else:
        for k in range(10):
            a = k / 9 * np.pi
            f.ell(cx - 36 + 72 * k / 9 - 14, 34 + 10 * np.sin(a) - 14, cx - 36 + 72 * k / 9 + 14, 34 + 10 * np.sin(a) + 14, HAIR_G, 0.9)
        f.ell(cx - 30, 40, cx + 30, 110, SKIN_W, 0.94)
        f.line([(cx - 34, 96), (cx + 34, 96)], (200, 30, 30), 4)            # surgical mask strap
    return f.finish()


# ------------------------------------------------------------------ KIRA
SKIN = (238, 196, 166); HAIR = (232, 92, 150); TOP = (210, 36, 50); SKIRT = (34, 40, 78); BOOT = (40, 36, 34)
GLOVE = (36, 36, 40); BELT = (92, 72, 46)


def girl(front):
    f = Fig(); cx = W // 2
    # long twin tails behind (front) / over the back (back)
    for sx in (-1, 1):
        pts = [(cx + sx * 40, 60), (cx + sx * 74, 70), (cx + sx * 92, 170), (cx + sx * 84, 260), (cx + sx * 66, 250), (cx + sx * 64, 160)]
        f.poly(pts, HAIR, 1.0 if sx < 0 else 0.82)
        f.line([(cx + sx * 56, 80), (cx + sx * 76, 220)], HAIR, 4, 1.25 if sx < 0 else 0.95)
    # legs: skin, knee-high boots
    for sx in (-1, 1):
        f.shaded_rect(cx + sx * 26 - 15, 262, cx + sx * 26 + 15, 340, SKIN, 6)
        f.shaded_rect(cx + sx * 27 - 18, 336, cx + sx * 27 + 18, 432, BOOT, 6)
        f.ell(cx + sx * 30 - 24, 420, cx + sx * 30 + 24, 446, BOOT, 0.85)
        f.rect(cx + sx * 27 - 18, 350, cx + sx * 27 + 18, 356, BOOT, 1.4)       # strap
        f.ell(cx + sx * 26 - 13, 330, cx + sx * 26 + 13, 352, (60, 60, 64))      # knee pad
    # pleated short skirt
    f.poly([(cx - 46, 220), (cx + 46, 220), (cx + 64, 286), (cx - 64, 286)], SKIRT)
    for k in range(-3, 4):
        f.line([(cx + k * 12, 222), (cx + k * 17, 286)], SKIRT, 3, 0.65 if k % 2 else 1.25)
    f.rect(cx - 48, 212, cx + 48, 226, BELT); f.rect(cx - 8, 212, cx + 8, 226, (190, 170, 90))
    for px in (-42, 24): f.rect(cx + px, 222, cx + px + 18, 246, (70, 74, 60), 1.0, 3)   # pouches
    # torso: bare midriff, bikini top
    f.poly([(cx - 40, 120), (cx + 40, 120), (cx + 44, 216), (cx - 44, 216)], SKIN)
    f.poly([(cx - 40, 120), (cx - 20, 120), (cx - 26, 216), (cx - 44, 216)], SKIN, 1.08)
    f.poly([(cx + 20, 120), (cx + 40, 120), (cx + 44, 216), (cx + 26, 216)], SKIN, 0.82)
    if front:
        f.ell(cx - 36, 136, cx - 2, 170, TOP); f.ell(cx + 2, 136, cx + 36, 170, TOP, 0.85)
        f.line([(cx - 2, 152), (cx + 2, 152)], TOP, 4)
        f.line([(cx - 20, 138), (cx - 24, 116)], TOP, 3); f.line([(cx + 20, 138), (cx + 24, 116)], TOP, 3)
        f.line([(cx - 46, 120), (cx + 40, 214)], (60, 50, 40), 6)            # rifle sling
    else:
        f.line([(cx - 40, 150), (cx + 40, 150)], TOP, 7)                       # top strap across the back
        f.line([(cx - 4, 150), (cx - 20, 118)], TOP, 3); f.line([(cx + 4, 150), (cx + 20, 118)], TOP, 3)
        f.line([(cx + 40, 120), (cx - 40, 214)], (60, 50, 40), 6)
        f.poly([(cx - 36, 160), (cx - 10, 150), (cx + 30, 200), (cx + 8, 212)], (52, 54, 58))   # rifle slung on the back
    # arms + gloves
    f.poly([(cx - 40, 122), (cx - 58, 130), (cx - 62, 218), (cx - 44, 220)], SKIN, 1.05)
    f.poly([(cx + 40, 122), (cx + 58, 130), (cx + 60, 210), (cx + 42, 212)], SKIN, 0.82)
    f.ell(cx - 66, 206, cx - 40, 232, GLOVE); f.ell(cx + 38, 198, cx + 64, 224, GLOVE)
    if front:
        rifle(f, cx - 80, 222, long=136)
    # neck + head (big anime eyes)
    f.rect(cx - 10, 100, cx + 10, 124, SKIN, 0.9)
    f.ell(cx - 38, 22, cx + 38, 112, SKIN)
    if front:
        f.ell(cx - 26, 56, cx - 6, 82, (255, 255, 255)); f.ell(cx + 6, 56, cx + 26, 82, (255, 255, 255))
        f.ell(cx - 22, 60, cx - 8, 82, (60, 150, 90)); f.ell(cx + 8, 60, cx + 22, 82, (60, 150, 90))
        f.ell(cx - 18, 64, cx - 12, 70, (250, 250, 250)); f.ell(cx + 12, 64, cx + 18, 70, (250, 250, 250))
        f.line([(cx - 6, 96), (cx + 6, 96)], (170, 70, 70), 2)
        # bangs
        for k in range(6):
            x = cx - 38 + k * 15
            f.poly([(x, 20), (x + 18, 20), (x + 10, 54)], HAIR, 1.1 if k % 2 else 0.95)
        f.ell(cx - 42, 12, cx + 42, 44, HAIR)
    else:
        f.ell(cx - 42, 14, cx + 42, 112, HAIR)
        f.line([(cx, 20), (cx, 104)], HAIR, 3, 0.8)
    for sx in (-1, 1):
        f.ell(cx + sx * 40 - 12, 40, cx + sx * 40 + 12, 62, (250, 220, 60))   # hair ties
    return f.finish()


def build():
    out = {}
    for name, fn in (('clown', clown), ('girl', girl)):
        for view, fr in (('front', True), ('back', False)):
            im = fn(fr)
            out[(name, view)] = im
            im.save(os.path.join(B, 'skin_%s_%s.png' % (name, view)))
    prev = Image.new('RGBA', (W * 4, H), (40, 40, 60, 255))
    for k, key in enumerate([('clown', 'front'), ('clown', 'back'), ('girl', 'front'), ('girl', 'back')]):
        prev.alpha_composite(out[key], (k * W, 0))
    os.makedirs(os.path.join(B, 'preview'), exist_ok=True)
    prev.save(os.path.join(B, 'preview', 'skins.png'))
    return out


if __name__ == '__main__':
    build()
