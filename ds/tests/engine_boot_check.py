#!/usr/bin/env python3
"""Boot-check engine ROMs headlessly and flag blank screens / crash screens. Usage: engine_boot_check.py rom [rom...]
Cores come from env: NR_SNES_CORE (snes9x), NR_PSX_CORE (pcsx_rearmed), NR_N64_RUN (dir holding n64run.py + snesrun.py).
One emulator per process: run the script once per ROM.
Reports: unique colour count of the last frame, and BLANK (one colour) or CRASH (>= 60% of the frame is the libdragon inspector teal)."""
import os, sys, collections
from PIL import Image
def frame(rom, n):
    ext = rom.lower().rsplit('.', 1)[-1]
    if ext in ('sfc', 'smc'):
        sys.path.insert(0, os.environ.get('NR_SNES_DIR', '/home/claude/tc/snes')); from snesrun import Snes
        s = Snes(rom)
    elif ext == 'exe':
        sys.path.insert(0, os.environ.get('NR_SNES_DIR', '/home/claude/tc/snes')); from snesrun import Snes
        s = Snes(rom, core=os.environ.get('NR_PSX_CORE', '/home/claude/tc/psx/pcsx_rearmed/pcsx_rearmed_libretro.so'))
    elif ext == 'z64':
        d = os.environ.get('NR_N64_DIR', '/home/claude/tc/n64'); sys.path.insert(0, d); sys.path.insert(0, os.environ.get('NR_SNES_DIR', '/home/claude/tc/snes')); import n64run
        s = n64run.N64(rom)
    else:
        raise SystemExit('unsupported: ' + rom)
    s.run(n); out = '/tmp/_bc.png'; s.shot(out); return Image.open(out).convert('RGB')
bad = 0
for rom in sys.argv[1:]:
    im = frame(rom, int(os.environ.get('NR_FRAMES', '500'))); c = collections.Counter(im.getdata())
    top, share = c.most_common(1)[0]; share /= im.width * im.height
    state = 'BLANK' if len(c) <= 1 else ('CRASH' if share > 0.6 and top[0] < 40 and top[1] > 40 and top[2] > 40 and top[0] < top[2] else 'ok')
    print('%-40s colours=%-5d %s' % (os.path.basename(rom), len(c), state)); bad += state != 'ok'
sys.exit(1 if bad else 0)
