/* Render one frame of a wrestling match on the host to a PPM, so a change to the arena, the crowd lighting, the
 * figure detail or the HUD can be looked at without a N64 or an emulator.
 *
 *   cc -std=gnu99 -O2 -I ds/tests/host -I ds/engine/wrestling64/source -I n64 -Dmain=wr64_real_main \
 *      ds/tests/wr64_shot.c ds/engine/wrestling64/source/match.c ds/engine/wrestling64/source/fig.c \
 *      ds/engine/wrestling64/source/assets.c ds/engine/wrestling64/source/nrg_data.c -lm -o /tmp/wr64_shot
 *   /tmp/wr64_shot out.ppm [match type] [frames to run first]
 *
 * The same file builds against an older source tree (point -I and the main.c include at it) to produce a
 * before/after pair. */
#include "libdragon.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

joypad_buttons_t host_held, host_pressed;
joypad_inputs_t host_inputs;
static uint32_t fake_ms;
uint32_t get_ticks_ms(void) { return fake_ms; }

#define main wr64_real_main
#include "../engine/wrestling64/source/main.c"
#undef main

void notareal_splash_cpu(void) {}
int akim_start(const unsigned char *bank, unsigned len, const char *id) { (void)bank; (void)len; (void)id; return -1; }
void akim_stop(void) {}
int akim_playing(void) { return 0; }
const char *akim_last_error(void) { return "shot"; }
void akim_tick(void) {}
void akim_render(short *stereo, int frames, int rate) { (void)stereo; (void)frames; (void)rate; }
const char *akim_song_id(void) { return "MENU"; }
int akim_song_bpm(void) { return 0; }

int main(int argc, char **argv) {
    const char *out = argc > 1 ? argv[1] : "/tmp/wr64_frame.ppm";
    int type = argc > 2 ? atoi(argv[2]) : WR_SINGLES;
    int warm = argc > 3 ? atoi(argv[3]) : 120;

    display_init(RESOLUTION_320x240, DEPTH_32_BPP, 2, GAMMA_NONE, FILTERS_DISABLED);
    load_game_data();
    fig_tex_hook = fig_emit_tex; fig_gou_hook = fig_emit_gou;
    G.p1 = 0; G.p2 = 1; G.type = type; G.difficulty = 1; G.minutes = 5; G.arena = 0;
    G.story = 0; G.mode = M_MATCH;
    start_match();
    G.m.f[0].human = 0; G.m.f[1].human = 0;
    for (int i = 0; i < warm; i++) { WrInput in; memset(&in, 0, sizeof in); fake_ms += 16; wr_step(&G.m, &in, 1); }
    /* let the wrestlers settle a little apart so both are on screen and mid-animation */
    G.m.f[0].x = -0.8f; G.m.f[1].x = 0.9f; G.m.f[0].z = 0.4f; G.m.f[1].z = -0.3f;
    draw_match_scene(); hud();
    FILE *f = fopen(out, "wb");
    if (!f) { perror(out); return 1; }
    fprintf(f, "P6\n%d %d\n255\n", SW, SH);
    for (int i = 0; i < SW * SH; i++) { unsigned short c = fb[i]; fputc((c & 31) * 255 / 31, f); fputc(((c >> 5) & 31) * 255 / 31, f); fputc(((c >> 10) & 31) * 255 / 31, f); }
    fclose(f);
    printf("wrote %s (%d x %d)\n", out, SW, SH);
    return 0;
}
