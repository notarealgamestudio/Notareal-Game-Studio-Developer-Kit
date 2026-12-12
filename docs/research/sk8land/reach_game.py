#!/usr/bin/env python3
"""reach_game.py - drive Tony Hawk's Proving Ground (DS, YT9E) into the tutorial level in headless DeSmuME.

Usage:  LD_LIBRARY_PATH=... python3 reach_game.py /tmp/sk8land/rom.bin OUTDIR

Why this exists: to read the real physics numbers out of the game we first have to get into a level with no
hands on the hardware. This script is the menu path that works, step by step, with a screenshot after each
important screen so a failure can be seen. It was written by looking at the screenshots, so it is brittle:
if the game is patched or the save slot is already created, the path changes.

The screens it goes through:

  intro (Vicarious Visions / Alchemy logo, ~600 frames)
  START -> SLOT SELECT
  START -> NEW SLOT
  A -> name entry ("A" is already typed; three more A presses make four characters)
  START -> CHOOSE CHARACTER (touch icons: gender and skin tone; the pad does not work here)
  A -> VIEW LESSONS
  A -> the lesson list (BEGINNER / ADVANCED / SKIP LESSONS)
  DOWN, A -> SKIP LESSONS
  A -> the skate park map
  A -> the level, camera behind the skater, timer at 0:50

The touch screen needs a held touch: touch_set_pos, about 14 frames, then touch_release, or the game misses it.
"""
import os, sys, time
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy')
os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
from desmume.emulator import DeSmuME
from desmume.controls import Keys, keymask

def main():
    rom = sys.argv[1] if len(sys.argv) > 1 else '/tmp/sk8land/rom.bin'
    out = sys.argv[2] if len(sys.argv) > 2 else '/tmp/sk8land'
    os.makedirs(out, exist_ok=True)
    emu = DeSmuME(); emu.open(rom); emu.volume_set(0)

    def run(n, key=None):
        m = keymask(Keys.__dict__['KEY_' + key]) if key else None
        if m: emu.input.keypad_add_key(m)
        for _ in range(n): emu.cycle(with_joystick=False)
        if m: emu.input.keypad_rm_key(m)

    def tap(key, n=6, gap=60):
        run(n, key); run(gap)

    def touch(x, y, n=14):
        emu.input.touch_set_pos(x, y)
        for _ in range(n): emu.cycle(with_joystick=False)
        emu.input.touch_release()
        for _ in range(30): emu.cycle(with_joystick=False)

    def shot(tag):
        emu.screenshot().convert('RGB').save(os.path.join(out, 'reach_%s.png' % tag))

    t0 = time.time()
    run(600); shot('00_intro')
    tap('START', gap=200); run(600); shot('01_slots')          # SLOT SELECT
    tap('START', gap=200); run(300); shot('02_newslot')        # NEW SLOT
    tap('A', gap=200); run(300); shot('03_name')               # name entry
    tap('A', gap=200); run(300); shot('04_character')          # CHOOSE CHARACTER
    for _ in range(3): tap('A', gap=60)
    touch(40, 18); touch(200, 100)                             # a skin tone, then the female figure
    shot('05_character_picked')
    tap('A', gap=200); run(250); shot('06_lessons')            # VIEW LESSONS
    tap('A', gap=200); run(300); shot('07_lesson_list')
    tap('DOWN', gap=100); run(80); shot('08_skip_lessons')
    tap('A', gap=250); run(300); shot('09_park_map')            # SKATE PARK map
    tap('A', gap=250); run(400); shot('10_in_game')             # the level
    print('in the level after %.1f s; shots in %s' % (time.time() - t0, out))

if __name__ == '__main__':
    main()
