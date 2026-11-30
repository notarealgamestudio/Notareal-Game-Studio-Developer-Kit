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

#define SW 320
#define SH 240
#define FOC 255.0f
#define NEARZ 0.18f

static u16 fb[SW * SH];
static const u16 C_BLACK = 0x0001, C_WHITE = 0x7fff;

static unsigned rd32(const unsigned char *p) {
    return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24);
}
static u16 rgb(int r, int g, int b) { return (u16)((r & 31) | ((g & 31) << 5) | ((b & 31) << 10) | 0x8000); }
static u16 shade(u16 c, int f) {
    int r = ((c & 31) * f) >> 5, g = (((c >> 5) & 31) * f) >> 5, b = (((c >> 10) & 31) * f) >> 5;
    return rgb(r, g, b);
}
static void px(int x, int y, u16 c) { if ((unsigned)x < SW && (unsigned)y < SH) fb[y * SW + x] = c; }
static void rect(int x, int y, int w, int h, u16 c) {
    for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) px(i, j, c);
}
static void text(int x, int y, const char *s, u16 c) {
    for (; *s; s++, x += 8) {
        int ch = (unsigned char)*s; if (ch >= 'a' && ch <= 'z') ch -= 32;
        if (ch <= 32 || ch > 127) continue;
        const unsigned char *g = font_bin + (ch - 32) * 64;
        for (int j = 0; j < 8; j++) for (int i = 0; i < 8; i++) if (g[j * 8 + i]) px(x + i, y + j, c);
    }
}
static void text_c(int cx, int y, const char *s, u16 c) { text(cx - (int)strlen(s) * 4, y, s, c); }
/* A name that fits its pixel width: the select cards are 70 px wide and a 15-character name is 120, so the long ones
 * are cut at the card edge instead of running into the card beside them. The font is a fixed 8 px. */
static void text_fit(int x, int y, int maxpx, const char *s, u16 c) {
    char b[24]; int n = (int)strlen(s), fit = maxpx / 8;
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
static WrWrestler ROSTER[8];
static int NROSTER;
static void default_data(void) {
    memset(&H, 0, sizeof H); memcpy(H.magic, "WR64", 4); H.version = 1; H.wrestler_count = 4;
    H.match_type = WR_SINGLES; H.arena = 0; H.difficulty = 1; H.time_minutes = 5;
    H.rules = 1 | 2 | 4 | 8; strcpy(H.title, "NOTAREAL WRESTLING 64");
    H.ring_r = 24; H.ring_g = 8; H.ring_b = 10; H.mat_r = 8; H.mat_g = 18; H.mat_b = 30;
    H.rope_r = 30; H.rope_g = 24; H.rope_b = 8; H.apron_r = 12; H.apron_g = 12; H.apron_b = 16;
    H.crowd = 1; H.lights = 1; H.logo = 1;
    NROSTER = 4;
    const char *names[4] = { "HERO", "RIVAL", "THIRD", "FOURTH" };
    for (int i = 0; i < 4; i++) {
        WrWrestler *w = &ROSTER[i]; memset(w, 0, sizeof *w); strncpy(w->name, names[i], 15);
        w->sex = 0; w->skin = 2 + i; w->hair = i; w->hairc = i; w->eyes = 1; w->beard = i == 1;
        w->top = 1; w->pants = 2; w->boots = 4; w->finisher = 18 + (i % 3); w->heel = i & 1;
        w->strength = 62 + i * 4; w->speed = 68 - i * 3; w->endurance = 64 + i * 3;
        w->technique = 68 + i * 2; w->spirit_gain = 72; w->weight_class = i == 3 ? 2 : 1;
        w->ai_style = i % 5; w->taunt = i;
        for (int k = 0; k < 12; k++) w->moves[k] = (u8)k;
        w->moves[0] = 0; w->moves[1] = 2; w->moves[2] = 6; w->moves[3] = 7;
        w->moves[4] = 8; w->moves[5] = 9; w->moves[6] = 11; w->moves[7] = 13;
        w->moves[8] = 16; w->moves[9] = w->finisher; w->moves[10] = 4; w->moves[11] = 22;
        w->trunks_color = 1 + i; w->boot_color = 3; w->accent_color = 5;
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
        int n = H.wrestler_count; if (n < 2) n = 2; if (n > 8) n = 8;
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
typedef struct { float x, y, z; } V3;
static float camx, camy, camz, cyaw, cpit;
static float Rx, Ry, Rz, Ux, Uy, Uz, Fx, Fy, Fz;
static void camera_basis(void) {
    float cy = cosf(cyaw), sy = sinf(cyaw), cp = cosf(cpit), sp = sinf(cpit);
    Fx = sy * cp; Fy = sp; Fz = -cy * cp;
    Rx = cy; Ry = 0; Rz = sy;
    Ux = -sy * sp; Uy = cp; Uz = cy * sp;
}
static int project(V3 p, int *sx, int *sy, float *z) {
    float dx = p.x - camx, dy = p.y - camy, dz = p.z - camz;
    float x = dx * Rx + dy * Ry + dz * Rz;
    float y = dx * Ux + dy * Uy + dz * Uz;
    float zz = dx * Fx + dy * Fy + dz * Fz;
    if (zz < NEARZ) return 0;
    *sx = SW / 2 + (int)(x * FOC / zz);
    *sy = SH / 2 - (int)(y * FOC / zz);
    *z = zz; return 1;
}
static void fill_poly(V3 *p, int n, u16 col) {
    V3 q[10]; int m = 0;
    for (int i = 0; i < n; i++) {
        V3 a = p[i], b = p[(i + 1) % n];
        float az = (a.x - camx) * Fx + (a.y - camy) * Fy + (a.z - camz) * Fz;
        float bz = (b.x - camx) * Fx + (b.y - camy) * Fy + (b.z - camz) * Fz;
        int ina = az >= NEARZ, inb = bz >= NEARZ;
        if (ina) q[m++] = a;
        if (ina != inb) {
            float t = (NEARZ - az) / (bz - az);
            q[m].x = a.x + (b.x - a.x) * t; q[m].y = a.y + (b.y - a.y) * t; q[m].z = a.z + (b.z - a.z) * t; m++;
        }
    }
    if (m < 3) return;
    int xs[10], ys[10]; float zz;
    for (int i = 0; i < m; i++) if (!project(q[i], &xs[i], &ys[i], &zz)) return;
    int miny = 9999, maxy = -9999;
    for (int i = 0; i < m; i++) { if (ys[i] < miny) miny = ys[i]; if (ys[i] > maxy) maxy = ys[i]; }
    if (maxy < 0 || miny >= SH) return;
    if (miny < 0) miny = 0; if (maxy >= SH) maxy = SH - 1;
    static int lo[SH], hi[SH];
    for (int y = miny; y <= maxy; y++) { lo[y] = 9999; hi[y] = -9999; }
    for (int i = 0; i < m; i++) {
        int a = xs[i], b = ys[i], c = xs[(i + 1) % m], d = ys[(i + 1) % m];
        if (b == d) { if (b >= miny && b <= maxy) { if (a < lo[b]) lo[b] = a; if (c > hi[b]) hi[b] = c; } continue; }
        if (b > d) { int t = a; a = c; c = t; t = b; b = d; d = t; }
        int slope = ((c - a) << 8) / (d - b), xx = (a << 8) + 128, ys0 = b < miny ? miny : b, ys1 = d > maxy ? maxy : d;
        xx += slope * (ys0 - b);
        for (int y = ys0; y <= ys1; y++, xx += slope) {
            int x = xx >> 8; if (x < lo[y]) lo[y] = x; if (x > hi[y]) hi[y] = x;
        }
    }
    for (int y = miny; y <= maxy; y++) {
        int a = lo[y], b = hi[y]; if (a > b) continue; if (a < 0) a = 0; if (b >= SW) b = SW - 1;
        u16 *row = fb + y * SW; for (int x = a; x <= b; x++) row[x] = col;
    }
}
static void obox(float cx, float cy, float cz, float hx, float hy, float hz, float yaw, float tilt, u16 col) {
    V3 v[8]; float cyw = cosf(yaw), syw = sinf(yaw), ct = cosf(tilt), st = sinf(tilt);
    for (int i = 0; i < 8; i++) {
        float x = (i & 1) ? hx : -hx, y = (i & 4) ? hy : -hy, z = (i & 2) ? hz : -hz;
        float yy = y * ct - z * st, zz = y * st + z * ct;
        float xx = x * cyw + zz * syw, z2 = -x * syw + zz * cyw;
        v[i].x = cx + xx; v[i].y = cy + yy; v[i].z = cz + z2;
    }
    static const int F[6][4] = { { 4, 5, 7, 6 }, { 0, 2, 3, 1 }, { 1, 3, 7, 5 }, { 0, 4, 6, 2 }, { 2, 6, 7, 3 }, { 0, 1, 5, 4 } };
    static const int L[6] = { 30, 18, 26, 22, 16, 28 };
    for (int f = 0; f < 6; f++) {
        V3 q[4]; for (int k = 0; k < 4; k++) q[k] = v[F[f][k]];
        fill_poly(q, 4, shade(col, L[f]));
    }
}
static void seg(float x0, float y0, float z0, float x1, float y1, float z1, float th, u16 col) {
    float dx = x1 - x0, dy = y1 - y0, dz = z1 - z0;
    float len = sqrtf(dx * dx + dy * dy + dz * dz); if (len < 0.01f) return;
    float yaw = atan2f(dx, -dz), tilt = atan2f(dy, sqrtf(dx * dx + dz * dz));
    obox((x0 + x1) * .5f, (y0 + y1) * .5f, (z0 + z1) * .5f, th, len * .5f, th, yaw, tilt, col);
}

/* ---------------------------------------------------------------- match wrapper */
typedef enum { M_TITLE, M_P1, M_P2, M_TYPE, M_OPTIONS, M_MATCH, M_PAUSE, M_RESULT } Mode;
static struct {
    Mode mode;
    WrMatch m;
    int p1, p2, type, sel, opt, difficulty, minutes, arena;
    int prev_a, prev_b, prev_start, prev_up, prev_down, prev_left, prev_right, prev_cdown, prev_cup, prev_cleft;
    int frame, ready;
    int shake;
} G;

static void start_match(void) {
    WrHeader h = H;
    h.match_type = G.type; h.difficulty = G.difficulty; h.time_minutes = G.minutes; h.arena = G.arena;
    int picks[4] = { G.p1, G.p2, 0, 0 }; int n = 2;
    if (G.type == WR_TRIPLE || G.type == WR_FATAL) {
        n = G.type == WR_TRIPLE ? 3 : 4;
        int at = 2;
        for (int i = 0; i < NROSTER && at < n; i++) if (i != G.p1 && i != G.p2) picks[at++] = i;
        while (at < n) picks[at++] = G.p1;
    }
    wr_begin(&G.m, &h, ROSTER, NROSTER, picks, n);
    G.mode = M_MATCH; G.frame = 0; G.shake = 0;
}
static void to_title(void) { G.mode = M_TITLE; G.sel = 0; G.opt = 0; }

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

static void draw_man(int i) {
    WrFighter *f = &G.m.f[i]; WrWrestler *w = &G.m.roster[f->id];
    float x = f->x, z = f->z, y = 0.22f;
    float sc = 0.9f + (w->weight_class * 0.06f) + (w->sex ? -0.03f : 0);
    u16 skin = skin_color(w->skin), trunks = TRUNKS[w->trunks_color & 31];
    u16 boots = BOOTS[w->boot_color & 31];
    u16 hair = hair_color(w->hairc);
    int down = f->state == FS_DOWN || f->state == FS_PINNED || f->state == FS_GETUP;
    float lean = 0, lift = 0, leg = 0;
    if (f->state == FS_STRIKE) lean = 0.22f;
    else if (f->state == FS_GRAPPLE) lean = 0.18f;
    else if (f->state == FS_HIT) { lean = -0.28f; }
    else if (f->state == FS_RUN) { lean = 0.14f; leg = 0.35f; }
    else if (f->state == FS_TAUNT) lean = -0.08f;
    else if (f->state == FS_HELD) { lift = 0.28f; }
    else if (f->state == FS_WIN) lean = -0.05f;
    else if (f->state == FS_CLIMB) { lift = 0.8f + f->climb_t * 0.006f; }
    if (f->state == FS_PINNED) lift = 0;
    if (down) {
        float tilt = 1.48f;
        obox(x, y + 0.16f, z, 0.34f * sc, 0.16f * sc, 0.22f * sc, f->yaw, tilt, trunks);
        obox(x + sinf(f->yaw) * 0.42f, y + 0.18f, z - cosf(f->yaw) * 0.42f, 0.15f * sc, 0.15f * sc, 0.16f * sc, f->yaw, tilt, skin);
        obox(x - sinf(f->yaw) * 0.35f, y + 0.11f, z + cosf(f->yaw) * 0.35f, 0.11f * sc, 0.1f * sc, 0.35f * sc, f->yaw + .4f, tilt, skin);
        if (w->boots) obox(x - sinf(f->yaw) * 0.55f, y + 0.1f, z + cosf(f->yaw) * 0.55f, 0.12f * sc, 0.1f * sc, 0.2f * sc, f->yaw, tilt, boots);
        return;
    }
    y += lift;
    float hip = y + 0.62f * sc, chest = y + 1.08f * sc, head = y + 1.48f * sc;
    /* shadow */
    obox(x, 0.205f, z, 0.4f * sc, 0.008f, 0.3f * sc, f->yaw, 0, rgb(4, 4, 7));
    /* legs */
    for (int s = -1; s <= 1; s += 2) {
        float lx = x + cosf(f->yaw) * 0.14f * s, lz = z + sinf(f->yaw) * 0.14f * s;
        obox(lx, hip - 0.22f, lz, 0.11f * sc, 0.25f * sc, 0.12f * sc, f->yaw, leg * s, skin);
        obox(lx + sinf(f->yaw) * 0.14f * leg * s, y + 0.2f, lz - cosf(f->yaw) * 0.14f * leg * s, 0.1f * sc, 0.22f * sc, 0.11f * sc, f->yaw, -leg * s * .5f, skin);
        obox(lx + sinf(f->yaw) * 0.2f * leg * s, y + 0.04f, lz - cosf(f->yaw) * 0.2f * leg * s, 0.12f * sc, 0.08f * sc, 0.2f * sc, f->yaw, 0, boots);
    }
    /* trunks and torso */
    obox(x, hip + 0.02f, z, 0.27f * sc, 0.18f * sc, 0.18f * sc, f->yaw, 0, trunks);
    obox(x, chest, z, 0.27f * sc, 0.3f * sc, 0.17f * sc, f->yaw, lean, skin);
    if (w->top) obox(x, chest + 0.02f, z, 0.285f * sc, 0.18f * sc, 0.18f * sc, f->yaw, lean, trunks);
    /* arms */
    for (int s = -1; s <= 1; s += 2) {
        float ax = x + cosf(f->yaw) * 0.32f * s, az = z + sinf(f->yaw) * 0.32f * s;
        float a = (f->state == FS_STRIKE ? (s > 0 ? 1.15f : 0.15f) : f->state == FS_TAUNT ? 1.55f : 0.25f + (s > 0 ? 0 : 0.1f));
        obox(ax, chest + 0.02f, az, 0.075f * sc, 0.22f * sc, 0.09f * sc, f->yaw, a * s, skin);
        obox(ax + sinf(f->yaw) * 0.25f * s * a, chest - 0.2f, az - cosf(f->yaw) * 0.25f * s * a, 0.07f * sc, 0.19f * sc, 0.08f * sc, f->yaw, -a * s * .6f, skin);
    }
    /* head and hair */
    obox(x, head, z, 0.15f * sc, 0.16f * sc, 0.15f * sc, f->yaw, -lean * .5f, skin);
    obox(x, head + 0.14f, z, 0.16f * sc, 0.055f * sc, 0.16f * sc, f->yaw, 0, hair);
    if (w->hair == 2 || w->hair == 6) obox(x - sinf(f->yaw) * 0.13f, head - 0.06f, z + cosf(f->yaw) * 0.13f, 0.13f * sc, 0.14f * sc, 0.05f * sc, f->yaw, 0, hair);
}

static void draw_wrestlers(void) {
    int order[WR_MAX_FIGHTERS], n = 0;
    for (int i = 0; i < G.m.n; i++) order[n++] = i;
    for (int i = 1; i < n; i++) { int k = order[i], j = i; while (j > 0 && G.m.f[order[j - 1]].z < G.m.f[k].z) { order[j] = order[j - 1]; j--; } order[j] = k; }
    for (int i = 0; i < n; i++) draw_man(order[i]);
}

static void draw_match_scene(void) {
    WrMatch *m = &G.m;
    float tx = 0; int alive = 0;
    for (int i = 0; i < m->n; i++) { tx += m->f[i].x; alive++; }
    if (alive) tx /= alive;
    camx = tx * 0.35f; camy = 4.4f; camz = 11.5f;
    if (m->camera_mode == 2) { camz = 8.2f; camy = 3.2f; }
    if (m->camera_mode == 1) { camx = 5.0f; camz = 8.0f; camy = 2.0f; }
    if (G.shake > 0) { camx += (wr_rand() % 100 - 50) * 0.0015f; camy += (wr_rand() % 100 - 50) * 0.001f; G.shake--; }
    cyaw = -tx * 0.008f; cpit = -0.22f;
    camera_basis();
    draw_arena();
    draw_ring();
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
        text_c(SW / 2, 146, "MASH A+B TO KICK OUT", rgb(27, 27, 24));
    }
    if (m->state == 0) text_c(SW / 2, 150, "GET READY", rgb(31, 24, 6));
    text(6, 228, "A STRIKE  B GRAPPLE  Z BLOCK/REVERSE  R RUN  C-DOWN PIN  C-UP TAUNT", rgb(18, 19, 23));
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
    text_c(SW / 2, 94, "A SELECT   B OPTIONS", rgb(18, 19, 24));
    text_c(SW / 2, 116, H.title, rgb(26, 24, 18));
}
static void card(int x, int y, int w, int h, int on) {
    rect(x, y, w, h, on ? rgb(31, 24, 6) : rgb(6, 7, 11));
    rect(x + 1, y + 1, w - 2, h - 2, on ? rgb(20, 16, 8) : rgb(11, 12, 19));
}
static void draw_pick(int p2) {
    camx = 0; camy = 3.6f; camz = 13; cyaw = 0; cpit = -0.16f; camera_basis();
    draw_arena(); draw_ring();
    text_c(SW / 2, 8, p2 ? "CHOOSE YOUR OPPONENT" : "CHOOSE YOUR WRESTLER", rgb(31, 28, 18));
    for (int i = 0; i < NROSTER && i < 4; i++) {
        int x = 10 + i * 78, y = 34, on = G.sel == i;
        card(x, y, 70, 128, on);
        WrWrestler *w = &ROSTER[i];
        text_fit(x + 5, y + 5, 60, w->name, on ? rgb(31, 28, 14) : rgb(22, 23, 30));
        /* the wardrobe, as the card's colour chips: trunks, boots and skin, the same tables the ring uses */
        rect(x + 5, y + 15, 18, 7, TRUNKS[w->trunks_color & 31]);
        rect(x + 25, y + 15, 18, 7, BOOTS[w->boot_color & 31]);
        rect(x + 45, y + 15, 18, 7, skin_color(w->skin));
        text(x + 5, y + 48, "PWR", rgb(15, 16, 22)); bar(x + 32, y + 48, 32, w->strength, 100, rgb(30, 8, 6));
        text(x + 5, y + 60, "SPD", rgb(15, 16, 22)); bar(x + 32, y + 60, 32, w->speed, 100, rgb(8, 24, 8));
        text(x + 5, y + 72, "TEC", rgb(15, 16, 22)); bar(x + 32, y + 72, 32, w->technique, 100, rgb(8, 16, 30));
        text(x + 5, y + 90, w->heel ? "HEEL" : "FACE", rgb(20, 20, 26));
        text_fit(x + 5, y + 102, 60, wr_move(w->finisher) ? wr_move(w->finisher)->name : "FINISHER", rgb(24, 18, 6));
    }
    text_c(SW / 2, 174, "LEFT / RIGHT   A CONFIRM   B BACK", rgb(18, 20, 26));
    if (p2) text_c(SW / 2, 190, "RIVALS FILL THE REMAINING SLOTS", rgb(16, 18, 24));
}
static void draw_type(void) {
    rect(0, 0, SW, SH, rgb(5, 5, 9));
    text_c(SW / 2, 16, "MATCH TYPE", rgb(31, 28, 18));
    for (int i = 0; i < WR_MATCH_TYPES; i++) {
        int y = 42 + i * 22, on = i == G.type;
        card(52, y, 216, 19, on);
        text(64, y + 5, wr_match_name(i), on ? rgb(31, 28, 14) : rgb(19, 21, 27));
        const char *hint = i == WR_SINGLES ? "PINFALL OR SUBMISSION" : i == WR_NODQ ? "NO ROPE BREAKS" :
            i == WR_FALLS ? "FIRST TO TWO FALLS" : i == WR_TRIPLE ? "THREE-WAY DANCE" :
            i == WR_FATAL ? "FOUR WRESTLERS, ONE WINNER" : i == WR_LMS ? "TEN COUNT" :
            i == WR_IRONMAN ? "MOST FALLS IN FIVE MINUTES" : "CLIMB OUT TO WIN";
        text(64 + 120, y + 5, hint, rgb(20, 20, 26));
    }
    text_c(SW / 2, 222, "A START   B BACK", rgb(18, 20, 26));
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
    text_c(SW / 2, 196, "UP / DOWN SELECT   LEFT / RIGHT CHANGE", rgb(18, 20, 26));
    text_c(SW / 2, 214, "A OR B BACK", rgb(18, 20, 26));
}
static void draw_pause(void) {
    draw_match_scene(); hud();
    rect(80, 82, 160, 72, rgb(5, 5, 8)); rect(82, 84, 156, 68, rgb(11, 12, 18));
    text_c(SW / 2, 94, "PAUSED", rgb(31, 28, 18));
    text_c(SW / 2, 114, "A RESUME", rgb(22, 24, 30));
    text_c(SW / 2, 128, "B QUIT TO TITLE", rgb(22, 24, 30));
}
static void draw_result(void) {
    draw_match_scene();
    rect(40, 70, 240, 100, rgb(4, 4, 7)); rect(42, 72, 236, 96, rgb(12, 13, 20));
    if (G.m.winner >= 0) {
        text_c(SW / 2, 84, G.m.roster[G.m.winner].name, rgb(31, 28, 14));
        text_c(SW / 2, 102, "WINS", rgb(31, 22, 8));
    } else text_c(SW / 2, 92, "DRAW", rgb(28, 26, 20));
    text_c(SW / 2, 124, "A REMATCH", rgb(22, 24, 30));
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
    load_game_data();
    MUSIC = gamedata_section("AKIM", &MUSIC_LEN);
    music("MENU");
    G.p1 = 0; G.p2 = 1; G.type = H.match_type < WR_MATCH_TYPES ? H.match_type : WR_SINGLES;
    G.difficulty = H.difficulty; G.minutes = H.time_minutes ? H.time_minutes : 5; G.arena = H.arena;
    G.mode = M_TITLE; G.sel = 0; G.opt = 0;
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
            if (PR(2048) || PR(16)) { G.mode = M_P1; G.sel = G.p1; beep(660, 0); }
            if (PR(32)) G.mode = M_OPTIONS;
        } else if (G.mode == M_P1 || G.mode == M_P2) {
            int p2 = G.mode == M_P2;
            if (PR(4)) G.sel = (G.sel + NROSTER - 1) % NROSTER;
            if (PR(8)) G.sel = (G.sel + 1) % NROSTER;
            if (PR(16)) {
                if (!p2) { G.p1 = G.sel; G.mode = M_P2; G.sel = (G.p1 + 1) % NROSTER; }
                else if (G.sel != G.p1) { G.p2 = G.sel; G.mode = M_TYPE; G.type = H.match_type < WR_MATCH_TYPES ? H.match_type : WR_SINGLES; }
            }
            if (PR(32)) { G.mode = p2 ? M_P1 : M_TITLE; G.sel = G.p1; }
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
            if (PR(16) || PR(32)) G.mode = M_TITLE;
            draw_options();
        } else if (G.mode == M_PAUSE) {
            if (PR(16)) G.mode = M_MATCH;
            if (PR(32)) to_title();
            draw_pause();
        } else if (G.mode == M_RESULT) {
            if (PR(16)) { start_match(); }
            if (PR(32)) to_title();
            draw_result();
        }
        present();
    }
    return 0;
}
