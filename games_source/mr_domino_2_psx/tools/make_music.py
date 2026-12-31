#!/usr/bin/env python3
"""Owner's seven MP3 songs -> CD-XA music file (MOV/MUSIC.XA on the disc) + the CD-DA track WAVs + src/bgm.h.

The game plays the songs as CD-XA ADPCM audio in the data track.  The whole music file is one XA file
with 8-sector interleave cycles: slot c (c = 0..6) holds the next sector of song c (XA file number 1, channel
c), slot 7 is silent.  src/main.c plays a song by reading the file at 2x speed in real-time XA mode with the
CD-XA filter set to the song's channel (CdlModeSpeed|CdlModeRT|CdlModeSF + CdlSetfilter + CdlReadS): the
drive sends one 2016-sample (53.33 ms) sector of that channel every 8 sectors = 37,800 samples/s to the SPU.
The music therefore lives inside the data track: the songs play with the .cue, with the .bin alone and in
cores that ignore CD audio tracks; CD-DA playback and the core option "CD Audio" are not used (XA decoding is
what the original game's music and the films use).  The seven CD-DA audio tracks are also kept on the disc
(44.1 kHz WAVs t2_stage1 .. t8_c4, listed in iso.xml after the data track) so the complete disc still holds
the separate high-quality song tracks; the game does not call CdlPlay on them.

Song order / XA channels (the old CD-DA track numbers 2..8 map to channels 0..6, channel = track - 2):
  channel 0 = 05DrugWorshipersfeaturingGoreElohim-Music (Cover).mp3   (t2_stage1)
  channel 1 = 06ImEvilPK (Cover).mp3                                   (t3_stage2)
  channel 2 = Chainsawz.mp3                                            (t4_stage3)
  channel 3 = Dreamin.mp3                                              (t5_stage4)
  channel 4 = Sativa inhale.mp3                                        (t6_stage5)
  channel 5 = Sativa rollercoaster-rebalanced-.mp3                     (t7_stage6)
  channel 6 = 12 - C4.mp3                                              (t8_c4)

B9: the mapping below is by stage mood, not by number, and the hidden BATTLEFIELD has its own song (2):
  title / menu / intro / ending            = channel 6 (12 - C4, the sequel theme)
  Quick Mart   (stage 1, bright shop)      = channel 0 (05DrugWorshipers...)
  Toy Store    (stage 2, playful shelves)  = channel 4 (Sativa inhale)
  Diner Kitchen(stage 3, clattering noise) = channel 2 (Chainsawz)
  Video Arcade (stage 4, dark neon)        = channel 1 (06ImEvilPK)
  Beach Boardwalk (stage 5, dreamy)        = channel 3 (Dreamin)
  Train Station(stage 6, rolling)          = channel 5 (Sativa rollercoaster)
  Domino Factory (stage 7, the last stage)= channel 6 (12 - C4)
  BATTLEFIELD  (stage 8, hidden bonus)     = channel 0 (05DrugWorshipers...)
The no-code editor can override any stage's song with its "music" field (2..8; channel = music - 2).

Steps: ffmpeg converts each MP3 twice in build_assets_local/music/: to a 44100 Hz stereo 16-bit WAV
(`t*.wav`, the CD-DA audio track) and to a 37800 Hz stereo 16-bit WAV (`t*_xa.wav`, the XA source);
tools/xa_encode.c (compiled here with the C compiler) encodes each `t*_xa.wav` to a 2336-byte-sector XA
stream; the seven streams are interleaved sector by sector into build_assets_local/music/MUSIC.XA (with
silent sectors for the short songs and a silent tail after the longest song); src/bgm.h gets the song
numbers and lengths in seconds (numbers only)."""
import math, os, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HERE)                         # games_source/mr_domino_2_psx
ROOT = os.path.abspath(os.path.join(PROJ, '..', '..'))  # repo root: the owner's MP3s are here
OUT = os.path.join(PROJ, 'build_assets_local', 'music')
SRC = os.path.join(PROJ, 'src', 'bgm.h')
CD_RATE = 44100                                      # CD-DA audio tracks (t*.wav)
RATE = 37800                                         # CD-XA 37800 Hz stereo 4-bit (t*_xa.wav)
XA_FILE = 1                                          # XA file number in every subheader (game filter.file = 1)
XA_SLOTS = 8                                         # 8-sector cycle: channels 0..6 songs, channel 7 silent
XA_SECTOR = 2336
XA_FRAMES = 2016                                     # 18 sound groups x 4 sub-blocks x 28 frames per sector
TAIL_SECONDS = 3                                     # silent tail so the loop point is always inside the file

# Song order: XA channels 0..6 and CD-DA tracks 2..8 (track 2 = stage 1 ... track 7 = stage 6, track 8 = C4)
TRACKS = [
    ('05DrugWorshipersfeaturingGoreElohim-Music (Cover).mp3', 't2_stage1.wav'),
    ('06ImEvilPK (Cover).mp3', 't3_stage2.wav'),
    ('Chainsawz.mp3', 't4_stage3.wav'),
    ('Dreamin.mp3', 't5_stage4.wav'),
    ('Sativa inhale.mp3', 't6_stage5.wav'),
    ('Sativa rollercoaster-rebalanced-.mp3', 't7_stage6.wav'),
    ('12 - C4.mp3', 't8_c4.wav'),
]


def ffmpeg():
    for p in (os.environ.get('FFMPEG'), 'ffmpeg', '/opt/freebuff/ffmpeg/b6.1.1/ffmpeg'):
        if p and (os.path.isabs(p) and os.path.exists(p) or not os.path.isabs(p)):
            return p
    sys.exit('make_music: ffmpeg not found (set FFMPEG)')


def wav_info(path):
    """(sample rate, channels, bits, data bytes) of a PCM WAV file."""
    d = open(path, 'rb').read()
    if d[:4] != b'RIFF' or d[8:12] != b'WAVE':
        sys.exit('make_music: not a WAV file: ' + path)
    p, rate, ch, bits, dlen = 12, 0, 0, 0, None
    while p + 8 <= len(d):
        cid = d[p:p + 4]
        clen = struct.unpack('<I', d[p + 4:p + 8])[0]
        if cid == b'fmt ' and clen >= 16:
            fmt, ch, rate, _, _, bits = struct.unpack('<HHIIHH', d[p + 8:p + 24])
            if fmt != 1:
                sys.exit('make_music: not PCM: ' + path)
        elif cid == b'data':
            dlen = min(clen, len(d) - (p + 8))
            break
        p += 8 + clen + (clen & 1)
    if dlen is None or not rate:
        sys.exit('make_music: bad WAV: ' + path)
    return rate, ch, bits, dlen


def edc_crc32(data):
    edc = 0
    for b in data:
        edc ^= b
        for _ in range(8):
            edc = (edc >> 1) ^ (0xD8018001 if (edc & 1) else 0)
    return edc & 0xFFFFFFFF


def silent_sector(chan):
    """A silent CD-XA audio sector (file 1, 37800 stereo 4-bit, all-zero ADPCM) with a valid EDC."""
    s = bytearray(XA_SECTOR)
    s[0:4] = bytes((XA_FILE, chan, 0x64, 0x01))
    s[4:8] = s[0:4]
    s[XA_SECTOR - 4:] = struct.pack('<I', edc_crc32(s[:XA_SECTOR - 4]))
    return bytes(s)


def build_encoder():
    tool = os.path.join(OUT, 'xa_encode')
    src = os.path.join(HERE, 'xa_encode.c')
    if not os.path.exists(tool) or os.path.getmtime(tool) < os.path.getmtime(src):
        subprocess.run([os.environ.get('CC', 'cc'), '-O2', '-o', tool, src], check=True)
    return tool


def main():
    os.makedirs(OUT, exist_ok=True)
    secs = []
    for mp3, wav in TRACKS:
        src = os.path.join(ROOT, mp3)
        if not os.path.exists(src):
            sys.exit('make_music: missing song in the repo root: ' + mp3)
        cdwav = os.path.join(OUT, wav)                 # 44.1 kHz CD-DA audio track
        xwav = os.path.join(OUT, wav[:-4] + '_xa.wav') # 37.8 kHz CD-XA source
        for dst, rate in ((cdwav, CD_RATE), (xwav, RATE)):
            need = not os.path.exists(dst) or os.path.getmtime(dst) < os.path.getmtime(src)
            if not need:
                r, ch, bits, _ = wav_info(dst)
                need = (r, ch, bits) != (rate, 2, 16)
            if need:
                subprocess.run([ffmpeg(), '-y', '-v', 'error', '-i', src, '-vn', '-ar', str(rate), '-ac', '2',
                                '-c:a', 'pcm_s16le', dst], check=True)
            r, ch, bits, _ = wav_info(dst)
            if (r, ch, bits) != (rate, 2, 16):
                sys.exit('make_music: WAV conversion failed for ' + mp3)
        _, _, _, cdlen = wav_info(cdwav)
        _, _, _, xlen = wav_info(xwav)
        n = xlen / (RATE * 2 * 2)
        secs.append(int(n + 0.999))                   # round up: the loop restarts just after the song ends
        print('music ok', wav, 'CD-DA 44.1 kHz', cdlen + 44, 'bytes; XA %.1f s' % n, xlen + 44, 'bytes')

    tool = build_encoder()
    streams = []
    for chan, (mp3, wav) in enumerate(TRACKS):
        xa = os.path.join(OUT, wav[:-4] + '.xa')
        subprocess.run([tool, os.path.join(OUT, wav[:-4] + '_xa.wav'), xa, str(XA_FILE), str(chan)], check=True,
                       stderr=subprocess.DEVNULL)
        d = open(xa, 'rb').read()
        if len(d) % XA_SECTOR:
            sys.exit('make_music: bad XA stream size for ' + wav)
        streams.append([d[i:i + XA_SECTOR] for i in range(0, len(d), XA_SECTOR)])
    s0 = streams[0][0]
    hdr = bytes((XA_FILE, 0, 0x64, 0x01)) * 2
    if s0[:8] != hdr or struct.unpack('<I', s0[-4:])[0] != edc_crc32(s0[:-4]):
        sys.exit('make_music: XA encoder check failed')

    max_n = max(len(s) for s in streams)
    tail = int(math.ceil(TAIL_SECONDS * 75 / 4.0))    # cycles/s = 150 sectors/s / 8 = 18.75
    cycles = max_n + tail
    silent = [silent_sector(c) for c in range(XA_SLOTS)]
    out = os.path.join(OUT, 'MUSIC.XA')
    with open(out, 'wb') as f:
        for k in range(cycles):
            for c in range(XA_SLOTS):
                if c < len(streams) and k < len(streams[c]):
                    f.write(streams[c][k])
                else:
                    f.write(silent[c])
    sectors = cycles * XA_SLOTS
    print('music ok MUSIC.XA', sectors, 'sectors', sectors * XA_SECTOR, 'bytes',
          '(%.1f s, channels %d..%d)' % (cycles * 8 / 150.0, 0, len(streams) - 1))

    c4 = len(TRACKS) + 1                              # song 8 = "12 - C4"
    order = ['BGM_TITLE', 'BGM_MENU', 'BGM_ST0', 'BGM_ST1', 'BGM_ST2', 'BGM_ST3', 'BGM_ST4', 'BGM_ST5',
             'BGM_ST6', 'BGM_ST7']
    # title, menu, stage 1..7, BATTLEFIELD (stage 8): mapped by stage mood (B9), BATTLEFIELD has its own song
    track = [c4, c4, 2, 6, 4, 3, 5, 7, 8, 2]
    sec = [secs[6], secs[6], secs[0], secs[4], secs[2], secs[1], secs[3], secs[5], secs[6], secs[0]]
    song_sect = [len(st) for st in streams]          # XA stream sectors of song 2..8 (one sector per 8-sector cycle)
    sect = [song_sect[t - 2] for t in track]
    lines = [
        '/* Generated by tools/make_music.py from the owner\'s seven MP3s (do not edit by hand).',
        ' * The songs are CD-XA audio in MOV/MUSIC.XA (one XA file, file number 1, 8-sector interleave:',
        ' * XA channel 0..6 = songs 2..8, channel = song - 2).  The mapping is by stage mood (B9): Quick Mart 2,',
        ' * Toy Store 6, Diner Kitchen 4, Video Arcade 3, Beach Boardwalk 5, Train Station 7, Domino Factory 8,',
        ' * BATTLEFIELD 2; title, menu, intro and ending use song 8 ("12 - C4").',
        ' * BGM_TRACK = song number 2..8 (XA channel = BGM_TRACK - 2), BGM_SEC = song length in seconds,',
        ' * BGM_SECT = XA stream sectors of the song (one sector per 8-sector cycle: length = BGM_SECT * 8/150 s). */',
        '#define BGM_N %d' % len(order),
        '/* %s */' % ', '.join('%d=%s' % (t, n) for n, t in zip(order, track)),
        'static const unsigned char BGM_TRACK[BGM_N] = { %s };' % ', '.join(str(t) for t in track),
        'static const unsigned short BGM_SEC[BGM_N] = { %s };' % ', '.join(str(s) for s in sec),
        'static const unsigned short BGM_SECT[BGM_N] = { %s };' % ', '.join(str(s) for s in sect),
        '',
    ]
    open(SRC, 'w', encoding='utf-8').write('\n'.join(lines))
    print('wrote', os.path.relpath(SRC, ROOT))


if __name__ == '__main__':
    main()
