"""art_sky.py - sky layers painted once, coloured by time of day in game:
  cloud   (1536x56 u8)  cloud density, scrolls with camera yaw
  hills   (1536 u8)     far tree-line height profile, 2 layers
  rainier (360x80, 2 bytes/px: shade, snow)  Mount Rainier with ridges and glaciers"""
import numpy as np
from artlib import *
SKYW, CLH = 1536, 56
def clouds():
    n = tnoise(CLH, SKYW, 14, 3, 5, 0.55); n2 = tnoise(CLH, SKYW, 40, 4, 2); ys = np.linspace(0, 1, CLH)[:, None]
    d = np.clip((n - 0.50) * 3.2, 0, 1) * (0.55 + 0.9 * np.exp(-((ys - 0.5) / 0.35) ** 2)) * (0.7 + 0.6 * n2); d = np.clip(d, 0, 1)
    edge = np.clip(np.minimum(ys * 6, (1 - ys) * 6), 0, 1); return (d * edge * 255).astype(np.uint8)
def hills():
    xs = np.arange(SKYW); out = []
    for seed, base, amp in ((11, 14, 10), (12, 8, 9)):
        h = base + amp * tnoise(1, SKYW, 24, seed, 4)[0] + 4 * np.abs(np.sin(xs * 0.19 + seed)) * tnoise(1, SKYW, 90, seed + 1, 1)[0]
        out.append(np.clip(h, 0, 60).astype(np.uint8))
    return out
def rainier():
    W, H = 360, 80; xs = np.arange(W); c = W / 2
    prof = 74 * np.exp(-((xs - c) / 78.0) ** 2) ** 0.8 + 26 * np.exp(-((xs - c + 105) / 40.0) ** 2) + 14 * np.exp(-((xs - c - 120) / 36.0) ** 2)
    r = tnoise(1, W, 30, 21, 3)[0]; prof = prof * (0.92 + 0.14 * r); prof[np.abs(xs - c) < 14] += 3 * (1 - np.abs(xs[np.abs(xs - c) < 14] - c) / 14)
    sh = np.zeros((H, W), np.uint8); sn = np.zeros((H, W), np.uint8); rr = tnoise(H, W, 18, 22, 4)
    for x in range(W):
        top = int(H - prof[x]);
        for y in range(max(0, top), H):
            depth = (y - top) / max(1.0, prof[x]); light = 0.55 + 0.45 * (1 if x < c + 10 else 0.55) * (0.8 + 0.4 * rr[y, x]); light *= 1 - 0.25 * depth
            sh[y, x] = int(np.clip(light, 0, 1) * 255); snow = 1.0 if depth < 0.55 else max(0, 1 - (depth - 0.55) / 0.25); snow *= (0.55 + 0.7 * rr[y, x]) if depth > 0.3 else 1; sn[y, x] = int(np.clip(snow, 0, 1) * 255)
    return sh, sn
