#!/usr/bin/env python3
# Boot the North Memphis ROM in headless DeSmuME with no keys and check the front end:
# NOTAREAL mark -> title screen (with the title track, PH_SONGS[0]) -> opening cutscene of the four districts
# (SMOKEY CITY, FRAYSER, RALEIGH, HYDE PARK, tracks 1..4) -> the block (SMOKEY CITY, track 1, story card).
# Usage: north_frontend_probe.py [rom] [shotdir] [skip]
#   skip: fresh boot -> START -> A during the film -> the block (the skippable path)
# One DeSmuME instance per process (two in one Python process segfaults).
import os, sys, time
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

ROM = sys.argv[1] if len(sys.argv) > 1 else 'ds/artifacts/memphis_sigil/north_memphis.nds'
SHOTDIR = sys.argv[2] if len(sys.argv) > 2 else 'ds/artifacts/memphis_sigil/screens'
MODE = sys.argv[3] if len(sys.argv) > 3 else 'full'

# addresses from arm-none-eabi-nm of ds/engine/northmemphis/build/nr_northmemphis.elf (same tree as the ROM)
SYM = dict(on=0x02102220, pcur=0x02102224, pstep=0x02102218, want=0x02073bf0, radio=0x0210221c,
           wcur=0x020e430c, dd=0x020e4308,
           st_district=0x021021a8, st_px=0x02102170, st_pz=0x0210216c, st_pyaw=0x02073bc4,
           prompt_exit=0x02073b54, prompt_door=0x02073b58, talk_npc=0x02073b5c, ms_scene=0x02102184)
SONGS = 0x02072100
SIZEOF_SONG = 76
TRACK_NAMES = ['NORTH MEMPHIS', 'SMOKEY CITY', 'FRAYSER', 'RALEIGH', 'HYDE PARK']

emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
mem = emu.memory.unsigned
def rl(a): return mem.read_long(a)
def rs(a):
    v = rl(a)
    return v - (1 << 32) if v & 0x80000000 else v
def cstr(a, n=16):
    return bytes(mem.read_byte(a + i) for i in range(n)).split(b'\0')[0].decode('ascii', 'replace')
def track():
    c = rl(SYM['pcur'])
    return (c - SONGS) // SIZEOF_SONG if SONGS <= c < SONGS + SIZEOF_SONG * 5 else -1
def state(tag):
    wc = rl(SYM['wcur'])
    dd = rl(SYM['dd'])
    nmp = rl(dd) if 0x02000000 <= dd < 0x02400000 else 0
    name = cstr(nmp + 0, 16) if 0x02000000 <= nmp < 0x02400000 else '?'
    tr = track()
    print(f'{tag}: frame={rl(0x021dc1e0)} world_cur={wc} dd={name!r} track={tr} '
          f'{TRACK_NAMES[tr] if 0 <= tr < 5 else "?"} on={rl(SYM["on"])} want={rl(SYM["want"])} '
          f'st_district={rs(SYM["st_district"])} pos=({rs(SYM["st_px"])/4.0:.1f},{rs(SYM["st_pz"])/4.0:.1f}) '
          f'ms_scene={rl(SYM["ms_scene"])}', flush=True)
    return wc, name, tr

f = 0
t0 = time.time()
def cycle(n=1):
    global f
    for _ in range(n):
        emu.cycle(with_joystick=False)
        f += 1
def shot(name):
    emu.screenshot().convert('RGB').save(f'{SHOTDIR}/{name}.png')
    print(f'  shot {name} at emu frame {f}', flush=True)
def tap(k, hold=3, gap=20):
    emu.input.keypad_add_key(keymask(k)); cycle(hold)
    emu.input.keypad_rm_key(keymask(k)); cycle(gap)

ok = True
GF = 0x021dc1e0          # the game's loop frame counter

def wait_title(limit=900):
    for _ in range(limit):
        if rl(SYM['on']) == 1 and track() == 0: return True
        cycle(1)
    return False

def wait_gf(target, limit=3000):
    for _ in range(limit):
        if rl(GF) >= target: return True
        cycle(1)
    return False

def wait_world(limit=1500):
    for _ in range(limit):
        if rl(SYM['ms_scene']) != 0: return True
        cycle(1)
    return False

if MODE == 'skip':
    if not wait_title(): print('FAIL: title never came up', flush=True); ok = False
    cycle(30); tap(Keys.KEY_START, 3, 20)
    if not wait_gf(rl(GF) + 40): print('FAIL: film never advanced', flush=True); ok = False
    if track() != 1: print('FAIL: skip test did not reach the film', flush=True); ok = False
    tap(Keys.KEY_A, 3, 20)
    if not wait_world(): print('FAIL: skip did not reach the world', flush=True); ok = False
    cycle(60)
    w, nm, tr = state('skip after A in film')
    shot('north_fe_skip_world')
    if w != 0 or tr != 1 or nm != 'SMOKEY CITY': print('FAIL: skip did not land in SMOKEY CITY', flush=True); ok = False
    print('elapsed %.1f s' % (time.time() - t0), flush=True)
    print('RESULT:', 'FRONT END SKIP OK' if ok else 'FRONT END SKIP FAILED', flush=True)
    os._exit(0 if ok else 1)

# 1. boot with no keys: studio mark at frame 60, loading/title card at frame 120, title screen with the title track
cycle(60); shot('north_fe_0060_logo')
cycle(60); shot('north_fe_0120_title')
print('at emu frame 120: world frame counter=%d on=%d track=%d' % (rl(GF), rl(SYM['on']), track()), flush=True)
if not wait_title(): print('FAIL: title never came up', flush=True); ok = False
cycle(20); shot('north_fe_title'); st = state('title screen')
if st[2] != 0: print('FAIL: title track is not 0', flush=True); ok = False
if rl(SYM['on']) != 1: print('FAIL: title music not on', flush=True); ok = False
if st[0] != 0 or st[1] != 'SMOKEY CITY': print('FAIL: title scene is not SMOKEY CITY', flush=True); ok = False

# 2. press START: the opening film starts on SMOKEY CITY (track 1); shots are 250 loop frames each
tap(Keys.KEY_START, 3, 20)
if not wait_gf(rl(GF) + 10): print('FAIL: film never started', flush=True); ok = False
f0 = rl(GF) - 10
s0 = state('film start'); shot('north_fe_film0_start')
if s0[2] != 1: print('FAIL: film shot 0 track is not 1', flush=True); ok = False
for d in (0, 1, 2, 3):
    if not wait_gf(f0 + d * 250 + 120): print(f'FAIL: film shot {d} never reached', flush=True); ok = False
    shot(f'north_fe_film{d}_mid'); sd = state(f'film shot{d} mid')
    if sd[2] != d + 1: print(f'FAIL: film shot {d} track {sd[2]} != {d + 1}', flush=True); ok = False
    if sd[0] != d: print(f'FAIL: film shot {d} world cur {sd[0]} != {d}', flush=True); ok = False
    if sd[1] != TRACK_NAMES[d + 1]: print(f'FAIL: film shot {d} district {sd[1]!r}', flush=True); ok = False
# 3. film ends after 1000 frames: back to SMOKEY CITY (district 0), district track 1, story card open
if not wait_world(): print('FAIL: world never came up after film', flush=True); ok = False
cycle(60)
shot('north_fe_world'); sw = state('world after film')
if sw[0] != 0 or sw[1] != 'SMOKEY CITY': print('FAIL: world not in SMOKEY CITY after film', flush=True); ok = False
if sw[2] != 1: print('FAIL: world track not 1 after film', flush=True); ok = False
if rl(SYM['ms_scene']) == 0: print('FAIL: story card not open after film', flush=True); ok = False

print('elapsed %.1f s' % (time.time() - t0), flush=True)
print('RESULT:', 'FRONT END OK' if ok else 'FRONT END FAILED', flush=True)
os._exit(0 if ok else 1)
