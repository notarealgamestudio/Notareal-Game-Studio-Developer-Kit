// ARM9 side of the shared-memory sound/input link (shared/mailbox.h). Same link as
// engine/basketball/source/snd.c: it hands the ARM7's touch/X/Y state to libnds before scanKeys(),
// and turns the engine's beeps into PSG/noise commands for the ARM7.
#include <nds.h>
#include "../../../shared/mailbox.h"

static u32 snd_t(int hz) { if (hz < 1) hz = 1; return (u16)((-(33513982 >> 1) - ((hz + 1) >> 1)) / hz); }

static void post(u32 w0, u32 w1, u32 w2, u32 w3)
{
    Mailbox *mb = MAILBOX;
    if (mb->magic != MB_MAGIC_ARM7) return;            // ARM7 not up yet: drop
    u32 wr = mb->wr;
    if (wr - mb->rd >= MB_RING) return;                 // ring full: drop rather than block
    volatile MbCmd *c = &mb->cmd[wr % MB_RING];
    c->w0 = w0; c->w1 = w1; c->w2 = w2; c->w3 = w3;
    mb->wr = wr + 1;
}
static u32 head(int op, int ch, int vol, int pan)
{
    if (vol < 0) vol = 0; if (vol > 127) vol = 127; if (pan < 0) pan = 0; if (pan > 127) pan = 127;
    return op | (ch & 15) << 8 | vol << 16 | pan << 24;
}

void rail_psg(int ch, int duty, int hz, int vol, int pan) { post(head(MB_PSG, ch, vol, pan), 0, duty, snd_t(hz * 8)); }
void rail_noise(int hz, int vol) { post(head(MB_NOISE, 14, vol, 64), 0, 0, snd_t(hz)); }
void rail_stop(int ch) { if (ch >= 0) post(head(MB_KILL, ch, 0, 0), 0, 0, 0); }

// Input: hand the ARM7's touch/X/Y/lid state to libnds before scanKeys() so keysHeld()/touchRead() work.
void setTransferInputData(touchPosition *touch, u16 buttons);   // libnds (keys.c), not in public headers
void snd_input(void)
{
    Mailbox *mb = MAILBOX;
    if (mb->magic != MB_MAGIC_ARM7) return;
    touchPosition t = { 0 };
    u16 k = mb->keyxy;
    if (!(k & KEYXY_TOUCH)) { t.rawx = mb->rawx; t.rawy = mb->rawy; t.px = mb->px; t.py = mb->py; }
    setTransferInputData(&t, k);
}
