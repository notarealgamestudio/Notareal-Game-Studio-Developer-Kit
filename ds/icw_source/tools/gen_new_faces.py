"""Build the faces and the menu portraits for the eight new wrestlers, from the owner's face wraps.

The wraps are in refs/photos (bmac_facewrap.jpg and so on), the same place and the same rule as the first
fifteen: the eyes are measured in the picture, the wrap is cut so the face centre sits at u 32/64 and the
eyes at v 31.5/64, then the person's hair is drawn in their own colour. The portrait is drawn by the same
portrait() as the first fifteen, so every tile on the picker is the same style.

The new heads are 64x64 (4,608 B each) instead of 128x128 (16,896 B each): eight photo-sized maps did not
fit the EWRAM the ROM is loaded into (the link failed by 51,840 B). 64x64 is the painted-face size the
engine already draws, through load_face64().

Writes data/fc_<name>.bin, data/por_<name>.bin and the SKIN_ defines for source/skin_gen.h. Run from
ds/icw_source:

    python3 tools/gen_new_faces.py
"""
import os, sys, struct
from PIL import Image, ImageEnhance

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import gen_faces_photo as G          # wrap(), portrait(), the hair helpers, avg()

DATA = os.path.join(ROOT, "data")

# The eyes measured in each picture: left eye x, right eye x, and the eye line y.
G.SRC.update({
    "bmac": ("bmac_facewrap.jpg", (209, 347), 222),
    "coach": ("coach_facewrap.jpg", (388, 623), 420),
    "daisy": ("daisy_facewrap.jpg", (211, 345), 229),
    "nick": ("nick_facewrap.jpg", (213, 347), 225),
    "carmen": ("carmen_facewrap.jpg", (205, 355), 223),
    "misty": ("misty_facewrap.jpg", (215, 355), 188),
    "victor": ("victor_facewrap.jpg", (382, 634), 425),
    "yi": ("yi_facewrap.jpg", (201, 353), 245),
})

# name: hair drawn on the head, and the portrait's look (hairstyle, feminine, hair, hair2, shirt, style).
# The clothes follow each backstory.
NEW = {
    "bmac": dict(hair=lambda im: G.buzz(im, (56, 38, 26), 0.8, 13),
                 look=("short", 0, (56, 38, 26), (56, 38, 26), (234, 232, 224), "shirt")),
    "coach": dict(hair=lambda im: G.buzz(im, (150, 148, 146), 0.65, 15),
                  look=("short", 0, (150, 148, 146), (150, 148, 146), (186, 40, 40), "shirt")),
    "daisy": dict(hair=lambda im: G.hair_long(im, (238, 64, 150)),
                  look=("long", 1, (238, 64, 150), (150, 30, 90), (236, 74, 150), "sleeveless")),
    "nick": dict(hair=lambda im: G.hair_back(im, (24, 20, 20), 16, 14),
                 look=("bun", 0, (24, 20, 20), (24, 20, 20), (44, 64, 112), "shirt")),
    "carmen": dict(hair=lambda im: G.hair_long(im, (44, 28, 24)),
                   look=("long", 1, (44, 28, 24), (44, 28, 24), (206, 172, 64), "shirt")),
    "misty": dict(hair=lambda im: G.hair_long(im, (224, 196, 124)),
                  look=("long", 1, (224, 196, 124), (190, 150, 80), (212, 44, 60), "shirt")),
    "victor": dict(hair=lambda im: G.hair_back(im, (170, 168, 162), 18, 16),
                   look=("short", 0, (170, 168, 162), (170, 168, 162), (112, 86, 56), "shirt")),
    "yi": dict(hair=lambda im: G.hair_long(im, (20, 18, 20), part=False, top=20),
               look=("long", 1, (20, 18, 20), (20, 18, 20), (180, 30, 40), "shirt")),
}


def save_fc(name, im):
    im = im.resize((64, 64), Image.LANCZOS)
    q = im.quantize(256, method=Image.MEDIANCUT, dither=Image.NONE)
    pal = q.getpalette()[:768]
    pal += [0] * (768 - len(pal))
    out = bytearray()
    for k in range(256):
        out += struct.pack("<H", (pal[k * 3] >> 3) | ((pal[k * 3 + 1] >> 3) << 5) | ((pal[k * 3 + 2] >> 3) << 10))
    out += q.tobytes()
    open(os.path.join(DATA, "fc_%s.bin" % name), "wb").write(out)
    return len(out)


def save_por(name, im):
    out = bytearray()
    for r, g, b in im.getdata():
        out += struct.pack("<H", (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) | 0x8000)
    open(os.path.join(DATA, "por_%s.bin" % name), "wb").write(out)
    return len(out)


def flat_skin(name, im):
    """These photos have a vignette, so the cut face sat in a brighter or darker rectangle on the flat skin.
    The low-frequency light of the picture (a heavy blur) is scaled to the wrap's own border colour, so the
    photo's edge meets the flat skin without a step. The face's own detail is not touched."""
    import numpy as np
    skin = im.getpixel((4, 64))
    a = np.asarray(im).astype(float)
    low = np.asarray(im.filter(G.ImageFilter.GaussianBlur(20))).astype(float) + 1e-6
    gain = np.clip(np.array(skin, float)[None, None, :] / low, 0.72, 1.30)
    out = np.clip(a * gain, 0, 255).astype("uint8")
    # the face keeps its own light: the flattening is for the skin around it, which is what meets the wrap edge
    keep = Image.new("L", (128, 128), 0)
    G.ImageDraw.Draw(keep).rounded_rectangle((42, 24, 86, 100), 18, fill=255)
    im = Image.composite(im, Image.fromarray(out), keep.filter(G.ImageFilter.GaussianBlur(6)))
    fn, (xl, xr), ey = G.SRC[name]
    W, H = Image.open(os.path.join(ROOT, "refs", "photos", fn)).size
    scale = (xr - xl) / 11.0
    x0, y0 = (xl + xr) / 2 - 32 * scale, ey - 31.5 * scale
    box = ((0 - x0) / scale * 2, (0 - y0) / scale * 2, (W - x0) / scale * 2, (H - y0) / scale * 2)
    pad = 8                                    # crop 8 px in, and feather over 12: the wrap() cut leaves its own
    box = (box[0] + pad, box[1] + pad, box[2] - pad, box[3] - pad)   # narrow edge, and both steps have to go
    mask = Image.new("L", (128, 128), 0)
    G.ImageDraw.Draw(mask).rounded_rectangle(box, 24, fill=255)
    mask = mask.filter(G.ImageFilter.GaussianBlur(12))
    return Image.composite(im, Image.new("RGB", (128, 128), skin), mask)


skins = []
for name, d in NEW.items():
    im, _ = G.wrap(name)                  # the photo, cut to the wrap the head is drawn with
    im = flat_skin(name, im)
    im = d["hair"](im)
    G.F[name] = im
    G.STYLE[name] = d["look"]
    n1 = save_fc(name, im)
    por = G.portrait(name)
    n2 = save_por(name, por)
    r, g, b = G.avg(im)
    skins.append((name, r >> 3, g >> 3, b >> 3))
    print("%-7s fc %5d B  por %5d B  skin RGB15(%d, %d, %d)" % (name, n1, n2, r >> 3, g >> 3, b >> 3))

# ---- the SKIN_ defines, in a marked block at the end of skin_gen.h
hdr = os.path.join(ROOT, "source", "skin_gen.h")
txt = open(hdr).read()
head = txt.split("/* ---- the eight new wrestlers")[0].rstrip() + "\n"
block = ["", "/* ---- the eight new wrestlers (tools/gen_new_faces.py) */"]
block += ["#define SKIN_%s RGB15(%d, %d, %d)" % (n.upper(), r, g, b) for n, r, g, b in skins]
open(hdr, "w").write(head + "\n".join(block) + "\n")

# ---- sheets to look at: the portraits, and the wraps they come from
sheet = Image.new("RGB", (4 * 190 + 12, 2 * 214 + 12), (18, 18, 22))
sd = G.ImageDraw.Draw(sheet)
for i, name in enumerate(NEW):
    x = 6 + (i % 4) * 190; y = 6 + (i // 4) * 214
    raw = open(os.path.join(DATA, "por_%s.bin" % name), "rb").read()
    im = Image.new("RGB", (46, 46))
    for k in range(46 * 46):
        v = raw[k * 2] | (raw[k * 2 + 1] << 8)
        im.putpixel((k % 46, k // 46), ((v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3))
    sheet.paste(im.resize((184, 184), Image.NEAREST), (x, y))
    sd.text((x + 2, y + 186), name.upper(), fill=(235, 235, 235))
sheet.save(os.path.join(ROOT, "..", "docs", "icw_new_faces_preview.png"))

faces = Image.new("RGB", (4 * 132 + 12, 2 * 150 + 12), (18, 18, 22))
fd = G.ImageDraw.Draw(faces)
for i, name in enumerate(NEW):
    x = 6 + (i % 4) * 132; y = 6 + (i // 4) * 150
    faces.paste(G.F[name], (x, y))
    fd.text((x + 2, y + 132), name.upper(), fill=(235, 235, 235))
faces.save(os.path.join(ROOT, "..", "docs", "icw_new_wraps_preview.png"))
print("wrote source/skin_gen.h and the two previews")
