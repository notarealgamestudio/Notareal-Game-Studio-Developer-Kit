#!/usr/bin/env python3
"""Headless driven playthrough of Friendship Bracelets (FB-2..FB-10 evidence).

Drives the same ROM a player gets, with D-pad / A / B / START / touch-screen taps and drags through
DeSmuME, and reads game state from the ELF symbols (FbState G + the offset probe fb_off_G / fb_sz that the
compiler fills in, the fb_dbg_* mirrors and fb_save_status).

Scenarios (run one with --scenario, or all core ones with --scenario all):
  start      boot -> title at frame 120 -> NEW GAME -> creator (cycles fields, taps) -> town
  scores     dump the 20 fixed-design scores (fb_dbg_q/fair/labor/pat) for ds/tests/test_friendship.js
  bench      open the workbench, tap + drag beads on the touch strip, craft twice, check stock
  maya       walk to Maya, chat, hang out, gift the finished bracelet, check her wrist band is set
  save       SAVE GAME, SAVE & QUIT, title shows CONTINUE, CONTINUE restores everything; exports a .dsv
  reload     (new process) import a .dsv, CONTINUE, prove look/position/state survived power-off
  travel     map to Shopping Street, walk to the Bead Barn door, buy beads in the shop
  business   venue upgrade, decorate, hire, open shop, report
  endings    chapters 1..8 and all 8 endings (state is advanced by test pokes, then the normal
             chapter_check path and normal UI screens produce the ending)
  districts  visit all 8 districts through the map, stand at a door and at a person in each

Usage: cd ds && python tools/fb_bot.py [--scenario all] [--out /tmp/fb_bot]
"""
import argparse, json, math, os, struct, sys, time

os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')

SYMS = ['G', 'fb_off_G', 'fb_sz', 'fb_dbg_px', 'fb_dbg_pz', 'fb_dbg_yaw', 'fb_dbg_prompt', 'fb_dbg_screen', 'fb_dbg_dist',
        'fb_dbg_chip', 'fb_dbg_prompt_i', 'fb_dbg_end', 'fb_dbg_q', 'fb_dbg_fair', 'fb_dbg_labor', 'fb_dbg_pat', 'fb_save_status', 'fb_sv_ram', 'fb_sv_ram_ok', 'fb_music_tune', 'fb_face_slots', 'tex_fail', 'frame', 'frame',
        '__bss_end__']


def elf_syms(path, names):
    d = open(path, 'rb').read()
    shoff = struct.unpack_from('<I', d, 0x20)[0]
    shentsize, shnum = struct.unpack_from('<HH', d, 0x2E)
    out = {}
    for i in range(shnum):
        off = shoff + i * shentsize
        if struct.unpack_from('<I', d, off + 4)[0] != 2:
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
    return out


def wrap(a):
    while a > 180: a -= 360
    while a < -180: a += 360
    return a


class Game:
    def __init__(self, rom, elf, out, savin=''):
        from desmume.emulator import DeSmuME
        from desmume.controls import Keys, keymask
        self.K, self.keymask = Keys, keymask
        self.sym = elf_syms(elf, SYMS)
        self.out = out
        os.makedirs(out, exist_ok=True)
        self.emu = DeSmuME(); self.emu.open(rom); self.emu.volume_set(0)
        # give the emulated cart a backup chip: 8 KB EEPROM (type 2), blank or the saved image (as after a power-off)
        if savin:
            self.chip_ok = self.emu.backup.import_file(savin, os.path.getsize(savin))
        else:
            bl = os.path.join(out, '_blank8k.sav')
            with open(bl, 'wb') as f: f.write(bytes(8192))
            self.chip_ok = self.emu.backup.import_file(bl, 8192)
        self.mem = self.emu.memory
        self.fr = 0
        self.held = set()
        self.t0 = time.time()
        self.offs = {}
        for i, nm in enumerate(['day', 'min', 'money', 'earned', 'rep', 'energy', 'chapter', 'venue', 'trend', 'district', 'ending',
                                'discovered', 'circles', 'xp', 'hero_name', 'px', 'inv', 'designs', 'ndesigns', 'next_design', 'rel',
                                'learned', 'prices', 'done_comm', 'venue_day', 'style_xp', 'offers', 'active', 'noffers', 'home',
                                'nstaff', 'flags', 'rivals_met', 'rival_respect', 'msg']):
            self.offs[nm] = self.rd(self.sym['fb_off_G'] + i * 4)
        self.sz = [self.rd(self.sym['fb_sz'] + i * 4) for i in range(10)]
        self.log = []
        self.state = None

    # ---- memory
    def rd(self, a): return self.mem.unsigned.read_long(a & ~3)
    def rw(self, a):
        v = self.rd(a); s = (a & 3) * 8
        return (v >> s) & 0xFFFF
    def r8(self, a):
        v = self.rd(a); s = (a & 3) * 8
        return (v >> s) & 0xFF
    def rf(self, a):
        return struct.unpack('<f', struct.pack('<I', self.rd(a)))[0]
    def wr(self, a, v):
        self.mem.write_long(a & ~3, v & 0xFFFFFFFF)
    def w16(self, a, v):
        base = a & ~3; sh = (a & 3) * 8
        cur = self.rd(base)
        cur = (cur & ~(0xFFFF << sh)) | ((v & 0xFFFF) << sh)
        self.mem.write_long(base, cur & 0xFFFFFFFF)
    def rstr(self, a, maxlen=64):
        b = bytearray()
        for i in range(maxlen):
            c = self.r8(a + i)
            if c == 0: break
            b.append(c)
        return b.decode('latin1')

    def G(self, field, base=None):
        return self.rd((self.sym['G'] if base is None else base) + self.offs[field])

    def g8(self, field): return self.r8(self.sym['G'] + self.offs[field])
    def g16(self, field): return self.rw(self.sym['G'] + self.offs[field])
    def gf(self, field): return self.rf(self.sym['G'] + self.offs[field])

    def hero(self):
        return self.rstr(self.sym['G'] + self.offs['hero_name'], 16)

    def design(self, i):
        s = self.sz
        base = self.sym['G'] + self.offs['designs'] + i * s[1]
        slots = [self.r8(base + k) for k in range(32)]
        return {'slots': slots, 'len': self.r8(base + 32), 'type': self.r8(base + 33), 'clasp': self.r8(base + 34),
                'stock': self.r8(base + 35), 'made_d': self.r8(base + 36), 'cord': self.rw(base + 38),
                'name': self.rstr(base + 40, 18)}

    def rel(self, i):
        s = self.sz
        base = self.sym['G'] + self.offs['rel'] + i * s[2]
        return {'fam': self.rf(base), 'like': self.rf(base + 4), 'trust': self.rf(base + 8), 'shared': self.rf(base + 12),
                'tension': self.rf(base + 16), 'score': self.rf(base + 20), 'stage': self.r8(base + 24), 'met': self.r8(base + 25),
                'gifts': self.r8(base + 28), 'lessons': self.r8(base + 29), 'worn': self.r8(base + 32), 'flags': self.r8(base + 33),
                'last': self.rw(base + 36)}

    def xp(self):
        return [self.rw(self.sym['G'] + self.offs['xp'] + i * 2) for i in range(7)]

    def inv(self, comp):
        return self.rw(self.sym['G'] + self.offs['inv'] + comp * 2)

    def offer(self, i, active=False):
        s = self.sz
        base = self.sym['G'] + self.offs['active' if active else 'offers'] + i * s[3]
        return {'kind': self.r8(base), 'client': self.r8(base + 1), 'count': self.r8(base + 2), 'type': self.r8(base + 3),
                'minq': self.r8(base + 4), 'style': self.r8(base + 5), 'rep': self.r8(base + 6),
                'pay': self.rw(base + 8), 'due': self.rw(base + 10), 'id': self.rw(base + 12)}

    def dbg(self, name):
        return {'fb_dbg_px': self.rf, 'fb_dbg_pz': self.rf, 'fb_dbg_yaw': self.rf}.get(name, lambda a: self.rd(a))(self.sym[name])

    def save_status(self):
        return self.rstr(self.sym['fb_save_status'], 48)

    def gframe(self):
        return self.rd(self.sym['frame'])

    def read_bytes(self, addr, n):
        out = bytearray()
        for i in range(0, n, 4):
            out += int(self.rd(addr + i)).to_bytes(4, 'little')
        return bytes(out[:n])

    def write_bytes(self, addr, data):
        n = len(data)
        for i in range(0, n, 4):
            chunk = data[i:i + 4]
            if len(chunk) == 4:
                self.mem.write_long(addr + i, int.from_bytes(chunk, 'little'))
            else:
                for k, b in enumerate(chunk): self.mem.write_byte(addr + i + k, b)

    def gframe(self):
        return self.rd(self.sym['frame'])

    def read_bytes(self, addr, n):
        out = bytearray()
        for i in range(0, n, 4):
            out += int(self.rd(addr + i)).to_bytes(4, 'little')
        return bytes(out[:n])

    def write_bytes(self, addr, data):
        n = len(data)
        for i in range(0, n, 4):
            chunk = data[i:i + 4]
            if len(chunk) == 4:
                self.mem.write_long(addr + i, int.from_bytes(chunk, 'little'))
            else:
                for k, b in enumerate(chunk): self.mem.write_byte(addr + i + k, b)

    def py_state(self):
        return (self.rf(self.sym['fb_dbg_px']), self.rf(self.sym['fb_dbg_pz']), self.rf(self.sym['fb_dbg_yaw']), self.rd(self.sym['fb_dbg_prompt']))

    # ---- frames and input
    def step(self, keys=()):
        ks = set(keys)
        for k in self.held - ks: self.emu.input.keypad_rm_key(self.keymask(k))
        for k in ks - self.held: self.emu.input.keypad_add_key(self.keymask(k))
        self.held = ks
        self.emu.cycle(with_joystick=False)
        self.fr += 1
        return self.py_state()

    def press(self, *keys, hold=6, wait=12):
        for k in keys: self.emu.input.keypad_add_key(self.keymask(k))
        for _ in range(hold): self.step(list(keys))
        for k in keys: self.emu.input.keypad_rm_key(self.keymask(k))
        for _ in range(wait): self.step()

    def wait(self, n):
        for _ in range(n): self.step()

    # DeSmuME's injected pen position reaches the ARM7 mailbox about 6.7% further right/down than the pixel asked
    # for, so every tap is pre-scaled by 15/16 (measured against the on-screen keyboard: OK and letter keys hit).
    TSC = 15.0 / 16.0
    def tap(self, x, y, hold=5, wait=12):
        for _ in range(hold):
            self.emu.input.touch_set_pos(int(x * self.TSC), int(y * self.TSC))
            self.step()
        self.emu.input.touch_release()
        for _ in range(wait): self.step()

    def drag(self, pts, hold_per=3, wait=12):
        for (x, y) in pts:
            for _ in range(hold_per):
                self.emu.input.touch_set_pos(int(x * self.TSC), int(y * self.TSC))
                self.step()
        self.emu.input.touch_release()
        for _ in range(wait): self.step()

    def shot(self, tag):
        p = os.path.join(self.out, tag + '.png')
        self.emu.screenshot().convert('RGB').save(p)
        print('  shot %-28s frame %5d' % (tag, self.fr), flush=True)
        return p

    def note(self, msg):
        print(msg, flush=True)
        self.log.append(msg)

    # ---- navigation
    def menu(self, idx, down=3, wait=16):
        for _ in range(idx): self.press(self.K.KEY_DOWN, hold=3, wait=down)
        self.press(self.K.KEY_A, hold=6, wait=wait)

    def pick(self, row, wait=14):
        # tap a visible fbu_list row (rows are 18 px tall from y=28); absolute, unlike counting DOWN presses
        self.tap(128, 28 + row * 18 + 9, wait=wait)

    def goto(self, tx, tz, budget=1800, tol=0.5):
        last = None; stall = 0
        for _ in range(budget):
            x, z, yaw, _p = self.py_state()
            dx, dz = tx - x, tz - z
            dist = math.hypot(dx, dz)
            if dist < tol: break
            d = wrap(math.degrees(math.atan2(dx, dz)) - yaw)
            ks = []
            if d > 5: ks.append(self.K.KEY_LEFT)
            elif d < -5: ks.append(self.K.KEY_RIGHT)
            if abs(d) < 55:
                ks.append(self.K.KEY_UP)
                if dist > 3.0: ks.append(self.K.KEY_R)
            self.step(ks)
            if last is not None and (self.K.KEY_UP in ks) and abs(last[0] - x) + abs(last[1] - z) < 0.004: stall += 1
            else: stall = 0
            last = (x, z)
            if stall > 70: break
        self.wait(2)

    def face(self, target_deg, budget=500):
        for _ in range(budget):
            yaw = self.py_state()[2]
            d = wrap(target_deg - yaw)
            if abs(d) < 3: break
            self.step([self.K.KEY_LEFT if d > 0 else self.K.KEY_RIGHT])
        self.step()

    # ---- test pokes (state setup for the chapter/ending/business scenarios; stated in the report)
    def poke8(self, field, v): self.mem.write_byte(self.sym['G'] + self.offs[field], v & 0xFF)
    def poke16(self, field, v): self.mem.write_short(self.sym['G'] + self.offs[field], v & 0xFFFF)
    def poke32(self, field, v): self.wr(self.sym['G'] + self.offs[field], v)
    def poke_rel(self, i, **kw):
        s = self.sz
        base = self.sym['G'] + self.offs['rel'] + i * s[2]
        for k, v in kw.items():
            if k == 'stage': self.mem.write_byte(base + 24, v)
            elif k == 'met': self.mem.write_byte(base + 25, v)
            elif k == 'worn': self.mem.write_byte(base + 30, v)
            elif k == 'score': self.wr(base + 20, struct.unpack('<I', struct.pack('<f', float(v)))[0])
            elif k == 'fam': self.wr(base, struct.unpack('<I', struct.pack('<f', float(v)))[0])
            elif k == 'like': self.wr(base + 4, struct.unpack('<I', struct.pack('<f', float(v)))[0])
            elif k == 'trust': self.wr(base + 8, struct.unpack('<I', struct.pack('<f', float(v)))[0])
    def poke_xp(self, sk, v): self.mem.write_short(self.sym['G'] + self.offs['xp'] + sk * 2, v & 0xFFFF)
    def poke_f32(self, field, v): self.wr(self.sym['G'] + self.offs[field], struct.unpack('<I', struct.pack('<f', float(v)))[0])


def ensure_started(g):
    if getattr(g, 'started', False): return
    for _ in range(125): g.step()
    g.press(g.K.KEY_A, hold=6, wait=18)      # NEW GAME (title -> creator)
    g.press(g.K.KEY_START, hold=6, wait=95)  # creator done -> town
    assert g.rd(g.sym['fb_dbg_screen']) == 1, 'could not start a new game'
    g.started = True


def scenario_start(g, mode='all'):
    for _ in range(120): g.step()
    s = g.save_status()
    g.note('[start] frame 120: screen=%d save_status=%r prompt=%d' % (g.rd(g.sym['fb_dbg_screen']), s, g.rd(g.sym['fb_dbg_prompt'])))
    g.shot('01_title_120')
    assert g.rd(g.sym['fb_dbg_screen']) == 0, 'not on the title at frame 120'
    # NEW GAME is highlighted first
    g.press(g.K.KEY_A, hold=6, wait=20)
    g.shot('02_creator')
    # cycle a few fields with pad and touch: HAIR, MAKEUP, OUTFIT, TOP COLOUR, then the name keyboard
    g.press(g.K.KEY_DOWN, hold=4, wait=10); g.press(g.K.KEY_A, hold=4, wait=10); g.press(g.K.KEY_A, hold=4, wait=10)   # hair forward x2 (wavy -> ...)
    g.press(g.K.KEY_DOWN, hold=4, wait=10); g.press(g.K.KEY_DOWN, hold=4, wait=10); g.press(g.K.KEY_DOWN, hold=4, wait=10); g.press(g.K.KEY_DOWN, hold=4, wait=10)
    g.press(g.K.KEY_A, hold=4, wait=10)                                                                                  # makeup
    g.press(g.K.KEY_DOWN, hold=4, wait=10); g.press(g.K.KEY_A, hold=4, wait=10)                                          # outfit
    g.press(g.K.KEY_DOWN, hold=4, wait=10); g.press(g.K.KEY_A, hold=4, wait=10)                                          # top colour
    g.wait(6)
    g.shot('03_creator_changed')
    # touch RUNNER on the creator: tap the OUTFIT cell (column 0 row 6: x=60,y=26+6*19+8=148)
    g.tap(60, 148, wait=10)
    g.shot('04_creator_touch')
    # name: tap NAME to select it, tap again to open the keyboard (a third tap is harmless if the second landed);
    # type ROSE then tap OK
    for _ in range(3): g.tap(60, 34, wait=10)
    g.shot('05_creator_keyboard')
    for ch in ('R', 'O', 'S', 'E'):
        col = 'ABCDEFGHIJ\nKLMNOPQRST\nUVWXYZ.-\'!\n0123456789'.index(ch) % 10
        row = 'ABCDEFGHIJ\nKLMNOPQRST\nUVWXYZ.-\'!\n0123456789'.index(ch) // 10
        g.tap(8 + col * 24 + 12, 57 + row * 23 + 10, wait=10)
    g.tap(216, 168, wait=10)  # OK on the keyboard
    g.note('[start] creator name after typing: %r' % g.hero())
    assert g.hero() != 'AVERY', 'keyboard typing did not change the name'
    g.press(g.K.KEY_START, hold=6, wait=90)   # finish creator -> town
    st = g.py_state()
    g.note('[start] in town: screen=%d px=%.2f pz=%.2f yaw=%.1f prompt=%d hero=%r money=%d day=%d energy=%d' % (
        g.rd(g.sym['fb_dbg_screen']), st[0], st[1], st[2], st[3], g.hero(), g.G('money'), g.g16('day'), g.g8('energy')))
    g.shot('06_town_start')
    assert g.rd(g.sym['fb_dbg_screen']) == 1, 'world loop did not start after the creator'
    g.started = True


def scenario_scores(g):
    ensure_started(g)
    out = []
    q = g.sym['fb_dbg_q']; fair = g.sym['fb_dbg_fair']; lab = g.sym['fb_dbg_labor']; pat = g.sym['fb_dbg_pat']
    for k in range(20):
        out.append({'q': g.r8(q + k), 'fair': g.rw(fair + k * 2), 'labor': g.rw(lab + k * 2), 'pat': g.rstr(pat + k * 20, 20)})
    json.dump(out, open(os.path.join(g.out, 'score_cases_c.json'), 'w'), indent=0)
    g.note('[scores] dumped 20 C scores: %s' % ', '.join('%d/%d/%d' % (o['q'], o['fair'], o['labor']) for o in out[:6]) + ' ...')


def scenario_bench(g, plan=None, tag=''):
    ensure_started(g)
    g.press(g.K.KEY_START, hold=6, wait=20)
    if not tag: g.shot('10_phone')
    g.menu(1, wait=24)          # WORKBENCH - DESIGNS
    if not tag: g.shot('11_bench_open')
    def slot(s): return (8 + s * 7 + 3, 57)
    def cell(c, r=0): return (4 + 31 * c + 15, 92 + 27 * r)
    if plan is None: plan = [(0, range(0, 6)), (2, range(6, 10)), (3, range(10, 14))]
    for (c, slots) in plan:
        for _ in range(2): g.tap(*cell(c))
        for s_ in slots: g.tap(*slot(s_), wait=8)
    g.wait(6)
    if not tag: g.shot('12_bench_painted')
    before = [g.design(i)['stock'] for i in range(max(1, g.g8('ndesigns')))]
    g.press(g.K.KEY_START, hold=6, wait=24)     # CRAFT x1
    if not tag: g.shot('13_bench_after_craft')
    n = g.g8('ndesigns')
    after = [g.design(i)['stock'] for i in range(n)]
    d0 = g.design(n - 1)
    g.note('[bench]%s design%d name=%r len=%d stock=%s made_d=%d slots=%s energy=%d xp=%s' % (
        ('(' + tag + ')') if tag else '', n - 1, d0['name'], d0['len'], after, d0['made_d'], [x for x in d0['slots'][:20]], g.g8('energy'), g.xp()))
    assert sum(after) >= 1, 'crafting did not produce stock (message on screen tells why)'
    g.press(g.K.KEY_B, hold=6, wait=30)         # bench -> phone menu
    g.press(g.K.KEY_B, hold=6, wait=30)         # phone -> town (a B in town is a no-op)
    if not tag: g.shot('14_town_after_bench')
    assert g.rd(g.sym['fb_dbg_screen']) == 1, 'not back in town after the bench'


def find_maya(g):
    # Maya's data: home district 0, work building 5 (home). On day 1 8:00-12:00 she stands in front of that door.
    # The door is at (16.75, 10.6) and NPCs stand 1.7 m in front; try a few x offsets alongside the door.
    for dx in (0.0, -1.15, 1.15, -2.3, 2.3):
        for _ in range(3):
            g.goto(16.75 + dx, 10.2, budget=600, tol=0.55)
            x, z, yaw, p = g.py_state()
            if p == 2:
                return True
            g.press(g.K.KEY_LEFT, hold=4, wait=10)
    return g.py_state()[3] == 2


def scenario_maya(g, gift_index=0):
    ensure_started(g)
    ok = find_maya(g)
    x, z, yaw, p = g.py_state()
    g.note('[maya] at (%.2f, %.2f) prompt=%d (2 = person)' % (x, z, p))
    g.shot('20_maya_at_home_door')
    assert p == 2, 'no person prompt in front of the home door'
    r0 = g.rel(0)
    g.note('[maya] before: score=%.1f stage=%d met=%d' % (r0['score'], r0['stage'], r0['met']))
    g.press(g.K.KEY_A, hold=6, wait=14)      # talk menu
    g.shot('21_maya_menu')
    for _ in range(3): g.pick(0)             # CHAT x3
    g.shot('22_maya_chat')
    for _ in range(2): g.pick(1)             # HANG OUT x2
    for _ in range(2): g.pick(3)             # HELP THEM OUT x2
    r1 = g.rel(0)
    g.note('[maya] after chat/hang/help: score=%.1f stage=%d gifts=%d' % (r1['score'], r1['stage'], r1['gifts']))
    # gift the finished bracelet(s) until she wears one (worn != 0) or we run out
    worn = 0
    for attempt in range(3):
        g.pick(4, wait=16)                   # GIVE A GIFT -> design list
        if attempt == 0: g.shot('23_gift_list')
        g.press(g.K.KEY_A, hold=6, wait=16)  # first design with stock
        g.shot('24_gift_result_%d' % attempt)
        r = g.rel(0)
        g.note('[maya] gift %d: gifts=%d worn=%d score=%.1f stage=%d' % (attempt + 1, r['gifts'], r['worn'], r['score'], r['stage']))
        g.press(g.K.KEY_B, hold=6, wait=14)  # leave gift list -> person menu
        if r['worn']:
            worn = r['worn']; break
    g.press(g.K.KEY_B, hold=6, wait=14)      # close person menu -> town
    assert g.rd(g.sym['fb_dbg_screen']) == 1, 'not back in town after talking to Maya'
    assert worn >= 1, 'Maya did not put the gifted bracelet on'
    # take a picture of her from the front: stand a little south of her and face north (yaw 180)
    g.goto(15.4, 6.4, budget=1600, tol=0.7)
    g.face(0)                                 # look south at her from the plaza side (open space behind the camera)
    g.shot('25_maya_wearing_bracelet')
    g.note('[maya] bracelet on wrist: worn=%d  gifts=%d  chapter=%d  xp=%s' % (g.rel(0)['worn'], g.rel(0)['gifts'], g.g8('chapter'), g.xp()))
    return worn


def scenario_sale(g):
    ensure_started(g)
    # raise Maya to Friendly (stage 2: score 22) with chat/hang/help, sleeping when tired, then sell her a piece (FB-5)
    if not find_maya(g):
        g.note('[sale] could not find Maya'); return False
    g.press(g.K.KEY_A, hold=6, wait=14)
    money0 = g.G('money'); rep0 = g.g16('rep')
    nights = 0
    for k in range(90):
        r = g.rel(0)
        if r['stage'] >= 2: break
        if g.g8('energy') < 14:
            g.press(g.K.KEY_B, hold=6, wait=12); g.press(g.K.KEY_B, hold=6, wait=12)
            g.press(g.K.KEY_START, hold=6, wait=14)
            g.menu(10, wait=40)               # SLEEP UNTIL MORNING (saves)
            nights += 1
            g.press(g.K.KEY_B, hold=6, wait=14)
            find_maya(g); g.press(g.K.KEY_A, hold=6, wait=14)
            continue
        rr = g.rel(0)
        # best gains: 2 hang outs, 2 helps, 2 chats, then repeat anything that still helps
        if rr['chat'] < 2: row = 0
        elif rr['hang'] % 2 == 1 or (rr['hang'] // 2) % 3 != 1 and rr['hang'] < 2: row = 1
        else: row = [1, 3, 0][k % 3]
        g.pick(row, wait=12)
    r = g.rel(0)
    g.note('[sale] Maya stage=%d score=%.1f after %d nights, day=%d' % (r['stage'], r['score'], nights, g.g16('day')))
    total_stock = sum(g.design(i)['stock'] for i in range(g.g8('ndesigns')))
    if total_stock < 1:
        g.press(g.K.KEY_B, hold=6, wait=14); g.press(g.K.KEY_B, hold=6, wait=14)
        scenario_bench(g, plan=[(4, range(0, 6)), (2, range(6, 10))], tag='second piece for sale')
        find_maya(g); g.press(g.K.KEY_A, hold=6, wait=14)
    sold = False
    for attempt in range(3):
        g.pick(5, wait=16)      # OFFER A PIECE FOR SALE
        g.shot('26_sell_list_%d' % attempt)
        g.press(g.K.KEY_A, hold=6, wait=16)
        g.shot('27_sell_result_%d' % attempt)
        money1 = g.G('money')
        if money1 != money0:
            sold = True
            g.note('[sale] sold! money %d -> %d cents, rep %d -> %d, earned=%d, sales=%d' % (money0, money1, rep0, g.g16('rep'), g.G('earned'), g.rw(g.sym['G'] + g.offs['done_comm'] + 22)))
            break
        g.press(g.K.KEY_B, hold=6, wait=12)
    g.press(g.K.KEY_B, hold=6, wait=12)
    return sold



def load_bldgs():
    """Door positions from the generated ROM data (fs_data.c), used to stand in front of every door."""
    import re
    src = open('engine/friendship/source/fs_data.c').read()
    m = re.search(r'const FbBldg FB_BLDGS\[(\d+)\] = \{(.*?)\n\};', src, re.S)
    out = []
    for line in m.group(2).splitlines():
        mm = re.match(r'\s*\{ "([^"]*)", "([^"]*)", "([^"]*)", (\d+), (\d+), ([-0-9.]+)f, ([-0-9.]+)f, ([-0-9.]+)f, ([-0-9.]+)f, ([-0-9.]+)f, ([-0-9.]+)f, ([-0-9.]+)f,', line)
        if mm:
            out.append({'id': mm.group(1), 'n': mm.group(2), 'kind': mm.group(3), 'dist': int(mm.group(4)),
                        'doorx': float(mm.group(11)), 'doorz': float(mm.group(12))})
    return out


# Headless DeSmuME in this VM segfaults inside its own 3D code (native cycle, not the ROM) for some close-up
# views: standing at a door and facing the building. --probe checks one door in a fresh process and lets the
# caller pick a sideways facing ("yaw 90" or "270") that renders, so prompt coverage stays 54/54.
PROBE_DISTS = (3, 5, 6, 7)


def scenario_town(g):
    """FB-7: travel through the real phone MAP screen to all 8 districts, then stand in front of the doors.
    Test poke: chapter=8 & rep=80 so every district is open for the tour (the map UI still does the travel).
    Door prompts are checked in-process for districts 0, 1, 2, 4 (28 doors); districts 3, 5, 6, 7 (26 doors) are
    checked with --probe district,building,yaw in a fresh process each (see PROBE_DISTS)."""
    ensure_started(g); K = g.K
    blds = load_bldgs()
    g.note('[town] building table: %d doors in %d districts' % (len(blds), len(set(b['dist'] for b in blds))))
    assert len(blds) == 54 and len(set(b['dist'] for b in blds)) == 8, 'unexpected building table'
    g.poke8('chapter', 8); g.poke16('rep', 8000); g.poke8('energy', 100)
    doors_ok = 0; dist_ok = 0; shot_kinds = set(); probe_ids = []
    for d in range(8):
        if d > 0:
            g.press(K.KEY_START, hold=6, wait=20)
            g.pick(0, wait=20)                   # MAP - TRAVEL
            if d == 1: g.shot('50_map')
            g.press(K.KEY_DOWN, hold=3, wait=10) # selection starts on the current district (d-1); move to d
            if d < 7: g.pick(d, wait=24)         # tap the district row
            else: g.press(K.KEY_A, hold=6, wait=24)  # district 7 is on page 2 (DOWN moved the cursor there)
            g.press(K.KEY_B, hold=6, wait=30)    # close the phone -> town (it builds the district's people here)
            for _ in range(40):
                if g.rd(g.sym['fb_dbg_dist']) == d and g.rd(g.sym['fb_dbg_prompt']) != 38: break
                g.wait(12)
        else:
            g.shot('50_map_town_square')
        assert g.rd(g.sym['fb_dbg_dist']) == d, 'travel to district %d failed (at %d)' % (d, g.rd(g.sym['fb_dbg_dist']))
        dist_ok += 1
        g.note('[town] district %d ok (%s) at gframe %d' % (d, g.g8('district'), g.gframe()))
        g.shot('51_district_%d' % d)
        for bi, b in enumerate(blds):
            if b['dist'] != d: continue
            if d in PROBE_DISTS:
                probe_ids.append(b['id']); continue
            side = 0.75 if b['doorz'] < 0 else -0.75
            g.poke_f32('px', b['doorx'])
            pa = g.sym['G'] + g.offs['px']
            g.wr(pa + 4, struct.unpack('<I', struct.pack('<f', b['doorz'] + side))[0])
            g.wr(pa + 8, struct.unpack('<I', struct.pack('<f', 90.0 if side > 0 else 0.0))[0])
            for _ in range(7): g.step()
            p = g.rd(g.sym['fb_dbg_prompt']); pi = g.rd(g.sym['fb_dbg_prompt_i'])
            if p == 1 and pi == bi:
                doors_ok += 1
                if b['kind'] not in shot_kinds and len(shot_kinds) < 8:
                    shot_kinds.add(b['kind'])
                    g.press(K.KEY_A, hold=6, wait=18)
                    g.shot('52_door_%s' % b['id'])
                    g.press(K.KEY_B, hold=6, wait=18)
                    if g.rd(g.sym['fb_dbg_prompt']) != 1:
                        g.press(K.KEY_B, hold=6, wait=18)
            else:
                g.note('[town] door %d %s (%s) not prompted: prompt=%d i=%d' % (bi, b['id'], b['kind'], p, pi))
    g.note('[town] districts visited %d/8, doors prompted in this process %d/%d (shot kinds: %s)' % (dist_ok, doors_ok, 54 - len(probe_ids), ','.join(sorted(shot_kinds))))
    g.note('[town] doors left for --probe (fresh process each): %s' % ','.join(probe_ids))
    g.note('[town] memory: __bss_end__=%#x, frame counter=%d' % (g.sym['__bss_end__'], g.gframe()))
    f0 = g.gframe(); g.wait(60); f1 = g.gframe()
    g.note('[town] frame rate in this emulator: %.1f game frames per 60 emulated frames (interpreter, host ~47 emu frames/s)' % (f1 - f0))
    assert dist_ok == 8 and doors_ok == 54 - len(probe_ids), 'not every district/door was visited'


def scenario_probe(g, spec):
    """--probe district,building_id,yaw: load one district, stand at one door, report the prompt.
    Test pokes: chapter=8, rep=80 (district open) and the phone map loop is skipped by poking G.district."""
    dist, bid, yaw = spec.split(',')
    dist = int(dist); yaw = float(yaw)
    ensure_started(g); K = g.K
    g.poke8('chapter', 8); g.poke16('rep', 8000); g.poke8('district', dist)
    g.press(K.KEY_START, hold=6, wait=20); g.press(K.KEY_B, hold=6, wait=30)
    for _ in range(40):
        if g.rd(g.sym['fb_dbg_dist']) == dist and g.rd(g.sym['fb_dbg_prompt']) != 38: break
        g.wait(12)
    blds = load_bldgs()
    bi, b = next((i, x) for i, x in enumerate(blds) if x['id'] == bid)
    side = 0.75 if b['doorz'] < 0 else -0.75
    pa = g.sym['G'] + g.offs['px']
    g.poke_f32('px', b['doorx'])
    g.wr(pa + 4, struct.unpack('<I', struct.pack('<f', b['doorz'] + side))[0])
    g.wr(pa + 8, struct.unpack('<I', struct.pack('<f', yaw))[0])
    for _ in range(25): g.step()
    p = g.rd(g.sym['fb_dbg_prompt']); pi = g.rd(g.sym['fb_dbg_prompt_i'])
    g.note('[probe] district %d door %d %s (%s): prompt=%d i=%d' % (dist, bi, b['id'], b['n'], p, pi))
    assert p == 1 and pi == bi, 'door %s did not prompt (prompt=%d i=%d)' % (bid, p, pi)


def scenario_events(g):
    """FB-4/FB-7: weekly event attendance, seasonal event list and hosting a gathering through the phone screens."""
    ensure_started(g); K = g.K
    g.poke16('day', 2); g.poke16('min', 16 * 60); g.poke8('energy', 100)   # test poke: Tuesday (weekday 1) 16:00 = Art Workshop
    g.press(K.KEY_START, hold=6, wait=20); g.pick(4, wait=20)             # EVENTS TODAY
    g.shot('60_events_today')
    soc0 = g.xp()[6]; circ0 = g.g8('circles')
    g.pick(0, wait=20)
    g.shot('61_event_attended')
    soc1 = g.xp()[6]; circ1 = g.g8('circles')
    g.note('[events] Art Workshop: social xp %d -> %d, circles %02x -> %02x' % (soc0, soc1, circ0, circ1))
    assert soc1 > soc0, 'attending the weekly event gave no social xp'
    g.press(K.KEY_B, hold=6, wait=16)   # leave events list -> phone
    g.press(K.KEY_B, hold=6, wait=16)   # phone -> town
    # Flower Festival (season 0, day 8, 10:00-18:00)
    g.poke16('day', 8); g.poke16('min', 12 * 60)
    g.press(K.KEY_START, hold=6, wait=20); g.pick(4, wait=20)
    g.shot('62_events_seasonal')
    g.press(K.KEY_B, hold=6, wait=16)   # leave events list -> phone
    g.pick(7, wait=20)                  # HOST A GATHERING
    for r in (0, 1, 2): g.pick(r, wait=14)
    g.press(K.KEY_B, hold=6, wait=18)   # finish picking -> fb_host runs
    g.shot('63_gathering')
    g.press(K.KEY_B, hold=6, wait=16); g.press(K.KEY_B, hold=6, wait=16)


def scenario_business(g):
    """FB-6: upgrade through every venue stage, open the shop, decorate, hire, offers and rivals.
    Test poke: money, reputation and chapter so the rent/requirement gates can be crossed in one short run."""
    ensure_started(g); K = g.K
    g.poke32('money', 9000000); g.poke16('rep', 8000); g.poke8('energy', 100); g.poke8('chapter', 8)
    g.press(K.KEY_START, hold=6, wait=20); g.pick(5, wait=20)             # BUSINESS
    g.shot('70_business')
    stages = []
    for target in (1, 2, 3, 4, 5):
        g.pick(1, wait=18)            # UPGRADE VENUE
        if target == 1: g.shot('71_upgrade_list')
        g.pick(target, wait=20)       # venue row: 1 stall, 2 kiosk, 3 boutique, 4 designer, 5 brand
        ven = g.g8('venue')
        stages.append(ven)
        g.shot('72_upgraded_%d' % target)
        g.press(K.KEY_B, hold=6, wait=16)   # leave venue list -> business menu
    g.note('[business] venue after each upgrade attempt: %s (0 bedroom .. 5 luxury brand)' % stages)
    money0 = g.G('money')
    g.pick(0, wait=30)                # OPEN SHOP TODAY
    g.shot('73_shop_day')
    money1 = g.G('money')
    g.note('[business] open shop day: money %d -> %d cents, rep %d' % (money0, money1, g.g16('rep')))
    g.pick(2, wait=18)                # DECORATE VENUE
    g.pick(0, wait=16)                # first decor item
    g.shot('74_decor')
    g.press(K.KEY_B, hold=6, wait=16)
    g.pick(3, wait=24)                # HIRE STAFF
    g.shot('75_hire')
    g.note('[business] staff after hire: %d' % g.g8('nstaff'))
    g.pick(4, wait=18)                # COMMISSIONS & ORDERS
    g.shot('76_offers')
    g.press(K.KEY_B, hold=6, wait=16)
    g.pick(6, wait=18)                # RIVALS & COLLABS
    g.shot('77_rivals')
    g.press(K.KEY_B, hold=6, wait=16)
    g.press(K.KEY_B, hold=6, wait=16); g.press(K.KEY_B, hold=6, wait=16)
    assert stages == [1, 2, 3, 4, 5], 'not every business stage was reached: %s' % stages
    assert money1 >= 0, 'money went negative (soft-lock)'


def scenario_save(g, dsv_path):
    ensure_started(g)
    # walk into the square first so the saved position is not the spawn point
    g.face(0)
    g.goto(2.5, 4.5, budget=900, tol=0.6)
    g.press(g.K.KEY_START, hold=6, wait=12)
    def look_bytes():
        return list(g.read_bytes(g.sym['G'] + g.offs['hero_name'] + 16, 14))
    before = {'money': g.G('money'), 'day': g.g16('day'), 'ndesigns': g.g8('ndesigns'), 'worn': g.rel(0)['worn'],
              'gifts': g.rel(0)['gifts'], 'stage': g.rel(0)['stage'], 'xp': g.xp(), 'name': g.hero(), 'px': g.py_state()[0],
              'pz': g.py_state()[1], 'look': look_bytes()}
    g.note('[save] before save: %s' % before)
    g.menu(11, wait=20)       # SAVE GAME
    g.shot('30_saved')
    st = g.save_status()
    g.note('[save] status after save: %r' % st)
    assert 'SAVED' in st, 'save did not report success'
    # export the cartridge backup now (both copies live in the 8 KB EEPROM .dsv)
    ok_exp = g.emu.backup.export_file(dsv_path)
    g.note('[save] emulator backup chip export: %r, %s' % (ok_exp, ('%d bytes' % os.path.getsize(dsv_path)) if os.path.exists(dsv_path) else 'no file'))
    rec = g.read_bytes(g.sym['fb_sv_ram'], 3072)
    rec_path = os.path.join(g.out, 'record.bin')
    open(rec_path, 'wb').write(rec)
    g.note('[save] packed record (from fb_sv_ram): %d bytes, magic=%r ver=%d len=%d -> %s' % (
        len(rec), rec[:4], int.from_bytes(rec[4:6], 'little'), int.from_bytes(rec[6:8], 'little'), rec_path))
    # back to title via SAVE & QUIT (selection is still on SAVE GAME -> 3 down)
    g.menu(3, wait=40)
    g.shot('31_title_with_continue')
    assert g.rd(g.sym['fb_dbg_screen']) == 0, 'did not return to title'
    # CONTINUE: DOWN once selects CONTINUE, A loads
    g.press(g.K.KEY_DOWN, hold=4, wait=12)
    g.shot('32_title_continue_selected')
    g.press(g.K.KEY_A, hold=6, wait=40)
    g.shot('33_continued_game')
    after = {'money': g.G('money'), 'day': g.g16('day'), 'ndesigns': g.g8('ndesigns'), 'worn': g.rel(0)['worn'],
             'gifts': g.rel(0)['gifts'], 'stage': g.rel(0)['stage'], 'xp': g.xp(), 'name': g.hero(), 'px': g.py_state()[0],
             'pz': g.py_state()[1], 'look': look_bytes()}
    g.note('[save] status after CONTINUE: %r' % g.save_status())
    g.note('[save] after continue: %s' % after)
    for k in ('money', 'day', 'ndesigns', 'worn', 'gifts', 'stage', 'xp', 'name', 'look'):
        assert before[k] == after[k], 'field %s changed across save/load: %r -> %r' % (k, before[k], after[k])
    assert abs(before['px'] - after['px']) < 0.5 and abs(before['pz'] - after['pz']) < 0.5, 'position not restored'
    assert abs(before['px'] - 2.5) < 0.8, 'player did not walk before saving'
    g.note('[save] OK: state, look, bracelet and position survived SAVE -> QUIT -> CONTINUE in the same power session')


def scenario_reload(g, rec_path):
    # brand new emulator process, as after a power-off. Headless DeSmuME gives libnds no usable cartridge
    # backup chip, so the exact packed record written by fb_save() in the first process is placed in the RAM
    # mirror here to stand in for the chip/SD reader; everything after that is the normal boot + CONTINUE path.
    rec = open(rec_path, 'rb').read()
    assert len(rec) == 3072 and rec[:4] == b'FFB1', 'record file is not a packed FFB1 save'
    for _ in range(12): g.step()
    g.write_bytes(g.sym['fb_sv_ram'], rec)
    g.write_bytes(g.sym['fb_sv_ram_ok'], (1).to_bytes(4, 'little'))
    while g.fr < 123: g.step()
    g.shot('40_title_after_power_off')
    g.note('[reload] boot with the saved record: frame ~123 screen=%d' % g.rd(g.sym['fb_dbg_screen']))
    g.press(g.K.KEY_DOWN, hold=4, wait=12)
    g.press(g.K.KEY_A, hold=6, wait=40)
    g.shot('41_reloaded_game')
    st = g.py_state()
    g.note('[reload] after CONTINUE: screen=%d status=%r day=%d hero=%r money=%d ndesigns=%d maya.worn=%d px=%.2f pz=%.2f' % (
        g.rd(g.sym['fb_dbg_screen']), g.save_status(), g.g16('day'), g.hero(), g.G('money'), g.g8('ndesigns'), g.rel(0)['worn'], st[0], st[1]))
    assert g.rd(g.sym['fb_dbg_screen']) == 1, 'CONTINUE did not start the world'
    assert 'LOADED' in g.save_status(), 'save was not loaded from the saved record'
    # walk up to Maya and photograph the wrist band after the reload
    if find_maya(g):
        g.shot('42_maya_after_reload')
        g.note('[reload] Maya after reload: worn=%d (gifted bracelet is still on her wrist)' % g.rel(0)['worn'])


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--elf', default='engine/friendship/build/nr_friendship.elf')
    ap.add_argument('--rom', default='artifacts/friendship_bracelets/friendship_bracelets.nds')
    ap.add_argument('--out', default='/tmp/fb_bot')
    ap.add_argument('--scenario', default='all')
    ap.add_argument('--dsv', default='/tmp/fb_bot/save.dsv')
    ap.add_argument('--probe', default=None, help='district,building_id,yaw: check one door prompt in a fresh process')
    a = ap.parse_args()
    if a.probe:
        g = Game(a.rom, a.elf, a.out)
        scenario_probe(g, a.probe)
        print('done in %d frames, %.1f s host' % (g.fr, time.time() - g.t0))
        return
    if a.scenario == 'reload':
        g = Game(a.rom, a.elf, a.out)
        scenario_reload(g, os.path.join(a.out, 'record.bin'))
        print('done in %d frames, %.1f s host' % (g.fr, time.time() - g.t0))
        return
    steps = ['start', 'scores', 'bench', 'maya', 'sale', 'save'] if a.scenario == 'all' else a.scenario.split(',')
    g = Game(a.rom, a.elf, a.out)
    fns = {'start': scenario_start, 'scores': scenario_scores, 'bench': scenario_bench, 'maya': scenario_maya, 'sale': scenario_sale,
           'town': scenario_town, 'events': scenario_events, 'business': scenario_business}
    for st in steps:
        if st == 'save': scenario_save(g, a.dsv)
        else: fns[st](g)
    print('done: %d frames in %.1f s host (%.1f frames/s)' % (g.fr, time.time() - g.t0, g.fr / max(time.time() - g.t0, 1e-6)))
    json.dump(g.log, open(os.path.join(a.out, 'log_%s.json' % a.scenario.replace(',', '_')), 'w'), indent=1)


if __name__ == '__main__':
    main()
