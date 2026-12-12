"""Live match: clear the card panel with X, throw one strike, and watch the health band frame by frame."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/match_k.dst')
p.cycle(30)
p.tap('X', 10, 60)
p.cycle(90)
p.save('/tmp/wr/live.dst')


def bars():
    im = np.asarray(p.emu.screenshot().convert('RGB'), dtype=np.int16)
    b = (im[2:8].sum(2) > 380)
    return int(b[:, :128].sum()), int(b[:, 128:].sum())


clock = p.w(0x216968c)
rows = [bars()]
p.cycle(1)
for f in range(2):
    rows.append(bars()); p.cycle(1)
p.emu.input.keypad_add_key(keymask(Keys.KEY_A))
for f in range(4):
    rows.append(bars()); p.cycle(1)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_A))
for f in range(60):
    rows.append(bars()); p.cycle(1)
print('clock before %d after %d (frames %d)' % (clock, p.w(0x216968c), (p.w(0x216968c) - clock)))
print('f  left right')
for f, (l, r) in enumerate(rows):
    print('%2d %4d %5d' % (f, l, r))
p.shot('/tmp/wr/mv2_end.png')
p.save('/tmp/wr/live2.dst')
print('done')
