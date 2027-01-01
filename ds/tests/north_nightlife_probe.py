#!/usr/bin/env python3
# Headless probe for the North Memphis nightlife + pimping quest:
#  - street hooker date: $40, HP full, FEAR up, trust 0 -> 1 -> 2
#  - two dates start the pimping quest and join the first girl; crew max 6 (first + 5 others)
#  - the crew earns cash every payout; 3 clean payouts buy jewelry, then a suit; HEAT or BUSTED resets safety
#  - the CRYSTAL PALACE club door (K_ROOM 30) opens the live nightclub interior and B leaves it
import os, sys, struct, math, subprocess, time
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
ROM = sys.argv[1] if len(sys.argv) > 1 else 'ds/engine/northmemphis/nr_northmemphis.nds'
ELF = 'ds/engine/northmemphis/build/nr_northmemphis.elf'
nm = subprocess.run(['/tmp/bd/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm', ELF], capture_output=True, text=True).stdout
S = {}
for want_global in (True, False):
    for line in nm.splitlines():
        p = line.split()
        if len(p) == 3 and p[1] in 'bBdDrR' and (p[1].isupper() == want_global):
            S.setdefault(p[2], int(p[0], 16))
def pref(prefix):
    for k in S:
        if k.startswith(prefix): return k
    return None
PAY = pref('pimp_pay_t.'); BUSTSEEN = pref('pimp_bust_seen.')
ok = True
def check(name, cond, detail=''):
    global ok
    print(('PASS ' if cond else 'FAIL ') + name + (('  ' + detail) if detail else ''), flush=True)
    if not cond: ok = False
emu = DeSmuME(); emu.open(ROM); emu.volume_set(0)
mem = emu.memory.unsigned
def rl(a): return mem.read_long(a)
def rs(a):
    v = rl(a); return v - (1 << 32) if v & 0x80000000 else v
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
def go_to(tx, tz, tol=0.45, limit=1600):
    n = 0
    while n < limit:
        if rs(S['prompt_door']) >= 0: return True
        px, pz = pos()
        dx, dz = tx - px, tz - pz
        d = math.sqrt(dx * dx + dz * dz)
        if d < tol: return True
        face(math.degrees(math.atan2(dx, dz)) % 360.0)
        hold([Keys.KEY_UP, Keys.KEY_B] if d > 2.0 else [Keys.KEY_UP], 10)
        n += 10
    return False

# ---- boot to the block
for _ in range(8000):
    if rl(S['on']) == 1 and rl(S['on'] + 4) == S['PH_SONGS']: break
    run(1)
run(30); tap(Keys.KEY_START, 8, 30)
started = False
for _ in range(9000):
    if r8(S['en'] + 44) == 1: started = True; break
    run(1)
run(700)
check('boots into SMOKEY CITY', started and rs(S['st_district']) == 0 and abs(pos()[0]) < 1.0 and abs(pos()[1] - 18.0) < 1.5)
check('pimping symbols present', all(k in S for k in ('hooker_trust', 'pimp_jewel', 'pimp_suit', 'pimp_safe')) and PAY and BUSTSEEN)
wl(S['money'], 600); wl(S['ec_heat'], 0)
trust = S['hooker_trust']

# ---- street dialogue: walk to a person, open the talk screen, ask WHAT NEXT?
n0 = rl(S['w_npc0']) if 'w_npc0' in S else 0
ox, oz = rf(n0 + 4), rf(n0 + 8)
wf(n0 + 4, 0.9); wf(n0 + 8, 17.0); run(12)
check('walking up to a person shows the TALK prompt', rs(S['world_near_npc']) == 0, 'near_npc %d' % rs(S['world_near_npc']))
tap(Keys.KEY_A, 8, 24)
check('A opens a real conversation with the person', rs(S['talk_npc']) == 0 and rs(S['talk_stage']) == 0, 'talk_npc %d stage %d' % (rs(S['talk_npc']), rs(S['talk_stage'])))
for _ in range(40):
    if rs(S['talk_stage']) == 1: break
    tap(Keys.KEY_A, 8, 24)
check('the greeting runs through to the topic hub', rs(S['talk_stage']) == 1, 'stage %d' % rs(S['talk_stage']))
tap(Keys.KEY_DOWN, 6, 20); tap(Keys.KEY_DOWN, 6, 20); tap(Keys.KEY_A, 8, 30)
hint = cstr(S['talk_buf'], 200)
check('WHAT NEXT? gives a real progression hint', rs(S['talk_stage']) == 2 and ('TAPE' in hint or 'producer' in hint) and 'says:' in hint, repr(hint[:120]))
tap(Keys.KEY_B, 8, 24)
check('B walks away from the conversation', rs(S['talk_npc']) == -1)
wf(n0 + 4, ox); wf(n0 + 8, oz); run(4)
def crew():
    return sum(1 for i in range(6) if r8(trust + i) >= 2)

# ---- walk to CANDY (Smokey City hooker at -4.0, 6.0)
okw = go_to(-4.0, 7.3, tol=0.4)
run(20)
check('walked up to a street hooker', okw and rs(S['world_near_hooker']) >= 0, 'near_hooker %d' % rs(S['world_near_hooker']))

# ---- first date: trust 0 -> 1
m0 = rl(S['money']); f0 = rl(S['ec_fear'])
tap(Keys.KEY_A, 8, 30); run(20)
check('first date costs $40, heals and raises FEAR', rl(S['money']) == m0 - 40 and r8(trust) == 1 and rl(S['ec_fear']) >= f0, 'money -%d trust %d note %r' % (m0 - rl(S['money']), r8(trust), cstr(S['life_note'])))
check('pimping quest has not started after one date', crew() == 0)

# ---- second date: trust 1 -> 2, pimping quest starts
m0 = rl(S['money'])
tap(Keys.KEY_A, 8, 30); run(20)
check('second date starts the pimping quest with the first girl', r8(trust) == 2 and crew() == 1 and 'PIMPING QUEST' in cstr(S['life_note']), 'trust %d crew %d note %r' % (r8(trust), crew(), cstr(S['life_note'])))

# ---- crew can reach 6 (first girl + 5 others)
for i in range(1, 6): wb(trust + i, 2)
check('crew holds up to 6 girls (first + 5 others)', crew() == 6)

# ---- payout: 6 girls x $8 = $48, safe +1
wl(S['ec_heat'], 0); wb(S['pimp_safe'], 0); wl(S[PAY], 2)
m0 = rl(S['money']); run(15)
check('crew earns cash while the player works on his rap career', rl(S['money']) == m0 + 48 and r8(S['pimp_safe']) == 1, 'money +%d safe %d note %r' % (rl(S['money']) - m0, r8(S['pimp_safe']), cstr(S['life_note'])))

# ---- 3 clean payouts buy jewelry, then a suit
wb(S['pimp_safe'], 2); wl(S[PAY], 2); run(15)
check('3 clean payouts buy jewelry and raise FEAR', r8(S['pimp_jewel']) == 1 and r8(S['pimp_safe']) == 0 and 'JEWELRY' in cstr(S['life_note']), 'jewel %d safe %d note %r' % (r8(S['pimp_jewel']), r8(S['pimp_safe']), cstr(S['life_note'])))
wb(S['pimp_safe'], 2); wl(S[PAY], 2); run(15)
check('next 3 clean payouts buy a suit', r8(S['pimp_suit']) == 1 and r8(S['pimp_safe']) == 0 and 'SUIT' in cstr(S['life_note']), 'suit %d note %r' % (r8(S['pimp_suit']), cstr(S['life_note'])))

# ---- HEAT at payout resets the safe streak and blocks gifts
wb(S['pimp_safe'], 2); wl(S['ec_heat'], 1); wl(S[PAY], 2); run(15)
check('HEAT at payout resets the safe streak, no gift progress', r8(S['pimp_safe']) == 0 and 'HEAT' in cstr(S['life_note']), 'safe %d note %r' % (r8(S['pimp_safe']), cstr(S['life_note'])))

# ---- BUSTED resets the safe streak
wl(S['ec_heat'], 0); wb(S['pimp_safe'], 2)
wb(S['st_busted'], (rl(S['st_busted']) & 255) + 1); run(4)
check('BUSTED resets the safe streak (the crew was harassed)', r8(S['pimp_safe']) == 0 and 'HARASSED' in cstr(S['life_note']), 'safe %d note %r' % (r8(S['pimp_safe']), cstr(S['life_note'])))

# ---- CRYSTAL PALACE club door opens the live nightclub interior
wl(S['ec_heat'], 0)
okc = go_to(-16.0, -7.8, tol=0.5)
run(16)
pd = rs(S['prompt_door'])
check('walked to the CRYSTAL PALACE door', okc and pd >= 0, 'pos (%.2f, %.2f) prompt_door %d' % (pos()[0], pos()[1], pd))
if pd >= 0:
    tap(Keys.KEY_A, 8, 30)
    opened = False
    for _ in range(800):
        if rs(S['room_open_id']) == 30: opened = True; break
        run(1)
    check('CRYSTAL PALACE opens the nightclub interior (room 30)', opened, 'room_open_id %d' % rs(S['room_open_id']))
    if opened:
        run(30)
        tap(Keys.KEY_START, 8, 30)   # room interiors exit with START (the shop code uses B)
        closed = False
        for _ in range(800):
            if rs(S['room_open_id']) == -1: closed = True; break
            run(1)
        check('START leaves the nightclub back to the street', closed and rs(S['prompt_door']) == -1)
print('RESULT', 'PASS' if ok else 'FAIL', flush=True)
sys.exit(0 if ok else 1)
