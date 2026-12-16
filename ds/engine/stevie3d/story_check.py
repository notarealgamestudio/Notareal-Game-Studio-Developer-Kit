#!/usr/bin/env python3
# Story check for Legend of Stevie (WP-7.136): the four-act arc, opening call card, midpoint twist,
# Hollow King boss, ending pages, saved story flags and the two boss TUNE rows.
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
def rd_at(n, off, fmt='i'):
    a = sym[n] + off; return struct.unpack('<' + fmt, bytes(M[a:a + struct.calcsize(fmt)]))[0]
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
def tp(x, z):
    wr('px', x, 'f'); wr('pz', z, 'f'); wr('vy', 0.0, 'f'); M[sym['onground']] = 1
    cycles(4)
def grab(name):
    img = emu.screenshot().convert('RGB')
    img.save(os.path.join(SHOTS, name + '.png'))
    return img

SF_INTRO, SF_MIDPOINT, SF_HOLLOW_AWAKE, SF_HOLLOW_DEAD, SF_ENDING = 1, 2, 4, 8, 16
BOT = 192

print('waiting boot...')
wait_for(lambda: rd('frames') >= 2, 300)
wait_for(lambda: rd('menuPage') == 1, 300)
cycles(20)
press('A')
check(rd('in_menu') == 0 and rd('activeSlot') == 0, 'A starts a new game in slot 0')
cycles(6)
check(rd('introT', 'f') > 0.0, 'opening call card timer starts on a new game')
check((rd('storyFlags') & SF_INTRO) == 0, 'intro flag is not set before the card fades')
grab('story_intro')
# The card must not block input: move while it is on screen.
x0 = rd('px', 'f')
hold(['UP'], 12)
cycles(4)
check(abs(rd('px', 'f') - x0) > 0.01 or rd('pz', 'f') != 18.0, 'opening card does not block movement')
wait_for(lambda: rd('introT', 'f') <= 0.0, 2500)
check((rd('storyFlags') & SF_INTRO) != 0, 'opening card auto-fades and sets the intro flag')

# Midpoint twist: Ash's four missions complete -> Stevie unlocks, the Hollow King wakes, sky darkens.
wr_at('chest', 12, 1, 'i')
wr_at('shrine', 8, 1, 'i')
wr_at('tower', 8, 1, 'i')
for i in range(3): wr_at('kindKilled', i * 4, 1, 'i')
cycles(8)
check(rd('stevieUnlocked') == 1, 'finishing Ash\'s four unlocks Stevie')
check((rd('storyFlags') & SF_MIDPOINT) != 0, 'midpoint flag is set')
check((rd('storyFlags') & SF_HOLLOW_AWAKE) != 0, 'midpoint wakes the Hollow King')
check(rd('hollowHp') == 300, 'Hollow King starts at 300 HP')
check(abs(rd('hollowHpMax', 'f') - 300.0) < 0.01 and abs(rd('hollowDmg', 'f') - 20.0) < 0.01,
      'boss TUNE rows default to 300 HP and 20 damage')
grab('story_midpoint')

# Story page shows the act, villain and state.
wr('page', 5, 'i'); cycles(20)
grab('story_page')
wr('page', 0, 'i'); cycles(4)

# Final boss: teleport into the north ring, wake him, hit him with the sword.
tp(0.0, -52.0)
wr('hollowState', 1, 'i'); wr('hollowT', 0.0, 'f')
wr('hollowX', 0.0, 'f'); wr('hollowZ', -54.5, 'f'); wr('hollowHp', 300, 'i')
wr('yaw', 0.0, 'f')
cycles(8)
check(rd('hollowState') in (1, 2, 3), 'Hollow King is active in the north ring')
grab('story_boss')
hp0 = rd('hollowHp')
press('A', 8, 18)
check(rd('hollowHp') < hp0, 'a sword swing damages the Hollow King')
# Finish him with one more hit.
wr('hollowHp', 1, 'i'); wr('hollowState', 1, 'i'); wr('hollowT', 0.0, 'f')
wr('hollowX', 0.0, 'f'); wr('hollowZ', -54.5, 'f'); wr('yaw', 0.0, 'f')
cycles(20)
press('A', 8, 18)
check((rd('storyFlags') & SF_HOLLOW_DEAD) != 0, 'defeating the Hollow King sets the defeated flag')
check(rd('endingT', 'f') > 0.0, 'defeating the Hollow King starts the ending pages')
cycles(20)
grab('story_ending')
for _ in range(5): press('A', 8, 12)
check(rd('endingT', 'f') <= 0.0, 'ending pages close after the last page')
check((rd('storyFlags') & SF_ENDING) != 0, 'ending flag is set after the ending')

# Save and load: SLT6 keeps the story flags and boss numbers.
press('START'); cycles(8)
check(rd('paused') == 1, 'START pauses after the ending')
press('B'); cycles(30)
check(rd('in_menu') == 1 and rd('menuPage') == 1, 'B saves and returns to the slot picker')
magic = struct.unpack('<I', bytes(M[sym['ramSlot']:sym['ramSlot'] + 4]))[0]
check(magic == 0x36544C53, 'slot uses the SLT6 magic')
check(rd_at('slotInfo', 24) == 1, 'slot card summary marks the finished story as PEACE')
grab('story_slots_peace')
press('A'); cycles(20)
check(rd('in_menu') == 0, 'A loads the saved slot')
check((rd('storyFlags') & (SF_MIDPOINT | SF_HOLLOW_AWAKE | SF_HOLLOW_DEAD | SF_ENDING)) ==
      (SF_MIDPOINT | SF_HOLLOW_AWAKE | SF_HOLLOW_DEAD | SF_ENDING), 'story flags survive save and load')
check(rd('hollowState') == 4, 'loaded finished save keeps the Hollow King defeated')
check(abs(rd('hollowHpMax', 'f') - 300.0) < 0.01 and abs(rd('hollowDmg', 'f') - 20.0) < 0.01,
      'boss TUNE numbers survive save and load')
print('all story checks passed')
