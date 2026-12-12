"""From the boot cards into the main menu: photograph every step and keep a savestate at the title."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state=None, boot_frames=500)
p.tap('START', 8, 50)
p.cycle(60)
p.shot('/tmp/wr/n1.png')
p.tap('START', 8, 80)
p.cycle(90)
p.shot('/tmp/wr/n2.png')
p.save('/tmp/wr/title.dst')
p.tap('A', 8, 120)
p.shot('/tmp/wr/n3.png')
print('done')
