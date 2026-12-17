#!/usr/bin/env python3
# TUNE check for Legend of Stevie (WP-7.134): live rows for cook time, regrow time, dish cap,
# five chemistry status timers, burn rate, shrine reward/glyph count and camp reward; save round-trip.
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
    hold(['A'], 6)
    cycles(26)
FOE_SZ = 76
def foe_set(i, off, fmt, val):
    a = sym['foe'] + i * FOE_SZ + off
    b = struct.pack('<' + fmt, val)
    for k, x in enumerate(b): M[a + k] = x
def foe_f(i, off): return struct.unpack('<f', bytes(M[sym['foe'] + i * FOE_SZ + off:sym['foe'] + i * FOE_SZ + off + 4]))[0]
def foe_i(i, off): return struct.unpack('<i', bytes(M[sym['foe'] + i * FOE_SZ + off:sym['foe'] + i * FOE_SZ + off + 4]))[0]
def chem(e): return struct.unpack('<f', bytes(M[sym['chemT'] + e * 4:sym['chemT'] + e * 4 + 4]))[0]

# TUNE row numbers (must match main.c): TUNE_HERO = 13 + 3*12 + 8 = 57.
R_COOK, R_REGROW, R_DISH = 71, 72, 73
R_FIRE, R_WATER, R_ICE, R_SHOCK, R_WIND = 74, 75, 76, 77, 78
R_BURN, R_CAMP, R_STAM, R_NEED = 79, 80, 69, 70

print('waiting boot...')
wait_for(lambda: rd('frames') >= 3, 300)
wait_for(lambda: rd('menuPage') == 1, 500)
cycles(20)
press('A')
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'A starts new game in slot 0')
if rd('cutMode') != 0: press('B'); cycles(4)
cycles(20)
check(abs(rd('cookTime', 'f') - 2.0) < 0.01 and abs(rd('ingRegrow', 'f') - 60.0) < 0.01 and rd('dishCap') == 3,
      'new game: cook 2.0 s, regrow 60 s, dish cap 3')
check(abs(rd('chemBurnDps', 'f') - 4.0) < 0.01 and abs(rd('campReward', 'f') - 20.0) < 0.01,
      'new game: burn 4 dps, camp reward +20')

# --- 1) TUNE page: every new row changes the live value on the next frame
press('SELECT'); cycles(4); press('SELECT'); cycles(8)
check(rd('page') == 4, 'SELECT reaches the TUNE page (index 4)')
def row(r): wr('tsel', r, 'i'); cycles(3)
def nudge(k, n=1):
    for _ in range(n): press(k)
row(R_COOK); press('RIGHT')
check(abs(rd('cookTime', 'f') - 2.5) < 0.01, 'row COOK TIME SEC changes cookTime to 2.5 (got %.1f)' % rd('cookTime', 'f'))
row(R_REGROW); press('LEFT')
check(abs(rd('ingRegrow', 'f') - 50.0) < 0.01, 'row REGROW TIME SEC changes ingRegrow to 50 (got %.1f)' % rd('ingRegrow', 'f'))
row(R_DISH); press('LEFT')
check(rd('dishCap') == 2, 'row DISH CAP PER RECIPE changes dishCap to 2 (got %d)' % rd('dishCap'))
row(R_FIRE); press('RIGHT')
check(abs(chem(1) - 5.0) < 0.01, 'row FIRE STATUS SEC changes fire timer to 5 (got %.1f)' % chem(1))
row(R_WATER); press('LEFT')
check(abs(chem(2) - 5.0) < 0.01, 'row WATER STATUS SEC changes water timer to 5 (got %.1f)' % chem(2))
row(R_ICE); press('RIGHT')
check(abs(chem(3) - 4.0) < 0.01, 'row ICE STATUS SEC changes ice timer to 4 (got %.1f)' % chem(3))
row(R_SHOCK); press('LEFT')
check(abs(chem(4) - 2.0) < 0.01, 'row SHOCK STATUS SEC changes shock timer to 2 (got %.1f)' % chem(4))
row(R_WIND); press('RIGHT')
check(abs(chem(5) - 4.0) < 0.01, 'row WIND STATUS SEC changes wind timer to 4 (got %.1f)' % chem(5))
row(R_BURN); press('RIGHT')
check(abs(rd('chemBurnDps', 'f') - 5.0) < 0.01, 'row BURN DAMAGE PER SEC changes burn rate to 5 (got %.1f)' % rd('chemBurnDps', 'f'))
row(R_CAMP); press('RIGHT')
check(abs(rd('campReward', 'f') - 25.0) < 0.01, 'row CAMP CHEST MAX HP changes camp reward to 25 (got %.1f)' % rd('campReward', 'f'))
row(R_STAM); press('RIGHT')
check(abs(rd('shrineStamina', 'f') - 30.0) < 0.01, 'row SHRINE STAMINA + changes reward to 30 (got %.1f)' % rd('shrineStamina', 'f'))
row(R_NEED); press('LEFT')
check(rd('shrineNeed') == 2, 'row SHRINE GLYPHS NEEDED changes glyph count to 2 (got %d)' % rd('shrineNeed'))

# Set values used for gameplay and save tests.
row(R_COOK); nudge('RIGHT', 3)          # 2.5 -> 4.0
row(R_REGROW); nudge('RIGHT', 3)        # 50 -> 80
row(R_DISH); nudge('RIGHT', 2)          # 2 -> 4
row(R_FIRE); nudge('RIGHT', 3)          # 5 -> 8
row(R_WATER); nudge('RIGHT', 2)         # 5 -> 7
row(R_ICE); nudge('RIGHT', 2)           # 4 -> 6
row(R_SHOCK); nudge('RIGHT', 3)         # 2 -> 5
row(R_WIND)                             # 4
row(R_BURN); nudge('RIGHT', 2)          # 5 -> 7
row(R_CAMP); nudge('RIGHT', 2)          # 25 -> 35
check(abs(rd('cookTime', 'f') - 4.0) < 0.01 and abs(rd('ingRegrow', 'f') - 80.0) < 0.01 and rd('dishCap') == 4,
      'tuned cook 4.0 s, regrow 80 s, dish cap 4')
check(abs(chem(1) - 8.0) < 0.01 and abs(rd('chemBurnDps', 'f') - 7.0) < 0.01 and abs(rd('campReward', 'f') - 35.0) < 0.01,
      'tuned fire timer 8 s, burn 7 dps, camp reward +35')
row(R_CAMP); cycles(3)
shot('tune_new_rows')

# Close TUNE back to the inventory page (TUNE -> MISSIONS -> COOK -> INV).
press('SELECT'); cycles(4); press('SELECT'); cycles(4); press('SELECT'); cycles(8)
check(rd('page') == 0, 'SELECT cycles TUNE back to the inventory page')

# --- 2) Cook time changes gameplay: 4.0 s brew timer when the campfire starts a dish
tp(-9.0, 14.0); cycles(4)
M[sym['ingState'] + 0] = 1; M[sym['ingState'] + 5] = 1
cycles(2)
check(M[sym['dishCount']] == 1, 'campfire cooks HEARTY STEW with tuned cook time')
check(rd('brewT', 'f') > 3.0, 'tuned cook time sets brewT near 4.0 s (got %.2f)' % rd('brewT', 'f'))
check('COOKED HEARTY STEW' in rstr('msgBuf'), 'cook message: ' + rstr('msgBuf'))

# --- 3) Chemistry timer and burn rate change gameplay: fire hit leaves an 8 s burn at 7 dps
tp(-24.0, 6.0); cycles(15)
check(rd('swordElem') == 1, 'fire stone charges the sword with FIRE')
for i in (1, 2):
    foe_set(i, 0, 'f', -80.0); foe_set(i, 4, 'f', 60.0); foe_set(i, 44, 'i', 0)
foe_set(0, 0, 'f', -50.0); foe_set(0, 4, 'f', 40.0); foe_set(0, 40, 'i', 100); foe_set(0, 44, 'i', 0)
foe_set(0, 64, 'B', 0); foe_set(0, 68, 'f', 0.0); foe_set(0, 72, 'f', 0.0)
tp(-50.0, 37.8); cycles(2)
light_hit()
check(M[sym['foe'] + 64] == 1 and foe_f(0, 68) > 7.0, 'fire hit leaves the tuned 8 s status (elem %d, %.1f s)' % (M[sym['foe'] + 64], foe_f(0, 68)))
hp0 = foe_i(0, 40); cycles(65)
check(foe_i(0, 40) <= hp0 - 5, 'tuned 7 dps burn ticks over time: hp %d -> %d' % (hp0, foe_i(0, 40)))

# --- 4) Camp reward changes gameplay: a cleared camp chest grants +35 max HP
M[sym['campCleared'] + 0] = 1; M[sym['campChest'] + 0] = 0
for i in (3, 4):
    foe_set(i, 40, 'i', 0); foe_set(i, 44, 'i', 6)
wr('hp', 100.0, 'f')
tp(60.0, -17.5); cycles(2)
light_hit()
check(M[sym['campChest'] + 0] == 1 and abs(rd('maxhp', 'f') - 135.0) < 0.01,
      'camp chest grants the tuned +35 max HP (maxhp %.1f)' % rd('maxhp', 'f'))
check('SOUTH CAMP CHEST: MAX HP +35' in rstr('msgBuf'), 'camp chest message: ' + rstr('msgBuf'))

# --- 5) Shrine reward and glyph count change gameplay: 2 lit glyphs clear shrine 1 for +30 stamina
for g, v in enumerate((1, 1, 0)): M[sym['shrineGlyph'] + g] = v
tp(18.0, -8.0); cycles(10)
check(struct.unpack('<i', bytes(M[sym['shrine'] + 8:sym['shrine'] + 12]))[0] == 1,
      'shrine 1 clears with the tuned 2 glyphs')
check(abs(rd('staminaMax', 'f') - 130.0) < 0.01, 'shrine 1 grants the tuned +30 stamina (max %.1f)' % rd('staminaMax', 'f'))
check('SHRINE 1 CLEARED: STAMINA +30' in rstr('msgBuf'), 'shrine message: ' + rstr('msgBuf'))

# --- 6) Save, return to menu, reload: every tuned value round-trips in the slot
tp(0.0, 18.0); cycles(5)
press('START'); cycles(10)
check(rd('paused') == 1, 'START pauses')
press('DOWN'); press('A'); cycles(40)
check(rd('in_menu') == 1 and rd('menuPage') == 1, 'RETURN TO MENU saves and shows the slot picker')
press('A'); cycles(40)
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'slot 1 reloads')
check(abs(rd('cookTime', 'f') - 4.0) < 0.01 and abs(rd('ingRegrow', 'f') - 80.0) < 0.01 and rd('dishCap') == 4,
      'cook/regrow/dish cap round-trip: %.1f / %.1f / %d' % (rd('cookTime', 'f'), rd('ingRegrow', 'f'), rd('dishCap')))
ct = [chem(e) for e in range(6)]
check([round(x, 1) for x in ct[1:]] == [8.0, 7.0, 6.0, 5.0, 4.0], 'all five chemistry timers round-trip: %s' % ct[1:])
check(abs(rd('chemBurnDps', 'f') - 7.0) < 0.01 and abs(rd('campReward', 'f') - 35.0) < 0.01,
      'burn rate and camp reward round-trip: %.1f / %.1f' % (rd('chemBurnDps', 'f'), rd('campReward', 'f')))
check(abs(rd('shrineStamina', 'f') - 30.0) < 0.01 and rd('shrineNeed') == 2,
      'shrine reward and glyph count round-trip: %.1f / %d' % (rd('shrineStamina', 'f'), rd('shrineNeed')))
check(abs(rd('maxhp', 'f') - 135.0) < 0.01 and abs(rd('staminaMax', 'f') - 130.0) < 0.01,
      'camp and shrine rewards stay applied after reload (maxhp %.1f, stamina %.1f)' % (rd('maxhp', 'f'), rd('staminaMax', 'f')))
print('all TUNE checks passed')
