/* Nintendo DS HAL (BlocksDS, libnds): 256x192 16bpp bitmap on the top screen, keys, simple tone.
 * The 2D world and the battle creature rendering both come from the shared software framebuffer. */
#include <nds.h>
#include "../source/mon.h"
#include "../source/softfb.h"

static u16 SCR[HAL_SCR_W * HAL_SCR_H];
static int bgMain;
#ifdef HAL_BOTTOM
static u16 *SUB;   /* the second screen: a 256x192 16bpp bitmap in VRAM bank C */
#endif

void hal_init(void) {
    videoSetMode(MODE_5_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    bgMain = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    bgSetPriority(bgMain, 3);
#ifdef HAL_BOTTOM
    videoSetModeSub(MODE_5_2D | DISPLAY_BG3_ACTIVE);   /* the bottom-screen BG3 bitmap layer has to be switched on (same bug as the rail shooter, b6901f8) */
    vramSetBankC(VRAM_C_SUB_BG);
    REG_BG3CNT_SUB = BG_BMP16_256x256 | BG_BMP_BASE(0) | BG_PRIORITY(3);
    REG_BG3PA_SUB = 1 << 8; REG_BG3PB_SUB = 0; REG_BG3PC_SUB = 0; REG_BG3PD_SUB = 1 << 8;
    REG_BG3X_SUB = 0; REG_BG3Y_SUB = 0;
    SUB = (u16 *)BG_BMP_RAM_SUB(0);
#endif
    soundEnable();
}
#ifdef HAL_BOTTOM
void hal_bottom_clear(u8 c) { int i; for (i = 0; i < 256 * 192; i++) SUB[i] = PAL16[c]; }
void hal_bottom_rect(i16 x, i16 y, i16 w, i16 h, u8 c) {
    i16 xx, yy; u16 col = PAL16[c];
    for (yy = 0; yy < h; yy++) for (xx = 0; xx < w; xx++) {
        i16 px = (i16)(x + xx), py = (i16)(y + yy);
        if (px >= 0 && px < 256 && py >= 0 && py < 192) SUB[py * 256 + px] = col;
    }
}
#endif
void hal_clear(u8 c) { sf_clear(c); }
void hal_rect(i16 x, i16 y, i16 w, i16 h, u8 c) { sf_rect(x, y, w, h, c); }
void hal_creature(i16 x, i16 y, i16 w, u8 shape, u8 tint, u8 flip) { sf_creature(x, y, w, shape, tint, flip); }
void hal_frame(void) {
    int i;
    for (i = 0; i < HAL_SCR_W * HAL_SCR_H; i++) SCR[i] = PAL16[FB[i]];
    dmaCopy(SCR, bgGetGfxPtr(bgMain), sizeof(SCR));
}
u8 hal_pad(void) {
    u8 r = 0;
    scanKeys();
    u16 k = keysHeld();
    if (k & KEY_RIGHT) r |= P_R;
    if (k & KEY_LEFT) r |= P_L;
    if (k & KEY_DOWN) r |= P_D;
    if (k & KEY_UP) r |= P_U;
    if (k & (KEY_A | KEY_TOUCH)) r |= P_A;
    if (k & KEY_B) r |= P_B;
    if (k & KEY_START) r |= P_START;
    return r;
}
void hal_sound(u8 voice, u8 note, u8 vol) {
    /* equal-tempered note number to Hz, PSG square wave at half duty */
    static const u16 HZ[25] = { 131, 139, 147, 156, 165, 175, 185, 196, 208, 220, 233, 247,
        262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494, 523 };
    (void)voice;
    if (!note || !vol) return;
    soundPlayPSG(DutyCycle_50, HZ[(note - 48) % 25], (u8)(vol * 8), 64);
}
/* DS cart saves go through the flashcard's own SRAM; until a save backend is wired the game runs
 * without persistence on this port (the GBA build keeps a real SRAM save). */
int hal_save(const void *data, int n) { (void)data; (void)n; return 0; }
int hal_load(void *data, int n) { (void)data; (void)n; return 0; }
