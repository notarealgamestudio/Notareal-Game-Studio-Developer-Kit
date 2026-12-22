#!/usr/bin/env python3
"""Headless walk of Friendship Square (FB-1 evidence).

Boots ds/engine/friendship/nr_friendship.nds in DeSmuME with no keys, takes the logo and title shots,
presses A, then drives the player to each checkpoint with the D-pad and saves a screenshot at every stop.
Player position, camera yaw and prompt come from the debug mirrors world.c keeps for this tool
(fb_dbg_px, fb_dbg_pz, fb_dbg_yaw, fb_dbg_prompt), read from the ELF symbol table.

Usage: cd ds && python tools/fb_tour.py [--elf engine/friendship/build/nr_friendship.elf]
                                        [--rom engine/friendship/nr_friendship.nds] [--out /tmp/fb_tour]
Needs the same headless DeSmuME setup as tools/dsrun.py (see docs/EMULATORS.md).
"""
import argparse, math, os, struct, sys, time

os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')

SYMS = ('fb_dbg_px', 'fb_dbg_pz', 'fb_dbg_yaw', 'fb_dbg_prompt')

# (tag, x, z, face yaw or None, extra note)
TOUR = [
    ('02_fountain_plaza',   2.5,  12.8, None, 'walk north to the fountain'),
    ('03_plaza_look_south', 3.5,  17.5,   8,  'plaza from the south, stalls on the left'),
    ('04_maya',            -9.2,  -5.8, None, 'Maya by the park corner'),
    ('05_park',           -17.5, -11.0, None, 'park trees and cafe front'),
    ('06_cafe_door',      -21.0, -17.8,  180, 'Sunny Side Cafe door'),
    ('07_hall_door',       17.6, -17.6,  180, 'Town Hall door'),
    ('08_stage_hall',      10.5,  -6.0,  180, 'stage and hall seen from the plaza'),
    ('09_market_aisle',    17.0,  19.5,  270, 'outdoor market stalls, looking west'),
    ('10_bus_stop',        26.0,   5.0,  190, 'bus shelter'),
    ('11_east_road',       29.3,   4.7,   95, 'east road prompt'),
    ('12_welcome_arch',     0.0,  28.6,    0, 'welcome arch from the north'),
]

# intermediate points that keep the walker off the fountain, stalls, tables and stage
VIA = {
    '05_park': [(-14.0, -4.6)],
    '06_cafe_door': [(-22.0, -13.2)],
    '07_hall_door': [],
    '08_stage_hall': [(16.5, -11.0)],
    '09_market_aisle': [(4.0, 12.0), (5.0, 19.5)],
    '10_bus_stop': [(21.5, 8.5)],
    '11_east_road': [],
    '12_welcome_arch': [(16.0, 9.0), (8.0, 13.5), (0.0, 15.0)],
}


def elf_syms(path, names):
    d = open(path, 'rb').read()
    shoff = struct.unpack_from('<I', d, 0x20)[0]
    shentsize, shnum = struct.unpack_from('<HH', d, 0x2E)
    out = {}
    for i in range(shnum):
        off = shoff + i * shentsize
        if struct.unpack_from('<I', d, off + 4)[0] != 2:      # SHT_SYMTAB
            continue
        sh_offset, sh_size = struct.unpack_from('<II', d, off + 16)
        sh_link = struct.unpack_from('<I', d, off + 24)[0]
        sh_entsize = struct.unpack_from('<I', d, off + 36)[0]
        str_off = struct.unpack_from('<I', d, shoff + sh_link * shentsize + 16)[0]
        for j in range(sh_size // sh_entsize):
            so = sh_offset + j * sh_entsize
            st_name, st_value = struct.unpack_from('<II', d, so)
            if not st_name:
                continue
            end = d.index(b'\0', str_off + st_name)
            nm = d[str_off + st_name:end].decode()
            if nm in names:
                out[nm] = st_value
    missing = [n for n in names if n not in out]
    if missing:
        raise SystemExit('ELF has no symbols: ' + ', '.join(missing))
    return out


def wrap(a):
    while a > 180:
        a -= 360
    while a < -180:
        a += 360
    return a


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--elf', default='engine/friendship/build/nr_friendship.elf')
    ap.add_argument('--rom', default='engine/friendship/nr_friendship.nds')
    ap.add_argument('--out', default='/tmp/fb_tour')
    a = ap.parse_args()
    from desmume.emulator import DeSmuME
    from desmume.controls import Keys, keymask

    sym = elf_syms(a.elf, SYMS)
    os.makedirs(a.out, exist_ok=True)
    emu = DeSmuME(); emu.open(a.rom); emu.volume_set(0)
    m = emu.memory
    held = set()
    fr = 0
    t0 = time.time()

    def state():
        raw = [m.unsigned.read_long(sym[n]) for n in SYMS]
        fl = [struct.unpack('<f', struct.pack('<I', v))[0] for v in raw[:3]]
        return fl[0], fl[1], fl[2], raw[3]

    def setk(ks):
        nonlocal held
        ks = set(ks)
        for k in held - ks:
            emu.input.keypad_rm_key(keymask(k))
        for k in ks - held:
            emu.input.keypad_add_key(keymask(k))
        held = ks

    def step(ks=()):
        nonlocal fr
        setk(ks)
        emu.cycle(with_joystick=False)
        fr += 1
        return state()

    def shot(tag):
        emu.screenshot().convert('RGB').save(os.path.join(a.out, tag + '.png'))
        x, z, y, p = state()
        print('%-22s frame %5d  x=%6.2f z=%6.2f yaw=%6.1f prompt=%d' % (tag, fr, x, z, y, p), flush=True)

    # --- boot: no keys for 2 s, logo then title
    while fr < 45:
        step()
    shot('00_logo')
    while fr < 120:
        step()
    shot('01_title')
    # --- A starts the game
    for _ in range(3):
        step([Keys.KEY_A])
    for _ in range(90):
        step()
        if state()[1] != 0:
            break
    print('game started at frame %d' % fr, flush=True)

    def turn_to(face, budget=240):
        for _ in range(budget):
            yaw = state()[2]
            d = wrap(face - yaw)
            if abs(d) < 3:
                break
            step([Keys.KEY_LEFT if d > 0 else Keys.KEY_RIGHT])
        step()

    def goto(tx, tz, budget=1200):
        last = None; stall = 0
        for i in range(budget):
            x, z, yaw, _ = state()
            dx, dz = tx - x, tz - z
            dist = math.hypot(dx, dz)
            if dist < 0.45:
                break
            d = wrap(math.degrees(math.atan2(dx, dz)) - yaw)
            ks = []
            if d > 5:
                ks.append(Keys.KEY_LEFT)
            elif d < -5:
                ks.append(Keys.KEY_RIGHT)
            if abs(d) < 50:
                ks.append(Keys.KEY_UP)
                if dist > 3.0:
                    ks.append(Keys.KEY_R)
            step(ks)
            if last is not None and abs(last[0] - x) + abs(last[1] - z) < 0.004:
                stall += 1
            else:
                stall = 0
            last = (x, z)
            if stall > 90:
                print('  stuck on the way to (%.1f, %.1f) at (%.2f, %.2f)' % (tx, tz, x, z), flush=True)
                break
        step()

    for tag, tx, tz, face, note in TOUR:
        for vx, vz in VIA.get(tag, []):
            goto(vx, vz)
        goto(tx, tz)
        if face is not None:
            turn_to(face)
        for _ in range(14):                    # let the HUD repaint with the new zone / prompt
            step()
        shot(tag)

    # --- south gate: step up to the arch until the prompt appears
    for _ in range(60):
        x, z, yaw, p = state()
        if p == 3 or z > 30.2:
            break
        d = wrap(0 - yaw)
        step([Keys.KEY_UP] + ([Keys.KEY_LEFT] if d > 4 else ([Keys.KEY_RIGHT] if d < -4 else [])))
    for _ in range(14):
        step()
    shot('13_south_gate')
    turn_to(0)
    shot('14_arch_from_gate')
    # --- pause menu: START, DOWN to BACK TO TITLE, A returns to the title screen
    for _ in range(3):
        step([Keys.KEY_START])
    for _ in range(14):
        step()
    shot('15_pause_menu')
    for _ in range(3):
        step([Keys.KEY_DOWN])
    for _ in range(14):
        step()
    shot('16_pause_back_to_title')
    for _ in range(3):
        step([Keys.KEY_A])
    for _ in range(40):
        step()
    shot('17_title_again')

    print('tour done: %d frames in %.1f s (host speed, not console FPS)' % (fr, time.time() - t0))


if __name__ == '__main__':
    main()
