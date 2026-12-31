#!/usr/bin/env python3
"""Remove the 2 s silent pregap before each CD-DA song from the cue sheet.

mkpsxiso 2.03 writes a 2 second silent pregap (INDEX 00) before every CD audio track.  The owner's songs are
music, not albums: like the original game, a song must start the moment the screen or stage appears and repeat
with no gap.  This script drops the INDEX 00 line of every AUDIO track and keeps INDEX 01 (the first sample of
the song), so the console's CdlPlay(track) starts at the song itself.  The unindexed gap sectors stay unused
in the image.  The CMake build runs this on the cue right after mkpsxiso."""
import sys


def fix(path):
    out, audio = [], False
    for line in open(path, encoding='ascii').read().splitlines():
        s = line.strip()
        if s.startswith('TRACK '):
            audio = s.endswith('AUDIO')
        if audio and s.startswith('INDEX 00'):
            continue
        out.append(line)
    open(path, 'w', encoding='ascii').write('\n'.join(out) + '\n')
    print('cue ok (no silent pregap):', path)


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit('usage: fix_cue.py <cue> [cue ...]')
    for p in sys.argv[1:]:
        fix(p)
