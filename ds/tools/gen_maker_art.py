#!/usr/bin/env python3
"""Somari Maker art generator: draws every pre-made sprite/tile/background/logo for engine/maker2d with shading + automatic outlines,
writes editable PNG sheets (library/somari_maker/*.png) and the packed engine data (engine/maker2d/data/art.bin + source/mk_atlas.h).
All art is original (no known characters). Re-run after editing the draw functions; the engine only reads art.bin.
usage: python3 tools/gen_maker_art.py"""
import os, struct, random, math
import numpy as np
from PIL import Image, ImageDraw, ImageFont

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')

# The logo is drawn with Poppins Bold. Other machines keep it elsewhere, so look in a few places (NR_ART_FONT
# wins) instead of dying, and the title logo comes out the same wherever the art is regenerated.
def logo_font():
    for p in [os.environ.get('NR_ART_FONT', ''), '/usr/share/fonts/truetype/google-fonts/Poppins-Bold.ttf',
              '/tmp/fonts/Poppins-Bold.ttf', os.path.join(ROOT, 'tools', 'fonts', 'Poppins-Bold.ttf')]:
        if p and os.path.exists(p): return p
    return None   # no Poppins here: make_logo() then keeps the logo it drew last time
OUTP = os.path.join(ROOT, 'library', 'somari_maker'); os.makedirs(OUTP, exist_ok=True)
DATA = os.path.join(ROOT, 'engine', 'maker2d', 'data'); SRC = os.path.join(ROOT, 'engine', 'maker2d', 'source')
def hx(s): s = s.lstrip('#'); return tuple(int(s[i:i + 2], 16) for i in (0, 2, 4))
def c555(rgb): r, g, b = rgb; return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) | 0x8000
def ramp(*cols): return [hx(c) for c in cols]

# ------------------------------------------------------------------ palette (128 entries); 0-31 + 96-127 vary per theme
OUTLINE, WHITE = 29, 30
QB = ramp('#7a3e00', '#d98a00', '#ffc21f', '#fff3a0'); METAL = ramp('#33343f', '#5d6072', '#9094a8', '#d4d8e8')
CONST = {}
def setr(base, cols):
    for i, c in enumerate(cols): CONST[base + i] = c
setr(21, QB); setr(25, METAL); CONST[29] = hx('#14101f'); CONST[30] = hx('#ffffff'); CONST[31] = hx('#2a2440')
setr(32, ramp('#7a2f10', '#c9561c', '#f08a32', '#ffc66a'))      # walker (beetle)
setr(36, ramp('#2a3a8a', '#4a62d0', '#7c95ff', '#c0cdff'))      # snail shell
setr(40, ramp('#3b1a6e', '#6a34b8', '#9a62e8', '#d0a8ff'))      # swooper
setr(44, ramp('#6e0f1c', '#b81e2e', '#f04a48', '#ff9a8a'))      # spiker / coil
setr(48, ramp('#1e5a2a', '#2f9a40', '#58cf5a', '#a8f08a'))      # boss hopper green
setr(52, ramp('#6a3a14', '#a8642a', '#d89448', '#f4c888'))      # boss thrower tan
setr(56, ramp('#3a3f50', '#6a7088', '#9aa2bc', '#d6dcf0'))      # boss charger steel
setr(60, ramp('#8a1408', '#e04a10', '#ff8c1a', '#ffd25a'))      # boss flamer / fire
setr(64, ramp('#a4653a', '#f2c39a', '#4a2a12', '#7a4a22')); setr(68, ramp('#16296e', '#2f52c8', '#b81a12', '#ef3a2a'))   # hero A (the owner's plumber): skin d/l, brown hair d/l, blue overalls d/l, red shirt+cap+shoes d/l (white gloves and shoe cuffs use WHITE)
setr(72, ramp('#cf9410', '#ffd84c', '#b8620e', '#f0922a')); setr(76, ramp('#1a3a9a', '#3c6cea', '#c4440c', '#ff8a2c'))     # hero B (yellow spark hedgehog): fur d/l, bolt quills d/l, blue overalls d/l, orange shoes d/l
setr(120, ramp('#16296e', '#2f52c8', '#5c86ee', '#b8d4ff')); setr(124, ramp('#b8620e', '#f0922a', '#ffd84c', '#fff4b0'))   # spin-ball ramps (hero A blue / hero B gold)
setr(84, ramp('#b82a08', '#ff6a10', '#ffb020', '#fff0a0')); setr(88, ramp('#0a4a8a', '#20a0f0', '#70e0ff', '#eaffff')); setr(92, ramp('#17602a', '#2a9a3c', '#5fd25a', '#b8f598'))
THEMES = [
 dict(name='MEADOW', sky=('#58b8ff', '#d4f0ff'), gt=('#1f6a1a', '#3a9a26', '#62c83a', '#a6f060'), gb=('#4a2a12', '#6e421c', '#8c5a2a', '#b07a3e'),
      br=('#7a2a10', '#b8481c', '#e0703a', '#f8a86a'), hd=('#3a3c52', '#5a5e7a', '#8a8eaa', '#c4c8e0'), ac=('#a82a2a', '#e04848', '#ff8a7a', '#ffe0d8'),
      far=('#6ab860', '#80cc70', '#98de88', '#b8f0a8'), mid=('#3f9a48', '#54b45a', '#6ccc6c', '#90e890'), cloud=('#c8e0f0', '#e8f4ff', '#ffffff', '#ffffff'),
      dA=('#1a5a22', '#2a8a34', '#4cbc4c', '#98e878'), dB=('#6e3a16', '#8e5222', '#b87a38', '#e0aa66'), glow=('#fff0a0', '#ffe060', '#ffc830', '#ffb000')),
 dict(name='CAVERN', sky=('#07051a', '#1a1038'), gt=('#4a6aa8', '#78a0e0', '#a8d0ff', '#e8f6ff'), gb=('#2a2440', '#3c3560', '#524a82', '#6e64a8'),
      br=('#3a1c58', '#5a2c88', '#8048b8', '#b078e8'), hd=('#2a3040', '#485068', '#6a7690', '#a0acc8'), ac=('#108898', '#28c0d0', '#70e8f0', '#d0fcff'),
      far=('#1a1840', '#241f54', '#30286c', '#403488'), mid=('#241f50', '#322a6c', '#443888', '#5a48a8'), cloud=('#1a1840', '#241f54', '#30286c', '#403488'),
      dA=('#2878a8', '#40a8e0', '#80d8ff', '#d8f8ff'), dB=('#6a2a98', '#9a48d0', '#cc80ff', '#f0c8ff'), glow=('#a0f0ff', '#60d0ff', '#30a8ff', '#2080ff')),
 dict(name='SKY', sky=('#2878e8', '#a8dcff'), gt=('#e8f0ff', '#f6faff', '#ffffff', '#ffffff'), gb=('#98b4e0', '#b4cef0', '#d0e4fc', '#eef6ff'),
      br=('#a86a10', '#d89a20', '#f8c840', '#fff098'), hd=('#8a98c8', '#aab8e0', '#cad6f4', '#f0f6ff'), ac=('#c8408a', '#f068b8', '#ff98d8', '#ffd8f0'),
      far=('#98c8f8', '#b0d8ff', '#c8e8ff', '#e0f4ff'), mid=('#c0e0ff', '#d8eeff', '#eef8ff', '#ffffff'), cloud=('#d0e4fc', '#eaf4ff', '#ffffff', '#ffffff'),
      dA=('#d8e8fc', '#eef6ff', '#ffffff', '#ffffff'), dB=('#f8c840', '#ffe070', '#fff0a0', '#ffffff'), glow=('#fffff0', '#fff8c0', '#ffeea0', '#ffe070')),
 dict(name='FORTRESS', sky=('#240404', '#8a2008'), gt=('#6a5a62', '#8a7880', '#a89aa2', '#cfc4ca'), gb=('#2e2226', '#443238', '#5c444c', '#7a5a62'),
      br=('#58201a', '#843028', '#aa4a3a', '#d27a62'), hd=('#1e1e28', '#323240', '#4c4c60', '#707088'), ac=('#d85a10', '#ff8a20', '#ffc050', '#fff0a8'),
      far=('#3a1010', '#501818', '#6a2420', '#843430'), mid=('#2a0c0c', '#3e1212', '#561a18', '#702422'), cloud=('#3a1010', '#501818', '#6a2420', '#843430'),
      dA=('#3a3040', '#524658', '#706478', '#988cA0'), dB=('#a82a08', '#e05a10', '#ff9a20', '#ffe070'), glow=('#ffe070', '#ffb030', '#ff7a10', '#e04a08')),
 dict(name='HAUNT', sky=('#0a0820', '#2a1850'), gt=('#58607a', '#7a8498', '#9ca8ba', '#c8d4e0'), gb=('#2a1e3e', '#3c2c58', '#523c76', '#6c4e96'),
      br=('#1e4a58', '#2c6a7a', '#44909e', '#78c0cc'), hd=('#a09a88', '#c4bea8', '#e0dcc8', '#f8f4e4'), ac=('#38b050', '#58e070', '#98ff98', '#d8ffd8'),
      far=('#241a44', '#30245a', '#3e2e74', '#503c90'), mid=('#1a1238', '#241a4c', '#322462', '#443480'), cloud=('#3e3068', '#52428a', '#6a58b0', '#8c7ad0'),
      dA=('#14102a', '#241c42', '#382c5c', '#504078'), dB=('#98a0b8', '#b8c0d4', '#d8e0ee', '#f4f8ff'), glow=('#e8ffe8', '#b8f8c0', '#80e890', '#48c860')),
 dict(name='UNDERWATER', sky=('#0a3a8a', '#38c0e0'), gt=('#d8b870', '#ecd088', '#f8e4a0', '#fff6cc'), gb=('#a87a48', '#c49660', '#dcb27c', '#f0d09c'),
      br=('#b04a68', '#e0688a', '#ff92b0', '#ffc8d8'), hd=('#1a6a7a', '#2a98a8', '#50c4d0', '#98e8ee'), ac=('#e0883a', '#ffb050', '#ffd488', '#fff0c8'),
      far=('#58b8d8', '#70ccea', '#90e0f6', '#b8f2fc'), mid=('#e0c078', '#f0d490', '#fce4a8', '#fff2c8'), cloud=('#d8f4fc', '#eefcff', '#ffffff', '#ffffff'),
      dA=('#17602a', '#2a9a3c', '#5fd25a', '#b8f598'), dB=('#c83a68', '#f05a88', '#ff88a8', '#ffc0d4'), glow=('#fff8d0', '#ffee98', '#ffe070', '#ffd040')),
]
NTH = len(THEMES)

def style_adjust(rgb, style):   # 4 art styles = four palette treatments
    r, g, b = rgb
    if style == 0:   # 8-BIT: few flat tones
        q = lambda v: min(255, int(round(v / 85.0)) * 85); return (q(r), q(g), q(b))
    if style == 2:   # SMOOTH: softer, slightly brighter
        f = lambda v: min(255, int(v * 1.06 + 8)); return (f(r), f(g), f(b))
    if style == 3:   # HD: punchy contrast + warm bloom
        f = lambda v, k: max(0, min(255, int((v - 128) * 1.18 + 128 + k))); return (f(r, 6), f(g, 2), f(b, -4))
    return rgb
def palette(th, style):
    T = THEMES[th]; p = [(0, 0, 0)] * 128
    roles = [(1, 'gt'), (5, 'gb'), (9, 'br'), (13, 'hd'), (17, 'ac'), (96, 'far'), (100, 'mid'), (104, 'cloud'), (108, 'dA'), (112, 'dB'), (116, 'glow')]
    for base, key in roles:
        for i, c in enumerate(T[key]): p[base + i] = hx(c)
    for i, c in CONST.items(): p[i] = c
    p = [style_adjust(c, style) if i else c for i, c in enumerate(p)]
    return [0] + [c555(c) for c in p[1:]]

# ------------------------------------------------------------------ canvas helpers (index images)
class Cv:
    def __init__(s, w, h): s.w, s.h, s.a = w, h, np.zeros((h, w), np.uint8)
    def px(s, x, y, c):
        if 0 <= x < s.w and 0 <= y < s.h: s.a[y, x] = c
    def rect(s, x0, y0, x1, y1, c):
        for y in range(y0, y1 + 1):
            for x in range(x0, x1 + 1): s.px(x, y, c)
    def ell(s, cx, cy, rx, ry, c):
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x - cx) / (rx + .4)) ** 2 + ((y - cy) / (ry + .4)) ** 2 <= 1: s.px(x, y, c)
    def ball(s, cx, cy, rx, ry, rp, hl=True):   # shaded ellipse from a 4-colour ramp base index
        s.ell(cx, cy, rx, ry, rp + 1); s.ell(cx + .6, cy + .6, rx * .78, ry * .78, rp + 1)
        for y in range(int(cy - ry) - 1, int(cy + ry) + 2):
            for x in range(int(cx - rx) - 1, int(cx + rx) + 2):
                if ((x - cx) / (rx + .4)) ** 2 + ((y - cy) / (ry + .4)) ** 2 <= 1:
                    dx, dy = (x - cx) / max(rx, 1), (y - cy) / max(ry, 1)
                    s.px(x, y, rp + (3 if dx + dy < -1.1 else 2 if dx + dy < -.35 else 0 if dx + dy > .75 else 1))
        if hl: s.px(int(cx - rx * .4), int(cy - ry * .45), rp + 3)
    def outline(s, col=OUTLINE):
        a = s.a; o = a.copy()
        for y in range(s.h):
            for x in range(s.w):
                if a[y, x] == 0:
                    for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)):
                        if 0 <= x + dx < s.w and 0 <= y + dy < s.h and a[y + dy, x + dx] not in (0, col): o[y, x] = col; break
        s.a = o; return s
    def blit(s, o, x, y):
        for yy in range(o.h):
            for xx in range(o.w):
                if o.a[yy, xx]: s.px(x + xx, y + yy, o.a[yy, xx])
        return s
    def flip(s): c = Cv(s.w, s.h); c.a = s.a[:, ::-1].copy(); return c

rng = random.Random(7)
SPR = []   # (name, Cv)
def add(name, cv): SPR.append((name, cv)); return cv

# ------------------------------------------------------------------ tiles
def tile_ground(mask):     # bit0 N solid, 1 E, 2 S, 3 W
    # Sonic Green Hill soil: two tones in 8 px checks with hard seams between them, under a Mario grass cap
    c = Cv(16, 16); r = random.Random(mask * 31 + 5)
    for y in range(16):
        for x in range(16): c.px(x, y, 7 if ((x >> 3) + (y >> 3)) & 1 else 6)
    c.rect(0, 0, 15, 0, 5); c.rect(0, 8, 15, 8, 5); c.rect(0, 0, 0, 15, 5); c.rect(8, 0, 8, 15, 5)
    for _ in range(8): c.px(r.randrange(16), r.randrange(16), r.choice((5, 8)))
    for _ in range(3):
        x, y = r.randrange(2, 12), r.randrange(8, 14); c.rect(x, y, x + 1, y, 8); c.px(x, y + 1, 5)
    if not mask & 1:     # open sky: Mario grass cap with a bright lip and scalloped tufts over the checker soil
        c.rect(0, 0, 15, 5, 3); c.rect(0, 0, 15, 1, 4); c.rect(0, 4, 15, 5, 2)
        for x in range(16):
            if (x * 5 + mask) % 4 in (0, 1): c.px(x, 6, 2); c.px(x, 7, 1 if x % 2 else 2)
            if (x * 7) % 5 == 0: c.px(x, 8, 1)
        for x in range(0, 16, 3): c.px(x, 2, 4); c.px(x + 1, 1, 4)
    if not mask & 8: c.rect(0, 0, 0, 15, OUTLINE); c.rect(1, 5 if not mask & 1 else 0, 1, 15, 5)
    if not mask & 2: c.rect(15, 0, 15, 15, OUTLINE); c.rect(14, 5 if not mask & 1 else 0, 14, 15, 5)
    if not mask & 4: c.rect(0, 15, 15, 15, OUTLINE); c.rect(0, 14, 15, 14, 5)
    if not mask & 1: c.rect(0, 0, 15, 0, OUTLINE)
    if not mask & 1 and not mask & 8: c.px(0, 0, 0); c.px(1, 0, OUTLINE); c.px(0, 1, OUTLINE)
    if not mask & 1 and not mask & 2: c.px(15, 0, 0); c.px(14, 0, OUTLINE); c.px(15, 1, OUTLINE)
    return c
for m in range(16): add('ground%d' % m, tile_ground(m))
def tile_brick():
    # Mario brick bond with Sonic checker shading: neighbouring bricks sit one tone apart, bright top lip on each
    c = Cv(16, 16); c.rect(0, 0, 15, 15, 10)
    for row in range(2):
        y = row * 8; c.rect(0, y + 7, 15, y + 7, 9); c.rect(0, y, 15, y, 12)
        off = 4 if row else 0; k = 0
        for x in range(off, 16, 8):
            k += 1; body = 11 if (row + k) & 1 else 10
            c.rect(x + 1, y + 1, min(15, x + 6), y + 6, body); c.rect(x + 1, y + 1, min(15, x + 6), y + 1, 12)
            c.rect(x, y, x, y + 7, 9); c.px(min(15, x + 5), y + 5, 9); c.px(min(15, x + 2), y + 6, 9)
    c.rect(0, 0, 15, 0, OUTLINE); c.rect(0, 15, 15, 15, OUTLINE); c.rect(0, 0, 0, 15, OUTLINE); c.rect(15, 0, 15, 15, OUTLINE); return c
add('brick', tile_brick())
def tile_hard():
    # Mario bevel block with a Sonic checker stud in the middle
    c = Cv(16, 16); c.rect(0, 0, 15, 15, 15); c.rect(1, 1, 14, 1, 16); c.rect(1, 1, 1, 14, 16); c.rect(2, 14, 14, 14, 13); c.rect(14, 2, 14, 14, 13)
    for x, y in ((3, 3), (12, 3), (3, 12), (12, 12)): c.rect(x, y, x, y, 16); c.px(x + 1, y + 1, 13)
    c.rect(4, 4, 11, 11, 14); c.rect(5, 5, 10, 5, 16); c.rect(5, 5, 5, 10, 16)
    for y in range(5, 11):
        for x in range(5, 11): c.px(x, y, 16 if ((x >> 1) + (y >> 1)) & 1 else 14)
    c.rect(0, 0, 15, 0, OUTLINE); c.rect(0, 15, 15, 15, OUTLINE); c.rect(0, 0, 0, 15, OUTLINE); c.rect(15, 0, 15, 15, OUTLINE); return c
add('hard', tile_hard())
QGLYPH = ['..###..', '.#...#.', '.....#.', '....#..', '...#...', '.......', '...#...']
def tile_q(f):
    c = Cv(16, 16); c.rect(0, 0, 15, 15, 23); c.rect(1, 1, 14, 1, 24); c.rect(1, 1, 1, 14, 24); c.rect(2, 14, 14, 14, 22); c.rect(14, 2, 14, 14, 22)
    for x, y in ((2, 2), (13, 2), (2, 13), (13, 13)): c.px(x, y, 21); c.px(x + (1 if x < 8 else -1), y + 1, 24)   # rivets
    for y in range(11, 14):    # Sonic checker band along the bottom edge
        for x in range(2, 14): c.px(x, y, 22 if ((x >> 1) + (y >> 1)) & 1 else 21)
    for y, row in enumerate(QGLYPH):
        for x, ch in enumerate(row):
            if ch == '#': c.px(4 + x + 1, 3 + y + 1, 21); c.px(4 + x, 3 + y, 30 if f != 3 else 24)
    for k in range(16):    # shimmer
        x = (f * 6 - 4 + k)
        if 0 <= x < 15 and 1 <= k < 11 and f != 0: c.px(x, k, 24 if c.a[k, x] == 23 else c.a[k, x])
    c.rect(0, 0, 15, 0, OUTLINE); c.rect(0, 15, 15, 15, OUTLINE); c.rect(0, 0, 0, 15, OUTLINE); c.rect(15, 0, 15, 15, OUTLINE); return c
for f in range(4): add('q%d' % f, tile_q(f))
def tile_used():
    # spent block: Sonic metal plate with a checker face and rivets
    c = Cv(16, 16); c.rect(0, 0, 15, 15, 27); c.rect(1, 1, 14, 1, 28); c.rect(1, 1, 1, 14, 28); c.rect(2, 14, 14, 14, 26); c.rect(14, 2, 14, 14, 26)
    for y in range(3, 13):
        for x in range(3, 13): c.px(x, y, 27 if ((x >> 1) + (y >> 1)) & 1 else 26)
    for x, y in ((3, 3), (12, 3), (3, 12), (12, 12)): c.rect(x, y, x, y, 28)
    c.rect(0, 0, 15, 0, OUTLINE); c.rect(0, 15, 15, 15, OUTLINE); c.rect(0, 0, 0, 15, OUTLINE); c.rect(15, 0, 15, 15, OUTLINE); return c
add('used', tile_used())
def tile_spikes():
    c = Cv(16, 16); c.rect(0, 13, 15, 15, 26); c.rect(0, 13, 15, 13, 27)
    for k in range(4):
        x = k * 4
        for r in range(11): w = (r + 1) // 3 + 1; c.rect(x + 2 - w // 2 - (0), 2 + r, x + 1 + w // 2 + 1, 2 + r, 27 if r < 7 else 26)
        c.px(x + 1, 3, 28); c.px(x + 1, 4, 28)
    return c.outline()
add('spikes', tile_spikes())
def tile_spring(sq):
    c = Cv(16, 16); h = 6 if sq else 10
    c.rect(1, 14, 14, 15, 26); c.rect(1, 14, 14, 14, 27); c.rect(0, 15 - h - 2, 15, 15 - h - 1, 46); c.rect(0, 15 - h - 2, 15, 15 - h - 2, 47)
    for y in range(15 - h, 14): c.px(3 + (y % 2) * 2, y, 45); c.px(11 - (y % 2) * 2, y, 45); c.rect(5, y, 10, y, 44 if y % 3 else 46)
    return c.outline()
add('spring0', tile_spring(0)); add('spring1', tile_spring(1))
def tile_coin(f):
    # a Sonic gold RING that turns, with a Mario sparkle on the face-on frame
    c = Cv(16, 16); w = (7.0, 4.8, 1.3, 4.8)[f]
    if w < 1.6:
        c.rect(7, 2, 8, 13, 23); c.rect(7, 2, 7, 13, 24); c.rect(8, 2, 8, 13, 22); c.px(12, 3, 30); c.px(13, 4, 30)
        return c.outline()
    for y in range(16):
        for x in range(16):
            o = ((x - 7.5) / w) ** 2 + ((y - 7.5) / 6.6) ** 2
            i = ((x - 7.5) / max(w - 2.6, .4)) ** 2 + ((y - 7.5) / 3.9) ** 2
            if o <= 1 and i > 1: c.px(x, y, 24 if (x - 7.5) + (y - 7.5) < -6 else 23 if (x > 7.5) == (y < 7.5) else 22)
    c.px(5, 3, 30); c.px(6, 2, 30)
    if f == 0: c.px(12, 12, 30); c.px(13, 11, 30)
    return c.outline()
for f in range(4): add('coin%d' % f, tile_coin(f))
def tile_goal(top, f):
    c = Cv(16, 16); c.rect(7, 0, 8, 15, 28); c.rect(7, 0, 7, 15, 30); c.rect(8, 0, 8, 15, 27)
    if top:
        c.ell(7.5, 3, 3, 3, 23); c.px(6, 2, 24); c.rect(7, 4, 8, 15, 28)
        for x in range(9, 15):
            w = 5 - (x - 9) // 2 - (1 if f and x > 11 else 0); y0 = 4 + (x % 3 == f) ; c.rect(x, y0, x, y0 + w + 2, 86); c.px(x, y0, 87)
    return c.outline()
add('goal_top0', tile_goal(1, 0)); add('goal_top1', tile_goal(1, 1)); add('goal_pole', tile_goal(0, 0))
def tile_start():
    c = Cv(16, 16)
    for i in range(16):
        if i % 4 < 2: c.px(i, 0, 94); c.px(i, 15, 94); c.px(0, i, 94); c.px(15, i, 94)
    for y in range(4, 12): c.rect(5, y, 10, y, 93)
    c.rect(6, 5, 9, 10, 94); c.rect(7, 6, 8, 9, 95); return c
add('start', tile_start())
def tile_semi(side):   # 0 left cap, 1 mid, 2 right cap: a mushroom-style ledge slab on top of the cell
    c = Cv(16, 16); c.rect(0, 1, 15, 6, 19); c.rect(0, 1, 15, 2, 20); c.rect(0, 6, 15, 6, 17)
    for x in range(2, 16, 5): c.rect(x, 3, x + 1, 4, 20 if x % 2 else 18)
    if side == 0: c.px(0, 1, 0); c.px(0, 2, 0); c.px(0, 6, 0); c.px(1, 1, 0)
    if side == 2: c.px(15, 1, 0); c.px(15, 2, 0); c.px(15, 6, 0); c.px(14, 1, 0)
    c.rect(6, 7, 9, 15, 18); c.rect(6, 7, 6, 15, 19); c.rect(9, 7, 9, 15, 17) if side == 1 else None
    if side != 1: c.a[7:, :] = 0
    return c.outline()
for s in range(3): add('semi%d' % s, tile_semi(s))
def tile_semistem():
    c = Cv(16, 16); c.rect(6, 0, 9, 15, 18); c.rect(6, 0, 6, 15, 19); c.rect(9, 0, 9, 15, 17); return c.outline()
add('semistem', tile_semistem())
def tile_hidden():
    c = Cv(16, 16)
    for i in range(16):
        if i % 3 == 0: c.px(i, 0, 25); c.px(i, 15, 25); c.px(0, i, 25); c.px(15, i, 25)
    c.px(7, 7, 28); c.px(8, 8, 28); c.px(7, 8, 27); c.px(8, 7, 27); return c
add('hidden', tile_hidden())
def tile_note(f):
    c = Cv(16, 16); o = 1 if f else 0; c.rect(0, o, 15, 15 - o, 19); c.rect(1, o + 1, 14, o + 1, 20); c.rect(1, o + 1, 1, 14 - o, 20); c.rect(2, 14 - o, 14, 14 - o, 17); c.rect(14, o + 2, 14, 14 - o, 17)
    c.ell(6, 10, 2, 1.5, 21); c.rect(8, 3 + o, 8, 10, 21); c.rect(8, 3 + o, 11, 4 + o, 21)
    c.rect(0, o, 15, o, OUTLINE); c.rect(0, 15 - o, 15, 15 - o, OUTLINE); c.rect(0, o, 0, 15 - o, OUTLINE); c.rect(15, o, 15, 15 - o, OUTLINE); return c
add('note0', tile_note(0)); add('note1', tile_note(1))
def tile_pipe(top):
    c = Cv(16, 16)
    if top:
        c.rect(0, 0, 15, 7, 94); c.rect(0, 0, 15, 1, 95); c.rect(0, 6, 15, 7, 92); c.rect(2, 0, 4, 7, 95); c.rect(12, 0, 14, 7, 93)
        c.rect(1, 8, 14, 15, 94); c.rect(2, 8, 4, 15, 95); c.rect(11, 8, 13, 15, 93); c.rect(14, 8, 14, 15, 92); c.rect(1, 8, 1, 15, 92)
    else:
        c.rect(1, 0, 14, 15, 94); c.rect(2, 0, 4, 15, 95); c.rect(11, 0, 13, 15, 93); c.rect(14, 0, 14, 15, 92); c.rect(1, 0, 1, 15, 92)
    return c.outline()
add('pipetop', tile_pipe(1)); add('pipebody', tile_pipe(0))
def tile_conv(d, f):
    c = Cv(16, 16); c.rect(0, 6, 15, 15, 26); c.rect(0, 6, 15, 7, 27); c.rect(0, 14, 15, 15, 25)
    for x in range(16):
        k = (x + (f * 4 if d else -f * 4)) % 8
        if k < 3: c.px(x, 9, 28); c.px(x, 10, 28) if k == 1 else None
    for x in (3, 12): c.ell(x, 11, 2, 2, 27)
    for i in range(4): xx = (i * 4 + (f * 2 if d else -f * 2)) % 16; c.rect(xx, 11, xx + 1, 12, 28)
    return c.outline()
for d in (0, 1):
    for f in range(4): add('conv%s%d' % ('R' if d else 'L', f), tile_conv(d, f))
def tile_check(up):
    c = Cv(16, 16); c.rect(7, 0, 8, 15, 28); c.rect(7, 0, 7, 15, 30); c.rect(8, 0, 8, 15, 27); c.ell(7.5, 2, 2, 2, 89)
    y0 = 3 if up else 8
    for x in range(9, 15): c.rect(x, y0, x, y0 + 4 - (x - 9) // 3, 90 if up else 28); c.px(x, y0, 91 if up else 29)
    return c.outline()
add('check0', tile_check(0)); add('check1', tile_check(1))
def tile_key():
    c = Cv(16, 16); c.ball(5, 5, 3.5, 3.5, 21); c.ell(5, 5, 1.2, 1.2, 0); c.rect(7, 7, 8, 13, 23); c.rect(8, 7, 8, 13, 22); c.rect(9, 11, 11, 11, 22); c.rect(9, 13, 12, 13, 22); c.px(7, 7, 24); return c.outline()
add('key', tile_key())
def tile_door():
    c = Cv(16, 16); c.rect(1, 0, 14, 15, 54); c.rect(1, 0, 14, 1, 55); c.rect(2, 2, 7, 15, 53); c.rect(8, 2, 13, 15, 54); c.rect(7, 2, 8, 15, 52)
    c.ell(11, 8, 1.4, 1.4, 23); c.rect(11, 9, 11, 11, 22); c.rect(2, 2, 7, 2, 55); c.rect(8, 2, 13, 2, 55); return c.outline()
add('door', tile_door())
def tile_firebar(): c = tile_hard(); c.rect(5, 5, 10, 10, 86); c.rect(6, 6, 9, 9, 87); return c
add('firebar', tile_firebar())
def spr_fireball(f):
    c = Cv(16, 16); c.ell(7.5, 7.5, 3.5 + f * .5, 3.5 + f * .5, 85); c.ell(7.5, 8, 2.4, 2.4, 86); c.px(7, 7, 87); c.px(8, 7, 87); return c.outline()
add('fire0', spr_fireball(0)); add('fire1', spr_fireball(1))
def tile_burner():
    c = Cv(16, 16); c.rect(2, 8, 13, 15, 26); c.rect(2, 8, 13, 9, 27); c.rect(5, 6, 10, 7, 25); c.rect(2, 14, 13, 15, 25); c.ell(8, 11, 2, 2, 85); return c.outline()
add('burner', tile_burner())
def spr_flame(f):
    c = Cv(16, 16)
    for y in range(16):
        w = 5 - y // 4 + (f if y % 4 == 0 else 0); xc = 7.5 + (math.sin(y * .9 + f * 2) * 1.2)
        c.rect(int(xc - w / 2), y, int(xc + w / 2), y, 85 if y > 8 else 86); c.rect(int(xc - w / 4), y, int(xc + w / 4), y, 87 if y > 3 else 87)
    return c.outline()
for f in range(2): add('flame%d' % f, spr_flame(f))
def tile_lift(part, fall):
    c = Cv(16, 16); b = 21 if not fall else 17
    c.rect(0, 2, 15, 8, b + 2); c.rect(0, 2, 15, 3, b + 3); c.rect(0, 7, 15, 8, b)
    if part == 0: c.rect(0, 2, 1, 3, 0); c.px(0, 4, 0)
    if part == 2: c.rect(14, 2, 15, 3, 0); c.px(15, 4, 0)
    for x in range(3, 14, 5): c.rect(x, 5, x + 1, 5, b + 1)
    return c.outline()
for p in range(3): add('lift%d' % p, tile_lift(p, 0)); add('fall%d' % p, tile_lift(p, 1))
def spr_item(kind):
    c = Cv(16, 16)
    if kind == 0:   # GROW: a Mario mushroom whose spots are Sonic gold rings
        c.ball(8, 7, 6.4, 5.4, 84); c.rect(1, 7, 14, 7, 84); c.rect(2, 8, 13, 8, 83)
        c.ball(8, 5, 4.6, 2.4, 86)
        for cx, cy in ((4.6, 6.4), (10.8, 6.5)):
            for y in range(int(cy) - 2, int(cy) + 3):
                for x in range(int(cx) - 3, int(cx) + 4):
                    d = ((x - cx) ** 2 + (y - cy) ** 2) ** .5
                    if 1.1 <= d <= 2.2: c.px(x, y, 30 if d > 1.9 else 24)
        for y in range(8, 14): c.rect(4, y, 11, y, 28 if y < 12 else 26)
        c.rect(4, 8, 4, 13, 30); c.rect(11, 8, 11, 13, 26)
        c.px(6, 10, 31); c.px(9, 10, 31); c.px(6, 11, 29); c.px(9, 11, 29)
    elif kind == 1:   # BOLT: a Sonic item monitor showing a Mario bolt on a dark screen
        c.rect(1, 1, 14, 14, 26); c.rect(1, 1, 14, 1, 28); c.rect(1, 1, 1, 14, 28); c.rect(2, 14, 14, 14, 25); c.rect(14, 2, 14, 14, 25)
        c.rect(3, 3, 12, 12, 31)
        for y in range(4, 12, 2):
            for x in range(4, 12): c.px(x, y, 29)
        for y, x in ((4, 9), (5, 8), (6, 7), (7, 7), (7, 8), (8, 8), (8, 9), (9, 9), (10, 8), (11, 7)): c.px(x, y, 87); c.px(x + 1, y, 86)
        c.px(4, 4, 30); c.px(13, 3, 30)
    elif kind == 3:   # feather: a gold vane on a white quill, tilted, so it still reads at 16 px
        for i in range(11):
            x = 3 + i; y = 12 - i; w = (1, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1)[i]
            c.rect(x - w, y, x + 1, y, 22 if i % 2 else 23); c.px(x + 1, y, 24)
        for i in range(12): c.px(3 + i, 13 - i, 30)
        c.rect(2, 13, 3, 14, 21); c.px(1, 15, 21)
    else:   # STAR: Mario star with Sonic checker shading and eyes
        pts = []
        for i in range(10):
            r = 7 if i % 2 == 0 else 3; a = -math.pi / 2 + i * math.pi / 5; pts.append((8 + r * math.cos(a), 8.5 + r * math.sin(a)))
        im = Image.new('P', (16, 16), 0); ImageDraw.Draw(im).polygon(pts, fill=23); c.a = np.array(im, dtype=np.uint8)
        for y in range(16):
            for x in range(16):
                if c.a[y, x] and ((x >> 1) + (y >> 1)) & 1: c.px(x, y, 24)
        c.px(6, 8, 21); c.px(9, 8, 21); c.px(6, 9, 21); c.px(9, 9, 21); c.rect(7, 11, 8, 11, 22)
    return c.outline()
add('item0', spr_item(0)); add('item1', spr_item(1)); add('item2', spr_item(2)); add('feather', spr_item(3))
# ---- enemies
def spr_walker(f, squash=False):
    c = Cv(16, 16)
    if squash: c.ell(7.5, 13, 6.5, 2.4, 33); c.rect(2, 13, 13, 14, 33); c.rect(3, 13, 12, 13, 34); c.px(5, 12, 30); c.px(10, 12, 30); return c.outline()
    c.ball(8, 8, 7, 6.2, 32); c.rect(3, 12, 12, 13, 33)
    fo = 1 if f else 0; c.ell(4 + fo, 14, 2.3, 1.4, 32); c.ell(11 - fo, 14, 2.3, 1.4, 32)
    c.rect(4, 5, 7, 5, 29); c.rect(9, 5, 12, 5, 29); c.px(7, 6, 29); c.px(9, 6, 29)    # angry brows
    c.rect(5, 6, 6, 8, 30); c.rect(10, 6, 11, 8, 30); c.px(6, 7, 29); c.px(10, 7, 29)
    c.px(5, 1, 29); c.px(4, 0, 29); c.px(11, 1, 29); c.px(12, 0, 29)   # antennae
    return c.outline()
for f in range(2): add('walk%d' % f, spr_walker(f))
add('walksq', spr_walker(0, True))
def spr_wings(f):
    c = Cv(16, 16); o = -2 if f else 1
    c.ell(3, 5 + o, 3, 2.2, 30); c.ell(13, 5 + o, 3, 2.2, 30); c.px(2, 5 + o, 24); c.px(13, 5 + o, 24); return c.outline()
add('wings0', spr_wings(0)); add('wings1', spr_wings(1))
def spr_snail(f, shell=False):
    c = Cv(16, 16)
    if shell:
        c.ball(8, 9, 6.5, 6.5, 36); c.ell(8, 9, 3.5, 3.5, 38); c.ell(8, 9, 1.6, 1.6, 36)
        if f: c.rect(2, 14, 13, 14, 37)
        return c.outline()
    c.rect(1, 12, 14, 14, 53); c.rect(1, 12, 14, 12, 54); c.ell(3, 9, 2, 3, 53); c.px(2, 6, 29); c.px(4, 6, 29); c.px(2, 5, 30); c.px(4, 5, 30)
    c.ball(9, 7, 5.5, 5.8, 36); c.ell(9, 7, 2.6, 2.6, 38); c.ell(9, 7, 1, 1, 36)
    if f: c.rect(0, 14, 2, 14, 53)
    return c.outline()
for f in range(2): add('snail%d' % f, spr_snail(f))
add('shell0', spr_snail(0, True)); add('shell1', spr_snail(1, True))
def spr_swooper(f):
    c = Cv(16, 16); c.ball(8, 9, 4.5, 4.5, 40)
    w = 5 if f else 2
    for s in (-1, 1):
        for i in range(6): xx = 8 + s * (4 + i); yy = 8 - w + (abs(i - 2) * 1) + (0 if f else 3); c.rect(min(xx, xx), yy, xx, yy + 3 - i // 3, 42 if i % 2 else 41)
    c.px(6, 8, 30); c.px(10, 8, 30); c.px(6, 9, 29); c.px(10, 9, 29); c.px(6, 4, 41); c.px(10, 4, 41); c.px(6, 3, 41); c.px(10, 3, 41); return c.outline()
for f in range(2): add('fly%d' % f, spr_swooper(f))
def spr_spiker(f):
    c = Cv(16, 16)
    for k in range(8):
        a = k * math.pi / 4 + f * .4; c.rect(int(8 + 6.5 * math.cos(a)) - 1, int(8.5 + 6.5 * math.sin(a)) - 1, int(8 + 6.5 * math.cos(a)), int(8.5 + 6.5 * math.sin(a)), 47)
    c.ball(8, 8.5, 5.5, 5.5, 44); c.px(6, 7, 30); c.px(10, 7, 30); c.px(6, 8, 29); c.px(10, 8, 29); c.rect(6, 11, 10, 11, 29); return c.outline()
for f in range(2): add('spiker%d' % f, spr_spiker(f))
# ---- bosses (32x32), 3 frames each: idle, act, hurt-flash comes from palette blend at run time
def boss_hopper(f):
    c = Cv(32, 32); sq = 3 if f == 1 else 0
    c.ball(16, 20 + sq, 13, 10 - sq, 48); c.ell(16, 24 + sq, 8, 5, 51); c.ball(8, 9, 5.5, 5.5, 48); c.ball(24, 9, 5.5, 5.5, 48)
    for x in (8, 24): c.ell(x, 9, 3.6, 3.8, 30); c.rect(x - 1, 9, x + 1, 11, 29); c.px(x - 1, 8, 30)
    c.rect(7, 18 + sq, 25, 18 + sq, 49); c.rect(8, 19 + sq, 24, 19 + sq, 29)
    for x in (4, 26): c.ell(x + 2, 29, 4.5, 2.5, 49); c.rect(x, 29, x + 4, 31, 49)
    for x, y in ((11, 15), (19, 14), (15, 12)): c.ell(x, y, 1.4, 1.4, 51)
    return c.outline()
def boss_thrower(f):
    c = Cv(32, 32); c.ball(16, 20, 12, 11, 52); c.ell(16, 24, 7, 6, 55); c.ball(16, 8, 7, 6.5, 52)
    c.rect(10, 5, 22, 5, 53); c.rect(11, 4, 21, 4, 54); c.rect(9, 6, 23, 6, 53)
    for x in (13, 19): c.ell(x, 8, 2, 2, 30); c.px(x, 8, 29); c.px(x, 9, 29)
    c.rect(12, 12, 20, 12, 29); c.rect(11, 3, 12, 5, 56); c.rect(20, 3, 21, 5, 56)
    ay = 6 if f == 1 else 16; c.ball(27, ay, 4.5, 4.5, 56); c.ball(5, 22, 3.5, 5, 52)
    c.rect(9, 29, 14, 31, 53); c.rect(18, 29, 23, 31, 53); return c.outline()
def boss_charger(f):
    c = Cv(32, 32); lean = 2 if f == 1 else 0
    c.ball(15 + lean, 19, 13, 10, 56); c.ball(24 + lean, 15, 8, 8, 56); c.ell(24 + lean, 21, 4, 3, 58)
    c.rect(26 + lean, 5, 28 + lean, 11, 30); c.rect(29 + lean, 6, 30 + lean, 8, 30); c.rect(14 + lean, 8, 16 + lean, 11, 30)
    for x in (22, 27): c.ell(x + lean, 14, 1.8, 1.8, 62 if f else 30); c.px(x + lean, 14, 29)
    for x in (5, 9, 13): c.rect(x, 9, x + 1, 12, 59)
    for x in (5, 12, 19, 25): c.rect(x, 26, x + 3, 31, 57)
    c.rect(3, 15, 6, 22, 57); return c.outline()
def boss_flamer(f):
    c = Cv(32, 32); c.ball(14, 20, 11, 9, 60); c.ell(14, 24, 7, 5, 63); c.ball(23, 11, 6.5, 6, 60); c.rect(27, 12, 31, 14, 61)
    c.ell(22, 8, 2, 2, 30); c.px(22, 8, 29); c.px(22, 9, 29)
    for x in (18, 22, 26): c.rect(x, 2, x + 1, 5, 62)
    for x in (4, 7, 10): c.rect(x, 14 + (x - 4) // 3, x + 1, 17 + (x - 4) // 3, 62)
    c.ell(3, 24, 3, 4, 60); c.rect(6, 28, 10, 31, 61); c.rect(16, 28, 20, 31, 61)
    if f == 1: c.ell(31, 13, 2, 2, 86); c.rect(30, 12, 31, 14, 87)
    return c.outline()
def boss_gatorman(f):
    # the fifth boss: a big snapping turtle in a white shirt and red suspenders with a zig-zag red mustache, flying in a
    # helicopter that is a metal cup with the propeller underneath it, and throwing small enemies at the hero
    c = Cv(32, 32); lif = 1 if f else 0
    # the copter: a metal cup with the propeller underneath it (the blades sweep wider on the second frame)
    c.rect(15, 28, 17, 30, 25)
    c.rect(3 - f, 30, 28 + f, 31, 26); c.rect(1, 29, 6, 29, 27); c.rect(25, 29, 30, 29, 27); c.rect(15, 29, 17, 29, 28)
    c.rect(6, 19, 26, 20, 28)
    for y in range(21, 28):
        ins = (y - 21) // 3; c.rect(7 + ins, y, 25 - ins, y, 27)
    c.rect(8, 21, 9, 27, 28); c.rect(23, 21, 24, 27, 26)
    c.rect(4, 21, 5, 23, 27); c.rect(27, 21, 28, 23, 27)          # cup handles
    # shell on his back (brown, ribbed)
    c.rect(7, 14 + lif, 26, 17 + lif, 52); c.rect(9, 14 + lif, 9, 17 + lif, 54); c.rect(24, 14 + lif, 24, 17 + lif, 54); c.rect(7, 13 + lif, 26, 13 + lif, 55)
    # white shirt with red suspenders and a buckle
    c.rect(12, 13 + lif, 21, 21, WHITE)
    for x in (14, 19): c.rect(x, 13 + lif, x, 21, 45)
    c.rect(16, 18 + lif, 17, 19 + lif, 44)
    # arms: the right one is up with a small enemy in the hand on the throw frame
    c.rect(10, 15 + lif, 12, 19 + lif, 48); c.ell(10, 20 + lif, 2.5, 2.5, 48)
    if f: c.rect(21, 11 + lif, 24, 16 + lif, 48); c.ell(24, 10 + lif, 2.5, 2.5, 48); c.ball(27, 11, 3, 3, 32)
    else: c.rect(21, 14 + lif, 24, 19 + lif, 48); c.ell(24, 20 + lif, 2.5, 2.5, 48)
    # head: a big snapping turtle head with the snout and the teeth
    c.ball(17, 7 + lif, 7, 6.5, 48)
    c.ell(17, 11 + lif, 4, 2.5, 50); c.rect(13, 12 + lif, 21, 12 + lif, 29)
    for x in (14, 16, 19, 21): c.px(x, 13 + lif, WHITE)
    for x in (13, 20):   # white eyes with dark pupils and angry red brows
        c.rect(x - 2, 3 + lif, x + 2, 6 + lif, WHITE); c.rect(x, 4 + lif, x + 1, 6 + lif, 29); c.rect(x - 3, 1 + lif, x + 3, 2 + lif, 44)
    # thin zig-zag red mustache under the eyes, with the tips rolled up
    for i, x in enumerate(range(12, 23)):
        y = 9 + (i & 1); c.rect(x, y, x, y + (0 if i & 1 else 1), 46)
    c.rect(11, 8, 11, 10, 46); c.rect(23, 8, 23, 10, 46)
    return c.outline()
for n, fn in (('hopper', boss_hopper), ('thrower', boss_thrower), ('charger', boss_charger), ('flamer', boss_flamer), ('gatorman', boss_gatorman)):
    for f in range(2): add('b_%s%d' % (n, f), fn(f))
# ---- heroes
def hero(h, big, pose):   # h 0/1, big -> 16x28, pose 0 idle 1-3 run 4 jump 5 skid 6 hurt 7-8 goal
    H = 28 if big else 16; c = Cv(16, H); b = 64 if h == 0 else 72; o = b + 4
    top = 0 if not big else 2; hy = 4 + top
    skin, skinD, hairD, hair, fitD, fit, acD, ac = b + 1, b, b + 2, b + 3, o + 0, o + 1, o + 2, o + 3
    # legs
    ly = H - 4; legs = [(5, 8, 5, 8), (3, 8, 6, 11), (6, 9, 5, 8), (4, 7, 7, 10), (3, 6, 8, 11), (5, 8, 5, 8), (5, 8, 5, 8), (5, 8, 5, 8), (5, 8, 5, 8)][pose]
    if pose == 4: ly -= 1
    for x0, x1, x2, x3 in [legs]:
        c.rect(x0, ly, x0 + 2, H - 1, fitD); c.rect(x2 + 1, ly, x2 + 3, H - 1, fit)
        if h == 0:   # blue overall legs into red shoes with a white cuff (the look the owner asked for)
            sx = x0 - 1 if pose in (1, 3) else x0
            c.rect(sx, H - 3, x0 + 2, H - 3, WHITE); c.rect(sx, H - 2, x0 + 2, H - 1, ac)
            c.rect(x2 + 1, H - 3, x2 + 4, H - 3, WHITE); c.rect(x2 + 1, H - 2, x2 + 4, H - 1, acD)
        else:
            c.rect(x0 - 1 if pose in (1, 3) else x0, H - 2, x0 + 2, H - 1, ac); c.rect(x2 + 1, H - 2, x2 + 4, H - 1, acD)
    body_top = hy + 4
    if h == 0:   # red shirt over blue overalls, white buttons
        c.rect(4, body_top, 11, body_top + 2, ac); c.rect(4, body_top, 5, body_top + 2, acD)
        c.rect(4, body_top + 3, 11, ly + 1, fit); c.rect(4, body_top + 3, 5, ly + 1, fitD)
        c.rect(6, body_top + 1, 9, body_top + 3, fit); c.rect(6, body_top + 1, 6, body_top + 3, fitD)
        c.px(6, body_top + 3, WHITE); c.px(9, body_top + 3, WHITE)
    else:
        c.rect(4, body_top, 11, ly + 1, fit); c.rect(4, body_top, 5, ly + 1, fitD); c.rect(4, body_top + 1, 11, body_top + 1, fit); c.rect(4, ly - 1, 11, ly - 1, ac)
    ax = {0: 11, 1: 12, 2: 10, 3: 12, 4: 13, 5: 11, 6: 12, 7: 13, 8: 13}[pose]; ay = {4: body_top - 2, 7: body_top - 3, 8: body_top - 4, 6: body_top - 1}.get(pose, body_top + 2)
    # arms: sleeve + white glove
    if h == 0:
        c.rect(ax - 1, ay, ax + 1, ay + 1, ac); c.rect(ax - 1, ay + 1, ax + 1, ay + 1, acD); c.rect(ax - 1, ay + 2, ax + 1, ay + 2, WHITE)
    else:
        c.rect(ax - 1, ay, ax + 1, ay + 2, skin); c.rect(ax - 1, ay + 1, ax + 1, ay + 2, ac)
    # head: hedgehog muzzle + back quills; hero A wears a plumber cap, hero B has swept lightning quills, ears and a zigzag tail
    for qx, qy, qw in ((1, hy - 4, 3), (0, hy - 1, 4), (1, hy + 2, 3)):
        c.rect(qx + 1, qy, qx + qw, qy + 2, hairD); c.px(qx, qy + 1, hair)
    c.rect(2, hy - 2, 5, hy + 2, hairD); c.px(3, hy - 3, hair); c.px(2, hy + 3, hair)
    c.ell(8, hy, 5.0, 4.2, skin); c.rect(4, hy + 3, 11, hy + 3, skinD)
    c.rect(10, hy, 13, hy + 2, skin); c.rect(11, hy + 2, 13, hy + 2, skinD); c.px(13, hy, OUTLINE)
    ex = 8; c.rect(ex, hy - 1, ex + 1, hy + 1, WHITE); c.rect(ex + 1, hy - 1, ex + 1, hy, OUTLINE) if pose != 6 else (c.px(ex, hy, OUTLINE), c.px(ex + 1, hy - 1, OUTLINE))
    if h == 0:   # red cap with a white badge, brim to the front
        c.ell(8, hy - 2.6, 5.2, 2.3, ac); c.rect(3, hy - 2, 5, hy - 1, acD); c.rect(8, hy - 1, 13, hy - 1, acD); c.rect(9, hy - 3, 12, hy - 3, ac); c.px(8, hy - 4, WHITE)   # red cap, white badge; the shirt and overalls are drawn above
    else:
        c.rect(5, hy - 6, 6, hy - 4, skin); c.rect(10, hy - 6, 11, hy - 4, skin); c.px(5, hy - 7, hairD); c.px(11, hy - 7, hairD); c.px(10, hy - 4, hair)
        for k in range(4): c.rect(2 + k, hy - 5 + k % 2 * 3, 3 + k, hy - 3 + k % 2 * 3, hair)      # zigzag lightning quills
        c.px(10, hy + 2, 46); c.px(11, hy + 2, 46)                                                  # red cheek
        pts = [(1, ly - 1), (2, ly - 4), (0, ly - 4), (2, ly - 8), (0, ly - 8)]
        for (x0, y0), (x1, y1) in zip(pts, pts[1:]): c.rect(min(x0, x1), min(y0, y1), max(x0, x1) + 1, max(y0, y1), ac)   # bolt tail
        c.rect(4, body_top, 11, body_top, ac)
    return c.outline()
HERO_POSES = 9; HERO_BPOSES = 7
for hh in range(2):
    for p in range(HERO_POSES): add('hero%ds%d' % (hh, p), hero(hh, 0, p))
    for p in range(HERO_BPOSES): add('hero%db%d' % (hh, p), hero(hh, 1, p))
# ---- decor
def decor_bush(th):
    # Mario bush shape with a Sonic checker weave in the lower half
    c = Cv(32, 16)
    for cx, cy, rx, ry in ((8, 10, 8, 5.5), (16, 8, 8.5, 7), (24, 10, 7.5, 5.5)): c.ell(cx, cy, rx, ry, 109)
    c.rect(0, 11, 31, 15, 109)
    for y in range(6, 15):
        for x in range(1, 31): c.px(x, y, 110 if ((x >> 1) + (y >> 1)) & 1 else 109)
    c.ell(8, 7, 5, 2.4, 111); c.ell(16, 5.5, 5.5, 2.8, 111); c.ell(24, 7, 4.5, 2.2, 111)
    return c.outline()
def decor_tree(th):
    # Green Hill tree: checker canopy over a striped trunk
    c = Cv(32, 48)
    c.rect(13, 26, 18, 46, 113); c.rect(13, 26, 13, 46, 114); c.rect(18, 26, 18, 46, 112); c.rect(11, 45, 20, 46, 113)
    c.ball(16, 15, 14, 13, 108); c.ball(7, 22, 8, 6, 108); c.ball(25, 21, 8, 6, 108)
    for y in range(0, 30):
        for x in range(32):
            if c.a[y, x] in (108, 109, 110): c.px(x, y, 110 if ((x >> 1) + (y >> 1)) & 1 else 109)
    c.ell(11, 7, 6, 3.2, 111); c.ell(21, 6, 5, 2.6, 111)
    return c.outline()
def decor_crystal(th):
    c = Cv(32, 32)
    for x, h, w, col in ((6, 22, 4, 108), (13, 30, 5, 112), (21, 18, 4, 108), (26, 12, 3, 112)):
        for y in range(h): ww = max(1, w - y * w // (h + 1)); c.rect(x - ww // 2, 31 - y, x + ww // 2, 31 - y, col + (3 if y > h * .6 else 2 if y > h * .3 else 1))
        c.rect(x - w // 2, 31 - h // 3, x - w // 2, 31, col + 3)
    return c.outline()
def decor_cloud(th):
    c = Cv(48, 24); c.ball(12, 16, 10, 6, 104); c.ball(26, 12, 13, 9, 104); c.ball(38, 16, 9, 6, 104); c.rect(4, 17, 44, 21, 105); c.rect(4, 17, 44, 17, 106); return c
def decor_torch(f):
    c = Cv(16, 32); c.rect(6, 12, 9, 31, 110); c.rect(6, 12, 6, 31, 111); c.rect(4, 8, 11, 12, 109); c.ellipse = None
    c.ell(8, 4 - f, 3, 5, 116 if f else 117); c.ell(8, 5 - f, 1.6, 3, 119); return c.outline()
def decor_tomb(th):
    c = Cv(16, 24); c.rect(2, 8, 13, 23, 110); c.ell(7.5, 8, 6, 5, 110); c.rect(2, 8, 4, 23, 111)
    for y in range(16, 23):
        for x in range(2, 14): c.px(x, y, 111 if ((x >> 1) + (y >> 1)) & 1 else 110)
    c.rect(7, 6, 8, 14, 109); c.rect(5, 9, 10, 9, 109); return c.outline()
def decor_deadtree(th):
    c = Cv(32, 48); c.rect(14, 18, 17, 47, 110)
    for y in range(18, 48):
        for x in (14, 15, 16, 17): c.px(x, y, 111 if ((x + y) >> 1) & 1 else 110)
    for i in range(10): c.px(14 - i, 22 - i, 110); c.px(13 - i, 22 - i, 110); c.px(18 + i, 14 - i // 2 - 1, 110); c.px(19 + i, 14 - i // 2, 110)
    for i in range(6): c.px(8 - i // 2, 12 - i, 110); c.px(24 + i // 2, 6 - i, 110)
    return c.outline()
def decor_weed(f):
    c = Cv(16, 32)
    for k, x in enumerate((4, 8, 12)):
        for y in range(32): c.rect(x + int(math.sin(y * .35 + k + f * 1.3) * 2) , 31 - y, x + 1 + int(math.sin(y * .35 + k + f * 1.3) * 2), 31 - y, 109 + (y % 3 == 0))
    return c.outline()
def decor_coral(th):
    c = Cv(32, 24); c.ball(8, 14, 5, 9, 112); c.ball(16, 10, 5, 12, 113); c.ball(24, 15, 5, 8, 112); return c.outline()
def decor_moon(th):
    c = Cv(32, 32); c.ball(15, 15, 13, 13, 104); c.ell(21, 12, 11, 11, 0); c.ell(19, 15, 12, 11, 0); c.rect(0, 0, 31, 31, 0) if False else None; return c
add('d_bush', decor_bush(0)); add('d_tree', decor_tree(0)); add('d_crystal', decor_crystal(0)); add('d_cloud', decor_cloud(0))
add('d_torch0', decor_torch(0)); add('d_torch1', decor_torch(1)); add('d_tomb', decor_tomb(0)); add('d_dead', decor_deadtree(0))
add('d_weed0', decor_weed(0)); add('d_weed1', decor_weed(1)); add('d_coral', decor_coral(0))

# ---- Sonic-style speed pieces: slopes, spin balls, loop ring, boost pads
def tile_slope(right):
    # 45 degree slope: the same Mario grass cap and Sonic checker soil as the ground, so a slope reads as ground
    c = Cv(16, 16); r = random.Random(11)
    for x in range(16):
        top = 15 - (x if right else 15 - x)
        for y in range(top, 16):
            d = y - top
            if d == 0: col = 4
            elif d < 2: col = 3
            elif d < 4: col = 2
            else: col = (7 if ((x >> 3) + (y >> 3)) & 1 else 6) if (x * y) % 11 else 5
            c.px(x, y, col)
        if r.random() < .3: c.px(x, min(15, top + 7), 8)
        if top > 0: c.px(x, top - 1, OUTLINE)
    if right: c.rect(15, 0, 15, 15, OUTLINE)
    else: c.rect(0, 0, 0, 15, OUTLINE)
    c.rect(0, 15, 15, 15, OUTLINE)
    return c
add('sloper', tile_slope(1)); add('slopel', tile_slope(0))
def spr_ball(h, f):
    c = Cv(16, 16); rp = 120 if h == 0 else 124; c.ball(8, 8, 6.2, 6.2, rp, hl=False); a = f * math.pi / 4 + .3
    for k in range(8): c.px(int(7.5 + 7.4 * math.cos(a + k * math.pi / 4)), int(7.5 + 7.4 * math.sin(a + k * math.pi / 4)), rp + 2)
    for y in range(16):
        for x in range(16):
            dx, dy = x - 7.5, y - 7.5
            if dx * dx + dy * dy <= 40 and abs(dx * math.sin(a) - dy * math.cos(a)) < 1.3: c.px(x, y, rp + 3)
            if dx * dx + dy * dy <= 40 and abs(dx * math.cos(a) + dy * math.sin(a)) < .9 and dx * dx + dy * dy > 8: c.px(x, y, rp)
    c.px(5, 4, WHITE); c.px(6, 4, WHITE); return c.outline()
for h in range(2):
    for f in range(4): add('ball%df%d' % (h, f), spr_ball(h, f))
def spr_ring():
    c = Cv(64, 64); cx, cy = 31.5, 40
    for y in range(64):
        for x in range(64):
            dx, dy = x - cx, y - cy; r = math.hypot(dx, dy)
            if 23.5 <= r <= 28.5:
                lit = (-dx - dy) / (r + 1e-6)
                v = 28 if r < 24.8 else (27 if lit > .2 else 26) if r < 26.8 else 25
                if r < 24.8 and lit < -.4: v = 27
                c.px(x, y, v)
    for k in range(16):
        a = k * math.pi / 8; c.px(int(cx + 26 * math.cos(a)), int(cy + 26 * math.sin(a)), 30)
    return c.outline()
add('ring', spr_ring())
def tile_boost(right, f):
    c = Cv(16, 16); c.rect(0, 0, 15, 15, 26); c.rect(0, 0, 15, 0, 28); c.rect(0, 1, 15, 1, 27); c.rect(0, 15, 15, 15, 25); c.rect(0, 14, 15, 14, 25)
    for k in range(3):
        x0 = (k * 5 + f * 2) % 15
        for i in range(4):
            x = x0 + (i if right else 3 - i); c.px(x % 16, 4 + i, 85); c.px(x % 16, 11 - i, 85); c.px((x + 1) % 16, 4 + i, 87); c.px((x + 1) % 16, 11 - i, 87)
    return c.outline()
for f in range(2): add('boostr%d' % f, tile_boost(1, f))
for f in range(2): add('boostl%d' % f, tile_boost(0, f))
def spr_tube():   # Sonic-style tunnel: a metal tube 2 tiles wide and 5 tall, hollow in the middle so the hero shows inside
    c = Cv(32, 80)
    for y in range(80):
        for x0 in (0, 26):
            c.rect(x0, y, x0 + 5, y, 25); c.rect(x0 + 1, y, x0 + 1, y, 27); c.rect(x0 + 5, y, x0 + 5, y, 26)
        c.px(6, y, 26); c.px(25, y, 28)                     # inner shadow / lit edge
    for y in (8, 24, 40, 56, 72):                            # ring joints, on the walls only
        c.rect(0, y, 7, y + 1, 28); c.rect(24, y, 31, y + 1, 28)
        c.rect(0, y + 2, 7, y + 2, 26); c.rect(24, y + 2, 31, y + 2, 26)
    c.rect(6, 0, 25, 0, 28); c.rect(6, 1, 25, 1, 27)         # mouth rims at the top and the bottom
    c.rect(6, 79, 25, 79, 28); c.rect(6, 78, 25, 78, 27)
    return c.outline()
_tb = spr_tube()
for _r in range(5):
    for _c in range(2):
        _p = Cv(16, 16); _p.a = _tb.a[_r * 16:(_r + 1) * 16, _c * 16:(_c + 1) * 16].copy()
        add('tube%d' % (_r * 2 + _c), _p)

# ---- UI icons (16x16)
def ic(name, fn): add('ui_' + name, fn(Cv(16, 16)).outline())
def i_play(c):
    for y in range(3, 13): w = 8 - abs(y - 8) ; c.rect(4, y, 4 + w, y, 93 if y < 8 else 92)
    return c
def i_erase(c):
    c.rect(3, 5, 12, 11, 46); c.rect(3, 5, 12, 6, 47); c.rect(3, 9, 7, 11, 30); c.rect(7, 5, 7, 11, 44); return c
def i_hand(c):
    c.rect(4, 7, 11, 13, 30); c.rect(4, 7, 11, 8, 28);
    for x in (4, 6, 8, 10): c.rect(x, 3 + (x % 3), x + 1, 8, 30)
    c.rect(2, 8, 3, 11, 30); return c
def i_undo(c):
    for a in range(0, 200, 12):
        x = int(8 + 4.5 * math.cos(math.radians(a - 90))); y = int(9 + 4.5 * math.sin(math.radians(a - 90))); c.rect(x, y, x, y, 30)
    c.rect(2, 2, 7, 2, 30); c.rect(2, 2, 2, 6, 30); c.rect(3, 3, 4, 4, 30); return c
def i_redo(c): return Cv.flip(i_undo(Cv(16, 16)))
def i_menu(c):
    for y in (4, 8, 12): c.rect(3, y, 12, y + 1, 30)
    return c
def i_save(c):
    c.rect(3, 3, 12, 12, 89); c.rect(5, 3, 10, 6, 91); c.rect(5, 9, 10, 12, 30); c.rect(8, 4, 9, 5, 89); return c
def i_world(c):
    c.ball(8, 8, 5.5, 5.5, 88); c.rect(3, 8, 12, 8, 91); c.rect(8, 3, 8, 12, 91); return c
def i_zoom(c):
    c.ball(7, 7, 4, 4, 88); c.rect(10, 10, 13, 13, 30); c.rect(5, 7, 9, 7, 30); return c
def i_bag(c):
    c.rect(3, 6, 12, 13, 53); c.rect(3, 6, 12, 7, 55); c.rect(5, 3, 10, 5, 54); c.rect(5, 3, 5, 6, 53); c.rect(10, 3, 10, 6, 53); c.rect(7, 9, 8, 10, 23); return c
def i_pen(c):
    for k in range(9): c.rect(3 + k, 12 - k, 4 + k, 12 - k, 23 if k > 1 else 30)
    c.px(2, 13, 29); return c
def i_sub(c):
    c.rect(7, 2, 8, 9, 30); c.rect(4, 8, 11, 9, 30); c.rect(5, 10, 10, 10, 30); c.rect(6, 11, 9, 11, 30); c.rect(2, 13, 13, 14, 94); return c
def i_main(c):
    c.rect(7, 13, 8, 6, 30) if False else None; c.rect(7, 6, 8, 13, 30); c.rect(4, 6, 11, 7, 30); c.rect(5, 5, 10, 5, 30); c.rect(6, 4, 9, 4, 30); c.rect(2, 1, 13, 2, 94); return c
def i_left(c):
    for k in range(6): c.rect(10 - k, 8 - k, 10 - k, 8 + k, 30)
    return c
def i_right(c): return Cv.flip(i_left(Cv(16, 16)))
def i_up(c):
    for k in range(6): c.rect(8 - k, 10 - k, 8 + k, 10 - k, 30)
    return c
def i_down(c):
    for k in range(6): c.rect(8 - k, 5 + k, 8 + k, 5 + k, 30)
    return c
def i_lock(c):
    c.rect(4, 7, 11, 13, 23); c.rect(4, 7, 11, 8, 24); c.rect(5, 3, 6, 7, 28); c.rect(9, 3, 10, 7, 28); c.rect(5, 3, 10, 4, 28); c.rect(7, 9, 8, 11, 29); return c
for n, f in (('play', i_play), ('erase', i_erase), ('hand', i_hand), ('undo', i_undo), ('redo', i_redo), ('menu', i_menu), ('save', i_save), ('world', i_world), ('zoom', i_zoom), ('bag', i_bag), ('pen', i_pen), ('sub', i_sub), ('main', i_main), ('left', i_left), ('right', i_right), ('up', i_up), ('down', i_down), ('lock', i_lock)): ic(n, f)

# ------------------------------------------------------------------ backgrounds: 256x96 indexed strips (tileable), bg roles 96-119
# ---- background helpers: Mario round clouds and mounds over Sonic checker bands, in every theme
def bg_cloud(c, x, y, s):
    c.ell(x, y, 7 * s, 4.4 * s, 105); c.ell(x - 6 * s, y + 1.4 * s, 4.4 * s, 3 * s, 105); c.ell(x + 6 * s, y + 1.2 * s, 4.2 * s, 3 * s, 105)
    c.ell(x - 1 * s, y - 2.2 * s, 4.6 * s, 3.2 * s, 106); c.ell(x + 4 * s, y - 1.4 * s, 3.2 * s, 2.6 * s, 106)
    c.rect(int(x - 10 * s), int(y + 3 * s), int(x + 10 * s), int(y + 4 * s), 104)
    for k in range(-9, 10, 3): c.px(int(x + k * s), int(y + 4 * s), 105)
    c.px(int(x - 3 * s), int(y - 4 * s), 107)

def bg_hill(c, base, amp, per, ph, col):
    for x in range(c.w):
        y = int(base - amp * (math.sin((x / c.w) * 2 * math.pi * per + ph) * .5 + .5 * math.sin((x / c.w) * 2 * math.pi * per * 2 + ph * 1.7) * .4 + .5))
        for yy in range(max(y, 0), c.h): c.px(x, yy, col + (3 if yy < y + 2 else 2 if yy < y + 5 else 1 if yy < y + 14 else 0))

def bg_checker(c, y0, t):
    for y in range(y0, c.h):
        for x in range(c.w): c.px(x, y, t[1] if ((x >> 2) + (y >> 2)) & 1 else t[0])
    c.rect(0, y0, c.w - 1, y0, t[2]); c.rect(0, y0 + 1, c.w - 1, y0 + 1, t[1])

def bg_mound(c, x, y, rx, ry, t):
    c.ell(x, y, rx, ry, t[1]); c.ell(x, y, rx, ry, t[1])
    for yy in range(max(0, int(y - ry)), min(c.h, int(y + ry) + 1)):
        for xx in range(max(0, int(x - rx)), min(c.w, int(x + rx) + 1)):
            if c.a[yy, xx] == t[1] and ((xx >> 2) + (yy >> 2)) & 1: c.px(xx, yy, t[0])
    for xx in range(max(0, int(x - rx)), min(c.w, int(x + rx) + 1)):   # bright grass lip on the crown
        for yy in range(max(0, int(y - ry)), min(c.h, int(y + ry * .5))):
            if c.a[yy, xx] in (t[0], t[1]) and c.a[max(0, yy - 1), xx] == 0: c.px(xx, yy, t[2])
    c.ell(x - rx * .25, y - ry * .5, rx * .5, ry * .34, t[2])

def strip_bg(th):
    W, H = 256, 96; c = Cv(W, H); r = random.Random(th * 13 + 2); name = THEMES[th]['name']
    near = (108, 109, 111)
    if name == 'MEADOW':
        bg_hill(c, 46, 22, 1, .4, 96); bg_hill(c, 64, 18, 2, 1.7, 100)
        for x, y, s in ((28, 20, 1.4), (96, 12, 1.2), (164, 24, 1.4), (230, 14, 1.2)): bg_cloud(c, x, y, s)
        bg_checker(c, 80, near)
        for x in (18, 74, 130, 186, 242): bg_mound(c, x, 88, 15, 9, near)
    elif name == 'CAVERN':
        bg_hill(c, 58, 20, 3, .3, 96)
        for x in range(0, W, 16):
            hh = 12 + r.randrange(20)
            for y in range(hh):
                w = max(0, 4 - y // 6); c.rect(x + 8 - w, y, x + 8 + w, y, 99 if y > hh * .7 else 98)
        for x, y in ((26, 34), (74, 24), (140, 40), (198, 28), (236, 46)):
            for k in range(12): c.rect(x, y - k, x, y - k, 118 if k > 5 else 117); c.px(x - 1, y - k, 119)
        bg_checker(c, 82, near)
        for x in (14, 70, 128, 190, 246): bg_mound(c, x, 86, 16, 10, near)
    elif name == 'SKY':
        for k in range(20):
            x, y, rr = r.randrange(W), 50 + r.randrange(30), 9 + r.randrange(11)
            for dx in (-W, 0, W): c.ball(x + dx, y, rr, rr * .72, 104)
        for x, y, s in ((36, 16, 1.4), (132, 10, 1.3), (214, 22, 1.4)): bg_cloud(c, x, y, s)
        bg_checker(c, 76, near)
        for x in (24, 96, 168, 240): bg_mound(c, x, 84, 14, 9, near)
    elif name == 'FORTRESS':
        bg_hill(c, 68, 12, 2, .2, 96)
        for x in range(0, W, 64):
            c.rect(x + 8, 34, x + 40, 95, 101); c.rect(x + 8, 34, x + 40, 34, 103); c.rect(x + 8, 34, x + 8, 95, 102)
            for k in range(0, 33, 8): c.rect(x + 8 + k, 26, x + 12 + k, 34, 101); c.rect(x + 8 + k, 26, x + 8 + k, 34, 102)
            c.rect(x + 20, 48, x + 26, 64, 118); c.rect(x + 21, 50, x + 25, 62, 119)
        bg_cloud(c, 40, 14, 1.3); bg_cloud(c, 180, 18, 1.3)
        for y in range(86, 96): c.rect(0, y, 255, y, 116 if y < 88 else 117 if y < 92 else 118)
        for x in range(0, W, 2): c.px(x, 86 + (x % 3), 119)
        for x in range(1, W, 5): c.px(x, 90 + (x % 4), 119)
    elif name == 'HAUNT':
        bg_hill(c, 60, 20, 2, 1.0, 96); bg_hill(c, 76, 14, 3, .2, 100)
        c.ball(206, 16, 11, 11, 104); c.ell(212, 14, 9, 9, 0)
        for x in (18, 44, 96, 150, 186, 236):
            hh = 10 + (x % 7); c.rect(x, 88 - hh, x + 5, 95, 101); c.ell(x + 2.5, 88 - hh, 3, 3, 101); c.rect(x, 95, x + 5, 95, 100)
        bg_cloud(c, 70, 22, 1.3); bg_cloud(c, 240, 30, 1.2)
        bg_checker(c, 88, near)
    else:   # UNDERWATER
        bg_hill(c, 66, 16, 2, .6, 96); bg_hill(c, 82, 10, 3, 2.2, 100)
        for x in range(0, W, 21):
            hh = 10 + r.randrange(16)
            for y in range(hh):
                xx = x + int(math.sin(y * .5) * 1.5); c.px(xx, 95 - y, 109 + (y % 3 == 0)); c.px(xx + 1, 95 - y, 108 + (y % 3 == 0))
        for x, y in ((40, 30), (120, 22), (200, 36)):
            c.px(x, y, 107); c.px(x + 1, y, 106); c.px(x, y + 1, 106)
        bg_checker(c, 86, near)
    for y in range(H): c.px(W - 1, y, c.a[y, 0])   # keep the 256 px strip seamless when it wraps
    return c
BG = [strip_bg(t) for t in range(NTH)]

# ------------------------------------------------------------------ logo
def make_logo():
    font = logo_font()
    if not font:
        p = os.path.join(OUTP, 'logo.png')
        if os.path.exists(p): return np.array(Image.open(p).convert('RGBA'))
    W, H = 232, 92; big = Image.new('RGBA', (W * 2, H * 2), (0, 0, 0, 0)); d = ImageDraw.Draw(big)
    fb = ImageFont.truetype(font, 78)
    def line(txt, y, c1, c2):
        tw = d.textlength(txt, font=fb); x = (W * 2 - tw) / 2
        mask = Image.new('L', big.size, 0); ImageDraw.Draw(mask).text((x, y), txt, font=fb, fill=255)
        ol = mask.filter(ImageFilter.MaxFilter(11)); big.paste(Image.new('RGBA', big.size, (20, 12, 40, 255)), (0, 0), ol)
        wl = mask.filter(ImageFilter.MaxFilter(5)); big.paste(Image.new('RGBA', big.size, (255, 255, 255, 255)), (0, 0), wl)
        grad = Image.new('RGBA', big.size)
        for yy in range(big.size[1]):
            t = min(1, max(0, (yy - y - 14) / 78)); grad.paste((int(c1[0] + (c2[0] - c1[0]) * t), int(c1[1] + (c2[1] - c1[1]) * t), int(c1[2] + (c2[2] - c1[2]) * t), 255), (0, yy, big.size[0], yy + 1))
        big.paste(grad, (0, 0), mask)
    from PIL import ImageFilter
    line('SOMARI', -8, (255, 112, 80), (214, 24, 56)); line('MAKER', 80, (255, 238, 96), (255, 150, 18))
    sm = big.resize((W, H), Image.LANCZOS); a = np.array(sm)
    a[..., 3] = np.where(a[..., 3] > 110, 255, 0)
    return a
LOGO = make_logo()

# ------------------------------------------------------------------ pack
def main():
    from PIL import ImageFilter  # noqa
    names, blob, off, meta = [], bytearray(), 0, []
    for name, cv in SPR:
        meta.append((name, off, cv.w, cv.h)); blob += cv.a.tobytes(); off += cv.w * cv.h
    bg_off = []
    for t in range(NTH): bg_off.append(off); blob += BG[t].a.tobytes(); off += BG[t].a.size
    while len(blob) % 4: blob += b'\0'
    logo_off = len(blob); lh, lw = LOGO.shape[:2]
    for y in range(lh):
        for x in range(lw):
            r, g, b, a = LOGO[y, x]; blob += struct.pack('<H', c555((int(r), int(g), int(b))) if a else 0)
    pal = bytearray()
    for th in range(NTH):
        for st in range(4): pal += b''.join(struct.pack('<H', v) for v in palette(th, st))
    skies = b''.join(struct.pack('<HH', c555(hx(t['sky'][0])), c555(hx(t['sky'][1]))) for t in THEMES)
    open(os.path.join(DATA, 'art.bin'), 'wb').write(bytes(blob)); open(os.path.join(DATA, 'pal.bin'), 'wb').write(bytes(pal)); open(os.path.join(DATA, 'sky.bin'), 'wb').write(skies)
    h = ['// generated by tools/gen_maker_art.py - do not edit. Offsets into art_bin (8-bit palette indices, 0 = transparent).', '#pragma once']
    for name, o, w, hh in meta: h.append('#define A_%s %d' % (name.upper(), o))
    for t in range(NTH): h.append('#define A_BG%d %d' % (t, bg_off[t]))
    h.append('#define A_LOGO_OFF %d\n#define A_LOGO_W %d\n#define A_LOGO_H %d\n#define NTHEMES %d' % (logo_off, lw, lh, NTH))
    h.append('static const char *const THEME_NAMES[%d] = {%s};' % (NTH, ','.join('"%s"' % t['name'] for t in THEMES)))
    open(os.path.join(SRC, 'mk_atlas.h'), 'w').write('\n'.join(h) + '\n')
    # PNG sheets (themed) for inspection / repainting: meadow style 1 palette
    for th in (0, 1, 3):
        pl = palette(th, 1); cols = 20; rows = (len(SPR) + cols - 1) // cols
        sh = Image.new('RGBA', (cols * 36, rows * 36), (40, 40, 60, 255))
        for i, (name, cv) in enumerate(SPR):
            im = Image.new('RGBA', (cv.w, cv.h), (0, 0, 0, 0))
            for y in range(cv.h):
                for x in range(cv.w):
                    v = cv.a[y, x]
                    if v: p = pl[v]; im.putpixel((x, y), (((p & 31) << 3), (((p >> 5) & 31) << 3), (((p >> 10) & 31) << 3), 255))
            sh.paste(im, ((i % cols) * 36 + 2, (i // cols) * 36 + 2), im)
        sh.save(os.path.join(OUTP, 'sprites_%s.png' % THEMES[th]['name'].lower()))
    for t in range(NTH):
        pl = palette(t, 1); sky = THEMES[t]['sky']; im = Image.new('RGB', (256, 192))
        d = ImageDraw.Draw(im)
        for y in range(192):
            a, b = hx(sky[0]), hx(sky[1]); k = y / 191; d.line([(0, y), (255, y)], fill=tuple(int(a[i] + (b[i] - a[i]) * k) for i in range(3)))
        for y in range(96):
            for x in range(256):
                v = BG[t].a[y, x]
                if v: p = pl[v]; im.putpixel((x, 96 + y), ((p & 31) << 3, ((p >> 5) & 31) << 3, ((p >> 10) & 31) << 3))
        im.save(os.path.join(OUTP, 'background_%s.png' % THEMES[t]['name'].lower()))
    Image.fromarray(LOGO).save(os.path.join(OUTP, 'logo.png'))
    print('sprites', len(SPR), 'art.bin', len(blob), 'bytes; pal', len(pal), 'bytes; logo', lw, 'x', lh)
if __name__ == '__main__': main()
