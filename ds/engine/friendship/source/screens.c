// Friendship Bracelets (DS) - the bottom-screen menus: creator, phone, shops, buildings, people, the touch
// bracelet bench (with the turning 3D preview), business, story, map, events, ending and help.
#include "fb.h"
#include "fs_data.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "font_ui_bin.h"
#include "font_big_bin.h"

extern int fb_quit_to_title;

#define C_WHITE RGB15(31, 31, 31)
#define C_GOLD  RGB15(31, 27, 10)
#define C_PINK  RGB15(31, 19, 25)
#define C_DIM   RGB15(20, 21, 27)
#define C_GREEN RGB15(12, 31, 14)
#define C_RED   RGB15(31, 10, 12)

static const char *fl_note;
static u8 pick_mask[FB_NPC_N];

void fbu_pick_reset(void) { memset(pick_mask, 0, sizeof pick_mask); }
int fbu_picked(void) { int n = 0; for (int i = 0; i < FB_NPC_N; i++) if (pick_mask[i]) n++; return n; }
int fbu_end(void) { return 0; }

static void say(const char *s) { snprintf(G.msg, sizeof G.msg, "%s", s); G.msg_t = 900; }

static void scr_bg(const char *title)
{
    u16 *fb = ui_back;
    for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 32, 4 + y / 48, 9 + y / 24));
    for (int y = 0; y < 23; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(25 - y / 2, 4, 12));
    fill_rect(fb, 0, 23, 256, 25, RGB15(29, 23, 7));
    draw_text_fit(fb, font_big_bin, 128, 4, title, RGB15(31, 30, 24), 242);
}

static void draw_row(int r, const char *name, const char *sub, int sel)
{
    u16 *fb = ui_back;
    int y = 30 + r * 18;
    if (sel) { fill_rect(fb, 4, y, 252, y + 17, RGB15(24, 7, 15)); fill_rect(fb, 4, y, 7, y + 17, RGB15(31, 24, 10)); }
    draw_text_fit(fb, font_ui_bin, 70, y + 4, name, sel ? RGB15(31, 30, 24) : RGB15(30, 30, 31), 122);
    if (sub && sub[0]) draw_text_fit(fb, font_ui_bin, 196, y + 4, sub, sel ? RGB15(31, 22, 28) : RGB15(20, 21, 27), 104);
}

// shared list: 7 rows, touch to pick, D-pad + A, L/R page. Returns index or -1.
int fbu_list(const char *title, const char *const *items, const char *const *subs, int n, int *sel_io)
{
    int sel = sel_io ? *sel_io : 0;
    if (sel >= n) sel = n - 1;
    if (sel < 0) sel = 0;
    int redraw = 1, shown_note = 0;
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down();
        int have_note = fl_note && fl_note[0];
        if (kd || have_note != shown_note) redraw = 1;
        int pages = (n + 6) / 7; if (pages < 1) pages = 1;
        int page = sel / 7; if (page >= pages) page = pages - 1;
        int first = page * 7;
        if (redraw) {          // only repaint when the list or its selection changed (the sub screen keeps its image)
            scr_bg(title);
            for (int r = 0; r < 7 && first + r < n; r++) draw_row(r, items[first + r], subs ? subs[first + r] : 0, first + r == sel);
            if (n == 0) draw_text_c(ui_back, font_ui_bin, 128, 66, "NOTHING HERE YET.", C_DIM);
            if (have_note) draw_text_fit(ui_back, font_ui_bin, 128, 160, fl_note, C_PINK, 240);
            if (G.msg[0]) draw_text_fit(ui_back, font_ui_bin, 128, 168, G.msg, RGB15(31, 22, 28), 240);
            {
                char hint[56]; snprintf(hint, sizeof hint, "A: PICK  B: BACK%s", pages > 1 ? "  L/R: PAGE" : "");
                draw_text_fit(ui_back, font_ui_bin, 128, 180, hint, C_DIM, 240);
                if (pages > 1) { char pg[16]; snprintf(pg, sizeof pg, "%d/%d", page + 1, pages); draw_text(ui_back, font_ui_bin, 226, 166, pg, C_GOLD); }
            }
            ui_flip(fb_sub);
            redraw = 0; shown_note = have_note;
        }
        swiWaitForVBlank();
        int tapped = -1;
        if (kd & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            int r = (tp.py - 28) / 18;
            if (tp.py >= 28 && r >= 0 && r < 7 && first + r < n && tp.px > 4 && tp.px < 252) tapped = first + r;
        }
        if (tapped >= 0) { if (sel_io) *sel_io = tapped; sfx(SFX_UI); return tapped; }
        if (n > 0) {
            if (kd & KEY_UP) { sel = sel > 0 ? sel - 1 : n - 1; sfx(SFX_UI); }
            if (kd & KEY_DOWN) { sel = sel + 1 < n ? sel + 1 : 0; sfx(SFX_UI); }
            if (kd & KEY_LEFT) { sel -= 7; if (sel < 0) sel = 0; sfx(SFX_UI); }
            if (kd & KEY_RIGHT) { sel += 7; if (sel >= n) sel = n - 1; sfx(SFX_UI); }
        }
        if (kd & KEY_A) { if (n > 0) { if (sel_io) *sel_io = sel; sfx(SFX_OK); return sel; } }
        if ((kd & (KEY_B | KEY_START)) || n == 0) { if (sel_io) *sel_io = sel; return -1; }
        /* the note only lasts for the first frame after an action */
        if (kd) redraw = 1;
        fl_note = 0;
    }
}

// ---------------------------------------------------------------- helpers for lookups
static int bldg_by_id(const char *id) { for (int i = 0; i < FB_BLDG_N; i++) if (!strcmp(FB_BLDGS[i].id, id)) return i; return -1; }
static const char *hair_names(int i)
{
    static const char *const N[] = { "SHORT", "PONYTAIL", "LONG", "BUN", "CURLY", "BOB", "BRAIDS", "TWIN TAILS", "WAVY", "PIXIE" };
    return N[i % 10];
}
static const char *skin_names(int i)
{
    static const char *const N[] = { "PORCELAIN", "FAIR", "PEACH", "HONEY", "TAN", "BRONZE", "SIENNA", "DEEP", "UMBER" };
    return N[i % 9];
}
static const char *hairc_names(int i)
{
    static const char *const N[] = { "BLACK", "BROWN", "BLONDE", "CHARCOAL", "AUBURN", "SILVER", "CANDY PINK", "COBALT" };
    return N[i % 8];
}
static const char *eye_names(int i)
{
    static const char *const N[] = { "HAZEL", "DARK BROWN", "BLUE", "GREEN", "AMBER" };
    return N[i % 5];
}
static const char *makeup_names(int i)
{
    static const char *const N[] = { "NONE", "NATURAL", "BOLD LIP", "GLITTER", "SMOKY" };
    return N[i % 5];
}
static const char *outfit_names(int i)
{
    static const char *const N[] = { "CASUAL", "DRESS", "SKIRT", "HOODIE", "ELEGANT", "COZY" };
    return N[i % 6];
}
static const char *build_names(int i)
{
    static const char *const N[] = { "SLIM", "LIGHT", "SOFT", "CURVY", "FULL", "PLUSH" };
    return N[i % 6];
}
static const char *height_names(int i)
{
    static const char *const N[] = { "PETITE", "SHORT", "MEDIUM", "TALL", "TALLER", "STATUESQUE" };
    return N[i % 6];
}

// ---------------------------------------------------------------- creator (FB-2)
static FbLookSpec cr;
static int cr_spin, cr_sel;
static void cr_top_cb(void) { creator_top(&cr, cr_spin); }

static void cr_spec_from_G(void)
{
    memset(&cr, 0, sizeof cr);
    cr.female = 1; cr.skin = G.hero_skin; cr.hair = G.hero_hair; cr.hairc = G.hero_hairc; cr.eyes = G.hero_eyes;
    cr.makeup = G.hero_makeup; cr.glasses = G.hero_glasses; cr.nails = G.hero_nails; cr.earrings = G.hero_earrings;
    cr.outfit = G.hero_outfit; cr.shirt = G.hero_shirt; cr.pants = G.hero_pants; cr.shoes = G.hero_shoes;
    cr.height = FB_HO_HEIGHT_LO + (FB_HO_HEIGHT_HI - FB_HO_HEIGHT_LO) * (G.hero_height % 6) / 5.0f;
    cr.build = 0.86f + (G.hero_build % 6) * 0.05f;
    cr.seed = 3; cr.wrist1 = cr.wrist2 = 0;
}
static void cr_spec_to_G(void)
{
    G.hero_skin = cr.skin; G.hero_hair = cr.hair; G.hero_hairc = cr.hairc; G.hero_eyes = cr.eyes;
    G.hero_makeup = cr.makeup; G.hero_glasses = cr.glasses; G.hero_nails = cr.nails; G.hero_earrings = cr.earrings;
    G.hero_outfit = cr.outfit; G.hero_shirt = cr.shirt; G.hero_pants = cr.pants; G.hero_shoes = cr.shoes;
}

static void cr_field_name(int i, char *out, int n)
{
    char nb[20];
    if (i == 0) snprintf(out, n, "NAME: %s", G.hero_name);
    else if (i == 1) { snprintf(out, n, "HAIR: %s", hair_names(cr.hair)); return; }
    else if (i == 2) snprintf(nb, sizeof nb, "%s", hairc_names(cr.hairc));
    else if (i == 3) snprintf(nb, sizeof nb, "%s", skin_names(cr.skin));
    else if (i == 4) snprintf(nb, sizeof nb, "%s", eye_names(cr.eyes));
    else if (i == 5) snprintf(nb, sizeof nb, "%s", makeup_names(cr.makeup));
    else if (i == 6) snprintf(nb, sizeof nb, "%s", outfit_names(cr.outfit));
    else if (i == 7) snprintf(nb, sizeof nb, "%s", FB_COLORS[cr.shirt % FB_COLOR_N].n);
    else if (i == 8) snprintf(nb, sizeof nb, "%s", FB_COLORS[cr.pants % FB_COLOR_N].n);
    else if (i == 9) snprintf(nb, sizeof nb, "%s", FB_COLORS[cr.shoes % FB_COLOR_N].n);
    else if (i == 10) snprintf(nb, sizeof nb, "%s", height_names(G.hero_height));
    else if (i == 11) snprintf(nb, sizeof nb, "%s", build_names(G.hero_build));
    else if (i == 12) snprintf(nb, sizeof nb, "%s", cr.glasses ? "YES" : "NO");
    else if (i == 13) snprintf(nb, sizeof nb, "%s", cr.nails ? FB_HO_NAILS[cr.nails % 6] : "BARE");
    else if (i == 14) snprintf(nb, sizeof nb, "%s", FB_HO_EARRINGS[cr.earrings % 5]);
    else { if (i == 15) { snprintf(out, n, "SURPRISE ME!"); return; } snprintf(nb, sizeof nb, "?"); }
    if (i == 0) return;
    static const char *const LBL[15] = { "", "HAIR", "HAIRCOLOUR", "SKIN", "EYES", "MAKEUP", "OUTFIT", "TOP", "BOTTOM", "SHOES", "HEIGHT", "FIGURE", "GLASSES", "NAILS", "EARRINGS" };
    snprintf(out, n, "%s: %s", LBL[i], nb);
}

static void cr_cycle(int i, int dir)
{
    if (i == 0) { sfx(SFX_UI); return; }
    if (dir == 0) dir = 1;
    if (i == 1) cr.hair = (u8)((cr.hair + dir + 10) % 10);
    else if (i == 2) cr.hairc = (u8)((cr.hairc + dir + 8) % 8);
    else if (i == 3) cr.skin = (u8)((cr.skin + dir + 9) % 9);
    else if (i == 4) cr.eyes = (u8)((cr.eyes + dir + 5) % 5);
    else if (i == 5) cr.makeup = (u8)((cr.makeup + dir + 5) % 5);
    else if (i == 6) cr.outfit = (u8)((cr.outfit + dir + 6) % 6);
    else if (i == 7) cr.shirt = (u8)((cr.shirt + dir + FB_COLOR_N) % FB_COLOR_N);
    else if (i == 8) cr.pants = (u8)((cr.pants + dir + FB_COLOR_N) % FB_COLOR_N);
    else if (i == 9) cr.shoes = (u8)((cr.shoes + dir + FB_COLOR_N) % FB_COLOR_N);
    else if (i == 10) G.hero_height = (u8)((G.hero_height + dir + 6) % 6);
    else if (i == 11) G.hero_build = (u8)((G.hero_build + dir + 6) % 6);
    else if (i == 12) cr.glasses = (u8)!cr.glasses;
    else if (i == 13) cr.nails = (u8)((cr.nails + dir + 6) % 6);
    else if (i == 14) cr.earrings = (u8)((cr.earrings + dir + 5) % 5);
    else if (i == 15) {
        cr.hair = (u8)(fb_rnd() % 10); cr.hairc = (u8)(fb_rnd() % 8); cr.skin = (u8)(fb_rnd() % 9); cr.eyes = (u8)(fb_rnd() % 5);
        cr.makeup = (u8)(fb_rnd() % 5); cr.outfit = (u8)(fb_rnd() % 6); cr.shirt = (u8)(fb_rnd() % FB_COLOR_N); cr.pants = (u8)(fb_rnd() % FB_COLOR_N);
        cr.shoes = (u8)(fb_rnd() % FB_COLOR_N); G.hero_height = (u8)(fb_rnd() % 6); G.hero_build = (u8)(fb_rnd() % 6);
        cr.glasses = (u8)(fb_rnd() % 3 == 0); cr.nails = (u8)(fb_rnd() % 6); cr.earrings = (u8)(fb_rnd() % 5);
    }
    cr.height = FB_HO_HEIGHT_LO + (FB_HO_HEIGHT_HI - FB_HO_HEIGHT_LO) * (G.hero_height % 6) / 5.0f;
    cr.build = 0.86f + (G.hero_build % 6) * 0.05f;
    sfx(SFX_UI);
}

void screens_creator(void)
{
    cr_spec_from_G();
    cr_spin = 0; cr_sel = 0;
    // the title's hyperpop tune keeps playing through the creator (fb_music used to stop it here)
    int redraw = 1;
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down();
        if (kd) redraw = 1;
        touchPosition tp; tp.px = tp.py = 0;
        int is_tap = (kd & KEY_TOUCH) != 0;
        if (is_tap) touch_get(&tp);
        int finish = 0;
        if (kd & KEY_START) finish = 1;
        if (is_tap && tp.py >= 180) finish = 1;
        if (finish) { cr_spec_to_G(); fb_player_look_refresh(); sfx(SFX_OK); return; }
        if (kd & KEY_RIGHT) cr_sel ^= 8;
        if (kd & KEY_LEFT) cr_sel ^= 8;
        if (kd & KEY_UP) cr_sel = (cr_sel & 8) | (((cr_sel & 7) + 7) % 8);
        if (kd & KEY_DOWN) cr_sel = (cr_sel & 8) | (((cr_sel & 7) + 1) % 8);
        int dir = 0;
        if (kd & KEY_A) dir = 1;
        if (kd & (KEY_X | KEY_L)) dir = -1;
        if (kd & KEY_R) dir = 1;
        if (is_tap && tp.py < 180) {
            int c = tp.px >= 128 ? 1 : 0, r = (tp.py - 26) / 19;
            if (tp.py >= 26 && r >= 0 && r < 8) {
                int i = c * 8 + r;
                if (i == cr_sel) dir = 1; else { cr_sel = i; }
            }
        }
        if (cr_sel == 0 && (dir != 0 || (is_tap && tp.py < 180 && ((tp.px >= 128 ? 1 : 0) * 8 + (tp.py - 26) / 19) == 0))) {
            if (keyboard(ui_back, G.hero_name, 12, cr_top_cb)) sfx(SFX_OK);
            redraw = 1;
        } else if (dir != 0) cr_cycle(cr_sel, dir);
        // draw the menu only when it changed: a full 256x192 repaint every frame was half the frame time here
        if (redraw) {
            u16 *fb = ui_back;
            scr_bg("CREATE YOUR DESIGNER");
            for (int i = 0; i < 16; i++) {
                int c = i / 8, r = i % 8, x0 = 4 + c * 126, y0 = 26 + r * 19;
                int sel = i == cr_sel;
                fill_rect(fb, x0, y0, x0 + 122, y0 + 17, sel ? RGB15(26, 8, 16) : RGB15(8, 8, 15));
                fill_rect(fb, x0, y0, x0 + 122, y0 + 1, sel ? RGB15(31, 24, 10) : RGB15(15, 16, 25));
                char lbl[40]; cr_field_name(i, lbl, sizeof lbl);
                draw_text_fit(fb, font_ui_bin, x0 + 61, y0 + 4, lbl, sel ? C_GOLD : C_WHITE, 116);
            }
            fill_rect(fb, 60, 180, 196, 190, RGB15(26, 8, 16));
            draw_text_c(fb, font_ui_bin, 128, 182, "START / TAP: DONE", C_GOLD);
            ui_flip(fb_sub);
            redraw = 0;
        }
        creator_top(&cr, cr_spin);
        cr_spin += 2;
        swiWaitForVBlank();
        fx_tick();
    }
}

// ---------------------------------------------------------------- bracelet bench (FB-3)
static int bead_list[FB_COMP_N], bead_n;
static int bench_cur, bench_spin, bench_sel, bench_bead, bench_bpage;
static void bench_top_cb(void) { bench_top(&G.designs[bench_cur], bench_spin); }

static void bench_collect(void)
{
    bead_n = 0;
    for (int i = 0; i < FB_COMP_N; i++) if (G.inv[i] > 0 && FB_COMPS[i].kind != CK_CORD) bead_list[bead_n++] = i;
}
static int bench_sel_comp(void)
{
    if (bench_bead < 0 || bench_bead >= bead_n) return 255;
    return bead_list[bench_bead];
}
static void bench_place(FbDesign *d, int slot, int comp, int advance)
{
    if (slot < 0 || slot >= d->len) return;
    d->slots[slot] = (u8)comp;
    if (advance) { bench_sel = slot + 1; if (bench_sel >= d->len) bench_sel = 0; }
    sfx(SFX_UI);
}
static int bench_is_empty(const FbDesign *d)
{
    for (int i = 0; i < FB_MAX_SLOTS; i++) if (d->slots[i] != 255) return 0;
    return 1;
}
static void bench_cleanup(void)
{
    while (G.ndesigns > 0) {
        FbDesign *d = &G.designs[G.ndesigns - 1];
        if (d->stock == 0 && d->made_d == 0 && bench_is_empty(d)) { G.ndesigns--; G.prices[G.ndesigns] = 0; }
        else break;
    }
    if (bench_cur >= G.ndesigns) bench_cur = G.ndesigns > 0 ? G.ndesigns - 1 : 0;
}

void screens_bench_open(void) { screens_bench(); }

void screens_bench(void)
{
    if (G.ndesigns == 0) { if (fb_design_new(fb_type_find("friend")) < 0) return; }
    bench_cur = G.ndesigns - 1; bench_spin = 0; bench_sel = 0; bench_bead = 0; bench_bpage = 0;
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down(), kh = keys_held();
        bench_collect();
        if (bench_bead >= bead_n) bench_bead = bead_n ? bead_n - 1 : -1;
        FbDesign *d = &G.designs[bench_cur];
        const FbType *T = &FB_TYPES[d->type];
        FbEval ev = fb_design_eval(d);
        u16 *fb = ui_back;
        scr_bg("BRACELET BENCH");
        int dirty = 0;
        touchPosition tp; tp.px = tp.py = 0;
        int tap = (kd & KEY_TOUCH) != 0;
        if (tap) touch_get(&tp);
        // --- buttons
        static const char *const BA[6] = { "TYPE", "LEN-", "LEN+", "CORD", "CLASP", "PATTERN" };
        static const char *const BB[6] = { "NAME", "ERASE", "NEW", "CRAFT", "CRAFT x5", "BACK" };
        int btn = -1, bdir = 1;
        if (tap) {
            if (tp.py >= 140 && tp.py < 158) { int b = (tp.px - 4) / 41; if (tp.px >= 4 && b >= 0 && b < 6) btn = b; }
            else if (tp.py >= 158 && tp.py < 176) { int b = (tp.px - 4) / 41; if (tp.px >= 4 && b >= 0 && b < 6) btn = 6 + b; }
        }
        if (kd & KEY_A) { if (bench_sel < d->len) bench_place(d, bench_sel, bench_sel_comp(), 1); dirty = 1; }
        if (kd & KEY_LEFT) { bench_sel = bench_sel > 0 ? bench_sel - 1 : d->len - 1; }
        if (kd & KEY_RIGHT) { bench_sel = bench_sel + 1 < d->len ? bench_sel + 1 : 0; }
        if (kd & KEY_UP) { bench_bead = bench_bead > 0 ? bench_bead - 1 : bead_n - 1; bench_bpage = bench_bead >= 0 ? bench_bead / 16 : 0; }
        if (kd & KEY_DOWN) { bench_bead = bench_bead + 1 < bead_n ? bench_bead + 1 : 0; bench_bpage = bench_bead >= 0 ? bench_bead / 16 : 0; }
        if (kd & KEY_L) btn = 0, bdir = -1;
        if (kd & KEY_R) { d->type = (u8)((d->type + 1) % FB_TYPE_N); dirty = 1; }
        if (kd & KEY_X) btn = 5;
        if (kd & KEY_Y) btn = 7;
        if (kd & KEY_SELECT) btn = 11;
        if (kd & KEY_START) btn = 9;
        if (kd & KEY_B) btn = 11;
        if (tap && tp.py < 140) {
            if (tp.py >= 46 && tp.py < 68) {
                int slot = (tp.px - 8) * 2 / 15;
                if (slot >= 0 && slot < d->len) { bench_sel = slot; bench_place(d, slot, bench_sel_comp(), 0); dirty = 1; }
            } else if (tp.py >= 80 && tp.py < 136) {
                int r = (tp.py - 80) / 27, c = (tp.px - 4) / 31;
                if (r >= 0 && r < 2 && c >= 0 && c < 8 && tp.px >= 4) { int k = r * 8 + c; if (k < 16) { int idx = bench_bpage * 16 + k; if (idx < bead_n) bench_bead = idx; } }
            } else if (tp.py >= 68 && tp.py < 80) {
                if (tp.px >= 220 && tp.px < 236) { if (bench_bpage > 0) bench_bpage--; }
                else if (tp.px >= 238) { if ((bench_bpage + 1) * 16 < bead_n) bench_bpage++; }
            }
        }
        if (dirty) bench_cleanup();   // never here: only trims at the end; keep cur valid
        // drag painting
        if ((kh & KEY_TOUCH) && bead_n >= 0) {
            touchPosition dp; touchRead(&dp);
            if (dp.py >= 46 && dp.py < 68 && dp.px >= 8) {
                int slot = (dp.px - 8) * 2 / 15;
                if (slot >= 0 && slot < d->len && d->slots[slot] != (u8)bench_sel_comp()) bench_place(d, slot, bench_sel_comp(), 0);
            }
        }
        // --- buttons act
        if (btn >= 0) {
            if (btn == 0) {   // type
                const FbType *nt;
                d->type = (u8)((d->type + bdir + FB_TYPE_N) % FB_TYPE_N); nt = &FB_TYPES[d->type];
                {
                    const FbType *ot = T; (void)ot;
                    if (d->len < nt->s0) { for (int i = d->len; i < nt->s0 && i < FB_MAX_SLOTS; i++) d->slots[i] = 255; d->len = (u8)(nt->s0 < 1 ? 1 : nt->s0 > FB_MAX_SLOTS ? FB_MAX_SLOTS : nt->s0); }
                    if (d->len > nt->s1) { for (int i = nt->s1; i < d->len; i++) d->slots[i] = 255; d->len = (u8)nt->s1; }
                    if (bench_sel >= d->len) bench_sel = d->len - 1;
                }
                sfx(SFX_UI);
            } else if (btn == 1) { if (d->len > T->s0 && d->len > 1) { d->len--; d->slots[d->len] = 255; if (bench_sel >= d->len) bench_sel = d->len - 1; sfx(SFX_UI); } }
            else if (btn == 2) { if (d->len < T->s1 && d->len < FB_MAX_SLOTS) { d->slots[d->len] = 255; d->len++; sfx(SFX_UI); } }
            else if (btn == 3) {   // cord: next owned cord
                int cur_c = d->cord < FB_COMP_N ? d->cord : 0, found = -1;
                for (int k = 1; k <= FB_COMP_N && found < 0; k++) {
                    int c = (cur_c + k + FB_COMP_N) % FB_COMP_N;
                    if (FB_COMPS[c].kind == CK_CORD && G.inv[c] > 0) found = c;
                }
                if (bdir < 0 && found >= 0) { /* one step back: first owned cord found from the other side */ }
                if (found >= 0) { d->cord = (u16)found; sfx(SFX_UI); }
            }
            else if (btn == 4) { d->clasp = (u8)((d->clasp + 1) % FB_CLASP_N); sfx(SFX_UI); }
            else if (btn == 5) {   // next known pattern, applied with the parts on hand
                int p = d->pat_i != 255 ? (int)d->pat_i : -1;
                for (int k = 0; k < FB_PATTERN_N; k++) {
                    p = (p + 1) % FB_PATTERN_N;
                    if (fb_pattern_known(p)) break;
                }
                if (fb_apply_pattern(d, p)) { d->pat_i = (u8)p; say(FB_PATTERNS[p].n); sfx(SFX_OK); }
                else say("NO LOOSE BEADS TO APPLY A PATTERN.");
            }
            else if (btn == 6) {   // name
                if (keyboard(ui_back, d->name, 17, bench_top_cb)) sfx(SFX_OK);
            }
            else if (btn == 7) { d->slots[bench_sel < d->len ? bench_sel : 0] = 255; sfx(SFX_UI); }
            else if (btn == 8) {   // new draft
                int ni = fb_design_new(d->type);
                if (ni >= 0) { bench_cur = ni; bench_sel = 0; bench_spin = 0; sfx(SFX_OK); }
            }
            else if (btn == 9 || btn == 10) {
                if (fb_craft(d, btn == 9 ? 1 : 5)) { sfx(SFX_CRAFT); bench_spin += 20; }
                else sfx(SFX_SAD);
            }
            else if (btn == 11) {
                bench_cleanup();
                if (G.ndesigns == 0) fb_design_new(fb_type_find("friend"));
                return;
            }
        }
        // --- draw: info line
        {
            char b[64];
            draw_text_fit(fb, font_ui_bin, 128, 26, T->n, C_WHITE, 236);
            snprintf(b, sizeof b, "%s %d   %s   $%d.%02d   %dm   LEN %d/%d", ev.grade, ev.quality, ev.pat[0] ? ev.pat : "freeform", ev.fair_c / 100, ev.fair_c % 100, ev.labor, d->len, T->s1);
            draw_text_fit(fb, font_ui_bin, 128, 36, b, C_GOLD, 240);
        }
        // slots strip
        fill_rect(fb, 6, 46, 250, 68, RGB15(3, 3, 8));
        for (int i = 0; i < FB_MAX_SLOTS; i++) {
            int x0 = 8 + i * 15 / 2, y0 = 49;
            if (i >= d->len) { fill_rect(fb, x0, y0 + 4, x0 + 6, y0 + 11, RGB15(6, 6, 10)); continue; }
            if (d->slots[i] == 255) fill_rect(fb, x0, y0, x0 + 7, y0 + 15, RGB15(11, 11, 17));
            else { const FbComp *c = &FB_COMPS[d->slots[i]]; fill_rect(fb, x0, y0, x0 + 7, y0 + 15, RGB15(c->r >> 3, c->g >> 3, c->b >> 3)); }
            if (i == bench_sel) { fill_rect(fb, x0 - 1, y0 - 1, x0 + 8, y0, C_WHITE); fill_rect(fb, x0 - 1, y0 + 15, x0 + 8, y0 + 16, C_WHITE); fill_rect(fb, x0 - 1, y0, x0, y0 + 15, C_WHITE); fill_rect(fb, x0 + 7, y0, x0 + 8, y0 + 15, C_WHITE); }
        }
        // bead name line + paging
        {
            char b[64];
            int sc = bench_sel_comp();
            if (sc == 255) snprintf(b, sizeof b, "ERASER - TAP A SLOT TO CLEAR IT");
            else snprintf(b, sizeof b, "%s  x%d", FB_COMPS[sc].n, G.inv[sc]);
            draw_text_fit(fb, font_ui_bin, 104, 69, b, C_PINK, 190);
            fill_rect(fb, 220, 68, 235, 79, RGB15(16, 16, 26)); draw_text_c(fb, font_ui_bin, 227, 69, "<", C_WHITE);
            fill_rect(fb, 238, 68, 253, 79, RGB15(16, 16, 26)); draw_text_c(fb, font_ui_bin, 245, 69, ">", C_WHITE);
        }
        // bead palette
        for (int k = 0; k < 16; k++) {
            int idx = bench_bpage * 16 + k, r = k / 8, c = k % 8, x0 = 4 + c * 31, y0 = 80 + r * 27;
            fill_rect(fb, x0, y0, x0 + 29, y0 + 25, RGB15(8, 8, 15));
            if (idx >= bead_n) continue;
            const FbComp *cc = &FB_COMPS[bead_list[idx]];
            fill_rect(fb, x0 + 4, y0 + 2, x0 + 25, y0 + 13, RGB15(cc->r >> 3, cc->g >> 3, cc->b >> 3));
            char q[12]; snprintf(q, sizeof q, "x%d", G.inv[bead_list[idx]]);
            draw_text_c(fb, font_ui_bin, x0 + 15, y0 + 14, q, C_DIM);
            if (idx == bench_bead) { fill_rect(fb, x0, y0, x0 + 29, y0 + 1, C_GOLD); fill_rect(fb, x0, y0 + 24, x0 + 29, y0 + 25, C_GOLD); fill_rect(fb, x0, y0, x0 + 1, y0 + 25, C_GOLD); fill_rect(fb, x0 + 28, y0, x0 + 29, y0 + 25, C_GOLD); }
        }
        // buttons
        for (int i = 0; i < 12; i++) {
            int r = i / 6, c = i % 6, x0 = 4 + c * 41, y0 = 140 + r * 18;
            fill_rect(fb, x0, y0, x0 + 40, y0 + 17, RGB15(18, 8, 15));
            fill_rect(fb, x0, y0, x0 + 40, y0 + 1, RGB15(31, 22, 12));
            draw_text_fit(fb, font_ui_bin, x0 + 20, y0 + 4, i < 6 ? BA[i] : BB[i - 6], RGB15(31, 28, 24), 38);
        }
        draw_text_fit(fb, font_ui_bin, 128, 179, G.msg[0] ? G.msg : "TAP A SLOT OR DRAG TO PAINT. PAD: < > SLOT, ^ v BEAD, A PLACE", C_GOLD, 242);
        ui_flip(fb_sub);
        bench_top(d, bench_spin);
        bench_spin += 2;
        swiWaitForVBlank();
        fx_tick();
    }
}

// ---------------------------------------------------------------- bag & shops (FB-5)
static void screens_bag(void)
{
    int page = 0, sel = 0;
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down();
        static int idx[FB_COMP_N]; int n = 0;
        for (int i = 0; i < FB_COMP_N; i++) if (G.inv[i] > 0) idx[n++] = i;
        int pages = (n + 6) / 7; if (pages < 1) pages = 1;
        if (page >= pages) page = pages - 1;
        int first = page * 7;
        if (sel >= n) sel = n ? n - 1 : 0;
        scr_bg("MY BAG");
        static char nb[8][32], sb[8][40]; const char *it[8], *su[8];
        for (int r = 0; r < 7 && first + r < n; r++) {
            const FbComp *c = &FB_COMPS[idx[first + r]];
            snprintf(nb[r], 32, "%s", c->n);
            snprintf(sb[r], 40, "x%d  $%d.%02d", G.inv[idx[first + r]], c->cents / 100, c->cents % 100);
            it[r] = nb[r]; su[r] = sb[r];
            draw_row(r, it[r], su[r], first + r == sel);
        }
        if (!n) draw_text_c(ui_back, font_ui_bin, 128, 60, "YOUR BAG IS EMPTY. VISIT THE SHOPS!", C_DIM);
        { char b[64]; snprintf(b, sizeof b, "CASH $%d.%02d   ENERGY %d   PARTS %d", G.money_c / 100, G.money_c % 100, G.energy, n); draw_text_c(ui_back, font_ui_bin, 128, 160, b, C_GREEN); }
        if (G.msg[0]) draw_text_fit(ui_back, font_ui_bin, 128, 170, G.msg, C_PINK, 242);
        draw_text_c(ui_back, font_ui_bin, 128, 180, "A: SELL 1   X: SELL 5   L/R: PAGE   B: BACK", C_DIM);
        if (pages > 1) { char pg[12]; snprintf(pg, sizeof pg, "%d/%d", page + 1, pages); draw_text(ui_back, font_ui_bin, 228, 30, pg, C_GOLD); }
        ui_flip(fb_sub);
        swiWaitForVBlank();
        int act = 0, qty = 1;
        if (kd & KEY_UP) sel = sel > 0 ? sel - 1 : (n ? n - 1 : 0);
        if (kd & KEY_DOWN) sel = n ? (sel + 1) % n : 0;
        if (kd & KEY_LEFT) { if (page > 0) page--; }
        if (kd & KEY_RIGHT) { if (page + 1 < pages) page++; }
        if (kd & KEY_A) act = 1;
        if (kd & KEY_X) { act = 1; qty = 5; }
        if (kd & KEY_TOUCH) { touchPosition tp; touch_get(&tp); int r = (tp.py - 28) / 18; if (tp.py >= 28 && r >= 0 && r < 7 && first + r < n && tp.px > 4 && tp.px < 252) { sel = first + r; act = 1; } }
        if (kd & (KEY_B | KEY_START)) return;
        if (act && n > 0) { char m[64]; fb_sell_comp(idx[sel], qty, m, sizeof m); say(m); if (G.inv[idx[sel]] <= 0) page = 0; }
        page = sel / 7;
    }
}

void screens_shop(int bldg)
{
    const FbBldg *b = &FB_BLDGS[bldg];
    int sel = 0;
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down();
        FbStock st[48]; int n = fb_shop_stock(bldg, st, 48);
        if (sel >= n) sel = n ? n - 1 : 0;
        scr_bg(b->n);
        for (int r = 0; r < 7 && r < n; r++) {
            const FbComp *c = &FB_COMPS[st[r].comp];
            char sb[40];
            int left = st[r].qty - st[r].used; if (left < 0) left = 0;
            snprintf(sb, sizeof sb, "$%d.%02d  x%d", st[r].price / 100, st[r].price % 100, left);
            draw_row(r, c->n, sb, r == sel);
        }
        if (!n) draw_text_c(ui_back, font_ui_bin, 128, 60, "SOLD OUT UNTIL TOMORROW.", C_DIM);
        { char t[64]; snprintf(t, sizeof t, "CASH $%d.%02d   ENERGY %d", G.money_c / 100, G.money_c % 100, G.energy); draw_text_c(ui_back, font_ui_bin, 128, 160, t, C_GREEN); }
        if (G.msg[0]) draw_text_fit(ui_back, font_ui_bin, 128, 169, G.msg, C_PINK, 242);
        draw_text_c(ui_back, font_ui_bin, 128, 180, "A: BUY 1   X: BUY 5   B: LEAVE", C_DIM);
        ui_flip(fb_sub);
        swiWaitForVBlank();
        int act = 0, qty = 1;
        if (kd & KEY_UP) sel = sel > 0 ? sel - 1 : (n ? n - 1 : 0);
        if (kd & KEY_DOWN) sel = n ? (sel + 1) % n : 0;
        if (kd & KEY_A) act = 1;
        if (kd & KEY_X) { act = 1; qty = 5; }
        if (kd & KEY_TOUCH) { touchPosition tp; touch_get(&tp); int r = (tp.py - 28) / 18; if (tp.py >= 28 && r >= 0 && r < 7 && r < n && tp.px > 4 && tp.px < 252) { sel = r; act = 1; } }
        if (kd & (KEY_B | KEY_START)) return;
        if (act && n > 0) { char m[80]; fb_buy(bldg, st[sel].comp, qty, m, sizeof m); say(m); sfx(SFX_COIN); }
    }
}

// ---------------------------------------------------------------- people (FB-4)
static int screens_pick_design(const char *title)
{
    int sel = 0;
    static char nb[FB_MAX_DESIGNS][24], sb[FB_MAX_DESIGNS][40]; const char *it[FB_MAX_DESIGNS], *su[FB_MAX_DESIGNS];
    while (1) {
        int n = 0, map[FB_MAX_DESIGNS];
        for (int i = 0; i < G.ndesigns; i++) {
            const FbDesign *d = &G.designs[i];
            if (!d->made_d && !d->stock) continue;
            FbEval ev = fb_design_eval(d);
            snprintf(nb[n], 24, "%s", d->name);
            snprintf(sb[n], 40, "Q%d %s $%d.%02d x%d", ev.quality, ev.grade, fb_design_price(d) / 100, fb_design_price(d) % 100, d->stock);
            it[n] = nb[n]; su[n] = sb[n]; map[n] = i; n++;
        }
        if (sel >= n) sel = n ? n - 1 : 0;
        int r = fbu_list(title, it, su, n, &sel);
        if (r < 0) return -1;
        return map[r];
    }
}

void screens_npc_gift(int npc, int sell)
{
    int sel = 0;
    while (1) {
        static char nb[FB_MAX_DESIGNS][24], sb[FB_MAX_DESIGNS][40]; const char *it[FB_MAX_DESIGNS], *su[FB_MAX_DESIGNS];
        int n = 0, map[FB_MAX_DESIGNS];
        for (int i = 0; i < G.ndesigns; i++) {
            const FbDesign *d = &G.designs[i];
            if (d->stock < 1) continue;
            FbEval ev = fb_design_eval(d);
            int lvl = 0; fb_taste(npc, d, &lvl);
            static const char *const TN[4] = { "DISLIKES", "OK", "LIKES", "LOVES" };
            snprintf(nb[n], 24, "%s", d->name);
            snprintf(sb[n], 40, "%s %s $%d.%02d", TN[lvl], ev.grade, fb_design_price(d) / 100, fb_design_price(d) % 100);
            it[n] = nb[n]; su[n] = sb[n]; map[n] = i; n++;
        }
        if (sel >= n) sel = n ? n - 1 : 0;
        char title[48];
        if (sell) snprintf(title, sizeof title, "SELL TO %s", FB_NPCS[npc].n);
        else snprintf(title, sizeof title, "GIFT FOR %s", FB_NPCS[npc].n);
        int r = fbu_list(title, it, su, n, &sel);
        if (r < 0) return;
        char m[110];
        if (sell) fb_sell_to_friend(npc, map[r], m, sizeof m); else fb_gift(npc, map[r], m, sizeof m);
        say(m);
        sfx(sell ? SFX_CASH : SFX_HAPPY);
    }
}

void screens_npc(int npc)
{
    const FbNpc *n = &FB_NPCS[npc];
    int sel = 0;
    while (1) {
        fl_note = n->about;
        char title[48]; snprintf(title, sizeof title, "%s - %s %d", n->n, FB_STAGES[G.rel[npc].stage], (int)(G.rel[npc].score + .5f));
        static char sub0[40];
        const char *it[9], *su[9];
        int a = 0;
        it[a] = "CHAT"; snprintf(sub0, sizeof sub0, "%s", FB_CIRCLES[n->circle].n); su[a++] = sub0;
        it[a] = "HANG OUT"; su[a++] = "90 MIN";
        it[a] = "LEARN FROM THEM"; su[a++] = "NEEDS FRIEND STAGE";
        it[a] = "HELP THEM OUT"; su[a++] = "60 MIN";
        it[a] = "GIVE A GIFT"; su[a++] = "A BRACELET YOU MADE";
        it[a] = "OFFER A PIECE FOR SALE"; su[a++] = "";
        it[a] = "INVITE TO MY SHOP"; su[a++] = "";
        it[a] = "ABOUT THEM"; su[a++] = "";
        it[a] = "BACK"; su[a++] = "";
        int r = fbu_list(title, it, su, a, &sel);
        fl_note = 0;
        if (r < 0 || r == 8) return;
        char m[128];
        switch (r) {
        case 0: fb_talk(npc, 0, m, sizeof m); say(m); sfx(SFX_UI); break;
        case 1: fb_talk(npc, 1, m, sizeof m); say(m); sfx(SFX_HAPPY); break;
        case 2: fb_talk(npc, 2, m, sizeof m); say(m); sfx(SFX_OK); break;
        case 3: fb_talk(npc, 4, m, sizeof m); say(m); sfx(SFX_UI); break;
        case 4: screens_npc_gift(npc, 0); break;
        case 5: screens_npc_gift(npc, 1); break;
        case 6: fb_talk(npc, 3, m, sizeof m); say(m); sfx(SFX_UI); break;
        case 7: fb_major_beat(npc, m, sizeof m); say(m); fl_note = m; break;
        default: break;
        }
    }
}

static void screens_people(void)
{
    int sel = 0;
    static char nb[FB_NPC_N][24], sb[FB_NPC_N][40]; const char *it[FB_NPC_N], *su[FB_NPC_N];
    for (int i = 0; i < FB_NPC_N; i++) {
        snprintf(nb[i], 24, "%s", FB_NPCS[i].n);
        snprintf(sb[i], 40, "%s %s", FB_CIRCLES[FB_NPCS[i].circle].n, G.rel[i].met ? FB_STAGES[G.rel[i].stage] : "NOT MET");
        it[i] = nb[i]; su[i] = sb[i];
    }
    while (1) {
        int r = fbu_list("PEOPLE OF FRIENDSHIP TOWN", it, su, FB_NPC_N, &sel);
        if (r < 0) return;
        screens_npc(r);
    }
}

// ---------------------------------------------------------------- business (FB-6)
static void screens_upgrade(void)
{
    int sel = 0;
    while (1) {
        static char sb[8][48]; const char *it[FB_VENUE_N], *su[FB_VENUE_N];
        for (int i = 0; i < FB_VENUE_N; i++) {
            const FbVenue *v = &FB_VENUES[i];
            it[i] = v->n;
            if ((int)G.venue == i) snprintf(sb[i], 48, "CURRENT");
            else { char why[44]; if (fb_venue_req(v, why, sizeof why)) snprintf(sb[i], 48, "RENT $%d/WK", v->rent); else snprintf(sb[i], 48, "%s", why); }
            su[i] = sb[i];
        }
        int r = fbu_list("BUSINESS STAGES", it, su, FB_VENUE_N, &sel);
        if (r < 0) return;
        char m[96]; fb_upgrade_venue(r, m, sizeof m); say(m); fl_note = FB_VENUES[r].about; sfx(SFX_COIN);
    }
}
static void screens_decor(void)
{
    const FbVenue *v = fb_venue();
    int sel = 0;
    while (1) {
        static char sb[12][48]; const char *it[12], *su[12];
        int n = 0;
        for (int k = 0; k < v->nsetup && k < 12; k++) {
            int di = -1; for (int i = 0; i < FB_DECOR_N; i++) if (!strcmp(FB_DECOR[i].n, v->setup[k])) di = i;
            if (di < 0) continue;
            it[n] = FB_DECOR[di].n;
            if (G.setup & (1u << di)) snprintf(sb[n], 48, "OWNED");
            else snprintf(sb[n], 48, "$%d.%02d", FB_DECOR[di].cents / 100, FB_DECOR[di].cents % 100);
            su[n] = sb[n]; n++;
        }
        if (sel >= n) sel = n ? n - 1 : 0;
        int r = fbu_list(v->n, it, su, n, &sel);
        if (r < 0) return;
        int di = -1; for (int i = 0; i < FB_DECOR_N; i++) if (!strcmp(FB_DECOR[i].n, it[r])) di = i;
        if (di >= 0) { char m[80]; fb_decorate(di, m, sizeof m); say(m); }
    }
}
static void screens_offers(void)
{
    int sel = 0;
    while (1) {
        static char nb[6][44], sb[6][44]; const char *it[6], *su[6];
        int n = 0;
        /* the two list columns are 122 and 104 px: the brief goes in the name column and the short form
           (first name, pieces, quality, pay, due day) in the sub column, so neither is squeezed */
        for (int i = 0; i < G.noffers && n < 6; i++) {
            const FbOffer *o = &G.offers[i]; const char *cn = FB_NPCS[o->client].n; char fn[14]; int k = 0;
            while (cn[k] && cn[k] != ' ' && k < 11) { fn[k] = cn[k]; k++; } fn[k] = 0;
            snprintf(nb[n], 44, "%s", FB_COMMKINDS[o->kind].n);
            snprintf(sb[n], 44, "%s x%d Q%d $%d d%d", fn, o->count, o->minq, o->pay, o->due);
            it[n] = nb[n]; su[n] = sb[n]; n++;
        }
        for (int i = 0; i < G.nactive && n < 6; i++) {
            const FbOffer *o = &G.active[i]; const char *cn = FB_NPCS[o->client].n; char fn[14]; int k = 0;
            while (cn[k] && cn[k] != ' ' && k < 11) { fn[k] = cn[k]; k++; } fn[k] = 0;
            snprintf(nb[n], 44, "ORDER %s", FB_COMMKINDS[o->kind].n);
            snprintf(sb[n], 44, "%s x%d Q%d $%d d%d", fn, o->count, o->minq, o->pay, o->due);
            it[n] = nb[n]; su[n] = sb[n]; n++;
        }
        if (sel >= n) sel = n ? n - 1 : 0;
        int r = fbu_list("COMMISSIONS & ORDERS", it, su, n, &sel);
        if (r < 0) return;
        char m[110];
        if (r < G.noffers) fb_accept_offer(r, m, sizeof m); else fb_deliver_offer(r - G.noffers, m, sizeof m);
        say(m); fl_note = 0;
    }
}
static void screens_rivals(void)
{
    int sel = 0;
    while (1) {
        static char sb[6][44]; const char *it[6], *su[6];
        for (int i = 0; i < FB_RIVAL_N; i++) {
            it[i] = FB_RIVALS[i].n;
            snprintf(sb[i], 44, "SKILL %d  RESPECT %d/6", FB_RIVALS[i].skill, G.rival_respect[i]);
            su[i] = sb[i];
        }
        int r = fbu_list("RIVALS & COLLABS", it, su, FB_RIVAL_N, &sel);
        if (r < 0) return;
        char m[128]; fb_rival_collab(r, m, sizeof m); say(m); fl_note = FB_RIVALS[r].about;
    }
}
static void screens_contest_today(void)
{
    FbEvt ev[FB_EV_MAX]; int n = fb_events_today(ev, FB_EV_MAX), k = -1;
    for (int i = 0; i < n; i++) if (ev[i].kind == 4) { k = i; break; }
    if (k < 0) { say("NO CONTEST TODAY. CHECK THE EVENTS LIST."); return; }
    int di = screens_pick_design("PICK A CONTEST PIECE");
    if (di < 0) return;
    char m[96]; fb_contest(di, ev[k].theme ? ev[k].theme : FB_STYLES[G.trend], m, sizeof m); say(m); sfx(SFX_HAPPY);
}
void screens_business(void)
{
    int sel = 0;
    while (1) {
        const char *it[10]; int acts[10]; int n = 0;
        const FbVenue *v = fb_venue();
        it[n] = "OPEN SHOP TODAY"; acts[n++] = 0;
        it[n] = "UPGRADE VENUE"; acts[n++] = 1;
        it[n] = "DECORATE VENUE"; acts[n++] = 2;
        it[n] = "HIRE STAFF"; acts[n++] = 3;
        it[n] = "COMMISSIONS & ORDERS"; acts[n++] = 4;
        it[n] = "TODAY'S DESIGN CONTEST"; acts[n++] = 5;
        it[n] = "RIVALS & COLLABS"; acts[n++] = 6;
        it[n] = "BUSINESS REPORT"; acts[n++] = 7;
        it[n] = "BACK"; acts[n++] = 8;
        static char sb[10][44]; const char *su[10];
        for (int i = 0; i < n; i++) sb[i][0] = 0;
        snprintf(sb[0], 44, "%s", v->n);
        snprintf(sb[1], 44, "STAGE %d", v->stage);
        snprintf(sb[2], 44, "DECOR %d", (int)(fb_decor_score() * 100));
        snprintf(sb[3], 44, "%d/%d", G.nstaff, FB_MAX_STAFF);
        snprintf(sb[4], 44, "%d NEW %d ORDERS", G.noffers, G.nactive);
        snprintf(sb[7], 44, "REP %d", G.rep_c / 100);
        for (int i = 0; i < n; i++) su[i] = sb[i];
        int r = fbu_list("BUSINESS", it, su, n, &sel);
        if (r < 0) return;
        char m[128];
        switch (acts[r]) {
        case 0: fb_open_shop(m, sizeof m); say(m); fl_note = 0; sfx(SFX_CASH); break;
        case 1: screens_upgrade(); fl_note = 0; break;
        case 2: screens_decor(); fl_note = 0; break;
        case 3: fb_hire(m, sizeof m); say(m); fl_note = 0; break;
        case 4: screens_offers(); fl_note = 0; break;
        case 5: screens_contest_today(); fl_note = 0; break;
        case 6: screens_rivals(); fl_note = 0; break;
        case 7: { static char info[120]; snprintf(info, sizeof info, "%s: %s Rent $%d/wk, traffic %d, %d staff, decor score %d.", v->n, v->about, v->rent, v->traffic, G.nstaff, (int)(fb_decor_score() * 100)); say(info); fl_note = info; break; }
        default: fl_note = 0; return;
        }
    }
}
static void screens_upgrades(void)
{
    int sel = 0;
    while (1) {
        static char sb[8][44]; const char *it[8], *su[8];
        for (int i = 0; i < FB_UPGRADE_N; i++) {
            it[i] = FB_UPGRADES[i].n;
            if (G.home & (1u << i)) snprintf(sb[i], 44, "OWNED");
            else snprintf(sb[i], 44, "$%d  %s", FB_UPGRADES[i].cost, FB_UPGRADES[i].effect);
            su[i] = sb[i];
        }
        int r = fbu_list("HOME & STUDIO UPGRADES", it, su, FB_UPGRADE_N, &sel);
        if (r < 0) return;
        char m[96]; fb_buy_upgrade(r, m, sizeof m); say(m); fl_note = 0; sfx(SFX_COIN);
    }
}
static void screens_host(void)
{
    const FbHomeType *ht = fb_home_type();
    int sel = 0, count = 0;
    int invited[24]; int ni = 0;
    fbu_pick_reset();
    while (1) {
        char title[48]; snprintf(title, sizeof title, "HOST A GATHERING %d/%d", ni, ht->cap);
        static char nb[FB_NPC_N][24], sb[FB_NPC_N][32]; const char *it[FB_NPC_N], *su[FB_NPC_N];
        for (int i = 0; i < FB_NPC_N; i++) {
            snprintf(nb[i], 24, "%s%s", pick_mask[i] ? "+ " : "  ", FB_NPCS[i].n);
            snprintf(sb[i], 32, "%s", G.rel[i].met ? FB_STAGES[G.rel[i].stage] : "NOT MET");
            it[i] = nb[i]; su[i] = sb[i];
        }
        (void)count;
        int r = fbu_list(title, it, su, FB_NPC_N, &sel);
        if (r < 0) break;
        if (pick_mask[r]) { pick_mask[r] = 0; ni--; }
        else if (ni < ht->cap) { pick_mask[r] = 1; invited[ni++] = r; }
        else say("YOUR HOME IS FULL. UNPICK SOMEONE OR UPGRADE.");
    }
    if (ni >= 2) {
        char m[128]; fb_host(invited, ni, m, sizeof m); say(m); sfx(SFX_HAPPY);
    } else say("NEED AT LEAST TWO GUESTS.");
    fbu_pick_reset();
}

// ---------------------------------------------------------------- events
void screens_events(void)
{
    int sel = 0;
    while (1) {
        FbEvt ev[FB_EV_MAX]; int ne = fb_events_today(ev, FB_EV_MAX);
        static char sb[FB_EV_MAX][48]; const char *it[FB_EV_MAX], *su[FB_EV_MAX];
        for (int i = 0; i < ne; i++) {
            it[i] = ev[i].n;
            /* short place name (at most 13 characters, cut at a word gap) and 24-hour range, e.g. "Bead Barn 17-19" */
            int bi = bldg_by_id(ev[i].at); const char *pl = bi >= 0 ? FB_BLDGS[bi].n : ev[i].at; char sp[14]; int k = 0;
            while (pl[k] && k < 13) { sp[k] = pl[k]; k++; }
            if (pl[k]) { while (k > 0 && sp[k - 1] != ' ') k--; if (k == 0) k = 11; }
            while (k > 0 && sp[k - 1] == ' ') k--;
            sp[k] = 0;
            snprintf(sb[i], 48, "%s %d-%d", sp, ev[i].from, ev[i].to);
            su[i] = sb[i];
        }
        if (sel >= ne) sel = ne ? ne - 1 : 0;
        int r = fbu_list("TODAY'S EVENTS", it, su, ne, &sel);
        if (r < 0) return;
        char m[128];
        if (ev[r].kind == 4 || ev[r].kind == 7) {
            if (ev[r].kind == 7) { fb_exhibit(m, sizeof m); say(m); }
            else { int di = screens_pick_design("PICK A CONTEST PIECE"); if (di >= 0) { fb_contest(di, ev[r].theme ? ev[r].theme : FB_STYLES[G.trend], m, sizeof m); say(m); sfx(SFX_HAPPY); } }
        } else { fb_attend_event(&ev[r], m, sizeof m); say(m); sfx(SFX_HAPPY); }
    }
}

// ---------------------------------------------------------------- story & endings (FB-8)
static void draw_par(int *y, const char *text, u16 col, int indent, int maxw)
{
    char line[128]; int len = 0;
    const char *p = text;
    while (*p) {
        while (*p == ' ') p++;
        const char *w = p; while (*p && *p != ' ') p++;
        int wl = (int)(p - w);
        if (len + wl + 1 > 120) wl = 120 - len - 1 > 0 ? 120 - len - 1 : 0;
        char word[128]; memcpy(word, w, wl); word[wl] = 0;
        char cand[128]; if (len) snprintf(cand, sizeof cand, "%s %s", line, word); else snprintf(cand, sizeof cand, "%s", word);
        if (text_width(font_ui_bin, cand) > maxw && len) {
            draw_text(ui_back, font_ui_bin, indent, *y, line, col);
            *y += 11; len = 0;
            snprintf(line, sizeof line, "%s", word); len = (int)strlen(line);
        } else { snprintf(line, sizeof line, "%s", cand); len = (int)strlen(line); }
    }
    if (len) { draw_text(ui_back, font_ui_bin, indent, *y, line, col); *y += 11; }
}

void screens_ending(void)
{
    if (G.chapter < 8) { say("FINISH ALL 8 CHAPTERS TO REACH AN ENDING."); return; }
    const FbEnding *e = &FB_ENDINGS[G.ending < FB_ENDING_N ? G.ending : 0];
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down();
        scr_bg("ENDING");
        int y = 32;
        draw_text_c(ui_back, font_big_bin, 128, y, e->n, C_GOLD); y += 20;
        draw_par(&y, e->about, C_WHITE, 10, 236);
        y += 4;
        char b[80];
        snprintf(b, sizeof b, "MONEY EARNED $%d   REPUTATION %d", G.earned_c / 100, G.rep_c / 100); draw_par(&y, b, C_PINK, 10, 236);
        snprintf(b, sizeof b, "PIECES MADE %d   GIFTS %d   CONTESTS %d   CHAPTERS 8/8", G.handmade, G.gifts, G.contests); draw_par(&y, b, C_DIM, 10, 236);
        snprintf(b, sizeof b, "BUSINESS: %s   FRIENDS %d", fb_venue()->n, fb_friends_at(3)); draw_par(&y, b, C_DIM, 10, 236);
        draw_text_c(ui_back, font_ui_bin, 128, 180, "A / B: CONTINUE", C_GOLD);
        ui_flip(fb_sub);
        swiWaitForVBlank();
        if (kd & (KEY_A | KEY_B | KEY_START | KEY_TOUCH)) return;
    }
}

void screens_story(void)
{
    int sel = 0;
    while (1) {
        int r = -1;
        if (G.chapter >= 8) {
            const char *it[4] = { "VIEW YOUR ENDING", "EXHIBIT THE COLLECTION", "BACK" };
            r = fbu_list("STORY COMPLETE", it, 0, 3, &sel);
            if (r == 0) { screens_ending(); continue; }
            if (r == 1) { char m[96]; fb_exhibit(m, sizeof m); say(m); }
        } else {
            const char *it[4] = { "EXHIBIT THE COLLECTION", "BACK" };
            r = fbu_list("STORY & CHAPTERS", it, 0, 2, &sel);
            if (r == 0) { char m[96]; fb_exhibit(m, sizeof m); say(m); continue; }
        }
        if (r < 0) break;
    }
    // the chapter page
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down();
        scr_bg(G.chapter < 8 ? "STORY & CHAPTERS" : "STORY COMPLETE");
        int y = 30; char b[120];
        if (G.chapter < 8) {
            snprintf(b, sizeof b, "CHAPTER %d/8: %s", G.chapter + 1, FB_CHAPTERS[G.chapter].n);
            draw_text_fit(ui_back, font_big_bin, 128, y, b, C_GOLD, 240); y += 16;
            snprintf(b, sizeof b, "GOAL: %s", FB_CHAPTERS[G.chapter].goal);
            draw_par(&y, b, C_WHITE, 8, 240);
        } else {
            const FbEnding *e = &FB_ENDINGS[G.ending < FB_ENDING_N ? G.ending : 0];
            snprintf(b, sizeof b, "ENDING: %s", e->n); draw_text_fit(ui_back, font_big_bin, 128, y, b, C_GOLD, 240); y += 15;
            draw_par(&y, e->about, C_WHITE, 8, 240);
        }
        y += 2;
        snprintf(b, sizeof b, "DAY %d   $%d.%02d   REP %d   ENERGY %d   CHAPTER %d/8", G.day, G.money_c / 100, G.money_c % 100, G.rep_c / 100, G.energy, G.chapter);
        draw_par(&y, b, C_PINK, 8, 240);
        int sig = fb_signature_style(), col = fb_collection_style();
        snprintf(b, sizeof b, "SIGNATURE STYLE: %s", sig >= 0 ? FB_STYLES[sig] : "NOT YET (TEACH/MAKE 5 IN ONE STYLE)");
        draw_par(&y, b, C_DIM, 8, 240);
        snprintf(b, sizeof b, "COLLECTION: %s", col >= 0 ? FB_STYLES[col] : "NONE YET (5 PIECES IN ONE STYLE)");
        draw_par(&y, b, C_DIM, 8, 240);
        snprintf(b, sizeof b, "FRIENDS: %d FRIENDLY, %d FRIEND, %d CLOSE, %d BEST", fb_friends_at(2), fb_friends_at(3), fb_friends_at(4), fb_friends_at(5));
        draw_par(&y, b, C_DIM, 8, 240);
        snprintf(b, sizeof b, "BUSINESS: %s   ORDERS %d   CONTESTS %d", fb_venue()->n, G.done_comm, G.contests);
        draw_par(&y, b, C_DIM, 8, 240);
        const FbEnding *e = G.chapter >= 8 ? &FB_ENDINGS[G.ending < FB_ENDING_N ? G.ending : 0] : 0;
        snprintf(b, sizeof b, "ENDING: %s", e ? e->n : "FINISH ALL CHAPTERS");
        draw_par(&y, b, C_GOLD, 8, 240);
        draw_text_c(ui_back, font_ui_bin, 128, 180, G.chapter >= 8 ? "A: VIEW ENDING  B: BACK" : "B: BACK", C_DIM);
        ui_flip(fb_sub);
        swiWaitForVBlank();
        if (G.chapter >= 8 && (kd & KEY_A)) screens_ending();
        if (kd & (KEY_B | KEY_START | KEY_TOUCH)) return;
    }
}

void screens_help(void)
{
    static const char *const PAGES[] = {
        "WELCOME TO FRIENDSHIP TOWN! WALK WITH THE D-PAD, HOLD R TO RUN, TURN WITH LEFT/RIGHT ON THE CAMERA. A TALKS OR ENTERS A DOOR. START OPENS YOUR PHONE MENU.",
        "MAKE BRACELETS AT THE WORKBENCH: PICK A TYPE, LENGTH, CORD, CLASP AND BEADS, THEN CRAFT. THE SCORE SHOWS QUALITY, PATTERN, FAIR PRICE AND LABOR TIME. SELL TO SHOPS, FRIENDS AND AT YOUR STALL.",
        "PEOPLE: CHAT, HANG OUT, HELP AND GIVE GIFTS TO GROW FRIENDSHIPS. A FRIEND WHO LOVES A BRACELET WEARS IT ON THEIR WRIST. EACH CIRCLE TEACHES A STYLE AND HAS ITS OWN EVENTS.",
        "EIGHT DISTRICTS ARE ON THE MAP: TOWN SQUARE, SHOPPING STREET, GALLERIES, BOUTIQUES, SEASIDE, HISTORY QUARTER, MALL HALL AND GEM ROW. SOME NEED REPUTATION TO ENTER.",
        "BUSINESS: RENT A STALL, KIOSK, BOUTIQUE OR DESIGNER SHOP, DECORATE IT, HIRE STAFF, FILL COMMISSIONS AND ENTER CONTESTS. YOUR SAVE IS VERSIONED AND KEPT TWICE ON THE CARTRIDGE.",
        "THANK YOU FOR PLAYING! THE STORY HAS 8 CHAPTERS AND 8 ENDINGS. SAVE OFTEN - THE SLEEP OPTION SAVES FOR YOU."
    };
    int page = 0;
    while (1) {
        frame++;
        input_scan();
        u32 kd = keys_down();
        scr_bg("HOW TO PLAY");
        int y = 32; draw_par(&y, PAGES[page], C_WHITE, 10, 236);
        char b[24]; snprintf(b, sizeof b, "PAGE %d/%d", page + 1, 6);
        draw_text_c(ui_back, font_ui_bin, 128, 168, b, C_GOLD);
        draw_text_c(ui_back, font_ui_bin, 128, 180, "A: NEXT   B: BACK", C_DIM);
        ui_flip(fb_sub);
        swiWaitForVBlank();
        if (kd & KEY_A) page = (page + 1) % 6;
        if (kd & (KEY_B | KEY_START | KEY_TOUCH)) return;
    }
}

// ---------------------------------------------------------------- map (FB-7)
static int dist_lock(int d) { return d * 5; }   // reputation (points) needed to enter district d
static int dist_open(int d) { return d == 0 || (int)G.chapter >= d || G.rep_c / 100 >= dist_lock(d); }
void screens_map(void)
{
    int sel = (int)G.district;
    while (1) {
        static char sb[8][44]; const char *it[8], *su[8];
        for (int i = 0; i < FB_DISTRICT_N; i++) {
            it[i] = FB_DISTRICTS[i].n;
            if (i == (int)G.district) snprintf(sb[i], 44, "YOU ARE HERE");
            else if (dist_open(i)) snprintf(sb[i], 44, "VISIT");
            else snprintf(sb[i], 44, "NEEDS REP %d", dist_lock(i));
            su[i] = sb[i];
        }
        int r = fbu_list("TOWN MAP - PICK A DISTRICT", it, su, FB_DISTRICT_N, &sel);
        if (r < 0) return;
        if (r == (int)G.district) { say("YOU ARE ALREADY HERE."); continue; }
        if (!dist_open(r)) { say("THE SHOP OWNERS THERE WANT MORE REPUTATION FIRST."); sfx(SFX_SAD); continue; }
        G.district = (u8)r;      // the world loop loads the new district when the phone closes
        say("TRAVELLED. THE STREETS ARE NEW - EXPLORE!");
        return;
    }
}

// ---------------------------------------------------------------- a door that is not a shop (home, park, hall, cafe, venues)
void screens_building(int bldg)
{
    const FbBldg *b = &FB_BLDGS[bldg];
    int sel = 0;
    int is_home = !strcmp(b->id, "home");
    int is_gather = !strcmp(b->id, "park") || !strcmp(b->id, "beach") || !strcmp(b->id, "trail") || !strcmp(b->id, "old_town_market");
    int job = fb_job_for_bldg(bldg);
    while (1) {
        const char *it[10]; int acts[10]; int n = 0;
        if (is_home) {
            it[n] = "USE THE WORKBENCH"; acts[n++] = 1;
            it[n] = "SLEEP UNTIL MORNING"; acts[n++] = 2;
            it[n] = "EAT A SNACK"; acts[n++] = 3;
            it[n] = "HOME & STUDIO UPGRADES"; acts[n++] = 4;
            it[n] = "HOST A GATHERING"; acts[n++] = 5;
            it[n] = "SAVE GAME"; acts[n++] = 6;
            it[n] = "BACK"; acts[n++] = 0;
        } else {
            if (is_gather) { it[n] = "GATHER MATERIALS HERE"; acts[n++] = 7; }
            if (job >= 0) { it[n] = FB_JOBS[job].n; acts[n++] = 8; }
            it[n] = "EVENTS TODAY"; acts[n++] = 9;
            it[n] = "OPEN MY SHOP TODAY"; acts[n++] = 10;
            it[n] = "BUSINESS"; acts[n++] = 11;
            it[n] = "BACK"; acts[n++] = 0;
        }
        static char sb[10][44]; const char *su[10];
        for (int i = 0; i < n; i++) sb[i][0] = 0;
        if (is_gather) snprintf(sb[0], 44, "60 MIN");
        for (int i = 0; i < n; i++) su[i] = sb[i];
        char title[48]; snprintf(title, sizeof title, "%s", b->n);
        int r = fbu_list(title, it, su, n, &sel);
        if (r < 0) return;
        char m[140];
        switch (acts[r]) {
        case 0: return;
        case 1: screens_bench(); break;
        case 2: fb_sleep(); fb_save(); say(G.msg); fl_note = fb_save_status; break;
        case 3: fb_eat(); say(G.msg); break;
        case 4: screens_upgrades(); fl_note = 0; break;
        case 5: screens_host(); fl_note = 0; break;
        case 6: fb_save(); say(fb_save_status); fl_note = fb_save_status; break;
        case 7: fb_gather(bldg, m, sizeof m); say(m); fl_note = 0; if (G.energy < 12) sfx(SFX_SAD); else sfx(SFX_OK); break;
        case 8: fb_work_shift(bldg, m, sizeof m); say(m); fl_note = 0; sfx(SFX_COIN); break;
        case 9: screens_events(); fl_note = 0; break;
        case 10: fb_open_shop(m, sizeof m); say(m); fl_note = 0; break;
        case 11: screens_business(); fl_note = 0; break;
        default: break;
        }
        (void)acts;
    }
}

// ---------------------------------------------------------------- the phone (START) menu
void screens_phone(void)
{
    int sel = 0;
    while (1) {
        const char *it[16]; int acts[16]; int n = 0;
        it[n] = "MAP - TRAVEL"; acts[n++] = 1;
        it[n] = "WORKBENCH - DESIGNS"; acts[n++] = 2;
        it[n] = "MY BAG"; acts[n++] = 3;
        it[n] = "PEOPLE"; acts[n++] = 4;
        it[n] = "EVENTS TODAY"; acts[n++] = 5;
        it[n] = "BUSINESS"; acts[n++] = 6;
        it[n] = "HOME & UPGRADES"; acts[n++] = 7;
        it[n] = "HOST A GATHERING"; acts[n++] = 8;
        it[n] = "STORY & ENDINGS"; acts[n++] = 9;
        it[n] = "EAT A SNACK ($3)"; acts[n++] = 10;
        it[n] = "SLEEP UNTIL MORNING (SAVES)"; acts[n++] = 11;
        it[n] = "SAVE GAME"; acts[n++] = 12;
        it[n] = "HOW TO PLAY"; acts[n++] = 13;
        it[n] = "RESUME"; acts[n++] = 0;
        it[n] = "SAVE & QUIT TO TITLE"; acts[n++] = 14;
        static char sb[16][44]; const char *su[16];
        for (int i = 0; i < n; i++) sb[i][0] = 0;
        snprintf(sb[0], 44, "DAY %d", G.day);
        snprintf(sb[1], 44, "%d DESIGNS", G.ndesigns);
        snprintf(sb[5], 44, "%s", fb_venue()->n);
        snprintf(sb[11], 44, "%s", fb_save_status);
        for (int i = 0; i < n; i++) su[i] = sb[i];
        int r = fbu_list("PHONE MENU", it, su, n, &sel);
        if (r < 0) return;
        char m[110];
        switch (acts[r]) {
        case 0: return;
        case 1: screens_map(); break;
        case 2: screens_bench(); break;
        case 3: screens_bag(); break;
        case 4: screens_people(); break;
        case 5: screens_events(); break;
        case 6: screens_business(); break;
        case 7: screens_upgrades(); break;
        case 8: screens_host(); break;
        case 9: screens_story(); break;
        case 10: fb_eat(); say(G.msg); break;
        case 11: fb_sleep(); fb_save(); say(G.msg); fl_note = fb_save_status; break;
        case 12: fb_save(); say(fb_save_status); fl_note = fb_save_status; sfx(SFX_OK); break;
        case 13: screens_help(); break;
        case 14: fb_save(); fb_quit_to_title = 1; return;
        default: break;
        }
    }
}
