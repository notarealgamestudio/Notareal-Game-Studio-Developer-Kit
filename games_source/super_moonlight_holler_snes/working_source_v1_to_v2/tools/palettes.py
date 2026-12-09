"""Colour palettes (8-bit RGB, converted to SNES BGR555 when written).

BG palettes 0-1 (CGRAM 0-31) are shared with the 2bpp text layer, so the map art uses BG palettes 2-7.
Sprite palettes are CGRAM 128-255."""

# cute style: bright, slightly pastel colours, outlines in a soft deep plum instead of black
OUT = (72, 44, 72)

# outdoor
FIELD = [(0, 0, 0),
         (120, 204, 96), (144, 220, 108), (92, 176, 92), (188, 236, 132),     # 1-4 grass light, bright, shade, shine
         (240, 212, 160), (220, 184, 132), (188, 148, 104),                  # 5-7 path / cobble light, mid, dark
         (184, 124, 84), (156, 100, 68),                                     # 8-9 tilled dry
         (124, 80, 64), (100, 62, 52),                                       # 10-11 tilled wet
         (120, 200, 248), (88, 164, 240), (64, 128, 216), (232, 248, 255)]   # 12-15 water light, mid, deep, sparkle
FLORA = [(0, 0, 0), OUT,
         (72, 160, 88), (104, 192, 96), (152, 220, 112), (52, 124, 84),     # 2-5 leaves
         (176, 116, 80), (132, 84, 64), (208, 156, 108),                     # 6-8 bark
         (248, 112, 136), (255, 220, 96), (255, 252, 240), (248, 168, 216),  # 9-12 flowers
         (168, 164, 184), (208, 204, 220), (124, 120, 148)]                  # 13-15 stone
WOOD = [(0, 0, 0), OUT,
        (236, 196, 148), (212, 164, 120), (176, 124, 92),                    # 2-4 siding / planks
        (248, 128, 136), (220, 96, 116), (180, 72, 100),                     # 5-7 roof (coral pink)
        (184, 232, 255), (120, 188, 240),                                    # 8-9 glass
        (255, 250, 240), (140, 84, 88),                                      # 10 trim white, 11 door
        (196, 196, 212), (160, 160, 184), (228, 228, 240), (255, 224, 120)]  # 12-14 stone, 15 lamp glow
STONE = [(0, 0, 0), OUT,
         (120, 168, 232), (92, 136, 208), (72, 104, 176),
         (128, 208, 152), (96, 176, 128), (72, 140, 108),
         (244, 232, 204), (220, 204, 172), (184, 168, 140),
         (255, 252, 244), (236, 96, 96), (255, 216, 104), (164, 112, 88), (96, 84, 112)]
CROPS = [(0, 0, 0), OUT,
         (88, 180, 72), (128, 212, 88), (180, 236, 120),                     # 2-4 greens
         (255, 228, 96), (236, 188, 64),                                     # 5-6 yellow
         (248, 88, 88), (204, 56, 80),                                       # 7-8 red
         (255, 160, 72),                                                     # 9 orange
         (184, 112, 216), (136, 80, 172),                                    # 10-11 purple
         (255, 252, 240), (228, 184, 132), (164, 116, 84), (56, 132, 76)]    # 12 white 13 tan 14 brown 15 deep green
MISC = [(0, 0, 0), OUT,
        (196, 196, 212), (160, 160, 184), (124, 124, 152), (232, 232, 244),  # 2-5 rock
        (196, 140, 92), (156, 104, 72),                                      # 6-7 twig / stump
        (100, 176, 76), (136, 204, 88), (68, 136, 72),                       # 8-10 weeds
        (248, 236, 220), (220, 200, 180),                                    # 11-12 picket fence (white)
        (255, 212, 88), (232, 140, 96), (120, 228, 240)]                     # 13 gold 14 copper 15 gem

OUTDOOR = [FIELD, FLORA, WOOD, STONE, CROPS, MISC]

# Holler Road: the white single-wide (brown tin roof and trim) and the Walton Market front
TRAILER = [(0, 0, 0), OUT,
           (246, 246, 242), (218, 218, 226), (176, 176, 190),                # 2-4 white siding, shade, concrete
           (184, 118, 70), (146, 90, 54), (104, 62, 38),                      # 5-7 brown roofing tin (ribs)
           (184, 232, 255), (120, 188, 240),                                  # 8-9 glass
           (120, 76, 44), (152, 98, 62),                                      # 10 brown trim, 11 door / steps
           (64, 112, 204), (40, 76, 152),                                     # 12-13 Walton blue
           (255, 216, 96), (200, 84, 64)]                                     # 14 sign yellow, 15 brick red

# indoor (Sims-style rooms: patterned wallpaper, warm floors, comfy furniture)
FLOOR = [(0, 0, 0), OUT,
         (232, 188, 136), (212, 164, 116), (184, 136, 96),                  # 2-4 wood floor
         (255, 236, 220), (248, 212, 200),                                   # 5-6 wallpaper peach + stripe
         (212, 236, 212), (180, 216, 188),                                   # 7-8 wallpaper mint + stripe
         (236, 120, 140), (252, 172, 180),                                   # 9-10 rug rose
         (120, 160, 232), (168, 200, 248),                                   # 11-12 rug blue
         (255, 255, 252), (176, 128, 112), (132, 92, 92)]                    # 13 white tile 14 skirting 15 wall top
FURN = [(0, 0, 0), OUT,
        (220, 168, 120), (188, 132, 96), (148, 100, 80),                     # 2-4 furniture wood
        (255, 252, 248), (220, 220, 232),                                    # 5-6 white / appliance
        (248, 120, 136), (120, 168, 240), (128, 208, 144),                   # 7 pink 8 blue 9 green
        (255, 216, 104), (184, 184, 204), (136, 136, 164),                   # 10 gold 11-12 greys
        (255, 244, 200), (255, 168, 96), (88, 72, 108)]                      # 13 lamp light 14 orange 15 dark
INDOOR = [FLOOR, FURN, WOOD, STONE, CROPS, MISC]

# mine
MINE = [(0, 0, 0), OUT,
        (120, 96, 80), (96, 76, 64), (72, 56, 48), (148, 120, 100),       # 2-5 rock floor
        (60, 48, 44), (44, 36, 36),                                       # 6-7 cave wall
        (156, 156, 164), (116, 116, 128), (196, 196, 204),                # 8-10 boulders
        (208, 128, 72), (232, 232, 240), (240, 200, 80), (96, 208, 232), (200, 96, 200)]  # 11 copper 12 iron 13 gold 14 gem 15 amethyst
MINES = [MINE, FLORA, WOOD, STONE, CROPS, MISC]

# text layer (2bpp, 4 colours per palette): 0 box, 1 text, 2 highlight, 3 border
TEXT = [[(0, 0, 0), (84, 56, 88), (255, 246, 236), (240, 160, 184)],     # text palette 0: plum ink, cream paper, pink rim
        [(0, 0, 0), (248, 248, 248), (60, 48, 72), (232, 200, 120)],
        [(0, 0, 0), (248, 220, 120), (60, 48, 72), (120, 200, 96)],
        [(0, 0, 0), (232, 80, 72), (248, 240, 224), (100, 200, 96)],
        [(0, 0, 0), (84, 56, 88), (255, 246, 236), (120, 172, 232)],
        [(0, 0, 0), (40, 32, 48), (248, 240, 224), (232, 200, 120)],
        [(0, 0, 0), (40, 32, 48), (248, 240, 224), (232, 200, 120)],
        [(0, 0, 0), (40, 32, 48), (248, 240, 224), (232, 200, 120)]]
