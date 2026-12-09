#!/usr/bin/env python3
"""Convert any image (PNG/JPG) into an SNES Mode 1 BG1 screen: 256x224, 4bpp tiles,
up to 6 sub-palettes of 15 colours (+ shared black), tile-level palette assignment.
Usage: img2snes.py input.png out_prefix [--fit contain|cover] [--preview out.png]
Outputs out_prefix_chr.bin, out_prefix_map.bin (32x32 words, palettes 2-7), out_prefix_pal.bin (6x16 colours)."""
import sys, os, argparse
import numpy as np
from PIL import Image
from sklearn.cluster import KMeans
sys.path.insert(0, os.path.dirname(__file__))
from gfxlib import tile_bytes, rgb15

W, H = 256, 224
NPAL, FIRST_ROW = 6, 2

def load(path, fit, transparent=(0, 0, 0)):
    im = Image.open(path).convert('RGBA')
    bg = Image.new('RGBA', im.size, transparent + (255,)); bg.alpha_composite(im); im = bg.convert('RGB')
    sw, sh = im.size
    s = min(W / sw, H / sh) if fit == 'contain' else max(W / sw, H / sh)
    nw, nh = max(1, round(sw * s)), max(1, round(sh * s))
    im = im.resize((nw, nh), Image.LANCZOS)
    corner = im.getpixel((0, 0))                      # pad with the artwork's own background colour
    out = Image.new('RGB', (W, H), corner)
    out.paste(im, ((W - nw) // 2, (H - nh) // 2))
    return np.array(out).astype(float)

def to15(a):  # snap to SNES 5-bit colour levels
    return np.round(a / 255 * 31) * (255 / 31)

def convert(path, prefix, fit='contain', preview=None, seed=1, transparent=(0, 0, 0)):
    img = to15(load(path, fit, transparent))
    tiles = img.reshape(H // 8, 8, W // 8, 8, 3).transpose(0, 2, 1, 3, 4).reshape(-1, 64, 3)
    nt = len(tiles)
    # initial palette groups: cluster tiles by mean colour + colourfulness
    feat = np.concatenate([tiles.mean(1), tiles.std(1)], 1)
    grp = KMeans(NPAL, n_init=4, random_state=seed).fit_predict(feat)
    pals = []
    for it in range(6):
        pals = []
        for g in range(NPAL):
            px = tiles[grp == g].reshape(-1, 3)
            px = px[px.sum(1) > 24] if len(px) else px          # pure black uses shared colour 0
            if len(px) < 15:
                cols = np.vstack([px, np.zeros((15 - len(px), 3))]) if len(px) else np.zeros((15, 3))
            else:
                k = KMeans(15, n_init=1, random_state=seed, max_iter=60).fit(px[np.random.default_rng(seed).choice(len(px), min(len(px), 6000), replace=False)])
                cols = k.cluster_centers_
            pals.append(np.vstack([[0, 0, 0], to15(cols)]))
        pals = np.array(pals)                                    # NPAL x 16 x 3
        # reassign each tile to the palette with least error
        err = np.zeros((nt, NPAL))
        for g in range(NPAL):
            d = ((tiles[:, :, None, :] - pals[g][None, None, :, :]) ** 2).sum(-1)   # nt x 64 x 16
            err[:, g] = d.min(-1).sum(-1)
        grp = err.argmin(1)
    # final indexing
    idx = np.zeros((nt, 64), int)
    for t in range(nt):
        d = ((tiles[t][:, None, :] - pals[grp[t]][None, :, :]) ** 2).sum(-1)
        idx[t] = d.argmin(-1)
    chr_list, seen, mp = [bytes(32)], {bytes(64): 0}, []
    for t in range(nt):
        key = bytes(idx[t].astype(np.uint8))
        if key not in seen:
            seen[key] = len(chr_list); chr_list.append(tile_bytes(idx[t].reshape(8, 8), 4))
        tn = seen[key]
        mp.append(tn | ((grp[t] + FIRST_ROW) << 10) if tn else 0)
    assert len(chr_list) <= 1024
    mapb = bytearray()
    for ty in range(32):
        for tx in range(32):
            v = mp[ty * 32 + tx] if ty < 28 else 0
            mapb += bytes([v & 0xFF, v >> 8])
    palb = bytearray()
    for g in range(NPAL):
        for c in pals[g]:
            v = rgb15(tuple(int(x) for x in c)); palb += bytes([v & 0xFF, v >> 8])
    open(prefix + '_chr.bin', 'wb').write(b''.join(chr_list))
    open(prefix + '_map.bin', 'wb').write(bytes(mapb))
    open(prefix + '_pal.bin', 'wb').write(bytes(palb))
    if preview:
        rec = np.zeros((nt, 64, 3))
        for t in range(nt): rec[t] = pals[grp[t]][idx[t]]
        rec = rec.reshape(H // 8, W // 8, 8, 8, 3).transpose(0, 2, 1, 3, 4).reshape(H, W, 3)
        Image.fromarray(rec.astype(np.uint8)).resize((W * 2, H * 2), Image.NEAREST).save(preview)
    return len(chr_list)

if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('src'); ap.add_argument('prefix')
    ap.add_argument('--fit', default='contain'); ap.add_argument('--preview')
    a = ap.parse_args()
    n = convert(a.src, a.prefix, a.fit, a.preview)
    print('%s: %d tiles' % (a.prefix, n))
