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
#include "nr_present32.h"
#include "../../w3soft/source/nrg.h"

extern const unsigned char nr_gamedata[];
#include "../../w3soft/source/font_data.h"
#include "assets.h"

#include "soft.h"
#include "fig.h"

/* Frame-work counters, read by the host benchmark (ds/tests/wr64_frame_bench.c) and cost nothing to keep:
 * how often the arena is re-projected, how often the crowd is recomposed, how many framebuffer copies a frame
 * makes and how many bytes they move. They are what "the frame rate is low" looks like in numbers. */
unsigned wr64_stat_rebuild, wr64_stat_crowd, wr64_stat_passes, wr64_stat_figs;
unsigned long wr64_stat_bytes;
static unsigned sim_ms, sim_t10;   /* fixed-timestep accumulator (see sim_ticks) */
static void fb_copy(u16 *dst, const u16 *src) { memcpy(dst, src, sizeof fb); wr64_stat_passes++; wr64_stat_bytes += sizeof fb; }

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
    H.rules = 1 | 2 | 4 | 8; strcpy(H.title, "SQUARED CIRCLE ICONS");
    H.ring_r = 24; H.ring_g = 8; H.ring_b = 10; H.mat_r = 8; H.mat_g = 18; H.mat_b = 30;
    H.rope_r = 30; H.rope_g = 24; H.rope_b = 8; H.apron_r = 12; H.apron_g = 12; H.apron_b = 16;
    H.crowd = 1; H.lights = 1; H.logo = 1;
    NROSTER = 13;
    H.wrestler_count = 13;
    /* the Notareal cast (owner, 2026-12-07): his own characters only, 9 men and 4 women (he has no more women yet, so 50/50 waits);
       PYTHON opens when the women's story is cleared, HEATHER when the men's is (pad[0]) */
    static const struct { const char *n; u8 sex, skin, hair, hairc, wc, ai, pw, sp, en, te, fin, heel, tr, bt, ac, unl, fs, sh, tk; } D[13] = {
        { "STEVE", 0, 2, 1, 0, 1, 2, 70, 64, 72, 66, 19, 0, 8, 12, 7, 0, 2, 0, 4 },
        { "JOE", 0, 0, 2, 0, 0, 3, 48, 80, 50, 74, 19, 1, 16, 9, 20, 0, 4, 3, 2 },
        { "SQUID", 0, 0, 7, 4, 2, 1, 76, 34, 86, 50, 18, 0, 20, 4, 14, 0, 1, 2, 7 },
        { "AUSTIN", 0, 4, 4, 0, 0, 3, 58, 76, 60, 70, 19, 0, 12, 5, 11, 0, 2, 1, 3 },
        { "MONTE", 0, 0, 1, 1, 2, 2, 78, 52, 74, 62, 18, 0, 1, 3, 5, 0, 1, 0, 1 },
        { "DANNY", 0, 0, 0, 5, 2, 1, 84, 40, 82, 52, 18, 0, 4, 2, 24, 0, 3, 2, 6 },
        { "THE THIEF", 0, 0, 1, 0, 0, 4, 60, 78, 58, 76, 19, 1, 28, 25, 26, 0, 4, 4, 9 },
        { "ROOKIE", 0, 1, 1, 0, 0, 3, 56, 72, 62, 58, 19, 0, 8, 5, 7, 0, 0, 1, 4 },
        { "PYTHON", 0, 5, 6, 0, 2, 4, 88, 44, 84, 56, 20, 1, 4, 2, 24, 1, 7, 0, 6 },
        { "REBECCA", 1, 0, 2, 1, 1, 3, 56, 70, 60, 66, 19, 0, 17, 17, 21, 0, 9, 1, 5 },
        { "DR VANE", 1, 0, 5, 4, 1, 1, 66, 60, 68, 82, 20, 1, 28, 25, 26, 0, 12, 4, 9 },
        { "MICHELLE", 1, 1, 4, 2, 0, 1, 52, 70, 56, 90, 20, 1, 12, 5, 11, 0, 9, 0, 10 },
        { "HEATHER", 1, 1, 3, 6, 0, 2, 50, 76, 56, 62, 19, 0, 23, 21, 28, 2, 9, 3, 2 },
    };
    for (int i = 0; i < 13; i++) {
        WrWrestler *w = &ROSTER[i]; memset(w, 0, sizeof *w); strncpy(w->name, D[i].n, 15);
        w->sex = D[i].sex; w->skin = D[i].skin; w->hair = D[i].hair; w->hairc = D[i].hairc; w->eyes = 1; w->beard = D[i].fs;
        w->top = D[i].sh; w->pants = D[i].tk; w->boots = 4; w->finisher = D[i].fin; w->heel = D[i].heel;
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
#define NFACE_STYLE WR_NFACE_STYLE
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
    memset(w, 0, sizeof *w); strcpy(w->name, "YOU"); w->sex = 0; w->skin = 2; w->hair = 1; w->hairc = 1; w->eyes = 1; w->top = 1; w->pants = 0; w->boots = 4;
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
typedef enum { M_TITLE, M_P1, M_P2, M_TYPE, M_OPTIONS, M_MATCH, M_PAUSE, M_RESULT, M_MENU, M_CARD, M_CREATE, M_SETUP } Mode;
static struct {
    Mode mode;
    WrMatch m;
    int p1, p2, type, sel, opt, difficulty, minutes, arena, tab, row;
    int prev_a, prev_b, prev_start, prev_up, prev_down, prev_left, prev_right, prev_cdown, prev_cup, prev_cleft;
    int frame, ready;
    int shake;
    int story, chap, p3, menu;                  /* story: 0 none, 1 men's, 2 women's */
    const char *card_title, *card_txt; int card_next;   /* card_next 0 = into the match, 1 = back to the menu */
    int cr, cr_cur; WrWrestler cw;                      /* create-a-wrestler cursor, name cursor, work copy */
} G;

static int ck_valid;   /* the cached arena layers (see draw_match_scene) are stale once a new match starts */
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
    G.mode = M_MATCH; G.frame = 0; G.shake = 0; ck_valid = 0; sim_ms = 0; sim_t10 = 0;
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

/* ---------------------------------------------------------------- prerendered arena art */
static u16 MAT_TEX[WR_MAT_W * WR_MAT_H], APRON_TEX[3][WR_APRON_W * WR_APRON_H]; static int arena_ready;
/* the apron is drawn at three light levels (front 28, sides 22, back 18): one pre-shaded copy each, drawn unlit */
static const u16 *apron_tex(int lit) { int i = lit >= 28 ? 0 : lit >= 22 ? 1 : 2; return APRON_TEX[i]; }
/* The crowd tiers are drawn at four fixed light levels, so each level gets a pre-shaded copy of the stand texture
 * once: the big stand quads then fill with no per-pixel light multiply (soft.h's unlit textured path). */
static u16 CROWD_T[4][WR_CROWD_W * WR_CROWD_H]; static int crowd_ok;
static const u16 *crowd_tex(int lit) {
    static const int L[4] = { 24, 22, 20, 18 };
    if (!crowd_ok) {
        for (int i = 0; i < 4; i++) for (int k = 0; k < WR_CROWD_W * WR_CROWD_H; k++) { u16 c = WR_CROWD[k]; CROWD_T[i][k] = c ? shade(c, L[i]) : 0; }
        crowd_ok = 1;
    }
    for (int i = 0; i < 4; i++) if (L[i] == lit) return CROWD_T[i];
    return WR_CROWD;   /* unknown level: the call falls back to the lit path */
}
static void arena_compose(void) {
    u16 ringc = rgb(H.ring_r ? H.ring_r : 24, H.ring_g ? H.ring_g : 8, H.ring_b ? H.ring_b : 10);
    u16 matc = rgb(H.mat_r ? H.mat_r : 8, H.mat_g ? H.mat_g : 18, H.mat_b ? H.mat_b : 30);
    u16 apronc = rgb(H.apron_r ? H.apron_r : 12, H.apron_g ? H.apron_g : 12, H.apron_b ? H.apron_b : 16);
    u16 pm[8] = { 0, ringc, matc, shade(matc, 12), 0x7fff, 0x8421, rgb(30, 24, 8), 0 };
    for (int k = 0; k < WR_MAT_W * WR_MAT_H; k++) { unsigned v = WR_MAT[k]; MAT_TEX[k] = v ? shade(shade(pm[v >> 5], v & 31), 30) : 0; }   /* mat light baked in: drawn unlit (31) */
    u16 pa[8] = { 0, ringc, apronc, shade(apronc, 12), 0x7fff, 0x8421, rgb(30, 24, 8), 0 };
    static const int AL[3] = { 28, 22, 18 };
    for (int i = 0; i < 3; i++) for (int k = 0; k < WR_APRON_W * WR_APRON_H; k++) { unsigned v = WR_APRON[k]; APRON_TEX[i][k] = v ? shade(shade(pa[v >> 5], v & 31), AL[i]) : 0; }
    arena_ready = 1;
}
/* a textured quad: corners clockwise from top-left, uv spans u0..u1 / v0..v1 */
static inline __attribute__((always_inline)) void tquad(V3 a, V3 b, V3 c, V3 d, const u16 *tex, int tw, int th, float u0, float v0, float u1, float v1, int lit) {
    V3 p[4] = { a, b, c, d }; float uv[4][2] = { { u0, v0 }, { u1, v0 }, { u1, v1 }, { u0, v1 } }; int l[4] = { lit, lit, lit, lit };
    fill_poly_tex(p, uv, l, 4, tex, tw, th);
}
/* a camera-facing sprite (fans): integer-stepped, nearest sampled, 0 = clear */
static void billboard(float x, float y, float z, float wm, float hm, const u16 *tex, int tw, int th, int lit) {
    float dx = x - camx, dy = y - camy, dz = z - camz; float zz = dx * Fx + dy * Fy + dz * Fz; if (zz < NEARZ) return;
    float rx = dx * Rx + dy * Ry + dz * Rz, ry = dx * Ux + dy * Uy + dz * Uz;
    int cx = SW / 2 + (int)(rx * FOC / zz), by = SH / 2 - (int)(ry * FOC / zz), dw = (int)(wm * FOC / zz), dh = (int)(hm * FOC / zz);
    if (dw < 2 || dh < 2) return; int x0 = cx - dw / 2, y0 = by - dh; if (x0 >= SW || x0 + dw < 0 || y0 >= SH || y0 + dh < 0) return;
    int ya = y0 < 0 ? 0 : y0, yb = y0 + dh > SH ? SH : y0 + dh, xa = x0 < 0 ? 0 : x0, xb = x0 + dw > SW ? SW : x0 + dw;
    /* 16.16 texture stepping: one divide per billboard, not one per pixel */
    int du = (int)(((long long)tw << 16) / (dw > 0 ? dw : 1));
    int fu0 = (xa - x0) * du;
    for (int yy = ya; yy < yb; yy++) {
        const u16 *tr = tex + ((yy - y0) * th / dh) * tw; u16 *row = fb + yy * SW; int fu = fu0;
        for (int xx = xa; xx < xb; xx++, fu += du) { int u = fu >> 16; if (u < 0) u = 0; else if (u >= tw) u = tw - 1; u16 c = tr[u]; if (c) row[xx] = shade(c, lit); }
    }
}
static void draw_arena_static(void) {
    if (!arena_ready) arena_compose();
    for (int y = 0; y < SH; y++) { u16 c = rgb(2 + y / 60, 2 + y / 70, 5 + y / 40); for (int x = 0; x < SW; x++) fb[y * SW + x] = c; }
    int fr = G.frame;
    /* arena floor and the stage at the back */
    obox(0, -0.3f, -2, 22, 0.1f, 20, 0, 0, rgb(4, 5, 9));
    obox(0, 0.45f, -16.2f, 10, 0.45f, 2.4f, 0, 0, rgb(5, 5, 8)); obox(0, 0.92f, -13.9f, 10, 0.03f, 0.03f, 0, 0, rgb(28, 24, 10));
    tquad((V3){ -8.5f, 9.0f, -18.4f }, (V3){ 8.5f, 9.0f, -18.4f }, (V3){ 8.5f, 2.2f, -18.4f }, (V3){ -8.5f, 2.2f, -18.4f }, WR_TRON, WR_TRON_W, WR_TRON_H, 0, 0, 1, 1, 31);
    obox(-9.3f, 5.6f, -18.3f, 0.45f, 4.0f, 0.4f, 0, 0, rgb(7, 7, 9)); obox(9.3f, 5.6f, -18.3f, 0.45f, 4.0f, 0.4f, 0, 0, rgb(7, 7, 9));
    /* lighting truss and lamps */
    obox(0, 11.0f, -10.0f, 15, 0.14f, 0.14f, 0, 0, rgb(8, 8, 10)); obox(0, 11.0f, -4.0f, 15, 0.14f, 0.14f, 0, 0, rgb(8, 8, 10));
    for (int k = -6; k <= 6; k++) { u16 lc = ((k + (fr >> 5)) & 3) == 0 ? rgb(31, 28, 20) : rgb(22, 20, 14); obox(k * 2.2f, 10.6f, -10.0f, 0.16f, 0.14f, 0.16f, 0, 0, lc); obox(k * 2.2f, 10.6f, -4.0f, 0.16f, 0.14f, 0.16f, 0, 0, lc); }
    /* entrance ramp from the stage to the ring */
    tquad((V3){ -1.6f, 1.0f, -14.6f }, (V3){ 1.6f, 1.0f, -14.6f }, (V3){ 1.6f, 0.0f, -7.3f }, (V3){ -1.6f, 0.0f, -7.3f }, WR_RAMP, WR_RAMP_W, WR_RAMP_H, 0, 0, 1, 1, 28);
    obox(-1.7f, 0.6f, -11.0f, 0.05f, 0.45f, 3.7f, 0.0f, 0.13f, rgb(10, 10, 12)); obox(1.7f, 0.6f, -11.0f, 0.05f, 0.45f, 3.7f, 0.0f, 0.13f, rgb(10, 10, 12));
    /* the stands: crowd riser texture on every tier, left and right of the ring and left and right of the ramp */
    for (int k = 3; k >= 0; k--) {
        float h = 0.9f + k * 1.15f, off = 9.4f + k * 1.7f; int lit = 24 - k * 2; const u16 *ct = crowd_tex(lit);
        for (int sd = -1; sd <= 1; sd += 2) {
            obox(sd * (off + 0.9f), h * 0.5f, -3, 0.9f, h * 0.5f, 10, 0, 0, rgb(6, 6, 9));
            tquad((V3){ sd * off, h, sd > 0 ? 7.0f : -13.0f }, (V3){ sd * off, h, sd > 0 ? -13.0f : 7.0f }, (V3){ sd * off, h - 1.0f, sd > 0 ? -13.0f : 7.0f }, (V3){ sd * off, h - 1.0f, sd > 0 ? 7.0f : -13.0f }, ct, WR_CROWD_W, WR_CROWD_H, 0, 0, 3.0f, 1, 32);
        }
        float zb = -11.0f - k * 1.5f; h = 0.9f + k * 1.0f;
        for (int sd = -1; sd <= 1; sd += 2) {
            obox(sd * 5.8f, h * 0.5f, zb - 0.7f, 3.5f, h * 0.5f, 0.7f, 0, 0, rgb(6, 6, 9));
            tquad((V3){ sd * 2.4f, h, zb }, (V3){ sd * 9.2f, h, zb }, (V3){ sd * 9.2f, h - 0.95f, zb }, (V3){ sd * 2.4f, h - 0.95f, zb }, ct, WR_CROWD_W, WR_CROWD_H, 0, 0, 1.4f, 1, 32);
        }
    }
}
static void draw_fans(void) {
    int fr = G.frame;
    /* fans in front of the risers (bobbing; harder when someone is hurt) */
    int hype = 0; for (int i = 0; i < G.m.n; i++) if (G.m.f[i].state == FS_DOWN) hype = 1;
    for (int row = 0; row < 3; row++) for (int i = 0; i < 12; i++) {
        float h = 0.9f + row * 1.15f, off = 9.1f + row * 1.7f, zz = -12.0f + i * 1.55f + (row & 1) * 0.7f; int v = (i * 5 + row * 7) % WR_NFAN; float bob = sinf(fr * (hype ? 0.34f : 0.17f) + i * 1.7f + row) * (hype ? 0.16f : 0.07f);
        billboard(-off + 0.5f, h + bob, zz, 0.62f, 0.9f, WR_FANS + v * (WR_FAN_W * WR_FAN_H), WR_FAN_W, WR_FAN_H, 26 - row * 2);
        billboard(off - 0.5f, h + bob * 0.8f, zz - 0.3f, 0.62f, 0.9f, WR_FANS + ((v + 5) % WR_NFAN) * (WR_FAN_W * WR_FAN_H), WR_FAN_W, WR_FAN_H, 26 - row * 2);
    }
    for (int row = 0; row < 3; row++) for (int i = 0; i < 6; i++) {
        float h = 0.9f + row * 1.0f, zb = -11.0f - row * 1.5f; int v = (i * 3 + row * 5 + 2) % WR_NFAN; float bob = sinf(fr * 0.19f + i * 2.1f + row) * (hype ? 0.15f : 0.07f);
        billboard(-3.4f - i * 1.0f, h + bob, zb + 0.4f, 0.62f, 0.9f, WR_FANS + v * (WR_FAN_W * WR_FAN_H), WR_FAN_W, WR_FAN_H, 24 - row * 2);
        billboard(3.4f + i * 1.0f, h + bob, zb + 0.4f, 0.62f, 0.9f, WR_FANS + ((v + 7) % WR_NFAN) * (WR_FAN_W * WR_FAN_H), WR_FAN_W, WR_FAN_H, 24 - row * 2);
    }
}
static void draw_barricade(void) {
    /* the barricade around the ringside */
    for (int sd = -1; sd <= 1; sd += 2) { obox(sd * 8.2f, 0.45f, -2, 0.12f, 0.45f, 9.5f, 0, 0, rgb(10, 10, 13)); obox(sd * 8.2f, 0.93f, -2, 0.16f, 0.04f, 9.5f, 0, 0, rgb(20, 18, 10)); }
    for (int sd = -1; sd <= 1; sd += 2) obox(sd * 4.9f, 0.45f, -8.6f, 3.2f, 0.45f, 0.12f, 0, 0, rgb(10, 10, 13));
}

static void draw_arena(void) { draw_arena_static(); draw_fans(); draw_barricade(); }

static void draw_ring(void) {
    u16 ringc = rgb(H.ring_r ? H.ring_r : 24, H.ring_g ? H.ring_g : 8, H.ring_b ? H.ring_b : 10);
    u16 matc = rgb(H.mat_r ? H.mat_r : 8, H.mat_g ? H.mat_g : 18, H.mat_b ? H.mat_b : 30);
    u16 ropec = rgb(H.rope_r ? H.rope_r : 30, H.rope_g ? H.rope_g : 24, H.rope_b ? H.rope_b : 8);
    if (G.m.type == WR_BARB) ropec = rgb(13, 13, 15);
    u16 apronc = rgb(H.apron_r ? H.apron_r : 12, H.apron_g ? H.apron_g : 12, H.apron_b ? H.apron_b : 16);
    if (!arena_ready) arena_compose();
    obox(0, -0.1f, 0, 6.3f, 0.12f, 6.3f, 0, 0, rgb(6, 6, 9));
    tquad((V3){ -6, 0.19f, -6 }, (V3){ 6, 0.19f, -6 }, (V3){ 6, 0.19f, 6 }, (V3){ -6, 0.19f, 6 }, MAT_TEX, WR_MAT_W, WR_MAT_H, 0, 0, 1, 1, 32);
    { const float y0 = 0.19f, y1 = -0.48f, E = 6.3f;      /* the apron skirt on all four sides, prerendered with the logo */
      tquad((V3){ -E, y0, E }, (V3){ E, y0, E }, (V3){ E, y1, E }, (V3){ -E, y1, E }, apron_tex(28), WR_APRON_W, WR_APRON_H, 0, 0, 2, 1, 32);
      tquad((V3){ E, y0, E }, (V3){ E, y0, -E }, (V3){ E, y1, -E }, (V3){ E, y1, E }, apron_tex(22), WR_APRON_W, WR_APRON_H, 0, 0, 2, 1, 32);
      tquad((V3){ -E, y0, -E }, (V3){ -E, y0, E }, (V3){ -E, y1, E }, (V3){ -E, y1, -E }, apron_tex(22), WR_APRON_W, WR_APRON_H, 0, 0, 2, 1, 32);
      tquad((V3){ E, y0, -E }, (V3){ -E, y0, -E }, (V3){ -E, y1, -E }, (V3){ E, y1, -E }, apron_tex(18), WR_APRON_W, WR_APRON_H, 0, 0, 2, 1, 32); }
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
static u16 skin_color(int s) { static const u16 S[8] = { 0xD2FD, 0xCEFC, 0xC29A, 0xB637, 0xA5D3, 0x9D50, 0x950C, 0x90C9 }; return S[s & 7]; }
static u16 hair_color(int s) { static const u16 S[8] = { 0x8843, 0x8CA7, 0x950C, 0x9D91, 0xB6DA, 0x94D2, 0xCA31, 0xF7BD }; return S[s & 7]; }

static void fig_emit(const FV *p, int n, unsigned short col, void *ud) {
    (void)ud; V3 q[26]; for (int i = 0; i < n && i < 26; i++) q[i] = (V3){ p[i].x, p[i].y, p[i].z };
    if (zmode) { int l32[26]; for (int i = 0; i < n && i < 26; i++) l32[i] = 32; fill_poly_gouraud(q, l32, n, col); } else fill_poly(q, n, col);
}
static void fig_emit_gou(const FV *p, const int *lit, int n, unsigned short col, void *ud) {
    (void)ud; V3 q[26]; for (int i = 0; i < n && i < 26; i++) q[i] = (V3){ p[i].x, p[i].y, p[i].z }; fill_poly_gouraud(q, lit, n, col);
}
static void fig_emit_tex(const FV *p, const float (*uv)[2], const int *lit, int n, const unsigned short *tex, int tw, int th, void *ud) {
    (void)ud; V3 q[26]; for (int i = 0; i < n && i < 26; i++) q[i] = (V3){ p[i].x, p[i].y, p[i].z }; fill_poly_tex(q, uv, lit, n, tex, tw, th);
}
/* Clothing images are prerendered "index + shade" art (assets.c): index 1 = the wrestler's main colour, 2 = accent, 3 = dark, 4 white,
 * 5 black, 6 gold; the low 5 bits are the baked-in shading.  compose() recolours one into plain RGB555 for fig.c. */
static void compose(const unsigned char *src, u16 *dst, const u16 *pal) {
    for (int i = 0; i < SHIRT_W * SHIRT_H; i++) { unsigned v = src[i]; dst[i] = v ? shade(pal[v >> 5], v & 31) : 0; }
}
static u16 SHIRT_TMP[4][SHIRT_W * SHIRT_H], TRUNK_TMP[4][SHIRT_W * SHIRT_H]; static int cloth_ring;
static const unsigned short *face_of(const WrWrestler *w, int *tw) {
    int st = w->beard ? (w->beard - 1) % WR_NFACE_STYLE : (w->sex ? 8 : 0); const unsigned short *f = WR_FACES + ((w->skin & 7) * WR_NFACE_STYLE + st) * (WR_FACE_N * WR_FACE_N); *tw = WR_FACE_N;
    long ix = (long)(w - ROSTER); if (ix >= 0 && ix < NROSTER && ix < 16 && FACE_HAS[ix]) { f = FACE_WRAP[ix]; *tw = FACE_W; }
    return f;
}
/* a face portrait for the select screen: nearest-sampled, 0 = clear */
static void portrait(const WrWrestler *w, int x, int y, int sz, int dim) {
    int tw; const unsigned short *f = face_of(w, &tw); rect(x - 1, y - 1, sz + 2, sz + 2, rgb(3, 3, 6)); rect(x, y, sz, sz, rgb(8, 9, 14));
    for (int yy = 0; yy < sz; yy++) for (int xx = 0; xx < sz; xx++) { u16 c = f[(yy * tw / sz) * tw + xx * tw / sz]; if (c) fb[(y + yy) * SW + x + xx] = dim ? shade(c, 14) : c; }
    if (w->hair != 5) {                                   /* hair: a rounded cap over the top of the portrait, with a hairline that follows the forehead */
        u16 hc = hair_color(w->hairc); if (dim) hc = shade(hc, 14); float c = sz * 0.5f;
        for (int yy = 0; yy < sz * 0.34f; yy++) for (int xx = 0; xx < sz; xx++) {
            float dx = (xx - c) / (c * 1.02f), dy = (yy - sz * 0.31f) / (sz * 0.36f); if (dx * dx + dy * dy > 1) continue;
            float ln = sz * 0.16f + sz * 0.05f * dx * dx; if (yy > ln && (w->hair & 7) != 1) continue;
            fb[(y + yy) * SW + x + xx] = ((xx + yy) & 3) == 0 ? shade(hc, 22) : hc;
        }
    }
}
static FigLook look_of(const WrWrestler *w) {
    FigLook l; memset(&l, 0, sizeof l);
    l.skin = skin_color(w->skin); l.hair = hair_color(w->hairc);
    l.top = TRUNKS[w->accent_color & 31]; l.pants = TRUNKS[w->trunks_color & 31]; l.boots = BOOTS[w->boot_color & 31];
    l.accent = TRUNKS[w->accent_color & 31];
    l.hairstyle = w->hair & 7; l.female = w->sex ? 1 : 0; l.topkind = (w->sex || w->top) ? 1 : 0;
    l.bulk = (w->sex ? 0.92f : 1.08f) + w->weight_class * 0.07f; l.height = (w->sex ? 0.95f : 1.0f) + w->weight_class * 0.02f;
    { static const float MUF[4] = { 1.2f, 1.0f, 1.4f, 1.6f }; l.muscle = MUF[w->pad[1] & 3]; }
    int slot = cloth_ring++ & 3;
    u16 pal[8] = { 0, TRUNKS[w->accent_color & 31], TRUNKS[w->trunks_color & 31], 0, 0x7fff, 0x8421, 0x8000 | 28 | (22 << 5) | (6 << 10), 0 };
    pal[3] = shade(pal[1], 14);
    if (w->top || w->sex) { int d = w->top ? (w->top - 1) % WR_NSHIRT : 9; compose(WR_SHIRTS + d * (SHIRT_W * SHIRT_H), SHIRT_TMP[slot], pal); l.shirtimg = SHIRT_TMP[slot]; }
    { u16 p2[8] = { 0, TRUNKS[w->trunks_color & 31], TRUNKS[w->accent_color & 31], 0, 0x7fff, 0x8421, pal[6], 0 }; p2[3] = shade(p2[1], 14);
      compose(WR_TRUNKS + (w->pants % WR_NTRUNK) * (SHIRT_W * SHIRT_H), TRUNK_TMP[slot], p2); l.trunkimg = TRUNK_TMP[slot]; }
    { int tw; l.faceimg = face_of(w, &tw); l.facetw = tw; }
    return l;
}
static void draw_man(int i) {
    WrFighter *f = &G.m.f[i]; WrWrestler *w = &G.m.roster[f->id];
    wr64_stat_figs++;
    /* detail follows the size on screen: a figure 50 px tall is a handful of pixels per limb, so it gets fewer
     * prism sides and the painted face instead of the texture; close-ups (select, create) stay at full detail */
    { float dx = f->x - camx, dy = 1.1f - camy, dz = f->z - camz; float zz = dx * Fx + dy * Fy + dz * Fz;
      int hpx = zz > NEARZ ? (int)(1.9f * FOC / zz) : 0;
      fig_detail = hpx < 34 ? 0 : hpx < 62 ? 1 : 2; }
    FigLook l = look_of(w); FigState st; fig_state(&G.m, i, &st);
    FigWear wr; wr.sweat = f->sweat; for (int k = 0; k < 4; k++) wr.bruise[k] = f->limb[k]; wr.tear = f->sweat > 60 ? (f->sweat - 60) : 0;
    float cam[3] = { camx, camy, camz };
    { /* a soft blob shadow on the mat under the wrestler (every one of the real games has one); it shrinks and fades with height */
        float ht = st.oy > 0 ? st.oy : 0; float dx = f->x - camx, dy = 0.2f - camy, dz = f->z - camz; float zz = dx * Fx + dy * Fy + dz * Fz;
        if (zz > NEARZ) {
            float rx = dx * Rx + dy * Ry + dz * Rz, ry = dx * Ux + dy * Uy + dz * Uz; int cx = SW / 2 + (int)(rx * FOC / zz), cy = SH / 2 - (int)(ry * FOC / zz);
            int rw = (int)(0.62f * FOC / zz / (1 + ht)), rh = rw / 3 + 1; int dark = ht > 1.5f ? 5 : 10;
            for (int y = cy - rh; y <= cy + rh; y++) { if (y < 0 || y >= SH) continue; for (int x = cx - rw; x <= cx + rw; x++) { if (x < 0 || x >= SW) continue; float ex = (float)(x - cx) / rw, ey = (float)(y - cy) / rh; float d = ex * ex + ey * ey; if (d < 1) fb[y * SW + x] = shade(fb[y * SW + x], 31 - (int)(dark * (1 - d))); } }
        }
    }
    fig_draw(&l, &wr, &st, f->x, f->z, f->yaw, cam, fig_emit, 0);
}

static void draw_wrestlers(void) {
    int order[WR_MAX_FIGHTERS], n = 0;
    for (int i = 0; i < G.m.n; i++) order[n++] = i;
    for (int i = 1; i < n; i++) { int k = order[i], j = i; while (j > 0 && G.m.f[order[j - 1]].z < G.m.f[k].z) { order[j] = order[j - 1]; j--; } order[j] = k; }
    zclear(); zmode = 1;
    for (int i = 0; i < n; i++) draw_man(order[i]);
    zmode = 0;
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

/* The arena stands, stage and ring never change while the camera holds still, so they are drawn once into two layers
 * (A: everything behind the fans, R: barricade + ring, 0 = transparent) and replayed with a copy each frame; only the
 * bobbing fans, props and wrestlers are drawn live. The camera snaps to a 1/8 m grid so it holds still between steps. */
static u16 cacheA[SW * SH], cacheR[SW * SH], cacheF[SW * SH]; static float ck[3]; static int ck_lamp = -1, cf_phase = -1;
static void scene_cache_rebuild(void) {
    memset(fb, 0, sizeof fb); draw_barricade(); draw_ring(); memcpy(cacheR, fb, sizeof fb);
    draw_arena_static(); memcpy(cacheA, fb, sizeof fb);
    ck[0] = camx; ck[1] = camy; ck[2] = camz; ck_lamp = (G.frame >> 5) & 3; ck_valid = 1; cf_phase = -1;
    wr64_stat_rebuild++;
}
static void draw_match_scene(void) {
    WrMatch *m = &G.m;
    float tx = 0; int alive = 0;
    for (int i = 0; i < m->n; i++) { tx += m->f[i].x; alive++; }
    if (alive) tx /= alive;
    float lo = 1e9f, hi = -1e9f, zc = 0;
    for (int i = 0; i < m->n; i++) { if (m->f[i].x < lo) lo = m->f[i].x; if (m->f[i].x > hi) hi = m->f[i].x; zc += m->f[i].z; }
    zc /= (m->n ? m->n : 1);
    float spread = hi - lo, dist = 6.2f + spread * 0.5f; if (dist > 10.5f) dist = 10.5f;
    camx = tx * 0.8f; camy = 3.0f + dist * 0.2f; camz = zc + dist;
    if (m->camera_mode == 2) { camz = 8.2f; camy = 3.2f; }
    if (m->camera_mode == 1) { camx = 5.0f; camz = 8.0f; camy = 2.0f; }
    if (m->boom_fire == 40 || m->hit_stop == 9) G.shake = m->boom_fire ? 26 : 12;
    if (G.shake > 0) { camx += (wr_rand() % 100 - 50) * 0.0015f; camy += (wr_rand() % 100 - 50) * 0.001f; G.shake--; }
    cyaw = 0; cpit = -0.27f;
    if (G.shake <= 0 && m->type != WR_BARB) {          /* steady camera: replay the cached world */
        camx = floorf(camx * 8.0f + 0.5f) * 0.125f; camy = floorf(camy * 8.0f + 0.5f) * 0.125f; camz = floorf(camz * 8.0f + 0.5f) * 0.125f;
        camera_basis();
        if (!ck_valid || ck[0] != camx || ck[1] != camy || ck[2] != camz || ck_lamp != ((G.frame >> 5) & 3)) scene_cache_rebuild();
        if (cf_phase != (G.frame >> 2)) {     /* the crowd bobs gently, so the finished backdrop (stands + fans + ring) is rebuilt every 4th frame and copied in between */
            fb_copy(fb, cacheA); draw_fans();
            for (int i = 0; i < SW * SH; i++) if (cacheR[i]) fb[i] = cacheR[i];
            fb_copy(cacheF, fb); cf_phase = G.frame >> 2; wr64_stat_crowd++;
        } else fb_copy(fb, cacheF);
    } else {
        camera_basis();
        draw_arena();
        draw_ring();
    }
    if (m->type == WR_TLC) draw_props();
    draw_wrestlers();
    /* near ropes over the wrestlers so the ring reads as 3D */
    u16 ropec = rgb(H.rope_r ? H.rope_r : 30, H.rope_g ? H.rope_g : 24, H.rope_b ? H.rope_b : 8);
    for (int k = 0; k < 3; k++) obox(0, 0.55f + k * 0.43f, 5, 5, 0.035f, 0.035f, 0, 0, ropec);
}

/* ---------------------------------------------------------------- HUD */
static void hud(void) {
    WrMatch *m = &G.m;
    /* bottom broadcast bar: brushed-metal name plates with health and spirit, a timer plate in the middle */
    for (int i = 0; i < m->n && i < 2; i++) {
        int left = i == 0, x = left ? 6 : 176, w = 138, y = 206;
        for (int r = 0; r < 30; r++) { int l = 22 - (r < 15 ? 15 - r : r - 15) * 1; rect(x, y + r, w, 1, rgb(l / 2 + 4, l / 2 + 4, l / 2 + 6)); }
        rect(x, y, w, 1, rgb(26, 26, 28)); rect(x, y + 29, w, 1, rgb(3, 3, 5)); rect(x, y, 1, 30, rgb(22, 22, 24)); rect(x + w - 1, y, 1, 30, rgb(3, 3, 5));
        rect(left ? x : x + w - 5, y, 5, 30, left ? rgb(26, 6, 6) : rgb(6, 8, 26));
        text_fit(x + 9, y + 3, w - 18, m->roster[i].name, rgb(31, 31, 28));
        /* AKI: no health bar. The spirit meter (flashing SPECIAL when it peaks) and a damage readout per body part. */
        { const WrFighter *f = &m->f[i]; int sp = f->special_t > 0;
          bar(x + 8, y + 14, w - 16, sp ? 100 : f->spirit, 100, sp ? ((G.frame >> 3) & 1 ? rgb(31, 31, 10) : rgb(31, 12, 4)) : rgb(31, 22, 3));
          if (sp) text(x + w / 2 - 21, y + 13, "SPECIAL", (G.frame >> 3) & 1 ? rgb(6, 4, 2) : rgb(31, 31, 28));
          static const char *const LB[4] = { "H", "B", "A", "L" };
          for (int k = 0; k < 4; k++) { int dmg = f->limb[k], bx = x + 9 + k * 30;
              u16 c = dmg < 35 ? rgb(8, 24, 8) : dmg < 70 ? rgb(30, 24, 4) : rgb(30, 6, 4);
              text(bx, y + 21, LB[k], rgb(20, 22, 26)); rect(bx + 8, y + 22, 18, 5, rgb(3, 3, 5)); rect(bx + 9, y + 23, 16, 3, c); } }
    }
    if (m->n > 2) for (int i = 2; i < m->n; i++) {
        text(8 + (i - 2) * 100, 6, m->roster[i].name, rgb(22, 24, 30));
        bar(8 + (i - 2) * 100, 16, 82, m->f[i].special_t > 0 ? 100 : m->f[i].spirit, 100, m->f[i].special_t > 0 ? rgb(31, 31, 10) : rgb(31, 22, 3));
    }
    int sec = m->timer / 60, mm = sec / 60, ss = sec % 60;
    char tb[16]; snprintf(tb, sizeof tb, "%d:%02d", mm, ss);
    rect(SW / 2 - 17, 210, 34, 16, rgb(3, 3, 5)); rect(SW / 2 - 16, 211, 32, 14, rgb(6, 7, 10)); text_c(SW / 2, 214, tb, rgb(31, 28, 18));
    { const char *mn = wr_match_name(m->type); text_c(SW / 2, 196, mn, rgb(20, 22, 28)); }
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
/* Superstar-select in the style of No Mercy: a grid of face portraits, the chosen wrestler turning in the middle, big portraits and stats */
static void draw_pick(int p2) {
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) { int g = 5 + y / 18 + (((x + y) >> 3) & 1); fb[y * SW + x] = rgb(g, g, g + 4); }
    rect(0, 0, SW, 22, rgb(3, 3, 6)); rect(0, 22, SW, 1, rgb(26, 22, 8));
    const char *hd = p2 ? "CHOOSE YOUR OPPONENT" : G.story == 1 ? "MEN'S STORY - SUPERSTAR SELECT" : G.story == 2 ? "WOMEN'S STORY - SUPERSTAR SELECT" : "SUPERSTAR SELECT";
    text_c(SW / 2, 7, hd, rgb(31, 26, 8));
    for (int i = 0; i < NROSTER && i < 18; i++) {
        int x = 8 + (i % 4) * 40, y = 30 + (i / 4) * 38, on = G.sel == i, ok = pick_ok(i, p2);
        rect(x - 2, y - 2, 38, 36, on ? rgb(31, 28, 10) : rgb(3, 3, 6)); WrWrestler *w = &ROSTER[i];
        if (locked(i)) { rect(x, y, 32, 32, rgb(7, 7, 10)); text_c(x + 16, y + 12, "?", rgb(14, 14, 18)); continue; }
        portrait(w, x, y, 32, !ok);
        if (p2 && i == G.p1) text_c(x + 16, y + 12, "1P", rgb(31, 12, 6));
    }
    if (G.sel >= 0 && G.sel < NROSTER && !locked(G.sel)) {
        WrWrestler *w = &ROSTER[G.sel];
        /* the wrestler in the middle, turning slowly, lit against the dark floor */
        static WrMatch keep; keep = G.m; memset(&G.m, 0, sizeof G.m); G.m.n = 1; G.m.roster[0] = ROSTER[G.sel]; G.m.f[0].id = 0; G.m.f[0].state = FS_IDLE; G.m.f[0].hp = G.m.f[0].max_hp = 100; G.m.f[0].yaw = 0.35f + G.frame * 0.018f; G.m.frames = G.frame;
        camx = -0.5f; camy = 1.55f; camz = 4.3f; cyaw = 0; cpit = -0.06f; camera_basis();
        for (int y = 150; y < 192; y++) for (int x = 150; x < 240; x++) { int dx = x - 196, dy = (y - 172) * 3; if (dx * dx + dy * dy < 1500) fb[y * SW + x] = shade(fb[y * SW + x], 8); }
        zclear(); zmode = 1; draw_man(0); zmode = 0;
        G.m = keep;
        int px = 236;
        rect(px - 2, 30, 70, 70, rgb(31, 26, 8)); portrait(w, px, 32, 66, 0); text_c(px + 33, 24, "1P", rgb(31, 28, 14)); (void)p2;
        text_fit(px - 4, 103, 76, w->name, rgb(31, 30, 24));
        rect(6, 186, 150, 50, rgb(3, 5, 4)); rect(7, 187, 148, 48, rgb(5, 12, 6));
        text(12, 190, w->name, rgb(31, 28, 14)); text(100, 190, w->heel ? "HEEL" : "FACE", w->heel ? rgb(31, 12, 8) : rgb(12, 24, 31));
        text(12, 201, "POWER", rgb(24, 25, 31)); bar(58, 201, 90, w->strength, 100, rgb(30, 8, 6));
        text(12, 210, "SPEED", rgb(24, 25, 31)); bar(58, 210, 90, w->speed, 100, rgb(8, 24, 8));
        text(12, 219, "SKILL", rgb(24, 25, 31)); bar(58, 219, 90, w->technique, 100, rgb(8, 16, 30));
        text_fit(12, 227, 140, wr_move(w->finisher) ? wr_move(w->finisher)->name : "", rgb(31, 22, 6));
        if (p2) { rect(px - 2, 126, 70, 70, rgb(12, 10, 24)); WrWrestler *o = &ROSTER[G.p1]; portrait(o, px, 128, 66, 1); text_c(px + 33, 120, "VS", rgb(31, 22, 6)); }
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
/* No Mercy style match setup: both fighters across the top, tabs for MATCH / RULES / ARENA below */
static void draw_setup(void) {
    rect(0, 0, SW, SH, rgb(5, 5, 9)); rect(0, 0, SW, 70, rgb(9, 10, 18));
    const WrWrestler *a = &ROSTER[G.p1], *b = &ROSTER[G.p2];
    portrait(a, 14, 8, 52, 0); portrait(b, SW - 14 - 52, 8, 52, 0);
    text_c(SW / 2, 22, "VS", rgb(31, 28, 14)); text_c(SW / 2, 36, wr_match_name(G.type), rgb(24, 24, 30));
    text_fit(14, 62, 100, a->name, rgb(26, 26, 31)); text_fit(SW - 14 - 100, 62, 100, b->name, rgb(26, 26, 31));
    static const char *const TABS[3] = { "MATCH", "RULES", "ARENA" };
    for (int i = 0; i < 3; i++) { int x = 40 + i * 80, on = i == G.tab; card(x, 76, 76, 16, on); text_c(x + 38, 80, TABS[i], on ? rgb(31, 28, 14) : rgb(18, 20, 26)); }
    const char *lab[4] = { 0 }; char val[4][24]; int n = 0;
    if (G.tab == 0) { lab[0] = "MATCH TYPE"; snprintf(val[0], 24, "%s", wr_match_name(G.type)); lab[1] = "DIFFICULTY"; snprintf(val[1], 24, "%s", G.difficulty == 0 ? "EASY" : G.difficulty == 1 ? "NORMAL" : "HARD");
        lab[2] = "TIME LIMIT"; snprintf(val[2], 24, "%d MIN", G.minutes); n = 3; }
    else if (G.tab == 1) { lab[0] = "ROPE BREAKS"; snprintf(val[0], 24, "%s", (H.rules & 1) ? "ON" : "OFF"); lab[1] = "LIMB DAMAGE"; snprintf(val[1], 24, "%s", (H.rules & 8) ? "ON" : "OFF"); lab[2] = "COUNT OUT"; snprintf(val[2], 24, "%s", (H.rules & 2) ? "ON" : "OFF"); n = 3; }
    else { lab[0] = "ARENA"; snprintf(val[0], 24, "%s", G.arena == 0 ? "ARENA" : G.arena == 1 ? "BACKYARD" : "CAGE"); n = 1; }
    for (int i = 0; i < n; i++) { int y = 100 + i * 24, on = i == G.row; card(40, y, 240, 20, on); text(52, y + 6, lab[i], on ? rgb(31, 28, 14) : rgb(20, 22, 28)); text(272 - (int)strlen(val[i]) * 6 - 12, y + 6, val[i], on ? rgb(31, 24, 6) : rgb(18, 20, 26)); }
    text_c(SW / 2, 196, "UP DOWN ROW  LEFT RIGHT CHANGE", rgb(17, 19, 25));
    text_c(SW / 2, 208, "Z OR R TAB  A START  B BACK", rgb(17, 19, 25));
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
    rect(40, 30, 240, 160, rgb(5, 5, 8)); rect(42, 32, 236, 156, rgb(11, 12, 18));
    text_c(SW / 2, 40, "PAUSED", rgb(31, 28, 18));
    static const char *const PAD[] = { "A GRAPPLE  TAP WEAK, HOLD STRONG", "B STRIKE   TAP WEAK, HOLD STRONG", "IN A TIE-UP: A OR B + STICK",
        "R BLOCK, TAP IN TIME TO REVERSE", "Z RUN    Z IN A TIE-UP: WHIP", "C-DOWN PIN   C-UP TAUNT", "C-LEFT CLIMB / USE", "SPECIAL: STRONG GRAPPLE + B" };
    for (int i = 0; i < 8; i++) text(52, 58 + i * 12, PAD[i], rgb(22, 24, 30));
    text_c(SW / 2, 160, "A RESUME", rgb(31, 26, 10));
    text_c(SW / 2, 172, "B QUIT TO TITLE", rgb(22, 24, 30));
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
#define NCR 19
static const char *const CR_NAME[NCR] = { "NAME", "SEX", "SKIN", "HAIR", "HAIR COLOUR", "SIZE", "SHIRT", "TRUNKS", "BOOTS", "ACCENT", "POWER", "SPEED", "SKILL", "ENDURANCE", "FINISHER", "BUILD", "TRUNK STYLE", "FACE", "SAVE AND EXIT" };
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
    else if (f == 6) w->top = (u8)((w->top + 16 + dir) & 15);
    else if (f == 7) w->trunks_color = (w->trunks_color + 32 + dir) & 31;
    else if (f == 8) w->boot_color = (w->boot_color + 32 + dir) & 31;
    else if (f == 9) w->accent_color = (w->accent_color + 32 + dir) & 31;
    else if (f >= 10 && f <= 13) {
        u8 *v = f == 10 ? &w->strength : f == 11 ? &w->speed : f == 12 ? &w->technique : &w->endurance;
        int nv = *v + dir * 5; if (nv < 30 || nv > 95) return; if (dir > 0 && cr_points() < 5) return; *v = (u8)nv;
    }
    else if (f == 14) { w->finisher = (u8)finisher_at(w->finisher, dir); w->moves[9] = w->finisher; }
    else if (f == 15) w->pad[1] = (u8)((w->pad[1] & ~3) | (((w->pad[1] & 3) + 4 + dir) & 3));
    else if (f == 16) w->pants = (u8)((w->pants + WR_NTRUNK + dir) % WR_NTRUNK);
    else if (f == 17) w->beard = (u8)((w->beard + WR_NFACE_STYLE + 1 + dir) % (WR_NFACE_STYLE + 1));
}
static void draw_create(void) {
    camx = 0; camy = 1.2f; camz = 4.4f; cyaw = 0; cpit = -0.05f; camera_basis();
    for (int y = 0; y < SH; y++) for (int x = 0; x < SW; x++) fb[y * SW + x] = rgb(3 + y / 30, 3 + y / 40, 8 + y / 20);
    obox(-1.0f, 0.1f, 0, 1.3f, 0.1f, 1.3f, 0, 0, rgb(8, 18, 28));
    static WrMatch pm; memset(&pm, 0, sizeof pm); pm.n = 1; pm.frames = G.frame; pm.roster[0] = G.cw; pm.f[0].hp = pm.f[0].max_hp = 100; pm.f[0].state = FS_TAUNT; pm.f[0].t = (G.frame / 2) % 40; pm.f[0].dur = 40; pm.roster[0].taunt = 1;
    fig_detail = 2;   /* the create screen is a close-up */
    FigLook l = look_of(&G.cw); FigState st; fig_state(&pm, 0, &st);
    FigWear wr = { 0, { 0, 0, 0, 0 }, 0 }; float cam[3] = { camx, camy, camz };
    zclear(); zmode = 1; fig_draw(&l, &wr, &st, -1.0f, 0, 3.1416f + sinf((float)G.frame * 0.02f) * 0.6f, cam, fig_emit, 0); zmode = 0;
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
        else if (i == 6) { if (w->top) snprintf(v, sizeof v, "SHIRT %d", w->top); else snprintf(v, sizeof v, "BARE"); }
        else if (i == 14) snprintf(v, sizeof v, "%.10s", wr_move(w->finisher) ? wr_move(w->finisher)->name : "");
        else if (i == 15) snprintf(v, sizeof v, "%s", (const char *[]){ "NORMAL", "LEAN", "MUSCLE", "MASSIVE" }[w->pad[1] & 3]);
        else if (i == 16) snprintf(v, sizeof v, "STYLE %d", w->pants % WR_NTRUNK + 1);
        else if (i == 17) { if (w->beard) snprintf(v, sizeof v, "%s", (const char *[]){ "CLEAN", "STUBBLE", "BEARD", "GOATEE", "SCAR", "MASK", "WAR PAINT", "SKULL", "WOMAN", "GLAM", "EYE PATCH", "SHADES" }[(w->beard - 1) % WR_NFACE_STYLE]); else snprintf(v, sizeof v, "AUTO"); }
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

/* The match core is written for sixty ticks a second: a five minute match is 300*60 ticks and every move, reversal
 * window and pin count is counted in ticks. The main loop used to call wr_step once per drawn frame, so a frame that
 * took 40 ms slowed the whole match down (and made reversals impossible to time). This hands the core the ticks the
 * frame owes, so the game keeps its intended speed at any frame rate; edge presses only fire on the first tick so a
 * button is never registered twice. */
static int sim_ticks(void) {
    unsigned now = get_ticks_ms();
    if (!sim_ms) sim_ms = now;
    unsigned dt = now - sim_ms; sim_ms = now;
    if (dt > 250) dt = 250;                 /* a stall (menu, load) must not fast-forward the match */
    sim_t10 += dt * 10;
    int n = 0;
    while (sim_t10 >= 167 && n < 4) { sim_t10 -= 167; n++; }   /* 16.7 ms = one 60 Hz tick; 4 max stops a spiral */
    if (n >= 4) sim_t10 = 0;
    return n;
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
    nr_present32_bgr555_fast(fb); snd_fill();   /* 32-bit display, see nr_present32.h */
}

/* ---------------------------------------------------------------- main loop */
int main(void) {
    debug_init_isviewer(); debug_init_usblog();
    dfs_init(DFS_DEFAULT_LOCATION);
    display_init(RESOLUTION_320x240, DEPTH_32_BPP, 2, GAMMA_NONE, FILTERS_DISABLED);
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
            /* the AKI pad: A grapple, B strike (tap weak, hold strong), R block / reverse, Z run, C-down pin, C-up taunt, C-left climb */
            in.a = PR(16) != 0; in.b = PR(32) != 0; in.a_held = BTN(16) != 0; in.b_held = BTN(32) != 0;
            in.z = BTN(128) != 0; in.z_edge = PR(128) != 0;
            in.run = BTN(64) != 0; in.pin = PR(256) != 0; in.taunt = PR(512) != 0; in.climb = PR(1024) != 0;
            in.start = PR(2048) != 0;
            int before = G.m.over;
            {   int ticks = sim_ticks();
                for (int k = 0; k < ticks && !G.m.over; k++) {
                    WrInput t = in;
                    if (k) { t.a = t.b = t.pin = t.taunt = t.climb = t.start = t.z_edge = 0; }   /* edges once per press */
                    wr_step(&G.m, &t, 1);
                } }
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
            if (PR(16)) { G.mode = M_SETUP; G.tab = 0; G.row = 0; beep(760, 0); }
            if (PR(32)) G.mode = M_P2;
            draw_type();
        } else if (G.mode == M_SETUP) {
            int nr = G.tab == 0 ? 3 : G.tab == 1 ? 3 : 1;
            if (PR(1)) G.row = (G.row + nr - 1) % nr;
            if (PR(2)) G.row = (G.row + 1) % nr;
            if (PR(64 | 1024)) { G.tab = (G.tab + 2) % 3; G.row = 0; }
            if (PR(128)) { G.tab = (G.tab + 1) % 3; G.row = 0; }
            int dir = PR(8) ? 1 : PR(4) ? -1 : 0;
            if (dir) {
                if (G.tab == 0) { if (G.row == 0) G.type = (G.type + WR_MATCH_TYPES + dir) % WR_MATCH_TYPES; else if (G.row == 1) G.difficulty = (G.difficulty + 3 + dir) % 3; else G.minutes = G.minutes == 5 ? 10 : G.minutes == 10 ? 15 : 5; }
                else if (G.tab == 1) H.rules ^= (G.row == 0 ? 1 : G.row == 1 ? 8 : 2);
                else G.arena = (G.arena + 3 + dir) % 3;
            }
            if (PR(16)) { start_match(); beep(990, 0); { char s[6]; snprintf(s, sizeof s, "THM%d", G.p1 & 3); music(s); } }
            if (PR(32)) G.mode = M_TYPE;
            draw_setup();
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
            if (PR(16)) { G.mode = M_MATCH; sim_ms = 0; sim_t10 = 0; }   /* resume without a burst of catch-up ticks */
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
