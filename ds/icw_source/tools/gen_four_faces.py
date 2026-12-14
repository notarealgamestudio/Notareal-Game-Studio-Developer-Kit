"""Paint the faces and the menu portraits for the four wrestlers the owner asked for.

No photographs arrived for MANY, TAMMI, CORY and SALLY, so these heads are painted from the owner's
description instead of cut from a photo wrap:

    MANY   the Mexican luchador, world famous, in a gold and red mask
    TAMMI  very rich, blonde, dressed like money
    CORY   the son of a legendary wrestler from thirty years ago
    SALLY  the curvy dancer from the club, red hair, skimpy gear

The format is the one the engine already reads: fc_<name>.bin is 256 RGB15 palette entries (512 B) and
then 64x64 index bytes, drawn by load_face64(); por_<name>.bin is a 46x46 RGB15 card for the picker.

Writes data/fc_<name>.bin, data/por_<name>.bin and the SKIN_ defines in source/skin_gen.h. Run from
ds/icw_source:

    python3 tools/gen_four_faces.py
"""
import os, struct
from PIL import Image, ImageDraw

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
DATA = os.path.join(ROOT, "data")
S = 4                                  # paint at 4x and shrink, so the 64x64 head has a soft edge

# name: skin, hair, hair2, shirt, and a paint function drawn in the 64x64 space (scaled by S)
C = {
    "many":  ((168, 116, 82), (24, 20, 22), (24, 20, 22), (208, 168, 48)),
    "tammi": ((236, 200, 170), (236, 202, 120), (196, 154, 76), (244, 240, 232)),
    "cory":  ((214, 162, 122), (92, 60, 36), (70, 44, 26), (226, 190, 58)),
    "sally": ((238, 196, 168), (156, 46, 34), (122, 32, 26), (232, 64, 132)),
}


def base(skin):
    im = Image.new("RGB", (64 * S, 64 * S), skin)
    return im, ImageDraw.Draw(im)


def eyes(d, lx, y, w=8):
    """Two eyes with a dark pupil, a white catch light and a brow over each."""
    for x in (lx, 64 - lx - w):
        d.ellipse((x * S, (y - 3) * S, (x + w) * S, (y + 3) * S), fill=(250, 248, 244))
        d.ellipse(((x + 2) * S, (y - 2) * S, (x + 6) * S, (y + 2) * S), fill=(38, 30, 28))
        d.rectangle(((x + 3) * S, (y - 2) * S, (x + 4) * S, (y - 1) * S), fill=(255, 255, 255))
        d.rectangle((x * S, (y - 7) * S, (x + w) * S, (y - 5) * S), fill=(52, 38, 30))


def mouth(d, y, w, col=(150, 70, 70)):
    d.ellipse(((32 - w) * S, (y - 2) * S, (32 + w) * S, (y + 3) * S), fill=col)
    d.rectangle(((32 - w) * S, (y - 2) * S, (32 + w) * S, (y - 1) * S), fill=(96, 44, 44))


def nose(d, y):
    d.polygon(((30 * S, y * S), (34 * S, y * S), (33 * S, (y + 5) * S), (31 * S, (y + 5) * S)), fill=(196, 138, 104))


def paint_many():
    """The mask: gold cloth over the whole head, red eye holes, a red mouth opening and a luchador crest."""
    im, d = base((20, 18, 20))
    d.ellipse((2 * S, 1 * S, 62 * S, 63 * S), fill=(212, 172, 52))
    d.ellipse((5 * S, 4 * S, 59 * S, 60 * S), fill=(226, 188, 64))
    for x in range(0, 64, 6):                                     # cloth seams
        d.line((x * S, 2 * S, (x + 4) * S, 62 * S), fill=(188, 148, 40), width=2)
    d.ellipse((13 * S, 20 * S, 27 * S, 32 * S), fill=(30, 22, 24))     # eye holes
    d.ellipse((37 * S, 20 * S, 51 * S, 32 * S), fill=(30, 22, 24))
    d.ellipse((16 * S, 23 * S, 23 * S, 28 * S), fill=(248, 244, 238))
    d.ellipse((40 * S, 23 * S, 47 * S, 28 * S), fill=(248, 244, 238))
    d.ellipse((17 * S, 24 * S, 21 * S, 28 * S), fill=(36, 28, 26))
    d.ellipse((41 * S, 24 * S, 45 * S, 28 * S), fill=(36, 28, 26))
    d.ellipse((23 * S, 44 * S, 41 * S, 54 * S), fill=(170, 26, 40))    # the mouth opening
    d.rectangle((25 * S, 45 * S, 39 * S, 48 * S), fill=(246, 244, 238))
    d.polygon(((32 * S, 2 * S), (25 * S, 16 * S), (32 * S, 12 * S), (39 * S, 16 * S)), fill=(190, 30, 44))   # crest
    return im


def paint_tammi():
    im, d = base(C["tammi"][0])
    d.ellipse((4 * S, 0 * S, 60 * S, 52 * S), fill=(236, 202, 120))      # blonde hair all round
    d.ellipse((10 * S, 8 * S, 54 * S, 60 * S), fill=C["tammi"][0])       # the face
    d.ellipse((2 * S, 18 * S, 14 * S, 58 * S), fill=(214, 178, 100))     # hair past the ears
    d.ellipse((50 * S, 18 * S, 62 * S, 58 * S), fill=(214, 178, 100))
    eyes(d, 15, 28, 9)
    nose(d, 33)
    mouth(d, 44, 7, (198, 96, 104))
    d.ellipse((12 * S, 40 * S, 18 * S, 44 * S), fill=(240, 150, 150))    # lipstick
    d.ellipse((46 * S, 40 * S, 52 * S, 44 * S), fill=(240, 150, 150))
    d.ellipse((11 * S, 36 * S, 15 * S, 41 * S), fill=(252, 244, 250))    # pearls
    d.ellipse((49 * S, 36 * S, 53 * S, 41 * S), fill=(252, 244, 250))
    return im


def paint_cory():
    im, d = base(C["cory"][0])
    d.ellipse((6 * S, 0 * S, 58 * S, 30 * S), fill=(92, 60, 36))         # the mullet, short on top
    d.ellipse((2 * S, 14 * S, 12 * S, 62 * S), fill=(70, 44, 26))        # long at the back
    d.ellipse((52 * S, 14 * S, 62 * S, 62 * S), fill=(70, 44, 26))
    d.ellipse((13 * S, 12 * S, 51 * S, 60 * S), fill=C["cory"][0])
    d.rectangle((14 * S, 40 * S, 50 * S, 52 * S), fill=(126, 88, 60))    # stubble
    eyes(d, 16, 27, 8)
    nose(d, 33)
    mouth(d, 47, 6, (140, 74, 66))
    return im


def paint_sally():
    im, d = base(C["sally"][0])
    for cx, cy, r in ((8, 14, 12), (56, 14, 12), (14, 34, 11), (50, 34, 11), (6, 40, 10), (58, 40, 10), (32, 4, 10)):
        d.ellipse(((cx - r) * S, (cy - r) * S, (cx + r) * S, (cy + r) * S), fill=(156, 46, 34))   # curls
    d.ellipse((12 * S, 10 * S, 52 * S, 58 * S), fill=C["sally"][0])
    eyes(d, 16, 27, 8)
    nose(d, 33)
    mouth(d, 44, 8, (204, 60, 90))
    d.ellipse((11 * S, 38 * S, 17 * S, 43 * S), fill=(226, 90, 120))
    d.ellipse((47 * S, 38 * S, 53 * S, 43 * S), fill=(226, 90, 120))
    return im


PAINT = {"many": paint_many, "tammi": paint_tammi, "cory": paint_cory, "sally": paint_sally}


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


def save_por(name, im, shirt):
    """The picker card: dark backdrop, shoulders, neck and the head, the same shape as portrait()."""
    card = Image.new("RGB", (46 * S, 46 * S), (18, 16, 22))
    d = ImageDraw.Draw(card)
    d.ellipse((2 * S, 32 * S, 44 * S, 60 * S), fill=shirt)              # shoulders
    d.rectangle((19 * S, 28 * S, 27 * S, 36 * S), fill=(C[name][0]))    # neck
    head = im.resize((26 * S, 26 * S), Image.LANCZOS)
    card.paste(head, (10 * S, 8 * S), None)
    card = card.resize((46, 46), Image.LANCZOS)
    d = ImageDraw.Draw(card)
    d.rectangle((0, 0, 45, 1), fill=(70, 62, 40)); d.rectangle((0, 44, 45, 45), fill=(70, 62, 40))
    d.rectangle((0, 0, 1, 45), fill=(70, 62, 40)); d.rectangle((44, 0, 45, 45), fill=(70, 62, 40))
    out = bytearray()
    for r, g, b in card.getdata():
        out += struct.pack("<H", (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10) | 0x8000)
    open(os.path.join(DATA, "por_%s.bin" % name), "wb").write(out)
    return len(out)


skins = []
for name in ("many", "tammi", "cory", "sally"):
    im = PAINT[name]()
    skin = C[name][0]
    n1 = save_fc(name, im)
    n2 = save_por(name, im, C[name][3])
    skins.append((name, skin[0] >> 3, skin[1] >> 3, skin[2] >> 3))
    print("%-6s fc %6d B  por %5d B" % (name, n1, n2))

hdr = os.path.join(ROOT, "source", "skin_gen.h")
txt = open(hdr).read()
head = txt.split("/* ---- the four asked-for wrestlers")[0].rstrip() + "\n"
block = ["", "/* ---- the four asked-for wrestlers (tools/gen_four_faces.py) */"]
block += ["#define SKIN_%s RGB15(%d, %d, %d)" % (n.upper(), r, g, b) for n, r, g, b in skins]
open(hdr, "w").write(head + "\n".join(block) + "\n")

sheet = Image.new("RGB", (4 * 200 + 12, 212), (18, 18, 22))
sd = ImageDraw.Draw(sheet)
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
