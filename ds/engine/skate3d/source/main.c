// NOTAREAL Game Studio - DS 3D skating game. The game (park, skater, goals) is the SKCF section of the data block; see skate3d.c.
#include "icw.h"
#include <nds.h>
#include <string.h>
#include "splash_bin.h"
void skate_boot(u16 *);
void skate_save_path(int, char **);
u16 *sub;
int main(int argc, char **argv)
{
    defaultExceptionHandler();
    videoSetMode(MODE_0_3D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_TEXTURE);
    vramSetBankB(VRAM_B_TEXTURE);
    vramSetBankD(VRAM_D_TEXTURE);
    vramSetBankF(VRAM_F_TEX_PALETTE);
    vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    sub = bgGetGfxPtr(bg);
    glInit();
    glEnable(GL_TEXTURE_2D | GL_ANTIALIAS | GL_BLEND);
    glClearColor(4, 4, 8, 31);
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(48, 256.0 / 192.0, 0.2, 24);   /* WP-7.163: far 24 GL (150 m) still reaches the skyline backdrop (about 104 m at most from a corner camera) and the landmarks. The DS Z depth buffer is linear between near and far, so the old 180 GL (1125 m) had a 3.4 cm depth step and signs 1-2 cm off their walls flickered; 24 GL makes the step 4.6 mm */
    dmaCopy(splash_bin, sub, 256 * 192 * 2);                       // NOTAREAL logo first
    for (int i = 0; i < 150; i++) swiWaitForVBlank();
    skate_save_path(argc, argv);
    skate_boot(sub);
    return 0;
}
