"""Stand and throw strikes; watch the health bands on the top screen for a real drop, frame by frame."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/match_h.dst')
p.cycle(90)


def bars():
    im = np.asarray(p.emu.screenshot().convert('RGB'), dtype=np.int16)
    b = (im[2:7].sum(2) > 380)
    return int(b[:, :128].sum()), int(b[:, 128:].sum())


rows = []
for f in range(400):
    if f % 6 == 0:
        p.emu.input.keypad_add_key(keymask(Keys.KEY_A))
    if f % 6 == 3:
        p.emu.input.keypad_rm_key(keymask(Keys.KEY_A))
    p.cycle(1)
    rows.append((f,) + bars())
base = rows[0]
print('start bars', base)
for f, l, r in rows:
    if abs(l - base[1]) > 4 or abs(r - base[2]) > 4:
        print('  f%03d left %d (start %d)  right %d (start %d)' % (f, l, base[1], r, base[2]))
p.shot('/tmp/wr/hit_end.png')
p.save('/tmp/wr/match_k.dst')
print('done')
