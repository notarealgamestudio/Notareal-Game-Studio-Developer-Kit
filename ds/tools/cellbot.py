#!/usr/bin/env python3
"""Real-emulator bot for Stage I (the open sea: taps the touch screen at world target - camera). Reads game RAM (by nm symbol), steers with emulated stylus taps, presses A on cards,
builds the cell in the workshop by tapping buttons. usage: cellbot.py rom elf cycles [shots] [--nofight] [--weak]"""
import os, sys, struct, subprocess
os.environ.setdefault('SDL_VIDEODRIVER','dummy'); os.environ.setdefault('SDL_AUDIODRIVER','dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask
rom, elf, cycles = sys.argv[1], sys.argv[2], int(sys.argv[3])
shots = set(int(x) for x in sys.argv[4].split(',')) if len(sys.argv) > 4 and sys.argv[4] and not sys.argv[4].startswith('--') else set()
WEAK = '--weak' in sys.argv
sym = {}
for l in subprocess.check_output(['nm', elf]).decode().split('\n'):
    p = l.split()
    if len(p) == 3: sym[p[2]] = int(p[0], 16)
emu = DeSmuME(); emu.open(rom); emu.volume_set(0)
def rd(n): return struct.unpack('<i', bytes(emu.memory.unsigned[sym[n]:sym[n]+4]))[0]
f_now = [0]
FP = [None, -999]
def flee_point(px, py, threats):
    global FP
    if FP[0] and f_now[0] - FP[1] < 90 and abs(FP[0][0]-px)+abs(FP[0][1]-py) > 14: return FP[0]
    best, bs = (px, py), -1e9
    for gx in range(24, 1000, 40):
        for gy in range(24, 744, 40):
            s = min(abs(gx-t['x'])+abs(gy-t['y']) for t in threats) - 0.35*(abs(gx-px)+abs(gy-py))
            if s > bs: bs, best = s, (gx, gy)
    FP[0], FP[1] = best, f_now[0]
    return best
def objs(n, cnt):
    raw = bytes(emu.memory.unsigned[sym[n]:sym[n]+48*cnt]); out = []
    for i in range(cnt):
        x, y, vx, vy, r, hp, mhp, cd, on, rt, fl, kind = struct.unpack_from('<12i', raw, i*48); out.append(dict(x=x,y=y,r=r,hp=hp,on=on))
    return out
VENTS = {4: [(160,280),(480,480),(800,320),(480,600)], 5: [(280,320),(760,560)]}   # cellcamp.h positions x4 (the sea is 1024x768)
WANT = [3, 4, 8, 9, 6, 5]      # jaw shell toxin shock eyespot spikes
UNL = [0,0,0,0,1,2,1,2,3,4,0]
have = {0, 2}                  # default build: flagellum, filter
worked = set()
SHOT=set(); SHOT2=set(); log = []; last = None; frame = 0; keyhold = 0; touching = False; kelp_wait = 0
def key(k, on):
    (emu.input.keypad_add_key if on else emu.input.keypad_rm_key)(keymask(k))
def tap(x, y): emu.input.touch_set_pos(x, y)
def rel(): emu.input.touch_release()
state_t = 0
for f in range(cycles):
    emu.cycle(with_joystick=False)
    if f in shots: emu.screenshot().convert('RGB').save(f'/tmp/cb_{f:06d}.png')
    if f % 2: continue
    f_now[0] = f
    mode = rd('cmode'); lev = rd('clevel'); hp = rd('chp'); mut = rd('cmut')
    snap = (mode, lev, rd('cresult'), rd('cdeaths'))
    if snap != last:
        pass
        print(f, 'cen', rd('cen'), 'mode', mode, 'level', lev, 'res', snap[2], 'deaths', snap[3], 'mut', mut, 'dna', rd('cdna'), 'hp', hp); last = snap
    if mode in (1,4) and mode not in SHOT2 and (lev>=2 or mode==4):
        SHOT2.add(mode)
        for _ in range(6): emu.cycle(with_joystick=False)
        emu.screenshot().convert('RGB').save(f'/tmp/mode{mode}.png')
    if mode == 4:
        print('ENDING reached at cycle', f, 'dna', rd('cdna'), 'deaths', rd('cdeaths'))
        if '--stage2' in sys.argv:   # tap CONTINUE: STAGE II and show what boots
            for _ in range(30): emu.cycle(with_joystick=False)
            tap(128, 129)
            for _ in range(6): emu.cycle(with_joystick=False)
            rel()
            for _ in range(240): emu.cycle(with_joystick=False)
            emu.screenshot().convert('RGB').save('/tmp/stage2.png'); print('stage II screenshot /tmp/stage2.png, spore_on', rd('spore_on'))
        break
    # key A pulse for cards/results
    if keyhold: keyhold -= 1; 
    if keyhold == 0: key(Keys.KEY_A, False)
    if mode == 0 and hp == 0:
        if f % 40 == 0: key(Keys.KEY_A, True); keyhold = 3
        continue
    if mode in (2, 3):
        rel(); touching = False
        if f % 40 == 0: key(Keys.KEY_A, True); keyhold = 3
        continue
    if mode == 1:
        if (lev, 'w') not in worked or state_t > 0:
            pass
        if (lev, 'w') not in worked:
            for p in WANT:
                if UNL[p] <= lev and p not in have and len(have) < 8 and not WEAK:
                    # tap the button, two emu frames apart
                    tap(2 + (p % 2) * 126 + 60, 30 + (p // 2) * 22 + 10)
                    for _ in range(4): emu.cycle(with_joystick=False)
                    rel()
                    for _ in range(4): emu.cycle(with_joystick=False)
                    have.add(p)
            worked.add((lev, 'w'))
            tap(30, 181)
            for _ in range(4): emu.cycle(with_joystick=False)
            rel()
            for _ in range(4): emu.cycle(with_joystick=False)
        continue
    # ---- pool
    px, py = rd('cpx'), rd('cpy')
    if rd('ct') in range(300, 304) and lev not in SHOT: SHOT.add(lev); emu.screenshot().convert('RGB').save(f'/tmp/lv{lev}.png')
    nplant, nprey, npred = rd('cnplant'), rd('cnprey'), rd('cnpred')
    plants = [o for o in objs('cplant', 64)[:nplant] if o['on']]
    prey = [o for o in objs('cprey', 24)[:nprey] if o['on']]
    preds = [o for o in objs('cpred', 12)[:npred] if o['on']]
    meat = [o for o in objs('cmeat', 24) if o['on']] if 3 in have else []
    toks = [o for o in objs('ctok', 3) if o['on']]
    camx, camy = rd('camx'), rd('camy')
    d = lambda o: abs(o['x']-px) + abs(o['y']-py)
    vents = VENTS.get(lev, [])
    safe = lambda o: all((o['x']-vx)**2 + (o['y']-vy)**2 > 34*34 for vx, vy in vents)
    tx, ty = px, py; fire = False
    threats = sorted(preds, key=d)
    boss = [o for o in preds if o['r'] >= 18]
    near = threats[0] if threats else None
    if lev == 5 and boss and not WEAK:
        b = boss[0]; db = d(b)
        if db < 34 and (f // 2) % 140 < 90:   # kite: run when it is close
            tx, ty = flee_point(px, py, boss); fire = db < 60
        elif db < 90: tx, ty = b['x'], b['y']; fire = db < 80
        else: tx, ty = b['x'], b['y']
        if db < 56: fire = True
    else:
        if near and d(near) < 50 and not WEAK and (8 in have or 9 in have):
            fire = True
            if d(near) < 22: tx, ty = flee_point(px, py, threats)
            else: tx, ty = near['x'], near['y']
        elif near and d(near) < (24 if lev == 0 else 80):
            tx, ty = flee_point(px, py, threats)
        else:
            cand = [o for o in prey if d(o) < 90 and safe(o)] if 3 in have else []
            tk = [o for o in toks if d(o) < 360]
            tgt = min(cand, key=d) if cand else None
            if tgt is None:
                food = plants + meat
                c2 = [o for o in food if safe(o) and all(abs(o['x']-t['x'])+abs(o['y']-t['y']) > 80 for t in preds)] or [o for o in food if safe(o)] or food
                tgt = min(c2, key=d) if c2 else None
            if tk and (tgt is None or d(min(tk, key=d)) < 200): tgt = min(tk, key=d)
            if tgt: tx, ty = tgt['x'], tgt['y']; fire = bool(cand)
            # vent escape
    if os.environ.get('DBG') and f % 100 == 0: print('  dbg', f, 'hp', hp, 'cen', rd('cen') if 'cen' in sym else '', 'mut', mut, 'pos', px, py, 'preds', [(o['x'],o['y'],d(o)) for o in preds], 'nplants', len(plants), 'tgt', (tx,ty))
    sx = max(4, min(251, tx - camx)); sy = max(12, min(160, ty - camy))
    tap(sx, sy); touching = True
    key(Keys.KEY_B, fire)
print('final: mode', rd('cmode'), 'level', rd('clevel'), 'dna', rd('cdna'), 'deaths', rd('cdeaths'), 'cycles', f)
