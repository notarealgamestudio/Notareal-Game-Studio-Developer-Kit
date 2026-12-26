#!/usr/bin/env python3
"""Decode a stage overlay STAGEnn.BIN of the original Mr. Domino from the owner's disc.

    python3 tools/overlay_dis.py <STAGE01.BIN> [--base 0x800C2000] [--switches] [--maps] [--props]
                                 [--anchors] [--tiles] [--world] [--cells] [--json out.json] [--check] [--selftest]
    python3 tools/overlay_dis.py --selftest         run the decoder on a synthetic overlay (no disc needed)

The overlays are MIPS code + data loaded at 0x800C2000 (file offset = VA - base).  The EXE calls the
overlay's init entry and the init registers the stage's tables with EXE helpers (arguments read from the
instruction stream before each jal, including its delay slot):

    0x80017424(work, switchTab, tileTab, count)      switch animation set: count x 8-byte (map, col, row, pad)
                                                     plus count u16 tile numbers
    0x80016714(mapCount, ptrTab, auxTab, widthTab)   the floor boards: mapCount maps, (w, h) at widthTab,
                                                     cell array pointers at ptrTab (32-bit cells: tile byte
                                                     at bits 0..7, clut 8..13, tpage 14..19, direction
                                                     bits 13..15 = 45 degrees)
    0x80018e64(posTab, idTab, variantTab, angTab, n) n props (8-byte x, y, z, pad) + model id/variant/angle
    0x80019080(posTab, idTab, count)                 count actors (8-byte x, y, z, pad) + id
    0x80014ec8(startPos, map, col, row)              start position and its floor map cell
    0x8002cc50(settings)                             stage settings {start node, ..., node count} followed
                                                     at +0x14 by the lane grid (24-byte nodes) and the
                                                     anchor table (24-byte records: point, vector, k1, scale)

The grid and its anchors are the camera rail: the EXE camera set-up at 0x8002d1c8 and its heading helpers
(0x8002d940, 0x8002dc90, 0x8002de94, 0x8002e858, 0x8002e94c) read the anchor table through the EXE global
0x800909cc, and the anchor vector, k1 (yaw) and 512 scale are used the same way.  They are NOT floor tiles.

The floor tiles are fields of the floor board cells: bits 19..22 (a 4-bit tile/event number).  The per-cell
handler at 0x800197d0 reads it (cell >> 19) & 0xf and dispatches 0x80019b24 on it; 0x80015b54 can write it
back.  STAGE01 has 30 special cells: 1 (9 cells), 2 (11), 3 (2), 14 (6), 15 (2).  Measured in the running
original (frame trace of world position and pad, no input): cells with 1 double the walker's speed for about
40 frames (acceleration), cells with 2 halve it for about 120 frames (deceleration), and the two cells with 15
are the lap ends where the walker stops and restarts at the start cell.  The kinds of 3 and 14 are not verified
(14 slows the walker for about 45 frames, fades the screen and sets the time-freeze flag 0x800b2ecf).

The header holds a gadget count (u32 at 0), error strings and switch handler pointers.  STAGE01's handler stubs
are `j common; addiu s1, zero, K` and K is that switch's score value.

Stages 2-6 decode with the same helpers, but their headers and tables differ:

    stage  header count  handler pointer table      switches (scores)       boards  props  actors  starts grids nodes/anchors  tile cells
    1      5             5 score stubs              5 (100..250)            11      24     4       1      1     119 / 8        30 (1,2,3,14,15)
    2      9             "GOODb" string, 7 pointers  7 (no score constants) 9       31     5       1      1     49 / 4         40 (1,2,3,14,15)
    3      6             6 score stubs              5 (300,100,150,200,250) 11     38     4       1      1     22 / 10        6 (1,2)
    4      7             9 score stubs              9 (100..300)           18      51     8       1      1     81 / 24        74 (1,2,3,14,15)
    5      11            binary data, 16 pointers 10 (no scores)         20      33     9       1      1     104 / 55       0
    6      12            pointer tables (functions) 11 (no scores)          24      34     11      3      3     15+4+16 / 6  11 (6,7,14,8)

The header count is not the switch count in stages 2-6.  STAGE05's start holds binary data, not strings and
pointers.  STAGE06 is three sub-stages in one overlay: three start calls (maps 0, 10, 20), each with its own
settings block and lane grid (6-1 sewer 15 nodes, 6-2 street 4 nodes, 6-3 rooftop 16 nodes; 6 anchors).  Its
11 tile cells are kind 8 x2 on map 4 (6-1), kind 14 x1 on map 12 (6-2), kind 6 x7 and kind 7 x1 on maps
20..23 (6-3).  Kinds 6, 7 and 8 appear in no other stage.  Their STAGE06 handlers are decoded:
kind 6 (0x800ccd48) is a rooftop jump along the ring (sine arc, place on a destination cell),
kind 7 (0x800cd170) is the rooftop inner-route drop (slide 100, wait 8 frames, cosine fall y 3300 -> 2800),
kind 8 (0x800cda20) is the sewer tail drain (move to x 1000, then climb 400 over 60 frames to the street).

The board cell -> world rule (world_x = X0 + 100*col, world_z = Z0 - 100*row) uses STAGE01's measured
BOARD_ORIGINS table.  For any other stage the origin of a start board is derived from its start call
(X0 = x - 100*col, Z0 = z + 100*row), so only maps that hold a start cell get a `world` point.  Overlay Y
(lane nodes, props) is Y-down: a prop or lane point at overlay y has world height -y.

Actors are not the obstacle: the 0x80019080 table lists animated prop ids (the render code at 0x8001f568 draws
an id when byte 0 of its 20-byte entry in the 0x800b06c0 table is 1).  The obstacle ("jama") is a task in the
overlay: STAGE01's init at 0x800c79d8 sets 4 slot records at 0x800d3938 + (0x80..0x83) * 0x50 with speed 370
(23.1 units a frame) and position 2150, and the state machine at 0x800c7a6c moves the slot named by 0x800d36f0
(0x82, or 0x83 when the halfword 0x800b36b6 is 2) in 100-unit cell steps.  In a stage 1 run its live position
field moved between 1950 and 2050 while the walker ran; the field meanings and its patrol are not decoded, so
the stage JSON intruders stay ours.

Board cell -> world (stage 1, measured from the original running in pcsx_rearmed): a board cell is 100 x 100
world units and world_x = X0[map] + 100 * col, world_z = Z0[map] - 100 * row (col grows +x, row grows -z).
BOARD_ORIGINS holds the X0, Z0 of STAGE01's 11 boards, read from the original's world position register at
every cell change during laps that visit maps 0..10 (no input, then LEFT / RIGHT steering at the junction
cells; a held LEFT on an 8-step heading turns the walker off the base lane).  --world prints each switch
and its world point; --switches prints it too when the map is in BOARD_ORIGINS.

`--check` verifies the decoded stage against itself and exits non-zero on a failure.  No capstone and no
disc files in the repo are needed.
"""
import json, os, re, struct, sys

BASE = 0x800C2000
EXE_HELPERS = {
    0x80017424: "switch-animation set",
    0x80016714: "floor boards",
    0x80018e64: "props",
    0x80019080: "actors",
    0x80014ec8: "start",
    0x8002cc50: "settings + lane grid",
}
GRID_FIELDS = ("x", "y", "z", "w", "dx", "dy", "dz", "w2", "next", "branch", "anchor", "pad")
CELL = 100                       # world units per board cell (both axes)
TILE_KINDS = {1: ("accel", "measured: doubles the walker speed for about 40 frames"),
              2: ("decel", "measured: halves the walker speed for about 120 frames"),
              3: ("stall", "measured: stops the walker for about 50 frames, then he runs on at normal speed; the handler "
                           "0x80015d80 sets walk mode 0x2e88=1, state 0x2cc0=1 and timer 0, zeroes the pending chain points "
                           "0x3ff4, the banked chain bonus 0x3ffc and 0x2e92, then SE 0xd and event 1"),
              14: ("drag", "measured: drops the speed to about 30% for about 45 frames, then normal speed; the handler sets "
                            "0x2e98 1 (mode < 2) or 2, 0x2e9a 2 or 3 (the trace counts it 3,2,1,0 after fast entry and 2,1,0 "
                            "after normal entry), 0x2cc0 4 or 5 and calls 0x80014bb0(4)"),
              15: ("goal", "measured: the lap end: the walker stops about 160 frames, the screen fades (0x2e94), the stage "
                           "timer freezes (0x2ecf=1) and he restarts at the start cell; SE 0xe, event 4"),
              6: ("jump", "decoded STAGE06 handler 0x800ccd48 / 0x800cce68: stalls, event 6, finds the walker in the seven-entry "
                          "jump table 0x800e5cb0 (world x0,z0 -> destination map/col/row, f3, axis), moves linearly at "
                          "100*f3 units over 100*f3/30 frames with a f3*32 sine arc, then places it on the destination cell"),
              7: ("drop", "decoded STAGE06 handler 0x800cd170 / 0x800cd1b4: stalls, event 6, slides 100 units over 6 frames, "
                          "waits 8 frames, lowers world y 3300 -> 2800 over 16 frames with a cosine ease, then places the "
                          "walker on board 23 (4,10) at (-850, -2800, 250)"),
              8: ("drain", "decoded STAGE06 handler 0x800cda20 / 0x800cda94: stalls and freezes; moves to x 1000 over 20 "
                           "frames from x 950 or 1050, event 6; rises 400 units (world -950 -> -550) and fades over 60 "
                           "frames, then unfreezes and advances from the sewer part to the street part")}
BOARD_ORIGINS = {                # STAGE01 map -> (X0, Z0): world x of col 0's centre, world z of row 0's centre
    0: (-1450, -850), 1: (-1650, -50), 2: (-1450, 1450), 3: (-1450, 2250), 4: (-650, 2350),
    5: (1350, 2150), 6: (1950, 1250), 7: (1850, 550), 8: (1350, -2150), 9: (-550, -2550),
    10: (-1450, -2050),
}


def cell_world(map_no, col, row, origins=None):
    """World (x, z) of a floor board cell centre, or None when the map's origin is not known.

    origins maps board index -> (X0, Z0); the default is STAGE01's measured table."""
    o = (BOARD_ORIGINS if origins is None else origins).get(map_no)
    if o is None:
        return None
    return o[0] + CELL * col, o[1] - CELL * row


def s16(v):
    v &= 0xFFFF
    return v - 0x10000 if v & 0x8000 else v


def decode(w):
    """Tiny MIPS R3000 decoder: (mnemonic, a, b, c) for the instructions used around calls."""
    op = w >> 26
    rs = (w >> 21) & 31
    rt = (w >> 16) & 31
    imm = w & 0xFFFF
    if op == 0x00:
        rd = (w >> 11) & 31
        fn = w & 0x3F
        if fn == 0x21: return ("addu", rd, rs, rt)
        if fn == 0x25: return ("or", rd, rs, rt)
        return ("nop" if w == 0 else "?", w, 0, 0)
    if op == 0x0F: return ("lui", rt, imm, 0)
    if op == 0x09: return ("addiu", rt, rs, s16(imm))
    if op == 0x0D: return ("ori", rt, rs, imm)
    if op == 0x08: return ("addi", rt, rs, s16(imm))
    if op == 0x0C: return ("andi", rt, rs, imm)
    if op == 0x03: return ("jal", (w & 0x03FFFFFF) << 2, 0, 0)
    if op == 0x02: return ("j", (w & 0x03FFFFFF) << 2, 0, 0)
    if op == 0x2B: return ("sw", rt, s16(imm), rs)
    if op == 0x23: return ("lw", rt, s16(imm), rs)
    if op == 0x29: return ("sh", rt, s16(imm), rs)
    if op == 0x25: return ("lhu", rt, s16(imm), rs)
    if op == 0x21: return ("lh", rt, s16(imm), rs)
    if op == 0x28: return ("sb", rt, s16(imm), rs)
    if op == 0x20: return ("lb", rt, s16(imm), rs)
    return ("?", w, 0, 0)


class Overlay:
    def __init__(self, data, base=BASE, stage=1):
        self.data = data
        self.base = base
        self.stage = stage
        self.len = len(data)
        self.calls = []
        self._find_calls()
        self._hdr = None

    def in_file(self, va):
        return isinstance(va, int) and self.base <= va < self.base + self.len

    def u32(self, off): return struct.unpack_from("<I", self.data, off)[0]
    def u16(self, off): return struct.unpack_from("<H", self.data, off)[0]

    def _find_calls(self):
        for off in range(0, self.len - 8, 4):
            w = self.u32(off)
            if w >> 26 != 3:
                continue
            tgt = ((self.base + off + 4) & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
            if tgt in EXE_HELPERS:
                self.calls.append((off, tgt, self.args_before(off)))

    def args_before(self, off, back=64):
        """a0..a3, the first stack word and the stack words set near the call at file offset off."""
        start = max(0x128, off - back * 4)
        regs = {}
        stack = {}
        for o in range(start, off + 8, 4):                 # includes the call's delay slot (off + 4)
            k = decode(self.u32(o))
            m = k[0]
            if m == "jal" and o != off:
                for r in (1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25):
                    regs.pop(r, None)                      # a/t registers are clobbered by an earlier call
                continue
            if m == "lui":
                regs[k[1]] = (k[2] << 16) & 0xFFFFFFFF
            elif m in ("addiu", "addi", "ori"):
                rt, rs, imm = k[1], k[2], k[3]
                if rt == 29:
                    stack = {}
                elif rs == 29 and rt != 29:
                    regs[rt] = ("sp", imm)
                elif rs == 0:
                    regs[rt] = imm & 0xFFFFFFFF
                elif isinstance(regs.get(rs), int):
                    regs[rt] = (regs[rs] + imm) & 0xFFFFFFFF
                else:
                    regs.pop(rt, None)
            elif m == "andi":
                rt, rs, imm = k[1], k[2], k[3]
                if isinstance(regs.get(rs), int):
                    regs[rt] = regs[rs] & imm
            elif m in ("addu", "or"):
                rd, rs, rt = k[1], k[2], k[3]
                if rt == 0 and rs != 0:
                    if rs in regs: regs[rd] = regs[rs]
                    else: regs.pop(rd, None)
                elif rs == 0 and rt != 0:
                    if rt in regs: regs[rd] = regs[rt]
                    else: regs.pop(rd, None)
                else:
                    regs.pop(rd, None)
            elif m == "sw" and k[3] == 29:
                if k[1] == 0 or isinstance(regs.get(k[1]), int):
                    stack[k[2]] = 0 if k[1] == 0 else regs[k[1]]
            elif m == "sh" and k[3] == 29:
                if k[1] == 0 or isinstance(regs.get(k[1]), int):
                    stack[k[2]] = 0 if k[1] == 0 else s16(regs[k[1]])
            elif m in ("lw", "lh", "lhu", "lb", "lbu") and k[3] != 0:
                regs.pop(k[1], None)
        a = [regs.get(4), regs.get(5), regs.get(6), regs.get(7)]
        r = {"a0": a[0], "a1": a[1], "a2": a[2], "a3": a[3], "stack": stack}
        r["stack0"] = stack.get(0x10, stack.get(0x14))
        return r

    # ---- header ----
    def header(self):
        if self._hdr is not None:
            return self._hdr
        n = self.u32(0)
        strings = []
        i = 4
        while i < 0x120:
            if 32 <= self.data[i] < 127:
                j = i
                while j < self.len and 32 <= self.data[j] < 127:
                    j += 1
                if j - i >= 4:
                    strings.append({"off": i, "text": self.data[i:j].decode("latin1")})
                i = j
            i += 1
        ptrs = None
        if 1 <= n <= 16:
            runs = []
            start = 4
            while start < 0x120:
                run = []
                k = start
                while k < 0x120 and len(run) < 16:
                    v = self.u32(k)
                    if self.base + 0x100 <= v < self.base + self.len:
                        run.append(v)
                        k += 4
                    else:
                        break
                if run:
                    runs.append((start, run)); start = k + 4
                else:
                    start += 4
            pick = [r for r in runs if len(r[1]) == n] or sorted(runs, key=lambda r: -len(r[1]))[:1]
            if pick:
                ptrs = pick[0]
        self._hdr = {"count": n, "strings": strings, "stub_off": ptrs[0] if ptrs else None,
                     "stubs": ptrs[1] if ptrs else []}
        return self._hdr

    def stub_score(self, va):
        """The switch's score constant K: addiu s1, zero, K (after the `j common` or before it)."""
        if not self.in_file(va):
            return None
        o = va - self.base
        for k in range(3):
            m = decode(self.u32(o + 4 * k))
            if m[0] == "addiu" and m[2] == 0 and m[1] != 0 and 1 <= m[3] <= 100000:
                prev = decode(self.u32(o + 4 * (k - 1))) if k else None
                nxt = decode(self.u32(o + 4 * (k + 1)))
                if (prev and prev[0] == "j") or nxt[0] in ("j", "jr"):
                    return m[3]
        return None

    def call(self, target):
        for off, tgt, args in self.calls:
            if tgt == target:
                return args
        return None

    def table(self, va):
        return va - self.base if self.in_file(va) else None

    def origins(self):
        """Board origins: STAGE01's measured table, or the origin of each stage start board."""
        if self.stage == 1:
            return BOARD_ORIGINS
        out = {}
        for st in self.starts() or []:
            if st["col"] is not None and st["row"] is not None and st["map"] is not None:
                out[st["map"]] = (st["x"] - CELL * st["col"], st["z"] + CELL * st["row"])
        return out

    def cell_world(self, map_no, col, row):
        return cell_world(map_no, col, row, self.origins())

    # ---- stage tables ----
    def switches(self):
        a = self.call(0x80017424)
        if not a:
            return None
        tab = self.table(a["a1"]); tiles = self.table(a["a2"])
        n = a["a3"] if a["a3"] is not None else a.get("stack0")
        if tab is None or not n or not (1 <= n <= 16) or tab + 8 * n > self.len:
            return None
        stubs = self.header()["stubs"]
        out = []
        for i in range(n):
            m, c, r, p = struct.unpack_from("<4h", self.data, tab + 8 * i)
            t = self.u16(tiles + 2 * i) if tiles is not None and tiles + 2 * i + 2 <= self.len else None
            w = self.cell_world(m, c, r)
            d = {"index": i, "map": m, "col": c, "row": r, "tile": t,
                 "score": self.stub_score(stubs[i]) if i < len(stubs) else None}
            if w is not None:
                d["world"] = [w[0], w[1]]
            out.append(d)
        return out

    def boards(self):
        a = self.call(0x80016714)
        if not a or a["a0"] is None:
            return None
        n = a["a0"]
        wt = self.table(a["a3"]); pt = self.table(a["a1"]); at = self.table(a["a2"])
        if wt is None or pt is None or not (1 <= n <= 32):
            return None
        out = []
        for i in range(n):
            w, h = struct.unpack_from("<2H", self.data, wt + 4 * i)
            p = self.u32(pt + 4 * i)
            co = self.table(p)
            cells = []
            if co is not None and w * h * 4 + co <= self.len:
                cells = list(struct.unpack_from("<%dI" % (w * h), self.data, co))
            aux = self.u32(at + 4 * i) if at is not None and at + 4 * i + 4 <= self.len else None
            out.append({"index": i, "w": w, "h": h, "cells_off": co, "cell_count": len(cells),
                        "cells": cells, "aux": aux})
        return out

    def tile_cells(self):
        """Board cells with a tile/event number in bits 19..22: kind, map, col, row and world (x, z)."""
        boards = self.boards()
        if boards is None:
            return None
        out = []
        for b in boards:
            n = b["w"] * b["h"]
            for k, w in enumerate(b["cells"][:n]):
                kind = (w >> 19) & 0xF
                if not kind:
                    continue
                col, row = k % b["w"], k // b["w"]
                d = {"kind": kind, "map": b["index"], "col": col, "row": row}
                w = self.cell_world(b["index"], col, row)
                if w is not None:
                    d["world"] = [w[0], w[1]]
                out.append(d)
        return out

    def props(self):
        a = self.call(0x80018e64)
        if not a:
            return None
        pt = self.table(a["a0"]); at = self.table(a["a1"]); vt = self.table(a["a2"]); mt = self.table(a["a3"])
        n = a.get("stack0")
        if pt is None or not n or not (1 <= n <= 128) or pt + 8 * n > self.len:
            return None
        out = []
        for i in range(n):
            x, y, z, p = struct.unpack_from("<4h", self.data, pt + 8 * i)
            out.append({"x": x, "y": y, "z": z,
                        "model": self.u16(mt + 2 * i) if mt is not None else None,
                        "variant": self.u16(vt + 2 * i) if vt is not None else None,
                        "angle": self.u16(at + 2 * i) if at is not None else None})
        return out

    def actors(self):
        a = self.call(0x80019080)
        if not a:
            return None
        pt = self.table(a["a0"]); it = self.table(a["a1"])
        n = a["a2"] if a["a2"] is not None else a.get("stack0")
        if pt is None or not n or not (1 <= n <= 32) or pt + 8 * n > self.len:
            return None
        out = []
        for i in range(n):
            x, y, z, p = struct.unpack_from("<4h", self.data, pt + 8 * i)
            out.append({"x": x, "y": y, "z": z, "model": self.u16(it + 2 * i) if it is not None else None})
        return out

    def starts(self):
        """All start calls in call order: (x, y, z, map, col, row).  Stage 6 has one per sub-stage."""
        out = []
        for off, tgt, a in self.calls:
            if tgt != 0x80014ec8:
                continue
            o = self.table(a["a0"])
            if o is not None:
                x, y, z, p = struct.unpack_from("<4h", self.data, o)
            else:
                st = a["stack"]
                sp = a["a0"][1] if isinstance(a["a0"], tuple) and a["a0"][0] == "sp" else None
                if sp is None or any(sp + 2 * k not in st for k in range(3)):
                    continue
                x, y, z = st[sp], st[sp + 2], st[sp + 4]
            d = {"x": x, "y": y, "z": z,
                 "map": a["a1"] if a["a1"] is not None else 0, "col": a["a2"], "row": a["a3"]}
            if d not in out:                      # a stage re-uses its init path: same start, same call
                out.append(d)
        return out or None

    def start(self):
        s = self.starts()
        return s[0] if s else None

    def settings(self):
        a = self.call(0x8002cc50)
        if not a:
            return None
        o = self.table(a["a0"])
        if o is None:
            return None
        f = struct.unpack_from("<8h", self.data, o)
        return {"off": o, "start_node": f[0], "u2": f[1], "u4": f[2], "node_count": f[3], "u8": f[4],
                "grid_off": o + 0x14}

    def _grid_one(self, a):
        st = self.settings_of(a)
        if st is None:
            return None
        if not st["node_count"] or st["grid_off"] + 24 * st["node_count"] > self.len:
            return {"settings": st, "nodes": None, "anchors": None}
        nodes = []
        for i in range(st["node_count"]):
            f = struct.unpack_from("<12h", self.data, st["grid_off"] + 24 * i)
            nodes.append(dict(zip(GRID_FIELDS, f)))
        n_anchor = max((nd["anchor"] for nd in nodes), default=-1) + 1
        ao = st["grid_off"] + 24 * st["node_count"]
        anchors = []
        for i in range(n_anchor):
            if ao + 24 * (i + 1) > self.len:
                anchors = None
                break
            f = struct.unpack_from("<8h2H2h", self.data, ao + 24 * i)
            a2 = dict(zip(("x", "y", "z", "w", "dx", "dy", "dz", "w2"), f[:8]))
            a2["k1"] = f[8] | (f[9] << 16)
            a2["scale"] = f[10]
            anchors.append(a2)
        return {"settings": st, "nodes": nodes, "anchors": anchors}

    def settings_of(self, a):
        o = self.table(a["a0"])
        if o is None:
            return None
        f = struct.unpack_from("<8h", self.data, o)
        return {"off": o, "start_node": f[0], "u2": f[1], "u4": f[2], "node_count": f[3], "u8": f[4],
                "grid_off": o + 0x14}

    def grids(self):
        """All settings blocks with their lane grid and anchors.  Stage 6 has one per sub-stage."""
        out = []
        seen = set()
        for off, tgt, a in self.calls:
            if tgt != 0x8002cc50:
                continue
            g = self._grid_one(a)
            if g is None:
                continue
            st = g["settings"]
            key = (st["off"], st["node_count"], st["start_node"], st["u2"], st["u4"])
            if key in seen:                       # the init path calls the same settings block again
                continue
            seen.add(key)
            g["index"] = len(out)
            g["call_off"] = off
            out.append(g)
        return out or None

    def grid(self):
        gs = self.grids()
        if not gs:
            return None, None
        return gs[0]["nodes"], gs[0]["anchors"]

    def report(self, cells=False):
        h = self.header()
        sw = self.switches()
        boards = self.boards()
        props = self.props()
        actors = self.actors()
        start = self.start()
        starts = self.starts() or []
        nodes, anchors = self.grid()
        grids = self.grids() or []
        out = {"base": hex(self.base), "size": self.len, "header": h,
               "switches": sw, "start": start, "starts": starts, "props": props, "actors": actors,
               "anchors": anchors, "grid": {"count": len(nodes)} if nodes else None,
               "grids": [{"index": g["index"], "call_off": g["call_off"],
                          "settings": {k: v for k, v in g["settings"].items() if k != "off"},
                          "count": len(g["nodes"]) if g["nodes"] else 0,
                          "nodes": g["nodes"], "anchors": g["anchors"]} for g in grids]}
        if boards is not None:
            out["boards"] = [{k: b[k] for k in ("index", "w", "h", "cell_count", "cells_off", "aux")} for b in boards]
            if cells:
                out["cells"] = [b["cells"] for b in boards]
        out["_nodes"] = nodes
        out["_grids"] = grids
        out["_boards"] = boards
        return out

    # ---- checks ----
    def check(self):
        errs = []
        h = self.header()
        n = h["count"]
        if not (1 <= n <= 16):
            errs.append("header gadget count %d is out of range" % n)
        sw = self.switches()
        if not sw:
            errs.append("switch table not found")
        else:
            boards = self.boards() or []
            for s in sw:
                if not (0 <= s["map"] < len(boards)):
                    errs.append("switch %d map %d outside 0..%d" % (s["index"] + 1, s["map"], len(boards) - 1))
                    continue
                b = boards[s["map"]]
                if not (0 <= s["col"] < b["w"] and 0 <= s["row"] < b["h"]):
                    errs.append("switch %d cell (%d,%d) outside map %d (%dx%d)" %
                                (s["index"] + 1, s["col"], s["row"], s["map"], b["w"], b["h"]))
                if b["cell_count"] != b["w"] * b["h"]:
                    errs.append("map %d cell array is short: %d of %d" % (s["map"], b["cell_count"], b["w"] * b["h"]))
        grids = self.grids() or []
        if not grids:
            errs.append("lane grid not found")
        for g in grids:
            nodes = g["nodes"] or []
            gi = g["index"] + 1
            if not nodes:
                errs.append("grid %d has no nodes" % gi)
                continue
            for i, nd in enumerate(nodes):
                if nd["next"] != -1 and not (0 <= nd["next"] < len(nodes)):
                    errs.append("grid %d node %d next %d outside 0..%d" % (gi, i, nd["next"], len(nodes) - 1))
                if nd["branch"] != -1 and not (0 <= nd["branch"] < len(nodes)):
                    errs.append("grid %d node %d branch %d outside 0..%d" % (gi, i, nd["branch"], len(nodes) - 1))
            want = max((nd["anchor"] for nd in nodes), default=-1) + 1
            if g["anchors"] is None or len(g["anchors"]) != want:
                errs.append("grid %d anchor table has %s records, grid points at %d" % (
                    gi, "no" if g["anchors"] is None else len(g["anchors"]), want))
            for i, a in enumerate(g["anchors"] or []):
                if not (-8000 <= a["x"] <= 8000 and -8000 <= a["z"] <= 8000):
                    errs.append("grid %d anchor %d is outside the stage area: (%d, %d)" % (gi, i + 1, a["x"], a["z"]))
        starts = self.starts() or []
        if not starts:
            errs.append("start position not found")
        boards = self.boards() or []
        for si, st in enumerate(starts):
            if not (0 <= st["map"] < len(boards)):
                errs.append("start %d map %d outside 0..%d" % (si + 1, st["map"], len(boards) - 1))
            else:
                b = boards[st["map"]]
                if not (0 <= st["col"] < b["w"] and 0 <= st["row"] < b["h"]):
                    errs.append("start %d cell (%d,%d) outside map %d (%dx%d)" % (si + 1, st["col"], st["row"], st["map"], b["w"], b["h"]))
        return errs


def selftest():
    """Synthetic overlay with the same structure as STAGE01.BIN; the parser must decode and check it."""
    def lui(rt, va): return 0x3C000000 | (rt << 16) | ((va >> 16) & 0xFFFF)
    def addiu(rt, rs, imm): return 0x24000000 | (rs << 21) | (rt << 16) | (imm & 0xFFFF)
    def jal(va): return 0x0C000000 | ((va >> 2) & 0x03FFFFFF)
    def j(va): return 0x08000000 | ((va >> 2) & 0x03FFFFFF)
    buf = bytearray(0x2000)
    def put(off, fmt, *v): struct.pack_into(fmt, buf, off, *v)
    put(0, "<I", 2)
    s = b"Error:In InitializeGadget gadget_no[%d]\0"
    buf[4:4 + len(s)] = s
    put(0x30, "<2I", BASE + 0x300, BASE + 0x320)                        # handler stub table
    put(0x300, "<2I", j(BASE + 0x340), addiu(17, 0, 100))                # j tail; addiu s1, zero, 100
    put(0x320, "<2I", j(BASE + 0x340), addiu(17, 0, 250))
    # data: switches at 0x800 (map 0 col 0 row 0; map 1 col 1 row 0), tiles at 0x820; boards; props; actors
    put(0x800, "<8h", 0, 0, 0, 0, 1, 1, 0, 0)
    put(0x820, "<2H", 9, 36)
    put(0x900, "<2I", BASE + 0xA00, BASE + 0xA10)                        # board cell arrays (2x2 each)
    put(0xA00, "<4I", 0, 0x00080000, 0, 0)                               # map 0 cell (1,0): tile kind 1
    put(0xA10, "<4I", 0, 0, 0, 0)
    put(0x920, "<2I", 0, 0)                                              # aux table
    put(0x940, "<4H", 2, 2, 2, 2)                                        # board w, h
    put(0x960, "<4h", -100, 0, 200, 0)                                   # prop 0
    put(0x970, "<H", 7)                                                  # prop model
    put(0x980, "<4h", 300, 0, -400, 0)                                   # actor 0
    put(0x990, "<H", 3)                                                  # actor model
    put(0xF00, "<8h", 1, 0, 0, 2, 0, 0, 0, 0)                            # settings: start node 1, 2 nodes
    put(0xF14, "<12h", 0, 0, 0, 0, 0, 0, 0, 0, 1, -1, -1, -1)
    put(0xF14 + 24, "<12h", 0, 0, 100, 0, 0, 0, 1, 0, 0, -1, 0, -1)
    put(0xF14 + 48, "<8h2H2h", -50, 0, 80, -32767, 5, 0, 6, 0, 0x2000, 0, 512, 0)
    put(0xC00, "<8h", 0, 0, 0, 1, 0, 0, 0, 0)                              # second settings: start node 0, 1 node
    put(0xC14, "<12h", 7, 0, 8, 0, 0, 0, 1, 0, 0, -1, -1, -1)
    # init code at 0x400: the six helper calls with their argument loads
    c = []
    def load(rt, va): c.extend([lui(rt, va), addiu(rt, rt, va & 0xFFFF)])
    load(5, BASE + 0x900); load(6, BASE + 0x920); load(7, BASE + 0x940)
    c += [jal(0x80016714), addiu(4, 0, 2)]                               # boards (a0 in the delay slot)
    load(4, 0x800D2D10); load(5, BASE + 0x800); load(6, BASE + 0x820)
    c += [jal(0x80017424), addiu(7, 0, 2)]                               # switches
    load(4, BASE + 0x960); load(5, BASE + 0x970); load(6, BASE + 0x970); load(7, BASE + 0x970)
    c += [addiu(2, 0, 1), 0xAFA20010]                                    # sw v0, 0x10(sp) -> 1 prop
    c += [jal(0x80018E64), 0]
    load(4, BASE + 0x980); load(5, BASE + 0x990)
    c += [jal(0x80019080), addiu(6, 0, 1)]                               # actors (a2 in the delay slot)
    load(4, BASE + 0xF00)
    c += [jal(0x8002CC50), 0]                                            # settings + grid
    c += [addiu(4, 29, 0x18), addiu(5, 0, 0), addiu(6, 0, 1), addiu(7, 0, 0)]
    c += [addiu(2, 0, -1250), 0xA7A20018]                                # sh v0, 0x18(sp)
    c += [addiu(2, 0, 0), 0xA7A2001A]                                    # sh v0, 0x1a(sp)
    c += [addiu(2, 0, -1750), 0xA7A2001C]                                # sh v0, 0x1c(sp)
    c += [jal(0x80014EC8), 0]                                            # start (built on the stack)
    c += [addiu(4, 29, 0x18), addiu(5, 0, 1), addiu(6, 0, 1), addiu(7, 0, 0)]
    c += [addiu(2, 0, 100), 0xA7A20018]                                  # second start, map 1
    c += [addiu(2, 0, 200), 0xA7A2001A]
    c += [addiu(2, 0, 300), 0xA7A2001C]
    c += [jal(0x80014EC8), 0]
    load(4, BASE + 0xC00)
    c += [jal(0x8002CC50), 0]                                            # second settings + 1-node grid
    for i, w in enumerate(c):
        put(0x400 + 4 * i, "<I", w)
    ov = Overlay(bytes(buf))
    h = ov.header()
    assert h["count"] == 2 and h["stubs"] == [BASE + 0x300, BASE + 0x320], h
    assert [ov.stub_score(BASE + 0x300), ov.stub_score(BASE + 0x320)] == [100, 250]
    sw = ov.switches()
    assert sw and sw[0] == {"index": 0, "map": 0, "col": 0, "row": 0, "tile": 9, "score": 100, "world": [-1450, -850]}, sw
    assert sw[1]["map"] == 1 and sw[1]["tile"] == 36 and sw[1]["score"] == 250, sw
    assert sw[0]["world"] == [-1450, -850] and sw[1]["world"] == [-1550, -50], sw
    assert cell_world(7, 2, 1) == (2050, 450) and cell_world(10, 3, 2) == (-1150, -2250), "world origins"
    bd = ov.boards()
    assert len(bd) == 2 and bd[0]["w"] == 2 and bd[0]["h"] == 2 and bd[1]["cells_off"] == 0xA10, bd
    tc = ov.tile_cells()
    assert tc == [{"kind": 1, "map": 0, "col": 1, "row": 0, "world": [-1350, -850]}], tc
    assert TILE_KINDS[1][0] == "accel" and TILE_KINDS[2][0] == "decel", TILE_KINDS
    assert TILE_KINDS[3][0] == "stall" and TILE_KINDS[14][0] == "drag" and TILE_KINDS[15][0] == "goal", TILE_KINDS
    assert ov.props()[0]["x"] == -100 and ov.props()[0]["model"] == 7, ov.props()
    assert ov.actors()[0]["z"] == -400 and ov.actors()[0]["model"] == 3, ov.actors()
    st = ov.start()
    assert st == {"x": -1250, "y": 0, "z": -1750, "map": 0, "col": 1, "row": 0}, st
    nodes, anchors = ov.grid()
    assert len(nodes) == 2 and nodes[0]["next"] == 1 and len(anchors) == 1 and anchors[0]["x"] == -50, (nodes, anchors)
    starts = ov.starts()
    assert starts == [st, {"x": 100, "y": 200, "z": 300, "map": 1, "col": 1, "row": 0}], starts
    gs = ov.grids()
    assert len(gs) == 2 and len(gs[0]["nodes"]) == 2 and len(gs[1]["nodes"]) == 1 and gs[1]["nodes"][0]["x"] == 7, gs
    assert gs[0]["call_off"] < gs[1]["call_off"] and gs[1]["index"] == 1, gs
    o6 = Overlay(bytes(buf), stage=6)                                    # other stage: origin from its start cell
    assert o6.origins() == {0: (-1350, -1750), 1: (0, 300)}, o6.origins()
    assert o6.switches()[0]["world"] == [-1350, -1750], o6.switches()
    errs = ov.check()
    assert errs == [], errs
    buf2 = bytearray(buf)
    struct.pack_into("<I", buf2, 0, 4)                                 # header count 4, stub table of 2 pointers
    h2 = Overlay(bytes(buf2)).header()
    assert h2["count"] == 4 and len(h2["stubs"]) == 2, h2       # a pointer run of any length is found
    print("overlay_dis selftest: OK (header, stubs, switches, boards, tile cells, props, actors, starts, grids, camera anchors, world, check)")


def main():
    args = sys.argv[1:]
    if "--selftest" in args:
        selftest(); return
    if not args or args[0].startswith("--"):
        sys.exit("usage: overlay_dis.py <STAGE01.BIN> [options] | overlay_dis.py --selftest")
    path = args[0]
    base = BASE
    if "--base" in args:
        base = int(args[args.index("--base") + 1], 0)
    data = open(path, "rb").read()
    stage = 1
    m = re.search(r"STAGE(\d+)\.BIN$", os.path.basename(path), re.I)
    if m:
        stage = int(m.group(1))
    if "--stage" in args:
        stage = int(args[args.index("--stage") + 1])
    ov = Overlay(data, base, stage)
    if "--check" in args:
        errs = ov.check()
        if errs:
            for e in errs:
                print("FAIL:", e)
            sys.exit(1)
        h = ov.header(); sw = ov.switches() or []
        print("%s: overlay check OK: %d gadget stubs, %d switches (%s), %d boards, %d props, %d actors, %d tile cells" % (
            os.path.basename(path), len(h["stubs"]), len(sw),
            "/".join("-" if s["score"] is None else str(s["score"]) for s in sw), len(ov.boards() or []),
            len(ov.props() or []), len(ov.actors() or []), len(ov.tile_cells() or [])))
        return
    rep = ov.report(cells="--cells" in args)
    if "--json" in args:
        out = args[args.index("--json") + 1]
        clean = {k: v for k, v in rep.items() if not k.startswith("_")}
        json.dump(clean, open(out, "w"), indent=1)
        print("wrote", out)
    if "--switches" in args or "--world" in args:
        for s in rep["switches"] or []:
            print("switch %d: map %d col %d row %d  tile %s  score %s%s" % (
                s["index"] + 1, s["map"], s["col"], s["row"], s["tile"], s["score"],
                "  world (%d, %d)" % tuple(s["world"]) if "world" in s else ""))
    if "--world" in args:
        org = ov.origins()
        for k in sorted(org):
            print("board %2d: X0 %6d  Z0 %6d  (col 0 at x %d, row 0 at z %d, %d units a cell%s)" % (
                k, org[k][0], org[k][1], org[k][0], org[k][1], CELL,
                "" if stage == 1 else ", from its start cell"))
    if "--grid" in args:
        for g in rep["grids"]:
            print("grid %d: %d nodes, %d anchors @ file 0x%x (start node %d)" % (
                g["index"] + 1, g["count"], len(g["anchors"] or []), g["settings"]["grid_off"], g["settings"]["start_node"]))
            for i, nd in enumerate(g["nodes"] or []):
                print("  node %2d: (%6d,%6d,%6d) next %2d branch %2d anchor %2d  dir (%d,%d,%d)" % (
                    i, nd["x"], nd["y"], nd["z"], nd["next"], nd["branch"], nd["anchor"], nd["dx"], nd["dy"], nd["dz"]))
    if "--maps" in args:
        for b in rep.get("boards", []):
            print("map %2d: %2d x %2d = %3d cells @ file 0x%x" % (
                b["index"], b["w"], b["h"], b["w"] * b["h"], b["cells_off"] or 0))
    if "--props" in args:
        for i, p in enumerate(rep["props"] or []):
            print("prop %2d: (%6d,%4d,%6d) model %s variant %s angle %s" % (
                i + 1, p["x"], p["y"], p["z"], p["model"], p["variant"], p["angle"]))
        for i, a in enumerate(rep["actors"] or []):
            print("actor %d: (%6d,%4d,%6d) model %s" % (i + 1, a["x"], a["y"], a["z"], a["model"]))
    if "--anchors" in args:
        for i, a in enumerate(rep["anchors"] or []):
            print("anchor %d: (%6d,%4d,%6d) dir (%d,%d,%d) k1 0x%x scale %d" % (
                i, a["x"], a["y"], a["z"], a["dx"], a["dy"], a["dz"], a["k1"], a["scale"]))
    if "--tiles" in args:
        tc = ov.tile_cells() or []
        for t in tc:
            lab = TILE_KINDS.get(t["kind"], ("?", ""))
            print("tile cell kind %2d (%s): map %2d col %2d row %2d%s" % (
                t["kind"], lab[0], t["map"], t["col"], t["row"],
                "  world (%d, %d)" % tuple(t["world"]) if "world" in t else ""))
        print("%d tile cells: %s" % (len(tc), ", ".join(
            "%d x %d" % (n, sum(1 for t in tc if t["kind"] == n)) for n in sorted(set(t["kind"] for t in tc)))))
    if not any(k in args for k in ("--switches", "--maps", "--props", "--anchors", "--tiles", "--world", "--grid", "--json", "--check")):
        h = rep["header"]
        print("base 0x%08x, %d bytes" % (base, len(data)))
        print("gadget count %d, stubs %s" % (h["count"], " ".join("0x%08x" % p for p in h["stubs"])))
        print("strings: %s" % " | ".join(s["text"] for s in h["strings"]))
        for s in rep["switches"] or []:
            print("  switch %d: map %d col %d row %d tile %s score %s%s" % (
                s["index"] + 1, s["map"], s["col"], s["row"], s["tile"], s["score"],
                " world (%d, %d)" % tuple(s["world"]) if "world" in s else ""))
        if rep.get("boards"):
            print("  %d floor boards, %d cells" % (len(rep["boards"]), sum(b["cell_count"] for b in rep["boards"])))
        for si, st in enumerate(rep["starts"]):
            print("  start %d (%d,%d,%d) map %s col %s row %s" % (
                si + 1, st["x"], st["y"], st["z"], st["map"], st["col"], st["row"]))
        print("  %d props, %d actors, %d lane grids (%s nodes), %d camera anchors, %d tile cells" % (
            len(rep["props"] or []), len(rep["actors"] or []), len(rep["grids"]),
            "+".join(str(g["count"]) for g in rep["grids"]) or "0", len(rep["anchors"] or []), len(ov.tile_cells() or [])))


if __name__ == "__main__":
    main()
