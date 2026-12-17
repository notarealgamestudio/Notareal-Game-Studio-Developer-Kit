#!/usr/bin/env python3
# Graphics check for Legend of Stevie (WP-7.137): pre-rendered title art, UI background, icons,
# biome terrain textures, tree/cloud/sun sprites, boss model and combat feel hooks.
import os, re, struct, subprocess, sys
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
ELF = os.path.join(ROOT, 'ds/engine/stevie3d/build/nr_stevie3d.elf')
ROM = os.path.join(ROOT, 'ds/engine/stevie3d/nr_stevie3d.nds')
SHOTS = os.path.join(ROOT, 'shots')
nm = subprocess.check_output(['/tmp/bd/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm', ELF]).decode()
sym = {m.group(2): int(m.group(1), 16) for m in re.finditer(r'([0-9a-f]+) [A-Za-z] ([\w.]+)', nm)}

emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
M = emu.memory.unsigned
def rd(n, fmt='i'):
    a = sym[n]; return struct.unpack('<' + fmt, bytes(M[a:a + struct.calcsize(fmt)]))[0]
def wr(n, v, fmt='i'):
    a = sym[n]; b = struct.pack('<' + fmt, v)
    for i, x in enumerate(b): M[a + i] = x
def wr_at(n, off, v, fmt='i'):
    a = sym[n] + off; b = struct.pack('<' + fmt, v)
    for i, x in enumerate(b): M[a + i] = x
K = {'A': Keys.KEY_A, 'B': Keys.KEY_B, 'X': Keys.KEY_X, 'Y': Keys.KEY_Y, 'START': Keys.KEY_START,
     'SELECT': Keys.KEY_SELECT, 'UP': Keys.KEY_UP, 'DOWN': Keys.KEY_DOWN, 'LEFT': Keys.KEY_LEFT, 'RIGHT': Keys.KEY_RIGHT}
def hold(keys, n):
    for k in keys: emu.input.keypad_add_key(keymask(K[k]))
    for _ in range(n): emu.cycle(with_joystick=False)
    for k in keys: emu.input.keypad_rm_key(keymask(K[k]))
def press(k, n=10, settle=12):
    hold([k], n)
    for _ in range(settle): emu.cycle(with_joystick=False)
def cycles(n):
    for _ in range(n): emu.cycle(with_joystick=False)
def wait_for(cond, maxc=600):
    for i in range(maxc):
        emu.cycle(with_joystick=False)
        if cond(): return i
    print('TIMEOUT wait_for'); return -1
def fail(msg):
    print('FAIL:', msg); sys.exit(1)
def check(cond, msg):
    print(('ok  ' if cond else 'FAIL ') + msg)
    if not cond: fail(msg)
haddr = sym['H']
HS = None
def hgt(x, z):
    ix = max(0, min(192, int(round((x + 192.0) / 2.0))))
    iz = max(0, min(192, int(round((z + 192.0) / 2.0))))
    return HS[iz * 193 + ix] / 64.0
def tp(x, z, cam=0.0):
    wr('px', x, 'f'); wr('pz', z, 'f'); wr('py', hgt(x, z) + 0.05, 'f')
    wr('vy', 0.0, 'f'); wr('camyaw', cam, 'f'); M[sym['onground']] = 1
    cycles(4)
def grab(name):
    img = emu.screenshot().convert('RGB')
    img.save(os.path.join(SHOTS, name + '.png'))
    return img
def count_near(img, box, col, tol=28):
    x0, y0, x1, y1 = box
    n = 0; px = img.load()
    for y in range(y0, y1):
        for x in range(x0, x1):
            r, g, b = px[x, y]
            if abs(r - col[0]) <= tol and abs(g - col[1]) <= tol and abs(b - col[2]) <= tol: n += 1
    return n
def rgb15(r, g, b): return (r * 8, g * 8, b * 8)
BOT = 192

print('waiting boot...')
wait_for(lambda: rd('frames') >= 2, 300)
wait_for(lambda: rd('menuPage') == 0, 300)
cycles(4)
title = grab('gfx_title')
check(count_near(title, (0, BOT + 0, 256, BOT + 100), rgb15(2, 5, 14), 40) > 500, 'title art draws the pre-rendered blue sky')
check(count_near(title, (160, BOT + 20, 240, BOT + 100), rgb15(31, 30, 25), 40) > 200, 'title art draws the pre-rendered sun')
check(count_near(title, (0, BOT + 130, 256, BOT + 192), rgb15(1, 3, 1), 40) > 500, 'title art draws the dark green foreground')
check(rd('grassTex') != 0 and rd('treeTex') != 0 and rd('cloudTex') != 0 and rd('sunTex') != 0, 'pre-rendered textures uploaded (grass, tree, cloud, sun IDs set)')

wait_for(lambda: rd('menuPage') == 1, 300)
cycles(20)
press('A')
check(rd('in_menu') == 0, 'A starts a new game')
HS = struct.unpack('<%dh' % (193 * 193), bytes(M[haddr:haddr + 193 * 193 * 2]))
# Skip the opening cutscene and move away from Old Man Steve for clean world shots.
if rd('cutMode') != 0: press('B'); cycles(4)
tp(0.0, 32.0); cycles(24)
spawn = grab('gfx_spawn')
check(count_near(spawn, (0, 0, 256, 120), rgb15(1, 2, 0), 30) > 500, 'spawn terrain uses the pre-rendered grass tile')
check(count_near(spawn, (0, 0, 256, 120), rgb15(2, 9, 4), 30) > 80, 'tree billboards draw dark pine green')
check(count_near(spawn, (0, BOT + 0, 256, BOT + 192), rgb15(1, 1, 3), 30) > 1000, 'bottom screen uses the pre-rendered UI background')
check(count_near(spawn, (0, BOT + 30, 3, BOT + 190), rgb15(18, 15, 6), 40) > 30, 'UI background draws the gold frame')
check(count_near(spawn, (8, BOT + 44, 20, BOT + 56), rgb15(26, 27, 29), 40) > 2, 'inventory draws the pre-rendered sword icon')
check(count_near(spawn, (8, BOT + 57, 20, BOT + 69), rgb15(8, 13, 21), 40) > 2, 'inventory draws the pre-rendered shield icon')
check(rd('polyCount') < 2048 and rd('vertCount') < 6144, 'spawn frame stays under the DS polygon/vertex budget')

# Desert biome.
tp(-170.0, 30.0); cycles(24)
desert = grab('gfx_desert')
check(count_near(desert, (0, 0, 256, 140), rgb15(20, 12, 5), 30) > 300, 'desert sector uses the pre-rendered sand tile')

# Ashen wilds.
tp(-150.0, -80.0); cycles(24)
ash = grab('gfx_ash')
check(count_near(ash, (0, 0, 256, 140), rgb15(3, 3, 2), 20) > 500, 'ashen sector uses the pre-rendered ash tile')

# Starfall Spire stone.
tp(150.0, -80.0); cycles(24)
stone = grab('gfx_stone')
check(count_near(stone, (0, 0, 256, 140), rgb15(8, 10, 7), 22) > 500, 'Starfall sector uses the pre-rendered stone tile')

# Highest point -> snow tile.
hs = HS
best = None; besth = -9999
for sz in range(16):
    for sx in range(16):
        hx = sx * 12 + 6; hz = sz * 12 + 6
        v = hs[hz * 193 + hx]
        if v > besth: besth = v; best = (hx, hz)
bx, bz = best
wx = bx * 2.0 - 192.0; wz = bz * 2.0 - 192.0
tp(wx, wz); cycles(24)
snow = grab('gfx_snow')
check(besth / 64.0 > 30.0, 'found a high snow sector (%.1f m)' % (besth / 64.0))
check(count_near(snow, (0, 40, 256, 140), rgb15(16, 18, 19), 24) > 200, 'high point uses the pre-rendered snow tile')

# Boss model and hit sparks.
tp(0.0, -52.0, 0.0)
wr('storyFlags', 2 | 4 | 1, 'i'); wr('hollowState', 1, 'i'); wr('hollowT', 0.0, 'f')
wr('hollowX', 0.0, 'f'); wr('hollowZ', -54.5, 'f'); wr('hollowHp', 300, 'i'); wr('yaw', 0.0, 'f'); wr('campitch', 0.30, 'f')
cycles(12)
boss = grab('gfx_boss')
check(count_near(boss, (60, 20, 200, 120), rgb15(11, 5, 17), 34) > 60, 'Hollow King model draws its dark robe')
check(count_near(boss, (60, 10, 200, 100), rgb15(25, 19, 4), 34) > 10, 'Hollow King model draws its gold crown')
press('A', 8, 18)
check(rd('sparkT', 'f') > 0.0 or rd('hitStop', 'f') > 0.0 or rd('shakeT', 'f') > 0.0, 'a sword hit starts hit-stop, shake or sparks')

# Inventory and story pages.
wr('storyFlags', 1, 'i'); wr('hollowState', 0, 'i')
tp(0.0, 32.0); cycles(20)
inv = grab('gfx_inventory')
check(count_near(inv, (8, BOT + 44, 20, BOT + 56), rgb15(26, 27, 29), 40) > 2, 'inventory page keeps the sword icon')
wr('page', 5, 'i'); cycles(20)
story = grab('gfx_story_page')
check(count_near(story, (0, BOT + 0, 256, BOT + 192), rgb15(1, 1, 3), 30) > 1000, 'story page uses the pre-rendered UI background')
check(count_near(story, (0, BOT + 30, 3, BOT + 190), rgb15(18, 15, 6), 40) > 30, 'story page keeps the gold frame')
print('all graphics checks passed')
