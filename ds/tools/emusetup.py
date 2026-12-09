#!/usr/bin/env python3
"""Provision the emulator harness for every console the studio exports to.

One headless libretro frontend (n64/armrig_fe.c) drives one libretro core per console, so SNES, GBA, GB/GBC,
NES, N64 and PlayStation can all be played frame by frame with scripted input and screenshots, exactly like the
DS harness (tools/dsrun.py). Nothing goes into the system: everything lands in ds/.emu-libs (cores + bin/emu_fe).

    python3 tools/emusetup.py              # provision every console
    python3 tools/emusetup.py --check      # what is ready here, per console
    python3 tools/emusetup.py --platform gba
"""
import argparse, os, platform, subprocess, sys, zipfile, urllib.request

HERE = os.path.dirname(os.path.abspath(__file__))
DS = os.path.dirname(HERE)
REPO = os.path.dirname(DS)
LIB = os.path.join(DS, '.emu-libs')
BIN = os.path.join(LIB, 'bin', 'emu_fe')
CORES = os.path.join(LIB, 'cores')
INCLUDE = os.path.join(LIB, 'include')
SOURCE = os.path.join(REPO, 'n64', 'armrig_fe.c')
BASE = 'https://buildbot.libretro.com/nightly/linux/x86_64/latest/'

# platform -> (core zip name, core file, core options). The DS keeps its own DeSmuME harness (tools/dsrun.py).
PLATFORMS = {
    'snes': ('snes9x', 'snes9x_libretro.so', []),
    'gba': ('mgba', 'mgba_libretro.so', []),
    'gb': ('gambatte', 'gambatte_libretro.so', []),
    'gbc': ('gambatte', 'gambatte_libretro.so', []),
    'nes': ('fceumm', 'fceumm_libretro.so', []),
    # pcsx_rearmed has an HLE BIOS, so a homebrew disc boots with no BIOS file; Beetle PSX wants
    # the console BIOS (scph5501.bin) and only draws its own fallback picture without one.
    'psx': ('pcsx_rearmed', 'pcsx_rearmed_libretro.so', []),
    # libdragon's own RSP microcode needs a LLE RSP and a software RDP; the HLE plugins never finish a frame.
    'n64': ('parallel_n64', 'parallel_n64_libretro.so',
            ['parallel-n64-gfxplugin=angrylion', 'parallel-n64-rsp-plugin=cxd4',
             'parallel-n64-screensize=640x480', 'parallel-n64-aspectratiohint=normal']),
}
LIBRETRO_H = 'https://raw.githubusercontent.com/libretro/libretro-common/master/include/libretro.h'


def core_path(plat):
    return os.path.join(CORES, PLATFORMS[plat][1])


def ready(plat):
    return os.path.exists(BIN) and os.path.exists(core_path(plat))


def fetch(url, dest):
    if os.path.exists(dest):
        return dest
    os.makedirs(os.path.dirname(dest), exist_ok=True)
    tmp = dest + '.part'
    with urllib.request.urlopen(url, timeout=120) as r, open(tmp, 'wb') as f:
        f.write(r.read())
    os.replace(tmp, dest)
    return dest


def get_core(plat):
    name, so, _ = PLATFORMS[plat]
    dest = os.path.join(CORES, so)
    if os.path.exists(dest):
        return dest, 'already there'
    if platform.system() != 'Linux' or platform.machine() not in ('x86_64', 'AMD64'):
        sys.exit(f'emusetup: the prebuilt cores are Linux x86_64; this machine is {platform.system()} '
                 f'{platform.machine()}. Build libretro cores for it, or use the emulator installed on the '
                 f'computer (the studio still launches those).')
    zip_path = fetch(BASE + name + '_libretro.so.zip', os.path.join(CORES, name + '.so.zip'))
    with zipfile.ZipFile(zip_path) as z:
        z.extractall(CORES)
    os.remove(zip_path)
    if not os.path.exists(dest):
        sys.exit(f'emusetup: the {name} zip did not contain {so}')
    return dest, 'downloaded'


def build_frontend(force=False):
    if os.path.exists(BIN) and not force:
        return BIN, 'already built'
    os.makedirs(os.path.dirname(BIN), exist_ok=True)
    os.makedirs(INCLUDE, exist_ok=True)
    fetch(LIBRETRO_H, os.path.join(INCLUDE, 'libretro.h'))
    cc = os.environ.get('CC', 'cc')
    r = subprocess.run([cc, '-O2', '-o', BIN, SOURCE, '-I', INCLUDE, '-ldl'], capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit('emusetup: could not compile the frontend with ' + cc + ':\n' + r.stderr[-2000:])
    return BIN, 'compiled'


def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument('--check', action='store_true', help='report what is ready, provision nothing')
    ap.add_argument('--platform', default='', help='one of ' + ','.join(PLATFORMS))
    ap.add_argument('--force', action='store_true', help='rebuild the frontend')
    a = ap.parse_args(argv)
    wanted = [a.platform] if a.platform else list(PLATFORMS)
    for p in wanted:
        if p not in PLATFORMS:
            sys.exit(f'emusetup: unknown console "{p}" (known: {", ".join(PLATFORMS)})')
    if a.check:
        front = 'built' if os.path.exists(BIN) else 'MISSING'
        print(f'frontend: {front}  ({BIN})')
        for p in wanted:
            c = core_path(p)
            print(f'{p:4s}: {"ready" if ready(p) else "incomplete"}  ({os.path.basename(c)}'
                  f'{"" if os.path.exists(c) else ", not downloaded"})')
        print('provision with: python3 tools/emusetup.py' + ('' if not a.platform else ' --platform ' + a.platform))
        return 0 if all(ready(p) for p in wanted) else 1
    print('emusetup:', build_frontend(a.force)[1], '->', BIN)
    for p in dict.fromkeys(wanted):
        dest, how = get_core(p)
        print(f'  {p:4s}: {how} ({os.path.getsize(dest) // 1024} KB)')
    print('done. run one with: python3 tools/emurun.py <rom> <outprefix> <frames> --shots 60,300 --keys "20-30:START"')
    return 0


if __name__ == '__main__':
    sys.exit(main())
