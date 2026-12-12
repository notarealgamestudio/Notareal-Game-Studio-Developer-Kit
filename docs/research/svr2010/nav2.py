"""Into the main menu with long waits (the menus are slow to load). Keeps a savestate once a menu is on screen."""
import sys
sys.path.insert(0, __file__.rsplit('/', 1)[0])
from svr import SVR

p = SVR(state=None, boot_frames=500)
p.tap('START', 10, 120)
p.cycle(240)
p.shot('/tmp/wr/m1.png')
p.tap('START', 10, 120)
p.cycle(300)
p.shot('/tmp/wr/m2.png')
p.cycle(180)
p.shot('/tmp/wr/m3.png')
p.save('/tmp/wr/menu.dst')
print('done')
