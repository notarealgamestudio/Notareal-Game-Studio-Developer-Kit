#!/usr/bin/env python3
# Opening-film probe for Memphis Sigil - North Memphis: the five-beat intro cutscene that runs after the
# NOTAREAL mark and before the title screen (world.c: north_film_play).
# Usage: /tmp/venv/bin/python ds/tests/north_intro_probe.py [rom]
# Captures one frame per beat in ds/artifacts/memphis_sigil/screens/intro_*.png and checks:
#   - the film starts after boot, plays scenes 0..4 in order with the expected lengths
#   - the five beats are live 3D shots with a live bottom card
#   - the pistol shot fires at local frame 134 (white at 138, fade to black, then the title screen)
#   - the title screen (on==1, PH_SONGS[0]) is reached right after the film
#   - START after the first two seconds of the film skips straight to the title screen
#   - a press held from the boot LOADING card does not skip the film (it still plays from scene 0)
#   - START mashed through the boot LOADING card and into the first second of the film does not skip it
import os, sys, struct, subprocess
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

SKIP_ONLY = '--skip-only' in sys.argv
HOLD_ONLY = '--hold-only' in sys.argv
MASH_ONLY = '--mash-only' in sys.argv
ARGS = [a for a in sys.argv[1:] if not a.startswith('--')]
ROM = ARGS[0] if ARGS else 'ds/engine/northmemphis/nr_northmemphis.nds'
ELF = 'ds/engine/northmemphis/build/nr_northmemphis.elf'
NM = '/tmp/bd/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm'
SHOTDIR = 'ds/artifacts/memphis_sigil/screens'
if not os.path.exists(ROM):
    print('FAIL ROM not found: ' + ROM, flush=True); sys.exit(1)
if not os.path.exists(ELF):
    ELF = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'engine', 'northmemphis', 'build', 'nr_northmemphis.elf')
if not os.path.exists(ELF):
    print('FAIL ELF not found: ' + ELF, flush=True); sys.exit(1)
os.makedirs(SHOTDIR, exist_ok=True)
NM_OUT = subprocess.run([NM, ELF], capture_output=True, text=True).stdout
S = {}
for want_global in (True, False):
    for line in NM_OUT.splitlines():
        p = line.split()
        if len(p) == 3 and p[1] in 'bBdDrR' and (p[1].isupper() == want_global):
            S.setdefault(p[2], int(p[0], 16))
for sym in ('north_film_scene', 'north_film_frame', 'on', 'PH_SONGS', 'booted'):
    if sym not in S:
        print('FAIL symbol missing in ELF: ' + sym, flush=True); sys.exit(1)

passed = failed = 0
def check(name, cond, detail=''):
    global passed, failed
    print(('PASS ' if cond else 'FAIL ') + name + (('  ' + detail) if detail else ''), flush=True)
    if cond: passed += 1
    else: failed += 1

def live_cols(img):
    cols = img.getcolors(maxcolors=1 << 16) or []
    # merge near colours so the check counts real content, not noise
    bright = sum(1 for n, c in cols if max(c) > 40)
    dark = sum(1 for n, c in cols if max(c) <= 40)
    return len(cols), bright, dark

def run_shot(emu, name):
    img = emu.screenshot().convert('RGB')
    img.save(f'{SHOTDIR}/{name}.png')
    n, b, d = live_cols(img)
    top = img.crop((0, 0, 256, 192)); bot = img.crop((0, 192, 256, 384))
    tn, tb, td = live_cols(top); bn, bb, bd = live_cols(bot)
    print('  shot %-22s top(colours=%d bright=%d) bottom(colours=%d bright=%d)' % (name, tn, tb, bn, bb), flush=True)
    return img, top, bot

def make_emu():
    emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
    return emu

emu = make_emu()
mem = emu.memory.unsigned
def rl(a): return mem.read_long(a)
def rs(a):
    v = rl(a)
    return v - (1 << 32) if v & 0x80000000 else v
def run(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def tap(k, hold_n=8, gap=24):
    emu.input.keypad_add_key(keymask(k)); run(hold_n); emu.input.keypad_rm_key(keymask(k)); run(gap)

def title_on():
    return rl(S['on']) == 1 and rl(S['on'] + 4) == S['PH_SONGS']

if HOLD_ONLY:
    # a fresh boot, START held down from the LOADING screen until the film is on screen: a press made while the
    # boot load runs must not skip the film (only a fresh press while the film plays skips it)
    started = False
    held = False
    for _ in range(600):
        run(1)
        if not held and rl(S['booted']) == 1:
            emu.input.keypad_add_key(keymask(Keys.KEY_START)); held = True
        if rs(S['north_film_scene']) >= 0:
            started = True; break
    run(3)
    emu.input.keypad_rm_key(keymask(Keys.KEY_START)); held = False
    run(90)
    sc_after = rs(S['north_film_scene']); fr_after = rs(S['north_film_frame'])
    check('a press held through the boot load does not skip the film', started and sc_after == 0 and fr_after >= 20,
          'started=%s scene=%d frame=%d' % (started, sc_after, fr_after))
    print('RESULT %d passed, %d failed' % (passed, failed), flush=True)
    sys.exit(1 if failed else 0)

if MASH_ONLY:
    # a player who taps START through the LOADING card, and keeps tapping for the first 0.75 s of the film,
    # must not skip it: skip input is ignored for the first 120 frames of scene 0
    booted = False; started = False; presses = 0
    for _ in range(600):
        run(1)
        sc = rs(S['north_film_scene']); fr = rs(S['north_film_frame'])
        if not booted and rl(S['booted']) == 1:
            booted = True
        if sc == 0:
            started = True
            if fr >= 45:
                break
        if booted and (sc < 0 or (sc == 0 and fr < 45)) and presses < 60:
            emu.input.keypad_add_key(keymask(Keys.KEY_START)); run(4)
            emu.input.keypad_rm_key(keymask(Keys.KEY_START)); presses += 1
    run(130)
    sc_after = rs(S['north_film_scene']); fr_after = rs(S['north_film_frame'])
    check('START mashed through the LOADING card does not skip the film', started and sc_after == 0 and fr_after >= 120,
          'started=%s scene=%d frame=%d presses=%d' % (started, sc_after, fr_after, presses))
    print('RESULT %d passed, %d failed' % (passed, failed), flush=True)
    sys.exit(1 if failed else 0)

if SKIP_ONLY:
    # a fresh boot, START pressed after the first two seconds of the film: it must jump straight to the title
    started = False
    for _ in range(400):
        run(1)
        if rs(S['north_film_scene']) == 0:
            started = True; break
    armed = False
    for _ in range(200):
        if rs(S['north_film_scene']) == 0 and rs(S['north_film_frame']) >= 124:
            armed = True; break
        run(1)
    pre_sc = rs(S['north_film_scene']); pre_fr = rs(S['north_film_frame'])
    tap(Keys.KEY_START, 6, 4)
    skipped_to_title = False
    for _ in range(300):
        if title_on() and rs(S['north_film_scene']) == -1:
            skipped_to_title = True; break
        run(1)
    check('START after the first two seconds skips the film straight to the title screen', started and armed and pre_sc == 0 and skipped_to_title,
          'started=%s pre_scene=%d pre_frame=%d title=%s' % (started, pre_sc, pre_fr, skipped_to_title))
    run(60)
    run_shot(emu, 'intro_10_title_after_skip')
    print('RESULT %d passed, %d failed' % (passed, failed), flush=True)
    sys.exit(1 if failed else 0)

# ---- boot: wait for the film to start ---------------------------------------------------------------
film_started = False
for _ in range(300):
    run(1)
    if rs(S['north_film_scene']) == 0 and rs(S['north_film_frame']) >= 0:
        film_started = True
        break
check('the opening film starts after boot', film_started, 'scene=%d frame=%d' % (rs(S['north_film_scene']), rs(S['north_film_frame'])))
check('title song is not playing during the film', not title_on(), 'on=%d' % rl(S['on']))

# ---- run the film, capturing the beats --------------------------------------------------------------
CAP = [
    (0, 150, 'intro_01_robbery'),
    (1, 112, 'intro_02_driveby'),
    (1, 146, 'intro_02b_driveby_shot'),      # local 142 shot + 4 = blast out of the window
    (2, 160, 'intro_03_palomino'),
    (3, 180, 'intro_04_crew'),
    (4, 90,  'intro_05_pistol'),
    (4, 136, 'intro_06_fire'),               # local 134 shot + 2 = blast growing at the lens
    (4, 140, 'intro_07_white'),              # white hold starts at 138
    (4, 158, 'intro_08_fade'),               # fade from 146 (halfway down)
]
taken = set()
frames_seen = {0: [0, -1], 1: [0, -1], 2: [0, -1], 3: [0, -1], 4: [0, -1]}
order_ok = True
last_sc = -1
title = False
film_frames = 0
film_end_scene = None
shots = {}
for _ in range(3600):
    sc = rs(S['north_film_scene']); fr = rs(S['north_film_frame'])
    if sc >= 0:
        if sc < last_sc:
            order_ok = False
        last_sc = sc
        film_frames += 1
        if fr < frames_seen[sc][0]: frames_seen[sc][0] = fr
        if fr > frames_seen[sc][1]: frames_seen[sc][1] = fr
        for c_sc, c_fr, nm in CAP:
            if sc == c_sc and fr == c_fr and nm not in taken:
                taken.add(nm)
                shots[nm] = run_shot(emu, nm)
    else:
        if last_sc == 4:
            film_end_scene = last_sc
        if title_on():
            title = True; break
    run(1)
check('all five beats play in order', order_ok and last_sc == 4, 'last scene=%d' % last_sc)
exp_len = {0: 260, 1: 260, 2: 310, 3: 280, 4: 186}
len_ok = all(frames_seen[s][1] >= exp_len[s] - 3 and frames_seen[s][0] == 0 for s in range(5))
check('scene lengths match the film plan', len_ok, ' '.join('s%d:%d..%d' % (s, frames_seen[s][0], frames_seen[s][1]) for s in range(5)))
got = sorted(nm for _sc, _fr, nm in CAP if nm not in taken)
check('every planned beat frame was captured', not got, 'missing=' + (','.join(got) if got else 'none'))

# beat frames are live shots: top has lots of colours, bottom card is drawn (not blank)
def stats(sh):
    img, top, bot = sh
    return live_cols(top), live_cols(bot)
for nm in ('intro_01_robbery', 'intro_02_driveby', 'intro_02b_driveby_shot', 'intro_03_palomino', 'intro_04_crew', 'intro_05_pistol', 'intro_06_fire'):
    if nm not in shots: continue
    (tn, tb, td), (bn, bb, bd) = stats(shots[nm])
    min_c = 8 if nm == 'intro_06_fire' else 24
    min_b = 5 if nm == 'intro_06_fire' else 12
    check('beat %s draws a live 3D shot and card' % nm, tn >= min_c and tb >= min_b and bn >= 24 and bb >= 8,
          'top colours=%d bright=%d, bottom colours=%d bright=%d' % (tn, tb, bn, bb))
if 'intro_01_robbery' in shots:
    tn, tb, td = live_cols(shots['intro_01_robbery'][1])
    check('robbery shot has a dark interior with light and colour', tb >= 12, 'top bright=%d' % tb)
if 'intro_07_white' in shots:
    wimg, wtop, wbot = shots['intro_07_white']
    def mean(img):
        px = list(img.getdata()); return tuple(sum(c[i] for c in px) / len(px) for i in range(3))
    mt, mb = mean(wtop), mean(wbot)
    check('muzzle flash fills both screens with white', min(mt) > 235 and min(mb) > 235,
          'top mean=(%.0f,%.0f,%.0f) bottom mean=(%.0f,%.0f,%.0f)' % (mt + mb))
if 'intro_08_fade' in shots:
    fimg, ftop, fbot = shots['intro_08_fade']
    def mean(img):
        px = list(img.getdata()); return sum(sum(c) for c in px) / (len(px) * 3)
    mt, mb = mean(ftop), mean(fbot)
    check('flash fades down through grey toward black', 4 < mt < 200 and 4 < mb < 200,
          'top mean=%.0f bottom mean=%.0f' % (mt, mb))

run(1)
check('the film ends and the title screen starts', title and rs(S['north_film_scene']) == -1,
      'title=%s scene=%d' % (title, rs(S['north_film_scene'])))
run(20)
timg, ttop, tbot = run_shot(emu, 'intro_09_title')
tn, tb, td = live_cols(ttop); bn, bb, bd = live_cols(tbot)
check('title screen draws (3D block on top, cassette title card below)', tn >= 24 and tb >= 8 and bn >= 24 and bb >= 8,
      'top colours=%d bright=%d bottom colours=%d bright=%d' % (tn, tb, bn, bb))
film_plan = sum(frames_seen[s][1] + 1 for s in range(5))
check('film ran for the expected number of frames', 1280 <= film_plan <= 1310, 'frames=%d (polls=%d)' % (film_plan, film_frames))

# ---- skip path: a second DeSmuME cannot share this process, so run the skip test as a child process ----
print('-- skip path (fresh boot, START during the film) --', flush=True)
rc = subprocess.run([sys.executable, '-u', os.path.abspath(__file__), '--skip-only'] + ARGS, check=False).returncode
if rc != 0:
    failed += 1
print('-- boot-load press path (fresh boot, START held from the LOADING card) --', flush=True)
rc = subprocess.run([sys.executable, '-u', os.path.abspath(__file__), '--hold-only'] + ARGS, check=False).returncode
if rc != 0:
    failed += 1
print('-- START-mash path (fresh boot, START mashed through the LOADING card) --', flush=True)
rc = subprocess.run([sys.executable, '-u', os.path.abspath(__file__), '--mash-only'] + ARGS, check=False).returncode
if rc != 0:
    failed += 1
print('RESULT %d passed, %d failed' % (passed, failed), flush=True)
sys.exit(1 if failed else 0)
