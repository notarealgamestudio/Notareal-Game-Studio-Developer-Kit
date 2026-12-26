// Friendship Bracelets (DS) - boot: the NOTAREAL mark shows for 24 frames (0.4 s), then the title screen with a
// live 3D orbit of Town Square and NEW GAME / CONTINUE. No film: the title is up well inside 2 seconds and a
// frame 120 shot with no keys pressed is the title screen.
#include "fb.h"
#include "fs_data.h"
#include <stdio.h>
#include <string.h>

#include "studio_logop_bin.h"
#include "font_big_bin.h"
#include "font_ui_bin.h"

static u16 *sub;
extern int fb_quit_to_title;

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

static int title_menu_draw(int has_save, int sel, int t)
{
    int v = t * 5; if (v > 31) v = 31;
    u16 *fb = ui_back;
    for (int y = 0; y < 192; y++)
        fill_rect(fb, 0, y, 256, y + 1, RGB15((3 + y / 64) * v / 31, (5 + y / 40) * v / 31, (10 + y / 24) * v / 31));
    if (v <= 2) { ui_flip(sub); return 0; }
    fill_rect(fb, 24, 37, 232, 38, RGB15(v * 20 / 31, v * 18 / 31, v * 16 / 31));
    for (int i = 0; i < 10; i++) {
        int bx = 32 + i * 20;
        fill_rect(fb, bx, 30, bx + 10, 44, RGB15(BEAD[i % 8][0] * v / 255, BEAD[i % 8][1] * v / 255, BEAD[i % 8][2] * v / 255));
    }
    draw_text_c(fb, font_big_bin, 128, 52, "FRIENDSHIP", RGB15(v, v * 18 / 31, v * 23 / 31));
    draw_text_c(fb, font_big_bin, 128, 76, "BRACELETS", RGB15(v, v * 26 / 31, v * 9 / 31));
    draw_text_c(fb, font_ui_bin, 128, 102, "NOTAREAL GAME STUDIO PRESENTS", RGB15(v * 17 / 31, v * 19 / 31, v * 24 / 31));
    int n = has_save ? 2 : 1;
    for (int i = 0; i < n; i++) {
        const char *s = i == 0 ? "NEW GAME" : "CONTINUE";
        int y = has_save ? 118 + i * 18 : 124;
        if (i == sel) {
            fill_rect(fb, 70, y - 4, 186, y + 14, RGB15(v * 26 / 31, v * 8 / 31, v * 15 / 31));
            fill_rect(fb, 70, y - 4, 186, y - 3, RGB15(v, v * 25 / 31, v * 9 / 31));
            fill_rect(fb, 70, y + 13, 186, y + 14, RGB15(v, v * 25 / 31, v * 9 / 31));
        }
        draw_text_c(fb, font_big_bin, 128, y, s, i == sel ? RGB15(v, v * 29 / 31, v * 12 / 31) : RGB15(v * 22 / 31, v * 23 / 31, v * 28 / 31));
    }
    if (has_save) draw_text_c(fb, font_ui_bin, 128, 158, "A / START: PICK   D-PAD: MOVE", RGB15(v * 18 / 31, v * 19 / 31, v * 24 / 31));
    else if ((frame >> 4) & 1) draw_text_c(fb, font_ui_bin, 128, 158, "PRESS A OR START TO BEGIN", RGB15(v, v * 27 / 31, v * 10 / 31));
    draw_text_c(fb, font_ui_bin, 128, 176, "FB-2..FB-10 - EIGHT DISTRICTS, 52 FRIENDS", RGB15(v * 13 / 31, v * 15 / 31, v * 19 / 31));
    ui_flip(sub);
    return n;
}

#define LOGO_FRAMES 4
// returns 0 = new game, 1 = continue
static int title_screen(void)
{
    int t = 0, sel = 0, has_save = fb_save_exists();
    int n = 1;
    fb_music(1);                       // title song = TOWN SQUARE (continues through the creator)
    while (1) {
        input_scan();
        u32 kd = keys_down();
        if (has_save) {
            if (kd & KEY_UP) sel = 0;
            if (kd & KEY_DOWN) sel = 1;
        }
        if (kd & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            int y = tp.py;
            if (has_save && y >= 132 && y <= 152) sel = 1;
            else if (y >= 110 && y <= 132) sel = 0;
        }
        if (t > 2 && (kd & (KEY_A | KEY_START))) { sfx(SFX_OK); return has_save ? sel : 0; }
        if (t < LOGO_FRAMES) {
            int v = t * 9; if (v > 31) v = 31;
            blit_dim(sub, studio_logop_bin, v);
        } else if (t < LOGO_FRAMES + 8 || (frame & 7) == 0 || (has_save && (kd & (KEY_UP | KEY_DOWN | KEY_TOUCH)))) {
            n = title_menu_draw(has_save, sel, t - LOGO_FRAMES);
        }
        (void)n;
        title_top();
        swiWaitForVBlank();
        fx_tick();
        frame++;
        t++;
    }
}

int main(void)
{
    defaultExceptionHandler();
    // Layers (main engine, mode 5): BG2 sky bitmap at 0x06000000 (bank D), BG1 glint overlay (tiles in bank B),
    // 3D in between, OBJ particles from bank E. Bank A holds the textures, F/G the texture palettes, C the HUD.
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_TEXTURE);
    vramSetBankB(VRAM_B_MAIN_BG_0x06020000);
    vramSetBankC(VRAM_C_SUB_BG);
    vramSetBankD(VRAM_D_MAIN_BG_0x06000000);
    vramSetBankE(VRAM_E_MAIN_SPRITE);
    vramSetBankF(VRAM_F_TEX_PALETTE);
    vramSetBankG(VRAM_G_TEX_PALETTE_SLOT1);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    sub = bgGetGfxPtr(bg);
    fb_sub = sub;

    glInit();
    glEnable(GL_TEXTURE_2D | GL_BLEND | GL_OUTLINE);    // no GL_ANTIALIAS: 1 px ink outlines stay crisp
    fx_init();                                         // mode 5 layers, sky, toon table, fog, env map, sprites
    glClearColor(0, 0, 0, 0);
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(48, 256.0 / 192.0, 0.05, 40);

    fb_music_boot();                   // render the drum kit and the loop instruments once
    fb_game_new();
    world_boot();
    while (1) {
        int choice = title_screen();
        if (choice == 1 && fb_load()) {
            fb_msg("WELCOME BACK, %s! (%s)", G.hero_name, fb_save_status);
        } else {
            if (choice == 1) fb_msg("NO SAVE FOUND - STARTING A NEW STORY.");
            fb_game_new();
            screens_creator();
            fb_msg("WELCOME, %s! PRESS START FOR THE MENU.", G.hero_name);
        }
        world_enter(G.district, G.px, G.pz, G.yaw);
        world_run();
    }
    return 0;
}
