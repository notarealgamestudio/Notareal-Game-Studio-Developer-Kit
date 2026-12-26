"""Top-screen visual tour for Convenience Store DS (headless DeSmuME).
Usage: python ds/tests/store_ds_tour.py <rom.nds> <build/nr_storeds.elf> <shotdir>
Teleports the player to a few places and times of day and saves screenshots.
"""
import os, sys, struct, math, subprocess
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

rom, elf, shotdir = sys.argv[1], sys.argv[2], sys.argv[3]
os.makedirs(shotdir, exist_ok=True)
sym = {}
nm = os.environ.get('NM', '/tmp/bd/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm')
for l in subprocess.check_output([nm, elf]).decode().split('\n'):
    p = l.split()
    if len(p) == 3: sym[p[2]] = int(p[0], 16)

emu = DeSmuME(); emu.open(rom); emu.volume_set(0)
try:
    open('/tmp/stds_blank.sav', 'wb').write(bytes(65536))
    emu.backup.import_file('/tmp/stds_blank.sav', 65536)
except Exception as e:
    print('backup', e)

def rd(n): return struct.unpack('<i', bytes(emu.memory.unsigned[sym[n]:sym[n] + 4]))[0]
def wrf(n, v):
    a = sym[n]; b = struct.pack('<f', v)
    for i, x in enumerate(b): emu.memory.unsigned[a + i] = x
def wri(n, v):
    a = sym[n]; b = struct.pack('<i', v)
    for i, x in enumerate(b): emu.memory.unsigned[a + i] = x
def step(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def wait_frames(n, cap=4000):
    f0 = rd('dbg_frames'); c = 0
    while rd('dbg_frames') < f0 + n and c < cap: emu.cycle(with_joystick=False); c += 1
def wait_until(fn, cap=3000):
    c = 0
    while not fn() and c < cap: emu.cycle(with_joystick=False); c += 1
    return fn()
def shot(name):
    emu.screenshot().convert('RGB').save(f'{shotdir}/{name}.png')

wait_until(lambda: rd('dbg_vbl') >= 80 and rd('dbg_frames') >= 12, 2000)
wait_frames(30)
emu.input.touch_set_pos(128, 135); wait_frames(3); emu.input.touch_release(); wait_frames(2)
# jump straight into play: no chapter card, no intro script, no dialog
wri('gs_state', 1); wri('dq_n', 0); wri('card_t', 999)
for i in range(4): emu.memory.unsigned[sym['sc_cur'] + i] = 0
wait_frames(4)

def place(cx, cz, yaw, minute=None):
    wrf('p_x', cx * 6.0); wrf('p_z', cz * 6.0); wrf('p_yaw', yaw); wrf('cam_yaw', yaw)
    if minute is not None: wrf('game_min', float(minute))
    wait_frames(8)

PI = math.pi
place(40.5, 12.6, -PI / 2); shot('t1_road_west')
place(40.5, 12.6, PI / 2); shot('t2_road_east')
place(14.5, 10.5, -PI / 2); shot('t3_lake_park')
place(25.5, 13.6, PI); shot('t4_houses')
place(61.5, 22.5, PI / 2); shot('t5_east_shops')
place(66.5, 17.6, PI, 22 * 60); shot('t6_night_store')
place(50.5, 45.5, PI / 2, 12 * 60); shot('t7_day_road')
# frame rate: rendered frames per vblank over 120 vblanks (1.0 = full 60 fps)
v0, f0 = rd('dbg_vbl'), rd('dbg_frames'); c = 0
while rd('dbg_vbl') < v0 + 120 and c < 200000: emu.cycle(with_joystick=False); c += 1
print('PERF frames/vbl %.2f (%d frames in %d vblanks)' % ((rd('dbg_frames') - f0) / float(max(1, rd('dbg_vbl') - v0)), rd('dbg_frames') - f0, rd('dbg_vbl') - v0))
print('TOUR DONE mode', rd('dbg_mode'), 'room', rd('dbg_room'), 'beat', rd('dbg_beat'))
