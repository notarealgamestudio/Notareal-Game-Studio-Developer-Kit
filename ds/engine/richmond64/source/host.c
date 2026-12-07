/* RICHMOND 64 - PC harness. The same game code as the N64 build, with a keyboard-free bot and PPM screenshots.
 * cc -std=gnu99 -O1 -w -I ../engine/richmond64/source ../engine/richmond64/source/host.c -o /tmp/richmond && /tmp/richmond 600 100
 * Env: RICH_KEYS="0-100:UP+FIRE;..." (tick range:keys), RICH_BOT=1 (drive to the marker and shoot), RICH_GOD=1,
 *      RICH_START=<job>, RICH_SHOTS=a,b (frame numbers -> /tmp/rich_<frame>.ppm), RICH_V=1 verbose. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "richmond.c"

static pix_t host_fb[SW * SH];
static int host_shot_list[8], host_nshots, host_verbose, host_god;

/* ---------------- the platform layer ---------------- */
pix_t *h_frame(void) { return host_fb; }
static void write_ppm(const char *path, const pix_t *buf)
{
    FILE *f = fopen(path, "wb"); if (!f) return;
    fprintf(f, "P6\n%d %d\n255\n", SW, SH);
    for (int i = 0; i < SW * SH; i++) {
        u16 c = (u16)buf[i];
#ifdef RG_N64_5551
        int r = (c >> 11) & 31, g = (c >> 6) & 31, b = (c >> 1) & 31;
#else
        int r = c & 31, g = (c >> 5) & 31, b = (c >> 10) & 31;
#endif
        unsigned char px[3] = { (unsigned char)(r * 255 / 31), (unsigned char)(g * 255 / 31), (unsigned char)(b * 255 / 31) };
        fwrite(px, 1, 3, f);
    }
    fclose(f);
}
void h_present(const pix_t *buf)
{
    static int frame;
    frame++;
    for (int i = 0; i < host_nshots; i++) if (host_shot_list[i] == frame) { char p[64]; snprintf(p, sizeof p, "/tmp/rich_%d.ppm", frame); write_ppm(p, buf); }
}
int h_steps(void) { return 1; }
void h_blip(int hz, int ch) { (void)hz; (void)ch; }
void h_shot(int big) { (void)big; }
int h_save_read(void *b, int n) { const char *p = getenv("RICH_SAVE"); FILE *f = p ? fopen(p, "rb") : 0; if (!f) return 0; int r = (int)fread(b, 1, n, f); fclose(f); return r == n; }
void h_save_write(const void *b, int n) { const char *p = getenv("RICH_SAVE"); FILE *f = p ? fopen(p, "wb") : 0; if (!f) return; fwrite(b, 1, n, f); fclose(f); }
void h_engine(float rpm, float thr) { (void)rpm; (void)thr; }

/* ---------------- input ---------------- */
static int host_stick_x, host_stick_y;
void h_stick(int *sx, int *sy) { *sx = host_stick_x; *sy = host_stick_y; }
static unsigned key_from_name(const char *n)
{
    if (!strcmp(n, "UP")) return K_UP; if (!strcmp(n, "DOWN")) return K_DOWN;
    if (!strcmp(n, "LEFT")) return K_LEFT; if (!strcmp(n, "RIGHT")) return K_RIGHT;
    if (!strcmp(n, "FIRE") || !strcmp(n, "A")) return K_FIRE;
    if (!strcmp(n, "KICK") || !strcmp(n, "B")) return K_KICK;
    if (!strcmp(n, "RELOAD")) return K_RELOAD; if (!strcmp(n, "ACT")) return K_ACT;
    if (!strcmp(n, "SPRINT")) return K_SPRINT; if (!strcmp(n, "WEAP")) return K_WEAP;
    if (!strcmp(n, "EXIT")) return K_EXIT; if (!strcmp(n, "START")) return K_START;
    return 0;
}
static int host_bot;
static int host_frame_no;
static unsigned host_keys_now(void)
{
    if (host_bot) {
        /* drive (or walk) at the marker and shoot anything close */
        float px = G_driving ? CAR.x : P.x, pz = G_driving ? CAR.z : P.z;
        float dx = MARK_X - px, dz = MARK_Z - pz;
        float want = f_atan2(dx, dz);
        float hdg = G_driving ? CAR.hdg : P.hdg;
        float err = f_wrap(want - hdg);
        host_stick_x = (int)f_clamp(err * 110.0f, -100.0f, 100.0f);
        host_stick_y = 100;
        unsigned k = 0;
        if (G_driving) {
            k = K_FIRE;                                   /* throttle */
            if (f_abs(err) > 1.1f && f_abs(CAR.v) > 12.0f) k |= K_KICK;
        } else {
            float cx = CAR.x - P.x, cz = CAR.z - P.z;
            if (cx * cx + cz * cz < ENTER_DIST * ENTER_DIST && CAR.hp > 0) k = K_ACT;
            else k = K_UP | K_FIRE;
        }
        return k;
    }
    return 0;
}
static unsigned host_scripted_keys;
unsigned h_keys(void) { return host_scripted_keys ? host_scripted_keys : host_keys_now(); }

/* ---------------- main ---------------- */
#ifndef RICH_TEST
int main(int argc, char **argv)
{
    int frames = argc > 1 ? atoi(argv[1]) : 600;
    int shot_every = argc > 2 ? atoi(argv[2]) : 0;
    char *keys = getenv("RICH_KEYS");
    host_bot = getenv("RICH_BOT") && atoi(getenv("RICH_BOT"));
    host_verbose = getenv("RICH_V") && atoi(getenv("RICH_V"));
    host_god = getenv("RICH_GOD") && atoi(getenv("RICH_GOD"));
    int start = getenv("RICH_START") ? atoi(getenv("RICH_START")) : -1;
    char *shots = getenv("RICH_SHOTS");
    if (shots) { char *s = strdup(shots), *t = strtok(s, ","); while (t && host_nshots < 8) { host_shot_list[host_nshots++] = atoi(t); t = strtok(0, ","); } }
    game_init();
    if (start >= 0) { G_job = start; start_job(start); G_mode = M_PLAY; }
    else if (host_bot) { start_run(); G_mode = M_PLAY; }
    unsigned scripted = 0;
    for (host_frame_no = 0; host_frame_no < frames; host_frame_no++) {
        if (keys) {
            /* "0-100:UP+FIRE;120-140:START" -> the keys held during that frame range */
            scripted = 0;
            char *copy = strdup(keys), *part = strtok(copy, ";");
            while (part) {
                int a = 0, b = 0; char names[128] = { 0 };
                if (sscanf(part, "%d-%d:%127s", &a, &b, names) == 3 && host_frame_no >= a && host_frame_no <= b) {
                    char *tok = strtok(names, "+");
                    while (tok) { scripted |= key_from_name(tok); tok = strtok(0, "+"); }
                }
                part = strtok(0, ";");
            }
            free(copy);
        }
        if (host_god) { P.hp = P_HP; P.dead = 0; }
        host_scripted_keys = scripted;
        frame_one();
        if (shot_every && host_frame_no % shot_every == 0) { char p[64]; snprintf(p, sizeof p, "/tmp/rich_%05d.ppm", host_frame_no); write_ppm(p, host_fb); }
        if (host_verbose && host_frame_no % 60 == 0)
            fprintf(stderr, "f%4d mode %d job %d phase %d car %.1f,%.1f v %.1f hp %d p %.1f,%.1f hp %d dist %.0f score %d heat %.0f cops %d\n",
                host_frame_no, G_mode, G_job, G_phase, CAR.x, CAR.z, CAR.v, CAR.hp, P.x, P.z, P.hp, G_target_dist, G_score, (double)G_heat, cops_live());
    }
    if (host_bot) printf("%s %s\n", G_mode == M_WIN ? "WIN" : G_mode == M_CLEAR ? "RUN-CLEAR" : G_mode == M_OVER ? "OVER" : "PLAYING", "");
    return 0;
}
#endif
