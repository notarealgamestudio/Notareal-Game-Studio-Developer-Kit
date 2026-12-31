// Host renderer and mix check for the North Memphis 3D world soundtrack (ds/engine/northmemphis/source/phonk.c).
// This includes the real engine source with the DS sound calls replaced by a small 16-channel software mixer,
// so the WAV it writes uses the same bank, tape pass, Crypt Keys hooks, cowbell echoes, 808 slides and 32-bar
// arrangement that the ROM plays. The mixer is an approximation of the DS hardware (8-bit PCM, timer-rate
// playback, channel volume out of 128, equal-power pan, final 16-bit clip).
//
// Build: gcc -O2 -Wall -Wextra -I ds/tests -DPHONK_HOST -o /tmp/phonk_render ds/tests/phonk_render.c -lm
// Usage: /tmp/phonk_render <song 0..4> [frames (0 = one full loop + tail)] <out.wav>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <math.h>
#include "phonk_host_shim.h"
#include "../engine/northmemphis/source/keys.h"
#include "../engine/northmemphis/source/phonk.c"

static int8_t kw[20][128];                              // the Crypt Keys cycles (keys_build)
static double master = 1.0;

typedef struct { const int8_t *d; int len, vol, pan, loop, on; double pos, step; } Ch;
static Ch chs[16];
static long trig[16], kstate[16];
static double ch_peak[16], ch_sq[16];
static long out_n, clip_l, clip_r;
static double peak_l, peak_r, sq_l, sq_r;
static double samp_acc = 0;
static int16_t *pcm;
static long pcm_cap, pcm_n;

static double rate_step(int hz)
{
    if (hz < 1) hz = 1;
    int32_t num = -(33513982 >> 1) - ((hz + 1) >> 1);
    uint16_t t = (uint16_t)(int16_t)(num / hz);          // same timer word as snd.c snd_t()
    double real = 16756991.0 / (double)(65536 - (int)t);
    return real / 22050.0;
}

void snd_sample_ch(int ch, const void *data, u32 bytes, int fmt, int hz, int vol, int pan, int loop)
{
    if (ch < 0 || ch > 15) return;
    Ch *x = &chs[ch];
    x->d = data; x->len = (int)bytes; x->pos = 0; x->step = rate_step(hz);
    x->vol = vol < 0 ? 0 : vol > 127 ? 127 : vol;
    x->pan = pan < 0 ? 0 : pan > 127 ? 127 : pan;
    x->loop = loop; x->on = 1; trig[ch]++;
    if (fmt) fprintf(stderr, "unexpected sample format %d on ch %d\n", fmt, ch);
}
void snd_stop(int ch) { if (ch >= 0 && ch < 16) chs[ch].on = 0; }
void snd_pitch(int ch, int hz) { if (ch >= 0 && ch < 16) { chs[ch].step = rate_step(hz); kstate[ch]++; } }
void snd_vol(int ch, int vol) { if (ch >= 0 && ch < 16) chs[ch].vol = vol; }
void snd_master(int vol) { master = vol / 127.0; }
void studio_boot(void) { }
const int8_t *studio_key(int i) { return kw[i < 0 ? 0 : i % 20]; }
int studio_note_hz(int midi)
{
    int s = midi - 60, oct = 0;
    while (s >= 12) { s -= 12; oct++; }
    while (s < 0) { s += 12; oct--; }
    int hz = (33489 * SY_SEMI_Q8[s]) >> 8;
    return oct >= 0 ? hz << oct : hz >> -oct;
}
void studio_radio_start(void) { }
void studio_radio_stop(void) { }
void studio_radio_tick(void) { }

static void put_pcm(int16_t l, int16_t r)
{
    if (pcm_n + 2 > pcm_cap) {
        pcm_cap = pcm_cap ? pcm_cap * 2 : 1 << 20;
        pcm = (int16_t *)realloc(pcm, pcm_cap * sizeof(int16_t));
        if (!pcm) { fprintf(stderr, "out of memory\n"); exit(2); }
    }
    pcm[pcm_n++] = l; pcm[pcm_n++] = r;
}

static void render_samples(int n)
{
    for (int k = 0; k < n; k++) {
        double l = 0, r = 0;
        for (int i = 0; i < 16; i++) {
            Ch *x = &chs[i];
            if (!x->on) continue;
            int p = (int)x->pos;
            if (p >= x->len) {
                if (x->loop) { x->pos -= x->len; p = (int)x->pos; if (p >= x->len) p = 0; }
                else { x->on = 0; continue; }
            }
            double s = (x->d[p] / 128.0) * (x->vol / 128.0) * master;
            double pn = x->pan / 127.0;
            double cl = s * cos(pn * 1.5707963), cr = s * sin(pn * 1.5707963);
            double a = fabs(cl) > fabs(cr) ? fabs(cl) : fabs(cr);
            if (a > ch_peak[i]) ch_peak[i] = a;
            ch_sq[i] += cl * cl + cr * cr;
            l += cl; r += cr;
            x->pos += x->step;
        }
        double al = fabs(l), ar = fabs(r);
        if (al > peak_l) peak_l = al;
        if (ar > peak_r) peak_r = ar;
        sq_l += l * l; sq_r += r * r;
        if (l > 1.0) { l = 1.0; clip_l++; } else if (l < -1.0) { l = -1.0; clip_l++; }
        if (r > 1.0) { r = 1.0; clip_r++; } else if (r < -1.0) { r = -1.0; clip_r++; }
        put_pcm((int16_t)lrint(l * 32767.0), (int16_t)lrint(r * 32767.0));
        out_n++;
    }
}

static void run_frames(long frames)
{
    for (long f = 0; f < frames; f++) {
        phonk_tick();
        samp_acc += 22050.0 / 60.0;
        int n = (int)samp_acc; samp_acc -= n;
        render_samples(n);
    }
}

static void write_wav(const char *path)
{
    FILE *f = fopen(path, "wb");
    if (!f) { perror(path); exit(2); }
    uint32_t data = (uint32_t)(pcm_n * 2), riff = 36 + data, sr = 22050;
    uint16_t fmt = 1, ch = 2, bits = 16, align = 4; uint32_t byterate = 22050 * 4;
    uint32_t fmtlen = 16;
    fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    fwrite(&fmtlen, 4, 1, f); fwrite(&fmt, 2, 1, f); fwrite(&ch, 2, 1, f); fwrite(&sr, 4, 1, f);
    fwrite(&byterate, 4, 1, f); fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
    fwrite(pcm, 2, (size_t)pcm_n, f);
    fclose(f);
}

static double db(double v) { return v > 0 ? 20.0 * log10(v) : -120.0; }

int main(int argc, char **argv)
{
    int song = argc > 1 ? atoi(argv[1]) : 1;
    const char *out = argc > 3 ? argv[3] : "/tmp/phonk_preview.wav";
    if (song < 0 || song >= PH_NSONG) { fprintf(stderr, "song must be 0..%d\n", PH_NSONG - 1); return 2; }
    const PhSong *s = &PH_SONGS[song];
    long loop_frames = (long)PH_BARS * 2 * 4 * 3600 / s->bpm;      // blocks of 2 bars, 4 beats, 60 fps
    long frames = argc > 2 ? atol(argv[2]) : 0;
    if (frames <= 0) frames = loop_frames + 90;

    sy_init(); keys_build(kw);
    bgm_start(song);
    run_frames(frames);
    write_wav(out);

    double tl = sqrt(sq_l / (double)(out_n ? out_n : 1)), tr = sqrt(sq_r / (double)(out_n ? out_n : 1));
    printf("PHONK RENDER: song %d \"%s\" %u BPM swing %u trans %+d snr %+d, 32 bars (%ld frames loop, rendered %ld = %.1f s)\n",
           song, s->name, s->bpm, s->swing, s->trans, s->snr, loop_frames, frames, frames / 60.0);
    printf("  mix: peak L %.3f (%.1f dBFS) R %.3f (%.1f dBFS), RMS L %.1f dBFS R %.1f dBFS, clipped %ld L / %ld R of %ld (%.2f%%)\n",
           peak_l, db(peak_l), peak_r, db(peak_r), db(tl), db(tr), clip_l, clip_r, out_n, 100.0 * (clip_l + clip_r) / (double)(2 * (out_n ? out_n : 1)));
    static const char *const N[16] = { "k0 kick", "k1 snare", "k2 clap", "k3 chat", "k4 ohat", "k5 cow stab", "k6 rim",
                                       "k7 808 bass", "k8 keys hook", "k9 cowbell", "k10 echo", "k11 (sfx)", "k12 (sfx)",
                                       "k13 (sfx)", "k14 (sfx)", "k15 hiss" };
    for (int i = 0; i < 16; i++) {
        if (!trig[i] && !kstate[i]) continue;
        double rms = sqrt(ch_sq[i] / 2.0 / (double)(out_n ? out_n : 1));
        printf("  ch %2d %-12s triggers %5ld  timers %4ld  peak %.3f (%.1f dB)  rms %.1f dB\n",
               i, N[i], trig[i], kstate[i], ch_peak[i], db(ch_peak[i]), db(rms));
    }
    if (out_n != frames * 367 + frames / 2 && out_n != (long)(frames * 367.5)) { /* sample budget is 367.5 per frame */ }
    free(pcm);
    return 0;
}
