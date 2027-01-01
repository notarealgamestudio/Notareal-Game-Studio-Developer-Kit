#!/usr/bin/env python3
# Release sanity probe for Memphis Sigil - North Memphis.
# Run after the release ROM is built and copied to ds/artifacts/memphis_sigil/north_memphis.nds.
# Usage: /tmp/venv/bin/python ds/tests/north_release_probe.py [--strict] [rom]
# --strict turns missing release-feature symbols/content into FAIL. Without --strict those checks print
# SKIP, so the probe can be used while a release feature is still being built.
import os, sys, re, struct, subprocess
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

STRICT = '--strict' in sys.argv
ARGS = [a for a in sys.argv[1:] if not a.startswith('--')]
ROM = ARGS[0] if ARGS else 'ds/artifacts/memphis_sigil/north_memphis.nds'
ELF = 'ds/engine/northmemphis/build/nr_northmemphis.elf'
NM = '/tmp/bd/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm'
SHOTDIR = 'ds/artifacts/memphis_sigil/screens'
if not os.path.exists(ELF):
    ELF = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'engine', 'northmemphis', 'build', 'nr_northmemphis.elf')
if not os.path.exists(ROM):
    print('FAIL ROM not found: ' + ROM, flush=True); sys.exit(1)
if not os.path.exists(ELF):
    print('FAIL ELF not found: ' + ELF + ' (build ds/engine/northmemphis first)', flush=True); sys.exit(1)
os.makedirs(SHOTDIR, exist_ok=True)
ROM_BYTES = open(ROM, 'rb').read()
NM_OUT = subprocess.run([NM, ELF], capture_output=True, text=True).stdout
S = {}
for want_global in (True, False):
    for line in NM_OUT.splitlines():
        p = line.split()
        if len(p) == 3 and p[1] in 'bBdDrR' and (p[1].isupper() == want_global):
            S.setdefault(p[2], int(p[0], 16))

passed = failed = skipped = 0
def check(name, cond, detail=''):
    global passed, failed
    print(('PASS ' if cond else 'FAIL ') + name + (('  ' + detail) if detail else ''), flush=True)
    if cond: passed += 1
    else: failed += 1

def optional(name, cond, ready=True, detail='', missing=''):
    """Pass/fail when the feature exists; SKIP when not built yet, unless --strict."""
    global passed, failed, skipped
    if not ready:
        if STRICT:
            check(name, False, (detail + ' ' if detail else '') + (missing or 'missing release feature/symbol'))
        else:
            print('SKIP ' + name + (('  ' + (detail or missing)) if (detail or missing) else ''), flush=True)
            skipped += 1
        return
    check(name, cond, detail)

emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
mem = emu.memory.unsigned
def rl(a): return mem.read_long(a)
def rs(a):
    v = rl(a)
    return v - (1 << 32) if v & 0x80000000 else v
def r8(a): return mem.read_byte(a)
def rf(a): return struct.unpack('<f', struct.pack('<I', rl(a)))[0]
def wl(a, v): emu.memory.write_long(a, v & 0xffffffff)
def cstr(a, n=48): return bytes(mem.read_byte(a + i) for i in range(n)).split(b'\0')[0].decode('ascii', 'replace')
def run(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def tap(k, hold_n=8, gap=24):
    emu.input.keypad_add_key(keymask(k)); run(hold_n); emu.input.keypad_rm_key(keymask(k)); run(gap)

def shot(name):
    img = emu.screenshot().convert('RGB')
    img.save(f'{SHOTDIR}/{name}.png')
    cols = img.getcolors(maxcolors=1 << 16) or []
    bright = sum(1 for n, c in cols if len(c) >= 3 and max(c) > 48 for _ in range(min(n, 1)))
    # a live screen has several colours and some pixels above near-black
    live = len(cols) >= 8 and bright >= 4
    print('  shot %s  colours=%d live=%s' % (name, len(cols), live), flush=True)
    return img, live

# ---- constants/content already in the ROM and ELF (do not need to boot the game) -------------------------
DISTRICT_NAMES = ('SMOKEY CITY', 'FRAYSER', 'RALEIGH', 'HYDE PARK', 'WHITEHAVEN', 'FOUR CORNERS', 'RIVERSIDE', 'PYRAMID')
new_districts = all(x.encode() in ROM_BYTES for x in DISTRICT_NAMES)
has_dist_syms = 'DIST' in S and 'ROAD' in S
optional('7 district names and road data are present',
         new_districts and has_dist_syms, ready=new_districts and has_dist_syms,
         detail='DIST/ROAD symbols + ' + ', '.join(DISTRICT_NAMES),
         missing='new districts not in ROM/ELF yet')
MASTER_TAPES = ('WORLD OF A PSYCHO', 'GOIN UNDERCOVER', 'THE RETURN OF PSYCHO', 'WANTED DEAD OR ALIVE',
                'THE SINGLE', 'LIVIN IN A CASKET', '19 TINI 5', 'NIGGAZ OF DESTRUCTION')
check('8 master tapes and MASTERS table are present',
      'MASTERS' in S and 'ec_masters' in S and all(t.encode() in ROM_BYTES for t in MASTER_TAPES),
      'MASTERS=%s ec_masters=%s' % ('MASTERS' in S, 'ec_masters' in S))

ENDING_SYMS = [s for s in S if re.search(r'(ending|final_night|final_scene|final_choice|final_t|warehouse_night|truth_end)', s, re.I)]
ending_text = all(t.encode() in ROM_BYTES for t in ('BURN', 'KEEP'))
optional('final warehouse night and burn/keep ending symbols are present',
         bool(ENDING_SYMS) and ending_text, ready=bool(ENDING_SYMS) or ending_text,
         detail=('symbols: ' + ','.join(sorted(ENDING_SYMS)[:6])) if ENDING_SYMS else 'BURN/KEEP text only',
         missing='no ending/final-night globals or BURN/KEEP text yet')

STUDIO_TIME_RE = re.compile(r'(seq|studio|snd|music).*(tick|time|clock|ms|dt)|(tick|time|clock|ms|dt).*(seq|studio|snd|music)', re.I)
TIMING_SYMS = sorted(s for s in S if STUDIO_TIME_RE.search(s))
BASE_STUDIO = all(s in S for s in ('P', 'view')) and (('seq_dt' in S) or ('seq_frame' in S) or ('studio_radio_tick' in S))
optional('studio shell and real-time timing symbols are present',
         BASE_STUDIO and bool(TIMING_SYMS), ready=BASE_STUDIO and bool(TIMING_SYMS),
         detail=('P/view/seq ok; timing: ' + ','.join(TIMING_SYMS[:8])) if TIMING_SYMS else 'P/view/seq ok; no timing symbol',
         missing='studio timing globals/functions not found yet')

RELEASE_FEATURES = ('FIRST JOB', 'SHOW NIGHT', 'ENCORE NIGHT', 'BURN THE TAPES', 'KEEP THE GAME GOING',
                    'SELECT: HORN', 'CURSED %d', 'WHITEHAVEN', 'THE PYRAMID')
FEATURE_SYMS = ('first_job_done', 'club_shows', 'payout_t', 'job_retry_t', 'world_ending', 'final_night',
                'car_kind', 'tcar_kind', 'horn_t', 'crash_t', 'st_hit_t')
missing_txt = [t for t in RELEASE_FEATURES if t.encode() not in ROM_BYTES]
missing_sym = [s for s in FEATURE_SYMS if s not in S]
check('first job, show nights, endings, vehicles, and HUD content are built in',
      not missing_txt and not missing_sym,
      'missing text=%s symbols=%s' % (missing_txt or 'none', missing_sym or 'none'))

# ---- boot / title / world ------------------------------------------------------------------------------
boot_img = None; boot_live = False
for _ in range(90):
    run(1)
    img = emu.screenshot().convert('RGB')
    cols = img.getcolors(maxcolors=1 << 16) or []
    if len(cols) >= 8:
        bright = sum(1 for n, c in cols if len(c) >= 3 and max(c) > 48 for _ in range(min(n, 1)))
        if bright >= 4:
            img.save(f'{SHOTDIR}/release_01_boot_logo.png')
            boot_img = img
            boot_live = True
            print('  shot release_01_boot_logo  colours=%d live=%s' % (len(cols), boot_live), flush=True)
            break
if boot_img is None:
    img = emu.screenshot().convert('RGB'); img.save(f'{SHOTDIR}/release_01_boot_logo.png')
    print('  shot release_01_boot_logo  colours=stuck-dark', flush=True)
check('boot frame draws the studio mark (not a black screen)', boot_live)

title = False
if 'on' in S and 'PH_SONGS' in S:
    for _ in range(4000):
        if rl(S['on']) == 1 and rl(S['on'] + 4) == S['PH_SONGS']:
            title = True; break
        run(1)
run(20)
title_img, title_live = shot('release_02_title')
check('title screen is reached and draws', title and title_live, 'title=%s live=%s' % (title, title_live))

tap(Keys.KEY_START, 8, 30)
started = False
if 'en' in S:
    for _ in range(6000):
        if r8(S['en'] + 44) == 1:
            started = True; break
        run(1)
run(700)
world_img, world_live = shot('release_03_world')
px = rf(S['st_px']) if 'st_px' in S else float('nan')
pz = rf(S['st_pz']) if 'st_pz' in S else float('nan')
dist = rs(S['st_district']) if 'st_district' in S else -999
check('START enters SMOKEY CITY', started and dist == 0 and abs(px) < 1.0 and abs(pz - 18.0) < 1.5 and world_live,
      'district %s pos (%.2f, %.2f) live=%s' % (dist, px, pz, world_live))

# 600 more frames: the clock advances, so the world loop is still alive (no exception screen freeze).
c0 = rl(S['clock_min']) if 'clock_min' in S else None
d0 = rl(S['day_no']) if 'day_no' in S else None
m0_live = rl(S['money']) if 'money' in S else None
run(600)
c1 = rl(S['clock_min']) if 'clock_min' in S else None
d1 = rl(S['day_no']) if 'day_no' in S else None
m1_live = rl(S['money']) if 'money' in S else None
img600, live600 = shot('release_04_world_600')
alive = live600 and (dist == (rs(S['st_district']) if 'st_district' in S else -999))
if c0 is not None and c1 is not None:
    alive = alive and (c1 != c0 or d0 != d1)
else:
    alive = alive and (m1_live == m0_live)
check('world runs 600 more frames without a crash/freeze', alive,
      'clock %s -> %s day %s -> %s live=%s' % (c0, c1, d0, d1, live600))

# ---- save / load through the real pause menus ----------------------------------------------------------
if 'money' in S and 'st_district' in S and 'st_px' in S:
    m0 = rl(S['money'])
    tap(Keys.KEY_START, 8, 30); run(30)       # pause menu
    tap(Keys.KEY_DOWN, 8, 20)                 # SAVE GAME
    tap(Keys.KEY_A, 8, 24); run(20)           # slot screen
    shot('release_05_save_menu')
    tap(Keys.KEY_A, 8, 30); run(50)           # save into active slot
    tap(Keys.KEY_B, 8, 20); run(20)           # back to pause
    tap(Keys.KEY_B, 8, 20); run(30)           # resume
    wl(S['money'], m0 + 777)                  # change live cash so the reload must restore the saved value
    tap(Keys.KEY_START, 8, 30); run(30)
    tap(Keys.KEY_DOWN, 8, 20); tap(Keys.KEY_DOWN, 8, 20)   # LOAD GAME
    tap(Keys.KEY_A, 8, 24); run(20)           # slot screen
    tap(Keys.KEY_A, 8, 30)                    # load active slot -> world reloads from the slot
    restored = False
    for _ in range(5000):
        if rl(S['money']) == m0 and rs(S['st_district']) == 0:
            restored = True; break
        run(1)
    run(120)
    shot('release_06_after_load')
    check('save then load restores the saved game through the pause menus', restored,
          'cash %d -> %d -> %d district %d' % (m0, m0 + 777, rl(S['money']), rs(S['st_district'])))
else:
    optional('save then load restores the saved game through the pause menus', False, ready=False,
             missing='money/st_district/st_px symbols missing')

# ---- new save fields: ending, show nights, guided-job flag ----------------------------------------------
if all(s in S for s in ('club_shows', 'first_job_done', 'world_ending', 'money')):
    wl(S['club_shows'], 5); wl(S['first_job_done'], 1); wl(S['world_ending'], 2)
    tap(Keys.KEY_START, 8, 30); run(30)
    tap(Keys.KEY_DOWN, 8, 20)
    tap(Keys.KEY_A, 8, 24); run(20)
    tap(Keys.KEY_A, 8, 30); run(50)
    tap(Keys.KEY_B, 8, 20); run(20)
    tap(Keys.KEY_B, 8, 20); run(30)
    wl(S['club_shows'], 0); wl(S['first_job_done'], 0); wl(S['world_ending'], 0)
    tap(Keys.KEY_START, 8, 30); run(30)
    tap(Keys.KEY_DOWN, 8, 20); tap(Keys.KEY_DOWN, 8, 20)
    tap(Keys.KEY_A, 8, 24); run(20)
    tap(Keys.KEY_A, 8, 30)
    restored = False
    for _ in range(5000):
        if rl(S['club_shows']) == 5 and rl(S['first_job_done']) == 1 and rl(S['world_ending']) == 2:
            restored = True; break
        run(1)
    run(60)
    check('save then load keeps ending, show nights, and guided job progress', restored,
          'shows %d job %d ending %d' % (rl(S['club_shows']), rl(S['first_job_done']), rl(S['world_ending'])))
else:
    optional('save then load keeps ending, show nights, and guided job progress', False, ready=False,
             missing='club_shows/first_job_done/world_ending symbols missing')

# ---- final summary --------------------------------------------------------------------------------------
print('release probe: %d PASS, %d FAIL, %d SKIP%s' % (passed, failed, skipped, '' if not STRICT else ' (strict)'), flush=True)
print('RESULT ' + ('PASS' if failed == 0 else 'FAIL'), flush=True)
sys.exit(0 if failed == 0 else 1)
