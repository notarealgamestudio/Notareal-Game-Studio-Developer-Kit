"""The touch screen says X Remove: press X to clear the card panel, then try strikes again."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/match_k.dst')
p.cycle(30)
p.tap('X', 10, 60)
p.cycle(60)
p.shot('/tmp/wr/cf0.png')


def bars():
    im = np.asarray(p.emu.screenshot().convert('RGB'), dtype=np.int16)
    b = (im[2:7].sum(2) > 380)
    return int(b[:, :128].sum()), int(b[:, 128:].sum())


print('bars after X', bars())
base = bars()
for f in range(220):
    if f % 6 == 0:
        p.emu.input.keypad_add_key(keymask(Keys.KEY_A))
    if f % 6 == 3:
        p.emu.input.keypad_rm_key(keymask(Keys.KEY_A))
    p.cycle(1)
    l, r = bars()
    if abs(l - base[0]) > 4 or abs(r - base[1]) > 4:
        print('  f%03d left %d right %d (start %d %d)' % (f, l, r, base[0], base[1]))
p.shot('/tmp/wr/cf1.png')
print('done')
