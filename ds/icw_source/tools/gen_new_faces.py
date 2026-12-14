"""Build the faces and the menu portraits for the eight new wrestlers.

The fifteen original wrestlers got their faces from photos in refs/photos (tools/gen_faces_photo.py).
Those photos are not in this repository, so this tool makes the eight new faces from the face
wraps that are already built in data/ (fc_*.bin): two of them are blended, the skin is tinted, and
the hair is drawn in the wrestler's own colour. The portrait is then drawn by the same
portrait() as the other fifteen, so every tile on the picker is the same style.

Writes data/fc_<name>.bin (128x128 wrap), data/por_<name>.bin (46x46 menu picture) and the
SKIN_ defines for source/skin_gen.h. Run from ds/icw_source:

    python3 tools/gen_new_faces.py

If the owner later supplies photos (bmac_facewrap.jpg and so on), put them in refs/photos and add
them to SRC in gen_faces_photo.py; then the photo wins and this tool is not needed for that name.
"""
import os, sys, struct
from PIL import Image, ImageDraw, ImageEnhance, ImageOps

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
sys.path.insert(0, HERE)
import gen_faces_photo as G          # portrait(), tint(), hair helpers, avg()

DATA = os.path.join(ROOT, "data")


def load_fc(name):
    """A built face wrap back into a picture: 512 bytes of RGB555 palette, then 128x128 indices."""
    raw = open(os.path.join(DATA, "fc_%s.bin" % name), "rb").read()
    assert len(raw) == 512 + 128 * 128, "fc_%s.bin is %d bytes" % (name, len(raw))
    pal = []
    for i in range(256):
        v = raw[i * 2] | (raw[i * 2 + 1] << 8)
        pal += [(v & 31) << 3, ((v >> 5) & 31) << 3, ((v >> 10) & 31) << 3]
    im = Image.frombytes("P", (128, 128), raw[512:])
    im.putpalette(pal)
    return im.convert("RGB")


def save_fc(name, im):
    # 64x64: the painted-face size the engine already draws (load_face64). A 128x128 photo wrap costs 16.9 KB
    # against 4.6 KB here, and the eight of them did not fit in the EWRAM the ROM is loaded into.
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


def mix(im, other, t, f=(1.0, 1.0, 1.0), sat=1.0):
    """Two of the built faces blended, then the skin tinted: a face that is not one of the fifteen."""
    im = Image.blend(im, other, t)
    return ImageEnhance.Color(G.tint(im, f, sat)).enhance(1.04)

# name: parts of the face (a, b, how much b), skin tint, hair on the head, and the portrait's look
# (hairstyle, feminine, hair, hair2, shirt, shirt style). The clothes follow each backstory.
NEW = {
    "bmac": dict(a="steve", b="cliff", t=0.5, f=(1.02, 1.0, 0.96),
                 hair=lambda im: G.buzz(im, (56, 38, 26), 0.8, 13),
                 look=("short", 0, (56, 38, 26), (56, 38, 26), (234, 232, 224), "shirt")),
    "coach": dict(a="ref", b="joe", t=0.45, f=(1.07, 0.97, 0.95),
                  hair=lambda im: G.buzz(im, (140, 138, 136), 0.7, 15),
                  look=("short", 0, (140, 138, 136), (140, 138, 136), (186, 40, 40), "shirt")),
    "daisy": dict(a="michelle", b="rebecca", t=0.45, f=(1.03, 1.0, 1.02),
                  hair=lambda im: G.hair_long(im, (238, 64, 150)),
                  look=("long", 1, (238, 64, 150), (150, 30, 90), (236, 74, 150), "sleeveless")),
    "nick": dict(a="austin", b="dex", t=0.5, f=(1.0, 0.99, 0.98),
                 hair=lambda im: G.hair_back(im, (24, 20, 20), 16, 14),
                 look=("bun", 0, (24, 20, 20), (24, 20, 20), (44, 64, 112), "shirt")),
    "carmen": dict(a="rebecca", b="michelle", t=0.55, f=(1.02, 1.0, 0.98),
                   hair=lambda im: G.hair_long(im, (44, 28, 24)),
                   look=("long", 1, (44, 28, 24), (44, 28, 24), (206, 172, 64), "shirt")),
    "misty": dict(a="heather", b="rebecca", t=0.35, f=(1.03, 1.0, 0.99),
                  hair=lambda im: G.hair_long(im, (224, 196, 124)),
                  look=("long", 1, (224, 196, 124), (190, 150, 80), (212, 44, 60), "shirt")),
    "victor": dict(a="cliff", b="ref", t=0.5, f=(1.0, 0.99, 0.97),
                   hair=lambda im: G.hair_back(im, (170, 168, 162), 18, 16),
                   look=("short", 0, (170, 168, 162), (170, 168, 162), (112, 86, 56), "shirt")),
    "yi": dict(a="squid", b="dex", t=0.35, f=(1.0, 0.99, 0.98),
               hair=lambda im: G.hair_long(im, (20, 18, 20), part=False, top=20),
               look=("long", 1, (20, 18, 20), (20, 18, 20), (180, 30, 40), "shirt")),
}

SRC = {n: load_fc(n) for n in ("steve", "cliff", "ref", "joe", "michelle", "rebecca", "austin", "dex", "heather", "squid")}

skins = []
for name, d in NEW.items():
    im = mix(SRC[d["a"]], SRC[d["b"]], d["t"], d["f"])
    im = d["hair"](im)
    G.F[name] = im
    G.STYLE[name] = d["look"]
    n1 = save_fc(name, im)
    por = G.portrait(name)
    n2 = save_por(name, por)
    r, g, b = G.avg(im)
    skins.append((name, r >> 3, g >> 3, b >> 3))
    print("%-7s fc %6d B  por %5d B  skin RGB15(%d, %d, %d)" % (name, n1, n2, r >> 3, g >> 3, b >> 3))

# ---- the SKIN_ defines, in a marked block at the end of skin_gen.h
hdr = os.path.join(ROOT, "source", "skin_gen.h")
txt = open(hdr).read()
head = txt.split("/* ---- the eight new wrestlers")[0].rstrip() + "\n"
block = ["", "/* ---- the eight new wrestlers (tools/gen_new_faces.py) */"]
block += ["#define SKIN_%s RGB15(%d, %d, %d)" % (n.upper(), r, g, b) for n, r, g, b in skins]
open(hdr, "w").write(head + "\n".join(block) + "\n")

# ---- sheets to look at: the portraits, and the wraps they come from
sheet = Image.new("RGB", (4 * 190 + 12, 2 * 214 + 12), (18, 18, 22))
sd = ImageDraw.Draw(sheet)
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
fd = ImageDraw.Draw(faces)
for i, name in enumerate(NEW):
    x = 6 + (i % 4) * 132; y = 6 + (i // 4) * 150
    faces.paste(G.F[name], (x, y))
    fd.text((x + 2, y + 132), name.upper(), fill=(235, 235, 235))
faces.save(os.path.join(ROOT, "..", "docs", "icw_new_wraps_preview.png"))
print("wrote source/skin_gen.h and the two previews")
