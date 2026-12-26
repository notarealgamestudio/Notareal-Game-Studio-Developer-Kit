#!/usr/bin/env python3
"""Stage course centre-lines for Mr. Domino 2.  Reads stages/stage*.json and writes src/tracks.h.

Each stage's "loop" is either
  {"kind": "rounded_rect", "rect": [x0, z0, x1, z1], "r": corner, "start_x": x}
or
  {"kind": "waypoints", "points": [[x, z], ...]}          (a traced route, resampled every STEP units),
with optional "fillet": radius (rounds the waypoint corners with arcs; stage 1's boards need a smooth ride) and
optional "rotate_to": [x, z] (moves the course start to the sample nearest that world point) and
"heights": {"mode": "none"}                                 (stage 1: feet height comes from the floor height grid)
           {"mode": "knots", "knots": [[s, y], ...]}        (linear height profile along the course)
           {"mode": "list", "values": [y, ...]}            (one feet height per sample)
           {"mode": "const", "y": v}                        (flat at v)
"none" writes no Tn_Y array and the stage table passes ty = 0.  tricks, tiles and the intruder must sit on the
loop (0 <= s < length; the intruder's patrol must fit inside the loop).

Writes TRACK_STEP and per stage Tn_X, Tn_Z, Tn_A, Tn_NS, Tn_LEN (len in units) and Tn_Y when the loop has a height.
"""
import glob, json, math, os, sys

STEP = 32
HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
STAGES_DIR = os.path.join(ROOT, "stages")
OUT = os.path.join(ROOT, "src", "tracks.h")


def rounded_rect(x0, z0, x1, z1, r, start_x):
    # clockwise in screen terms: along bottom (+x), up the right side (-z), back along the top (-x), down the left (+z)
    pts = []

    def line(ax, az, bx, bz):
        n = max(1, int(math.hypot(bx - ax, bz - az)))
        return [(ax + (bx - ax) * t / n, az + (bz - az) * t / n) for t in range(n)]

    def arc(cx, cz, a0, a1):
        n = max(1, int(abs(a1 - a0) * r))
        return [(cx + r * math.cos(a0 + (a1 - a0) * t / n), cz + r * math.sin(a0 + (a1 - a0) * t / n)) for t in range(n)]

    pts += line(start_x, z1, x1 - r, z1); pts += arc(x1 - r, z1 - r, math.pi / 2, 0)
    pts += line(x1, z1 - r, x1, z0 + r); pts += arc(x1 - r, z0 + r, 0, -math.pi / 2)
    pts += line(x1 - r, z0, x0 + r, z0); pts += arc(x0 + r, z0 + r, -math.pi / 2, -math.pi)
    pts += line(x0, z0 + r, x0, z1 - r); pts += arc(x0 + r, z1 - r, -math.pi, -3 * math.pi / 2)
    pts += line(x0 + r, z1, start_x, z1)
    return pts


def fillet(pts, R):
    """Round every corner of a closed polyline with an arc of radius R (less when the legs are shorter)."""
    n = len(pts); out = []
    for i in range(n):
        p0 = pts[(i - 1) % n]; p1 = pts[i]; p2 = pts[(i + 1) % n]
        v1 = (p0[0] - p1[0], p0[1] - p1[1]); v2 = (p2[0] - p1[0], p2[1] - p1[1])
        l1 = math.hypot(*v1); l2 = math.hypot(*v2)
        if l1 < 1e-9 or l2 < 1e-9:
            out.append(p1); continue
        u1 = (v1[0] / l1, v1[1] / l1); u2 = (v2[0] / l2, v2[1] / l2)
        ang = math.acos(max(-1.0, min(1.0, u1[0] * u2[0] + u1[1] * u2[1])))
        if ang < 0.05 or ang > math.pi - 0.05:
            out.append(p1); continue
        t = min(R / math.tan(ang / 2), 0.45 * l1, 0.45 * l2)
        r = t * math.tan(ang / 2)
        bis = (u1[0] + u2[0], u1[1] + u2[1]); lb = math.hypot(*bis); bis = (bis[0] / lb, bis[1] / lb)
        dc = t / math.cos(ang / 2)
        c = (p1[0] + bis[0] * dc, p1[1] + bis[1] * dc)
        a = (p1[0] + u1[0] * t, p1[1] + u1[1] * t); b = (p1[0] + u2[0] * t, p1[1] + u2[1] * t)
        a0 = math.atan2(a[1] - c[1], a[0] - c[0]); a1 = math.atan2(b[1] - c[1], b[0] - c[0])
        da = ((a1 - a0 + math.pi) % (2 * math.pi)) - math.pi
        k = max(2, int(abs(da) * r / 40))
        for j in range(k + 1):
            aa = a0 + da * j / k
            out.append((c[0] + r * math.cos(aa), c[1] + r * math.sin(aa)))
    return out


def resample(pts):
    out = [pts[0]]; acc = 0
    for (ax, az), (bx, bz) in zip(pts, pts[1:] + pts[:1]):
        d = math.hypot(bx - ax, bz - az); acc += d
        while acc >= STEP:
            t = 1 - (acc - STEP) / d if d else 0
            out.append((ax + (bx - ax) * t, az + (bz - az) * t)); acc -= STEP
    return out


def rotate_to(pts, tx, tz):
    k = min(range(len(pts)), key=lambda i: (pts[i][0] - tx) ** 2 + (pts[i][1] - tz) ** 2)
    return pts[k:] + pts[:k]


def height_at(knots, s):
    for (s0, y0), (s1, y1) in zip(knots, knots[1:]):
        if s <= s1:
            if s1 == s0:
                return y0
            return round(y0 + (y1 - y0) * (s - s0) / (s1 - s0))
    return knots[-1][1]


def emit(name, pts, Y=None):
    n = len(pts); X = [round(p[0]) for p in pts]; Z = [round(p[1]) for p in pts]
    A = [round(math.atan2(Z[(i + 1) % n] - Z[i - 1], X[(i + 1) % n] - X[i - 1]) * 4096 / (2 * math.pi)) & 4095 for i in range(n)]
    X.append(X[0]); Z.append(Z[0]); A.append(A[0])
    out = ('#define %s_NS %d\n#define %s_LEN %d\n' % (name, n, name, n * STEP) +
           'static const short %s_X[%d]={%s};\nstatic const short %s_Z[%d]={%s};\nstatic const short %s_A[%d]={%s};\n' % (
               name, n + 1, ','.join(map(str, X)), name, n + 1, ','.join(map(str, Z)), name, n + 1, ','.join(map(str, A))))
    if Y is not None:
        YY = list(Y) + [Y[0]]
        out += 'static const short %s_Y[%d]={%s};\n' % (name, n + 1, ','.join(map(str, YY)))
    return out


def build(path, part):
    def fail(msg):
        raise ValueError("%s: %s" % (os.path.basename(path), msg))

    lp = part["loop"]; kind = lp.get("kind")
    if kind == "rounded_rect":
        x0, z0, x1, z1 = lp["rect"]; r = lp["r"]
        if not (x1 - x0 > 2 * r and z1 - z0 > 2 * r and r > 0):
            fail("loop rect is too small for its corner radius")
        pts = resample(rounded_rect(x0, z0, x1, z1, r, lp.get("start_x", 0)))
    elif kind == "waypoints":
        wpts = [(float(p[0]), float(p[1])) for p in lp["points"]]
        if lp.get("fillet"):
            wpts = fillet(wpts, float(lp["fillet"]))
        pts = resample(wpts)
    else:
        fail("loop kind must be rounded_rect or waypoints")
    if len(pts) < 8:
        fail("loop is shorter than 8 samples")
    if lp.get("rotate_to"):
        pts = rotate_to(pts, lp["rotate_to"][0], lp["rotate_to"][1])
    L = len(pts) * STEP
    h = lp.get("heights", {"mode": "none"}); mode = h.get("mode")
    if mode == "none":
        y = None
    elif mode == "knots":
        knots = h["knots"]
        if len(knots) < 2 or any(knots[i][0] > knots[i + 1][0] for i in range(len(knots) - 1)):
            fail("height knots must be at least two and in course order")
        y = [height_at(knots, i * STEP) for i in range(len(pts))]
    elif mode == "list":
        y = list(h["values"])
        if len(y) != len(pts):
            fail("heights list has %d values, the loop has %d samples" % (len(y), len(pts)))
    elif mode == "const":
        y = [int(h["y"])] * len(pts)
    else:
        fail("heights mode must be none, knots, list or const")
    for i, t in enumerate(part["tricks"]):
        if not (0 <= t["s"] < L):
            fail("trick %d (%s) sits at s=%d, off the %d unit loop" % (i + 1, t.get("name"), t["s"], L))
    for i, t in enumerate(part["tiles"]):
        if not (0 <= t["s"] < L):
            fail("tile %d sits at s=%d, off the %d unit loop" % (i + 1, t["s"], L))
    ob = part["intruder"]
    if not (0 <= ob["lo"] < ob["hi"] <= L):
        fail("intruder patrol (lo=%d .. hi=%d) does not fit the %d unit loop" % (ob["lo"], ob["hi"], L))
    return pts, y


def main():
    files = sorted(glob.glob(os.path.join(STAGES_DIR, "stage*.json")))
    if not files:
        sys.exit("no stage JSON files in %s" % STAGES_DIR)
    out = '/* generated by tools/make_track.py from stages/stage*.json */\n#define TRACK_STEP %d\n' % STEP
    notes = []
    for path in files:
        stage = json.load(open(path))
        parts = stage.get("parts") or [stage]
        for j, part in enumerate(parts):
            pts, y = build(path, part)
            name = stage["track"] if len(parts) == 1 else stage["track"] + chr(65 + j)
            out += emit(name, pts, y)
            notes.append("%s%s loop %d units, start [%d, %d]" % (os.path.basename(path), "" if len(parts) == 1 else " part %d" % (j + 1), len(pts) * STEP, round(pts[0][0]), round(pts[0][1])))
    old = open(OUT).read() if os.path.exists(OUT) else None
    if "--check" in sys.argv:
        if old != out:
            print("src/tracks.h is out of date: run python3 tools/make_track.py")
            sys.exit(1)
        print("tracks.h matches stages/*.json")
        return
    open(OUT, "w").write(out)
    print("; ".join(notes))


if __name__ == "__main__":
    main()
