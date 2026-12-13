#!/usr/bin/env python3
"""Somari Maker: the Sonic x Mario art blend now lives in the art generator itself.

`tools/gen_maker_art.py` draws the blend directly (Sonic Green Hill checker soil under a Mario grass cap, Mario brick
bond with checker shading, Mario bevels with Sonic checker studs, Sonic rings and item monitors, rounded Mario clouds
over checker hills in every background). This script stays only so older notes still work: it runs the generator.

usage: python3 tools/art_blend.py [--preview out.png]
       --preview copies the repainted sprite sheet to out.png for a look without a DS (the sheets also land in
       library/somari_maker/sprites_*.png and background_*.png on every run).
"""
import os
import shutil
import subprocess
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
SHEET = os.path.join(HERE, '..', 'library', 'somari_maker', 'sprites_meadow.png')


def main():
    print('the Sonic x Mario blend is drawn by tools/gen_maker_art.py now; running it')
    subprocess.run([sys.executable, os.path.join(HERE, 'gen_maker_art.py')], check=True)
    args = sys.argv[1:]
    if '--preview' in args:
        i = args.index('--preview')
        out = args[i + 1] if i + 1 < len(args) else '/tmp/art_preview.png'
        shutil.copyfile(SHEET, out)
        print('preview: %s' % out)
    return 0


if __name__ == '__main__':
    sys.exit(main())
