#!/usr/bin/env python3
# Play the North Memphis district phonk tracks in their districts in headless DeSmuME: walk from SMOKEY CITY
# through the road and bus exits (east to FRAYSER, bus south to RALEIGH, and west to HYDE PARK on a fresh boot)
# and confirm each district switches the music to its own song (PH_SONGS[2] FRAYSER, [3] RALEIGH, [4] HYDE PARK)
# and that the track is firing samples. Addresses from arm-none-eabi-nm of
# ds/engine/northmemphis/build/nr_northmemphis.elf; the ROM must be built from the same tree or the addresses move.
# Usage: north_phonk_districts.py [rom] [east|west|both]
import os, struct, sys, time, math
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
from collections import Counter

ROM = sys.argv[1] if len(sys.argv) > 1 else 'ds/artifacts/memphis_sigil/north_memphis.nds'
ROUTE = sys.argv[2] if len(sys.argv) > 2 else 'both'

MB = 0x02FFF800
S = dict(on=0x02102220, pcur=0x02102224, pstep=0x02102218, want=0x02073bf0, radio=0x0210221c,
         wcur=0x020e430c, dd=0x020e4308,
         st_district=0x021021a8, st_px=0x02102170, st_pz=0x0210216c, st_pyaw=0x02073bc4,
         prompt_exit=0x02073b54, prompt_door=0x02073b58, talk_npc=0x02073b5c, ms_scene=0x02102184)
SONGS = 0x02072100
GF = 0x021dc1e0
SIZEOF_SONG = 76
TRACK_NAMES = ['NORTH MEMPHIS', 'SMOKEY CITY', 'FRAYSER', 'RALEIGH', 'HYDE PARK']
CH_LABEL = [(0, 'kick'), (1, 'snare'), (2, 'clap'), (3, 'chat'), (4, 'ohat'), (5, 'cow stab'), (6, 'rim'),
            (7, '808 bass'), (8, 'keys hook'), (9, 'cowbell hook'), (10, 'cowbell echo'), (15, 'hiss')]

t0 = time.time()


class Run:
    def __init__(self):
        self.emu = DeSmuME(); self.emu.open(ROM); self.emu.volume_set(0)
        self.mem = self.emu.memory.unsigned
        self.events = []
        self.rd = self.rl(MB + 24)
        self.f = 0

    def rl(self, a): return self.mem.read_long(a)
    def rb(self, a): return self.mem.read_byte(a)
    def rs(self, a):
        v = self.rl(a)
        return v - 0x100000000 if v >= 0x80000000 else v
    def rf(self, a): return struct.unpack('<f', struct.pack('<I', self.rl(a)))[0]
    def cstr(self, a, n=24): return bytes(self.rb(a + i) for i in range(n)).split(b'\0')[0].decode('ascii', 'replace')

    def drain(self):
        w = self.rl(MB + 24)
        while self.rd != w:
            a = MB + 28 + (self.rd % 32) * 16
            self.events.append((self.rl(a), self.rl(a + 4), self.rl(a + 8), self.rl(a + 12)))
            self.rd += 1

    def run(self, n):
        for _ in range(n):
            self.emu.cycle(with_joystick=False); self.drain(); self.f += 1

    def tap(self, k, n=3, gap=22):
        self.emu.input.keypad_add_key(keymask(k)); self.run(n)
        self.emu.input.keypad_rm_key(keymask(k)); self.run(gap)

    def hold(self, keys, n):
        for k in keys: self.emu.input.keypad_add_key(keymask(k))
        self.run(n)
        for k in keys: self.emu.input.keypad_rm_key(keymask(k))

    def pos(self):
        return self.rf(S['st_px']), self.rf(S['st_pz'])

    def track(self):
        cur = self.rl(S['pcur'])
        return (cur - SONGS) // SIZEOF_SONG if SONGS <= cur < SONGS + SIZEOF_SONG * 5 else -1

    def song_name(self, track):
        if track < 0: return '?'
        return self.cstr(self.rl(SONGS + track * SIZEOF_SONG))

    def district_name(self):
        dd = self.rl(S['dd'])
        return self.cstr(self.rl(dd)) if dd else '?'

    def state(self):
        px, pz = self.pos()
        tr = self.track()
        return (f'district={self.rl(S["wcur"])} st_district={self.rl(S["st_district"])} name={self.district_name()!r} '
                f'pos=({px:.2f},{pz:.2f}) yaw={self.rf(S["st_pyaw"]):.1f} '
                f'on={self.rl(S["on"])} track={tr} song={self.song_name(tr)!r} step={self.rl(S["pstep"])} '
                f'want={self.rl(S["want"])} radio={self.rl(S["radio"])}')

    def story_open(self): return self.rl(S['ms_scene']) != 0

    def turn(self, cam, target):
        d = ((target - cam + 180.0) % 360.0) - 180.0
        n = int(round(abs(d) / 2.2))
        if n:
            self.hold([Keys.KEY_LEFT if d > 0 else Keys.KEY_RIGHT], n)
        return cam + (2.2 * n if d > 0 else -2.2 * n)

    def go(self, wx, wz, max_frames=1700, tol=0.35):
        # closed-loop walk to a waypoint: steer with LEFT/RIGHT while UP+R run, judging the heading from the
        # position change each frame (the game loop skips a cycle now and then, so fixed key-frame counts drift)
        for k in (Keys.KEY_UP, Keys.KEY_B): self.emu.input.keypad_add_key(keymask(k))
        left = right = False
        px0, pz0 = self.pos()
        h = self.rf(S['st_pyaw'])
        n = 0
        while n < max_frames and self.rs(S['prompt_exit']) < 0:
            px, pz = self.pos()
            dx = px - px0; dz = pz - pz0
            if dx * dx + dz * dz > 1e-8:
                h = math.degrees(math.atan2(dx, dz))
            px0, pz0 = px, pz
            ddx = wx - px; ddz = wz - pz
            if math.hypot(ddx, ddz) < tol: break
            want = math.degrees(math.atan2(ddx, ddz))
            err = ((want - h + 180.0) % 360.0) - 180.0
            nl = err > 1.6; nr = err < -1.6
            if nl != left:
                (self.emu.input.keypad_add_key if nl else self.emu.input.keypad_rm_key)(keymask(Keys.KEY_LEFT)); left = nl
            if nr != right:
                (self.emu.input.keypad_add_key if nr else self.emu.input.keypad_rm_key)(keymask(Keys.KEY_RIGHT)); right = nr
            self.emu.cycle(with_joystick=False); self.drain(); self.f += 1; n += 1
            if self.rs(S['prompt_door']) >= 0 or self.rs(S['talk_npc']) >= 0 or self.story_open():
                print(f'  walk interrupted: prompt_door={self.rs(S["prompt_door"])} '
                      f'talk_npc={self.rs(S["talk_npc"])} ms_scene={self.rs(S["ms_scene"])}')
                break
        for k in (Keys.KEY_UP, Keys.KEY_B, Keys.KEY_LEFT, Keys.KEY_RIGHT):
            self.emu.input.keypad_rm_key(keymask(k))
        self.run(8)
        return self.pos(), n

    def take_exit(self):
        st = self.rs(S['prompt_exit'])
        if st < 0:
            print('  no exit prompt at the stop point')
            return False
        self.tap(Keys.KEY_A, 4, 45)
        return True

    def boot_world(self):
        # boot: NOTAREAL mark -> title screen (track 0) -> START -> opening film -> A skips it -> the block
        for _ in range(1000):
            if self.rl(S['on']) == 1 and self.track() == 0: break
            self.run(1)
        self.run(20)
        self.tap(Keys.KEY_START, 3, 20)
        for _ in range(120):
            if self.track() == 1 and self.rl(S['wcur']) == 0: break
            self.run(1)
        self.tap(Keys.KEY_A, 3, 20)                 # skip the opening film
        for _ in range(1500):
            if self.story_open(): break
            self.run(1)
        self.run(20)
        for _ in range(6):
            if not self.story_open(): break
            self.tap(Keys.KEY_A, 3, 24)
        self.run(10)

    def audio_window(self, frames=900):
        n0 = len(self.events)
        ok_track = self.track()
        blk = (self.rl(S['pstep']) >> 5) & 15
        blocks = [blk]
        for _ in range(frames):
            self.emu.cycle(with_joystick=False); self.drain(); self.f += 1
            k = (self.rl(S['pstep']) >> 5) & 15
            if k != blk: blocks.append(k); blk = k
        ev = self.events[n0:]
        print(f'  block order in the window: {blocks}')
        def hz_of(w3):
            t = 0x10000 - (w3 & 0xffff)
            return 16756991.0 / t if t else 0.0
        chs = Counter()
        samples = {}
        for w0, w1, w2, w3 in ev:
            op = w0 & 0xff; ch = (w0 >> 8) & 15
            if op == 1: chs[ch] += 1
            if op == 1: samples.setdefault(ch, []).append(w3)
        print(f'  audio window {frames}f: events={len(ev)}')
        for ch, label in CH_LABEL:
            s = samples.get(ch, [])
            if not s: continue
            hzs = sorted(set(round(hz_of(w)) for w in s))
            loops = sum(1 for w in s if (w >> 18) & 1)
            print(f'    ch {ch:2d} {label:13s}: n={len(s):4d} loops={loops:3d} hz={hzs[:10]}{"..." if len(hzs) > 10 else ""}')
        slides = sum(1 for w0, *_ in ev if (w0 & 0xff) == 6 and ((w0 >> 8) & 15) == 7)
        print(f'    ch 7 slide timer commands: {slides}   sfx/non-music ch 11-14 samples: '
              f'{sum(n for c, n in chs.items() if 11 <= c <= 14)}')
        still = (self.track() == ok_track and self.rl(S['on']) == 1 and
                 self.rl(S['wcur']) == self.rl(S['st_district']))
        print(f'  after window: {self.state()}  track_kept={still}')
        return still, chs


def check(run, want_district, want_track, label, fails):
    wc = run.rl(S['wcur']); sd = run.rl(S['st_district'])
    tr = run.track(); on = run.rl(S['on'])
    name = run.district_name(); sname = run.song_name(tr)
    ok = (wc == want_district and sd == want_district and tr == want_track and on == 1 and
          name == TRACK_NAMES[want_track] and sname == TRACK_NAMES[want_track])
    print(f'{"PASS" if ok else "FAIL"} {label}: {run.state()}  (want district={want_district} '
          f'{TRACK_NAMES[want_track]}, track={want_track})')
    if not ok: fails.append(label)
    return ok


def route_east():
    print('=== ROUTE EAST: SMOKEY CITY -> FRAYSER -> RALEIGH ===')
    fails = []
    r = Run()
    r.boot_world()
    print('start:', r.state())
    if r.rl(S['wcur']) != 0:
        print('FAIL: fresh boot did not start in SMOKEY CITY'); return ['boot']
    cam = 180.0
    pos, n = r.go(0.0, -3.0)
    print(f'walked north to {pos} in {n} frames')
    pos, n = r.go(34.5, -6.0)
    print(f'walked east to exit at {pos} in {n} frames (prompt_exit={r.rs(S["prompt_exit"])})')
    r.take_exit()
    check(r, 1, 2, 'FRAYSER arrival', fails)
    ok, chs = r.audio_window()
    if not ok or not all(chs.get(c, 0) > 0 for c in (0, 1, 2, 7, 8, 9, 10)):
        fails.append('FRAYSER audio')
    # walk to the bus stop at the south end of Frayser
    pos, n = r.go(0.0, 34.5)
    print(f'walked south to bus stop at {pos} in {n} frames (prompt_exit={r.rs(S["prompt_exit"])})')
    r.take_exit()
    check(r, 2, 3, 'RALEIGH arrival', fails)
    ok, chs = r.audio_window()
    if not ok or not all(chs.get(c, 0) > 0 for c in (0, 1, 2, 7, 8, 9, 10)):
        fails.append('RALEIGH audio')
    return fails


def route_west():
    print('=== ROUTE WEST: SMOKEY CITY -> HYDE PARK ===')
    fails = []
    r = Run()
    r.boot_world()
    print('start:', r.state())
    if r.rl(S['wcur']) != 0:
        print('FAIL: fresh boot did not start in SMOKEY CITY'); return ['boot']
    cam = 180.0
    pos, n = r.go(0.0, -3.0)
    print(f'walked north to {pos} in {n} frames')
    pos, n = r.go(-34.5, -6.0)
    print(f'walked west to exit at {pos} in {n} frames (prompt_exit={r.rs(S["prompt_exit"])})')
    r.take_exit()
    check(r, 3, 4, 'HYDE PARK arrival', fails)
    ok, chs = r.audio_window()
    if not ok or not all(chs.get(c, 0) > 0 for c in (0, 1, 2, 7, 8, 9, 10)):
        fails.append('HYDE PARK audio')
    return fails


fails = []
if ROUTE == 'both':
    # one DeSmuME instance per process: two in one process crash the emulator on this machine
    import subprocess
    rc = 0
    for part in ('east', 'west'):
        rc |= subprocess.call([sys.executable, os.path.abspath(__file__), ROM, part])
    sys.stdout.flush()
    os._exit(rc)
if ROUTE == 'east': fails += route_east()
if ROUTE == 'west': fails += route_west()
print('RESULT:', 'ALL TRACKS FIRED IN THEIR DISTRICTS' if not fails else f'FAILURES: {fails}')
print('elapsed %.1f s' % (time.time() - t0))
sys.stdout.flush()
os._exit(0 if not fails else 1)
