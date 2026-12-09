#!/usr/bin/env python3
"""Cut the user's character sheets into individual figures and build depth-scaled SNES sprite sets
for the 3D (Mode 7 behind-view) engine: XL 64x64, L 32x32, M 16x16, per palette group."""
import os, sys, math
import numpy as np
from PIL import Image, ImageFilter
from sklearn.cluster import KMeans
sys.path.insert(0, os.path.dirname(__file__))
from gfxlib import tile_bytes, rgb15, pal_bytes
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ART = os.path.join(ROOT, 'assets', 'art'); B = os.path.join(ROOT, 'build'); PREV = os.path.join(B, 'preview')

def figures(fn, grid=None, n=4):
    im = Image.open(os.path.join(ART, fn)).convert('RGB'); a = np.array(im).astype(int)
    bg = np.median(np.concatenate([a[:6].reshape(-1, 3), a[-6:].reshape(-1, 3)]), 0)
    d = np.sqrt(((a - bg) ** 2).sum(-1))
    mask = d > 38
    mask = np.array(Image.fromarray((mask * 255).astype(np.uint8)).filter(ImageFilter.MedianFilter(5))) > 0
    boxes = []
    if grid:
        h, w = mask.shape
        for gy in range(grid[1]):
            for gx in range(grid[0]):
                y0, y1, x0, x1 = gy * h // grid[1], (gy + 1) * h // grid[1], gx * w // grid[0], (gx + 1) * w // grid[0]
                m = mask[y0:y1, x0:x1]; ys, xs = np.where(m)
                boxes.append((x0 + xs.min(), y0 + ys.min(), x0 + xs.max() + 1, y0 + ys.max() + 1))
    else:
        h, w = mask.shape
        col = np.convolve(mask.sum(0).astype(float), np.ones(31) / 31, 'same')
        cuts = [0]
        for i in range(1, n):
            c = i * w // n; r = w // (n * 3)
            cuts.append(c - r + int(np.argmin(col[c - r:c + r])))
        cuts.append(w)
        for x0, x1 in zip(cuts[:-1], cuts[1:]):
            m = mask[:, x0:x1]; ys, xs = np.where(m)
            boxes.append((x0 + xs.min(), ys.min(), x0 + xs.max() + 1, ys.max() + 1))
    out = []
    for (x0, y0, x1, y1) in boxes:
        rgba = np.zeros((y1 - y0, x1 - x0, 4), np.uint8)
        rgba[..., :3] = a[y0:y1, x0:x1]; rgba[..., 3] = mask[y0:y1, x0:x1] * 255
        out.append(Image.fromarray(rgba, 'RGBA'))
    return out

def fit(img, size, flip=False):
    """scale figure to fit a size x size box, feet at the bottom, centred"""
    w, h = img.size; s = min(size / w, size / h) * 0.98
    nw, nh = max(1, round(w * s)), max(1, round(h * s))
    sm = img.resize((nw, nh), Image.LANCZOS)
    c = Image.new('RGBA', (size, size), (0, 0, 0, 0)); c.paste(sm, ((size - nw) // 2, size - nh), sm)
    if flip: c = c.transpose(Image.FLIP_LEFT_RIGHT)
    return c

def quantize_group(imgs, ncol=15, seed=3):
    px = np.concatenate([np.array(i)[..., :3][np.array(i)[..., 3] > 128] for i in imgs]).astype(float)
    rng = np.random.default_rng(seed)
    km = KMeans(ncol - 1, n_init=3, random_state=seed).fit(px[rng.choice(len(px), min(len(px), 24000), replace=False)])
    cols = np.round(km.cluster_centers_ / 255 * 31) * (255 / 31)
    cols = cols[np.argsort(cols.sum(1))]
    # colour 1 = outline/shadow (near black), 2.. = art
    return [(0, 0, 0), (12, 10, 16)] + [tuple(int(v) for v in c) for c in cols]

def index(img, pal, outline=True):
    a = np.array(img); rgb = a[..., :3].astype(float); al = a[..., 3]
    p = np.array(pal[2:], float)
    d = ((rgb[..., None, :] - p[None, None]) ** 2).sum(-1)
    idx = d.argmin(-1) + 2
    idx[al < 110] = 0
    shadow = (al > 0) & (al < 110) & (a[..., 0] == 1)      # baked contact shadow marker
    yy, xx = np.mgrid[0:a.shape[0], 0:a.shape[1]]
    idx[shadow & ((xx + yy) % 2 == 0)] = 1                  # dithered = reads as translucent
    if outline:
        m = idx > 1; o = np.zeros_like(m)
        o[1:] |= m[:-1]; o[:-1] |= m[1:]; o[:, 1:] |= m[:, :-1]; o[:, :-1] |= m[:, 1:]
        idx[o & (idx == 0)] = 1
    return idx

def add_shadow(img, frac=0.55):
    """contact shadow ellipse under the figure (marked with r=1, alpha 60)"""
    w, h = img.size
    a = np.array(img)
    al = a[..., 3] > 110
    ys, xs = np.where(al)
    if len(xs) == 0: return img
    fw = xs.max() - xs.min() + 1
    cx = (xs.min() + xs.max()) / 2; cy = ys.max()
    rx = max(3, fw * frac / 2 + w * 0.04); ry = max(1.5, h * 0.035)
    yy, xx = np.mgrid[0:h, 0:w]
    e = (((xx - cx) / rx) ** 2 + ((yy - cy) / ry) ** 2 <= 1) & ~al
    a[e] = (1, 0, 0, 60)
    return Image.fromarray(a, 'RGBA')

CELL = [128, 64, 64, 32, 32, 16, 16]       # cell size per class
IMG = [128, 64, 48, 32, 24, 16, 8]         # image size per class
NOSHADOW = set()
def fit(img, size, cell, shadow=True):
    w, h = img.size; s = min(size / w, size / h) * 0.96
    nw, nh = max(1, round(w * s)), max(1, round(h * s))
    sm = img.resize((nw, nh), Image.LANCZOS if s < 1 else Image.NEAREST)
    c = Image.new('RGBA', (cell, cell), (0, 0, 0, 0))
    c.paste(sm, ((cell - nw) // 2, cell - nh - max(1, cell // 40)), sm)
    return add_shadow(c) if shadow else c

def vram_rows(idx):
    n = idx.shape[0] // 8
    return b''.join(tile_bytes(idx[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8], 4) for ty in range(n) for tx in range(n))

def quadmask(idx):
    if idx.shape[0] != 32: return 0
    m = 0
    for q, (y, x) in enumerate([(0, 0), (0, 16), (16, 0), (16, 16)]):
        if idx[y:y + 16, x:x + 16].any(): m |= 1 << q
    return m

# ------------------------------------------------------------------ procedural props (reference-scene style)
from PIL import ImageDraw
def P(): return Image.new('RGBA', (128, 128), (0, 0, 0, 0))
def shade(c, f): return tuple(max(0, min(255, int(v * f))) for v in c) + (255,)
def box3d(d, x0, y0, w, h, dep, col, top_f=1.25, side_f=0.7):
    # front face, top face (parallelogram), right side face -> chunky isometric-ish prop
    d.polygon([(x0, y0), (x0 + w, y0), (x0 + w + dep, y0 - dep * 0.6), (x0 + dep, y0 - dep * 0.6)], fill=shade(col, top_f))
    d.polygon([(x0 + w, y0), (x0 + w + dep, y0 - dep * 0.6), (x0 + w + dep, y0 + h - dep * 0.6), (x0 + w, y0 + h)], fill=shade(col, side_f))
    d.rectangle([x0, y0, x0 + w, y0 + h], fill=shade(col, 1))
def prop_crate():
    im = P(); d = ImageDraw.Draw(im); c = (130, 74, 40)
    box3d(d, 18, 52, 76, 70, 22, c)
    for y in range(56, 122, 11): d.line([(18, y), (94, y)], fill=shade(c, 0.75), width=2)
    d.rectangle([18, 52, 94, 122], outline=shade(c, 0.55), width=4)
    d.line([(20, 120), (92, 54)], fill=shade(c, 0.8), width=5)
    return im
def prop_barrel():
    im = P(); d = ImageDraw.Draw(im); c = (52, 104, 48)
    d.rectangle([34, 30, 94, 122], fill=shade(c, 1))
    for x in range(34, 95):
        f = 0.6 + 0.7 * math.sin((x - 34) / 60 * math.pi)
        d.line([(x, 30), (x, 122)], fill=shade(c, f))
    d.ellipse([34, 22, 94, 38], fill=shade(c, 1.35)); d.ellipse([52, 26, 60, 32], fill=shade(c, 0.6))
    for y in (52, 96): d.line([(34, y), (94, y)], fill=shade(c, 0.5), width=3)
    return im
def prop_sandbags():
    im = P(); d = ImageDraw.Draw(im); c = (178, 150, 96)
    for row in range(5):
        y = 108 - row * 15; off = (row % 2) * 12; n = 5 - row // 2
        for k in range(n):
            x = 8 + off + k * 23 + row * 4
            if x + 26 > 124: continue
            d.rounded_rectangle([x, y - 12, x + 26, y + 6], 7, fill=shade(c, 0.85 + 0.1 * (k % 2)), outline=shade(c, 0.5), width=2)
            d.line([(x + 4, y - 8), (x + 20, y - 8)], fill=shade(c, 1.2), width=2)
    return im
def prop_barrier():
    im = P(); d = ImageDraw.Draw(im); c = (160, 162, 158)
    d.polygon([(6, 122), (122, 122), (112, 94), (104, 60), (24, 60), (16, 94)], fill=shade(c, 1))
    d.polygon([(24, 60), (104, 60), (110, 52), (30, 52)], fill=shade(c, 1.25))
    for k in range(9):
        x = 26 + k * 9
        d.polygon([(x, 66), (x + 5, 66), (x + 1, 76), (x - 4, 76)], fill=(230, 190, 30, 255) if k % 2 == 0 else (30, 30, 30, 255))
    d.line([(16, 94), (112, 94)], fill=shade(c, 0.7), width=3)
    d.ellipse([60, 100, 76, 108], fill=shade(c, 0.6))
    return im
def prop_container():
    im = P(); d = ImageDraw.Draw(im); c = (54, 110, 60)
    box3d(d, 4, 40, 100, 82, 18, c)
    for x in range(8, 104, 7): d.line([(x, 42), (x, 120)], fill=shade(c, 0.72), width=2)
    d.rectangle([4, 40, 104, 122], outline=shade(c, 0.45), width=3)
    return im
def prop_fence():
    im = P(); d = ImageDraw.Draw(im); c = (120, 124, 128)
    for x in (6, 64, 122): d.line([(x, 18), (x, 124)], fill=shade(c, 0.8), width=4)
    for k in range(-8, 18):
        d.line([(6 + k * 8, 20), (6 + k * 8 + 100, 122)], fill=shade(c, 1.0), width=1)
        d.line([(122 - k * 8, 20), (122 - k * 8 - 100, 122)], fill=shade(c, 0.9), width=1)
    d.rectangle([0, 0, 127, 19], fill=(0, 0, 0, 0)); d.rectangle([0, 123, 127, 127], fill=(0, 0, 0, 0))
    d.line([(6, 20), (122, 20)], fill=shade(c, 1.1), width=3)
    for k in range(8): d.arc([4 + k * 15, 6, 20 + k * 15, 22], 180, 360, fill=(150, 150, 150, 255), width=1)
    return im
def prop_rubble():
    im = P(); d = ImageDraw.Draw(im); rng = np.random.default_rng(7)
    for k in range(70):
        x = rng.integers(8, 116); y = rng.integers(70, 124); w = rng.integers(6, 18)
        if (x - 64) ** 2 / 3600 + (y - 124) ** 2 / 3000 > 1: continue
        c = [(160, 70, 50), (120, 120, 116), (90, 90, 86), (170, 90, 60)][k % 4]
        d.polygon([(x, y), (x + w, y - 3), (x + w + 2, y + w // 2), (x + 2, y + w // 2 + 2)], fill=shade(c, 0.8 + rng.random() * 0.4))
    return im
def prop_car():
    im = P(); d = ImageDraw.Draw(im); c = (110, 70, 52)
    d.polygon([(4, 112), (124, 112), (124, 84), (100, 80), (86, 58), (36, 58), (24, 80), (4, 84)], fill=shade(c, 0.9))
    d.polygon([(40, 62), (82, 62), (94, 80), (30, 80)], fill=(40, 46, 56, 255))
    for x in (28, 100):
        d.ellipse([x - 13, 100, x + 13, 126], fill=(28, 28, 30, 255)); d.ellipse([x - 6, 107, x + 6, 119], fill=(70, 70, 70, 255))
    for k in range(10): d.ellipse([20 + k * 9, 84 + (k * 7) % 14, 26 + k * 9, 90 + (k * 7) % 14], fill=shade((150, 60, 30), 0.7))
    return im
def prop_lamp():
    im = P(); d = ImageDraw.Draw(im); c = (110, 96, 70)
    d.rectangle([60, 14, 66, 124], fill=shade(c, 1)); d.line([(63, 14), (63, 124)], fill=shade(c, 1.3))
    d.rectangle([44, 8, 82, 14], fill=shade(c, 0.8))
    for x in (44, 70): d.rectangle([x, 2, x + 12, 10], fill=(250, 230, 120, 255)); d.rectangle([x + 2, 4, x + 10, 8], fill=(255, 255, 220, 255))
    return im
def prop_gate():
    im = P(); d = ImageDraw.Draw(im)
    d.rectangle([10, 20, 118, 124], fill=(50, 54, 60, 255)); d.rectangle([22, 32, 106, 124], fill=(30, 200, 120, 255))
    for y in range(36, 124, 8): d.line([(22, y), (106, y)], fill=(150, 255, 200, 255), width=2)
    d.rectangle([10, 20, 118, 30], fill=(230, 190, 30, 255))
    for k in range(6): d.polygon([(10 + k * 20, 20), (20 + k * 20, 20), (14 + k * 20, 30), (4 + k * 20, 30)], fill=(30, 30, 30, 255))
    return im
def prop_pickup():
    im = P(); d = ImageDraw.Draw(im); c = (60, 96, 52)
    box3d(d, 30, 82, 60, 38, 14, c)
    d.rectangle([52, 92, 68, 112], fill=(240, 240, 240, 255)); d.rectangle([56, 88, 64, 116], fill=(240, 240, 240, 255))
    d.rectangle([54, 94, 66, 110], fill=(200, 40, 40, 255)); d.rectangle([58, 90, 62, 114], fill=(200, 40, 40, 255))
    return im
def fx_explosion(stage):
    im = P(); a = np.zeros((128, 128, 4), np.uint8); rng = np.random.default_rng(3 + stage)
    yy, xx = np.mgrid[0:128, 0:128]
    for k in range(26):
        ang = rng.random() * 6.28; r = rng.random() * (30 + stage * 14)
        cx = 64 + math.cos(ang) * r; cy = 80 - abs(math.sin(ang)) * r * 1.1
        rad = 14 + rng.random() * 20 - stage * 2
        m = (xx - cx) ** 2 + (yy - cy) ** 2 < rad ** 2
        t = r / (30 + stage * 14)
        if stage == 0: col = (255, 250, 200) if t < 0.3 else (255, 200, 60) if t < 0.65 else (240, 110, 30)
        elif stage == 1: col = (255, 190, 50) if t < 0.3 else (230, 90, 30) if t < 0.7 else (90, 70, 60)
        else: col = (110, 96, 88) if t < 0.5 else (70, 64, 62)
        a[m] = col + (255,)
    return Image.fromarray(a, 'RGBA')

front = figures('soldiers_front.jpg'); back = figures('soldiers_back.jpg')
inf = figures('infected.jpg'); ali = figures('aliens.jpg', grid=(2, 2))
assert len(front) == 4 and len(back) == 4 and len(inf) == 4 and len(ali) == 4
CLS_FROM_SHEET = [0, 2, 3, 1]     # game class order: assault, tech, specialist, support
ARTS = []   # (name, image(s) source, group, world size W)
def F(k): return front[k]
def Bk(k): return back[k]
for c in range(4): ARTS.append(('sol_back%d' % c, back[CLS_FROM_SHEET[c]], 'cls%d' % c, 50))
for c in range(4): ARTS.append(('sol_front%d' % c, front[CLS_FROM_SHEET[c]], 'cls%d' % c, 50))
INF_FIG = dict(brute=0, civilian=1, bloated=2, crawler=3); ALI_FIG = dict(guard=0, spider=1, lizard=2, jelly=3)
ARTS += [('civilian', inf[1], 'inf', 50), ('crawler', inf[3], 'inf', 60), ('bloated', inf[2], 'inf', 60), ('brute', inf[0], 'inf', 72),
         ('guard', ali[0], 'ali', 58), ('spider', ali[1], 'ali', 66), ('lizard', ali[2], 'ali', 70), ('jelly', ali[3], 'ali', 74)]
PROPS = [('crate', prop_crate, 34), ('barrel', prop_barrel, 30), ('sandbags', prop_sandbags, 44), ('barrier', prop_barrier, 46),
         ('container', prop_container, 96), ('fence', prop_fence, 60), ('rubble', prop_rubble, 50), ('car', prop_car, 84),
         ('lamp', prop_lamp, 96), ('gate', prop_gate, 76), ('pickup', prop_pickup, 30)]
for n, fn, w in PROPS: ARTS.append((n, fn(), 'prop', w))
for st in range(3): ARTS.append(('expl%d' % st, fx_explosion(st), 'fx', 70))
# ---- covert ops: survivor (the civilian figure re-coloured as a living person), indoor props
def humanize(img):
    a = np.array(img).astype(float); rgb = a[..., :3]
    lum = rgb.mean(-1, keepdims=True); r, g, b = rgb[..., 0], rgb[..., 1], rgb[..., 2]
    skin = (g > r * 1.02) & (g > b)                     # sickly green skin -> warm skin tones
    out = rgb.copy()
    out[skin] = (lum[skin] * np.array([1.35, 1.0, 0.78]))
    cloth = ~skin
    out[cloth] = lum[cloth] * np.array([0.75, 0.85, 1.25])   # torn clothes -> blue work clothes
    a[..., :3] = np.clip(out, 0, 255)
    return Image.fromarray(a.astype(np.uint8))
def prop_closet():
    im = P(); d = ImageDraw.Draw(im); c = (96, 108, 116)
    d.rectangle([22, 6, 106, 124], fill=shade(c, 1)); d.rectangle([22, 6, 106, 124], outline=shade(c, 0.5), width=3)
    d.line([(64, 8), (64, 122)], fill=shade(c, 0.45), width=3)
    for x0 in (28, 70):
        for y in range(14, 40, 6): d.line([(x0, y), (x0 + 28, y)], fill=shade(c, 0.6), width=2)
        d.rectangle([x0 + 22, 64, x0 + 26, 78], fill=(200, 200, 190, 255))
    d.rectangle([22, 6, 106, 10], fill=shade(c, 1.3))
    return im
def prop_cabinet():
    im = P(); d = ImageDraw.Draw(im); c = (150, 140, 112)
    box3d(d, 30, 40, 56, 84, 14, c)
    for y in (46, 72, 98): d.rectangle([36, y, 80, y + 20], outline=shade(c, 0.55), width=2); d.rectangle([52, y + 8, 64, y + 11], fill=shade(c, 0.4))
    return im
def prop_desk():
    im = P(); d = ImageDraw.Draw(im); c = (120, 84, 56)
    d.polygon([(6, 74), (104, 66), (122, 78), (24, 88)], fill=shade(c, 1.3))
    d.polygon([(24, 88), (122, 78), (122, 120), (24, 126)], fill=shade(c, 0.9))
    d.polygon([(6, 74), (24, 88), (24, 126), (6, 112)], fill=shade(c, 0.6))
    d.rectangle([60, 40, 92, 66], fill=(40, 44, 50, 255)); d.rectangle([64, 44, 88, 62], fill=(70, 160, 170, 255))
    return im
ARTS += [('survivor', humanize(inf[1]), 'surv', 50), ('closet', prop_closet(), 'prop', 64), ('cabinet', prop_cabinet(), 'prop', 40), ('desk', prop_desk(), 'prop', 58)]
# ---- cardboard box (stealth) and jail-cell bars (covert finale)
def prop_cbox():
    im = P(); d = ImageDraw.Draw(im); c = (176, 134, 82)
    box3d(d, 18, 50, 80, 70, 22, c)
    d.rectangle([54, 50, 62, 120], fill=shade(c, 0.75))                    # tape down the front
    d.polygon([(18, 50), (98, 50), (98 + 0, 50 - 13), (40, 37)], fill=shade(c, 1.3))
    d.line([(26, 72), (44, 72)], fill=shade(c, 0.5), width=2); d.line([(26, 78), (40, 78)], fill=shade(c, 0.5), width=2)   # printed label
    d.rectangle([66, 86, 90, 100], outline=shade(c, 0.55), width=2)
    return im
def prop_bars():
    im = P(); d = ImageDraw.Draw(im); c = (110, 116, 124)
    d.rectangle([6, 8, 122, 18], fill=shade(c, 1.15)); d.rectangle([6, 112, 122, 122], fill=shade(c, 0.8))
    for x in range(12, 120, 13):
        d.rectangle([x, 18, x + 5, 112], fill=shade(c, 1.0)); d.line([(x + 1, 18), (x + 1, 112)], fill=shade(c, 1.35))
    d.rectangle([56, 54, 72, 74], fill=(200, 170, 50, 255)); d.rectangle([61, 60, 67, 68], fill=(30, 26, 20, 255))   # padlock
    return im
import make_skins
_sk = make_skins.build()
ARTS += [('skin_back0', _sk[('clown', 'back')], 'skin0', 52), ('skin_back1', _sk[('girl', 'back')], 'skin1', 50),
         ('skin_front0', _sk[('clown', 'front')], 'skin0', 52), ('skin_front1', _sk[('girl', 'front')], 'skin1', 50),
         ('cbox', prop_cbox(), 'prop', 40), ('bars', prop_bars(), 'prop', 70)]
names = [a[0] for a in ARTS]
# palettes per group
groups = {}
for n, img, g, w in ARTS: groups.setdefault(g, []).append(img)
pals = {}
for g, imgs in groups.items():
    pals[g] = quantize_group([fit(i, 64, 64) for i in imgs])
# FX palette: fixed bright ramp (row 3) shared with explosions and static fx cells
fxpal = [(0, 0, 0), (20, 12, 8), (255, 255, 236), (255, 236, 140), (255, 200, 60), (246, 140, 40), (220, 80, 30), (150, 50, 30),
         (90, 70, 60), (110, 96, 88), (70, 64, 62), (120, 255, 120), (40, 180, 60), (90, 200, 255), (230, 60, 60), (70, 110, 255)]
pals['fx'] = fxpal
def fxindex(img):
    a = np.array(img); rgb = a[..., :3].astype(float); p = np.array(fxpal[2:], float)
    idx = ((rgb[..., None, :] - p[None, None]) ** 2).sum(-1).argmin(-1) + 2
    idx[a[..., 3] < 110] = 0; return idx
BOSS_ART = {8: 'brute', 9: 'crawler', 10: 'spider', 11: 'bloated', 12: 'lizard', 13: 'bloated', 14: 'guard', 15: 'jelly'}
# ------------------------------------------------------------------ animation frames: 0 stand, 1 step L, 2 step R, 3 reload (gun lowered)
WALKERS = {'civilian', 'brute', 'guard', 'lizard', 'bloated', 'survivor'} | {'sol_back%d' % c for c in range(4)} | {'sol_front%d' % c for c in range(4)}
RELOADERS = {'sol_back%d' % c for c in range(4)} | {'sol_front%d' % c for c in range(4)} | {'skin_back0', 'skin_back1', 'skin_front0', 'skin_front1'}
WALKERS |= RELOADERS
def figure_box(a):
    ys, xs = np.where(a[..., 3] > 110); return xs.min(), ys.min(), xs.max() + 1, ys.max() + 1
def walk_frame(img, side):
    """lift one leg: the lower 38% of the figure, left or right of its centre, moves up and slightly forward"""
    a = np.array(img).copy(); x0, y0, x1, y1 = figure_box(a); h = y1 - y0
    cx = (x0 + x1) // 2; ly = y0 + int(h * 0.62); lift = max(1, int(h * 0.06))
    out = a.copy()
    cols = slice(x0, cx) if side == 0 else slice(cx, x1)
    leg = a[ly:y1, cols].copy()
    out[ly:y1, cols] = 0
    out[ly - lift:y1 - lift, cols] = np.where(leg[..., 3:4] > 110, leg, out[ly - lift:y1 - lift, cols])
    # planted leg drawn last so it overlaps cleanly; whole body bobs 1px for the lifted step
    other = slice(cx, x1) if side == 0 else slice(x0, cx)
    out[ly:y1, other] = np.where(a[ly:y1, other][..., 3:4] > 110, a[ly:y1, other], out[ly:y1, other])
    return Image.fromarray(out)
def reload_frame(img):
    """swing the weapon arm down to the side: backward-mapped warp of the gun side of the torso band"""
    a = np.array(img).astype(float); x0, y0, x1, y1 = figure_box(a.astype(np.uint8)); h = y1 - y0; w = x1 - x0
    cx = (x0 + x1) / 2
    rgb = a[..., :3]; lum = rgb.mean(-1); sat = rgb.max(-1) - rgb.min(-1)
    band = slice(y0 + int(h * 0.28), y0 + int(h * 0.70))
    dark = (lum < 70) & (sat < 40) & (a[..., 3] > 110)
    left = dark[band, x0:int(cx)].sum(); right = dark[band, int(cx):x1].sum()
    side = 1 if right >= left else -1
    H_, W_ = a.shape[:2]; yy, xx = np.mgrid[0:H_, 0:W_].astype(float)
    t = np.clip((xx - cx) * side / (w * 0.5), 0, 1) ** 0.8                 # 0 at the spine, 1 at the arm
    ry = (yy - y0) / h
    bw = np.clip((ry - 0.22) / 0.12, 0, 1) * np.clip((0.86 - ry) / 0.16, 0, 1)
    dy = h * 0.16 * t * bw
    dx = -side * w * 0.06 * t * bw                                          # tuck the arm in towards the hip
    sy = np.clip(yy - dy, 0, H_ - 1).astype(int); sx = np.clip(xx - dx, 0, W_ - 1).astype(int)
    out = a[sy, sx]
    return Image.fromarray(out.astype(np.uint8))
NFR = 4
files = []; tab = []; prev = []
for ai, (n, img, g, w) in enumerate(ARTS):
    frames_src = [img, img, img, img]
    if n in WALKERS: frames_src[1] = walk_frame(img, 0); frames_src[2] = walk_frame(img, 1)
    if n in RELOADERS: frames_src[3] = reload_frame(img)
    ent_f = []
    for fr in range(NFR):
        if fr > 0 and frames_src[fr] is img:
            ent_f.append(ent_f[0]); continue
        ent = []
        for cl in range(7):
            if cl == 0 and g not in ('inf', 'ali'):
                ent.append(None); continue
            if fr > 0 and cl in (0, 6):          # boss size / 8px: one frame is enough
                ent.append(ent_f[0][cl]); continue
            im = fit(frames_src[fr], IMG[cl], CELL[cl], shadow=n not in ('fence', 'lamp', 'gate', 'expl0', 'expl1', 'expl2'))
            idx = fxindex(im) if g == 'fx' else index(im, pals[g], outline=(cl >= 3 or g != 'prop'))
            fn = 'a3_%s_%d_%d.bin' % (n, fr, cl)
            open(os.path.join(B, fn), 'wb').write(vram_rows(idx)); files.append(fn)
            ent.append((fn, quadmask(idx)))
            if cl == 1 and (fr == 0 or n in RELOADERS): prev.append((idx, pals[g]))
        ent_f.append(ent)
    tab.append(ent_f)
# static FX cells: 8 x 16x16 (muzzle, tracer, spark, acid, plasma, red marker, blue marker, objective arrow) -> 128x16
fxs = np.zeros((16, 128), int)
def circ(cx, cy, r, c, img):
    for y in range(16):
        for x in range(16):
            if (x - cx) ** 2 + (y - cy) ** 2 <= r * r: img[y, x] = c
cells = []
c0 = np.zeros((16, 16), int); circ(8, 8, 7, 5, c0); circ(8, 8, 5, 4, c0); circ(8, 8, 3, 3, c0); circ(8, 8, 1.5, 2, c0)
for k in range(8):
    x = int(8 + 7.5 * math.cos(k * 0.785)); y = int(8 + 7.5 * math.sin(k * 0.785))
    c0[max(0, min(15, y)), max(0, min(15, x))] = 3
cells.append(c0)
c1 = np.zeros((16, 16), int); c1[6:10, 2:14] = 4; c1[7:9, 3:13] = 3; c1[7:9, 9:13] = 2; cells.append(c1)
c2 = np.zeros((16, 16), int)
for k in range(8):
    for r in range(2, 7):
        c2[int(8 + r * math.sin(k * 0.785)), int(8 + r * math.cos(k * 0.785))] = 3 if r < 4 else 5
c2[7:9, 7:9] = 2; cells.append(c2)
c3 = np.zeros((16, 16), int); circ(8, 9, 5, 12, c3); circ(7, 8, 3, 11, c3); c3[6, 6] = 2; cells.append(c3)
c4 = np.zeros((16, 16), int); circ(8, 8, 6, 15, c4); circ(8, 8, 4, 13, c4); circ(8, 8, 2, 2, c4); cells.append(c4)
for col in (14, 15):
    c = np.zeros((16, 16), int)
    for y in range(9): c[y + 2, 8 - (8 - y) // 1 // 1: 8 + (8 - y)] = col if y < 7 else 1
    c[2:4, :] = 0; c[2:10, 0] = 0
    cells.append(c)
c7 = np.zeros((16, 16), int)
for y in range(10): c7[y, 8 - (y // 2 + 1):8 + (y // 2 + 1)] = 3
c7[10:16, 6:10] = 4; cells.append(c7)
for i, c in enumerate(cells): fxs[:, i * 16:(i + 1) * 16] = c
fxb = b''.join(tile_bytes(fxs[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8], 4) for ty in range(2) for tx in range(16))
open(os.path.join(B, 'fx3d.bin'), 'wb').write(fxb)
xh = np.zeros((16, 16), int)
for i in range(16):
    if i < 6 or i > 9: xh[i, 7:9] = 2; xh[7:9, i] = 2
xh[7:9, 7:9] = 4
xh[[6, 9], 0:6] = 1; xh[[6, 9], 10:16] = 1; xh[0:6, [6, 9]] = 1; xh[10:16, [6, 9]] = 1
open(os.path.join(B, 'xhair3d.bin'), 'wb').write(b''.join(tile_bytes(xh[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8], 4) for ty in range(2) for tx in range(2)))
# palettes
open(os.path.join(B, 'pal_cls3d.bin'), 'wb').write(b''.join(pal_bytes(pals['cls%d' % c]) for c in range(4)))
open(os.path.join(B, 'pal_surv3d.bin'), 'wb').write(pal_bytes(pals['surv']))
open(os.path.join(B, 'pal_skin3d.bin'), 'wb').write(pal_bytes(pals['skin0']) + pal_bytes(pals['skin1']))
open(os.path.join(B, 'pal_grp3d.bin'), 'wb').write(pal_bytes(pals['inf']) + pal_bytes(pals['ali']) + pal_bytes(pals['prop']) + pal_bytes(fxpal))
# flash palette (row 3 variant used for hit flash is the fx palette itself)
# asm table: per art 7 x (dl ptr, db quadmask) ; plus world size and palette group
GROW = {'inf': 0, 'ali': 1, 'prop': 2, 'fx': 3, 'surv': 0}
with open(os.path.join(B, 'art3d.s'), 'w') as f:
    f.write('; generated by make_art3d.py\n')
    for ai, (n, img, g, w) in enumerate(ARTS): f.write('ART_%s = %d\n' % (n.upper(), ai))
    f.write('ART_COUNT = %d\nart3d_tab:\n' % len(ARTS))
    # layout: per art, 4 frames x 7 classes x (dl ptr, db quadmask) = 112 bytes
    for ai, ent_f in enumerate(tab):
        parts = []
        for ent in ent_f:
            for e in ent:
                if e is None: parts.append('  .dl 0\n  .db 0\n')
                else: parts.append('  .dl %s\n  .db %d\n' % (e[0][:-4], e[1]))
        f.write(''.join(parts))
    f.write('art3d_info:     ; world size, palette row (-1 = soldier row)\n')
    for n, img, g, w in ARTS:
        f.write('  .db %d, %d\n' % (w, GROW.get(g, 255)))
open(os.path.join(B, 'art3d_files.txt'), 'w').write('\n'.join(files))
# preview
W = len(prev) * 68
sheet = Image.new('RGB', (W, 68), (40, 40, 60))
for i, (idx, pal) in enumerate(prev):
    cols = np.array([(40, 40, 60)] + [p for p in pal[1:]], np.uint8)
    sheet.paste(Image.fromarray(cols[np.clip(idx, 0, len(pal) - 1)]), (i * 68 + 2, 2))
sheet.resize((W * 2, 136), Image.NEAREST).save(os.path.join(PREV, 'art3d.png'))
print('arts', len(ARTS), 'files', len(files), 'bytes', sum(os.path.getsize(os.path.join(B, x)) for x in files))
