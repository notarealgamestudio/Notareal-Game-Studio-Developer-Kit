#!/usr/bin/env python3
"""N64 test harness. Usage:
n64run.py rom.z64 outprefix frames --shots 60,180 --keys "300-305:START,400-900:RIGHT"

Same shape as tools/dsrun.py: run `frames` emulated frames, save `<outprefix>_<frame>.png` at the frames named
by --shots plus `<outprefix>_last.png`, and drive the pad from a --keys script.

The N64 is one of the consoles tools/emurun.py handles, so this command is the N64-only form of it: the
ParaLLEl N64 core with the angrylion software RDP and cxd4 LLE RSP (libdragon's own RSP microcode is not
covered by mupen64plus's HLE plugins). Nothing here needs a GPU, an X server or a display.
"""
import argparse, os, sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import emurun


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('rom')
    ap.add_argument('out')
    ap.add_argument('frames', type=int)
    ap.add_argument('--shots', default='')
    ap.add_argument('--keys', default='', help='"f0-f1:BTN+BTN,..." with BTN in ' + ','.join(emurun.KEYS))
    a = ap.parse_args()
    shots = sorted({int(s) for s in a.shots.split(',') if s.strip()})
    return emurun.run(a.rom, a.out, a.frames, shots, a.keys, 'n64')


if __name__ == '__main__':
    sys.exit(main())
