"""Build the faces and the menu portraits for MANY, TAMMI, CORY and SALLY.

The owner uploaded the four face wraps to the repository root (Many Masks.png, Tammi.png, Cory.jpg,
Sally.jpg). They are copied into refs/photos as <name>_facewrap.jpg and cut with the same rule as the
first fifteen: the eyes are measured in the picture, the wrap is cut so the face centre sits at u 32/64
and the eyes at v 31.5/64, the vignette is flattened to the wrap's own skin tone, then the person's hair
is drawn in their own colour. The portrait is drawn by the same portrait() as every other wrestler.

Heads are 64x64 (4,608 B) like the other eight new wrestlers: the engine's EWRAM has no room for
photo-sized 128x128 maps. Writes data/fc_<name>.bin, data/por_<name>.bin and the SKIN_ defines. Run from
ds/icw_source:

    python3 tools/gen_four_faces.py
"""
import os, sys, struct
from PIL import Image

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
os.chdir(ROOT)
import gen_faces_photo as G          # wrap(), portrait(), the hair helpers, avg()

DATA = os.path.join(ROOT, "data")

# The eyes measured in each picture: left eye x, right eye x, and the eye line y.
G.SRC.update({
    "many":  ("many_facewrap.jpg", (180, 330), 185),
    "tammi": ("tammi_facewrap.jpg", (199, 313), 215),   # the pupil centres, measured off the blue in the photo
    "cory":  ("cory_facewrap.jpg", (196, 347), 264),
    "sally": ("sally_facewrap.jpg", (525, 1128), 560),
})

# name: the hair drawn on the head, and the portrait's look (hairstyle, feminine, hair, hair2, shirt, style).
NEW = {
    "many":  dict(hair=lambda im: im,                                                     # the mask is the hair
                  look=("short", 0, (198, 192, 184), (198, 192, 184), (214, 176, 52), "sleeveless")),
    "tammi": dict(hair=lambda im: G.hair_long(im, (232, 200, 120)),
                  look=("long", 1, (232, 196, 118), (196, 150, 70), (240, 236, 228), "shirt")),
    "cory":  dict(hair=lambda im: G.buzz(im, (92, 60, 36), 0.5, 14),
                  look=("mullet", 0, (92, 60, 36), (70, 44, 26), (230, 196, 60), "shirt")),
    "sally": dict(hair=lambda im: G.hair_long(im, (150, 44, 32)),
                  look=("curly", 1, (150, 44, 32), (120, 30, 26), (232, 64, 132), "sleeveless")),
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
    for r, g, b in im.convert("RGB").getdata():
        out += struct.pack("<H", (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) | 0x8000)
    open(os.path.join(DATA, "por_%s.bin" % name), "wb").write(out)
    return len(out)


def flat_skin(name, im):
    """Cory's and Sally's wraps carry a heavy vignette, so the cut face would sit in a darker rectangle on
    the flat skin. The low-frequency light of the picture (a heavy blur) is scaled to the wrap's own border
    colour, and the face itself keeps its own light."""
    import numpy as np
    skin = im.getpixel((4, 64))
    a = np.asarray(im).astype(float)
    low = np.asarray(im.filter(G.ImageFilter.GaussianBlur(20))).astype(float) + 1e-6
    gain = np.clip(np.array(skin, float)[None, None, :] / low, 0.72, 1.30)
    out = np.clip(a * gain, 0, 255).astype("uint8")
    keep = Image.new("L", (128, 128), 0)
    G.ImageDraw.Draw(keep).rounded_rectangle((42, 24, 86, 100), 18, fill=255)
    im = Image.composite(im, Image.fromarray(out), keep.filter(G.ImageFilter.GaussianBlur(6)))
    fn, (xl, xr), ey = G.SRC[name]
    W, H = Image.open(os.path.join(ROOT, "refs", "photos", fn)).size
    scale = (xr - xl) / 11.0
    x0, y0 = (xl + xr) / 2 - 32 * scale, ey - 31.5 * scale
    box = ((0 - x0) / scale * 2, (0 - y0) / scale * 2, (W - x0) / scale * 2, (H - y0) / scale * 2)
    pad = 8
    box = (box[0] + pad, box[1] + pad, box[2] - pad, box[3] - pad)
    mask = Image.new("L", (128, 128), 0)
    G.ImageDraw.Draw(mask).rounded_rectangle(box, 24, fill=255)
    mask = mask.filter(G.ImageFilter.GaussianBlur(12))
    return Image.composite(im, Image.new("RGB", (128, 128), skin), mask)


skins = []
for name, d in NEW.items():
    im, _ = G.wrap(name)
    im = flat_skin(name, im)
    im = d["hair"](im)
    G.F[name] = im
    G.STYLE[name] = d["look"]
    n1 = save_fc(name, im)
    n2 = save_por(name, G.portrait(name))
    r, g, b = G.avg(im)
    skins.append((name, r >> 3, g >> 3, b >> 3))
    print("%-6s fc %5d B  por %5d B  skin RGB15(%d, %d, %d)" % (name, n1, n2, r >> 3, g >> 3, b >> 3))

hdr = os.path.join(ROOT, "source", "skin_gen.h")
txt = open(hdr).read()
head = txt.split("/* ---- the four asked-for wrestlers")[0].rstrip() + "\n"
block = ["", "/* ---- the four asked-for wrestlers (tools/gen_four_faces.py) */"]
block += ["#define SKIN_%s RGB15(%d, %d, %d)" % (n.upper(), r, g, b) for n, r, g, b in skins]
open(hdr, "w").write(head + "\n".join(block) + "\n")

sheet = Image.new("RGB", (4 * 200 + 12, 212), (18, 18, 22))
sd = G.ImageDraw.Draw(sheet)
for i, (name, *_r) in enumerate(skins):
    raw = open(os.path.join(DATA, "por_%s.bin" % name), "rb").read()
    im = Image.new("RGB", (46, 46))
    for k in range(46 * 46):
        v = raw[k * 2] | (raw[k * 2 + 1] << 8)
        im.putpixel((k % 46, k // 46), ((v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3))
    x = 6 + i * 200
    sheet.paste(im.resize((180, 180), Image.NEAREST), (x, 6))
    sd.text((x + 2, 190), name.upper(), fill=(235, 235, 235))
sheet.save(os.path.join(ROOT, "..", "docs", "icw_four_faces_preview.png"))
print("wrote source/skin_gen.h and ../docs/icw_four_faces_preview.png")
