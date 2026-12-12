"""turn3.py - the ground turn per frame while rolling, and the turn reached from a standstill.

Part A: hold UP 60 frames, then UP and LEFT; print each frame's heading step (i >= 2, so no bogus first step).
Part B: hold LEFT for N frames at rest, release LEFT, then press UP; the heading of the straight run is the
heading the stationary turn reached, so the change between N runs over the same N difference is the rate.
A run that is blocked by the pipe moves too little; the distance is printed so those runs can be dropped.
"""
import math
import sys

sys.path.insert(0, '.')
from pg import PG
from desmume.controls import Keys, keymask

OBJ = 0x2338618
UP, LT = keymask(Keys.KEY_UP), keymask(Keys.KEY_LEFT)
p = PG('/tmp/sk8land/spine.dst')


def s32(v):
    return (v - (1 << 32)) / 65536.0 if v >= 1 << 31 else v / 65536.0


def pos():
    return s32(p.w(OBJ + 0x9c)), s32(p.w(OBJ + 0xa0)), s32(p.w(OBJ + 0xa4))


def start():
    p.emu.savestate.load_file('/tmp/sk8land/spine.dst')
    p.cycle(40)
    for _ in range(4):
        p.tap('A', n=8, gap=30)


def head(a, b):
    return math.degrees(math.atan2(b[0] - a[0], b[1] - a[1]))


# ---------- part A: per-frame turn while rolling
start()
p.emu.input.keypad_add_key(UP)
p.cycle(60)
p.emu.input.keypad_add_key(LT)
tr = []
for _ in range(22):
    p.cycle(1)
    tr.append(pos())
p.emu.input.keypad_rm_key(LT)
p.emu.input.keypad_rm_key(UP)
steps = []
for i in range(2, 22):
    d = head(tr[i - 1], tr[i]) - head(tr[i - 2], tr[i - 1])
    while d > 180:
        d -= 360
    while d < -180:
        d += 360
    steps.append(d)
    print('roll f%02d head %8.2f step %7.3f' % (i, head(tr[i - 1], tr[i]), d))
print('roll mean step %.3f over %d frames' % (sum(steps) / len(steps), len(steps)))

# ---------- part B: the turn reached from a standstill
for n in [int(a) for a in sys.argv[1:]] or [20, 30, 40, 50, 60, 70]:
    start()
    p.emu.input.keypad_add_key(LT)
    p.cycle(n)
    p.emu.input.keypad_rm_key(LT)
    p.emu.input.keypad_add_key(UP)
    tr = []
    for _ in range(12):
        p.cycle(1)
        tr.append(pos())
    p.emu.input.keypad_rm_key(UP)
    d = math.hypot(tr[11][0] - tr[1][0], tr[11][1] - tr[1][1])
    h = head(tr[1], tr[11]) if d > 0.2 else float('nan')
    print('still N=%2d head %8.2f moved %.3f  x %.3f z %.3f h %.3f' % (n, h, d, tr[11][0], tr[11][1], tr[11][2]))
