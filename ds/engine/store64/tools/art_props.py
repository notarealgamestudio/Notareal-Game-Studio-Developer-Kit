"""art_props.py - pre-rendered street props (trees, bush, street lamp, bench, market stall) baked to 5551 colour sprites, plus small tile textures
for the axis-aligned boxes drawn as real geometry (concrete barrier, dumpster, fence)."""
import numpy as np
from sdfr import *
from artlib import *

def ramp(t, stops):
    t = np.clip(t, 0, 1) * (len(stops) - 1); i = np.minimum(t.astype(int), len(stops) - 2); f = (t - i)[..., None]; a = np.array(stops, np.float32)
    return a[i] * (1 - f) + a[i + 1] * f

def to5551(rgb, alpha):
    a = np.clip(rgb / 255.0 * 31 + 0.5, 0, 31).astype(np.uint16); v = (a[..., 0] << 11) | (a[..., 1] << 6) | (a[..., 2] << 1) | 1
    v = np.where(alpha, v, 0).astype(np.uint16); v[(v == 0) & alpha] = 0x8001; return v

def colourise(im, pal, noise=None, jit=0.0):
    reg = im >> 4; sh = (im & 15).astype(np.float32) / 15.0; rgb = np.zeros(im.shape + (3,), np.float32)
    for r, c in pal.items():
        m = reg == r
        if callable(c): rgb[m] = c(sh[m], np.nonzero(m))
        else: f = (0.28 + 0.95 * sh[m])[:, None]; rgb[m] = np.array(c, np.float32) * f
    return rgb, reg > 0

def blobs(s, region, centres, rad, seed, n=20, smooth=0.25):
    r = rng(seed)
    for i in range(n):
        a = r.rand() * 6.283; rr = rad[0] * np.sqrt(r.rand()); y = centres[1] + (r.rand() - 0.3) * rad[1]
        c = [centres[0] + rr * np.cos(a), y, centres[2] + rr * np.sin(a)]; s.add('sph', region, c=c, r=0.55 + 0.35 * r.rand(), smooth=smooth)

def tree(kind, seed):
    s = Scene(); r = rng(seed)
    if kind == 'fir':
        s.add('cap', 1, a=[0, 0, 0], b=[0, 4.2, 0], r=0.2)
        for i in range(7):
            y = 0.9 + i * 0.62; w = 1.55 - i * 0.2; s.add('sph', 2, c=[0, y, 0], r=[w, 0.42, w], smooth=0.2)
        s.add('sph', 2, c=[0, 5.35, 0], r=[0.25, 0.7, 0.25])
    else:
        s.add('cap', 1, a=[0, 0, 0], b=[0.05, 2.4, 0], r=0.24); s.add('cap', 1, a=[0.05, 2.0, 0], b=[-0.8, 3.1, 0.1], r=0.1); s.add('cap', 1, a=[0.05, 2.1, 0], b=[0.9, 3.2, -0.1], r=0.1)
        blobs(s, 2, (0, 3.5, 0), (1.5, 2.2), seed, 26)
    return s
def tree_sprite(kind, seed):
    ppm = 22.0; W, H = 112, 140; sc = tree(kind, seed)
    im = render(sc, 0.0, W=W, H=H, ppm=ppm, cy=2.9, ss=2, rim=0.12)
    n = tnoise(H, W, 18, seed, 3); n2 = tnoise(H, W, 44, seed + 5, 1)
    stops = {'fir': [(6, 22, 12), (14, 52, 26), (30, 92, 46), (70, 140, 70)], 'oak': [(14, 36, 12), (36, 84, 24), (72, 132, 36), (130, 178, 66)], 'maple': [(70, 24, 8), (160, 60, 16), (214, 120, 28), (244, 190, 60)]}[kind]
    def fol(sh, idx): t = np.clip(sh * 0.85 + (n[idx] - 0.5) * 0.9 + (n2[idx] - 0.5) * 0.25, 0, 1); return ramp(t, stops)
    def trunk(sh, idx): f = (0.35 + 0.9 * sh)[:, None]; return np.array([92, 66, 42], np.float32) * f * (0.8 + 0.4 * n2[idx])[:, None]
    rgb, a = colourise(im, {1: trunk, 2: fol}); return to5551(rgb, a), (W, H, 2.9 * np.cos(np.radians(15)) * ppm + H / 2 - 0.0)

def bush_sprite(seed):
    s = Scene(); blobs(s, 2, (0, 0.45, 0), (0.55, 0.3), seed, 8, 0.2); W, H = 72, 44; ppm = 26.0
    im = render(s, 0, W=W, H=H, ppm=ppm, cy=0.5); n = tnoise(H, W, 10, seed, 3)
    def fol(sh, idx): return ramp(np.clip(sh * 0.9 + (n[idx] - 0.5) * 0.8, 0, 1), [(12, 34, 12), (34, 84, 26), (70, 130, 40), (120, 170, 60)])
    rgb, a = colourise(im, {2: fol}); return to5551(rgb, a), (W, H, 0.5 * np.cos(np.radians(15)) * ppm + H / 2)

def lamp_sprite():
    s = Scene(); s.add('cap', 4, a=[0, 0, 0], b=[0, 5.3, 0], r=0.1); s.add('cap', 4, a=[0, 5.3, 0], b=[0.55, 5.62, 0], r=0.07); s.add('box', 4, c=[0.62, 5.62, 0], h=[0.28, 0.07, 0.14], r=0.04); s.add('box', 5, c=[0.62, 5.53, 0], h=[0.22, 0.02, 0.1], r=0.01)
    s.add('cyx', 4, c=[0, 0.12, 0], hw=0.22, r=0.22, round=0.04)
    W, H = 40, 132; ppm = 20.0; im = render(s, 0, W=W, H=H, ppm=ppm, cy=2.9)
    rgb, a = colourise(im, {4: (92, 96, 104), 5: lambda sh, i: np.tile(np.array([255, 245, 200], np.float32), (len(sh), 1))})
    # bulb end position (for the night glow): metres (0.62, 5.5)
    return to5551(rgb, a), (W, H, 2.9 * np.cos(np.radians(15)) * ppm + H / 2)

def bench_sprite():
    s = Scene()
    for z in (-0.12, 0.0, 0.12): s.add('box', 1, c=[0, 0.46, z], h=[1.15, 0.03, 0.05], r=0.01)
    for y in (0.62, 0.8): s.add('box', 1, c=[0, y, -0.28], h=[1.15, 0.05, 0.02], r=0.01)
    for x in (-0.95, 0.95): s.add('box', 4, c=[x, 0.23, 0], h=[0.04, 0.23, 0.3], r=0.01); s.add('box', 4, c=[x, 0.65, -0.27], h=[0.04, 0.4, 0.03], r=0.01)
    W, H = 80, 44; ppm = 32.0; im = render(s, 0, W=W, H=H, ppm=ppm, cy=0.45); rgb, a = colourise(im, {1: (150, 96, 54), 4: (50, 54, 60)}); return to5551(rgb, a), (W, H, 0.45 * np.cos(np.radians(15)) * ppm + H / 2)

def stand_sprite():
    s = Scene()
    s.add('box', 1, c=[0, 0.5, 0], h=[1.9, 0.5, 0.9], r=0.05); s.add('box', 4, c=[0, 1.02, 0], h=[1.95, 0.04, 0.95], r=0.02)
    for x in (-1.85, 1.85): s.add('cap', 4, a=[x, 0, 0.8], b=[x, 2.6, 0.8], r=0.05); s.add('cap', 4, a=[x, 0, -0.8], b=[x, 2.4, -0.8], r=0.05)
    for i in range(8): x = -1.9 + i * 0.5429 + 0.27; s.add('box', 8 if i % 2 else 9, c=[x, 2.55 - 0.12 * (0 if True else 0), 0], h=[0.27, 0.05, 1.25], r=0.02)
    for i in range(4): s.add('sph', [10, 11, 12, 13][i], c=[-1.4 + i * 0.95, 1.18, 0.1], r=[0.38, 0.17, 0.3], smooth=0.0)
    W, H = 128, 88; ppm = 22.0; im = render(s, 0, W=W, H=H, ppm=ppm, cy=1.4)
    rgb, a = colourise(im, {1: (130, 84, 44), 4: (58, 60, 66), 8: (245, 245, 240), 9: (210, 44, 40), 10: (220, 60, 40), 11: (240, 190, 30), 12: (90, 170, 50), 13: (210, 90, 160)}); return to5551(rgb, a), (W, H, 1.4 * np.cos(np.radians(15)) * ppm + H / 2)

def tex_barrier():
    T = 128; img = solid(T, T, (190, 188, 180)) * (0.86 + 0.2 * tnoise(T, T, 10, 3, 3)[..., None]); r = rng(5)
    for k in range(-T, T, 32):
        for y in range(40, 86): x = k + (y - 40); img[y, max(0, x):max(0, min(T, x + 14))] = np.array([0.96, 0.52, 0.1])
    img[:6] *= 0.7; img[-10:] *= 0.55; img *= (1 - 0.35 * np.clip((tnoise(T, T, 30, 9, 2) - 0.6) * 3, 0, 1))[..., None]
    return down2(np.clip(img, 0, 1))
def tex_dumpster():
    T = 128; img = solid(T, T, (48, 98, 62)) * (0.85 + 0.25 * tnoise(T, T, 8, 4, 3)[..., None])
    for x in range(0, T, 21): img[:, x:x + 2] *= 0.55; img[:, x + 2:x + 3] *= 1.2
    img[:10] = np.array([0.15, 0.17, 0.2]); img[-14:-6] = np.array([0.1, 0.1, 0.12]); img *= (1 - 0.4 * np.clip((tnoise(T, T, 20, 7, 2) - 0.58) * 3, 0, 1))[..., None]
    rect(img, 30, 50, 98, 70, (240, 240, 235), 0.9); rect(img, 36, 56, 92, 59, (50, 50, 55), 0.8)
    return down2(np.clip(img, 0, 1))
def tex_fence():
    """chain link: returns (rgb, alpha) 64x64"""
    T = 128; ys, xs = np.mgrid[0:T, 0:T]; a = (((xs + ys) % 12 < 2) | ((xs - ys) % 12 < 2)).astype(np.float32)
    rgb = np.zeros((T, T, 3), np.float32) + np.array([0.62, 0.64, 0.68]); a[:6] = 1; rgb[:6] = np.array([0.4, 0.42, 0.45]); a[:, :4] = 1; a[:, -4:] = 1
    rgb[:, :4] = np.array([0.4, 0.42, 0.45]); rgb[:, -4:] = np.array([0.4, 0.42, 0.45]); return down2(rgb), (down2(a[..., None])[..., 0] > 0.3)
if __name__ == '__main__':
    from PIL import Image
    items = [tree_sprite('fir', 1), tree_sprite('oak', 2), tree_sprite('maple', 3), bush_sprite(4), lamp_sprite(), bench_sprite(), stand_sprite()]
    W = sum(i[0].shape[1] for i in items) + 10 * len(items); H = max(i[0].shape[0] for i in items); sheet = np.zeros((H, W, 3), np.uint8) + np.array([110, 150, 190], np.uint8); x = 0
    for px, meta in items:
        a = px != 0; r = ((px & 31) * 255 // 31); g = (((px >> 5) & 31) * 255 // 31); b = (((px >> 10) & 31) * 255 // 31); h, w = px.shape
        sheet[:h, x:x + w][a] = np.stack([r, g, b], -1)[a]; x += w + 10
    Image.fromarray(sheet).resize((W * 2, H * 2), Image.NEAREST).save('/tmp/props.png')
