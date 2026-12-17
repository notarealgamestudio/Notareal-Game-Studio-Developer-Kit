#!/usr/bin/env python3
# Enemy camp check for Legend of Stevie (WP-7.132): linked guard wake, camp clear, locked/cleared chest reward, save.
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
def light_hit():
    d0 = rd('dur'); swung = False
    hold(['A'], 6)
    for _ in range(90):
        emu.cycle(with_joystick=False)
        if rd('dur') < d0: swung = True
        if swung and rd('swT', 'f') <= 0.0: break
    cycles(2)

# Foe layout: 10 floats (x,z,y,yaw,t,anim,hurt,lost,guard,gcd) = 40 bytes, 6 ints (hp,state,post,kind,guarding,broke)
# at 40..63, 3 bytes (elem,camp,campSlot) at 64..66, pad, 2 floats (elemT,burnAcc) at 68..75. Size 76.
FOE_SZ = 76
def foe_f(i, off): return struct.unpack('<f', bytes(M[sym['foe'] + i * FOE_SZ + off:sym['foe'] + i * FOE_SZ + off + 4]))[0]
def foe_i(i, off): return struct.unpack('<i', bytes(M[sym['foe'] + i * FOE_SZ + off:sym['foe'] + i * FOE_SZ + off + 4]))[0]
def foe_hp(i): return foe_i(i, 40)
def foe_state(i): return foe_i(i, 44)
def foe_kind(i): return foe_i(i, 52)
def foe_x(i): return foe_f(i, 0)
def foe_z(i): return foe_f(i, 4)
def set_foe_hp(i, v):
    a = sym['foe'] + i * FOE_SZ + 40
    b = struct.pack('<i', v)
    for k, x in enumerate(b): M[a + k] = x
def camp_cleared(c): return M[sym['campCleared'] + c]
def camp_chest(c): return M[sym['campChest'] + c]
CAMP = [(60.0, -20.0, 'SOUTH CAMP'), (-70.0, -10.0, 'WEST CAMP'), (70.0, 60.0, 'NORTH CAMP')]
CHEST_OFF = (0.0, 2.5)

print('waiting boot...')
wait_for(lambda: rd('frames') >= 3, 300)
wait_for(lambda: rd('menuPage') == 1, 500)
cycles(20)
press('A')
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'A starts new game in slot 0')
if rd('cutMode') != 0: press('B'); cycles(4)
cycles(20)
check(all(camp_cleared(c) == 0 and camp_chest(c) == 0 for c in range(3)), 'new game: three camps uncleared, chests closed')
check(abs(rd('campReward', 'f') - 20.0) < 0.01, 'new game: camp reward default +20 max HP')
check(foe_hp(3) == 100 and foe_hp(4) == 70 and foe_kind(3) == 0 and foe_kind(4) == 2,
      'camp 1 guards: husk (hp %d) and archer (hp %d)' % (foe_hp(3), foe_hp(4)))
check(foe_state(3) == 0 and foe_state(4) == 0, 'camp 1 guards start on patrol')

# --- 1) Walking into camp 1 wakes both guards together
tp(CAMP[0][0], CAMP[0][1]); cycles(6)
check(foe_state(3) != 0 and foe_state(4) != 0, 'camp 1 linked aggro: both guards wake (states %d, %d)' % (foe_state(3), foe_state(4)))
check('SOUTH CAMP ALERT - GUARDS WAKE' in rstr('msgBuf'), 'camp 1 wake message: ' + rstr('msgBuf'))
shot('camp_alert')

# --- 2) Locked camp chest refuses a swing before the camp is cleared
wr('hp', 100.0, 'f')
tp(CAMP[0][0] + CHEST_OFF[0], CAMP[0][1] + CHEST_OFF[1]); cycles(2)
light_hit()
check(camp_chest(0) == 0, 'locked camp chest stays closed before the camp is cleared')
check('CAMP CHEST IS LOCKED' in rstr('msgBuf'), 'locked chest message: ' + rstr('msgBuf'))

# --- 3) Clearing both guards marks the camp cleared
for gi in (3, 4):
    wr('hp', 100.0, 'f')
    set_foe_hp(gi, 1)
    tp(foe_x(gi), foe_z(gi) + 1.6); cycles(2)
    light_hit()
check(foe_state(3) == 6 and foe_state(4) == 6, 'both camp 1 guards are down (states %d, %d)' % (foe_state(3), foe_state(4)))
check(camp_cleared(0) == 1, 'camp 1 is marked cleared when both guards fall')
check('SOUTH CAMP CLEARED - OPEN ITS CHEST' in rstr('msgBuf'), 'camp cleared message: ' + rstr('msgBuf'))
shot('camp_cleared')

# --- 4) Swinging at the cleared camp chest opens it and grants the reward once
wr('hp', 100.0, 'f')
tp(CAMP[0][0] + CHEST_OFF[0], CAMP[0][1] + CHEST_OFF[1]); cycles(2)
light_hit()
check(camp_chest(0) == 1, 'cleared camp chest opens on a sword swing')
check(abs(rd('maxhp', 'f') - 120.0) < 0.01, 'camp chest grants +20 max HP (maxhp %.1f)' % rd('maxhp', 'f'))
check('SOUTH CAMP CHEST: MAX HP +20' in rstr('msgBuf'), 'camp chest message: ' + rstr('msgBuf'))
shot('camp_chest')
light_hit()
check(abs(rd('maxhp', 'f') - 120.0) < 0.01, 'camp chest reward is granted only once (maxhp %.1f)' % rd('maxhp', 'f'))

# --- 5) Save, return to menu, reload: camp flags and reward come back
tp(0.0, 18.0); cycles(5)
press('START'); cycles(10)
check(rd('paused') == 1, 'START pauses')
press('DOWN'); press('A'); cycles(40)
check(rd('in_menu') == 1 and rd('menuPage') == 1, 'RETURN TO MENU saves and shows the slot picker')
press('A'); cycles(40)
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'slot 1 reloads')
check(camp_cleared(0) == 1 and camp_chest(0) == 1, 'camp 1 cleared and chest opened flags reload')
check(abs(rd('maxhp', 'f') - 120.0) < 0.01, 'camp chest max HP reward reloads (maxhp %.1f)' % rd('maxhp', 'f'))
check(foe_state(3) == 6 and foe_state(4) == 6, 'cleared camp guards stay down after reload')
check(camp_cleared(1) == 0 and camp_cleared(2) == 0, 'other camps stay uncleared after reload')

# --- 6) The other two camps wake their two guards together too
for c in (1, 2):
    wr('hp', 100.0, 'f')
    tp(CAMP[c][0], CAMP[c][1]); cycles(6)
    i0 = 3 + c * 2
    check(foe_state(i0) != 0 and foe_state(i0 + 1) != 0,
          'camp %d linked aggro: both guards wake (states %d, %d)' % (c + 1, foe_state(i0), foe_state(i0 + 1)))
    check(CAMP[c][2] + ' ALERT - GUARDS WAKE' in rstr('msgBuf'), 'camp %d wake message: %s' % (c + 1, rstr('msgBuf')))
shot('camp_north')
print('all camp checks passed')
