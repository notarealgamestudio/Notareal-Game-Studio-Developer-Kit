#!/usr/bin/env python3
"""Precomputed HDMA tables: Mode 7 perspective matrices (32 headings), sky gradients, depth fog, sine table."""
import os, math, struct, sys
sys.path.insert(0, os.path.dirname(__file__))
from gfxlib import rgb15, hexc
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, 'build')
SPLIT = 104         # mode 1 above, mode 7 below
HORIZON = 96
H, F = 40.0, 128.0
NA = 32
def s16(v):
    v = int(round(v * 256)); v = max(-32768, min(32767, v)); return v & 0xFFFF
def table(vals):  # vals: list of (w1,w2) per line for lines SPLIT..223 ; returns HDMA mode-3 table
    out = bytearray([SPLIT & 0x7F]) + bytes(4)
    lines = 224 - SPLIT
    i = 0
    while i < lines:
        n = min(127, lines - i)
        out.append(0x80 | n)
        for k in range(i, i + n):
            a, b = vals[k]; out += struct.pack('<HH', a, b)
        i += n
    out.append(0)
    return bytes(out)
ab_all, cd_all = [], []
for ang in range(NA):
    th = ang * 2 * math.pi / NA
    ab, cd = [], []
    for y in range(SPLIT, 224):
        dy = y - HORIZON
        P = H / dy; Q = F * H / (dy * dy)
        ab.append((s16(P * math.cos(th)), s16(Q * math.sin(th))))
        cd.append((s16(P * math.sin(th)), s16(-Q * math.cos(th))))
    ab_all.append(table(ab)); cd_all.append(table(cd))
sz = len(ab_all[0])
blob = b''.join(ab_all[i] + cd_all[i] for i in range(NA))
half = (NA // 2) * sz * 2
open(os.path.join(B, 'm7tab_a.bin'), 'wb').write(blob[:half])
open(os.path.join(B, 'm7tab_b.bin'), 'wb').write(blob[half:])
# depth fog (COLDATA all channels) for mode 7 region; top part no fog
fog = bytearray([SPLIT & 0x7F, 0xE0])
lines = []
for y in range(SPLIT, 224):
    t = (y - SPLIT) / (224 - SPLIT)
    lines.append(0xE0 | int(max(0, 12 * (1 - t) ** 3)))
i = 0
while i < len(lines):
    n = min(127, len(lines) - i); fog.append(0x80 | n); fog += bytes(lines[i:i + n]); i += n
fog.append(0)
open(os.path.join(B, 'm7fog.bin'), 'wb').write(bytes(fog))
# sky gradients for mode-7 top area: CGRAM colour 0 per line (mode 3: addr,addr,lo,hi) over 0..SPLIT-1
def sky_table(keys, nlines):
    out = bytearray(); i = 0
    vals = []
    for y in range(nlines):
        f = y / max(1, nlines - 1) * (len(keys) - 1); k = int(f); fr = f - k
        a, b = keys[k], keys[min(k + 1, len(keys) - 1)]
        c = tuple(int(a[j] + (b[j] - a[j]) * fr) for j in range(3)); v = rgb15(c)
        vals.append(v)
    while i < nlines:
        n = min(127, nlines - i); out.append(0x80 | n)
        for k in range(i, i + n): out += bytes([0, 0, vals[k] & 0xFF, vals[k] >> 8])
        i += n
    return out
title_sky = sky_table([hexc(h) for h in ['04040a', '140814', '3a0e14', '7a1c18', 'b03a1c']], SPLIT)
title_sky += bytes([1, 0, 0, 0, 0, 0])   # line SPLIT: backdrop black
open(os.path.join(B, 'sky_title.bin'), 'wb').write(bytes(title_sky))
hub_sky = sky_table([hexc(h) for h in ['06080e', '0e1420', '1a2434', '2a3444', '3a3a3a']], SPLIT) + bytes([1, 0, 0, 0, 0, 0])
open(os.path.join(B, 'sky_hub.bin'), 'wb').write(bytes(hub_sky))
# side-scroll sky tables from per-theme line colours (bg_<theme>_sky.bin: 224 words)
for name in ['checkpoint', 'subway', 'city', 'airbase', 'hive', 'alien']:
    raw = open(os.path.join(B, 'bg_%s_sky.bin' % name), 'rb').read()
    vals = [raw[i] | (raw[i + 1] << 8) for i in range(0, 448, 2)]
    out = bytearray(); i = 0
    while i < 224:
        n = min(127, 224 - i); out.append(0x80 | n)
        for k in range(i, i + n): out += bytes([0, 0, vals[k] & 0xFF, vals[k] >> 8])
        i += n
    out.append(0)
    open(os.path.join(B, 'sky_%s.bin' % name), 'wb').write(bytes(out))
# mode switch tables (BGMODE and TM) for mode-7 split scenes
open(os.path.join(B, 'm7mode.bin'), 'wb').write(bytes([SPLIT, 0x09, 1, 0x07, 0]))
open(os.path.join(B, 'm7tm.bin'), 'wb').write(bytes([SPLIT, 0x14, 1, 0x11, 0]))
# sine table 256 entries, signed 8.8 scaled to +-127 (s8) -> stored as words
sin = bytearray()
for i in range(256):
    v = int(round(math.sin(i * 2 * math.pi / 256) * 127)) & 0xFFFF; sin += struct.pack('<H', v)
open(os.path.join(B, 'sine.bin'), 'wb').write(bytes(sin))
with open(os.path.join(B, 'tables.inc'), 'w') as f:
    f.write('M7_TABLE_SIZE = %d\nM7_ANGLES = %d\nM7_SPLIT = %d\nM7_HORIZON = %d\n' % (sz, NA, SPLIT, HORIZON))
print('m7 table size', sz, 'total', len(blob))
