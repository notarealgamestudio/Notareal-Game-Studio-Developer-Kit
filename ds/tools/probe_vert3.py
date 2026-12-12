#!/usr/bin/env python3
"""Probe 3: numbers for a vert air at the +z quarter pipe.
Peak height, air length, speed at the landing, and how long the board takes to swing round after it lands."""
import os, sys
os.environ.setdefault('SDL_VIDEODRIVER', 'dummy'); os.environ.setdefault('SDL_AUDIODRIVER', 'dummy')
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from skatebot import Bot

rom = sys.argv[1] if len(sys.argv) > 1 else 'ds/engine/skate3d/nr_skate3d.nds'
elf = sys.argv[2] if len(sys.argv) > 2 else 'ds/engine/skate3d/build/nr_skate3d.elf'
b = Bot(rom, elf)
b.start_game(1)
AZ = b.get('AZ')


def run(label, z0, spd0, keys_for, frames=220):
    b.place(0.0, z0, 0.0, spd0)
    b.step(2)
    peak = 0.0; airn = 0; land_spd = None; sy_prev = b.get('sy'); jump = 0.0; swing = -1
    for i in range(frames):
        b.step(1, keys_for(i))
        sy = b.get('sy'); air = b.get('air', 'i'); spd = b.get('spd')
        yaw = b.get('yaw'); yw = b.get('yawvis')
        if abs(sy - sy_prev) > jump: jump = abs(sy - sy_prev)
        if sy > peak: peak = sy
        if air: airn += 1
        if air == 0 and land_spd is None:
            land_spd = spd; swing = 0; y0 = yaw; yw0 = yw
        elif swing >= 0 and swing < 40:
            swing += 1
            if abs(yw - yaw) < 1.0 and swing > 1: swing = -2
        sy_prev = sy
    print('%s peak_sy %.2f air_frames %d land_spd %.3f max_sy_step %.2f end sz %.2f spd %.3f yaw %.0f yawvis %.0f swing %s' % (
        label, peak, airn, land_spd if land_spd is not None else -1, jump, b.get('sz'), b.get('spd'), b.get('yaw'), b.get('yawvis'), swing))


run('C run-up', 12.0, 0.20, lambda i: ['UP'])
run('F crouch+ollie+grab', 9.0, 0.24, lambda i: (['UP', 'B'] if i < 8 else (['A'] if 12 < i < 22 else ['UP'])))
run('G slow up the ramp', 11.0, 0.12, lambda i: (['UP', 'B'] if i < 14 else ['UP']))
