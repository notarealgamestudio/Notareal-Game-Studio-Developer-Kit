"""probe6.py - where do the walk-only words live? A camera or a player position is a small cluster, not a whole page.

Prints a 4 KB page histogram of the words that change while walking but not while standing, then dumps the busiest
pages as 16.16 words over four frames so a struct can be recognised by eye.
"""
import sys
import numpy as np

sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask

PAGES = 8


def main():
    p = TF(state='/tmp/tf/play.dst')
    p.cycle(30)
    s0 = np.frombuffer(p.raw(), dtype='<u4').copy()
    p.cycle(20)
    s1 = np.frombuffer(p.raw(), dtype='<u4').copy()
    still = s0 != s1

    p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
    snaps = []
    for _ in range(4):
        p.cycle(8)
        snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
    A = np.stack(snaps)
    moved = (A[0] != A[-1]) & ~still
    idx = np.where(moved)[0]
    print('walk-only words: %d' % len(idx))

    pages = {}
    for i in idx:
        pages[(0x02000000 + i * 4) & ~0xFFF] = pages.get((0x02000000 + i * 4) & ~0xFFF, 0) + 1
    top = sorted(pages.items(), key=lambda kv: -kv[1])[:PAGES]
    print('busiest 4 KB pages:')
    for pg, c in top:
        print('  %#x  %d words' % (pg, c))

    I = A.astype(np.int64)
    for pg, c in top[:4]:
        print('\n--- page %#x (16.16) ---' % pg)
        for i in idx:
            a = 0x02000000 + i * 4
            if (a & ~0xFFF) != pg:
                continue
            print('  %#x  %s' % (a, ' '.join('%d' % v for v in I[:, i])))


if __name__ == '__main__':
    main()
