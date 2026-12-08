#!/usr/bin/env python3
"""WP-7.8: one page per game under docs/games/, seeded from the README table and the golden emulator frames (ds/tests/golden).
Run from repo root: python3 ds/tools/gen_game_pages.py"""
import os, re, shutil
ROOT = os.path.abspath(os.path.join(os.path.dirname(__file__), '..', '..')); G = os.path.join(ROOT, 'ds', 'tests', 'golden'); OUT = os.path.join(ROOT, 'docs', 'games')
os.makedirs(os.path.join(OUT, 'img'), exist_ok=True)
GOLD = {'Somari Maker': 'somari_maker', 'Tony Soprano Pro Skater - Glorified Crew': 'tony_soprano_pro_skater', 'Moonlight Holler DS': 'moonlight_holler_ds', 'Cosmos Keeper': 'cosmos_keeper_stage1'}
ENG = {'Somari Maker': 'ds/engine/maker2d', 'Tony Soprano Pro Skater - Glorified Crew': 'ds/engine/skate3d', 'Moonlight Holler DS': 'ds/engine/moonlight3d', 'Cosmos Keeper': 'ds/engine/godsim'}
rows = [l for l in open(os.path.join(ROOT, 'README.md')).read().split('\n') if l.startswith('| ') and l.count('|') >= 5 and not l.startswith('| Game') and '---' not in l]
idx = ['# Games', '', 'One page per game. Screens are emulator captures (DeSmuME) of the title and first moments; nothing here has been checked on a real handheld.', '']
for r in rows:
    c = [x.strip() for x in r.strip('|').split('|')]; name, console, what, plan = c[0], c[1], c[2], c[3]
    slug = re.sub(r'[^a-z0-9]+', '_', name.lower()).strip('_'); pm = re.search(r'\]\(([^)]+)\)', plan); lines = ['# ' + name, '', f'**{console}.** {what[0].upper() + what[1:]}.', '']
    if name in GOLD:
        lines += ['## Screens (emulator captures)', '']
        for f in (100, 450, 900):
            src = os.path.join(G, f'{GOLD[name]}_{f:05d}.png')
            if os.path.exists(src): shutil.copy(src, os.path.join(OUT, 'img', f'{slug}_{f}.png')); lines.append(f'![{name} frame {f}](img/{slug}_{f}.png)')
        lines.append('')
    if name in ENG: lines += ['## Build and source', '', f'Engine: `{ENG[name]}`. Build with `make` in that folder (BlocksDS for DS).', '']
    if pm: lines += ['## Plan', '', f'[{pm.group(1)}](../../{pm.group(1)})', '']
    open(os.path.join(OUT, slug + '.md'), 'w').write('\n'.join(lines)); idx.append(f'- [{name}]({slug}.md) ({console})')
open(os.path.join(OUT, 'README.md'), 'w').write('\n'.join(idx) + '\n'); print(len(rows), 'pages')
