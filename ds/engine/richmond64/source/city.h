/* RICHMOND 64 - the city as data + collision, shared by the renderer and the simulation.
 * One generator, so what you see is exactly what you can drive into. The grid is CW x CH cells of CELL metres;
 * every BLOCK_PERIOD-th row and column is a street, the ring inside it a sidewalk, the middle a building block.
 * Districts (rich_data.h) decide how tall the buildings are and what colour they are, and can turn a whole
 * rectangle into grass, water or a park. Nothing here knows about the console. */
#ifndef CITY_H
#define CITY_H
#include "rich_data.h"

static unsigned city_hash(unsigned x, unsigned y, unsigned seed)
{
    unsigned h = x * 374761393u + y * 668265263u + seed * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static int city_inside(int i, int j) { return i >= 0 && j >= 0 && i < CW && j < CH; }

static const DistrictDef *district_at(int i, int j)
{
    for (int k = 0; k < NDISTRICTS; k++) {
        const DistrictDef *d = &DISTRICTS[k];
        if (i >= d->x0 && i < d->x1 && j >= d->y0 && j < d->y1) return d;
    }
    return &DISTRICTS[NDISTRICTS - 1];
}

/* which block a cell belongs to (block index = cell / BLOCK_PERIOD) */
static unsigned block_hash(int bi, int bj) { return city_hash((unsigned)bi + 101u, (unsigned)bj + 977u, 0x5211u); }

static int is_street_cell(int i, int j)
{
    int mi = i % BLOCK_PERIOD, mj = j % BLOCK_PERIOD;
    if (mi < 0) mi += BLOCK_PERIOD;
    if (mj < 0) mj += BLOCK_PERIOD;
    return mi == 0 || mj == 0;
}

/* what is in one cell: road, sidewalk, building block, park, empty lot, water or grass */
static int city_cell(int i, int j)
{
    const DistrictDef *d = district_at(i, j);
    if (d->kind == 2) return CT_WATER;
    if (d->kind == 1) return CT_GRASS;
    if (!city_inside(i, j)) return CT_GRASS;
    if (is_street_cell(i, j)) return CT_ROAD;
    int mi = i % BLOCK_PERIOD, mj = j % BLOCK_PERIOD;
    if (mi == 1 || mi == BLOCK_PERIOD - 1 || mj == 1 || mj == BLOCK_PERIOD - 1) return CT_WALK;
    /* the middle of a block: usually a building, sometimes a lot or a pocket park */
    unsigned h = block_hash(i / BLOCK_PERIOD, j / BLOCK_PERIOD);
    int roll = (int)((h >> 7) % 100);
    if (d->kind == 3) { if (roll < 26) return CT_PARK; if (roll < 34) return CT_LOT; }
    else { if (roll < 8) return CT_PARK; if (roll < 14) return CT_LOT; }
    return CT_BLOCK;
}

static int city_solid(int i, int j)
{
    int t = city_cell(i, j);
    return t == CT_BLOCK || t == CT_WATER;
}

/* metres -> cell */
static int cell_i(float x) { return (int)(x / CELL); }
static int cell_j(float z) { return (int)(z / CELL); }
static void cell_center(int i, int j, float *x, float *z) { *x = (i + 0.5f) * CELL; *z = (j + 0.5f) * CELL; }

/* does a circle at (x,z) with radius r touch anything solid? (buildings, the river) */
static int city_hit(float x, float z, float r)
{
    int i0 = cell_i(x - r), i1 = cell_i(x + r), j0 = cell_j(z - r), j1 = cell_j(z + r);
    for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) if (city_solid(i, j)) return 1;
    return 0;
}

/* slide a circle: returns 1 if it moved, 0 if it was stopped on both axes */
static int city_move(float *x, float *z, float dx, float dz, float r)
{
    int moved = 0;
    if (!city_hit(*x + dx, *z, r)) { *x += dx; moved = 1; }
    if (!city_hit(*x, *z + dz, r)) { *z += dz; moved = 1; }
    return moved;
}

/* distance to the first solid cell along a unit direction (for line of sight and bullets) */
static float city_ray(float x, float z, float dx, float dz, float maxd)
{
    for (float d = 0.4f; d < maxd; d += 0.7f) {
        if (city_solid(cell_i(x + dx * d), cell_j(z + dz * d))) return d;
    }
    return maxd;
}

static int city_los(float x0, float z0, float x1, float z1)
{
    float dx = x1 - x0, dz = z1 - z0, d = f_sqrt(dx * dx + dz * dz);
    if (d < 0.6f) return 1;
    return city_ray(x0, z0, dx / d, dz / d, d) >= d - 0.5f;
}

/* a building cell's height and colours (0 height = there is no building, a lot or a park) */
static float city_height(int i, int j)
{
    if (city_cell(i, j) != CT_BLOCK) return 0.0f;
    const DistrictDef *d = district_at(i, j);
    unsigned h = block_hash(i / BLOCK_PERIOD, j / BLOCK_PERIOD);
    unsigned h2 = city_hash((unsigned)i, (unsigned)j, 0x9911u);
    int span = d->hmax - d->hmin;
    if (span <= 0) return (float)d->hmin;
    float t = (float)(h2 % 1000) * 0.001f;
    /* the middle of a block is the tallest: a downtown should read as a skyline, not a field of cubes */
    int mi = i % BLOCK_PERIOD, mj = j % BLOCK_PERIOD, mid = BLOCK_PERIOD / 2;
    if (mi == mid && mj == mid) t = 1.0f;
    else if (mi == mid || mj == mid) t = t * 0.55f + 0.45f;
    else t = t * 0.45f;
    (void)h;
    return (float)d->hmin + (float)span * t;
}

static void city_wall_colour(int i, int j, int *r, int *g, int *b)
{
    const DistrictDef *d = district_at(i, j);
    unsigned h = city_hash((unsigned)i, (unsigned)j, 0x2b71u);
    int k = 100 + (int)(h % 13) * 2;            /* a little variety building to building, no textures */
    *r = d->wall[0] * k / 100; *g = d->wall[1] * k / 100; *b = d->wall[2] * k / 100;
    if (*r > 31) *r = 31; if (*g > 31) *g = 31; if (*b > 31) *b = 31;
}
static void city_roof_colour(int i, int j, int *r, int *g, int *b)
{
    const DistrictDef *d = district_at(i, j);
    *r = d->roof[0]; *g = d->roof[1]; *b = d->roof[2];
}

/* nearest street name to a position, for the HUD ("MAIN ST & 2ND ST") */
static void city_street_name(float x, float z, const char **ew, const char **ns)
{
    int i = cell_i(x), j = cell_j(z);
    int ri = (i + BLOCK_PERIOD / 2) / BLOCK_PERIOD, rj = (j + BLOCK_PERIOD / 2) / BLOCK_PERIOD;
    if (ri < 0) ri = 0; if (ri >= NSTREETS) ri = NSTREETS - 1;
    if (rj < 0) rj = 0; if (rj >= NSTREETS) rj = NSTREETS - 1;
    *ew = STREET_EW[ri]; *ns = STREET_NS[rj];
}

/* a point on the nearest street intersection to a job corner, in metres */
static void city_spot(int ci, int cj, float *x, float *z)
{
    if (ci < 0) ci = 0; if (ci > CW - 1) ci = CW - 1;
    if (cj < 0) cj = 0; if (cj > CH - 1) cj = CH - 1;
    ci -= ci % BLOCK_PERIOD; cj -= cj % BLOCK_PERIOD;
    if (ci >= CW - 1) ci = CW - 1 - BLOCK_PERIOD;
    if (cj >= CH - 1) cj = CH - 1 - BLOCK_PERIOD;
    *x = (ci + 0.5f) * CELL; *z = (cj + 0.5f) * CELL;
}

/* find open ground (street or sidewalk) near a point: used to place the player, crews and traffic */
static int city_open_near(int i, int j, float *x, float *z, int seed)
{
    for (int k = 0; k < 64; k++) {
        int ni = i + (int)(city_hash((unsigned)k, 3u, (unsigned)seed) % 17) - 8;
        int nj = j + (int)(city_hash((unsigned)k, 91u, (unsigned)seed) % 17) - 8;
        if (!city_inside(ni, nj)) continue;
        if (city_solid(ni, nj)) continue;
        cell_center(ni, nj, x, z);
        return 1;
    }
    cell_center(i, j, x, z);
    return 0;
}
#endif
