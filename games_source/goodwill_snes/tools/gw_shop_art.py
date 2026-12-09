"""Furniture for the neighbouring shops: the buffet line, Papa John's ovens, Shawn's booths and arcade, Binmart's bins,
the daycare, Nails Pro.  Palette slots: 2 FLOORW, 3 FIXT, 4 GOODS, 5 WARES, 6 FURN, 7 FLOOR."""
from __future__ import annotations

import random

import gw_art as G
from gfxkit import Pic
from world_art import SOLID

FW, FX, GD, WR, FU, FL = 2, 3, 4, 5, 6, 7


def steam_table(part):
    """The buffet line: chrome sneeze guard over pans of food (FIXT chrome, GOODS food colours drawn in FIXT)."""
    rnd = random.Random(hash(part) % 50)
    p = Pic(16, 16, 0)
    p.rect(0, 4, 15, 15, 3)
    p.rect(0, 4, 15, 5, 2)
    for x in (1, 8):
        p.rect(x, 7, x + 6, 12, 4)
        p.rect(x + 1, 8, x + 5, 11, rnd.choice((13, 14, 15, 8, 5)))
    p.rect(0, 0, 15, 1, 2)       # sneeze guard
    p.rect(0, 1, 0, 6, 4)
    p.rect(15, 1, 15, 6, 4)
    p.outline(1)
    return p


def booth():
    p = Pic(32, 16, 0)
    p.rect(0, 0, 31, 4, 13)
    p.rect(2, 5, 29, 11, 5)
    p.rect(0, 12, 31, 15, 13)
    p.outline(1)
    return G.slice16(p)[0]


def oven():
    """Papa John's conveyor oven (2 wide)."""
    p = Pic(32, 32, 0)
    p.rect(1, 6, 30, 30, 3)
    p.rect(1, 6, 30, 8, 2)
    p.rect(4, 14, 27, 22, 10)
    p.rect(5, 16, 26, 20, 14)
    for x in range(6, 26, 5):
        p.disc(x, 18, 1.6, 13)
    p.rect(0, 22, 31, 24, 4)
    p.outline(1)
    return G.slice16(p)


def menu_board():
    p = Pic(32, 16, 0)
    p.rect(0, 1, 31, 14, 10)
    for y in (4, 7, 10):
        p.rect(3, y, 18, y, 11)
        p.rect(23, y, 28, y, 14)
    p.outline(1)
    return G.slice16(p)[0]


def booth_table(seed):
    """A flea market booth table piled with stuff."""
    rnd = random.Random(seed)
    p = Pic(16, 16, 0)
    p.rect(0, 5, 15, 13, 5)
    p.rect(0, 13, 15, 14, 7)
    for _ in range(6):
        x = rnd.randrange(1, 13)
        p.rect(x, rnd.randrange(1, 6), x + 2, 7, rnd.choice((2, 4, 6, 8, 10, 12, 13, 14)))
    p.outline(1)
    return p


def pegboard(seed):
    rnd = random.Random(seed)
    p = Pic(16, 16, 8)
    for y in range(1, 16, 3):
        for x in range(1, 16, 3):
            p.set(x, y, 9)
    for _ in range(4):
        x, y = rnd.randrange(1, 12), rnd.randrange(1, 12)
        p.rect(x, y, x + 3, y + 3, rnd.choice((10, 12, 13, 14, 15, 2, 4)))
    return p


def air_hockey():
    """3 wide x 2 tall: white rink, red centre line, blue goals, rails."""
    p = Pic(48, 32, 0)
    p.rect(0, 2, 47, 29, 4)
    p.rect(2, 4, 45, 27, 11)
    for y in range(6, 26, 3):
        for x in range(4, 44, 3):
            p.set(x, y, 2)
    p.rect(23, 4, 24, 27, 13)
    p.ellipse(23.5, 15.5, 5, 5, 13)
    p.ellipse(23.5, 15.5, 4, 4, 11)
    p.rect(2, 11, 3, 20, 12)
    p.rect(44, 11, 45, 20, 12)
    p.disc(12, 15.5, 2.5, 13)
    p.disc(35, 15.5, 2.5, 12)
    p.rect(2, 28, 4, 31, 10)
    p.rect(43, 28, 45, 31, 10)
    p.outline(1)
    return G.slice16(p)


def racer():
    """'Cruisin the Planet' sit-down racing cabinet (2 wide x 2 tall): marquee, screen with a road, seat, wheel."""
    p = Pic(32, 32, 0)
    p.rect(2, 0, 29, 31, 10)
    p.rect(3, 1, 28, 5, 14)
    G.draw_text(p, 5, 1, "CRUISIN", 13)
    p.rect(5, 7, 26, 16, 12)
    p.rect(5, 12, 26, 16, 15)
    p.line(15, 12, 9, 16, 11)
    p.line(16, 12, 22, 16, 11)
    p.rect(14, 8, 17, 9, 14)
    p.disc(15.5, 21, 3.5, 4)
    p.disc(15.5, 21, 2, 10)
    p.rect(8, 25, 23, 31, 13)
    p.outline(1)
    return G.slice16(p)


def claw():
    """Claw prize machine (1 wide x 2 tall): glass box of plush, claw, chute."""
    p = Pic(16, 32, 0)
    p.rect(1, 0, 14, 31, 12)
    p.rect(2, 1, 13, 3, 14)
    p.rect(2, 4, 13, 19, 11)
    p.rect(3, 5, 12, 18, 2)
    rnd = random.Random(9)
    for _ in range(9):
        p.disc(rnd.randrange(4, 12), rnd.randrange(13, 18), 1.5, rnd.choice((13, 14, 15, 12, 4)))
    p.rect(7, 5, 8, 9, 4)
    p.line(6, 10, 7, 9, 4)
    p.line(9, 9, 10, 10, 4)
    p.rect(3, 21, 7, 25, 10)
    p.disc(11, 23, 1.5, 13)
    p.outline(1)
    return G.slice16(p)


def bin_blue(seed):
    """Binmart's big blue rolling bins (2x1) heaped with stuff to dig through."""
    rnd = random.Random(seed)
    p = Pic(32, 16, 0)
    p.rect(0, 3, 31, 15, 12)
    p.rect(0, 3, 31, 5, 2)
    for _ in range(30):
        p.disc(rnd.randrange(2, 30), rnd.randrange(4, 12), rnd.uniform(1, 2), rnd.choice((13, 14, 15, 5, 8, 11)))
    p.outline(1)
    return G.slice16(p)[0]


def play_mat(seed):
    p = Pic(16, 16, [12, 13, 14, 15][seed % 4])
    p.rect(0, 0, 15, 0, 1) if False else None
    return p


def toy(seed):
    rnd = random.Random(seed)
    p = Pic(16, 16, 0)
    c = rnd.choice((12, 13, 14, 15))
    if seed % 3 == 0:
        p.rect(3, 6, 12, 13, c)
        G.draw_text(p, 6, 7, "ABC"[seed % 3], 11)
    elif seed % 3 == 1:
        p.disc(8, 9, 4, c)
        p.rect(7, 4, 8, 6, 10)
    else:
        p.rect(4, 8, 11, 12, c)
        p.disc(5, 13, 1.5, 10)
        p.disc(11, 13, 1.5, 10)
    p.outline(1)
    return p


def cubby():
    p = Pic(16, 16, 5)
    for x in (0, 5, 10, 15):
        p.rect(x, 0, x, 15, 7)
    p.rect(0, 7, 15, 8, 7)
    for i, c in enumerate((12, 13, 14, 15, 13, 12)):
        p.rect(1 + (i % 3) * 5, 2 + (i // 3) * 8, 3 + (i % 3) * 5, 5 + (i // 3) * 8, c)
    p.outline(1)
    return p


def nail_station():
    p = Pic(32, 16, 0)
    p.rect(0, 3, 31, 12, 11)
    p.rect(0, 12, 31, 13, 3)
    p.disc(6, 7, 2.5, 4)            # lamp
    for i, c in enumerate((13, 2, 14, 12, 15)):
        p.rect(14 + i * 3, 5, 15 + i * 3, 9, c)
    p.outline(1)
    return G.slice16(p)[0]


def pedicure():
    p = Pic(16, 16, 0)
    p.rect(2, 1, 13, 11, 10)
    p.rect(3, 2, 12, 9, 6)
    p.rect(4, 12, 11, 15, 2)
    p.outline(1)
    return p


def add_all(s):
    for part in ("a", "b", "c"):
        s.one(f"steam_{part}", steam_table(part), FX, SOLID)
    s.obj("booth", [booth()], FX)
    s.obj("oven", oven(), FX, solid_rows=(0, 1))
    s.obj("menu", [menu_board()], FX, solid_rows=(), prio_rows=(0,))
    for i in range(4):
        s.one(f"btable{i}", booth_table(i * 5 + 1), WR, SOLID)
        s.one(f"peg{i}", pegboard(i * 3), FX, SOLID)
    s.obj("hockey", air_hockey(), FX)
    s.obj("racer", racer(), FX, solid_rows=(0, 1), prio_rows=())
    s.obj("claw", claw(), FX, solid_rows=(1,), prio_rows=(0,))
    for i in range(3):
        s.obj(f"bblue{i}", [bin_blue(i * 7)], FX)
    for i in range(4):
        s.one(f"mat{i}", play_mat(i), FX, 8)
        s.one(f"toy{i}", toy(i), FX, SOLID)
    s.one("cubby", cubby(), FX, SOLID)
    s.obj("nails", [nail_station()], FX)
    s.one("pedi", pedicure(), FX, SOLID)
