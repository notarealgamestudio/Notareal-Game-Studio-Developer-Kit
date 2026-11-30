/* PlayStation HAL (PSn00bSDK): the shared software framebuffer uploaded to 15bpp VRAM, pad, PSG tone.
 * Build with CMakeLists.txt in this folder (PSn00bSDK). The engine is the same mon.c every other
 * console runs; only this file knows about the PlayStation. */
#include <stdint.h>
#include <psxgpu.h>
#include <psxapi.h>
#include <psxpad.h>
#include <psxspu.h>
#include <hwregs_c.h>
#include "../../../../psx/notareal_psx.h"
#include "../source/mon.h"
#include "../source/softfb.h"
extern const uint32_t nr_splash[];
static DISPENV disp[2];
static DRAWENV draw[2];
static int cur;
static uint8_t pad_buff[2][34];
void hal_init(void) {
    ResetGraph(0);
    notareal_psx_splash(nr_splash);          /* every Notareal ROM opens on the logo */
    SetDefDispEnv(&disp[0], 0, 0, 320, 240); SetDefDrawEnv(&draw[0], 0, 0, 320, 240);
    SetDefDispEnv(&disp[1], 0, 240, 320, 240); SetDefDrawEnv(&draw[1], 0, 240, 320, 240);
    cur = 0; PutDispEnv(&disp[0]); SetDispMask(1);
    InitPAD(pad_buff[0], 34, pad_buff[1], 34); StartPAD(); ChangeClearPAD(0);
    SpuInit();
}
void hal_clear(u8 c) { sf_clear(c); }
void hal_rect(i16 x, i16 y, i16 w, i16 h, u8 c) { sf_rect(x, y, w, h, c); }
void hal_creature(i16 x, i16 y, i16 w, u8 shape, u8 tint, u8 flip) { sf_creature(x, y, w, shape, tint, flip); }
void hal_frame(void) {
    RECT r; int i; uint32_t *v = (uint32_t *)FB;
    for (i = 0; i < HAL_SCR_W * HAL_SCR_H; i++) ((u16 *)FB)[i] = PAL16[FB[i]];   /* in place: 1 byte per pixel becomes 2 */
    r.x = 0; r.y = draw[cur ^ 1].clip.y; r.w = 320; r.h = 240;
    LoadImage(&r, v); DrawSync(0); VSync(0); PutDispEnv(&disp[cur ^ 1]); cur ^= 1;
}
u8 hal_pad(void) {
    PADTYPE *p = (PADTYPE *)pad_buff[0]; u8 r = 0; uint16_t b;
    if (p->stat != 0 || !(p->type == 4 || p->type == 5 || p->type == 7)) return 0;
    b = ~p->btn;
    if (b & PAD_RIGHT) r |= P_R; if (b & PAD_LEFT) r |= P_L; if (b & PAD_DOWN) r |= P_D; if (b & PAD_UP) r |= P_U;
    if (b & (PAD_CROSS | PAD_CIRCLE)) r |= P_A; if (b & PAD_SQUARE) r |= P_B; if (b & PAD_START) r |= P_START;
    return r;
}
void hal_sound(u8 voice, u8 note, u8 vol) { (void)voice; (void)note; (void)vol; }
int hal_save(const void *data, int n) { (void)data; (void)n; return 0; }
int hal_load(void *data, int n) { (void)data; (void)n; return 0; }
