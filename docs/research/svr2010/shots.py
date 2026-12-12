"""Boot the ROM and photograph the first few seconds, so the menu path can be read off the screens."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state=None)
for k in range(8):
    p.cycle(60)
    p.shot('/tmp/wr/boot_%02d.png' % k)
    print('shot', k, 'frame', (k + 1) * 60)
