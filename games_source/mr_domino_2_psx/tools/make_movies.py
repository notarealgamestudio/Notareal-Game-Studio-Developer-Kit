#!/usr/bin/env python3
"""Pre-rendered 3D-style movies for Mr. Domino 2 (PlayStation .STR: MDEC video + CD-XA audio).

Makes the eight films the engine plays from the disc folder MOV (src/movie.c):

  OPENING.STR   the opening film (title first press, and OPTION > OPENING)       40 s / 600 frames
  ENDING0..5    one ending film per playable hero (Mr. Domino, Miss Domino,      25 s / 375 frames
                Bruce, Pierre, D-M-?0, AIDOM), each its own 3D vignette and      each
                its own beat at the Mother Domino in the Domino Factory
  STAFF.STR     the staff roll over a rendered 3D backdrop                       127 s / 1900 frames

Every film is 320x240 at 15 fps.  The frames are drawn by tools/render_movies.py: a small
pure-Python software 3D renderer (perspective camera, per-face lighting, depth sorting, fog,
Pillow polygon fills) that uses our own assets from build_assets_local (the real hero meshes
chars.bin / aidom.bin, their animation clips anim_1..6.bin and 4bpp sheets, plus textured 3D
sets for Quick Mart, Toy Store, Diner Kitchen, Domino Factory, the rooftop, the beach, the
night street, the station, the searchlight arena, the chrome corridor and the city skyline).
Each film has its own audio cut from the owner's seven MP3s in the repo root (opening and staff
from "12 - C4", each ending from a different song), muxed to an MJPEG AVI and encoded to .STR
by psxavenc.

Needs: Pillow, ffmpeg and psxavenc (https://github.com/WonderfulToolchain/psxavenc).
  PSXAVENC=/path/to/psxavenc PSXAVENC_LIB=/path/to/ffmpeg/lib python3 tools/make_movies.py
  python3 tools/make_movies.py --film OPENING     # one film only
  python3 tools/make_movies.py --frames 4          # every 4th frame? (not for encoding)
Outputs go to build_assets_local/mov/ (not committed); iso.xml puts them on the disc.
"""
import os, shutil, subprocess, sys, tempfile, time

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HERE)
ROOT = os.path.abspath(os.path.join(PROJ, '..', '..'))
OUT = os.path.join(PROJ, 'build_assets_local', 'mov')
W, H, FPS = 320, 240, 15

sys.path.insert(0, HERE)
import render_movies  # noqa: E402

# (name, frame function, frame count, song file in the repo root, audio start seconds).  Every film has its own
# audio cut; the audio length is frames / FPS and every start sits well inside its song.
FILMS = [
    ('OPENING', render_movies.opening_frame, render_movies.OPEN_LEN, '12 - C4.mp3', 4.0),
    ('ENDING0', lambda t: render_movies.ending_scene(0, t), render_movies.END_LEN, '05DrugWorshipersfeaturingGoreElohim-Music (Cover).mp3', 8.0),
    ('ENDING1', lambda t: render_movies.ending_scene(1, t), render_movies.END_LEN, 'Dreamin.mp3', 12.0),
    ('ENDING2', lambda t: render_movies.ending_scene(2, t), render_movies.END_LEN, '06ImEvilPK (Cover).mp3', 10.0),
    ('ENDING3', lambda t: render_movies.ending_scene(3, t), render_movies.END_LEN, 'Chainsawz.mp3', 15.0),
    ('ENDING4', lambda t: render_movies.ending_scene(4, t), render_movies.END_LEN, 'Sativa inhale.mp3', 10.0),
    ('ENDING5', lambda t: render_movies.ending_scene(5, t), render_movies.END_LEN, 'Sativa rollercoaster-rebalanced-.mp3', 25.0),
    ('STAFF', render_movies.staff_frame, render_movies.STAFF_LEN, '12 - C4.mp3', 20.0),
]
OLD_FILMS = ['ENDING.STR', 'TAG0.STR', 'TAG1.STR', 'TAG2.STR', 'TAG3.STR', 'TAG4.STR', 'TAG5.STR']


def find_tool(env, names, extra=()):
    for n in (os.environ.get(env),) + tuple(names) + tuple(extra):
        if not n:
            continue
        p = shutil.which(n) or (n if os.path.isfile(n) else None)
        if p:
            return p
    return None


def ffmpeg_bin():
    p = find_tool('FFMPEG', ('ffmpeg', '/opt/freebuff/ffmpeg/b6.1.1/ffmpeg', '/usr/bin/ffmpeg'))
    if not p:
        sys.exit("ffmpeg not found (set FFMPEG)")
    return p


def wav_cut(out, song, start, dur):
    src = os.path.join(ROOT, song)
    if not os.path.isfile(src):
        sys.exit('missing song in the repo root: ' + song)
    subprocess.run([ffmpeg_bin(), '-hide_banner', '-loglevel', 'error', '-ss', '%.2f' % start, '-t', '%.2f' % dur, '-i', src,
                    '-af', 'afade=t=in:d=0.6,afade=t=out:st=%.2f:d=1.2' % (dur - 1.4), '-ar', '37800', '-ac', '2', '-c:a', 'pcm_s16le', '-y', out], check=True)


def psxavenc_bin():
    p = find_tool('PSXAVENC', ('psxavenc', '/tmp/psxbuild/psxavenc'), ('/usr/local/bin/psxavenc',))
    if not p:
        sys.exit("psxavenc not found (set PSXAVENC; build https://github.com/WonderfulToolchain/psxavenc)")
    return p


def encode(name, frame_fn, nframes, song, audio_start, tmp):
    fdir = os.path.join(tmp, name)
    os.makedirs(fdir, exist_ok=True)
    t0 = time.time()
    for i in range(nframes):
        frame_fn(i).save(os.path.join(fdir, 'f%04d.png' % i))
    dur = nframes / float(FPS)
    wav = os.path.join(tmp, name + '.wav'); avi = os.path.join(tmp, name + '.avi')
    wav_cut(wav, song, audio_start, dur)
    subprocess.run([ffmpeg_bin(), '-hide_banner', '-loglevel', 'error', '-framerate', str(FPS), '-i', os.path.join(fdir, 'f%04d.png'),
                    '-i', wav, '-c:v', 'mjpeg', '-q:v', '2', '-pix_fmt', 'yuvj420p', '-ar', '37800', '-c:a', 'pcm_s16le', '-y', avi], check=True)
    out = os.path.join(OUT, name + '.STR')
    env = os.environ.copy()
    lib = os.environ.get('PSXAVENC_LIB')
    if not lib and os.path.isdir('/tmp/ffmpeg-master-latest-linux64-gpl-shared/lib'):
        lib = '/tmp/ffmpeg-master-latest-linux64-gpl-shared/lib'
    if lib:
        env['LD_LIBRARY_PATH'] = lib + (':' + env['LD_LIBRARY_PATH'] if env.get('LD_LIBRARY_PATH') else '')
    r = subprocess.run([psxavenc_bin(), '-q', '-t', 'str', '-v', 'v2', '-f', '37800', '-b', '4', '-c', '2', '-s', '320x240',
                        '-r', str(FPS), '-x', '2', avi, out], env=env, capture_output=True, text=True)
    if r.returncode != 0:
        sys.exit("psxavenc failed for %s: %s" % (name, (r.stderr or r.stdout)[-800:]))
    shutil.rmtree(fdir, ignore_errors=True)
    with open(out, 'rb') as f:
        sectors = f.read(2336 * 8)
    if sectors.find(b'\x60\x01\x01\x80') < 0:               # an MDEC video sector header (magic 0x0160, type 0x8001)
        sys.exit("%s is not an STR stream (no 0x0160/0x8001 video sector in the first 8 sectors)" % name)
    # End-of-film marker: one extra 2336-byte Mode 2 data sector after the last video frame.  The player reads
    # real-time sectors (the CD drive plays the XA audio sectors itself and the callback still sees them as data),
    # so it needs a clear end of stream that is not an audio sector: magic 0xC0DE, type 0xFFFF.
    sentinel = bytearray(2336)
    sentinel[0:8] = bytes((0x00, 0x00, 0x48, 0x00, 0x00, 0x00, 0x48, 0x00))
    sentinel[8:12] = (0xC0DE).to_bytes(2, 'little') + (0xFFFF).to_bytes(2, 'little')
    with open(out, 'ab') as f:
        f.write(sentinel)
    print("%-8s %5d frames %6.1f s  %7.2f MB  audio: %s @ %.0fs  (rendered in %.1fs)" % (
        name + '.STR', nframes, dur, os.path.getsize(out) / 1048576.0, song, audio_start, time.time() - t0), flush=True)


def main():
    os.makedirs(OUT, exist_ok=True)
    only = None
    args = sys.argv[1:]
    if '--film' in args:
        only = args[args.index('--film') + 1].upper()
    if '--preview' in args:                                  # sample frames only, no encoding
        outd = args[args.index('--preview') + 1]
        render_movies.preview(outd, only)
        return
    tmp = tempfile.mkdtemp(prefix='domino2_mov_')
    try:
        for name, fn, n, song, a0 in FILMS:
            if only and name != only:
                continue
            encode(name, fn, n, song, a0, tmp)
    finally:
        shutil.rmtree(tmp, ignore_errors=True)
    if not only:                                             # the old 2D-card films are gone
        for old in OLD_FILMS:
            p = os.path.join(OUT, old)
            if os.path.exists(p):
                os.remove(p)
    print("movies written to", OUT, flush=True)


if __name__ == '__main__':
    main()
