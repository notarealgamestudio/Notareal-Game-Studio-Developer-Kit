"""Second entrance ends; then walk and look for a steady ramp (a wrestler position)."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/match_f.dst')
p.cycle(900); p.shot('/tmp/wr/g1.png')
p.save('/tmp/wr/match_g.dst')
p.cycle(120)
p.shot('/tmp/wr/g2.png')
p.emu.input.keypad_add_key(keymask(Keys.KEY_UP))
snaps = [np.frombuffer(p.raw(), dtype='<u4').copy()]
for k in range(4):
    p.cycle(25)
    snaps.append(np.frombuffer(p.raw(), dtype='<u4').copy())
p.emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
A = np.stack(snaps).view('<f4')
d = np.diff(A, axis=0)
sgn = np.sign(d)
with np.errstate(invalid='ignore'):
    same = ((sgn == sgn[0:1]) | (sgn == 0)).all(0)
    step = np.abs(d).max(0); mn = np.abs(d).min(0)
    sel = same & (mn > 0.003) & (step < 3.0) & np.isfinite(A).all(0) & (np.abs(A).max(0) < 500)
idx = np.where(sel)[0]
print('steady ramps', len(idx))
for s, i in sorted(((float(step[i]), int(i)) for i in idx), reverse=True)[:15]:
    print('  %#x step %.3f : %s' % (0x02000000 + i * 4, s, ' '.join('%.2f' % v for v in A[:, i])))
p.shot('/tmp/wr/g3.png')
print('done')
