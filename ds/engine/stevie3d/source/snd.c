// Sound over the shared ARM7 mailbox (shared/mailbox.h). stevie3d reads the mailbox for input already, so the whole
// engine talks to the ARM7 one way: no libnds FIFO, no interrupts. A command is dropped when the ring is full or the
// ARM7 has not set its magic word yet, so a slow ARM7 can never stall a frame.
#include <nds.h>
#include "snd.h"
#include "../../../shared/mailbox.h"

static u32 snd_t(int hz) { if (hz < 1) hz = 1; return (u16)((-(33513982 >> 1) - ((hz + 1) >> 1)) / hz); }

static int posted;

static void post(u32 w0, u32 w1, u32 w2, u32 w3)
{
    Mailbox *mb = MAILBOX;
    if (mb->magic != MB_MAGIC_ARM7) return;            // ARM7 not up yet: drop rather than wait
    u32 wr = mb->wr;
    if (wr - mb->rd >= MB_RING) return;                 // ring full: drop
    volatile MbCmd *c = &mb->cmd[wr % MB_RING];
    c->w0 = w0; c->w1 = w1; c->w2 = w2; c->w3 = w3;
    mb->wr = wr + 1;
    posted++;
}
static u32 head(int op, int ch, int vol, int pan)
{
    if (vol < 0) vol = 0;
    if (vol > 127) vol = 127;
    if (pan < 0) pan = 0;
    if (pan > 127) pan = 127;
    return op | (u32)(ch & 15) << 8 | (u32)vol << 16 | (u32)pan << 24;
}

void snd_psg_ch(int ch, int duty, int hz, int vol, int pan) { post(head(MB_PSG, ch, vol, pan), 0, duty, snd_t(hz * 8)); }
void snd_noise_ch(int ch, int hz, int vol, int pan) { post(head(MB_NOISE, ch, vol, pan), 0, 0, snd_t(hz)); }
void snd_vol(int ch, int vol) { post(head(MB_VOL, ch, vol, 0), 0, 0, 0); }
void snd_stop(int ch) { if (ch >= 0) post(head(MB_KILL, ch, 0, 0), 0, 0, 0); }
void snd_master(int vol) { post(head(MB_MASTER, 0, vol, 0), 0, 0, 0); }
int snd_posts(void) { return posted; }
