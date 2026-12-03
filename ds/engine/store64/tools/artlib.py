"""artlib.py - tiny procedural-art toolkit for Convenience Store 64 (numpy only).
Every texture in the game is painted by code from this file + gen_store_art.py; nothing is hand-drawn bitmap data.
Joy: images are float arrays (h,w,3) in 0..1; paint with the helpers, then to_rgb5() packs 5551 for the ROM."""
import numpy as np
from PIL import Image, ImageDraw, ImageFont

def rng(seed): return np.random.RandomState(seed & 0x7fffffff)

def tnoise(h, w, cells, seed=1, octaves=1, gain=0.5):
    """tileable value noise, `cells` lattice cells across the width (periodic), 0..1"""
    r = rng(seed); out = np.zeros((h, w), np.float32); amp = 1.0; tot = 0.0
    for o in range(octaves):
        c = cells * (2 ** o); ch = max(1, int(round(c * h / w)))
        g = r.rand(ch, c).astype(np.float32)
        ys = np.arange(h) * ch / h; xs = np.arange(w) * c / w
        y0 = np.floor(ys).astype(int); x0 = np.floor(xs).astype(int); fy = ys - y0; fx = xs - x0
        fy = fy * fy * (3 - 2 * fy); fx = fx * fx * (3 - 2 * fx)
        y1 = (y0 + 1) % ch; x1 = (x0 + 1) % c; y0 %= ch; x0 %= c
        a = g[y0][:, x0]; b = g[y0][:, x1]; cc = g[y1][:, x0]; d = g[y1][:, x1]
        n = a * (1 - fx)[None] * (1 - fy)[:, None] + b * fx[None] * (1 - fy)[:, None] + cc * (1 - fx)[None] * fy[:, None] + d * fx[None] * fy[:, None]
        out += n * amp; tot += amp; amp *= gain
    return out / tot

def noise_rgb(h, w, cells, seed, octaves=3):
    return tnoise(h, w, cells, seed, octaves)

def solid(h, w, rgb): a = np.empty((h, w, 3), np.float32); a[:] = np.array(rgb, np.float32) / 255.0; return a
def shade(img, k): return np.clip(img * k, 0, 1)
def mix(a, b, t):
    t = np.asarray(t, np.float32)
    if t.ndim == 2: t = t[..., None]
    return a * (1 - t) + b * t

def rect(img, x0, y0, x1, y1, rgb, a=1.0):
    h, w = img.shape[:2]; x0 = max(0, int(x0)); y0 = max(0, int(y0)); x1 = min(w, int(x1)); y1 = min(h, int(y1))
    if x1 <= x0 or y1 <= y0: return
    c = np.array(rgb, np.float32) / 255.0 if np.max(rgb) > 1.0 or isinstance(rgb[0], (int, np.integer)) else np.array(rgb, np.float32)
    img[y0:y1, x0:x1] = img[y0:y1, x0:x1] * (1 - a) + c * a

def vgrad(img, x0, y0, x1, y1, top, bot):
    h, w = img.shape[:2]; x0 = max(0, int(x0)); y0 = max(0, int(y0)); x1 = min(w, int(x1)); y1 = min(h, int(y1))
    if x1 <= x0 or y1 <= y0: return
    t = np.linspace(0, 1, y1 - y0, dtype=np.float32)[:, None, None]
    top = np.array(top, np.float32) / 255; bot = np.array(bot, np.float32) / 255
    img[y0:y1, x0:x1] = top * (1 - t) + bot * t

def disc(img, cx, cy, r, rgb, a=1.0, soft=1.0):
    h, w = img.shape[:2]; ys, xs = np.mgrid[0:h, 0:w].astype(np.float32)
    d = np.sqrt((xs - cx) ** 2 + (ys - cy) ** 2); m = np.clip((r - d) / soft, 0, 1) * a
    c = np.array(rgb, np.float32) / 255; img[:] = img * (1 - m[..., None]) + c * m[..., None]

def to_rgb5(img):
    a = np.clip(img * 31 + 0.5, 0, 31).astype(np.uint16); return a

def pack5551(img):
    a = to_rgb5(img); return ((a[..., 0] << 11) | (a[..., 1] << 6) | (a[..., 2] << 1) | 1).astype(np.uint16)   # N64 RGBA5551

def down2(img):
    h, w = img.shape[:2]; return img.reshape(h // 2, 2, w // 2, 2, -1).mean(axis=(1, 3))

def font(size, bold=True):
    for p in ["/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf" if bold else "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
              "/usr/share/fonts/truetype/liberation/LiberationSans-Bold.ttf"]:
        try: return ImageFont.truetype(p, size)
        except Exception: pass
    return ImageFont.load_default()

def text_mask(w, h, s, size, bold=True, tracking=0):
    im = Image.new("L", (w, h), 0); d = ImageDraw.Draw(im); f = font(size, bold)
    tw = d.textlength(s, font=f) + tracking * (len(s) - 1)
    x = (w - tw) / 2
    for ch in s:
        d.text((x, h / 2), ch, font=f, fill=255, anchor="lm"); x += d.textlength(ch, font=f) + tracking
    return np.asarray(im, np.float32) / 255.0

def paste_mask(img, mask, rgb, a=1.0, ox=0, oy=0):
    h, w = img.shape[:2]; mh, mw = mask.shape
    x0 = max(0, ox); y0 = max(0, oy); x1 = min(w, ox + mw); y1 = min(h, oy + mh)
    if x1 <= x0 or y1 <= y0: return
    m = mask[y0 - oy:y1 - oy, x0 - ox:x1 - ox, None] * a
    c = np.array(rgb, np.float32) / 255; img[y0:y1, x0:x1] = img[y0:y1, x0:x1] * (1 - m) + c * m
