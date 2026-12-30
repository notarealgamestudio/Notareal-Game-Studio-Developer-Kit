#!/usr/bin/env python3
"""Make a STAND-IN build_assets_local/ so the PlayStation build and its start-up screens can be checked without the
owner's disc.  The blobs use the real formats (see tools/export_assets.py) and the real texture sizes, but they hold
throw-away shapes and stripes: this is a smoke build, never the game's art.

    python3 tools/stub_assets.py          # writes build_assets_local/
    rm -rf build build_assets_local && python3 tools/stub_assets.py   # back to a real disc export

The real assets come from tools/export_assets.py <extracted disc dir> and are never committed.
"""
import os
import struct

HERE = os.path.dirname(os.path.abspath(__file__))
OUT = os.path.join(HERE, "..", "build_assets_local")


def prim(quad, tex, idx, uv, tsb, clut, rgb=(128, 128, 128)):
    i = (idx + [idx[-1]] * 4)[:4]
    u = (uv + [0] * 8)[:8]
    return struct.pack("<BB4H8BHH3B3x", int(quad), int(tex), *i, *u, tsb, clut, *rgb)


def pack_objs(objs):
    """model.bin: u32 count; per object u16 nv, u16 np, s16 cx, cy, cz, r, verts s16[4]*nv, prims 28 B*np"""
    b = struct.pack("<I", len(objs))
    for nv, prims in objs:
        verts = [(v % 8 * 120 - 420, -(v // 8 * 120 - 420), 0, 0) for v in range(nv)]
        xs = [a[0] for a in verts]
        ys = [a[1] for a in verts]
        zs = [a[2] for a in verts]
        c = ((min(xs) + max(xs)) // 2, (min(ys) + max(ys)) // 2, (min(zs) + max(zs)) // 2)
        r = int(max(((a[0] - c[0]) ** 2 + (a[1] - c[1]) ** 2 + (a[2] - c[2]) ** 2) ** 0.5 for a in verts)) + 1
        b += struct.pack("<HH4h", nv, len(prims), *c, r)
        for a in verts:
            b += struct.pack("<4h", *a)
        for p in prims:
            b += p
    return b


def quad(nv=4, uv=(0, 0, 32, 0, 0, 32, 32, 32)):
    idx = [0, 1, 2, 3] if nv > 3 else [0, 1, 2, 2]
    return prim(1, 1, idx, list(uv), 0, 0)


def model(nv=4, np=1):
    return (nv, [quad(nv) for _ in range(np)])


def anim(nclips=3, nframes=2, nv=90):
    """anim_k.bin: u16 nclips; per clip u16 nframes, u16 nv, then frames of s16 dx, dy, dz * nv"""
    b = struct.pack("<H", nclips)
    for _ in range(nclips):
        b += struct.pack("<HH", nframes, nv)
        for f in range(nframes):
            for v in range(nv):
                b += struct.pack("<3h", f * 2, v % 3, 0)
    return b


def texture(w, h, block=16):
    """a 4-bit (TH4) page of vertical stripes, so the smoke build has something visible to draw"""
    rows = []
    for y in range(h):
        row = bytearray()
        for x in range(0, w, 2):
            hi = ((x // block) + (y // block)) & 15
            lo = ((x + 1) // block + (y // block)) & 15
            row.append((hi << 4) | lo)
        rows.append(bytes(row))
    return b"".join(rows)


def palette(n=704 * 32):
    """PALET01.BIN: the CLUT area of VRAM, 704x32 halfwords; a grey ramp plus a few colours"""
    out = bytearray()
    for i in range(n):
        g = (i * 5) & 31
        c = (g << 10) | (g << 5) | g
        if i % 16 == 9:
            c = 0x03E0            # green in the ninth slot so the domino pips read
        out += struct.pack("<H", c)
    return bytes(out)


def main():
    os.makedirs(OUT, exist_ok=True)
    write = lambda name, data: open(os.path.join(OUT, name + ".bin"), "wb").write(data)

    write("floor", pack_objs([model(4, 2) for _ in range(40)]))
    write("props", pack_objs([model(4, 2) for _ in range(40)]))
    write("chars", pack_objs([model(nv, 2) for nv in (90, 120, 98, 88, 120)]))   # the disc's five counts
    for k in range(1, 6):
        write("anim_%d" % k, anim())
    # AIDOM (the chrome domino made by AI): his mesh, his own 256x224 4bpp sheet and his clips (tools/make_aidom.py)
    write("aidom", pack_objs([model(92, 2)]))
    write("anim_6", anim(6, 4, 92))
    write("aidom_tex", texture(256, 224, 16))
    # heights.bin: s16 X0, Z0, cell, NX, NZ, then the grid (flat floor, so the runner stays up)
    write("heights", struct.pack("<4h", -2400, -3900, 50, 113) + struct.pack("<h", 144) + b"\0" * (113 * 144 * 2))
    write("s1_0", texture(512, 256))          # STAGE01/B0100.TH4, 512x256 4bpp = 65536 B
    write("s1_1", texture(512, 256))
    write("s1_2", texture(512, 256))
    write("s1_y256", texture(512, 224))       # B0109.TH4 is 224 rows
    write("pal", palette())                   # PALET01.BIN, 704x32 halfwords
    write("char_tex", texture(512, 224))      # STAGE13/B1305.TH4
    # tiles.bin: the 5 gradient palettes of the original tile sprites (recover, reset, accel, decel, hint)
    tb = bytearray()
    for k in range(5):
        for i in range(16):
            g = (i * 2 + k * 3) & 31
            tb += struct.pack("<H", (g << 10) | (g << 5) | (i * 2))
    write("tiles", bytes(tb))
    write("font", b"\0" * 32768)               # B1: 256x256 4bpp screen font atlas (tools/make_font.py)
    # stage 8 (the hidden BATTLEFIELD): floor, props, four texture pages, the y256 page and the palette
    write("floor8", pack_objs([model(4, 2) for _ in range(40)]))
    write("props8", pack_objs([model(4, 2) for _ in range(19)]))
    for k in range(4):
        write("s8_%d" % k, texture(512, 256))
    write("s8_y256", texture(512, 224))
    write("pal8", palette())
    print("stub assets in", os.path.abspath(OUT), sorted(os.listdir(OUT)))


if __name__ == "__main__":
    main()
