// The ICW cast: looks, portraits, finishers, alignment and entrance themes for everyone.
#include "icw.h"
#include <string.h>
#include "skin_gen.h"

#include "fc_steve_bin.h"
#include "fc_rebecca_bin.h"
#include "fc_joe_bin.h"
#include "fc_danny_bin.h"
#include "fc_monte_bin.h"
#include "fc_austin_bin.h"
#include "fc_python_bin.h"
#include "fc_michelle_bin.h"
#include "fc_squid_bin.h"
#include "fc_cliff_bin.h"
#include "fc_vane_bin.h"
#include "fc_ref_bin.h"
#include "fc_heather_bin.h"
#include "fc_dex_bin.h"
#include "fc_thief_bin.h"
#include "fc_bmac_bin.h"
#include "fc_coach_bin.h"
#include "fc_daisy_bin.h"
#include "fc_nick_bin.h"
#include "fc_carmen_bin.h"
#include "fc_misty_bin.h"
#include "fc_victor_bin.h"
#include "fc_yi_bin.h"
#include "fc_many_bin.h"
#include "fc_tammi_bin.h"
#include "fc_cory_bin.h"
#include "fc_sally_bin.h"
#include "por_steve_bin.h"
#include "por_austin_bin.h"
#include "por_python_bin.h"
#include "por_joe_bin.h"
#include "por_michelle_bin.h"
#include "por_danny_bin.h"
#include "por_rebecca_bin.h"
#include "por_cliff_bin.h"
#include "por_squid_bin.h"
#include "por_vane_bin.h"
#include "por_thief_bin.h"
#include "por_monte_bin.h"
#include "por_heather_bin.h"
#include "por_dex_bin.h"
#include "por_ref_bin.h"
#include "por_bmac_bin.h"
#include "por_coach_bin.h"
#include "por_daisy_bin.h"
#include "por_nick_bin.h"
#include "por_carmen_bin.h"
#include "por_misty_bin.h"
#include "por_victor_bin.h"
#include "por_yi_bin.h"
#include "por_many_bin.h"
#include "por_tammi_bin.h"
#include "por_cory_bin.h"
#include "por_sally_bin.h"
#include "font_ui_bin.h"
#include "font_big_bin.h"

void theme_preset(Theme *t, int p);

#define R8(r, g, b) RGB15((r) >> 3, (g) >> 3, (b) >> 3)
typedef struct {
    const char *name; const void *face, *por; u16 skin; u8 hs, fem; float build, height;
    u16 hair, hair2, top, pants, boots, accent; u8 overalls, stripes, vest, sleeveless, fin, heel, lodonly, face64;
    /* fame: how well the town already knows the name (0 nobody, 3 a household name). It adds to the purse
     * and to the crowd. cash: money that comes with the character on a fresh save. */
    u8 fame; int cash;
} Def;

static Def D[C_COUNT];
static Look L[C_COUNT];
static int built[C_COUNT], defs_ready;
static Theme TH[C_COUNT];
static int th_ready;

const char *FIN_NAME[4] = { "BARN BURNER!", "GRAVEYARD SHIFT!", "SNAKE BITE!", "FOREHEAD TAP!" };

/* Every slot in the table is a finished wrestler now, so there is no placeholder card left. */

static void defs(void)
{
    if (defs_ready) return;
    defs_ready = 1;
    //                 name        face          portrait       skin          hair      fem  build  height hair              hair2             top               pants             boots            accent
    D[C_STEVE]    = (Def){ "STEVE", fc_steve_bin, por_steve_bin, SKIN_STEVE, HAIR_MULLET, 0, 1.05f, 1.00f, R8(52, 36, 28), R8(120, 70, 44), R8(34, 44, 86), R8(60, 96, 150), R8(96, 62, 36), R8(210, 180, 90), .overalls = 1, .fin = 0 };
    D[C_AUSTIN]   = (Def){ "AUSTIN", fc_austin_bin, por_austin_bin, SKIN_AUSTIN, HAIR_BUN, 0, 0.92f, 1.00f, R8(16, 14, 14), R8(16, 14, 14), R8(200, 40, 44), R8(46, 46, 60), R8(24, 24, 28), R8(40, 80, 160), .fin = 1 };
    D[C_VIPER]   = (Def){ "VIPER", fc_python_bin, por_python_bin, SKIN_VIPER, HAIR_BALD, 0, 0.95f, 1.06f, 0, 0, SKIN_VIPER, R8(40, 130, 60), R8(220, 180, 50), R8(220, 180, 50), .sleeveless = 1, .fin = 2, .heel = 1 };
    D[C_JOE]      = (Def){ "JOE", fc_joe_bin, por_joe_bin, SKIN_JOE, HAIR_LONG, 0, 0.84f, 1.00f, R8(18, 16, 20), R8(18, 16, 20), R8(30, 30, 36), R8(44, 44, 56), R8(200, 200, 200), R8(160, 30, 30), .fin = 1 };
    D[C_MICHELLE] = (Def){ "MICHELLE", fc_michelle_bin, por_michelle_bin, SKIN_MICHELLE, HAIR_PONY, 1, 0.92f, 0.93f, R8(60, 40, 32), R8(60, 40, 32), R8(40, 80, 180), R8(28, 28, 32), R8(28, 28, 32), R8(230, 230, 230), .fin = 2, .heel = 1 };
    D[C_DANNY]    = (Def){ "DANNY", fc_danny_bin, por_danny_bin, SKIN_DANNY, HAIR_CURLY, 0, 1.24f, 1.08f, R8(132, 86, 56), R8(98, 60, 38), R8(110, 110, 120), R8(28, 28, 32), R8(28, 28, 32), R8(110, 110, 120), .sleeveless = 1, .fin = 0, .heel = 1 };
    D[C_REBECCA]  = (Def){ "REBECCA", fc_rebecca_bin, por_rebecca_bin, SKIN_REBECCA, HAIR_LONG, 1, 0.88f, 0.89f, R8(44, 30, 26), R8(44, 30, 26), R8(120, 120, 126), R8(50, 74, 130), R8(64, 40, 24), R8(226, 170, 60), .fin = 1 };
    D[C_CLIFF]    = (Def){ "CLIFF", fc_cliff_bin, por_cliff_bin, SKIN_CLIFF, HAIR_SHORT, 0, 1.10f, 1.00f, R8(120, 84, 56), R8(120, 84, 56), R8(40, 80, 180), R8(190, 170, 130), R8(60, 40, 30), R8(240, 240, 240), .fin = 0 };
    D[C_REF]      = (Def){ "REF", fc_ref_bin, por_ref_bin, SKIN_REF, HAIR_SHORT, 0, 0.95f, 0.97f, R8(70, 60, 56), R8(70, 60, 56), R8(235, 235, 235), R8(30, 30, 34), R8(20, 20, 22), R8(20, 20, 24), .stripes = 1 };
    D[C_SQUID]    = (Def){ "SQUID", fc_squid_bin, por_squid_bin, SKIN_SQUID, HAIR_SHORT, 0, 1.26f, 1.02f, R8(176, 146, 92), R8(176, 146, 92), R8(40, 130, 90), R8(28, 28, 32), R8(28, 28, 32), R8(240, 240, 240), .fin = 0 };
    D[C_VANE]     = (Def){ "DR. VANE", fc_vane_bin, por_vane_bin, SKIN_VANE, HAIR_LONG, 1, 0.90f, 1.02f, R8(156, 156, 164), R8(156, 156, 164), R8(28, 28, 34), R8(28, 28, 34), R8(20, 20, 22), R8(180, 24, 48), .fin = 2, .heel = 1 };
    D[C_THIEF]    = (Def){ "THE THIEF", fc_thief_bin, por_thief_bin, R8(210, 160, 125), HAIR_LONG, 0, 0.95f, 1.00f, R8(108, 108, 116), R8(108, 108, 116), R8(108, 108, 116), R8(40, 40, 48), R8(24, 24, 24), R8(108, 108, 116), .fin = 1, .heel = 1 };
    D[C_MONTE]    = (Def){ "MONTE", fc_monte_bin, por_monte_bin, SKIN_MONTE, HAIR_BALD, 0, 1.22f, 1.00f, 0, 0, R8(236, 236, 230), R8(26, 26, 30), R8(20, 20, 22), R8(40, 90, 200), .vest = 1, .fin = 3 };
    D[C_HEATHER]  = (Def){ "HEATHER", fc_heather_bin, por_heather_bin, SKIN_HEATHER, HAIR_LONG, 1, 0.88f, 0.90f, R8(72, 136, 240), R8(72, 136, 240), R8(40, 80, 180), R8(28, 28, 32), R8(28, 28, 32), R8(240, 130, 180), .lodonly = 1 };
    D[C_DEX]      = (Def){ "DEX", fc_dex_bin, por_dex_bin, SKIN_DEX, HAIR_BUN, 0, 1.15f, 1.02f, R8(16, 14, 14), R8(16, 14, 14), R8(120, 60, 160), R8(28, 28, 32), R8(28, 28, 32), R8(255, 220, 90), .lodonly = 1 };
    D[C_CAW]      = (Def){ "", 0, caw_portrait };
    /* ---- the eight new wrestlers. The faces come from tools/gen_new_faces.py, the portraits from the same
     * portrait() as the first fifteen. Clothes, hair, build and role follow each person's own story. */
    D[C_SLOT1]  = (Def){ "BMAC", fc_bmac_bin, por_bmac_bin, SKIN_BMAC, HAIR_SHORT, 0, 1.10f, 1.00f, R8(56, 38, 26), R8(56, 38, 26), R8(234, 232, 224), R8(40, 44, 52), R8(30, 30, 34), R8(180, 30, 40), .fin = 0, .face64 = 1 };   // the lunch-room chef
    D[C_SLOT2]  = (Def){ "COACH", fc_coach_bin, por_coach_bin, SKIN_COACH, HAIR_SHORT, 0, 1.14f, 1.00f, R8(140, 138, 136), R8(140, 138, 136), R8(186, 40, 40), R8(28, 30, 40), R8(230, 230, 230), R8(240, 240, 240), .fin = 1, .face64 = 1 };   // sports-obsessed, always drunk
    D[C_SLOT3]  = (Def){ "DAISY", fc_daisy_bin, por_daisy_bin, SKIN_DAISY, HAIR_LONG, 1, 0.90f, 0.93f, R8(238, 64, 150), R8(150, 30, 90), R8(236, 74, 150), R8(30, 30, 36), R8(240, 240, 240), R8(255, 220, 80), .sleeveless = 1, .fin = 2, .heel = 1, .face64 = 1 };   // crazy, and wants the camera
    D[C_SLOT4]  = (Def){ "NICK", fc_nick_bin, por_nick_bin, SKIN_NICK, HAIR_BUN, 0, 0.98f, 1.02f, R8(24, 20, 20), R8(24, 20, 20), R8(44, 64, 112), R8(36, 38, 46), R8(24, 24, 28), R8(90, 200, 220), .fin = 1, .heel = 1, .face64 = 1 };   // Chicago tech, drinks, rages
    D[C_SLOT5]  = (Def){ "CARMEN", fc_carmen_bin, por_carmen_bin, SKIN_CARMEN, HAIR_LONG, 1, 0.92f, 0.95f, R8(44, 28, 24), R8(44, 28, 24), R8(206, 172, 64), R8(28, 26, 34), R8(200, 160, 60), R8(230, 60, 110), .fin = 0, .face64 = 1 };   // LA party, comedy and music
    D[C_SLOT6]  = (Def){ "MISTY", fc_misty_bin, por_misty_bin, SKIN_MISTY, HAIR_LONG, 1, 0.96f, 0.95f, R8(224, 196, 124), R8(190, 150, 80), R8(212, 44, 60), R8(240, 240, 236), R8(212, 44, 60), R8(255, 255, 255), .fin = 2, .face64 = 1 };   // Papa G's Pizza, flirts with everyone
    D[C_SLOT7]  = (Def){ "VICTOR", fc_victor_bin, por_victor_bin, SKIN_VICTOR, HAIR_SHORT, 0, 1.02f, 0.97f, R8(170, 168, 162), R8(170, 168, 162), R8(112, 86, 56), R8(70, 62, 50), R8(40, 34, 28), R8(160, 30, 40), .fin = 3, .heel = 1, .face64 = 1 };   // academic, politics and history
    D[C_SLOT8]  = (Def){ "YI", fc_yi_bin, por_yi_bin, SKIN_YI, HAIR_LONG, 1, 0.94f, 0.92f, R8(20, 18, 20), R8(20, 18, 20), R8(180, 30, 40), R8(32, 34, 44), R8(24, 24, 28), R8(240, 200, 60), .fin = 2, .face64 = 1 };   // tough, friendly, new in town
    /* ---- the four wrestlers the owner asked for. No photos arrived for these four, so tools/gen_four_faces.py
     * paints their faces from the description and draws the same 46x46 card as everyone else. */
    D[C_SLOT9]  = (Def){ "MANY",   fc_many_bin,  por_many_bin,  SKIN_MANY,  HAIR_SHORT, 0, 0.98f, 0.96f, R8(20, 18, 20), R8(20, 18, 20), R8(214, 176, 52), R8(24, 26, 34), R8(200, 160, 44), R8(190, 30, 46), .sleeveless = 1, .fin = 2, .fame = 3, .face64 = 1 };  // the masked luchador: gold and red, a household name
    D[C_SLOT10] = (Def){ "TAMMI",  fc_tammi_bin, por_tammi_bin, SKIN_TAMMI, HAIR_LONG,  1, 1.00f, 0.97f, R8(232, 196, 118), R8(196, 150, 70), R8(240, 236, 228), R8(28, 28, 34), R8(232, 216, 180), R8(212, 170, 60), .fin = 1, .fame = 1, .cash = 2000, .face64 = 1 };  // rich: starts with $2,000 in the bank
    D[C_SLOT11] = (Def){ "CORY",   fc_cory_bin,  por_cory_bin,  SKIN_CORY,  HAIR_MULLET, 0, 1.06f, 1.01f, R8(92, 60, 36), R8(70, 44, 26), R8(230, 196, 60), R8(36, 60, 120), R8(90, 60, 34), R8(190, 40, 60), .fin = 0, .fame = 2, .face64 = 1 };  // the son of a legend: the crowd came for his father and stays for him
    D[C_SLOT12] = (Def){ "RONDA",  fc_sally_bin, por_sally_bin, SKIN_SALLY, HAIR_CURLY, 1, 1.24f, 0.93f, R8(150, 44, 32), R8(120, 30, 26), R8(232, 64, 132), R8(232, 64, 132), R8(250, 240, 240), R8(250, 220, 90), .sleeveless = 1, .fin = 2, .heel = 1, .fame = 1, .face64 = 1 };  // Ronda: the dancer from the club, skimpy gear, a curvy build, famous for one number
}

/* The town's own people carry ids past the cast table. Every caller now gets nothing for such an id instead of
 * reading past D[]: the date scene asks the town for a name and a portrait when the id is not a wrestler. */
const char *cast_name(int id) { defs(); if (id < 0 || id >= C_COUNT) return ""; return id == C_CAW ? caw_name : D[id].name; }
const void *cast_portrait(int id) { defs(); if (id < 0 || id >= C_COUNT) return 0; return D[id].por; }
int cast_fin(int id) { defs(); if (id < 0 || id >= C_COUNT) return 0; return id == C_CAW ? caw_fin : D[id].fin; }
int cast_fame(int id) { defs(); if (id < 0 || id >= C_COUNT) return 0; return id == C_CAW ? 0 : D[id].fame; }
int cast_cash(int id) { defs(); if (id < 0 || id >= C_COUNT) return 0; return id == C_CAW ? 0 : D[id].cash; }
int cast_heel(int id) { defs(); if (id < 0 || id >= C_COUNT) return 0; return D[id].heel; }
/* 1 for a woman. The Women's Title and the romance rules use this, so it reads the created wrestler's own
 * body choice too. */
int cast_fem(int id) { defs(); if (id < 0 || id >= C_COUNT) return 0; return id == C_CAW ? caw_look.fem : D[id].fem; }

const Theme *cast_theme(int id)
{
    if (id < 0 || id >= C_COUNT) return 0;
    if (!th_ready) {
        th_ready = 1;
        static const u8 P[C_COUNT][3] = {   // preset, key, tempo
            [C_STEVE] = { 0, 5, 124 }, [C_AUSTIN] = { 0, 10, 116 }, [C_JOE] = { 2, 7, 152 }, [C_MICHELLE] = { 1, 3, 84 }, [C_DANNY] = { 1, 0, 64 },
            [C_REBECCA] = { 2, 0, 132 }, [C_SQUID] = { 0, 2, 108 }, [C_VANE] = { 1, 8, 96 }, [C_THIEF] = { 2, 1, 120 }, [C_MONTE] = { 0, 7, 100 },
            [C_CLIFF] = { 0, 0, 140 },
            [C_SLOT1] = { 0, 4, 130 }, [C_SLOT2] = { 2, 1, 146 }, [C_SLOT3] = { 1, 9, 158 }, [C_SLOT4] = { 0, 6, 118 },
            [C_SLOT5] = { 1, 11, 92 }, [C_SLOT6] = { 2, 2, 136 }, [C_SLOT7] = { 1, 8, 84 }, [C_SLOT8] = { 0, 7, 150 },
            [C_SLOT9] = { 2, 3, 144 }, [C_SLOT10] = { 1, 5, 96 }, [C_SLOT11] = { 0, 2, 126 }, [C_SLOT12] = { 1, 9, 156 } };
        for (int i = 0; i < C_COUNT; i++) if (P[i][2]) { theme_preset(&TH[i], P[i][0]); TH[i].key = P[i][1]; TH[i].tempo = P[i][2]; TH[i].used = 1; }
    }
    if (id == C_CAW) return caw_theme.used ? &caw_theme : NULL;
    return TH[id].used ? &TH[id] : NULL;
}

static u16 blank_head[64 * 64];                  // a flat grey head for anyone without a picture

/* Fill in the colours and the face of one wrestler's look (the body lists come after, in build_look2). */
static Look *look_new(int id)
{
    const Def *d = &D[id];
    Look *l = &L[id];
    *l = (Look){ .skin = d->skin, .hair = d->hair, .hair2 = d->hair2, .top = d->top, .pants = d->pants, .boots = d->boots, .accent = d->accent,
        .build = d->build, .height = d->height, .hairstyle = d->hs, .fem = d->fem, .overalls = d->overalls, .stripes = d->stripes,
        .vest = d->vest, .sleeveless = d->sleeveless };
    /* face64: the new faces are 64x64 painted wraps (4.6 KB) instead of the 128x128 photo wraps (16.9 KB), because
     * the eight extra photo-sized maps did not fit the RAM the ROM is loaded into. */
    if (d->face && d->face64) { l->faceTex = load_face64(d->face); l->face2x = 0; }
    else if (d->face) { l->faceTex = load_face(d->face); l->face2x = 1; }
    else l->faceTex = load_tex_pal(blank_head, 64, 64, 1);
    return l;
}
const Look *cast_look(int id)
{
    defs();
    if (id == C_CAW) return &caw_look;
    if (!blank_head[0]) for (int i = 0; i < 64 * 64; i++) blank_head[i] = RGB15(20, 16, 14);
    if (!built[id]) { built[id] = 1; build_look2(look_new(id), D[id].lodonly); }
    /* the street may have built only the far body first: finish it at full detail for the ring */
    else if (!D[id].lodonly && L[id].dl[0] && L[id].dl[0] == L[id].dl[8]) build_look(&L[id]);
    return &L[id];
}
/* The street and the rooms draw people with the far body, so a wrestler first met as a person in the town
 * only costs half a look. cast_look() upgrades the same look to full detail when the ring needs it. */
const Look *cast_look_lod(int id)
{
    defs();
    if (id == C_CAW) return &caw_look;
    if (!blank_head[0]) for (int i = 0; i < 64 * 64; i++) blank_head[i] = RGB15(20, 16, 14);
    if (!built[id]) { built[id] = 1; build_look2(look_new(id), 1); }
    return &L[id];
}

// ---------------------------------------------------------------- roster grid (bottom screen); returns a cast id or -1
/* Twelve wrestlers fit on a page (six across, two rows). More than twelve makes a second page: L and R switch
 * pages, the D-pad stays inside the page, and the footer says which page you are on. */
int pick_cast(u16 *sub, const char *title, const int *ids, int n, void (*top)(void))
{
    int cur = 0, dirty = 1, cols = n > 10 ? 6 : 5, cw = n > 10 ? 42 : 50, rh = n > 10 ? 66 : 68;
    int per = cols * 2, pages = (n + per - 1) / per;
    u32 pg_prev = 0;
    while (1) {
        int page = cur / per;
        if (dirty) {
            dirty = 0;
            u16 *fb = ui_back;
            for (int y = 0; y < 192; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(3 + y / 40, 2 + y / 60, 6 + y / 26));
            for (int y = 0; y < 24; y++) fill_rect(fb, 0, y, 256, y + 1, RGB15(25 - y / 2, 3, 5));
            fill_rect(fb, 0, 24, 256, 26, RGB15(29, 23, 7));
            draw_text_c(fb, font_big_bin, 128, 3, title, RGB15(31, 31, 31));
            if (pages > 1) { char pb[20]; sprintf(pb, "PAGE %d/%d", page + 1, pages); draw_text(fb, font_ui_bin, 196, 4, pb, RGB15(31, 26, 8)); }
            for (int i = page * per; i < n && i < (page + 1) * per; i++) {
                int q = i - page * per;
                int x0 = 3 + (q % cols) * cw, y0 = 32 + (q / cols) * rh, pw = cw - 4;
                if (i == cur) fill_rect(fb, x0 - 2, y0 - 2, x0 + pw + 2, y0 + 60, RGB15(31, 25, 6));
                fill_rect(fb, x0, y0, x0 + pw, y0 + 58, RGB15(2, 2, 5));
                const u16 *pp = cast_portrait(ids[i]);
                int ox = (46 - pw) / 2; if (ox < 0) ox = 0;
                for (int y = 0; y < 46; y++) for (int x = 0; x < pw && x + ox < 46; x++) fb[(y0 + y) * 256 + x0 + x + (pw > 46 ? (pw - 46) / 2 : 0)] = pp[y * 46 + x + ox] | BIT(15);
                char nm[24]; const char *full = cast_name(ids[i]);
                strncpy(nm, full, sizeof nm - 1); nm[sizeof nm - 1] = 0;
                // the whole name, squeezed sideways when it is wider than the tile
                draw_text_fit(fb, font_ui_bin, x0 + pw / 2, y0 + 46, nm, i == cur ? RGB15(31, 28, 12) : RGB15(26, 26, 30), cw - 3);
            }
            fill_rect(fb, 0, 172, 256, 192, RGB15(2, 2, 5)); fill_rect(fb, 0, 172, 256, 173, RGB15(29, 23, 7));
            draw_text(fb, font_ui_bin, 6, 177, pages > 1 ? "L/R: PAGE   D-PAD: PICK   A: OK  B: BACK" : "TAP, OR D-PAD + A      B: BACK", RGB15(20, 21, 27));
            ui_flip(sub);
        }
        input_scan();
        u32 k = keys_down(), kh = keys_held();
        if (k & KEY_B) return -1;
        if (k & (KEY_A | KEY_START)) return ids[cur];
        /* Page keys: R is the next page; L, or SELECT, is the previous one. The held word is read as well as the
         * down edge, because a quick tap can land between two reads of the ARM7's key word and leave no edge.
         * BOTH words are masked to the three page keys. The down edge was not masked, so every button or stylus
         * tap counted as a page press: a tap on a wrestler flipped the page to 2 (the open slots), which is
         * what the owner saw. */
        { u32 pgmask = KEY_L | KEY_R | KEY_SELECT;
          u32 pg_now = kh & pgmask, pg = ((k & pgmask) | pg_now) & ~pg_prev; pg_prev = pg_now;
          if (pages > 1 && pg) {
              page = (page + (((pg & KEY_R) && !(pg & KEY_L)) ? 1 : pages - 1)) % pages;
              cur = page * per; dirty = 1;
          } }
        /* LEFT and RIGHT walk the cursor round the page it is on and stop at that page's ends. They used to
         * roll onto the next page at the last tile, which pushed the pick onto the page of open slots that has
         * no wrestlers yet: the owner saw an empty screen and could not get a pick. Only L, R and SELECT change
         * the page now, and the footer says so. */
        if (k & KEY_RIGHT) {
            int q = cur - page * per + 1;
            if (q >= per || page * per + q >= n) q = 0;      // round the page, never onto the next one
            cur = page * per + q;
            dirty = 1;
        }
        if (k & KEY_LEFT) {
            int q = cur - page * per - 1;
            if (q < 0) { q = per - 1; while (q > 0 && page * per + q >= n) q--; }
            cur = page * per + q;
            dirty = 1;
        }
        if (k & KEY_DOWN) { int q = cur - page * per + cols; if (q < per && page * per + q < n) cur += cols; dirty = 1; }
        if (k & KEY_UP) { int q = cur - page * per - cols; if (q >= 0) cur -= cols; dirty = 1; }
        if (k & KEY_TOUCH) {
            touchPosition tp; touch_get(&tp);
            for (int i = page * per; i < n && i < (page + 1) * per; i++) {
                int q = i - page * per;
                int x0 = 3 + (q % cols) * cw, y0 = 32 + (q / cols) * rh;
                if (tp.px >= x0 - 2 && tp.px < x0 + cw - 2 && tp.py >= y0 - 2 && tp.py < y0 + 60) {
                    /* One tap picks the wrestler under the pen. It used to only move the cursor and wait for a
                     * second tap, which read as a dead screen on the handheld. */
                    cur = i;
                    return ids[i];
                }
            }
        }
        frame++;
        if (top) top();
        swiWaitForVBlank();
    }
}
