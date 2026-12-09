#!/usr/bin/env python3
"""Base screens in the style of the original game's menus:
 - WEAPON UPGRADE (Electronica): dim armoury warehouse, gear crates and radio racks, a gold-trimmed menu panel
   on the left, your soldier standing on the right, a 'selected' info box top right, footer bar.
 - PRIVATE ROOM: a lived-in bunk room (arcade cabinet, lockers, round table with cans, armchair) with a wall shelf
   for medals/trophies and a pegboard gun rack; menu panel on the right.
Both are drawn at 2x and reduced, then converted to Mode 1 BG1 pictures, one per figure (4 classes + 2 skins).
Also builds the OBJ icon sheet (shelf medals/trophies, rack guns, skateboard) used over the private room."""
import os, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter
sys.path.insert(0, os.path.dirname(__file__))
from img2snes import convert
from gfxlib import tile_bytes, rgb15
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, 'build'); ART = os.path.join(ROOT, 'assets', 'art'); PREV = os.path.join(B, 'preview')
src = open(os.path.join(os.path.dirname(__file__), 'make_art3d.py')).read()
exec(src[src.index('def figures'):src.index('def quantize_group')])
front = figures('soldiers_front.jpg')
CLS_FROM_SHEET = [0, 2, 3, 1]
import make_skins
sk = make_skins.build()
FIGS = [front[CLS_FROM_SHEET[c]] for c in range(4)] + [sk[('clown', 'front')], sk[('girl', 'front')]]
rng = np.random.default_rng(11)
S = 2   # drawn at 2x


def noise_fill(d, box, base, amt, n, rr):
    x0, y0, x1, y1 = box
    d.rectangle(box, fill=base)
    for _ in range(n):
        x, y = rr.integers(x0, x1), rr.integers(y0, y1); v = rr.integers(-amt, amt + 1)
        d.point((x, y), fill=tuple(max(0, min(255, c + v)) for c in base))


def panel(im, box, alpha=0.78, gold=(196, 160, 70)):
    a = np.array(im).astype(float)
    x0, y0, x1, y1 = [v * S for v in box]
    a[y0:y1, x0:x1, :3] = a[y0:y1, x0:x1, :3] * (1 - alpha) + np.array((14, 14, 12)) * alpha
    im2 = Image.fromarray(a.astype(np.uint8)); d = ImageDraw.Draw(im2)
    d.rectangle([x0, y0, x1 - 1, y1 - 1], outline=gold, width=3)
    d.rectangle([x0 + 5, y0 + 5, x1 - 6, y1 - 6], outline=tuple(int(c * 0.45) for c in gold), width=1)
    return im2


def paste_fig(im, fig, cx, feet, height, light=(1.0, 1.0, 1.0)):
    a = np.array(fig); ys, xs = np.where(a[..., 3] > 100)
    fig = fig.crop((xs.min(), ys.min(), xs.max() + 1, ys.max() + 1))
    s = height * S / fig.height
    f2 = fig.resize((max(1, int(fig.width * s)), int(fig.height * s)), Image.LANCZOS)
    arr = np.array(f2).astype(float); arr[..., :3] *= np.array(light)
    f2 = Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8))
    # soft floor shadow
    sh = Image.new('RGBA', (f2.width + 40, 30), (0, 0, 0, 0)); ImageDraw.Draw(sh).ellipse([0, 0, f2.width + 40, 30], fill=(0, 0, 0, 150))
    im.alpha_composite(sh.filter(ImageFilter.GaussianBlur(6)), (int(cx * S - sh.width / 2), int(feet * S - 16)))
    im.alpha_composite(f2, (int(cx * S - f2.width / 2), int(feet * S - f2.height)))


def finish(im, name, k):
    im = im.convert('RGB').resize((256, 224), Image.LANCZOS)
    fn = os.path.join(B, '%s%d_src.png' % (name, k)); im.save(fn)
    n = convert(fn, os.path.join(B, '%s%d' % (name, k)), 'contain', os.path.join(PREV, '%s%d_snes.png' % (name, k)))
    return n


# ------------------------------------------------------------------ WEAPON UPGRADE: armoury warehouse
def warehouse():
    W, H = 256 * S, 224 * S
    im = Image.new('RGBA', (W, H), (30, 34, 30, 255)); d = ImageDraw.Draw(im)
    rr = np.random.default_rng(3)
    # back wall: corrugated metal, two slatted windows with cold light
    noise_fill(d, (0, 0, W, 300), (44, 50, 44), 8, 9000, rr)
    for x in range(0, W, 10): d.line([(x, 0), (x, 300)], fill=(36, 42, 36), width=3)
    for wx in (150, 330):
        d.rectangle([wx, 40, wx + 150, 200], fill=(18, 20, 22))
        for y in range(48, 196, 9): d.rectangle([wx + 6, y, wx + 144, y + 4], fill=(170, 182, 186))
        d.rectangle([wx, 40, wx + 150, 200], outline=(70, 76, 72), width=6)
    # ceiling beams + lamps
    d.rectangle([0, 0, W, 26], fill=(22, 24, 22))
    for x in range(0, W, 128): d.polygon([(x, 0), (x + 40, 0), (x + 90, 26), (x + 50, 26)], fill=(34, 36, 32))
    # metal shelving with green gear cases and radio sets
    for sx0 in (8, 360):
        for y in (150, 230):
            d.rectangle([sx0, y, sx0 + 150, y + 8], fill=(62, 66, 60))
            for k in range(3):
                x = sx0 + 6 + k * 48; h = int(rr.integers(36, 52))
                d.rectangle([x, y - h, x + 42, y], fill=(52, 66, 46)); d.rectangle([x, y - h, x + 42, y - h + 6], fill=(70, 86, 62))
                d.rectangle([x + 8, y - h + 14, x + 34, y - h + 22], fill=(34, 40, 32))
                if k == 1: d.rectangle([x + 4, y - h + 26, x + 38, y - 6], fill=(28, 30, 28)); [d.ellipse([x + 7 + j * 9, y - h + 30, x + 13 + j * 9, y - h + 36], fill=(120, 160, 90)) for j in range(3)]
        d.rectangle([sx0, 100, sx0 + 6, 300], fill=(70, 74, 68)); d.rectangle([sx0 + 144, 100, sx0 + 150, 300], fill=(70, 74, 68))
    # floor: rough concrete with grime
    noise_fill(d, (0, 300, W, H), (88, 92, 82), 16, 26000, rr)
    for _ in range(14):
        x, y, r = rr.integers(0, W), rr.integers(320, H), rr.integers(20, 70)
        d.ellipse([x - r, y - r // 3, x + r, y + r // 3], fill=(70, 74, 66))
    # big foreground crates (left/right) and an ammo case
    def crate(x0, y0, w, h, c):
        d.rectangle([x0, y0, x0 + w, y0 + h], fill=c); d.rectangle([x0, y0, x0 + w, y0 + 10], fill=tuple(int(v * 1.25) for v in c))
        d.rectangle([x0 + w // 2 - 20, y0 + h // 2 - 8, x0 + w // 2 + 20, y0 + h // 2 + 8], fill=tuple(int(v * 0.6) for v in c))
        for y in range(y0 + 30, y0 + h, 30): d.line([(x0, y), (x0 + w, y)], fill=tuple(int(v * 0.75) for v in c), width=3)
    crate(300, 250, 120, 90, (64, 70, 66)); crate(430, 270, 80, 70, (58, 64, 56))
    # haze from the windows
    a = np.array(im).astype(float)
    yy, xx = np.mgrid[0:H, 0:W]
    for wx in (225, 405):
        beam = np.clip(1 - np.abs(xx - wx - (yy - 120) * 0.25) / 120, 0, 1) * np.clip((yy - 40) / 300, 0, 1) * 0.18
        a[..., :3] += beam[..., None] * np.array((170, 190, 200))
    a[..., :3] *= (0.75 + 0.25 * np.clip(1 - np.abs(xx - W / 2) / W * 1.4, 0, 1))[..., None]
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA')


def upgrade_screens():
    base = warehouse(); out = []
    for k, fig in enumerate(FIGS):
        im = base.copy()
        paste_fig(im, fig, 212, 196, 118, light=(1.05, 1.05, 1.08))
        im = panel(im, (2, 10, 166, 198))                  # left menu panel
        im = panel(im, (170, 10, 254, 74), 0.72)           # top right: salvage box
        im = panel(im, (0, 200, 256, 224), 0.88, (120, 100, 50))   # footer
        d = ImageDraw.Draw(im)
        d.rectangle([4 * S, 12 * S, 165 * S, 22 * S], fill=(60, 48, 20))      # title bar strip
        out.append(finish(im, 'upg', k))
    return out


# ------------------------------------------------------------------ PRIVATE ROOM
def room():
    W, H = 256 * S, 224 * S
    im = Image.new('RGBA', (W, H), (24, 30, 34, 255)); d = ImageDraw.Draw(im)
    rr = np.random.default_rng(8)
    # walls: perforated steel panels, teal-grey
    noise_fill(d, (0, 0, W, 300), (46, 58, 62), 7, 12000, rr)
    for x in range(0, W, 64):
        d.rectangle([x, 0, x + 62, 300], outline=(34, 44, 48), width=3)
        for y in range(12, 290, 10):
            for xx in range(x + 8, x + 58, 10): d.point((xx, y), fill=(30, 38, 42))
    # ceiling pipes + duct
    d.rectangle([0, 0, W, 22], fill=(18, 22, 24))
    d.rectangle([0, 22, W, 32], fill=(60, 66, 64)); d.rectangle([0, 34, W, 40], fill=(90, 70, 50))
    d.rectangle([150, 0, 330, 20], fill=(70, 76, 74))
    # HOUNDS poster
    d.rectangle([84, 60, 140, 96], fill=(30, 26, 24)); d.text((90, 72), 'HOUNDS', fill=(210, 200, 180))
    # trophy shelf (wooden plank on brackets)
    d.rectangle([80, 104, 324, 112], fill=(110, 76, 44)); d.rectangle([80, 112, 324, 116], fill=(70, 46, 26))
    for bx in (96, 300): d.polygon([(bx, 116), (bx + 10, 116), (bx + 10, 136)], fill=(60, 60, 60))
    # pegboard gun rack
    d.rectangle([80, 130, 254, 268], fill=(96, 78, 52)); d.rectangle([80, 130, 254, 268], outline=(60, 46, 30), width=4)
    for y in range(140, 262, 12):
        for x in range(90, 250, 12): d.ellipse([x, y, x + 3, y + 3], fill=(64, 50, 34))
    # lockers (behind the figure)
    for k in range(2):
        x0 = 258 + k * 36
        d.rectangle([x0, 70, x0 + 34, 300], fill=(56, 66, 70)); d.rectangle([x0, 70, x0 + 34, 300], outline=(30, 36, 40), width=3)
        for y in range(84, 120, 6): d.line([(x0 + 6, y), (x0 + 28, y)], fill=(34, 40, 44), width=2)
        d.rectangle([x0 + 26, 170, x0 + 30, 190], fill=(160, 160, 150))
    # arcade cabinet (left), glowing screen
    d.polygon([(2, 120), (64, 110), (70, 392), (2, 392)], fill=(30, 26, 34))
    d.polygon([(8, 140), (60, 132), (60, 200), (8, 206)], fill=(60, 40, 90))
    for y in range(140, 205, 4): d.line([(10, y), (58, y - 6)], fill=(110, 70, 160), width=1)
    d.rectangle([8, 112, 62, 130], fill=(200, 60, 40)); d.text((14, 116), 'GAME', fill=(255, 230, 120))
    d.rectangle([4, 220, 66, 240], fill=(40, 36, 44)); d.ellipse([16, 224, 26, 234], fill=(220, 40, 40)); d.ellipse([34, 224, 44, 234], fill=(40, 120, 220))
    # floor: worn steel plate
    noise_fill(d, (0, 300, W, H), (60, 66, 66), 10, 20000, rr)
    for y in range(300, H, 40): d.line([(0, y), (W, y)], fill=(48, 52, 52), width=2)
    # armchair + round table with cans
    d.rounded_rectangle([70, 300, 150, 390], 16, fill=(40, 34, 30)); d.rounded_rectangle([60, 330, 160, 400], 14, fill=(50, 42, 36))
    d.ellipse([110, 330, 260, 380], fill=(24, 26, 26)); d.ellipse([114, 332, 256, 372], fill=(44, 48, 48))
    d.rectangle([178, 370, 192, 420], fill=(30, 30, 30))
    for k, (cx, c) in enumerate([(150, (200, 200, 190)), (176, (190, 40, 40)), (204, (200, 200, 190)), (226, (60, 120, 60))]):
        d.rectangle([cx, 330 + (k % 2) * 6, cx + 12, 352 + (k % 2) * 6], fill=c); d.rectangle([cx, 330 + (k % 2) * 6, cx + 12, 334 + (k % 2) * 6], fill=(160, 160, 160))
    d.polygon([(130, 356), (170, 350), (176, 362), (136, 368)], fill=(200, 190, 160))       # newspaper
    # monitor glow on the back wall + a warm lamp
    a = np.array(im).astype(float); yy, xx = np.mgrid[0:H, 0:W]
    a[..., :3] += (np.exp(-((xx - 36) ** 2 + (yy - 170) ** 2) / 4000.0) * 60)[..., None] * np.array((0.6, 0.4, 1.0))
    a[..., :3] += (np.exp(-((xx - 200) ** 2 + (yy - 60) ** 2) / 9000.0) * 50)[..., None] * np.array((1.0, 0.8, 0.5))
    a[..., :3] *= (0.7 + 0.3 * np.clip(1 - ((xx - 220) ** 2 + (yy - 220) ** 2) / 120000.0, 0, 1))[..., None]
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA')


def private_screens():
    base = room(); out = []
    for k, fig in enumerate(FIGS):
        im = base.copy()
        paste_fig(im, fig, 142, 196, 112, light=(0.95, 0.95, 1.0))
        im = panel(im, (170, 6, 254, 198))                 # right menu panel
        im = panel(im, (0, 200, 256, 224), 0.88, (120, 100, 50))
        out.append(finish(im, 'prv', k))
    return out


# ------------------------------------------------------------------ PRODUCTION: workshop hangar, item ring with branching options
RING = (110, 72, 28)                                      # centre x, y, radius (screen px)
NODES = [(156, 22, 254, 42), (156, 62, 254, 82), (156, 102, 254, 122)]
def hangar():
    W, H = 256 * S, 224 * S
    im = Image.new('RGBA', (W, H), (40, 34, 28, 255)); d = ImageDraw.Draw(im)
    rr = np.random.default_rng(21)
    noise_fill(d, (0, 0, W, 290), (62, 54, 44), 9, 14000, rr)            # rusted back wall
    for x in range(0, W, 46): d.rectangle([x, 0, x + 6, 290], fill=(44, 38, 30))   # steel columns
    for y in (60, 150, 230): d.rectangle([0, y, W, y + 8], fill=(80, 70, 56))      # wall girders
    # pipes along the ceiling, hanging chains with hooks
    d.rectangle([0, 0, W, 30], fill=(26, 22, 18))
    for k, y in enumerate((34, 48, 60)): d.rectangle([0, y, W, y + 8], fill=(96 - k * 12, 80 - k * 10, 60 - k * 8))
    for x in range(30, W, 70):
        for y in range(68, 160, 8): d.ellipse([x - 3, y, x + 3, y + 7], outline=(70, 66, 60), width=2)
        d.arc([x - 8, 158, x + 8, 176], 0, 200, fill=(150, 140, 120), width=3)
    # workbench with tools behind the player, crates right
    d.rectangle([0, 230, 170, 250], fill=(90, 66, 40)); d.rectangle([0, 250, 170, 300], fill=(60, 44, 28))
    for x in range(10, 160, 30): d.rectangle([x, 206, x + 14, 230], fill=(70, 74, 78))
    d.rectangle([380, 220, 500, 300], fill=(76, 60, 40)); d.rectangle([390, 180, 470, 220], fill=(84, 66, 44))
    # concrete floor with oil stains, warm work light
    noise_fill(d, (0, 290, W, H), (82, 74, 62), 14, 26000, rr)
    for _ in range(10):
        x, y, r = rr.integers(0, W), rr.integers(300, H), rr.integers(18, 60); d.ellipse([x - r, y - r // 3, x + r, y + r // 3], fill=(64, 58, 48))
    a = np.array(im).astype(float); yy, xx = np.mgrid[0:H, 0:W]
    a[..., :3] += (np.exp(-((xx - 200) ** 2 + (yy - 140) ** 2) / 26000.0) * 70)[..., None] * np.array((1.0, 0.75, 0.45))
    a[..., :3] *= (0.6 + 0.4 * np.clip(1 - np.abs(xx - 210) / 420, 0, 1))[..., None]
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA')

def ring(im):
    cx, cy, r = [v * S for v in RING]
    a = np.array(im).astype(float); yy, xx = np.mgrid[0:a.shape[0], 0:a.shape[1]]
    dd = np.sqrt((xx - cx) ** 2 + (yy - cy) ** 2)
    inside = dd < r
    a[inside, :3] = a[inside, :3] * 0.25 + np.array((10, 14, 18)) * 0.75
    glow = np.exp(-((dd - r) ** 2) / (2 * 14.0 ** 2)) * 0.6
    a[..., :3] += glow[..., None] * np.array((230, 190, 90))
    im2 = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA'); d = ImageDraw.Draw(im2)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=(240, 200, 90), width=5)
    d.ellipse([cx - r + 10, cy - r + 10, cx + r - 10, cy + r - 10], outline=(120, 96, 44), width=2)
    for k in range(24):                                   # tick marks
        t = k / 24 * 2 * np.pi; d.line([(cx + np.cos(t) * (r - 4), cy + np.sin(t) * (r - 4)), (cx + np.cos(t) * (r + 6), cy + np.sin(t) * (r + 6))], fill=(240, 200, 90), width=2)
    for (x0, y0, x1, y1) in NODES:                        # branches out to the option plates
        my = (y0 + y1) // 2 * S
        d.line([(cx + r, cy), ((cx + r + x0 * S) // 2, cy), ((cx + r + x0 * S) // 2, my), (x0 * S, my)], fill=(240, 200, 90), width=4)
        d.ellipse([x0 * S - 7, my - 7, x0 * S + 7, my + 7], fill=(240, 200, 90))
    return im2

def production_screens():
    base = hangar(); out = []
    for k, fig in enumerate(FIGS):
        im = base.copy()
        paste_fig(im, fig, 30, 198, 112, light=(1.08, 0.98, 0.9))
        im = ring(im)
        for nd in NODES: im = panel(im, nd, 0.8)
        im = panel(im, (78, 132, 238, 164), 0.8)            # weapon plate under the ring
        im = panel(im, (2, 2, 122, 18), 0.8)                # title plate
        im = panel(im, (0, 192, 256, 224), 0.88, (120, 100, 50))
        out.append(finish(im, 'pdn', k))
    return out


# ------------------------------------------------------------------ STORAGE: inventory grid + selected item view
GRID = (8, 24, 4, 4, 38, 30)                               # x0, y0, cols, rows, cell w, cell h
def storage_screen():
    W, H = 256 * S, 224 * S
    im = Image.new('RGBA', (W, H), (26, 26, 24, 255)); d = ImageDraw.Draw(im)
    rr = np.random.default_rng(31)
    noise_fill(d, (0, 0, W, H), (34, 34, 30), 6, 30000, rr)            # brushed dark metal
    for y in range(0, H, 6): d.line([(0, y), (W, y)], fill=(30, 30, 27))
    im = panel(im, (2, 2, 160, 172), 0.6)                # inventory frame
    d = ImageDraw.Draw(im)
    d.rectangle([4 * S, 4 * S, 158 * S, 18 * S], fill=(60, 48, 20))
    x0, y0, nc, nr, cw, ch = GRID
    for r in range(nr):
        for c in range(nc):
            bx, by = (x0 + c * cw) * S, (y0 + r * ch) * S
            d.rectangle([bx, by, bx + (cw - 4) * S, by + (ch - 4) * S], fill=(22, 22, 20), outline=(92, 88, 70), width=2)
            d.rectangle([bx + 4, by + 4, bx + (cw - 4) * S - 4, by + 10], fill=(40, 40, 36))
    im = panel(im, (164, 2, 254, 172), 0.6)              # selected item
    d = ImageDraw.Draw(im)
    d.rectangle([168 * S, 22 * S, 250 * S, 70 * S], fill=(16, 18, 18), outline=(150, 130, 60), width=3)   # item display
    a = np.array(im).astype(float); yy, xx = np.mgrid[0:H, 0:W]
    a[..., :3] += (np.exp(-((xx - 209 * S) ** 2 + (yy - 46 * S) ** 2) / 3000.0) * 50)[..., None] * np.array((0.3, 0.8, 1.0))
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA')
    im = panel(im, (0, 176, 256, 224), 0.88, (120, 100, 50))
    return finish(im, 'sto', 0)


# ------------------------------------------------------------------ FRAGMENTATION: domed lab with specimen tubes
def lab_screen():
    W, H = 256 * S, 224 * S
    im = Image.new('RGBA', (W, H), (30, 40, 44, 255)); d = ImageDraw.Draw(im)
    rr = np.random.default_rng(41)
    noise_fill(d, (0, 0, W, 220), (64, 76, 80), 7, 16000, rr)          # domed white-grey walls
    d.rectangle([0, 120, W, 130], fill=(190, 140, 40))                 # yellow stripe
    # curved ceiling with light strips
    for k in range(6):
        y = 10 + k * 14; d.arc([-200 + k * 20, y - 260, W + 200 - k * 20, y + 60], 200, 340, fill=(200, 230, 240), width=4)
    # wall console with blinking lights (left), shelving (right)
    d.rounded_rectangle([12, 100, 110, 180], 8, fill=(40, 56, 62), outline=(90, 200, 230), width=3)
    for j in range(18): d.rectangle([24 + (j % 6) * 14, 112 + (j // 6) * 14, 30 + (j % 6) * 14, 118 + (j // 6) * 14], fill=[(220, 60, 60), (240, 200, 80), (80, 220, 120)][j % 3])
    d.rectangle([400, 140, 500, 250], outline=(70, 80, 84), width=4)
    for y in (170, 210): d.line([(400, y), (500, y)], fill=(70, 80, 84), width=4)
    # floor: dark, glossy, orange ring around the tube dais
    noise_fill(d, (0, 220, W, H), (34, 40, 42), 8, 16000, rr)
    d.ellipse([96, 236, 416, 300], outline=(200, 140, 40), width=6)
    d.ellipse([140, 244, 372, 290], fill=(26, 30, 30))
    # three specimen tubes with infected silhouettes in green fluid
    inf = figures('infected.jpg')
    for k, (tx, th) in enumerate([(176, 170), (256, 150), (336, 170)]):
        BASE = 262
        w = 62 if k != 1 else 54
        top = BASE - th - 20
        d.ellipse([tx - w // 2 - 10, top - 18, tx + w // 2 + 10, top + 10], fill=(150, 170, 160))
        d.rectangle([tx - w // 2, top, tx + w // 2, BASE + 4], fill=(70, 150, 70))
        spec = inf[[1, 3, 2][k]]
        a_ = np.array(spec); ys, xs = np.where(a_[..., 3] > 100); spec = spec.crop((xs.min(), ys.min(), xs.max() + 1, ys.max() + 1))
        sc = (th - 30) / spec.height; sp = spec.resize((max(1, int(spec.width * sc)), int(spec.height * sc)))
        arr = np.array(sp).astype(float); arr[..., :3] = arr[..., :3] * 0.35 + np.array((20, 70, 20)) * 0.65
        sp = Image.fromarray(arr.astype(np.uint8)); sp.thumbnail((w - 6, th))
        im.alpha_composite(sp, (tx - sp.width // 2, BASE - 10 - sp.height))
        d = ImageDraw.Draw(im)
        for y in (top + 40, top + th // 2 + 30): d.rectangle([tx - w // 2 - 4, y, tx + w // 2 + 4, y + 7], fill=(40, 46, 48))
        d.line([(tx - w // 2 + 8, top + 10), (tx - w // 2 + 8, BASE - 4)], fill=(200, 240, 200), width=3)   # glass highlight
        d.ellipse([tx - w // 2 - 10, BASE - 4, tx + w // 2 + 10, BASE + 16], fill=(170, 190, 180)); d.ellipse([tx - w // 2, BASE, tx + w // 2, BASE + 12], fill=(130, 230, 110))
    a = np.array(im).astype(float); yy, xx = np.mgrid[0:H, 0:W]
    a[..., :3] += (np.exp(-((xx - 256) ** 2 + (yy - 180) ** 2) / 22000.0) * 80)[..., None] * np.array((0.45, 1.0, 0.35))
    a[..., :3] += (np.exp(-((xx - 60) ** 2 + (yy - 160) ** 2) / 4000.0) * 40)[..., None] * np.array((0.3, 0.8, 1.0))
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8), 'RGBA')
    im = panel(im, (2, 2, 138, 22), 0.8)                 # title plate
    im = panel(im, (4, 140, 252, 194), 0.8)              # menu / salvage panel (rows 18-23)
    im = panel(im, (0, 196, 256, 224), 0.88, (120, 100, 50))
    return finish(im, 'lab', 0)

# ------------------------------------------------------------------ OBJ icons (16x16 cells; guns/skateboard 32x16)
def icons():
    cells = []
    def C(): return Image.new('RGBA', (16, 16), (0, 0, 0, 0))
    def medal(rib, disc, mark):
        im = C(); d = ImageDraw.Draw(im)
        d.polygon([(4, 0), (12, 0), (10, 7), (6, 7)], fill=rib); d.line([(8, 0), (8, 6)], fill=tuple(int(v * 0.6) for v in rib[:3]) + (255,))
        d.ellipse([3, 6, 13, 15], fill=disc); d.ellipse([4, 7, 12, 14], outline=tuple(int(v * 0.7) for v in disc[:3]) + (255,))
        mark(d); return im
    gold = (230, 190, 60, 255); silver = (200, 204, 210, 255)
    cells.append(medal((180, 30, 30, 255), gold, lambda d: d.polygon([(8, 8), (9, 10), (11, 10), (9, 12), (10, 14), (8, 12), (6, 14), (7, 12), (5, 10), (7, 10)], fill=(150, 100, 20, 255))))
    im = C(); d = ImageDraw.Draw(im)            # foxhound patch: shield with a dog head
    d.polygon([(2, 1), (14, 1), (14, 9), (8, 15), (2, 9)], fill=(60, 80, 50, 255)); d.polygon([(2, 1), (14, 1), (14, 9), (8, 15), (2, 9)], outline=(200, 170, 60, 255))
    d.polygon([(5, 5), (7, 3), (10, 4), (12, 7), (9, 8), (7, 11), (5, 8)], fill=(170, 120, 60, 255)); d.point((9, 5), fill=(20, 20, 20, 255))
    cells.append(im)
    cells.append(medal((40, 80, 180, 255), silver, lambda d: d.rectangle([6, 9, 10, 12], fill=(60, 90, 160, 255))))
    cells.append(medal((90, 60, 30, 255), gold, lambda d: (d.rectangle([5, 9, 11, 13], fill=(176, 134, 82, 255)), d.line([(5, 9), (11, 9)], fill=(120, 90, 50, 255)))))
    for cup in (gold, silver):
        im = C(); d = ImageDraw.Draw(im)
        d.polygon([(3, 1), (13, 1), (11, 8), (5, 8)], fill=cup); d.arc([0, 1, 5, 7], 90, 270, fill=cup); d.arc([11, 1, 16, 7], 270, 90, fill=cup)
        d.rectangle([7, 8, 9, 11], fill=cup); d.rectangle([4, 12, 12, 15], fill=(80, 60, 40, 255)); cells.append(im)
    im = C(); d = ImageDraw.Draw(im)            # body armour vest
    d.polygon([(3, 2), (6, 1), (10, 1), (13, 2), (13, 15), (3, 15)], fill=(70, 80, 70, 255)); d.rectangle([5, 6, 11, 10], fill=(50, 58, 50, 255)); d.line([(8, 1), (8, 15)], fill=(40, 46, 40, 255))
    cells.append(im)
    def gun(body, parts):
        im = Image.new('RGBA', (32, 16), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
        for kind, box, col in parts:
            (d.rectangle if kind == 'r' else d.polygon)(box, fill=col)
        return im
    g = (60, 62, 66, 255); g2 = (40, 42, 44, 255); wood = (120, 80, 44, 255); blu = (90, 200, 255, 255)
    guns = [gun(g, [('r', [2, 6, 26, 9], g), ('r', [26, 7, 31, 8], g2), ('r', [12, 9, 15, 14], g2), ('r', [0, 7, 4, 12], g2)]),           # AR
            gun(g, [('r', [4, 6, 30, 8], g2), ('r', [8, 8, 22, 10], wood), ('r', [0, 7, 6, 12], wood)]),                                   # SG
            gun(g, [('r', [2, 7, 31, 8], g), ('r', [10, 4, 20, 6], g2), ('r', [0, 7, 6, 12], g2), ('r', [14, 8, 16, 12], g2)]),            # SR
            gun(g, [('r', [2, 5, 24, 11], g), ('r', [24, 6, 31, 10], g2), ('r', [8, 11, 16, 15], (140, 120, 40, 255))]),                   # MG
            gun(g, [('r', [2, 4, 22, 11], (70, 86, 60, 255)), ('r', [22, 5, 30, 10], g2), ('r', [10, 11, 13, 15], g2)]),                   # GL
            gun(g, [('r', [8, 5, 22, 8], g), ('r', [9, 8, 13, 14], g2)]),                                                                   # PS
            gun(g, [('r', [2, 6, 28, 10], (70, 74, 90, 255)), ('r', [6, 7, 26, 9], blu), ('r', [28, 7, 31, 9], blu), ('r', [12, 10, 15, 14], g2)])]   # RG
    board = Image.new('RGBA', (32, 16), (0, 0, 0, 0)); d = ImageDraw.Draw(board)
    d.rounded_rectangle([1, 5, 30, 9], 2, fill=(200, 40, 140, 255)); d.line([(3, 6), (28, 6)], fill=(250, 220, 60, 255))
    for wx in (6, 23): d.ellipse([wx - 2, 9, wx + 2, 13], fill=(240, 240, 230, 255))
    wide = guns + [board]
    extra = []
    im = C(); d = ImageDraw.Draw(im)            # MIL: gear wheel
    d.ellipse([2, 2, 14, 14], fill=(150, 150, 140, 255)); d.ellipse([6, 6, 10, 10], fill=(40, 40, 40, 255))
    for t in range(8): x = 8 + int(7 * np.cos(t * 0.785)); y = 8 + int(7 * np.sin(t * 0.785)); d.rectangle([x - 1, y - 1, x + 1, y + 1], fill=(150, 150, 140, 255))
    extra.append(im)
    im = C(); d = ImageDraw.Draw(im)            # TISSUE: green blob in a jar
    d.rectangle([4, 3, 12, 15], fill=(160, 190, 200, 255)); d.ellipse([5, 7, 11, 14], fill=(90, 190, 60, 255)); d.rectangle([4, 1, 12, 3], fill=(90, 90, 90, 255))
    extra.append(im)
    im = C(); d = ImageDraw.Draw(im)            # CORE: glowing cell
    d.rectangle([5, 1, 11, 15], fill=(60, 62, 70, 255)); d.rectangle([6, 3, 10, 13], fill=(90, 200, 255, 255)); d.rectangle([7, 0, 9, 1], fill=(200, 200, 200, 255))
    extra.append(im)
    im = C(); d = ImageDraw.Draw(im)            # PLANS: blueprint roll
    d.rectangle([2, 3, 14, 13], fill=(40, 90, 180, 255)); d.line([(4, 6), (12, 6)], fill=(220, 230, 255, 255)); d.line([(4, 9), (10, 9)], fill=(220, 230, 255, 255)); d.rectangle([12, 3, 14, 13], fill=(200, 200, 210, 255))
    extra.append(im)
    im = C(); d = ImageDraw.Draw(im)            # grenade
    d.ellipse([4, 5, 12, 15], fill=(70, 90, 60, 255)); d.rectangle([7, 2, 10, 5], fill=(150, 150, 150, 255)); d.line([(10, 3), (13, 6)], fill=(200, 200, 60, 255))
    extra.append(im)
    im = C(); d = ImageDraw.Draw(im)            # '?' unknown
    d.rectangle([1, 1, 14, 14], fill=(40, 40, 44, 255)); d.text((5, 2), '?', fill=(200, 200, 200, 255))
    extra.append(im)
    im = C(); d = ImageDraw.Draw(im)            # gold corner bracket (cursor)
    d.rectangle([0, 0, 9, 2], fill=(250, 210, 80, 255)); d.rectangle([0, 0, 2, 9], fill=(250, 210, 80, 255))
    extra.append(im)
    # palette: quantize everything to 15 colours
    allpx = np.concatenate([np.array(c).reshape(-1, 4) for c in cells + wide + extra]); allpx = allpx[allpx[:, 3] > 100][:, :3].astype(float)
    from sklearn.cluster import KMeans
    km = KMeans(15, n_init=4, random_state=2).fit(allpx)
    pal = [(0, 0, 0)] + [tuple(int(round(v / 255 * 31) * 255 / 31) for v in c) for c in km.cluster_centers_]
    P = np.array(pal[1:], float)
    def idx(img):
        a = np.array(img); i = ((a[..., :3][..., None, :].astype(float) - P) ** 2).sum(-1).argmin(-1) + 1; i[a[..., 3] < 100] = 0; return i
    # sheet: 8 cells per row of 16x16; cells 0-6 small, then each wide item takes two cells
    items = [idx(c) for c in cells]
    for w in wide: iw = idx(w); items += [iw[:, :16], iw[:, 16:]]
    items += [idx(c) for c in extra]          # cells 23-29: MIL, TISSUE, CORE, PLANS, grenade, '?', corner
    rows = (len(items) + 7) // 8
    sheet = np.zeros((rows * 16, 128), int)
    for k, it in enumerate(items): sheet[(k // 8) * 16:(k // 8) * 16 + 16, (k % 8) * 16:(k % 8) * 16 + 16] = it
    chrb = b''.join(tile_bytes(sheet[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8], 4) for ty in range(rows * 2) for tx in range(16))
    open(os.path.join(B, 'icons_chr.bin'), 'wb').write(chrb)
    open(os.path.join(B, 'icons_pal.bin'), 'wb').write(b''.join(bytes([rgb15(c) & 0xFF, rgb15(c) >> 8]) for c in pal))
    prev = np.array(pal)[sheet].astype(np.uint8); Image.fromarray(prev).resize((512, rows * 64), Image.NEAREST).save(os.path.join(PREV, 'icons.png'))
    return len(items)


if __name__ == '__main__':
    os.makedirs(PREV, exist_ok=True)
    nu = upgrade_screens(); npv = private_screens(); npd = production_screens(); ns = storage_screen(); nl = lab_screen(); ni = icons()
    print('tiles', nu, npv, npd, ns, nl, 'icons', ni)
    files = []
    for nm in ('upg', 'prv', 'pdn'):
        for k in range(6): files += ['%s%d_chr.bin' % (nm, k), '%s%d_map.bin' % (nm, k), '%s%d_pal.bin' % (nm, k)]
    for nm in ('sto0', 'lab0'): files += ['%s_chr.bin' % nm, '%s_map.bin' % nm, '%s_pal.bin' % nm]
    files += ['icons_chr.bin', 'icons_pal.bin']
    open(os.path.join(B, 'room_files.txt'), 'w').write('\n'.join(files))
    print('upgrade tiles', nu, 'private tiles', npv, 'icons', ni)
