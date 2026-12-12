"""probe2.py - what moves in RAM when the player walks? Prints the strongest position-shaped changes.

Not a filter on one representation: it prints the biggest float changes and the biggest 16.16 fixed-point changes
between standing still and after a long walk, with the two words after each, so a triple (x, y, z) is visible.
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
    p.cycle(90)
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
    p.cycle(10)
    b = np.frombuffer(p.raw(), dtype='<u4').copy()
    p.shot('/tmp/tf/probe2.png')

    changed = int((a != b).sum())
    print('words changed in 90 frames of walking: %d of %d' % (changed, len(a)))

    fa, fb = a.view('<f4'), b.view('<f4')
    df = fb - fa
    ok = np.isfinite(fa) & np.isfinite(fb) & (np.abs(df) > 1.0) & (np.abs(df) < 400)
    idx = np.where(ok)[0]
    print('\nfloat moves (1..400): %d' % len(idx))
    for i in sorted(idx, key=lambda k: -abs(float(df[k])))[:12]:
        print('  %#x  %.2f -> %.2f   next: %.2f %.2f' % (
            0x02000000 + i * 4, fa[i], fb[i], fa[i + 1] if i + 1 < len(fa) else 0,
            fa[i + 2] if i + 2 < len(fa) else 0))

    ia, ib = a.view('<i4').astype(np.int64), b.view('<i4').astype(np.int64)
    di = ib - ia
    ok = np.abs(di) > 0x8000
    idx = np.where(ok)[0]
    print('\n16.16 int moves over 0.5 unit: %d' % len(idx))
    for i in sorted(idx, key=lambda k: -abs(int(di[k])))[:12]:
        print('  %#x  %d -> %d  (%+.2f u)  next: %d %d' % (
            0x02000000 + i * 4, ia[i], ib[i], di[i] / 65536.0,
            ia[i + 1] if i + 1 < len(ia) else 0, ia[i + 2] if i + 2 < len(ia) else 0))


if __name__ == '__main__':
    main()
