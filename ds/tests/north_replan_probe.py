#!/usr/bin/env python3
# MS-20 / MS-21 / MS-22 probe for the North Memphis ROM: the sigil recipe built from the lore.
# What it checks in a headless DeSmuME run:
#   1. boot: the title goes straight into the block; the story/satchel/shop-text symbols are gone
#   2. kill a producer, hold R on his body: the sample is recorded, the master is captured, the beat opens
#   3. walk to the TAPE LAB door, enter the studio: the PRESS desk is the first tab
#   4. touch the desk: SPEED+, PRESS DUB (sampled), PLAIN DUB, SEQ tab, beat ">" for the captured master
#   5. sell on the corner: the cursed dub pays 15 x (1 + value), plain pays 15; HEAT rises
#   6. FEAR 3 doubles the price (90 for a value 2 dub); the CORNER STORE interior opens and sells too
# Symbols come from the same ELF (arm-none-eabi-nm), so no address table goes stale.
# Usage: /tmp/venv/bin/python ds/tests/north_replan_probe.py [rom]
import os, sys, struct, math, subprocess
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

ROM = sys.argv[1] if len(sys.argv) > 1 else 'ds/artifacts/memphis_sigil/north_memphis.nds'
ELF = 'ds/engine/northmemphis/build/nr_northmemphis.elf'
NM = '/tmp/bd/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm'
SHOTDIR = 'ds/artifacts/memphis_sigil/screens'
if not os.path.exists(ELF):
    ELF = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'engine', 'northmemphis', 'build', 'nr_northmemphis.elf')
nm = subprocess.run([NM, ELF], capture_output=True, text=True).stdout
S = {}
for line in nm.splitlines():
    p = line.split()
    if len(p) == 3 and p[1] in 'bBdDrR':
        S.setdefault(p[2], int(p[0], 16))

ok = True
def check(name, cond, detail=''):
    global ok
    print(('PASS ' if cond else 'FAIL ') + name + (('  ' + detail) if detail else ''), flush=True)
    if not cond: ok = False

# ---- MS-20: the cut features are gone from the binary
for sym in ('street_satchel_open', 'street_satchel_draw', 'street_story_open', 'street_story_draw',
            'street_shop', 'street_dice', 'ms_scene', 'st_satchel', 'st_tape_mask', 'st_relic_mask'):
    check('cut symbol %s is gone' % sym, sym not in S)

emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
mem = emu.memory.unsigned
def rl(a): return mem.read_long(a)
def rs(a):
    v = rl(a)
    return v - (1 << 32) if v & 0x80000000 else v
def r8(a): return mem.read_byte(a)
def rf(a): return struct.unpack('<f', struct.pack('<I', rl(a)))[0]
def wl(a, v): emu.memory.write_long(a, v & 0xffffffff)
def wf(a, v): wl(a, struct.unpack('<I', struct.pack('<f', v))[0])
def cstr(a, n=48): return bytes(mem.read_byte(a + i) for i in range(n)).split(b'\0')[0].decode('ascii', 'replace')
def run(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def hold(keys, n):
    for k in keys: emu.input.keypad_add_key(keymask(k))
    run(n)
    for k in keys: emu.input.keypad_rm_key(keymask(k))
def tap(k, hold_n=8, gap=24):
    emu.input.keypad_add_key(keymask(k)); run(hold_n); emu.input.keypad_rm_key(keymask(k)); run(gap)
def shot(name):
    emu.screenshot().convert('RGB').save(f'{SHOTDIR}/{name}.png')
    print('  shot', name, flush=True)
def pos(): return rf(S['st_px']), rf(S['st_pz'])
def est_yaw():
    p0 = pos(); hold([Keys.KEY_UP], 8); p1 = pos()
    dx, dz = p1[0] - p0[0], p1[1] - p0[1]
    if dx * dx + dz * dz < 0.004: return None
    return math.degrees(math.atan2(dx, dz)) % 360
def face(target):
    for _ in range(4):
        cy = est_yaw()
        if cy is None: return
        d = (target - cy + 180.0) % 360.0 - 180.0
        if abs(d) < 7.0: return
        n = int(abs(d) / 1.95)
        hold([Keys.KEY_LEFT if d > 0 else Keys.KEY_RIGHT], max(1, n))
def go_to(tx, tz, tol=0.5, limit=1600):
    """walk toward (tx,tz); stop on arrival or as soon as a door prompt opens (the doormat)"""
    n = 0
    while n < limit:
        if rs(S['prompt_door']) >= 0: return True
        px, pz = pos()
        dx, dz = tx - px, tz - pz
        d = math.sqrt(dx * dx + dz * dz)
        if d < tol: return True
        face(math.degrees(math.atan2(dx, dz)) % 360.0)
        keys = [Keys.KEY_UP] + ([Keys.KEY_B] if d > 3.5 else [])   # no B on the last metres: B backs out of a door prompt
        hold(keys, 10)
        n += 10
    return False

# ---- 1. boot: NOTAREAL mark -> title (track 0) -> START -> straight into the block
for _ in range(4000):
    if rl(S['on']) == 1 and rl(S['on'] + 4) == S['PH_SONGS']: break
    run(1)
run(30)
tap(Keys.KEY_START, 8, 30)
started = False
for _ in range(6000):
    if r8(S['en'] + 44) == 1: started = True; break
    run(1)
run(700)
px, pz = pos()
print('world: district', rl(S['st_district']), 'pos (%.2f, %.2f)' % (px, pz), 'money', rl(S['money']),
      'hp', rl(S['st_hp']), 'masters', rl(S['ec_masters']), 'fear', rl(S['ec_fear']), flush=True)
check('START goes straight into SMOKEY CITY', started and rl(S['st_district']) == 0 and abs(px) < 1.0 and abs(pz - 18.0) < 1.5)
check('no story card / satchel state on boot', rs(S['talk_npc']) == -1 and rs(S['st_near_body']) == -1 and rl(S['ec_masters']) == 0)
shot('ms21_start')

# hold the other crews off while the probe walks: their cooldowns stay high
es = S['en']
for i in (1, 2, 3):
    wl(es + i * 48 + 36, 200000)
    wl(es + i * 48 + 28, 10)

# ---- 2. kill producer 0 (THE MANIAC) and hold R on the fresh body to record the last verse
yr = math.radians(rf(S['st_pyaw']))
wf(es + 0, px + math.sin(yr) * 1.1); wf(es + 4, pz + math.cos(yr) * 1.1)
wl(es + 28, 20); wl(es + 36, 200000)
run(4)
emu.input.keypad_add_key(keymask(Keys.KEY_R))
for _ in range(700):
    if rl(S['ec_sample_val']) > 0: break
    run(1)
emu.input.keypad_rm_key(keymask(Keys.KEY_R))
run(30)
val = rl(S['ec_sample_val'])
print('record: kills', rl(S['st_kills']), 'sample value', val, 'kind', rl(S['ec_sample_kind']),
      'masters', rl(S['ec_masters']), 'heat', rl(S['ec_heat']), 'note', repr(cstr(S['life_note'])), flush=True)
check('one producer kill recorded a sample', rl(S['st_kills']) >= 1 and val >= 2 and rl(S['ec_sample_kind']) == 1)
check('the master tape is captured from his last verse', (rl(S['ec_masters']) & 1) == 1 and 'MASTER' in cstr(S['life_note']))
shot('ms21_master')

# ---- 3. walk to the TAPE LAB door and enter the studio
ok1 = go_to(0.0, 8.0, tol=0.7)
ok2 = go_to(-31.5, 8.0, tol=0.7) and go_to(-31.8, 10.4)
run(16)
pd = rs(S['prompt_door'])
print('tape lab door: reached', ok1, ok2, 'pos (%.2f, %.2f)' % pos(), 'prompt_door', pd, flush=True)
check('walked to the TAPE LAB door on the block', ok2 and pd >= 0)
tap(Keys.KEY_A, 8, 30)
run(40)
print('studio: view', rs(S['view']), 'prompt_door', rs(S['prompt_door']), flush=True)
check('the TAPE LAB opens the music room on the PRESS desk', rs(S['view']) == 0 and rs(S['prompt_door']) == -1)
shot('ms21_press')

# ---- 4. touch the PRESS desk
def studio_sync(min_inc=2, limit=500):
    """wait until the studio loop has started min_inc more iterations (its 3D room redraw is slow under the
    software rasterizer, so the loop runs at a few frames per scan; `frame` ticks once per scan)"""
    f0 = rl(S['frame'])
    for _ in range(limit):
        run(1)
        if rl(S['frame']) - f0 >= min_inc: return
def find_toff():
    for off in (0, 192):
        emu.input.touch_set_pos(126, 124 + off)
        gx = gy = 0
        for _ in range(240):
            run(1)
            gx, gy = rs(S['gx']), rs(S['gy'])
            if gx or gy: break
        emu.input.touch_release(); studio_sync(3)
        print('  touch offset', off, '-> gx,gy', gx, gy, flush=True)
        if abs(gx - 127) <= 2 and abs(gy - 125) <= 2: return off
    return None
TOFF = find_toff()
check('touch screen reaches the studio UI', TOFF is not None)
if TOFF is None: TOFF = 0
def studio_tap(x, yb, hold_n=4, gap=None):
    """touch a button and hold the pen until the studio's next scan has seen it; then lift and wait for the
    studio to scan the lifted pen twice, so the next tap starts a fresh edge (a tap between two scans is merged)"""
    studio_sync(1)
    f0 = rl(S['frame'])
    emu.input.touch_set_pos(x, yb + TOFF)
    for _ in range(300):
        run(1)
        if rl(S['frame']) != f0: break
    run(hold_n)
    emu.input.touch_release()
    studio_sync(3)

studio_tap(108, 94)                       # SPEED +
check('SPD+ knob turns the press speed up', rl(S['press_spd']) == 115, 'press_spd %d' % rl(S['press_spd']))
studio_tap(34, 159)                       # PRESS DUB (sampled)
print('press: cursed', rl(S['ec_cursed']), 'plain', rl(S['ec_plain']), 'sample', rl(S['ec_sample_val']), 'note', repr(cstr(S['life_note'])), flush=True)
check('PRESS DUB turns the recorded sample into a cursed dub', rl(S['ec_cursed']) == 1 and rl(S['ec_sample_val']) == 0)
studio_tap(98, 159)                       # PLAIN DUB
check('PLAIN DUB presses a plain dub', rl(S['ec_plain']) == 1)
studio_tap(239, 114)                      # beat ">"
run(8)
check('the captured master unlocks its beat on the press desk', rl(S['press_beat']) == 1, 'beat %d' % rl(S['press_beat']))
shot('ms21_press_master')
studio_tap(34, 7)                         # SEQ tab
run(10)
check('SEQ tab opens the beat sequencer', rs(S['view']) == 1, 'view %d' % rs(S['view']))
shot('ms21_seq')
studio_tap(10, 7)                         # back to the PRESS desk
run(10)
check('PRS tab returns to the press desk', rs(S['view']) == 0)

# ---- 5. leave the studio, sell on the corner
tap(Keys.KEY_B, 8, 30)
for _ in range(4000):
    p2 = pos()
    if abs(p2[0] + 32.0) < 1.0 and abs(p2[1] - 8.9) < 1.5: break
    run(1)
run(60)
print('after studio: pos (%.2f, %.2f) prompt_door %d' % (pos()[0], pos()[1], rs(S['prompt_door'])), flush=True)
check('B leaves the studio back onto the block', abs(pos()[0] + 32.0) < 1.0 and abs(pos()[1] - 8.9) < 1.6)
ok3 = go_to(-28.5, 8.0)
run(20)
px, pz = pos()
wf(S['st_buy_x'] + 0, px); wf(S['st_buy_z'] + 0, pz)       # bring corner buyer 0 to the player
run(24)
print('corner: pos (%.2f, %.2f) near_buyer %d' % (pos()[0], pos()[1], rs(S['st_near_buyer'])), flush=True)
check('reached the corner and the buyer shows the sell state', ok3 and rs(S['st_near_buyer']) >= 0)
m0 = rl(S['money'])
tap(Keys.KEY_A, 10, 30)
d1 = rl(S['money']) - m0
print('sale 1: cash +%d, cursed %d, heat %d, sold %d, fear %d, note %r' % (d1, rl(S['ec_cursed']), rl(S['ec_heat']), rl(S['ec_sold']), rl(S['ec_fear']), cstr(S['life_note'])), flush=True)
check('cursed dub (value 2) sells for $45 on the corner', d1 == 45 and rl(S['ec_cursed']) == 0)
check('cursed sale adds a HEAT star and counts toward FEAR', rl(S['ec_heat']) == 2 and rl(S['ec_sold']) == 1)
shot('ms21_sell')
m0 = rl(S['money'])
tap(Keys.KEY_A, 10, 30)
d2 = rl(S['money']) - m0
check('plain dub sells for $15', d2 == 15 and rl(S['ec_plain']) == 0, 'cash +%d' % d2)

# ---- 6. FEAR 3 doubles the price; the CORNER STORE interior opens and sells
wl(S['ec_fear'] + 0, 3); wl(S['ec_cursed'], 1); wl(S['ec_cstack'], 2)
run(20)
m0 = rl(S['money'])
tap(Keys.KEY_A, 10, 30)
d3 = rl(S['money']) - m0
print('fear 3 sale: cash +%d, fear %d, heat %d' % (d3, rl(S['ec_fear']), rl(S['ec_heat'])), flush=True)
check('FEAR 3 doubles the sampled dub to $90', d3 == 90 and rl(S['ec_fear']) == 3)
shot('ms21_fear')
ok4 = go_to(-15.0, 10.4)
run(16)
pd = rs(S['prompt_door'])
print('corner store door: reached', ok4, 'pos (%.2f, %.2f) prompt_door %d' % (pos()[0], pos()[1], pd), flush=True)
check('walked to the CORNER STORE door', ok4 and pd >= 0)
tap(Keys.KEY_A, 8, 30)
for _ in range(800):
    if rs(S['shop_open_kind']) == 0: break
    run(1)
run(20)
check('the CORNER STORE opens a real counter interior', rs(S['shop_open_kind']) == 0)
shot('ms21_shop')
wl(S['ec_cursed'], 1); wl(S['ec_cstack'], 2); wl(S['ec_fear'] + 0, 3)
run(12)
m0 = rl(S['money'])
tap(Keys.KEY_A, 10, 30)
d4 = rl(S['money']) - m0
check('the counter inside the store buys a cursed dub at the FEAR 3 price', d4 == 90, 'cash +%d' % d4)
tap(Keys.KEY_B, 8, 30)
for _ in range(2000):
    if rl(S['shop_open_kind']) == -1: break
    run(1)
run(900)
check('B leaves the store and the shop closes', rs(S['shop_open_kind']) == -1, 'kind %d' % rs(S['shop_open_kind']))
shot('ms21_after_shop')

print('RESULT:', 'MS-21 OK' if ok else 'MS-21 FAILED', flush=True)
sys.stdout.flush()
os._exit(0 if ok else 1)
