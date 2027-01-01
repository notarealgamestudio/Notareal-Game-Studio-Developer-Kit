#!/usr/bin/env python3
# MS-20 / MS-21 / MS-22 probe for the North Memphis ROM: the sigil recipe built from the lore.
# What it checks in a headless DeSmuME run:
#   1. boot: the title goes straight into the block; the story/satchel/shop-text symbols are gone
#   2. kill a producer, hold R on his body: the sample is recorded, the master is captured, the beat opens
#   3. walk to the TAPE LAB door, enter the studio: the PRESS desk is the first tab
#   4. touch the desk: SPEED+, PRESS DUB (sampled), PLAIN DUB, SEQ tab, beat ">" for the captured master
#   5. sell on the corner: the cursed dub pays 15 x (1 + value), plain pays 15; HEAT rises
#   6. FEAR 3 doubles the price (90 for a value 2 dub); the CORNER STORE interior opens and sells too
#   7. GTA rules (MS-27): waypoint states (leader -> studio -> buyer -> next live leader), stealing the
#      parked car, witness HEAT, the MPD car steering at the player, BUSTED in the car and on foot ($25 a
#      star, pulled out of the car), and evading (out of sight it searches the last seen spot; 6 s = one
#      star off and the squad leaves)
#   8. MS-28 (crew weapons, states and death samples): the crew leader chases and fires his master's SMG,
#      the guard flees when his producer falls, shooting the guard plays death sound 1 (SCREAM) and holding
#      R on his body records that death sound as a sample (kind 9), and the recorded sample is selectable
#      as song row 0 on the studio PAD (P.snd[0] = 0x89, the sample voice renders kind 9)
#   9. MS-29 (Phonk Producer Toolkit pass): the SNG PHONK 132 button loads the 132 BPM F minor Phonk House 132 template
#      with vinyl bed, C phrygian cowbell lock and LONG 808 decay; PLAY runs the 8-bar chain A A B C C D C E and the ARM7
#      mailbox shows the looping vinyl channel 15, riser channel 6 (3 bars), cowbell lead channel 9, 808 channel 7 and the
#      drums; STOP kills channel 15; MEL HOOK and 808 groove buttons write hooks/grooves into the pattern; MIX VINYL toggles
#      the bed and the MASTER slider posts MB_MASTER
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
# Prefer global symbols (uppercase B/D/R) over file-local ones (lowercase b/d/r):
# arcade.c has a static array named `en`, while the street crew array is the global `en`.
for want_global in (True, False):
    for line in nm.splitlines():
        p = line.split()
        if len(p) == 3 and p[1] in 'bBdDrR' and (p[1].isupper() == want_global):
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
def wb(a, v): emu.memory.write_byte(a, v & 255)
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
def go_to(tx, tz, tol=0.5, limit=1600, stop_door=True):
    """walk toward (tx,tz); stop on arrival or (for a door target) as soon as a door prompt opens"""
    n = 0
    while n < limit:
        if stop_door and rs(S['prompt_door']) >= 0: return True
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
check('GTA waypoint points at the nearest producer leader at boot', rl(S['obj_kind']) == 1 and abs(rf(S['obj_x']) - 14.0) < 0.8 and abs(rf(S['obj_z']) - 8.0) < 0.8,
      'kind %d at (%.1f, %.1f)' % (rl(S['obj_kind']), rf(S['obj_x']), rf(S['obj_z'])))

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
check('waypoint switches to the TAPE LAB door when a sample is on the deck', rl(S['obj_kind']) == 2 and abs(rf(S['obj_x']) + 32.0) < 0.8 and abs(rf(S['obj_z']) - 11.1) < 0.9,
      'kind %d at (%.1f, %.1f)' % (rl(S['obj_kind']), rf(S['obj_x']), rf(S['obj_z'])))
shot('ms21_master')

# ---- 3. walk to the TAPE LAB door and enter the studio
ok1 = go_to(-3.0, 12.6, tol=0.7, stop_door=False) and go_to(-3.0, 8.0, tol=0.8, stop_door=False)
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
    emu.input.touch_set_pos(x, yb + TOFF)
    for _ in range(300):
        run(1)
        if rl(S['gdown']) == 1: break
    run(hold_n)
    emu.input.touch_release()
    studio_sync(3)

studio_tap(108, 94)                       # SPEED +
check('SPD+ knob turns the press speed up', rl(S['press_spd']) == 115, 'press_spd %d' % rl(S['press_spd']))
studio_tap(160, 154)                      # PRESS DUB (sampled)
print('press: cursed', rl(S['ec_cursed']), 'plain', rl(S['ec_plain']), 'sample', rl(S['ec_sample_val']), 'note', repr(cstr(S['life_note'])), flush=True)
check('PRESS DUB turns the recorded sample into a cursed dub', rl(S['ec_cursed']) == 1 and rl(S['ec_sample_val']) == 0)
studio_tap(225, 154)                      # PLAIN DUB
check('PLAIN DUB presses a plain dub', rl(S['ec_plain']) == 1)
run(20)
studio_tap(236, 124, hold_n=8)             # beat ">"
if rl(S['press_beat']) == 0: studio_tap(238, 128, hold_n=8)
run(8)
check('the captured master unlocks its beat on the press desk', rl(S['press_beat']) == 1, 'beat %d' % rl(S['press_beat']))
shot('ms21_press_master')
studio_tap(64, 12)                        # MAKE page (SEQ first)
run(10)
check('SEQ tab opens the beat sequencer', rs(S['view']) == 1, 'view %d' % rs(S['view']))
shot('ms21_seq')
studio_tap(22, 12)                        # back to the PRESS page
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
check('waypoint moves to the nearest corner buyer once dubs are in the bag', rl(S['obj_kind']) == 3 and abs(rf(S['obj_x']) + 5.5) < 1.2 and abs(rf(S['obj_z']) - 5.5) < 1.2,
      'kind %d at (%.1f, %.1f)' % (rl(S['obj_kind']), rf(S['obj_x']), rf(S['obj_z'])))
ok3 = go_to(-28.5, 8.0, stop_door=False)   # the Tape Lab mat can still be in range after leaving it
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
wl(S['ec_heat'], 0); wl(S['cop_t'], 4000); run(4)       # keep the recipe checks free of the MPD; section 7 tests the chase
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
wl(S['ec_heat'], 0); wl(S['cop_t'], 4000); run(4)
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

# ---- 7. GTA rules (MS-27): waypoint trail, car theft, witness HEAT, the MPD chase, BUSTED and evade
wl(S['ec_heat'], 0); wl(S['cop_t'], 4000); run(6)
check('after selling, the waypoint skips the finished producer and points at the next live leader', rl(S['obj_kind']) == 1 and abs(rf(S['obj_x']) - 14.0) < 0.8 and abs(rf(S['obj_z']) - 8.0) < 0.8,
      'kind %d at (%.1f, %.1f)  masters %d' % (rl(S['obj_kind']), rf(S['obj_x']), rf(S['obj_z']), rl(S['ec_masters'])))
tc = S['tcar']
check('Smokey City has a parked car on the block', r8(tc + 20 + 18) == 1 and r8(tc + 20 + 16) == 1, 'parked %d on %d' % (r8(tc + 20 + 18), r8(tc + 20 + 16)))
tcol = r8(tc + 20 + 17)
ok5 = (go_to(-3.0, 6.8, tol=0.7, stop_door=False) and go_to(4.6, 6.8, tol=0.7, stop_door=False)
       and go_to(4.6, 15.5, tol=0.5, stop_door=False))   # walk round the parked car and up to its driver's door
run(20)
ntc = rs(S['near_tcar'])
print('parked car: reached', ok5, 'pos (%.2f, %.2f)' % pos(), 'near_tcar', ntc, 'near_car', rl(S['near_car']), flush=True)
check('walked up to the parked car', ok5 and ntc >= 0 and rl(S['near_car']) == 0)
wl(S['ec_heat'], 0); run(4)
tap(Keys.KEY_A, 8, 30)
print('carjack: in_car', rl(S['in_car']), 'car_col', rl(S['car_col']), 'tcol', tcol, 'heat', rl(S['ec_heat']),
      'old car at (%.1f, %.1f) parked %d' % (rf(tc + 20), rf(tc + 20 + 4), r8(tc + 20 + 18)), flush=True)
check('A at the parked car steals it (car theft adds one HEAT star)', rl(S['in_car']) == 1 and rl(S['car_col']) == tcol and rl(S['ec_heat']) == 1)
check('the car you left stays parked where it was', r8(tc + 20 + 18) == 1 and r8(tc + 20 + 16) == 1 and rf(tc + 20 + 12) == 0.0 and abs(rf(tc + 20)) < 0.6 and abs(rf(tc + 20 + 4) - 10.0) < 0.6)
shot('ms27_steal')
x0 = rf(S['car']); z0 = rf(S['car'] + 4)
emu.input.keypad_add_key(keymask(Keys.KEY_UP))
for _ in range(140):
    run(1)
    if rf(S['car'] + 12) > 0.30: break
run(16)
emu.input.keypad_rm_key(keymask(Keys.KEY_UP))
dx = rf(S['car']) - x0; dz = rf(S['car'] + 4) - z0
sp = rf(S['car'] + 12)
check('the stolen car drives off', sp > 0.25 and dx * dx + dz * dz > 1.0, 'speed %.2f moved %.2f' % (sp, math.hypot(dx, dz)))

# witness HEAT: drop a pedestrian right in front of the rolling car
w0 = rl(S['w_npc0'])
ca = math.radians(rf(S['car'] + 8))
wf(w0 + 4, rf(S['car']) + math.sin(ca) * 1.15)
wf(w0 + 8, rf(S['car'] + 4) + math.cos(ca) * 1.15)
wl(w0 + 40, 0)                                             # down = 0, hurt = 0
for _ in range(60):
    run(1)
    if rl(S['ec_heat']) >= 2: break
print('witness: heat', rl(S['ec_heat']), 'npc down', r8(w0 + 40), 'note', repr(cstr(S['life_note'])), flush=True)
check('running a pedestrian down adds witness HEAT', rl(S['ec_heat']) == 2 and r8(w0 + 40) > 0)
wl(S['ec_heat'], 0); wl(S['cop_t'], 4000); run(4)

# BUSTED while in the car: the squad car pulls up to the stopped car
wf(S['car'] + 12, 0.0); run(2)
b0 = rl(S['st_busted']); m1 = rl(S['money'])
bx, bz = rf(S['car']), rf(S['car'] + 4)
wl(S['ec_heat'], 2); wl(S['cop_on'], 0); wl(S['cop_t'], 6); wl(S['cop_bust_cd'], 0)
for _ in range(900):
    if rl(S['cop_on']) == 1: break
    run(1)
check('at 2 HEAT stars the MPD sends a squad car', rl(S['cop_on']) == 1)
wf(S['cop_x'], bx + 6.0); wf(S['cop_z'], bz); wf(S['cop_a'], 270.0)
for _ in range(300):
    if rl(S['st_busted']) > b0: break
    run(1)
run(12)   # street_cop_stop waits 3 VBlanks in game_save before the pull-out and the cooldown run
print('busted in car: busted %d heat %d money -%d in_car %d near_car %d' % (rl(S['st_busted']) - b0, rl(S['ec_heat']), m1 - rl(S['money']), rl(S['in_car']), rl(S['near_car'])), flush=True)
check('BUSTED in the car: pulled out, $25 a star fine, HEAT cleared', rl(S['st_busted']) > b0 and rl(S['in_car']) == 0 and rl(S['near_car']) == 1 and rl(S['ec_heat']) == 0 and m1 - rl(S['money']) == 50)
shot('ms27_mpd')

# on foot: the squad car steers at the player at 2 stars, then busts at close range
px, pz = pos()
b1 = rl(S['st_busted']); m2 = rl(S['money'])
wl(S['ec_heat'], 2); wl(S['cop_on'], 0); wl(S['cop_t'], 6); wl(S['cop_bust_cd'], 0)
for _ in range(900):
    if rl(S['cop_on']) == 1: break
    run(1)
wf(S['cop_x'], px + 9.0); wf(S['cop_z'], pz); wf(S['cop_a'], 270.0)
d1 = 9.0
for _ in range(240):
    run(1)
    d1 = math.hypot(px - rf(S['cop_x']), pz - rf(S['cop_z']))
    if d1 < 5.2 or rl(S['st_busted']) > b1: break
print('mpd chase: dist 9.00 -> %.2f  heat %d busted %d' % (d1, rl(S['ec_heat']), rl(S['st_busted']) - b1), flush=True)
check('the MPD car steers at the player at 2 stars', d1 < 6.0 and rl(S['st_busted']) == b1 and rl(S['ec_heat']) == 2, 'dist %.2f' % d1)
for _ in range(300):
    if rl(S['st_busted']) > b1: break
    run(1)
run(12)
print('busted on foot: busted %d heat %d money -%d' % (rl(S['st_busted']) - b1, rl(S['ec_heat']), m2 - rl(S['money'])), flush=True)
check('the patrol car catches you on foot: BUSTED, $25 a star fine, HEAT cleared', rl(S['st_busted']) > b1 and rl(S['ec_heat']) == 0 and m2 - rl(S['money']) == 50)

# evade: out of sight the squad searches its last seen spot, does not close in; 6 s = one star off and it leaves
px, pz = pos()
wl(S['ec_heat'], 2); wl(S['cop_on'], 0); wl(S['cop_t'], 6); wl(S['cop_bust_cd'], 0)
for _ in range(900):
    if rl(S['cop_on']) == 1: break
    run(1)
wf(S['cop_x'], -37.0); wf(S['cop_z'], -37.0); wf(S['cop_a'], 0.0)
wf(S['cop_lsx'], -37.5); wf(S['cop_lsz'], -37.5)
wl(S['cop_lost_t'], 330)
d0 = math.hypot(px + 37.0, pz + 37.0)
for _ in range(220):
    run(1)
    if rl(S['ec_heat']) < 2: break
d1 = math.hypot(px - rf(S['cop_x']), pz - rf(S['cop_z']))
print('evade: lost_t %d heat %d cop_on %d dist %.1f -> %.1f note %r' % (rl(S['cop_lost_t']), rl(S['ec_heat']), rl(S['cop_on']), d0, d1, cstr(S['life_note'])), flush=True)
check('out of sight: the squad searches its last seen spot and does not close in', abs(d1 - d0) < 1.2 and rl(S['ec_heat']) <= 1)
check('6 s out of sight costs one star and the squad leaves', rl(S['ec_heat']) == 1 and rl(S['cop_on']) == 0 and 'LOST' in cstr(S['life_note']))

# A gets back into the stolen car and steps out again
wl(S['ec_heat'], 0); wl(S['cop_t'], 4000); run(4)
tap(Keys.KEY_A, 8, 24)
check('A gets back into your car', rl(S['in_car']) == 1)
tap(Keys.KEY_A, 8, 24)
check('A steps back out of your car', rl(S['in_car']) == 0)

# ---- 8. MS-28: crew weapons and states, death sounds recorded and used as a studio sample
check('MS-28 symbols present', all(k in S for k in ('gang_state', 'gang_wep', 'gang_die', 'gang_shot', 'gang_alert', 'st_crew_shots',
      'last_death_id', 'ec_recorded', 'samp_one_kind')))
sx0 = rl(S['st_crew_shots']); wl(S['st_hp'], 100)
g2 = es + 2 * 48; g3 = es + 3 * 48
px, pz = pos(); yr = math.radians(rf(S['st_pyaw']))
wb(S['gang_state'] + 2, 0); wb(S['gang_alert'] + 2, 0); wb(S['gang_shot'] + 2, 0)
wf(g2 + 0, px + math.sin(yr) * 6.0); wf(g2 + 4, pz + math.cos(yr) * 6.0)
wl(g2 + 28, 100); wl(g2 + 36, 0)
flash = 0
for _ in range(40):
    run(1)
    if r8(S['gang_shot'] + 2) > 0: flash = 1
print('crew: state', r8(S['gang_state'] + 2), 'wep', r8(S['gang_wep'] + 2), 'flash', flash, 'crew shots', sx0, '->', rl(S['st_crew_shots']),
      'player hp', rl(S['st_hp']), flush=True)
check('MS-28: crew leader chases and fires his master\'s SMG at 6 m', r8(S['gang_state'] + 2) == 2 and rl(S['st_crew_shots']) > sx0 and flash == 1 and r8(S['gang_wep'] + 2) == 2)
# the guard stands in front, then his producer falls: he flees (ST_FLEE) straight away from the player
wb(S['gang_state'] + 3, 0); wb(S['gang_alert'] + 3, 0); wb(S['gang_shot'] + 3, 0)
wf(g3 + 0, px + math.sin(yr) * 5.0); wf(g3 + 4, pz + math.cos(yr) * 5.0)
wl(g3 + 28, 100); wl(g3 + 36, 200000); wb(g3 + 44, 1)
run(4)
df0 = math.hypot(rf(g3 + 0) - px, rf(g3 + 4) - pz)
wb(g2 + 44, 0); wl(g2 + 28, 0)            # producer 1 falls
for _ in range(30): run(1)
df1 = math.hypot(rf(g3 + 0) - px, rf(g3 + 4) - pz)
print('guard: state', r8(S['gang_state'] + 3), 'dist %.2f -> %.2f' % (df0, df1), flush=True)
check('MS-28: the guard flees when his producer falls', r8(S['gang_state'] + 3) == 3 and df1 > df0 + 0.3)
# shoot the guard at point blank: death sound 1 (SCREAM, master 1's crew); keep holding R to record his body
wf(g3 + 0, px + math.sin(yr) * 1.0); wf(g3 + 4, pz + math.cos(yr) * 1.0)
wl(g3 + 28, 1); wl(g3 + 36, 200000); wb(g3 + 44, 1); wb(S['gang_state'] + 3, 2)
emu.input.keypad_add_key(keymask(Keys.KEY_R))
for _ in range(700):
    if rl(S['ec_sample_val']) > 0: break
    run(1)
emu.input.keypad_rm_key(keymask(Keys.KEY_R))
run(30)
note = cstr(S['life_note']); rec = rl(S['ec_recorded'])
print('death sample: last_death_id', rl(S['last_death_id']), 'kind', rl(S['ec_sample_kind']), 'val', rl(S['ec_sample_val']), 'recorded 0x%x' % rec,
      'note', repr(note), flush=True)
check('MS-28: shooting the guard plays death sound 1 (SCREAM)', rl(S['last_death_id']) == 1)
check('MS-28: holding R on a guard body records his death sound (kind 9) and unlocks it in the studio', rl(S['ec_sample_kind']) == 9 and
      rl(S['ec_sample_val']) >= 1 and (rec >> 9) & 1 == 1 and (rec >> 1) & 1 == 1 and 'SCREAM' in note)
# back to the TAPE LAB: the recorded death sample is offered as song row 0 on the PAD
wl(S['ec_heat'], 0); wl(S['cop_t'], 4000); run(4)
go_to(-3.0, 13.2, tol=0.8, stop_door=False); go_to(-3.0, 8.0, tol=0.8, stop_door=False); go_to(-31.5, 8.0, tol=0.8); go_to(-31.8, 10.4)
run(16)
ent = rs(S['prompt_door']) >= 0
if ent:
    tap(Keys.KEY_A, 8, 30); run(40)
check('MS-28: walked back to the TAPE LAB door and entered the studio', ent and rs(S['view']) == 0)
studio_tap(64, 12); studio_tap(94, 38); run(10)   # MAKE page, PAD sub-page
wb(S['P'] + 40, 0)                      # row 0 starts on the kick
studio_tap(80, 154)                     # SND- : step back through the sound list, wraps to the last recorded sample
s1 = r8(S['P'] + 40); k1 = rl(S['samp_one_kind'])
studio_tap(112, 154)                    # SND+ : forward again, back to the kick
s2 = r8(S['P'] + 40)
print('studio sample row: view', rs(S['view']), 'SND- -> 0x%02x (sample voice kind %d), SND+ -> 0x%02x' % (s1, k1, s2), flush=True)
check('MS-28: the recorded SCREAM death sample is a selectable song row on the PAD (0x89) and plays the sample voice', s1 == 0x89 and k1 == 9 and s2 == 0)

# ---- 9. MS-29: Phonk Producer Toolkit pass: PHONK 132 template, hooks, 808 grooves, vinyl bed, master level
check('MS-29 symbols present', all(k in S for k in ('vinyl_on', 'hook_sel', 'mel_cb', 'bass_decay', 'chainpos', 'flash', 'P')))
P = S['P']
def pu8(o): return r8(P + o)
def pu16(o): return rl(P + o) & 0xffff
studio_tap(106, 12); run(10)             # SONG page
studio_tap(217, 126); run(8)             # PHONK 132 template button (182..252, 114..138)
ch8 = [pu8(22 + i) for i in range(8)]; snd8 = [pu8(40 + i) for i in range(8)]
nmP = cstr(P, 16)
print('MS-29 template: %r bpm %d chainlen %d song %d root %d tape %d chain %s snd %s vinyl %d cb %d decay %d' %
      (nmP, pu16(16), pu8(21), pu8(38), pu8(39), pu8(64), ch8, snd8, rl(S['vinyl_on']), rl(S['mel_cb']), rl(S['bass_decay'])), flush=True)
check('MS-29: PHONK 132 loads the Phonk House template (132 BPM, F minor, WARM tape, 8-bar chain)',
      nmP == 'PHONK HOUSE 132' and pu16(16) == 132 and pu8(21) == 8 and pu8(38) == 1 and pu8(39) == 29 and pu8(64) == 1 and
      ch8 == [0, 0, 1, 2, 2, 3, 2, 4] and snd8 == [0, 3, 2, 4, 5, 6, 12, 10], 'map %s' % nmP)
check('MS-29: template sets the pack live switches (vinyl on, C phrygian lock, LONG 808 decay, cowbell hook in C)',
      rl(S['vinyl_on']) == 1 and rl(S['mel_cb']) == 2 and rl(S['bass_decay']) == 2 and rs(S['view']) == 5 and
      pu8(1509 + 2 * 32 + 0) == 17 and pu8(1509 + 2 * 32 + 16) == 255 and pu8(1509 + 3 * 32 + 6) == 24)
shot('ms29_sng')
MB = 0x02FFF800
seen_w = rl(MB + 20); evs = []
def drain_ring():
    global seen_w
    w = rl(MB + 20); n = (w - seen_w) & 0xffffffff
    if n > 32: seen_w = (w - 32) & 0xffffffff; n = 32
    for k in range(n):
        a = MB + 28 + ((seen_w + k) % 32) * 16
        evs.append((rl(a), rl(a + 4), rl(a + 8), rl(a + 12)))
    seen_w = w
studio_tap(22, 180)                      # PLAY (bottom transport bar 2..44, 168..192)
# the studio loop runs the sequencer once per studio frame; under the 3D room draw a frame takes about two DS
# frames, so the 8-bar chain needs ~1600 emulated frames (stop early at the wrap to chain position 0)
chains = []
for _ in range(2600):
    run(1); drain_ring()
    cp = rl(S['chainpos'])
    if not chains or chains[-1] != cp:
        chains.append(cp)
        if len(chains) >= 9 and chains[-1] == 0: break
smp = {}; kills = {}; loops15 = 0
for w0, w1, w2, w3 in evs:
    op = w0 & 0xff; ch = (w0 >> 8) & 15
    if op == 1:
        smp[ch] = smp.get(ch, 0) + 1
        if ch == 15 and ((w3 >> 18) & 1) == 1 and w2 == 1024: loops15 += 1
    elif op == 4: kills[ch] = kills.get(ch, 0) + 1
print('MS-29 playback: chain positions', chains, 'sample starts', {k: smp[k] for k in sorted(smp)}, 'vinyl loops', loops15, 'kills', {k: kills[k] for k in sorted(kills)}, flush=True)
check('MS-29: PLAY runs the 8-bar chain in order (A A B C C D C E = Intro..Outro)', rl(S['playing']) == 1 and chains[:8] == [0, 1, 2, 3, 4, 5, 6, 7])
check('MS-29: vinyl texture loops on channel 15 and the riser fires on channel 6 (B, D, E = 3 bars)',
      loops15 >= 1 and kills.get(15, 0) == 0 and smp.get(6, 0) == 3)
check('MS-29: cowbell lead (ch 9), 808 bass (ch 7), kick (ch 0), clap (ch 1) and open hat (ch 4) all play',
      smp.get(9, 0) >= 24 and smp.get(7, 0) >= 16 and smp.get(0, 0) >= 32 and smp.get(1, 0) >= 16 and smp.get(4, 0) >= 8)
stop_i = len(evs)
studio_tap(22, 180); run(6)              # STOP
for _ in range(6): run(1); drain_ring()
stop_kill15 = any((w0 & 0xff) == 4 and ((w0 >> 8) & 15) == 15 for w0, w1, w2, w3 in evs[stop_i:])
check('MS-29: STOP stops transport and kills the vinyl channel 15', rl(S['playing']) == 0 and stop_kill15)
# MEL: the HOOK button writes toolkit hook 1 (F F G Ab) into pattern A (the template toast is long gone after 940 frames)
studio_tap(64, 12); studio_tap(218, 38); run(8)   # MAKE page, MEL sub-page
studio_tap(239, 154); run(4)             # HOOK button (224..254, 142..166)
hk = [pu8(1509 + s) for s in range(16)]
print('MS-29 MEL hook: hook_sel', rl(S['hook_sel']), 'mel A', hk[:8], flush=True)
check('MS-29: MEL HOOK writes F F G Ab into pattern A and cycles to the next hook',
      hk == [17, 255, 17, 255, 19, 255, 20, 255, 17, 255, 17, 255, 19, 255, 20, 255] and rl(S['hook_sel']) == 1)
# 808: the two groove buttons write F F F C and F G Ab F into pattern A
studio_tap(64, 12); studio_tap(156, 38); run(8)   # MAKE page, 808 sub-page
studio_tap(167, 154); run(4)             # 808 F F F C (140..194, 142..166)
b0 = [pu8(69 + 7 * 32 + s) for s in range(16)]; n0 = [pu8(1349 + s) for s in range(16)]   # pattern A row 7 = 69 + 7*32, notes = 69 + 5*256 = 1349
studio_tap(223, 154); run(4)             # 808 F G Ab F (196..250, 142..166)
n1 = [pu8(1349 + s) for s in range(16)]
print('MS-29 808 grooves: F F F C hits', [s for s in range(16) if b0[s]], 'notes', [n0[s] for s in (0, 4, 8, 12)], 'F G Ab F notes', [n1[s] for s in (0, 4, 8, 12)], flush=True)
check('MS-29: 808 groove buttons write F F F C then F G Ab F on steps 0/4/8/12',
      [s for s in range(16) if b0[s]] == [0, 4, 8, 12] and [n0[s] for s in (0, 4, 8, 12)] == [0, 0, 0, 7] and
      [n1[s] for s in (0, 4, 8, 12)] == [0, 2, 3, 0] and b0[2] == 0)
# MIX: vinyl toggle + master slider
studio_tap(148, 12); run(8)              # MIX page
studio_tap(128, 38); run(8)              # MASTER sub-page
shot('ms29_mix')
check('MS-29: MIX opens with the loaded master level 112 and vinyl on', rs(S['view']) == 6 and pu8(19) == 112 and rl(S['vinyl_on']) == 1)
mi = len(evs)
studio_tap(63, 104); run(4)              # VINYL button (2..124, 92..116)
v_off = rl(S['vinyl_on'])
studio_tap(63, 104); run(4)
v_on = rl(S['vinyl_on'])
check('MS-29: MIX VINYL toggles the texture bed off and on', v_off == 0 and v_on == 1)
studio_tap(59, 126); run(4)              # MASTER slider drag: DS touch reports x+1 -> gx 60 (bar 34..150, 114..138)
m1 = pu8(19)
for _ in range(4): run(1); drain_ring()
mst = [((w0 >> 16) & 0x7f) for w0, w1, w2, w3 in evs[mi:] if (w0 & 0xff) == 7]
print('MS-29 MIX master: touch x=59 (gx 60) ->', m1, 'MB_MASTER vols', mst, flush=True)
check('MS-29: MASTER slider changes P.master and posts MB_MASTER with the new level', 20 <= m1 <= 35 and m1 == (60 - 35) * 127 // 114 and m1 in mst)
studio_tap(135, 126); run(4)             # back to 112 (gx 136: (136-35)*127/114 = 112)
m2 = pu8(19)
print('MS-29 MIX master back:', m2, flush=True)
check('MS-29: MASTER slider returns to 112', m2 == 112)

print('RESULT:', 'MS-29 OK' if ok else 'MS-29 FAILED', flush=True)
sys.stdout.flush()
os._exit(0 if ok else 1)
