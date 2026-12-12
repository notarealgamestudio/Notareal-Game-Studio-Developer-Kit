"""Advance the boot cards and photograph what comes next."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state=None, boot_frames=500)
for k in range(6):
    p.tap('START', 8, 40)
    p.cycle(60)
    p.shot('/tmp/wr/start_%02d.png' % k)
    print('shot', k)
