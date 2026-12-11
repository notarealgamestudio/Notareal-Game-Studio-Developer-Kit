// Holo Hits Cards & Arcade: the interior, and the arcade-cabinet framework
// (game on the top screen, coin slot and LEAVE on the bottom screen).
#include "icw.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "cab_0_bin.h"
#include "cab_1_bin.h"
#include "cab_2_bin.h"
#include "cab_3_bin.h"
#include "cab_4_bin.h"
#include "cab_5_bin.h"
#include "cab_6_bin.h"
#include "in_floor_bin.h"
#include "in_wall_bin.h"
#include "font_ui_bin.h"
#include "font_big_bin.h"

int money = 120;

void hounds_init(void);
void hounds_reset(void);
void hounds_continue(void);
int hounds_tick(u32 kd, u32 kh);
void hounds_draw(int attract);
int hounds_score(void);
int hounds_best(void);
int hounds_wave(void);
int hounds_hp(void);

static const char *CAB_N[7] = { "HOUNDS: DESERT OPS", "VIPER BROS", "PILLMAN", "LAST DREAM", "CRUISIN' THE PLANET",
                                "DIRT ROAD BRAWLER", "TRIPLE T'S CARVED QUEST" };
static int tCab[7], tFloor2, tWall2;
static const u32 *dl_room, *dl_cab[7];
static u32 ipool[12000];             // Holo Hits geometry is rebuilt on every visit (textures are freed on the way out)

// room: x -8..8, z -6..6; door on the south wall at x 0
typedef struct { float x, z, yaw; } Cab;
static const Cab CABS[7] = { { -0.2f, -5.0f, 0 }, { -7.0f, -1.6f, 90 }, { -7.0f, 0.8f, 90 }, { -5.0f, -5.0f, 0 },
                             { -2.6f, -5.0f, 0 }, { -7.0f, -4.0f, 90 }, { 2.2f, -5.0f, 0 } };

static void build_room(void)
{
    rec_begin();
    poly(31, 0);
    BIND(tFloor2); BEGIN(GL_QUADS); C(255, 255, 255);
    for (int j = -3; j < 3; j++) for (int i = -4; i < 4; i++) {
        float x0 = i * 2.0f, z0 = j * 2.0f;
        T(0, 0); V(x0, 0, z0); T(64, 0); V(x0 + 2, 0, z0); T(64, 64); V(x0 + 2, 0, z0 + 2); T(0, 64); V(x0, 0, z0 + 2);
    }
    END();
    BIND(tWall2); BEGIN(GL_QUADS);
    C(255, 255, 255);
    for (int i = -4; i < 4; i++) {                              // north wall
        float x0 = i * 2.0f;
        T(0, 64); V(x0, 0, -6); T(64, 64); V(x0 + 2, 0, -6); T(64, 0); V(x0 + 2, 3.5f, -6); T(0, 0); V(x0, 3.5f, -6);
    }
    C(200, 200, 210);
    for (int j = -3; j < 3; j++) {                              // west / east walls
        float z0 = j * 2.0f;
        T(0, 64); V(-8, 0, z0); T(64, 64); V(-8, 0, z0 + 2); T(64, 0); V(-8, 3.5f, z0 + 2); T(0, 0); V(-8, 3.5f, z0);
        T(0, 64); V(8, 0, z0); T(64, 64); V(8, 0, z0 + 2); T(64, 0); V(8, 3.5f, z0 + 2); T(0, 0); V(8, 3.5f, z0);
    }
    END();
    BIND(0);
    // neon strips
    box(-8, 3.2f, -5.95f, 8, 3.28f, -5.85f, 255, 60, 170);
    box(-7.95f, 3.2f, -6, -7.85f, 3.28f, 6, 60, 220, 255);
    // counter and card cases (east side)
    box(4.0f, 0, -2.0f, 7.6f, 1.0f, -1.0f, 90, 60, 50);
    box(4.0f, 1.0f, -2.05f, 7.6f, 1.06f, -0.95f, 200, 180, 150);
    for (int i = 0; i < 3; i++) {
        box(4.5f + i * 1.1f, 0, 1.5f, 5.4f + i * 1.1f, 0.9f, 2.4f, 50, 44, 70);
        box(4.55f + i * 1.1f, 0.9f, 1.55f, 5.35f + i * 1.1f, 0.93f, 2.35f, 255, 220, 90);   // holo cards on display
    }
    // air hockey table and claw machine
    box(-5.5f, 0, 1.2f, -2.5f, 0.8f, 2.8f, 40, 40, 60);
    box(-5.45f, 0.8f, 1.25f, -2.55f, 0.84f, 2.75f, 230, 240, 255);
    box(-4.05f, 0.84f, 1.25f, -3.95f, 0.86f, 2.75f, 255, 60, 60);
    box(2.6f, 0, 2.6f, 3.8f, 2.4f, 3.8f, 230, 60, 120);
    box(2.7f, 1.0f, 2.7f, 3.7f, 2.2f, 3.7f, 120, 200, 255);
    dl_room = rec_end();

    for (int c = 0; c < 7; c++) {
        rec_begin();
        poly(31, 0);
        BIND(0);
        box(-0.45f, 0, -0.4f, 0.45f, 1.85f, 0.4f, 30, 30, 40);            // cabinet body (faces +z locally)
        box(-0.45f, 0.95f, 0.05f, 0.45f, 1.0f, 0.55f, 50, 50, 60);         // control deck
        box(-0.2f, 1.0f, 0.25f, -0.12f, 1.12f, 0.33f, 230, 40, 40);        // stick
        box(0.08f, 1.0f, 0.28f, 0.16f, 1.04f, 0.36f, 255, 220, 40);        // buttons
        box(0.22f, 1.0f, 0.28f, 0.30f, 1.04f, 0.36f, 60, 200, 255);
        BIND(tCab[c]); BEGIN(GL_QUADS); C(255, 255, 255);
        T(0, 20); V(-0.42f, 1.85f, 0.41f); T(64, 20); V(0.42f, 1.85f, 0.41f); T(64, 0); V(0.42f, 2.25f, 0.41f); T(0, 0); V(-0.42f, 2.25f, 0.41f);
        T(4, 60); V(-0.36f, 1.1f, 0.42f); T(60, 60); V(0.36f, 1.1f, 0.42f); T(60, 24); V(0.36f, 1.75f, 0.30f); T(4, 24); V(-0.36f, 1.75f, 0.30f);
        END();
        BIND(0);
        box(-0.45f, 1.85f, -0.4f, 0.45f, 2.3f, 0.4f, 30, 30, 40);
        dl_cab[c] = rec_end();
    }
}

// ---------------------------------------------------------------- top-screen text layer for arcade HUDs
static PrintConsole topCon;
static int topcon_ready;
static void top_text_on(void)
{
    if (!topcon_ready) {
        vramSetBankE(VRAM_E_MAIN_BG);
        consoleInit(&topCon, 1, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
        topcon_ready = 1;
    }
    bgShow(topCon.bgId);
    bgSetPriority(topCon.bgId, 0);
    bgSetPriority(0, 1);
    consoleSelect(&topCon);
    consoleClear();
}
static void top_text_off(void) { if (topcon_ready) { consoleSelect(&topCon); consoleClear(); bgHide(topCon.bgId); } }

// ---------------------------------------------------------------- coin panel (bottom screen)
static u16 *fb;
static int best[8] = { 12500, 8000, 3000, 1500, 2500, 5000, 6000, 1500 };
static int freeplay;
static void panel(int cab, int credits, int playing)
{
    u16 *real = fb; fb = ui_back;
    const Arcade *g = &ARC[cab];
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 32, 1 + y / 64, 5 + y / 24));
    fill_rect(fb, 0, 0, 256, 24, RGB15(10, 2, 14));
    fill_rect(fb, 0, 24, 256, 26, RGB15(31, 8, 22));
    draw_text_c(fb, font_big_bin, 128, 4, g->title, RGB15(31, 31, 31));
    char b[48];
    if (freeplay) strcpy(b, "FREE PLAY"); else sprintf(b, "CREDITS  %d", credits);
    draw_text_c(fb, font_big_bin, 128, 36, b, RGB15(31, 27, 8));
    sprintf(b, "YOUR CASH  $%d", money);
    draw_text_c(fb, font_ui_bin, 128, 58, b, RGB15(24, 25, 31));
    sprintf(b, "SCORE %06d    BEST %06d", g->score(), best[cab]);
    draw_text_c(fb, font_ui_bin, 128, 76, b, RGB15(20, 31, 20));
    draw_text_c(fb, font_ui_bin, 128, 92, g->tag, RGB15(22, 22, 28));
    fill_rect(fb, 10, 112, 124, 160, money > 0 ? RGB15(26, 20, 4) : RGB15(8, 8, 10));
    fill_rect(fb, 10, 112, 124, 114, RGB15(31, 29, 18));
    draw_text_c(fb, font_big_bin, 67, 118, "INSERT $1", RGB15(31, 31, 31));
    draw_text_c(fb, font_ui_bin, 67, 140, "OR PRESS SELECT", RGB15(28, 24, 12));
    fill_rect(fb, 132, 112, 246, 160, RGB15(16, 5, 6));
    fill_rect(fb, 132, 112, 246, 114, RGB15(31, 14, 14));
    draw_text_c(fb, font_big_bin, 189, 118, "LEAVE", RGB15(31, 31, 31));
    draw_text_c(fb, font_ui_bin, 189, 140, "OR HOLD L+R", RGB15(28, 18, 18));
    fill_rect(fb, 0, 170, 256, 192, RGB15(2, 1, 4));
    fill_rect(fb, 0, 170, 256, 171, RGB15(31, 8, 22));
    draw_text(fb, font_ui_bin, 6, 175, playing ? g->help : "START OR A: PLAY (1 CREDIT)", RGB15(22, 22, 28));
    fb = real; ui_flip(fb);
}

void hockey_split(u16 *sub, int on);
#define CAB_HOCKEY 7
void arcade_play(int cab)
{
    const Arcade *g = &ARC[cab];
    int credits = freeplay ? 9 : 0, playing = 0, over_t = 0, last_score = -1;
    g->init();
    top_text_on();
    panel(cab, credits, playing);
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        int act = 0;
        int split = playing && cab == CAB_HOCKEY;      // air hockey owns the touch screen while playing
        if ((kd & KEY_TOUCH) && !split) {
            touchPosition tp; touch_get(&tp);
            if (tp.py >= 112 && tp.py < 160) act = tp.px < 128 ? 1 : 2;
        }
        if (kd & KEY_SELECT) act = 1;
        if ((kh & KEY_L) && (kh & KEY_R) && cab != 5) act = 2;
        if ((kh & KEY_L) && (kh & KEY_R) && (kh & KEY_SELECT)) act = 2;
        if (act == 2 || ((kd & KEY_B) && !playing)) break;
        if (act == 1 && money > 0 && !freeplay) { money--; credits++; sfx(SFX_COIN); panel(cab, credits, playing); }
        consoleSelect(&topCon);
        if (!playing) {
            g->draw(over_t == 0);
            printf("\x1b[5;%dH%s", (32 - (int)strlen(g->title)) / 2, g->title);
            if (over_t) printf("\x1b[9;11HGAME OVER");
            printf("\x1b[12;9H%s", (frame & 32) ? (credits ? (over_t && over_t < 600 ? "START: CONTINUE" : "PRESS START    ") : "INSERT COIN    ") : "               ");
            printf("\x1b[14;8HHI-SCORE %06d", best[cab]);
            if ((kd & (KEY_START | KEY_A)) && credits > 0) {
                if (!freeplay) credits--;
                if (over_t && over_t < 600) g->cont(); else g->init();
                playing = 1; over_t = 0;
                consoleClear();
                if (cab == CAB_HOCKEY) hockey_split(fb, 1); else panel(cab, credits, playing);
            }
            if (over_t) over_t++;
        } else {
            if (!g->tick(kd, kh)) {
                playing = 0; over_t = 1;
                consoleClear();
                if (cab == CAB_HOCKEY) hockey_split(fb, 0);
                panel(cab, credits, playing);
            }
            g->draw(0);
            printf("\x1b[0;1HSCORE %06d", g->score());
            g->hud();
            if (g->score() > best[cab]) best[cab] = g->score();
            if (g->score() != last_score && (frame & 31) == 0 && cab != CAB_HOCKEY) { last_score = g->score(); panel(cab, credits, playing); }
        }
        swiWaitForVBlank();
    }
    if (cab == CAB_HOCKEY) hockey_split(fb, 0);
    top_text_off();
}

void arcade_test(u16 *sub, int cab) { fb = sub; arcade_play(cab); }
void arcade_free(u16 *sub, int cab, int free) { u16 *o = fb; fb = sub; freeplay = free; arcade_play(cab); freeplay = 0; if (o) fb = o; }

// ---------------------------------------------------------------- the room loop
void interior_run(u16 *subfb, int player)
{
    fb = subfb;
    {
        static const void *cabs[7] = { cab_0_bin, cab_1_bin, cab_2_bin, cab_3_bin, cab_4_bin, cab_5_bin, cab_6_bin };
        for (int i = 0; i < 7; i++) tCab[i] = load_tex(cabs[i], 64, 64, 0);
        tFloor2 = load_tex(in_floor_bin, 64, 64, 1);
        tWall2 = load_tex(in_wall_bin, 64, 64, 1);
        rec_pool(ipool);
        build_room();
        rec_pool(NULL);
    }
    const Look *dex = cast_look(C_DEX);
    const Look *me = cast_look(player);
    float px = 0, pz = 5, pyaw = 180, walk = 0, speed = 0;
    int talk = 0, near = -1, comic_note = 0;
    glClearColor(2, 1, 4, 31);
    bgm_start(2);
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        float dx = 0, dz = 0;
        if (!talk) {
            if (kh & KEY_LEFT) dx -= 1;
            if (kh & KEY_RIGHT) dx += 1;
            if (kh & KEY_UP) dz -= 1;
            if (kh & KEY_DOWN) dz += 1;
        }
        speed = 0;
        if (dx || dz) {
            float l = sqrtf(dx * dx + dz * dz), sp = 0.045f, nx = px + dx / l * sp, nz = pz + dz / l * sp;
            int ok = nx > -7.3f && nx < 7.6f && nz > -4.3f && nz < 5.6f;
            if (nx > 3.8f && nz > -2.2f && nz < -0.8f) ok = 0;          // counter
            if (nx > -5.7f && nx < -2.3f && nz > 1.0f && nz < 3.0f) ok = 0;
            if (nx > 4.3f && nz > 1.3f && nz < 2.6f) ok = 0;
            if (unlocks[UN_SQUID] && nx > 4.8f && nz > 3.2f) ok = 0;          // the Somari comic rack
            if (ok) { px = nx; pz = nz; }
            float ty = atan2f(dx, dz) * 57.3f, dd = ty - pyaw;
            while (dd > 180) dd -= 360;
            while (dd < -180) dd += 360;
            pyaw += dd * 0.3f; speed = sp; walk += 0.2f;
        }
        if (pz > 5.5f && fabsf(px) < 1.2f && dz > 0) break;              // out the door
        // nearest cabinet in front of the player
        near = -1;
        float nbest = 1.7f;
        for (int c = 0; c < 7; c++) {
            float fx = CABS[c].x + sinf(CABS[c].yaw / 57.3f) * 0.9f, fz = CABS[c].z + cosf(CABS[c].yaw / 57.3f) * 0.9f;
            float ex = fx - px, ez = fz - pz;
            if (ex * ex + ez * ez < nbest) { nbest = ex * ex + ez * ez; near = c; }
        }
        int near_hockey = px > -6.2f && px < -1.8f && pz > 0.6f && pz < 3.6f;
        int near_dex = (px - 5.8f) * (px - 5.8f) + (pz + 0.2f) * (pz + 0.2f) < 2.0f;
        int near_comics = unlocks[UN_SQUID] && px > 3.8f && pz > 2.4f && pz < 4.6f;   // Squid's help desk sells Somari here
        if (comic_note) comic_note--;
        if (kd & KEY_A) {
            if (talk) talk = (talk + 1) % 4;
            else if (near_comics) { if (money >= 3) { money -= 3; sfx(SFX_COIN); comic_note = 150; } else comic_note = 150; }
            else if (near >= 0) { arcade_play(near); glClearColor(2, 1, 4, 31); }
            else if (near_hockey) { arcade_play(7); glClearColor(2, 1, 4, 31); }
            else if (near_dex) talk = 1;
        }
        if (kd & KEY_START) break;

        // bottom: little shop panel
        if ((frame & 7) == 0 || (kd & KEY_A)) {
            u16 *real = fb; fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(2 + y / 32, 1 + y / 64, 5 + y / 24));
            fill_rect(fb, 0, 0, 256, 24, RGB15(10, 2, 14)); fill_rect(fb, 0, 24, 256, 26, RGB15(31, 8, 22));
            draw_text_c(fb, font_big_bin, 128, 4, unlocks[UN_SQUID] ? "HOLO HITS  COMICS & ARCADE" : "HOLO HITS  CARDS & ARCADE", RGB15(31, 31, 31));
            char b[40]; sprintf(b, "CASH  $%d", money);
            draw_text(fb, font_ui_bin, 8, 32, b, RGB15(31, 27, 8));
            if (talk) {
                static const char *L[3] = { "Welcome to Holo Hits. I'm Dex. Cards up front, cabinets in back.",
                                            "All seven cabinets are hooked up now. A buck a play, same as always.",
                                            "Joe's been camped on that Hounds machine all week. Don't tell him the high score's mine." };
                static const char *L2[3] = { "Welcome to Holo Hits. Cards, cabinets, and now comics, since Squid bought us.",
                                             "First thing Squid did was stock Somari at the help desk. Three bucks a book.",
                                             "He signs them too. You don't have to want that. He's just proud." };
                fill_rect(fb, 4, 100, 252, 166, RGB15(1, 1, 3)); fill_rect(fb, 4, 100, 252, 101, RGB15(31, 8, 22));
                draw_text(fb, font_big_bin, 10, 104, unlocks[UN_SQUID] ? "SQUID" : "DEX", RGB15(31, 26, 8));
                // simple two-line wrap
                const char *s = (unlocks[UN_SQUID] ? L2 : L)[talk - 1]; char l1[48] = "", l2[48] = ""; int n = strlen(s), cut = n;
                if (n > 40) { cut = 40; while (cut > 0 && s[cut] != ' ') cut--; }
                strncpy(l1, s, cut); l1[cut] = 0; if (cut < n) strcpy(l2, s + cut + 1);
                draw_text(fb, font_ui_bin, 10, 126, l1, RGB15(31, 31, 31));
                draw_text(fb, font_ui_bin, 10, 140, l2, RGB15(31, 31, 31));
            } else if (near >= 0) {
                fill_rect(fb, 4, 100, 252, 166, RGB15(1, 1, 3)); fill_rect(fb, 4, 100, 252, 101, RGB15(31, 8, 22));
                draw_text(fb, font_big_bin, 10, 104, ARC[near].title, RGB15(31, 26, 8));
                draw_text(fb, font_ui_bin, 10, 128, "$1 A PLAY. A: STEP UP TO THE CABINET.", RGB15(31, 31, 31));
            } else if (near_hockey) {
                draw_text(fb, font_ui_bin, 8, 140, "AIR HOCKEY - $1 A GAME.  A: PLAY", RGB15(31, 31, 31));
            } else if (near_comics) {
                fill_rect(fb, 4, 100, 252, 166, RGB15(1, 1, 3)); fill_rect(fb, 4, 100, 252, 101, RGB15(31, 8, 22));
                draw_text(fb, font_big_bin, 10, 104, "SOMARI COMICS", RGB15(31, 26, 8));
                draw_text(fb, font_ui_bin, 10, 128, "The help desk rack. Issue one, signed by Squid. $3.", RGB15(31, 31, 31));
                draw_text(fb, font_ui_bin, 10, 148, comic_note ? "Bought! Squid gives you a thumbs up." : "A: BUY ONE", RGB15(31, 27, 8));
            } else if (near_dex) {
                draw_text(fb, font_ui_bin, 8, 140, unlocks[UN_SQUID] ? "A: TALK TO SQUID" : "A: TALK TO DEX", RGB15(31, 31, 31));
            }
            fill_rect(fb, 0, 170, 256, 192, RGB15(2, 1, 4)); fill_rect(fb, 0, 170, 256, 171, RGB15(31, 8, 22));
            draw_text(fb, font_ui_bin, 6, 175, "A: PLAY / TALK    WALK OUT THE DOOR TO LEAVE", RGB15(22, 22, 28));
            fb = real; ui_flip(fb);
        }

        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        gluLookAt(px * 0.6f * SC, 5.0f * SC, (pz * 0.5f + 6.5f) * SC, px * 0.6f * SC, 1.2f * SC, (pz * 0.5f - 0.5f) * SC, 0, 1, 0);
        glCallList(dl_room);
        if (unlocks[UN_SQUID]) {                                             // the comic rack by the help desk
            glPolyFmt(POLY_ALPHA(31) | POLY_CULL_NONE | POLY_ID(4)); glBindTexture(0, 0);
            glPushMatrix(); glTranslatef(5.6f * SC, 0, 4.0f * SC); glRotateY(-20);
            box(-0.9f, 0, -0.5f, 0.9f, 0.15f, 0.5f, 60, 44, 30);
            box(-0.9f, 0.15f, -0.5f, -0.8f, 1.7f, 0.5f, 60, 44, 30); box(0.8f, 0.15f, -0.5f, 0.9f, 1.7f, 0.5f, 60, 44, 30);
            for (int r = 0; r < 3; r++) {
                box(-0.85f, 0.3f + r * 0.42f, -0.4f, 0.85f, 0.34f + r * 0.42f, 0.4f, 90, 70, 50);
                for (int k = 0; k < 5; k++) box(-0.8f + k * 0.3f, 0.34f + r * 0.42f, -0.1f, -0.66f + k * 0.3f, 0.68f + r * 0.42f, 0.06f, 200 + (k * 11 & 31), 40 + (k * 7 & 31), 60 + (k * 13 & 31));
            }
            glPopMatrix(1);
        }
        for (int c = 0; c < 7; c++) {
            glPushMatrix();
            glTranslatef(CABS[c].x * SC, 0, CABS[c].z * SC);
            glRotateY(CABS[c].yaw);
            glCallList(dl_cab[c]);
            glPopMatrix(1);
        }
        lights_on();
        Pose p; memset(&p, 0, sizeof p);
        float s = sinf(walk), amp = speed > 0 ? 1.0f : 0;
        p.hip[0] = 24 * s * amp; p.hip[1] = -24 * s * amp; p.kn[0] = (s < 0 ? -s * 34 : 4) * amp + 3; p.kn[1] = (s > 0 ? s * 34 : 4) * amp + 3;
        p.sh[0] = 8 - 22 * s * amp; p.sh[1] = 8 + 22 * s * amp; p.roll[0] = p.roll[1] = 10; p.el[0] = p.el[1] = 14;
        p.py = -MAT_Y;
        draw_wrestler(me, px, pz, pyaw, &p, 2);
        Pose d; memset(&d, 0, sizeof d); d.sh[0] = d.sh[1] = 30; d.el[0] = d.el[1] = 70; d.roll[0] = d.roll[1] = 12; d.py = -MAT_Y; d.torso = 6;
        d.head = sinf(frame * 0.03f) * 6;
        wr_lod = 1; draw_wrestler(dex, 5.8f, -2.6f, near_dex ? atan2f(px - 5.8f, pz + 2.6f) * 57.3f : 0, &d, 3); wr_lod = 0;
        glFlush(0);
        swiWaitForVBlank();
    }
    bgm_stop();
    for (int i = 0; i < 7; i++) glDeleteTextures(1, &tCab[i]);
    glDeleteTextures(1, &tFloor2); glDeleteTextures(1, &tWall2);
    glClearColor(12, 16, 26, 31);
}
