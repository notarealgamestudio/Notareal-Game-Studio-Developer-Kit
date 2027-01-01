#!/usr/bin/env python3
"""Generate the per-part camera rail (stages/stage*.json "camera" field) for Mr. Domino 2.

Each part gets a cyclic list of anchors [s, back, height, pitch, yaw_offset]: course position (100-unit
samples), chase distance behind Dom, camera height above his feet, downward pitch in degrees and view yaw
offset in degrees.  The anchors match the stored stage 1 captures: Dom about 50 px tall and nearly upright
in the lower left, the lane running up and right at an angle (42nd build; a flatter, narrower-field view
keeps vertical lines upright), and are blended around the loop by the engine (src/main.c).  Edit them in editor/ or hand-tune the JSON afterwards;
run with --check to confirm the JSONs match the generator.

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
        # the original's in-play view: a close, lower camera behind and to the side of Dom, so he fills the
        # lower left of the frame and the lane runs diagonally up to the right (the stored stage 1 captures:
        # shots/orig_events/orig_play_band_8300.png, orig_play_lay_8600.png).  Positive yaw offset swings the
        # lane to the upper right on screen; the view eases a little inward on bends.
        back = int(round(670 - 20 * at + (k % 3 - 1) * 8))
        height = int(round(650 - 15 * at))
        pitch = int(round(32 + 1 * at))
        yaw = 32
        out.append([s, max(640, min(700, back)), max(620, min(680, height)), pitch, yaw])
    out.sort(key=lambda a: a[0])
    return out


def apply_stage(doc):
    parts = doc.get("parts") or [doc]
    for p in parts:
        p["camera"] = rail_for(p["loop"], p["loop"])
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
