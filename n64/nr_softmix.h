/* nr_softmix.h - NOTAREAL CPU sound engine for N64 games (no RSP, no libdragon mixer): runs on the stock ParaLLEl core / RG DS Plus and every emulator.
 * Include AFTER the generated song header (MEv/MInst/SongDef/MINST/SONGS/NINST/MUS_NCH) and <libdragon.h>.  Instruments are 44-byte-header PCM16 mono WAVs
 * in the ROM filesystem (rom:/mus_<name>.wav, 16 kHz) built by the game's tools/gen_*_music.py.
 *   nrm_init()                    audio_init + load every instrument
 *   nrm_fill()                    call ONCE per video frame: tops up the AI buffers (the sequencer counts samples, so tempo is frame-rate independent)
 *   nrm_song(id) / nrm_song(-1)   switch song at the next 16th-note step / silence
 *   nrm_musvol(0..256)            music master level (duck it under sfx / engine)
 *   nrm_sfx(inst, ratio, vol)     one-shot (vol 0..256, ratio = pitch multiplier), 8 voices, oldest is stolen
 *   nrm_loop(ch, inst, ratio, vol)  4 persistent looped voices (engine, skid, dirt ...): call every frame; vol 0 fades the voice out; pitch follows `ratio`
 * Why: libdragon's mixer.o carries EMUX profiling opcodes and needs LLE RSP; the handheld core hangs before the logo.  See kit/nrknowledge.js n64-cpu-software-mixer. */
#ifndef NR_SOFTMIX_H
#define NR_SOFTMIX_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifndef MUS_RATE
#define MUS_RATE 22050
#endif
#define NRM_SFX 8
#define NRM_LOOPS 4
typedef struct { const short *d; unsigned len, pos, inc; int vl, vr, tl, tr; unsigned char loop, on; } NrmVoice;
typedef struct { const short *d; unsigned len, pos, inc; int v; unsigned age; unsigned char on; } NrmSfx;
typedef struct { const short *d; unsigned len, pos, inc; int v, tv; short inst; } NrmLoop;
static NrmVoice nrm_vc[MUS_NCH]; static NrmSfx nrm_sx[NRM_SFX]; static NrmLoop nrm_lp[NRM_LOOPS];
static short *nrm_pcm[NINST]; static unsigned nrm_plen[NINST];
static volatile int nrm_want = -1; static int nrm_cur = -1, nrm_ev, nrm_step, nrm_acc, nrm_left, nrm_mv = 256, nrm_ok; static unsigned nrm_clock;
static int nrm_sv = 256;
static void nrm_sfxvol(int v) { nrm_sv = v < 0 ? 0 : v > 512 ? 512 : v; }   /* sfx + engine master (256 = 100%) */
static void nrm_musvol(int v) { nrm_mv = v < 0 ? 0 : v > 256 ? 256 : v; }
static void nrm_song(int id) { nrm_want = id; }
static float nrm_hz(int note) {
    static const float SEMI[12] = { 1.0f, 1.059463f, 1.122462f, 1.189207f, 1.259921f, 1.334840f, 1.414214f, 1.498307f, 1.587401f, 1.681793f, 1.781797f, 1.887749f };
    int d = note - 69, oct = d >= 0 ? d / 12 : -((11 - d) / 12), sm = d - oct * 12; float hz = 440.0f * SEMI[sm]; while (oct > 0) { hz *= 2; oct--; } while (oct < 0) { hz *= 0.5f; oct++; } return hz; }
static void nrm_step_events(void) {
    if (nrm_want != nrm_cur) { for (int c = 0; c < MUS_NCH; c++) nrm_vc[c].on = 0; nrm_cur = nrm_want; nrm_ev = 0; nrm_step = 0; }
    if (nrm_cur < 0) { nrm_left = 800; return; }
    const SongDef *sd = &SONGS[nrm_cur];
    while (nrm_ev < sd->n && sd->ev[nrm_ev].step <= nrm_step) {
        const MEv *e = &sd->ev[nrm_ev++]; NrmVoice *v = &nrm_vc[e->ch];
        if (e->inst == 255) { v->tl = v->tr = 0; continue; }
        const MInst *mi = &MINST[e->inst]; if (!nrm_pcm[e->inst]) continue;
        float vol = (e->vel / 127.0f) * mi->gain * 0.5f * 0.55f * 256.0f * 0.75f, ratio = 1.0f, pan = mi->pan, lg, rg;
        if (mi->root_hz > 1.0f) { ratio = nrm_hz(e->note) / mi->root_hz; if (ratio > 4.7f) ratio = 4.7f; }
        lg = 2.0f * (1.0f - pan); rg = 2.0f * pan; if (lg > 1.4f) lg = 1.4f; if (rg > 1.4f) rg = 1.4f;     /* equal at pan 0.5 (the first Store 64 mixer had 0.75/1.25 here) */
        v->d = nrm_pcm[e->inst]; v->len = nrm_plen[e->inst]; v->pos = 0; v->inc = (unsigned)(ratio * 16000.0f / MUS_RATE * 65536.0f); v->loop = mi->loop;
        v->tl = (int)(vol * lg); v->tr = (int)(vol * rg);
        if (mi->loop) v->vl = v->vr = 0; else { v->vl = v->tl; v->vr = v->tr; }
        v->on = 1; }
    nrm_step++; if (nrm_step >= sd->steps) { nrm_step = 0; nrm_ev = 0; }
    nrm_acc += MUS_RATE * 15 % sd->bpm; int n = MUS_RATE * 15 / sd->bpm; if (nrm_acc >= sd->bpm) { nrm_acc -= sd->bpm; n++; }
    nrm_left = n;
}
static void nrm_sfx(int inst, float ratio, int vol) {
    if (!nrm_ok || inst < 0 || inst >= NINST || !nrm_pcm[inst]) return;
    int k = 0; unsigned best = 0; for (int i = 0; i < NRM_SFX; i++) { if (!nrm_sx[i].on) { k = i; best = ~0u; break; } unsigned a = nrm_clock - nrm_sx[i].age; if (a >= best) { best = a; k = i; } }
    NrmSfx *s = &nrm_sx[k]; if (ratio > 4.7f) ratio = 4.7f; if (ratio < 0.2f) ratio = 0.2f;
    s->d = nrm_pcm[inst]; s->len = nrm_plen[inst]; s->pos = 0; s->inc = (unsigned)(ratio * 16000.0f / MUS_RATE * 65536.0f); s->v = vol * nrm_sv >> 8; s->age = nrm_clock++; s->on = 1; }
static void nrm_loop(int ch, int inst, float ratio, int vol) {
    if (!nrm_ok || ch < 0 || ch >= NRM_LOOPS || inst < 0 || inst >= NINST || !nrm_pcm[inst]) return;
    NrmLoop *l = &nrm_lp[ch]; if (l->inst != inst + 1 && vol > 0) { l->inst = (short)(inst + 1); l->d = nrm_pcm[inst]; l->len = nrm_plen[inst]; l->pos = 0; l->v = 0; }
    if (ratio > 4.7f) ratio = 4.7f; if (ratio < 0.2f) ratio = 0.2f; l->inc = (unsigned)(ratio * 16000.0f / MUS_RATE * 65536.0f); l->tv = vol < 0 ? 0 : vol * nrm_sv >> 8; }
static void nrm_blocks(short *out, size_t n) {
    size_t done = 0;
    while (done < n) {
        if (nrm_left <= 0) nrm_step_events();
        int cn = (int)(n - done); if (cn > nrm_left) cn = nrm_left; if (cn > 64) cn = 64;
        for (int c = 0; c < MUS_NCH; c++) { NrmVoice *v = &nrm_vc[c]; if (!v->on) continue; v->vl += (v->tl - v->vl) >> 2; v->vr += (v->tr - v->vr) >> 2; if (v->tl == 0 && v->tr == 0 && v->vl < 2 && v->vr < 2) v->on = 0; }
        for (int c = 0; c < NRM_LOOPS; c++) { NrmLoop *l = &nrm_lp[c]; if (!l->d) continue; l->v += (l->tv - l->v) >> 2; if (l->tv == 0 && l->v < 2) { l->v = 0; l->d = 0; l->inst = 0; } }
        for (int i = 0; i < cn; i++) {
            int ml = 0, mr = 0, sl = 0;
            for (int c = 0; c < MUS_NCH; c++) { NrmVoice *v = &nrm_vc[c]; if (!v->on) continue; unsigned ix = v->pos >> 16;
                if (ix >= v->len) { if (v->loop) { v->pos -= v->len << 16; ix = v->pos >> 16; if (ix >= v->len) { v->on = 0; continue; } } else { v->on = 0; continue; } }
                int s = v->d[ix]; ml += s * v->vl; mr += s * v->vr; v->pos += v->inc; }
            ml = (ml >> 8) * nrm_mv >> 8; mr = (mr >> 8) * nrm_mv >> 8;
            for (int c = 0; c < NRM_SFX; c++) { NrmSfx *s = &nrm_sx[c]; if (!s->on) continue; unsigned ix = s->pos >> 16; if (ix >= s->len) { s->on = 0; continue; } sl += s->d[ix] * s->v >> 8; s->pos += s->inc; }
            for (int c = 0; c < NRM_LOOPS; c++) { NrmLoop *l = &nrm_lp[c]; if (!l->d) continue; unsigned ix = l->pos >> 16; if (ix >= l->len) { l->pos -= l->len << 16; ix = l->pos >> 16; if (ix >= l->len) { l->pos = 0; ix = 0; } } sl += l->d[ix] * l->v >> 8; l->pos += l->inc; }
            int l_ = ml + sl, r_ = mr + sl;
            if (l_ > 32767) l_ = 32767; else if (l_ < -32768) l_ = -32768; if (r_ > 32767) r_ = 32767; else if (r_ < -32768) r_ = -32768;
            out[(done + i) * 2] = (short)l_; out[(done + i) * 2 + 1] = (short)r_; }
        done += (size_t)cn; nrm_left -= cn;
    }
}
static void nrm_load(int i) {
    char path[96]; const char *f = MINST[i].file; const char *b = strrchr(f, '/'); snprintf(path, sizeof path, "rom:/%s", b ? b + 1 : f);
    FILE *fp = fopen(path, "rb"); if (!fp) return; fseek(fp, 0, SEEK_END); long sz = ftell(fp); fseek(fp, 44, SEEK_SET); long bytes = sz - 44; if (bytes <= 0) { fclose(fp); return; }
    short *p = (short *)malloc((size_t)bytes); if (!p) { fclose(fp); return; } if (fread(p, 1, (size_t)bytes, fp) != (size_t)bytes) { free(p); fclose(fp); return; } fclose(fp);
    for (long k = 0; k < bytes / 2; k++) { unsigned char *q = (unsigned char *)&p[k]; p[k] = (short)(q[0] | (q[1] << 8)); }
    nrm_pcm[i] = p; nrm_plen[i] = (unsigned)(bytes / 2); }
static void nrm_init(void) { audio_init(MUS_RATE, 6); for (int i = 0; i < NINST; i++) nrm_load(i); nrm_ok = 1; }
static void nrm_fill(void) { int guard = 8; while (guard-- > 0 && audio_can_write()) { short *b = audio_write_begin(); nrm_blocks(b, (size_t)audio_get_buffer_length()); audio_write_end(); } }
#endif
