/* NOTAREAL Cruise 64: roadside scenery as DATA, shared by the renderer (draws the sprites) and the race simulation (makes the solid ones hard).
 * One generator, so what you see is exactly what you can hit.  Joy: to add an object type add it to the SP_ enum, to scen_objs() and to sp_radius(). */
#ifndef SCEN_H
#define SCEN_H
#include "crz.h"
enum { SP_PALM, SP_CACTUS, SP_PINE, SP_SNOWPINE, SP_OAK, SP_BUSH, SP_ROCK, SP_LAMP, SP_BILLBOARD, SP_SILO, SP_CHALET, SP_NEON, SP_TOWER_A, SP_TOWER_B, SP_TOWER_C, SP_SHOP, SP_DUNE, SP_CORN, SP_PYRAMID, SP_WINDMILL, SP_COUNT };
typedef struct { float s, d, scale; u8 sp; } ScObj;
static unsigned scen_hash(unsigned x, unsigned y, unsigned seed) { unsigned h = x * 374761393u + y * 668265263u + seed * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return h ^ (h >> 16); }
static void scen_put(ScObj *o, int *n, int idx, float d, int sp, float scale, unsigned seed) {
    ScObj *q = &o[(*n)++]; q->s = idx * CR_DS + (scen_hash((unsigned)idx, (unsigned)(d * 3), seed) % 40) * 0.1f; q->d = d; q->sp = (u8)sp; q->scale = scale;
}
/* objects of road sample i on one side (side = -1 left, +1 right); at most 5; returns the count */
static int scen_objs(const TrSample *p, int i, int side, int th, unsigned seed, ScObj *o) {
    int n = 0, sc = side < 0 ? (p->scen & 15) : (p->scen >> 4); if (!sc || (p->flags & (F_TUNNEL | F_GAP))) return 0; if (i < CR_LEADIN - 2) return 0;
    float half = p->w * 0.5f, sg = (float)side; unsigned h = scen_hash((unsigned)i, (unsigned)(side + 5), seed);
    switch (sc) {
    case 1: if (h % 3) return 0; { int sp = th == TH_COAST ? SP_PALM : th == TH_DESERT || th == TH_SAHARA ? ((h >> 4) & 1 ? SP_CACTUS : SP_ROCK) : th == TH_MOUNTAIN ? SP_SNOWPINE : th == TH_PLAINS ? SP_OAK : th == TH_ALPS ? SP_PINE : th == TH_NEON ? SP_LAMP : SP_OAK; if (th == TH_SAHARA && !((h >> 4) & 3)) sp = SP_PALM; scen_put(o, &n, i, sg * (half + 3.5f + (h >> 8) % 9), sp, 1.0f, seed); } break;
    case 2: { int sp = th == TH_COAST ? SP_PALM : th == TH_DESERT || th == TH_SAHARA ? SP_ROCK : th == TH_MOUNTAIN ? SP_SNOWPINE : th == TH_PLAINS ? SP_CORN : th == TH_ALPS ? SP_PINE : SP_OAK; int per = th == TH_PLAINS ? 3 : 2;
        for (int k = 0; k < per; k++) { unsigned hh = scen_hash((unsigned)i, (unsigned)(side * 17 + k), seed); if (th == TH_SAHARA && (hh & 3)) continue; scen_put(o, &n, i, sg * (half + 3.0f + (hh % 22)), sp, th == TH_PLAINS ? 1.4f : 0.9f + (hh >> 8 & 3) * 0.1f, seed); }
        if (th == TH_COAST || th == TH_ALPS) scen_put(o, &n, i, sg * (half + 2.5f + (h >> 6) % 5), SP_BUSH, 1.0f, seed); } break;
    case 3: if (h % 2) return 0; { int v = (h >> 3) % 3; float dist = half + 9.0f + (h >> 9) % 10; scen_put(o, &n, i, sg * dist, th == TH_COAST ? SP_SHOP : (h & 8 ? SP_TOWER_A + v : SP_SHOP), 1.0f + (h >> 5 & 3) * 0.12f, seed); if (!(h & 6) && th == TH_NEON) scen_put(o, &n, i, sg * (half + 4.5f), SP_NEON, 1.0f, seed); } break;
    case 4: if (h % 5 == 0) scen_put(o, &n, i, sg * (half + 4.0f + (h >> 7) % 5), SP_ROCK, 1.6f, seed); break;
    case 6: if (h % 5 == 0) scen_put(o, &n, i, sg * (half + 6.0f), SP_BILLBOARD, 1.0f, seed); else if (h % 4 == 1) scen_put(o, &n, i, sg * (half + 4.0f + (h >> 8) % 8), th == TH_COAST ? SP_PALM : th == TH_PLAINS ? SP_SILO : SP_OAK, 1.0f, seed); break;
    case 7: if (i % 2 == 0) scen_put(o, &n, i, sg * (half + 1.6f), SP_LAMP, 1.0f, seed); if (h % 3 == 0) scen_put(o, &n, i, sg * (half + 12.0f + (h >> 8) % 12), SP_TOWER_A + (h >> 4) % 3, 1.2f, seed); break;
    default: break;
    }
    return n;
}
/* how wide the solid part of an object is on the ground, in metres (half width); 0 = soft (bushes, crops), you drive through them */
static float sp_radius(int sp, float scale) {
    switch (sp) {
    case SP_PALM: return 0.45f; case SP_CACTUS: return 0.6f; case SP_PINE: case SP_SNOWPINE: return 0.6f * scale; case SP_OAK: return 0.8f * scale;
    case SP_ROCK: return 1.5f * scale; case SP_LAMP: return 0.35f; case SP_BILLBOARD: return 1.2f; case SP_SILO: return 2.4f; case SP_NEON: return 0.5f;
    case SP_TOWER_A: case SP_TOWER_B: case SP_TOWER_C: return 3.4f * scale; case SP_SHOP: return 3.8f * scale; case SP_CHALET: return 3.0f; case SP_WINDMILL: return 1.6f; case SP_PYRAMID: return 6.0f;
    default: return 0.0f;
    }
}
#endif
