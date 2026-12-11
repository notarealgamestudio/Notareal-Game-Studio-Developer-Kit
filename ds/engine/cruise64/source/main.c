/* NOTAREAL Cruise 64: N64 front end. Title attract mode, story and arcade, car showroom, stage select, story cards, race loop, results, options,
 * EEPROM save, engine/skid/crash sound and a small procedural radio. The game itself (cars, stages, tracks, story text) is data: see kit/nrcruise64.js. */
#include <libdragon.h>
#include <stdio.h>
#include <string.h>
#include "crfmt.h"   /* own formatter: newlib's snprintf dies on the handheld's ARM64 ParaLLEl core (LWU/SIGILL) */
#include "../../../../n64/notareal_splash.h"
#include "../../../../n64/nr_present32.h"
#define MUS_RATE 16000   /* the instrument samples are 16 kHz: mixing at 22 kHz only cost CPU */
#include "render.h"
#include "crz_default.h"

extern const unsigned char nr_gamedata[];
#define NRG_CAP (64 * 1024)

static CrGame G; static Track T; static Race R;
enum { M_TITLE, M_MENU, M_CARSEL, M_STAGESEL, M_CARD, M_RACE, M_PAUSE, M_RESULT, M_OPTIONS, M_ENDING };
static struct { int mode, sel, car, color, stage, story, card_outro, t, menu, opt, spin, cam, retry, adv; float rt; unsigned seed; } S;

/* ---------------- save ---------------- */
typedef struct { u32 magic; u8 story_next, difficulty, units, camera; u8 best[12]; u8 won_all, started, pad[2]; u32 cash; u8 pad2[4]; } Save;
#define SAVE_MAGIC 0x43523634u
static Save SV; static int save_ok;
static int DETAIL = 1;   /* scene size the player picked: 0 low (106x80), 1 middle (160x120), 2 high (320x240) */
static int detail_seg(void) { return DETAIL == 0 ? 48 : DETAIL == 1 ? 56 : 62; }   /* draw distance that goes with each size */
static void save_defaults(void) { memset(&SV, 0, sizeof SV); SV.magic = SAVE_MAGIC; SV.difficulty = G.difficulty; SV.units = G.units; }
static void save_load(void) {
    save_ok = eeprom_present() != EEPROM_NONE; save_defaults();
    if (save_ok) { Save t; eeprom_read_bytes((uint8_t *)&t, 0, sizeof t); if (t.magic == SAVE_MAGIC && t.difficulty <= 2) SV = t; }
}
static void save_store(void) { SV.pad2[0] = (u8)(DETAIL + 1); if (save_ok) eeprom_write_bytes((const uint8_t *)&SV, 0, sizeof SV); }
static void apply_detail(void) {   /* keep the scene size in the save; a save from before this option keeps the middle size */
    DETAIL = SV.pad2[0] ? SV.pad2[0] - 1 : 1; if (DETAIL > 2) DETAIL = 2; if (DETAIL < 0) DETAIL = 0; RDIV = 3 - DETAIL; }
static int all_gold(void) { for (int i = 0; i < G.nstages; i++) if (SV.best[i] != 1) return 0; return 1; }
static int car_unlocked(int i) { int u = G.cars[i].unlock; return u == 0 || (u == 1 && SV.story_next >= G.nstages) || (u == 2 && all_gold()); }

/* ---------------- data ---------------- */
static void load_game(void) {
    unsigned n = 0, ns = 0; const u8 *pay = crz_section(nr_gamedata, NRG_CAP, "CR64", &n), *story = crz_section(nr_gamedata, NRG_CAP, "CRST", &ns);
    if (!(pay && crz_parse(&G, pay, n, story, ns))) crz_parse(&G, CRZ_DEF_CR64, sizeof CRZ_DEF_CR64, CRZ_DEF_CRST, sizeof CRZ_DEF_CRST);
}

/* ---------------- input ---------------- */
static unsigned held, pressed; static int stick_x, stick_y;
enum { B_UP = 1, B_DOWN = 2, B_LEFT = 4, B_RIGHT = 8, B_A = 16, B_B = 32, B_Z = 64, B_R = 128, B_CU = 256, B_START = 512, B_L = 1024, B_CL = 2048, B_CR = 4096 };
static void poll_input(void) {
    joypad_poll(); joypad_buttons_t h = joypad_get_buttons_held(JOYPAD_PORT_1), p = joypad_get_buttons_pressed(JOYPAD_PORT_1); joypad_inputs_t in = joypad_get_inputs(JOYPAD_PORT_1);
    stick_x = in.stick_x; stick_y = in.stick_y; held = pressed = 0;
    if (h.d_up || in.stick_y > 40) held |= B_UP; if (h.d_down || in.stick_y < -40) held |= B_DOWN; if (h.d_left || in.stick_x < -40) held |= B_LEFT; if (h.d_right || in.stick_x > 40) held |= B_RIGHT;
    if (h.a) held |= B_A; if (h.b) held |= B_B; if (h.z) held |= B_Z; if (h.r) held |= B_R; if (h.l) held |= B_L; if (h.c_up) held |= B_CU; if (h.start) held |= B_START; if (h.c_left) held |= B_CL; if (h.c_right) held |= B_CR;
    if (p.d_up || (in.stick_y > 40 && !(S.t & 7) && 0)) pressed |= B_UP; if (p.d_down) pressed |= B_DOWN; if (p.d_left) pressed |= B_LEFT; if (p.d_right) pressed |= B_RIGHT;
    if (p.a) pressed |= B_A; if (p.b) pressed |= B_B; if (p.z) pressed |= B_Z; if (p.r) pressed |= B_R; if (p.l) pressed |= B_L; if (p.c_up) pressed |= B_CU; if (p.start) pressed |= B_START;
    /* the stick scrolls menus once per push */
    static int lastsy, lastsx; if (in.stick_y > 50 && lastsy <= 50) pressed |= B_UP; if (in.stick_y < -50 && lastsy >= -50) pressed |= B_DOWN; if (in.stick_x > 50 && lastsx <= 50) pressed |= B_RIGHT; if (in.stick_x < -50 && lastsx >= -50) pressed |= B_LEFT; lastsy = in.stick_y; lastsx = in.stick_x;
}
#define BTN(n) (held & (n))
#define PR(n) (pressed & (n))

/* ---------------- sound: CPU software mixer (n64/nr_softmix.h, no RSP) - songs + car sounds from tools/gen_cruise_music.py ---------------- */
#include "cruise_songs.h"
#include "../../../../n64/nr_softmix.h"
static float eng_rpm, eng_thr, snd_skid, snd_dirt;
static void mus_start(int theme, int tod) {
    int s = SONG_OPEN; (void)tod; const CrStage *cs = &G.stages[S.stage];
    nrm_sfxvol(cs->sfxVol * 256 / 100);
    if (cs->song >= 1 && cs->song <= NSONGS) { nrm_song(cs->song - 1); return; }
    if (theme == TH_DESERT || theme == TH_SAHARA) s = SONG_DUST; else if (theme == TH_MOUNTAIN || theme == TH_ALPS) s = SONG_SWITCH; else if (theme == TH_CITY || theme == TH_NEON) s = SONG_NEON;
    nrm_song(s); }
static void beep(int hz, int ch, int len) { (void)ch; (void)len; nrm_sfx(INS_blip, hz / 880.0f, 150); }
static void snd_update(int racing) {   /* once a frame: engine pitch follows rpm, skid/dirt loops follow the tyres, music ducks under the action */
    if (racing) {
        nrm_loop(0, INS_engine, 0.45f + eng_rpm * 1.35f, 70 + (int)(eng_thr * 60) + (int)(eng_rpm * 40));
        nrm_loop(1, INS_whine, 0.5f + eng_rpm * 2.2f, eng_rpm > 0.3f ? (int)(eng_rpm * 34) : 0);
        nrm_loop(2, INS_skid, 1.0f + eng_rpm * 0.15f, (int)(snd_skid * 150));
        nrm_loop(3, INS_dirt, 0.8f + eng_rpm * 0.8f, (int)(snd_dirt * 130));
        nrm_musvol(185 * G.stages[S.stage].musVol / 100); }
    else { for (int c = 0; c < NRM_LOOPS; c++) nrm_loop(c, INS_engine, 1.0f, 0); nrm_musvol(256); } }
static void snd_events(unsigned ev) {
    if (ev & EV_WRECK) { nrm_sfx(INS_crash_big, 1.0f, 300); nrm_sfx(INS_thud, 0.7f, 260); }
    else if (ev & EV_CRASH) { nrm_sfx(INS_crash_big, 1.15f, 230); }
    if (ev & EV_BUMP) nrm_sfx(INS_thud, 1.0f, 200);
    if (ev & EV_SCRAPE) nrm_sfx(INS_scrape, 1.0f, 150);
    if (ev & EV_LAND) nrm_sfx(INS_thud, 0.85f, 170);
    if (ev & EV_NITRO) nrm_sfx(INS_nitro, 1.0f, 190);
    if (ev & EV_CHECK) nrm_sfx(INS_bell, 1.0f, 190);
    if (ev & EV_PERFECT) { nrm_sfx(INS_bell, 1.5f, 200); nrm_sfx(INS_bell, 2.0f, 130); }
    if (ev & EV_TICK) nrm_sfx(INS_blip, 0.75f, 190);
    if (ev & EV_GO) nrm_sfx(INS_blip, 1.5f, 220);
    if (ev & EV_FINISH) { nrm_sfx(INS_bell, 1.0f, 200); nrm_sfx(INS_bell, 1.5f, 200); } }
#define snd_fill() nrm_fill()

/* ---------------- display ---------------- */
#ifdef CR_RDP   /* hardware mode: RSP + RDP (needs an accurate RSP/RDP plugin, or the real console) */
static void frame_begin(void) { surface_t *d = display_get(); rdpq_attach(d, NULL); rdp_frame_reset(); rdpq_clear(RGBA32(0, 0, 0, 255)); }
static void present(void) { rdpq_detach_show(); snd_fill(); }
#define GFX_INIT() rdpq_init()
#else           /* CPU mode (default): software rasteriser into fb, copied to the screen; runs on every emulator and plugin, no RSP code */
static void frame_begin(void) { memset(fb_full, 0, sizeof fb_full); }
static void present(void) { nr_present32_bgr555_lut(fb); snd_fill(); }   /* 32-bit display: the handheld core mis-decodes 16-bit framebuffers (nr_present32.h) */
#define GFX_INIT() ((void)0)
static void grad(int y0, int y1, u16 top, u16 bot) {   /* vertical gradient for menu backdrops (the hardware path has its own) */
    if (y0 < 0) y0 = 0; if (y1 > SH) y1 = SH; if (y1 <= y0) return;
    for (int y = y0; y < y1; y++) { int t = (y - y0) * 256 / (y1 - y0), r = (top & 31) + (((bot & 31) - (top & 31)) * t >> 8), g = ((top >> 5) & 31) + ((((bot >> 5) & 31) - ((top >> 5) & 31)) * t >> 8), b = ((top >> 10) & 31) + ((((bot >> 10) & 31) - ((top >> 10) & 31)) * t >> 8);
        u16 c = (u16)(r | (g << 5) | (b << 10) | (top & 0x8000)); for (int x = 0; x < SW; x++) fb[y * SW + x] = c; }
}
#endif

/* ---------------- helpers for screens ---------------- */
static const char *ordinal(int n) { static const char *o[] = { "0TH", "1ST", "2ND", "3RD", "4TH", "5TH", "6TH", "7TH", "8TH" }; return o[n < 0 || n > 8 ? 0 : n]; }
static void wrap_text(int x, int y, const char *s, u16 c, int cols) {
    char line[64]; int ln = 0, yy = y; const char *p = s;
    while (*p) { int k = 0; while (p[k] && p[k] != ' ') k++; if (ln + k > cols && ln > 0) { line[ln] = 0; txt_sh(x, yy, line, c, 1); yy += 11; ln = 0; } if (ln > 0) line[ln++] = ' '; for (int i = 0; i < k && ln < 62; i++) line[ln++] = p[i]; p += k; while (*p == ' ') p++; }
    if (ln) { line[ln] = 0; txt_sh(x, yy, line, c, 1); }
}
static void panel(int x, int y, int w, int h) { dim_box(x, y, w, h); box(x, y, w, 1, art_rgb(18, 20, 26)); box(x, y + h - 1, w, 1, art_rgb(8, 9, 14)); }
static void bar(int x, int y, int w, int v, int vmax, u16 c) { box(x, y, w, 5, art_rgb(4, 5, 8)); box(x, y, w * v / vmax, 5, c); }
static void gradient_bg(u16 top, u16 bot) { grad(0, SH, top, bot); }

static void start_race(void) {
    art_build(&G.stages[S.stage]); S.seed = S.seed * 1664525u + 1013904223u + 77; race_init(&R, &G, &T, S.stage, S.car, S.color, SV.difficulty, S.seed | 1); CAM_INIT = 0; DRAWSEG = detail_seg(); QLOD = DETAIL == 0 ? 1 : 0; S.cam = SV.camera; S.t = 0; mus_start(G.stages[S.stage].theme, G.stages[S.stage].tod);
}
/* the showroom: a rotating car on a lit floor */
static void draw_showroom(int car, int color, float ang, int locked, float shift) {
    env_setup(&G.stages[0]); ENV.ambR = ENV.ambG = ENV.ambB = 32; ENV.fogk = 0.001f; FOGC = ENV.haze; gradient_bg(art_rgb(3, 4, 9), art_rgb(12, 14, 22));
    camx = shift; camy = 1.9f; camz = 9.6f; cyaw = 0; cpit = -0.1f; camera_basis();
    /* floor disc with rim light */
    for (int k = 0; k < 16; k++) { float a0 = k * 6.2832f / 16, a1 = (k + 1) * 6.2832f / 16; V3 p[3] = { v3(0, 0, 0), v3(sinf(a0) * 6.0f, 0, -cosf(a0) * 6.0f), v3(sinf(a1) * 6.0f, 0, -cosf(a1) * 6.0f) }; flat_poly(p, 3, art_rgb(9 + (k & 1), 10 + (k & 1), 14), 0, 0); }
    for (int k = 0; k < 16; k++) { float a0 = k * 6.2832f / 16, a1 = (k + 1) * 6.2832f / 16; V3 p[4] = { v3(sinf(a0) * 5.5f, 0.01f, -cosf(a0) * 5.5f), v3(sinf(a1) * 5.5f, 0.01f, -cosf(a1) * 5.5f), v3(sinf(a1) * 6.0f, 0.01f, -cosf(a1) * 6.0f), v3(sinf(a0) * 6.0f, 0.01f, -cosf(a0) * 6.0f) }; flat_poly(p, 4, art_rgb(8, 16, 28), 0, 0); }
    const CrCar *C = &G.cars[car]; { float L = CARDIM[C->style].L * 0.6f, W = CARDIM[C->style].W * 0.6f; float c2 = cosf(ang), s2 = sinf(ang); V3 sp[4]; float ox[4] = { -W, W, W, -W }, oz[4] = { L, L, -L, -L }; for (int i = 0; i < 4; i++) sp[i] = v3(c2 * ox[i] + s2 * oz[i], 0.02f, s2 * ox[i] - c2 * oz[i]); flat_poly(sp, 4, 0, 1, 0); }
    car_frame(0, 0, 0, ang, 0, 0); car_cp = 1; car_sp = 0; draw_car_model(C->style, locked ? art_rgb(6, 6, 7) : C->colors[color & 3], 0, 0, 0, 0, 0.0f);
}
static void draw_stats(int car, int x, int y) {
    const CrCar *C = &G.cars[car]; char b[40];
    txt_sh(x, y, C->name, art_rgb(31, 31, 31), strlen(C->name) > 8 ? 1 : 2); static const char *ST[] = { "MUSCLE", "COUPE", "SUPERCAR", "OFF-ROAD", "HYPERCAR", "WAGON" }; txt_sh(x, y + 20, ST[C->style], art_rgb(20, 24, 31), 1);
    snprintf(b, sizeof b, "TOP %d MPH", C->top * 2); txt_sh(x, y + 34, b, art_rgb(26, 28, 31), 1);
    txt_sh(x, y + 48, "ACCEL", art_rgb(24, 26, 30), 1); bar(x + 58, y + 49, 100, C->accel, 100, art_rgb(8, 28, 10));
    txt_sh(x, y + 60, "GRIP", art_rgb(24, 26, 30), 1); bar(x + 58, y + 61, 100, C->grip, 100, art_rgb(28, 26, 6));
    txt_sh(x, y + 72, "WEIGHT", art_rgb(24, 26, 30), 1); bar(x + 58, y + 73, 100, C->weight, 100, art_rgb(20, 12, 28));
    txt_sh(x, y + 84, "NITRO", art_rgb(24, 26, 30), 1); bar(x + 58, y + 85, 100, C->nitro, 100, art_rgb(8, 22, 31));
}

static const char *C_THEME(int t) { static const char *n[] = { "COAST", "DESERT", "MOUNTAIN", "HEARTLAND", "BIG CITY", "ALPS", "NEON CITY", "SAHARA" }; return n[t & 7]; }
static const char *C_TOD(int t) { static const char *n[] = { "DAY", "SUNSET", "NIGHT", "DAWN" }; return n[t & 3]; }
static const char *C_WX(int t) { static const char *n[] = { "CLEAR", "RAIN", "SNOW", "FOG", "STORM" }; return n[t % 5]; }
/* ---------------- screens ---------------- */
static void enter_card(int outro) { S.mode = M_CARD; S.card_outro = outro; S.t = 0; art_build(&G.stages[S.stage]); }
static void draw_card(void) {
    const CrStage *st = &G.stages[S.stage]; int hor = 104; FOGC = ENV.haze; camx = camz = 0; camy = 2; cyaw = (float)S.t * 0.004f; cpit = 0; camera_basis(); draw_sky(cyaw, hor);
    /* a rolling road under the skyline */
    for (int k = 0; k < 8; k++) { int y0 = hor + k * 17; box(0, y0, SW, 17, art_mix(ENV.haze, ENV.ground_far, 4 * k)); }
    box(0, hor, SW, 2, art_mix(ENV.haze, 0x7fff, 6));
    panel(18, 14, 284, 28); char b[48]; snprintf(b, sizeof b, "STAGE %d OF %d", S.stage + 1, G.nstages); txt_sh(26, 18, b, art_rgb(24, 27, 31), 1); txt_sh(26, 30, st->name, art_rgb(31, 30, 8), 1);
    panel(18, 120, 284, 100); wrap_text(28, 130, S.card_outro ? G.outro[S.stage] : G.intro[S.stage], art_rgb(31, 31, 31), 33);
    txt_sh(28, 208, S.card_outro ? "A  NEXT" : "A  RACE   B  BACK", art_rgb(26, 28, 31), 1);
    if (!S.card_outro) { const CrCar *rc = &G.cars[st->rival]; snprintf(b, sizeof b, "RIVAL  %s", rc->name); txt_sh(28, 196, b, art_rgb(31, 12, 8), 1); }
}
static void draw_title(void) {
    if ((S.t & 255) == 0 || R.state == RS_DONE || R.state == RS_TIMEUP) { S.stage = (S.t / 256) % G.nstages; if (S.stage == 0 && S.t == 0) S.stage = 0; S.car = 2 % G.ncars; S.color = 0; int diff = SV.difficulty; (void)diff; start_race(); R.r[race_human(&R)].car = (u8)(S.stage % 8 % G.ncars); R.state = RS_RACE; R.t_state = 0; }
    Drive d; ai_drive(&R, race_human(&R), &d, 1 / 30.0f); d.nitro = 0; race_step(&R, &d, 1 / 30.0f); race_step(&R, &d, 1 / 30.0f); R.time_left = 99;
    render_frame(&R, 0, 1 / 30.0f);
    dim_box(0, 30, SW, 56); txt_c(160, 40, G.title, art_rgb(31, 30, 6), 2); txt_c(160, 66, "A NOTAREAL GAME", art_rgb(24, 27, 31), 1);
    if ((S.t / 20) & 1) txt_c(160, 196, "PRESS START", art_rgb(31, 31, 31), 2);
}
static const char *MENU_ITEMS[] = { "STORY MODE", "ARCADE RACE", "GARAGE", "OPTIONS" };
static void draw_menu(void) {
    draw_showroom(S.car, S.color, S.spin * 0.012f, 0, -2.0f); panel(30, 20, 130, 96);
    for (int i = 0; i < 4; i++) { txt_sh(44, 32 + i * 20, MENU_ITEMS[i], i == S.menu ? art_rgb(31, 30, 6) : art_rgb(24, 26, 30), 1); if (i == S.menu) txt_sh(34, 32 + i * 20, ">", art_rgb(31, 30, 6), 1); }
    char b[40]; snprintf(b, sizeof b, "CASH $%u", (unsigned)SV.cash); txt_sh(30, 124, b, art_rgb(24, 31, 20), 1);
    int done = 0; for (int i = 0; i < G.nstages; i++) if (SV.best[i]) done++; snprintf(b, sizeof b, "STAGES WON %d / %d", done, G.nstages); txt_sh(30, 136, b, art_rgb(24, 26, 30), 1);
    if (!save_ok) txt_sh(30, 218, "NO SAVE MEMORY: PROGRESS IS NOT KEPT", art_rgb(31, 10, 6), 1);
}
static void draw_carsel(void) {
    draw_showroom(S.car, S.color, S.spin * 0.02f, !car_unlocked(S.car), 1.6f); panel(176, 14, 140, 112); draw_stats(S.car, 182, 20);
    char b[48]; if (!car_unlocked(S.car)) txt_sh(182, 112, G.cars[S.car].unlock == 1 ? "FINISH THE STORY" : "WIN EVERY STAGE", art_rgb(31, 12, 8), 1);
    snprintf(b, sizeof b, "<  CAR %d OF %d  >", S.car + 1, G.ncars); txt_c(160, 214, b, art_rgb(28, 30, 31), 1); txt_sh(8, 8, "CHOOSE YOUR CAR", art_rgb(31, 30, 6), 1);
    for (int i = 0; i < 4; i++) box(12 + i * 18, 24, 14, 14, G.cars[S.car].colors[i] | 0x8000), box(12 + i * 18, 40, 14, 2, i == (S.color & 3) ? art_rgb(31, 31, 31) : art_rgb(2, 2, 3));
    txt_sh(8, 48, "UP DOWN  PAINT", art_rgb(20, 22, 28), 1);
}
static void stage_preview(int i) { S.stage = i; art_build(&G.stages[i]); race_init(&R, &G, &T, i, S.car, S.color, SV.difficulty, 5); CAM_INIT = 0; DRAWSEG = detail_seg(); }
static void draw_stagesel(void) {
    const CrStage *st = &G.stages[S.stage]; R.state = RS_COUNT; R.t_state = 9; render_frame(&R, 0, 1 / 30.0f);
    panel(12, 12, 296, 56); char b[64]; txt_sh(20, 16, st->name, art_rgb(31, 30, 6), strlen(st->name) > 17 ? 1 : 2); txt_sh(20, 36, st->tag, art_rgb(26, 28, 31), 1);
    snprintf(b, sizeof b, "%s  %s  %s  %.1f MILES", C_THEME(st->theme), C_TOD(st->tod), C_WX(st->weather), T.length / 1609.0f); txt_sh(20, 50, b, art_rgb(22, 26, 31), 1);
    panel(12, 196, 296, 32); snprintf(b, sizeof b, "<  STAGE %d OF %d  >    BEST %s", S.stage + 1, G.nstages, SV.best[S.stage] ? ordinal(SV.best[S.stage]) : "--"); txt_c(160, 204, b, art_rgb(28, 30, 31), 1); txt_c(160, 216, "A RACE     B BACK", art_rgb(24, 26, 30), 1);
}
static void draw_options(void) {
    gradient_bg(art_rgb(3, 4, 9), art_rgb(10, 12, 20)); txt_sh(20, 16, "OPTIONS", art_rgb(31, 30, 6), 2); static const char *DIFF[] = { "EASY", "NORMAL", "HARD" }; char b[40];
    const char *lab[5] = { "DIFFICULTY", "SPEED UNITS", "CAMERA", "SCENE SIZE", "ERASE SAVE" }; snprintf(b, sizeof b, "%s", DIFF[SV.difficulty]); const char *val[5]; val[0] = b; val[1] = SV.units ? "KM/H" : "MPH"; static const char *CAMN[] = { "CHASE", "CLOSE", "BUMPER" }; val[2] = CAMN[SV.camera % 3]; static const char *DETN[] = { "LOW 106X80", "MIDDLE 160X120", "HIGH 320X240" }; val[3] = DETN[DETAIL]; val[4] = "A TO ERASE";
    for (int i = 0; i < 5; i++) { u16 c = i == S.opt ? art_rgb(31, 30, 6) : art_rgb(24, 26, 30); txt_sh(40, 64 + i * 22, lab[i], c, 1); txt_sh(180, 64 + i * 22, val[i], c, 1); if (i == S.opt) txt_sh(26, 64 + i * 22, ">", c, 1); }
    if (S.opt == 3) txt_sh(20, 182, "SMALLER IS FASTER, BIGGER IS SHARPER", art_rgb(20, 24, 30), 1);
    txt_sh(20, 200, "LEFT RIGHT CHANGE   B BACK", art_rgb(20, 22, 28), 1);
}
static void draw_result(void) {
    const Racer *p = &R.r[race_human(&R)]; (void)p; int need = 4 - SV.difficulty; draw_showroom(S.car, S.color, S.spin * 0.015f, 0, 0);
    panel(40, 24, 240, 150); char b[64]; txt_c(160, 34, R.state == RS_TIMEUP ? "TIME UP" : "FINISHED", R.state == RS_TIMEUP ? art_rgb(31, 8, 5) : art_rgb(31, 30, 6), 2);
    if (R.state == RS_DONE) { snprintf(b, sizeof b, "PLACE  %s", ordinal(R.place)); txt_c(160, 62, b, R.place <= 3 ? art_rgb(31, 30, 8) : art_rgb(31, 31, 31), 2); snprintf(b, sizeof b, "TIME  %d:%02d", (int)R.elapsed / 60, (int)R.elapsed % 60); txt_c(160, 90, b, art_rgb(26, 28, 31), 1);
        snprintf(b, sizeof b, "STUNT SCORE  %d", (int)R.score); txt_c(160, 104, b, art_rgb(26, 28, 31), 1); static const unsigned pay[9] = { 0, 50000, 30000, 20000, 10000, 5000, 2000, 1000, 500 }; snprintf(b, sizeof b, "PRIZE  $%u", pay[R.place > 8 ? 8 : R.place] + (unsigned)R.score * 2); txt_c(160, 118, b, art_rgb(24, 31, 20), 1);
        if (S.story) { if (R.place <= need) txt_c(160, 138, "YOU ADVANCE", art_rgb(12, 31, 14), 1); else { snprintf(b, sizeof b, "NEED %s OR BETTER", ordinal(need)); txt_c(160, 138, b, art_rgb(31, 12, 8), 1); } } }
    else { txt_c(160, 70, "YOU RAN OUT OF TIME", art_rgb(31, 31, 31), 1); txt_c(160, 90, "NO CONTINUE: TRY AGAIN", art_rgb(26, 28, 31), 1); }
    txt_c(160, 156, "A CONTINUE     B RETRY", art_rgb(24, 26, 30), 1);
}
static void draw_ending(void) {
    gradient_bg(art_rgb(2, 3, 8), art_rgb(22, 14, 4)); txt_c(160, 22, "COAST TO COAST", art_rgb(31, 30, 6), 2); txt_c(160, 50, "CHAMPION", art_rgb(31, 31, 31), 3);
    draw_showroom(G.ncars > 8 ? 8 : 0, 0, S.spin * 0.012f, 0, 0); dim_box(0, 0, SW, 80); txt_c(160, 22, "COAST TO COAST", art_rgb(31, 30, 6), 2); txt_c(160, 50, "CHAMPION", art_rgb(31, 31, 31), 3);
    panel(30, 170, 260, 50); txt_c(160, 178, car_unlocked(8 % G.ncars) ? "THE BLACK COMET IS YOURS" : "KEEP RACING", art_rgb(31, 30, 8), 1); txt_c(160, 194, "WIN EVERY STAGE: SOLAR FLARE", art_rgb(24, 26, 31), 1); txt_c(160, 208, "A CONTINUE", art_rgb(24, 26, 30), 1);
}

/* ---------------- main ---------------- */
static void begin_race_from_menu(void) { start_race(); S.mode = M_RACE; }
static void after_race(void) {
    int need = 4 - SV.difficulty; static const unsigned pay[9] = { 0, 50000, 30000, 20000, 10000, 5000, 2000, 1000, 500 };
    if (R.state == RS_DONE) { SV.cash += pay[R.place > 8 ? 8 : R.place] + (unsigned)R.score * 2; if (!SV.best[S.stage] || R.place < SV.best[S.stage]) SV.best[S.stage] = (u8)R.place; if (S.story && R.place <= need && S.stage + 1 > SV.story_next) SV.story_next = (u8)(S.stage + 1); if (all_gold()) SV.won_all = 1; save_store(); }
}
int main(void) {
    debug_init_isviewer(); debug_init_usblog(); dfs_init(DFS_DEFAULT_LOCATION);
    display_init(RESOLUTION_320x240, DEPTH_32_BPP, 2, GAMMA_NONE, FILTERS_DISABLED); GFX_INIT(); joypad_init(); nrm_init(); notareal_splash_cpu();
    load_game(); save_load(); apply_detail(); S.seed = 12345; S.car = 2 % G.ncars;
    S.stage = 0; art_build(&G.stages[0]); start_race(); nrm_song(SONG_LOUNGE); S.mode = M_TITLE; S.t = 0; static int last_ms; last_ms = (int)get_ticks_ms();
    for (;;) {
        poll_input(); S.t++; S.spin++; int now = (int)get_ticks_ms(); float dt = (now - last_ms) / 1000.0f; last_ms = now; if (dt < 1 / 60.0f) dt = 1 / 60.0f; if (dt > 0.28f) dt = 0.28f;
        snd_update(S.mode == M_RACE); eng_rpm *= 0.9f; eng_thr = 0; snd_skid = snd_dirt = 0; frame_begin();
        switch (S.mode) {
        case M_TITLE: draw_title(); eng_rpm = 0.1f; if (PR(B_START) || PR(B_A)) { S.mode = M_MENU; S.menu = S.sel = 0; beep(660, 0, 6); nrm_song(SONG_LOUNGE); } break;
        case M_MENU: draw_menu();
            if (PR(B_UP)) S.menu = (S.menu + 3) % 4; if (PR(B_DOWN)) S.menu = (S.menu + 1) % 4; if (PR(B_B)) { S.mode = M_TITLE; S.t = 0; }
            if (PR(B_A) || PR(B_START)) { beep(880, 0, 6);
                if (S.menu == 0) { S.story = 1; if (SV.started) { S.stage = SV.story_next < G.nstages ? SV.story_next : G.nstages - 1; S.mode = M_CARSEL; S.opt = 1; } else S.mode = M_CARSEL; S.opt = 1; S.adv = 1; }
                else if (S.menu == 1) { S.story = 0; S.mode = M_CARSEL; S.adv = 2; } else if (S.menu == 2) { S.mode = M_CARSEL; S.adv = 0; } else { S.mode = M_OPTIONS; S.opt = 0; } }
            break;
        case M_CARSEL: draw_carsel();
            if (PR(B_LEFT)) { S.car = (S.car + G.ncars - 1) % G.ncars; S.color = 0; beep(520, 0, 3); } if (PR(B_RIGHT)) { S.car = (S.car + 1) % G.ncars; S.color = 0; beep(520, 0, 3); }
            if (PR(B_UP)) S.color = (S.color + 3) & 3; if (PR(B_DOWN)) S.color = (S.color + 1) & 3; if (PR(B_B)) S.mode = M_MENU;
            if ((PR(B_A) || PR(B_START)) && car_unlocked(S.car)) { beep(880, 0, 6);
                if (S.adv == 1) { SV.started = 1; S.stage = SV.story_next < G.nstages ? SV.story_next : 0; if (SV.story_next >= G.nstages) { SV.story_next = 0; } enter_card(0); }
                else if (S.adv == 2) { S.mode = M_STAGESEL; S.stage = 0; stage_preview(0); } else S.mode = M_MENU; }
            break;
        case M_STAGESEL: draw_stagesel();
            if (PR(B_LEFT)) { stage_preview((S.stage + G.nstages - 1) % G.nstages); beep(520, 0, 3); } if (PR(B_RIGHT)) { stage_preview((S.stage + 1) % G.nstages); beep(520, 0, 3); }
            if (PR(B_B)) S.mode = M_CARSEL; if (PR(B_A) || PR(B_START)) { beep(880, 0, 6); begin_race_from_menu(); }
            break;
        case M_CARD: draw_card(); if (PR(B_A) || PR(B_START)) { beep(880, 0, 6);
                if (!S.card_outro) begin_race_from_menu(); else { if (S.stage + 1 >= G.nstages) { S.mode = M_ENDING; S.t = 0; } else { S.stage++; enter_card(0); } } }
            if (PR(B_B) && !S.card_outro) S.mode = M_MENU; break;
        case M_RACE: {
            Drive in; memset(&in, 0, sizeof in); float sx = (float)stick_x; if (fabsf(sx) < 6) sx = 0; in.steer = fclampf(sx / 62.0f, -1, 1); { /* d-pad steering ramps in like a stick so a tap is a lane change, not a spin; it centres quickly on release */ static float dig; float tg = (BTN(B_LEFT) && stick_x > -40) ? -1.0f : (BTN(B_RIGHT) && stick_x < 40) ? 1.0f : 0.0f; float rate = (tg == 0.0f || tg * dig < 0.0f) ? 0.45f : 0.12f; if (dig < tg) { dig += rate; if (dig > tg) dig = tg; } else if (dig > tg) { dig -= rate; if (dig < tg) dig = tg; } if (tg != 0.0f || fabsf(in.steer) < 0.05f) in.steer = (fabsf(dig) > fabsf(in.steer) || tg != 0.0f) ? dig : in.steer; }
            in.accel = BTN(B_A) ? 1.0f : 0.0f; in.brake = BTN(B_B) ? 1.0f : 0.0f; in.nitro = BTN(B_Z) ? 1.0f : 0.0f; in.drift = BTN(B_R) ? 1.0f : 0.0f;
            if (R.r[race_human(&R)].air) { in.flip_r = in.steer; in.flip_p = BTN(B_DOWN) ? 1.0f : BTN(B_UP) ? -1.0f : 0.0f; if (BTN(B_L)) in.flip_r = -1; }
            if (PR(B_CU)) { S.cam = (S.cam + 1) % 3; SV.camera = (u8)S.cam; }
            if (PR(B_START)) { S.mode = M_PAUSE; S.sel = 0; break; }
            int t0 = (int)get_ticks_ms(); float h = dt; int sub = (int)(h * 60.0f + 0.9f); if (sub < 1) sub = 1; if (sub > 10) sub = 10; unsigned evacc = 0; for (int k = 0; k < sub; k++) { race_step(&R, &in, h / sub); evacc |= R.events; } R.events = evacc;
            unsigned ev = R.events; const Racer *pl = &R.r[race_human(&R)]; eng_rpm = fclampf(pl->v / (car_vtop(&G.cars[pl->car]) * 1.1f), 0, 1.2f); eng_thr = in.accel; snd_skid = pl->skid > 0.4f && !pl->air ? fclampf(pl->skid, 0, 1) : 0.0f; snd_dirt = (fabsf(pl->d) > R.st->width * 0.5f && pl->v > 10 && !pl->air) ? 1.0f : 0.0f;
            snd_events(ev);
            { unsigned a = get_ticks(); render_frame(&R, S.cam, dt); 
#ifdef CR_PROF
 PROFV[6] += get_ticks() - a; a = get_ticks();
#endif
 hud(&R, SV.units, S.cam);
#ifdef CR_PROF
 PROFV[7] += get_ticks() - a; PROFV[9]++;
#endif
 }
            if (R.state == RS_DONE) txt_c(160, 90, "FINISH!", art_rgb(31, 30, 6), 3); if (R.state == RS_TIMEUP) txt_c(160, 90, "TIME UP", art_rgb(31, 8, 5), 3);
            if (R.state == RS_DONE || R.state == RS_TIMEUP) { if (R.t_state > 2.6f) { after_race(); S.mode = M_RESULT; S.t = 0; nrm_song(SONG_FINISH); } }
            /* adapt the draw distance to the frame time */
            { static int avg = 33; int ms = (int)get_ticks_ms() - t0; avg = (avg * 3 + ms) / 4;
              if (avg > 40) { if (QLOD < 3) QLOD++; else if (DRAWSEG > 22) DRAWSEG -= 4; } else if (avg < 26) { if (DRAWSEG < 56) DRAWSEG++; else if (QLOD > 0) QLOD--; } }
            break; }
        case M_PAUSE: render_frame(&R, S.cam, 0); hud(&R, SV.units, S.cam); dim_box(80, 70, 160, 80); { static const char *PI[] = { "RESUME", "RESTART", "QUIT" }; txt_c(160, 78, "PAUSED", art_rgb(31, 30, 6), 2); for (int i = 0; i < 3; i++) txt_c(160, 104 + i * 14, PI[i], i == S.sel ? art_rgb(31, 30, 6) : art_rgb(24, 26, 30), 1); }
            if (PR(B_UP)) S.sel = (S.sel + 2) % 3; if (PR(B_DOWN)) S.sel = (S.sel + 1) % 3; if (PR(B_START) || (PR(B_A) && S.sel == 0)) S.mode = M_RACE;
            else if (PR(B_A) && S.sel == 1) begin_race_from_menu(); else if (PR(B_A) && S.sel == 2) { S.mode = M_MENU; nrm_song(SONG_LOUNGE); }
            break;
        case M_RESULT: draw_result();
            if (PR(B_B)) { begin_race_from_menu(); }
            else if (PR(B_A) || PR(B_START)) { int need = 4 - SV.difficulty;
                if (S.story) { if (R.state == RS_DONE && R.place <= need) enter_card(1); else { begin_race_from_menu(); } } else S.mode = M_STAGESEL, stage_preview(S.stage); }
            break;
        case M_ENDING: draw_ending(); if (PR(B_A) || PR(B_START)) { S.mode = M_MENU; } break;
        case M_OPTIONS: draw_options();
            if (PR(B_UP)) S.opt = (S.opt + 4) % 5; if (PR(B_DOWN)) S.opt = (S.opt + 1) % 5; if (PR(B_B)) { save_store(); S.mode = M_MENU; }
            { int d = PR(B_RIGHT) ? 1 : PR(B_LEFT) ? -1 : 0; if (S.opt == 0 && d) SV.difficulty = (u8)((SV.difficulty + 3 + d) % 3); if (S.opt == 1 && d) SV.units ^= 1; if (S.opt == 2 && d) SV.camera = (u8)((SV.camera + 3 + d) % 3);
              if (S.opt == 3 && d) { DETAIL = (DETAIL + 3 + d) % 3; apply_detail(); beep(660, 0, 4); }
              if (S.opt == 4 && PR(B_A)) { u8 keep = SV.difficulty, u = SV.units; save_defaults(); SV.difficulty = keep; SV.units = u; save_store(); } }
            break;
        }
        present();
    }
    return 0;
}
