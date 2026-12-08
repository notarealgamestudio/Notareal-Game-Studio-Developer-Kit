#!/usr/bin/env python3
"""Original art for the NOTAREAL SNES street-basketball engine: court tiles (BG1, 4bpp), players / ball / hoop / cursor sprites (OBJ, 4bpp, 16x16), palettes.
Everything is drawn here from rectangles; no copied game art.

Sprite frames (16x16, 8 per row on the 128x32 sheet; `piece()` in main.c maps frame -> tile as (f&7)*2 + (f>>3)*32):
  0 stand   1 run A   2 run B   3 shoot/jump shot   4 dunk (both arms up)   5 ball   6 shadow   7 hoop   8 marker
Colours: 0 clear 1 skin 2 jersey 3 trim 4 shorts 5 outline/shoe 6 hair 7 white 8 ball 9 ball line 10 marker 11 rim 12 shadow 13 steel.
The team palette only rewrites indexes 1..4 (skin / jersey / trim / shorts), so everything else is shared by both teams."""
import shutil, os
os.makedirs('build', exist_ok=True)
for f in ('font.bin', 'logo_tiles.bin', 'logo_map.bin', 'logo_pal.bin'): shutil.copy('../side2d/build/' + f, 'build/' + f)
def rgb(r, g, b): return (r >> 3) | (g >> 3) << 5 | (b >> 3) << 10
def tile4(px, x0, y0, w):
    t = bytearray(32)
    for y in range(8):
        for x in range(8):
            v = px[(y0 + y) * w + x0 + x] & 15
            for p in range(4):
                if v >> p & 1: t[(p >> 1) * 16 + y * 2 + (p & 1)] |= 0x80 >> x
    return bytes(t)
# ---------------- BG tiles (8x8 each, palette: 0 black, 1 wood light, 2 wood dark, 3 white, 4 wall, 5 crowd a, 6 crowd b, 7 post grey)
def T(fn):
    t = [[0] * 8 for _ in range(8)]
    fn(t); return t
def fill(c): return lambda t: [t[y].__setitem__(x, c) for y in range(8) for x in range(8)]
def wood(a, b, joint=3):
    # plank floor: dark seam on the bottom row, a staggered end joint, mid-tone grain flecks
    def f(t):
        for y in range(8):
            for x in range(8): t[y][x] = a
        for x in range(8): t[7][x] = b
        for y in range(7): t[y][joint] = b
        t[2][6 if joint < 4 else 1] = 8; t[4][1 if joint < 4 else 5] = 8; t[5][5 if joint < 4 else 2] = 8
    return f
def hl(t):
    wood(1, 2)(t)
    for x in range(8): t[3][x] = 3; t[4][x] = 3
def vl(t):
    wood(1, 2)(t)
    for y in range(8): t[y][3] = 3; t[y][4] = 3
def corner(h0, h1, v0, v1):
    def f(t):
        wood(1, 2)(t)
        for x in range(h0, h1): t[3][x] = 3; t[4][x] = 3
        for y in range(v0, v1): t[y][3] = 3; t[y][4] = 3
    return f
def crowd(skin, shirt, hair=14):
    # a seated fan: hair, face, shoulders in a team-coloured shirt on the dark stand wall
    def f(t):
        fill(4)(t)
        for x in range(2, 6): t[1][x] = hair
        for y in (2, 3):
            for x in range(2, 6): t[y][x] = skin
        for y in range(4, 8):
            for x in range(1, 7): t[y][x] = shirt
        t[2][3] = 4; t[2][5 - 1 + 1] = skin
    return f
def adboard(t):
    fill(14)(t)
    for x in range(8): t[1][x] = 15; t[6][x] = 15
    for x in (2, 3, 5): t[3][x] = 3; t[4][x] = 3
tiles = [T(fill(4)), T(wood(1, 2, 3)), T(wood(1, 2, 7)), T(hl), T(vl), T(corner(3, 8, 3, 8)), T(corner(0, 5, 3, 8)), T(corner(3, 8, 0, 5)), T(corner(0, 5, 0, 5)), T(crowd(9, 5)), T(crowd(10, 6)), T(corner(0, 8, 3, 8)), T(corner(0, 8, 0, 5)), T(crowd(11, 12)), T(crowd(9, 13)), T(adboard)]
NT = len(tiles); (WALL, WA, WB, HL, VL, TL, TR, BL, BR, CA, CB, TD, TU, CC, CD, AD) = range(NT)
bg = bytearray()
for t in tiles: bg += tile4([v for row in t for v in row], 0, 0, 8)
MAPW = 32; M = [[WALL] * MAPW for _ in range(32)]
for y in range(5, 11):
    for x in range(MAPW): M[y][x] = (CA, CB, CC, CD)[((x * 7 + y * 3 + (x >> 2)) & 3)]
for x in range(MAPW): M[11][x] = AD
for y in range(12, 28):
    for x in range(MAPW): M[y][x] = WA if (x + y) & 1 else WB
X0, X1, Y0, Y1 = 1, 30, 12, 26
for x in range(X0 + 1, X1): M[Y0][x] = HL; M[Y1][x] = HL
for y in range(Y0 + 1, Y1): M[y][X0] = VL; M[y][X1] = VL
M[Y0][X0] = TL; M[Y0][X1] = TR; M[Y1][X0] = BL; M[Y1][X1] = BR
cx = 15; M[Y0][cx] = TD; M[Y1][cx] = TU
for y in range(Y0 + 1, Y1): M[y][cx] = VL
# the two keys: a box on each end line, centred on the middle of that line (row 19 = y 152..159,
# the same line the hoops are stood on), with the free-throw line at the inner edge
KY0, KY1 = 16, 22
for (xa, xb, inside) in ((X0, X0 + 6, 1), (X1 - 6, X1, -1)):       # the paint boxes
    ya, yb = KY0, KY1
    for x in range(min(xa, xb) + (1 if inside > 0 else 0), max(xa, xb) + (0 if inside > 0 else 1)): M[ya][x] = HL; M[yb][x] = HL
    xe = xb if inside > 0 else xa
    for y in range(ya + 1, yb): M[y][xe] = VL
    M[ya][xe] = TR if inside > 0 else TL; M[yb][xe] = BR if inside > 0 else BL
bgmap = bytearray()
for row in M:
    for t in row: bgmap += bytes([t & 255, 0])
bgpal = [rgb(0, 0, 0), rgb(200, 144, 90), rgb(176, 120, 72), rgb(240, 240, 240), rgb(43, 51, 80), rgb(120, 70, 110), rgb(70, 90, 150), rgb(150, 150, 160), rgb(168, 108, 64), rgb(226, 178, 140), rgb(150, 100, 70), rgb(200, 60, 60), rgb(70, 160, 90), rgb(230, 190, 60), rgb(30, 34, 52), rgb(190, 40, 50)]
open('build/bg_tiles.bin', 'wb').write(bg); open('build/bg_map.bin', 'wb').write(bgmap)
open('build/bg_pal.bin', 'wb').write(b''.join(v.to_bytes(2, 'little') for v in bgpal))
# ---------------- sprites: 16x16 frames on a 128x32 sheet (8 per row). colours: 1 skin 2 jersey 3 trim 4 shorts 5 outline/shoe 6 hair 7 white 8 ball 9 ball line 10 marker 11 rim 12 shadow 13 steel
SW, SH = 128, 32; sheet = [0] * (SW * SH)
def put(f, x, y, c):
    if 0 <= x < 16 and 0 <= y < 16: sheet[((f // 8) * 16 + y) * SW + (f % 8) * 16 + x] = c
class Spr:
    """A 16x16 frame, drawn shape-first and then given a one-pixel dark outline so it reads at 256x224."""
    def __init__(self): self.g = [[0] * 16 for _ in range(16)]
    def px(self, x, y, c):
        if 0 <= x < 16 and 0 <= y < 16: self.g[y][x] = c
    def rect(self, x, y, w, h, c):
        for j in range(h):
            for i in range(w): self.px(x + i, y + j, c)
    def ell(self, cx, cy, rx, ry, c):
        for y in range(-ry, ry + 1):
            for x in range(-rx, rx + 1):
                if (x * x) * (ry * ry) + (y * y) * (rx * rx) <= (rx * rx) * (ry * ry): self.px(cx + x, cy + y, c)
    def row(self, y, x0, x1, c):
        for x in range(x0, x1 + 1): self.px(x, y, c)
    def outline(self, c=5):
        add = []
        for y in range(16):
            for x in range(16):
                if self.g[y][x]: continue
                for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                    nx, ny = x + dx, y + dy
                    if 0 <= nx < 16 and 0 <= ny < 16 and self.g[ny][nx]: add.append((x, y)); break
        for x, y in add: self.g[y][x] = c
    def stamp(self, f):
        for y in range(16):
            for x in range(16): put(f, x, y, self.g[y][x])

def figure(dx=0, arm=0, legs=0, up=0, head=0):
    """A player: head with hair and eyes, jersey with trim, shorts, two arms and two legs, all outlined.
    arm 0 both down, 1 shooting (right arm up), 2 both up (dunk/block), 3 left arm up.
    legs 0 together, 1 stride left, 2 stride right, 3 tucked (airborne).
    up lifts the whole figure, head tilts the head/arms for a run lean."""
    s = Spr()
    hy = 1 - up + head
    # ---- head: hair, face, two eyes; the face is 6 wide so it reads at 1x
    s.rect(5 + dx, hy + 1, 6, 5, 1)
    s.row(hy + 1, 6 + dx, 9 + dx, 6)
    s.row(hy + 2, 5 + dx, 10 + dx, 6)
    s.px(6 + dx, hy + 3, 6); s.px(9 + dx, hy + 3, 6)          # eyes
    s.px(7 + dx, hy + 5, 1); s.px(8 + dx, hy + 5, 1)          # chin stays skin
    # ---- torso: jersey with a trim band and a shoulder line
    s.rect(4 + dx, hy + 6, 8, 6, 2)
    s.row(hy + 6, 5 + dx, 10 + dx, 2)
    s.row(hy + 11, 4 + dx, 11 + dx, 3)                        # trim band on the hem
    s.px(4 + dx, hy + 7, 3); s.px(11 + dx, hy + 7, 3)         # shoulder shading
    # ---- arms (skin, with a jersey sleeve at the shoulder)
    ax0, ax1 = 2 + dx, 12 + dx
    if arm in (1, 3):
        if arm == 1: s.rect(ax1, hy + 1, 2, 6, 1); s.rect(ax1, hy + 6, 2, 3, 1); s.rect(ax0, hy + 7, 2, 4, 1)
        else: s.rect(ax0, hy + 1, 2, 6, 1); s.rect(ax0, hy + 6, 2, 3, 1); s.rect(ax1, hy + 7, 2, 4, 1)
    elif arm == 2:
        s.rect(ax0 - 1, hy + 1, 2, 6, 1); s.rect(ax1 + 1, hy + 1, 2, 6, 1)
    else:
        s.rect(ax0, hy + 7, 2, 4, 1); s.rect(ax1, hy + 7, 2, 4, 1)
    # ---- shorts and legs
    s.rect(4 + dx, hy + 12, 8, 2, 4)
    s.px(7 + dx, hy + 13, 5); s.px(8 + dx, hy + 13, 5)        # the split between the legs
    ly = hy + 14
    if legs == 0:
        s.rect(5 + dx, ly, 2, 2 - up, 1); s.rect(9 + dx, ly, 2, 2 - up, 1)
        s.row(15, 4 + dx, 6 + dx, 5); s.row(15, 9 + dx, 11 + dx, 5)
    elif legs == 1:
        s.rect(4 + dx, ly, 2, 2, 1); s.rect(9 + dx, ly - 1, 2, 1, 1); s.rect(10 + dx, ly, 2, 1, 1)
        s.row(15, 3 + dx, 5 + dx, 5); s.row(15, 10 + dx, 12 + dx, 5)
    elif legs == 2:
        s.rect(9 + dx, ly, 2, 2, 1); s.rect(5 + dx, ly - 1, 2, 1, 1); s.rect(4 + dx, ly, 2, 1, 1)
        s.row(15, 10 + dx, 12 + dx, 5); s.row(15, 3 + dx, 5 + dx, 5)
    else:                                                     # airborne: knees up, both feet off the floor
        s.rect(6 + dx, ly, 2, 1, 1); s.rect(9 + dx, ly, 2, 1, 1)
        s.row(ly + 1, 5 + dx, 7 + dx, 5); s.row(ly + 1, 8 + dx, 10 + dx, 5)
    s.outline()
    return s
figure().stamp(0)                                              # stand
figure(dx=1, legs=1, head=-1).stamp(1)                         # run A
figure(dx=-1, legs=2, head=0).stamp(2)                         # run B
figure(arm=1).stamp(3)                                         # shooting: shooting hand up, guide hand up
figure(arm=2, legs=3, up=1).stamp(4)                           # dunk / rebound: both arms up, feet off the floor
# ---- the ball: an orange sphere with the seams, not a square
s = Spr(); s.ell(8, 8, 5, 5, 8)
for y in range(4, 13): s.px(8, y, 9)                            # the seam straight across the ball
s.row(8, 4, 12, 9)                                              # ...and the one round its middle
s.row(5, 7, 9, 9); s.row(11, 7, 9, 9)                           # the two curved panel seams
s.px(5, 7, 9); s.px(11, 7, 9); s.px(5, 9, 9); s.px(11, 9, 9)
s.outline()
s.stamp(5)
# ---- the floor shadow under a player
s = Spr(); s.ell(8, 13, 5, 2, 12); s.ell(8, 13, 3, 1, 12); s.stamp(6)
# ---- the hoop: a backboard standing ON the end line (sprite columns 0..1) with the rim reaching into the court
# and the net hanging under it.  The rim's middle is sprite row 7 / column 8, so main.c draws it at (HX-8, HFY-7).
s = Spr()
s.rect(0, 1, 2, 14, 7)                                          # the glass, seen edge on, standing on the baseline
s.row(0, 0, 1, 13); s.row(15, 0, 1, 13)                         # steel caps top and bottom
s.px(0, 1, 13); s.px(0, 14, 13)
s.px(2, 7, 5); s.px(2, 8, 5)                                    # the arm between the board and the rim
s.ell(9, 7, 6, 2, 11)                                           # the rim: an ellipse reaching into the court
s.ell(9, 7, 4, 1, 0)                                            # ...with the floor showing through the ring
s.ell(9, 8, 5, 1, 13)                                           # a shadow under the ring so it reads as round
s.row(9, 6, 12, 5)                                              # the net: a dark top band, white strands below
s.px(6, 10, 7); s.px(8, 10, 7); s.px(10, 10, 7); s.px(12, 10, 7)
s.px(7, 11, 7); s.px(9, 11, 13); s.px(11, 11, 7)
s.px(8, 12, 13); s.px(10, 12, 13)
s.stamp(7)
# ---- the marker: a solid arrowhead pointing down at the player you control
s = Spr()
for y, w in ((0, 8), (1, 8), (2, 6), (3, 6), (4, 4), (5, 2)):
    x0 = 8 - w // 2
    s.row(y, x0, x0 + w - 1, 10)
s.outline()
s.stamp(8)
obj = bytearray()
for ty in range(SH // 8):
    for tx in range(SW // 8): obj += tile4(sheet, tx * 8, ty * 8, SW)
open('build/obj_tiles.bin', 'wb').write(obj)
pal = lambda j: [0, rgb(232, 184, 140), j, 0, rgb(238, 238, 238), rgb(20, 20, 24), rgb(40, 28, 20), rgb(245, 245, 245), rgb(238, 130, 50), rgb(60, 30, 10), rgb(255, 226, 90), rgb(220, 50, 50), rgb(30, 30, 40), rgb(150, 150, 160), 0, 0]
def team(r, g, b):
    p = pal(rgb(r, g, b)); p[3] = rgb(max(0, r - 70), max(0, g - 70), max(0, b - 70)); return p
open('build/obj_pal.bin', 'wb').write(b''.join(v.to_bytes(2, 'little') for p in (team(232, 74, 74), team(60, 110, 230), team(232, 74, 74), team(60, 110, 230)) for v in p))
# text palettes (BG3, 2bpp): pal 0 white on clear, pal 1 gold, pal 2 grey
tp = []
for c in ((240, 240, 240), (255, 226, 90), (150, 150, 160), (255, 120, 120)): tp += [0, rgb(*c), rgb(30, 30, 40), rgb(0, 0, 0)]
open('build/txt_pal.bin', 'wb').write(b''.join(v.to_bytes(2, 'little') for v in tp))
print('bg tiles', NT, 'obj tiles', len(obj) // 32)
