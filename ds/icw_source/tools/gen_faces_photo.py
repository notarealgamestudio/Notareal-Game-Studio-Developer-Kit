"""Build head textures for the cast from the face-wrap photos in refs/photos.
Output per character: rom/data/fc_<name>.bin = 256-colour palette (512 bytes, RGB555) + 128x128 indices
(cylindrical layout: u wraps the head, face centre at u=32/64, eyes at v~31.5/64), plus rom/source/skin_gen.h
with each character's body skin tone sampled from their face. Characters without a wrap of their own get a new
face made by blending and altering the supplied ones."""
import sys, struct, random, math
from PIL import Image, ImageDraw, ImageFilter, ImageEnhance, ImageOps, ImageChops
OUT = sys.argv[1] if len(sys.argv) > 1 else "data"
rnd = random.Random(5)
R = 128; K = R / 64.0
def U(v): return int(v * K)

SRC = {  # file, (left eye x, right eye x), eye y
    "steve": ("steve_facewrap.jpg", (247, 400), 327), "rebecca": ("rebecca_facewrap.jpg", (505, 1015), 715),
    "joe": ("joe_facewrap.jpg", (254, 397), 324), "danny": ("danny_facewrap.png", (325, 547), 338),
    "monte": ("monte_facewrap.png", (330, 558), 384), "austin": ("austin_facewrap.png", (500, 812), 530),
    # the owner's second round of wraps (December 2026)
    "viper": ("viper_facewrap.jpg", (265, 345), 230), "vane": ("vane_facewrap.jpg", (205, 375), 245),
    "squid": ("squid_facewrap.jpg", (205, 400), 250), "michelle": ("michelle_facewrap.jpg", (545, 1145), 695),
    "thief": ("thief_facewrap.jpg", (360, 613), 488),   # his own white-mask photo (December 2026)
}

def wrap(name):
    fn, (xl, xr), ey = SRC[name]
    im = Image.open("refs/photos/" + fn).convert("RGB")
    d = xr - xl; scale = d / 11.0; cx = (xl + xr) / 2
    x0, y0 = cx - 32 * scale, ey - 31.5 * scale
    size = int(64 * scale)
    skin = im.getpixel((6, im.height // 2))          # the wrap's own flat skin tone, so there is no seam
    big = Image.new("RGB", (size, size), skin); big.paste(im, (int(-x0), int(-y0)))
    mask = Image.new("L", (size, size), 0); md = ImageDraw.Draw(mask)
    m = int(im.width * 0.06)
    md.rectangle((int(-x0) + m, max(0, int(-y0)) + m // 2, int(-x0) + im.width - m, int(-y0) + im.height - m), fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(scale * 1.6))
    big = Image.composite(big, Image.new("RGB", (size, size), skin), mask)
    return big.resize((R, R), Image.LANCZOS), skin

# ---------------------------------------------------------------- menu portraits: the real face photo on a drawn head
STYLE = {  # hairstyle, feminine, hair, hair2, shirt colour, shirt style
    "steve": ("mullet", 0, (52, 36, 28), (120, 70, 44), (34, 44, 86), "shirt"),
    "austin": ("bun", 0, (16, 14, 14), (16, 14, 14), (200, 40, 44), "shirt"),
    "python": ("short", 0, (22, 18, 16), (22, 18, 16), (40, 130, 60), "sleeveless"),   # Viper has hair in his photo: a drawn crop on top so it is not cut off
    "joe": ("long", 0, (18, 16, 20), (18, 16, 20), (30, 30, 36), "shirt"),
    "michelle": ("pony", 1, (60, 40, 32), (60, 40, 32), (40, 80, 180), "shirt"),
    "danny": ("curly", 0, (132, 86, 56), (98, 60, 38), (110, 110, 120), "sleeveless"),
    "rebecca": ("long", 1, (44, 30, 26), (44, 30, 26), (120, 120, 126), "shirt"),
    "cliff": ("short", 0, (120, 84, 56), (120, 84, 56), (40, 80, 180), "shirt"),
    "squid": ("short", 0, (176, 146, 92), (176, 146, 92), (40, 130, 90), "shirt"),
    "vane": ("long", 1, (156, 156, 164), (156, 156, 164), (28, 28, 34), "shirt"),
    "thief": ("long", 0, (108, 108, 116), (108, 108, 116), (40, 40, 48), "shirt"),
    "monte": ("bald", 0, (0, 0, 0), (0, 0, 0), (236, 236, 230), "vest"),
    "heather": ("long", 1, (72, 136, 240), (72, 136, 240), (40, 80, 180), "shirt"),
    "dex": ("bun", 0, (16, 14, 14), (16, 14, 14), (120, 60, 160), "shirt"),
    "ref": ("short", 0, (70, 60, 56), (70, 60, 56), (235, 235, 235), "stripes"),
}
CHIN = 0.722                                   # the chin, in tile fractions
HEAD = [(0.035, 0.000), (0.048, 0.056), (0.070, 0.107), (0.100, 0.147), (0.140, 0.174),
        (0.190, 0.190), (0.250, 0.200), (0.320, 0.205), (0.395, 0.204), (0.465, 0.195),
        (0.530, 0.181), (0.585, 0.161), (0.632, 0.134), (0.672, 0.102), (0.702, 0.062), (0.722, 0.000)]
FX0, FX1, FY0, FY1, VCHIN = 20.0, 46.0, 11.0, 52.0, 50.0   # the face region of a wrap, in wrap units


def prof(rows, y):
    for i in range(len(rows) - 1):
        y0, w0 = rows[i]; y1, w1 = rows[i + 1]
        if y0 <= y <= y1:
            t = (y - y0) / (y1 - y0) if y1 > y0 else 0.0
            t = t * t * (3 - 2 * t)
            return w0 + (w1 - w0) * t
    return rows[0][1] if y < rows[0][0] else rows[-1][1]


def rowmask(S, rows, blur=1.4, sx=1.0):
    m = Image.new("L", (S, S), 0); d = ImageDraw.Draw(m)
    for y in range(max(0, int(rows[0][0] * S)), min(S, int(rows[-1][0] * S) + 1)):
        w = prof(rows, y / float(S)) * sx * S
        if w > 0: d.line((S * 0.5 - w, y, S * 0.5 + w, y), fill=255)
    return m.filter(ImageFilter.GaussianBlur(blur))


def paint(img, mask, fn):
    px = img.load(); mp = mask.load(); bb = mask.getbbox()
    if not bb: return
    x0, y0, x1, y1 = bb
    for y in range(y0, y1):
        for x in range(x0, x1):
            a = mp[x, y]
            if not a: continue
            c = fn(x, y)
            if a >= 254: px[x, y] = c
            else:
                o = px[x, y]; t = a / 255.0
                px[x, y] = (int(o[0] + (c[0] - o[0]) * t), int(o[1] + (c[1] - o[1]) * t), int(o[2] + (c[2] - o[2]) * t))


def mult(img, mask, kf):
    px = img.load(); mp = mask.load(); bb = mask.getbbox()
    if not bb: return
    x0, y0, x1, y1 = bb
    for y in range(y0, y1):
        for x in range(x0, x1):
            a = mp[x, y]
            if not a: continue
            c = px[x, y]; k = kf(x, y)
            n = (min(255, int(c[0] * k)), min(255, int(c[1] * k)), min(255, int(c[2] * k)))
            if a >= 254: px[x, y] = n
            else:
                t = a / 255.0
                px[x, y] = (int(c[0] + (n[0] - c[0]) * t), int(c[1] + (n[1] - c[1]) * t), int(c[2] + (n[2] - c[2]) * t))


def hair_tex(S, c1, seed=3):
    """hair colour with fine strands, so a flat fill reads as hair at menu size"""
    im = Image.new("RGB", (S, S), c1); d = ImageDraw.Draw(im); r = random.Random(seed)
    for i in range(int(S * 2.6)):
        x = r.uniform(0, S); y = r.uniform(0, S)
        d.line((x, y, x + r.uniform(-1.6, 1.6), y + r.uniform(3, 10)), fill=shade(c1, r.choice([0.70, 1.24, 1.5])), width=1)
    return im


def lock_curve(S, pts):
    """hair falling beside the face: a band each side, from the temple down to the shoulders"""
    m = Image.new("L", (S, S), 0); d = ImageDraw.Draw(m)
    for s in (-1, 1):
        outer = [(S * (0.5 + s * o), S * y) for y, i, o in pts]
        inner = [(S * (0.5 + s * i), S * y) for y, i, o in reversed(pts)]
        d.polygon(outer + inner, fill=255)
    return m.filter(ImageFilter.GaussianBlur(S * 0.011))


def hair_shape(S, hs, fem, low=0.0, crown=0.0):
    """three masks: hair behind the head, hair over the top of the head, hair beside the face.
    low drops the hairline; crown lifts the top of the hair so it covers the crown instead of leaving a rim of skin."""
    back = Image.new("L", (S, S), 0); cap = Image.new("L", (S, S), 0); lock = Image.new("L", (S, S), 0)
    if hs == "bald":
        return back, cap, lock
    # the hair over the top of the head, cut away below the hairline
    crows = [(0.052, 0.000), (0.062, 0.060), (0.082, 0.112), (0.110, 0.152), (0.148, 0.180), (0.196, 0.200), (0.250, 0.212), (0.310, 0.220)]
    if crown:
        crows = [(max(0.0, y - crown), w) for y, w in crows]
    if hs in ("long", "pony"):
        crows = crows[:7]
    if hs == "curly":
        crows = [(y, w + 0.024) for y, w in crows]
    cap = rowmask(S, crows, 2.0)
    hl, tp = (0.222, 0.310) if fem else (0.210, 0.290)
    if hs == "curly": hl, tp = 0.218, 0.310
    hl += low; tp += low
    e = Image.new("L", (S, S), 0); d = ImageDraw.Draw(e); pts = []
    for i in range(25):
        t = i / 24.0
        k = abs(t - 0.5) * 2.0
        pts.append((S * (0.5 - 0.150 + 0.30 * t), S * (hl + (tp - hl) * (k ** 2.4))))
    d.polygon(pts + [(S * 0.82, S * 0.95), (S * 0.18, S * 0.95)], fill=255)
    cap = ImageChops.subtract(cap, e.filter(ImageFilter.GaussianBlur(S * 0.008)))
    if hs in ("long", "pony", "mullet"):
        drop = 0.84 if hs == "long" else (0.80 if hs == "pony" else 0.76)
        back = rowmask(S, [(0.070, 0.030), (0.085, 0.085), (0.112, 0.138), (0.150, 0.182), (0.205, 0.208),
                           (0.290, 0.226), (0.400, 0.238), (0.550, 0.248), (0.700, 0.256), (drop, 0.262)], 2.0)
        end = 0.95 if hs == "long" else (0.90 if hs == "pony" else 0.62)
        pts = [(0.190, 0.196, 0.214), (0.260, 0.202, 0.228), (0.340, 0.208, 0.238), (0.440, 0.214, 0.248),
               (0.560, 0.222, 0.258), (0.700, 0.232, 0.268), (0.820, 0.242, 0.278), (end, 0.250, 0.286)]
        if hs == "mullet":
            pts = pts[:4] + [(0.540, 0.212, 0.250), (0.620, 0.222, 0.258)]
        if hs == "pony": pts = pts[:1] + [(0.280, 0.204, 0.230)]
        lock = lock_curve(S, pts)
        # the hair falls each side of the neck, not across it
        notch = Image.new("L", (S, S), 0); nd = ImageDraw.Draw(notch)
        nd.polygon([(S * 0.395, S * 0.640), (S * 0.605, S * 0.640), (S * 0.665, S), (S * 0.335, S)], fill=255)
        back = ImageChops.subtract(back, notch.filter(ImageFilter.GaussianBlur(S * 0.012)))
    elif hs == "curly":
        lock = lock_curve(S, [(0.190, 0.150, 0.222), (0.250, 0.170, 0.238), (0.320, 0.186, 0.240), (0.400, 0.196, 0.232)])
    elif hs == "short":
        lock = lock_curve(S, [(0.190, 0.150, 0.208), (0.240, 0.172, 0.220), (0.300, 0.186, 0.216), (0.345, 0.192, 0.210)])
    if hs in ("bun", "pony"):
        d = ImageDraw.Draw(back)
        d.ellipse((S * 0.5 - S * (0.070 if hs == "pony" else 0.052), S * 0.048, S * 0.5 + S * (0.070 if hs == "pony" else 0.052), S * 0.160), fill=255)
        if hs == "pony": d.ellipse((S * 0.28, S * 0.12, S * 0.44, S * 0.30), fill=255)
        back = back.filter(ImageFilter.GaussianBlur(S * 0.010))
    return back, cap, lock


def portrait(name):
    """The menu picture: the person's real face from the photo, on a drawn head with hair, ears, neck and shoulders.
    The face is the photo; only the head around it is drawn."""
    hs, fem, hair, hair2, top, shirt = STYLE[name]
    S = 368
    wrap = F[name]
    rows = [(y, w * (0.94 if fem else 1.0)) for y, w in HEAD]
    # ---- the face from the photo, and its skin tone
    fy0 = FY0
    crop = wrap.crop((int(FX0 * 2), int(fy0 * 2), int(FX1 * 2), int(FY1 * 2)))
    hair_low = 0.0
    if name == "python":
        # Viper has hair in his photo and the crop cut it off in a straight line at the top. The drawn hair above the
        # face is now his own hair colour, taken from the top of the photo, so the two meet instead of showing a band.
        hp = list(crop.crop((8, 0, 32, 3)).getdata()); hn = len(hp)
        hair = tuple(sorted(q[i] for q in hp)[hn // 2] for i in range(3))
    cp = list(crop.crop((6, 34, 20, 52)).getdata()); n = len(cp)
    skin = tuple(sorted(q[i] for q in cp)[n // 2] for i in range(3))
    hw40 = prof(rows, 0.40)
    unit = hw40 * 1.93 / (FX1 - FX0)                  # tile fraction per wrap unit
    fwid = (FX1 - FX0) * unit * 0.985                  # a little narrower than the head
    fhei = (FY1 - fy0) * unit
    rx0 = (0.5 - fwid / 2) * S; ry0 = (CHIN - (VCHIN - fy0) * unit) * S

    # ---- backdrop
    img = Image.new("RGB", (S, S)); p = img.load()
    for y in range(S):
        fy = y / float(S)
        for x in range(S):
            dd = math.hypot((x / float(S) - 0.5) * 1.45, (fy - 0.34) * 1.05)
            k = max(0.0, 1.0 - dd * 0.95)
            p[x, y] = mix((16, 15, 20), (84, 74, 80), k * k)

    def body_k(x, y):
        nx = (x - S * 0.5) / float(S)
        return max(0.55, min(1.15, 1.06 - 0.34 * (nx + 0.35) - 0.16 * max(0.0, y / float(S) - 0.84)))
    # ---- hair behind the head (the shoulders go over it, so it sits behind them)
    back, cap, lock = hair_shape(S, hs, fem, hair_low, 0.024 if name == "python" else 0.0)
    ht = hair_tex(S, hair, seed=len(name))

    def hair_k(x, y):
        nx = (x - S * 0.5) / float(S)
        return max(0.50, min(1.45, 1.20 - 1.6 * (nx + 0.08) * (nx + 0.08)))
    if back.getbbox(): paint(img, back, lambda x, y: shade(ht.getpixel((x, y)), hair_k(x, y) * 0.88))
    # ---- shoulders and shirt
    tm = rowmask(S, [(0.790, 0.115), (0.830, 0.225), (0.872, 0.315), (0.916, 0.385), (0.962, 0.440), (1.200, 0.485)], 2.0)
    bare = shirt in ("sleeveless", "vest")
    if shirt == "stripes":
        paint(img, tm, lambda x, y: shade(top if ((x - S * 0.5) / (S * 0.045)) % 2 < 1 else (20, 20, 24), body_k(x, y)))
    else:
        paint(img, tm, lambda x, y: shade(skin if bare else top, body_k(x, y)))
    if bare:
        crows = [(0.905, 0.190), (0.925, 0.250), (0.960, 0.310), (1.200, 0.370)] if shirt == "vest" else [(0.900, 0.300), (0.940, 0.345), (1.200, 0.405)]
        paint(img, rowmask(S, crows, 2.0), lambda x, y: shade(top, body_k(x, y)))
        if shirt == "vest":
            for s in (-1, 1):
                d = ImageDraw.Draw(img)
                d.line((S * (0.5 + s * 0.115), S * 0.800, S * (0.5 + s * 0.135), S * 0.910), fill=shade(top, 0.92), width=int(S * 0.035))
    else:
        d = ImageDraw.Draw(img)
        d.ellipse((S * 0.5 - S * 0.145, S * 0.760, S * 0.5 + S * 0.145, S * 0.845), fill=shade(top, 0.55))     # collar
    # ---- neck, in the chin's shadow
    nm = rowmask(S, [(0.620, 0.074), (0.680, 0.082), (0.740, 0.090), (0.800, 0.100), (0.870, 0.114)], 1.6)
    paint(img, nm, lambda x, y: shade(skin, 0.62 + 0.30 * min(1.0, max(0.0, (y / float(S) - 0.60) / 0.12))))
    # ---- the head: skin, then the photo face on it
    hm = rowmask(S, rows, 1.6)
    paint(img, hm, lambda x, y: shade(skin, 0.94))
    face = crop.resize((int(fwid * S), int(fhei * S)), Image.LANCZOS)
    face = ImageEnhance.Contrast(ImageEnhance.Color(face).enhance(1.16)).enhance(1.07)
    cut = Image.new("L", (S, S), 0)
    ImageDraw.Draw(cut).rectangle((rx0, ry0, rx0 + face.width, ry0 + face.height), fill=255)
    fm = ImageChops.multiply(rowmask(S, [(y, w * 0.995) for y, w in rows], 2.4), cut.filter(ImageFilter.GaussianBlur(S * 0.014)))
    img.paste(face, (int(rx0), int(ry0)), fm.crop((int(rx0), int(ry0), int(rx0) + face.width, int(ry0) + face.height)))
    if name == "python":
        # His photo hair was a different brown from the drawn hair, so it read as a band across the forehead. Repaint
        # the dark (hair) pixels of the photo in the drawn hair's own texture: the hairline keeps the photo's shape and
        # the hair above it is one material.
        px = img.load(); sk = sum(skin)
        for y in range(int(ry0), int(ry0 + face.height)):
            for x in range(int(rx0), int(rx0 + face.width)):
                r, g, b = px[x, y]
                if r + g + b < sk * 0.62:
                    px[x, y] = shade(ht.getpixel((x, y)), hair_k(x, y))

    def face_k(x, y):
        nx = (x - S * 0.5) / (S * hw40); ny = (y / float(S) - 0.04) / 0.68
        k = 1.04 - 0.11 * nx - 0.18 * max(0.0, nx) ** 2 - 0.10 * max(0.0, ny - 0.84) + 0.05 * max(0.0, 0.30 - ny)
        return max(0.72, min(1.14, k))
    mult(img, hm, face_k)
    # ---- ears
    if hs in ("short", "bun", "mullet", "bald", "curly"):
        for s in (-1, 1):
            ex = S * (0.5 + s * (hw40 + 0.006)); d = ImageDraw.Draw(img)
            d.ellipse((ex - S * 0.023, S * 0.365, ex + S * 0.023, S * 0.462), fill=shade(skin, 0.90 if s < 0 else 0.78))
            d.arc((ex - S * 0.014, S * 0.385, ex + S * 0.014, S * 0.445), 200, 340, fill=shade(skin, 0.62), width=max(1, int(S * 0.006)))
    # ---- hair over the top of the head and beside the face
    if cap.getbbox(): paint(img, cap, lambda x, y: shade(ht.getpixel((x, y)), hair_k(x, y)))
    if lock.getbbox(): paint(img, lock, lambda x, y: shade(ht.getpixel((x, y)), hair_k(x, y) * 0.9))
    # a sheen on the hair, so it reads as hair and not as a hood
    allh = ImageChops.lighter(ImageChops.lighter(back, cap), lock)
    sheen = Image.new("L", (S, S), 0); sd = ImageDraw.Draw(sheen)
    if name == "python":
        sd.ellipse((S * 0.22, S * 0.050, S * 0.78, S * 0.200), fill=150)      # one even sheen, so the crop is not lop-sided
    else:
        sd.ellipse((S * 0.15, S * 0.050, S * 0.64, S * 0.215), fill=195)
        sd.ellipse((S * 0.74, S * 0.090, S * 0.96, S * 0.300), fill=90)
    sheen = ImageChops.multiply(sheen.filter(ImageFilter.GaussianBlur(S * 0.032)), allh)
    paint(img, sheen, lambda x, y: shade(hair, 1.95))
    out = img.resize((46, 46), Image.LANCZOS)
    return ImageEnhance.Sharpness(ImageEnhance.Contrast(out).enhance(1.08)).enhance(1.35)

def tint(im, f, sat=1.0):
    r, g, b = im.split()
    im = Image.merge("RGB", (r.point(lambda v: min(255, int(v * f[0]))), g.point(lambda v: min(255, int(v * f[1]))), b.point(lambda v: min(255, int(v * f[2])))))
    return ImageEnhance.Color(im).enhance(sat)
def stretch(im, sx, sy):
    w, h = int(R * sx), int(R * sy)
    big = im.resize((w, h), Image.LANCZOS)
    out = Image.new("RGB", (R, R), im.getpixel((2, R // 2)))
    out.paste(big, ((R - w) // 2, U(31.5) - int(U(31.5) * sy)))
    return out
def avg(im, box=(U(24), U(36), U(27), U(40))):
    px = list(im.crop(box).getdata()); n = len(px)
    return tuple(sum(p[i] for p in px) // n for i in range(3))

def strands(over, cols, n=500, ln=8):
    d = ImageDraw.Draw(over)
    for i in range(n):
        x = rnd.uniform(0, 64); y = rnd.uniform(0, 64)
        d.line((U(x), U(y), U(x) + rnd.randint(-2, 2), U(y) + ln), fill=rnd.choice(cols))
def shade(c, k): return tuple(max(0, min(255, int(v * k))) for v in c)
def mix(a, b, t): return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))

def hair_long(im, hair, part=True, top=21):
    over = Image.new("RGB", (R, R), hair); strands(over, [shade(hair, 1.35), shade(hair, 0.7), shade(hair, 1.6)])
    m = Image.new("L", (R, R), 0); d = ImageDraw.Draw(m)
    d.rectangle((0, 0, R, U(top)), fill=255); d.ellipse((U(21.5), U(top - 5.5), U(42.5), U(top + 9)), fill=0); d.rectangle((0, 0, R, U(top - 4.5)), fill=255)
    d.rectangle((0, 0, U(19.5), R), fill=255); d.rectangle((U(44.5), 0, R, R), fill=255)
    if part: d.polygon([(U(21), U(16)), (U(30), U(15.5)), (U(22), U(27))], fill=255)
    return Image.composite(over, im, m.filter(ImageFilter.GaussianBlur(1.2)))
def hair_back(im, hair, top=17, side=17):
    """Pulled back tight (bun / short crop): top, temples and the whole back of the head."""
    over = Image.new("RGB", (R, R), hair); strands(over, [shade(hair, 1.4), shade(hair, 0.7)], 300, 5)
    m = Image.new("L", (R, R), 0); d = ImageDraw.Draw(m)
    d.rectangle((0, 0, R, U(top)), fill=255); d.ellipse((U(20), U(top - 4), U(44), U(top + 10)), fill=0); d.rectangle((0, 0, R, U(top - 3)), fill=255)
    d.rectangle((0, 0, U(side), U(40)), fill=255); d.rectangle((U(64 - side), 0, R, U(40)), fill=255)
    d.rectangle((0, 0, U(9), U(50)), fill=255); d.rectangle((U(55), 0, R, U(50)), fill=255)
    return Image.composite(over, im, m.filter(ImageFilter.GaussianBlur(1.5)))
def buzz(im, hair, strength=0.55, top=15):
    """Clipper-short hair as a stubble shadow over the scalp, all the way round."""
    px = im.load()
    for y in range(U(38)):
        for x in range(R):
            u = x / K
            if 19.5 < u < 44.5 and y > U(top): continue
            k = strength * max(0.0, 1.0 - max(0, y - U(22)) / U(16.0)) * rnd.uniform(0.8, 1.1)
            r, g, b = px[x, y]
            px[x, y] = (int(r + (hair[0] - r) * k), int(g + (hair[1] - g) * k), int(b + (hair[2] - b) * k))
    return im
def hair_steve(im, hair=(52, 36, 28), back=(120, 70, 44)):
    im = buzz(im, hair, 0.8, 14)
    top = Image.new("L", (R, R), 0); td = ImageDraw.Draw(top)
    td.rectangle((0, 0, R, U(13)), fill=255); td.ellipse((U(20), U(9), U(44), U(19)), fill=255); td.ellipse((U(21.5), U(14.5), U(42.5), U(30)), fill=0)
    over = Image.new("RGB", (R, R), hair); strands(over, [(74, 52, 40), (36, 24, 20)], 300, 4)
    im.paste(over, (0, 0), top.filter(ImageFilter.GaussianBlur(1.0)))
    d = ImageDraw.Draw(im)
    for x0, x1 in ((0, U(9)), (U(55), R)):
        d.rectangle((x0, 0, x1, R), fill=back)
        for i in range(60):
            x = rnd.uniform(x0, x1); y = rnd.uniform(0, R); d.line((x, y, x, y + 6), fill=rnd.choice([(150, 92, 58), (92, 52, 34)]))
    fx, fy = U(41.2), U(35.2)                    # flame tattoo beside the left eye
    d.polygon([(fx, fy - 5), (fx + 3, fy - 1), (fx + 3, fy + 2), (fx, fy + 4), (fx - 3, fy + 2), (fx - 2, fy - 1)], fill=(226, 70, 30))
    d.polygon([(fx, fy - 2), (fx + 1, fy + 1), (fx, fy + 3), (fx - 1, fy + 1)], fill=(255, 200, 60))
    return im
def shades(im):
    d = ImageDraw.Draw(im)
    d.rounded_rectangle((U(21.5), U(28.2), U(42.5), U(35.2)), 3, fill=(212, 170, 50))
    d.rounded_rectangle((U(22.4), U(28.9), U(31.3), U(34.6)), 3, fill=(36, 28, 14)); d.rounded_rectangle((U(32.7), U(28.9), U(41.6), U(34.6)), 3, fill=(36, 28, 14))
    d.line((U(24), U(30), U(27), U(30)), fill=(140, 120, 80), width=1)
    d.line((U(13), U(31), U(21.5), U(31)), fill=(212, 170, 50), width=2); d.line((U(42.5), U(31), U(51), U(31)), fill=(212, 170, 50), width=2)
    return im

F = {}          # name -> 128x128 wrap picture: the head skin the engine paints
W = {}          # name -> wrap cut from a photo


def build_from_photos():
    """Every face and portrait, from the photos in refs/photos."""
    global W
    W = {k: wrap(k)[0] for k in SRC}
    F.clear()
    F["steve"] = hair_steve(W["steve"].copy())
    F["rebecca"] = hair_long(W["rebecca"].copy(), (44, 30, 26))
    F["joe"] = hair_long(W["joe"].copy(), (18, 16, 20), part=False)
    F["danny"] = buzz(W["danny"].copy(), (150, 96, 60), 0.35)
    F["monte"] = buzz(W["monte"].copy(), (30, 22, 18), 0.4)
    F["austin"] = hair_back(W["austin"].copy(), (16, 14, 14))
    # --- new faces made from the supplied ones (blended, flipped, reshaped, recoloured)
    flip = ImageOps.mirror
    F["python"] = hair_back(buzz(W["viper"].copy(), (22, 18, 16), 0.6, 16), (22, 18, 16), 18, 18)
    F["michelle"] = hair_back(W["michelle"].copy(), (60, 40, 32), 17, 16)
    F["squid"] = hair_back(W["squid"].copy(), (176, 146, 92), 16, 15)
    F["cliff"] = hair_back(tint(stretch(Image.blend(flip(W["joe"]), W["steve"], 0.6), 1.04, 1.06), (1.04, 1.02, 1.0), 0.9), (120, 84, 56), 16, 14)
    F["vane"] = hair_long(W["vane"].copy(), (156, 156, 164), part=False, top=20)
    F["ref"] = hair_back(tint(Image.blend(flip(W["steve"]), W["joe"], 0.5), (1.02, 1.0, 0.98), 0.9), (70, 60, 56), 16, 14)
    F["heather"] = hair_long(tint(stretch(Image.blend(flip(W["rebecca"]), W["joe"], 0.15), 1.03, 0.98), (1.03, 1.0, 0.98)), (72, 136, 240))
    F["dex"] = hair_back(tint(Image.blend(W["monte"], flip(W["austin"]), 0.7), (1.0, 1.0, 1.0)), (16, 14, 14), 17, 16)
    F["thief"] = W["thief"].copy()          # the owner's white-mask photo, used as it is

    hdr = ["// Generated by tools/gen_faces_photo.py: body skin tones sampled from the face textures."]
    prev = Image.new("RGB", (R * 7, R * 2))
    pors = []
    for i, (name, im) in enumerate(F.items()):
        q = im.quantize(256, method=Image.MEDIANCUT, dither=Image.NONE)
        pal = q.getpalette()[:768]; pal += [0] * (768 - len(pal))
        out = bytearray()
        for k in range(256): out += struct.pack("<H", (pal[k * 3] >> 3) | ((pal[k * 3 + 1] >> 3) << 5) | ((pal[k * 3 + 2] >> 3) << 10))
        out += q.tobytes()
        open(f"{OUT}/fc_{name}.bin", "wb").write(out)
        por = portrait(name); pors.append((name, por))
        pb = bytearray()
        for pr, pg, pbb in por.getdata(): pb += struct.pack("<H", (pr >> 3) | ((pg >> 3) << 5) | ((pbb >> 3) << 10) | 0x8000)
        open(f"{OUT}/por_{name}.bin", "wb").write(pb)
        r, g, b = avg(im)
        hdr.append("#define SKIN_%s RGB15(%d, %d, %d)" % (name.upper(), r >> 3, g >> 3, b >> 3))
        prev.paste(im, ((i % 7) * R, (i // 7) * R))
    open("rom/source/skin_gen.h", "w").write("\n".join(hdr).replace("SKIN_PYTHON", "SKIN_VIPER") + "\n")
    prev.save(f"{OUT}/../faces_all_preview.png")
    sheet = Image.new("RGB", (5 * 190 + 12, 3 * 214 + 12), (18, 18, 22)); sd = ImageDraw.Draw(sheet)
    for i, (n, por) in enumerate(pors):
        x = 6 + (i % 5) * 190; y = 6 + (i // 5) * 214
        sheet.paste(por.resize((184, 184), Image.NEAREST), (x, y))
        sd.text((x + 2, y + 186), n.upper(), fill=(235, 235, 235))
    sheet.save(f"{OUT}/../portraits_all_preview.png")
    print(len(F), "faces")


if __name__ == "__main__":
    build_from_photos()
