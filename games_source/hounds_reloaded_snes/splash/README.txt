OPENING SPLASH SCREENS
======================
Put your own splash images in this folder (PNG/JPG/BMP/GIF). They play in filename
order when the game powers on (about 3 seconds each, A/B/START skips), before the
fan-project notice and the title screen.

- Any size works: images are scaled to fit 256x224 (the SNES screen) on black.
  For the sharpest result, make them 256x224 or 512x448.
- Each screen is converted automatically to SNES tiles with 6 palettes of 15 colours.
  Bold shapes and limited colours convert best; check build/preview/splashN_snes.png.
- Up to 10 screens. Name them 01_..., 02_... to set the order.
- Delete 01_example.png if you don't want it.
- Rebuild with ./build.sh

TITLE SCREEN
------------
The title art is assets/title/title.png. Replace it and rebuild to change it.
The menu is drawn in the lower-right area, so keep that region fairly dark.

Current splash: 01_anbernic.png (shown once at power-on, then the title screen).
Transparent areas of a splash image become white. Use a solid background colour in your image for anything else.
