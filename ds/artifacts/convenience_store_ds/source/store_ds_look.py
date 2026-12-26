"""Art look shots for Convenience Store DS (headless DeSmuME).
Usage: python ds/tests/store_ds_look.py <rom.nds> <build/nr_storeds.elf> <shotdir>
Teleports the player to open views for the sky, Mount Rainier, house siding and brick side walls.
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
    open('/tmp/stds_blank.sav', 'wb').write(bytes(65536)); emu.backup.import_file('/tmp/stds_blank.sav', 65536)
except Exception as e: print('backup', e)
def rd(n): return struct.unpack('<i', bytes(emu.memory.unsigned[sym[n]:sym[n] + 4]))[0]
def wrf(n, v):
    a = sym[n]; b = struct.pack('<f', v)
    for i, x in enumerate(b): emu.memory.unsigned[a + i] = x
def wri(n, v):
    a = sym[n]; b = struct.pack('<i', v)
    for i, x in enumerate(b): emu.memory.unsigned[a + i] = x
def wait_frames(n, cap=4000):
    f0 = rd('dbg_frames'); c = 0
    while rd('dbg_frames') < f0 + n and c < cap: emu.cycle(with_joystick=False); c += 1
def wait_until(fn, cap=3000):
    c = 0
    while not fn() and c < cap: emu.cycle(with_joystick=False); c += 1
    return fn()
def shot(name): emu.screenshot().convert('RGB').save(f'{shotdir}/{name}.png')
wait_until(lambda: rd('dbg_vbl') >= 80 and rd('dbg_frames') >= 12, 2000)
wait_frames(30)
emu.input.touch_set_pos(128, 135); wait_frames(3); emu.input.touch_release(); wait_frames(2)
wri('gs_state', 1); wri('dq_n', 0); wri('card_t', 999)
for i in range(4): emu.memory.unsigned[sym['sc_cur'] + i] = 0
wait_frames(4)
def place(cx, cz, yaw, minute=None):
    wrf('p_x', cx * 6.0); wrf('p_z', cz * 6.0); wrf('p_yaw', yaw); wrf('cam_yaw', yaw)
    if minute is not None: wrf('game_min', float(minute))
    wait_frames(8)
PI = math.pi
place(30.5, 8.5, 0.9); shot('sky_day_mountain')
place(30.5, 8.5, 0.9, 18.5 * 60); shot('sky_dusk')
place(30.5, 8.5, 0.9, 23 * 60); shot('sky_night')
place(30.5, 8.5, 2.6, 12 * 60); shot('sky_opposite')
place(25.5, 15.2, PI); shot('house_close')
place(58.0, 21.5, 0.55); shot('brick_side')
place(61.5, 22.5, PI / 2); shot('shops')
# interiors: Quick Mart (room 1) and Holo Hits (room 11) through the front doors
def press(k, hold=2, gap=2):
    emu.input.keypad_add_key(keymask(getattr(Keys, 'KEY_' + k)))
    for _ in range(hold): emu.cycle(with_joystick=False)
    emu.input.keypad_rm_key(keymask(getattr(Keys, 'KEY_' + k)))
    for _ in range(gap): emu.cycle(with_joystick=False)
place(66.5, 17.5, PI); press('A'); wait_frames(6); shot('room_quickmart')
wri('room', -1); wait_frames(2)
place(70.5, 45.5, PI); press('A'); wait_frames(6); shot('room_holohits')
print('LOOK DONE')
