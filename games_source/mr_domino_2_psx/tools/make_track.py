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

A part may also have "branches": alternate routes that leave the main loop at a fork and rejoin it later.  Each
branch lists "points": [[x, z], ...] from the fork (first point, snapped to the nearest main sample) to the join
(last point, snapped the same way), optional "fillet" and "heights" (same modes as the loop), and its own tricks
and tiles.  It writes an open track (TnBk_X/Z/A/Y, NS samples, LEN = (NS-1) * STEP), plus TnBk_FORK_S and
TnBk_JOIN_S: the main-loop positions of the fork and the join.

Writes TRACK_STEP and per stage/part/branch track arrays.
"""
import glob, json, math, os, sys

STEP = 32
# The original's corners (measured on the retail disc in an emulator): the walker turns a corner on a 45-degree
# diagonal run of 100-unit cells (4 cells at the centre lane; the shifted lane turns on a 7-cell diagonal), the
# heading steps by 45 degrees and the diagonal speed is normalized to the normal world speed.  So a grid corner
# C gets a chamfer: from C - k*(e1) to C + k*(e2) on the centre line, k = 400 (4 cells), clamped to half of each
# leg rounded down to a 100-unit cell.  At a lane offset lat both ends move sideways by lat, so the inside lane's
# diagonal is shorter and the outside lane's is longer, and the path is continuous in s and lat.
CORNER_CUT = 400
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


def fillet_open(pts, R):
    """Round the interior corners of an open polyline; the first and last points stay where they are."""
    if len(pts) < 3:
        return list(pts)
    out = [pts[0]]
    for i in range(1, len(pts) - 1):
        p0 = pts[i - 1]; p1 = pts[i]; p2 = pts[i + 1]
        v1 = (p0[0] - p1[0], p0[1] - p1[1]); v2 = (p2[0] - p1[0], p2[1] - p1[1])
        l1 = math.hypot(*v1); l2 = math.hypot(*v2)
        if l1 < 1e-9 or l2 < 1e-9:
            continue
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
    out.append(pts[-1])
    return out


def axis_dir(ax, az, bx, bz):
    """Unit axis direction of a horizontal/vertical run, or None (diagonal or zero length)."""
    dx = bx - ax; dz = bz - az
    if (dx and dz) or (not dx and not dz):
        return None
    return (1 if dx > 0 else (-1 if dx < 0 else 0), 1 if dz > 0 else (-1 if dz < 0 else 0))


def poly_corners(wpts, closed, shift=0, L=0, s_wpts=None, s_eng=None):
    """45-degree corner chamfers of a rectilinear waypoint path as (s, x, z, a_in, a_out, k).

    A corner is a waypoint where a horizontal/vertical run meets another at 90 degrees.  shift is the s of the
    first waypoint when the track was rotated (rotate_to) and L the track length for closed loops.  s_wpts
    (default wpts) are the real track waypoints when s is measured (a branch fork/join snaps to the nearest
    main-loop sample, so its first and last legs are a few units off the authored grid legs).  s_eng, when
    given (branches), holds the engine s of each waypoint directly, so the corner s is the nearest engine
    track sample of that waypoint."""
    n = len(wpts)
    sw = s_wpts or wpts
    cum = [0.0] * len(sw)
    for i in range(1, len(sw)):
        cum[i] = cum[i - 1] + abs(sw[i][0] - sw[i - 1][0]) + abs(sw[i][1] - sw[i - 1][1])
    out = []
    idxs = range(n) if closed else range(1, n - 1)
    for i in idxs:
        p0 = wpts[i - 1] if i > 0 else wpts[n - 1]
        p1 = wpts[i]
        p2 = wpts[(i + 1) % n]
        d1 = axis_dir(p0[0], p0[1], p1[0], p1[1]); d2 = axis_dir(p1[0], p1[1], p2[0], p2[1])
        if d1 is None or d2 is None or d1[0] * d2[0] + d1[1] * d2[1] != 0:
            continue
        leg1 = abs(p1[0] - p0[0]) + abs(p1[1] - p0[1]); leg2 = abs(p2[0] - p1[0]) + abs(p2[1] - p1[1])
        k = min(CORNER_CUT, int(leg1) // 2 // 100 * 100, int(leg2) // 2 // 100 * 100)
        if k < 100:
            continue
        s = int(s_eng[i]) if s_eng is not None else int(round(cum[i] - shift))
        if closed:
            s %= L
        x = int(round(p1[0])); z = int(round(p1[1]))
        a_in = int(round(math.atan2(d1[1], d1[0]) * 4096 / (2 * math.pi))) & 4095
        a_out = int(round(math.atan2(d2[1], d2[0]) * 4096 / (2 * math.pi))) & 4095
        out.append((int(s), x, z, a_in, a_out, k))
    if closed:
        out.sort()
    return out


def main_corners(part, L):
    """Corner chamfers of a part's main loop (grid waypoint loops only; rounded_rect and fillet loops are curves)."""
    lp = part["loop"]
    if lp.get("kind") != "waypoints" or lp.get("fillet"):
        return []
    wpts = [(float(p[0]), float(p[1])) for p in lp["points"]]
    shift = 0
    if lp.get("rotate_to"):
        un = resample(wpts)
        k = min(range(len(un)), key=lambda i: (un[i][0] - lp["rotate_to"][0]) ** 2 + (un[i][1] - lp["rotate_to"][1]) ** 2)
        shift = k * STEP
    return poly_corners(wpts, True, shift, L)


def resample(pts):
    """Resample a closed polyline into n samples of equal arc length.  n is the nearest multiple of 25 to the
    perimeter / STEP, so (n * STEP) is a multiple of 100 (n*32 is divisible by 100 when n is a multiple of 25):
    the 100-unit board cells tile the loop with no seam.  Spacing is uniform right around the loop (the closing
    gap equals every other gap), so there is no speed or cell step at s=0."""
    segs = []; cum = [0.0]
    for (ax, az), (bx, bz) in zip(pts, pts[1:] + pts[:1]):
        d = math.hypot(bx - ax, bz - az)
        segs.append((ax, az, bx, bz, d)); cum.append(cum[-1] + d)
    total = cum[-1]
    n = max(25, int(math.floor(total / STEP / 25.0 + 0.5)) * 25)
    out = []; si = 0
    for k in range(n):
        d = total * k / n
        while si < len(segs) - 1 and d >= cum[si + 1]:
            si += 1
        ax, az, bx, bz, ln = segs[si]
        t = 0.0 if ln < 1e-9 else (d - cum[si]) / ln
        out.append((ax + (bx - ax) * t, az + (bz - az) * t))
    return out


def resample_open(pts):
    """Resample an open polyline into n+1 evenly spaced points (n segments of about STEP units)."""
    cum = [0.0]
    for (ax, az), (bx, bz) in zip(pts, pts[1:]):
        cum.append(cum[-1] + math.hypot(bx - ax, bz - az))
    total = cum[-1]
    n = max(1, int(round(total / STEP)))
    out = []; seg = 0
    for k in range(n + 1):
        d = total * k / n
        while seg < len(pts) - 2 and cum[seg + 1] < d:
            seg += 1
        l = cum[seg + 1] - cum[seg]
        t = 0 if l < 1e-9 else (d - cum[seg]) / l
        out.append((pts[seg][0] + (pts[seg + 1][0] - pts[seg][0]) * t, pts[seg][1] + (pts[seg + 1][1] - pts[seg][1]) * t))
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


def emit_corners(name, corners):
    body = ",".join("{%d,%d,%d,%d,%d,%d}" % c for c in corners) if corners else "0,0,0,0,0,0"
    return ('#define %s_NC %d\nstatic const track_corner_t %s_C[%d]={%s};\n' % (
        name, len(corners), name, max(1, len(corners)), body))


def emit(name, pts, Y=None, corners=None):
    n = len(pts); X = [round(p[0]) for p in pts]; Z = [round(p[1]) for p in pts]
    A = [round(math.atan2(Z[(i + 1) % n] - Z[i - 1], X[(i + 1) % n] - X[i - 1]) * 4096 / (2 * math.pi)) & 4095 for i in range(n)]
    X.append(X[0]); Z.append(Z[0]); A.append(A[0])
    out = ('#define %s_NS %d\n#define %s_LEN %d\n' % (name, n, name, n * STEP) +
           'static const short %s_X[%d]={%s};\nstatic const short %s_Z[%d]={%s};\nstatic const short %s_A[%d]={%s};\n' % (
               name, n + 1, ','.join(map(str, X)), name, n + 1, ','.join(map(str, Z)), name, n + 1, ','.join(map(str, A))))
    if Y is not None:
        YY = list(Y) + [Y[0]]
        out += 'static const short %s_Y[%d]={%s};\n' % (name, n + 1, ','.join(map(str, YY)))
    return out + emit_corners(name, corners or [])


def emit_open(name, pts, Y=None, fork_s=0, join_s=0, corners=None):
    """Emit an open branch track: n samples, n-1 segments, LEN = (n-1)*STEP; arrays hold one extra slot."""
    n = len(pts); X = [round(p[0]) for p in pts]; Z = [round(p[1]) for p in pts]
    A = []
    for i in range(n):
        a = max(0, i - 1); b = min(n - 1, i + 1)
        A.append(round(math.atan2(Z[b] - Z[a], X[b] - X[a]) * 4096 / (2 * math.pi)) & 4095)
    X.append(X[-1]); Z.append(Z[-1]); A.append(A[-1])
    out = ('#define %s_NS %d\n#define %s_LEN %d\n#define %s_FORK_S %d\n#define %s_JOIN_S %d\n' % (
               name, n, name, (n - 1) * STEP, name, fork_s, name, join_s) +
           'static const short %s_X[%d]={%s};\nstatic const short %s_Z[%d]={%s};\nstatic const short %s_A[%d]={%s};\n' % (
               name, n + 1, ','.join(map(str, X)), name, n + 1, ','.join(map(str, Z)), name, n + 1, ','.join(map(str, A))))
    if Y is not None:
        YY = list(Y) + [Y[-1]]
        out += 'static const short %s_Y[%d]={%s};\n' % (name, n + 1, ','.join(map(str, YY)))
    return out + emit_corners(name, corners or [])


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
        if "to_s" in t and not (0 <= t["to_s"] < L):
            fail("tile %d to_s=%d is off the %d unit loop" % (i + 1, t["to_s"], L))
    ob = part["intruder"]
    if not (0 <= ob["lo"] < ob["hi"] <= L):
        fail("intruder patrol (lo=%d .. hi=%d) does not fit the %d unit loop" % (ob["lo"], ob["hi"], L))
    return pts, y


def nearest_s(pts, x, z):
    k = min(range(len(pts)), key=lambda i: (pts[i][0] - x) ** 2 + (pts[i][1] - z) ** 2)
    return k


def _unit(dx, dz):
    l = math.hypot(dx, dz)
    return (dx / l, dz / l) if l > 1e-9 else (0.0, 0.0)


def _main_tangent(pts, i):
    n = len(pts); a = pts[(i - 1) % n]; b = pts[(i + 1) % n]
    return _unit(b[0] - a[0], b[1] - a[1])


def _bezier(p0, c1, c2, p3):
    """Sampled cubic Bezier from p0 to p3 (fork/join ramps that leave and meet the main loop at a tangent)."""
    L = math.hypot(p3[0] - p0[0], p3[1] - p0[1])
    k = max(8, int(math.ceil(L / 24.0)))
    out = []
    for j in range(k + 1):
        t = j / float(k); u = 1.0 - t
        out.append((u * u * u * p0[0] + 3 * u * u * t * c1[0] + 3 * u * t * t * c2[0] + t * t * t * p3[0],
                    u * u * u * p0[1] + 3 * u * u * t * c1[1] + 3 * u * t * t * c2[1] + t * t * t * p3[1]))
    return out


def build_branch(main_pts, br, tag="branch"):
    """Build one branch track from its JSON: an open path from the fork to the join on the main loop.

    The first and last points of br["points"] are snapped to the nearest main sample: fork_s and join_s are
    those main-loop positions.  Like the original's fork nodes, every branch leaves the fork heading the same
    way as the main loop and rejoins heading the same way again: cubic ramps blend the main tangent into the
    first branch leg and the last branch leg back into the main tangent, so taking or leaving a fork never snaps
    the heading.  Interior corners are rounded with the branch fillet radius."""
    def fail(msg):
        raise ValueError("%s: %s" % (tag, msg))

    wp = br.get("points")
    if not (isinstance(wp, list) and len(wp) >= 2):
        fail("branch points must list [fork, ...waypoints..., join]")
    pts = [(float(p[0]), float(p[1])) for p in wp]
    k = nearest_s(main_pts, pts[0][0], pts[0][1]); j = nearest_s(main_pts, pts[-1][0], pts[-1][1])
    if k == j:
        fail("branch fork and join snap to the same main sample")
    P0 = main_pts[k]; Pj = main_pts[j]
    wpts = [P0] + pts[1:-1] + [Pj]
    interior = wpts[1:-1]
    if not interior:
        bp = resample_open([P0, Pj])
        s_eng = None
    else:
        # entry ramp: main tangent at the fork -> direction of the first interior leg at the first waypoint
        first = interior[0]
        if len(interior) >= 2:
            e1 = _unit(interior[1][0] - first[0], interior[1][1] - first[1])
        else:
            e1 = _unit(Pj[0] - first[0], Pj[1] - first[1])
        t0 = _main_tangent(main_pts, k); L0 = math.hypot(first[0] - P0[0], first[1] - P0[1])
        entry = _bezier(P0, (P0[0] + t0[0] * 0.4 * L0, P0[1] + t0[1] * 0.4 * L0),
                        (first[0] - e1[0] * 0.4 * L0, first[1] - e1[1] * 0.4 * L0), first)
        mid = fillet_open(interior, float(br["fillet"])) if br.get("fillet") else list(interior)
        # exit ramp: direction of the last interior leg -> main tangent at the join
        last = interior[-1]
        if len(interior) >= 2:
            s1 = _unit(last[0] - interior[-2][0], last[1] - interior[-2][1])
        else:
            s1 = _unit(Pj[0] - last[0], Pj[1] - last[1])
        t1 = _main_tangent(main_pts, j); L1 = math.hypot(Pj[0] - last[0], Pj[1] - last[1])
        exitc = _bezier(last, (last[0] + s1[0] * 0.4 * L1, last[1] + s1[1] * 0.4 * L1),
                        (Pj[0] - t1[0] * 0.4 * L1, Pj[1] - t1[1] * 0.4 * L1), Pj)
        curve = entry[:-1] + mid + exitc[1:]
        bp = resample_open(curve)
        s_eng = None if br.get("fillet") else [nearest_s(bp, p[0], p[1]) * STEP for p in wpts]
    if len(bp) < 3:
        fail("branch is shorter than 3 samples")
    L = (len(bp) - 1) * STEP
    h = br.get("heights", {"mode": "none"}); mode = h.get("mode")
    if mode == "none":
        y = None
    elif mode == "knots":
        knots = h["knots"]
        if len(knots) < 2 or any(knots[i][0] > knots[i + 1][0] for i in range(len(knots) - 1)):
            fail("branch height knots must be at least two and in course order")
        y = [height_at(knots, i * STEP) for i in range(len(bp))]
    elif mode == "list":
        y = list(h["values"])
        if len(y) != len(bp):
            fail("branch heights list has %d values, the branch has %d samples" % (len(y), len(bp)))
    elif mode == "const":
        y = [int(h["y"])] * len(bp)
    else:
        fail("branch heights mode must be none, knots, list or const")
    for i, t in enumerate(br.get("tricks", [])):
        if not (0 <= t["s"] < L):
            fail("branch trick %d (%s) sits at s=%d, off the %d unit branch" % (i + 1, t.get("name"), t["s"], L))
    for i, t in enumerate(br.get("tiles", [])):
        if not (0 <= t["s"] < L):
            fail("branch tile %d sits at s=%d, off the %d unit branch" % (i + 1, t["s"], L))
        if "to_s" in t and not (0 <= t["to_s"] < L):
            fail("branch tile %d to_s=%d is off the %d unit branch" % (i + 1, t["to_s"], L))
    return {"pts": bp, "y": y, "wpts": wpts, "rwpts": pts, "s_eng": s_eng, "fork_s": k * STEP, "join_s": j * STEP, "len": L, "ns": len(bp)}


def main():
    files = sorted(glob.glob(os.path.join(STAGES_DIR, "stage*.json")))
    if not files:
        sys.exit("no stage JSON files in %s" % STAGES_DIR)
    out = ('/* generated by tools/make_track.py from stages/stage*.json */\n#define TRACK_STEP %d\n' % STEP +
           'typedef struct { int s, x, z, a_in, a_out, k; } track_corner_t;   /* 45-degree corner chamfer (main.c track_pos_r) */\n')
    notes = []
    for path in files:
        stage = json.load(open(path))
        parts = stage.get("parts") or [stage]
        for j, part in enumerate(parts):
            pts, y = build(path, part)
            name = stage["track"] if len(parts) == 1 else stage["track"] + chr(65 + j)
            out += emit(name, pts, y, main_corners(part, len(pts) * STEP))
            notes.append("%s%s loop %d units, start [%d, %d]" % (os.path.basename(path), "" if len(parts) == 1 else " part %d" % (j + 1), len(pts) * STEP, round(pts[0][0]), round(pts[0][1])))
            for k, br in enumerate(part.get("branches", [])):
                try:
                    info = build_branch(pts, br, "%s: branch %d" % (os.path.basename(path), k + 1))
                except ValueError as e:
                    sys.exit(str(e))
                bname = name + "B" + str(k)
                bcorners = [] if br.get("fillet") else poly_corners(info["rwpts"], False, 0, 0, info["wpts"], info.get("s_eng"))
                out += emit_open(bname, info["pts"], info["y"], info["fork_s"], info["join_s"], bcorners)
                notes.append("%s branch %d units, fork s=%d join s=%d" % (bname, info["len"], info["fork_s"], info["join_s"]))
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
