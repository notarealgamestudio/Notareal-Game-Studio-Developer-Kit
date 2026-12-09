"""Shared helpers for programmatic SNES graphics generation."""
import numpy as np, os, math
from PIL import Image

def rgb15(c):
    r, g, b = c
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)

def hexc(h):
    h = h.lstrip('#'); return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16))

def pal_bytes(cols, n=16):
    out = bytearray()
    cols = list(cols) + [(0, 0, 0)] * (n - len(cols))
    for c in cols[:n]:
        v = rgb15(c); out += bytes([v & 0xFF, v >> 8])
    return bytes(out)

def tile_bytes(px, bpp):
    """px: 8x8 array of palette indices."""
    out = bytearray()
    if bpp == 8:
        return bytes(int(v) for v in np.asarray(px).flatten())
    planes = [bytearray(8) for _ in range(bpp)]
    for y in range(8):
        for x in range(8):
            v = int(px[y][x])
            for p in range(bpp):
                if v & (1 << p): planes[p][y] |= 0x80 >> x
    for pair in range(0, bpp, 2):
        for y in range(8):
            out.append(planes[pair][y]); out.append(planes[pair + 1][y])
    return bytes(out)

class Canvas:
    """Indexed-color canvas with pixel-art helpers (index 0 = transparent)."""
    def __init__(self, w, h, fill=0):
        self.w, self.h = w, h
        self.a = np.full((h, w), fill, dtype=np.int32)
    def px(self, x, y, c):
        x, y = int(round(x)), int(round(y))
        if 0 <= x < self.w and 0 <= y < self.h: self.a[y, x] = c
    def rect(self, x0, y0, x1, y1, c):
        x0, x1 = sorted((int(x0), int(x1))); y0, y1 = sorted((int(y0), int(y1)))
        x0 = max(0, x0); y0 = max(0, y0); x1 = min(self.w - 1, x1); y1 = min(self.h - 1, y1)
        if x0 <= x1 and y0 <= y1: self.a[y0:y1 + 1, x0:x1 + 1] = c
    def line(self, x0, y0, x1, y1, c, w=1):
        n = int(max(abs(x1 - x0), abs(y1 - y0)) * 2) + 1
        for i in range(n + 1):
            t = i / n; x = x0 + (x1 - x0) * t; y = y0 + (y1 - y0) * t
            if w == 1: self.px(x, y, c)
            else:
                for dx in range(w):
                    for dy in range(w): self.px(x + dx - w // 2, y + dy - w // 2, c)
    def ellipse(self, cx, cy, rx, ry, c):
        for y in range(self.h):
            for x in range(self.w):
                if ((x + 0.5 - cx) / max(rx, 0.01)) ** 2 + ((y + 0.5 - cy) / max(ry, 0.01)) ** 2 <= 1: self.a[y, x] = c
    def poly(self, pts, c):
        from PIL import ImageDraw
        im = Image.new('L', (self.w, self.h), 0)
        ImageDraw.Draw(im).polygon([(float(x), float(y)) for x, y in pts], fill=255)
        m = np.array(im) > 0
        self.a[m] = c
    def outline(self, c, only_empty=True):
        a = self.a; m = a != 0
        o = np.zeros_like(m)
        o[1:, :] |= m[:-1, :]; o[:-1, :] |= m[1:, :]; o[:, 1:] |= m[:, :-1]; o[:, :-1] |= m[:, 1:]
        self.a[o & ~m] = c
    def shade(self, base, dark, light=None, axis='x'):
        """darken right/bottom edge pixels of regions with color base"""
        a = self.a
        m = a == base
        if axis == 'x':
            edge = m & np.roll(~m, -1, axis=1)
        else:
            edge = m & np.roll(~m, -1, axis=0)
        a[edge] = dark
        if light is not None:
            e2 = m & np.roll(~m, 1, axis=0)
            a[e2 & (a == base)] = light
    def blit(self, other, x, y):
        for yy in range(other.h):
            for xx in range(other.w):
                v = other.a[yy, xx]
                if v and 0 <= x + xx < self.w and 0 <= y + yy < self.h: self.a[y + yy, x + xx] = v
    def flipx(self):
        c = Canvas(self.w, self.h); c.a = self.a[:, ::-1].copy(); return c
    def tiles(self, bpp=4):
        """returns list of tile bytes row-major in 8x8 units"""
        out = []
        for ty in range(self.h // 8):
            for tx in range(self.w // 8):
                out.append(tile_bytes(self.a[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8], bpp))
        return out
    def to_image(self, pal, scale=1):
        cols = np.array([(255, 0, 255)] + [tuple(c) for c in pal[1:]] + [(0, 0, 0)] * 16)[:max(len(pal), 16)]
        img = cols[self.a.clip(0, len(cols) - 1)].astype(np.uint8)
        im = Image.fromarray(img, 'RGB')
        if scale > 1: im = im.resize((self.w * scale, self.h * scale), Image.NEAREST)
        return im

def dedupe_tiles(arr, bpp, tiles=None, index=None, allow_flip=True, base=0):
    """arr: HxW index array (multiple of 8). Returns (tiles list, map of (tile, hflip, vflip))."""
    if tiles is None: tiles = []
    if index is None: index = {}
    h, w = arr.shape
    mp = []
    for ty in range(h // 8):
        row = []
        for tx in range(w // 8):
            t = arr[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]
            key = t.tobytes()
            if key in index:
                row.append(index[key]); continue
            found = None
            if allow_flip:
                for hf, vf in ((1, 0), (0, 1), (1, 1)):
                    tt = t
                    if hf: tt = tt[:, ::-1]
                    if vf: tt = tt[::-1, :]
                    k2 = np.ascontiguousarray(tt).tobytes()
                    if k2 in index:
                        i, h0, v0 = index[k2]
                        found = (i, h0 ^ hf, v0 ^ vf); break
            if found:
                row.append(found); continue
            idx = (base + len(tiles), 0, 0)
            tiles.append(tile_bytes(t, bpp))
            index[key] = idx
            row.append(idx)
        mp.append(row)
    return tiles, index, mp

def shade_ramp(c0, c1, n):
    return [tuple(int(c0[i] + (c1[i] - c0[i]) * k / (n - 1)) for i in range(3)) for k in range(n)]
