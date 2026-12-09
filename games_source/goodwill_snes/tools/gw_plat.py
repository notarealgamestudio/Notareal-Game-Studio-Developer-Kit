"""Goodwill: CANNOLINO - CASTELLO MINESTRONE, the cabinet the six brainrot toys unlock at Shawn's arcade.

A Mega Man style side-scroller with all-original characters:
  Cannolino   - a cannoli with an arm cannon that fires ricotta shots (hold Y to charge)
  Pirouetta   - the music-box dancer princess, kidnapped
  Barone Brodo - a soup-pot baron who keeps her in his Castello Minestrone
Three stages (Pasta Fields, Kitchen Factory, Castello Minestrone), two rooms and a boss room each.

The levels are ordinary engine areas (64x14 metatiles, set "plat"); prop bits: 1 solid, 2 ladder, 4 spikes, 8 pit."""
from __future__ import annotations

import random

import numpy as np

import maps as M
from gfxkit import Pic
from sets import Set

SOLID, LADDER, SPIKE, DEADLY = 1, 2, 4, 8

# six BG palettes (slots 2..7): per stage a backdrop palette and a terrain palette
P1BG = [(0, 0, 0), (36, 28, 44), (120, 184, 248), (160, 208, 252), (248, 248, 248), (208, 224, 240), (112, 176, 96),
        (80, 148, 80), (56, 116, 68), (232, 208, 120), (200, 168, 88), (148, 200, 120), (196, 228, 252), (92, 160, 224),
        (176, 132, 84), (0, 0, 0)]
P1FG = [(0, 0, 0), (36, 28, 44), (128, 208, 88), (88, 168, 72), (56, 124, 60), (196, 140, 92), (156, 104, 68),
        (116, 76, 52), (176, 176, 188), (120, 120, 136), (204, 160, 96), (148, 104, 60), (232, 232, 240), (248, 216, 96),
        (224, 72, 56), (84, 60, 44)]
P2BG = [(0, 0, 0), (36, 28, 44), (236, 228, 208), (212, 204, 184), (168, 196, 216), (120, 152, 184), (88, 96, 112),
        (200, 120, 72), (152, 88, 56), (248, 248, 240), (64, 72, 88), (232, 196, 120), (180, 172, 156), (0, 0, 0),
        (0, 0, 0), (0, 0, 0)]
P2FG = [(0, 0, 0), (36, 28, 44), (208, 212, 224), (160, 168, 184), (112, 120, 140), (76, 84, 104), (248, 168, 64),
        (232, 88, 48), (168, 40, 40), (252, 236, 140), (204, 160, 96), (148, 104, 60), (248, 248, 248), (60, 60, 72),
        (0, 0, 0), (0, 0, 0)]
P3BG = [(0, 0, 0), (20, 16, 32), (68, 56, 96), (52, 44, 76), (40, 32, 60), (248, 200, 72), (240, 120, 40),
        (180, 40, 56), (128, 28, 44), (88, 76, 120), (232, 220, 200), (0, 0, 0), (0, 0, 0), (0, 0, 0), (0, 0, 0),
        (0, 0, 0)]
P3FG = [(0, 0, 0), (20, 16, 32), (168, 160, 180), (128, 120, 144), (92, 84, 108), (60, 52, 76), (248, 152, 56),
        (224, 84, 40), (168, 40, 32), (252, 224, 120), (204, 160, 96), (148, 104, 60), (232, 232, 240), (0, 0, 0),
        (0, 0, 0), (0, 0, 0)]
PALS = [P1BG, P1FG, P2BG, P2FG, P3BG, P3FG]


def P():
    return Pic(16, 16, 0)


# ---------------------------------------------------------------- stage 1: Pasta Fields
def t1_sky(k):
    p = Pic(16, 16, 2)
    if k == 1:   # a cloud
        p.ellipse(8, 9, 7, 3.5, 4)
        p.ellipse(6, 7, 4, 3, 4)
        p.ellipse(10, 6.5, 3.5, 3, 4)
        p.rect(2, 11, 13, 12, 5)
    return p


def t1_hill(k):
    p = Pic(16, 16, 2)
    if k == 0:       # hill crest
        for x in range(16):
            h = int(6 + 3 * np.sin((x + 3) / 16 * np.pi))
            p.rect(x, 16 - h, x, 15, 6)
        p.noise([7], 3, 0.15, 0, 8, 15, 15)
    else:            # hill body with wheat sheaves
        p = Pic(16, 16, 6)
        p.noise([7], 9 + k, 0.2)
        if k == 2:
            for x in (3, 9):
                p.rect(x, 6, x + 2, 15, 9)
                p.rect(x, 6, x + 2, 7, 10)
    return p


def t1_top():
    p = Pic(16, 16, 6)
    p.noise([5, 7], 4, 0.25, 0, 5, 15, 15)
    p.rect(0, 0, 15, 4, 2)
    p.noise([3], 5, 0.4, 0, 2, 15, 5)
    for x in range(0, 16, 3):
        p.set(x, 5, 3)
    p.rect(0, 0, 15, 0, 1)
    return p


def t1_fill(k):
    p = Pic(16, 16, 6)
    p.noise([5, 7], 10 + k, 0.3)
    if k:
        p.disc(5, 9, 2, 8)
        p.set(4, 8, 12)
    return p


def platform(pal_hi, pal_mid, pal_lo, out=1):
    p = P()
    p.rect(0, 2, 15, 12, pal_mid)
    p.rect(0, 2, 15, 3, pal_hi)
    p.rect(0, 11, 15, 12, pal_lo)
    for x in (4, 11):
        p.rect(x, 4, x, 10, pal_lo)
    p.rect(0, 1, 15, 1, out)
    p.rect(0, 13, 15, 13, out)
    return p


def ladder(bg, rail, rung):
    p = bg.copy()
    p.rect(3, 0, 4, 15, rail)
    p.rect(11, 0, 12, 15, rail)
    for y in (2, 7, 12):
        p.rect(5, y, 10, y + 1, rung)
    return p


def spikes(base, tip, dark):
    p = P()
    for k in range(4):
        x = k * 4
        for y in range(8):
            w = y // 3
            p.rect(x + 2 - w, 8 + y, x + 1 + w, 8 + y, tip if y < 3 else base)
    p.rect(0, 15, 15, 15, dark)
    return p


# ---------------------------------------------------------------- stage 2: Kitchen Factory
def t2_wall(k):
    p = Pic(16, 16, 2)
    p.rect(0, 7, 15, 7, 3)
    p.rect(0, 15, 15, 15, 3)
    p.rect(7, 0, 7, 7, 3)
    p.rect(15, 8, 15, 15, 3)
    if k == 1:   # a window onto a blue sky
        p.rect(2, 2, 13, 13, 6)
        p.rect(3, 3, 12, 12, 4)
        p.rect(7, 3, 8, 12, 6)
        p.rect(3, 7, 12, 8, 6)
        p.line(4, 11, 6, 4, 9)
    if k == 2:   # a shelf with jars
        p.rect(0, 10, 15, 11, 8)
        for x, c in ((1, 7), (6, 11), (11, 5)):
            p.rect(x, 4, x + 3, 9, c)
            p.rect(x, 3, x + 3, 3, 10)
    return p


def t2_top():
    p = Pic(16, 16, 3)
    p.rect(0, 0, 15, 3, 2)
    p.rect(0, 0, 15, 0, 1)
    for x in range(0, 16, 4):
        p.rect(x, 4, x + 1, 15, 4)
    p.rect(0, 14, 15, 15, 5)
    p.set(2, 2, 12)
    p.set(10, 2, 12)
    return p


def t2_fill(k):
    p = Pic(16, 16, 4)
    p.rect(0, 0, 15, 0, 5)
    p.rect(0, 0, 0, 15, 5)
    p.set(3, 3, 3)
    p.set(12, 3, 3)
    p.set(3, 12, 3)
    p.set(12, 12, 3)
    if k:
        p.rect(5, 6, 10, 9, 13)
        p.rect(6, 7, 9, 8, 7)
    return p


def burner():
    """Kitchen hazard: a lit gas burner."""
    p = P()
    p.rect(0, 12, 15, 15, 5)
    p.rect(0, 12, 15, 12, 3)
    for x in (2, 7, 12):
        p.ellipse(x + 1, 8, 2, 4, 7)
        p.ellipse(x + 1, 9, 1, 2.5, 6)
        p.set(x + 1, 10, 9)
    return p


# ---------------------------------------------------------------- stage 3: Castello Minestrone
def t3_wall(k):
    p = Pic(16, 16, 3)
    for y in (0, 8):
        p.rect(0, y, 15, y, 4)
    p.rect(7, 1, 7, 7, 4)
    p.rect(15, 9, 15, 15, 4)
    p.noise([2], 21 + k, 0.08)
    if k == 1:   # a torch
        p.rect(7, 8, 8, 14, 9)
        p.ellipse(7.5, 5, 2.5, 4, 6)
        p.ellipse(7.5, 6, 1.4, 2.5, 5)
    if k == 2:   # a red banner with a soup bowl
        p.rect(3, 0, 12, 13, 7)
        p.rect(3, 13, 7, 15, 7)
        p.rect(8, 13, 12, 15, 8)
        p.ellipse(7.5, 7, 3.5, 2, 5)
        p.rect(4, 5, 11, 6, 10)
    return p


def t3_top():
    p = Pic(16, 16, 3)
    p.rect(0, 0, 15, 4, 2)
    p.rect(0, 0, 15, 0, 1)
    p.rect(0, 4, 15, 4, 4)
    p.rect(7, 5, 7, 10, 4)
    p.rect(0, 11, 15, 11, 4)
    p.noise([5], 33, 0.08)
    return p


def t3_fill(k):
    p = Pic(16, 16, 3)
    for y in (0, 8):
        p.rect(0, y, 15, y, 5)
    p.rect(4 + k * 4, 1, 4 + k * 4, 7, 5)
    p.rect(11, 9, 11, 15, 5)
    p.noise([4], 40 + k, 0.1)
    return p


def soup(k):
    """The moat of hot minestrone: deadly."""
    p = Pic(16, 16, 7)
    p.noise([6, 8], 50 + k, 0.25, 0, 3, 15, 15)
    for x in range(16):
        y = int(2 + np.sin((x + k * 4) / 16 * 2 * np.pi) * 1.5)
        p.rect(x, 0, x, y, 0)
        p.set(x, y + 1, 9)
    p.disc(4 + k * 6, 9, 1.5, 12)
    p.rect(9, 11, 11, 12, 10)
    return p


def plat_set():
    s = Set("plat", PALS)
    # stage 1
    for k in range(2):
        s.one(f"s1_sky{k}", t1_sky(k), 2)
    for k in range(3):
        s.one(f"s1_hill{k}", t1_hill(k), 2)
    s.one("s1_top", t1_top(), 3, SOLID)
    for k in range(2):
        s.one(f"s1_fill{k}", t1_fill(k), 3, SOLID)
    s.one("s1_plat", platform(10, 11, 15), 3, SOLID)
    s.one("s1_ladder", ladder(t1_sky(0), 15, 10), 2, LADDER)
    s.one("s1_spike", spikes(9, 12, 15), 3, SPIKE)
    s.one("s1_pit", Pic(16, 16, 2), 2, DEADLY)
    # stage 2
    for k in range(3):
        s.one(f"s2_wall{k}", t2_wall(k), 4)
    s.one("s2_top", t2_top(), 5, SOLID)
    for k in range(2):
        s.one(f"s2_fill{k}", t2_fill(k), 5, SOLID)
    s.one("s2_plat", platform(2, 3, 5), 5, SOLID)
    s.one("s2_ladder", ladder(t2_wall(0), 10, 11), 4, LADDER)
    s.one("s2_spike", burner(), 5, SPIKE)
    s.one("s2_pit", Pic(16, 16, 10), 4, DEADLY)
    # stage 3
    for k in range(3):
        s.one(f"s3_wall{k}", t3_wall(k), 6)
    s.one("s3_top", t3_top(), 7, SOLID)
    for k in range(2):
        s.one(f"s3_fill{k}", t3_fill(k), 7, SOLID)
    s.one("s3_plat", platform(2, 3, 5), 7, SOLID)
    s.one("s3_ladder", ladder(t3_wall(0), 10, 11), 6, LADDER)
    s.one("s3_spike", spikes(3, 12, 5), 7, SPIKE)
    for k in range(2):
        s.one(f"s3_soup{k}", soup(k), 7, DEADLY)
    return s


# ---------------------------------------------------------------- the levels
ENT = {"S": 0, "m": 1, "o": 2, "f": 3, "t": 4, "h": 5, "B": 6, "Q": 7}   # start, meatball, olive, fork, pot, health, boss, princess
E_NAMES = ["E_START", "E_MEAT", "E_OLIVE", "E_FORK", "E_POT", "E_HEALTH", "E_BOSS", "E_PRINCESS"]


class Lvl:
    def __init__(self, w=64):
        self.w, self.h = w, 14
        self.g = [["." for _ in range(w)] for _ in range(14)]
        self.ents = []

    def ground(self, x0, x1, top):
        for x in range(x0, x1 + 1):
            for y in range(top, 14):
                self.g[y][x] = "=" if y == top else "#"

    def plat(self, x0, x1, row):
        for x in range(x0, x1 + 1):
            self.g[row][x] = "P"

    def ladder(self, x, r0, r1):
        for y in range(r0, r1 + 1):
            self.g[y][x] = "H"

    def spikes(self, x0, x1, row):
        for x in range(x0, x1 + 1):
            self.g[row][x] = "^"

    def pit(self, x0, x1):
        for x in range(x0, x1 + 1):
            for y in range(14):
                if self.g[y][x] in "=#":
                    self.g[y][x] = "."
            self.g[13][x] = "v"

    def wall(self, x, r0, r1):
        for y in range(r0, r1 + 1):
            self.g[y][x] = "#"

    def e(self, c, x, row):
        self.ents.append((ENT[c], x, row))


def stage_rooms():
    rooms = []
    # ---- stage 1: Pasta Fields
    a = Lvl()
    a.ground(0, 12, 11); a.e("S", 2, 10); a.e("m", 10, 10)
    a.pit(13, 15)
    a.ground(16, 26, 10); a.e("o", 22, 9)
    a.pit(27, 30); a.plat(28, 29, 8)
    a.ground(31, 40, 11); a.e("m", 35, 10); a.e("f", 38, 5)
    a.ground(41, 44, 11); a.ladder(44, 5, 10)
    a.ground(45, 52, 6); a.e("t", 50, 5)
    a.ground(53, 63, 11); a.e("m", 58, 10); a.e("h", 55, 10)
    rooms.append(("p1a", 1, a))
    b = Lvl()
    b.ground(0, 8, 11); b.e("S", 1, 10)
    b.spikes(9, 13, 12); b.ground(9, 13, 13); b.plat(10, 12, 8)
    b.ground(14, 22, 11); b.e("o", 18, 10); b.e("f", 20, 4)
    b.pit(23, 27); b.plat(25, 26, 9)
    b.ground(28, 34, 9); b.e("t", 32, 8)
    b.ground(35, 44, 11); b.e("m", 38, 10); b.e("m", 42, 10)
    b.pit(45, 48); b.plat(46, 47, 7)
    b.ground(49, 63, 11); b.e("f", 54, 5); b.e("h", 60, 10)
    rooms.append(("p1b", 1, b))
    c = Lvl(16)
    c.ground(0, 15, 11); c.wall(0, 0, 10); c.wall(15, 0, 10); c.e("S", 2, 10); c.e("B", 11, 9)
    rooms.append(("p1boss", 1, c))
    # ---- stage 2: Kitchen Factory
    a = Lvl()
    a.ground(0, 10, 11); a.e("S", 2, 10); a.e("t", 9, 10)
    a.spikes(11, 15, 12); a.ground(11, 15, 13); a.plat(12, 14, 8)
    a.ground(16, 24, 11); a.e("o", 20, 10); a.e("f", 23, 4)
    a.ground(25, 28, 11); a.ladder(28, 4, 10)
    a.ground(29, 38, 5); a.e("m", 33, 4); a.e("t", 37, 4)
    a.pit(39, 42); a.plat(40, 41, 6)
    a.ground(43, 63, 11); a.e("o", 47, 10); a.e("m", 52, 10); a.e("f", 57, 4); a.e("h", 61, 10)
    rooms.append(("p2a", 2, a))
    b = Lvl()
    b.ground(0, 6, 11); b.e("S", 1, 10)
    b.pit(7, 10); b.plat(8, 9, 8)
    b.ground(11, 19, 9); b.e("t", 16, 8)
    b.spikes(20, 26, 12); b.ground(20, 26, 13); b.plat(21, 22, 8); b.plat(24, 25, 6)
    b.ground(27, 38, 11); b.e("m", 31, 10); b.e("o", 35, 10); b.e("f", 37, 5)
    b.pit(39, 44); b.plat(40, 41, 8); b.plat(43, 44, 6)
    b.ground(45, 63, 11); b.e("t", 50, 10); b.e("m", 56, 10); b.e("h", 61, 10)
    rooms.append(("p2b", 2, b))
    c = Lvl(16)
    c.ground(0, 15, 11); c.wall(0, 0, 10); c.wall(15, 0, 10); c.plat(3, 4, 7); c.plat(11, 12, 7)
    c.e("S", 2, 10); c.e("B", 11, 9)
    rooms.append(("p2boss", 2, c))
    # ---- stage 3: Castello Minestrone
    a = Lvl()
    a.ground(0, 9, 11); a.e("S", 2, 10); a.e("m", 8, 10)
    a.pit(10, 14); a.plat(11, 12, 8); a.plat(14, 14, 6)
    a.ground(15, 22, 7); a.e("t", 20, 6)
    a.ground(23, 26, 11); a.ladder(23, 4, 6)
    a.ground(27, 36, 11); a.e("o", 30, 10); a.e("f", 34, 4); a.spikes(31, 32, 10)
    a.pit(37, 42); a.plat(38, 39, 8); a.plat(41, 42, 6)
    a.ground(43, 50, 8); a.e("t", 48, 7)
    a.ground(51, 63, 11); a.e("m", 55, 10); a.e("f", 59, 4); a.e("h", 62, 10)
    rooms.append(("p3a", 3, a))
    b = Lvl()
    b.ground(0, 7, 11); b.e("S", 1, 10)
    b.pit(8, 15); b.plat(9, 10, 9); b.plat(12, 13, 7); b.plat(15, 15, 9)
    b.ground(16, 25, 11); b.e("t", 19, 10); b.e("o", 23, 10)
    b.spikes(26, 31, 12); b.ground(26, 31, 13); b.plat(27, 28, 8); b.plat(30, 31, 8)
    b.ground(32, 40, 10); b.e("m", 35, 9); b.e("f", 38, 3)
    b.pit(41, 47); b.plat(42, 43, 7); b.plat(45, 46, 7)
    b.ground(48, 63, 11); b.e("t", 52, 10); b.e("m", 57, 10); b.e("h", 61, 10)
    rooms.append(("p3b", 3, b))
    c = Lvl(16)
    c.ground(0, 15, 11); c.wall(0, 0, 10); c.wall(15, 0, 10); c.e("S", 2, 10); c.e("B", 11, 5); c.e("Q", 13, 2)
    c.plat(12, 14, 3)
    rooms.append(("p3boss", 3, c))
    return rooms


def build_areas(s):
    """Make the engine areas; returns [(area name, stage, entity list)]."""
    out = []
    for name, st, L in stage_rooms():
        a = M.Area(name, L.w, L.h, s, music=5)
        rnd = random.Random(name)
        for y in range(14):
            for x in range(L.w):
                ch = L.g[y][x]
                if st == 1:
                    bg = "s1_sky1" if (y < 5 and rnd.random() < 0.08) else "s1_sky0"
                    if y == 8:
                        bg = "s1_hill0"
                    elif y > 8:
                        bg = "s1_hill2" if rnd.random() < 0.15 else "s1_hill1"
                else:
                    bg = f"s{st}_wall0"
                    r = rnd.random()
                    if r < (0.06 if st == 2 else 0.04):
                        bg = f"s{st}_wall1"
                    elif r < (0.1 if st == 2 else 0.055):
                        bg = f"s{st}_wall2"
                name_ = {"=": f"s{st}_top", "#": f"s{st}_fill{1 if rnd.random() < 0.12 else 0}", "P": f"s{st}_plat",
                         "H": f"s{st}_ladder", "^": f"s{st}_spike", ".": bg}.get(ch, bg)
                if ch == "v":
                    name_ = f"s3_soup{x % 2}" if st == 3 else f"s{st}_pit"
                a.ground(x, y, name_)
        out.append((name, st, L.ents))
    return out


# ---------------------------------------------------------------- sprites (OBJ palettes 0..5)
SPR_PALS = [
    # 0 Cannolino: shell golds, ricotta, chocolate chips, cannon steel, eyes
    [(0, 0, 0), (40, 24, 20), (248, 208, 128), (224, 160, 80), (168, 104, 48), (252, 248, 236), (220, 212, 196),
     (72, 44, 32), (176, 184, 200), (112, 120, 140), (64, 68, 84), (24, 20, 28), (255, 255, 255), (232, 96, 72),
     (120, 228, 255), (60, 140, 220)],
    # 1 enemies: meatball, sauce, olive, fork, pot, peas
    [(0, 0, 0), (32, 20, 24), (164, 92, 60), (120, 60, 40), (220, 64, 48), (96, 132, 56), (60, 88, 40),
     (200, 204, 216), (136, 140, 156), (60, 60, 72), (36, 36, 44), (120, 200, 72), (255, 255, 255), (248, 216, 96),
     (0, 0, 0), (0, 0, 0)],
    # 2 bosses 1-2: meatball giant, cheese grater knight
    [(0, 0, 0), (32, 20, 24), (176, 100, 64), (128, 68, 44), (88, 44, 32), (232, 72, 52), (255, 236, 120),
     (240, 196, 64), (188, 148, 40), (208, 212, 224), (140, 148, 164), (84, 92, 108), (255, 255, 255), (40, 36, 48),
     (0, 0, 0), (0, 0, 0)],
    # 3 Barone Brodo: copper pot, lid, mustache, soup
    [(0, 0, 0), (28, 18, 22), (232, 148, 88), (196, 108, 60), (140, 72, 40), (180, 184, 196), (120, 124, 140),
     (36, 28, 32), (248, 152, 56), (224, 84, 40), (255, 255, 255), (248, 216, 168), (200, 40, 48), (0, 0, 0), (0, 0, 0),
     (0, 0, 0)],
    # 4 Pirouetta: dress, skin, hair, tiara
    [(0, 0, 0), (40, 24, 36), (252, 176, 212), (232, 120, 176), (176, 72, 128), (252, 220, 196), (224, 176, 148),
     (96, 56, 36), (64, 36, 24), (255, 224, 96), (255, 255, 255), (120, 200, 255), (0, 0, 0), (0, 0, 0), (0, 0, 0),
     (0, 0, 0)],
    # 5 shots and effects
    [(0, 0, 0), (40, 32, 24), (255, 255, 240), (252, 240, 176), (248, 200, 96), (120, 228, 255), (60, 160, 240),
     (255, 168, 72), (240, 88, 40), (255, 236, 160), (120, 200, 72), (60, 140, 52), (232, 64, 56), (255, 255, 255),
     (0, 0, 0), (0, 0, 0)],
]


def A(w, h):
    return np.zeros((h, w), np.int32)


def outline(a, col=1):
    o = a.copy()
    h, w = a.shape
    for y in range(h):
        for x in range(w):
            if a[y, x] == 0:
                for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0)):
                    yy, xx = y + dy, x + dx
                    if 0 <= yy < h and 0 <= xx < w and a[yy, xx] not in (0, col):
                        o[y, x] = col
                        break
    return o


def disc(a, cx, cy, r, c):
    h, w = a.shape
    for y in range(h):
        for x in range(w):
            if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                a[y, x] = c


def cannolino(pose, step=0, shoot=False):
    """16x32 frame (feet at the bottom). pose: stand, run, jump, climb, hurt."""
    a = A(16, 32)
    by = 8                                  # top of the body
    lift = -1 if (pose == "run" and step == 1) else 0
    # ricotta cream piped out of the top of the shell, with chocolate chips
    disc(a, 7, by + 2 + lift, 4.2, 5)
    a[by + lift:by + 2 + lift, 4:11] = 5
    a[by + 1 + lift, 5] = 7
    a[by + 3 + lift, 9] = 7
    a[by + 2 + lift, 7] = 6
    # the fried shell: a fat tube, ridged
    for y in range(by + 5, by + 18):
        a[y + lift, 3:12] = 3
        a[y + lift, 3] = 4
        a[y + lift, 11] = 4
        if y % 3 == 0:
            a[y + lift, 4:11] = 4
        a[y + lift, 4] = 2 if y % 3 else 4
    # face
    a[by + 8 + lift, 5:7] = 12
    a[by + 8 + lift, 8:10] = 12
    a[by + 9 + lift, 6] = 11
    a[by + 9 + lift, 9] = 11
    if pose == "hurt":
        a[by + 8 + lift, 5:10] = 11
        a[by + 12 + lift, 6:9] = 13
    else:
        a[by + 12 + lift, 6:9] = 7
    # arm cannon on the right (facing right)
    cx0 = 11
    if shoot or pose in ("stand", "run", "jump"):
        a[by + 10 + lift:by + 14 + lift, cx0:cx0 + 4] = 8
        a[by + 10 + lift, cx0:cx0 + 4] = 9
        a[by + 13 + lift, cx0:cx0 + 4] = 10
        if shoot:
            a[by + 11 + lift:by + 13 + lift, 15] = 10
    # back hand
    a[by + 12 + lift, 2] = 2
    # legs
    ly = by + 18 + lift
    if pose == "jump":
        a[ly:ly + 3, 4:6] = 7
        a[ly + 1:ly + 3, 9:11] = 7
        a[ly + 3, 3:6] = 11
        a[ly + 3, 9:12] = 11
    elif pose == "climb":
        a[ly:ly + 4, 4:6] = 7
        a[ly:ly + 2, 9:11] = 7
        a[ly + 4, 3:6] = 11
        a[ly + 2, 9:12] = 11
        a[by + 4:by + 8, 2:4] = 2      # arms up the ladder
        a[by + 4:by + 8, 11:13] = 2
    elif pose == "run":
        off = (-2, 0, 2)[step % 3]
        a[ly:ly + 4, 5 + min(0, off):7 + min(0, off)] = 7
        a[ly:ly + 4, 9 + max(0, off) - 1:11 + max(0, off) - 1] = 7
        a[ly + 4 if ly + 4 < 32 else 31, 4 + min(0, off):7 + min(0, off)] = 11
        a[ly + 4 if ly + 4 < 32 else 31, 8 + max(0, off):11 + max(0, off)] = 11
    else:
        a[ly:ly + 4, 5:7] = 7
        a[ly:ly + 4, 9:11] = 7
        a[min(31, ly + 4), 4:7] = 11
        a[min(31, ly + 4), 9:12] = 11
    a = np.roll(a, 32 - (ly + 5) if ly + 5 < 32 else 0, axis=0)
    return outline(a)


def meatball(step):
    a = A(16, 16)
    disc(a, 7.5, 9, 6, 2)
    for (x, y) in ((5, 7), (9, 10), (6, 12), (10, 6)):
        a[y, x] = 3
    a[3:6, 4:12] = 4                      # sauce on top
    a[5, 4 + step] = 4
    a[8, 5:7] = 12
    a[8, 9:11] = 12
    a[8, 6] = 10
    a[8, 10] = 10
    a[14:16, 3 + step:6 + step] = 10
    a[14:16, 10 - step:13 - step] = 10
    return outline(a)


def olive(step):
    a = A(16, 16)
    disc(a, 7.5, 9 - step, 5.5, 5)
    disc(a, 9.5, 9 - step, 2, 4)
    a[6 - step, 4:7] = 6
    a[8 - step, 5:7] = 12
    a[8 - step, 6] = 10
    a[14, 5:11] = 10 if step == 0 else 0
    return outline(a)


def fork(step):
    a = A(16, 16)
    a[7:9, 1:9] = 7
    for y in (4, 7, 10) if step == 0 else (5, 7, 9):
        a[y:y + 1, 9:15] = 8
    a[4:11, 9] = 7
    a[6, 3] = 12
    a[6, 4] = 10
    a[2 + step, 2:6] = 12                 # little wings
    a[12 - step, 2:6] = 12
    return outline(a)


def pot(step):
    a = A(16, 16)
    a[6:15, 2:14] = 9
    a[6, 1:15] = 8
    a[14, 2:14] = 10
    a[8:10, 0:2] = 9
    a[8:10, 14:16] = 9
    a[4 - step:6 - step, 4:12] = 8        # the lid lifts when it fires
    a[3 - step, 7:9] = 7
    a[10, 5:7] = 12
    a[10, 9:11] = 12
    return outline(a)


def health():
    a = A(16, 16)
    disc(a, 7.5, 9, 4.5, 5)              # a dollop of ricotta (palette 0 cream)
    disc(a, 6.5, 8, 2, 12)
    return outline(a)


def shots():
    """small ricotta pellet (8x8 in a 16 cell), charged blast (16x16), enemy pea, explosion x2."""
    small = A(16, 16)
    disc(small, 7.5, 7.5, 2.5, 3)
    disc(small, 7, 7, 1.2, 2)
    big = A(16, 16)
    disc(big, 7.5, 7.5, 6, 6)
    disc(big, 7.5, 7.5, 4.5, 5)
    disc(big, 7.5, 7.5, 2.5, 13)
    pea = A(16, 16)
    disc(pea, 7.5, 7.5, 3, 10)
    disc(pea, 6.5, 6.5, 1, 13)
    ex = []
    for r in (4, 7):
        e = A(16, 16)
        for k in range(8):
            ang = k * np.pi / 4
            disc(e, 7.5 + np.cos(ang) * r, 7.5 + np.sin(ang) * r, 2, 7 if k % 2 else 9)
        disc(e, 7.5, 7.5, r / 2, 8)
        ex.append(e)
    return [outline(small), outline(big), outline(pea)] + [outline(e) for e in ex]


def boss_meat(step):
    """Polpettone: a giant meatball golem, 32x32."""
    a = A(32, 32)
    disc(a, 15.5, 17 - step, 12, 2)
    rnd = random.Random(1)
    for _ in range(40):
        x, y = rnd.randrange(6, 26), rnd.randrange(8, 28)
        if a[y, x] == 2:
            a[y, x] = 3
    a[5 - step:10 - step, 6:26] = 5
    disc(a, 10, 14 - step, 3, 12)
    disc(a, 21, 14 - step, 3, 12)
    disc(a, 11, 14 - step, 1.5, 13)
    disc(a, 22, 14 - step, 1.5, 13)
    a[21 - step:23 - step, 11:21] = 4
    a[28:32, 6:12] = 4
    a[28:32, 20:26] = 4
    return outline(a)


def boss_grater(step):
    """Grattugia Cavaliere: a cheese-grater knight with a wedge of cheese for a shield."""
    a = A(32, 32)
    a[4:28, 9:23] = 9
    for y in range(7, 26, 3):
        for x in range(11, 22, 3):
            a[y, x] = 11
    a[4:6, 9:23] = 10
    a[2:4, 13:19] = 10                     # the handle loop
    a[10, 12:15] = 12
    a[10, 18:21] = 12
    a[11, 13] = 13
    a[11, 19] = 13
    for y in range(12, 24):              # cheese shield
        w = (y - 12) // 2
        a[y, 2:3 + w] = 7
    a[18, 4] = 8
    a[28:32, 10:14 + step] = 11
    a[28:32, 18 - step:22] = 11
    return outline(a)


def boss_barone(step):
    """Barone Brodo: a copper soup pot with a grand black mustache, steam and a ladle."""
    a = A(32, 32)
    a[10:28, 4:28] = 3
    a[10:12, 4:28] = 2
    a[26:28, 4:28] = 4
    a[14:18, 0:4] = 3
    a[14:18, 28:32] = 3
    a[6 - step:10 - step, 3:29] = 5        # the lid, lifting
    a[4 - step:6 - step, 13:19] = 6
    a[16, 9:13] = 10
    a[16, 19:23] = 10
    a[17, 10:12] = 7
    a[17, 20:22] = 7
    for x in range(6, 26):               # the mustache
        y = 21 + int(abs(x - 15.5) / 4)
        a[y - 1:y + 1, x] = 7
    a[22:24, 14:18] = 12
    if step:
        a[1:4, 8:10] = 11
        a[0:3, 22:24] = 11
    return outline(a)


def pirouetta(step):
    a = A(16, 32)
    disc(a, 7.5, 9, 3.5, 5)               # face
    a[4:7, 4:12] = 7                      # hair bun
    disc(a, 7.5, 4, 2, 8)
    a[3, 5:11] = 9                        # tiara
    a[2, 7] = 9
    a[9, 6] = 1
    a[9, 9] = 1
    a[11, 7:9] = 3
    a[13:18, 6:10] = 2                    # bodice
    for y in range(18, 23):              # tutu
        w = 3 + (y - 18)
        a[y, 8 - w:8 + w] = 3 if y % 2 else 2
    a[13:16, 2:6] = 5 if step else 0     # arms up for the pirouette
    a[13:16, 10:14] = 5
    a[23:30, 6:8] = 5
    a[23:28, 9:11] = 5 if step else 0
    a[30:32, 5:9] = 4
    return outline(a)


def sheet():
    """Sprite sheet, 128 px wide (16 tiles), 256 px tall (512 tiles: both name tables).  Returns (array, frames)."""
    sh = np.zeros((256, 128), np.int32)
    fr = {}
    cells16x32 = []
    for name, a in (("stand", cannolino("stand")), ("run0", cannolino("run", 0)), ("run1", cannolino("run", 1)),
                    ("run2", cannolino("run", 2)), ("jump", cannolino("jump")), ("climb", cannolino("climb")),
                    ("hurt", cannolino("hurt")), ("stand_s", cannolino("stand", shoot=True)),
                    ("run0_s", cannolino("run", 0, True)), ("run1_s", cannolino("run", 1, True)),
                    ("run2_s", cannolino("run", 2, True)), ("jump_s", cannolino("jump", shoot=True)),
                    ("prin0", pirouetta(0)), ("prin1", pirouetta(1))):
        cells16x32.append((name, a))
    # 16x32 frames: 8 per 4-tile-row band (columns of 2 tiles), bands at rows 0 and 4
    for k, (name, a) in enumerate(cells16x32):
        bx, by = (k % 8) * 16, (k // 8) * 32
        sh[by:by + 32, bx:bx + 16] = a
        fr[name] = (by // 8) * 16 + bx // 8
    # 16x16 cells from row 8 (tile 128): enemies, shots, effects
    smalls = [("meat0", meatball(0)), ("meat1", meatball(1)), ("olive0", olive(0)), ("olive1", olive(1)),
              ("fork0", fork(0)), ("fork1", fork(1)), ("pot0", pot(0)), ("pot1", pot(1)), ("health", health())]
    for k, a in enumerate(shots()):
        smalls.append((["shot", "blast", "pea", "boom0", "boom1"][k], a))
    for k, (name, a) in enumerate(smalls):
        bx, by = (k % 8) * 16, 64 + (k // 8) * 16
        sh[by:by + 16, bx:bx + 16] = a
        fr[name] = (by // 8) * 16 + bx // 8
    # 32x32 bosses from row 12 (tile 192) and the second name table
    bigs = [("meatb0", boss_meat(0)), ("meatb1", boss_meat(1)), ("grat0", boss_grater(0)), ("grat1", boss_grater(1)),
            ("baro0", boss_barone(0)), ("baro1", boss_barone(1))]
    for k, (name, a) in enumerate(bigs):
        bx, by = (k % 4) * 32, 96 + (k // 4) * 32
        sh[by:by + 32, bx:bx + 32] = a
        fr[name] = (by // 8) * 16 + bx // 8
    return sh, fr


def emit(MA, plat_info, area_ids):
    import gw_m7 as G
    sh, fr = sheet()
    data = G.sheet_bytes(sh)
    MA.blob("pl_spr", data)
    MA.blob("pl_spr_pal", b"".join(G.palb(p, 16) for p in SPR_PALS))
    MA.table("pl_spr_ptr", ["lo:pl_spr", "bank:pl_spr", len(data), "lo:pl_spr_pal", "bank:pl_spr_pal"])
    for n, t in fr.items():
        MA.define(f"PF_{n.upper()}", t)
    for i, n in enumerate(E_NAMES):
        MA.define(n, i)
    # rooms: area id, stage, entity offset, entity count
    ents, rooms = [], []
    for name, st, el in plat_info:
        rooms += [area_ids[name], st, len(ents) // 3, len(el)]
        for (k, x, y) in el:
            ents += [k, x, y]
    MA.btable("pl_rooms", rooms)
    MA.btable("pl_ents", ents or [0])
    MA.define("PL_ROOMS", len(plat_info))
