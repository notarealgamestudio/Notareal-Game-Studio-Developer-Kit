"""The opening: graphics for the Mode 7 flyover (town -> Bus Stop -> farm), the Mode 7 logo zoom, and the
full-colour Mode 3 title logo.  Returns raw blobs for make_all.py to place in ROM."""
from __future__ import annotations

import sys

import numpy as np
from PIL import Image

sys.path.insert(0, "tools")

SKY = (16, 20, 56)          # the night sky behind everything (backdrop colour 0)
HORIZON = 72                # Mode 7 floor starts on this scanline
H0 = 224                    # perspective reference line (see intro.c)
PERSP = 37.75               # scale numerator: s(line) = PERSP / (line - HORIZON)


def snes_rgb(c):
    r, g, b = c[:3]
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)


def pal_bytes(cols, n=256):
    out = bytearray()
    for i in range(n):
        c = cols[i] if i < len(cols) else (0, 0, 0)
        v = snes_rgb(c)
        out += bytes((v & 255, v >> 8))
    return bytes(out)


def quantize(img_rgb, ncol, mask=None):
    """-> index array (0 where mask is False, else 1..ncol), palette list (index 0 = SKY)."""
    q = img_rgb.quantize(colors=ncol, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    idx = np.array(q, dtype=np.int32) + 1
    pal = q.getpalette()[: ncol * 3]
    cols = [SKY] + [tuple(pal[i * 3: i * 3 + 3]) for i in range(ncol)]
    if mask is not None:
        idx[~mask] = 0
    return idx, cols


def tiles_of(idx):
    h, w = idx.shape
    out = []
    for ty in range(h // 8):
        for tx in range(w // 8):
            out.append(idx[ty * 8: ty * 8 + 8, tx * 8: tx * 8 + 8].copy())
    return out, w // 8, h // 8


def limit_tiles(tiles, cols, n=256):
    """Merge tiles until at most n unique ones: k-means on their colours, each cluster keeps a real tile."""
    uniq = {}
    for t in tiles:
        uniq.setdefault(t.tobytes(), t)
    keys = list(uniq)
    if len(keys) <= n:
        lut = {k: i for i, k in enumerate(keys)}
        return [uniq[k] for k in keys], [lut[t.tobytes()] for t in tiles]
    from sklearn.cluster import KMeans
    pal = np.array(cols, dtype=np.float32)
    vec = np.array([pal[uniq[k]].reshape(-1) for k in keys])
    # the blank (sky) tile keeps its own cluster
    km = KMeans(n_clusters=n, n_init=2, random_state=1).fit(vec)
    reps = []
    for c in range(n):
        members = np.where(km.labels_ == c)[0]
        d = ((vec[members] - km.cluster_centers_[c]) ** 2).sum(1)
        reps.append(uniq[keys[members[d.argmin()]]])
    lut = {k: int(km.labels_[i]) for i, k in enumerate(keys)}
    return reps, [lut[t.tobytes()] for t in tiles]


def m7_blobs(idx, cols, map_w=128):
    """Mode 7: 128x128 byte map (tile numbers) + 256 tiles x 64 bytes (one byte a pixel) + palette."""
    tiles, tw, th = tiles_of(idx)
    reps, nums = limit_tiles(tiles, cols, 256)
    # tile 0 must be the empty one so everything outside the picture is see-through
    blank = None
    for i, t in enumerate(reps):
        if not t.any():
            blank = i
    if blank is None:
        reps = [np.zeros((8, 8), np.int32)] + reps[:255]
        nums = [n + 1 if n + 1 < 256 else 255 for n in nums]
        blank = 0
    elif blank != 0:
        reps[0], reps[blank] = reps[blank], reps[0]
        nums = [blank if n == 0 else (0 if n == blank else n) for n in nums]
    tmap = bytearray(128 * 128)
    for k, n in enumerate(nums):
        tmap[(k // tw) * map_w + (k % tw)] = n
    chr_ = bytearray()
    for t in reps:
        chr_ += bytes(int(v) for v in t.reshape(-1))
    chr_ += bytes(256 * 64 - len(chr_))
    return bytes(tmap), bytes(chr_), pal_bytes(cols)


def flyover(by_name):
    """Town at the bottom, the Bus Stop, the farm at the top: a 1024 x 1024 world at half size."""
    import preview_map
    for n in ("town", "busstop", "farm"):
        preview_map.render_area(by_name[n]).save(f"/tmp/map_{n}.png")
    world = Image.new("RGB", (1024, 1024), (28, 72, 40))
    # a ring of dark forest so the edges look like the Holler's hills
    for name, (x, y) in (("farm", (256, 16)), ("busstop", (352, 412)), ("town", (256, 624))):
        im = Image.open(f"/tmp/map_{name}.png").convert("RGB")
        im = im.resize((im.width // 2, im.height // 2), Image.BOX)
        world.paste(im, (x, y))
    # dirt roads joining them
    from PIL import ImageDraw
    d = ImageDraw.Draw(world)
    d.rectangle([500, 400, 524, 412], fill=(176, 140, 96))
    d.rectangle([500, 604, 524, 624], fill=(176, 140, 96))
    idx, cols = quantize(world, 255)
    m, c, p = m7_blobs(idx, cols)
    return m, c, p


def logo_images():
    im = Image.open("art/logo.png").convert("RGBA")
    return im


def logo_m7():
    """The logo at 128 x 88 for the Mode 7 zoom."""
    im = logo_images()
    small = im.resize((128, 85), Image.LANCZOS)
    canvas = Image.new("RGBA", (128, 88), (0, 0, 0, 0))
    canvas.paste(small, (0, 1))
    mask = np.array(canvas.getchannel("A")) > 96
    rgb = Image.new("RGB", canvas.size, SKY)
    rgb.paste(canvas, mask=canvas.getchannel("A"))
    idx, cols = quantize(rgb, 255, mask)
    return m7_blobs(idx, cols)


def tile8bpp(t):
    out = bytearray()
    for planes in ((0, 1), (2, 3), (4, 5), (6, 7)):
        for y in range(8):
            for pl in planes:
                b = 0
                for x in range(8):
                    if (int(t[y, x]) >> pl) & 1:
                        b |= 0x80 >> x
                out.append(b)
    return out


def text_into(idx, text, y, colour=2, shadow=1):
    """Big (2x) 'PRESS START' from the game's font, centred, into an index image."""
    import fontdata
    order = " abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789,.-"
    w = len(text) * 16
    x0 = (idx.shape[1] - w) // 2
    for k, ch in enumerate(text):
        g = fontdata.GLYPHS[order.index(ch)]
        for gy in range(8):
            for gx in range(8):
                if g[gy][gx] == "1":
                    for dy in range(2):
                        for dx in range(2):
                            X, Y = x0 + k * 16 + gx * 2 + dx, y + gy * 2 + dy
                            idx[Y + 1, X + 1] = shadow if idx[Y + 1, X + 1] in (0, shadow) else idx[Y + 1, X + 1]
                            idx[Y, X] = colour


def logo_mode3():
    """The whole title screen for Mode 3: the logo (256 x 171) and PRESS START below it, 8bpp tiles
    (duplicates shared), a 32x32 map, logo colours 16..255, text colours 1-2 (2 blinks)."""
    im = logo_images()
    full = im.resize((256, 171), Image.LANCZOS)
    canvas = Image.new("RGBA", (256, 224), (0, 0, 0, 0))
    canvas.paste(full, (0, 6))
    mask = np.array(canvas.getchannel("A")) > 96
    rgb = Image.new("RGB", canvas.size, SKY)
    rgb.paste(canvas, mask=canvas.getchannel("A"))
    q = rgb.quantize(colors=240, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    idx = np.array(q, dtype=np.int32) + 16
    idx[~mask] = 0
    text_into(idx, "PRESS START", 190)
    pal = q.getpalette()[: 240 * 3]
    cols = [SKY] + [(0, 0, 0)] * 15 + [tuple(pal[i * 3: i * 3 + 3]) for i in range(240)]
    # text colours for PRESS START (BG2 palette 0, colours 1..3)
    cols[1], cols[2], cols[3] = (40, 24, 64), (248, 232, 160), (248, 248, 248)
    tiles, tw, th = tiles_of(idx)
    uniq, nums = {}, []
    order = []
    for t in tiles:
        k = t.tobytes()
        if k not in uniq:
            uniq[k] = len(order)
            order.append(t)
        nums.append(uniq[k])
    chr_ = bytearray()
    for t in order:
        chr_ += tile8bpp(t)
    tmap = bytearray(2048)
    for k, n in enumerate(nums):
        y, x = k // tw, k % tw
        tmap[(y * 32 + x) * 2] = n & 255
        tmap[(y * 32 + x) * 2 + 1] = n >> 8
    return bytes(chr_), bytes(tmap), pal_bytes(cols), len(order)


def hdma_tables():
    """Per-scanline Mode 7 scale (registers A and D) for the perspective floor, and the TM switch at the horizon."""
    def fx(v):
        v = int(round(v * 256))
        return v & 0xFFFF
    ad = bytearray()
    ad += bytes((HORIZON,)) + bytes((0, 1))         # above the horizon: scale 1 (the floor is hidden there)
    lines = list(range(HORIZON, 224))
    pos = 0
    while pos < len(lines):
        n = min(127, len(lines) - pos)
        ad.append(0x80 | n)
        for l in lines[pos:pos + n]:
            s = min(PERSP / max(1, l - HORIZON + 1), 64.0)
            v = fx(s)
            ad += bytes((v & 255, v >> 8))
        pos += n
    ad.append(0)
    tm = bytes((HORIZON, 0x00, 1, 0x11, 0))           # BG1 (+ sprites) only below the horizon
    return bytes(ad), tm


def studio_mode3():
    """NOTAREAL Game Studio logo for Mode 3 (shown before the opening): fitted on black, 8bpp tiles, 32x32 map."""
    src = Image.open("art/notareal_logo.png").convert("RGB")
    bbox = Image.eval(src.convert("L"), lambda v: 255 if v > 28 else 0).getbbox()
    src = src.crop(bbox)
    w, h = src.size
    s = min(232 / w, 176 / h)
    small = src.resize((int(w * s) // 8 * 8, int(h * s) // 8 * 8), Image.LANCZOS)
    canvas = Image.new("RGB", (256, 224), (0, 0, 0))
    ox, oy = (256 - small.width) // 2 // 8 * 8, (224 - small.height) // 2 // 8 * 8
    canvas.paste(small, (ox, oy))
    q = canvas.quantize(colors=255, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
    pal = q.getpalette()[: 255 * 3]
    idx = np.array(q, dtype=np.int32) + 1
    dark = np.array(canvas.convert("L")) < 6
    idx[dark] = 0
    cols = [(0, 0, 0)] + [tuple(pal[i * 3: i * 3 + 3]) for i in range(255)]
    tiles, tw, th = tiles_of(idx)
    uniq, nums, order = {}, [], []
    for t in tiles:
        k = t.tobytes()
        if k not in uniq:
            uniq[k] = len(order)
            order.append(t)
        nums.append(uniq[k])
    assert len(order) <= 640, f"studio logo needs {len(order)} tiles"
    chr_ = bytearray()
    for t in order:
        chr_ += tile8bpp(t)
    tmap = bytearray(2048)
    for k, n in enumerate(nums):
        y, x = k // tw, k % tw
        tmap[(y * 32 + x) * 2] = n & 255
        tmap[(y * 32 + x) * 2 + 1] = n >> 8
    return bytes(chr_), bytes(tmap), pal_bytes(cols), len(order)
