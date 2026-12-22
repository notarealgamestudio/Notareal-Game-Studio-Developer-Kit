// MEMPHIS SIGIL - Notareal Game Studios. DS music-production workstation prototype (drum machine + 16-step sequencer + song chain).
// Top screen: playback feedback + a "sigil" generated from the pattern data. Bottom screen: stylus editing. All drum sounds are original, synthesised at boot (synth.h).
// Sequencing runs from a hardware-timer interrupt at 96 PPQ (24 ticks per 16th); the ARM7 mailbox sampler (snd.c) plays the voices.
#include <nds.h>
#include <nds/card.h>
#include <fat.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include "nrg.h"
#include "msig.h"
#include "synth.h"
#include "voc.h"
#include "gear.h"
#include "../../../shared/mailbox.h"
#include "groove_bank.h"
#include "font_bin.h"
#include "splash_bin.h"

void snd_sample_ch(int ch, const void *data, u32 bytes, int fmt, int hz, int vol, int pan, int loop);
void snd_stop(int ch);
void snd_master(int vol);
void snd_input(void);
void snd_vol(int ch, int vol);
void snd_mic_start(void *ring, u32 bytes, int hz);
void snd_mic_stop(void);
u32 snd_mic_count(void);
int snd_mic_state(void);
extern const unsigned char nr_gamedata[];
typedef struct { char magic[8]; unsigned capacity, used, count; NrgSection sec[]; } NrgHdr;

#define RGB(r, g, b) (RGB15(r, g, b) | BIT(15))
#define C_BLK RGB(1, 1, 2)
#define C_CHAR RGB(5, 5, 7)
#define C_CHAR2 RGB(8, 8, 10)
#define C_PURP RGB(6, 3, 10)
#define C_PURPH RGB(11, 6, 17)
#define C_GOLD RGB(21, 17, 6)
#define C_GOLDH RGB(29, 25, 11)
#define C_SILV RGB(20, 20, 23)
#define C_RED RGB(24, 3, 3)
#define C_WHITE RGB(30, 30, 30)
static u16 topb[256 * 192], botb[256 * 192];
static u16 *topv, *botv;

// ---------------------------------------------------------------- state shared with the sequencer interrupt
static Proj P;
static int8_t wav[80000] __attribute__((aligned(32)));
static int wavoff[SY_N];
enum { EDIT_PAT_MAX = MS_PATS };
static void bass_fire(int semis, int vel);
static void mel_fire(int m);
static void tape_apply(int fx);
static void gear_refresh(void);
static void keys_refresh(void);
static void bass_build(void);
static int bass_len;
static volatile int editpat, playing, rec, step, tick, chainpos, flash[8], vstep, vpat;
typedef struct { uint8_t t, row, vel; int8_t semis; } Q;
static Q queue[32];
static volatile unsigned qw, qr;
// Memphis gear state: 808 decay (0 SHRT, 1 MID, 2 LONG), roll armed, cowbell scale lock in MEL (0 off, 1 minor, 2 phrygian)
static int bass_decay = 2, mel_cb;
static volatile int roll_on, roll_left, roll_timer, roll_gap, roll_vel;
static int8_t wavd[80000] __attribute__((aligned(32)));       // Tape Dirt send copy (overdriven + soft clipped)
static int8_t wavb[2][12000] __attribute__((aligned(32)));    // long-decay 808 variants (short, mid)
static const int bass_bd_len[2] = { 4000, 9000 };
typedef struct { uint8_t row, vel, ticks; int8_t semis; } Echo;
static Echo echoes[32];
static volatile int necho;
static const uint8_t ROWPAN[8] = { 64, 64, 80, 40, 90, 100, 30, 64 };
// the four drum kits (same order and numbers as kit/nrsigil.js KIT_LIST); row 7 is always the bass
static const uint8_t KIT_SND[4][8] = {
    { S_KICK808,   S_SNARE,  S_CLAP, S_CHAT, S_OHAT, S_COWBELL, S_RIM,  S_BASS808 },
    { S_KICKPUNCH, S_SNARE2, S_CLAP, S_CHAT, S_OHAT, S_RIM,     S_PERC, S_BASS808 },
    { S_KICK808,   S_SNARE,  S_CLAP, S_METALHAT, S_OHAT, S_PERC, S_COWBELL, S_BASS808 },
    { S_KICKPUNCH, S_SNARE,  S_CLAP, S_CHAT, S_OHAT, S_COWBELL, S_PERC, S_BASS808 }
};
static const char *const KIT_NAME[4] = { "GRAVEYARD", "CASSETTE", "HOLLOW", "CLUB" };
static void kit_apply(int k) { if (k < 0 || k >= MS_KITS) k = 0; P.kit = (uint8_t)k; for (int r = 0; r < 8; r++) P.snd[r] = KIT_SND[k][r]; }
static int mel_len;
static void qput(int t, int row, int vel, int semis) { unsigned w = qw; if (w - qr >= 32) return; queue[w & 31] = (Q){ t, row, vel, semis }; qw = w + 1; }

static int cur_rec_step(void) { if (P.grid_mode) return tick >= 16 ? (step + 1) % 12 : step; return (step + (tick >= 12)) & 15; }
static void echo_add(int row, int vel, int semis, int ticks)
{
    if (necho >= 32) return;
    Echo *e = &echoes[necho]; e->row = (uint8_t)row; e->vel = (uint8_t)vel; e->semis = (int8_t)semis; e->ticks = (uint8_t)ticks; necho++;
}
static void echo_play(int row, int vel, int semis)
{
    if (vel < 1) return;
    int s = P.snd[row]; if (s >= SY_N) s = 0;
    int hz = sy_rate(P.pitch[row] + semis) * gear_speed_pct(P.screwed_speed) / 100;
    const int8_t *buf = wav + wavoff[s]; int len = SY_LEN[s] & ~3;
    if (row == 7 && s == S_BASS808 && bass_decay < 2) { buf = wavb[bass_decay]; len = bass_bd_len[bass_decay]; }
    snd_sample_ch(11, buf, len, 0, hz, vel, ROWPAN[row], 0);           // channel 11 = slapback echo bus
}
static void fire(int row, int vel, int semis)
{
    int s = P.snd[row]; if (s >= SY_N) s = 0; int hz = sy_rate(P.pitch[row] + semis) * gear_speed_pct(P.screwed_speed) / 100;
    int v = vel * P.vol[row] / 127; if (v > 127) v = 127;
    if (row == 7 && P.bassv < 8) { bass_fire(semis, v); flash[row] = 10; return; }
    if (row == 3) snd_stop(4);                                         // closed hat chokes the open hat
    const int8_t *buf = wav + wavoff[s]; int len = SY_LEN[s] & ~3;
    if (row == 7 && s == S_BASS808 && bass_decay < 2) { buf = wavb[bass_decay]; len = bass_bd_len[bass_decay]; }
    snd_sample_ch(row, buf, len, 0, hz, v, ROWPAN[row], 0);
    if (row < 8) {
        int d = gear_send_dirt(P.row_fx_send[row]), e = gear_send_echo(P.row_fx_send[row]);
        if (d) snd_sample_ch(12, wavd + wavoff[s], SY_LEN[s] & ~3, 0, hz, (v * d + 9) / 18, ROWPAN[row], 0);   // channel 12 = Tape Dirt aux send
        if (e) { echo_add(row, (v * e + 9) / 18, semis, 19); echo_add(row, (v * e + 18) / 36, semis, 37); }     // slapback: two repeats
    }
    flash[row] = 10;
}
static void trig_step(int pp, int st)
{
    for (int r = 0; r < 8; r++) { int v = P.pat[pp][r][st]; if (v) fire(r, v, r == 7 ? P.note[pp][st] + (P.bassnote - SY_ROOT_MIDI) : 0); }
    { int m = P.mel[pp][st]; if (m != MS_MEL_REST) mel_fire(12 * (P.meloct + 1) + m); }   // the melody layer, channel 9
}
static void seq_isr(void)
{
    while (qr != qw)
    {   Q q = queue[qr & 31]; qr++;
        if (q.t == 0) { fire(q.row, q.vel, q.semis); if (rec && playing) { int pp = P.songmode ? P.chain[chainpos] : editpat; int s = cur_rec_step(); P.pat[pp][q.row][s] = q.vel ? q.vel : 100; if (q.row == 7) P.note[pp][s] = q.semis - (P.bassnote - SY_ROOT_MIDI); } }
        else if (q.t == 1) { for (int c = 0; c < 8; c++) snd_stop(c); roll_left = 0; necho = 0; }
        else if (q.t == 2) snd_master(q.vel);
    }
    if (bass_len > 0 && --bass_len == 0) snd_stop(7);
    if (mel_len > 0 && --mel_len == 0) snd_stop(9);
    for (int i = 0; i < necho; )
    {   if (--echoes[i].ticks == 0) { echo_play(echoes[i].row, echoes[i].vel, echoes[i].semis); echoes[i] = echoes[--necho]; }
        else i++;
    }
    if (!playing) { roll_left = 0; return; }
    if (roll_left > 0 && --roll_timer <= 0) { fire(3, roll_vel * 3 / 4, 0); roll_left--; roll_timer = roll_gap; }
    int pp = P.songmode ? P.chain[chainpos] : editpat; if (pp >= MS_PATS) pp = 0;
    int ns = gear_steps(P.grid_mode);
    int sw = (!P.grid_mode && (step & 1)) ? P.swing : 0;
    if (tick == sw) { vstep = step; vpat = pp; trig_step(pp, step); if (roll_on && P.pat[pp][3][step]) { roll_left = 3; roll_gap = gear_roll_gap(P.grid_mode); roll_timer = roll_gap; roll_vel = P.pat[pp][3][step]; } }
    if (++tick >= gear_ticks_per_step(P.grid_mode))
    {   tick = 0; if (++step >= ns) { step = 0; if (P.songmode && P.chainlen) { if (++chainpos >= P.chainlen) chainpos = 0; } } }
}
static void seq_timer(void) { timerStop(0); int f = (P.bpm * gear_speed_pct(P.screwed_speed) * 8 + 250) / 500; if (f < 1) f = 1; timerStart(0, ClockDivider_64, TIMER_FREQ_64(f), seq_isr); }

// ---------------------------------------------------------------- 2D drawing on RAM framebuffers
static u16 *fb;
static inline void px(int x, int y, u16 c) { if ((unsigned)x < 256 && (unsigned)y < 192) fb[y * 256 + x] = c; }
static void rect(int x, int y, int w, int h, u16 c) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) px(i, j, c); }
static void frame(int x, int y, int w, int h, u16 c) { for (int i = x; i < x + w; i++) { px(i, y, c); px(i, y + h - 1, c); } for (int j = y; j < y + h; j++) { px(x, j, c); px(x + w - 1, j, c); } }
static void text(int x, int y, const char *s, u16 c) { for (; *s; s++, x += 8) { int ch = *s; if (ch >= 'a' && ch <= 'z') ch -= 32; if (ch <= 32 || ch > 127) continue; const u8 *g = font_bin + (ch - 32) * 64; for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) { px(x + i + 1, y + j + 1, 0x8000); px(x + i, y + j, c); } } }
static void textc(int cx, int y, const char *s, u16 c) { text(cx - (int)strlen(s) * 4, y, s, c); }
static void line(int x0, int y0, int x1, int y1, u16 c)
{
    int dx = x1 > x0 ? x1 - x0 : x0 - x1, dy = y1 > y0 ? y0 - y1 : y1 - y0, sx = x0 < x1 ? 1 : -1, sy = y0 < y1 ? 1 : -1, e = dx + dy;
    for (int n = 0; n < 600; n++) { px(x0, y0, c); if (x0 == x1 && y0 == y1) break; int e2 = 2 * e; if (e2 >= dy) { e += dy; x0 += sx; } if (e2 <= dx) { e += dx; y0 += sy; } }
}
static inline int sn(int a) { return sy_lut[a & 255]; }
static inline int cs(int a) { return sy_lut[(a + 64) & 255]; }
static void hgrad(int y0, int y1, u16 ca, u16 cb) { for (int y = y0; y < y1; y++) { int t = (y - y0) * 32 / (y1 - y0); int r = ((ca & 31) * (32 - t) + (cb & 31) * t) >> 5, g = (((ca >> 5) & 31) * (32 - t) + ((cb >> 5) & 31) * t) >> 5, b = (((ca >> 10) & 31) * (32 - t) + ((cb >> 10) & 31) * t) >> 5; for (int x = 0; x < 256; x++) fb[y * 256 + x] = RGB(r, g, b); } }

// ---------------------------------------------------------------- touch + buttons (immediate mode)
static int pdown, pheld, prel, tx_, ty_, holdf, lastx, lasty, rep;
static int hit(int x, int y, int w, int h, int ax, int ay) { return ax >= x && ax < x + w && ay >= y && ay < y + h; }
static int button(int x, int y, int w, int h, const char *lab, int on, int repeat)
{
    int inside = hit(x, y, w, h, tx_, ty_) && pheld;
    rect(x, y, w, h, on ? C_PURPH : inside ? C_CHAR2 : C_CHAR); frame(x, y, w, h, on ? C_GOLD : C_PURP);
    int tw = (int)strlen(lab) * 8; text(x + (w - tw) / 2, y + (h - 8) / 2, lab, on ? C_GOLDH : C_SILV);
    if (!hit(x, y, w, h, tx_, ty_)) return 0;
    if (pdown) return 1; if (repeat && pheld && holdf > 18 && (holdf % 5) == 0) return 1; return 0;
}

// ---------------------------------------------------------------- project / files
static uint8_t ramslot[8][MS_SIZE + 16]; static int ramlen[8]; static int sd_ok, slot, slotfile[8];
static char msg[40] = "READY"; static int msgt;
static void say(const char *s) { strncpy(msg, s, 39); msg[39] = 0; msgt = 240; }
static void default_project(void)
{
    memset(&P, 0, sizeof P); strcpy(P.name, "FIRST SESSION"); P.bpm = 92; P.swing = 3; P.master = 110; P.npat = MS_PATS; P.chainlen = 4; P.chain[0] = 0; P.chain[1] = 0; P.chain[2] = 1; P.chain[3] = 0; P.bassnote = 33; P.bassv = 0xFF; P.tape = 0;
    const uint8_t sd[8] = { S_KICK808, S_SNARE, S_CLAP, S_CHAT, S_OHAT, S_COWBELL, S_RIM, S_BASS808 }; for (int r = 0; r < 8; r++) { P.snd[r] = sd[r]; P.vol[r] = 100; P.pitch[r] = 0; }
    P.vol[0] = 118; P.vol[3] = 80; P.vol[5] = 70; P.vol[7] = 115;
    P.kit = 0; P.melv = 0; P.meloct = 4; memset(P.mel, MS_MEL_REST, sizeof P.mel);
    P.vocal_slot = 255; P.vocal_rate_mode = 0; P.vocal_trim_start = 0; P.vocal_trim_end = 600; P.vocal_pitch = 0; P.vocal_flags = 0; P.grid_mode = 0; P.grit_mode = 0; P.screwed_speed = 0; memset(P.row_fx_send, 0, sizeof P.row_fx_send); bass_decay = 2; mel_cb = 0; roll_on = 0;
    {   static const uint8_t mel0[16] = { 12, 255, 255, 15, 255, 19, 255, 255, 17, 255, 255, 12, 255, 255, 255, 255 };
        for (int p = 0; p < 2; p++) for (int s2 = 0; s2 < 16; s2++) P.mel[p][s2] = mel0[s2]; }
    static const uint8_t kA[16] = { 1,0,0,0, 0,0,1,0, 0,0,1,0, 0,0,0,0 }, kB[16] = { 1,0,0,1, 0,0,0,0, 1,0,1,0, 0,0,0,1 };
    for (int p = 0; p < 2; p++) for (int s = 0; s < 16; s++)
    {   const uint8_t *k = p ? kB : kA; if (k[s]) P.pat[p][0][s] = s == 0 ? 127 : 100;
        if (s == 4 || s == 12) { P.pat[p][1][s] = 118; P.pat[p][2][s] = 80; }
        if (!(s & 1)) P.pat[p][3][s] = (s & 3) ? 64 : 90; else if (p) P.pat[p][3][s] = 40;
        if (s == 14) P.pat[p][4][s] = 90; if (p && s == 7) P.pat[p][5][s] = 90; if (s == 10 && p) P.pat[p][6][s] = 90;
    }
    static const uint8_t bs[16] = { 1,0,0,0, 0,0,0,1, 0,0,1,0, 0,0,0,0 }; static const int8_t bn[16] = { 0,0,0,0, 0,0,0,7, 0,0,3,0, 0,0,0,0 };
    for (int p = 0; p < 2; p++) for (int s = 0; s < 16; s++) if (bs[s]) { P.pat[p][7][s] = 105; P.note[p][s] = bn[s] + (p && s == 10 ? 2 : 0); }
    for (int p = 2; p < MS_PATS; p++) for (int r = 0; r < 8; r++) for (int s = 0; s < 16; s++) P.pat[p][r][s] = GRV[(p * 7 + 1) % GRV_N][r][s];   // C-E start as Korg M01 grooves
    for (int s = 0; s < 16; s++) P.pat[2][7][s] = 0; for (int p = 3; p < MS_PATS; p++) for (int s = 0; s < 16; s++) P.pat[p][7][s] = 0;
}
static void load_cfg(void)
{
    const NrgHdr *H = (const NrgHdr *)nr_gamedata; if (!H->used) return;
    for (unsigned i = 0; i < H->count; i++) if (!memcmp(H->sec[i].id, "SGPJ", 4)) { Proj t; if (!ms_unpack(&t, nr_gamedata + H->sec[i].off, H->sec[i].size)) P = t; }
}
static void after_load(void)
{   if (P.tape > 4) P.tape = 0; if (P.bassv > 7 && P.bassv != 0xFF) P.bassv = 0xFF; if (P.kit >= MS_KITS) P.kit = 0; if (P.melv > 11) P.melv = 0; if (P.meloct < 2 || P.meloct > 5) P.meloct = 4;
    if (P.vocal_slot != 255 && P.vocal_slot > 1) P.vocal_slot = 255;   // this build has two vocal take slots
    if (P.vocal_rate_mode >= VOC_RATES) P.vocal_rate_mode = 0;
    if (P.vocal_trim_start > 600) P.vocal_trim_start = 600; if (P.vocal_trim_end > 600) P.vocal_trim_end = 600;
    if (P.vocal_trim_end < P.vocal_trim_start) P.vocal_trim_end = P.vocal_trim_start;
    if (P.vocal_pitch < -12) P.vocal_pitch = -12; if (P.vocal_pitch > 12) P.vocal_pitch = 12;
    P.vocal_flags &= 0x1F; if (P.grid_mode > 1) P.grid_mode = 0; if (P.grit_mode > 2) P.grit_mode = 0; if (P.screwed_speed > 2) P.screwed_speed = 0;
    gear_refresh(); }
static void slotpath(char *o, int n, const char *ext) { sprintf(o, "fat:/MEMPHIS_SIGIL/PROJECTS/SONG_%03d%s", n + 1, ext); }
static int rdfile(const char *p, Proj *t)
{
    FILE *f = fopen(p, "rb"); if (!f) return 9; static uint8_t b[MS_SIZE + 16]; int n = fread(b, 1, sizeof b, f); fclose(f); return ms_unpack(t, b, n);
}
static int save_slot(int n)
{
    static uint8_t b[MS_SIZE + 16]; int len = ms_pack(&P, b); memcpy(ramslot[n], b, len); ramlen[n] = len; if (!sd_ok) return 1;
    char p[64], tmp[64], bak[64]; slotpath(p, n, ".msig"); slotpath(tmp, n, ".tmp"); slotpath(bak, n, ".bak");
    FILE *f = fopen(tmp, "wb"); if (!f) return 2; int w = fwrite(b, 1, len, f); fclose(f); if (w != len) { remove(tmp); return 2; }
    Proj chk; if (rdfile(tmp, &chk)) { remove(tmp); return 3; }                      // verify before replacing the good file
    remove(bak); rename(p, bak); if (rename(tmp, p)) return 2; slotfile[n] = 1; return 0;
}
static int load_slot(int n)
{
    Proj t; char p[64]; int r;
    if (sd_ok) { slotpath(p, n, ".msig"); if (!(r = rdfile(p, &t))) { P = t; after_load(); return 0; } slotpath(p, n, ".bak"); if (!rdfile(p, &t)) { P = t; after_load(); return 4; } }   // 4 = recovered from .bak
    if (ramlen[n] && !ms_unpack(&t, ramslot[n], ramlen[n])) { P = t; after_load(); return 1; }
    return 9;
}

// ---------------------------------------------------------------- UI state
enum { SC_MENU, SC_STUDIO, SC_ABOUT, SC_HOLLOW };
enum { T_SEQ, T_PADS, T_808, T_MEL, T_SONG, T_MIX, T_FILE, T_TAPE, T_KEYS, T_VOC };
static int scene = SC_MENU, tab = T_SEQ, selrow, grv, clip_ok, oct, frames;
static struct { uint8_t pat[8][32]; uint8_t note[32]; } clip;
static unsigned rngs = 0x1234567;
static int rnd(void) { rngs ^= rngs << 13; rngs ^= rngs >> 17; rngs ^= rngs << 5; return rngs & 0x7fffffff; }
static void set_bpm(int b) { if (b < 40) b = 40; if (b > 240) b = 240; if (b != P.bpm) { P.bpm = b; seq_timer(); } }
static void transport_play(int on) { if (on) { step = 0; tick = 0; chainpos = 0; roll_left = 0; playing = 1; } else { playing = 0; qput(1, 0, 0, 0); } }
static void rand_pattern(int p)
{
    memset(P.pat[p], 0, sizeof P.pat[p]); memset(P.note[p], 0, sizeof P.note[p]);
    for (int s = 0; s < 16; s++)
    {   if (s == 0 || (!(s & 3) && rnd() % 3 == 0) || (s & 1 && rnd() % 7 == 0) || (s == 10 && rnd() & 1)) P.pat[p][0][s] = s ? 100 : 127;
        if (s == 4 || s == 12) { P.pat[p][1][s] = 118; if (rnd() & 1) P.pat[p][2][s] = 85; } else if (rnd() % 11 == 0) P.pat[p][1][s] = 50;
        if (!(s & 1)) P.pat[p][3][s] = 55 + (rnd() % 4) * 14; else if (rnd() % 4 == 0) P.pat[p][3][s] = 40;
        if (s == 14 && rnd() % 3 == 0) P.pat[p][4][s] = 90; if (rnd() % 14 == 0) P.pat[p][5][s] = 80; if (rnd() % 16 == 0) P.pat[p][6][s] = 80;
        if (rnd() % 5 == 0) { P.pat[p][7][s] = 100; P.note[p][s] = (int[]){ 0, 0, 3, 5, 7, 10, 12 }[rnd() % 7]; }
    }
}

// ---------------------------------------------------------------- screens
static void draw_sigil(int cx, int cy, int R)
{
    int rot = (frames * P.bpm) >> 6; int pp = playing ? vpat : editpat; int cur = playing ? vstep : -1;
    for (int i = 0; i < 64; i++) line(cx + (R * cs(i * 4)) / 32767, cy + (R * sn(i * 4)) / 32767, cx + (R * cs(i * 4 + 4)) / 32767, cy + (R * sn(i * 4 + 4)) / 32767, C_CHAR2);
    int nx[16], ny[16];
    for (int i = 0; i < 16; i++) { int a = i * 16 + (rot >> 3) - 64; nx[i] = cx + (R * cs(a)) / 32767; ny[i] = cy + (R * sn(a)) / 32767; }
    for (int s = 0; s < 16; s++)
    {   if (P.pat[pp][0][s]) line(nx[s], ny[s], nx[(s + 5) & 15], ny[(s + 5) & 15], C_SILV);
        if (P.pat[pp][1][s]) line(nx[s], ny[s], nx[(s + 7) & 15], ny[(s + 7) & 15], C_RED);
        if (P.pat[pp][2][s]) line(nx[s], ny[s], nx[(s + 3) & 15], ny[(s + 3) & 15], C_GOLD);
        if (P.pat[pp][5][s] || P.pat[pp][6][s]) { rect(nx[s] - 2, ny[s] - 2, 5, 5, C_GOLDH); }
    }
    int seen[13] = { 0 }, nn = 0; for (int s = 0; s < 16; s++) if (P.pat[pp][7][s] && P.note[pp][s] >= 0 && P.note[pp][s] < 13 && !seen[(int)P.note[pp][s]]) { seen[(int)P.note[pp][s]] = 1; nn++; }
    int sides = 3 + nn; if (sides > 9) sides = 9; int r2 = R * 6 / 10;
    for (int i = 0; i < sides; i++) { int a0 = i * 256 / sides - rot, a1 = ((i + 2) % sides) * 256 / sides - rot; if (sides % 2 == 0) a1 = ((i + 1) % sides) * 256 / sides - rot;
        line(cx + (r2 * cs(a0)) / 32767, cy + (r2 * sn(a0)) / 32767, cx + (r2 * cs(a1)) / 32767, cy + (r2 * sn(a1)) / 32767, C_PURPH); }
    int hatn = 0; for (int s = 0; s < 16; s++) hatn += P.pat[pp][3][s] ? 1 : 0; int r3 = R * 3 / 10;
    for (int i = 0; i < 16; i++) if (i < hatn) { int a = i * 16 + rot; px(cx + (r3 * cs(a)) / 32767, cy + (r3 * sn(a)) / 32767, C_SILV); px(cx + (r3 * cs(a)) / 32767 + 1, cy + (r3 * sn(a)) / 32767, C_SILV); }
    for (int k = 0; k < P.chainlen; k++) { int a = k * 256 / (P.chainlen ? P.chainlen : 1) - 64; int rr = R + 7; rect(cx + (rr * cs(a)) / 32767 - 1, cy + (rr * sn(a)) / 32767 - 1, 3, 3, (P.songmode && k == chainpos && playing) ? C_GOLDH : C_PURPH); }
    int kr = 3 + flash[0]; for (int i = 0; i < 24; i++) { int a = i * 256 / 24; px(cx + (kr * cs(a)) / 32767, cy + (kr * sn(a)) / 32767, flash[0] ? C_RED : C_PURPH); }
    for (int i = 0; i < 16; i++) { int on = 0; for (int r = 0; r < 8; r++) if (P.pat[pp][r][i]) on = 1; u16 c = i == cur ? C_WHITE : on ? C_GOLD : C_PURP; int sz = i == cur ? 3 : on ? 2 : 1; rect(nx[i] - sz / 2, ny[i] - sz / 2, sz, sz, c); }
}
static void draw_top(void)
{
    fb = topb; hgrad(0, 192, C_BLK, C_PURP); static const char *nm[] = { "A", "B", "C", "D", "E" };
    textc(128, 4, "MEMPHIS SIGIL", C_GOLDH); textc(128, 14, "NOTAREAL GAME STUDIOS", C_SILV); line(40, 25, 216, 25, C_GOLD);
    if (scene == SC_STUDIO || scene == SC_MENU) draw_sigil(128, 104, 56);
    if (scene == SC_STUDIO)
    {   char b[32]; sprintf(b, "BPM %d", P.bpm); text(6, 32, b, C_GOLDH); sprintf(b, "PAT %s", nm[(playing ? vpat : editpat) % 5]); text(6, 44, b, C_SILV);
        sprintf(b, "STEP %02d", (playing ? vstep : 0) + 1); text(6, 56, b, C_SILV); text(6, 68, playing ? (rec ? "REC" : "PLAY") : "STOP", rec && playing ? C_RED : playing ? C_GOLDH : C_CHAR2);
        text(6, 80, P.songmode ? "SONG" : "LOOP", C_PURPH); if (P.songmode) { sprintf(b, "POS %d/%d", chainpos + 1, P.chainlen); text(6, 92, b, C_PURPH); }
        text(6, 170 - 26, P.name, C_CHAR2);
        for (int r = 0; r < 8; r++) { int h = flash[r] * 4; rect(238, 34 + r * 18, 12, 14, C_CHAR); rect(238, 34 + r * 18 + 14 - h * 14 / 40, 12, h * 14 / 40, r == 0 ? C_RED : C_GOLD); text(218, 37 + r * 18, SY_SHORT[P.snd[r]], C_CHAR2); }
        int cur = playing ? vstep : -1, pp = playing ? vpat : editpat;
        int ns = gear_steps(P.grid_mode), sx = P.grid_mode ? 17 : 13;
        for (int i = 0; i < ns; i++) { int on = 0; for (int r = 0; r < 8; r++) if (P.pat[pp][r][i]) on = 1; rect(24 + i * sx, 170, 10, 8, i == cur ? C_GOLDH : on ? C_PURPH : C_CHAR); if (!P.grid_mode ? !(i & 3) : !(i % 3)) rect(24 + i * sx, 180, 10, 2, C_GOLD); }
        if (P.grid_mode) text(6, 104, "12T GRID", C_GOLD); if (roll_on) text(6, 116, "ROLL", C_GOLDH);
    }
    else if (scene == SC_MENU) textc(128, 172, "STYLUS TO CHOOSE", C_CHAR2);
    char b[40]; sprintf(b, "RAM %dK", (int)((sizeof wav + sizeof topb * 2 + sizeof ramslot + sizeof P) / 1024)); text(190, 182, b, C_CHAR2); text(6, 182, "MS PROTOTYPE 0.1", C_CHAR2);
}
static void note_name(int midi, char *o) { static const char *n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; sprintf(o, "%s%d", n[midi % 12], midi / 12 - 1); }
static int dcell_r = -1, dcell_s = -1, dpaint, dmoved, dcycled;
static void cell_set(int r, int s, int v) { P.pat[editpat][r][s] = v; }

// ---------------------------------------------------------------- TAPE: six-track mixtape (slots 1-6) + tape deck (lo-fi on the drum sounds)
static int8_t wav0[80000] __attribute__((aligned(32)));      // the clean rendered sounds; the tape deck re-colours a copy of these
static int tape_fx;                                          // 0 CLEAN, 1 WARM, 2 WORN, 3 RADIO, 4 DEAD
static const char *TAPE_NAMES[5] = { "CLEAN", "WARM", "WORN", "RADIO", "DEAD" };
enum { SG_GRAVE = 1, SG_EYE = 2, SG_SIX = 4, SG_CANDLE = 8, SG_SERP = 16, SG_DEAD = 32 };
typedef struct { uint8_t day, week, battles, gigs, hollow, sigils, beaten; uint16_t cash, respect; } Prog;
static Prog pg; static int career;                          // career = playing through The Hollow (sigils lock sounds); FREE STUDIO has everything
static int ok_bit(int bit) { return !career || !bit || (pg.sigils & bit); }
static int key_lock(int v) { static const uint8_t L[12] = { 0, 0, 0, 0, 0, SG_CANDLE, SG_EYE, SG_DEAD, 0, 0, 0, SG_SERP }; return L[v]; }
static int bass_lock(int v) { static const uint8_t L[8] = { 0, 0, 0, 0, 0, SG_GRAVE, SG_SERP, SG_GRAVE }; return L[v]; }
static int kenv_on, kenv_t, kenv_rel, kenv_perc, kenv_v;
static int hsub;
static int mix_done_shown;
static void apply_grit(int8_t *d, int n)
{   if (!P.grit_mode) return;
    int prev = 0;
    for (int i = 0; i < n; i++)
    {   int v = d[i]; if (!(i & 1)) { prev = gear_grit_quant(v, P.grit_mode); } d[i] = (int8_t)prev; }   // quantise + 11025 Hz sample-and-hold
}
static void dirt_build(void)
{   int total = 0; for (int i = 0; i < SY_N; i++) { int e = (wavoff[i] + SY_LEN[i] + 3) & ~3; if (e > total) total = e; }
    for (int k = 0; k < total; k++)
    {   int v = wav0[k] * 2; v = v > 80 ? 80 + (v - 80) / 4 : v < -80 ? -80 + (v + 80) / 4 : v;   // overdrive + soft clip
        wavd[k] = (int8_t)(v > 127 ? 127 : v < -128 ? -128 : v); }
    DC_FlushRange(wavd, sizeof wavd);
}
static void bass_build(void)
{   int full = SY_LEN[S_BASS808] & ~3;
    for (int d = 0; d < 2; d++)
    {   int n = bass_bd_len[d]; if (n > full) n = full; const int8_t *c = wav + wavoff[S_BASS808];
        for (int k = 0; k < n; k++) { int env = (n - k) * 32767 / n; wavb[d][k] = (int8_t)((int)((int64_t)c[k] * env >> 15)); }
    }
    DC_FlushRange(wavb, sizeof wavb);
}
static void tape_apply(int fx)
{   // per tape mode: lowpass, quantise bits, drive (x16), soft-clip knee, hiss bits, wow/flutter depth (samples) and cycle speed
    static const uint8_t lp[5] = { 255, 150, 110, 70, 90 }, bits[5] = { 8, 8, 6, 5, 4 }, gain[5] = { 16, 22, 26, 18, 34 };
    static const uint8_t clip[5] = { 127, 92, 78, 70, 60 }, hiss[5] = { 0, 1, 2, 3, 4 }, wob[5] = { 0, 4, 10, 6, 26 };
    static const uint32_t wob_inc[5] = { 0, 780000u, 1170000u, 520000u, 1450000u };
    tape_fx = fx; P.tape = (uint8_t)fx; int total = 0; for (int i = 0; i < SY_N; i++) { int e = (wavoff[i] + SY_LEN[i] + 3) & ~3; if (e > total) total = e; }
    for (int i = 0; i < SY_N; i++)
    {   int n = SY_LEN[i] & ~3, y = 0; int8_t *d = wav + wavoff[i]; const int8_t *c = wav0 + wavoff[i];
        SyRng r = { 0x7A9E1234u + (uint32_t)i * 977u }; uint32_t ph = 0;
        for (int k = 0; k < n; k++)
        {   int pos = k; if (wob[fx]) { ph += wob_inc[fx]; pos += (int)((int64_t)sy_lut[ph >> 24] * wob[fx] >> 15); if (pos < 0) pos = 0; if (pos >= n) pos = n - 1; }
            int v = c[pos]; v = (v * gain[fx]) >> 4;
            if (fx) { int t = clip[fx]; v = v > t ? t + (v - t) / 4 : v < -t ? -t + (v + t) / 4 : v; }   // soft-clip saturation
            y += ((v - y) * lp[fx]) >> 8; v = fx ? y : v;
            if (fx) v += sy_noise(&r) >> (15 - hiss[fx]);   // gentle tape hiss floor
            if (v > 127) v = 127; if (v < -128) v = -128;
            v &= ~((1 << (8 - bits[fx])) - 1); d[k] = (int8_t)v; }
    }
    for (int k = total; k < 80000; k++) wav[k] = 0;
    apply_grit(wav, 80000);
    bass_build();
    DC_FlushRange(wav, sizeof wav);
}
static void gear_refresh(void) { tape_apply(P.tape); keys_refresh(); }
static void name_begin(void);
static void slot_name(int n, char *o) { o[0] = 0; if (!ramlen[n]) return; memcpy(o, ramslot[n] + 8, 15); o[15] = 0; }
static int tape_filled(void) { int c = 0; for (int i = 0; i < 6; i++) if (ramlen[i] || slotfile[i]) c++; return c; }
static void tape_bottom(int top)
{   char b[40]; int filled = tape_filled(); sprintf(b, "TAPE 001  %d/6", filled); text(4, top, b, C_GOLD);
    { char nm[16]; strncpy(nm, P.name, 15); nm[15] = 0; text(124, top, nm[0] ? nm : "UNTITLED", C_SILV); }
    for (int i = 0; i < 6; i++)
    {   int x = 3 + (i % 3) * 84, y = top + 12 + (i / 3) * 30, used = ramlen[i] || slotfile[i];
        rect(x, y, 80, 28, slot == i ? C_PURPH : C_CHAR); frame(x, y, 80, 28, used ? C_GOLD : C_PURP);
        sprintf(b, "TRACK %02d", i + 1); text(x + 4, y + 2, b, used ? C_GOLDH : C_SILV);
        char nm[16]; slot_name(i, nm); if (used) { nm[10] = 0; text(x + 4, y + 13, nm[0] ? nm : "SAVED", C_SILV); } else text(x + 4, y + 13, "EMPTY", C_CHAR2);
        if (pdown && hit(x, y, 80, 28, tx_, ty_)) slot = i;
    }
    if (button(3, top + 74, 38, 14, "SAVE", 0, 0)) { int r = save_slot(slot); say(r == 0 ? "SAVED TO SD" : r == 1 ? "SAVED TO RAM" : r == 3 ? "VERIFY FAILED" : "SD WRITE ERROR"); }
    if (button(44, top + 74, 38, 14, "LOAD", 0, 0)) { int r = load_slot(slot); say(r == 9 ? "NOTHING IN SLOT" : "LOADED"); if (r != 9) seq_timer(); }
    if (button(85, top + 74, 38, 14, "NAME", 0, 0)) name_begin();
    if (button(126, top + 74, 62, 14, P.screwed_speed == 0 ? "SPD 100" : P.screwed_speed == 1 ? "SPD 85" : "SPD 75", P.screwed_speed != 0, 0))
    {   P.screwed_speed = (uint8_t)((P.screwed_speed + 1) % 3); seq_timer(); say(P.screwed_speed == 0 ? "SPEED 100%" : P.screwed_speed == 1 ? "SCREWED 85%" : "SCREWED 75%"); }
    for (int i = 0; i < 5; i++) if (button(3 + i * 49, top + 90, 47, 15, (i >= 3 && !ok_bit(SG_DEAD)) ? "LOCK" : TAPE_NAMES[i], tape_fx == i, 0)) { if (i >= 3 && !ok_bit(SG_DEAD)) say("NEEDS DEAD FREQUENCY"); else { tape_apply(i); say(TAPE_NAMES[i]); } }
    if (filled >= 6) { text(4, top + 108, "MIXTAPE COMPLETE", C_GOLDH); if (!mix_done_shown) { mix_done_shown = 1; say("THE HOLLOW UNLOCKED"); } } else { sprintf(b, "SAVE %d MORE TO UNLOCK", 6 - filled); text(4, top + 108, b, C_SILV); }
    text(4, top + 118, msg, C_GOLDH);
}

// ---------------------------------------------------------------- VOC: DS mic vocal take (polled ARM7 mic capture, 4-bit IMA-ADPCM, channel 10 playback)
#define VO_RING 2048
static int8_t voc_ring[VO_RING] __attribute__((aligned(32)));
static uint8_t voc_buf[VOC_MAXBYTES + 256] __attribute__((aligned(32)));
static uint8_t voc_ram[2][VOC_MAXBYTES];
static int8_t voc_pcm[VOC_MAXSAMP + 64] __attribute__((aligned(32)));
typedef struct { uint8_t used, rate_mode; int8_t pitch; uint8_t flags; uint32_t nblocks, samples, crc; } VocSlot;
static VocSlot vslot[2];
static int voc_flash, voc_fslots, voc_slot, voc_rec, voc_play, voc_len;
static uint32_t voc_samp, voc_rd, voc_limit;
static VocEnc venc;
static uint8_t voc_hist[64];
static int voc_msgt; static char voc_msg[40] = "HOLD REC TO RECORD";
static void vsay(const char *s) { strncpy(voc_msg, s, 39); voc_msg[39] = 0; voc_msgt = 200; }

static u32 voc_slot_addr(int s) { return s == 0 ? 0x10000u : 0x40000u; }
static void voc_dir_build(uint8_t *h)
{
    memset(h, 0, 256); memcpy(h, "VOC4", 4); h[4] = 1; h[5] = 2;
    for (int i = 0; i < 2; i++)
    {   uint8_t *r = h + 16 + i * 16;
        r[0] = vslot[i].used; r[1] = vslot[i].rate_mode; r[2] = (uint8_t)vslot[i].pitch; r[3] = vslot[i].flags;
        r[4] = vslot[i].nblocks; r[5] = vslot[i].nblocks >> 8; r[6] = vslot[i].nblocks >> 16; r[7] = vslot[i].nblocks >> 24;
        r[8] = vslot[i].samples; r[9] = vslot[i].samples >> 8; r[10] = vslot[i].samples >> 16; r[11] = vslot[i].samples >> 24;
        r[12] = vslot[i].crc; r[13] = vslot[i].crc >> 8; r[14] = vslot[i].crc >> 16; r[15] = vslot[i].crc >> 24;
    }
}
static void voc_dir_parse(const uint8_t *h)
{
    if (memcmp(h, "VOC4", 4) || h[4] != 1) return;
    for (int i = 0; i < 2; i++)
    {   const uint8_t *r = h + 16 + i * 16;
        vslot[i].used = r[0]; vslot[i].rate_mode = r[1]; vslot[i].pitch = (int8_t)r[2]; vslot[i].flags = r[3];
        vslot[i].nblocks = r[4] | r[5] << 8 | r[6] << 16 | (u32)r[7] << 24;
        vslot[i].samples = r[8] | r[9] << 8 | r[10] << 16 | (u32)r[11] << 24;
        vslot[i].crc = r[12] | r[13] << 8 | r[14] << 16 | (u32)r[15] << 24;
        if (vslot[i].nblocks > VOC_MAXBLOCKS || vslot[i].samples > VOC_MAXSAMP || vslot[i].rate_mode >= VOC_RATES) vslot[i].used = 0;
    }
}
static void voc_flash_read(u32 addr, uint8_t *buf, int len) { for (int a = 0; a < len; a += 256) cardReadEeprom(addr + (u32)a, buf + a, 256, 3); }
static void voc_detect(void)
{
    int t = cardEepromGetType();
    if (t == 3)
    {   u32 sz = cardEepromGetSize();
        if (sz >= 0x40000u) { voc_flash = 1; voc_fslots = sz >= 0x80000u ? 2 : 1; }
    }
    if (voc_flash) { static uint8_t h[256]; voc_flash_read(0, h, 256); voc_dir_parse(h); }
}
static int voc_store_save(int s)
{
    if (voc_len <= 0 || s < 0 || s > 1) return 1;
    if (voc_flash && s == 1 && voc_fslots < 2) return 3;
    vslot[s].used = 1; vslot[s].rate_mode = P.vocal_rate_mode; vslot[s].pitch = P.vocal_pitch; vslot[s].flags = P.vocal_flags;
    vslot[s].nblocks = (uint32_t)(voc_len / VOC_BBYTES); vslot[s].samples = voc_samp; vslot[s].crc = ms_crc(voc_buf, voc_len);
    P.vocal_slot = (uint8_t)s;
    if (!voc_flash) { memcpy(voc_ram[s], voc_buf, (size_t)voc_len); return 0; }
    u32 base = voc_slot_addr(s);
    for (u32 sec = 0; sec < 3; sec++) { cardEepromSectorErase(base + sec * 0x10000u); for (int i = 0; i < 3; i++) swiWaitForVBlank(); }
    static uint8_t chunk[256]; int len = voc_len;
    for (int a = 0; a < len; a += 256)
    {   int n = len - a; if (n > 256) n = 256;
        if (n < 256) { memset(chunk, 0, 256); memcpy(chunk, voc_buf + a, (size_t)n); cardWriteEeprom(base + (u32)a, chunk, 256, 3); }
        else cardWriteEeprom(base + (u32)a, voc_buf + a, 256, 3);
    }
    for (int i = 0; i < 3; i++) swiWaitForVBlank();
    for (int a = 0; a < len; a += 256)
    {   int n = len - a; if (n > 256) n = 256; cardReadEeprom(base + (u32)a, chunk, 256, 3); if (memcmp(chunk, voc_buf + a, (size_t)n)) { vslot[s].used = 0; return 4; } }
    uint8_t dir[256]; voc_dir_build(dir);
    cardEepromSectorErase(0); for (int i = 0; i < 3; i++) swiWaitForVBlank();
    cardWriteEeprom(0, dir, 256, 3); for (int i = 0; i < 3; i++) swiWaitForVBlank();
    cardReadEeprom(0, chunk, 256, 3); if (memcmp(chunk, dir, 256)) { vslot[s].used = 0; return 4; }
    return 0;
}
static int voc_store_load(int s)
{
    if (s < 0 || s > 1 || !vslot[s].used) return 1;
    int len = (int)vslot[s].nblocks * VOC_BBYTES; if (len <= 0 || len > VOC_MAXBYTES) return 1;
    if (voc_flash) voc_flash_read(voc_slot_addr(s), voc_buf, len); else memcpy(voc_buf, voc_ram[s], (size_t)len);
    if (ms_crc(voc_buf, len) != vslot[s].crc) { vslot[s].used = 0; return 2; }
    voc_len = len; voc_samp = vslot[s].samples; voc_slot = s;
    P.vocal_slot = (uint8_t)s; P.vocal_rate_mode = vslot[s].rate_mode; P.vocal_pitch = vslot[s].pitch; P.vocal_flags = vslot[s].flags;
    memset(voc_hist, 0x40, sizeof voc_hist);
    return 0;
}
static int voc_hz(int mode, int pitch)
{
    if (mode < 0 || mode >= VOC_RATES) mode = 0;
    int hz = VOC_RATE[mode], s = pitch, oct = 0;
    if (s < -12) s = -12; else if (s > 12) s = 12;
    while (s >= 12) { s -= 12; oct++; }
    while (s < 0) { s += 12; oct--; }
    int r = (hz * SY_SEMI_Q8[s]) >> 8;
    return oct >= 0 ? r << oct : r >> -oct;
}
static void voc_play_toggle(void)
{
    if (voc_play) { snd_stop(10); voc_play = 0; return; }
    if (voc_len <= 0) { vsay("NOTHING RECORDED"); return; }
    int n = voc_decode(voc_buf, voc_len, voc_pcm, VOC_MAXSAMP);
    if (voc_samp && (u32)n > voc_samp) n = (int)voc_samp;
    int mode = P.vocal_rate_mode < VOC_RATES ? P.vocal_rate_mode : 0; int rate = VOC_RATE[mode];
    int a = ((int)P.vocal_trim_start * rate / 10) & ~3, e = (int)P.vocal_trim_end * rate / 10;
    if (e > n || P.vocal_trim_end >= 600) e = n;
    e &= ~3;
    if (a >= e) { vsay("TRIM RANGE EMPTY"); return; }
    int count = e - a;
    int8_t *p = voc_pcm + a;
    if (P.vocal_flags & 1) for (int i = 0; i < count / 2; i++) { int8_t t = p[i]; p[i] = p[count - 1 - i]; p[count - 1 - i] = t; }
    apply_grit(p, count);
    DC_FlushRange(voc_pcm, (u32)e);
    int hz = voc_hz(P.vocal_rate_mode, P.vocal_pitch);
    if (P.screwed_speed == 1) hz = hz * 85 / 100; else if (P.screwed_speed == 2) hz = hz * 75 / 100;
    if (count < 4) { vsay("TAKE TOO SHORT"); return; }
    snd_sample_ch(10, p, (u32)count, 0, hz, 120, 64, 0);
    voc_play = 1;
}
static void voc_take_finish(const char *m)
{
    voc_len = voc_enc_finish(&venc); if (voc_len < 0) voc_len = venc.len;
    voc_samp = venc.nsamples;
    if (voc_samp == 0 || voc_len <= 0) { voc_len = 0; voc_samp = 0; vsay("NO MIC INPUT"); return; }
    if (m) { vsay(m); return; }
    int rate = VOC_RATE[P.vocal_rate_mode < VOC_RATES ? P.vocal_rate_mode : 0];
    char b[32]; sprintf(b, "TAKE %d.%d S", (int)(voc_samp / (u32)rate), (int)(voc_samp % (u32)rate) * 10 / rate); vsay(b);
}
static void voc_pump(void)
{
    if (!voc_rec || !snd_mic_state()) return;
    DC_InvalidateRange(voc_ring, sizeof voc_ring);
    u32 cnt = snd_mic_count();
    while (voc_rd != cnt)
    {   int8_t s = voc_ring[voc_rd & (VO_RING - 1)]; voc_rd++;
        int a = s < 0 ? -s : s;
        int bin = (int)(venc.nsamples * 64u / (voc_limit ? voc_limit : 1)); if (bin > 63) bin = 63;
        if ((u32)a > voc_hist[bin]) voc_hist[bin] = (uint8_t)a;
        if (!venc.overflow) voc_enc_feed(&venc, &s, 1);
        if (venc.overflow) break;
    }
    if (venc.nsamples >= voc_limit || venc.overflow) { snd_mic_stop(); voc_rec = 0; voc_take_finish(venc.overflow ? "TAKE FULL" : "TAKE COMPLETE"); }
}
static void voc_rec_begin(void)
{
    if (voc_play) { snd_stop(10); voc_play = 0; }
    int mode = P.vocal_rate_mode < VOC_RATES ? P.vocal_rate_mode : 0; int rate = VOC_RATE[mode];
    voc_len = 0; voc_samp = 0; voc_rd = 0; memset(voc_hist, 0, sizeof voc_hist);
    voc_limit = (u32)rate * VOC_MAXSEC; if (voc_limit > VOC_MAXSAMP) voc_limit = VOC_MAXSAMP;
    voc_enc_init(&venc, voc_buf, VOC_MAXBYTES);
    snd_mic_start(voc_ring, VO_RING, rate);
    voc_rec = 1; vsay("RECORDING - TAP REC TO STOP");
}
static void voc_rec_end(void)
{
    if (!voc_rec) return;
    voc_pump(); if (!voc_rec) return;
    snd_mic_stop(); voc_rec = 0; voc_take_finish(NULL);
}
static void voc_bottom(int top)
{
    char b[40]; static const char *RN[4] = { "6K", "4K", "8K", "3K" };
    int mode = P.vocal_rate_mode < VOC_RATES ? P.vocal_rate_mode : 0, rate = VOC_RATE[mode];
    if (button(3, top, 42, 13, "TAKE 1", voc_slot == 0, 0)) voc_slot = 0;
    if (button(47, top, 42, 13, "TAKE 2", voc_slot == 1, 0)) voc_slot = 1;
    if (button(120, top, 40, 13, "RATE", 0, 0)) P.vocal_rate_mode = (uint8_t)((P.vocal_rate_mode + 1) % VOC_RATES);
    sprintf(b, "%s %s", voc_flash ? (voc_fslots >= 2 ? "CART 2" : "CART 1") : "RAM 2", RN[mode]); text(164, top + 3, b, voc_flash ? C_GOLD : C_SILV);
    rect(3, top + 16, 250, 30, C_CHAR); frame(3, top + 16, 250, 30, C_PURP);
    for (int i = 0; i < 64; i++)
    {   if (voc_len <= 0 && !voc_rec) continue;
        int h = voc_hist[i] * 26 / 128; if (h < 1 && voc_hist[i]) h = 1;
        if (h > 0) rect(5 + i * 3, top + 44 - h, 2, h, (voc_rec && i == (int)(venc.nsamples * 64u / (voc_limit ? voc_limit : 1))) ? C_WHITE : C_GOLD);
    }
    if (voc_rec) { int p = (int)(venc.nsamples * 246 / (voc_limit ? voc_limit : 1)); rect(5, top + 43, p, 2, C_RED); }
    else if (voc_len <= 0) textc(128, top + 27, "NO TAKE - TAP REC", C_CHAR2);
    else { sprintf(b, "%d.%d S  %dK", (int)(voc_samp / (u32)rate), (int)(voc_samp % (u32)rate) * 10 / rate, voc_len / 1024); textc(128, top + 20, b, C_SILV); }
    int y = top + 50;
    if (button(3, y, 46, 16, voc_rec ? "STOP" : "REC", voc_rec, 0)) { if (voc_rec) voc_rec_end(); else voc_rec_begin(); }
    if (button(51, y, 46, 16, voc_play ? "STOP" : "PLAY", voc_play, 0)) voc_play_toggle();
    if (button(99, y, 36, 16, "REV", P.vocal_flags & 1, 0)) P.vocal_flags ^= 1;
    if (button(137, y, 28, 16, "PIT-", 0, 1)) { if (P.vocal_pitch > -12) P.vocal_pitch--; }
    if (button(167, y, 28, 16, "PIT+", 0, 1)) { if (P.vocal_pitch < 12) P.vocal_pitch++; }
    sprintf(b, "P%+d", P.vocal_pitch); text(198, y + 4, b, C_GOLDH);
    int y2 = top + 70;
    if (button(3, y2, 46, 16, "LOAD", 0, 0)) { int r = voc_store_load(voc_slot); vsay(r == 0 ? "TAKE LOADED" : r == 2 ? "BAD TAKE - CRC" : "SLOT EMPTY"); }
    if (button(51, y2, 46, 16, "SAVE", 0, 0)) { int r = voc_store_save(voc_slot); vsay(r == 0 ? (voc_flash ? "SAVED TO CART" : "SAVED TO RAM") : r == 3 ? "TAKE 2 NEEDS 512K" : r == 4 ? "CART VERIFY FAIL" : "RECORD FIRST"); }
    if (button(99, y2, 34, 16, "IN+", 0, 1)) { if (P.vocal_trim_start + 10 < P.vocal_trim_end) P.vocal_trim_start += 10; }
    if (button(135, y2, 36, 16, "OUT-", 0, 1)) { if (P.vocal_trim_end > P.vocal_trim_start + 10) P.vocal_trim_end -= 10; }
    sprintf(b, "%d.%d-%d.%d", P.vocal_trim_start / 10, P.vocal_trim_start % 10, P.vocal_trim_end / 10, P.vocal_trim_end % 10); text(174, y2 + 4, b, C_SILV);
    sprintf(b, "%s %d.%d-%d.%dS  %s", RN[mode], P.vocal_trim_start / 10, P.vocal_trim_start % 10, P.vocal_trim_end / 10, P.vocal_trim_end % 10, (P.vocal_flags & 1) ? "REV" : "FWD"); text(3, top + 91, b, C_GOLD);
    text(3, top + 106, voc_msg, C_GOLDH);
}

// ---------------------------------------------------------------- KEYS: Crypt Keys (12 voices), Bass voices (8) and the Bone Sampler (12 pads). All sounds are synthesised at boot.
// Keys and bass loop a 128-sample cycle on ARM7 channel 8 (one stylus = one note); the sampler plays one-shots on channel 14. No envelopes: a key sounds while the stylus is held.
#define KW 128
#define BN 6000
static int8_t kw[20][KW] __attribute__((aligned(32)));
static int8_t bw[12 * BN] __attribute__((aligned(32)));
static const char *const KEY_NAME[12] = { "MINOR PIANO", "HAUNTED ORGAN", "CHOIR PAD", "COLD STRINGS", "DETUNED BELLS", "BLACK CANDLE", "CHAPEL CHOIR", "RADIO GHOST", "CHURCH ORGAN", "VINYL KEYS", "FOG PAD", "FUNK CLAV" };
static const char *const BASSV_NAME[8] = { "SUB 808", "BLACK BASS", "REVEREND DRONE", "CASSETTE WOBBLE", "HOLLOW SQUARE", "DISTORTED LOW", "SERPENT FUNK", "GRAVEYARD GROWL" };
static const char *const BONE_NAME[12] = { "CRACKLE", "RADIO", "CHOIR HIT", "BELL TOLL", "TAPE STOP", "DOOR CREAK", "WHISPER", "ORGAN STAB", "HORROR DRONE", "CANDLE HISS", "GHOST VOX", "CHAIN" };
static const uint8_t KH[20][8] = {
    { 100, 50, 30, 20, 10, 6, 3, 2 }, { 100, 80, 60, 0, 40, 0, 0, 20 }, { 100, 30, 60, 20, 25, 10, 10, 5 }, { 100, 70, 55, 45, 35, 25, 18, 10 }, { 100, 0, 0, 60, 0, 0, 45, 35 }, { 100, 40, 10, 0, 0, 0, 0, 0 },
    { 80, 100, 50, 30, 15, 0, 10, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0 }, { 100, 100, 0, 50, 0, 30, 0, 0 }, { 100, 15, 40, 5, 12, 0, 3, 0 }, { 100, 60, 0, 25, 0, 10, 0, 0 }, { 60, 100, 70, 90, 50, 40, 30, 20 },
    { 100, 0, 0, 0, 0, 0, 0, 0 }, { 100, 50, 33, 25, 20, 16, 14, 12 }, { 100, 60, 0, 0, 0, 0, 0, 0 }, { 100, 0, 50, 0, 30, 0, 20, 0 }, { 100, 0, 33, 0, 20, 0, 14, 0 }, { 100, 50, 33, 25, 20, 16, 14, 12 }, { 100, 70, 90, 40, 50, 20, 25, 10 }, { 100, 80, 70, 60, 50, 40, 40, 30 } };
static void keys_init(void)
{   SyRng r = { 0x51C0FFEEu };
    for (int v = 0; v < 20; v++)
    {   int sw = 0, mx = 1, tmp[KW]; for (int h = 0; h < 8; h++) sw += KH[v][h]; int lp = 0;
        for (int i = 0; i < KW; i++)
        {   int a = 0;
            if (sw) { for (int h = 0; h < 8; h++) if (KH[v][h]) a += KH[v][h] * (sy_osc((uint32_t)(i * (h + 1)) << 25) >> 4); a = a / sw; }
            else { int n = sy_noise(&r) >> 1; lp += (n - lp) >> 2; a = lp >> 1; }
            if (v == 17 || v == 19) a = a * 3;
            tmp[i] = a; if (a > mx) mx = a; if (-a > mx) mx = -a; }
        for (int i = 0; i < KW; i++) { int o = tmp[i] * 110 / mx; kw[v][i] = (int8_t)(o > 127 ? 127 : o < -128 ? -128 : o); }
    }
    for (int id = 0; id < 12; id++)
    {   SyRng q = { 0xB0E5u + id * 7919u }; uint32_t p1 = 0, p2 = 0; int lp = 0, px = 0, e = 32767; int8_t *o = bw + id * BN;
        for (int i = 0; i < BN; i++)
        {   int v = 0, nz = sy_noise(&q), fade = (BN - i) * 32767 / BN, rise = i * 32767 / BN, sw = i < BN / 2 ? rise * 2 : fade * 2; if (sw > 32767) sw = 32767;
            switch (id)
            {   case 0: v = (i % 53 == 0 || (nz & 255) < 3) ? ((nz >> 6) * 3) : (nz >> 9); v = (int)((int64_t)v * fade >> 15) * 2; break;
                case 1: lp += (nz - lp) >> 2; p1 += sy_inc(1000 << 8); v = (lp >> 1) + (sy_osc(p1) >> 4); v = (int)((int64_t)v * sw >> 15); break;
                case 2: p1 += sy_inc(220 << 8); p2 += sy_inc(223 << 8); v = (sy_osc(p1) + sy_osc(p2) + sy_osc(p1 * 2) / 2 + sy_osc(p2 * 3) / 3) / 2; v = (int)((int64_t)v * e >> 15); e = e * 32752 >> 15; break;
                case 3: p1 += sy_inc(262 << 8); p2 += sy_inc(655 << 8); v = (int)(((int64_t)sy_osc(p1) * 2 + sy_osc(p2)) * e >> 15) / 2; e = e * 32762 >> 15; break;
                case 4: p1 += sy_inc((int)((int64_t)fade * 300 >> 15) << 8) + 1; v = ((p1 >> 24) < 128 ? 12000 : -12000); v = (int)((int64_t)v * fade >> 15); break;
                case 5: p1 += sy_inc((90 + (sy_osc(i << 20) >> 11) + (i >> 7)) << 8); v = ((p1 >> 24) - 128) * 90; v += nz >> 5; v = (int)((int64_t)v * sw >> 15); break;
                case 6: { int hp = nz - px; px = nz; lp += (hp - lp) >> 1; v = (int)((int64_t)lp * sw >> 15); break; }
                case 7: p1 += sy_inc(196 << 8); p2 += sy_inc(294 << 8); v = ((p1 >> 31) ? 9000 : -9000) + ((p2 >> 31) ? 6000 : -6000); v = (int)((int64_t)v * e >> 15); e = e * 32700 >> 15; break;
                case 8: p1 += sy_inc(55 << 8); p2 += sy_inc(58 << 8); v = ((p1 >> 24) - 128) * 80 + ((p2 >> 24) - 128) * 80; v = (int)((int64_t)v * sw >> 15); break;
                case 9: { int hp = nz - px; px = nz; v = (int)((int64_t)hp * fade >> 15) >> 1; break; }
                case 10: p1 += sy_inc((330 + (sy_osc(i << 21) >> 10)) << 8); p2 += sy_inc(990 << 8); v = (sy_osc(p1) + sy_osc(p2) / 3 + (nz >> 4)) ; v = (int)((int64_t)v * sw >> 15); break;
                default: { int g = ((i >> 9) & 3) ? 0 : 1; if (g && (i & 511) == 0) e = 32767; p1 += sy_inc(2200 << 8); v = (int)(((int64_t)(nz >> 1) + sy_osc(p1)) * (g ? e : 0) >> 15); e = e * 32600 >> 15; break; }
            }
            o[i] = (int8_t)sy_sat(v >> 8);
        }
    }
    DC_FlushRange(kw, sizeof kw); DC_FlushRange(bw, sizeof bw);
}
static void keys_refresh(void)
{   keys_init();
    if (P.grit_mode) { apply_grit((int8_t *)kw, sizeof kw); apply_grit(bw, sizeof bw); DC_FlushRange(kw, sizeof kw); DC_FlushRange(bw, sizeof bw); }
}
static int key_hz(int m) { int s = m - 60, oct = 0; while (s >= 12) { s -= 12; oct++; } while (s < 0) { s += 12; oct--; } int hz = (33489 * SY_SEMI_Q8[s]) >> 8; return oct >= 0 ? hz << oct : hz >> -oct; }
static int kmode, kvoice[2], koct[2] = { 4, 2 }, keyhold = -1, bpitch;
static const uint8_t WKEY[8] = { 0, 2, 4, 5, 7, 9, 11, 12 }, BKEY_AT[5] = { 1, 2, 4, 5, 6 }, BKEY_SEMI[5] = { 1, 3, 6, 8, 10 };
static void key_on(int semis)
{   int m = 12 * (koct[kmode] + 1) + semis, v = kmode ? 12 + kvoice[1] : kvoice[0]; kenv_on = 1; kenv_t = 0; kenv_rel = 0; kenv_v = 0; kenv_perc = kmode ? 1 : (kvoice[0] == 0 || kvoice[0] == 4 || kvoice[0] == 9 || kvoice[0] == 11); snd_sample_ch(8, kw[v], KW, 0, key_hz(m) * gear_speed_pct(P.screwed_speed) / 100, 15, 64, 1);
    if (rec && playing)
    {   int pp = P.songmode ? P.chain[chainpos] : editpat, s = cur_rec_step(); if (pp >= MS_PATS) pp = 0;
        if (kmode == 0) { int n = m - 12 * (P.meloct + 1); if (n >= 0 && n < MS_MEL) { P.mel[pp][s] = (uint8_t)n; P.melv = (uint8_t)kvoice[0]; } }   // KEYS -> melody
        else if (kmode == 1) { int n = m - P.bassnote; if (n >= 0 && n <= 12) { P.pat[pp][7][s] = 100; P.note[pp][s] = n; } } }                    // BASS -> row 7
}
static void keys_env(void)                                  // one call per frame: attack, decay (struck sounds) and release of the held key
{
    if (kenv_on) { kenv_t++; int v = kenv_t < 5 ? kenv_t * 20 : 100; if (kenv_perc && kenv_t >= 5) { v = 100 - (kenv_t - 5) * 100 / 70; if (v < 0) v = 0; } kenv_v = v; snd_vol(8, v); }
    else if (kenv_rel > 0) { kenv_rel--; snd_vol(8, kenv_v * kenv_rel / 8); if (!kenv_rel) snd_stop(8); }
}
static void bass_fire(int semis, int vel) { int m = semis + SY_ROOT_MIDI; if (vel > 127) vel = 127; snd_sample_ch(7, kw[12 + P.bassv], KW, 0, key_hz(m) * gear_speed_pct(P.screwed_speed) / 100, vel, 64, 1); bass_len = bass_decay == 0 ? 8 : bass_decay == 1 ? 14 : 21; }
// the melody layer: one voice on channel 9, so it never steals the bass or the live keys; mel_cb = 808 cowbell scale lock
static void mel_fire(int m)
{
    int spd = gear_speed_pct(P.screwed_speed);
    if (mel_cb) { int hz = sy_rate(m - 60) * spd / 100; if (hz < 200) hz = 200; snd_sample_ch(9, wav + wavoff[S_COWBELL], SY_LEN[S_COWBELL] & ~3, 0, hz, 105, 74, 0); mel_len = 40; return; }
    int v = P.melv > 11 ? 0 : P.melv; snd_sample_ch(9, kw[v], KW, 0, key_hz(m) * spd / 100, 105, 74, 0); mel_len = 22;
}
static void keys_stop(void) { if (keyhold >= 0) { kenv_on = 0; kenv_rel = 8; keyhold = -1; } }
static void keys_bottom(int top)
{   static const char *mn[3] = { "KEYS", "BASS", "BONE" }; char b[40];
    for (int i = 0; i < 3; i++) if (button(3 + i * 84, top, 82, 13, mn[i], (i == 2 ? kmode == 2 : kmode == i), 0)) { keys_stop(); kmode = i; }
    if (kmode == 2)
    {   text(4, top + 17, "BONE SAMPLER - TAP A PAD", C_GOLD);
        for (int i = 0; i < 12; i++)
        {   int x = 3 + (i & 3) * 63, y = top + 30 + (i >> 2) * 30; int on = pheld && hit(x, y, 60, 27, tx_, ty_); rect(x, y, 60, 27, on ? C_GOLD : C_PURPH); frame(x, y, 60, 27, C_GOLD);
            char nm[8]; strncpy(nm, BONE_NAME[i], 7); nm[7] = 0; text(x + 3, y + 10, nm, on ? C_BLK : C_GOLDH);
            if (pdown && hit(x, y, 60, 27, tx_, ty_)) snd_sample_ch(14, bw + i * BN, BN, 0, sy_rate(bpitch) * gear_speed_pct(P.screwed_speed) / 100, 110, 64, 0); }
        return; }
    int v = kmode; int *vs = &kvoice[v], n = v ? 8 : 12;
    if (button(3, top + 17, 22, 13, "<", 0, 1)) { keys_stop(); *vs = (*vs + n - 1) % n; } if (button(231, top + 17, 22, 13, ">", 0, 1)) { keys_stop(); *vs = (*vs + 1) % n; }
    textc(128, top + 20, v ? BASSV_NAME[*vs] : KEY_NAME[*vs], C_GOLDH);
    { int lk = kmode ? bass_lock(*vs) : key_lock(*vs);
      if (!ok_bit(lk)) { keys_stop(); text(8, top + 44, "LOCKED - WIN THE SIGIL:", C_RED); text(8, top + 58, lk == SG_GRAVE ? "GRAVE MARK" : lk == SG_EYE ? "HOLLOW EYE" : lk == SG_CANDLE ? "BLACK CANDLE" : lk == SG_SERP ? "SERPENT GROOVE" : "DEAD FREQUENCY", C_GOLDH); return; } }
    int ky = top + 34, kh = 58; int cur = -1;
    for (int i = 0; i < 8; i++) { int x = 4 + i * 31, on = (keyhold == WKEY[i]); rect(x, ky, 30, kh, on ? C_GOLD : C_SILV); frame(x, ky, 30, kh, C_CHAR); }
    for (int j = 0; j < 5; j++) { int x = 4 + BKEY_AT[j] * 31 - 9, on = (keyhold == BKEY_SEMI[j]); rect(x, ky, 18, 34, on ? C_GOLDH : C_BLK); frame(x, ky, 18, 34, C_CHAR2); }
    if (pheld && ty_ >= ky && ty_ < ky + kh && tx_ >= 4 && tx_ < 252)
    {   for (int j = 0; j < 5 && cur < 0; j++) { int x = 4 + BKEY_AT[j] * 31 - 9; if (ty_ < ky + 34 && tx_ >= x && tx_ < x + 18) cur = BKEY_SEMI[j]; }
        if (cur < 0) { int i = (tx_ - 4) / 31; if (i > 7) i = 7; cur = WKEY[i]; } }
    if (cur != keyhold) { if (cur < 0) keys_stop(); else { if (keyhold >= 0) snd_stop(8); keyhold = cur; key_on(cur); } }
    int oy = ky + kh + 4; int lo = v ? 1 : 2, hi = v ? 4 : 6;
    if (button(3, oy, 42, 12, "OCT-", 0, 1) && koct[v] > lo) { keys_stop(); koct[v]--; } if (button(47, oy, 42, 12, "OCT+", 0, 1) && koct[v] < hi) { keys_stop(); koct[v]++; }
    note_name(12 * (koct[v] + 1), b); char c[24]; sprintf(c, "C=%s", b); text(96, oy + 2, c, C_GOLD);
    text(150, oy + 2, v ? (rec && playing ? "RECORDING" : "REC+PLAY SAVES") : "HOLD A KEY", rec && playing && v ? C_RED : C_SILV);
    if (v) { int on = P.bassv == *vs; if (button(3, oy + 15, 158, 12, on ? "PATTERN BASS: THIS" : "PATTERN BASS: 808", on, 0)) { if (on) P.bassv = 0xFF; else P.bassv = (uint8_t)*vs; } }
}

// ---------------------------------------------------------------- MELODY: a second melodic layer with its own preset, octave and channel
static int melpage;
static void mel_bottom(int top)
{
    char b[40];
    if (button(2, top, 20, 13, "<", 0, 0)) P.melv = (uint8_t)((P.melv + 11) % 12);
    if (button(24, top, 20, 13, ">", 0, 0)) P.melv = (uint8_t)((P.melv + 1) % 12);
    if (button(46, top, 68, 13, mel_cb == 0 ? "CBEL OFF" : mel_cb == 1 ? "CBEL MIN" : "CBEL PHR", mel_cb != 0, 0)) { mel_cb = (mel_cb + 1) % 3; say(mel_cb == 0 ? "COWBELL OFF" : mel_cb == 1 ? "808 COWBELL MINOR" : "808 COWBELL PHRYGIAN"); }
    if (button(116, top, 34, 13, "OCT-", 0, 1)) { if (P.meloct > 2) P.meloct--; }
    if (button(152, top, 34, 13, "OCT+", 0, 1)) { if (P.meloct < 5) P.meloct++; }
    if (button(188, top, 36, 13, melpage ? "HIGH" : "LOW", melpage, 0)) melpage ^= 1;
    if (button(226, top, 26, 13, "CLR", 0, 0)) { memset(P.mel[editpat], MS_MEL_REST, MS_STEPS); say("MELODY CLEARED"); }
    text(4, top + 15, mel_cb ? (mel_cb == 1 ? "808 COWBELL MINOR" : "808 COWBELL PHRYG") : KEY_NAME[P.melv], C_GOLDH);
    sprintf(b, "O%d %c", P.meloct, 'A' + editpat); text(200, top + 15, b, C_SILV);
    int cur = playing && vpat == editpat ? vstep : -1;
    for (int k = 12; k >= 0; k--)
    {   int note = melpage * 12 + k, y = top + 26 + (12 - k) * 7;
        if (note >= MS_MEL) continue;
        char nb[8]; note_name(12 * (P.meloct + 1) + note, nb);
        int blk = note % 12 == 1 || note % 12 == 3 || note % 12 == 6 || note % 12 == 8 || note % 12 == 10;
        int ok = !mel_cb || gear_scale_ok(note, mel_cb);
        if (ok && blk) blk = 0;
        text(1, y, nb, ok ? (blk ? C_CHAR2 : C_SILV) : C_CHAR2);
        for (int s2 = 0; s2 < 16; s2++) { int x = 30 + s2 * 14, on = P.mel[editpat][s2] == note; rect(x, y, 13, 6, on ? C_GOLDH : !ok ? C_BLK : ((s2 >> 2) & 1 ? C_CHAR : C_CHAR2)); if (s2 == cur) rect(x, y, 13, 1, C_WHITE); }
    }
    if (pdown && ty_ >= top + 26 && ty_ < top + 26 + 13 * 7 && tx_ >= 30 && tx_ < 254)
    {   int note = melpage * 12 + 12 - (ty_ - (top + 26)) / 7, s2 = (tx_ - 30) / 14;
        if (mel_cb) note = gear_scale_snap(note, mel_cb);
        if (note >= 0 && note < MS_MEL) { P.mel[editpat][s2] = P.mel[editpat][s2] == note ? MS_MEL_REST : (uint8_t)note; if (P.mel[editpat][s2] != MS_MEL_REST) mel_fire(12 * (P.meloct + 1) + note); }
    }
}

// ---------------------------------------------------------------- MIXER: nine levels (eight rows + master), drag a bar
static void mix_bottom(int top)
{
    char b[24];
    text(3, top, "MIX", C_GOLD);
    if (button(28, top, 64, 12, P.grit_mode == 0 ? "GRIT OFF" : P.grit_mode == 1 ? "GRIT 12B" : "GRIT 8B", P.grit_mode != 0, 0))
    {   P.grit_mode = (uint8_t)((P.grit_mode + 1) % 3); gear_refresh(); say(P.grit_mode == 0 ? "GRIT OFF" : P.grit_mode == 1 ? "GRIT 12-BIT" : "GRIT 8-BIT"); }
    if (button(96, top, 16, 12, "-", 0, 0) && bass_decay > 0) { bass_decay--; bass_build(); }
    text(114, top + 2, bass_decay == 0 ? "SHRT" : bass_decay == 1 ? "MID" : "LONG", C_GOLDH);
    if (button(148, top, 16, 12, "+", 0, 0) && bass_decay < 2) { bass_decay++; bass_build(); }
    text(169, top + 2, "808 DEC", C_SILV);
    for (int i = 0; i < 8; i++)
    {   int y = top + 14 + i * 13, v = P.vol[i]; int d = gear_send_dirt(P.row_fx_send[i]), e = gear_send_echo(P.row_fx_send[i]);
        text(2, y + 2, SY_SHORT[P.snd[i]], C_SILV);
        rect(32, y, 70, 11, C_CHAR); frame(32, y, 70, 11, C_PURP); rect(33, y + 1, 68 * v / 127, 9, i == 7 ? C_RED : C_GOLD);
        if (pheld && hit(32, y, 70, 11, tx_, ty_)) { int nv = (tx_ - 32) * 127 / 68; if (nv < 0) nv = 0; if (nv > 127) nv = 127; P.vol[i] = (uint8_t)nv; }
        rect(106, y, 44, 11, C_CHAR); frame(106, y, 44, 11, C_PURP); if (d) rect(107, y + 1, 42 * d / 15, 9, C_RED);
        if (pheld && hit(106, y, 44, 11, tx_, ty_)) { int nd = (tx_ - 106) * 16 / 44; if (nd > 15) nd = 15; P.row_fx_send[i] = (uint8_t)((nd << 4) | e); }
        rect(154, y, 44, 11, C_CHAR); frame(154, y, 44, 11, C_PURP); if (e) rect(155, y + 1, 42 * e / 15, 9, C_GOLD);
        if (pheld && hit(154, y, 44, 11, tx_, ty_)) { int ne = (tx_ - 154) * 16 / 44; if (ne > 15) ne = 15; P.row_fx_send[i] = (uint8_t)((d << 4) | ne); }
        sprintf(b, "D%d E%d", d, e); text(202, y + 2, b, C_SILV);
    }
    text(3, 137, "DRAG LEVEL / DIRT / ECHO", C_CHAR2);
}

// ---------------------------------------------------------------- track naming for the six mixtape slots (rename applies to the saved track too)
static int nameedit, nmlen; static char nmtmp[16];
static void name_begin(void) { strncpy(nmtmp, P.name, 15); nmtmp[15] = 0; nmlen = (int)strlen(nmtmp); nameedit = 1; }
static void name_end(int ok)
{
    nameedit = 0; if (!ok) return;
    strncpy(P.name, nmtmp, 15); P.name[15] = 0;
    if (ramlen[slot] || slotfile[slot]) save_slot(slot);       // renaming a saved track renames the file, not just the screen
    say("TRACK RENAMED");
}
static void name_bottom(void)
{
    char l[2] = { 0, 0 };
    fb = botb; hgrad(0, 192, C_BLK, C_PURP);
    textc(128, 6, "TRACK NAME", C_GOLDH);
    textc(128, 20, nmlen ? nmtmp : "(EMPTY)", C_WHITE);
    for (int i = 0; i < 26; i++)
    {   int x = 3 + (i % 7) * 36, y = 34 + (i / 7) * 26;
        l[0] = (char)('A' + i); l[1] = 0;
        if (button(x, y, 34, 24, l, 0, 0) && nmlen < 15) { nmtmp[nmlen++] = l[0]; nmtmp[nmlen] = 0; } }
    if (button(3, 140, 78, 22, "SPACE", 0, 0) && nmlen < 15) { nmtmp[nmlen++] = ' '; nmtmp[nmlen] = 0; }
    if (button(85, 140, 56, 22, "DEL", 0, 0) && nmlen > 0) nmtmp[--nmlen] = 0;
    if (button(145, 140, 50, 22, "CANCEL", 0, 0)) name_end(0);
    if (button(199, 140, 54, 22, "OK", 1, 0)) name_end(1);
}

static void studio_bottom(void)
{
    if (nameedit) { name_bottom(); return; }
    fb = botb; rect(0, 0, 256, 192, C_BLK);
    static const char *tabn[] = { "SEQ", "PAD", "808", "MEL", "SNG", "MIX", "FIL", "TPE", "KEY", "VOC" };
    for (int i = 0; i < 10; i++) if (button(i * 25, 0, 25, 15, tabn[i], tab == i, 0))
    {   if (tab == T_KEYS && i != T_KEYS) keys_stop();
        if (tab == T_VOC && i != T_VOC) { if (voc_rec) voc_rec_end(); if (voc_play) { snd_stop(10); voc_play = 0; } }
        tab = i;
    }
    int top = 18; char b[40];
    if (tab == T_SEQ)
    {   int ns = gear_steps(P.grid_mode), cw = P.grid_mode ? 18 : 14;
        int cur = playing && vpat == editpat ? vstep : -1;
        for (int r = 0; r < 8; r++)
        {   int y = top + r * 12; rect(0, y, 29, 11, r == selrow ? C_PURPH : C_CHAR); text(1, y + 1, SY_SHORT[P.snd[r]], r == selrow ? C_GOLDH : C_SILV);
            for (int s = 0; s < ns; s++) { int x = 30 + s * cw, v = P.pat[editpat][r][s]; u16 c = v ? (v > 110 ? C_GOLDH : v > 75 ? C_GOLD : C_PURPH) : ((s >> 2) & 1 ? C_CHAR2 : C_CHAR); rect(x, y, cw - 1, 11, c); if (s == cur) frame(x, y, cw - 1, 11, C_WHITE); if (v) rect(x + 1, y + 10 - v * 9 / 127, cw - 3, 1, C_BLK); }
        }
        if (pdown && tx_ < 29 && ty_ >= top && ty_ < top + 96) { selrow = (ty_ - top) / 12; qput(0, selrow, 110, 0); }
        int r = (ty_ - top) / 12, s = (tx_ - 30) / cw; int inside = ty_ >= top && ty_ < top + 96 && tx_ >= 30 && tx_ < 30 + ns * cw;
        if (pdown && inside) { dcell_r = r; dcell_s = s; dmoved = 0; dcycled = 0; if (!P.pat[editpat][r][s]) { dpaint = 1; cell_set(r, s, 100); qput(0, r, 100, r == 7 ? P.note[editpat][s] : 0); } else dpaint = 0; selrow = r; }
        else if (pheld && dcell_r >= 0 && inside && (r != dcell_r || s != dcell_s)) { dmoved = 1; dcell_r = r; dcell_s = s; if (dpaint) cell_set(r, s, P.pat[editpat][r][s] ? P.pat[editpat][r][s] : 100); else cell_set(r, s, 0); }
        else if (pheld && dcell_r >= 0 && !dmoved && !dpaint && !dcycled && holdf == 20) { static const uint8_t lv[4] = { 127, 100, 64, 32 }; int v = P.pat[editpat][dcell_r][dcell_s], n = 0; for (int i = 0; i < 4; i++) if (lv[i] <= v) { n = i; break; } cell_set(dcell_r, dcell_s, lv[(n + 1) & 3]); dcycled = 1; qput(0, dcell_r, lv[(n + 1) & 3], 0); }
        if (prel && dcell_r >= 0) { if (!dmoved && !dpaint && !dcycled && holdf < 20) cell_set(dcell_r, dcell_s, 0); dcell_r = -1; }
        if (button(2, 117, 34, 11, "GRV<", 0, 0)) { grv = (grv + GRV_N - 1) % GRV_N; for (int q = 0; q < 8; q++) for (int s2 = 0; s2 < 16; s2++) P.pat[editpat][q][s2] = GRV[grv][q][s2]; say("M01 GROOVE"); }
        if (button(38, 117, 34, 11, "GRV>", 0, 0)) { grv = (grv + 1) % GRV_N; for (int q = 0; q < 8; q++) for (int s2 = 0; s2 < 16; s2++) P.pat[editpat][q][s2] = GRV[grv][q][s2]; say("M01 GROOVE"); }
        sprintf(b, "#%02d", grv + 1); text(76, 119, b, C_GOLD);
        if (button(102, 117, 40, 11, P.grid_mode ? "12TRP" : "16TH", P.grid_mode, 0)) { P.grid_mode ^= 1; if (playing) { step = 0; tick = 0; } say(P.grid_mode ? "12-STEP TRIPLET" : "16-STEP GRID"); }
        if (button(144, 117, 36, 11, "ROLL", roll_on, 0)) { roll_on ^= 1; if (!roll_on) roll_left = 0; say(roll_on ? "ROLL ARMED" : "ROLL OFF"); }
        if (button(182, 117, 16, 11, "S-", 0, 1)) { if (P.swing) P.swing--; }
        sprintf(b, "SWG%d", P.swing); text(200, 119, b, C_SILV);
        if (button(233, 117, 20, 11, "S+", 0, 1)) { if (P.swing < 10) P.swing++; }
    }
    else if (tab == T_PADS)
    {   for (int i = 0; i < 8; i++)
        {   int x = 3 + (i & 3) * 63, y = top + (i >> 2) * 47, on = flash[i] > 0 || i == selrow; rect(x, y, 60, 44, flash[i] ? C_GOLD : on ? C_PURPH : C_CHAR); frame(x, y, 60, 44, C_GOLD);
            textc(x + 30, y + 16, SY_SHORT[P.snd[i]], flash[i] ? C_BLK : C_GOLDH); sprintf(b, "%d", i + 1); text(x + 3, y + 3, b, C_SILV);
            if (pdown && hit(x, y, 60, 44, tx_, ty_)) { selrow = i; qput(0, i, 118, i == 7 ? 12 : 0); }
        }
        if (button(3, 112, 36, 11, "KIT<", 0, 0)) { kit_apply((P.kit + MS_KITS - 1) % MS_KITS); say(KIT_NAME[P.kit]); }
        if (button(150, 112, 36, 11, "KIT>", 0, 0)) { kit_apply((P.kit + 1) % MS_KITS); say(KIT_NAME[P.kit]); }
        sprintf(b, "KIT %s", KIT_NAME[P.kit]); text(44, 114, b, C_GOLD);
        sprintf(b, "ROW%d %s  PIT%+d VOL%d", selrow + 1, SY_NAME[P.snd[selrow]], P.pitch[selrow], P.vol[selrow]); text(3, 125, b, C_SILV);
        if (button(3, 133, 40, 11, "SND<", 0, 0)) { P.snd[selrow] = (P.snd[selrow] + SY_N - 1) % SY_N; qput(0, selrow, 110, 0); }
        if (button(45, 133, 40, 11, "SND>", 0, 0)) { P.snd[selrow] = (P.snd[selrow] + 1) % SY_N; qput(0, selrow, 110, 0); }
        if (button(87, 133, 40, 11, "PIT-", 0, 1)) { if (P.pitch[selrow] > -12) P.pitch[selrow]--; qput(0, selrow, 110, 0); }
        if (button(129, 133, 40, 11, "PIT+", 0, 1)) { if (P.pitch[selrow] < 12) P.pitch[selrow]++; qput(0, selrow, 110, 0); }
        if (button(171, 133, 40, 11, "VOL-", 0, 1)) { if (P.vol[selrow] > 8) P.vol[selrow] -= 4; }
        if (button(213, 133, 40, 11, "VOL+", 0, 1)) { if (P.vol[selrow] < 123) P.vol[selrow] += 4; }
    }
    else if (tab == T_808)
    {   int cur = playing && vpat == editpat ? vstep : -1;
        for (int k = 12; k >= 0; k--)
        {   int y = top + (12 - k) * 9; char nb[8]; note_name(P.bassnote + k, nb); int blk = ((P.bassnote + k) % 12 == 1 || (P.bassnote + k) % 12 == 3 || (P.bassnote + k) % 12 == 6 || (P.bassnote + k) % 12 == 8 || (P.bassnote + k) % 12 == 10);
            rect(0, y, 29, 8, blk ? C_CHAR2 : C_SILV); text(1, y, nb, C_BLK);
            for (int s = 0; s < 16; s++) { int x = 30 + s * 14; int on = P.pat[editpat][7][s] && P.note[editpat][s] == k; rect(x, y, 13, 8, on ? C_GOLDH : blk ? C_CHAR : C_CHAR2); if (s == cur) rect(x, y, 13, 1, C_WHITE); }
        }
        if (pdown && ty_ >= top && ty_ < top + 117 && tx_ >= 30 && tx_ < 254) { int k = 12 - (ty_ - top) / 9, s = (tx_ - 30) / 14; if (P.pat[editpat][7][s] && P.note[editpat][s] == k) P.pat[editpat][7][s] = 0; else { P.pat[editpat][7][s] = 100; P.note[editpat][s] = k; qput(0, 7, 105, k); } }
        if (button(2, 137, 42, 11, "OCT-", 0, 0)) { if (P.bassnote > 21) P.bassnote -= 12; } if (button(46, 137, 42, 11, "OCT+", 0, 0)) { if (P.bassnote < 57) P.bassnote += 12; }
        note_name(P.bassnote, b); char c[24]; sprintf(c, "ROOT %s", b); text(96, 139, c, C_GOLD);
        if (button(176, 137, 38, 11, "KEY-", 0, 1)) { if (P.bassnote > 21) P.bassnote--; } if (button(216, 137, 38, 11, "KEY+", 0, 1)) { if (P.bassnote < 57) P.bassnote++; }
    }
    else if (tab == T_MEL) mel_bottom(top);
    else if (tab == T_MIX) mix_bottom(top);
    else if (tab == T_SONG)
    {   text(4, top + 2, "SONG CHAIN - TAP SLOT TO CHANGE", C_GOLD);
        for (int i = 0; i < 16; i++)
        {   int x = 3 + (i & 7) * 31, y = top + 14 + (i >> 3) * 34; int used = i < P.chainlen; rect(x, y, 29, 30, used ? (playing && P.songmode && i == chainpos ? C_GOLD : C_PURPH) : C_CHAR); frame(x, y, 29, 30, used ? C_GOLD : C_PURP);
            char l[2] = { used ? 'A' + P.chain[i] : '-', 0 }; textc(x + 14, y + 11, l, used ? C_GOLDH : C_CHAR2);
            if (pdown && hit(x, y, 29, 30, tx_, ty_)) { if (!used) { for (int j = P.chainlen; j <= i; j++) P.chain[j] = editpat; P.chainlen = i + 1; } else P.chain[i] = (P.chain[i] + 1) % MS_PATS; }
        }
        if (button(3, top + 88, 60, 14, P.songmode ? "SONG:ON" : "SONG:OFF", P.songmode, 0)) P.songmode ^= 1;
        if (button(68, top + 88, 40, 14, "LEN-", 0, 1)) { if (P.chainlen > 1) P.chainlen--; } if (button(110, top + 88, 40, 14, "LEN+", 0, 1)) { if (P.chainlen < 16) { P.chain[P.chainlen] = editpat; P.chainlen++; } }
        sprintf(b, "LEN %d", P.chainlen); text(156, top + 91, b, C_SILV);
    }
    else if (tab == T_TAPE) tape_bottom(top);
    else if (tab == T_KEYS) keys_bottom(top);
    else if (tab == T_VOC) voc_bottom(top);
    else
    {   text(4, top, "PROJECT FILE", C_GOLD); sprintf(b, "SD %s", sd_ok ? "OK" : "NONE-RAM SLOTS"); text(110, top, b, sd_ok ? C_SILV : C_RED);
        for (int i = 0; i < 8; i++) { int x = 3 + (i & 3) * 63, y = top + 14 + (i >> 2) * 24; sprintf(b, "%d%s", i + 1, (slotfile[i] || ramlen[i]) ? "*" : ""); if (button(x, y, 60, 21, b, slot == i, 0)) slot = i; }
        if (button(3, top + 66, 60, 18, "SAVE", 0, 0)) { int r = save_slot(slot); say(r == 0 ? "SAVED TO SD" : r == 1 ? "SAVED TO RAM SLOT" : r == 3 ? "VERIFY FAILED" : "SD WRITE ERROR"); }
        if (button(66, top + 66, 60, 18, "LOAD", 0, 0)) { int r = load_slot(slot); say(r == 0 ? "LOADED FROM SD" : r == 1 ? "LOADED FROM RAM" : r == 4 ? "RECOVERED FROM BAK" : "NOTHING IN SLOT"); if (r != 9) { seq_timer(); } }
        if (button(129, top + 66, 60, 18, "NEW", 0, 0)) { transport_play(0); default_project(); gear_refresh(); seq_timer(); say("NEW PROJECT"); }
        if (button(192, top + 66, 60, 18, career ? "HOLLOW" : "MENU", 0, 0)) { transport_play(0); if (career) { scene = SC_HOLLOW; hsub = 0; } else scene = SC_MENU; }
        text(4, top + 92, msg, C_GOLDH); text(4, top + 106, "FAT:/MEMPHIS_SIGIL/PROJECTS", C_CHAR2);
    }
    // transport
    rect(0, 145, 256, 47, C_CHAR); line(0, 145, 255, 145, C_GOLD);
    if (button(3, 148, 48, 19, playing ? "STOP" : "PLAY", playing, 0)) transport_play(!playing);
    if (button(54, 148, 34, 19, "REC", rec, 0)) rec ^= 1;
    if (button(92, 148, 22, 19, "-", 0, 1)) set_bpm(P.bpm - 1); sprintf(b, "%d", P.bpm); textc(133, 154, b, C_GOLDH); if (button(152, 148, 22, 19, "+", 0, 1)) set_bpm(P.bpm + 1);
    text(180, 148, "VOL", C_SILV); if (button(178, 158, 36, 9, "-", 0, 1)) { if (P.master > 4) P.master -= 4; qput(2, 0, P.master, 0); } if (button(216, 158, 36, 9, "+", 0, 1)) { if (P.master < 123) P.master += 4; qput(2, 0, P.master, 0); }
    sprintf(b, "%d", P.master * 100 / 127); text(210, 148, b, C_SILV);
    for (int i = 0; i < 5; i++) { char l[2] = { 'A' + i, 0 }; if (button(3 + i * 24, 171, 22, 19, l, editpat == i, 0)) editpat = i; }
    if (button(126, 171, 33, 19, "COPY", 0, 0)) { memcpy(clip.pat, P.pat[editpat], sizeof clip.pat); memcpy(clip.note, P.note[editpat], 32); clip_ok = 1; say("COPIED"); }
    if (button(161, 171, 33, 19, "PSTE", 0, 0) && clip_ok) { memcpy(P.pat[editpat], clip.pat, sizeof clip.pat); memcpy(P.note[editpat], clip.note, 32); say("PASTED"); }
    if (button(196, 171, 26, 19, "CLR", 0, 0)) { memset(P.pat[editpat], 0, sizeof P.pat[editpat]); memset(P.note[editpat], 0, 32); }
    if (button(224, 171, 28, 19, "RND", 0, 0)) rand_pattern(editpat);
}

// ---------------------------------------------------------------- THE HOLLOW: rivals, beat battles, club gigs, sigils (progress saved on SD, RAM copy as fallback)
// A track is judged on what a saved project really holds: tempo, drum voices and hits, off-beat variety, bass notes, bass voice, swing and tape colour.
static const char *DAYN[7] = { "MON", "TUE", "WED", "THU", "FRI", "SAT", "SUN" };
static const char *SIG_NAME[6] = { "GRAVE MARK", "HOLLOW EYE", "SIXFOLD SEAL", "BLACK CANDLE", "SERPENT GROOVE", "DEAD FREQUENCY" };
static const char *SIG_HOW[6] = { "WIN 1 BATTLE", "15 RESPECT", "3 WINS 2 GIGS", "30 RESPECT", "BEAT CEMETERY", "ALL 4 RIVALS" };
typedef struct { const char *name, *l1, *l2, *l3; uint8_t cash, resp, sigil; } Rival;
static const Rival RIV[4] = {
    { "DJ PHANTOM", "TEMPO 60-90", "4+ DRUM VOICES", "WORN+ TAPE", 120, 8, 0 },
    { "THE REVEREND", "TEMPO <=76", "4+ BASS NOTES", "REVEREND DRONE", 100, 8, 0 },
    { "LIL CEMETERY", "8+ BASS NOTES", "4+ DRUM VOICES", "SERPENT SIGIL", 140, 10, SG_SERP },
    { "MEMPHIS GHOST", "WORN+ TAPE", "4+ BASS SWING2+", "TEMPO <=90", 180, 14, 0 } };
typedef struct { int hits, voices, var, bassn, uniq, bpm, tape, swing, bassv; } An;
static int fetch_slot(int n, Proj *t)
{   char p[64]; if (sd_ok) { slotpath(p, n, ".msig"); if (!rdfile(p, t)) return 0; }
    if (ramlen[n] && !ms_unpack(t, ramslot[n], ramlen[n])) return 0; return 9;
}
static void analyse(const Proj *t, An *a)
{   memset(a, 0, sizeof *a); int rowuse[8] = { 0 }, seen[16] = { 0 }, best = 0, off = 0;
    int np = t->songmode && t->chainlen ? t->chainlen : 1;
    for (int k = 0; k < np; k++)
    {   int p = t->songmode && t->chainlen ? t->chain[k] : 0; if (p >= MS_PATS) p = 0; int h = 0, o = 0, bn = 0;
        for (int r = 0; r < 8; r++) for (int s = 0; s < 16; s++) if (t->pat[p][r][s])
        {   if (r < 7) { h++; rowuse[r] = 1; if (s % 4) o++; } else { bn++; seen[t->note[p][s] & 15] = 1; } }
        if (h > best) { best = h; off = o; } if (bn > a->bassn) a->bassn = bn; }
    a->hits = best; for (int r = 0; r < 7; r++) a->voices += rowuse[r]; for (int i = 0; i < 16; i++) a->uniq += seen[i];
    a->var = a->voices * 12 + off * 60 / (best ? best : 1); if (a->var > 100) a->var = 100;
    a->bpm = t->bpm; a->tape = t->tape; a->swing = t->swing; a->bassv = t->bassv;
}
static int battle_checks(int r, const An *a, int *ok, int *n)
{   int k = 0;
    if (r == 0) { ok[k++] = a->bpm >= 60 && a->bpm <= 90; ok[k++] = a->voices >= 4; ok[k++] = a->tape >= 2; }
    else if (r == 1) { ok[k++] = a->bpm <= 76; ok[k++] = a->bassn >= 4; ok[k++] = a->bassv == 2; }
    else if (r == 2) { ok[k++] = a->bassn >= 8; ok[k++] = a->voices >= 4; }
    else { ok[k++] = a->tape >= 2; ok[k++] = a->bassn >= 4; ok[k++] = a->swing >= 2; ok[k++] = a->bpm <= 90; }
    *n = k; int g = 0; for (int i = 0; i < k; i++) g += ok[i]; return g;
}
static int battle_score(int r, const An *a, int *win, int *miss)
{   int ok[8], n, g = battle_checks(r, a, ok, &n); *miss = n - g;
    int comp = n ? g * 40 / n : 40, dr = a->hits * 15 / 14; if (dr > 15) dr = 15; dr += a->var * 10 / 100;
    int bs = a->bassn >= 3 ? 15 : a->bassn * 5, mel = a->uniq * 2; if (mel > 10) mel = 10, (void)0; int tp = (a->bpm >= 60 && a->bpm <= 180) ? 10 : 0;
    int tot = comp + dr + bs + mel + tp; *win = (g == n) && tot >= 60; return tot;
}
static void prog_milestones(void)
{   if (pg.respect >= 30) pg.sigils |= SG_CANDLE; if (pg.hollow && pg.respect >= 15) pg.sigils |= SG_EYE;
    if (pg.hollow && pg.battles >= 1) pg.sigils |= SG_GRAVE; if (pg.hollow && pg.battles >= 3 && pg.gigs >= 2) pg.sigils |= SG_SIX;
    if (pg.hollow && pg.beaten == 15) pg.sigils |= SG_DEAD;
}
static uint8_t ramprog[40]; static int ramproglen;
static int prog_pack(uint8_t *b) { int o = 0; b[o++] = 'M'; b[o++] = 'S'; b[o++] = 'P'; b[o++] = 'G'; b[o++] = 1; b[o++] = pg.day; b[o++] = pg.week; b[o++] = pg.battles; b[o++] = pg.gigs; b[o++] = pg.hollow; b[o++] = pg.sigils; b[o++] = pg.beaten; b[o++] = pg.cash & 255; b[o++] = pg.cash >> 8; b[o++] = pg.respect & 255; b[o++] = pg.respect >> 8; uint32_t c = ms_crc(b, o); b[o++] = c; b[o++] = c >> 8; b[o++] = c >> 16; b[o++] = c >> 24; return o; }
static int prog_unpack(const uint8_t *b, int n)
{   if (n < 20 || memcmp(b, "MSPG", 4) || b[4] != 1) return 1; uint32_t c = ms_crc(b, 16), s = b[16] | b[17] << 8 | b[18] << 16 | (uint32_t)b[19] << 24; if (c != s) return 2;
    pg.day = b[5] % 7; pg.week = b[6]; pg.battles = b[7]; pg.gigs = b[8]; pg.hollow = b[9] & 1; pg.sigils = b[10] & 63; pg.beaten = b[11] & 15; pg.cash = b[12] | b[13] << 8; pg.respect = b[14] | b[15] << 8; return 0; }
static void prog_save(void)
{   ramproglen = prog_pack(ramprog); if (!sd_ok) return; FILE *f = fopen("fat:/MEMPHIS_SIGIL/PROGRESS.tmp", "wb"); if (!f) return; int w = fwrite(ramprog, 1, ramproglen, f); fclose(f);
    if (w == ramproglen) { remove("fat:/MEMPHIS_SIGIL/PROGRESS.msp"); rename("fat:/MEMPHIS_SIGIL/PROGRESS.tmp", "fat:/MEMPHIS_SIGIL/PROGRESS.msp"); } }
static void prog_load(void)
{   memset(&pg, 0, sizeof pg); pg.week = 1; if (!sd_ok) return; FILE *f = fopen("fat:/MEMPHIS_SIGIL/PROGRESS.msp", "rb"); if (!f) return; uint8_t b[40]; int n = fread(b, 1, sizeof b, f); fclose(f); Prog keep = pg; if (prog_unpack(b, n)) pg = keep; }
static void next_day(void) { pg.day = (pg.day + 1) % 7; if (pg.day == 0 && pg.week < 250) pg.week++; }
static int hrival = -1, hres, htot, hwin, hmiss, hsel[3], hnsel, hstage, htime[3], hmood, hcash, hresp, hdone;
static char hmsg[34] = "SAVE 6 TRACKS TO ENTER";
static void hsay(const char *s) { strncpy(hmsg, s, 33); hmsg[33] = 0; }
static void hollow_bottom(void)
{
    fb = botb; hgrad(0, 192, C_BLK, C_PURP); char b[64]; pg.hollow = pg.hollow || tape_filled() >= 6; prog_milestones();
    textc(128, 4, "THE HOLLOW", C_GOLDH); sprintf(b, "%s WK%d  $%d  RESP %d", DAYN[pg.day], pg.week, pg.cash, pg.respect); textc(128, 15, b, C_SILV);
    if (hsub == 0)
    {   for (int i = 0; i < 6; i++) { int x = 3 + i * 42; rect(x, 28, 40, 22, (pg.sigils >> i) & 1 ? C_GOLD : C_CHAR); frame(x, 28, 40, 22, C_PURP); char l[3] = { 'A' + i, 0 }; textc(x + 20, 35, (pg.sigils >> i) & 1 ? "*" : l, (pg.sigils >> i) & 1 ? C_BLK : C_CHAR2);
            if (pdown && hit(x, 28, 40, 22, tx_, ty_)) { sprintf(b, "%s: %s", SIG_NAME[i], (pg.sigils >> i) & 1 ? "OWNED" : SIG_HOW[i]); hsay(b); } }
        sprintf(b, "%d/6 TRACKS  %d WINS  %d GIGS", tape_filled(), pg.battles, pg.gigs); textc(128, 56, b, C_GOLD);
        if (button(3, 70, 124, 24, "BEAT BATTLE", 0, 0)) { if (!pg.hollow) hsay("SAVE 6 TRACKS FIRST"); else { hsub = 1; hrival = -1; hdone = 0; hsel[0] = -1; hsay("PICK A RIVAL"); } }
        if (button(129, 70, 124, 24, "CLUB GIG", 0, 0)) { if (!pg.hollow) hsay("SAVE 6 TRACKS FIRST"); else if (pg.day != 5) hsay("CLUB GIGS ARE ON SATURDAY"); else if (tape_filled() < 3) hsay("NEED 3 SAVED TRACKS"); else { hsub = 2; hnsel = 0; hstage = 0; hdone = 0; hsay("PICK 3 TRACKS IN ORDER"); } }
        if (button(3, 98, 124, 24, "STUDIO", 0, 0)) { career = 1; scene = SC_STUDIO; tab = T_TAPE; }
        if (button(129, 98, 124, 24, "NEXT DAY", 0, 0)) { next_day(); prog_save(); sprintf(b, "IT IS %s", DAYN[pg.day]); hsay(b); }
        if (button(3, 126, 250, 16, "MAIN MENU", 0, 0)) { career = 0; scene = SC_MENU; }
        text(4, 150, hmsg, C_GOLDH); text(4, 164, pg.hollow ? "HOLLOW OPEN" : "SAVE ALL SIX TAPE SLOTS", C_SILV);
        return; }
    if (hsub == 1)
    {   for (int i = 0; i < 4; i++) { int y = 26 + i * 17; char l[32]; sprintf(l, "%s%s", RIV[i].name, (pg.beaten >> i) & 1 ? " *" : ""); if (button(3, y, 124, 15, l, hrival == i, 0)) { hrival = i; hdone = 0; } }
        if (hrival >= 0) { text(132, 28, RIV[hrival].l1, C_SILV); text(132, 40, RIV[hrival].l2, C_SILV); text(132, 52, RIV[hrival].l3, C_SILV); sprintf(b, "WIN $%d +%d RESP", RIV[hrival].cash, RIV[hrival].resp); text(132, 66, b, C_GOLD); }
        text(4, 96, "YOUR TRACK:", C_GOLD);
        for (int i = 0; i < 6; i++) { int used = ramlen[i] || slotfile[i]; sprintf(b, "%d", i + 1); if (button(3 + i * 42, 106, 40, 14, b, hsel[0] == i, 0)) { if (used) hsel[0] = i; else hsay("THAT TRACK IS EMPTY"); } }
        if (button(3, 124, 100, 18, "FIGHT", 0, 0) && !hdone) { if (hrival < 0 || hsel[0] < 0) hsay("PICK RIVAL AND TRACK"); else { Proj t; An a; if (fetch_slot(hsel[0], &t)) hsay("CANNOT READ TRACK"); else { analyse(&t, &a); htot = battle_score(hrival, &a, &hwin, &hmiss); hdone = 1;
            if (hwin) { pg.cash += RIV[hrival].cash; pg.respect += RIV[hrival].resp; if (pg.battles < 250) pg.battles++; pg.beaten |= 1 << hrival; pg.sigils |= RIV[hrival].sigil; hsay("YOU WON THE BATTLE!"); } else { if (pg.respect < 60000) pg.respect++; hsay("YOU LOST. MEET THE LIST"); }
            next_day(); prog_milestones(); prog_save(); } } }
        if (button(108, 124, 60, 18, "BACK", 0, 0)) hsub = 0;
        if (hdone) { sprintf(b, "SCORE %d/100  %s", htot, hwin ? "WIN" : "LOSS"); text(4, 148, b, hwin ? C_GOLDH : C_RED); sprintf(b, "REQUIREMENTS MISSED: %d", hmiss); text(4, 160, b, C_SILV); }
        text(4, 176, hmsg, C_GOLDH); return; }
    {   // gig: pick three tracks in order, then three timing taps on the sweeping bar
        if (hstage == 0)
        {   text(4, 28, "TAP 3 TRACKS IN PLAY ORDER", C_GOLD);
            for (int i = 0; i < 6; i++) { int used = ramlen[i] || slotfile[i], on = 0, ord = 0; for (int k = 0; k < hnsel; k++) if (hsel[k] == i) { on = 1; ord = k + 1; } sprintf(b, on ? "%d:%d" : "%d", i + 1, ord);
                if (button(3 + (i % 3) * 84, 42 + (i / 3) * 24, 80, 20, b, on, 0)) { if (!used) hsay("THAT TRACK IS EMPTY"); else if (!on && hnsel < 3) hsel[hnsel++] = i; else if (on) hnsel = 0; } }
            if (hnsel == 3 && button(3, 100, 124, 22, "START SET", 0, 0)) { hstage = 1; }
            if (button(129, 100, 124, 22, "BACK", 0, 0)) hsub = 0; text(4, 150, hmsg, C_GOLDH); return; }
        if (hstage >= 1 && hstage <= 3)
        {   sprintf(b, "DROP %d/3: TAP AT GOLD MARK", hstage); text(4, 28, b, C_GOLD); int pos = (frames * 5) % 400; if (pos > 200) pos = 400 - pos; rect(28, 60, 200, 14, C_CHAR); rect(124, 60, 8, 14, C_GOLD); rect(28 + pos - 2, 56, 5, 22, C_WHITE);
            if (pdown && ty_ > 40 && ty_ < 140) { int d = pos - 100; if (d < 0) d = -d; int q = 100 - d; if (q < 0) q = 0; htime[hstage - 1] = q; hstage++; }
            return; }
        if (hstage == 4)
        {   int mood = 40; Proj t; An a, pa; for (int n = 0; n < 3; n++) { if (fetch_slot(hsel[n], &t)) continue; analyse(&t, &a); int d = a.var / 10 + (a.hits + a.bassn) * 14 / 64; if ((a.hits + a.bassn) * 14 / 64 > 10) d = a.var / 10 + 10;
                if (n) { int dt = a.bpm - pa.bpm; if (dt < 0) dt = -dt; d += dt <= 14 ? 6 : -4; } if (a.tape >= 2) d += 4; if (a.bassn >= 6) d += 4; d += htime[n] / 10; mood += d; pa = a; }
            if (mood < 0) mood = 0; if (mood > 100) mood = 100; hmood = mood; hcash = mood * 14 / 10; hresp = mood / 8; pg.cash += hcash; pg.respect += hresp; if (pg.gigs < 250) pg.gigs++; next_day(); prog_milestones(); prog_save(); hstage = 5; }
        sprintf(b, "CROWD MOOD %d/100", hmood); text(4, 28, b, C_GOLDH); sprintf(b, "PAID $%d  +%d RESPECT", hcash, hresp); text(4, 44, b, C_GOLD); text(4, 60, hmood >= 70 ? "THE CLUB LOVED YOU" : hmood >= 45 ? "SOLID SET" : "TOUGH CROWD", C_SILV);
        if (button(3, 100, 124, 22, "DONE", 0, 0)) hsub = 0;
    }
}
static void menu_bottom(void)
{
    fb = botb; hgrad(0, 192, C_BLK, C_PURP); textc(128, 14, "MEMPHIS SIGIL", C_GOLDH); textc(128, 26, "DS MUSIC WORKSTATION", C_SILV);
    if (button(48, 40, 160, 26, "FREE STUDIO", 0, 0)) { career = 0; scene = SC_STUDIO; tab = T_SEQ; }
    if (button(48, 72, 160, 26, "THE HOLLOW", 0, 0)) { scene = SC_HOLLOW; hsub = 0; hsay(pg.hollow ? "WELCOME BACK" : "SAVE 6 TRACKS TO ENTER"); }
    if (button(48, 104, 160, 26, "LOAD PROJECT", 0, 0)) { career = 0; scene = SC_STUDIO; tab = T_FILE; }
    if (button(48, 136, 160, 26, "ABOUT", 0, 0)) scene = SC_ABOUT;
    textc(128, 174, "TAP WITH THE STYLUS", C_CHAR2);
}
static void about_bottom(void)
{
    fb = botb; hgrad(0, 192, C_BLK, C_PURP); textc(128, 8, "ABOUT", C_GOLDH);
    const char *L[] = { "DRUM MACHINE 8 ROWS X 16", "12 ORIGINAL SYNTH SOUNDS", "5 PATTERNS + SONG CHAIN", "TIMER-DRIVEN SEQUENCER", "SWING  LIVE REC  PADS", "808 BASS PIANO ROLL", "36 GROOVES FROM KORG M01", "DRUM TUNING FROM DS-10", "SAVE/LOAD .MSIG ON SD", "X PLAY  Y REC  L/R PAT", "VOC MIC REC + ADPCM TAKES", "UP/DN BPM  SELECT STOP" };
    for (int i = 0; i < 12; i++) text(12, 24 + i * 11, L[i], i < 8 ? C_SILV : C_GOLD);
    if (button(88, 160, 80, 22, "BACK", 0, 0)) scene = SC_MENU;
}

// ---------------------------------------------------------------- boot
static void boot_text(const char *s) { fb = botb; hgrad(0, 192, C_BLK, C_PURP); textc(128, 90, s, C_GOLDH); dmaCopy(botb, botv, sizeof botb); }
int main(void)
{
    defaultExceptionHandler(); powerOn(POWER_ALL_2D); lcdMainOnTop();
    videoSetMode(MODE_5_2D); videoSetModeSub(MODE_5_2D); vramSetBankA(VRAM_A_MAIN_BG); vramSetBankC(VRAM_C_SUB_BG);
    int b1 = bgInit(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0), b2 = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0); topv = bgGetGfxPtr(b1); botv = bgGetGfxPtr(b2);
    dmaCopy(splash_bin, topv, 256 * 192 * 2); boot_text("RENDERING SOUNDS");
    sy_init(); int off = 0; for (int i = 0; i < SY_N; i++) { wavoff[i] = off; off += (sy_render(i, wav + off) + 3) & ~3; } memcpy(wav0, wav, sizeof wav); DC_FlushRange(wav, sizeof wav); dirt_build(); keys_init();
    boot_text("LOADING"); sd_ok = fatInitDefault(); if (sd_ok) { mkdir("fat:/MEMPHIS_SIGIL", 0777); mkdir("fat:/MEMPHIS_SIGIL/PROJECTS", 0777); for (int i = 0; i < 8; i++) { char p[64]; struct stat st; slotpath(p, i, ".msig"); slotfile[i] = !stat(p, &st); } }
    default_project(); load_cfg(); after_load(); prog_load(); voc_detect();
    for (int i = 0; i < 30; i++) { swiWaitForVBlank(); snd_input(); }   // short boot settle: menu up well before frame 120
    seq_timer(); qput(2, 0, P.master, 0);
    for (;;)
    {
        touchPosition t = { 0 }; int kd, kh;
        snd_input(); scanKeys();
        {   // input from the ARM7 mailbox: touch and X/Y are not on the ARM9 keypad register, and libnds's
            // touch copy can hold a stale pen position (see hollow/source/ui.c input_scan)
            static int pen_prev, xy_prev;
            static u16 xy_down;
            Mailbox *mb = MAILBOX;
            u16 mk = mb->magic == MB_MAGIC_ARM7 ? mb->keyxy : 0;
            int xy = (int)(mk & (KEY_X | KEY_Y));
            xy_down = (u16)(xy & ~xy_prev); xy_prev = xy;
            int pen = 0;
            if (mk & KEY_TOUCH) { t.rawx = mb->rawx; t.rawy = mb->rawy; t.px = mb->px; t.py = mb->py; pen = (t.px || t.py) && t.px < 256 && t.py < 192; }
            int tap = pen && !pen_prev; pen_prev = pen;
            kh = (int)((keysHeld() & 0x03FF) | xy | (pen ? KEY_TOUCH : 0));
            kd = (int)((((keysDown() & 0x03FF) | xy_down) & ~KEY_TOUCH) | (tap ? KEY_TOUCH : 0));
        }
        int was = pheld; pheld = (kh & KEY_TOUCH) ? 1 : 0; pdown = pheld && !was; prel = !pheld && was; if (pheld) { tx_ = t.px; ty_ = t.py; holdf = pdown ? 0 : holdf + 1; lastx = tx_; lasty = ty_; } else if (!prel) { tx_ = -50; ty_ = -50; } else { tx_ = lastx; ty_ = lasty; }
        if (scene == SC_STUDIO)
        {   if (kd & KEY_X) transport_play(!playing); if (kd & KEY_Y) rec ^= 1; if (kd & KEY_START) transport_play(1); if (kd & KEY_SELECT) transport_play(0);
            if (kd & KEY_L) editpat = (editpat + MS_PATS - 1) % MS_PATS; if (kd & KEY_R) editpat = (editpat + 1) % MS_PATS;
            if (kh & KEY_UP) { if (++rep == 1 || rep > 18) set_bpm(P.bpm + 1); } else if (kh & KEY_DOWN) { if (++rep == 1 || rep > 18) set_bpm(P.bpm - 1); } else rep = 0;
            studio_bottom();
        }
        else if (scene == SC_MENU) menu_bottom(); else if (scene == SC_HOLLOW) hollow_bottom(); else about_bottom();
        keys_env();
        if (voc_rec) voc_pump();
        draw_top();
        for (int i = 0; i < 8; i++) if (flash[i] > 0) flash[i]--;
        if (msgt) msgt--; frames++;
        swiWaitForVBlank(); dmaCopy(topb, topv, sizeof topb); dmaCopy(botb, botv, sizeof botb);
    }
}
