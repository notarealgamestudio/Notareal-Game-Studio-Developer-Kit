"""Wait out the entrance, then try to walk and hit, photographing each step."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/t4.dst')
p.cycle(300)
p.shot('/tmp/wr/w0.png')
p.cycle(60, 'UP')
p.shot('/tmp/wr/w1.png')
p.cycle(60)
p.shot('/tmp/wr/w2.png')
for k in range(4):
    p.tap('B', 6, 26)
    p.cycle(40)
    p.shot('/tmp/wr/h%d.png' % k)
p.save('/tmp/wr/match_a.dst')
print('done')
