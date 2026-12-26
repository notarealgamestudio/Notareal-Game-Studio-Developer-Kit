#!/usr/bin/env python3
"""Build src/stages.h for Mr. Domino 2 from stages/stage*.json (S1 stage JSON pipeline).

    python3 tools/stage_data.py           rewrite src/stages.h
    python3 tools/stage_data.py --check   exit 1 when src/stages.h is not up to date (used by the host test)

Each stages/stageNN.json holds one stage: card text, loop (read by tools/make_track.py), CD asset file names,
prop indices, supply, trick switches, floor tiles (1..NTILE, the NTILE cap), the intruder, optional static scenery
(world x, y, z, model index, angle in degrees, variant) and the 10 rivals + 8 rank thresholds.  The generator validates every field,
then writes the C tables STAGES[NSTAGE], STn_GAD, STn_TILE, STn_SCEN, OBS, RANK_THR, RIVAL_SCORE, RIVAL_NAME and
RANKWORD.  Add a stage: copy a stageNN.json, edit it, run make_track.py and stage_data.py, and add its assets to
export_assets.py / iso.xml.
"""
import glob, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
STAGES_DIR = os.path.join(ROOT, "stages")
OUT = os.path.join(ROOT, "src", "stages.h")
MAXGAD = 12
NTILE = 32
N_RANKS = 8
N_RIVALS = 10
RANKWORD = ["TOWN", "CITY", "COUNTY", "COUNTRY", "U.S.", "WORLD", "EARTH", "UNIVERSE"]
TILE_KINDS = {"recover": "TK_RECOVER", "reset": "TK_RESET", "accel": "TK_ACCEL", "decel": "TK_DECEL", "hint": "TK_HINT",
              "stall": "TK_STALL", "drag": "TK_DRAG", "goal": "TK_GOAL"}
ASSET_RE = re.compile(r"^(?:[A-Z0-9]{1,6}\\)?[A-Z0-9]{1,8}\.[A-Z0-9]{1,3}$")
TEXT_CHARS = set("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 .,'!?-:/&+")


def cs(s):
    return '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def load(path):
    def fail(msg):
        raise ValueError("%s: %s" % (os.path.basename(path), msg))

    def isint(v):
        return isinstance(v, int) and not isinstance(v, bool)

    def text(what, s, n):
        if not isinstance(s, str) or not s or len(s) > n:
            fail("%s must be 1..%d characters: %r" % (what, n, s))
        bad = [c for c in s if c not in TEXT_CHARS]
        if bad:
            fail("%s has characters the 5x7 block font cannot draw: %r in %r" % (what, bad, s))

    def asset(what, s):
        if not isinstance(s, str) or not ASSET_RE.match(s):
            fail("%s must be an 8.3 uppercase CD file name (optional FOLDER\\ prefix): %r" % (what, s))

    try:
        st = json.load(open(path))
    except Exception as e:
        fail("bad JSON: %s" % e)
    for k in ("id", "title", "sub", "blurb", "track", "loop", "assets", "props", "supply", "tricks", "tiles", "intruder", "ranks", "rivals"):
        if k not in st:
            fail("missing field %r" % k)
    if not isint(st["id"]) or st["id"] < 1:
        fail("id must be a positive integer")
    if st["track"] != "T%d" % st["id"]:
        fail('track must be "T%d" to match the stage id' % st["id"])
    text("title", st["title"], 28)
    text("sub", st["sub"], 40)
    if not isinstance(st["blurb"], list) or len(st["blurb"]) != 2:
        fail("blurb must be two lines")
    for i, line in enumerate(st["blurb"]):
        text("blurb line %d" % (i + 1), line, 50)
    lp = st["loop"]
    if not isinstance(lp, dict) or lp.get("kind") not in ("rounded_rect", "waypoints"):
        fail("loop.kind must be rounded_rect or waypoints")
    if lp["kind"] == "rounded_rect":
        r = lp.get("rect")
        if not (isinstance(r, list) and len(r) == 4 and all(isint(v) for v in r)) or not isint(lp.get("r")) or lp["r"] <= 0:
            fail("rounded_rect loop needs rect [x0, z0, x1, z1] and a positive radius r")
        if not isint(lp.get("start_x", 0)):
            fail("loop.start_x must be an integer")
    else:
        pts = lp.get("points")
        if not (isinstance(pts, list) and len(pts) >= 3 and all(isinstance(p, list) and len(p) == 2 for p in pts)):
            fail("waypoints loop needs at least 3 [x, z] points")
    if "rotate_to" in lp and not (isinstance(lp["rotate_to"], list) and len(lp["rotate_to"]) == 2):
        fail("loop.rotate_to must be [x, z]")
    if "lane" in lp and not (isint(lp["lane"]) and 0 < lp["lane"] <= 380):
        fail("loop.lane (the half width Dom can steer to either side of the centre line) must be 1..380")
    if "fillet" in lp and not (isint(lp["fillet"]) and 0 < lp["fillet"] <= 2000):
        fail("loop.fillet (corner radius in world units, waypoint loops only) must be 1..2000")
    h = lp.get("heights", {"mode": "none"})
    if not isinstance(h, dict) or h.get("mode") not in ("none", "knots", "list", "const"):
        fail("loop.heights.mode must be none, knots, list or const")
    if h["mode"] == "knots" and not (isinstance(h.get("knots"), list) and len(h["knots"]) >= 2):
        fail("heights.knots needs at least two [s, y] entries")
    if h["mode"] == "list" and not (isinstance(h.get("values"), list) and h["values"]):
        fail("heights.values must be a non-empty list")
    if h["mode"] == "const" and not isint(h.get("y")):
        fail("heights.y must be an integer")
    a = st["assets"]
    for k in ("floor", "props", "tex", "y256", "y256_x", "char_x", "char_y", "char_tp", "pal"):
        if k not in a:
            fail("assets.%s is missing" % k)
    asset("assets.floor", a["floor"]); asset("assets.props", a["props"]); asset("assets.y256", a["y256"]); asset("assets.pal", a["pal"])
    if not (isinstance(a["tex"], list) and 1 <= len(a["tex"]) <= 5):
        fail("assets.tex must list 1..5 texture pages")
    for i, t in enumerate(a["tex"]):
        asset("assets.tex[%d]" % i, t)
    for k in ("y256_x", "char_x", "char_y", "char_tp"):
        if not isint(a[k]):
            fail("assets.%s must be an integer" % k)
    p = st["props"]
    for k in ("domino", "pad", "side", "dom_dy"):
        if k not in p or not isint(p[k]):
            fail("props.%s must be an integer" % k)
    if p["domino"] < 0 or p["pad"] < 0:
        fail("prop indices cannot be negative")
    if not isint(st["supply"]) or not (1 <= st["supply"] <= 255):
        fail("supply must be 1..255 dominoes")
    tr = st["tricks"]
    if not (isinstance(tr, list) and 1 <= len(tr) <= MAXGAD):
        fail("tricks must list 1..%d switches" % MAXGAD)
    names = set()
    for i, t in enumerate(tr):
        tag = "trick %d" % (i + 1)
        if not isinstance(t, dict):
            fail("%s is not an object" % tag)
        text(tag + " name", t.get("name"), 16)
        if t["name"] in names:
            fail("%s name %r is used twice" % (tag, t["name"]))
        names.add(t["name"])
        for k in ("s", "lat", "prop"):
            if not isint(t.get(k)):
                fail("%s.%s must be an integer" % (tag, k))
        if t["prop"] < 0 or t["prop"] > 255:
            fail("%s.prop must be 0..255" % tag)
        if not isint(t.get("refund")) or not (0 <= t["refund"] <= 255):
            fail("%s.refund must be 0..255 dominoes" % tag)
        if not isinstance(t.get("required"), bool):
            fail("%s.required must be true or false" % tag)
    need = sum(1 for t in tr if t["required"])
    if need == 0:
        fail("at least one trick must be required to clear the stage")
    tl = st["tiles"]
    if not (isinstance(tl, list) and 1 <= len(tl) <= NTILE):
        fail("tiles must list 1..%d floor tiles" % NTILE)
    for i, t in enumerate(tl):
        tag = "tile %d" % (i + 1)
        if not isinstance(t, dict) or t.get("kind") not in TILE_KINDS:
            fail("%s.kind must be one of %s" % (tag, ", ".join(TILE_KINDS)))
        for k in ("s", "lat"):
            if not isint(t.get(k)):
                fail("%s.%s must be an integer" % (tag, k))
    if sum(1 for t in tl if t["kind"] == "hint") > 1:
        fail("at most one hint tile a stage")
    ob = st["intruder"]
    for k in ("lo", "hi", "lat"):
        if not isinstance(ob, dict) or not isint(ob.get(k)):
            fail("intruder.%s must be an integer" % k)
    if ob["hi"] <= ob["lo"]:
        fail("intruder.hi must be greater than intruder.lo")
    if (ob["hi"] - ob["lo"]) % 100 != 0:
        fail("intruder.hi - intruder.lo must be a multiple of 100 (100-unit waypoints)")
    sc = st.get("scenery", [])
    if not isinstance(sc, list) or len(sc) > 128:
        fail("scenery must be a list of at most 128 static props")
    for i, p in enumerate(sc):
        tag = "scenery %d" % (i + 1)
        if not isinstance(p, dict):
            fail("%s is not an object" % tag)
        for k in ("x", "y", "z", "model", "angle"):
            if not isint(p.get(k)):
                fail("%s.%s must be an integer" % (tag, k))
        if not (0 <= p["model"] <= 255):
            fail("%s.model must be 0..255" % tag)
        if not (0 <= p["angle"] <= 359):
            fail("%s.angle must be 0..359 degrees" % tag)
        if "variant" in p and not (isint(p["variant"]) and 0 <= p["variant"] <= 255):
            fail("%s.variant must be 0..255" % tag)
    st["_scenery"] = sc
    rk = st["ranks"]
    if not (isinstance(rk, list) and len(rk) == N_RANKS and all(isint(v) and v > 0 for v in rk)):
        fail("ranks must be %d positive integers" % N_RANKS)
    if any(rk[i] >= rk[i + 1] for i in range(N_RANKS - 1)):
        fail("ranks must rise from TOWN to UNIVERSE")
    rv = st["rivals"]
    if not (isinstance(rv, list) and len(rv) == N_RIVALS):
        fail("rivals must list exactly %d entries" % N_RIVALS)
    for i, r in enumerate(rv):
        if not isinstance(r, dict):
            fail("rival %d is not an object" % (i + 1))
        text("rival %d name" % (i + 1), r.get("name"), 10)
        if not isint(r.get("score")) or r["score"] < 0:
            fail("rival %d score must be a non-negative integer" % (i + 1))
    if any(rv[i]["score"] < rv[i + 1]["score"] for i in range(N_RIVALS - 1)):
        fail("rival scores must be in descending order")
    st["_need"] = need
    return st


def emit(stages):
    L = []; A = L.append
    A("/* GENERATED by tools/stage_data.py from stages/stage*.json - edit the JSON files, not this file. */")
    A("#ifndef NR_STAGES_H")
    A("#define NR_STAGES_H")
    A("#define NSTAGE %d" % len(stages))
    A("#define MAXGAD %d" % MAXGAD)
    A("#define NTILE %d" % NTILE)
    A("")
    A("/* the ROM's rank names (0x80073440) and its %d x %d score thresholds (0x800734C4), from the stage JSON */" % (len(stages), N_RANKS))
    A("static const char *const RANKWORD[%d] = {%s};" % (N_RANKS, ", ".join(cs(w) for w in RANKWORD)))
    A("static const int RANK_THR[NSTAGE][%d] = {" % N_RANKS)
    for st in stages:
        A("    {%s}," % ", ".join(str(v) for v in st["ranks"]))
    A("};")
    A("/* each stage's 10 default rivals (names and scores; stage 1 shows the original's first six names) */")
    A("static const char *const RIVAL_NAME[NSTAGE][%d] = {" % N_RIVALS)
    for st in stages:
        A("    {%s}," % ", ".join(cs(r["name"]) for r in st["rivals"]))
    A("};")
    A("static const int RIVAL_SCORE[NSTAGE][%d] = {" % N_RIVALS)
    for st in stages:
        A("    {%s}," % ", ".join(str(r["score"]) for r in st["rivals"]))
    A("};")
    A("/* the course intruder (the original's \"jama\" obstacle): one per stage: patrol ends lo..hi on the course")
    A(" * (100-unit waypoints), lane lat */")
    A("typedef struct { int lo, hi, lat; } obs_def_t;")
    A("static const obs_def_t OBS[NSTAGE] = {")
    A("    " + ",\n    ".join("{%d, %d, %d}" % (st["intruder"]["lo"], st["intruder"]["hi"], st["intruder"]["lat"]) for st in stages))
    A("};")
    A("/* static stage scenery (scen_t is in main.c): the stage overlay's prop list as world x, y, z, yaw and model.")
    A(" * The overlay prop list is in the original's Y-down world space (RAISED things are negative there: the stage 1")
    A(" * chessboard pieces sit at y -50, the right-hand board row is lowered by 100 and its props are at y +100); the")
    A(" * engine is Y-up, so the emitted y is the negated overlay value. */")
    for i, st in enumerate(stages):
        n = i + 1
        A("")
        A("/* stage %d: %s */" % (n, st["title"]))
        sc = st.get("_scenery") or []
        if sc:
            rows = ["{%d, %d, %d, %d, %d, %d}" % (p["x"], -p["y"], p["z"], (p["angle"] * 4096 // 360) & 4095, p["model"], p.get("variant", 0)) for p in sc]
            A("static const scen_t ST%d_SCEN[] = {" % n)
            A("    " + ",\n    ".join(", ".join(rows[j:j + 2]) for j in range(0, len(rows), 2)))
            A("};")
        rows = ["{%s, %d, %d, %d, %d, %d}" % (cs(t["name"]), t["s"], t["lat"], t["prop"], t["refund"], 1 if t["required"] else 0) for t in st["tricks"]]
        A("static const gad_t ST%d_GAD[] = {" % n)
        A("    " + ",\n    ".join(", ".join(rows[j:j + 2]) for j in range(0, len(rows), 2)))
        A("};")
        rows = ["{%d, %d, %s}" % (t["s"], t["lat"], TILE_KINDS[t["kind"]]) for t in st["tiles"]]
        A("static const tile_t ST%d_TILE[%d] = {" % (n, len(st["tiles"])))
        A("    " + ",\n    ".join(", ".join(rows[j:j + 3]) for j in range(0, len(rows), 3)))
        A("};")
    A("")
    A("/* the stage table: card text, course arrays (tracks.h), CD asset files, props and switches */")
    A("static const stage_t STAGES[NSTAGE] = {")
    for i, st in enumerate(stages):
        n = i + 1
        a = st["assets"]; p = st["props"]; tr = st["track"]
        ty = "0" if st["loop"].get("heights", {"mode": "none"})["mode"] == "none" else tr + "_Y"
        if "\\" in a["floor"] and i > 0 and "\\" not in stages[i - 1]["assets"]["floor"]:
            A("    /* stages %d-: their assets sit in the disc folder(s) (the disc root directory is full with stages 1-3) */" % n)
        A("    { %s, %s," % (cs(st["title"]), cs(st["sub"])))
        A("      %s, %s," % (cs(st["blurb"][0]), cs(st["blurb"][1])))
        A("      %s_X, %s_Z, %s_A, %s, %s_NS, %s_LEN, %s, %s," % (tr, tr, tr, ty, tr, tr, cs(a["floor"]), cs(a["props"])))
        A("      { %s }, %d, %s, %d, %d, %d, %d, %s," % (", ".join(cs(t) for t in a["tex"]), len(a["tex"]), cs(a["y256"]), a["y256_x"], a["char_x"], a["char_y"], a["char_tp"], cs(a["pal"])))
        sc = st.get("_scenery") or []
        lane = st["loop"].get("lane", 380)
        A("      ST%d_GAD, ST%d_TILE, %d, %d, %d, %d, %d, %d, %d, %d, %s, %d, %d }," % (n, n, len(st["tricks"]), len(st["tiles"]), st["_need"], p["domino"], p["pad"], p["side"], st["supply"], p["dom_dy"], ("ST%d_SCEN" % n) if sc else "0", len(sc), lane))
    A("};")
    A("#endif")
    return "\n".join(L) + "\n"


def main():
    files = sorted(glob.glob(os.path.join(STAGES_DIR, "stage*.json")))
    if not files:
        sys.exit("no stage JSON files in %s" % STAGES_DIR)
    stages = []
    ids = []
    try:
        for path in files:
            st = load(path)
            stages.append(st); ids.append(st["id"])
    except ValueError as e:
        sys.exit("stage data error: %s" % e)
    if ids != list(range(1, len(ids) + 1)):
        sys.exit("stage ids must be 1..%d in order, found %s" % (len(ids), ids))
    out = emit(stages)
    old = open(OUT).read() if os.path.exists(OUT) else None
    if "--check" in sys.argv:
        if old != out:
            print("src/stages.h is out of date: run python3 tools/stage_data.py")
            sys.exit(1)
        print("stages.h matches %d stage JSON files (%d switches, %d optional)" % (
            len(stages), sum(len(s["tricks"]) for s in stages), sum(len(s["tricks"]) - s["_need"] for s in stages)))
        return
    open(OUT, "w").write(out)
    print("wrote src/stages.h: %d stages, switches %s, need %s" % (
        len(stages), "/".join(str(len(s["tricks"])) for s in stages), "/".join(str(s["_need"]) for s in stages)))


if __name__ == "__main__":
    main()
