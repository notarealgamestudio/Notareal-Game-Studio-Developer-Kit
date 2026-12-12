"""verify1.py - are 0x22d3154 and 0x22d31e4 the two wrestlers? Watch them for 120 frames.

Two wrestlers stay within a few units of each other and move around the ring. Two random joints would not hold that.
"""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import math
from svr import SVR

p = SVR(state='/tmp/wr/live.dst')
p.cycle(20)
A, B = 0x22d3154, 0x22d31e4


def v(a):
    return [p.i(a + 4 * k) / 4096.0 for k in range(3)]


for k in range(20):
    a, b = v(A), v(B)
    d = math.dist(a, b)
    print('f%03d  A (%.2f, %.2f, %.2f)  B (%.2f, %.2f, %.2f)  apart %.2f' % (k * 6, a[0], a[1], a[2], b[0], b[1], b[2], d))
    p.cycle(6)
