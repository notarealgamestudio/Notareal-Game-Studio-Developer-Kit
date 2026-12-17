#!/usr/bin/env python3
# Elemental chemistry check for Legend of Stevie (WP-7.130): charge stones, sword statuses, reactions, rain combo, save.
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

# Foe struct layout (float x,z,y,yaw,t,anim,hurt,lost,guard,gcd; int hp,state,post,kind,guarding,broke; u8 elem; float elemT,burnAcc)
FOE_SZ = 76
FOFF = {'x': 0, 'z': 4, 'hp': 40, 'state': 44, 'kind': 52, 'guarding': 56, 'elem': 64, 'elemT': 68, 'burnAcc': 72}
FMT = {'hp': 'i', 'state': 'i', 'kind': 'i', 'guarding': 'i', 'elem': 'B'}
def frd(i, f): return rd('foe', 'x') if False else struct.unpack('<' + FMT.get(f, 'f'), bytes(M[sym['foe'] + i * FOE_SZ + FOFF[f]:sym['foe'] + i * FOE_SZ + FOFF[f] + struct.calcsize(FMT.get(f, 'f'))]))[0]
def fwr(i, f, v):
    a = sym['foe'] + i * FOE_SZ + FOFF[f]; b = struct.pack('<' + FMT.get(f, 'f'), v)
    for k, x in enumerate(b): M[a + k] = x
def tp(x, z):
    wr('px', x, 'f'); wr('pz', z, 'f'); wr('vy', 0.0, 'f'); M[sym['onground']] = 1
    cycles(2)
def set_weather(w):
    wr('lookWxMode', 0, 'i'); wr('lookWx', w, 'i'); wr('lookWxPrev', w, 'i')
    wr('lookWxFade', 1.0, 'f'); wr('lookWxTimer', 0.0, 'f')
    cycles(4)
def light_hit():
    hold(['A'], 6)
    cycles(26)
def equip(x, z):
    tp(x, z); cycles(15)
def reset_foes():
    for i, hp in ((0, 100), (1, 180), (2, 70)):
        fwr(i, 'hp', hp); fwr(i, 'elem', 0); fwr(i, 'elemT', 0.0); fwr(i, 'burnAcc', 0.0)
    fwr(0, 'x', -50.0); fwr(0, 'z', 40.0); fwr(0, 'state', 0)
    fwr(1, 'x', -46.5); fwr(1, 'z', 43.0); fwr(1, 'state', 0)
    fwr(2, 'x', 30.0); fwr(2, 'z', -20.0); fwr(2, 'state', 0)

print('waiting boot...')
wait_for(lambda: rd('frames') >= 3, 300)
wait_for(lambda: rd('menuPage') == 1, 500)
cycles(20)
press('A')
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'A starts new game in slot 0')
if rd('cutMode') != 0: press('B'); cycles(4)
cycles(20)
check(rd('swordElem') == 0, 'new game: sword has no element')
check(frd(0, 'hp') == 100 and frd(1, 'hp') == 180 and frd(2, 'hp') == 70, 'foe table readings match the three kinds')

# --- 1) FIRE charge stone sets the sword element
equip(-24.0, 6.0)
check(rd('swordElem') == 1, 'walking onto the fire stone charges the sword with FIRE')
check('SWORD CHARGED: FIRE' in rstr('msgBuf'), 'charge message: ' + rstr('msgBuf'))
shot('chem_fire_sword')

# --- 2) FIRE sword hit ignites the husk and burns it over time
res = reset_foes(); tp(-50.0, 37.8); cycles(2)
light_hit()
check(frd(0, 'elem') == 1 and frd(0, 'elemT') > 2.0, 'fire hit leaves the husk burning (elem %d, %.1f s)' % (frd(0, 'elem'), frd(0, 'elemT')))
check(frd(0, 'hp') <= 84, 'fire hit damaged the husk: hp %d' % frd(0, 'hp'))
check('HUSK IGNITES' in rstr('msgBuf'), 'status message: ' + rstr('msgBuf'))
hp0 = frd(0, 'hp'); cycles(65)
check(frd(0, 'hp') <= hp0 - 3, 'burn damage ticks over time: hp %d -> %d' % (hp0, frd(0, 'hp')))
shot('chem_husk_burns')

# --- 3) rain makes targets wet; LIGHTNING sword chains between close foes
set_weather(2); cycles(4)
check(rd('lookRainAmt') > 0, 'rain look is wet (lookRainAmt %d)' % rd('lookRainAmt'))
equip(40.0, 30.0)
check(rd('swordElem') == 4 and 'SWORD CHARGED: LIGHTNING' in rstr('msgBuf'), 'shock stone charges the sword with LIGHTNING')
reset_foes(); tp(-50.0, 37.8); cycles(2)
b0 = frd(0, 'hp'); b1 = frd(1, 'hp')
light_hit()
check('CHAIN SHOCK' in rstr('msgBuf'), 'wet foe + lightning = CHAIN SHOCK: ' + rstr('msgBuf'))
check(frd(0, 'hp') <= b0 - 46, 'chain shock hit the primary hard: hp %d -> %d' % (b0, frd(0, 'hp')))
check(frd(1, 'hp') <= b1 - 15, 'chain shock reached the near brute: hp %d -> %d' % (b1, frd(1, 'hp')))
shot('chem_chain_shock')
set_weather(0); cycles(4)
check(rd('lookRainAmt') == 0, 'clear weather dries the air (lookRainAmt 0)')

# --- 4) WATER then ICE on the same foe = FROZEN SOLID, and a frozen foe cannot move
equip(34.0, 8.0)
check(rd('swordElem') == 2 and 'SWORD CHARGED: WATER' in rstr('msgBuf'), 'water stone charges the sword with WATER')
reset_foes(); tp(-50.0, 37.8); cycles(2)
light_hit()
check(frd(0, 'elem') == 2 and 'HUSK IS SOAKED' in rstr('msgBuf'), 'water hit soaks the husk: ' + rstr('msgBuf'))
hp_before = frd(0, 'hp')
equip(-40.0, 22.0)
check(rd('swordElem') == 3 and 'SWORD CHARGED: ICE' in rstr('msgBuf'), 'ice stone charges the sword with ICE')
fwr(1, 'x', -80.0); fwr(1, 'z', 60.0); fwr(1, 'state', 0)   # keep the brute away from this swing
fwr(0, 'x', -50.0); fwr(0, 'z', 40.0); fwr(0, 'state', 0)
tp(-50.0, 37.8); cycles(2)
light_hit()
check('FROZEN SOLID' in rstr('msgBuf'), 'soaked foe + ice = FROZEN SOLID: ' + rstr('msgBuf'))
check(frd(0, 'elem') == 3 and frd(0, 'elemT') > 1.5, 'frozen status set (elem %d, %.1f s)' % (frd(0, 'elem'), frd(0, 'elemT')))
check(frd(0, 'hp') <= hp_before - 16, 'frozen solid added damage: hp %d -> %d' % (hp_before, frd(0, 'hp')))
shot('chem_frozen')
fx0 = frd(0, 'x'); fz0 = frd(0, 'z'); fh0 = frd(0, 'hp'); cycles(40)
check(abs(frd(0, 'x') - fx0) < 0.01 and abs(frd(0, 'z') - fz0) < 0.01 and frd(0, 'hp') == fh0,
      'frozen husk stays still and takes no burn damage')

# --- 5) FIRE then WIND = WILDFIRE, spreading fire and damage to a nearby foe
equip(-24.0, 6.0)
check(rd('swordElem') == 1, 'fire stone charges FIRE again')
reset_foes(); tp(-50.0, 37.8); cycles(2)
light_hit()
check(frd(0, 'elem') == 1 and 'HUSK IGNITES' in rstr('msgBuf'), 'first hit sets the husk burning')
equip(4.0, 48.0)
check(rd('swordElem') == 5 and 'SWORD CHARGED: WIND' in rstr('msgBuf'), 'wind stone charges the sword with WIND')
fwr(0, 'x', -50.0); fwr(0, 'z', 40.0); fwr(0, 'state', 0)
fwr(1, 'x', -46.5); fwr(1, 'z', 43.0); fwr(1, 'state', 0)   # inside the 8 m spread radius, outside sword reach
b1 = frd(1, 'hp')
tp(-50.0, 37.8); cycles(2)
light_hit()
check('WILDFIRE' in rstr('msgBuf'), 'burning foe + wind = WILDFIRE: ' + rstr('msgBuf'))
check(frd(0, 'elem') == 1 and frd(0, 'elemT') > 2.0, 'wildfire leaves the primary burning (%.1f s)' % frd(0, 'elemT'))
check(frd(1, 'hp') <= b1 - 22, 'wildfire spread damage to the near brute: hp %d -> %d' % (b1, frd(1, 'hp')))
check(frd(1, 'elem') == 1 and frd(1, 'elemT') > 2.0, 'wildfire set the near brute burning too')
shot('chem_wildfire')

# --- 6) sword element saves with the slot and comes back after RETURN TO MENU + reload
tp(-55.0, 38.0); cycles(5)
press('START'); cycles(10)
check(rd('paused') == 1, 'START pauses')
press('DOWN'); press('A'); cycles(40)
check(rd('in_menu') == 1 and rd('menuPage') == 1, 'RETURN TO MENU saves and shows the slot picker')
press('A'); cycles(40)
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'slot 1 reloads')
check(rd('swordElem') == 5, 'sword element WIND restored from the slot (got %d)' % rd('swordElem'))

# --- 7) ice stone switches the sword; view the wind stone pillar from the south
equip(-40.0, 22.0)
check(rd('swordElem') == 3, 'ice stone switches the sword to ICE')
tp(4.0, 53.0); cycles(2)
wr('camyaw', 0.0, 'f'); cycles(10)
shot('chem_stone')
print('all chemistry checks passed')
