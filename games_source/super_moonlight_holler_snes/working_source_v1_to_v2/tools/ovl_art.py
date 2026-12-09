"""Overlay sprites drawn with the item-icon palette (sprite palette 7): the bicycle under a rider, the fishing rod,
line and bobber, and the necklaces villagers wear. Each frame is 16x16 (4 tiles, same layout as item icons)."""
from gfxkit import Pic

OUT, WH, G1, G2, BR, BR2, RED, OR, YEL, LG, DG, BLUE, PUR, PINK, TAN = range(1, 16)


def bike_side():
    # drawn in front of the rider: two big wheels out past the body, a red frame under the hips
    p = Pic(16, 16)
    for cx in (3, 12):
        p.ellipse(cx, 11.5, 3.6, 3.6, OUT); p.ellipse(cx, 11.5, 2.4, 2.4, 0); p.disc(cx, 11.5, 0.8, G1)
    p.line(3, 12, 7, 12, RED); p.line(7, 12, 11, 8, RED); p.line(5, 9, 11, 8, RED); p.line(3, 12, 5, 9, RED)
    p.line(11, 8, 12, 12, G2); p.line(11, 8, 12, 5, G2); p.line(11, 5, 14, 5, OUT)
    return p


def bike_front():
    p = Pic(16, 16)
    p.rect(6, 9, 9, 15, OUT); p.rect(7, 10, 8, 14, G2)
    p.line(2, 7, 13, 7, OUT); p.rect(6, 7, 9, 8, RED); p.set(2, 6, OUT); p.set(13, 6, OUT)
    return p


def rod_side():
    p = Pic(16, 16)
    p.line(0, 13, 14, 1, BR2); p.line(0, 14, 3, 11, OUT); p.set(15, 0, G1)
    return p


def rod_vert():
    p = Pic(16, 16)
    p.rect(7, 0, 8, 13, BR2); p.rect(7, 0, 8, 3, OUT); p.rect(7, 14, 8, 15, G1); p.set(9, 2, G2)
    return p


def bobber(dip):
    p = Pic(16, 16)
    if dip:
        p.ellipse(8, 12, 5, 1.5, WH); p.rect(7, 11, 8, 12, RED)
    else:
        p.ellipse(8, 13, 4, 1, WH); p.disc(8, 9, 2.2, RED); p.rect(6, 9, 10, 10, WH); p.set(8, 6, OUT)
    return p


def necklace(kind):
    p = Pic(16, 16)
    chain = {0: YEL, 1: WH, 2: YEL}[kind]
    for x, y in ((5, 13), (6, 14), (7, 14), (8, 14), (9, 14), (10, 13)):
        p.set(x, y, chain)
    gem = {0: YEL, 1: WH, 2: RED}[kind]
    p.rect(7, 15, 8, 15, gem)
    return p


FRAMES = [bike_side(), bike_front(), rod_side(), rod_vert(), bobber(0), bobber(1), necklace(0), necklace(1), necklace(2)]
