// ICW: Indie Promotion - milestone 1 shell, 3D arena build.
// Top screen: real-time 3D arena on the DS 3D engine. Bottom screen: pre-rendered touch menu.
#include <nds.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "tex_mat_bin.h"
#include "tex_apron_bin.h"
#include "tex_crowd_bin.h"
#include "tex_floor_bin.h"
#include "tex_tron_bin.h"
#include "menu_0p_bin.h"

#include "icw.h"
#include "font_ui_bin.h"
#include "font_big_bin.h"
#include "studio_logop_bin.h"

// Bottom screen
static u16 *sub;
typedef struct { int x, y, w, h; } Button;
/* The four art buttons. The footer strip once held a fifth shortcut straight into Joe's house; the owner did not ask
 * for that, so the strip is plain and the menu has four entries. */
static const Button buttons[4] = { { 8, 40, 116, 60 }, { 132, 40, 116, 60 }, { 8, 108, 116, 60 }, { 132, 108, 116, 60 } };
static void show_menu(int hot)
{
    blit_pal8(ui_back, menu_0p_bin);                  // the menu art as 256 palette entries + index bytes: 48 KB, not 96 KB
    if (hot >= 0 && hot < 4) {                        // gold frame around the highlighted button
        const Button *b = &buttons[hot];
        u16 c = RGB15(31, 26, 6);
        fill_rect(ui_back, b->x - 2, b->y - 2, b->x + b->w + 2, b->y + 2, c); fill_rect(ui_back, b->x - 2, b->y + b->h - 2, b->x + b->w + 2, b->y + b->h + 2, c);
        fill_rect(ui_back, b->x - 2, b->y, b->x + 2, b->y + b->h, c); fill_rect(ui_back, b->x + b->w - 2, b->y, b->x + b->w + 2, b->y + b->h, c);
    }
    ui_flip(sub);
}

// Character select on the bottom screen while the arena keeps running on top.
static void camera(int mode);
static void top_orbit(void)
{
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    camera(1);
    draw_scene();
    glFlush(0);
}
/* Page 1 is the original twelve. Page 2 is the twelve open slots (C_SLOT1 .. C_SLOT12), so a new wrestler
 * shows up on the second page of the picker as soon as its Def in cast.c has a name. */
static const int ROSTER[24] = { C_STEVE, C_REBECCA, C_AUSTIN, C_JOE, C_SQUID, C_MONTE, C_MICHELLE, C_VIPER, C_DANNY, C_VANE, C_THIEF, C_CAW,
                                C_SLOT1, C_SLOT2, C_SLOT3, C_SLOT4, C_SLOT5, C_SLOT6, C_SLOT7, C_SLOT8, C_SLOT9, C_SLOT10, C_SLOT11, C_SLOT12 };
#define ROSTER_N ((int)(sizeof ROSTER / sizeof ROSTER[0]))
static const int STORY[10] = { C_STEVE, C_REBECCA, C_AUSTIN, C_JOE, C_SQUID, C_MONTE, C_MICHELLE, C_VANE, C_CAW, C_VIPER };
#define STORY_N ((int)(sizeof STORY / sizeof STORY[0]))

static const char *const DIFF_NAME[3] = { "EASY", "NORMAL", "HARD" };
static int pick_match_type(void)
{
    static const char *const DESC[MT_COUNT] = {
        "ONE FALL. PINFALL WINS. ROPE BREAKS.",
        "ANYTHING GOES. NO ROPE BREAKS.",
        "NEW MAN EVERY 30 SECONDS. OVER THE TOP ROPE TO ELIMINATE.",
        "PIN HIM, OR CLIMB OUT (X AT THE WALL).",
        "NO PINS. A 10 COUNT OR A TAP OUT WINS." };
    int cur = 0, dirty = 1;
    while (1) {
        if (dirty) {
            dirty = 0;
            u16 *fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 40, 2 + y / 60, 6 + y / 26));
            for (int y = 0; y < 24; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(25 - y / 2, 3, 5));
            fill_rect(fb, 0, 24, 256, 26, RGB15(29, 23, 7));
            draw_text_c(fb, font_big_bin, 128, 3, "SINGLE MATCH", RGB15(31, 31, 31));
            draw_text(fb, font_ui_bin, 202, 8, DIFF_NAME[match_diff], RGB15(31, 27, 10));   // X changes it
            for (int i = 0; i < MT_COUNT; i++) {
                int y0 = 32 + i * 27;
                u16 bg = i == cur ? RGB15(30, 22, 5) : RGB15(8, 9, 17), ed = i == cur ? RGB15(31, 30, 20) : RGB15(15, 16, 24);
                fill_rect(fb, 8, y0, 248, y0 + 24, ed); fill_rect(fb, 9, y0 + 1, 247, y0 + 23, bg);
                draw_text(fb, font_big_bin, 16, y0 + 4, MATCH_TYPE_NAME[i], i == cur ? RGB15(6, 3, 0) : RGB15(31, 31, 31));
            }
            fill_rect(fb, 0, 168, 256, 192, RGB15(2, 2, 5)); fill_rect(fb, 0, 168, 256, 169, RGB15(29, 23, 7));
            draw_text_c(fb, font_ui_bin, 128, 171, DESC[cur], RGB15(31, 28, 12));
            draw_text(fb, font_ui_bin, 6, 181, "D-PAD + A     X: DIFFICULTY     B: BACK", RGB15(20, 21, 27));
            ui_flip(sub);
        }
        input_scan();
        u32 k = keys_down();
        if (k & KEY_B) return -1;
        if (k & (KEY_A | KEY_START)) return cur;
        if (k & KEY_X) { match_diff = (match_diff + 1) % 3; dirty = 1; }
        if (k & KEY_DOWN) { cur = (cur + 1) % MT_COUNT; dirty = 1; }
        if (k & KEY_UP) { cur = (cur + MT_COUNT - 1) % MT_COUNT; dirty = 1; }
        if (k & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            if (tp.px >= 8 && tp.px < 248 && tp.py >= 32 && tp.py < 32 + MT_COUNT * 27) {
                int i = (tp.py - 32) / 27;
                if (i == cur) return cur;           // second tap on the highlighted row starts it
                cur = i; dirty = 1;
            }
        }
        frame++;
        top_orbit();
        swiWaitForVBlank();
    }
}

static void start_match(void)
{
    int mt = pick_match_type();
    if (mt < 0) return;
    int p = pick_cast(sub, "CHOOSE YOUR WRESTLER", ROSTER, ROSTER_N, top_orbit);
    if (p < 0) return;
    int o = pick_cast(sub, "CHOOSE YOUR OPPONENT", ROSTER, ROSTER_N, top_orbit);
    if (o < 0 || o == p) { if (o == p) o = p == C_VIPER ? C_STEVE : C_VIPER; else return; }
    match_type = mt;
    match_level = -1;                              // a one-off match uses the normal balance, not a story chapter
    match_run(sub, p, o);
}
static int pick_wrestler(void) { return pick_cast(sub, "WHOSE STORY?", STORY, STORY_N, top_orbit); }

// Title save-slot picker: three slots, A loads an existing slot or starts a new game in an empty one,
// X erases (press twice) and touch picks a row. B does nothing here; a slot must be chosen.
static int menuSlot;
static void show_slots(int sel, const char *msg)
{
    u16 *fb = ui_back;
    char nm[24], b[56]; int day = 0, money = 0, prog = 0;
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 48, 2 + y / 64, 8 + y / 32));
    fill_rect(fb, 0, 0, 256, 30, RGB15(8, 3, 14)); fill_rect(fb, 0, 30, 256, 32, RGB15(29, 23, 7));
    draw_text_c(fb, font_big_bin, 128, 5, "ICW: INDIE PROMOTION", RGB15(31, 31, 31));
    draw_text_c(fb, font_ui_bin, 128, 19, "SELECT A SAVE SLOT", RGB15(31, 27, 10));
    for (int i = 0; i < ICW_SAVE_SLOTS; i++) {
        int y = 38 + i * 36, h = 30, valid = caw_slot_summary(i, nm, sizeof nm, &day, &money, &prog);
        fill_rect(fb, 12, y, 244, y + h, i == sel ? RGB15(24, 18, 4) : RGB15(5, 5, 10));
        if (i == sel) {
            fill_rect(fb, 12, y, 244, y + 1, RGB15(31, 27, 10)); fill_rect(fb, 12, y + h - 1, 244, y + h, RGB15(31, 27, 10));
            fill_rect(fb, 12, y, 13, y + h, RGB15(31, 27, 10)); fill_rect(fb, 243, y, 244, y + h, RGB15(31, 27, 10));
        }
        if (!valid) {
            sprintf(b, "SLOT %d   NEW GAME", i + 1); draw_text(fb, font_ui_bin, 22, y + 4, b, RGB15(31, 31, 31));
            draw_text(fb, font_ui_bin, 22, y + 16, "EMPTY SLOT", RGB15(16, 18, 24));
        } else {
            sprintf(b, "SLOT %d   %s", i + 1, nm); draw_text(fb, font_ui_bin, 22, y + 4, b, RGB15(31, 27, 10));
            sprintf(b, "DAY %d   $%d   STORY %d/8", day, money, prog); draw_text(fb, font_ui_bin, 22, y + 16, b, RGB15(20, 28, 20));
        }
    }
    if (msg && msg[0]) draw_text_c(fb, font_ui_bin, 128, 152, msg, RGB15(31, 27, 10));
    else if (!save_has_media()) draw_text_c(fb, font_ui_bin, 128, 152, "NO CHIP - THIS RUN ONLY", RGB15(26, 16, 10));
    else draw_text_c(fb, font_ui_bin, 128, 152, "3 SAVE SLOTS", RGB15(18, 20, 26));
    draw_text_c(fb, font_ui_bin, 128, 176, "UP/DOWN + A   X: ERASE", RGB15(20, 21, 27));
    ui_flip(sub);
}
static void slot_picker(void)
{
    int sel = menuSlot, dirty = 1, eraseArm = -1; char msg[40] = "";
    while (1) {
        if (dirty) { show_slots(sel, msg); dirty = 0; }
        input_scan();
        u32 k = keys_down();
        if (k & KEY_UP) { sel = (sel + ICW_SAVE_SLOTS - 1) % ICW_SAVE_SLOTS; eraseArm = -1; msg[0] = 0; dirty = 1; }
        if (k & KEY_DOWN) { sel = (sel + 1) % ICW_SAVE_SLOTS; eraseArm = -1; msg[0] = 0; dirty = 1; }
        if (k & KEY_X) {
            if (caw_slot_summary(sel, 0, 0, 0, 0, 0)) {
                if (eraseArm == sel) { caw_erase_slot(sel); strcpy(msg, "SLOT ERASED"); eraseArm = -1; sfx(SFX_COIN); }
                else { eraseArm = sel; strcpy(msg, "PRESS X AGAIN TO ERASE"); sfx(SFX_UI); }
            } else { strcpy(msg, "SLOT IS ALREADY EMPTY"); sfx(SFX_UI); }
            dirty = 1;
        }
        int pick = -1;
        if (k & (KEY_A | KEY_START)) pick = sel;
        if (k & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            for (int i = 0; i < ICW_SAVE_SLOTS; i++) { int y = 38 + i * 36; if (tp.px >= 12 && tp.px < 244 && tp.py >= y && tp.py < y + 30) pick = i; }
        }
        if (pick >= 0) {
            menuSlot = pick;
            caw_load_slot(pick);            // loads a valid slot, or resets defaults for a new game in an empty one
            sfx(SFX_OK);
            frame++; top_orbit(); swiWaitForVBlank();
            return;
        }
        frame++;
        top_orbit();
        swiWaitForVBlank();
    }
}
static void leave_to_slots_if_asked(void)
{
    if (!icw_goto_slots) return;
    icw_goto_slots = 0;
    slot_picker();
    frame = 0;
    bgm_start(0);
}

// Camera presets: hard cam sway, high wide, and a low ringside angle; the STORY button cycles them.
static void camera(int mode)
{
    float t = frame * 0.006f;
    float ex, ey, ez, tx = 0, ty = 1.4f, tz = 0;
    if (mode == 0) { ex = sinf(t) * 3.5f; ey = 4.4f; ez = 8.6f; }
    else if (mode == 1) { ex = sinf(t * 0.7f) * 9.0f; ey = 9.5f; ez = cosf(t * 0.7f) * 9.0f; }
    else { ex = 5.8f; ey = 1.6f; ez = 5.8f + sinf(t) * 1.0f; ty = 2.0f; }
    gluLookAt(ex * SC, ey * SC, ez * SC, tx * SC, ty * SC, tz * SC, 0, 1, 0);
}

int main(void)
{
    defaultExceptionHandler();          // a crash shows a register dump instead of a frozen screen
    videoSetMode(MODE_0_3D);
    videoSetModeSub(MODE_5_2D);
    vramSetBankA(VRAM_A_TEXTURE);
    vramSetBankB(VRAM_B_TEXTURE);
    vramSetBankD(VRAM_D_TEXTURE);
    vramSetBankF(VRAM_F_TEX_PALETTE);
    vramSetBankG(VRAM_G_TEX_PALETTE_SLOT1);
    vramSetBankC(VRAM_C_SUB_BG);
    int bg = bgInitSub(3, BgType_Bmp16, BgSize_B16_256x256, 0, 0);
    sub = bgGetGfxPtr(bg);

    glInit();
    glEnable(GL_TEXTURE_2D | GL_ANTIALIAS | GL_BLEND | GL_OUTLINE);
    for (int i = 0; i < 8; i++) glSetOutlineColor(i, RGB15(3, 2, 5));   // dark silhouette edges (TNA / Tony Hawk DS: ~25% of edge pixels darker than the body)
    glClearColor(4, 4, 8, 31);
    glClearPolyID(63);
    glClearDepth(0x7FFF);
    glViewport(0, 0, 255, 191);

    caw_init();
#ifdef UNLOCK_ALL
    for (int i = 0; i < UN_COUNT; i++) unlocks[i] = 1;      // test build: show every unlocked place at once
#endif
    tMat = load_tex(tex_mat_bin, 128, 128, 0);
    tApron = load_tex(tex_apron_bin, 256, 32, 0);
    tCrowd = load_tex(tex_crowd_bin, 128, 64, 1);
    tFloor = load_tex(tex_floor_bin, 64, 64, 1);
    tTron = load_tex(tex_tron_bin, 128, 64, 0);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(48, 256.0 / 192.0, 0.05, 40);

    /* The NOTAREAL studio mark on the top screen: every studio game opens on it, and A/START/touch skips it. */
    {
        const u16 *pal = (const u16 *)studio_logop_bin;
        const u8 *ix = (const u8 *)studio_logop_bin + 512;
        lcdSwap();                                     // the 2D framebuffer goes to the top panel for the mark
        for (int i = 0; i < 70; i++) {
            int v = i < 14 ? i * 2 : (i > 58 ? (70 - i) * 31 / 12 : 31);
            if (v < 0) v = 0; if (v > 31) v = 31;
            for (int k = 0; k < 256 * 192; k++) {
                u16 c = pal[ix[k]];
                int r = ((c & 31) * (v + 1)) >> 5, g = (((c >> 5) & 31) * (v + 1)) >> 5, b = (((c >> 10) & 31) * (v + 1)) >> 5;
                sub[k] = (u16)(r | (g << 5) | (b << 10) | BIT(15));
            }
            glMatrixMode(GL_MODELVIEW); glLoadIdentity(); glFlush(0);
            swiWaitForVBlank();
            input_scan();
            if (i > 12 && i < 58 && (keys_down() & (KEY_START | KEY_A | KEY_TOUCH))) break;
        }
        lcdSwap();                                     // the picture goes back to the normal panels
        for (int y = 0; y < 192; y++) fill_rect(sub, 0, y, 256, y + 1, 0);
    }

    /* Title card on the bottom screen while the first block is built (shows straight away at boot). */
    {
        for (int y = 0; y < 192; y++) fill_rect(ui_back, 0, y, 256, y + 1, RGB15(2 + y / 64, 1 + y / 96, 4 + y / 32));
        draw_text_c(ui_back, font_big_bin, 128, 62, "MEMPHIS SIGIL", RGB15(31, 26, 8));
        draw_text_c(ui_back, font_big_bin, 128, 84, "NORTH MEMPHIS", RGB15(28, 28, 30));
        draw_text_c(ui_back, font_ui_bin, 128, 112, "LOADING THE BLOCK...", RGB15(18, 20, 26));
        ui_flip(sub);
    }

    /* MEMPHIS SIGIL: NORTH MEMPHIS - boot straight into the open world. The active save slot (slot 1 at boot)
     * is loaded first, so the saved street and mission progress comes back; QUIT TO TITLE, or LOAD GAME in the
     * in-game save screen, returns here and reloads the active slot. */
    for (;;) { caw_load_slot(caw_active_slot()); world_run(sub, C_JOE); }

#ifdef SCENE_TEST
    { extern void scene_test(u16 *); scene_test(sub); }
#endif
#ifdef WORLD_TEST
    world_run(sub, WORLD_TEST);
#endif
#ifdef INTERIOR_TEST
#ifdef PRELOAD_ALL
    for (int c = 0; c < C_COUNT; c++) cast_look(c);
#endif
    { void interior_run(u16 *, int); interior_run(sub, INTERIOR_TEST); }
#endif
#ifdef SKATE_TEST
    { void skate_test(u16 *); skate_test(sub); }
#endif
#ifdef MATCH_PARTNER
    movein = MATCH_PARTNER;                         // test hook: the partner is at ringside
#endif
#ifdef MATCH_TEST
#ifdef MATCH_ENTRANCE
    { extern int skip_player_entrance; skip_player_entrance = 0; }   // test build: the entrance plays, for a screenshot
#else
    { extern int skip_player_entrance; skip_player_entrance = 1; }
#endif
    match_type = 0; match_run(sub, C_STEVE, C_VIPER);
#endif
#ifdef HOUSE_TEST
    house_run(sub, 0);
#endif
#ifdef WORLD_TEST
    { void world_run(u16 *, int); world_run(sub, WORLD_TEST); }   // test build: straight into a town, as a wrestler
#endif
#ifdef ARCADE_TEST
    { void arcade_test(u16 *, int); arcade_test(sub, ARCADE_TEST); }
#endif
#ifdef ROOM_TEST
    { void room_run(u16 *, int, int, const char *);
#ifdef ROOM_PARTNER
      movein = ROOM_PARTNER; dating = ROOM_PARTNER; apartment = 1; money = 500;
      owned |= (u16)(BIT(SHOP_FOOD) | BIT(SHOP_JEWELRY)); food_days = 7;   // test build: a furnished flat with company
#endif
#ifdef ROOM_DECOR
      apartment = 1; money = 900; owned = (u16)((1u << SHOP_COUNT) - 1); food_days = 7;   // test build: every decoration bought
#endif
#ifndef ROOM_PLAYER
#define ROOM_PLAYER C_STEVE
#endif
#ifdef ROOM_LOCK
#ifndef ROOM_SNACK_DAYS
#define ROOM_SNACK_DAYS 0
#endif
      club_num |= (u8)(BIT(3) | (ROOM_SNACK_DAYS << 4));   // test build: Viper's partner is locked in
#endif
#ifdef ROOM_JOB
      job = ROOM_JOB;   // test build: already hired
#endif
#ifdef ROOM_FAMILY
      for (int i = 0; i < 52; i++) friend_pts[i] = 9;
      love_pts[1] = 9;  // test build: every named person is family, so workplace discounts show
#endif
      room_run(sub, ROOM_PLAYER, ROOM_TEST, NULL); }
#endif
#ifdef HH_TEST
    { extern int has_handheld; has_handheld = 1; }    // test build: the handheld is bought, so its game list can be checked
#endif
    int hot = -1, cam = 0;
#if !defined(SKATE_TEST) && !defined(MATCH_TEST) && !defined(WORLD_TEST) && !defined(SCENE_TEST) && !defined(ARCADE_TEST) && !defined(ROOM_TEST) && !defined(HOUSE_TEST) && !defined(INTERIOR_TEST) && !defined(HH_TEST)
    intro_run(sub);                     // studio mark, the ring, the town, the arcade, the ring again, title card
    slot_picker();
    frame = 0;
#endif
    show_menu(hot);
    bgm_start(0);

    while (1) {
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
        camera(cam);
        draw_scene();
        glFlush(0);
        swiWaitForVBlank();
        frame++;

        input_scan();
        u32 k = keys_down();
        if (k & KEY_TOUCH) {
            touchPosition tp;
            touch_get(&tp);
            for (int i = 0; i < 4; i++) {
                const Button *b = &buttons[i];
                if (tp.px >= b->x && tp.px < b->x + b->w && tp.py >= b->y && tp.py < b->y + b->h) {
                    hot = i;
                    show_menu(hot);
                    if (i == 1) { int pk = pick_wrestler(); if (pk >= 0) { story_run(sub, pk); leave_to_slots_if_asked(); } hot = -1; show_menu(hot); }
                    if (i == 0) { start_match(); hot = -1; show_menu(hot); }
                    if (i == 2) { caw_run(sub); hot = -1; show_menu(hot); }
                    if (i == 3) { int pk = pick_cast(sub, "EXPLORE AS...", ROSTER, ROSTER_N, top_orbit); if (pk >= 0) { world_run(sub, pk); leave_to_slots_if_asked(); } hot = -1; show_menu(hot); }
                }
            }
        }
        if (k & KEY_R) cam = (cam + 1) % 3;
        // buttons work too: D-pad moves the highlight, A opens it
        if (k & (KEY_LEFT | KEY_RIGHT | KEY_UP | KEY_DOWN)) {
            if (hot < 0) hot = 0;
            else if (k & (KEY_LEFT | KEY_UP)) hot = (hot + 3) % 4;
            else hot = (hot + 1) % 4;
            show_menu(hot);
        }
        if ((k & KEY_A) && hot >= 0) {
            int i = hot;
            if (i == 1) { int pk = pick_wrestler(); if (pk >= 0) { story_run(sub, pk); leave_to_slots_if_asked(); } }
            if (i == 0) start_match();
            if (i == 2) caw_run(sub);
            if (i == 3) { int pk = pick_cast(sub, "EXPLORE AS...", ROSTER, ROSTER_N, top_orbit); if (pk >= 0) { world_run(sub, pk); leave_to_slots_if_asked(); } }
            hot = -1; show_menu(hot);
        }
        if (k & KEY_START) { start_match(); hot = -1; show_menu(hot); }
    }
}
