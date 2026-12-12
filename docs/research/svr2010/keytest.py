"""From the title savestate: which key leaves it? Try START, A and a touch, photographing after each."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/menu.dst')
p.cycle(30)
p.tap('START', 30, 150)
p.cycle(180)
p.shot('/tmp/wr/k_start.png')
p.tap('A', 30, 150)
p.cycle(180)
p.shot('/tmp/wr/k_a.png')
p.touch(128, 150)
p.cycle(180)
p.shot('/tmp/wr/k_touch.png')
print('done')
