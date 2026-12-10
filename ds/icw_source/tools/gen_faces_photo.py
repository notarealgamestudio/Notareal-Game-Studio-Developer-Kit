"""Build head textures for the cast from the face-wrap photos in refs/photos.
Output per character: rom/data/fc_<name>.bin = 256-colour palette (512 bytes, RGB555) + 128x128 indices
(cylindrical layout: u wraps the head, face centre at u=32/64, eyes at v~31.5/64), plus rom/source/skin_gen.h
with each character's body skin tone sampled from their face. Characters without a wrap of their own get a new
face made by blending and altering the supplied ones."""
import sys, struct, random
from PIL import Image, ImageDraw, ImageFilter, ImageEnhance, ImageOps
OUT = sys.argv[1]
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

def portrait(name):
    """The menu picture: a head-and-shoulders portrait built from the face - head, hair, neck, shoulders, dark backdrop.
    A flat face-wrap photo on its own is only skin, so the head is cut out of the wrap and set on a backdrop."""
    wrap = F[name]
    px = list(wrap.crop((30, 70, 40, 80)).get_flattened_data() if hasattr(wrap, "get_flattened_data") else wrap.crop((30, 70, 40, 80)).getdata())
    n = len(px); skin = tuple(sum(p[i] for p in px) // n for i in range(3))
    def sh(c, k): return tuple(max(0, min(255, int(v * k))) for v in c)
    S = 46 * 4
    bg = Image.new("RGB", (S, S), (9, 9, 12)); d = ImageDraw.Draw(bg)
    for y in range(S): d.line((0, y, S, y), fill=sh((26, 24, 32), 0.55 + y / (S * 1.4)))   # soft backdrop
    d.ellipse((S * 0.00, S * 0.86, S * 1.00, S * 1.70), fill=sh(skin, 0.34))               # shoulders
    d.ellipse((S * 0.05, S * 0.90, S * 0.95, S * 1.75), fill=sh(skin, 0.26))
    d.rectangle((S * 0.425, S * 0.55, S * 0.575, S * 0.92), fill=sh(skin, 0.72))            # neck
    head = wrap.crop((64 - 36, 10, 64 + 36, 94)).resize((int(S * 0.60), int(S * 0.74)), Image.LANCZOS)
    m = Image.new("L", head.size, 0)
    ImageDraw.Draw(m).ellipse((0, 0, head.size[0] - 1, head.size[1] - 1), fill=255)
    bg.paste(head, (int(S * 0.20), int(S * 0.05)), m.filter(ImageFilter.GaussianBlur(2)))
    out = bg.resize((46, 46), Image.LANCZOS)
    return ImageEnhance.Sharpness(ImageEnhance.Contrast(out).enhance(1.06)).enhance(1.2)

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

W = {k: wrap(k)[0] for k in SRC}
F = {}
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
for i, (name, im) in enumerate(F.items()):
    q = im.quantize(256, method=Image.MEDIANCUT, dither=Image.NONE)
    pal = q.getpalette()[:768]; pal += [0] * (768 - len(pal))
    out = bytearray()
    for k in range(256): out += struct.pack("<H", (pal[k * 3] >> 3) | ((pal[k * 3 + 1] >> 3) << 5) | ((pal[k * 3 + 2] >> 3) << 10))
    out += q.tobytes()
    open(f"{OUT}/fc_{name}.bin", "wb").write(out)
    por = portrait(name)
    pb = bytearray()
    for pr, pg, pbb in por.getdata(): pb += struct.pack("<H", (pr >> 3) | ((pg >> 3) << 5) | ((pbb >> 3) << 10) | 0x8000)
    open(f"{OUT}/por_{name}.bin", "wb").write(pb)
    r, g, b = avg(im)
    hdr.append("#define SKIN_%s RGB15(%d, %d, %d)" % (name.upper(), r >> 3, g >> 3, b >> 3))
    prev.paste(im, ((i % 7) * R, (i // 7) * R))
open("rom/source/skin_gen.h", "w").write("\n".join(hdr).replace("SKIN_PYTHON", "SKIN_VIPER") + "\n")
prev.save(f"{OUT}/../faces_all_preview.png")
print(len(F), "faces")
