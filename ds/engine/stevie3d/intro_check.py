#!/usr/bin/env python3
# Check for Legend of Stevie (WP-7.147): opening cutscene pages and skip, midpoint cutscene, objective guidance
# (Old Man Steve first, then the chest) and the bottom touch screen (slot tap, tab tap, close tap, pause tap and a
# tap that turns a cutscene page).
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
def press(k, n=10, settle=14):
    hold([k], n)
    for _ in range(settle): emu.cycle(with_joystick=False)
def cycles(n):
    for _ in range(n): emu.cycle(with_joystick=False)
def tap(x, y, n=16, settle=16):
    emu.input.touch_set_pos(x, y)
    cycles(n)
    emu.input.touch_release()
    cycles(settle)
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
def grab(name):
    img = emu.screenshot().convert('RGB')
    img.save(os.path.join(SHOTS, name + '.png'))
    return img

SF_INTRO, SF_MIDPOINT, SF_HOLLOW_AWAKE = 1, 2, 4
CUT_NONE, CUT_INTRO, CUT_MIDPOINT = 0, 1, 2
CHEST_X, CHEST_Z = 3.5, 10.5

print('waiting boot...')
wait_for(lambda: rd('frames') >= 2, 300)
wait_for(lambda: rd('menuPage') == 1, 300)
cycles(10)

# Touch: a tap on the first save-slot row starts a new game in slot 0 and opens the story cutscene.
tap(120, 114)
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'tapping slot 1 row starts a new game in slot 0')
check(rd('cutMode') == CUT_INTRO and rd('cutPage') == 0, 'new game opens the opening cutscene on page 1')
check((rd('storyFlags') & SF_INTRO) == 0, 'intro flag is not set while the cutscene is showing')
grab('stevie3d_intro_plateau')

# A turns the pages; the world stays frozen for the player while the cards are up.
x0 = rd('px', 'f')
hold(['UP'], 12); cycles(4)
check(abs(rd('px', 'f') - x0) < 0.01, 'the cutscene holds the player still while it shows')
press('A')
check(rd('cutMode') == CUT_INTRO and rd('cutPage') == 1, 'A turns the opening cutscene to page 2')
press('A'); press('A')
check(rd('cutPage') == 3, 'A reaches page 4 (FIND OLD MAN STEVE)')
grab('stevie3d_intro_steve')
# A tap on the bottom screen also turns the page.
tap(128, 100)
check(rd('cutPage') == 4, 'a pen tap turns the cutscene to page 5')
press('A')
check(rd('cutPage') == 5, 'A reaches page 6 (CONTROLS)')
grab('stevie3d_intro_controls')
press('A')
check(rd('cutMode') == CUT_NONE and rd('cutPage') == 0, 'A on the last page closes the cutscene')
check((rd('storyFlags') & SF_INTRO) != 0, 'closing the cutscene sets the intro-seen flag')

# Guidance: the goal is Old Man Steve until the slate is owned, then the chest.
wr('px', 0.0, 'f'); wr('pz', 22.0, 'f'); wr('vy', 0.0, 'f'); M[sym['onground']] = 1; cycles(12)
check(rd('dbgGoalX') == 2 and rd('dbgGoalZ') == 16, 'NEXT and the gold beacon point at Old Man Steve (2, 16) before the slate')
grab('stevie3d_goal_arrow')
rom_bytes = open(ROM, 'rb').read()
for s in (b'NEXT: TALK TO OLD MAN STEVE', b'FIND OLD MAN STEVE', b'THE HOLLOW KING WAKES', b'B / START: SKIP'):
    check(s in rom_bytes, 'ROM holds the text %s' % s.decode())
wr('slate', 1, 'i'); cycles(10)
check(rd('dbgGoalX') == 4 and rd('dbgGoalZ') == 11, 'after the slate, NEXT and the beacon point at the chest (4, 11)')

# Touch tabs and the page CLOSE button.
tap(150, 18)
check(rd('page') == 4, 'tapping the TUNE tab opens the game-numbers page')
grab('stevie3d_touch_tune')
tap(226, 7)
check(rd('page') == 0, 'tapping CLOSE on the TUNE page returns to the inventory')
tap(40, 18)
check(rd('page') == 1, 'tapping the MAP tab opens the map page')
grab('stevie3d_touch_map')
tap(16, 18)
check(rd('page') == 0, 'tapping the INV tab returns to the inventory')

# Touch pause menu: START opens it, tapping RETURN TO MENU row saves and goes to the slot picker.
press('START')
check(rd('paused') == 1, 'START pauses the game')
grab('stevie3d_touch_pause')
tap(120, 106)
check(rd('in_menu') == 1 and rd('menuPage') == 1, 'tapping RETURN TO MENU opens the slot picker')

# Loading the saved slot (which has the intro-seen flag) must not show the cutscene again.
tap(120, 114)
check(rd('in_menu') == 0 and rd('cutMode') == CUT_NONE, 'loading the saved slot goes straight into play with no cutscene')

# Midpoint cutscene: Ash's four missions done -> the Hollow King wakes and the second cutscene plays.
wr_at('chest', 12, 1, 'i')
wr_at('shrine', 8, 1, 'i')
wr_at('tower', 8, 1, 'i')
for i in range(3): wr_at('kindKilled', i * 4, 1, 'i')
cycles(20)
check(rd('stevieUnlocked') == 1, 'finishing Ash\'s four unlocks Stevie')
check((rd('storyFlags') & SF_MIDPOINT) != 0 and (rd('storyFlags') & SF_HOLLOW_AWAKE) != 0,
      'midpoint sets the twist and Hollow King awake flags')
check(rd('cutMode') == CUT_MIDPOINT and rd('cutPage') == 0, 'the Hollow King waking opens the midpoint cutscene')
grab('stevie3d_cut_midpoint')
press('A')
check(rd('cutMode') == CUT_MIDPOINT and rd('cutPage') == 1, 'A turns the midpoint cutscene to page 2')
press('B')
check(rd('cutMode') == CUT_NONE, 'B skips the midpoint cutscene')
check(rd('hollowHp') == 300, 'Hollow King starts at 300 HP after the midpoint cutscene')
print('all intro and touch checks passed')
