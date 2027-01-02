#!/usr/bin/env python3
"""Validate stages/stage*.json and write src/stages.h (switch tables, floor tiles, scenery, stage table).

A stage is either one course (loop/tricks/tiles/intruder at the top level) or several parts played in order
(stage 6: "parts": [{loop, tricks, tiles, intruder}, ...]).  Each part has its own course (tracks.h), its own
switches, floor tiles and intruder; a part may also list "branches": alternate routes that leave the main loop
at a fork and rejoin it later (see tools/make_track.py).  Switches and floor tiles of a branch sit in the part's
tables with a route number (0 = main loop, 1.. = branch 1..), and br_t holds the branch track and fork/join.
The stage table links its parts and keeps part 0 in the old flat fields.
"""
import glob, json, os, re, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)
STAGES_DIR = os.path.join(ROOT, "stages")
OUT = os.path.join(ROOT, "src", "stages.h")
sys.path.insert(0, HERE)
import make_track
MAXGAD = 12
MAXBR = 4
NTILE = 32
N_RANKS = 8
N_RIVALS = 10
RANKWORD = ["TOWN", "CITY", "COUNTY", "COUNTRY", "U.S.", "WORLD", "EARTH", "UNIVERSE"]
TILE_KINDS = {"recover": "TK_RECOVER", "reset": "TK_RESET", "accel": "TK_ACCEL", "decel": "TK_DECEL", "hint": "TK_HINT",
              "stall": "TK_STALL", "drag": "TK_DRAG", "goal": "TK_GOAL",
              "jump": "TK_JUMP", "drop": "TK_DROP", "drain": "TK_DRAIN"}
# how a trick switch's gadget reacts in its cutscene (src/main.c): hop, topple, spin, slide along the course,
# burst of sparks, rise and drop back, or swing/wobble.  The cutscene then knocks the next marked row down.
FX_KINDS = ["hop", "topple", "spin", "slide", "burst", "rise", "swing", "shake", "flip", "press", "roll", "pour"]
FX_ENUM = {k: "FX_" + k.upper() for k in FX_KINDS}
# a trick's own score value (points x the chain link it fires on)
TRICK_VALUES = [100, 120, 150, 200, 250]
# the sequel's own rule for a stage (or a stage part), src/main.c: a freezer cold lane, a lift shelf, a kitchen
# spill (slippery steering), a mirrored arcade screen, the boardwalk high tide, the station timetable, the factory
# conveyor and the play-room toy volley.  Spatial rules use s/len along the main loop; timed rules use len as the
# period in frames (0 = the engine's own fixed period, mirror).
RULE_KINDS = {"freezer": "RULE_FREEZER", "lift": "RULE_LIFT", "spill": "RULE_SPILL", "mirror": "RULE_MIRROR",
              "tide": "RULE_TIDE", "timetable": "RULE_TIMETABLE", "conveyor": "RULE_CONVEYOR", "playroom": "RULE_PLAYROOM"}
RULE_SPATIAL = ("freezer", "lift", "spill", "conveyor")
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

    def check_loop(lp, what):
        if not isinstance(lp, dict) or lp.get("kind") not in ("rounded_rect", "waypoints"):
            fail("%s loop.kind must be rounded_rect or waypoints" % what)
        if lp["kind"] == "rounded_rect":
            r = lp.get("rect")
            if not (isinstance(r, list) and len(r) == 4 and all(isint(v) for v in r)) or not isint(lp.get("r")) or lp["r"] <= 0:
                fail("%s rounded_rect loop needs rect [x0, z0, x1, z1] and a positive radius r" % what)
            if not isint(lp.get("start_x", 0)):
                fail("%s loop.start_x must be an integer" % what)
        else:
            pts = lp.get("points")
            if not (isinstance(pts, list) and len(pts) >= 3):
                fail("%s waypoints loop needs at least three [x, z] points" % what)
            for i, q in enumerate(pts):
                if not (isinstance(q, list) and len(q) == 2 and all(isint(v) for v in q)):
                    fail("%s loop point %d must be [x, z] integers" % (what, i + 1))
            if "fillet" in lp and not (isint(lp["fillet"]) and lp["fillet"] >= 0):
                fail("%s loop.fillet must be a non-negative integer" % what)
        if "rotate_to" in lp and not (isinstance(lp["rotate_to"], list) and len(lp["rotate_to"]) == 2 and all(isint(v) for v in lp["rotate_to"])):
            fail("%s loop.rotate_to must be [x, z] integers" % what)
        if "lane" in lp and not (isint(lp["lane"]) and 0 < lp["lane"] <= 380):
            fail("%s loop.lane must be 1..380" % what)
        h = lp.get("heights", {"mode": "none"})
        hk = h.get("mode") if isinstance(h, dict) else None
        if hk == "knots":
            ks = h.get("knots")
            if not (isinstance(ks, list) and len(ks) >= 2 and all(isinstance(q, list) and len(q) == 2 and all(isint(v) for v in q) for q in ks)):
                fail("%s heights.knots must be [[s, y], ...]" % what)
        elif hk == "list":
            if not (isinstance(h.get("values"), list) and all(isint(v) for v in h["values"])):
                fail("%s heights.values must be a list of integers" % what)
        elif hk == "const":
            if not isint(h.get("y")):
                fail("%s heights.y must be an integer" % what)
        elif hk != "none":
            fail("%s heights.mode must be none, knots, list or const" % what)

    def check_part(p, tag):
        def pfail(msg):
            fail("%s: %s" % (tag, msg) if tag else msg)

        for k in ("loop", "tricks", "tiles", "intruder"):
            if k not in p:
                pfail("missing field %r" % k)
        check_loop(p["loop"], tag)
        names = set()

        def check_tricks(tr, what, allow_empty):
            if not isinstance(tr, list) or (not allow_empty and len(tr) < 1) or len(tr) > MAXGAD:
                pfail("%s must list %s1..%d switches" % (what, "" if not allow_empty else "", MAXGAD))
            for i, t in enumerate(tr):
                tg = "%s %d" % (what, i + 1)
                if not isinstance(t, dict):
                    pfail("%s is not an object" % tg)
                text(tg + " name", t.get("name"), 16)
                if t["name"] in names:
                    pfail("%s name %r is used twice" % (tg, t["name"]))
                names.add(t["name"])
                for k in ("s", "lat", "prop"):
                    if not isint(t.get(k)):
                        pfail("%s.%s must be an integer" % (tg, k))
                if t["prop"] < 0 or t["prop"] > 255:
                    pfail("%s.prop must be 0..255" % tg)
                if not isint(t.get("refund")) or not (0 <= t["refund"] <= 255):
                    pfail("%s.refund must be 0..255 dominoes" % tg)
                if t.get("val") not in TRICK_VALUES:
                    pfail("%s.val must be one of %s" % (tg, ", ".join(str(v) for v in TRICK_VALUES)))
                for k in ("fa", "fb"):
                    if k in t and not (isint(t[k]) and 0 <= t[k] <= 4000):
                        pfail("%s.%s must be 0..4000" % (tg, k))
                if not isinstance(t.get("required"), bool):
                    pfail("%s.required must be true or false" % tg)
                if "fx" in t and t["fx"] not in FX_KINDS:
                    pfail("%s.fx must be one of %s" % (tg, ", ".join(FX_KINDS)))
                if "icon" in t:
                    ic = t["icon"]
                    if not (isinstance(ic, list) and len(ic) == 6 and all(isint(v) for v in ic)):
                        pfail("%s.icon must be 6 integers [tsb, clut, u0, v0, u1, v1]" % tg)
                    if not (0 <= ic[0] <= 31 and 0 <= ic[1] <= 65535 and all(0 <= v <= 255 for v in ic[2:])):
                        pfail("%s.icon values out of range" % tg)
            return sum(1 for t in tr if t["required"])

        def check_tiles(tl, what, allow_empty):
            if not isinstance(tl, list) or (not allow_empty and len(tl) < 1) or len(tl) > NTILE:
                pfail("%s must list %d..%d floor tiles" % (what, 0 if allow_empty else 1, NTILE))
            for i, t in enumerate(tl):
                tg = "%s %d" % (what, i + 1)
                if not isinstance(t, dict) or t.get("kind") not in TILE_KINDS:
                    pfail("%s.kind must be one of %s" % (tg, ", ".join(TILE_KINDS)))
                for k in ("s", "lat"):
                    if not isint(t.get(k)):
                        pfail("%s.%s must be an integer" % (tg, k))
                for k in ("to_s", "to_lat"):
                    if k in t and not isint(t[k]):
                        pfail("%s.%s must be an integer" % (tg, k))
                if t["kind"] == "jump" and ("to_s" not in t or "to_lat" not in t):
                    pfail("%s jump tile needs to_s and to_lat" % tg)
                if t["kind"] == "drop" and "to_s" not in t:
                    pfail("%s drop tile needs to_s" % tg)
                if t["kind"] == "drain" and "to_lat" not in t:
                    pfail("%s drain tile needs to_lat" % tg)
            return sum(1 for t in tl if t["kind"] == "hint")

        tr = p["tricks"]; tl = p["tiles"]
        need = check_tricks(tr, "trick", False)
        hints = check_tiles(tl, "tile", True)
        ob = p["intruder"]
        for k in ("lo", "hi", "lat"):
            if not isinstance(ob, dict) or not isint(ob.get(k)):
                pfail("intruder.%s must be an integer" % k)
        if ob["hi"] <= ob["lo"]:
            pfail("intruder.hi must be greater than intruder.lo")
        if (ob["hi"] - ob["lo"]) % 100 != 0:
            pfail("intruder.hi - intruder.lo must be a multiple of 100 (100-unit waypoints)")
        brs = p.get("branches", [])
        if not isinstance(brs, list) or len(brs) > MAXBR:
            pfail("branches must list 0..%d branches" % MAXBR)
        # main geometry (also checks trick/tile s and the intruder against the loop length)
        main_pts, _ = make_track.build(path, p)
        if "camera" in p:
            cam = p["camera"]
            if not (isinstance(cam, list) and 2 <= len(cam) <= 64):
                pfail("camera must list 2..64 anchors [s, back, height, pitch, yaw, side]")
            else:
                ll = len(main_pts) * make_track.STEP
                last = -1
                for ci, a in enumerate(cam):
                    if not (isinstance(a, list) and len(a) == 6 and all(isint(v) for v in a)):
                        pfail("camera anchor %d must be 6 integers [s, back, height, pitch, yaw, side]" % (ci + 1))
                        continue
                    c_s, c_back, c_h, c_pitch, c_yaw, c_side = a
                    if not (0 <= c_s < ll):
                        pfail("camera anchor %d s=%d is off the %d unit loop" % (ci + 1, c_s, ll))
                    if not (200 <= c_back <= 1200):
                        pfail("camera anchor %d back must be 200..1200" % (ci + 1))
                    if not (120 <= c_h <= 1200):
                        pfail("camera anchor %d height must be 120..1200" % (ci + 1))
                    if not (0 <= c_pitch <= 70):
                        pfail("camera anchor %d pitch must be 0..70 degrees" % (ci + 1))
                    if not (-45 <= c_yaw <= 45):
                        pfail("camera anchor %d yaw must be -45..45 degrees" % (ci + 1))
                    if not (-200 <= c_side <= 220):
                        pfail("camera anchor %d side must be -200..220" % (ci + 1))
                    if c_s <= last:
                        pfail("camera anchors must be in rising s order")
                    last = c_s
        all_tricks = [dict(t, _route=0) for t in tr]
        all_tiles = [dict(t, _route=0) for t in tl]
        br_out = []
        for k, br in enumerate(brs):
            btag = "branch %d" % (k + 1)
            if not isinstance(br, dict):
                pfail("%s is not an object" % btag)
            pts = br.get("points")
            if not (isinstance(pts, list) and len(pts) >= 2):
                pfail("%s needs points [[x, z], ...] from the fork to the join" % btag)
            for i, q in enumerate(pts):
                if not (isinstance(q, list) and len(q) == 2 and all(isint(v) for v in q)):
                    pfail("%s point %d must be [x, z] integers" % (btag, i + 1))
            if br.get("side") not in (1, -1):
                pfail("%s.side must be 1 (left lane) or -1 (right lane)" % btag)
            if "fillet" in br and not (isint(br["fillet"]) and br["fillet"] >= 0):
                pfail("%s.fillet must be a non-negative integer" % btag)
            check_loop_heights_only(br, btag)
            btr = br.get("tricks", []); btl = br.get("tiles", [])
            need += check_tricks(btr, btag + " trick", True)
            hints += check_tiles(btl, btag + " tile", True)
            if len(all_tricks) + len(btr) > MAXGAD:
                pfail("the part has more than %d switches (main + branches)" % MAXGAD)
            if len(all_tiles) + len(btl) > NTILE:
                pfail("the part has more than %d floor tiles (main + branches)" % NTILE)
            try:
                info = make_track.build_branch(main_pts, br, "%s: %s" % (os.path.basename(path), btag))
            except ValueError as e:
                fail(str(e))
            br_out.append({"_fork_s": info["fork_s"], "_join_s": info["join_s"], "_side": br["side"],
                           "_gad0": len(all_tricks), "_ngad": len(btr),
                           "_tile0": len(all_tiles), "_ntile": len(btl), "_ty": info["y"] is not None})
            all_tricks += [dict(t, _route=k + 1) for t in btr]
            all_tiles += [dict(t, _route=k + 1) for t in btl]
        if need == 0:
            pfail("at least one trick must be required to clear the stage")
        if hints > 4:
            pfail("at most four hint tiles a part")
        if "rule" in p:
            rl = p["rule"]
            if not isinstance(rl, dict) or rl.get("kind") not in RULE_KINDS:
                pfail("rule.kind must be one of %s" % ", ".join(RULE_KINDS))
            else:
                if not isint(rl.get("s", 0)) or not isint(rl.get("len")):
                    pfail("rule needs integer s and len")
                elif rl["kind"] in RULE_SPATIAL:
                    ll = len(main_pts) * make_track.STEP
                    if rl["len"] < 100 or rl.get("s", 0) < 0 or rl.get("s", 0) + rl["len"] > ll:
                        pfail("rule s/len must sit on the %d unit main loop with len >= 100" % ll)
                elif rl["kind"] != "mirror" and rl["len"] < 60:
                    pfail("rule.len is the timer period in frames and must be 60 or more")
        if len(all_tricks) > MAXGAD:
            pfail("the part has more than %d switches" % MAXGAD)
        p["_tricks"] = all_tricks
        p["_tiles"] = all_tiles
        p["_br"] = br_out
        p["_need"] = need

    def check_loop_heights_only(br, btag):
        h = br.get("heights", {"mode": "none"})
        hk = h.get("mode") if isinstance(h, dict) else None
        if hk == "knots":
            ks = h.get("knots")
            if not (isinstance(ks, list) and len(ks) >= 2 and all(isinstance(q, list) and len(q) == 2 and all(isint(v) for v in q) for q in ks)):
                fail("%s: heights.knots must be [[s, y], ...]" % btag)
        elif hk == "list":
            if not (isinstance(h.get("values"), list) and all(isint(v) for v in h["values"])):
                fail("%s: heights.values must be a list of integers" % btag)
        elif hk == "const":
            if not isint(h.get("y")):
                fail("%s: heights.y must be an integer" % btag)
        elif hk != "none":
            fail("%s: heights.mode must be none, knots, list or const" % btag)

    try:
        st = json.load(open(path))
    except Exception as e:
        fail("bad JSON: %s" % e)
    for k in ("id", "title", "sub", "blurb", "track", "assets", "props", "supply", "ranks", "rivals"):
        if k not in st:
            fail("missing field %r" % k)
    if not isint(st["id"]) or st["id"] < 1:
        fail("id must be a positive integer")
    if st["track"] != "T%d" % st["id"]:
        fail('track must be "T%d" to match the stage id' % st["id"])
    if "demo" in st and not isinstance(st["demo"], bool):
        fail("demo must be true (this stage plays in the title attract demo) or false")
    if "music" in st and st["music"] != 0 and not (isint(st["music"]) and 2 <= st["music"] <= 8):
        fail("music must be 0 (engine default) or a CD track number 2..8 (the owner's seven songs)")
    text("title", st["title"], 28)
    text("sub", st["sub"], 40)
    if "story" in st:
        if not isinstance(st["story"], str) or len(st["story"]) > 50:
            fail("story must be one line of at most 50 characters")
        bad = [c for c in st["story"] if c not in TEXT_CHARS]
        if bad:
            fail("story has characters the block font cannot draw: %r" % bad)
    if not isinstance(st["blurb"], list) or len(st["blurb"]) != 2:
        fail("blurb must be two lines")
    for i, line in enumerate(st["blurb"]):
        text("blurb line %d" % (i + 1), line, 50)
    if "parts" in st:
        for k in ("loop", "tricks", "tiles", "intruder", "branches", "camera"):
            if k in st:
                fail("%r must live inside parts when the stage has parts" % k)
        parts = st["parts"]
        if not (isinstance(parts, list) and 1 <= len(parts) <= 3):
            fail("parts must list 1..3 parts")
        for i, p in enumerate(parts):
            if not isinstance(p, dict):
                fail("part %d is not an object" % (i + 1))
            check_part(p, "part %d" % (i + 1))
        st["_parts"] = parts
        st["loop"], st["tricks"], st["tiles"], st["intruder"] = (parts[0][k] for k in ("loop", "tricks", "tiles", "intruder"))
    else:
        for k in ("loop", "tricks", "tiles", "intruder"):
            if k not in st:
                fail("missing field %r" % k)
        check_part(st, "")
        st["_parts"] = [st]
    st["_need"] = st["_parts"][0]["_need"]
    a = st["assets"]
    if not isinstance(a, dict):
        fail("assets must be an object")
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
    if not isint(st["supply"]) or not (1 <= st["supply"] <= 500):
        fail("supply must be 1..500 dominoes")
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
    return st


def track_name(st, j):
    return st["track"] if len(st["_parts"]) == 1 else st["track"] + chr(65 + j)


def branch_name(st, j, k):
    return track_name(st, j) + "B" + str(k)


def emit(stages):
    L = []; A = L.append
    A("/* GENERATED by tools/stage_data.py from stages/stage*.json - edit the JSON files, not this file. */")
    A("#ifndef NR_STAGES_H")
    A("#define NR_STAGES_H")
    A("#define NSTAGE %d" % len(stages))
    A("#define MAXGAD %d" % MAXGAD)
    A("#define MAXBR %d" % MAXBR)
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
    A("/* the course intruder (the original's \"jama\" obstacle), part 0 of each stage: patrol ends lo..hi on the")
    A(" * course (100-unit waypoints), lane lat.  Multi-part stages keep the patrol of every part in part_t.obs. */")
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
        for j, part in enumerate(st["_parts"]):
            rows = ["{%s, %d, %d, %d, %d, %d, %d, %s, %d, %d, %d, %s}" % (cs(t["name"]), t["s"], t["lat"], t["prop"], t["refund"], 1 if t["required"] else 0, t["_route"], FX_ENUM.get(t.get("fx", "hop"), "FX_HOP"), t.get("val", 150), t.get("fa", 0), t.get("fb", 0), ", ".join(str(v) for v in t.get("icon", [0, 0, 0, 0, 0, 0]))) for t in part["_tricks"]]
            A("static const gad_t ST%dP%d_GAD[] = {" % (n, j))
            A("    " + ",\n    ".join(", ".join(rows[k:k + 2]) for k in range(0, len(rows), 2)))
            A("};")
            rows = ["{%d, %d, %s, %d, %d, %d, 0}" % (t["s"], t["lat"], TILE_KINDS[t["kind"]], t["_route"],
                                                       t.get("to_s", 0), t.get("to_lat", 0)) for t in part["_tiles"]]
            A("static const tile_t ST%dP%d_TILE[%d] = {" % (n, j, len(part["_tiles"])))
            A("    " + ",\n    ".join(", ".join(rows[k:k + 3]) for k in range(0, len(rows), 3)))
            A("};")
            for k, b in enumerate(part["_br"]):
                bn = branch_name(st, j, k)
                ty = bn + "_Y" if b["_ty"] else "0"
                A("static const br_t ST%dP%d_BR%d[1] = {" % (n, j, k))
                A("    { %s_X, %s_Z, %s_A, %s, %s_NS, %s_LEN, %d, %d, %d, %d, %d, %d, %d, %s_C, %s_NC }," % (
                    bn, bn, bn, ty, bn, bn, b["_fork_s"], b["_join_s"], b["_side"],
                    b["_gad0"], b["_ngad"], b["_tile0"], b["_ntile"], bn, bn))
                A("};")
            if part["_br"]:
                A("static const br_t ST%dP%d_BR[%d] = {" % (n, j, len(part["_br"])))
                A("    " + ", ".join("ST%dP%d_BR%d[0]" % (n, j, k) for k in range(len(part["_br"]))))
                A("};")
            cam = part.get("camera") or []
            if cam:
                A("/* camera rail anchors: {s, back, height, pitch, yaw_offset, side} (see tools/gen_camera.py) */")
                A("static const short ST%dP%d_CAM[%d][6] = {" % (n, j, len(cam)))
                rows = ["{%d, %d, %d, %d, %d, %d}" % tuple(a) for a in cam]
                A("    " + ",\n    ".join(", ".join(rows[k:k + 3]) for k in range(0, len(rows), 3)))
                A("};")
        parts = st["_parts"]
        A("static const part_t ST%d_PARTS[%d] = {" % (n, len(parts)))
        for j, part in enumerate(parts):
            tr = track_name(st, j)
            ty = "0" if part["loop"].get("heights", {"mode": "none"})["mode"] == "none" else tr + "_Y"
            lane = part["loop"].get("lane", 380)
            ob = part["intruder"]
            brp = ("ST%dP%d_BR" % (n, j)) if part["_br"] else "0"
            camp = ("ST%dP%d_CAM" % (n, j)) if part.get("camera") else "0"
            rl = part.get("rule") or {"kind": "", "s": 0, "len": 0}
            A("    { %s_X, %s_Z, %s_A, %s, %s_NS, %s_LEN, ST%dP%d_GAD, ST%dP%d_TILE, %d, %d, %d, %d, {%d, %d, %d}, %s, %d, %s, %d, %s, %d, %d, %s_C, %s_NC }," % (
                tr, tr, tr, ty, tr, tr, n, j, n, j, len(part["_tricks"]), len(part["_tiles"]), part["_need"], lane,
                ob["lo"], ob["hi"], ob["lat"], brp, len(part["_br"]), camp, len(part.get("camera") or []),
                RULE_KINDS.get(rl["kind"], "RULE_NONE"), rl.get("s", 0), rl["len"], tr, tr))
        A("};")
    A("")
    A("/* the stage table: card text, course arrays (tracks.h), CD asset files, props and switches; the first part")
    A(" * also sits in the flat fields, the parts table holds every part in play order */")
    A("static const stage_t STAGES[NSTAGE] = {")
    for i, st in enumerate(stages):
        n = i + 1
        a = st["assets"]; p = st["props"]; tr = track_name(st, 0)
        ty = "0" if st["loop"].get("heights", {"mode": "none"})["mode"] == "none" else tr + "_Y"
        p0 = st["_parts"][0]
        if "\\" in a["floor"] and i > 0 and "\\" not in stages[i - 1]["assets"]["floor"]:
            A("    /* stages %d-: their assets sit in the disc folder(s) (the disc root directory is full with stages 1-3) */" % n)
        A("    { %s, %s," % (cs(st["title"]), cs(st["sub"])))
        A("      %s, %s, %s," % (cs(st["blurb"][0]), cs(st["blurb"][1]), cs(st.get("story", ""))))
        A("      %s_X, %s_Z, %s_A, %s, %s_NS, %s_LEN, %s, %s," % (tr, tr, tr, ty, tr, tr, cs(a["floor"]), cs(a["props"])))
        A("      { %s }, %d, %s, %d, %d, %d, %d, %s," % (", ".join(cs(t) for t in a["tex"]), len(a["tex"]), cs(a["y256"]), a["y256_x"], a["char_x"], a["char_y"], a["char_tp"], cs(a["pal"])))
        sc = st.get("_scenery") or []
        lane = st["loop"].get("lane", 380)
        A("      ST%dP0_GAD, ST%dP0_TILE, %d, %d, %d, %d, %d, %d, %d, %d, %s, %d, %d, ST%d_PARTS, %d, %d, %d }," % (
            n, n, len(p0["_tricks"]), len(p0["_tiles"]), p0["_need"], p["domino"], p["pad"], p["side"], st["supply"], p["dom_dy"],
            ("ST%d_SCEN" % n) if sc else "0", len(sc), lane, n, len(st["_parts"]), 0 if st.get("demo", True) is False else 1, st.get("music", 0)))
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
        print("stages.h matches %d stage JSON files (%d parts, %d switches, %d optional)" % (
            len(stages), sum(len(s["_parts"]) for s in stages), sum(len(s["_parts"][0]["_tricks"]) for s in stages),
            sum(len(s["_parts"][0]["_tricks"]) - s["_parts"][0]["_need"] for s in stages)))
        return
    open(OUT, "w").write(out)
    print("wrote src/stages.h: %d stages, switches %s, need %s, parts %s" % (
        len(stages), "/".join(str(len(s["_parts"][0]["_tricks"])) for s in stages), "/".join(str(s["_parts"][0]["_need"]) for s in stages),
        "/".join(str(len(s["_parts"])) for s in stages)))


if __name__ == "__main__":
    main()
