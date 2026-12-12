"""stream_probe.py - how much of main RAM is rewritten a frame, and how big the biggest contiguous rewrite is.

World streaming shows up as large contiguous runs of bytes that change together. This compares consecutive frames while
the player stands still and while he walks, and prints the total changed bytes plus the longest contiguous runs.
"""
import sys
import numpy as np

sys.path.insert(0, '.')
from tf import TF
from desmume.controls import Keys, keymask


def runs(mask):
    """yield (start_index, length) for every run of True."""
    out = []
    start = None
    for i, v in enumerate(mask):
        if v and start is None:
            start = i
        elif not v and start is not None:
            out.append((start, i - start))
            start = None
    if start is not None:
        out.append((start, len(mask) - start))
    return out


def report(tag, p):
    a = np.frombuffer(p.raw(), dtype='<u1').copy()
    p.cycle(1)
    b = np.frombuffer(p.raw(), dtype='<u1').copy()
    ch = a != b
    total = int(ch.sum())
    rs = sorted(runs(ch), key=lambda r: -r[1])[:6]
    print('%s: %d bytes changed in one frame' % (tag, total))
    for s, n in rs:
        print('   run %6d bytes at %#x' % (n, 0x02000000 + s))


def main():
    p = TF(state='/tmp/tf/play.dst')
    p.cycle(40)
    report('standing still', p)
    report('standing still', p)
    p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
    p.cycle(30)
    report('walking', p)
    report('walking', p)
    p.cycle(30)
    report('walking', p)
    p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
    p.shot('/tmp/tf/stream.png')


if __name__ == '__main__':
    main()
