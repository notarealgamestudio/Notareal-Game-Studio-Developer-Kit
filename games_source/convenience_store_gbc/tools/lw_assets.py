"""Lakewood Daydream asset builder.

Writes:
  src/lw/gen_gfx.c / gen_gfx.h    city tiles, metatile tables, sprite tiles, font+UI tiles, palettes
  src/lw/gen_maps.c / gen_maps.h  maps, doors, named spots
  src/lw/gen_splash.c / .h        colour HDL poster (tiles, map, attrs, palettes)
  build/lw_*.png                  previews
Usage: python3 tools/lw_assets.py [root]
"""
import os
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import lw_art as A          # noqa: E402
import lw_map as LM         # noqa: E402

MAX_CITY_TILES = 384


def tile_bytes(digits):
    out = bytearray()
    for row in digits:
        lo = hi = 0
        for ch in row:
            v = int(ch)
            lo = (lo << 1) | (v & 1)
            hi = (hi << 1) | (v >> 1)
        out += bytes((lo, hi))
    return bytes(out)


def c_bytes(name, data, per=16, kind="uint8_t"):
    s = f"const {kind} {name}[{len(data)}] = {{\n"
    for i in range(0, len(data), per):
        s += "    " + ", ".join(f"0x{b:02X}" for b in data[i:i + per]) + ",\n"
    return s + "};\n"


def c_words(name, data, per=8):
    s = f"const uint16_t {name}[{len(data)}] = {{\n"
    for i in range(0, len(data), per):
        s += "    " + ", ".join(f"0x{b:04X}" for b in data[i:i + per]) + ",\n"
    return s + "};\n"


def rgb15(c):
    r, g, b = c
    return r | (g << 5) | (b << 10)


def to8(c):
    return tuple(v * 255 // 31 for v in c)


# ------------------------------------------------------------------------------------------------- city tiles
class TileBank:
    def __init__(self):
        self.tiles = []      # digit rows
        self.index = {}      # key -> (idx, flags)

    def add(self, digits):
        variants = [
            (tuple(digits), 0),
            (tuple(r[::-1] for r in digits), 0x20),
            (tuple(digits[::-1]), 0x40),
            (tuple(r[::-1] for r in digits[::-1]), 0x60),
        ]
        for key, flip in variants:
            if key in self.index:
                return self.index[key], flip
        idx = len(self.tiles)
        self.tiles.append(list(digits))
        self.index[tuple(digits)] = idx
        return idx, 0


def quadrant(rows, qx, qy):
    q = [rows[qy * 8 + r][qx * 8:qx * 8 + 8] for r in range(8)]
    pals = set()
    for r in q:
        for ch in r:
            pals.add(A.CHAR[ch][0])
    if len(pals) != 1:
        raise SystemExit(f"quadrant mixes palettes {pals}: {q}")
    pal = pals.pop()
    digits = ["".join(str(A.CHAR[ch][1]) for ch in r) for r in q]
    return pal, digits


def slot(idx):
    """city tile number -> (vram bank, tile index)"""
    if idx < 256:
        return 0, idx
    return 1, 128 + (idx - 256)


def build_city():
    bank = TileBank()
    mt_tiles, mt_attrs, mt_flags = [], [], []
    for name, rows, flags in A.META:
        for qy in (0, 1):
            for qx in (0, 1):
                pal, digits = quadrant(rows, qx, qy)
                idx, flip = bank.add(digits)
                vb, ti = slot(idx)
                mt_tiles.append(ti)
                mt_attrs.append(pal | (vb << 3) | flip)
        mt_flags.append(flags)
    if len(bank.tiles) > MAX_CITY_TILES:
        raise SystemExit(f"{len(bank.tiles)} city tiles, limit {MAX_CITY_TILES}")
    return bank, mt_tiles, mt_attrs, mt_flags


# ------------------------------------------------------------------------------------------------- font + UI
def build_ui(root):
    glyphs = A.font_from_chrome(root)
    glyphs.update(A.EXTRA_GLYPHS)
    tiles = []
    for ch in A.FONT_ORDER:
        if ch == " ":
            tiles.append(["0" * 8] * 8)
        else:
            tiles.append(["".join("3" if b == "1" else "0" for b in row) for row in glyphs[ch]])
    ui = {}

    def add(name, rows):
        ui[name] = len(tiles)
        tiles.append(rows)

    add("tl", ["00000000", "01111111", "01222222", "01200000", "01200000", "01200000", "01200000", "01200000"])
    add("t", ["00000000", "11111111", "22222222", "00000000", "00000000", "00000000", "00000000", "00000000"])
    add("tr", [r[::-1] for r in tiles[ui["tl"]]])
    add("l", ["01200000"] * 8)
    add("r", ["00000210"] * 8)
    add("bl", tiles[ui["tl"]][::-1])
    add("b", tiles[ui["t"]][::-1])
    add("br", [r[::-1] for r in tiles[ui["tl"]][::-1]])
    for n in range(9):
        fill = "".join("2" if i < n else "1" for i in range(8))
        add(f"bar{n}", ["00000000", "33333333", fill, fill, fill, fill, "33333333", "00000000"])
    add("solid1", ["11111111"] * 8)
    add("solid2", ["22222222"] * 8)
    add("hl", ["00000000"] * 3 + ["22222222", "22222222"] + ["00000000"] * 3)
    data = b"".join(tile_bytes(t) for t in tiles)
    if len(tiles) > 128:
        raise SystemExit("UI tiles over 128")
    return data, ui, len(tiles)


# ------------------------------------------------------------------------------------------------- sprites
def build_sprites():
    tiles = []
    names = {}

    def add16(name, rows):
        names[name] = len(tiles)
        for t in A.spr_encode16(rows):
            tiles.append(t)

    for name, rows in A.SPRITES:
        add16(name, rows)
    # car facing right: 32x16 -> two 16x16 halves (left = rear, right = front)
    car = A.CAR_RIGHT
    add16("car_r0", [r[0:16] for r in car])
    add16("car_r1", [r[16:32] for r in car])
    up = A.CAR_UP
    add16("car_u0", up[0:16])
    add16("car_u1", up[16:32])
    for name, rows in A.FX.items():
        names[name] = len(tiles)
        legend = ".osc"
        tiles.append(["".join(str(legend.index(c)) for c in r) for r in rows[0:8]])
        tiles.append(["".join(str(legend.index(c)) for c in r) for r in rows[8:16]])
    if len(tiles) > 128:
        raise SystemExit("sprite tiles over 128")
    return b"".join(tile_bytes(t) for t in tiles), names, len(tiles)


# ------------------------------------------------------------------------------------------------- full-screen pictures
def quantize(ids, colors, max_pals=8, preview=None):
    """160x144 grid of colour ids -> deduped tiles, map, attrs and up to max_pals CGB palettes."""
    from PIL import Image
    tiles_c = []
    for ty in range(18):
        for tx in range(20):
            tiles_c.append([ids[ty * 8 + y][tx * 8 + x] for y in range(8) for x in range(8)])

    def dist(a, b):
        return sum((x - y) ** 2 for x, y in zip(colors[a], colors[b]))

    sets = [set(t) for t in tiles_c]
    # pack the colourings that cover the most tiles first; rare tiles get approximated if palettes run out
    freq = {}
    for st in sets:
        freq[frozenset(st)] = freq.get(frozenset(st), 0) + 1
    order = sorted(range(len(sets)), key=lambda i: (-(freq[frozenset(sets[i])] * (1 + len(sets[i]))), -len(sets[i])))
    pals, assign = [], [None] * len(sets)
    for i in order:
        s = sets[i]
        if len(s) > 4:
            common = sorted(s, key=lambda c: -tiles_c[i].count(c))[:4]
            s = set(common)
        best = next((pi for pi, p in enumerate(pals) if s <= p), None)
        if best is None:
            fits = [(len(p | s), -len(p & s), pi) for pi, p in enumerate(pals) if len(p | s) <= 4 and p & s]
            if fits and (len(pals) >= max_pals or min(fits)[0] - len(pals[min(fits)[2]]) <= 1):
                best = min(fits)[2]
                pals[best] |= s
        if best is None and len(pals) < max_pals:
            pals.append(set(s))
            best = len(pals) - 1
        if best is None:
            best = max(range(len(pals)), key=lambda pi: sum(1 for v in tiles_c[i] if v in pals[pi]))
        assign[i] = best
    pal_lists = [sorted(p) for p in pals]
    for p in pal_lists:
        while len(p) < 4:
            p.append(p[-1])
    bank = TileBank()
    tmap, tattr = [], []
    out_px = [[(0, 0, 0)] * 160 for _ in range(144)]
    for i, px in enumerate(tiles_c):
        p = pal_lists[assign[i]]
        idxs = [p.index(v) if v in p else min(range(4), key=lambda k: dist(v, p[k])) for v in px]
        digits = ["".join(str(idxs[y * 8 + x]) for x in range(8)) for y in range(8)]
        ti, flip = bank.add(digits)
        tmap.append(ti)
        tattr.append(assign[i] | flip)
        ty, tx = divmod(i, 20)
        for y in range(8):
            for x in range(8):
                out_px[ty * 8 + y][tx * 8 + x] = to8(colors[p[idxs[y * 8 + x]]])
    if len(bank.tiles) > 255:
        raise SystemExit("picture has too many tiles")
    pal_words = []
    for p in pal_lists:
        pal_words += [rgb15(colors[c]) for c in p[:4]]
    while len(pal_words) < 32:
        pal_words.append(0)
    if preview:
        prev = Image.new("RGB", (160, 144))
        prev.putdata([c for row in out_px for c in row])
        prev.resize((480, 432), Image.NEAREST).save(preview)
    return bank, tmap, tattr, pal_words


def build_splash(root):
    import runpy
    from PIL import Image
    tmp = Path(root) / "build"
    tmp.mkdir(exist_ok=True)
    saved = sys.argv
    sys.argv = ["x", str(tmp / "hdl_ids.png"), str(tmp / "hdl_dmg_preview.png"), "ids"]
    runpy.run_path(str(Path(root) / "tools" / "hdl_splash_art.py"), run_name="__main__")
    sys.argv = saved
    im = Image.open(tmp / "hdl_ids.png")
    flat = list(im.tobytes())
    ids = [flat[y * 160:(y + 1) * 160] for y in range(144)]
    colors = {0: (31, 31, 30), 1: (14, 22, 31), 2: (6, 10, 22), 3: (3, 2, 6), 4: (31, 23, 8), 5: (29, 13, 3),
              6: (5, 17, 9), 7: (31, 19, 4)}
    return quantize(ids, colors, 8, tmp / "lw_splash_preview.png")


def write_picture(out, root, prefix, bank, tmap, tattr, pals):
    up = prefix.upper()
    h = ["/* GENERATED by tools/lw_assets.py - do not edit */", f"#ifndef LW_GEN_{up}_H", f"#define LW_GEN_{up}_H",
         "#include <stdint.h>", "#include <gb/gb.h>", f"#define {up}_TILES {len(bank.tiles)}",
         f"extern const uint8_t {prefix}_tiles[];", f"extern const uint8_t {prefix}_map[];",
         f"extern const uint8_t {prefix}_attr[];", f"extern const uint16_t {prefix}_pals[];",
         f"BANKREF_EXTERN({prefix}_tiles)", "#endif"]
    c = ["/* GENERATED by tools/lw_assets.py - do not edit */", "#pragma bank 255", f"#include \"lw/gen_{prefix}.h\"",
         f"BANKREF({prefix}_tiles)",
         c_bytes(f"{prefix}_tiles", b"".join(tile_bytes(t) for t in bank.tiles)), c_bytes(f"{prefix}_map", bytes(tmap), 20),
         c_bytes(f"{prefix}_attr", bytes(tattr), 20), c_words(f"{prefix}_pals", pals)]
    (out / f"gen_{prefix}.h").write_text("\n".join(h) + "\n")
    (out / f"gen_{prefix}.c").write_text("\n".join(c) + "\n")


# ------------------------------------------------------------------------------------------------- previews
def preview_map(m, bank, mt_tiles, mt_attrs, path, scale=1):
    from PIL import Image
    w, h = m.w * 16, m.h * 16
    img = Image.new("RGB", (w, h))
    pal_rgb = [[to8(c) for c in p[2]] for p in A.BG_PALS]
    cache = {}
    px = img.load()
    for my in range(m.h):
        for mx in range(m.w):
            mid = A.META_ID[m.g[my][mx]]
            if mid not in cache:
                block = [[None] * 16 for _ in range(16)]
                for q in range(4):
                    ti_vram = mt_tiles[mid * 4 + q]
                    at = mt_attrs[mid * 4 + q]
                    vb = (at >> 3) & 1
                    idx = ti_vram if vb == 0 else 256 + ti_vram - 128
                    rows = bank.tiles[idx]
                    for y in range(8):
                        for x in range(8):
                            sx, sy = (7 - x if at & 0x20 else x), (7 - y if at & 0x40 else y)
                            block[(q // 2) * 8 + y][(q % 2) * 8 + x] = pal_rgb[at & 7][int(rows[sy][sx])]
                cache[mid] = block
            block = cache[mid]
            for y in range(16):
                for x in range(16):
                    px[mx * 16 + x, my * 16 + y] = block[y][x]
    if scale != 1:
        img = img.resize((w * scale, h * scale), Image.NEAREST)
    img.save(path)


def main(root="."):
    root = Path(root)
    out = root / "src" / "lw"
    out.mkdir(parents=True, exist_ok=True)
    (root / "build").mkdir(exist_ok=True)

    bank, mt_tiles, mt_attrs, mt_flags = build_city()
    ui_data, ui, ui_count = build_ui(root)
    spr_data, spr, spr_count = build_sprites()
    city = [tile_bytes(t) for t in bank.tiles]
    n_city = len(city)
    a = min(n_city, 256)
    b = n_city - a

    pals = [rgb15(c) for p in A.BG_PALS for c in p[2]]
    spals = []
    for _, cols in A.SPR_PALS:
        spals += [0] + [rgb15(c) for c in cols]
    pip = [rgb15(c) for c in A.PIP_PAL]

    h = ["/* GENERATED by tools/lw_assets.py - do not edit */", "#ifndef LW_GEN_GFX_H", "#define LW_GEN_GFX_H",
         "#include <stdint.h>", "#include <gb/gb.h>", ""]
    h.append(f"#define CITY_TILES_A {a}     /* VRAM0 BG 0..{a - 1} */")
    h.append(f"#define CITY_TILES_B {b}     /* VRAM1 BG 128.. */")
    h.append(f"#define META_COUNT {len(A.META)}")
    h.append(f"#define UI_TILE_COUNT {ui_count}")
    h.append(f"#define SPR_TILE_COUNT {spr_count}")
    for k, v in A.META_ID.items():
        h.append(f"#define MT_{k.upper()} {v}")
    for k, v in ui.items():
        h.append(f"#define UI_{k.upper()} {v}")
    for k, v in spr.items():
        h.append(f"#define SPR_{k.upper()} {v}")
    h.append(f"#define MF_SOLID {A.F_SOLID}\n#define MF_WATER {A.F_WATER}\n#define MF_ROAD {A.F_ROAD}\n"
             f"#define MF_WALK {A.F_WALK}\n#define MF_DOOR {A.F_DOOR}\n#define MF_USE {A.F_USE}\n"
             f"#define MF_LANEX 0x20\n#define MF_LANE_MASK 0xC0\n#define LANE_E 0x00\n#define LANE_W 0x40\n"
             f"#define LANE_N 0x80\n#define LANE_S 0xC0")
    for i, (n, _, _) in enumerate(A.BG_PALS):
        h.append(f"#define BGPAL_{n} {i}")
    for i, (n, _) in enumerate(A.SPR_PALS):
        h.append(f"#define SPAL_{n} {i}")
    h.append("")
    for name in ("gfx_city_a", "gfx_city_b", "gfx_ui", "gfx_sprites", "gfx_meta_tiles", "gfx_meta_attrs",
                 "gfx_meta_flags"):
        h.append(f"extern const uint8_t {name}[];")
    for name in ("gfx_bg_pals", "gfx_spr_pals", "gfx_pip_pal"):
        h.append(f"extern const uint16_t {name}[];")
    h.append("BANKREF_EXTERN(gfx_city_a)")
    h.append("BANKREF_EXTERN(gfx_city_b)")
    h.append("#endif")
    (out / "gen_gfx.h").write_text("\n".join(h) + "\n")

    c = ["/* GENERATED by tools/lw_assets.py - do not edit */", "#pragma bank 255", "#include \"lw/gen_gfx.h\"", "",
         "BANKREF(gfx_city_a)"]
    c.append(c_bytes("gfx_city_a", b"".join(city[:a])))
    c.append("BANKREF(gfx_city_b)")
    c.append(c_bytes("gfx_city_b", b"".join(city[a:]) or b"\0" * 16))
    c.append(c_bytes("gfx_ui", ui_data))
    c.append(c_bytes("gfx_sprites", spr_data))
    c.append(c_bytes("gfx_meta_tiles", bytes(mt_tiles)))
    c.append(c_bytes("gfx_meta_attrs", bytes(mt_attrs)))
    c.append(c_bytes("gfx_meta_flags", bytes(mt_flags)))
    c.append(c_words("gfx_bg_pals", pals))
    c.append(c_words("gfx_spr_pals", spals))
    c.append(c_words("gfx_pip_pal", pip))
    (out / "gen_gfx.c").write_text("\n".join(c))

    # ---- maps
    maps = LM.all_maps()
    mh = ["/* GENERATED by tools/lw_assets.py - do not edit */", "#ifndef LW_GEN_MAPS_H", "#define LW_GEN_MAPS_H",
          "#include <stdint.h>", "#include <gb/gb.h>", "",
          "typedef struct { uint8_t x, y, to_map, to_x, to_y, tag; } lw_door_t;   /* to_map 0xFE: back out the way you came */",
          "typedef struct { const uint8_t *cells; uint8_t w, h; uint16_t first_door; uint8_t door_count; } lw_mapinfo_t;", ""]
    mc = ["/* GENERATED by tools/lw_assets.py - do not edit */", "#pragma bank 255", "#include \"lw/gen_maps.h\"", "",
          "BANKREF(lw_maps)"]
    doors = []
    infos = []
    for i, m in enumerate(maps):
        mh.append(f"#define MAP_{m.name} {i}")
        cells = bytes(A.META_ID[m.g[y][x]] for y in range(m.h) for x in range(m.w))
        mc.append(c_bytes(f"map_{m.name.lower()}", cells, per=m.w if m.w <= 40 else 40))
        infos.append((f"map_{m.name.lower()}", m.w, m.h, len(doors), len(m.doors)))
        doors += m.doors
        for k, (x, y) in m.spots.items():
            mh.append(f"#define SPOT_{m.name}_{k}_X {x}")
            mh.append(f"#define SPOT_{m.name}_{k}_Y {y}")
    mh.append(f"#define MAP_COUNT {len(maps)}")
    mh.append(f"#define DOOR_COUNT {len(doors)}")
    mh += ["extern const lw_mapinfo_t lw_maps[];", "extern const lw_door_t lw_doors[];", "BANKREF_EXTERN(lw_maps)",
           "#endif"]
    mc.append("const lw_door_t lw_doors[] = {")
    for d in doors:
        mc.append("    {%d, %d, %d, %d, %d, %d}," % (tuple(d) + (0,) * (6 - len(d))))
    mc.append("};")
    mc.append("const lw_mapinfo_t lw_maps[] = {")
    for inf in infos:
        mc.append("    {%s, %d, %d, %d, %d}," % inf)
    mc.append("};")
    (out / "gen_maps.h").write_text("\n".join(mh) + "\n")
    # which business each door tag opens (included only by lw_places.c, so the data lives in its bank)
    ph = ["/* GENERATED by tools/lw_assets.py - do not edit */", "#ifndef LW_GEN_PLACES_H", "#define LW_GEN_PLACES_H",
          f"#define BIZ_COUNT {len(LM.BIZ)}", f"#define HOUSES_LAKEWOOD {LM.HOUSES[0]}", f"#define HOUSES_TOTAL {sum(LM.HOUSES)}"]
    for i, k in enumerate(LM.BIZ_KINDS):
        ph.append(f"#define BK_{k} {i}")
    ph.append("static const uint8_t biz_kind[BIZ_COUNT] = {" + ", ".join(str(k) for k, c in LM.BIZ) + "};")
    ph.append("static const uint8_t biz_city[BIZ_COUNT] = {" + ", ".join(str(c) for k, c in LM.BIZ) + "};")
    ph.append("#endif")
    (out / "gen_places.h").write_text("\n".join(ph) + "\n")
    (out / "gen_maps.c").write_text("\n".join(mc) + "\n")
    size_maps = sum(m.w * m.h for m in maps)

    # ---- full-screen pictures: HDL poster, Quick Mart title (palette 7 stays free for the UI font)
    write_picture(out, root, "splash", *build_splash(root))
    import title_art
    tg, tcol = title_art.draw()
    tb = quantize(tg, tcol, 7, root / "build" / "lw_title_preview.png")
    write_picture(out, root, "title", *tb)
    sb = tb[0]
    import end_art
    for name, fn in (("canvas", end_art.canvas), ("abraxas", end_art.abraxas)):
        g, col = fn()
        write_picture(out, root, name, *quantize(g, col, 7, root / "build" / f"lw_{name}_preview.png"))

    # ---- previews
    preview_map(maps[0], bank, mt_tiles, mt_attrs, root / "build" / "lw_map_lakewood.png")
    for m in maps[1:]:
        preview_map(m, bank, mt_tiles, mt_attrs, root / "build" / f"lw_map_{m.name.lower()}.png", 2)
    print(f"lw_assets: {len(A.META)} metatiles, {n_city} city tiles ({a}+{b}), {ui_count} ui tiles, "
          f"{spr_count} sprite tiles, {len(maps)} maps ({size_maps} bytes), title {len(sb.tiles)} tiles")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else ".")
