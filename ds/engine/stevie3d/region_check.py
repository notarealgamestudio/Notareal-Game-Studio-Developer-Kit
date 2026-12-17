#!/usr/bin/env python3
# Region check for Legend of Stevie (WP-7.133): eight named regions, discovery banner, tokens, spin attack, save.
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
    cycles(2)

# Foe layout: 10 floats (x,z,y,yaw,t,anim,hurt,lost,guard,gcd), 6 ints (hp,state,post,kind,guarding,broke),
# 3 bytes (elem,camp,campSlot), pad, 2 floats (elemT,burnAcc). Size 76.
FOE_SZ = 76
def foe_f(i, off): return struct.unpack('<f', bytes(M[sym['foe'] + i * FOE_SZ + off:sym['foe'] + i * FOE_SZ + off + 4]))[0]
def foe_i(i, off): return struct.unpack('<i', bytes(M[sym['foe'] + i * FOE_SZ + off:sym['foe'] + i * FOE_SZ + off + 4]))[0]
def foe_x(i): return foe_f(i, 0)
def foe_z(i): return foe_f(i, 4)
def foe_hp(i): return foe_i(i, 40)
def set_foe(i, hp, state, t):
    a = sym['foe'] + i * FOE_SZ
    for off, fmt, val in ((40, '<i', hp), (44, '<i', state), (16, '<f', t)):
        b = struct.pack(fmt, val)
        for k, x in enumerate(b): M[a + off + k] = x
def region_mask(): return M[sym['regionMask']]
def token_mask(): return M[sym['tokenMask']]
def popcount(v): return bin(v).count('1')
REGIONS = [("SUNKEN DESERT", -150.0, 60.0), ("WHISPER GROVE", -60.0, 70.0), ("PLATEAU HEART", 40.0, 80.0),
           ("GREENWILD GROVE", 150.0, 60.0), ("ASHEN WILDS", -150.0, -80.0), ("TOWER HILLS", -60.0, -80.0),
           ("SOUTH FIELDS", 40.0, -80.0), ("STARFALL SPIRE", 150.0, -80.0)]
# Test points inside each region, away from its token.
POINTS = [(-144.0, 100.0), (-48.0, 100.0), (48.0, 100.0), (144.0, 100.0),
          (-144.0, -100.0), (-48.0, -100.0), (48.0, -100.0), (144.0, -100.0)]

print('waiting boot...')
wait_for(lambda: rd('frames') >= 3, 300)
wait_for(lambda: rd('menuPage') == 1, 500)
cycles(20)
press('A')
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'A starts new game in slot 0')
if rd('cutMode') != 0: press('B'); cycles(4)
cycles(10)
check(region_mask() == 0x04 and rd('regionCur') == 2, 'new game discovers spawn region 2 PLATEAU HEART (mask 0x%02x)' % region_mask())
check('REGION: PLATEAU HEART' in rstr('msgBuf'), 'spawn region banner: ' + rstr('msgBuf'))
check(token_mask() == 0 and rd('spinUnlocked') == 0, 'new game: no tokens, spin attack locked')

# --- 1) Before the tokens, holding A is a normal heavy swing (not a spin), and it misses a foe behind Ash
fx, fz = foe_x(0), foe_z(0)
set_foe(0, 100, 5, 5.0)
tp(fx, fz + 1.5); wr('yaw', 3.14159, 'f'); cycles(2)
hold(['A'], 40); cycles(8)
wr('yaw', 3.14159, 'f')   # aim assist turned toward the foe; face away before the hit window
check(rd('swHeavy') == 1 and rd('swT', 'f') > 0.0, 'before unlock a long A hold is a heavy swing (swHeavy %d)' % rd('swHeavy'))
for _ in range(120):
    emu.cycle(with_joystick=False)
    if rd('swT', 'f') <= 0.0: break
check(foe_hp(0) == 100, 'heavy swing facing away does not hit the foe behind Ash (hp %d)' % foe_hp(0))

# --- 2) Walking into each of the eight regions shows its name and marks it discovered
for i, (name, tx, tz) in enumerate(REGIONS):
    x, z = POINTS[i]
    tp(x, z); cycles(4)
    check(rd('regionCur') == i and (region_mask() >> i) & 1, 'region %d %s discovered (mask 0x%02x)' % (i + 1, name, region_mask()))
    check('REGION: ' + name in rstr('msgBuf'), 'region %d banner: %s' % (i + 1, rstr('msgBuf')))
    if i == 0: cycles(20); shot('region_banner')
check(region_mask() == 0xFF, 'all eight regions discovered (mask 0x%02x)' % region_mask())

# --- 3) Collect one token per region; the eighth unlocks the spin attack
for i, (name, tx, tz) in enumerate(REGIONS):
    tp(tx, tz); cycles(4)
    check((token_mask() >> i) & 1 and popcount(token_mask()) == i + 1,
          'token %d/8 collected in %s (mask 0x%02x)' % (i + 1, name, token_mask()))
    if i < 7:
        check(rd('spinUnlocked') == 0 and 'REGION TOKEN %d/8' % (i + 1) in rstr('msgBuf'),
              'token %d message: %s' % (i + 1, rstr('msgBuf')))
    else:
        check(rd('spinUnlocked') == 1 and 'SPIN ATTACK UNLOCKED' in rstr('msgBuf'),
              'eighth token unlocks spin attack: ' + rstr('msgBuf'))
        cycles(12); shot('region_token_unlock')

# --- 4) Spin attack works with A: 360-degree hit on a foe behind Ash
set_foe(0, 100, 5, 5.0)
tp(fx, fz + 1.5); wr('yaw', 3.14159, 'f'); cycles(2)
hold(['A'], 100); cycles(8)
wr('yaw', 3.14159, 'f')   # face away: the spin still hits all around
check(rd('swHeavy') == 2 and rd('swT', 'f') > 0.0, 'long A hold starts the spin attack (swHeavy %d)' % rd('swHeavy'))
cycles(10); shot('region_spin')
for _ in range(120):
    emu.cycle(with_joystick=False)
    if rd('swT', 'f') <= 0.0: break
check(foe_hp(0) == 64, 'spin attack hits the foe behind Ash for heavy damage (hp %d)' % foe_hp(0))

# --- 5) Save, return to menu, reload: regions, tokens and spin unlock come back
tp(0.0, 18.0); cycles(5)
press('START'); cycles(10)
check(rd('paused') == 1, 'START pauses')
press('DOWN'); press('A'); cycles(40)
check(rd('in_menu') == 1 and rd('menuPage') == 1, 'RETURN TO MENU saves and shows the slot picker')
press('A'); cycles(40)
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'slot 1 reloads')
check(region_mask() == 0xFF and token_mask() == 0xFF, 'regions and tokens reload (0x%02x / 0x%02x)' % (region_mask(), token_mask()))
check(rd('spinUnlocked') == 1, 'spin attack stays unlocked after reload')
cycles(4)
check(rd('regionCur') == 2 and 'REGION: PLATEAU HEART' in rstr('msgBuf'), 'reload shows the current region: ' + rstr('msgBuf'))
# spin still works after reload
set_foe(0, 100, 5, 5.0)
tp(fx, fz + 1.5); wr('yaw', 3.14159, 'f'); cycles(2)
hold(['A'], 100); cycles(8)
wr('yaw', 3.14159, 'f')
check(rd('swHeavy') == 2, 'spin attack still starts after reload (swHeavy %d)' % rd('swHeavy'))
for _ in range(120):
    emu.cycle(with_joystick=False)
    if rd('swT', 'f') <= 0.0: break
check(foe_hp(0) == 64, 'spin attack still hits after reload (hp %d)' % foe_hp(0))

# --- 6) Map page shows the regional readout and token markers
M[sym['slate']] = 1
press('SELECT'); cycles(10)
check(rd('page') == 1, 'SELECT opens the MAP page with the slate (page %d)' % rd('page'))
cycles(6); shot('region_map')
print('all region checks passed')
