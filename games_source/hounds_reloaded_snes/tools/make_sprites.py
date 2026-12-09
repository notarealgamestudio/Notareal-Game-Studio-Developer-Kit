#!/usr/bin/env python3
"""Programmatic sprite generation for Hounds: Reloaded (all art drawn by code)."""
import os, sys, math
import numpy as np
from PIL import Image
sys.path.insert(0, os.path.dirname(__file__))
from gfxlib import *
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, 'build'); os.makedirs(B, exist_ok=True)
PREV = os.path.join(B, 'preview'); os.makedirs(PREV, exist_ok=True)

# ------------------------------------------------------------------ palettes
SOLDIER_PAL = [hexc(h) for h in ['000000', '0b0d10', '262d33', '3c464e', '5a6670', '2f3428', '4a5040', 'c0282c',
                                 'ff6a50', '1c1e20', '4a4d52', '7c8088', 'a04030', '602820', '3a2c22', 'd6d2c0']]
# armor schemes (indices 2,3,4,5,6) for locker room cosmetics
ARMOR_SCHEMES = [
    ('HOUND GREY', ['262d33', '3c464e', '5a6670', '2f3428', '4a5040']),
    ('DESERT OPS', ['4a3c2a', '6e5a3e', '948058', '3a3424', '5a5038']),
    ('URBAN BLUE', ['1e2638', '2e3c58', '4a5e80', '262a34', '3c4458']),
    ('ARCTIC', ['5a6470', '8a96a2', 'c0cad2', '4a525a', '6e7880']),
    ('CRIMSON', ['3a1c1c', '5e2a2a', '8a3c38', '2a2626', '443838']),
    ('BLACK OPS', ['121418', '1e2228', '30363e', '16181c', '24282e']),
    ('DR. GRIN', ['9a9a92', 'cfcfc6', 'f2f2ea', '26262e', 'c02a2a']),     # Solid Hound skin: clown surgeon
    ('KIRA', ['8a2434', 'c8344c', 'ec7aa8', '262c52', 'e8b49a']),          # Solid Hound skin: anime operator
]
CLASS_ACCENT = [('a04030', '602820'), ('c09a30', '6a5418'), ('d8d8d0', '8a8a84'), ('607a40', '38482a')]  # assault tech spec support
TEAM_RED = ['3a1416', '5e2024', '8a3036', '2a2022', '443034']
TEAM_BLUE = ['14203a', '20345e', '30508a', '20242e', '30384a']
INFECTED_PAL = [hexc(h) for h in ['000000', '0c0808', '4a2420', '7a3c32', '9c5a48', '2a3040', '3e4860', '3a4030',
                                  '545c44', '6a1010', 'e0c040', 'c0e040', 'b0a890', '201814', '4a5048', 'e8d8b0']]
ALIEN_PAL = [hexc(h) for h in ['000000', '08100e', '1a302c', '2f4f4a', '4f7a6e', '301838', '5a2c66', '40e0d0',
                               'c0fff0', 'c8c0a0', '7a2a2a', '4a4e58', '7a7e88', 'ff3030', '101418', 'e0c040']]
FX_PAL = [hexc(h) for h in ['000000', '201008', 'e07020', 'ffd040', 'fff8e0', 'c02010', '303030', '505050',
                            '707070', '60c030', 'a0e060', '80c0ff', 'e0f0ff', '40e0ff', '6a6e74', 'a0a4aa']]
FLASH_PAL = [hexc(h) for h in ['000000', '806060', 'ffffff', 'ffffff', 'ffffff', 'fff0f0', 'fff0f0', 'ffffff',
                               'ffffff', 'f0f0f0', 'ffffff', 'ffffff', 'ffffff', 'ffffff', 'ffffff', 'ffffff']]
FROZEN_PAL = [hexc(h) for h in ['000000', '102040', '305080', '5080b0', '80b0e0', '304870', '5070a0', '6090c0',
                                '90c0f0', 'a0d0ff', 'c0e8ff', 'e0f4ff', 'b0d0f0', '203860', '7090b0', 'ffffff']]
SMOKE_PAL = [hexc(h) for h in ['000000', '101010', '202020', '303030', '3c3c3c', '484848', '545454', '606060',
                               '202830', '304048', '405868', '102018', '204030', '183018', '286028', '40a040']]

def sch(scheme):
    p = list(SOLDIER_PAL)
    for i, h in zip((2, 3, 4, 5, 6), scheme): p[i] = hexc(h)
    return p

# ------------------------------------------------------------------ soldier (side view, facing right) 16x32
def soldier_top(cls, aim, recoil=False, downed=False):
    c = Canvas(16, 16)
    if downed:
        # slumped, kneeling: head low
        c.ellipse(6, 9, 3.2, 3, 3); c.rect(4, 11, 10, 15, 3); c.rect(7, 8, 9, 9, 7)
        c.rect(5, 12, 9, 13, 4); c.line(9, 13, 13, 15, 10, 1)
        c.outline(1); return c
    bob = 0
    hx = 7 if aim != 2 else 6
    # backpack / class gear behind body
    if cls == 1:  # tech: backpack + antenna
        c.rect(1, 6, 4, 13, 5); c.rect(2, 7, 3, 12, 6); c.line(2, 6, 2, 0, 10); c.px(2, 0, 8); c.px(3, 9, 8)
    elif cls == 2:  # specialist: medic pack with cross
        c.rect(1, 7, 4, 13, 12); c.rect(2, 9, 3, 10, 7); c.px(2, 8, 7); c.px(2, 11, 7)
    elif cls == 3:  # support: hood/cloak
        c.poly([(3, 4), (6, 2), (5, 14), (2, 14)], 6)
    # torso
    c.rect(4, 8, 10, 15, 3)
    c.rect(7, 9, 10, 12, 4)        # chest plate
    c.rect(4, 14, 10, 15, 2)
    # head / helmet
    c.ellipse(hx + 0.5, 5, 3.4, 3.6, 3)
    c.rect(hx - 2, 2, hx + 2, 2, 4)
    c.rect(hx, 5, hx + 3, 6, 7); c.px(hx + 3, 5, 8)   # red visor
    c.rect(hx - 1, 7, hx + 2, 7, 2)
    # shoulder pad (assault: big with accent stripe)
    if cls == 0:
        c.ellipse(5.5, 9.5, 3.2, 2.6, 4); c.rect(3, 9, 8, 9, 12)
    else:
        c.ellipse(5.5, 9.5, 2.4, 2.0, 4)
    # weapon + arms
    rk = -1 if recoil else 0
    long_barrel = cls == 3
    if aim == 0:
        c.rect(6 + rk, 11, 14 + rk, 12, 10); c.rect(7 + rk, 10, 12 + rk, 10, 11); c.rect(5 + rk, 12, 7 + rk, 13, 9)
        if long_barrel: c.rect(14 + rk, 11, 15, 11, 10); c.rect(9, 9, 11, 9, 9)
        else: c.px(15 + rk, 11, 10)
        c.line(5, 10, 9 + rk, 12, 2, 2); c.line(9, 11, 12 + rk, 13, 2, 1)
        if cls == 0: c.rect(9, 12, 11, 15, 12); c.rect(9, 15, 11, 15, 13)   # arm shield
    elif aim == 1:
        c.line(6 + rk, 13, 14 + rk, 5, 10, 2); c.line(8, 11, 13 + rk, 6, 11, 1)
        if long_barrel: c.line(14, 5, 15, 4, 10)
        c.line(5, 10, 9, 11, 2, 2); c.line(9, 12, 11 + rk, 9, 2, 1)
        if cls == 0: c.rect(9, 12, 11, 15, 12)
    else:
        c.rect(9, 0 - rk, 10, 12, 10); c.rect(11, 2 - rk, 11, 9, 11); c.rect(8, 11, 10, 13, 9)
        c.line(5, 10, 9, 9, 2, 2)
        if cls == 0: c.rect(11, 10, 12, 14, 12)
    c.outline(1)
    return c

LEG_CYCLE = {  # (front foot x, back foot x, front knee lift, back knee lift)
    'idle': (9, 5, 0, 0), 'run1': (12, 3, 2, 0), 'run2': (9, 6, 0, 0), 'run3': (4, 11, 0, 2), 'run4': (7, 8, 1, 1),
    'jump': (10, 4, 4, 3),
}
def soldier_bottom(cls, frame):
    c = Canvas(16, 16)
    if frame == 'downed':
        c.rect(3, 0, 11, 3, 5); c.rect(2, 4, 13, 6, 5); c.rect(1, 6, 5, 8, 14); c.rect(10, 6, 14, 8, 14)
        c.outline(1); return c
    ff, bf, fl, bl = LEG_CYCLE[frame]
    hip = (7, 1)
    def leg(fx, lift, col, bootc):
        ky = 8 - lift; kx = (hip[0] + fx) / 2 + (1.5 if lift else 0.5)
        footy = 14 - lift * 1.2
        c.line(hip[0], hip[1] + 1, kx, ky, col, 3)
        c.line(kx, ky, fx, footy - 1, col, 3)
        c.rect(fx - 1, footy - 1, fx + 2, footy + 1, bootc)
    leg(bf, bl, 5, 14)
    c.rect(4, 0, 10, 3, 5); c.rect(4, 0, 10, 0, 14)   # hips + belt
    c.px(9, 1, 6); c.rect(5, 2, 6, 3, 6)              # pouch
    leg(ff, fl, 6, 14)
    c.outline(1)
    return c

# ------------------------------------------------------------------ infected (side view facing right) 16x32
def infected(kind, frame):
    c = Canvas(16, 32)
    step = frame % 2
    attack = frame == 2
    cloth, clothl = (5, 6) if kind in ('civilian', 'screamer', 'exploder', 'spitter') else (7, 8)
    if kind == 'stalker': cloth, clothl = 13, 2
    lean = {'runner': 3, 'stalker': 2, 'screamer': -1}.get(kind, 1)
    hy = 7 if kind != 'runner' else 9
    hx = 8 + lean
    # legs (shambling)
    lf = (10, 5) if step == 0 else (7, 9)
    for fx, col in ((lf[1], cloth), (lf[0], clothl)):
        c.line(7, 19, (7 + fx) / 2, 25, col, 3); c.line((7 + fx) / 2, 25, fx, 30, col, 2)
        c.rect(fx - 1, 30, fx + 1, 31, 2)
    # torso
    body_w = 4
    if kind == 'exploder':
        c.ellipse(8, 15, 5.5, 6, 3); c.ellipse(8, 16, 4, 4.5, 4)
        for (px_, py_) in ((6, 13), (10, 17), (8, 19), (11, 13)): c.px(px_, py_, 11); c.px(px_ + 1, py_, 10)
    else:
        c.poly([(5, 10), (5 + lean + body_w, 9), (10, 20), (4, 20)], cloth)
        c.line(6, 11, 6, 19, clothl)
        c.rect(4, 18, 10, 20, cloth)
        # torn shirt / exposed flesh
        c.px(8, 14, 3); c.px(9, 15, 3); c.px(7, 16, 2); c.px(8, 17, 9)
    if kind == 'spitter':
        c.ellipse(hx - 1, hy + 4, 2.8, 2.2, 11)
    # head
    c.ellipse(hx, hy, 2.8, 3.0, 3); c.px(hx - 1, hy - 2, 4)
    if kind == 'soldier':
        c.rect(hx - 3, hy - 3, hx + 2, hy - 2, 14); c.rect(hx - 3, hy - 1, hx - 3, hy, 14)
    else:
        c.rect(hx - 2, hy - 3, hx + 1, hy - 3, 13); c.px(hx - 3, hy - 2, 13)
    c.px(hx + 1, hy, 10); c.px(hx + 2, hy, 10)       # glowing eyes
    if kind == 'screamer':
        c.rect(hx + 1, hy + 1, hx + 2, hy + 3, 9)
    else:
        c.px(hx + 1, hy + 2, 9)
    # arms
    if kind == 'screamer':
        c.line(6, 11, 4, 3 + step, 3, 2); c.line(9, 11, 12, 3 + step, 3, 2)
    else:
        reach = 15 if attack else 13
        ay = 12 if attack else 13 + step
        c.line(6, 11, reach - 2, ay + 1, 2, 2)
        c.line(8, 11, reach, ay, 3, 2)
        if kind == 'stalker':
            c.line(reach, ay, reach + 1, ay - 3, 12); c.line(reach - 1, ay + 1, reach + 1, ay + 2, 12)
        else:
            c.px(reach, ay, 4)
    c.outline(1)
    if kind == 'runner':
        c.a = np.roll(c.a, 1, axis=0)
    return c

def crawler(frame):
    c = Canvas(16, 32)
    y0 = 20
    c.ellipse(8, y0 + 5, 6, 3, 3); c.ellipse(13, y0 + 4, 2.5, 2.5, 3); c.px(14, y0 + 3, 10); c.px(15, y0 + 4, 10)
    for i, (lx, ly) in enumerate(((3, 11), (6, 11), (10, 11), (13, 11))):
        off = (1 if (i + frame) % 2 else -1)
        c.line(lx, y0 + 6, lx + off, y0 + ly, 2, 1)
    c.px(7, y0 + 3, 9); c.px(9, y0 + 4, 2)
    c.outline(1)
    return c

def brute(frame):
    c = Canvas(32, 32)
    step = frame % 2; attack = frame == 2
    # legs
    for fx, col in (((10, 20) if step else (13, 18)), ):
        pass
    l1, l2 = (8, 20) if step == 0 else (12, 17)
    c.rect(l1 - 2, 22, l1 + 2, 30, 7); c.rect(l2 - 2, 22, l2 + 2, 30, 8); c.rect(l1 - 3, 30, l1 + 3, 31, 2); c.rect(l2 - 3, 30, l2 + 3, 31, 2)
    # massive torso
    c.ellipse(15, 15, 10, 9, 3); c.ellipse(16, 14, 7, 6, 4); c.rect(8, 18, 22, 23, 7)
    for p in ((11, 10), (18, 9), (21, 15), (13, 17)): c.ellipse(p[0], p[1], 1.6, 1.4, 9)
    # armor scraps
    c.rect(7, 8, 12, 11, 14); c.rect(19, 7, 24, 10, 14)
    # head (small, sunk)
    c.ellipse(22, 7, 3.5, 3.2, 3); c.px(24, 7, 10); c.px(25, 7, 10)
    # arms: huge fists
    if attack:
        c.line(22, 12, 29, 6, 3, 4); c.ellipse(29, 5, 3, 3, 2)
    else:
        c.line(22, 12, 27, 20, 3, 4); c.ellipse(27, 22, 3.2, 3.2, 2)
    c.line(9, 12, 4, 20, 2, 4); c.ellipse(4, 22, 3, 3, 2)
    c.outline(1)
    return c

# ------------------------------------------------------------------ aliens (alien palette)
def alien(kind, frame):
    c = Canvas(16, 32); step = frame % 2; attack = frame == 2
    if kind == 'hunter':
        # digitigrade legs
        for fx, col, k in ((4 + step * 2, 2, 0), (10 - step * 2, 3, 1)):
            c.line(7, 18, 9 + k, 23, col, 2); c.line(9 + k, 23, fx, 27, col, 2); c.line(fx, 27, fx + 1, 31, col, 2); c.px(fx + 2, 31, 9)
        c.poly([(4, 9), (11, 7), (12, 18), (5, 19)], 3); c.line(6, 10, 7, 17, 4)
        for y in (11, 14, 17): c.rect(5, y, 10, y, 2)
        c.poly([(9, 3), (15, 5), (12, 9), (8, 8)], 3); c.px(12, 6, 7); c.px(13, 6, 8)
        c.line(9, 3, 4, 0, 4)   # crest
        tip = 15 if attack else 13
        c.line(9, 10, tip, 13 - (3 if attack else 0), 9, 1); c.line(tip, 13 - (3 if attack else 0), tip - 2, 18, 9)
        c.line(6, 11, 3, 17, 9)
    elif kind == 'guard':
        c.rect(4, 20, 6, 30, 2); c.rect(9, 20, 11, 30, 3); c.rect(3 + step, 30, 7, 31, 11); c.rect(8, 30, 12 - step, 31, 11)
        c.rect(3, 9, 12, 20, 11); c.rect(4, 10, 11, 13, 12); c.rect(5, 15, 10, 19, 3)
        c.ellipse(8, 5, 3.5, 3.5, 11); c.rect(6, 5, 11, 6, 7); c.px(11, 5, 8)
        # plasma cannon arm
        c.rect(9, 12, 15, 15, 12); c.rect(14, 12, 15, 15, 7 if attack else 11); c.px(15, 13, 8)
        c.rect(2, 11, 4, 18, 3)
    else:  # commander
        c.rect(5, 20, 7, 30, 2); c.rect(9, 20, 11, 30, 3); c.rect(4, 30, 8, 31, 9); c.rect(9, 30, 12, 31, 9)
        c.poly([(1, 10), (5, 8), (7, 26), (1, 28)], 6); c.poly([(2, 12), (5, 10), (6, 24), (2, 26)], 5)  # membrane cape
        c.rect(5, 9, 11, 21, 3); c.rect(6, 10, 10, 14, 4); c.px(8, 12, 7)
        c.ellipse(8, 5, 3, 3.5, 3); c.poly([(6, 2), (8, 0), (10, 2)], 4); c.line(8, 0, 12, 0, 6); c.px(9, 5, 13); c.px(10, 5, 13)
        # staff
        sy = 2 if attack else 4
        c.line(13, sy, 13, 28, 9); c.ellipse(13, sy, 1.6, 1.6, 7); c.px(13, sy, 8)
        c.line(10, 13, 13, 12, 3, 2)
    c.outline(1)
    return c

# ------------------------------------------------------------------ bosses
def boss(n, frame):
    tell = frame == 1
    if n == 0:  # RAVAGER: soldier fused with alien tissue 48x48
        c = Canvas(48, 48)
        c.rect(14, 32, 20, 46, 11); c.rect(26, 32, 32, 46, 3); c.rect(12, 45, 21, 47, 1); c.rect(25, 45, 34, 47, 1)
        c.ellipse(23, 22, 14, 13, 11); c.ellipse(26, 20, 10, 9, 12); c.ellipse(18, 24, 8, 9, 10)
        for p in ((15, 18), (20, 28), (12, 26)): c.ellipse(p[0], p[1], 2.5, 2, 3)
        c.ellipse(30, 8, 6, 6, 11); c.rect(28, 7, 35, 9, 13); c.px(35, 8, 15)
        c.poly([(8, 14), (14, 10), (16, 20)], 4); c.poly([(30, 2), (24, 0), (27, 6)], 4)
        arm_y = 6 if tell else 26
        c.line(34, 16, 44, arm_y, 3, 5); c.poly([(42, arm_y - 4), (47, arm_y - 2), (46, arm_y + 6), (41, arm_y + 2)], 9)
        c.line(12, 18, 5, 30, 10, 5); c.ellipse(5, 32, 3, 3, 10)
        if tell: c.ellipse(24, 22, 3, 3, 7); c.px(24, 22, 8)
        c.outline(1); return c
    if n == 1:  # BURROWER: worm erupting 48x48
        c = Canvas(48, 48)
        for i in range(5):
            y = 44 - i * 8; x = 24 + int(math.sin(i * 0.9 + (1 if tell else 0)) * 4)
            c.ellipse(x, y, 13 - i, 6, 3 if i % 2 else 2); c.rect(x - 10 + i, y - 1, x + 10 - i, y - 1, 4)
        c.ellipse(24, 8, 11, 8, 3)
        mouth = 6 if tell else 3
        c.ellipse(24, 10, 7, mouth, 10)
        for tx in range(18, 31, 3): c.line(tx, 10 - mouth, tx + 1, 10 - mouth + 3, 9); c.line(tx, 10 + mouth, tx + 1, 10 + mouth - 3, 9)
        c.px(16, 5, 7); c.px(32, 5, 7); c.px(17, 5, 8); c.px(31, 5, 8)
        c.outline(1); return c
    if n == 2:  # WIDOW: spider 64x32 (hangs from above)
        c = Canvas(64, 32)
        c.line(32, 0, 32, 8, 9)
        for i, side in enumerate((-1, 1)):
            for k in range(4):
                bx = 32 + side * 6; kx = 32 + side * (14 + k * 5); ky = 6 + k * 2 - (3 if tell else 0)
                fx = 32 + side * (20 + k * 5); fy = 28 + (k % 2)
                c.line(bx, 14, kx, ky, 2, 2); c.line(kx, ky, fx, fy, 3, 2); c.px(fx, fy + 1, 9)
        c.ellipse(32, 15, 10, 8, 3); c.ellipse(32, 12, 6, 4, 6); c.ellipse(32, 22, 6, 5, 2)
        for ex in (28, 30, 34, 36): c.px(ex, 21, 13)
        if tell: c.ellipse(32, 13, 2, 2, 7)
        c.outline(1); return c
    if n == 3:  # EXPERIMENT: hybrid in restraints 48x48
        c = Canvas(48, 48)
        c.rect(6, 2, 8, 46, 11); c.rect(40, 2, 42, 46, 11); c.rect(6, 2, 42, 4, 12)
        c.ellipse(24, 26, 11, 15, 10); c.ellipse(24, 22, 8, 9, 3)
        for i in range(4): c.line(24, 26, 24 + math.cos(i * 1.6) * 12, 26 + math.sin(i * 1.6) * 12, 10 if tell else 5, 2)
        c.ellipse(24, 10, 5, 5, 10); c.px(22, 10, 15); c.px(26, 10, 15)
        c.line(13, 20, 7, 14, 12); c.line(35, 20, 41, 14, 12)
        c.rect(16, 40, 20, 47, 10); c.rect(28, 40, 32, 47, 10)
        if tell:
            for p in ((18, 30), (30, 28), (24, 36)): c.ellipse(p[0], p[1], 2, 2, 7)
        c.outline(1); return c
    if n == 4:  # HOWLER: quadruped 64x32 with sonic throat
        c = Canvas(64, 32)
        for lx in (12, 20, 40, 48):
            c.line(lx, 18, lx + (2 if tell else -2), 26, 2, 3); c.line(lx, 26, lx - 1, 31, 3, 2)
        c.ellipse(30, 15, 20, 8, 3); c.ellipse(30, 12, 15, 4, 4)
        for sx in range(14, 46, 5): c.poly([(sx, 8), (sx + 2, 3), (sx + 4, 8)], 9)
        c.ellipse(52, 12, 8, 6, 3); c.poly([(56, 14), (63, 16 if not tell else 22), (55, 18)], 10)
        c.px(55, 10, 13); c.px(57, 10, 13)
        c.ellipse(48, 19, 4, 3 if not tell else 5, 7 if tell else 6)
        c.line(10, 14, 2, 8, 3, 3)
        c.outline(1); return c
    if n == 5:  # BROODMOTHER: spawning sac 64x48 with central organ
        c = Canvas(64, 48)
        c.ellipse(32, 30, 28, 17, 5); c.ellipse(32, 28, 24, 14, 6)
        for p in ((14, 30), (50, 30), (22, 40), (42, 40), (32, 20)): c.ellipse(p[0], p[1], 4, 3, 10)
        core = 8 if tell else 6
        c.ellipse(32, 30, core, core, 7); c.ellipse(32, 30, core - 3, core - 3, 8)
        for i in range(5):
            x = 8 + i * 12; c.line(x, 12, x - 3 + i, 0, 3, 2)
        c.ellipse(32, 14, 7, 5, 3); c.px(29, 14, 13); c.px(35, 14, 13)
        c.outline(1); return c
    if n == 6:  # HARBINGER: alien commander 32x48
        c = Canvas(32, 48)
        c.poly([(2, 14), (12, 10), (14, 44), (0, 46)], 6); c.poly([(30, 14), (20, 10), (18, 44), (31, 46)], 6)
        c.poly([(4, 16), (12, 13), (13, 40), (3, 42)], 5)
        c.rect(11, 12, 21, 34, 3); c.rect(12, 13, 20, 20, 4); c.ellipse(16, 18, 2, 2, 7)
        c.rect(12, 34, 14, 46, 2); c.rect(18, 34, 20, 46, 2)
        c.ellipse(16, 7, 4.5, 5.5, 3); c.poly([(12, 4), (16, 0), (20, 4)], 4); c.px(14, 7, 13); c.px(18, 7, 13)
        if tell:
            c.ellipse(26, 10, 4, 4, 7); c.ellipse(26, 10, 2, 2, 8); c.line(21, 16, 25, 12, 3, 2)
        else:
            c.line(21, 16, 26, 26, 3, 2)
        c.outline(1); return c
    # OVERMIND 64x64
    c = Canvas(64, 64)
    for i in range(8):
        a = i * math.pi / 4 + (0.2 if tell else 0)
        c.line(32, 36, 32 + math.cos(a) * 30, 36 + math.sin(a) * 26, 2, 3)
    c.ellipse(32, 30, 24, 20, 6); c.ellipse(32, 26, 20, 14, 5)
    for k in range(6): c.line(14 + k * 7, 16, 18 + k * 6, 34, 6)
    c.ellipse(32, 40, 11, 9, 3); c.ellipse(32, 40, 7 if tell else 5, 6 if tell else 4, 13); c.ellipse(32, 40, 2, 2, 8)
    c.ellipse(32, 26, 3, 3, 7)
    c.outline(1); return c

BOSS_NAMES = ['RAVAGER', 'BURROWER', 'WIDOW', 'EXPERIMENT', 'HOWLER', 'BROODMOTHER', 'HARBINGER', 'OVERMIND']
BOSS_PAL = ['alien'] * 8

# ------------------------------------------------------------------ FX sheet (16x8 tiles = 128x64)
def fx_sheet():
    c = Canvas(128, 64); cells = {}
    def cell(name, tx, ty, w=1, h=1):
        cells[name] = (ty * 16 + tx, w, h); return (tx * 8, ty * 8)
    # bullets (8x8)
    x, y = cell('tracer_h', 0, 0); c.rect(x + 1, y + 3, x + 6, y + 4, 3); c.rect(x + 5, y + 3, x + 6, y + 4, 4); c.px(x, y + 3, 2)
    x, y = cell('tracer_d', 1, 0); c.line(x + 1, y + 6, x + 6, y + 1, 3); c.px(x + 6, y + 1, 4); c.px(x + 5, y + 2, 4)
    x, y = cell('tracer_v', 2, 0); c.rect(x + 3, y + 1, x + 4, y + 6, 3); c.rect(x + 3, y + 1, x + 4, y + 2, 4)
    x, y = cell('pellet', 3, 0); c.ellipse(x + 4, y + 4, 1.6, 1.6, 3); c.px(x + 4, y + 4, 4)
    x, y = cell('sniper', 4, 0); c.rect(x, y + 3, x + 7, y + 4, 12); c.rect(x, y + 3, x + 7, y + 3, 4)
    x, y = cell('spit', 5, 0); c.ellipse(x + 4, y + 4, 2.6, 2.2, 9); c.px(x + 3, y + 3, 10)
    x, y = cell('plasma', 6, 0); c.ellipse(x + 4, y + 4, 2.6, 2.6, 13); c.ellipse(x + 4, y + 4, 1.2, 1.2, 12)
    x, y = cell('grenade', 7, 0); c.ellipse(x + 4, y + 4, 2.4, 2.6, 14); c.px(x + 4, y + 1, 15); c.px(x + 3, y + 3, 15)
    x, y = cell('mine', 8, 0); c.rect(x + 1, y + 5, x + 6, y + 7, 14); c.px(x + 3, y + 4, 5); c.px(x + 4, y + 4, 5)
    x, y = cell('muzzle', 9, 0); c.poly([(x, y + 1), (x + 7, y + 4), (x, y + 7)], 2); c.poly([(x, y + 2), (x + 5, y + 4), (x, y + 6)], 3); c.px(x + 1, y + 4, 4)
    x, y = cell('muzzle_d', 10, 0); c.poly([(x, y + 7), (x + 7, y), (x + 3, y + 7)], 2); c.poly([(x + 1, y + 6), (x + 5, y + 2), (x + 2, y + 6)], 3)
    x, y = cell('muzzle_v', 11, 0); c.poly([(x + 1, y + 7), (x + 4, y), (x + 7, y + 7)], 2); c.poly([(x + 2, y + 7), (x + 4, y + 2), (x + 6, y + 7)], 3)
    x, y = cell('blood', 12, 0); [c.px(x + a, y + b, 5) for a, b in ((2, 3), (4, 2), (5, 5), (3, 6), (1, 5))]; c.px(x + 4, y + 4, 1)
    x, y = cell('goo', 13, 0); [c.px(x + a, y + b, 9) for a, b in ((2, 3), (4, 2), (5, 5), (3, 6), (6, 3))]; c.px(x + 4, y + 4, 10)
    x, y = cell('spark', 14, 0); c.px(x + 4, y + 4, 4); c.px(x + 3, y + 4, 3); c.px(x + 5, y + 4, 3); c.px(x + 4, y + 3, 3); c.px(x + 4, y + 5, 3)
    x, y = cell('ice', 15, 0); c.poly([(x + 4, y), (x + 7, y + 4), (x + 4, y + 7), (x + 1, y + 4)], 11); c.px(x + 4, y + 3, 12)
    # 16x16 cells (row 1-2...)
    for f in range(4):  # explosion
        x, y = cell('explo%d' % f, f * 2, 2, 2, 2)
        r = 3 + f * 1.6
        c.ellipse(x + 8, y + 8, r + 1, r + 1, 5 if f < 3 else 6); c.ellipse(x + 8, y + 8, r, r, 2 if f < 3 else 7)
        if f < 3: c.ellipse(x + 8, y + 7, r * 0.6, r * 0.6, 3)
        if f < 2: c.ellipse(x + 8, y + 7, r * 0.3, r * 0.3, 4)
        if f == 3:
            for a in range(6): c.px(x + 8 + math.cos(a) * 6, y + 8 + math.sin(a) * 6, 8)
    for f in range(2):  # smoke
        x, y = cell('smoke%d' % f, 8 + f * 2, 2, 2, 2)
        for (a, b, r) in ((6, 9, 5), (10, 7, 4.5), (8, 5, 4)) if f == 0 else ((5, 8, 4.5), (11, 9, 4.5), (8, 6, 5)):
            c.ellipse(x + a, y + b, r, r, 7); c.ellipse(x + a - 1, y + b - 1, r - 2, r - 2, 8)
    x, y = cell('sentry', 12, 2, 2, 2)
    c.rect(x + 3, y + 12, x + 12, y + 15, 14); c.rect(x + 7, y + 7, x + 8, y + 12, 14); c.rect(x + 4, y + 4, x + 11, y + 8, 15)
    c.rect(x + 10, y + 5, x + 15, y + 6, 14); c.px(x + 5, y + 5, 5)
    x, y = cell('crate', 14, 2, 2, 2)
    c.rect(x + 1, y + 5, x + 14, y + 15, 14); c.rect(x + 2, y + 6, x + 13, y + 14, 15); c.rect(x + 2, y + 9, x + 13, y + 10, 14)
    c.rect(x + 6, y + 7, x + 9, y + 8, 3)
    x, y = cell('pickup_salvage', 0, 4, 2, 2)
    c.poly([(x + 3, y + 12), (x + 8, y + 3), (x + 13, y + 12)], 14); c.poly([(x + 5, y + 11), (x + 8, y + 5), (x + 11, y + 11)], 15); c.px(x + 8, y + 9, 13)
    x, y = cell('pickup_health', 2, 4, 2, 2)
    c.rect(x + 3, y + 4, x + 12, y + 13, 12); c.rect(x + 7, y + 5, x + 8, y + 12, 5); c.rect(x + 4, y + 8, x + 11, y + 9, 5)
    x, y = cell('scan', 4, 4, 2, 2)
    for a in range(16): c.px(x + 8 + math.cos(a * math.pi / 8) * 7, y + 8 + math.sin(a * math.pi / 8) * 7, 5)
    c.rect(x + 7, y, x + 8, y + 3, 5); c.rect(x + 7, y + 13, x + 8, y + 15, 5)
    x, y = cell('arrow', 6, 4, 2, 2)
    c.poly([(x + 2, y + 5), (x + 9, y + 5), (x + 9, y + 1), (x + 15, y + 8), (x + 9, y + 15), (x + 9, y + 11), (x + 2, y + 11)], 3)
    c.poly([(x + 3, y + 6), (x + 10, y + 6), (x + 10, y + 3), (x + 14, y + 8), (x + 10, y + 13), (x + 10, y + 10), (x + 3, y + 10)], 2)
    x, y = cell('shield', 8, 4, 2, 2)
    for a in range(20): c.px(x + 8 + math.cos(a * math.pi / 10) * 7.5, y + 8 + math.sin(a * math.pi / 10) * 7.5, 13)
    for a in range(10): c.px(x + 8 + math.cos(a * math.pi / 5) * 5.5, y + 8 + math.sin(a * math.pi / 5) * 5.5, 11)
    x, y = cell('freeze_burst', 10, 4, 2, 2)
    for a in range(8):
        c.line(x + 8, y + 8, x + 8 + math.cos(a * math.pi / 4) * 7, y + 8 + math.sin(a * math.pi / 4) * 7, 11)
    c.ellipse(x + 8, y + 8, 2, 2, 12)
    x, y = cell('sonic', 12, 4, 2, 2)
    for r in (3, 5, 7):
        for a in range(-4, 5): c.px(x + 4 + math.cos(a * 0.25) * r, y + 8 + math.sin(a * 0.25) * r, 13 if r != 5 else 12)
    x, y = cell('heal', 14, 4, 2, 2)
    c.rect(x + 6, y + 2, x + 9, y + 13, 9); c.rect(x + 2, y + 6, x + 13, y + 9, 9); c.rect(x + 7, y + 3, x + 8, y + 12, 10); c.rect(x + 3, y + 7, x + 12, y + 8, 10)
    # dropship (Mode 7 deploy) 32x16 at row 6
    x, y = cell('dropship', 0, 6, 4, 2)
    c.poly([(x + 2, y + 8), (x + 10, y + 4), (x + 26, y + 4), (x + 31, y + 8), (x + 26, y + 12), (x + 10, y + 12)], 14)
    c.poly([(x + 6, y + 8), (x + 12, y + 6), (x + 24, y + 6), (x + 28, y + 8), (x + 24, y + 10), (x + 12, y + 10)], 15)
    c.rect(x + 12, y, x + 14, y + 15, 14); c.rect(x + 22, y + 1, x + 24, y + 14, 14); c.px(x + 29, y + 8, 5); c.px(x + 4, y + 8, 2)
    # cursor/chevron
    x, y = cell('cursor', 4, 6, 1, 1)
    c.poly([(x + 1, y), (x + 6, y + 4), (x + 1, y + 7)], 5); c.poly([(x + 2, y + 2), (x + 4, y + 4), (x + 2, y + 5)], 3)
    x, y = cell('moon', 6, 6, 2, 2)
    c.ellipse(x + 8, y + 8, 7.5, 7.5, 5); c.ellipse(x + 6, y + 6, 3, 2.5, 2); c.ellipse(x + 11, y + 10, 2, 2, 1)
    # salvage icons (8x8) row 7
    for i, col in enumerate((14, 9, 13, 3)):
        x, y = cell('icon%d' % i, 8 + i, 6)
        c.poly([(x + 1, y + 6), (x + 4, y + 1), (x + 7, y + 6)], col); c.px(x + 4, y + 4, 4)
    c.outline(1)
    return c, cells

# ------------------------------------------------------------------ top-down sprites (16x16)
def td_soldier(cls, ang, frame):
    c = Canvas(16, 16); a = ang * math.pi / 4
    ca, sa = math.cos(a), math.sin(a)
    def P(fx, fy): return (8 + fx * ca - fy * sa, 8 + fx * sa + fy * ca)
    # shoulders
    pts = [P(-3, -5.5), P(2, -5.5), P(3, 0), P(2, 5.5), P(-3, 5.5), P(-4, 0)]
    c.poly(pts, 3)
    if cls == 1: c.poly([P(-6, -3), P(-3, -3), P(-3, 3), P(-6, 3)], 5)
    if cls == 2: c.poly([P(-6, -2.5), P(-3, -2.5), P(-3, 2.5), P(-6, 2.5)], 12)
    if cls == 0: c.poly([P(-1, -6.5), P(2, -6.5), P(2, -3), P(-1, -3)], 12)
    # gun
    ln = 8.5 if cls == 3 else 7.5
    x0, y0 = P(1, 2); x1, y1 = P(ln, 2)
    c.line(x0, y0, x1, y1, 10, 2 if cls != 3 else 1)
    stepo = 1 if frame else -1
    # helmet
    hx, hy = P(0.5, 0)
    c.ellipse(hx, hy, 3.2, 3.2, 4); c.ellipse(hx - 0.5, hy - 0.5, 1.6, 1.6, 2)
    vx, vy = P(3, 0); c.px(vx, vy, 7)
    c.outline(1)
    return c

def td_enemy(kind, ang, frame):
    c = Canvas(16, 16); a = ang * math.pi / 4; ca, sa = math.cos(a), math.sin(a)
    def P(fx, fy): return (8 + fx * ca - fy * sa, 8 + fx * sa + fy * ca)
    sw = 1.5 if frame else -1.5
    if kind == 'infected':
        c.poly([P(-3, -5), P(2, -4), P(2, 4), P(-3, 5)], 6)
        c.line(*P(0, -4), *P(6 + sw, -3), 3, 2); c.line(*P(0, 4), *P(6 - sw, 3), 3, 2)
        hx, hy = P(1, 0); c.ellipse(hx, hy, 2.8, 2.8, 3); c.px(*P(3, -1), 10); c.px(*P(3, 1), 10)
    elif kind == 'alien':
        for s in (-1, 1):
            c.line(*P(0, s * 2), *P(-2 + sw * s, s * 7), 2, 1); c.line(*P(2, s * 2), *P(5 - sw * s, s * 7), 2, 1)
        c.poly([P(-5, -3), P(4, -2.5), P(6, 0), P(4, 2.5), P(-5, 3)], 3)
        c.line(*P(-4, 0), *P(3, 0), 4)
        c.px(*P(5, -1), 7); c.px(*P(5, 1), 7)
    elif kind == 'brute':
        c.ellipse(8, 8, 6.5, 6.5, 3); c.ellipse(*P(2, 0), 3, 3, 4)
        c.ellipse(*P(4, -5 + sw), 2.5, 2.5, 2); c.ellipse(*P(4, 5 - sw), 2.5, 2.5, 2); c.px(*P(4, 0), 10)
    c.outline(1)
    return c

# ------------------------------------------------------------------ build
def half_bytes(cv16):
    t = cv16.tiles(4)   # 4 tiles: TL TR BL BR
    return t[0] + t[1] + t[2] + t[3]

out_inc = []
def emit_inc(s): out_inc.append(s)

# soldier frames: top: per class [fwd, diag, up, fwd_recoil, diag_recoil, up_recoil, downed]; bottom: [idle, run1-4, jump, downed]
TOPS = [(0, False), (1, False), (2, False), (0, True), (1, True), (2, True), ('downed', False)]
BOTS = ['idle', 'run1', 'run2', 'run3', 'run4', 'jump', 'downed']
sol = bytearray()
prev = Image.new('RGB', (16 * 7 * 4 + 40, 32 * 2 + 10), (40, 40, 48))
for cls in range(4):
    for i, (aim, rc) in enumerate(TOPS):
        cv = soldier_top(cls, 0, downed=True) if aim == 'downed' else soldier_top(cls, aim, rc)
        sol += half_bytes(cv)
    for j, fr in enumerate(BOTS):
        cv = soldier_bottom(cls, fr)
        sol += half_bytes(cv)
    # preview composite
    for k in range(7):
        top = soldier_top(cls, 0, downed=True) if k == 6 else soldier_top(cls, [0, 1, 2, 0, 1, 2][k], k >= 3)
        bot = soldier_bottom(cls, BOTS[k])
        full = Canvas(16, 32); full.blit(top, 0, 0); full.blit(bot, 0, 16)
        p = sch(ARMOR_SCHEMES[0][1]); p[12] = hexc(CLASS_ACCENT[cls][0]); p[13] = hexc(CLASS_ACCENT[cls][1])
        prev.paste(full.to_image(p), (cls * (16 * 7 + 10) + k * 16, 0))
    for k, fr in enumerate(BOTS[:6]):
        top = soldier_top(cls, 0); bot = soldier_bottom(cls, fr)
        full = Canvas(16, 32); full.blit(top, 0, 0); full.blit(bot, 0, 16)
        p = sch(ARMOR_SCHEMES[cls + 1][1]); p[12] = hexc(CLASS_ACCENT[cls][0]); p[13] = hexc(CLASS_ACCENT[cls][1])
        prev.paste(full.to_image(p), (cls * (16 * 7 + 10) + k * 16, 36))
prev.resize((prev.width * 4, prev.height * 4), Image.NEAREST).save(os.path.join(PREV, 'soldiers.png'))
open(os.path.join(B, 'spr_soldier.bin'), 'wb').write(sol)
emit_inc('SOLDIER_HALF_BYTES = 128\nSOL_TOPS = %d\nSOL_BOTS = %d\nSOL_CLASS_STRIDE = %d' % (len(TOPS), len(BOTS), (len(TOPS) + len(BOTS)) * 128))

# enemies: each type has 3 frames (walkA, walkB, attack) as full 16x32 (two halves) ; brute is 32x32 (four halves)
ENEMY_TYPES = [('civilian', 'inf'), ('soldier', 'inf'), ('runner', 'inf'), ('crawler', 'inf'), ('exploder', 'inf'),
               ('screamer', 'inf'), ('spitter', 'inf'), ('stalker', 'inf'), ('brute', 'inf'),
               ('hunter', 'alien'), ('guard', 'alien'), ('commander', 'alien')]
enb = bytearray(); en_offsets = []
prev = Image.new('RGB', (len(ENEMY_TYPES) * 34 * 2, 34), (40, 40, 48))
for ti, (kind, palk) in enumerate(ENEMY_TYPES):
    en_offsets.append(len(enb))
    for fr in range(3):
        if kind == 'brute':
            cv = brute(fr)
            for hx in (0, 16):
                for hy in (0, 16):
                    pass
            # order: left top, left bottom, right top, right bottom
            for hx in (0, 16):
                for hy in (0, 16):
                    sub = Canvas(16, 16); sub.a = cv.a[hy:hy + 16, hx:hx + 16].copy(); enb += half_bytes(sub)
        else:
            cv = crawler(fr) if kind == 'crawler' else (alien(kind, fr) if palk == 'alien' else infected(kind, fr))
            for hy in (0, 16):
                sub = Canvas(16, 16); sub.a = cv.a[hy:hy + 16, :].copy(); enb += half_bytes(sub)
        prev.paste(cv.to_image(ALIEN_PAL if palk == 'alien' else INFECTED_PAL), (ti * 68 + fr * (34 if kind == 'brute' else 17), 0))
prev.resize((prev.width * 3, prev.height * 3), Image.NEAREST).save(os.path.join(PREV, 'enemies.png'))
open(os.path.join(B, 'spr_enemy.bin'), 'wb').write(enb)
for ti, (kind, palk) in enumerate(ENEMY_TYPES):
    emit_inc('ENEMY_OFS_%s = $%04X' % (kind.upper(), en_offsets[ti]))

# bosses: sheet 128x64 per boss: frame0 at x0, frame1 at x64 ; stored as 8 tile-rows of 16 tiles (VRAM row order)
prevb = Image.new('RGB', (8 * 132, 68), (40, 40, 48))
boss_dims = []
for n in range(8):
    sheet = Canvas(128, 64)
    for fr in range(2):
        cv = boss(n, fr)
        sheet.blit(cv, fr * 64 + (64 - cv.w) // 2 * 0, 64 - cv.h if cv.h < 64 else 0)
        prevb.paste(cv.to_image(ALIEN_PAL), (n * 132 + fr * 66, 64 - cv.h))
    boss_dims.append((cv.w // 8, cv.h // 8))
    tiles = sheet.tiles(4)
    open(os.path.join(B, 'spr_boss%d.bin' % n), 'wb').write(b''.join(tiles))
prevb.resize((prevb.width * 2, prevb.height * 2), Image.NEAREST).save(os.path.join(PREV, 'bosses.png'))
emit_inc('; boss dims (tiles w,h)')
for n, (w, h) in enumerate(boss_dims): emit_inc('BOSS%d_W = %d\nBOSS%d_H = %d' % (n, w, n, h))

fxc, cells = fx_sheet()
open(os.path.join(B, 'spr_fx.bin'), 'wb').write(b''.join(fxc.tiles(4)))
fxc.to_image(FX_PAL, 4).save(os.path.join(PREV, 'fx.png'))
for k, (t, w, h) in cells.items(): emit_inc('FXT_%s = %d' % (k.upper(), t))

# top-down: soldier class x 8 angles x 2 frames; enemies infected/alien/brute x 8 x 2
td = bytearray(); prevt = Image.new('RGB', (16 * 16, 16 * 7), (60, 60, 64))
for cls in range(4):
    for ang in range(8):
        for fr in range(2):
            cv = td_soldier(cls, ang, fr); td += half_bytes(cv)
            p = sch(ARMOR_SCHEMES[0][1]); p[12] = hexc(CLASS_ACCENT[cls][0])
            prevt.paste(cv.to_image(p), ((ang * 2 + fr) * 16, cls * 16))
emit_inc('TD_ENEMY_BASE = %d' % (len(td) // 128))
for ei, kind in enumerate(('infected', 'alien', 'brute')):
    for ang in range(8):
        for fr in range(2):
            cv = td_enemy(kind, ang, fr); td += half_bytes(cv)
            prevt.paste(cv.to_image(ALIEN_PAL if kind == 'alien' else INFECTED_PAL), ((ang * 2 + fr) * 16, (4 + ei) * 16))
prevt.resize((prevt.width * 3, prevt.height * 3), Image.NEAREST).save(os.path.join(PREV, 'topdown.png'))
open(os.path.join(B, 'spr_td.bin'), 'wb').write(td)

# palettes
def wpal(name, cols): open(os.path.join(B, 'pal_%s.bin' % name), 'wb').write(pal_bytes(cols))
wpal('soldier', SOLDIER_PAL); wpal('infected', INFECTED_PAL); wpal('alien', ALIEN_PAL); wpal('fx', FX_PAL)
wpal('flash', FLASH_PAL); wpal('frozen', FROZEN_PAL); wpal('smoke', SMOKE_PAL)
# armor schemes: 5 colours each (10 bytes), class accents: 2 colours each, team colours
ab = bytearray()
for name, cols in ARMOR_SCHEMES: ab += pal_bytes([hexc(h) for h in cols], 5)
open(os.path.join(B, 'pal_armor.bin'), 'wb').write(ab)
open(os.path.join(B, 'pal_accent.bin'), 'wb').write(b''.join(pal_bytes([hexc(a), hexc(b)], 2) for a, b in CLASS_ACCENT))
open(os.path.join(B, 'pal_team.bin'), 'wb').write(pal_bytes([hexc(h) for h in TEAM_RED], 5) + pal_bytes([hexc(h) for h in TEAM_BLUE], 5))
with open(os.path.join(B, 'sprites.inc'), 'w') as f:
    f.write('; generated by make_sprites.py\n' + '\n'.join(out_inc) + '\n')
    f.write('ARMOR_COUNT = %d\n' % len(ARMOR_SCHEMES))
with open(os.path.join(B, 'armor_names.txt'), 'w') as f:
    f.write('\n'.join(n for n, _ in ARMOR_SCHEMES))
print('soldier', len(sol), 'enemy', len(enb), 'td', len(td))
