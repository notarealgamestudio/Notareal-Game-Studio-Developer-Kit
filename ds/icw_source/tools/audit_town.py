#!/usr/bin/env python3
"""Check the town layout in source/town_data.h.

Things that went wrong in the town and this tool exists so they cannot come back quietly:

  * two buildings stood on the same ground (a quick mart and the lofts shared a footprint),
  * a door opened into the wall of the next building, so the door could never be reached,
  * a person spawned inside a building,
  * a NpcDef omitted .work, so the C default 0 pointed at the first building in the district.

The rules are the ones the game uses: blocked() treats a building as its rectangle grown by 0.4 m, and a
door stands 0.9 m in front of its wall. Run from ds/icw_source:

    python3 tools/audit_town.py

Exit code 0 means every building has clear ground at its door and nobody stands in a wall.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "..", "source", "town_data.h")
MARGIN = 0.4          # blocked(): a building blocks 0.4 m around its rectangle
DOOR_OFF = 0.9        # door_pos(): the mat is 0.9 m in front of the wall
CLEAR = 1.2           # this much free ground in front of a door, minimum


def parse(path):
    text = open(path).read()
    bld = {}
    for m in re.finditer(r"static const Bldg (B_[A-Z0-9]+)\[\] = \{(.*?)\n\};", text, re.S):
        rows = []
        for line in m.group(2).split("\n"):
            body = line.strip()
            if not body.startswith("{"):
                continue
            nums = re.findall(r"-?\d+\.?\d*f?", body.split('"')[0])
            name = re.search(r'"([^"]+)"', body)
            if len(nums) < 8 or not name:
                continue
            v = [float(n.rstrip("f")) for n in nums[:8]]
            # x0, z0, x1, z1, h, r, g, b then face after the name
            fm = re.search(r'"[^"]*",\s*[A-Z_0-9]+,\s*(\d)', body)
            rows.append(dict(x0=v[0], z0=v[1], x1=v[2], z1=v[3], h=v[4],
                             r=v[5], g=v[6], b=v[7], face=int(fm.group(1)) if fm else 0, name=name.group(1)))
        bld[m.group(1)] = rows
    npc = {}
    for m in re.finditer(r"static const NpcDef (N_[A-Z0-9]+)\[\] = \{(.*?)\n\};", text, re.S):
        rows = []
        for line in m.group(2).split("\n"):
            body = line.strip()
            if not body.startswith("{"):
                continue
            name = re.search(r'"([^"]+)"', body)
            nums = re.findall(r"(-?\d+\.?\d*f?)", body.split('"')[0])
            if len(nums) < 3 or not name:
                continue
            rows.append(dict(x=float(nums[1].rstrip("f")), z=float(nums[2].rstrip("f")), name=name.group(1)))
        npc[m.group(1)] = rows
    return bld, npc


def door(b):
    x = (b["x0"] + b["x1"]) / 2
    z = b["z1"] + DOOR_OFF if b["face"] == 0 else b["z0"] - DOOR_OFF
    return x, z


def blocked(x, z, bs):
    for b in bs:
        if b["x0"] - MARGIN < x < b["x1"] + MARGIN and b["z0"] - MARGIN < z < b["z1"] + MARGIN:
            return b["name"]
    return None


def audit_work(text, bld):
    """Every NpcDef must set .work explicitly and point at -1 or a real building in its district."""
    bad = 0
    checked = 0
    for m in re.finditer(r"static const NpcDef (N_[A-Z0-9]+)\[\] = \{(.*?)\n\};", text, re.S):
        dname, body = m.group(1), m.group(2)
        bname = "B_" + dname[2:]
        nb = len(bld.get(bname, []))
        starts = [mm.start() for mm in re.finditer(r"(?m)^    \{ ", body)]
        ends = starts[1:] + [len(body)]
        for st, en in zip(starts, ends):
            e = body[st:en]
            nm = re.search(r'\{ (?:\w+|\d+), [-\d.]+, [-\d.]+, "([^"]+)"', e)
            name = nm.group(1) if nm else "?"
            checked += 1
            wm = re.search(r"\.work = (-?\d+),", e)
            if not wm:
                print(f"  WORK     {name} in {dname} does not set .work (C default 0 = first building)")
                bad += 1
                continue
            work = int(wm.group(1))
            if work < -1 or work >= nb:
                print(f"  WORK     {name} in {dname} has .work = {work} (expected -1 or 0..{nb - 1})")
                bad += 1
    print(f"{checked} NpcDefs set .work explicitly" if not bad else f"  {bad} NPC work value(s) missing or out of range")
    return bad


def main():
    bld, npc = parse(SRC)
    text = open(SRC).read()
    bad = 0
    for d in sorted(bld):
        bs = bld[d]
        print(f"{d}: {len(bs)} buildings")
        for i, a in enumerate(bs):
            for j, b in enumerate(bs):
                if j <= i:
                    continue
                ox = min(a["x1"], b["x1"]) - max(a["x0"], b["x0"])
                oz = min(a["z1"], b["z1"]) - max(a["z0"], b["z0"])
                if ox > 0.01 and oz > 0.01:
                    print(f"  OVERLAP  {a['name']} and {b['name']} share {ox:.1f} x {oz:.1f} m")
                    bad += 1
            dx, dz = door(a)
            who = blocked(dx, dz, bs)
            if who:
                print(f"  DOOR     {a['name']}: the mat is inside {who}")
                bad += 1
                continue
            # count the clear standing room in front of the door (a 3 x 3 m fan)
            free = 0
            for k in range(-3, 4):
                for m in range(1, 5):
                    px = dx + k * 0.5
                    pz = dz + (m * 0.5 if a["face"] == 0 else -m * 0.5)
                    if not blocked(px, pz, bs):
                        free += 1
            if free < 6:
                print(f"  TIGHT    {a['name']}: only {free}/28 spots free in front of the door")
                bad += 1
        for n in npc.get(d.replace("B_", "N_"), []):
            who = blocked(n["x"], n["z"], bs)
            if who:
                print(f"  NPC      {n['name']} stands inside {who}")
                bad += 1
    bad += audit_work(text, bld)
    print(f"\n{'OK: every door has clear ground and every NpcDef sets .work.' if not bad else str(bad) + ' layout problem(s).'}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
