#include <gb/gb.h>
#include <gb/cgb.h>

/* smallest possible Game Boy Color program: the whole screen turns green.  Built with the same flags as the game. */
void main(void) {
    palette_color_t p[4];
    p[0] = p[1] = p[2] = p[3] = 0x03E0;
    set_bkg_palette(0, 1, p);
    SHOW_BKG;
    DISPLAY_ON;
    while (1) {
        vsync();
    }
}
