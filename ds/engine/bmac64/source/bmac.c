/* BMAC GOES TO WAR - Nintendo 64 / PlayStation / PC core. One translation unit: a platform file (hal_n64.c, host.c) includes this.
 * Third-person 3D action game: fists to guns, a two-man squad, four missions, a boss. Software rasteriser, no libm.
 * All numbers worth changing are in bm_data.h. See ds/docs/BMAC64_ENGINE_GUIDE.md for how every part works. */
#include "bm_data.h"
#include "bm_gfx.h"
#include "bm_block.h"
#include <stdio.h>
#include <stdarg.h>
#if defined(N64) || defined(__N64__)
#include <eeprom.h>
#define BM_EEPROM 1
#endif

/* ---- own text formatter: %s %c %d %u %x %%, with -, 0 and a width. Why not snprintf: libdragon's printf is built
 * into the toolchain's newlib without the kit's assembler wrapper, and its argument fetch uses LWU. The stock
 * ParaLLEl N64 core on the RG DS Plus (ARM64 recompiler) crashes on LWU (SIGILL), and the title menu formats its
 * lines before the first menu frame, so the game died right before the menu. This keeps printf out of the ROM. ---- */
static int bm_fmt(char *out, unsigned cap, const char *f, ...)
{
    char buf[512]; int n = 0; va_list ap; va_start(ap, f);
    for (; *f; f++)
    {
        if (*f != '%') { if (n < 511) buf[n++] = *f; continue; }
        f++; int left = 0, zero = 0, width = 0;
        if (*f == '-') { left = 1; f++; }
        if (*f == '0') { zero = 1; f++; }
        while (*f >= '0' && *f <= '9') { width = width * 10 + (*f - '0'); f++; }
        char c = *f, num[32], one = 0; int len = 0; const char *s = 0;
        if (c == 's') { s = va_arg(ap, const char *); if (!s) s = ""; len = (int)strlen(s); }
        else if (c == 'c') { one = (char)va_arg(ap, int); s = &one; len = 1; }
        else if (c == 'd' || c == 'u' || c == 'x')
        {
            unsigned u; int neg = 0;
            if (c == 'd') { int v = va_arg(ap, int); if (v < 0) { neg = 1; u = 0u - (unsigned)v; } else u = (unsigned)v; }
            else u = va_arg(ap, unsigned);
            {   const char *d = "0123456789abcdef"; char rb[32]; int k = 0;
                if (!u) rb[k++] = '0';
                while (u) { rb[k++] = d[u % (c == 'x' ? 16u : 10u)]; u /= (c == 'x' ? 16u : 10u); }
                while (k) num[len++] = rb[--k];
                if (neg && len < 31) { for (k = len; k > 0; k--) num[k] = num[k - 1]; num[0] = '-'; len++; }
                s = num; }
        }
        else { one = c ? c : '%'; s = &one; len = 1; }
        {   int pad = width > len ? width - len : 0, i;
            if (!left) for (i = 0; i < pad; i++) if (n < 511) buf[n++] = zero ? '0' : ' ';
            for (i = 0; i < len; i++) if (n < 511) buf[n++] = s[i];
            if (left) for (i = 0; i < pad; i++) if (n < 511) buf[n++] = ' '; }
        if (!*f) break;
    }
    va_end(ap);
    if (cap)
    {
        int k = n < (int)cap - 1 ? n : (int)cap - 1;
        if (k > 0) memcpy(out, buf, (size_t)k);
        out[k] = 0; return k < 0 ? 0 : k;
    }
    return n;
}
#define snprintf bm_fmt

/* ---- career save: medals, best scores and which missions are cleared, in EEPROM block 0-1 on the cartridge.
 * 16 bytes, packed, with a checksum. With no save chip behind the ROM (the PC host, or an emulator that does not
 * map the EEPROM) the game plays on and keeps the career in RAM until the power goes off. ---- */
typedef struct __attribute__((packed)) { unsigned magic; unsigned short best[4]; unsigned char cleared, medals, diff, bestwave, crc; } Career;
static Career SV; static int sv_ok;
static unsigned char sv_crc(void)
{
    const unsigned char *p = (const unsigned char *)&SV; unsigned char c = 0x5B;
    for (unsigned i = 4; i < sizeof SV - 1; i++) c = (unsigned char)(c * 31 + p[i]);
    return c;
}
static void sv_load(void)
{
    memset(&SV, 0, sizeof SV); SV.diff = DIFF_DEFAULT; sv_ok = 0;
#ifdef BM_EEPROM
    eeprom_type_t et = eeprom_present();
    if (et != EEPROM_NONE)
    {
        eeprom_read_bytes((unsigned char *)&SV, 0, sizeof SV); sv_ok = 1;
        if (SV.magic != CAREER_MAGIC || SV.crc != sv_crc()) { memset(&SV, 0, sizeof SV); SV.diff = DIFF_DEFAULT; }   /* a new or corrupt save */
    }
#endif
}
static void sv_save(void)
{
#ifdef BM_EEPROM
    if (!sv_ok) return;
    SV.magic = CAREER_MAGIC; SV.crc = sv_crc();
    eeprom_write_bytes((const unsigned char *)&SV, 0, sizeof SV);
#endif
}
static const char *medal_name(int m) { return m == MEDAL_GOLD ? "GOLD" : m == MEDAL_SILVER ? "SILVER" : m == MEDAL_BRONZE ? "BRONZE" : "NONE"; }
static void sv_save(void);
static int career_cleared(void) { int n = 0; for (int i = 0; i < 4; i++) n += (SV.cleared >> i) & 1; return n; }
static int career_unlocked(int i) { return i == 0 || ((SV.cleared >> (i - 1)) & 1); }
static int career_medal(int i, int score)
{
    int silver = MEDAL_SILVER_BASE + i * MEDAL_STEP, gold = MEDAL_GOLD_BASE + i * MEDAL_STEP;
    return score >= gold ? MEDAL_GOLD : score >= silver ? MEDAL_SILVER : MEDAL_BRONZE;
}
static int career_record(int i, int score)
{
    int m = career_medal(i, score), cur = (SV.medals >> (i * 2)) & 3;
    SV.cleared |= (unsigned char)(1u << i);
    if (m > cur) SV.medals = (unsigned char)((SV.medals & ~(3 << (i * 2))) | (m << (i * 2)));
    if (score > SV.best[i]) SV.best[i] = (unsigned short)(score > 65535 ? 65535 : score);
    sv_save();
    return m;
}

/* ---- platform layer ---- */
pix_t *h_frame(void);                   /* the 320x240 buffer to draw the next frame into */
void h_present(const pix_t *buf);       /* show the frame that was just drawn (waits for vblank) */
int h_steps(void);                    /* 60 Hz ticks since the last call, 1..3 */
unsigned h_keys(void);                /* K_* bits held */
void h_stick(int *sx, int *sy);       /* analog -100..100 (0,0 when the pad has no stick) */
void h_blip(int hz, int ch);
void h_shot(int big);
#define K_UP 1
#define K_DOWN 2
#define K_LEFT 4
#define K_RIGHT 8
#define K_SL 16
#define K_SR 32
#define K_FIRE 64
#define K_KICK 128
#define K_RELOAD 256
#define K_GREN 512
#define K_ABIL 1024
#define K_WEAP 2048
#define K_USE 4096
#define K_START 8192
/* the look control (the d-pad on the N64 pad, the right stick on a modern one): it turns the head, and it is the only
 * thing that turns the view. K_LEFT/K_RIGHT/K_UP/K_DOWN are the WALK, from the left stick. */
#define K_LU 16384
#define K_LD 32768
#define K_LL 65536
#define K_LR 131072

/* ---- world ---- */
#define MAXN 40
/* Story-mode tiles: the campaign runs through what is left of Northern California. T_BURNT is a charred house
 * wall, T_FORT_A / T_FORT_B are the two factions' barricades, T_RACK a server cabinet, T_COOL a rooftop cooling
 * unit and T_DEBRIS a collapsed roof. They are solid like walls; the draw pass renders them as cell boxes so each
 * can carry its own height and colour without touching the merged wall-face passes. */
enum { T_FLOOR, T_WALL, T_CRATE, T_BAG, T_BURNT, T_FORT_A, T_FORT_B, T_RACK, T_COOL, T_DEBRIS };
static unsigned char map[MAXN][MAXN]; static int N; static short dmap[MAXN][MAXN], pmap[MAXN][MAXN];
static int wall_tile(int t) { return t == T_WALL || t == T_BURNT || t == T_FORT_A || t == T_FORT_B; }
static float wall_h_of(int t) { return t == T_BURNT ? 2.35f : WALL_H; }
static void setf(int i, int j, int t) { if (i > 0 && j > 0 && i < N - 1 && j < N - 1 && map[j][i] == T_FLOOR) map[j][i] = (unsigned char)t; }
static void clrf(int i, int j) { if (i > 0 && j > 0 && i < N - 1 && j < N - 1) map[j][i] = T_FLOOR; }
/* where the set pieces ended up: a flag over each fort, cooling units on the data-centre roof, a fire in the rubble */
static float g_fortAx = -1, g_fortAz = -1, g_fortBx = -1, g_fortBz = -1, g_dataX = -1, g_dataZ = -1, g_burnX = -1, g_burnZ = -1;
static int cell_at(int i, int j) { return (i < 0 || j < 0 || i >= N || j >= N) ? T_WALL : map[j][i]; }
static float g_hover;   /* the exo jump: while Bmac is high enough, crates, sandbags and rubble do not block him */
static float cell_h(int t) { return t == T_CRATE ? CRATE_H : t == T_BAG ? BAG_H : t == T_DEBRIS ? 1.0f : 99.0f; }
static int solid_cell(int i, int j) { int t = cell_at(i, j); return t != T_FLOOR && !(g_hover > cell_h(t)); }
static float floor_h(float x, float z) { int t = cell_at((int)(x / CELL), (int)(z / CELL)); float h = cell_h(t); return (t != T_FLOOR && h < 90.0f) ? h : 0.0f; }   /* the top of the crate, sandbag or rubble under a point */
static int hit_walls(float x, float z, float r)
{
    int i0 = (int)((x - r) / CELL), i1 = (int)((x + r) / CELL), j0 = (int)((z - r) / CELL), j1 = (int)((z + r) / CELL);
    if (x - r < 0) i0 = -1; if (z - r < 0) j0 = -1;
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) if (solid_cell(i, j)) return 1;
    return 0;
}
static int move_circle(float *x, float *z, float dx, float dz, float r)
{
    int moved = 0;
    if (!hit_walls(*x + dx, *z, r)) { *x += dx; moved = 1; }
    if (!hit_walls(*x, *z + dz, r)) { *z += dz; moved = 1; }
    return moved;
}
static float ray_wall(float x, float z, float dx, float dz, float maxd)   /* distance to the first wall (type 1) along a unit direction */
{
    for (float d = 0.3f; d < maxd; d += 0.3f) if (wall_tile(cell_at((int)((x + dx * d) / CELL), (int)((z + dz * d) / CELL))) || x + dx * d < 0 || z + dz * d < 0) return d;
    return maxd;
}
static int los(float x0, float z0, float x1, float z1)
{
    float dx = x1 - x0, dz = z1 - z0, d = f_sqrt(dx * dx + dz * dz); if (d < 0.5f) return 1;
    /* every solid tile is cover, not only the four wall types: rubble, crates, sandbags and racks stop sight too.
     * Testing only wall_tile here let men see (and the bot walk) straight through solid props; that is what wedged
     * the Fort Kane run against the debris field north of the fort. */
    for (float t = 0.3f; t < d - 0.25f; t += 0.3f)
        if (solid_cell((int)((x0 + dx / d * t) / CELL), (int)((z0 + dz / d * t) / CELL))) return 0;
    return 1;
}
static int roomy(int x, int z, int w, int h, int pad) { for (int j = z - pad; j < z + h + pad; j++) for (int i = x - pad; i < x + w + pad; i++) if (i > 0 && j > 0 && i < N - 1 && j < N - 1 && map[j][i]) return 0; return 1; }
static void fillr(int x0, int z0, int w, int h, int t) { for (int j = z0; j < z0 + h; j++) for (int i = x0; i < x0 + w; i++) if (i > 0 && j > 0 && i < N - 1 && j < N - 1) map[j][i] = (unsigned char)t; }
static void bfs(short d[MAXN][MAXN], int sx, int sz)
{
    static short qx[MAXN * MAXN], qz[MAXN * MAXN]; int h = 0, t = 0;
    for (int j = 0; j < MAXN; j++) for (int i = 0; i < MAXN; i++) d[j][i] = -1;
    if (solid_cell(sx, sz)) return; d[sz][sx] = 0; qx[t] = (short)sx; qz[t++] = (short)sz;
    while (h < t) { int x = qx[h], z = qz[h++]; static const int dx[4] = { 1, -1, 0, 0 }, dz[4] = { 0, 0, 1, -1 };
        for (int k = 0; k < 4; k++) { int nx = x + dx[k], nz = z + dz[k]; if (solid_cell(nx, nz) || d[nz][nx] >= 0) continue; d[nz][nx] = d[z][x] + 1; qx[t] = (short)nx; qz[t++] = (short)nz; } }
}
static void gen_level(int mi)
{
    const MissionDef *m = &MISSIONS[mi]; N = m->size; rng_s = m->seed;
    memset(map, 0, sizeof map);
    for (int i = 0; i < N; i++) map[0][i] = map[N - 1][i] = map[i][0] = map[i][N - 1] = T_WALL;
    g_fortAx = g_fortAz = g_fortBx = g_fortBz = g_dataX = g_dataZ = g_burnX = g_burnZ = -1.0f;
    if (m->layout == 0)            /* burnt suburb: roofless houses on a street grid, ash, rubble, a fire still going */
    {
        for (int gz = 3; gz + 6 < N - 2; gz += 6)
            for (int gx = 3; gx + 6 < N - 2; gx += 6)
            {
                int w = 4 + rndi(2), h = 4 + rndi(2);
                if (gx < 8 && gz < 8) continue;                    /* the insertion street stays open */
                if (gx + w > N - 8 && gz + h > N - 8) continue;     /* keep the extraction clear */
                if (!roomy(gx, gz, w, h, 1)) continue;
                for (int i = gx; i < gx + w; i++) { map[gz][i] = T_BURNT; map[gz + h - 1][i] = T_BURNT; }
                for (int j = gz; j < gz + h; j++) { map[j][gx] = T_BURNT; map[j][gx + w - 1] = T_BURNT; }
                clrf(gx + 1 + rndi(w - 2), gz + h - 1);            /* a doorway */
                if (rndi(2)) clrf(gx + w - 1, gz);                 /* walls the fire took down */
                if (rndi(2)) clrf(gx, gz + 1 + rndi(h - 2));
                setf(gx + 1, gz + 1, rndi(4) ? T_DEBRIS : T_CRATE); /* the roof, fallen into the front room */
                if (g_burnX < 0) { g_burnX = (gx + w * 0.5f) * CELL; g_burnZ = (gz + h * 0.5f) * CELL; }
            }
        for (int k = 0; k < N * N / 6; k++) { int x = 2 + rndi(N - 4), z = 2 + rndi(N - 4);
            if (x < 7 && z < 7) continue; if (!roomy(x, z, 1, 1, 1)) continue; setf(x, z, rndi(3) ? T_DEBRIS : T_BAG); }
    }
    else if (m->layout == 1)       /* data centre: a long hall of rack rows with one wall blown open */
    {
        int a = 7, b = N - 8, mid = (a + b) / 2;
        for (int i = a; i <= b; i++) { setf(i, a, T_WALL); setf(i, b, T_WALL); }
        for (int j = a; j <= b; j++) { setf(a, j, T_WALL); setf(b, j, T_WALL); }
        for (int i = mid - 2; i <= mid + 2; i++) { clrf(i, a); clrf(i, b); }        /* doors */
        for (int j = mid - 2; j <= mid + 2; j++) { clrf(a, j); clrf(b, j); }
        for (int j = a + 2; j < a + 6; j++) clrf(a, j);                              /* the blast hole in the west wall */
        for (int j = a + 1; j < a + 6; j++) for (int i = a + 1; i < a + 6; i++) if (map[j][i] == T_FLOOR && rndi(2)) map[j][i] = T_DEBRIS;
        for (int z2 = a + 2; z2 < b - 2; z2 += 3)                                     /* rack rows, one aisle between */
            for (int x2 = a + 1; x2 < b - 1; x2++)
                if (map[z2][x2] == T_FLOOR && (x2 % 3) != 0 && rndi(9) != 0) map[z2][x2] = T_RACK;
        for (int k = 0; k < 4; k++) { int px = (k & 1) ? b + 3 : a - 3, pz = (k & 2) ? b + 3 : a - 3; setf(px, pz, T_COOL); }
        g_dataX = (a + b) * 0.5f * CELL; g_dataZ = (a + b) * 0.5f * CELL;
    }
    else if (m->layout == 2)       /* the market: what were shops are the two factions' forts now */
    {
        int mid = N / 2, z0 = 7, z1 = N - 9;
        for (int s2 = 0; s2 < 2; s2++)
        {
            int x0 = s2 ? mid + 5 : 7, x1 = s2 ? N - 8 : mid - 5, t = s2 ? T_FORT_B : T_FORT_A;
            for (int i = x0; i <= x1; i++) { setf(i, z0, t); setf(i, z1, t); }
            for (int j = z0; j <= z1; j++) { setf(x0, j, t); setf(x1, j, t); }
            int gz = (z0 + z1) / 2, gate = s2 ? x0 : x1, out = s2 ? -2 : 2;             /* the gates face the centre street */
            for (int j = gz - 1; j <= gz + 1; j++) clrf(gate, j);
            int sx = x0 + 2, sz = z0 + 3, sw = 4, sh = 5;                                /* the shop that became the barracks */
            for (int i = sx; i < sx + sw; i++) { setf(i, sz, T_WALL); setf(i, sz + sh - 1, T_WALL); }
            for (int j = sz; j < sz + sh; j++) { setf(sx, j, T_WALL); setf(sx + sw - 1, j, T_WALL); }
            clrf(sx + 2, sz + sh - 1);                                                   /* shop door */
            for (int i = sx + 1; i < sx + sw - 1; i++) if (rndi(3) == 0) setf(i, sz + 2, T_RACK);
            for (int j = gz - 2; j <= gz + 2; j++) setf(gate + out, j, T_BAG);           /* sandbag line outside the gate */
            if (s2) { g_fortBx = (gate + 0.5f) * CELL; g_fortBz = (gz + 0.5f) * CELL; }
            else { g_fortAx = (gate + 0.5f) * CELL; g_fortAz = (gz + 0.5f) * CELL; }
        }
    }
    else                           /* Fort Kane: the burnt overpass, and the freeway fort at the far end */
    {
        int zc = N / 3;
        for (int i = 3; i < N - 3; i++) { if (i > N / 2 - 3 && i < N / 2 + 3) continue; setf(i, zc, T_BURNT); setf(i, zc + 5, T_BURNT); }
        for (int i = N / 2 - 3; i < N / 2 + 3; i++) { clrf(i, zc); clrf(i, zc + 5); }    /* the span that fell */
        for (int k = 0; k < N / 2; k++) setf(3 + rndi(N - 6), zc + 2 + rndi(2), T_DEBRIS);
        int x0 = N / 2 - 6, x1 = N - 9, z0 = N - 16, z1 = N - 8;
        for (int i = x0; i <= x1; i++) { setf(i, z0, T_FORT_B); setf(i, z1, T_FORT_B); }
        for (int j = z0; j <= z1; j++) { setf(x0, j, T_FORT_B); setf(x1, j, T_FORT_B); }
        int gx2 = (x0 + x1) / 2;
        for (int i = gx2 - 1; i <= gx2 + 1; i++) clrf(i, z0);                              /* the gate */
        for (int i = x0 + 1; i <= x1 - 1; i++) if (rndi(3) == 0) setf(i, z0 - 2, T_BAG);    /* sandbags outside */
        for (int k = 0; k < 4; k++) setf(x0 + 2 + k * 3, z0 + 2, T_RACK);                   /* ammo racks */
        setf(x0 + 1, z0 + 1, T_COOL);
        g_fortAx = (N * 0.25f) * CELL; g_fortAz = (zc + 2.5f) * CELL;
        g_fortBx = (x0 + x1) * 0.5f * CELL; g_fortBz = (z0 + 0.5f) * CELL;
    }
    fillr(1, 1, 6, 6, T_FLOOR); fillr(N - 7, N - 7, 6, 6, T_FLOOR);
    bfs(dmap, 2, 2);
    if (dmap[N - 3][N - 3] < 0) { fillr(1, 2, N - 2, 1, T_FLOOR); fillr(N - 3, 1, 1, N - 2, T_FLOOR); bfs(dmap, 2, 2); }
    for (int j = 1; j < N - 1; j++) for (int i = 1; i < N - 1; i++) if (map[j][i] == T_FLOOR && dmap[j][i] < 0) map[j][i] = T_WALL;
    bfs(dmap, 2, 2);
}
static int pick_cell(int mind, int maxd, int *ci, int *cj)    /* random reachable floor cell with start distance in range */
{
    for (int k = 0; k < 200; k++) { int i = 1 + rndi(N - 2), j = 1 + rndi(N - 2); if (map[j][i] == T_FLOOR && dmap[j][i] >= mind && dmap[j][i] <= maxd) { *ci = i; *cj = j; return 1; } }
    return 0;
}

/* ---- entities ---- */
enum { ES_IDLE, ES_ALERT, ES_DOWN, ES_DEAD, ES_AIR };
typedef struct { float x, z, yaw, y, vy, ph, walk, fall, kx, kz, sx, sz, hp; int type, tgt, st, t, cd, tele, flash, pose, avoid, seen, strafe, need, jug; float sh; int bound, grab, flee, dodgecd, shrec, enr; } En;
#define MAXE 32
static En en[MAXE]; static int nen;
typedef struct { float x, z, yaw, ph, walk; int hp, st, t, cd, rev, who, pose; } Al;
static Al al[2];
enum { PK_WEAPON, PK_AMMO, PK_HEALTH, PK_GREN, PK_INTEL };
typedef struct { float x, z; int kind, arg, on; } Pk;
#define MAXPK 40
static Pk pk[MAXPK]; static int npk;
typedef struct { float x, y, z, vx, vy, vz; int t, own, kind, stuck; } Gr;
static Gr gr[8];
typedef struct { float x, y, z, vx, vy, vz; int t; unsigned char r, g, b; float s; } Pt;
static Pt pt[80]; static int ptn;
typedef struct { V3 p0, p1; int t; unsigned char r, g, b; } Tr;
static Tr tr[12];
/* projectiles: the Covenant guns and the rocket launcher are not hitscan, they fly. own 0 = the player's. */
typedef struct { float x, y, z, vx, vy, vz; int t, own, kind, dmg, tgt; unsigned char r, g, b; } Prj;
#define MAXPRJ 16
static Prj pj[MAXPRJ];

/* player */
static float p_x, p_z, p_yaw, p_ph, p_walk, p_cyaw, p_kick; static int p_hp, p_sh, p_shdelay; static float p_shf;
static int p_wep, p_own, p_mag[W_COUNT], p_res[W_COUNT], p_reload, p_firecd, p_flash, p_gren, p_sprint, p_sprintcd, p_intel, p_kills, p_score, p_hurt, p_dryload;
static int p_mt, p_mk, p_mhit, p_cw, p_combo, p_pose, p_dead;
static int p_recoil;                 /* ticks the in-hand weapon is still kicking after a shot */
/* First person is the view. The camera used to sit 5.2 m behind the skater-style third-person body while the 2D
 * fists were painted over the picture, so play showed his own back and two loose gloves at once. In first person the
 * lens sits at his eyes, his own body is not drawn (it is behind the lens), and the hands and the gun are. The
 * execution cinematics keep the third-person camera and the body, because they are a staged shot, not the player. */
static int fp_view = 1;
static int p_burst, p_burstcd, p_heat, p_over, p_zoom, p_block, p_reload_anim;
/* ---- the execution: a short cinematic finish (see EXEC_* in bm_data.h) ---- */
enum { EXEC_STAND, EXEC_WALL, EXEC_GROUND, EXEC_AIR };
static int p_exec, p_execT, p_execI, p_execK, p_execHold, g_slowmo; static float p_execYaw;
static int g_hitmark, g_comboT, g_combohits, g_blockT; static char g_feed[2][30]; static int g_feedT[2]; static int g_feedn;
static int g_ticks, g_area, g_msgt, g_done, g_doneT, g_firstkill, g_lowhp, g_boss_intro, g_ruizdown, g_shots, g_hits; static const char *g_msg = ""; static int g_msgcol; static int g_bannerT; static char g_banner[48];
static int g_god, g_allkilled, mi_cur;
static int g_diff = DIFF_DEFAULT, g_surv, g_wave, g_waveT;
static float p_fl; static float p_y, p_vy, p_exo = EXO_MAX, p_dodx, p_dodz, p_slx, p_slz, p_gx, p_gz;
static int p_slide, p_dodge, p_inv, p_slam, p_shpop, p_plas, p_off, p_firecd2, p_rage; static unsigned p_slhit;
/* camera-relative walking: the stick picks a direction in camera space, the body turns onto it, and the velocity
 * eases in and out instead of starting and stopping dead. cam_ys lives up here because the walk and the aim both
 * measure themselves against the camera (play_camera eases it behind the walk). */
static float cam_ys;
static float p_vx, p_vz, p_wyaw, p_move;
static int p_aimt;
/* first person camera state: the head tilt from the look control, how far the look rate has ramped up, the weapon sway
 * (the gun lags a turn) and the rising kick a shot puts on the view */
static float cam_ps, cam_lookacc, p_sway, p_vkick;
static const char *g_pop = ""; static int g_popT, g_popcol;
static void pop(const char *s, int col) { g_pop = s; g_popT = 70; g_popcol = col; }
/* a checkpoint is the whole fight as it stood when Bmac entered a new area: retry resumes from it */
typedef struct { int valid; float x, z, yaw, exo; int hp, sh, own, wep, off, gren, plas, intel, kills, score, area, mag[W_COUNT], res[W_COUNT], nen, npk; En en[MAXE]; Pk pk[MAXPK]; Al al[2]; } CP;
static CP cp; static int g_cpa;
static float exit_x, exit_z; static int obj_active;
static void say(const char *s, int col) { g_msg = s; g_msgt = 200; g_msgcol = col; }
static void snd_hit(void) { h_blip(260, 0); }
/* a separate generator for smoke, brass and dust: cosmetics must never shift the gameplay RNG, or a
 * deterministic replay (and the bot's mission runs) would come out differently after a visual change */
static unsigned fx_s = 9871u;
static float fx_rnd(void) { fx_s = fx_s * 1664525u + 1013904223u; return (float)((fx_s >> 8) & 0xFFFF) / 65536.0f; }
static int fx_rndi(int n) { fx_s = fx_s * 1664525u + 1013904223u; return n <= 0 ? 0 : (int)((fx_s >> 16) % (unsigned)n); }

static void add_pt(float x, float y, float z, float vx, float vy, float vz, int t, int r, int g, int b, float s)
{ if (ptn >= 80) ptn = 0; pt[ptn].x = x; pt[ptn].y = y; pt[ptn].z = z; pt[ptn].vx = vx; pt[ptn].vy = vy; pt[ptn].vz = vz; pt[ptn].t = t; pt[ptn].r = (unsigned char)r; pt[ptn].g = (unsigned char)g; pt[ptn].b = (unsigned char)b; pt[ptn].s = s; ptn++; }
static void sparks(float x, float y, float z, int n, int r, int g, int b)
{ for (int i = 0; i < n; i++) add_pt(x, y, z, (rndf() - 0.5f) * 0.12f, rndf() * 0.1f, (rndf() - 0.5f) * 0.12f, 14 + rndi(10), r, g, b, 0.05f + rndf() * 0.04f); }
static inline __attribute__((always_inline)) void add_tracer(V3 a, V3 b, int r, int g, int bl, int t) { static int n; Tr *q = &tr[n++ % 12]; q->p0 = a; q->p1 = b; q->t = t; q->r = (unsigned char)r; q->g = (unsigned char)g; q->b = (unsigned char)bl; }
static void add_pk(float x, float z, int kind, int arg) { if (npk >= MAXPK) return; pk[npk].x = x; pk[npk].z = z; pk[npk].kind = kind; pk[npk].arg = arg; pk[npk].on = 1; npk++; }
static void cell_center(int i, int j, float *x, float *z) { *x = (i + 0.5f) * CELL; *z = (j + 0.5f) * CELL; }

/* ---- drifting ash: its own tiny pool and its own RNG, so weather can never shift the gameplay RNG (and therefore
 * never a deterministic bot run). Some of the flakes are live embers still glowing from the fires. ---- */
#define ASH_N 40
static struct { float x, y, z, vy, drift, ph, s; unsigned char r, g, b; } ash[ASH_N];
static void ash_reset(int i, int anywhere)
{
    float a = fx_rnd() * 6.2831853f, d = 2.0f + fx_rnd() * 12.0f;
    ash[i].x = camx + f_sin(a) * d; ash[i].z = camz + f_cos(a) * d;
    ash[i].y = anywhere ? 0.3f + fx_rnd() * 5.5f : 5.0f + fx_rnd() * 1.8f;
    ash[i].vy = 0.008f + fx_rnd() * 0.012f; ash[i].drift = (fx_rnd() - 0.5f) * 0.012f; ash[i].ph = fx_rnd() * 6.28f;
    ash[i].r = (unsigned char)(13 + fx_rndi(8)); ash[i].g = (unsigned char)(12 + fx_rndi(7)); ash[i].b = (unsigned char)(11 + fx_rndi(6));
    if (fx_rnd() < 0.22f) { ash[i].r = (unsigned char)(26 + fx_rndi(5)); ash[i].g = (unsigned char)(12 + fx_rndi(4)); ash[i].b = 4; }   /* a live ember */
    ash[i].s = 0.018f + fx_rnd() * 0.022f;
}
static void ash_update(void)
{
    for (int i = 0; i < ASH_N; i++)
    {
        if (ash[i].y <= 0.05f) { ash_reset(i, 0); continue; }
        ash[i].y -= ash[i].vy;
        ash[i].x += ash[i].drift + f_sin(g_ticks * 0.02f + ash[i].ph) * 0.004f;
        ash[i].z += ash[i].drift * 0.6f;
        float dx = ash[i].x - camx, dz = ash[i].z - camz; if (dx * dx + dz * dz > 15.0f * 15.0f) ash_reset(i, 0);
    }
}

static void spawn_enemy(int type, int ci, int cj)
{
    if (nen >= MAXE) return; En *e = &en[nen++]; memset(e, 0, sizeof *e); float cx, cz; cell_center(ci, cj, &cx, &cz);
    e->x = cx; e->z = cz; e->yaw = rndf() * 6.28f; e->type = type; e->hp = (float)ETYPES[type].hp * DIFFS[g_diff].ehp; e->sh = (float)ETYPES[type].shield * DIFFS[g_diff].ehp; e->tgt = -1; e->st = ES_IDLE; e->cd = 30 + rndi(60); e->ph = rndf() * 6;
}
static void start_mission(int mi)
{
    const MissionDef *m = &MISSIONS[mi]; gen_level(mi);
    nen = 0; npk = 0; ptn = 0; memset(pt, 0, sizeof pt); memset(tr, 0, sizeof tr); memset(gr, 0, sizeof gr);
    p_x = 2.5f * CELL; p_z = 2.5f * CELL; p_yaw = 0.78f; p_cyaw = p_yaw; p_hp = P_HP; p_sh = P_SHIELD; p_shdelay = 0; p_shf = 0; p_y = 0; p_vy = 0; p_exo = EXO_MAX; p_slide = 0; p_dodge = 0; p_inv = 0; p_slam = 0; p_shpop = 0; p_plas = START_PLASMA; p_off = 0; p_firecd2 = 0; p_rage = 0; g_popT = 0; cp.valid = 0; g_cpa = 0; g_hover = 0; p_gx = 2.5f * CELL; p_gz = 2.5f * CELL; g_wave = 0; g_waveT = 0; p_wep = W_FISTS; p_own = 1; p_gren = START_GRENADES;
    p_burst = 0; p_burstcd = 0; p_heat = 0; p_over = 0; p_zoom = 0; p_block = 0; g_hitmark = 0; g_comboT = 0; g_combohits = 0; g_blockT = 0; g_feedn = 0; memset(pj, 0, sizeof pj); memset(g_feed, 0, sizeof g_feed); g_feedT[0] = g_feedT[1] = 0;
    memset(p_mag, 0, sizeof p_mag); memset(p_res, 0, sizeof p_res); p_reload = 0; p_firecd = 0; p_sprint = 0; p_sprintcd = 0; p_intel = 0; p_kills = 0; p_mt = 0; p_cw = 0; p_combo = 0; p_hurt = 0; p_flash = 0; p_dead = 0; p_dryload = 0;
    g_ticks = 0; g_area = -1; g_msgt = 0; g_done = 0; g_doneT = 0; g_firstkill = 0; g_lowhp = 0; g_boss_intro = 0; g_ruizdown = 0; g_shots = 0; g_hits = 0; g_allkilled = 0; obj_active = 0; g_bannerT = 0;
    p_exec = 0; p_execT = 0; p_execI = -1; p_execK = EXEC_STAND; p_execYaw = 0; p_execHold = 0; g_slowmo = 0;
    for (int a2 = 0; a2 < ASH_N; a2++) ash_reset(a2, 1);
    exit_x = (N - 2.5f) * CELL; exit_z = (N - 2.5f) * CELL;
    for (int k = 0; k < 2; k++) { al[k].x = p_x - 1.2f - k * 1.0f; al[k].z = p_z + 0.6f - k * 1.4f; al[k].yaw = 0.78f; al[k].hp = 60; al[k].st = 0; al[k].t = 0; al[k].cd = 10 + k * 5; al[k].rev = 0; al[k].who = C_RUIZ + k; al[k].ph = 0; al[k].walk = 0; al[k].pose = 0; }
    for (int k = 0; k < 2; k++) { int ci, cj; for (int tries = 0; tries < 80; tries++) if (pick_cell(2, 14, &ci, &cj) && ((cj < 9 && ci < 10))) { float x, z; cell_center(ci, cj, &x, &z); add_pk(x, z, PK_WEAPON, m->find[k]); break; } }
    if (m->boss || m->layout == 3) { int ci, cj; if (pick_cell(3, 12, &ci, &cj)) { float x, z; cell_center(ci, cj, &x, &z); add_pk(x, z, PK_WEAPON, W_SWORD); } }   /* the energy sword waits in the last mission */
    int maxd = 0; for (int j = 0; j < N; j++) for (int i = 0; i < N; i++) if (dmap[j][i] > maxd) maxd = dmap[j][i];
    int ns = g_surv ? 0 : m->soldiers, nh = g_surv ? 0 : m->heavies, nsn = g_surv ? 0 : m->snipers, nsc = g_surv ? 0 : m->scavs, nv = g_surv ? 0 : m->vangs, nb = g_surv ? 0 : m->bersks;
    int total = ns + nh + nsn + nsc + nv + nb, placed = 0, ci, cj;
    int kinds[40], nk = 0; for (int k = 0; k < ns; k++) kinds[nk++] = E_GRUNT; for (int k = 0; k < nh; k++) kinds[nk++] = E_HEAVY; for (int k = 0; k < nsn; k++) kinds[nk++] = E_SNIPER;
    for (int k = 0; k < nsc; k++) kinds[nk++] = E_SCAV; for (int k = 0; k < nv; k++) kinds[nk++] = E_VANG; for (int k = 0; k < nb; k++) kinds[nk++] = E_BERSERK;
    for (int k = nk - 1; k > 0; k--) { int j = rndi(k + 1); int t = kinds[k]; kinds[k] = kinds[j]; kinds[j] = t; }   /* the crews are mixed in among Kane's men, not herded at the back */
    for (int k = 0; k < nk && placed < total; k++)
    {
        int okc = 0; for (int tries = 0; tries < 60; tries++)
        {
            if (!pick_cell(9 + (k * (maxd - 12)) / (nk + 1) / 2, maxd, &ci, &cj)) continue; float x, z; cell_center(ci, cj, &x, &z); int close = 0;
            for (int q = 0; q < nen; q++) { float dx = en[q].x - x, dz = en[q].z - z; if (dx * dx + dz * dz < 4.0f * CELL * CELL * 0.45f) close = 1; }
            if (close) continue; okc = 1; break;
        }
        if (okc) { spawn_enemy(kinds[k], ci, cj); placed++; }
    }
    if (m->boss && !g_surv) { fillr(N - 6, N - 6, 5, 5, T_FLOOR); spawn_enemy(E_KANE, N - 5, N - 5); en[nen - 1].st = ES_IDLE; }
    if (m->need_intel && !g_surv)
    {
        /* the briefcase must always land on a reachable floor cell, or the mission is unwinnable (it used to fall back
         * to the map centre, which can be inside a wall) */
        int best = -1, bi = N / 2, bj = N / 2;
        for (int j = 1; j < N - 1; j++) for (int i = 1; i < N - 1; i++) if (map[j][i] == T_FLOOR && dmap[j][i] > best && dmap[j][i] >= maxd - 8) { best = dmap[j][i]; bi = i; bj = j; }
        if (best < 0) for (int j = 1; j < N - 1; j++) for (int i = 1; i < N - 1; i++) if (map[j][i] == T_FLOOR && dmap[j][i] > best) { best = dmap[j][i]; bi = i; bj = j; }
        float x, z; cell_center(bi, bj, &x, &z); add_pk(x, z, PK_INTEL, 0);
    }
    for (int k = 0; k < 6; k++) if (pick_cell(5, maxd, &ci, &cj)) { float x, z; cell_center(ci, cj, &x, &z); add_pk(x, z, k < 3 ? PK_HEALTH : k < 5 ? PK_AMMO : PK_GREN, 0); }
}

/* ================= game logic ================= */
static int count_alive(void) { int n = 0; for (int i = 0; i < nen; i++) if (en[i].st != ES_DEAD) n++; return n; }
static void hurt_player(int dmg)
{
    if (g_god || p_dead || dmg <= 0 || p_inv > 0) return;
    if (p_block) { dmg /= BLOCK_CUT; if (dmg < 1) dmg = 1; }        /* C-down guards: Tekken-style chip damage */
    p_shdelay = DIFFS[g_diff].shdelay; p_hurt = 16; h_blip(150, 1);
    if (p_sh > 0) { int a = dmg < p_sh ? dmg : p_sh; p_sh -= a; dmg -= a; if (p_sh == 0) { p_shpop = SHIELD_POP_TICKS; sparks(p_x, 1.3f, p_z, 12, 6, 22, 31); h_blip(80, 1); pop("SHIELD DOWN", 1); } }
    p_hp -= dmg; if (p_hp <= 0) { p_hp = 0; p_dead = 1; }
    else if (p_hp < 35 && !g_lowhp) { g_lowhp = 1; say(RADIO[3], 1); }
}
static void hurt_ally(Al *a, int dmg)
{
    if (a->st == 2) return; a->hp -= dmg;
    if (a->hp <= 0) { a->hp = 0; a->st = 2; a->t = 0; a->rev = 0; if (!g_ruizdown) { g_ruizdown = 1; say(RADIO[4], 2); } }
}
static void drop_loot(En *e)
{
    int r = rndi(100);
    if (e->type == E_KANE) return;
    if ((e->type == E_SCAV || e->type == E_VANG) && r < 30) { add_pk(e->x, e->z, PK_GREN, 1); return; }   /* the crews carry plasma grenades */
    if (r < 28) add_pk(e->x, e->z, PK_AMMO, 0); else if (r < 46) add_pk(e->x, e->z, PK_HEALTH, 0); else if (r < 54) add_pk(e->x, e->z, PK_GREN, 0);
}
static void kill_enemy(En *e)
{
    e->hp = 0; e->st = ES_DEAD; e->t = 0; e->tele = 0; p_kills++; p_score += (int)((e->type == E_KANE ? 2000 : e->type == E_BERSERK ? 300 : e->type == E_VANG ? 250 : e->type == E_HEAVY ? 200 : e->type == E_SNIPER ? 250 : e->type == E_SCAV ? 80 : 100) * DIFFS[g_diff].score);
    sparks(e->x, 1.0f, e->z, 8, 20, 2, 2); drop_loot(e); h_blip(120, 1);
    /* the kill feed, top right, like every modern shooter */
    g_feedn = (g_feedn + 1) & 1; snprintf(g_feed[g_feedn], sizeof g_feed[g_feedn], "YOU  %s", ETYPES[e->type].name); g_feedT[g_feedn] = 220;
    if (!g_firstkill) { g_firstkill = 1; say(RADIO[0], 2); }
    /* Halo 2: when a leader falls the small ones lose their nerve and run */
    if (e->type == E_VANG || e->type == E_BERSERK || e->type == E_KANE)
        for (int i = 0; i < nen; i++) { En *o = &en[i]; if (o->st == ES_DEAD || !ETYPES[o->type].panic) continue; float dx = o->x - e->x, dz = o->z - e->z; if (dx * dx + dz * dz < 16.0f * 16.0f) { o->flee = 260; if (o->st == ES_IDLE) o->st = ES_ALERT; } }
}
static void hit_enemy(En *e, float dmg, int stun, int launch, float kx, float kz)
{
    if (e->st == ES_DEAD) return; const EType *ET = &ETYPES[e->type]; e->shrec = 150;
    if (e->sh > 0.0f)
    {
        /* an energy shield soaks the blow first: it flares blue, and only when it pops can he be staggered */
        float a = dmg < e->sh ? dmg : e->sh; e->sh -= a; dmg -= a; e->flash = 4; snd_hit(); sparks(e->x, 1.4f, e->z, 2, 6, 20, 31);
        if (e->sh <= 0.0f) { e->sh = 0; sparks(e->x, 1.4f, e->z, 9, 8, 24, 31); h_blip(90, 1); }
        if (e->st == ES_IDLE) e->st = ES_ALERT;
        if (e->dodgecd == 0 && e->st == ES_ALERT && (rnd() & 3) == 0)   /* he rolls out of the line of fire */
        { float dx = p_x - e->x, dz = p_z - e->z, d = f_sqrt(dx * dx + dz * dz) + 0.01f, sd = (rnd() & 1) ? 1.0f : -1.0f; e->kx += -dz / d * 0.17f * sd; e->kz += dx / d * 0.17f * sd; e->dodgecd = 80; }
        if (dmg <= 0.0f) return;
        stun = 0; launch = 0;
    }
    e->hp -= dmg; e->flash = 6; snd_hit(); sparks(e->x, 1.2f, e->z, 3, 24, 4, 4);
    if (ET->panic && e->flee == 0 && e->hp > 0 && e->hp <= ET->hp * DIFFS[g_diff].ehp * 0.5f) e->flee = 200;
    if (ET->melee && e->hp < ET->hp * DIFFS[g_diff].ehp * 0.4f) e->enr = 1;
    if (e->st == ES_IDLE) e->st = ES_ALERT;
    if (e->hp <= 0) { kill_enemy(e); e->kx = kx * 2.0f; e->kz = kz * 2.0f; return; }
    e->kx += kx; e->kz += kz;
    if (e->type == E_KANE) stun = stun / 3;
    if (launch) { e->st = ES_AIR; e->vy = 0.13f; e->t = 0; }        /* a launcher puts him up where a juggle can reach him */
    else if (stun) { e->st = ES_DOWN; e->t = stun; }
}
static void noise_alert(float x, float z, float r)
{ for (int i = 0; i < nen; i++) if (en[i].st == ES_IDLE) { float dx = en[i].x - x, dz = en[i].z - z; if (dx * dx + dz * dz < r * r) en[i].st = ES_ALERT; } }
/* one blast, shared by grenades, rockets, plasma and the needler's supercombine */
static void blast(float x, float z, int own, float dmg, float radius)
{
    for (int i = 0; i < 22; i++) add_pt(x, 0.5f, z, (rndf() - 0.5f) * 0.25f, rndf() * 0.2f, (rndf() - 0.5f) * 0.25f, 22 + rndi(16), 31, 12 + rndi(14), 2, 0.12f + rndf() * 0.1f);
    for (int i = 0; i < 10; i++) add_pt(x, 0.3f, z, (rndf() - 0.5f) * 0.12f, rndf() * 0.14f, (rndf() - 0.5f) * 0.12f, 36, 8, 8, 8, 0.2f);
    h_shot(1); p_kick += 0.5f;
    for (int i = 0; i < nen; i++) { En *e = &en[i]; if (e->st == ES_DEAD) continue; float dx = e->x - x, dz = e->z - z, d = f_sqrt(dx * dx + dz * dz);
        if (d < radius) { float k = 1.0f - d / radius; float nx = d > 0.01f ? dx / d : 0, nz = d > 0.01f ? dz / d : 0; hit_enemy(e, dmg * k * (own ? 0.2f : 1.0f), 0, k > 0.4f, nx * 0.12f, nz * 0.12f); } }
    float dx = p_x - x, dz = p_z - z, d = f_sqrt(dx * dx + dz * dz); if (d < radius) hurt_player((int)(dmg * (1.0f - d / radius) * (own ? 1.0f : 0.5f)));
    for (int k = 0; k < 2; k++) { dx = al[k].x - x; dz = al[k].z - z; d = f_sqrt(dx * dx + dz * dz); if (d < radius) hurt_ally(&al[k], (int)(dmg * (1.0f - d / radius))); }
}
static void explode(float x, float z, int own) { blast(x, z, own, GRENADE_DMG, GRENADE_RADIUS); }
static void throw_grenade(float x, float z, float yaw, float power, int own, float vyy, int kind)
{
    for (int i = 0; i < 8; i++) if (gr[i].t <= 0) { gr[i].x = x; gr[i].y = 1.5f; gr[i].z = z; gr[i].vx = f_sin(yaw) * power; gr[i].vz = f_cos(yaw) * power; gr[i].vy = vyy; gr[i].t = kind ? 150 : 80; gr[i].own = own; gr[i].kind = kind; gr[i].stuck = -1; return; }
}
static void nav_dir(float x, float z, float *dx, float *dz)    /* walk along the flow field that leads to the player */
{
    int ci = (int)(x / CELL), cj = (int)(z / CELL); *dx = p_x - x; *dz = p_z - z;
    if (ci < 0 || cj < 0 || ci >= N || cj >= N || pmap[cj][ci] <= 0) return;
    int best = pmap[cj][ci], bi = ci, bj = cj; static const int ox[8] = { 1, -1, 0, 0, 1, 1, -1, -1 }, oz[8] = { 0, 0, 1, -1, 1, -1, 1, -1 };
    for (int k = 0; k < 8; k++) { int ni = ci + ox[k], nj = cj + oz[k]; if (solid_cell(ni, nj) || pmap[nj][ni] < 0) continue; if (k >= 4 && (solid_cell(ci + ox[k], cj) || solid_cell(ci, cj + oz[k]))) continue; if (pmap[nj][ni] < best) { best = pmap[nj][ni]; bi = ni; bj = nj; } }
    if (bi == ci && bj == cj) return; float cx, cz; cell_center(bi, bj, &cx, &cz); *dx = cx - x; *dz = cz - z;
}
static void walk_to(float *x, float *z, float dx, float dz, float speed, float *yaw, float *ph, float *walk)
{
    float d = f_sqrt(dx * dx + dz * dz); if (d < 0.001f) return; dx /= d; dz /= d; float ty = f_atan2(dx, dz); *yaw += f_clamp(f_wrap(ty - *yaw), -0.12f, 0.12f);
    float ox = *x, oz = *z; move_circle(x, z, dx * speed, dz * speed, 0.4f); float mv = f_sqrt((*x - ox) * (*x - ox) + (*z - oz) * (*z - oz)); *ph += mv * 5.0f; *walk = f_min(1.0f, *walk + 0.1f);
}
static void enemy_fire(En *e, float tx, float tz, int tgt)
{
    const EType *T = &ETYPES[e->type]; float dx = tx - e->x, dz = tz - e->z, d = f_sqrt(dx * dx + dz * dz); if (d < 0.1f) return;
    V3 mz = v3(e->x + f_sin(e->yaw) * 0.7f, 1.3f * T->scale, e->z + f_cos(e->yaw) * 0.7f); e->pose = 4; h_shot(0);
    for (int i = 0; i < 2; i++) add_pt(mz.x + (fx_rnd() - 0.5f) * 0.1f, mz.y, mz.z + (fx_rnd() - 0.5f) * 0.1f, 0, 0.012f, 0, 10 + fx_rndi(6), 18, 17, 15, 0.03f);   /* his muzzle smoke */
    for (int p = 0; p < T->pellets; p++)
    {
        float chance = T->acc * DIFFS[g_diff].eacc * (1.0f - 0.45f * d / T->range) * (tgt == 0 && (p_slide > 0 || p_y > 0.3f) ? 0.4f : tgt == 0 && p_sprint > 0 ? 0.55f : 1.0f); int hit = rndf() < chance;
        int pl = T->panic || T->shield, dm = (int)(T->dmg * DIFFS[g_diff].edmg + 0.5f); if (dm < 1) dm = 1;
        if (hit) { add_tracer(mz, v3(tx, 1.2f, tz), pl ? 8 : 31, pl ? 22 : 26, pl ? 31 : 8, 3); if (tgt == 0) hurt_player(dm); else if (tgt > 0) hurt_ally(&al[tgt - 1], dm); sparks(tx, 1.2f, tz, 2, 28, 24, 8); }
        else add_tracer(mz, v3(tx + (rndf() - 0.5f) * 3, 0.8f + rndf(), tz + (rndf() - 0.5f) * 3), 31, 26, 8, 3);
    }
}
static void enemy_update(En *e, int idx)
{
    const EType *T = &ETYPES[e->type];
    if (e->flash > 0) e->flash--; if (e->cd > 0) e->cd--; if (e->pose > 0) e->pose--; if (e->dodgecd > 0) e->dodgecd--;
    if (T->shield && e->st != ES_DEAD && e->sh < T->shield * DIFFS[g_diff].ehp) { if (e->shrec > 0) e->shrec--; else e->sh += 0.12f; }   /* the shield refills when he is left alone */
    if (e->kx != 0 || e->kz != 0) { move_circle(&e->x, &e->z, e->kx, e->kz, 0.4f); e->kx *= 0.84f; e->kz *= 0.84f; if (f_abs(e->kx) < 0.002f) e->kx = 0; if (f_abs(e->kz) < 0.002f) e->kz = 0; }
    if (e->st == ES_DEAD) { e->t++; e->fall = f_min(1.45f, e->fall + 0.12f); return; }
    if (e->st == ES_AIR) { e->y += e->vy; e->vy -= 0.008f; e->fall = f_min(1.2f, e->fall + 0.08f); if (e->y <= 0) { e->y = 0; e->st = ES_DOWN; e->t = 50; } return; }   /* he hangs where the juggle can reach him */
    if (e->st == ES_DOWN) { e->fall = f_min(1.45f, e->fall + 0.14f); if (--e->t <= 0) e->st = ES_ALERT; return; }
    e->fall = f_max(0, e->fall - 0.12f); e->walk = f_max(0, e->walk - 0.06f);
    /* choose a target: the player or a squad mate that is in sight */
    if (((g_ticks + idx) % 6) == 0 || e->tgt < -1)
    {
        float bd = 1e9f; int bt = -1; float sight = e->st == ES_ALERT ? T->range * 1.25f : 14.0f;
        { float dx = p_x - e->x, dz = p_z - e->z, d = f_sqrt(dx * dx + dz * dz); int fov = e->st == ES_ALERT || f_abs(f_wrap(f_atan2(dx, dz) - e->yaw)) < 1.3f || d < 4.5f;
          if (!p_dead && d < sight && fov && los(e->x, e->z, p_x, p_z)) { bd = d; bt = 0; } }
        for (int k = 0; k < 2; k++) if (al[k].st != 2) { float dx = al[k].x - e->x, dz = al[k].z - e->z, d = f_sqrt(dx * dx + dz * dz); if (d < bd && d < sight && los(e->x, e->z, al[k].x, al[k].z)) { bd = d; bt = k + 1; } }
        e->tgt = bt;
    }
    if (e->tgt >= 0 && e->st == ES_IDLE) { e->st = ES_ALERT; e->seen = 0; if (e->type == E_KANE && !g_boss_intro) { g_boss_intro = 1; say(RADIO[2], 3); } }
    if (e->st == ES_IDLE) { e->yaw += 0.01f * (((idx * 7 + g_ticks / 90) & 1) ? 1 : -1); return; }
    float tx = p_x, tz = p_z; if (e->tgt == 1 || e->tgt == 2) { tx = al[e->tgt - 1].x; tz = al[e->tgt - 1].z; }
    float spd = T->speed * (e->type == E_KANE && e->hp < T->hp * 0.5f ? 1.5f : 1.0f) * (e->enr ? 1.4f : 1.0f);
    if (e->flee > 0)   /* a scavenger who lost his nerve runs from the player and does not shoot */
    { e->flee--; float fx_ = e->x - p_x, fz_ = e->z - p_z; walk_to(&e->x, &e->z, fx_, fz_, spd * 1.3f, &e->yaw, &e->ph, &e->walk); if (e->flee == 0) e->st = ES_ALERT; return; }
    if (e->tgt >= 0)
    {
        e->seen = 0; float dx = tx - e->x, dz = tz - e->z, d = f_sqrt(dx * dx + dz * dz); float ta = f_atan2(dx, dz); e->yaw += f_clamp(f_wrap(ta - e->yaw), -0.1f, 0.1f);
        int facing = f_abs(f_wrap(ta - e->yaw)) < 0.3f;
        if (T->melee)
        {
            /* Berserker: runs straight at the target, then grabs. The grab is telegraphed; a dodge or a throw break beats it */
            if (e->grab > 0)
            {
                e->grab--; e->yaw = ta;
                if (e->grab == 0)
                {
                    if (e->tgt == 0) { if (p_inv > 0 || d > 2.4f) { pop("DODGED", 2); } else { hurt_player((int)(GRAB_DMG * DIFFS[g_diff].edmg + 0.5f)); p_kick += 0.6f; float nx_ = dx / (d + 0.01f), nz_ = dz / (d + 0.01f); move_circle(&p_x, &p_z, nx_ * 1.4f, nz_ * 1.4f, P_RADIUS); } }
                    else if (e->tgt > 0) hurt_ally(&al[e->tgt - 1], GRAB_DMG);
                    e->cd = 80;
                }
            }
            else if (d > 1.5f) walk_to(&e->x, &e->z, dx, dz, spd, &e->yaw, &e->ph, &e->walk);
            else if (e->cd <= 0 && facing) { e->grab = GRAB_TICKS; e->pose = GRAB_TICKS; if (e->tgt == 0) pop("GRAB! PRESS 1 OR 2", 3); }
        }
        else if (e->type == E_SNIPER)
        {
            if (e->tele > 0) { e->tele--; add_tracer(v3(e->x, 1.3f, e->z), v3(tx, 1.2f, tz), 31, 2, 2, 1); if (e->tele == 0) { e->cd = T->rate; enemy_fire(e, tx, tz, e->tgt); } }
            else if (e->cd <= 0 && facing && d < T->range) e->tele = 45;
        }
        else
        {
            if (d > T->range * 0.7f) walk_to(&e->x, &e->z, dx, dz, spd, &e->yaw, &e->ph, &e->walk);
            else if (d < 4.5f) walk_to(&e->x, &e->z, -dx, -dz, spd * 0.7f, &e->yaw, &e->ph, &e->walk);
            else { if (--e->strafe < -80 || e->strafe > 80) e->strafe = (rnd() & 1) ? 1 : -1; float sd = e->strafe > 0 ? 1.0f : -1.0f; if (e->strafe == 0) e->strafe = 1; walk_to(&e->x, &e->z, -dz * sd, dx * sd, spd * 0.6f, &e->yaw, &e->ph, &e->walk); e->yaw = ta; }
            if (e->cd <= 0 && facing && d < T->range) { enemy_fire(e, tx, tz, e->tgt); e->cd = T->rate + rndi(10); }
            if (e->type == E_KANE && d > 5.0f && d < 18.0f && (g_ticks % 330) == (idx * 13 % 330)) { throw_grenade(e->x, e->z, ta, f_min(0.2f, d * 0.014f), 1, 0.12f, 0); say("KANE: CATCH THIS, BOY!", 3); }
        }
    }
    else
    {
        float dx, dz; nav_dir(e->x, e->z, &dx, &dz); if (e->type != E_SNIPER) walk_to(&e->x, &e->z, dx, dz, spd * 1.1f, &e->yaw, &e->ph, &e->walk);
        if (++e->seen > 700) { e->st = ES_IDLE; e->seen = 0; }
    }
}
static void ally_update(Al *a, int k)
{
    if (a->cd > 0) a->cd--; if (a->pose > 0) a->pose--; a->walk = f_max(0, a->walk - 0.06f);
    float pdx = p_x - a->x, pdz = p_z - a->z, pd = f_sqrt(pdx * pdx + pdz * pdz);
    if (a->st == 2)
    {
        a->t++; if (pd < 2.0f) a->rev++; else if (a->rev > 0) a->rev--;
        if (a->rev >= SQUAD_REVIVE || a->t > 1500) { a->st = 0; a->hp = 40; a->rev = 0; say(RADIO[5], 2); }
        return;
    }
    int ti = -1; float bd = 18.0f;
    for (int i = 0; i < nen; i++) if (en[i].st != ES_DEAD && en[i].st != ES_AIR) { float dx = en[i].x - a->x, dz = en[i].z - a->z, d = f_sqrt(dx * dx + dz * dz); if (d < bd && los(a->x, a->z, en[i].x, en[i].z)) { bd = d; ti = i; } }
    if (ti >= 0)
    {
        float dx = en[ti].x - a->x, dz = en[ti].z - a->z, ta = f_atan2(dx, dz); a->yaw += f_clamp(f_wrap(ta - a->yaw), -0.15f, 0.15f);
        if (a->cd <= 0 && f_abs(f_wrap(ta - a->yaw)) < 0.25f) { a->cd = 12 + k * 4; a->pose = 4; h_shot(0); V3 mz = v3(a->x + f_sin(a->yaw) * 0.7f, 1.3f, a->z + f_cos(a->yaw) * 0.7f);
            if (rndf() < 0.62f) { hit_enemy(&en[ti], 1.5f, 0, 0, 0, 0); add_tracer(mz, v3(en[ti].x, 1.2f, en[ti].z), 20, 31, 20, 3); } else add_tracer(mz, v3(en[ti].x + (rndf() - 0.5f) * 3, 1.0f, en[ti].z + (rndf() - 0.5f) * 3), 20, 31, 20, 3);
            if (en[ti].st == ES_IDLE) en[ti].st = ES_ALERT; }
    }
    float want = ti >= 0 ? 6.0f : 3.0f; if (pd > 40.0f) { a->x = p_x - 1.0f; a->z = p_z - 1.0f; return; }
    if (pd > want) { float dx, dz; if (los(a->x, a->z, p_x, p_z)) { dx = pdx; dz = pdz; } else nav_dir(a->x, a->z, &dx, &dz); walk_to(&a->x, &a->z, dx, dz, pd > 10 ? 0.085f : 0.052f, &a->yaw, &a->ph, &a->walk); }
    else if (ti < 0 && pd < 2.0f) { walk_to(&a->x, &a->z, -pdx, -pdz, 0.03f, &a->yaw, &a->ph, &a->walk); }
    else if (ti < 0) a->yaw += f_clamp(f_wrap(p_yaw - a->yaw), -0.05f, 0.05f);
}
static void add_casing(float x, float y, float z, float yaw)
{ add_pt(x, y, z, f_cos(yaw) * 0.05f + (rndf() - 0.5f) * 0.02f, 0.075f, -f_sin(yaw) * 0.05f, 38, 24, 19, 5, 0.025f); }
static void spawn_proj(int kind, float speed, const WeaponDef *w)
{
    for (int i = 0; i < MAXPRJ; i++) if (pj[i].t <= 0)
    {
        float yw = p_yaw + (rndf() - 0.5f) * w->spread * 2.0f, dx = f_sin(yw), dz = f_cos(yw);
        pj[i].x = p_x + dx * 0.75f; pj[i].y = 1.32f; pj[i].z = p_z + dz * 0.75f;
        pj[i].vx = dx * speed; pj[i].vz = dz * speed; pj[i].vy = -0.01f;
        pj[i].t = kind == WK_ROCKET ? 220 : 110; pj[i].own = 0; pj[i].kind = kind; pj[i].dmg = (int)w->dmg; pj[i].tgt = -1;
        if (kind == WK_NEEDLE) { pj[i].r = 26; pj[i].g = 10; pj[i].b = 30; }
        else if (kind == WK_PLASMA) { pj[i].r = 8; pj[i].g = 22; pj[i].b = 31; }
        else { pj[i].r = 28; pj[i].g = 22; pj[i].b = 12; }
        return;
    }
}
static void player_fire(void)
{
    const WeaponDef *w = &WEAPONS[p_wep]; p_firecd = w->rate; p_mag[p_wep]--; p_flash = 3; g_shots++; h_shot(w->dmg > 3 ? 1 : 0);
    p_kick += w->dmg > 4 ? 0.25f : 0.07f; p_recoil = RECOIL_TICKS;
    float mx = p_x + f_sin(p_yaw) * 0.7f, mz = p_z + f_cos(p_yaw) * 0.7f;
    add_casing(mx, 1.28f, mz, p_yaw);
    /* the view kicks up and settles back (CoD viewkick); the shot still leaves along the crosshair */
    p_vkick = f_min(RECOIL_VIEW_MAX, p_vkick + RECOIL_VIEW * (w->dmg > 4.0f ? 1.5f : 1.0f));
    /* muzzle smoke and unburnt powder: the little grey puffs that make a shot read in the air */
    for (int i = 0; i < 3; i++) add_pt(mx + (fx_rnd() - 0.5f) * 0.14f, 1.42f, mz + (fx_rnd() - 0.5f) * 0.14f, (fx_rnd() - 0.5f) * 0.02f, 0.012f + fx_rnd() * 0.014f, (fx_rnd() - 0.5f) * 0.02f, 12 + fx_rndi(8), 19, 18, 16, 0.03f + fx_rnd() * 0.025f);
    if (w->heat) { p_heat += w->heat; if (p_heat >= HEAT_MAX) { p_heat = HEAT_MAX; p_over = OVERHEAT_TICKS; say("PLASMA VENTING!", 1); } }
    if (w->kind != WK_BULLET)
    {
        spawn_proj(w->kind, w->kind == WK_ROCKET ? 0.36f : w->kind == WK_PLASMA ? 0.52f : 0.66f, w);
        noise_alert(p_x, p_z, 26.0f); return;
    }
    /* the shot leaves along the aim (the camera forward while a gun is out), so the crosshair is where it goes */
    float aim0 = (p_wep == W_FISTS || p_wep == W_SWORD) ? p_yaw : cam_ys;
    float base = aim0, bestang = p_zoom ? AUTOAIM * 0.5f : AUTOAIM, spread = w->spread * (p_zoom ? 0.35f : 1.0f);
    for (int i = 0; i < nen; i++) { En *e = &en[i]; if (e->st == ES_DEAD) continue; float dx = e->x - p_x, dz = e->z - p_z, d = f_sqrt(dx * dx + dz * dz), a = f_wrap(f_atan2(dx, dz) - aim0);
        if (f_abs(a) < bestang && d < w->range && los(p_x, p_z, e->x, e->z)) { bestang = f_abs(a); base = aim0 + a; } }
    V3 mz_ = v3(mx, 1.4f, mz);
    for (int p = 0; p < w->pellets; p++)
    {
        float yw = base + (rndf() - 0.5f) * 2.0f * spread, dx = f_sin(yw), dz = f_cos(yw), wd = ray_wall(p_x, p_z, dx, dz, w->range), bt = wd; int bi = -1;
        for (int i = 0; i < nen; i++) { En *e = &en[i]; if (e->st == ES_DEAD) continue; float rx = e->x - p_x, rz = e->z - p_z, t = rx * dx + rz * dz; if (t < 0 || t > bt) continue; float perp = f_abs(rx * dz - rz * dx); if (perp < 0.55f * ETYPES[e->type].scale && t < bt) { bt = t; bi = i; } }
        V3 ep = v3(p_x + dx * bt, 1.3f, p_z + dz * bt); add_tracer(mz_, ep, 31, 29, 16, 2);
        if (bi >= 0) { hit_enemy(&en[bi], w->dmg, 0, 0, dx * 0.03f, dz * 0.03f); g_hitmark = 10; if (p_zoom) g_hitmark = 14; }
        else if (bt < w->range) sparks(ep.x, 1.2f, ep.z, 3, 26, 26, 24);
    }
    noise_alert(p_x, p_z, 26.0f);
}
static void player_melee_hits(void)
{
    const MeleeDef *m = &MELEE[p_mk];
    float bonus = 1.0f + COMBO_BONUS * (p_combo > 0 ? p_combo - 1 : 0);
    float mult = (p_wep == W_SWORD ? SWORD_MULT : 1.0f) * (p_rage ? RAGE_MULT : 1.0f);
    float reach = m->reach + (p_wep == W_SWORD ? SWORD_REACH : 0.0f);
    int landed = 0;
    for (int i = 0; i < nen; i++)
    {
        En *e = &en[i]; if (e->st == ES_DEAD) continue; float dx = e->x - p_x, dz = e->z - p_z, d = f_sqrt(dx * dx + dz * dz);
        if (d > reach + 0.3f) continue; if (d > 0.5f && f_abs(f_wrap(f_atan2(dx, dz) - p_yaw)) > m->arc) continue;
        float nx = d > 0.01f ? dx / d : 0, nz = d > 0.01f ? dz / d : 0;
        if (e->st == ES_AIR)
        {
            /* Tekken juggle: each air hit does less damage and keeps them floating */
            float sc = 1.0f; for (int j = 0; j < e->jug; j++) sc *= JUGGLE_SCALE;
            /* Tekken 6 bound: a 2-limb blow deep into a juggle slams him to the floor and bounces him up again, so the string goes on */
            int bound = !e->bound && e->jug >= BOUND_AT && (p_mk == M_STRAIGHT || p_mk == M_UPPER || p_mk == M_ELBOW);
            e->jug++; hit_enemy(e, m->dmg * bonus * mult * sc * (bound ? BOUND_MULT : 1.0f), 0, 0, nx * 0.10f, nz * 0.10f);
            if (e->st != ES_DEAD) { e->st = ES_AIR; e->vy = 0.115f; e->y += 0.05f; if (bound) { e->bound = 1; e->y = 0.1f; e->vy = BOUND_VY; pop("BOUND!", 1); sparks(e->x, 0.3f, e->z, 8, 28, 24, 10); h_shot(1); } }
            landed++; h_shot(0); p_kick += 0.1f;
            continue;
        }
        landed++;
        if (m->parry) { hit_enemy(e, 0.0f, 40, 0, 0, 0); h_shot(0); continue; }   /* the parry opens him up, no damage */
        float dm = m->dmg * bonus * mult; int stn = m->stun, lch = m->launch; const EType *ET = &ETYPES[e->type];
        if (e->pose > 0 || e->grab > 0 || e->tele > 0) { dm *= COUNTER_MULT; pop("COUNTER HIT", 3); }          /* hit in the middle of his own swing */
        if (ET->block > 0.0f && e->st == ES_ALERT && !m->low && f_abs(f_wrap(e->yaw - p_yaw)) > 2.0f && rndf() < ET->block)
        { dm *= 0.25f; stn = 0; lch = 0; pop("BLOCKED", 0); sparks(e->x, 1.2f, e->z, 4, 24, 24, 26); }   /* he guards a frontal blow; a low kick goes under it */
        else if ((lch || stn >= 40 || m->dmg >= 4.5f) && p_mk != M_THROW && ray_wall(e->x, e->z, nx, nz, SPLAT_DIST) < SPLAT_DIST)
        { dm += SPLAT_DMG; stn = SPLAT_STUN; lch = 0; pop("WALL SPLAT", 1); sparks(e->x + nx * 0.6f, 1.3f, e->z + nz * 0.6f, 9, 26, 22, 12); h_shot(1); }
        hit_enemy(e, dm, stn, lch, nx * (p_mk == M_THROW ? 0.28f : 0.1f), nz * (p_mk == M_THROW ? 0.28f : 0.1f));
        if (p_mk == M_THROW && e->sh <= 0.0f) { e->st = ES_AIR; e->vy = 0.1f; }
        if (e->st == ES_AIR) { e->jug = 0; e->bound = 0; }
        h_shot(0); p_kick += 0.12f;
    }
    if (p_wep == W_SWORD) sparks(p_x + f_sin(p_yaw) * 1.3f, 1.3f, p_z + f_cos(p_yaw) * 1.3f, 4, 10, 30, 31);
    if (landed) { g_hits++; g_hitmark = 12; g_combohits = p_combo; g_comboT = 110; }
}

static void player_reload(void)
{
    const WeaponDef *w = &WEAPONS[p_wep]; if (p_wep == W_FISTS || p_reload > 0 || p_mag[p_wep] >= w->mag || p_res[p_wep] <= 0) return; p_reload = w->reload;
    /* the old magazine falls out of the gun and tumbles to the floor while the new one goes in */
    add_pt(p_x + f_sin(p_yaw) * 0.55f, 1.05f, p_z + f_cos(p_yaw) * 0.55f, f_sin(p_yaw) * 0.012f, -0.022f, f_cos(p_yaw) * 0.012f, 42, 10, 10, 12, 0.05f);
    if (++p_dryload % 3 == 0) say(RADIO[6], 0);
}
static void pickup_update(void)
{
    for (int i = 0; i < npk; i++) { Pk *q = &pk[i]; if (!q->on) continue; float dx = q->x - p_x, dz = q->z - p_z; if (dx * dx + dz * dz > 1.3f) continue;
        if (q->kind == PK_WEAPON) { int w = q->arg; if (!(p_own & (1 << w))) { p_own |= 1 << w; p_mag[w] = WEAPONS[w].mag; p_res[w] = WEAPONS[w].reserve; if (p_wep == W_FISTS) { p_wep = w; say(RADIO[8], 0); } else if (ONEHAND[w] && ONEHAND[p_wep] && !p_off) { p_off = w; pop("DUAL WIELD", 1); } } else p_res[w] += WEAPONS[w].mag; h_blip(900, 0); q->on = 0; }
        else if (q->kind == PK_AMMO) { int w = p_wep == W_FISTS ? 0 : p_wep; for (int k = 1; k < W_COUNT; k++) if (p_own & (1 << k)) p_res[k] += WEAPONS[k].mag; (void)w; h_blip(800, 0); q->on = 0; }
        else if (q->kind == PK_HEALTH) { if (p_hp < P_HP) { p_hp = (int)f_min(P_HP, p_hp + 40); h_blip(700, 0); q->on = 0; g_lowhp = 0; } }
        else if (q->kind == PK_GREN) { if (q->arg == 1) { if (p_plas < 4) { p_plas++; h_blip(850, 0); q->on = 0; } } else if (p_gren < 6) { p_gren++; h_blip(850, 0); q->on = 0; } }
        else if (q->kind == PK_INTEL) { p_intel = 1; q->on = 0; say(RADIO[1], 2); h_blip(1200, 0); p_score += 500; }
    }
}
static int g_prevk;
/* the move a command string means, read straight from the table (string-only and air rows are not bindable) */
static int cmd_move(const char *cmd)
{
    for (int i = 0; i < M_COUNT; i++) if (MELEE[i].cmd && !MELEE[i].stringOnly && !MELEE[i].air && !strcmp(MELEE[i].cmd, cmd)) return i;
    return -1;
}
static int near_enemy(float reach)
{
    for (int i = 0; i < nen; i++) { En *e = &en[i]; if (e->st == ES_DEAD) continue; float dx = e->x - p_x, dz = e->z - p_z; if (dx * dx + dz * dz < reach * reach) return 1; }
    return 0;
}
/* ---- the execution ---------------------------------------------------------------------------------------
 * Halo lets you drop a man silently from behind, Call of Duty cuts to a short brutal execution, and Tekken owns the
 * camera. This is all three in one move: the suplex command (1+2) over a man whose back is turned, or over one who
 * is already down, becomes a cinematic finish instead of the suplex. The boss is never executable. */
static int exec_target(void)
{
    int best = -1; float bd = EXEC_RANGE;
    for (int i = 0; i < nen; i++)
    {
        En *e = &en[i]; if (e->st == ES_DEAD || e->type == E_KANE) continue;
        float dx = e->x - p_x, dz = e->z - p_z, d = f_sqrt(dx * dx + dz * dz); if (d > bd) continue;
        float toP = f_atan2(-dx, -dz);                       /* the direction from him to Bmac */
        int behind = f_abs(f_wrap(toP - e->yaw)) > EXEC_BEHIND;
        int down = e->st == ES_DOWN || e->st == ES_AIR;
        if (!behind && !down) continue;
        best = i; bd = d;
    }
    return best;
}
static const char *exec_name(int k)
{
    return k == EXEC_AIR ? "AIR CATCH" : k == EXEC_GROUND ? "GROUND FINISH" : k == EXEC_WALL ? "WALL SLAM" : "EXECUTION";
}
static int exec_bonus(int k)
{
    return k == EXEC_AIR ? EXEC_SCORE_AIR : k == EXEC_GROUND ? EXEC_SCORE_GROUND : k == EXEC_WALL ? EXEC_SCORE_WALL : EXEC_SCORE;
}
/* one impact sound per setup, built from the two square voices and the noise voice: the thud of a body into
 * concrete and the rubble after it, a knee and a stomp into the floor, the long drop into a slam, a sharp snap. */
static void exec_sound(int k)
{
    if (k == EXEC_WALL) { h_shot(1); h_blip(80, 0); h_blip(30, 1); }
    else if (k == EXEC_GROUND) { h_shot(1); h_blip(55, 0); }
    else if (k == EXEC_AIR) { h_shot(1); h_blip(150, 0); h_blip(45, 1); }
    else { h_blip(1000, 0); h_shot(0); }
}
/* which finish this man has earned: airborne first, then already down, then a wall in front of him */
static int exec_kind(int i)
{
    En *e = &en[i];
    if (EXEC_ALLOW_AIR && e->st == ES_AIR) return EXEC_AIR;
    if (EXEC_ALLOW_GROUND && e->st == ES_DOWN) return EXEC_GROUND;
    if (EXEC_ALLOW_WALL)
    {
        float fx = f_sin(e->yaw), fz = f_cos(e->yaw);   /* the way he is facing: Bmac is behind him */
        if (ray_wall(e->x, e->z, fx, fz, EXEC_WALL_DIST) < EXEC_WALL_DIST || hit_walls(e->x + fx * 0.9f, e->z + fz * 0.9f, 0.4f)) return EXEC_WALL;
    }
    return EXEC_STAND;
}
static void start_exec(int i)
{
    En *e = &en[i];
    p_execK = exec_kind(i);                       /* before he is put down, so the setup is not lost */
    p_exec = EXEC_TICKS; p_execT = 0; p_execI = i; p_execYaw = e->yaw;
    p_mt = 0; p_mhit = 0; p_combo = 0; p_cw = 0;
    e->st = ES_DOWN; e->t = EXEC_TICKS + 30; e->tele = 0;
    /* Bmac steps in behind him, so the camera finds the two of them already locked together */
    float bx = e->x - f_sin(e->yaw) * 1.05f, bz = e->z - f_cos(e->yaw) * 1.05f;
    if (!hit_walls(bx, bz, P_RADIUS)) { p_x = bx; p_z = bz; }
    if (p_execK == EXEC_AIR) { e->y = f_max(e->y, 0.9f); e->vy = 0; }
    if (p_execK == EXEC_GROUND) e->fall = 1.45f;
    p_yaw = p_execK == EXEC_GROUND ? f_wrap(e->yaw + 3.14f) : e->yaw; p_walk = 0;
    snprintf(g_banner, sizeof g_banner, "%s", exec_name(p_execK)); g_bannerT = EXEC_TICKS + 40;
    h_blip(150, 1); noise_alert(p_x, p_z, 10.0f);
}
static void exec_update(void)
{
    if (p_execT >= EXEC_TICKS || p_execI < 0 || p_execI >= nen) { p_exec = 0; p_execT = 0; return; }
    En *e = &en[p_execI];
    /* the slow-motion beat: the picture holds on the impact frame while the sparks crawl, then the shot resumes */
    if (p_execHold > 0) { p_execHold--; return; }
    p_execT++;
    if (e->st != ES_DEAD)
    {
        /* each setup runs its own little piece of business before the blow */
        if (p_execK == EXEC_AIR) { e->st = ES_AIR; if (p_execT < EXEC_TICKS / 2) { e->y = f_max(e->y, 0.55f + 0.35f * ((float)p_execT / (EXEC_TICKS / 2))); e->vy = 0; e->fall = 0.75f; } }
        else if (p_execK == EXEC_GROUND) { e->st = ES_DOWN; e->fall = 1.45f; p_yaw = f_wrap(p_yaw + f_wrap(e->yaw + 3.14f - p_yaw) * 0.2f); }
        else p_yaw = f_wrap(p_yaw + f_wrap(e->yaw - p_yaw) * 0.25f);
        if (p_execT == EXEC_TICKS / 2)
        {
            /* the blow lands: sword or fists, it is a finish either way */
            float mult = p_wep == W_SWORD ? SWORD_MULT : 1.0f;
            if (p_execK == EXEC_AIR) { e->y = 0; e->vy = 0; e->st = ES_DOWN; e->fall = 1.45f; sparks(e->x, 0.15f, e->z, 16, 22, 5, 5); }
            else if (p_execK == EXEC_WALL) { float fx = f_sin(e->yaw), fz = f_cos(e->yaw); sparks(e->x + fx * 0.7f, 1.1f, e->z + fz * 0.7f, 14, 30, 6, 3); }
            else if (p_execK == EXEC_GROUND) sparks(e->x, 0.35f, e->z, 12, 18, 5, 5);
            sparks(e->x, 1.15f, e->z, 10, 26, 4, 4);
            if (p_wep == W_SWORD) sparks(e->x, 1.3f, e->z, 5, 10, 30, 31);
            hit_enemy(e, 999.0f * mult, 0, 0, 0, 0); p_score += exec_bonus(p_execK); g_hitmark = 14;
            exec_sound(p_execK); p_execHold = EXEC_SLOW; g_slowmo = EXEC_SLOW;
        }
    }
}
/* the nearest man inside the aim cone, in sight: what the body turns onto and the shot bends to */
static int aim_enemy(float cone, float range)
{
    int best = -1; float ba = cone;
    for (int i = 0; i < nen; i++)
    {
        En *e = &en[i]; if (e->st == ES_DEAD) continue;
        float dx = e->x - p_x, dz = e->z - p_z, d = f_sqrt(dx * dx + dz * dz), a = f_abs(f_wrap(f_atan2(dx, dz) - cam_ys));
        if (d < 1.2f || d > range) continue;
        if (a < ba && los(p_x, p_z, e->x, e->z)) { ba = a; best = i; }
    }
    return best;
}
static void player_update(unsigned kd, unsigned kh, int sx, int sy)
{
    const WeaponDef *w = &WEAPONS[p_wep];
    /* ---- LOOK (the right hand): the view turns and tilts. It is the only thing that turns the view. The rate ramps
     * up while the control is held (CoD aim acceleration), so a tap is a careful aim and a hold is a fast turn; the
     * tilt stops at PITCH_MAX so the picture can never roll over. ---- */
    float lt = (kh & K_LR ? 1.0f : 0) - (kh & K_LL ? 1.0f : 0), lv = (kh & K_LU ? 1.0f : 0) - (kh & K_LD ? 1.0f : 0);
    if (lt || lv) cam_lookacc = f_min(1.0f, cam_lookacc + LOOK_ACCEL); else cam_lookacc = 0.0f;
    float yawrate = lt * (LOOK_YAW_MIN + (LOOK_YAW_MAX - LOOK_YAW_MIN) * cam_lookacc);
    cam_ys = f_wrap(cam_ys + yawrate);
    if (lv) cam_ps += lv * (LOOK_PITCH_MIN + (LOOK_PITCH_MAX - LOOK_PITCH_MIN) * cam_lookacc);
    cam_ps = f_clamp(cam_ps, -PITCH_MAX, PITCH_MAX);
    p_sway += (yawrate * 9.0f - p_sway) * 0.18f;      /* the gun lags the turn, then catches up */
    /* ---- MOVE (the left hand): the stick walks in the frame of the view. Sideways and backwards are slower, and a
     * diagonal is never faster than straight ahead. Walking never turns the view. ---- */
    float mx = (kh & K_RIGHT ? 1.0f : 0) - (kh & K_LEFT ? 1.0f : 0);
    float my = (kh & K_UP ? 1.0f : 0) - (kh & K_DOWN ? 1.0f : 0);
    if (sx || sy) { mx = f_clamp(sx / 80.0f, -1, 1); my = f_clamp(sy / 80.0f, -1, 1); if (f_abs(mx) < 0.12f) mx = 0; if (f_abs(my) < 0.12f) my = 0; }
    float side = (kh & K_SR ? 1.0f : 0) - (kh & K_SL ? 1.0f : 0);   /* C-left/C-right held: the exo dodge, not a strafe */
    if (p_sprintcd > 0) p_sprintcd--; if (p_sprint > 0) { if (--p_sprint == 0) p_sprintcd = SPRINT_COOL; }
    /* ---- the exo rig: dodge, boost jump, slide, slam (Advanced Warfare movement), rage (Tekken 6), warning beeps (Halo) ---- */
    p_rage = (p_hp > 0 && p_hp * 100 <= RAGE_PCT * P_HP); p_fl = floor_h(p_x, p_z);
#define ONGND (p_y <= p_fl + 0.02f)
    if (p_inv > 0) p_inv--; if (p_shpop > 0) p_shpop--; if (g_popT > 0) g_popT--;
    if (ONGND && p_slide == 0 && p_dodge == 0 && p_exo < EXO_MAX) p_exo = f_min((float)EXO_MAX, p_exo + EXO_REGEN);
    if (p_rage && (g_ticks & 3) == 0) add_pt(p_x + (fx_rnd() - 0.5f) * 0.8f, 0.2f + p_y, p_z + (fx_rnd() - 0.5f) * 0.8f, 0, 0.02f, 0, 18, 31, 5, 3, 0.05f);
    if (p_hp > 0 && p_hp < 30 && (g_ticks % 50) == 0) h_blip(260, 0);
    if (kd & K_ABIL)
    {
        if (!ONGND) { /* nothing more to spend in the air */ }
        else if (side != 0 && p_exo >= EXO_DODGE_COST && p_dodge == 0 && p_slide == 0)
        { p_exo -= EXO_DODGE_COST; p_dodge = EXO_DODGE_TICKS; p_inv = EXO_DODGE_INV; p_dodx = f_cos(p_yaw) * side; p_dodz = -f_sin(p_yaw) * side; h_blip(700, 1); for (int k = 0; k < 6; k++) add_pt(p_x, 0.3f + k * 0.25f, p_z, 0, 0.004f, 0, 14, 8, 26, 31, 0.07f); }
        else if (p_sprint > 0 && p_exo >= EXO_JUMP_COST && p_slide == 0 && p_dodge == 0)
        { p_exo -= EXO_JUMP_COST; p_vy = EXO_JUMP_VY; p_y = 0.01f; h_blip(420, 1); for (int k = 0; k < 6; k++) add_pt(p_x, 0.1f, p_z, (fx_rnd() - 0.5f) * 0.05f, 0.02f, (fx_rnd() - 0.5f) * 0.05f, 16, 8, 24, 31, 0.06f); }
        else if (p_sprint == 0 && p_sprintcd == 0) { p_sprint = SPRINT_TICKS; h_blip(500, 1); }
    }
    if ((kd & K_USE) && p_sprint > 0 && ONGND && p_slide == 0 && p_dodge == 0 && p_exo >= EXO_SLIDE_COST)
    { p_exo -= EXO_SLIDE_COST; p_slide = EXO_SLIDE_TICKS; p_slx = f_sin(p_yaw); p_slz = f_cos(p_yaw); p_slhit = 0; h_blip(300, 1); }
    if ((kd & K_USE) && p_y > p_fl + 0.25f && !p_slam && p_exo >= EXO_SLAM_COST) { p_exo -= EXO_SLAM_COST; p_slam = 1; p_vy = -0.30f; h_blip(200, 1); }
    /* a Berserker's grab can be broken with 1 or 2 inside its window */
    if (kd & (K_FIRE | K_KICK))
        for (int i = 0; i < nen; i++) { En *g = &en[i]; if (g->st == ES_DEAD || g->grab <= BREAK_CLOSE || g->grab > GRAB_TICKS - BREAK_OPEN) continue;
            g->grab = 0; g->st = ES_DOWN; g->t = 55; g->cd = 80; g->pose = 0; g->kx += f_sin(p_yaw) * 0.12f; g->kz += f_cos(p_yaw) * 0.12f; pop("THROW BREAK", 2); p_score += 50; sparks(g->x, 1.4f, g->z, 8, 28, 28, 28); h_shot(0); break; }
    int bare = (p_wep == W_FISTS || p_wep == W_SWORD);
    /* guard the Tekken way with the fists out: hold back (stick down). A gun guards and scopes with C-down. */
    p_block = bare ? ((kh & K_DOWN) != 0) : ((kh & K_USE) != 0);
    p_zoom = !bare && ((kh & K_USE) != 0) && w->zoom;
    if (p_slide > 0 || !ONGND) { p_block = 0; p_zoom = 0; }
    if (p_block) { g_blockT = 8; if (p_block && !p_zoom) { mx *= 0.4f; my *= 0.4f; } } else if (g_blockT > 0) g_blockT--;
    float sm = (p_sprint > 0 ? SPRINT_MUL : 1.0f) * (p_mt > 0 ? 0.4f : 1.0f) * (p_reload > 0 ? 0.9f : 1.0f) * (p_zoom ? 0.45f : 1.0f) * (p_rage ? 1.08f : 1.0f) * (!ONGND ? EXO_AIR_MUL : 1.0f);
    int armed = (p_wep != W_FISTS && p_wep != W_SWORD);
    /* holding the trigger or the guard key keeps him facing the way the camera looks, so the shot leaves along the
     * crosshair; the cone then turns the body, and bends the shot, onto the nearest man in that direction. */
    if (armed && (p_firecd > 0 || (kh & (K_USE | K_FIRE)))) p_aimt = 16; else if (p_aimt > 0) p_aimt--;
    float mlen = f_sqrt(mx * mx + my * my); if (mlen > 1.0f) { mx /= mlen; my /= mlen; mlen = 1.0f; }
    float cy = cam_ys, csf = f_sin(cy), ccf = f_cos(cy);
    float wyaw = p_yaw;
    if (mlen > 0.02f) wyaw = f_atan2(ccf * mx + csf * my, -csf * mx + ccf * my);   /* stick turned by the camera yaw */
    p_wyaw = wyaw; p_move = mlen;
    /* The body faces the view, always. There is no free torso in a first-person game: the fists, the sword and the gun
     * all point where the camera looks, so a punch or a shot lands on the crosshair. The body no longer chases the
     * walk direction (that is what made him turn while strafing and what pulled the camera to the middle). */
    p_yaw = cam_ys;
    float spd = P_SPEED * sm, fx = f_sin(p_yaw), fz = f_cos(p_yaw), ox = p_x, oz = p_z;
    /* forward and back along the view, sideways across it (CoD: strafe 0.8, back 0.7). The two are added, then the
     * result is clamped to one walk speed, so a diagonal is never faster than walking straight ahead (CoD does the
     * same with its wishspeed clamp; in Halo a diagonal is even a little slower). */
    float fs = my >= 0.0f ? 1.0f : BACK_MUL, ss = STRAFE_MUL;
    float wx2 = mx * ss, wz2 = my * fs, wl = f_sqrt(wx2 * wx2 + wz2 * wz2);
    if (wl > 1.0f) { wx2 /= wl; wz2 /= wl; }
    float vx = (fx * wz2 + ccf * wx2) * spd, vz = (fz * wz2 - csf * wx2) * spd;
    if (p_mt > 0) { float lg = MELEE[p_mk].lunge * (p_wep == W_SWORD ? 2.2f : 1.0f); vx += fx * lg; vz += fz * lg; }
    if (p_slide > 0)
    {
        float k = (float)p_slide / EXO_SLIDE_TICKS; vx = p_slx * EXO_SLIDE_SPEED * (0.35f + 0.65f * k); vz = p_slz * EXO_SLIDE_SPEED * (0.35f + 0.65f * k); p_slide--;
        if ((g_ticks & 3) == 0) add_pt(p_x, 0.08f, p_z, (fx_rnd() - 0.5f) * 0.02f, 0.012f, (fx_rnd() - 0.5f) * 0.02f, 14, 20, 17, 12, 0.07f);
        for (int i = 0; i < nen; i++) { En *e = &en[i]; if (e->st == ES_DEAD || (p_slhit & (1u << i))) continue; float dx = e->x - p_x, dz = e->z - p_z; if (dx * dx + dz * dz < 1.25f * 1.25f) { p_slhit |= 1u << i; hit_enemy(e, 2.5f, 60, 0, p_slx * 0.12f, p_slz * 0.12f); pop("SLIDE TACKLE", 1); h_shot(0); } }
    }
    else if (p_dodge > 0) { vx = p_dodx * EXO_DODGE_SPEED; vz = p_dodz * EXO_DODGE_SPEED; p_dodge--; if ((p_dodge & 1) == 0) add_pt(p_x, 1.0f, p_z, 0, 0, 0, 10, 8, 22, 31, 0.1f); }
    else { p_vx += (vx - p_vx) * P_ACCEL; p_vz += (vz - p_vz) * P_ACCEL; vx = p_vx; vz = p_vz; }   /* soft start and stop */
    if (p_slide > 0 || p_dodge > 0) { p_vx = vx; p_vz = vz; }
    g_hover = p_y > 0.05f ? p_y + 0.2f : 0.0f;
    move_circle(&p_x, &p_z, vx, vz, P_RADIUS);
    g_hover = 0.0f;
    p_fl = floor_h(p_x, p_z);
    if (p_y > p_fl + 0.001f || p_vy > 0.0f || p_fl > 0.0f)
    {
        p_y += p_vy; if (!p_slam) p_vy -= EXO_GRAV;
        if (p_y <= p_fl && p_vy <= 0.0f)         /* lands on the floor, or on top of the crate, sandbag or rubble he came down on */
        {
            p_y = p_fl; p_vy = 0.0f;
            if (p_fl == 0.0f && hit_walls(p_x, p_z, P_RADIUS)) { p_x = p_gx; p_z = p_gz; }          /* squeezed into a wall corner: back to the last floor he stood on */
            if (p_slam)
            {
                p_slam = 0; pop("EXO SLAM", 1); h_shot(1); p_kick += 0.7f; noise_alert(p_x, p_z, 22.0f);
                for (int k = 0; k < 14; k++) { float a = k * 0.4488f; add_pt(p_x + f_sin(a) * 0.5f, 0.1f, p_z + f_cos(a) * 0.5f, f_sin(a) * 0.09f, 0.03f, f_cos(a) * 0.09f, 20, 22, 19, 14, 0.09f); }
                for (int i = 0; i < nen; i++) { En *e = &en[i]; if (e->st == ES_DEAD) continue; float dx = e->x - p_x, dz = e->z - p_z, d = f_sqrt(dx * dx + dz * dz);
                    if (d < EXO_SLAM_RADIUS) { float k = 1.0f - d / EXO_SLAM_RADIUS; hit_enemy(e, EXO_SLAM_DMG * (0.4f + 0.6f * k), 40, k > 0.3f, d > 0.01f ? dx / d * 0.12f : 0, d > 0.01f ? dz / d * 0.12f : 0); } }
            }
        }
    }
    else if (!hit_walls(p_x, p_z, P_RADIUS)) { p_gx = p_x; p_gz = p_z; }
    float mv = f_sqrt((p_x - ox) * (p_x - ox) + (p_z - oz) * (p_z - oz)); p_ph += mv * 5.0f; p_walk = mv > 0.005f ? f_min(1.0f, p_walk + 0.15f) : f_max(0, p_walk - 0.1f);
    if (p_firecd > 0) p_firecd--; if (p_flash > 0) p_flash--; if (p_hurt > 0) p_hurt--; if (p_kick > 0) p_kick = f_max(0, p_kick - 0.04f);
    if (p_recoil > 0) p_recoil--;                                        /* the gun settles back down */
    if (p_vkick > 0) p_vkick = f_max(0.0f, p_vkick - RECOIL_VIEW_RECOVER);   /* the view settles after a shot */
    if (g_hitmark > 0) g_hitmark--; if (g_comboT > 0 && --g_comboT == 0) { g_combohits = 0; }
    if (p_shdelay > 0) { if (--p_shdelay == 0 && p_sh < P_SHIELD) h_blip(500, 1); }   /* the recharge starts with a tone, and ends with a higher one */
    else if (p_sh < P_SHIELD) { p_shf += SHIELD_RATE; while (p_shf >= 1.0f) { p_shf -= 1.0f; if (p_sh < P_SHIELD) p_sh++; } if (p_sh >= P_SHIELD) h_blip(900, 1); }
    /* plasma heats up and vents; energy recharges when the rifle is cool */
    if (p_over > 0) { if (--p_over == 0) p_heat = HEAT_MAX / 3; }
    else if (p_heat > 0 && p_firecd == 0) p_heat -= 2;
    if (p_heat < 0) p_heat = 0;
    if (p_wep == W_PLASMA && p_over == 0 && p_mag[p_wep] < WEAPONS[p_wep].mag && (g_ticks % 3) == 0) p_mag[p_wep]++;
    /* weapon switch */
    if ((kd & K_WEAP) && !(kh & K_GREN)) { if (p_off) { int sw = p_wep; p_wep = p_off; p_off = sw; } else for (int k = 1; k <= W_COUNT; k++) { int n = (p_wep + k) % W_COUNT; if (n == W_FISTS || (p_own & (1 << n))) { p_wep = n; break; } } p_reload = 0; p_firecd = 10; p_burst = 0; h_blip(600, 0); w = &WEAPONS[p_wep]; }
    /* a dry gun (rockets and sniper rounds run out) drops to fists or the next gun that still has ammo */
    if (p_wep != W_FISTS && p_wep != W_SWORD && p_mag[p_wep] == 0 && p_res[p_wep] == 0 && p_reload == 0)
    {
        int next = W_FISTS;
        for (int k = 1; k < W_COUNT; k++) { int n2 = (p_wep + k) % W_COUNT; if (n2 && (p_own & (1 << n2)) && (p_mag[n2] > 0 || p_res[n2] > 0)) { next = n2; break; } }
        p_wep = next; p_firecd = 12; p_burst = 0; w = &WEAPONS[p_wep]; if (next == W_FISTS) say("OUT OF AMMO. USE YOUR FISTS.", 1);
    }
    if (p_off && (p_off == p_wep || !ONEHAND[p_wep] || (p_mag[p_off] == 0 && p_res[p_off] == 0))) p_off = 0;
    /* melee blow in progress */
    if (p_mt > 0) { p_mt--; if (p_mt == MELEE[p_mk].frames / 2 && !p_mhit) { p_mhit = 1; player_melee_hits(); } if (p_mt == 0) p_cw = COMBO_WINDOW; }
    else if (p_cw > 0 && --p_cw == 0) p_combo = 0;
    /* ---- hand-to-hand: the same four-limb book the studio engine plays ----
     * 1 = Z (left punch), 2 = A (right punch), 3 = C-left (left kick), 4 = C-right (right kick);
     * f = C-up and d = C-down while the fists are out; back (stick down) guards. A plain limb inside the combo
     * window takes the next blow of the ten-hit string when the string asks for that limb, 1+2 is the suplex at
     * close range and b+1+3 the parry. The commands come from the move table, so editing a row's cmd moves it. */
    int canstart = (p_mt == 0 || p_mt <= 3) && p_y <= p_fl + 0.1f && p_slide == 0 && p_dodge == 0;
    int p1 = (kd & K_FIRE) != 0, p2 = (kd & K_KICK) != 0, p3 = (kd & K_SL) != 0, p4 = (kd & K_SR) != 0;
    int pre_f = bare && ((kh & K_WEAP) != 0);       /* C-up steps in */
    int pre_d = bare && ((kh & K_USE) != 0);        /* C-down ducks */
    int pre_b = bare && ((kh & K_DOWN) != 0);       /* back, which is also the guard */
    int kind = -1;
    if (canstart && bare && (p1 || p2 || p3 || p4))
    {
        char btn[8], cmd[12]; int n = 0;
        if (p1) btn[n++] = '1';
        if (p2) { if (n) btn[n++] = '+'; btn[n++] = '2'; }
        if (p3) { if (n) btn[n++] = '+'; btn[n++] = '3'; }
        if (p4) { if (n) btn[n++] = '+'; btn[n++] = '4'; }
        btn[n] = 0;
        const char *pre = pre_b ? "b+" : pre_f ? "f+" : pre_d ? "d+" : "";
        if (!pre[0] && p_cw > 0 && p_combo > 0 && !strcmp(btn, MELEE[MELEE[p_mk].next].limb)) kind = MELEE[p_mk].next;
        if (kind < 0) { snprintf(cmd, sizeof cmd, "%s%s", pre, btn); kind = cmd_move(cmd); }
        if (kind < 0) kind = cmd_move(btn);
        if (kind == M_THROW)
        {
            int et = exec_target();                              /* behind a man, or over one who is down: finish him */
            if (et >= 0) { start_exec(et); return; }
            if (!near_enemy(1.7f)) kind = M_JAB;                 /* the suplex needs someone to grab */
        }
    }
    else if (canstart && !bare && !p_off && (kd & K_KICK)) kind = (kh & K_UP) ? M_KNEE : M_ROUND;   /* rifle butt / kick with a gun in hand */
    if (kind >= 0)
    {
        p_mk = kind; p_mt = MELEE[kind].frames; p_mhit = 0;
        p_combo = p_combo >= 99 ? 1 : p_combo + 1;
        p_pose = kind; h_blip(220 + kind * 18, 1);
    }
    /* trigger */
    if (p_wep != W_FISTS && p_wep != W_SWORD)
    {
        if (p_reload > 0) { if (--p_reload == 0) { int need = w->mag - p_mag[p_wep], take = need < p_res[p_wep] ? need : p_res[p_wep]; p_mag[p_wep] += take; p_res[p_wep] -= take; if (p_off) { int n2 = WEAPONS[p_off].mag - p_mag[p_off], t2 = n2 < p_res[p_off] ? n2 : p_res[p_off]; p_mag[p_off] += t2; p_res[p_off] -= t2; } } }
        else if (p_over == 0)
        {
            if (kd & K_RELOAD) player_reload();
            int trig = w->autofire ? (kh & K_FIRE) : (kd & K_FIRE);
            if (p_burst > 0) { if (p_burstcd > 0) p_burstcd--; else if (p_firecd == 0 && p_mag[p_wep] > 0) { player_fire(); p_burst--; p_burstcd = 5; } }
            else if (trig && p_mt == 0 && p_firecd == 0)
            {
                if (p_mag[p_wep] > 0) { player_fire(); if (w->burst > 1) { p_burst = w->burst - 1; p_burstcd = 5; } }
                else player_reload();
            }
        }
    }
    else if (kd & K_RELOAD) { /* nothing to reload on fists or a sword */ }
    /* dual wield: the second one-handed gun fires from A (hold for an automatic one) */
    if (p_off && p_reload == 0 && p_over == 0 && p_mt == 0)
    {
        if (p_firecd2 > 0) p_firecd2--;
        const WeaponDef *w2 = &WEAPONS[p_off]; int t2 = w2->autofire ? (kh & K_KICK) : (kd & K_KICK);
        if (t2 && p_firecd2 == 0 && p_mag[p_off] > 0)
        { int main_w = p_wep, main_cd = p_firecd; p_wep = p_off; player_fire(); p_firecd2 = p_firecd; p_wep = main_w; p_firecd = main_cd; }
        else if (t2 && p_firecd2 == 0 && p_res[p_off] > 0 && p_reload == 0) player_reload();
    }
    if (kd & K_GREN)
    {
        if ((kh & K_WEAP) && p_plas > 0) { p_plas--; throw_grenade(p_x + f_sin(p_yaw) * 0.6f, p_z + f_cos(p_yaw) * 0.6f, p_yaw, 0.26f, 0, 0.09f, 1); h_blip(520, 1); }
        else if (p_gren > 0) { p_gren--; throw_grenade(p_x + f_sin(p_yaw) * 0.6f, p_z + f_cos(p_yaw) * 0.6f, p_yaw, 0.2f, 0, 0.11f, 0); h_blip(400, 1); }
    }
    pickup_update();
}
/* projectiles: rockets fly straight and blast, needler shards home and supercombine, plasma bolts splash */
static void proj_update(void)
{
    for (int i = 0; i < MAXPRJ; i++) if (pj[i].t > 0)
    {
        Prj *q = &pj[i];
        if (q->kind == WK_NEEDLE)
        {
            float bd = 22.0f; int bi = -1;
            for (int k = 0; k < nen; k++) if (en[k].st != ES_DEAD) { float dx = en[k].x - q->x, dz = en[k].z - q->z, d = f_sqrt(dx * dx + dz * dz); if (d < bd) { bd = d; bi = k; } }
            if (bi >= 0) { float sp = f_sqrt(q->vx * q->vx + q->vz * q->vz), dx = en[bi].x - q->x, dz = en[bi].z - q->z, d = f_sqrt(dx * dx + dz * dz); if (d > 0.2f) { q->vx += (dx / d * sp - q->vx) * 0.09f; q->vz += (dz / d * sp - q->vz) * 0.09f; } }
        }
        float nx = q->x + q->vx, nz = q->z + q->vz; int solid = hit_walls(nx, nz, 0.12f);
        q->x = nx; q->z = nz; q->y += q->vy; if (q->kind == WK_ROCKET) q->vy -= 0.0012f; if (q->y < 0.15f) q->y = 0.15f;
        int hit = solid;
        if (!hit) for (int k = 0; k < nen; k++)
        {
            En *e = &en[k]; if (e->st == ES_DEAD) continue; float dx = e->x - q->x, dz = e->z - q->z;
            if (dx * dx + dz * dz < 0.62f * 0.62f)
            {
                hit = 1;
                if (q->kind == WK_NEEDLE) { hit_enemy(e, (float)q->dmg, 0, 0, q->vx * 0.02f, q->vz * 0.02f); e->need++; sparks(e->x, 1.2f, e->z, 3, 26, 10, 30); g_hitmark = 8;
                    if (e->need >= NEEDLE_FUSE && e->st != ES_DEAD) { e->need = 0; blast(e->x, e->z, 0, WEAPONS[W_NEEDLER].splash, WEAPONS[W_NEEDLER].splashr); say("SUPERCOMBINE!", 3); } }
                else if (q->kind == WK_PLASMA) { hit_enemy(e, (float)q->dmg, 0, 0, q->vx * 0.02f, q->vz * 0.02f); blast(q->x, q->z, 0, WEAPONS[W_PLASMA].splash, WEAPONS[W_PLASMA].splashr); g_hitmark = 8; }
                else blast(q->x, q->z, 0, WEAPONS[W_M41].splash, WEAPONS[W_M41].splashr);
                break;
            }
        }
        if (hit) q->t = 0;
        else if (--q->t <= 0) { if (q->kind == WK_ROCKET) blast(q->x, q->z, 0, WEAPONS[W_M41].splash, WEAPONS[W_M41].splashr); }
    }
}
static void effects_update(void)
{
    ash_update();
    /* embers off the fire in the rubble (fx RNG only: cosmetics never move the gameplay RNG) */
    if (g_burnX >= 0 && (g_ticks % 8) == 0)
        add_pt(g_burnX + (fx_rnd() - 0.5f) * 0.5f, 0.95f, g_burnZ + (fx_rnd() - 0.5f) * 0.5f, (fx_rnd() - 0.5f) * 0.006f, 0.012f + fx_rnd() * 0.01f, (fx_rnd() - 0.5f) * 0.006f, 46, 31, 14 + fx_rndi(9), 3, 0.016f + fx_rnd() * 0.012f);
            /* during the slow-motion beat the sparks move at a third of their speed instead of freezing */
        int slow = g_slowmo > 0; if (slow) g_slowmo--;
        if (!slow || (g_ticks % 3) == 0) for (int i = 0; i < 80; i++) if (pt[i].t > 0) { pt[i].x += pt[i].vx; pt[i].y += pt[i].vy; pt[i].z += pt[i].vz; pt[i].vy -= 0.006f; if (pt[i].y < 0.04f) { pt[i].y = 0.04f; pt[i].vy = 0; pt[i].vx *= 0.8f; pt[i].vz *= 0.8f; } pt[i].t--; }
    for (int i = 0; i < 12; i++) if (tr[i].t > 0) tr[i].t--;
    for (int i = 0; i < 8; i++) if (gr[i].t > 0)
    {
        Gr *g = &gr[i];
        if (g->kind == 1 && g->stuck >= 0)        /* stuck to a man: rides with him and burns */
        { if (en[g->stuck].st != ES_DEAD) { g->x = en[g->stuck].x; g->z = en[g->stuck].z; g->y = 1.2f + en[g->stuck].y; } if ((g->t & 3) == 0) add_pt(g->x, g->y, g->z, 0, 0.01f, 0, 10, 6, 22, 31, 0.04f);
          if (--g->t <= 0) { blast(g->x, g->z, g->own, PLASMA_GR_DMG, PLASMA_GR_RADIUS); for (int k = 0; k < 14; k++) add_pt(g->x, 0.6f, g->z, (rndf() - 0.5f) * 0.2f, rndf() * 0.15f, (rndf() - 0.5f) * 0.2f, 24, 6, 18, 31, 0.1f); } continue; }
        if (g->kind == 1 && !g->own) for (int k = 0; k < nen; k++) if (en[k].st != ES_DEAD) { float dx = en[k].x - g->x, dz = en[k].z - g->z; if (dx * dx + dz * dz < 0.7f * 0.7f) { g->stuck = k; g->t = PLASMA_FUSE; break; } }
        if (g->kind == 1 && g->stuck >= 0) continue;
        float nx = g->x + g->vx, nz = g->z + g->vz;
        if (hit_walls(nx, g->z, 0.15f)) g->vx = -g->vx * 0.5f; if (hit_walls(g->x, nz, 0.15f)) g->vz = -g->vz * 0.5f;
        g->x += g->vx; g->z += g->vz; g->y += g->vy; g->vy -= 0.006f; if (g->y < 0.12f) { g->y = 0.12f; g->vy = -g->vy * 0.4f; g->vx *= 0.72f; g->vz *= 0.72f; }
        if (--g->t <= 0) { if (g->kind == 1) blast(g->x, g->z, g->own, PLASMA_GR_DMG, PLASMA_GR_RADIUS); else explode(g->x, g->z, g->own); }
    }
    proj_update();
}

/* ---- checkpoints: entering a new area saves the fight; a retry resumes from it instead of the mission start ---- */
static void cp_save(void)
{
    cp.valid = 1; cp.x = p_x; cp.z = p_z; cp.yaw = p_yaw; cp.exo = p_exo; cp.hp = p_hp; cp.sh = p_sh; cp.own = p_own; cp.wep = p_wep; cp.off = p_off; cp.gren = p_gren; cp.plas = p_plas;
    cp.intel = p_intel; cp.kills = p_kills; cp.score = p_score; cp.area = g_area; memcpy(cp.mag, p_mag, sizeof cp.mag); memcpy(cp.res, p_res, sizeof cp.res);
    cp.nen = nen; memcpy(cp.en, en, sizeof en); cp.npk = npk; memcpy(cp.pk, pk, sizeof pk); memcpy(cp.al, al, sizeof al);
}
static void cp_load(void)
{
    p_x = cp.x; p_z = cp.z; p_yaw = cp.yaw; p_cyaw = p_yaw; p_exo = EXO_MAX; p_hp = cp.hp < 60 ? 60 : cp.hp; p_sh = P_SHIELD; p_own = cp.own; p_wep = cp.wep; p_off = cp.off; p_gren = cp.gren; p_plas = cp.plas;
    p_intel = cp.intel; p_kills = cp.kills; p_score = cp.score; memcpy(p_mag, cp.mag, sizeof p_mag); memcpy(p_res, cp.res, sizeof p_res);
    nen = cp.nen; memcpy(en, cp.en, sizeof en); npk = cp.npk; memcpy(pk, cp.pk, sizeof pk); memcpy(al, cp.al, sizeof al);
    for (int k = 0; k < 2; k++) if (al[k].st == 2) { al[k].st = 0; al[k].hp = 40; al[k].rev = 0; }
    p_dead = 0; p_mt = 0; p_cw = 0; p_combo = 0; p_reload = 0; p_firecd = 0; p_firecd2 = 0; p_burst = 0; p_over = 0; p_heat = 0; p_hurt = 0; p_exec = 0; p_slide = 0; p_dodge = 0; p_inv = 90; p_y = 0; p_vy = 0; p_slam = 0; p_shdelay = 0; p_gx = p_x; p_gz = p_z; g_hover = 0;
    memset(pj, 0, sizeof pj); memset(gr, 0, sizeof gr); memset(tr, 0, sizeof tr); g_slowmo = 0; g_done = 0; g_doneT = 0; g_area = cp.area; g_cpa = cp.area;
    for (int i = 0; i < nen; i++) if (en[i].st != ES_DEAD && en[i].st != ES_IDLE) en[i].st = ES_ALERT;
}
/* ---- survival ("HOLDOUT"): wave after wave on the market map, resupply between waves, best wave saved ---- */
static void wave_spawn(void)
{
    g_wave++; nen = 0; { int k2 = 0; for (int i = 0; i < npk; i++) if (pk[i].on) pk[k2++] = pk[i]; npk = k2; }   /* bodies out, spent pickups out */
    int n = 5 + g_wave * 2; if (n > 22) n = 22;
    for (int k = 0; k < n; k++)
    {
        int t = E_GRUNT, r = rndi(100);
        if (g_wave >= 2 && r < 22) t = E_SCAV; else if (g_wave >= 3 && r < 36) t = E_VANG; else if (g_wave >= 4 && r < 46) t = E_HEAVY; else if (g_wave >= 5 && r < 56) t = E_BERSERK; else if (g_wave >= 6 && r < 62) t = E_SNIPER;
        for (int tries = 0; tries < 80; tries++)
        {
            int ci = 1 + rndi(N - 2), cj = 1 + rndi(N - 2); float x, z; if (map[cj][ci] != T_FLOOR || dmap[cj][ci] < 0) continue; cell_center(ci, cj, &x, &z);
            if ((x - p_x) * (x - p_x) + (z - p_z) * (z - p_z) < 14.0f * 14.0f) continue;
            spawn_enemy(t, ci, cj); en[nen - 1].st = ES_ALERT; break;
        }
    }
    for (int k = 0; k < 4; k++) { int ci, cj; float x, z; if (pick_cell(3, 99, &ci, &cj)) { cell_center(ci, cj, &x, &z); add_pk(x, z, k == 0 ? PK_HEALTH : k == 1 ? PK_AMMO : k == 2 ? PK_GREN : PK_WEAPON, k == 3 ? (W_MA5B + rndi(8)) : 0); } }
    g_waveT = 0; snprintf(g_banner, sizeof g_banner, "WAVE %d", g_wave); g_bannerT = 150; pop(g_banner, 3);
}
static void game_tick(unsigned kd, unsigned kh, int sx, int sy)
{
    g_ticks++; if (g_msgt > 0) g_msgt--; if (g_bannerT > 0) g_bannerT--;
    if (g_feedT[0] > 0) g_feedT[0]--; if (g_feedT[1] > 0) g_feedT[1]--;
    if ((g_ticks % 7) == 0) { float a = rndf() * 6.2831853f, d = 4.0f + rndf() * 14.0f; add_pt(camx + f_sin(a) * d, 0.4f + rndf() * 2.2f, camz + f_cos(a) * d, (rndf() - 0.5f) * 0.01f, 0.004f, (rndf() - 0.5f) * 0.01f, 90, 17, 15, 11, 0.02f + rndf() * 0.015f); }   /* dust motes drifting in the light */
    /* the finish owns the world for its 76 ticks: the camera, the two bodies and the weather, nothing else */
    if (p_exec) { exec_update(); effects_update(); return; }
    if ((g_ticks % 12) == 0) bfs(pmap, (int)(p_x / CELL), (int)(p_z / CELL));
    if (!g_done) player_update(kd, kh, sx, sy);
    for (int i = 0; i < nen; i++) enemy_update(&en[i], i);
    for (int k = 0; k < 2; k++) ally_update(&al[k], k);
    effects_update();
    if (g_surv)
    {
        int alive = count_alive();
        if (g_wave == 0) { if (++g_waveT > 60) wave_spawn(); }
        else if (alive == 0 && !p_dead) { if (g_waveT == 0) { p_score += (int)(150 * g_wave * DIFFS[g_diff].score); say("WAVE CLEARED. RESUPPLY ON THE MAP.", 2); } if (++g_waveT > 240) wave_spawn(); }
        return;
    }
    float t = ((p_x / CELL - 1) + (p_z / CELL - 1)) / (2.0f * (N - 3)); int ar = (int)(t * 4); if (ar > 3) ar = 3; if (ar < 0) ar = 0;
    if (ar != g_area) { g_area = ar; snprintf(g_banner, sizeof g_banner, "AREA %d: %s", ar + 1, MISSIONS[mi_cur].areas[ar]); g_bannerT = 150;
        if (ar > g_cpa && !p_dead) { g_cpa = ar; cp_save(); pop("CHECKPOINT", 2); } }
    const MissionDef *m = &MISSIONS[mi_cur]; int alive = count_alive();
    int obj = (!m->need_kill || alive == 0) && (!m->need_intel || p_intel);
    if (obj && m->need_kill && !g_allkilled) { g_allkilled = 1; say(RADIO[7], 2); }
    obj_active = obj && m->need_exit;
    if (!g_done)
    {
        if (obj && !m->need_exit) { if (++g_doneT > 90) g_done = 1; }
        else if (obj_active) { float dx = exit_x - p_x, dz = exit_z - p_z; if (dx * dx + dz * dz < 2.6f * 2.6f) g_done = 1; }
    }
}

/* ================= rendering ================= */
static const ThemeDef *TH;
static void apply_theme(int mi) { TH = &THEMES[mi]; FOG_R = TH->fog[0]; FOG_G = TH->fog[1]; FOG_B = TH->fog[2]; FOGK = TH->fogk; }
#define COL3(a) (a)[0], (a)[1], (a)[2]
static void wput(int x, int y, u16 c) { if ((unsigned)x < WW && (unsigned)y < WH) wb[y * WW + x] = c; }
static void draw_sky(float yaw, float pitch)
{
    float hy = WH / 2 + FOCW * f_sin(pitch) / f_cos(pitch); int h = (int)hy; if (h < 0) h = 0; if (h > WH) h = WH;
    for (int y = 0; y < h; y++)
    {
        float t = (float)y / (hy > 1 ? hy : 1); t = t * t; int r = (int)(TH->sky0[0] + (TH->sky1[0] - TH->sky0[0]) * t), g = (int)(TH->sky0[1] + (TH->sky1[1] - TH->sky0[1]) * t), b = (int)(TH->sky0[2] + (TH->sky1[2] - TH->sky0[2]) * t);
        u32 c = RGB15(r, g, b); c |= c << 16; u32 *row = (u32 *)(wb + y * WW); for (int x = 0; x < WW / 2; x++) row[x] = c;
    }
    /* the ground below the horizon: one colour per row, fogged by the distance that row sees (the near tiles are drawn over it) */
    for (int y = h; y < WH; y++)
    {
        float dy = y - hy + 0.5f; float d = camy * FOCW / dy; if (d > 200) d = 200; u32 c = shade_col(TH->floorA[0], TH->floorA[1], TH->floorA[2], 1.0f, d); c |= c << 16; u32 *row = (u32 *)(wb + y * WW); for (int x = 0; x < WW / 2; x++) row[x] = c;
    }
    float sa = TH->sunx * 0.02f, rel = f_wrap(sa - yaw);
    if (f_abs(rel) < 1.0f) { int sx = WW / 2 + (int)(FOCW * f_sin(rel) / f_cos(rel)), sy = (int)(hy - TH->suny * 0.22f), R = 6; u16 sc = RGB15(TH->sun[0], TH->sun[1], TH->sun[2]);
        for (int j = -R; j <= R; j++) for (int i = -R; i <= R; i++) if (i * i + j * j <= R * R) wput(sx + i, sy + j, sc); }
    static signed char mtab[1024]; static int mt_ok;   /* PERF: skyline height by angle, built once (3 sin per column was ~2 ms on N64) */
    if (!mt_ok) { mt_ok = 1; for (int k = 0; k < 1024; k++) { float a = k * (6.2831853f / 1024.0f); int v = (int)((0.65f + 0.5f * f_sin(a * 3.0f + 1.0f) + 0.3f * f_sin(a * 7.0f) + 0.15f * f_sin(a * 13.0f)) * 7.0f); mtab[k] = (signed char)(v < 0 ? 0 : v); } }
    u16 mc = RGB15((FOG_R * 2 + TH->sky0[0]) / 3, (FOG_G * 2 + TH->sky0[1]) / 3, (FOG_B * 2 + TH->sky0[2]) / 3);
    for (int x = 0; x < WW; x++)
    {
        float a = f_wrap(yaw + (x - WW / 2) * (1.0f / FOCW)); if (a < 0) a += 6.2831853f; int mh = mtab[((int)(a * (1024.0f / 6.2831853f))) & 1023]; if (mh < 1) continue;
        for (int y = (int)hy - mh; y < (int)hy; y++) wput(x, y, mc);
    }
}
static void draw_ground(void)
{
    const float TS = 8.0f; int ti0 = (int)(camx / TS), tj0 = (int)(camz / TS); if (camx < 0) ti0--; if (camz < 0) tj0--;
    float hl = f_sqrt(Fx * Fx + Fz * Fz) + 0.001f, fx = Fx / hl, fz = Fz / hl;
    g_noz = 1;
    for (int tj = tj0 - 5; tj <= tj0 + 5; tj++) for (int ti = ti0 - 5; ti <= ti0 + 5; ti++)
    {
        float cx = (ti + 0.5f) * TS, cz = (tj + 0.5f) * TS, dx = cx - camx, dz = cz - camz, fw = dx * fx + dz * fz; if (fw < -TS) continue; float d2 = dx * dx + dz * dz; if (d2 > 34 * 34) continue;
        if (f_abs(dx * fz - dz * fx) > fw * 1.0f + TS * 1.6f) continue;
        int hsh = (ti * 31 + tj * 17) & 31;
        const int *c = ((ti + tj) & 1) ? TH->floorB : TH->floorA; u16 col = shade_col(COL3(c), 1.0f, f_sqrt(d2));
        if (hsh == 7) col = shade_col(TH->wallLow[0] / 3, TH->wallLow[1] / 3, TH->wallLow[2] / 3, 1.0f, f_sqrt(d2));   /* a cracked asphalt patch */
        quad3(v3(cx - TS / 2, 0, cz - TS / 2), v3(cx + TS / 2, 0, cz - TS / 2), v3(cx + TS / 2, 0, cz + TS / 2), v3(cx - TS / 2, 0, cz + TS / 2), col);
        /* cheap ground detail, near tiles only: dry scrub tufts, rubble specks and a broken road plate */
        if (d2 < 23.0f * 23.0f)
        {
            if (hsh == 3) { abox(cx + 0.9f, 0.16f, cz - 0.8f, 0.24f, 0.16f, 0.20f, 12, 13, 6); abox(cx - 0.8f, 0.10f, cz + 0.9f, 0.16f, 0.10f, 0.30f, 10, 12, 5); }
            else if (hsh == 12) abox(cx + 1.2f, 0.05f, cz + 1.3f, 0.30f, 0.04f, 0.22f, TH->wall[0] / 3, TH->wall[1] / 3, TH->wall[2] / 3);
            else if (hsh == 21) { g_noz = 1; quad3(v3(cx - 1.5f, 0.02f, cz - 1.3f), v3(cx + 1.7f, 0.03f, cz - 0.9f), v3(cx + 1.3f, 0.02f, cz + 1.6f), v3(cx - 1.7f, 0.03f, cz + 1.2f), RGB15(TH->wallLow[0] / 4, TH->wallLow[1] / 4, TH->wallLow[2] / 4)); g_noz = 0; }
        }
    }
    g_noz = 0;
}
static void wall_face(float x0, float z0, float x1, float z1, float k, float dist)
{
    /* PERF (N64): camera space is linear, so transform only the two base points and offset by the
       camera-space "up" vector; far walls use one flat quad (fog hides the banding). */
    static const float hb[4] = { 0, 1.0f, 1.3f, WALL_H };
    CV A = to_cam(v3(x0, 0, z0)), B = to_cam(v3(x1, 0, z1)); float uy = Uy, uz = Fy;
    if (dist > 26.0f) { CV q[4] = { A, B, B, A }; q[2].y += WALL_H * uy; q[2].z += WALL_H * uz; q[3].y = q[2].y; q[3].z = q[2].z; poly_cam(q, 4, shade_col(COL3(TH->wall), k, dist)); return; }
    for (int b = 0; b < 3; b++)
    {
        const int *c = b == 0 ? TH->wallLow : b == 1 ? TH->accent : TH->wall;
        CV q[4] = { A, B, B, A }; q[0].y += hb[b] * uy; q[0].z += hb[b] * uz; q[1].y += hb[b] * uy; q[1].z += hb[b] * uz;
        q[2].y += hb[b + 1] * uy; q[2].z += hb[b + 1] * uz; q[3].y += hb[b + 1] * uy; q[3].z += hb[b + 1] * uz;
        poly_cam(q, 4, shade_col(COL3(c), k, dist));
    }
}
static int cell_vis(int i, int j, float fx, float fz)
{
    if (i < 0 || j < 0 || i >= N || j >= N) return 0;
    float dx = (i + 0.5f) * CELL - camx, dz = (j + 0.5f) * CELL - camz, fw = dx * fx + dz * fz, d2 = dx * dx + dz * dz;
    return !(d2 > 54 * 54 || fw < -CELL * 1.6f || f_abs(dx * fz - dz * fx) > fw * 0.74f + CELL * 1.7f);
}
#define RUNMAX 4
static void draw_cells(void)
{
    int ci = (int)(camx / CELL), cj = (int)(camz / CELL); float hl = f_sqrt(Fx * Fx + Fz * Fz) + 0.001f, fx = Fx / hl, fz = Fz / hl;
    int jl = cj - 15, jh = cj + 15, il = ci - 15, ih = ci + 15;
    static unsigned char vis[31][31]; static int rlo[31], rhi[31]; /* PERF: visibility evaluated once per frame; per row only the columns inside the view cone are tested */
    memset(vis, 0, sizeof vis);
    for (int j = jl; j <= jh; j++)
    {
        rlo[j - jl] = il; rhi[j - jl] = ih;
        if (j < 0 || j >= N) { rlo[j - jl] = 1; rhi[j - jl] = 0; continue; }
        /* cone: lat = dx*fz - dz*fx, fw = dx*fx + dz*fz; need |lat| <= 0.74*fw + M and fw >= -1.6*CELL; each is linear in dx -> an interval */
        float dz = (j + 0.5f) * CELL - camz, M = CELL * 1.7f, lo = -1e9f, hi = 1e9f, a, b;
        a = fz - 0.74f * fx; b = M + dz * (fx + 0.74f * fz);  if (a > 1e-4f) { if (b / a < hi) hi = b / a; } else if (a < -1e-4f) { if (b / a > lo) lo = b / a; } else if (b < 0) { hi = -1e9f; }
        a = -fz - 0.74f * fx; b = M + dz * (0.74f * fz - fx); if (a > 1e-4f) { if (b / a < hi) hi = b / a; } else if (a < -1e-4f) { if (b / a > lo) lo = b / a; } else if (b < 0) { hi = -1e9f; }
        /* near plane: fw >= -1.6 CELL, i.e. a*dx >= -b with b = 1.6 CELL + dz*fz. This used to subtract dz*fz, which
         * culled every cell left of the camera more than ~5 m ahead as soon as the view was near an axis (walls
         * vanished when facing almost straight north). */
        a = fx; b = CELL * 1.6f + dz * fz;                    if (a > 1e-4f) { if (-b / a > lo) lo = -b / a; } else if (a < -1e-4f) { if (-b / a < hi) hi = -b / a; } else if (b < 0) { hi = -1e9f; }
        int ia = (int)((lo + camx) / CELL) - 1, ib = (int)((hi + camx) / CELL) + 1; if (lo < -1e8f) ia = il; if (hi > 1e8f) ib = ih; if (ia < il) ia = il; if (ib > ih) ib = ih; if (ia < 0) ia = 0; if (ib >= N) ib = N - 1;
        rlo[j - jl] = ia; rhi[j - jl] = ib;
        for (int i = ia; i <= ib; i++) if (map[j][i]) vis[j - jl][i - il] = (unsigned char)cell_vis(i, j, fx, fz);
    }
#define VIS(i, j) vis[(j) - jl][(i) - il]
    /* PERF: wall faces on the same plane are merged into runs (fewer polygons; the N64 FPU pays per polygon). */
    /* pass A: z-facing faces, runs along i */
    for (int j = jl; j <= jh; j++)
    {
        int rn = -1, rs = -1, nn = 0, ns = 0; /* run start cell, count */
        for (int i = rlo[j - jl]; i <= rhi[j - jl] + 1; i++)
        {
            int okn = 0, oks = 0;
            if (i <= rhi[j - jl] && VIS(i, j) && map[j][i] == T_WALL)
            { okn = camz < j * CELL && cell_at(i, j - 1) != T_WALL; oks = camz > (j + 1) * CELL && cell_at(i, j + 1) != T_WALL; }
            if (okn) { if (rn < 0) { rn = i; nn = 0; } nn++; }
            if (rn >= 0 && (!okn || nn >= RUNMAX)) { float xa = rn * CELL, xb = (rn + nn) * CELL, dd = f_sqrt((((xa + xb) * 0.5f) - camx) * (((xa + xb) * 0.5f) - camx) + (j * CELL - camz) * (j * CELL - camz)); wall_face(xa, j * CELL, xb, j * CELL, 1.0f, dd); rn = -1; nn = 0; }
            if (oks) { if (rs < 0) { rs = i; ns = 0; } ns++; }
            if (rs >= 0 && (!oks || ns >= RUNMAX)) { float xa = rs * CELL, xb = (rs + ns) * CELL, zz = (j + 1) * CELL, dd = f_sqrt((((xa + xb) * 0.5f) - camx) * (((xa + xb) * 0.5f) - camx) + (zz - camz) * (zz - camz)); wall_face(xa, zz, xb, zz, 0.8f, dd); rs = -1; ns = 0; }
        }
    }
    /* pass B: x-facing faces, runs along j */
    for (int i = il; i <= ih; i++)
    {
        int rw = -1, re = -1, nw = 0, ne = 0;
        for (int j = jl; j <= jh + 1; j++)
        {
            int okw = 0, oke = 0;
            if (j <= jh && VIS(i, j) && map[j][i] == T_WALL)
            { okw = camx < i * CELL && cell_at(i - 1, j) != T_WALL; oke = camx > (i + 1) * CELL && cell_at(i + 1, j) != T_WALL; }
            if (okw) { if (rw < 0) { rw = j; nw = 0; } nw++; }
            if (rw >= 0 && (!okw || nw >= RUNMAX)) { float za = rw * CELL, zb_ = (rw + nw) * CELL, xx = i * CELL, dd = f_sqrt((xx - camx) * (xx - camx) + (((za + zb_) * 0.5f) - camz) * (((za + zb_) * 0.5f) - camz)); wall_face(xx, za, xx, zb_, 0.72f, dd); rw = -1; nw = 0; }
            if (oke) { if (re < 0) { re = j; ne = 0; } ne++; }
            if (re >= 0 && (!oke || ne >= RUNMAX)) { float za = re * CELL, zb_ = (re + ne) * CELL, xx = (i + 1) * CELL, dd = f_sqrt((xx - camx) * (xx - camx) + (((za + zb_) * 0.5f) - camz) * (((za + zb_) * 0.5f) - camz)); wall_face(xx, za, xx, zb_, 0.88f, dd); re = -1; ne = 0; }
        }
    }
    /* pass C: wall tops (only when the camera is above), crates, sandbags */
    for (int j = jl; j <= jh; j++) for (int i = rlo[j - jl]; i <= rhi[j - jl]; i++)
    {
        if (i < 0 || j < 0 || i >= N || j >= N) continue; int t = map[j][i]; if (!t || !VIS(i, j)) continue;
        float cx = (i + 0.5f) * CELL, cz = (j + 0.5f) * CELL, dx = cx - camx, dz = cz - camz, dist = f_sqrt(dx * dx + dz * dz);
        if (t != T_WALL && dist > 44.0f) continue;
        if (t == T_WALL)
        {
            float x0 = i * CELL, x1 = x0 + CELL, z0 = j * CELL, z1 = z0 + CELL;
            if (camy > WALL_H) quad3(v3(x0, WALL_H, z0), v3(x1, WALL_H, z0), v3(x1, WALL_H, z1), v3(x0, WALL_H, z1), shade_col(COL3(TH->wall), 1.15f, dist));
        }
        else if (t == T_CRATE) { int hsh = (i * 7 + j * 13) & 3; abox(cx, CRATE_H / 2, cz, 1.12f, CRATE_H / 2, 1.12f, COL3(TH->crate));
            if (dist < 15.0f) { abox(cx, CRATE_H + 0.02f, cz, 1.0f, 0.03f, 1.0f, TH->crate[0] / 2 + 1, TH->crate[1] / 2 + 1, TH->crate[2] / 2);
                if (hsh == 0) abox(cx, CRATE_H + 0.45f, cz, 0.65f, 0.45f, 0.65f, TH->crate[0] * 4 / 5, TH->crate[1] * 4 / 5, TH->crate[2] * 4 / 5); } }
        else if (t == T_BURNT)          /* a charred house wall: blackened base, sooty upper wall, black broken top and the
                                           odd ember, so a roofless house reads as a burnt building, not a slab */
        {
            abox(cx, 0.70f, cz, CELL * 0.5f, 0.70f, CELL * 0.5f, COL3(TH->burnt));                                       /* blackened base */
            abox(cx, 1.84f, cz, CELL * 0.48f, 0.44f, CELL * 0.48f, TH->wall[0] + 2, TH->wall[1] + 2, TH->wall[2] + 2);     /* sooty stucco, a shade over the base */
            if (dist < 26.0f)
            {
                abox(cx, 2.30f, cz, CELL * 0.5f, 0.05f, CELL * 0.5f, 3, 3, 3);                                            /* black top */
                if (((i * 5 + j * 3) & 3) == 0) abox(cx, 0.20f, cz, CELL * 0.44f, 0.14f, CELL * 0.44f, TH->ember[0] / 2, TH->ember[1] / 2, TH->ember[2] / 2);
                /* a blown-out window: a dark hole on the face turned to the camera, one burnt cell in eight */
                if (dist < 17.0f && ((i * 7 + j * 5) & 7) == 0)
                {
                    float ox = 0, oz = 0, sw = CELL * 0.44f, sd = CELL * 0.44f;
                    if (camx < i * CELL) { ox = -CELL * 0.5f - 0.012f; sw = 0.024f; }
                    else if (camx > (i + 1) * CELL) { ox = CELL * 0.5f + 0.012f; sw = 0.024f; }
                    else if (camz < j * CELL) { oz = -CELL * 0.5f - 0.012f; sd = 0.024f; }
                    else { oz = CELL * 0.5f + 0.012f; sd = 0.024f; }
                    abox(cx + ox, 1.45f, cz + oz, sw, 0.30f, sd, 4, 4, 5);
                }
            }
        }
        else if (t == T_FORT_A || t == T_FORT_B)   /* a faction barricade: concrete blocks under a sandbag course */
        {
            const int *fc = t == T_FORT_A ? TH->fortA : TH->fortB;
            abox(cx, 1.50f, cz, CELL * 0.5f, 1.50f, CELL * 0.5f, COL3(fc));
            abox(cx, 3.22f, cz, CELL * 0.46f, 0.28f, CELL * 0.46f, COL3(TH->bag));
            if (dist < 20.0f) abox(cx, 3.02f, cz, CELL * 0.5f, 0.05f, CELL * 0.5f, fc[0] * 9 / 10, fc[1] * 9 / 10, fc[2] * 9 / 10);
        }
        else if (t == T_RACK)           /* a server cabinet, vents and status lights still on */
        {
            abox(cx, 0.62f, cz, 0.95f, 0.62f, 0.62f, COL3(TH->rack));
            if (dist < 18.0f) { abox(cx, 1.28f, cz, 0.96f, 0.04f, 0.64f, TH->rack[0] + 2, TH->rack[1] + 2, TH->rack[2] + 2);
                for (int k = 0; k < 3; k++) abox(cx, 0.98f - k * 0.20f, cz + 0.63f, 0.70f, 0.03f, 0.01f, k == 1 ? 2 : 3, k == 1 ? 10 : 12, k == 1 ? 6 : 4); }
        }
        else if (t == T_COOL)           /* a rooftop cooling unit, left running */
        {
            abox(cx, 0.55f, cz, 1.05f, 0.55f, 0.95f, 11, 12, 12);
            abox(cx, 1.14f, cz, 0.82f, 0.06f, 0.72f, 8, 9, 9);
            if (dist < 18.0f) abox(cx, 1.22f, cz, 0.54f, 0.05f, 0.46f, 6, 7, 7);
        }
        else if (t == T_DEBRIS)         /* a collapsed roof / rubble heap */
        {
            abox(cx, 0.16f, cz, 0.92f, 0.16f, 0.84f, TH->burnt[0], TH->burnt[1], TH->burnt[2]);
            if (dist < 18.0f) abox(cx + 0.48f, 0.10f, cz - 0.36f, 0.34f, 0.10f, 0.28f, TH->wall[0] / 2, TH->wall[1] / 2, TH->wall[2] / 2);
        }
        else if (t == T_BAG) { int alongx = (i + j) & 1; float hx = alongx ? 1.35f : 0.7f, hz = alongx ? 0.7f : 1.35f; abox(cx, 0.34f, cz, hx, 0.34f, hz, COL3(TH->bag)); if (dist < 15.0f) abox(cx, 0.72f, cz, hx * 0.8f, 0.14f, hz * 0.8f, TH->bag[0] * 9 / 10, TH->bag[1] * 9 / 10, TH->bag[2] * 9 / 10); }
    }
}
static void shadow(float x, float z, float r)
{
    float d = dist3(x, 0, z); if (d > 40) return; u16 c = shade_col(TH->floorA[0] / 3, TH->floorA[1] / 3, TH->floorA[2] / 3, 1.0f, d);
    quad3(v3(x - r, 0.03f, z), v3(x, 0.03f, z - r), v3(x + r, 0.03f, z), v3(x, 0.03f, z + r), c);
}
/* an operator, not a stack of cubes: tapered limbs, plate carrier with pouches, helmet with goggles, boots and
 * gloves, plus a distinct model for whatever gun is in his hands. mode: 0 hands free, 1 gun low ready, 2 aimed.
 * pose: MELEE kind + 1 (0 none) with progress prog 0..1. gun: a W_ id (0 = fists/nothing).
 * kick 0..1 recoils the in-hand gun after a shot, dip 0..1 drops it for a reload, flinch 0..6 leans a hit body back. */
static void draw_gun(float x, float y, float z, float yaw, float bp, float hx, float hy, float hz, float gp, int gun, int detail);
static int g_offgun;   /* dual wield: the gun held in the left hand, drawn beside the right-hand one (0 = none) */
static void draw_person(float x, float y, float z, float yaw, const int *body, const int *pants, const int *skin, const int *hair, float s, float ph, float walk, int mode, int pose, float prog, float fall, int flash, int detail, int cap, int gun, float kick, float dip, int flinch)
{
    float dist = dist3(x, y + 1.0f, z); if (dist > 62.0f) return;
    int lod = dist > 15.0f;                       /* PERF: far = tapered torso, head and four limbs only */
    int fine = detail && dist < 18.0f * s;        /* PERF: pouches, pads, straps and gun detail up close */
    float sw = f_sin(ph) * 0.9f * walk, aL = -sw * 0.8f, aR = sw * 0.8f, lL = sw, lR = -sw;
    float bob = f_abs(f_sin(ph)) * 0.045f * walk * s, pr = f_sin(prog * PI_F);
    float bp = -fall, oy = y + fall * 0.35f + bob;
    if (mode == 1) { aR = -0.78f; aL = -0.55f; }        /* low ready: both hands on the gun */
    if (mode == 2) { aR = -1.42f; aL = -1.5f; }         /* aimed: arms up, gun at the shoulder */
    if (pose)
    {
        int k = pose - 1;
        if (k == M_JAB) { aL = -1.55f * pr; aR = 0.35f; }
        else if (k == M_STRAIGHT) { aR = -1.65f * pr; aL = 0.12f; }
        else if (k == M_HOOK) { aR = -1.45f * pr; aL = 0.25f; }
        else if (k == M_UPPER) { aR = -2.45f * pr; aL = 0.5f; bp += 0.16f * pr; }
        else if (k == M_ELBOW) { aL = -1.95f * pr; aR = -1.15f * pr; }
        else if (k == M_KNEE) { lR = -1.85f * pr; lL = 0.25f; aL = -0.85f; aR = -0.85f; }
        else if (k == M_ROUND) { lR = -1.5f * pr; lL = 0.2f; aL = -0.4f; aR = -0.2f; }
        else if (k == M_LOW) { lR = -0.85f * pr; }
        else if (k == M_SWEEP) { lR = -1.1f * pr; lL = 0.3f; bp += 0.45f * pr; }
        else if (k == M_THROW) { aL = aR = -1.7f * pr; bp -= 0.25f * pr; }
        else if (k == M_FRONT) { lL = -1.55f * pr; lR = 0.2f; }
        else if (k == M_LAUNCH) { lR = -1.85f * pr; lL = 0.25f; aL = -0.85f; aR = -0.85f; }
        else if (k == M_PARRY) { aL = -1.5f * pr; aR = -1.45f * pr; }
        else if (k == M_FINISH) { aL = aR = -1.9f * pr; lR = -1.2f * pr; bp -= 0.18f * pr; }
    }
    /* a hit shoves him back off his feet for a few frames: the flinch that makes a blow land */
    if (flinch > 0) bp -= 0.022f * (float)(flinch > 6 ? 6 : flinch);
    /* launched or knocked down: the limbs go loose and the body hangs at an angle */
    if (mode == 0 && fall > 0.05f && fall < 1.3f) { aL = -2.1f; aR = 1.8f; lL = 0.8f; lR = -0.55f; }
    int br = body[0], bg = body[1], bb = body[2]; if (flash) { br += 12; bg += 12; bb += 12; if (br > 31) br = 31; if (bg > 31) bg = 31; if (bb > 31) bb = 31; }
    int vr = br * 7 / 10, vg = bg * 7 / 10, vb = bb * 7 / 10;                 /* plate carrier / webbing */
    int dr = 6, dg = 6, db = 7;                                              /* straps, boots, gloves, pads */
    int hr = hair[0], hg = hair[1], hb = hair[2];                            /* helmet colour */
    int lr = br * 9 / 10, lg = bg * 9 / 10, lb = bb * 9 / 10;                /* sleeves, slightly worn */
    Xf X; xf_set(&X, x, oy, z, yaw, bp);

    /* pelvis and belt */
    X.cy = 0.94f * s; tbox(&X, 0.13f * s, 0.145f * s, 0.10f * s, 0.165f * s, 0.112f * s, COL3(pants));
    X.cy = 1.04f * s; tbox(&X, 0.035f * s, 0.17f * s, 0.115f * s, 0.175f * s, 0.118f * s, dr, dg, db);
    /* torso: abdomen then a chest that is wider at the shoulders (narrow waist) */
    X.cy = 1.13f * s; tbox(&X, 0.07f * s, 0.155f * s, 0.10f * s, 0.185f * s, 0.115f * s, lr, lg, lb);
    X.cy = 1.30f * s; tbox(&X, 0.18f * s, 0.19f * s, 0.115f * s, 0.235f * s, 0.13f * s, br, bg, bb);
    if (!lod)
    {
        /* plate carrier shell, front pouches, collar */
        X.cy = 1.28f * s; tbox(&X, 0.135f * s, 0.175f * s, 0.10f * s, 0.215f * s, 0.122f * s, vr, vg, vb);
        if (fine) { X.cy = 1.50f * s; tbox(&X, 0.045f * s, 0.20f * s, 0.10f * s, 0.16f * s, 0.09f * s, vr, vg, vb); }
        if (fine) { for (int i = -1; i <= 1; i++) { X.px = i * 0.085f * s; X.cy = 1.20f * s; X.cz = 0.125f * s; tbox(&X, 0.045f * s, 0.032f * s, 0.018f * s, 0.032f * s, 0.018f * s, dr, dg, db); } X.px = 0; X.cz = 0; }
    }
    /* neck and head */
    X.cy = 1.52f * s; tprism(&X, 0.05f * s, 0.048f * s, 0.044f * s, 0.048f * s, 0.044f * s, COL3(skin));
    X.cy = 1.62f * s; tbox(&X, 0.075f * s, 0.072f * s, 0.072f * s, 0.085f * s, 0.078f * s, COL3(skin));
    if (fine) { X.cy = 1.575f * s; X.cz = 0.022f * s; tbox(&X, 0.032f * s, 0.05f * s, 0.05f * s, 0.068f * s, 0.058f * s, COL3(skin)); X.cz = 0; }
    if (cap)
    {
        /* combat helmet: dome, brim and side rails, and a goggle strip across the eyes */
        X.cy = 1.705f * s; tbox(&X, 0.062f * s, 0.098f * s, 0.098f * s, 0.072f * s, 0.084f * s, hr, hg, hb);
        if (fine) { X.cy = 1.68f * s; X.cz = 0.078f * s; tbox(&X, 0.022f * s, 0.088f * s, 0.035f * s, 0.088f * s, 0.03f * s, hr * 8 / 10, hg * 8 / 10, hb * 8 / 10); X.cz = 0; }
        if (fine) { X.cy = 1.64f * s; X.cz = 0.062f * s; tbox(&X, 0.022f * s, 0.072f * s, 0.012f * s, 0.072f * s, 0.012f * s, 5, 7, 9);
            X.cz = 0.074f * s; tbox(&X, 0.011f * s, 0.064f * s, 0.008f * s, 0.064f * s, 0.008f * s, 6, 24, 28); X.cz = 0;
            X.cy = 1.735f * s; X.cz = -0.04f * s; tbox(&X, 0.022f * s, 0.03f * s, 0.035f * s, 0.03f * s, 0.035f * s, dr, dg, db); X.cz = 0; }
    }
    else if (!lod) { X.cy = 1.70f * s; tbox(&X, 0.045f * s, 0.09f * s, 0.088f * s, 0.08f * s, 0.08f * s, hr, hg, hb); }
    /* legs: thigh, knee pad, shin, boot */
    for (int sg = -1; sg <= 1; sg += 2)
    {
        float lp = sg < 0 ? lL : lR;
        X.px = sg * 0.105f * s; X.py = 0.94f * s; X.pz = 0; X.lpitch = lp; X.cy = -0.21f * s;
        tprism(&X, 0.20f * s, 0.09f * s, 0.086f * s, 0.072f * s, 0.07f * s, COL3(pants));
        if (fine) { X.cy = -0.42f * s; tbox(&X, 0.05f * s, 0.068f * s, 0.062f * s, 0.066f * s, 0.06f * s, dr, dg, db); }
        X.cy = -0.62f * s; tprism(&X, 0.18f * s, 0.07f * s, 0.066f * s, 0.052f * s, 0.05f * s, lr, lg, lb);
        X.cy = -0.82f * s; X.cz = 0.03f * s; tbox(&X, 0.05f * s, 0.055f * s, 0.082f * s, 0.052f * s, 0.07f * s, dr, dg, db); X.cz = 0;
        X.px = 0; X.py = 0; X.lpitch = 0; X.cy = 0;
    }
    /* arms: shoulder pad, upper arm, elbow pad, forearm, glove */
    for (int sg = -1; sg <= 1; sg += 2)
    {
        float ap = sg < 0 ? aL : aR;
        X.px = sg * 0.20f * s; X.py = 1.44f * s; X.pz = 0; X.lpitch = ap; X.cy = -0.15f * s;
        if (fine)
        {
            tprism(&X, 0.15f * s, 0.062f * s, 0.058f * s, 0.05f * s, 0.048f * s, lr, lg, lb);
            X.cy = -0.015f * s; tbox(&X, 0.058f * s, 0.078f * s, 0.07f * s, 0.075f * s, 0.068f * s, vr, vg, vb);
            X.cy = -0.31f * s; tprism(&X, 0.13f * s, 0.05f * s, 0.046f * s, 0.042f * s, 0.04f * s, lr, lg, lb);
            X.cy = -0.27f * s; tbox(&X, 0.038f * s, 0.052f * s, 0.048f * s, 0.05f * s, 0.046f * s, dr, dg, db);
        }
        else
        {
            /* PERF: one tapered arm from shoulder to wrist instead of two segments and two pads */
            X.cy = -0.28f * s; tprism(&X, 0.27f * s, 0.060f * s, 0.056f * s, 0.043f * s, 0.041f * s, lr, lg, lb);
            if (fine) { X.cy = -0.015f * s; tbox(&X, 0.055f * s, 0.072f * s, 0.066f * s, 0.070f * s, 0.064f * s, vr, vg, vb); }
        }
        X.cy = -0.455f * s; tbox(&X, 0.042f * s, 0.046f * s, 0.042f * s, 0.046f * s, 0.042f * s, dr, dg, db);
        X.px = 0; X.py = 0; X.lpitch = 0; X.cy = 0;
    }
    if (gun)
    {
        float gp = mode == 2 ? -1.44f : -0.62f;
        if (pose) gp = -0.95f;
        gp += kick * RECOIL_RISE * 3.0f;                 /* the muzzle climbs, then settles back down */
        gp -= dip * RELOAD_DIP;                          /* the gun drops toward the belt while reloading */
        draw_gun(x, oy - dip * 0.07f * s, z, yaw, bp, 0.20f * s, 1.30f * s - dip * 0.18f * s, 0.17f * s, gp, gun, fine);
        if (g_offgun) draw_gun(x, oy - dip * 0.07f * s, z, yaw, bp, -0.20f * s, 1.30f * s - dip * 0.18f * s, 0.17f * s, gp, g_offgun, fine);
    }
    if (!fall) shadow(x, z, 0.62f * s);
}
/* every gun is its own silhouette, drawn in the hand's frame: local y runs along the barrel (negative = forward) and
 * local z is down, so a magazine is +cz and a scope is -cz. */
static void draw_gun(float x, float y, float z, float yaw, float bp, float hx, float hy, float hz, float gp, int gun, int detail)
{
#define GPART(cx_, cy_, cz_, ax_, ay_, az_, R_, G_, B_) cuboid(x, y, z, yaw, bp, hx, hy, hz, gp, (cx_), (cy_), (cz_), (ax_), (ay_), (az_), R_, G_, B_)
    switch (gun)
    {
    case W_MA5B:
        GPART(0, -0.19f, 0, 0.042f, 0.15f, 0.048f, 9, 11, 9);
        GPART(0, -0.19f, -0.055f, 0.028f, 0.15f, 0.018f, 6, 8, 7);
        GPART(0, -0.41f, 0, 0.018f, 0.10f, 0.018f, 6, 6, 6);
        GPART(0, -0.52f, 0, 0.026f, 0.03f, 0.026f, 4, 4, 4);
        GPART(0, -0.08f, 0.105f, 0.030f, 0.075f, 0.07f, 6, 7, 6);
        GPART(0, 0.05f, 0.012f, 0.038f, 0.055f, 0.05f, 11, 12, 10);
        if (detail) GPART(0, -0.21f, -0.082f, 0.024f, 0.032f, 0.008f, 6, 26, 28);   /* ammo counter */
        if (detail) { GPART(0, -0.10f, -0.012f, 0.034f, 0.075f, 0.012f, 5, 6, 5);      /* carry handle */
            for (int i = 0; i < 3; i++) GPART(0, -0.12f - i * 0.045f, 0.050f, 0.016f, 0.010f, 0.006f, 3, 4, 3);   /* vent slots */ }
        break;
    case W_BR55:
        GPART(0, -0.28f, 0, 0.036f, 0.24f, 0.04f, 8, 9, 8);
        GPART(0, -0.55f, 0, 0.014f, 0.14f, 0.014f, 6, 6, 6);
        GPART(0, -0.20f, -0.075f, 0.022f, 0.07f, 0.022f, 4, 5, 5);                  /* scope */
        GPART(0, -0.13f, -0.075f, 0.012f, 0.012f, 0.012f, 6, 24, 26);               /* lens */
        GPART(0, -0.52f, 0.0f, 0.022f, 0.09f, 0.026f, 7, 8, 7);                     /* burst shroud */
        if (detail) for (int i = 0; i < 3; i++) GPART(0, -0.46f - i * 0.05f, 0.030f, 0.008f, 0.012f, 0.006f, 3, 4, 3);
        GPART(0, -0.08f, 0.09f, 0.026f, 0.055f, 0.055f, 5, 6, 5);
        GPART(0, 0.06f, 0.008f, 0.032f, 0.06f, 0.045f, 10, 11, 9);
        break;
    case W_M6D:
        GPART(0, -0.12f, 0, 0.022f, 0.12f, 0.034f, 9, 10, 9);
        GPART(0, -0.23f, 0, 0.012f, 0.02f, 0.012f, 5, 5, 5);
        GPART(0, 0.02f, 0.085f, 0.022f, 0.05f, 0.06f, 6, 6, 6);
        GPART(0, -0.06f, -0.03f, 0.014f, 0.03f, 0.012f, 5, 6, 5);
        break;
    case W_M90:
        GPART(0, -0.24f, 0, 0.040f, 0.24f, 0.042f, 10, 9, 7);
        GPART(0, -0.30f, 0.062f, 0.028f, 0.17f, 0.028f, 7, 7, 6);                   /* magazine tube */
        GPART(0, -0.36f, 0, 0.032f, 0.06f, 0.032f, 5, 5, 5);
        GPART(0, -0.14f, 0.06f, 0.034f, 0.05f, 0.034f, 6, 6, 5);                    /* pump */
        GPART(0, 0.05f, 0.02f, 0.034f, 0.07f, 0.05f, 9, 8, 7);
        break;
    case W_SRS99:
        GPART(0, -0.34f, 0, 0.030f, 0.30f, 0.034f, 8, 10, 9);
        GPART(0, -0.72f, 0, 0.013f, 0.26f, 0.013f, 5, 5, 5);
        GPART(0, -0.20f, -0.08f, 0.020f, 0.10f, 0.020f, 4, 5, 5);                   /* big scope */
        GPART(0, -0.10f, -0.08f, 0.016f, 0.012f, 0.016f, 6, 24, 26);
        GPART(0, -0.08f, 0.085f, 0.024f, 0.05f, 0.05f, 5, 6, 5);
        GPART(0, 0.08f, 0.01f, 0.030f, 0.07f, 0.042f, 9, 10, 8);
        if (detail) { GPART(0, -0.55f, 0.055f, 0.008f, 0.05f, 0.008f, 4, 4, 4); GPART(0, -0.55f, 0.11f, 0.05f, 0.006f, 0.006f, 4, 4, 4); }
        break;
    case W_M41:
        GPART(0, -0.28f, 0, 0.052f, 0.26f, 0.052f, 9, 12, 8);                       /* the tube */
        GPART(0, -0.56f, 0, 0.044f, 0.06f, 0.044f, 7, 9, 6);                        /* muzzle cone */
        GPART(0, 0.02f, 0, 0.040f, 0.04f, 0.040f, 8, 10, 7);
        GPART(0, -0.12f, 0.075f, 0.026f, 0.045f, 0.045f, 6, 6, 6);                  /* grip */
        GPART(0, -0.30f, -0.068f, 0.016f, 0.04f, 0.014f, 5, 6, 5);                  /* sight */
        if (detail) GPART(0, -0.05f, -0.07f, 0.03f, 0.05f, 0.012f, 8, 10, 7);
        break;
    case W_M7:
        GPART(0, -0.13f, 0, 0.032f, 0.11f, 0.038f, 8, 9, 8);
        GPART(0, -0.30f, 0, 0.014f, 0.09f, 0.014f, 5, 5, 5);
        GPART(0, -0.05f, 0.085f, 0.024f, 0.06f, 0.06f, 6, 6, 6);
        GPART(0, 0.03f, 0.006f, 0.026f, 0.04f, 0.034f, 9, 10, 9);
        break;
    case W_NEEDLER:
        GPART(0, -0.16f, 0, 0.036f, 0.14f, 0.044f, 14, 6, 18);                      /* covenant purple */
        GPART(0, -0.30f, 0, 0.026f, 0.06f, 0.03f, 18, 9, 22);
        GPART(0, -0.02f, 0.07f, 0.022f, 0.05f, 0.05f, 11, 5, 15);
        for (int i = 0; i < 5; i++) GPART(0.02f - (i & 1) * 0.03f, -0.18f - i * 0.038f, -0.055f + i * 0.010f, 0.009f, 0.022f, 0.009f, 24 + (i & 1) * 4, 12, 28 + i);  /* crystal shards */
        break;
    case W_PLASMA:
        GPART(0, -0.18f, 0, 0.040f, 0.15f, 0.048f, 6, 12, 26);                      /* plasma blue */
        GPART(0, -0.34f, 0, 0.024f, 0.05f, 0.028f, 9, 20, 31);
        GPART(0, -0.06f, 0.08f, 0.026f, 0.05f, 0.055f, 5, 9, 20);
        if (detail) { GPART(0, -0.16f, -0.058f, 0.016f, 0.07f, 0.012f, 12, 26, 31); GPART(0, -0.16f, 0.058f, 0.016f, 0.07f, 0.012f, 12, 26, 31); }
        break;
    case W_SWORD:
        GPART(0, -0.04f, 0.02f, 0.026f, 0.07f, 0.026f, 6, 7, 8);                    /* hilt */
        GPART(0, -0.34f, -0.02f, 0.008f, 0.26f, 0.036f, 8, 30, 31);                 /* the blade */
        GPART(0.014f, -0.34f, -0.02f, 0.004f, 0.25f, 0.042f, 14, 31, 31);
        GPART(-0.014f, -0.34f, -0.02f, 0.004f, 0.25f, 0.042f, 14, 31, 31);
        if (detail) GPART(0, -0.09f, -0.02f, 0.036f, 0.010f, 0.056f, 10, 26, 30);   /* plasma guard */
        break;
    default:
        GPART(0, -0.18f, 0, 0.030f, 0.14f, 0.036f, 8, 8, 8);
        break;
    }
#undef GPART
}

static void draw_pickups(void)
{
    for (int i = 0; i < npk; i++) { Pk *q = &pk[i]; if (!q->on) continue; float d = dist3(q->x, 0.5f, q->z); if (d > 40) continue; float bob = f_sin(g_ticks * 0.07f + i) * 0.1f + 0.35f;
        if (q->kind == PK_WEAPON) { int wp = q->arg, wr = 6, wg = 14, wb = 6; if (wp == W_NEEDLER) { wr = 18; wg = 6; wb = 26; } else if (wp == W_PLASMA) { wr = 6; wg = 18; wb = 30; } else if (wp == W_SWORD) { wr = 8; wg = 28; wb = 30; }
            abox(q->x, bob, q->z, 0.45f, 0.14f, 0.2f, wr, wg, wb); abox(q->x, bob + 0.17f, q->z, 0.4f, 0.04f, 0.07f, 9, 9, 10); abox(q->x, bob + 0.17f, q->z + 0.06f, 0.07f, 0.04f, 0.14f, 9, 9, 10); abox(q->x, bob + 1.0f, q->z, 0.03f, 0.7f, 0.03f, wr + 6, wg + 10, wb + 4); }
        else if (q->kind == PK_AMMO) { abox(q->x, bob, q->z, 0.3f, 0.16f, 0.2f, 26, 22, 4); abox(q->x, bob + 0.17f, q->z, 0.2f, 0.02f, 0.12f, 30, 26, 8); abox(q->x, bob + 0.9f, q->z, 0.03f, 0.6f, 0.03f, 31, 28, 6); }
        else if (q->kind == PK_HEALTH) { abox(q->x, bob, q->z, 0.3f, 0.2f, 0.3f, 29, 29, 29); abox(q->x, bob + 0.21f, q->z, 0.2f, 0.02f, 0.06f, 28, 2, 2); abox(q->x, bob + 0.21f, q->z, 0.06f, 0.02f, 0.2f, 28, 2, 2); abox(q->x, bob + 0.9f, q->z, 0.03f, 0.6f, 0.03f, 31, 6, 6); }
        else if (q->kind == PK_GREN) { abox(q->x, bob, q->z, 0.15f, 0.2f, 0.15f, q->arg ? 6 : 7, q->arg ? 16 : 12, q->arg ? 30 : 5); abox(q->x, bob + 0.24f, q->z, 0.05f, 0.05f, 0.05f, 20, 20, 20); abox(q->x, bob + 0.9f, q->z, 0.03f, 0.6f, 0.03f, 20, 31, 6); }
        else { abox(q->x, bob, q->z, 0.38f, 0.22f, 0.26f, 14, 9, 4); abox(q->x, bob + 0.23f, q->z, 0.08f, 0.02f, 0.05f, 31, 26, 6); abox(q->x, bob + 1.4f, q->z, 0.05f, 1.2f, 0.05f, 31, 27, 4); }
    }
}
static void draw_exit(void)
{
    float d = dist3(exit_x, 0, exit_z); if (d > 70) return; int act = obj_active; int pulse = (g_ticks / 8) & 1;
    int r = act ? (pulse ? 6 : 10) : 28, g = act ? (pulse ? 31 : 26) : 4, b = act ? 8 : 4;
    float R = 2.0f; quad3(v3(exit_x - R, 0.04f, exit_z - R), v3(exit_x + R, 0.04f, exit_z - R), v3(exit_x + R, 0.04f, exit_z + R), v3(exit_x - R, 0.04f, exit_z + R), shade_col(r / 2, g / 2, b / 2, 1.0f, d));
    for (int k = 0; k < 4; k++) { float px = exit_x + ((k & 1) ? R : -R), pz = exit_z + ((k & 2) ? R : -R); abox(px, 1.2f, pz, 0.08f, 1.2f, 0.08f, r, g, b); }
    abox(exit_x, 2.8f, exit_z, 0.05f, 2.8f, 0.05f, r, g, b);
    if (act) { float sp = g_ticks * 0.9f, hb = 3.3f + f_sin(g_ticks * 0.05f) * 0.15f; abox(exit_x, hb, exit_z, 1.4f, 0.5f, 0.75f, 8, 12, 8); abox(exit_x - 1.7f, hb + 0.12f, exit_z, 1.2f, 0.12f, 0.12f, 7, 10, 7); abox(exit_x - 0.2f, hb - 0.62f, exit_z + 0.55f, 1.2f, 0.04f, 0.04f, 4, 4, 4); abox(exit_x - 0.2f, hb - 0.62f, exit_z - 0.55f, 1.2f, 0.04f, 0.04f, 4, 4, 4);
        cuboid(exit_x, hb + 0.55f, exit_z, sp * 0.05f, 0, 0, 0, 0, 0, 0, 0, 0, 3.0f, 0.03f, 0.12f, 4, 4, 4); cuboid(exit_x, hb + 0.55f, exit_z, sp * 0.05f + 1.57f, 0, 0, 0, 0, 0, 0, 0, 0, 3.0f, 0.03f, 0.12f, 4, 4, 4); }
}
static void draw_fx(void)
{
    /* drifting ash in the air, some of it still glowing: the weather of a burnt valley */
    for (int i = 0; i < ASH_N; i++) if (ash[i].y > 0.04f) abox(ash[i].x, ash[i].y, ash[i].z, ash[i].s, ash[i].s, ash[i].s, ash[i].r, ash[i].g, ash[i].b);
    for (int i = 0; i < 80; i++) if (pt[i].t > 0) abox(pt[i].x, pt[i].y, pt[i].z, pt[i].s, pt[i].s, pt[i].s, pt[i].r, pt[i].g, pt[i].b);
    for (int i = 0; i < 12; i++) if (tr[i].t > 0)
    {
        V3 a = tr[i].p0, b = tr[i].p1; float dx = b.x - a.x, dy = b.y - a.y, dz = b.z - a.z, len = f_sqrt(dx * dx + dy * dy + dz * dz); if (len < 0.2f) continue;
        float hz = f_sqrt(dx * dx + dz * dz); float yw = f_atan2(dx, dz), pt_ = -f_atan2(dy, hz);
        cuboid(a.x, a.y, a.z, yw, 0, 0, 0, 0, pt_, 0, 0, len * 0.5f, 0.025f, 0.025f, len * 0.5f, tr[i].r, tr[i].g, tr[i].b);
    }
    for (int i = 0; i < 8; i++) if (gr[i].t > 0) { if (gr[i].kind == 1) { abox(gr[i].x, gr[i].y, gr[i].z, 0.13f, 0.13f, 0.13f, 6, 18, 31); abox(gr[i].x, gr[i].y, gr[i].z, 0.08f, 0.08f, 0.08f, (gr[i].t / 4) & 1 ? 31 : 12, 28, 31); } else abox(gr[i].x, gr[i].y, gr[i].z, 0.1f, 0.12f, 0.1f, (gr[i].t / 6) & 1 ? 28 : 6, 8, 4); }
    /* projectiles: a rocket with a flame, a glowing plasma bolt, a purple needler shard */
    for (int i = 0; i < MAXPRJ; i++) if (pj[i].t > 0)
    {
        Prj *q = &pj[i];
        if (q->kind == WK_NEEDLE) { abox(q->x, q->y, q->z, 0.035f, 0.035f, 0.10f, q->r, q->g, q->b); abox(q->x, q->y, q->z, 0.02f, 0.02f, 0.06f, 31, 22, 31); }
        else if (q->kind == WK_PLASMA) { abox(q->x, q->y, q->z, 0.11f, 0.11f, 0.11f, 6, 16, 26); abox(q->x, q->y, q->z, 0.07f, 0.07f, 0.07f, q->r, 26, 31); }
        else { abox(q->x, q->y, q->z, 0.10f, 0.10f, 0.22f, 14, 15, 10); abox(q->x - q->vx * 2.2f, q->y, q->z - q->vz * 2.2f, 0.07f, 0.07f, 0.07f, 31, 22, 8); }
    }
    /* a muzzle flash lights the dust on the floor for a couple of frames: that is the Call of Duty night look */
    if (p_flash > 0 && p_wep != W_FISTS && p_wep != W_SWORD)
    {
        float mx = p_x + f_sin(p_yaw) * 1.1f, mz = p_z + f_cos(p_yaw) * 1.1f, R = 1.1f + p_flash * 0.18f;
        g_noz = 1; quad3(v3(mx - R, 0.05f, mz - R), v3(mx + R, 0.05f, mz - R), v3(mx + R, 0.05f, mz + R), v3(mx - R, 0.05f, mz + R), RGB15(18, 13, 6)); g_noz = 0;
    }
}
static int in_view(float x, float z, float r)
{
    float dx = x - camx, dz = z - camz, hl = f_sqrt(Fx * Fx + Fz * Fz) + 0.001f, fw = (dx * Fx + dz * Fz) / hl; if (fw < -r) return 0; if (dx * dx + dz * dz > 62.0f * 62.0f) return 0;
    return f_abs(dx * Rx + dz * Rz) <= fw * 0.85f + r + 0.5f;
}
/* ---- battlefield dressing: a handful of props in open cells, two smoke columns and a patrolling transport.
 * Every position is a cell hash, so a mission always looks the same; each prop is one or two boxes and is only
 * drawn when the camera can see it, which keeps the software renderer's triangle budget where it was. ---- */
static void draw_props(void)
{
    int made = 0;
    for (int j = 2; j < N - 2 && made < 8; j++)
        for (int i = 2; i < N - 2 && made < 8; i++)
        {
            if (map[j][i] != T_FLOOR) continue;
            int h = (i * 17 + j * 29) % 61;
            if (h != 4 && h != 17 && h != 33 && h != 50) continue;
            float x = (i + 0.5f) * CELL, z = (j + 0.5f) * CELL;
            if (f_abs(x - p_x) + f_abs(z - p_z) < 4.5f) continue;      /* leave the insertion point clear */
            if (!in_view(x, z, 2.2f)) continue;
            if (dist3(x, 0.6f, z) > 34.0f) continue;
            if (h == 4)
            {   /* a sandbag nest, the same bags the map cells draw, stacked with a gap */
                abox(x, 0.22f, z, 1.15f, 0.22f, 0.45f, COL3(TH->bag));
                abox(x + 0.15f, 0.62f, z, 0.9f, 0.18f, 0.4f, TH->bag[0] * 9 / 10, TH->bag[1] * 9 / 10, TH->bag[2] * 9 / 10);
            }
            else if (h == 17)
            {   /* a fuel drum, dented and rusting */
                abox(x, 0.42f, z, 0.30f, 0.42f, 0.30f, 12, 9, 5);
                abox(x, 0.86f, z, 0.26f, 0.05f, 0.26f, 16, 12, 6);
                abox(x + 0.26f, 0.30f, z + 0.12f, 0.06f, 0.28f, 0.06f, 8, 6, 4);
            }
            else if (h == 33)
            {   /* an ammo crate with a stencilled lid */
                abox(x, 0.26f, z, 0.42f, 0.26f, 0.30f, COL3(TH->crate));
                abox(x, 0.55f, z, 0.44f, 0.04f, 0.32f, TH->crate[0] / 2 + 1, TH->crate[1] / 2 + 1, TH->crate[2] / 2);
            }
            else
            {   /* broken wall rubble */
                abox(x, 0.12f, z, 0.35f, 0.12f, 0.30f, TH->wall[0] / 2, TH->wall[1] / 2, TH->wall[2] / 2);
                abox(x + 0.30f, 0.08f, z - 0.20f, 0.16f, 0.08f, 0.14f, TH->wallLow[0] / 2, TH->wallLow[1] / 2, TH->wallLow[2] / 2);
            }
            made++;
        }
    /* ---- showpiece set dressing: a burnt-out car on the street and the telephone pole whose wires came down. Placed
       by the same cell hash as the crates, never at the insertion point, distance- and view-culled. ---- */
    for (int j = 3; j < N - 3; j++)
        for (int i = 3; i < N - 3; i++)
        {
            if (map[j][i] != T_FLOOR) continue;
            int h = (i * 53 + j * 71) % 97; if (h != 5 && h != 26) continue;
            float x = (i + 0.5f) * CELL, z = (j + 0.5f) * CELL;
            if (f_abs(x - p_x) + f_abs(z - p_z) < 5.0f) continue;
            if (!in_view(x, z, 2.6f) || dist3(x, 0.6f, z) > 30.0f) continue;
            if (h == 5)
            {   /* a car that burned where it stopped: hull, cabin, a door hanging open, four flat tyres */
                float ya = ((i + j) & 1) ? 0.35f : -0.4f;
                abox(x, 0.32f, z, 1.05f, 0.22f, 0.52f, 19, 17, 13);
                abox(x - 0.1f, 0.55f, z, 0.62f, 0.18f, 0.46f, 15, 13, 10);
                abox(x - 0.1f, 0.63f, z, 0.5f, 0.12f, 0.4f, 9, 9, 10);
                for (int k = -1; k <= 1; k += 2) for (int m = -1; m <= 1; m += 2) abox(x + k * 0.62f, 0.16f, z + m * 0.44f, 0.16f, 0.16f, 0.12f, 7, 7, 8);
                abox(x - 0.1f + ya * 0.4f, 0.42f, z + 0.46f, 0.4f, 0.24f, 0.03f, 17, 15, 12);
            }
            else
            {   /* a leaning pole with the crossbar on and the wires hanging loose */
                abox(x, 1.9f, z, 0.09f, 1.9f, 0.09f, 12, 10, 8);
                abox(x, 3.42f, z, 0.55f, 0.05f, 0.05f, 12, 10, 8);
                abox(x + 0.4f, 3.2f, z, 0.8f, 0.02f, 0.02f, 6, 6, 7);
                abox(x + 0.82f, 2.6f, z + 0.1f, 0.05f, 1.2f, 0.02f, 6, 6, 7);
            }
            made++;
        }
    /* two columns of smoke: the mission has been burning since before Bmac got here */
    for (int k = 0; k < 2; k++)
    {
        float fx2 = (0.20f + k * 0.60f) * (float)N * CELL, fz = (0.78f - k * 0.56f) * (float)N * CELL;
        if (dist3(fx2, 6.0f, fz) > 60.0f) continue;
        for (int t2 = 0; t2 < 2; t2++)
        {
            float sway = f_sin(g_ticks * 0.012f + k + t2) * 0.5f;
            int g2 = 16 + t2 * 3;
            abox(fx2 + sway, 5.0f + t2 * 2.2f, fz, 0.75f + t2 * 0.5f, 0.95f, 0.75f + t2 * 0.5f, g2, g2, g2 + 1);
        }
    }
    /* the story-mode set pieces, so the ruins read as places and not geometry: a fire still burning in the rubble, the
       coolant units bolted to the data-centre roof, and a faction flag over each fort */
    if (N > 0 && g_burnX >= 0 && dist3(g_burnX, 0.6f, g_burnZ) < 40.0f)
    {
        abox(g_burnX, 0.42f, g_burnZ, 0.30f, 0.42f, 0.30f, 8, 7, 6);                      /* a drum in the ash */
        float fl = 0.85f + 0.15f * f_sin(g_ticks * 0.22f);
        abox(g_burnX, 0.94f + 0.05f * fl, g_burnZ, 0.20f * fl, 0.16f, 0.20f * fl, COL3(TH->ember));
    }
    if (N > 0 && g_dataX >= 0 && dist3(g_dataX, WALL_H, g_dataZ) < 60.0f)
    {
        /* a third smoke column over the burning data centre, so the hall is a place on the horizon from far off */
        for (int t2 = 0; t2 < 2; t2++)
        {
            float sway = f_sin(g_ticks * 0.012f + 1.5f + t2) * 0.5f;
            int g2 = 17 + t2 * 3;
            abox(g_dataX + sway, 5.4f + t2 * 2.2f, g_dataZ, 0.80f + t2 * 0.5f, 0.95f, 0.80f + t2 * 0.5f, g2, g2, g2 + 1);
        }
        /* the roof hardware: a dish tipped at the sky and the AC box next to it */
        abox(g_dataX - 3.0f, 3.55f, g_dataZ + 2.4f, 0.5f, 0.2f, 0.5f, 8, 9, 10);
        abox(g_dataX - 3.0f, 3.68f, g_dataZ + 2.4f, 0.1f, 0.16f, 0.1f, 11, 12, 13);
        abox(g_dataX + 3.4f, 3.55f, g_dataZ - 2.6f, 0.85f, 0.22f, 0.55f, 9, 10, 11);
    }
    if (N > 0) for (int s2 = 0; s2 < 2; s2++)
    {
        float fx2 = s2 ? g_fortBx : g_fortAx, fz2 = s2 ? g_fortBz : g_fortAz;
        if (fx2 < 0 || dist3(fx2, 2.0f, fz2) > 52.0f) continue;
        const int *fc = s2 ? TH->fortB : TH->fortA;
        int fr = fc[0] + 10, fg = fc[1] + 10, fb = fc[2] + 10;
        if (fr > 31) fr = 31; if (fg > 31) fg = 31; if (fb > 31) fb = 31;
        abox(fx2, 1.70f, fz2, 0.06f, 1.70f, 0.06f, 7, 7, 7);
        float wv = 0.55f + 0.14f * f_sin(g_ticks * 0.08f + s2);
        abox(fx2 + (s2 ? -0.48f : 0.48f), 3.02f, fz2, 0.44f, 0.30f, 0.03f + 0.03f * wv, fr, fg, fb);
        /* the fence and painted sign thrown across the gate: what turns a shop into a fort */
        for (int k = -1; k <= 1; k += 2) abox(fx2 + k * 1.7f, 0.8f, fz2, 0.07f, 0.8f, 0.07f, 9, 9, 10);
        abox(fx2, 1.6f, fz2, 3.4f, 0.03f, 0.03f, 9, 9, 10);
        abox(fx2 - 0.6f, 2.45f, fz2 + 0.12f, 1.1f, 0.34f, 0.05f, 24, 12, 6);
        abox(fx2 + 0.9f, 2.6f, fz2 + 0.12f, 0.35f, 0.03f, 0.03f, 8, 8, 9);
    }
    /* a transport chopper on a slow circuit, high enough to read against the sky */
    {
        float ha = g_ticks * 0.0035f, hr = (float)N * CELL * 0.34f;
        float hx = (float)N * CELL * 0.5f + f_cos(ha) * hr, hz = (float)N * CELL * 0.5f + f_sin(ha) * hr, hy = 8.5f;
        if (dist3(hx, hy, hz) < 80.0f)
        {
            abox(hx, hy, hz, 1.15f, 0.5f, 0.55f, 8, 9, 8);              /* cabin */
            abox(hx - 1.7f, hy + 0.1f, hz, 1.0f, 0.11f, 0.11f, 7, 8, 7); /* tail boom */
            abox(hx - 2.6f, hy + 0.45f, hz, 0.05f, 0.35f, 0.12f, 7, 8, 7);
            float ra = g_ticks * 1.7f;                                   /* rotor blur, two crossed blades */
            cuboid(hx, hy + 0.58f, hz, ra, 0, 0, 0, 0, 0, 0, 0, 0, 2.6f, 0.025f, 0.10f, 4, 5, 4);
            cuboid(hx, hy + 0.58f, hz, ra + 1.5707963f, 0, 0, 0, 0, 0, 0, 0, 0, 2.6f, 0.025f, 0.10f, 4, 5, 4);
        }
    }
}
static void draw_chars(void)
{
    for (int i = 0; i < nen; i++) { En *e = &en[i]; const EType *T = &ETYPES[e->type]; if (e->st == ES_DEAD && e->t > 900) continue; if (!in_view(e->x, e->z, 1.5f)) continue;
        int mode = e->st == ES_DEAD ? 0 : (e->pose > 0 || e->tele > 0 || e->st == ES_ALERT) ? 2 : 1; if (e->st == ES_DOWN || e->st == ES_AIR || e->st == ES_DEAD) mode = 0;
        int gun = e->type == E_SNIPER ? W_SRS99 : e->type == E_HEAVY ? W_M90 : e->type == E_KANE ? W_PLASMA : e->type == E_SCAV ? W_PLASMA : e->type == E_VANG ? W_NEEDLER : e->type == E_BERSERK ? W_FISTS : W_MA5B;
        draw_person(e->x, e->y, e->z, e->yaw, T->body, T->pants, T->head, T->body, T->scale, e->ph, e->walk, mode, 0, 0, e->fall, e->flash > 0, e->type == E_KANE, e->type == E_KANE, gun, e->pose > 0 ? 0.35f : 0.0f, 0.0f, e->flash); }
    for (int i = 0; i < nen; i++) { En *e = &en[i]; if (e->sh > 0.5f && e->st != ES_DEAD && in_view(e->x, e->z, 1.5f) && ((g_ticks + i) & 7) < 5) { float R = 0.9f; g_noz = 1; quad3(v3(e->x - R, 0.05f, e->z - R), v3(e->x + R, 0.05f, e->z - R), v3(e->x + R, 0.05f, e->z + R), v3(e->x - R, 0.05f, e->z + R), RGB15(3, 12, 26)); g_noz = 0; } }
    for (int k = 0; k < 2; k++) { Al *a = &al[k]; const CastDef *c = &CAST[a->who]; if (!in_view(a->x, a->z, 1.5f)) continue;
#ifdef BM_NOALLY
        continue;
#endif
        draw_person(a->x, 0, a->z, a->yaw, c->body, c->pants, c->skin, c->hair, 1.0f, a->ph, a->walk, a->st == 2 ? 0 : (a->pose > 0 ? 2 : 1), 0, 0, a->st == 2 ? 1.35f : 0, 0, 1, k == 1, W_MA5B, 0.0f, 0.0f, 0); }
    const CastDef *c = &CAST[C_BMAC]; float prog = p_mt > 0 ? 1.0f - (float)p_mt / MELEE[p_mk].frames : 0;
    /* a reload dips the gun and swaps the magazine in plain sight; a shot kicks the muzzle up */
    float dip = (p_reload > 0 && WEAPONS[p_wep].reload > 0) ? f_sin(PI_F * (1.0f - (float)p_reload / WEAPONS[p_wep].reload)) : 0.0f;
    float kick = p_wep == W_FISTS ? 0.0f : p_recoil * 0.06f;
    int bare = (p_wep == W_FISTS || p_wep == W_SWORD);
    int mode = bare ? 0 : (p_flash > 0 || p_firecd > WEAPONS[p_wep].rate - 8) ? 2 : 1; if (p_dead) mode = 0;
    g_offgun = (p_off && p_wep != W_FISTS) ? p_off : 0;
    /* first person: his own body sits behind the lens, so drawing it put his back and head in the middle of the
     * picture, in front of the hands. A dead body is still drawn, because the fall is worth seeing. */
    if (!fp_view || p_exec || p_dead)
        draw_person(p_x, p_y, p_z, p_yaw, c->body, c->pants, c->skin, c->hair, 1.05f, p_ph, p_walk, mode, p_mt > 0 ? p_mk + 1 : 0, prog, p_dead ? 1.4f : 0, p_hurt > 12, 1, 1, p_wep, kick, dip, p_hurt > 0 ? (p_hurt >> 2) : 0);
    g_offgun = 0;
    if (p_flash > 0 && !bare) abox(p_x + f_sin(p_yaw) * 1.25f, 1.42f, p_z + f_cos(p_yaw) * 1.25f, 0.13f, 0.13f, 0.13f, 31, 28, 8);
    for (int i = 0; i < nen; i++) if (en[i].pose > 3 && en[i].st != ES_DEAD && !ETYPES[en[i].type].melee) abox(en[i].x + f_sin(en[i].yaw) * 1.0f, 1.38f, en[i].z + f_cos(en[i].yaw) * 1.0f, 0.1f, 0.1f, 0.1f, 31, 27, 8);
}
#ifdef BM_SHOWFPS
static unsigned bm_ticks(void);
static unsigned PH[12], PHP[12], PHX[12], PHR[12]; static unsigned PH_t; static int ph_p0; static unsigned ph_x0, ph_r0;
#define PHASE(i) { unsigned _n = bm_ticks(); PH[i] = (PH[i] * 3 + (_n - PH_t) / 47 ) / 4; PH_t = _n; PHP[i] = poly_count - ph_p0; PHX[i] = px_count - ph_x0; PHR[i] = row_count - ph_r0; ph_p0 = poly_count; ph_x0 = px_count; ph_r0 = row_count; }
#else
#define PHASE(i) {}
#endif
static void world_pass(float yaw, float pitch)
{
#ifdef BM_SHOWFPS
    PH_t = bm_ticks(); px_count = 0; row_count = 0; ph_p0 = 0; ph_x0 = 0; ph_r0 = 0;
#endif
    poly_count = 0; memset(zb, 0, sizeof zb); PHASE(0) draw_sky(yaw, pitch); PHASE(1) draw_ground(); PHASE(2) draw_cells(); draw_props(); PHASE(3) draw_exit(); draw_pickups(); PHASE(4) draw_chars(); PHASE(5) draw_fx(); PHASE(6)
}

/* ================= camera, HUD, screens ================= */
static float cam_p;
static void play_camera(int snap)
{
    if (p_exec && p_execI >= 0 && p_execI < nen)
    {
        /* the Tekken camera: a side angle on the two of them, drifting in as the blow lands */
        En *e = &en[p_execI];
        float mx = (p_x + e->x) * 0.5f, mz = (p_z + e->z) * 0.5f, a = (float)p_execT / (float)EXEC_TICKS;
        /* the lens differs by setup: close and level for the wall, high and steep over a man on the floor, low
         * and rising for the catch, and the drifting side angle for the silent drop */
        float side = 1.15f + a * 0.85f, up = 1.70f + a * 0.30f, look = 0.25f;
        if (p_execK == EXEC_WALL) { side = 0.95f + a * 0.5f; up = 1.45f + a * 0.2f; look = 0.55f; }
        else if (p_execK == EXEC_GROUND) { side = 1.45f + a * 0.55f; up = 2.45f + a * 0.1f; look = 1.35f; }
        else if (p_execK == EXEC_AIR) { side = 1.55f + a * 0.9f; up = 1.0f + a * 0.9f; look = -0.35f; }
        float px2 = mx + f_cos(p_execYaw) * side, pz2 = mz - f_sin(p_execYaw) * side;
        float dx = mx - px2, dz = mz - pz2, d = f_sqrt(dx * dx + dz * dz) + 0.001f;
        float yaw2 = f_atan2(dx, dz), pitch2 = -f_atan2(look, d);
        cam_p = pitch2; cam_set(px2, up, pz2, yaw2, pitch2); return;
    }
    /* the camera settles behind the way he is walking, not behind his shoulders, so aiming at a man to the side does
     * not swing the picture; while he is aiming it eases toward the man, a little. This yaw is also what the stick is
     * measured against, so it has to keep easing: snapping it onto p_yaw made "push right" mean "turn right again"
     * every frame and the player span on the spot (the campaign bot stalled at the first corner). */
    if (snap) { cam_ys = p_yaw; cam_ps = 0.0f; p_vx = p_vz = 0.0f; p_vkick = 0.0f; p_sway = 0.0f; }   /* a fresh start */
    if (fp_view && !p_dead)
    {
        /* First person, the Halo and Call of Duty way: the lens sits at his eyes and holds the yaw and the tilt the
         * look control gave it. Nothing here follows the walk, so he can strafe or back away and the aim stays on the
         * man. The bob is small and stops when he stops; a shot lifts the view (cam_ps + p_vkick) and it settles. */
        float bobk = p_walk * (p_sprint > 0 ? 1.8f : 1.0f), bobY = 0.0f, bobX = 0.0f;
        if (p_y <= p_fl + 0.03f) { bobY = f_sin(p_ph * 2.0f) * CAM_BOB_Y * bobk * 0.75f; bobX = f_sin(p_ph) * CAM_BOB_X * bobk; }
        cam_p = f_clamp(cam_ps + p_vkick, -PITCH_MAX, PITCH_MAX);
        cam_set(p_x + f_cos(cam_ys) * bobX, p_y + EYE_H + bobY, p_z - f_sin(cam_ys) * bobX, cam_ys, cam_p);
        return;
    }
    /* third person (only the staged execution uses it): the camera settles behind the way he walks */
    if (p_move > 0.05f) cam_ys = f_wrap(cam_ys + f_wrap(p_wyaw - cam_ys) * CAM_FOLLOW);
    float fx = f_sin(cam_ys), fz = f_cos(cam_ys), rx = f_cos(cam_ys), rz = -f_sin(cam_ys);
    float tx = p_x - fx * CAM_DIST + rx * CAM_SIDE, tz = p_z - fz * CAM_DIST + rz * CAM_SIDE, dx = tx - p_x, dz = tz - p_z, d = f_sqrt(dx * dx + dz * dz);
    float w = ray_wall(p_x, p_z, dx / d, dz / d, d + 0.5f); if (w < d + 0.5f) { float k = f_clamp((w - 0.5f) / d, 0.1f, 1.0f); tx = p_x + dx * k; tz = p_z + dz * k; d *= k; }
    float cy = CAM_H + (1.0f - d / CAM_DIST) * 1.5f + p_kick * 0.25f + p_y * 0.7f - (p_slide > 0 ? 0.5f : 0.0f), pitch = -f_atan2(cy - 1.5f, d + 4.5f);
    cam_p = pitch; cam_set(tx, cy, tz, cam_ys, pitch);
}
static void bar(int x, int y, int w, int h, int v, int vmax, u16 col)
{ rect(x - 1, y - 1, w + 2, h + 2, RGB15(1, 1, 2)); rect(x, y, w, h, RGB15(5, 5, 7)); if (v > 0) rect(x, y, w * v / vmax, h, col); }
static void panel(int x, int y, int w, int h) { dimrect(x, y, w, h); }
static const u16 C_WHITE = RGB15(31, 31, 31), C_YEL = RGB15(31, 28, 6), C_RED = RGB15(31, 8, 6), C_GRN = RGB15(10, 31, 12), C_CYAN = RGB15(8, 28, 31), C_GRAY = RGB15(18, 18, 20);
static void radar(void)
{
    int rx0 = SW - 68, ry0 = 4, cell = 3, half = 10; dimrect(rx0, ry0, 64, 64); int pi = (int)(p_x / CELL), pj = (int)(p_z / CELL);
    for (int j = pj - half; j < pj + half; j++) for (int i = pi - half; i < pi + half; i++) { int t = cell_at(i, j); if (!t) continue; if (i < 0 || j < 0 || i >= N || j >= N) continue;
        rect(rx0 + 2 + (i - pi + half) * cell, ry0 + 62 - 3 - (j - pj + half) * cell, cell, cell, t == T_WALL ? RGB15(8, 11, 22) : RGB15(12, 12, 10)); }
    #define RDOT(wx, wz, col, sz) { int px = rx0 + 2 + (int)(((wx) - p_x) / CELL * cell) + half * cell, py = ry0 + 62 - 3 - (int)(((wz) - p_z) / CELL * cell) - half * cell; if (px > rx0 && px < rx0 + 62 && py > ry0 && py < ry0 + 62) rect(px, py, sz, sz, col); }
    if (obj_active) { if ((g_ticks / 15) & 1) RDOT(exit_x, exit_z, C_YEL, 4) }
    for (int i = 0; i < npk; i++) if (pk[i].on && pk[i].kind == PK_INTEL) RDOT(pk[i].x, pk[i].z, RGB15(31, 22, 2), 3)
    for (int i = 0; i < nen; i++) if (en[i].st != ES_DEAD) RDOT(en[i].x, en[i].z, C_RED, 3)
    for (int k = 0; k < 2; k++) RDOT(al[k].x, al[k].z, al[k].st == 2 ? RGB15(31, 20, 4) : C_CYAN, 3)
    RDOT(p_x, p_z, C_WHITE, 3)
    { int px = rx0 + 3 + half * cell, py = ry0 + 62 - 2 - half * cell; line2(px, py, px + (int)(f_sin(p_yaw) * 6), py - (int)(f_cos(p_yaw) * 6), C_WHITE); }
}
#ifdef BM_SHOWFPS
static int bm_fps;
#endif
static void vignette(void) { for (int k = 0; k < 3; k++) { dimrect(0, k, SW, 1); dimrect(0, SH - 1 - k, SW, 1); dimrect(k, 0, 1, SH); dimrect(SW - 1 - k, 0, 1, SH); } }
/* a modern-shooter compass strip: a degree == a pixel, ticks, cardinals and the objective bearing */
static void compass(void)
{
    int cx = SW / 2, y = 6, hw = 62, hd = (int)(p_yaw * 57.2958f);
    dimrect(cx - hw - 5, y - 3, hw * 2 + 10, 13);
    for (int a = -hw; a <= hw; a += 5)
    {
        int d = hd + a, m15 = ((d % 15) + 15) % 15, m45 = ((d % 45) + 45) % 45;
        int len = m45 == 0 ? 6 : m15 == 0 ? 4 : 2;
        rect(cx + a, y, 1, len, m45 == 0 ? C_WHITE : C_GRAY);
    }
    for (int i = 0; i < 4; i++)
    {
        int rel = i * 90 - hd; while (rel > 180) rel -= 360; while (rel < -180) rel += 360;
        if (rel > hw - 6 || rel < -hw + 6) continue;
        static const char *LET = "NESW"; char s[2] = { LET[i], 0 };
        txt(cx + rel - 3, y - 2, s, C_WHITE, 1);
    }
    if (obj_active)
    {
        float ang = f_atan2(exit_x - p_x, exit_z - p_z) * 57.2958f, rel = ang - hd;
        while (rel > 180) rel -= 360; while (rel < -180) rel += 360;
        if (rel > -hw && rel < hw) { rect(cx + (int)rel - 2, y + 7, 5, 3, C_YEL); rect(cx + (int)rel, y + 5, 1, 3, C_YEL); }
    }
    rect(cx, y + 9, 1, 2, C_YEL);
}
static int g_cx, g_cy, g_cross;
static void crosshair(void)
{
    g_cross = 0;
    float ax = p_x + f_sin(cam_ys) * 10.0f, az = p_z + f_cos(cam_ys) * 10.0f, dx = ax - camx, dy = 1.4f - camy, dz = az - camz;
    float zc = dx * Fx + dy * Fy + dz * Fz; if (zc <= 0.5f) return;
    int cx = SW / 2 + (int)((dx * Rx + dz * Rz) * FOC / zc), cy = SH / 2 - (int)((dx * Ux + dy * Uy + dz * Uz) * FOC / zc);
    g_cx = cx; g_cy = cy; g_cross = 1;
    u16 cc = (p_wep == W_FISTS || p_wep == W_SWORD) ? C_GRAY : C_WHITE;
    int gap = p_zoom ? 10 : 5, len = p_zoom ? 8 : 4;
    line2(cx - gap - len, cy, cx - gap, cy, cc); line2(cx + gap, cy, cx + gap + len, cy, cc);
    line2(cx, cy - gap - len, cx, cy - gap, cc); line2(cx, cy + gap, cx, cy + gap + len, cc);
    if (g_hitmark > 0) { u16 hc = C_RED; for (int i = 1; i <= 4; i++) { line2(cx - 9 - i, cy - 9 - i, cx - 4 - i, cy - 4 - i, hc); line2(cx + 9 + i, cy - 9 - i, cx + 4 + i, cy - 4 - i, hc); line2(cx - 9 - i, cy + 9 + i, cx - 4 - i, cy + 4 + i, hc); line2(cx + 9 + i, cy + 9 + i, cx + 4 + i, cy + 4 + i, hc); } }
}
/* scope view: black outside a circle, a mil-dot reticle inside (SRS99 / BR55 / M6D when C-down is held) */
static void scope(void)
{
    int cx = SW / 2, cy = SH / 2, r = 86;
    for (int y = 0; y < SH; y++)
    {
        int dy = y - cy, hw = 0;
        if (dy > -r && dy < r) hw = (int)(f_sqrt((float)(r * r - dy * dy)));
        rect(0, y, cx - hw, 1, RGB15(0, 0, 0)); rect(cx + hw, y, SW - (cx + hw), 1, RGB15(0, 0, 0));
    }
    line2(cx - r, cy, cx + r, cy, RGB15(6, 8, 6)); line2(cx, cy - r, cx, cy + r, RGB15(6, 8, 6));
    for (int i = -3; i <= 3; i++) if (i) { rect(cx + i * 16 - 1, cy - 2, 2, 5, C_GRAY); rect(cx - 2, cy + i * 16 - 1, 5, 2, C_GRAY); }
    rect(cx - 1, cy - 1, 2, 2, C_RED);
    if (p_over > 0) txt_c(SW / 2, cy + 24, "VENTING", C_RED, 1);
}
/* ---- Bmac's own hands over the world frame when he has no gun in them ------------------------------
 * Gloved fists, wrapped knuckles and sleeves in his uniform colour at the bottom of the screen, posed per
 * move: a jab throws the left hand out, a hook comes across, an uppercut rises, a low kick or a sweep
 * brings a boot up from the floor. This is the readable hand-to-hand view the unarmed game was missing. */
static void octo(int x, int y, int rx, int ry, u16 c)
{
    int xs[8], ys[8];
    for (int i = 0; i < 8; i++) { float a = 0.7853982f * (float)i + 0.3926991f; xs[i] = x + (int)(f_cos(a) * (float)rx); ys[i] = y + (int)(f_sin(a) * (float)ry); }
    fillpoly2(xs, ys, 8, c);
}
static void draw_hand(int hx, int hy, int r, int fromx, u16 sleeve, u16 sleeve2, u16 glove, u16 glove2, u16 wrap)
{
    /* forearm: a sleeve that widens away from the wrist, so it reads as an arm and not a plank */
    int fx[4] = { hx - r / 2 - 1, hx + r / 2 + 1, fromx + r * 3 / 2, fromx - r * 3 / 2 };
    int fy[4] = { hy + r / 2 - 2, hy + r / 2 - 2, SH + 20, SH + 20 };
    fillpoly2(fx, fy, 4, sleeve);
    int gx[4] = { hx + r / 4, hx + r / 2 + 1, fromx + r * 3 / 2, fromx + r / 2 };
    int gy[4] = { hy + r / 2 - 2, hy + r / 2 - 2, SH + 20, SH + 20 };
    fillpoly2(gx, gy, 4, sleeve2);
    /* cuff and wrist wrap */
    octo(hx, hy + r / 2 + 1, r / 2 + 2, 3, sleeve2);
    octo(hx, hy + r / 2 - 2, r / 2 + 1, 2, wrap);
    /* the fist: dark glove, knuckle band, finger seams and a thumb */
    octo(hx, hy, r, r - 1, glove);
    octo(hx, hy - r / 3, r - 2, r / 3, glove2);
    octo(hx, hy + r / 3, r - 2, 2, wrap);
    for (int i = -1; i <= 1; i++) line2(hx + i * r / 3, hy - r / 2 + 2, hx + i * r / 3, hy + r / 3, glove2);
    octo(hx + (fromx > hx ? -r : r), hy + r / 4, r / 3, r / 4, glove);
}
static void draw_boot(int x, int y, int rise, int wide, u16 pants, u16 boot, u16 sole)
{
    int lx[4] = { x - wide / 2, x + wide / 2, x + wide / 2 + rise / 3, x - wide / 2 + rise / 3 };
    int ly[4] = { y, y, SH + 30, SH + 30 };
    fillpoly2(lx, ly, 4, pants);
    int bx[4] = { x - wide / 2 - 2, x + wide / 2 + 2, x + wide / 2 + 6, x - wide / 2 - 6 };
    int by[4] = { y - 12, y - 12, y + 2, y + 2 };
    fillpoly2(bx, by, 4, boot);
    int sx[4] = { x - wide / 2 - 6, x + wide / 2 + 6, x + wide / 2 + 6, x - wide / 2 - 6 };
    int sy[4] = { y - 2, y - 2, y + 2, y + 2 };
    fillpoly2(sx, sy, 4, sole);
}
static void draw_hands(void)
{
    const CastDef *c = &CAST[C_BMAC];
    int br = c->body[0] + 5, bg = c->body[1] + 5, bb = c->body[2] + 4;
    if (br > 31) br = 31; if (bg > 31) bg = 31; if (bb > 31) bb = 31;
    u16 sleeve = RGB15(br, bg, bb), sleeve2 = RGB15(c->body[0] * 6 / 10, c->body[1] * 6 / 10, c->body[2] * 6 / 10);
    u16 glove = RGB15(9, 9, 11), glove2 = RGB15(15, 14, 12), wrap = RGB15(16, 14, 9);
    u16 pants = RGB15(c->pants[0], c->pants[1], c->pants[2]), boot = RGB15(6, 6, 7), sole = RGB15(4, 4, 5);
    float k = p_mt > 0 ? f_sin(PI_F * (1.0f - (float)p_mt / MELEE[p_mk].frames)) : 0.0f;
    int lx = HAND_REST_L, ly = HAND_REST_Y, rx = HAND_REST_R, ry = HAND_REST_Y, lr = 12, rr = 12, leg = 0, swing = 0;
    if (p_block) { lx = 138; ly = 164; rx = 182; ry = 164; lr = 13; rr = 13; }
    if (p_mt > 0)
    {
        switch (p_mk)
        {
        case M_JAB: lx += (int)(k * HAND_REACH); ly -= (int)(k * 40); lr += (int)(k * 3); swing = 1; break;
        case M_STRAIGHT: rx -= (int)(k * HAND_REACH); ry -= (int)(k * 40); rr += (int)(k * 3); swing = 2; break;
        case M_HOOK: rx -= (int)(k * 40); ry -= (int)(k * 30); rr += (int)(k * 2); swing = 3; break;
        case M_ELBOW: lx += (int)(k * 22); ly -= (int)(k * 36); swing = 1; break;
        case M_UPPER: rx -= (int)(k * 30); ry -= (int)(k * 66); rr += (int)(k * 3); swing = 4; break;
        case M_KNEE: leg = 1; break;
        case M_ROUND: leg = 2; break;
        case M_LOW: leg = 3; break;
        case M_SWEEP: leg = 4; break;
        case M_THROW: lx += (int)(k * 12); ly -= (int)(k * 46); rx -= (int)(k * 12); ry -= (int)(k * 46); break;
        case M_FRONT: leg = 1; break;
        case M_LAUNCH: leg = 2; break;
        case M_PARRY: lx = 138; ly = 164; rx = 182; ry = 164; break;
        case M_FINISH: lx += (int)(k * 18); ly -= (int)(k * 52); rx -= (int)(k * 18); ry -= (int)(k * 52); swing = 5; break;
        }
    }
    /* the speed arc behind the striking hand */
    if (swing)
    {
        int cx2 = (swing == 2 || swing == 3) ? rx : lx, cy2 = (swing == 2 || swing == 3) ? ry : ly;
        for (int i = 0; i < 14; i++)
        {
            float a = -0.20f + (float)i * 0.055f, rr2 = (float)(swing == 4 ? 30 : 54) * (1.0f - (float)i * 0.04f);
            int x0 = cx2 - (int)(f_cos(a) * rr2), y0 = cy2 - (int)(f_sin(a) * rr2);
            int x1 = cx2 - (int)(f_cos(a + 0.05f) * rr2), y1 = cy2 - (int)(f_sin(a + 0.05f) * rr2);
            line2(x0, y0, x1, y1, i < 8 ? C_YEL : RGB15(14, 12, 8));
        }
    }
    if (leg) draw_boot(leg == 4 ? 168 : 196, leg == 3 ? 206 : 190, leg == 2 ? 26 : 16, leg == 4 ? 26 : 20, pants, boot, sole);
    if (p_wep == W_SWORD)
    {
        /* the energy sword in hand: two prongs of plasma with a hot core, Halo style */
        int bx = 206, by = 214;
        int a[4] = { bx - 7, bx + 5, bx - 26, bx - 36 }, b[4] = { by, by, by - 78, by - 78 };
        fillpoly2(a, b, 4, RGB15(9, 30, 31));
        int c2[4] = { bx + 1, bx + 5, bx - 14, bx - 18 }, d2[4] = { by, by, by - 82, by - 82 };
        fillpoly2(c2, d2, 4, RGB15(14, 31, 31));
        line2(bx - 20, by - 4, bx - 30, by - 74, RGB15(20, 31, 31));
        draw_hand(bx, by - 4, 10, 268, sleeve, sleeve2, glove, glove2, wrap);
    }
    else if (p_wep == W_FISTS)
    {
        draw_hand(rx, ry, rr, 224, sleeve, sleeve2, glove, glove2, wrap);
        draw_hand(lx, ly, lr, 96, sleeve, sleeve2, glove, glove2, wrap);
    }
    else
    {
        /* the gun in first person: a view model in the lower right, so an armed player still sees what he is
         * holding. It sits where the hands used to and takes the same recoil and reload dip, so a shot reads. */
        float rl2 = (p_reload > 0 && WEAPONS[p_wep].reload > 0) ? f_sin(PI_F * (1.0f - (float)p_reload / WEAPONS[p_wep].reload)) : 0.0f;
        int gx = 206, gy = 162;                  /* clear of the ammo text on the bottom band */
        int rc = p_recoil * 3, rl = (int)(rl2 * 26.0f);
        gx += rc / 2 + (int)(p_sway * 22.0f); gy += rc + rl;   /* the gun lags a turn: weapon sway */
        u16 metal = RGB15(9, 10, 13), lit = RGB15(18, 20, 25), dark = RGB15(5, 5, 7);
        /* one slim forearm comes up from the bottom right corner, behind the gun: the wide draw_hand sleeve
         * read as a bright band across the weapon */
        int a1[4] = { gx + 2, gx + 30, gx + 58, gx + 26 }, b1[4] = { gy + 18, gy + 18, 250, 250 };
        fillpoly2(a1, b1, 4, sleeve2);
        if (p_flash > 0) { int mx = gx + 86, my = gy + 1;
            for (int i = 0; i < 8; i++) { float a = (float)i * 0.7853982f; line2(mx, my, mx + (int)(f_cos(a) * 11), my + (int)(f_sin(a) * 11), (i & 1) ? C_WHITE : C_YEL); }
            octo(mx, my, 6, 5, C_YEL); }
        rect(gx - 14, gy - 10, 56, 20, metal);                       /* receiver */
        rect(gx - 14, gy - 10, 56, 5, lit);                          /* top rail catches the light */
        rect(gx + 42, gy - 7, 30, 7, dark);                          /* barrel */
        rect(gx + 62, gy - 9, 6, 11, metal);                         /* muzzle brake */
        rect(gx + 6, gy + 10, 16, 22, metal);                        /* grip */
        rect(gx - 10, gy + 10, 12, 18, dark);                        /* magazine */
        rect(gx - 14, gy - 13, 7, 4, lit);                           /* rear sight */
        rect(gx + 20, gy - 5, 20, 3, lit);                           /* charging handle */
        if (WEAPONS[p_wep].heat) { rect(gx + 30, gy - 2, 22, 2, RGB15(10, 26, 31)); rect(gx + 30, gy + 1, 22, 1, dark); }
        octo(gx + 16, gy + 18, 12, 11, glove); octo(gx + 16, gy + 13, 10, 5, glove2); octo(gx + 16, gy + 22, 10, 3, wrap);
        octo(gx + 46, gy + 6, 11, 10, glove); octo(gx + 46, gy + 2, 9, 5, glove2); octo(gx + 46, gy + 10, 9, 3, wrap);
    }
    /* impact star on the last frames of a landed blow */
    if (p_mt > 0 && g_hitmark > 7)
    {
        int cx2 = (p_mk == M_JAB || p_mk == M_ELBOW) ? lx : rx, cy2 = (p_mk == M_JAB || p_mk == M_ELBOW) ? ly : ry;
        for (int i = 0; i < 8; i++) { float a = (float)i * 0.7853982f; line2(cx2 + (int)(f_cos(a) * 8), cy2 + (int)(f_sin(a) * 8), cx2 + (int)(f_cos(a) * 18), cy2 + (int)(f_sin(a) * 18), (i & 1) ? C_WHITE : C_YEL); }
    }
}
static void hud(void)
{
    char b[64], n[16]; const MissionDef *m = &MISSIONS[mi_cur];
    const WeaponDef *w = &WEAPONS[p_wep];
    int bare = (p_wep == W_FISTS || p_wep == W_SWORD);
    /* the finish plays widescreen: bars, the word, and nothing else on screen */
    if (p_exec)
    {
        int bar = 26; rect(0, 0, SW, bar, RGB15(0, 0, 0)); rect(0, SH - bar, SW, bar, RGB15(0, 0, 0));
        txt_c(SW / 2, 8, exec_name(p_execK), C_RED, 1);
        txt_c(SW / 2, SH - 19, p_wep == W_SWORD ? "ENERGY SWORD" : "FISTS", C_GRAY, 1);
        if (p_execI >= 0 && p_execI < nen) txt_c(SW / 2, SH - 11, ETYPES[en[p_execI].type].name, C_GRAY, 1);
        return;
    }
    vignette(); compass();
    /* top left: mission and objective */
    if (g_surv) snprintf(b, sizeof b, "HOLDOUT  WAVE %d", g_wave); else snprintf(b, sizeof b, "M%d  %s", mi_cur + 1, m->name); txt(6, 22, b, C_GRAY, 1);
    const char *ob = "";
    if (g_surv) ob = count_alive() > 0 ? "SURVIVE" : "NEXT WAVE INCOMING";
    else if (m->need_kill && count_alive() > 0) ob = m->boss ? "KILL COL. KANE" : "ELIMINATE ALL HOSTILES";
    else if (m->need_intel && !p_intel) ob = "FIND THE INTEL";
    else if (m->need_exit) ob = "REACH EXTRACTION";
    if (ob[0]) { rect(6, 32, 3, 7, C_YEL); txt(12, 32, ob, C_YEL, 1); }
    snprintf(b, sizeof b, "%d HOSTILE  %d KILL  %d PTS", count_alive(), p_kills, p_score); txt(6, 42, b, C_GRAY, 1);
    radar();
    /* kill feed under the radar */
    for (int i = 0; i < 2; i++) if (g_feedT[i] > 0) { int wd = (int)strlen(g_feed[i]) * 8 + 8; panel(SW - 6 - wd, 76 + i * 11, wd, 10); txt(SW - 2 - wd, 77 + i * 11, g_feed[i], C_WHITE, 1); }
    if (p_zoom) scope();
    else crosshair();
    /* bottom band: segmented health and shield, ammo block */
    panel(0, SH - 30, SW, 30);
    for (int i = 0; i < 10; i++) { int v = p_hp * 10 / P_HP; rect(8 + i * 9, SH - 23, 7, 6, i < v ? (p_hp < 35 ? C_RED : C_GRN) : RGB15(6, 7, 8)); }
    for (int i = 0; i < 10; i++) { int v = p_sh * 10 / P_SHIELD; rect(8 + i * 9, SH - 15, 7, 3, i < v ? C_CYAN : RGB15(6, 7, 8)); }
    txt(102, SH - 23, itoa_(p_hp, n), C_WHITE, 1);
    snprintf(b, sizeof b, "%d", p_gren); txt(150, SH - 23, b, C_GRAY, 1); txt(132, SH - 23, "GR", C_GRAY, 1);
    /* exo charge under the grenade count; the rage and the shield-down warnings */
    bar(130, SH - 6, 70, 3, (int)p_exo, EXO_MAX, p_exo < EXO_DODGE_COST ? C_GRAY : C_CYAN); snprintf(b, sizeof b, "PL %d", p_plas); txt(168, SH - 23, b, C_CYAN, 1);
    if (p_rage) txt(200, SH - 14, (g_ticks / 6) & 1 ? "RAGE" : "", C_RED, 1);
    if (p_sh == 0 && p_hp > 0 && (g_ticks / 15) & 1) { for (int i = 0; i < 10; i++) rect(8 + i * 9, SH - 15, 7, 3, C_RED); }
    if (p_shpop > 0) { u16 fc = RGB15(8, 22, 31); for (int k = 0; k < 2 + p_shpop / 10; k++) { for (int x = 0; x < SW; x++) { put(x, k, fc); put(x, SH - 1 - k, fc); } for (int y = 0; y < SH; y++) { put(k, y, fc); put(SW - 1 - k, y, fc); } } }
    if (p_sprint > 0) { txt(130, SH - 14, "SPRINT", C_CYAN, 1); bar(178, SH - 13, 22, 4, p_sprint, SPRINT_TICKS, C_CYAN); }
    else if (p_sprintcd > 0) { txt(130, SH - 14, "SPRINT", C_GRAY, 1); bar(178, SH - 13, 22, 4, SPRINT_COOL - p_sprintcd, SPRINT_COOL, C_GRAY); }
    else txt(130, SH - 14, "SPRINT", C_GRAY, 1);
    if (p_block) txt(200, SH - 23, p_zoom ? "SCOPE" : "GUARD", C_CYAN, 1);
    if (!bare)
    {
        txt(SW - 8 - (int)strlen(w->name) * 8, SH - 29, w->name, C_WHITE, 1);
        snprintf(b, sizeof b, "%d", p_mag[p_wep]); txt(SW - 8 - (int)strlen(b) * 16, SH - 20, b, p_reload > 0 ? C_RED : C_YEL, 2);
        if (!w->heat) { snprintf(b, sizeof b, "/%d", p_res[p_wep]); txt(SW - 8 - (int)strlen(b) * 8, SH - 8, b, C_GRAY, 1); }
        else { bar(SW - 76, SH - 8, 62, 3, p_heat, HEAT_MAX, p_heat > HEAT_MAX - 20 ? C_RED : C_CYAN); }
        if (p_reload > 0) txt_c(SW / 2, SH - 42, "RELOADING", C_RED, 1);
        if (p_over > 0) txt_c(SW / 2, SH - 42, "VENTING", C_RED, 1);
    }
    else
    {
        txt(SW - 8 - (int)strlen(p_wep == W_SWORD ? "ENERGY SWORD" : "FISTS") * 8, SH - 28, p_wep == W_SWORD ? "ENERGY SWORD" : "FISTS", C_GRAY, 1);
        if (p_mt > 0 || g_comboT > 0) txt(SW - 8 - (int)strlen(MELEE[p_mk].name) * 8, SH - 16, MELEE[p_mk].name, C_YEL, 1);
    }
    /* combo counter: the Tekken string reads back to the player */
    if (p_off) { snprintf(b, sizeof b, "%s  %d", WEAPONS[p_off].name, p_mag[p_off]); txt(SW - 8 - (int)strlen(b) * 8, SH - 41, b, C_YEL, 1); }
    if (g_popT > 0) { int pw = (int)strlen(g_pop) * 16 + 10; panel(SW / 2 - pw / 2, 100, pw, 22); }
    if (g_popT > 0) txt_c(SW / 2, 104, g_pop, g_popcol == 3 ? C_RED : g_popcol == 2 ? C_GRN : g_popcol == 1 ? C_CYAN : C_WHITE, 2);
    if (g_comboT > 0 && g_combohits > 1) { snprintf(b, sizeof b, "%d HIT COMBO", g_combohits); txt(SW - 150, SH - 70, b, C_YEL, 1); }
    /* boss bar */
    for (int i = 0; i < nen; i++) if (en[i].type == E_KANE && en[i].st != ES_DEAD && en[i].st != ES_IDLE) { txt_c(SW / 2, 34, "COL. KANE", C_RED, 1); bar(SW / 2 - 60, 44, 120, 5, (int)en[i].hp, (int)(ETYPES[E_KANE].hp * DIFFS[g_diff].ehp), C_RED); }
    if (g_msgt > 0) { int wd = (int)strlen(g_msg) * 8 + 10; if (wd > 310) wd = 310; panel(SW / 2 - wd / 2, SH - 62, wd, 12); txt_c(SW / 2, SH - 60, g_msg, g_msgcol == 3 ? C_RED : g_msgcol == 2 ? C_GRN : g_msgcol == 1 ? C_YEL : C_WHITE, 1); }
    if (g_bannerT > 0) { int bw = (int)strlen(g_banner) * 8 + 12; panel(SW / 2 - bw / 2, 62, bw, 12); txt_c(SW / 2, 64, g_banner, C_WHITE, 1); }
    /* damage and low health flashes */
    if (p_hurt > 0) { u16 hc = RGB15(24, 2, 2); for (int k = 0; k < 4; k++) { for (int x = 0; x < SW; x++) { put(x, k, hc); put(x, SH - 1 - k, hc); } for (int y = 0; y < SH; y++) { put(k, y, hc); put(SW - 1 - k, y, hc); } } }
    else if (p_hp < 30 && (g_ticks / 20) & 1) { u16 hc = RGB15(14, 1, 1); for (int x = 0; x < SW; x++) { put(x, 0, hc); put(x, SH - 1, hc); } }
}

static void stage(int theme, int who, float t, int close)
{
    apply_theme(theme); N = 0; nen = 0; npk = 0; ptn = 0; memset(pt, 0, sizeof pt); memset(tr, 0, sizeof tr); memset(gr, 0, sizeof gr); obj_active = 0; exit_x = exit_z = -999;
    float a = f_sin(t * 0.012f) * 0.25f;
    if (close) cam_set(0.9f + a, 1.45f, -3.3f, -0.12f, 0.04f); else cam_set(a * 3, 1.5f, -6.2f, -a * 0.35f, 0.03f);
    poly_count = 0; memset(zb, 0, sizeof zb); draw_sky(close ? -0.12f : -a * 0.35f, close ? 0.04f : 0.03f); draw_ground();
    for (int k = -3; k <= 3; k++) if (k) { abox(k * 3.2f, 0.6f, 7.0f + (k & 1) * 1.5f, 0.9f, 0.6f, 0.9f, COL3(TH->crate)); }
    abox(-6, 1.4f, 9, 1.6f, 1.4f, 1.0f, COL3(TH->wall)); abox(6, 1.1f, 10, 1.6f, 1.1f, 1.0f, COL3(TH->wallLow));
    const CastDef *c = &CAST[C_BMAC]; float ph = t * 0.05f;
    draw_person(0, 0, 0, 3.14159f + (close ? 0.3f : 0), c->body, c->pants, c->skin, c->hair, 1.05f, ph, 0, 0, 0, 0, 0, 0, 1, 1, W_MA5B, 0.0f, 0.0f, 0);
    if (who & 1) { c = &CAST[C_RUIZ]; draw_person(-1.8f, 0, 0.8f, 3.14159f - 0.2f, c->body, c->pants, c->skin, c->hair, 1.0f, ph, 0, 1, 0, 0, 0, 0, 1, 0, W_MA5B, 0.0f, 0.0f, 0); }
    if (who & 2) { c = &CAST[C_DOYLE]; draw_person(1.8f, 0, 0.8f, 3.14159f + 0.2f, c->body, c->pants, c->skin, c->hair, 1.0f, ph, 0, 1, 0, 0, 0, 0, 1, 1, W_MA5B, 0.0f, 0.0f, 0); }
    if (who & 4) { c = &CAST[C_KANE]; draw_person(0, 0, 5.0f, 3.14159f, c->body, c->pants, c->skin, c->hair, 1.12f, ph, 0, 1, 0, 0, 0, 0, 1, 1, W_PLASMA, 0.0f, 0.0f, 0); }
    draw_fx(); upscale();
}
static void draw_lines(const char **lines, int n, int x, int y, int step, u16 col)
{ for (int i = 0; i < n; i++) if (lines[i] && lines[i][0]) txt(x, y + i * step, lines[i], col, 1); }
enum { GS_TITLE, GS_PROLOGUE, GS_BRIEF, GS_PLAY, GS_PAUSE, GS_CLEAR, GS_OVER, GS_ENDING, GS_SELECT, GS_CONTROLS, GS_MOVEBOOK };
static int gs, st_t, menu_sel, menu_tab, g_donewait, g_overwait, last_medal;
static void goto_state(int s) { gs = s; st_t = 0; menu_sel = 0; menu_tab = 0; }
static const char *CONTROLS[] = {
    "STICK    WALK / STRAFE (NOT THE VIEW)",
    "D-PAD    LOOK: TURN AND TILT THE VIEW",
    "Z        1 LEFT PUNCH / FIRE",
    "A        2 RIGHT PUNCH / RIFLE BUTT",
    "C-LEFT   3 LEFT KICK",
    "C-RIGHT  4 RIGHT KICK",
    "C-UP     f STEP IN / SWAP GUN",
    "C-DOWN   d CROUCH / GUARD OR SCOPE",
    "BACK     GUARD (FISTS OUT)",
    "B        RELOAD",
    "R GRENADE   L SPRINT",
    "START    START MENU",
    "",
    "1+2 SUPLEX   b+1+3 PARRY",
    "f+2 UPPERCUT (LAUNCHER)",
    "f+3 KNEE LIFT   d+3 LOW KICK",
    "d+4 LEG SWEEP   d+2 ELBOW",
    "ANY LIMB ON A LAUNCHED MAN JUGGLES",
    "THE START MENU HAS THE MOVE LIST",
    "LEFT/RIGHT: NEXT PAGE (EXO RIG)",
    0 };
static const char *CONTROLS2[] = {
    "EXO RIG - BMAC'S SECURITY SUIT",
    "L          SPRINT",
    "SPRINT + L           BOOST JUMP",
    "C-LEFT/C-RIGHT HELD + L  BOOST DODGE",
    "SPRINT + C-DOWN      SLIDE",
    "IN THE AIR: C-DOWN   EXO SLAM",
    "",
    "R + C-UP   STICKY PLASMA GRENADE",
    "TWO ONE-HAND GUNS: A FIRES THE 2ND",
    "C-UP WITH TWO GUNS SWAPS HANDS",
    "",
    "RAGE UNDER 25% HEALTH: HIT HARDER",
    "BOUND: 2-LIMB BLOW DEEP IN A JUGGLE",
    "WALL SPLAT: HEAVY BLOW NEAR A WALL",
    "COUNTER HIT: HIT HIM MID-SWING",
    "BERSERKER GRAB: PRESS 1 OR 2 TO BREAK",
    "A BOOST DODGE ALSO ESCAPES A GRAB",
    0 };
/* the start menu's tabs: the one place the game spells the pad out, plus the move book. Nothing is printed on the HUD. */
static void draw_tabs(int y)
{
    static const char *tab[4] = { "MISSION", "CONTROLS", "EXO", "MOVE LIST" };
    for (int i = 0; i < 4; i++)
    {
        int x = 10 + i * 74;
        if (i == menu_tab) { rect(x - 3, y - 8, 70, 11, RGB15(14, 11, 4)); txt(x, y, tab[i], C_YEL, 1); }
        else txt(x, y, tab[i], C_GRAY, 1);
    }
}
/* the move book, printed the way a 3D fighting game lists it: command, move, damage, hit level, then the string */
static void draw_movebook(int y)
{
    char b[16];
    txt(14, y, "CMD", C_GRAY, 1); txt(60, y, "MOVE", C_GRAY, 1); txt(232, y, "DMG", C_GRAY, 1); txt(272, y, "LV", C_GRAY, 1);
    for (int i = 0; i < M_COUNT; i++)
    {
        const MeleeDef *m = &MELEE[i]; int yy = y + 10 + i * 9;
        txt(14, yy, m->cmd, C_YEL, 1); txt(60, yy, m->name, C_WHITE, 1);
        if (m->dmg > 0.0f) { snprintf(b, sizeof b, "%d", (int)(m->dmg + 0.5f)); txt(232, yy, b, C_GRAY, 1); } else txt(232, yy, "-", C_GRAY, 1);
        txt(272, yy, m->hits, C_CYAN, 1);
    }
    {
        char s2[80]; int n = 0;
        for (int i = M_JAB, k = 0; k < 10; k++)
        {
            for (const char *lb = MELEE[i].limb; *lb && n < 76; lb++) s2[n++] = *lb;
            if (k < 9 && n < 76) s2[n++] = ',';
            i = MELEE[i].next;
        }
        s2[n] = 0;
        txt(14, y + 142, "10-HIT STRING", C_YEL, 1); txt(130, y + 142, s2, C_CYAN, 1);
    }
    txt(14, y + 154, "h HIGH  m MID  l LOW  t THROW  - NONE", C_GRAY, 1);
    txt(14, y + 166, "ANY LIMB ON A LAUNCHED MAN JUGGLES HIM", C_GRAY, 1);
    txt(14, y + 178, "1+2 FROM BEHIND: WALL SLAM / EXECUTION", C_YEL, 1);
    txt(14, y + 186, "1+2 OVER A DOWNED MAN OR AN AIRBORNE ONE: FINISH", C_YEL, 1);
}
static void screen_draw(void)
{
    int blink = (st_t / 25) & 1; char b[64], n[16];
    if (gs == GS_TITLE)
    {
        stage(0, 7, (float)st_t, 1); txt_c(SW / 2, 10, "BMAC", C_YEL, 6); txt_c(SW / 2, 62, "GOES TO WAR", C_WHITE, 3);
        static const char *items[6] = { "NEW GAME", "MISSIONS", "HOLDOUT", "", "MOVE LIST", "CONTROLS" }; panel(34, 100, 252, 120);
        for (int i = 0; i < 6; i++)
        {
            if (i == 3) { snprintf(b, sizeof b, "%s< %s >", i == menu_sel ? ">" : " ", DIFFS[g_diff].name); txt(54, 106 + i * 19, b, i == menu_sel ? C_YEL : C_GRAY, 2); continue; }
            snprintf(b, sizeof b, "%s %s", i == menu_sel ? ">" : " ", items[i]); txt(54, 106 + i * 19, b, i == menu_sel ? C_YEL : C_GRAY, 2);
        }
        /* the best holdout wave and the difficulty hint own the line under the menu, left and right: at y=144 the
         * readout printed straight over the HOLDOUT row, and the 8-row font at 226 ran into the footer at 233 */
        snprintf(b, sizeof b, "BEST WAVE %d", SV.bestwave); txt(SW - 8 - (int)strlen(b) * 8, 212, b, C_GRAY, 1);
        if (menu_sel == 3) txt(12, 212, "LEFT / RIGHT: DIFFICULTY", C_CYAN, 1);
        snprintf(b, sizeof b, "CAMPAIGN  %d / 4 CLEARED", career_cleared()); txt_c(SW / 2, 90, b, C_CYAN, 1);
        if (blink) txt_c(SW / 2, 222, "PRESS START", C_WHITE, 1); txt_c(SW / 2, 231, "A NOTAREAL GAME STUDIO GAME", C_GRAY, 1);
    }
    else if (gs == GS_PROLOGUE) { stage(0, 7, (float)st_t, 0); panel(4, 98, 312, 138); draw_lines(STORY_PROLOGUE, STORY_PROLOGUE_N, 8, 103, 9, C_WHITE); if (blink) txt(260, 226, "START", C_YEL, 1); }
    else if (gs == GS_BRIEF)
    {
        stage(mi_cur, 3 | (mi_cur >= 2 ? 4 : 0), (float)st_t, 0); const MissionDef *m = &MISSIONS[mi_cur]; panel(4, 100, 312, 134);
        snprintf(b, sizeof b, "MISSION %d", mi_cur + 1); txt_c(SW / 2, 104, b, C_CYAN, 1); txt_c(SW / 2, 114, m->name, C_YEL, 2); txt_c(SW / 2, 132, m->brief, C_CYAN, 1); draw_lines(STORY_BRIEF[mi_cur], 5, 8, 148, 10, C_WHITE);
        if (mi_cur == 0) txt_c(SW / 2, 204, "NO WEAPON? FIND A GUN OR USE FISTS.", C_GRN, 1); if (blink) txt(260, 222, "START", C_YEL, 1);
    }
    else if (gs == GS_CLEAR)
    {
        stage(mi_cur, 3, (float)st_t, 0); panel(4, 100, 312, 134); snprintf(b, sizeof b, "MISSION %d COMPLETE", mi_cur + 1); txt_c(SW / 2, 106, b, C_GRN, 2);
        draw_lines(STORY_CLEAR[mi_cur], 4, 8, 130, 10, C_WHITE);
        int secs = g_ticks / 60; snprintf(b, sizeof b, "KILLS %d   TIME %d:%02d   SCORE %d", p_kills, secs / 60, secs % 60, p_score); txt_c(SW / 2, 180, b, C_YEL, 1);
        snprintf(b, sizeof b, "MEDAL %s    BEST %d", medal_name(last_medal), SV.best[mi_cur]); txt_c(SW / 2, 194, b, last_medal == MEDAL_GOLD ? C_YEL : C_CYAN, 1);
        if (mi_cur < 3) { snprintf(b, sizeof b, "MISSION %d IS UNLOCKED", mi_cur + 2); txt_c(SW / 2, 206, b, C_GRN, 1); }
        if (blink) txt(260, 222, "START", C_YEL, 1);
    }
    else if (gs == GS_OVER)
    {
        int hascp = cp.valid && !g_surv, n = hascp ? 3 : 2; static const char *it[3] = { "CHECKPOINT", "RESTART", "QUIT" };
        panel(50, 62, 220, 120); txt_c(SW / 2, 70, g_surv ? "HOLDOUT OVER" : "MISSION FAILED", C_RED, 2);
        if (g_surv) { snprintf(b, sizeof b, "REACHED WAVE %d   BEST %d", g_wave, SV.bestwave); txt_c(SW / 2, 92, b, C_YEL, 1); }
        for (int i = 0; i < n; i++) { snprintf(b, sizeof b, "%s %s", i == menu_sel ? ">" : " ", it[i + (hascp ? 0 : 1)]); txt(86, 108 + i * 20, b, i == menu_sel ? C_YEL : C_GRAY, 2); }
    }
    else if (gs == GS_ENDING) { stage(3, 7, (float)st_t, 0); panel(4, 96, 312, 138); draw_lines(STORY_ENDING, 9, 8, 102, 12, C_WHITE); txt_c(SW / 2, 214, "THANKS FOR PLAYING", C_YEL, 1); snprintf(b, sizeof b, "FINAL SCORE %s", itoa_(p_score, n)); txt_c(SW / 2, 224, b, C_WHITE, 1); }
    else if (gs == GS_SELECT)
    {
        stage(0, 3, (float)st_t, 0); panel(8, 62, 304, 150); txt_c(SW / 2, 68, "MISSION SELECT", C_YEL, 1);
        snprintf(b, sizeof b, "CAMPAIGN %d / 4 CLEARED", career_cleared()); txt_c(SW / 2, 82, b, C_GRAY, 1);
        for (int i = 0; i < 4; i++)
        {
            int m = (SV.medals >> (i * 2)) & 3;
            if (career_unlocked(i)) snprintf(b, sizeof b, "%s %d %-13s %-6s %d", i == menu_sel ? ">" : " ", i + 1, MISSIONS[i].name, medal_name(m), SV.best[i]);
            else snprintf(b, sizeof b, "%s %d %-13s %s", i == menu_sel ? ">" : " ", i + 1, MISSIONS[i].name, "LOCKED");
            txt(24, 98 + i * 20, b, i == menu_sel ? C_YEL : (career_unlocked(i) ? C_GRAY : RGB15(12, 8, 8)), 2);
        }
        if (career_unlocked(menu_sel)) txt_c(SW / 2, 182, MISSIONS[menu_sel].brief, C_CYAN, 1);
        else { snprintf(b, sizeof b, "CLEAR MISSION %d TO UNLOCK THIS ONE", menu_sel); txt_c(SW / 2, 182, b, C_RED, 1); }
        txt_c(SW / 2, 198, "START SELECT   B BACK", C_GRAY, 1);
    }
    else if (gs == GS_CONTROLS) { stage(0, 3, (float)st_t, 0); panel(10, 14, 300, 196); txt_c(SW / 2, 18, "CONTROLS", C_YEL, 2); if (menu_tab & 1) draw_lines(CONTROLS2, 17, 24, 40, 9, C_WHITE); else draw_lines(CONTROLS, 20, 24, 40, 9, C_WHITE); }
    else if (gs == GS_MOVEBOOK) { stage(0, 3, (float)st_t, 0); panel(4, 24, 312, 208); txt_c(SW / 2, 28, "MOVE LIST", C_YEL, 2); draw_movebook(50); }
    else if (gs == GS_PAUSE)
    {
        rect(4, 14, 312, 222, RGB15(3, 3, 7)); txt_c(SW / 2, 18, "START MENU", C_YEL, 1); draw_tabs(36);
        if (menu_tab == 0)
        {
            const MissionDef *m = &MISSIONS[mi_cur];
            snprintf(b, sizeof b, "MISSION %d  %s", mi_cur + 1, m->name); txt(14, 58, b, C_YEL, 1);
            txt(14, 70, m->brief, C_WHITE, 1);
            txt(14, 84, "CONTRACT: PRIVATE SECURITY.", C_GRAY, 1);
            txt(14, 96, "KANE SOLD THE COMPANY'S ROUTES.", C_GRAY, 1);
            txt(14, 112, "UNARMED: 1 Z  2 A  3 C-L  4 C-R", C_CYAN, 1);
            txt(14, 124, "f C-UP   d C-DOWN   BACK GUARDS", C_CYAN, 1);
            snprintf(b, sizeof b, "HP %d   SCORE %d   HOSTILES %d", p_hp, p_score, count_alive()); txt(14, 140, b, C_WHITE, 1);
            snprintf(b, sizeof b, "DIFFICULTY %s", DIFFS[g_diff].name); txt(14, 154, b, C_CYAN, 1);
        }
        else if (menu_tab == 1) draw_lines(CONTROLS, 19, 12, 54, 9, C_WHITE);
        else if (menu_tab == 2) draw_lines(CONTROLS2, 17, 12, 54, 9, C_WHITE);
        else draw_movebook(48);
        txt_c(SW / 2, 226, "START RESUME   < > TAB   A QUIT", C_CYAN, 1);
    }
}
static void begin_mission(void);
static void begin_mission(void) { start_mission(mi_cur); apply_theme(mi_cur); play_camera(1); goto_state(GS_PLAY); g_donewait = 0; g_overwait = 0; say(MISSIONS[mi_cur].brief, 0); }   /* TEST: armed start to photograph the view model */
static void bm_update(unsigned kd, unsigned kh, int sx, int sy)
{
    st_t++; int ok = st_t > 20 && (kd & (K_START | K_FIRE));
    switch (gs)
    {
    case GS_TITLE:
        if (kd & K_UP) { menu_sel = (menu_sel + 5) % 6; h_blip(600, 0); } if (kd & K_DOWN) { menu_sel = (menu_sel + 1) % 6; h_blip(600, 0); }
        if (menu_sel == 3 && (kd & (K_LEFT | K_RIGHT | K_FIRE | K_START)) && st_t > 6) { g_diff = (g_diff + ((kd & K_LEFT) ? D_COUNT - 1 : 1)) % D_COUNT; SV.diff = (unsigned char)g_diff; sv_save(); h_blip(700, 0); break; }
        if (ok) { if (menu_sel == 0) { g_surv = 0; mi_cur = 0; p_score = 0; goto_state(GS_PROLOGUE); } else if (menu_sel == 1) goto_state(GS_SELECT);
                  else if (menu_sel == 2) { g_surv = 1; mi_cur = SURV_MISSION; p_score = 0; begin_mission(); }
                  else if (menu_sel == 4) goto_state(GS_MOVEBOOK); else if (menu_sel == 5) goto_state(GS_CONTROLS); }
        break;
    case GS_SELECT:
        if (kd & K_UP) { menu_sel = (menu_sel + 3) % 4; h_blip(600, 0); } if (kd & K_DOWN) { menu_sel = (menu_sel + 1) % 4; h_blip(600, 0); }
        if (ok) { if (career_unlocked(menu_sel)) { g_surv = 0; mi_cur = menu_sel; p_score = 0; goto_state(GS_BRIEF); } else h_blip(180, 0); }
        if (st_t > 20 && (kd & K_KICK)) goto_state(GS_TITLE);
        break;
    case GS_CONTROLS: if (kd & (K_LEFT | K_RIGHT)) { menu_tab ^= 1; h_blip(600, 0); } if (ok || (kd & K_KICK)) goto_state(GS_TITLE); break;
    case GS_MOVEBOOK: if (ok || (kd & K_KICK)) goto_state(GS_TITLE); break;
    case GS_PROLOGUE: if (ok) goto_state(GS_BRIEF); break;
    case GS_BRIEF: if (ok) begin_mission(); break;
    case GS_PLAY:
        if ((kd & K_START) && st_t > 15 && !p_dead && !g_done) { goto_state(GS_PAUSE); break; }
        game_tick(kd, kh, sx, sy); play_camera(0);
        if (p_dead && ++g_overwait > 100) { if (g_surv && g_wave > SV.bestwave) { SV.bestwave = (unsigned char)(g_wave > 255 ? 255 : g_wave); sv_save(); } goto_state(GS_OVER); }
        if (!g_surv && g_done && ++g_donewait > 70) { p_score += 500 + (g_ticks < 3600 * 3 ? (3600 * 3 - g_ticks) / 60 * 10 : 0); last_medal = career_record(mi_cur, p_score); goto_state(GS_CLEAR); }
        break;
    case GS_PAUSE:
        if (kd & (K_LEFT | K_RIGHT)) { menu_tab = (menu_tab + ((kd & K_RIGHT) ? 1 : 3)) % 4; h_blip(600, 0); }
        if ((kd & K_START) && st_t > 10) { gs = GS_PLAY; st_t = 20; }
        if ((kd & K_KICK) && st_t > 10) goto_state(GS_TITLE);
        break;
    case GS_CLEAR: if (ok) { if (mi_cur < 3) { mi_cur++; goto_state(GS_BRIEF); } else goto_state(GS_ENDING); } break;
    case GS_OVER:
    {
        int hascp = cp.valid && !g_surv, n = hascp ? 3 : 2;
        if (kd & K_UP) menu_sel = (menu_sel + n - 1) % n; if (kd & K_DOWN) menu_sel = (menu_sel + 1) % n;
        if (ok) { int sel = menu_sel + (hascp ? 0 : 1); if (sel == 0) { cp_load(); apply_theme(mi_cur); play_camera(1); goto_state(GS_PLAY); g_overwait = 0; g_donewait = 0; say("BACK AT THE CHECKPOINT.", 2); } else if (sel == 1) begin_mission(); else goto_state(GS_TITLE); }
        break;
    }
    case GS_ENDING: if (ok) goto_state(GS_TITLE); break;
    }
}
static void bm_render(void)
{
    if (gs == GS_PLAY || gs == GS_PAUSE || gs == GS_OVER) { apply_theme(mi_cur); world_pass(cam_ys, cam_p); upscale(); if (gs == GS_PLAY && !p_dead && !p_exec && fp_view) draw_hands(); PHASE(7) hud(); PHASE(8) }
    screen_draw();
}
#ifdef BM_BENCH
static unsigned bm_ticks(void);
static void bm_bench(void)
{
    char b[64]; unsigned t0, r[10]; volatile float sink = 0; apply_theme(0); cam_set(0, 1.7f, -6, 0, 0); memset(zb, 0, sizeof zb);
    t0 = bm_ticks(); for (int i = 0; i < 200; i++) sink += shade_col(10, 12, 14, 0.8f, 20 + i * 0.1f); r[0] = (bm_ticks() - t0) / 200;
    t0 = bm_ticks(); for (int i = 0; i < 200; i++) quad3(v3(-0.05f, 1, 5), v3(0.05f, 1, 5), v3(0.05f, 0.9f, 5), v3(-0.05f, 0.9f, 5), 0x1234 + i); r[1] = (bm_ticks() - t0) / 200;
    memset(zb, 0, sizeof zb); t0 = bm_ticks(); for (int i = 0; i < 20; i++) quad3(v3(-2.0f, 0.5f, 5 - i * 0.01f), v3(2, 0.5f, 5 - i * 0.01f), v3(2, 3.0f, 5 - i * 0.01f), v3(-2, 3.0f, 5 - i * 0.01f), 0x2345 + i); r[2] = (bm_ticks() - t0) / 20;
    t0 = bm_ticks(); for (int i = 0; i < 100; i++) cuboid(0, 0, 6 + i * 0.01f, 0.3f, 0, 0, 0, 0, 0.4f, 0, 1, 0, 0.2f, 0.4f, 0.2f, 10, 10, 10); r[3] = (bm_ticks() - t0) / 100;
    t0 = bm_ticks(); for (int i = 0; i < 200; i++) sink += f_sin(i * 0.1f) + f_cos(i * 0.1f); r[4] = (bm_ticks() - t0) / 200;
    t0 = bm_ticks(); for (int i = 0; i < 200; i++) sink += f_sqrt(i + 1.0f); r[5] = (bm_ticks() - t0) / 200;
    memset(zb, 0, sizeof zb); t0 = bm_ticks();     draw_person(0, 0, 5, 3.14f, CAST[0].body, CAST[0].pants, CAST[0].skin, CAST[0].hair, 1.0f, 0.5f, 1, 0, 0, 0, 0, 0, 1, 1, W_MA5B, 0.0f, 0.0f, 0); r[6] = bm_ticks() - t0;
    memset(zb, 0, sizeof zb); t0 = bm_ticks(); for (int i = 0; i < 20; i++) abox(0, 1, 4, 1, 1, 1, 10, 10, 10); r[7] = (bm_ticks() - t0) / 20;
    for (;;) { fb = h_frame(); upscale(); snprintf(b, sizeof b, "SHADE %u QUAD %u BIGQ %u", r[0], r[1], r[2]); txt(8, 20, b, 0xFFFF, 1); snprintf(b, sizeof b, "CUBOID %u SINCOS %u SQRT %u", r[3], r[4], r[5]); txt(8, 32, b, 0xFFFF, 1); snprintf(b, sizeof b, "PERSON %u BIGBOX %u (TICKS)", r[6], r[7]); txt(8, 44, b, 0xFFFF, 1); h_present(fb); }
}
#endif
static unsigned kprev_;
static void bm_run(void)
{
#ifdef BM_GAMEDATA
    bm_apply_block(BM_GAMEDATA, BM_GAMEDATA_CAP);
#endif
#ifdef BM_BENCH
    bm_bench();
#endif
    sv_load();
    if (gs != GS_PLAY) goto_state(GS_TITLE);
    for (;;)
    {
        fb = h_frame(); int steps = h_steps(), sx = 0, sy = 0; unsigned kh = h_keys(); h_stick(&sx, &sy); unsigned kd = kh & ~kprev_; kprev_ = kh;
#ifdef BM_SHOWFPS
        unsigned t0 = bm_ticks();
#endif
        for (int s = 0; s < steps; s++) bm_update(s == 0 ? kd : 0, kh, sx, sy);
#ifdef BM_SHOWFPS
        PH[10] = (PH[10] * 3 + (bm_ticks() - t0) / 47) / 4;
#endif
        bm_render();
#ifdef BM_SHOWFPS
        PH_t = bm_ticks();
#endif
        h_present(fb);
#ifdef BM_SHOWFPS
        PHASE(9)
#endif
    }
}
