#!/usr/bin/env python3
# MS-12 probe for the North Memphis ROM: GTA-style controls (B run, L weapon, R fire, X satchel),
# the dice crate at Smokey City, the corner-store shop door, the MPD stop on heat and the ending choice.
# Addresses from arm-none-eabi-nm of the same ELF; one DeSmuME instance per process.
# Usage: north_ms12_probe.py [rom]
import os, sys, struct, math, time
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

ROM = sys.argv[1] if len(sys.argv) > 1 else 'ds/artifacts/memphis_sigil/north_memphis.nds'
SYM = dict(on=0x021a0050, pcur=0x021a0054, wcur=0x021fc9d8, dd=0x021fc9d4, nn=0x021fc9dc,
           st_px=0x02187e90, st_pz=0x02187e8c, st_hp=0x0207a7f0, st_maxhp=0x0207a7ec,
           st_ammo=0x0207a7e0, st_weapon=0x02187f74, st_have_mask=0x0207a7dc,
           st_heat=0x02187f64, st_dice_wins=0x02187ebc, st_style=0x02187ec0,
           money=0x0207a7b8, prompt_door=0x0207a8b8, prompt_exit=0x0207a8b4, talk_npc=0x0207a8bc,
           ms_scene=0x02187ea4, ms_complete=0x02187ea8, ms_gang_kills=0x02187eac, ms_step=0x02187eb0,
           ms_end_choice=0x02187eb8, ms_chapter=0x02187eb4, ms_started=0x02187e98,
           st_tape_mask=0x02187f70, st_relic_mask=0x02187f6c, life_note=0x021ecd28,
           cop_on=0x021eccf4, cop_dir=0x021eccf0, cop_pos=0x021ecce8, cop_t=0x0207a870)
SONGS, SIZEOF_SONG = 0x020740f4, 76

emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
mem = emu.memory.unsigned
def rl(a): return mem.read_long(a)
def rf(a): return struct.unpack('<f', struct.pack('<I', rl(a)))[0]
def cstr(a, n=48):
    return bytes(mem.read_byte(a + i) for i in range(n)).split(b'\0')[0].decode('ascii', 'replace')
def wl(a, v):
    emu.memory.write_long(a, v & 0xffffffff)
def wbyte(a, v): emu.memory.write_byte(a, v & 0xff)
def wf(a, v): wl(a, struct.unpack('<I', struct.pack('<f', v))[0])
def track():
    c = rl(SYM['pcur'])
    return (c - SONGS) // SIZEOF_SONG if SONGS <= c < SONGS + SIZEOF_SONG * 5 else -1
def pos(): return rf(SYM['st_px']), rf(SYM['st_pz'])
def run(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def hold(keys, n):
    for k in keys: emu.input.keypad_add_key(keymask(k))
    run(n)
    for k in keys: emu.input.keypad_rm_key(keymask(k))
def tap(k, hold_n=3, gap=14):
    emu.input.keypad_add_key(keymask(k)); run(hold_n)
    emu.input.keypad_rm_key(keymask(k)); run(gap)

def hold_until(keys, cond, limit=500):
    for k in keys: emu.input.keypad_add_key(keymask(k))
    for _ in range(limit):
        run(1)
        if cond(): break
    for k in keys: emu.input.keypad_rm_key(keymask(k))
    run(4)

def pr(a):
    v = rl(a)
    return v - (1 << 32) if v & 0x80000000 else v
SHOTDIR = 'ds/artifacts/memphis_sigil/screens'
def shot(name):
    emu.screenshot().convert('RGB').save(f'{SHOTDIR}/{name}.png')
    print('  shot', name, flush=True)

def est_yaw():
    """camera heading in degrees, estimated from where a short UP walk moves the player"""
    p0 = pos(); hold([Keys.KEY_UP], 8); p1 = pos()
    dx, dz = p1[0] - p0[0], p1[1] - p0[1]
    if dx * dx + dz * dz < 0.004: return None
    return math.degrees(math.atan2(dx, dz)) % 360

def face(yaw):
    for _ in range(3):
        cy = est_yaw()
        if cy is None: return
        d = (yaw - cy + 180.0) % 360.0 - 180.0
        if abs(d) < 7.0: return
        n = int(abs(d) / 1.95)            # ~2.2 degrees a loop frame, about 1.1 emu cycles a frame
        hold([Keys.KEY_LEFT if d > 0 else Keys.KEY_RIGHT], max(1, n))

def go_to(tx, tz, stop=None, tol=0.6, limit=900):
    n = 0
    while n < limit:
        px, pz = pos()
        if stop is not None and stop(): return True
        dx, dz = tx - px, tz - pz
        if dx * dx + dz * dz < tol * tol: return True
        face(math.degrees(math.atan2(dx, dz)) % 360.0)
        if stop is not None and stop(): return True
        hold([Keys.KEY_UP, Keys.KEY_B], 10)
        n += 10
    return False

ok = True
def check(name, cond, detail=''):
    global ok
    print(('PASS ' if cond else 'FAIL ') + name + (' ' + detail if detail else ''), flush=True)
    if not cond: ok = False

# ---- boot: NOTAREAL mark -> title (track 0) -> START -> film -> A skip -> world, dismiss the prologue
for _ in range(1200):
    if rl(SYM['on']) == 1 and track() == 0: break
    run(1)
run(20); tap(Keys.KEY_START, 3, 20)
for _ in range(200):
    if track() == 1: break
    run(1)
tap(Keys.KEY_A, 3, 20)
for _ in range(1600):
    if rl(SYM['ms_scene']) != 0: break
    run(1)
run(20)
for _ in range(6):
    if rl(SYM['ms_scene']) == 0: break
    tap(Keys.KEY_A, 3, 22)
run(30)
px, pz = pos()
print('world: district', rl(SYM['wcur']), 'pos (%.2f, %.2f)' % (px, pz), 'money', rl(SYM['money']),
      'hp', rl(SYM['st_hp']), '/', rl(SYM['st_maxhp']), 'weapon', rl(SYM['st_weapon']), flush=True)
check('world is SMOKEY CITY with the prologue closed', rl(SYM['wcur']) == 0 and rl(SYM['ms_scene']) == 0)
run(10); shot('north_ms12_start')

# ---- 1. the MPD stop: heat 2 at the start spot, patrol car right beside the player
m0 = rl(SYM['money'])
wl(SYM['st_heat'], 2); wl(SYM['cop_on'], 1); wl(SYM['cop_dir'], 1); wf(SYM['cop_pos'], pz)
run(6)
wl(SYM['cop_on'], 0)
print('cop stop: heat', rl(SYM['st_heat']), 'money', rl(SYM['money']), 'note', repr(cstr(SYM['life_note'])), flush=True)
exp_m = m0 - 25 if m0 >= 25 else m0
check('patrol stops a player with heat 2: fine paid and heat cleared',
      rl(SYM['st_heat']) == 0 and rl(SYM['money']) == exp_m, f'money {m0} -> {rl(SYM["money"])}')

# ---- 2. walk vs run: B is the run button now
px0, pz0 = pos()
hold([Keys.KEY_UP], 24); run(4)
zw = pos()[1]
hold([Keys.KEY_UP, Keys.KEY_B], 24); run(4)
zr = pos()[1]
print('walk dz %.2f  run dz %.2f' % (abs(zw - pz0), abs(zr - zw)), flush=True)
check('B runs faster than walking', abs(zr - zw) > abs(zw - pz0) * 1.4)

# ---- 3. L changes weapon, R fires (hold fires again when the gun is ready)
wl(SYM['st_have_mask'], 3); wl(SYM['st_ammo'] + 4, 10)     # give the player the shotgun and 10 shells
tap(Keys.KEY_L, 3, 12)
wpn = rl(SYM['st_weapon']); a1 = rl(SYM['st_ammo'] + 4); a0 = rl(SYM['st_ammo'])
hold([Keys.KEY_R], 12); run(4)
a1b = rl(SYM['st_ammo'] + 4)
print('weapons: L ->', wpn, 'R ammo shotgun', a1, '->', a1b, 'pistol', a0, '->', rl(SYM['st_ammo']), flush=True)
check('L selects the next owned weapon (shotgun)', wpn == 1)
check('R fires the selected weapon', a1b == a1 - 1 and rl(SYM['st_ammo']) == a0)
tap(Keys.KEY_L, 3, 12)
check('L cycles back to the pistol', rl(SYM['st_weapon']) == 0, f'weapon {rl(SYM["st_weapon"])}')

# ---- 4. the dice crate: walk to the kerb crate by Dee-Dee, A rolls the bones
in_dice = lambda: 8.8 < pos()[0] < 12.9 and -7.3 < pos()[1] < -4.4
go_to(10.4, -5.9, stop=in_dice)
px, pz = pos()
print('at the crate: pos (%.2f, %.2f) prompt_door %d talk %d' % (px, pz, pr(SYM['prompt_door']), pr(SYM['talk_npc'])), flush=True)
check('at the dice crate', 8.8 < px < 12.9 and -7.3 < pz < -4.4)
shot('north_ms12_dice')
deltas, wins0 = [], rl(SYM['st_dice_wins'])
for _ in range(5):
    m = rl(SYM['money']); tap(Keys.KEY_A, 3, 18); deltas.append(rl(SYM['money']) - m)
print('dice deltas', deltas, 'wins', wins0, '->', rl(SYM['st_dice_wins']), 'note', repr(cstr(SYM['life_note'])), flush=True)
check('five rolls of the bones each cost $5 and pay -5/+7/+15', all(d in (-5, 7,15) for d in deltas), str(deltas))
check('dice wins counter tracks wins', rl(SYM['st_dice_wins']) == wins0 + sum(1 for d in deltas if d > 0))

# ---- 5. the CORNER STORE door: walk west, then south along x=-15 to the north door (-15, 11.1)
go_to(-15.0, 10.5, stop=lambda: pr(SYM['prompt_door']) >= 0, tol=0.3, limit=1600)
run(6)
px, pz = pos()
print('at the store door: pos (%.2f, %.2f) prompt_door %d' % (px, pz, pr(SYM['prompt_door'])), flush=True)
check('the CORNER STORE door opens its counter prompt', pr(SYM['prompt_door']) >= 0)
shot('north_ms12_shop')
wl(SYM['st_hp'], 40)
m2 = rl(SYM['money'])
tap(Keys.KEY_A, 3, 18)
hp_after, m_after = rl(SYM['st_hp']), rl(SYM['money'])
print('bought a plate: hp 40 ->', hp_after, 'money', m2, '->', m_after, 'note', repr(cstr(SYM['life_note'])), flush=True)
check('A buys the $8 hot plate: HP to full', hp_after == rl(SYM['st_maxhp']) and m_after == m2 - 8)
tap(Keys.KEY_B, 3, 14)
check('B leaves the shop prompt', pr(SYM['prompt_door']) == -1)

# ---- 6. the ending choice: complete chapter 4 in memory, the card runs, A on the last page burns the tapes
wl(SYM['st_tape_mask'], 0xff); wl(SYM['st_relic_mask'], 0x3f)
wl(SYM['ms_chapter'], 3); wl(SYM['ms_step'], 3); wl(SYM['ms_gang_kills'], 4)
wl(SYM['ms_complete'], 0); wl(SYM['ms_scene'], 0)
run(12)
print('ending: ms_scene', rl(SYM['ms_scene']), 'complete', rl(SYM['ms_complete']), 'step', rl(SYM['ms_step']), flush=True)
check('the last tapes open the ending card (STY_ENDING=4)', rl(SYM['ms_scene']) == 4 and rl(SYM['ms_complete']) == 1)
for _ in range(2): tap(Keys.KEY_A, 8, 16)
shot('north_ms12_ending')
tap(Keys.KEY_A, 8, 16)
print('after 3 A: ms_scene', rl(SYM['ms_scene']), 'choice', rl(SYM['ms_end_choice']), flush=True)
shot('north_ms12_burn')
check('A on the ending page chooses BURN (scene STY_CHOICE=5, choice 1)',
      rl(SYM['ms_scene']) == 5 and rl(SYM['ms_end_choice']) == 1)
for _ in range(2): tap(Keys.KEY_A, 8, 18)
print('after closing: ms_scene', rl(SYM['ms_scene']), 'note', repr(cstr(SYM['life_note'])), flush=True)
check('the burn ending closes to free roam', rl(SYM['ms_scene']) == 0 and 'BURN' in cstr(SYM['life_note']))

print('RESULT:', 'MS-12 OK' if ok else 'MS-12 FAILED', flush=True)
os._exit(0 if ok else 1)
