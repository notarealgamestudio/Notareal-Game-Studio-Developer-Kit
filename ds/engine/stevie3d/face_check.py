#!/usr/bin/env python3
# Face art check for Legend of Stevie (WP-7.135): Ash, Stevie and Old Man Steve pixel faces on the
# title screen, slot cards and talk line. Screenshots go to shots/ as hand-built pixel reference shots.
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
LAST = None
def grab(name):
    global LAST
    img = emu.screenshot().convert('RGB')
    img.save('/tmp/stv_' + name + '.png')
    LAST = img
    return img
def rgb15(r, g, b): return (r * 8, g * 8, b * 8)
BOT = 192   # screenshot stacks top (0..191) and bottom (192..383) screens
def count_near(img, box, col, tol=24):
    x0, y0, x1, y1 = box
    n = 0
    px = img.load()
    for y in range(y0, y1):
        for x in range(x0, x1):
            r, g, b = px[x, y]
            if abs(r - col[0]) <= tol and abs(g - col[1]) <= tol and abs(b - col[2]) <= tol: n += 1
    return n

ASH_HAIR = rgb15(18, 10, 4)
STEVIE_HAIR = rgb15(26, 10, 4)
STEVE_BEARD = rgb15(30, 30, 30)
STEVE_ROBE = rgb15(8, 12, 24)
ASH_TUNIC = rgb15(8, 22, 10)

print('waiting boot...')
wait_for(lambda: rd('frames') >= 2, 300)
check(rd('menuPage') == 0 and rd('in_menu') == 1, 'boot shows the title screen (menuPage 0)')
grab('face_title')
check(count_near(LAST, (18, BOT + 120, 50, BOT + 152), ASH_HAIR) > 20, 'title screen draws Ash face (brown hair pixels)')
check(count_near(LAST, (206, BOT + 120, 238, BOT + 152), STEVIE_HAIR) > 20, 'title screen draws Stevie face (auburn hair pixels)')
wait_for(lambda: rd('menuPage') == 1, 300)
cycles(20)
grab('face_slots_empty')
check(count_near(LAST, (22, BOT + 106, 38, BOT + 122), ASH_HAIR) > 8, 'empty slot 1 card draws Ash face')
check(count_near(LAST, (22, BOT + 160, 38, BOT + 176), ASH_HAIR) > 8, 'empty slot 3 card draws Ash face')
press('A')
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'A starts new game in slot 0')
if rd('cutMode') != 0: press('B'); cycles(4)
cycles(20)
check(rd('talkOn') == 1 and rd('talkKind') == 2, 'spawn is in range of Old Man Steve (talkKind 2)')
shot = grab('face_talk_steve')
check(count_near(shot, (10, BOT + 123, 42, BOT + 155), STEVE_BEARD) > 40, 'Old Man Steve talk line draws his white hair and beard face')
check(count_near(shot, (10, BOT + 123, 42, BOT + 155), STEVE_ROBE) > 20, 'Old Man Steve face draws his blue robe collar')

# Talk to the ghost (Stevie): ghostStage 1 puts the ghost on the plateau at (8,16).
wr('ghostStage', 1, 'i')
tp(8.0, 18.0); cycles(8)
check(rd('talkOn') == 1 and rd('talkKind') == 1, 'standing near the ghost opens Stevie talk (talkKind 1)')
cycles(20)   # let the 10 Hz bottom-screen HUD redraw the talk box
shot = grab('face_talk_ghost')
check(count_near(shot, (10, BOT + 123, 42, BOT + 155), STEVIE_HAIR) > 40, 'ghost talk line draws Stevie face (auburn hair)')

# Save the run as Stevie and return to the slot picker: slot 1 shows the Stevie face, empty slot 2 the Ash face.
wr('stevieUnlocked', 1, 'i'); wr('hero', 1, 'i'); wr('svDirty', 1, 'i')
press('START'); cycles(10)
check(rd('paused') == 1, 'START pauses')
press('DOWN'); press('A'); cycles(40)
check(rd('in_menu') == 1 and rd('menuPage') == 1, 'RETURN TO MENU saves and shows the slot picker')
cycles(20)
shot = grab('face_slots_stevie')
check(count_near(shot, (22, BOT + 106, 38, BOT + 122), STEVIE_HAIR) > 8, 'Stevie slot 1 card draws Stevie face (auburn hair)')
check(count_near(shot, (22, BOT + 133, 38, BOT + 149), ASH_HAIR) > 8, 'empty slot 2 card draws Ash face')
check(count_near(shot, (22, BOT + 106, 38, BOT + 122), ASH_HAIR) < 4, 'Stevie slot 1 card does not draw the Ash face')
print('all face art checks passed')
