"""spin_vert19.py - the degree tier the game displays late in the air for each length of LEFT.

Photographs the trick line at air frame 76 (the frame the landing award shows) for a range of LEFT hold lengths, so the
smallest hold that reaches 180 and the smallest that reaches 360 can be read off one sheet.
"""
import sys

import numpy as np
from PIL import Image, ImageDraw

sys.path.insert(0, '.')
from pg import PG
from desmume.controls import Keys, keymask

HOLDS = [int(a) for a in sys.argv[1:]] or [16, 18, 20, 34, 38, 42, 46]
UP, LT, B = keymask(Keys.KEY_UP), keymask(Keys.KEY_LEFT), keymask(Keys.KEY_B)
p = PG('/tmp/sk8land/spine.dst')
tiles = []

for hold in HOLDS:
    p.emu.savestate.load_file('/tmp/sk8land/spine.dst')
    p.cycle(40)
    for _ in range(4):
        p.tap('A', n=8, gap=30)
    p.emu.input.keypad_add_key(UP)
    p.cycle(112)
    p.emu.input.keypad_add_key(B)
    p.cycle(10)
    p.emu.input.keypad_rm_key(B)
    p.cycle(2)
    p.emu.input.keypad_add_key(LT)
    shot = None
    for f in range(78):
        if f == hold:
            p.emu.input.keypad_rm_key(LT)
        p.cycle(1)
        if f == 76:
            shot = p.emu.screenshot().convert('RGB').crop((0, 160, 256, 192))
    p.emu.input.keypad_rm_key(LT)
    p.emu.input.keypad_rm_key(UP)
    if shot:
        tile = Image.new('RGB', (560, 96), (20, 20, 20))
        tile.paste(shot.resize((512, 64), Image.NEAREST), (44, 8))
        ImageDraw.Draw(tile).text((4, 40), 'N%d' % hold, fill=(255, 255, 0))
        tiles.append(tile)
    print('hold %2d done' % hold)
sheet = Image.new('RGB', (560, 96 * len(tiles)), (0, 0, 0))
for i, t in enumerate(tiles):
    sheet.paste(t, (0, i * 96))
sheet.save('/tmp/sk8land/vsheet4.png')
print('sheet: /tmp/sk8land/vsheet4.png')
