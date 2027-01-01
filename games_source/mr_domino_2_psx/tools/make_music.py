#!/usr/bin/env python3
"""Owner's seven MP3 songs -> SPU ADPCM stream (MOV/MUSIC.VAG on the disc) + the CD-DA track WAVs + src/bgm.h.

The game plays the songs by streaming PlayStation SPU ADPCM data from the data track into the SPU:
the drive is only used for ordinary data reads (CdRead at 2x speed), so music works even when the
emulator/core has CD Audio and CD-XA decoding turned off.  Each song is a raw stream of 0.16254-second
chunks: 4096 bytes (256 16-byte blocks) of left channel, then 4096 bytes of right channel, i.e. 8192
bytes = 4 CD sectors per chunk, 44100 Hz stereo, 7168 samples per channel.  The last block of every
chunk carries flag 0x03 so the SPU voice jumps to the loop address at the end of the double buffer;
src/main.c alternates two 8 KB SPU buffers at 0x30000 while a 64 KB RAM ring is refilled from the disc.

MOV/MUSIC.VAG holds the seven songs back to back, each padded to whole 8192-byte chunks; src/bgm.h
carries each song's offset in CD sectors (BGM_OFF), its length in sectors (BGM_SECT) and seconds
(BGM_SEC) and the BGM id -> song number mapping (BGM_TRACK, 2..8).

The seven CD-DA audio tracks are also kept on the disc (44.1 kHz WAVs t2_stage1 .. t8_c4, listed in
iso.xml after the data track) so the complete disc still holds the separate high-quality song tracks;
the game does not call CdlPlay on them.

Song order / song numbers 2..8 (the old CD-DA track numbers):
  2 = 05DrugWorshipersfeaturingGoreElohim-Music (Cover).mp3   (t2_stage1)
  3 = 06ImEvilPK (Cover).mp3                                   (t3_stage2)
  4 = Chainsawz.mp3                                            (t4_stage3)
  5 = Dreamin.mp3                                              (t5_stage4)
  6 = Sativa inhale.mp3                                        (t6_stage5)
  7 = Sativa rollercoaster-rebalanced-.mp3                     (t7_stage6)
  8 = 12 - C4.mp3                                              (t8_c4)

B9: the mapping below is by stage mood, not by number, and the hidden BATTLEFIELD has its own song (2):
  title / menu / intro / ending            = song 8 (12 - C4, the sequel theme)
  Quick Mart   (stage 1, bright shop)      = song 2 (05DrugWorshipers...)
  Toy Store    (stage 2, playful shelves)  = song 6 (Sativa inhale)
  Diner Kitchen(stage 3, clattering noise) = song 4 (Chainsawz)
  Video Arcade (stage 4, dark neon)        = song 3 (06ImEvilPK)
  Beach Boardwalk (stage 5, dreamy)        = song 5 (Dreamin)
  Train Station(stage 6, rolling)          = song 7 (Sativa rollercoaster)
  Domino Factory (stage 7, the last stage)= song 8 (12 - C4)
  BATTLEFIELD  (stage 8, hidden bonus)     = song 2 (05DrugWorshipers...)
The no-code editor can override any stage's song with its "music" field (2..8; song = music).

Steps: ffmpeg converts each MP3 to a 44100 Hz stereo 16-bit WAV (`t*.wav`, also the CD-DA audio
track); tools/vag_encode.c (compiled here with the C compiler) encodes each WAV to SPU ADPCM chunks
(`t*.vag`); the seven streams are concatenated into build_assets_local/music/MUSIC.VAG and src/bgm.h
gets the song numbers, lengths and sector offsets (numbers only)."""
import os, struct, subprocess, sys

HERE = os.path.dirname(os.path.abspath(__file__))
PROJ = os.path.dirname(HERE)                         # games_source/mr_domino_2_psx
ROOT = os.path.abspath(os.path.join(PROJ, '..', '..'))  # repo root: the owner's MP3s are here
OUT = os.path.join(PROJ, 'build_assets_local', 'music')
SRC = os.path.join(PROJ, 'src', 'bgm.h')
RATE = 44100                                         # SPU stream and CD-DA rate
CHUNK_CH = 4096                                      # bytes per channel per chunk (256 blocks of 16)
CHUNK_SAMPLES = CHUNK_CH // 16 * 28                  # 7168 samples per channel per chunk
CHUNK = CHUNK_CH * 2                                 # 8192 bytes = 4 CD sectors
SECTOR = 2048
CHUNK_SECT = CHUNK // SECTOR                         # 4 sectors per chunk

# Song numbers 2..8: (MP3 in repo root, 44.1 kHz CD-DA / stream WAV file name)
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


def build_encoder():
    tool = os.path.join(OUT, 'vag_encode')
    src = os.path.join(HERE, 'vag_encode.c')
    if not os.path.exists(tool) or os.path.getmtime(tool) < os.path.getmtime(src):
        subprocess.run([os.environ.get('CC', 'cc'), '-O2', '-o', tool, src, '-lm'], check=True)
    return tool


def main():
    os.makedirs(OUT, exist_ok=True)
    tool = build_encoder()
    secs, chunks = [], []
    for mp3, wav in TRACKS:
        src = os.path.join(ROOT, mp3)
        if not os.path.exists(src):
            sys.exit('make_music: missing song in the repo root: ' + mp3)
        cdwav = os.path.join(OUT, wav)                 # 44.1 kHz WAV: CD-DA audio track + stream source
        need = not os.path.exists(cdwav) or os.path.getmtime(cdwav) < os.path.getmtime(src)
        if not need:
            r, ch, bits, _ = wav_info(cdwav)
            need = (r, ch, bits) != (RATE, 2, 16)
        if need:
            subprocess.run([ffmpeg(), '-y', '-v', 'error', '-i', src, '-vn', '-ar', str(RATE), '-ac', '2',
                            '-c:a', 'pcm_s16le', cdwav], check=True)
        r, ch, bits, dlen = wav_info(cdwav)
        if (r, ch, bits) != (RATE, 2, 16):
            sys.exit('make_music: WAV conversion failed for ' + mp3)
        frames = dlen // 4
        nchunks = (frames + CHUNK_SAMPLES - 1) // CHUNK_SAMPLES
        secs.append(int(frames / RATE) + (1 if frames % RATE else 0))
        chunks.append(nchunks)
        vag = os.path.join(OUT, wav[:-4] + '.vag')
        if not os.path.exists(vag) or os.path.getmtime(vag) < max(os.path.getmtime(cdwav), os.path.getmtime(tool)):
            subprocess.run([tool, cdwav, vag], check=True)
        sz = os.path.getsize(vag)
        if sz != nchunks * CHUNK:
            sys.exit('make_music: bad VAG stream size for %s (%d, want %d)' % (wav, sz, nchunks * CHUNK))
        print('music ok', wav, '%.1f s' % (frames / RATE), nchunks, 'chunks', nchunks * CHUNK_SECT, 'sectors')

    out = os.path.join(OUT, 'MUSIC.VAG')
    offs, off = [], 0
    with open(out, 'wb') as f:
        for _, wav in TRACKS:
            offs.append(off)
            d = open(os.path.join(OUT, wav[:-4] + '.vag'), 'rb').read()
            f.write(d)
            off += len(d) // SECTOR
    total = os.path.getsize(out)
    if total % CHUNK or total % SECTOR:
        sys.exit('make_music: bad MUSIC.VAG size')
    print('music ok MUSIC.VAG', total, 'bytes', total // SECTOR, 'sectors (%.1f s, 7 songs)' % (total / (RATE * 4)))

    c4 = len(TRACKS) + 1                              # song 8 = "12 - C4"
    order = ['BGM_TITLE', 'BGM_MENU', 'BGM_ST0', 'BGM_ST1', 'BGM_ST2', 'BGM_ST3', 'BGM_ST4', 'BGM_ST5',
             'BGM_ST6', 'BGM_ST7']
    # title, menu, stage 1..7, BATTLEFIELD (stage 8): mapped by stage mood (B9), BATTLEFIELD has its own song
    track = [c4, c4, 2, 6, 4, 3, 5, 7, 8, 2]
    sec = [secs[t - 2] for t in track]
    sect = [chunks[t - 2] * CHUNK_SECT for t in track]
    off = [offs[t - 2] for t in track]
    lines = [
        '/* Generated by tools/make_music.py from the owner\'s seven MP3s (do not edit by hand).',
        ' * The songs are PlayStation SPU ADPCM streams in MOV/MUSIC.VAG inside the data track (raw chunks,',
        ' * no VAG header: 4096 bytes left + 4096 bytes right per 7168-sample chunk = 4 CD sectors, 44100 Hz,',
        ' * tools/vag_encode.c).  src/main.c streams the chunks into the SPU through a 64 KB RAM ring with',
        ' * ordinary CdRead calls, so the music does not use CD Audio or CD-XA decoding.',
        ' * The mapping is by stage mood (B9): Quick Mart 2, Toy Store 6, Diner Kitchen 4, Video Arcade 3,',
        ' * Beach Boardwalk 5, Train Station 7, Domino Factory 8, BATTLEFIELD 2; title, menu, intro and ending',
        ' * use song 8 ("12 - C4").',
        ' * BGM_TRACK = song number 2..8, BGM_SEC = song length in seconds,',
        ' * BGM_SECT = stream sectors of the song (4 per chunk), BGM_OFF = sector offset in MOV/MUSIC.VAG. */',
        '#define BGM_N %d' % len(order),
        '#define BGM_VAG_RATE %d' % RATE,
        '#define BGM_VAG_CHUNK %d' % CHUNK_CH,
        '/* %s */' % ', '.join('%d=%s' % (t, n) for n, t in zip(order, track)),
        'static const unsigned char BGM_TRACK[BGM_N] = { %s };' % ', '.join(str(t) for t in track),
        'static const unsigned short BGM_SEC[BGM_N] = { %s };' % ', '.join(str(s) for s in sec),
        'static const unsigned short BGM_SECT[BGM_N] = { %s };' % ', '.join(str(s) for s in sect),
        'static const unsigned int BGM_OFF[BGM_N] = { %s };' % ', '.join(str(s) for s in off),
        '',
    ]
    open(SRC, 'w', encoding='utf-8').write('\n'.join(lines))
    print('wrote', os.path.relpath(SRC, ROOT))


if __name__ == '__main__':
    main()
