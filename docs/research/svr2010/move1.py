"""Film a move: one screenshot a frame, then measure the screen change per frame to find its length and impact."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
import numpy as np
from PIL import Image
from svr import SVR
from desmume.controls import Keys, keymask

p = SVR(state='/tmp/wr/match_j.dst')
p.cycle(60)
# baseline: three frames of standing still
for k in range(3):
    p.shot('/tmp/wr/mv_%02d.png' % k); p.cycle(1)
p.emu.input.keypad_add_key(keymask(Keys.KEY_A))
p.cycle(4)
p.emu.input.keypad_rm_key(keymask(Keys.KEY_A))
p.shot('/tmp/wr/mv_03.png')
for k in range(4, 44):
    p.cycle(1)
    p.shot('/tmp/wr/mv_%02d.png' % k)
print('filmed')

imgs = [np.asarray(Image.open('/tmp/wr/mv_%02d.png' % k).convert('L'), dtype=np.float32) for k in range(44)]
base = imgs[0]
print('frame  mean|diff| vs frame 0')
for k, im in enumerate(imgs):
    print('  %2d  %.2f' % (k, float(np.abs(im - base).mean())))
