"""Characters (16x32 frames) and animals (16x16), drawn procedurally.

Character palette layout: 0 clear, 1 outline, 2-3 skin, 4-5 hair, 6-7 shirt, 8-9 pants/skirt, 10 shoes,
11 white, 12-13 accent (hat, apron, bow), 14 blush, 15 extra.
Frames: 0-2 down (stand, step, step), 3-5 up, 6-8 side (facing right; left is mirrored),
9-11 tool swing down/up/side, 12 holding an item up (down-facing)."""
from __future__ import annotations

from gfxkit import Pic
from snesgfx import pal_bytes, tile4

OUTL = (84, 52, 76)
WHITE = (248, 248, 240)
BLUSH = (255, 160, 172)

SKINS = {"light": [(255, 228, 204), (244, 192, 168)], "tan": [(244, 196, 156), (220, 160, 124)],
         "brown": [(196, 136, 100), (164, 108, 80)], "deep": [(140, 96, 72), (112, 76, 60)]}


class Look:
    def __init__(self, name, skin="light", hair=((120, 72, 40), (88, 52, 32)), hair_style="short",
                 shirt=((80, 140, 220), (56, 104, 180)), pants=((60, 72, 120), (44, 52, 92)), shoes=(80, 52, 40),
                 accent=((200, 60, 60), (150, 40, 44)), extra=(76, 56, 84), hat=None, skirt=False, beard=False,
                 glasses=False, apron=False, size=1, extra_style=None):
        self.__dict__.update(locals())
        del self.__dict__["self"]

    def palette(self):
        s = SKINS[self.skin]
        cols = [(0, 0, 0), OUTL, s[0], s[1], self.hair[0], self.hair[1], self.shirt[0], self.shirt[1], self.pants[0],
                self.pants[1], self.shoes, WHITE, self.accent[0], self.accent[1], BLUSH, self.extra]
        return cols


def _body(p, L, d, step, tool=False, hold=False):
    """Cute chibi: a big round head (14x13) with shiny eyes and blush, a small soft-shaded body.
    d: 0 down, 1 up, 2 side (facing right).  step: 0 stand, 1 / 2 walking."""
    cx = 8
    bob = 1 if step else 0
    small = 0 if L.size else 2          # kids are a little shorter
    top = 1 + bob + small
    # ---- legs and shoes
    ly = 25
    if d == 2:
        fwd, back = ((9, 5) if step == 1 else (5, 9) if step == 2 else (7, 7))
        p.rect(back, ly, back + 2, 29, 9)
        p.rect(fwd, ly, fwd + 2, 29, 8)
        p.rect(back, 30, back + 3, 31, 10)
        p.rect(fwd, 30, fwd + 3, 31, 10)
    else:
        l_up = 1 if step == 1 else 0
        r_up = 1 if step == 2 else 0
        p.rect(5, ly, 7, 29 - l_up, 8)
        p.rect(9, ly, 11, 29 - r_up, 9 if d == 0 else 8)
        p.rect(4, 30 - l_up, 7, 31 - l_up, 10)
        p.rect(9, 30 - r_up, 12, 31 - r_up, 10)
    if L.skirt:
        p.rect(4, 22, 12, 26, 8)
        p.rect(3, 25, 13, 26, 9)
    # ---- body: rounded shirt with a shaded side
    by = 17 + bob + small // 2
    p.rect(4, by, 12, 25, 6)
    p.rect(5, by - 1, 11, by - 1, 6)
    p.rect(10, by, 12, 25, 7)
    p.rect(4, 24, 12, 25, 7)
    if d != 1:
        p.rect(7, by - 1, 9, by, 11 if not L.apron else 12)
    if L.apron and d != 1:
        p.rect(5, by + 2, 11, 25, 12)
        p.rect(9, by + 2, 11, 25, 13)
    # ---- arms
    if tool:
        if d == 2:
            p.rect(9, by + 1, 14, by + 3, 6)
            p.rect(14, by, 15, by + 3, 2)
        elif d == 0:
            p.rect(2, by + 1, 4, by + 5, 7)
            p.rect(12, by + 1, 14, by + 5, 7)
            p.rect(6, by + 6, 10, by + 7, 2)
        else:
            p.rect(2, by - 2, 4, by + 2, 7)
            p.rect(12, by - 2, 14, by + 2, 7)
    elif hold:
        p.rect(2, by - 7, 4, by + 1, 6)
        p.rect(12, by - 7, 14, by + 1, 6)
        p.rect(2, by - 8, 4, by - 7, 2)
        p.rect(12, by - 8, 14, by - 7, 2)
    else:
        sw = 1 if step == 1 else (-1 if step == 2 else 0)
        if d == 2:
            p.rect(7 + sw, by + 1, 9 + sw, by + 6, 7)
            p.rect(7 + sw, by + 7, 9 + sw, by + 7, 2)
        else:
            p.rect(2, by + 1, 3, by + 6 - (sw > 0), 7)
            p.rect(13, by + 1, 14, by + 6 - (sw < 0), 7)
            p.rect(2, by + 7 - (sw > 0), 3, by + 7 - (sw > 0), 2)
            p.rect(13, by + 7 - (sw < 0), 14, by + 7 - (sw < 0), 2)
    # ---- head: big and round, shaded on the right/bottom
    hy = top
    p.ellipse(cx, hy + 7, 7, 6.6, 2)
    for y in range(hy + 3, hy + 14):
        for x in range(10, 16):
            if p.get(x, y) == 2 and ((x - cx) / 7) ** 2 + ((y - hy - 7) / 6.6) ** 2 > 0.45:
                p.set(x, y, 3)
    p.rect(5, hy + 13, 11, hy + 13, 3)
    # ---- hair (with a shine)
    hs = L.hair_style
    if d == 1:
        p.ellipse(cx, hy + 6, 7.3, 6.6, 4)
        p.rect(1, hy + 6, 15, hy + 11, 4)
        p.rect(2, hy + 10, 14, hy + 11, 5)
        p.set(5, hy + 3, 11 if hs != "bald" else 4)
    else:
        p.ellipse(cx, hy + 3.6, 7.3, 4.4, 4)
        if d == 0:
            p.rect(1, hy + 3, 2, hy + 9, 4)
            p.rect(14, hy + 3, 15, hy + 9, 4)
            for x in range(3, 14, 3):
                p.set(x, hy + 6, 4)
                p.set(x + 1, hy + 5, 4)
            p.rect(3, hy + 2, 13, hy + 2, 4)
        else:
            p.rect(1, hy + 2, 6, hy + 10, 4)
            p.set(8, hy + 6, 4)
            p.set(9, hy + 5, 4)
        p.rect(4, hy + 1, 6, hy + 1, 11 if hs != "bald" else 4)   # shine
        p.set(12, hy + 3, 5)
        p.set(13, hy + 4, 5)
    if hs == "long":
        if d == 1:
            p.rect(1, hy + 9, 15, hy + 17, 4)
            p.rect(1, hy + 16, 15, hy + 17, 5)
        elif d == 0:
            p.rect(0, hy + 5, 2, hy + 16, 4)
            p.rect(14, hy + 5, 16, hy + 16, 4)
            p.set(0, hy + 16, 5)
        else:
            p.rect(0, hy + 5, 5, hy + 16, 4)
            p.rect(0, hy + 15, 5, hy + 16, 5)
    elif hs == "ponytail":
        if d == 1:
            p.rect(6, hy + 10, 10, hy + 17, 4)
            p.rect(7, hy + 16, 9, hy + 18, 5)
        elif d == 2:
            p.ellipse(1.5, hy + 8, 2, 4.5, 4)
        else:
            p.disc(14.5, hy + 4, 1.6, 12)
    elif hs == "bun":
        p.disc(cx, hy - 0.5, 3.2, 4)
        p.set(7, hy - 2, 11)
    elif hs == "bald":
        p.ellipse(cx, hy + 3.6, 7.3, 4.4, 2)
        p.set(5, hy + 2, 11)
        if d != 1:
            p.rect(1, hy + 5, 2, hy + 9, 4)
            p.rect(14, hy + 5, 15, hy + 9, 4)
        else:
            p.rect(1, hy + 8, 15, hy + 11, 4)
    elif hs == "mohawk":
        # shaved sides, a ridge down the middle, long at the back
        p.ellipse(cx, hy + 3.6, 7.3, 4.4, 2)
        if d == 1:
            p.rect(6, hy - 3, 10, hy + 15, 4)
            p.rect(6, hy + 13, 10, hy + 15, 5)
        elif d == 0:
            p.rect(6, hy - 4, 10, hy + 2, 4)
            p.rect(7, hy - 4, 9, hy - 3, 11)
            p.rect(2, hy + 3, 2, hy + 7, 5)
            p.rect(14, hy + 3, 14, hy + 7, 5)
        else:
            p.rect(5, hy - 2, 11, hy + 1, 4)
            p.rect(9, hy + 1, 12, hy + 14, 4)
            p.rect(10, hy + 12, 12, hy + 14, 5)
            p.set(7, hy - 2, 11)
    elif hs == "spiky":
        for x in range(2, 15, 3):
            p.set(x, hy - 1, 4)
            p.set(x + 1, hy - 2, 4)
            p.set(x + 1, hy - 1, 4)
    elif hs == "curly":
        for x, y in ((2, 3), (5, 0), (8, -1), (11, 0), (14, 3), (1, 7), (15, 7)):
            p.disc(x, hy + y + 1, 2.3, 4)
        p.set(6, hy, 11)
    elif hs == "longcurly":
        # long curly hair: a cloud of curls on top that falls past the shoulders
        top_curls = ((2, 3), (5, 0), (8, -1), (11, 0), (14, 3))
        if d == 1:
            side_curls = ((1, 8), (4, 9), (8, 10), (12, 9), (15, 8), (2, 13), (6, 14), (10, 14), (14, 13), (4, 17), (8, 18), (12, 17))
        elif d == 0:
            side_curls = ((0, 7), (16, 7), (0, 11), (16, 11), (1, 15), (15, 15), (1, 18), (15, 18))
        else:
            side_curls = ((1, 6), (0, 10), (2, 13), (1, 16), (4, 17), (3, 9))
        if d == 1:
            p.ellipse(8, hy + 9, 7.5, 9, 4)       # seen from behind it's all hair
        elif d == 2:
            p.ellipse(3.5, hy + 10, 3.5, 8, 4)
        for x, y in top_curls + side_curls:
            p.disc(x, hy + y + 1, 2.3, 4)
        for x, y in side_curls[::2]:
            p.set(int(x), hy + y + 2, 5)
        p.set(6, hy, 11)
        p.set(9, hy - 1, 11)
    # ---- face
    if d == 0:
        for ex in (4, 10):
            p.rect(ex, hy + 7, ex + 1, hy + 9, 15)
            p.set(ex, hy + 7, 11)            # eye shine
        p.rect(3, hy + 10, 4, hy + 10, 14)
        p.rect(11, hy + 10, 12, hy + 10, 14)
        p.rect(7, hy + 11, 8, hy + 11, 1)    # smile
        p.set(6, hy + 10, 1)
        p.set(9, hy + 10, 1)
        if L.glasses:
            for ex in (3, 9):
                p.rect(ex, hy + 6, ex + 3, hy + 6, 1)
                p.rect(ex, hy + 10, ex + 3, hy + 10, 1)
                p.set(ex, hy + 7, 1); p.set(ex, hy + 8, 1); p.set(ex, hy + 9, 1)
                p.set(ex + 3, hy + 7, 1); p.set(ex + 3, hy + 8, 1); p.set(ex + 3, hy + 9, 1)
            p.rect(7, hy + 7, 8, hy + 7, 1)
    elif d == 2:
        p.rect(11, hy + 7, 12, hy + 9, 15)
        p.set(11, hy + 7, 11)
        p.rect(12, hy + 10, 13, hy + 10, 14)
        p.set(13, hy + 11, 1)
        if L.glasses:
            p.rect(10, hy + 6, 13, hy + 6, 1)
            p.rect(10, hy + 10, 13, hy + 10, 1)
    if L.beard and d != 1:
        if d == 0:
            p.ellipse(8, hy + 11.5, 5, 2.8, 4)
            p.rect(7, hy + 10, 8, hy + 10, 2)
        else:
            p.ellipse(11.5, hy + 11.5, 3.5, 2.8, 4)
    # ---- hats
    if L.hat == "straw":
        p.ellipse(cx, hy + 3, 8.4, 1.8, 12)
        p.ellipse(cx, hy + 1.4, 5.2, 3, 12)
        p.rect(3, hy + 2, 12, hy + 2, 13)
        p.set(5, hy, 11)
    elif L.hat == "cap":
        p.ellipse(cx, hy + 2.2, 6.6, 3.4, 12)
        p.rect(2, hy + 3, 14, hy + 4, 12)
        p.set(5, hy + 1, 11)
        if d == 0:
            p.rect(3, hy + 5, 13, hy + 5, 13)
        elif d == 2:
            p.rect(9, hy + 4, 16, hy + 5, 13)
    elif L.hat == "bow":
        p.disc(11, hy + 1, 1.8, 12)
        p.disc(14, hy + 1, 1.8, 12)
        p.set(12, hy + 1, 13)
    elif L.hat == "bandana":
        p.rect(1, hy + 1, 15, hy + 3, 12)
        p.rect(1, hy + 3, 15, hy + 3, 13)
        for x in range(3, 14, 4):
            p.set(x, hy + 2, 11)
    elif L.hat == "top":
        p.rect(3, hy - 5, 12, hy + 2, 12)
        p.rect(0, hy + 2, 15, hy + 3, 12)
        p.rect(3, hy, 12, hy, 13)
        p.set(5, hy - 4, 11)
    p.outline(1)


def char_frames(L):
    frames = []
    for d in range(3):
        for step in range(3):
            p = Pic(16, 32)
            _body(p, L, d, step)
            frames.append(p)
    for d in range(3):
        p = Pic(16, 32)
        _body(p, L, d, 0, tool=True)
        frames.append(p)
    p = Pic(16, 32)
    _body(p, L, 0, 0, hold=True)
    frames.append(p)
    return frames


def fight_frames(L):
    """Dirt Road Brawler poses, all facing right (flipped in game): idle, walk x2, punch, kick, block, hit, down."""
    by = 17 if L.size else 18
    out = []
    for step in (0, 1, 2):
        p = Pic(16, 32)
        _body(p, L, 2, step)
        out.append(p)
    p = Pic(16, 32)                         # punch: arm straight out, fist at the edge
    _body(p, L, 2, 0, tool=True)
    p.rect(9, by + 1, 15, by + 3, 6)
    p.rect(14, by, 15, by + 4, 2)
    out.append(p)
    p = Pic(16, 32)                         # kick: front leg up and out
    _body(p, L, 2, 2)
    p.rect(9, 23, 15, 25, 8)
    p.rect(14, 22, 15, 26, 10)
    out.append(p)
    p = Pic(16, 32)                         # block: arms crossed up in front
    _body(p, L, 2, 0)
    p.rect(10, by - 3, 13, by + 4, 7)
    p.rect(11, by - 4, 13, by - 3, 2)
    out.append(p)
    p = Pic(16, 32)                         # hit: arms up, knocked back
    _body(p, L, 0, 0, hold=True)
    out.append(p)
    p = Pic(16, 32)                         # down: slumped to the ground
    q = Pic(16, 32)
    _body(q, L, 0, 0, hold=True)
    p.blit(q, 0, 10)
    out.append(p)
    return out


def frame_bytes(pic):
    """A 16x32 frame = 4 rows x 2 tiles, stored row by row (each row 64 bytes) for the engine's DMA."""
    out = bytearray()
    for ty in range(pic.h // 8):
        for tx in range(2):
            out += tile4(pic.tile(tx, ty))
    return bytes(out)


# ---------------------------------------------------------------- animals 16x16 (animal palette)
ANIMAL_PAL = [(0, 0, 0), OUTL, (248, 244, 232), (220, 212, 196),    # 2-3 white fur
              (200, 140, 80), (160, 104, 60),                       # 4-5 ginger
              (90, 64, 52), (60, 44, 40),                           # 6-7 brown/black
              (244, 168, 168), (232, 200, 96), (232, 96, 72),       # 8 pink 9 yellow 10 red comb
              (120, 120, 132), (180, 180, 190), (255, 255, 255), (64, 160, 72), (40, 40, 48)]


def guinea_pig(coat, frame, facing):
    """coat: (main, patch) colour indices.  facing: 0 down 1 up 2 side.  frame: 0/1 walk."""
    main, patch = coat
    p = Pic(16, 16)
    if facing == 2:
        p.ellipse(8, 10, 6.5, 4.5, main)
        p.ellipse(10, 9, 3.5, 3, patch)
        p.ellipse(13, 9, 2.5, 2.5, main)
        p.set(14, 8, 1)
        p.set(15, 10, 8)
        p.set(11, 6, 8)
        if frame:
            p.set(4, 14, 1); p.set(10, 14, 1)
        else:
            p.set(5, 14, 1); p.set(11, 14, 1)
    else:
        p.ellipse(8, 9, 5, 6, main)
        p.ellipse(8, 9 if facing else 11, 3.5, 3, patch)
        if facing == 0:
            p.set(6, 6, 1); p.set(10, 6, 1); p.set(8, 8, 8)
            p.set(4, 4, 8); p.set(12, 4, 8)
        p.set(5 + frame, 15, 1); p.set(10 - frame, 15, 1)
    p.outline(1)
    return p


def chicken(color, frame, facing):
    p = Pic(16, 16)
    body, shade = color
    if facing == 2:
        p.ellipse(7, 10, 5, 4, body)
        p.ellipse(11, 6, 2.5, 2.5, body)
        p.rect(13, 6, 14, 6, 9)
        p.rect(10, 3, 11, 3, 10)
        p.set(11, 5, 1)
        p.ellipse(5, 10, 3, 2, shade)
        p.set(7 - frame, 15, 9); p.set(9 + frame, 15, 9)
    else:
        p.ellipse(8, 10, 5, 5, body)
        p.ellipse(8, 5, 3, 3, body)
        p.rect(7, 2, 9, 2, 10)
        if facing == 0:
            p.set(7, 5, 1); p.set(9, 5, 1); p.rect(8, 6, 8, 7, 9)
        p.set(6 + frame, 15, 9); p.set(10 - frame, 15, 9)
    p.outline(1)
    return p


def cow(frame, facing):
    p = Pic(16, 16)
    p.ellipse(8, 9, 7, 5.5, 2)
    p.ellipse(5, 8, 2.5, 2, 6)
    p.ellipse(11, 11, 2.5, 2, 6)
    if facing == 2:
        p.ellipse(14, 7, 2, 2.5, 2)
        p.set(15, 8, 8)
    p.set(4 + frame, 15, 1); p.set(11 - frame, 15, 1)
    p.outline(1)
    return p


def slime(frame, tint):
    """A wobbly slime: tint 0 green, 1 blue (colours from the animal palette)."""
    body, dark = ((14, 15) if tint == 0 else (12, 11))
    p = Pic(16, 16)
    sq = 1 if frame else 0
    p.ellipse(8, 10 + sq * 0.5, 6.5 + sq, 5 - sq, body)
    p.ellipse(6, 8, 2.5, 1.5, 13)
    p.set(6, 10, 1); p.set(10, 10, 1)
    p.set(6, 9, 13); p.set(10, 9, 13)
    p.rect(3, 14, 13, 14, dark)
    p.outline(1)
    return p


def bat(frame):
    p = Pic(16, 16)
    p.ellipse(8, 8, 3, 3, 7)
    for side in (-1, 1):
        for t in range(1, 7):
            y = 6 + (t // 2 if frame else -(t // 2) + 2)
            p.set(8 + side * (2 + t), y, 6)
            p.set(8 + side * (2 + t), y + 1, 7)
    p.set(7, 7, 10); p.set(9, 7, 10)
    p.outline(1)
    return p


PIG_COATS = [(4, 2), (2, 6), (6, 4), (3, 4), (7, 2), (4, 6), (2, 4), (6, 2)]


def animal_frames():
    """16x16 frames: pigs (8 coats x 3 facings x 2 steps), chickens (white/brown), cow."""
    out = []
    for coat in PIG_COATS:
        for f in range(3):
            for st in range(2):
                out.append(guinea_pig(coat, st, f))
    for col in ((2, 3), (4, 5)):
        for f in range(3):
            for st in range(2):
                out.append(chicken(col, st, f))
    for f in range(3):
        for st in range(2):
            out.append(cow(st, f))
    # monsters: green slime, blue slime, bat (2 frames each)
    for tint in (0, 1):
        for st in range(2):
            out.append(slime(st, tint))
    for st in range(2):
        out.append(bat(st))
    for fn in (rock_crab, ghost, dust_sprite, shadow_brute):
        for st in range(2):
            out.append(fn(st))
    return out


# deeper mine monsters (animal palette: 11-12 greys, 13 white, 15 near-black, 10 red, 9 yellow, 2-3 pale)
def rock_crab(frame):
    p = Pic(16, 16)
    for side in (-1, 1):
        for k in range(3):
            x = 8 + side * (4 + k)
            p.line(8, 11, x, 14 - (frame if k == 1 else 0), 10)
    p.ellipse(8, 9, 6, 4.5, 11)
    p.ellipse(7, 8, 4, 3, 12)
    p.set(5, 6, 13)
    p.set(6, 11, 15); p.set(10, 11, 15)
    p.outline(1)
    return p


def ghost(frame):
    p = Pic(16, 16)
    p.ellipse(8, 7, 5, 5.5, 13)
    p.rect(3, 7, 13, 13, 13)
    for x in range(3, 14, 3):
        p.set(x + frame, 14, 13)
    p.rect(10, 5, 12, 12, 3)
    p.rect(6, 6, 6, 8, 15); p.rect(10, 6, 10, 8, 15)
    p.rect(7, 10, 9, 11, 15)
    p.outline(1)
    return p


def dust_sprite(frame):
    p = Pic(16, 16)
    r = 4.5 + frame * 0.6
    p.disc(8, 9, r, 10)
    p.disc(7, 8, r - 2, 9)
    for (x, y) in ((3, 5), (13, 6), (2, 12), (14, 12), (8, 3)):
        p.set(x, y + frame, 9)
    p.disc(6, 8, 1.4, 13); p.disc(10, 8, 1.4, 13)
    p.set(6, 8, 15); p.set(10, 8, 15)
    p.outline(1)
    return p


def shadow_brute(frame):
    p = Pic(16, 16)
    p.ellipse(8, 9, 7, 6, 12)
    p.ellipse(9, 10, 5, 4, 11)
    p.rect(2, 9, 4, 15 - frame, 11)
    p.rect(12, 9, 14, 14 + frame, 11)
    p.rect(4, 3, 5, 5, 7); p.rect(11, 3, 12, 5, 7)
    p.rect(5, 7, 6, 8, 10); p.rect(10, 7, 11, 8, 10)
    p.rect(6, 11, 10, 11, 9)
    p.outline(1)
    return p


def small_bytes(pic):
    out = bytearray()
    for ty in range(2):
        for tx in range(2):
            out += tile4(pic.tile(tx, ty))
    return bytes(out)


# ---------------------------------------------------------------- the cast
# Rebecca and her partner from Moonlight Holler, the Holler folks, Austin from Convenience Store, and new neighbours.
CAST = [
    # Rebecca (from her photo): fair skin, dark brown wavy shoulder-length hair, grey tee, mustard work apron
    Look("rebecca", "light", ((74, 46, 32), (52, 32, 24)), "long", ((150, 150, 156), (116, 116, 124)),
         ((60, 64, 84), (44, 48, 64)), apron=True, accent=((214, 164, 52), (176, 130, 36))),
    Look("sam", "tan", ((52, 40, 36), (36, 28, 28)), "short", ((96, 160, 96), (68, 124, 72)),
         ((84, 72, 60), (64, 52, 44)), hat="cap", accent=((220, 120, 60), (180, 88, 44))),
    Look("pearl", "light", ((224, 224, 232), (184, 184, 196)), "bun", ((168, 120, 200), (132, 88, 164)),
         ((120, 100, 160), (96, 76, 132)), skirt=True, glasses=True, apron=True, accent=((248, 236, 220), (220, 204, 184))),
    Look("amos", "tan", ((200, 200, 208), (160, 160, 172)), "short", ((52, 52, 64), (36, 36, 48)),
         ((52, 52, 64), (36, 36, 48)), beard=True, glasses=True, accent=((255, 255, 255), (220, 220, 232))),
    Look("hobbs", "tan", ((120, 120, 128), (90, 90, 100)), "bald", ((232, 224, 200), (200, 192, 168)),
         ((90, 70, 50), (70, 52, 38)), beard=True, apron=True, accent=((80, 120, 70), (60, 92, 52))),
    # Austin: the user's friend - Indo-Fijian, brown skin, long curly black hair
    Look("austin", "brown", ((44, 36, 40), (24, 20, 24)), "longcurly", ((220, 60, 60), (172, 40, 44)),
         ((60, 60, 80), (44, 44, 60)), accent=((40, 80, 160), (30, 60, 120)), extra=(52, 36, 32)),
    Look("ivy", "brown", ((40, 32, 36), (28, 22, 26)), "long", ((92, 140, 120), (68, 108, 92)),
         ((72, 60, 92), (56, 46, 72)), skirt=True, glasses=True),
    Look("daisy", "light", ((240, 200, 96), (208, 164, 64)), "ponytail", ((240, 160, 200), (208, 120, 168)),
         ((100, 140, 220), (76, 108, 184)), skirt=True, hat="bow", size=0, accent=((232, 80, 120), (196, 56, 96))),
    Look("june", "light", ((240, 200, 96), (208, 164, 64)), "bun", ((120, 180, 120), (92, 148, 92)),
         ((140, 110, 80), (112, 86, 62)), skirt=True, apron=True),
    Look("wendell", "tan", ((200, 200, 208), (160, 160, 172)), "short", ((176, 92, 60), (140, 68, 44)),
         ((70, 90, 130), (52, 68, 100)), hat="straw", beard=False, accent=((204, 168, 96), (170, 136, 72))),
    Look("gus", "tan", ((232, 232, 236), (196, 196, 204)), "bald", ((60, 110, 150), (44, 84, 120)),
         ((90, 84, 70), (70, 64, 54)), beard=True, hat="cap", accent=((200, 180, 120), (164, 148, 96))),
    Look("rosa", "brown", ((60, 32, 28), (44, 24, 22)), "curly", ((180, 40, 60), (140, 28, 48)),
         ((40, 40, 48), (28, 28, 36)), skirt=True, accent=((248, 200, 96), (220, 164, 64))),
    Look("marlow", "deep", ((40, 36, 36), (28, 24, 24)), "short", ((240, 244, 248), (204, 212, 224)),
         ((70, 80, 100), (52, 60, 78)), glasses=True),
    Look("hattie", "light", ((200, 80, 40), (160, 60, 32)), "bun", ((120, 110, 100), (92, 84, 76)),
         ((80, 60, 48), (60, 44, 36)), hat="bandana", apron=True, accent=((60, 60, 70), (44, 44, 52))),
    Look("earl", "brown", ((32, 28, 28), (24, 20, 20)), "short", ((200, 160, 60), (164, 128, 44)),
         ((70, 80, 110), (52, 60, 84)), beard=True, hat="cap", accent=((200, 80, 60), (164, 56, 44))),
    Look("jesse", "light", ((44, 36, 32), (32, 26, 24)), "long", ((60, 60, 70), (44, 44, 52)),
         ((60, 70, 110), (44, 52, 84))),
    Look("lena", "tan", ((150, 60, 120), (116, 44, 92)), "short", ((240, 220, 120), (208, 184, 88)),
         ((90, 110, 160), (70, 86, 128)), skirt=True),
    Look("jim", "tan", ((40, 36, 36), (28, 24, 24)), "short", ((70, 50, 90), (52, 36, 70)),
         ((40, 40, 48), (28, 28, 36)), hat="top", beard=True, accent=((32, 32, 40), (24, 24, 30))),
    # Stephen (the user): mohawk with the long back
    Look("stephen", "light", ((40, 30, 26), (26, 20, 18)), "mohawk", ((36, 36, 44), (24, 24, 30)),
         ((50, 56, 80), (36, 40, 60)), beard=True),
    Look("stephenjr", "light", ((92, 60, 40), (66, 42, 28)), "short", ((240, 180, 60), (208, 144, 40)),
         ((70, 100, 160), (52, 76, 124)), size=0),
    # Eric: Walton Market blue vest over a white shirt, glasses, ex game developer
    Look("eric", "tan", ((70, 52, 40), (50, 36, 28)), "short", ((40, 96, 176), (28, 72, 140)),
         ((70, 70, 84), (52, 52, 64)), glasses=True, accent=((240, 240, 236), (204, 204, 200))),
]


# the farmer you make yourself: every hair style with pants or a skirt (colours come from the palette at run time)
FARMER_STYLES = ["short", "long", "ponytail", "curly", "longcurly", "bun"]
SKIN_OPTS = [SKINS["light"], SKINS["tan"], SKINS["brown"], SKINS["deep"]]
HAIR_OPTS = [((136, 72, 40), (100, 52, 32)), ((44, 36, 40), (24, 20, 24)), ((240, 200, 96), (208, 164, 64)),
             ((200, 80, 40), (160, 60, 32)), ((150, 100, 60), (116, 76, 44)), ((224, 224, 232), (184, 184, 196)),
             ((240, 140, 180), (200, 104, 148)), ((96, 140, 220), (68, 104, 184))]
SHIRT_OPTS = [((220, 80, 80), (176, 56, 60)), ((96, 160, 96), (68, 124, 72)), ((80, 140, 220), (56, 104, 180)),
              ((240, 200, 96), (208, 164, 64)), ((184, 112, 216), (136, 80, 172)), ((248, 168, 200), (220, 128, 168)),
              ((240, 240, 236), (204, 204, 200)), ((70, 70, 84), (48, 48, 60))]


def farmer_sheets():
    out = []
    for style in FARMER_STYLES:
        for skirt in (False, True):
            L = Look("farmer", "light", HAIR_OPTS[0], style, SHIRT_OPTS[0], ((70, 90, 150), (52, 66, 116)), skirt=skirt)
            out.append(b"".join(frame_bytes(f) for f in char_frames(L)))
    return out


def kid_sheets():
    out = []
    for style in FARMER_STYLES:
        for skirt in (False, True):
            L = Look("kid", "light", HAIR_OPTS[0], style, SHIRT_OPTS[0], ((70, 90, 150), (52, 66, 116)), skirt=skirt,
                     size=0)
            out.append(b"".join(frame_bytes(f) for f in char_frames(L)))
    return out


def baby(frame, kind):
    """16x16, item palette colours: skin 15 (tan), white 2, pink 14, outline 1, hair 6.  kind 0 crib, 1 crawling."""
    p = Pic(16, 16)
    if kind == 0:
        p.rect(1, 6, 14, 15, 5)          # the crib
        p.rect(2, 7, 13, 14, 2)
        for x in range(2, 14, 3):
            p.rect(x, 4, x, 7, 5)
        p.disc(8, 9, 3.2, 15)            # baby face
        p.set(7, 9, 1); p.set(9, 9, 1)
        p.set(6, 10, 14); p.set(10, 10, 14)
        p.rect(4, 12, 12, 14, 14)        # blanket
        if frame:
            p.set(8, 11, 1)
    else:
        p.ellipse(8, 11, 5, 3.5, 2)      # onesie
        p.disc(8, 6, 3.6, 15)
        p.rect(5, 3, 11, 3, 6)
        p.set(7, 6, 1); p.set(9, 6, 1)
        p.set(6, 7, 14); p.set(10, 7, 14)
        p.set(3 + frame, 14, 15); p.set(12 - frame, 14, 15)
    p.outline(1)
    return p


def baby_frames():
    """16x32 actor frames (blank top half) in the item palette: crib x2, crawling x2."""
    out = []
    for k in (0, 1):
        for f in (0, 1):
            big = Pic(16, 32)
            big.blit(baby(f, k), 0, 16)
            out.append(big)
    return out


def all_characters():
    """name -> (palette bytes, frame bytes for 13 frames)"""
    out = {}
    for L in CAST:
        frames = char_frames(L)
        out[L.name] = (pal_bytes(L.palette()), b"".join(frame_bytes(f) for f in frames), frames, L.palette())
    return out


def preview(path="/tmp/cast.png"):
    from PIL import Image
    sc = 3
    img = Image.new("RGB", (13 * 18 * sc, len(CAST) * 34 * sc), (120, 180, 120))
    for i, L in enumerate(CAST):
        pal = L.palette()
        for j, fpic in enumerate(char_frames(L)):
            for y in range(32):
                for x in range(16):
                    c = fpic.get(x, y)
                    if c:
                        for a in range(sc):
                            for b in range(sc):
                                img.putpixel(((j * 18 + x) * sc + a, (i * 34 + y) * sc + b), pal[c])
    img.save(path)
    img2 = Image.new("RGB", (16 * 18 * sc, 6 * 18 * sc), (120, 180, 120))
    for j, fpic in enumerate(animal_frames()):
        for y in range(16):
            for x in range(16):
                c = fpic.get(x, y)
                if c:
                    for a in range(sc):
                        for b in range(sc):
                            img2.putpixel((((j % 16) * 18 + x) * sc + a, ((j // 16) * 18 + y) * sc + b), ANIMAL_PAL[c])
    img2.save("/tmp/animals.png")


if __name__ == "__main__":
    preview()
