#!/usr/bin/env python3
# Shrine puzzle check for Legend of Stevie (WP-7.131): glyph locks, element requirements, vessel rewards, TUNE rows, save.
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
    for _ in range(90):                       # wait for the swing to land and finish (swT back to 0)
        emu.cycle(with_joystick=False)
        if rd('dur') < d0: swung = True
        if swung and rd('swT', 'f') <= 0.0: break
    cycles(2)
# Shrine table (must match shrine_data.h): x, z and glyph offsets + required element.
SH = [(18.0, -8.0, [(-4.4, 0.4, 0), (4.4, 0.4, 0), (0.0, -4.6, 0)]),
      (-34.0, 28.0, [(-4.4, 0.4, 1), (4.4, 0.4, 0), (0.0, -4.6, 0)]),
      (30.0, 42.0, [(-4.4, 0.4, 1), (4.4, 0.4, 3), (0.0, -4.6, 0)]),
      (-54.0, -48.0, [(-4.4, 0.4, 1), (4.4, 0.4, 2), (0.0, -4.6, 3)])]
def glyph(i, k): return SH[i][0] + SH[i][2][k][0], SH[i][1] + SH[i][2][k][1]
def glyphs(i): return [M[sym['shrineGlyph'] + i * 3 + k] for k in range(3)]
def done(i): return rd('shrine') if False else struct.unpack('<i', bytes(M[sym['shrine'] + i * 12 + 8:sym['shrine'] + i * 12 + 12]))[0]
def hit_glyph(i, k):
    gx, gz = glyph(i, k); tp(gx, gz + 1.9); cycles(2); light_hit()
def equip(x, z):
    tp(x, z); cycles(15)

print('waiting boot...')
wait_for(lambda: rd('frames') >= 3, 300)
wait_for(lambda: rd('menuPage') == 1, 500)
cycles(20)
press('A')
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'A starts new game in slot 0')
if rd('cutMode') != 0: press('B'); cycles(4)
cycles(20)
check(rd('shrineNeed') == 3 and abs(rd('shrineStamina', 'f') - 25.0) < 0.01, 'new game: 3 glyphs and +25 stamina defaults')
check(all(done(i) == 0 and glyphs(i) == [0, 0, 0] for i in range(4)), 'new game: four sealed shrines, no glyph lit')

# --- 1) Shrine 1 PLATEAU stays sealed until all three glyphs are lit
tp(SH[0][0], SH[0][1]); cycles(10)
check(done(0) == 0, 'standing on the sealed pad does not clear shrine 1')
check('SEALED' in rstr('msgBuf'), 'sealed pad message: ' + rstr('msgBuf'))
hit_glyph(0, 0)
check(glyphs(0) == [1, 0, 0], 'sword hit lights glyph 1: %s' % glyphs(0))
check('SHRINE 1 GLYPH 1/3 LIT' in rstr('msgBuf'), 'glyph progress message: ' + rstr('msgBuf'))
hit_glyph(0, 1); cycles(2)
check(glyphs(0) == [1, 1, 0], 'second glyph lit: %s' % glyphs(0))
shot('shrine_glyph_progress')
hit_glyph(0, 2)
check(glyphs(0) == [1, 1, 1], 'third glyph lit: %s' % glyphs(0))
check('SHRINE PUZZLE SOLVED' in rstr('msgBuf'), 'solved message: ' + rstr('msgBuf'))
tp(SH[0][0], SH[0][1]); cycles(10)
check(done(0) == 1, 'step on the pad clears the solved shrine 1')
check(abs(rd('staminaMax', 'f') - 125.0) < 0.01, 'shrine 1 gives the +25 stamina vessel (max %.1f)' % rd('staminaMax', 'f'))
check('SHRINE 1 CLEARED: STAMINA +25' in rstr('msgBuf'), 'clear message: ' + rstr('msgBuf'))
shot('shrine_cleared')

# --- 2) Shrine 2 GROVE: west glyph wants FIRE; wrong sword refuses, fire lights it
hit_glyph(1, 0)
check(glyphs(1)[0] == 0, 'plain sword cannot light the fire glyph')
check('GLYPH NEEDS FIRE SWORD' in rstr('msgBuf'), 'refusal message: ' + rstr('msgBuf'))
equip(-24.0, 6.0)
check(rd('swordElem') == 1, 'fire stone charges the sword')
hit_glyph(1, 0)
check(glyphs(1)[0] == 1, 'FIRE sword lights the fire glyph')
check('SHRINE 2 GLYPH 1/3 LIT' in rstr('msgBuf'), 'fire glyph message: ' + rstr('msgBuf'))

# --- 3) save, return to menu, reload: shrine done + glyph progress + sword element all come back
tp(0.0, 18.0); cycles(5)
press('START'); cycles(10)
check(rd('paused') == 1, 'START pauses')
press('DOWN'); press('A'); cycles(40)
check(rd('in_menu') == 1 and rd('menuPage') == 1, 'RETURN TO MENU saves and shows the slot picker')
press('A'); cycles(40)
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'slot 1 reloads')
check(done(0) == 1 and done(1) == 0, 'shrine 1 still cleared, shrine 2 still open')
check(glyphs(0) == [1, 1, 1] and glyphs(1) == [1, 0, 0], 'glyph progress reloads: s1 %s s2 %s' % (glyphs(0), glyphs(1)))
check(rd('swordElem') == 1, 'FIRE sword element reloads with the slot')

# --- 4) finish shrine 2 (any sword works on glyphs 2 and 3)
hit_glyph(1, 1); hit_glyph(1, 2)
check(glyphs(1) == [1, 1, 1] and 'SHRINE PUZZLE SOLVED' in rstr('msgBuf'), 'shrine 2 glyphs all lit')
tp(SH[1][0], SH[1][1]); cycles(10)
check(done(1) == 1 and abs(rd('staminaMax', 'f') - 150.0) < 0.01, 'shrine 2 cleared: stamina max %.1f' % rd('staminaMax', 'f'))

# --- 5) Shrine 4 EAST: wrong element refuses, ICE lights the ice glyph
equip(-40.0, 22.0)
check(rd('swordElem') == 3, 'ice stone charges the sword')
hit_glyph(3, 0)
check(glyphs(3)[0] == 0 and 'GLYPH NEEDS FIRE SWORD' in rstr('msgBuf'), 'ICE sword cannot light the fire glyph')
hit_glyph(3, 2)
check(glyphs(3)[2] == 1 and 'SHRINE 4 GLYPH 1/3 LIT' in rstr('msgBuf'), 'ICE sword lights the ice glyph: ' + rstr('msgBuf'))

# --- 6) TUNE page rows change the shrine reward and glyph count, and the pair saves
press('SELECT'); cycles(4); press('SELECT'); cycles(8)
check(rd('page') == 4, 'SELECT reaches the TUNE page (index 4)')
wr('tsel', 69, 'i'); cycles(3)
press('RIGHT')
check(abs(rd('shrineStamina', 'f') - 30.0) < 0.01, 'TUNE row SHRINE STAMINA + bumps the vessel to +30 (got %.1f)' % rd('shrineStamina', 'f'))
shot('shrine_tune_rows')
wr('tsel', 70, 'i'); cycles(3)
press('LEFT')
check(rd('shrineNeed') == 2, 'TUNE row SHRINE GLYPHS NEEDED drops to 2 (got %d)' % rd('shrineNeed', 'i'))
press('START'); cycles(8)
press('DOWN'); press('A'); cycles(40)
check(rd('in_menu') == 1, 'RETURN TO MENU from TUNE saves')
press('A'); cycles(40)
check(rd('in_menu') == 0, 'slot reloads')
check(abs(rd('shrineStamina', 'f') - 30.0) < 0.01 and rd('shrineNeed') == 2,
      'tuned shrine rows round-trip: stamina %.1f, need %d' % (rd('shrineStamina', 'f'), rd('shrineNeed')))
check(glyphs(3) == [0, 0, 1], 'shrine 4 partial glyph still saved (slate locked page rows intact): %s' % glyphs(3))
print('all shrine puzzle checks passed')
