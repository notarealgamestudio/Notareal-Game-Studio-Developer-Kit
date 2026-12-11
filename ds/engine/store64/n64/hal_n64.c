/* N64 front end for BMAC GOES TO WAR: 320x240 16bpp, joypad + analog stick, two square voices and a noise burst.
 * The frame is rendered in the console's native 5551 format (BM_N64_5551) and copied to the display with no conversion. */
#define BM_N64_5551 1
#define BM_FB32 1
#define BM_HALBLIT 1
#include <libdragon.h>
#include <string.h>
#include <stdlib.h>
#include "notareal_splash.h"
#include "nr_present32.h"
#ifdef BM_SHOWFPS
static int bm_fps;
#endif
#include "../source/store.c"
/* ---- audio: software mixer on the CPU + sample-accurate song sequencer (no RSP, see h_world_blit).  Instruments are the 16 kHz mono WAVs built by
 * tools/music_inst.py (copied into the ROM filesystem), songs are event tables (source/store_songs.h, tools/gen_store_music.py).  The AI buffers are topped up
 * once per video frame; 6 buffers deep so a 12 fps frame never runs dry.  h_blip/h_shot are small synth effects added on top. */
#include "../source/store_songs.h"
#ifndef MUS_RATE
#define MUS_RATE 16000
#endif
#ifdef BM_SHOWFPS
unsigned bm_snd_t, bm_seq_t, bm_polls;
#endif
typedef struct { const short *d; unsigned len, pos, inc; int vl, vr, tl, tr; unsigned char loop, on; } Voice;
static Voice vc[MUS_NCH]; static short *m_pcm[NINST]; static unsigned m_len[NINST]; static int m_ok;
static volatile int m_want = -1; static int m_cur = -1, m_ev, m_step, m_acc, m_left;
static void m_hush(void) { for (int c = 0; c < MUS_NCH; c++) vc[c].on = 0; }
static void m_step_events(void)
{
    if (m_want != m_cur) { m_hush(); m_cur = m_want; m_ev = 0; m_step = 0; }
    if (m_cur < 0) { m_left = 800; return; }
    const SongDef *sd = &SONGS[m_cur];
    while (m_ev < sd->n && sd->ev[m_ev].step <= m_step)
    {   const MEv *e = &sd->ev[m_ev++]; Voice *v = &vc[e->ch];
        if (e->inst == 255) { v->tl = v->tr = 0; continue; }                         /* fade out; the voice is released when silent */
        const MInst *mi = &MINST[e->inst]; if (!m_pcm[e->inst]) continue;
        float vol = (e->vel / 127.0f) * mi->gain * 0.5f * 0.55f * 256.0f * 0.75f, ratio = 1.0f;
        if (mi->root_hz > 1.0f)
        {   static const float SEMI[12] = { 1.0f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.334840f, 1.414214f, 1.498307f, 1.587401f, 1.681793f, 1.781797f, 1.887749f };
            int d = e->note - 69, oct = d >= 0 ? d / 12 : -((11 - d) / 12), sm = d - oct * 12; float hz = 440.0f * SEMI[sm]; while (oct > 0) { hz *= 2; oct--; } while (oct < 0) { hz *= 0.5f; oct++; }
            ratio = hz / mi->root_hz; if (ratio > 4.7f) ratio = 4.7f; }
        v->d = m_pcm[e->inst]; v->len = m_len[e->inst]; v->pos = 0; v->inc = (unsigned)(ratio * 16000.0f / MUS_RATE * 65536.0f); v->loop = mi->loop;
        { float lg = 2.0f * (1.0f - mi->pan), rg = 2.0f * mi->pan; if (lg > 1.4f) lg = 1.4f; if (rg > 1.4f) rg = 1.4f; v->tl = (int)(vol * lg); v->tr = (int)(vol * rg); }   /* equal power at pan 0.5 */
        if (mi->loop) { v->vl = v->vr = 0; } else { v->vl = v->tl; v->vr = v->tr; }
        v->on = 1; }
    m_step++; if (m_step >= sd->steps) { m_step = 0; m_ev = 0; }
    m_acc += MUS_RATE * 15 % sd->bpm; int n = MUS_RATE * 15 / sd->bpm; if (m_acc >= sd->bpm) { m_acc -= sd->bpm; n++; }
    m_left = n;
}
static int bf[2], bl[2], nz; static uint32_t bph[2], lfsr = 1; static uint32_t last_tick;
void h_blip(int hz, int ch) { bf[ch & 1] = hz; bl[ch & 1] = 2000; }
void h_shot(int big) { nz = big ? 4000 : 2000; }
void h_mus_song(int id) { m_want = id; }
/* mixes n stereo frames; chunks of up to 64 samples share one envelope update */
static void snd_blocks(short *out, size_t n)
{
    size_t done = 0;
    while (done < n)
    {   if (m_left <= 0) m_step_events();
        int cn = (int)(n - done); if (cn > m_left) cn = m_left; if (cn > 64) cn = 64;
        for (int c = 0; c < MUS_NCH; c++)
        {   Voice *v = &vc[c]; if (!v->on) continue;
            v->vl += (v->tl - v->vl) >> 2; v->vr += (v->tr - v->vr) >> 2;                    /* ~1 ms attack/release steps */
            if (v->tl == 0 && v->tr == 0 && v->vl < 2 && v->vr < 2) { v->on = 0; continue; }
        }
        for (int i = 0; i < cn; i++)
        {   int l = 0, r = 0;
            for (int c = 0; c < MUS_NCH; c++)
            {   Voice *v = &vc[c]; if (!v->on) continue;
                unsigned ix = v->pos >> 16;
                if (ix >= v->len) { if (v->loop) { v->pos -= v->len << 16; ix = v->pos >> 16; if (ix >= v->len) { v->on = 0; continue; } } else { v->on = 0; continue; } }
                int smp = v->d[ix]; l += smp * v->vl; r += smp * v->vr; v->pos += v->inc; }
            l >>= 8; r >>= 8;
            for (int q = 0; q < 2; q++) if (bl[q] > 0) { bph[q] += (uint32_t)bf[q] * 65536u / MUS_RATE; int s = ((bph[q] & 0xFFFF) < 32768 ? 1 : -1) * 1500; l += s; r += s; bl[q]--; }
            if (nz > 0) { lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u); int s = (lfsr & 1 ? 1 : -1) * (nz > 255 ? 255 : nz) * 6; l += s; r += s; nz--; }
            if (l > 32767) l = 32767; else if (l < -32768) l = -32768; if (r > 32767) r = 32767; else if (r < -32768) r = -32768;
            out[(done + i) * 2] = (short)l; out[(done + i) * 2 + 1] = (short)r; }
        done += (size_t)cn; m_left -= cn;
    }
}
static void m_load(int i)
{
    /* No snprintf here: libdragon's printf is built into the toolchain's newlib without the kit's assembler wrapper and
     * its argument fetch uses LWU, which the stock RG DS Plus ParaLLEl N64 core (ARM64 recompiler) crashes on. This runs
     * at start-up, before the menu. Build the path by hand instead. */
    char path[96]; const char *f = MINST[i].file; const char *base = strrchr(f, '/'); base = base ? base + 1 : f;
    { size_t n = strlen(base); if (n > sizeof path - 7) n = sizeof path - 7; memcpy(path, "rom:/", 5); memcpy(path + 5, base, n); path[5 + n] = 0; }
    { char *dot = strrchr(path, '.'); if (dot) strcpy(dot, ".wav"); }      /* the table names the old .wav64 files */
    FILE *fp = fopen(path, "rb"); if (!fp) return;
    fseek(fp, 0, SEEK_END); long sz = ftell(fp); fseek(fp, 44, SEEK_SET);                       /* plain 44-byte-header PCM16 mono WAV */
    long bytes = sz - 44; if (bytes <= 0) { fclose(fp); return; }
    short *p = (short *)malloc((size_t)bytes); if (!p) { fclose(fp); return; }
    if (fread(p, 1, (size_t)bytes, fp) != (size_t)bytes) { free(p); fclose(fp); return; }
    fclose(fp);
    for (long k = 0; k < bytes / 2; k++) { unsigned char *b = (unsigned char *)&p[k]; p[k] = (short)(b[0] | (b[1] << 8)); }   /* WAV is little-endian */
    m_pcm[i] = p; m_len[i] = (unsigned)(bytes / 2);
}
static void snd_init(void)
{
    audio_init(MUS_RATE, 6);
    for (int i = 0; i < NINST; i++) m_load(i);
    m_ok = 1;
}
/* Called once per video frame: tops up every free AI buffer (the sequencer runs in sample time, so tempo does not depend on the frame rate). */
static void snd_fill(void)
{
    int guard = 8;
#ifdef BM_SHOWFPS
    unsigned t0_ = get_ticks();
#endif
    while (guard-- > 0 && audio_can_write()) { short *b = audio_write_begin(); snd_blocks(b, (size_t)audio_get_buffer_length()); audio_write_end();
#ifdef BM_SHOWFPS
      bm_polls++;
#endif
    }
#ifdef BM_SHOWFPS
    bm_snd_t += get_ticks() - t0_;
#endif
}
static joypad_inputs_t pad_in; static joypad_buttons_t pad_h;
unsigned h_keys(void)
{
    unsigned r = 0; joypad_poll(); pad_h = joypad_get_buttons_held(JOYPAD_PORT_1); pad_in = joypad_get_inputs(JOYPAD_PORT_1);
    if (pad_h.d_up || pad_in.stick_y > 40) r |= K_UP; if (pad_h.d_down || pad_in.stick_y < -40) r |= K_DOWN;
    if (pad_h.d_left || pad_in.stick_x < -40) r |= K_LEFT; if (pad_h.d_right || pad_in.stick_x > 40) r |= K_RIGHT;
    if (pad_h.c_left) r |= K_SL; if (pad_h.c_right) r |= K_SR; if (pad_h.z) r |= K_FIRE; if (pad_h.a) r |= K_KICK; if (pad_h.b) r |= K_RELOAD;
    if (pad_h.r) r |= K_GREN; if (pad_h.l) r |= K_ABIL; if (pad_h.c_up) r |= K_WEAP; if (pad_h.c_down) r |= K_USE; if (pad_h.start) r |= K_START;
    return r;
}
void h_stick(int *sx, int *sy)
{
    int x = pad_in.stick_x, y = pad_in.stick_y; if (x > -9 && x < 9) x = 0; if (y > -9 && y < 9) y = 0;
    if (pad_h.d_up || pad_h.d_down || pad_h.d_left || pad_h.d_right) { x = 0; y = 0; }      /* the d-pad overrides the stick with full digital values */
    *sx = x * 100 / 80; *sy = y * 100 / 80;
}
void h_start(void) {}
int h_save_read(void *b, int n) { if (eeprom_present() == EEPROM_NONE) return 0; eeprom_read_bytes((uint8_t *)b, 0, n); return 1; }
void h_save_write(const void *b, int n) { if (eeprom_present() != EEPROM_NONE) eeprom_write_bytes((const uint8_t *)b, 0, n); }
int h_steps(void)
{
    uint32_t now = get_ticks(), dt = now - last_tick; last_tick = now; int n = (int)((dt + TICKS_PER_SECOND / 120) / (TICKS_PER_SECOND / 60)); if (n < 1) n = 1; if (n > 3) n = 3; return n;
}
#ifdef BM_SHOWFPS
static uint32_t fps_t0; static int fps_n;
#endif
/* 32-bit display (the handheld core mis-decodes 16-bit framebuffers, see nr_present32.h): the game draws straight into the 32-bit surface
 * (the 160x120 world is converted while it is doubled; HUD and text write 32-bit pixels). */
#ifdef BM_SHOWFPS
unsigned bm_prof[10]; unsigned bm_ticks(void) { return get_ticks(); }
static unsigned bm_shown[10]; static int bm_pn;
#endif
static surface_t *cur_surf;
/* CPU present: NO RSP/RDP.  libdragon's rspq/rdpq and the mixer need an LLE RSP; the handheld's stock ParaLLEl-N64 setup freezes before the first frame when they
 * start (seen on the RG DS Plus), so everything here is plain CPU code.  The 256x192 RGBA5551 world is expanded to the 32-bit display with a 32K-entry lookup table
 * and stretched 4:5 in both directions (nearest); every 4th source row is written twice by copying the finished row.  Written through the CACHED alias, then
 * flushed once, because stores through the uncached display pointer cost ~60 cycles each. */
static U32 lut32[32768];
/* The display buffer is written through its CACHED alias (0x80...) and flushed once in h_present: a store through the
 * uncached display pointer (0xA0...) costs about 60 cycles, so the world expansion and every HUD pixel would be paid
 * for at RDRAM-store speed (the world blit already did this; the HUD did not). */
static U32 *cached_surf(void) { return (U32 *)(((unsigned)cur_surf->buffer & 0x1FFFFFFFu) | 0x80000000u); }
void h_world_blit(const void *px, int w, int h)
{
    static int init; if (!init) { for (int i = 0; i < 32768; i++) lut32[i] = TOPIX(RGB15((i >> 10) & 31, (i >> 5) & 31, i & 31)); init = 1; }
    U32 *dst = cached_surf();
    int prev = -1;
    for (int y = 0; y < 240; y++)
    {   int sy = y * 4 / 5; U32 *d = dst + y * 320;
        if (sy == prev) { const unsigned long long *q = (const unsigned long long *)(d - 320); unsigned long long *o = (unsigned long long *)d; for (int i = 0; i < 160; i++) o[i] = q[i]; continue; }
        prev = sy; const U32 *s32 = (const U32 *)((const U16 *)px + sy * w);
        for (int g = 0; g < 64; g++)
        {   U32 a = s32[2 * g], b = s32[2 * g + 1];
            U32 p0 = lut32[(a >> 17) & 0x7FFF], p1 = lut32[(a >> 1) & 0x7FFF], p2 = lut32[(b >> 17) & 0x7FFF], p3 = lut32[(b >> 1) & 0x7FFF];
            d[0] = p0; d[1] = p0; d[2] = p1; d[3] = p2; d[4] = p3; d += 5; }
    }
}
pix_t *h_frame(void)
{
#ifdef BM_SHOWFPS
    unsigned t0 = get_ticks(); cur_surf = display_get(); bm_prof[9] += get_ticks() - t0;
#else
    cur_surf = display_get();
#endif
    return (pix_t *)cached_surf();   /* the HUD draws through the cached alias too; h_present flushes before the flip */
}
void h_present(const pix_t *buf)
{
#ifdef BM_SHOWFPS
    fps_n++; { uint32_t now = get_ticks(); if (now - fps_t0 >= TICKS_PER_SECOND) { bm_fps = fps_n; fps_n = 0; fps_t0 = now; } }
#endif
#ifdef BM_SHOWFPS
    { char fb_[16]; itoa_(bm_fps, fb_); rect(150, 200, 170, 40, 0); txt(154, 202, fb_, RGB15(31, 31, 0), 2); { char hx[12]; itoa_((int)(((unsigned)cur_surf->buffer) >> 24), hx); txt(154, 228, hx, RGB15(0, 31, 31), 1); }
      { static unsigned cal; static int calc; if (!calc) { calc = 1; volatile unsigned acc = 0; unsigned t0 = get_ticks(); for (unsigned i = 0; i < 100000; i++) acc += i; cal = (get_ticks() - t0); } itoa_(cal, fb_); txt(200, 228, fb_, RGB15(31, 0, 31), 1); }
      { static unsigned fc; fc++; char t_[16]; itoa_(bm_snd_t / fc / 469, t_); txt(154, 176, t_, RGB15(31, 15, 0), 1); itoa_(bm_seq_t / fc / 469, t_); txt(200, 176, t_, RGB15(0, 31, 0), 1); itoa_(bm_polls * 10 / fc, t_); txt(250, 176, t_, RGB15(31, 31, 0), 1); }
      bm_pn++; if (bm_pn >= 8) { for (int i = 0; i < 10; i++) { bm_shown[i] = bm_prof[i] / 8 / 46875; bm_prof[i] = 0; } bm_pn = 0; }
      for (int i = 0; i < 10; i++) { itoa_(bm_shown[i], fb_); txt(190 + (i % 5) * 26, 202 + (i / 5) * 14, fb_, RGB15(31, 31, 31), 1); } }
#endif
    (void)buf;      /* the whole frame was written through the cached alias: one flush, then the flip */
    data_cache_hit_writeback_invalidate(cached_surf(), 320 * 240 * 4);
    display_show(cur_surf); snd_fill();
}
int main(void)
{
    debug_init_isviewer(); debug_init_usblog();
    dfs_init(DFS_DEFAULT_LOCATION);
    display_init(RESOLUTION_320x240, DEPTH_32_BPP, 2, GAMMA_NONE, FILTERS_DISABLED);
    joypad_init(); snd_init();
    notareal_splash_cpu();          /* every Notareal ROM opens on the logo */
    last_tick = get_ticks();
    store_run();
    return 0;
}
