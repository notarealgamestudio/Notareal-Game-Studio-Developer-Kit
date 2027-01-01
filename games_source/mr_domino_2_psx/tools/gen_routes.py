#!/usr/bin/env python3
"""Grid-board pass for Mr. Domino 2.

The owner showed that the original game's course is a board of 100 x 100 unit square cells: the lane is a
checkerboard strip of square tiles, every domino, floor tile and switch sits on one square, and the course
turns at right angles on that grid (see docs/MR_DOMINO_ORIGINAL_BOARD_AND_TILES.md and the original captures
in shots/orig_events/).  Earlier passes added rounded rectangles, fillets and curves; those hide the cell
grid, so the player cannot count spaces or read the direction.  This pass builds every campaign part as a
rectilinear loop on the 100-unit world grid, authored as editor JSON:
  * the loop is a rectangle (or the Diner's L shape), with all corners at 90 degrees on 100-unit points and
    no fillet: straight runs joined at right angles, a flat floor (no raised ramps),
  * every corner and the start point sit on the 100-unit cell grid, so the 100-unit cells along the course
    are exact world-grid squares and line up with the dominoes, floor tiles and switches,
  * the part's own tricks, tiles, intruder and original branches are kept (with their values, cutscene
    moves, icons and positions); the branches are rectilinear too and leave/join the main lane on the grid,
  * every trick, tile and the intruder stay inside the loop's length.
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


GRID_LOOPS = {
    (1, 0): _grect(-2400, -1900, 2400, 1900, -1000),
    (2, 0): _grect(-2500, -1800, 2500, 1800, -1100),
    (3, 0): _gloop([[-1000, 2200], [2700, 2200], [2700, 300], [500, 300], [500, -2600], [-2700, -2600], [-2700, 2200]]),
    (4, 0): _grect(-2500, -2200, 2500, 2200, -1000),
    (5, 0): _grect(-4300, -1000, 4300, 1000, -2200),
    (6, 0): _grect(-3400, -2300, 3400, 2300, -1600),
    (7, 0): _grect(-1100, -800, 1100, 800, -500),
    (7, 1): _grect(-1200, -900, 1200, 900, -500),
    (7, 2): _grect(-1100, -800, 1100, 800, -500),
    (8, 0): _grect(-1200, -900, 1200, 900, -500, 240),
}
# Branches are grid ways too: rectilinear, points multiples of 100, first and last on the main lane's centre line.
GRID_BRANCH_PTS = {
    "STOCKROOM DETOUR": [[2400, 0], [900, 0], [0, 0], [-900, 0], [-2400, 0]],
    "SHELF CLIMB": [[1100, -1800], [1100, -900], [-1100, -900], [-1100, -1800]],
    "SAND RAMP": [[-1700, 1000], [-1700, 1800], [1700, 1800], [1700, 1000]],
    "FOOTBRIDGE": [[1600, -2300], [1600, -1500], [-1600, -1500], [-1600, -2300]],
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
    """Grid loop for one part: a straight-sided right-angle ring on the 100-unit grid (no fillet, no curve).
    Tricks, tiles, intruder and the original branches stay as they are in the stage JSON; the branches take
    their grid ways from GRID_BRANCH_PTS (rectilinear, fillet 0)."""
    loop = dict(GRID_LOOPS[(sid, pi)])
    loop["points"] = [list(q) for q in loop["points"]]
    loop["fillet"] = 0
    loop["heights"] = {"mode": "const", "y": 0}
    keep = {b["name"] for b in base.get("branches", [])}
    branches = []
    for b in doc_part.get("branches", []):
        if b.get("name") not in keep:
            continue
        nb = dict(b)
        if b.get("name") in GRID_BRANCH_PTS:
            nb["points"] = [list(q) for q in GRID_BRANCH_PTS[b["name"]]]
            nb["fillet"] = 0
        branches.append(nb)
    tmp = _tmp_part(loop)
    new_pts, _ = mt.build(path, tmp)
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


def grid_loop_error(lp):
    """None when the loop is a closed rectilinear polygon on the 100-unit cell grid, else the fault."""
    if lp.get("fillet"):
        return "loop.fillet must be 0: the course turns at right angles, it has no rounded bend"
    pts = lp.get("points")
    if not isinstance(pts, list) or len(pts) < 4:
        return "grid loop needs at least four points"
    n = len(pts)
    for q in pts:
        if not (isinstance(q, list) and len(q) == 2):
            return "loop point is not [x, z]"
        if q[0] % 100 or q[1] % 100:
            return "loop point [%d, %d] is not on the 100-unit cell grid" % (q[0], q[1])
    turns = 0
    for i in range(n):
        a = pts[i]; b = pts[(i + 1) % n]; c = pts[(i + 2) % n]
        d1 = (b[0] - a[0], b[1] - a[1]); d2 = (c[0] - b[0], c[1] - b[1])
        if (d1[0] == 0) == (d1[1] == 0) or (d2[0] == 0) == (d2[1] == 0):
            return "segment at point %d is not a straight horizontal or vertical run" % (i + 1)
        cross = d1[0] * d2[1] - d1[1] * d2[0]; dot = d1[0] * d2[0] + d1[1] * d2[1]
        if cross == 0 and dot > 0:
            continue                       # straight on (the start point sits inside an edge)
        if cross == 0 or dot != 0:
            return "corner at point %d is not a right angle" % ((i + 1) % n + 1)
        turns += 1 if cross > 0 else -1
    if abs(turns) != 4:
        return "loop turns net %d right angles (a closed simple rectilinear loop turns four)" % abs(turns)
    return None


def check_stage(path, sid, doc):
    parts = doc.get("parts") or [doc]
    ok = True
    for pi, part in enumerate(parts):
        lp = part["loop"]
        gerr = grid_loop_error(lp)
        try:
            pts, y = mt.build(path, part)
        except ValueError as e:
            print("FAIL stage %d part %d: %s" % (sid, pi + 1, e)); ok = False; continue
        L = len(pts) * STEP
        # grid-board course: straight runs and right-angle corners on the 100-unit grid.  A corner that falls
        # between two 32-unit samples is spread over two samples (each under 0.90 rad); a corner that lands
        # exactly on a sample turns the full 1.57 rad in one step.  A rounded bend (fillet) turns gradually
        # over many samples; a chicane or comb doubles back (turns over 1.60 rad).  So: no sample may turn more
        # than 90 degrees, and the number of turning samples must be at most two per polygon corner.
        n_pts = len(pts); mturn = 0.0; aturn = 0.0; nturns = 0
        for i in range(n_pts):
            a0 = pts[(i - 1) % n_pts]; a1 = pts[i]; a2 = pts[(i + 1) % n_pts]
            h1 = math.atan2(a1[1] - a0[1], a1[0] - a0[0]) if (a1 != a0) else 0.0
            h2 = math.atan2(a2[1] - a1[1], a2[0] - a1[0]) if (a2 != a1) else h1
            t = abs((h2 - h1 + math.pi) % (2 * math.pi) - math.pi)
            aturn += t
            if t > 0.05:
                nturns += 1
            if t > mturn:
                mturn = t
        # grid cells: the polygon perimeter is a multiple of 100 (segments on the 100 grid), and the sampled
        # track runs a few units past it to the next 32-unit sample (1..32), so rows at 0, 100, 200 ... all
        # sit on world-grid cell centres and the wrap seam takes the extra 1..32 units.
        perim = sum(abs(lp["points"][(i + 1) % len(lp["points"])][0] - lp["points"][i][0]) +
                    abs(lp["points"][(i + 1) % len(lp["points"])][1] - lp["points"][i][1]) for i in range(len(lp["points"])))
        cell_ok = (perim % 100 == 0) and (perim % 32 != 0) and (1 <= L - perim <= 32)
        f_ok = True
        for t in part.get("tricks", []):
            if not (0 <= t["s"] < L):
                print("FAIL stage %d part %d: trick %s sits at s=%d, off the %d unit loop" % (sid, pi + 1, t.get("name"), t["s"], L)); f_ok = False
        for t in part.get("tiles", []):
            if not (0 <= t["s"] < L):
                print("FAIL stage %d part %d: tile at s=%d, off the %d unit loop" % (sid, pi + 1, t["s"], L)); f_ok = False
        intr = part.get("intruder", {})
        if not (0 <= intr.get("lo", 0) < intr.get("hi", 0) < L):
            print("FAIL stage %d part %d: intruder patrol %r does not fit the %d unit loop" % (sid, pi + 1, intr, L)); f_ok = False
        br_ok = True
        for b in part.get("branches", []):
            try:
                bb = mt.build_branch(pts, b, "branch")
            except ValueError as e:
                print("FAIL stage %d part %d branch: %s" % (sid, pi + 1, e)); br_ok = False; continue
            if bb["fork_s"] >= bb["join_s"]:
                print("FAIL stage %d part %d branch %s: fork is not before join" % (sid, pi + 1, b.get("name"))); br_ok = False
            # branches are grid ways too: right-angle rectilinear runs on the 100-unit grid, no fillet
            bp = b.get("points") or []
            if b.get("fillet"):
                print("FAIL stage %d part %d branch %s: fillet must be 0 on the grid board" % (sid, pi + 1, b.get("name"))); br_ok = False
            for q in bp:
                if q[0] % 100 or q[1] % 100:
                    print("FAIL stage %d part %d branch %s: point [%d, %d] is not on the 100-unit cell grid" % (sid, pi + 1, b.get("name"), q[0], q[1])); br_ok = False; break
            for q0, q1 in zip(bp, bp[1:]):
                if (q0[0] != q1[0]) and (q0[1] != q1[1]):
                    print("FAIL stage %d part %d branch %s: a run is diagonal, not a straight grid run" % (sid, pi + 1, b.get("name"))); br_ok = False; break
        if gerr:
            print("FAIL stage %d part %d: %s" % (sid, pi + 1, gerr))
            ok = False
        if gerr is None and not cell_ok:
            print("FAIL stage %d part %d: the loop perimeter (%d) is not a clean 100-unit grid perimeter (L=%d)" % (sid, pi + 1, perim, L))
            ok = False
        if mturn > 1.60:
            print("FAIL stage %d part %d: a 32-unit sample turns %.2f rad (a grid corner is 90 degrees at most)" % (sid, pi + 1, mturn))
            ok = False
        if nturns > 2 * len(lp["points"]):
            print("FAIL stage %d part %d: the course turns over %d samples (a bent curve, not right-angle corners)" % (sid, pi + 1, nturns))
            ok = False
        good = (lp["kind"] == "waypoints" and lp.get("fillet", 0) == 0 and gerr is None and cell_ok and mturn <= 1.60 and nturns <= 2 * len(lp["points"]) and f_ok and br_ok)
        print("%s stage %d part %d: L=%d turn=%.2fpi maxturn=%.2f corners=%d branches=%d" % (
            "PASS" if good else "FAIL", sid, pi + 1, L, aturn / math.pi, mturn, nturns, len(part.get("branches", []))))
        ok = ok and good
    return ok


if __name__ == "__main__":
    if "--check" in sys.argv:
        sys.exit(0 if apply_all(check_only=True) else 1)
    apply_all(False)
