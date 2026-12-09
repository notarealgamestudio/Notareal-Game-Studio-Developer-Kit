#!/usr/bin/env python3
"""Korean text pack: 16x16 Hangul glyphs (2bpp, same colours as the 8x8 font: 1 body, 2 shadow) rendered from
Noto Sans CJK KR, Korean strings encoded as ASCII + 2-byte glyph codes ($80|hi, lo), dialogue scripts re-wrapped
for the larger Korean dialogue box, and a lookup table English string address -> Korean string address.
The table must be sorted by address for the runtime binary search: pass --sym build/hounds.sym (second pass).
Usage: make_korean.py [--sym build/hounds.sym]"""
import os, sys, re
KO_BANK = 118          # the Korean text bank (glyph banks follow); keep above the asset banks
import numpy as np
from PIL import Image, ImageDraw, ImageFont
sys.path.insert(0, os.path.dirname(__file__))
from gfxlib import tile_bytes
import ko_text
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
B = os.path.join(ROOT, 'build'); PREV = os.path.join(B, 'preview')
FONT = '/usr/share/fonts/opentype/noto/NotoSansCJK-Black.ttc'
DLG_COLS = 26          # dialogue text width in 8px columns (a syllable takes 2)
DLG_LINES = 3

# ------------------------------------------------------------------ English scripts (speaker sequence per label)
def english_scripts():
    out = {}
    for fn in [os.path.join(B, 'text.s'), os.path.join(ROOT, 'src', 'data.s')]:
        cur = None
        for line in open(fn, encoding='utf-8'):
            m = re.match(r'^(\w+):\s*$', line)
            if m: cur = m.group(1); continue
            if cur and line.strip().startswith('.db'):
                body = line.strip()[3:].strip()
                if body.startswith('$FF'): out.setdefault(cur, []); continue
                m2 = re.match(r'^(\d+),\s*"', body)
                if m2 and cur in ko_text.SCRIPTS: out.setdefault(cur, []).append(int(m2.group(1)))
            elif line.strip() and not line.strip().startswith(';'):
                cur = None if not line.startswith(' ') else cur
    return out

def labels_in_sources():
    labs = set()
    for fn in ['src/data.s', 'src/rooms.s']:
        for l in open(os.path.join(ROOT, fn), encoding='utf-8'):
            m = re.match(r'^(\w+):', l)
            if m: labs.add(m.group(1))
    for l in open(os.path.join(B, 'text.s'), encoding='utf-8'):
        m = re.match(r'^(\w+):', l)
        if m: labs.add(m.group(1))
    return labs

# ------------------------------------------------------------------ glyphs
glyphs = []; gid = {}
def g_of(ch):
    if ch not in gid: gid[ch] = len(glyphs); glyphs.append(ch)
    return gid[ch]

def enc(s):
    b = bytearray()
    for ch in s:
        o = ord(ch)
        if ch == '\n': b.append(10)
        elif o < 0x80: b.append(o)
        else:
            g = g_of(ch); b += bytes([0x80 | (g >> 8), g & 0xFF])
    return bytes(b)

def width(s):
    return sum(1 if ord(c) < 0x80 else 2 for c in s)

def wrap_ko(s, cols):
    """word wrap on spaces; a syllable is 2 columns, ASCII 1"""
    words = s.split(' '); lines = []; cur = ''
    for w in words:
        t = (cur + ' ' + w) if cur else w
        if width(t) <= cols: cur = t
        else:
            if cur: lines.append(cur)
            while width(w) > cols:            # very long word: hard split
                k = 0; acc = 0
                while acc + (1 if ord(w[k]) < 0x80 else 2) <= cols: acc += 1 if ord(w[k]) < 0x80 else 2; k += 1
                lines.append(w[:k]); w = w[k:]
            cur = w
    if cur: lines.append(cur)
    return lines

def render_glyph(ch, font):
    im = Image.new('L', (32, 32), 0); d = ImageDraw.Draw(im)
    d.text((16, 16), ch, font=font, fill=255, anchor='mm')
    a = np.array(im)
    ys, xs = np.where(a > 60)
    if len(xs) == 0: return np.zeros((16, 16), int)
    # centre the ink in a 15x15 box (leaves a pixel for the shadow)
    cx, cy = (xs.min() + xs.max() + 1) // 2, (ys.min() + ys.max() + 1) // 2
    crop = a[max(0, cy - 8):cy + 8, max(0, cx - 8):cx + 8]
    body = np.zeros((16, 16), bool)
    body[:crop.shape[0], :crop.shape[1]] = crop > 125
    body = body[:15, :15]
    out = np.zeros((16, 16), int)
    sh = np.zeros((16, 16), bool); sh[1:16, 1:16] = body
    out[sh] = 2
    out[:15, :15][body] = 1
    return out

def main():
    sym = None
    if '--sym' in sys.argv:
        fn = sys.argv[sys.argv.index('--sym') + 1]
        if os.path.exists(fn):
            sym = {}
            for l in open(fn):
                p = l.split()
                if len(p) == 2: sym[p[1]] = int(p[0], 16)
    have = labels_in_sources()
    spk = english_scripts()
    entries = []      # (english label, korean label, bytes)
    for lab, ko in list(ko_text.UI.items()) + list(ko_text.GEN.items()):
        if lab not in have: print('  (skip, no label)', lab); continue
        entries.append((lab, 'ko_' + lab, enc(ko) + b'\x00'))
    for lab, lines in ko_text.SCRIPTS.items():
        if lab not in have: print('  (skip, no script)', lab); continue
        sp = spk.get(lab, [])
        if len(sp) != len(lines):
            print('  script %s: %d speakers vs %d lines' % (lab, len(sp), len(lines)))
        b = bytearray()
        for k, line in enumerate(lines):
            who = sp[k] if k < len(sp) else (sp[-1] if sp else 0)
            wl = wrap_ko(line, DLG_COLS)
            for p in range(0, len(wl), DLG_LINES):          # long lines become extra pages, same speaker
                b.append(who); b += enc('\n'.join(wl[p:p + DLG_LINES])); b.append(0)
        b.append(0xFF)
        entries.append((lab, 'ko_' + lab, bytes(b)))
    # glyph bitmaps
    font = ImageFont.truetype(FONT, 14, index=1)
    bm = [render_glyph(ch, font) for ch in glyphs]
    gl = b''.join(tile_bytes(g[ty * 8:ty * 8 + 8, tx * 8:tx * 8 + 8], 2) for g in bm for ty in range(2) for tx in range(2))
    chunks = [gl[i:i + 32768] for i in range(0, len(gl), 32768)] or [b'']
    for i, c in enumerate(chunks): open(os.path.join(B, 'ko_gl%d.bin' % i), 'wb').write(c)
    # lookup table order
    if sym:
        entries.sort(key=lambda e: sym.get(e[0], 0xFFFFFF))
    asm = ['; generated by make_korean.py (%d strings, %d glyphs)' % (len(entries), len(glyphs)),
           'KO_N = %d' % len(entries), 'KO_GLYPHS = %d' % len(glyphs), 'KO_SORTED = %d' % (1 if sym else 0), 'ko_map:']
    for e, k, _ in entries: asm.append('  .dl %s, %s' % (e, k))
    for e, k, b in entries:
        asm.append('%s:' % k); asm.append('  .db ' + ','.join('$%02X' % v for v in b))
    open(os.path.join(B, 'korean.s'), 'w').write('\n'.join(asm) + '\n')
    gasm = []
    for i in range(4):
        gasm.append('.bank %d' % (KO_BANK + 1 + i)); gasm.append('.org $8000')
        gasm.append('ko_gl%d:' % i)
        if i < len(chunks): gasm.append('  .incbin "../build/ko_gl%d.bin"' % i)
    open(os.path.join(B, 'korean_gl.s'), 'w').write('\n'.join(gasm) + '\n')
    # preview sheet
    os.makedirs(PREV, exist_ok=True)
    n = len(bm); cols = 32; rows = (n + cols - 1) // cols
    sheet = np.zeros((rows * 16, cols * 16), int)
    for i, g in enumerate(bm): sheet[(i // cols) * 16:(i // cols) * 16 + 16, (i % cols) * 16:(i % cols) * 16 + 16] = g
    pal = np.array([(20, 20, 30), (240, 240, 230), (60, 60, 70), (200, 160, 40)], np.uint8)
    Image.fromarray(pal[sheet]).resize((cols * 32, rows * 32), Image.NEAREST).save(os.path.join(PREV, 'korean_glyphs.png'))
    print('korean: %d strings, %d glyphs (%d bytes), sorted=%s' % (len(entries), len(glyphs), len(gl), bool(sym)))

if __name__ == '__main__':
    main()
