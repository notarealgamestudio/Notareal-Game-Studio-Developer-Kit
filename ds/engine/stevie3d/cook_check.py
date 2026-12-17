#!/usr/bin/env python3
# Cooking check for Legend of Stevie (WP-7.129): picks, named recipes, cookbook page, save/reload, dish effects, regrow.
import os, re, struct, subprocess, sys
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..', '..'))
ELF = os.path.join(ROOT, 'ds/engine/stevie3d/build/nr_stevie3d.elf')
ROM = os.path.join(ROOT, 'ds/engine/stevie3d/nr_stevie3d.nds')
nm = subprocess.check_output(['/tmp/bd/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm', ELF]).decode()
sym = {m.group(2): int(m.group(1), 16) for m in re.finditer(r'([0-9a-f]+) [A-Za-z] ([\w.]+)', nm)}

emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
M = emu.memory.unsigned
def rd(n, fmt='i'):
    a = sym[n]; return struct.unpack('<' + fmt, bytes(M[a:a + struct.calcsize(fmt)]))[0]
def wr(n, v, fmt='i'):
    a = sym[n]; b = struct.pack('<' + fmt, v)
    for i, x in enumerate(b): M[a + i] = x
def rstr(n):
    a = sym[n]; b = bytearray()
    for i in range(64):
        c = M[a + i]
        if c == 0: break
        b.append(c)
    return b.decode('ascii', 'replace')
def bytes_at(n, k): return list(bytes(M[sym[n]:sym[n] + k]))
def shot(name): emu.screenshot().convert('RGB').save('/tmp/stv_' + name + '.png')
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
def tp(x, z):
    wr('px', x, 'f'); wr('pz', z, 'f'); wr('vy', 0.0, 'f'); M[sym['onground']] = 1
    cycles(4)

print('waiting boot...')
wait_for(lambda: rd('frames') >= 3, 300)
wait_for(lambda: rd('menuPage') == 1, 500)
cycles(20)
press('A')
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'A starts new game in slot 0')
if rd('cutMode') != 0: press('B'); cycles(4)
cycles(20)
check(bytes_at('ingState', 6) == [0, 0, 0, 0, 0, 0] and bytes_at('dishCount', 6) == [0, 0, 0, 0, 0, 0],
      'new game: all six ingredients ready, no dishes')

# --- pick two ingredients (MEADOW HERB -6,27 and HEART BEET 30,-36)
tp(-6.0, 27.0); cycles(20)
check(bytes_at('ingState', 6)[0] == 1, 'walking onto MEADOW HERB puts it in the bag')
check('PICKED MEADOW HERB' in rstr('msgBuf'), 'pickup message names the ingredient: ' + rstr('msgBuf'))
tp(30.0, -36.0); cycles(20)
check(bytes_at('ingState', 6)[5] == 1, 'walking onto HEART BEET puts it in the bag')
check('PICKED HEART BEET' in rstr('msgBuf'), 'second pickup message: ' + rstr('msgBuf'))
shot('cook_inv_picked')

# --- campfire cooks the matching named recipe
tp(-9.0, 14.0); cycles(160)
check(bytes_at('dishCount', 6)[0] == 1, 'campfire cooks HEARTY STEW from herb + beet (dish count 1)')
st = bytes_at('ingState', 6)
check(st[0] == 2 and st[5] == 2, 'both ingredients consumed and regrowing (states %s)' % st)
check('COOKED HEARTY STEW' in rstr('msgBuf'), 'cook message names the dish: ' + rstr('msgBuf'))

# a second pair in the bag cooks the next recipe (SPICY SKEWER: SUN PEPPER + STOUT SHROOM)
M[sym['ingState'] + 1] = 1; M[sym['ingState'] + 2] = 1
cycles(160)
check(bytes_at('dishCount', 6)[1] == 1, 'campfire cooks SPICY SKEWER from pepper + shroom')
st = bytes_at('ingState', 6)
check(st[1] == 2 and st[2] == 2, 'pepper and shroom consumed (states %s)' % st)
check('COOKED SPICY SKEWER' in rstr('msgBuf'), 'second cook message: ' + rstr('msgBuf'))
shot('cook_inv_cooked')

# --- save, return to menu, reload slot 1: cooking state must come back
tp(0.0, 18.0); cycles(5)
press('START'); cycles(10)
check(rd('paused') == 1, 'START pauses')
press('DOWN'); press('A'); cycles(40)
check(rd('in_menu') == 1 and rd('menuPage') == 1, 'RETURN TO MENU saves and shows the slot picker')
press('A'); cycles(40)
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'slot 1 reloads')
check(bytes_at('dishCount', 6)[0] == 1 and bytes_at('dishCount', 6)[1] == 1, 'dishes restored after reload: %s' % bytes_at('dishCount', 6))
st = bytes_at('ingState', 6)
check(st[0] == 2 and st[1] == 2 and st[2] == 2 and st[5] == 2, 'ingredient states restored after reload: %s' % st)

# --- cookbook page: two ingredients in the bag make STORM TONIC ready
tp(-58.0, 50.0); cycles(5)   # away from the fire, the patrol posts and the memories
M[sym['ingState'] + 3] = 1; M[sym['ingState'] + 4] = 1
cycles(10)
for _ in range(4): press('SELECT')
check(rd('page') == 6, 'SELECT cycles to the COOK page (index 6)')
cycles(20)
shot('cook_page')
press('SELECT'); cycles(10)
check(rd('page') == 0, 'SELECT returns from COOK to INV')

# --- dishes auto-eat at low HP: HEARTY STEW first (heal 70, heart +1), then SPICY SKEWER (cold guard 90)
wr('hp', 20.0, 'f'); wr('stamina', 10.0, 'f'); cycles(15)
check(bytes_at('dishCount', 6)[0] == 0 and bytes_at('dishCount', 6)[1] == 1, 'low HP eats one dish (HEARTY STEW)')
check(abs(rd('maxhp', 'f') - 110.0) < 0.01, 'HEARTY STEW grants a bonus heart: maxhp %.1f' % rd('maxhp', 'f'))
check(abs(rd('hp', 'f') - 100.0) < 0.01, 'HEARTY STEW heals 70 + 10 heart: hp %.1f' % rd('hp', 'f'))
check('ATE HEARTY STEW' in rstr('msgBuf'), 'eat message: ' + rstr('msgBuf'))
shot('cook_inv_ate_hearty')
wr('hp', 20.0, 'f'); wr('stamina', 10.0, 'f'); cycles(15)
check(bytes_at('dishCount', 6)[1] == 0, 'second low HP eats SPICY SKEWER')
check(rd('coldShieldT', 'f') > 85.0, 'SPICY SKEWER grants cold guard: %.1f s' % rd('coldShieldT', 'f'))
check(38.0 <= rd('stamina', 'f') < 56.0, 'SPICY SKEWER restores 30 stamina on top of passive regen: %.1f' % rd('stamina', 'f'))
check('COLD GUARD 90S' in rstr('msgBuf'), 'cold guard message: ' + rstr('msgBuf'))
cycles(20)
shot('cook_inv_cold_guard')

# --- regrow: used ingredients come back once their timer passes the regrow time
base = sym['ingT']
for i, s in enumerate(bytes_at('ingState', 6)):
    if s == 2:
        for j, b in enumerate(struct.pack('<f', 59.0)): M[base + i * 4 + j] = b
cycles(100)
st = bytes_at('ingState', 6)
check(st[0] == 0 and st[1] == 0 and st[2] == 0 and st[5] == 0, 'used ingredients regrow to ready: %s' % st)
check(st[3] == 1 and st[4] == 1, 'bag ingredients stay in the bag: %s' % st)
print('all cooking checks passed')
