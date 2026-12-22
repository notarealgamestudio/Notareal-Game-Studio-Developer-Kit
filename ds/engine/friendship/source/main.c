// Friendship Bracelets (DS) - FB-1 base: the NOTAREAL mark fades up (A, START or a tap skips it),
// the title screen appears on the bottom screen over a live 3D view of Friendship Square, and A or START
// starts the game: the player walks the whole square with the follow camera.
#include "fb.h"
#include <stdio.h>
#include <string.h>

#include "studio_logop_bin.h"
#include "font_big_bin.h"
#include "font_ui_bin.h"

static u16 *sub;

// the studio mark dimmed by v (0..31) so it can fade up from black (ICW intro.c blit_dim)
static void blit_dim(u16 *dst, const void *bin, int v)
{
    const u16 *pal = (const u16 *)bin;
    const u8 *ix = (const u8 *)bin + 512;
    for (int i = 0; i < 256 * 192; i++) {
        u16 c = pal[ix[i]];
        int r = ((c & 31) * (v + 1)) >> 5, g = (((c >> 5) & 31) * (v + 1)) >> 5, b = (((c >> 10) & 31) * (v + 1)) >> 5;
        dst[i] = (u16)(r | (g << 5) | (b << 10) | BIT(15));
    }
}

static const u8 BEAD[8][3] = { { 236, 80, 120 }, { 240, 200, 70 }, { 60, 170, 170 }, { 120, 80, 190 },
                               { 240, 140, 70 }, { 110, 200, 110 }, { 110, 170, 230 }, { 250, 250, 240 } };

static void draw_title(int t)
{
    int v = t * 5; if (v > 31) v = 31;
    u16 *fb = ui_back;
    for (int y = 0; y < 192; y++)
        fill_rect(fb, 0, y, 256, y + 1, RGB15((2 + y / 56) * v / 31, (9 - y / 64) * v / 31, (15 - y / 96) * v / 31));
    if (v <= 2) { ui_flip(sub); return; }
    fill_rect(fb, 24, 37, 232, 38, RGB15(v * 20 / 31, v * 18 / 31, v * 16 / 31));
    for (int i = 0; i < 10; i++) {
        int bx = 32 + i * 20;
        fill_rect(fb, bx, 30, bx + 10, 44, RGB15(BEAD[i % 8][0] * v / 255, BEAD[i % 8][1] * v / 255, BEAD[i % 8][2] * v / 255));
    }
    draw_text_c(fb, font_big_bin, 128, 54, "FRIENDSHIP", RGB15(v, v * 18 / 31, v * 23 / 31));
    draw_text_c(fb, font_big_bin, 128, 78, "BRACELETS", RGB15(v, v * 26 / 31, v * 9 / 31));
    draw_text_c(fb, font_ui_bin, 128, 108, "NOTAREAL GAME STUDIO PRESENTS", RGB15(v * 17 / 31, v * 19 / 31, v * 24 / 31));
    if ((frame >> 4) & 1) draw_text_c(fb, font_ui_bin, 128, 130, "PRESS A OR START TO BEGIN", RGB15(v, v * 27 / 31, v * 10 / 31));
    draw_text_c(fb, font_ui_bin, 128, 156, "D-PAD: WALK/TURN   R: RUN   START: MENU", RGB15(v * 18 / 31, v * 19 / 31, v * 24 / 31));
    draw_text_c(fb, font_ui_bin, 128, 174, "FB-1 BASE - FRIENDSHIP SQUARE", RGB15(v * 13 / 31, v * 15 / 31, v * 19 / 31));
    ui_flip(sub);
}

// Splash then title. Returns 1 when the player starts the game. The logo fades for 24 frames (0.4 s on
// hardware): short enough that the title is up well inside 2 s even when the emulator misses vblanks.
#define LOGO_FRAMES 24
static int title_screen(void)
{
    int t = 0;
    while (1) {
        input_scan();
        u32 kd = keys_down();
        if (t > 2 && (kd & (KEY_A | KEY_START | KEY_TOUCH))) { sfx(SFX_OK); return 1; }
        if (t < LOGO_FRAMES) {
            int v = t * 3; if (v > 31) v = 31;
            blit_dim(sub, studio_logop_bin, v);
        } else if (t < LOGO_FRAMES + 8 || (frame & 7) == 0) {
            draw_title(t - LOGO_FRAMES);
        }
        square_attract_top();
        swiWaitForVBlank();
        frame++;
        t++;
    }
}

int main(void)
{
    defaultExceptionHandler();
    videoSetMode(MODE_0_3D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_TEXTURE);
    vramSetBankB(VRAM_B_TEXTURE);
    vramSetBankD(VRAM_D_TEXTURE);
    vramSetBankF(VRAM_F_TEX_PALETTE);
    vramSetBankG(VRAM_G_TEX_PALETTE_SLOT1);
    vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    sub = bgGetGfxPtr(bg);

    glInit();
    glEnable(GL_TEXTURE_2D | GL_ANTIALIAS | GL_BLEND | GL_OUTLINE);
    for (int i = 0; i < 8; i++) glSetOutlineColor(i, RGB15(3, 2, 5));
    glClearColor(6, 9, 14, 31);
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(48, 256.0 / 192.0, 0.05, 40);

    fb_chars_init();
    square_begin();
    while (1) {
        title_screen();
        world_run(sub, 1);
    }
    return 0;
}
