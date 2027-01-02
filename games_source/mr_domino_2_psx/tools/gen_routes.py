#!/usr/bin/env python3
"""Rounded-track pass for Mr. Domino 2.

The owner wants the main loops to feel like the original game's circular tracks: a clear, smooth path with no
sharp corners and no sudden change of direction.  Every campaign part's main loop is therefore a smooth rounded
track with no 45-degree corner chamfers (see docs/MR_DOMINO_ORIGINAL_BOARD_AND_TILES.md and the original captures
in shots/orig_events/):
  * the loop is a rounded rectangle (or the Diner's L shape with a 470-unit fillet), a flat floor (no raised
    ramps), with corner arcs big enough that the heading turns only a little every 32-unit track sample,
  * the loop length is a multiple of 100 (and of 32), so the engine's 100-unit board cells (s = 0, 100, ...)
    tile the whole loop with no seam: the board cells follow the curve and each cell is one clear square,
  * the part's own tricks, tiles, intruder and branches are kept (with their values, cutscene moves, icons and
    positions scaled to the new loop lengths); each branch leaves and rejoins on the main tangent through
    cubic fork/join ramps and rounds its interior corners with a 500-unit fillet, like the original's fork
    nodes, so its board cells turn cleanly too,
  * every trick, tile and the intruder stay inside the loop's length; no chamfer tables are emitted.

Run from the project dir:

    python3 tools/gen_routes.py
    python3 tools/gen_stage_art.py
    python3 tools/gen_camera.py
    python3 tools/make_track.py
    python3 tools/stage_data.py
    python3 tools/make_editor_data.py

`--check` verifies the route invariants in stages/*.json without changing anything.
"""
import glob
import json
import math
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import make_track as mt  # noqa: E402

STAGES_DIR = os.path.join(HERE, "..", "stages")
STEP = mt.STEP

ROUTES_BASE = {1: [{'loop': {'kind': 'rounded_rect', 'rect': [-2500, -1850, 2500, 1850], 'r': 650, 'start_x': -1000, 'lane': 220, 'heights': {'mode': 'const', 'y': 0}}, 'tricks': [{'name': 'SODA TOWER', 's': 2016, 'lat': 0, 'prop': 10, 'refund': 70, 'required': True, 'fx': 'topple', 'icon': [8, 30724, 4, 172, 35, 203]}, {'name': 'REGISTER JACKPOT', 's': 4064, 'lat': 90, 'prop': 11, 'refund': 70, 'required': True, 'fx': 'spin', 'icon': [8, 30724, 40, 172, 71, 203]}, {'name': 'CART RUN', 's': 12192, 'lat': 40, 'prop': 12, 'refund': 70, 'required': True, 'fx': 'slide', 'icon': [8, 30724, 76, 172, 107, 203]}, {'name': 'SLUSHIE GEYSER', 's': 14240, 'lat': -40, 'prop': 13, 'refund': 70, 'required': True, 'fx': 'burst', 'icon': [8, 30724, 112, 172, 143, 203]}, {'name': 'FIREWORKS', 's': 10176, 'lat': -70, 'prop': 14, 'refund': 70, 'required': True, 'fx': 'burst', 'icon': [8, 30724, 148, 172, 179, 203]}, {'name': 'ICE CREAM FREEZE', 's': 6080, 'lat': -90, 'prop': 15, 'refund': 70, 'required': False, 'fx': 'hop', 'icon': [8, 30724, 184, 172, 215, 203]}, {'name': 'BARCODE SCAN', 's': 8128, 'lat': 70, 'prop': 16, 'refund': 70, 'required': False, 'fx': 'swing', 'icon': [8, 30724, 220, 172, 251, 203]}], 'tiles': [{'s': 992, 'lat': 0, 'kind': 'recover'}, {'s': 3040, 'lat': 150, 'kind': 'recover'}, {'s': 5088, 'lat': -150, 'kind': 'recover'}, {'s': 7104, 'lat': 150, 'kind': 'reset'}, {'s': 9152, 'lat': -150, 'kind': 'reset'}, {'s': 11168, 'lat': 0, 'kind': 'accel'}, {'s': 13216, 'lat': 150, 'kind': 'decel'}], 'intruder': {'lo': 5700, 'hi': 7700, 'lat': 100}, 'branches': [{'name': 'STOCKROOM DETOUR', 'side': 1, 'points': [[2400, 0], [900, 0], [0, 0], [-900, 0], [-2400, 0]], 'fillet': 0, 'heights': {'mode': 'const', 'y': 0}, 'tricks': [], 'tiles': [{'s': 2496, 'lat': 0, 'kind': 'hint'}]}]}], 2: [{'loop': {'kind': 'rounded_rect', 'rect': [-2600, -1800, 2600, 1800], 'r': 650, 'start_x': -1100, 'lane': 220, 'heights': {'mode': 'const', 'y': 0}}, 'tricks': [{'name': 'JACK IN THE BOX', 's': 2048, 'lat': 0, 'prop': 10, 'refund': 70, 'required': True, 'fx': 'hop', 'icon': [8, 30724, 208, 140, 239, 171]}, {'name': 'WIND-UP ROBOTS', 's': 4128, 'lat': 90, 'prop': 11, 'refund': 70, 'required': True, 'fx': 'slide', 'icon': [8, 30724, 4, 208, 35, 239]}, {'name': 'TRAIN SET', 's': 6176, 'lat': -90, 'prop': 12, 'refund': 70, 'required': True, 'fx': 'slide', 'icon': [8, 30724, 40, 208, 71, 239]}, {'name': 'BLOCK TOWER', 's': 8256, 'lat': 70, 'prop': 13, 'refund': 70, 'required': True, 'fx': 'topple', 'icon': [8, 30724, 76, 208, 107, 239]}, {'name': 'ROCKING HORSE', 's': 14432, 'lat': -40, 'prop': 14, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [8, 30724, 112, 208, 143, 239]}, {'name': 'TEDDY TOSS', 's': 12384, 'lat': 40, 'prop': 15, 'refund': 70, 'required': True, 'fx': 'burst', 'icon': [8, 30724, 148, 208, 179, 239]}, {'name': 'YO-YO', 's': 10304, 'lat': -70, 'prop': 16, 'refund': 70, 'required': False, 'fx': 'hop', 'icon': [8, 30724, 184, 208, 215, 239]}], 'tiles': [{'s': 1024, 'lat': 0, 'kind': 'recover'}, {'s': 3072, 'lat': 150, 'kind': 'recover'}, {'s': 5152, 'lat': -150, 'kind': 'recover'}, {'s': 7200, 'lat': 150, 'kind': 'reset'}, {'s': 9280, 'lat': -150, 'kind': 'reset'}, {'s': 11328, 'lat': 0, 'kind': 'accel'}, {'s': 13408, 'lat': 150, 'kind': 'decel'}], 'intruder': {'lo': 5700, 'hi': 7700, 'lat': 100}, 'branches': [{'name': 'SHELF CLIMB', 'side': 1, 'points': [[1100, -1800], [1100, -900], [-1100, -900], [-1100, -1800]], 'fillet': 250, 'heights': {'mode': 'knots', 'knots': [[0, 0], [900, 300], [1888, 600], [2876, 300], [3776, 0]]}, 'tricks': [{'name': 'SPINNING TOP', 's': 1888, 'lat': 0, 'prop': 17, 'refund': 70, 'required': False, 'fx': 'spin', 'icon': [8, 30724, 220, 208, 251, 239]}], 'tiles': [{'s': 928, 'lat': 0, 'kind': 'hint'}]}]}], 3: [{'loop': {'kind': 'waypoints', 'points': [[-2700, 2160], [2700, 2160], [2700, 270], [540, 270], [540, -2565], [-2700, -2565]], 'fillet': 450, 'start_x': -1000, 'lane': 220, 'heights': {'mode': 'const', 'y': 0}}, 'tricks': [{'name': 'TOASTER POP', 's': 1888, 'lat': 0, 'prop': 10, 'refund': 70, 'required': True, 'fx': 'hop', 'icon': [8, 30724, 120, 4, 151, 35]}, {'name': 'KETTLE WHISTLE', 's': 3808, 'lat': 90, 'prop': 11, 'refund': 70, 'required': True, 'fx': 'hop', 'icon': [8, 30724, 156, 4, 187, 35]}, {'name': 'PANCAKE FLIP', 's': 5728, 'lat': -90, 'prop': 12, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [8, 30724, 192, 4, 223, 35]}, {'name': 'PLATE STACK', 's': 7616, 'lat': 70, 'prop': 13, 'refund': 70, 'required': True, 'fx': 'topple', 'icon': [8, 30724, 4, 40, 35, 71]}, {'name': 'KETCHUP SQUIRT', 's': 15264, 'lat': 100, 'prop': 14, 'refund': 70, 'required': True, 'fx': 'burst', 'icon': [8, 30724, 40, 40, 71, 71]}, {'name': 'FRIDGE DOOR', 's': 17184, 'lat': 0, 'prop': 15, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [8, 30724, 76, 40, 107, 71]}, {'name': 'BLENDER SPIN', 's': 13344, 'lat': -40, 'prop': 16, 'refund': 70, 'required': True, 'fx': 'spin', 'icon': [8, 30724, 112, 40, 143, 71]}, {'name': 'MOP BUCKET', 's': 9536, 'lat': -70, 'prop': 17, 'refund': 70, 'required': False, 'fx': 'slide', 'icon': [8, 30724, 148, 40, 179, 71]}, {'name': 'EGG CRACK', 's': 11456, 'lat': 40, 'prop': 18, 'refund': 70, 'required': False, 'fx': 'hop', 'icon': [8, 30724, 184, 40, 215, 71]}], 'tiles': [{'s': 928, 'lat': 0, 'kind': 'recover'}, {'s': 2848, 'lat': 150, 'kind': 'recover'}, {'s': 4768, 'lat': -150, 'kind': 'recover'}, {'s': 6656, 'lat': 150, 'kind': 'reset'}, {'s': 8576, 'lat': -150, 'kind': 'reset'}, {'s': 10496, 'lat': 0, 'kind': 'accel'}, {'s': 12416, 'lat': 150, 'kind': 'decel'}, {'s': 14304, 'lat': -150, 'kind': 'hint'}], 'intruder': {'lo': 6600, 'hi': 8600, 'lat': 100}, 'branches': []}], 4: [{'loop': {'kind': 'rounded_rect', 'rect': [-2550, -2150, 2550, 2150], 'r': 650, 'start_x': -1000, 'lane': 220, 'heights': {'mode': 'const', 'y': 0}}, 'tricks': [{'name': 'PINBALL FLIPPER', 's': 1824, 'lat': 0, 'prop': 9, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [10, 30724, 216, 40, 247, 71]}, {'name': 'CLAW MACHINE', 's': 3680, 'lat': 90, 'prop': 10, 'refund': 70, 'required': True, 'fx': 'rise', 'icon': [10, 30724, 4, 76, 35, 107]}, {'name': 'DANCE PAD', 's': 5536, 'lat': -90, 'prop': 11, 'refund': 70, 'required': True, 'fx': 'spin', 'icon': [10, 30724, 40, 76, 71, 107]}, {'name': 'AIR HOCKEY', 's': 7392, 'lat': 70, 'prop': 12, 'refund': 70, 'required': True, 'fx': 'slide', 'icon': [10, 30724, 76, 76, 107, 107]}, {'name': 'BOWLING ALLEY', 's': 14816, 'lat': 100, 'prop': 17, 'refund': 70, 'required': True, 'fx': 'slide', 'icon': [10, 30724, 112, 76, 143, 107]}, {'name': 'WHACK-A-MOLE', 's': 16672, 'lat': 0, 'prop': 13, 'refund': 70, 'required': True, 'fx': 'hop', 'icon': [10, 30724, 148, 76, 179, 107]}, {'name': 'HIGH-SCORE BOARD', 's': 12960, 'lat': -40, 'prop': 14, 'refund': 70, 'required': True, 'fx': 'spin', 'icon': [10, 30724, 184, 76, 215, 107]}, {'name': 'CHANGE MACHINE', 's': 9248, 'lat': -70, 'prop': 15, 'refund': 70, 'required': False, 'fx': 'burst', 'icon': [10, 30724, 220, 76, 251, 107]}, {'name': 'JOYSTICK', 's': 11104, 'lat': 40, 'prop': 16, 'refund': 70, 'required': False, 'fx': 'swing', 'icon': [10, 30724, 4, 112, 35, 143]}], 'tiles': [{'s': 896, 'lat': 0, 'kind': 'recover'}, {'s': 2752, 'lat': 150, 'kind': 'recover'}, {'s': 4608, 'lat': -150, 'kind': 'recover'}, {'s': 6464, 'lat': 150, 'kind': 'reset'}, {'s': 8320, 'lat': -150, 'kind': 'reset'}, {'s': 10176, 'lat': 0, 'kind': 'accel'}, {'s': 12032, 'lat': 150, 'kind': 'decel'}, {'s': 13888, 'lat': -150, 'kind': 'hint'}], 'intruder': {'lo': 6400, 'hi': 8400, 'lat': 100}, 'branches': []}], 5: [{'loop': {'kind': 'rounded_rect', 'rect': [-4400, -1000, 4400, 1000], 'r': 900, 'start_x': -2200, 'lane': 220, 'heights': {'mode': 'const', 'y': 0}}, 'tricks': [{'name': 'SANDCASTLE WAVE', 's': 1984, 'lat': 0, 'prop': 10, 'refund': 70, 'required': True, 'fx': 'topple', 'icon': [8, 30724, 140, 4, 171, 35]}, {'name': 'BEACH BALL', 's': 4000, 'lat': 90, 'prop': 11, 'refund': 70, 'required': True, 'fx': 'hop', 'icon': [8, 30724, 176, 4, 207, 35]}, {'name': 'ICE CREAM CART', 's': 6016, 'lat': -90, 'prop': 12, 'refund': 70, 'required': True, 'fx': 'slide', 'icon': [8, 30724, 212, 4, 243, 35]}, {'name': 'SURFBOARD SLIDE', 's': 8000, 'lat': 70, 'prop': 13, 'refund': 70, 'required': True, 'fx': 'slide', 'icon': [8, 30724, 4, 72, 35, 103]}, {'name': 'DECK CHAIR FOLD', 's': 16032, 'lat': 100, 'prop': 14, 'refund': 70, 'required': True, 'fx': 'topple', 'icon': [8, 30724, 40, 72, 71, 103]}, {'name': 'PIER CRANE', 's': 18048, 'lat': 0, 'prop': 15, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [8, 30724, 76, 72, 107, 103]}, {'name': 'GULL SWARM', 's': 14016, 'lat': -40, 'prop': 16, 'refund': 70, 'required': True, 'fx': 'burst', 'icon': [8, 30724, 112, 72, 143, 103]}, {'name': 'HOT DOG STAND', 's': 10016, 'lat': -70, 'prop': 17, 'refund': 70, 'required': False, 'fx': 'spin', 'icon': [8, 30724, 148, 72, 179, 103]}, {'name': 'LIFEGUARD CHAIR', 's': 12032, 'lat': 40, 'prop': 18, 'refund': 70, 'required': False, 'fx': 'rise', 'icon': [8, 30724, 184, 72, 215, 103]}], 'tiles': [{'s': 992, 'lat': 0, 'kind': 'recover'}, {'s': 3008, 'lat': 150, 'kind': 'recover'}, {'s': 4992, 'lat': -150, 'kind': 'recover'}, {'s': 7008, 'lat': 150, 'kind': 'reset'}, {'s': 9024, 'lat': -150, 'kind': 'reset'}, {'s': 11008, 'lat': 0, 'kind': 'accel'}, {'s': 13024, 'lat': 150, 'kind': 'decel'}, {'s': 15040, 'lat': -150, 'kind': 'hint'}], 'intruder': {'lo': 7000, 'hi': 9000, 'lat': 100}, 'branches': [{'name': 'SAND RAMP', 'side': 1, 'points': [[-1700, 1000], [-1700, 1800], [1700, 1800], [1700, 1000]], 'fillet': 300, 'heights': {'mode': 'knots', 'knots': [[0, 0], [900, 300], [2300, 300], [3640, 0]]}, 'tricks': [], 'tiles': []}]}], 6: [{'loop': {'kind': 'rounded_rect', 'rect': [-3350, -2350, 3350, 2350], 'r': 800, 'start_x': -1600, 'lane': 220, 'heights': {'mode': 'const', 'y': 0}}, 'tricks': [{'name': 'TURNSTILE SPIN', 's': 1920, 'lat': 0, 'prop': 10, 'refund': 70, 'required': True, 'fx': 'spin', 'icon': [8, 30724, 4, 144, 35, 175]}, {'name': 'DEPARTURE BOARD', 's': 3872, 'lat': 90, 'prop': 11, 'refund': 70, 'required': True, 'fx': 'spin', 'icon': [8, 30724, 40, 144, 71, 175]}, {'name': 'TICKET PUNCH', 's': 5824, 'lat': -90, 'prop': 12, 'refund': 70, 'required': True, 'fx': 'hop', 'icon': [8, 30724, 76, 144, 107, 175]}, {'name': 'LUGGAGE CART', 's': 7776, 'lat': 70, 'prop': 13, 'refund': 70, 'required': True, 'fx': 'slide', 'icon': [8, 30724, 112, 144, 143, 175]}, {'name': 'SIGNAL ARM', 's': 9728, 'lat': -70, 'prop': 14, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [8, 30724, 148, 144, 179, 175]}, {'name': 'PLATFORM CLOCK', 's': 17536, 'lat': 0, 'prop': 15, 'refund': 70, 'required': True, 'fx': 'spin', 'icon': [8, 30724, 184, 144, 215, 175]}, {'name': 'MODEL LOCOMOTIVE', 's': 19488, 'lat': 90, 'prop': 16, 'refund': 70, 'required': True, 'fx': 'slide', 'icon': [8, 30724, 220, 144, 251, 175]}, {'name': 'BUFFER STOP', 's': 15584, 'lat': 100, 'prop': 17, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [8, 30724, 4, 180, 35, 211]}, {'name': 'PORTER BELL', 's': 11680, 'lat': 40, 'prop': 18, 'refund': 70, 'required': False, 'fx': 'hop', 'icon': [8, 30724, 40, 180, 71, 211]}, {'name': 'STEAM VENT', 's': 13632, 'lat': -40, 'prop': 19, 'refund': 70, 'required': False, 'fx': 'burst', 'icon': [8, 30724, 76, 180, 107, 211]}], 'tiles': [{'s': 960, 'lat': 0, 'kind': 'recover'}, {'s': 2912, 'lat': 150, 'kind': 'recover'}, {'s': 4864, 'lat': -150, 'kind': 'recover'}, {'s': 6816, 'lat': 150, 'kind': 'recover'}, {'s': 8768, 'lat': -150, 'kind': 'reset'}, {'s': 10720, 'lat': 0, 'kind': 'reset'}, {'s': 12640, 'lat': 150, 'kind': 'accel'}, {'s': 14592, 'lat': -150, 'kind': 'decel'}, {'s': 16544, 'lat': 150, 'kind': 'hint'}], 'intruder': {'lo': 7500, 'hi': 9500, 'lat': 100}, 'branches': [{'name': 'FOOTBRIDGE', 'side': 1, 'points': [[1600, -2350], [1600, -1500], [-1600, -1500], [-1600, -2350]], 'fillet': 300, 'heights': {'mode': 'knots', 'knots': [[0, 0], [900, 300], [3000, 300], [4200, 0]]}, 'tricks': [], 'tiles': []}]}], 7: [{'loop': {'kind': 'rounded_rect', 'rect': [-1100, -800, 1100, 800], 'r': 300, 'start_x': -500, 'lane': 220, 'heights': {'mode': 'const', 'y': 0}}, 'tricks': [{'name': 'CONVEYOR BELT', 's': 1184, 'lat': 0, 'prop': 10, 'refund': 70, 'required': True, 'fx': 'slide', 'icon': [10, 30724, 204, 4, 235, 35]}, {'name': 'SORTING ARM', 's': 2368, 'lat': 90, 'prop': 11, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [10, 30724, 4, 104, 35, 135]}, {'name': 'PAINT SPRAY', 's': 3552, 'lat': -90, 'prop': 12, 'refund': 70, 'required': True, 'fx': 'burst', 'icon': [10, 30724, 40, 104, 71, 135]}, {'name': 'PACKING CRATE', 's': 4736, 'lat': 70, 'prop': 13, 'refund': 70, 'required': True, 'fx': 'hop', 'icon': [10, 30724, 76, 104, 107, 135]}, {'name': 'STACKER', 's': 5920, 'lat': -70, 'prop': 14, 'refund': 70, 'required': True, 'fx': 'rise', 'icon': [10, 30724, 112, 104, 143, 135]}], 'tiles': [{'s': 384, 'lat': 0, 'kind': 'recover'}, {'s': 1568, 'lat': 150, 'kind': 'recover'}, {'s': 2944, 'lat': -150, 'kind': 'recover'}, {'s': 4128, 'lat': 150, 'kind': 'reset'}, {'s': 5312, 'lat': -150, 'kind': 'reset'}, {'s': 6496, 'lat': 0, 'kind': 'accel'}, {'s': 768, 'lat': 150, 'kind': 'decel'}, {'s': 1952, 'lat': -150, 'kind': 'hint'}], 'intruder': {'lo': 2400, 'hi': 4400, 'lat': 100}, 'branches': []}, {'loop': {'kind': 'rounded_rect', 'rect': [-1150, -800, 1050, 850], 'r': 300, 'start_x': -500, 'lane': 220, 'heights': {'mode': 'const', 'y': 0}}, 'tricks': [{'name': 'KILN DOOR', 's': 1184, 'lat': 0, 'prop': 15, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [10, 30724, 148, 104, 179, 135]}, {'name': 'STEAM VENT', 's': 2400, 'lat': 90, 'prop': 16, 'refund': 70, 'required': True, 'fx': 'burst', 'icon': [10, 30724, 184, 104, 215, 135]}, {'name': 'STAMPING PRESS', 's': 3584, 'lat': -90, 'prop': 17, 'refund': 70, 'required': True, 'fx': 'hop', 'icon': [10, 30724, 220, 104, 251, 135]}, {'name': 'QUALITY ARM', 's': 4800, 'lat': 70, 'prop': 18, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [10, 30724, 4, 140, 35, 171]}, {'name': 'PALLET LIFT', 's': 5984, 'lat': -70, 'prop': 19, 'refund': 70, 'required': True, 'fx': 'rise', 'icon': [10, 30724, 40, 140, 71, 171]}], 'tiles': [{'s': 384, 'lat': 0, 'kind': 'recover'}, {'s': 1600, 'lat': 150, 'kind': 'recover'}, {'s': 2976, 'lat': -150, 'kind': 'recover'}, {'s': 4192, 'lat': 150, 'kind': 'reset'}, {'s': 5376, 'lat': -150, 'kind': 'reset'}, {'s': 6592, 'lat': 0, 'kind': 'accel'}, {'s': 800, 'lat': 150, 'kind': 'decel'}, {'s': 1984, 'lat': -150, 'kind': 'hint'}], 'intruder': {'lo': 2500, 'hi': 4500, 'lat': 100}, 'branches': []}, {'loop': {'kind': 'rounded_rect', 'rect': [-1000, -850, 1000, 850], 'r': 350, 'start_x': -500, 'lane': 220, 'heights': {'mode': 'const', 'y': 0}}, 'tricks': [{'name': 'GIANT STAMP', 's': 1344, 'lat': 0, 'prop': 20, 'refund': 70, 'required': True, 'fx': 'hop', 'icon': [10, 30724, 76, 140, 107, 171]}, {'name': 'GANTRY CRANE', 's': 2720, 'lat': 90, 'prop': 21, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [10, 30724, 112, 140, 143, 171]}, {'name': 'MASTER SWITCH', 's': 4064, 'lat': -90, 'prop': 22, 'refund': 70, 'required': True, 'fx': 'topple', 'icon': [10, 30724, 148, 140, 179, 171]}, {'name': 'MOTHER DOMINO', 's': 5440, 'lat': 70, 'prop': 23, 'refund': 70, 'required': True, 'fx': 'topple', 'icon': [10, 30724, 184, 140, 215, 171]}], 'tiles': [{'s': 448, 'lat': 0, 'kind': 'recover'}, {'s': 1792, 'lat': 150, 'kind': 'recover'}, {'s': 3168, 'lat': -150, 'kind': 'recover'}, {'s': 4768, 'lat': 150, 'kind': 'reset'}, {'s': 6112, 'lat': -150, 'kind': 'reset'}, {'s': 896, 'lat': 0, 'kind': 'accel'}, {'s': 2240, 'lat': 150, 'kind': 'decel'}, {'s': 3616, 'lat': -150, 'kind': 'hint'}], 'intruder': {'lo': 2300, 'hi': 4300, 'lat': 100}, 'branches': []}], 8: [{'loop': {'kind': 'rounded_rect', 'rect': [-1200, -900, 1200, 900], 'r': 320, 'start_x': -500, 'lane': 240, 'heights': {'mode': 'const', 'y': 0}}, 'tricks': [{'name': 'SANDBAG WALL', 's': 700, 'lat': 0, 'prop': 11, 'refund': 70, 'required': True, 'fx': 'topple', 'icon': [6, 30724, 140, 216, 171, 247]}, {'name': 'WATCHTOWER', 's': 1650, 'lat': 90, 'prop': 12, 'refund': 70, 'required': True, 'fx': 'topple', 'icon': [6, 30724, 176, 216, 207, 247]}, {'name': 'CONVOY TRUCK', 's': 2600, 'lat': -90, 'prop': 13, 'refund': 70, 'required': True, 'fx': 'slide', 'icon': [6, 30724, 212, 216, 243, 247]}, {'name': 'GOLD MINE', 's': 3550, 'lat': 0, 'prop': 14, 'refund': 70, 'required': True, 'fx': 'burst', 'icon': [7, 30724, 4, 4, 35, 35]}, {'name': 'VILLAGE HUT', 's': 4500, 'lat': 90, 'prop': 15, 'refund': 70, 'required': True, 'fx': 'swing', 'icon': [7, 30724, 40, 4, 71, 35]}, {'name': 'RADIO MAST', 's': 5450, 'lat': -90, 'prop': 16, 'refund': 70, 'required': True, 'fx': 'spin', 'icon': [7, 30724, 76, 4, 107, 35]}, {'name': 'TENT PITCH', 's': 6400, 'lat': 0, 'prop': 17, 'refund': 70, 'required': False, 'fx': 'hop', 'icon': [7, 30724, 112, 4, 143, 35]}, {'name': 'AMMO DUMP', 's': 7250, 'lat': 90, 'prop': 18, 'refund': 70, 'required': False, 'fx': 'burst', 'icon': [7, 30724, 148, 4, 179, 35]}], 'tiles': [{'s': 250, 'lat': 0, 'kind': 'recover'}, {'s': 1200, 'lat': 150, 'kind': 'recover'}, {'s': 4000, 'lat': -150, 'kind': 'recover'}, {'s': 2300, 'lat': 150, 'kind': 'reset'}, {'s': 5900, 'lat': -150, 'kind': 'reset'}, {'s': 6850, 'lat': 0, 'kind': 'accel'}, {'s': 1000, 'lat': 150, 'kind': 'decel'}, {'s': 2050, 'lat': -150, 'kind': 'hint'}], 'intruder': {'lo': 2900, 'hi': 5200, 'lat': 110}, 'branches': []}]}
# ---- grid-board routes ------------------------------------------------------------------------------------
# The original's board is a grid of 100 x 100 world-unit cells (tools/overlay_dis.py: CELL = 100; the walker
# moves in 100-unit cell steps; special cells are 100 x 100; world_x = X0 + 100*col, world_z = Z0 - 100*row).
# Every loop is a closed rectilinear polygon on that grid: all points are multiples of 100, every segment is a
# straight horizontal or vertical run, every corner is a right angle, and there is no fillet (no rounded bend).
# The start point is the first point.  A start inside an edge is allowed (a straight point).  The perimeter is
# a multiple of 100, so successive 100-unit samples along the course land on world-grid cell centres.
def _gloop(points, lane=220):
    return {"kind": "waypoints", "points": points, "fillet": 0, "lane": lane, "heights": {"mode": "const", "y": 0}}


def _grect(x0, z0, x1, z1, start_x, lane=220):
    # same direction as the old rounded_rect: from (start_x, z1) along +x, then -z, -x and +z round the ring
    return _gloop([[start_x, z1], [x1, z1], [x1, z0], [x0, z0], [x0, z1]], lane)


ROUND_LOOPS = {
    (1, 0): {"kind": "rounded_rect", "rect": [-2400, -1900, 2400, 1900], "r": 1640, "start_x": 0, "lane": 220, "heights": {"mode": "const", "y": 0}},
    (2, 0): {"kind": "rounded_rect", "rect": [-2500, -1800, 2500, 1800], "r": 1183, "start_x": -1100, "lane": 220, "heights": {"mode": "const", "y": 0}},
    (3, 0): {"kind": "rounded_rect", "rect": [-3000, -2000, 3000, 2000], "r": 500, "start_x": -1000, "lane": 220, "heights": {"mode": "const", "y": 0}},
    (4, 0): {"kind": "rounded_rect", "rect": [-2500, -2200, 2500, 2200], "r": 1183, "start_x": -1000, "lane": 220, "heights": {"mode": "const", "y": 0}},
    (5, 0): {"kind": "rounded_rect", "rect": [-4300, -1000, 4300, 1000], "r": 717, "start_x": -2200, "lane": 220, "heights": {"mode": "const", "y": 0}},
    (6, 0): {"kind": "rounded_rect", "rect": [-3400, -2300, 3400, 2300], "r": 1649, "start_x": -1600, "lane": 220, "heights": {"mode": "const", "y": 0}},
    (7, 0): {"kind": "rounded_rect", "rect": [-1100, -800, 1100, 800], "r": 708, "start_x": 0, "lane": 220, "heights": {"mode": "const", "y": 0}},
    (7, 1): {"kind": "rounded_rect", "rect": [-1200, -900, 1200, 900], "r": 717, "start_x": 0, "lane": 220, "heights": {"mode": "const", "y": 0}},
    (7, 2): {"kind": "rounded_rect", "rect": [-1100, -800, 1100, 800], "r": 708, "start_x": 0, "lane": 220, "heights": {"mode": "const", "y": 0}},
    (8, 0): {"kind": "rounded_rect", "rect": [-1200, -900, 1200, 900], "r": 717, "start_x": 0, "lane": 240, "heights": {"mode": "const", "y": 0}},
}
# Branches: points from fork to join plus a smooth corner radius (0 = straight detour).
# Branches: points from fork to join plus a smooth corner radius (0 = straight detour).  The three bent
# branches use 45-degree bevels and a 500-unit fillet so the inner lane (and its board cells, lat up to 300)
# still turns cleanly around the corner with no pinched or crossed cells.
BRANCH_WAYS = {
    "STOCKROOM DETOUR": {"points": [[2400, 0], [900, 0], [0, 0], [-900, 0], [-2400, 0]], "fillet": 500},
    "SHELF CLIMB": {"points": [[1100, -1800], [600, -1300], [200, -900], [-200, -900], [-600, -1300], [-1100, -1800]], "fillet": 500},
    "PRIZE CORNER CUT": {"points": [[2500, 400], [2050, -50], [1150, -950], [1150, -1350], [550, -1950], [0, -2200]], "fillet": 500},
    "HIGH SCORE LOOP": {"points": [[500, 2200], [900, 2600], [1300, 3000], [2500, 3000], [3300, 2200], [3300, -2200], [2500, -3000], [1300, -3000], [900, -2600], [500, -2200]], "fillet": 500},
    "SAND RAMP": {"points": [[-1700, 1000], [-1250, 1450], [-900, 1800], [900, 1800], [1250, 1450], [1700, 1000]], "fillet": 500},
    "FOOTBRIDGE": {"points": [[1600, -2300], [1150, -1850], [800, -1500], [-800, -1500], [-1150, -1850], [-1600, -2300]], "fillet": 500},
}
# Extra optional side branches: (name, side (+1 left / -1 right), fork fraction, join fraction).
NEW_BRANCHES = {
    (1, 0): [("PRODUCE AISLE", -1, 0.32, 0.70)],
    (2, 0): [("BLOCK CORNER", -1, 0.72, 0.93)],
    (3, 0): [("PANTRY PASS", 1, 0.28, 0.66)],
    (4, 0): [("TOKEN RUN", 1, 0.30, 0.68)],
    (5, 0): [("PIER PATH", -1, 0.30, 0.70)],
    (6, 0): [("SLEEPER WALK", -1, 0.30, 0.68)],
    (7, 0): [("BELT BYPASS", 1, 0.11, 0.34)],
    (7, 1): [("KILN SIDE", -1, 0.11, 0.36)],
    (7, 2): [("STAGE SIDE", 1, 0.11, 0.34)],
    (8, 0): [("DUNE TRAIL", 1, 0.30, 0.68)],
}

RDP_EPS = 10.0
ROUTE_FILLET = 90
BRANCH_FILLET = 160


def _tmp_part(loop):
    return {"loop": loop, "tricks": [], "tiles": [], "intruder": {"lo": 0, "hi": 100}}


def _rdp_idx(seg, eps):
    n = len(seg)
    keep = [0, n - 1]
    stack = [(0, n - 1)]
    while stack:
        i, j = stack.pop()
        if j <= i + 1:
            continue
        ax, az = seg[i]; bx, bz = seg[j]
        dx, dz = bx - ax, bz - az
        l2 = dx * dx + dz * dz
        best = -1.0; bi = -1
        for k in range(i + 1, j):
            px, pz = seg[k]
            if l2 > 1e-12:
                t = max(0.0, min(1.0, ((px - ax) * dx + (pz - az) * dz) / l2))
                ex = ax + dx * t - px; ez = az + dz * t - pz
            else:
                ex = px - ax; ez = pz - az
            d = ex * ex + ez * ez
            if d > best:
                best = d; bi = k
        if best > eps * eps and bi > 0:
            keep.append(bi)
            stack.append((i, bi))
            stack.append((bi, j))
    return sorted(keep)


def rdp_closed(pts, eps):
    n = len(pts)
    if n <= 3:
        return list(pts)
    b = max(range(n), key=lambda i: (pts[i][0] - pts[0][0]) ** 2 + (pts[i][1] - pts[0][1]) ** 2)
    keep = set()
    for seg, base in ((pts[:b + 1], 0), (pts[b:] + pts[:1], b)):
        for k in _rdp_idx(seg, eps):
            keep.add((base + k) % n)
    return [pts[i] for i in sorted(keep)]


def _turn(pts, i, w):
    n = len(pts)
    a0 = pts[(i - w) % n]; a1 = pts[i]; a2 = pts[(i + w) % n]
    h1 = math.atan2(a1[1] - a0[1], a1[0] - a0[0]); h2 = math.atan2(a2[1] - a1[1], a2[0] - a1[0])
    return abs((h2 - h1 + math.pi) % (2 * math.pi) - math.pi)


def _arc_dist(a, b, L):
    return abs(((a - b + L * 0.5) % L) - L * 0.5)


def _straight_runs(pts):
    """Contiguous runs of (nearly) straight samples, as (start index, length in samples)."""
    n = len(pts)
    w = 6
    ok = [_turn(pts, i, w) < 0.16 for i in range(n)]
    if all(ok):
        return [(0, n)]
    runs = []
    start = next(i for i in range(n) if not ok[i])
    i = 0
    while i < n:
        k = (start + i) % n
        if ok[k]:
            j = i
            while j < n and ok[(start + j) % n]:
                j += 1
            runs.append(((start + i) % n, j - i))
            i = j
        else:
            i += 1
    return runs


def _pick_chicanes(pts, protected, depth, max_n):
    """Choose notch windows on long straight stretches, away from protected s positions."""
    n = len(pts); L = n * STEP
    runs = sorted(_straight_runs(pts), key=lambda r: -r[1])
    chosen = []
    for st, ln in runs:
        if ln * STEP < 800 or len(chosen) >= max_n:
            break
        c = (st + ln // 2) % n
        halfw = min(620.0, ln * STEP * 0.40)
        half = max(3, int(halfw // STEP))
        sc = c * STEP
        if _arc_dist(sc, 0, L) < halfw + 150:
            continue
        if any(_arc_dist(sc, p, L) < margin for p, margin in protected):
            continue
        if any(_arc_dist(sc, oc * STEP, L) < 1350 for oc, _h, _d in chosen):
            continue
        d_eff = depth * min(1.0, halfw / 520.0)
        chosen.append((c, half, d_eff))
    return chosen


def _apply_notch(pts, center, half, depth, cx, cz):
    n = len(pts)
    out = []
    for i, (x, z) in enumerate(pts):
        d = (i - center) % n
        if d > n // 2:
            d -= n
        ad = abs(d)
        if ad < half:
            u = ad / float(half)
            w = max(0.0, min(1.0, (1.0 - u) / 0.45))
            dx, dz = cx - x, cz - z
            dl = math.hypot(dx, dz) or 1.0
            out.append((x + dx / dl * depth * w, z + dz / dl * depth * w))
        else:
            out.append((x, z))
    return out


def _free_gap(n, forbidden):
    """Longest circular run of samples not inside any forbidden (center, margin) window; returns (start, len)."""
    L = n * STEP
    free = []
    for i in range(n):
        s = i * STEP
        free.append(not any(_arc_dist(s, p, L) < margin for p, margin in forbidden))
    if all(free):
        return 0, n
    if not any(free):
        return 0, 0
    start = next(i for i in range(n) if not free[i])
    best = (0, 0)
    i = 0
    while i < n:
        if free[(start + i) % n]:
            j = i
            while j < n and free[(start + j) % n]:
                j += 1
            if j - i > best[1]:
                best = ((start + i) % n, j - i)
            i = j
        else:
            i += 1
    return best


def _bends(pts):
    """Number of clear bends round a closed loop: clusters of turning where the total turn passes 0.6 rad."""
    n = len(pts)
    turns = []
    for i in range(n):
        a0 = pts[(i - 1) % n]; a1 = pts[i]; a2 = pts[(i + 1) % n]
        h1 = math.atan2(a1[1] - a0[1], a1[0] - a0[0]); h2 = math.atan2(a2[1] - a1[1], a2[0] - a1[0])
        turns.append((h2 - h1 + math.pi) % (2 * math.pi) - math.pi)
    cnt = 0; acc = 0.0; sign = 0; active = False
    for t in turns:
        if abs(t) < 0.006:
            if active and abs(acc) > 0.6:
                cnt += 1
            acc = 0.0; sign = 0; active = False
            continue
        s = 1 if t > 0 else -1
        if active and s != sign and abs(acc) > 0.6:
            cnt += 1; acc = 0.0
        active = True; sign = s; acc += t
    if active and abs(acc) > 0.6:
        cnt += 1
    return cnt


def build_part(path, sid, pi, base, doc_part):
    """Smooth loop for one part: a rounded track (big corner radius or fillet) on the 100-unit cell grid.
    Tricks, tiles, intruder and the branches stay as they are in the stage JSON; each branch takes its
    tangent fork/join waypoints and fillet from BRANCH_WAYS, and its height knots and marker positions are
    scaled to the new branch length so a branch always starts and ends on the main floor (y = 0)."""
    loop = json.loads(json.dumps(ROUND_LOOPS[(sid, pi)]))
    tmp = _tmp_part(loop)
    new_pts, _ = mt.build(path, tmp)
    branches = []
    for b in doc_part.get("branches", []):
        nb = dict(b)
        old_len = None
        try:
            old_len = mt.build_branch(new_pts, b, b.get("name", "branch"))["len"]
        except ValueError:
            pass
        if b.get("name") in BRANCH_WAYS:
            nb["points"] = [list(q) for q in BRANCH_WAYS[b["name"]]["points"]]
            nb["fillet"] = BRANCH_WAYS[b["name"]]["fillet"]
        if old_len:
            new_len = mt.build_branch(new_pts, nb, nb.get("name", "branch"))["len"]
            if new_len != old_len:
                scale = new_len / float(old_len)
                h = nb.get("heights", {})
                if h.get("mode") == "knots":
                    nb["heights"] = dict(h, knots=[[max(0, min(new_len, int(round(s * scale)))), y] for s, y in h["knots"]])
                for field in ("tricks", "tiles"):
                    scaled = []
                    for t in nb.get(field, []):
                        nt = dict(t); nt["s"] = max(0, min(new_len - 1, int(round(t["s"] * scale))))
                        if "to_s" in t:
                            nt["to_s"] = max(0, min(new_len - 1, int(round(t["to_s"] * scale))))
                        scaled.append(nt)
                    if field in nb:
                        nb[field] = scaled
        branches.append(nb)
    return {"loop": loop, "branches": branches}, {"len": len(new_pts) * STEP, "branches": len(branches)}


def apply_all(check_only=False):
    files = sorted(glob.glob(os.path.join(STAGES_DIR, "stage*.json")))
    ok = True
    for path in files:
        sid = int(os.path.basename(path)[5:7])
        doc = json.load(open(path))
        if check_only:
            ok = check_stage(path, sid, doc) and ok
            continue
        parts = doc.get("parts") or [doc]
        if len(parts) != len(ROUTES_BASE[sid]):
            sys.exit("%s: parts count does not match the route base design (%d)" % (path, len(ROUTES_BASE[sid])))
        for pi, part in enumerate(parts):
            newp, info = build_part(path, sid, pi, ROUTES_BASE[sid][pi], part)
            for k, v in newp.items():
                part[k] = v
            print("stage %d part %d: L=%d branches=%d" % (sid, pi + 1, info["len"], info["branches"]))
        with open(path, "w") as f:
            json.dump(doc, f, indent=2)
            f.write("\n")
    return ok


def loop_curve_error(lp):
    """None when the loop is a smooth rounded track (rounded_rect or filleted waypoints), else the fault."""
    kind = lp.get("kind")
    if kind == "rounded_rect":
        x0, z0, x1, z1 = lp.get("rect", [0, 0, 0, 0]); r = lp.get("r", 0)
        if not (x1 - x0 > 2 * r and z1 - z0 > 2 * r and r >= 200):
            return "rounded_rect loop needs a large corner radius (200 or more) that fits its rect"
        sx = lp.get("start_x", 0)
        if not (x0 + r <= sx <= x1 - r):
            return "rounded_rect start_x %d is not on the straight run between the corner arcs" % sx
        return None
    if kind == "waypoints":
        if not lp.get("fillet") or lp.get("fillet") < 100:
            return "waypoint loop needs a corner fillet of 100 or more: the track turns smoothly, it has no sharp corners"
        return None
    return "loop kind must be rounded_rect or waypoints"


def track_turns(pts, closed=True):
    n = len(pts); mturn = 0.0; aturn = 0.0; nturns = 0
    for i in range(n):
        if not closed and (i == 0 or i == n - 1):
            continue
        a0 = pts[(i - 1) % n]; a1 = pts[i]; a2 = pts[(i + 1) % n]
        h1 = math.atan2(a1[1] - a0[1], a1[0] - a0[0]) if (a1 != a0) else 0.0
        h2 = math.atan2(a2[1] - a1[1], a2[0] - a1[0]) if (a2 != a1) else h1
        t = (h2 - h1 + math.pi) % (2 * math.pi) - math.pi
        aturn += t
        if abs(t) > 0.003:
            nturns += 1
        if abs(t) > mturn:
            mturn = abs(t)
    return aturn, mturn, nturns


def check_stage(path, sid, doc):
    parts = doc.get("parts") or [doc]
    ok = True
    for pi, part in enumerate(parts):
        lp = part["loop"]
        lerr = loop_curve_error(lp)
        try:
            pts, y = mt.build(path, part)
        except ValueError as e:
            print("FAIL stage %d part %d: %s" % (sid, pi + 1, e)); ok = False; continue
        L = len(pts) * STEP
        aturn, mturn, nturns = track_turns(pts, True)
        # smooth loop: rounded arcs turn the heading a little every 32 units, never a sharp corner; the loop
        # length is a multiple of 100 so the 100-unit board cells (s = 0, 100, ...) tile the loop with no seam.
        cell_ok = (L % 100 == 0)
        smooth_ok = (mturn <= 0.25 and abs(abs(aturn) - 2 * math.pi) < 0.05 and nturns >= 16)
        f_ok = True
        for t in part.get("tricks", []):
            if not (0 <= t["s"] < L):
                print("FAIL stage %d part %d: trick %s sits at s=%d, off the %d unit loop" % (sid, pi + 1, t.get("name"), t["s"], L)); f_ok = False
        for t in part.get("tiles", []):
            if not (0 <= t["s"] < L):
                print("FAIL stage %d part %d: tile at s=%d, off the %d unit loop" % (sid, pi + 1, t["s"], L)); f_ok = False
        intr = part.get("intruder", {})
        if not (0 <= intr.get("lo", 0) < intr.get("hi", 0) <= L):
            print("FAIL stage %d part %d: intruder patrol %r does not fit the %d unit loop" % (sid, pi + 1, intr, L)); f_ok = False
        br_ok = True
        for b in part.get("branches", []):
            try:
                bb = mt.build_branch(pts, b, "branch")
            except ValueError as e:
                print("FAIL stage %d part %d branch: %s" % (sid, pi + 1, e)); br_ok = False; continue
            if bb["fork_s"] >= bb["join_s"]:
                print("FAIL stage %d part %d branch %s: fork is not before join" % (sid, pi + 1, b.get("name"))); br_ok = False
            bat, bmt, bnt = track_turns(bb["pts"], False)
            if bnt > 0 and bmt > 0.25:
                print("FAIL stage %d part %d branch %s: a 32-unit sample turns %.2f rad (sharp branch corner)" % (sid, pi + 1, b.get("name"), bmt)); br_ok = False
            for t in b.get("tiles", []):
                if not (0 <= t["s"] < bb["len"]):
                    print("FAIL stage %d part %d branch %s: tile at s=%d is off the %d unit branch" % (sid, pi + 1, b.get("name"), t["s"], bb["len"])); br_ok = False
            for t in b.get("tricks", []):
                if not (0 <= t["s"] < bb["len"]):
                    print("FAIL stage %d part %d branch %s: trick at s=%d is off the %d unit branch" % (sid, pi + 1, b.get("name"), t["s"], bb["len"])); br_ok = False
        if lerr:
            print("FAIL stage %d part %d: %s" % (sid, pi + 1, lerr))
            ok = False
        if lerr is None and not cell_ok:
            print("FAIL stage %d part %d: loop length %d is not a multiple of 100 (board cells would leave a seam)" % (sid, pi + 1, L))
            ok = False
        if lerr is None and not smooth_ok:
            print("FAIL stage %d part %d: track is not smooth (maxturn %.3f rad, turns %d, total %.2fpi)" % (sid, pi + 1, mturn, nturns, aturn / math.pi))
            ok = False
        good = (lerr is None and cell_ok and smooth_ok and f_ok and br_ok)
        print("%s stage %d part %d: L=%d turn=%.2fpi maxturn=%.3f bends=%d branches=%d" % (
            "PASS" if good else "FAIL", sid, pi + 1, L, aturn / math.pi, mturn, nturns, len(part.get("branches", []))))
        ok = ok and good
    return ok


if __name__ == "__main__":
    if "--check" in sys.argv:
        sys.exit(0 if apply_all(check_only=True) else 1)
    apply_all(False)
