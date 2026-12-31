#!/usr/bin/env python3
"""Headless emulator harness for every console the studio exports to. Usage:

    emurun.py rom.<ext> outprefix frames --shots 60,300 --keys "20-30:START,60-200:RIGHT"

It runs the console's libretro core in the repo's own headless frontend (n64/armrig_fe.c), plays `frames`
frames with the pad held from --keys, and writes `<outprefix>_<frame>.png` at every frame in --shots plus
`<outprefix>_last.png`. The console comes from the file extension; --platform overrides it. --audio out.wav
writes the core's sound to a WAV file (the frontend's AUDIOOUT variable) for music and sound checks.

Same shape as dsrun.py (the DS harness), so a scripted test of the SNES, GBA, GB/GBC, NES, N64 or PSX build
looks the same as a DS test. Nothing needs a GPU, an X server or a display. Provision with tools/emusetup.py.
"""
import argparse, glob, os, re, shutil, struct, subprocess, sys, time

HERE = os.path.dirname(os.path.abspath(__file__))
DS = os.path.dirname(HERE)
LIB = os.path.join(DS, '.emu-libs')
FE = os.path.join(LIB, 'bin', 'emu_fe')
sys.path.insert(0, HERE)
from emusetup import PLATFORMS, core_path, ready  # one table of cores for setup, the runner and the tests

EXT = {'.sfc': 'snes', '.smc': 'snes', '.gba': 'gba', '.gb': 'gb', '.gbc': 'gbc',
       '.nes': 'nes', '.z64': 'n64', '.n64': 'n64', '.v64': 'n64',
       '.exe': 'psx', '.iso': 'psx', '.cue': 'psx', '.chd': 'psx', '.ps-exe': 'psx'}
# Names that mean the same button on every pad. N64's retrofit maps A to libretro B and B to libretro Y.
KEYS = ['A', 'B', 'X', 'Y', 'START', 'SELECT', 'UP', 'DOWN', 'LEFT', 'RIGHT', 'L', 'R', 'Z',
        'CUP', 'CDOWN', 'CLEFT', 'CRIGHT']
KEYMAP = {'n64': {'A': 'B', 'B': 'Y'}}


def fail(msg):
    sys.exit('emurun: ' + msg)


def platform_of(rom, override=''):
    if override:
        if override not in PLATFORMS:
            fail(f'unknown console "{override}" (known: {", ".join(PLATFORMS)})')
        return override
    ext = os.path.splitext(rom)[1].lower()
    if ext not in EXT:
        fail(f'{os.path.basename(rom)} is not a console ROM ({", ".join(sorted(EXT))}); pass --platform')
    return EXT[ext]


def convert(raw, out_png):
    """The frontend dumps width, height, pitch then 32-bit pixels; write them out as a PNG."""
    from PIL import Image
    blob = open(raw, 'rb').read()
    w, h = struct.unpack('<II', blob[:8])
    pitch = struct.unpack('<Q', blob[8:16])[0]
    px = blob[16:]
    im = Image.new('RGB', (w, h))
    load = im.load()
    for y in range(h):
        row = px[y * pitch:y * pitch + w * 4]
        for x in range(w):
            b, g, r = row[x * 4], row[x * 4 + 1], row[x * 4 + 2]
            load[x, y] = (r, g, b)
    im.save(out_png)
    return w, h


def script_for(keys, plat):
    """--keys "f0-f1:BTN+BTN,..." in the console's own button names -> the frontend's NRINPUT string."""
    out, flip = [], KEYMAP.get(plat, {})
    for tok in filter(None, (keys or '').split(',')):
        if ':' not in tok:
            fail(f'bad key hold "{tok}" (want f0-f1:BTN, e.g. 20-30:START)')
        rng, btns = tok.split(':', 1)
        f0, f1 = (int(v) for v in rng.split('-'))
        names = [b for b in btns.split('+') if b]
        for k in names:
            if k not in KEYS:
                fail(f'unknown key "{k}" (known: {", ".join(KEYS)})')
        out.append(f'{f0}-{f1}:' + '+'.join(flip.get(k, k) for k in names))
    return ','.join(out)


def run(rom, out, frames, shots, keys, plat, ram='', audio=''):
    if not os.path.exists(FE):
        fail(f'missing {FE}\n  run: python3 tools/emusetup.py')
    if not os.path.exists(core_path(plat)):
        fail(f'the {plat} core is not provisioned ({os.path.basename(core_path(plat))})\n'
             f'  run: python3 tools/emusetup.py --platform {plat}')
    work = os.path.join(DS, 'build', 'emurun', os.path.basename(out))
    shutil.rmtree(work, ignore_errors=True)
    os.makedirs(work)
    wanted = [s for s in shots if s < frames]
    env = dict(os.environ, SHOTDIR=work, SHOTS=','.join(str(s) for s in wanted),
               NRINPUT=script_for(keys, plat), RAMOUT=os.path.join(work, 'ram.bin'))
    if audio:
        env['AUDIOOUT'] = os.path.abspath(audio)
    cmd = [FE, core_path(plat), os.path.abspath(rom), str(frames)] + PLATFORMS[plat][2]
    t0 = time.time()
    proc = subprocess.run(cmd, env=env, capture_output=True, text=True, errors='replace',
                          timeout=max(180, frames // 3 + 120))
    summary = [l for l in proc.stderr.splitlines() if l.startswith('FE:')]
    if proc.returncode != 0 or not summary:
        print(proc.stderr[-2000:], file=sys.stderr)
        fail(f'the {plat} emulator exited {proc.returncode}')
    host_s = max(time.time() - t0, 1e-6)
    pictured = int(re.search(r'(\d+) with picture', summary[-1]).group(1))
    if pictured == 0:
        print(proc.stderr[-2000:], file=sys.stderr)
        fail(f'the {plat} core never produced a picture')
    made = sorted(glob.glob(os.path.join(work, 'shot_*.raw')))
    if len(made) != len(wanted):
        print(f'emurun: warning: asked for {len(wanted)} shots, got {len(made)}', file=sys.stderr)
    sizes = None
    for path, frame in zip(made, wanted):
        sizes = convert(path, f'{out}_{frame:05d}.png')
    last = os.path.join(work, 'arm_frame.raw')
    if os.path.exists(last):
        sizes = convert(last, f'{out}_last.png')
    if ram and os.path.exists(os.path.join(work, 'ram.bin')):
        shutil.copyfile(os.path.join(work, 'ram.bin'), ram)
    shutil.rmtree(work, ignore_errors=True)
    if not sizes:
        fail('no frames were written')
    print(f'speed: {frames} frames in {host_s:.1f} s on this computer ({frames / host_s:.0f} frames/s, {frames / host_s / 60:.1f}x real time); {pictured} frames carried a new picture ({pictured * 100 // max(frames, 1)}% of frames run). Host speed is not console FPS; a dropped game frame shows as a repeated picture only if the core reports it.')
    print(f'{len(made) + 1} shots at {sizes[0]}x{sizes[1]}: ' + ', '.join(str(f) for f in wanted + [frames]))
    return 0


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('rom')
    ap.add_argument('out')
    ap.add_argument('frames', type=int)
    ap.add_argument('--shots', default='')
    ap.add_argument('--keys', default='', help='"f0-f1:BTN+BTN,..." with BTN in ' + ','.join(KEYS))
    ap.add_argument('--platform', default='')
    ap.add_argument('--ram', default='', help='write the console RAM at the last frame to this file (for emu_state)')
    ap.add_argument('--audio', default='', help='write the core\'s sound to this WAV file (AUDIOOUT)')
    a = ap.parse_args()
    plat = platform_of(a.rom, a.platform)
    shots = sorted({int(s) for s in a.shots.split(',') if s.strip()})
    return run(a.rom, a.out, a.frames, shots, a.keys, plat, a.ram, a.audio)


if __name__ == '__main__':
    sys.exit(main())
