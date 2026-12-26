#!/usr/bin/env python3
"""Measure the walkable lane of each stage in Mr. Domino 2 and write it into stages/stage*.json.

    python3 tools/make_lane.py

It starts on the course centre line of every loop sample (src/tracks.h) and walks sideways in 10-unit
steps along the stage's floor mesh (build_assets_local/floor*.bin, the same files the game loads), keeping
to the floor surface: each step must land on a floor triangle whose height differs from the last one by
at most 35 (ramps pass, a stair step or a drop stops the walk).  The walk ends 380 units out at most.
Samples where the centre line itself is off the floor (stage 1's height knots) take the measured bounds of
their nearest measured neighbours.

The result is made conservative: every sample's lane is the intersection of its own measured bounds and
those of its two neighbours (left = the largest left bound, right = the smallest right bound).  A check at
each sample and halfway between samples then pulls any end that still hangs over the floor back in by 10
units until the whole lane sits on the floor.  The result is written as
"lane": {"left": [...], "right": [...]} into every stage JSON (left <= 0 <= right, at least +-20 wide);
the engine clamps Dom to that range so he cannot leave the track floor.

This is needed only to re-measure after a floor mesh or a course centre line changes; the JSON files in git
already hold the measured lane.  Read src/tracks.h (run tools/make_track.py first), and run
tools/make_track.py and tools/stage_data.py again afterwards (they copy the lane into the C tables).
"""
import json, math, os, re, struct

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
STEP = 32
FLOOR = {1: "floor2.bin", 2: "floor.bin", 3: "floor5.bin", 4: "floor4.bin", 5: "floor6.bin", 6: "floor3.bin"}
CAP = 380            # widest lane half width the game allows
MIN_W = 20           # narrowest lane half width
STEP_Y = 35          # largest height change the floor walk accepts between two 10-unit steps
B = 200              # floor triangle grid cell


def read_tracks():
    hdr = open(os.path.join(ROOT, "src", "tracks.h")).read()
    def arr(name):
        m = re.search(r"%s\[\d+\]=\{([^}]*)\}" % name, hdr)
        return [int(x) for x in m.group(1).split(",")] if m else None
    return {n: (arr("T%d_X" % n), arr("T%d_Z" % n), arr("T%d_A" % n), arr("T%d_Y" % n)) for n in range(1, 7)}


def track_pos(tr, s, lat):
    X, Z, A, Y = tr
    N = len(X) - 1
    L = N * STEP
    s = int(s) % L
    i = s // STEP
    f = s % STEP
    tx = X[i] + (X[i + 1] - X[i]) * f / STEP
    tz = Z[i] + (Z[i + 1] - Z[i]) * f / STEP
    a = A[i]
    da = ((A[i + 1] - a + 2048) & 4095) - 2048
    a = a + da * f / STEP
    ar = a * 2 * math.pi / 4096
    gy = (Y[i] + (Y[i + 1] - Y[i]) * f / STEP) if Y is not None else 0
    return tx + math.sin(ar) * lat, tz - math.cos(ar) * lat, gy


def load_floor(fn):
    d = open(os.path.join(ROOT, "build_assets_local", fn), "rb").read()
    cnt = struct.unpack_from("<I", d, 0)[0]
    off = 4
    tris = []
    for _ in range(cnt):
        nv, np = struct.unpack_from("<HH", d, off)
        off += 12 + 8 * nv
        vs = [struct.unpack_from("<4h", d, off - 8 * nv + 8 * i) for i in range(nv)]
        for _ in range(np):
            quad = struct.unpack_from("<B", d, off)[0]
            idx = struct.unpack_from("<4H", d, off + 2)
            off += 28
            q = [vs[i] for i in idx[:4 if quad else 3]]
            tri = [(q[0], q[1], q[2])] + ([(q[1], q[3], q[2])] if quad else [])
            for t in tri:
                P = [(v[0], v[1], v[2]) for v in t]
                if abs((P[1][0] - P[0][0]) * (P[2][2] - P[0][2]) - (P[2][0] - P[0][0]) * (P[1][2] - P[0][2])) < 1e-6:
                    continue
                tris.append((P, min(p[0] for p in P), max(p[0] for p in P), min(p[2] for p in P),
                             max(p[2] for p in P), min(p[1] for p in P), max(p[1] for p in P)))
    return tris


def build_grid(tris):
    grid = {}
    for ti, (P, x0, x1, z0, z1, y0, y1) in enumerate(tris):
        for bx in range(int(math.floor(x0 / B)), int(math.floor(x1 / B)) + 1):
            for bz in range(int(math.floor(z0 / B)), int(math.floor(z1 / B)) + 1):
                grid.setdefault((bx, bz), []).append(ti)
    return grid


def in_tri(P, x, z):
    a, b, c = P
    d = (b[2] - c[2]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[2] - c[2])
    if abs(d) < 1e-9:
        return None
    l1 = ((b[2] - c[2]) * (x - c[0]) + (c[0] - b[0]) * (z - c[2])) / d
    l2 = ((c[2] - a[2]) * (x - c[0]) + (a[0] - c[0]) * (z - c[2])) / d
    l3 = 1 - l1 - l2
    if min(l1, l2, l3) < -0.002:
        return None
    return l1 * a[1] + l2 * b[1] + l3 * c[1]


class Floor:
    def __init__(self, tris, grid):
        self.tris, self.grid = tris, grid
    def y(self, x, z, ref):
        """Floor height at (x, z) nearest to ref among the triangles there (None when off the floor)."""
        best = None
        for ti in self.grid.get((int(math.floor(x / B)), int(math.floor(z / B))), ()):
            t = self.tris[ti]
            if x < t[1] or x > t[2] or z < t[3] or z > t[4]:
                continue
            y = in_tri(t[0], x, z)
            if y is None or abs(y - ref) > 600:
                continue
            if best is None or abs(y - ref) < abs(best - ref):
                best = y
        return best
    def bounds(self, tr, s, gy):
        """Walk sideways from the centre line at s; returns (left, right) or None when the centre is off the floor."""
        x, z, _ = track_pos(tr, s, 0)
        y0 = self.y(x, z, gy)
        if y0 is None:
            return None
        out = []
        for sign in (-1, 1):
            prev, best = y0, 0
            for k in range(1, CAP // 10 + 1):
                lat = sign * k * 10
                x, z, _ = track_pos(tr, s, lat)
                y = self.y(x, z, prev)
                if y is None or abs(y - prev) > STEP_Y:
                    break
                best, prev = lat, y
            out.append(best)
        return out[0], out[1]


def main():
    tracks = read_tracks()
    hb = open(os.path.join(ROOT, "build_assets_local", "heights.bin"), "rb").read()
    HX0, HZ0, HC, HNX, HNZ = struct.unpack_from("<4hh", hb, 0)
    HG = struct.unpack_from("<%dh" % (HNX * HNZ), hb, 10)
    for n in range(1, 7):
        path = os.path.join(ROOT, "stages", "stage0%d.json" % n)
        d = json.load(open(path))
        fl = Floor(load_floor(FLOOR[n]), None)
        fl.grid = build_grid(fl.tris)
        tr = tracks[n]
        X, Z, A, Y = tr
        N = len(X) - 1

        def gy_at(s):
            if Y is not None:
                i = (int(s) % (N * STEP)) // STEP
                f = (int(s) % (N * STEP)) % STEP
                return Y[i] + (Y[i + 1] - Y[i]) * f / STEP
            x, z, _ = track_pos(tr, s, 0)
            gx, gz = int((x - HX0) // HC), int((z - HZ0) // HC)
            h = HG[gz * HNX + gx] if (0 <= gx < HNX and 0 <= gz < HNZ) else -32768
            return 0 if h < -1000 else h

        raw = [fl.bounds(tr, i * STEP, gy_at(i * STEP)) for i in range(N)]
        missing = sum(1 for r in raw if r is None)
        filled = list(raw)
        for i in range(N):
            if filled[i] is None:
                got = None
                for k in range(1, N):
                    a = raw[i - k] if i - k >= 0 else None
                    b = raw[i + k] if i + k < N else None
                    if a and b:
                        got = [(a[0] + b[0]) // 2, (a[1] + b[1]) // 2]
                        break
                    if a:
                        got = list(a)
                        break
                    if b:
                        got = list(b)
                        break
                filled[i] = got if got else [0, 0]
        # conservative neighbours: the lane is the intersection of each sample's own bounds and its neighbours'
        L, R = [], []
        for i in range(N):
            lo = max(filled[(i - 1) % N][0], filled[i][0], filled[(i + 1) % N][0])
            hi = min(filled[(i - 1) % N][1], filled[i][1], filled[(i + 1) % N][1])
            lo = max(lo, -CAP)
            hi = min(hi, CAP)
            if hi < MIN_W:
                hi = MIN_W
            if lo > -MIN_W:
                lo = -MIN_W
            L.append(lo)
            R.append(hi)
        # pull in any end that still hangs over the floor at a sample or halfway between two samples
        for _ in range(30):
            changed = False
            for s in range(0, N * STEP, STEP // 2):
                i = (s % (N * STEP)) // STEP
                f = s % STEP
                j = (i + 1) % N
                w = f / STEP
                b = fl.bounds(tr, s, gy_at(s))
                if b is None:
                    continue                  # centre off the floor here: nothing to measure against
                rl, rr = b
                # the interpolated lane ends at this s must not stick out past the measured bounds here
                l_mid = L[i] + (L[j] - L[i]) * w
                r_mid = R[i] + (R[j] - R[i]) * w
                if l_mid < rl - 1e-6:
                    for k in (i, j):
                        if L[k] < 0:
                            nl = min(0, max(L[k] + 10, int(rl)))
                            if nl != L[k]:
                                L[k] = nl
                                changed = True
                if r_mid > rr + 1e-6:
                    for k in (i, j):
                        if R[k] > 0:
                            nr = max(0, min(R[k] - 10, int(rr)))
                            if nr != R[k]:
                                R[k] = nr
                                changed = True
            if not changed:
                break
        # verify: every lane end sits on the floor at every sample and halfway point
        bad = 0
        for i in range(N):
            for s in (i * STEP, i * STEP + STEP // 2):
                k = (s % (N * STEP)) // STEP
                f = s % STEP
                j = (k + 1) % N
                w = f / STEP
                b = fl.bounds(tr, s, gy_at(s))
                if b is None:
                    continue
                rl, rr = b
                if L[k] + (L[j] - L[k]) * w < rl - 1e-6 or R[k] + (R[j] - R[k]) * w > rr + 1e-6:
                    bad += 1
        d["lane"] = {"left": L, "right": R}
        with open(path, "w") as f:
            json.dump(d, f, indent=2)
            f.write("\n")
        print("stage %d %-22s samples %d (off-floor centres %d)  left %d..%d  right %d..%d  checks bad %d" %
              (n, d.get("title", ""), N, missing, min(L), max(L), min(R), max(R), bad))
    print("wrote \"lane\" into stages/stage01..06.json; run tools/make_track.py and tools/stage_data.py next")


if __name__ == "__main__":
    main()
