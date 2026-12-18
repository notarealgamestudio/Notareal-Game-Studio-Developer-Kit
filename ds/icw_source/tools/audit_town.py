#!/usr/bin/env python3
"""Check the town layout in source/town_data.h.

Things that went wrong in the town and this tool exists so they cannot come back quietly:

  * two buildings stood on the same ground (a quick mart and the lofts shared a footprint),
  * a door opened into the wall of the next building, so the door could never be reached,
  * a person spawned inside a building,
  * a NpcDef omitted .work, so the C default 0 pointed at the first building in the district,
  * a NpcDef omitted .pers, so everyone fell back to P_WARM and lost their personality.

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
ROOMS_C = os.path.join(HERE, "..", "source", "rooms.c")
WORLD_C = os.path.join(HERE, "..", "source", "world.c")
ICW_H = os.path.join(HERE, "..", "source", "icw.h")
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
                             r=v[5], g=v[6], b=v[7], face=int(fm.group(1)) if fm else 0, name=name.group(1), raw=body))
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
    """Every NpcDef must set .work explicitly, point at -1 or a real building in its district, and set a known .pers."""
    bad = 0
    checked = 0
    pers_checked = 0
    wtext = open(WORLD_C).read()
    em = re.search(r"enum \{ (P_[A-Z0-9_, ]+?)P_COUNT \}", wtext)
    valid_pers = set(re.findall(r"P_[A-Z]+", em.group(1))) if em else set()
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
            pm = re.search(r"\.pers = (P_[A-Z]+)", e)
            if not pm:
                print(f"  PERS     {name} in {dname} does not set .pers (C default 0 = P_WARM)")
                bad += 1
            elif pm.group(1) not in valid_pers:
                print(f"  PERS     {name} in {dname} has unknown .pers {pm.group(1)}")
                bad += 1
            else:
                pers_checked += 1
    print(f"{checked} NpcDefs set .work explicitly" if not bad else f"  {bad} NPC work/personality value(s) missing or out of range")
    if not bad:
        print(f"{pers_checked} NpcDefs set .pers explicitly")
    return bad


def audit_rooms(text, bld):
    """Check room ids, job tables and that every job has a sign and a shift in the rooms."""
    bad = 0
    rooms = open(ROOMS_C).read()
    world = open(WORLD_C).read()
    hdr = open(ICW_H).read()
    rm = re.search(r"static Room ROOMS\[(\d+)\]", rooms)
    nrooms = int(rm.group(1)) if rm else 0
    block = re.search(r"static Room ROOMS\[\d+\] = \{(.*?)\n\};", rooms, re.S)
    if not block or len(re.findall(r'(?m)^    \{ "', block.group(1))) != nrooms:
        print("  ROOMS    ROOMS[] size does not match its row count")
        bad += 1
    for bname, rows in sorted(bld.items()):
        for r in rows:
            am = re.search(r"K_ROOM,\s*(\d+)", r["raw"])
            if am and not 0 <= int(am.group(1)) < nrooms:
                print(f"  ROOM     {r['name']} opens room {am.group(1)} but only {nrooms} rooms exist")
                bad += 1
    em = re.search(r"enum \{ JOB_NONE = -1,(.*?)JOB_COUNT \};", hdr, re.S)
    jobs = re.findall(r"JOB_[A-Z0-9]+", em.group(1) if em else "")
    jobs = [j for j in jobs if j not in ("JOB_NONE", "JOB_COUNT")]
    if not em:
        print("  JOBS     cannot find the JOB_ enum in icw.h")
        bad += 1
    for arr, kind in (("JOB_NAME", "str"), ("JOB_PAY", "num"), ("JOB_ROOM", "num"), ("JOB_PERIOD", "num")):
        am = re.search(r"(?:const char \*const|const int) " + arr + r"\[JOB_COUNT\] = \{(.*?)\};", rooms, re.S)
        n = len(re.findall(r'"[^"]*"', am.group(1))) if (am and kind == "str") else len([x for x in (am.group(1) if am else "").split(",") if x.strip()])
        if n != len(jobs):
            print(f"  JOBS     {arr} has {n} entries but the enum has {len(jobs)} jobs")
            bad += 1
    signs, shifts = set(), set()
    for um in re.finditer(r"static const Use (U_[A-Z0-9]+)\[\] = \{(.*?)\n?\};", rooms, re.S):
        for jm in re.finditer(r"U_(JOB|SHIFT),\s*(JOB_[A-Z0-9]+)", um.group(2)):
            if jm.group(2) not in jobs or jm.group(2) == "JOB_NONE":
                print(f"  JOB      {um.group(1)} uses unknown job {jm.group(2)}")
                bad += 1
                continue
            (signs if jm.group(1) == "JOB" else shifts).add(jm.group(2))
    for j in jobs:
        if j not in signs:
            print(f"  JOB      {j} has no HELP WANTED sign in any room")
            bad += 1
        if j not in shifts:
            print(f"  JOB      {j} has no shift marker in any room")
            bad += 1
    hm = re.search(r"static const HomeDef HOMES\[HOME_COUNT\] = \{(.*?)\n\};", world, re.S)
    homes = re.findall(r'\{ "([^"]+)", (\d+), (\d+), (\d+) \}', hm.group(1) if hm else "")
    if len(homes) < 6:
        print(f"  HOMES    expected 6 rental homes, found {len(homes)}")
        bad += 1
    by_name = {n: (int(room), int(dep), int(rent)) for n, room, dep, rent in homes}
    for n, rows in bld.items():
        for r in rows:
            if r["name"] in by_name:
                want = 20 if by_name[r["name"]][0] == 29 else 16
                am = re.search(r"K_ROOM,\s*(\d+)", r["raw"])
                if not am or int(am.group(1)) != want:
                    print(f"  HOME     {r['name']} is listed in HOMES but its door is not K_ROOM {want}")
                    bad += 1
    known = {r["name"] for rows in bld.values() for r in rows if "K_ROOM" in r["raw"]}
    for n, (room, dep, rent) in by_name.items():
        if n not in known:
            print(f"  HOME     HOMES entry {n} has no K_ROOM building in the town")
            bad += 1
        if room not in (16, 29):
            print(f"  HOME     {n} points at room {room}, expected 16 (flat) or 29 (house)")
            bad += 1
        if dep <= 0 or rent <= 0:
            print(f"  HOME     {n} has a bad deposit/rent ({dep}/{rent})")
            bad += 1
    n_apt = sum(1 for room, _, _ in by_name.values() if room == 16)
    n_house = sum(1 for room, _, _ in by_name.values() if room == 29)
    print(f"{len(jobs)} jobs (each with a sign and a shift), {n_apt} apartments and {n_house} houses to rent" if not bad else "  rental/job check failed")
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
    bad += audit_rooms(text, bld)
    print(f"\n{'OK: every door has clear ground, every NpcDef sets .work and .pers and the room/job/home tables agree.' if not bad else str(bad) + ' layout problem(s).'}")
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
