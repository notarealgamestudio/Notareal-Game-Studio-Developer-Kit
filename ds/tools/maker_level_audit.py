#!/usr/bin/env python3
"""Audit the Somari Maker campaign generator: can the hero get from the start to the goal of every level?

Mirrors gen_level() and camp_level() from engine/maker2d/source/mk_levels.h, builds all 40 campaign levels and looks for
a column that is solid from the floor up to row 5 or higher. The hero jumps 64 px (4 tiles), so such a wall cannot be
walked under or jumped over. The 2026-12-09 bug (level 5's boss wall ran rows 4-9 and sealed the arena) shows up here.

    python3 tools/maker_level_audit.py            # exit 1 if any level is sealed

This is a model of the generator, not the game: it cannot see enemies, timing or spikes. Keep it in step with
mk_levels.h, and use the emulator bot (`makerbot.py`) for the real proof on a built ROM.
"""
import sys

LH, LW = 12, 240
T = dict(AIR=0, GROUND=1, BRICK=2, HARD=3, QCOIN=4, QGROW=5, QSHOOT=6, QSTAR=7, SPIKE=8, SPRING=9, COIN=10,
         GOAL=11, START=12, ONEWAY=13, USED=14, HIDDEN=15, NOTE=16, PIPE=17, CONVL=18, CONVR=19, CHECK=20,
         BURNER=21, FIREBAR=22, SLOPER=23, SLOPEL=24, LOOP=25, BOOSTR=26, BOOSTL=27, KEY=28, DOOR=29, WARP=30,
         LIFT=31, FALL=32)
SOLID = {T['GROUND'], T['BRICK'], T['HARD'], T['QCOIN'], T['QGROW'], T['QSHOOT'], T['QSTAR'], T['USED'], T['SPRING'],
         T['NOTE'], T['PIPE'], T['CONVL'], T['CONVR'], T['BURNER'], T['FIREBAR'], T['BOOSTR'], T['BOOSTL'],
         T['DOOR'], T['WARP']}
TH_MEADOW, TH_CAVERN, TH_SKY, TH_FORT, TH_HAUNT, TH_WATER = 0, 1, 2, 3, 4, 5
WORLD_THEME = [TH_MEADOW, TH_CAVERN, TH_SKY, TH_FORT, TH_HAUNT, TH_WATER, TH_MEADOW, TH_FORT]
gseed = 0


def grnd(n):
    global gseed
    gseed = (gseed * 1664525 + 1013904223) & 0xFFFFFFFF
    return (gseed >> 16) % n


def gen_level(seed, theme, diff, boss, gate=True):
    global gseed
    gseed = (seed * 2654435761 + 12345) & 0xFFFFFFFF
    t = [[0] * LW for _ in range(LH)]
    o = [[0] * LW for _ in range(LH)]
    length = 100 + diff * 9 + grnd(30)
    if length > 230:
        length = 230
    if boss:
        length = 90 + diff * 4

    def put(r, c, v):
        if 0 <= r < LH and 0 <= c < length:
            t[r][c] = v

    def obj(r, c, v):
        if 0 <= r < LH and 0 <= c < length and t[r][c] not in SOLID:
            o[r][c] = v

    def floor(c0, c1):
        for c in range(c0, c1):
            put(10, c, T['GROUND']); put(11, c, T['GROUND'])

    def gap(c0, w):
        for c in range(c0, c0 + w):
            t[10][c] = 0; t[11][c] = 0

    floor(0, length); put(9, 3, T['START'])
    c = 10; mid_cp = 0; warp_open = 0
    while c < length - 28:
        k = grnd(100 + (diff >= 1) * 4 + (diff >= 2) * 4 + (diff >= 1) * 3); w = 6 + grnd(5)
        if not mid_cp and c > length // 2:
            put(9, c, T['CHECK']); mid_cp = 1; c += 4; continue
        if k < 14:                                            # coin run
            for i in range(w - 2):
                put(8, c + 1 + i, T['COIN'])
            c += w
        elif k < 28:                                          # gap with a coin arc
            gw = 2 + grnd(2 + (diff > 3)) + (1 if theme == TH_SKY else 0)
            if gw > 4:
                gw = 4
            gap(c + 2, gw)
            for i in range(gw):
                put(7 + (1 if i in (0, gw - 1) else 0), c + 2 + i, T['COIN'])
            c += gw + 5
        elif k < 38:                                          # stairs
            h = 2 + grnd(2)
            for i in range(h):
                for j in range(i + 1):
                    put(9 - j, c + i * 2, T['HARD']); put(9 - j, c + i * 2 + 1, T['HARD'])
            c += h * 2 + 3
        elif k < 52:                                          # ledge with blocks
            l = 4 + grnd(3)
            for i in range(l):
                put(7, c + i, T['ONEWAY'])
            put(6, c + 1, T['QGROW'] if grnd(2) else T['QCOIN']); put(6, c + 2, T['BRICK'])
            put(6, c + 3, T['QCOIN'] if grnd(3) else (T['QSHOOT'] if diff > 3 else T['QSTAR']))
            if grnd(3) == 0:
                put(9, c + 5, T['HIDDEN'])
            c += l + 3
        elif k < 70:                                          # enemies
            n = 1 + grnd(1 + (1 if diff > 2 else 0) + (1 if diff > 5 else 0))
            wing = 64 if (diff > 3 and grnd(3) == 0) else 0
            for i in range(n):
                e = 1 + grnd(4 if diff > 2 else 3)
                if e == 4 and diff < 3:
                    e = 1
                if e == 3:
                    obj(6, c + 2 + i * 3, e)
                else:
                    obj(9, c + 2 + i * 3, e | (wing if e != 3 else 0))
            c += 4 + n * 3
        elif k < 77 and diff >= 1:                            # spikes
            sw = 2 + (1 if diff > 5 else 0)
            for i in range(sw):
                put(9, c + 2 + i, T['SPIKE'])
            for i in range(sw + 1):
                put(7, c + 2 + i, T['COIN'])
            c += sw + 6
        elif k < 83:                                          # spring to a high reward
            put(9, c + 1, T['SPRING'])
            for i in range(4):
                put(4, c + 4 + i, T['ONEWAY'])
            for i in range(3):
                put(3, c + 5 + i, T['COIN'])
            c += 10
        elif k < 88 and diff >= 2:                             # conveyor
            d = T['CONVR'] if grnd(2) else T['CONVL']; cw = 5 + grnd(3)
            for i in range(cw):
                put(10, c + 1 + i, d)
            obj(9, c + 3, 1); c += cw + 3
        elif k < 92:                                           # note blocks
            put(9, c + 1, T['NOTE']); put(9, c + 5, T['NOTE'])
            for i in range(3):
                put(5, c + 2 + i, T['COIN'])
            c += 8
        elif k < 96 and diff >= 3:                             # burner
            put(9, c + 2, T['BURNER']); c += 7
        elif k < 98 and diff >= 4:                             # fire bar
            put(6, c + 3, T['FIREBAR'])
            for i in range(3):
                put(9, c + 2 + i * 2, T['COIN'])
            c += 8
        elif k < 100:                                          # pipe
            h = 2 + grnd(2)
            for i in range(h):
                put(9 - i, c + 3, T['PIPE'])
            c += 7
        elif k < 104:                                          # key then door
            put(9, c + 1, T['KEY']); put(8, c + 7, T['DOOR']); put(9, c + 7, T['DOOR'])
            for i in range(3):
                put(9, c + 9 + i, T['COIN'])
            c += 13
        elif k < 108:                                          # lift over a wide gap
            gap(c + 2, 5); put(9, c + 1, T['LIFT'])
            for i in range(4):
                put(6, c + 3 + i, T['COIN'])
            c += 13
        elif k < 111:                                          # warp pair
            put(9, c + 2, T['WARP']); warp_open = 0 if warp_open else 1; c += 5
        else:
            for i in range(w - 2):
                put(8, c + 1 + i, T['COIN'])
            c += w
    if warp_open:                                             # an unpaired warp becomes a plain pipe
        for cc in range(length - 1, -1, -1):
            for rr in range(LH):
                if t[rr][cc] == T['WARP']:
                    t[rr][cc] = T['PIPE']; cc = -1; break
    floor(max(0, length - 32), length)
    for r in range(10):
        for cc in range(length - 32, length):
            if cc >= 0 and (t[r][cc] not in SOLID or t[r][cc] == T['DOOR']) and t[r][cc] != T['START']:
                t[r][cc] = 0; o[r][cc] = 0
    put(10, length - 32, T['GROUND'])
    for cc in range(0, length - 2):                           # the closed floor makes some lifts pointless
        if t[9][cc] == T['LIFT'] and (t[10][cc + 1] or t[10][cc + 2]):
            t[9][cc] = 0
    if boss:
        # arena arch. The 2026-12-09 fix: rows 8 and 9 stay open as a doorway; the old build sealed rows 4-9.
        # If the key+door chunk landed on the arena mouth (level 5), the door IS the gate, so no arch is drawn at all:
        # that is the owner's second report (the door opened but the wall above it stayed).
        gate_door = any(t[r][cc] == T['DOOR'] for cc in range(max(0, length - 36), min(length, length - 29))
                        for r in range(LH))
        top = 8 if gate else 10
        for r in range(4, top):
            put(r, length - 33, T['AIR'] if gate_door else T['HARD'])
        if gate:
            put(8, length - 33, 0); put(9, length - 33, 0); o[8][length - 33] = 0; o[9][length - 33] = 0
    for r in range(7, 10):
        put(r, length - 6, T['GOAL'])
    if t[9][3] != T['START']:
        t[9][3] = T['START']
    return t, length, boss


def sealed_columns(t, length):
    """Columns with a wall solid from the floor (row 9) up to row 5 or higher: too tall to jump (64 px) and nothing to
    walk under."""
    return [c for c in range(4, length - 6) if t[9][c] in SOLID and t[5][c] in SOLID]


def open_gate(t, length):
    """Mirror the engine's clear_gate(): the door run, doors beside it, and the hard wall stacked right above it."""
    for c in range(length):
        for r in range(LH):
            if t[r][c] != T['DOOR']:
                continue
            a = r
            while a > 0 and t[a - 1][c] == T['DOOR']:
                a -= 1
            b = r
            while b < LH - 1 and t[b + 1][c] == T['DOOR']:
                b += 1
            for y in range(a, b + 1):
                t[y][c] = T['AIR']
            y = a - 1
            k = 0
            while y >= 0 and k < 6 and t[y][c] in (T['HARD'], T['BRICK'], T['USED']):
                t[y][c] = T['AIR']; y -= 1; k += 1


def campaign(k, gate=True):
    w, n = k // 5, k % 5
    diff = k // 4 + (1 if n == 4 else 0)
    return gen_level(1000 + k * 7919, WORLD_THEME[w], min(diff, 9), n == 4, gate)


def main():
    bad = 0
    for k in range(40):
        t, length, boss = campaign(k)
        cols = sealed_columns(t, length)
        if cols:
            bad += 1
            print('SEALED level %d (world %d-%d%s): columns %s' % (k + 1, k // 5 + 1, k % 5 + 1, ', boss' if boss else '', cols[:6]))
    print('campaign levels checked: 40, sealed: %d' % bad)
    # the door must open the level, not close it: clear every gate as the engine does and look again
    door_bad = 0
    for k in range(40):
        t, length, boss = campaign(k)
        open_gate(t, length)
        cols = sealed_columns(t, length)
        if cols:
            door_bad += 1
            print('STILL SEALED after the door level %d: columns %s' % (k + 1, cols[:6]))
    print('levels sealed after the door opens: %d' % door_bad)
    bad += door_bad
    if len(sys.argv) > 1 and sys.argv[1] == '--old':
        old = 0
        for k in range(40):
            t, length, boss = campaign(k, gate=False)
            if sealed_columns(t, length):
                old += 1
        print('with the old boss wall (rows 4-9): %d sealed' % old)
    return 1 if bad else 0


if __name__ == '__main__':
    sys.exit(main())
