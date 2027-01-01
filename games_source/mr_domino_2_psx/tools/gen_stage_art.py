#!/usr/bin/env python3
"""THE SEQUEL'S OWN ART for the seven Mr. Domino 2 stages.

Each of the seven sequel stages gets its own themed art instead of reusing (and slightly
recolouring) the original game's asset sets: a 16-colour palette bank, 4-bit texture pages
(512x256, two 256x256 pages each), a continuous floor slab under the whole course, low kerb
walls, themed scenery props, trick-switch gadgets and a bright pad. It also rewrites the
`assets`, `props`, `scenery` and trick `prop` fields of stages/stage*.json so the generated
headers (make_track.py, stage_data.py) match the files.

Needs Pillow (the export tool already does). Run with the same Python as export_assets.py:

    python3 tools/gen_stage_art.py            # all seven stages + stage JSON
    python3 tools/gen_stage_art.py --only 1   # one stage
    python3 tools/gen_stage_art.py --preview /tmp/dm2_preview   # top-down PNG maps

The files are written to build_assets_local/ (never committed: build_assets_local is ignored);
on a fresh disc export export_assets.py calls this at the end.
"""
import json, math, os, struct, sys
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import make_track

STAGES_DIR = os.path.join(ROOT, "stages")
OUT = os.path.join(ROOT, "build_assets_local")
STEP = make_track.STEP

# ---------------------------------------------------------------- tiny 5x7 block font (same glyphs as main.c)
GF = {
 'A': (14,17,17,31,17,17,17), 'B': (30,17,17,30,17,17,30), 'C': (14,17,16,16,16,17,14),
 'D': (30,17,17,17,17,17,30), 'E': (31,16,16,30,16,16,31), 'F': (31,16,16,30,16,16,16),
 'G': (14,17,16,23,17,17,15), 'H': (17,17,17,31,17,17,17), 'I': (31,4,4,4,4,4,31),
 'J': (7,2,2,2,2,18,12), 'K': (17,18,20,24,20,18,17), 'L': (16,16,16,16,16,16,31),
 'M': (17,27,21,21,17,17,17), 'N': (17,25,21,19,17,17,17), 'O': (14,17,17,17,17,17,14),
 'P': (30,17,17,30,16,16,16), 'Q': (14,17,17,17,21,18,13), 'R': (30,17,17,30,20,18,17),
 'S': (15,16,16,14,1,1,30), 'T': (31,4,4,4,4,4,4), 'U': (17,17,17,17,17,17,14),
 'V': (17,17,17,17,17,10,4), 'W': (17,17,17,21,21,27,17), 'X': (17,17,10,4,10,17,17),
 'Y': (17,17,10,4,4,4,4), 'Z': (31,1,2,4,8,16,31), '0': (14,19,21,21,25,17,14),
 '1': (4,12,4,4,4,4,14), '2': (14,17,1,2,4,8,31), '3': (30,1,1,14,1,1,30),
 '4': (2,6,10,18,31,2,2), '5': (31,16,30,1,1,17,14), '6': (14,16,16,30,17,17,14),
 '7': (31,1,2,4,8,8,8), '8': (14,17,17,14,17,17,14), '9': (14,17,17,15,1,1,14),
 '.': (0,0,0,0,0,12,12), ',': (4,4,8,0,0,0,0), '!': (4,4,4,4,4,0,4), '?': (14,17,1,2,4,0,4),
 '-': (0,0,0,31,0,0,0), ':': (0,12,12,0,12,12,0), "'": (4,4,8,0,0,0,0), '+': (0,4,4,31,4,4,0),
}


def C(r, g, b):
    return (r, g, b)


def shade(c, f):
    return tuple(max(0, min(255, int(v * f))) for v in c)


def mix(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def rect(d, x, y, w, h, c):
    if w <= 0 or h <= 0:
        return
    d.rectangle([x, y, x + w - 1, y + h - 1], fill=c)


def ptext(d, x, y, s, c, sc=1):
    for ch in s.upper():
        g = GF.get(ch)
        if g:
            for ry in range(7):
                row = g[ry]
                for rx in range(5):
                    if row & (16 >> rx):
                        rect(d, x + rx * sc, y + ry * sc, sc, sc, c)
        x += 6 * sc


def ctext(d, W, y, s, c, sc=1):
    w = len(s) * 6 * sc - sc
    ptext(d, max(0, (W - w) // 2), y, s, c, sc)


def pfill(c):
    """A shaded 4-step bevel: every solid face gets a lit top-left and a shadowed bottom-right instead of one flat
    tone (4bpp, so the dither is ordered on the 2x2 cell)."""
    def f(im):
        if isinstance(c, int):                 # raw palette index (the domino tile sheet)
            fill(im, c); return
        d = ImageDraw.Draw(im); W, H = im.size
        hi = shade(c, 1.20); lo = shade(c, 0.76)
        for y in range(H):
            for x in range(W):
                t = (x + y) / max(1, W + H - 2)
                if (x + y) & 1:
                    t = min(1.0, t + 0.08)
                im.putpixel((x, y), mix(hi, lo, t))
    return f


def fill(im, c):
    ImageDraw.Draw(im).rectangle([0, 0, im.width - 1, im.height - 1], fill=c)


def dither_vgrad(d, x, y, w, h, c, top=0.20, bot=0.18):
    """Shade a rectangle top-to-bottom with ordered dithering so flat fills read as lit surfaces."""
    if w <= 0 or h <= 0:
        return
    for yy in range(y, y + h):
        t = (yy - y) / max(1, h - 1)
        for xx in range(x, x + w):
            tt = t + (0.06 if ((xx + yy) & 1) else -0.02)
            cc = mix(shade(c, 1.0 + top), shade(c, 1.0 - bot), max(0.0, min(1.0, tt)))
            d.point((xx, yy), fill=cc)


def pchecker(c1, c2, n=4):
    def f(im):
        d = ImageDraw.Draw(im); W, H = im.size
        for y in range(n):
            for x in range(n):
                col = c1 if (x + y) % 2 else c2
                xx, yy, tw, th = x * W // n, y * H // n, W // n, H // n
                dither_vgrad(d, xx, yy, tw, th, col, 0.16, 0.14)
                rect(d, xx, yy, tw, 1, shade(col, 1.35)); rect(d, xx, yy, 1, th, shade(col, 1.25))
                rect(d, xx, yy + th - 1, tw, 1, shade(col, 0.55)); rect(d, xx + tw - 1, yy, 1, th, shade(col, 0.6))
                rect(d, xx + tw // 2, yy + th // 2, max(1, tw // 8), max(1, th // 8), shade(col, 0.75))
    return f


def pstripes(c1, c2, n=4, horiz=False):
    def f(im):
        d = ImageDraw.Draw(im); W, H = im.size
        for k in range(n):
            col = c1 if k % 2 else c2
            if horiz:
                dither_vgrad(d, 0, k * H // n, W, H // n, col, 0.22, 0.16)
                rect(d, 0, k * H // n, W, 1, shade(col, 1.35))
                rect(d, 0, (k + 1) * H // n - 1, W, 1, shade(col, 0.5))
                rect(d, W // 2, k * H // n + H // (n * 3), 2, H // (n * 3), shade(col, 0.55))
            else:
                dither_vgrad(d, k * W // n, 0, W // n, H, col, 0.22, 0.16)
                rect(d, k * W // n, 0, 1, H, shade(col, 1.35))
                rect(d, (k + 1) * W // n - 1, 0, 1, H, shade(col, 0.5))
    return f


def pwood(c1, c2, n=4, horiz=True, grain=True):
    """Clean flat wood planks: solid boards with thin dark gaps, a light top edge and a few grain lines, no
    dither (in a 16-colour palette dither reads as speckle, not wood)."""
    def f(im):
        d = ImageDraw.Draw(im); W, H = im.size
        for k in range(n):
            col = c1 if k % 2 else c2
            if horiz:
                yy = k * H // n; ph = H // n
                rect(d, 0, yy, W, ph, col)
                rect(d, 0, yy, W, 1, shade(col, 0.52)); rect(d, 0, yy + 1, W, 1, shade(col, 1.18))
                if grain:
                    rect(d, (k * 11 + 2) % max(1, W - 12), yy + 3 + (k % 2), 10, 1, shade(col, 0.76))
                    rect(d, (k * 17 + 9) % max(1, W - 8), yy + ph - 3, 6, 1, shade(col, 0.82))
                    rect(d, (k * 13 + 5) % max(1, W - 1), yy + 2, 1, max(1, ph - 4), shade(col, 0.64))
            else:
                xx = k * W // n; pw = W // n
                rect(d, xx, 0, pw, H, col)
                rect(d, xx, 0, 1, H, shade(col, 0.52)); rect(d, xx + 1, 0, 1, H, shade(col, 1.18))
                if grain:
                    rect(d, xx + 3, (k * 9) % max(1, H - 10), 1, 8, shade(col, 0.74))
                    rect(d, xx + pw - 3, (k * 7 + 4) % max(1, H - 6), 1, 5, shade(col, 0.82))
    return f


def pplanks(c1, c2, n=4, horiz=True):
    def f(im):
        d = ImageDraw.Draw(im); W, H = im.size
        for k in range(n):
            col = c1 if k % 2 else c2
            if horiz:
                yy = k * H // n; ph = H // n
                dither_vgrad(d, 0, yy, W, ph, col, 0.18, 0.14)
                rect(d, 0, yy, W, 1, shade(col, 0.45)); rect(d, 0, yy + 1, W, 1, shade(col, 1.25))
                for g in range(2):
                    gx = (k * 11 + g * 17) % max(1, W - 12)
                    rect(d, gx, yy + 2 + (g * 3) % max(1, ph - 4), 8 + (k + g) % 7, 1, shade(col, 0.72))
                rect(d, (k * 13) % max(1, W - 1), yy + 2, 1, max(1, ph - 4), shade(col, 0.5))
                rect(d, 2, yy + ph - 3, 2, 2, shade(col, 0.35))
            else:
                xx = k * W // n; pw = W // n
                for yy in range(0, H):
                    for x in range(xx, xx + pw):
                        tt = yy / max(1, H - 1) + (0.06 if ((x + yy) & 1) else -0.02)
                        d.point((x, yy), fill=mix(shade(col, 1.16), shade(col, 0.8), max(0.0, min(1.0, tt))))
                rect(d, xx, 0, 1, H, shade(col, 0.45)); rect(d, xx + 1, 0, 1, H, shade(col, 1.25))
                rect(d, xx + 3, (k * 19) % max(1, H - 10), 1, 9, shade(col, 0.65))
    return f


def pbricks(c1, c2, mortar, bw=16, bh=8):
    def f(im):
        d = ImageDraw.Draw(im); W, H = im.size
        fill(im, mortar)
        rows = H // bh
        for r in range(rows):
            off = (bw // 2) if r % 2 else 0
            x = -off
            while x < W:
                col = c1 if (r + x // bw) % 2 else c2
                col = shade(col, 0.88 + ((r * 7 + (x // bw) * 3) % 5) * 0.07)
                dither_vgrad(d, x + 1, r * bh + 1, bw - 2, bh - 2, col, 0.2, 0.16)
                rect(d, x + 1, r * bh + 1, bw - 2, 1, shade(col, 1.35))
                rect(d, x + 1, r * bh + bh - 2, bw - 2, 1, shade(col, 0.5))
                x += bw
    return f


def phazard(c1, c2, n=4):
    def f(im):
        d = ImageDraw.Draw(im); W, H = im.size
        fill(im, c2)
        for k in range(-n, 2 * n):
            x = k * W // n
            d.polygon([(x, H), (x + W // (2 * n), H), (x + W // (2 * n) + H, 0), (x + H, 0)], fill=c1)
            d.polygon([(x + 1, H), (x + 2, H), (x + W // (2 * n) + H + 1, 0), (x + H + 1, 0)], fill=shade(c1, 1.3))
        for yy in range(H):
            for xx in range(W):
                if (xx + yy) % 4 == 0:
                    r, g, b = im.getpixel((xx, yy)); im.putpixel((xx, yy), shade((r, g, b), 0.82))
    return f


# ---------------------------------------------------------------- texture atlas + palette bank
class Slot:
    def __init__(self, page, x, y, w, h, pal, im, raw):
        self.page, self.x, self.y, self.w, self.h, self.pal, self.im, self.raw = page, x, y, w, h, pal, im, raw


class Atlas:
    def __init__(self, n_pages, pals):
        self.n = n_pages; self.pals = pals; self.slots = []
        self.page = 0; self.cx = 4; self.cy = 4; self.shelf = 0

    def add(self, w, h, pal, paint=None, raw=False):
        if w > 252 or h > 252:
            raise ValueError("slot too big: %dx%d" % (w, h))
        if self.cx + w + 4 > 256:
            self.cy += self.shelf + 4; self.cx = 4; self.shelf = 0
        if self.cy + h + 4 > 256:
            self.page += 1; self.cx = 4; self.cy = 4; self.shelf = 0
        if self.page >= self.n:
            raise ValueError("texture atlas is full (%d pages); raise the page count" % self.n)
        im = Image.new("L" if raw else "RGB", (w, h), 0 if raw else (0, 0, 0))
        if paint:
            paint(im)
        s = Slot(self.page, self.cx, self.cy, w, h, pal, im, raw)
        self.slots.append(s)
        self.cx += w + 4; self.shelf = max(self.shelf, h)
        return s

    def save(self, tex_paths):
        """Write the S<n>k.BIN texture files (each 512x256 4bpp = two 256x256 pages)."""
        npages = len(tex_paths) * 2
        quads = []
        cache = {}
        for p in range(npages):
            quads.append([[0] * 256 for _ in range(256)])
        for s in self.slots:
            q = quads[s.page]
            pal = self.pals[s.pal]
            px = s.im.load()
            for y in range(s.h):
                row = q[s.y + y]
                for x in range(s.w):
                    v = px[x, y]
                    if s.raw:
                        idx = int(v) & 15
                    else:
                        key = (s.pal, v)                 # the nearest palette entry differs per palette: key by palette
                        idx = cache.get(key)
                        if idx is None:
                            best = 0; bd = 10 ** 9
                            for k, pc in enumerate(pal):
                                dd = (v[0] - pc[0]) ** 2 + (v[1] - pc[1]) ** 2 + (v[2] - pc[2]) ** 2
                                if dd < bd:
                                    bd = dd; best = k
                            idx = cache[key] = best
                    row[s.x + x] = idx
        for k, path in enumerate(tex_paths):
            out = bytearray(256 * 256)
            for y in range(256):
                a = quads[2 * k][y]; b = quads[2 * k + 1][y]
                row = bytearray(256)
                for x in range(128):
                    row[x] = (a[2 * x] << 4) | a[2 * x + 1]
                    row[128 + x] = (b[2 * x] << 4) | b[2 * x + 1]
                out[y * 256:(y + 1) * 256] = row
            open(path, "wb").write(out)


def write_palette(path, pals):
    """PAL file: 704x32 halfwords (45,056 B) uploaded at (64,480); rows 0..3 = our four 16-colour CLUTs."""
    out = bytearray(704 * 32 * 2)
    for r in range(min(4, len(pals))):
        for i in range(16):
            R, G, B = pals[r][i]
            c = (R >> 3) | ((G >> 3) << 5) | ((B >> 3) << 10)
            off = (r * 704 + i) * 2
            out[off] = c & 255; out[off + 1] = (c >> 8) & 255
    open(path, "wb").write(out)


def write_y256(path, pal_idx=4):
    """S<n>Y.BIN: 512x224 4bpp (57,344 B); filler page in the stage's colours (unused by our models)."""
    out = bytearray(224 * 256)
    for y in range(224):
        for x in range(256):
            hi = pal_idx if ((x // 32 + y // 32) & 1) else 3
            lo = pal_idx if (((x + 1) // 32 + y // 32) & 1) else 3
            out[y * 256 + x] = (hi << 4) | lo
    open(path, "wb").write(out)


# ---------------------------------------------------------------- model builder (tools/export_assets.py OBJ format)
class Model:
    def __init__(self):
        self.v = []; self.p = []

    def _vert(self, p):
        self.v.append((int(round(p[0])), int(round(p[1])), int(round(p[2]))))
        return len(self.v) - 1

    def face(self, pts, slot, uv=(0.0, 0.0, 1.0, 1.0), color=None):
        """Quad; pts in UV order TL,TR,BR,BL.  slot None or an RGB tuple -> flat colour (0..255)."""
        if isinstance(slot, tuple):
            color = slot; slot = None
        idx = [self._vert(q) for q in pts]
        if slot is not None:
            u0, v0, u1, v1 = uv
            X = slot.x; Y = slot.y; W = slot.w; H = slot.h
            # half-texel inset: sampling the exact slot edge picks up the black atlas padding
            us = [X + 0.5 + u0 * (W - 1), X + 0.5 + u1 * (W - 1), X + 0.5 + u1 * (W - 1), X + 0.5 + u0 * (W - 1)]
            vs = [Y + 0.5 + v0 * (H - 1), Y + 0.5 + v0 * (H - 1), Y + 0.5 + v1 * (H - 1), Y + 0.5 + v1 * (H - 1)]
            uv8 = [max(0, min(255, int(round(a)))) for q in zip(us, vs) for a in q]
            clut = ((480 + slot.pal) << 6) | 4
            self.p.append((1, 1, idx, uv8, 5 + slot.page, clut, [128, 128, 128]))
        else:
            c = color or (255, 255, 255)
            self.p.append((1, 0, idx, [0] * 8, 0, 0, [int(c[0]), int(c[1]), int(c[2])]))

    def tri(self, pts, slot, uvs, color=None):
        if isinstance(slot, tuple):
            color = slot; slot = None
        idx = [self._vert(q) for q in pts]
        if slot is not None:
            X = slot.x; Y = slot.y; W = slot.w; H = slot.h
            us = [X + 0.5 + uvs[k][0] * (W - 1) for k in range(3)]
            vs = [Y + 0.5 + uvs[k][1] * (H - 1) for k in range(3)]
            uv6 = [max(0, min(255, int(round(a)))) for q in zip(us, vs) for a in q]
            clut = ((480 + slot.pal) << 6) | 4
            self.p.append((0, 1, [idx[0], idx[1], idx[2], idx[2]], uv6 + [0, 0], 5 + slot.page, clut, [128, 128, 128]))
        else:
            c = color or (255, 255, 255)
            self.p.append((0, 0, [idx[0], idx[1], idx[2], idx[2]], [0] * 8, 0, 0, [int(c[0]), int(c[1]), int(c[2])]))

    def face_tiled(self, pts, slot, tu=1, tv=1):
        """Subdivide a face into tu x tv quads, each showing the whole slot."""
        tl, tr, br, bl = [tuple(float(c) for c in q) for q in pts]
        def lerp(a, b, t):
            return (a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t)
        for j in range(tv):
            for i in range(tu):
                p00 = lerp(lerp(tl, tr, i / tu), lerp(bl, br, i / tu), j / tv)
                p10 = lerp(lerp(tl, tr, (i + 1) / tu), lerp(bl, br, (i + 1) / tu), j / tv)
                p11 = lerp(lerp(tl, tr, (i + 1) / tu), lerp(bl, br, (i + 1) / tu), (j + 1) / tv)
                p01 = lerp(lerp(tl, tr, i / tu), lerp(bl, br, i / tu), (j + 1) / tv)
                self.face([p00, p10, p11, p01], slot)


def m_box(m, x0, x1, z0, z1, y0, y1, side, top=None, front=None, back=None):
    """Axis-aligned box.  -Z is the front face (text reads upright from the -Z side)."""
    if front is None:
        front = side
    if back is None:
        back = front
    m.face([(x0, y1, z0), (x1, y1, z0), (x1, y0, z0), (x0, y0, z0)], front)
    m.face([(x1, y1, z1), (x0, y1, z1), (x0, y0, z1), (x1, y0, z1)], back)
    m.face([(x0, y1, z1), (x0, y1, z0), (x0, y0, z0), (x0, y0, z1)], side)
    m.face([(x1, y1, z0), (x1, y1, z1), (x1, y0, z1), (x1, y0, z0)], side)
    if top is not None:
        m.face([(x0, y1, z0), (x1, y1, z0), (x1, y1, z1), (x0, y1, z1)], top)


def m_boxc(m, cx, cz, w, d, y0, h, side, top=None, front=None, back=None):
    m_box(m, cx - w // 2, cx + w // 2, cz - d // 2, cz + d // 2, y0, y0 + h, side, top, front, back)


def m_cyl(m, cx, cz, r, y0, y1, side, top=None, n=8):
    pts = [(cx + r * math.cos(2 * math.pi * k / n), cz + r * math.sin(2 * math.pi * k / n)) for k in range(n)]
    for k in range(n):
        a = pts[k]; b = pts[(k + 1) % n]
        m.face([(a[0], y1, a[1]), (b[0], y1, b[1]), (b[0], y0, b[1]), (a[0], y0, a[1])], side,
               uv=(k / n, 0.0, (k + 1) / n, 1.0))
    if top is not None:
        for k in range(n):
            a = pts[k]; b = pts[(k + 1) % n]
            a0 = 2 * math.pi * k / n; a1 = 2 * math.pi * (k + 1) / n
            m.tri([(cx, y1, cz), (a[0], y1, a[1]), (b[0], y1, b[1])], top,
                  [(0.5, 0.5), (0.5 + 0.5 * math.cos(a0), 0.5 + 0.5 * math.sin(a0)),
                   (0.5 + 0.5 * math.cos(a1), 0.5 + 0.5 * math.sin(a1))])


def pack_models(models):
    out = bytearray(struct.pack("<I", len(models)))
    for m in models:
        nv = len(m.v); np_ = len(m.p)
        if nv == 0 or np_ == 0:
            raise ValueError("empty model in the props/floor list")
        xs = [v[0] for v in m.v]; ys = [v[1] for v in m.v]; zs = [v[2] for v in m.v]
        cx = (min(xs) + max(xs)) // 2; cy = (min(ys) + max(ys)) // 2; cz = (min(zs) + max(zs)) // 2
        r = int(max(math.dist(v, (cx, cy, cz)) for v in m.v)) + 1
        r = min(r, 32767)
        out += struct.pack("<HH4h", nv, np_, cx, cy, cz, r)
        for x, y, z in m.v:
            out += struct.pack("<4h", x, y, z, 0)
        for (quad, tex, idx, uv, tsb, clut, rgb) in m.p:
            ii = (list(idx) + [idx[-1]] * 4)[:4]
            uu = (list(uv) + [0] * 8)[:8]
            out += struct.pack("<BB4H8BHH3B3x", quad, tex, ii[0], ii[1], ii[2], ii[3],
                               *[max(0, min(255, int(v))) for v in uu], tsb & 0xffff, clut & 0xffff,
                               int(rgb[0]) & 255, int(rgb[1]) & 255, int(rgb[2]) & 255)
    return bytes(out)


# ---------------------------------------------------------------- floor slab + kerb walls
def floor_colours(tile):
    """The two main flat tones of a theme's floor slot (sampled from its picture, so any pattern works)."""
    im = tile.im
    counts = {}
    for j in range(8):
        for i in range(8):
            c = im.getpixel((min(tile.w - 1, i * tile.w // 8 + tile.w // 16), min(tile.h - 1, j * tile.h // 8 + tile.h // 16)))
            counts[c] = counts.get(c, 0) + 1
    top = sorted(counts.items(), key=lambda kv: -kv[1])
    ca = top[0][0]
    cb = top[1][0] if len(top) > 1 else shade(ca, 0.9)
    return ca, cb


def make_floor_slots(atlas, tile, accent, kerb, bright=False, dim=None, flat=False):
    """Tileable 32x32 room patterns in the stage's own tones: four room boards (checker, planks, diamonds, bricks),
    a road checker under the lane and an accent edge strip.  Each slot has 2 x 2 squares = the original's 100-unit
    floor cells.  One 200-unit floor cell shows one slot.  The default keeps the tones mid-dark so the white hero and
    dominoes read clearly; a bright floor (the Quick Mart shop floor) keeps the palette's own clean tones with flat
    fills and no dither, so a lit shop floor reads as clean tile, not noise.  The non-bright boards carry an accent
    tone, a light edge and a dark edge so a room reads as a lit, furnished floor instead of one flat slab, and two
    of the four boards use the stage's second palette so more colours show on screen at once."""
    ca0, cb0 = floor_colours(tile)
    acc0 = accent.im.getpixel((0, 0)); krb = kerb.im.getpixel((0, 0))
    if flat:
        # dark wood parquet (the Quick Mart room): every room board is plain planks in the palette's wood tone,
        # horizontal or vertical, with black seams and no dither or accent dots.  The floor slots share palette 0
        # (and 1), which holds only one brown, so a two-tone painter would quantise to orange/black speckle; one
        # clean tone keeps the floor reading as wood.
        slots = []
        for kind, (n, horiz, grain) in enumerate(((4, True, False), (4, False, False), (3, True, True), (3, False, True))):
            slots.append(atlas.add(32, 32, 0 if kind < 2 else 1, pwood(ca0, ca0, n, horiz, grain)))
        road_slot = atlas.add(32, 32, 0, pwood(shade(ca0, 0.88), shade(ca0, 0.88), 4, True, False))
        edge_slot = atlas.add(32, 32, 0, pwood(ca0, ca0, 2, False, False))
        return slots, road_slot, edge_slot
    if bright:
        acc = acc0
        ca = shade(ca0, 0.76); cb = shade(cb0, 0.76)
        trim = shade(mix(ca, cb, 0.5), 0.88); mid = mix(ca, cb, 0.5)
        road_a = shade(ca0, 0.92); road_b = shade(ca0, 0.86)
        edge_a = ca; edge_b = cb
    else:
        dm = dim or (0.64, 0.54)
        ca = shade(ca0, dm[0]); cb = shade(cb0, dm[1])
        acc = shade(acc0, max(0.72, dm[0]))
        trim = shade(ca, 0.42); mid = mix(ca, cb, 0.5)
        road_a = shade(mix(ca, acc, 0.42), 0.86)
        road_b = shade(road_a, 0.70)
        edge_a = shade(mix(ca, acc, 0.55), dm[0] + 0.06); edge_b = shade(cb, dm[1] + 0.08)
    slots = []

    def vgrad(d, x, y, w, h, col, top, bot):
        if bright or flat:
            rect(d, x, y, w, h, col)
        else:
            dither_vgrad(d, x, y, w, h, col, top, bot)

    def add_room(kind):
        def paint(im):
            d = ImageDraw.Draw(im); W, H = im.size
            if bright:                         # clean flat shop checker, no dither, no dots, no bevel noise
                fill(im, trim)
                for j in range(2):
                    for i in range(2):
                        rect(d, i * 16 + 1, j * 16 + 1, 14, 14, ca if (i + j) & 1 else cb)
                return
            if kind == 0:                      # checker tiles: grout, bevel, accent corner and centre dots
                fill(im, trim)
                for j in range(2):
                    for i in range(2):
                        col = ca if (i + j) & 1 else cb
                        x, y = i * 16 + 1, j * 16 + 1
                        vgrad(d, x, y, 14, 14, col, 0.16, 0.14)
                        rect(d, x, y, 14, 1, shade(col, 1.30)); rect(d, x, y, 1, 14, shade(col, 1.20))
                        rect(d, x, y + 13, 14, 1, shade(col, 0.62)); rect(d, x + 13, y, 1, 14, shade(col, 0.68))
                        rect(d, x + 2, y + 2, 2, 2, shade(acc, 1.05)); rect(d, x + 11, y + 11, 2, 2, shade(acc, 0.85))
                        rect(d, x + 6, y + 6, 2, 2, acc); rect(d, x + 5, y + 5, 1, 1, shade(acc, 1.35))
            elif kind == 1:                    # soft planks: two-tone boards, grain lines, nail heads and an inlay
                fill(im, ca)
                for k in range(4):
                    col = ca if k & 1 else mix(ca, cb, 0.5)
                    y = k * 8
                    vgrad(d, 0, y, W, 7, col, 0.20, 0.16)
                    rect(d, 0, y + 7, W, 1, trim); rect(d, 0, y, W, 1, shade(col, 1.30))
                    rect(d, (k * 9 + 3) % 20, y + 2, 9, 1, shade(col, 0.70))
                    rect(d, (k * 5 + 7) % 24, y + 4, 5, 1, shade(col, 1.18))
                    rect(d, (k * 11 + 2) % 28, y + 3, 2, 2, acc)
                    rect(d, (k * 13 + 20) % 28, y + 5, 2, 2, trim)
            elif kind == 2:                    # diamond tiles: double outline, corner diamonds, accent centre
                fill(im, cb)
                for j in range(2):
                    for i in range(2):
                        col = ca if (i + j) & 1 else mix(ca, cb, 0.55)
                        x, y = i * 16, j * 16
                        vgrad(d, x, y, 16, 16, col, 0.18, 0.14)
                        cx, cy = x + 8, y + 8
                        d.polygon([(cx, cy - 7), (cx + 7, cy), (cx, cy + 7), (cx - 7, cy)], outline=shade(col, 1.35))
                        d.polygon([(cx, cy - 5), (cx + 5, cy), (cx, cy + 5), (cx - 5, cy)], outline=trim)
                        rect(d, cx - 2, cy - 2, 4, 4, acc); rect(d, cx - 1, cy - 1, 2, 2, shade(acc, 1.3))
                        rect(d, x + 1, y + 1, 2, 2, acc); rect(d, x + 13, y + 1, 2, 2, acc)
                        rect(d, x + 1, y + 13, 2, 2, acc); rect(d, x + 13, y + 13, 2, 2, acc)
            else:                              # bricks: light mortar, a few accent bricks and bevels
                fill(im, trim)
                for r in range(4):
                    off = 8 if r & 1 else 0
                    for cix in range(-1, 3):
                        x = cix * 16 + off + 1; y = 1 + r * 8
                        if x + 14 > W + 1:
                            continue
                        if (r * 3 + cix) % 6 == 2:
                            col = acc
                        else:
                            col = ca if (r + cix) & 1 else mix(ca, cb, 0.45)
                        x0 = max(0, x); ww = min(14, W - x0)
                        vgrad(d, x0, y, ww, 6, col, 0.18, 0.14)
                        rect(d, x0, y, ww, 1, shade(col, 1.32)); rect(d, x0, y + 5, ww, 1, shade(col, 0.68))
        slots.append(atlas.add(32, 32, 0 if (bright or kind < 2) else 1, paint))

    for kind in range(4):
        add_room(kind)

    def road(im):
        d = ImageDraw.Draw(im); W, H = im.size
        if bright:                           # clean light aisle checker under the lane
            fill(im, shade(mix(road_a, road_b, 0.5), 0.87))
            for j in range(2):
                for i in range(2):
                    rect(d, i * 16 + 1, j * 16 + 1, 14, 14, road_a if (i + j) & 1 else road_b)
            return
        fill(im, shade(road_b, 0.58))
        for j in range(2):
            for i in range(2):
                col = road_a if (i + j) & 1 else road_b
                x, y = i * 16 + 1, j * 16 + 1
                vgrad(d, x, y, 14, 14, col, 0.18, 0.14)
                rect(d, x, y, 14, 1, shade(col, 1.36) if not bright else shade(col, 1.08))
                rect(d, x, y, 1, 14, shade(col, 1.26) if not bright else shade(col, 1.04))
                rect(d, x, y + 13, 14, 1, shade(col, 0.56) if not bright else shade(col, 0.84))
                rect(d, x + 13, y, 1, 14, shade(col, 0.60) if not bright else shade(col, 0.88))
                if bright:
                    rect(d, x + 6, y + 6, 2, 2, acc)
                else:
                    d.polygon([(x + 7, y + 3), (x + 11, y + 7), (x + 7, y + 11), (x + 3, y + 7)], fill=shade(acc, 0.95))
                    rect(d, x + 6, y + 6, 2, 2, shade(acc, 1.45))
                    rect(d, x + 1, y + 1, 2, 2, shade(col, 1.5)); rect(d, x + 11, y + 11, 2, 2, shade(col, 0.5))
    road_slot = atlas.add(32, 32, 0, road)

    def edge(im):
        d = ImageDraw.Draw(im); W, H = im.size
        if bright:                           # plain shop tile edge: no painted band, the lighter aisle marks the lane
            fill(im, shade(mix(edge_a, edge_b, 0.5), 0.90))
            for j in range(2):
                for i in range(2):
                    rect(d, i * 16 + 1, j * 16 + 1, 14, 14, edge_a if (i + j) & 1 else edge_b)
            return
        if bright:
            fill(im, shade(acc, 0.55))
            for k in range(4):
                for yy in range(k * 8, k * 8 + 8):
                    for xx in range(W):
                        base = acc if (k & 1) else shade(acc, 0.76)
                        im.putpixel((xx, yy), base if ((xx + yy) & 1) else shade(base, 0.84))
                rect(d, 0, k * 8, W, 1, shade(acc, 1.25))
                rect(d, 0, k * 8 + 7, W, 1, shade(acc, 0.55))
        else:                              # a chevron border strip in the accent, its dark tone and the light trim
            fill(im, shade(acc, 0.62))
            for k in range(4):
                y = 0 if k % 2 == 0 else 16
                for xx in range(0, W, 8):
                    d.polygon([(xx, y + 14), (xx + 8, y + 14), (xx + 16, y + 2), (xx + 8, y + 2)], fill=acc if k % 2 == 0 else shade(acc, 1.22))
                    rect(d, xx, y + 14, 8, 2, shade(acc, 0.45))
            rect(d, 0, 15, W, 2, shade(acc, 0.5)); rect(d, 0, 0, W, 1, shade(acc, 1.4))
            for xx in range(0, W, 8):
                rect(d, xx + 3, (xx // 8 * 3) % 28 + 1, 2, 2, edge_a); rect(d, xx + 5, 28 - (xx // 8 * 5) % 26, 2, 2, edge_b)
    edge_slot = atlas.add(32, 32, 0, edge)
    return slots, road_slot, edge_slot


def build_floor(atlas, bounds, tile, accent, kerb, kerb_top, loops=None, cell=200, chunk=4, bright=False, dim=None, flat=False):
    """A continuous floor under the whole course, built as textured room boards with low kerb walls round the
    edge.  The plane is split into a 2..4 x 2..4 grid of rooms, each with one of four tileable patterns, a
    different border board between rooms (raised 24 units as a low step on the dark stages), an accent edge strip
    beside the lane and a patterned road tile under the lane.  Every cell is one textured quad, so there is no
    warping inside a cell."""
    ca, cb = floor_colours(tile)
    rooms, road_slot, edge_slot = make_floor_slots(atlas, tile, accent, kerb, bright, dim, flat)
    pts_all = []
    for lp in loops or []:
        pts_all += lp["pts"]
        for b in lp["br"]:
            pts_all += b["pts"]
    mx = 1400
    bounds = [int(round(v)) for v in bounds]
    x0 = ((bounds[0] - mx) // cell) * cell; z0 = ((bounds[1] - mx) // cell) * cell
    x1 = ((bounds[2] + mx) // cell + 1) * cell; z1 = ((bounds[3] + mx) // cell + 1) * cell
    nx = (x1 - x0) // cell; nz = (z1 - z0) // cell
    nrx = max(2, min(4, int(round((x1 - x0) / 3400.0))))
    nrz = max(2, min(4, int(round((z1 - z0) / 3400.0))))
    seed = ((x0 // 200) * 3 + (z0 // 200) * 5) & 3

    def cell_info(ix, iz):
        X = x0 + ix * cell; Z = z0 + iz * cell; ccx = X + cell // 2; ccz = Z + cell // 2
        d2 = 10 ** 12
        if pts_all:
            d2 = min((px - ccx) ** 2 + (pz - ccz) ** 2 for (px, pz) in pts_all)
            if d2 <= 330 * 330:
                return road_slot, 0
            if d2 <= 430 * 430:
                return edge_slot, 0
        zx = min(nrx - 1, (ix * nrx) // nx); zz = min(nrz - 1, (iz * nrz) // nz)
        bx0 = (zx * nx) // nrx; bx1 = ((zx + 1) * nx) // nrx
        bz0 = (zz * nz) // nrz; bz1 = ((zz + 1) * nz) // nrz
        border = ix == bx0 or ix == bx1 - 1 or iz == bz0 or iz == bz1 - 1
        if border:
            sl = rooms[3] if ((zx + zz) & 1) else rooms[1]
        else:
            sl = rooms[(zx * 3 + zz * 5 + seed) & 3]
        # the border board is a low raised step (24 units) on the dark stages, away from the lane, the rugs and
        # the prop shadows (within 560 units of the course every cell stays flat)
        step = 24 if (not bright and border and d2 > 560 * 560) else 0
        return sl, step

    def cell_h(ix, iz):
        if ix < 0 or iz < 0 or ix >= nx or iz >= nz:
            return 0
        return cell_info(ix, iz)[1]

    def cell_slot(ix, iz):
        return cell_info(ix, iz)[0]

    step_slot = rooms[1]
    models = []
    for bz in range(0, nz, chunk):
        for bx in range(0, nx, chunk):
            m = Model()
            for iz in range(bz, min(bz + chunk, nz)):
                for ix in range(bx, min(bx + chunk, nx)):
                    X = x0 + ix * cell; Z = z0 + iz * cell
                    sl, h = cell_info(ix, iz)
                    # two textured triangles, not one FT4: the PSX GPU turns a 4-point textured polygon into a
                    # parallelogram, which leaves a dark triangular gap on big perspective floor cells
                    m.tri([(X, h, Z), (X + cell, h, Z), (X + cell, h, Z + cell)], sl, [(0, 0), (1, 0), (1, 1)])
                    m.tri([(X, h, Z), (X + cell, h, Z + cell), (X, h, Z + cell)], sl, [(0, 0), (1, 1), (0, 1)])
                    if h:                       # textured side face where a raised border board meets a lower cell
                        if cell_h(ix + 1, iz) < h:
                            m.face([(X + cell, h, Z), (X + cell, 0, Z), (X + cell, 0, Z + cell), (X + cell, h, Z + cell)], step_slot, (0, 0, 1, 0.5))
                        if cell_h(ix - 1, iz) < h:
                            m.face([(X, h, Z + cell), (X, 0, Z + cell), (X, 0, Z), (X, h, Z)], step_slot, (0, 0, 1, 0.5))
                        if cell_h(ix, iz + 1) < h:
                            m.face([(X + cell, h, Z + cell), (X + cell, 0, Z + cell), (X, 0, Z + cell), (X, h, Z + cell)], step_slot, (0, 0, 1, 0.5))
                        if cell_h(ix, iz - 1) < h:
                            m.face([(X, h, Z), (X, 0, Z), (X + cell, 0, Z), (X + cell, h, Z)], step_slot, (0, 0, 1, 0.5))
            models.append(m)
    # room walls: 400-unit tiled faces, 240 high, 50 thick (a wall round each room, not a low kerb)
    h = 240; th = 50; seg = 400
    for (ax, az, bx, bz, nx_, nz_) in ((x0, z0, x1, z0, 0, 1), (x0, z1, x1, z1, 0, -1),
                                       (x0, z0, x0, z1, 1, 0), (x1, z0, x1, z1, -1, 0)):
        m = Model()
        if az == bz:   # along X
            n = (x1 - x0) // seg
            m.face_tiled([(x0, h, az - nz_ * th), (x1, h, az - nz_ * th), (x1, 0, az - nz_ * th), (x0, 0, az - nz_ * th)], kerb, n, 1)
            m.face_tiled([(x1, h, az), (x0, h, az), (x0, 0, az), (x1, 0, az)], kerb, n, 1)
            m.face_tiled([(x0, h, az), (x1, h, az), (x1, h, az - nz_ * th), (x0, h, az - nz_ * th)], kerb_top, n, 1)
        else:
            n = (z1 - z0) // seg
            xa = ax + nx_ * th
            m.face_tiled([(ax, h, bz), (ax, h, az), (ax, 0, az), (ax, 0, bz)], kerb, n, 1)
            m.face_tiled([(xa, h, az), (xa, h, bz), (xa, 0, bz), (xa, 0, az)], kerb, n, 1)
            m.face_tiled([(ax, h, az), (ax, h, bz), (xa, h, bz), (xa, h, az)], kerb_top, n, 1)
        models.append(m)
    return models, (x0, z0, x1, z1)


def build_rugs(atlas, loops, doc, tile, accent, runner=True):
    """Carpet/rug boards under every trick pad so each gadget sits in its own marked room corner, plus a woven
    lane runner board along the course (two shades on two palettes) so the lane reads as a dressed floor."""
    ca, cb = floor_colours(tile); acc = accent.im.getpixel((0, 0)); dark = shade(ca, 0.62); trim = shade(ca, 0.78)

    def rug(im):
        d = ImageDraw.Draw(im); W, H = im.size
        fill(im, trim)
        rect(d, 1, 1, W - 2, H - 2, acc); rect(d, 3, 3, W - 6, H - 6, shade(acc, 1.12))
        for yy in range(5, H - 5):
            for xx in range(5, W - 5):
                t = abs(xx - W / 2) / (W / 2) + abs(yy - H / 2) / (H / 2)
                if 0.55 < t < 0.72:
                    d.point((xx, yy), fill=cb if ((xx + yy) & 1) else shade(cb, 0.82))
        d.polygon([(W // 2, 5), (W - 5, H // 2), (W // 2, H - 5), (5, H // 2)], outline=shade(acc, 0.6))
        rect(d, W // 2 - 2, H // 2 - 2, 4, 4, cb)
    rs = atlas.add(32, 32, 0, rug)
    models = []; m = None; cnt = 0

    def quad(cx, cz, r, slot, y):
        nonlocal m, cnt
        if m is None or cnt >= 16:
            m = Model(); models.append(m); cnt = 0
        m.face([(cx - r, y, cz - r), (cx + r, y, cz - r), (cx + r, y, cz + r), (cx - r, y, cz + r)], slot)
        cnt += 1

    parts = doc.get("parts") or [doc]
    for pi, part in enumerate(parts):
        if pi >= len(loops):
            break
        pts = loops[pi]["pts"]; n = len(pts)
        for t in part.get("tricks", []):
            # the same 100-unit cell snap the engine applies to a switch pad (snap_part in src/main.c): the
            # mat under the pad is one cell plus a 14-unit border, so it never covers another floor cell
            s = ((int(t.get("s", 0)) + 50) // 100) * 100
            lat = int(t.get("lat", 0))
            lat = ((lat + 50) // 100) * 100 if lat >= 0 else -((-lat + 50) // 100) * 100
            if lat > 380: lat = 380
            if lat < -380: lat = -380
            i = int(round(s / STEP)) % n
            a = pts[i]; b = pts[(i + 1) % n]; dx = b[0] - a[0]; dz = b[1] - a[1]; L = math.hypot(dx, dz) or 1.0
            cx = a[0] + dz / L * lat; cz = a[1] - dx / L * lat
            quad(cx, cz, 64, rs, 7)
            quad(cx, cz, 72, dark, 6)
    if runner:
        def run_paint(c_field, c_edge, c_acc):
            def paint(im):
                d = ImageDraw.Draw(im); W, H = im.size
                fill(im, c_edge)
                rect(d, 2, 2, W - 4, H - 4, c_field)
                rect(d, 2, 2, W - 4, 1, shade(c_field, 1.28)); rect(d, 2, 2, 1, H - 4, shade(c_field, 1.2))
                rect(d, 2, H - 3, W - 4, 1, shade(c_field, 0.62)); rect(d, W - 3, 2, 1, H - 4, shade(c_field, 0.7))
                for yy in range(6, H - 6, 4):
                    for xx in range(5 + ((yy // 4) & 1) * 4, W - 5, 8):
                        rect(d, xx, yy, 2, 2, c_acc)
                d.polygon([(W // 2, 5), (W - 5, H // 2), (W // 2, H - 5), (5, H // 2)], outline=shade(c_edge, 0.55))
                rect(d, W // 2 - 2, H // 2 - 2, 4, 4, c_acc)
            return paint
        fld_a = shade(mix(ca, acc, 0.66), 0.68); fld_b = shade(mix(cb, acc, 0.66), 0.64)
        run_a = atlas.add(32, 32, 0, run_paint(fld_a, shade(acc, 0.5), shade(acc, 1.12)))
        run_b = atlas.add(32, 32, 2, run_paint(fld_b, shade(cb, 0.5), acc))
        for lp in loops:
            for pts, yy in [(lp["pts"], lp["y"])] + [(b["pts"], b["y"]) for b in lp["br"]]:
                n = len(pts); m = None; cnt = 0
                for i in range(0, n - 4, 4):
                    j = i + 4
                    (ax, az), (bx, bz) = pts[i], pts[j]
                    ya = (yy[i] if yy else 0) + 2; yb = (yy[j] if yy else 0) + 2
                    dx, dz = bx - ax, bz - az
                    L = math.hypot(dx, dz) or 1.0
                    lx, lz = dz / L, -dx / L
                    slot = run_a if ((i // 8) & 1) == 0 else run_b
                    if m is None or cnt >= 16:
                        m = Model(); models.append(m); cnt = 0
                    m.face([(ax + lx * 300, ya, az + lz * 300), (bx + lx * 300, yb, bz + lz * 300),
                            (bx - lx * 300, yb, bz - lz * 300), (ax - lx * 300, ya, az - lz * 300)], slot)
                    cnt += 1
    return models


def build_shadows(k, scenery, cell_floor, soft=False):
    """Dark quad blob shadows under every static prop (one model, offset away from the light)."""
    ca = cell_floor
    dark = shade(ca, 0.74 if soft else 0.58)
    m = Model(); n = 0
    for sc in scenery:
        if sc["model"] >= len(k.props):
            continue
        mdl = k.props[sc["model"]]
        if not mdl.v:
            continue
        xs = [v[0] for v in mdl.v]; zs = [v[2] for v in mdl.v]
        r = max(max(xs) - min(xs), max(zs) - min(zs)) * 0.56
        r = max(60, min(250, r * 0.85))
        cx = sc["x"] + r * 0.12; cz = sc["z"] + r * 0.12
        m.face([(cx - r, 4, cz - r * 0.82), (cx + r * 0.82, 4, cz - r), (cx + r, 4, cz + r * 0.82), (cx - r * 0.82, 4, cz + r)], dark)
        n += 1
    return [m] if n else []


# ---------------------------------------------------------------- loop samples + scenery placement
def stage_loops(n):
    path = os.path.join(STAGES_DIR, "stage%02d.json" % n)
    st = json.load(open(path))
    parts = st.get("parts") or [st]
    loops = []
    for p in parts:
        pts, y = make_track.build(path, p)
        loops.append({"pts": pts, "y": y, "br": []})
        for br in p.get("branches", []):
            info = make_track.build_branch(pts, br)
            loops[-1]["br"].append(info)
    return st, loops


def bounds_of(loops):
    xs = []; zs = []
    _ = 0
    for lp in loops:
        xs += [p[0] for p in lp["pts"]]; zs += [p[1] for p in lp["pts"]]
        for b in lp["br"]:
            xs += [p[0] for p in b["pts"]]; zs += [p[1] for p in b["pts"]]
    return min(xs), min(zs), max(xs), max(zs)


def scenery_along(pts, names, index, lane, every=20, start=8, lat0=480, lat1=900, side=1, y=0, seed=0):
    """Place props beside a loop: `side` +1 = left of travel, -1 = right (inside for our clockwise loops)."""
    out = []; n = len(pts); k = start; j = 0
    while k < n:
        i = k % n
        p = pts[i]; q = pts[(i + 1) % n]
        dx = q[0] - p[0]; dz = q[1] - p[1]
        L = math.hypot(dx, dz)
        if L > 1e-6:
            ux, uz = dx / L, dz / L
            lx, lz = uz, -ux
            frac = ((i * 7919 + seed * 104729) % 1000) / 1000.0
            lat = (lat0 + frac * (lat1 - lat0)) * side
            x = p[0] + lx * lat; z = p[1] + lz * lat
            ddx = -lx * side; ddz = -lz * side
            ang = math.degrees(math.atan2(-ddx, -ddz)) % 360
            out.append({"x": int(round(x)), "y": y, "z": int(round(z)),
                        "model": index[names[j % len(names)]], "angle": int(round(ang)) % 360, "variant": 0})
            j += 1
        k += every
    return out


def face_origin(x, z, tx=0, tz=0):
    ang = math.degrees(math.atan2(-(tx - x), -(tz - z))) % 360
    return int(round(ang)) % 360


# ---------------------------------------------------------------- kit: a stage's props file
class Kit:
    def __init__(self, atlas):
        self.a = atlas; self.props = []; self.names = {}; self.solids = {}

    def model(self, name):
        m = Model(); self.props.append(m); self.names[name] = len(self.props) - 1
        return m

    def slot(self, w, h, pal, paint, raw=False):
        return self.a.add(w, h, pal, paint, raw)

    def solid(self, pal, rgb):
        key = (pal, rgb)
        if key not in self.solids:
            self.solids[key] = self.a.add(4, 4, pal, pfill(rgb))
        return self.solids[key]

    def label(self, w, h, pal, bg, fg, lines, border=None, sc=1):
        """A sign / label panel with centred text lines."""
        def paint(im):
            d = ImageDraw.Draw(im)
            fill(im, bg)
            if border is not None:
                rect(d, 0, 0, w, 2, border); rect(d, 0, h - 2, w, 2, border)
                rect(d, 0, 0, 2, h, border); rect(d, w - 2, 0, 2, h, border)
            rows = [lines] if isinstance(lines, str) else lines
            lh = 8 * sc + 3
            y = max(2, (h - len(rows) * lh) // 2 + 1)
            for ln in rows:
                ctext(d, w, y, ln, fg, sc)
                y += lh
        return self.a.add(w, h, pal, paint)

    def shelf_slot(self, pal, frame, prods, rows=4, cols=5, title=None, title_fg=(255, 255, 255), w=96, h=96):
        def paint(im):
            d = ImageDraw.Draw(im)
            fill(im, frame)
            rect(d, 4, 4, w - 8, h - 8, shade(frame, 0.7))
            top = 12 if title else 4
            rh = (h - top - 4) // rows
            for r in range(rows):
                y = top + r * rh
                rect(d, 5, y + rh - 4, w - 10, 4, shade(frame, 0.5))
                cw = (w - 12) // cols
                for c in range(cols):
                    if (r * 3 + c) % 7 == 5:
                        continue
                    col = prods[(r * cols + c) % len(prods)]
                    xx = 6 + c * cw
                    rect(d, xx + 1, y + 2, cw - 2, rh - 8, col)
                    rect(d, xx + 3, y + 4 + (c % 3) * 2, cw - 6, 3, shade(col, 1.3))
                    rect(d, xx + 3, y + rh - 11, cw - 6, 2, shade(col, 0.6))
            if title:
                rect(d, 0, 0, w, 11, shade(frame, 0.45))
                ctext(d, w, 2, title, title_fg, 1)
        return self.a.add(w, h, pal, paint)

    def wrap_slot(self, pal, bg, fg, text=None, band=None, w=64, h=32, sc=1):
        def paint(im):
            d = ImageDraw.Draw(im)
            fill(im, bg)
            if band is not None:
                rect(d, 0, h // 2 - 6, w, 12, band)
            if text:
                ctext(d, w, (h - 7 * sc) // 2, text, fg, sc)
        return self.a.add(w, h, pal, paint)


# ---------------------------------------------------------------- shared models + generic prop builders
def paint_domino(im):
    d = ImageDraw.Draw(im)
    d.rectangle([0, 0, 31, 31], fill=8)
    d.rectangle([2, 2, 29, 29], fill=9)
    d.rectangle([2, 15, 29, 16], fill=8)
    for (x, y) in ((10, 6), (18, 6), (10, 21), (14, 26), (18, 21)):
        d.rectangle([x, y, x + 3, y + 3], fill=0)


def add_domino(k):
    dom = k.slot(32, 32, 3, paint_domino, raw=True)
    white = k.slot(4, 4, 3, pfill(9), raw=True)
    m = k.model("domino")
    m_box(m, -36, 36, -11, 11, 0, 128, white, white, dom, dom)
    return m


def add_pad(k):
    """Domino-place pad.  Raw palette-3 indices: 0 = dark field, 1 = bright mark."""
    def paint(im):
        d = ImageDraw.Draw(im)
        fill(im, 0)
        rect(d, 0, 0, 64, 5, 1); rect(d, 0, 59, 64, 5, 1); rect(d, 0, 0, 5, 64, 1); rect(d, 59, 0, 5, 64, 1)
        for j in range(2):
            y = 14 + j * 16
            d.polygon([(18, y + 12), (32, y), (46, y + 12), (46, y + 6), (32, y - 6), (18, y + 6)], fill=1)
        ctext(d, 64, 48, "PLACE", 1)
    s = k.slot(64, 64, 3, paint, raw=True)
    dark = k.slot(4, 4, 3, pfill(0), raw=True)
    m = k.model("pad")
    m_box(m, -75, 75, -75, 75, 0, 4, dark, s)
    return m


def prop_shelf(k, name, w, d, h, pal, frame, prods, rows=4, cols=5, title=None, title_fg=(255, 255, 255)):
    s = k.shelf_slot(pal, frame, prods, rows, cols, title, title_fg)
    m = k.model(name)
    m_box(m, -w // 2, w // 2, -d // 2, d // 2, 0, h, k.solid(pal, frame), k.solid(pal, shade(frame, 0.75)), s, s)
    return m


def prop_sign(k, name, text, pal, bg, fg, border, w=340, h=88, post_h=170, post_rgb=(60, 60, 70), sc=2):
    s = k.label(200, 32, pal, bg, fg, text, border, sc)
    m = k.model(name)
    pr = k.solid(pal, post_rgb)
    m_box(m, -w // 2 + 14, -w // 2 + 38, -12, 12, 0, post_h, pr, pr)
    m_box(m, w // 2 - 38, w // 2 - 14, -12, 12, 0, post_h, pr, pr)
    m_box(m, -w // 2, w // 2, -8, 8, post_h, post_h + h, k.solid(pal, border or bg),
          k.solid(pal, shade(border or bg, 1.2)), s, s)
    return m


def prop_box(k, name, w, d, h, pal, bg, fg, text, border=None, top=None):
    s = k.label(96, 64, pal, bg, fg, text.split("|"), border)
    m = k.model(name)
    m_box(m, -w // 2, w // 2, -d // 2, d // 2, 0, h, k.solid(pal, shade(bg, 0.8)),
          k.solid(pal, top or shade(bg, 1.15)), s, s)
    return m


def prop_can(k, name, r, h, pal, bg, fg, text, band=None, top=None, n=8):
    s = k.wrap_slot(pal, bg, fg, text, band, 64, 32)
    m = k.model(name)
    m_cyl(m, 0, 0, r, 0, h, s, k.solid(pal, top or shade(bg, 0.85)), n)
    return m


def prop_cyl(k, name, r, h, pal, rgb, rgb_top=None, n=8):
    m = k.model(name)
    m_cyl(m, 0, 0, r, 0, h, k.solid(pal, rgb), k.solid(pal, rgb_top or shade(rgb, 1.15)), n)
    return m


def prop_stack(k, name, parts, pal):
    """parts: list of (w, d, h, y, rgb, text or None, fg)"""
    m = k.model(name)
    for i, (w, d, h, y, rgb, text, fg) in enumerate(parts):
        top = k.solid(pal, shade(rgb, 1.15))
        if text:
            fr = k.label(64, 64, pal, rgb, fg, text)
        else:
            fr = k.solid(pal, rgb)
        m_box(m, -w // 2, w // 2, -d // 2, d // 2, y, y + h, k.solid(pal, shade(rgb, 0.8)), top, fr, fr)
    return m


# ---------------------------------------------------------------- Stage 1: QUICK MART
PALS_QM = [
    [C(20,24,30),C(250,248,240),C(238,232,214),C(222,224,206),C(36,150,142),C(18,96,96),C(140,206,196),C(206,48,48),
     C(250,214,64),C(240,140,50),C(70,160,90),C(50,100,190),C(150,154,160),C(70,74,84),C(132,92,52),C(244,150,176)],
    [C(20,24,30),C(250,248,240),C(36,150,142),C(18,96,96),C(140,206,196),C(206,48,48),C(250,214,64),C(150,154,160),
     C(70,74,84),C(132,92,52),C(190,196,204),C(50,100,190),C(70,160,90),C(240,140,50),C(236,228,210),C(96,180,170)],
    [C(20,24,30),C(250,248,240),C(206,48,48),C(250,214,64),C(50,100,190),C(70,160,90),C(240,140,50),C(244,150,176),
     C(140,206,196),C(36,150,142),C(132,92,52),C(150,154,160),C(190,196,204),C(70,74,84),C(110,60,140),C(236,228,210)],
    [C(12,14,18),C(206,48,48),C(36,150,142),C(250,214,64),C(240,140,50),C(50,100,190),C(70,160,90),C(244,150,176),
     C(186,190,196),C(250,248,250),C(236,228,210),C(214,226,220),C(140,206,196),C(150,154,160),C(70,74,84),C(255,255,255)],
]


def theme_quickmart(k):
    a = k.a
    teal = C(36,150,142); dteal = C(18,96,96); red = C(206,48,48); yel = C(250,214,64)
    white = C(250,248,240); cream = C(238,232,214)

    def acc(im):
        d = ImageDraw.Draw(im); fill(im, teal)
        d.polygon([(16,4), (28,16), (16,28), (4,16)], fill=white)
        rect(d, 13, 13, 6, 6, red)
    # dark wood parquet room floor (the original stage 1's room around its boards), not a bright shop floor.
    # The room floor slots use PALS_QM palette 0/1, whose only wood tone is C(132,92,52); paint the planks in
    # that exact tone so the floor quantises to clean brown planks with black seams, not speckle.
    wood = C(132,92,52)
    tile = a.add(32, 32, 0, pwood(wood, wood, 4, True, False))
    accent = a.add(32, 32, 0, pwood(wood, wood, 4, False, False))
    kerb = a.add(32, 32, 0, pwood(wood, wood, 4, False, False))
    kerb_top = k.solid(0, C(20,24,30))

    prods = [red, yel, C(50,100,190), C(70,160,90), C(240,140,50), C(244,150,176), white, C(140,206,196), C(110,60,140)]
    prop_shelf(k, "shelf", 320, 80, 300, 1, teal, prods, 4, 5, "QUICK MART", white)
    prop_shelf(k, "shelf2", 320, 80, 300, 1, red, prods[::-1], 4, 5, "SNACKS", yel)

    def chill(im):
        d = ImageDraw.Draw(im); fill(im, white); rect(d, 0, 0, 96, 12, teal); ctext(d, 96, 2, "COLD DRINKS", white)
        rect(d, 8, 15, 80, 74, C(190,226,240))
        for c in range(4):
            for r in range(3):
                rect(d, 12 + c * 20, 20 + r * 23, 12, 17, [red, C(50,100,190), C(70,160,90), yel][(c + r) % 4])
        rect(d, 44, 15, 4, 74, shade(teal, 0.8)); rect(d, 86, 30, 3, 34, shade(teal, 0.5))
    cs = k.slot(96, 96, 1, chill)
    m = k.model("chiller")
    m_box(m, -130, 130, -45, 45, 0, 320, k.solid(1, white), k.solid(1, C(210,216,214)), cs, cs)

    csl = k.label(128, 32, 1, teal, white, "QUICK MART", white)
    m = k.model("counter")
    m_box(m, -180, 180, -60, 60, 0, 130, k.solid(1, shade(teal, 0.8)), k.solid(1, cream), csl, csl)
    prop_sign(k, "sign", "QUICK MART", 1, white, red, red, 360, 84, 180, shade(teal, 0.7))
    prop_box(k, "milk", 120, 60, 170, 1, white, C(50,100,190), "MILK", C(50,100,190), C(190,220,240))
    prop_box(k, "cereal", 130, 50, 180, 2, yel, red, "CRUNCH", red, C(250,230,140))
    prop_can(k, "soda", 48, 130, 2, red, white, "FIZZ", white, C(190,200,204))

    # SODA TOWER: six giant cans stacked 3-2-1
    m = k.model("g_sodatower")
    for (cx, y, col, nm) in ((-90, 0, red, "SODA"), (0, 0, C(50,100,190), "COLA"), (90, 0, yel, "FIZZ"),
                             (-45, 106, C(70,160,90), "LIME"), (45, 106, C(240,140,50), "ORANGE"), (0, 212, red, "SODA")):
        s = k.wrap_slot(2, col, white, nm, white)
        m_cyl(m, cx, 0, 40, y, y + 108, s, k.solid(2, C(200,206,210)))

    # REGISTER JACKPOT
    m = k.model("g_register")
    body = k.solid(1, C(150,154,160)); dark = k.solid(1, C(70,74,84))
    m_box(m, -120, 120, -70, 70, 0, 90, body, k.solid(1, C(190,196,204)),
          k.label(96, 32, 2, yel, red, "JACKPOT!"), dark)
    m_box(m, -70, 70, -40, 40, 90, 175, dark, dark, k.label(96, 48, 2, C(20,24,30), C(90,240,120), ["WIN", "9999"]), dark)

    # CART RUN
    def wire(im):
        d = ImageDraw.Draw(im); fill(im, C(190,196,204))
        for i in range(0, 96, 8):
            rect(d, i, 0, 2, 64, C(120,126,134)); rect(d, 0, i, 96, 2, C(120,126,134))
        rect(d, 18, 20, 60, 24, red); ctext(d, 96, 28, "MART", white)
    ws = k.slot(96, 64, 2, wire)
    m = k.model("g_cart")
    gray = k.solid(2, C(150,156,164)); dark2 = k.solid(2, C(60,64,72))
    m_box(m, -130, 130, -80, 80, 40, 180, gray, k.solid(2, C(200,206,214)), ws, ws)
    for wx in (-90, 90):
        for wz in (-55, 55):
            m_cyl(m, wx, wz, 22, 0, 26, dark2, dark2, 6)
    m_box(m, -130, -116, -80, -66, 180, 300, gray, gray)
    m_box(m, 116, 130, -80, -66, 180, 300, gray, gray)
    m_box(m, -130, 130, -80, -66, 296, 316, red, red)

    # SLUSHIE GEYSER
    m = k.model("g_slushie")
    m_box(m, -100, 100, -60, 60, 0, 100, k.solid(2, red), k.solid(2, red), k.label(96, 32, 2, white, red, "SLUSHIE"))

    def slush(im):
        d = ImageDraw.Draw(im); fill(im, C(50,100,190))
        for i in range(0, 64, 16):
            rect(d, i, 0, 8, 32, red)
        ctext(d, 64, 12, "SLUSH", white)
    ss = k.slot(64, 32, 2, slush)
    m_cyl(m, 0, 0, 74, 100, 270, ss, k.solid(2, C(190,226,240)))
    m_cyl(m, 0, 0, 40, 270, 300, k.solid(2, white), k.solid(2, white))
    m_cyl(m, 110, 20, 26, 0, 80, k.solid(2, white), k.solid(2, white), 6)

    # FIREWORKS
    m = k.model("g_fireworks")
    m_box(m, -130, 130, -60, 60, 0, 80, k.solid(2, C(50,100,190)), k.solid(2, red),
          k.label(160, 32, 2, C(30,30,60), yel, "FIREWORKS", yel, 2), None)
    cols = [red, yel, C(70,160,90), C(50,100,190), C(244,150,176)]
    for i, col in enumerate(cols):
        x = -96 + i * 48
        s = k.wrap_slot(2, col, white, None, white)
        m_cyl(m, x, 0, 13, 80, 240 + (i % 2) * 20, s, k.solid(2, col), 6)
        m_cyl(m, x, 0, 8, 240 + (i % 2) * 20, 268 + (i % 2) * 20, k.solid(2, white), k.solid(2, white), 6)

    # ICE CREAM FREEZE
    m = k.model("g_icecream")
    m_box(m, -140, 140, -70, 70, 0, 130, k.solid(2, white), k.solid(2, C(190,226,240)),
          k.label(128, 48, 2, white, C(50,100,190), ["ICE CREAM", "FREEZE"], C(50,100,190), 2))
    m_box(m, -120, 120, -50, 50, 130, 150, k.solid(2, C(140,206,196)), k.solid(2, C(190,226,240)), k.solid(2, C(140,206,196)))

    # BARCODE SCAN
    m = k.model("g_scan")
    m_box(m, -70, 70, -70, 70, 0, 16, k.solid(1, C(150,154,160)), k.solid(1, C(190,196,204)))
    m_box(m, -30, 30, -24, 24, 16, 240, k.solid(1, C(150,154,160)), k.solid(1, C(70,74,84)))
    m_box(m, -60, 60, -50, -16, 200, 270, k.solid(1, C(70,74,84)), k.solid(1, C(70,74,84)),
          k.label(96, 32, 2, C(20,24,30), C(250,60,60), "SCAN"), k.solid(1, C(70,74,84)))

    # PRODUCE STAND: four fruit bins on a wooden stall
    m = k.model("produce")
    wood = k.solid(1, C(132,92,52))
    m_box(m, -150, 150, -80, 80, 0, 80, wood, k.solid(1, cream),
          k.label(128, 32, 1, teal, white, "FRESH", white, 2), wood)
    for i, col in enumerate((red, C(70,160,90), yel, C(240,140,50))):
        m_box(m, -145 + i * 72, -75 + i * 72, -62, 62, 80, 124,
              k.solid(2, shade(col, 0.78)), k.solid(2, shade(col, 1.18)))
        m_box(m, -132 + i * 72, -104 + i * 72, -46, 46, 124, 140,
              k.solid(2, shade(col, 1.05)), k.solid(2, shade(col, 1.3)))

    # BASKET STACK: nested wire shopping baskets with handles
    m = k.model("basket")
    for i, y in enumerate((0, 62)):
        m_box(m, -92 + i * 10, 92 - i * 10, -64 + i * 8, 64 - i * 8, y, y + 62,
              k.solid(2, C(40, 70, 82)), k.solid(2, C(22, 34, 44)), k.solid(2, C(58, 96, 108)), k.solid(2, C(40, 70, 82)))
        for hx in (-92 + i * 10, 92 - i * 10 - 8):
            m_box(m, hx, hx + 8, -58, -50, y + 40, y + 86, k.solid(2, red), k.solid(2, red))

    # CHEST FREEZER: white cabinet with two cold glass lids
    m = k.model("freezer")
    m_box(m, -175, 175, -85, 85, 0, 112, k.solid(1, white), k.solid(1, C(190, 226, 240)),
          k.label(160, 32, 1, teal, white, "ICE CREAM", white, 1), k.solid(1, white))
    for lx in (-168, 6):
        m_box(m, lx, lx + 162, -74, 74, 112, 122, k.solid(2, C(170, 220, 240)), k.solid(2, C(210, 240, 250)))
    m_box(m, -178, 178, -88, -80, 10, 36, k.solid(1, red), k.solid(1, red))

    # SALE POSTER BOARD: tall standing yellow board for the seasonal aisle
    prop_sign(k, "poster", "SALE", 2, yel, red, red, 280, 140, 50, C(70, 74, 84), 2)

    return {
        "floor": (tile, accent, kerb, kerb_top),
        "floor_dim": (0.90, 0.86),
        "floor_flat": True,
        "scenery": ["shelf", "shelf2", "chiller", "counter", "sign", "milk", "cereal", "soda",
                    "produce", "basket", "freezer", "poster"],
        "gad": {"SODA TOWER": "g_sodatower", "REGISTER JACKPOT": "g_register", "CART RUN": "g_cart",
                "SLUSHIE GEYSER": "g_slushie", "FIREWORKS": "g_fireworks", "ICE CREAM FREEZE": "g_icecream",
                "BARCODE SCAN": "g_scan"},
    }


# ---------------------------------------------------------------- Stage 2: TOY STORE
PALS_TOY = [
    [C(24,18,14),C(250,248,240),C(232,204,156),C(214,180,126),C(214,64,64),C(52,100,200),C(250,214,60),C(70,160,90),
     C(240,140,50),C(60,170,170),C(150,80,180),C(244,150,176),C(150,104,60),C(96,64,36),C(150,154,160),C(70,74,84)],
    [C(24,18,14),C(250,248,240),C(214,64,64),C(52,100,200),C(250,214,60),C(232,204,156),C(214,180,126),C(150,104,60),
     C(96,64,36),C(70,160,90),C(240,140,50),C(60,170,170),C(150,154,160),C(70,74,84),C(150,80,180),C(244,150,176)],
    [C(24,18,14),C(250,248,240),C(214,64,64),C(52,100,200),C(250,214,60),C(70,160,90),C(240,140,50),C(244,150,176),
     C(150,80,180),C(60,170,170),C(120,200,236),C(232,204,156),C(150,104,60),C(190,196,204),C(170,220,70),C(170,40,60)],
    [C(12,12,16),C(214,64,64),C(250,214,60),C(52,100,200),C(70,160,90),C(240,140,50),C(150,80,180),C(244,150,176),
     C(186,186,190),C(250,248,250),C(232,204,156),C(60,170,170),C(120,200,236),C(150,104,60),C(70,74,84),C(255,255,255)],
]


def theme_toystore(k):
    a = k.a
    red = C(214,64,64); blue = C(52,100,200); yel = C(250,214,60); green = C(70,160,90)
    white = C(250,248,240); wood = C(232,204,156); dwood = C(150,104,60)
    tile = a.add(32, 32, 0, pplanks(wood, C(214,180,126), 4, True))

    def acc(im):
        d = ImageDraw.Draw(im); fill(im, blue)
        rect(d, 2, 2, 13, 13, red); rect(d, 17, 2, 13, 13, yel); rect(d, 2, 17, 13, 13, yel); rect(d, 17, 17, 13, 13, red)
        ctext(d, 32, 12, "T", white, 1)
    accent = a.add(32, 32, 0, acc)
    kerb = a.add(32, 32, 0, pstripes(red, white, 4, True))
    kerb_top = k.solid(0, blue)

    prods = [red, blue, yel, green, C(240,140,50), C(244,150,176), C(150,80,180), C(60,170,170), white]
    prop_shelf(k, "shelf", 320, 80, 300, 1, red, prods, 4, 5, "TOYS", white)
    prop_shelf(k, "shelf2", 320, 80, 300, 1, blue, prods[3:] + prods[:3], 4, 5, "GAMES", yel)
    prop_stack(k, "blocks", [(110, 110, 100, 0, red, "T", white), (110, 110, 100, 100, yel, "O", red),
                             (110, 110, 100, 200, blue, "Y", white)], 1)
    # teddy bear
    m = k.model("teddy"); brown = C(150,104,60); tan = C(232,204,156)
    m_box(m, -90, 90, -60, 60, 0, 120, k.solid(2, brown), k.solid(2, brown))
    m_box(m, -70, 70, -50, 50, 120, 230, k.solid(2, brown), k.solid(2, brown),
          k.label(64, 64, 2, brown, C(24,18,14), ["TEDDY"], tan), k.solid(2, brown))
    for sx in (-1, 1):
        m_box(m, sx * 90 - (20 if sx < 0 else 0), sx * 90 + (20 if sx > 0 else 0), -30, 30, 130, 220, k.solid(2, brown), k.solid(2, brown))
        m_box(m, sx * 48 - 16, sx * 48 + 16, -25, 25, 230, 262, k.solid(2, tan), k.solid(2, tan))
    # beach-style ball
    def ballpaint(im):
        d = ImageDraw.Draw(im); fill(im, yel)
        for i in range(0, 64, 16):
            rect(d, i, 0, 8, 32, red if (i // 16) % 2 else blue)
            rect(d, i + 8, 0, 8, 32, white)
    bs = k.slot(64, 32, 2, ballpaint)
    m = k.model("ball"); m_cyl(m, 0, 0, 82, 0, 150, bs, k.solid(2, white))
    # robot
    m = k.model("robot"); steel = C(150,154,160); dark = C(70,74,84)
    m_box(m, -60, 60, -40, 40, 30, 140, k.solid(2, C(120,200,236)), k.solid(2, steel), k.label(64, 48, 2, C(120,200,236), C(24,18,14), ["BEEP"], dark), k.solid(2, C(120,200,236)))
    m_box(m, -45, 45, -32, 32, 140, 205, k.solid(2, steel), k.solid(2, steel), k.label(64, 32, 2, steel, red, "EYES"), k.solid(2, steel))
    for sx in (-1, 1):
        m_box(m, sx * 38 - 16, sx * 38 + 16, -22, 22, 0, 30, k.solid(2, dark), k.solid(2, dark))
    m_box(m, 60, 80, -8, 8, 100, 160, k.solid(2, yel), k.solid(2, yel))
    m_box(m, 80, 100, -20, 20, 110, 150, k.solid(2, yel), k.solid(2, yel))
    # toy box
    prop_box(k, "toybox", 240, 160, 110, 1, red, yel, "TOYS", yel, C(214,64,64))
    prop_sign(k, "sign", "TOY STORE", 1, white, red, red, 340, 88, 180, dwood)

    # JACK-IN-THE-BOX
    def stripes64(c1, c2):
        return pstripes(c1, c2, 8, False)
    js = k.slot(96, 96, 2, lambda im: (fill(im, yel), [rect(ImageDraw.Draw(im), i, 0, 6, 96, red) for i in range(0, 96, 16)],
                                         ctext(ImageDraw.Draw(im), 96, 40, "JACK", blue, 2), ctext(ImageDraw.Draw(im), 96, 62, "IN THE BOX", blue, 1)))
    m = k.model("g_jack")
    m_box(m, -90, 90, -90, 90, 0, 150, k.solid(2, red), k.solid(2, yel), js, js)
    m_box(m, -90, 90, -90, 90, 150, 170, k.solid(2, blue), k.solid(2, blue))
    m_cyl(m, 0, 0, 14, 170, 235, k.solid(2, steel), k.solid(2, steel), 6)
    m_box(m, -45, 45, -35, 35, 235, 315, k.solid(2, C(244,150,176)), k.solid(2, yel), k.label(64, 64, 2, C(244,150,176), blue, ["POP!"], blue), k.solid(2, C(244,150,176)))

    # WIND-UP ROBOTS: three little robots in a row
    m = k.model("g_robots")
    for i, col in enumerate((red, blue, green)):
        x = -110 + i * 110
        m_box(m, x - 36, x + 36, -30, 30, 0, 75, k.solid(2, col), k.solid(2, steel), k.label(64, 32, 2, col, white, "WIND"), k.solid(2, col))
        m_box(m, x - 28, x + 28, -24, 24, 75, 125, k.solid(2, steel), k.solid(2, steel), k.solid(2, yel), k.solid(2, steel))
        m_box(m, x - 6, x + 6, -6, 6, 125, 155, k.solid(2, yel), k.solid(2, yel))

    # TRAIN SET
    m = k.model("g_train")
    m_box(m, -150, 150, -60, 60, 0, 24, k.solid(2, dwood), k.solid(2, dwood))
    m_box(m, -130, 40, -44, 44, 24, 110, k.solid(2, C(170,40,60)), k.solid(2, red), k.label(64, 32, 2, C(170,40,60), yel, "TRAIN"), k.solid(2, C(170,40,60)))
    m_box(m, 40, 130, -44, 44, 24, 160, k.solid(2, red), k.solid(2, red), k.label(64, 32, 2, red, white, "STEAM"), k.solid(2, red))
    m_cyl(m, 80, 0, 18, 160, 205, k.solid(2, dark), k.solid(2, dark), 6)
    for wx in (-95, -35, 85):
        for wz in (-48, 48):
            m_cyl(m, wx, wz, 26, 0, 24, k.solid(2, dark), k.solid(2, dark), 6)
    for sx in (0, 1):
        m_box(m, -150, 150, (-52 if sx else 44), (-44 if sx else 52), 24, 34, k.solid(2, steel), k.solid(2, steel))

    # BLOCK TOWER: five lettered cubes
    m = k.model("g_tower")
    for i, (ch, col, fg) in enumerate((("B", red, white), ("L", yel, red), ("O", blue, white), ("C", green, white), ("K", C(240,140,50), white))):
        s = k.label(64, 64, 2, col, fg, ch, None, 3)
        m_box(m, -55, 55, -55, 55, i * 100, i * 100 + 96, k.solid(2, shade(col, 0.8)), k.solid(2, shade(col, 1.15)), s, s)

    # ROCKING HORSE
    m = k.model("g_horse")
    m_box(m, -140, 140, -40, 40, 0, 24, k.solid(2, dwood), k.solid(2, wood))
    m_box(m, -110, 90, -30, 30, 110, 200, k.solid(2, C(150,104,60)), k.solid(2, C(150,104,60)))
    m_box(m, 60, 130, -26, 26, 180, 270, k.solid(2, C(150,104,60)), k.solid(2, C(150,104,60)), k.label(64, 64, 2, C(150,104,60), white, ["HORSE"], dwood), k.solid(2, C(150,104,60)))
    for x in (-80, 60):
        for zz in (-24, 24):
            m_box(m, x - 10, x + 10, zz - 6, zz + 6, 24, 115, k.solid(2, dwood), k.solid(2, dwood))
    m_box(m, -130, -100, -20, 20, 150, 190, k.solid(2, C(150,104,60)), k.solid(2, C(150,104,60)))

    # TEDDY TOSS
    m = k.model("g_teddy")
    m_box(m, -150, 150, -70, 70, 0, 40, k.solid(2, dwood), k.solid(2, wood), k.label(64, 32, 2, dwood, yel, "TOSS"), k.solid(2, dwood))
    for x in (-110, 110):
        m_box(m, x - 16, x + 16, -50, 50, 40, 130, k.solid(2, wood), k.solid(2, wood))
    m_box(m, -140, 140, -20, 20, 120, 146, k.solid(2, red), k.solid(2, red))
    m_box(m, 50, 150, -36, 36, 146, 226, k.solid(2, C(150,104,60)), k.solid(2, C(150,104,60)), k.label(64, 64, 2, C(150,104,60), white, ["TEDDY"]), k.solid(2, C(150,104,60)))

    # YO-YO
    m = k.model("g_yoyo")
    s = k.wrap_slot(2, red, white, "YO-YO", yel)
    m_cyl(m, 0, 0, 78, 0, 26, s, k.solid(2, yel), 8)
    m_cyl(m, 0, 0, 78, 58, 84, s, k.solid(2, yel), 8)
    m_cyl(m, 0, 0, 20, 24, 60, k.solid(2, steel), k.solid(2, steel), 6)
    m_box(m, -70, 70, -70, 70, 84, 104, k.solid(2, yel), k.solid(2, yel))
    m_box(m, -8, 8, -8, 8, 104, 300, k.solid(2, white), k.solid(2, white))

    # SPINNING TOP (Toy Store branch trick)
    def toppaint(im):
        d = ImageDraw.Draw(im); fill(im, red)
        for i in range(0, 64, 16):
            rect(d, i, 0, 8, 32, yel); rect(d, i + 8, 0, 8, 32, blue)
        ctext(d, 64, 12, "TOP", white)
    ts = k.slot(64, 32, 2, toppaint)
    m = k.model("g_top")
    m_cyl(m, 0, 0, 30, 0, 40, k.solid(2, yel), k.solid(2, yel), 8)
    m_cyl(m, 0, 0, 78, 40, 120, ts, k.solid(2, yel), 8)
    m_cyl(m, 0, 0, 40, 120, 150, k.solid(2, blue), k.solid(2, blue), 8)
    m_cyl(m, 0, 0, 10, 150, 215, k.solid(2, steel), k.solid(2, steel), 6)

    return {
        "floor": (tile, accent, kerb, kerb_top),
        "floor_dim": (0.72, 0.58),
        "scenery": ["shelf", "shelf2", "blocks", "teddy", "ball", "robot", "toybox", "sign"],
        "gad": {"JACK IN THE BOX": "g_jack", "WIND-UP ROBOTS": "g_robots", "TRAIN SET": "g_train",
                "BLOCK TOWER": "g_tower", "ROCKING HORSE": "g_horse", "TEDDY TOSS": "g_teddy",
                "YO-YO": "g_yoyo", "SPINNING TOP": "g_top"},
    }


# ---------------------------------------------------------------- Stage 3: DINER KITCHEN
PALS_DINE = [
    [C(24,16,14),C(250,246,236),C(244,228,196),C(200,52,52),C(44,160,160),C(250,200,70),C(240,140,150),C(186,196,204),
     C(90,100,112),C(120,76,44),C(70,44,28),C(80,168,96),C(240,132,50),C(60,110,190),C(224,226,228),C(150,154,160)],
    [C(24,16,14),C(250,246,236),C(200,52,52),C(44,160,160),C(186,196,204),C(90,100,112),C(244,228,196),C(120,76,44),
     C(70,44,28),C(250,200,70),C(80,168,96),C(60,110,190),C(240,132,50),C(224,226,228),C(150,154,160),C(240,140,150)],
    [C(24,16,14),C(250,246,236),C(252,214,80),C(220,60,50),C(204,96,72),C(110,190,80),C(216,152,72),C(250,200,60),
     C(230,70,50),C(186,196,204),C(120,76,44),C(240,132,50),C(244,228,196),C(240,140,150),C(70,44,28),C(250,246,236)],
    [C(12,10,10),C(200,52,52),C(44,160,160),C(250,200,70),C(240,132,50),C(80,168,96),C(60,110,190),C(240,140,150),
     C(186,196,204),C(250,248,244),C(244,228,196),C(224,226,228),C(120,76,44),C(150,154,160),C(90,100,112),C(255,255,255)],
]


def theme_diner(k):
    a = k.a
    red = C(200,52,52); teal = C(44,160,160); yel = C(250,200,70); white = C(250,246,236); cream = C(244,228,196)
    steel = C(186,196,204); dsteel = C(90,100,112); brown = C(120,76,44); dbrown = C(70,44,28)
    green = C(80,168,96); pink = C(240,140,150); orange = C(240,132,50)
    tile = a.add(32, 32, 0, pchecker(cream, red, 4))

    def acc(im):
        d = ImageDraw.Draw(im); fill(im, teal); rect(d, 3, 3, 26, 26, C(70,180,176)); ctext(d, 32, 12, "24H", white)
    accent = a.add(32, 32, 0, acc)
    kerb = a.add(32, 32, 0, pstripes(red, white, 4, True)); kerb_top = k.solid(0, dsteel)

    food = [red, green, yel, orange, pink, C(252,214,80), brown, cream, white]
    prop_shelf(k, "shelf", 300, 80, 300, 1, teal, food, 4, 5, "POTS", white)
    prop_shelf(k, "shelf2", 300, 80, 300, 1, brown, food[::-1], 4, 5, "PLATES", yel)

    m = k.model("counter")
    m_box(m, -300, 300, -70, 70, 0, 110, k.solid(1, brown), k.solid(1, cream), k.label(160, 32, 1, red, white, "DINER", white, 2), k.solid(1, brown))
    m = k.model("stove")
    m_box(m, -140, 140, -80, 80, 0, 110, k.solid(2, steel), k.solid(2, C(60,64,70)), k.label(120, 32, 2, dsteel, white, "STOVE", None, 2), k.solid(2, steel))
    for bx in (-65, 65):
        m_cyl(m, bx, 0, 42, 110, 124, k.solid(2, C(40,40,46)), k.solid(2, C(40,40,46)))
        m_cyl(m, bx, 0, 30, 124, 132, k.solid(2, orange), k.solid(2, orange))
    m = k.model("fridge")
    m_box(m, -100, 100, -60, 60, 0, 380, k.solid(1, white), k.solid(1, steel), k.label(128, 96, 2, white, red, ["FRIDGE", "KEEP", "COLD"], teal), k.solid(1, white))
    m_box(m, 86, 104, -66, -56, 60, 200, k.solid(1, steel), k.solid(1, steel))
    prop_can(k, "ketchup", 56, 200, 2, red, white, "KETCHUP", white, C(230,230,230))
    prop_box(k, "chefbox", 150, 70, 190, 1, cream, red, "CHEF", teal, C(250,238,214))
    prop_sign(k, "sign", "DINER KITCHEN", 1, white, red, red, 360, 88, 180, dsteel)

    # TOASTER POP
    m = k.model("g_toaster")
    m_box(m, -130, 130, -70, 70, 0, 130, k.solid(2, steel), k.solid(2, C(60,64,70)),
          k.label(128, 48, 2, steel, red, ["TOASTER", "POP!"], None, 2), k.solid(2, steel))
    for tx in (-60, 60):
        m_box(m, tx - 40, tx + 40, -8, 8, 130, 210, k.solid(2, C(216,152,72)), k.solid(2, C(250,214,120)), k.solid(2, C(216,152,72)))
    m_box(m, -140, 140, -70, -56, 0, 12, k.solid(2, C(60,64,70)), k.solid(2, C(60,64,70)))

    # KETTLE WHISTLE
    m = k.model("g_kettle")
    s = k.wrap_slot(2, red, white, "KETTLE", white, 64, 32)
    m_cyl(m, 0, 0, 110, 0, 150, s, k.solid(2, steel))
    m_cyl(m, 0, 0, 50, 150, 210, k.solid(2, steel), k.solid(2, white))
    m_box(m, 80, 190, -18, 18, 90, 150, k.solid(2, steel), k.solid(2, steel))
    m_box(m, 190, 214, -14, 14, 120, 160, k.solid(2, white), k.solid(2, white))
    m_cyl(m, 0, 0, 8, 210, 236, k.solid(2, white), k.solid(2, white), 6)

    # PANCAKE FLIP
    m = k.model("g_pancake")
    s = k.wrap_slot(2, C(216,152,72), C(250,220,140), "PANCAKE", C(250,200,60), 64, 32)
    for i in range(4):
        m_cyl(m, 0, 0, 120 - i * 6, i * 26, i * 26 + 24, s, k.solid(2, C(216,152,72)))
    m_box(m, -30, 30, -30, 30, 106, 122, k.solid(2, yel), k.solid(2, yel))
    m_cyl(m, 0, 0, 150, 0, 14, k.solid(2, white), k.solid(2, white))

    # PLATE STACK
    m = k.model("g_plates")
    s = k.wrap_slot(2, white, red, "PLATES", red, 64, 32)
    for i in range(6):
        m_cyl(m, 0, 0, 110, i * 26, i * 26 + 22, s, k.solid(2, i % 2 and cream or white))
    m_cyl(m, 0, 0, 60, 158, 172, k.solid(2, red), k.solid(2, red))

    # KETCHUP SQUIRT
    m = k.model("g_ketchup")
    m_box(m, -110, 110, -70, 70, 0, 30, k.solid(2, steel), k.solid(2, C(60,64,70)))
    s = k.wrap_slot(2, red, white, "KETCHUP", white, 64, 32)
    m_cyl(m, 0, 0, 66, 20, 250, s, k.solid(2, red))
    m_cyl(m, 0, 0, 30, 250, 300, k.solid(2, C(230,230,230)), k.solid(2, white))
    m_cyl(m, 0, 0, 12, 300, 330, k.solid(2, red), k.solid(2, red), 6)

    # FRIDGE DOOR
    m = k.model("g_fridge")
    m_box(m, -160, 160, -60, 60, 0, 360, k.solid(1, white), k.solid(1, steel),
          k.label(128, 96, 2, white, C(60,110,190), ["FRIDGE", "DOOR"], teal), k.solid(1, white))
    m_box(m, -150, 150, -70, -60, 180, 192, k.solid(1, steel), k.solid(1, steel))
    m_box(m, 120, 146, -84, -60, 60, 220, k.solid(1, steel), k.solid(1, steel))

    # BLENDER SPIN
    m = k.model("g_blender")
    m_box(m, -100, 100, -80, 80, 0, 120, k.solid(2, steel), k.solid(2, C(60,64,70)),
          k.label(128, 48, 2, steel, red, ["BLENDER", "GO"], None, 2), k.solid(2, steel))
    s = k.wrap_slot(2, C(160,220,240), red, "BLEND", C(230,70,60), 64, 32)
    m_cyl(m, 0, 0, 70, 120, 290, s, k.solid(2, white))
    m_box(m, -80, 80, -80, 80, 290, 310, k.solid(2, red), k.solid(2, red))
    m_cyl(m, 0, 0, 14, 310, 330, k.solid(2, red), k.solid(2, red), 6)

    # MOP BUCKET
    m = k.model("g_mop")
    s = k.wrap_slot(2, C(60,110,190), white, "MOP", white, 64, 32)
    m_cyl(m, 0, 0, 110, 0, 130, s, k.solid(2, C(40,80,150)))
    m_cyl(m, 0, 0, 96, 130, 136, k.solid(2, C(120,190,230)), k.solid(2, C(120,190,230)))
    m_box(m, 40, 64, -12, 12, 130, 330, k.solid(2, brown), k.solid(2, brown))
    m_cyl(m, 52, 0, 34, 0, 90, k.solid(2, cream), k.solid(2, cream), 8)

    # EGG CRACK
    m = k.model("g_egg")
    m_cyl(m, 0, 0, 140, 0, 20, k.solid(2, white), k.solid(2, white))
    m_cyl(m, 0, 0, 110, 20, 34, k.solid(2, C(250,250,246)), k.solid(2, C(250,250,246)))
    m_cyl(m, 0, 0, 45, 30, 58, k.solid(2, C(252,200,40)), k.solid(2, C(250,214,90)))
    m_cyl(m, 110, 20, 36, 34, 62, k.solid(2, white), k.solid(2, white), 6)
    m_cyl(m, -110, 20, 30, 34, 60, k.solid(2, cream), k.solid(2, cream), 6)

    return {
        "floor": (tile, accent, kerb, kerb_top),
        "floor_dim": (0.66, 0.54),
        "scenery": ["counter", "shelf", "shelf2", "stove", "fridge", "ketchup", "chefbox", "sign"],
        "gad": {"TOASTER POP": "g_toaster", "KETTLE WHISTLE": "g_kettle", "PANCAKE FLIP": "g_pancake",
                "PLATE STACK": "g_plates", "KETCHUP SQUIRT": "g_ketchup", "FRIDGE DOOR": "g_fridge",
                "BLENDER SPIN": "g_blender", "MOP BUCKET": "g_mop", "EGG CRACK": "g_egg"},
    }


# ---------------------------------------------------------------- Stage 4: VIDEO ARCADE
PALS_ARC = [
    [C(10,8,20),C(250,250,255),C(236,60,180),C(60,220,230),C(120,60,200),C(250,220,60),C(50,90,220),C(60,220,120),
     C(250,120,170),C(250,140,40),C(30,26,70),C(60,40,110),C(150,154,170),C(60,60,80),C(160,240,240),C(230,50,60)],
    [C(10,8,20),C(250,250,255),C(236,60,180),C(60,220,230),C(120,60,200),C(250,220,60),C(50,90,220),C(60,220,120),
     C(30,26,70),C(60,40,110),C(150,154,170),C(60,60,80),C(230,50,60),C(250,140,40),C(160,240,240),C(250,120,170)],
    [C(10,8,20),C(60,240,120),C(60,220,230),C(250,220,60),C(236,60,180),C(250,250,255),C(50,90,220),C(230,50,60),
     C(250,140,40),C(120,60,200),C(160,240,240),C(250,120,170),C(150,154,170),C(60,60,80),C(60,40,110),C(250,250,255)],
    [C(8,8,16),C(236,60,180),C(60,220,230),C(250,220,60),C(60,220,120),C(120,60,200),C(50,90,220),C(230,50,60),
     C(250,250,255),C(160,240,240),C(250,140,40),C(250,120,170),C(60,40,110),C(60,60,80),C(150,154,170),C(255,255,255)],
]


def theme_arcade(k):
    a = k.a
    dark = C(30,26,70); mid = C(60,40,110); mag = C(236,60,180); cyan = C(60,220,230); yel = C(250,220,60)
    pur = C(120,60,200); blue = C(50,90,220); grn = C(60,220,120); red = C(230,50,60); white = C(250,250,255)
    pink = C(250,120,170); org = C(250,140,40); dgrey = C(60,60,80); grey = C(150,154,170)

    def tilef(im):
        d = ImageDraw.Draw(im); fill(im, dark)
        rect(d, 0, 0, 32, 1, cyan); rect(d, 0, 0, 1, 32, cyan); rect(d, 0, 31, 32, 1, cyan)
        rect(d, 15, 0, 2, 32, C(60,40,110)); rect(d, 0, 15, 32, 2, C(60,40,110))

    def accf(im):
        d = ImageDraw.Draw(im); fill(im, mid)
        d.polygon([(16,3), (20,12), (29,12), (22,18), (25,28), (16,22), (7,28), (10,18), (3,12), (12,12)], fill=yel)
    tile = a.add(32, 32, 0, tilef); accent = a.add(32, 32, 0, accf)
    kerb = a.add(32, 32, 0, pstripes(mag, cyan, 4, True)); kerb_top = k.solid(0, cyan)

    def screen(text, bg):
        return k.label(48, 48, 2, C(8,8,16), bg if isinstance(bg, tuple) else grn, text, None, 1)

    def cab(name, body, scr, scr_col, title, title_col):
        m = k.model(name); b = k.solid(1, body); d = k.solid(1, C(20,20,30))
        m_box(m, -90, 90, -70, 70, 0, 80, b, d)
        m_box(m, -90, 90, -70, 70, 80, 240, b, b, k.label(96, 64, 2, C(8,8,16), scr_col, scr, None, 2), b)
        m_box(m, -96, 96, -80, -66, 96, 190, d, d)
        m_box(m, -94, 94, -82, -62, 228, 262, k.solid(1, shade(body, 0.8)), k.solid(1, shade(body, 0.8)), k.label(96, 32, 2, shade(body, 0.55), title_col, title, None, 2), d)
        m_box(m, -96, 96, -84, -62, 70, 82, d, d)
        m_cyl(m, -40, -74, 10, 82, 100, k.solid(2, red), k.solid(2, red), 6)
        m_cyl(m, 10, -74, 10, 82, 100, k.solid(2, yel), k.solid(2, yel), 6)
        m_cyl(m, 54, -74, 10, 82, 100, k.solid(2, grn), k.solid(2, grn), 6)
        return m
    cab("cabinet", mag, "PLAY", grn, "ARCADE", yel)
    cab("cabinet2", blue, "HIGH", yel, "NEON 84", cyan)
    cab("cabinet3", pur, "WIN", cyan, "LASER", pink)
    prop_sign(k, "sign", "VIDEO ARCADE", 1, white, mag, cyan, 360, 88, 180, dgrey, 2)
    prop_box(k, "token", 130, 130, 130, 2, yel, C(80,60,10), "TOKEN", C(250,170,40), C(250,240,160))
    m = k.model("dance")
    m_box(m, -170, 170, -170, 170, 0, 24, k.solid(2, dgrey), k.label(128, 128, 2, mid, cyan, ["DANCE", "DANCE"], mag, 2), k.solid(2, dgrey))
    m_cyl(m, 0, 0, 120, 24, 34, k.solid(2, mid), k.solid(2, mag))
    m = k.model("claw")
    m_box(m, -120, 120, -90, 90, 0, 140, k.solid(1, red), k.solid(1, dark), k.label(96, 32, 2, red, yel, "CLAW", None, 2), k.solid(1, red))
    m_box(m, -110, 110, -80, 80, 140, 330, k.solid(2, C(160,240,240)), k.solid(2, red), k.solid(2, C(160,240,240)), k.solid(2, C(160,240,240)))
    m_box(m, -20, 20, -80, -70, 320, 340, k.solid(2, grey), k.solid(2, grey))
    for px, col in ((-70, yel), (0, pink), (70, grn)):
        m_box(m, px - 20, px + 20, -50, -10, 140, 180, k.solid(2, col), k.solid(2, col))

    # PINBALL FLIPPER
    m = k.model("g_flipper")
    m_box(m, -170, 170, -80, 80, 0, 70, k.solid(1, blue), k.solid(1, dark), k.label(128, 32, 2, dark, cyan, "PINBALL", None, 2), k.solid(1, blue))
    m_box(m, -170, 170, -80, 80, 70, 100, k.solid(2, C(160,240,240)), k.solid(2, C(160,240,240)), k.label(128, 48, 2, C(160,240,240), red, ["FLIP", "FLIP"], None, 2), k.solid(2, C(160,240,240)))
    m_box(m, -130, -20, 50, 66, 30, 60, k.solid(2, white), k.solid(2, white))
    m_box(m, 20, 130, 50, 66, 30, 60, k.solid(2, white), k.solid(2, white))
    m_cyl(m, 0, -40, 22, 100, 122, k.solid(2, yel), k.solid(2, yel), 6)

    # CLAW MACHINE
    m = k.model("g_claw")
    m_box(m, -130, 130, -90, 90, 0, 150, k.solid(1, mag), k.solid(1, dark), k.label(96, 48, 2, mag, yel, ["CLAW", "WIN"], cyan, 2), k.solid(1, mag))
    m_box(m, -120, 120, -80, 80, 150, 340, k.solid(2, C(160,240,240)), k.solid(2, yel), k.solid(2, C(160,240,240)), k.solid(2, C(160,240,240)))
    m_box(m, -12, 12, -84, -66, 320, 350, k.solid(2, grey), k.solid(2, grey))
    m_box(m, -40, -12, -84, -70, 270, 320, k.solid(2, grey), k.solid(2, grey))
    m_box(m, 12, 40, -84, -70, 270, 320, k.solid(2, grey), k.solid(2, grey))
    for i, col in enumerate((yel, red, grn, pink)):
        m_box(m, -90 + i * 50, -60 + i * 50, -50, -16, 150, 184, k.solid(2, col), k.solid(2, col))

    # DANCE PAD
    m = k.model("g_dance")
    m_box(m, -180, 180, -180, 180, 0, 26, k.solid(2, dgrey), k.solid(2, mid), k.solid(2, dgrey))
    for (px, pz, col) in ((0, -90, mag), (0, 90, cyan), (-90, 0, yel), (90, 0, grn)):
        m_box(m, px - 44, px + 44, pz - 44, pz + 44, 26, 34, k.solid(2, col), k.solid(2, col))
    m_box(m, -40, 40, -40, 40, 26, 36, k.solid(2, white), k.solid(2, white))

    # AIR HOCKEY
    m = k.model("g_hockey")
    m_box(m, -180, 180, -100, 100, 0, 40, k.solid(1, blue), k.solid(1, blue))
    for px in (-150, 150):
        m_box(m, px - 16, px + 16, -90, 90, 40, 130, k.solid(1, mag), k.solid(1, mag))
    m_box(m, -180, 180, -110, 110, 120, 150, k.solid(2, C(250,250,255)), k.label(128, 64, 2, white, blue, ["AIR", "HOCKEY"], mag, 2), k.solid(2, white), k.solid(2, white))
    m_box(m, -180, 180, -114, 114, 30, 120, k.solid(1, dark), k.solid(1, dark))

    # WHACK-A-MOLE
    m = k.model("g_mole")
    m_box(m, -170, 170, -90, 90, 0, 140, k.solid(1, grn), k.solid(1, C(70,140,80)), k.label(128, 32, 1, grn, yel, "WHACK-A-MOLE", None, 2), k.solid(1, grn))
    for i, px in enumerate((-110, 0, 110)):
        m_cyl(m, px, 0, 44, 140, 146, k.solid(2, C(20,20,30)), k.solid(2, C(20,20,30)))
        m_cyl(m, px, 0, 34, 140, 190 + (i % 2) * 20, k.solid(2, C(150,110,80)), k.solid(2, C(182,140,104)))

    # HIGH-SCORE BOARD
    m = k.model("g_score")
    m_box(m, -150, 150, -40, 40, 0, 340, k.solid(1, dark), k.solid(1, dark),
          k.label(128, 128, 2, C(8,8,16), grn, ["HIGH", "SCORE", "1 9 9 9", "2 8 5 0"], mag, 2), k.solid(1, dark))
    m_box(m, -170, 170, -50, 50, 340, 380, k.solid(1, mag), k.solid(1, yel), k.solid(1, mag), k.solid(1, mag))

    # CHANGE MACHINE
    m = k.model("g_change")
    m_box(m, -110, 110, -70, 70, 0, 260, k.solid(1, grey), k.solid(1, C(200,204,214)),
          k.label(96, 96, 2, grey, red, ["CHANGE", "COINS", "$1"], cyan, 2), k.solid(1, grey))
    m_box(m, -40, 40, -76, -70, 190, 206, k.solid(1, C(20,20,30)), k.solid(1, C(20,20,30)))
    m_box(m, -60, 60, -80, -70, 30, 60, k.solid(1, C(200,204,214)), k.solid(1, C(200,204,214)))

    # JOYSTICK
    m = k.model("g_joystick")
    m_box(m, -130, 130, -80, 80, 0, 80, k.solid(1, dgrey), k.solid(1, dark), k.label(96, 32, 2, dark, cyan, "JOYSTICK", mag, 2), k.solid(1, dgrey))
    m_cyl(m, -10, 0, 18, 80, 230, k.solid(2, grey), k.solid(2, grey), 6)
    m_cyl(m, -10, 0, 46, 230, 290, k.solid(2, red), k.solid(2, red))
    m_cyl(m, 80, 30, 22, 80, 104, k.solid(2, yel), k.solid(2, yel), 6)
    m_cyl(m, 80, -30, 22, 80, 104, k.solid(2, cyan), k.solid(2, cyan), 6)

    # BOWLING ALLEY
    m = k.model("g_bowl")
    m_box(m, -170, 170, -90, 90, 0, 40, k.solid(1, dgrey), k.solid(1, mid), k.label(96, 32, 2, dgrey, yel, "BOWL", yel, 2), k.solid(1, dgrey))
    for i, px in enumerate((-110, 0, 110)):
        s = k.wrap_slot(2, white, red, None, red, 64, 32)
        m_cyl(m, px, 0, 26, 40, 130, s, k.solid(2, white), 6)
        m_cyl(m, px, 0, 14, 130, 170, s, k.solid(2, white), 6)
    m_cyl(m, 40, 60, 34, 40, 106, k.slot(64, 32, 2, pfill(blue)), k.solid(2, blue), 8)
    m_cyl(m, -50, 62, 34, 40, 106, k.slot(64, 32, 2, pfill(mag)), k.solid(2, mag), 8)

    return {
        "floor": (tile, accent, kerb, kerb_top),
        "floor_dim": (0.56, 0.46),
        "scenery": ["cabinet", "cabinet2", "cabinet3", "sign", "token", "dance", "claw"],
        "gad": {"PINBALL FLIPPER": "g_flipper", "CLAW MACHINE": "g_claw", "DANCE PAD": "g_dance",
                "AIR HOCKEY": "g_hockey", "BOWLING ALLEY": "g_bowl", "WHACK-A-MOLE": "g_mole",
                "HIGH-SCORE BOARD": "g_score", "CHANGE MACHINE": "g_change", "JOYSTICK": "g_joystick"},
    }


# ---------------------------------------------------------------- Stage 5: BEACH BOARDWALK
PALS_BEACH = [
    [C(40,28,20),C(250,248,240),C(240,220,160),C(210,186,120),C(196,146,90),C(140,96,56),C(40,150,200),C(110,206,236),
     C(240,250,250),C(230,70,60),C(250,210,60),C(50,110,200),C(70,170,110),C(250,150,170),C(250,140,60),C(160,160,170)],
    [C(40,28,20),C(250,248,240),C(196,146,90),C(140,96,56),C(240,220,160),C(210,186,120),C(230,70,60),C(250,210,60),
     C(40,150,200),C(110,206,236),C(50,110,200),C(70,170,110),C(250,150,170),C(250,140,60),C(160,160,170),C(250,238,214)],
    [C(40,28,20),C(250,248,240),C(230,70,60),C(250,210,60),C(50,110,200),C(70,170,110),C(250,150,170),C(250,140,60),
     C(110,206,236),C(40,150,200),C(240,220,160),C(250,238,214),C(196,146,90),C(140,96,56),C(160,160,170),C(150,90,170)],
    [C(16,24,36),C(230,70,60),C(250,210,60),C(50,110,200),C(40,150,200),C(110,206,236),C(70,170,110),C(250,140,60),
     C(250,150,170),C(240,220,160),C(250,248,240),C(250,238,214),C(196,146,90),C(160,160,170),C(150,90,170),C(255,255,255)],
]


def theme_beach(k):
    a = k.a
    wood = C(196,146,90); dwood = C(140,96,56); sand = C(240,220,160); wet = C(210,186,120)
    red = C(230,70,60); yel = C(250,210,60); blue = C(50,110,200); sea = C(40,150,200); foam = C(240,250,250)
    cream = C(250,238,214); grn = C(70,170,110); pink = C(250,150,170); org = C(250,140,60); white = C(250,248,240); grey = C(160,160,170)
    tile = a.add(32, 32, 0, pplanks(wood, dwood, 4, True))

    def accf(im):
        d = ImageDraw.Draw(im); fill(im, sea)
        for y in (5, 15, 25):
            for x in range(0, 32, 8):
                rect(d, x + ((y // 10) % 2) * 4, y, 6, 2, foam)
        rect(d, 22, 2, 6, 6, yel)
    accent = a.add(32, 32, 0, accf)
    kerb = a.add(32, 32, 0, pstripes(red, foam, 4, True)); kerb_top = k.solid(0, dwood)

    def stripes(c1, c2, n=8):
        return lambda im: pstripes(c1, c2, n, False)(im)

    m = k.model("hut")
    for lx in (-90, 90):
        for lz in (-60, 60):
            m_box(m, lx - 10, lx + 10, lz - 10, lz + 10, 0, 110, k.solid(1, dwood), k.solid(1, dwood))
    m_box(m, -130, 130, -90, 90, 110, 280, k.solid(1, wood), k.solid(1, cream), k.label(128, 96, 2, white, red, ["LIFE", "GUARD"], red, 2), k.solid(1, wood))
    m_box(m, -150, 150, -110, 110, 280, 310, k.solid(1, red), k.solid(1, red))

    m = k.model("umbrella")
    us = k.slot(64, 32, 2, stripes(red, foam, 8))
    m_cyl(m, 0, 0, 14, 0, 250, k.solid(2, cream), k.solid(2, cream), 6)
    m_cyl(m, 0, 0, 150, 250, 290, us, k.solid(2, red))
    m_cyl(m, 0, 0, 105, 290, 325, us, k.solid(2, yel))

    m = k.model("ball")
    bs = k.slot(64, 32, 2, lambda im: (pstripes(yel, blue, 8, False)(im), [rect(ImageDraw.Draw(im), 0, y, 64, 3, foam) for y in (4, 15, 26)]))
    m_cyl(m, 0, 0, 80, 0, 60, bs, k.solid(2, foam))
    m_cyl(m, 0, 0, 100, 60, 130, bs, k.solid(2, foam))
    m_cyl(m, 0, 0, 66, 130, 176, bs, k.solid(2, white))

    m = k.model("surfboard")
    m_box(m, -48, 48, -14, 14, 0, 340, k.solid(2, yel), k.solid(2, foam), k.label(64, 128, 2, yel, red, ["SURF"], None, 2), k.solid(2, yel))

    m = k.model("icecream")
    m_box(m, -140, 140, -70, 70, 40, 180, k.solid(1, pink), k.solid(1, cream), k.label(160, 48, 2, pink, white, ["ICE CREAM"], white, 2), k.solid(1, pink))
    for wx in (-90, 90):
        for wz in (-55, 55):
            m_cyl(m, wx, wz, 26, 0, 44, k.solid(2, C(50,50,60)), k.solid(2, C(50,50,60)), 6)

    m = k.model("gull")
    m_cyl(m, 0, 0, 16, 0, 160, k.solid(2, dwood), k.solid(2, dwood), 6)
    m_box(m, -30, 70, -30, 30, 160, 240, k.solid(2, white), k.solid(2, white), k.label(64, 32, 2, white, red, "GULL", None, 2), k.solid(2, white))
    m_box(m, 70, 110, -8, 8, 190, 210, k.solid(2, yel), k.solid(2, yel))
    m_box(m, -90, -30, -20, 20, 190, 230, k.solid(2, grey), k.solid(2, grey))

    prop_sign(k, "sign", "BEACH BOARDWALK", 1, white, red, sea, 400, 88, 190, dwood)

    m = k.model("post")
    pm = k.wrap_slot(2, dwood, cream, None, C(250,220,150), 64, 32)
    m_cyl(m, 0, 0, 34, 0, 150, pm, k.solid(2, cream))

    # SANDCASTLE WAVE
    m = k.model("g_sandcastle")
    m_box(m, -150, 150, -150, 150, 0, 110, k.solid(2, wet), k.solid(2, sand), k.label(64, 32, 2, sand, red, "SAND", None, 2), k.solid(2, wet))
    for (px, pz) in ((-110, -110), (110, -110), (-110, 110), (110, 110)):
        m_cyl(m, px, pz, 44, 0, 190, k.solid(2, wet), k.solid(2, sand), 6)
    m_box(m, -50, 50, -50, 50, 110, 250, k.solid(2, wet), k.solid(2, sand))
    m_box(m, -50, 50, -50, 50, 250, 300, k.solid(2, red), k.solid(2, red), k.label(64, 32, 2, red, yel, "WIN"), k.solid(2, red))
    m_box(m, 40, 46, -4, 4, 300, 340, k.solid(2, dwood), k.solid(2, dwood))

    # BEACH BALL
    m = k.model("g_ball")
    b2 = k.wrap_slot(2, red, white, "BEACH", yel, 64, 32)
    m_cyl(m, 0, 0, 100, 0, 60, b2, k.solid(2, red))
    m_cyl(m, 0, 0, 150, 60, 190, b2, k.solid(2, foam))
    m_cyl(m, 0, 0, 100, 190, 240, b2, k.solid(2, blue))

    # ICE CREAM CART
    m = k.model("g_icecream")
    m_box(m, -160, 160, -80, 80, 30, 160, k.solid(1, pink), k.solid(1, cream), k.label(160, 32, 2, pink, white, "ICE CREAM", white, 2), k.solid(1, pink))
    for wx in (-100, 100):
        for wz in (-60, 60):
            m_cyl(m, wx, wz, 30, 0, 36, k.solid(2, C(50,50,60)), k.solid(2, C(50,50,60)), 6)
    m_cyl(m, 0, 0, 56, 160, 230, k.solid(2, C(216,152,72)), k.solid(2, C(216,152,72)))
    m_cyl(m, 0, 0, 70, 230, 290, k.solid(2, pink), k.solid(2, foam))
    m_cyl(m, 0, 0, 46, 290, 330, k.solid(2, white), k.solid(2, white))
    m_cyl(m, 0, 0, 12, 330, 350, k.solid(2, red), k.solid(2, red), 6)

    # SURFBOARD SLIDE
    m = k.model("g_surf")
    m_cyl(m, 0, 0, 150, 0, 30, k.solid(2, sea), k.solid(2, foam))
    m_box(m, -55, 55, -18, 18, 30, 380, k.solid(2, yel), k.solid(2, foam), k.label(64, 128, 2, yel, red, ["SURF", "SLIDE"], None, 2), k.solid(2, yel))

    # DECK CHAIR FOLD
    m = k.model("g_deck")
    fab = k.slot(64, 32, 2, stripes(red, foam, 8))
    wk = k.solid(2, wood)
    m_box(m, -120, 120, -120, 120, 0, 20, wk, wk)
    m_box(m, -120, -100, -120, 120, 20, 130, wk, wk)
    m_box(m, 100, 120, -120, 120, 20, 130, wk, wk)
    m_box(m, -100, 100, -110, 10, 20, 70, fab, k.solid(2, dwood), fab, fab)
    m_box(m, -100, 100, 20, 120, 70, 230, wk, k.solid(2, dwood), fab, fab)

    # PIER CRANE
    m = k.model("g_crane")
    m_box(m, -150, 150, -100, 100, 0, 60, k.solid(1, dwood), k.solid(1, wood), k.label(64, 32, 2, dwood, yel, "PIER"), k.solid(1, dwood))
    m_box(m, -24, 24, -24, 24, 60, 360, k.solid(1, red), k.solid(1, red))
    m_box(m, -160, 160, -14, 14, 340, 372, k.solid(1, red), k.solid(1, red))
    m_box(m, -12, 12, -8, 8, 200, 340, k.solid(2, grey), k.solid(2, grey))
    m_box(m, -40, 40, -30, 30, 160, 200, k.solid(2, yel), k.solid(2, yel))

    # GULL SWARM
    m = k.model("g_gull")
    m_cyl(m, 0, 0, 30, 0, 120, k.solid(2, dwood), k.solid(2, dwood), 6)
    m_box(m, -80, 80, -50, 50, 120, 200, k.solid(2, white), k.solid(2, white), k.label(96, 32, 2, white, red, "GULLS", None, 2), k.solid(2, white))
    m_box(m, -180, -90, -30, 30, 140, 220, k.solid(2, grey), k.solid(2, grey))
    m_box(m, 90, 180, -30, 30, 140, 220, k.solid(2, grey), k.solid(2, grey))
    m_cyl(m, 0, 0, 34, 200, 250, k.solid(2, white), k.solid(2, white), 6)
    m_box(m, -8, 8, -70, -30, 210, 230, k.solid(2, yel), k.solid(2, yel))

    # HOT DOG STAND
    m = k.model("g_hotdog")
    m_box(m, -180, 180, -90, 90, 0, 70, k.solid(2, grey), k.solid(2, C(200,204,214)), k.solid(2, grey), k.solid(2, grey))
    m_box(m, -180, 180, -90, 90, 70, 150, k.solid(2, C(216,152,72)), k.solid(2, C(240,190,110)), k.label(96, 32, 2, red, yel, "HOT DOG", yel, 2), k.solid(2, C(216,152,72)))
    m_box(m, -150, 150, -40, 40, 150, 200, k.solid(2, C(204,96,72)), k.solid(2, C(204,96,72)))
    m_box(m, -130, 130, -10, 10, 200, 206, k.solid(2, yel), k.solid(2, yel))

    # LIFEGUARD CHAIR
    m = k.model("g_lifeguard")
    wk = k.solid(2, wood); dk = k.solid(2, dwood)
    for lx in (-80, 80):
        for lz in (-80, 80):
            m_box(m, lx - 12, lx + 12, lz - 12, lz + 12, 0, 200, wk, wk)
    m_box(m, -110, 110, -100, 100, 200, 230, wk, wk, k.label(128, 32, 2, wood, white, "LIFE GUARD", None, 1), wk)
    m_box(m, -110, 110, 80, 100, 230, 380, wk, wk, k.label(64, 64, 2, wood, red, ["LIFE"], red, 2), wk)
    m_box(m, -110, 110, -100, -80, 230, 300, wk, wk)
    m_cyl(m, 0, -20, 46, 230, 262, k.slot(64, 32, 2, stripes(red, foam, 8)), k.solid(2, red))

    return {
        "floor": (tile, accent, kerb, kerb_top),
        "floor_dim": (0.64, 0.52),
        "scenery": ["hut", "umbrella", "ball", "surfboard", "icecream", "gull", "post", "sign"],
        "gad": {"SANDCASTLE WAVE": "g_sandcastle", "BEACH BALL": "g_ball", "ICE CREAM CART": "g_icecream",
                "SURFBOARD SLIDE": "g_surf", "DECK CHAIR FOLD": "g_deck", "PIER CRANE": "g_crane",
                "GULL SWARM": "g_gull", "HOT DOG STAND": "g_hotdog", "LIFEGUARD CHAIR": "g_lifeguard"},
    }


# ---------------------------------------------------------------- Stage 6: TRAIN STATION
PALS_TRAIN = [
    [C(22,20,24),C(250,248,240),C(196,186,170),C(160,150,136),C(186,58,44),C(36,84,150),C(250,206,70),C(70,150,90),
     C(250,140,50),C(140,146,154),C(70,74,84),C(120,80,48),C(80,52,30),C(200,204,214),C(228,230,236),C(246,226,120)],
    [C(22,20,24),C(250,248,240),C(186,58,44),C(36,84,150),C(250,206,70),C(196,186,170),C(160,150,136),C(120,80,48),
     C(80,52,30),C(70,150,90),C(250,140,50),C(140,146,154),C(70,74,84),C(200,204,214),C(228,230,236),C(246,226,120)],
    [C(22,20,24),C(250,248,240),C(186,58,44),C(36,84,150),C(250,206,70),C(70,150,90),C(250,140,50),C(120,80,48),
     C(100,60,36),C(140,146,154),C(200,204,214),C(246,226,120),C(170,180,190),C(60,64,72),C(30,30,36),C(220,130,120)],
    [C(14,14,18),C(186,58,44),C(250,206,70),C(36,84,150),C(70,150,90),C(250,140,50),C(140,146,154),C(200,204,214),
     C(196,186,170),C(250,248,250),C(228,230,236),C(246,226,120),C(120,80,48),C(70,74,84),C(140,90,70),C(255,255,255)],
]


def theme_train(k):
    a = k.a
    red = C(186,58,44); blue = C(36,84,150); yel = C(250,206,70); stone = C(196,186,170); dstone = C(160,150,136)
    wood = C(120,80,48); dwood = C(80,52,30); steel = C(140,146,154); dsteel = C(70,74,84)
    white = C(250,248,240); cream = C(228,230,236); lblue = C(200,204,214); grn = C(70,150,90); org = C(250,140,50)

    def tilef(im):
        pchecker(stone, dstone, 2)(im)
        d = ImageDraw.Draw(im)
        for v in (0, 16):
            rect(d, 0, v, 32, 1, dsteel); rect(d, v, 0, 1, 32, dsteel)
    tile = a.add(32, 32, 0, tilef)

    def accf(im):
        d = ImageDraw.Draw(im); fill(im, yel)
        for y in range(2, 32, 6):
            for x in range(2 + ((y // 6) % 2) * 4, 32, 8):
                rect(d, x, y, 3, 3, dsteel)
    accent = a.add(32, 32, 0, accf)
    kerb = a.add(32, 32, 0, pstripes(red, white, 4, False)); kerb_top = k.solid(0, dsteel)

    m = k.model("loco")
    m_box(m, -200, 200, -90, 90, 30, 120, k.solid(1, blue), k.solid(1, dsteel), k.label(160, 48, 2, blue, yel, ["STEAM", "LINES"], None, 2), k.solid(1, blue))
    m_box(m, -170, 110, -70, 70, 120, 210, k.solid(1, red), k.solid(1, red))
    m_cyl(m, -120, 0, 28, 210, 300, k.solid(2, dsteel), k.solid(2, lblue), 8)
    m_box(m, -200, -170, -90, 90, 120, 150, k.solid(1, dsteel), k.solid(1, dsteel))
    for wx in (-130, 0, 130):
        for wz in (-94, 94):
            m_cyl(m, wx, wz, 40, 0, 30, k.solid(2, dsteel), k.solid(2, steel), 8)

    m = k.model("carriage")
    m_box(m, -210, 210, -90, 90, 30, 230, k.solid(1, blue), k.solid(1, dsteel), k.label(160, 64, 2, blue, yel, ["1ST CLASS"], None, 2), k.solid(1, blue))
    m_box(m, -210, 210, -94, 94, 230, 250, k.solid(1, red), k.solid(1, red))
    for wx in (-140, 140):
        for wz in (-94, 94):
            m_cyl(m, wx, wz, 40, 0, 30, k.solid(2, dsteel), k.solid(2, steel), 8)

    m = k.model("signal")
    m_cyl(m, 0, 0, 22, 0, 260, k.solid(2, dsteel), k.solid(2, dsteel), 6)
    m_box(m, -30, 30, -40, 40, 170, 310, k.solid(1, dsteel), k.solid(1, C(30,30,36)), k.label(64, 96, 2, C(30,30,36), grn, ["GO"], red), k.solid(1, dsteel))
    m_box(m, -12, 12, -46, -40, 200, 236, k.solid(2, grn), k.solid(2, grn))
    m_box(m, -12, 12, -46, -40, 262, 296, k.solid(2, red), k.solid(2, red))

    m = k.model("clock")
    m_box(m, -50, 50, -24, 24, 0, 200, k.solid(1, dsteel), k.solid(1, dsteel))
    m_box(m, -11, 11, -34, 34, 0, 34, k.solid(1, dsteel), k.solid(1, dsteel))
    m_box(m, -90, 90, -40, 40, 200, 360, k.solid(1, red), k.solid(1, red), k.label(128, 128, 2, white, dsteel, ["12  3", "6  9"], red, 2), k.solid(1, red))

    m = k.model("bench")
    m_box(m, -160, 160, -50, 50, 40, 60, k.solid(1, wood), k.solid(1, wood))
    m_box(m, -160, 160, 40, 56, 60, 190, k.solid(1, wood), k.solid(1, wood), k.label(128, 32, 2, wood, yel, "PLATFORM 2", None, 1), k.solid(1, wood))
    for lx in (-140, 140):
        m_box(m, lx - 10, lx + 10, -45, 45, 0, 40, k.solid(2, dsteel), k.solid(2, dsteel))

    m = k.model("tickets")
    m_box(m, -120, 120, -80, 80, 0, 260, k.solid(1, cream), k.solid(1, dsteel), k.label(96, 96, 2, cream, red, ["TICKETS", "TRAINS", "TO DAY"], blue, 1), k.solid(1, lblue))
    m_box(m, -130, 130, -96, 96, 260, 300, k.solid(1, red), k.solid(1, red))
    prop_stack(k, "luggage", [(150, 90, 90, 0, wood, "LUGGAGE", white), (110, 70, 70, 90, red, "CASES", yel)], 2)
    prop_sign(k, "sign", "TRAIN STATION", 1, white, red, red, 380, 88, 180, dsteel)

    # TURNSTILE SPIN
    m = k.model("g_turnstile")
    m_box(m, -130, 130, -80, 80, 0, 24, k.solid(1, dsteel), k.solid(1, steel), k.label(64, 32, 2, dsteel, yel, "TURN"), k.solid(1, dsteel))
    m_box(m, -100, -78, -60, -38, 24, 160, k.solid(1, steel), k.solid(1, steel))
    m_cyl(m, 0, 0, 20, 24, 160, k.solid(2, steel), k.solid(2, steel), 6)
    m_box(m, -16, 16, -120, 120, 110, 130, k.solid(2, dsteel), k.solid(2, dsteel))
    m_box(m, -16, 16, -120, 120, 70, 88, k.solid(2, red), k.solid(2, red))

    # DEPARTURE BOARD
    m = k.model("g_board")
    m_box(m, -160, 160, -30, 30, 0, 360, k.solid(1, dsteel), k.solid(1, dsteel),
          k.label(128, 96, 2, C(12,14,20), yel, ["DEPART", "10:02", "10:15", "ON TIME"], red, 2), k.solid(1, dsteel))

    # TICKET PUNCH
    m = k.model("g_punch")
    m_box(m, -100, 100, -70, 70, 0, 100, k.solid(2, steel), k.solid(2, red), k.label(96, 32, 2, steel, red, "TICKET", None, 2), k.solid(2, steel))
    m_box(m, -30, 30, -14, 14, 100, 260, k.solid(2, dsteel), k.solid(2, yel))
    m_box(m, -70, 70, -40, 40, 260, 300, k.solid(2, red), k.solid(2, red))

    # LUGGAGE CART
    m = k.model("g_cart")
    m_box(m, -170, 170, -90, 90, 30, 50, k.solid(2, steel), k.solid(2, steel))
    for wx in (-110, 110):
        for wz in (-70, 70):
            m_cyl(m, wx, wz, 30, 0, 34, k.solid(2, dsteel), k.solid(2, dsteel), 6)
    m_box(m, -170, -150, -90, 90, 50, 220, k.solid(2, steel), k.solid(2, steel))
    m_box(m, -150, 10, -70, 70, 50, 160, k.solid(2, org), k.solid(2, C(250,180,90)), k.label(64, 64, 2, org, white, ["CASE"]), k.solid(2, org))
    m_box(m, 30, 150, -60, 60, 50, 150, k.solid(2, red), k.solid(2, red), k.label(64, 64, 2, red, yel, ["BAGS"]), k.solid(2, red))

    # SIGNAL ARM
    m = k.model("g_arm")
    m_cyl(m, -60, 0, 24, 0, 280, k.solid(2, dsteel), k.solid(2, dsteel), 6)
    m_box(m, -80, -40, -40, 40, 250, 310, k.solid(2, red), k.solid(2, red))
    m_box(m, -80, 160, -8, 8, 262, 300, k.solid(2, red), k.solid(2, red), k.label(64, 32, 2, red, white, "STOP", None, 2), k.solid(2, red))
    m_box(m, 140, 190, -20, 20, 270, 290, k.solid(2, yel), k.solid(2, yel))

    # PLATFORM CLOCK
    m = k.model("g_clock")
    m_cyl(m, 0, 0, 18, 0, 200, k.solid(2, dsteel), k.solid(2, dsteel), 6)
    m_cyl(m, 0, 0, 120, 200, 280, k.solid(2, white), k.solid(2, white))
    m_cyl(m, 0, 0, 132, 200, 288, k.solid(2, red), k.solid(2, red))
    m_box(m, -8, 8, -80, 0, 240, 248, k.solid(2, dsteel), k.solid(2, dsteel))
    m_box(m, -8, 8, -4, 4, 240, 274, k.solid(2, dsteel), k.solid(2, dsteel))

    # MODEL LOCOMOTIVE
    m = k.model("g_loco")
    m_box(m, -180, 180, -80, 80, 30, 110, k.solid(2, blue), k.solid(2, red), k.label(96, 32, 2, blue, yel, "LOCO", None, 2), k.solid(2, blue))
    m_box(m, -140, 80, -60, 60, 110, 190, k.solid(2, red), k.solid(2, red))
    m_cyl(m, -90, 0, 26, 190, 270, k.solid(2, dsteel), k.solid(2, lblue), 8)
    for wx in (-110, 0, 110):
        for wz in (-84, 84):
            m_cyl(m, wx, wz, 34, 0, 26, k.solid(2, dsteel), k.solid(2, steel), 8)

    # BUFFER STOP
    m = k.model("g_buffer")
    for bx in (-110, 110):
        m_box(m, bx - 24, bx + 24, -40, 40, 0, 190, k.solid(2, dsteel), k.solid(2, dsteel))
    m_box(m, -150, 150, -60, 60, 190, 300, k.solid(2, red), k.solid(2, red), k.label(96, 32, 2, red, yel, "STOP", yel, 2), k.solid(2, red))
    m_box(m, -170, 170, -70, 70, 120, 190, k.solid(2, steel), k.solid(2, steel))

    # PORTER BELL
    m = k.model("g_bell")
    m_box(m, -140, 140, -100, 100, 0, 90, k.solid(2, wood), k.solid(2, wood), k.label(96, 32, 2, wood, yel, "BELL", None, 2), k.solid(2, wood))
    s = k.wrap_slot(2, yel, dwood, "BELL", org, 64, 32)
    m_cyl(m, 0, 0, 100, 90, 110, k.solid(2, yel), k.solid(2, org))
    m_cyl(m, 0, 0, 80, 110, 180, s, k.solid(2, yel))
    m_cyl(m, 0, 0, 40, 180, 220, s, k.solid(2, yel))
    m_cyl(m, 0, 0, 16, 220, 260, k.solid(2, org), k.solid(2, org), 6)

    # STEAM VENT
    m = k.model("g_steam")
    m_cyl(m, 0, 0, 80, 0, 30, k.solid(2, dsteel), k.solid(2, dsteel))
    m_cyl(m, 0, 0, 44, 30, 130, k.solid(2, steel), k.solid(2, steel))
    s = k.wrap_slot(2, white, dsteel, "STEAM", lblue, 64, 32)
    m_cyl(m, 0, 0, 70, 140, 200, s, k.solid(2, white))
    m_cyl(m, 0, 0, 100, 200, 260, s, k.solid(2, white))
    m_cyl(m, 0, 0, 66, 260, 310, s, k.solid(2, white))

    return {
        "floor": (tile, accent, kerb, kerb_top),
        "floor_dim": (0.74, 0.62),
        "scenery": ["loco", "carriage", "signal", "clock", "bench", "tickets", "luggage", "sign"],
        "gad": {"TURNSTILE SPIN": "g_turnstile", "DEPARTURE BOARD": "g_board", "TICKET PUNCH": "g_punch",
                "LUGGAGE CART": "g_cart", "SIGNAL ARM": "g_arm", "PLATFORM CLOCK": "g_clock",
                "MODEL LOCOMOTIVE": "g_loco", "BUFFER STOP": "g_buffer", "PORTER BELL": "g_bell",
                "STEAM VENT": "g_steam"},
    }


# ---------------------------------------------------------------- Stage 7: DOMINO FACTORY
PALS_FACT = [
    [C(18,18,22),C(250,248,240),C(120,124,134),C(90,94,104),C(250,200,40),C(220,60,50),C(60,160,160),C(250,140,40),
     C(70,74,84),C(200,204,214),C(150,154,164),C(140,90,50),C(90,60,36),C(250,220,60),C(160,200,220),C(200,60,40)],
    [C(18,18,22),C(250,248,240),C(200,204,214),C(150,154,164),C(90,94,104),C(70,74,84),C(250,200,40),C(220,60,50),
     C(60,160,160),C(250,140,40),C(120,124,134),C(140,90,50),C(90,60,36),C(160,200,220),C(250,220,60),C(230,230,236)],
    [C(18,18,22),C(250,248,240),C(250,200,40),C(220,60,50),C(60,160,160),C(250,140,40),C(120,124,134),C(90,94,104),
     C(140,90,50),C(90,60,36),C(200,204,214),C(150,154,164),C(70,74,84),C(160,200,220),C(250,220,60),C(230,230,236)],
    [C(10,10,12),C(250,200,40),C(220,60,50),C(60,160,160),C(250,140,40),C(90,94,104),C(200,204,214),C(150,154,164),
     C(120,124,134),C(250,248,250),C(230,230,236),C(250,220,60),C(140,90,50),C(70,74,84),C(160,200,220),C(255,255,255)],
]


def theme_factory(k):
    a = k.a
    yel = C(250,200,40); red = C(220,60,50); teal = C(60,160,160); org = C(250,140,40)
    steel = C(120,124,134); dsteel = C(90,94,104); lsteel = C(200,204,214); white = C(250,248,240)
    wood = C(140,90,50); dwood = C(90,60,36); dark = C(18,18,22); dk = C(70,74,84); ice = C(160,200,220)

    def tilef(im):
        d = ImageDraw.Draw(im); fill(im, steel)
        rect(d, 0, 0, 32, 2, dsteel); rect(d, 0, 30, 32, 2, dsteel); rect(d, 0, 0, 2, 32, dsteel); rect(d, 30, 0, 2, 32, dsteel)
        for (px, py) in ((5, 5), (26, 5), (5, 26), (26, 26)):
            rect(d, px, py, 3, 3, lsteel); rect(d, px + 3, py + 3, 2, 2, dsteel)
        rect(d, 13, 13, 6, 6, dsteel)
    tile = a.add(32, 32, 0, tilef)
    accent = a.add(32, 32, 0, phazard(yel, C(24,24,28), 4))
    kerb = a.add(32, 32, 0, pstripes(yel, C(24,24,28), 4, True)); kerb_top = k.solid(0, dsteel)

    m = k.model("press")
    m_box(m, -160, 160, -110, 110, 0, 120, k.solid(1, steel), k.solid(1, dsteel),
          k.label(128, 48, 2, steel, yel, ["PRESS"], None, 2), k.solid(1, steel))
    m_box(m, -160, 160, -110, 110, 310, 410, k.solid(1, dsteel), k.solid(1, steel),
          k.label(160, 48, 2, dsteel, yel, ["DOMINO PRESS"], yel, 1), k.solid(1, dsteel))
    for px in (-130, 130):
        m_box(m, px - 26, px + 26, -90, 90, 120, 310, k.solid(1, steel), k.solid(1, steel))
    m_box(m, -100, 100, -80, 80, 220, 310, k.solid(1, lsteel), k.solid(1, lsteel), k.label(64, 32, 2, lsteel, red, "RAM"), k.solid(1, lsteel))

    m = k.model("conveyor")
    for px in (-180, 180):
        m_box(m, px - 16, px + 16, -50, 50, 0, 70, k.solid(2, dsteel), k.solid(2, dsteel))
    m_box(m, -220, 220, -70, 70, 70, 100, k.solid(2, dk), k.solid(2, C(40,42,48)), k.label(64, 32, 2, C(40,42,48), yel, "BELT"), k.solid(2, dk))
    for px in (-150, -50, 50, 150):
        m_cyl(m, px, 0, 26, 100, 130, k.solid(2, steel), k.solid(2, lsteel), 6)

    prop_box(k, "crate", 220, 180, 180, 2, wood, white, "DOMINO", yel, C(170,116,70))
    prop_can(k, "barrel", 80, 210, 2, teal, white, "OIL", white, dsteel)
    prop_sign(k, "sign", "DOMINO FACTORY", 1, white, red, red, 400, 88, 190, dsteel)

    m = k.model("pipes")
    for i, px in enumerate((-70, 0, 70)):
        s = k.wrap_slot(2, steel if i != 1 else org, white, None, dsteel)
        m_cyl(m, px, 0, 30, 0, 300 + i * 20, s, k.solid(2, lsteel), 6)
    m_box(m, -100, 100, -10, 10, 200, 236, k.solid(2, steel), k.solid(2, steel))

    m = k.model("domhuge")
    m_box(m, -110, 110, -30, 30, 0, 360, k.solid(2, lsteel), k.solid(2, yel),
          k.label(128, 128, 2, white, dark, ["DOMINO"], dk, 2), k.label(128, 128, 2, white, dark, ["DOMINO"], dk, 2))

    m = k.model("gantry")
    for px in (-200, 200):
        m_box(m, px - 18, px + 18, -50, 50, 0, 320, k.solid(1, yel), k.solid(1, yel))
    m_box(m, -240, 240, -40, 40, 300, 350, k.solid(1, yel), k.solid(1, dsteel), k.label(128, 32, 2, yel, dark, "GANTRY", dsteel, 2), k.solid(1, yel))

    # CONVEYOR BELT
    m = k.model("g_belt")
    m_box(m, -180, 180, -80, 80, 0, 60, k.solid(2, dsteel), k.solid(2, dsteel))
    for px in (-140, 140):
        m_cyl(m, px, 0, 30, 60, 120, k.solid(2, steel), k.solid(2, lsteel), 8)
    m_box(m, -190, 190, -90, 90, 60, 140, k.solid(2, dk), k.solid(2, C(40,42,48)), k.label(128, 48, 2, dk, yel, ["BELT", "GO"], None, 2), k.solid(2, dk))

    # SORTING ARM
    m = k.model("g_arm")
    m_box(m, -140, 140, -80, 80, 0, 100, k.solid(2, steel), k.solid(2, dsteel), k.label(128, 32, 2, steel, yel, "SORT", None, 2), k.solid(2, steel))
    m_cyl(m, -70, 0, 24, 100, 240, k.solid(2, dsteel), k.solid(2, dsteel), 6)
    m_box(m, -90, 160, -16, 16, 230, 260, k.solid(2, org), k.solid(2, yel), k.solid(2, org), k.solid(2, org))
    m_box(m, 160, 200, -36, 36, 200, 290, k.solid(2, red), k.solid(2, red))

    # PAINT SPRAY
    m = k.model("g_spray")
    m_box(m, -140, 140, -70, 70, 0, 80, k.solid(2, steel), k.solid(2, dsteel), k.label(128, 32, 2, steel, yel, "PAINT", None, 2), k.solid(2, steel))
    for px in (-70, 70):
        m_box(m, px - 24, px + 24, -20, 20, 80, 150, k.solid(2, teal), k.solid(2, teal))
        for j, cc in enumerate((red, yel, org)):
            m_cyl(m, px + (j - 1) * 8, -60, 12, 80 + j * 24, 104 + j * 24, k.solid(2, cc), k.solid(2, cc), 6)
    m_cyl(m, 0, 0, 26, 80, 200, k.solid(2, lsteel), k.solid(2, lsteel), 6)
    m_cyl(m, 0, 0, 14, 200, 240, k.solid(2, yel), k.solid(2, yel), 6)

    # PACKING CRATE
    m = k.model("g_crate")
    m_box(m, -140, 140, -100, 100, 0, 160, k.solid(2, wood), k.solid(2, C(170,116,70)), k.label(128, 64, 2, wood, white, ["PACK", "DOMINO"], yel, 1), k.solid(2, wood))
    m_box(m, -150, 150, -110, -100, 60, 90, k.solid(2, yel), k.solid(2, yel))
    m_box(m, -150, 150, 100, 110, 60, 90, k.solid(2, yel), k.solid(2, yel))
    m_box(m, -40, 40, -40, 40, 160, 220, k.solid(2, white), k.solid(2, yel))

    # STACKER / PALLET LIFT base
    m = k.model("g_lift")
    for px in (-150, 150):
        m_box(m, px - 20, px + 20, -40, 40, 0, 260, k.solid(2, yel), k.solid(2, yel))
    m_box(m, -170, 170, -50, 50, 260, 290, k.solid(2, steel), k.solid(2, steel))
    for px in (-100, 100):
        m_box(m, px - 18, px + 18, -110, 110, 10, 34, k.solid(2, lsteel), k.solid(2, lsteel))
    m_box(m, -130, 130, -90, 90, 34, 160, k.solid(2, dwood), k.solid(2, wood), k.label(128, 48, 2, dwood, yel, ["STACK"], None, 2), k.solid(2, dwood))

    # KILN DOOR
    m = k.model("g_kiln")
    m_box(m, -160, 160, -90, 90, 0, 300, k.solid(2, red), k.solid(2, dsteel), k.label(128, 96, 2, org, dark, ["KILN", "220 C"], red, 2), k.solid(2, red))
    m_box(m, -100, 100, -104, -90, 40, 240, k.solid(2, dk), k.solid(2, dk), k.label(64, 64, 2, dk, yel, ["HOT"], None, 2), k.solid(2, dk))
    m_cyl(m, 0, 0, 30, 300, 360, k.solid(2, dsteel), k.solid(2, dsteel), 8)

    # STEAM VENT
    m = k.model("g_vent")
    m_cyl(m, 0, 0, 70, 0, 30, k.solid(2, dsteel), k.solid(2, dsteel))
    m_cyl(m, 0, 0, 40, 30, 140, k.solid(2, steel), k.solid(2, steel))
    s = k.wrap_slot(2, white, dsteel, "VENT", ice, 64, 32)
    m_cyl(m, 0, 0, 64, 150, 210, s, k.solid(2, white))
    m_cyl(m, 0, 0, 96, 210, 270, s, k.solid(2, white))
    m_cyl(m, 0, 0, 60, 270, 320, s, k.solid(2, white))

    # STAMPING PRESS
    m = k.model("g_press")
    m_box(m, -150, 150, -90, 90, 0, 90, k.solid(2, steel), k.solid(2, dsteel), k.label(128, 32, 2, steel, yel, "STAMP", None, 2), k.solid(2, steel))
    for px in (-110, 110):
        m_box(m, px - 22, px + 22, -60, 60, 90, 280, k.solid(2, steel), k.solid(2, steel))
    m_box(m, -150, 150, -80, 80, 280, 350, k.solid(2, dsteel), k.solid(2, dsteel))
    m_box(m, -80, 80, -50, 50, 180, 280, k.solid(2, lsteel), k.solid(2, yel))
    m_cyl(m, 0, 0, 30, 350, 400, k.solid(2, red), k.solid(2, red), 8)

    # QUALITY ARM
    m = k.model("g_qc")
    m_box(m, -130, 130, -70, 70, 0, 80, k.solid(2, steel), k.solid(2, dsteel), k.label(96, 32, 2, steel, yel, "CHECK", None, 1), k.solid(2, steel))
    m_cyl(m, 0, 0, 22, 80, 260, k.solid(2, yel), k.solid(2, yel), 6)
    m_box(m, -30, 150, -16, 16, 240, 270, k.solid(2, yel), k.solid(2, yel))
    m_cyl(m, 150, 0, 56, 170, 210, k.slot(64, 32, 2, pfill(ice)), k.solid(2, ice))
    m_cyl(m, 150, 0, 40, 210, 222, k.solid(2, white), k.solid(2, white))

    # PALLET LIFT
    m = k.model("g_pallet")
    m_box(m, -170, 170, -100, 100, 20, 50, k.solid(2, wood), k.solid(2, C(170,116,70)), k.label(96, 32, 2, wood, yel, "PALLET", None, 1), k.solid(2, wood))
    for wx in (-120, 0, 120):
        m_box(m, wx - 16, wx + 16, -84, -70, 0, 20, k.solid(2, dwood), k.solid(2, dwood))
    m_box(m, -110, 110, -80, 80, 50, 170, k.solid(2, dsteel), k.solid(2, dk), k.label(96, 32, 2, dsteel, yel, "LIFT", None, 2), k.solid(2, dsteel))
    m_box(m, -170, -140, -20, 20, 50, 280, k.solid(2, yel), k.solid(2, yel))
    m_box(m, 140, 170, -20, 20, 50, 280, k.solid(2, yel), k.solid(2, yel))

    # GIANT STAMP
    m = k.model("g_gstamp")
    m_box(m, -150, 150, -100, 100, 0, 30, k.solid(2, dk), k.solid(2, dsteel))
    s = k.wrap_slot(2, red, white, "STAMP", yel, 64, 32)
    m_cyl(m, 0, 0, 110, 30, 200, s, k.solid(2, red))
    m_cyl(m, 0, 0, 60, 200, 240, k.solid(2, yel), k.solid(2, yel))
    m_cyl(m, 0, 0, 24, 240, 340, k.solid(2, dsteel), k.solid(2, dsteel), 6)
    m_cyl(m, 0, 0, 50, 340, 380, k.solid(2, red), k.solid(2, red))

    # GANTRY CRANE
    m = k.model("g_crane")
    for px in (-180, 180):
        m_box(m, px - 18, px + 18, -50, 50, 0, 300, k.solid(2, yel), k.solid(2, yel))
    m_box(m, -220, 220, -40, 40, 300, 350, k.solid(2, yel), k.solid(2, dsteel), k.label(96, 32, 2, yel, dark, "CRANE", dsteel, 2), k.solid(2, yel))
    m_box(m, -30, 30, -30, 30, 200, 300, k.solid(2, dk), k.solid(2, dk))
    m_box(m, -90, 90, -50, 50, 140, 200, k.solid(2, red), k.solid(2, red), k.label(64, 32, 2, red, yel, "LOAD", None, 2), k.solid(2, red))

    # MASTER SWITCH
    m = k.model("g_switch")
    m_box(m, -120, 120, -80, 80, 0, 120, k.solid(2, yel), k.solid(2, dsteel), k.label(128, 64, 2, yel, dark, ["MASTER", "SWITCH"], red, 1), k.solid(2, yel))
    m_cyl(m, 0, 0, 20, 120, 300, k.solid(2, dsteel), k.solid(2, dsteel), 6)
    m_cyl(m, 0, 0, 50, 300, 360, k.solid(2, red), k.solid(2, red))
    m_box(m, -60, 60, -70, -60, 60, 100, k.solid(2, dk), k.solid(2, dk))

    # MOTHER DOMINO
    def mom(im):
        d = ImageDraw.Draw(im); fill(im, white)
        rect(d, 3, 3, 58, 90, dsteel); rect(d, 7, 7, 50, 82, white)
        rect(d, 7, 46, 50, 4, dark)
        for (px, py) in ((20, 20), (44, 20), (32, 32), (20, 60), (44, 60), (32, 74)):
            rect(d, px - 4, py - 4, 9, 9, dark)
    ms = k.slot(64, 96, 2, mom)
    m = k.model("g_mother")
    m_box(m, -110, 110, -36, 36, 0, 30, k.solid(2, yel), k.solid(2, yel))
    m_box(m, -120, 120, -48, 48, 30, 440, k.solid(2, yel), k.solid(2, yel), ms, ms)
    m_box(m, -130, 130, -56, 56, 440, 470, k.solid(2, red), k.solid(2, red))

    return {
        "floor": (tile, accent, kerb, kerb_top),
        "floor_dim": (0.54, 0.44),
        "scenery": ["press", "conveyor", "crate", "barrel", "sign", "pipes", "domhuge", "gantry"],
        "gad": {"CONVEYOR BELT": "g_belt", "SORTING ARM": "g_arm", "PAINT SPRAY": "g_spray", "PACKING CRATE": "g_crate",
                "STACKER": "g_lift", "KILN DOOR": "g_kiln", "STEAM VENT": "g_vent", "STAMPING PRESS": "g_press",
                "QUALITY ARM": "g_qc", "PALLET LIFT": "g_pallet", "GIANT STAMP": "g_gstamp", "GANTRY CRANE": "g_crane",
                "MASTER SWITCH": "g_switch", "MOTHER DOMINO": "g_mother"},
    }



# ---------------------------------------------------------------- Stage 8: BATTLEFIELD (the hidden bonus stage)
# A toy-soldier battlefield in a giant play room, so the stage belongs to the same giant-everyday-objects world as
# the other stages: a wooden play-room floor with a green play mat, a cushion fort, a tower of books, a blanket
# tent, a toy truck, a jar of marbles, a pillow pile, toy soldiers, a block stack and a TV aerial.
PALS_BF = [
    [C(24,18,14),C(250,246,236),C(160,112,70),C(112,74,44),C(88,150,96),C(132,186,120),C(52,96,62),C(58,38,26),
     C(238,208,140),C(206,62,52),C(52,104,180),C(252,206,66),C(186,138,36),C(224,208,176),C(176,152,118),C(144,148,160)],
    [C(24,18,14),C(250,246,236),C(112,74,44),C(224,208,176),C(176,152,118),C(160,112,70),C(88,150,96),C(132,186,120),
     C(52,96,62),C(238,208,140),C(112,72,40),C(144,148,160),C(58,38,26),C(252,206,66),C(206,62,52),C(250,246,236)],
    [C(24,18,14),C(250,246,236),C(252,206,66),C(206,62,52),C(88,150,96),C(132,186,120),C(160,112,70),C(112,74,44),
     C(238,208,140),C(224,208,176),C(176,152,118),C(144,148,160),C(58,38,26),C(112,72,40),C(52,96,62),C(186,138,36)],
    [C(24,18,14),C(250,246,236),C(112,74,44),C(70,46,28),C(160,112,70),C(88,150,96),C(132,186,120),C(52,96,62),
     C(238,208,140),C(232,234,240),C(56,60,64),C(144,148,160),C(252,206,66),C(224,208,176),C(176,152,118),C(206,62,52)],
]


def theme_battlefield(k):
    a = k.a
    wood = C(160, 112, 70); dwood = C(112, 74, 44); ddwood = C(58, 38, 26)
    mat = C(88, 150, 96); dmat = C(52, 96, 62); lmat = C(132, 186, 120)
    cream = C(238, 208, 140); cloth = C(224, 208, 176); dcloth = C(176, 152, 118)
    red = C(206, 62, 52); blue = C(52, 104, 180); yel = C(252, 206, 66); dgold = C(186, 138, 36)
    steel = C(144, 148, 160); dsteel = C(58, 38, 26); ink = C(24, 18, 14); white = C(250, 246, 236)

    def mat_tile(im):                       # green play mat with a stitched grid and cream dots
        d = ImageDraw.Draw(im); fill(im, mat)
        for i in range(0, 32, 8):
            rect(d, i, 0, 2, 32, dmat)
            rect(d, i + 4, 0, 2, 32, lmat)
        for j in range(0, 32, 8):
            rect(d, 0, j, 32, 1, dmat)
        for i in range(2, 32, 8):
            for j in range(2, 32, 8):
                rect(d, i, j, 2, 2, cream)
    tile = a.add(32, 32, 0, mat_tile)

    def board_tile(im):                     # wooden play-room floorboards
        d = ImageDraw.Draw(im); fill(im, dwood)
        for j in range(0, 32, 8):
            rect(d, 0, j, 32, 6, wood if (j // 8) & 1 else dwood)
            rect(d, 0, j + 1, 32, 1, cream)
            rect(d, 0, j + 6, 32, 2, ddwood)
            rect(d, (j * 5 + 3) % 26, j + 3, 5, 1, ddwood)
        for j in range(0, 32, 16):
            rect(d, 12, j + 2, 2, 2, steel)
    accent = a.add(32, 32, 0, board_tile)
    kerb = a.add(32, 32, 0, pstripes(mat, cream, 4, True)); kerb_top = k.solid(0, dwood)

    def cloth_slot(pal, c1, c2, c3, w=64, h=64, stepx=12, stepy=12):
        def paint(im):
            d = ImageDraw.Draw(im); fill(im, c1)
            for i in range(0, w, stepx):
                rect(d, i, 0, stepx // 2, h, c2)
            for j in range(0, h, stepy):
                rect(d, 0, j, w, stepy // 2, c3)
            for i in range(0, w, stepx * 2):
                for j in range(0, h, stepy * 2):
                    rect(d, i + stepx // 2, j + stepy // 2, 3, 3, c1)
        return k.slot(w, h, pal, paint)

    def cushion_model(m, w, d, h, pal, rgb, pattern):
        m_box(m, -w // 2, w // 2, -d // 2, d // 2, 0, h, k.solid(pal, shade(rgb, 0.78)), k.solid(pal, shade(rgb, 1.12)),
              pattern, pattern)
        for bx in (-w // 4, w // 4):
            m_box(m, bx - 5, bx + 5, -d // 2 - 3, -d // 2, h // 2 - 5, h // 2 + 5, k.solid(pal, yel), k.solid(pal, yel))

    # CUSHION FORT (scenery)
    cp_r = cloth_slot(1, red, shade(red, 0.7), cream, 64, 64, 12, 12)
    cp_b = cloth_slot(1, blue, shade(blue, 0.7), cloth, 64, 64, 12, 12)
    cp_y = cloth_slot(1, yel, shade(yel, 0.72), red, 64, 64, 12, 12)
    m = k.model("cushion")
    cushion_model(m, 260, 80, 46, 1, red, cp_r)
    m_box(m, -120, -10, -34, 34, 46, 92, k.solid(1, shade(blue, 0.78)), k.solid(1, blue), cp_b, cp_b)
    m_box(m, 10, 120, -34, 34, 46, 92, k.solid(1, shade(blue, 0.78)), k.solid(1, blue), cp_b, cp_b)
    m_box(m, -56, 56, -34, 34, 92, 140, k.solid(1, shade(yel, 0.78)), k.solid(1, yel), cp_y, cp_y)

    # BOOK TOWER (scenery): a leaning stack of giant books
    m = k.model("booktower")
    for i, (col, ttl) in enumerate(((red, "TOYS"), (blue, "ABC"), (yel, "PLAY"), (mat, "BEDTIME"), (cloth, "DREAMS"))):
        w = 270 - i * 14; h = 54; dd = 190 - i * 8
        s = k.label(96, 32, 1, col, white if col != yel else ink, ttl)
        ox = (-1 if i % 2 else 1) * (8 + i * 6)
        m_box(m, ox - w // 2, ox + w // 2, -dd // 2, dd // 2, i * h, (i + 1) * h, k.solid(1, shade(col, 0.78)),
              k.solid(1, cream), s, s)

    # BLANKET TENT / BLANKET CAMP (scenery and gadget)
    bl = cloth_slot(1, red, cream, blue, 64, 64, 10, 10)
    bl2 = cloth_slot(2, blue, cream, red, 64, 64, 10, 10)

    def blanket_tent(m, front=None, sc=None, sd=None):
        sc = sc or bl; sd = sd or k.solid(1, shade(blue, 0.7))
        m_box(m, -115, 115, -95, 95, 0, 95, sc, None, front or k.label(64, 32, 1, cream, ink, "FORT", red, 1), sd)
        m.face([(-115, 95, -95), (0, 165, -95), (0, 165, 95), (-115, 95, 95)], sd)
        m.face([(0, 165, -95), (115, 95, -95), (115, 95, 95), (0, 165, 95)], sc)
        m.tri([(-115, 95, -95), (115, 95, -95), (0, 165, -95)], sd, [(0.0, 1.0), (1.0, 1.0), (0.5, 0.0)])
        m.tri([(115, 95, 95), (-115, 95, 95), (0, 165, 95)], sd, [(0.0, 1.0), (1.0, 1.0), (0.5, 0.0)])
    m = k.model("blanket"); blanket_tent(m)

    # TOY TRUCK (scenery and gadget): a chunky wooden toy truck, bright paint and big wheels
    def toy_truck(m, label="TOY", pal=1):
        wheel = k.solid(pal, ddwood); hub = k.solid(pal, cream)
        m_box(m, -190, 190, -80, 80, 36, 72, k.solid(pal, ddwood), k.solid(pal, dwood))
        for (px, pz) in ((-120, -84), (-120, 84), (110, -84), (110, 84)):
            m_cyl(m, px, pz, 36, 0, 42, wheel, hub, 8)
        m_box(m, -190, -70, -76, 76, 72, 164, k.solid(pal, red), k.solid(pal, shade(red, 1.18)),
              k.label(64, 32, pal, red, white, label, cream, 1), None)
        m_box(m, -64, 190, -78, 78, 72, 130, k.solid(pal, yel), k.solid(pal, shade(yel, 1.15)),
              k.label(64, 32, pal, yel, ink, "DUMP", blue, 1), None)
        for (wx0, wx1) in ((-56, -8), (2, 50), (60, 108), (118, 166)):
            m_box(m, wx0, wx1, -72, 72, 130, 148, k.solid(pal, blue), k.solid(pal, blue))
        m_box(m, -192, -184, -64, 64, 96, 118, k.solid(pal, white), k.solid(pal, white))
    m = k.model("truck"); toy_truck(m)

    # MARBLES JAR (scenery)
    def marble_slot(pal):
        def paint(im):
            d = ImageDraw.Draw(im); fill(im, C(190, 226, 240))
            cols = [red, blue, yel, mat, white, cream, C(150, 80, 180), C(240, 140, 50)]
            for j in range(4):
                for i in range(5):
                    cx = 7 + i * 13 + (j % 2) * 6; cy = 8 + j * 12
                    rect(d, cx - 5, cy - 5, 10, 10, cols[(i + j * 3) % 8])
                    rect(d, cx - 3, cy - 3, 4, 4, shade(cols[(i + j * 3) % 8], 1.45))
                    rect(d, cx + 1, cy + 1, 2, 2, shade(cols[(i + j * 3) % 8], 0.55))
            rect(d, 0, 0, 64, 6, steel); rect(d, 0, 56, 64, 8, dwood)
        return k.slot(64, 48, pal, paint)
    ms = marble_slot(1)
    ms2 = marble_slot(2)
    m = k.model("marbles")
    m_cyl(m, 0, 0, 86, 0, 30, k.solid(1, dwood), k.solid(1, wood), 8)
    m_cyl(m, 0, 0, 78, 30, 190, ms, k.solid(1, C(190, 226, 240)), 8)
    m_cyl(m, 0, 0, 84, 190, 210, k.solid(1, steel), k.solid(1, dsteel), 8)
    m_cyl(m, 0, 0, 40, 210, 228, k.solid(1, red), k.solid(1, red), 8)

    # PILLOW PILE (scenery)
    pp_a = cloth_slot(1, cream, red, cream, 64, 64, 14, 14)
    pp_b = cloth_slot(1, red, cream, red, 64, 64, 14, 14)
    m = k.model("pillow")
    cushion_model(m, 240, 150, 56, 1, cream, pp_a)
    m_box(m, -100, 100, -70, 70, 56, 92, k.solid(1, shade(red, 0.8)), k.solid(1, red), pp_b, pp_b)
    m_box(m, -70, 70, -50, 50, 92, 112, k.solid(1, shade(blue, 0.8)), k.solid(1, blue), cp_b, cp_b)

    # TOY SOLDIERS (scenery): three little plastic soldiers on round bases
    m = k.model("soldiers")
    for i, col in enumerate((mat, red, blue)):
        x = -110 + i * 110
        m_cyl(m, x, 0, 44, 0, 12, k.solid(1, shade(col, 0.75)), k.solid(1, col), 8)
        m_box(m, x - 24, x + 24, -20, 20, 12, 92, k.solid(1, col), k.solid(1, shade(col, 1.15)))
        m_box(m, x - 18, x + 18, -16, 16, 92, 128, k.solid(1, cream), k.solid(1, shade(col, 1.2)))
        m_box(m, x + 14, x + 20, -5, 5, 60, 150, k.solid(1, dsteel), k.solid(1, dsteel))   # rifle
        m_cyl(m, x - 8, 0, 7, 128, 152, k.solid(1, col), k.solid(1, col), 6)

    # BLOCK STACK (scenery)
    m = k.model("blocks")
    for i, (ch, col, fg) in enumerate((("P", red, white), ("L", yel, red), ("A", blue, white), ("Y", mat, white))):
        s = k.label(64, 64, 1, col, fg, ch, None, 3)
        m_box(m, -55, 55, -55, 55, i * 100, i * 100 + 96, k.solid(1, shade(col, 0.8)), k.solid(1, shade(col, 1.15)), s, s)

    prop_sign(k, "sign", "PLAY ROOM", 1, mat, white, dwood, 380, 88, 190, dwood)

    # CUSHION FORT (trick gadget)
    m = k.model("g_cushion")
    cushion_model(m, 300, 150, 60, 2, red, cp_r)
    m_box(m, -130, -20, -60, 60, 60, 120, k.solid(2, shade(blue, 0.78)), k.solid(2, blue), cp_b, cp_b)
    m_box(m, 20, 130, -60, 60, 60, 120, k.solid(2, shade(blue, 0.78)), k.solid(2, blue), cp_b, cp_b)
    m_box(m, -60, 60, -50, 50, 120, 180, k.solid(2, shade(yel, 0.78)), k.solid(2, yel), cp_y, cp_y)
    m_box(m, 130, 138, -6, 6, 0, 300, k.solid(2, dwood), k.solid(2, dwood))
    m_box(m, 138, 232, -4, 4, 250, 300, k.solid(2, red), k.solid(2, red))

    # BOOK TOWER (trick gadget): five books with a golden star on top
    m = k.model("g_books")
    for i, (col, ttl) in enumerate(((blue, "BOOK"), (red, "TOWER"), (yel, "BOOK"), (mat, "TOWER"), (red, "BOOK"))):
        w = 280 - i * 20; h = 56; dd = 190 - i * 10
        s = k.label(96, 32, 2, col, white if col != yel else ink, ttl)
        ox = (-1 if i % 2 else 1) * (10 + i * 7)
        m_box(m, ox - w // 2, ox + w // 2, -dd // 2, dd // 2, i * h, (i + 1) * h, k.solid(2, shade(col, 0.78)),
              k.solid(2, cream), s, s)
    m_cyl(m, 0, 0, 26, 5 * 56, 5 * 56 + 40, k.solid(2, yel), k.solid(2, yel), 6)
    m_cyl(m, 0, 0, 12, 5 * 56 + 40, 5 * 56 + 70, k.solid(2, red), k.solid(2, red), 6)

    # TOY TRUCK (trick gadget)
    m = k.model("g_truck"); toy_truck(m, "TRUCK", 2)

    # MARBLE MINE (trick gadget): a marble jar and a rolling ramp
    m = k.model("g_marbles")
    m_box(m, -150, 150, -100, 100, 0, 34, k.solid(2, dwood), k.solid(2, wood),
          k.label(64, 32, 2, dwood, yel, "MARBLES", None, 1), None)
    m_cyl(m, -40, 0, 70, 34, 190, ms2, k.solid(2, C(190, 226, 240)), 8)
    m_cyl(m, -40, 0, 76, 190, 208, k.solid(2, steel), k.solid(2, dsteel), 8)
    for k2 in range(3):                      # marble ramp steps with rolling marbles
        m_box(m, 20, 150, -70 + k2 * 30, -30 + k2 * 30, 40 + k2 * 40, 62 + k2 * 40, k.solid(2, red), k.solid(2, cream))
        for q in range(2):
            m_cyl(m, 50 + q * 40, -50 + k2 * 30, 14, 62 + k2 * 40, 84 + k2 * 40, k.solid(2, blue), k.solid(2, blue), 6)
    m_box(m, 100, 110, -90, -80, 150, 250, k.solid(2, red), k.solid(2, red))

    # BLANKET CAMP (trick gadget)
    m = k.model("g_blanket"); blanket_tent(m, front=k.label(64, 32, 2, cream, ink, "CAMP", red, 2), sc=bl2, sd=k.solid(2, shade(blue, 0.7)))

    # TV AERIAL (trick gadget): an old TV set with a rabbit-ear aerial
    m = k.model("g_aerial")
    m_box(m, -130, 130, -50, 50, 0, 130, k.solid(2, dwood), k.solid(2, dwood),
          k.label(96, 48, 2, C(40, 44, 52), C(90, 220, 255), ["PLAY", "ROOM"], None), None)
    m_box(m, -105, 105, -54, -48, 24, 110, k.solid(2, C(30, 40, 60)), k.solid(2, C(60, 110, 170)))
    for (x0, x1, y0, y1) in ((-30, -150, 130, 300), (30, 150, 130, 300)):
        m_box(m, min(x0, x1), max(x0, x1), -6, 6, y0, y1, k.solid(2, steel), k.solid(2, steel))
    m_box(m, -36, 36, -30, 30, 130, 156, k.solid(2, dsteel), k.solid(2, steel))
    for sx in (-1, 1):
        m_box(m, sx * 140 - 18, sx * 140 + 18, -8, 8, 280, 316, k.solid(2, red), k.solid(2, red))
    m_box(m, 70, 100, -40, -30, 70, 84, k.solid(2, yel), k.solid(2, yel))

    # PILLOW TENT (trick gadget): two fat pillows leaning together like a tent
    m = k.model("g_pillow")
    m.face([(-160, 0, -80), (0, 200, -80), (0, 200, 80), (-160, 0, 80)], cp_b)
    m.face([(0, 200, -80), (160, 0, -80), (160, 0, 80), (0, 200, 80)], cp_r)
    m.tri([(-160, 0, -80), (160, 0, -80), (0, 200, -80)], cp_b, [(0.0, 1.0), (1.0, 1.0), (0.5, 0.0)])
    m.tri([(160, 0, 80), (-160, 0, 80), (0, 200, 80)], cp_r, [(0.0, 1.0), (1.0, 1.0), (0.5, 0.0)])
    m_box(m, -170, 170, -90, 90, 0, 12, k.solid(2, cream), k.solid(2, cloth))
    m_box(m, -34, 34, -40, 40, 180, 220, k.solid(2, yel), k.solid(2, yel))

    # PENCIL CUP (trick gadget): a big cup full of giant pencils
    m = k.model("g_pencil")
    def cup_paint(im):
        d = ImageDraw.Draw(im); fill(im, blue)
        rect(d, 0, 8, 64, 6, yel); rect(d, 0, 20, 64, 6, red); rect(d, 30, 0, 6, 32, white)
        ctext(d, 64, 13, "PENCILS", white)
    cs = k.slot(64, 32, 2, cup_paint)
    m_cyl(m, 0, 0, 86, 0, 170, cs, k.solid(2, shade(blue, 0.8)), 8)
    for i, (px, pz, col, hh) in enumerate(((-44, -24, red, 300), (8, 12, yel, 330), (46, -20, mat, 280), (-14, 34, red, 310), (32, 40, blue, 290))):
        m_cyl(m, px, pz, 12, 60, hh, k.solid(2, col), k.solid(2, col), 6)
        m_cyl(m, px, pz, 9, hh, hh + 28, k.solid(2, cream), k.solid(2, ink), 6)

    return {
        "floor": (tile, accent, kerb, kerb_top),
        "floor_dim": (0.64, 0.52),
        "scenery": ["cushion", "booktower", "blanket", "truck", "marbles", "pillow", "soldiers", "blocks", "sign"],
        "gad": {"CUSHION FORT": "g_cushion", "BOOK TOWER": "g_books", "TOY TRUCK": "g_truck", "MARBLE MINE": "g_marbles",
                "BLANKET CAMP": "g_blanket", "TV AERIAL": "g_aerial", "PILLOW TENT": "g_pillow", "PENCIL CUP": "g_pencil"},
    }


# ---------------------------------------------------------------- stage driver
def clear_of_all(x, z, loops, r=460):
    r2 = r * r
    for lp in loops:
        for pts in [lp["pts"]] + [b["pts"] for b in lp["br"]]:
            for (px, pz) in pts:
                if (px - x) ** 2 + (pz - z) ** 2 < r2:
                    return False
    return True


def place_scenery(loops, index, cfg, floor_bounds, ext=None):
    out = []
    for (li, bi, names, side, every, start, lat0, lat1, seed) in cfg:
        lp = loops[li]
        if bi is not None and bi >= len(lp["br"]):
            continue                       # the extra chicane-era branch this scenery row was cut for is gone
        pts = lp["pts"] if bi is None else lp["br"][bi]["pts"]
        # denser and closer than the first pass (the original packs props beside the lane to form rooms): props
        # stand about 420-650 units from the centre line; a big prop is pushed out along the radial so its body
        # stays at least 240 units from the centre line (clear of the 220 half-width drivable lane)
        edge = lat0 >= 280 and lat0 < 330       # board-edge dressing: an object on the board's outer ring cell (lat 300)
        every = max(4, int(round(every * 0.70)))
        if edge:
            l0 = lat0; l1 = lat1
        else:
            l0 = max(430, lat0 - 90); l1 = max(l0 + 140, lat1 - 120)
        cand = scenery_along(pts, names, index, 0, every=every, start=start, lat0=l0, lat1=l1, side=side, y=0, seed=seed)
        for c in cand:
            x, z = c["x"], c["z"]
            if edge:
                x = ((x + 50) // 100) * 100; z = ((z + 50) // 100) * 100      # the centre of its 100-unit cell
                if not (floor_bounds[0] + 200 <= x <= floor_bounds[2] - 200 and floor_bounds[1] + 200 <= z <= floor_bounds[3] - 200):
                    continue
                if any((o["x"] - x) ** 2 + (o["z"] - z) ** 2 < 150 * 150 for o in out):
                    continue
                c["x"] = x; c["z"] = z; c["variant"] = 0
                out.append(c); continue
            half = ext[c["model"]] if ext else 0.0
            if half:
                need = 240.0 + half
                for _pass in range(4):             # repeat: pushing out of one bend can come near another
                    best = None
                    for lq in loops:
                        for ppts in [lq["pts"]] + [b["pts"] for b in lq["br"]]:
                            for (px, pz) in ppts:
                                dd = (px - x) ** 2 + (pz - z) ** 2
                                if best is None or dd < best[0]:
                                    best = (dd, px, pz)
                    if best is None or best[0] >= need * need:
                        break
                    d = math.sqrt(best[0]) or 1.0
                    ux, uz = (x - best[1]) / d, (z - best[2]) / d
                    x = int(round(best[1] + ux * need)); z = int(round(best[2] + uz * need))
                if best is not None and best[0] < need * need:
                    continue                   # no room beside this stretch for a prop this wide: leave it out
            if not clear_of_all(x, z, loops, 420):
                continue
            if not (floor_bounds[0] + 200 <= x <= floor_bounds[2] - 200 and floor_bounds[1] + 200 <= z <= floor_bounds[3] - 200):
                continue
            if any((o["x"] - x) ** 2 + (o["z"] - z) ** 2 < 125 * 125 for o in out):
                continue
            c["x"] = x; c["z"] = z; c["variant"] = 0
            out.append(c)
    return out[:128]


def build_ribbons(loops, tile, accent, half=360, bright=False):
    """Floor strips along raised routes (branches that climb off y = 0).  Dark flat tones like the road tile so
    the raised lane stays part of the dark floor and the white dominoes read on it; a bright floor keeps its own
    light tones with a teal accent strip."""
    ca0, cb0 = floor_colours(tile)
    if bright:
        acc0 = accent.im.getpixel((0, 0))
        ca = shade(ca0, 0.92); cb = shade(ca0, 0.86)
        acc = shade(mix(ca0, acc0, 0.25), 0.92)
    else:
        ca = shade(ca0, 0.44); cb = shade(cb0, 0.36)
        acc = shade(accent.im.getpixel((0, 0)), 0.50)
    models = []
    for lp in loops:
        for pts, y in [(lp["pts"], lp["y"])] + [(b["pts"], b["y"]) for b in lp["br"]]:
            if y is None or max(abs(v) for v in y) == 0:
                continue
            n = len(pts); m = None; cnt = 0
            for i in range(0, n, 2):
                j = (i + 2) % n
                (ax, az), (bx, bz) = pts[i], pts[j]
                ya, yb = y[i] + 2, y[j] + 2
                dx, dz = bx - ax, bz - az
                L = math.hypot(dx, dz) or 1.0
                lx, lz = dz / L, -dx / L
                s = acc if ((i // 4) % 5 == 0) else (ca if ((i // 4) & 1) else cb)
                if m is None or cnt >= 16:
                    m = Model(); models.append(m); cnt = 0
                m.face([(ax + lx * half, ya, az + lz * half), (bx + lx * half, yb, bz + lz * half),
                        (bx - lx * half, yb, bz - lz * half), (ax - lx * half, ya, az - lz * half)], s)
                cnt += 1
    return models


THEMES = {
    1: (PALS_QM, theme_quickmart), 2: (PALS_TOY, theme_toystore), 3: (PALS_DINE, theme_diner),
    4: (PALS_ARC, theme_arcade), 5: (PALS_BEACH, theme_beach), 6: (PALS_TRAIN, theme_train),
    7: (PALS_FACT, theme_factory), 8: (PALS_BF, theme_battlefield),
}

# sub-folder on the disc, number of S files, floor name, props name, pal name, tex pattern, y256 name
STAGE_FILES = {
    1: ("", 3, "FLR1.BIN", "PRP1.BIN", "PAL1.BIN", "S1%d.BIN", "S1Y.BIN"),
    2: ("", 4, "FLR2.BIN", "PRP2.BIN", "PAL2.BIN", "S2%d.BIN", "S2Y.BIN"),
    3: ("", 4, "FLR3.BIN", "PRP3.BIN", "PAL3.BIN", "S3%d.BIN", "S3Y.BIN"),
    4: ("STG4", 4, "FLR4.BIN", "PRP4.BIN", "PAL4.BIN", "S4%d.BIN", "S4Y.BIN"),
    5: ("STG5", 4, "FLR5.BIN", "PRP5.BIN", "PAL5.BIN", "S5%d.BIN", "S5Y.BIN"),
    6: ("STG6", 4, "FLR6.BIN", "PRP6.BIN", "PAL6.BIN", "S6%d.BIN", "S6Y.BIN"),
    7: ("STG6", 4, "FLR7.BIN", "PRP7.BIN", "PAL7.BIN", "S7%d.BIN", "S7Y.BIN"),
    8: ("STG8", 4, "FLR8.BIN", "PRP8.BIN", "PAL8.BIN", "S8%d.BIN", "S8Y.BIN"),
}

# (loop index, branch index or None, model names, side (+1 left/outside, -1 right/inside), every, start,
#  lat0, lat1, seed)
SCEN_CFG = {
    1: [(0, None, ["shelf", "chiller", "milk", "counter", "cereal", "soda", "shelf2", "sign",
                   "produce", "basket", "freezer", "poster"], 1, 14, 5, 470, 760, 1),
        (0, None, ["shelf", "chiller", "milk", "cereal", "produce", "basket"], -1, 22, 12, 470, 640, 2),
        (0, 0, ["counter", "soda", "milk", "poster"], 1, 9, 3, 470, 560, 3),
        (0, 1, ["shelf2", "basket", "poster"], -1, 10, 3, 470, 560, 4),
        (0, None, ["milk", "cereal", "soda"], 1, 18, 9, 300, 300, 11),
        (0, None, ["milk", "cereal", "soda"], -1, 18, 12, 300, 300, 12)],
    2: [(0, None, ["shelf", "blocks", "teddy", "ball", "robot", "toybox", "shelf2", "sign"], 1, 15, 5, 470, 740, 1),
        (0, None, ["blocks", "toybox", "robot", "teddy", "ball"], -1, 20, 9, 470, 620, 2),
        (0, 0, ["blocks", "ball", "robot"], 1, 10, 4, 470, 560, 3),
        (0, 1, ["shelf", "toybox", "teddy"], -1, 10, 3, 470, 560, 4),
        (0, None, ["blocks", "ball"], 1, 18, 9, 300, 300, 11),
        (0, None, ["blocks", "ball"], -1, 18, 12, 300, 300, 12)],
    3: [(0, None, ["counter", "shelf", "stove", "ketchup", "fridge", "chefbox", "shelf2", "sign"], 1, 14, 4, 470, 700, 1),
        (0, None, ["counter", "stove", "chefbox", "shelf"], -1, 20, 8, 470, 600, 2),
        (0, 0, ["counter", "stove", "ketchup", "fridge"], -1, 10, 3, 470, 560, 3),
        (0, None, ["ketchup", "chefbox"], 1, 18, 9, 300, 300, 11),
        (0, None, ["ketchup", "chefbox"], -1, 18, 12, 300, 300, 12)],
    4: [(0, None, ["cabinet", "cabinet2", "cabinet3", "token", "claw", "dance", "sign"], 1, 14, 6, 470, 720, 1),
        (0, None, ["cabinet", "cabinet2", "cabinet3", "token"], -1, 18, 10, 470, 600, 2),
        (0, 0, ["cabinet", "sign", "cabinet2", "claw"], 1, 10, 3, 470, 560, 3),
        (0, None, ["token"], 1, 18, 9, 300, 300, 11),
        (0, None, ["token"], -1, 18, 12, 300, 300, 12)],
    5: [(0, None, ["hut", "umbrella", "ball", "icecream", "gull", "surfboard", "post", "sign"], 1, 15, 5, 470, 740, 1),
        (0, None, ["umbrella", "post", "hut", "ball"], -1, 24, 11, 470, 600, 2),
        (0, 0, ["post", "umbrella"], 1, 9, 3, 470, 560, 3),
        (0, 1, ["umbrella", "surfboard", "gull"], -1, 10, 3, 470, 560, 4),
        (0, None, ["ball", "gull"], 1, 18, 9, 300, 300, 11),
        (0, None, ["ball", "gull"], -1, 18, 12, 300, 300, 12)],
    6: [(0, None, ["loco", "carriage", "signal", "clock", "bench", "tickets", "luggage", "sign"], 1, 15, 6, 470, 760, 1),
        (0, None, ["bench", "tickets", "luggage", "clock", "signal"], -1, 20, 12, 470, 620, 2),
        (0, 0, ["signal", "luggage", "bench"], 1, 10, 4, 470, 560, 3),
        (0, None, ["tickets"], 1, 18, 9, 300, 300, 11),
        (0, None, ["tickets"], -1, 18, 12, 300, 300, 12)],
    7: [(0, None, ["press", "conveyor", "crate", "barrel", "pipes", "sign", "domhuge", "gantry"], 1, 7, 4, 520, 600, 1),
        (0, None, ["conveyor", "crate", "barrel", "pipes"], -1, 9, 6, 520, 620, 2),
        (1, None, ["conveyor", "crate", "barrel", "pipes", "press", "gantry"], 1, 7, 7, 560, 640, 3),
        (1, None, ["crate", "barrel", "pipes", "gantry"], -1, 9, 9, 560, 640, 4),
        (2, None, ["domhuge", "gantry", "press", "pipes", "conveyor", "crate"], 1, 7, 10, 600, 680, 5),
        (2, None, ["gantry", "pipes", "crate", "barrel"], -1, 9, 12, 600, 680, 6),
        (0, None, ["barrel"], 1, 16, 9, 300, 300, 11),
        (0, None, ["barrel"], -1, 16, 12, 300, 300, 12)],
    8: [(0, None, ["cushion", "booktower", "blanket", "truck", "marbles", "pillow", "soldiers", "blocks", "sign"], 1, 12, 5, 460, 700, 1),
        (0, None, ["blocks", "soldiers", "cushion", "booktower", "pillow", "truck", "marbles"], -1, 10, 3, 460, 640, 2),
        (0, 0, ["blocks", "soldiers", "truck", "marbles"], 1, 9, 3, 460, 560, 3),
        (0, None, ["blocks", "marbles", "soldiers"], 1, 18, 9, 300, 300, 11),
        (0, None, ["blocks", "marbles", "soldiers"], -1, 18, 12, 300, 300, 12)],
}

# Stage 1 was the library asset set; it is now the QUICK MART, with its own words.
STAGE1 = dict(
    title="QUICK MART",
    sub="OPEN ALL NIGHT",
    blurb=["RUN THE AISLES OF THE GIANT QUICK MART.", "LAY A LINE PAST THE SHELVES AND THE TILL."],
    tricks=["SODA TOWER", "REGISTER JACKPOT", "CART RUN", "SLUSHIE GEYSER", "FIREWORKS", "ICE CREAM FREEZE", "BARCODE SCAN"],
    branch="STOCKROOM DETOUR",
    rivals=["SODA", "CHIPS", "MILK", "CEREAL", "CART", "TILL", "SLUSH", "DONUT", "PIZZA", "COFFEE"],
)


def rename_stage1(doc):
    doc["title"] = STAGE1["title"]
    doc["sub"] = STAGE1["sub"]
    doc["blurb"] = list(STAGE1["blurb"])
    for t, nm in zip(doc.get("tricks", []), STAGE1["tricks"]):
        t["name"] = nm
    if doc.get("branches"):
        doc["branches"][0]["name"] = STAGE1["branch"]      # the original stockroom detour keeps its name
    for r, nm in zip(doc.get("rivals", []), STAGE1["rivals"]):
        r["name"] = nm


# cutscene reaction of each trick switch's gadget (src/main.c FX kinds; also the editor's dropdown).
# The design plan's routines: a tower tips, a cart or train runs along the track, a spray or firework bursts,
# a lift or claw rises, a flipper/crane/arm swings, a toaster/jack pops, a register/top spins.
GAD_FX = {
    "SODA TOWER": "topple", "REGISTER JACKPOT": "spin", "CART RUN": "slide", "SLUSHIE GEYSER": "burst",
    "FIREWORKS": "burst", "ICE CREAM FREEZE": "hop", "BARCODE SCAN": "swing",
    "JACK IN THE BOX": "hop", "WIND-UP ROBOTS": "slide", "TRAIN SET": "slide", "BLOCK TOWER": "topple",
    "ROCKING HORSE": "swing", "TEDDY TOSS": "burst", "YO-YO": "hop", "SPINNING TOP": "spin",
    "TOASTER POP": "hop", "KETTLE WHISTLE": "hop", "PANCAKE FLIP": "swing", "PLATE STACK": "topple",
    "KETCHUP SQUIRT": "burst", "FRIDGE DOOR": "swing", "BLENDER SPIN": "spin", "MOP BUCKET": "slide",
    "EGG CRACK": "hop",
    "PINBALL FLIPPER": "swing", "CLAW MACHINE": "rise", "DANCE PAD": "spin", "AIR HOCKEY": "slide",
    "BOWLING ALLEY": "slide", "WHACK-A-MOLE": "hop", "HIGH-SCORE BOARD": "spin", "CHANGE MACHINE": "burst",
    "JOYSTICK": "swing",
    "SANDCASTLE WAVE": "topple", "BEACH BALL": "hop", "ICE CREAM CART": "slide", "SURFBOARD SLIDE": "slide",
    "DECK CHAIR FOLD": "topple", "PIER CRANE": "swing", "GULL SWARM": "burst", "HOT DOG STAND": "spin",
    "LIFEGUARD CHAIR": "rise",
    "TURNSTILE SPIN": "spin", "DEPARTURE BOARD": "spin", "TICKET PUNCH": "hop", "LUGGAGE CART": "slide",
    "SIGNAL ARM": "swing", "PLATFORM CLOCK": "spin", "MODEL LOCOMOTIVE": "slide", "BUFFER STOP": "swing",
    "PORTER BELL": "hop", "STEAM VENT": "burst",
    "CONVEYOR BELT": "slide", "SORTING ARM": "swing", "PAINT SPRAY": "burst", "PACKING CRATE": "hop",
    "STACKER": "rise", "KILN DOOR": "swing", "STAMPING PRESS": "hop", "QUALITY ARM": "swing",
    "PALLET LIFT": "rise", "GIANT STAMP": "hop", "GANTRY CRANE": "swing", "MASTER SWITCH": "topple",
    "MOTHER DOMINO": "topple",
    "CUSHION FORT": "topple", "BOOK TOWER": "topple", "TOY TRUCK": "slide", "MARBLE MINE": "burst",
    "BLANKET CAMP": "swing", "TV AERIAL": "spin", "PILLOW TENT": "rise", "PENCIL CUP": "burst",
}


# ---------------------------------------------------------------- gadget picture for the trick tile
def icon_paint(k, model, size=32):
    """Paint a front-view picture of a gadget model into a size x size slot: the trick tile prints this picture, so a
    trigger tile shows the gadget it affects (the original's trick tiles show a picture of the affected thing).
    Every face is sampled from its own atlas texture and flat faces take their colour; far faces go first."""
    def paint(im):
        W, H = im.size
        for yy in range(H):
            for xx in range(W):
                im.putpixel((xx, yy), (18, 22, 40))
        slots = list(k.a.slots)          # a face's slot is the one whose rect holds its first uv corner
        vs = model.v
        xs = [v[0] for v in vs]; ys = [v[1] for v in vs]
        sc = min((W - 2) / max(max(xs) - min(xs), 1), (H - 2) / max(max(ys) - min(ys), 1))
        ox = W / 2 - (min(xs) + max(xs)) / 2 * sc; oy = H / 2 + (min(ys) + max(ys)) / 2 * sc

        def P(i):
            v = vs[i]
            return (ox + v[0] * sc, oy - v[1] * sc, v[2])
        L = (-0.35, 0.55, -0.76); ll = math.sqrt(sum(c * c for c in L))
        faces = []
        for (quad, tex, idx, uv, tsb, clut, rgb) in model.p:
            n = 4 if quad else 3
            pts = [P(idx[q]) for q in range(n)]
            e1 = (pts[1][0] - pts[0][0], pts[1][1] - pts[0][1], pts[1][2] - pts[0][2])
            e2 = (pts[2][0] - pts[0][0], pts[2][1] - pts[0][1], pts[2][2] - pts[0][2])
            nx = e1[1] * e2[2] - e1[2] * e2[1]; ny = e1[2] * e2[0] - e1[0] * e2[2]; nz = e1[0] * e2[1] - e1[1] * e2[0]
            ln = math.sqrt(nx * nx + ny * ny + nz * nz) or 1.0
            d = (nx * L[0] + ny * L[1] + nz * L[2]) / (ln * ll)
            sh = 0.62 + 0.38 * (d if d > 0 else -0.5 * d)      # a little light from the upper left front
            slot = None
            if tex:
                u_ = uv[0]; v_ = uv[1]
                for s in slots:
                    if 5 + s.page == (tsb & 31) and (((480 + s.pal) << 6) | 4) == (clut & 0xffff) and \
                       s.x <= u_ <= s.x + s.w and s.y <= v_ <= s.y + s.h:
                        slot = s; break
            faces.append((sum(p[2] for p in pts) / n, pts, uv, slot, rgb, sh))
        faces.sort(key=lambda f: -f[0])
        for _, pts, uv, slot, rgb, sh in faces:
            tris = [(0, 1, 2)] if len(pts) == 3 else [(0, 1, 2), (0, 2, 3)]
            for (a, b, c) in tris:
                A, B, C = pts[a], pts[b], pts[c]
                den = (B[1] - C[1]) * (A[0] - C[0]) + (C[0] - B[0]) * (A[1] - C[1])
                if abs(den) < 1e-6:
                    continue
                x0 = max(0, int(min(A[0], B[0], C[0]))); x1 = min(W - 1, int(max(A[0], B[0], C[0])) + 1)
                y0 = max(0, int(min(A[1], B[1], C[1]))); y1 = min(H - 1, int(max(A[1], B[1], C[1])) + 1)
                ua = (uv[a * 2], uv[a * 2 + 1]); ub = (uv[b * 2], uv[b * 2 + 1]); uc = (uv[c * 2], uv[c * 2 + 1])
                for yy in range(y0, y1 + 1):
                    for xx in range(x0, x1 + 1):
                        fx = xx + 0.5; fy = yy + 0.5
                        w0 = ((B[1] - C[1]) * (fx - C[0]) + (C[0] - B[0]) * (fy - C[1])) / den
                        w1 = ((C[1] - A[1]) * (fx - C[0]) + (A[0] - C[0]) * (fy - C[1])) / den
                        w2 = 1.0 - w0 - w1
                        if w0 < -0.001 or w1 < -0.001 or w2 < -0.001:
                            continue
                        if slot is not None:
                            u = w0 * ua[0] + w1 * ub[0] + w2 * uc[0]; v = w0 * ua[1] + w1 * ub[1] + w2 * uc[1]
                            sx = min(slot.w - 1, max(0, int(u - slot.x))); sy = min(slot.h - 1, max(0, int(v - slot.y)))
                            col = slot.im.getpixel((sx, sy))
                            if isinstance(col, int):
                                col = (col, col, col)
                            r, g, bl = col
                        else:
                            r, g, bl = rgb
                        im.putpixel((xx, yy), (min(255, int(r * sh)), min(255, int(g * sh)), min(255, int(bl * sh))))
    return paint


def fix_trick_props(doc, gad, names, icons=None):
    icons = icons or {}
    lists = []
    if "parts" in doc:
        for p in doc["parts"]:
            lists.append(p.get("tricks", []))
            lists += [b.get("tricks", []) for b in p.get("branches", [])]
    else:
        lists.append(doc.get("tricks", []))
        lists += [b.get("tricks", []) for b in doc.get("branches", [])]
    for lst in lists:
        for t in lst:
            key = t["name"].upper()
            if key not in gad:
                raise SystemExit("no gadget model for trick %r" % t["name"])
            t["prop"] = names[gad[key]]
            # the trick's cutscene motion (fx, fa, fb) is authored in the stage JSON and is NOT touched here:
            # an art pass must not reset the motion data the gameplay pass wrote.
            sl = icons.get(gad[key])
            if sl is not None:
                # the gadget's picture for the trick tile: [tpage word, clut, u0, v0, u1, v1] in texture-page pixels
                t["icon"] = [5 + sl.page, ((480 + sl.pal) << 6) | 4, sl.x, sl.y, sl.x + sl.w - 1, sl.y + sl.h - 1]


def preview_map(path, loops, scenery, floor_bounds):
    xs = []; zs = []
    for lp in loops:
        for pts in [lp["pts"]] + [b["pts"] for b in lp["br"]]:
            xs += [p[0] for p in pts]; zs += [p[1] for p in pts]
    xs += [floor_bounds[0], floor_bounds[2]]; zs += [floor_bounds[1], floor_bounds[3]]
    x0, x1, z0, z1 = min(xs) - 200, max(xs) + 200, min(zs) - 200, max(zs) + 200
    W = 900; sc = (W - 20) / max(x1 - x0, 1); H = int((z1 - z0) * sc) + 20
    if H > 1400:
        sc = 1380.0 / (z1 - z0); W = int((x1 - x0) * sc) + 20; H = 1400
    im = Image.new("RGB", (max(W, 40), max(H, 40)), (16, 16, 16)); d = ImageDraw.Draw(im)
    def P(x, z):
        return (10 + (x - x0) * sc, 10 + (z - z0) * sc)
    d.rectangle([P(floor_bounds[0], floor_bounds[1]), P(floor_bounds[2], floor_bounds[3])], outline=(0, 120, 0))
    col = [(255, 255, 255), (80, 160, 255), (255, 200, 60), (255, 90, 90)]
    for li, lp in enumerate(loops):
        for j, pts in enumerate([lp["pts"]] + [b["pts"] for b in lp["br"]]):
            xy = [P(p[0], p[1]) for p in pts]
            d.line(xy + [xy[0]], fill=col[j % 4], width=3)
            for (px, pz) in pts[::8]:
                cx, cy = P(px, pz)
                d.ellipse([cx - 2, cy - 2, cx + 2, cy + 2], fill=col[j % 4])
    for s in scenery:
        cx, cy = P(s["x"], s["z"])
        d.rectangle([cx - 3, cy - 3, cx + 3, cy + 3], fill=(255, 60, 220))
    d.text((8, 8), "stage map: white=loop blue=branch green=floor pink=scenery", fill=(200, 200, 200))
    im.save(path)


def build_stage(n, preview=None, update=True):
    pals, fn = THEMES[n]
    sub, ntex, floor_n, props_n, pal_n, texpat, y_n = STAGE_FILES[n]
    outdir = OUT                 # local names: floor4.bin, s4_0.bin, ... all in build_assets_local (see iso.xml)
    os.makedirs(outdir, exist_ok=True)
    atlas = Atlas(ntex * 2, pals)
    k = Kit(atlas)
    add_domino(k)
    add_pad(k)
    th = fn(k)
    st, loops = stage_loops(n)
    names = k.names
    for nm in th["scenery"]:
        if nm not in names:
            raise SystemExit("stage %d: scenery model %r was not built" % (n, nm))
    for tn, mn in th["gad"].items():
        if mn not in names:
            raise SystemExit("stage %d: gadget %r model %r was not built" % (n, tn, mn))
    icons = {}
    for mn in th["gad"].values():
        if mn not in icons:
            icons[mn] = k.a.add(32, 32, 0, icon_paint(k, k.props[names[mn]]))
    bounds = bounds_of(loops)
    fb = th.get("floor_bright", False)
    dim = th.get("floor_dim")
    fl_models, fl_bounds = build_floor(atlas, bounds, *th["floor"], loops=loops, bright=fb, dim=dim, flat=th.get("floor_flat", False))
    ribs = build_ribbons(loops, th["floor"][0], th["floor"][1], bright=fb)
    ext = []
    for mdl in k.props:
        if mdl.v:
            xs = [v[0] for v in mdl.v]; zs = [v[2] for v in mdl.v]
            ext.append(math.hypot(max(xs) - min(xs), max(zs) - min(zs)) / 2.0)
        else:
            ext.append(0.0)
    scenery = place_scenery(loops, names, SCEN_CFG[n], fl_bounds, ext)
    rugs = build_rugs(atlas, loops, st, th["floor"][0], th["floor"][1], runner=not fb)
    shadows = build_shadows(k, scenery, floor_colours(th["floor"][0])[0], fb)
    floor_models = fl_models + ribs + rugs + shadows
    loc = "" if n == 1 else str(n)       # local names CMakeLists.txt / iso.xml read (floor.bin, s1_0.bin, ...)
    lfloor = "floor%s.bin" % loc; lprops = "props%s.bin" % loc; lpal = "pal%s.bin" % loc
    ltex = "s%d_%%d.bin" % n; ly = "s%d_y256.bin" % n
    fp = os.path.join(outdir, lfloor); pp = os.path.join(outdir, lprops)
    palp = os.path.join(outdir, lpal); yp = os.path.join(outdir, ly)
    fdata = pack_models(floor_models); pdata = pack_models(k.props)
    open(fp, "wb").write(fdata)
    open(pp, "wb").write(pdata)
    atlas.save([os.path.join(outdir, ltex % i) for i in range(ntex)])
    write_palette(palp, pals)
    write_y256(yp)
    if update:
        path = os.path.join(STAGES_DIR, "stage%02d.json" % n)
        doc = json.load(open(path))
        if n == 1:
            rename_stage1(doc)
        jsub = (sub + "\\") if sub else ""
        doc["assets"] = {"floor": jsub + floor_n, "props": jsub + props_n,
                         "tex": [jsub + (texpat % i) for i in range(ntex)],
                         "y256": jsub + y_n, "y256_x": 320, "char_x": 832, "char_y": 0, "char_tp": 13,
                         "pal": jsub + pal_n}
        doc["props"] = {"domino": 0, "pad": 1, "side": 470, "dom_dy": 0}
        doc["scenery"] = scenery
        fix_trick_props(doc, th["gad"], names, icons)
        with open(path, "w") as f:
            json.dump(doc, f, indent=2)
            f.write("\n")
    if preview:
        os.makedirs(preview, exist_ok=True)
        preview_map(os.path.join(preview, "stage%02d_map.png" % n), loops, scenery, fl_bounds)
        # texture sheet preview (all S files side by side, 4bpp -> RGB with the stage palette)
        sheets = []
        for i in range(ntex):
            raw = open(os.path.join(outdir, ltex % i), "rb").read()
            im = Image.new("RGB", (512, 256))
            px = im.load()
            for y in range(256):
                for x in range(512):
                    pg = x // 256; xx = x % 256
                    b = raw[y * 256 + pg * 128 + (xx >> 1)]
                    idx = (b >> 4) if (xx & 1) == 0 else (b & 15)
                    px[x, y] = pals[0][idx]
            sheets.append(im)
        big = Image.new("RGB", (512 * ntex, 256))
        for i, im in enumerate(sheets):
            big.paste(im, (i * 512, 0))
        big.save(os.path.join(preview, "stage%02d_tex.png" % n))
    return "props=%d floor_models=%d quads=%d scenery=%d slots=%d pages=%d/%d floor=%dKB props=%dKB" % (
        len(k.props), len(floor_models), sum(len(m.p) for m in floor_models), len(scenery), len(atlas.slots),
        (atlas.page + 1), ntex * 2, len(fdata) // 1024, len(pdata) // 1024)


def main():
    args = sys.argv[1:]
    only = None; preview = None; update = True
    i = 0
    while i < len(args):
        if args[i] == "--only":
            only = int(args[i + 1]); i += 2
        elif args[i] == "--preview":
            preview = args[i + 1]; i += 2
        elif args[i] == "--no-json":
            update = False; i += 1
        else:
            raise SystemExit("unknown argument: " + args[i])
    os.makedirs(OUT, exist_ok=True)
    for n in ([only] if only else [1, 2, 3, 4, 5, 6, 7, 8]):
        print("stage %d: %s" % (n, build_stage(n, preview, update)))


if __name__ == "__main__":
    main()
