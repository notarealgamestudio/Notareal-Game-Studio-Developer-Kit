/* NOTAREAL Wrestling 64 - software-rendered N64 front end for the AKI-inspired
 * match core in match.c. One ROM, four wrestlers, eight match types.
 * Controls: stick/D-pad move, A strike, B grapple/strong, Z block/reverse,
 * R run, C-down pin, C-up taunt, C-left climb, Start pause. */
#include <libdragon.h>
#include <math.h>
#include <string.h>
#include <stdio.h>
#include "wr64.h"
#include "akim.h"
#include "notareal_splash.h"
#include "../../w3soft/source/nrg.h"

extern const unsigned char nr_gamedata[];
#include "../../w3soft/source/font_data.h"

#include "soft.h"
#include "fig.h"

static unsigned rd32(const unsigned char *p) {
    return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}
static void px(int x, int y, u16 c) { if ((unsigned)x < SW && (unsigned)y < SH) fb[y * SW + x] = c; }
static void rect(int x, int y, int w, int h, u16 c) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) px(i, j, c);
}
static void text(int x, int y, const char *s, u16 c) {
    for (; *s; s++, x += 6) {
        int ch = (unsigned char)*s; if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch <= 32 || ch > 127) continue;
        const unsigned char *g = font_bin + (ch - 32) * 64;
        for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) px(x + i, y + j, c);
    }
}
static void text_c(int cx, int y, const char *s, u16 c) { text(cx - (int)strlen(s) * 3, y, s, c); }
/* A name that fits its pixel width: the select cards are 70 px wide and a 15-character name is 120, so the long ones
 * are cut at the card edge instead of running into the card beside them. The font is a fixed 6 px advance (clean 5x7 glyphs). */
static void text_fit(int x, int y, int maxpx, const char *s, u16 c) {
    char b[24]; int n = (int)strlen(s), fit = maxpx / 6;
    if (fit < 0) fit = 0;
    if (fit > (int)sizeof b - 1) fit = (int)sizeof b - 1;
    if (n > fit) n = fit;
    memcpy(b, s, n); b[n] = 0;
    text(x, y, b, c);
}
static void bar(int x, int y, int w, int v, int mx, u16 c) {
    rect(x, y, w, 6, rgb(4, 4, 6)); if (mx > 0) rect(x + 1, y + 1, (w - 2) * (v < 0 ? 0 : v > mx ? mx : v) / mx, 4, c);
}

/* ---------------------------------------------------------------- data */
static WrHeader H;
static WrWrestler ROSTER[16];
static int NROSTER;
static void default_data(void) {
    memset(&H, 0, sizeof H); memcpy(H.magic, "WR64", 4); H.version = 1; H.wrestler_count = 4;
    H.match_type = WR_SINGLES; H.arena = 0; H.difficulty = 1; H.time_minutes = 5;
    H.rules = 1 | 2 | 4 | 8; strcpy(H.title, "NOTAREAL WRESTLING 64");
    H.ring_r = 24; H.ring_g = 8; H.ring_b = 10; H.mat_r = 8; H.mat_g = 18; H.mat_b = 30;
    H.rope_r = 30; H.rope_g = 24; H.rope_b = 8; H.apron_r = 12; H.apron_g = 12; H.apron_b = 16;
    H.crowd = 1; H.lights = 1; H.logo = 1;
    NROSTER = 10;
    H.wrestler_count = 10;
    /* 4 men and 4 women to start, then one unlockable of each: PHANTOM X comes from clearing the women's story,
     * STARDUST from clearing the men's (pad[0] says which story opens the slot) */
    static const struct { const char *n; u8 sex, skin, hair, hairc, wc, ai, pw, sp, en, te, fin, heel, tr, bt, ac, unl; } D[10] = {
        { "IRON MAXWELL", 0, 2, 0, 0, 1, 2, 78, 52, 74, 62, 18, 0, 1, 3, 5, 0 },
        { "SKYLINE JONES", 0, 5, 3, 1, 0, 3, 58, 82, 60, 70, 19, 0, 8, 12, 7, 0 },
        { "DR VOODOO", 0, 6, 5, 6, 1, 1, 66, 60, 68, 82, 20, 1, 16, 9, 20, 0 },
        { "BIG TEXAS", 0, 1, 2, 2, 2, 2, 90, 38, 88, 48, 18, 1, 20, 4, 14, 0 },
        { "ROXY BLAZE", 1, 1, 4, 5, 0, 3, 56, 84, 58, 66, 19, 0, 17, 17, 21, 0 },
        { "VELVET VIPER", 1, 3, 2, 0, 0, 1, 52, 70, 56, 90, 20, 1, 12, 5, 11, 0 },
        { "KAI STORM", 1, 4, 6, 4, 1, 4, 74, 66, 72, 60, 18, 0, 4, 2, 24, 0 },
        { "LADY ONYX", 1, 6, 1, 1, 1, 2, 70, 62, 76, 72, 20, 1, 24, 24, 17, 0 },
        { "PHANTOM X", 0, 4, 7, 7, 1, 4, 80, 76, 76, 80, 20, 1, 28, 25, 26, 1 },
        { "STARDUST", 1, 2, 4, 6, 0, 3, 76, 88, 64, 82, 19, 0, 23, 21, 28, 2 },
    };
    for (int i = 0; i < 10; i++) {
        WrWrestler *w = &ROSTER[i]; memset(w, 0, sizeof *w); strncpy(w->name, D[i].n, 15);
        w->sex = D[i].sex; w->skin = D[i].skin; w->hair = D[i].hair; w->hairc = D[i].hairc; w->eyes = 1; w->beard = i == 2 || i == 3;
        w->top = 1; w->pants = 2; w->boots = 4; w->finisher = D[i].fin; w->heel = D[i].heel;
        w->strength = D[i].pw; w->speed = D[i].sp; w->endurance = D[i].en; w->technique = D[i].te; w->spirit_gain = 72;
        w->weight_class = D[i].wc; w->ai_style = D[i].ai; w->taunt = i;
        for (int k = 0; k < 12; k++) w->moves[k] = (u8)k;
        w->moves[0] = 0; w->moves[1] = 2; w->moves[2] = 6; w->moves[3] = 7;
        w->moves[4] = 8; w->moves[5] = 9; w->moves[6] = 11; w->moves[7] = 13;
        w->moves[8] = 16; w->moves[9] = w->finisher; w->moves[10] = 4; w->moves[11] = D[i].sex ? 21 : 22;
        w->trunks_color = D[i].tr; w->boot_color = D[i].bt; w->accent_color = D[i].ac; w->pad[0] = D[i].unl;
    }
}
static void load_game_data(void) {
    default_data();
    const unsigned char *g = nr_gamedata;
    if (memcmp(g, "NRGDATA1", 8) != 0) return;
    unsigned used = rd32(g + 12), count = rd32(g + 16);
    if (!used) return;
    for (unsigned i = 0; i < count; i++) {
        const unsigned char *s = g + 20 + i * 12;
        if (memcmp(s, "WR64", 4) != 0) continue;
        unsigned off = rd32(s + 4), size = rd32(s + 8);
        if (size < sizeof(WrHeader)) return;
        memcpy(&H, g + off, sizeof H);
        int n = H.wrestler_count; if (n < 2) n = 2; if (n > 15) n = 15;
        if (size < sizeof(WrHeader) + (unsigned)n * sizeof(WrWrestler)) n = (size - sizeof(WrHeader)) / sizeof(WrWrestler);
        if (n < 2) return;
        NROSTER = n;
        for (int k = 0; k < n; k++) memcpy(&ROSTER[k], g + off + sizeof(WrHeader) + k * sizeof(WrWrestler), sizeof(WrWrestler));
        return;
    }
}

/* One section of the NRGDATA1 block. The music bank lives beside the game data in an AKIM section, so a ROM made
 * by the editor carries its songs and a ROM without one simply has no music. */
static const unsigned char *gamedata_section(const char *id, unsigned *size) {
    const unsigned char *g = nr_gamedata;
    if (memcmp(g, "NRGDATA1", 8) != 0) return 0;
    unsigned count = rd32(g + 16);
    for (unsigned i = 0; i < count && i < 64; i++) {
        const unsigned char *s = g + 20 + i * 12;
        if (memcmp(s, id, 4) != 0) continue;
        unsigned off = rd32(s + 4), n = rd32(s + 8);
        if (off < 20 || n == 0 || off + n > (unsigned)NRG_CAPACITY) return 0;
        if (size) *size = n;
        return g + off;
    }
    return 0;
}
static const unsigned char *MUSIC; static unsigned MUSIC_LEN; static char MUSIC_ID[5];
/* Switch to a song, once. The AKI player has four voices, so the menu and the four wrestlers share the bank. */
static void music(const char *id) {
    if (!MUSIC || !MUSIC_LEN) return;
    if (!strncmp(MUSIC_ID, id, 4) && akim_playing()) return;
    if (akim_start(MUSIC, MUSIC_LEN, id) == 0) { memcpy(MUSIC_ID, id, 4); MUSIC_ID[4] = 0; }
}

/* ---------------------------------------------------------------- 3D */
/* ---------------------------------------------------------------- save, story and custom wrestler */
#define SAVE_MAGIC 0x4E525753u
typedef struct { unsigned magic; unsigned char unlock, clears, has_custom, pad; WrWrestler custom; } SaveData;
static SaveData SV;
static int save_ok, CUSTOM = -1;     /* save_ok: the cartridge has EEPROM (otherwise progress lasts until power off) */
static void save_load(void) {
    memset(&SV, 0, sizeof SV);
    save_ok = eeprom_present() != EEPROM_NONE;
    if (save_ok) { eeprom_read_bytes(&SV, 0, sizeof SV); if (SV.magic != SAVE_MAGIC) { memset(&SV, 0, sizeof SV); SV.magic = SAVE_MAGIC; } }
    else SV.magic = SAVE_MAGIC;
}
static void save_store(void) { if (save_ok) eeprom_write_bytes(&SV, 0, sizeof SV); }
/* Face images (FACE_W x FACE_H, RGB555, 0 = clear): the data behind the FACE option of the create screen.  Index 0 = no image.
 * They are painted into this table at boot so each one is plain, editable image data (the studio editor swaps the pixels). */
#define NFACE 8
static u16 FACE_IMG[NFACE][FACE_W * FACE_H]; static int faces_ready;
static void fpx(int f, int x, int y, u16 c) {   /* the presets are drawn on a 10 x 10 design grid and scaled to FACE_W x FACE_H */
    if (x < 0 || x >= 10 || y < 0 || y >= 10) return;
    for (int j = y * FACE_H / 10; j < (y + 1) * FACE_H / 10; j++) for (int i = x * FACE_W / 10; i < (x + 1) * FACE_W / 10; i++) FACE_IMG[f][j * FACE_W + i] = c;
}
static void faces_init(void) {
    if (faces_ready) return; faces_ready = 1; u16 RED = 0x8000 | 28 | (3 << 5) | (3 << 10), WHT = 0x7fff, BLK = 0x8000 | 2 | (2 << 5) | (3 << 10), BLU = 0x8000 | (3) | (10 << 5) | (28 << 10), GRN = 0x8000 | 3 | (22 << 5) | (6 << 10);
    for (int y = 3; y < 9; y++) fpx(1, 7, y, 0x8000 | 20 | (12 << 5) | (12 << 10));                         /* 1: scar down the cheek */
    fpx(1, 6, 3, WHT); fpx(1, 8, 4, WHT);
    for (int x = 1; x < 9; x++) { fpx(2, x, 3, RED); fpx(2, x, 4, WHT); fpx(2, x, 5, RED); }               /* 2: war paint band across the eyes */
    for (int y = 0; y < FACE_H; y++) for (int x = 0; x < FACE_W; x++) if (y > 0 && y < 9 && (x == 0 || x == 9 || y == 1 || (y > 5 && y < 9 && x > 1 && x < 8 && (x & 1)))) fpx(3, x, y, y == 1 ? BLK : (x == 0 || x == 9 ? BLK : WHT));   /* 3: mask */
    for (int x = 1; x < 9; x++) for (int y = 6; y < 10; y++) if (!(y == 6 && (x < 3 || x > 6)) && !(y == 7 && x > 3 && x < 6)) fpx(4, x, y, BLK);  /* 4: full beard */
    for (int x = 2; x < 6; x++) fpx(5, x, 3, BLK); fpx(5, 2, 4, BLK); fpx(5, 4, 4, BLK); fpx(5, 3, 4, BLK); fpx(5, 5, 4, BLK); fpx(5, 1, 2, BLK); fpx(5, 8, 2, BLK); fpx(5, 7, 3, BLK);   /* 5: eye patch */
    for (int y = 2; y < 9; y++) for (int x = 1; x < 9; x++) if ((x + y) % 3 == 0) fpx(6, x, y, WHT);        /* 6: skull paint dashes */
    fpx(7, 3, 6, BLU); fpx(7, 3, 7, BLU); fpx(7, 6, 6, GRN); fpx(7, 6, 7, GRN); fpx(7, 3, 5, BLU);        /* 7: tear tattoos */
}
static const u16 *face_img(int i) { faces_init(); return (i > 0 && i < NFACE) ? FACE_IMG[i] : 0; }
/* Face images from the studio's Face wrap maker (FACE section: u8 count, 3 pad, then per record u8 roster index, 3 pad,
 * FACE_W x FACE_H RGB555).  The studio cuts the 32 x 36 face area out of its 64 x 64 wrap and box-filters it to this
 * size so fifteen wrestlers fit in the 64 KB data block; fig.c lays the image on the head. */
static u16 FACE_WRAP[16][FACE_W * FACE_H]; static unsigned char FACE_HAS[16];
static void load_face_wraps(void) {
    unsigned n = 0; const unsigned char *p = gamedata_section("FACE", &n); if (!p || n < 4) return;
    int c = p[0], rec = 4 + FACE_W * FACE_H * 2;
    for (int k = 0; k < c && 4 + (k + 1) * rec <= (int)n; k++) {
        const unsigned char *r = p + 4 + k * rec; int slot = r[0]; if (slot < 0 || slot > 15) continue;
        for (int q = 0; q < FACE_W * FACE_H; q++) FACE_WRAP[slot][q] = (u16)((r[4 + q * 2] | (r[5 + q * 2] << 8)) | 0x8000);
        FACE_HAS[slot] = 1;
    }
}
static int locked(int i) { int u = ROSTER[i].pad[0] & 15; return u && !(SV.unlock & (1 << (u - 1))); }
static void make_custom(WrWrestler *w) {
    memset(w, 0, sizeof *w); strcpy(w->name, "YOU"); w->sex = 0; w->skin = 2; w->hair = 1; w->hairc = 1; w->eyes = 1; w->top = 1; w->pants = 2; w->boots = 4;
    w->finisher = 18; w->strength = w->speed = w->endurance = w->technique = 70; w->spirit_gain = 72; w->weight_class = 1; w->ai_style = 1; w->taunt = 1;
    for (int k = 0; k < 12; k++) w->moves[k] = (u8)k;
    w->moves[0] = 0; w->moves[1] = 2; w->moves[2] = 6; w->moves[3] = 7; w->moves[4] = 8; w->moves[5] = 9; w->moves[6] = 11; w->moves[7] = 13;
    w->moves[8] = 16; w->moves[9] = 18; w->moves[10] = 4; w->moves[11] = 22; w->trunks_color = 8; w->boot_color = 3; w->accent_color = 5;
}
static void custom_slot(void) {
    if (NROSTER < 16) { CUSTOM = NROSTER++; make_custom(&ROSTER[CUSTOM]); if (SV.has_custom) ROSTER[CUSTOM] = SV.custom; }
}
typedef struct { int type; const char *txt; } Chap;
static const Chap STORY[2][6] = {
  { { WR_SINGLES, "CHAPTER 1: THE OPEN CALL|A small-town promoter needs a|new name for Friday's card.|Win your first bout and earn a|shot at the big shows." },
    { WR_FALLS, "CHAPTER 2: TWO OUT OF THREE|The champion's manager wants a|real test before the title|talk. Take two falls." },
    { WR_TRIPLE, "CHAPTER 3: THREE-WAY DANCE|Three contenders, one spot.|Nobody is anybody's friend." },
    { WR_TLC, "CHAPTER 4: TABLES LADDERS CHAIRS|The belt hangs over the ring.|Anything in the building is a weapon.|Climb and take it." },
    { WR_BARB, "CHAPTER 5: WIRE AND FIRE|The old arena keeps its barbed|wire and a nasty surprise: the|edges of the ring are rigged." },
    { WR_CAGE, "CHAPTER 6: THE IRON CAGE|One last night. The champion,|a steel cage, and the door|is the only way out." } },
  { { WR_SINGLES, "CHAPTER 1: THE UNDERGROUND|Rumble Row, a basement club where|the crowd throws the best|challengers into the ring." },
    { WR_NODQ, "CHAPTER 2: NO RULES TONIGHT|The owner wants a show.|No disqualifications, no|referee mercy." },
    { WR_FALLS, "CHAPTER 3: PROVE IT|The league sends a scout.|Two falls decide whether you|leave the basement." },
    { WR_BARB, "CHAPTER 4: ROPES OF WIRE|The champion's crew rigs the ring|with barbed wire. The edges|are armed. Watch your back." },
    { WR_TLC, "CHAPTER 5: THE LADDER MATCH|A belt above the ring and a|room full of tables and chairs.|Reach up and take your future." },
    { WR_CAGE, "CHAPTER 6: ESCAPE THE CAGE|The champion locks the door.|Climb out and the title|is yours." } },
};
static const char *const STORY_NAME[2] = { "ROAD TO THE IRON BELT", "THE VELVET RIOT" };
static const char *const STORY_END[2] = {
    "YOU ARE THE CHAMPION!|The crowd chants your name.|In the back row a figure in a|white mask stands and applauds.",
    "YOU ARE THE CHAMPION!|The basement is a legend now.|In the lights above the crowd|a star-spangled stranger waves." };

/* ---------------------------------------------------------------- match wrapper */
typedef enum { M_TITLE, M_P1, M_P2, M_TYPE, M_OPTIONS, M_MATCH, M_PAUSE, M_RESULT, M_MENU, M_CARD, M_CREATE } Mode;
static struct {
    Mode mode;
    WrMatch m;
    int p1, p2, type, sel, opt, difficulty, minutes, arena;
    int prev_a, prev_b, prev_start, prev_up, prev_down, prev_left, prev_right, prev_cdown, prev_cup, prev_cleft;
    int frame, ready;
    int shake;
    int story, chap, p3, menu;                  /* story: 0 none, 1 men's, 2 women's */
    const char *card_title, *card_txt; int card_next;   /* card_next 0 = into the match, 1 = back to the menu */
    int cr, cr_cur; WrWrestler cw;                      /* create-a-wrestler cursor, name cursor, work copy */
} G;

static void start_match(void) {
    WrHeader h = H;
    h.match_type = G.type; h.difficulty = G.difficulty; h.time_minutes = G.minutes; h.arena = G.arena;
    int picks[4] = { G.p1, G.p2, 0, 0 }; int n = 2;
    if (G.type == WR_TRIPLE || G.type == WR_FATAL) {
        n = G.type == WR_TRIPLE ? 3 : 4;
        int at = 2;
        if (G.story && at < n) picks[at++] = G.p3;
        for (int i = 0; i < NROSTER && at < n; i++) if (i != G.p1 && i != G.p2 && !locked(i)) picks[at++] = i;
        while (at < n) picks[at++] = G.p1;
    }
    wr_begin(&G.m, &h, ROSTER, NROSTER, picks, n);
    G.mode = M_MATCH; G.frame = 0; G.shake = 0;
}
static void to_title(void) { G.mode = M_MENU; G.sel = 0; G.opt = 0; G.story = 0; }
static int first_ok(int p2) { for (int i = 0; i < NROSTER; i++) { if (G.story && ROSTER[i].sex != (G.story == 2)) continue; if (locked(i) || (p2 && i == G.p1)) continue; return i; } return 0; }
/* The opponent line-up of the chosen story: the other base wrestlers of the hero's sex, rotating by chapter */
static void story_setup(void) {
    int opp[16], n = 0;
    for (int i = 0; i < NROSTER; i++) if (i != G.p1 && ROSTER[i].sex == (G.story == 2) && !(ROSTER[i].pad[0] & 15) && i != CUSTOM) opp[n++] = i;
    if (!n) for (int i = 0; i < NROSTER; i++) if (i != G.p1) opp[n++] = i;
    G.p2 = G.chap == 5 ? opp[n - 1] : opp[G.chap % n]; G.p3 = opp[(G.chap + 1) % n]; if (G.p3 == G.p2) G.p3 = opp[(G.chap + 2) % n];
    G.type = STORY[G.story - 1][G.chap].type; G.difficulty = G.chap < 2 ? 0 : G.chap < 4 ? 1 : 2;
}
static void story_card(void) {
    char *t = 0; (void)t;
    G.card_title = STORY_NAME[G.story - 1]; G.card_txt = STORY[G.story - 1][G.chap].txt; G.card_next = 0; G.mode = M_CARD;
}
static void story_finish(void) {
    int bit = G.story == 1 ? 2 : 1; SV.unlock |= bit; SV.clears |= 1 << (G.story - 1); save_store();
    static char end[200]; const char *nm = "";
    for (int i = 0; i < NROSTER; i++) if ((ROSTER[i].pad[0] & 15) == (G.story == 1 ? 2 : 1)) nm = ROSTER[i].name;
    snprintf(end, sizeof end, "%s|NEW CHALLENGER UNLOCKED:|%s", STORY_END[G.story - 1], nm);
    G.card_title = "THE END"; G.card_txt = end; G.card_next = 1; G.mode = M_CARD;
}

static void draw_arena(void) {
    for (int y = 0; y < SH; y++) {
        u16 c = y < 118 ? rgb(4 + y / 30, 4 + y / 42, 9 + y / 22) : rgb(9, 8, 12);
        for (int x = 0; x < SW; x++) fb[y * SW + x] = c;
    }
    /* crowd tiers: dark blocks with tiny coloured heads */
    for (int k = 0; k < 4; k++) {
        float z = -12.0f - k * 2.2f, y = 1.2f + k * 1.15f;
        obox(0, y, z, 11, 1.0f, 1.0f, 0, 0, rgb(8 + k, 7 + k, 10 + k));
        for (int i = 0; i < 22; i++) {
            float x = -10 + i * 0.95f;
            u16 c = rgb(12 + (i * 7 + k * 3) % 15, 8 + (i * 5) % 10, 8 + (i * 11) % 12);
            obox(x, y + 1.4f, z + 0.4f, 0.12f, 0.12f, 0.12f, 0, 0, c);
        }
    }
    /* arena floor */
    obox(0, -0.2f, -2, 14, 0.2f, 15, 0, 0, rgb(13, 12, 16));
}

static void draw_ring(void) {
    u16 ringc = rgb(H.ring_r ? H.ring_r : 24, H.ring_g ? H.ring_g : 8, H.ring_b ? H.ring_b : 10);
    u16 matc = rgb(H.mat_r ? H.mat_r : 8, H.mat_g ? H.mat_g : 18, H.mat_b ? H.mat_b : 30);
    u16 ropec = rgb(H.rope_r ? H.rope_r : 30, H.rope_g ? H.rope_g : 24, H.rope_b ? H.rope_b : 8);
    if (G.m.type == WR_BARB) ropec = rgb(13, 13, 15);
    u16 apronc = rgb(H.apron_r ? H.apron_r : 12, H.apron_g ? H.apron_g : 12, H.apron_b ? H.apron_b : 16);
    obox(0, 0, 0, 6, 0.18f, 6, 0, 0, matc);
    obox(0, -0.25f, 0, 6.35f, 0.25f, 6.35f, 0, 0, apronc);
    /* mat logo */
    if (H.logo) { obox(0, 0.19f, 0, 1.8f, 0.005f, 1.8f, 0.785f, 0, ringc); obox(0, 0.195f, 0, 1.1f, 0.005f, 1.1f, 0.785f, 0, matc); }
    /* back ropes first */
    for (int side = 0; side < 2; side++) {
        float z = side ? 5 : -5;
        for (int k = 0; k < 3; k++) obox(0, 0.55f + k * 0.43f, z, 5, 0.035f, 0.035f, 0, 0, ropec);
    }
    for (int side = 0; side < 2; side++) {
        float x = side ? 5 : -5;
        for (int k = 0; k < 3; k++) obox(x, 0.55f + k * 0.43f, 0, 0.035f, 0.035f, 5, 0, 0, ropec);
    }
    if (G.m.type == WR_BARB) {                  /* barbs along the wire, and the armed edge glowing before it blows */
        for (int k = 0; k < 3; k++) for (int i = -4; i <= 4; i += 1) {
            float y = 0.55f + k * 0.43f; u16 bc = rgb(28, 6, 4);
            obox((float)i, y + 0.05f, -5, 0.02f, 0.06f, 0.02f, 0, 0, bc); obox((float)i, y + 0.05f, 5, 0.02f, 0.06f, 0.02f, 0, 0, bc);
            obox(-5, y + 0.05f, (float)i, 0.02f, 0.06f, 0.02f, 0, 0, bc); obox(5, y + 0.05f, (float)i, 0.02f, 0.06f, 0.02f, 0, 0, bc);
        }
        int sd = G.m.boom_side;
        if (sd >= 0 && (G.m.boom_t < 90 || G.m.boom_fire > 0)) {
            int hot = G.m.boom_fire > 0; u16 c = hot ? ((G.m.boom_fire & 2) ? rgb(31, 31, 22) : rgb(31, 18, 3)) : ((G.m.boom_t & 8) ? rgb(31, 14, 2) : rgb(18, 5, 2));
            float h = hot ? 2.4f : 0.06f;
            if (sd < 2) obox(sd ? 4.9f : -4.9f, 0.22f + h * 0.5f, 0, 0.1f, h * 0.5f, 4.8f, 0, 0, c);
            else obox(0, 0.22f + h * 0.5f, sd == 3 ? 4.9f : -4.9f, 4.8f, h * 0.5f, 0.1f, 0, 0, c);
        }
    }
    /* posts and turnbuckles */
    for (int i = 0; i < 4; i++) {
        float x = (i & 1) ? 5 : -5, z = (i & 2) ? 5 : -5;
        obox(x, 1.25f, z, 0.12f, 1.3f, 0.12f, 0, 0, rgb(28, 26, 22));
        obox(x, 1.1f, z, 0.18f, 0.35f, 0.18f, 0, 0, i < 2 ? rgb(28, 6, 8) : rgb(6, 10, 28));
    }
    if (G.m.type == WR_CAGE || H.arena == 2) {
        for (int i = -5; i <= 5; i++) {
            obox(i, 1.8f, -5.06f, 0.025f, 1.8f, 0.025f, 0, 0, rgb(15, 15, 18));
            obox(i, 1.8f, 5.06f, 0.025f, 1.8f, 0.025f, 0, 0, rgb(15, 15, 18));
            obox(-5.06f, 1.8f, i, 0.025f, 1.8f, 0.025f, 0, 0, rgb(15, 15, 18));
            obox(5.06f, 1.8f, i, 0.025f, 1.8f, 0.025f, 0, 0, rgb(15, 15, 18));
        }
    }
}

/* The wrestler wardrobe. Trunks and boots used to be narrow index formulas (only 32 dark warm colours for tights), and
 * the skin and hair tables held unrelated colours, so every wrestler read grey or red. These are explicit 32-colour
 * wardrobes and real skin/hair tones in the N64's 15-bit format; ds/kit/nrwrestling64.js mirrors them exactly, so the
 * editor's swatches are what the engine draws. */
static const u16 TRUNKS[32] = { 0x8C4B, 0x9092, 0x98B8, 0x88CC, 0x9154, 0x95DB, 0x8D4D, 0x9214, 0x9ADC, 0x9144, 0x99E6, 0xA6A9, 0xA942, 0xBDE4, 0xD6A5, 0xB0C3, 0xCD44, 0xE9C6, 0xAC87, 0xC8EC, 0xE151, 0xA4AD, 0xB914, 0xCD9C, 0x8C63, 0xA508, 0xB9CE, 0xD694, 0xF79C, 0xA4A3, 0x950B, 0x948E };
static const u16 BOOTS[32] = { 0x8827, 0x8C4B, 0x9070, 0x8488, 0x88CC, 0x8D32, 0x88C8, 0x8D4D, 0x91F2, 0x88C2, 0x9144, 0x99C6, 0x98C1, 0xA942, 0xB9C3, 0x9C82, 0xB0C3, 0xC524, 0x9C65, 0xAC87, 0xC0CB, 0x9468, 0xA4AD, 0xB512, 0x8842, 0x94A5, 0xA929, 0xB5AD, 0xD694, 0xF37B, 0x90C9, 0x906A };
static u16 skin_color(int s) { static const u16 S[8] = { 0xDF5E, 0xCEFC, 0xC29A, 0xB637, 0xA5D3, 0x9D50, 0x950C, 0x90C9 }; return S[s & 7]; }
static u16 hair_color(int s) { static const u16 S[8] = { 0x8843, 0x8CA7, 0x950C, 0x9D91, 0xB6DA, 0x94D2, 0xCA31, 0xF7BD }; return S[s & 7]; }

static void fig_emit(const FV *p, int n, unsigned short col, void *ud) {
    (void)ud; V3 q[10]; for (int i = 0; i < n && i < 10; i++) q[i] = (V3){ p[i].x, p[i].y, p[i].z }; fill_poly(q, n, col);
}
static void fig_emit_gou(const FV *p, const int *lit, int n, unsigned short col, void *ud) {
    (void)ud; V3 q[10]; for (int i = 0; i < n && i < 10; i++) q[i] = (V3){ p[i].x, p[i].y, p[i].z }; fill_poly_gouraud(q, lit, n, col);
}
static void fig_emit_tex(const FV *p, const float (*uv)[2], int n, const unsigned short *tex, int tw, int th, int lit, void *ud) {
    (void)ud; V3 q[10]; for (int i = 0; i < n && i < 10; i++) q[i] = (V3){ p[i].x, p[i].y, p[i].z }; fill_poly_tex(q, uv, n, tex, tw, th, lit);
}
/* The clothing image of a wrestler: the top colour (bare chest = clear) with the printed art on it.  It is plain image
 * data (SHIRT_W x SHIRT_H RGB555) that fig.c lays on the chest as a texture. */
static u16 SHIRT_TMP[4][SHIRT_W * SHIRT_H]; static int shirt_ring;
static const u16 *shirt_tex(const FigLook *l) {
    u16 *t = SHIRT_TMP[shirt_ring++ & 3]; u16 base = (l->topkind && !l->female) ? l->top : (l->topkind ? l->top : 0), pc = l->pcol, pd = shade(pc, 22);
    for (int y = 0; y < SHIRT_H; y++) for (int x = 0; x < SHIRT_W; x++) {
        u16 c = base; int cx = x - SHIRT_W / 2, cy = y - SHIRT_H / 2 + 2;
        if (base) { if (y > SHIRT_H - 5) c = shade(base, 24); if (x == 0 || x == SHIRT_W - 1) c = shade(base, 26); }   /* hem and side seams */
        if (l->pkind == 1 && cx * cx / 2 + cy * cy < 60) c = (cx * cx / 2 + cy * cy < 28) ? pc : pd;                  /* round logo */
        else if (l->pkind == 2 && y > 9 && y < 14) c = pc;                                                          /* chest stripe */
        else if (l->pkind == 3 && ((cx > -7 && cx < 7 && cy > -8 && cy < 5) || (y > 20 && y < 23))) c = ((cx > -4 && cx < 4 && cy > -5 && cy < 2) ? pd : pc);   /* block logo + hem stripe */
        t[y * SHIRT_W + x] = c;
    }
    return t;
}
static FigLook look_of(const WrWrestler *w) {
    FigLook l; memset(&l, 0, sizeof l);
    l.skin = skin_color(w->skin); l.hair = hair_color(w->hairc);
    l.top = TRUNKS[w->accent_color & 31]; l.pants = TRUNKS[w->trunks_color & 31]; l.boots = BOOTS[w->boot_color & 31];
    l.accent = TRUNKS[w->accent_color & 31];
    l.hairstyle = w->hair & 7; l.female = w->sex ? 1 : 0; l.topkind = (w->sex || w->top) ? 1 : 0;
    l.bulk = (w->sex ? 0.92f : 1.08f) + w->weight_class * 0.07f; l.height = (w->sex ? 0.95f : 1.0f) + w->weight_class * 0.02f;
    { static const float MUF[4] = { 1.2f, 1.0f, 1.4f, 1.6f }; int bd = w->pad[1] & 3; l.muscle = MUF[bd]; l.pkind = (w->pad[1] >> 2) & 3; l.pcol = TRUNKS[(((w->pad[1] >> 4) & 15) * 2) & 31]; l.faceimg = face_img(w->pad[0] >> 4); { long ix = (long)(w - ROSTER); if (ix >= 0 && ix < NROSTER && ix < 16 && FACE_HAS[ix] && !(w->pad[0] >> 4)) l.faceimg = FACE_WRAP[ix]; } }   /* pad[1]: build | print kind << 2 | print colour << 4 (pad[0] is the unlock slot) */
    if (l.pkind) l.shirtimg = shirt_tex(&l);
    return l;
}
static void draw_man(int i) {
    WrFighter *f = &G.m.f[i]; WrWrestler *w = &G.m.roster[f->id];
    FigLook l = look_of(w); FigState st; fig_state(&G.m, i, &st);
    FigWear wr; wr.sweat = f->sweat; for (int k = 0; k < 4; k++) wr.bruise[k] = f->limb[k]; wr.tear = f->sweat > 60 ? (f->sweat - 60) : 0;
    float cam[3] = { camx, camy, camz };
    fig_draw(&l, &wr, &st, f->x, f->z, f->yaw, cam, fig_emit, 0);
}

static void draw_wrestlers(void) {
    int order[WR_MAX_FIGHTERS], n = 0;
    for (int i = 0; i < G.m.n; i++) order[n++] = i;
    for (int i = 1; i < n; i++) { int k = order[i], j = i; while (j > 0 && G.m.f[order[j - 1]].z < G.m.f[k].z) { order[j] = order[j - 1]; j--; } order[j] = k; }
    for (int i = 0; i < n; i++) draw_man(order[i]);
}

/* TLC props: ladder with the belt hanging over the ring, tables, chairs */
static void draw_props(void) {
    WrMatch *m = &G.m;
    if (!m->belt) {
        obox(0, 5.2f, 0, 0.02f, 0.5f, 0.02f, 0, 0, rgb(18, 18, 20));
        obox(0, 4.55f, 0, 0.6f, 0.14f, 0.07f, 0, 0, rgb(31, 26, 6)); obox(0, 4.55f, 0.08f, 0.14f, 0.1f, 0.02f, 0, 0, rgb(10, 18, 30));
    }
    for (int k = 0; k < WR_MAX_OBJ; k++) {
        const WrObj *o = &m->obj[k];
        if (o->kind == WR_OBJ_TABLE) {
            u16 tc = rgb(22, 17, 10);
            obox(o->x, 0.9f, o->z, 0.9f, 0.05f, 0.5f, 0, 0, tc);
            for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) obox(o->x + a * 0.8f, 0.52f, o->z + b * 0.4f, 0.04f, 0.38f, 0.04f, 0, 0, rgb(14, 11, 7));
        } else if (o->kind == WR_OBJ_CHAIR) {
            u16 cc = rgb(18, 18, 21);
            obox(o->x, 0.55f, o->z, 0.22f, 0.03f, 0.22f, 0, 0, cc); obox(o->x, 0.85f, o->z - 0.2f, 0.22f, 0.3f, 0.025f, 0, 0, cc);
            for (int a = -1; a <= 1; a += 2) for (int b = -1; b <= 1; b += 2) obox(o->x + a * 0.19f, 0.38f, o->z + b * 0.19f, 0.02f, 0.17f, 0.02f, 0, 0, cc);
        } else if (o->kind == WR_OBJ_LADDER) {
            u16 lc = rgb(24, 24, 27);
            obox(o->x - 0.35f, 2.3f, o->z, 0.04f, 2.15f, 0.05f, 0, 0, lc); obox(o->x + 0.35f, 2.3f, o->z, 0.04f, 2.15f, 0.05f, 0, 0, lc);
            for (int r = 0; r < 9; r++) obox(o->x, 0.55f + r * 0.46f, o->z, 0.35f, 0.025f, 0.03f, 0, 0, lc);
        }
    }
}

static void draw_match_scene(void) {
    WrMatch *m = &G.m;
    float tx = 0; int alive = 0;
    for (int i = 0; i < m->n; i++) { tx += m->f[i].x; alive++; }
    if (alive) tx /= alive;
    float lo = 1e9f, hi = -1e9f, zc = 0;
    for (int i = 0; i < m->n; i++) { if (m->f[i].x < lo) lo = m->f[i].x; if (m->f[i].x > hi) hi = m->f[i].x; zc += m->f[i].z; }
    zc /= (m->n ? m->n : 1);
    float spread = hi - lo, dist = 6.2f + spread * 0.55f; if (dist > 11.5f) dist = 11.5f;
    camx = tx * 0.8f; camy = 2.7f + dist * 0.12f; camz = zc + dist;
    if (m->camera_mode == 2) { camz = 8.2f; camy = 3.2f; }
    if (m->camera_mode == 1) { camx = 5.0f; camz = 8.0f; camy = 2.0f; }
    if (m->boom_fire == 40 || m->hit_stop == 9) G.shake = m->boom_fire ? 26 : 12;
    if (G.shake > 0) { camx += (wr_rand() % 100 - 50) * 0.0015f; camy += (wr_rand() % 100 - 50) * 0.001f; G.shake--; }
    cyaw = 0; cpit = -0.13f;
    camera_basis();
    draw_arena();
    draw_ring();
    if (m->type == WR_TLC) draw_props();
    draw_wrestlers();
    /* near ropes over the wrestlers so the ring reads as 3D */
    u16 ropec = rgb(H.rope_r ? H.rope_r : 30, H.rope_g ? H.rope_g : 24, H.rope_b ? H.rope_b : 8);
    for (int k = 0; k < 3; k++) obox(0, 0.55f + k * 0.43f, 5, 5, 0.035f, 0.035f, 0, 0, ropec);
}

/* ---------------------------------------------------------------- HUD */
static void hud(void) {
    WrMatch *m = &G.m;
    for (int i = 0; i < m->n && i < 2; i++) {
        int left = i == 0, x = left ? 8 : 202, w = 110;
        text_fit(x, 7, w, m->roster[i].name, rgb(31, 30, 26));
        bar(x, 19, w, m->f[i].hp, m->f[i].max_hp, m->f[i].hp > m->f[i].max_hp / 2 ? rgb(12, 28, 10) : rgb(30, 8, 6));
        bar(x, 28, w, m->f[i].spirit, 100, rgb(31, 24, 4));
    }
    if (m->n > 2) for (int i = 2; i < m->n; i++) {
        text(8 + (i - 2) * 100, 42, m->roster[i].name, rgb(22, 24, 30));
        bar(8 + (i - 2) * 100, 52, 82, m->f[i].hp, m->f[i].max_hp, rgb(20, 8, 20));
    }
    int sec = m->timer / 60, mm = sec / 60, ss = sec % 60;
    char tb[16]; snprintf(tb, sizeof tb, "%d:%02d", mm, ss);
    text_c(SW / 2, 10, tb, rgb(31, 28, 18));
    const char *mn = wr_match_name(m->type);
    text_c(SW / 2, 22, mn, rgb(17, 19, 24));
    if (m->msg_t > 0) text_c(SW / 2, 58, m->msg, m->msg_t & 8 ? rgb(31, 26, 8) : rgb(30, 12, 8));
    if (m->pinner >= 0) {
        char pb[8]; snprintf(pb, sizeof pb, "%d", m->pin_count + 1);
        text_c(SW / 2, 80, pb, rgb(31, 24, 6));
    }
    if (m->dom_a >= 0 && m->dom_d >= 0) {            /* submission struggle: grip meter, holder left, held right */
        int bx = SW / 2 - 70, by = 112, mt = m->dom_meter < 0 ? 0 : m->dom_meter > 100 ? 100 : m->dom_meter;
        rect(bx - 2, by - 2, 144, 12, rgb(3, 3, 6)); rect(bx, by, 140, 8, rgb(8, 8, 12));
        rect(bx, by, mt * 140 / 100, 8, mt > 70 ? rgb(31, 8, 4) : rgb(30, 22, 4));
        text_c(SW / 2, by - 12, mt > 70 ? "ABOUT TO TAP!" : "STRUGGLE!", rgb(31, 28, 16));
    }
    for (int i = 0; i < m->n && i < 2; i++) if (m->f[i].chair > 0) {
        char cb[12]; snprintf(cb, sizeof cb, "CHAIR %d", m->f[i].chair); text(i ? SW - 70 : 8, 40, cb, rgb(31, 26, 10));
    }
    if (m->type == WR_BARB && m->boom_side >= 0 && m->boom_t < 90 && m->boom_t > 0) text_c(SW / 2, 100, "EDGE ARMED", (m->boom_t & 8) ? rgb(31, 14, 4) : rgb(31, 26, 10));
    if (m->state == 0) text_c(SW / 2, 150, "GET READY", rgb(31, 24, 6));
}

/* ---------------------------------------------------------------- menus */
static void draw_title(void) {
    /* The AKI title screens never sit still: the camera drifts across the ring behind the logo. */
    float t = (float)G.frame;
    cyaw = 0.30f * sinf(t * 0.006f); cpit = -0.16f + 0.03f * sinf(t * 0.0043f);
    camx = 0.6f * sinf(t * 0.0031f); camy = 3.6f + 0.25f * sinf(t * 0.0052f); camz = 13; camera_basis();
    draw_arena(); draw_ring();
    G.m.n = 0;
    for (int y = 0; y < 92; y++) for (int x = 0; x < SW; x++) {
        u16 c = fb[y * SW + x]; int a = (92 - y) * 10 / 92; fb[y * SW + x] = shade(c, 32 - a);
    }
    text_c(SW / 2, 22, "NOTAREAL", rgb(31, 30, 26));
    text_c(SW / 2, 36, "WRESTLING 64", rgb(31, 20, 6));
    text_c(SW / 2, 54, "AKI-INSPIRED MATCH ENGINE", rgb(20, 22, 28));
    text_c(SW / 2, 76, "PRESS START", rgb(31, 26, 8));
    text_c(SW / 2, 116, H.title, rgb(26, 24, 18));
}
static void card(int x, int y, int w, int h, int on) {
    rect(x, y, w, h, on ? rgb(31, 24, 6) : rgb(6, 7, 11));
    rect(x + 1, y + 1, w - 2, h - 2, on ? rgb(20, 16, 8) : rgb(11, 12, 19));
}
static int pick_ok(int i, int p2) {
    if (i < 0 || i >= NROSTER || locked(i)) return 0;
    if (G.story && ROSTER[i].sex != (G.story == 2)) return 0;
    if (p2 && i == G.p1) return 0;
    return 1;
}
static void pick_step(int dir, int p2) {
    for (int k = 0; k < NROSTER; k++) { G.sel = (G.sel + NROSTER + dir) % NROSTER; if (pick_ok(G.sel, p2)) return; }
}
static void draw_pick(int p2) {
    camx = 0; camy = 3.6f; camz = 13; cyaw = 0; cpit = -0.16f; camera_basis();
    draw_arena(); draw_ring();
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) fb[y * SW + x] = shade(fb[y * SW + x], 12);
    const char *hd = p2 ? "CHOOSE YOUR OPPONENT" : G.story == 1 ? "MEN'S STORY: CHOOSE" : G.story == 2 ? "WOMEN'S STORY: CHOOSE" : "CHOOSE YOUR WRESTLER";
    text_c(SW / 2, 6, hd, rgb(31, 28, 18));
    for (int i = 0; i < NROSTER && i < 18; i++) {
        int x = 6 + (i % 6) * 52, y = 20 + (i / 6) * 58, on = G.sel == i, ok = pick_ok(i, p2);
        card(x, y, 50, 54, on);
        WrWrestler *w = &ROSTER[i];
        if (locked(i)) { text_c(x + 25, y + 20, "LOCKED", rgb(14, 14, 18)); text_c(x + 25, y + 32, "?", rgb(14, 14, 18)); continue; }
        text_fit(x + 3, y + 4, 46, w->name, on ? rgb(31, 28, 14) : ok ? rgb(22, 23, 30) : rgb(12, 12, 16));
        rect(x + 3, y + 16, 14, 6, TRUNKS[w->trunks_color & 31]); rect(x + 18, y + 16, 14, 6, BOOTS[w->boot_color & 31]); rect(x + 33, y + 16, 14, 6, skin_color(w->skin));
        text(x + 3, y + 26, w->sex ? "WOMAN" : "MAN", ok ? (w->sex ? rgb(30, 14, 22) : rgb(14, 20, 31)) : rgb(12, 12, 16));
        bar(x + 3, y + 38, 44, w->strength, 100, rgb(30, 8, 6)); bar(x + 3, y + 46, 44, w->speed, 100, rgb(8, 24, 8));
    }
    if (G.sel >= 0 && G.sel < NROSTER && !locked(G.sel)) {
        WrWrestler *w = &ROSTER[G.sel];
        card(6, 138, 308, 60, 0);
        text(14, 144, w->name, rgb(31, 28, 14));
        text(14, 158, "POWER", rgb(24, 25, 31)); bar(70, 158, 60, w->strength, 100, rgb(30, 8, 6));
        text(14, 168, "SPEED", rgb(24, 25, 31)); bar(70, 168, 60, w->speed, 100, rgb(8, 24, 8));
        text(14, 178, "SKILL", rgb(24, 25, 31)); bar(70, 178, 60, w->technique, 100, rgb(8, 16, 30));
        text(150, 158, w->heel ? "HEEL" : "FACE", rgb(20, 20, 26));
        text(150, 170, "FINISHER", rgb(24, 25, 31));
        text_fit(150, 182, 160, wr_move(w->finisher) ? wr_move(w->finisher)->name : "", rgb(24, 18, 6));
    }
}
static void draw_type(void) {
    rect(0, 0, SW, SH, rgb(5, 5, 9));
    text_c(SW / 2, 16, "MATCH TYPE", rgb(31, 28, 18));
    for (int i = 0; i < WR_MATCH_TYPES; i++) {
        int y = 32 + i * 19, on = i == G.type;
        card(52, y, 216, 17, on);
        text(64, y + 4, wr_match_name(i), on ? rgb(31, 28, 14) : rgb(19, 21, 27));
        const char *hint = i == WR_SINGLES ? "PINFALL OR SUBMISSION" : i == WR_NODQ ? "NO ROPE BREAKS" :
            i == WR_FALLS ? "FIRST TO TWO FALLS" : i == WR_TRIPLE ? "THREE-WAY DANCE" :
            i == WR_FATAL ? "FOUR WRESTLERS, ONE WINNER" : i == WR_LMS ? "TEN COUNT" :
            i == WR_IRONMAN ? "MOST FALLS IN FIVE MINUTES" : i == WR_CAGE ? "CLIMB OUT TO WIN" : i == WR_TLC ? "GRAB THE BELT" : "EDGES EXPLODE";
        { int nx = 64 + (int)strlen(wr_match_name(i)) * 6 + 12; if (nx + (int)strlen(hint) * 6 <= 264) text(nx, y + 4, hint, rgb(20, 20, 26)); }
    }
}
static void draw_options(void) {
    rect(0, 0, SW, SH, rgb(5, 5, 9));
    text_c(SW / 2, 18, "OPTIONS", rgb(31, 28, 18));
    const char *labels[5] = { "DIFFICULTY", "TIME LIMIT", "ARENA", "ROPE BREAKS", "LIMB DAMAGE" };
    char vals[5][24];
    snprintf(vals[0], 24, "%s", G.difficulty == 0 ? "EASY" : G.difficulty == 1 ? "NORMAL" : "HARD");
    snprintf(vals[1], 24, "%d MIN", G.minutes);
    snprintf(vals[2], 24, "%s", G.arena == 0 ? "ARENA" : G.arena == 1 ? "BACKYARD" : "CAGE");
    snprintf(vals[3], 24, "%s", (H.rules & 1) ? "ON" : "OFF");
    snprintf(vals[4], 24, "%s", (H.rules & 8) ? "ON" : "OFF");
    for (int i = 0; i < 5; i++) {
        int y = 48 + i * 26, on = i == G.opt;
        card(48, y, 224, 22, on);
        text(62, y + 7, labels[i], on ? rgb(31, 28, 14) : rgb(20, 22, 28));
        text(230, y + 7, vals[i], on ? rgb(31, 24, 6) : rgb(18, 20, 26));
    }
    text_c(SW / 2, 214, "A OR B BACK", rgb(18, 20, 26));
}
static void draw_pause(void) {
    draw_match_scene(); hud();
    rect(80, 82, 160, 72, rgb(5, 5, 8)); rect(82, 84, 156, 68, rgb(11, 12, 18));
    text_c(SW / 2, 94, "PAUSED", rgb(31, 28, 18));
    text_c(SW / 2, 114, "A RESUME", rgb(22, 24, 30));
    text_c(SW / 2, 128, "B QUIT TO TITLE", rgb(22, 24, 30));
}
static void draw_menu(void) {
    draw_title();
    card(70, 64, 180, 96, 0);
    static const char *const IT[5] = { "EXHIBITION", "MEN'S STORY", "WOMEN'S STORY", "CREATE WRESTLER", "OPTIONS" };
    for (int i = 0; i < 5; i++) {
        int on = G.menu == i; char b[24]; snprintf(b, sizeof b, "%s%s", IT[i], (i == 1 || i == 2) && (SV.clears & (1 << (i - 1))) ? " *" : "");
        if (on) rect(76, 70 + i * 17 - 2, 168, 14, rgb(20, 16, 8));
        text_c(SW / 2, 70 + i * 17, b, on ? rgb(31, 28, 14) : rgb(20, 22, 28));
    }
    if (!save_ok) text_c(SW / 2, 168, "NO SAVE MEMORY: PROGRESS ENDS AT POWER OFF", rgb(15, 16, 22));
}
static void draw_card(void) {
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) fb[y * SW + x] = rgb(2 + y / 40, 2, 5 + y / 30);
    card(20, 18, 280, 204, 0);
    text_c(SW / 2, 30, G.card_title, rgb(31, 22, 6));
    char b[200]; strncpy(b, G.card_txt, sizeof b - 1); b[sizeof b - 1] = 0;
    int y = 62; char *p = b;
    while (p) { char *q = strchr(p, '|'); if (q) *q = 0; text_c(SW / 2, y, p, rgb(26, 26, 30)); y += 16; p = q ? q + 1 : 0; }
}
#define NCR 20
static const char *const CR_NAME[NCR] = { "NAME", "SEX", "SKIN", "HAIR", "HAIR COLOUR", "SIZE", "OUTFIT", "TRUNKS", "BOOTS", "ACCENT", "POWER", "SPEED", "SKILL", "ENDURANCE", "FINISHER", "BUILD", "PRINT", "PRINT COLOUR", "FACE", "SAVE AND EXIT" };
static const char NAME_CH[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789";
static int cr_points(void) { return 280 - (G.cw.strength + G.cw.speed + G.cw.technique + G.cw.endurance); }
static int finisher_at(int cur, int dir) {
    for (int k = 0; k < wr_move_count(); k++) { cur = (cur + wr_move_count() + dir) % wr_move_count(); if (wr_move(cur)->type == WR_FINISHER) return cur; }
    return cur;
}
static void create_change(int dir) {
    WrWrestler *w = &G.cw; int f = G.cr;
    if (f == 0) { char *c = &w->name[G.cr_cur]; const char *p = strchr(NAME_CH, *c ? *c : ' '); int k = p ? (int)(p - NAME_CH) : 0; k = (k + (int)sizeof NAME_CH - 1 + dir) % ((int)sizeof NAME_CH - 1); *c = NAME_CH[k]; for (int j = 0; j < G.cr_cur; j++) if (!w->name[j]) w->name[j] = ' '; }
    else if (f == 1) w->sex ^= 1;
    else if (f == 2) w->skin = (w->skin + 8 + dir) & 7;
    else if (f == 3) w->hair = (w->hair + 8 + dir) & 7;
    else if (f == 4) w->hairc = (w->hairc + 8 + dir) & 7;
    else if (f == 5) w->weight_class = (w->weight_class + 3 + dir) % 3;
    else if (f == 6) w->top ^= 1;
    else if (f == 7) w->trunks_color = (w->trunks_color + 32 + dir) & 31;
    else if (f == 8) w->boot_color = (w->boot_color + 32 + dir) & 31;
    else if (f == 9) w->accent_color = (w->accent_color + 32 + dir) & 31;
    else if (f >= 10 && f <= 13) {
        u8 *v = f == 10 ? &w->strength : f == 11 ? &w->speed : f == 12 ? &w->technique : &w->endurance;
        int nv = *v + dir * 5; if (nv < 30 || nv > 95) return; if (dir > 0 && cr_points() < 5) return; *v = (u8)nv;
    }
    else if (f == 14) { w->finisher = (u8)finisher_at(w->finisher, dir); w->moves[9] = w->finisher; }
    else if (f == 15) w->pad[1] = (u8)((w->pad[1] & ~3) | (((w->pad[1] & 3) + 4 + dir) & 3));
    else if (f == 16) w->pad[1] = (u8)((w->pad[1] & ~12) | (((((w->pad[1] >> 2) & 3) + 4 + dir) & 3) << 2));
    else if (f == 18) w->pad[0] = (u8)((w->pad[0] & 15) | (((((w->pad[0] >> 4) + NFACE + dir) % NFACE) & 15) << 4));
    else if (f == 17) w->pad[1] = (u8)((w->pad[1] & 15) | (((((w->pad[1] >> 4) & 15) + 16 + dir) & 15) << 4));
}
static void draw_create(void) {
    camx = 0; camy = 1.2f; camz = 4.4f; cyaw = 0; cpit = -0.05f; camera_basis();
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) fb[y * SW + x] = rgb(3 + y / 30, 3 + y / 40, 8 + y / 20);
    obox(-1.0f, 0.1f, 0, 1.3f, 0.1f, 1.3f, 0, 0, rgb(8, 18, 28));
    static WrMatch pm; memset(&pm, 0, sizeof pm); pm.n = 1; pm.frames = G.frame; pm.roster[0] = G.cw; pm.f[0].hp = pm.f[0].max_hp = 100; pm.f[0].state = FS_TAUNT; pm.f[0].t = (G.frame / 2) % 40; pm.f[0].dur = 40; pm.roster[0].taunt = 1;
    FigLook l = look_of(&G.cw); FigState st; fig_state(&pm, 0, &st);
    FigWear wr = { 0, { 0, 0, 0, 0 }, 0 }; float cam[3] = { camx, camy, camz };
    fig_draw(&l, &wr, &st, -1.0f, 0, 3.1416f + sinf((float)G.frame * 0.02f) * 0.6f, cam, fig_emit, 0);
    card(150, 6, 166, 228, 0);
    char b[40]; snprintf(b, sizeof b, "POINTS LEFT %d", cr_points()); text(156, 10, b, rgb(31, 26, 8));
    for (int i = 0; i < NCR; i++) {
        int y = 22 + i * 10, on = G.cr == i; u16 c = on ? rgb(31, 28, 14) : rgb(20, 22, 28);
        if (on) rect(152, y - 2, 162, 12, rgb(20, 16, 8));
        text(156, y, CR_NAME[i], c);
        WrWrestler *w = &G.cw; char v[24] = "";
        if (i == 0) { char nm[12]; memcpy(nm, w->name, 10); nm[10] = 0; snprintf(v, sizeof v, "%s", nm); }
        else if (i == 1) snprintf(v, sizeof v, "%s", w->sex ? "WOMAN" : "MAN");
        else if (i == 5) snprintf(v, sizeof v, "%s", w->weight_class == 0 ? "LIGHT" : w->weight_class == 1 ? "MEDIUM" : "HEAVY");
        else if (i == 6) snprintf(v, sizeof v, "%s", w->top ? "TOP" : "BARE");
        else if (i == 14) snprintf(v, sizeof v, "%.10s", wr_move(w->finisher) ? wr_move(w->finisher)->name : "");
        else if (i == 15) snprintf(v, sizeof v, "%s", (const char *[]){ "NORMAL", "LEAN", "MUSCLE", "MASSIVE" }[w->pad[1] & 3]);
        else if (i == 16) snprintf(v, sizeof v, "%s", (const char *[]){ "NONE", "LOGO", "STRIPE", "FRONT+BACK" }[(w->pad[1] >> 2) & 3]);
        else if (i == 17) rect(262, y, 20, 8, TRUNKS[(((w->pad[1] >> 4) & 15) * 2) & 31]);
        else if (i == 18) { if (w->pad[0] >> 4) snprintf(v, sizeof v, "FACE %d", w->pad[0] >> 4); else snprintf(v, sizeof v, "NONE"); }
        if (i == 2) rect(262, y, 20, 8, skin_color(w->skin)); else if (i == 3) { snprintf(v, sizeof v, "STYLE %d", w->hair + 1); }
        else if (i == 4) rect(262, y, 20, 8, hair_color(w->hairc)); else if (i == 7) rect(262, y, 20, 8, TRUNKS[w->trunks_color & 31]);
        else if (i == 8) rect(262, y, 20, 8, BOOTS[w->boot_color & 31]); else if (i == 9) rect(262, y, 20, 8, TRUNKS[w->accent_color & 31]);
        else if (i >= 10 && i <= 13) bar(236, y + 1, 70, i == 10 ? w->strength : i == 11 ? w->speed : i == 12 ? w->technique : w->endurance, 100, rgb(14, 22, 30));
        if (v[0]) text(i == 0 ? 218 : 236, y, v, c);
    }
    if (G.cr == 0) rect(218 + G.cr_cur * 6, 22 + 8, 5, 1, rgb(31, 26, 8));
}
static void draw_result(void) {
    draw_match_scene();
    rect(40, 70, 240, 100, rgb(4, 4, 7)); rect(42, 72, 236, 96, rgb(12, 13, 20));
    if (G.m.winner >= 0) {
        text_c(SW / 2, 84, G.m.roster[G.m.winner].name, rgb(31, 28, 14));
        text_c(SW / 2, 102, "WINS", rgb(31, 22, 8));
    } else text_c(SW / 2, 92, "DRAW", rgb(28, 26, 20));
    if (G.story) { char cb[24]; snprintf(cb, sizeof cb, "CHAPTER %d OF 6", G.chap + 1); text_c(SW / 2, 112, cb, rgb(20, 20, 26)); }
    text_c(SW / 2, 124, !G.story ? "A REMATCH" : G.m.winner == 0 ? "A CONTINUE" : "A TRY AGAIN", rgb(22, 24, 30));
    text_c(SW / 2, 138, "B TITLE", rgb(22, 24, 30));
}

/* ---------------------------------------------------------------- input/audio */
static unsigned held, pressed;
static void poll_input(void) {
    joypad_poll();
    joypad_buttons_t h = joypad_get_buttons_held(JOYPAD_PORT_1);
    joypad_buttons_t p = joypad_get_buttons_pressed(JOYPAD_PORT_1);
    joypad_inputs_t in = joypad_get_inputs(JOYPAD_PORT_1);
    held = 0;
    if (h.d_up || in.stick_y > 28) held |= 1;
    if (h.d_down || in.stick_y < -28) held |= 2;
    if (h.d_left || in.stick_x < -28) held |= 4;
    if (h.d_right || in.stick_x > 28) held |= 8;
    if (h.a) held |= 16; if (h.b) held |= 32; if (h.z) held |= 64; if (h.r) held |= 128;
    if (h.c_down) held |= 256; if (h.c_up) held |= 512; if (h.c_left) held |= 1024; if (h.start) held |= 2048;
    pressed = 0;
    if (p.d_up) pressed |= 1; if (p.d_down) pressed |= 2;
    if (p.d_left) pressed |= 4; if (p.d_right) pressed |= 8;
    if (p.a) pressed |= 16; if (p.b) pressed |= 32; if (p.z) pressed |= 64; if (p.r) pressed |= 128;
    if (p.c_down) pressed |= 256; if (p.c_up) pressed |= 512; if (p.c_left) pressed |= 1024; if (p.start) pressed |= 2048;
}
#define BTN(n) (held & (n))
#define PR(n) (pressed & (n))

    /* Two raspy voices and a noise burst; enough for hits, the bell and the crowd. The song is mixed over them. */
static int bf[2], bl[2], nz; static uint32_t bph[2], lfsr = 1;
static void snd_fill(void) {
    if (!audio_can_write()) return;
    short *b = audio_write_begin(); int n = audio_get_buffer_length();
    for (int i = 0; i < n; i++) {
        int s = 0;
        for (int v = 0; v < 2; v++) if (bl[v]) { bph[v] += (uint32_t)bf[v] * 65536u / 28800u; s += ((bph[v] & 0xFFFF) < 32768 ? 1 : -1) * 1800; }
        if (nz) { lfsr = (lfsr >> 1) ^ (-(lfsr & 1u) & 0xB400u); s += (lfsr & 1 ? 1 : -1) * nz * 180; }
        b[i * 2] = b[i * 2 + 1] = (short)s;
    }
    akim_render(b, n, 28800);
    audio_write_end();
    for (int v = 0; v < 2; v++) if (bl[v]) bl[v]--;
    if (nz) nz--;
}
static void beep(int hz, int ch) { bf[ch & 1] = hz; bl[ch & 1] = 7; }
static void hitfx(void) { nz = 8; }

static void present(void) {
    surface_t *d = display_get();
    u16 *dst = (u16 *)d->buffer; int stride = d->stride / 2;
    for (int y = 0; y < SH; y++) {
        u16 *row = dst + y * stride; const u16 *s = fb + y * SW;
        for (int x = 0; x < SW; x++) {
            u16 c = s[x]; row[x] = (u16)(((c & 31) << 11) | (((c >> 5) & 31) << 6) | (((c >> 10) & 31) << 1) | 1);
        }
    }
    data_cache_hit_writeback(d->buffer, d->stride * d->height);
    display_show(d); snd_fill();
}

/* ---------------------------------------------------------------- main loop */
int main(void) {
    debug_init_isviewer(); debug_init_usblog();
    dfs_init(DFS_DEFAULT_LOCATION);
    display_init(RESOLUTION_320x240, DEPTH_16_BPP, 3, GAMMA_NONE, FILTERS_DISABLED);
    joypad_init(); audio_init(28800, 4);   /* the AKI cartridges run 28,800 Hz; the DAC divider is 1690 */
    notareal_splash_cpu();
    load_game_data(); load_face_wraps(); fig_tex_hook = fig_emit_tex; fig_gou_hook = fig_emit_gou; save_load(); custom_slot();
    MUSIC = gamedata_section("AKIM", &MUSIC_LEN);
    music("MENU");
    G.p1 = 0; G.p2 = 1; G.type = H.match_type < WR_MATCH_TYPES ? H.match_type : WR_SINGLES;
    G.difficulty = H.difficulty; G.minutes = H.time_minutes ? H.time_minutes : 5; G.arena = H.arena;
    G.mode = M_TITLE; G.sel = 0; G.opt = 0; G.story = 0;
    for (;;) {
        poll_input();
        G.frame++;
        akim_tick();
        if (G.mode == M_MATCH) {
            WrInput in; memset(&in, 0, sizeof in);
            in.x = (BTN(8) ? 100 : 0) - (BTN(4) ? 100 : 0);
            in.y = (BTN(1) ? 100 : 0) - (BTN(2) ? 100 : 0);
            in.a = PR(16) != 0; in.b = PR(32) != 0;
            in.z = BTN(64) != 0; in.z_edge = PR(64) != 0;
            in.run = BTN(128) != 0; in.pin = PR(256) != 0; in.taunt = PR(512) != 0; in.climb = PR(1024) != 0;
            in.start = PR(2048) != 0;
            int before = G.m.over;
            wr_step(&G.m, &in, 1);
            if (G.m.hit_stop > 0) hitfx();
            if (PR(2048)) G.mode = M_PAUSE;
            if (!before && G.m.over) { G.mode = M_RESULT; beep(880, 0); beep(1320, 1); }
            draw_match_scene(); hud();
        } else if (G.mode == M_TITLE) {
            music("MENU");
            draw_title();
            if (PR(2048) || PR(16)) { G.mode = M_MENU; G.menu = 0; beep(660, 0); }
        } else if (G.mode == M_MENU) {
            music("MENU");
            if (PR(1)) G.menu = (G.menu + 4) % 5;
            if (PR(2)) G.menu = (G.menu + 1) % 5;
            if (PR(16) || PR(2048)) {
                beep(660, 0);
                if (G.menu == 4) G.mode = M_OPTIONS;
                else if (G.menu == 3) { G.cw = ROSTER[CUSTOM >= 0 ? CUSTOM : 0]; G.cr = 0; G.cr_cur = 0; G.mode = M_CREATE; }
                else { G.story = G.menu; G.mode = M_P1; if (!pick_ok(G.p1, 0)) G.p1 = first_ok(0); G.sel = G.p1; }
            }
            if (PR(32)) G.mode = M_TITLE;
            draw_menu();
        } else if (G.mode == M_CREATE) {
            if (PR(1)) G.cr = (G.cr + NCR - 1) % NCR;
            if (PR(2)) G.cr = (G.cr + 1) % NCR;
            if (PR(4)) create_change(-1);
            if (PR(8)) create_change(1);
            if (PR(16)) {
                if (G.cr == 0) G.cr_cur = (G.cr_cur + 1) % 10;
                else if (G.cr == NCR - 1 && CUSTOM >= 0) {
                    for (int k = 9; k >= 0; k--) { if (G.cw.name[k] == ' ') G.cw.name[k] = 0; else break; }
                    if (!G.cw.name[0]) strcpy(G.cw.name, "YOU");
                    G.cw.moves[9] = G.cw.finisher; ROSTER[CUSTOM] = G.cw; SV.custom = G.cw; SV.has_custom = 1; save_store();
                    beep(990, 0); G.mode = M_MENU;
                }
            }
            if (PR(32)) G.mode = M_MENU;
            draw_create();
        } else if (G.mode == M_CARD) {
            draw_card();
            if (PR(16) || PR(2048)) {
                beep(660, 0);
                if (G.card_next) to_title(); else { start_match(); { char s2[6]; snprintf(s2, sizeof s2, "THM%d", G.p1 & 3); music(s2); } }
            }
        } else if (G.mode == M_P1 || G.mode == M_P2) {
            int p2 = G.mode == M_P2;
            if (G.story == 0 || G.mode == M_P1) {
                if (PR(4)) pick_step(-1, p2);
                if (PR(8)) pick_step(1, p2);
                if (PR(1)) for (int k = 0; k < 6; k++) { G.sel = (G.sel + NROSTER - 1) % NROSTER; if (pick_ok(G.sel, p2) && k >= 5) break; }
                if (PR(2)) for (int k = 0; k < 6; k++) { G.sel = (G.sel + 1) % NROSTER; if (pick_ok(G.sel, p2) && k >= 5) break; }
                if (!pick_ok(G.sel, p2)) pick_step(1, p2);
            }
            if (PR(16) && pick_ok(G.sel, p2)) {
                if (!p2) {
                    G.p1 = G.sel;
                    if (G.story) { G.chap = 0; story_setup(); story_card(); }
                    else { G.mode = M_P2; G.sel = first_ok(1); }
                } else { G.p2 = G.sel; G.mode = M_TYPE; G.type = H.match_type < WR_MATCH_TYPES ? H.match_type : WR_SINGLES; }
            }
            if (PR(32)) { if (p2) { G.mode = M_P1; G.sel = G.p1; } else G.mode = M_MENU; }
            { char s[6]; snprintf(s, sizeof s, "THM%d", G.sel & 3); music(s); }   /* the theme of whoever is highlighted */
            draw_pick(p2);
        } else if (G.mode == M_TYPE) {
            if (PR(1)) G.type = (G.type + WR_MATCH_TYPES - 1) % WR_MATCH_TYPES;
            if (PR(2)) G.type = (G.type + 1) % WR_MATCH_TYPES;
            if (PR(16)) { start_match(); beep(990, 0); { char s[6]; snprintf(s, sizeof s, "THM%d", G.p1 & 3); music(s); } }
            if (PR(32)) G.mode = M_P2;
            draw_type();
        } else if (G.mode == M_OPTIONS) {
            if (PR(1)) G.opt = (G.opt + 4) % 5;
            if (PR(2)) G.opt = (G.opt + 1) % 5;
            int dir = PR(8) ? 1 : PR(4) ? -1 : 0;
            if (dir) {
                if (G.opt == 0) G.difficulty = (G.difficulty + 3 + dir) % 3;
                else if (G.opt == 1) G.minutes = G.minutes == 5 ? 10 : G.minutes == 10 ? 15 : 5;
                else if (G.opt == 2) G.arena = (G.arena + 3 + dir) % 3;
                else if (G.opt == 3) H.rules ^= 1;
                else if (G.opt == 4) H.rules ^= 8;
            }
            if (PR(16) || PR(32)) G.mode = M_MENU;
            draw_options();
        } else if (G.mode == M_PAUSE) {
            if (PR(16)) G.mode = M_MATCH;
            if (PR(32)) to_title();
            draw_pause();
        } else if (G.mode == M_RESULT) {
            if (PR(16)) {
                if (G.story && G.m.winner == 0) { G.chap++; if (G.chap >= 6) story_finish(); else { story_setup(); story_card(); } }
                else { start_match(); }
            }
            if (PR(32)) to_title();
            draw_result();
        }
        present();
    }
    return 0;
}
