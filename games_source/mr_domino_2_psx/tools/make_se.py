#!/usr/bin/env python3
"""Build the sound-effect tables for No One Can Stop Mr. Domino 2 from the owner's disc.

Reads STAGE04's VAB bank (programs 3..16 of every stage bank are the same common sound-effect instruments)
and the sound-effect sequences in its SET file (the small pQES songs 0..39), and writes two files:

  src/se.h                        event lists, tone envelopes and sample offsets, in game frames.  These are
                                  numbers only (like src/tracks.h) and are committed.
  build_assets_local/se_bank.bin  the VAG sample bodies of the tones the sequences use (the owner's audio,
                                  never committed).  CMake puts this in the EXE (incbin se_bank_bin).

The original game plays these tiny sequences on the stage's VAB for its sound effects (the music is on the XA
streams of STAGE.STR / COMMON.STR, which this engine does not play yet).  Which sequence is which sound is our
choice, taken from the shape of each song (one note = a menu blip, a chord = bump, a rising run = chain, ...).

Usage: python3 tools/make_se.py <extracted disc dir>
"""
import os, struct, sys

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.dirname(HERE)                       # games_source/mr_domino_2_psx
BANK_NAME = 'STAGE04'

# engine SE ids, in order: (name, [song numbers in the SET])
SE_LIST = [
    ('SE_MOVE',  [1]),      # menu / select cursor
    ('SE_OK',    [4]),      # confirm
    ('SE_BACK',  [3]),      # back / cancel
    ('SE_LAY',   [15]),     # a domino is laid
]
SE_LIST += [('SE_CHAIN%d' % k, [16 + k]) for k in range(16)]   # the chain: rising scale, one note per step
SE_LIST += [
    ('SE_TRICK', [36]),     # a trick switch fires (arpeggio)
    ('SE_CLEAR', [0]),      # STAGE CLEAR jingle (the stage's own multi-channel sequence)
    ('SE_FAIL',  [12]),     # GAME OVER (falling melody)
    ('SE_COUNT', [35]),     # 3-2-1 tick
    ('SE_BUMP',  [11]),     # the first domino is bumped, chain starts (chord)
    ('SE_ARM',   [37]),     # a domino lands on a trick pad
    ('SE_GO',    [9]),      # GO!! (the READY beat ends and the run starts)
    ('SE_READY', [5]),      # READY at the run start (stage card confirmed)
    ('SE_HURRY', [14]),     # HURRY UP warning when the day runs low
    ('SE_RANK',  [34]),     # a new best rank on the results screen
    ('SE_NAME',  [39]),     # NAME ENTRY! opens
]


def songs(path):
    s = open(path, 'rb').read()
    n = struct.unpack('<I', s[:4])[0]
    offs = list(struct.unpack('<%dI' % n, s[4:4 + 4 * n])) + [len(s)]
    return [s[offs[i]:offs[i + 1]] for i in range(n)]


def seq_events(q):
    """pQES song -> (tempo, resolution, [(tick, kind, ch, a, b)]); kind 'on', 'off', 'ctrl', 'prog', 'tick'."""
    res = struct.unpack('>H', q[8:10])[0]
    tempo = (q[10] << 16) | (q[11] << 8) | q[12]
    b = q[15:]; i = 0; d = 0; run = None; out = []
    while i < len(b):
        v = 0
        while True:
            c = b[i]; i += 1; v = (v << 7) | (c & 0x7f)
            if not c & 0x80: break
        d += v
        st = b[i]
        if st < 0x80 and run is not None: st = run
        else: i += 1
        if st == 0xff:                             # meta: skip, stop at end of track
            t = b[i]; i += 1; l = 0
            while True:
                c = b[i]; i += 1; l = (l << 7) | (c & 0x7f)
                if not c & 0x80: break
            i += l
            if t == 0x2f: break
            continue
        run = st
        hi = st & 0xf0; ch = st & 15
        if hi == 0x90 or hi == 0x80:
            a, bb = b[i], b[i + 1]; i += 2
            out.append((d, 'on' if (hi == 0x90 and bb > 0) else 'off', ch, a, bb))
        elif hi == 0xb0:
            a, bb = b[i], b[i + 1]; i += 2
            out.append((d, 'ctrl', ch, a, bb))
        elif hi == 0xc0:
            out.append((d, 'prog', ch, b[i], 0)); i += 1
        elif hi == 0xe0:
            i += 2
        elif hi in (0xa0, 0xd0):
            i += 1
        else:
            raise ValueError('unexpected status %02x' % st)
    return tempo, res, out


def load_bank(d):
    vh = open(os.path.join(d, BANK_NAME, BANK_NAME + '.VH'), 'rb').read()
    vb = open(os.path.join(d, BANK_NAME, BANK_NAME + '.VB'), 'rb').read()
    nprog, ntone, nvag = struct.unpack('<HHH', vh[0x12:0x18])
    sz = struct.unpack('<256H', vh[0x820 + nprog * 512:0x820 + nprog * 512 + 512])
    offs = [0] * 256; o = 0
    for i in range(1, nvag + 1):
        offs[i] = o; o += sz[i] * 8
    progs = {}
    for p in range(nprog):
        po = 0x20 + p * 16
        np = vh[po]; mvol = vh[po + 1]
        tones = []
        for t in range(np):
            b = vh[0x820 + p * 512 + t * 32:0x820 + p * 512 + t * 32 + 32]
            tones.append(dict(vol=b[2], pan=b[3], center=b[4], shift=b[5], lo=b[6], hi=b[7],
                              adsr1=b[16] | (b[17] << 8), adsr2=b[18] | (b[19] << 8),
                              vag=struct.unpack('<h', b[22:24])[0]))
        progs[p] = (mvol, tones)
    return progs, sz, offs, vb


def tone_for(progs, p, note):
    mvol, tones = progs[p]
    if not tones: return None
    for t in tones:
        if t['lo'] <= note <= t['hi'] and 0 < t['vag'] < 256: return t
    return min(tones, key=lambda t: abs(t['center'] - note))


def spu_pitch(note, center, shift):
    # 0x1000 = sample rate; one octave is 12 semitones; shift is a fine tune in 1/128 semitone
    v = int(round(4096.0 * (2.0 ** ((note - center + shift / 128.0) / 12.0))))
    return max(64, min(0x3fff, v))


def main():
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    d = sys.argv[1]
    progs, sz, offs, vb = load_bank(d)
    set_songs = songs(os.path.join(d, BANK_NAME, BANK_NAME + '.SET'))

    smps = []            # (vag, adsr1, adsr2) -> table index
    smp_off = {}         # vag -> bank offset
    bank = bytearray()
    ev = []              # engine events
    song_tab = []        # (n, first)

    def smp_index(vag, adsr1, adsr2):
        key = (vag, adsr1, adsr2)
        if key in smps: return smps.index(key)
        if vag not in smp_off:
            while len(bank) % 8: bank.append(0)
            smp_off[vag] = len(bank)
            bank.extend(vb[offs[vag]:offs[vag] + sz[vag] * 8])
        smps.append(key)
        return len(smps) - 1

    for name, sons in SE_LIST:
        first = len(ev)
        for sn in sons:
            q = set_songs[sn]
            tempo, res, raw = seq_events(q)
            if not tempo or not res: raise ValueError('bad header in song %d' % sn)
            us_per_tick = tempo / res
            prog = [0] * 16; ctrl = [127] * 16
            pending = {}              # (ch, note) -> index in ev
            for tick, kind, ch, a, b in raw:
                t = max(0, min(65000, int(round(tick * us_per_tick * 0.00006))))   # ticks -> us -> frames at 60 Hz
                if kind == 'prog': prog[ch] = a; continue
                if kind == 'ctrl':
                    if a == 7: ctrl[ch] = b
                    continue
                if kind == 'on':
                    tone = tone_for(progs, prog[ch], a)
                    if tone is None: continue
                    mvol = progs[prog[ch]][0]
                    vol = int(round(b * ctrl[ch] * tone['vol'] * mvol / (127.0 ** 3)))
                    si = smp_index(tone['vag'], tone['adsr1'], tone['adsr2'])
                    pitch = spu_pitch(a, tone['center'], tone['shift'])
                    pending[(ch, a)] = len(ev)
                    ev.append([t, pitch, ch, 1, si, max(0, min(127, vol))])
                else:
                    k = pending.pop((ch, a), None)
                    if k is None: continue
                    ev.append([max(t, ev[k][0] + 3), ev[k][1], ch, 0, 0, 0])
        song_tab.append((len(ev) - first, first))

    while len(bank) % 16: bank.append(0)

    out = os.path.join(ROOT, 'src', 'se.h')
    with open(out, 'w') as f:
        f.write('/* %s sound effects: generated by tools/make_se.py from the owner\'s disc (%s VAB + SET).\n'
                ' * Do not edit by hand.  SE_EV times are game frames (60 Hz); op 1 = key on, op 0 = key off.\n'
                ' * The sample data is in build_assets_local/se_bank.bin (EXE incbin se_bank_bin). */\n' % (
                    'Mr. Domino 2', BANK_NAME))
        f.write('#ifndef SE_H\n#define SE_H\n')
        f.write('#define SE_BANK_LEN %d\n#define SE_NSMP %d\n#define SE_NSONG %d\n#define SE_NEV %d\n\n' % (
            len(bank), len(smps), len(song_tab), len(ev)))
        f.write('typedef struct { unsigned int off; unsigned short len, adsr1, adsr2; } se_smp_t;\n')
        f.write('typedef struct { unsigned short t, pitch; unsigned char ch, op, smp, vol; } se_ev_t;\n')
        f.write('typedef struct { unsigned short n, first; } se_song_t;\n')
        f.write('#ifndef SE_LEN_ONLY\n')
        f.write('static const se_smp_t SE_SMP[SE_NSMP] = {\n')
        for (vag, a1, a2) in smps:
            f.write('    {%d, %d, 0x%04x, 0x%04x},\n' % (smp_off[vag], sz[vag] * 8, a1, a2))
        f.write('};\nstatic const se_ev_t SE_EV[SE_NEV] = {\n')
        for (t, pitch, ch, op, si, vol) in ev:
            f.write('    {%d, %d, %d, %d, %d, %d},\n' % (t, pitch, ch, op, si, vol))
        f.write('};\nstatic const se_song_t SE_SONG[SE_NSONG] = {\n')
        for (n, first) in song_tab:
            f.write('    {%d, %d},\n' % (n, first))
        f.write('};\nenum { ' + ', '.join('%s = %d' % (nm, i) for i, (nm, _) in enumerate(SE_LIST)) + ' };\n')
        f.write('#endif\n#endif\n')
    os.makedirs(os.path.join(ROOT, 'build_assets_local'), exist_ok=True)
    open(os.path.join(ROOT, 'build_assets_local', 'se_bank.bin'), 'wb').write(bank)
    print('se: %d songs, %d events, %d samples, bank %d bytes -> src/se.h, build_assets_local/se_bank.bin' % (
        len(song_tab), len(ev), len(smps), len(bank)))


if __name__ == '__main__':
    main()
