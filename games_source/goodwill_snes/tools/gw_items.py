"""Goodwill's items: donated goods (clothing, bags, wares, electronics, media, toys, linens, decor, collectibles),
food from the plaza, arcade prizes and (later) homemade products.  Item ideas from shopgoodwill.com's categories.

Each item: name, kind, store price in cents (what it should be tagged at), energy (food), rarity weight, icon.
Rarity weights feed a weighted table (weights per donation roll sum to 256, Oracle of Ages style)."""
from __future__ import annotations

from gfxkit import Pic

ICON_PAL = [(0, 0, 0), (36, 28, 36), (248, 248, 240), (176, 176, 188), (104, 104, 120),
            (184, 132, 80), (120, 80, 52),
            (224, 64, 56), (240, 148, 48), (248, 216, 72),
            (120, 196, 80), (52, 128, 60), (72, 128, 220), (156, 88, 188), (240, 160, 196), (232, 200, 160)]
W, G1, G2, BR, DB, R, O, Y, LG, DG, B, PU, PK, TN = 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15

K_CLOTHES, K_BAG, K_WARES, K_ELEC, K_MEDIA, K_TOY, K_LINEN, K_DECOR, K_COLLECT, K_FOOD, K_PRIZE, K_MADE = range(12)
KINDS = ["K_CLOTHES", "K_BAG", "K_WARES", "K_ELEC", "K_MEDIA", "K_TOY", "K_LINEN", "K_DECOR", "K_COLLECT", "K_FOOD",
         "K_PRIZE", "K_MADE"]


def P():
    return Pic(16, 16, 0)


def fin(p):
    p.outline(1)
    return p


# ---------------------------------------------------------------- icon shapes
def shirt(c, s=None, long=False):
    p = P()
    p.rect(4, 3, 11, 13, c)
    p.rect(1, 3, 4, 6 if not long else 12, c)
    p.rect(11, 3, 14, 6 if not long else 12, c)
    p.rect(6, 3, 9, 4, 0)
    if s:
        p.rect(4, 8, 11, 9, s)
    return fin(p)


def hoodie(c):
    p = shirt(c, None, True)
    p.rect(5, 1, 10, 4, c)
    p.rect(6, 2, 9, 3, 1)
    p.rect(6, 9, 9, 11, 1)
    return p


def jacket(c):
    p = shirt(c, None, True)
    p.rect(7, 3, 8, 13, 1)
    p.set(6, 6, Y)
    p.set(6, 9, Y)
    return p


def pants(c, short=False):
    p = P()
    p.rect(3, 2, 12, 5, c)
    h = 9 if short else 14
    p.rect(3, 5, 6, h, c)
    p.rect(9, 5, 12, h, c)
    p.rect(3, 2, 12, 2, BR)
    p.rect(7, 6, 8, h, 0)
    return fin(p)


def dress(c, s):
    p = P()
    p.rect(6, 1, 9, 5, c)
    for y in range(5, 15):
        w = (y - 5) // 2
        p.rect(6 - w, y, 9 + w, y, c)
    p.rect(5, 6, 10, 6, s)
    return fin(p)


def skirt(c):
    p = P()
    for y in range(4, 12):
        w = (y - 4) // 2
        p.rect(5 - w, y, 10 + w, y, c)
    p.rect(5, 4, 10, 4, DB)
    return fin(p)


def onesie(c):
    p = P()
    p.rect(5, 3, 10, 12, c)
    p.rect(3, 3, 5, 6, c)
    p.rect(10, 3, 12, 6, c)
    p.rect(5, 12, 7, 14, c)
    p.rect(8, 12, 10, 14, c)
    p.disc(7.5, 7, 1.5, Y)
    return fin(p)


def shoe(c, boot=False):
    p = P()
    top = 3 if boot else 8
    p.rect(3, top, 8, 12, c)
    p.rect(3, 9, 13, 12, c)
    p.rect(3, 12, 13, 13, DB if c != DB else G2)
    return fin(p)


def hat(c, cap=False):
    p = P()
    if cap:
        p.ellipse(7.5, 8, 5, 4, c)
        p.rect(2, 10, 13, 11, c)
        p.rect(9, 10, 15, 11, c)
    else:
        p.ellipse(7.5, 11, 7, 2, c)
        p.rect(4, 4, 11, 10, c)
        p.rect(4, 8, 11, 9, R)
    return fin(p)


def scarf(c, s):
    p = P()
    p.rect(3, 3, 12, 6, c)
    p.rect(9, 6, 12, 14, c)
    for y in (4, 9, 12):
        p.rect(9 if y > 6 else 3, y, 12, y, s)
    return fin(p)


def tie(c):
    p = P()
    p.rect(6, 1, 9, 3, c)
    for y in range(3, 14):
        w = 1 + min(y - 3, 13 - y) // 3
        p.rect(7 - w, y, 8 + w, y, c)
    p.line(6, 6, 9, 9, Y)
    return fin(p)


def purse(c):
    p = P()
    p.rect(2, 7, 13, 14, c)
    p.rect(5, 3, 10, 3, DB)
    p.rect(4, 3, 4, 7, DB)
    p.rect(11, 3, 11, 7, DB)
    p.rect(7, 9, 8, 10, Y)
    return fin(p)


def backpack(c):
    p = P()
    p.rect(3, 3, 12, 14, c)
    p.rect(4, 8, 11, 12, DB if c != DB else BR)
    p.rect(6, 1, 9, 3, c)
    return fin(p)


def mug(c, art=None):
    p = P()
    p.rect(3, 4, 10, 13, c)
    p.rect(11, 6, 13, 10, c)
    p.rect(11, 7, 12, 9, 0)
    if art:
        p.disc(6.5, 8.5, 1.8, art)
    return fin(p)


def plates(c):
    p = P()
    for k in range(3):
        p.ellipse(7.5, 10 - k * 2, 6, 2, c if k % 2 == 0 else W)
    p.ellipse(7.5, 6, 3, 1, B)
    return fin(p)


def vase(c):
    p = P()
    p.ellipse(7.5, 10, 4, 4, c)
    p.rect(6, 2, 9, 7, c)
    p.rect(5, 2, 10, 2, c)
    return fin(p)


def lamp(c):
    p = P()
    for y in range(2, 8):
        w = (y - 2) // 2 + 2
        p.rect(7 - w, y, 8 + w, y, c)
    p.rect(7, 8, 8, 12, G2)
    p.rect(4, 13, 11, 14, G2)
    return fin(p)


def frame(c, inside):
    p = P()
    p.rect(2, 2, 13, 13, c)
    p.rect(4, 4, 11, 11, inside)
    p.rect(4, 9, 11, 11, DG)
    p.disc(9, 6, 1.2, Y)
    return fin(p)


def glasses_set(c):
    p = P()
    for x in (2, 6, 10):
        p.rect(x, 5, x + 3, 13, c)
        p.rect(x + 1, 6, x + 2, 8, W)
    return fin(p)


def pot(c, pan=False):
    p = P()
    if pan:
        p.ellipse(6, 9, 5, 4, c)
        p.ellipse(6, 9, 3, 2, G2)
        p.rect(10, 8, 15, 9, DB)
    else:
        p.rect(3, 5, 12, 13, c)
        p.rect(1, 6, 3, 7, c)
        p.rect(12, 6, 14, 7, c)
        p.rect(3, 4, 12, 4, G2)
        p.rect(6, 2, 9, 3, G2)
    return fin(p)


def basket():
    p = P()
    p.rect(2, 7, 13, 13, TN)
    for x in range(2, 14, 2):
        p.rect(x, 7, x, 13, BR)
    p.line(3, 7, 7, 2, BR)
    p.line(12, 7, 8, 2, BR)
    return fin(p)


def figurine(c):
    p = P()
    p.disc(7.5, 4, 2.5, TN)
    p.rect(5, 7, 10, 12, c)
    p.rect(4, 12, 11, 14, W)
    return fin(p)


def box_elec(c, kind):
    p = P()
    if kind == "vcr":
        p.rect(1, 6, 14, 11, c)
        p.rect(3, 8, 9, 8, 1)
        p.rect(11, 8, 12, 9, LG)
    elif kind == "console":
        p.rect(2, 6, 13, 11, c)
        p.rect(4, 7, 8, 9, G2)
        p.rect(10, 12, 13, 14, G2)
        p.rect(10, 9, 13, 12, G2) if False else None
    elif kind == "stereo":
        p.rect(1, 4, 14, 12, c)
        p.disc(4.5, 8, 2.5, G2)
        p.disc(11.5, 8, 2.5, G2)
        p.rect(7, 5, 8, 6, LG)
    elif kind == "speaker":
        p.rect(4, 1, 11, 14, c)
        p.disc(7.5, 5, 2, G2)
        p.disc(7.5, 10.5, 3, G2)
    elif kind == "phone":
        p.rect(5, 2, 10, 13, c)
        p.rect(6, 3, 9, 10, B)
    elif kind == "radio":
        p.rect(1, 5, 14, 13, c)
        for x in range(3, 8, 2):
            p.rect(x, 7, x, 11, 1)
        p.disc(11, 9, 2, Y)
        p.line(10, 5, 14, 1, G2)
    elif kind == "tv":
        p.rect(1, 3, 14, 12, c)
        p.rect(3, 5, 12, 10, B)
        p.rect(6, 13, 9, 14, c)
    return fin(p)


def typewriter():
    p = P()
    p.rect(1, 8, 14, 13, DG)
    p.rect(3, 4, 12, 8, W)
    for x in range(3, 13, 2):
        p.set(x, 10, W)
        p.set(x + 1, 12, W)
    p.rect(0, 4, 15, 5, G2)
    return fin(p)


def record_player():
    p = P()
    p.rect(1, 4, 14, 13, BR)
    p.disc(7, 8.5, 4, 1)
    p.disc(7, 8.5, 1.4, R)
    p.line(12, 5, 10, 10, G1)
    return fin(p)


def disc_case(c, kind):
    p = P()
    if kind == "vhs":
        p.rect(2, 4, 13, 12, 1)
        p.rect(3, 5, 12, 7, c)
        p.disc(5.5, 9.5, 1.5, G2)
        p.disc(10.5, 9.5, 1.5, G2)
    elif kind == "dvd":
        p.rect(3, 1, 12, 14, c)
        p.rect(4, 2, 11, 9, W)
        p.rect(5, 3, 10, 7, B)
    elif kind == "cd":
        p.disc(7.5, 7.5, 6, G1)
        p.disc(7.5, 7.5, 5, W)
        p.disc(7.5, 7.5, 1.5, 0)
        p.line(4, 4, 6, 6, c)
    elif kind == "vinyl":
        p.rect(1, 1, 14, 14, c)
        p.disc(10, 8, 5, 1)
        p.disc(10, 8, 1.5, Y)
    elif kind == "book":
        p.rect(3, 2, 12, 14, c)
        p.rect(3, 2, 4, 14, DB)
        p.rect(6, 5, 10, 6, W)
    elif kind == "game":
        p.rect(3, 2, 12, 13, G1)
        p.rect(4, 3, 11, 8, c)
        p.rect(4, 11, 11, 13, G2)
    return fin(p)


def plush(c, s):
    p = P()
    p.disc(7.5, 9, 5, c)
    p.disc(4, 3.5, 2, c)
    p.disc(11, 3.5, 2, c)
    p.disc(7.5, 7, 3.5, c)
    p.set(6, 6, 1)
    p.set(9, 6, 1)
    p.disc(7.5, 10, 2, s)
    return fin(p)


def action_figure(c):
    p = P()
    p.rect(1, 1, 14, 14, B)
    p.rect(2, 2, 13, 13, W)
    p.disc(7.5, 4, 1.8, TN)
    p.rect(6, 6, 9, 10, c)
    p.rect(4, 6, 5, 9, c)
    p.rect(10, 6, 11, 9, c)
    p.rect(6, 10, 7, 13, G2)
    p.rect(8, 10, 9, 13, G2)
    return fin(p)


def game_box(c, s):
    p = P()
    p.rect(1, 3, 14, 12, c)
    p.rect(1, 3, 14, 5, s)
    p.rect(3, 7, 12, 10, W)
    return fin(p)


def puzzle():
    p = P()
    p.rect(1, 3, 14, 12, B)
    for (x, y, c) in ((3, 5, R), (7, 5, Y), (11, 5, LG), (3, 9, Y), (7, 9, LG), (11, 9, R)):
        p.rect(x, y, x + 2, y + 2, c)
    return fin(p)


def doll(c):
    p = P()
    p.disc(7.5, 4, 2.5, TN)
    p.rect(5, 1, 10, 2, Y)
    for y in range(7, 14):
        w = (y - 7) // 2 + 2
        p.rect(7 - w, y, 8 + w, y, c)
    return fin(p)


def truck(c):
    p = P()
    p.rect(1, 6, 10, 11, c)
    p.rect(10, 8, 14, 11, c)
    p.rect(11, 8, 13, 9, B)
    p.disc(4, 12, 1.8, 1)
    p.disc(12, 12, 1.8, 1)
    return fin(p)


def bricks():
    p = P()
    for (x, y, c) in ((1, 8, R), (6, 8, Y), (11, 8, B), (3, 4, LG), (8, 4, R)):
        p.rect(x, y, x + 4, y + 4, c)
        p.set(x + 1, y - 1, c)
        p.set(x + 3, y - 1, c)
    return fin(p)


def pillow(c, s):
    p = P()
    p.rect(2, 4, 13, 12, c)
    p.rect(1, 5, 14, 11, c)
    p.line(3, 8, 12, 8, s)
    return fin(p)


def blanket(c, s, quilt=False):
    p = P()
    p.rect(1, 3, 14, 12, c)
    if quilt:
        for y in range(3, 13, 3):
            for x in range(1, 15, 3):
                if (x + y) % 2:
                    p.rect(x, y, x + 2, y + 2, s)
    else:
        for y in (5, 9):
            p.rect(1, y, 14, y, s)
    p.rect(1, 12, 14, 13, s)
    return fin(p)


def painting():
    p = P()
    p.rect(0, 2, 15, 13, Y)
    p.rect(2, 4, 13, 11, B)
    p.rect(2, 8, 13, 11, DG)
    p.disc(10, 6, 1.5, W)
    p.line(2, 10, 6, 7, LG)
    return fin(p)


def mirror():
    p = P()
    p.ellipse(7.5, 7.5, 6, 7, Y)
    p.ellipse(7.5, 7.5, 4.5, 5.5, G1)
    p.line(5, 5, 7, 3, W)
    return fin(p)


def clock():
    p = P()
    p.disc(7.5, 7.5, 6.5, BR)
    p.disc(7.5, 7.5, 5, W)
    p.line(7, 7, 7, 4, 1)
    p.line(8, 8, 10, 8, 1)
    return fin(p)


def bowl(c):
    p = P()
    for y in range(7, 13):
        w = 7 - (y - 7)
        p.rect(7 - w, y, 8 + w, y, c)
    p.ellipse(7.5, 7, 7, 1.5, c)
    return fin(p)


def cards():
    p = P()
    p.rect(3, 2, 11, 13, W)
    p.rect(5, 1, 13, 12, R)
    p.rect(6, 2, 12, 11, W)
    p.disc(9, 5, 1.5, B)
    p.rect(7, 9, 11, 10, B)
    return fin(p)


def comic():
    p = P()
    p.rect(3, 1, 12, 14, Y)
    p.rect(4, 2, 11, 4, R)
    p.disc(7.5, 9, 3, B)
    return fin(p)


def troll():
    p = P()
    for x in range(4, 12):
        p.line(x, 1, 7, 5, PK if x % 2 else PU)
    p.disc(7.5, 8, 3, TN)
    p.rect(5, 11, 10, 14, LG)
    return fin(p)


def bobblehead(c):
    p = P()
    p.disc(7.5, 5, 4, TN)
    p.rect(4, 1, 11, 3, c)
    p.rect(6, 10, 9, 13, c)
    p.rect(5, 13, 10, 14, G2)
    return fin(p)


def ring():
    p = P()
    p.disc(7.5, 9, 4, G1)
    p.disc(7.5, 9, 2.5, 0)
    p.rect(6, 2, 9, 5, B)
    p.set(7, 3, W)
    return fin(p)


def sunglasses():
    p = P()
    p.ellipse(4.5, 8, 3, 2.5, 1)
    p.ellipse(10.5, 8, 3, 2.5, 1)
    p.rect(7, 7, 8, 7, 1)
    p.set(3, 7, B)
    p.set(9, 7, B)
    return fin(p)


def guitar():
    p = P()
    p.disc(5, 11, 3.5, BR)
    p.disc(7, 8, 2.5, BR)
    p.disc(5.5, 10.5, 1, 1)
    p.line(7, 8, 13, 1, DB)
    return fin(p)


def food(kind):
    p = P()
    if kind == "plate":
        p.ellipse(7.5, 9, 7, 5, W)
        p.disc(5, 8, 2.5, O)
        p.disc(10, 8, 2, Y)
        p.disc(8, 11, 2, LG)
    elif kind == "eggroll":
        p.ellipse(7.5, 8, 6, 2.5, O)
        p.line(3, 8, 12, 8, BR)
    elif kind == "chicken":
        p.ellipse(7.5, 10, 7, 4, W)
        for (x, y) in ((5, 8), (9, 9), (7, 11)):
            p.disc(x, y, 2, R)
    elif kind == "sushi":
        for x in (4, 11):
            p.disc(x, 8, 3, 1)
            p.disc(x, 8, 2, W)
            p.disc(x, 8, 1, O)
    elif kind == "pizza":
        for y in range(2, 14):
            w = (y - 2) // 2
            p.rect(7 - w, y, 8 + w, y, Y)
        p.rect(1, 13, 14, 14, BR)
        p.disc(7, 6, 1, R)
        p.disc(6, 10, 1.2, R)
        p.disc(10, 11, 1, R)
    elif kind == "knots":
        for (x, y) in ((5, 6), (10, 7), (7, 10)):
            p.disc(x, y, 2.5, TN)
            p.set(x, y, Y)
    elif kind == "soda":
        p.rect(5, 3, 10, 14, R)
        p.rect(5, 3, 10, 4, G1)
        p.rect(6, 7, 9, 9, W)
    elif kind == "chips":
        p.rect(3, 2, 12, 14, Y)
        p.rect(3, 2, 12, 3, R)
        p.disc(7.5, 8, 2.5, O)
    elif kind == "candy":
        p.rect(1, 6, 14, 10, BR)
        p.rect(4, 6, 11, 10, R)
    elif kind == "coffee":
        p.rect(4, 4, 11, 14, W)
        p.rect(4, 7, 11, 10, BR)
        p.rect(3, 2, 12, 4, DB)
    elif kind == "pastry":
        p.rect(3, 4, 12, 12, TN)
        p.rect(4, 5, 11, 11, PK)
        for (x, y) in ((5, 6), (8, 8), (10, 6)):
            p.set(x, y, Y)
    elif kind == "sandwich":
        p.rect(2, 7, 13, 12, TN)
        p.rect(2, 9, 13, 10, PU)
        p.ellipse(7.5, 7, 6, 2, TN)
    elif kind == "cereal":
        p.rect(4, 2, 11, 14, O)
        p.disc(7.5, 8, 2.5, Y)
    elif kind == "noodles":
        p.rect(3, 6, 12, 14, W)
        for x in range(4, 12, 2):
            p.line(x, 3, x + 1, 7, Y)
    elif kind == "fortune":
        p.ellipse(7.5, 9, 6, 4, TN)
        p.line(3, 9, 12, 9, BR)
        p.rect(10, 6, 14, 7, W)
    return fin(p)


def ticket():
    p = P()
    p.rect(1, 4, 14, 11, PK)
    p.rect(3, 6, 12, 9, W)
    p.set(0, 7, 0)
    p.set(15, 7, 0)
    return fin(p)


def jar(c):
    p = P()
    p.rect(4, 5, 11, 14, c)
    p.rect(4, 2, 11, 4, G1)
    p.rect(5, 8, 10, 11, W)
    return fin(p)


def loaf():
    p = P()
    p.ellipse(7.5, 9, 6.5, 4, BR)
    p.ellipse(7.5, 8, 5.5, 3, TN)
    return fin(p)


def candle(c):
    p = P()
    p.rect(5, 5, 10, 14, c)
    p.rect(7, 2, 8, 4, Y)
    p.set(7, 1, O)
    return fin(p)


def soap(c):
    p = P()
    p.rect(2, 6, 13, 12, c)
    p.rect(3, 7, 12, 8, W)
    return fin(p)


def wallet():
    p = P()
    p.rect(2, 4, 13, 12, DB)
    p.rect(2, 4, 13, 6, BR)
    p.rect(9, 7, 13, 10, LG)
    return fin(p)


# ---------------------------------------------------------------- the catalogue
# name, kind, tag price (cents), energy, weight (how often it turns up in donations; 0 = never donated), icon
ITEMS = [("nothing", K_FOOD, 0, 0, 0, P())]


def add(name, kind, price, energy=0, weight=0, icon=None):
    ITEMS.append((name, kind, price, energy, weight, icon if icon is not None else P()))


CLOTHES = [("tee shirt", 299, 40, shirt(B)), ("striped tee", 299, 30, shirt(W, R)), ("polo shirt", 399, 24, shirt(LG)),
           ("button down", 499, 22, shirt(W, B, True)), ("flannel", 599, 22, shirt(R, DB, True)),
           ("hoodie", 699, 22, hoodie(G2)), ("sweater", 699, 16, shirt(PU, None, True)), ("jean jacket", 1299, 8, jacket(B)),
           ("winter coat", 1999, 6, jacket(DG)), ("blue jeans", 699, 30, pants(B)), ("khakis", 599, 16, pants(TN)),
           ("shorts", 399, 16, pants(TN, True)), ("sundress", 899, 14, dress(Y, W)), ("party dress", 1499, 6, dress(PU, PK)),
           ("skirt", 499, 12, skirt(R)), ("kids tee", 199, 20, shirt(Y)), ("baby onesie", 199, 14, onesie(PK)),
           ("sneakers", 999, 14, shoe(W)), ("work boots", 1499, 8, shoe(BR, True)), ("ball cap", 299, 12, hat(R, True)),
           ("cowboy hat", 899, 4, hat(TN)), ("wool scarf", 399, 8, scarf(R, W)), ("necktie", 199, 10, tie(B))]
BAGS = [("purse", 799, 12, purse(R)), ("leather purse", 1999, 4, purse(BR)), ("backpack", 599, 10, backpack(B)),
        ("tote bag", 299, 10, purse(TN))]
WARES = [("coffee mug", 99, 40, mug(W, R)), ("plate set", 699, 14, plates(B)), ("glass vase", 299, 16, vase(LG)),
         ("table lamp", 999, 10, lamp(Y)), ("picture frame", 199, 24, frame(Y, B)), ("drinking glasses", 399, 14, glasses_set(G1)),
         ("stock pot", 599, 10, pot(G1)), ("frying pan", 499, 12, pot(G2, True)), ("slow cooker", 1299, 6, pot(R)),
         ("wicker basket", 299, 14, basket()), ("figurine", 199, 12, figurine(B))]
ELEC = [("vcr", 999, 8, box_elec(G2, "vcr")), ("game console", 2999, 3, box_elec(G1, "console")),
        ("stereo", 1999, 5, box_elec(G2, "stereo")), ("speaker", 999, 6, box_elec(DB, "speaker")),
        ("old cell phone", 499, 6, box_elec(G2, "phone")), ("radio", 799, 6, box_elec(R, "radio")),
        ("tube tv", 1499, 3, box_elec(G2, "tv")), ("record player", 2499, 3, record_player()), ("typewriter", 2999, 2, typewriter())]
MEDIA = [("dvd", 199, 30, disc_case(R, "dvd")), ("vhs tape", 99, 20, disc_case(B, "vhs")), ("music cd", 199, 20, disc_case(PU, "cd")),
         ("vinyl record", 399, 10, disc_case(O, "vinyl")), ("paperback", 199, 30, disc_case(B, "book")),
         ("cookbook", 299, 12, disc_case(R, "book")), ("video game", 799, 6, disc_case(R, "game"))]
TOYS = [("teddy bear", 299, 16, plush(BR, TN)), ("action figure", 399, 10, action_figure(R)), ("board game", 499, 12, game_box(R, Y)),
        ("jigsaw puzzle", 299, 12, puzzle()), ("baby doll", 399, 8, doll(PK)), ("toy truck", 299, 10, truck(Y)),
        ("building bricks", 999, 6, bricks())]
LINEN = [("throw pillow", 399, 16, pillow(B, W)), ("fleece throw", 599, 10, blanket(R, W)), ("quilt", 1499, 4, blanket(W, R, True)),
         ("bath towel", 199, 12, blanket(LG, W))]
DECOR = [("oil painting", 1999, 4, painting()), ("wall mirror", 1299, 6, mirror()), ("wall clock", 599, 8, clock()),
         ("fiesta bowl", 999, 4, bowl(O)), ("candle holder", 299, 10, vase(Y))]
COLLECT = [("baseball cards", 499, 4, cards()), ("comic book", 399, 4, comic()), ("troll doll", 299, 4, troll()),
           ("bobblehead", 599, 3, bobblehead(B)), ("silver ring", 2499, 2, ring()), ("sunglasses", 499, 8, sunglasses()),
           ("acoustic guitar", 4999, 2, guitar()), ("leather wallet", 599, 6, wallet())]
# food: name, price (dollars), energy, icon
FOOD = [("buffet plate", 12, 120, food("plate")), ("egg roll", 2, 25, food("eggroll")), ("sweet and sour chicken", 8, 80, food("chicken")),
        ("sushi roll", 7, 60, food("sushi")), ("lo mein", 7, 70, food("noodles")), ("fortune cookie", 0, 5, food("fortune")),
        ("pizza slice", 3, 45, food("pizza")), ("garlic knots", 4, 40, food("knots")), ("soda", 2, 15, food("soda")),
        ("chips", 2, 20, food("chips")), ("candy bar", 2, 25, food("candy")), ("coffee", 2, 20, food("coffee")),
        ("toaster pastry", 1, 30, food("pastry")), ("pb and j", 1, 45, food("sandwich")), ("cereal", 1, 35, food("cereal"))]
PRIZES = [("claw plush", 0, 0, plush(PK, W)), ("prize ticket", 0, 0, ticket())]
MADE = [("strawberry jam", 600, 0, jar(R)), ("banana bread", 700, 0, loaf()), ("soy candle", 900, 0, candle(PU)),
        ("goat milk soap", 500, 0, soap(TN))]


# ---------------------------------------------------------------- the brainrot toys (original characters, Shawn's booths)
def toy_lavatrice():
    """Lavatrice Leoncina: a washing machine with a lion cub's mane and face on top."""
    p = P()
    p.rect(3, 6, 12, 15, W)
    p.rect(3, 6, 12, 7, G1)
    p.disc(7.5, 11, 3, G2)
    p.disc(7.5, 11, 2, B)
    p.set(6, 10, W)
    p.disc(7.5, 3.5, 3.5, O)
    p.disc(7.5, 3.5, 2.2, TN)
    p.set(6, 3, 1)
    p.set(9, 3, 1)
    p.set(7, 5, BR)
    p.set(8, 5, BR)
    return fin(p)


def toy_gnocchetto():
    """Gnocchetto Razzetto: a gnocchi astronaut riding a firework rocket."""
    p = P()
    p.rect(2, 9, 12, 11, R)
    p.rect(12, 9, 14, 11, W)
    p.set(15, 10, W)
    p.rect(0, 9, 1, 11, Y)
    p.set(0, 8, O)
    p.set(0, 12, O)
    p.ellipse(7, 5, 3.5, 3, TN)
    for x in (5, 7, 9):
        p.line(x, 3, x, 7, BR)
    p.set(6, 4, 1)
    p.set(8, 4, 1)
    p.rect(4, 12, 5, 14, G2)
    return fin(p)


def toy_tartarughina():
    """Tartarughina Fisarmonica: a turtle whose shell is an accordion."""
    p = P()
    p.disc(13, 9, 2, LG)
    p.set(13, 8, 1)
    for k, x in enumerate(range(3, 12)):
        p.rect(x, 5, x, 12, R if k % 2 else W)
    p.rect(2, 5, 2, 12, DB)
    p.rect(12, 5, 12, 12, DB)
    p.rect(3, 13, 4, 14, LG)
    p.rect(10, 13, 11, 14, LG)
    p.rect(6, 3, 8, 4, G1)
    return fin(p)


def toy_polpo():
    """Polpo Pianoforte: an octopus with piano keys for a belly."""
    p = P()
    p.disc(7.5, 5, 4.5, PU)
    p.set(5, 4, W)
    p.set(10, 4, W)
    p.set(5, 5, 1)
    p.set(10, 5, 1)
    p.rect(4, 8, 11, 10, W)
    for x in (5, 7, 9, 11):
        p.rect(x, 8, x, 9, 1)
    for x in (2, 5, 8, 11, 13):
        p.line(x + 1, 11, x, 14, PU)
    return fin(p)


def toy_zebrino():
    """Zebrino Scooterino: a zebra that is also a little scooter."""
    p = P()
    p.rect(3, 7, 12, 11, W)
    for x in (4, 7, 10):
        p.rect(x, 7, x, 11, 1)
    p.rect(11, 3, 13, 7, W)
    p.set(12, 4, 1)
    p.rect(12, 1, 12, 2, 1)
    p.rect(2, 4, 3, 7, B)
    p.disc(4, 13, 1.8, G2)
    p.disc(11, 13, 1.8, G2)
    p.rect(3, 11, 12, 11, B)
    return fin(p)


def toy_mozzarello():
    """Mozzarello Tosaerba: a mozzarella ball driving its own lawnmower."""
    p = P()
    p.rect(2, 10, 12, 13, LG)
    p.rect(2, 13, 12, 13, DG)
    p.disc(4, 14, 1.5, 1)
    p.disc(11, 14, 1.5, 1)
    p.line(12, 10, 15, 3, G2)
    p.rect(14, 2, 15, 3, 1)
    p.disc(7, 6, 4, W)
    p.set(5, 5, 1)
    p.set(8, 5, 1)
    p.line(6, 8, 7, 8, PK)
    p.disc(5, 3, 1, G1)
    return fin(p)


TOYS_BR = [("leone lavatrice", 899, toy_lavatrice()), ("gnocco razzetto", 699, toy_gnocchetto()),
           ("fisarmonitarta", 999, toy_tartarughina()), ("polpo pianoforte", 799, toy_polpo()),
           ("zebra scooterina", 599, toy_zebrino()), ("mozzatosaerba", 1199, toy_mozzarello())]

for (n, pr, wt, ic) in CLOTHES:
    add(n, K_CLOTHES, pr, 0, wt, ic)
for (n, pr, wt, ic) in BAGS:
    add(n, K_BAG, pr, 0, wt, ic)
for (n, pr, wt, ic) in WARES:
    add(n, K_WARES, pr, 0, wt, ic)
for (n, pr, wt, ic) in ELEC:
    add(n, K_ELEC, pr, 0, wt, ic)
for (n, pr, wt, ic) in MEDIA:
    add(n, K_MEDIA, pr, 0, wt, ic)
for (n, pr, wt, ic) in TOYS:
    add(n, K_TOY, pr, 0, wt, ic)
for (n, pr, wt, ic) in LINEN:
    add(n, K_LINEN, pr, 0, wt, ic)
for (n, pr, wt, ic) in DECOR:
    add(n, K_DECOR, pr, 0, wt, ic)
for (n, pr, wt, ic) in COLLECT:
    add(n, K_COLLECT, pr, 0, wt, ic)
for (n, pr, en, ic) in FOOD:
    add(n, K_FOOD, pr * 100, en, 0, ic)
for (n, pr, en, ic) in PRIZES:
    add(n, K_PRIZE, pr, en, 0, ic)
for (n, pr, en, ic) in MADE:
    add(n, K_MADE, pr, en, 0, ic)
for (n, pr, ic) in TOYS_BR:
    add(n, K_TOY, pr, 0, 0, ic)

# rare finds the sorters set aside for shopgoodwill.com
RARE = ["typewriter", "record player", "fiesta bowl", "oil painting", "silver ring", "acoustic guitar", "comic book",
        "baseball cards", "bobblehead", "game console", "leather purse"]
# shops: what each counter sells
SHOPS = {
    "buffet": ["buffet plate", "egg roll", "sweet and sour chicken", "sushi roll", "lo mein", "soda"],
    "papa": ["pizza slice", "garlic knots", "soda"],
    "vending": ["soda", "chips", "candy bar"],
    "flea": ["coffee", "candy bar", "soda", "sunglasses", "baseball cards", "comic book", "troll doll",
             "leone lavatrice", "gnocco razzetto", "fisarmonitarta", "polpo pianoforte",
             "zebra scooterina", "mozzatosaerba"],
    "binmart": ["throw pillow", "coffee mug", "paperback", "teddy bear", "dvd"],
}


def ids():
    return {n: i for i, (n, *_r) in enumerate(ITEMS)}


def donation_table(kinds):
    """Weighted table (weights sum to 256) over donated items of the given kinds."""
    pool = [(i, it[4]) for i, it in enumerate(ITEMS) if it[1] in kinds and it[4]]
    tot = sum(w for _, w in pool)
    out, acc = [], 0
    for k, (i, w) in enumerate(pool):
        share = round(w * 256 / tot) if k < len(pool) - 1 else 256 - acc
        share = max(1, share)
        acc += share
        out.append((i, share))
    # fix rounding so the weights sum to exactly 256
    diff = 256 - sum(w for _, w in out)
    i0, w0 = out[0]
    out[0] = (i0, w0 + diff)
    return out
