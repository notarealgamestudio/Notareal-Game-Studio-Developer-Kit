"""Goodwill: everything for the Mode 7 screens (the opening flyover over the plaza and Cruisin the Planet).

The screen is split by HDMA (the F-Zero layout): scanlines 0..71 are Mode 1 (BG2 = a skyline panorama painted
from the user's photos, BG3 = text), scanlines 72..223 are Mode 7 (the ground plane, rotated and in perspective).

Perspective (chase camera, eye height H texels, focal length F):
    y' = SY - HZ        distance to the ground D = H*F/y'      lateral scale s = H/y' = D/F
For a heading th (0 = north / up the map, clockwise) with forward f = (sin, -cos) and right r = (cos, sin):
    A = s*cos  B = t*sin  C = s*sin  D = -t*cos      with t = D/y' = H*F/y'^2
and M7X/M7Y = the camera, M7HOFS = camX-128, M7VOFS = camY-HZ.  A ROM table per heading per register means the
CPU never multiplies: every frame the NMI just points the four HDMA channels at the right tables.
Since cos(th+64) = -sin(th), only two families are stored (s*cos phi and t*cos phi for all 256 phi):
    A = S[th]   C = S[th-64]   B = T[th-64]   D = T[th+128]
"""
from __future__ import annotations

import math
import random
import sys

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, "tools")
from snesgfx import pal_bytes  # noqa: E402

HZ = 62            # vanishing line
SKY_LINES = 72     # Mode 1 band (skyline + HUD); ground from here
H = 96             # camera height in texels
F = 112            # focal length in pixels (field of view ~97 degrees)
M7_FIRST = 192     # Mode 7 ground colours 192..255 (sprites keep 128..191, BG3 text 0..31, skyline 64..127)
M7_COLS = 64
SKY_PAL0 = 4       # skyline uses BG palettes 4..7


def palb(cols, n):
    cols = [tuple(int(v) for v in c) for c in cols][:n]
    cols += [(0, 0, 0)] * (n - len(cols))
    return pal_bytes(cols)


# ---------------------------------------------------------------- perspective tables
def fx88(v):
    v = int(round(v * 256))
    v = max(-32768, min(32767, v))
    return v & 0xFFFF


def scale_rows():
    s, t = [], []
    for sy in range(SKY_LINES, 224):
        yp = sy - HZ
        s.append(H / yp)
        t.append(H * F / (yp * yp))
    return s, t


def hdma_table(vals):
    """HDMA mode 2 (two writes to one register) table: one held entry over the sky band, then per-line values."""
    out = bytearray([SKY_LINES, 0, 1])          # sky: write 0x0100 once (identity), hold 72 lines
    i = 0
    while i < len(vals):
        n = min(127, len(vals) - i)
        out.append(0x80 | n)
        for v in vals[i:i + n]:
            w = fx88(v)
            out += bytes((w & 255, w >> 8))
        i += n
    out.append(0)
    return bytes(out)


def families():
    s, t = scale_rows()
    S, T = [], []
    for phi in range(256):
        c = math.cos(phi * math.pi / 128)
        S.append(hdma_table([v * c for v in s]))
        T.append(hdma_table([v * c for v in t]))
    return S, T


def sin_table():
    return [int(round(math.sin(a * math.pi / 128) * 256)) & 0xFFFF for a in range(256)]


# ---------------------------------------------------------------- generic image -> SNES helpers
def snes_col(c):
    return (c[0] >> 3 << 3, c[1] >> 3 << 3, c[2] >> 3 << 3)


def quantize(img, n):
    q = img.convert("RGB").quantize(colors=n, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = list(q.getpalette()[: n * 3])
    pal += [0] * (n * 3 - len(pal))
    cols = [tuple(pal[i * 3:i * 3 + 3]) for i in range(n)]
    return np.array(q, dtype=np.int32), cols


def tiles8(idx):
    h, w = idx.shape
    return [idx[y:y + 8, x:x + 8].copy() for y in range(0, h, 8) for x in range(0, w, 8)], w // 8, h // 8


def limit_tiles(tiles, cols, n, keep_first=None):
    """At most n unique tiles: exact duplicates first, then k-means on colours (each cluster keeps a real tile)."""
    uniq = {}
    for t in tiles:
        uniq.setdefault(t.tobytes(), t)
    keys = list(uniq)
    if keep_first is not None:
        kb = keep_first.tobytes()
        if kb in keys:
            keys.remove(kb)
        keys.insert(0, kb)
        uniq[kb] = keep_first
    if len(keys) <= n:
        lut = {k: i for i, k in enumerate(keys)}
        return [uniq[k] for k in keys], [lut[t.tobytes()] for t in tiles]
    from sklearn.cluster import MiniBatchKMeans
    cnt = {}
    for t in tiles:
        k = t.tobytes()
        cnt[k] = cnt.get(k, 0) + 1
    pal = np.array(cols, dtype=np.float32)
    rest = keys[1:] if keep_first is not None else keys
    m = n - (1 if keep_first is not None else 0)
    vec = np.array([pal[uniq[k]].reshape(-1) for k in rest])
    w = np.array([cnt.get(k, 1) for k in rest], dtype=np.float32)
    km = MiniBatchKMeans(n_clusters=m, n_init=3, random_state=1, batch_size=2048).fit(vec, sample_weight=w)
    reps = [] if keep_first is None else [keep_first]
    off = len(reps)
    for c in range(m):
        mem = np.where(km.labels_ == c)[0]
        if len(mem) == 0:
            reps.append(reps[-1] if reps else uniq[rest[0]])
            continue
        d = ((vec[mem] - km.cluster_centers_[c]) ** 2).sum(1)
        reps.append(uniq[rest[mem[d.argmin()]]])
    lut = {k: int(km.labels_[i]) + off for i, k in enumerate(rest)}
    if keep_first is not None:
        lut[keys[0]] = 0
    return reps, [lut[t.tobytes()] for t in tiles]


def m7_pack(img, tile0=None):
    """1024x1024 RGB -> (map 16384 bytes, chars 16384 bytes, colours list of 72, preview image)."""
    idx, cols = quantize(img, M7_COLS)
    tiles, tw, th = tiles8(idx)
    k0 = None
    if tile0 is not None:
        k0 = idx[tile0[1]:tile0[1] + 8, tile0[0]:tile0[0] + 8].copy()
    reps, nums = limit_tiles(tiles, cols, 256, keep_first=k0)
    tmap = bytearray(128 * 128)
    for k, nn in enumerate(nums):
        tmap[(k // tw) * 128 + (k % tw)] = nn
    chars = bytearray()
    for t in reps:
        chars += bytes(int(v) + M7_FIRST for v in t.reshape(-1))
    chars += bytes(256 * 64 - len(chars))
    # preview of what the SNES will hold
    prev = np.zeros((1024, 1024, 3), np.uint8)
    pc = np.array([snes_col(c) for c in cols], np.uint8)
    for k, nn in enumerate(nums):
        y, x = (k // tw) * 8, (k % tw) * 8
        prev[y:y + 8, x:x + 8] = pc[reps[nn]]
    return bytes(tmap), bytes(chars), cols, Image.fromarray(prev)


def bg_pack(img, npal=4, pal0=SKY_PAL0, max_tiles=352, base_tile=160):
    """A Mode 1 4bpp picture (w x h multiple of 8) -> tiles, 64-wide map words, palettes (npal x 16 colours).
       Tiles are grouped into npal palettes by colour (k-means on tile histograms)."""
    from sklearn.cluster import KMeans
    w, h = img.size
    idx, cols = quantize(img, npal * 15)
    tiles, tw, th = tiles8(idx)
    hist = np.zeros((len(tiles), len(cols)), np.float32)
    for i, t in enumerate(tiles):
        for v in np.unique(t):
            hist[i, v] = 1
    km = KMeans(n_clusters=npal, n_init=4, random_state=2).fit(hist)
    rgb = np.array(cols, np.float32)
    pals = []
    remap = []
    for g in range(npal):
        used = sorted(set(int(v) for i, t in enumerate(tiles) if km.labels_[i] == g for v in np.unique(t)))
        if len(used) > 15:
            # too many colours in this group: merge to 15 by k-means in RGB
            k2 = KMeans(n_clusters=15, n_init=3, random_state=3).fit(rgb[used])
            p = [tuple(int(c) for c in k2.cluster_centers_[j]) for j in range(15)]
            m = {u: 1 + int(k2.labels_[i]) for i, u in enumerate(used)}
        else:
            p = [cols[u] for u in used]
            m = {u: 1 + i for i, u in enumerate(used)}
        pals.append([(0, 0, 0)] + p + [(0, 0, 0)] * (15 - len(p)))
        remap.append(m)
    loc = []
    for i, t in enumerate(tiles):
        g = int(km.labels_[i])
        loc.append((g, np.vectorize(lambda v: remap[g].get(int(v), 1))(t).astype(np.int32)))
    # dedupe (with flips), then limit
    uniq, words = {}, []
    allt = []
    for g, t in loc:
        found = None
        for fx in (0, 1):
            for fy in (0, 1):
                tt = t[:, ::-1] if fx else t
                tt = tt[::-1, :] if fy else tt
                key = (g, tt.tobytes())
                if key in uniq:
                    found = (uniq[key], fx, fy)
                    break
            if found:
                break
        if not found:
            uniq[(g, t.tobytes())] = len(allt)
            allt.append(t)
            found = (len(allt) - 1, 0, 0)
        words.append((g, found))
    if len(allt) > max_tiles:
        # merge: cluster tile pixels (palette-local indices, so only within a group)
        flat = [pals[0][0]]
        reps, nums = limit_tiles(allt, [(v * 16, v * 16, v * 16) for v in range(16)], max_tiles)
        allt = reps
        words = [(g, (nums[n], fx, fy)) for g, (n, fx, fy) in words]
    tb = bytearray()            # sprite tiles 0..159 come first in the same 512-tile area ($6000)
    for t in allt:
        tb += tile4(t)
    mp = []
    for k, (g, (n, fx, fy)) in enumerate(words):
        mp.append((n + base_tile) | ((pal0 + g) << 10) | (fx << 14) | (fy << 15))
    return bytes(tb), mp, tw, th, pals


def tile4(t):
    b = bytearray(32)
    for y in range(8):
        for x in range(8):
            v = int(t[y, x])
            bit = 7 - x
            for p in range(4):
                if v >> p & 1:
                    b[(p >> 1) * 16 + y * 2 + (p & 1)] |= 1 << bit
    return bytes(b)


def map64(mp, tw, th, rows=32):
    """Map words in a 64x32 SNES map layout (two 32x32 screens side by side)."""
    out = [0] * (64 * rows)
    for y in range(th):
        for x in range(tw):
            sx, scr = x % 32, x // 32
            out[scr * 1024 + y * 32 + sx] = mp[y * tw + x]
    b = bytearray()
    for w in out:
        b += bytes((w & 255, w >> 8))
    return bytes(b)


def render_m7(chars, tmap, cols, cx, cy, th, size=(256, 224), sky=None):
    """Python model of the hardware with the same tables: for previews and for checking the maths."""
    pc = np.array([(0, 0, 0)] * M7_FIRST + [snes_col(c) for c in cols] + [(0, 0, 0)] * 176, np.uint8)
    ch = np.frombuffer(chars, np.uint8).reshape(256, 8, 8)
    tm = np.frombuffer(tmap, np.uint8).reshape(128, 128)
    s, t = scale_rows()
    out = np.zeros((224, 256, 3), np.uint8)
    if sky is not None:
        out[:SKY_LINES] = np.array(sky)[:SKY_LINES, :256]
    sn, cs = math.sin(th * math.pi / 128), math.cos(th * math.pi / 128)
    sx = np.arange(256) - 128
    for i, sy in enumerate(range(SKY_LINES, 224)):
        A, B, C, D = s[i] * cs, t[i] * sn, s[i] * sn, -t[i] * cs
        yy = sy - HZ
        X = (A * sx + B * yy + cx).astype(int)
        Y = (C * sx + D * yy + cy).astype(int)
        inside = (X >= 0) & (X < 1024) & (Y >= 0) & (Y < 1024)
        Xc, Yc = np.clip(X, 0, 1023), np.clip(Y, 0, 1023)
        tn = tm[Yc >> 3, Xc >> 3]
        tn = np.where(inside, tn, 0)
        px = ch[tn, np.where(inside, Yc & 7, Y & 7), np.where(inside, Xc & 7, X & 7)]
        out[sy] = pc[px]
    return Image.fromarray(out)


# ---------------------------------------------------------------- the plaza as a Mode 7 world
def plaza_world(plaza_area):
    """The plaza (64x48 metatiles = 1024x768) as the Mode 7 ground.  The buildings are trimmed off the ground: where
       a store stands there is only the grass and trees behind it, so the stores exist only standing up, on the
       skyline (the Mode 1 band above the horizon).  Prince Royal Dr runs on past the bottom of the map."""
    import preview_map
    im = preview_map.render_area(plaza_area).convert("RGB")
    world = Image.new("RGB", (1024, 1024), (100, 160, 76))
    world.paste(im, (0, 0))
    d = ImageDraw.Draw(world)
    rnd = random.Random(3)

    def grassy(x0, y0, x1, y1, trees=0):
        d.rectangle((x0, y0, x1, y1), fill=(100, 160, 76))
        for _ in range((x1 - x0) * (y1 - y0) // 40):
            x, y = rnd.randrange(x0, x1 + 1), rnd.randrange(y0, y1 + 1)
            d.point((x, y), fill=rnd.choice([(84, 140, 68), (116, 176, 84)]))
        for _ in range(trees):
            x, y, r = rnd.randrange(x0 + 8, x1 - 8), rnd.randrange(y0 + 8, y1 - 8), rnd.randrange(6, 11)
            d.ellipse((x - r + 2, y - r + 3, x + r + 2, y + r + 3), fill=(60, 104, 56))
            d.ellipse((x - r, y - r, x + r, y + r), fill=(52, 116, 64))
            d.ellipse((x - r + 2, y - r + 1, x + r - 4, y + r - 5), fill=(84, 148, 76))

    grassy(64, 0, 1023, 111, 40)             # north row and the field behind it
    grassy(80, 640, 1023, 1023, 60)          # south row, behind it, and below the map
    grassy(848, 0, 1023, 767, 30)            # Blakewood Apartments' blocks
    # Prince Royal Dr carries on south
    road = world.crop((0, 600, 64, 768))
    for y in range(768, 1024, 168):
        world.paste(road, (0, y))
    # the drive-thru lane along Goodwill's road side, with the bell strip across it
    d.rectangle((64, 560, 79, 720), fill=(92, 92, 102))
    for _ in range(300):
        d.point((rnd.randrange(64, 80), rnd.randrange(560, 720)), fill=rnd.choice([(80, 80, 90), (104, 104, 114)]))
    d.rectangle((64, 621, 79, 626), fill=(24, 20, 28))
    d.line((64, 620, 79, 620), fill=(248, 208, 64))
    d.line((64, 627, 79, 627), fill=(248, 208, 64))
    for x in range(65, 80, 4):
        d.rectangle((x, 623, x + 1, 624), fill=(176, 176, 188))
    return world


# ---------------------------------------------------------------- the storefront that stands on the ground
# The opening's close shots use one fixed camera: (FAC_CX, FAC_CY) facing due south.  The south row's front edge
# (y = 640) is then exactly F texels ahead, so it falls on one scanline (FAC_SPLIT) and the scale there is 1:1.
# Above that line the screen is Mode 1 and BG2 shows this picture: the front of Goodwill drawn 1 pixel per texel,
# column sx = world x (FAC_CX + 128 - sx), so the standing building meets the ground exactly where it stands.
FAC_CX, FAC_FRONT = 128, 640
FAC_CY = FAC_FRONT - F
FAC_SPLIT = HZ + H * F // F          # 158


def facade_view():
    W, Hh = 256, FAC_SPLIT
    img = Image.new("RGB", (W, 160))      # two spare rows below the split line keep it a whole number of tiles
    sky_gradient(img, (84, 140, 228), (196, 220, 244), 0, Hh)
    ImageDraw.Draw(img).rectangle((0, Hh, W, 159), fill=(92, 92, 102))
    clouds(img, 9, 6, 6, 60)
    d = ImageDraw.Draw(img)
    base = Hh - 1

    def sx_of(x):
        return FAC_CX + 128 - x

    # the ground runs back to the tree line; nothing below the trees is sky
    tline = base - 46
    d.rectangle((0, tline - 2, W, base), fill=(100, 160, 76))
    for k in range(500):
        xx = random.Random(k).randrange(0, W)
        yy = random.Random(k + 999).randrange(tline, base)
        d.point((xx, yy), fill=(84, 140, 68))

    # Prince Royal Dr and the drive-thru lane run away south and disappear into the trees
    vx = sx_of(32)

    def at_trees(xb):
        return xb + (vx - xb) * (base - tline) / (base - HZ)

    for (xa, xb, col) in ((sx_of(80), sx_of(64), (176, 172, 164)), (sx_of(64), sx_of(0), (92, 92, 102))):
        d.polygon([(xa, base), (xb, base), (at_trees(xb), tline), (at_trees(xa), tline)], fill=col)
    for k in range(5):
        t0, t1 = k / 5.0, (k + 0.45) / 5.0
        ya, yb = base - (base - tline) * t0, base - (base - tline) * t1
        xa = sx_of(32) + (at_trees(sx_of(32)) - sx_of(32)) * t0
        xb = sx_of(32) + (at_trees(sx_of(32)) - sx_of(32)) * t1
        d.line((xa, ya, xb, yb), fill=(240, 208, 72))
    # the tree line across the back, over the far end of the road
    tree_line(img, 4, tline - 4, 30, [(52, 108, 60), (84, 148, 76)])
    d = ImageDraw.Draw(img)
    # the Wendy's sign across the road and a lot light
    d.rectangle((236, tline - 50, 237, tline + 6), fill=(120, 124, 136))
    d.ellipse((228, tline - 62, 246, tline - 48), fill=(200, 40, 48))
    text(d, 230, tline - 58, "WEND", (248, 244, 236))
    # ---- Goodwill: x 80..336 (its west end, with the portico, is on the right)
    x0, x1 = sx_of(336), sx_of(80)
    top = base - 58
    d.rectangle((x0, top, x1, base), fill=(232, 226, 210))                  # beige metal siding
    for xx in range(max(0, x0), x1, 3):
        d.line((xx, top + 8, xx, base - 26), fill=(216, 208, 190))
    d.rectangle((x0, top, x1, top + 6), fill=(76, 132, 104))                 # green roof band
    for xx in range(max(0, x0), x1, 3):
        d.line((xx, top, xx, top + 6), fill=(52, 104, 80))
    d.line((x0, top + 7, x1, top + 7), fill=(184, 176, 156))
    # glass storefront along the bottom, double doors under door column 5 (x 160..191)
    gy = base - 24
    d.rectangle((x0, gy, x1 - 34, base), fill=(52, 64, 80))
    for xx in range(max(0, x0), x1 - 34, 8):
        d.line((xx, gy, xx, base), fill=(176, 184, 192))
        d.line((xx + 2, base - 2, xx + 5, gy + 3), fill=(92, 116, 140))
    d.line((x0, gy, x1 - 34, gy), fill=(176, 184, 192))
    dx0, dx1 = sx_of(191), sx_of(160)
    d.rectangle((dx0, gy - 2, dx1, base), fill=(200, 204, 212))
    d.rectangle((dx0 + 2, gy, dx1 - 2, base), fill=(40, 52, 68))
    d.line(((dx0 + dx1) // 2, gy, (dx0 + dx1) // 2, base), fill=(200, 204, 212))
    d.rectangle((dx0 - 4, base - 1, dx1 + 4, base), fill=(64, 64, 72))      # the mat
    # the big sign: blue square with a white g, white letters with a dark edge
    sx0 = 18
    d.rectangle((sx0, top + 13, sx0 + 19, top + 32), fill=(36, 104, 196))
    d.ellipse((sx0 + 4, top + 16, sx0 + 14, top + 26), outline=(248, 248, 244), width=2)
    d.line((sx0 + 14, top + 18, sx0 + 14, top + 30), fill=(248, 248, 244), width=2)
    d.line((sx0 + 6, top + 30, sx0 + 14, top + 30), fill=(248, 248, 244), width=2)
    text(d, sx0 + 25, top + 15, "GOODWILL", (40, 48, 64), 2)
    text(d, sx0 + 24, top + 14, "GOODWILL", (248, 248, 244), 2)
    # the cream portico at the west end, its columns and gable seen from the front
    px0, px1 = sx_of(112), sx_of(80)
    d.polygon([(px0 - 4, top + 4), ((px0 + px1) // 2, top - 8), (px1 + 4, top + 4)], fill=(248, 248, 244))
    d.rectangle((px0 - 4, top + 4, px1 + 4, top + 10), fill=(240, 232, 212))
    for cxx in (px0 - 2, px0 + 10, px0 + 20, px1 - 1):
        d.rectangle((cxx, top + 10, cxx + 3, base), fill=(248, 248, 244))
        d.line((cxx + 3, top + 10, cxx + 3, base), fill=(208, 200, 184))
    d.rectangle((px0 + 4, gy - 4, px1 - 4, base), fill=(232, 226, 210))
    d.rectangle((px0 + 6, gy, px1 - 6, base), fill=(84, 92, 104))           # the side doors, in the porch's shade
    d.line(((px0 + px1) // 2, gy, (px0 + px1) // 2, base), fill=(160, 164, 176))
    return img


# ---------------------------------------------------------------- skylines (BG2 panoramas, 512 x 72)
FONT = None


def _font():
    global FONT
    if FONT is None:
        import gw_art
        FONT = gw_art.FONT
    return FONT


def text(d, x, y, s, col, scale=1, shadow=None):
    f = _font()
    for ch in s.upper():
        g = f.get(ch, f[" "])
        for r, row in enumerate(g):
            for k, bit in enumerate(row):
                if bit == "1":
                    if shadow:
                        d.rectangle((x + k * scale + 1, y + r * scale + 1, x + k * scale + scale, y + r * scale + scale),
                                    fill=shadow)
                    d.rectangle((x + k * scale, y + r * scale, x + k * scale + scale - 1, y + r * scale + scale - 1),
                                fill=col)
        x += (len(g[0]) + 1) * scale
    return x


def text_w(s, scale=1):
    f = _font()
    return sum((len(f.get(ch, f[" "])[0]) + 1) * scale for ch in s.upper()) - scale


def sky_gradient(img, top, bottom, y0=0, y1=None):
    d = ImageDraw.Draw(img)
    y1 = y1 or img.height
    for y in range(y0, y1):
        k = (y - y0) / max(1, (y1 - y0 - 1))
        c = tuple(int(top[i] + (bottom[i] - top[i]) * k) for i in range(3))
        # band the gradient into 4-pixel steps like a real SNES sky
        d.line((0, y, img.width, y), fill=snes_col(c))


def clouds(img, seed, n, y0, y1, col=(248, 248, 248), shade=(208, 220, 236)):
    d = ImageDraw.Draw(img)
    rnd = random.Random(seed)
    for _ in range(n):
        cx, cy = rnd.randrange(img.width), rnd.randrange(y0, y1)
        w = rnd.randrange(16, 40)
        for k in range(rnd.randrange(3, 6)):
            ox = cx + rnd.randrange(-w // 2, w // 2)
            oy = cy + rnd.randrange(-3, 3)
            r = rnd.randrange(4, 8)
            for dx in (-img.width, 0, img.width):
                d.ellipse((ox - r * 2 + dx, oy - r + 1, ox + r * 2 + dx, oy + r + 1), fill=shade)
                d.ellipse((ox - r * 2 + dx, oy - r, ox + r * 2 + dx, oy + r - 1), fill=col)


def tree_line(img, seed, y, h, cols, xs=None):
    d = ImageDraw.Draw(img)
    rnd = random.Random(seed)
    x = 0
    while x < img.width:
        r = rnd.randrange(5, 10)
        top = y - rnd.randrange(h // 2, h)
        d.ellipse((x - r, top, x + r, y + 4), fill=cols[0])
        d.ellipse((x - r + 2, top + 1, x + r - 3, top + r), fill=cols[1])
        x += rnd.randrange(5, 11)


def storefront(d, x, y, w, h, sign, sign_col, sign_bg, awning=None, glass=True, door_at=None, roof=(76, 132, 104)):
    """A strip-mall unit seen from the lot, small (for the skyline): green metal roof band, cream brick, glass."""
    d.rectangle((x, y, x + w - 1, y + h - 1), fill=(226, 214, 184))
    for yy in range(y + 6, y + h, 3):
        d.line((x, yy, x + w - 1, yy), fill=(208, 194, 162))
    d.rectangle((x, y, x + w - 1, y + 4), fill=roof)
    for xx in range(x, x + w, 3):
        d.line((xx, y, xx, y + 4), fill=(52, 104, 80))
    d.line((x, y + 5, x + w - 1, y + 5), fill=(184, 170, 140))
    gy = y + h - 12
    if glass:
        d.rectangle((x + 2, gy, x + w - 3, y + h - 2), fill=(52, 64, 80))
        for xx in range(x + 2, x + w - 3, 6):
            d.line((xx, gy, xx, y + h - 2), fill=(176, 184, 192))
            d.line((xx + 2, y + h - 3, xx + 4, gy + 1), fill=(92, 116, 140))
        d.line((x + 2, gy, x + w - 3, gy), fill=(176, 184, 192))
    if awning:
        d.rectangle((x + 1, gy - 4, x + w - 2, gy - 1), fill=awning)
        for xx in range(x + 1, x + w - 2, 2):
            d.point((xx, gy - 1), fill=(140, 28, 36))
    if sign:
        tw = text_w(sign)
        sx = x + (w - tw) // 2
        if sign_bg:
            d.rectangle((sx - 2, y + 7, sx + tw + 1, y + 13), fill=sign_bg)
        text(d, sx, y + 8, sign, sign_col)


def plaza_skyline():
    """Facing north: the north row (Papa John's .. Save the Children).  East: Blakewood Apartments.
       South: Goodwill (big logo), the empty unit, Bright Beginnings, Binmart.  West: Prince Royal Dr, Wendy's."""
    W = 512
    img = Image.new("RGB", (W, SKY_LINES))
    sky_gradient(img, (92, 148, 232), (196, 220, 244), 0, SKY_LINES)
    clouds(img, 5, 14, 6, 34)
    d = ImageDraw.Draw(img)
    base = SKY_LINES - 1
    tree_line(img, 2, base - 18, 18, [(52, 108, 60), (84, 148, 76)])
    # --- north (centre x = 0 / 512): the long strip, 192 px wide from 416 to 96
    north = [("PAPA JOHNS", (200, 40, 48), (248, 244, 236), None, 22), ("NAILS", (232, 120, 168), None, None, 18),
             ("CLINIC", (48, 80, 160), (248, 244, 236), None, 18), ("BUFFET", (216, 56, 52), (248, 248, 244), None, 30),
             ("HONG KONG", (216, 56, 52), None, (216, 56, 52), 26), ("CLIPS", (48, 80, 160), None, (216, 56, 52), 20),
             ("FLEA MKT", (56, 56, 64), None, (216, 56, 52), 36), ("SAVE", (200, 40, 48), None, (216, 56, 52), 22)]
    x = 416
    for name, col, bg, awn, w in north:
        for dx in (0, -W):
            storefront(d, x + dx, base - 26, w, 27, name, col, bg, awn)
        x += w
    # Papa John's pole sign at the corner, Prince Royal pylon on the left edge of north
    for dx in (0, -W):
        d.rectangle((410 + dx, base - 38, 411 + dx, base), fill=(232, 220, 196))
        d.rectangle((402 + dx, base - 44, 419 + dx, base - 36), fill=(248, 244, 236), outline=(60, 156, 88))
        text(d, 404 + dx, base - 42, "PAPA", (200, 40, 48))
    # --- east (centre 128): two-storey brick apartments, Blakewood
    for k in range(3):
        bx = 100 + k * 20
        d.rectangle((bx, base - 24, bx + 17, base), fill=(150, 76, 56))
        d.polygon([(bx - 1, base - 24), (bx + 8, base - 30), (bx + 18, base - 24)], fill=(80, 72, 72))
        for wy in (base - 20, base - 11):
            for wx in (bx + 3, bx + 11):
                d.rectangle((wx, wy, wx + 3, wy + 4), fill=(240, 236, 220))
                d.rectangle((wx + 1, wy + 1, wx + 2, wy + 3), fill=(92, 116, 140))
    text(d, 104, base - 38, "BLAKEWOOD", (248, 244, 236), shadow=(56, 56, 64))
    # --- south (centre 256), seen facing south so east is on the left: Binmart | Bright Beginnings | space | Goodwill
    sx0 = 162
    storefront(d, sx0, base - 26, 38, 27, "BINMART", (48, 80, 160), (248, 244, 236))
    storefront(d, sx0 + 38, base - 26, 36, 27, None, None, None)
    d.polygon([(sx0 + 38, base - 26), (sx0 + 56, base - 38), (sx0 + 74, base - 26)], fill=(60, 156, 88))
    d.polygon([(sx0 + 42, base - 26), (sx0 + 56, base - 35), (sx0 + 70, base - 26)], fill=(36, 116, 64))
    text(d, sx0 + 42, base - 22, "BRIGHT", (232, 120, 168))
    storefront(d, sx0 + 74, base - 26, 34, 27, "SPACE", (56, 56, 64), (232, 220, 196))
    gx = sx0 + 108
    storefront(d, gx, base - 32, 74, 33, None, None, None)
    # the Goodwill sign: blue square with the g, white letters with a dark edge
    d.rectangle((gx + 6, base - 27, gx + 15, base - 18), fill=(36, 104, 196))
    d.ellipse((gx + 8, base - 26, gx + 13, base - 21), outline=(248, 248, 244))
    d.line((gx + 13, base - 25, gx + 13, base - 19), fill=(248, 248, 244))
    d.line((gx + 9, base - 19, gx + 13, base - 19), fill=(248, 248, 244))
    text(d, gx + 18, base - 27, "GOODWILL", (248, 248, 244), 1, shadow=(52, 64, 80))
    text(d, gx + 18, base - 27, "GOODWILL", (248, 248, 244))
    # the cream portico on its west end (the right, seen from the lot)
    d.rectangle((gx + 73, base - 22, gx + 82, base), fill=(240, 232, 212))
    d.rectangle((gx + 72, base - 24, gx + 83, base - 22), fill=(248, 248, 244))
    for px in (gx + 74, gx + 80):
        d.rectangle((px, base - 21, px + 1, base), fill=(248, 248, 244))
    # --- west (centre 384): the road, the Wendy's sign across it, a pine
    d.rectangle((356, base - 4, 412, base), fill=(92, 92, 102))
    d.rectangle((376, base - 40, 377, base - 4), fill=(120, 124, 136))
    d.ellipse((369, base - 50, 385, base - 38), fill=(200, 40, 48))
    text(d, 371, base - 47, "WEND", (248, 244, 236))
    d.rectangle((394, base - 46, 395, base - 4), fill=(120, 124, 136))
    d.rectangle((388, base - 50, 401, base - 45), fill=(240, 208, 72))
    return img


def course_skyline(kind):
    W = 512
    img = Image.new("RGB", (W, SKY_LINES))
    base = SKY_LINES - 1
    d = ImageDraw.Draw(img)
    rnd = random.Random(kind)
    if kind == 0:      # Kentucky bluegrass: hills, white fences, red barns
        sky_gradient(img, (84, 140, 228), (200, 224, 248))
        clouds(img, 11, 12, 4, 30)
        for layer, (col, amp, y0) in enumerate((((96, 140, 120), 14, 38), ((72, 140, 72), 9, 50), ((96, 168, 80), 5, 60))):
            pts = [(0, base + 1)]
            for x in range(0, W + 8, 8):
                pts.append((x, y0 - amp * (math.sin(x / W * 2 * math.pi * (2 + layer)) * 0.5 + 0.5)
                            - rnd.randrange(0, 3)))
            pts.append((W, base + 1))
            d.polygon(pts, fill=col)
        for bx in (40, 210, 330, 460):
            d.rectangle((bx, base - 14, bx + 16, base - 4), fill=(176, 40, 44))
            d.polygon([(bx - 2, base - 14), (bx + 8, base - 21), (bx + 18, base - 14)], fill=(96, 60, 52))
            d.rectangle((bx + 6, base - 10, bx + 10, base - 4), fill=(240, 236, 220))
        for x in range(0, W, 4):
            d.line((x, base - 5, x, base - 2), fill=(240, 240, 236))
        d.line((0, base - 4, W, base - 4), fill=(240, 240, 236))
    elif kind == 1:    # painted desert: mesas
        sky_gradient(img, (104, 168, 232), (244, 216, 168))
        clouds(img, 3, 5, 4, 20, (252, 244, 232), (236, 216, 200))
        for (mx, mw, mh, col) in ((10, 70, 34, (196, 104, 64)), (120, 40, 26, (212, 132, 80)), (190, 90, 40, (176, 88, 60)),
                                  (310, 60, 30, (204, 120, 72)), (400, 100, 36, (188, 96, 60))):
            d.polygon([(mx, base), (mx + 6, base - mh), (mx + mw - 6, base - mh), (mx + mw, base)], fill=col)
            for k in range(3):
                yy = base - mh + 6 + k * 8
                d.line((mx + 4, yy, mx + mw - 4, yy), fill=(160, 72, 52))
        d.rectangle((0, base - 6, W, base), fill=(228, 188, 124))
        for _ in range(14):
            cx = rnd.randrange(W)
            d.rectangle((cx, base - 14, cx + 2, base - 2), fill=(60, 132, 72))
            d.rectangle((cx - 3, base - 10, cx - 2, base - 6), fill=(60, 132, 72))
            d.rectangle((cx + 4, base - 11, cx + 5, base - 7), fill=(60, 132, 72))
    else:              # neon city at dusk
        sky_gradient(img, (40, 24, 88), (232, 112, 120))
        x = 0
        while x < W:
            bw, bh = rnd.randrange(12, 30), rnd.randrange(18, 60)
            col = rnd.choice([(40, 36, 64), (56, 48, 88), (32, 32, 52)])
            d.rectangle((x, base - bh, x + bw, base), fill=col)
            for wy in range(base - bh + 3, base - 2, 4):
                for wx in range(x + 2, x + bw - 1, 3):
                    if rnd.random() < 0.45:
                        d.point((wx, wy), fill=rnd.choice([(252, 236, 140), (120, 228, 240), (248, 120, 200)]))
            if rnd.random() < 0.3:
                d.line((x + bw // 2, base - bh, x + bw // 2, base - bh - 6), fill=(200, 200, 220))
                d.point((x + bw // 2, base - bh - 7), fill=(255, 64, 64))
            x += bw + rnd.randrange(0, 3)
        d.rectangle((0, base - 2, W, base), fill=(24, 20, 40))
    return img


# ---------------------------------------------------------------- Cruisin the Planet courses (1024 x 1024 texels)
COURSES = [
    # name, control points (texels), road width, colours (ground, ground2, road, road2, edge)
    ("BLUEGRASS", [(200, 820), (200, 420), (300, 210), (520, 170), (760, 220), (840, 420), (700, 560), (820, 760),
                   (650, 880), (420, 860)], 88,
     ((100, 164, 76), (84, 140, 68), (84, 84, 92), (96, 96, 104), (236, 236, 236))),
    ("DESERT", [(160, 860), (140, 560), (260, 360), (200, 180), (420, 140), (560, 300), (720, 160), (880, 300),
                (840, 560), (640, 620), (820, 860), (520, 900)], 84,
     ((228, 188, 124), (212, 168, 108), (96, 88, 88), (108, 100, 100), (248, 240, 228))),
    ("NEON CITY", [(180, 860), (180, 180), (460, 180), (460, 440), (820, 440), (820, 180), (900, 180), (900, 860),
                   (600, 860), (600, 640), (380, 640), (380, 860)], 80,
     ((44, 40, 60), (56, 52, 76), (72, 72, 84), (84, 84, 96), (120, 228, 240))),
]


def spline(pts, n):
    """Closed Catmull-Rom through pts, n samples."""
    out = []
    m = len(pts)
    for i in range(n):
        u = i / n * m
        k = int(u)
        f = u - k
        p0, p1, p2, p3 = pts[(k - 1) % m], pts[k % m], pts[(k + 1) % m], pts[(k + 2) % m]
        x = 0.5 * ((2 * p1[0]) + (-p0[0] + p2[0]) * f + (2 * p0[0] - 5 * p1[0] + 4 * p2[0] - p3[0]) * f * f +
                   (-p0[0] + 3 * p1[0] - 3 * p2[0] + p3[0]) * f ** 3)
        y = 0.5 * ((2 * p1[1]) + (-p0[1] + p2[1]) * f + (2 * p0[1] - 5 * p1[1] + 4 * p2[1] - p3[1]) * f * f +
                   (-p0[1] + 3 * p1[1] - 3 * p2[1] + p3[1]) * f ** 3)
        out.append((x, y))
    return out


def resample(path, n):
    """Even spacing along the path."""
    d = [0.0]
    for i in range(1, len(path) + 1):
        a, b = path[i - 1], path[i % len(path)]
        d.append(d[-1] + math.hypot(b[0] - a[0], b[1] - a[1]))
    total = d[-1]
    out = []
    j = 0
    for k in range(n):
        t = total * k / n
        while d[j + 1] < t:
            j += 1
        f = (t - d[j]) / max(1e-6, d[j + 1] - d[j])
        a, b = path[j], path[(j + 1) % len(path)]
        out.append((a[0] + (b[0] - a[0]) * f, a[1] + (b[1] - a[1]) * f))
    return out, total


def course_world(ci):
    name, pts, width, (g1, g2, r1, r2, edge) = COURSES[ci]
    if ci == 2:   # city blocks: sharp corners with rounded joins
        path = []
        for i in range(len(pts)):
            a, b = pts[i], pts[(i + 1) % len(pts)]
            for k in range(40):
                path.append((a[0] + (b[0] - a[0]) * k / 40, a[1] + (b[1] - a[1]) * k / 40))
    else:
        path = spline(pts, 800)
    wp, total = resample(path, 64)
    dense, _ = resample(path, 1600)
    img = Image.new("RGB", (1024, 1024), g1)
    surf = Image.new("L", (1024, 1024), 2)      # 0 road, 1 rumble, 2 off-road, 3 wall/water
    d = ImageDraw.Draw(img)
    ds = ImageDraw.Draw(surf)
    rnd = random.Random(ci * 7 + 1)
    # ground texture: big soft patches (few tiles), then scenery dots
    for _ in range(220):
        x, y, r = rnd.randrange(1024), rnd.randrange(1024), rnd.randrange(10, 40)
        d.ellipse((x - r, y - r, x + r, y + r), fill=g2)
    if ci == 2:
        # city: building blocks (walls) in the gaps, road lane markings later
        for bx in range(0, 1024, 64):
            for by in range(0, 1024, 64):
                d.rectangle((bx + 6, by + 6, bx + 57, by + 57), fill=rnd.choice([(64, 56, 92), (52, 48, 80), (76, 64, 104)]))
                ds.rectangle((bx + 10, by + 10, bx + 53, by + 53), fill=3)
                d.rectangle((bx + 10, by + 10, bx + 53, by + 53), outline=(120, 228, 240) if rnd.random() < 0.3 else
                            (88, 80, 120))
    r_out = width // 2 + 6
    for (x, y) in dense:
        d.ellipse((x - r_out, y - r_out, x + r_out, y + r_out), fill=edge)
        ds.ellipse((x - r_out, y - r_out, x + r_out, y + r_out), fill=1)
    # rumble strip: alternate red and white along the path
    for k, (x, y) in enumerate(dense):
        c = (216, 48, 48) if (k // 12) % 2 else edge
        d.ellipse((x - r_out, y - r_out, x + r_out, y + r_out), fill=c)
    for (x, y) in dense:
        r = width // 2
        d.ellipse((x - r, y - r, x + r, y + r), fill=r1)
        ds.ellipse((x - r, y - r, x + r, y + r), fill=0)
    for k, (x, y) in enumerate(dense):
        if (k // 8) % 2 == 0:
            r = width // 2 - 10
            d.ellipse((x - 2, y - 2, x + 2, y + 2), fill=(240, 208, 72) if ci != 2 else (248, 120, 200))
    # start / finish line across waypoint 0
    (x0, y0), (x1, y1) = wp[0], wp[1]
    ang = math.atan2(y1 - y0, x1 - x0)
    nx, ny = -math.sin(ang), math.cos(ang)
    for k in range(-width // 2, width // 2, 4):
        for j in range(2):
            c = (248, 248, 248) if ((k // 4) + j) % 2 else (40, 40, 48)
            px, py = x0 + nx * k + math.cos(ang) * j * 4, y0 + ny * k + math.sin(ang) * j * 4
            d.rectangle((px, py, px + 3, py + 3), fill=c)
    # scenery: trees / cacti / lamp posts off the road (texture only)
    for _ in range(500):
        x, y = rnd.randrange(8, 1016), rnd.randrange(8, 1016)
        if surf.getpixel((x, y)) != 2:
            continue
        if ci == 0:
            d.ellipse((x - 6, y - 6, x + 6, y + 6), fill=(52, 108, 60))
            d.ellipse((x - 4, y - 5, x + 2, y), fill=(84, 148, 76))
            ds.ellipse((x - 5, y - 5, x + 5, y + 5), fill=3)
        elif ci == 1:
            d.rectangle((x - 1, y - 5, x + 1, y + 5), fill=(60, 132, 72))
            d.rectangle((x - 4, y - 2, x + 4, y), fill=(60, 132, 72))
            ds.rectangle((x - 3, y - 4, x + 3, y + 4), fill=3)
    tile0 = None
    for yy in range(0, 1024, 8):
        if tile0:
            break
        for xx in range(0, 1024, 8):
            if all(surf.getpixel((xx + i, yy + j)) == 2 for i in (0, 7) for j in (0, 7)):
                tile0 = (xx, yy)
                break
    return img, surf, wp, dense, tile0


def surf_map(surf):
    """64x64 cells of 16x16 texels: 0 road, 1 rumble strip, 2 off-road, 3 wall (trees, cacti, buildings)."""
    a = np.array(surf, np.uint8)
    out = bytearray(64 * 64)
    for ty in range(64):
        for tx in range(64):
            blk = a[ty * 16:ty * 16 + 16, tx * 16:tx * 16 + 16]
            out[ty * 64 + tx] = int(np.bincount(blk.reshape(-1), minlength=4).argmax())
    return bytes(out)


# ---------------------------------------------------------------- sprites for the Mode 7 screens (OBJ palettes 0-3)
CAR_PALS = [
    [(0, 0, 0), (28, 24, 32), (248, 96, 88), (208, 40, 48), (140, 24, 36), (44, 56, 76), (128, 160, 196),
     (255, 72, 56), (168, 24, 24), (24, 24, 28), (176, 180, 188), (248, 248, 244), (248, 208, 64), (232, 184, 140),
     (176, 124, 72), (72, 68, 76)],
    [(0, 0, 0), (28, 24, 32), (112, 168, 248), (48, 96, 208), (28, 56, 140)] + [None] * 11,
    [(0, 0, 0), (28, 24, 32), (255, 236, 112), (240, 192, 40), (176, 128, 24)] + [None] * 11,
    [(0, 0, 0), (28, 24, 32), (236, 236, 240), (184, 188, 196), (120, 124, 136)] + [None] * 11,
]
for _p in CAR_PALS[1:]:
    for _i in range(5, 16):
        _p[_i] = CAR_PALS[0][_i]


def car_rear(turn=0):
    """A sports car from behind and a little above, 32x32 (palette indices)."""
    a = np.zeros((32, 32), np.int32)
    t = turn
    # shadow and tyres
    for x in range(3, 29):
        a[29:31, x] = 15
    a[21:29, 2:8] = 9
    a[21:29, 24:30] = 9
    # body
    a[13:26, 1:31] = 3
    a[13, 2:30] = 2
    a[14, 1:31] = 2
    a[25, 1:31] = 4
    if t:
        side = slice(1, 4) if t < 0 else slice(28, 31)
        a[13:25, side] = 4
    # tail lights, plate, bumper
    a[16:19, 3:9] = 7
    a[18, 3:9] = 8
    a[16:19, 23:29] = 7
    a[18, 23:29] = 8
    a[19:23, 13:19] = 11
    a[24:27, 2:30] = 10
    a[26, 2:30] = 4
    # cabin and rear window
    for k, y in enumerate(range(5, 14)):
        x0, x1 = 9 - k // 3 + t, 22 + k // 3 + t
        a[y, x0:x1 + 1] = 5
        a[y, x0] = 3
        a[y, x1] = 3
    for k in range(6):
        a[7 + k, 12 + k + t] = 6
    a[4, 9 + t:23 + t] = 2
    a[5, 8 + t:24 + t] = 3
    # outline
    out = a.copy()
    for y in range(32):
        for x in range(32):
            if a[y, x] == 0 and any(0 <= y + dy < 32 and 0 <= x + dx < 32 and a[y + dy, x + dx] not in (0, 15)
                                    for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0))):
                out[y, x] = 1
    return out


def shrink(a, size, cell):
    h, w = a.shape
    out = np.zeros((cell, cell), np.int32)
    ox = (cell - size) // 2
    oy = cell - size
    for y in range(size):
        for x in range(size):
            out[oy + y, ox + x] = a[y * h // size, x * w // size]
    return out


def box16():
    a = np.zeros((16, 16), np.int32)
    a[4:15, 1:15] = 14
    a[4:6, 1:15] = 13
    a[4:15, 7:9] = 12              # tape
    a[8:12, 3:6] = 5               # a little picture of the handheld
    a[9:11, 4:5] = 6
    a[14, 1:15] = 1
    a[3, 2:14] = 1
    a[4:15, 0] = 1
    a[4:15, 15] = 1
    return a


def puff16():
    a = np.zeros((16, 16), np.int32)
    for (cx, cy, r) in ((6, 9, 4), (10, 8, 3), (8, 6, 3)):
        for y in range(16):
            for x in range(16):
                if (x - cx) ** 2 + (y - cy) ** 2 <= r * r:
                    a[y, x] = 10 if y < cy else 15
    return a


def sheet():
    """128x128 sprite sheet: big cells (32x32) at tile 0,4,8,12 on rows 0/4/8; small cells (16x16) below."""
    sh = np.zeros((128, 128), np.int32)
    frames = {}
    big = [("car", car_rear(0)), ("carL", car_rear(-2)), ("carR", car_rear(2)), ("car24", shrink(car_rear(0), 24, 32))]
    for k, (n, a) in enumerate(big):
        sh[0:32, k * 32:k * 32 + 32] = a
        frames[n] = k * 4
    small = [("car16", shrink(car_rear(0), 16, 16)), ("car12", shrink(car_rear(0), 12, 16)),
             ("car8", shrink(car_rear(0), 8, 16)), ("box", box16()), ("puff", puff16())]
    for k, (n, a) in enumerate(small):
        sh[32:48, k * 16:k * 16 + 16] = a
        frames[n] = 64 + k * 2
    return sh, frames


def sheet_bytes(sh):
    out = bytearray()
    for ty in range(sh.shape[0] // 8):
        for tx in range(16):
            out += tile4(sh[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8])
    return bytes(out)


# ---------------------------------------------------------------- build glue
def _cached(key, fn):
    import hashlib
    import pickle
    from pathlib import Path
    h = hashlib.sha1(key).hexdigest()[:16]
    p = Path("build") / f"m7cache_{h}.pkl"
    if p.exists():
        return pickle.loads(p.read_bytes())
    v = fn()
    p.write_bytes(pickle.dumps(v))
    return v


def scene_data(world, sky, tile0=None):
    def go():
        tm, ch, cols, _prev = m7_pack(world, tile0)
        skt, skm, tw, th, pals = bg_pack(sky)
        return tm, ch, cols, skt, map64(skm, tw, th), pals
    return _cached(world.tobytes() + sky.tobytes() + repr(tile0).encode() + b"v5", go)


def emit(MA, plaza_area):
    blob, table, define = MA.blob, MA.table, MA.define
    # perspective tables: one incbin label per table, packed into blobs of up to 31 KB
    S, T = families()
    labels = {}
    for fam, tabs in (("S", S), ("T", T)):
        per = 31000 // len(tabs[0])
        for b0 in range(0, 256, per):
            chunk = tabs[b0:b0 + per]
            name = f"m7h{fam}{b0}"
            from pathlib import Path
            Path("build", f"{name}.bin").write_bytes(b"".join(chunk))
            MA.sec[0] += 1
            body = "".join(f'm7{fam}_{b0 + i}: .incbin "build/{name}.bin" SKIP {i * len(chunk[0])} READ {len(chunk[0])}\n'
                           for i in range(len(chunk)))
            MA.asm.append(f'.section ".d{MA.sec[0]}_{name}" superfree\n{body}.ends\n')
    MA.sec[0] += 1
    lines = []
    for phi in range(256):
        lines.append(f".dw m7S_{phi} & $FFFF, :m7S_{phi}, m7T_{phi} & $FFFF, :m7T_{phi}")
    MA.asm.append(f'.section ".t{MA.sec[0]}_m7ptr" superfree\nm7_ptr:\n' + "\n".join(lines) + "\n.ends\n")
    MA.h.append("extern u16 m7_ptr[];\n")
    table("m7_sin", sin_table())
    for k, v in (("M7_HZ", HZ), ("M7_SKY", SKY_LINES), ("M7_H", H), ("M7_F", F)):
        define(k, v)
    # scenes: 0 the plaza, 1.. the three courses
    scenes = [(plaza_world(plaza_area), plaza_skyline(), (8, 900))]
    course_info = []
    for ci in range(len(COURSES)):
        img, surf, wp, dense, t0 = course_world(ci)
        scenes.append((img, course_skyline(ci), t0))
        course_info.append((surf, wp))
    words = []
    for si, (world, sky, t0) in enumerate(scenes):
        tm, ch, cols, skt, skm, pals = scene_data(world, sky, t0)
        blob(f"m7map{si}", tm)
        blob(f"m7chr{si}", ch)
        blob(f"m7pal{si}", palb([snes_col(c) for c in cols], 64))
        blob(f"m7skt{si}", skt)
        blob(f"m7skm{si}", skm)
        blob(f"m7skp{si}", b"".join(palb(p, 16) for p in pals))
        words += [f"lo:m7map{si}", f"bank:m7map{si}", f"lo:m7chr{si}", f"bank:m7chr{si}", f"lo:m7pal{si}",
                  f"bank:m7pal{si}", f"lo:m7skt{si}", f"bank:m7skt{si}", len(skt), f"lo:m7skm{si}", f"bank:m7skm{si}",
                  f"lo:m7skp{si}", f"bank:m7skp{si}"]
    # the standing storefront for the opening's close shots
    fac = facade_view()
    ftb, fmp, ftw, fth, fpals = _cached(fac.tobytes() + b"fac3", lambda: bg_pack(fac))
    blob("m7fact", ftb)
    blob("m7facm", map64(fmp, ftw, fth))
    blob("m7facp", b"".join(palb(p, 16) for p in fpals))
    words += ["lo:m7fact", "bank:m7fact", len(ftb), "lo:m7facm", "bank:m7facm", "lo:m7facp", "bank:m7facp"]
    for k, v in (("FAC_CX", FAC_CX), ("FAC_CY", FAC_CY), ("FAC_SPLIT", FAC_SPLIT)):
        define(k, v)
    table("m7_scn", words)
    define("M7_SCENES", len(scenes))
    # the courses: surface map, waypoints
    cw = []
    for ci, (surf, wp) in enumerate(course_info):
        blob(f"m7surf{ci}", surf_map(surf))
        table(f"m7wp{ci}", sum([[int(x), int(y)] for x, y in wp], []))
        cw += [f"lo:m7surf{ci}", f"bank:m7surf{ci}", f"lo:m7wp{ci}", f"bank:m7wp{ci}"]
    table("m7_course", cw)
    define("COURSES", len(COURSES))
    for ci, c in enumerate(COURSES):
        define(f"COURSE_{c[0].replace(' ', '_')}", ci)
    # sprites
    sh, frames = sheet()
    sh[0:8, 0:8] = 0             # sprite tile 0 stays blank: BG1 in the sky band shows it everywhere
    blob("m7spr", sheet_bytes(sh)[:160 * 32])
    blob("m7spr_pal", b"".join(palb(p, 16) for p in CAR_PALS))
    table("m7spr_ptr", ["lo:m7spr", "bank:m7spr", "lo:m7spr_pal", "bank:m7spr_pal"])
    for n, t in frames.items():
        define(f"SPR_{n.upper()}", t)
    emit_logo(MA)


# ---------------------------------------------------------------- the start screen's title logo (BG3, 2bpp)
LOGO_T0 = 104       # first BG3 tile after the font
LOGO_PAL = [(0, 0, 0), (24, 36, 88), (252, 252, 248), (248, 200, 64)]


def title_logo():
    """Original title art: chunky outlined lettering of the game's name and a price-tag emblem, 128x32."""
    a = np.zeros((32, 128), np.int32)
    # the price tag: a gold tag with a pointed left end and a punched hole, string looping off it
    for y in range(6, 27):
        d = abs(y - 16)
        a[y, 2 + d // 2 + 4 - min(4, 10 - d) if d <= 10 else 30:26] = 3 if d <= 10 else 0
    for y in range(6, 27):
        d = abs(y - 16)
        a[y, 2:max(2, 2 + (10 - (10 - d)) // 1 if d > 6 else 2)] = 0
    yy, xx = np.ogrid[:32, :128]
    a[(yy - 16) ** 2 + (xx - 9) ** 2 <= 3] = 0
    for k in range(7):
        a[15 - k // 2, 8 - k] = 2
    # a dollar sign on the tag
    a[10:22, 16:18] = 1
    for (y, x0, x1) in ((11, 13, 20), (15, 13, 20), (19, 13, 20)):
        a[y, x0:x1] = 1
    a[12:15, 13:15] = 1
    a[16:19, 18:20] = 1
    # the letters: the 3x5 font at scale 4, white
    f = _font()
    x = 30
    for ch in "GOODWILL":
        g = f[ch]
        for r, row in enumerate(g):
            for k, bit in enumerate(row):
                if bit == "1":
                    a[6 + r * 4:6 + r * 4 + 4, x + k * 3:x + k * 3 + 3] = 2
        x += (len(g[0]) + 1) * 3 - 1
    # navy outline and drop shadow around everything
    o = a.copy()
    for y in range(32):
        for x in range(128):
            if a[y, x] == 0:
                near = any(0 <= y + dy < 32 and 0 <= x + dx < 128 and a[y + dy, x + dx] != 0
                           for dy, dx in ((0, 1), (1, 0), (0, -1), (-1, 0), (-1, -1), (-2, -2), (-1, -2), (-2, -1)))
                if near:
                    o[y, x] = 1
    return o


def tile2bpp(t):
    b = bytearray(16)
    for y in range(8):
        for x in range(8):
            v = int(t[y, x])
            if v & 1:
                b[y * 2] |= 0x80 >> x
            if v & 2:
                b[y * 2 + 1] |= 0x80 >> x
    return bytes(b)


def emit_logo(MA):
    a = title_logo()
    data = b"".join(tile2bpp(a[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8]) for ty in range(4) for tx in range(16))
    MA.blob("logo_t", data)
    MA.blob("logo_p", palb(LOGO_PAL, 4))
    MA.table("logo_ptr", ["lo:logo_t", "bank:logo_t", len(data), "lo:logo_p", "bank:logo_p"])
    MA.define("LOGO_T0", LOGO_T0)
