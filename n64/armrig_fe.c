/* Minimal headless libretro frontend for running ARM64 cores under qemu (NOTAREAL test rig). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <dlfcn.h>
#include "libretro.h"
static const char *opt_keys[32], *opt_vals[32]; static int nopts;
static const void *last_frame; static unsigned fw, fh; static size_t fpitch; static long frames_with_data;
static unsigned char *fbcopy;
/* Cores pick their own pixel format (0RGB1555, RGB565 or XRGB8888). We keep the frame as XRGB8888 whatever they
   ask for, so the dumped frame is always 4 bytes per pixel: the ARM rig and every console harness read it. */
static enum retro_pixel_format pxfmt = RETRO_PIXEL_FORMAT_0RGB1555;
static void logcb(enum retro_log_level l, const char *fmt, ...) { va_list ap; va_start(ap, fmt); fprintf(stderr, "core[%d]: ", l); vfprintf(stderr, fmt, ap); va_end(ap); }
static bool env(unsigned cmd, void *data) {
  switch (cmd) {
  case RETRO_ENVIRONMENT_GET_VARIABLE: { struct retro_variable *v = data;
      for (int i = 0; i < nopts; i++) if (!strcmp(v->key, opt_keys[i])) { v->value = opt_vals[i]; return true; }
      return false; }
  case RETRO_ENVIRONMENT_GET_LOG_INTERFACE: ((struct retro_log_callback*)data)->log = logcb; return true;
  case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: pxfmt = *(const enum retro_pixel_format*)data; return true;
  case RETRO_ENVIRONMENT_GET_CAN_DUPE: *(bool*)data = true; return true;
  case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY: case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY: *(const char**)data = "/tmp"; return true;
  case RETRO_ENVIRONMENT_GET_VARIABLE_UPDATE: *(bool*)data = false; return true;
  default: return false; }
}
static void video(const void *d, unsigned w, unsigned h, size_t p) {
  if (!d || d == RETRO_HW_FRAME_BUFFER_VALID) return;
  frames_with_data++; fw = w; fh = h; fpitch = (size_t)w * 4;
  fbcopy = realloc(fbcopy, fpitch * h);
  /* trust the pitch the core reports for the width: some cores keep a different format than they announced */
  const int bpp4 = p >= (size_t)w * 4;
  for (unsigned y = 0; y < h; y++) {
    const unsigned char *s = (const unsigned char*)d + y * p;
    unsigned char *o = fbcopy + y * fpitch;
    for (unsigned x = 0; x < w; x++, o += 4) {
      unsigned r, g, b;
      if (bpp4) { const unsigned char *q = s + x * 4; b = q[0]; g = q[1]; r = q[2]; }
      else { unsigned v = ((const unsigned short*)s)[x];
        if (pxfmt == RETRO_PIXEL_FORMAT_RGB565) { r = ((v >> 11) & 31) * 255 / 31; g = ((v >> 5) & 63) * 255 / 63; b = (v & 31) * 255 / 31; }
        else { r = ((v >> 10) & 31) * 255 / 31; g = ((v >> 5) & 31) * 255 / 31; b = (v & 31) * 255 / 31; } }
      o[0] = b; o[1] = g; o[2] = r; o[3] = 0;
    }
  }
}
/* AUDIOOUT=<file.wav> writes the core's sound (interleaved stereo 16-bit at the core's sample rate) to a WAV file. */
static long aud_n, aud_nz; static int cur_frame; static FILE *afile; static const char *apath; static unsigned long abytes, arate = 44100;
static void wav_le32(unsigned char *p, unsigned long v) { p[0] = v & 255; p[1] = (v >> 8) & 255; p[2] = (v >> 16) & 255; p[3] = (v >> 24) & 255; }
static void wav_head(FILE *f, unsigned long data) {
  unsigned char h[44] = {0}; memcpy(h, "RIFF", 4); wav_le32(h + 4, 36 + data); memcpy(h + 8, "WAVEfmt ", 8); wav_le32(h + 16, 16);
  h[20] = 1; h[22] = 2; wav_le32(h + 24, arate); wav_le32(h + 28, arate * 4); h[32] = 4; h[34] = 16; memcpy(h + 36, "data", 4); wav_le32(h + 40, data);
  fwrite(h, 1, 44, f);
}
static void wav_close(void) {
  if (!afile) return;
  fseek(afile, 0, SEEK_SET); wav_head(afile, abytes); fclose(afile); afile = 0;
  fprintf(stderr, "FE: audio written to %s (%lu bytes, %lu Hz)\n", apath, abytes, arate);
}
static void wav_open(void) {
  const char *p = getenv("AUDIOOUT"); if (!p || !*p || !(afile = fopen(p, "wb"))) return;
  apath = p; wav_head(afile, 0); atexit(wav_close);
}
static void audio(int16_t l, int16_t r) { aud_n++; if (l) aud_nz++; if (afile) { int16_t b[2] = {l, r}; fwrite(b, 2, 2, afile); abytes += 4; } }
static size_t audio_batch(const int16_t *d, size_t n) { for (size_t i = 0; i < n; i++) { aud_n++; if (d[i*2]) aud_nz++; } if (afile && n) { fwrite(d, 4, n, afile); abytes += (unsigned long)n * 4; } return n; }
static void poll(void) {}
/* NRINPUT="from-to:BTN+BTN,..." BTN in B Y SELECT START UP DOWN LEFT RIGHT A X L R Z CUP CDOWN CLEFT CRIGHT */
static int held(const char *want) {
  const char *sc = getenv("NRINPUT"); char buf[2048];
  if (!sc) return 0;
  strncpy(buf, sc, 2047); buf[2047] = 0;
  for (char *tok = strtok(buf, ","); tok; tok = strtok(NULL, ",")) {
    int a, b; char btns[256]; if (sscanf(tok, "%d-%d:%255s", &a, &b, btns) != 3) continue;
    if (cur_frame < a || cur_frame > b) continue;
    char *save; for (char *n = strtok_r(btns, "+", &save); n; n = strtok_r(NULL, "+", &save)) if (!strcmp(n, want)) return 1;
  }
  return 0;
}
static int16_t input(unsigned port, unsigned dev, unsigned idx, unsigned id) {
  static const char *pad[] = {"B","Y","SELECT","START","UP","DOWN","LEFT","RIGHT","A","X","L","R","Z"};
  if (port) return 0;
  if (dev == RETRO_DEVICE_JOYPAD && id < 13) return held(pad[id]) ? 1 : 0;
  if (dev == RETRO_DEVICE_ANALOG && idx == 1) {          /* N64 C buttons live on the right stick */
    if (id == RETRO_DEVICE_ID_ANALOG_X) return (int16_t)((held("CRIGHT") ? 0x7fff : 0) - (held("CLEFT") ? 0x7fff : 0));
    if (id == RETRO_DEVICE_ID_ANALOG_Y) return (int16_t)((held("CUP") ? 0x7fff : 0) - (held("CDOWN") ? 0x7fff : 0));
  }
  return 0;
}
int main(int argc, char **argv) {
  if (argc < 4) { fprintf(stderr, "usage: fe core.so rom frames [key=val...]\n"); return 2; }
  for (int i = 4; i < argc && nopts < 32; i++) { char *e = strchr(argv[i], '='); if (!e) continue; *e = 0; opt_keys[nopts] = argv[i]; opt_vals[nopts++] = e + 1; }
  void *h = dlopen(argv[1], RTLD_NOW); if (!h) { fprintf(stderr, "dlopen: %s\n", dlerror()); return 3; }
#define S(n) typeof(&n) p_##n = dlsym(h, #n)
  S(retro_set_environment); S(retro_set_video_refresh); S(retro_set_audio_sample); S(retro_set_audio_sample_batch);
  S(retro_set_input_poll); S(retro_set_input_state); S(retro_init); S(retro_load_game); S(retro_run); S(retro_get_memory_data); S(retro_get_memory_size);
  S(retro_get_system_av_info);
  p_retro_set_environment(env); p_retro_set_video_refresh(video); p_retro_set_audio_sample(audio);
  p_retro_set_audio_sample_batch(audio_batch); p_retro_set_input_poll(poll); p_retro_set_input_state(input);
  p_retro_init();
  FILE *f = fopen(argv[2], "rb"); if (!f) { fprintf(stderr, "cannot open %s\n", argv[2]); return 5; }
  fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
  void *rom = malloc(n); fread(rom, 1, n, f); fclose(f);
  struct retro_game_info gi = { argv[2], rom, (size_t)n, NULL };
  if (!p_retro_load_game(&gi)) { fprintf(stderr, "load failed\n"); return 4; }
  if (p_retro_get_system_av_info) { struct retro_system_av_info av; p_retro_get_system_av_info(&av); if (av.timing.sample_rate >= 8000) arate = (unsigned long)av.timing.sample_rate; }
  wav_open();
  int frames = atoi(argv[3]);
  for (int i = 0; i < frames; i++) { cur_frame = i; p_retro_run();
    if (getenv("SHOTS")) { char key[16]; snprintf(key, 16, ",%d,", i); char sl[1024]; snprintf(sl, 1024, ",%s,", getenv("SHOTS"));
      if (strstr(sl, key) && fbcopy) { char fn[1080]; snprintf(fn, 1080, "%s/shot_%05d.raw", getenv("SHOTDIR") ? getenv("SHOTDIR") : "/tmp", i); FILE *o = fopen(fn, "wb"); fwrite(&fw, 4, 1, o); fwrite(&fh, 4, 1, o); fwrite(&fpitch, 8, 1, o); fwrite(fbcopy, fpitch, fh, o); fclose(o); } } }
  { void *m = p_retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM); size_t ms = p_retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM);
    if (m) { FILE *o = fopen(getenv("RAMOUT") ? getenv("RAMOUT") : "/tmp/arm_ram.bin", "wb"); fwrite(m, 1, ms, o); fclose(o); } }
  wav_close();
  fprintf(stderr, "FE: ran %d frames, %ld with picture, audio %ld samples (%ld nonzero)\n", frames, frames_with_data, aud_n, aud_nz);
  if (fbcopy) { char fn[1080]; snprintf(fn, 1080, "%s/arm_frame.raw", getenv("SHOTDIR") ? getenv("SHOTDIR") : "/tmp"); FILE *o = fopen(fn, "wb"); fwrite(&fw, 4, 1, o); fwrite(&fh, 4, 1, o); fwrite(&fpitch, 8, 1, o); fwrite(fbcopy, fpitch, fh, o); fclose(o); }
  return 0;
}
