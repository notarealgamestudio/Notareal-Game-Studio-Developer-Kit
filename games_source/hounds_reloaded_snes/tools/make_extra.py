#!/usr/bin/env python3
"""Extra content: the General Store front (base station screen) and the pre-rendered 3D helicopter
extraction cutscene played after every successful mission."""
import os, sys, math, struct
import numpy as np
from PIL import Image, ImageDraw, ImageFont, ImageFilter
sys.path.insert(0, os.path.dirname(__file__))
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, 'build'); PREV = os.path.join(B, 'preview')
from img2snes import convert

# ------------------------------------------------------------------ General Store front (drawn, 256x224)
def font(sz, bold=True):
    for f in ['/usr/share/fonts/truetype/google-fonts/Poppins-Bold.ttf', '/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf']:
        if os.path.exists(f): return ImageFont.truetype(f, sz)
    return ImageFont.load_default()
def store_front():
    W, H = 512, 448                       # drawn at 2x, downsampled
    im = Image.new('RGB', (W, H), (120, 150, 170)); d = ImageDraw.Draw(im)
    rng = np.random.default_rng(5)
    # sky + trees + distant building at the left
    for y in range(0, 200): d.line([(0, y), (W, y)], fill=(150 - y // 6, 175 - y // 6, 190 - y // 8))
    for k in range(40):
        x, y, r = rng.integers(0, 110), rng.integers(10, 190), rng.integers(14, 30)
        d.ellipse([x - r, y - r, x + r, y + r], fill=(60 + rng.integers(0, 30), 80 + rng.integers(0, 30), 60))
    d.rectangle([0, 170, 96, 340], fill=(110, 112, 108)); d.rectangle([0, 160, 104, 176], fill=(150, 152, 148))
    # concrete pillars (tapered) left and right
    def pillar(x0, x1, xt0, xt1):
        d.polygon([(xt0, 0), (xt1, 0), (x1, 380), (x0, 380)], fill=(140, 142, 138))
        for k in range(160):
            x = rng.integers(min(x0, xt0), max(x1, xt1)); y = rng.integers(0, 380)
            d.point((x, y), fill=(110, 112, 108) if k % 2 else (165, 166, 160))
        for y in range(40, 380, 90): d.ellipse([x0 + 20, y, x0 + 26, y + 6], fill=(70, 70, 70)); d.ellipse([x1 - 26, y, x1 - 20, y + 6], fill=(70, 70, 70))
    pillar(96, 176, 130, 190); pillar(400, 478, 380, 440)
    d.rectangle([478, 40, W, 380], fill=(90, 110, 130))
    for x in range(486, W, 10): d.line([(x, 48), (x, 370)], fill=(130, 150, 170))
    # sign board
    d.rectangle([176, 16, 400, 96], fill=(214, 204, 150)); d.rectangle([176, 70, 400, 96], fill=(40, 110, 100))
    for k in range(300):
        x, y = rng.integers(176, 400), rng.integers(16, 96); d.point((x, y), fill=(150, 140, 100))
    rif = [(188, 40), (230, 36), (236, 30), (250, 30), (252, 36), (330, 36), (330, 42), (300, 44), (296, 52), (272, 50), (262, 62), (250, 62), (252, 50), (210, 50), (198, 60), (188, 58)]
    d.polygon(rif, fill=(70, 62, 40))
    f1 = font(30); f2 = font(15)
    d.text((288, 52), 'GENERAL STORE', font=f1, fill=(250, 250, 245), anchor='mm', stroke_width=1, stroke_fill=(60, 60, 50))
    d.text((288, 84), 'WEAPON & ARMOR', font=f2, fill=(240, 240, 230), anchor='mm')
    # interior corridor in perspective
    d.polygon([(176, 100), (400, 100), (360, 150), (216, 150)], fill=(214, 220, 214))          # ceiling
    for x in range(200, 380, 40): d.line([(x, 104), (x + (288 - x) * 0.4, 148)], fill=(240, 244, 240), width=4)
    d.polygon([(176, 100), (216, 150), (216, 290), (176, 330)], fill=(196, 202, 192))          # left wall
    d.polygon([(400, 100), (360, 150), (360, 290), (400, 330)], fill=(186, 192, 184))          # right wall
    for y in range(130, 330, 14): d.line([(178, y), (214, y - (y - 120) * 0.12)], fill=(170, 176, 168))
    d.rectangle([216, 150, 360, 290], fill=(206, 220, 222))                                    # back wall
    d.polygon([(176, 330), (216, 290), (360, 290), (400, 330)], fill=(110, 118, 120))          # floor
    d.rounded_rectangle([262, 186, 314, 286], 12, fill=(70, 82, 92), outline=(210, 170, 40), width=4)
    for y in range(204, 280, 20): d.rounded_rectangle([270, y, 306, y + 12], 5, fill=(90, 104, 116))
    d.rectangle([266, 160, 310, 176], fill=(20, 30, 60)); d.text((288, 168), 'OPEN', font=font(12), fill=(110, 180, 255), anchor='mm')
    d.rectangle([196, 116, 236, 130], fill=(220, 222, 220)); d.rectangle([212, 130, 216, 150], fill=(160, 160, 160))   # camera
    d.rectangle([340, 170, 360, 290], fill=(90, 150, 150))                                      # side door
    # cobblestone pavement
    d.rectangle([0, 340, W, H], fill=(150, 150, 140))
    for row in range(8):
        y = 344 + row * 14; off = (row % 2) * 14
        for x in range(-14 + off, W, 28):
            c = 150 + rng.integers(-25, 25); d.rounded_rectangle([x + 1, y + 1, x + 25, y + 12], 4, fill=(c, c, c - 10))
    d.rectangle([150, 330, 420, 344], fill=(176, 178, 172))
    im = im.resize((256, 224), Image.LANCZOS)
    # darken the lower band where the shop menu text sits
    a = np.array(im).astype(float); a[150:, :] *= 0.42; a[150:152, :] = (200, 170, 40)
    return Image.fromarray(a.astype(np.uint8))
sf = store_front(); sf.save(os.path.join(B, 'store_src.png'))
convert(os.path.join(B, 'store_src.png'), os.path.join(B, 'store'), 'contain', os.path.join(PREV, 'store_snes.png'))
open(os.path.join(B, 'store_files.txt'), 'w').write('\n'.join(['store_chr.bin', 'store_map.bin', 'store_pal.bin']))

# ------------------------------------------------------------------ helicopter extraction (pre-rendered 3D)
CSRC = open(os.path.join(os.path.dirname(__file__), 'make_cutscene.py')).read()
exec(CSRC[:CSRC.index('A, T, S_, P = 0, 3, 1, 2')])     # renderer, figures, encoder setup
exec(CSRC[CSRC.index('def to15(a)'):CSRC.index("asm = ['; generated by make_cutscene.py'")])   # encode()
_box_style = box_style
def box_style(kind):
    if kind == 'heli': return ((70, 86, 52), 'heli')
    if kind == 'glass': return ((60, 90, 120), 'plain')
    if kind == 'dark': return ((36, 38, 36), 'plain')
    return _box_style(kind)
_box_albedo = box_albedo
def box_albedo(kind, p, n):
    col, pat = box_style(kind)
    if pat == 'heli':
        c = np.tile(np.array(col, float), (len(p), 1))
        u = np.where(np.abs(n[:, 0]) > 0.5, p[:, 2], p[:, 0])
        c *= (0.85 + 0.15 * ((u.astype(int) // 7) % 2))[:, None]
        c[np.abs(n[:, 1]) > 0.5] *= 1.15
        return c
    if pat == 'plain': return np.tile(np.array(col, float), (len(p), 1))
    return _box_albedo(kind, p, n)
def heli(x, y, z, S=2.2):
    """axis-aligned helicopter (nose towards -z): fuselage, cockpit glass, tail boom + fin, skids, open side door"""
    # broadside to the camera: length along x (nose -x), door on the +z side
    b = lambda z0, y0, x0, z1, y1, x1, k: ((x + min(x0, x1) * S, y + y0 * S, z + min(-z0, -z1) * S), (x + max(x0, x1) * S, y + y1 * S, z + max(-z0, -z1) * S), k)
    return [b(-14, 6, -30, 14, 30, 28, 'heli'), b(-12, 14, -40, 12, 28, -30, 'glass'), b(-10, 8, -38, 10, 14, -30, 'heli'),
            b(-4, 18, 28, 4, 26, 90, 'heli'), b(-2, 18, 84, 2, 44, 96, 'heli'), b(-12, 30, -6, 12, 34, 10, 'dark'),
            b(-16, 0, -24, -13, 2, 22, 'dark'), b(13, 0, -24, 16, 2, 22, 'dark'), b(-15, 2, -10, -14, 6, -8, 'dark'), b(14, 2, -10, 15, 6, -8, 'dark'),
            b(-14.6, 10, -16, -14, 26, 12, 'dark')]
def rotor_img(r, blur=True):
    im = Image.new('RGBA', (256, 48), (0, 0, 0, 0)); d = ImageDraw.Draw(im)
    d.ellipse([2, 14, 254, 34], fill=(30, 32, 30, 140))
    d.line([(10, 24), (246, 24)], fill=(20, 22, 20, 230), width=3)
    d.ellipse([110, 18, 146, 30], fill=(40, 40, 40, 255))
    return im.filter(ImageFilter.GaussianBlur(1.5))
def dust(sc, x, z, r, k):
    a = np.zeros((96, 192, 4), np.uint8); yy, xx = np.mgrid[0:96, 0:192]; rr = np.random.default_rng(k)
    for j in range(40):
        cx, cy, rad = rr.integers(10, 182), rr.integers(40, 92), rr.integers(8, 22)
        m = (xx - cx) ** 2 + (yy - cy) ** 2 < rad ** 2; a[m] = (170, 150, 120, 90)
    sc.bill(Image.fromarray(a).filter(ImageFilter.GaussianBlur(2)), (x, 0, z), r)
def bx(x0, z0, x1, z1, h, kind): return ((x0, 0, z0), (x1, h, z1), kind)
HX, HZ = 300, 300
YARD = [bx(90, 150, 146, 240, 52, 'container'), bx(90, 260, 146, 350, 52, 'container'), bx(430, 120, 486, 210, 52, 'container'),
        bx(150, 420, 172, 442, 22, 'crate'), bx(176, 426, 194, 444, 16, 'crate'), bx(420, 380, 442, 402, 22, 'crate'), bx(400, 470, 456, 560, 52, 'container')]
frames = []
lift = [0, 0, 0, 0, 0, 0, 0, 8, 24, 50, 90, 150]
for i in range(12):
    hy = lift[i]
    sc = Scene('checkpoint', 0, sun=(-0.5, 0.45, -0.6), amb=0.5, sunc=(1.0, 0.82, 0.6), boxes=YARD + heli(HX, hy, HZ))
    sc.haze = np.array((200, 160, 120), float); sc.sky = ((70, 60, 90), (230, 170, 110))      # dusk
    sc.bill(rotor_img(60), (HX, hy + 34 * 2.2, HZ), 34)
    if hy < 40 and i >= 3: dust(sc, HX, HZ + 40, 40 + i * 6, i)
    if i < 7:   # the squad runs to the open door (back views), one by one climbing in
        for k in range(4):
            prog = min(1.0, max(0.0, (i - k * 0.6) / 4.5))
            if i >= 4 + k * 0.6 and prog >= 1: continue
            x = 236 + k * 16 + (HX - 6 - (236 + k * 16)) * prog; z = 440 - (440 - HZ - 36) * prog
            sc.bill(back[[0, 3, 1, 2][k]], (x, 0 if prog < 0.95 else 10, z), 50)
        cam = (214, 34, 600 - i * 6); yaw = math.pi - 0.30; pitch = 0.02
    elif i < 10:
        cam = (200, 14, 520); yaw = math.pi - 0.42; pitch = 0.12 + (i - 7) * 0.09
    else:
        cam = (200, 14, 520); yaw = math.pi - 0.40 + (i - 10) * 0.05; pitch = 0.40
    if i >= 10: sc.light((HX, hy + 10, HZ), (255, 240, 200), 0.6, 80)
    frames.append(finish(render(sc, cam, yaw, pitch, 1.05, shake=(1 if i % 2 else 0, 0) if hy < 40 else (0, 0)), 0.4))
HOLD = [5, 5, 5, 5, 5, 5, 6, 6, 6, 6, 8, 120]
SFX = [255] * 12
asm = ['; generated by make_extra.py', 'HELI_FRAMES = 12', 'heli_tab:']
files = []; recs = []
for i, f in enumerate(frames):
    chrb, mapb, pal, rec = encode(f)
    for k, d_ in (('chr', chrb), ('map', mapb), ('pal', pal)):
        fn = 'hc%02d_%s.bin' % (i, k); open(os.path.join(B, fn), 'wb').write(d_); files.append(fn)
    asm.append('  .dl hc%02d_chr\n  .db 0\n  .dw %d\n  .dl hc%02d_map\n  .db 0\n  .dl hc%02d_pal\n  .db 0\n  .db %d, %d' % (i, len(chrb), i, i, HOLD[i], SFX[i]))
    recs.append(rec)
open(os.path.join(B, 'heli.s'), 'w').write('\n'.join(asm) + '\n')
open(os.path.join(B, 'heli_files.txt'), 'w').write('\n'.join(files))
sheet = np.zeros((H * 3, W * 4, 3))
for i, r in enumerate(recs): sheet[(i // 4) * H:(i // 4 + 1) * H, (i % 4) * W:(i % 4 + 1) * W] = r
Image.fromarray(sheet.astype(np.uint8)).save(os.path.join(PREV, 'heli.png'))
print('store + heli done')

# ------------------------------------------------------------------ "MISSION SUCCESS" banner (sprites over the extraction cutscene)
from gfxlib import tile_bytes, rgb15
TW, TH = 224, 32
big = Image.new('RGBA', (TW * 4, TH * 4), (0, 0, 0, 0)); dd = ImageDraw.Draw(big)
fb = font(78)
dd.text((TW * 2, TH * 2 + 4), 'MISSION SUCCESS', font=fb, anchor='mm', fill=(255, 255, 255, 255), stroke_width=10, stroke_fill=(20, 12, 4, 255))
txt = big.resize((TW, TH), Image.LANCZOS)
a = np.array(txt).astype(float)
# gold gradient fill, dark outline
yy = np.arange(TH)[:, None] / TH
gold = np.stack([255 - yy * 40, 236 - yy * 110, 150 - yy * 130], -1) * np.ones((1, TW, 1))
lum = a[..., :3].mean(-1)
rgb = np.where((lum > 140)[..., None], gold, np.array([30, 16, 6]))
OPAL = [(0, 0, 0), (30, 16, 6), (80, 40, 10), (255, 250, 200), (255, 230, 140), (250, 200, 80), (235, 160, 40), (210, 120, 20), (170, 80, 10)]
pal = np.array(OPAL[1:], float)
idx = ((rgb[..., None, :] - pal[None, None]) ** 2).sum(-1).argmin(-1) + 1
idx[a[..., 3] < 100] = 0
# VRAM layout: 16x16 cells, 8 cells per 16-tile row pair (cell k at tile (k%8)*2 + (k//8)*32)
cells = [(cx, cy) for cy in range(TH // 16) for cx in range(TW // 16)]
vram = np.zeros((8 * 8, 16 * 8), int)          # 8 tile rows x 16 tiles
for k, (cx, cy) in enumerate(cells):
    tx, ty = (k % 8) * 2, (k // 8) * 2
    vram[ty * 8:ty * 8 + 16, tx * 8:tx * 8 + 16] = idx[cy * 16:cy * 16 + 16, cx * 16:cx * 16 + 16]
data = b''.join(tile_bytes(vram[r * 8:r * 8 + 8, c * 8:c * 8 + 8], 4) for r in range(8) for c in range(16))
open(os.path.join(B, 'banner_chr.bin'), 'wb').write(data)
open(os.path.join(B, 'banner_pal.bin'), 'wb').write(b''.join(struct.pack('<H', rgb15(c)) for c in (OPAL + [(0, 0, 0)] * 16)[:16]))
prevb = np.array([(0, 0, 0)] + OPAL[1:], np.uint8)[np.clip(idx, 0, 8)]
Image.fromarray(prevb).resize((TW * 2, TH * 2), Image.NEAREST).save(os.path.join(PREV, 'banner.png'))
print('banner cells', len(cells))
