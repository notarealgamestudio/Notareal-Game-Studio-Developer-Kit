"""Title -> MAIN MENU -> Play -> One-on-One -> next screens. Photograph and save a state at each step."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state='/tmp/wr/menu.dst')
p.cycle(20)
p.tap('START', 20, 120); p.cycle(120)
p.shot('/tmp/wr/s1.png'); p.save('/tmp/wr/s1.dst')
p.tap('A', 20, 120); p.cycle(120)
p.shot('/tmp/wr/s2.png'); p.save('/tmp/wr/s2.dst')
p.tap('A', 20, 150); p.cycle(150)
p.shot('/tmp/wr/s3.png'); p.save('/tmp/wr/s3.dst')
p.tap('A', 20, 200); p.cycle(200)
p.shot('/tmp/wr/s4.png'); p.save('/tmp/wr/s4.dst')
print('done')
