/* bm_block.h - the studio's game data for BMAC GOES TO WAR. The dev kit (kit/nrbmac.js) writes an "NRGDATA1" block into the ROM; bm_apply_block()
 * reads its sections over the built-in tables at start-up, so a game maker changes guns, enemies and missions without rebuilding the engine.
 *   BMWP  W_COUNT x 16 bytes : dmg*100 u16, rate u8, mag u8, reserve u16, spread*1000 u16, pellets u8, range*10 u16, reload u8, burst u8, splash*10 u16, splashr*10 u8
 *   BMEN  E_TYPES x 16 bytes : hp u8, speed*1000 u8, range u8, rate u8, dmg u8, pellets u8, acc*100 u8, scale*100 u8, shield u8, block*100 u8, panic u8, melee u8, 4 spare
 *   BMMS  4 x 8 bytes        : soldiers, heavies, snipers, scavs, vangs, bersks, 2 spare
 * Out-of-range values are clamped, never trusted. Returns the number of sections applied. */
#ifndef BM_BLOCK_H
#define BM_BLOCK_H
#include <string.h>
static unsigned bm_rd32(const unsigned char *p) { return (unsigned)p[0] | ((unsigned)p[1] << 8) | ((unsigned)p[2] << 16) | ((unsigned)p[3] << 24); }
static unsigned bm_rd16(const unsigned char *p) { return (unsigned)p[0] | ((unsigned)p[1] << 8); }
static const unsigned char *bm_section(const unsigned char *g, unsigned cap, const char *id, unsigned *size)
{
    if (!g || memcmp(g, "NRGDATA1", 8) != 0) return 0;
    unsigned used = bm_rd32(g + 12), count = bm_rd32(g + 16);
    if (!used) return 0;
    for (unsigned i = 0; i < count && i < 64; i++) {
        const unsigned char *s = g + 20 + i * 12; if (memcmp(s, id, 4) != 0) continue;
        unsigned off = bm_rd32(s + 4), n = bm_rd32(s + 8); if (off < 20 || n == 0 || off + n > cap) return 0;
        if (size) *size = n; return g + off;
    }
    return 0;
}
static int bm_clampi(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }
static int bm_apply_block(const unsigned char *g, unsigned cap)
{
    unsigned n = 0; const unsigned char *p; int done = 0;
    if ((p = bm_section(g, cap, "BMWP", &n)) && n >= W_COUNT * 16) {
        for (int i = 1; i < W_COUNT; i++) { const unsigned char *r = p + i * 16; WeaponDef *w = &WEAPONS[i];
            w->dmg = bm_clampi((int)bm_rd16(r), 0, 9999) / 100.0f; w->rate = bm_clampi(r[2], 0, 255); w->mag = bm_clampi(r[3], 0, 250); w->reserve = bm_clampi((int)bm_rd16(r + 4), 0, 999);
            w->spread = bm_clampi((int)bm_rd16(r + 6), 0, 600) / 1000.0f; w->pellets = bm_clampi(r[8], 1, 16); w->range = bm_clampi((int)bm_rd16(r + 9), 0, 2000) / 10.0f;
            w->reload = bm_clampi(r[11], 0, 255); w->burst = bm_clampi(r[12], 0, 6); w->splash = bm_clampi((int)bm_rd16(r + 13), 0, 2000) / 10.0f; w->splashr = bm_clampi(r[15], 0, 120) / 10.0f; }
        done++; }
    if ((p = bm_section(g, cap, "BMEN", &n)) && n >= E_TYPES * 16) {
        for (int i = 0; i < E_TYPES; i++) { const unsigned char *r = p + i * 16; EType *e = &ETYPES[i];
            e->hp = bm_clampi(r[0], 1, 250); e->speed = bm_clampi(r[1], 1, 120) / 1000.0f; e->range = bm_clampi(r[2], 1, 90); e->rate = bm_clampi(r[3], 4, 250); e->dmg = bm_clampi(r[4], 0, 100);
            e->pellets = bm_clampi(r[5], 1, 8); e->acc = bm_clampi(r[6], 0, 100) / 100.0f; e->scale = bm_clampi(r[7], 50, 160) / 100.0f; e->shield = bm_clampi(r[8], 0, 250);
            e->block = bm_clampi(r[9], 0, 90) / 100.0f; e->panic = r[10] ? 1 : 0; e->melee = r[11] ? 1 : 0; }
        done++; }
    if ((p = bm_section(g, cap, "BMMS", &n)) && n >= 4 * 8) {
        for (int i = 0; i < 4; i++) { const unsigned char *r = p + i * 8; MissionDef *m = &MISSIONS[i];
            m->soldiers = bm_clampi(r[0], 0, 30); m->heavies = bm_clampi(r[1], 0, 12); m->snipers = bm_clampi(r[2], 0, 8); m->scavs = bm_clampi(r[3], 0, 12); m->vangs = bm_clampi(r[4], 0, 10); m->bersks = bm_clampi(r[5], 0, 8); }
        done++; }
    return done;
}
#endif
