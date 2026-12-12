"""From SELECT SUPERSTAR (Triple H vs John Cena) into the match. Photograph and save each step."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/s4.dst')
p.cycle(20)
for k in range(5):
    p.tap('A', 20, 200); p.cycle(200)
    p.shot('/tmp/wr/t%d.png' % k)
    p.save('/tmp/wr/t%d.dst' % k)
print('done')
