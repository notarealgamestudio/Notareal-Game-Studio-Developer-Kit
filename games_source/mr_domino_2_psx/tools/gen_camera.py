#!/usr/bin/env python3
"""Generate the per-part camera rail (stages/stage*.json "camera" field) for Mr. Domino 2.

Each part gets a cyclic list of anchors [s, back, height, pitch, yaw_offset, side]: course position (100-unit
samples), chase distance behind Dom, camera height above his feet, downward pitch in degrees, view yaw
offset in degrees, and side offset of the camera in the same local units (+ puts Dom to the left of the
screen, - puts him to the right).  The rail sweeps through four room views per loop, like the original's
authored room cameras: Dom lower-left on the wood and chessboard, near the centre on the red rug, and
upper-right on the green numbered board (stage 1: 8 anchors; stage 4: 24 anchors; other stages keep the
existing anchor count).  The engine blends between anchors (src/main.c).  Edit them in editor/ or
hand-tune the JSON afterwards; run with --check to confirm the JSONs match the generator.

    python3 tools/gen_camera.py          # write the camera rail into every stage JSON
    python3 tools/gen_camera.py --check  # check the JSONs are up to date
"""
import glob, json, math, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
STAGES_DIR = os.path.join(ROOT, "stages")
sys.path.insert(0, HERE)
import make_track

STEP = make_track.STEP


def wrap_deg(a):
    return (a + 180.0) % 360.0 - 180.0


def heading(pts, i):
    n = len(pts)
    a = pts[i % n]; b = pts[(i + 1) % n]
    return math.degrees(math.atan2(b[1] - a[1], b[0] - a[0]))


def rail_for(loop, loop_json, n_anchors=None):
    pts, _ = make_track.build(None, {"loop": loop_json, "tricks": [], "tiles": [], "intruder": {"lo": 0, "hi": 100, "lat": 0}})
    n = len(pts); L = n * STEP
    if n_anchors is None:
        if loop_json.get("kind") == "rounded_rect":
            corners = 4
        else:
            corners = len(loop_json.get("points", []))
        n_anchors = max(8, min(24, 8 + 2 * corners))
    out = []
    for k in range(n_anchors):
        s = int(round(k * L / n_anchors)) % L
        i = int(round(s / STEP)) % n
        j = (i + 11) % n                       # ~350 units of look-ahead
        turn = wrap_deg(heading(pts, j) - heading(pts, i))
        at = min(1.0, abs(turn) / 55.0)
        # the original's room cameras: the same authoring idea as the 8 stage-1 / 24 stage-4 anchors.
        # Key views measured from the original captures: wood and chessboard put Dom lower-left (about
        # 50 px tall, feet y~184), the red rug centres him (x~153, y~83..141) and the green numbered board
        # puts him upper-right (x~197, y~86..144).  Blend them smoothly around the loop and ease a little
        # inward on bends; the side offset is what moves Dom across the screen (yaw alone orbits the camera).
        room_views = [
            (670, 650, 32, 32, 170),    # wood planks: lower-left, the 42nd-build baseline
            (660, 640, 32, 31, 160),    # chessboard: lower-left
            (690, 510, 32, 22, 20),     # red rug: near the centre
            (700, 500, 31, 8, -105),    # green numbered board: upper-right
        ]
        phase = (k * 4.0 / n_anchors) % 4.0
        ri = int(phase) % 4
        rf = phase - int(phase)
        a = room_views[ri]
        b = room_views[(ri + 1) % 4]
        back, height, pitch, yaw, side = [a[q] + (b[q] - a[q]) * rf for q in range(5)]
        back -= 10 * at
        height -= 8 * at
        pitch += 1 * at
        out.append([s, max(630, min(720, int(round(back)))), max(480, min(670, int(round(height)))),
                    max(30, min(35, int(round(pitch)))), max(6, min(34, int(round(yaw)))),
                    max(-120, min(180, int(round(side))))])
    out.sort(key=lambda a: a[0])
    return out


def apply_stage(doc):
    parts = doc.get("parts") or [doc]
    # the original's stage 1 has 8 camera anchors and stage 4 has 24; keep that cadence for those stages
    n_anchors = 8 if doc.get("id") == 1 else (24 if doc.get("id") == 4 else None)
    for p in parts:
        p["camera"] = rail_for(p["loop"], p["loop"], n_anchors)
    return doc


def main():
    check = "--check" in sys.argv[1:]
    bad = 0
    for path in sorted(glob.glob(os.path.join(STAGES_DIR, "stage*.json"))):
        doc = json.load(open(path))
        old = json.dumps(doc, sort_keys=True)
        apply_stage(doc)
        new = json.dumps(doc, sort_keys=True)
        if check:
            if old != new:
                print("%s: camera rail is out of date: run python3 tools/gen_camera.py" % os.path.basename(path))
                bad += 1
        elif old != new:
            with open(path, "w") as f:
                json.dump(doc, f, indent=2)
                f.write("\n")
            print("%s: camera rail updated" % os.path.basename(path))
    if check:
        if bad:
            sys.exit(1)
        print("camera rails match stages/*.json")


if __name__ == "__main__":
    main()
