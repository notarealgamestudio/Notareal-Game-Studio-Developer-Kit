"""probe3.py - look for an (x, z) pair of 16.16 words that both move when the player walks.

A world position is usually two adjacent words that change together. This walks for 60 frames and prints every
neighbour pair whose two 16.16 deltas are the same sign and inside a walking-distance range, with four words of context
so the surrounding struct is visible.
"""
import sys
import numpy as np

sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask


def main():
    p = TF(state='/tmp/tf/play.dst')
    p.cycle(30)
    a = np.frombuffer(p.raw(), dtype='<u4').copy()
    p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
    p.cycle(60)
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
    p.cycle(10)
    b = np.frombuffer(p.raw(), dtype='<u4').copy()
    p.shot('/tmp/tf/probe3.png')

    ia, ib = a.view('<i4').astype(np.int64), b.view('<i4').astype(np.int64)
    d = ib - ia
    lo, hi = 0x1000, 0x40000
    m = (np.abs(d) >= lo) & (np.abs(d) <= hi)
    both = m[:-1] & m[1:] & (np.sign(d[:-1]) == np.sign(d[1:]))
    idx = np.where(both)[0]
    print('adjacent pairs moving together: %d' % len(idx))
    for i in idx[:30]:
        ctx = ' '.join('%d' % v for v in ia[i - 4:i + 6])
        print('  %#x  d=(%+.3f, %+.3f)  ctx before: %s' % (
            0x02000000 + i * 4, d[i] / 65536.0, d[i + 1] / 65536.0, ctx))


if __name__ == '__main__':
    main()
