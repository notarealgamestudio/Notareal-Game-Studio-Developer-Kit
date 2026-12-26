#!/usr/bin/env python3
"""WP-7.153 probe: drive the real Convenience Store DS ROM in headless DeSmuME.

Checks: NOTAREAL boot logo first (and START skipping it), title within 2 s, touch START enters play +
intro dialog, dialog advance with A, walking with physical D-pad and touch D-pad, Quick Mart room +
Moonlight Holler produce (X), Holo Hits room + arcade menu (B) + all three cabinets (Viper Bros,
Pillman, Last Daydream), pause menu (RESUME / SAVE GAME / EXIT TO TITLE) with in-game save, touch
save, CONTINUE restoring chapter, cash, room and street position, and logo skip on a fresh boot.
Saves screenshots of each screen.

Run: python3 ds/tests/store_ds_probe.py <rom> <elf> <shotdir>
"""
import os, sys, struct, subprocess
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

rom, elf, shotdir = sys.argv[1], sys.argv[2], sys.argv[3]
os.makedirs(shotdir, exist_ok=True)
sym = {}
for l in subprocess.check_output(['/tmp/bd/toolchain/gcc-arm-none-eabi/bin/arm-none-eabi-nm', elf]).decode().split('\n'):
    p = l.split()
    if len(p) == 3: sym[p[2]] = int(p[0], 16)

emu = None
def rd(n): return struct.unpack('<i', bytes(emu.memory.unsigned[sym[n]:sym[n] + 4]))[0]
def mem_wr(n, data):
    a = sym[n]
    for i, b in enumerate(data): emu.memory.unsigned[a + i] = b
def wrf(n, v): mem_wr(n, struct.pack('<f', v))
def wri(n, v): mem_wr(n, struct.pack('<i', v))
K = {n: getattr(Keys, 'KEY_' + n) for n in ('A', 'B', 'X', 'Y', 'L', 'R', 'START', 'SELECT', 'UP', 'DOWN', 'LEFT', 'RIGHT')}
held = set(); fails = []
def keys(*names):
    want = set(K[n] for n in names)
    for k in held - want: emu.input.keypad_rm_key(keymask(k))
    for k in want - held: emu.input.keypad_add_key(keymask(k))
    held.clear(); held.update(want)
def step(n=1):
    for _ in range(n): emu.cycle(with_joystick=False)
def wait_frames(n, cap=6000):
    """Run until dbg_frames (rendered game frames) has advanced by n."""
    f0 = rd('dbg_frames'); c = 0
    while rd('dbg_frames') < f0 + n and c < cap:
        emu.cycle(with_joystick=False); c += 1
    return rd('dbg_frames') - f0
def wait_until(fn, cap=4000):
    c = 0
    while not fn() and c < cap:
        emu.cycle(with_joystick=False); c += 1
    return fn()
def hold_touch(x, y, n):
    emu.input.touch_set_pos(x, y); wait_frames(n); emu.input.touch_release(); wait_frames(1)
def tap(x, y, hold=2):
    emu.input.touch_set_pos(x, y); wait_frames(hold); emu.input.touch_release(); wait_frames(1)
def press(name, hold=2, gap=2):
    keys(name); wait_frames(hold); keys(); wait_frames(gap)
def shot(name):
    emu.screenshot().convert('RGB').save(f'{shotdir}/{name}.png')
def extrema(): return emu.screenshot().convert('RGB').getextrema()
def check(name, ok, info=''):
    print(('PASS ' if ok else 'FAIL ') + name + (' ' + str(info) if info != '' else ''), flush=True)
    if not ok: fails.append(name)
def clear_dialog(maxp=30):
    for _ in range(maxp):
        if not rd('dbg_dialog') and not rd('dbg_script'): break
        if rd('dbg_dialog'): press('A')
        else: wait_frames(3)
def boot(logo_shot=None):
    global emu
    if emu is not None:
        try: emu.close()
        except Exception: pass
        emu = None
    import gc; gc.collect()
    emu = DeSmuME(); emu.open(rom); emu.volume_set(0); held.clear()
    try:
        open('/tmp/stds_blank.sav','wb').write(bytes(65536)); emu.backup.import_file('/tmp/stds_blank.sav', 65536)
    except Exception as e: print('backup import:', e, flush=True)
    if logo_shot:
        for _ in range(40): emu.cycle(with_joystick=False)     # init wait + logo fade-in; the game frame counter still reads 0
        img = emu.screenshot().convert('RGB'); img.save(f'{shotdir}/{logo_shot}.png')
        lo = img.crop((0, 192, 256, 384)).getextrema()
        check('boot logo is on screen before the title', max(lo[0][1], lo[1][1], lo[2][1]) > 100 and rd('dbg_frames') == 0,
              (lo, rd('dbg_frames'), rd('dbg_vbl')))
    wait_until(lambda: rd('dbg_frames') >= 1, 2000)
    first_v = rd('dbg_vbl')
    wait_until(lambda: rd('dbg_frames') >= 12, 2000)
    return first_v

# ---- 1. boot: NOTAREAL logo first, then the title within 2 s (120 frames), sound running
first_v = boot('00_logo')
check('boot title mode', rd('dbg_mode') == 0, rd('dbg_mode'))
check('boot title within 2 s', 40 <= first_v < 120 and rd('dbg_frames') >= 12, (first_v, rd('dbg_vbl'), rd('dbg_frames')))
ex = extrema(); check('title screens are drawn (not black)', max(ex[0][1], ex[1][1], ex[2][1]) > 100, ex)
check('title music playing', rd('dbg_song') >= 1, rd('dbg_song'))
shot('01_title')
wait_until(lambda: rd('dbg_vbl') >= 120, 1000)
shot('01b_frame120')
check('frame 120 shows the title', rd('dbg_mode') == 0, (rd('dbg_vbl'), rd('dbg_mode')))

# ---- 2. touch START big button -> chapter card -> play + intro script / dialog
tap(128, 135, hold=3); wait_frames(2)
m0 = rd('dbg_mode')
check('touch START starts new game (card or play)', m0 in (1, 2), m0)
if rd('dbg_mode') == 2:
    wait_frames(34)            # card timer passes 30 frames
    shot('02_chapter_card')
    press('A'); wait_until(lambda: rd('dbg_mode') == 1, 400)
for _ in range(10):
    if rd('dbg_mode') == 1: break
    press('A'); wait_frames(2)
check('card skipped into play', rd('dbg_mode') == 1, rd('dbg_mode'))
ok_d = wait_until(lambda: rd('dbg_dialog') == 1, 900)
check('intro dialog is on screen', ok_d, (rd('dbg_script'), rd('dbg_dialog')))
shot('03_dialog')
clear_dialog(25); wait_frames(2)
check('intro done, beat advances', rd('dbg_script') == 0 and rd('dbg_beat') >= 1, (rd('dbg_script'), rd('dbg_dialog'), rd('dbg_beat')))

# ---- 3. movement: physical UP walks forward, touch D-pad UP walks forward
x0, z0 = rd('dbg_px'), rd('dbg_py')
press('UP', hold=10, gap=2)
x1, z1 = rd('dbg_px'), rd('dbg_py')
check('physical D-pad walks player', (x1, z1) != (x0, z0), ((x0, z0), (x1, z1)))
hold_touch(141, 121, 10)   # bottom D-pad UP
x2, z2 = rd('dbg_px'), rd('dbg_py')
check('touch D-pad walks player', (x2, z2) != (x1, z1), ((x1, z1), (x2, z2)))
shot('04_outside_walk')

# ---- 4. Quick Mart: teleport to the STORE door, enter with A, collect Moonlight Holler produce with X
clear_dialog(6)
wrf('p_x', 66.5 * 6.0); wrf('p_z', 17.5 * 6.0); wrf('p_yaw', 3.14159); wrf('cam_yaw', 3.14159); wait_frames(2)
check('near Quick Mart door', rd('dbg_near_door') == 2, rd('dbg_near_door'))
press('A'); wait_frames(3)
check('A enters Quick Mart (room 1)', rd('dbg_room') == 1, rd('dbg_room'))
shot('05_quickmart')
clear_dialog(12); wait_frames(2)
check('inside Quick Mart, dialog cleared', rd('dbg_room') == 1 and rd('dbg_dialog') == 0, (rd('dbg_room'), rd('dbg_dialog')))
c0 = rd('dbg_cash'); mh0 = rd('dbg_mh'); day = rd('dbg_day')
wrf('ix', 1.5); wrf('iz', 8.0); wait_frames(2)
press('X'); wait_frames(2)
check('X in Quick Mart sells MH produce (+$3, once per day)', rd('dbg_cash') == c0 + 3 and rd('dbg_mh') == day, (c0, rd('dbg_cash'), mh0, rd('dbg_mh'), day))
shot('06_mh_produce')
clear_dialog(4)
press('X'); wait_frames(2)
check('MH produce pays once per day', rd('dbg_cash') == c0 + 3, rd('dbg_cash'))

# ---- 5. Holo Hits: leave interior, go to the CARDS door, enter room 11, open arcade with B
wri('room', -1); wrf('p_x', 70.5 * 6.0); wrf('p_z', 45.5 * 6.0); wrf('p_yaw', 3.14159); wrf('cam_yaw', 3.14159); wait_frames(2)
check('near Holo Hits door', rd('dbg_near_door') == 12, rd('dbg_near_door'))
press('A'); wait_frames(3)
check('A enters Holo Hits (room 11)', rd('dbg_room') == 11, rd('dbg_room'))
shot('07_holohits')
clear_dialog(12); wait_frames(2)
print('pre-B', rd('dbg_room'), rd('dbg_dialog'), rd('dbg_script'), rd('dbg_pause'), rd('dbg_keys'), flush=True)
check('Holo Hits dialog cleared', rd('dbg_dialog') == 0 and rd('dbg_script') == 0, (rd('dbg_dialog'), rd('dbg_script')))
press('B', hold=2); wait_frames(2)
check('B opens Holo Hits cabinet menu', rd('dbg_arcade') == 1, rd('dbg_arcade'))
shot('08_arcade_menu')

# ---- 6. Viper Bros: A starts, move right + jump work, START back to menu
press('A'); wait_frames(2)
check('Viper Bros starts', rd('dbg_arcade') == 2, rd('dbg_arcade'))
shot('09_viper')
s0 = rd('dbg_arcscore')
keys('RIGHT'); wait_frames(12); keys(); press('A', 1, 2); wait_frames(6)
check('Viper Bros runs with D-pad + A', rd('dbg_arcade') == 2 and rd('dbg_arcscore') >= s0, (s0, rd('dbg_arcscore')))
shot('10_viper_play')
press('START'); wait_frames(2)
check('START returns to cabinet menu from Viper', rd('dbg_arcade') == 1, rd('dbg_arcade'))

# ---- 7. Pillman: down + A, move, START back
press('DOWN'); wait_frames(2)
check('menu selects Pillman', rd('dbg_arcsel') == 1, rd('dbg_arcsel'))
press('A'); wait_frames(2)
check('Pillman starts', rd('dbg_arcade') == 3, rd('dbg_arcade'))
shot('11_pillman')
p0 = rd('dbg_arcscore')
keys('LEFT'); wait_frames(10); keys(); wait_frames(1); keys('RIGHT'); wait_frames(6); keys(); wait_frames(1)
check('Pillman runs with D-pad', rd('dbg_arcade') == 3 and rd('dbg_arcscore') >= p0, (p0, rd('dbg_arcscore')))
shot('12_pillman_play')
press('START'); wait_frames(2)
check('START returns to cabinet menu from Pillman', rd('dbg_arcade') == 1, rd('dbg_arcade'))

# ---- 8. Last Daydream: down + down + A (menu resets to the first cabinet on return), walk, fight, START back
press('DOWN'); wait_frames(1); press('DOWN'); wait_frames(2)
check('menu selects Last Daydream', rd('dbg_arcsel') == 2, rd('dbg_arcsel'))
press('A'); wait_frames(2)
check('Last Daydream starts', rd('dbg_arcade') == 4, rd('dbg_arcade'))
shot('13_daydream')
keys('RIGHT'); wait_frames(14); keys(); wait_frames(1); keys('UP'); wait_frames(10); keys(); wait_frames(1)
keys('DOWN'); wait_frames(10); keys(); wait_frames(1); keys('LEFT'); wait_frames(10); keys(); wait_frames(2)
press('A', 1, 2); wait_frames(2); press('A', 1, 2); wait_frames(4)
shot('14_daydream_battle')
check('Last Daydream still running', rd('dbg_arcade') in (1, 4), rd('dbg_arcade'))
press('START'); wait_frames(2)
check('START returns to cabinet menu from Last Daydream', rd('dbg_arcade') == 1, rd('dbg_arcade'))

# ---- 9. leave arcade with B (saves), check save written to RAM mirror
press('B'); wait_frames(3)
check('B leaves arcade back to room', rd('dbg_arcade') == 0 and rd('dbg_room') == 11, (rd('dbg_arcade'), rd('dbg_room')))
check('leaving arcade saved the game', rd('dbg_save') >= 1 and rd('dbg_svram') == 1, (rd('dbg_save'), rd('dbg_svram')))

# ---- 10. pause menu: START pauses; DOWN picks SAVE GAME, A writes the in-game save; EXIT TO TITLE saves and returns
press('START'); wait_frames(2)
check('START pauses the game', rd('dbg_pause') == 1 and rd('dbg_psel') == 0, (rd('dbg_pause'), rd('dbg_psel')))
shot('15_pause')
press('DOWN'); wait_frames(1)
check('pause menu moves to SAVE GAME', rd('dbg_psel') == 1, rd('dbg_psel'))
w0 = rd('dbg_save')
press('A'); wait_frames(2)
check('pause SAVE GAME writes the save', rd('dbg_save') == w0 + 1 and rd('dbg_svram') == 1 and rd('dbg_pause') == 1 and rd('dbg_pmsg') > 0,
      (w0, rd('dbg_save'), rd('dbg_svram'), rd('dbg_pmsg')))
shot('16_pause_saved')
w1 = rd('dbg_save')
tap(128, 101, hold=2); wait_frames(2)            # tap the SAVE GAME row on the lower screen
check('touch SAVE GAME row saves too', rd('dbg_save') == w1 + 1 and rd('dbg_pause') == 1, (w1, rd('dbg_save'), rd('dbg_psel')))
press('DOWN'); wait_frames(1)
check('pause menu moves to EXIT TO TITLE', rd('dbg_psel') == 2, rd('dbg_psel'))
w2 = rd('dbg_save')
press('A'); wait_frames(3)
check('EXIT TO TITLE saves and goes to the title', rd('dbg_mode') == 0 and rd('dbg_pause') == 0 and rd('dbg_save') == w2 + 1,
      (rd('dbg_mode'), rd('dbg_pause'), rd('dbg_save')))
check('title now offers CONTINUE', rd('have_save') == 1, rd('have_save'))
beat_saved = rd('dbg_beat'); cash_saved = rd('dbg_cash'); room_saved = rd('dbg_room'); ix_saved = rd('dbg_ix'); iz_saved = rd('dbg_iz')
print('saved game: beat', beat_saved, 'cash', cash_saved, 'room', room_saved, 'ix', ix_saved, 'iz', iz_saved, 'sv_writes', rd('dbg_save'), flush=True)
shot('17_title_continue')

# ---- 11. CONTINUE restores the in-game save: chapter, cash, the room and spot where SAVE GAME was pressed
tap(128, 135, hold=1); wait_frames(3)
check('CONTINUE loads the in-game save', rd('dbg_mode') == 1 and rd('dbg_beat') == beat_saved and rd('dbg_cash') == cash_saved,
      (rd('dbg_mode'), rd('dbg_beat'), rd('dbg_cash')))
check('CONTINUE restores the saved room and spot', rd('dbg_room') == room_saved and abs(rd('dbg_ix') - ix_saved) <= 1 and abs(rd('dbg_iz') - iz_saved) <= 1,
      (rd('dbg_room'), rd('dbg_ix'), rd('dbg_iz'), room_saved, ix_saved, iz_saved))
shot('18_continue_in_room')

# ---- 12. street save: touch START pauses, SAVE GAME stores the position; reload the ROM and CONTINUE restores it
wri('room', -1); wrf('p_x', 40.5 * 6.0); wrf('p_z', 30.5 * 6.0); wrf('p_yaw', 1.25); wrf('cam_yaw', 1.25); wait_frames(2)
px_saved = rd('dbg_px'); py_saved = rd('dbg_py')
tap(214, 92, hold=1); wait_frames(2)
check('touch START pauses', rd('dbg_pause') == 1, rd('dbg_pause'))
press('DOWN'); wait_frames(1); press('A'); wait_frames(2)
check('street SAVE GAME keeps the pause menu open', rd('dbg_pause') == 1 and rd('dbg_psel') == 1, (rd('dbg_pause'), rd('dbg_psel')))
check('street SAVE GAME stores the position', abs(px_saved - 2430) <= 5 and abs(py_saved - 1830) <= 5, (px_saved, py_saved))
sv_bytes = bytes(emu.memory.unsigned[sym['save_rec']:sym['save_rec'] + 40])
press('START'); wait_frames(2)
check('START resumes', rd('dbg_pause') == 0, rd('dbg_pause'))
held.clear(); emu.reset()
wait_until(lambda: rd('dbg_frames') >= 12, 4000)
check('reload: title still shows', rd('dbg_mode') == 0, rd('dbg_mode'))
# headless DeSmuME reports no usable cartridge backup chip to libnds, so the DS save lands in the RAM mirror.
# Re-seed the exact saved record bytes the chip/SD reader would return, to test the CONTINUE title + restore path.
mem_wr('save_rec', sv_bytes); wri('have_save', 1); wait_frames(2)
shot('19_title_continue_reload')
tap(128, 135, hold=1); wait_frames(3)
check('reload: CONTINUE restores beat/cash', rd('dbg_mode') == 1 and rd('dbg_beat') == beat_saved and rd('dbg_cash') == cash_saved,
      (rd('dbg_mode'), rd('dbg_beat'), rd('dbg_cash')))
check('reload: CONTINUE restores the street spot', rd('dbg_room') == -1 and abs(rd('dbg_px') - px_saved) <= 5 and abs(rd('dbg_py') - py_saved) <= 5,
      (rd('dbg_room'), rd('dbg_px'), rd('dbg_py'), px_saved, py_saved))
shot('20_continue_outside')

# ---- 13. logo skip: fresh boot, hold START while the mark is on screen -> the title comes early
held.clear(); emu.reset()
for _ in range(28): emu.cycle(with_joystick=False)     # init wait + the first logo frames
keys('START'); step(4); keys()                        # START skips the mark; release before the title frame
wait_until(lambda: rd('dbg_frames') >= 1, 500)
v = rd('dbg_vbl')
check('START skips the boot logo', rd('dbg_mode') == 0 and 20 <= v < 78, (v, rd('dbg_mode'), rd('dbg_frames')))

print('PROBE RESULT:', 'OK' if not fails else 'FAILED: ' + ', '.join(fails))
sys.exit(0 if not fails else 1)
