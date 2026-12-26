#!/usr/bin/env python3
"""Top-down map of a stage's real floor geometry and scenery (owner-disc assets, local only).

    python3 tools/stage_map.py <stage 1-6> [--out map.png] [--lanes overlay.json]

Reads build_assets_local/floorN.bin (packed C0n.TMD floor objects, world Y up) and stages/stageNN.json
(scenery prop list decoded from STAGEnn.BIN).  Draws every upward-facing floor prim as a filled
triangle coloured by its height band, then marks the scenery props (red) and the start point of the
loop (green).  Stage 6 is drawn as its height layers (sewer, street, rooftop levels).  With --lanes
the tool also draws the original's real lane grid from an `overlay_dis.py --json` dump: white dots
are lane nodes, orange dots are branch nodes (a fork), cyan lines are `next` links and magenta lines
are `branch` links; stage 6 draws one grid per layer (sewer, street, rooftop).  Needs no disc
files; the floor bins come from tools/export_assets.py.  Writes a PNG (no PIL needed).
"""
import json, os, struct, sys, zlib

HERE = os.path.dirname(os.path.abspath(__file__))
ASSETS = os.path.join(HERE, '..', 'build_assets_local')
STAGES = os.path.join(HERE, '..', 'stages')


def parse_floor(path):
    b = open(path, 'rb').read()
    o = 4
    n, = struct.unpack_from('<I', b, 0)
    objs = []
    for _ in range(n):
        nv, np_, cx, cy, cz, r = struct.unpack_from('<HH4h', b, o)
        o += 12
        vs = []
        for _ in range(nv):
            x, y, z, _ = struct.unpack_from('<4h', b, o)
            o += 8
            vs.append((x, y, z))
        pr = []
        for _ in range(np_):
            f = struct.unpack_from('<BB4H8BHH3B3x', b, o)
            o += 28
            pr.append((f[0], f[2], f[3], f[4], f[5]))
        objs.append((vs, pr))
    return objs


def png(path, w, h, px):
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        raw += px[y * w * 3:(y + 1) * w * 3]

    def chunk(tag, data):
        c = tag + data
        return struct.pack('>I', len(data)) + c + struct.pack('>I', zlib.crc32(c) & 0xffffffff)
    open(path, 'wb').write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', w, h, 8, 2, 0, 0, 0))
                           + chunk(b'IDAT', zlib.compress(bytes(raw), 9)) + chunk(b'IEND', b''))


def band(y):
    """height (world units) -> RGB"""
    if y < -600: return (40, 60, 120)      # sewer floor
    if y < -40: return (80, 90, 140)
    if y <= 15: return (200, 180, 130)     # street / path level
    if y <= 80: return (120, 170, 90)      # low bank
    if y <= 130: return (90, 150, 80)
    if y <= 320: return (70, 130, 70)      # terrace / raised bank
    if y <= 500: return (110, 100, 80)     # building / tower
    return (140, 120, 170)


def fill(px, w, h, pts, col):
    xs = [p[0] for p in pts]; ys = [p[1] for p in pts]
    x0, x1 = max(0, int(min(xs))), min(w - 1, int(max(xs)) + 1)
    y0, y1 = max(0, int(min(ys))), min(h - 1, int(max(ys)) + 1)
    a, b, c = pts[0], pts[1], pts[2]
    d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
    if abs(d) < 1e-6: return
    for py in range(y0, y1 + 1):
        for pxx in range(x0, x1 + 1):
            l1 = ((b[1] - c[1]) * (pxx - c[0]) + (c[0] - b[0]) * (py - c[1])) / d
            l2 = ((c[1] - a[1]) * (pxx - c[0]) + (a[0] - c[0]) * (py - c[1])) / d
            if l1 < -0.02 or l2 < -0.02 or l1 + l2 > 1.02: continue
            i = (py * w + pxx) * 3
            px[i], px[i + 1], px[i + 2] = col


def rect(px, w, h, cx, cy, col, r=2):
    for yy in range(max(0, cy - r), min(h, cy + r + 1)):
        for xx in range(max(0, cx - r), min(w, cx + r + 1)):
            i = (yy * w + xx) * 3
            px[i], px[i + 1], px[i + 2] = col


def line(px, w, h, a, b, col):
    steps = max(abs(b[0] - a[0]), abs(b[1] - a[1]), 1)
    for k in range(steps + 1):
        xx = a[0] + (b[0] - a[0]) * k // steps
        zz = a[1] + (b[1] - a[1]) * k // steps
        if 0 <= xx < w and 0 <= zz < h:
            i = (zz * w + xx) * 3
            px[i], px[i + 1], px[i + 2] = col


def draw_lanes(px, w, h, x0, z0, S, g, start):
    nodes = g.get('nodes') or []
    def pt(i):
        nd = nodes[i]
        return int((nd['x'] - x0) * S), int((nd['z'] - z0) * S)
    for i, nd in enumerate(nodes):
        a = pt(i)
        for key, col in (('next', (90, 200, 255)), ('branch', (255, 80, 220))):
            j = nd.get(key, -1)
            if 0 <= j < len(nodes):
                line(px, w, h, a, pt(j), col)
    for i, nd in enumerate(nodes):
        a = pt(i)
        if nd.get('branch', -1) >= 0:
            rect(px, w, h, a[0], a[1], (255, 160, 40), 3)      # fork node
        else:
            rect(px, w, h, a[0], a[1], (240, 240, 240), 2)
    if start:
        rect(px, w, h, int((start['x'] - x0) * S), int((start['z'] - z0) * S), (40, 220, 80), 4)


def draw(n, out, layer=None, lanes=None):
    layers = layer
    S = 0.045
    objs = parse_floor(os.path.join(ASSETS, 'floor.bin' if n == 1 else 'floor%d.bin' % n))
    st = json.load(open(os.path.join(STAGES, 'stage%02d.json' % n)))
    sc = st.get('scenery', [])
    allv = [v for vs, _ in objs for v in vs if abs(v[1]) < 5000]
    x0 = min(v[0] for v in allv) - 300; x1 = max(v[0] for v in allv) + 300
    z0 = min(v[2] for v in allv) - 300; z1 = max(v[2] for v in allv) + 300
    w = int((x1 - x0) * S); h = int((z1 - z0) * S)
    px = bytearray([28, 22, 18] * (w * h))
    for oi, (vs, pr) in enumerate(objs):
        if not vs: continue
        if layers is not None:
            ylo = min(v[1] for v in vs)
            if not (layers[1] <= ylo < layers[2]): continue
        for quad, i0, i1, i2, i3 in pr:
            tri = [(0, 1, 2)] + ([(1, 3, 2)] if quad else [])
            for t in tri:
                p = [vs[[i0, i1, i2, i3][k]] for k in t]
                a, b, c = p
                ux, uy, uz = b[0] - a[0], b[1] - a[1], b[2] - a[2]
                vx, vy, vz = c[0] - a[0], c[1] - a[1], c[2] - a[2]
                nx, ny, nz = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
                l = (nx * nx + ny * ny + nz * nz) ** 0.5
                if l < 1e-6 or abs(ny) / l < 0.45: continue      # skip walls / sides
                ym = (a[1] + b[1] + c[1]) // 3
                pts = [((q[0] - x0) * S, (q[2] - z0) * S) for q in p]
                fill(px, w, h, pts, band(ym))
    for s in sc:
        if layers is not None:
            # overlay scenery y is Y-down: a prop's world height is -y.  Keep the props of this height layer.
            wy = -s['y']
            if not (layers[1] - 250 <= wy <= layers[2]):
                continue
        rect(px, w, h, int((s['x'] - x0) * S), int((s['z'] - z0) * S), (220, 50, 50), 1)
    if lanes is not None:
        grids = lanes.get('grids') or []
        starts = lanes.get('starts') or []
        gi = {'sewer': 0, 'street': 1, 'rooftop': 2}.get(layers[0]) if layers is not None else 0
        if gi is not None and gi < len(grids):
            draw_lanes(px, w, h, x0, z0, S, grids[gi], starts[gi] if gi < len(starts) else None)
    else:
        pts = st['loop'].get('points')
        if pts:
            sx, sz = pts[0][0], pts[0][1]
            rect(px, w, h, int((sx - x0) * S), int((sz - z0) * S), (40, 220, 80), 3)
        if 'loop' in st and st['loop'].get('kind') == 'waypoints':
            wp = st['loop']['points']
            for i in range(len(wp) - 1):
                ax, az = int((wp[i][0] - x0) * S), int((wp[i][1] - z0) * S)
                bx, bz = int((wp[i + 1][0] - x0) * S), int((wp[i + 1][1] - z0) * S)
                steps = max(abs(bx - ax), abs(bz - az), 1)
                for k in range(steps + 1):
                    xx = ax + (bx - ax) * k // steps; zz = az + (bz - az) * k // steps
                    if 0 <= xx < w and 0 <= zz < h:
                        i = (zz * w + xx) * 3
                        px[i], px[i + 1], px[i + 2] = (80, 200, 255)
    png(out, w, h, px)
    print('wrote %s %dx%d  objs %d  scenery %d  x[%d..%d] z[%d..%d]' % (out, w, h, len(objs), len(sc), x0, x1, z0, z1))


def main():
    n = int(sys.argv[1])
    out = sys.argv[sys.argv.index('--out') + 1] if '--out' in sys.argv else '/tmp/stage%d_map.png' % n
    lanes = None
    if '--lanes' in sys.argv:
        lanes = json.load(open(sys.argv[sys.argv.index('--lanes') + 1]))
    if n == 6:
        # four height layers of the one town model: sewer (below), street, terrace, upper rooftop
        for name, lo, hi in (('sewer', -2000, -300), ('street', -300, 1000), ('terrace', 1000, 2700), ('rooftop', 2700, 5000)):
            draw(n, out.replace('.png', '_%s.png' % name), layer=(name, lo, hi), lanes=lanes)
        return
    draw(n, out, lanes=lanes)


if __name__ == '__main__':
    main()
