/* Host frame-time benchmark for the N64 wrestling front end (engine/wrestling64/source/main.c).
 *
 * Build (from the repo root; no N64 toolchain needed, libdragon is stubbed in ds/tests/hoststub):
 *   cc -std=gnu99 -O2 -I ds/tests/host -I ds/engine/wrestling64/source -I n64 \
 *      -Dmain=wr64_real_main ds/tests/wr64_frame_bench.c \
 *      ds/engine/wrestling64/source/match.c ds/engine/wrestling64/source/fig.c \
 *      ds/engine/wrestling64/source/assets.c ds/engine/wrestling64/source/nrg_data.c \
 *      -lm -o /tmp/wr64_frame_bench && /tmp/wr64_frame_bench
 *
 * It includes main.c itself (so the real static draw/HUD/present code is timed, not a copy) and plays a
 * CPU-vs-CPU singles match for N frames, timing each stage. Read the numbers as ratios and as counts of
 * work done (framebuffer passes, crowd recomposes, polygons), not as N64 milliseconds: the host is a
 * different CPU and there is no RDRAM latency, RDP or display here. */
#include "libdragon.h"   /* the stub first, so the definitions below match the engine's types */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <math.h>

joypad_buttons_t host_held, host_pressed;
joypad_inputs_t host_inputs;
static uint32_t fake_ms;
uint32_t get_ticks_ms(void) { return fake_ms; }

#define main wr64_real_main
#include "../engine/wrestling64/source/main.c"
#undef main

/* stubs for the pieces the ROM links from the kit */
void notareal_splash_cpu(void) {}
int akim_start(const unsigned char *bank, unsigned len, const char *id) { (void)bank; (void)len; (void)id; return -1; }
void akim_stop(void) {}
int akim_playing(void) { return 0; }
const char *akim_last_error(void) { return "bench"; }
void akim_tick(void) {}
void akim_render(short *stereo, int frames, int rate) { (void)stereo; (void)frames; (void)rate; }
const char *akim_song_id(void) { return "MENU"; }
int akim_song_bpm(void) { return 0; }


static double now_ms(void) {
    struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000.0 + t.tv_nsec / 1e6;
}

int main(int argc, char **argv) {
    int frames = argc > 1 ? atoi(argv[1]) : 240;
    int type = argc > 2 ? atoi(argv[2]) : WR_SINGLES;
    double t_sim = 0, t_scene = 0, t_hud = 0, t_present = 0, t_audio = 0;
    double worst = 0;

    display_init(RESOLUTION_320x240, DEPTH_32_BPP, 2, GAMMA_NONE, FILTERS_DISABLED);
    load_game_data();
    fig_tex_hook = fig_emit_tex; fig_gou_hook = fig_emit_gou;
    G.p1 = 0; G.p2 = 1; G.type = type; G.difficulty = 1; G.minutes = 5; G.arena = 0;
    G.story = 0; G.mode = M_MATCH;
    start_match();
    G.m.f[0].human = 0;                      /* both sides on the AI: a normal match, nobody idle */
    G.m.f[1].human = 0;

    /* one untimed warm-up frame so the arena caches and LUT are built */
    draw_match_scene(); hud(); nr_present32_bgr555_lut(fb);

    unsigned rebuild0 = wr64_stat_rebuild, crowd0 = wr64_stat_crowd, pass0 = wr64_stat_passes;
    unsigned long bytes0 = wr64_stat_bytes;

    double t_rebuild = 0, t_cached = 0; int n_rebuild = 0, n_cached = 0;
    for (int i = 0; i < frames; i++) {
        WrInput in; memset(&in, 0, sizeof in);
        unsigned rb0 = wr64_stat_rebuild;
        double a = now_ms();
        fake_ms += 16;
        wr_step(&G.m, &in, 1);
        double b = now_ms();
        draw_match_scene();
        double c = now_ms();
        hud();
        double d = now_ms();
        nr_present32_bgr555_lut(fb);
        double e = now_ms();
        snd_fill();
        double f = now_ms();
        t_sim += b - a; t_scene += c - b; t_hud += d - c; t_present += e - d; t_audio += f - e;
        if (wr64_stat_rebuild != rb0) { t_rebuild += c - b; n_rebuild++; } else { t_cached += c - b; n_cached++; }
        if (f - a > worst) worst = f - a;
    }
    printf("scene split: rebuild frame %.3f ms (%d of %d)  cached frame %.3f ms (%d)\n",
           n_rebuild ? t_rebuild / n_rebuild : 0.0, n_rebuild, frames, n_cached ? t_cached / n_cached : 0.0, n_cached);

    if (getenv("WR64_STAGES")) {   /* time each drawing stage on its own, at a match camera */
        const int N = 60;
        for (int k = 0; k < N; k++) { memset(fb, 0, sizeof fb); camx = 0.6f; camy = 4.2f; camz = 8.4f; cyaw = 0; cpit = -0.27f; camera_basis(); }
        double s0, s1;
        s0 = now_ms(); for (int k = 0; k < N; k++) draw_arena_static(); s1 = now_ms(); printf("stage arena_static  %7.3f ms\n", (s1 - s0) / N);
        s0 = now_ms(); for (int k = 0; k < N; k++) draw_fans(); s1 = now_ms(); printf("stage fans          %7.3f ms\n", (s1 - s0) / N);
        s0 = now_ms(); for (int k = 0; k < N; k++) draw_ring(); s1 = now_ms(); printf("stage ring          %7.3f ms\n", (s1 - s0) / N);
        s0 = now_ms(); for (int k = 0; k < N; k++) draw_barricade(); s1 = now_ms(); printf("stage barricade     %7.3f ms\n", (s1 - s0) / N);
        s0 = now_ms(); for (int k = 0; k < N; k++) draw_wrestlers(); s1 = now_ms(); printf("stage wrestlers     %7.3f ms  (%d figures)\n", (s1 - s0) / N, G.m.n);
        s0 = now_ms(); for (int k = 0; k < N; k++) hud(); s1 = now_ms(); printf("stage hud           %7.3f ms\n", (s1 - s0) / N);
    }

    /* The timestep check needs the fixed-timestep code (sim_ticks); a source tree from before that change is
     * benchmarked with -DWR64_NO_TIMESTEP so the same file still measures the old draw path for a before/after. */
#ifndef WR64_NO_TIMESTEP
    {   /* fixed-timestep check: whatever the frame rate, the core must get 60 ticks a second */
        static const int DELTA[3] = { 16, 33, 50 };
        int bad = 0;
        for (int k = 0; k < 3; k++) {
            start_match(); sim_ms = 0; sim_t10 = 0; fake_ms = 1000;
            int ticks = 0;
            for (int f = 0; f < 60; f++) { fake_ms += DELTA[k]; ticks += sim_ticks(); }
            int want = (int)(60.0 * DELTA[k] / (1000.0 / 60.0) + 0.5);   /* ticks a 60 Hz core owes for 60 frames */
            printf("timestep: %2d ms frames -> %d ticks in 60 frames (60 Hz wants %d)\n", DELTA[k], ticks, want);
            if (ticks < want - 4 || ticks > want + 4) bad = 1;
        }
        if (bad) { printf("FAIL: the simulation does not hold 60 ticks a second\n"); return 1; }
    }
#endif

    printf("frames %d  match type %d\n", frames, type);
    printf("sim     %7.3f ms/frame\n", t_sim / frames);
    printf("scene   %7.3f ms/frame\n", t_scene / frames);
    printf("hud     %7.3f ms/frame\n", t_hud / frames);
    printf("present %7.3f ms/frame  (16-bit -> 32-bit + cache writeback)\n", t_present / frames);
    printf("audio   %7.3f ms/frame\n", t_audio / frames);
    printf("TOTAL   %7.3f ms/frame  (worst %.3f)\n", (t_sim + t_scene + t_hud + t_present + t_audio) / frames, worst);
    printf("arena rebuilds %u  crowd recomposes %u of %d frames  framebuffer passes %u  bytes copied %lu\n",
           wr64_stat_rebuild - rebuild0, wr64_stat_crowd - crowd0, frames,
           wr64_stat_passes - pass0, wr64_stat_bytes - bytes0);
    printf("figures drawn %u\n", wr64_stat_figs);
    return 0;
}
