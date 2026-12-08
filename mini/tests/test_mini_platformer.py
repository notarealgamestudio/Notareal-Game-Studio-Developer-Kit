#!/usr/bin/env python3
"""Mini platformer engine (mini/src/game.c, mode 0) behaviour test on the Game Boy Color build, run headless in PyBoy.
Builds the NRDBG engine (state variables get map symbols), exports examples/lakewood_run.json over it with the kit's own exporter,
then drives the game and reads RAM. Checks: boots to the title, START plays, running moves the hero, the camera eases (<= 4 px/frame)
and leads the hero, coyote time (jump 6 frames after leaving a ledge), jump buffering (A pressed just before landing), the 25-coin
extra life, and that every frame of a long run keeps a legal state. Usage: test_mini_platformer.py   (needs GBDK at $GBDK or /tmp/gbdk)"""
import os, re, subprocess, sys, warnings
warnings.filterwarnings('ignore')
HERE = os.path.dirname(os.path.abspath(__file__)); MINI = os.path.dirname(HERE); DS = os.path.join(os.path.dirname(MINI), 'ds')
env = dict(os.environ, GBDK=os.environ.get('GBDK', '/tmp/gbdk'), NRDBGFLAG='-DNRDBG', NRMODE='0', OUT='dbg_plat_gb.gb')
subprocess.run(['bash', os.path.join(MINI, 'gb/build.sh')], env=env, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
tpl = os.path.join(MINI, 'gb/dbg_plat_gb.gb'); rom = '/tmp/_mini_plat_test.gb'
subprocess.run(['node', os.path.join(DS, 'tools/mini-cli.js'), os.path.join(DS, 'examples/lakewood_run.json'), 'gbc', rom, tpl], check=True, stdout=subprocess.DEVNULL)
SYM = {}
for m in re.finditer(r'([0-9A-F]{8})\s+(_\w+)', open(os.path.join(MINI, 'gb/dbg_plat_gb.map')).read()): SYM[m.group(2)] = int(m.group(1), 16)
from pyboy import PyBoy
p = PyBoy(rom, window='null', sound_emulated=False)
R = []
def ok(name, cond, extra=''): R.append((name, bool(cond), extra)); print(('PASS ' if cond else 'FAIL ') + name + (' ' + str(extra) if extra != '' else ''))
def u8(n, i=0): return p.memory[SYM['_' + n] + i]
def i16(n, i=0):
    v = p.memory[SYM['_' + n] + i * 2] | (p.memory[SYM['_' + n] + i * 2 + 1] << 8); return v - 65536 if v > 32767 else v
def set16(n, v):
    v &= 0xFFFF; p.memory[SYM['_' + n]] = v & 255; p.memory[SYM['_' + n] + 1] = v >> 8
def run(n):
    for _ in range(n): p.tick()
def img(): return p.screen.image.convert('RGB')
run(150); im = img(); ok('title screen has colour', len(set(im.getdata())) > 3)
for _ in range(2):
    p.button_press('start'); run(3); p.button_release('start'); run(40)   # title, then the story screen
run(60)
ok('game started (hero placed, 5 lives)', u8('lives') == 5, 'lives %d' % u8('lives'))
x0 = i16('px'); p.button_press('right'); prev = i16('camx'); maxd = 0; run(10)
for _ in range(200):
    run(1); c = i16('camx'); maxd = max(maxd, abs(c - prev)); prev = c
p.button_release('right'); run(30)
ok('running right moves the hero', i16('px') - x0 > 100, 'px %d -> %d' % (x0, i16('px')))
ok('camera eases (<= 4 px per frame)', maxd <= 4, 'max step %d' % maxd)
ok('camera follows the hero', abs((i16('camx') + 80) - i16('px')) < 40, 'camx %d px %d' % (i16('camx'), i16('px')))

# ---- the streamed level columns must match the level data exactly (guards the vblank column queue in hal_gb.c: every other row used to vanish)
rom_bytes = open(rom, 'rb').read(); NRD = 0x4000
def d16(o): return rom_bytes[NRD + o] | (rom_bytes[NRD + o + 1] << 8)
lvl_tbl = d16(32); meta_off = d16(30)
def expected(level, hw, r):
    o = d16(lvl_tbl + level * 2); w, h, nobj = rom_bytes[NRD + o], rom_bytes[NRD + o + 1], rom_bytes[NRD + o + 4]; mapo = o + 5 + nobj * 3
    gc = hw >> 1
    if gc >= w or (r >> 1) >= h: return 0
    m = rom_bytes[NRD + mapo + (r >> 1) * w + gc]
    return rom_bytes[NRD + meta_off + m * 4 + ((r & 1) << 1) + (hw & 1)]
bad_cols = set()
def check_ring():
    bad_cols.clear()
    lo, hi = i16('winlo'), i16('winhi'); lv = u8('lvnum'); wrong = 0; checked = 0
    tm = p.tilemap_background
    for hw in range(max(0, lo), hi - 4):
        for r in range(0, 2 * rom_bytes[NRD + d16(lvl_tbl + lv * 2) + 1]):
            t = tm[hw & 31, r]; t = t - 256 if t >= 256 else t; checked += 1
            if t != expected(lv, hw, r): wrong += 1; bad_cols.add(hw)
    return wrong, checked
# stand still on the ground so the poked tests start from a known state
run(60); ok('hero stands on the ground', u8('onground') == 1)
wrong, n = check_ring(); ok('streamed columns match the level data (no rows lost)', wrong == 0 and n > 400, '%d of %d tiles wrong' % (wrong, n))
# coyote time: lift the hero off the ground (no floor within reach) and give 6 frames of coyote time, then press A
def air(coy, lift=40):
    set16('py', i16('py') - lift); set16('vy', 0); p.memory[SYM['_coy']] = coy; p.memory[SYM['_onground']] = 0; p.memory[SYM['_jbuf']] = 0
air(6); p.button_press('a'); run(2); vy_j = i16('vy'); jumped = vy_j < 0; p.button_release('a'); run(60)
ok('coyote time: a late press still jumps', jumped, 'vy %d' % vy_j)
run(40); air(0); p.button_press('a'); run(2); fell = i16('vy') >= 0; p.button_release('a'); run(60)
ok('no coyote time left: no mid-air jump', fell)
# jump buffer: press A 2 px above the ground (about 4 frames of falling, inside the 6-frame buffer), the jump must happen when the hero lands
for _ in range(400):
    run(1)
    if u8('onground') and i16('vy') == 0: break
run(5); y_ground = i16('py'); set16('py', y_ground - 2); set16('vy', 0); p.memory[SYM['_onground']] = 0; p.memory[SYM['_coy']] = 0
p.button_press('a'); run(2); p.button_release('a'); top = y_ground
for _ in range(24): run(1); top = min(top, i16('py'))
ok('jump buffer: a press just before landing jumps on landing', top < y_ground - 8, 'apex %d px above ground' % (y_ground - top))
run(80)
# 25 coins = one extra life: plant a coin on the hero with 24 collected
p.memory[SYM['_coins']] = 24; lives0 = u8('lives'); p.memory[SYM['_otype']] = 4; set16('ox', i16('px') - 2); set16('oy', i16('py') + 8); p.memory[SYM['_oalive']] = 1; run(2)
ok('25th coin gives an extra life', u8('coins') == 25 and u8('lives') == lives0 + 1, 'coins %d lives %d -> %d' % (u8('coins'), lives0, u8('lives')))
# long run: hold right with periodic jumps; every frame must keep the hero and camera inside the level
bad = 0; lv0 = u8('lvnum'); p.button_press('right'); p.button_press('b')
for f in range(1800):
    if f % 45 == 0: p.button_press('a')
    if f % 45 == 12: p.button_release('a')
    run(1)
    if not (-64 < i16('px') < 255 * 16 + 64) or i16('camx') < 0 or u8('dead') > 2: bad += 1
ok('1800-frame run keeps a legal state', bad == 0, 'bad frames %d, level %d, lives %d' % (bad, u8('lvnum'), u8('lives')))
wrong, n = check_ring(); ok('streamed columns still match after a long run', wrong == 0, '%d of %d tiles wrong, columns %s, window %d..%d, level %d' % (wrong, n, sorted(bad_cols)[:8], i16('winlo'), i16('winhi'), u8('lvnum')))
ok('title screen after game over or still playing', len(set(img().getdata())) > 3)
p.stop(); n = sum(1 for r in R if r[1]); print('mini platformer tests %d pass %d fail' % (n, len(R) - n)); sys.exit(0 if n == len(R) else 1)
