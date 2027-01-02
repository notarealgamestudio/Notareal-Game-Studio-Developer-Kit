// MEMPHIS SIGIL: NORTH MEMPHIS - DS open-world game.
// Top screen: the 3D streets of North Memphis on the DS 3D hardware. Bottom screen: the phone, the story cards,
// the Crypt Studio and the save screen.
// Boot: the NOTAREAL mark, the title card, then straight into the block. The active save slot (slot 1 at boot)
// is loaded first, so saved street and mission progress comes back; the in-game save screen and QUIT TO TITLE
// return here and reload the active slot.
#include <nds.h>
#include <stdio.h>
#include <string.h>

#include "icw.h"
#include "font_ui_bin.h"
#include "font_big_bin.h"
#include "studio_logop_bin.h"

int main(void)
{
    defaultExceptionHandler();          // a crash shows a register dump instead of a frozen screen
    videoSetMode(MODE_0_3D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_TEXTURE);
    vramSetBankB(VRAM_B_TEXTURE);
    vramSetBankD(VRAM_D_TEXTURE);
    vramSetBankF(VRAM_F_TEX_PALETTE);
    vramSetBankG(VRAM_G_TEX_PALETTE_SLOT1);
    vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    u16 *sub = bgGetGfxPtr(bg);

    glInit();
    glEnable(GL_TEXTURE_2D | GL_ANTIALIAS | GL_BLEND | GL_OUTLINE);
    for (int i = 0; i < 8; i++) glSetOutlineColor(i, RGB15(3, 2, 5));   // dark silhouette edges
    glClearColor(4, 4, 8, 31);
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(48, 256.0 / 192.0, 0.05, 40);

    caw_init();

    /* The NOTAREAL studio mark on the top screen: every studio game opens on it, and A/START/touch skips it. */
    {
        const u16 *pal = (const u16 *)studio_logop_bin;
        const u8 *ix = (const u8 *)studio_logop_bin + 512;
        lcdSwap();                                     // the 2D framebuffer goes to the top panel for the mark
        for (int i = 0; i < 30; i++) {
            int v = i < 5 ? i * 5 : (i > 23 ? (30 - i) * 31 / 7 : 31);
            if (v < 0) v = 0; if (v > 31) v = 31;
            for (int k = 0; k < 256 * 192; k++) {
                u16 c = pal[ix[k]];
                int r = ((c & 31) * (v + 1)) >> 5, g = (((c >> 5) & 31) * (v + 1)) >> 5, b = (((c >> 10) & 31) * (v + 1)) >> 5;
                sub[k] = (u16)(r | (g << 5) | (b << 10) | BIT(15));
            }
            glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glFlush(0);
            swiWaitForVBlank();
            input_scan();
            if (i > 6 && i < 23 && (keys_down() & (KEY_START | KEY_A | KEY_TOUCH))) break;
        }
        lcdSwap();                                     // the picture goes back to the normal panels
        for (int y = 0; y < 192; y++) fill_rect(sub, 0, y, 256, y + 1, 0);
    }

    /* Loading card on the bottom screen while studio_boot() builds the sound bank for the opening film (shows
     * straight away at boot). The film starts when the bank is ready; presses on this card never skip it. */
    {
        for (int y = 0; y < 192; y++) fill_rect(ui_back, 0, y, 256, y + 1, RGB15(2 + y / 64, 1 + y / 96, 4 + y / 32));
        draw_text_c(ui_back, font_big_bin, 128, 62, "MEMPHIS SIGIL", RGB15(31, 26, 8));
        draw_text_c(ui_back, font_big_bin, 128, 84, "NORTH MEMPHIS", RGB15(28, 28, 30));
        draw_text_c(ui_back, font_ui_bin, 128, 112, "LOADING THE OPENING FILM...", RGB15(18, 20, 26));
        draw_text_c(ui_back, font_ui_bin, 128, 128, "MS-34C", RGB15(12, 13, 18));
        ui_flip(sub);
    }

    /* The opening film (five crime beats, then the pistol flash), then the title screen. The block only loads after them. */
    north_front_run(sub);

    for (;;) { caw_load_slot(caw_active_slot()); world_run(sub, C_JOE); }
}
