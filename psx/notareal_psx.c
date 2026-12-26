#include <stdint.h>
#include <psxgpu.h>
#include <psxapi.h>
#include <psxpad.h>
#include "notareal_psx.h"

static uint8_t splash_pad[2][34];

void notareal_psx_splash(const uint32_t *splash_raw)
{
    DISPENV disp; DRAWENV draw;
    SetDefDispEnv(&disp, 0, 0, 320, 240);
    SetDefDrawEnv(&draw, 0, 0, 320, 240);
    PutDispEnv(&disp); PutDrawEnv(&draw);
    RECT r = {0, 0, 320, 240};
    LoadImage(&r, splash_raw);
    DrawSync(0);
    InitPAD(splash_pad[0], 34, splash_pad[1], 34);
    StartPAD();
    ChangeClearPAD(0);
    VSync(0);
    SetDispMask(1);
    for (int f = 0; f < 100; f++) {          /* about 1.7 s; START, X or SELECT skips the logo */
        VSync(0);
        PADTYPE *p = (PADTYPE *)splash_pad[0];
        if (f > 10 && p->stat == 0 && (p->type == 4 || p->type == 5 || p->type == 7) &&
            (~p->btn & (PAD_START | PAD_CROSS | PAD_SELECT))) break;
    }
}
