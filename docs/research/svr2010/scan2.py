"""Walk the player for a second and list the biggest believable moves in float, 1.3.12 and 16.16."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/match_h.dst')
p.cycle(60)
a = np.frombuffer(p.raw(), dtype='<u4').copy()
p.cycle(70, 'UP')
b = np.frombuffer(p.raw(), dtype='<u4').copy()
p.shot('/tmp/wr/j1.png')

fa = a.view('<f4'); fb = b.view('<f4')
ia = a.astype(np.int64); ib = b.astype(np.int64)
di = ib - ia
print('words changed', int((a != b).sum()))

with np.errstate(invalid='ignore', over='ignore'):
    fd = fb - fa
    ok = np.isfinite(fa) & np.isfinite(fb) & (np.abs(fd) > 0.05) & (np.abs(fa) < 200) & (np.abs(fb) < 200)
    idx = np.where(ok)[0]
    idx = idx[np.argsort(-np.abs(fd[idx]))][:12]
    print('--- float, biggest ---')
    for i in idx:
        print('  %#x  %.3f -> %.3f' % (0x02000000 + i * 4, fa[i], fb[i]))

ad = np.abs(di)
ok = (ad > 100) & (ad < 20000) & (np.abs(ia) < 819200) & (np.abs(ib) < 819200)
idx = np.where(ok)[0]
idx = idx[np.argsort(-ad[idx])][:12]
print('--- 1.3.12 fixed, biggest ---')
for i in idx:
    print('  %#x  %d -> %d  (%.3f units)' % (0x02000000 + i * 4, ia[i], ib[i], di[i] / 4096.0))

ok = (ad > 1600) & (ad < 320000) & (np.abs(ia) < 13107200) & (np.abs(ib) < 13107200)
idx = np.where(ok)[0]
idx = idx[np.argsort(-ad[idx])][:12]
print('--- 16.16 fixed, biggest ---')
for i in idx:
    print('  %#x  %d -> %d  (%.3f units)' % (0x02000000 + i * 4, ia[i], ib[i], di[i] / 65536.0))
p.save('/tmp/wr/match_i.dst')
print('done')
