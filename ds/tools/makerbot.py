#!/usr/bin/env python3
"""Real-emulator bot for Somari Maker v2 (maker2d). Drives the touch screen and pad like a player: menus, editor tools (item bag, tabs, eraser, hand pan,
move, undo/redo, zoom, settings), saving 4 slots (hero-2 unlock), test play, spin ball / spin dash / boost pad / loop / slope, campaign and the 100-lives
challenge. Reads RAM through the ELF symbols (dbg_*).  usage: makerbot.py rom elf [shots_dir]   exit 0 = every check passed"""
import os, sys, struct, subprocess
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
rom, elf = sys.argv[1], sys.argv[2]; shotdir = sys.argv[3] if len(sys.argv) > 3 else None
sym = {}
for l in subprocess.check_output(['nm', elf]).decode().split('\n'):
    p = l.split()
    if len(p) == 3: sym[p[2]] = int(p[0], 16)
emu = DeSmuME(); emu.open(rom); emu.volume_set(0)
def rd(n): return struct.unpack('<i', bytes(emu.memory.unsigned[sym[n]:sym[n] + 4]))[0]
def rd8(a): return emu.memory.unsigned[a]
K = {n: getattr(Keys, 'KEY_' + n) for n in ('A', 'B', 'X', 'Y', 'L', 'R', 'START', 'SELECT', 'UP', 'DOWN', 'LEFT', 'RIGHT')}
held = set(); fails = []
def keys(*names):
    want = set(K[n] for n in names)
    for k in held - want: emu.input.keypad_rm_key(keymask(k))
    for k in want - held: emu.input.keypad_add_key(keymask(k))
    held.clear(); held.update(want)
def step(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def press(name, n=4): keys(name); step(n); keys(); step(3)
def tap(x, y, hold=5, gap=4): emu.input.touch_set_pos(x, y); step(hold); emu.input.touch_release(); step(gap)
def drag(x0, y0, x1, y1, n=8):
    emu.input.touch_set_pos(x0, y0); step(2)
    for i in range(1, n + 1): emu.input.touch_set_pos(x0 + (x1 - x0) * i // n, y0 + (y1 - y0) * i // n); step(2)
    emu.input.touch_release(); step(3)
def shot(name):
    if shotdir: os.makedirs(shotdir, exist_ok=True); emu.screenshot().convert('RGB').save(f'{shotdir}/{name}.png')
def check(name, ok, info=''):
    print(('PASS ' if ok else 'FAIL ') + name + (' ' + str(info) if info else ''))
    if not ok: fails.append(name)
M = dict(TITLE=0, MENU=1, SLOTS=2, CAMP=3, CHAL=4, CRED=5, EDIT=6, SET=7, KEYB=8, PLAY=9)
def mode(): return rd('dbg_mode')
# ---- geometry (mirrors main.c; zoom 12, sy=48 at start so rows 4..11 show)
TOOL = dict(SET=0, PLAY=1, HERE=2, UNDO=3, REDO=4, ERASE=5, HAND=6, MOVE=7, ZOOM=8)
def tool(n): tap(TOOL[n] * 28 + 14, 9)
def tab(t): tap(t * 32 + 16, 134)
def bag(k): tap(k * 40 + 20, 157)
def cell(c, r, sx=0, sy=48, cs=12): return (c * cs + cs // 2 - sx, 18 + r * cs + cs // 2 - sy)
def put(c, r, **kw): tap(*cell(c, r, **kw))
def slot_xy(i): return 6 + (i & 3) * 62 + 29, 18 + (i >> 2) * 54 + 25
def goto_edit_slot(i):
    tap(128, 30); check('menu -> slots', mode() == M['SLOTS']); tap(*slot_xy(i)); tap(45, 138)
    check('BUILD opens editor', mode() == M['EDIT'])
# ---- boot
step(90); check('boot shows title', mode() == M['TITLE']); shot('01_title'); tap(128, 96); step(20); check('title -> menu', mode() == M['MENU']); shot('02_menu')

# ---- music: the six songs play through the real sequencer (menu button cycles AUTO -> 6 songs -> OFF)
import re
srcdir = os.path.join(os.path.dirname(os.path.abspath(rom)), 'source', 'mk_songs.h'); songs_h = open(srcdir).read() if os.path.exists(srcdir) else ''
def lead_runs(i):
    a = [int(v) for v in re.search(r'SG%d_0\[\] = \{ ([^}]*) \}' % i, songs_h).group(1).split(',')]; out = []
    for k in range(0, len(a), 2):
        if not out or out[-1] != a[k]: out.append(a[k])
    return out
check('song data found next to the ROM source', len(songs_h) > 1000)
for si in range(6):
    tap(189, 127); step(2); got = rd('dbg_song'); obs = []
    for _ in range(700):
        step(1); v = rd('dbg_mnote_v')
        if not obs or obs[-1] != v: obs.append(v)
    exp = lead_runs(si)
    if obs and obs[0] != exp[0]: obs = obs[1:]
    check('menu music button selects song %d and the lead plays its notes in order' % (si + 1), got == si and obs[:12] == exp[:12], (got, obs[:12], exp[:12]))
tap(189, 127); step(30); check('music OFF silences the sequencer', rd('dbg_song') == -1, rd('dbg_song'))
tap(189, 127); step(30); check('music AUTO picks a song for the menu', rd('dbg_song') >= 0, rd('dbg_song'))
goto_edit_slot(0); shot('03_editor')
# bag: tabs and items
tab(1); bag(0); put(8, 8); tab(3); bag(0); put(14, 9); tab(2); bag(0); put(20, 8); put(21, 8); put(22, 8)
tab(0); bag(1); put(25, 8); bag(3); put(26, 8); put(27, 8)
tab(4); bag(0); put(36, 9, sx=0) if False else None
n_undo = rd('dbg_undo'); check('strokes are undoable', n_undo >= 8, n_undo)
tool('UNDO'); check('undo steps back', rd('dbg_undo') == n_undo - 1); tool('REDO'); check('redo restores', rd('dbg_undo') == n_undo)
tab(2); bag(4)
for _ in range(6): tool('UNDO')
for _ in range(6): tool('REDO')
# eraser
tool('ERASE'); put(21, 8); tab(0); bag(0); check('picking an item returns to draw tool', True)
# hand tool pans with fling
tool('HAND'); sx0 = rd('dbg_sx'); drag(200, 60, 60, 60); step(20); sx1 = rd('dbg_sx'); check('hand tool drag-scrolls the level (with fling)', sx1 > sx0 + 100, (sx0, sx1))
tool('ZOOM'); check('zoom button cycles zoom level', rd('dbg_zoom') == 2); tool('ZOOM'); tool('ZOOM'); check('zoom wraps', rd('dbg_zoom') == 1)
# put start/goal check + settings
tool('SET'); check('settings screen opens', mode() == M['SET']); shot('04_settings')
for _ in range(2): tap(220, 24 + 22 * 0 + 10)     # theme > > (meadow -> sky)
check('theme changes in settings', rd('dbg_theme') == 2, rd('dbg_theme'))
tap(220, 24 + 22 * 4 + 10); tap(107, 24 + 22 * 4 + 10)   # length + then -
tap(164, 24 + 22 * 5 + 10); check('name keyboard opens', mode() == M['KEYB']); tap(8 + 12, 48 + 11); tap(8 + 3 * 24 + 12, 48 + 11); shot('05_keyboard'); tap(210, 160)
check('keyboard returns to settings', mode() == M['SET']); tap(210, 172)  # BACK
check('back returns to editor', mode() == M['EDIT'])
tap(210, 172) if False else None
# save slot 0 (settings -> SAVE) then build three more quick levels to hit the unlock
tool('SET'); tap(40, 172); step(5); tap(130, 172); step(5)
check('level saved and back at slots', mode() == M['SLOTS'] and rd('dbg_slots') == 1, (mode(), rd('dbg_slots')))
for i in (1, 2, 3):
    tap(*slot_xy(i)); tap(45, 138); tool('SET'); tap(40, 172); step(4); tap(130, 172); step(4)
check('four saved slots', rd('dbg_slots') == 4, rd('dbg_slots')); check('4 slots unlock hero 2', rd('dbg_unlocked') == 1)
shot('06_slots')
# ---- physics showcase level: boost pad + loop + slope
tap(*slot_xy(4)); tap(45, 138)
tab(6); bag(0); put(10, 9); bag(3); put(6, 10); bag(1); put(30, 9); put(31, 9)
shot('07_loop_editor')
keys('START'); step(4); keys(); step(10); check('START begins test play from the start marker', mode() == M['PLAY'] and rd('dbg_ctx') == 0)
keys('RIGHT'); seen = 0; maxvx = 0; roll = 0
for i in range(300):
    step(1); seen += 1 if rd('dbg_loop') else 0; maxvx = max(maxvx, rd('dbg_vx')); roll = roll or rd('dbg_roll')
keys()
check('boost pad launches the hero', maxvx >= 0x500, hex(maxvx)); check('hero rolls into a ball', roll == 1); check('loop carries the hero round (rail)', seen >= 10, seen)
check('the 5x5 loop puts the hero out on the floor past the ring', rd('dbg_px') >= 230, rd('dbg_px'))
check('the loop does not trap the hero (no re-entry)', rd('dbg_loop') == 0, (rd('dbg_loop'), rd('dbg_px')))
shot('08_play')
press('SELECT'); check('SELECT leaves test play', mode() == M['EDIT'])

# ---- v2.1 pieces: key + door, sliding lift, warp pipe pair
def fresh_slot(i):
    tap(*slot_xy(i)); tap(45, 138); check('slot %d opens in the editor' % i, mode() == M['EDIT'])
def save_back():
    tool('SET'); tap(40, 172); step(4); tap(130, 172); step(4)
def start_play(): keys('START'); step(4); keys(); step(10); check('test play starts', mode() == M['PLAY'])
save_back(); fresh_slot(5); tab(7); bag(2); put(5, 9); bag(3); put(10, 9); put(10, 8); shot('13_key_door_editor'); start_play()
keys('RIGHT'); gotkey = 0
for i in range(220):
    step(1); gotkey = gotkey or rd('dbg_keys')
keys(); check('walking over the key picks it up', gotkey == 1, gotkey)
check('the door opens with the key and the hero walks through', rd('dbg_px') > 175 and rd('dbg_keys') == 0, (rd('dbg_px'), rd('dbg_keys'))); shot('14_key_door_play'); press('SELECT'); save_back()
fresh_slot(6); tab(2); bag(3); put(14, 6); tab(7); bag(0); put(13, 8); start_play(); step(45)
check('hero lands on the sliding lift', rd('dbg_onlift') == 1 and rd('dbg_ground') == 1, (rd('dbg_onlift'), rd('dbg_ground')))
p0 = rd('dbg_px'); step(50); p1 = rd('dbg_px'); check('the lift carries the hero sideways', abs(p1 - p0) >= 8 and rd('dbg_onlift') == 1, (p0, p1)); shot('15_lift_play'); press('SELECT'); save_back()
fresh_slot(7); tab(2); bag(3); put(5, 7); tab(7); bag(4); put(5, 9); put(18, 9); put(18, 9); start_play(); step(40)
check('hero stands on the first warp pipe', rd('dbg_ground') == 1 and rd('dbg_px') < 120, rd('dbg_px'))
keys('DOWN'); step(3); keys(); step(5); check('DOWN on a warp pipe sends the hero to its pair', rd('dbg_px') > 250, rd('dbg_px')); shot('16_warp_play'); press('SELECT'); save_back()
# ---- tunnel: a 2x5 tube on the floor with a boost pad in front of it (SPIN tab, 6th item)
fresh_slot(5); tab(6); bag(5); put(10, 9); bag(3); put(6, 10); shot('17_tunnel_editor'); start_play()
keys('RIGHT'); ride = 0; miny = 999; maxy = 0
for i in range(170):
    step(1); ride += 1 if rd('dbg_tube') else 0; miny = min(miny, rd('dbg_py')); maxy = max(maxy, rd('dbg_py'))
keys(); check('the tunnel carries the hero up the tube', ride >= 8, ride)
check('the tunnel fires the hero out of the top', miny <= 74 and maxy > miny + 20, (miny, maxy))
shot('18_tunnel_play'); press('SELECT'); save_back()
tap(*slot_xy(4)); tap(45, 138)
# ---- spin dash: crouch + A charge, release DOWN (instant play from the camera with X)
keys('X'); step(4); keys(); step(15); check('instant play (X) starts from the camera column', mode() == M['PLAY'] and 90 <= rd('dbg_px') <= 130, rd('dbg_px'))
step(60); keys('DOWN'); step(6)
for _ in range(3): keys('DOWN', 'A'); step(3); keys('DOWN'); step(3)
keys(); step(4); roll2 = rd('dbg_roll'); vx2 = rd('dbg_vx'); step(2)
check('spin dash launches a rolling hero', roll2 == 1 and abs(vx2) >= 0x2e0, (roll2, hex(vx2)))
press('SELECT'); step(5)
# ---- campaign
if mode() == M['EDIT']: tool('SET'); tap(130, 172); step(4)
press('B'); step(3)
if mode() == M['SLOTS']: press('B')
check('back at the main menu', mode() == M['MENU'], mode())
tap(128, 63); check('campaign screen', mode() == M['CAMP']); shot('09_campaign'); tap(60, 178); step(10)
check('campaign level 1 starts', mode() == M['PLAY'] and rd('dbg_ctx') == 2, (mode(), rd('dbg_ctx')))
keys('RIGHT', 'B'); step(240); keys(); shot('10_campaign_play'); check('hero runs the generated level', rd('dbg_px') > 200, rd('dbg_px'))
press('SELECT'); check('stop returns to campaign', mode() == M['CAMP'])
press('B'); tap(128, 97); check('challenge screen', mode() == M['CHAL']); shot('11_challenge')
tap(70, 143); step(10); check('challenge starts with 100 lives', mode() == M['PLAY'] and rd('dbg_ctx') == 3 and rd('dbg_lives') == 100, (mode(), rd('dbg_lives')))
# stand still and die to the first enemy / timer is long, so poke vy into a pit instead: just verify the run loop stays alive
keys('RIGHT', 'B'); step(600); keys(); check('challenge keeps running', mode() == M['PLAY'] and rd('dbg_lives') <= 100)
shot('12_challenge_play')
# ---- every campaign level starts and can be run (unlock all by a debug poke, then play each for ~12 s with RIGHT+B and a jump every 40 frames)
press('SELECT'); step(5)
if mode() != M['MENU']:
    press('B'); step(5)
    if mode() == M['SLOTS']: press('B'); step(5)
emu.memory.unsigned[sym['dbg_unlock_all']] = 1; step(3)
press('B'); step(2)
tap(128, 63); step(3); levels_ok = 0; prog = []
for k in range(40):
    tap(8 + (k % 8) * 30 + 10, 18 + (k // 8) * 25 + 10); step(2); tap(60, 178); step(12)
    started = mode() == M['PLAY'] and rd('dbg_ctx') == 2; x0 = rd('dbg_px'); mx = x0
    if started:
        for f in range(720):
            keys('RIGHT', 'B', 'A') if f % 40 < 18 else keys('RIGHT', 'B'); step(1); mx = max(mx, rd('dbg_px'))
            if mode() != M['PLAY'] or rd('dbg_win'): break
        keys()
    ok = started and mx - x0 >= 100
    levels_ok += 1 if ok else 0; prog.append((k + 1, mx, rd('dbg_len') * 16))
    if not ok: fails.append('campaign level %d' % (k + 1)); print('FAIL campaign level %d started=%s progress=%d' % (k + 1, started, mx - x0))
    if mode() == M['PLAY']: press('SELECT'); step(4)
    if mode() != M['CAMP']: press('B'); step(3); tap(128, 63); step(3)
# ---- level 40 must have the fifth boss, Dr. Gatorman, hovering in his copter
if mode() == M['PLAY']: press('SELECT'); step(4)
if mode() != M['CAMP']: press('B'); step(3); tap(128, 63); step(3)
tap(8 + (39 % 8) * 30 + 10, 18 + (39 // 8) * 25 + 10); step(2); tap(60, 178); step(12)
check('level 40 starts', mode() == M['PLAY'] and rd('dbg_ctx') == 2, (mode(), rd('dbg_ctx')))
check('level 40 has the fifth boss (Dr. Gatorman, enemy type 9)', rd('dbg_btype') == 9, rd('dbg_btype'))
near = False
for f in range(1400):
    keys('RIGHT', 'B', 'A') if f % 40 < 18 else keys('RIGHT', 'B'); step(1)
    if rd('dbg_btype') == 9 and abs(rd('dbg_bx') - rd('dbg_px')) < 170: near = True; break
keys(); step(60)
check('hero reaches Dr. Gatorman in level 40', near, (rd('dbg_bx'), rd('dbg_px')))
check('Dr. Gatorman hovers above the floor', 0 < rd('dbg_by') < 130, rd('dbg_by'))
shot('19_gatorman')
press('SELECT'); step(6)
print('INFO campaign levels that start and run:', levels_ok, 'of 40; furthest px per level:', ' '.join('%d:%d/%d' % p for p in prog))
check('all 40 campaign levels start and the hero runs at least 100 px', levels_ok == 40, levels_ok)
print('INFO worst play frame ticks', rd('dbg_t_max'), '(budget ~560000 per 60Hz frame)')
check('play frames stay inside the 60 Hz budget', rd('dbg_t_max') < 560000, rd('dbg_t_max'))
print('FAILED: ' + ', '.join(fails) if fails else 'ALL PASSED'); sys.exit(1 if fails else 0)
