/* NOTAREAL Cruise 64: data model shared by the simulation, the renderer and the front end.
 * The game data (cars, stages, track pieces, story) is the binary layout written by kit/nrcruise64.js ('CR64' + 'CRST' sections of the
 * NRGDATA1 block). The engine carries a compiled-in default (crz_default.h) and uses the ROM's sections when a game is patched in. */
#ifndef CRZ_H
#define CRZ_H
#include <stdint.h>
#include <string.h>
#include <math.h>

typedef uint8_t u8; typedef int8_t s8; typedef uint16_t u16; typedef uint32_t u32; typedef int32_t s32;

#define CR_MAX_CARS 12
#define CR_MAX_STAGES 12
#define CR_MAX_PIECES 64
#define CR_RACERS 8
#define CR_TRAFFIC 26
#define CR_DS 5.0f                 /* metres between track samples */
#define CR_MAXS 2600
#define CR_LEADIN 12               /* samples of straight road before piece 0 (the grid) */

enum { F_RAMP = 1, F_GAP = 2, F_TUNNEL = 4, F_BRIDGE = 8, F_WALLS = 16, F_CHECK = 32, F_NARROW = 64 };
enum { TH_COAST, TH_DESERT, TH_MOUNTAIN, TH_PLAINS, TH_CITY, TH_ALPS, TH_NEON, TH_SAHARA };
enum { TOD_DAY, TOD_SUNSET, TOD_NIGHT, TOD_DAWN };
enum { WX_CLEAR, WX_RAIN, WX_SNOW, WX_FOG, WX_STORM };
enum { ST_MUSCLE, ST_COUPE, ST_SUPER, ST_OFFROAD, ST_HYPER, ST_WAGON };

typedef struct { char name[17]; u8 style, top, accel, grip, weight, nitro, unlock; u16 colors[4]; } CrCar;
typedef struct { u8 len; s8 curve, hill; u8 flags, scen; } CrPiece;
typedef struct {
    char name[25], tag[33];
    u8 theme, tod, weather, traffic, rival, rivalSpeed, time0, timeCheck, width, npieces; u16 seed;
    u8 song, solid; u8 wreckPct, stallPct, musVol, sfxVol;   /* editor rules: song 0 = auto by theme; solid 0/1; percentages (100 = standard) */
    CrPiece pieces[CR_MAX_PIECES];
} CrStage;
typedef struct {
    char title[24]; u8 difficulty, units, ncars, nstages;
    CrCar cars[CR_MAX_CARS]; CrStage stages[CR_MAX_STAGES];
    char intro[CR_MAX_STAGES][201], outro[CR_MAX_STAGES][121];
} CrGame;

/* ---- loading ---- */
static unsigned crz_rd32(const u8 *p) { return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24); }
__attribute__((unused)) static const u8 *crz_section(const u8 *g, unsigned cap, const char *id, unsigned *size) {
    if (!g || memcmp(g, "NRGDATA1", 8) != 0) return 0;
    unsigned used = crz_rd32(g + 12), count = crz_rd32(g + 16);
    if (!used) return 0;
    for (unsigned i = 0; i < count && i < 64; i++) {
        const u8 *s = g + 20 + i * 12;
        if (memcmp(s, id, 4) != 0) continue;
        unsigned off = crz_rd32(s + 4), n = crz_rd32(s + 8);
        if (off < 20 || n == 0 || off + n > cap) return 0;
        if (size) *size = n;
        return g + off;
    }
    return 0;
}
static void crz_str(char *dst, const u8 *src, int n) { int i; for (i = 0; i < n - 1 && src[i]; i++) dst[i] = (char)src[i]; dst[i] = 0; }
/* returns 1 when the payload parsed; the game is only touched on success */
static int crz_parse(CrGame *G, const u8 *b, unsigned size, const u8 *story, unsigned story_size) {
    if (size < 32 || memcmp(b, "CR64", 4) != 0) return 0;
    int nc = b[5], ns = b[6]; if (nc < 2 || nc > CR_MAX_CARS || ns < 1 || ns > CR_MAX_STAGES) return 0;
    unsigned o = 32; if (o + (unsigned)nc * 32 > size) return 0;
    static CrGame T; memset(&T, 0, sizeof T);
    T.difficulty = b[7] > 2 ? 1 : b[7]; T.units = b[8] ? 1 : 0; T.ncars = (u8)nc; T.nstages = (u8)ns; crz_str(T.title, b + 9, 23);
    for (int i = 0; i < nc; i++, o += 32) {
        CrCar *c = &T.cars[i]; crz_str(c->name, b + o, 16); c->style = b[o + 16] > 5 ? 0 : b[o + 16]; c->top = b[o + 17]; c->accel = b[o + 18]; c->grip = b[o + 19];
        c->weight = b[o + 20]; c->nitro = b[o + 21]; c->unlock = b[o + 22];
        for (int k = 0; k < 4; k++) c->colors[k] = (u16)((b[o + 24 + k * 2] | (b[o + 25 + k * 2] << 8)) & 0x7fff) | 0x8000;
    }
    for (int i = 0; i < ns; i++) {
        if (o + 96 > size) return 0;
        CrStage *s = &T.stages[i]; crz_str(s->name, b + o, 24); crz_str(s->tag, b + o + 24, 32);
        s->theme = b[o + 56] & 7; s->tod = b[o + 57] & 3; s->weather = b[o + 58] > 4 ? 0 : b[o + 58]; s->traffic = b[o + 59] > 9 ? 9 : b[o + 59];
        s->rival = b[o + 60] >= nc ? 0 : b[o + 60]; s->rivalSpeed = b[o + 61]; s->time0 = b[o + 62]; s->timeCheck = b[o + 63]; s->width = b[o + 64];
        s->npieces = b[o + 65] > CR_MAX_PIECES ? CR_MAX_PIECES : b[o + 65]; s->seed = (u16)(b[o + 66] | (b[o + 67] << 8));
        s->song = b[o + 68] > 6 ? 0 : b[o + 68]; s->solid = b[o + 69] ? 0 : 1;
        { u8 *pc[4] = { &s->wreckPct, &s->stallPct, &s->musVol, &s->sfxVol }; for (int k = 0; k < 4; k++) { unsigned v = b[o + 70 + k]; *pc[k] = (u8)(v == 0 ? 100 : v - 1 > 200 ? 200 : v - 1); } }
        if (s->width < 6) s->width = 6; if (s->width > 20) s->width = 20; if (s->npieces < 1) return 0;
        unsigned p = o + 96; if (p + (unsigned)s->npieces * 5 > size) return 0;
        for (int k = 0; k < s->npieces; k++, p += 5) { CrPiece *q = &s->pieces[k]; q->len = b[p] < 2 ? 2 : b[p]; q->curve = (s8)b[p + 1]; q->hill = (s8)b[p + 2]; q->flags = b[p + 3]; q->scen = b[p + 4]; }
        o = p;
    }
    if (story && story_size >= (unsigned)ns * 320) for (int i = 0; i < ns; i++) { crz_str(T.intro[i], story + i * 320, 200); crz_str(T.outro[i], story + i * 320 + 200, 120); }
    memcpy(G, &T, sizeof T); return 1;
}

/* ---- track ---- */
typedef struct { float x, y, z, h, curve, slope, w, ch, sh; u8 flags, scen; } TrSample;
typedef struct {
    int n; float length;            /* samples, metres of racing distance (from the line) */
    TrSample p[CR_MAXS + 8];
    int check[24], ncheck;          /* sample index of each checkpoint */
    int finish;                     /* sample index of the line */
    int start;                      /* sample index of the start line */
} Track;

static float crz_ease(float cur, float target, float k) { return cur + (target - cur) * k; }
static void track_build(Track *T, const CrStage *st) {
    memset(T, 0, sizeof *T);
    float x = 0, y = 0, z = 0, h = 0, curve = 0, slope = 0; int n = 0, nc = 0;
    float w0 = (float)st->width;
    #define PUSH(fl, sc, cv, sl, ww) do { if (n < CR_MAXS) { TrSample *q = &T->p[n++]; q->x = x; q->y = y; q->z = z; q->h = h; q->ch = cosf(h); q->sh = sinf(h); q->curve = cv; q->slope = sl; q->w = ww; q->flags = (u8)(fl); q->scen = (u8)(sc); } \
        h += (cv) * CR_DS; x += sinf(h) * CR_DS * cosf(sl); z -= cosf(h) * CR_DS * cosf(sl); y += sinf(sl) * CR_DS; } while (0)
    for (int i = 0; i < CR_LEADIN; i++) PUSH(0, 0, 0.0f, 0.0f, w0);
    T->start = n - 1;
    for (int pi = 0; pi < st->npieces; pi++) {
        const CrPiece *pc = &st->pieces[pi]; int ns = (int)(pc->len * 8 / CR_DS + 0.5f); if (ns < 2) ns = 2;
        float tc = pc->curve * 0.00022f, ts = pc->hill / 127.0f * 0.10f;
        for (int k = 0; k < ns; k++) {
            float ease = k < 6 ? 0.28f : 1.0f; curve = crz_ease(curve, tc, ease); slope = crz_ease(slope, ts, ease);
            float sl = slope; int fl = pc->flags & (F_TUNNEL | F_BRIDGE | F_WALLS | F_NARROW);
            if ((pc->flags & F_RAMP) && k >= ns - 3) { sl = 0.20f; curve = 0; fl |= F_RAMP; }
            if (pc->flags & F_GAP) { fl |= F_GAP; sl = 0; curve = 0; }
            float ww = (pc->flags & F_NARROW) ? w0 * 0.75f : w0;
            PUSH(fl, pc->scen, curve, sl, ww);
        }
        if ((pc->flags & F_CHECK) && nc < 24) T->check[nc++] = n - 1;
        if (pc->flags & F_GAP) { slope = 0; }
    }
    for (int i = 0; i < 14; i++) PUSH(0, 0, 0.0f, 0.0f, w0);
    T->ncheck = nc; T->n = n; T->finish = n - 10; T->length = (T->finish - T->start) * CR_DS;
    #undef PUSH
}
/* sample interpolation by distance s (metres from sample 0) */
static void track_at(const Track *T, float s, float *x, float *y, float *z, float *h, float *curve, float *slope, float *w, int *flags, int *scen) {
    float f = s / CR_DS; int i = (int)floorf(f); if (f < 0) { i = 0; f = 0; } if (i > T->n - 2) { i = T->n - 2; f = (float)i + 1; } f -= i;
    const TrSample *a = &T->p[i], *b = &T->p[i + 1];
    if (x) *x = a->x + (b->x - a->x) * f; if (y) *y = a->y + (b->y - a->y) * f; if (z) *z = a->z + (b->z - a->z) * f;
    if (h) *h = a->h + (b->h - a->h) * f; if (curve) *curve = a->curve + (b->curve - a->curve) * f; if (slope) *slope = a->slope + (b->slope - a->slope) * f;
    if (w) *w = a->w + (b->w - a->w) * f; if (flags) *flags = a->flags | b->flags; if (scen) *scen = a->scen;
}
static float track_y(const Track *T, float s) { float y; track_at(T, s, 0, &y, 0, 0, 0, 0, 0, 0, 0); return y; }

#endif
